@echo off
setlocal
cd /d "%~dp0"
call "%~dp0scripts\build_mingw_windows.bat"
set RESULT=%ERRORLEVEL%
if not "%RESULT%"=="0" pause
exit /b %RESULT%
