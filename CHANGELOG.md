# Changelog

## 1.0.0 - The Farewell Update (2026-12)

### The last update
- This is the last version of Guy Fights. Development has ended, and the code is open on GitHub for anyone who wants to make their own version.
- Guy Fights is a fan game inspired by spenntf2's TikTok series. It is not affiliated with or endorsed by spenntf2.

### A new engine and more platforms
- Guy Fights was rebuilt from the ground up, first in C++ and then with the Godot engine. It is no longer a web page: it is a game for Windows, Linux, macOS, Android and iPhone or iPad, and it still plays in the browser.
- Windows, Linux and macOS have an installer and a portable version that runs without installing.
- A fight plays out exactly the same on every platform, because the game does its own math. 410 recorded fights are checked step by step to prove it.
- The game starts much faster and uses far less memory. Pictures are loaded when they are first needed, and big fights no longer stutter.
- There is no engine splash screen: the game opens straight to the title.

### Online features removed
- Accounts, cloud saves, the Mod Browser, Feedback and the news notice are gone. The game works fully offline and makes no network requests.
- Saves from earlier versions still load. Old account files are left untouched and are not read.
- Mods, themes and progress saves are still installed or moved from files.

### Title screen and main menu
- New title screen and main menu, with Guys drifting in the background and idle fights between them.
- The menus were redrawn in the look of the old web game and fill the whole window. Game Mode has bigger tiles, and Quit Game is on the main menu.
- Small windows (Credits, Changelog, Guypedia, Stats and others) open over the main menu.

### New Guys
- The Guy in Charge walks out of the Area and back in through a side, as in the series, and his Henchmen deal 50 damage per hit.
- Dr. Guy throws one syringe at a time. It lands empty, turns green, and heals the Guy who picks it up.
- RC Car Guy, Weather Guy, Mouse Guy and Jackhammer Guy join the roster.

### Variants
- Some Guys have variants, chosen in Customize Guy and described in their Guypedia page: Fly Swatter Guy (a Tennis Guy with an electric fly swatter) and Time Traveler Guy? (a Time Traveler Guy who is visited by other versions of himself every 10 seconds).

### WIP Guys
- Unfinished Guys have their own WIP Guys section at the end of Choose a Guy and a yellow WIP tag in the Guypedia: Knight Guy, Guitar Guy, RC Car Guy, Weather Guy, Mouse Guy and Jackhammer Guy. They still play, and Random can still choose them.

### Guy changes from the series
- Every Guy moves 1.2 times faster. Speeds set on purpose (mod Guys and Guys made in Create a Guy) are kept as they are.
- Boxing Guy's punch deals 125 damage.
- Football Guy walks at 138 to 181 instead of the shared speed.
- Drunk Guy and Woman Guy throw every 1.5 seconds.
- Mouse Guy moves at 255 to 340.
- Tennis Guy swings his racket at Guys in reach every 0.55 seconds, as well as returning shots. He has four poses and shock sparks.
- Guitar Guy plays his song in the fight, with flames, held-note chains, highway lines and a pull ring. A player plays him with five lanes, one input for each lane.
- Tired Guy yawns under his blanket at the start of a fight before he falls asleep.

### New Guy pictures
- Blacksmith Guy, Camera Guy, Dr. Guy, Guitar Guy and Weather Guy have new high-resolution pictures. Blacksmith Guy's hammer is now a separate piece drawn over his body.
- Jackhammer Guy has a new picture.
- The blue fringes around the old Guy pictures were cleaned off.

### Game Mode: Fight
- Fight against the Computer or other players, with four Computer levels: Easy, Medium, Hard and Expert.
- Pick teams, rules and an Area layout in steps. Every Guy with a choice has an Edit button to change his variant, skin, HP, attack, size, speed and cooldowns.
- Who fights: One at a time (the next teammate walks in from the side when a Guy is defeated) or Everyone at once.
- A 3, 2, 1 countdown starts every fight, and a result screen follows it. The music can start after the countdown.
- An aim arrow shows where a shot will go. It follows the mouse, the right stick, the aim keys or touch, and Auto Aim is on by default for mouse and controller players.

