<p align="center">
  <img src="docs/media/banner.jpg" alt="reEye" width="100%">
</p>

<p align="center">
  <b>GoldenEye 007, the Xbox 360 / XBLA version, statically recompiled<br>
  into a native app for homebrew-enabled PS5 consoles.</b>
</p>

<p align="center">
  <a href="../../releases"><img src="https://img.shields.io/github/v/release/coru182/reEye?include_prereleases&label=download&style=for-the-badge&color=e4b54a" alt="Download the latest release"></a>
  <a href="CHANGELOG.md"><img src="https://img.shields.io/badge/changelog-what's%20new-1b222c?style=for-the-badge" alt="Changelog"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/licence-GPL--3.0-1b222c?style=for-the-badge" alt="GPL-3.0"></a>
  <img src="https://img.shields.io/badge/output-3840x2160-1b222c?style=for-the-badge" alt="3840x2160">
</p>

<p align="center">
  <a href="#install"><b>Install</b></a>
  &nbsp;·&nbsp;
  <a href="#controls">Controls</a>
  &nbsp;·&nbsp;
  <a href="#settings">Settings</a>
  &nbsp;·&nbsp;
  <a href="#known-problems">Known problems</a>
  &nbsp;·&nbsp;
  <a href="#reporting-a-problem">Report a problem</a>
  &nbsp;·&nbsp;
  <a href="#for-developers">Build it yourself</a>
</p>

> [!IMPORTANT]
> **Bring your own game.**
> The app is the game's program recompiled for the PS5. It contains none of the game's files: the graphics, sound,
> music and levels come from your own copy of the game's XBLA files. Please don't ask for or share game files here.

> [!CAUTION]
> **We do not support piracy.**
> Please don't use this project with pirated copies of the game.

> [!NOTE]
> **Public test release.** 0.3.0 is the first release for everyone. It has been played on real consoles in 4K,
> alone and in co-op, but not every mission has: have a look at the [known problems](#known-problems) and please
> [report](#reporting-a-problem) what you find.

<p align="center">
  <img src="docs/media/coop-control-room.jpg" alt="Two players fight guards in the bunker's control room, one view above the other" width="100%">
  <br><i>The campaign in split-screen co-op, captured on a PS5 in 4K.</i>
</p>

## What it is

The Xbox 360 game's code is translated into C++ ahead of time and compiled for the PS5, as
[reKing](https://github.com/coru182/reKing) does for The Return of the King and
[reSplit2](https://github.com/coru182/reSplit2) for TimeSplitters 2. It's not an emulator: a replacement runtime
handles the original console's graphics (the Xenos GPU on Vulkan, through Mesa's RADV), sound, input and system
services.

It builds on [GoldenEye-Recomp](https://github.com/SunJaycy/GoldenEye-Recomp) by SunJaycy, the PC port made with
the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk), and on reKing's PS5 pieces.

## Highlights

- **Native 4K.** The game draws at three times the Xbox 360's 1280x720 and the PS5 shows 3840x2160. 1440p and 1080p
  are a setting away.
- **Native code, the 360's pace.** Every function of the game is compiled for the PS5's CPU, and the game runs on the
  360's own clock.
- **The community's fixes.** GoldenEye-Recomp's hooks and the GoldenEye community's data fixes come with it.
- **Look Up/Down: Upright.** Pushing up looks up from the start. The game's own option still changes it, and a
  setting brings back the game's default.
- **DualSense, up to four.** The 360 controller's layout on the DualSense, and split screen with up to four
  controllers. Adaptive triggers, haptics, light bar, speaker and gyro aiming ([below](#dualsense)).
- **Melee on R3.** Click the right stick to hit whoever is in front of you with the gun in your hand, without
  switching to fists.
- **Co-op missions (experimental).** The solo missions in split screen for 2 to 4 players, guards and objectives
  included: turn on a second controller before a mission starts.
- **Shaders kept.** Shaders compile the first time a scene needs them and are kept on the console, so the next time
  through is smooth.

## Screenshots

All from two-player co-op missions on a PS5.

| | |
| --- | --- |
| <img src="docs/media/coop-hat.jpg" alt="The partner wears a guard's beret"><br>Shoot a guard's hat off, put it on, and your partner sees it. | <img src="docs/media/coop-archives.jpg" alt="A shootout among broken furniture in Archives"><br>Archives: guards go after whoever is nearest. |
| <img src="docs/media/coop-objective.jpg" alt="Both views say Objective B: Completed"><br>Depot: an objective one player completes counts for both. | <img src="docs/media/coop-streets.jpg" alt="Both views show the mission's message and timer in Streets"><br>Streets: both players get the messages and the timer. |

## Requirements

- A PS5 that runs homebrew, with [ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus) (it registers apps in
  `/data/homebrew`) and an FTP server.
- Your own copy of the game's extracted XBLA files: `default.xex` and everything next to it.

## Install

1. **The app.** Download `PPSA99070-<version>.zip` from [Releases](../../releases), unpack it, and copy the
   `PPSA99070` folder to `/data/homebrew/` on the console. The **reEye** tile appears on the home screen after
   about 30 seconds.
2. **Your game files.** Create `/data/reeye/game/` on the console and copy the game's extracted files into it
   (`default.xex` and everything next to it: the `files` folder, `music.*` and `sfx.*`). If something is missing,
   reEye says what on the screen when it starts.
3. **Play.** Start the tile. The first time through each scene there may be short pauses while shaders compile;
   they are kept in `/data/reeye/user/cache/` for the next time.

**To update,** copy the new `PPSA99070` folder over the old one. Your saves, settings and the game's files in
`/data/reeye/` are kept.

## Controls

| Xbox 360 | DualSense |
| --- | --- |
| A B X Y | Cross Circle Square Triangle |
| LB / RB | L1 / R1 |
| LT / RT | L2 / R2 |
| Start / Back | Options / touchpad click |
| Stick clicks | L3 / R3 |
| D-pad | D-pad |

The controller of the PS5 user who started the app is player 1.

### DualSense

Help & Options > DualSense turns each of these on and off, in the menus before a mission (saved to `ge.toml`). They
work for every player with a DualSense, solo and in split screen. If you feel no vibration at all, set it to Classic.

- **Adaptive triggers.** R2 is each gun's own trigger: light on the silenced PP7, a hard break on the magnum, the
  shotgun and the rocket launcher. The shot leaves where the trigger gives way. Automatic guns shake it at their own
  rate of fire. It goes loose with an empty magazine and while reloading. L2 has a light resistance for aiming, more
  with the sniper rifle.
- **Vibration: haptic.** Each gun has its own knock, felt on the side of the hand that fired when you carry two, and so
  do hits and reloads. *Classic* is the game's own rumble, the same for every gun. If the PS5 doesn't let the app
  play haptics, it uses the classic one by itself.
- **Light bar.** Health, from green to yellow to red, bluer with armour. It pulses red when little is left or you are
  down, and flashes white at each hit.
- **Controller speaker.** Your own reloads, empty clicks, pickups and watch also sound on the controller.
- **Gyro aiming.** Off at first. *While aiming* turns the view as you turn the controller with L2 held; *always* does
  it all the time.

**Split screen (up to 4 players):** each extra player needs a PS5 user signed in on their controller (a guest is
fine): press the PS button on the controller and pick a user. The app gives controllers 2 to 4 to those users in
turn, within a second of their controller turning on.

**Co-op missions (experimental):** with two or more controllers on (signed in as above) when a solo mission starts,
the mission can be played in split screen, one player per controller. The menus start on co-op (CO-OP MISSION in place of SELECT
MISSION) when two or more controllers are on, and on one player with one. Triangle on the main menu or the difficulty
menu switches between the two. Help & Options > Co-op settings has friendly fire, the split screen (top and bottom or
side by side), the revive time, hat pickup and dead guards; changes are saved to `ge.toml`. It's new and still being
tested:

- Guards go after whichever player is nearest.
- A player who goes down stays down, their body on the floor and on the radar, until a partner next to them holds
  Cross for 2.5 seconds (1 or 5 in Co-op settings). The mission fails only when everyone is down at the same time (on the Dam, also when you
  jump without a downed partner). A revived player keeps everything they had: weapons, ammo, keys and mission items.
- Shoot a guard's hat off and press Cross next to it to put it on (your partner sees it on you).
- Keys are shared: a key either player carries opens its doors for both, and an objective item either player
  picks up (Runway's plane key, for example) counts for both.
- Frigate's freed hostages escape as soon as they reach their spot, even if a player is looking, and either player
  can defuse its bombs (or use any other gadget on something, like Facility's door decoder).
- Co-op missions keep the solo mission's sky, fog and draw distance.
- Runway's tank takes one driver; the other player stays on foot.
- Players pass through each other, and there is no intro flyby.
- Start opens the watch (objectives, options) for the player who presses it, full screen, and pauses everyone. That
  player uses it with their own controller (their own control style and options, too), and only they can close it.

## Settings

Settings go in `/data/reeye/ge.toml` (create it over FTP), one `name = value` per line. They apply at the next start.
Help & Options > Co-op settings and DualSense rewrite this file when you change a setting there (they keep the values,
not comments).

| Setting | Default | What it does |
| --- | --- | --- |
| `resolution_scale` | `3` | The game draws at 1280x720 times this: 3 is 3840x2160 (4K), 2 is 2560x1440, 1 is the 360's own 720p. |
| `ps5_output_height` | `2160` | The picture sent to the TV: `2160`, `1440` or `1080` (16:9; the PS5 scales it to your TV). |
| `ge_look_upright` | `true` | Sets the game's Look Up/Down option to Upright (push up to look up). `false` leaves the game's own setting. |
| `ge_coop` | `true` | The menus start on co-op when two or more controllers are on, on one player with one. `false`: always on one player. Triangle on the main or difficulty menu changes it. |
| `ge_hat_pickup` | `true` | In co-op, Cross next to a hat shot off a guard puts it on; your partner sees it. Also in Co-op settings. |
| `ge_friendly_fire` | `true` | Co-op players' shots and explosions hurt each other. Also in Co-op settings. |
| `ge_coop_vertical` | `false` | Two-player co-op splits the screen side by side (`true`) or top and bottom (`false`). Also in Co-op settings. |
| `ge_coop_revive_frames` | `150` | How long a partner holds Cross to revive, in frames (60 a second). Co-op settings offers 60, 150 and 300. |
| `ge_coop_players` | `4` | The most players in a co-op mission (2 to 4). |
| `ge_keep_bodies` | `true` | Dead guards stay on the floor until the mission ends (solo and co-op). `false`: they fade out as in the original. Also in Co-op settings. |
| `ge_melee` | `true` | Clicking the right stick (R3) hits whoever is in front of you with the gun in your hand (the punch's damage, no shot), solo and co-op; the left stick click crouches. `false`: R3 crouches, as in the original. |
| `ge_remaster_water` | `true` | With the remastered graphics, Frigate's sea is drawn with the classic water (the remaster has none). `false`: the flat sea of the original remaster. |
| `ge_triggers` | `true` | Adaptive triggers. Also in the DualSense settings, like the next four. |
| `ge_haptics` | `true` | Each gun, hit and reload has its own knock. `false`: the game's plain rumble. |
| `ge_light_bar` | `true` | The light bar shows the player's health. `false`: it keeps the PS5's colour. |
| `ge_pad_speaker` | `true` | Reloads, pickups and the watch also sound on the controller. |
| `ge_gyro` | `0` | Aim by turning the controller: `0` off, `1` while aiming (L2), `2` always. |
| `ge_gyro_sens` | `1.5` | How far the view turns for a turn of the controller (0.1 to 10). |
| `ge_pad_speaker_volume` | `0.7` | How loud the controller's speaker is (0 to 1). |
| `ge_late_flip` | `true` | A frame that takes longer than 1/60 s is shown as soon as it is ready. `false`: it waits for the next 1/60 s as in the original, so busy scenes drop from 60 to 30 fps. |
| `vulkan_reuse_texture_sets` | `true` | Consecutive draws with the same textures share them, which is less work per draw. Try `false` if textures look wrong. |
| `async_shader_compilation` | `false` | `true` compiles shaders in the background: no pauses, but frames that need a shader still compiling are skipped. |

For example, for 1440p:

```toml
resolution_scale = 2
ps5_output_height = 1440
```

The app's `README.txt` has the same list.

## Your files

| Where | What |
| --- | --- |
| `/data/homebrew/PPSA99070/` | The app |
| `/data/reeye/game/` | The game's files (yours) |
| `/data/reeye/ge.toml` | Settings |
| `/data/reeye/user/` | Saves, their copies in `save-backups/`, and compiled shaders in `cache/` (safe to delete: `cache/` only) |
| `/data/reeye/log.txt` | The log. It grows with every start: delete it now and then |
| `/data/reeye/crash.txt` | Written if the app aborts |

## Known problems

No need to report these, unless you know something new about them:

- **Dam, co-op:** the sky can look wrong in split screen.
- **Facility, co-op:** nobody is visible in the ending cutscene.
- **Busy scenes** can drop below 60 fps, more so in split screen. A lower resolution doesn't help much: the
  processor is the limit there, not the graphics.
- **Short pauses** the first time a scene or effect shows, while its shaders compile. They are kept for the next time.
- **Frigate's bombs** blow up if you press the action button on them, as in the original: select the bomb defuser and
  fire it at them.
- **Frigate on 00 Agent** needs all five hostages alive. That is the original's rule too.
- **Tanks in co-op** take one driver; the other players stay on foot.

## Reporting a problem

Open an [issue](../../issues/new/choose); the form asks for all that's needed, in English or Spanish. The version is
on the main menu, under the highlighted entry. Delete `/data/reeye/log.txt`, make it happen again, and attach the new
`log.txt` (and `crash.txt` if there is one). **Never attach game files.**

## For developers

Players don't need any of this: the [Releases](../../releases) have the app ready to copy.

### Building

You need a Linux machine (Ubuntu 24.04; WSL 2 works) with:

```sh
sudo apt install git cmake ninja-build clang-18 lld-18 llvm-18 llvm-18-dev zlib1g-dev python3 python3-pip patch zip \
    pkg-config libgtk-3-dev libx11-xcb-dev clang-20
```

and Docker, for reUndr-ps5's PS5 toolchain (run `setup.sh` as your normal user, in the `docker` group, not with
`sudo`). You also need the game's extracted XBLA files (a folder with
`default.xex`): the game's code is recompiled from your own copy.

```sh
git clone https://github.com/coru182/reEye.git
cd reEye
./setup.sh /path/to/xbla-files      # dependencies, the ReXGlue CLI, then the game's code recompiled from default.xex
./build-ps5.sh                      # the app: build-ps5/PPSA99070-<version>.zip
```

`setup.sh` uses the same pinned PS5 toolchain as reKing. If reKing is already built on the machine, reuse its
toolchain instead of building it again (about an hour):

```sh
REUNDR=/path/to/reKing/deps/reUndr-ps5 ./setup.sh /path/to/xbla-files
REUNDR=/path/to/reKing/deps/reUndr-ps5 ./build-ps5.sh
```

For the test bots, which play the campaign on their own to look for bugs, run `BOTS=1 ./setup.sh ...` instead: they are
explained in [`patches/testbots/README.md`](patches/testbots/README.md). The releases don't have them, and the zip of a
build with them ends in `-testbots`.

Changes to `patches/` reach the build only through `setup.sh` (it checks the sources out again and applies them).

### When it crashes on the console

The app writes what it knows to `/data/reeye` before it ends:

- `log.txt`: the runtime's log (written out every second). Every 10 s it reports the frames shown, the guest clock
  (a 360's is 50 MHz) and the memory faults the runtime handled.
- `crash.txt`: on an abort, the call stack as addresses, and the heap's state.
- `heapcheck.txt`: with the heap checks built in (`HEAPCHECK=1 ./build-ps5.sh`; off by default), the first damage
  found in the heap: which block, how big, the call stack that allocated it (and freed it), the bytes found, and the
  call stack that found it (`ps5/heapcheck_ps5.c`). They cost a call stack per allocation, so they are only for
  hunting heap damage.

Each build has an ID (commit and time: `compile: build ...` when it is built, `reEye: build ...` in the log, `build ...`
in `crash.txt` and `heapcheck.txt`). Copy the files to the build machine and turn their call stacks into function
names with the program that ran (the one in `build-ps5/link`, so rebuild nothing in between; the script refuses a
crash from another build):

```sh
tools/symbolize-crash.sh crash.txt
tools/symbolize-crash.sh heapcheck.txt
```

### The art

The emblem, the home screen tile and this page's pictures are reEye's own, made by `tools/mkbanner.py` (Pillow,
numpy, `rsvg-convert` and the Inter font). Give it a screenshot to show behind the banner and the social preview:

```sh
python3 tools/mkbanner.py --background my-4k-screenshot.png     # optionally --crop x0,y0,x1,y1 --focus 0.6
```

For a tile of your own, put `icon0.png` (512x512), and optionally `pic0.dds` / `pic1.dds`, in `art/` (git ignores
it); `build-ps5.sh` puts them in the app.

### Making a release on GitHub

Players never need the game's files to install the app; a release is built from your own `default.xex`, once per
version. GitHub can do it all:

1. **Once:** give the workflow your `default.xex` through a private link. Upload it somewhere that gives a direct
   download link (Dropbox: share it, then change the link's ending to `?dl=1`), and add it on GitHub under
   **Settings > Secrets and variables > Actions > New repository secret**, named `XEX_URL`. Optionally add
   `XEX_SHA256` with its checksum (`sha256sum default.xex`). Secrets never appear in the logs, and workflows from
   forks don't get them.
2. **For each version:** set `VERSION` in `build-ps5.sh` (and `contentVersion` in `package/sce_sys/param.json`), add
   a `## <version>` section to `CHANGELOG.md`, and push.
3. **Actions > Build reEye > Run workflow.** Tick **Publish the release** to publish it straight away; otherwise it
   is a draft only you see, to publish from **Releases** when you're ready.
   The release is `v<version>`, titled `reEye <version>`, with the text of `.github/release-notes.md` and
   `PPSA99070-<version>.zip` attached. Running it again for the same version replaces the zip.

The first run also builds the PS5 toolchain (about an hour) and keeps it for later runs; **Only the PS5 toolchain**
does just that, without a `default.xex`. `default.xex` and everything made from it are deleted at the end of each run
and never cached.

By hand instead: build as above, then on GitHub **Releases > Draft a new release**: a tag such as `v0.1.0`, the title
`reEye 0.1.0`, the text of `.github/release-notes.md`, and attach `build-ps5/PPSA99070-<version>.zip`.

### How it fits together

- [GoldenEye-Recomp](https://github.com/SunJaycy/GoldenEye-Recomp) by SunJaycy (The Unlicense): the game's hooks,
  fixes, menus and the recompiler's configuration.
- [GoldenEye-Recomp-rexglue](https://github.com/SunJaycy/GoldenEye-Recomp-rexglue): the ReXGlue SDK fork it builds
  against (BSD-3-Clause, derived from Xenia): the recompiler and the Xbox 360 runtime (kernel, Xenos on Vulkan, XMA
  audio through FFmpeg).
- `patches/`: this port's changes to them, explained in [`patches/README.md`](patches/README.md):
  `rexglue-ps5.patch` (guest memory on the PS5's 16 KB pages, fibers, the clock, the Vulkan surface on VideoOut,
  sceAudioOut, the exception handler), `goldeneye-ps5.patch` (the hooks on the PS5, Look Up/Down),
  `goldeneye-coop.patch` (co-op missions) and `ffmpeg-ps5.patch`.
- `ps5/`: the PS5 host, from reKing: the entry point and app shell, the DualSense through libScePad and libSceAudioOut, crash reports,
  the optional heap checker, and POSIX calls the PS5 doesn't allow from an app.
- [reUndr-ps5](https://github.com/bystritskiy/reUndr-ps5) by bystritskiy: the pinned PS5 toolchain (mihawk-99's
  PS5_PayloadSDK and PS5_Vulkan with Mesa RADV), its link recipe and packaging tool, as reKing pins it.
- [`docs/PORTING.md`](docs/PORTING.md): how the port got from GoldenEye-Recomp's Linux build to a PS5 app, step by
  step.

## Credits

Made by [coru182](https://github.com/coru182), with Claude (Anthropic). Built on the work of:

- **The game:** Rare, who made GoldenEye 007, and everyone who worked on its Xbox 360 remaster; and Ian Fleming's
  James Bond, and the 1995 film, for the world it's set in.
- **[GoldenEye-Recomp](https://github.com/SunJaycy/GoldenEye-Recomp) by SunJaycy:** the PC recompilation this port
  starts from (its hooks, fixes and configuration) and its ReXGlue SDK fork; and the GoldenEye community whose data
  fixes it applies.
- **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk):** the Xbox 360 static recompiler and runtime;
  **[Xenia](https://github.com/xenia-project/xenia)** by Ben Vanik and the Xenia team, whose runtime it derives from.
- **[xenia-canary-mousehook](https://github.com/marinesciencedude/xenia-canary-mousehook) by marinesciencedude:**
  the map of GoldenEye's settings bits that the Look Up/Down default uses.
- **[reUndr-ps5](https://github.com/bystritskiy/reUndr-ps5) by bystritskiy:** the PS5 port reKing (and so this one)
  is modelled on: the pinned toolchain, the link recipe, the packaging tool and its PS5 host.
- **[PS5_Vulkan](https://github.com/mihawk-99/PS5_Vulkan), [PS5_Mesa](https://github.com/mihawk-99/PS5_Mesa) and
  [PS5_PayloadSDK](https://github.com/mihawk-99/PS5_PayloadSDK) by mihawk-99:** Vulkan on the PS5: Mesa's RADV with a
  PS5 winsys and VideoOut, and the payload SDK's platform layer.
- **[ps5-native-app-boilerplate](https://github.com/blackbearreloaded/ps5-native-app-boilerplate) by
  BlackBearReloaded:** the ELF converter, the fake-signed SELF writer and the clean-room `libc.prx` (through
  PS5_Vulkan).
- **[ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) by John Törnblom:** the public PS5 headers, sysroot
  and toolchain.
- **[Mesa](https://gitlab.freedesktop.org/mesa/mesa)** (RADV, ACO, NIR, with AMD's AddrLib),
  **[LLVM / Clang](https://github.com/llvm/llvm-project)** and **[FFmpeg](https://ffmpeg.org/)**.
- The libraries ReXGlue builds in: [SDL](https://github.com/libsdl-org/SDL), [{fmt}](https://github.com/fmtlib/fmt),
  [spdlog](https://github.com/gabime/spdlog), [Dear ImGui](https://github.com/ocornut/imgui),
  [toml++](https://github.com/marzer/tomlplusplus), [glslang](https://github.com/KhronosGroup/glslang),
  [SPIRV-Tools](https://github.com/KhronosGroup/SPIRV-Tools), [volk](https://github.com/zeux/volk),
  [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator),
  [xxHash](https://github.com/Cyan4973/xxHash), [Snappy](https://github.com/google/snappy),
  [libmspack](https://github.com/kyz/libmspack), [SIMDe](https://github.com/simd-everywhere/simde) and others
  (`package/licenses/NOTICE.txt`).
- **On the console:** [ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus) by drakmor,
  [ftpsrv](https://github.com/ps5-payload-dev/ftpsrv) by ps5-payload-dev, and the PS5 homebrew scene whose jailbreak
  and loaders run it.

## Licence

This repository's own code is GPL-3.0 (`LICENSE`). Its patches change GoldenEye-Recomp (The Unlicense) and the
ReXGlue SDK (BSD-3-Clause); the app you build also contains FFmpeg and libmspack (LGPL-2.1), the other libraries
above, Mesa, and the PS5 toolchain, whose link recipe and platform library are GPL-3.0-or-later.
`package/licenses/` has every licence and `package/licenses/NOTICE.txt` the details. The game, its assets and the
code recompiled from it belong to their owners and are covered by none of this.

## Legal notice

This is an unofficial, non-commercial fan project, independent of the upstream authors and rights holders, and not
affiliated with or endorsed by Rare, Microsoft, Nintendo, Activision, Danjaq, EON Productions or Sony Interactive
Entertainment. GoldenEye 007 and James Bond belong to their rights holders. Xbox and Xbox 360 are trademarks of
Microsoft Corporation. PlayStation, PS5 and DualSense are trademarks of Sony Interactive Entertainment Inc. All other
trademarks belong to their respective owners.
