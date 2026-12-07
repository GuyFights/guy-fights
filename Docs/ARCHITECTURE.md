# Architecture

Guy Fights 1.0.0 is a Godot 4.7.2 game whose fights are decided by C++ code.

```
assets/  pictures, sounds, fonts, translations
   |
menus/   GDScript: every screen, drawing, input, audio playback   <-- Godot
   |
extension/  GDExtension classes (GuyFight, GuyProfile, GuyMods, ...)
   |
sim/     the simulation: plain C++20, no engine, no window, no clock
```

## sim/: the simulation

Everything that decides a fight or a save file: the Guys (`Shared/Guys`), physics and collisions, projectiles and effects, Areas and terrain, Challenges, Henchmen, computer players, achievements and stats, mods, the settings table, translations as data, and the save formats.

- It runs at a fixed **120 ticks per second**. A fight is a pure function of its starting scenario and the inputs of each tick.
- It uses its own math (`Shared/Math`, partly from musl) instead of the platform's, so the result is the same to the last bit on Windows, in every browser and on Android. `tools/determinism.ps1` checks this.
- `sim/` began as the simulation of the C++/SDL3 version of the game and is now the only copy; that version was retired before 1.0.0. `sim/CMakeLists.txt` builds it as static libraries (`guy_core`, `guy_math`, `guy_data`).
- `sim/Tests` holds the C++ tests (run by `tools/test.ps1` through CTest).

## extension/: the link to Godot

A GDExtension (`bin/guyfights.dll`, `bin/guyfights.web.wasm`) that exposes the simulation to GDScript:

| Class | Does |
|---|---|
| `GuyFight` | one fight: start a scenario, Simulation, Fight, Challenge or Henchmen run; step it; give inputs; read snapshots for drawing |
| `GuyProfile` | the player's settings, picks, bindings, progress; reads and writes the save files |
| `GuyData` | read-only game data for the menus: Guys, settings table, themes, Guypedia |
| `GuyMods`, `GuyExtras`, `GuyCreator`, `GuySkins` | mods and Guy packs, custom themes and the Guy list, the layout and Guy creators, skins |
| `GuyStats`, `GuyMusic`, `GuyInput` | statistics and achievements, the Music Player's library, turning keys and controllers into fight inputs |
| `GuyChallenges`, `GuyFightSetup`, `GuyJoin` | the Challenges list and records, setting up a Fight or Henchmen run, players joining |
| `GuyFiles`, `GuyVideo`, `GuyFfmpeg` | save folder checks, the hidden video, and importing music from a video with a local ffmpeg (never downloaded) |

`extension/Replay.hpp` is the recorded-fight format used by the tests.

## menus/: the game

GDScript, drawn by hand on a 1280 x 800 canvas that is scaled to the window.

- `app.gd`: the main node. Screen stack (`go`, `back`, `reset_to`), input routing, popups, settings that apply everywhere (`apply_preferences`), saving, music.
- `kit.gd`: drawing helpers (text, buttons, panels, pictures loaded in the background) and keyboard and controller focus.
- `screens/`: one file per screen (title, main, Simulation home, picker, battle, settings, Guypedia, Challenges, Mods, Music Player and others).
- `arena.gd`, `battle.gd`: the fight screen. The simulation decides; these only draw the snapshot.
- `shortcuts.gd`, `touch.gd`, `join.gd`, `keys.gd`: keyboard shortcuts, touch controls, joining a Fight, key names.

## Saves

Saves live in Godot's user folder (`%APPDATA%\Godot\app_userdata\Guy Fights\preferences` on Windows; IndexedDB in the browser). They use the same formats as the earlier versions, so old saves load. Files the game no longer uses (the account files of 0.7.x) are left untouched and not read.

## Optional Guy pack

Slots 41 to 43 of the roster are reserved for a Guy pack: data only, no code (`sim/Shared/Guys/PackSlots.hpp`, `extension/Mods.cpp`). The game looks for packs in `Mods/` beside the executable, or in the folder named by `GUY_FIGHTS_PACKS`. Without one, those slots stay hidden and nothing about them is shown. See [MAKING_YOUR_OWN_VERSION.md](MAKING_YOUR_OWN_VERSION.md).

## Tests

| Command | Checks |
|---|---|
| `ctest` (via `tools/test.ps1`) | the simulation's own C++ tests |
| `tests/run_tests.gd` | Guy data, save files, the balance tools' output and the 410 recorded fights, tick by tick |
| `tests/menu_tests.gd` | every screen, driven like a player: about 1400 checks |
| `tools/determinism.ps1` | the recorded fights on Windows, Chrome, Edge, Firefox (and Android) |

The tests install a neutral test pack (`tests/test_pack.gd`) so the pack slots are covered without any pack art.
