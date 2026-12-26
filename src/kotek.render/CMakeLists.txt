cmake_minimum_required(VERSION 3.21)

project(kotek.render VERSION 1 LANGUAGES CXX)




add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/MP>)

kotek_add_library(${PROJECT_NAME} INIT InitializeModule_Render SHUTDOWN ShutdownModule_Render
	"include/kotek_render.h"
	"src/main_render_dll.cpp"
)

if (UNIX)
    set_property(TARGET ${PROJECT_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)
endif()

kotek_target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<kotek.pch/pch.h>>")

kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.render.shared)

if (WIN32)
	# DEPRECATED: until you write the whole vulkan renderer
#kotek_target_link_libraries(${PROJECT_NAME} kotek.render.dx12)
endif()



# TODO: Vulkan you implement in the last stage of development. First gl and gl without shaderc!

if ("${KOTEK_RENDER_BACKEND}" STREQUAL "SOKOL")
	kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.render.sokol)
else()
	kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.render.bgfx)
endif()

# NRI backend (task K11): the module exists when KOTEK_NRI=ON (cloned into
# kotek/external/nri by cmake/windows/nri.cmake)
if ("${KOTEK_NRI}" STREQUAL "ON")
	kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.render.nri)
endif()


# angle modules are only added when KOTEK_CONFIGURATION_TYPE is
# not "minimal" (see kotek/CMakeLists.txt)

set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/render")