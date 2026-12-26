#include "../include/kotek_render_device.h"
#include "../include/kotek_render_swapchain.h"

#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#define SOKOL_IMGUI_NO_SOKOL_APP
	#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		#include <GL/gl.h>
	#else
		#include <d3d11.h>
	#endif
	#include <sokol_gfx.h>
	#include <util/sokol_imgui.h>
	#include <cstring>
	#include "kotek_render_sokol_shader_utils.h"
#endif

#define KOTEK_DEF_RENDER_SOKOL_IMGUI_MAX_VERTICES 16384
#define KOTEK_DEF_RENDER_SOKOL_D3D11_INFO_MESSAGE_BYTES 2048

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	ktkRenderDevice::ktkRenderDevice(void) :
		m_width{-1}, m_height{-1}, m_initialized{false},
		m_imgui_initialized{false}, m_vsync_enabled{true}, m_p_d3d_device{},
		m_p_d3d_context{}, m_p_dxgi_swapchain{}, m_p_render_target_view{},
		m_p_depth_stencil_view{}, m_p_output_window{}, m_p_device_context{},
		m_p_swap_interval{}, m_p_swapchain{}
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

		this->m_vsync_enabled =
			p_main_manager->Get_EngineConfig()->Is_VSyncEnabled();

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

#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		this->m_p_output_window = output_window;
		p_window->MakeContextCurrent();
		this->m_p_device_context = GetDC(output_window);
		if (!this->m_p_device_context)
		{
			KOTEK_MESSAGE_ERROR("[sokol]: GL device-context acquisition failed");
			this->Shutdown();
			return;
		}
		this->m_p_swap_interval = reinterpret_cast<void*>(
			wglGetProcAddress("wglSwapIntervalEXT"));
#else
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

		UINT device_flags = 0;
