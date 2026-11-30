# Sestaví hru. Použití:  .\scripts\build.ps1 [-Config Debug|Release]
param(
  [ValidateSet('Debug', 'Release')]
  [string]$Config = 'Debug'
)

$ErrorActionPreference = 'Stop'

# VS Code někdy spustí úlohu se dvěma proměnnými lišícími se jen velikostí písmen
# („Path“ i „PATH“). MSBuild pak při spouštění překladače spadne s chybou MSB6001
# („Item has already been added… 'Path'“). Takové dvojice proto sloučíme do jedné.
$allVariables = [Environment]::GetEnvironmentVariables()
$duplicates = @($allVariables.Keys) | Group-Object { $_.ToUpperInvariant() } | Where-Object { $_.Count -gt 1 }
foreach ($group in $duplicates) {
  $names = @($group.Group)
  $values = @($names | ForEach-Object { [string]$allVariables[$_] })
  if ($group.Name -eq 'PATH') {
    # Cesty z obou proměnných, každá jen jednou.
    $seen = @{}
    $parts = foreach ($value in $values) {
      foreach ($part in $value -split ';') {
        if ($part -and -not $seen.ContainsKey($part.ToUpperInvariant())) { $seen[$part.ToUpperInvariant()] = $true; $part }
      }
    }
    $merged = $parts -join ';'
  } else {
    $merged = $values[0]
  }
  for ($i = 0; $i -lt 10 -and $null -ne [Environment]::GetEnvironmentVariable($names[0]); ++$i) {
    [Environment]::SetEnvironmentVariable($names[0], $null)
  }
  [Environment]::SetEnvironmentVariable($names[0], $merged)
}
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

# Když hra z této složky ještě běží, exe nejde přepsat (chyba LNK1168) a F5 by pak
# spustilo starou verzi. Proto ji napřed zavřeme jako křížkem (hra se při tom uloží),
# a kdyby nereagovala, ukončíme ji natvrdo.
$exeDir = Join-Path $build $Config
$running = Get-Process 'hra-staveni-zakladny' -ErrorAction SilentlyContinue |
  Where-Object { $_.Path -and $_.Path.StartsWith($exeDir, [StringComparison]::OrdinalIgnoreCase) }
foreach ($p in $running) {
  Write-Host "Zavírám běžící hru (PID $($p.Id)), aby šla přepsat..."
  [void]$p.CloseMainWindow()
  if (-not $p.WaitForExit(5000)) { Stop-Process -Id $p.Id -Force; $p.WaitForExit(5000) | Out-Null }
}

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
  & $cmake -S $root -B $build
  if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

# /nodeReuse:false: MSBuild po sestavení nenechá běžet pomocné procesy. Jinak si takový
# proces pamatuje proměnné prostředí z dřívějška a když pak dostane „PATH“ i „Path“,
# sestavení spadne s chybou MSB6001 („Item has already been added… 'Path'“).
& $cmake --build $build --config $Config --parallel -- /nodeReuse:false
exit $LASTEXITCODE
