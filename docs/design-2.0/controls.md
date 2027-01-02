# 2.0 design study 1/4: controls

Study only: options and a recommendation, no code. Read at `mml1-2.0` `66867ba51a`; every file cited below is identical
there and on the lane tree it was read from, so the line numbers are that tree's. Feature definitions and the user's fixed
answers: [README](README.md); the skip study's input facts: [cutscene-skip.md](cutscene-skip.md).

## Summary

1. **The game reads a digital pad only.** There is no analog value anywhere in its input: turning, aiming up and down and
   walking are all buttons, with a speed that ramps up while a button is held. Mouse and right-stick aim therefore cannot be
   "passed through"; they need a few `PC_HOOK()` sites that set Mega Man's heading and aim pitch directly.
2. **Buster movement depends on direction and action.** A forward or sideways run already continues at full speed.
   Firing delays a start from rest, interrupts walking and ends a backward run. While turning on the spot, firing
   also delays backing away or starting a walk. With run-and-shoot on, you can move straight out of that turn
   while firing the buster. Holding aim still plants your feet. Row 1 fires the buster. Row 0 kicks.
3. **Recommended:** option B below: a 2.0 control scheme with mouse / right-stick turning and aim pitch through hooks on the
   pad-input path only, the shot pitch taken from the 2.0 aim, run-and-shoot for the buster first, and one "OK" binding
   that the skip prompt and text mashing ask for. About 18 to 25 coder-days, after the 1.0 tag.
4. **Button pictures in text boxes** are glyphs of the game's own 12x12 font page. Swapping them per controller (and drawing
   key names) is its own task: it needs a census of which glyph codes are buttons, our own art, and a check that the swap
   does not move any text.
5. With the 1.0 scheme selected and run-and-shoot off, every new hook returns at once and the pad path is today's; the PS1
   bytes cannot change (`PC_HOOK` is PC-only) and the hooks live only on `mml1-2.0`.

## How it works today

"C" = read in the decompiled C; "data" = decoded from the built executable's data (the facts are kept, the bytes are not);
"doc" = taken from a project document; "not checked" = stated as a gap.

### The pad and the player's input

| Claim | Where | Read as |
|---|---|---|
| Once a pass `Pads_update` turns each pad's receive buffer into held buttons, new presses and releases (and a double-tap state for six buttons). `PC_HOOK(pads_update)` already sits at its entry. | `src/main/game.c:278`, `:307` to `:311` | C |
| On the PC the pad is always reported as a plain digital pad (`PC_PAD_ID_DIGITAL`); the buttons come from `pc_pad_sdl_mask()`. | `src/pc/runtime/pad.c:26`, `:51` | C |
| SDL input: the configured keys and gamepad buttons, plus the **left** stick as the four directions past a threshold. The right stick and the mouse are not read at all. | `src/pc/sdl/pad_sdl.c:235` to `:280` | C |
| Rebinding exists for 1.0 in the launcher's Controls page and in the config file's `[keyboard]` / `[gamepad]` sections, one host input per PS1 button. It changes host input only. | `docs/playing.md` "Controls" and "Launcher"; `src/pc/game/user_config.c`; `src/pc/launcher/launcher.cpp:25` | doc + C (located only) |
| Each pass `Player_step_input` copies player 0's input row into the player record (+0x11C held, +0x11E pressed, ...) from the pad (`D_800C0C26`), **or** from a scripted row while bit 0x20 of +0xBD is set, **or** clears it while bit 0x40 is set (scenes and stage scripts). Then the record's mode handler runs. | `src/main/game_8003BE40.c:183` to `:215` (the pad branch is `:190`) | C |
| **The game has its own two button layouts.** Each player record holds sixteen button masks at +0x124..+0x142, one per action, copied from `Actor_pad_mask_rows` by `Actor_pad_masks_load`; the row is Game_work +0x54. The START menu's pad-layout screen and the debug menu change it. | `src/main/game_8003BE40.c:3958`, `:126`; `src/main/game_8005ECE0.c:1008`, `:1029`; `src/main/game_80063058.c:179`, `:233` | C |
| The two rows (US): Up forward (+0x124), Down back (+0x126), **turn left/right** (+0x128/+0x12A) **L1/R1 in layout 0, d-pad Left/Right in layout 1**, side moves (+0x12C/+0x12E) the other pair, Circle the walk/steer modifier (+0x134), Cross jump (+0x138), **Square the main weapon, the buster** (+0x13A), **Triangle the special weapon** (+0x13C), L2 (+0x13E) quick turn and manual aim, R2 (+0x140) aim stance, Select (+0x142). | `Actor_pad_mask_rows` at 0x8008A04C, decoded from `build/us/ROCK_NEO.EXE` | data |
| Three more saved options sit beside the layout: Game_work +0x55 swaps the two pitch buttons (an up/down invert), +0x56 forces manual aim (no lock-on). All three come back from the save. Which in-game screen sets +0x55 and +0x56 was **not checked**. | `src/main/game_80064060.c:838` to `:840`; `src/main/game.c:824`; `src/main/game_8003BE40.c:1984`, `:3590` | C; screen: gap |

