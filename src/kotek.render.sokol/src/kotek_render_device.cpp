#include "../include/kotek_render_device.h"
#include "../include/kotek_render_swapchain.h"

#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#define SOKOL_IMGUI_NO_SOKOL_APP
	#include <d3d11.h>
	#include <sokol_gfx.h>
	#include <util/sokol_imgui.h>
	#include <cstring>
#endif

#define KOTEK_DEF_RENDER_SOKOL_IMGUI_MAX_VERTICES 16384

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	ktkRenderDevice::ktkRenderDevice(void) :
		m_width{-1}, m_height{-1}, m_initialized{false},
		m_imgui_initialized{false}, m_p_d3d_device{}, m_p_d3d_context{},
		m_p_dxgi_swapchain{}, m_p_render_target_view{},
		m_p_depth_stencil_view{}, m_p_swapchain{}
	{
	}

	ktkRenderDevice::~ktkRenderDevice(void) {}

	void ktkRenderDevice::Initialize(KUN_CORE ktkMainManager* p_main_manager)
	{
		KOTEK_ASSERT(p_main_manager, "a main manager is required");
		KOTEK_ASSERT(this->m_width > 0 && this->m_height > 0,
			"call SetWidth/SetHeight before Initialize");
		if (!p_main_manager || this->m_width <= 0 || this->m_height <= 0 ||
			this->m_initialized)
			return;

		HWND output_window = nullptr;
		auto* p_window_manager = p_main_manager->Get_WindowManager();
		auto* p_window = p_window_manager
			? p_window_manager->Get_ActiveWindow() : nullptr;
		auto* p_os_data = p_window
			? static_cast<ktkWin32OSData*>(p_window->Get_OSData()) : nullptr;
		if (p_os_data)
			output_window = p_os_data->hWnd;
		KOTEK_ASSERT(output_window, "a native output window is required");
		if (!output_window)
			return;

		DXGI_SWAP_CHAIN_DESC swapchain_desc;
		memset(&swapchain_desc, 0, sizeof(swapchain_desc));
		swapchain_desc.BufferCount = 1;
		swapchain_desc.BufferDesc.Width = static_cast<UINT>(this->m_width);
		swapchain_desc.BufferDesc.Height = static_cast<UINT>(this->m_height);
		swapchain_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		swapchain_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapchain_desc.OutputWindow = output_window;
		swapchain_desc.SampleDesc.Count = 1;
		swapchain_desc.Windowed = TRUE;

		D3D_FEATURE_LEVEL feature_level = D3D_FEATURE_LEVEL_11_0;
		ID3D11Device** pp_device =
			reinterpret_cast<ID3D11Device**>(&this->m_p_d3d_device);
		ID3D11DeviceContext** pp_context =
			reinterpret_cast<ID3D11DeviceContext**>(&this->m_p_d3d_context);
		IDXGISwapChain** pp_swapchain =
			reinterpret_cast<IDXGISwapChain**>(&this->m_p_dxgi_swapchain);

		const HRESULT result = D3D11CreateDeviceAndSwapChain(nullptr,
			D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &feature_level, 1,
			D3D11_SDK_VERSION, &swapchain_desc, pp_swapchain, pp_device,
			nullptr, pp_context);
		const bool targets_created = SUCCEEDED(result) &&
			this->create_native_targets(this->m_width, this->m_height);
		if (FAILED(result) || !targets_created)
		{
			KOTEK_MESSAGE_ERROR("[sokol]: D3D11 device creation failed ({})",
				static_cast<KUN_KOTEK int32_t>(result));
			this->Shutdown();
			return;
		}

		sg_desc desc = {};
		desc.buffer_pool_size = 64;
		desc.image_pool_size = 64;
		desc.sampler_pool_size = 16;
		desc.shader_pool_size = 16;
		desc.pipeline_pool_size = 32;
		desc.pass_pool_size = 16;
		desc.uniform_buffer_size = 64 * 1024;
		desc.staging_buffer_size = 1024 * 1024;
		desc.logger.func = &ktkRenderDevice::log_message;
		desc.logger.user_data = this;
		desc.context.color_format = SG_PIXELFORMAT_BGRA8;
		desc.context.depth_format = SG_PIXELFORMAT_DEPTH_STENCIL;
		desc.context.sample_count = 1;
		desc.context.d3d11.device = this->m_p_d3d_device;
		desc.context.d3d11.device_context = this->m_p_d3d_context;
		desc.context.d3d11.render_target_view_userdata_cb =
			&ktkRenderDevice::get_render_target_view;
		desc.context.d3d11.depth_stencil_view_userdata_cb =
			&ktkRenderDevice::get_depth_stencil_view;
		desc.context.d3d11.user_data = this;
		sg_setup(&desc);
		this->m_initialized = sg_isvalid();
		KOTEK_ASSERT(this->m_initialized, "Sokol initialization failed");
	}

	bool ktkRenderDevice::create_native_targets(int width, int height) noexcept
	{
		this->destroy_native_targets();
		auto* p_device = static_cast<ID3D11Device*>(this->m_p_d3d_device);
		auto* p_swapchain = static_cast<IDXGISwapChain*>(this->m_p_dxgi_swapchain);
		if (!p_device || !p_swapchain)
			return false;

		ID3D11Texture2D* p_back_buffer = nullptr;
		if (FAILED(p_swapchain->GetBuffer(0, IID_PPV_ARGS(&p_back_buffer))))
			return false;
		const HRESULT rtv_result = p_device->CreateRenderTargetView(
			p_back_buffer, nullptr,
			reinterpret_cast<ID3D11RenderTargetView**>(
				&this->m_p_render_target_view));
		p_back_buffer->Release();
		if (FAILED(rtv_result))
			return false;

		D3D11_TEXTURE2D_DESC depth_desc = {};
		depth_desc.Width = static_cast<UINT>(width);
		depth_desc.Height = static_cast<UINT>(height);
		depth_desc.MipLevels = 1;
		depth_desc.ArraySize = 1;
		depth_desc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depth_desc.SampleDesc.Count = 1;
		depth_desc.Usage = D3D11_USAGE_DEFAULT;
		depth_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

		ID3D11Texture2D* p_depth = nullptr;
		if (FAILED(p_device->CreateTexture2D(&depth_desc, nullptr, &p_depth)))
			return false;
		const HRESULT dsv_result = p_device->CreateDepthStencilView(
			p_depth, nullptr, reinterpret_cast<ID3D11DepthStencilView**>(
				&this->m_p_depth_stencil_view));
		p_depth->Release();
		return SUCCEEDED(dsv_result);
	}

	void ktkRenderDevice::destroy_native_targets(void) noexcept
	{
		if (this->m_p_depth_stencil_view)
		{
			static_cast<ID3D11DepthStencilView*>(
				this->m_p_depth_stencil_view)->Release();
			this->m_p_depth_stencil_view = nullptr;
		}
		if (this->m_p_render_target_view)
		{
			static_cast<ID3D11RenderTargetView*>(
				this->m_p_render_target_view)->Release();
			this->m_p_render_target_view = nullptr;
		}
	}

	void ktkRenderDevice::Shutdown(void)
	{
		this->Shutdown_Imgui();
		if (sg_isvalid())
			sg_shutdown();
		this->destroy_native_targets();
		if (this->m_p_dxgi_swapchain)
		{
			static_cast<IDXGISwapChain*>(this->m_p_dxgi_swapchain)->Release();
			this->m_p_dxgi_swapchain = nullptr;
		}
		if (this->m_p_d3d_context)
		{
			static_cast<ID3D11DeviceContext*>(this->m_p_d3d_context)->Release();
			this->m_p_d3d_context = nullptr;
		}
		if (this->m_p_d3d_device)
		{
			static_cast<ID3D11Device*>(this->m_p_d3d_device)->Release();
			this->m_p_d3d_device = nullptr;
		}
		this->m_initialized = false;
	}

	void ktkRenderDevice::Resize(KUN_CORE ktkIRenderSwapchain* p_raw_swapchain,
		KUN_CORE ktkIRenderer* p_raw_renderer,
		KUN_CORE ktkIRenderResourceManager* p_raw_resource_manager,
		int width, int height)
	{
		(void)p_raw_resource_manager;
		this->Resize_Backbuffer(width, height);
		if (p_raw_renderer)
			p_raw_renderer->Resize();
		(void)p_raw_swapchain;
	}

	void ktkRenderDevice::Resize_Backbuffer(int width, int height) noexcept
	{
		if (width <= 0 || height <= 0)
			return;
		this->m_width = width;
		this->m_height = height;
		auto* p_swapchain = static_cast<IDXGISwapChain*>(this->m_p_dxgi_swapchain);
		if (!p_swapchain)
			return;
		this->destroy_native_targets();
		if (SUCCEEDED(p_swapchain->ResizeBuffers(1, static_cast<UINT>(width),
				static_cast<UINT>(height), DXGI_FORMAT_R8G8B8A8_UNORM, 0)))
			this->create_native_targets(width, height);
	}

	int ktkRenderDevice::GetWidth(void) const noexcept { return this->m_width; }
	int ktkRenderDevice::GetHeight(void) const noexcept { return this->m_height; }

	void ktkRenderDevice::GPUFlush(void)
	{
		if (this->m_p_d3d_context)
			static_cast<ID3D11DeviceContext*>(this->m_p_d3d_context)->Flush();
	}

	void ktkRenderDevice::SetWidth(int width) noexcept { this->m_width = width; }
	void ktkRenderDevice::SetHeight(int height) noexcept { this->m_height = height; }
	void ktkRenderDevice::Set_Swapchain(ktkRenderSwapchain* p_swapchain) noexcept
	{
		this->m_p_swapchain = p_swapchain;
	}
	bool ktkRenderDevice::Is_Initialized(void) const noexcept
	{
		return this->m_initialized;
	}

	void ktkRenderDevice::Setup_Imgui(const char* p_ini_filename)
	{
		if (!this->m_initialized || this->m_imgui_initialized)
			return;
		simgui_desc_t desc = {};
		desc.max_vertices = KOTEK_DEF_RENDER_SOKOL_IMGUI_MAX_VERTICES;
		desc.image_pool_size = 64;
		desc.ini_filename = p_ini_filename;
		simgui_setup(&desc);
		this->m_imgui_initialized = true;
	}

	void* ktkRenderDevice::Get_ImguiContext(void) const noexcept
	{
		return ImGui::GetCurrentContext();
	}

	void ktkRenderDevice::NewFrame_Imgui(void)
	{
		simgui_frame_desc_t desc = {};
		desc.width = this->m_width;
		desc.height = this->m_height;
		desc.delta_time = 1.0 / 60.0;
		desc.dpi_scale = 1.0f;
		simgui_new_frame(&desc);
	}

	void ktkRenderDevice::Render_Imgui(void) { simgui_render(); }

	void ktkRenderDevice::Shutdown_Imgui(void)
	{
		if (!this->m_imgui_initialized)
			return;
		simgui_shutdown();
		this->m_imgui_initialized = false;
	}

	void ktkRenderDevice::Begin_DefaultPass(void) noexcept
	{
		sg_pass_action action = {};
		action.colors[0].load_action = SG_LOADACTION_CLEAR;
		action.colors[0].store_action = SG_STOREACTION_STORE;
		action.colors[0].clear_value.r = 0.035f;
		action.colors[0].clear_value.g = 0.035f;
		action.colors[0].clear_value.b = 0.045f;
		action.colors[0].clear_value.a = 1.0f;
		action.depth.load_action = SG_LOADACTION_CLEAR;
		action.depth.clear_value = 1.0f;
		sg_begin_default_pass(&action, this->m_width, this->m_height);
	}

	void ktkRenderDevice::End_DefaultPass(void) noexcept
	{
		sg_end_pass();
		sg_commit();
		this->Present();
	}

	void ktkRenderDevice::Present(void) noexcept
	{
		if (this->m_p_dxgi_swapchain)
			static_cast<IDXGISwapChain*>(this->m_p_dxgi_swapchain)->Present(1, 0);
	}

	const void* ktkRenderDevice::get_render_target_view(void* p_user_data)
	{
		return static_cast<ktkRenderDevice*>(p_user_data)->m_p_render_target_view;
	}

	const void* ktkRenderDevice::get_depth_stencil_view(void* p_user_data)
	{
		return static_cast<ktkRenderDevice*>(p_user_data)->m_p_depth_stencil_view;
	}

	void ktkRenderDevice::log_message(const char* p_tag, KUN_KOTEK uint32_t level,
		KUN_KOTEK uint32_t item, const char* p_message,
		KUN_KOTEK uint32_t line, const char* p_file, void* p_user_data)
	{
		(void)p_tag;
		(void)item;
		(void)p_file;
		if (level <= 1)
		{
			KOTEK_MESSAGE_ERROR("[sokol:{}] {}", line, p_message ? p_message : "");
		}
		else if (level == 2)
		{
			KOTEK_MESSAGE_WARNING("[sokol:{}] {}", line, p_message ? p_message : "");
		}
		(void)p_user_data;
	}
