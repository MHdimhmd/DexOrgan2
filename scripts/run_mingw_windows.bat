@echo off
setlocal
set "ROOT=%~dp0.."
set "MSYS=C:\msys64"
set "APP=%ROOT%\build\mingw-release"
set "EXE=%APP%\DexOrgan.exe"
if not exist "%EXE%" (echo DexOrgan.exe not found. Run BUILD_WINDOWS.bat first.& exit /b 2)
if exist "%MSYS%\ucrt64\bin" set "PATH=%APP%;%MSYS%\ucrt64\bin;%PATH%"
cd /d "%APP%"
start "DexOrgan" "%EXE%"
exit /b 0
