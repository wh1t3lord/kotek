#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>
#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>

#if defined(KOTEK_DEBUG) && defined(KOTEK_USE_ASSERT_STDERR_ROUTING) && \
	defined(KOTEK_PLATFORM_WINDOWS)
#include <crtdbg.h>
#include <Windows.h>

// Every implicitly/explicitly loaded module has an independent CRT debug-block
// list in MTd builds. CLI/CI runs disable those lists in each DLL, not only in
// kotek.exe, so valid cross-module frees cannot poison them or flood shutdown.
// Native debugging deliberately keeps the stock per-module tracker enabled.
BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		_CrtSetDbgFlag(_CrtSetDbgFlag(_CRTDBG_REPORT_FLAG) &
			~_CRTDBG_ALLOC_MEM_DF & ~_CRTDBG_LEAK_CHECK_DF);
		_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
		_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
		_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
	}

	return TRUE;
}
#endif
