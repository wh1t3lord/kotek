#include "../include/kotek_std_alias_filesystem.h"

#include <kotek.core.os/include/kotek_core_os.h>

#if defined(KOTEK_USE_PLATFORM_LINUX)
	#include <cerrno>
	#include <cstdio>
	#include <cstring>
	#include <dirent.h>
	#include <sys/stat.h>
	#include <unistd.h>
#endif

#ifdef KOTEK_USE_PLATFORM_WINDOWS
	#pragma comment(lib, "shlwapi.lib")
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

// hybrid maps to the same bounded ktk_filesystem_path as emb, so both
// configurations share this implementation
#if (defined(KOTEK_USE_LIBRARY_TYPE_EMB) || \
	defined(KOTEK_USE_LIBRARY_TYPE_HYB)) && \
	defined(KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS)
KOTEK_BEGIN_NAMESPACE_FILESYSTEM
ktk_filesystem_path current_path()
{
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
	char buffer[MAX_PATH]{};
	GetCurrentDirectoryA(MAX_PATH, buffer);
	return buffer;
	#elif defined(KOTEK_USE_PLATFORM_LINUX)
	char buffer[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH]{};
	if (::getcwd(buffer, sizeof(buffer)) == nullptr)
		return ktk_filesystem_path();
	return buffer;
	#elif defined(KOTEK_USE_PLATFORM_MACOS)
		#error todo: implement
	#else
		#error unknown platform
	#endif
}

bool exists(const ktk_filesystem_path& path)
{
	bool result{};

	if (path.empty())
		return result;

	#ifdef KOTEK_USE_PLATFORM_WINDOWS

	auto status = PathFileExistsA(path.c_str());

	if (status == TRUE)
	{
		result = true;
	}
	else
	{
		result = false;
	}

	#elif defined(KOTEK_USE_PLATFORM_LINUX)
	struct stat info;
	result = ::stat(path.c_str(), &info) == 0;
	#elif defined(KOTEK_USE_PLATFORM_MACOS)
		#error todo: implement
	#else
		#error unknown platform
	#endif

	return result;
}

bool create_directory(const ktk_filesystem_path& path)
{
	bool result{};

	if (path.empty())
		return result;

#ifdef KOTEK_USE_PLATFORM_WINDOWS
	const auto status = CreateDirectoryA(path.c_str(), NULL);
	result = status == TRUE;
#elif defined(KOTEK_USE_PLATFORM_LINUX)
	result = ::mkdir(path.c_str(), 0777) == 0;
#endif

	return result;
}

bool remove(const ktk_filesystem_path& path)
{
	bool result{};

	#ifdef KOTEK_USE_PLATFORM_WINDOWS
	auto cstr = path.c_str();
	DWORD attr = GetFileAttributesA(cstr);
	bool is_valid{true};
	if (attr == INVALID_FILE_ATTRIBUTES)
	{
		auto error = ::GetLastError();
		if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
		{
			is_valid = false;
		}
	}
	else if (attr & FILE_ATTRIBUTE_READONLY)
	{
		auto new_attr = attr & ~static_cast<DWORD>(FILE_ATTRIBUTE_READONLY);
		if (!SetFileAttributesA(cstr, new_attr))
		{
			is_valid = false;
		}
	}
	if (is_valid)
	{
		if (attr & FILE_ATTRIBUTE_DIRECTORY)
		{
			if (!RemoveDirectoryA(cstr))
			{
				result = true;
			}
		}
		else
		{
			if (!DeleteFileA(cstr))
			{
				result = true;
			}
		}
	}
	#elif defined(KOTEK_USE_PLATFORM_LINUX)
	struct stat info;
	if (::stat(path.c_str(), &info) == 0)
	{
		result = S_ISDIR(info.st_mode) ? (::rmdir(path.c_str()) == 0)
			: (::unlink(path.c_str()) == 0);
	}
	#elif defined(KOTEK_USE_PLATFORM_MACOS)
		#error todo: implement
	#else
		#error unknown platform
	#endif

	return result;
}
bool create_directories(const ktk_filesystem_path& path)
{
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
	if (path.empty())
		return false;
	char buffer[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH];
	strncpy_s(buffer, path.c_str(), _TRUNCATE);
	const size_t length = strlen(buffer);
	for (size_t i = 1; i < length; ++i)
	{
		if (buffer[i] != '/' && buffer[i] != '\\')
			continue;
		if (i == 2 && buffer[1] == ':')
			continue;
		const char separator = buffer[i];
		buffer[i] = '\0';
		if (buffer[0] && !PathFileExistsA(buffer) &&
			!CreateDirectoryA(buffer, nullptr))
		{
			buffer[i] = separator;
			return false;
		}
		buffer[i] = separator;
	}
	const DWORD attributes = GetFileAttributesA(path.c_str());
	if (attributes != INVALID_FILE_ATTRIBUTES &&
		(attributes & FILE_ATTRIBUTE_DIRECTORY))
		return true;
	return CreateDirectoryA(path.c_str(), nullptr) != 0;
	#elif defined(KOTEK_USE_PLATFORM_LINUX)
	if (path.empty())
		return false;
	char buffer[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH];
	std::strncpy(buffer, path.c_str(), sizeof(buffer) - 1);
	buffer[sizeof(buffer) - 1] = '\0';
	const size_t length = std::strlen(buffer);
	for (size_t i = 1; i < length; ++i)
	{
		if (buffer[i] != '/')
			continue;
		buffer[i] = '\0';
		struct stat info;
		if (buffer[0] && ::stat(buffer, &info) != 0 &&
			::mkdir(buffer, 0777) != 0)
		{
			buffer[i] = '/';
			return false;
		}
		buffer[i] = '/';
	}
	struct stat final_info;
	if (::stat(path.c_str(), &final_info) == 0 &&
		S_ISDIR(final_info.st_mode))
		return true;
	return ::mkdir(path.c_str(), 0777) == 0;
	#elif defined(KOTEK_USE_PLATFORM_MACOS)
		#error todo: implement
	#else
		#error unknown platform
	#endif
}

