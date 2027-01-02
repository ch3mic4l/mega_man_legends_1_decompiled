## Clock and pad

M6 task 10 (task `pcpad` r1): the virtual vsync clock (the one model time of the PC runtime), the libetc vertical-blank calls, the controller calls of libapi, the pad core, SDL3 keyboard and gamepad
input, and M6 exit test 5. Annotations as in "CD layer": [P] psx-spx, [M] the buffer bytes measured in PCSX-Redux earlier (`.team/m6-design-r2-report.md` §E), [A] a choice where neither settles it
(the list is below; all values of the model are named constants at one place each, so a later Redux probe of the original `VSync`/`VSyncCallback`/pad library replaces a value, not a design).

**Sources (legal).** psx-spx ("Controllers and Memory Cards", "Digital Pad" for the bit table and the answer bytes; "GPU" for the 263 lines of an NTSC frame; the 59.94 Hz of a frame is taken as exactly 60 Hz, 150
ticks), the game's own use of the calls (inventory below), and the buffer bytes measured in Redux (none → `FF FF`, CROSS → byte 3 `BF`, UP → byte 2 `EF`, L1+START → `F7 FB`, SQUARE → byte 3 `7F`; port 1's
buffer is `{00 41 b0 b1}`). No Sony header, library or reference text and no other implementation was read.

### Sources in the tree

| File | What |
|---|---|
| `src/pc/runtime/clock.{h,c}` | the virtual clock: `pc_clock_advance`, the vblank boundaries, the vsync counter, `pc_clock_lines`; in `libpcrt.a` |
| `src/pc/runtime/pad.{h,c}` | the SDL-free pad core: the 16-bit mask, the bytes of the buffers, InitPAD's record, the refresh at each vblank, the optional mask source; in `libpcrt.a` |
| `src/pc/psyq/libetc.c` | `VSync`, `VSyncCallback`, `ResetCallback`, `StopCallback`, `SetVideoMode` over the clock (the signatures of `include/psyq/libetc.h`; `VSync` returns `s32` there since this task: `make check` shows no PS1 byte changed) |
| `src/pc/psyq/libapi.c` | `InitPAD`, `StartPAD`, `StopPAD`, `SendPAD` (a no-op), `ChangeClearPAD` over the pad core |
| `src/pc/cd/cd_drive.{h,c}` | `pc_cd_set_time_hook`: where the drive's own waits spend their time (below) |
| `src/pc/sdl/pad_sdl.{h,c}` | SDL3 keyboard and gamepad into the mask: the one mapping table; its own archive `libpcsdl.a` (needs the SDL3 headers; `libpcrt.a` does not) |
| `src/pc/features/input/input.{h,c}`, `input_sdl.h` | the 2.0 input layer ("The 2.0 actions" below): look, OK, mouse bindings; in `libpcsdl.a` |
| `src/pc/features/aim/aim.{h,c}` | 2.0 mouse and right-stick aim ("2.0 aim" below): the handlers of the game's aim hooks; in `libpcsdl.a` |
| `src/pc/features/input/bind.h` | what can be bound and by which input, and the capture of the next press ("Changing the bindings" below); in `input.c` and `pad_sdl.c` |
| `src/pc/features/options/bindings.{c,h}` | the bindings page's model: rules, messages, settings file; in `libpcrt.a` |
| `src/pc/padtest/padtest.c` | `pc_padtest`, `make pc-test` (no SDL3) |
| `src/pc/padinput/{padinput,base_pad,actions,aim}.c` | `pc_padinput`, M6 exit test 5, `make pc-test` (SDL3, dummy video driver, virtual gamepad) |
| `src/pc/runtime/sound_clock.{h,c}` | the sound side of the clock (D9 S6, "Sound clock (D9 S6)" below): the 49/10 frame accumulator, the sink, the sequencer tick per vblank; in `libpcrt.a` |
| `src/pc/cd/xa.{h,c}` (resampler) | `pc_xa_resample`, `pc_xa_to_sound`: XA at 37,800 / 18,900 Hz into the sound sink at 44,100 Hz (D9 S6) |
| `src/pc/selftest/sound_clock_test.c`, `xa_resample_test.c` | their tests, in `pc_selftest` |

### What the game uses (the inventory; the scope of the HLE)

Static counts at call sites of the matching build's code (game code, not the library's own text):

