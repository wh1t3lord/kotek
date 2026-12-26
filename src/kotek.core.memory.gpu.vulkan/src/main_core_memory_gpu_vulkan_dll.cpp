#include <stdio.h>

// NRI owns the allocator implementation whenever its Vulkan backend is built.
// Keep a standalone implementation only for configurations without NRI.
#if !defined(KOTEK_RENDER_NRI) && defined(KOTEK_USE_VULKAN)
	#define VMA_IMPLEMENTATION
#endif
#include "../include/kotek_core_memory_gpu_vulkan.h"
#include <kotek.core.main_manager/include/kotek_core_main_manager.h>
#include <kotek.core.api/include/kotek_api_no_std.h>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

bool InitializeModule_Core_Memory_GPU_Vulkan(ktkMainManager* p_manager)
{
	if (p_manager)
	{
		if (p_manager->Get_Splash())
		{
			p_manager->Get_Splash()->Set_Text(
				"[core]: init [memory][gpu][vulkan]");
			p_manager->Get_Splash()->Set_Progress();
		}
	}

	return true;
}

bool ShutdownModule_Core_Memory_GPU_Vulkan(ktkMainManager* p_manager)
{
	return true;
}

bool SerializeModule_Core_Memory_GPU_Vulkan(ktkMainManager* p_manager)
{
	return true;
}

bool DeserializeModule_Core_Memory_GPU_Vulkan(ktkMainManager* p_manager)
{
	return true;
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK