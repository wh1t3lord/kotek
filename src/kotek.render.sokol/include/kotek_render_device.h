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

	struct ktkRenderSokolGridParams
	{
		float m_inverse_view_projection[16];
		float m_camera_position[4];
		float m_right[4];
		float m_up[4];
		float m_forward[4];
		float m_projection[4];
	};

	struct ktkRenderSokolVertex
	{
		float m_position[3];
		float m_normal[3];
		float m_color[4];
	};

	struct ktkRenderSokolModelParams
	{
		float m_model[16];
		float m_view_projection[16];
		float m_light_direction[4];
		float m_light_color[4];
		float m_ambient[4];
		float m_camera_position[4];
	};

	struct ktkRenderSokolPackedVertex
	{
		float m_position[3];
		float m_normal[3];
		KUN_KOTEK uint32_t m_color_abgr;
	};

	struct ktkRenderSokolCsgParams
	{
		float m_view_projection[16];
		float m_light_direction[4];
		float m_light_color[4];
		float m_ambient[4];
		float m_camera_position[4];
	};

	struct ktkRenderSokolUnlitParams
	{
		float m_model_view_projection[16];
		float m_color[4];
	};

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
		void Set_VSyncEnabled(bool status) noexcept { this->m_vsync_enabled = status; }
		bool Is_Initialized(void) const noexcept;
		// Sokol keeps process-global state per linked module. These calls are
		// idempotent and own that state only in the calling module.
		void Ensure_SokolContext(void) noexcept;
		void Release_SokolContext(void) noexcept;

		void Setup_Imgui(const char* p_ini_filename);
		void* Get_ImguiContext(void) const noexcept;
		void NewFrame_Imgui(void);
		void Render_Imgui(void);
		void Shutdown_Imgui(void);
		void Begin_DefaultPass(void) noexcept;
		void End_DefaultPass(void) noexcept;
		void Present(void) noexcept;
		void Resize_Backbuffer(int width, int height) noexcept;

		bool Initialize_Grid(const void* p_vertex_bytecode, KUN_KOTEK uint32_t vertex_size,
			const void* p_fragment_bytecode, KUN_KOTEK uint32_t fragment_size) noexcept;
		void Shutdown_Grid(void) noexcept;
		bool Is_Grid_Ready(void) const noexcept;
		void Draw_Grid(const ktkRenderSokolGridParams& params,
			int x, int y, int width, int height) noexcept;
		void Reset_Viewport(void) noexcept;
		KUN_KOTEK uint32_t Get_Grid_DrawCount(void) const noexcept;

		bool Initialize_Model(const void* p_vertex_bytecode, KUN_KOTEK uint32_t vertex_size,
			const void* p_fragment_bytecode, KUN_KOTEK uint32_t fragment_size) noexcept;
		void Shutdown_Model(void) noexcept;
		bool Is_Model_Ready(void) const noexcept;
		void Draw_Model(const ktkRenderSokolModelParams& params,
			int x, int y, int width, int height) noexcept;
		KUN_KOTEK uint32_t Get_Model_DrawCount(void) const noexcept;
		KUN_KOTEK uint32_t Get_Model_DrawCountThisFrame(void) const noexcept;

		bool Initialize_Csg(const void* p_vertex_bytecode, KUN_KOTEK uint32_t vertex_size,
			const void* p_fragment_bytecode, KUN_KOTEK uint32_t fragment_size,
			const void* p_unlit_vertex_bytecode, KUN_KOTEK uint32_t unlit_vertex_size,
			const void* p_unlit_fragment_bytecode, KUN_KOTEK uint32_t unlit_fragment_size,
			KUN_KOTEK uint32_t max_vertices, KUN_KOTEK uint32_t max_indices,
			KUN_KOTEK uint32_t max_line_indices) noexcept;
		void Shutdown_Csg(void) noexcept;
		bool Is_Csg_Ready(void) const noexcept;
		bool Update_Csg_Vertices(KUN_KOTEK uint32_t offset, const void* p_vertices,
			KUN_KOTEK uint32_t count) noexcept;
		bool Update_Csg_Indices(KUN_KOTEK uint32_t offset, const KUN_KOTEK uint32_t* p_indices,
			KUN_KOTEK uint32_t count) noexcept;
		bool Update_Csg_LineIndices(KUN_KOTEK uint32_t offset,
			const KUN_KOTEK uint32_t* p_indices, KUN_KOTEK uint32_t count) noexcept;
		void Draw_Csg(const ktkRenderSokolCsgParams& params,
			KUN_KOTEK uint32_t index_count, KUN_KOTEK uint32_t line_index_count,
			bool show_backfaces, bool show_triangulation,
			int x, int y, int width, int height) noexcept;
		KUN_KOTEK uint32_t Get_Csg_DrawCountThisFrame(void) const noexcept;

		bool Initialize_Gizmo(const void* p_vertex_bytecode, KUN_KOTEK uint32_t vertex_size,
			const void* p_fragment_bytecode, KUN_KOTEK uint32_t fragment_size,
			const void* p_vertices, KUN_KOTEK uint32_t vertex_count,
			const KUN_KOTEK uint16_t* p_indices, KUN_KOTEK uint32_t index_count) noexcept;
		void Shutdown_Gizmo(void) noexcept;
		bool Is_Gizmo_Ready(void) const noexcept;
		void Draw_Gizmo(const ktkRenderSokolUnlitParams& params,
			KUN_KOTEK uint32_t index_offset, KUN_KOTEK uint32_t index_count,
			int x, int y, int width, int height) noexcept;
		KUN_KOTEK uint32_t Get_Gizmo_DrawCountThisFrame(void) const noexcept;

	private:
		void log_d3d11_messages(void) noexcept;
		bool create_native_targets(int width, int height) noexcept;
		void destroy_native_targets(void) noexcept;
		static const void* get_render_target_view(void* p_user_data);
		static const void* get_depth_stencil_view(void* p_user_data);
		static void log_message(const char* p_tag, KUN_KOTEK uint32_t level,
			KUN_KOTEK uint32_t item, const char* p_message,
			KUN_KOTEK uint32_t line, const char* p_file, void* p_user_data);

	private:
		struct csg_resources_t
		{
			KUN_KOTEK uint32_t m_shader_id{};
			KUN_KOTEK uint32_t m_pipeline_cull_id{};
			KUN_KOTEK uint32_t m_pipeline_no_cull_id{};
			KUN_KOTEK uint32_t m_unlit_shader_id{};
			KUN_KOTEK uint32_t m_unlit_pipeline_id{};
			KUN_KOTEK uint32_t m_vertex_buffer_id{};
			KUN_KOTEK uint32_t m_index_buffer_id{};
			KUN_KOTEK uint32_t m_line_index_buffer_id{};
			void* m_p_vertex_buffer{};
			void* m_p_index_buffer{};
			void* m_p_line_index_buffer{};
			KUN_KOTEK uint32_t m_vertex_capacity{};
			KUN_KOTEK uint32_t m_index_capacity{};
			KUN_KOTEK uint32_t m_line_index_capacity{};
			KUN_KOTEK uint32_t m_draw_count_this_frame{};
		};
		struct gizmo_resources_t
		{
			KUN_KOTEK uint32_t m_shader_id{};
			KUN_KOTEK uint32_t m_pipeline_id{};
			KUN_KOTEK uint32_t m_vertex_buffer_id{};
			KUN_KOTEK uint32_t m_index_buffer_id{};
			KUN_KOTEK uint32_t m_index_count{};
			KUN_KOTEK uint32_t m_draw_count_this_frame{};
		};

	private:
		int m_width;
		int m_height;
		bool m_initialized;
		bool m_imgui_initialized;
			KUN_KOTEK uint64_t m_imgui_texture_memory_used{};
		bool m_vsync_enabled;
		void* m_p_d3d_device;
		void* m_p_d3d_context;
		void* m_p_dxgi_swapchain;
		void* m_p_render_target_view;
		void* m_p_depth_stencil_view;
		void* m_p_output_window;
		void* m_p_device_context;
		void* m_p_swap_interval;
		ktkRenderSwapchain* m_p_swapchain;
		KUN_KOTEK uint32_t m_grid_shader_id{};
		KUN_KOTEK uint32_t m_grid_pipeline_id{};
		KUN_KOTEK uint32_t m_grid_vertex_buffer_id{};
		KUN_KOTEK uint32_t m_grid_draw_count{};
		KUN_KOTEK uint32_t m_model_shader_id{};
		KUN_KOTEK uint32_t m_model_pipeline_id{};
		KUN_KOTEK uint32_t m_model_vertex_buffer_id{};
		KUN_KOTEK uint32_t m_model_index_buffer_id{};
		KUN_KOTEK uint32_t m_model_draw_count{};
		KUN_KOTEK uint32_t m_model_draw_count_this_frame{};
		csg_resources_t m_csg;
		gizmo_resources_t m_gizmo;
	};
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
