# Build Guide — Windows 10/11 (No Visual Studio)

DexOrgan can be built with the standalone MSYS2 UCRT64 MinGW-w64 toolchain. Visual Studio and Visual Studio Code are not required.

## One-time setup

1. Install MSYS2 from https://www.msys2.org/ using its default location (`C:\msys64`).
2. Open **MSYS2 UCRT64** from the Start menu.
3. Run `pacman -Syu`. If MSYS2 asks you to close the terminal, close it, reopen **MSYS2 UCRT64**, and run `pacman -Syu` again.
4. Install the compiler, CMake, Ninja, Qt Widgets and SQLite development package:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-sqlite3
```

## Build and run

Extract DexOrgan, then double-click `BUILD_AND_RUN.bat`. Or use `BUILD_WINDOWS.bat` to build and `RUN_WINDOWS.bat` to launch it later. The scripts expect MSYS2 at `C:\msys64`. If installed elsewhere, edit the `MSYS` variable in the two scripts.

The build requires an internet connection only for the initial MSYS2/package installation. Once dependencies are installed, compiling and running are local.

## Output

The GUI executable is produced at `build\mingw-release\DexOrgan.exe`. Qt runtime files are staged with `windeployqt`; the GCC/UCRT runtime is deployed using Qt's compiler-runtime option.

## Linux core tests

```bash
cmake -S . -B build/linux-core -DDEXORGAN_BUILD_GUI=OFF -DDEXORGAN_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux-core --parallel
ctest --test-dir build/linux-core --output-on-failure
```
