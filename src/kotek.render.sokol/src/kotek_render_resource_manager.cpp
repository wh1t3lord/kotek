#include "../include/kotek_render_resource_manager.h"
#include "../include/kotek_render_device.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	ktkRenderResourceManager::ktkRenderResourceManager(void) : m_p_device{} {}
	ktkRenderResourceManager::~ktkRenderResourceManager(void) {}

	void ktkRenderResourceManager::Initialize(KUN_CORE ktkIRenderDevice* p_device,
		KUN_CORE ktkIRenderSwapchain*, KUN_KOTEK KUN_KTK size_t)
	{
		this->m_p_device = p_device;
	}

	void ktkRenderResourceManager::Shutdown(KUN_CORE ktkIRenderDevice*)
	{
		this->m_p_device = nullptr;
	}

	bool ktkRenderResourceManager::Load_Geometry(const ktk_filesystem_path&,
		float*, KUN_KOTEK KUN_KTK size_t, float*, KUN_KOTEK KUN_KTK size_t)
	{
		return false;
	}

	bool ktkRenderResourceManager::Load_Geometry(const ktk_filesystem_path&,
		unsigned char*, KUN_KOTEK KUN_KTK size_t, unsigned char*,
		KUN_KOTEK KUN_KTK size_t)
	{
		return false;
	}

	void ktkRenderResourceManager::Resize(KUN_CORE ktkIRenderDevice*,
		KUN_CORE ktkIRenderSwapchain*) {}
	void ktkRenderResourceManager::Update(void) noexcept {}

	KUN_RENDER ktkRenderStats* ktkRenderResourceManager::Get_Statistic(
		KUN_CORE eRenderStatistics) noexcept
	{
		return nullptr;
	}

	bool ktkRenderResourceManager::Get_GpuStats(
		KUN_CORE ktkRenderGpuStats& out_stats) noexcept
	{
		if (this->m_p_device == nullptr)
		{
			out_stats = KUN_CORE ktkRenderGpuStats{};
			return false;
		}
		return static_cast<ktkRenderDevice*>(this->m_p_device)->Get_GpuStats(out_stats);
	}
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
