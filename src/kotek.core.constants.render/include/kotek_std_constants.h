#pragma once

#include <stddef.h>

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

KOTEK_BEGIN_NAMESPACE_KOTEK
/* SHARED CONSTANTS AMONG ALL GAPIs and their implementations */
static const unsigned char kRender_Buffer_InvalidID =
	static_cast<unsigned char>(-1);
static const size_t kRender_Offset_Invalid = static_cast<size_t>(-1);
KOTEK_END_NAMESPACE_KOTEK