### Turning, aim, lock-on and the camera

| Claim | Where | Read as |
|---|---|---|
| The player record's mode byte +9 picks a handler from `Actor_action_first_handlers` each pass (0 idle chooser, 1 walk, 2 run, 3 steer, 4 turn, 5 quick turn, 0xE aim stance, ...); a weapon action (+0x174 bit 0x80 the main weapon, 0x40 the special) runs its own step first. | `src/main/game_8003BE40.c:466`, `:527` | C |
| **Turning** is a rate: while a turn button is held, `Actor_turn_accel` grows the turn speed +0xB4 by a step up to a limit and adds it to the 12-bit heading +0x56 (0x1000 = a full turn). In the aim stance the step is 4 and the limit 0x48 per pass. | `src/main/game_8003BE40.c:3666`, `:3695`, `:1886` | C |
| **Aim stance:** R2 held (or the stage-set Game_work +0x83 = 1) enters mode 0xE; letting go resets the aim camera. In it Mega Man stands still, Up/Down change the aim pitch +0x108 (by a ramping speed, clamped to +-0x200; the +0x55 invert picks which button raises it) and the turn buttons turn him. | `src/main/game_8003BE40.c:2914`, `:2528`, `:3590` to `:3640` | C |
| **Lock-on:** from idle, `Actor_seek_target` picks the nearest live, reachable actor within 0xD0 and stores it as the target. With a target, the aim step turns Mega Man towards it and moves the pitch towards its elevation (clamped +-0x1C0), unless manual aim is requested: L2 held (or, in the stage-set mode 1, unless R2 is held), or Game_work +0x56 set. | `src/main/game_8003BE40.c:3160`, `:1866` to `:1940`, `:1984` | C |
| **The buster's direction:** a shot's launch rotation is its own yaw (+0x64 of the shot) and `Camera_get_shot_pitch()`, which is the camera's aim pitch while the aim camera is up and **0 otherwise**. So outside the aim stance every shot flies level. +0x64 is set at spawn by `Player_start_hit_effect` (`src/main/nearobj_slots.c`): a copy of the heading +0x56 of that moment (traced by m7-aim20afix1; the function test `Pc_aim_lockon` runs spawn and launch). | `src/main/game_80037534.c:1210`; `src/main/game_800426F8.c:578`; `src/ovl/shl_05/text.c:98`; `src/main/game_80037534.c:1036` | C |
| **Camera:** the play camera follows behind Mega Man, so turning him turns the view; `Camera_set_aim_pitch` switches to the aim view with the actor's pitch. There is no free camera control in play; which `Camera_step_*` runs as the ordinary play camera was **not checked** (one behind-the-player step blends between two distances on a Select press). | `src/main/game_80037534.c:914`, `:1036`, `:994` | C; play-camera choice: gap |
| The game logic runs one pass per two video fields (30 a second; the play-time counter counts these). | `cutscene-skip.md` "The frame loop"; `docs/key-facts.md` | doc |

### What stops Mega Man while he shoots

