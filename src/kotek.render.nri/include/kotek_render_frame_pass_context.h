#pragma once

/// \file kotek_render_frame_pass_context.h
/// \~english the module-side implementation of
/// KUN_CORE ktkIRenderFramePassContext (task K11 phase 2 / zircon Z5 P4,
/// extended with the draw commands in phase 3 / zircon Z24 B3b): the narrow
/// recording surface a host's frame passes see while the swapchain's
/// command buffer is open between the back-buffer barriers. Stack-lived
/// inside ktkRenderSwapchain for one frame — no heap object and no
/// ownership ever crosses the module boundary, and NRI types stay
/// module-internal (the boundary rule: they are spelled ::nri::X because
/// this module's own namespace is KUN_KOTEK KUN_RENDER nri). The opaque geometry
/// handles resolve through the module's geometry manager; a stale handle
/// or an out-of-order call is a loud no-op for that command, never a
/// crash mid-frame.

#include "kotek_render_nri.h"
#include "kotek_render_device.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
KOTEK_BEGIN_NAMESPACE_RENDER_NRI

class ktkRenderGeometryManager;

class ktkRenderFramePassContext : public KUN_CORE ktkIRenderFramePassContext
{
public:
	/// \~english p_device must outlive the context (the swapchain owns
	/// both); p_color_view is the acquired back buffer's color-attachment
	/// descriptor ClearColor records into; p_geometry_manager resolves the
	/// frame-level handle commands (may be nullptr — the clear-only path);
	/// width/height are the acquired back-buffer size
	ktkRenderFramePassContext(ktkRenderDevice* p_device,
		::nri::Descriptor* p_color_view,
		ktkRenderGeometryManager* p_geometry_manager,
		kun_ktk uint32_t width, kun_ktk uint32_t height);
	~ktkRenderFramePassContext(void);

	/// \~english records one rendering section with LoadOp::CLEAR over the
	/// acquired back buffer — the exact commands the phase-1 monolithic
	/// Present recorded for its built-in clear
	void ClearColor(float r, float g, float b, float a) override;

	void Begin_Render_Pass(void) override;
	void End_Render_Pass(void) override;
	void Begin_Render_Pass_With_Attachments(
		KUN_CORE ktkRenderGeometryTextureViewHandle color_view,
		KUN_CORE ktkRenderGeometryTextureViewHandle depth_view,
		const float clear_color[4]) override;
	void Begin_Render_Pass_With_Back_Buffer_Depth(
		KUN_CORE ktkRenderGeometryTextureViewHandle depth_view) override;
	void Set_Graphics_Shader_Resource(kun_ktk uint32_t binding_index,
		KUN_CORE ktkRenderGeometryTextureViewHandle view) override;
	void Set_Graphics_Structured_Buffer(kun_ktk uint32_t binding_index,
		KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint64_t size_bytes,
		kun_ktk uint32_t structure_stride) override;
	void Barrier_Texture(KUN_CORE ktkRenderGeometryTextureHandle texture,
		KUN_CORE eRenderGeometryTextureBarrierLayout before_layout,
		KUN_CORE eRenderGeometryTextureBarrierLayout after_layout) override;
	void Set_Pipeline(
		KUN_CORE ktkRenderGeometryPipelineHandle pipeline) override;
	void Set_Push_Constants(const void* p_data,
		kun_ktk uint32_t size_bytes) override;
	void Set_Vertex_Buffer(KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint32_t stride_bytes,
		kun_ktk uint32_t slot) override;
	void Set_Index_Buffer(KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes,
		KUN_CORE eRenderGeometryIndexFormat format) override;
	void Draw_Indexed(kun_ktk uint32_t index_count,
		kun_ktk uint32_t instance_count, kun_ktk uint32_t first_index,
		kun_ktk int32_t vertex_offset,
		kun_ktk uint32_t first_instance) override;

	/// \~english the compute/copy/indirect commands (task K11 phase 4 /
	/// zircon Z24 B3c) — see the interface for the order contract; all
	/// record OUTSIDE the render pass
	void Set_Compute_Pipeline(
		KUN_CORE ktkRenderGeometryPipelineHandle pipeline) override;
	void Set_Compute_Storage_Buffer(kun_ktk uint32_t binding_index,
		KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint64_t size_bytes) override;
	void Set_Compute_Structured_Buffer(kun_ktk uint32_t binding_index,
		KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint64_t size_bytes,
		kun_ktk uint32_t structure_stride) override;
	void Set_Compute_Push_Constants(const void* p_data,
		kun_ktk uint32_t size_bytes) override;
	void Dispatch(kun_ktk uint32_t group_count_x, kun_ktk uint32_t group_count_y,
		kun_ktk uint32_t group_count_z) override;
	void Barrier_Buffer(KUN_CORE ktkRenderGeometryBufferHandle buffer,
		KUN_CORE eRenderGeometryBarrierAccess before_access,
		KUN_CORE eRenderGeometryBarrierAccess after_access,
		KUN_CORE eRenderGeometryBarrierStage before_stage,
		KUN_CORE eRenderGeometryBarrierStage after_stage) override;
	void Copy_Buffer(KUN_CORE ktkRenderGeometryBufferHandle dst_buffer,
		kun_ktk uint64_t dst_offset, KUN_CORE ktkRenderGeometryBufferHandle src_buffer,
		kun_ktk uint64_t src_offset, kun_ktk uint64_t size_bytes) override;
	void Draw_Indexed_Indirect(KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint32_t max_draw_count,
		kun_ktk uint32_t stride_bytes,
		KUN_CORE ktkRenderGeometryBufferHandle count_buffer,
		kun_ktk uint64_t count_buffer_offset_bytes) override;

	kun_ktk uint32_t Get_Back_Buffer_Width(void) const override;
	kun_ktk uint32_t Get_Back_Buffer_Height(void) const override;

private:
	/// \~english the frame-level command guard: the bind/draw commands are
	/// only legal between Begin_Render_Pass and End_Render_Pass — a
	/// violation is a loud no-op for that command (a programmer error must
	/// not corrupt the open command list). The compute/copy commands are
	/// the mirror image: OUTSIDE a render pass only.
	bool is_inside_render_pass(void) const noexcept;
	void set_compute_buffer_binding(kun_ktk uint32_t binding_index,
		KUN_CORE ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint64_t size_bytes,
		kun_ktk uint32_t structure_stride);
	void bind_graphics_descriptor_set_if_complete(
		KUN_CORE ktkRenderGeometryPipelineHandle pipeline);

private:
	ktkRenderDevice* m_p_device;
	::nri::Descriptor* m_p_color_view;
	ktkRenderGeometryManager* m_p_geometry_manager;
	kun_ktk uint32_t m_width;
	kun_ktk uint32_t m_height;
	bool m_is_inside_render_pass{};
	/// \~english the compute segment state (task K11 phase 4): the bound
	/// compute pipeline between Set_Compute_Pipeline and Dispatch — the
	/// push-constant and dispatch commands validate against it
	KUN_CORE ktkRenderGeometryPipelineHandle m_bound_compute_pipeline{
		KUN_CORE kInvalidRenderGeometryPipelineHandle};
	KUN_CORE ktkRenderGeometryPipelineHandle m_bound_graphics_pipeline{
		KUN_CORE kInvalidRenderGeometryPipelineHandle};
};

KOTEK_END_NAMESPACE_RENDER_NRI
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
