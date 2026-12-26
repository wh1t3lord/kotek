cmake_minimum_required(VERSION 3.21)

project(${KOTEK_PROJECT_NAME_OVERRIDE_KOTEK} VERSION 1 LANGUAGES CXX)




if (WIN32)
    if ("${KOTEK_DEPS_FOLDER_ENABLE}" STREQUAL "ON")
        if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
            # Spirv-tools
		    #find_package(SPIRV-Tools CONFIG REQUIRED)
		    #find_package(SPIRV-Tools-opt CONFIG REQUIRED)
		    #find_package(SPIRV-Tools-link CONFIG REQUIRED)
		    #find_package(SPIRV-Tools-lint CONFIG REQUIRED)
        else()
        endif()
    endif()
endif()



add_executable(${PROJECT_NAME} 
    "src/entry_point.cpp"
)

if ("${KOTEK_USE_MEMORY_TRACKER}" STREQUAL "ON" AND WIN32)
	target_compile_definitions(${PROJECT_NAME} PRIVATE KOTEK_MEMORY_TRACKER_PROCESS_OWNER)
endif()

add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/MP>)

set_target_properties(${PROJECT_NAME} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

if ("${KOTEK_SDK}" STREQUAL "ON")
    if (WIN32)
    # TODO: you need to remove that thing and use a cmake package for installation those .dlls!

        if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
        else()
            set_target_properties(${PROJECT_NAME} PROPERTIES VS_DEBUGGER_ENVIRONMENT "PATH=%PATH%;$(ProjectDir)../../../${KOTEK_DEPS_FOLDER}/wxWidgets/lib/vc_x64_dll/;${CMAKE_RUNTIME_OUTPUT_DIRECTORY};ANGLE_FEATURE_OVERRIDES_ENABLED=1;")
            
            if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
                file(GLOB WXWIDGETS_DLLS ${PROJECT_SOURCE_DIR}../../../${KOTEK_DEPS_FOLDER}/wxWidgets/lib/vc_x64_dll/*ud*.dll)
                foreach(CurrentHeaderFile IN LISTS WXWIDGETS_DLLS)
                    add_custom_command(
                                TARGET ${PROJECT_NAME} POST_BUILD
                                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CurrentHeaderFile} $<TARGET_FILE_DIR:${PROJECT_NAME}>
                                COMMENT "Copying header: ${CurrentHeaderFile}")
                endforeach()
            else()
                file(GLOB WXWIDGETS_DLLS ${PROJECT_SOURCE_DIR}../../../${KOTEK_DEPS_FOLDER}/wxWidgets/lib/vc_x64_dll/*u_*.dll)
                foreach(CurrentHeaderFile IN LISTS WXWIDGETS_DLLS)
                    add_custom_command(
                                TARGET ${PROJECT_NAME} POST_BUILD
                                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CurrentHeaderFile} $<TARGET_FILE_DIR:${PROJECT_NAME}>
                                COMMENT "Copying header: ${CurrentHeaderFile}")
                endforeach()
            endif()
        endif()
    endif()
endif()

if (UNIX)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/*.ktk" $<TARGET_FILE_DIR:${PROJECT_NAME}> COMMENT "Copying ktk file because non-Windows platforms don't operate with dlls and cmake treat them e.g. .so and .a as one type of library and they go only to library_output_folder and it means that we need to implemenet that functionality for non-Windows platforms that restore Window's cmake functionality that dynamic libraries are copied to specified runtime output directory because dynamic libs on Windows are treated by cmake as runtime objects instead of libraries as on Linux")

    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/*.so" $<TARGET_FILE_DIR:${PROJECT_NAME}> COMMENT "Copying ktk file because non-Windows platforms don't operate with dlls and cmake treat them e.g. .so and .a as one type of library and they go only to library_output_folder and it means that we need to implemenet that functionality for non-Windows platforms that restore Window's cmake functionality that dynamic libraries are copied to specified runtime output directory because dynamic libs on Windows are treated by cmake as runtime objects instead of libraries as on Linux")
endif()

if ("${KOTEK_MEMORY_LEAK_DETECTION}" STREQUAL "ON")
    if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
        if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
        else()
        endif()
    endif()


    if ("${KOTEK_DEPS_FOLDER}" STREQUAL "vcpkg")
        # Spirv-Tools, TODO: add when you will change all projects to SHARED, STATIC and HYBRID (most of them static, but zircon.game is shared and glad projects too!)
        # if ("${KOTEK_DEVELOPMENT_TYPE}" STREQUAL "SHARED")
        #     kotek_target_link_libraries(${PROJECT_NAME} PUBLIC SPIRV-Tools-shared)
        # elseif("${KOTEK_DEVELOPMENT_TYPE}" STREQUAL "STATIC")
        #     kotek_target_link_libraries(${PROJECT_NAME} PUBLIC SPIRV-Tools-static)
        # else()
        #     message(FATAL_ERROR "[${PROJECT_NAME}]: you must specify development type as 'SHARED' or 'STATIC'")
        # endif()

        #kotek_target_link_libraries(${PROJECT_NAME} PUBLIC SPIRV-Tools-static)
        #kotek_target_link_libraries(${PROJECT_NAME} PUBLIC SPIRV-Tools-opt)
        #kotek_target_link_libraries(${PROJECT_NAME} PUBLIC SPIRV-Tools-link)
        #kotek_target_link_libraries(${PROJECT_NAME} PUBLIC SPIRV-Tools-lint)
    else()
    endif()
endif()

#set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/exe")
#set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

kotek_target_link_libraries(${PROJECT_NAME} PUBLIC kotek.game)

# A fully static executable discards unreferenced test objects from archives.
# Retain the test-bearing libraries so both runtime registries contain the same
# suites as the shared-game configuration (the offline generator uses explicit
# registrars instead and does not need these link options).
if (MSVC AND KOTEK_TESTS AND "${KOTEK_DEVELOPMENT_TYPE}" STREQUAL "STATIC")
	foreach (test_wholearchive_target IN ITEMS
		${KOTEK_USER_GAME_MODULE_FOR_LINK_NAME}
		kotek.core
		kotek.core.enum.core
		kotek.core.input
		kotek.core.utility
		kotek.core.math)
		# TARGET_FILE is evaluated at generate time, after the user game target
		# has been created (kotek.exe itself is configured before that target).
		target_link_options(${PROJECT_NAME} PRIVATE
			"/WHOLEARCHIVE:$<TARGET_FILE:${test_wholearchive_target}>")
	endforeach()
endif()