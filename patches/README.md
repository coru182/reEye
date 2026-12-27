# patches

Applied by `setup.sh`, on clean checkouts:

- `rexglue-*.patch`: changes to the ReXGlue SDK fork (`deps/rexglue`), applied with `git apply`.
- `ffmpeg-*.patch`: changes to its FFmpeg submodule (`deps/rexglue/thirdparty/FFmpeg`, its own repository).
- `goldeneye-*.patch`: changes to GoldenEye-Recomp's sources (`work/game`), applied with `patch -p1`.

Keep every change behind `REX_PLATFORM_PS5` (or `__PROSPERO__`, `REXGLUE_PS5` in CMake) so the same tree still
builds for Linux. See `docs/PORTING.md`.

## rexglue-ps5.patch

- `rex/platform.h`: the PS5 (`__PROSPERO__`) as a platform: `REX_PLATFORM_PS5`, on the POSIX/Linux code paths.
- `rex/platform_ps5.h`: FreeBSD has no `*64` file calls (off_t is 64-bit) and no `CLOCK_MONOTONIC_RAW`.
- `rex/chrono/clock_cast_compat.h`: `clock_time_conversion` / `clock_cast`, which libc++ 18 lacks.
- `core/exception_handler_posix.cpp`: FreeBSD's signal context (`mc_rip`, `mc_fpstate`) instead of Linux's `gregs`.
- `core/threading_posix.cpp`: FreeBSD thread names, ids and CPU sets; `pthread_kill` for the wakeup signal.
- `system/xsocket.cpp`: FreeBSD defines `IPPROTO_UDP` as a macro.
- `ui/CMakeLists.txt`, `cmake/rexglue_helpers.cmake`: no GTK, X11 or desktop entry point on the PS5.
- `system/CMakeLists.txt`, `CMakeLists.txt`: rexruntime is a static library on the PS5, and the PS5 build's
  libraries go to `out/ps5-amd64` (apart from the Linux build of the ReXGlue CLI).
- `thirdparty/renderdoc`, `thirdparty/crypto`: their OS checks and `<sys/endian.h>`.
- Vulkan on VideoOut: RADV linked in (`vk_icdGetInstanceProcAddr` instead of a loader), `VK_KHR_display`
  (`instance_khr_display.inc`), a `Ps5DisplaySurface` (`ui/surface_ps5.h`) and the display plane surface in
  `ui/vulkan/vulkan_presenter.cpp`, as reKing does.
- `core/filesystem_posix.cpp`: the app's folder is /data/reeye (no /proc on the PS5).
- Sound: on the PS5 the SDL audio driver plays through `sceAudioOut` (48 kHz 16-bit stereo, one 256-sample frame a
  call) instead of SDL's device, which the PS5's SDL lacks (`audio/sdl/sdl_audio_driver.cpp`).
- Input: the default input system takes reEye's `ps5/input_ps5.cpp` (the DualSense through libScePad) on the PS5.
- Fibers (`core/fiber_posix.cpp`, `rex/thread/fiber.h`): no ucontext on the PS5. Its `getcontext` writes Sony's
  `ucontext_t`, larger than the SDK headers' struct, which overran every thread's `Fiber` on the heap (the abort in
  `mspace_malloc` at the first frame). A fiber is a saved stack pointer instead, switched by a few instructions
  that keep the registers the x86-64 ABI asks a callee to keep (`rex_ps5_fiber_switch`).
- Clock (`core/clock_posix.cpp`): the host tick count is in nanoseconds, so its frequency is 1 GHz. ReXGlue took
  1e9 / `clock_getres`, which FreeBSD rounds up from its hardware counter (81 ns on the PS5): the guest's 50 MHz
  timebase ran 81 times fast (4.05 GHz measured), and the game with it (5000 frames a second).