#else
	ktkRenderDevice::ktkRenderDevice(void) :
		m_width{-1}, m_height{-1}, m_initialized{false},
		m_imgui_initialized{false}, m_p_d3d_device{}, m_p_d3d_context{},
		m_p_dxgi_swapchain{}, m_p_render_target_view{},
		m_p_depth_stencil_view{}, m_p_swapchain{}
	{
	}
	ktkRenderDevice::~ktkRenderDevice(void) {}
	void ktkRenderDevice::Initialize(KUN_CORE ktkMainManager*) {}
	void ktkRenderDevice::Shutdown(void) {}
	void ktkRenderDevice::Resize(KUN_CORE ktkIRenderSwapchain*,
		KUN_CORE ktkIRenderer*, KUN_CORE ktkIRenderResourceManager*, int, int) {}
	int ktkRenderDevice::GetWidth(void) const noexcept { return this->m_width; }
	int ktkRenderDevice::GetHeight(void) const noexcept { return this->m_height; }
	void ktkRenderDevice::GPUFlush(void) {}
	void ktkRenderDevice::SetWidth(int width) noexcept { this->m_width = width; }
	void ktkRenderDevice::SetHeight(int height) noexcept { this->m_height = height; }
	void ktkRenderDevice::Set_Swapchain(ktkRenderSwapchain* p) noexcept
	{
		this->m_p_swapchain = p;
	}
	bool ktkRenderDevice::Is_Initialized(void) const noexcept { return false; }
	void ktkRenderDevice::Setup_Imgui(const char*) {}
	void ktkRenderDevice::NewFrame_Imgui(void) {}
	void ktkRenderDevice::Render_Imgui(void) {}
	void ktkRenderDevice::Shutdown_Imgui(void) {}
	void ktkRenderDevice::Begin_DefaultPass(void) noexcept {}
	void ktkRenderDevice::End_DefaultPass(void) noexcept {}
	void ktkRenderDevice::Present(void) noexcept {}
	void ktkRenderDevice::Resize_Backbuffer(int width, int height) noexcept
	{
		this->m_width = width;
		this->m_height = height;
	}
	bool ktkRenderDevice::create_native_targets(int, int) noexcept { return false; }
	void ktkRenderDevice::destroy_native_targets(void) noexcept {}
	const void* ktkRenderDevice::get_render_target_view(void*) { return nullptr; }
	const void* ktkRenderDevice::get_depth_stencil_view(void*) { return nullptr; }
	void ktkRenderDevice::log_message(const char*, KUN_KOTEK uint32_t,
		KUN_KOTEK uint32_t, const char*, KUN_KOTEK uint32_t, const char*, void*) {}
