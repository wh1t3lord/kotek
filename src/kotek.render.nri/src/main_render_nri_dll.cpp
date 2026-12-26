#include "../include/kotek_render_nri.h"
#include "../include/kotek_render_device.h"
#include "../include/kotek_render_geometry_manager.h"
#include "../include/kotek_render_resource_manager.h"
#include "../include/kotek_render_swapchain.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
bool InitializeModule_Render_NRI(kun_core ktkMainManager* p_main_manager)
{
	auto* p_engine_config = p_main_manager->Get_EngineConfig();

	auto version = p_engine_config->GetRendererVersionEnum();

	p_engine_config->SetFeatureStatus(version, true);

	nri::ktkRenderDevice* p_render_device = new nri::ktkRenderDevice();
	nri::ktkRenderResourceManager* p_render_resource_manager =
		new nri::ktkRenderResourceManager(p_render_device, p_main_manager);
	nri::ktkRenderSwapchain* p_render_swapchain =
		new nri::ktkRenderSwapchain();
	nri::ktkRenderGeometryManager* p_geometry_manager =
		new nri::ktkRenderGeometryManager();

	p_main_manager->setRenderDevice(p_render_device);
	p_main_manager->setRenderSwapchainManager(p_render_swapchain);
	p_main_manager->SetRenderResourceManager(p_render_resource_manager);
	p_main_manager->SetRenderGeometryManager(p_geometry_manager);

	if (p_main_manager->Get_Splash())
	{
		p_main_manager->Get_Splash()->Set_Text("loading complete!");
		p_main_manager->Get_Splash()->Set_Progress(-1.0f);
	}

	// todo: wut, too expensive better to use task manager...
	kun_kotek kun_ktk kun_mt thread close_splash(
		[p_main_manager]()
		{
			kun_kotek kun_ktk kun_mt this_thread::sleep_for(
				kun_kotek kun_ktk chrono::milliseconds(700));

			if (p_main_manager)
			{
				kun_kotek kun_core ktkIWindowSplash* p_window =
					p_main_manager->Get_Splash();

				if (p_window)
				{
					p_window->Hide();
				}
			}
		});

	close_splash.detach();

	auto* p_active_window =
		p_main_manager->Get_WindowManager()->Get_ActiveWindow();

	p_active_window->Initialize(
		version, p_engine_config->GetEngineFeatureRendererVendor());

	// task K23 window-mode flags, applied right after creation:
	// --headless hides the window (rendering and logic keep running),
	// --fullscreen switches it to the configured monitor
	if (p_engine_config->Is_Headless())
	{
		p_active_window->HideWindow();
	}

	if (p_engine_config->Is_FullscreenMode())
	{
		p_active_window->Set_Fullscreen(true);
	}

	// TODO: load from user settings
	p_render_device->SetWidth(
		p_main_manager->Get_WindowManager()->ActiveWindow_GetWidth());
	p_render_device->SetHeight(
		p_main_manager->Get_WindowManager()->ActiveWindow_GetHeight());

	p_render_device->Initialize(p_main_manager);

	if (p_render_device->Is_Created() == false)
	{
		// no D3D12 adapter (or an SDK mismatch): leave no half-registered
		// state behind and let the dispatcher report the init failure —
		// the bgfx default path is untouched by this
		p_main_manager->setRenderDevice(nullptr);
		p_main_manager->SetRenderResourceManager(nullptr);
		p_main_manager->setRenderSwapchainManager(nullptr);
		p_main_manager->SetRenderGeometryManager(nullptr);

		delete p_render_device;
		delete p_render_resource_manager;
		delete p_render_swapchain;
		delete p_geometry_manager;

		return false;
	}

	p_render_swapchain->Initialize(p_render_device);
	p_render_resource_manager->Initialize(p_render_device,
		p_render_swapchain, p_engine_config->Get_VideoMemoryForInitialize());
	p_geometry_manager->Initialize(p_render_device);

	p_main_manager->SetRenderResourceManager(p_render_resource_manager);

	KOTEK_MESSAGE("render module is initialized");

	return true;
}

bool ShutdownModule_Render_NRI(kun_core ktkMainManager* p_main_manager)
{
	p_main_manager->getRenderDevice()->GPUFlush();

	KUN_CORE ktkIGameManager* p_game_manager = p_main_manager->GetGameManager();
	if (p_game_manager)
	{
		auto* p_renderer = p_game_manager->GetRenderer();

		if (p_renderer)
		{
			p_renderer->Shutdown();
		}
	}

	p_main_manager->getRenderSwapchainManager()->Shutdown(
		p_main_manager->getRenderDevice());

	p_main_manager->GetRenderResourceManager()->Shutdown(
		p_main_manager->getRenderDevice());

	// the geometry manager releases every live buffer/pipeline while the
	// device is still alive (the GPU is flushed above)
	nri::ktkRenderGeometryManager* p_geometry_manager =
		dynamic_cast<nri::ktkRenderGeometryManager*>(
			p_main_manager->GetRenderGeometryManager());

	KOTEK_ASSERT(p_geometry_manager,
		"you must get a valid point of nri::ktkRenderGeometryManager "
		"(otherwise it is impossible situation and something went "
		"really wrong)");

	p_geometry_manager->Shutdown();

	p_main_manager->getRenderDevice()->Shutdown();

	nri::ktkRenderDevice* p_render_device =
		dynamic_cast<nri::ktkRenderDevice*>(p_main_manager->getRenderDevice());
	nri::ktkRenderResourceManager* p_render_resource_manager =
		dynamic_cast<nri::ktkRenderResourceManager*>(
			p_main_manager->GetRenderResourceManager());
	nri::ktkRenderSwapchain* p_render_swapchain =
		dynamic_cast<nri::ktkRenderSwapchain*>(
			p_main_manager->getRenderSwapchainManager());

	KOTEK_ASSERT(p_render_device,
		"you must get a valid point of nri::ktkRenderDevice (otherwise "
		"it is impossible situation and something went really wrong)");
	KOTEK_ASSERT(p_render_resource_manager,
		"you must get a valid point of nri::ktkRenderResourceManager "
		"(otherwise it is impossible situation and something went "
		"really wrong)");
	KOTEK_ASSERT(p_render_swapchain,
		"you must get a valid point of nri::ktkRenderSwapchain "
		"(otherwise it is impossible situation and something went "
		"really wrong)");

	delete p_render_device;
	delete p_render_resource_manager;
	delete p_render_swapchain;
	delete p_geometry_manager;

	p_main_manager->setRenderDevice(nullptr);
	p_main_manager->SetRenderResourceManager(nullptr);
	p_main_manager->setRenderSwapchainManager(nullptr);
	p_main_manager->SetRenderGeometryManager(nullptr);

	return true;
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
