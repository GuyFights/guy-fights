# Online features: removed in 1.0.0

Guy Fights 1.0.0 makes **no network requests**. It never contacts a server, checks for updates, sends statistics or loads anything from the internet. The only links in the game (spenntf2's TikTok page in the credits and on the title screen) open in your browser when you click them.

## What was removed

| Feature (0.7.x and the unreleased C++ 1.0.0) | In 1.0.0 |
|---|---|
| Accounts (sign in, recovery codes) | removed |
| Cloud saves | removed. Use Settings > Saves > Export Progress Save and Import Progress Save to move progress between computers |
| Mod Browser and the Mod Portal (download and upload mods) | removed. Mods and themes are still installed from files: Settings > Advanced, and the Mods screen |
| Feedback / bug report form | removed |
| News and "new home" notices | removed |
| Downloading ffmpeg for video import | removed. Video import uses an ffmpeg you install yourself, if it finds one |

## Your old files

- Saves from earlier versions load as before: settings, picks, Challenge records, achievements, stats, layouts, mods and themes.
- The account files of earlier versions (`account-v1.txt`, `account-list-v1.txt`) are left where they are, untouched, and are never read.
- Nothing is deleted.

## How this is checked

- `tests/menu_tests.gd` scans the game's own code for network APIs (HTTP clients, sockets, WebSockets) and fails if any appear.
- The 1.0.0 Windows build was watched for 30 seconds of play: it opened no TCP connection and no UDP port.
- The 1.0.0 web build, played in a browser, requested only its own files from the site it was served from.

If you make your own version and add online features, that is your project and your responsibility: see [MAKING_YOUR_OWN_VERSION.md](MAKING_YOUR_OWN_VERSION.md).
