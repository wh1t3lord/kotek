#pragma once

#if defined(KOTEK_PLATFORM_WINDOWS)
	#if defined(KOTEK_DEBUG)
		#include <crtdbg.h>

// Static CRT builds share the process heap, but each module otherwise owns a
// debug-block list. Cross-module frees poison those lists. Disable only that
// tracking; assertion dialogs, debugger breaks and CLI stderr routing remain
// independent and unchanged.
static void ktkMemoryDisablePerModuleDebugHeap(void)
{
	_CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) &
		~_CRTDBG_ALLOC_MEM_DF & ~_CRTDBG_LEAK_CHECK_DF);
}
	#endif

	#if defined(KOTEK_USE_MEMORY_TRACKER)
		#include "kotek_memory_tracker.h"
	#endif

static void ktkMemoryEarlyRuntimePolicy(void)
{
	#if defined(KOTEK_DEBUG)
	ktkMemoryDisablePerModuleDebugHeap();
	#endif

	#if defined(KOTEK_USE_MEMORY_TRACKER) && \
		(defined(KOTEK_MEMORY_TRACKER_PROCESS_OWNER) || \
			defined(KOTEK_MEMORY_TRACKER_MODULE_RUNTIME))
	static const char module_anchor = 0;
	KUN_KOTEK KUN_KTK memory::detail::early_initialize(&module_anchor,
	#if defined(KOTEK_MEMORY_TRACKER_PROCESS_OWNER)
		true,
	#else
		false,
	#endif
	#if defined(KOTEK_MEMORY_TRACKER_MODULE_RUNTIME)
		true);
	#else
		false);
	#endif
	#endif
}

	#if defined(KOTEK_USE_MEMORY_TRACKER) && \
		(defined(KOTEK_MEMORY_TRACKER_PROCESS_OWNER) || \
			defined(KOTEK_MEMORY_TRACKER_MODULE_RUNTIME))
// A C initializer is too early when the CRT allocation symbols are replaced:
// even CRT setup routines may allocate through them. The first ordinary C++
// owner runs after CRT initialization, while its destructor still provides the
// required post-main/post-module-global leak checkpoint.
class ktkMemoryTrackerLifetime
{
public:
	ktkMemoryTrackerLifetime() { ktkMemoryEarlyRuntimePolicy(); }
	~ktkMemoryTrackerLifetime()
	{
	#if defined(KOTEK_MEMORY_TRACKER_PROCESS_OWNER)
		KUN_KOTEK KUN_KTK memory::detail::process_exit();
	#else
		KUN_KOTEK KUN_KTK memory::detail::module_exit();
	#endif
	}
};

	#if defined(_MSC_VER)
		#pragma init_seg(compiler)
	#endif
static ktkMemoryTrackerLifetime g_memory_tracker_lifetime;
	#endif

	#if defined(_MSC_VER) && defined(KOTEK_DEBUG) && \
		!defined(KOTEK_USE_MEMORY_TRACKER)
		#pragma section(".CRT$XIC", read)
// Keep the original non-tracker K9 path unchanged, including on v120. The
// native tracker above deliberately uses a normal C++ owner instead.
__declspec(allocate(".CRT$XIC")) static void (*const ktkMemoryEarlyHeapPolicy)(
	void) = ktkMemoryDisablePerModuleDebugHeap;
	#endif
#endif
