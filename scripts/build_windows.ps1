$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $Root 'build\windows-release'

function Stop-Build([string]$Message, [int]$Code = 1) {
    Write-Host "`nBUILD FAILED: $Message" -ForegroundColor Red
    exit $Code
}

function Find-QtRoot {
    $Candidates = [System.Collections.Generic.List[string]]::new()
    if ($env:QT_DIR) { $Candidates.Add($env:QT_DIR) }
    if ($env:CMAKE_PREFIX_PATH) {
        foreach ($entry in ($env:CMAKE_PREFIX_PATH -split ';')) {
            if ($entry) { $Candidates.Add($entry) }
        }
    }
    $QtBase = 'C:\Qt'
    if (Test-Path $QtBase) {
        Get-ChildItem $QtBase -Directory -ErrorAction SilentlyContinue |
            Sort-Object Name -Descending |
            ForEach-Object {
                $msvc = Join-Path $_.FullName 'msvc2022_64'
                if (Test-Path $msvc) { $Candidates.Add($msvc) }
                $Candidates.Add($_.FullName)
            }
    }
    foreach ($candidate in ($Candidates | Select-Object -Unique)) {
        $config = Join-Path $candidate 'lib\cmake\Qt6\Qt6Config.cmake'
        if (Test-Path $config) { return (Resolve-Path $candidate).Path }
    }
    return $null
}

Push-Location $Root
try {
    Write-Host '=== DexOrgan 2.0 | Windows x64 Release Build ===' -ForegroundColor Cyan

    $CMake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
    if (-not $CMake) {
        $vsCMake = Get-ChildItem 'C:\Program Files\Microsoft Visual Studio\2022' -Filter cmake.exe -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match 'CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe$' } |
            Select-Object -First 1
        if ($vsCMake) { $CMake = $vsCMake.FullName }
    }
    if (-not $CMake) {
        Stop-Build 'CMake was not found. Install CMake 3.21+ and reopen the terminal.' 2
    }

    $QtRoot = Find-QtRoot
    if (-not $QtRoot) {
        Stop-Build 'Qt 6 Widgets for MSVC 2022 x64 was not found. Install the Qt MSVC 2022 64-bit kit, then set QT_DIR to its kit folder (example: C:\Qt\6.8.3\msvc2022_64).' 3
    }
    Write-Host "Qt kit: $QtRoot" -ForegroundColor Gray

    $VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $VsWhere)) { Stop-Build 'Visual Studio 2022 was not found. Install Visual Studio 2022 with the Desktop development with C++ workload.' 6 }
    $VsPath = & $VsWhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $VsPath) { Stop-Build 'The Visual Studio C++ x64 toolchain is missing. In Visual Studio Installer, add Desktop development with C++.' 6 }

    $ToolchainArgs = @()
    if ($env:VCPKG_ROOT) {
        $Vcpkg = Join-Path $env:VCPKG_ROOT 'vcpkg.exe'
        if (-not (Test-Path $Vcpkg)) { Stop-Build "VCPKG_ROOT is set but vcpkg.exe was not found at $Vcpkg" 4 }
        Write-Host 'Checking SQLite3 through vcpkg...' -ForegroundColor Gray
        & $Vcpkg install 'sqlite3:x64-windows'
        if ($LASTEXITCODE -ne 0) { Stop-Build 'vcpkg could not install sqlite3:x64-windows.' $LASTEXITCODE }
        $Toolchain = Join-Path $env:VCPKG_ROOT 'scripts\buildsystems\vcpkg.cmake'
        $ToolchainArgs += "-DCMAKE_TOOLCHAIN_FILE=$Toolchain"
        $ToolchainArgs += '-DVCPKG_TARGET_TRIPLET=x64-windows'
    }

    Write-Host 'Configuring Visual Studio 2022 x64...' -ForegroundColor Gray
    $ConfigureArgs = @(
        '-S', '.', '-B', $BuildDir,
        '-G', 'Visual Studio 17 2022', '-A', 'x64',
        '-DDEXORGAN_BUILD_GUI=ON',
        '-DDEXORGAN_REQUIRE_GUI=ON',
        '-DDEXORGAN_BUILD_TESTS=ON',
        '-DCMAKE_PREFIX_PATH=' + $QtRoot
    ) + $ToolchainArgs
    & $CMake @ConfigureArgs
    if ($LASTEXITCODE -ne 0) {
        Stop-Build 'CMake configuration failed. Check that Visual Studio 2022 C++ tools and SQLite3 development files are installed. See the error above.' $LASTEXITCODE
    }

    Write-Host 'Compiling Release...' -ForegroundColor Gray
    & $CMake --build $BuildDir --config Release --parallel
    if ($LASTEXITCODE -ne 0) { Stop-Build 'Compilation failed.' $LASTEXITCODE }

    Write-Host 'Running core tests...' -ForegroundColor Gray
    $CTest = Join-Path (Split-Path $CMake -Parent) 'ctest.exe'
    if (-not (Test-Path $CTest)) { $CTest = 'ctest' }
    & $CTest --test-dir $BuildDir -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { Stop-Build 'Core tests failed.' $LASTEXITCODE }

    $Exe = Join-Path $BuildDir 'Release\DexOrgan.exe'
    if (-not (Test-Path $Exe)) { $Exe = Join-Path $BuildDir 'DexOrgan.exe' }
    if (-not (Test-Path $Exe)) { Stop-Build 'Build finished but DexOrgan.exe was not produced.' 5 }

    $OutputDir = Split-Path $Exe -Parent
    foreach ($folder in @('assets', 'config', 'docs')) {
        $source = Join-Path $Root $folder
        $destination = Join-Path $OutputDir $folder
        if (Test-Path $destination) { Remove-Item $destination -Recurse -Force }
        Copy-Item $source $destination -Recurse -Force
    }
    Copy-Item (Join-Path $Root 'README.md') $OutputDir -Force
    Copy-Item (Join-Path $Root 'LICENSE') $OutputDir -Force

    Write-Host "`nBUILD SUCCEEDED" -ForegroundColor Green
    Write-Host "Executable: $Exe" -ForegroundColor Green
    Write-Host 'Next: double-click RUN_WINDOWS.bat.' -ForegroundColor Cyan
}
finally {
    Pop-Location
}
