# Build one portable x64 executable. Tests are separate and explicitly disabled.
[CmdletBinding()]
param([string]$BuildDirectory = 'build-studio-portable', [string]$OutputDirectory = 'dist')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
  cmake -S . -B $BuildDirectory -G 'Visual Studio 17 2022' -A x64 -DLEDO_GDI_BUILD_STUDIO=ON -DLEDO_GDI_TESTS=OFF -DLEDO_GDI_PORTABLE_TESTS_ONLY=OFF -DLEDO_GDI_MODULES=ALL -DLEDO_GDI_BASIC_GLYPHS=ALL -DLEDO_GDI_PREDATOR_GLYPHS=ALL -DLEDO_GDI_LIST_GLYPHS=ALL -DLEDO_GDI_ACTION_GLYPHS=ALL -DLEDO_GDI_SELECTIVE_SMOKE=OFF -DLEDO_GDI_INTERACTION_SMOKE=OFF -DLEDO_GDI_WINDOW_SMOKE=OFF -DLEDO_GDI_ACTION_SMOKE=OFF -DLEDO_GDI_SCROLLBAR_SMOKE=OFF
  if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
  cmake --build $BuildDirectory --config Release --target LedoGDIStudio --parallel
  if ($LASTEXITCODE -ne 0) { throw 'Studio build failed' }
  $exe = Get-Item (Join-Path $BuildDirectory 'Release/LedoGDIStudio.exe')
  $p = Start-Process -FilePath $exe.FullName -ArgumentList '--smoke' -PassThru
  if (!$p.WaitForExit(60000)) { $p.Kill(); throw 'Studio smoke test timed out' }
  if ($p.ExitCode -ne 0) { throw "Studio smoke failed: $($p.ExitCode)" }
  New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
  Copy-Item -LiteralPath $exe.FullName -Destination (Join-Path $OutputDirectory 'LedoGDIStudio.exe') -Force
  Write-Host "Portable: $(Join-Path $OutputDirectory 'LedoGDIStudio.exe') ($($exe.Length) bytes)"
} finally { Pop-Location }
