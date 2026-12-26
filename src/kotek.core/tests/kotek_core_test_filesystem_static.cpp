#include "../include/kotek_core.h"
#include <kotek.core.testing/include/kotek_core_testing.h>

#include <chrono>
#include <cerrno>
#include <cstdio>
#include <system_error>

#if defined(KOTEK_USE_PLATFORM_LINUX)
	#include <unistd.h>
#elif defined(KOTEK_USE_PLATFORM_WINDOWS)
	#include <windows.h>
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

#if defined(KOTEK_USE_TESTS) && \
	(defined(KOTEK_USE_LIBRARY_TYPE_EMB) || \
		defined(KOTEK_USE_LIBRARY_TYPE_HYB)) && \
	defined(KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS)

TEST(Filesystem, static_path_native_status_links_and_directory_iteration)
{
	using static_path_t = kun_kotek kun_ktk kun_filesystem
		static_path<KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH>;

	char relative_buffer[KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH]{};
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	const int relative_length = _snprintf(relative_buffer,
		sizeof(relative_buffer) - 1, "data_user/tests/kotek_static_path_%lu",
		static_cast<unsigned long>(GetCurrentProcessId()));
#else
	const int relative_length = std::snprintf(relative_buffer,
		sizeof(relative_buffer), "data_user/tests/kotek_static_path_%ld",
		static_cast<long>(getpid()));
#endif
	ASSERT_TRUE(relative_length > 0 &&
		static_cast<size_t>(relative_length) < sizeof(relative_buffer));

	const static_path_t root =
		kun_kotek kun_ktk kun_filesystem current_path() /
		static_path_t(relative_buffer);
	const static_path_t nested = root / "nested";
	const static_path_t file = root / "payload.bin";

	kun_kotek kun_ktk kun_filesystem remove_all(root);
	ASSERT_TRUE(kun_kotek kun_ktk kun_filesystem create_directories(nested));
	{
		std::FILE* const p_output = std::fopen(file.c_str(), "wb");
		ASSERT_TRUE(p_output != nullptr);
		EXPECT_EQ(std::fwrite("abcd", 1, 4, p_output), 4);
		EXPECT_EQ(std::fclose(p_output), 0);
	}

	std::error_code ec;
	const auto file_status = kun_kotek kun_ktk kun_filesystem
		status_ex(file, ec);
	EXPECT_FALSE(ec);
	EXPECT_TRUE(file_status.type() ==
		kun_kotek kun_ktk kun_filesystem eFileType::kRegular);
	EXPECT_TRUE(file.has_root_directory());
	EXPECT_EQ(kun_kotek kun_ktk kun_filesystem file_size(file, ec), 4);
	EXPECT_FALSE(ec);
	EXPECT_GE(kun_kotek kun_ktk kun_filesystem hard_link_count(file, ec), 1);
	EXPECT_FALSE(ec);
	EXPECT_TRUE(kun_kotek kun_ktk kun_filesystem last_write_time(file, ec) !=
		std::chrono::time_point<std::chrono::system_clock>::min());
	EXPECT_FALSE(ec);

	const auto directory_status = kun_kotek kun_ktk kun_filesystem
		status_ex(root, ec);
	EXPECT_FALSE(ec);
	EXPECT_TRUE(directory_status.type() ==
		kun_kotek kun_ktk kun_filesystem eFileType::kDirectory);

	size_t seen = 0;
	bool saw_file = false;
	bool saw_nested = false;
	kun_kotek kun_ktk kun_filesystem directory_iterator it(root, ec);
	const kun_kotek kun_ktk kun_filesystem directory_iterator end;
	while (it != end)
	{
		const auto& entry = *it;
		saw_file = saw_file || entry.path().native() == file.native();
		saw_nested = saw_nested || entry.path().native() == nested.native();
		++seen;
		it.increment(ec);
	}
	EXPECT_FALSE(ec);
	EXPECT_EQ(seen, 2);
	EXPECT_TRUE(saw_file);
	EXPECT_TRUE(saw_nested);

#if defined(KOTEK_USE_PLATFORM_LINUX)
	const static_path_t link = root / "payload-link";
	if (::symlink(file.native().c_str(), link.native().c_str()) == 0)
	{
		const auto link_status = kun_kotek kun_ktk kun_filesystem
			symlink_status_ex(link, ec);
		EXPECT_FALSE(ec);
		EXPECT_TRUE(link_status.type() ==
			kun_kotek kun_ktk kun_filesystem eFileType::kSymLink);
		const auto target_status = kun_kotek kun_ktk kun_filesystem
			status_ex(link, ec);
		EXPECT_FALSE(ec);
		EXPECT_TRUE(target_status.type() ==
			kun_kotek kun_ktk kun_filesystem eFileType::kRegular);
		const auto target = kun_kotek kun_ktk kun_filesystem
			resolveSymlink(link, ec);
		EXPECT_FALSE(ec);
		EXPECT_TRUE(target.native() == file.native());
	}
	else
	{
		FAIL() << "symlink creation failed: " << errno;
	}
#endif

	EXPECT_GE(kun_kotek kun_ktk kun_filesystem remove_all(root), 3);
}

#endif

void RegisterTests_FilesystemStatic_ForModule_Core(void)
{
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
