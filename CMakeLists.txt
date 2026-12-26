cmake_minimum_required(VERSION 3.21)

project(kotek.engine)

# compiler globals (CRT, C++ standard, /FS) MUST be included AFTER project():
# the MSVC check inside compiler_globals.cmake is false before any project()
# exists, so included early it silently skipped the /MT CRT setting AND
# poisoned the apply-once guard — kotek standalone then compiled with the
# MSVC default /MD and mismatched the MT-built vcpkg deps (LNK2038 on CI,
# where kotek is the root project; the zircon superproject was unaffected
# because it calls project() before including)
include("cmake/windows/compiler_globals.cmake")

# K6: `cmake -DKOTEK_HELP=ON` prints every kotek option with its meaning and
# stops before dependencies/modules are processed (fast, no vcpkg fetch)
include("cmake/options_help.cmake")
if ("${KOTEK_HELP}" STREQUAL "ON")
	kotek_print_options_help()
	return()
endif()

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
message("[${PROJECT_NAME}]: CMAKE_SOURCE_DIR=${CMAKE_SOURCE_DIR}")
message("[${PROJECT_NAME}]: CMAKE_CURRENT_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}")

#### DEPENDENCY TRIPLET / CRT CONSISTENCY ####
# The vcpkg triplet must match the CRT from cmake/windows/compiler_globals.cmake:
# static CRT (/MT, the default) -> x64-windows-static, dynamic CRT (/MD) -> x64-windows.
if ("${KOTEK_VCPKG_TRIPLET}" STREQUAL "")
	set(KOTEK_VCPKG_TRIPLET "x64-windows-static" CACHE INTERNAL "vcpkg triplet for installing and finding dependencies")
endif()

# consumed by the vcpkg.cmake toolchain include below
set(VCPKG_TARGET_TRIPLET "${KOTEK_VCPKG_TRIPLET}")

message("[${PROJECT_NAME}]: vcpkg triplet is '${KOTEK_VCPKG_TRIPLET}'")

#### LIBRARY LINKAGE MODEL (global + per-module overrides) ####
include("cmake/library.cmake")
include("cmake/kotek_find_package.cmake")
# the generated kotek_entry_config.h / kotek_plugin_manifest.h /
# kotek_plugin_registry.h must be includable from every module
# (KOTEK_INVOKE_MODULE_* macros in PLUGIN mode; the module registry feeds the
# plugin override system in EVERY linkage mode, task K21)
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
include_directories("${CMAKE_BINARY_DIR}/generated")

# it is our requirement for generating the library e.g. don't just write 'cmake ..' - OUTDATED
# By new standard you can pass a empty string, but we need to generate solution for debug build. It is required for including/generating stuff for better debug experience
# Memory leak manager, etc
if ("${CMAKE_BUILD_TYPE}" STREQUAL "")
	#message(FATAL_ERROR "[${PROJECT_NAME}]: you must specify CMAKE_BUILD_TYPE flag with the following types: Debug, Release, MinSizeRel, RelWithDebInfo. It supposed to be like -DCMAKE_BUILD_TYPE=Debug")
	set(CMAKE_BUILD_TYPE Debug)
	message("[${PROJECT_NAME}]: Setting build type to: ${CMAKE_BUILD_TYPE}")
endif()

#### OVERRIDING PROJECT NAMES ####

