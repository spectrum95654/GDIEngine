# Run from repository root, with MSVC and CMake installed. Development only.
# Archive size is NOT resident RAM or linked PE cost. No hardware access.
param([string]$Output = 'module-archives.csv', [string]$BuildRoot = 'module-audit')
$ErrorActionPreference = 'Stop'
$line = Get-Content cmake/LedoGDIModules.cmake | Where-Object { $_ -match '^set\(LEDO_GDI_KNOWN_MODULES ' } | Select-Object -First 1
if (-not $line) { throw 'Module list missing' }
$modules = (($line -replace '^set\(LEDO_GDI_KNOWN_MODULES ', '') -replace '\)$','') -split '\s+'
$results = foreach ($module in (@('NONE') + $modules)) {
    $dir = Join-Path $BuildRoot $module
    & cmake -S . -B $dir -G 'Visual Studio 17 2022' -A x64 "-DLEDO_GDI_MODULES=$module" '-DLEDO_GDI_TESTS=OFF' | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Configure failed: $module" }
    & cmake --build $dir --config Release --target LedoGDIEngine | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "Compile failed: $module" }
    $archive = Get-Item (Join-Path $dir 'Release/LedoGDIEngine.lib')
    [pscustomobject]@{ module = $module; archive_bytes = $archive.Length }
}
$results | Export-Csv -Path $Output -NoTypeInformation -Encoding utf8
$results | Format-Table -AutoSize
