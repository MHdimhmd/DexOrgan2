# DexOrgan 2.0

**Native Smart Desktop Organizer for Windows 10 and Windows 11**

DexOrgan 2.0 is a C++20 desktop application project with a monochrome glass-inspired Qt 6 interface and a standalone, testable file-organization core.

## Current implementation status

This repository is an initial working implementation, not a claim that every feature in the full product brief is complete.

### Implemented in this milestone

- C++20 core library with CMake.
- Desktop folder resolution through Windows Known Folders (including redirected Desktop locations) and a development fallback on Linux.
- Non-recursive desktop scanner; hidden files are excluded by default, Windows system files are skipped, and symlinks are not followed by default.
- Rule-based classification by custom rules, filename keywords, and file extensions.
- Monochrome built-in icon catalog and a Qt icon-assignment screen persisted through `QSettings`.
- Preview proposals with source, category, destination, status, and selection state.
- Unknown and protected entries are excluded from automatic movement.
- No-overwrite file transfer. Same-volume moves use a no-replace operation; cross-volume moves use a temporary copy, byte-for-byte verification, publish, and only then remove the source.
- SQLite operation history and guarded Undo.
- Qt 6 Widgets UI source with frameless rounded glass surface, monochrome palette, Minimize / Maximize / Close controls, Dashboard, Organize Preview, Categories overview, Icon Manager, History, Settings, and event-driven hover/page/window transitions.
- CLI preview tool that never moves files.
- Automated core tests for classification, priority, scanning, protected files, conflict naming, transfer, history, and Undo safety.

### Not implemented yet

- Editing/creating user categories and subcategories from the UI.
- Loading user rule definitions from JSON into the running application and a complete Rule Editor UI.
- Windows Start Menu / Registry application discovery and full shortcut management.
- Real Windows Explorer folder icon installation and refresh handling.
- Duplicate Detector, Storage Analyzer, Batch Rename, Scheduled Scan, and Desktop Monitor.
- Full crash-recovery journal for interrupted multi-file batches.
- Installer and signed release package.
- Runtime verification of the Qt/DWM interface on Windows 10 and Windows 11.

The Categories page is currently an overview, not a full category editor. The configuration JSON files are templates for the next milestone; runtime rules currently come from the compiled defaults and any rules passed to `RuleEngine` by code.

## Technology

- C++20
- CMake 3.21+
- Qt 6 Widgets (6.4+ recommended for the UI)
- SQLite 3
- MSVC 2022 on Windows
- Windows Shell / Known Folder API and DWM integration

The core library and CLI can also be built on Linux for development and automated tests. The desktop GUI is intended for Windows and is only generated when Qt 6 Widgets is found by CMake.

## Build and run on Windows (without Visual Studio)

DexOrgan uses the standalone MSYS2 UCRT64 MinGW-w64 toolchain. Visual Studio and Visual Studio Code are not required.

1. Install MSYS2 from https://www.msys2.org/ (default path: `C:\msys64`).
2. Open **MSYS2 UCRT64** and run `pacman -Syu`. If asked to close the terminal, reopen it and run the update again.
3. Install dependencies:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-sqlite3
   ```

4. Extract this ZIP and double-click `BUILD_AND_RUN.bat`.

`BUILD_WINDOWS.bat` builds the Release GUI and runs core tests. `RUN_WINDOWS.bat` launches the existing build. `PACKAGE_WINDOWS.bat` creates a portable ZIP. The scripts expect MSYS2 at `C:\msys64`; if installed elsewhere, change the `MSYS` variable in `scripts\build_mingw_windows.bat` and `scripts\run_mingw_windows.bat`.

The executable is produced at `build\mingw-release\DexOrgan.exe`. The build script deploys Qt runtime files next to it. Initial MSYS2 and dependency installation requires internet; subsequent builds run locally.

## Build core and tests on Linux

Requirements: CMake, a C++20 compiler, SQLite development headers and library.

```bash
cmake -S . -B build -DDEXORGAN_BUILD_GUI=OFF -DDEXORGAN_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run the CLI preview against a test folder or Desktop path:

```bash
./build/dexorgan_cli "$HOME/Desktop"
```

The CLI is preview-only and never performs file moves.

## Data locations

- Windows database and application data: `%LOCALAPPDATA%\DexOrgan\`
- Windows Desktop: resolved using `FOLDERID_Desktop`, which respects the user's configured Desktop location.
- Linux development data: `$XDG_DATA_HOME/DexOrgan` or `~/.local/share/DexOrgan`

## Safety model

1. A scan is non-recursive by default.
2. Unknown files are not moved.
3. Protected names and Windows system attributes are excluded.
4. The UI shows a Preview before the user presses **Confirm & Organize**.
5. Existing destination files are never intentionally overwritten.
6. Cross-volume transfers preserve the source until the destination copy has been byte-verified and published.
7. Undo refuses to overwrite a file that has appeared at the original path.

Do not use the software on irreplaceable data without a current backup. Filesystem failures, hardware faults, third-party file locks, or operating-system behavior can still affect any file-management application.

## License

MIT. See `LICENSE`.
