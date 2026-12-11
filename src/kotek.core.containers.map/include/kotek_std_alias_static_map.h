#pragma once

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>
#include <kotek.core.memory.cpu/include/kotek_core_memory_cpu.h>

#ifdef KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS
	#include <etl/flat_map.h>
#else
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#ifdef KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS
template <class K, class V, size_t Size>
using static_map = etl::flat_map<K, V, Size>;
#else
#endif

KOTEK_END_NAMESPACE_KTK

#ifdef KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS
template <class K, class V, size_t Size>
using static_map_t = KUN_KOTEK KUN_KTK static_map<K, V, Size>;
#endif

KOTEK_END_NAMESPACE_KOTEK