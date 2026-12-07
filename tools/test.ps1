# Every test, headless, with one command: build, the simulation's C++ tests, then the Godot tests against the C++ game's results.
#   tools/test.ps1 [-SkipBuild]
param([switch]$SkipBuild)
. "$PSScriptRoot/env.ps1"
if (-not $SkipBuild) { & "$PSScriptRoot/build.ps1" }
$ctest = Join-Path (Split-Path -Parent $env:GF_CMAKE) 'ctest.exe'
Invoke-Checked 'C++ tests' { & $ctest --test-dir (Join-Path $Root 'build/windows') -C Release --output-on-failure -j 8 }
Push-Location $Root
try {
    # The import makes Godot notice the extension in a fresh checkout.
    & $env:GF_GODOT --headless --path . --import | Out-Null
    Invoke-Checked 'Godot tests' { & $env:GF_GODOT --headless --path . --script res://tests/run_tests.gd }
    Invoke-Checked 'Menu tests' { & $env:GF_GODOT --headless --path . --script res://tests/menu_tests.gd }
} finally { Pop-Location }
Write-Host 'All tests passed.'
