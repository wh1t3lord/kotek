# Keep the committed legacy IDE projects synchronized with the CMake sources.
# The host tool is built inside the active build tree, so configuration never
# writes compiler output or logs to the repository root or another build tree.
option(KOTEK_OFFLINE_SOLUTIONS_AUTO
	"refresh VS2013/2017/2019 offline solutions during Windows CMake configuration"
	ON)

function(_kotek_offline_execute log_file)
	execute_process(
		COMMAND ${ARGN}
		RESULT_VARIABLE _result
		OUTPUT_VARIABLE _output
		ERROR_VARIABLE _error
	)
	file(WRITE "${log_file}" "${_output}${_error}")
	if (NOT "${_result}" STREQUAL "0")
		message(FATAL_ERROR
			"offline-solution command failed (${_result}). See '${log_file}'.\n"
			"${_output}${_error}")
	endif()
	set(_kotek_offline_last_output "${_output}" PARENT_SCOPE)
endfunction()

function(kotek_refresh_offline_solutions)
	if (NOT WIN32 OR NOT KOTEK_OFFLINE_SOLUTIONS_AUTO)
		return()
	endif()

	# Several build trees may configure concurrently. They share the committed
	# solutions, so serialize the generator's staged write-if-different publish.
	set(_ide_root "${CMAKE_SOURCE_DIR}/ide/vs")
	file(MAKE_DIRECTORY "${_ide_root}")
	file(LOCK "${_ide_root}/.offline_solutions.lock" GUARD PROCESS TIMEOUT 600
		RESULT_VARIABLE _lock_result)
	if (NOT "${_lock_result}" STREQUAL "0")
		message(FATAL_ERROR
			"cannot lock '${_ide_root}' for offline-solution generation: "
			"${_lock_result}")
	endif()

	set(_generator_source
		"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../src/kotek.tools.solution_generator")
	if ("${etl_DIR}" STREQUAL "")
		find_package(etl CONFIG REQUIRED)
	endif()

	set(_host_root "${CMAKE_BINARY_DIR}/offline_solution_generator")
	set(_host_bin "${_host_root}/bin")
	set(_host_exe "${_host_bin}/vs2013_solution_generator.exe")
	set(_log_dir "${_host_root}/logs")
	file(MAKE_DIRECTORY "${_log_dir}")

	set(_configure_args
		-S "${_generator_source}"
		-B "${_host_root}/build"
		-G "${CMAKE_GENERATOR}"
		"-DCMAKE_BUILD_TYPE:STRING=Release"
		"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY:PATH=${_host_bin}"
		"-DCMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE:PATH=${_host_bin}"
		"-Detl_DIR:PATH=${etl_DIR}"
	)
	if (NOT "${CMAKE_GENERATOR_PLATFORM}" STREQUAL "")
		list(APPEND _configure_args -A "${CMAKE_GENERATOR_PLATFORM}")
	endif()
	if (NOT "${CMAKE_GENERATOR_TOOLSET}" STREQUAL "")
		list(APPEND _configure_args -T "${CMAKE_GENERATOR_TOOLSET}")
	endif()
	if (NOT "${CMAKE_GENERATOR_INSTANCE}" STREQUAL "")
		list(APPEND _configure_args
			"-DCMAKE_GENERATOR_INSTANCE:PATH=${CMAKE_GENERATOR_INSTANCE}")
	endif()
	if (NOT "${CMAKE_MAKE_PROGRAM}" STREQUAL "")
		list(APPEND _configure_args
			"-DCMAKE_MAKE_PROGRAM:FILEPATH=${CMAKE_MAKE_PROGRAM}")
	endif()

	_kotek_offline_execute("${_log_dir}/configure.log"
		"${CMAKE_COMMAND}" ${_configure_args})
	_kotek_offline_execute("${_log_dir}/build.log"
		"${CMAKE_COMMAND}" --build "${_host_root}/build"
		--config Release --parallel 4)

	foreach(_toolset IN ITEMS v120 v141 v142)
		if ("${_toolset}" STREQUAL "v120")
			set(_folder vs13)
		elseif ("${_toolset}" STREQUAL "v141")
			set(_folder vs17)
		else()
			set(_folder vs19)
		endif()
		_kotek_offline_execute("${_log_dir}/generate-${_folder}.log"
			"${_host_exe}"
			--root "${CMAKE_SOURCE_DIR}"
			--out "${CMAKE_SOURCE_DIR}/ide/vs/${_folder}"
			--toolset "${_toolset}"
			--assert-stderr)
		string(STRIP "${_kotek_offline_last_output}" _summary)
		message(STATUS "[kotek]: ${_summary}")
	endforeach()
endfunction()
