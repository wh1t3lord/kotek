#pragma once

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE
class ktkMainManager;
KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	class ktkRenderSwapchain;

	class ktkRenderDevice : public KUN_CORE ktkIRenderDevice
	{
	public:
		ktkRenderDevice(void);
		~ktkRenderDevice(void);

		void Initialize(KUN_CORE ktkMainManager* main_manager) override;
		void Shutdown(void) override;
		void Resize(KUN_CORE ktkIRenderSwapchain* p_raw_swapchain,
			KUN_CORE ktkIRenderer* p_raw_renderer,
			KUN_CORE ktkIRenderResourceManager* p_raw_resource_manager,
			int width, int height) override;
		int GetWidth(void) const noexcept override;
		int GetHeight(void) const noexcept override;
		void GPUFlush(void) override;
		bool Get_GpuStats(KUN_CORE ktkRenderGpuStats& out_stats) noexcept;

		void SetWidth(int width) noexcept;
		void SetHeight(int height) noexcept;
		void Set_Swapchain(ktkRenderSwapchain* p_swapchain) noexcept;
		bool Is_Initialized(void) const noexcept;

		void Setup_Imgui(const char* p_ini_filename);
		void* Get_ImguiContext(void) const noexcept;
		void NewFrame_Imgui(void);
		void Render_Imgui(void);
		void Shutdown_Imgui(void);
		void Begin_DefaultPass(void) noexcept;
		void End_DefaultPass(void) noexcept;
		void Present(void) noexcept;
		void Resize_Backbuffer(int width, int height) noexcept;

	private:
		bool create_native_targets(int width, int height) noexcept;
		void destroy_native_targets(void) noexcept;
		static const void* get_render_target_view(void* p_user_data);
		static const void* get_depth_stencil_view(void* p_user_data);
		static void log_message(const char* p_tag, KUN_KOTEK uint32_t level,
			KUN_KOTEK uint32_t item, const char* p_message,
			KUN_KOTEK uint32_t line, const char* p_file, void* p_user_data);

	private:
		int m_width;
		int m_height;
		bool m_initialized;
		bool m_imgui_initialized;
		void* m_p_d3d_device;
		void* m_p_d3d_context;
		void* m_p_dxgi_swapchain;
		void* m_p_render_target_view;
		void* m_p_depth_stencil_view;
		ktkRenderSwapchain* m_p_swapchain;
	};
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
