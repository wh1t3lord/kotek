cmake_minimum_required(VERSION 3.21)
project(kotek.tools.solution_generator LANGUAGES CXX)

# Host tool: bounded ETL storage, C++20 jthread writer tasks on modern MSVC,
# sequential C++17 fallback. Also buildable directly by build.bat without
# CMake, Python, or another runtime; VS2013 stays STL-free via build.bat.
set(CMAKE_CXX_STANDARD 17)
if (MSVC AND MSVC_VERSION GREATER_EQUAL 1920)
	set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

find_package(etl CONFIG REQUIRED)

add_executable(${PROJECT_NAME}
	"main.cpp"
	"solution_generator.cpp"
	"solution_generator.h"
)

target_link_libraries(${PROJECT_NAME} PRIVATE etl::etl)
target_compile_definitions(${PROJECT_NAME} PRIVATE ETL_NO_PROFILE_HEADER _CRT_SECURE_NO_WARNINGS)

if (MSVC)
	if (MSVC_VERSION GREATER_EQUAL 1920)
		target_compile_definitions(${PROJECT_NAME} PRIVATE K2_USE_CPP20_TASKS)
	endif()
	target_compile_options(${PROJECT_NAME} PRIVATE /W3 /EHs-c- /GR- /utf-8)
else()
	target_compile_options(${PROJECT_NAME} PRIVATE -fno-exceptions -fno-rtti)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
	FOLDER "framework/tools"
	OUTPUT_NAME "vs2013_solution_generator"
)