| Claim | Where | Read as |
|---|---|---|
| **From standing:** `Actor_action_choose_idle` tests `Actor_test_held_weapon_request(rec) != 0 \|\| ...` first; with a fire button held (Square or Triangle, for a weapon whose row byte 0 is zero) the whole chain of move starters (`Actor_try_move_forward/left/right/back`) is skipped, and the walk starters behind it run only while no weapon action is active (+0x174 & 0xC0 zero). | `src/main/game_8003BE40.c:2103`, `:2124` to `:2133`, `:3088` | C |
| **While running:** the forward and side choosers accept the moving buster request. Facing 2 queues a new press for idle, interrupting backward movement. | `Actor_action_choose_by_facing` in `src/main/actor_actions.c` | C and New Game movement traces |
| Per weapon, two bytes of its 12-byte row (`D_80089A84` + 5 and + 6) also block the idle starters and turning while that weapon's action runs. | `src/main/game_8003BE40.c:3100`, `:3114` | C |
| **During the kick:** row 0 consumes the hit impulse at +0x198 and writes speed +0x44. Row 1 never enters this branch. Row +7 selects effect 128 (kick) or 129 (homing projectile), respectively. | `Weapon_step_normal_attack` in `src/main/weapon_attacks.c`, `Player_start_hit_effect` in `src/main/nearobj_slots.c` | C and linked weapon rows |
| The record has two animation channels (body +0xAC and weapon +0x104); while a weapon action runs, the weapon channel keeps its own animation. Whether the weapon animation can be shown over the legs of a run was **not checked** (it decides how run-and-shoot looks). | `src/main/game_8003BE40.c:259` to `:282`; `src/main/game_800426F8.c:369` | C; look: gap |

### Hooks today

| Claim | Where | Read as |
|---|---|---|
| `PC_HOOK(name)` calls are PC-only; each is a function of the PC runtime that does nothing until a handler is installed. The ones in the game loop today: `frame`, `idle`, `cpu_threads`, `pads_update`. | `include/pc_hooks.h:4`; `src/main/game.c:146`, `:150`, `:179`, `:308` | C |
| Rules: `VERSION_PC` code only in `src/pc/` or at `PC_HOOK()` sites; all 2.0 `PC_HOOK` lines live only on `mml1-2.0` (user 2026-12-01 23:37). | `CLAUDE.md` "Portability"; README; plan part 5a | doc |

### Text-box glyphs

| Claim | Where | Read as |
|---|---|---|
| A text byte below 0x84 is a glyph: a 12x12 cell of one font page in VRAM (texture page at x 0x3C0, y 0x100), 21 cells to a row, cell = byte % 21 and byte / 21; the pen then moves by that glyph's width from `D_8008AE7C`. | `src/main/game_800485E4.c:4923` to `:4940`, `:4970` | C |
| Which glyph codes are the button pictures (Cross, Circle, Square, Triangle, L1, ...), whether any text depends on the layout (0 or 1), and whether the font page is ever read back: **not checked**. | | gap |
| The US game's confirm button in text menus is Cross; text waits close on any face button held. | `cutscene-skip.md` "Text boxes" | doc |

## Options

All options share one input layer in `src/pc/`; they differ in how far into the game they reach.

### The 2.0 input layer (needed by every option)

- **Bindings become actions, not only PS1 buttons.** Today one host input maps to one PS1 button. 2.0 adds a few actions
  that are not PS1 buttons: *look/aim X*, *look/aim Y* (mouse motion, right stick), and *OK*. Everything else stays a PS1
  button, so the game and the 1.0 scheme see exactly what they see today.
- **"OK"** is a named binding the skip prompt and text mashing ask for (`ok_held()`, `ok_pressed()`): by default the
  inputs bound to Cross, plus the left mouse button while a text box waits or a menu is open (not in play, where it
  fires). It exists in both schemes and for pad, keyboard and mouse, as the skip answers require.
- **Mouse:** relative mode while the game window has focus and no menu is up; motion is summed between passes and used
  once per pass. **The mouse is taken only in play** (m7-titlemouse20a): from the program's start, and again from the first
  pass of the title's task (its intro and demos, PRESS START, its menu, Options, Continue's card screen), it stays the
  player's own, free with its pointer shown, through the load and the first scene and its skip prompt, until the first pass
  in which the game reads the pad for Mega Man (`pc_aim_steered`, asked in `pc_main.c` `poll_input_owner`, told to the layer
  with `pc_input_steer`). From then on the screen decides as before: taken in play, in scenes and in text boxes, free in
  START, in Options and at the Quit question, and without the focus. Motion made while it is free is not collected, and
  motion still waiting to be read when it is taken is dropped, so the camera does not jump. With scheme 1.0 it is never
  taken. `tests/test_title_mouse.py` holds the rule on every pass of its runs. **Right stick:** the same two actions as a rate (dead zone, response curve).
