#pragma once

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

#include <cstdint>

#if !defined(KOTEK_USE_LEGACY_COMPILER) && defined(KOTEK_USE_NOT_CUSTOM_LIBRARY)
	#include <any>
#else
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

using handle = uintptr_t;
using handle_t = handle;

#if !defined(KOTEK_USE_LEGACY_COMPILER) && defined(KOTEK_USE_NOT_CUSTOM_LIBRARY)
using any = std::any;
#else
#endif

KOTEK_END_NAMESPACE_KTK

#if !defined(KOTEK_USE_LEGACY_COMPILER)
using any_t = KUN_KOTEK KUN_KTK any;
#endif
using handle_t = KUN_KOTEK KUN_KTK handle_t;

KOTEK_END_NAMESPACE_KOTEK
