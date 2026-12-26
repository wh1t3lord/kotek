#pragma once

#include <kotek.core.types.numerics/include/kotek_core_types_numerics.h>
#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

#include <atomic>

// Native Windows diagnostics use one bounded, OS-backed registry per process.
// These capacities are deliberately compile-time constants: tracking itself
// never allocates from the heap that it observes.
#define KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS 65536
#define KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH 12
#define KOTEK_DEF_MEMORY_TRACKER_MODULE_NAME_LENGTH 48
#define KOTEK_DEF_MEMORY_TRACKER_REPORT_LIMIT 64
#define KOTEK_DEF_MEMORY_TRACKER_LEAK_EXIT_CODE 70

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
namespace memory
{
	enum class ktkMemoryAllocationKind : uint8_t
	{
		kNew,
		kNewArray,
		kMalloc,
		kCalloc,
		kRealloc,
		kStrdup,
		kAlignedNew,
		kAlignedNewArray
	};

	struct ktkMemoryAllocationCounter
	{
		ktkMemoryAllocationCounter()
			: new_count(0), new_brackets_count(0), delete_count(0),
			  delete_brackets_count(0), allocation_count(0), current_process(0)
		{
			module_name[0] = '\0';
		}
		~ktkMemoryAllocationCounter() {}

		std::atomic<int32_t> new_count;
		std::atomic<int32_t> new_brackets_count;
		std::atomic<int32_t> delete_count;
		std::atomic<int32_t> delete_brackets_count;
		std::atomic<int32_t> allocation_count;
		size_t current_process;
		char module_name[512];
	};

	struct ktkMemoryTrackerSnapshot
	{
		uint64_t live_count;
		uint64_t live_bytes;
		uint64_t total_allocations;
		uint64_t total_frees;
		uint64_t unknown_frees;
		uint64_t overflow_count;
		uint64_t error_count;
		uint64_t unloaded_module_leaks;
		uint32_t attached_modules;
	};

	ktkMemoryAllocationCounter* get_counter();
	uint64_t get_live_allocation_count();
	bool get_tracker_snapshot(ktkMemoryTrackerSnapshot* p_snapshot);
	void printLeaks();
	void report_crash();

	namespace detail
	{
		void early_initialize(const void* p_module_address, bool process_owner,
			bool module_runtime);
		void process_exit();
		void module_exit();
	}
} // namespace memory

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
