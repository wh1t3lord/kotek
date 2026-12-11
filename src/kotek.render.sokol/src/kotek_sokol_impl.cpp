#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#define SOKOL_IMPL
	#define SOKOL_D3D11
	#define SOKOL_IMGUI_NO_SOKOL_APP
	#include <d3d11.h>
	#include <sokol_gfx.h>
	#include <util/sokol_imgui.h>
#endif
