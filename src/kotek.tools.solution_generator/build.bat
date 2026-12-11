@echo off
setlocal EnableDelayedExpansion

REM Build the generator without CMake. The default uses the newest installed
REM MSVC; --toolset v120 selects an installed Visual Studio 2013 toolchain.
set "K2_SCRIPT_DIR=%~dp0"
for %%I in ("%K2_SCRIPT_DIR%..\..") do set "K2_KOTEK_ROOT=%%~fI"
for %%I in ("%K2_SCRIPT_DIR%..\..\..") do set "K2_ZIRCON_ROOT=%%~fI"
set "K2_TOOLSET=v143"
if "%~1"=="--toolset" (
	set "K2_TOOLSET=%~2"
	shift
	shift
)
set "K2_BUILD_DIR=%K2_ZIRCON_ROOT%\build_cli"
set "K2_OUT_EXE=%K2_BUILD_DIR%\vs2013_solution_generator.exe"
set "K2_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

if not exist "%K2_BUILD_DIR%" mkdir "%K2_BUILD_DIR%"
if /I "%K2_TOOLSET%"=="v120" (
	if not defined VS120COMNTOOLS (
		echo VS2013 was requested but VS120COMNTOOLS is not defined.
		exit /b 1
	)
	set "K2_CL_EXE=%VS120COMNTOOLS%..\..\VC\bin\amd64\cl.exe"
	call "%VS120COMNTOOLS%..\..\VC\vcvarsall.bat" amd64
) else (
	if not exist "%K2_VSWHERE%" (
		echo vswhere was not found at "%K2_VSWHERE%".
		exit /b 1
	)
	call "%K2_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find "VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe" > "%K2_BUILD_DIR%\k2_cl_path.txt"
	for /f "tokens=*" %%I in (%K2_BUILD_DIR%\k2_cl_path.txt) do set "K2_CL_EXE=%%I"
	if not defined K2_CL_EXE (
		echo No MSVC C++ toolchain was found.
		exit /b 1
	)
	call "%K2_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%K2_BUILD_DIR%\k2_vs_path.txt"
	for /f "tokens=*" %%I in (%K2_BUILD_DIR%\k2_vs_path.txt) do set "K2_VS_PATH=%%I"
	call "!K2_VS_PATH!\Common7\Tools\VsDevCmd.bat" -arch=amd64 -host_arch=amd64
)

if not exist "%K2_CL_EXE%" (
	echo cl.exe was not found at "%K2_CL_EXE%".
	exit /b 1
)

set "K2_FLAGS=/nologo /W3 /EHs-c- /GR- /MT /DETL_NO_PROFILE_HEADER /D_CRT_SECURE_NO_WARNINGS"
if /I "%K2_TOOLSET%"=="v120" (
	set "K2_FLAGS=%K2_FLAGS% /DETL_CPP11_SUPPORTED=0 /DETL_NO_STL /DETL_TUPLE_INCLUDED"
) else (
	set "K2_FLAGS=%K2_FLAGS% /std:c++20 /utf-8 /DK2_USE_CPP20_TASKS"
)

"%K2_CL_EXE%" %K2_FLAGS% ^
	/I "%K2_KOTEK_ROOT%\src" ^
	/I "%K2_KOTEK_ROOT%\vcpkg\installed\x64-windows-static\include" ^
	/Fo"%K2_BUILD_DIR%\\" /Fd"%K2_BUILD_DIR%\k2_tool.pdb" ^
	"%K2_SCRIPT_DIR%main.cpp" "%K2_SCRIPT_DIR%solution_generator.cpp" ^
	/link /MACHINE:X64 /OUT:"%K2_OUT_EXE%"
if errorlevel 1 exit /b 1
exit /b 0
