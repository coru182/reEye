# Test bots

Not in the releases. To build with them:

```sh
BOTS=1 ./setup.sh /path/to/xbla-files && ./build-ps5.sh     # build-ps5/PPSA99070-<version>-testbots.zip
```

Two bots can play the campaign on their own, to look for bugs by watching. In a mission, hold both
sticks in (L3 + R3) for a second: the first time players 1 and 2 become bots, the second time only player 2 (a partner
for one person), the third time they're off. Player 2's bot needs a co-op mission; with `ge_bots = 1` or `2` in
`ge.toml` the menus offer co-op even with one controller, as the bots bring their own. After a mission the bots go on
with the next one. While you use a controller, its bot waits, and takes over again 4 seconds after you let go. A
controller a bot plays with doesn't vibrate, so it can lie on a table (`ge_bots_vibration = true` brings it back). They
don't run out of ammo and hardly ever go down (`ge_bots_immortal`). `log.txt` tells what they do in its `reEye bots:`
lines; `FORCED` (something they couldn't do by playing, so it was done for them), `GAVE UP` and `FAILED` are the ones
to look at.

| Setting (`ge.toml`) | Default | What it does |
| --- | --- | --- |
| `ge_bots` | `0` | Test bots: `1` plays players 1 and 2, `2` only player 2, `0` none. L3 + R3 for a second changes it while playing. |
| `ge_bots_stage` | `-1` | With `ge_bots`, the mission the bots start by themselves when the game opens: `1` (Dam) to `20` (Egypt). `-1`: none. |
| `ge_bots_difficulty` | `-1` | The difficulty of the missions the bots start: `0` Agent, `1` Secret Agent, `2` 00 Agent, `-1` the one selected. |
| `ge_bots_campaign` | `true` | When a mission ends, the bots start the next one. `false`: they stop at the menu. |
| `ge_bots_vibration` | `false` | A controller vibrates while a bot plays with it. |
| `ge_bots_immortal` | `true` | The bots don't run out of ammo and hardly ever go down, and the people they must protect are hard to kill. |

## How they work

The test bots (`ge_bots`): `src/ge_bots.cpp`, `src/ge_botnav.h` (the way) and `src/ge_botplans.h` (what to do in each
mission). It applies after every
`goldeneye-*.patch`. It touches two of them: in `ge_coop.cpp` a bot's control style is style 0, and in
`ge_dualsense.cpp` its controller gets no knocks, trigger effects or gyro (`ge_bots_still`).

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
- `ge_bots_stage` and the campaign select the mission in the menus (stage 0x8272B370, entry 0x8272B374, difficulty
  0x8272B378) and send them to their "run the mission" screen (0xC, through 0x8272B360), as a person's Start does.
  Up to 0.2.29 they only set the main loop's next stage (0x82423DFC): the menus stayed on the last mission's report
  (screen 0xD), and when the new mission ended that screen used its folder (0x82F61048), freed since. That was the
  crash after Bunker 2 and after Depot (0x820EC288 from 0x820F9200). Only the bots could start a mission that way.
- **The ending**: with its camera on (mode 7 at 0x82F1F920, set by the setup's script) the game doesn't say that it
  holds the controls (0x82F1E70C), and some missions, like Depot, stay there until somebody presses a button. The bots
  watch 5 seconds of it and press Cross. When every step is done and there is no ending for 3 minutes (an objective was
  lost, so the script waits for something that can't happen anymore), the mission is ended with the script's own
  function (0x820AE4D0) and a `FORCED` line.
- **No vibration** (0x824083A4, where the game's `XInputSetState` calls the system): the motor speeds are zeroed for a
  controller a bot plays with, unless `ge_bots_vibration` is on. `ge_bots_still(port)` tells which those are.
