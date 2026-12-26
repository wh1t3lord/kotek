#pragma once

#if defined(KOTEK_USE_RENDER_SOKOL_GL)
	// The includer supplies sokol_gfx.h first. Do not include it here: in the
	// SOKOL_IMPL translation unit a second include would emit Sokol twice.

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	// Native GL buffer injection is confined to the SOKOL_IMPL translation unit,
	// where Sokol's embedded GL loader is available. Callers keep sg_buffer ids.
	void* create_gl_stream_buffer(KUN_KOTEK uint32_t byte_size,
		sg_buffer_type type, const char* p_label, sg_buffer* p_out_buffer) noexcept;
	bool update_gl_stream_buffer(void* p_native_buffer, sg_buffer_type type,
		KUN_KOTEK uint32_t byte_offset, const void* p_data,
		KUN_KOTEK uint32_t byte_size) noexcept;
	void destroy_gl_stream_buffer(void* p_native_buffer) noexcept;
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
#endif
