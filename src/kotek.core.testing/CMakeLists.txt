cmake_minimum_required(VERSION 3.21)

project(kotek.core.testing VERSION 1 LANGUAGES CXX)

kotek_add_library(${PROJECT_NAME}
	"include/kotek_core_testing.h"
	"include/kotek_testing.h"
	"include/kotek_parameterized_testing.h"
	"include/kotek_typed_testing.h"
	"include/kotek_death_testing.h"
	"include/kotek_mocking.h"
	"src/main_core_testing_dll.cpp"
	"src/kotek_testing.cpp"
	"tests/kotek_core_test_testing.cpp"
)

target_include_directories(${PROJECT_NAME} PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/include")
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "framework/core")
if (UNIX)
	set_property(TARGET ${PROJECT_NAME} PROPERTY POSITION_INDEPENDENT_CODE ON)
endif()

if ("${KOTEK_TESTS}" STREQUAL "ON")
	add_executable(kotek.core.testing.probe "tests/kotek_testing_probe_main.cpp")
	target_link_libraries(kotek.core.testing.probe PRIVATE ${PROJECT_NAME})
	if (WIN32)
		target_compile_definitions(kotek.core.testing.probe PRIVATE KOTEK_TEST_SENTINELS)
	endif()
	set_target_properties(kotek.core.testing.probe PROPERTIES FOLDER "framework/tests")
endif()
