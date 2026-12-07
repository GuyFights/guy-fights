# Making your own version

Development of Guy Fights ended with 1.0.0. You are welcome to fork it and carry on: change the balance, add Guys, build new modes, port it somewhere else. Issues and pull requests on the original repository may not be answered, so your fork is the place to continue.

## Before you publish anything

- **The code is MIT.** Keep the LICENSE file and its notice in your copy.
- **The assets are not.** The Guys, their pictures and sounds are from spenntf2's TikTok series; other files belong to other owners (see [ASSETS_AND_CREDITS.md](ASSETS_AND_CREDITS.md) and [ASSETS_PROVENANCE.md](ASSETS_PROVENANCE.md)). The MIT license gives you no rights to them. If you publish a version, credit spenntf2, do not present it as official, and replace anything you have no permission to use. Safest: keep the code and replace the art and sound with your own.
- **Change the name** if your version differs much, so players can tell it apart from the original.
- **Use your own name in `project.godot`** (`config/name`): Godot keeps the saves in a folder of that name, so your version does not share save files with this one.

## Start

1. Fork or download this repository.
2. Follow [BUILDING.md](BUILDING.md) until `tools\test.ps1` passes.
3. Make a change, run the tests again, play it with `& $env:GF_GODOT --path .`.

## Where things are

| You want to | Look in |
|---|---|
| change a Guy's numbers (health, damage, speed, cooldowns) | `sim/Shared/Guys/Roster.hpp` (Classic) and `sim/Shared/Guys/Balance.hpp` (Balanced) |
| change how a Guy behaves | his controller in `sim/Shared/Guys/` (for example `Added.cpp` for RC Car, Weather, Mouse and Jackhammer Guy) |
| add a Guy without touching C++ | a mod: Settings > Advanced > Create & Import Guys (Create Guy, and the Guy Guide beside it). Mods are zip files with a `mod.json`, pictures and sounds; they need no code |
| add a Guy in C++ | a new entry in `sim/Shared/Guys/Roster.hpp` and the `Guy` enum, a controller, pictures in `assets/Guys/<Name>/`, then its Guypedia text in `sim/Assets/UI/GuyCatalog.hpp` |
| change Challenges | `sim/Assets/Challenges/` (data) and `sim/Shared/Challenges/` (rules) |
| change Areas | `sim/Assets/Areas/` (data) and `sim/Shared/Areas/` (rules) |
| change a screen | `menus/screens/<screen>.gd`; drawing helpers in `menus/kit.gd` |
| add a setting | the table in `sim/Shared/Settings/SettingsTable.hpp`, its description in `SettingDescriptions.hpp`, then act on it in `menus/app.gd` (`apply_preferences`) or where it applies |
| translate | `assets/Localization/<language>.json`: English text is the key |

The simulation (`sim/`) runs at a fixed 120 ticks per second with its own math functions, so the same inputs give the same fight on every platform. Keep it that way: no `std::sin`, `std::pow` and the like in `sim/` (use `sim/Shared/Math/Deterministic.hpp`), no reading the clock, no unordered containers in anything that changes the fight.

## When you change the rules on purpose

The tests replay 410 recorded fights and compare the game's state after every tick. A rule change makes some of them differ: that is the tests doing their job. Once you are sure the new behaviour is what you want:

```powershell
& $env:GF_GODOT --headless --path . --script res://tools/rerecord.gd
git diff --stat tests/reference
tools\determinism.ps1 -Targets windows,chrome,edge,firefox
```

`rerecord.gd` accepts this build's results as the new reference (each recorded fight keeps its scenario and inputs; only the expected results are recorded again) and lists the files it changed. Then `determinism.ps1` checks that the web build agrees with the new reference. If only the fights you meant to change are listed, commit them.

## Optional Guy packs

Guys 41 to 43 are kept for a Guy pack: a folder of data (no code) in `Mods/` beside the game, or the folder named in the `GUY_FIGHTS_PACKS` environment variable. A pack fills those three slots from its `mod.json` (`"guys"`, each with a `"slot"`), and can add a theme, music, a font, credits, changelog lines, translations, an achievement and a hidden encounter (`"pack"` section). Without a pack the slots stay hidden. The test pack in `tests/reference/pack/mod.json` and `tests/test_pack.gd` shows every field; `extension/Mods.cpp` and `sim/Shared/Guys/PackSlots.hpp` read them.

## Publishing your build

- **Windows:** export (see BUILDING.md) and zip `GuyFights.exe`, `GuyFights.pck` and `guyfights.dll` together.
- **Web:** export the `Web Game` preset and upload the folder to any static host (GitHub Pages, itch.io, Netlify, Cloudflare Pages). It needs no special headers.
- Run `tools\determinism.ps1` before every release.
