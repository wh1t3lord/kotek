#pragma once

#if defined(KOTEK_USE_BGFX) && !defined(KOTEK_USE_RENDER_SOKOL)
	#include <kotek.render.shared.bgfx/include/kotek_render_shared_bgfx.h>
#endif

#include "kotek_render_data_types.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE
class ktkMainManager;
KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
bool InitializeModule_Render_Shared(KUN_CORE ktkMainManager*);
bool ShutdownModule_Render_Shared(KUN_CORE ktkMainManager*);
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK