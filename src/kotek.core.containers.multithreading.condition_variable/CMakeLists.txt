cmake_minimum_required(VERSION 3.21)

project(kotek.core.containers.multithreading.condition_variable VERSION 1 LANGUAGES CXX)




kotek_add_library(${PROJECT_NAME} INIT InitializeModule_Core_Containers_MultiThreading_Condition_Variable SHUTDOWN ShutdownModule_Core_Containers_MultiThreading_Condition_Variable
	"include/kotek_std_alias_condition_variable.h"
	"include/kotek_core_containers_multithreading_condition_variable.h"
	"src/main_core_containers_multithreading_condition_variable_dll.cpp")
	
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/core/containers/multithreading")
# The target name is long enough to make MSVC's default .lastbuildstate path
# exceed MAX_PATH when the build directory also has a descriptive name. A final
# Directory.Build.targets import overrides CMake's per-configuration IntDir;
# VS_GLOBAL_IntDir alone is emitted too early and does not override it.
if (MSVC AND NOT KOTEK_WINDOWS_XP AND
	(NOT DEFINED ZIRCON_OUTPUT_PRESETS_ENABLE OR NOT ZIRCON_OUTPUT_PRESETS_ENABLE))
	file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/Directory.Build.targets" CONTENT [=[
<Project xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <PropertyGroup Condition="'$(MSBuildProjectName)' == 'kotek.core.containers.multithreading.condition_variable'">
    <IntDir>obj\$(Configuration)\</IntDir>
  </PropertyGroup>
</Project>
]=])
endif()
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.defines.static.cpp)