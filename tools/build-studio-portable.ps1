# Build one portable x64 executable. Tests are separate and explicitly disabled.
[CmdletBinding()]
param([string]$BuildDirectory = 'build-studio-portable', [string]$OutputDirectory = 'dist')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
  cmake -S . -B $BuildDirectory -G 'Visual Studio 17 2022' -A x64 -DGDI_ENGINE_BUILD_STUDIO=ON -DGDI_ENGINE_TESTS=OFF -DGDI_ENGINE_PORTABLE_TESTS_ONLY=OFF -DGDI_ENGINE_MODULES=ALL -DGDI_ENGINE_BASIC_GLYPHS=ALL -DGDI_ENGINE_PREDATOR_GLYPHS=ALL -DGDI_ENGINE_LIST_GLYPHS=ALL -DGDI_ENGINE_ACTION_GLYPHS=ALL -DGDI_ENGINE_SELECTIVE_SMOKE=OFF -DGDI_ENGINE_INTERACTION_SMOKE=OFF -DGDI_ENGINE_WINDOW_SMOKE=OFF -DGDI_ENGINE_ACTION_SMOKE=OFF -DGDI_ENGINE_SCROLLBAR_SMOKE=OFF
  if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed' }
  cmake --build $BuildDirectory --config Release --target GDIStudio --parallel
  if ($LASTEXITCODE -ne 0) { throw 'Studio build failed' }
  $exe = Get-Item (Join-Path $BuildDirectory 'Release/GDIStudio.exe')
  $p = Start-Process -FilePath $exe.FullName -ArgumentList '--smoke' -PassThru
  if (!$p.WaitForExit(60000)) { $p.Kill(); throw 'Studio smoke test timed out' }
  if ($p.ExitCode -ne 0) { throw "Studio smoke failed: $($p.ExitCode)" }
  New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
  Copy-Item -LiteralPath $exe.FullName -Destination (Join-Path $OutputDirectory 'GDIStudio.exe') -Force
  Write-Host "Portable: $(Join-Path $OutputDirectory 'GDIStudio.exe') ($($exe.Length) bytes)"
} finally { Pop-Location }
