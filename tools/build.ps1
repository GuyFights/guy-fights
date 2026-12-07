# Builds the Windows extension (and the simulation's C++ tests).
. "$PSScriptRoot/env.ps1"
$build = Join-Path $Root 'build/windows'
New-Item -ItemType Directory -Force (Join-Path $Root 'build') | Out-Null
$ignore = Join-Path $Root 'build/.gdignore'
if (-not (Test-Path $ignore)) { New-Item -ItemType File $ignore | Out-Null }
Invoke-Checked 'CMake configure' { & $env:GF_CMAKE -S (Join-Path $Root 'extension') -B $build "-DGODOT_CPP=$env:GF_GODOT_CPP" -DGODOTCPP_TARGET=template_release -DGF_SIM_TESTS=ON }
Invoke-Checked 'Build' { & $env:GF_CMAKE --build $build --config Release --parallel }
