#include "../include/kotek_render_resource_manager.h"
#include "../include/kotek_render_texture_manager.h"
#include "../include/kotek_render_shader_manager.h"
#include "../include/kotek_render_geometry_manager.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
KOTEK_BEGIN_NAMESPACE_RENDER_BGFX
ktkRenderResourceManager::ktkRenderResourceManager(
	kun_core ktkIRenderDevice* p_device,
	kun_core ktkMainManager* p_manager
) :
	m_p_render_device{p_device}, m_p_render_manager_texture{},
	m_p_render_manager_shader{}, m_p_main_manager{p_manager}
{
}

ktkRenderResourceManager::~ktkRenderResourceManager(void)
{
	if (this->m_p_render_manager_texture)
	{
		delete this->m_p_render_manager_texture;
		this->m_p_render_manager_texture = nullptr;
	}

	if (this->m_p_render_manager_shader)
	{
		delete this->m_p_render_manager_shader;
		this->m_p_render_manager_shader = nullptr;
	}

	if (this->m_p_render_manager_geometry)
	{
		delete this->m_p_render_manager_geometry;
		this->m_p_render_manager_geometry = nullptr;
	}
}

void ktkRenderResourceManager::Initialize(
	kun_core ktkIRenderDevice* p_raw_device,
	kun_core ktkIRenderSwapchain* p_raw_swapchain,
	kun_ktk size_t memory_size
)
{
	KOTEK_ASSERT(
		p_raw_device, "you can't pass an invalid interface"
	);
	KOTEK_ASSERT(
		p_raw_swapchain, "you can't pass an invalid interface"
	);

	this->m_p_render_manager_texture =
		new ktkRenderTextureManager(this->m_p_main_manager);
	this->m_p_render_manager_shader =
		new ktkRenderShaderManager(this->m_p_main_manager);
	this->m_p_render_manager_geometry =
		new ktkRenderGeometryManager();

	kun_ktk size_t total_memory = memory_size;

	auto tex_mem = kun_ktk align_down<kun_ktk size_t>(
		(((memory_size / 100) * 70)), 2
	);
	this->m_p_render_manager_texture->Initialize(tex_mem);

	total_memory -= tex_mem;

	auto shader_manager_memory =
		kun_ktk align_down<kun_ktk size_t>(
			(((memory_size / 100) * 10)), 2
		);
	this->m_p_render_manager_shader->Initialize(
		shader_manager_memory
	);

	total_memory -= shader_manager_memory;

	this->m_p_render_manager_geometry->Initialize(total_memory);
}

void ktkRenderResourceManager::Shutdown(
	kun_core ktkIRenderDevice* p_raw_device
)
{
	KOTEK_ASSERT(
		p_raw_device, "you can't pass an invalid interface"
	);

	if (this->m_p_render_manager_texture)
		this->m_p_render_manager_texture->Shutdown();

	if (this->m_p_render_manager_shader)
		this->m_p_render_manager_shader->Shutdown();

	if (this->m_p_render_manager_geometry)
		this->m_p_render_manager_geometry->Shutdown();
}

void ktkRenderResourceManager::Resize(
	kun_core ktkIRenderDevice* p_raw_device,
	kun_core ktkIRenderSwapchain* p_raw_swapchain
)
{
	KOTEK_ASSERT(
		p_raw_device, "you can't pass an invalid interface"
	);
	KOTEK_ASSERT(
		p_raw_swapchain, "you can't pass an invalid interface"
	);
}

bool ktkRenderResourceManager::Load_Geometry(
	const ktk_filesystem_path& path_to_file,
	float* p_vertecies,
	kun_ktk size_t vertecies_count,
	float* p_uv,
	kun_ktk size_t uv_count
)
{
	KOTEK_ASSERT(false, "todo: re-write");

	bool result = true;

	/* todo: re-write
	    kun_core eResourceLoadingType type =
	        static_cast<kun_core eResourceLoadingType>(
	            resource_loading_type
	        );

	    switch (type)
	    {
	    case kun_core
	eResourceLoadingType::kModelStatic_Triangle:
	    {
	        if (this->m_p_render_manager_geometry)
	        {
	            ktkGeometry* p_geometry = new ktkGeometry(
	                id,
	                {{0.5f, 0.5f, 0.0f},
	                 {0.5f, -0.5f, 0.0f},
	                 {-0.5f, -0.5f, 0.0f},
	                 {-0.5f, 0.5f, 0.0f}},
	                {0, 1, 3, 1, 2, 3}
	            );

	            this->m_p_render_manager_geometry->AddForUpload(
	                p_geometry->Get_VertexData(),
	                p_geometry->Get_IndexData(),
	                id
	            );

	            p_result =
	                std::make_shared<kun_core
	ktkResourceHandle>( p_geometry #ifdef KOTEK_DEBUG
	                    ,
	                    false,
	                    typeid(p_geometry).name(),
	                    __FILE__,
	                    __FUNCTION__
	#endif
	                );
	        }

	        break;
	    }
	    case KUN_KOTEK kun_core
	eResourceLoadingType::kModelStatic_Box:
	    {
	        if (this->m_p_render_manager_geometry)
	        {
	        }

	        break;
	    }
	    default:
	    {
	        KOTEK_ASSERT(false, "not implemented");
	    }
	    }*/

	return result;
}

