#include "../include/kotek_render_device.h"

#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#include <sokol_gfx.h>
	#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		#include "kotek_sokol_gl_backend.h"
	#else
		#include <d3d11.h>
	#endif
	#include <cstring>
	#include "kotek_render_sokol_shader_utils.h"

namespace
{
	void* zircon_sokol_create_dynamic_buffer(void* p_native_device,
		KUN_KOTEK uint32_t byte_size, sg_buffer_type type, const char* p_label,
		sg_buffer* p_out_buffer) noexcept
	{
		if (!p_out_buffer || byte_size == 0)
			return nullptr;
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		(void)p_native_device;
		return KUN_KOTEK KUN_RENDER sokol::create_gl_stream_buffer(
			byte_size, type, p_label, p_out_buffer);
#else
		auto* p_device = static_cast<ID3D11Device*>(p_native_device);
		if (!p_device)
			return nullptr;
		D3D11_BUFFER_DESC desc = {};
		desc.ByteWidth = byte_size;
		desc.Usage = D3D11_USAGE_DYNAMIC;
		desc.BindFlags = type == SG_BUFFERTYPE_INDEXBUFFER
			? D3D11_BIND_INDEX_BUFFER : D3D11_BIND_VERTEX_BUFFER;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
		ID3D11Buffer* p_buffer = nullptr;
		if (FAILED(p_device->CreateBuffer(&desc, nullptr, &p_buffer)) || !p_buffer)
			return nullptr;
		sg_buffer_desc wrap = {};
		wrap.size = byte_size;
		wrap.type = type;
		wrap.usage = SG_USAGE_STREAM;
		wrap.d3d11_buffer = p_buffer;
		wrap.label = p_label;
		*p_out_buffer = sg_make_buffer(&wrap);
		if (!p_out_buffer->id)
		{
			p_buffer->Release();
			return nullptr;
		}
		return p_buffer;
#endif
	}

	bool zircon_sokol_update_dynamic_buffer(void* p_native_context,
		void* p_native_buffer, sg_buffer_type type, KUN_KOTEK uint32_t element_size,
		KUN_KOTEK uint32_t offset, const void* p_elements,
		KUN_KOTEK uint32_t count) noexcept
	{
		if (!p_native_buffer || !p_elements || count == 0)
			return false;
		const KUN_KOTEK uint32_t byte_size = count * element_size;
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		(void)p_native_context;
		return KUN_KOTEK KUN_RENDER sokol::update_gl_stream_buffer(
			p_native_buffer, type, offset * element_size, p_elements, byte_size);
#else
		auto* p_context = static_cast<ID3D11DeviceContext*>(p_native_context);
		auto* p_buffer = static_cast<ID3D11Buffer*>(p_native_buffer);
		if (!p_context)
			return false;
		D3D11_MAPPED_SUBRESOURCE mapped = {};
		const HRESULT map_result = p_context->Map(p_buffer, 0,
			D3D11_MAP_WRITE_NO_OVERWRITE, 0, &mapped);
		if (FAILED(map_result))
			return false;
		memcpy(static_cast<KUN_KOTEK uint8_t*>(mapped.pData) +
			offset * element_size, p_elements, byte_size);
		p_context->Unmap(p_buffer, 0);
		return true;
#endif
	}

	void zircon_sokol_destroy_dynamic_buffer(void* p_native_buffer) noexcept
	{
#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		KUN_KOTEK KUN_RENDER sokol::destroy_gl_stream_buffer(p_native_buffer);
#else
		if (p_native_buffer)
			static_cast<ID3D11Buffer*>(p_native_buffer)->Release();
#endif
	}
}

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	bool ktkRenderDevice::Initialize_Csg(const void* p_vertex_bytecode,
		KUN_KOTEK uint32_t vertex_size, const void* p_fragment_bytecode,
		KUN_KOTEK uint32_t fragment_size, const void* p_unlit_vertex_bytecode,
		KUN_KOTEK uint32_t unlit_vertex_size, const void* p_unlit_fragment_bytecode,
		KUN_KOTEK uint32_t unlit_fragment_size, KUN_KOTEK uint32_t max_vertices,
		KUN_KOTEK uint32_t max_indices, KUN_KOTEK uint32_t max_line_indices) noexcept
	{
		if (this->Is_Csg_Ready())
			return true;
		if (!this->m_initialized || !p_vertex_bytecode || !p_fragment_bytecode ||
			!p_unlit_vertex_bytecode || !p_unlit_fragment_bytecode || !vertex_size ||
			!fragment_size || !unlit_vertex_size || !unlit_fragment_size ||
			!max_vertices || !max_indices || !max_line_indices)
			return false;

		sg_shader_desc solid_desc = zircon_sokol_make_csg_shader_desc(
			p_vertex_bytecode, vertex_size, p_fragment_bytecode, fragment_size);
		this->m_csg.m_shader_id = sg_make_shader(&solid_desc).id;
		sg_shader_desc unlit_desc = zircon_sokol_make_unlit_shader_desc(
			p_unlit_vertex_bytecode, unlit_vertex_size, p_unlit_fragment_bytecode,
			unlit_fragment_size);
		this->m_csg.m_unlit_shader_id = sg_make_shader(&unlit_desc).id;

		for (KUN_KOTEK uint8_t pipeline_index = 0; pipeline_index < 2; ++pipeline_index)
		{
			sg_pipeline_desc desc = {};
			desc.shader.id = this->m_csg.m_shader_id;
			desc.layout.buffers[0].stride = sizeof(ktkRenderSokolPackedVertex);
			desc.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
			desc.layout.attrs[0].offset = 0;
			desc.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT3;
			desc.layout.attrs[1].offset = sizeof(float) * 3;
			desc.layout.attrs[2].format = SG_VERTEXFORMAT_UBYTE4N;
			desc.layout.attrs[2].offset = sizeof(float) * 6;
			desc.index_type = SG_INDEXTYPE_UINT32;
			desc.depth.compare = SG_COMPAREFUNC_LESS;
			desc.depth.write_enabled = true;
			desc.cull_mode = pipeline_index == 0 ? SG_CULLMODE_BACK : SG_CULLMODE_NONE;
			desc.label = pipeline_index == 0 ? "zircon_csg_cull" : "zircon_csg_no_cull";
			const KUN_KOTEK uint32_t id = sg_make_pipeline(&desc).id;
			if (pipeline_index == 0)
				this->m_csg.m_pipeline_cull_id = id;
			else
				this->m_csg.m_pipeline_no_cull_id = id;
		}

		sg_pipeline_desc wire_desc = {};
		wire_desc.shader.id = this->m_csg.m_unlit_shader_id;
		wire_desc.layout.buffers[0].stride = sizeof(ktkRenderSokolPackedVertex);
		wire_desc.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT3;
		wire_desc.layout.attrs[0].offset = 0;
		wire_desc.index_type = SG_INDEXTYPE_UINT32;
		wire_desc.primitive_type = SG_PRIMITIVETYPE_LINES;
		wire_desc.depth.compare = SG_COMPAREFUNC_ALWAYS;
		wire_desc.depth.write_enabled = false;
		wire_desc.cull_mode = SG_CULLMODE_NONE;
		wire_desc.colors[0].blend.enabled = true;
		wire_desc.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
		wire_desc.colors[0].blend.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		wire_desc.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_SRC_ALPHA;
		wire_desc.colors[0].blend.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		wire_desc.label = "zircon_csg_wire";
		this->m_csg.m_unlit_pipeline_id = sg_make_pipeline(&wire_desc).id;

		this->m_csg.m_vertex_capacity = max_vertices;
		this->m_csg.m_index_capacity = max_indices;
		this->m_csg.m_line_index_capacity = max_line_indices;
		const KUN_KOTEK uint32_t vertex_bytes =
			max_vertices * sizeof(ktkRenderSokolPackedVertex);
		const KUN_KOTEK uint32_t index_bytes = max_indices * sizeof(KUN_KOTEK uint32_t);
		const KUN_KOTEK uint32_t line_bytes = max_line_indices * sizeof(KUN_KOTEK uint32_t);
		sg_buffer new_vertex_buffer = {};
		sg_buffer new_index_buffer = {};
		sg_buffer new_line_buffer = {};
		this->m_csg.m_p_vertex_buffer = zircon_sokol_create_dynamic_buffer(
			this->m_p_d3d_device, vertex_bytes, SG_BUFFERTYPE_VERTEXBUFFER,
			"zircon_csg_vertices", &new_vertex_buffer);
		this->m_csg.m_p_index_buffer = zircon_sokol_create_dynamic_buffer(
			this->m_p_d3d_device, index_bytes, SG_BUFFERTYPE_INDEXBUFFER,
			"zircon_csg_indices", &new_index_buffer);
		this->m_csg.m_p_line_index_buffer = zircon_sokol_create_dynamic_buffer(
			this->m_p_d3d_device, line_bytes, SG_BUFFERTYPE_INDEXBUFFER,
			"zircon_csg_line_indices", &new_line_buffer);
		this->m_csg.m_vertex_buffer_id = new_vertex_buffer.id;
		this->m_csg.m_index_buffer_id = new_index_buffer.id;
		this->m_csg.m_line_index_buffer_id = new_line_buffer.id;

		const sg_shader solid_shader = {this->m_csg.m_shader_id};
		const sg_shader unlit_shader = {this->m_csg.m_unlit_shader_id};
		const sg_pipeline cull_pipeline = {this->m_csg.m_pipeline_cull_id};
		const sg_pipeline no_cull_pipeline = {this->m_csg.m_pipeline_no_cull_id};
		const sg_pipeline wire_pipeline = {this->m_csg.m_unlit_pipeline_id};
		const sg_buffer vertex_buffer = {this->m_csg.m_vertex_buffer_id};
		const sg_buffer index_buffer = {this->m_csg.m_index_buffer_id};
		const sg_buffer line_buffer = {this->m_csg.m_line_index_buffer_id};
		const bool valid =
			sg_query_shader_state(solid_shader) == SG_RESOURCESTATE_VALID &&
			sg_query_shader_state(unlit_shader) == SG_RESOURCESTATE_VALID &&
			sg_query_pipeline_state(cull_pipeline) == SG_RESOURCESTATE_VALID &&
			sg_query_pipeline_state(no_cull_pipeline) == SG_RESOURCESTATE_VALID &&
			sg_query_pipeline_state(wire_pipeline) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(vertex_buffer) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(index_buffer) == SG_RESOURCESTATE_VALID &&
			sg_query_buffer_state(line_buffer) == SG_RESOURCESTATE_VALID &&
			this->m_csg.m_p_vertex_buffer && this->m_csg.m_p_index_buffer &&
			this->m_csg.m_p_line_index_buffer;
		if (!valid)
		{
			this->log_d3d11_messages();
			this->Shutdown_Csg();
			return false;
		}
		return true;
	}

	void ktkRenderDevice::Shutdown_Csg(void) noexcept
	{
		const sg_buffer vertex_buffer = {this->m_csg.m_vertex_buffer_id};
		const sg_buffer index_buffer = {this->m_csg.m_index_buffer_id};
		const sg_buffer line_buffer = {this->m_csg.m_line_index_buffer_id};
		if (vertex_buffer.id) sg_destroy_buffer(vertex_buffer);
		if (index_buffer.id) sg_destroy_buffer(index_buffer);
		if (line_buffer.id) sg_destroy_buffer(line_buffer);
		zircon_sokol_destroy_dynamic_buffer(this->m_csg.m_p_vertex_buffer);
		zircon_sokol_destroy_dynamic_buffer(this->m_csg.m_p_index_buffer);
		zircon_sokol_destroy_dynamic_buffer(this->m_csg.m_p_line_index_buffer);
		const sg_pipeline cull = {this->m_csg.m_pipeline_cull_id};
		const sg_pipeline no_cull = {this->m_csg.m_pipeline_no_cull_id};
		const sg_pipeline wire = {this->m_csg.m_unlit_pipeline_id};
		if (cull.id) sg_destroy_pipeline(cull);
		if (no_cull.id) sg_destroy_pipeline(no_cull);
		if (wire.id) sg_destroy_pipeline(wire);
		const sg_shader solid = {this->m_csg.m_shader_id};
		const sg_shader unlit = {this->m_csg.m_unlit_shader_id};
		if (solid.id) sg_destroy_shader(solid);
		if (unlit.id) sg_destroy_shader(unlit);
		this->m_csg = csg_resources_t{};
	}

	bool ktkRenderDevice::Is_Csg_Ready(void) const noexcept
	{
		return this->m_csg.m_shader_id && this->m_csg.m_pipeline_cull_id &&
			this->m_csg.m_pipeline_no_cull_id && this->m_csg.m_unlit_shader_id &&
			this->m_csg.m_unlit_pipeline_id && this->m_csg.m_vertex_buffer_id &&
			this->m_csg.m_index_buffer_id && this->m_csg.m_line_index_buffer_id &&
			this->m_csg.m_p_vertex_buffer && this->m_csg.m_p_index_buffer &&
			this->m_csg.m_p_line_index_buffer;
	}

	bool ktkRenderDevice::Update_Csg_Vertices(KUN_KOTEK uint32_t offset,
		const void* p_vertices, KUN_KOTEK uint32_t count) noexcept
	{
		if (!this->Is_Csg_Ready() || offset > this->m_csg.m_vertex_capacity ||
			count > this->m_csg.m_vertex_capacity - offset)
			return false;
		return zircon_sokol_update_dynamic_buffer(this->m_p_d3d_context,
			this->m_csg.m_p_vertex_buffer, SG_BUFFERTYPE_VERTEXBUFFER,
			sizeof(ktkRenderSokolPackedVertex), offset, p_vertices, count);
	}

	bool ktkRenderDevice::Update_Csg_Indices(KUN_KOTEK uint32_t offset,
		const KUN_KOTEK uint32_t* p_indices, KUN_KOTEK uint32_t count) noexcept
	{
		if (!this->Is_Csg_Ready() || offset > this->m_csg.m_index_capacity ||
			count > this->m_csg.m_index_capacity - offset)
			return false;
		return zircon_sokol_update_dynamic_buffer(this->m_p_d3d_context,
			this->m_csg.m_p_index_buffer, SG_BUFFERTYPE_INDEXBUFFER,
			sizeof(KUN_KOTEK uint32_t), offset, p_indices, count);
	}

	bool ktkRenderDevice::Update_Csg_LineIndices(KUN_KOTEK uint32_t offset,
		const KUN_KOTEK uint32_t* p_indices, KUN_KOTEK uint32_t count) noexcept
	{
		if (!this->Is_Csg_Ready() || offset > this->m_csg.m_line_index_capacity ||
			count > this->m_csg.m_line_index_capacity - offset)
			return false;
		return zircon_sokol_update_dynamic_buffer(this->m_p_d3d_context,
			this->m_csg.m_p_line_index_buffer, SG_BUFFERTYPE_INDEXBUFFER,
			sizeof(KUN_KOTEK uint32_t), offset, p_indices, count);
	}

	void ktkRenderDevice::Draw_Csg(const ktkRenderSokolCsgParams& params,
		KUN_KOTEK uint32_t index_count, KUN_KOTEK uint32_t line_index_count,
		bool show_backfaces, bool show_triangulation,
		int x, int y, int width, int height) noexcept
	{
		if (!this->Is_Csg_Ready() || width <= 0 || height <= 0)
			return;
		sg_apply_viewport(x, y, width, height, true);
		sg_apply_scissor_rect(x, y, width, height, true);
		if (index_count)
		{
			const sg_pipeline pipeline = {show_backfaces
				? this->m_csg.m_pipeline_no_cull_id
				: this->m_csg.m_pipeline_cull_id};
			sg_apply_pipeline(pipeline);
			sg_bindings bindings = {};
			bindings.vertex_buffers[0].id = this->m_csg.m_vertex_buffer_id;
			bindings.index_buffer.id = this->m_csg.m_index_buffer_id;
			sg_apply_bindings(&bindings);
			const sg_range vertex_uniforms = {&params, sizeof(float) * 16};
			sg_apply_uniforms(SG_SHADERSTAGE_VS, 0, &vertex_uniforms);
			const sg_range fragment_uniforms = {&params.m_light_direction, sizeof(float) * 16};
			sg_apply_uniforms(SG_SHADERSTAGE_FS, 0, &fragment_uniforms);
			sg_draw(0, index_count, 1);
			++this->m_csg.m_draw_count_this_frame;
		}
		if (show_triangulation && line_index_count)
		{
			const sg_pipeline pipeline = {this->m_csg.m_unlit_pipeline_id};
			sg_apply_pipeline(pipeline);
			sg_bindings bindings = {};
			bindings.vertex_buffers[0].id = this->m_csg.m_vertex_buffer_id;
			bindings.index_buffer.id = this->m_csg.m_line_index_buffer_id;
			sg_apply_bindings(&bindings);
			ktkRenderSokolUnlitParams unlit = {};
			for (KUN_KOTEK uint8_t element = 0; element < 16; ++element)
				unlit.m_model_view_projection[element] = params.m_view_projection[element];
			unlit.m_color[0] = 0.20f;
			unlit.m_color[1] = 0.85f;
			unlit.m_color[2] = 1.0f;
			unlit.m_color[3] = 0.45f;
			const sg_range vertex_uniforms = {&unlit, sizeof(float) * 16};
			sg_apply_uniforms(SG_SHADERSTAGE_VS, 0, &vertex_uniforms);
			const sg_range fragment_uniforms = {unlit.m_color, sizeof(unlit.m_color)};
			sg_apply_uniforms(SG_SHADERSTAGE_FS, 0, &fragment_uniforms);
			sg_draw(0, line_index_count, 1);
			++this->m_csg.m_draw_count_this_frame;
		}
	}

	KUN_KOTEK uint32_t ktkRenderDevice::Get_Csg_DrawCountThisFrame(void) const noexcept
	{
		return this->m_csg.m_draw_count_this_frame;
	}
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
#else
KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	bool ktkRenderDevice::Initialize_Csg(const void*, KUN_KOTEK uint32_t,
		const void*, KUN_KOTEK uint32_t, const void*, KUN_KOTEK uint32_t,
		const void*, KUN_KOTEK uint32_t, KUN_KOTEK uint32_t,
		KUN_KOTEK uint32_t, KUN_KOTEK uint32_t) noexcept { return false; }
	void ktkRenderDevice::Shutdown_Csg(void) noexcept {}
	bool ktkRenderDevice::Is_Csg_Ready(void) const noexcept { return false; }
	bool ktkRenderDevice::Update_Csg_Vertices(KUN_KOTEK uint32_t,
		const void*, KUN_KOTEK uint32_t) noexcept { return false; }
	bool ktkRenderDevice::Update_Csg_Indices(KUN_KOTEK uint32_t,
		const KUN_KOTEK uint32_t*, KUN_KOTEK uint32_t) noexcept { return false; }
	bool ktkRenderDevice::Update_Csg_LineIndices(KUN_KOTEK uint32_t,
		const KUN_KOTEK uint32_t*, KUN_KOTEK uint32_t) noexcept { return false; }
	void ktkRenderDevice::Draw_Csg(const ktkRenderSokolCsgParams&,
		KUN_KOTEK uint32_t, KUN_KOTEK uint32_t, bool, bool,
		int, int, int, int) noexcept {}
	KUN_KOTEK uint32_t ktkRenderDevice::Get_Csg_DrawCountThisFrame(void) const noexcept
	{
		return 0;
	}
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
#endif
