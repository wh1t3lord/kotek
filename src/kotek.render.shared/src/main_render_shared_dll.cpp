#include "../include/kotek_render_shared.h"
#include <kotek.core.main_manager/include/kotek_plugin_invoke.h>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
bool InitializeModule_Render_Shared(KUN_CORE ktkMainManager* p_main_manager)
{
#if defined(KOTEK_USE_BGFX) && !defined(KOTEK_USE_RENDER_SOKOL)
	KOTEK_INVOKE_MODULE(
		INIT, RENDER, InitializeModule_Render_Shared_BGFX, p_main_manager);
#endif

	return true;
}

bool ShutdownModule_Render_Shared(KUN_CORE ktkMainManager* p_main_manager)
{
#if defined(KOTEK_USE_BGFX) && !defined(KOTEK_USE_RENDER_SOKOL)
	KOTEK_INVOKE_MODULE(
		SHUTDOWN, RENDER, ShutdownModule_Render_Shared_BGFX, p_main_manager);
#endif

	return true;
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