- Guest memory (`core/memory_posix.cpp`, `system/xmemory.cpp`): the 4.5 GB "file mapping" is one PS5 direct-memory
  object (`ps5platform/shm.h`), mapped at Xenia's views inside one reserved range; commit, decommit and release in
  the views are protection changes on whole 16 KB pages. The 0xE0000000 heap's 4 KB offset is applied as on Windows
  (`xmemory.h`, and the recompiler's `init_h.inja`, so the CLI is rebuilt when the patch changes).
- `cmake/rexglue_helpers.cmake`: the game target takes `REXGLUE_PS5_HOST_SOURCES` (reEye's `ps5/app_ps5.cpp`) in
  place of the GTK entry point.

## rexglue-perf.patch

The numbers behind the log's `reEye perf` line (`goldeneye-perf.patch`), counted only on the PS5.

- `rex/graphics/reeye_perf.h`: the counters, and a clock on the CPU's own counter (`sceKernelReadTsc`): on the PS5
  each `clock_gettime` is a system call of about 20 us.
- `graphics/command_processor.cpp`: the GPU command thread's waits: for commands, the pause after each ring drain
  (`ge_gpu_throttle_us`) and `WAIT_REG_MEM` (mostly the swap waiting for the vblank).
- `graphics/vulkan/command_processor.cpp`: draws, copies, submissions, occlusion queries (each waits for the whole
  GPU), waits for fences, and the GPU's own time from two timestamps around each submission.
- `graphics/vulkan/pipeline_cache.cpp`: pipelines built and the time they took.
- The command thread's work, split: `IssueDraw` and in it `UpdateBindings` (one draw in 8 is timed and counted 8
  times), `IssueCopy`, recording the driver's command buffer, `vkQueueSubmit` and `IssueSwap`.

And two savings in that thread, the limit in busy scenes (about 3.6 us a draw in 0.2.20 on Frigate, while the GPU
took 7 to 8 ms a frame at 4K):

- `vulkan_reuse_texture_sets` (on for the PS5): `UpdateBindings` wrote new texture descriptor sets for every draw. A
  set stays bound while the textures, samplers and set layout are the same, within one submission, so a destroyed
  view's handle can't be taken for a new one. A pipeline layout change now drops the sets it isn't compatible with.
- `CommandProcessor::WriteRegister` looked each register up only for a debug message.

## rexglue-thread-start.patch

- `src/core/threading_posix.cpp`: a thread created suspended said so in one lock and counted the suspension in the next.
  A `Resume()` in between found nothing to resume, and the thread then slept for ever. When it was the XMA decoder's
  thread, the game ran until something played an XMA sound (the end of a mission): XACT's thread waited for the decoder
  holding XACT's lock (0x82365690) and the main thread spun on it, a frozen game. Both now happen in one lock.

## rexglue-saves.patch

- `ContentManager::ListContent` listed a save whose header file (`Headers/00000001/<name>.header`) was missing or broken
  as uninitialized memory: `XSUCCEEDED` is true for `X_ERROR_FILE_NOT_FOUND`. GoldenEye looks for its save by name,
  didn't find it, and wrote a blank one over it at once. A header now counts only if it matches the folder it is for;
  without one, the save is listed by the folder's name.
- `XamContentCreate` with "create always" deletes the save before the game writes the new one. The old one is first
  copied to `/data/reeye/user/save-backups/584108A9/`: `beansave.dat.last` (put back at the next start if the save is
  missing or empty) and, once per session, `beansave.dat.<date and time>` (the newest 20, to put back by hand: copy the
  folder's files into `B13EBABEBABEBABE/584108A9/00000001/beansave.dat/`).

## rexglue-unhandled-fault.patch

- `system/mmio_handler.cpp`: a memory fault that is neither MMIO nor a watched page is a crash. The signal handler
  used to return, and the instruction faulted again for ever: a frozen game, about 200,000 faults a second and nothing
  in the log. Now `crash:` lines give the address, the host code's address (as a distance from a known function), the
  guest's registers and its callers (look those up in `work/game/generated`), and the program aborts (`crash.txt`).

## ffmpeg-ps5.patch


- `config_ps5_x86_64.h`: FFmpeg's Linux x86-64 configuration without what FreeBSD lacks (`malloc.h`, `memalign`,
  Linux headers).

## goldeneye-ps5.patch

- `src/ge_hooks.cpp`: GoldenEye-Recomp's Windows-only parts (relaunching itself, the raw-mouse window and cursor
  capture, `GetAsyncKeyState`, the watchdog's `VirtualQuery`) are left out on the PS5: no relaunch, no mouse look and
  no keyboard yet, and the diagnostic stack walk is skipped.
- `src/ge_hooks.cpp`: the hooks read and write guest memory at `base + address`, which is right on Linux only. The
  PS5 (like Windows) keeps the 0xE0000000 range 4 KB further on (`PhysicalHostOffset`, as the recompiled code's
  `REX_PHYS_HOST_OFFSET`), so every access goes through `GH(base, address)`. Without it the GPU-completion hook
  wrote the ring read pointer, and the watchdog its semaphore release, 4 KB away from the fence block the game and
  the GPU use (at 0xFFC9B000): the game never saw a frame finish and never showed one.
- `src/ge_hooks.cpp`: on the PS5 the hooks wait ~3 s (not 80 ms) before forcing a frame through, and the watchdog ~3 s
  (not 0.5 s) before releasing the GPU's semaphore. A shader compiles on the GPU thread for 150-220 ms there, several
  in a row on a new scene; counted as deadlocks, they made the game reuse command memory the GPU and the render
  worker had not processed yet (an empty resolve, then a call to 0 in sub_821A4750), or skip frames (black screen).
- `src/ge_hooks.cpp`: `ge_look_upright` (default true) sets Look Up/Down to Upright, bit 0x8 of the settings word at
  `[0x83088228] + 0x298` (the mousehook's `LookUpright`, "non-inverted"). Set when the settings appear or are
  rewritten as a whole (other bits change), and once at the first mission; a change of that bit alone is the player
  using the option and is kept. Each change is logged (`reEye: Look Up/Down set to Upright`).

## goldeneye-perf.patch

`src/ge_perf.cpp` and its hooks in `ge_config.toml` (after `ge_diag_vdswap`).

- **Late frames are shown at once** (`ge_late_flip`, 0x8219916C). The game's Direct3D paces frames in its swap callback
  (0x821990B8, on the GPU's swap interrupt): the frame's target is the last one's vblank + 1. When that vblank has
  gone by, it compares how much of the refresh has passed (r8, percent) with the "present immediate threshold" (r26,
  the low byte of the swap's argument), and above it the frame waits for the next vblank, while the GPU command
  thread sits in `WAIT_REG_MEM`. A 17 ms frame took 33 ms. The hook raises the threshold for late frames; frames on
  time still wait for their vblank. The main loop (0x821898D0) counts ticks from the clock (0x82189E1C), so the
  game's speed doesn't depend on it.
- **The `reEye perf` line** (PS5 only), at each present (0x82199948): once a second under 57 fps, every 10 s
  otherwise. The game's time is the frame minus Direct3D's waits for the GPU (0x82198A90 begins and 0x82198AC0 ends
  each) and the main loop's 60 fps limiter (0x82189DE0 to 0x82189E0C); `cpu` is what its thread really ran. The GPU
  command thread's time is the frame minus its waits.

## goldeneye-coop.patch

Co-op in the solo missions: `src/ge_coop.cpp`, its mid-function hooks at the end of `ge_config.toml`, and the file in
`CMakeLists.txt`. Platform-neutral (no `REX_PLATFORM_PS5`): it reads controllers through ReXGlue's input system.

The XBLA game logic is the N64 code converted to C++, so the
[N64 decompilation](https://github.com/n64decomp/007) names what the hooks touch. The engine runs up to four players
for multiplayer; a level is "multiplayer" mostly because `getPlayerCount()` (0x820C9AF0) is 2 or more.

- **More players** (0x820AE1C0, the stage start): one per controller that is on, the starting controller first, when
  a solo mission starts in co-op.
- **Co-op or one player**: the main menu (`sub_820F7968`, entry 0) reads CO-OP MISSION in place of SELECT MISSION
  (0x820F7B0C) and a hint saying the choice (0x820F7C84); the difficulty menu gets a line before "DIFFICULTY:"
  (0x820F8098). The menus' text is UTF-16BE; the new text goes in system-heap buffers. Triangle on any controller
  changes the choice; it starts on co-op when two or more controllers are on (`ge_coop`, on) and on one player with one, and starts over when that count changes. Friendly fire (`ge_friendly_fire`, on): off, `record_damage_kills` (0x820BED38) ignores a partner's hits (shooter r6 is
  their player number, -1 for guards).
- **No RETURN TO ARCADE** (the main menu's entry 7, `XLaunchNewImage("XLNI_DASH_ARCADE")`, crashed): hidden at its
  "shown" checks, 0x820F7A24 in the constructor and 0x820F76BC / 0x820F7734 in the highlight's moves.
- **The watch full screen**: while a player's `watch_animation_state` (+0x2E8) is set, the screen layout is the solo
  one and the frame's three player loops draw that player only: `lvlRender`'s two (count 0x8209EC58, players
  0x8209EC90 and 0x8209EE78) and the HUD and watch overlay's (0x8218930C, 0x82189324). Each takes the players in a
  shuffled order.
- **The watch is its player's** (`ge_coop_joy`, the entries of the controller reads 0x820A0148 to 0x820A05B8): while
  the current player's watch is up, controller 0 (solo's "controller 1", which the watch menus read) is that player's.
  Start (0x820B9E20) opens the watch only when nobody else has theirs up. `lvlSetControlsLockedFlag` (0x8209F57C)
  stays on while anyone's watch menu is up (state 5 or 0xC); each player's watch tick set it.
- **Solo rules** at the `cmpwi r3,1` after a `getPlayerCount()` that chooses solo or multiplayer: the solo setup
  with guards and objectives (`setupLoadFiles`, 0x820D250C), solo player data with no time or point limit
  (`lvlStageLoad`, 0x8209F764), no multiplayer game-over rules (`lvlManageMpGame`, 0x8209FA20), the mission's start
  pad (0x820C0638, 0x820BF628), the objective messages (0x820BFA64), a guard's hit in `record_damage_kills`
  (0x820BEDBC, 0x820BEE30, 0x820BEEA0, 0x820BEEE8, 0x820BF004: the multiplayer branches index the players' arrays
  with the shooter, -1 for a guard), no "kill count"/"died" messages (0x820A6704, 0x820A6964, 0x820A6A5C), the
  player's own crosshair and auto-aim options (0x820BDE30, 0x820B0838, 0x820B08F8; the solo player data turns
  multiplayer's off). Everything that loops over the players sees the real count.
- **The level loads as in solo** (`setupLoadFiles`): objects and monitors don't respawn once destroyed (0x820D0B88,
  0x820D1A84; multiplayer sets PROPSTATE_RESPAWN), the mission's own weapons (0x820D14B8), the solo "don't load"
  mask (0x820D2A78) and the mission's ammo crates (0x820D2EB8).
- **Each player's options**: the on/off options are bits of the profile on the player's controller, getter(player)
  0x820C2C28 (3, Look Up/Down: Upright), 0x820C2CC0 (4, auto-aim), 0x820C2DF0 (5), 0x820C2E88 (6, crosshair),
  0x820C2D58 (7), 0x820C2F20 (8), 0x820C2FB8 (9), 0x820C3050 (0x12), each with a setter(player, value) 0x58 bytes
  on. For players 2 to 4 the hooks at the getters' and setters' entries answer and keep the value themselves
  (another controller can resolve to a profile, player 1's or one with other options), player 1's values (bits of
  the words at profile + 0x298) until the player picks. The watch menus run as player 1, so while a player's watch
  is up the hooks take its calls as that player's. The control style (profile halfword + 0x31C, bits 8-10) is
  answered the same way at the getter 0x820EB880 and the setter 0x820EB840. Values and changes are logged.
- **Sound for every player** (0x820CABFC, 0x8214465C): each player's sound listener is numbered at player + 0x2150,
  but the numbering counts the players of a multiplayer game, 1 in a solo mode, so in co-op the players shared
  listener 0 and the last one written won. Each co-op player gets their own; a sound is heard from the nearest
  listener. The listener count (0x821446C0) is logged.
- **The sky** (0x821181DC): the frame's sky and fog setup reads the current player once (Dam's fog follows height);
  in co-op it reads player 1.
- **No multiplayer pause menu** (0x8213C158, its tick, with the count in r26).
- **Guards tick once a frame** (around `chrTick` in `propsTick`, 0x820CFBE8 and 0x820CFBF0): the level draws once
  per player and each draw runs `propsTick`, which ticks the guards by `g_ClockTimer`. In views after the frame's
  first, `g_ClockTimer` is 0 during their tick, so they are placed for that screen but don't move or think again.
- **The split screen** (0x821033F0): the screen layout takes the co-op count; solo modes give it 1.
- **Controllers** (0x820CA110, player to controller port): in a solo mode the game gives every player the starting
  controller.
- **Guards** (around `chrlvActionTick` at 0x82130278 and 0x8211E94C): a guard's AI and attacks aim at "the current
  player", which is the nearest live player for each guard while it thinks.
- **"Bond is in the room with pad"** (0x82127668 in `check_if_actor_is_at_preset`, the room compare): any live
  player in the pad's room counts. That player becomes the current one for the rest of the chr's tick, and the chr's
  script follows them for 30 s (`ge_coop_guard_pre`), so a scripted sequence such as Dam's bungee jump is about the
  player who got there.
- **Dead guards stay** (`ge_keep_bodies`): chrlvTickDie's call to chrlvActorFadeAway (0x8212AD34) marks the guard;
  chrlvTickDead (0x82123C20, the 90-frame fade that frees the slot) is skipped for marked guards, unless fewer than
  4 of `g_ChrSlots` (0x830612F4, count 0x830612F8, 0x2A4 each, free when ->model at +0x1C is 0) are free, when the
  oldest one fades. The AI command's fade (0x8212B928) is unchanged.
- **Mission scripts**: "if Bond is dead" (0x821359D8, the current player's `bonddead`) is true only when every
  player is down; "if Bond's y is below" (0x8213541C) compares the lowest live player. Dam's ending script
  checks the first every tick and leaves for good on it. "Bond in the room with pad" (0x82133120, each chr and pad
  once) and "all objectives completed" (0x82135B7C, on change) are logged. On the Dam (stage 0x21) "all objectives
  completed" is no while a player is down, so the bungee jump without them fails the mission.
- **Objective messages for everyone** (0x820CC53C in `display_objective_status_text_on_status_change`):
  `hudmsgBottomShow` gives each player of a multiplayer game their own messages, so "Objective A: Completed" went to
  the player whose HUD noticed the change. In co-op it is shown to every player too, and logged.
- **Down and back** (0x820BF668 in `mp_respawn_handler`, 0x820BFC3C, 0x820BFD2C): a dead player waits as in
  multiplayer, but comes back only when a live partner within 200 units of the body has held Cross (A) for 150
  frames (in place of multiplayer's button press; letting go starts over; both see a 20-cell bar), next to a partner. Multiplayer's "press
  start" under the dead player's view (0x8213D614, text 0xA022) says to wait for a partner, then the revive's
  progress. The revive keeps the inventory: `mp_respawn_handler` jumps from its `bondinvReinitInv` (0x820BF7D8) past
  the ammo reset and the starting items (0x820BF8E0). `g_isBondKIA` is cleared while a partner stands; the
  solo death camera (then "mission failed") once nobody is. Messages go through `hudmsgBottomShow` (0x820B4260). The body doesn't fade out
  (0x820BFC24, `currentPlayerStartChrFade` to 1 in place of 0) and stays on the radar (0x820CBBE4).
- **Item names** (0x820BDDD8 in the player's tick): the setup adds the mission's key and gadget overrides to the
  current player's list (player + 0x129C, next at + 0x20, `bondinvAddTextOverride` 0x820C1DE8), and in co-op that is
  the last player. They also say which item an inventory object is, so without them Facility's door decoder was
  item 0 ("-") and couldn't be used. Every player shares the longest list. Each player's inventory (count, key flags)
  is logged when it changes.
- **Shared keys** (0x820C14C0, `bondinvCheckHasKeyFlags`): a door's key flags are checked against every co-op
  player's inventory (items at player + 0x1288: type 2 = prop, prop +4, next +0xC; a key obj's type byte +3 is 4 and
  its flags are at obj + 0x80), and logged.
- **Hats** (`ge_hat_pickup`, also 0x820BDDD8): in co-op, Cross within 120 units of a hat lying free (an obj of type
  0x11 whose prop, obj + 0x10, has no parent at prop + 0x20) calls
  `hatCreateForChr(player's chr, the hat's model, 0)` (0x820E3EA0) and `objFreePermanently` (0x820E0138) on the floor
  one. The hats looked at are `g_HatSlots`' (0x82F303F0, 10 x 0x80, `hatCreateForChr`'s) and those shot off
  guards (most come from the level's setup), remembered at 0x8212900C (`propobjSetDropped(chr->hat, 4)`). A downed
  partner in revive reach comes first, and a player already wearing one doesn't take another. Each Cross press that
  finds no hat logs why.
- **Runway's tank** (0x820C9B40, `set_cur_player`): bondview keeps the player's tank in globals (`g_PlayerIsInTank`
  0x82F1F8D4, `g_WorldTankProp`, `g_PlayerTankProp`, the Y offset, 0x82F1F8EC to 0x82F1F920 for its turn, turret,
  can-enter and damage, and the get-in animation's 0x82F1F19C, 0x82F1F444, 0x82F1F470, 0x82F1F898, 0x82F1F8A0,
  0x82F1F8B0). Each co-op player keeps their own copy, swapped in when they become the current player (also by the
  hooks' own player switch). The engine sound handles (`g_TankSfxState`, 0x82F1F8E4) stay shared. One driver: the
  "get in" branch (0x820BA7E4) jumps to the button's off-tank use (0x820BA8E8) while a partner drives.
- **Objective items** (0x820C1630, `bondinvHasPropInInv`, return_on_true): its callers are the "collect" and
  "deposit" objectives (`get_status_of_objective` 0x820CC0D0) and the scripts' "if Bond collected the object"
  (0x82133160, Runway's plane and its key). In co-op it answers whether any player's inventory holds the prop, and
  logs who carries it.
- **Copied key** (0x820A4238, `get_keyanalyzer_flag`, return_on_true; player + 0x1118 `copiedgoldeneye`): its one
  caller is the "copy an item" objective; in co-op it answers for every player.
- **Frigate's hostages** (0x82132A6C, after `chrCanSeeBond` in the script command 0x3C "could I walk to Bond"): a
  freed hostage escapes at its spot only when not seen, and in co-op the nearest player nearly always saw it. When
  the command is followed by `text_print_top`, `goto_next(label)` and that label's `guard_remove_fade` (only
  Frigate's escape has that shape), co-op answers "not seen".
- **Kept bodies count as gone** (0x82132200, jump 0x821321D4, the script command 0x31 "if chr doesn't exist" after
  it found the chr): a chr in `ge_keep_bodies`' list takes the "doesn't exist" branch, as a faded body did.
- **Gadget in hand** (0x82133224, jump 0x821321D4, the script command 0x59 "if Bond has this item equipped", which
  reads the current player's hands): Frigate's bombs (scripts 0x1002/0x1003) check for the bomb defuser right after
  a player's gun tick marked the bomb as used on (`openstate` 0x40), and in co-op another player was often current,
  so the bomb blew up. For the items that mark what they're used on (0x26 door decoder, 0x27 bomb defuser, 0x32
  explosive floppy, 0x37 data thief, 0x49 DAT tape), co-op answers yes when any live player holds it.
- **Thrown item** (0x8213318C, after weaponFindThrown 0x820DC8E0, the script command 0x57 "if this item was thrown and
  lies still"): the search goes through every prop and its children, and in co-op the players' bodies hold their items
  as children. Surface 2's script failed the helicopter's objective when a player only took a remote mine out. Items
  in players' hands are left out (Dam, Frigate and Silo use the command too).
- **Aimed at** (0x82132C28, after 0x821268A0, the script command 0x45 "if Bond aims at me"): it reads the current
  player's view, which for a chr's script is the nearest player's. With the partner a bit nearer, Bunker 1's Boris
  ignored the player who aimed at him. Any live player counts now.
- **Distance to a pad** (0x82133044 and 0x821330A8, after `chrGetDistanceFromBondToPad` 0x82126600 in the script
  commands 0x52/0x53): in co-op the distance is the nearest live player's, so "nearer than" holds when any player is
  and "farther than" only when all are. A background script (a chr without a prop, from the stage's 0x1000+ AI lists)
  then keeps that player as the current one until its turn ends (`ge_coop_guard_post`), so its next checks read the
  same player (Statue's Valentin script: walk away or hold a gun).
- **Frigate's sea** (`ge_remaster_water`; 0x8209ECFC, where the level render skips the classic sky 0x8214AFC8 unless
  0x82F0DF11, the classic-graphics flag, is set): with the remastered graphics on Frigate (stage 0x1A) whose
  environment (0x828587F0) has water (+0x34), the classic sky function runs with its cloud layers skipped
  (0x8214B094 → 0x8214B13C), so only its water plane is drawn.
- **Melee on R3** (`ge_melee`, solo and co-op, from 0x820BDDD8's per-player tick): a click of the right stick
  (which the game doesn't use) on the player's controller queues the fist's strike (PUNCH1/PUNCH2_STRIKE, 0x1E/0x20;
  the knife's slash for a knife) on the right hand (player + 0x928, 0x3A8 per hand) through its
  `weapon_current_animation` (+0x28), which the gun tick starts from idle. The strike's motion is generic, so the gun
  goes through it (the sniper rifle through its rifle-butt keyframes). At the strike (0x820AD0E4, jump 0x820AD0E8)
  the hand's firing status isn't set for a gun, so it doesn't fire; instead, in that player's render pass
  (`chraiCheckUseHeldItems`, 0x820CDDEC) `chraiFistAttackHandler(0, ITEM_FIST)` (0x820CD9E8) hits the chr in
  reach.
- **The R3 hit's motion** (0x820AD0F4, after `gunSample1PTransform` filled the hand's matrix at +0x7C): for a gun,
  the rotation is blended a quarter of the way from identity (re-orthonormalized) and the translation scaled to 0.35.
- **R3 off for the game** (0x820A00D8, the store of a controller's button word built in 0x8209FEE0): with
  `ge_melee`, bit 0x80000 (R3) is cleared; the game crouches on either stick click.
- **Doors and bodies** (0x820D7FE4, jump 0x820D8090, in the check for props a moving door would hit): a chr or player
  prop whose chr is dying or dead (actiontype 4/5; a player only when down) doesn't stop a door.
- **Co-op fog** (0x82117CB8 in `fogLoadLevelEnvironment`, r3 = player count): 0 in co-op, so the stage's solo
  environment (fog, sky, clouds, z range) is loaded rather than its multiplayer one or the generic 200 entry.
- **Co-op settings** (Help & Options, menu 0x21: draw 0x820FDD50, interface 0x820F1248): the list's 5 entries (lang
  ids at 0x8272C344, BACK = 0x9D66 last) become 6 (0x820FDE98, the draw loop's end), CO-OP SETTINGS before BACK; the
  6th's text replaces BACK's id after `langGet` (0x820FDDA0/0x820FDDA4). The crosshair's pick (0x8272C358, entry 4
  for anything below the 4th) is corrected for the 6th from its y (0x8272B380) at 0x820F134C, where Cross and Circle
  are known; that hook also runs the settings page (the same list, other words) and jumps past the game's own handling
  (0x820F14C4). A change sets the cvar and `SaveConfig`s `ge.toml` (the executable's folder, `/data/reeye` on the PS5).
- **The split** (0x82103434): the two-player layout (1 top and bottom, 2 side by side, from the profile's
  multiplayer option 0xF) is `ge_coop_vertical`'s in co-op.
- **Players pass through each other** (0x820CDFA4, which replaces GoldenEye-Recomp's online-only hook there); guards
  still collide with every player.

## goldeneye-testbots.patch

The test bots (`ge_bots`): `src/ge_bots.cpp`, `src/ge_botnav.h` (the way) and `src/ge_botplans.h` (what to do in each
mission). It applies after `goldeneye-coop.patch` and touches it in one place: a bot's control style is style 0.

- **One hook** (0x820AE270, in the frame tick before the controllers are read at 0x8209FEE0). A virtual input driver
  gives the runtime one pad per bot, merged with the real ones. The view angles (player + 0x254/0x264) are written
  directly, no faster than a hand turns.
- **The way**: A* over the level's floor tiles (stan; the first is at 0x82F6531C + 0x80) pulled straight through
  their edges. Furniture isn't in the floor, so a bot that gets stuck searches a 42-unit grid around it with the
  game's own line test (`stanTestLineUnobstructed` 0x82112020; top 0 and bottom 1 ignore heights, as a player's step
  does). Doors: Cross at them, their key first (from the floor or the guard who has it), their switch (setup type 19)
  or padlock (type 38).
- **The plans**: each mission is a table of steps in groups (object tags, chr numbers and pads of its setup, and the
  objective bit its script sets when the step worked). Both bots take steps of the first unfinished group.
- **By force**: a bot stuck for 4 to 7 seconds is moved to the next point of its way, a door that doesn't open in 5
  seconds is opened, a thing that takes no damage is destroyed. Each is a `reEye bots: FORCED` line in the log.
- `ge_bots_stage` and the campaign start missions through the main loop's next stage (0x82423DFC). They also
  set what the menus have selected (stage 0x8272B370, entry 0x8272B374, difficulty 0x8272B378): the end of a mission
  reads that again to save its time and to fill the report page.
- **No vibration** (0x824083A4, where the game's `XInputSetState` calls the system): the motor speeds are zeroed for a
  controller a bot plays with, unless `ge_bots_vibration` is on. `ge_bots_still(port)` tells which those are.

## goldeneye-z-dualsense.patch

What a DualSense does beyond the 360 controller: `src/ge_dualsense.cpp`, `src/ge_dualsense.h`, and its settings page in
`ge_coop.cpp`. The `z` keeps it last: it builds on the patches above. The game side decides what each controller should
feel, show and play; `ps5/dualsense_ps5.cpp` does it (elsewhere a stand-in, which writes it to the log when
`REEYE_DUALSENSE_LOG` is set).

- **Each player's tick** (`ge_coop_player_tick`, 0x820BDDD8, solo too). From the player's two hands (player + 0x928,
  0x3A8 each): the weapon (+0), its state (+0x24, the N64's `GUN_ANIM_STATE`) and the rounds in the magazine (+0x2C). A
  round less is a shot. A gun's magazine size and automatic rate come from the game's weapon table (0x82421968, 0x38
  each, `WeaponStats` at +0xC). Health and armour are floats at player + 0x1E4 / 0x1E8.
- **The trigger's press point**: the game takes L2 and R2 as pressed above 15 of 255 (0x820A00E4), long before a
  DualSense trigger set to give way does. So a gun with such a trigger tells the controller side where to report it
  pressed and released, and the game sees 0 or 255.
- **When the game stops** (menus, loading, the watch) nobody sets the controller, and after a quarter of a second its
  triggers are free and its light is the PS5's again.
- **The speaker** (0x82144920, the game plays sound r4 with the sound manager r6): sounds a player's hands and watch
  make are also sent to their controller. They come from the game's own bank: the manager's table (+0xC) turns the
  number into a cue, `sfx.xsb` the cue into a wave, and `sfx.xwb` has it as 16-bit PCM.
- **Gyro aiming** adds the controller's turn to the view angles (player + 0x254 / 0x264, degrees); `ge_gyro` 1 only
  while the player aims (+0x22C).
- **A test bot's controller** (`ge_bots_still`) gets no knocks, no trigger effects and no gyro: nobody holds it.
- **The settings page**: Help & Options has 7 entries now, DUALSENSE after CO-OP SETTINGS. Its list starts one row
  higher (0x8272C35C, 122 instead of 150), or the last one would sit on the bottom edge of the screen (330 high).

On the PS5: triggers, light and motion through libScePad; haptics and speaker through libSceAudioOut's ports for a
controller (types 10 and 4, 48 kHz, 256 samples), one thread for each controller, asleep when nothing plays. The
actuators play the port only in vibration mode 1 and the motor levels work only in mode 2, so a controller changes to 1
once its port is open and goes back to 2 if it fails.
