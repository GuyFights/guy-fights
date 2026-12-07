# Where the assets come from

Every file under `assets/` by group, with its source as far as it is known. "Unknown" means the source was not recorded; if you publish your own version, replace those first. None of these files is covered by the code license.

| Files | What | Source | Rights |
|---|---|---|---|
| `assets/Guys/*/Sprites`, `Effects`, `Projectiles`, `Equipment` (PNG) | the Guys and their equipment | spenntf2's *Guy Fights* TikTok series, through the 0.7.1 web game; cleaned up (backgrounds removed) for this game | spenntf2; the people pictured come from stock photography, whose owners keep their rights |
| `assets/Guys/*/Audio` (WAV) | each Guy's sound effects (51 files) | the 0.7.1 web game's effect recordings, converted to WAV | their creators; individual sources not recorded |
| `assets/Guys/GuitarGuy/Audio/song.ogg` | the song Guitar Guy plays | the audio of spenntf2's video, with the fight's sound effects reduced | **song title and composer unknown** |
| `assets/Guys/TestGuys/` | the four Test Guys (training dummies, hidden unless turned on) | pictures from the same series sources | as above |
| `assets/Guys/BusinessGuy/Projectiles/paper.svg`, `TiredGuy/Projectiles/z.svg` | simple vector shapes | the 0.7.1 web game | not recorded |
| `assets/Audio/Match/countdown.wav`, `hit.wav`, `round-end.wav` | match sounds | the 0.7.1 web game | not recorded |
| `assets/Audio/Match/sudden-death.wav` | "Sudden Death" announcer | Super Smash Bros. Ultimate | Nintendo |
| `assets/UI/Secret/clip.mp4` | a short meme video for a hidden extra (a Mario meme) | the 0.7.1 web game | **original source unknown**; the characters belong to Nintendo |
| `assets/UI/Secret/clip.ogv` | the same video converted to Theora with ffmpeg, for the platforms without Windows Media Foundation | made from `clip.mp4` | as `clip.mp4` |
| `assets/UI/Icons/window-icon-*.png`, `icon.png`, `icon.ico`, `icon.svg` | the game's icon | made for the game | not recorded in detail |
| `assets/UI/Icons/Controller/` | controller button pictures | made for the game | not recorded in detail |
| `assets/UI/Information/` | Credits and Changelog | written for the game | the project's own (MIT, like the code) |
| `assets/Localization/*.json` | translations into 13 languages | written for the game | the project's own (MIT, like the code) |
| `assets/Fonts/fact-extra-bold.otf` | Fact Web Extra Bold | ParaType, from the 0.7.1 web game | **ParaType's web font license** (http://www.paratype.com/help/license/paratype_web.asp); it may not allow redistribution in a repository or a desktop game. Replace it in your own version (for example with a free font from Google Fonts) |
| `assets/Fonts/roboto-condensed.ttf` | Roboto Condensed 3.008 | Google Fonts | Apache License 2.0 (text in THIRD_PARTY_LICENSES.md) |

## Left out

| File | Why |
|---|---|
| `assets/Guys/JackhammerGuy/Sprites/idle.png` | cut from the series videos |
| the "Phantom" menu track (Persona 5, ATLUS) | removed from the game in 1.0.0 |
| the art, music, font and theme of the three hidden party Guys | an optional pack, distributed separately |

## Test files

`tests/reference/` holds recorded fights and expected results (data, no media). `sim/Tests/Fixtures` holds small files made for the tests: sample mods (`pak`), plain test-pack pictures (`pack`) and a generated tone (`audio/tone.ogg`).
