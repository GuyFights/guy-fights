# Building Guy Fights

Everything here is free. The commands are for Windows (PowerShell); the simulation itself is plain C++20 and the scripts are short, so other systems need only small changes.

## What you need

- Windows 10 or 11, x64
- Visual Studio 2022 or newer with "Desktop development with C++" (it brings CMake). Build Tools alone is enough.
- Python 3 (godot-cpp's build uses it; `tools/determinism.ps1` serves the web build with it)
- [Godot 4.7.2](https://godotengine.org/download/archive/4.7.2-stable/), the console executable
- [godot-cpp 10.0.0-stable](https://github.com/godotengine/godot-cpp/releases/tag/10.0.0-stable), unpacked anywhere
- For the web build also: Godot's 4.7.2 export templates (Editor > Manage Export Templates) and [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) (emsdk)

Tell the scripts where these are in `local/env.ps1` (that folder is ignored by git):

```powershell
$env:GF_GODOT = 'C:\Tools\Godot_v4.7.2-stable_win64_console.exe'
$env:GF_GODOT_CPP = 'C:\Tools\godot-cpp-10.0.0-stable'
$env:GF_EMSDK = 'C:\Tools\emsdk'          # web only
$env:GF_PYTHON = 'python'                  # optional
```

## Build and run

```powershell
tools\build.ps1                 # the extension (bin\guyfights.dll) and the C++ tests
& $env:GF_GODOT --path .        # run the game
tools\test.ps1                  # build, the C++ tests and every Godot test, headless
```

Open the folder in the Godot editor to change screens; the extension must be built first.

## Export

```powershell
. tools\env.ps1
& $env:GF_GODOT --headless --path . --export-release Windows build/export/windows/GuyFights.exe
& $env:GF_GODOT --headless --path . --export-release "Web Game" build/export/web-game/index.html
```

The Windows export is `GuyFights.exe`, `GuyFights.pck` and `guyfights.dll`; keep them together.

The web export needs `bin/guyfights.web.wasm`, built with Emscripten. `tools\determinism.ps1 -Targets chrome` builds it (and then checks it). The web build uses no threads, so it needs no special server headers and works on GitHub Pages or any static host.

The `Web` and `Android` presets are the cross-platform test builds, not the game.

### Android

Build `bin/libguyfights.android.arm64-v8a.so` and `bin/libguyfights.android.x86_64.so` with the Android NDK r28b (the CMake commands are in `tools\determinism.ps1`; use `-DANDROID_ABI=x86_64` for the second), then export the `Android Game` preset. Godot needs a Java JDK and the Android SDK (Editor Settings > Export > Android). The APK is signed with your own release key, given through environment variables so it never lands in the repository:

```powershell
keytool -genkeypair -keystore local\android-release.keystore -storetype PKCS12 -alias mykey -keyalg RSA -keysize 4096 -validity 36500 -dname "CN=My Guy Fights"
$env:GODOT_ANDROID_KEYSTORE_RELEASE_PATH = "$PWD\local\android-release.keystore"
$env:GODOT_ANDROID_KEYSTORE_RELEASE_USER = 'mykey'
$env:GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD = '<your keystore password>'
& $env:GF_GODOT --headless --path . --export-release "Android Game" build/export/android-game/GuyFights.apk
```

Change `package/unique_name` in the preset for your own version: Android will not install it over the original otherwise.

### Linux, macOS and iOS

These are built on GitHub's free build machines by [`.github/workflows/platforms.yml`](../.github/workflows/platforms.yml): in your fork, open Actions > Platform builds > Run workflow. It builds the extension, runs the C++ and Godot tests on Linux and macOS, exports the game and uploads `GuyFights-1.0.0-Linux-x86_64.tar.gz`, `GuyFights-1.0.0-macOS.zip` (ad-hoc signed, not notarized) and `GuyFights-1.0.0-iOS-unsigned.ipa`, plus the installers `GuyFights-1.0.0-Linux-x86_64.deb` and `GuyFights-1.0.0-macOS.dmg`. When the `release_tag` input names a release (it may be a draft) that holds `GuyFights-1.0.0-Windows-x64.zip`, a Windows job also builds `GuyFights-1.0.0-Windows-x64-Setup.exe` from that zip with Inno Setup ([`tools/release/GuyFights.iss`](../tools/release/GuyFights.iss)) and checks that it installs and uninstalls. Leave `release_tag` empty to skip it. The same steps work on a Linux machine or a Mac with Xcode; on Windows, `ISCC /DSource=<unzipped folder> tools\release\GuyFights.iss` builds the installer by hand (Inno Setup 6 is free).

## Check that fights still match on every platform

```powershell
tools\determinism.ps1 -Targets windows,chrome,edge,firefox
```

It builds the extension for Windows and the web, then plays all 410 recorded fights in `tests/reference` on Windows and in each browser, and compares every result. All must be identical. Run it after any change under `sim/`. If you change the rules on purpose, the old recordings will differ: see [MAKING_YOUR_OWN_VERSION.md](MAKING_YOUR_OWN_VERSION.md).

Android also works (`-Targets android`, with the Android NDK r28b in `GF_ANDROID_NDK` and a phone or emulator in `adb devices`). On Linux and macOS the workflow above replays all 410 fights as part of the Godot tests.

## Other options

- `--profile=<folder>` (or `GF_PROFILE`): use another save folder
- `--screen=<name> --shot=<png> [--shot-frames=<n>]`: open one screen and save a picture of it
- `res://viewer/viewer.tscn -- --replay=<name>`: watch a recorded fight
- `tools\check_saves.ps1`: load and rewrite a copy of a save folder, to check old saves still load
