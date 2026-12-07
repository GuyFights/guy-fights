# Guy Fights

Guy Fights is a fan game inspired by spenntf2's TikTok series. It is not affiliated with or endorsed by spenntf2.

**Development has ended with 1.0.0. The code is open. Fork it and make your own version; issues and pull requests may not be answered**

Downloads are on the [1.0.0 release](https://github.com/GuyFights/guy-fights/releases/tag/v1.0.0). Windows, Linux and macOS each have an installer and a portable version (nothing to install: unpack it and run it).

| Platform | Installer | Portable |
|---|---|---|
| Windows 10/11, 64-bit | `GuyFights-1.0.0-Windows-x64-Setup.exe` (no administrator rights needed; installs to `%LOCALAPPDATA%\Programs\Guy Fights`) | `GuyFights-1.0.0-Windows-x64.zip`: unzip it and run `GuyFights.exe` |
| Linux x86_64 | `GuyFights-1.0.0-Linux-x86_64.deb` (Ubuntu, Debian and similar; installs to `/opt/guy-fights`, starts with `guy-fights`) | `GuyFights-1.0.0-Linux-x86_64.tar.gz`: unpack it and run `GuyFights.x86_64` |
| macOS 11+, Apple silicon and Intel | `GuyFights-1.0.0-macOS.dmg`: drag Guy Fights to Applications | `GuyFights-1.0.0-macOS.zip` |
| Android 7+ | `GuyFights-1.0.0-Android.apk`: open it on your phone and allow your browser to install apps when Android asks | |
| iPhone and iPad | `GuyFights-1.0.0-iOS-unsigned.ipa`: unsigned, so install it with a sideloading tool such as AltStore or Sideloadly and your own Apple ID (which re-signs it every 7 days) | |
| Browser | [Play in the browser](https://guyfights.github.io/guy-fights/) | |

Nothing is code-signed: Windows may warn (choose More info, then Run anyway), and on macOS open the game the first time with right-click > Open.

**Deltarune Pack (optional):** `GuyFights-1.0.0-Deltarune-Pack.zip` brings back the three hidden party Guys for the Windows and Linux versions. It is unofficial fan content: DELTARUNE belongs to Toby Fox, and the pack is not part of this open-source release and not covered by its license. Install steps are in its README.

Pick Guys, put them in an arena and watch them fight, or play them yourself: Fights with up to four players on keyboard, mouse, controllers or touch, the Challenges, and waves of Henchmen. The game works offline and makes no network requests (see [Docs/ONLINE_REMOVED.md](Docs/ONLINE_REMOVED.md)).

## What is in this repository

| Folder | Contents |
|---|---|
| `sim/` | the simulation: every Guy, the rules, Areas, Challenges, Henchmen, save formats. Plain C++20, no engine code |
| `extension/` | the Godot extension (GDExtension) that connects the simulation to the game |
| `menus/` | the game's screens, in GDScript (`menus/menus.tscn` is the main scene) |
| `assets/` | pictures, sounds, fonts and translations (**not** covered by the code license) |
| `tests/` | the tests, and `tests/reference/`: 410 recorded fights every build must reproduce exactly |
| `viewer/` | a debug viewer for recorded fights |
| `tools/` | build, test and cross-platform check scripts |
| `Docs/` | how it is built and how to make your own version |

## Documents

- [BUILDING](Docs/BUILDING.md): build and export the game yourself
- [MAKING_YOUR_OWN_VERSION](Docs/MAKING_YOUR_OWN_VERSION.md): fork it, add Guys, change rules, publish your own build
- [ARCHITECTURE](Docs/ARCHITECTURE.md): how the code is laid out
- [ASSETS_AND_CREDITS](Docs/ASSETS_AND_CREDITS.md), [ASSETS_PROVENANCE](Docs/ASSETS_PROVENANCE.md), [THIRD_PARTY_LICENSES](Docs/THIRD_PARTY_LICENSES.md)
- [ONLINE_REMOVED](Docs/ONLINE_REMOVED.md): what the online features were and what happened to them
- [GODOT_DECISION](Docs/GODOT_DECISION.md) and [STAGE1_RESULTS](Docs/STAGE1_RESULTS.md): why Godot, and the proof that fights match on every platform
- [CHANGELOG](CHANGELOG.md)

## License

The code is under the [MIT License](LICENSE). The art, sound, music, video, fonts and characters are not: they belong to spenntf2 and their other owners and are included only so the game can run. If you publish your own version, read [Docs/ASSETS_AND_CREDITS.md](Docs/ASSETS_AND_CREDITS.md) first.
