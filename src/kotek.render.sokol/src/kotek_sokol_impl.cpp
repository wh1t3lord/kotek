#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#define SOKOL_IMPL
	#define SOKOL_IMGUI_NO_SOKOL_APP
	#if defined(KOTEK_USE_RENDER_SOKOL_GL)
		#define SOKOL_GLCORE33
	#else
		#define SOKOL_D3D11
		#include <d3d11.h>
	#endif
	#include <sokol_gfx.h>
	#include <util/sokol_imgui.h>
#endif

#if defined(KOTEK_USE_RENDER_SOKOL_GL)
	#include "kotek_sokol_gl_backend.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	namespace
	{
		GLenum gl_buffer_target(sg_buffer_type type) noexcept
		{
			return type == SG_BUFFERTYPE_INDEXBUFFER
				? GL_ELEMENT_ARRAY_BUFFER : GL_ARRAY_BUFFER;
		}

		GLenum gl_buffer_binding_query(sg_buffer_type type) noexcept
		{
			// GL_ARRAY_BUFFER_BINDING=0x8894, GL_ELEMENT_ARRAY_BUFFER_BINDING=0x8895.
			// Sokol's embedded Win32 loader omits these two query-only names.
			return type == SG_BUFFERTYPE_INDEXBUFFER
				? static_cast<GLenum>(0x8895) : static_cast<GLenum>(0x8894);
		}
	}

	void* create_gl_stream_buffer(KUN_KOTEK uint32_t byte_size,
		sg_buffer_type type, const char* p_label, sg_buffer* p_out_buffer) noexcept
	{
		if (!byte_size || !p_out_buffer)
			return nullptr;
		const GLenum target = gl_buffer_target(type);
		GLint previous_binding = 0;
		glGetIntegerv(gl_buffer_binding_query(type), &previous_binding);
		GLuint buffer = 0;
		glGenBuffers(1, &buffer);
		if (!buffer)
			return nullptr;
		glBindBuffer(target, buffer);
		glBufferData(target, static_cast<GLsizeiptr>(byte_size), nullptr, GL_STREAM_DRAW);
		glBindBuffer(target, previous_binding);

		sg_buffer_desc desc = {};
		desc.size = byte_size;
		desc.type = type;
		desc.usage = SG_USAGE_STREAM;
		desc.label = p_label;
		for (KUN_KOTEK uint32_t slot = 0; slot < SG_NUM_INFLIGHT_FRAMES; ++slot)
			desc.gl_buffers[slot] = buffer;
		*p_out_buffer = sg_make_buffer(&desc);
		if (p_out_buffer->id == 0)
		{
			glDeleteBuffers(1, &buffer);
			return nullptr;
		}
		return reinterpret_cast<void*>(static_cast<KUN_KOTEK size_t>(buffer));
	}

	bool update_gl_stream_buffer(void* p_native_buffer, sg_buffer_type type,
		KUN_KOTEK uint32_t byte_offset, const void* p_data,
		KUN_KOTEK uint32_t byte_size) noexcept
	{
		if (!p_native_buffer || !p_data || !byte_size)
			return false;
		const GLuint buffer = static_cast<GLuint>(
			reinterpret_cast<KUN_KOTEK size_t>(p_native_buffer));
		const GLenum target = gl_buffer_target(type);
		GLint previous_binding = 0;
		glGetIntegerv(gl_buffer_binding_query(type), &previous_binding);
		glBindBuffer(target, buffer);
		glBufferSubData(target, static_cast<GLintptr>(byte_offset),
			static_cast<GLsizeiptr>(byte_size), p_data);
		glBindBuffer(target, previous_binding);
		return glGetError() == GL_NO_ERROR;
	}

	void destroy_gl_stream_buffer(void* p_native_buffer) noexcept
	{
		if (!p_native_buffer)
			return;
		const GLuint buffer = static_cast<GLuint>(
			reinterpret_cast<KUN_KOTEK size_t>(p_native_buffer));
		glDeleteBuffers(1, &buffer);
	}
}
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
#endif
