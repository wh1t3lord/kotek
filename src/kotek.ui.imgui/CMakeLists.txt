cmake_minimum_required(VERSION 3.21)

project(kotek.ui.imgui VERSION 1 LANGUAGES CXX)




if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "ON")
	if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
	endif()
endif()

kotek_add_library(${PROJECT_NAME} INIT InitializeModule_UI_IMGUI SHUTDOWN ShutdownModule_UI_IMGUI
	"include/kotek_ui_imgui.h"
	"include/kotek_ui_imgui_wrapper.h"
	"include/imgui_impl_dx9.h"
	"include/imgui_impl_dx10.h"
	"include/imgui_impl_dx11.h"
	"include/imgui_impl_dx12.h"
	"include/imgui_impl_glfw.h"
	"include/imgui_impl_opengl2.h"
	"include/imgui_impl_opengl3.h"
	"include/imgui_impl_opengl3_loader.h"
	"include/imgui_impl_vulkan.h"
	"include/imgui_impl_win32.h"
	"include/imconfig.h"
	"include/imgui.h"
	"include/imgui_internal.h"
	"include/imstb_rectpack.h"
	"include/imstb_textedit.h"
	"include/imstb_truetype.h"
	"include/kotek_ui_imgui_context_manager.h"
	"src/kotek_ui_imgui_context_manager.cpp"
	"src/imgui.cpp"
	"src/imgui_demo.cpp"
	"src/imgui_draw.cpp"
	"src/imgui_tables.cpp"
	"src/imgui_widgets.cpp"
	"src/kotek_ui_imgui_wrapper.cpp"
	"src/main_ui_imgui_dll.cpp")

if (KOTEK_OPENGL)
	target_sources(${PROJECT_NAME} PRIVATE
		"src/imgui_impl_opengl2.cpp" "src/imgui_impl_opengl3.cpp")
endif()
if (KOTEK_VULKAN)
	target_sources(${PROJECT_NAME} PRIVATE "src/imgui_impl_vulkan.cpp")
endif()
	
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/ui/vendor")

# the glfw platform binding only exists in GLFW configurations — with the
# own Win32 window backend (task K17) imgui uses imgui_impl_win32.cpp
# (added for WIN32 below) and GLFW is not required at all
if (NOT "${KOTEK_WINDOW_LIBRARY}" STREQUAL "WIN32")
	target_sources(${PROJECT_NAME} PRIVATE "src/imgui_impl_glfw.cpp")
endif()

if (WIN32)
	target_sources(${PROJECT_NAME} PRIVATE
		"src/imgui_impl_dx9.cpp"
		"src/imgui_impl_dx10.cpp"
		"src/imgui_impl_dx11.cpp"
		"src/imgui_impl_win32.cpp")
	if (NOT KOTEK_WINDOWS_XP)
		target_sources(${PROJECT_NAME} PRIVATE "src/imgui_impl_dx12.cpp")
	endif()
	if (KOTEK_OPENGL)
		# imgui_impl_opengl2/3 backends call OpenGL directly
		kotek_target_link_libraries(${PROJECT_NAME} PUBLIC opengl32)
	endif()
endif()

kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.api)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.main_manager)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.os)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.defines.static.render.gl)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.defines_dependent.assert)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.math)