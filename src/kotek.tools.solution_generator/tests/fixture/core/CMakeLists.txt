project(fixture.core)
set(fixture_core_sources
	core.cpp
	core.h
	"core_path_regression_with_an_intentionally_long_directory_name_for_vs2013/regression.cpp")
add_library(${PROJECT_NAME} ${fixture_core_sources})
