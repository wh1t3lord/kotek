#pragma once

#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>
#include <kotek.core.defines.static.render/include/kotek_core_defines_render.h>

#ifdef KOTEK_PLATFORM_LINUX
	#include <cerrno>

inline int GetLastError(void) noexcept
{
	return errno;
}

	#define VK_USE_PLATFORM_XLIB_KHR
	#define VK_USE_PLATFORM_XCB_KHR
	#include <vulkan/vulkan.h>

	#ifdef KOTEK_USE_BGFX
		#include <bx/bx.h>
		#include <bx/thread.h>
		#include <bx/math.h>
		#include <bgfx/bgfx.h>
		#include <bgfx/platform.h>
		#include <bgfx/embedded_shader.h>
	#endif

	#ifdef KOTEK_USE_WINDOW_LIBRARY_GLFW
		#include <GLFW/glfw3.h>

		#define GLFW_EXPOSE_NATIVE_X11
		#include <GLFW/glfw3native.h>
	#endif

struct ktkLinuxOSData
{
	Display* p_display = nullptr;
	Window window = 0;
};

	#undef None
	#undef Always
	#undef Bool
#endif
