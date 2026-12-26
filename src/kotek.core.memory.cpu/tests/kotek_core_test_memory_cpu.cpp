#include "../include/kotek_core_memory_cpu.h"
#include "../include/kotek_memory_crt.h"
#include <kotek.core.defines.static.tests/include/kotek_core_defines_static_tests.h>
#ifdef KOTEK_USE_TESTS
	#include <kotek.core.testing/include/kotek_core_testing.h>
#endif

#if defined(KOTEK_USE_MEMORY_TRACKER) && defined(KOTEK_PLATFORM_WINDOWS)
extern "C" void* __cdecl _malloc_base(size_t);
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

#ifdef KOTEK_USE_TESTS
	#ifdef KOTEK_USE_TESTS

TEST(KotekMemoryCpu, DebugHeapPolicyDisablesPerModuleBlockLists)
{
		#if defined(KOTEK_PLATFORM_WINDOWS)
	const int flags = _CrtSetDbgFlag(_CRTDBG_REPORT_FLAG);
	EXPECT_EQ(flags & (_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF), 0);
		#endif
}

TEST(KotekMemoryCpu, GlobalAllocationRoundTrips)
{
	int* p_scalar = new int(17);
	EXPECT_EQ(*p_scalar, 17);
	delete p_scalar;

	int* p_array = new int[8]{};
	EXPECT_EQ(p_array[7], 0);
	delete[] p_array;

		#if !defined(KOTEK_USE_LEGACY_COMPILER) && \
			(!defined(KOTEK_USE_CPP_STANDARD) || KOTEK_USE_CPP_STANDARD >= 17)
	int* p_aligned = static_cast<int*>(
		::operator new(sizeof(int), std::align_val_t(64)));
	*p_aligned = 23;
	EXPECT_EQ(*p_aligned, 23);
	EXPECT_EQ(reinterpret_cast<KUN_KOTEK uintptr_t>(p_aligned) % 64, 0u);
	::operator delete(static_cast<void*>(p_aligned), std::align_val_t(64));
		#endif

	int* p_nothrow = new (std::nothrow) int(31);
	ASSERT_NE(p_nothrow, nullptr);
	EXPECT_EQ(*p_nothrow, 31);
	delete p_nothrow;
}

		#if defined(KOTEK_USE_MEMORY_TRACKER) && defined(KOTEK_PLATFORM_WINDOWS)
TEST(KotekMemoryCpu, NativeTrackerCountsNewDeleteAndCAllocationFamilies)
{
	KUN_KOTEK KUN_KTK memory::ktkMemoryTrackerSnapshot initial = {};
	ASSERT_TRUE(KUN_KOTEK KUN_KTK memory::get_tracker_snapshot(&initial));
	ASSERT_NE(KUN_KOTEK KUN_KTK memory::get_counter(), nullptr);

	int* p_scalar = new int(9);
	EXPECT_EQ(KUN_KOTEK KUN_KTK memory::get_live_allocation_count(),
		initial.live_count + 1);
	delete p_scalar;
	EXPECT_EQ(KUN_KOTEK KUN_KTK memory::get_live_allocation_count(),
		initial.live_count);

	void* p_memory = KUN_KOTEK KUN_KTK memory::malloc(16);
	ASSERT_NE(p_memory, nullptr);
	EXPECT_EQ(KUN_KOTEK KUN_KTK memory::get_live_allocation_count(),
		initial.live_count + 1);
	p_memory = KUN_KOTEK KUN_KTK memory::realloc(p_memory, 4096);
	ASSERT_NE(p_memory, nullptr);
	EXPECT_EQ(KUN_KOTEK KUN_KTK memory::get_live_allocation_count(),
		initial.live_count + 1);
	KUN_KOTEK KUN_KTK memory::free(p_memory);
	EXPECT_EQ(KUN_KOTEK KUN_KTK memory::get_live_allocation_count(),
		initial.live_count);

	void* p_zeroed = KUN_KOTEK KUN_KTK memory::calloc(8, 4);
	ASSERT_NE(p_zeroed, nullptr);
	KUN_KOTEK KUN_KTK memory::free(p_zeroed);

	char* p_duplicate = KUN_KOTEK KUN_KTK memory::strdup("tracker");
	ASSERT_NE(p_duplicate, nullptr);
	EXPECT_STREQ(p_duplicate, "tracker");
	KUN_KOTEK KUN_KTK memory::free(p_duplicate);

	KUN_KOTEK KUN_KTK memory::ktkMemoryTrackerSnapshot final = {};
	ASSERT_TRUE(KUN_KOTEK KUN_KTK memory::get_tracker_snapshot(&final));
	EXPECT_EQ(final.live_count, initial.live_count);
	EXPECT_EQ(final.live_bytes, initial.live_bytes);
	EXPECT_EQ(final.overflow_count, initial.overflow_count);
	EXPECT_EQ(final.error_count, initial.error_count);
}

TEST(KotekMemoryCpu, NativeTrackerAcceptsPreRegistrationFrees)
{
	void* p_early =
		#if defined(KOTEK_DEBUG)
		_malloc_dbg(37, _NORMAL_BLOCK, nullptr, 0);
		#else
		_malloc_base(37);
		#endif
	ASSERT_NE(p_early, nullptr);

	KUN_KOTEK KUN_KTK memory::ktkMemoryTrackerSnapshot initial = {};
	ASSERT_TRUE(KUN_KOTEK KUN_KTK memory::get_tracker_snapshot(&initial));
	::free(p_early);

	KUN_KOTEK KUN_KTK memory::ktkMemoryTrackerSnapshot final = {};
	ASSERT_TRUE(KUN_KOTEK KUN_KTK memory::get_tracker_snapshot(&final));
	EXPECT_EQ(final.live_count, initial.live_count);
	EXPECT_EQ(final.unknown_frees, initial.unknown_frees + 1);
	EXPECT_EQ(final.error_count, initial.error_count);
}
		#else
TEST(KotekMemoryCpu, LegacyTrackerEntrypointsDoNotAllocate)
{
	EXPECT_EQ(KUN_KOTEK KUN_KTK memory::get_counter(), nullptr);
	KUN_KOTEK KUN_KTK memory::printLeaks();
}
		#endif

	#endif
#endif

void RegisterTests_MemoryCpu_ForModule_Core(void) {}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