- **Settings:** mouse sensitivity, stick sensitivity, invert Y (one each for mouse and stick; the game's own +0x55 invert
  keeps applying to its pitch buttons only), and mouse buttons bindable like keys (left, right, middle, two side buttons,
  wheel up/down as presses).
- **Touches:** `src/pc/sdl/pad_sdl.c`, `src/pc/game/user_config.c`, the in-game options page (its menu is not this study's
  subject); the launcher keeps only its existing rebinding. No game code.
- **Size:** 4 to 5 coder-days with tests (scripted host-input tests of the action layer).
- **Built (m7-input20a, 2026-12-21):** `src/pc/features/input/`; how it works: `docs/pc-port/clock-and-pad.md`, "The 2.0 actions" (used by
  aim, run-and-shoot, glyphs, skip and the options/bindings pages).

### Option A: pad emulation only (no new hooks in game code)

- **What the player sees:** mouse X turns Mega Man by pulsing the turn buttons; mouse Y moves the aim pitch by pulsing
  Up/Down, but only in the aim stance (R2). Shooting still stops him.
- **How:** the PC layer converts motion into button presses at `PC_HOOK(pads_update)`.
- **1.0 guarantee:** with the 1.0 scheme the converter is off; nothing else changes.
- **Size:** 2 to 3 coder-days. **Risks:** feels poor: the game's turn ramps up (4 a pass to 0x48), so small mouse moves
  either do nothing or overshoot; no aim while walking; run-and-shoot impossible. Does not deliver the user's list.

### Option B: direct aim on the pad path, shot pitch from the 2.0 aim, run-and-shoot (recommended)

