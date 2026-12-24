# Run from repository root, with MSVC and CMake installed. Development only.
# Archive size is NOT resident RAM or linked PE cost. No hardware access.
param([string]$Output = 'module-archives.csv', [string]$BuildRoot = 'module-audit')
$ErrorActionPreference = 'Stop'
$line = Get-Content cmake/GDIModules.cmake | Where-Object { $_ -match '^set\(GDI_ENGINE_KNOWN_MODULES ' } | Select-Object -First 1
if (-not $line) { throw 'Module list missing' }
$modules = (($line -replace '^set\(GDI_ENGINE_KNOWN_MODULES ', '') -replace '\)$','') -split '\s+'
$results = foreach ($module in (@('NONE') + $modules)) {
    $dir = Join-Path $BuildRoot $module
    & cmake -S . -B $dir -G 'Visual Studio 17 2022' -A x64 "-DGDI_ENGINE_MODULES=$module" '-DGDI_ENGINE_TESTS=OFF' | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Configure failed: $module" }
    & cmake --build $dir --config Release --target GDIEngine | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Compile failed: $module" }
    $archive = Get-Item (Join-Path $dir 'Release/GDIEngine.lib')
    [pscustomobject]@{ module = $module; archive_bytes = $archive.Length }
}
$results | Export-Csv -Path $Output -NoTypeInformation -Encoding utf8
$results | Format-Table -AutoSize
