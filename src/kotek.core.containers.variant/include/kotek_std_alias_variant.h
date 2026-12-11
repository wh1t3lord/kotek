#pragma once

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

#if !defined(KOTEK_USE_LEGACY_COMPILER) && defined(KOTEK_USE_NOT_CUSTOM_LIBRARY)
	#include <variant>
#else
#endif

#if defined(KOTEK_USE_LEGACY_COMPILER)
	#include "kotek_std_alias_static_variant_legacy.h"
#elif defined(KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS)
	#include <etl/variant.h>
#else
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY
template <typename... Args>
using variant = std::variant<Args...>;
#else
#endif

#if !defined(KOTEK_USE_LEGACY_COMPILER) && defined(KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS)
template <typename... Args>
using static_variant = etl::variant<Args...>;

template <typename Type, typename... Args>
constexpr bool holds_alternative(const static_variant<Args...>& value) noexcept
{
	return etl::holds_alternative<Type>(value);
}

template <typename Type, typename... Args>
decltype(auto) get(static_variant<Args...>& value) noexcept
{
	return etl::get<Type>(value);
}

template <typename Type, typename... Args>
decltype(auto) get(const static_variant<Args...>& value) noexcept
{
	return etl::get<Type>(value);
}
#else
#endif

KOTEK_END_NAMESPACE_KTK

template <typename... Args>
using variant_t = KUN_KOTEK KUN_KTK variant<Args...>;

template <typename... Args>
using static_variant_t = KUN_KOTEK KUN_KTK static_variant<Args...>;

KOTEK_END_NAMESPACE_KOTEK

#if defined(KOTEK_USE_LIBRARY_TYPE_EMB) && \
	defined(KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS)

	#define ktk_variant kun_kotek kun_ktk static_variant
	#define KTK_VARIANT kun_kotek kun_ktk static_variant
	#define ktkVariant kun_kotek kun_ktk static_variant

#else

	#define ktk_variant kun_kotek kun_ktk variant
	#define KTK_VARIANT kun_kotek kun_ktk variant
	#define ktkVariant kun_kotek kun_ktk variant

#endif