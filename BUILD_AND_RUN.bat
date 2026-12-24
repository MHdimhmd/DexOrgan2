@echo off
setlocal
cd /d "%~dp0"
call "%~dp0scripts\build_mingw_windows.bat"
if errorlevel 1 (pause & exit /b %ERRORLEVEL%)
call "%~dp0scripts\run_mingw_windows.bat"
if errorlevel 1 (pause & exit /b %ERRORLEVEL%)
exit /b 0
