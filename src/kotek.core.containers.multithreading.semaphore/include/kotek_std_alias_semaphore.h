#pragma once

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

#if !defined(KOTEK_USE_LEGACY_COMPILER) && \
	defined(KOTEK_USE_NOT_CUSTOM_LIBRARY) && \
	(!defined(KOTEK_USE_CPP_STANDARD) || (KOTEK_USE_CPP_STANDARD >= 20))
	#include <semaphore>
#else
#endif

// TODO: implement some functionality here
KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

KOTEK_BEGIN_NAMESPACE_MT
#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY
#else
#endif
KOTEK_END_NAMESPACE_MT

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK