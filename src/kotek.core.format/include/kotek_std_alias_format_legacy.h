#pragma once

// Native v120 formatter: bounded ETL output and sequential {} substitution.
// It intentionally covers the engine's log/config formatting surface without
// std::format, fmt, dynamic strings, exceptions, or a third-party dependency.

#include <kotek.core.containers.string/include/kotek_core_containers_string.h>
#include <kotek.core.containers.filesystem.path/include/kotek_core_containers_filesystem_path.h>

#include <cstdio>
#include <cstring>
#include <type_traits>
#if !defined(KOTEK_USE_LEGACY_COMPILER)
	#include <string_view>
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

inline void legacy_format_append(static_cstring_base& output, const char* p_value)
{
	if (p_value)
		output.append(p_value);
}

inline void legacy_format_append(static_cstring_base& output, char* p_value)
{
	legacy_format_append(output, const_cast<const char*>(p_value));
}

inline void legacy_format_append(static_cstring_base& output, char value)
{
	output.append(1, value);
}

inline void legacy_format_append(static_cstring_base& output, bool value)
{
	legacy_format_append(output, value ? "true" : "false");
}

inline void legacy_format_append(static_cstring_base& output, const cstring& value)
{
	output.append(value.data(), value.size());
}

template<size_t Size>
void legacy_format_append(static_cstring_base& output,
	const static_cstring<Size>& value)
{
	output.append(value.data(), value.size());
}

inline void legacy_format_append(static_cstring_base& output, cstring_view value)
{
	output.append(value.data(), value.size());
}

#if !defined(KOTEK_USE_LEGACY_COMPILER)
inline void legacy_format_append(static_cstring_base& output, std::string_view value)
{
	output.append(value.data(), value.size());
}
#endif

template<size_t Size>
void legacy_format_append(static_cstring_base& output,
	const KUN_FILESYSTEM static_path<Size>& value)
{
	const auto text = value.string();
	output.append(text.data(), text.size());
}

template<typename T>
inline void legacy_format_number(static_cstring_base& output,
	const char* p_format, T value)
{
	char buffer[64];
	const int written = _snprintf(buffer, sizeof(buffer) - 1, p_format, value);
	if (written > 0)
		output.append(buffer, static_cast<size_t>(written));
}

inline void legacy_format_append(static_cstring_base& output, short value)
{
	legacy_format_number(output, "%d", static_cast<int>(value));
}

inline void legacy_format_append(static_cstring_base& output, unsigned short value)
{
	legacy_format_number(output, "%u", static_cast<unsigned int>(value));
}

inline void legacy_format_append(static_cstring_base& output, int value)
{
	legacy_format_number(output, "%d", value);
}

inline void legacy_format_append(static_cstring_base& output, unsigned int value)
{
	legacy_format_number(output, "%u", value);
}

inline void legacy_format_append(static_cstring_base& output, long value)
{
	legacy_format_number(output, "%ld", value);
}

inline void legacy_format_append(static_cstring_base& output, unsigned long value)
{
	legacy_format_number(output, "%lu", value);
}

inline void legacy_format_append(static_cstring_base& output, long long value)
{
	legacy_format_number(output, "%I64d", value);
}

inline void legacy_format_append(static_cstring_base& output, unsigned long long value)
{
	legacy_format_number(output, "%I64u", value);
}

inline void legacy_format_append(static_cstring_base& output, float value)
{
	legacy_format_number(output, "%g", static_cast<double>(value));
}

inline void legacy_format_append(static_cstring_base& output, double value)
{
	legacy_format_number(output, "%g", value);
}

inline void legacy_format_append(static_cstring_base& output, const void* p_value)
{
	legacy_format_number(output, "%p", p_value);
}

// ID-bearing wrappers (including kotek::entity_t) format their numeric ID
// without making the format module depend on ECS.
template<typename T>
inline auto legacy_format_append(static_cstring_base& output, const T& value)
	-> decltype(legacy_format_append(output, value.id))
{
	legacy_format_append(output, value.id);
}

template<typename T>
inline typename std::enable_if<std::is_enum<T>::value, void>::type
legacy_format_append(static_cstring_base& output, T value)
{
	legacy_format_append(output, static_cast<int>(value));
}

inline void legacy_format_to(static_cstring_base& output, const char* p_format)
{
	legacy_format_append(output, p_format);
}

template<typename T, typename... Rest>
void legacy_format_to(static_cstring_base& output, const char* p_format,
	T&& first, Rest&&... rest)
{
	const char* p_placeholder = strstr(p_format, "{}");
	if (!p_placeholder)
	{
		legacy_format_append(output, p_format);
		return;
	}
	output.append(p_format, static_cast<size_t>(p_placeholder - p_format));
	legacy_format_append(output, first);
	legacy_format_to(output, p_placeholder + 2, rest...);
}

template<typename Result, typename... Args>
Result legacy_make_format(cstring_view text, Args&&... args)
{
	static_cstring<KOTEK_DEF_LEGACY_STRING_CAPACITY> format_text;
	format_text.assign(text.data(), text.size());
	Result output;
	legacy_format_to(output, format_text.c_str(), args...);
	return output;
}

template<typename... Args>
cstring format(const cstring_view& text, Args&&... args) noexcept
{
	return legacy_make_format<cstring>(text, args...);
}

template<size_t Size = 64, typename... Args>
static_cstring<Size> static_format(const cstring_view& text, Args&&... args) noexcept
{
	return legacy_make_format<static_cstring<Size>>(text, args...);
}

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
