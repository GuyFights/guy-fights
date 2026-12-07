# Godot port: how the simulation is brought over

**Decision (2026-11-30): approach A.** The C++ simulation is reused, unchanged, as a Godot extension (GDExtension, godot-cpp). Godot does drawing, input, audio and menus.

Godot **4.7.2** (stable, 18 August 2026), godot-cpp **10.0.0-stable** with the 4.7 API.

## What has to match for the same state hash

| Subject | In the C++ game |
|---|---|
| Numbers | `double` everywhere that decides a fight; `float` only in the navigation maps of the computer players. Godot's `Vector2` is single precision, so it cannot hold simulation state |
| State hash | FNV-1a over 64-bit words, field by field (`Simulation::stateHash`); doubles as `llround(value * 1000000)`; unsigned 64-bit wrap-around |
| Time | fixed 1/120 s ticks |
| Random numbers | an own 64-bit linear congruential generator; several separate streams (fight, drawing only, computer players, smart players) |
| Math library | stage 1: the Microsoft C runtime; **now the shared functions below** |
| Order | ordered containers (`std::map`, `std::set`), `std::sort` and `std::stable_sort`; the order fighters and projectiles are processed in |
| Replay format | **the C++ game has none.** `reference/Replay.hpp` defines one ("GFRP": setup, and per tick the inputs bit for bit and the state hash) |

## The spikes

A: the C++ sources compiled into an extension. B: a GDScript rewrite of what one fight needs (two test Guys: projectile and contact attacks, one of them player-controlled in two replays).

Test PC: Ryzen 7 1700, Windows 11, headless Godot 4.7.2.

### Hash match, frame by frame

| | Windows x64 |
|---|---|
| A, eight replays | 121 336 of 121 336 ticks identical |
| A, heaviest fight (40 Guys, 9000 ticks) | final hash identical to plain C++ (`15004629042138459485`) |
| B, five two-Guy replays | 112 178 of 112 178 ticks identical (after one transcription mistake was found with a value-by-value dump and fixed) |
| B, other Guys and the heaviest fight | not written |

B's match does not carry over to the rest of the game. Godot 4.7.2's own math functions differ from the C++ build on identical inputs (200 000 samples each): `sin` 7836, `cos` 7808, `atan2` 264, `exp` 996, `pow` 159 results differ; `expm1` does not exist (`exp(x) - 1` differs in 9389). The two-Guy fights use trigonometry only when a fight starts. A rewrite would need the Microsoft math results reproduced in script, or a native extension for math, which brings back the extension it was meant to avoid.

### Speed (milliseconds per tick; a 60 Hz frame holds two ticks)

| Fight | Plain C++ | A | B |
|---|---|---|---|
| Two test Guys, player-controlled | | 0.0041 to 0.0045 (max 0.34) | 0.156 to 0.195 (99th percentile 3.7 to 4.9, max 10.8 to 20.9) |
| Two test Guys, simulation | | 0.0036 to 0.0060 (max 0.23) | 0.046 to 0.059 (99th percentile about 0.5) |
| Heaviest fight: average | 0.154 | 0.135 to 0.145 | estimate 1.6 to 6 |
| Heaviest fight: 99th percentile | 1.10 | 0.92 to 0.97 | estimate 11 to 40 |
| Heaviest fight: worst | 1.95 | 1.6 to 2.2 | not estimated |

