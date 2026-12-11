#pragma once

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace bgfx
{
	class ktkRenderSwapchain : public KUN_CORE ktkIRenderSwapchain
	{
	public:
		ktkRenderSwapchain(void);
		~ktkRenderSwapchain(void);

		void Initialize(KUN_CORE ktkIRenderDevice* p_render_device) override;

		void Shutdown(KUN_CORE ktkIRenderDevice* p_render_device) override;

		void Resize(KUN_CORE ktkIRenderDevice* p_render_device, int width,
			int height, bool vsync) override;

		void Present(KUN_CORE ktkMainManager* p_main_manager,
			KUN_CORE ktkIRenderDevice* p_render_device) override;
	};
} // namespace gl
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK