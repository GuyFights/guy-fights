# Where the tools are. Set the variables yourself, or put them in local/env.ps1 (not part of the repository).
#   GF_GODOT      Godot 4.7.2 console executable (Godot_v4.7.2-stable_win64_console.exe)
#   GF_GODOT_CPP  godot-cpp 10.0.0-stable source folder
#   GF_CMAKE      cmake.exe (found on PATH or in Visual Studio if not set)
#   GF_PYTHON     python.exe (tools/determinism.ps1 serves the web build with it)
$Root = Split-Path -Parent $PSScriptRoot
$local = Join-Path $Root 'local/env.ps1'
if (Test-Path $local) { . $local }
if (-not $env:GF_CMAKE) {
    $found = Get-Command cmake -ErrorAction SilentlyContinue
    if ($found) { $env:GF_CMAKE = $found.Source }
    else {
        $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
        if (Test-Path $vswhere) { $env:GF_CMAKE = & $vswhere -latest -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' | Select-Object -First 1 }
    }
}
foreach ($name in 'GF_GODOT', 'GF_GODOT_CPP', 'GF_CMAKE') {
    $value = [Environment]::GetEnvironmentVariable($name)
    if (-not $value -or -not (Test-Path $value)) { throw "$name is not set to an existing path (see tools/env.ps1)." }
}
function Invoke-Checked([string]$What, [scriptblock]$Command) {
    & $Command
    if ($LASTEXITCODE -ne 0) { throw "$What failed (exit code $LASTEXITCODE)." }
}
