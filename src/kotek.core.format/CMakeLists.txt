cmake_minimum_required(VERSION 3.21)

project(kotek.core.format VERSION 1 LANGUAGES CXX)




if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "ON")
	if ("${KOTEK_CPP_STANDARD}" GREATER_EQUAL 20)
		if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
			find_package(fmt CONFIG REQUIRED)
		elseif ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
			message(FATAL_ERROR "provide fmt package in kotek-nuget because we didn't upload it")
		else()
			kotek_find_package(fmt REQUIRED)
		endif()
	endif()

	if ("${KOTEK_STD_LIBRARY_STATIC_CONTAINERS}" STREQUAL "ON")
		if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
			find_package(etl CONFIG REQUIRED)
		elseif ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
			file(GLOB nuget_etl_folder RELATIVE ${PROJECT_SOURCE_DIR}/../../nuget/packages ${PROJECT_SOURCE_DIR}/../../nuget/packages/Kotek.Packages.Etl.Vcpkg.Runtimes.${KOTEK_NUGET_PLATFORM_NAME}.${KOTEK_NUGET_COMPILER_NAME}.${KOTEK_NUGET_ARCH_BIT_NUMBER}*)
			if ("${nuget_etl_folder}" MATCHES "Kotek.Packages.Etl.Vcpkg.Runtimes.${KOTEK_NUGET_PLATFORM_NAME}.${KOTEK_NUGET_COMPILER_NAME}.${KOTEK_NUGET_ARCH_BIT_NUMBER}")
				message("[${PROJECT_NAME}][nuget]: package etl exists!")
			else()
				message(FATAL_ERROR "failed to find etl package! (${KOTEK_NUGET_PLATFORM_NAME}.${KOTEK_NUGET_COMPILER_NAME}.${KOTEK_NUGET_ARCH_BIT_NUMBER})")
			endif()
		else()
			kotek_find_package(etl REQUIRED)
		endif()
	endif()
endif()

kotek_add_library(${PROJECT_NAME} INIT InitializeModule_Core_Format SHUTDOWN ShutdownModule_Core_Format
	"include/kotek_std_alias_format.h"
	"include/kotek_std_alias_format_legacy.h"
	"include/kotek_core_format.h"
	"src/main_core_format_dll.cpp")
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/core")
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.containers.string)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.containers.filesystem.path)
kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.core.defines_dependent.text)

if ("${KOTEK_CPP_STANDARD}" GREATER_EQUAL 20)
	if ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
		message(FATAL_ERROR "provide implementation for nuget and fmt package")
	else()
		kotek_target_link_libraries(${PROJECT_NAME} PUBLIC fmt::fmt-header-only)
	endif()
endif()

if ("${KOTEK_STD_LIBRARY_STATIC_CONTAINERS}" STREQUAL "ON")
	if ("${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
		if (EXISTS "${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_etl_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/include")
			message("[${PROJECT_NAME}]: etl package included directory")
			target_include_directories(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR}/../../nuget/packages/${nuget_etl_folder}/runtimes/${KOTEK_NUGET_PLATFORM_NAME}/${KOTEK_NUGET_COMPILER_NAME}/${KOTEK_NUGET_ARCH_BIT_NUMBER}/include)
		endif()	
	else()
		kotek_target_link_libraries(${PROJECT_NAME} PUBLIC etl::etl)
	endif()
endif()