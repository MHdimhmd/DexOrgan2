$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$BuildDir = Join-Path $Root 'build\windows-release'

function Find-QtRoot {
    $Candidates = [System.Collections.Generic.List[string]]::new()
    if ($env:QT_DIR) { $Candidates.Add($env:QT_DIR) }
    if ($env:CMAKE_PREFIX_PATH) {
        foreach ($entry in ($env:CMAKE_PREFIX_PATH -split ';')) { if ($entry) { $Candidates.Add($entry) } }
    }
    if (Test-Path 'C:\Qt') {
        Get-ChildItem 'C:\Qt' -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | ForEach-Object {
            $kit = Join-Path $_.FullName 'msvc2022_64'
            if (Test-Path $kit) { $Candidates.Add($kit) }
            $Candidates.Add($_.FullName)
        }
    }
    foreach ($candidate in ($Candidates | Select-Object -Unique)) {
        if (Test-Path (Join-Path $candidate 'lib\cmake\Qt6\Qt6Config.cmake')) { return $candidate }
    }
    return $null
}

$Exe = Join-Path $BuildDir 'Release\DexOrgan.exe'
if (-not (Test-Path $Exe)) { $Exe = Join-Path $BuildDir 'DexOrgan.exe' }
if (-not (Test-Path $Exe)) {
    Write-Host 'DexOrgan.exe was not found. Run BUILD_WINDOWS.bat first.' -ForegroundColor Red
    exit 2
}

$QtRoot = Find-QtRoot
if (-not $QtRoot) {
    Write-Host 'Qt 6 MSVC x64 kit was not found. Set QT_DIR to the Qt kit folder.' -ForegroundColor Red
    exit 3
}
$WindeployQt = Join-Path $QtRoot 'bin\windeployqt.exe'
if (-not (Test-Path $WindeployQt)) {
    Write-Host "windeployqt.exe was not found at $WindeployQt" -ForegroundColor Red
    exit 4
}

Write-Host 'Preparing Qt runtime files...' -ForegroundColor Gray
& $WindeployQt --release --no-translations --compiler-runtime $Exe
if ($LASTEXITCODE -ne 0) {
    Write-Host 'Qt runtime deployment failed. See the windeployqt output above.' -ForegroundColor Red
    exit $LASTEXITCODE
}

if ($env:VCPKG_ROOT) {
    $SqliteDll = Join-Path $env:VCPKG_ROOT 'installed\x64-windows\bin\sqlite3.dll'
    if (Test-Path $SqliteDll) { Copy-Item $SqliteDll (Split-Path $Exe -Parent) -Force }
    $VcpkgBin = Join-Path $env:VCPKG_ROOT 'installed\x64-windows\bin'
    if (Test-Path $VcpkgBin) { $env:PATH = "$VcpkgBin;$env:PATH" }
}

Write-Host 'Launching DexOrgan...' -ForegroundColor Green
Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe -Parent)
