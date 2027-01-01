# Changelog

## 0.3.1

- **The picture no longer freezes while the game goes on.** At any moment in a mission the picture could stop for good,
  with the sound and the controls still working. The game gave up on the graphics chip after counting a pause between
  two waits as one long wait. It now counts each wait on its own.
- A build of your own can have its own name (`art/name.txt`) and start-up picture (`art/pic1.dds`).

## 0.3.0

The first release for everyone.

- **The version on the main menu**, under the highlighted entry, so a photo or a video says which build it is. It is in
  `log.txt` and `crash.txt` too.
- **Missing game files are named.** If `/data/reeye/game/` lacks something, or the files are one folder too deep, a
  screen says what and where it goes instead of staying black.
- `log.txt` says when `default.xex` isn't the one the app was made from.
- **No test bots** in the releases: L3 + R3 does nothing special and the `ge_bots` settings are gone (`ge.toml` lines
  with them are ignored). A build of your own can still have them: `BOTS=1 ./setup.sh`.
- Forms for [reporting a problem](https://github.com/coru182/reEye/issues/new/choose), and a list of
  [known problems](https://github.com/coru182/reEye#known-problems).

## 0.2.29

- **DualSense features** (new, and only tried with a pretend controller so far). Help & Options > DualSense turns each
  on and off.
  - Adaptive triggers: every gun has its own R2, from the silenced PP7's light pull to the magnum's hard break. The
    shot leaves where the trigger gives way, automatic guns shake it at their own rate of fire, and it goes loose with
    an empty magazine and while reloading. L2 has a light resistance for aiming.
  - Haptics: each gun, hit and reload has its own knock, on the side of the hand that fired. If the PS5 doesn't let
    the app play them, the game's own rumble stays, as before.
  - Light bar: the player's health, green to red.
  - Controller speaker: your reloads, empty clicks, pickups and watch, from the game's own sounds.
  - Gyro aiming: off at first; while aiming, or always.
  - A test bot's controller gets none of the knocks and trigger effects, unless `ge_bots_vibration` is on.

## 0.2.28

- **Lost progress.** If a small file that goes with the save (`Headers/00000001/beansave.dat.header`) was missing or
  broken, the game didn't see the save, showed only Dam and wrote an empty save over it. Now the save is read without it.
- **Save copies.** Before the game replaces the save, it is copied to `/data/reeye/user/save-backups/`. If a crash
  interrupts the write, the copy is put back at the next start. The save each session started from is kept too (the
  newest 20).
- **Crashes are reported.** Some crashes looked like a freeze and left nothing in `log.txt`. Now the game closes, and
  the log's `crash:` lines say where it happened.
- **Test bots and the campaign.** Going from one mission to the next, the bots didn't tell the menus which mission they
  were on, so the end of Bunker 2 was saved as Surface 2's. This may be what crashed the game after Bunker 2; that
  crash wasn't reproduced, so the next log should tell.
- **No vibration while the bots play.** A controller a bot plays with stays still; it vibrates again when you use it or
  turn the bots off. `ge_bots_vibration = true` in `ge.toml` brings it back.

## 0.2.27

- **Test bots.** Two bots can play the campaign on their own as players 1 and 2, half speedrun, so bugs can be found
  by watching. They walk, open doors, shoot, use the gadgets, complete each mission's objectives and go on with the
  next mission. Off by default: start a co-op mission and hold both sticks in (L3 + R3) for a second to turn them on
  (again: only player 2 is a bot; again: off), or set `ge_bots` in `ge.toml`.
- What a bot can't do by playing it does by force after a while, and `log.txt` says so (`reEye bots: FORCED`, with the
  place). Those lines, `GAVE UP` and `objective ... FAILED` are the ones to look at.
- **A freeze, found by the bots.** Now and then the thread that decodes some sounds never woke up when the game
  started, and the game hung for good at the first sound that needed it (at the end of a mission, for example). A
  thread's start could miss its own wake-up call.
- **Surface 2 in co-op, found by the bots.** The helicopter's objective failed as soon as a player took a remote mine
  out: the script took the mine in that player's hand for one thrown on the ground.
- **Bunker 1's Boris in co-op, found by the bots.** Guards and allies only noticed the nearest player's aim, so with
  the partner a bit closer Boris ignored the one aiming at him and stood still. Now any player's aim counts.

## 0.2.26

- **Gadgets in other missions.** The bomb defuser's bug (a script that looks at one player's hands) was in every
  mission that checks a gadget used on something: Facility's door decoder, Bunker 1's data thief on the computers and
  Aztec's explosive floppy and DAT tape. 0.2.25's fix already covers them all; no other mission checks a gadget that
  way.
