#include "../include/kotek_render_swapchain.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
KOTEK_BEGIN_NAMESPACE_RENDER_BGFX
ktkRenderSwapchain::ktkRenderSwapchain(void) {}
ktkRenderSwapchain::~ktkRenderSwapchain(void) {}

void ktkRenderSwapchain::Initialize(KUN_CORE ktkIRenderDevice* p_render_device) {}

void ktkRenderSwapchain::Shutdown(KUN_CORE ktkIRenderDevice* p_render_device) {}

void ktkRenderSwapchain::Resize(
	KUN_CORE ktkIRenderDevice* p_render_device, int width, int height,
	bool vsync)
{
	::bgfx::reset(static_cast<uint32_t>(width), static_cast<uint32_t>(height),
		vsync ? BGFX_RESET_VSYNC : 0);
}

void ktkRenderSwapchain::Present(KUN_CORE ktkMainManager* p_main_manager,
	KUN_CORE ktkIRenderDevice* p_render_device)
{
	::bgfx::frame();
}

KOTEK_END_NAMESPACE_RENDER_BGFX
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