#if defined(KOTEK_DEBUG)
		device_flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
		const HRESULT result = D3D11CreateDeviceAndSwapChain(nullptr,
			D3D_DRIVER_TYPE_HARDWARE, nullptr, device_flags, &feature_level, 1,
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
#endif

		this->Ensure_SokolContext();
		this->m_initialized = sg_isvalid();
		KOTEK_ASSERT(this->m_initialized, "Sokol initialization failed");
	}

	void ktkRenderDevice::Ensure_SokolContext(void) noexcept
	{
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		if (sg_isvalid() || !this->m_p_device_context)
			return;
#else
		if (sg_isvalid() || !this->m_p_d3d_device || !this->m_p_d3d_context)
			return;
#endif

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
#if !defined(KOTEK_USE_RENDER_SOKOL_GL)
		desc.context.d3d11.device = this->m_p_d3d_device;
		desc.context.d3d11.device_context = this->m_p_d3d_context;
		desc.context.d3d11.render_target_view_userdata_cb =
			&ktkRenderDevice::get_render_target_view;
		desc.context.d3d11.depth_stencil_view_userdata_cb =
			&ktkRenderDevice::get_depth_stencil_view;
		desc.context.d3d11.user_data = this;
#endif
		sg_setup(&desc);
	}

	void ktkRenderDevice::Release_SokolContext(void) noexcept
	{
		if (!sg_isvalid())
			return;
		this->Shutdown_Imgui();
		this->Shutdown_Grid();
		this->Shutdown_Model();
		this->Shutdown_Csg();
		this->Shutdown_Gizmo();
		sg_shutdown();
	}

	bool ktkRenderDevice::create_native_targets(int width, int height) noexcept
	{
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		(void)width;
		(void)height;
		return true;
#else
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
#endif
	}

	void ktkRenderDevice::destroy_native_targets(void) noexcept
	{
#if !defined(KOTEK_USE_RENDER_SOKOL_GL)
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
#endif
	}

	void ktkRenderDevice::Shutdown(void)
	{
		this->Release_SokolContext();
		this->destroy_native_targets();
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		if (this->m_p_device_context)
		{
			ReleaseDC(static_cast<HWND>(this->m_p_output_window),
				static_cast<HDC>(this->m_p_device_context));
			this->m_p_device_context = nullptr;
		}
		this->m_p_output_window = nullptr;
		this->m_p_swap_interval = nullptr;
#else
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
#endif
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
#if !defined(KOTEK_USE_RENDER_SOKOL_GL)
		auto* p_swapchain = static_cast<IDXGISwapChain*>(this->m_p_dxgi_swapchain);
		if (!p_swapchain)
			return;
		this->destroy_native_targets();
		if (SUCCEEDED(p_swapchain->ResizeBuffers(1, static_cast<UINT>(width),
				static_cast<UINT>(height), DXGI_FORMAT_R8G8B8A8_UNORM, 0)))
			this->create_native_targets(width, height);
#endif
	}

	int ktkRenderDevice::GetWidth(void) const noexcept { return this->m_width; }
	int ktkRenderDevice::GetHeight(void) const noexcept { return this->m_height; }

	void ktkRenderDevice::GPUFlush(void)
	{
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		if (this->m_p_device_context)
			glFlush();
#else
		if (this->m_p_d3d_context)
			static_cast<ID3D11DeviceContext*>(this->m_p_d3d_context)->Flush();
#endif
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

		// Cache owner-side statistics while this module's UI context is current.
		// Get_GpuStats may be called through another module later, where ImGui's
		// module-local current-context pointer is not valid for this device.
		int font_width = 0;
		int font_height = 0;
		unsigned char* p_font_pixels = nullptr;
		ImGui::GetIO().Fonts->GetTexDataAsRGBA32(
			&p_font_pixels, &font_width, &font_height);
		this->m_imgui_texture_memory_used =
			static_cast<KUN_KOTEK uint64_t>(font_width) * font_height * 4 + 256;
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
		this->m_imgui_texture_memory_used = 0;
		this->m_imgui_initialized = false;
	}

	bool ktkRenderDevice::Initialize_Grid(const void* p_vertex_bytecode,
		KUN_KOTEK uint32_t vertex_size, const void* p_fragment_bytecode,
		KUN_KOTEK uint32_t fragment_size) noexcept
	{
		if (this->Is_Grid_Ready())
			return true;
		if (!this->m_initialized || !p_vertex_bytecode || !p_fragment_bytecode ||
			vertex_size == 0 || fragment_size == 0)
			return false;

		sg_shader_desc shader_desc = {};
		shader_desc.attrs[0].sem_name = "TEXCOORD";
		shader_desc.attrs[0].sem_index = 0;
		zircon_sokol_set_shader_payload(shader_desc.vs, p_vertex_bytecode, vertex_size);
		zircon_sokol_set_shader_payload(shader_desc.fs, p_fragment_bytecode, fragment_size);
		shader_desc.fs.uniform_blocks[0].size = sizeof(ktkRenderSokolGridParams);
		shader_desc.fs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
		shader_desc.fs.uniform_blocks[0].uniforms[0].name = "u_editorInvViewProj";
		shader_desc.fs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_MAT4;
		shader_desc.fs.uniform_blocks[0].uniforms[0].array_count = 1;
		const char* p_vector_names[] = {"u_cameraPos", "u_editorGridRight",
			"u_editorGridUp", "u_editorGridForward", "u_editorGridProjection"};
		for (KUN_KOTEK uint32_t index = 0; index < 5; ++index)
		{
			shader_desc.fs.uniform_blocks[0].uniforms[index + 1].name =
				p_vector_names[index];
			shader_desc.fs.uniform_blocks[0].uniforms[index + 1].type =
				SG_UNIFORMTYPE_FLOAT4;
			shader_desc.fs.uniform_blocks[0].uniforms[index + 1].array_count = 1;
		}
		shader_desc.label = "zircon_grid_shader";
		const sg_shader shader = sg_make_shader(&shader_desc);

		sg_pipeline_desc pipeline_desc = {};
		pipeline_desc.shader = shader;
		pipeline_desc.layout.buffers[0].stride = sizeof(float);
		pipeline_desc.layout.attrs[0].buffer_index = 0;
		pipeline_desc.layout.attrs[0].offset = 0;
		pipeline_desc.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT;
		pipeline_desc.depth.compare = SG_COMPAREFUNC_LESS;
		pipeline_desc.depth.write_enabled = false;
		pipeline_desc.colors[0].blend.enabled = true;
		pipeline_desc.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
		pipeline_desc.colors[0].blend.dst_factor_rgb =
			SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		pipeline_desc.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_SRC_ALPHA;
		pipeline_desc.colors[0].blend.dst_factor_alpha =
			SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		pipeline_desc.label = "zircon_grid_pipeline";
		const sg_pipeline pipeline = sg_make_pipeline(&pipeline_desc);

		const float dummy_vertex = 0.0f;
		sg_buffer_desc buffer_desc = {};
		buffer_desc.size = sizeof(dummy_vertex);
		buffer_desc.data.ptr = &dummy_vertex;
		buffer_desc.data.size = sizeof(dummy_vertex);
		buffer_desc.label = "zircon_grid_dummy_vertex";
		const sg_buffer vertex_buffer = sg_make_buffer(&buffer_desc);
		if (shader.id == 0 || pipeline.id == 0 || vertex_buffer.id == 0)
		{
			if (vertex_buffer.id)
				sg_destroy_buffer(vertex_buffer);
			if (pipeline.id)
				sg_destroy_pipeline(pipeline);
			if (shader.id)
				sg_destroy_shader(shader);
			return false;
		}
		this->m_grid_shader_id = shader.id;
		this->m_grid_pipeline_id = pipeline.id;
		this->m_grid_vertex_buffer_id = vertex_buffer.id;
		return true;
	}

	void ktkRenderDevice::Shutdown_Grid(void) noexcept
	{
		if (this->m_grid_vertex_buffer_id)
		{
			const sg_buffer buffer = {this->m_grid_vertex_buffer_id};
			sg_destroy_buffer(buffer);
			this->m_grid_vertex_buffer_id = 0;
		}
		if (this->m_grid_pipeline_id)
		{
			const sg_pipeline pipeline = {this->m_grid_pipeline_id};
			sg_destroy_pipeline(pipeline);
			this->m_grid_pipeline_id = 0;
		}
		if (this->m_grid_shader_id)
		{
			const sg_shader shader = {this->m_grid_shader_id};
			sg_destroy_shader(shader);
			this->m_grid_shader_id = 0;
		}
	}

	bool ktkRenderDevice::Is_Grid_Ready(void) const noexcept
	{
		return this->m_grid_shader_id != 0 && this->m_grid_pipeline_id != 0;
	}

	void ktkRenderDevice::Draw_Grid(const ktkRenderSokolGridParams& params,
		int x, int y, int width, int height) noexcept
	{
		if (!this->Is_Grid_Ready() || width <= 0 || height <= 0)
			return;
		sg_apply_viewport(x, y, width, height, true);
		sg_apply_scissor_rect(x, y, width, height, true);
		const sg_pipeline pipeline = {this->m_grid_pipeline_id};
		sg_apply_pipeline(pipeline);
		sg_bindings bindings = {};
		bindings.vertex_buffers[0].id = this->m_grid_vertex_buffer_id;
		sg_apply_bindings(&bindings);
		const sg_range uniforms = {&params, sizeof(params)};
		sg_apply_uniforms(SG_SHADERSTAGE_FS, 0, &uniforms);
		sg_draw(0, 3, 1);
		++this->m_grid_draw_count;
	}

	void ktkRenderDevice::Reset_Viewport(void) noexcept
	{
		sg_apply_viewport(0, 0, this->m_width, this->m_height, true);
		sg_apply_scissor_rect(0, 0, this->m_width, this->m_height, true);
	}

	KUN_KOTEK uint32_t ktkRenderDevice::Get_Grid_DrawCount(void) const noexcept
	{
		return this->m_grid_draw_count;
	}

	bool ktkRenderDevice::Initialize_Model(const void* p_vertex_bytecode,
		KUN_KOTEK uint32_t vertex_size, const void* p_fragment_bytecode,
		KUN_KOTEK uint32_t fragment_size) noexcept
	{
		if (this->Is_Model_Ready())
			return true;
		if (!this->m_initialized || !p_vertex_bytecode || !p_fragment_bytecode ||
			vertex_size == 0 || fragment_size == 0)
			return false;

		sg_shader_desc shader_desc = {};
		// D3D11 stores the numeric suffix as SemanticIndex, not as part of
		// SemanticName. "COLOR0" therefore cannot match the DXBC signature.
		shader_desc.attrs[0].name = "a_position";
		shader_desc.attrs[0].sem_name = "POSITION";
		shader_desc.attrs[1].name = "a_normal";
		shader_desc.attrs[1].sem_name = "NORMAL";
		shader_desc.attrs[2].name = "a_color0";
		shader_desc.attrs[2].sem_name = "COLOR";
		zircon_sokol_set_shader_payload(shader_desc.vs, p_vertex_bytecode, vertex_size);
		shader_desc.vs.uniform_blocks[0].size = sizeof(float) * 32;
		shader_desc.vs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
		shader_desc.vs.uniform_blocks[0].uniforms[0].name = "u_model";
		shader_desc.vs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_MAT4;
		shader_desc.vs.uniform_blocks[0].uniforms[0].array_count = 1;
		shader_desc.vs.uniform_blocks[0].uniforms[1].name = "u_viewProj";
		shader_desc.vs.uniform_blocks[0].uniforms[1].type = SG_UNIFORMTYPE_MAT4;
		shader_desc.vs.uniform_blocks[0].uniforms[1].array_count = 1;
		zircon_sokol_set_shader_payload(shader_desc.fs, p_fragment_bytecode, fragment_size);
		shader_desc.fs.uniform_blocks[0].size = sizeof(float) * 16;
		shader_desc.fs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
		const char* p_light_names[] = {"u_lightDir", "u_lightColor", "u_ambient",
			"u_cameraPos"};
		for (KUN_KOTEK uint32_t index = 0; index < 4; ++index)
		{
			shader_desc.fs.uniform_blocks[0].uniforms[index].name = p_light_names[index];
			shader_desc.fs.uniform_blocks[0].uniforms[index].type =
				SG_UNIFORMTYPE_FLOAT4;
			shader_desc.fs.uniform_blocks[0].uniforms[index].array_count = 1;
		}
		shader_desc.label = "zircon_model_shader";
		const sg_shader shader = sg_make_shader(&shader_desc);

		sg_pipeline_desc pipeline_desc = {};
		pipeline_desc.shader = shader;
		pipeline_desc.layout.buffers[0].stride = sizeof(ktkRenderSokolVertex);
		pipeline_desc.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
		pipeline_desc.layout.attrs[0].offset = 0;
		pipeline_desc.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT3;
		pipeline_desc.layout.attrs[1].offset = sizeof(float) * 3;
		pipeline_desc.layout.attrs[2].format = SG_VERTEXFORMAT_FLOAT4;
		pipeline_desc.layout.attrs[2].offset = sizeof(float) * 6;
		pipeline_desc.index_type = SG_INDEXTYPE_UINT16;
		pipeline_desc.depth.compare = SG_COMPAREFUNC_LESS;
		pipeline_desc.depth.write_enabled = true;
		pipeline_desc.cull_mode = SG_CULLMODE_BACK;
		pipeline_desc.label = "zircon_model_pipeline";
		const sg_pipeline pipeline = sg_make_pipeline(&pipeline_desc);
		if (sg_query_pipeline_state(pipeline) == SG_RESOURCESTATE_FAILED)
			this->log_d3d11_messages();

		const ktkRenderSokolVertex vertices[] = {
			{{1,-1,-1},{1,0,0},{1,0,0,1}}, {{1,1,-1},{1,0,0},{1,0,0,1}},
			{{1,1,1},{1,0,0},{1,0,0,1}}, {{1,-1,1},{1,0,0},{1,0,0,1}},
			{{-1,-1,1},{-1,0,0},{1,0,0,0.6667f}}, {{-1,1,1},{-1,0,0},{1,0,0,0.6667f}},
			{{-1,1,-1},{-1,0,0},{1,0,0,0.6667f}}, {{-1,-1,-1},{-1,0,0},{1,0,0,0.6667f}},
			{{-1,1,-1},{0,1,0},{0,1,0,1}}, {{-1,1,1},{0,1,0},{0,1,0,1}},
			{{1,1,1},{0,1,0},{0,1,0,1}}, {{1,1,-1},{0,1,0},{0,1,0,1}},
			{{-1,-1,-1},{0,-1,0},{0,0.6667f,0,1}}, {{-1,-1,1},{0,-1,0},{0,0.6667f,0,1}},
			{{1,-1,1},{0,-1,0},{0,0.6667f,0,1}}, {{1,-1,-1},{0,-1,0},{0,0.6667f,0,1}},
			{{-1,-1,1},{0,0,1},{0,0,1,1}}, {{1,-1,1},{0,0,1},{0,0,1,1}},
			{{1,1,1},{0,0,1},{0,0,1,1}}, {{-1,1,1},{0,0,1},{0,0,1,1}},
			{{1,-1,-1},{0,0,-1},{0,0,0.6667f,1}}, {{-1,-1,-1},{0,0,-1},{0,0,0.6667f,1}},
			{{-1,1,-1},{0,0,-1},{0,0,0.6667f,1}}, {{1,1,-1},{0,0,-1},{0,0,0.6667f,1}}
		};
		KUN_KOTEK uint16_t indices[36];
		for (KUN_KOTEK uint16_t face = 0; face < 6; ++face)
		{
			const KUN_KOTEK uint16_t base = static_cast<KUN_KOTEK uint16_t>(face * 4);
			const KUN_KOTEK uint16_t offset = static_cast<KUN_KOTEK uint16_t>(face * 6);
			indices[offset] = base;
			indices[offset + 1] = base + 1;
			indices[offset + 2] = base + 2;
			indices[offset + 3] = base;
			indices[offset + 4] = base + 2;
			indices[offset + 5] = base + 3;
		}
		sg_buffer_desc vertex_desc = {};
		vertex_desc.size = sizeof(vertices);
		vertex_desc.data.ptr = vertices;
		vertex_desc.data.size = sizeof(vertices);
		vertex_desc.label = "zircon_model_cube_vertices";
		const sg_buffer vertex_buffer = sg_make_buffer(&vertex_desc);
		sg_buffer_desc index_desc = {};
		index_desc.type = SG_BUFFERTYPE_INDEXBUFFER;
		index_desc.size = sizeof(indices);
		index_desc.data.ptr = indices;
		index_desc.data.size = sizeof(indices);
		index_desc.label = "zircon_model_cube_indices";
		const sg_buffer index_buffer = sg_make_buffer(&index_desc);
		const bool resources_valid =
			sg_query_shader_state(shader) == SG_RESOURCESTATE_VALID &&
			sg_query_pipeline_state(pipeline) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(vertex_buffer) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(index_buffer) == SG_RESOURCESTATE_VALID;
		if (!resources_valid)
		{
			this->log_d3d11_messages();
			if (index_buffer.id) sg_destroy_buffer(index_buffer);
			if (vertex_buffer.id) sg_destroy_buffer(vertex_buffer);
			if (pipeline.id) sg_destroy_pipeline(pipeline);
			if (shader.id) sg_destroy_shader(shader);
			return false;
		}
		this->m_model_shader_id = shader.id;
		this->m_model_pipeline_id = pipeline.id;
		this->m_model_vertex_buffer_id = vertex_buffer.id;
		this->m_model_index_buffer_id = index_buffer.id;
		return true;
	}

	void ktkRenderDevice::Shutdown_Model(void) noexcept
	{
		if (this->m_model_index_buffer_id)
		{
			const sg_buffer buffer = {this->m_model_index_buffer_id};
			sg_destroy_buffer(buffer);
			this->m_model_index_buffer_id = 0;
		}
		if (this->m_model_vertex_buffer_id)
		{
			const sg_buffer buffer = {this->m_model_vertex_buffer_id};
			sg_destroy_buffer(buffer);
			this->m_model_vertex_buffer_id = 0;
		}
		if (this->m_model_pipeline_id)
		{
			const sg_pipeline pipeline = {this->m_model_pipeline_id};
			sg_destroy_pipeline(pipeline);
			this->m_model_pipeline_id = 0;
		}
		if (this->m_model_shader_id)
		{
			const sg_shader shader = {this->m_model_shader_id};
			sg_destroy_shader(shader);
			this->m_model_shader_id = 0;
		}
	}

	bool ktkRenderDevice::Is_Model_Ready(void) const noexcept
	{
		return this->m_model_shader_id != 0 && this->m_model_pipeline_id != 0 &&
			this->m_model_vertex_buffer_id != 0 && this->m_model_index_buffer_id != 0;
	}

	void ktkRenderDevice::Draw_Model(const ktkRenderSokolModelParams& params,
		int x, int y, int width, int height) noexcept
	{
		if (!this->Is_Model_Ready() || width <= 0 || height <= 0)
			return;
		sg_apply_viewport(x, y, width, height, true);
		sg_apply_scissor_rect(x, y, width, height, true);
		const sg_pipeline pipeline = {this->m_model_pipeline_id};
		sg_apply_pipeline(pipeline);
		sg_bindings bindings = {};
		bindings.vertex_buffers[0].id = this->m_model_vertex_buffer_id;
		bindings.index_buffer.id = this->m_model_index_buffer_id;
		sg_apply_bindings(&bindings);
		const sg_range vertex_uniforms = {&params.m_model, sizeof(float) * 32};
		sg_apply_uniforms(SG_SHADERSTAGE_VS, 0, &vertex_uniforms);
		const sg_range fragment_uniforms = {&params.m_light_direction, sizeof(float) * 16};
		sg_apply_uniforms(SG_SHADERSTAGE_FS, 0, &fragment_uniforms);
		sg_draw(0, 36, 1);
		++this->m_model_draw_count;
		++this->m_model_draw_count_this_frame;
	}

	KUN_KOTEK uint32_t ktkRenderDevice::Get_Model_DrawCount(void) const noexcept
	{
		return this->m_model_draw_count;
	}

	KUN_KOTEK uint32_t ktkRenderDevice::Get_Model_DrawCountThisFrame(void) const noexcept
	{
		return this->m_model_draw_count_this_frame;
	}

	void ktkRenderDevice::Begin_DefaultPass(void) noexcept
	{
		this->m_model_draw_count_this_frame = 0;
		this->m_csg.m_draw_count_this_frame = 0;
		this->m_gizmo.m_draw_count_this_frame = 0;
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
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		if (this->m_p_device_context)
		{
			using swap_interval_t = BOOL(WINAPI*)(int);
			auto set_swap_interval = reinterpret_cast<swap_interval_t>(
				this->m_p_swap_interval);
			if (set_swap_interval)
				set_swap_interval(this->m_vsync_enabled ? 1 : 0);
			SwapBuffers(static_cast<HDC>(this->m_p_device_context));
		}
#else
		if (this->m_p_dxgi_swapchain)
		{
			static_cast<IDXGISwapChain*>(this->m_p_dxgi_swapchain)
				->Present(this->m_vsync_enabled ? 1u : 0u, 0);
		}
#endif
	}

	void ktkRenderDevice::log_d3d11_messages(void) noexcept
	{
#if !defined(KOTEK_USE_RENDER_SOKOL_GL)
		ID3D11InfoQueue* p_queue = nullptr;
		auto* p_device = static_cast<ID3D11Device*>(this->m_p_d3d_device);
		if (!p_device)
			return;
		const HRESULT hr = p_device->QueryInterface(__uuidof(ID3D11InfoQueue),
			reinterpret_cast<void**>(&p_queue));
		if (FAILED(hr) || !p_queue)
			return;
		union d3d11_info_message_storage_t
		{
			D3D11_MESSAGE m_message;
			KUN_KOTEK uint8_t
				m_bytes[KOTEK_DEF_RENDER_SOKOL_D3D11_INFO_MESSAGE_BYTES];
		};
		const UINT64 count = p_queue->GetNumStoredMessages();
		for (UINT64 index = 0; index < count; ++index)
		{
			// GetMessage needs room for D3D11_MESSAGE AND its description;
			// sizeof(D3D11_MESSAGE) alone makes every retrieval fail. A union
			// supplies alignment without alignas (unsupported by native v120).
			d3d11_info_message_storage_t storage = {};
			SIZE_T size = sizeof(storage);
			D3D11_MESSAGE* p_message = &storage.m_message;
			if (SUCCEEDED(p_queue->GetMessage(index, p_message, &size)))
				KOTEK_MESSAGE_ERROR("[d3d11]: {}", p_message->pDescription);
		}
		p_queue->ClearStoredMessages();
		p_queue->Release();
#endif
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
		m_p_depth_stencil_view{}, m_p_output_window{}, m_p_device_context{},
		m_p_swap_interval{}, m_p_swapchain{}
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
	bool ktkRenderDevice::Initialize_Grid(const void*, KUN_KOTEK uint32_t,
		const void*, KUN_KOTEK uint32_t) noexcept { return false; }
	void ktkRenderDevice::Shutdown_Grid(void) noexcept {}
	bool ktkRenderDevice::Is_Grid_Ready(void) const noexcept { return false; }
	void ktkRenderDevice::Draw_Grid(const ktkRenderSokolGridParams&,
		int, int, int, int) noexcept {}
	void ktkRenderDevice::Reset_Viewport(void) noexcept {}
	KUN_KOTEK uint32_t ktkRenderDevice::Get_Grid_DrawCount(void) const noexcept
	{
		return 0;
	}
	bool ktkRenderDevice::Initialize_Model(const void*, KUN_KOTEK uint32_t,
		const void*, KUN_KOTEK uint32_t) noexcept { return false; }
	void ktkRenderDevice::Shutdown_Model(void) noexcept {}
	bool ktkRenderDevice::Is_Model_Ready(void) const noexcept { return false; }
	void ktkRenderDevice::Draw_Model(const ktkRenderSokolModelParams&,
		int, int, int, int) noexcept {}
	KUN_KOTEK uint32_t ktkRenderDevice::Get_Model_DrawCount(void) const noexcept
	{
		return 0;
	}
	KUN_KOTEK uint32_t ktkRenderDevice::Get_Model_DrawCountThisFrame(void) const noexcept
	{
		return 0;
	}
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
			out_stats.m_texture_memory_used = this->m_imgui_texture_memory_used;
		}
		if (this->Is_Grid_Ready())
		{
			++out_stats.m_program_count;
			++out_stats.m_shader_count;
			++out_stats.m_uniform_count;
			++out_stats.m_vertex_buffer_count;
			out_stats.m_transient_vertex_memory_used += sizeof(float);
		}
		if (this->Is_Model_Ready())
		{
			++out_stats.m_program_count;
			++out_stats.m_shader_count;
			++out_stats.m_uniform_count;
			++out_stats.m_vertex_buffer_count;
			++out_stats.m_index_buffer_count;
			out_stats.m_transient_vertex_memory_used +=
				24 * sizeof(ktkRenderSokolVertex) + 36 * sizeof(KUN_KOTEK uint16_t);
		}
		if (this->Is_Csg_Ready())
		{
			out_stats.m_program_count += 2;
			out_stats.m_shader_count += 2;
			out_stats.m_uniform_count += 4;
			++out_stats.m_vertex_buffer_count;
			++out_stats.m_dynamic_vertex_buffer_count;
			out_stats.m_dynamic_index_buffer_count += 2;
			out_stats.m_transient_vertex_memory_used +=
				this->m_csg.m_vertex_capacity * sizeof(ktkRenderSokolPackedVertex);
			out_stats.m_transient_index_memory_used +=
				(this->m_csg.m_index_capacity + this->m_csg.m_line_index_capacity) *
				sizeof(KUN_KOTEK uint32_t);
		}
		if (this->Is_Gizmo_Ready())
		{
			++out_stats.m_program_count;
			++out_stats.m_shader_count;
			out_stats.m_uniform_count += 2;
			++out_stats.m_vertex_buffer_count;
			++out_stats.m_index_buffer_count;
			const sg_buffer vertex_buffer = {this->m_gizmo.m_vertex_buffer_id};
			const sg_buffer index_buffer = {this->m_gizmo.m_index_buffer_id};
			out_stats.m_transient_vertex_memory_used +=
				sg_query_buffer_desc(vertex_buffer).size;
			out_stats.m_transient_index_memory_used +=
				sg_query_buffer_desc(index_buffer).size;
		}
		return true;
#else
		return false;
#endif
	}
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
