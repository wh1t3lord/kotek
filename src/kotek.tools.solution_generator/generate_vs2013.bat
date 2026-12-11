@echo off
setlocal
set "SCRIPT_DIR=%~dp0"
set "ZIRCON_ROOT=%SCRIPT_DIR%..\..\.."
call "%SCRIPT_DIR%build.bat" %*
if errorlevel 1 exit /b 1
"%ZIRCON_ROOT%\build_cli\vs2013_solution_generator.exe" ^
	--root "%ZIRCON_ROOT%" --out "%ZIRCON_ROOT%\ide\vs\vs13" ^
	--toolset v120 --assert-stderr
if errorlevel 1 exit /b 1
"%ZIRCON_ROOT%\build_cli\vs2013_solution_generator.exe" ^
	--root "%ZIRCON_ROOT%" --out "%ZIRCON_ROOT%\ide\vs\vs13-shared" ^
	--toolset v120 --assert-stderr --shared-game
exit /b %ERRORLEVEL%
