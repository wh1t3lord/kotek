#pragma once

#include <kotek.core.containers.hash/include/kotek_core_containers_hash.h>
#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>
#include <kotek.core.memory.cpu/include/kotek_core_memory_cpu.h>

#if defined(KOTEK_USE_STD_LIBRARY_DYNAMIC_CONTAINERS)
	#ifdef KOTEK_USE_BOOST_LIBRARY
		#include <boost/unordered_set.hpp>
	#elif defined(KOTEK_USE_STD_LIBRARY)
		#include <unordered_set>
	#else
	#endif
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#if defined(KOTEK_USE_STD_LIBRARY_DYNAMIC_CONTAINERS)
	#ifdef KOTEK_USE_BOOST_LIBRARY
template <class Key, size_t NotInUseArgument = 0, class Hash = hash<Key>,
	class Predicate = std::equal_to<Key>,
	class Allocator = KOTEK_USE_MEMORY_ALLOCATOR_CLASS<Key>>
using unordered_set = boost::unordered_set<Key, Hash, Predicate, Allocator>;
	#elif defined(KOTEK_USE_STD_LIBRARY)
template <class Key, size_t NotInUseArgument = 0, class Hash = hash<Key>,
	class Predicate = std::equal_to<Key>,
	class Allocator = KOTEK_USE_MEMORY_ALLOCATOR_CLASS<Key>>
using unordered_set = std::unordered_set<Key, Hash, Predicate, Allocator>;
	#else
	#endif
#endif

KOTEK_END_NAMESPACE_KTK

#if defined(KOTEK_USE_STD_LIBRARY_DYNAMIC_CONTAINERS)
template <class Key, size_t NotInUseArgument = 0,
	class Hash = KUN_KOTEK KUN_KTK hash<Key>,
	class Predicate = std::equal_to<Key>,
	class Allocator = KOTEK_USE_MEMORY_ALLOCATOR_CLASS<Key>>
using unordered_set_t = KUN_KOTEK KUN_KTK
	unordered_set<Key, NotInUseArgument, Hash, Predicate, Allocator>;
#endif

KOTEK_END_NAMESPACE_KOTEK