kun_ktk uint64_t remove_all(const ktk_filesystem_path& path)
{
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
	const DWORD attributes = GetFileAttributesA(path.c_str());
	if (attributes == INVALID_FILE_ATTRIBUTES)
		return 0;
	if (!(attributes & FILE_ATTRIBUTE_DIRECTORY))
		return DeleteFileA(path.c_str()) ? 1 : 0;

	char search[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH];
	const int search_length = _snprintf(search, sizeof(search) - 1, "%s\\*",
		path.c_str());
	if (search_length <= 0)
		return 0;
	WIN32_FIND_DATAA data;
	HANDLE find = FindFirstFileA(search, &data);
	if (find == INVALID_HANDLE_VALUE)
		return RemoveDirectoryA(path.c_str()) ? 1 : 0;

	kun_ktk uint64_t removed = 0;
	do
	{
		if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
			continue;
		char child[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH];
		const int child_length = _snprintf(child, sizeof(child) - 1, "%s\\%s",
			path.c_str(), data.cFileName);
		if (child_length <= 0 || child_length >= sizeof(child))
			continue;
		if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			removed += remove_all(ktk_filesystem_path(child));
		else if (DeleteFileA(child))
			++removed;
	} while (FindNextFileA(find, &data));
	FindClose(find);
	if (RemoveDirectoryA(path.c_str()))
		++removed;
	return removed;
	#elif defined(KOTEK_USE_PLATFORM_LINUX)
	struct stat info;
	if (::stat(path.c_str(), &info) != 0)
		return 0;
	if (!S_ISDIR(info.st_mode))
		return ::unlink(path.c_str()) == 0 ? 1 : 0;

	DIR* directory = ::opendir(path.c_str());
	if (!directory)
		return ::rmdir(path.c_str()) == 0 ? 1 : 0;

	kun_ktk uint64_t removed = 0;
	while (dirent* entry = ::readdir(directory))
	{
		if (std::strcmp(entry->d_name, ".") == 0 ||
		    std::strcmp(entry->d_name, "..") == 0)
			continue;
		char child[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH];
		const int child_length = std::snprintf(
			child, sizeof(child), "%s/%s", path.c_str(), entry->d_name);
		if (child_length <= 0 || child_length >= sizeof(child))
			continue;
		struct stat child_info;
		if (::stat(child, &child_info) != 0)
			continue;
		if (S_ISDIR(child_info.st_mode))
			removed += remove_all(ktk_filesystem_path(child));
		else if (::unlink(child) == 0)
			++removed;
	}
	::closedir(directory);
	if (::rmdir(path.c_str()) == 0)
		++removed;
	return removed;
	#elif defined(KOTEK_USE_PLATFORM_MACOS)
		#error todo: implement
	#else
		#error unknown platform
	#endif
}
KOTEK_END_NAMESPACE_FILESYSTEM
#endif

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK