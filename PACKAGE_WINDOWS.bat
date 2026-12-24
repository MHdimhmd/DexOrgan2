@echo off
setlocal
cd /d "%~dp0"
set "APP=%~dp0build\mingw-release"
if not exist "%APP%\DexOrgan.exe" (
  echo DexOrgan.exe not found. Run BUILD_WINDOWS.bat first.
  pause
  exit /b 2
)
if not exist "%~dp0dist" mkdir "%~dp0dist"
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "Compress-Archive -Path '%APP%\*' -DestinationPath '%~dp0dist\DexOrgan-2.0.0-Windows-x64.zip' -Force"
if errorlevel 1 exit /b %ERRORLEVEL%
echo Package created: dist\DexOrgan-2.0.0-Windows-x64.zip
pause
