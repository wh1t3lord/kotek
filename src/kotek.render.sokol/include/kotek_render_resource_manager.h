#pragma once

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_RENDER
namespace sokol
{
	class ktkRenderResourceManager : public KUN_CORE ktkIRenderResourceManager
	{
	public:
		ktkRenderResourceManager(void);
		~ktkRenderResourceManager(void);

		void Initialize(KUN_CORE ktkIRenderDevice* p_raw_device,
			KUN_CORE ktkIRenderSwapchain* p_raw_swapchain,
			KUN_KOTEK KUN_KTK size_t memory_size = 1024 * 1024 * 32) override;
		void Shutdown(KUN_CORE ktkIRenderDevice* p_raw_device) override;
		bool Load_Geometry(const ktk_filesystem_path& path_to_file,
			float* p_vertecies, KUN_KOTEK KUN_KTK size_t vertecies_count,
			float* p_uv, KUN_KOTEK KUN_KTK size_t uv_count) override;
		bool Load_Geometry(const ktk_filesystem_path& path_to_file,
			unsigned char* p_vertecies,
			KUN_KOTEK KUN_KTK size_t vertecies_raw_size,
			unsigned char* p_uv, KUN_KOTEK KUN_KTK size_t uv_raw_size) override;
		void Resize(KUN_CORE ktkIRenderDevice* p_raw_device,
			KUN_CORE ktkIRenderSwapchain* p_raw_swapchain) override;
		void Update(void) noexcept override;
		KUN_RENDER ktkRenderStats* Get_Statistic(
			KUN_CORE eRenderStatistics type) noexcept override;
		bool Get_GpuStats(KUN_CORE ktkRenderGpuStats& out_stats) noexcept override;

	private:
		KUN_CORE ktkIRenderDevice* m_p_device;
	};
} // namespace sokol
KOTEK_END_NAMESPACE_RENDER
KOTEK_END_NAMESPACE_KOTEK
