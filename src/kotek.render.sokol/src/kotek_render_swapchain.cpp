#include "../include/kotek_render_swapchain.h"
#include "../include/kotek_render_device.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	ktkRenderSwapchain::ktkRenderSwapchain(void) {}
	ktkRenderSwapchain::~ktkRenderSwapchain(void) {}

	void ktkRenderSwapchain::Initialize(KUN_CORE ktkIRenderDevice* p_render_device)
	{
		auto* p_device = static_cast<ktkRenderDevice*>(p_render_device);
		if (p_device)
			p_device->Set_Swapchain(this);
	}

	void ktkRenderSwapchain::Shutdown(KUN_CORE ktkIRenderDevice* p_render_device)
	{
		auto* p_device = static_cast<ktkRenderDevice*>(p_render_device);
		if (p_device)
			p_device->Set_Swapchain(nullptr);
	}

	void ktkRenderSwapchain::Resize(KUN_CORE ktkIRenderDevice* p_render_device,
		int width, int height, bool vsync)
	{
		auto* p_device = static_cast<ktkRenderDevice*>(p_render_device);
		if (p_device)
		{
			p_device->Set_VSyncEnabled(vsync);
			p_device->Resize_Backbuffer(width, height);
		}
	}

	void ktkRenderSwapchain::Present(KUN_CORE ktkMainManager*,
		KUN_CORE ktkIRenderDevice* p_render_device)
	{
		auto* p_device = static_cast<ktkRenderDevice*>(p_render_device);
		if (p_device)
			p_device->Present();
	}
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
