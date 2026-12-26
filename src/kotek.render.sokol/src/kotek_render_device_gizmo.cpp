#include "../include/kotek_render_device.h"

#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#include <sokol_gfx.h>
	#include "kotek_render_sokol_shader_utils.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	bool ktkRenderDevice::Initialize_Gizmo(const void* p_vertex_bytecode,
		KUN_KOTEK uint32_t vertex_size, const void* p_fragment_bytecode,
		KUN_KOTEK uint32_t fragment_size, const void* p_vertices,
		KUN_KOTEK uint32_t vertex_count, const KUN_KOTEK uint16_t* p_indices,
		KUN_KOTEK uint32_t index_count) noexcept
	{
		if (this->Is_Gizmo_Ready())
			return true;
		if (!this->m_initialized || !p_vertex_bytecode || !p_fragment_bytecode ||
			!p_vertices || !p_indices || !vertex_size || !fragment_size ||
			!vertex_count || !index_count)
			return false;

		sg_shader_desc shader_desc = zircon_sokol_make_unlit_shader_desc(
			p_vertex_bytecode, vertex_size, p_fragment_bytecode, fragment_size);
		this->m_gizmo.m_shader_id = sg_make_shader(&shader_desc).id;
		sg_pipeline_desc pipeline_desc = {};
		pipeline_desc.shader.id = this->m_gizmo.m_shader_id;
		pipeline_desc.layout.buffers[0].stride = sizeof(float) * 3;
		pipeline_desc.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
		pipeline_desc.layout.attrs[0].offset = 0;
		pipeline_desc.index_type = SG_INDEXTYPE_UINT16;
		pipeline_desc.depth.compare = SG_COMPAREFUNC_ALWAYS;
		pipeline_desc.depth.write_enabled = false;
		pipeline_desc.cull_mode = SG_CULLMODE_NONE;
		pipeline_desc.colors[0].blend.enabled = true;
		pipeline_desc.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
		pipeline_desc.colors[0].blend.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		pipeline_desc.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_SRC_ALPHA;
		pipeline_desc.colors[0].blend.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		pipeline_desc.label = "zircon_gizmo";
		this->m_gizmo.m_pipeline_id = sg_make_pipeline(&pipeline_desc).id;

		sg_buffer_desc vertex_desc = {};
		vertex_desc.size = vertex_count * sizeof(float) * 3;
		vertex_desc.data.ptr = p_vertices;
		vertex_desc.data.size = vertex_desc.size;
		vertex_desc.label = "zircon_gizmo_vertices";
		this->m_gizmo.m_vertex_buffer_id = sg_make_buffer(&vertex_desc).id;
		sg_buffer_desc index_desc = {};
		index_desc.type = SG_BUFFERTYPE_INDEXBUFFER;
		index_desc.size = index_count * sizeof(KUN_KOTEK uint16_t);
		index_desc.data.ptr = p_indices;
		index_desc.data.size = index_desc.size;
		index_desc.label = "zircon_gizmo_indices";
		this->m_gizmo.m_index_buffer_id = sg_make_buffer(&index_desc).id;
		this->m_gizmo.m_index_count = index_count;

		const sg_shader shader = {this->m_gizmo.m_shader_id};
		const sg_pipeline pipeline = {this->m_gizmo.m_pipeline_id};
		const sg_buffer vertex_buffer = {this->m_gizmo.m_vertex_buffer_id};
		const sg_buffer index_buffer = {this->m_gizmo.m_index_buffer_id};
		const bool valid = sg_query_shader_state(shader) == SG_RESOURCESTATE_VALID &&
			sg_query_pipeline_state(pipeline) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(vertex_buffer) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(index_buffer) == SG_RESOURCESTATE_VALID;
		if (!valid)
		{
			this->Shutdown_Gizmo();
			return false;
		}
		return true;
	}

	void ktkRenderDevice::Shutdown_Gizmo(void) noexcept
	{
		const sg_buffer index_buffer = {this->m_gizmo.m_index_buffer_id};
		const sg_buffer vertex_buffer = {this->m_gizmo.m_vertex_buffer_id};
		if (index_buffer.id) sg_destroy_buffer(index_buffer);
		if (vertex_buffer.id) sg_destroy_buffer(vertex_buffer);
		const sg_pipeline pipeline = {this->m_gizmo.m_pipeline_id};
		if (pipeline.id) sg_destroy_pipeline(pipeline);
		const sg_shader shader = {this->m_gizmo.m_shader_id};
		if (shader.id) sg_destroy_shader(shader);
		this->m_gizmo = gizmo_resources_t{};
	}

	bool ktkRenderDevice::Is_Gizmo_Ready(void) const noexcept
	{
		return this->m_gizmo.m_shader_id && this->m_gizmo.m_pipeline_id &&
			this->m_gizmo.m_vertex_buffer_id && this->m_gizmo.m_index_buffer_id;
	}

	void ktkRenderDevice::Draw_Gizmo(const ktkRenderSokolUnlitParams& params,
		KUN_KOTEK uint32_t index_offset, KUN_KOTEK uint32_t index_count,
		int x, int y, int width, int height) noexcept
	{
		if (!this->Is_Gizmo_Ready() || width <= 0 || height <= 0 ||
			index_offset > this->m_gizmo.m_index_count ||
			index_count > this->m_gizmo.m_index_count - index_offset)
			return;
		sg_apply_viewport(x, y, width, height, true);
		sg_apply_scissor_rect(x, y, width, height, true);
		const sg_pipeline pipeline = {this->m_gizmo.m_pipeline_id};
		sg_apply_pipeline(pipeline);
		sg_bindings bindings = {};
		bindings.vertex_buffers[0].id = this->m_gizmo.m_vertex_buffer_id;
		bindings.index_buffer.id = this->m_gizmo.m_index_buffer_id;
		sg_apply_bindings(&bindings);
		const sg_range vertex_uniforms = {&params, sizeof(float) * 16};
		sg_apply_uniforms(SG_SHADERSTAGE_VS, 0, &vertex_uniforms);
		const sg_range fragment_uniforms = {params.m_color, sizeof(params.m_color)};
		sg_apply_uniforms(SG_SHADERSTAGE_FS, 0, &fragment_uniforms);
		sg_draw(index_offset, index_count, 1);
		++this->m_gizmo.m_draw_count_this_frame;
	}

	KUN_KOTEK uint32_t ktkRenderDevice::Get_Gizmo_DrawCountThisFrame(void) const noexcept
	{
		return this->m_gizmo.m_draw_count_this_frame;
	}
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
#else
KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	bool ktkRenderDevice::Initialize_Gizmo(const void*, KUN_KOTEK uint32_t,
		const void*, KUN_KOTEK uint32_t, const void*, KUN_KOTEK uint32_t,
		const KUN_KOTEK uint16_t*, KUN_KOTEK uint32_t) noexcept { return false; }
	void ktkRenderDevice::Shutdown_Gizmo(void) noexcept {}
	bool ktkRenderDevice::Is_Gizmo_Ready(void) const noexcept { return false; }
	void ktkRenderDevice::Draw_Gizmo(const ktkRenderSokolUnlitParams&,
		KUN_KOTEK uint32_t, KUN_KOTEK uint32_t, int, int, int, int) noexcept {}
	KUN_KOTEK uint32_t ktkRenderDevice::Get_Gizmo_DrawCountThisFrame(void) const noexcept
	{
		return 0;
	}
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
#endif
