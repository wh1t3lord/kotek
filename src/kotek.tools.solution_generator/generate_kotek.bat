@echo off
setlocal
set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..\..") do set "KOTEK_ROOT=%%~fI"
for %%I in ("%SCRIPT_DIR%..\..\..") do set "ZIRCON_ROOT=%%~fI"
set "TOOLSET=v120"
set "VS_FOLDER=vs13"
if "%~1"=="--toolset" (
	set "TOOLSET=%~2"
	if /I "%~2"=="v141" set "VS_FOLDER=vs17"
	if /I "%~2"=="v142" set "VS_FOLDER=vs19"
)
call "%SCRIPT_DIR%build.bat" %*
if errorlevel 1 exit /b 1
"%ZIRCON_ROOT%\build_cli\vs2013_solution_generator.exe" ^
	--root "%KOTEK_ROOT%" --out "%KOTEK_ROOT%\ide\vs\%VS_FOLDER%" ^
	--toolset "%TOOLSET%" --assert-stderr
exit /b %ERRORLEVEL%