B is 12 to 45 times slower on the same fights; the heavy-fight figures for B apply that ratio to A and were **not measured**. Slow laptop (**estimate**, no laptop was measured; 2 to 3 times this PC's single-core time): A heavy fight about 0.7 to 0.9 ms per frame on average and 4 to 6 ms at the 99th percentile; B would not hold 60 frames per second in large fights.

## Exports

All three were built with A; web and Android were also run.

| | Windows x64 | Android | Web |
|---|---|---|---|
| Extension builds | yes (MSVC 19.51, CMake) | yes, arm64-v8a and x86_64 (NDK r28b, CMake and Ninja, API 24) | yes, single-threaded side module (Emscripten 4.0.11) |
| Runs | yes | yes, x86_64 emulator (Android 17 image). **arm64 not run** | yes, in a Chromium browser from localhost |
| Same hashes as Windows C++ | **yes, all** | **no** | **no** |
| Needs | nothing special | Android SDK, Java, a signing key for releases | export option "Extensions Support"; threads off needs no special server headers |

Web needed three settings of our own: godot-cpp's `cmake/emsdkHack.cmake` for the target, and every object built with `-sSIDE_MODULE=1 -sSUPPORT_LONGJMP=wasm -fvisibility=hidden` (without hidden visibility the module crashed at start with "function signature mismatch"). The official 4.7.2 web template reports Emscripten **4.0.20**; the spike ran when built with 4.0.11, but release builds should use 4.0.20.

C++ exceptions are not caught in the web module as built (an error would stop the game instead of being handled). To settle before a web release.

CMake support in godot-cpp is maintained but secondary to SCons. It works here and reuses the game's existing build files.

Sources (read 2026-11-30): [Godot 4.7.2 release](https://github.com/godotengine/godot/releases/tag/4.7.2-stable), [godot-cpp 10.0.0](https://github.com/godotengine/godot-cpp/releases/tag/10.0.0-stable), [Exporting for the Web](https://docs.godotengine.org/en/stable/tutorials/export/exporting_for_web.html) ("GDExtensions still need to be specifically compiled for the web platform to work"), [CMake for godot-cpp](https://docs.godotengine.org/en/stable/tutorials/scripting/cpp/build_system/cmake.html).

## One math for every platform (decided 2026-11-30, done)

Stage 1 found that Android and web did not reproduce Windows fights. Friends-only lobbies, spectating and shared replays (planned for 1.1.0) need identical fights, so **the simulation ships its own math and is compiled to the exact same arithmetic everywhere**, in the C++ game as well (tag `cpp-reference-v2`).

### Causes, each tested on its own

All 410 recorded fights, replayed by a native test program on each target; a "differs" count is fights with any tick whose state hash is not the Windows one. Android ARM is the x86_64 emulator running the arm64 code through Android's ARM translation, **not a physical ARM processor**.

| Variant | Web | Android x86_64 | Android arm64 |
|---|---|---|---|
| Old sim: platform math, compiler's default contraction | 44 | 44 | **147** |
| Old sim, contraction off | 44 | 44 | 44 |
| Shared math, contraction **on** | 0 | 0 | **158** |
| Shared math, contraction off, old order and sorting | 0 | 0 | 0 |
| Final | 0 | 0 | 0 |

| Suspect | Verdict | First difference found by tracing every math call |
|---|---|---|
| (a) Fused multiply-add (contraction) | **cause, ARM only** | `heavy-40`, tick 471: an input already differs by one unit in the last place before `hypot` (`PreparationMath.hpp:10`: 194.75677398233972 against ...984); no library result differs. Same pattern in the drunk walk (`Simulation.cpp:55`, `drunkPhase`) |
| (b) Platform math functions | **cause, web and both Androids** | `duel-10-30`, tick 8: `atan2(-0.00925681223884161, 0.9999571547957317)` gives -0.009256944444444444 on Windows, ...446 elsewhere (`Reference.cpp:22`). `heavy-40`, tick 430: `atan2` in the drunk walk. Also `cos` (`Movement.hpp:6`), `hypot` (`Special.cpp:12`) |
| (c) Float against double | no difference seen | the only `float` code is the computer players' maps; no fast math or reassociation anywhere in the sim |
| (d) Evaluation order and ties | no difference seen in these fights | MSVC and clang do order calls on one line differently (harmless for pure functions). One line drew two random numbers in an unspecified order (`Encounter.cpp`) and three `std::sort` calls could order ties differently: fixed as a precaution |
| (e) Anything else | none found | |

### The fix

- `sim/Shared/Math`: `gf::dm::sin`, `cos`, `tan`, `asin`, `atan`, `atan2`, `exp`, `expm1`, `log`, `log2`, `pow`, `hypot`, `fmod`, from **musl** (MIT licence, `Shared/Math/musl/COPYRIGHT`), renamed so the platform's functions cannot be linked instead; fused multiply-add branches switched off. 154 calls changed. `sqrt` and rounding stay `std::` (exact by IEEE 754). Drawing and text code unchanged.
- Compiled with `/fp:precise` (MSVC) and `-ffp-contract=off -fno-fast-math` (clang, Emscripten).
- Explicit order for the two random draws; `std::stable_sort` with a full tie-break in the computer players.
- Guard: the test `deterministic_math` checks one fingerprint of 2.8 million results on each build and fails if any simulation file calls the platform's math.
- Before every release: `tools/determinism.ps1`.

The change moved Windows results slightly, so the reference fights were recorded again with it; every platform has matched them since.

## Why A

| | A | B |
|---|---|---|
| Identical fights on Windows | by construction, measured | only for what was rewritten; math functions differ |
| Speed | same as C++ | 12 to 45 times slower |
| Export risk | a native build per platform (all three built) | none for building; same cross-platform math question |
| Repository | C++ sources plus a thin binding | one language, but a second copy of every rule |
| Maintenance | one implementation of the rules | every rule change written twice while both versions live |
