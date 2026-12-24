# DexOrgan 2.0 — Build and Verification Report

## Build performed in this workspace

- Environment: Linux x86_64
- CMake: 3.31.6
- C++ compiler: GNU C++ 14.2.0
- SQLite: 3.46.1
- Language standard: C++20
- Build presets/configurations: Release core, warnings-as-errors, and AddressSanitizer + UndefinedBehaviorSanitizer

## Results

- `dexorgan_core`: compiled successfully.
- `dexorgan_cli`: compiled successfully.
- `dexorgan_tests`: compiled successfully.
- Warnings-as-errors build: successful.
- CTest: **1/1 test passed** in Release and sanitizer builds.
- Sanitizers: AddressSanitizer and UndefinedBehaviorSanitizer test run completed without reported errors or leaks.
- CLI smoke test: a sample PDF was classified as ready for the PDF destination; an unknown `.blob` file was left in place.
- The CLI smoke test confirmed that the CLI is preview-only and does not move files.

## Not verified in this environment

- Qt 6 Widgets is not installed here, so the GUI target was not compiled or launched.
- No Windows compiler/runtime is available here, so no Windows EXE was produced.
- DWM backdrop, transparent window hit-testing, Windows 10/11 DPI behavior, Start Menu discovery, and Explorer icon refresh have not been runtime-tested.
- RAM, CPU, GPU and long-running stress benchmarks have not been measured. No benchmark figures are claimed.

The repository includes Qt GUI source and Windows build/package scripts, but a successful Windows Release build and interactive test pass are still required before describing this as a finished Windows release.

## Windows convenience scripts added

- `BUILD_WINDOWS.bat`: configures the Visual Studio 2022 x64 Release build, requires Qt GUI generation, builds, runs core tests, and stages assets.
- `RUN_WINDOWS.bat`: deploys Qt and compiler runtime files with `windeployqt`, then launches the executable.
- `BUILD_AND_RUN.bat`: performs the build and then launches the app.
- `PACKAGE_WINDOWS.bat`: creates a portable ZIP after a successful Windows build.

These Windows batch/PowerShell scripts were reviewed but could not be executed in this Linux workspace. A Windows Release executable has not been produced here.