bool ktkRenderResourceManager::Load_Geometry(
	const ktk_filesystem_path& path_to_file,
	unsigned char* p_vertecies,
	kun_ktk size_t vertecies_raw_size,
	unsigned char* p_uv,
	kun_ktk size_t uv_raw_size
)
{
	KOTEK_ASSERT(false, "todo: implement please");
	return false;
}

void ktkRenderResourceManager::Update(void) noexcept
{
	if (this->m_p_render_manager_geometry)
	{
		this->m_p_render_manager_geometry->Update();
	}
}

ktkRenderTextureManager*
ktkRenderResourceManager::Get_ManagerTexture(void
) const noexcept
{
	return this->m_p_render_manager_texture;
}

ktkRenderShaderManager*
ktkRenderResourceManager::Get_ManagerShader(void) const noexcept
{
	return this->m_p_render_manager_shader;
}
ktkRenderGeometryManager*
ktkRenderResourceManager::Get_ManagerGeometry(void
) const noexcept
{
	return this->m_p_render_manager_geometry;
}

ktkRenderStats* ktkRenderResourceManager::Get_Statistic(
	kun_core eRenderStatistics type
) noexcept
{
	ktkRenderStats* p_result{};

	switch (type)
	{
	case kun_core eRenderStatistics::kStat_Buffer_Index:
	{
		if (this->m_p_render_manager_geometry)
		{
			//		p_result =
			// this->m_p_render_manager_geometry->Get_StatIndexBuffer();
			KOTEK_ASSERT(false, "todo: implement");
		}

		break;
	}
	case kun_core eRenderStatistics::kStat_Buffer_SSBO_Matrix:
	{
		if (this->m_p_render_manager_geometry)
		{
			//			p_result =
			//		this->m_p_render_manager_geometry->Get_StatSSBOBufferMatrix();
			KOTEK_ASSERT(false, "todo: implement");
		}

		break;
	}
	case kun_core eRenderStatistics::kStat_Buffer_Vertex:
	{
		if (this->m_p_render_manager_geometry)
		{
			//		p_result =
			//			this->m_p_render_manager_geometry->Get_StatVertexBuffer();
			KOTEK_ASSERT(false, "todo: implement");
		}

		break;
	}
	default:
	{
		KOTEK_ASSERT(false, "can't obtain render stat");
		break;
	}
	}

	return p_result;
}

bool ktkRenderResourceManager::Get_GpuStats(
	kun_core ktkRenderGpuStats& out_stats) noexcept
{
	const ::bgfx::Stats* p_stats = ::bgfx::getStats();
	if (p_stats == nullptr)
	{
		out_stats = {};
		return false;
	}

	out_stats.m_texture_memory_used = p_stats->textureMemoryUsed;
	out_stats.m_render_target_memory_used = p_stats->rtMemoryUsed;
	out_stats.m_transient_vertex_memory_used = p_stats->transientVbUsed;
	out_stats.m_transient_index_memory_used = p_stats->transientIbUsed;
	out_stats.m_dynamic_vertex_buffer_count = p_stats->numDynamicVertexBuffers;
	out_stats.m_dynamic_index_buffer_count = p_stats->numDynamicIndexBuffers;
	out_stats.m_vertex_buffer_count = p_stats->numVertexBuffers;
	out_stats.m_index_buffer_count = p_stats->numIndexBuffers;
	out_stats.m_texture_count = p_stats->numTextures;
	out_stats.m_frame_buffer_count = p_stats->numFrameBuffers;
	out_stats.m_program_count = p_stats->numPrograms;
	out_stats.m_shader_count = p_stats->numShaders;
	out_stats.m_uniform_count = p_stats->numUniforms;
	return true;
}
KOTEK_END_NAMESPACE_RENDER_BGFX
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK