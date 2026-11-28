# Sestaví hru. Použití:  .\scripts\build.ps1 [-Config Debug|Release]
param(
  [ValidateSet('Debug', 'Release')]
  [string]$Config = 'Debug'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'

# CMake z PATH, jinak ten, který je součástí Visual Studia.
$cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
if (-not $cmake) {
  $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
  $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  if (-not $vs) { throw 'Nenašel jsem Visual Studio s C++ nástroji.' }
  $cmake = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
  & $cmake -S $root -B $build
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

& $cmake --build $build --config $Config --parallel
exit $LASTEXITCODE
