# The cross-platform determinism check, to run before every release: builds the extension and the test game for Windows, the web
# and Android, runs every recorded fight on each, and compares all hashes with tests/reference. Any difference fails.
#   tools/determinism.ps1 [-Targets windows,chrome,edge,firefox,android] [-AndroidDevice <adb serial>] [-SkipBuild]
# Needs, besides tools/env.ps1: for the web GF_EMSDK (emsdk folder), Godot's export templates, Chrome, Edge and/or Firefox and
# python (GF_PYTHON); for Android GF_ANDROID_NDK, the Android SDK (GF_ANDROID_SDK), and a device or emulator in "adb devices".
param(
    [string[]]$Targets = @('windows', 'chrome', 'edge', 'firefox', 'android'),
    [string]$AndroidDevice = '',
    [switch]$SkipBuild,
    [int]$TimeoutMinutes = 60
)
. "$PSScriptRoot/env.ps1"
$out = Join-Path $Root 'build/determinism'
New-Item -ItemType Directory -Force $out | Out-Null
$summary = [ordered]@{}
$python = if ($env:GF_PYTHON) { $env:GF_PYTHON } else { 'python' }
$ninja = Join-Path (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $env:GF_CMAKE))) 'Ninja/ninja.exe'

function Read-Result([string]$name, [string]$text) {
    Set-Content -Path (Join-Path $out "$name.txt") -Value $text -Encoding utf8
    $last = ($text -split "`r?`n" | Where-Object { $_ -match 'DETERMINISM RESULT' } | Select-Object -Last 1)
    $script:summary[$name] = if ($last) { $last -replace '.*DETERMINISM RESULT ', '' } else { 'failed: no result' }
    $text -split "`r?`n" | Where-Object { $_ -match 'DETERMINISM (platform|guy data|replays|replay .*DIFFERS|heavy|seconds|RESULT)' } | ForEach-Object { Write-Host "  $($_ -replace '.*DETERMINISM ', '')" }
}
function Export-Game([string]$preset, [string]$file, [string]$mode = '--export-release') {
    # The test scene starts the exported game.
    $project = Join-Path $Root 'project.godot'
    $original = [IO.File]::ReadAllText($project)
    try {
        [IO.File]::WriteAllText($project, ($original -replace 'run/main_scene="[^"]*"', 'run/main_scene="res://tests/determinism.tscn"'))
        New-Item -ItemType Directory -Force (Split-Path -Parent $file) | Out-Null
        Remove-Item $file -ErrorAction SilentlyContinue
        & $env:GF_GODOT --headless --path $Root $mode $preset $file 2>&1 | Out-File -Encoding utf8 (Join-Path $out "export-$preset.log")
        if (-not (Test-Path $file)) { throw "exporting $preset failed (see build/determinism/export-$preset.log)" }
    } finally { [IO.File]::WriteAllText($project, $original) }
}

if ('windows' -in $Targets) {
    Write-Host '== Windows'
    if (-not $SkipBuild) { & "$PSScriptRoot/build.ps1" | Out-Null }
    Push-Location $Root
    & $env:GF_GODOT --headless --path . --import | Out-Null
    $text = & $env:GF_GODOT --headless --path . res://tests/determinism.tscn 2>&1 | Out-String
    Pop-Location
    Read-Result 'windows' $text
}

