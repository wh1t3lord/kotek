cmake_minimum_required(VERSION 3.21)

project(kotek.render.sokol VERSION 1 LANGUAGES CXX)

# The vcpkg sokol port installs headers without a sokolConfig.cmake.
find_path(SOKOL_INCLUDE_DIR NAMES sokol_gfx.h REQUIRED)

kotek_add_library(${PROJECT_NAME}
	INIT InitializeModule_Render_SOKOL
	SHUTDOWN ShutdownModule_Render_SOKOL
	"include/kotek_render_sokol.h"
	"include/kotek_render_device.h"
	"include/kotek_render_resource_manager.h"
	"include/kotek_render_swapchain.h"
	"src/kotek_sokol_impl.cpp"
	"src/kotek_render_device.cpp"
	"src/kotek_render_device_csg.cpp"
	"src/kotek_render_device_gizmo.cpp"
	"src/kotek_render_sokol_shader_utils.h"
	"src/kotek_sokol_gl_backend.h"
	"src/kotek_render_resource_manager.cpp"
	"src/kotek_render_swapchain.cpp"
	"src/main_render_sokol_dll.cpp")

set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/render/sokol")
if (UNIX)
	set_property(TARGET ${PROJECT_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)
endif()

kotek_target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<kotek.pch/pch.h>>")
target_include_directories(${PROJECT_NAME} PUBLIC "${SOKOL_INCLUDE_DIR}")
# This sokol_imgui revision exposes void* texture handles. Define the matching
# ImGui type at target level so it is active before the forced kotek PCH.
target_compile_definitions(${PROJECT_NAME} PRIVATE ImTextureID=void*)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core)
if (WIN32)
	if ("${KOTEK_SOKOL_BACKEND_ACTIVE}" STREQUAL "GLCORE33")
		target_link_libraries(${PROJECT_NAME} PUBLIC opengl32)
	else()
		target_link_libraries(${PROJECT_NAME} PUBLIC d3d11 dxgi)
	endif()
endif()
