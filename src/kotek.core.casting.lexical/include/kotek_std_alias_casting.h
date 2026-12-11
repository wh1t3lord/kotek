#pragma once

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

#ifdef KOTEK_USE_BOOST_LIBRARY
	#include <boost/lexical_cast.hpp>
#elif defined(KOTEK_USE_STD_LIBRARY)
	#include <type_traits>
	#include <cstdlib>
	#include <kotek.core.types.string/include/kotek_core_types_string.h>
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#if defined(KOTEK_USE_LEGACY_COMPILER)
namespace detail
{
	template <typename T, typename Enable = void>
	struct lexical_cast_converter;

	template <typename T>
	struct lexical_cast_converter<T, typename std::enable_if<
		std::is_integral<T>::value>::type>
	{
		static T convert(const char* p_text)
		{
			return static_cast<T>(std::strtoll(p_text, nullptr, 10));
		}
	};

	template <typename T>
	struct lexical_cast_converter<T, typename std::enable_if<
		std::is_floating_point<T>::value>::type>
	{
		static T convert(const char* p_text)
		{
			return static_cast<T>(std::strtod(p_text, nullptr));
		}
	};
}

template <typename T>
T lexical_cast(const char* p_text)
{
	return detail::lexical_cast_converter<T>::convert(p_text);
}

template <typename T>
T lexical_cast(char* p_text)
{
	return lexical_cast<T>(const_cast<const char*>(p_text));
}

template <typename T>
T lexical_cast(char value)
{
	const char text[2] = {value, '\0'};
	return lexical_cast<T>(text);
}

template <typename T>
T lexical_cast(const cstring& text)
{
	return lexical_cast<T>(text.c_str());
}
#else
template <typename T, typename S>
T lexical_cast(const S& args)
{
#ifdef KOTEK_USE_BOOST_LIBRARY
	return boost::lexical_cast<T, S>(args);
#elif defined(KOTEK_USE_STD_LIBRARY)
	if constexpr (std::is_arithmetic_v<T>)
	{
		if constexpr (std::is_integral_v<T>)
		{
			const char* p_in = nullptr;

			if constexpr (std::is_pointer_v<S>)
				p_in = args;
			else if constexpr (std::is_same_v<std::decay_t<S>, char>)
				p_in = &args;
			else
				p_in = args.c_str();

			return static_cast<T>(std::atoi(p_in));
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			const char* p_in = nullptr;

			if constexpr (std::is_pointer_v<S>)
				p_in = args;
			else if constexpr (std::is_same_v<std::decay_t<S>, char>)
				p_in = &args;
			else
				p_in = args.c_str();

			return static_cast<T>(std::atof(p_in));
		}
		else
		{
			static_assert(
				false,
				"provide implementation for your custom type"
			);
		}
	}
	else
	{
		static_assert(
			false, "provide implementation for your custom type"
		);
	}

	return T();
#else
	#error not implemented
#endif
}
#endif

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
