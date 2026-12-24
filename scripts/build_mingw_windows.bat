@echo off
setlocal
set "ROOT=%~dp0.."
set "MSYS=C:\msys64"
if not exist "%MSYS%\ucrt64\bin\gcc.exe" (
  echo MSYS2 UCRT64 toolchain was not found at C:\msys64.
  echo Install MSYS2 from https://www.msys2.org/ and then open the UCRT64 terminal.
  echo In that terminal run:
  echo pacman -Syu
  echo pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-sqlite3
  exit /b 2
)
set "PATH=%MSYS%\ucrt64\bin;%MSYS%\usr\bin;%PATH%"
where gcc.exe >nul 2>nul || (echo GCC not found.& exit /b 3)
where cmake.exe >nul 2>nul || (echo CMake not found. Install the MSYS2 UCRT64 cmake package.& exit /b 3)
where ninja.exe >nul 2>nul || (echo Ninja not found. Install the MSYS2 UCRT64 ninja package.& exit /b 3)
set "WINDEPLOYQT=%MSYS%\ucrt64\bin\windeployqt.exe"
if not exist "%WINDEPLOYQT%" set "WINDEPLOYQT=%MSYS%\ucrt64\bin\windeployqt6.exe"
if not exist "%WINDEPLOYQT%" (echo windeployqt was not found. Install mingw-w64-ucrt-x86_64-qt6-base.& exit /b 3)
echo === DexOrgan 2.0 | MinGW UCRT64 Release Build ===
cmake -S "%ROOT%" -B "%ROOT%\build\mingw-release" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_PREFIX_PATH="%MSYS%/ucrt64" -DSQLite3_INCLUDE_DIR="%MSYS%/ucrt64/include" -DSQLite3_LIBRARY="%MSYS%/ucrt64/lib/libsqlite3.dll.a" -DDEXORGAN_BUILD_GUI=ON -DDEXORGAN_REQUIRE_GUI=ON -DDEXORGAN_BUILD_TESTS=ON
if errorlevel 1 exit /b %ERRORLEVEL%
cmake --build "%ROOT%\build\mingw-release" --parallel
if errorlevel 1 exit /b %ERRORLEVEL%
ctest --test-dir "%ROOT%\build\mingw-release" --output-on-failure
if errorlevel 1 exit /b %ERRORLEVEL%
set "EXE=%ROOT%\build\mingw-release\DexOrgan.exe"
if not exist "%EXE%" (echo ERROR: DexOrgan.exe was not produced.& exit /b 5)
for %%D in (assets config docs) do (
  if exist "%ROOT%\build\mingw-release\%%D" rmdir /s /q "%ROOT%\build\mingw-release\%%D"
  xcopy "%ROOT%\%%D" "%ROOT%\build\mingw-release\%%D\" /E /I /Y >nul
)
copy /Y "%ROOT%\README.md" "%ROOT%\build\mingw-release\README.md" >nul
copy /Y "%ROOT%\LICENSE" "%ROOT%\build\mingw-release\LICENSE" >nul
"%WINDEPLOYQT%" --release --no-translations --compiler-runtime "%EXE%"
if errorlevel 1 (echo WARNING: Qt deployment failed. The app may need Qt runtime files.& exit /b %ERRORLEVEL%)
echo.
echo BUILD SUCCEEDED: %EXE%
echo Run RUN_WINDOWS.bat to launch it.
exit /b 0
