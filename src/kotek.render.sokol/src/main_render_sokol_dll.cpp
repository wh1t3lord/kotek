#include "../include/kotek_render_sokol.h"
#include "../include/kotek_render_device.h"
#include "../include/kotek_render_resource_manager.h"
#include "../include/kotek_render_swapchain.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER

bool InitializeModule_Render_SOKOL(kun_core ktkMainManager* p_main_manager)
{
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	KOTEK_ASSERT(p_main_manager, "a main manager is required");
	if (!p_main_manager)
		return false;

	auto* p_device = new sokol::ktkRenderDevice();
	auto* p_resource = new sokol::ktkRenderResourceManager();
	auto* p_swapchain = new sokol::ktkRenderSwapchain();
	p_main_manager->setRenderDevice(p_device);
	p_main_manager->SetRenderResourceManager(p_resource);
	p_main_manager->setRenderSwapchainManager(p_swapchain);

	auto* p_config = p_main_manager->Get_EngineConfig();
	auto* p_window_manager = p_main_manager->Get_WindowManager();
	auto* p_window = p_window_manager->Get_ActiveWindow();
	if (p_window && p_config)
	{
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		p_window->Initialize(kun_core eEngineSupportedRenderer::kOpenGL_3_3,
			p_config->GetEngineFeatureRendererVendor());
#else
		p_window->Initialize(p_config->GetRendererVersionEnum(),
			p_config->GetEngineFeatureRendererVendor());
#endif

		if (p_config->Is_Headless())
			p_window->HideWindow();
		if (p_config->Is_FullscreenMode())
			p_window->Set_Fullscreen(true);
	}

	p_device->SetWidth(p_window_manager->ActiveWindow_GetWidth());
	p_device->SetHeight(p_window_manager->ActiveWindow_GetHeight());
	p_device->Initialize(p_main_manager);
	p_swapchain->Initialize(p_device);
	p_resource->Initialize(p_device, p_swapchain);
	return p_device->Is_Initialized();
#else
	(void)p_main_manager;
	return true;
#endif
}

bool ShutdownModule_Render_SOKOL(kun_core ktkMainManager* p_main_manager)
{
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	if (!p_main_manager)
		return true;
	if (p_main_manager->GetGameManager() &&
		p_main_manager->GetGameManager()->GetRenderer())
		p_main_manager->GetGameManager()->GetRenderer()->Shutdown();

	auto* p_device = static_cast<sokol::ktkRenderDevice*>(
		p_main_manager->getRenderDevice());
	auto* p_resource = static_cast<sokol::ktkRenderResourceManager*>(
		p_main_manager->GetRenderResourceManager());
	auto* p_swapchain = static_cast<sokol::ktkRenderSwapchain*>(
		p_main_manager->getRenderSwapchainManager());
	if (p_resource)
		p_resource->Shutdown(p_device);
	if (p_swapchain)
		p_swapchain->Shutdown(p_device);
	if (p_device)
		p_device->Shutdown();
	delete p_resource;
	delete p_swapchain;
	delete p_device;
	p_main_manager->setRenderDevice(nullptr);
	p_main_manager->SetRenderResourceManager(nullptr);
	p_main_manager->setRenderSwapchainManager(nullptr);
#endif
	return true;
}

KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
