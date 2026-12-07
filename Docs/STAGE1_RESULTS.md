# Stage 1 results (2026-11-30)

Godot 4.7.2, godot-cpp 10.0.0, MSVC 19.51, Windows 11, Ryzen 7 1700, RTX 4060. The C++/SDL3 game was only read.

## Same fights as the C++ game (Windows x64)

| Check | Result |
|---|---|
| Replays | 410 of 410 identical; 1 443 060 of 1 443 060 ticks give the C++ state hash; no differences |
| Smoke run | `4259796326460890054` |
| Hash sweep, run inside Godot | `11903316527803304854`, every group line equal |
| Challenge bot harness, inside Godot | 1920 runs (12 Challenges, 4 tiers, 4 bot levels, 10 seeds): report, per-run table and summary byte for byte equal |
| Computer player balance (`ai_sim`, pairs of Guys and level pairs) and Henchmen survival (`henchmen_sim`, both modes) | output byte for byte equal |
| Guy data, mods, player files | Guy list with values and variants equal; the sample mods register the same 5 Guys; progress save, settings record, achievements and stats are read and written to the same text |
| C++ tests of the simulation | 53 of 53 pass in this project |
| Godot tests | 438 checks, 0 failed; the whole `tools/test.ps1` took 166 s with the extension already built |

Replays: every Guy against three others (147), Balanced rules (49), a player's inputs with every Guy (49), 8-Guy fights (10), every Challenge on every tier with the bot (48) and with player inputs (12), every built-in Area at two sizes (16), terrain (15), timer, % mode, teams, relay, size, speed, computer and player rules (44), Henchmen (8), heavy fights (3), variants (2), the three pack Guys and the cactus (3), mods (4).

The replays prove this build of the same sources behaves like the C++ build. They do not prove either is bug-free.

**Android and web do not reproduce all Windows fights** (different math library). See `GODOT_DECISION.md`.

## Performance

The heaviest fight (40 Guys) in the debug viewer at 1280 x 800, two ticks per frame, 3000 ticks, medians of 3 runs. SDL3 figures are the "after" column of the optimization baseline.

| Largest fight | SDL3 game | Godot viewer |
|---|---|---|
| Simulation per frame: average / 99th percentile (ms) | 0.33 / 1.9 | 0.35 / 1.9 |
| Whole frame: average / 99th percentile (ms) | 10.3 / 14.3 (uncapped) | 10.06 / 10.3, **held at the 100 Hz screen rate**, so not a measure of speed |
| Processor work per frame: average / 99th / worst 1% / worst (ms) | not measured | 1.3 / 3.4 / 23 / 190 (script drawing, renderer and simulation; graphics card time not included) |
| Memory: private / working set (MB) | 697 / 510 | 291 / 200 |
| Two-Guy fight: private / working set (MB) | 231 / 124 | 235 / 183 |
| Graphics memory, largest / two Guys (MB) | 878 / 256 (Windows counter) | 69 / 35 (Godot's counter; **not the same measure**) |

Not like for like: the viewer draws Guys, projectiles, zones and health only (no interface, effects or sound). Its worst frames are at the start, where pictures are loaded on the spot; stage 2 needs loading ahead. No slow laptop was measured.

## What was ported

The whole simulation and its data (reused source): 120 Hz sim, collision, projectiles, effects and status effects, every Guy including the three pack slots and variants, Areas and terrain, Challenges with tiers and tuning data, Henchmen, computer players, random numbers, mods, the portable progress save, achievements, statistics, the settings table, translations (data), the idle-fight and menu-background rules, the WIP list (`Assets/UI/GuyCatalog.hpp`). Guitar Guy keeps the same exclusions because the code is the same. New: the replay format (the C++ game had none), the Godot link, the viewer, tests.

## Remaining for stage 2

- Menus and every screen, in-fight interface, effects, sound and music (`GuyFight.step()` already returns the sound names), controls (device bindings to inputs: `Input/PlayerInput.hpp` is copied), settings.
- **Player files kept by the menus** (`native-ui-state-v1.txt`, `bindings-v1.txt`, `skins-v1.txt`, the fight and Henchmen setups, saved Areas and others): their readers live in the SDL3 interface code and are **not ported**. Existing saves do not fully load until they are, with round-trip tests.
- Accounts: the protocol is copied; a network transport is needed.
- Videos, fonts, the hidden Guys' unlock, the loading screen.
- Export setups (a project icon, signing, Emscripten 4.0.20 for web, C++ exceptions on web) and the cross-platform math decision.
- Before publishing the repository: move the data and translations of the three hidden fan-content Guys out of `sim/` (done for 1.0.0: they became an optional data pack, see `Docs/ARCHITECTURE.md`); choose a licence; no art may be added without permission.

## Found in the C++ game

No difference or crash came up that needed a rule change. No code review for bugs was done. Two things to know:

1. **Results depend on the platform's math library** (measured on web and Android; the SDL3 game would do the same there).
2. `Shared/AI/ComputerAIPlan.cpp` sorts with `std::sort` by distance and urgency (lines 48, 63, 82). Equal values may come out in another order with another compiler. Not seen to differ; Windows is not affected.