#endif
	bool ktkRenderDevice::Get_GpuStats(KUN_CORE ktkRenderGpuStats& out_stats) noexcept
	{
		out_stats = KUN_CORE ktkRenderGpuStats{};
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
		if (!this->m_initialized)
			return false;

		out_stats.m_frame_buffer_count = 1;
		if (this->m_imgui_initialized)
		{
			out_stats.m_program_count = 1;
			out_stats.m_shader_count = 1;
			out_stats.m_uniform_count = 1;
			out_stats.m_vertex_buffer_count = 1;
			out_stats.m_dynamic_vertex_buffer_count = 1;
			out_stats.m_dynamic_index_buffer_count = 1;
			out_stats.m_texture_count = 2; // font atlas + the default white image
			out_stats.m_transient_vertex_memory_used =
				KOTEK_DEF_RENDER_SOKOL_IMGUI_MAX_VERTICES * sizeof(ImDrawVert);
			out_stats.m_transient_index_memory_used =
				KOTEK_DEF_RENDER_SOKOL_IMGUI_MAX_VERTICES * 3 * sizeof(ImDrawIdx);

			int font_width = 0;
			int font_height = 0;
			unsigned char* p_font_pixels = nullptr;
			ImGui::GetIO().Fonts->GetTexDataAsRGBA32(
				&p_font_pixels, &font_width, &font_height);
			out_stats.m_texture_memory_used =
				static_cast<KUN_KOTEK uint64_t>(font_width * font_height * 4) + 256;
		}
		return true;
#else
		return false;
#endif
	}
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
