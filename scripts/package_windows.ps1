$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
& (Join-Path $PSScriptRoot 'build_windows.ps1')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$ExeCandidates = @(
    (Join-Path $Root 'build\windows-release\Release\DexOrgan.exe'),
    (Join-Path $Root 'build\windows-release\DexOrgan.exe')
)
$Exe = $ExeCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $Exe) { Write-Host 'DexOrgan.exe was not found after build.' -ForegroundColor Red; exit 5 }
$QtCandidates = [System.Collections.Generic.List[string]]::new()
if ($env:QT_DIR) { $QtCandidates.Add($env:QT_DIR) }
if ($env:CMAKE_PREFIX_PATH) { foreach ($item in ($env:CMAKE_PREFIX_PATH -split ';')) { if ($item) { $QtCandidates.Add($item) } } }
if (Test-Path 'C:\Qt') {
    Get-ChildItem 'C:\Qt' -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | ForEach-Object {
        $kit = Join-Path $_.FullName 'msvc2022_64'
        if (Test-Path $kit) { $QtCandidates.Add($kit) }
    }
}
$QtRoot = $QtCandidates | Select-Object -Unique | Where-Object { Test-Path (Join-Path $_ 'bin\windeployqt.exe') } | Select-Object -First 1
if (-not $QtRoot) {
    Write-Host 'Qt MSVC x64 kit was not found. Set QT_DIR to the Qt kit folder before packaging.' -ForegroundColor Red
    exit 3
}

$Dist = Join-Path $Root 'dist\DexOrgan'
if (Test-Path $Dist) { Remove-Item $Dist -Recurse -Force }
New-Item $Dist -ItemType Directory -Force | Out-Null
Copy-Item $Exe (Join-Path $Dist 'DexOrgan.exe') -Force
foreach ($folder in @('assets', 'config', 'docs')) { Copy-Item (Join-Path $Root $folder) (Join-Path $Dist $folder) -Recurse -Force }
Copy-Item (Join-Path $Root 'README.md') $Dist -Force
Copy-Item (Join-Path $Root 'LICENSE') $Dist -Force
& (Join-Path $QtRoot 'bin\windeployqt.exe') --release --no-translations --compiler-runtime (Join-Path $Dist 'DexOrgan.exe')
if ($LASTEXITCODE -ne 0) { Write-Host 'Qt runtime deployment failed.' -ForegroundColor Red; exit $LASTEXITCODE }
if ($env:VCPKG_ROOT) {
    $SqliteDll = Join-Path $env:VCPKG_ROOT 'installed\x64-windows\bin\sqlite3.dll'
    if (Test-Path $SqliteDll) { Copy-Item $SqliteDll $Dist -Force }
}
$Zip = Join-Path $Root 'dist\DexOrgan-2.0.0-Windows-x64.zip'
if (Test-Path $Zip) { Remove-Item $Zip -Force }
Compress-Archive -Path (Join-Path $Dist '*') -DestinationPath $Zip -CompressionLevel Optimal
Write-Host "Package created: $Zip" -ForegroundColor Green