### Game Mode: Henchmen
- A new mode: your Guys fight together on one team against the Henchmen.
- Henchmen Spawn Type: Keep Appearing (up to three at once, at random times) or Waves. Henchmen Amount: Endless, or a set number.
- Henchmen bounce around the Area by default, or chase you with a Computer level. They come in eight looks and punch with an arm that turns toward the Guy they hit.
- A timer and a kill count sit at the bottom of the screen.

### Game Mode: Challenges
- Challenges have four difficulty tiers: Easy, Normal, Hard and Expert. Records and best times are kept for each tier, and earlier records count as Normal.
- Every Challenge has a new Area layout made for it. The Abusive Relationship arena has no Mud.
- The Challenges list is laid out like the Guypedia, sorted by difficulty, with All, Completed and New filters and a lock on locked rewards.
- Each Challenge shows its objectives, what is different, the tier's numbers, a fight preview, the arena map and best times. The story and full rules are behind Full description.
- Play starts a Challenge at once. The result screen has Retry, Next Challenge, Challenge List and Main Menu.
- After three losses in a row, the game offers help (+50% HP, and more time where there is a limit). After a very quick win it suggests the next tier. Both can be switched off.
- Suspicious Cactus is unlocked by clearing A Thorny Situation on Normal or higher.
- "More challenges are coming in the next update!" is gone.

### Simulation Mode
- Match Preparation was redesigned like the Game Mode menus, with a General tab for the most important options.
- Match Speed and per-Guy speed, Disable attack cooldown, Guy outlines, team names and colors, and HP and attack per slot.
- Esc and B in Match Settings return to the Simulation home screen, which shows larger matches and has Change Guys.

### Areas and layouts
- Seven built-in Area layouts were redesigned, and Small, Medium and Large redraw them on a bigger grid instead of stretching them.
- The layout creator draws walls and zones (ice, lava, wind and others) with the mouse, keyboard or controller, with spawn and Henchman markers, undo and redo, mirroring, and export.
- The Original Area size matches the series videos.
- Guys and Henchmen can enter from either side of the Area.

### Players and controls
- Every player has their own input: keyboard, mouse, Keyboard + Mouse, controller or touch. Join Player adds a player during setup.
- Controllers work in every menu, and buttons can be remapped.
- Touch screens have on-screen fight controls. Swipe to scroll a list, and a tap presses a button when the finger lifts.
- Keyboard shortcuts were added for the menus and fights.

### Music Player
- Menus and fights have separate playlists. Volume and progress are sliders, and the Music Player opens from the Game menu.
- Videos (MP4 and WebM) can be imported as music when ffmpeg is on the computer. The game does not download anything.
- The menus stay quiet until you choose music. The Phantom menu track is removed.

### Settings
- The Settings screen was redesigned in the game's own look, with a description under each setting.
- Themes: Classic, Night, Sunrise, Candy, Forest, Lava, Grape and Cyber, each Light or Dark or following the system. Custom themes and theme pictures load from ZIP files.
- Graphics: render resolution, game size, lighting, shadows, texture filtering, unlimited FPS, brightness, contrast and colorblind filters.
- Audio: output device, a custom Sudden Death sound, and separate volumes.
- Number settings have sliders, and pressing a number opens a keypad.
- Every setting shown now does something. Settings that do not apply to this version are no longer shown.

### Guypedia, Stats and more
- Guypedia: an article for every Guy, with an infobox, variants and the Series Release order. Original Guys are now called Classic Guys everywhere.
- Stats: matches played and an Achievements section. There is a new Groovy achievement and a secret code that plays a video.
- Create a Guy: make your own Guy and save it as a mod.
- Skins can be chosen for Guys, and mods can add skins, themes, music and Area zones.
- Mods load from .pak and .zip files.
- Progress saves can be exported and imported, including the old web game's saves.
- The Changelog lists every version, including the 0.7.0 Update.

### Hidden Guys
- The three hidden party Guys, with their theme, music and encounter, moved to the separate Deltarune Pack. Without the pack their slots stay hidden.

## Earlier versions

0.1 (Beta Release) to 0.7.1 (Last Hotfix Before Recode) were web games. Their full changelog is in the game (main menu > Changelog) and in `assets/UI/Information/Changelog.txt`.
