cmake_minimum_required(VERSION 3.21)

project(kotek.core.memory.cpu VERSION 1 LANGUAGES CXX)

add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/MP>)

if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "ON")
	if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
		if ("${KOTEK_TESTS}" STREQUAL "ON")
			# K26: kotek.core.testing replaces the external package
		endif()
	elseif ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
		if ("${KOTEK_TESTS}" STREQUAL "ON")
			# K26: kotek.core.testing replaces the external package
		endif()
	else()
		if ("${KOTEK_TESTS}" STREQUAL "ON")
			# K26: kotek.core.testing replaces the external package
		endif()
	endif()
endif()

if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "ON")
	if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
		if ("${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
			find_package(mimalloc REQUIRED)
		endif()
	elseif ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
		if ("${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
			file(GLOB nuget_mimalloc_folder RELATIVE ${PROJECT_SOURCE_DIR}/../../nuget/packages ${PROJECT_SOURCE_DIR}/../../nuget/packages/Kotek.Packages.Mimalloc.Vcpkg.Runtimes.${KOTEK_NUGET_PLATFORM_NAME}.${KOTEK_NUGET_COMPILER_NAME}.${KOTEK_NUGET_ARCH_BIT_NUMBER}*)
			if ("${nuget_mimalloc_folder}" MATCHES "Kotek.Packages.Mimalloc.Vcpkg.Runtimes.${KOTEK_NUGET_PLATFORM_NAME}.${KOTEK_NUGET_COMPILER_NAME}.${KOTEK_NUGET_ARCH_BIT_NUMBER}")
				message("[${PROJECT_NAME}][nuget]: package mimalloc exists!")
			else()
				message(FATAL_ERROR "failed to find mimalloc package! (${KOTEK_NUGET_PLATFORM_NAME}.${KOTEK_NUGET_COMPILER_NAME}.${KOTEK_NUGET_ARCH_BIT_NUMBER})")
			endif()
		endif()
	else()
		if ("${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
			kotek_find_package(mimalloc REQUIRED)
		endif()
	endif()
endif()

message("[${PROJECT_NAME}]: memory allocator for CPU = ${KOTEK_MEMORY_ALLOCATOR_CPU}")
if ("${KOTEK_USE_MEMORY_TRACKER}" STREQUAL "ON" AND
	"${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
	message(FATAL_ERROR
		"KOTEK_USE_MEMORY_TRACKER requires the ordinary CRT allocator; "
		"disable KOTEK_MEMORY_ALLOCATOR_CPU=MIMALLOC for this validation tree")
endif()

kotek_add_library(${PROJECT_NAME} INIT InitializeModule_Core_Memory_CPU SHUTDOWN ShutdownModule_Core_Memory_CPU
	"include/kotek_std_memory.h"
	"include/kotek_memory_crt.h"
	"include/kotek_memory_tracker.h"
	"include/kotek_core_memory_cpu.h" 
	"include/offsetAllocator.hpp"
	"src/main_core_memory_cpu_dll.cpp"
	"src/kotek_std_memory.cpp"
	"src/kotek_memory_tracker.cpp"
	"src/offsetAllocator.cpp"
	"tests/kotek_core_test_memory_cpu.cpp"
)
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/core/memory")
if ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
	if ("${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
		if (EXISTS "${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/include")
			message("[${PROJECT_NAME}]: mimalloc package included directory")
			target_include_directories(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/include)
		endif()

		if (EXISTS "${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/lib/Debug/mimalloc-debug.lib")
			message("[${PROJECT_NAME}][Debug]: adding mimalloc-debug.lib to Debug configuration")
			kotek_target_link_libraries(${PROJECT_NAME} PUBLIC debug ${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/lib/Debug/mimalloc-debug.lib)
		endif()

		if (EXISTS "${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/lib/Release/mimalloc.lib")
			message("[${PROJECT_NAME}][None-Debug]: adding mimalloc.lib to not Debug configurations")
			kotek_target_link_libraries(${PROJECT_NAME} PUBLIC optimized ${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/lib/Release/mimalloc.lib)
		endif()

		set(path_to_bins "${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_mimalloc_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}")

		set(copy_local_command_debug_1 ${CMAKE_COMMAND} -E copy_if_different "${path_to_bins}/bin/Debug/mimalloc-debug.dll" ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Debug/)
		set(copy_local_command_debug_2 ${CMAKE_COMMAND} -E copy_if_different "${path_to_bins}/bin/Debug/mimalloc-redirect.dll" ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Debug/)
		set(copy_local_command_debug_3 ${CMAKE_COMMAND} -E copy_if_different "${path_to_bins}/bin/Debug/mimalloc-debug.pdb" ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Debug/)

		set(copy_local_command_release_1 ${CMAKE_COMMAND} -E copy_if_different "${path_to_bins}/bin/Release/mimalloc.dll" ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Release/)
		set(copy_local_command_release_2 ${CMAKE_COMMAND} -E copy_if_different "${path_to_bins}/bin/Release/mimalloc-redirect.dll" ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Release/)
		set(copy_local_command_release_3 ${CMAKE_COMMAND} -E copy_if_different "${path_to_bins}/bin/Release/mimalloc.pdb" ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Release/)

		add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
			COMMAND "$<$<CONFIG:Debug>:${copy_local_command_debug_1}>"
			COMMAND "$<$<CONFIG:Debug>:${copy_local_command_debug_2}>"
			COMMAND "$<$<CONFIG:Debug>:${copy_local_command_debug_3}>"

			COMMAND "$<$<CONFIG:Release>:${copy_local_command_release_1}>"
			COMMAND "$<$<CONFIG:Release>:${copy_local_command_release_2}>"
			COMMAND "$<$<CONFIG:Release>:${copy_local_command_release_3}>"

			COMMAND_EXPAND_LISTS

			COMMENT "copying dlls after compilation of ${PROJECT_NAME}"
		)
	endif()
else()
	if ("${KOTEK_DEVELOPMENT_TYPE_PACKAGES}" STREQUAL "STATIC")
		if ("${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
			kotek_target_link_libraries(${PROJECT_NAME} PUBLIC mimalloc-static)
		endif()
	else()
		if ("${KOTEK_MEMORY_ALLOCATOR_CPU}" STREQUAL "MIMALLOC")
			kotek_target_link_libraries(${PROJECT_NAME} PUBLIC mimalloc)
		endif()
	endif()
endif()

if ("${KOTEK_TESTS}" STREQUAL "ON")
	target_compile_definitions(${PROJECT_NAME} PRIVATE KOTEK_TESTS)
	kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.testing )
endif()

kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.defines.static.cpp)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.defines.static.os)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.main_manager)
if ("${KOTEK_USE_MEMORY_TRACKER}" STREQUAL "ON" AND WIN32)
	kotek_target_link_libraries(${PROJECT_NAME} PUBLIC dbghelp)
endif()


# K27 self-test: a clean process must exit 0; each deliberate leak must be
# reported with its allocation stack and terminate with the documented code 70.
if ("${KOTEK_TESTS}" STREQUAL "ON" AND
	"${KOTEK_USE_MEMORY_TRACKER}" STREQUAL "ON" AND WIN32)
	add_executable(kotek.core.memory.cpu.leak_probe
		"tests/kotek_memory_leak_probe.cpp"
		"src/kotek_memory_tracker.cpp")
	target_compile_definitions(kotek.core.memory.cpu.leak_probe
		PRIVATE KOTEK_MEMORY_TRACKER_PROCESS_OWNER
		$<TARGET_PROPERTY:kotek.core.defines.static.cpp,INTERFACE_COMPILE_DEFINITIONS>
		$<TARGET_PROPERTY:kotek.core.defines.static.os,INTERFACE_COMPILE_DEFINITIONS>)
	target_include_directories(kotek.core.memory.cpu.leak_probe PRIVATE
		$<TARGET_PROPERTY:kotek.core.defines.static.cpp,INTERFACE_INCLUDE_DIRECTORIES>)
	target_link_libraries(kotek.core.memory.cpu.leak_probe PRIVATE dbghelp)
	set_target_properties(kotek.core.memory.cpu.leak_probe
		PROPERTIES FOLDER "framework/core/memory/tests")
endif()