* **`VSync`:** 26 sites in main, 3 in LOGO, none in an overlay. Main: `VSync(1)` 23 sites (22 use the return value, 1 does not), `VSync(0)` 2, `VSync(0x48)` 1 (the long wait of the card code). LOGO: `VSync(0)` 3 (return unused).
  `VSync(1)` is a **free-running timer**: `t = VSync(1); work(); elapsed = (VSync(1) - t) & 0xFFFF`, so the call must advance time and return a growing value. No other argument is passed, so a negative mode is a loud failure
  (the library's own card text calls `VSync(-1)` 19 times, in main and in LOGO, as a vblank count for time-outs; it is library text, not game code, and is not run).
* **`VSyncCallback`:** 2 sites in main (one installs `Frame_vsync_cb` again after a memory-card pass, one at start-up), 1 in LOGO. The function installed is one line: it adds 1 to a counter (`Frame_vsync_count`
  in main) that the main loop spins on. **The spin is a plain load loop, not a call: it can only end if the loop reaches the clock through an idle hook (`PC_HOOK(idle)`, task 12);** nothing in this layer can make it end.
* **`ResetCallback`:** 2 sites in main (start-up, and after the card pass), 1 in LOGO. **`StopCallback`:** 1 (before the card pass). **`SetVideoMode`:** 1 in main and 1 in LOGO, both `SetVideoMode(0)`.
* **`InitPAD`:** 1 in main, 1 in LOGO, both `InitPAD(buf1, 8, buf2, 8)` (two 8-byte buffers, in main's and LOGO's data). `StartPAD` 1 + 1, `StopPAD` 1 (LOGO), `SendPAD` 1 (LOGO), **`ChangeClearPAD(0)`** 1 + 1.
* **Pad bytes:** the game's reader (`Pad_update`) takes byte 0, byte 1 >> 4 (the id), the halfword at +2 complemented, and **the word at +4** (copied to a work field): bytes 4 to 7 of the buffer are read, so the HLE fills them (zeros [A]).

### The model

One clock, no threads, no wall clock, no interrupts: **time moves only inside `pc_clock_advance(ticks)`**, and what happens "at a time" happens inside it, in time order, at a safe point (a callback never interrupts game code, it is
called by a call the game made, or by the idle hook).

* **Time unit.** The clock has none of its own: it is `pc_cd_now()` of the CD model (`cd_model.h`: 1 tick = 1/9000 s, one NTSC frame = `PC_CLOCK_VBLANK_TICKS` = 150). Vertical blank number k falls at tick 150·k from the start of the process; a
  span of `ticks` from tick t holds floor((t + ticks)/150) − floor(t/150) vblanks (a boundary at its end is in it, one at its start is not). `pc_clock_reset` makes the next boundary the first multiple of 150 after the CD model's time
  and counts from 0. PAL (180 ticks, 314 lines) is not modelled; `SetVideoMode(1)` is a loud failure.
* **At a boundary, in order:** (1) what the CD model has due up to that tick is delivered first (it is part of moving the model there) [A]; (2) the vsync counter is incremented; (3) the pad refresh; (4) the VSyncCallback function. 2 to 4 are skipped
  (not postponed) while `StopCallback` has the handling off. The callback therefore sees the counter and the pad buffers of its own vblank.
* **One time base.** The CD layer's own blocking calls (`CdInit`, `CdReset`, `CdControl`/`CdControlB`, `CdSync(0)`, and a busy `CdSync(1)` poll) used to call `pc_cd_advance` directly. The CD layer now spends that time through a hook
  (`pc_cd_set_time_hook`, default: `pc_cd_advance` itself, so `pc_cdtest`, `pc_xatest`, `make pc-cd` and `make pc-xa` are unchanged), and `pc_clock_reset` installs `pc_clock_advance` as the hook: a long CD wait has its vblanks in it
  (and their callbacks and pad refreshes), as it has on a console. Moving the CD model by calling `pc_cd_advance` directly crosses boundaries unseen; the clock delivers those vblanks late, one per missed boundary, at its next call.
* **`VSync(mode)`:** `0` advances to the next boundary (a call exactly on one waits a whole frame) and returns [A] the scanlines since the previous wait returned (263 for a frame); `1` takes one tick [A: so a spin on it ends and two
  calls differ] and returns [A] the free-running line counter floor(now·263/150) (32-bit; the game keeps 16 bits of a difference: a frame is 263); `n ≥ 2` waits until n vblanks have passed since the last wait [A] (returns at once if
  they have), and returns like 0. `ResetCallback` restarts that count. With the callbacks stopped, a wait that needs a vblank is a loud failure (it would never end); a poll is fine.
* **`ResetCallback`** turns the handling on and removes the VSyncCallback function (the vsync counter keeps counting: it is the clock's) [A]; it is callable at any time (the game calls it before it installs anything, and LOGO's `VSync(0)` comes first).
* **Re-entrancy.** A callback, CD or vblank, may call the library, and a blocking call moves time through `pc_clock_advance` again. A nested call moves time to its own end and delivers what falls due on the way inside the callback; the outer
  span, when control returns to it, finds the time already there and goes on from where it is (it ends at its own target, or at the nested one's end if that is later). A vblank that falls due while a vblank callback is running is counted and
  refreshes the pad, but its callback does not nest: it runs once more after the current one returns, however many came [A] (a pending interrupt is one bit). Nesting deeper than `PC_CLOCK_NEST_LIMIT` (16) is a loud failure, as the CD layer's own limit.
* **Pacing** (real time) is a frontend concern and not here: the frontend's frame loop would call `pc_clock_advance` by the model time it wants to have passed and sleep or wait for the display; the game's spin on `Frame_vsync_count` gets its
  idle hook there (task 12).

### The pad

`InitPAD(buf0, len0, buf1, len1)` records the two buffers (host pointers: callers pass `MEMMAP_PTR`/`PS1_P` values, C2/D10) and does not write. `StartPAD` starts the refresh and does one at once [A]; `StopPAD` stops it and leaves the buffers as they are [A].
At every vblank while started, port 1 gets `{0x00, 0x41, b0, b1}` then zeros [A beyond the fourth byte] and port 2 `{0xFF, 0, 0, ...}` (no pad: [M] `FF`; the rest [A]); **no write goes past a recorded length** (a buffer shorter than 4 gets the first
bytes of the pattern). The 16-bit mask is the pad core's input (`pc_pad_set_mask` or a source function asked at each refresh), 1 = pressed, bit order of the two data bytes (psx-spx): byte 0 = SELECT, L3, R3, START, UP, RIGHT, DOWN, LEFT;
byte 1 = L2, R2, L1, R1, TRIANGLE, CIRCLE, CROSS, SQUARE; the buffer holds the complement. `ChangeClearPAD(0|1)` is recorded and has no effect [A] (the buffers are refreshed at every vblank, so the game cannot tell); any other value is a loud failure.
`StartPAD` before `InitPAD` is a loud failure. **Digital pad only** (id 0x41): no analog values, no DualShock modes, no rumble, no second player; L3/R3 are in the mask for completeness and a digital pad never sets them (the SDL layer does, from the stick clicks).

**SDL3 input** (`pad_sdl.c`, the one mapping table; an [A] choice, psx-spx has none): keyboard arrows = D-pad, Z X A S = CROSS CIRCLE SQUARE TRIANGLE, Q W = L1 R1, 1 2 = L2 R2, Enter (also keypad) = START, Right Shift = SELECT. Gamepad (SDL's own
mapping): SOUTH/EAST/WEST/NORTH = CROSS/CIRCLE/SQUARE/TRIANGLE, shoulders = L1/R1, BACK/START = SELECT/START, D-pad, stick clicks = L3/R3; a trigger is pressed from 16384 of its 0..32767 axis on (just over half) [A]; the left stick is a second D-pad
from 16384 of ±32768 away from the centre (a dead zone of half) [A]; up to four gamepads, ORed (every gamepad SDL reports is opened; only a test installs an admission filter, `pc_pad_sdl_set_admit_filter`, to keep the machine's real controllers out). The frontend owns the event loop: it passes every `SDL_Event` to `pc_pad_sdl_handle_event` (key events, hot-plug, and focus loss, which releases every key) and the core asks `pc_pad_sdl_mask()` at each vblank.

### The 2.0 actions

`src/pc/features/input/` adds three actions that are not PS1 buttons: look X, look Y and OK (`docs/design-2.0/controls.md`). `input.h` is what a feature includes (no SDL type);
`input_sdl.h` is for `src/pc/sdl/`. `pad_sdl.c` hands every event on to it and ORs in the PS1 buttons the player bound to the mouse (none by default). `video.c` attaches the window.
- **Use:** `pc_input_want(user, actions)` turns an action on, `pc_input_set_screen` says play, text or menu, and `pc_input_pass` once a pass latches the values the getters return. Only 2.0 aim wants a look, and only while it is on
  ("2.0 aim" below); otherwise the mouse is never captured. `input_screen` (`pc_main.c`) answers the screen in both control schemes: the title counts as a menu from PRESS START on (its intro and demo do not).
- **Look** is in the game's angle units (4096 a turn), whole units with the fraction carried: one unit a mouse count, up to 72 (0x48) a pass from the right stick [A]; right and up are positive.
  The stick has a round dead zone of 8000 of 32767 and a squared curve [A]. Motion is summed between passes and used once.
- **Relative mouse mode** is on only while look is wanted, the window has the focus and the screen is not a menu.
- **OK** follows Cross's key, gamepad button and mouse button until `ok` is bound. The mouse button bound to OK (left by default) counts only if it goes down while a text box or a menu is up.
  There it is Cross in the pad mask too, in both schemes; in 1.0 a mouse button the player gave to a pad button stays that button. One held as play begins or ends does nothing until it is pressed again.
  Presses come from the events of keys, gamepad buttons and mouse buttons, so one shorter than a vblank counts; a trigger bound to OK has no such event and is looked at once a vblank.
- **Arrow keys in 2.0** (`pc_pad_sdl_menu_arrows`): scheme 2.0 moves with W, A, S and D and binds no arrow key. While a menu or a text box is up an arrow key without a binding is a direction too; one with a binding is that button only, everywhere. One held as play begins or ends counts from its next press.
- **Without the focus** look and OK are neutral on every pass, and nothing pressed or moved then arrives when the focus is back (a button still held is held, not pressed). The pad bytes do not follow this rule:
  they are 1.0's, a background gamepad included.
- **Wheel:** a notch holds its button for three vblanks and lets go for three; at most four notches wait [A]. For OK the wheel is counted apart from the pad bytes: only what is turned with the focus,
  from zero after each focus change, so a part of a notch turned in the background is never part of an OK.
- **`pc_input_look_mouse()`** says whether the mouse (1) or the right stick (0) looked last; the crosshair asks it. **`pc_input_look_stick()`** says whether the right stick, out of its
  dead zone, had a part in the look of this pass, and **`pc_input_stick_there()`** whether a gamepad is open: the stick's crosshair asks both (m7-padcross20a).

`pc_padinput` tests it: `base_pad.c` drives random keys, gamepad and mouse input and compares port 1's bytes with a frozen copy of 1.0.1's input code; `actions.c` scripts the actions.

### Changing the bindings

`bindings.c` holds the table the player sees and puts it into the input layer through `bind.h`, at the start (`pc_bindings_start`, after the options) and
at every change. Its rules are in `bindings.h`; the page that will draw it is in [options-menu.md](../design-2.0/options-menu.md), "The bindings sub-page, for whoever draws it".
- **The gate** (`pc_input_gate_event`, `pc_input_gate_pad`) sits in front of `pad_sdl.c`'s keys, mouse and polled gamepads. While a press is captured nothing passes. At its
  end, and at every change, all that is held counts as let go until it really is (`pc_bind_let_go`), the rest of a flick of the wheel included. The pump asks `pc_input_owns_key` first, so a captured Escape or F11 does not act.
- **A settings file that asks for the impossible:** a bad name, and an input a second row has too, take the default with one `using default` line. A default
  that another row's saved input took is swapped with that row's default, without a line. Cross, Triangle, Up, Down and Start without a key or mouse button of their own get their default key back.
- **Tests:** `tests/test_pc_bindings.py` drives the real pump with SDL events: after random changes, pressing an input holds what the rows showing it say and nothing else.

### 2.0 aim

`src/pc/features/aim/` is control scheme 2.0's aim (`docs/design-2.0/controls.md`, option B, hooks 1 to 3): the mouse or the right stick turns Mega Man and aims up and down, and shots go where he
aims, standing or walking. **On by default for a player, off in a developer run.** The option table calls `change_scheme` at startup and on Options close. It resets the input and aim state and installs or removes the aim hooks
between passes. `--aim-2.0` and `--run-shoot` are developer aliases for `--option controls.scheme=2.0` and `--option game.run_and_shoot=on`. Run and shoot is independent.
- **The 2.0 pitch** is a value `aim.c` keeps (-0x200 .. 0x200, the game's manual limits; a positive pitch shoots **down**: `Projectile_init_homing` turns (0, 0, -1) by it and y grows downwards). The game's own pitch field (+0x108 of the player record) is zeroed by the game in several
  places and is only its copy in the aim stance. It starts at 0 when the option is switched and when the player is placed at a spawn point.
- **Once a pass:** `pc_game` calls `pc_aim_pass`, then `pc_input_pass`, at the top of each pass (`pc_hooks_set_pass_start`). The look taken there reaches Mega Man only through `PC_HOOK(player_input)`, and
  a look that hook did not use is dropped at the next top: a scene, a menu or a text box, where the game does not read the pad for him, never sees mouse or stick, also not afterwards.
  The fraction of a unit the input layer keeps from pass to pass is dropped with it (`pc_input_look_restart`, which is why `pc_aim_pass` comes first): after a scene the first pass that reads the pad
  turns by its own look alone. Between two passes that both read the pad the fraction stays, so slow motion adds up.
- **Order at the top of a pass** (`pc_hook_frame`, `src/pc/runtime/hooks.c`): a hook that sets what the features are (an option table that switches one on or off) runs before the pass start above; the
  pass start runs before the input observer (the scripted pad) and the pass observer (the dumps), which see the pass as the features set it up; the frame bound is last.
- **The hooks** (`include/pc_hooks.h`; dispatch in `src/pc/runtime/hooks.c`, handlers installed with `pc_hooks_set_aim`):

| Hook | Site | What the handler does |
|---|---|---|
| `player_input` | `Player_step_input`, after the pad row is copied into player 0's record (not on the scripted or cleared branch) | heading +0x56 += look X (mod 0x1000), 2.0 pitch += look Y (clamped); the turn buttons (+0x128, +0x12A) are cleared from the four input words |
| `aim_pitch` | `Actor_action_aim_target`, before each `Camera_set_aim_pitch` call | manual path: +0x108 = the 2.0 pitch, +0x10C = 0 (over what the stance's entry and pitch buttons wrote); lock-on path: +0x108 is this pass's shot pitch; the 2.0 pitch is left alone |
| `shot_pitch` | entry of `Camera_get_shot_pitch` | the shot takes the 2.0 pitch, the aim camera up or not; while the lock-on follows a target, the pitch the lock set |
| `manual_aim` | `Actor_manual_aim_requested`, after its test of the saved option Game_work +0x56 | manual unless the lock-on button, the game's +0x13E action (L2), is held, or a gamepad holds the stance's own, +0x140 (R2); the first step of a lock sets +0x108 and its speed +0x10E to 0 |
| `player_placed` | entry of `Player_place_at_spawn` | the 2.0 pitch = 0 |

- **Lock-on** is the game's own and runs only while the lock-on button is held, in the aim stance or, with Run and shoot on, beside his run (`src/pc/features/lock_run.h`), with a target; on a gamepad the stance's button, R2, locks on alone, as in the original (`Nearobj_pick_nearest`: the nearest object the game allows within 2000 units,
  also behind him). It turns his heading and moves +0x108 to the target's elevation, at most +-0x1C0; shots and crosshair take that pitch from the step that followed the target up to the next
  pass that reads the pad. The player's own 2.0 pitch is moved by the look alone, also during the lock, and is the shots' again as soon as the button is let go, the target is gone or he leaves the
  stance; the heading stays where the lock turned him. Until m7-lockaim20a the lock wrote into the 2.0 pitch: one lock on something near and low left every later shot, standing or running, going
  into the ground until the mouse was moved up. The steps during the hold are the original's,
  a steep angle at something close included; a pass without a look leaves his heading as the game wrote it, so nothing the game works out from it is a unit off. A target lost with the stance still held takes the camera from the lock's pitch to the player's own in one pass. `tools/pc/lock_aim.py` plays it in the real game against a model of its own (`docs/commands/pc.md`). Whether the locked shots hit is `tools/pc/lock_shots.py`'s question.
  A lock starts from level, as the original's does, not from the player's own pitch. The press of a gamepad's R2, or of L2 before it, levels the player's own pitch, and a lock held on a gamepad keeps it level: no crosshair shows
  what the stick left it at once he has not aimed for a second (the stick's crosshair, below). So with no target, or once the target is dead, the shots of the hold go straight ahead, and the stick may move the aim from there. With keys and mouse the player's own pitch is kept.
- **Up** is negative in the game's pitch (`Projectile_init_homing`: a shot's y velocity follows +sin, and y points down), positive in the look (`pc_input_look_y`): the hook subtracts. Until m7-lockup20a it added, so
  the mouse or stick pulled down sent the shots into the ceiling, and a gamepad's R2 alone took the stance without the lock.
- **The game's own turns** (quick turn, thrown on his back, door, stage change, scene) are the original's: the 2.0 hook only adds the look, so the heading they end at stays, for body, view and crosshair.
  What can look like a quick turn that springs back is the lock-on: 2.0 has it on L2 with R2, where the original has the stance without the lock, and it turns him to the nearest target
  (`tools/pc/turn_aim.py`, case `seen`). Forward then leads where he looks (cases `walk_pad`, `walk_keys`, `walk_stick`, `walk_mouse`).
- **Crosshair:** `pc_aim_crosshair()` gives the rotation a shot fired now is launched with (his heading, and the pitch `shot_pitch` answers) and whether it is to be shown: the option is on,
  the game read the pad for him in the last pass, and either the mouse looked last (always, as before) or, with a gamepad open, **he aims with it**
  (m7-padcross20a, the user 2026-12-25; the one definition is `aim.h`'s): in the last pass or one of the 30 before it (one second, so it does not blink
  between two moves) the game read the pad for him and the right stick was out of its dead zone, or he stood in the aim stance (action 0x0E), or a
  weapon's action ran (+0x174 & 0xC0). Every pass of the game loop counts for the 30. While he only walks, jumps or turns with the buttons there is
  none; a change of the scheme forgets that he aimed; without a gamepad nothing has changed. `tools/pc/crosshair_join.py` judges the rule on every
  picture of its `stick*` and `no_pad` cases from the game's own memory, and `tools/pc/crosshair.py --stick` aims the real shots with the stick. The heading is read from his record when the crosshair is asked for, not kept from hook 1: the mode step that follows the hook in the same pass
  turns him too (the lock-on turn of the aim stance, the quick turn), and a shot takes the heading of the moment it is spawned (`Player_start_hit_effect` copies +0x56 into the shot's +0x64,
  `Projectile_init_homing` launches it with that yaw and `Camera_get_shot_pitch()`). The PC presenter draws the mark when the mouse is captured.
  The overlay keeps a projection per draw page and selects the displayed page at presentation. A mark goes to the window one pass after its capture (`pc_frontend_sight_pass`):
  while the frame loop waits at the top of a pass, the page that pass will draw on still shows the picture of two passes ago. The white cross and black outline scale with picture height.
  Options and the Skip prompt hide the sight, and so do the player's long actions in which no shot can start (`no_shot_for_long`, `src/pc/game/frontend.c`; table below).
  Changing the control scheme clears both pages. A fresh mouse look is needed after switching back to 2.0.
  The sight steps from the muzzle to first map contact or expiry. It calls
  `Map_probe_move_blocked` with the projectile bounds. For slot 5 it first calls
  `Contact_move_effect` at each point and stops on the first bounce. The sight
  restores the scratchpad before returning.
  The damage handler never runs for the sight. Steering after launch and bounces
  are outside this prediction.

  It also stops at what the shot would hit: [the sight's targets](../pc-crosshair-targets.md).
  At a corner the sight takes the current surface each pass. A change in depth
  can shift its projection because the muzzle is offset from the camera.
  For an ordinary blocked stride after launch the sight tries its 128 parts in
  order from the last free position and takes the first blocked one. (Seven
  halvings did this before; past a corner the way can be free again, and in a
  jump they found the wall behind it, 8 pixels off for one pass.) A wrap or a
  blocked muzzle has no such parts. There is no time smoothing.
  A bounce of weapon 5 stays on the shot's whole step, where the game itself
  bounces it. So its mark can step 3 to 6 pixels along a side wall, also
  backwards, while he turns: on a side wall at x = 2569 the bounce moved in
  steps of about 45 units in depth. Halving that step was tried and refused:
  against real shots the error grew from 1.131 to 6.621 pixels (limit 4).

  Stage 0, buster without firing, passes 1351–1496 inclusive. Each cell gives
  the largest one-pass move on one surface in PS1 pixels and the number of
  passes with a rightward or upward component (the original turn test).
  Zero counts of mouse motion means 146 passes standing still.

  | Tilt | −4 counts | −1 count | Still | +1 count | +4 counts |
  |---|---|---|---|---|---|
  | −40 | 1.414 / 26 | 1.414 / 28 | 1.414 / 12 | 1.414 / 26 | 1.414 / 21 |
  | +120 | 1.414 / 15 | 1 / 8 | 1 / 2 | 1.414 / 11 | 2.236 / 12 |

  The surface changes moved the mark at most one pixel (+120, +1 at 1415).
  At −40, +1 the mark stays at (151,135) across 1442–1443. It moves one
  right at 1444. Small reversals remain as the animated muzzle changes the
  contact and the projection rounds to pixels, even at rest. No rightward
  or upward component exceeded one pixel. The largest move at +120, +4
  was one left and two down at 1415, both hits on x = 2576. See the
  `TURN` lines from `tools/pc/crosshair.py` for each hit and screen delta.
  Actions without a free shot (4, 7, 12) use the buster sight.

  Launch and flight rules from `src/main/weapon_attacks.c` and the numbered
  `src/ovl/shl_*` handlers follow. R is `Weapon_get_slot_range` for that slot.
  Speed is in world units per update, gravity is positive down and one turn
  is 4096. The sight stops after 256 advances for 10 and 11 and hides the
  mark if the map probe still has no hit.

  | Slot | Speed and acceleration | Pitch relative to aim | Flight limit | Spread and steering |
  |---|---|---|---|---|
  | 1 | Homing speed table at player +4FE | 0 | R updates | Straight until homing flag +03 and target |
  | 2 | 100, or 120 at signed +507 ≥ 3 | Random | R updates | Pitch and yaw each twice a draw from −2…1, −4…3 or −8…7, mean −1 each |
  | 3 | From rest +8 for 15 updates, then 120 | 0 | R updates | Straight |
  | 4 | Follows owner, extends by four times the displacement | Owner | Owner timer +51A | None |
  | 5 | R from launch table, gravity 2, components limited to ±96 | 0 | 151 advances or landing | Can bounce |
  | 6 | R + 0…31, gravity 2 | −16…−31 | 90 advances | Centre yaw unchanged, pairs at ±128 and optionally ±256 and ±384 plus 0…31 each. Sight uses centre yaw, pitch −24 and speed R + 16 |
  | 7 | Attraction speed table within radius R | Owner | Owner timer +532 | Pulls objects |
  | 8 | Speed table at level +536 | Random | R updates | Pitch and yaw each twice a draw from −4…3, mean −1 each. The sight uses zero spread. Homes with target |
  | 9 | 50 | 0 | R / 50 − 1 advances | Attaches |
  | 10 | R, gravity 2 | −128 | Until contact | None |
  | 11 | 40, gravity 2 | Forced horizontal | Bounces, grounded timers 240 and 60 | None |
  | 12 | Owner aim vector scaled by 160 | Owner | Owner timer +55A | None |
  | 13 | Starts 30 ahead, extends by eight times the level factor per update | 0 | Up to 64 segments | Straight |

- **Crosshair by action** (the action byte +9; a shot starts only where the action's first step asks `Actor_try_weapon_request`, `src/main/actor_actions.c`). Short actions keep the sight: one
  that blinks at every jump or roll is worse than one that is early by a moment. The mode byte `kind` other than 1 (out of life, posed by a scene) hides it too.
  So does an area without weapons (a town: `Stage_enter_selected_area` clears both slots, +0x170 and +0x171), where the button kicks.

  | Action | What he does | Can a shot start? | Sight |
  |---|---|---|---|
  | 0, 1, 2 | stands, walks, runs or turns in place | yes | shown |
  | 3 | skates, as long as the button is held | no | hidden |
  | 4, 6 | held turn, side step | yes | shown |
  | 5 | quick turn | no, short | shown |
  | 7 | jumps | yes | shown |
  | 8 | falls, lands | yes | shown |
  | 8 with animation 0x25 or 0x29 | gets up after action 0xC | no | hidden |
  | 9 | leaps sideways | no, short | shown |
  | 0xA | is pushed off a wall part | no, short | shown |
  | 0xB, 0xC | is hit, is thrown on his back | no | hidden |
  | 0xD | hangs from a ledge until a button | no | hidden |
  | 0xE | aim stance, lock-on | yes | shown |
  | 0xF | holds the saved pose, then 0xC (no code that starts it was found) | no | hidden |
  | 0x10 to 0x14 | is held or posed for a scene | no | hidden |
- **Sensitivity and invert** are the input layer's (`[mouse]` and stick keys of the config file).
- **Open: up and down.** `pc_input_pass` gives a mouse moved up (or a stick pushed up) a positive look, and `aim.c` adds it to the pitch, so without the invert setting a mouse moved up aims down
  (seen in the game: `*look:0,120`, SDL's down, gives pitch -120 and a crosshair in the upper half; m7-crosshairjoin20afix1).
- **Not measured at run time** (no play test was made): the look of a turn that skips the
  turning animation, and turns during modes the game itself never turns in (a ladder, a hit reaction): the hook turns him on every pass that reads the pad.

Tests: `pc_padinput` (`src/pc/padinput/aim.c`: scripted motion and stick values on a record of its own: exact angles per pass, the sum over 300 passes, both pitch limits, the shot's pitch against the
crosshair, scenes, menus, text boxes and focus loss, and the fraction of a unit across a scene and a text box) and the function tests `Pc_aim_hooks` (the hook sites in the game's C, with
recording handlers) and `Pc_aim_lockon` (the handlers of `aim.c` itself under the game's aim-stance step, through a lock-on turn, then a shot spawned and launched by the game's code: its
launch rotation is the crosshair's; and random play with and without the lock-on button, which must leave the same pitch).

### Assumptions [A] (all in one place each: `clock.h`, `libetc.c`, `pad.h`, `pad_sdl.h`)

A1 the 150-tick frame and 263 lines (psx-spx's 59.94 Hz taken as 60). A2 delivery order at a boundary: CD events due first, then counter, pad, callback. A3 one deferred callback for vblanks that fall due inside a callback; nesting limit 16.
A4 `VSync(1)` takes 1 tick and returns floor(now·263/150) (under `--cd-timing cpu`, the default since 2026-11-11, it charges Redux's measured 65 cycles instead: m7-inphase6, "VSync(1) and the loop head's library calls"). A5 `VSync(0)`/`VSync(n)` return the lines since the previous wait; `VSync(n)` counts n vblanks from the last wait (or `ResetCallback`). A6 `ResetCallback` removes the callback function, keeps the counter.
A7 `StopCallback` stops counter, pad refresh and callback together. A8 `StartPAD` refreshes at once; `StopPAD` leaves the buffers. A9 bytes 4 and up of port 1 are 0, bytes 1 and up of port 2 are 0. A10 `ChangeClearPAD` is without effect. A11 the SDL mapping, the 50 % trigger
and the stick dead zone. **What a Redux probe of the original library (like `tools/pc/redux_libcd.py`) would settle:** the scanlines `VSync(0)`/`VSync(1)`/`VSync(n)` return and the time `VSync(1)` takes (A4, A5); whether `VSync(n)` counts from the last wait or from the call (A5); what `ResetCallback` and `StopCallback`
leave behind (A6, A7); the order of the vblank work (A2); a vblank inside a callback (A3); the buffer bytes after `StartPAD`, after `StopPAD` and beyond the fourth, port 2's, and what `ChangeClearPAD` changes (A8–A10).

### Test and exit test

`pc_padtest` (`make pc-test`, no SDL3, no game data; a 60-sector synthetic image for the CD waits): mask → bytes for each of the 16 bits and the measured cases (none, CROSS, UP, L1+START, SQUARE) with expected bytes written by hand from the psx-spx table, a
bit-by-bit check of the complement; the buffers (nothing before `StartPAD`, the refresh at `StartPAD`, a mask change showing at the next boundary and not one tick before, `StopPAD`, a second `InitPAD`, every length from 0 to 16 with a guard pattern after
it, port 2, a source overriding the mask, `ChangeClearPAD`, the loud failures); the clock (spans that cross and land on boundaries and the vblank count of each by the definition above, 60 per model second, the line counter, the order counter / pad /
callback with the callback seeing its own pad bytes, `VSyncCallback`/`ResetCallback`/`StopCallback`); `VSync` 0, 1, n and 0x48 (what each returns and how much time it takes, the game's timing idiom over a frame, a spin on `VSync(1)`, the loud failures);
CD waits inside the clock (`CdInit`, `CdControlB`, `CdControl` + `CdSync(0)` and a `CdSync(1)` poll loop all produce exactly the vblanks of their span, callbacks included; without the hook they come late; a read crossing frames: sectors and vblanks in time
order, a sector before the vblank of the same tick; a zero-tick span still delivers what the CD model has due: a Getstat response and a sector on the same tick, which is also a boundary, with a sync callback that issues another `CdControl`: the response, then the sector, then the vblank, then the nested command's response, and the same CD order without the hook; without the fix of `pc_clock_advance` that wait never moves time and a 20 s wall-clock guard turns the hang into a FAIL); re-entrancy (a vblank callback whose `CdInit` crosses seven boundaries, a CD callback whose `CdInit` does, a CD callback that keeps moving the clock: the loud failure). `pc-padtest: PASS (N checks; ...)` / `FAIL (...)`, exit 0 / 1.

**M6 exit test 5, `pc_padinput`** (`make pc-test`; SDL3's dummy video driver, no window ever opens, no game data): SDL key events (`SDL_PushEvent`) and a virtual gamepad (`SDL_AttachVirtualJoystick`, type gamepad, 6 axes and 15 buttons so that button index = `SDL_GamepadButton` and axis index =
`SDL_GamepadAxis`; SDL scales a virtual trigger's raw range onto 0..32767, so the test searches the raw value that gives the trigger value it means) go through `pad_sdl.c` into the pad core; after a clock move to the next vblank port 1's four bytes are compared with the table: every mapped key and
button alone, chords (L1+START `F7 FB`), two keys for one button, an unmapped key, a repeated key-down, focus loss, the trigger one below and at 16384, both triggers, the stick inside the dead zone, at its edge, diagonals, the right stick ignored, keyboard + pad together, release, and the pad unplugged
with a button held, an unrelated pad (everything held on it) plugged in before init and another while running, the multi-pad OR with two admitted pads, and the same devices opened when no filter is set; port 2 stays `FF 00 00 00` throughout. The dummy video driver does not hide the machine's controllers from SDL's joystick layer, so the test installs an admission filter (`pc_pad_sdl_set_admit_filter`, `pad_sdl.h`; hot-plug events pass through it too) that opens only the virtual pads it attaches as its own: a real controller plugged into the machine, held buttons and all, cannot change its result. `pc-padinput: PASS (N checks; ...)` / `FAIL (...)`, exit 0 / 1 / 2 (SDL3 or the virtual gamepad did not start). **A real controller or keyboard is the user's [U] check**, with the interactive mode of the same program (never run by `make`; an automated run never uses it):

```
build/pc/pc_padinput --interactive [--timeout SECONDS]      # default 60; Escape or closing the window ends it; needs a terminal
```

It opens a small window on SDL's real video driver (a keyboard needs a focused window), every gamepad SDL reports (no admission filter, hot-plug included)
and runs the pad core on the virtual clock at one vblank per 16 ms. Port 1's four bytes (`00 41 b2 b3`, 0 = pressed) are printed, with the held buttons, whenever
they change (and drawn in the window); the key map is printed first. It refuses to start unless stdin and stdout are a terminal (exit 2), like `pc_xaplay`
refuses without `--listen`. Checked headless only: the refusal, the argument errors, and a run under a pty on the dummy and on the X11 driver; a key press or a controller is the user's.

### Scripted input

M7 (`m7-start`). The game's front end waits for START at the title, so the PC needs a button press that is not a vblank number and that Redux can make at the same game event.
`pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]` (repeatable, up to 200,000 presses in all, `pc_pad_script_add`; the bound was 32 until `m7-jevpc`; `src/pc/runtime/pad_script.{c,h}`) names the moment like `--dump-at` does (`pass:P` or `cd:N+K`, "Same-moment frames"),
the buttons by name (`SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2 TRIANGLE CIRCLE CROSS SQUARE`, joined by `+` for a chord) and a hold in **passes of the frame loop** (default 6, 1..1,000,000).
At the loop top that is the moment the mask goes into the pad core (`pc_pad_set_mask`, the path the SDL keyboard feeds; the core hands it to the game at the next vblank, in the wait of that pass);
HOLD tops later it is cleared. Presses may overlap (ORed) and each fires once; one whose moment was passed over never fires. The observer is a second slot in `hooks.c`
(`pc_hooks_set_input_observer`, called before the dump observer at the same top), so presses and dumps share a run. Every change of the mask prints
`pc_game: pad mask 0x.... (press|release) at pass=.. cd=.. since=.. vblank=.. stage=.. window=..`; `--trace-state` prints `pc_game: state at ...` whenever `Game_stage` or the stage window's word
changes (the run to a menu). Each press also prints its own events, `pc_game: press K MOMENT BUTTONS down|up at pass=.. cd=.. since=.. vblank=.. stage=.. window=..` (K = the press's
number in the order of the program's arguments, so a press given after `--` to `game_run.py` is numbered before its own `--press` pairs; `pc_pad_script_events`): the observations the Redux comparison checks, below. MOMENT and BUTTONS are **rendered from the parsed press**, not kept from the text given: the buttons in the order of the list above, each once (`redux_frame.load_presses` normalises the moments file's `button` the same way, so both sides print one text), so no chord is refused for its length (all 14 buttons are 72 characters). `--press` is refused with `--window` (the SDL input owns the mask there).
**`PC_FBCENSUS_DIR=DIR`** (environment; a developer hook, m7-fbcensus20a) starts the framebuffer census (`src/pc/gpu/fbcensus.h`): an observer at the software GPU's input that changes nothing the game or the picture sees (a headless run, which has no software GPU, gets it installed for the census) and writes `DIR/<name of the last --press-file, without .press>.fbcensus.tsv` when the program exits (`run` without a press file; written under a temporary name and renamed, so a table with the final name is whole). Unset or empty: nothing is installed. Measured on three replays (MJS 261222-072705-68727f at `6ce2d01d19`; `long-play`, `support-card`, `support-save2`): each ends with the same verdict and the same message with and without the census (`long-play` and `support-card` pass; `support-save2` failed the same card check in both, because the check then read the 1.0 card instead of the `-2.0` one; repaired by m7-releasecard20a), and takes about 4.7 times as long with it (`long-play` 468 s against 2,211 s: a headless run draws every primitive then), so a replay under a time limit needs a longer one. A folder that cannot take the table's name is a set-up error. The table's name is the press file's bare name (a name with path syntax left in it is refused), and the table is created only inside `DIR`. The Windows build has no writer: with the variable set it prints one line, takes no census and installs no software GPU. The tables (format 2 since m7-fbcensus20afix1; a table of format 1 is refused) are read by `tools/pc/vk_fbcensus.py` (`docs/commands/pc.md`; `docs/design-2.0/renderer-plan.md`, "Framebuffer census").

**`--press-file FILE`** (repeatable; `m7-jevpc`) reads presses from a press script, the file `tools/pc/pressscript.py` writes and `jev_play.py` leaves behind: one `MOMENT BUTTON[+BUTTON...][,HOLD]` a line, two whitespace-separated words, `#` comments, blank lines, `\r` and tabs accepted, a line of at most 1,022 characters. The parser and the rendering are `--press`'s (`pc_pad_script_add_file` hands each line to `pc_pad_script_add`), so the numbering rules are the same: **a file's presses are numbered where the option stands among the `--press` options, in the order given on the command line** (`--press A --press-file F --press B` is presses 1, 2..n+1, n+2: the choice made for `m7-jevpc`; mixing is allowed, not refused). A bad line, an unreadable file or a script over the bound is `pc_game: setup error: --press-file FILE: line N ...` (exit 2) and **none** of that file's presses are kept (a rollback to the count before the file). `--press-file` is refused with `--window`, like `--press`. The Redux side of the bound: `redux/frame_probe.lua` and `redux/jev_probe.lua` have no count limit, but get the presses through one environment string (`MML_FRAME_PRESS`, `MML_JEV_PRESS`, `tools/pc/pressscript.press_env`), which Linux caps at 131,072 bytes (`MAX_ARG_STRLEN`): about 4,200 presses at 29 bytes (the user's 172-press route is 5 KB). `jev_run.run_probe` refuses a longer script before it starts Redux, with that said (`SetupError`, exit 2).
`game_run.py --press MOMENT BUTTON[,HOLD]`, `--press-file FILE` and `--trace-state` pass them on (the options keep the order given; a file after `--` is expanded for the summary too); `make pc-game PRESS="cd:9+400 START" TRACE=1` (one press from `make`; several: `game_run.py` or `--` arguments).

*The frame bound of a scripted run.* (A script from `--press-file` counts like the presses given one by one: the bound comes from its last press. A route of 3,262 passes with 172 presses runs in about 1 s.) The default bound of `game_run.py` is 600 passes, which ends a run long before the title (`cd:9+400` is pass 3819), so a run with presses and no `--frames`
of its own (`FRAMES=N` in `make pc-game`) gets the bound that reaches its latest press: for `pass:P` the pass P + HOLD + 600, for a `cd:N+K` moment, whose pass nobody knows before the run,
6,000 passes (the New Game menu is up at pass 3820, the CROSS of the menu walk is pass 4119; the run takes about 4 s). A run that asks for pictures still has no bound and ends after the last one.
After the run `game_run.py` prints `pc-game: presses: all N went down`, or which never went down (the first 8 by number, then `; and N more`); one the frame bound cut off (an explicit `--frames` too small) is `pc-game: FAIL` (exit 1),
one after a stop at a stub only a note.

*Why events, not the smoke's rule.* `redux/boot_smoke.lua` taps START every 120 **vsyncs** from the 30th of its state, until the menu is up: the number of passes between two taps depends on
the clock model (a pass is one to three vblanks), so the same rule on the PC would press at another game moment. A press at `cd:N+K` is the same event on both sides (the anchor of "Same-moment frames"),
and `redux/frame_probe.lua` makes it (`MML_FRAME_PRESS`, from the `press:` list of the moments file: `- {spec: "cd:9+400", button: START, hold: 6}`; the smoke stays at `MML_SMOKE_NO_INPUT=1`, so
nothing but the list presses): the buttons go down at the same loop top and the pad calls (`pad.setOverride`/`clearOverride`) are made at the next `GPU::Vsync`, which is when the PC's core
reads its mask, not from inside the breakpoint. Overlapping presses are the **union** on both sides: the PC ORs the masks, and the probe makes the pad hold the union of the buttons of the
presses that are down (a button one press releases stays down while another still holds it, a release and a press of one button at the same top never let it up), as `tests/test_redux_frame_probe.py`
shows by running the real script under LuaJIT with a mocked pad.
*The shortest hold for the comparison is 4 passes* (`MIN_REDUX_HOLD`, in the moments file's `press:` and in the probe): the smoke's pad use is never shorter than four frames and a pass takes at least one
vsync, so a shorter hold would be a tap the pad was never shown to read (the test applies hold 4 at one top per vsync and finds the pad calls 4 frames apart); `pc_game --press` by hand takes 1.
`redux_frame.py` records the list in `redux.json` (`presses`) and the probe's observations (`press_events`: for each press the loop top, as Redux's pass number, the CD request count and the tops since it,
at which it went down and came up), after checking them (`redux_frame.press_event_problems`, **one function for the log validation and for `frame_run.py` reading a stored reference**): each press down exactly once with its own spec and buttons (an empty observation for a non-empty list, a second down, a release without its down and a press nobody asked for are each a problem), **its counters satisfying the spec** (`cd:N+K` at cd N since K, `pass:P` at pass P),
released once at the down pass + HOLD, and released if the run reached that pass. `frame_run.py` hands the same list to `pc_game`, refuses a reference taken with other input or without
well-formed observations (before the PC runs: exit 2), and compares the PC's `press K ...` lines with the Redux events up to the last moment both sides reached: a `cd:` press by `(cd, since)` (the pass numbers differ by the constant 2 of
"Same-moment frames"), a `pass:` press by its pass; a fire missing, shifted, early or double on the PC is `DIFF input: ...` and an unexpected result. Tests: `pc_padtest` (`test_pad_script`: the grammar, hand-counted
press and release tops, overlap, the event list, a passed-over moment, the observer order, the mask into port 1's buffer), `tests/test_pc_frame.py`, `tests/test_redux_frame_probe.py`.

### Sound clock (D9 S6)

D9 step S6 (`docs/sound-d9-plan.md`; task `sndclock1`). Sound runs on the same virtual clock as everything else: there is no
second timeline and no host time. `src/pc/runtime/sound_clock.{h,c}` (the contract is in the header), the XA side in
`src/pc/cd/xa.{h,c}`. Nothing in the game installs a sink yet: with none (the default) no sound work happens and every earlier
test is unchanged.

**The timeline.** The clock's 9,000 ticks/s (`pc_cd_now()`), a vblank every 150 ticks. Output runs at 44,100 frames/s, which is
49/10 frames per tick, kept exactly: the frames due at tick t after the anchor are floor(t · 49 / 10) in `u64` (no float), each
render gets the whole-frame difference and the tenths (0..9) carry. One vblank = 735 frames, one virtual hour = 158,760,000.

**The hook order** (`clock.c`, `vblank()` and `pc_clock_advance`):
1. at each boundary the clock applies, `pc_sound_sync()` first: the frames up to that tick are rendered with the old state;
2. `pc_sound_vblank(enabled)`: the vblank is counted for the sequencer (or, suppressed, follows the mode below); a suppressed
   vblank stops here, as the counter, pad and callback do (A7);
3. the counter, the pad refresh, the observer (as before);
4. `pc_sound_vblank_cover()` as a run of the game's vblank callback starts, the callback, then `pc_sound_vblank_seq()`: one
   sequencer tick (`seq_tick`, `SsSetTickMode(1)`, once per vblank) for every enabled vblank the run covered, after a latched
   tick when one is due (LATCH below). A vblank that falls due inside the callback (a nested advance) is seen but not covered:
   its tick follows the re-run (A3). A vblank gets its tick whether or not the game set a callback;
5. at the end of each `pc_clock_advance`, `pc_sound_sync()` again.

An API event that changes the voices (a key-on, a register write; the libspu/libsnd HLE, S8/S9) calls `pc_sound_sync()` first;
`pc_sound_cd_input()` syncs before it hands frames over, so CD audio enters at the current frame.

**[A] choices** (unmeasured; the study's S2 probe would settle the first):
- The sequencer tick of a vblank whose callbacks are suppressed (`StopCallback`): **SKIP** (default, lost like the counter, pad
  and callback) or **LATCH** (`pc_sound_set_seq_suppressed`: one tick held, like the single `I_STAT` vblank bit, delivered after
  the callback of the first vblank after the stretch). The voices render through the stretch either way. **The latch rule:** a
  latched tick is delivered only by the post-hook (`pc_sound_vblank_seq`) of a callback run whose cover came after the latch
  was set. A latch set during the run being completed (a suppressed vblank nested in its callback) stays pending for the next
  run, so that run's own vblank still gets exactly one tick. Latches and covers draw numbers from one sequence (`held` = the
  oldest pending latch, `last_latch` the newest, `cover_gen` the last cover): the post-hook delivers when `held < cover_gen`,
  one tick for all the latches before its cover, and keeps those after it as one. A change of mode drops every pending latch
  (setting the mode it already has keeps them).
- `pc_clock_reset` (and `pc_sound_clock_reset` alone) drops every tick not yet given (owed to vblanks no callback run covered,
  and the covered one of a run in progress when called inside a callback) and every pending latch, and keeps the frame
  accumulator (anchor and remainder); `pc_sound_reset` restarts all of it at the current tick and keeps the sink.
- Time never runs back in the CD model; if it did, the accumulator re-anchors without rendering.

**XA into the sink** (the conversion since m7-sndxa1 r2; before it, linear interpolation of ours). `pc_xa_to_sound` (a
`PcXaRawFn`, `user` = a `PcXaResampler`) takes the decoder's output at 37,800 or 18,900 Hz, mono or stereo, before the volume
matrix; converts it to 44,100 Hz with **psx-spx's "25-point Zigzag Interpolation"** (CDROM format chapter: `Output37800Hz`, a
32-entry ring, a six-step counter, seven outputs per six inputs from `ZigZagInterpolate(p, Table1..Table7)`, 29 taps each,
`/8000h` per term, `MinMax`); the seven tables are written from the document's table in `src/pc/cd/xa.c`); applies `pc_xa_mix`
at the volumes `CdMix` last stored to each 44,100 Hz piece; and calls `pc_sound_cd_input`: no second volume step, no global
mono, and `pc_xaplay`'s own stream (SDL's resampler) is untouched. Pieces of at most 1,024 frames. After n frames at 37,800 Hz
from a reset the output count is floor(n / 6) · 7 (18,900 Hz: floor(2n / 6) · 7) whatever the burst sizes; a sector (2,016 or
4,032 frames per side) is a multiple of six, so a 37,800 Hz stereo sector gives 2,352 frames, as before. Other rates and channel
counts are dropped. Where psx-spx is silent:

- [A] one ring per output side; a mono sample goes into both, so mono gives left = right.
- [A] 18,900 Hz: each sample goes through `Output37800Hz` twice. psx-spx has no 18,900 Hz table or formula; it only
  guesses ("two-step theory") that the hardware filters, then interpolates, and that 18,900 Hz "has lower-pitch zigzag, and gets
  spread across about fifty 44100Hz samples". The doubled input does not reproduce that: an impulse spreads over 29 non-zero
  output frames (the selftest's 18,900 Hz vector), as at 37,800 Hz. A measured 18,900 Hz response would replace this; the
  game's XA in the door scene is 37,800 Hz (S15 figures below).
- [A] `/8000h` is a floor (an arithmetic shift by 15), per term, as the ADPCM `/64` in the decoder.
- [A] start-up (`pc_xa_resampler_reset`, at `pc_audio_install_xa`): rings zero, p = 0, sixstep = 6 (psx-spx: the counter is
  "uninitialized random" on power-up). Nothing is cleared at a rate change, a channel-mode change, a new file or channel, or a
  seek: the rings, p and the counter carry (psx-spx: a 900h-byte sector holds a multiple of six samples, so the counter is the
  same before and after a sector).
- [A] the volume matrix after the conversion: psx-spx resamples "the 37800Hz XA-ADPCM output" and gives ATV0..ATV3 as the
  CD's output volumes (CD-DA at 44,100 Hz goes through them too), but does not state the order. Both steps are linear, so the
  order shows only in rounding and saturation.
- The tables as published: each table's taps sum to 73E5h..741Dh, a DC gain of about 0.906 (−0.86 dB). psx-spx says its
  formula and table give "nearly correct results, but with small rounding errors in some cases"; kept as published, so a steady
  level plays about 9 % below the linear resampler's.

**What plugs in.** The sink (`PcSoundSink`, native state, C3) has three functions: `render(n)`, `cd_input(lr, n)`,
`seq_tick()`. `pc_game`'s sink is the S5 adapter in `src/pc/sdl/audio.c` ("Sound output (D9 S7)"): `render` =
`pc_spu_render` into the output, `cd_input` = `pc_spu_cd_input`, `seq_tick` = `pc_snd_seq_tick()`, the libsnd HLE's per-tick
sequencer pass. S7 (SDL stream or WAV file) takes the frames `render` produced; it paces nothing, the virtual clock decides how
many frames exist.

**Tests** (`pc_selftest`): `sound_clock_test.c` (the hour at four granularities, 735 per vblank, the carry across a clock reset,
the hook order, a sync before an event, the suppressed modes, nested vblanks) and `xa_resample_test.c` (the impulse
responses at 37,800 Hz stereo and 18,900 Hz mono worked by hand from psx-spx's table rows, a saturation through `MinMax`, 1 s at
both rates, odd-length bursts equal to one burst, mono equal to stereo with left = right, the [A] carry across a rate change, the
path into `cd_input` with `CdMix` applied after the conversion); `audio_sink_test.c` sends one synthetic sector per rate and
channel mode through the sink `pc_audio_install_xa` installs and checks the drained frames against
`tools/pc/xa_zigzag_ref.py sink`, a separate reading of the same psx-spx text with its own copy of the table. Synthetic signals
only.

### Sound output (D9 S7)

D9 step S7 (`docs/sound-d9-plan.md`; task `sndsdl1`). The S6 sink gets its first user: `pc_game`'s sound output, one 44,100 Hz
s16 stereo stream with two optional destinations. `src/pc/sdl/audio.{h,c}` (the sink and the SDL3 device stream; the contract
is in the header) and `src/pc/runtime/wav_out.{h,c}` (the WAV writer, SDL-free).

**Options** (`pc_game`; `docs/commands.md`, the `make pc-game` row):
- `--audio-wav FILE`: the frames go to a WAV. FILE follows `--ramhash`'s path rule (`outpath.h`): under `<root>/build` (a
  relative name is relative to the root), no symbolic link in its directory, not a temporary file's name, an existing file a
  plain file with one link; it is checked together with the run's other outputs (never a card's file or a `--ramhash`/
  `--ramlines` result). All outputs of a run (RAM hash, WAV, flicker log, Jev log and its RAM dumps, `--spu-snaps`' files, pictures,
  `--perf-log`, cards, the player's settings) are compared in one place, `check_outputs` in `pc_main.c`, before any is opened: two that
  would be one file are a setup error, exit 2, and the file keeps its contents. A new output option is added there. A refused or uncreatable FILE is `pc_game: setup error: --audio-wav: ...`, exit 2, before the game starts.
- `--spu-snaps LIST DIR` (D9 S20): at the sequencer tick of each listed vblank (`A,B-C`, at most 512) the reverb work area goes
  to `DIR/spuram-V.bin` and one line (buffer address, the unit's frame, `vLOUT`/`vROUT`, EON, SPUCNT, mBASE) to `DIR/snaps.txt`;
  DIR must exist under `build/`. Read only (sound, clock and game unchanged); needs a sink (a WAV or the device), else a setup
  error. The comparison: `tools/pc/reverb_area.py` (`docs/sound-d9-reverb.md`, "Work area: native against R3").
- `--window` opens the SDL3 audio device (default playback device; `SDL_AUDIO_DRIVER` picks the driver) unless `--no-audio`.
  A device that cannot be opened is one warning line and the run goes on without it: with no WAV either, on the null output
  (as `--no-audio`), so the sequencer still ticks and `SsIsEos` turns (P19, m7-pcplay10: before, no sink was installed and
  GAME OVER waited forever at main state 9 step 4). **A headless run never opens a device.**
- With neither a WAV nor a device asked for (a headless run without `--no-audio`) no sink is installed and the sound clock does no
  work (S6's default): the sequencer never ticks, so a death's GAME OVER never ends (P19); automated runs pass `--no-audio`.

**Timeline.** Installed before the first vblank, after `pc_sound_reset()`, so the frames put are exactly floor(t · 49 / 10) of
the run's ticks (735 a vblank). The output paces nothing: the virtual clock decides how many frames exist, and a put never
blocks. At exit (any `exit()`, after the window closes, before SDL shuts down) one line on stderr:
`pc_game: audio: F frames over T ticks from tick A (V vblanks); WAV data B bytes; device D frames, X dropped; xa_to_sink S (N
without a sink, O filtered out), K decoded (Y frames), R reserved; CD in C frames, cd_dropped E` (the XA part since S15, below).

**The phase** [P]. The vblank grid is fixed by the CD model's time, not by the install: `pc_clock_reset()` puts the first
boundary at the next multiple of 150 ticks after `pc_cd_now()`, and the start-up before it has already moved the CD model's
time. The install tick A is printed so the phase is explicit: A mod 150 = p, and the first vblank comes 150 − p ticks after the
install. A `--frames N` run stops inside a vblank interval (the frame bound fires part-way through it, after a tail of q ticks),
so the data is never a whole number of vblanks: T = (150 − p) + (V − 1) · 150 + q = 150 · V − (p − q), F = floor(T · 49 / 10),
B = 4 · F, file = B + 44. For the US disc with card `a_s2.mcd`, headless (`--cue disks/us/MML.cue --card1 build/pc/cards/a_s2.mcd
--card1-scratch --frames N --audio-wav build/p3-N.wav`), A = 27,331 (p = 31) and q = 23 in every run, and V = 2N + 7, so
T = 300N + 1,042, F = 1,470N + 5,105, B = 5,880N + 20,420. Measured (sndsdl1-r2): N = 300 gives 446,105 frames, 91,042 ticks,
607 vblanks, 1,784,420 data bytes, a 1,784,464-byte file; N = 600 gives 887,105 / 181,042 / 1,207 / 3,548,420 / 3,548,464 (so
181,042 = 1,207 · 150 − 8 with 8 = p − q); N = 1,000 gives 1,475,105 / 301,042 / 2,007 / 5,900,420 / 5,900,464.

**The WAV** [P]: the canonical 44-byte RIFF/WAVE header (PCM format 1, 2 channels, 44,100 Hz, 16 bits, block align 4, byte rate
176,400; built byte by byte, little-endian on any host), then the frames as interleaved left/right s16. Both sizes (RIFF at
offset 4 = 36 + data, data at offset 40) are rewritten after every write and once more on close. Each chunk is appended first,
then its byte count is published as the committed size (an atomic), then the header is rewritten from it (`pwrite`): the header
always describes a prefix of whole, fully written frames. Bytes past the committed size (an append the program ended in) are
allowed; a reader stops at the data size. Covered ends: `exit()` (the close, via `atexit`); SIGINT, SIGTERM and SIGHUP (the card
host's handler runs the async-signal-safe signal finalizers, `finalizer.h`, before the default action); `ps1_fatal` and the
closure's stubs (the finalizers run before their `abort()`). **Not covered:** SIGKILL, a power loss (no `fsync`), a plain `abort()`
or `assert` elsewhere and the crash signals (SIGSEGV, SIGBUS, ...): the header then holds the size of the last rewrite, still a
prefix of whole frames. [A] SIGABRT is not caught: the deliberate aborts run the finalizers themselves. Sizes are `u32`: the data stops at 0xFFFFFFD8 bytes
(the largest whole-frame size whose RIFF size fits; about 6.8 h), the frames that fit written, one message. A write error (a
full disk) is one message and stops the WAV; the game runs on, and the close reports it (`-1`).

**The device** [A]: an `SDL_AudioStream` on the default playback device, 44,100 Hz s16 stereo. The game thread and the device
share one lock-free single-producer/single-consumer ring (C11 atomics, no mutex) of `PC_AUDIO_QUEUE_CAP_FRAMES` = 4,410 frames
(100 ms). The game thread writes into it; the consumer is SDL's stream callback on SDL's audio thread, which takes what the
device asks for (a dry ring: SDL plays silence). Chosen over a pump thread of ours: SDL already runs a thread that knows how much
it needs. A put never blocks and never calls SDL audio; it adds what fits and **drops the newest** frames beyond it (counted,
`dropped`): the queued audio stays continuous and the latency bounded. The WAV is written before the ring and always gets every
frame. A stream that refuses frames in the callback only raises a flag: the game thread reports it once and drops from then on;
the stream is destroyed at close, never in the callback. While a device is open and has not failed, frames put = frames the
device took + queued + dropped.

**The S5 adapter** (task `snds5adapt1`) is the sink's three functions in `audio.c`; the byte counts, the WAV length rule and
the ring are unchanged:
- `render(n)`: `pc_spu_render` in pieces of `AUDIO_CHUNK_FRAMES`, each put as it is mixed (`pc_audio_put`).
- `cd_input(lr, n)`: `pc_spu_cd_input` at the SPU's own CD volume, read back with `pc_spu_cd_volume` (`spu.h`) and passed
  unchanged; the frames the SPU's CD queue (18,816, two sectors of the slowest XA stream: m7-sndxadrop1, "XA into the CD queue" below) refuses are counted in `cd_dropped`. **The CD volume** (AVOLL/AVOLR) is the
  one the game sets with `SsSetSerialVol(0, l, r)` (S8, `libspu1`: `libsnd.c`, the 0..7Fh level scaled to 0..7FFFh, [A]); 0/0
  after `pc_spu_reset` (psx-spx gives the register no reset value), so XA is silent until the game's first call. The old
  default (`PC_AUDIO_CD_VOL_DEFAULT`, `pc_audio_set_cd_volume`) is gone.
- `seq_tick()`: `pc_snd_seq_tick()`, once per sound tick in the S6 order, **after** the render of the interval that ends at that
  vblank (`clock.c`: sync, cover, the callback, then the sequencer). The rendered interval is time before the vblank; a tick at
  the vblank changes the voices from then on, so what it keys on sounds from the next interval's first frame and never reaches
  back into frames already put. `audio.c` is its only caller in `pc_game` (`pc_sndtest` drives it directly).

**XA in `pc_game`** (D9 S15, task `sndxa1`). `pc_audio_install_xa` (`audio.h`), called by `pc_main.c` right after
`pc_audio_install` (so only when there is an output; otherwise the drive's default sink counts and drops the sectors as before),
installs the output's own `PcXaSink` as the drive's XA sink: `raw` = `pc_xa_to_sound` with the output's own `PcXaResampler`,
no `out` (since sndxa1 r2). The chain is the drive's routing (Setmode bit 6 and the filter, "CD layer") -> the decoder -> psx-spx's
zigzag conversion to 44,100 Hz ("XA into the sink" above) -> `pc_xa_mix` at the `CdMix` volumes -> `pc_sound_cd_input` -> this
sink's `cd_input`: the SPU's CD FIFO at the SPU's CD volume
(`SsSetSerialVol`). That is psx-spx's path for CD audio (the CD-ROM's audio volume matrix, then the SPU's CD Audio Input Volume,
1F801DB0h); no other level is applied. [A] the SPU's CD Audio Enable (SPUCNT bit 0) is not modelled, so the CD input always mixes:
the game's one `SsSetSerialAttr(0, 0, 1)` (start-up, `Sound_init`) turns the CD mix on and nothing turns it off. `pc_audio_close`
puts the default sink back before it frees the output. The exit line's XA part: `xa_to_sink` and its parts are the drive's counters
(`pc_cd_get_stats`, since the last `CdInit`), "decoded" and "reserved" the sink's, "CD in" the frames offered to the SPU's CD FIFO and
`cd_dropped` the refused ones. `pc_xaplay` keeps its own stream (SDL's resampler); `pc_xacheck` and `pc_xatest` are unchanged.

Measured (sndxa1, local headless runs, US disc, `tools/pc/game_run.py --frames 5600 --press cd:9+400 START --press cd:9+700 START
-- --audio-wav ...`): `xa_to_sink 2763 (0 without a sink, 16921 filtered out), 2763 decoded (5570208 frames), 0 reserved; CD in
6498576 frames, cd_dropped 0` (6,498,576 = 5,570,208 x 7 / 6). The same run without the sink has the same frames, ticks and vblanks
(8,237,105 / 1,681,042 / 11,207) and `2763 without a sink`. Its WAV against this one, per vblank of 735 frames from the install: XA
sounds in vblanks 456..6,596 (before the title) and 8,598..11,205 (after New Game, through the door scene to the run's end). The
door scene (`door-pre` `cd:12+940` at vblank 10,405 to `door-end` `cd:12+1010` at 10,545) has XA in all 141 vblanks (RMS 715 with
it, peak 2,778, 49 without; r1's linear resampler gave 788: the zigzag tables' DC gain, about 0.906, "XA into the sink"; the exit
line's counts are the same with both resamplers, re-run sndxa1 r2), and runs stopped there count `xa_to_sink` 2,513 and 2,557: 44 sectors in 140 vblanks, one 37,800 Hz stereo stream
at double speed (18.75 sectors a second). S22's comparison is recorded in `docs/sound-d9-xa.md`: command-to-onset start PASS +9.804 samples native later against marked interpreter Redux (294-sample sector), drive path only; scene-to-command scheduling untested (±1 vblank), and original dynarec command timing unmeasured. sndxa4 compensated level PASS 732/732 RMS channel-windows and 42/42 bands, superseding the original fixed-anchor 604/732: Redux's CD delivery cadence inserts about 59 ppm of silent packet-boundary frames. Native follows the documented model, no sink change; the reference cadence difference is acknowledged below. Full scene-start acceptance remains unproved.

**Test** (`pc_selftest`, `audio_sink_test.c`, `test_xa`; synthetic): after `pc_audio_install` + `pc_audio_install_xa` the drive
holds `pc_xa_sink_sector` (`pc_cd_get_xa_sink`, a test getter); four hand-built sectors, one per rate and channel mode (37,800 /
18,900 Hz, stereo / mono; every unit header 02h, the nibbles from two formulas: a varying signal), each given to that sink as the
drive gives it, are decoded (2,016 or 4,032 frames), offered to the SPU (2,352 / 4,704 / 4,704 / 9,408 frames, all taken: until
m7-sndxadrop1 the 4,096-frame CD queue refused 0 / 608 / 608 / 5,312 of them) and play, at CD volume 7FFFh and main volume 3FFFh, as `tools/pc/xa_zigzag_ref.py sink`
computes (frames 1,000..1,007 and an FNV-1a 32 of the 2,205 drained frames); the close restores the default sink; no output installs
nothing. (Until sndxa1 r2 a constant-sample sector with the linear resampler's levels.) Hand mutants killed: a close that keeps
the sink, a sink with no `out` (r1); r2: a sink with no `raw` (20 checks fail), `/8000h` as a truncation (11), sixstep starting at
5 (15), `CdMix` left out after the conversion (1, `xa_resample_test.c`'s swapped impulse).

**XA into the CD queue** (task `m7-sndxadrop1`, 2026-11-10). The sink hands all of a sector's 44,100 Hz frames to the SPU's CD
queue at the moment the drive delivers the sector; psx-spx's drive decodes the sector into its own buffer and plays it out over the
sector's time. So the queue has to take a whole sector on top of what is left of the one before. A sector gives 2,352 frames
(37,800 Hz stereo), 4,704 (37,800 Hz mono or 18,900 Hz stereo) or 9,408 (18,900 Hz mono: 4,032 samples, each twice through the
7/6 conversion). The queue held 4,096 frames, so every sector of the three slower kinds lost its tail: 608 or 5,312 frames. The
game-over listening route found it: its 308,096 refused frames were 58 sectors of 18,900 Hz mono (file 1, channels 0..5, coding
04h, one sector in 32 at double speed, LBA 49,171 on), from vblank 9,450 to 12,461 (58 x 5,312 = 308,096 exactly, so the
START at pass 4,400, the earlier candidate, plays no part). A sector came every 1,920 ticks, which is 9,408 frames of time, so the
rate was right; only the queue was too small. The fix is [A] `PC_SPU_CD_FIFO_FRAMES` 18,816 (`spu.h`, two of the largest sectors;
`audio.c` checks it against `xa.h` at compile time). A queue that never filled behaves as before, so only output that dropped
frames changes. Nothing paces the game, and virtual time is unchanged. A full queue still refuses frames and counts them in
`cd_dropped`. Test (`pc_selftest`, `audio_sink_test.c`, `test_xa_slow_stream`): 8 synthetic 18,900 Hz mono sectors through the
installed sink at the drive's spacing. Each is taken whole (the queue holds 9,408 frames after each one), the queue is empty again
when the next falls due, and each interval renders 9,408 frames. The first 2,205 frames match `xa_cases[3]`, and nothing is
dropped. Then two sectors at one instant fill the queue exactly with no refusal, and a third is refused whole (9,408 counted). Hand
mutants killed: the queue back to 4,096 (19 checks fail, 6 of them in the new case) and refusals left uncounted (3).
`tools/pc/xa_zigzag_ref.py sink` uses the same queue size; `pc_sputest`'s ring test is now written in terms of the size. Not
compared with Redux: no capture covers this stretch.

Reverb: `docs/sound-d9-reverb.md` (S14; not yet measured against Redux). Since S8 the game's `SsSetMVol` sets the main volume and `SsSetSerialVol` the
CD volume, and `SpuSetKeyOnWithAttr` keys its direct sounds (`libspu.c`): a headless `--audio-wav` run to the title and the menu
(`libspu1`, 6,000 passes, local, the WAV not kept) is silent through the boot and the logos and sounds from the title's start
(~114 s of virtual time) through the menu. Since S15 the XA streams sound too ("XA in `pc_game`" above: from vblank 456).

**Tests of the adapter** (`pc_selftest`, `src/pc/selftest/audio_sink_test.c`; synthetic): a keyed voice through the clock and
the sink is non-zero and bit-exact against `pc_spu_render` run directly, 735 × 4 bytes a vblank; no voice gives all zero and
put = drained + dropped + queued over an overfilled ring; CD input is muted at the default and at 4000h/2000h plays at the
level worked by hand (499, −250 after the main volume), the refused frames counted; the sequencer's own tick count at each
event equals `pc_sound_seq_ticks()` and the frames put by then (the swapped order fails).

**Tests** (`pc_selftest`, `src/pc/selftest/audio_out_test.c`; synthetic, files under `build/selftest-audio/`, removed after):
the header's 44 bytes for a given size, literally, and the clamp; the length after 60 vblanks of the sound clock and after an
irregular pattern of clock steps (data = floor(ticks · 49 / 10) · 4, the frames read back); the sizes patched on close; an
injected write error (the run goes on, `frames_in` keeps growing, the close reports it) and a small limit (whole frames);
the path rule (good relative and absolute names; `../`, `build/../`, outside `build/`, a trailing slash and a symlinked
directory refused); the device cap on SDL's dummy driver with the device paused (200 puts never block, the queue never passes
the cap, the drops add up); the ring under contention (a counted ramp put by the game thread while a consumer thread drains it:
the frames taken come in order, their sum is the sum of the frames the puts accepted, the counters add up, and both the take and
the drop paths ran); the real callback
(an unpaused dummy device fed a vblank at a time: no put waits, the callback takes frames, the counters add up); the ends, each
in a forked child (SIGTERM after a publish, SIGTERM before an append, `ps1_fatal` after a publish: the header holds exactly the
committed size, 16,096, 12,000 and 16,096 bytes, whole frames, and the file holds at least that plus 44). The selftest links `libpcsdl.a`, `libpcrt.a` and `libgame.a` and is built with `PC_REPO_ROOT`.

### Output timing (D9 S17)

D9 step S17 (`docs/sound-d9-plan.md`; task `sndsdl2`). **The rule** (the user, 2026-11-10): "Audio should slow down if the game
slows down. The player shouldn't have the audio drop if the game slows." The game's virtual time stays exact (735 frames a vblank
into the sink, S6) and nothing paces the game; the device plays what the game produced at the speed the game produced it. That is
what emulators call dynamic rate control: the device side resamples the ring by a ratio r (input frames per device frame) that
follows the ring's fill level. A slow game gives slower, lower audio instead of gaps; a short hitch is absorbed by the prefill.
All of it is in the output stage (`src/pc/sdl/audio.c`, the device side of the ring): the sink, the ring's producer side and the
WAV are unchanged, so `--audio-wav` and every headless run are bit-identical to before (a headless run opens no device and runs no
controller).

**Before.** A slow vblank under `--window` (`video.c` restarts its 60 Hz interval from now when it runs late) let the device run
dry: SDL played silence in the middle of the sound, uncounted. Section (e) of the plan.

**The design** [A] (the figures chosen by a simulation of the producer's 735-frame bursts against 1,024-frame device pulls with
timing jitter, host/device clock drift of ±0.2 %, slow stretches of 25, 50 and 90 % and stalls; then checked by the selftest and
the measured runs below):
- **Where.** The SDL stream callback (SDL's audio thread) runs the controller and the resampler; the game thread never waits and
  never calls SDL audio, as before. The ring's single-producer/single-consumer rule is kept: the consumer takes whole input frames
  off the ring (`tail` is still the frames the device took) into a 4-frame history of its own.
- **The resampler.** 4-point cubic Hermite (Catmull-Rom) interpolation per channel at the fractional read position, the result
  rounded and clamped to s16. At r = 1 and phase 0 it returns the input frame itself.
- **The target and the prefill.** The controller holds the ring's **trough** (the lowest fill over a window, not the mean: the
  fill is a sawtooth of the game's 735-frame bursts against the device's pulls, and its minimum is the margin that matters) at a
  target T: default **2,940 frames (4 vblanks, 66.7 ms)**. Playing starts (and restarts after a stall) when the ring holds the
  **prefill, T + 1,470 frames** (6 vblanks, 100 ms; with T + 735 the start's trough sat below T and the start's swing lasted 3.3 s
  outside ±0.5 % in the simulation, 1.1 s with T + 1,470); until then the device gets silence. The mean fill, the latency the ring
  adds, comes out at about T + 900 frames (the sawtooth's half height); the device's own buffer comes on top.
- **The latency option.** `pc_game --audio-latency MS` (with `--window` and its device; 20 to 180; without it T = 2,940) sets
  T = MS × 44.1 frames (rounded down). A lower
  value means less latency and less room for a hitch: the simulation at T = 1,470 (33 ms) gave ramped stalls at a 50 % slowdown.
- **The control law**, once per block of 128 device frames (2.9 ms; the device's request is split into blocks, so the response
  does not depend on SDL's request size): with fill = frames on the ring, the long trough L = the lowest fill at the last 64 block
  starts (8,192 device frames, 186 ms) and the short trough S = the lowest of the last 17 (2,176 frames, 49 ms), the errors are
  eL = (L − T) / T and eS = (S − T) / T. The gentle part acts on eL; the steep part only when eS leaves the band −0.4..+1.0
  (x = eS + 0.4 below it, eS − 1.0 above it, else 0). An integrator I, the learned rate, moves by (0.1 × eL + 4 × x) × the block's
  seconds (the eL term only once the long window is full) and stays in the bounds; r = I + 0.05 × eL + 1.0 × x, clamped to the
  bounds. At full speed only the gentle part acts and r stays within about ±0.5 % of the game's rate over the device's (the
  device's clock is never exactly the host's: SDL's dummy driver runs 0.45 to 0.55 % fast, so there r settles near 0.995; a
  simulation with equal clocks: 0.995..1.004); a slowdown
  drops the short trough out of the band and the steep part follows it within about 0.1 s; the integrator then holds the new
  rate (the simulation's 25 % slow stretch settles at r = 0.796..0.803, 1 / 1.25 = 0.8) with the trough back at T.
- **The bounds: r from 0.5 to 1.05.** Down to half speed (one octave lower) the audio slows with the game. Up to 5 % fast: enough
  for clock drift (host vs device, typically under 0.1 %) and for draining the refill after a slow stretch ends.
- **Below the lower bound** (a long stall: a paused or dragged window, a breakpoint, a game slower than half speed): when a block
  starts with fewer than **408 frames** on the ring, the output fades out over **256 device frames** (5.8 ms, linear; the
  watermark leaves the fade its frames at the highest ratio), then plays silence until the ring holds the prefill again, then
  fades in over 256 frames with I reset to 1 and the windows cleared. That is a **stall**: counted, with the silent device frames.
  Silence is right there; the ramps keep it free of clicks. A game slower than half speed gets cycles of slowed audio and short
  ramped silences.
- **A game faster than the device** (the device's clock slow, or the ring refilling after a slow stretch): the same control
  speeds up to 1.05. Beyond that the ring fills to its **cap, 4 × T** (default 11,760 frames, 267 ms), and the put drops the
  newest frames as before (counted, `dropped`). `--window` paces the game at 60 vblanks a second, so only drift and a refill reach
  this path; a headless run has no device and no ring.
- **An underrun** is a device frame the resampler needed an input frame for and the ring had none, outside a fade (the sound would
  stop with a click). The watermark makes it impossible by construction; it is counted so the measured runs prove it.

**The exit line** is unchanged; when a device was opened a second line follows: `pc_game: audio: output: underruns U, stalls S
(G silent frames), ratio MIN..MAX mean M (steady A..B; O ms outside 1 +-0.5 %), latency target T ms, fill mean F ms, max X ms
(P frames played)`. Over the playing blocks: the ratio's minimum, maximum and mean (with no stall, the game's rate over the
device's); the steady band, the ratio's minimum and maximum over the blocks 10 s or more after the last (re)start (past the start's
swing); the device time played at a ratio below 0.995 or above 1.005; the fill at the blocks' starts. Silent frames are the
stalls' (the start's prefill is not counted). An underrun also fades out and counts as a stall.

**The measured-run hook.** `pc_game --test-late FIRST:COUNT:US` (with `--window`; up to 4 times) makes each of the vblanks FIRST
to FIRST + COUNT − 1 of the window's pacing US microseconds late (`video.c`, `pc_video_set_late`: after the interval's sleep it
sleeps US more and the next interval starts that much later, as a slow game would; overlapping entries add up): every vblank 25 %
late for 10 s is `--test-late 1800:600:4167`, a 2-second stall `--test-late 1800:1:2000000`. It moves no virtual time and changes
no frame: it is the measurement's stand-in for a slow host. Not with a headless run (usage error, exit 2).

**Tests** (`pc_selftest`, `audio_sink_test.c`; deterministic: `pc_audio_test_open_drc` gives an output with the ring and the
device side but no device, and `pc_audio_test_pull` does the callback's work for one request; the game puts a vblank every P
device frames and the device pulls 1,024 at a time, on one timeline of device frames, no clock; the game's frames are one constant
value, which the resampler returns exactly at any ratio, so any other device frame of a played stretch is a gap or a fade):
`test_drc_prefill` (silence and no counter moves until the ring holds the prefill, 4,410 frames, then a monotone fade in over 256
frames to the exact value; the first block's ratio 1.025 = 1 + 0.05 × 0.5; frames put = taken + queued + dropped; the target
clamped to 882..7,938), `test_drc_cubic` (a step from 4,000 to 8,000 rings under 4,000 and over 8,000: the cubic, not a linear
interpolation), `test_drc_step` (full speed: no frame off the value, ratio within ±0.5 % after the start, steady band and mean at
1 ± 0.1 %; every vblank 25 % late: no gap, no stall, no underrun, the ratio above 0.6 in the first 3 s and 0.78..0.82 over the
last 7 s, mean 0.795..0.805 and the fill's mean back at the target over the last 2 s; full speed again: nothing dropped, the fill
under the cap, back to ±0.5 %; the game 3 % fast: 1.02..1.04, nothing dropped, the fill at the target; 20 % fast: the ratio at its
bound 1.05 and the cap drops the newest), `test_drc_stall` (the game stops: a fade out from the value to 0 over 256 frames, then
silence, one stall, no underrun, the silent frames counted; it comes back: one fade in, the value again, still one stall; a game
at 40 %, under the bound: stalls and the ratio at 0.5, no underrun; with the watermark taken away (`pc_audio_test_set_watermark`)
the ring runs dry while playing: one underrun, counted, and a fade). Hand mutants killed: the ratio fixed at 1 (11 checks fail), no
steep part (11), no gentle integrator (2), no watermark (3), no fades (3), the prefill = T (7), the underrun not counted (1), a
linear interpolation (1).

**Measured** (2026-11-10, `SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy`, `tools/pc/game_run.py ... -- --window`, title and
attract demo, default target): **10 minutes at full speed** (`--frames 18000`, 36,007 vblanks): 0 underruns, 0 stalls, 0 dropped;
ratio 0.9857..1.0349 over the whole run (the start's swing), steady band 0.9857..1.0030, mean 0.9943 (the dummy driver's clock
runs 0.55 % fast against the pacing: device 44,289 frames/s, game 44,088; so the "outside 1 ±0.5 %" time is most of the run);
fill mean 84.2 ms, max 113.2 ms. **Every vblank 25 % late for 10 s** (`--test-late 1800:600:4167`): 0 underruns, 0 stalls,
0 dropped; the game's rate falls to about 35,300 frames/s (0.797 of the device's) and the ratio, after a swing down to 0.6685 in
the first second, holds 0.79..0.81 from 3 s into the stretch to its end; when the game is back at full speed the ratio sits at
its bound 1.05 for about 2 s (fill max 176.6 ms, under the cap) and is back near 1 within 5 s. **A 2-second stall**
(`--test-late 1800:1:2000000`): 0 underruns, 1 stall with 88,960 silent frames (2.02 s), ratio minimum 0.5 (the bound, before
the fade out), nothing dropped.

### Non-goals

PAL, analog pads and DualShock modes, rumble, a second pad, the memory-card library (its own `VSync(-1)` time-outs), the real pad protocol and its timing (the HLE is at the Psy-Q API, D8), pacing to real time, the idle hook that ends the main loop's spin on `Frame_vsync_count` (task 12), and a Redux probe
of the original library (the list in "Assumptions" says what it would settle).
