#pragma once

#include <kotek.core.types.numerics/include/kotek_core_types_numerics.h>
#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>
#include "kotek_memory_tracker.h"

#include <cstring>

#if defined(KOTEK_USE_MEMORY_LEAK_DETECTION_CRT) && \
	!defined(KOTEK_USE_MEMORY_TRACKER)
	#ifdef KOTEK_PLATFORM_WINDOWS
		#define _CRTDBG_MAP_ALLOC
		#define _CRTDBG_MAP_ALLOC_NEW
		#include <crtdbg.h>
		#include <assert.h>
	#endif
#endif

#ifdef KOTEK_USE_MEMORY_ALLOCATOR_CPU_MIMALLOC
	#include <mimalloc.h>
#endif

#ifdef KOTEK_USE_MEMORY_ALLOCATOR_CPU_MIMALLOC
	#define KOTEK_USE_MEMORY_ALLOCATOR_CLASS mi_stl_allocator
#else
	#define KOTEK_USE_MEMORY_ALLOCATOR_CLASS std::allocator
#endif

#include "offsetAllocator.hpp"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
namespace memory
{
	void free(void* pointer);
	void* malloc(kun_ktk size_t size);
	void* calloc(kun_ktk size_t count, kun_ktk size_t size);
	void* realloc(void* pointer, kun_ktk size_t newsize);
	char* strdup(const char* str);

	void* expand(void* pointer, kun_ktk size_t newsize);
	char* strndup(const char* str, size_t n);
	void* memcpy(void* p_dest, void* p_src, kun_ktk size_t count);
	void* memcpy(void* p_dest, const void* p_src, kun_ktk size_t count);
	void* memset(void* p_dest, int value, kun_ktk size_t bytes);
} // namespace memory

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
