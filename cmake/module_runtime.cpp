#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>
#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>
#if defined(KOTEK_USE_MEMORY_TRACKER)
	#define KOTEK_MEMORY_TRACKER_MODULE_RUNTIME
#endif
#include <kotek.core.memory.cpu/include/kotek_memory_crt.h>

#if defined(KOTEK_DEBUG) && defined(KOTEK_PLATFORM_WINDOWS)
#include <Windows.h>

// Every loaded module applies the same process-heap policy. Assertion dialogs
// and CLI stderr routing remain independent of allocation-block tracking.
// K27's first C++ owner initializes tracking above; its destructor runs after
// this module's other global destructors on every DLL unload.
BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		ktkMemoryDisablePerModuleDebugHeap();
	#ifdef KOTEK_USE_ASSERT_STDERR_ROUTING
		_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
		_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
	#endif
	}

	return TRUE;
}
#endif