- **What the player sees (2.0 scheme):** WASD (or the left stick) moves and strafes, as layout 0 does with the d-pad;
  mouse X / right stick X turns Mega Man at once, mouse Y / right stick Y aims up and down, with the camera following his
  facing as today. Shots go where he aims, also while walking. With run-and-shoot on he keeps moving while he fires the
  buster. Lock-on: off while the mouse or stick is aiming; a held *lock-on* binding (default right mouse button / L2
  equivalent; on a controller also R2, the stance's own button, alone) turns the game's own lock-on back on for as long as it is held. Default keyboard and mouse bindings:
  left click buster, right click lock-on, E special weapon, Space jump, Shift walk, Q quick turn.
- **Hooks (all new, all on `mml1-2.0` only):**
  1. `player_input`, in `Player_step_input` right after the pad branch's `SET_INPUT(0, D_800C0C26)`
     (`src/main/game_8003BE40.c:190`): adds the pass's look X to the heading +0x56 and look Y to the **2.0 aim pitch**,
     a value the PC layer keeps (clamped to +-0x200, the manual clamp of `Actor_aim_pitch_step`, `:3622`, `:3638`; C), and
     clears the turn bits (+0x128/+0x12A) from the copied input so the game's ramp does not fight the mouse. It does
     **not** write the actor's pitch +0x108 (see "Who owns the pitch" below). On the scripted and cleared branches it is
     not reached, so scenes are never steered.
  1b. `aim_pitch`, in `Actor_action_aim_target`, one hook at two sites, each right before the `Camera_set_aim_pitch`
     call. Manual path (`src/main/game_8003BE40.c:1883`, after the `Actor_aim_pitch_from_input` call at `:1882`): in the
     2.0 scheme it stores the 2.0 aim pitch in +0x108 and 0 in the pitch speed +0x10C. Lock-on path (`:1947`): it takes
     the game's +0x108 as the pitch of this pass's shots and crosshair, and leaves the 2.0 aim pitch to the player: when
     the lock-on binding is let go or the target is gone, the pitch is the one from before the lock plus what the mouse or
     stick moved meanwhile. The heading stays where the lock turned him. (Until m7-lockaim20a the 2.0 aim pitch took
     +0x108 over and kept it: after a lock on something near and low every later shot went into the ground.)
     The lock starts from level, not from the 2.0 aim pitch, and a controller's press of R2, or of L2 before it, sets that pitch to 0, because
     no crosshair shows it there once he has not aimed for a second (m7-lockup20a, after the player's shots went into the ceiling). While the lock follows a target the look
     does not turn him: at a stick sensitivity of 9 or 10, or with a fast mouse, it is quicker than the lock's own turn (0x80 a pass).
  2. `shot_pitch`, in `Camera_get_shot_pitch` (`src/main/game_80037534.c:1210`): in the 2.0 scheme returns the 2.0 aim
     pitch (the PC layer's value; the lock's +0x108 while the lock follows a target) also when the aim camera is not up. One main function, so every weapon
     overlay that calls it is covered.
  3. `manual_aim`, in `Actor_manual_aim_requested` (`src/main/game_8003BE40.c:1984`): in the 2.0 scheme answers "manual"
     unless the lock-on binding, or R2 on a controller, is held. (Game_work +0x56 does the same for the whole game, but it is saved state; the
     hook leaves it alone.)
  4. Run-and-shoot is independent, on by default for players and off in developer runs (user, 2026-12-24;
     `src/pc/features/options/option_table.c:118`). With it on, the row 1 buster adds shots to the same
     ground movement as the identical input without fire. Both action handlers see the original movement
     inputs during movement with buster requests and shots hidden, so each chooser retains its own direction priority.
     A stationary shot keeps its original stance. The interact button also works during a buster shot, standing or moving (run at a door).
     Holding aim without the lock-on plants the feet for the aiming stance; with the lock-on he runs on (5). A fresh jump press keeps the original takeoff
     rules, but a jump button still held after landing is no new press. Airborne shots keep the original
     air and landing physics. Specials and the row 0 kick retain their own attack movement and recoil.
  5. Running while locked on (user, 2027-01-01; `src/pc/features/lock_run.h`), with Run and shoot on, scheme 2.0 and the game's Lock-On setting on.
     While the lock-on and a movement key are held, the game's own movement actions run and read the pad without the aim button; beside them the aim stance's
     own step (`Actor_action_aim_target`) runs once a pass for heading, pitch and camera alone. So the target, its reach and the turn of 0x80 a pass are
     the stance's, and speed, collision, steps, doors and animation are the movement's. Giving the stance movement instead would have needed
     a second copy of all of those. Without a movement key he goes into the stance past its first step, which would level the aim. Jump, quick turn and skates keep
     their own heading; a hit ends the view as it does in the stance; a special weapon and the kick stop him.
- **Who owns the pitch (review carry, m7-design2ctl1 #1).** The first draft wrote the mouse pitch to +0x108 in hook 1.
  That does not hold: the aim step runs after hook 1 in the same pass and owns that field. Read in C,
  `src/main/game_8003BE40.c`:
  - `Actor_action_aim_target` zeroes +0x108 (and +0x44..+0x48, +0x10A, +0x10E) on its first pass, phase byte +0xA == 0
    (`:1871` to `:1878`), so a pitch written before it is lost on entering the stance.
  - On the manual path it calls `Actor_aim_pitch_from_input(rec, 2, 0x40)` (`:1882`), which reads the forward/back
    masks +0x124/+0x126 as the two pitch buttons (`:3590` to `:3599`) and, through `Actor_aim_pitch_step`, changes +0x108
    by the ramping speed +0x10C (`:3606` to `:3641`). So Up/Down (W/S) held in the stance would move the pitch too.
  - Four more places zero +0x108: the fall out of the stance in `Actor_frame_update` (`:326`), the two hit reactions
    (`:1580`, `:1639`) and the stance exit `Actor_action_check_aim_exit` (`:2538`).
  - Every reader of +0x108 in the C of `src/main` is inside `Actor_action_aim_target` and `Actor_aim_pitch_step` (a
    `grep` of `0x108)` over `src/main/*.c`); the shot takes its pitch from the camera through `Camera_get_shot_pitch`,
    not from +0x108. Overlays and the remaining assembly were **not checked** for other readers.

  The plan therefore is:
  - **In the 2.0 scheme the PC layer owns the pitch** (the 2.0 aim pitch above). The game's field +0x108 is only a
    copy that hook 1b refreshes on every manual-path pass of the stance, for the aim camera (`Camera_set_aim_pitch`,
    `:1883`).
  - **Suppression is by overwrite, not by removing the call.** `Actor_aim_pitch_from_input` and `Actor_aim_pitch_step`
    write only +0x108 and +0x10C (`:3590` to `:3641`; C), and hook 1b sets both right after the call, so the result is
    the same as not calling them: the entry reset and the forward/back buttons no longer reach the pitch, and no
    statement of the original function is put under a condition. Forward/back then do nothing in the stance (Mega Man
    stands still there, as today).
  - **The game's own zeroing does not reach the 2.0 pitch.** Leaving the stance, a hit or a fall zero +0x108 as today,
    but the 2.0 aim pitch stays, so the aim is kept while walking (the point of hook 2). The PC layer sets it to 0
    itself when the scheme is switched and when a stage is set up.
  - **Lock-on path** (lock-on binding held and a target): the game's own code moves +0x108 towards the target
    (`:1887` to `:1947`, clamp +-0x1C0); hook 1b only reads it, for the shots of that pass.
  - **Off:** in the 1.0 scheme hook 1b returns at once at both sites and hook 1 writes nothing; the function runs as
    today. On the PS1 build both lines are empty.
  - **Open feasibility items** (settled by the first implementation task's tests, not by this study): (a) a functest of
    `Actor_action_aim_target` with the hook on, showing that entry, held forward/back and the lock-on hand-over give
    the pitch above; (b) the unchecked readers of +0x108 in overlays and assembly: one found there would mean writing
    the 2.0 pitch to +0x108 at that site too; (c) whether the aim camera accepts a pitch that changes by a large step
    in one pass (`Camera_set_aim_pitch` was read only at its start).
- **Built (m7-aim20a, 2026-12-21):** hooks 1, 1b, 2 and 3 and a fifth, `player_placed` (the stage set-up reset of the 2.0 pitch), in
  `src/pc/features/aim/`; how it works and what was not measured: `docs/pc-port/clock-and-pad.md`, "2.0 aim". Open item (a) is the function test
  `Pc_aim_hooks`; (b) and (c) stay open. Hooks 2 and 3 return a value, so their lines stand inside `#ifdef VERSION_PC`. Crosshair
  drawing (`src/pc/features/aim/crosshair.c`, with an off/on row and color, size and opacity rows in Options) and hook 4 (run-and-shoot,
  `src/pc/features/run_shoot.c`, m7-runshoot20a) are built too.
  With the mouse the crosshair shows whenever the mouse looked last. With a
  controller it shows while he aims and one second after, not while he only walks: the right stick out of its dead zone, the aim stance, or a
  shot; the user, 2026-12-25, m7-padcross20a. The exact rule: `src/pc/features/aim/aim.h`.
- **PS1 side effect:** none: `PC_HOOK` is empty on the PS1 build (`make check` proves it).
- **With the options off:** each hook first tests the scheme and option and returns at once with the game's own value
  (the separate per-merge 1.0 mode replay check was dropped on 2026-12-20, FOUND-Q4).
- **Size:** hooks 1 to 3 (with 1b) with tests 6 to 8 coder-days (one more than the first draft, for hook 1b and its functest); run-and-shoot 5 to 8 (more if the animation needs work); the
  input layer above 4 to 5; scheme switch and options entries 2 to 3; a scripted mouse-input replay for the tests 1 to 2.
  **About 18 to 25 coder-days** in all.
- **Risks:** (1) run-and-shoot animation: the arm may not blend over the run (the gap above); a fallback is the walk speed
  while firing. (2) Strafing into a wall while firing, and slopes, go through the normal move code, so collision is the
  game's; but some stage scripts may assume a firing Mega Man stands still (to be found by a replay with fire held).
  (3) Mouse feel at 30 passes a second: a turn lands once per pass; smoother motion needs the renderer study's
  interpolation. (4) A heading written outside the game's turn skips the turning animation (0xD); acceptable, or the hook
  requests it as the game does.

### Option C: B plus a free camera (the camera orbits on its own; movement relative to the camera)

- **What the player sees:** a modern third-person camera: the mouse moves the view, Mega Man runs in the direction the
  camera looks, and he faces his aim only while firing.
- **How:** besides B, a new camera mode in the play camera (yaw and pitch kept apart from the heading) and the movement
  starters rewritten to steer the heading towards the camera-relative stick direction.
- **1.0 guarantee:** same rule as B, but many more hook sites (camera steps, every move starter).
- **Size:** 15 to 25 coder-days on top of B. **Risks:** high: the camera code is shared with scenes and stage scripts
  (`Camera_*` queue, transitions), wall and room-edge behaviour of the camera was designed for a camera behind him, and the
  play-camera step itself is not yet identified (gap above). Better a later step once B is in players' hands.

### The 1.0 / 2.0 control-scheme switch

- **Where:** in the game's options menu (user answer Q4), page "Controls": *Control scheme: 1.0 (original) / 2.0 (mouse
  and stick aim)*, *Run and shoot: off / on*, sensitivity, invert, bindings. The launcher keeps its existing rebinding of
  PS1 buttons (pre-start) and gains nothing new.
- **When it may change:** only while that menu is open (the game is paused there); the new value applies when the menu
  closes, between passes, so no hook sees a half-switched state. The game's own layout (0/1) stays selectable in the
  START menu as today; in the 2.0 scheme the mouse replaces whichever pair of buttons that layout uses for turning.
- **Saved:** in the PC config, not in the save file (a control preference, like the bindings).

The option table puts Run and shoot on Game. Controls has Control scheme, Mouse sensitivity, Stick sensitivity,
Invert right stick, Crosshair, Crosshair color, Crosshair size, Crosshair opacity, Button pictures and Key bindings. The Key bindings page is the one of
[options-menu.md](options-menu.md), "The bindings sub-page" (built: `docs/pc-options-pages.md`, "Key bindings"): a row for each
of the sixteen buttons and OK, and three columns, Keyboard, Mouse and Controller. A mouse cell is not a field with a list to
choose from: like the other cells it waits for the press of the button itself (left, middle, right, the side buttons, button 6
to 32, a wheel notch up or down), and Square clears it. A cell shows every input its row has in that column.
An explicit assignment replaces a gameplay default on that source. The bindings page resolves conflicts. Right click pairs L2 with R2 while both mouse rows retain their defaults.
Mouse OK takes priority in menus and text. See `docs/playing.md` for the config spelling. The Options frontend
must store edits with `pc_option_set` and call `pc_option_moment(PC_OPTION_ON_CLOSE)` once between passes on close.

### Button pictures in text boxes

- **G1: swap the cells in the font page.** After the font page is uploaded, the PC layer overwrites the button glyph
  cells (12x12) with our own Xbox / Switch art, or with small key-cap pictures for keyboard ("Z", "Spc", a mouse icon).
  Text widths and line breaks stay the game's, so no box can overflow. PlayStation art = no swap (1.0 look). **Size:** 2
  days census + 3 to 4 days code and tests + the art. **Risks:** a key name longer than a cap does not fit 12x12 (short
  labels only); the census may find button pictures drawn another way.
- **G2: draw over the glyphs.** A hook in the glyph loop (`src/main/game_800485E4.c:4923`) records where a button glyph
  is drawn and the PC layer draws a picture of any width over it after the frame. Allows real key names but they overlap
  the following text unless the width changes, and changing widths moves text the game laid out. **Size:** 6 to 8 days.
  **Risk:** medium; layout drift.
- **Own task: yes.** It shares nothing with the aim hooks except the binding names, needs its own census and new art
  that must be ours (`docs/legal.md`), and is independent of the renderer only for G1.

## Recommendation

**Option B with G1 as a separate task; build order: the input layer and the "OK" binding first** (the skip and text
features need it too), then hooks 1 to 3 with a scripted mouse-input test, then run-and-shoot for the buster, then the
options entries. About 18 to 25 coder-days, then 7 to 8 days for G1 plus the art.

Why B: it is the smallest design that gives what the list asks for (mouse and stick aim, aim while moving, run-and-shoot)
while touching only the pad-input path, the aim step's two camera calls, one camera getter and the two choosers; scripted input in scenes never reaches
the aim hook. A is cheaper but does not deliver aim or run-and-shoot; C is a different game feel at a much higher risk.

What would change it: if the user wants a camera that moves independently of Mega Man (question 2), C becomes the goal
and B its first step. If run-and-shoot should cover every special weapon at once (question 3), add about a week.

## Decisions (user, 2026-12-06, updated 2026-12-24)

1. **CTL-Q1.** Lock-on is off while the mouse or stick aims and back while the lock-on button is held (right mouse button by default). A crosshair shows while the mouse aims (built: `src/pc/features/aim/crosshair.c`, with an off/on option and color, size and opacity options on the Controls page).
2. **CTL-Q2.** The camera stays behind Mega Man. No free camera.
3. **CTL-Q3.** Run-and-shoot is for the buster only, with its own switch (`game.run_and_shoot`) that also works in the 1.0 scheme.
4. **CTL-Q4.** Mouse Y only aims. No free vertical look while walking.
5. **CTL-Q5.** The left mouse button confirms and mashes text in menus and text boxes and fires in play. The player can reassign every mouse button (built: Key bindings page, `src/pc/features/options/bindings_page.c`).
6. **CTL-Q6.** Button pictures are their own task: YBAX, XABY, △○×□, Auto, our own art, no console maker's name ([glyphs.md](glyphs.md)). Initially 12x12 key caps for keys; on 2026-12-24 replaced by written key names (option B) and `Auto` became the player default.
7. **2026-12-24 defaults:** Control scheme 2.0 (`controls.scheme`) and Run and shoot (`game.run_and_shoot`) are **on by default for players** (developer runs keep 1.0 and off; `src/pc/features/options/option_table.c:62, 118`).
8. **2026-12-24 Escape and Quit game:** Escape never closes the game; in play it opens the START menu, in a menu it goes back, and `Quit game` is an entry in the START menu (`src/pc/features/start_menu_save.c:254`, `src/pc/sdl/video.h:48`).
9. **2026-12-21 Options screen:** all control settings live in the game's own Options screen (`src/pc/features/options/options_screen.c`, [options-menu.md](options-menu.md)).

## Evidence

Run in the lane tree (`lane6` `6b577cf397`, whose cited files are identical to `mml1-2.0` `66867ba51a`:
`git diff --stat mml1-2.0 HEAD -- <the cited files>` printed nothing); read-only.

- `grep` for `Player_`, `Camera_`, `Weapon_`, `Buster_`, `Pad_`, `PL_` names in `src/main` and `include`: about 150 names;
  the player's actions are in `game_8003BE40.c`, weapon steps in `game_800426F8.c`, camera in `game_80037534.c`.
- Writers of the mask fields +0x124..+0x140: none by field in C or the local disassembly; found through the symbol
  `Actor_pad_masks_load` (`config/symbols.us.main.txt`) and its 5 callers (`grep 'Actor_pad_masks_load('`).
- A throwaway script (not committed) decoded the two 16-halfword rows of `Actor_pad_mask_rows` from
  `build/us/ROCK_NEO.EXE` into PS1 button names (the table above); the bytes were not kept.
- Writers of Game_work +0x54/+0x55/+0x56/+0x83: the save restore (`game_80064060.c:838`), the reset (`game.c:824`), the
  pad-layout screens, and stage overlays st08 and st0b for +0x83; no other writer of +0x55/+0x56 in C or asm.
- Read in full: `Player_step_input`, `Actor_mode_step`, `Actor_action_aim_target`, `Actor_turn_heading`,
  `Actor_manual_aim_requested`, `Actor_action_choose_idle`, `Actor_action_choose_by_facing`, `Actor_action_choose_followup`,
  `Actor_action_check_aim_exit`, `Actor_try_walk_forward`, `Actor_try_move_forward`, `Actor_try_steer_forward`,
  `Actor_try_turn`, `Actor_try_enter_aim`, `Actor_try_snap_turn`, `Actor_try_weapon_request`,
  `Actor_test_held_weapon_request`, `Actor_weapon_blocks_turn_movement`, `Actor_aim_pitch_from_input`,
  `Actor_aim_pitch_step`, `Actor_aim_turn_step`, `Actor_pad_masks_load`, `Start_pad_layout_step`,
  `Dbg_menu_step_pad_layout`, `Weapon_step_normal_attack`, `Weapon_step_special_attack`, `Weapon_step_special_lunge`,
  `Camera_step_behind_player`, `Camera_reset_aim_view`, `Camera_get_shot_pitch`, the start of `Camera_set_aim_pitch`,
  `Projectile_init_homing`'s launch, `Pad_update`, `Pads_update`, `src/pc/runtime/pad.c`, `gamepad_mask` and
  `pc_pad_sdl_mask`, the glyph branch of `Moji_run_windows`, `docs/playing.md` "Controls" and "Launcher".
- Review carry (m7-design2carry1, read at `mml1-2.0` `20bf398249`, where `src/main/game_8003BE40.c` is the file the
  lines above cite): `Actor_action_aim_target`, `Actor_aim_pitch_from_input` and `Actor_aim_pitch_step` re-read in full;
  `grep -n '0x108)' src/main/*.c` for the writers and readers of the pitch field (the four zeroing sites and the aim
  step's own lines; no other reader in the C of `src/main`).
- No build, test or MJS job was run: nothing here is measured at run time.
