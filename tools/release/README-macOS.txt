Guy Fights 1.0.0 for macOS (Apple silicon and Intel, macOS 11 or later)
=======================================================================

Guy Fights is a fan game inspired by spenntf2's TikTok series. It is not affiliated with or endorsed by spenntf2.

Development has ended with 1.0.0. The code is open. Fork it and make your own version; issues and pull requests may not be answered

How to play
-----------
1. Unzip this folder and move "Guy Fights.app" wherever you like (for example Applications).
2. The app is not notarized by Apple (that needs a paid Apple developer account), so macOS blocks it the first time.
   Open it once with a right-click (or Control-click) on the app > Open > Open.
   If macOS says the app "is damaged", open Terminal and run:
       xattr -dr com.apple.quarantine "/path/to/Guy Fights.app"
   then open it again. Only do this if you trust this download.

Your saves
----------
Saves are kept in ~/Library/Application Support/Godot/app_userdata/Guy Fights/preferences. Progress saves made with
Export Progress Save in any other version can be brought in with Settings > Saves > Import Progress Save. Nothing is
ever deleted.

The game works offline and makes no network requests.

Files
-----
LICENSE.txt                the code license (MIT; it does not cover the art, sound or characters)
ASSETS_AND_CREDITS.md      who made what
THIRD_PARTY_LICENSES.md    licenses of the code the game is built with
GODOT_LICENSES.txt         the Godot Engine's license and the licenses of the libraries inside it
CHANGELOG.md               what changed in 1.0.0

Source code: the guy-fights repository of the GuyFights organization on GitHub.
