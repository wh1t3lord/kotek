#include "../include/kotek_std_alias_string.h"

#include <kotek.core.containers.hash/include/kotek_core_containers_hash.h>

#include <utf8cpp/utf8.h>
#include <cstdarg>
#include <cctype>
#include <iterator>

#ifdef KOTEK_USE_BOOST_LIBRARY
	#include <boost/algorithm/string.hpp>
#elif defined(KOTEK_USE_STD_LIBRARY)
	#include <algorithm>
#else
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY

std::size_t hash_value(const ktk::ustring& instance)
{
#if defined(KOTEK_USE_CPP_STANDARD) && (KOTEK_USE_CPP_STANDARD < 20)
	// std::hash has no ETL string specialization; use the same bounded hash
	// as the legacy cstring specialization in kotek_std_alias_string.h.
	return etl::private_hash::generic_hash<std::size_t>(
		reinterpret_cast<const uint8_t*>(instance.data()),
		reinterpret_cast<const uint8_t*>(instance.data() + instance.size()));
#else
	ktk::hash<ktk::ustring> result;
	return result(instance);
#endif
}

void to_lower(cstring& str)
{
	#ifdef KOTEK_USE_BOOST_LIBRARY
	boost::algorithm::to_lower(str);
	#elif defined(KOTEK_USE_STD_LIBRARY)
	std::transform(
		str.begin(),
		str.end(),
		str.begin(),
		[](unsigned char c) { return std::tolower(c); }
	);
	#else
	// your custom implementation
	#endif
}

cstring to_lower(const cstring& str)
{
	#ifdef KOTEK_USE_BOOST_LIBRARY
	return boost::algorithm::to_lower_copy(str);
	#elif defined(KOTEK_USE_STD_LIBRARY)
	cstring result = str;
	std::transform(
		result.begin(),
		result.end(),
		result.begin(),
		[](unsigned char c) { return std::tolower(c); }
	);
	return result;
	#else
	// your custom implementation
	#endif
}

int sprintf(
	char* p_string,
	const std::size_t buffer_count,
	char const* const p_format,
	...
)
{
	va_list args;
	va_start(args, p_format);
#ifdef KOTEK_USE_PLATFORM_WINDOWS
	const int result =
		::vsprintf_s(p_string, buffer_count, p_format, args);
#else
	const int result =
		::vsnprintf(p_string, buffer_count, p_format, args);
#endif
	va_end(args);
	return result;
}

u8string convert_utf16_to_utf8(const u16string_view& str)
{
	u8string result;
	utf8::utf16to8(str.begin(), str.end(), std::back_inserter(result));
	return result;
}

u8string convert_utf32_to_utf8(const u32string_view& str)
{
	u8string result;
	utf8::utf32to8(str.begin(), str.end(), std::back_inserter(result));
	return result;
}

u8string convert_wchar_to_utf8(const wstring_view& str)
{
	if (sizeof(wchar_t) == 2)
	{
		return convert_utf16_to_utf8(
			reinterpret_cast<const char16_t*>(str.data())
		);
	}
	else if (sizeof(wchar_t) == 4)
	{
		return convert_utf32_to_utf8(
			reinterpret_cast<const char32_t*>(str.data())
		);
	}
	else
	{
		static_assert(
			sizeof(wchar_t) == 2 || sizeof(wchar_t) == 4,
			"handle this for your platform!"
		);

		return u8string();
	}
}

#endif

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
