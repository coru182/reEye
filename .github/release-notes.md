**GoldenEye 007 (Xbox 360 / XBLA), statically recompiled into a native PS5 app, with the campaign in split-screen co-op.** This is the first release for everyone, so expect some rough edges and please report what you find.

**What it has**
- The whole game in 4K (3840x2160), or 1440p / 1080p with a setting.
- The campaign in split screen for 2 to 4 players (experimental): turn on a second controller and choose Co-op Mission.
- DualSense: adaptive triggers, haptics, light bar, speaker and gyro aiming, each with its own switch.
- Melee on R3, and dead guards that stay on the floor.

**Install**

You need a PS5 that runs homebrew, with ShadowMountPlus and an FTP server, and your own copy of the game's XBLA files.

1. Unzip `PPSA99070-<version>.zip` and copy the `PPSA99070` folder to `/data/homebrew/` over FTP. A "reEye" tile appears on the home screen after about 30 seconds.
2. Copy the game's extracted files (`default.xex` and everything next to it) to `/data/reeye/game/`. If something is missing, reEye says what when it starts.
3. Start the tile. The first time through each scene there may be short pauses while shaders compile; they are kept for the next time.

To update, copy the new `PPSA99070` folder over the old one: your files in `/data/reeye/` are kept.

**Something wrong?** Look at the [known problems](https://github.com/coru182/reEye#known-problems), then [open an issue](https://github.com/coru182/reEye/issues/new/choose) with your `/data/reeye/log.txt`. In English or Spanish.

No game files are included: please don't ask for or share them here. What changed in each version is in [CHANGELOG.md](https://github.com/coru182/reEye/blob/main/CHANGELOG.md).
