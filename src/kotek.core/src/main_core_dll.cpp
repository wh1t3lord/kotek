#include "../include/kotek_core.h"
#include <kotek.core.main_manager/include/kotek_plugin_invoke.h>
#include <kotek.core.main_manager/include/kotek_core_main_manager.h>
#include <kotek.core.api/include/kotek_api_no_std.h>

void RegisterTests_Testing_ForModule_Core(void);

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

void RegisterTests_FilesystemStatic_ForModule_Core(void);
void RegisterTests_EngineConfig_ForModule_Core(void);

bool RegisterCommands(ktkMainManager* p_manager) noexcept
{
	if (p_manager->Get_Splash())
	{
		p_manager->Get_Splash()->Set_Text("[core]: init [registercommands]");
		p_manager->Get_Splash()->Set_Progress();
	}

	return true;
}

void RegisterAllTests(void)
{
	// tests are a static-linkage feature: test registrars instantiate
	// concrete classes from feature modules directly, which is forbidden in
	// PLUGIN mode (no link edges between plugin dlls)
#if defined(KOTEK_USE_TESTS) && !defined(KOTEK_USE_LINKAGE_PLUGIN)
	RegisterTests_String_ForModule_Containers_String();
	::RegisterTests_Testing_ForModule_Core();
	// Both TUs need a referenced registrar: the large modern suite and the
	// portable static-path suite otherwise dead-strip independently.
#if !defined(KOTEK_USE_LEGACY_TEST_HARNESS)
	#if defined(KOTEK_USE_STD_LIBRARY_DYNAMIC_CONTAINERS)
		RegisterTests_Filesystem_ForModule_Core();
	#endif
#endif
	RegisterTests_FilesystemStatic_ForModule_Core();
	RegisterTests_EngineConfig_ForModule_Core();
	RegisterTests_Math_ForModule_Core();
	RegisterTests_Translation_ForModule_Enum_Core();
#if !defined(KOTEK_USE_LEGACY_TEST_HARNESS)
	RegisterTests_Json_ForModule_Core();
	RegisterTests_JsonOwn_ForModule_Core();
#endif
#if !defined(KOTEK_USE_LEGACY_COMPILER)
	RegisterTests_JsonKeyCodec_ForModule_Core();
	RegisterTests_String_ForModule_Core();
#endif
	RegisterTests_Input_ForModule_Core();
	RegisterTests_InputWinApi_ForModule_Core();
#if !defined(KOTEK_USE_LEGACY_TEST_HARNESS)
	RegisterTests_Utility_ForModule_Core();
#if defined(KOTEK_USE_STD_LIBRARY_HYBRID_CONTAINERS)
	RegisterTests_Container_Vector_Core();
	RegisterTests_Containers_Hybrid_ForModule_Core();
#endif
	#if defined(KOTEK_USE_STD_LIBRARY_HYBRID_CONTAINERS)
		RegisterTests_Container_Unordered_Set_Core();
	#endif
	RegisterTests_PluginOverride_ForModule_Core();
#if !defined(KOTEK_USE_WINDOWS_XP)
	RegisterTests_MathBackends_ForModule_Core();
#endif
#if defined(KOTEK_USE_RENDER_NRI)
	RegisterTests_RenderNRI_ForModule_Core();
#endif
#endif
	RegisterTests_MemoryCpu_ForModule_Core();
#endif
}

bool InitializeModule_Core(ktkMainManager* p_manager)
{
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Engine_Config, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Memory, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Enum, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_API, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Math, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Casting, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Constants, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Defines, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Console, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Containers, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_FileSystem, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Log, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Format, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Profilers, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_OS, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Window_Manager, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Utility, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_ECS, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Input, p_manager);
	KOTEK_INVOKE_MODULE(INIT, CORE, InitializeModule_Core_Main_Manager, p_manager);

	RegisterCommands(p_manager);

	return true;
}

bool SerializeModule_Core(ktkMainManager* p_manager)
{
	KOTEK_INVOKE_MODULE(SERIALIZE, CORE, SerializeModule_Core_Engine_Config, p_manager);

	return true;
}

bool DeserializeModule_Core(ktkMainManager* p_manager)
{
	if (p_manager->Get_Splash())
	{
		p_manager->Get_Splash()->Set_Text("[core]: deserialize [core]");
		p_manager->Get_Splash()->Set_Progress();
	}

	//DeserializeModule_Core_Engine_Config(p_manager);

	return true;
}

bool ShutdownModule_Core(ktkMainManager* p_manager)
{
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Enum, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Math, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_API, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Casting, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Constants, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Defines, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Console, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Containers, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_FileSystem, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Format, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Profilers, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_OS, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Window_Manager, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_ECS, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Input, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Utility, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Engine_Config, p_manager);

	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Main_Manager, p_manager);
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Memory, p_manager);
	// Logging is the final core service: every other module may still emit
	// diagnostics during its own teardown.
	KOTEK_INVOKE_MODULE(SHUTDOWN, CORE, ShutdownModule_Core_Log, p_manager);

	return true;
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