- **Statue: Valentin in co-op.** Once Bond meets Valentin, a background script ends the meeting (Valentin's men open
  fire) if Bond walks away or holds a gun. It looked at whichever player was current, often the partner. Now it
  looks at the player nearest to Valentin's spot.
- **"Bond near this spot" in co-op** counts the nearest live player everywhere: "near" when any player is, "far" only
  when every player is (alarms, spawns and sounds that wait for Bond to come close or leave).

## 0.2.25

- **Frigate's bombs in co-op blew up when defused.** The bomb's script checks that Bond holds the bomb defuser after
  someone uses it on the bomb, and in co-op it looked at one player only, often the one who wasn't defusing. Now a
  player holding the defuser counts (the same for the other gadgets used on things: door decoder, explosive floppy,
  data thief, DAT tape). Using the action button on a bomb, instead of firing the defuser at it, still sets it
  off, as in the original.
- Frigate on 00 Agent needs all five hostages to escape, so one dead hostage fails "Rescue hostages". That is the
  original rule (Secret Agent counts one hostage as already rescued, Agent three), so it stays.

## 0.2.24

- **Frigate's sea with the remastered graphics (a test).** The game draws the water plane only with its classic
  sky, which runs only in classic graphics; the remastered graphics have nothing for the water, so the sea was a
  flat dark blue. On Frigate the classic water plane is now drawn with the remastered graphics too (its clouds
  aren't). Not tried on the console yet: if it looks wrong, `ge_remaster_water = false` turns it off.

## 0.2.23

- **Less work per draw.** The first log with `reEye perf` lines shows what limits busy scenes: the thread that turns
  the game's drawing commands into the PS5's, not the PS5's GPU. It takes about 3.6 us a draw, 14 of a frame's 16.7 ms
  at 2,500 draws. Consecutive draws with the same textures now share them instead of describing them again, and a
  lookup on each register write is gone. How much it saves isn't measured yet.
  `vulkan_reuse_texture_sets = false` turns the first one off.
- **The log splits that thread's time** (a second `reEye perf` line): draws, copies, recording, submits, swap.
- The `reEye perf` line counts the level's characters again (it always said 0).

## 0.2.22

- **Frigate's hostages are freed again.** A hostage keeps its hands up until its captor "no longer exists", which in
  the original meant the captor died and his body faded out. `ge_keep_bodies` keeps bodies on the floor, so the
  captor never went away and the hostage never ran off, in solo and co-op alike. Scripts now count a kept body as
  gone (logged). 0.2.20's change (a freed hostage escapes at its spot in co-op) stays, but it wasn't the cause.

## 0.2.21

- **R3 no longer crouches.** The game crouched on either stick click, so R3 hit and crouched at once. With `ge_melee`
  on, the game doesn't see R3; the left stick click still crouches. `ge_melee = false` gives R3 back its crouch.
- **A tidier R3 hit.** With a gun, the fist's motion swung the arm so far that its cut end showed. The gun now jabs
  forward with a third of the fist's movement and a quarter of its turn.
- **Bodies don't block doors.** A dead guard (kept by `ge_keep_bodies`) or a downed co-op player lying in a doorway
  stopped the door half open. Doors now pass through bodies.
- **Co-op uses the mission's own sky, fog and draw distance.** The game picks them by the number of players, and a
  stage without a multiplayer setting (Surface, the Dam...) got the generic multiplayer one: black fog, no clouds and
  a shorter draw distance, which showed as a black band under the sky. A co-op mission now loads the solo one.

## 0.2.20

- **Frigate's hostages leave in co-op.** A freed hostage runs to a spot and escapes there only if Bond can't see it;
  otherwise it runs to another spot. In co-op "Bond" is the nearest player, and with two players on the deck one of
  them nearly always saw the spot, so the hostages kept running and never left. In co-op a freed hostage now
  escapes once it reaches its spot (logged).

## 0.2.19

- **R3 hits with the gun in your hand.** Clicking the right stick swings what you hold at whoever is right in front
  of you, with the punch's motion (the sniper rifle with its own rifle-butt motion) and the punch's damage, and
  fires nothing. With bare fists it is a punch and with the knife a slash, the same as firing. It works solo and in
  co-op, for every player. `ge_melee = false` turns it off.

## 0.2.18

- **Bunker's "copy the GoldenEye key" for both players.** The objective asked whether the current player had
  copied the key, so it showed completed for the player who did it and incomplete for the other. Now a copy by any
  player counts for everyone (logged).

## 0.2.17

- **Co-op by default with two controllers.** With two or more controllers on, the main menu starts on CO-OP MISSION;
  with one, on SELECT MISSION (one player). Triangle still switches. Turning a controller on or off starts over
  from that. `ge_coop = false` keeps the menus on one player.
- **Help & Options > Co-op settings.** A new page with friendly fire, the split screen (top and bottom, or side by
  side for two players), how long a revive takes (1, 2.5 or 5 seconds), picking up hats, and keeping dead guards.
  Cross on a setting changes it, and it is saved to `ge.toml` right away, so it stays for the next game. Square on
  the main menu no longer switches friendly fire.

## 0.2.16

- **Runway's tank in co-op.** The game keeps "the player's tank" once, for the one Bond of a solo mission, so in
  co-op a player off the tank undid the one standing on it (only both players on it could get in), and two players
  in it drove the same tank two ways, which showed as two tanks. Each player now has their own: one drives while
  the other is on foot. While a partner drives, the other can't get in and is told who drives. Getting
  in and out is logged. Streets' tank works the same way.
- **Objective items count for the whole team.** "Find the plane's ignition key" on Runway (and every "collect an
  object" or "deliver an object" objective) only looked at the current player's inventory. With the key on player
  2, objective A was completed for player 2 and incomplete for player 1, the plane didn't count it for both, and the
  mission ended with A failed. Now what any player carries counts for everyone, in the objectives and in the
  mission scripts. The log says who carries each objective item.

## 0.2.15

- **Busy scenes no longer fall from 60 straight to 30 fps.** When a frame took a little longer than 1/60 s, the game held it until
  the next 1/60 s, so a scene that could run at 55 fps ran at 30. Now a late frame is shown as soon as it is ready.
  The 60 fps limit and the game's speed are unchanged. `ge_late_flip = false` brings the old behavior back.
- **The log says what slows the game down.** While the frame rate is under 57 fps, a `reEye perf` line a second gives
  the time spent by the game's code, the GPU command thread and the GPU, what each waited for, and how much was on
  screen (every 10 s otherwise).

## 0.2.14

- **Picking up hats works.** 0.2.11 only looked for hats among the ones the game creates during play, but the
  guards' hats come from the level's setup, so none was ever found. Hats shot off guards are now remembered and
  can be picked up. Each Cross press that finds no hat says in the log why (how many hats are on the floor and how
  far the nearest is).

## 0.2.13

- **Facility's door decoder, for real.** The names of a mission's keys and gadgets also tell the game which item an
  object in the inventory is. In co-op they were set up for the last player, not the first, and 0.2.12 copied
  player 1's empty list over player 2's, so the decoder Dr. Doak gives player 1 was "-" and couldn't be used.
  Every player now gets the full list.
- **A revive progress bar.** While a partner holds Cross, both the reviver and the downed player see a bar filling
  up, in place of the percentage.

## 0.2.12

- **Facility in co-op: keys open doors for both players.** A door asked only the player at it whether they carried
  its key, and the mission gives a key to one player (the one the script was following), so the other one could
  stand at the door forever. A key any player carries now opens its doors for everyone. The log says which keys a
  door wants and which ones the players carry, and each player's inventory when it changes.
- **No more "-" in player 2's watch.** The names of a mission's keys and gadgets were set up for player 1 only, so
  player 2's showed as "-". Every player now sees the real names.

## 0.2.11

- **Wear a guard's hat.** In co-op, shoot a guard's hat off and press Cross next to it: it goes on your head, the
  way the game gives guards their hats, and your partner sees it (your own view doesn't show your head). A downed
  partner next to you comes first (Cross revives them), and you wear one hat at a time. `ge_hat_pickup = false`
  turns it off.

## 0.2.10

- **A revived player keeps what they had.** Coming back works as a multiplayer respawn, which empties the inventory
  and the ammo and gives the mission's starting items again, so keys, gadgets and mission items picked up or given
  (Facility's after the rendezvous with 006) were gone and a door could no longer be opened. In co-op the revived
  player keeps everything, in every mission.
- **Friendly fire on or off.** In co-op, Square on the main menu or the difficulty menu turns it on or off
  (`ge_friendly_fire`, on as before). Off, a partner's shots and explosions don't hurt; your own explosions still do.
- **One player by default.** The menus start on one player; Triangle switches to co-op (`ge_coop` is now `false`).
- **No RETURN TO ARCADE** on the main menu: it crashed reEye.

## 0.2.9

- **Guards' sounds near every player.** Each player has a sound "listener", numbered by a function that counts the
  players of a multiplayer game, 1 in a solo mode, so in co-op both players shared one and it sat with the last
  player written: player 1 heard no guards (shots or hits) once they were far from player 2. Every co-op player
  has their own listener now, and each sound is heard from the nearest one.
- **Player 2's Look Up/Down, for real.** Changing it in player 2's watch changed player 1's: the watch menus run as
  player 1, and player 2's controller could find a profile with Reverse. Players 2 to 4 now keep their own options
  and control style whatever profile the game finds, the watch changes the options of the player who opened it, and
  until they pick, they have player 1's. The log says each player's options when they change.
- **Revive by holding Cross.** Standing next to a downed partner says "HOLD X TO REVIVE"; holding Cross for 2.5 s
  brings them back, and letting go starts over.
- **"You are down"** in place of multiplayer's "press start" under a downed player's view, then "PLAYER 1 IS
  REVIVING YOU" with the progress.
- **Objective messages in co-op.** "Objective A: Completed / Failed" went to one player only (multiplayer gives each
  player their own messages); every player sees them now, and the log lists them.
- **Dam: don't jump without your partner.** Jumping off the dam while a partner is down fails the mission.

## 0.2.8

- **Dam's ending in co-op, again.** The ending script checks "is Bond dead" every tick before it waits for Bond on
  the bungee, and leaves for good when the answer is yes. In co-op that was asked about whichever player the script
  had, so a player who went down for a moment (waiting for a revive) ended it, and the jump never started. Scripts now
  hear "dead" only when everyone is down, and "Bond is below this height" goes by the lowest live player. The log now
  says which room checks the scripts run and whether "all objectives completed" said yes, so a log of a failed
  ending shows why.
- **Player 2's controls match player 1's.** The control style (which stick moves and which looks) is kept in the
  controller's profile too, and only the first controller has one: players 2 to 4 always had style 0 whatever player 1
  used, and the watch's control-style option changed nothing for them. Each now has their own style and on/off
  options, and until they pick one they have player 1's (Look Up/Down, auto-aim, the crosshair, aim control...).

## 0.2.7

- **Dead guards stay on the floor** until the mission ends, in solo and co-op (`ge_keep_bodies`, on by default). The
  game faded each body out 90 frames after its death animation and freed its chr slot; kept bodies skip that fade. A
  script's own "fade this guard away" still fades, and when fewer than 4 chr slots are free (reinforcements spawn into
  them) the oldest kept body fades as before.

## 0.2.6

- **Dam's bungee jump in co-op.** The mission scripts' "is Bond in the room with this pad" asked about one player,
  the one nearest the chr running the script, so the jump at the end of Dam didn't start for the player who got
  there. Any live player in the room counts now, and the script follows that player for the next 30 s (the jump,
  "Bond below this height", the ending camera). The same check starts other scripted moments in other missions.

## 0.2.5

- **A downed player's body stays.** Multiplayer fades a dead player's body out before the respawn, so the partner
  couldn't find it to revive them. In co-op it stays where they fell, and on the partners' radar, until they're back.

## 0.2.4

- **Each player's own options.** Look Up/Down, auto-aim, aim control, the crosshair and the other on/off options are
  kept in the profile of the player's controller, and only the first controller has one: player 2's Look Up/Down read
  as Reverse whatever they picked, and their changes went nowhere. Players 2 to 4 now keep their own (Look Up/Down
  starts on Upright, as `ge_look_upright` says).
- **Dam's sky in split screen.** Its fog is set once a frame from the current player, whoever the last player loop
  took in a shuffled order, so the sky changed from frame to frame. It follows player 1 now.

## 0.2.3

- **Revive a partner.** A co-op player who goes down stays down until a partner stands next to their body for
  2.5 seconds; then they're back up there. The partners get a message when someone is down, while reviving, and when
  they're back up. The mission still fails if everyone is down at once.
- **The watch, full screen, without flicker.** The frame has three player loops (the level, its second pass, and the
  HUD and watch overlay), each in an order shuffled every frame; 0.2.2 changed only the first, so the screen showed the
  watch or the other player's view at random. All three draw only the watch's player now.
- **Each player's watch is their own.** The watch menus read "controller 1": now the controller of the player whose
  watch is up, so each player pages it, picks their own control style and closes it with their own controller. Only
  the player who paused can close the watch, and Start does nothing for the others while it's up.
- **The pause holds.** Each player's watch tick turned the game's pause on or off, and the last one ticked won, so the
  game could keep running behind the watch. It's paused while anyone's watch is up.
- **"CO-OP MISSION"** in place of SELECT MISSION when the missions start in co-op: "SELECT MISSION: 2 PLAYERS" was
  too long and wrapped onto the next entry.

## 0.2.2

- **Co-op or one player, on the main menu.** SELECT MISSION reads "SELECT MISSION: 2 PLAYERS" when the missions
  start in co-op, and its hint says which; Triangle changes it there or on the difficulty menu.
- **The menu text shows.** The game's text is UTF-16; 0.2.1 wrote its co-op line in ASCII, which showed as a row of
  boxes on the difficulty menu (and hid "DIFFICULTY:").
- **The pause watch full screen.** Its text is laid out for the whole screen and ran off the top half. While a
  co-op player has the watch up, only that player is drawn, full screen.

## 0.2.1

Co-op fixes from the first test on a console:

- **Co-op or one player, on the difficulty menu.** A line above "DIFFICULTY:" says whether the mission starts in
  co-op and for how many players; Triangle on any controller changes it. `ge_coop` is now the choice the menu
  starts with.
- **Guards at their normal speed.** The level draws once per player, and each draw ticked every guard (AI, moves,
  animation): with two players they ran twice as fast. They now tick in the first player's view only, as
  multiplayer already did for objects.
- **Guards' hits work as in solo.** The damage code took its multiplayer branch, which counted each hit and kill
  for "player -1" (the guard), outside the players' arrays.
- **No "kill count" or "died" messages** in co-op.
- **Crosshair and auto-aim back.** They followed multiplayer's per-player options, which the solo player data turns
  off; now each player's own options (on for a controller with no profile).
- **Objectives can be completed.** The level loaded with multiplayer's object rules: destroyed objects came back
  (shot alarms reappeared on the Dam), the ground weapons came from the multiplayer weapon set, ammo crates had
  multiplayer amounts, and the "don't load with 2 players" flags applied. The level now loads as in solo.
- **Start opens the watch** (objectives, options) for the player who presses it, instead of the multiplayer pause
  menu.

## 0.2.0

- **Co-op missions (experimental).** With two to four controllers on when a solo mission starts, the mission is
  played in split screen, one player per controller, with its guards, objects and objectives (`ge_coop`,
  `ge_coop_players`, new). The engine already runs four players for multiplayer, and the level loader chooses the
  solo setup or the empty multiplayer one by the player count; `patches/goldeneye-coop.patch` starts a solo
  mission with more players and keeps the solo rules where the game asks "one player?":
  - Guards aim at the nearest live player.
  - Each player has their own controller.
  - There are no multiplayer time or point limits.
  - A player who goes down comes back next to a partner (Cross or R2), and the mission fails only when everyone is
    down at once.
  - Players pass through each other.

## 0.1.1

- **Split screen.** Up to four DualSense controllers: controller 1 is the user who started the app, 2 to 4 the
  other signed-in PS5 users (guests are fine) whose controllers are on, picked up within a second. Before, only
  controller 1 was read, so "press your start buttons" never saw player 2.

## 0.1.0

The first build to play: GoldenEye 007 runs on the PS5 in 4K, with sound and the DualSense.

- **Native 4K.** The game draws at three times the Xbox 360's 1280x720 and VideoOut shows 3840x2160. Both can be
  lowered in `/data/reeye/ge.toml` (`resolution_scale`, and the new `ps5_output_height`).
- **Look Up/Down: Upright.** Pushing up looks up from the start (`ge_look_upright`, new). The game keeps the option
  in bit 0x8 of its settings; it is set when the settings load or are rewritten, and at the first mission. Changing
  it in the game's menu is kept.
- **The right speed.** The 360's clock runs at its own 50 MHz: on the PS5 the runtime took the clock's resolution
  (81 ns) for its tick, and the game ran about 81 times too fast.
- **No crash when shaders compile.** A shader takes 150-220 ms to compile on the PS5. GoldenEye-Recomp's frame and
  GPU watchdogs (80 ms and 0.5 s) took that for a hang and forced frames through, so the game reused command memory
  the GPU still had (a call to address 0) or showed black frames. On the PS5 they wait about 3 s, and shaders compile
  before the draw that needs them (`async_shader_compilation = false`).
- **Smooth.** The heap checks that found the earlier crashes are only built in with `HEAPCHECK=1`.
- **Fibers without `getcontext`.** The PS5's own `getcontext` fills Sony's larger `ucontext_t` and overran every
  guest thread's fiber, damaging the heap at the first frame; a small stack switch of reEye's own replaces it.
- **The game's hooks on the PS5's memory.** With 16 KB pages, the 360's 0xE0000000 range sits 4 KB further on; the
  hooks now reach it through the same offset as the recompiled code, so the game sees its frames finish.
- **Diagnostics.** `crash.txt` (the call stack at an abort), optional `heapcheck.txt`, a build ID in every log, and
  `tools/symbolize-crash.sh`, which refuses a crash from another build.
- **The build pipeline.** `setup.sh` pins GoldenEye-Recomp, its ReXGlue SDK fork and reKing's PS5 toolchain, builds
  the ReXGlue CLI and recompiles the game from your own `default.xex`; `build-ps5.sh` compiles, links and packages it.