if ("${KOTEK_PROJECT_NAME_OVERRIDE_KOTEK}" STREQUAL "")
	set(KOTEK_PROJECT_NAME_OVERRIDE_KOTEK "kotek" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: Setting default name for kotek.exe folder: ${KOTEK_PROJECT_NAME_OVERRIDE_KOTEK}")
else()
	message("[${PROJECT_NAME}]: Your overriden kotek.exe [${KOTEK_PROJECT_NAME_OVERRIDE_KOTEK}]")
endif()

#### OVERRIDING PROJECT NAMES ####

if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "")
	set(KOTEK_DEPS_FOLDER_ENABLE "ON" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: KOTEK_DEPS_FOLDER is enabled! Now you should specified your dependency folder name (but not its path)")
endif()

message("[${PROJECT_NAME}]: build type is '${CMAKE_BUILD_TYPE}'")

if ("${KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS}" STREQUAL "")
	# per-build-tree, NOT the source include dir: the generated content is
	# configuration-specific (dev type, library type, capacities), so two
	# build dirs with different configs must never clobber each other
	set(KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS ${CMAKE_BINARY_DIR}/generated/kotek_std_preprocessors.h)
endif()

if ("${KOTEK_LIBRARY_TYPE}" STREQUAL "")
	set(KOTEK_LIBRARY_TYPE "EMB" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: library development - ${KOTEK_LIBRARY_TYPE} (EMB is embedded and DYN is dynamic and HYB is hybrid, check documentation about these definitions)")
endif()

# Assert presentation: by DEFAULT a failed CRT assert opens the stock modal
# dialog (Abort/Retry/Ignore) — that is what end users and manual debugging
# expect. Automation (agents, CI/CD) must not hang on an invisible dialog,
# so they configure -DKOTEK_ASSERT_STDERR_ROUTING=ON which routes CRT
# asserts/errors to stderr and fails fast. This covers CRT-level reports
# (debug_heap, invalid parameter, _CrtDbgReport); KOTEK_ASSERT itself logs
# through the engine logger in every configuration.
if ("${KOTEK_ASSERT_STDERR_ROUTING}" STREQUAL "")
	set(KOTEK_ASSERT_STDERR_ROUTING "OFF" CACHE INTERNAL "route CRT asserts to stderr instead of the modal dialog (use ON for CI/agents)")
endif()

if ("${KOTEK_ASSERT_STDERR_ROUTING}" STREQUAL "ON")
	add_compile_definitions(KOTEK_USE_ASSERT_STDERR_ROUTING)
	message("[${PROJECT_NAME}]: CRT asserts route to stderr (no modal dialog)")
endif()

# K27: bounded native process-wide allocation accounting. Windows uses the
# ordinary CRT base allocators plus an OS-backed shared registry; WSL/Linux
# leak proof comes from ASan/LSan instead of this Windows-specific tracker.
if ("${KOTEK_USE_MEMORY_TRACKER}" STREQUAL "")
	set(KOTEK_USE_MEMORY_TRACKER "OFF" CACHE INTERNAL "enable bounded native Windows process-wide leak accounting")
endif()
if ("${KOTEK_USE_MEMORY_TRACKER}" STREQUAL "ON" AND WIN32)
	add_compile_definitions(KOTEK_USE_MEMORY_TRACKER)
	# Leak attribution and CRT-residual classification require symbols even in
	# optimized configurations. This is diagnostic-only and does not change code.
	add_compile_options(/Zi)
	add_link_options(/DEBUG)
	message("[${PROJECT_NAME}]: native process-wide memory tracker enabled")
endif()

message("[${PROJECT_NAME}]: filename for generating preprocessors: '${KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS}'")

# the configuration type defaults in EVERY mode (was only inside the nuget
# branch): without it, manual deps mode (KOTEK_DEPS_FOLDER=<folder>) fell to
# the BOOST std-library default while the minimal vcpkg set has no
# boost_filesystem — manual configures died on a dep they never asked for
if ("${KOTEK_CONFIGURATION_TYPE}" STREQUAL "")
	set(KOTEK_CONFIGURATION_TYPE "minimal" CACHE INTERNAL "")
endif()

if ("${KOTEK_DEPS_FOLDER}" STREQUAL "")
	message("[${PROJECT_NAME}]: using nuget packages")

	message("KOTEK_CONFIGURATION_TYPE=${KOTEK_CONFIGURATION_TYPE}")

	if (NOT "${KOTEK_CONFIGURATION_TYPE}" STREQUAL "")
		set(KOTEK_VCPKG_FILENAME "vcpkg_nuget_${KOTEK_CONFIGURATION_TYPE}.cmake")
		message("KOTEK_VCPKG_FILENAME=${KOTEK_VCPKG_FILENAME} using this for installing packages from vcpkg")
	endif()

	if (WIN32)
		include("cmake/windows/${KOTEK_VCPKG_FILENAME}")
		include("cmake/windows/nuget.cmake")
	endif()

	if (WIN32)
		include("${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
	endif()
endif()

# the vcpkg toolchain must be active on EVERY configure, not only the first
# one (cached *_DIR vars only cover packages that were already found once;
# any new find_package would fail without the toolchain paths)
if (WIN32 AND "${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg" AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
	include("${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake")
endif()

if ("${KOTEK_CPP_ASAN}" STREQUAL "")
	if ("$<CONFIG:Debug>" STREQUAL "1")
		message("[${PROJECT_NAME}]: enabling address sanitizer (ASAN)")
		set(KOTEK_CPP_ASAN "ON" CACHE INTERNAL "")
	endif()
endif()

if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "ON")
	if ("${KOTEK_DEPS_FOLDER}" STREQUAL "")
		message("Using nuget packages because you didn't provide a folder that has a package manager\n So we don't need to build solution and using precompiled packages")	
		
		if ("${KOTEK_CONFIGURATION_TYPE}" STREQUAL "minimal")
			set(KOTEK_DEPS_FOLDER "vcpkg" CACHE INTERNAL "")
		else()
			set(KOTEK_DEPS_FOLDER "nuget" CACHE INTERNAL "")
		endif()	
	else()
		if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${KOTEK_DEPS_FOLDER}" AND NOT "${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
			message("[${PROJECT_NAME}]: your dependency folder is '${KOTEK_DEPS_FOLDER}'")
			# manual deps mode (K10): the single anchor kotek_find_package
			# resolves against — module CMakeLists run in their own
			# directories, so nothing may recompute this per call site
			get_filename_component(_kotek_deps_folder_abs "${CMAKE_CURRENT_SOURCE_DIR}/${KOTEK_DEPS_FOLDER}" ABSOLUTE)
			set(KOTEK_DEPS_FOLDER_PATH "${_kotek_deps_folder_abs}" CACHE INTERNAL "absolute path of the manual deps folder (K10)")
			# mirror the vcpkg toolchain's behavior: prefer CONFIG packages —
			# a module-mode find (e.g. find_dependency(Freetype) inside
			# RmlUi's config) creates only a subset of the export set and the
			# later CONFIG find then dies on the partial collision
			set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)
		elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${KOTEK_DEPS_FOLDER}" AND "${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
			message("[${PROJECT_NAME}]: you use precompiled packages with nuget")
		else()
			message(FATAL_ERROR "you can't use nuget and ${KOTEK_DEPS_FOLDER} at same time! You need to pass an empty string to KOTEK_DEPS_FOLDER otherwise delete nuget folder and pass a valid folder name to KOTEK_DEPS_FOLDER")
		endif()
	endif()
endif()

if ("${KOTEK_STD_LIBRARY_STATIC_CONTAINERS}" STREQUAL "")
	set(KOTEK_STD_LIBRARY_STATIC_CONTAINERS "ON" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: static containers are enabled by default!")
endif()

if ("${KOTEK_STD_LIBRARY_HYBRID_CONTAINERS}" STREQUAL "")
	set(KOTEK_STD_LIBRARY_HYBRID_CONTAINERS "ON" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: hybrid containers are enabled by default!")
endif()

if ("${KOTEK_STD_LIBRARY_DYNAMIC_CONTAINERS}" STREQUAL "")
	set(KOTEK_STD_LIBRARY_DYNAMIC_CONTAINERS "ON" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: dynamic containers are enabled by default!")
endif()

if ("${KOTEK_STARTUP_RENDERER}" STREQUAL "")
	set(KOTEK_STARTUP_RENDERER "OpenGLES_SpecifiedByUser" CACHE INTERNAL "")
	set(KOTEK_STARTUP_RENDERER_VERSION "OpenGLES_3_1" CACHE INTERNAL "")
	set(KOTEK_STARTUP_RENDERER_VENDOR "BGFX" CACHE INTERNAL "")
	message("[${PROJECT_NAME}]: using OpenGL ES ver 3.1 as default renderer (${KOTEK_STARTUP_RENDERER_VENDOR})")
endif()

# NRI backend switch (task K11): the default must exist BEFORE any module
# reads it (defines.static.cpp generates KOTEK_USE_RENDER_NRI from
# KOTEK_RENDER_NRI at its own add_subdirectory, kotek.core's tests link the
# NRI target); the clone + NRI targets themselves are created later by
# cmake/windows/nri.cmake in the render backends section below
if ("${KOTEK_NRI}" STREQUAL "")
	set(KOTEK_NRI "ON" CACHE INTERNAL "clone & build NVIDIA NRI for the kotek.render.nri backend")
endif()

if (NOT "${KOTEK_NRI}" STREQUAL "ON")
	# -DKOTEK_NRI=OFF: suppress the generated KOTEK_USE_RENDER_NRI as well,
	# otherwise the dispatch compiles while the module is not built
	set(KOTEK_RENDER_NRI "OFF")
endif()

# JSON key minimization (owner directive): AUTO keeps full keys in Debug and
# emits base32 short keys in every other configuration; ON/OFF force the mode.
set(KOTEK_JSON_SHORT_KEYS "AUTO" CACHE STRING
	"JSON key minimization: AUTO (short outside Debug), ON, or OFF")
set_property(CACHE KOTEK_JSON_SHORT_KEYS PROPERTY STRINGS AUTO ON OFF)
set(KOTEK_JSON_KEY_SHORT_LENGTH 4 CACHE STRING
	"encoded JSON key length in characters (3 or 4)")
set_property(CACHE KOTEK_JSON_KEY_SHORT_LENGTH PROPERTY STRINGS 3 4)

include_directories("src")

# Imported targets created by find_package are directory-scoped by default,
# which breaks usage propagation across module directories (most visibly in
# KOTEK_LINKAGE=PLUGIN where erased plugin edges are re-applied to consumers
# by kotek_finalize_plugin_links). Re-find the shared packages with GLOBAL
# before any module is processed; the per-module find_package calls then
# no-op on the already-existing targets. Runs for vcpkg AND manual modes
# (K10): vcpkg resolves via its toolchain, manual via CMAKE_PREFIX_PATH and
# the wrapper's deps.json/convention tiers
if (NOT "${KOTEK_DEPS_FOLDER}" STREQUAL "nuget")
	kotek_find_package(zstd CONFIG REQUIRED GLOBAL)
	kotek_find_package(etl CONFIG REQUIRED GLOBAL)
	kotek_find_package(ZLIB REQUIRED GLOBAL)
	kotek_find_package(glfw3 CONFIG REQUIRED GLOBAL)
	if (NOT KOTEK_WINDOWS_XP)
		# The strict legacy configuration uses OWN/Sokol replacements, so no
		# optional Boost/bgfx/spdlog/GLM/Tracy/RmlUi dependency is required.
		# K26: kotek.core.testing replaces the external test package.
		kotek_find_package(Boost COMPONENTS json CONFIG REQUIRED GLOBAL)
		kotek_find_package(Boost COMPONENTS container CONFIG REQUIRED GLOBAL)
		kotek_find_package(Ktx CONFIG REQUIRED GLOBAL)
		kotek_find_package(Vulkan REQUIRED GLOBAL)
		kotek_find_package(bgfx CONFIG REQUIRED GLOBAL)
		kotek_find_package(utf8cpp CONFIG REQUIRED GLOBAL)
		kotek_find_package(spdlog CONFIG REQUIRED GLOBAL)
		kotek_find_package(glm CONFIG REQUIRED GLOBAL)
		kotek_find_package(fmt CONFIG REQUIRED GLOBAL)
		kotek_find_package(Tracy REQUIRED GLOBAL)
		kotek_find_package(TBB REQUIRED GLOBAL)
		kotek_find_package(RmlUi CONFIG REQUIRED GLOBAL)
		# QUIET (2026-08-01, deps-manual CI leg): pkgconf is a TOOL, not a
		# library — manual mode must not make a Windows user install it.
		# vcpkg mode still finds it here via the toolchain; manual mode
		# resolves it from the dependency prefixes inside the avif module.
		kotek_find_package(PkgConfig QUIET GLOBAL)
		kotek_find_package(PNG REQUIRED GLOBAL)
		kotek_find_package(BZip2 REQUIRED GLOBAL)
		kotek_find_package(Freetype CONFIG REQUIRED GLOBAL)
	endif()
endif()

# per-module, per-config build-tree location for the generated preprocessors
# header: the file's content is configuration-specific (dev type, library
# type, capacities) and EVERY defines module generates its own copy, so the
# old shared relative path made (a) parallel build dirs of different configs
# clobber each other and (b) an absolute shared path made modules reset one
# another. Set the var per module right before its add_subdirectory and
# expose the build-tree dir on the module's public include path (the
# umbrella includes the header by quoted name; stale source-tree copies
# must not exist).
function(kotek_add_defines_subdirectory dir)
	set(KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS
		"${CMAKE_CURRENT_BINARY_DIR}/${dir}/include/kotek_std_preprocessors.h")
	# the file is append-only WITHIN one configure, so it must start empty
	# at every configure: stale flags from previous configures otherwise
	# coexist with the new selection and the first #elif branch wins
	# (observed: an old SPDLOG define shadowing CUSTOM after a backend flip)
	file(WRITE "${KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS}" "")
	add_subdirectory("${dir}")

	# legacy codegen in many defines modules appends "#pragma once" once per
	# section instead of writing it once at the top (harmless while each
	# module's file was unused or overwritten per configure; fatal now that
	# the file is always included) — normalize to a single leading pragma
	if (EXISTS "${KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS}")
		file(READ "${KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS}"
			_kotek_gen_content)
		string(REGEX REPLACE "#pragma once" "" _kotek_gen_body
			"${_kotek_gen_content}")
		file(WRITE "${KOTEK_FILENAME_FOR_GENERATING_PREPROCESSORS}"
			"#pragma once\n${_kotek_gen_body}")
	endif()

	get_filename_component(_kotek_mod_name "${dir}" NAME)
	target_include_directories(${_kotek_mod_name} PUBLIC
		"${CMAKE_CURRENT_BINARY_DIR}/src")
endfunction()

kotek_add_defines_subdirectory("src/kotek.core.defines.static.tests")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.cpp")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.git")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.render")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.render.dx")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.render.gl")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.render.vk")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.render.bgfx")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.math")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.os")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.os.win32")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.os.linux")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.profilers")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.sdk")
kotek_add_defines_subdirectory("src/kotek.core.defines.static.string")
kotek_add_defines_subdirectory("src/kotek.core.defines.static")


kotek_add_defines_subdirectory("src/kotek.core.defines_dependent.text")
kotek_add_defines_subdirectory("src/kotek.core.defines_dependent.message")
kotek_add_defines_subdirectory("src/kotek.core.defines_dependent.assert")
kotek_add_defines_subdirectory("src/kotek.core.defines_dependent.ecs")
kotek_add_defines_subdirectory("src/kotek.core.defines_dependent")

kotek_add_defines_subdirectory("src/kotek.core.defines")

# Bounded VS2013-compatible native test framework; precedes every module whose
# tests consume its public testing and mocking headers.
add_subdirectory("src/kotek.core.testing")

add_subdirectory("src/kotek.core")
add_subdirectory("src/kotek.core.api")
add_subdirectory("src/kotek.core.types")
add_subdirectory("src/kotek.core.types.char")
add_subdirectory("src/kotek.core.types.numerics")
add_subdirectory("src/kotek.core.types.string")
add_subdirectory("src/kotek.core.casting")
add_subdirectory("src/kotek.core.casting.lexical")
add_subdirectory("src/kotek.core.casting.string")
add_subdirectory("src/kotek.core.constants")
add_subdirectory("src/kotek.core.constants.math")
add_subdirectory("src/kotek.core.constants.ecs")
add_subdirectory("src/kotek.core.constants.string")
add_subdirectory("src/kotek.core.constants.window")
add_subdirectory("src/kotek.core.constants.render")
add_subdirectory("src/kotek.core.containers")
add_subdirectory("src/kotek.core.containers.any")
add_subdirectory("src/kotek.core.containers.array")
add_subdirectory("src/kotek.core.containers.string")
add_subdirectory("src/kotek.core.containers.hash")
add_subdirectory("src/kotek.core.containers.deque")
add_subdirectory("src/kotek.core.containers.dll")
add_subdirectory("src/kotek.core.containers.filesystem")
add_subdirectory("src/kotek.core.containers.filesystem.path")
add_subdirectory("src/kotek.core.containers.function")
add_subdirectory("src/kotek.core.containers.io")
add_subdirectory("src/kotek.core.containers.json")
add_subdirectory("src/kotek.core.containers.map")
add_subdirectory("src/kotek.core.containers.microsoft")
add_subdirectory("src/kotek.core.containers.microsoft.wrl.comptr")
add_subdirectory("src/kotek.core.containers.multithreading")
if (NOT KOTEK_WINDOWS_XP)
	add_subdirectory("src/kotek.core.containers.multithreading.tbb")
endif()
add_subdirectory("src/kotek.core.containers.multithreading.atomic")
add_subdirectory("src/kotek.core.containers.multithreading.mutex")
add_subdirectory("src/kotek.core.containers.multithreading.shared_mutex")
add_subdirectory("src/kotek.core.containers.multithreading.thread")
add_subdirectory("src/kotek.core.containers.multithreading.semaphore")
add_subdirectory("src/kotek.core.containers.multithreading.queue")
add_subdirectory("src/kotek.core.containers.multithreading.condition_variable")
add_subdirectory("src/kotek.core.containers.pair")
add_subdirectory("src/kotek.core.containers.queue")
add_subdirectory("src/kotek.core.containers.shared_ptr")
add_subdirectory("src/kotek.core.containers.unique_ptr")
add_subdirectory("src/kotek.core.containers.unordered_map")
add_subdirectory("src/kotek.core.containers.unordered_set")
add_subdirectory("src/kotek.core.containers.variant")
add_subdirectory("src/kotek.core.containers.vector")
add_subdirectory("src/kotek.core.containers.list")
# the .kpack reader/writer backend (B2a) — ktkFileSystem embeds it by
# value, so it must precede kotek.core.filesystem
add_subdirectory("src/kotek.core.filesystem.pack")
add_subdirectory("src/kotek.core.filesystem")
add_subdirectory("src/kotek.core.filesystem.file_text")
add_subdirectory("src/kotek.core.format")
add_subdirectory("src/kotek.core.memory")
add_subdirectory("src/kotek.core.memory.cpu")
add_subdirectory("src/kotek.core.memory.gpu")
add_subdirectory("src/kotek.core.memory.gpu.vulkan")

add_subdirectory("src/kotek.core.math")
add_subdirectory("src/kotek.core.profilers")
add_subdirectory("src/kotek.core.profilers.cpu")
add_subdirectory("src/kotek.core.profilers.gpu")
add_subdirectory("src/kotek.core.os")
add_subdirectory("src/kotek.core.os.win32")
add_subdirectory("src/kotek.core.os.linux")
# the window backend is a compile-time switch (task K17): exactly one
# backend module builds per configuration — kotek_os.h gates the glfw
# headers on the active flag, so the inactive backend can not compile
# (and the WIN32 config needs no third-party windowing dependency at all)
if ("${KOTEK_WINDOW_LIBRARY}" STREQUAL "")
	set(KOTEK_WINDOW_LIBRARY "GLFW" CACHE INTERNAL "windowing backend: GLFW (cross-platform default) / WIN32 (kotek's own no-dep backend)")
endif()

add_subdirectory("src/kotek.core.window")
if ("${KOTEK_WINDOW_LIBRARY}" STREQUAL "WIN32")
	add_subdirectory("src/kotek.core.window.win32")
else()
	add_subdirectory("src/kotek.core.window.glfw")
endif()
add_subdirectory("src/kotek.core.window_manager")
add_subdirectory("src/kotek.core.log")
add_subdirectory("src/kotek.core.console")
add_subdirectory("src/kotek.core.engine_config")
add_subdirectory("src/kotek.core.main_manager")
add_subdirectory("src/kotek.core.ecs")
add_subdirectory("src/kotek.core.enum")
add_subdirectory("src/kotek.core.enum.core")
add_subdirectory("src/kotek.core.enum.render")
add_subdirectory("src/kotek.core.enum.render.dx")
add_subdirectory("src/kotek.core.enum.render.gl")
add_subdirectory("src/kotek.core.enum.render.vk")
add_subdirectory("src/kotek.core.enum.render.bgfx")
add_subdirectory("src/kotek.core.input")
add_subdirectory("src/kotek.core.utility")

add_subdirectory("src/kotek.game")

add_subdirectory("src/kotek.ui")
add_subdirectory("src/kotek.ui.imgui")

if ("${KOTEK_UI_GAME_LIBRARY}" STREQUAL "CEF")
	add_subdirectory("src/kotek.ui.cef")
elseif("${KOTEK_UI_GAME_LIBRARY}" STREQUAL "RMLUI")
	add_subdirectory("src/kotek.ui.rmlui")
endif()

add_subdirectory("src/kotek.ui.videoplayer")
if (NOT KOTEK_WINDOWS_XP)
	add_subdirectory("src/kotek.ui.videoplayer.avif")
endif()

if (WIN32)
	# DEPRECATED: undo comments when you finish vulkan renderer!
#add_subdirectory("src/kotek.render.dx12")
endif()

add_subdirectory("src/kotek.render")

# render backends: bgfx (raster, the default) and NRI (dx12 for now, vk +
# ray tracing later — task K11). gl/vk/software/angle/glad and their shared
# modules were removed (2026-07-22, owner decision); the per-backend
# defines/enum config modules stay for enum stability and future NRI reuse.
# NRI is cloned at configure time into external/nri (see
# cmake/windows/nri.cmake — pinned tag, idempotent, offline-safe).
# KOTEK_USE_RENDER_NRI itself is generated by defines.static.cpp from
# KOTEK_RENDER_NRI (see the switch near the top of this file) — no
# add_compile_definitions here, that duplicates the generated macro
if ("${KOTEK_NRI}" STREQUAL "ON")
	include("cmake/windows/nri.cmake")

	add_subdirectory("src/kotek.render.nri")
endif()

add_subdirectory("src/kotek.render.shared")
# The simplified graph/base-pass glue is backend-neutral and is also consumed
# by Sokol. Only the concrete bgfx renderer is conditional.
add_subdirectory("src/kotek.render.shared.bgfx")
if (NOT "${KOTEK_RENDER_BACKEND}" STREQUAL "SOKOL")
	add_subdirectory("src/kotek.render.bgfx")
endif()
add_subdirectory("src/kotek.render.sokol")

# VS2013/2017/2019 offline-solution host tool (ETL-only; also via build.bat).
# Its directory writer uses Win32; non-Windows builds must not inherit windows.h.
if (WIN32)
	add_subdirectory("src/kotek.tools.solution_generator")
	include("cmake/offline_solutions.cmake")
	kotek_refresh_offline_solutions()
endif()

add_subdirectory("src/kotek.exe")

# PLUGIN mode: re-apply erased-edge usage (see library.cmake)
if ("${KOTEK_LINKAGE}" STREQUAL "PLUGIN")
	kotek_finalize_plugin_links()
endif()

# in EVERY linkage mode: emit the explicit-loading manifest (PLUGIN loader),
# the per-entry linkage flags (KOTEK_INVOKE_MODULE_* selection) and the
# module-name<->symbol registry (plugin override system, task K21 — an
# override dll must also work for static/shared builds), then make them
# visible to kotek.core.main_manager (static leaf linked into every plugin
# and into the exe — it implements the ktkPluginInvoke* loader and the
# ktkPluginTryOverride override lookup, see kotek_plugin_invoke.cpp /
# kotek_plugin_override.cpp)
set(KOTEK_PLUGIN_MANIFEST_FILE "${CMAKE_BINARY_DIR}/generated/kotek_plugin_manifest.h")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
kotek_generate_plugin_manifest("${KOTEK_PLUGIN_MANIFEST_FILE}" "${CMAKE_BINARY_DIR}/generated/kotek_entry_config.h" "${CMAKE_BINARY_DIR}/generated/kotek_plugin_registry.h")
target_include_directories(kotek.core.main_manager PUBLIC "${CMAKE_BINARY_DIR}/generated")

# TODO: when CMake will fix that we can restore but for now we can't use this due to breaking USE_FOLDERS feature...
# TODO2: Rename cmake default filter folder CMakePredefinedTargets as just plain 'targets' word
#set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT kotek)