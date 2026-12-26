#pragma once

#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	#include <sokol_gfx.h>

inline sg_shader_desc zircon_sokol_make_csg_shader_desc(
	const void* p_vertex_bytecode, KUN_KOTEK uint32_t vertex_size,
	const void* p_fragment_bytecode, KUN_KOTEK uint32_t fragment_size)
{
	sg_shader_desc desc = {};
	desc.attrs[0].sem_name = "POSITION";
	desc.attrs[1].sem_name = "NORMAL";
	desc.attrs[2].sem_name = "COLOR";
	desc.vs.bytecode.ptr = p_vertex_bytecode;
	desc.vs.bytecode.size = vertex_size;
	desc.vs.uniform_blocks[0].size = sizeof(float) * 16;
	desc.vs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
	desc.vs.uniform_blocks[0].uniforms[0].name = "u_viewProj";
	desc.vs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_MAT4;
	desc.vs.uniform_blocks[0].uniforms[0].array_count = 1;
	desc.fs.bytecode.ptr = p_fragment_bytecode;
	desc.fs.bytecode.size = fragment_size;
	desc.fs.uniform_blocks[0].size = sizeof(float) * 16;
	desc.fs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
	const char* p_names[] = {"u_lightDir", "u_lightColor", "u_ambient", "u_cameraPos"};
	for (KUN_KOTEK uint32_t index = 0; index < 4; ++index)
	{
		desc.fs.uniform_blocks[0].uniforms[index].name = p_names[index];
		desc.fs.uniform_blocks[0].uniforms[index].type = SG_UNIFORMTYPE_FLOAT4;
		desc.fs.uniform_blocks[0].uniforms[index].array_count = 1;
	}
	desc.label = "zircon_csg_shader";
	return desc;
}

inline sg_shader_desc zircon_sokol_make_unlit_shader_desc(
	const void* p_vertex_bytecode, KUN_KOTEK uint32_t vertex_size,
	const void* p_fragment_bytecode, KUN_KOTEK uint32_t fragment_size)
{
	sg_shader_desc desc = {};
	desc.attrs[0].sem_name = "POSITION";
	desc.vs.bytecode.ptr = p_vertex_bytecode;
	desc.vs.bytecode.size = vertex_size;
	desc.vs.uniform_blocks[0].size = sizeof(float) * 16;
	desc.vs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
	desc.vs.uniform_blocks[0].uniforms[0].name = "u_modelViewProj";
	desc.vs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_MAT4;
	desc.vs.uniform_blocks[0].uniforms[0].array_count = 1;
	desc.fs.bytecode.ptr = p_fragment_bytecode;
	desc.fs.bytecode.size = fragment_size;
	desc.fs.uniform_blocks[0].size = sizeof(float) * 4;
	desc.fs.uniform_blocks[0].layout = SG_UNIFORMLAYOUT_NATIVE;
	desc.fs.uniform_blocks[0].uniforms[0].name = "u_color";
	desc.fs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_FLOAT4;
	desc.fs.uniform_blocks[0].uniforms[0].array_count = 1;
	desc.label = "zircon_unlit_shader";
	return desc;
}
#endif
