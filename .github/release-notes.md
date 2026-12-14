**GoldenEye 007 (Xbox 360 / XBLA), statically recompiled into a native PS5 app.** A first test build.

You need a PS5 that runs homebrew, with ShadowMountPlus and an FTP server, and your own copy of the game's XBLA files.

1. Unzip `PPSA99070-<version>.zip` and copy the `PPSA99070` folder to `/data/homebrew/` over FTP. A "reEye" tile
   appears on the home screen after about 30 seconds.
2. Copy the game's extracted files (`default.xex` and everything next to it) to `/data/reeye/game/`.
3. Start the tile. The first time through each scene there may be short pauses while shaders compile; they are kept
   for the next time.

It runs at 3840x2160 by default; `/data/reeye/ge.toml` can lower it (see the README). To update, copy the new
`PPSA99070` folder over the old one: your files in `/data/reeye/` are kept.

`README.txt` in the app has the details. No game files are included.

What changed in each version is in [CHANGELOG.md](https://github.com/coru182/reEye/blob/main/CHANGELOG.md).