$browsers = @{
    chrome = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe")
    edge   = @("${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") +
             @(Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft\EdgeCore\*\msedge.exe" -ErrorAction SilentlyContinue | Sort-Object { [version]$_.Directory.Name } -Descending | ForEach-Object FullName)
    firefox = @("$env:ProgramFiles\Mozilla Firefox\firefox.exe", "${env:ProgramFiles(x86)}\Mozilla Firefox\firefox.exe")
}
$web = @($Targets | Where-Object { $browsers.ContainsKey($_) })
if ($web.Count) {
    Write-Host '== Web build'
    if (-not $SkipBuild) {
        if (-not $env:GF_EMSDK) { throw 'GF_EMSDK is not set (the emsdk folder).' }
        $env:EMSDK_QUIET = '1'; . (Join-Path $env:GF_EMSDK 'emsdk_env.ps1') 2>&1 | Out-Null
        $toolchain = Join-Path $env:GF_EMSDK 'upstream/emscripten/cmake/Modules/Platform/Emscripten.cmake'
        Invoke-Checked 'web configure' { & $env:GF_CMAKE -S "$Root/extension" -B "$Root/build/web" -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=$toolchain" "-DGODOT_CPP=$env:GF_GODOT_CPP" -DGODOTCPP_TARGET=template_release | Out-Null }
        Invoke-Checked 'web build' { & $env:GF_CMAKE --build "$Root/build/web" --target guyfights | Out-Null }
    }
    Export-Game 'Web' "$Root/build/export/web/index.html"
    foreach ($name in $web) {
        $browser = $browsers[$name] | Where-Object { Test-Path $_ } | Select-Object -First 1
        Write-Host "== $name"
        if (-not $browser) { $summary[$name] = 'failed: browser not installed'; continue }
        $result = Join-Path $out "$name-result.txt"; Remove-Item $result -ErrorAction SilentlyContinue
        $port = @{ chrome = 8871; edge = 8872; firefox = 8873 }[$name]
        $server = Start-Process $python -ArgumentList "`"$PSScriptRoot/serve_web.py`" `"$Root/build/export/web`" $port `"$result`"" -PassThru -WindowStyle Hidden
        $profile = Join-Path ([IO.Path]::GetTempPath()) "gf-determinism-$name"
        Remove-Item $profile -Recurse -Force -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Force $profile | Out-Null
        $arguments = if ($name -eq 'firefox') { "-headless -no-remote -profile `"$profile`" http://127.0.0.1:$port/index.html" } else { "--headless=new --no-first-run --no-default-browser-check --disable-extensions --user-data-dir=`"$profile`" --use-angle=swiftshader --enable-unsafe-swiftshader --autoplay-policy=no-user-gesture-required --disable-background-timer-throttling --disable-renderer-backgrounding --remote-debugging-port=0 http://127.0.0.1:$port/index.html" }
        $run = Start-Process $browser -PassThru -ArgumentList $arguments
        $until = (Get-Date).AddMinutes($TimeoutMinutes)
        while (-not (Test-Path $result) -and (Get-Date) -lt $until -and -not $run.HasExited) { Start-Sleep -Seconds 2 }
        Start-Sleep -Seconds 1
        if (-not $run.HasExited) { Stop-Process -Id $run.Id -Force -ErrorAction SilentlyContinue | Out-Null }
        Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue
        $text = if (Test-Path $result) { Get-Content $result -Raw } else { 'no result' }
        Read-Result $name $text
    }
}

if ('android' -in $Targets) {
    Write-Host '== Android (arm64)'
    $sdk = if ($env:GF_ANDROID_SDK) { $env:GF_ANDROID_SDK } else { "$env:LOCALAPPDATA\Android\Sdk" }
    $adb = Join-Path $sdk 'platform-tools/adb.exe'
    $serial = if ($AndroidDevice) { $AndroidDevice } else { (& $adb devices | Select-String "`tdevice$" | Select-Object -First 1) -replace "`t.*", '' }
    if (-not $serial) { $summary['android'] = 'failed: no device or emulator (see "adb devices")' }
    else {
        if (-not $SkipBuild) {
            if (-not $env:GF_ANDROID_NDK) { throw 'GF_ANDROID_NDK is not set (the NDK folder).' }
            Invoke-Checked 'android configure' { & $env:GF_CMAKE -S "$Root/extension" -B "$Root/build/android_arm64" -G Ninja "-DCMAKE_MAKE_PROGRAM=$ninja" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_TOOLCHAIN_FILE=$env:GF_ANDROID_NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 "-DGODOT_CPP=$env:GF_GODOT_CPP" -DGODOTCPP_TARGET=template_release | Out-Null }
            Invoke-Checked 'android build' { & $env:GF_CMAKE --build "$Root/build/android_arm64" --target guyfights | Out-Null }
        }
        $apk = "$Root/build/export/android/determinism.apk"
        Export-Game 'Android' $apk '--export-debug'
        $package = 'org.guyfights.determinism'
        # Godot stops the adb server when an export ends; give the device a moment to be found again.
        $ErrorActionPreference = 'Continue'
        & $adb start-server 2>&1 | Out-Null
        $found = $false
        foreach ($try in 1..60) { if ((& $adb devices) -match [regex]::Escape($serial) + "`tdevice") { $found = $true; break }; Start-Sleep -Seconds 2 }
        if (-not $found) { throw "the device $serial did not come back" }
        & $adb -s $serial uninstall $package 2>&1 | Out-Null
        Invoke-Checked 'install' { & $adb -s $serial install -r $apk | Out-Null }
        & $adb -s $serial logcat -c
        & $adb -s $serial shell input keyevent KEYCODE_WAKEUP | Out-Null
        Invoke-Checked 'start' { & $adb -s $serial shell am start -n "$package/com.godot.game.GodotAppLauncher" | Out-Null }
        $until = (Get-Date).AddMinutes($TimeoutMinutes)
        do { Start-Sleep -Seconds 5; $log = & $adb -s $serial logcat -d -s godot:* | Out-String } while ($log -notmatch 'DETERMINISM RESULT' -and (Get-Date) -lt $until)
        $abi = (& $adb -s $serial shell getprop ro.product.cpu.abi).Trim()
        $bridge = (& $adb -s $serial shell getprop ro.dalvik.vm.native.bridge).Trim()
        Write-Host "  device $serial, processor $abi, ARM translation: $bridge"
        Read-Result 'android' (($log -split "`r?`n" | Where-Object { $_ -match 'DETERMINISM' }) -join "`n")
        & $adb -s $serial uninstall $package 2>&1 | Out-Null
    }
}

Write-Host ''
Write-Host 'Determinism summary'
$failed = $false
foreach ($key in $summary.Keys) { Write-Host ("  {0,-8} {1}" -f $key, $summary[$key]); if ($summary[$key] -ne 'passed') { $failed = $true } }
if ($failed -or $summary.Count -eq 0) { throw 'The platforms do not all match the reference.' }
Write-Host 'Every platform matches the reference.'
