reEye - GoldenEye 007 (Xbox 360 / XBLA), recompiled for the PS5
================================================================

An unofficial fan port: the Xbox 360 game's code, statically recompiled into a native PS5 app. Not an emulator.
No game files are included. https://github.com/coru182/reEye

Install
-------
1. Unzip PPSA99070-<version>.zip on your computer. You get a folder named PPSA99070.
2. Over FTP, copy the whole PPSA99070 folder to /data/homebrew/ on the PS5.
   ShadowMountPlus adds a "reEye" tile to the home screen (give it about 30 seconds).
3. Over FTP, create the folder /data/reeye/game/ and copy the game's extracted XBLA files into it
   (default.xex and everything next to it).
4. Start the reEye tile.

The first time through each scene there may be short pauses while shaders compile. They are kept in
/data/reeye/user/cache/, so the next time is smooth.

To update, copy the new PPSA99070 folder over the old one. Your files in /data/reeye/ are kept.

Controls
--------
Cross, Circle, Square, Triangle    A, B, X, Y
L1 / R1, L2 / R2                   the bumpers and triggers
L3 / R3                            the stick clicks; R3 hits with the gun in your hand (melee)
Options / touchpad click           Start / Back
The controller of the user who started the app is player 1.
DualSense (Help & Options > DualSense turns each on and off): adaptive triggers (each gun has its own pull), haptics,
health on the light bar, reloads and pickups on the controller's speaker, and gyro aiming (off at first).
Split screen (up to 4 players): sign a PS5 user in on each extra controller (press its PS button and pick a user;
a guest is fine). Controllers 2 to 4 go to those users in turn.
Co-op missions (experimental): with two or more controllers on when a solo mission starts, it is played in split
screen, one player per controller. Guards go after the nearest player. A player who goes down stays down until a partner
next to them holds Cross for 2.5 seconds (Co-op settings: 1 or 5); the mission fails only when everyone is down at once. On the main menu (SELECT
MISSION, or CO-OP MISSION) or the difficulty menu, Triangle switches between one player and co-op (co-op first when two or more controllers are on), and
Help & Options > Co-op settings has friendly fire, the split screen (top and bottom or side by side), the revive
time, hat pickup and dead guards (saved to ge.toml). A revived player keeps what they had. Start opens the
watch for the player who presses it, full screen; they use it with their own controller and only they can close it.

Settings
--------
Put them in /data/reeye/ge.toml (create it over FTP), one "name = value" per line. They apply at the next start.
Co-op settings and DualSense (Help & Options) rewrite the file when you change something there (values kept,
comments not).
  resolution_scale = 3          the game draws at 1280x720 times this: 3 = 4K (default), 2 = 1440p, 1 = 720p
  ps5_output_height = 2160      the picture sent to the TV: 2160 (default), 1440 or 1080
  ge_look_upright = true        Look Up/Down set to Upright (default); false keeps the game's own setting
  ge_coop = true                the menus start on co-op with 2+ controllers on (default); false = on one player
  ge_friendly_fire = true       co-op players' shots hurt each other (default); false = they don't
  ge_hat_pickup = true          in co-op, Cross next to a hat shot off a guard puts it on (default); false = off
  ge_coop_players = 4           the most players in a co-op mission (2 to 4)
  ge_triggers = true            adaptive triggers (default); false = plain ones
  ge_haptics = true             each gun, hit and reload has its own knock (default); false = the game's plain rumble
  ge_light_bar = true           the light bar shows your health (default); false = the PS5's colour
  ge_pad_speaker = true         reloads, pickups and the watch also sound on the controller (default)
  ge_pad_speaker_volume = 0.7   how loud, 0 to 1
  ge_gyro = 0                   aim by turning the controller: 0 = off, 1 = while aiming (L2), 2 = always
  ge_gyro_sens = 1.5            how far the view turns for a turn of the controller
  ge_bots = 0                  test bots that play the campaign: 1 = players 1 and 2, 2 = only player 2, 0 = off
                               (or hold both sticks in, L3 + R3, for a second in a mission)
  ge_bots_stage = -1           the mission they start by themselves, 1 (Dam) to 20 (Egypt); -1 = none
  ge_melee = true               R3 hits with the gun in your hand (default); false = R3 crouches as before
  ge_remaster_water = true      Frigate's sea drawn with the classic water in the remastered graphics (default)
  ge_coop_vertical = false      two-player co-op split side by side (true) or top and bottom (false, default)
  ge_coop_revive_frames = 150   how long a revive takes, in frames (60 a second)
  ge_keep_bodies = true         dead guards stay on the floor until the mission ends; false = they fade out
  ge_late_flip = true           a frame slower than 1/60 s shows as soon as it is ready; false = busy scenes
                                drop from 60 to 30 fps
  vulkan_reuse_texture_sets = true
                                less work per draw; false if textures look wrong
  async_shader_compilation = false
                                true compiles shaders in the background (no pauses, but frames that need one
                                are skipped)
If 4K is too slow, use resolution_scale = 2 and ps5_output_height = 1440.

Your files
----------
/data/reeye/game/        the game's files (yours)
/data/reeye/ge.toml      settings
/data/reeye/user/        saves, and compiled shaders in cache/ (safe to delete)
/data/reeye/log.txt      the log; it grows with every start, so delete it now and then
/data/reeye/crash.txt    written if the app aborts

Reporting a problem
-------------------
Open an issue at https://github.com/coru182/reEye/issues: what you were doing, what you expected and what happened.
Delete log.txt, make it happen again, and attach log.txt (and crash.txt if there is one). Never attach game files.

Licences
--------
licenses/ has every licence and licenses/NOTICE.txt the details. GoldenEye 007 belongs to its rights holders; this
is a fan project, not affiliated with or endorsed by them.
