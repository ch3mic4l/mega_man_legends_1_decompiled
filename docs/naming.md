# Naming

Conventions are in `CLAUDE.md` ("Conventions → Names"); this file says where names live, how a rename flows through the
repo, and records the source of every name. No name goes into the symbol files without a row here.

## Rules
- **A name needs a source.** Either an attested Capcom name (cite the TCRF page or excerpt in the table: a fact, never pasted
  text; `docs/legal.md`) or `behaviour: <one line>` from reading our own C or asm. A wrong name is worse than none: when the
  one line is not honest, keep `func_` / `D_`.
- Capcom style `Subsys_verb_noun` for functions (`Cd_` for the CD loader), `Subsys_noun` for data. A name that only spells a
  code the code uses (`Cd_enqueue_4`) is allowed while the meaning is open; rename it when the meaning is known and say so in
  the row.
- Only a **plain-C (MATCHING) function** gets a name for now (a FUNCTIONAL one gets a proposed name, "The naming pass" below). An `INCLUDE_ASM` function keeps `func_XXXXXXXX` until it is C
  (see "Renaming an `INCLUDE_ASM` function" below if one has to be named earlier). Data may be named as soon as its meaning is
  certain, without changing its C type or access shape.
- Struct and type work is a separate step; a rename changes no type.

## The naming pass: every finished function (user decision 2026-10-12)
A function is **finished** when it is MATCHING, or FUNCTIONAL with its equivalence test. Each finished function gets, in its own
`[sym]` commit after the conversion commit (one commit may cover the functions of one task in one unit):
- **A comment for humans**, a block above the definition (above the `#ifdef NON_MATCHING` for a FUNCTIONAL one): what the function
  does in plain words, its arguments and return value, the globals and records it reads or changes, and when it runs (its caller,
  the path or state it belongs to) where that is known. Say what is not known rather than guess. It is separate from the codegen
  comments on matching forms and never quotes asm or game bytes (`docs/legal.md`).
  **Short (user decision 2026-10-27):** about 4 lines or fewer: what the function reads, writes and calls, and when it runs. No
  step-by-step narration of a state machine or a formula (long summaries were wrong about 1 in 5 times as first written: scope, order,
  values, signedness). A case or state that needs saying gets one line naming its condition; masks as masks (`mask 0x08`), not bit
  numbers. Existing long comments stay (they were swept); new work and edits follow this rule.
- **A name**, under the rules above: only when the one-line behaviour is honest, otherwise `func_` stays and the comment says why.
  A MATCHING function is renamed now ("Renaming a symbol" below, all four steps: the PC harness keys on the name too). A
  FUNCTIONAL function is not renamed yet (its `INCLUDE_ASM` side and its PC test harness would both move): the comment and a row
  here give the **proposed** name (`proposed` in the Source column), and the rename happens when it matches.
- **Readable variables** (user decision 2026-10-12: every variable named for what it does):
  - *Locals and parameters* (`arg0`, `temp_v0`, `var_s0`, `sp10`, m2c's defaults): every one gets a name for its role (`obj`, `count`,
    `i`, `angle_y`, `out_pos`). The names never reach the object code (a `static` local does: it is a symbol, rename it as a global), so this is always possible and needs no table row; `make check`
    proves the bytes did not change. Keep the declaration order and types as they are (those can change the code), avoid shadowing a
    global or another local, and leave the codegen comments in place.
  - *Globals* (`D_800XXXXX`) the function reads or writes: a name when the meaning is certain (the rules above, a table row, "Renaming
    a symbol" with its PC step; the PC side also keys data names in `config/pc_native_data.yaml` and `config/pc_lint_acknowledged.yaml`).
    One that is not certain keeps `D_` and the function's comment says what it holds as far as known.
  - *Struct fields* (`f0C`, `unk_10`) the function uses: a name when the meaning is certain, with a short comment on the field in its
    header giving the evidence (which function reads or writes it and how); every user of the field moves with it in the same commit,
    and `make pc-check` + `make pc-test` prove the PC side (`PS1_LAYOUT` sizes do not change). An unknown field keeps its offset name.
- A family's copies in several overlays share one name (one line in each overlay's symbols file) when their behaviour is the same.
- Haiku swarm workers do not name: a Sonnet pass names their functions.
- The reviewer checks each name and comment against the code.

### The map view (m7-userpath31, 2026-10-13)
The SELECT screen of the play path (main state 7, `func_80016528`) shows the stage map: step 0 centres the view, step 1 runs the per-frame step. The name rests on the code: the function is gated by bit 1 of
`D_80098004` (the bit `Map_stage_marker_draw` draws the stage marker for), it takes the map's width and height in cells from the stage table row (`D_8008D19C` rows, +2 / +3, the same row
`func_8005DCDC` uses to mark visited cells in a bitmap), and it pans by the D-pad within +-0x20 pixels. Two halfwords named with it; `D_80098004`, `D_80098034` (the scale, also read by `func_8005E144`) and
`D_80098794` (the row index) have other users and keep their names.

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x8003CB20` | `Actor_action_stand` | func | m7-namesmain1 r1: behaviour: the standing action of an actor record: on entry clears the speeds +0x44 / +0x48 and starts animation 0 (standing; the 0x40 / 0x60 picks when +0x174 & 0xC0 or +0x177 is set), afterwards clears the turn +0xB4. |
| `main 0x80045038` | `StgFx_countdown_free` | func | m7-namesmain1 r1: behaviour: an effect-record state handler: counts +0xB down and at 0 clears the kind byte and frees the record (func_80031988). |
| `main 0x80045918` | `StgFx_countdown_skip` | func | m7-namesmain1 r1: behaviour: an effect-record state handler: counts +0xB down and at 0 moves the state byte +8 on by 2. |
| `main 0x8004594C` | `StgFx_countdown_next` | func | m7-namesmain1 r1: behaviour: an effect-record state handler: counts +0xB down and at 0 moves the state byte +8 on by 1. |
| `main 0x80061304` | `Player_order_swap` | func | m7-namesmain1 r1: behaviour: swaps two bytes of the player record's order list at +0x454 (the bubble sort func_80061224 and its three key variants call it). |
| `main 0x8003D960` | `Actor_action_side_step` (was `func_8003D960`) | func | m7-callmap1 r1: behaviour: the side-step action of an actor record (Actor_action_step's table). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 18 calls in 9 legs, all Clozer / Main Gate boss legs, first `seg_ch9_clozer_mb_dodge_phase1` (the route that dodges), only caller Actor_action_step |
| `main 0x8004602C` | `Stage_pickup_update` (was `func_8004602C`) | func | m7-callmap1 r1: behaviour: the dispatcher of the pick-up drop records (state byte +8, eight handlers) that also draws the drop's spinning quad. The pick-up test Stage_effect_pickup_test (Game_zenny_add for kind 0) closes its movers. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 911,611 calls in 141 legs from `tutorial-question` (the first Reaverbot fights), caller the effect-record loop func_800173B4 |
| `main 0x800461A4` | `Stage_pickup_start` (was `func_800461A4`) | func | m7-callmap1 r1: behaviour: state 0 of a drop record (bank entry, effect 0x9B, the turn arm, the pick-up test). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 4,335 records started, only caller Stage_pickup_update |
| `main 0x8004622C` | `Stage_pickup_move` (was `func_8004622C`) | func | m7-callmap1 r1: behaviour: the drop record's flight (speeds, gravity, collision move, pick-up test). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): only caller Stage_pickup_update |
| `main 0x80046438` | `Stage_pickup_wait` (was `func_80046438`) | func | m7-callmap1 r1: behaviour: the drop lying on the floor: counts down (restart 0x1E + rand & 7), then the next state. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): only caller Stage_pickup_update |
| `main 0x800465C8` | `Stage_pickup_blink` (was `func_800465C8`) | func | m7-callmap1 r1: behaviour: the twin of Stage_pickup_wait that flips the visible bit each step (the drop blinks) before the record is freed. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): only caller Stage_pickup_update |
| `main 0x8004674C` | `Stage_pickup_free` (was `func_8004674C`) | func | m7-callmap1 r1: behaviour: frees the drop record (state 4, after the blink). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 3,942 frees |
| `main 0x8004676C` | `Stage_pickup_take_hop` (was `func_8004676C`) | func | m7-callmap1 r1: behaviour: state 5 (Stage_effect_pickup_test sets it when the player takes the drop): hop speed -0x28, gravity 5. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 318 calls, the same count as Stage_pickup_take_end (of 4,335 started, 3,942 end in Stage_pickup_free and 318 in Stage_pickup_take_end; the other 75 are not accounted for by these two handlers: still alive at a leg's end, or cleared by another teardown of the 0x48-byte pool, game_8002D004.c; m7-callmap1fix) |
| `main 0x8004678C` | `Stage_pickup_take_rise` (was `func_8004678C`) | func | m7-callmap1 r1: behaviour: the taken drop rising and turning until it falls back. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 2,544 calls, only caller Stage_pickup_update |
| `main 0x80046848` | `Stage_pickup_take_end` (was `func_80046848`) | func | m7-callmap1 r1: behaviour: effect 0x9D / 0x9E at the taken drop and frees it. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): 318 calls |
| `main 0x80046890` | `Stage_pickup_tumble` (was `func_80046890`) | func | m7-callmap1 r1: behaviour: the random-turn matrix of a drop with byte +3 set (the second spray of func_80046B34). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): callers Stage_pickup_move, Stage_pickup_start |
| `main 0x800469A4` | `Stage_pickup_spin` (was `func_800469A4`) | func | m7-callmap1 r1: behaviour: the matrix of a drop with byte +3 zero: scale, turned about Y, the angle growing by 0x100 each frame. call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): callers Stage_pickup_wait, _move, _blink, _start (3,826; the first call's) |
| `main 0x800600CC` | `Start_buster_screen_step` (was `func_800600CC`) | func | m7-callmap1 r1: behaviour: the START-screen step whose bars (Start_buster_bars_draw) are the sums of the equipped buster parts' levels (Player_work +0x450, the parts table rows, tools/pc/story_card.py). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): only caller the START step dispatcher func_8005EC34, Game_work state 4, first `card-road-stage10`, 12 legs |
| `main 0x800605DC` | `Start_buster_bars_draw` (was `func_800605DC`) | func | m7-callmap1 r1: behaviour: sums the equipped parts (Start_buster_bars_sum) and blends and draws the bars (Start_buster_bars_blend). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): only caller Start_buster_screen_step |
| `main 0x800602A4` | `Start_buster_bars_blend` (was `func_800602A4`) | func | m7-callmap1 r1: behaviour: steps the five bar pairs toward their targets and draws each bar (func_80061A2C, 52,304 calls). call map m7-callmap1 (`release_check.py --farm --callmap`, 374/374 PASS, `callmap.py evidence`): only caller Start_buster_bars_draw |
| `main 0x80060E64` | `Start_cancel_check` | func | m7-namesmain1 r1: behaviour: on the pad mask 0x1008 plays the cancel cue 0x83, closes the message windows and screen effects, queues CD command 0x16 and answers 1 (START-screen sub-steps that wait for an answer). |
| `main 0x80060EC0` | `Start_choice_cycle` | func | m7-namesmain1 r1: behaviour: on the pad mask 0x400 / 0x800 plays the cue 0x82, closes the windows and steps the START screen's choice (byte 0 of the state word) down or up through 2..6, restarting the sub-step. |
| `main 0x80062490` | `Player_resume_sounds` | func | naming-log, m7-namesmain1fix2 |
| `main 0x8004441C` | `Stage_fade_step` (proposed) | func | m7-namesmain1 r1: FUNCTIONAL; the per-frame step of the stage fade-effect record (grey level from the counters f44 / f3E). |
| `main 0x8003BE6C` | `Actor_stage_reset` | func | m7-namesmain1 r1: behaviour: resets an actor record for a new stage (row D_800C1B64 of the pad-mask table, defaults or the saved state). [log](naming-log.md#m7-namesmain1-r1) |
| `main 0x8003BE40` | `Player_stage_reset` | func | m7-namesmain1 r1: behaviour: Actor_stage_reset on the player work D_800B51B0. |
| `main 0x8003C2D8` | `Player_records_update` | func | m7-namesmain1 r1: behaviour: the per-frame update of the two player records (Player_work, 0x5F4 apart) that are live. |
| `main 0x8003C88C` | `Actor_action_step` | func | m7-namesmain1 r1: behaviour: runs the action handlers D_80089FF8[+9] and D_80089FA4[+9] of an actor record each frame, around its collision update. |
| `main 0x8003CD4C` | `Actor_action_turn_in_place` | func | m7-namesmain1 r1: behaviour: entry 2 of the action table D_80089FA4, the turn-in-place state machine. |
| `main 0x8003D124` | `Actor_turn_by_buttons` | func | m7-namesmain1 r1: behaviour: sets the side speed +0x48 and the turn +0xB4 from the held buttons against a mask row, then moves the record. |
| `main 0x8003E068` | `Actor_stick_step` | func | m7-namesmain1 r1: behaviour: one direction-pad (stick-word) step: forward / side speeds, turn, move, fall start when off the ground. |
| `main 0x8003EE68` | `Actor_fall_start` | func | m7-namesmain1 r1: behaviour: puts the record into the fall (mode 7, phase 4, animation 0x12). |
| `main 0x8003F7F0` | `Actor_action_choose_standing` | func | m7-namesmain1 r1: behaviour: the action chooser that runs while the record stands. |
| `main 0x80041A44` | `Actor_hit_reaction_start` | func | m7-namesmain1 r1: behaviour: selects and starts the hit-reaction mode (called by the damage code). |
| `main 0x80041AB0` | `Actor_state_save` | func | m7-namesmain1 r1: behaviour: copies the record's position, pose and mode fields to their saved copies. |
| `main 0x80041DDC` | `Actor_anim_request` | func | m7-namesmain1 r1: behaviour: stores the wanted animation (fAC) and phase (fA4) unless it is already the one started (fAD); Actor_anim_select starts it. |
| `main 0x80041E90` | `Actor_move_local` | func | m7-namesmain1 r1: behaviour: moves the record by an offset turned by its angle +0x56 less the turn offset +0x116 (func_8002FEA4). |
| `main 0x80041F54` | `Actor_aim_pitch_step` | func | m7-namesmain1 r1: behaviour: steps the aim pitch +0x108 by one button with the speed +0x10C (the pitch func_8003EEC0 passes on). |
| `main 0x80042154` | `Actor_turn_accel` | func | m7-namesmain1 r1: behaviour: grows or shrinks the turn +0xB4 by a step within a limit and adds it to the angle +0x56. |
| `main 0x800423A0` | `Actor_action_flags_reset` | func | m7-namesmain1 r1: behaviour: clears the action flags +0x174/+0x177/bit 0 of +0x175 and saves the wanted animation and phase. |
| `main 0x800425FC` | `Actor_pad_masks_load` | func | m7-namesmain1 r1: behaviour: loads a row of the pad-mask table D_8008A04C into the record's mask words (+0x124) and derives the combined masks. |
| `main 0x80042094` | `Actor_aim_turn_step` (proposed) | func | m7-namesmain1 r1: FUNCTIONAL; the R2 (aim) turn step by the left / right button pairs. |
| `0x8003C4EC` | `Actor_frame_update` | func | behaviour: Player_records_update calls it for both live players; checks floor and movement and runs Actor_pose_build. |
| `main 0x80042314` | `Actor_work_clear` (proposed) | func | m7-namesmain1 r1: clears the record's work fields; not renamed: a consumer in lane3's game_800485E4.c. |
| `0x8005DE28` | `Map_stage_marker_draw` | func | behaviour: uses the cursor and stage origin to draw the marker and frame. MATCHING. [m7-retry36b r1](naming-log.md#m7-retry36b-r1) |
| `0x8005DF3C` | `Map_view_reset` | func | behaviour: clears the two pan halfwords; step 0 of main state 7 calls it |
| `0x8005DF4C` | `Map_view_update` | func | behaviour: main state 7 step 1, every frame while `D_80098004` has bit 1: D-pad pans `Map_pan_x` / `Map_pan_y` by 2, clamps them to +-0x20, sets the scale `D_80098034` = 6, draws the map's rectangle (the map size in cells times 6, centred plus the pan) through `func_8005E144` and `func_8005EAA8`. MATCHING |
| `0x800986F8` | `Map_pan_x` | data | behaviour: halfword, only users are the two functions above |
| `0x800986FC` | `Map_pan_y` | data | behaviour: halfword, as `Map_pan_x` |
| `0x8005EAA8` | `Map_backdrop_draw` | func | behaviour: `Map_view_update` calls it for the map screen's backdrop: two Gouraud quads (code 0x38) covering the 320 x 240 screen in two bands (y 0..120, 120..240), linked into the display buffer's ordering table. MATCHING (the permuter found the order of the code byte's OR) |
| `0x8009806C` | `Map_backdrop_colors` | data | behaviour: two rows of four words, the corner colours of the bands; the asm reads each of the four words through its own symbol (`D_8009806C`, `D_80098070`, `D_80098074`, `D_80098078`: one array of two rows) |

### The screen effects (m7-userpath31, 2026-10-13)
The START screen's first step (main state 4, step 2, `func_8005EC80`) starts an effect through the record writer, and `func_80064060` steps the four 12-byte records every frame by the handler `D_8008DD64[kind]`
(its own comment). The names say what the code does with them: the writer fills a record from a preset row (`D_8008ECDC`, 8 bytes a row) and marks it active and, for a non-negative argument, started.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80063FC0` | `Screen_fx_start` | func | behaviour: fills slot `slot` of `Screen_fx_slot` from preset row `arg & 0xFF` and sets its mode byte from `arg >> 16`; with `arg >= 0` marks it started and calls `func_8002EE90(0x3FF, 1)`. MATCHING. The caller `func_8005EC80` passes (0, 0x20006) |
| `0x800C3528` | `Screen_fx_slot` | data | behaviour: the four records `func_80063EF0` clears, `func_80063F28` ends and `func_80064060` steps (`KindRec` there: active byte +0, kind +2) |

### The START screen's strip and the message window's commands (m7-userpath32, 2026-10-13)
FUNCTIONAL functions keep their `func_` names (the `INCLUDE_ASM` side and the test harness would both move); the proposed names are in the function comments. The names say what the code does.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80061E0C` | `Status_strip_draw` | func (proposed) | behaviour: the START screen's strip: a draw-mode packet, one 8 x 8 sprite per 16 of the gauge `D_800B5260` (full / part-filled / empty texture by `D_800B521E`), then three numbers by `func_80062028` (the Zenny `D_800C1B2C`, the hours and the minutes of the play time `D_800C1B1C`), linked into the display buffer's ordering table. FUNCTIONAL, `src/pc/functest/func_80061E0C.c` |
| `0x80062028` | `Number_draw` | func (proposed) | behaviour: `(flags & 0xFF)` digit sprites from the right, bit 0x100 leaves the leading zeros out (0x200 the units digit of a zero too); returns the address after the last primitive. FUNCTIONAL, `src/pc/functest/func_80062028.c` |
| `0x80062118` | `Status_pair_draw` | func (proposed) | behaviour: the START screen's helper called with byte 5 of the step record: draws a framed pair of numbers (the cell halfword at `D_800B56AA + n*8` and `func_80037604(&D_800B51B0, n)`, via `func_8006227C`) as a primitive chain from the scratchpad pointer +0x70 and links it into the display buffer; nothing when the second value is 0x7FFF or more. FUNCTIONAL, `src/pc/functest/func_80062118.c` |
| `0x8005B85C` | `Moji_frame_step` | func (proposed) | behaviour: the message window's frame command: state 0 reads the half-size from the text, sets the four corners around the origin (`quad`) and marks `D_80098A58`; state 2 sets 0x10000000 and clears 0x06000000 in the flags. FUNCTIONAL, `src/pc/functest/func_8005B85C.c` |
| `0x800564C8` | `Moji_draw_D6_text_request` (was `func_800564C8`) | func | behaviour (m7-swfix22, MATCHING): MojiDrawFn of opcode 0xD6 (slot 0x8008AE1C: (0x8008AE1C − 0x8008AAC4) / 4 = 0xD6, read from `build/us/main.elf`'s data), the draw-side twin of `Moji_cmd_99_text_request`: starts the text of the slot named by the command's byte 1 with `func_8005382C` (the message data word +0x44 with the entry, else `D_8008CACC[...]`), steps the draw position by 3. Named by the opcode scheme of its twins `Moji_draw_DE_list_text_request` / `Moji_draw_E3_scenario_text_request` (the earlier proposal `Moji_draw_text_request` carried no opcode); renamed with `tools/rename.py` (the functest moved with it). Locals `cmd`, `text`, `entry`, `num` already had role names |
| `0x800640F0` | `Fx_strip_draw` | func (proposed) | behaviour: the effect handler `func_80064060` calls through `D_8008DD64[kind]` for a `Screen_fx_slot` record (the START screen's `Screen_fx_start(0, 0x20006)`): a draw-mode packet (`0xE1000000 \| param`) and one `0x64808080` sprite per kept 16-byte entry of the record's table (modes 1, 2, 3 skip or widen it), linked into the ordering table slot `[0x70 + 4 * mode]`. MATCHING (m7-mainsecond2); the record type is `EffectRec` (`include/gamehelpers.h`) |

### The named-variant stops (m7-userpath35, 2026-10-14)
Four MATCHING stops kept their names (the actor slot of each is not seen); the one FUNCTIONAL stop has a proposed name, in its comment.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8003545C` | `Nearobj_slot_take` | func (proposed) | behaviour: the twin of `Nearobj_mask_clear`: takes the first clear bit among the top 24 of the near-object mask `D_80098798` (bit 31 is slot 0), sets it there and in the word at the row address + 4 (`func_80035724` passes the row of `D_800A2F50`), stores the record's PS1 address in `D_800BE478[slot]` and returns the slot (-1 when full). FUNCTIONAL, `src/pc/functest/func_8003545C.c` |

### The START-screen steps and two actor steps (m7-userpath36, 2026-10-14)
Five MATCHING functions and one FUNCTIONAL (`st00:func_8010324C`) got comments for humans and kept their names: the screens and records they belong to are not identified (the START screen's step routines are reached through the table `D_8008DBB0` by the state word `D_800A38F0`, whose byte 1 is the sub-step; the actor and effect records are not seen as a kind). Locals and parameters of the five MATCHING functions had role names in the conversion commits (`state_word`, `flags`, `pad`, `mask`, `pick`, `slot`, `row`, `tbl`, `player`, `rec`, `fx`); `st00:func_8010324C` did not (the first draft of this section said so wrongly) and got them in m7-userpath36 r2: `arg0` -> `rec`, `s` -> `grp` (the group at +0x328), `c` -> `count` (the group counter, signed), `y` -> `y_before` (the height compared with the probe), `hit` / `hit_x` / `hit_z` (the hit mask as probed, reloaded before the x bounce, reloaded before the z bounce; `hit_z` first holds the 0x200 test), `v` / `new_x` (the x bounce: the absolute speed, the speed stored) and `v4` / `v5` -> `abs_z_dn` / `abs_z_up` (the absolute z speed of the 0x400 and the 0x800 arm); no global or field was named: `D_80098A58` (the message window's flags: bit 30 answered, the low byte the answer, bit 27 open) and `D_80098B30` (the pad word of the choices) have many users in the START functions that stay asm.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x800600CC` | same | func | kept: a message step of the START screen (message 0x1D of `START_TEXT`, the effect 0x20007), answer 2 leaves |
| `0x8005ED9C` | same | func | kept: the START screen's choice list (choices 0x40 to 0x43 by the low byte of `D_80098B30`); the items they stand for are not read (`func_8005D9C4`, `func_80037594`, `func_8005EBB4`, `func_8005EBA4` are the actions) |
| `0x8003FFB0` | same | func | kept: the idle check of an actor record whose kind is not seen |
| `0x80045170` | same | func | kept: state 1 of an effect record (`D_8008A288` dispatches the states) whose kind is not seen |
| `0x8010324C` | same (st00) | func | kept (MATCHING since m7-stagebig1): the launch and bounce state handler of an actor slot of the first stage (a comment above the C says what it does); which actor it is, is not seen. Test `src/pc/functest/st00_func_8010324C.c` |

### The next play-path stops (m7-userpath37, 2026-10-14)
One rename, five kept names. The START screen's helpers and the actor slots they belong to are still not identified.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80055C80` | `Moji_cmd_AC_var_set` (was `func_80055C80`) | func | the scheme of the message script engine above (`Moji_cmd_XX_what`, XX the opcode): an entry of the command table `D_8008A91C` at opcode 0xAC (`MojiCmdFn`), which stores the byte after the variable index into the game variable `D_8008D0D4[index]` (a table of byte addresses); renamed with `tools/rename.py` |
| `0x800605DC` | same | func | kept: a START-screen helper that calls `Start_buster_bars_sum` and `func_800602A4(.., 0)`; what the two do is not read |
| `0x80060248` | same | func | kept: a START-screen helper (byte +6 = 3, ten byte copies in the state word's record); the record is not read |
| `0x80103FAC` | same (st00) | func | kept: the turn pick of an actor slot of the first stage (group at +0x328); the actor is not seen |
| `0x80047228` | same | func | kept: the row-list lookup by animation class that hands a row to `func_80046B34`; what the rows are is not read |
| `0x80060618` | same | func (FUNCTIONAL) | kept: the START-DOWN step (7 sub-steps), the screen is not identified; test `src/pc/functest/func_80060618.c` |

Locals and parameters of the functions finished in m7-userpath37 (the r2 naming pass; no function, global or field name changed, MATCH kept, `make check` identical):
`st00:func_80103FAC` `arg0` -> `rec` (the actor record, as in `func_8010324C`); `func_80047228` `arg` -> `row_index` (the row of the 16-byte list), `r` -> `bytes` (the record as bytes), `off` -> `entry_off`
(offset of the table entry), `row` -> `rows` (the list the entry points at); `Start_buster_bars_begin_blend` `s` -> `rec` (the state word's record as bytes); `func_80060618` `v` -> `choice` (the choice byte
`D_80098B2D`, whose copy `flags` the permuter's form shares) and `sel` -> `list_pos` (the list position, state byte +5). `tab` in `func_80047228` keeps its name (the table word, then the row's address:
the artificial reuse is the matching form) and `state_word` / `player` / `slot` / `ans` / `pad` were already role names.

### The next START-screen and play-path stops (m7-userpath38, 2026-10-15)
One rename, five kept names (the START screen's helpers and the stage effect it sprays are still not identified).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80058DB4` | `Moji_cmd_DF_answer_list_clear` (was `func_80058DB4`) | func | the scheme of the message script engine (`Moji_cmd_XX_what`, XX the opcode): an entry of the command table `D_8008A91C` at opcode 0xDF (`MojiCmdFn`) that fills the cursor menu's answer list `D_800BE2F8` (read by `Moji_cmd_C9_call_by_answer` and its draw twin, and by the menu command that sets bit 30 of `D_80098A58`) with 0xFF = no answer and clears `D_8009899C`; renamed with `tools/rename.py` |
| `0x8006147C` | same | func | kept: the L2+START step of the START screen (hands each player's entry byte to `func_80061640` / `func_80061740`); the screen is not identified |
| `0x80060EC0` | same | func | kept: the START screen's pad step (the choice up or down, 2..6); the screen is not identified |
| `0x80061840` | `Start_load_bar_targets` (applied in m7-mainname3 r1) | func | Behaviour (m7-mainname1 r1). The START-DOWN handler calls it before Start_buster_bars_blend in mode 1. The table gives five widths and empty flags; their individual meanings remain unresolved. |
| `0x800602A4` | same | func | kept: blends the five cell pairs and draws them (`func_80061A2C` / `func_80061C50`); the screen is not identified |
| `0x80046B34` | same (proposed `Stage_effect_spray`, in its comment) | func (FUNCTIONAL) | kept: sprays two bursts of 0x48-byte records around a position; which effect (sparks, debris) is not seen. Test `src/pc/functest/func_80046B34.c` |

Locals and parameters (the naming pass, MATCH kept, `make check` identical): `Moji_cmd_DF_answer_list_clear` `none` -> `no_answer`, `q` -> `entry`; `Start_buster_bars_sum` `n` -> `player_no`, `sel` -> `entry` (the player's picked entry byte, 0 = none); `func_80061840` `kind` -> `row_sel` (the pointer into `D_8008DB08`), `row` -> `picks` (the per-slot pick bytes); `func_800602A4` `arg1` -> `mode` (0 draws eight cells, else five); `func_80046B34` `arg1` -> `spec` (counts and rows packed in a word), `count2` -> `count_b`, `row` / `row2` -> `types_a` / `types_b`. `tbl`, `row_off`, `last`, `count`, `step`, `angle`, `rec` and `type` were already role names; `row_off`, `last`, `no_answer` and `entry` are the artificial matching forms and carry a codegen comment in the source (userpath38 r2).

### The next START-screen and play-path stops (m7-userpath39, 2026-10-15)
This pass kept six address names. The later m7-mainname3 pass verified parser opcodes 0xDD and 0xD7 for two of these commands and renamed them.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8004602C` | same | func | kept: the dispatcher of one stage effect record kind (the comment says what it does; which effect is not seen) |
| `0x80061C50` | same | func (FUNCTIONAL) | kept: the START-DOWN step's cell draw; test `src/pc/functest/func_80061C50.c` |
| `0x80061A2C` | same | func (FUNCTIONAL) | kept: the L2+START step's cell draw; test `src/pc/functest/func_80061A2C.c` |
| `0x80058EA0` | same | func (FUNCTIONAL) | kept: a message command (`MojiCmdFn`) that sets flags 0x402800 and clears the window's bit of the pad word; test `src/pc/functest/func_80058EA0.c` |
| `0x80058788` | same | func (FUNCTIONAL) | kept: its sibling with the flags 0x400800 and no byte store; test `src/pc/functest/func_80058788.c` |
| `0x8001DA8C` | same | func | Proposed `Sce_flag_set` (m7-retry45o). Sets the scene flag, records flags 0x500..0x51F in the slot list, and applies dependent flag changes. The shared rename is deferred with the test and clear siblings (see 0x8001DCD0). Proposed locals are `flag_id`, `slot`, `flag_bits`, `mode_count`, `flag_byte` and `high_bit`. The FAKEMATCH body keeps the promoted spellings. |
| `0x8001DCD0` | same | func | kept for now (m7-swfix21, MATCHING): clears scene flag `arg0` (bit `0x80 >> (n & 7)` of `Sce_flag[n >> 3]`) and, for 0x500..0x51F, removes its entry from the lists `D_800B5604` / `D_800B5600`. Proposed `Sce_flag_clear`, to go in one `[sym]` commit with its siblings `func_8001DA58` (test; TCRF's `Sce_flag_test`?) and `func_8001DA8C` (set): `tools/rename.py` for this one alone touched 95 files, most of them overlays other lanes work in, so it waits for the orchestrator. Its locals are already named (`flag`, `i`) |
| `0x800594CC` | same | func | kept: a message command that calls the text a list answer picks (`D_8008CCA4`); the opcode is not read |

Parameters and locals (MATCH kept, `make check` identical): `func_80061A2C` / `func_80061C50` `value` -> `width` (the quad's width; the sprite tests it against 0x58 / 0x28 / 0x46). Types of the two draws: `Ft4H` / `SprtW` (a POLY_FT4 with the texture coordinates as halfwords, a SPRT with the texture word and size as words), local to `src/main/game_8005ECE0.c`.

### The save screen's real caller path (m7-card-t9p, 2026-10-12)
The SUPPORT screen (main state 5) and the loading task's steps it needs on the PC. MATCHING functions are renamed; FUNCTIONAL ones carry a proposed name in their comment and
get it when they match (the three `proposed` rows). No global or field was named: `D_80098A69` / `D_80098A6A` / `D_80098A6B` (phase, step, sub-step) are also the fade effect's bytes
(`func_80017C30`), so their meaning is not certain; the flag words `D_80098788`, `D_80098810`, `D_80098A72` have many users in the overlays.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80016160` | `Support_screen_state` | func | behaviour: main state 5 (`D_80082114[5]`; `func_800158F0` maps the request byte `Game_work+0x81 == 1` to it): loads the SUPPORT overlay (file 0xCE or 0xCF by stage), starts it (`Support_init`), runs its per-frame step until it answers with a destination, then returns to state 3. The stage objects that write the request byte are nine overlay functions (`docs/pc-card-t9.md` T9p) |
| `0x801D8130` | `Support_init` | func | behaviour: the SUPPORT overlay's first entry (main calls it once): clears the overlay's 4 KB work area and the 0xA4-byte state block at `D_801DC208` through `func_800177CC` |
| `0x800181D4` | `Load_screen_begin_step` | func | behaviour: entry 7 of the loading task's step table: after the frame's buffer byte turns non-zero it clears the two display records' offsets and flags, sets three busy flags and builds the loading screen's primitives (`func_800196A0`); sub-state 1 advances the step. Same code as entry 0, `Load_screen_begin_step0` (was `func_800180D4`, named in m7-swfix18 when it matched) |
| `0x80019210` | `Load_screen_bands_close` (was `Load_screen_bands_close`) | func | behaviour: entry 5 of the loading task step table D_800821BC. Two Gouraud bands close in three rows per frame over 60 frames, then the step enables the fade overlay and advances. FAKEMATCH in m7-mainfresh2; fixture `src/pc/functest/Load_screen_bands_close.c` |
| `0x800194C4` | `Load_screen_step_grey_overlay` | func | Behaviour (m7-mainname1 r1). Slot 6 of `D_800821BC` via `Load_screen_task`. Builds two full-screen grey tiles, submits the current display buffer pair and advances the loading step when the timer expires. |
| `0x8001840C` | `Load_screen_end_step` | func (proposed) | behaviour: entry 8, the last step: waits for the buffer byte, resets the two display records' offsets and clip flags, clears the busy flags and ends the loading task (`func_80012ECC`). FUNCTIONAL, `src/pc/functest/func_8001840C.c` |
| `0x8003A538` | `Light_stage_models` | func (applied in m7-mainname3 r1, see Names) | Behaviour (m7-mainname1 r1). Stage_idx_hed_init resets lighting. Walks six tagged headers per STAGE_HED block and passes their eight-byte items to func_8003A918. The previous pass deferred it for an overlap in this unit. |
| `0x8003A744` | `Light_fixed_models` | func (applied in m7-mainname3 r1, see Names) | Behaviour (m7-mainname1 r1). Support_screen_state invokes the walk of six tagged headers at DRAW_LIST_FIRST after GTE lighting is loaded. The previous pass deferred it for an overlap in this unit. |

### The card screens' route through the SUPPORT overlay (m7-card-t9q, 2026-10-12)
The six stops of the `--support-at` path in the SUPPORT overlay (`docs/pc-card-t9.md` T9q). Two MATCHING functions are renamed; `func_801D85D4`, `func_801D82DC` stay `func_` (the entry of
the tables or the step of the screen they are is not identified); the two FUNCTIONAL ones carry no name yet (`func_801D8490` a proposed one). No global was named: the buffers at `0x801EE000` /
`0x801EE800` are called "command buffers" in comments only (their words 0x112003 / 0x52003 look like commands, but no reader of them was traced), and the constants `SUPPORT_CMD_A`, `SUPPORT_CMD_B`,
`SUPPORT_TEXT` in `include/memmap.h` are tentative.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8594` | `Support_call_handler_a` | func | behaviour: calls the handler the table `D_801DC19C` gives for the low byte of `D_801EE008` (the first buffer's +8) with the buffer's address; the first of the four routines of `func_801D8490` |
| `0x801D86C4` | `Support_call_handler_b` | func | behaviour: the same for the second buffer (`D_801DC1A8`, `D_801EE808`, `0x801EE800`) |
| `0x801D8490` | `Support_draw_frame` | func (proposed) | behaviour: runs the four routines (the two above, `func_801D8524`, `Support_draw_models`), then links the big ordering table of the current buffer (scratchpad byte 0) into entry 4 of the display buffer's table. MATCHING (m7-exclretry1), test `src/pc/functest/support_func_801D8490.c` |

### The SUPPORT screen's steps and the scene view (m7-card-t9r, 2026-10-13)
`main:func_80023728` (MATCHING, renamed `Scene_view_draw`, name source: behaviour) takes the camera focus, distance, yaw and pitch (parameters renamed `focus`, `dist`, `yaw`, `pitch` after the roles
`func_80037FB4` gives them; locals `words`, `block`, `pos`). The SUPPORT overlay's live camera words are `D_801DC214` (the focus: four words), `D_801DC224` (distance), `D_801DC228` (yaw), `D_801DC22C`
(pitch), interpolated between `D_801DC230..` / `D_801DC240..` and the live words by `func_801D8B68` over `D_801DC212` frames (comment names only; no global renamed, the roles are read from the two callers).
`support:func_801D8824` (FUNCTIONAL, 832 B) gets the proposed name `Support_roll_talk_step` (its steps: the camera move, the text start and wait, four asm step routines, the draw).
`support:func_801DB8F8` (FUNCTIONAL, 744 B, m7-card-t9s) gets the proposed name `Support_data_talk_step` (the same steps as Roll's, for "Talk to Data": text entry 0x8F, then the menu "Energy Charge / Save / Tell me... / Nothing"; its choice "Save" goes to `func_801DBBE0`, the card screens).
`func_801D8564` (MATCHING, 0x801D8564) is named `Support_draw_models` (behaviour: it hands `func_80028F90`, a jointed model record drawer, the two command buffers, so the buffers are model records; t9r r2). The Moji handlers T9r and T9s converted take the names2 scheme by their index in the command table (0x8008AB2C) and the draw table (0x8008ACD4; the opcodes are decoded from `asm/us/main/data/data.data.s`); their parameters are `slot` and their locals `script`, `entry`, `text_pos`, `text_base`, `parse_pos`, `other_flags`, `random_value` (t9r r2, `[sym]` commits).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80023728` | `Scene_view_draw` | func | behaviour: aims the scene camera (focus, distance, yaw, pitch) and runs the scene's model block. MATCHING (functest dropped) |
| `0x801D8824` | `Support_roll_talk_step` (was `func_801D8824`) | func | measured: the "Talk to Roll" branch of the support car menu (the camera moves to Roll, her text starts at `SUPPORT_TEXT` entry 5, the menu returns when it ends: `pc_game --support-at` screenshots, docs/pc-card-t9.md T9r). MATCHING since m7-swfix15, renamed in m7-swfix16; test `src/pc/functest/support_Support_roll_talk_step.c` |
| `0x801DB8F8` | `Support_data_talk_step` (was `func_801DB8F8`) | func | measured: the "Talk to Data" branch of the support car menu (the camera moves to Data, his menu "Energy Charge / Save / Tell me... / Nothing" shows, "Save" opens the card screens: `pc_game --support-at` screenshots, docs/pc-card-t9.md T9s). MATCHING since m7-swfix15, renamed in m7-swfix16; test `src/pc/functest/support_Support_data_talk_step.c` |
| `0x801D8564` | `Support_draw_models` | func | behaviour: MATCHING; hands `func_80028F90` (a jointed model record drawer) each of the two command buffers (`SUPPORT_CMD_A`, `SUPPORT_CMD_B`) |
| `0x80054804` | `Moji_cmd_8D_wait_window` | func | behaviour: MojiCmdFn of opcode 0x8D (command table index 9): sets flag 0x10000000 on its own slot and waits (returns 0) while the slot the next byte names has bit 31 set and 0x20000 clear; else parse position +2 |
| `0x80054874` | `Moji_cmd_8E_sound_request` | func | behaviour: MojiCmdFn of opcode 0x8E: requests the sound whose id is the halfword after the opcode (`func_8001A008`); parse position +3 |
| `0x80054A84` | `Moji_cmd_91_return` | func | behaviour: MojiCmdFn of opcode 0x91: pops the parse position that `Moji_cmd_D0_call` saved on the slot's second stack (index +0xC0); the draw twin is `Moji_draw_91_return` |
| `0x800553F0` | `Moji_cmd_9B_sce_flag_clear` | func | behaviour: MojiCmdFn of opcode 0x9B: clears the scene flag whose number is the halfword after the opcode (`func_8001DCD0`), the counterpart of `Moji_cmd_9A_sce_flag_set`; parse position +3 |
| `0x80055A78` | `Moji_cmd_A6_stage_jump` | func | behaviour: MojiCmdFn of opcode 0xA6: [cmd, stage, sub, entry, other]: when `Game_stage` and its sub-number are the named ones the entry is the byte at +3, else +4; 0xFF steps +5, else jumps through the halfword offset table at the window's text start |
| `0x80057408` | `Moji_cmd_BF_jump` | func | behaviour: MojiCmdFn of opcodes 0xBF and 0xD5: jump to the entry named at +2 (0xD5: a random one of the n entries at +2..); 0xFF steps past the operands |
| `0x80057AD0` | `Moji_cmd_D0_call` | func | behaviour: MojiCmdFn of opcode 0xD0: pushes the parse position + 2 on the slot's second stack (index +0xC0) and jumps to entry n of `D_8008CBA4` |
| `0x80057B24` | `Moji_draw_D0_call` | func | behaviour: MojiDrawFn of opcode 0xD0: the draw-side twin: pushes the draw position + 2 on the slot's stack (index +0xBE) and jumps to entry n of `D_8008CBA4` |


### The SUPPORT screen's Roll and Data branches, second part (m7-card-t9t, 2026-10-13)
All four on-screen facts are from the PC build (`pc_game --support-at`, docs/pc-card-t9.md T9t).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8DC0` | `Support_roll_menu_talk` | func (support) | behaviour: step 4 of `func_801D8824`; the first press on Roll's menu (cursor on "Talk") lands here and her talk text (entry 10) runs; then the state block gets the word 0x203 (back to her menu). MATCHING |
| `0x80056280` | `Moji_cmd_B5_jump_2cond` | func | behaviour: MojiCmdFn of opcode 0xB5 (index 0x31 of the command table): the entry byte at +1..+4 by the pair of conditions `func_8005DA1C(0)`, `func_8005DAEC(0)`; the jump of `Moji_cmd_BF_jump`'s kind. MATCHING |
| `0x8005619C` | `Moji_cmd_B2_wait_life_charge` | func | behaviour: MojiCmdFn of opcode 0xB2: waits (returns 0) until `Player_life_charge(1)` says full, then steps past the opcode; on screen it is Data's "Energy Charge" ("Life Gauge fully charged." follows). MATCHING |
| `0x8005DA78` | `Player_life_charge` | func | behaviour + data: the halfword at Player_work + 0x6E (`D_800B521E`, checked for nonnegative life by `func_8001DDE4` before starting a scene) climbs by 2 a call to the one at +0xB0 (`PL_WORK.fB0`, `D_800B5260`), 1 when full; with no argument it only compares. MATCHING |

`func_8005DA1C` (`D_800BBD87`, the cursor state of `func_8005D528`) and `func_8005DAEC` (the player slot's halfword at +0x4FA charged by 0x10) keep their names: what they mean for the player is not settled (their comments say what they do). `func_80037604` now returns `s32` like its siblings (`actorhelpers.h`), and `Player_row_offset` (header inline) is the 8-byte stride of the per-player words.

### The SUPPORT screen's "Leave" and Roll's menu choices (m7-card-t9u, 2026-10-13)
All on-screen facts are from the PC build (`pc_game --support-at`, docs/pc-card-t9.md T9u).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8390` | `Support_leave` | func (support) | behaviour: the car menu's "Leave" (third entry); starts a text script (entry 0x1C, no window on screen: the screen fades to black), waits for it, then sets the screen's result halfword `D_801DC210` to 1 (what `func_801D816C` returns); the stage is drawn again right after. MATCHING |
| `0x801D8E84` | `Support_roll_weapons_menu` | func (support) | behaviour: step 5 of `func_801D8824`, Roll's "Special Weapons" (its sub-menu "Change Weapon / Enhance Weapon / Never Mind" is the second text, slot 1, entry 0x10); sub-steps 2 and 3 run `func_801D8F68` and `func_801DAB58`. MATCHING |
| `0x801DB1E0` | `Support_roll_item_menu` | func (support) | behaviour: step 6 of `func_801D8824`, Roll's "Item Development" ("OK, I'll take a look, all right?" with "OK / Never Mind"); sub-step 2 runs `func_801DB2AC`. MATCHING |
| `0x801DB5B8` | `Support_roll_car_menu` | func (support) | behaviour: step 7 of `func_801D8824`, Roll's "Support Car" (the answer picks the next stage and entry point: Game_stage's low byte, `D_800C1B61`; the list of destinations is built by `Moji_cmd_CA_flag_count_jump`). MATCHING |
| `0x80057C2C` | `Moji_cmd_CA_flag_count_jump` | func | behaviour + table position: MojiCmdFn of opcode 0xCA (index 0x46: 8008AC44 against Moji_cmd_B5_jump_2cond at 8008ABF0 = index 0x31); lists the set flags of the scene-flag byte `D_800BE3DB` (flags 0x318..0x31F) in `D_800BE2F8` (ending in 8) and jumps by their count. MATCHING |
| `0x80057DB8` | `Moji_cmd_CB_answer_via_list` | func | behaviour + table position: MojiCmdFn of opcode 0xCB (index 0x47, the entry after opcode 0xCA at 8008AC44); replaces the low byte of the window flags `D_80098A58` (the cursor menu's choice number) with `D_800BE2F8[choice]`, the list `Moji_cmd_CA_flag_count_jump` builds, and steps the parse position by 1. MATCHING (m7-decomp62) |

`func_801DB2AC` ("OK" of the Item Development choice) keeps its name: what `func_80017C30` and `func_801DB43C` stand for is not settled (its comment says what it does). The scene-flag reading of `D_800BE3DB` is from the address (Sce_flag 0x800BE378 + 0x63 = flags 0x318..0x31F) and from the Support Car step that sets those flags; the on-screen list of destinations was not reached (the run stops at `func_80057D00` next).

### The stage's subdivided tile faces (m7-card-t9v, 2026-10-14)
The stop behind the SUPPORT screen's "Leave" (docs/pc-card-t9.md T9v). FUNCTIONAL, so the `func_` name stays and the proposed name is in the function's comment.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80022A94` | `Tile_grid_draw` | func (proposed) | behaviour: the second half of the stage tile draw `func_8002235C` (its face loop calls it for a face with flags bit 7, after `Tile_faces` left the quad in scratchpad): halves the quad's four corners into five more points (four midpoints and the centre), projects them with two RTPTs, and draws the 3 x 3 grid as four POLY_FT4 and up to four front-facing POLY_FT3 off the write pointer `0x70`, then links the chain behind the ordering-table slot (or head primitive) in `0x178`. Returns the fourth quad's address. FUNCTIONAL, `src/pc/functest/func_80022A94.c` |
| `0x801D8F68` | `Support_roll_change_weapon` (was `func_801D8F68`) | func | behaviour + menu text: sub-step 2 of `Support_roll_weapons_menu` (Roll's "Special Weapons" sub-menu "Change Weapon / Enhance Weapon / Never Mind"; the choice's first entry runs this ten-step state machine: a camera move, a scroll set-up, the text at `SUPPORT_TEXT` entry 0x64 and the weapon list's per-frame routine `func_801D9504`, then the return to the menu word 0x503). FUNCTIONAL (m7-card-t9v), MATCHING since m7-swfix15, renamed in m7-swfix16; its run stops at `func_801D9388` |
| `0x801DAB58` | `Support_roll_enhance_weapon` (was `func_801DAB58`) | func | behaviour + menu text: sub-step 3 of `Support_roll_weapons_menu` ("Enhance Weapon"); thirteen steps (the same camera move and scroll as `Support_roll_change_weapon`, two texts (entries 0x83, 0x82), a list choice, the byte `D_800B56A4[row * 8 + column]` counted up and the cost `D_801DC2A0` taken off, the camera back). FUNCTIONAL (m7-card-t9v), MATCHING since m7-swfix15, renamed in m7-swfix16; its run stops at `func_801D9388` |
| `0x80057D00` | `Moji_cmd_C9_call_by_answer` | func | table position: MojiCmdFn of opcode 0xC9 (index 0x45: the word before `Moji_cmd_CA_flag_count_jump`'s entry at 0x8008AC44, index = opcode - 0x84); the call of `Moji_cmd_D0_call` with the table `D_8008CE10` and the index `D_800BE2F8[n]` (the cursor menu's answer list). MATCHING (m7-card-t9v) |
| `0x80057D60` | `Moji_draw_C9_call_by_answer` | func | table position: MojiDrawFn of opcode 0xC9 (the draw table's entry at 0x8008ADE8, two words after `Moji_draw_C7_call`'s at 0x8008ADE0); the draw-side twin of `Moji_cmd_C9_call_by_answer` (pushes draw + 2 on the stack at index +0xBE, jumps to `D_8008CE10[D_800BE2F8[n]]`). MATCHING (m7-card-t9w) |

`func_801D9388` (MATCHING, m7-card-t9v) keeps its name: the set-up of the weapon list (both weapon steps run it at sub-step 2): it fills forty 0x50-byte records at `SUPPORT_WORK_FIRST` from the tables `D_801DBF48`, `D_801DBF4E` and the scene flags `0x4C0 + D_801DC0AE[i]`, hands each to `func_8002FA10`, and sets `D_801DC268` from `D_801DC0A4` by the player slot; what the records are (sprites of the list's icons are likely) is not seen yet, so no name.

`func_801DB43C` (MATCHING, m7-card-t9v) keeps its name: it scans the records of `D_801DBE90` (up to three scene flags each plus a reward number), clears the flags of every record whose flags are all set, sets the flag `reward + 0x2F4` and plays the sound 0x8A (0x8B when none fired); what the flags and the rewards stand for is not settled, so `func_801DB2AC` ("OK" of Item Development, its only caller) keeps its name too.

`func_8002FA10` (MATCHING, m7-card-t9w) keeps its name: it is `func_8002F9C4`'s sibling, the entry lookup `func_8002FA38` over the table at 0x801F2000 (`ENTRY_TABLE_SUPPORT`, tentative; its caller found so far is the SUPPORT overlay's weapon-list set-up), and what the table's entries are is not identified.

`st05:func_80104774` (MATCHING, m7-card-t9w) keeps its name: handler 4 of the table `D_80130638` (the four slots the title controller sets up), a sixteen-step scripted scene of the player (flags 0x60A..0x60D, the texts 8, 0xB, 0xD and 0x17); which scene of the game that is was not seen on screen, so no name. Locals: `rec` (the handler record, step and countdown), `pl` (the player's record).

`st05:func_8010FE4C` (MATCHING since m7-swfix14; FUNCTIONAL in m7-card-t9w) keeps its name: entry 0 of the step table `D_80131320` (`func_8010FE10` dispatches on the record's byte +8), the first step of a stage object: marks it live, looks its entry up (`func_8002F9C4`), clears its work words and the sub-record at +0x368, moves it to step 1, starts animation 2 and runs one frame (`func_8010FF58`); which object it drives was not seen on screen, so no name. Parameter `obj`, locals `sub` (the sub-record) and `pos` (the position copy the original makes and never reads, kept for the match).

`st05:func_80116A2C` (MATCHING since m7-swfix14; FUNCTIONAL in m7-card-t9x) keeps its name: the second init of a stage object, the one the Leave and Item Development choices of the SUPPORT screen stop at: it is `func_8010FE4C`'s shape with a position (marks the record live, looks its entry up with `func_8002F9C4`, clears the sub-record at +0x348, copies the fixed-point position at +0x1C to the scratch position `D_80137F58` and the 16-bit one at +0x14 into the sub-record, rounds them with `func_8002FFC4` by the heading at +0x56, sets the colour halfwords to 0x80 and +0x78 to `D_80131814`, moves to step 1, starts animation 0 and runs one frame, `func_80116B70`); which object it drives was not seen on screen, so no name. Parameter `obj`, local `sub` (the sub-record; the MATCHING C copies the positions as structs, so the FUNCTIONAL locals `rec`, `w0`..`w3` and `ang` are gone). `D_80137F58` and `D_80131814` keep their names (a scratch position and the address stored at +0x78: their other users were not read).

`support:func_801DA7DC` (FUNCTIONAL, m7-card-t9x) keeps its name: draws one gauge of the weapon list of Roll's "Change Weapon" and "Enhance Weapon" steps (five calls from `func_801D9C74` with `lit` 0 and one with 1 for the highlighted line): an optional box behind the full gauge and two quads, the body and a 2-pixel tip, whose length is the entry-table byte scaled by the scroll counter. A proposed name `Support_draw_gauge` rests on the shape only (the code never says the gauge is a weapon figure and the screen was not read for it), so the `func_` name stays. Parameters `len`, `y_off`, `lit`; locals `width`, `scale`, `quad`, `right`, `buf` (the display buffer), `p`, `x`, `y`, `y2`, `tagw`. The first parameter is `s32`: the original compares the whole register with 0xFF.

`main:func_8005851C` (MATCHING, m7-card-t9x) keeps its name: command 0xD1 of the message windows' command table (entry 8 after `Moji_cmd_C9_call_by_answer`; the SUPPORT weapon menu's Enhance Weapon walk stopped at it): it overwrites the 8 bytes after the command in the message script with one of three 8-byte templates (`D_80097FEC`, `D_80097FE4`, `D_80097FDC`), picked by the bank byte `D_800989D4`, the entry byte and the table `D_8008D8EC`, and steps the parse position by 2. What the templates say as text was not read, so no name (a name like `Moji_cmd_D1_patch_text` would only describe the mechanism). Parameter `slot`, locals `bank`, `entry`, `row`, `pick`, `src`, `i`.

`st05:func_80116DA4` (MATCHING, m7-card-t9x) keeps its name: step handler (steps 0 and 1) of the object `func_80116A2C` initialises: turns a wander angle (the halfword at +0x352) toward the player with `func_80031BEC` and sets the animation byte +0xAC from the text state; which object it is was not seen on screen. Parameter `obj`, locals `sub` (the sub-record at +0x348), `pl` (the player record), `st` (plain `char`, as the permuter found: `s8` or `u8` change the code), `base` (an `int`: an `s16` makes the loads unsigned).

`main:func_8002FF34` (MATCHING, m7-card-t9x) keeps its name: moves the player's saved position (`savedFix`/`savedPos` at +0x428/+0x438) by an offset turned by the heading, the way `func_8002FEA4` moves a record; the stage objects' cut-scene handlers call it. What the saved position is for was not read. Parameters `pl`, `forward`, `up`, `side` (the offset's axes in the order of `func_80030058`'s offset (side, up, -forward): the callers pass 0x50 or 0x200 first and two zeros), local `off`.

`support:func_801D952C` (MATCHING, m7-card-t9x) keeps its name: the cursor step of the weapon list (the `Support_step_fn` that `func_801D8F68` step 4 runs): pad up/down moves the list position `D_801DC268` with wrap, a pad bit takes the weapon. Locals `pad`, `weapon_ptr`, `position`; the locals' types and order (`u16 *`, `int`, `u32`) are the ones the permuter found. `D_801DC212` became an array (`D_801DC212[0]` is the scroll counter, `D_801DC212[0x44]` the direction word `D_801DC29A`): the original reaches the direction from the counter's address, which only an array declaration reproduces; `func_801D9388` loads its position first so that the store to the array is not moved before it.

`st05:func_80110154`, `st05:func_801101C0`, `st05:func_80110214` (MATCHING, m7-card-t9y) keep their names: entries 2, 3 and 4 of the mode table `D_8013132C` (step handlers of stage objects: a short animation, a wait for the animation-end byte at +0xA7 and, in `func_80110214`, a turn toward the player with `func_80031BEC`); which objects they drive was not seen on screen. Parameter `obj` (was `arg0`), local `st` (the step byte; `func_80110214` takes it as plain `char`, as the matching code needs), `sub`, `pl`, `cnt`, `base` (an `int`: the signed sum). `func_80110154` and `func_80110214` carry matching hacks, each commented in place: the empty `case 2:`/`case 4:` (gives the original's search-tree dispatch) and, in `func_80110214`, the no-op pair `sub++; sub--` that the permuter found for the original's schedule.

`st05:func_80105D08` (MATCHING, m7-card-t9y) keeps its name: runs the queued object calls. `D_8012F454` is a bit mask (bit 31 = slot 0) over the record table `D_80138038`; the object's kind (`func_8002FE74` of its type byte) 0x20 or 0x60 picks a two-level (scratchpad 0x58, by `f02` and `f04`) or one-level (0x60, by `f02`) handler table; the bit is cleared after the call. What the objects are was not read, so no name. Locals `slot` (was `i`), `obj` (was `rec`), `kind`.

`st05:func_80107E08` (MATCHING, m7-card-t9y) keeps its name: the per-frame wrapper of a stage object with the sub-record at +0x348, the twin of st00's `func_8010226C` (stage 5 runs `func_8010D400` instead). Parameter `obj` (was `arg0`), local `sub` (was `s`, the sub-record). `D_80130A44` (the mode handler table) keeps its name; its entries were not read.

`support:func_801D9794` (MATCHING, m7-card-t9y) keeps its name: the cursor step of the Enhance Weapon list, the twin of `func_801D952C` (which serves Change Weapon). Locals `pad`, `position`. Hacks, commented in place: the list position is reached as `*(u32 *)((u8 *)D_801DC212 + 0x56)` in its first half (the original does), and `func_8005C24C` takes an `s32` (it stores the low byte; it was `s8`, which made the callers' argument preparation differ), so the whole word is passed.

`st05:func_80107FF0` (MATCHING, m7-card-t9z) keeps its name: entry 0 of the mode table `D_80130A44`, the set-up of a stage object with the sub-record at +0x348 by the kind in the high nibble of byte +3 (six kinds, one `func_800322A8` call each); which objects it sets up was not seen on screen. Parameter `obj` (was `arg0`), locals `sub`, `entry8` (the byte +8 of the type's table entry, stored as the three halfwords +0x6E, +0xB0, +0xB2; its meaning is not known), `ground`, `child` (the object made and linked at +0x380: its purpose is not known). The word stores over halfword pairs (+0x64, +0x15C, +0x34C, +0x350, +0x35C, +0x360, +0x37C) are `/* PS1-layout */` word views, as the original stores them as words.

`st05:func_801137AC` (MATCHING, m7-card-t9z) keeps its name: entry 0 of the dispatch table `D_8012D960` (`ObjCall`), the per-frame step of a stage object with the sub-record at +0x308 (the twin of `func_80107E08`, which serves the +0x348 kind): mode routine `D_801313DC[f08]`, previous-frame position copies, animation, the angle at sub-record +0x4E turned by a quarter of f44 and published in scratchpad words 0x138 / 0x148, an optional effect and shadow record. Parameter `h` is viewed as `obj` (`StgRec`), `sub` is the local view `St05Rec308` of the sub-record (`flags`, `f8`, `pos`, `f14`, `f48`, `f4E`; only the fields the function touches are named). Which objects use it was not seen on screen.

`st05:Stg_init_actor_companion` (was `func_801139EC`; MATCHING, m7-card-t9z; 1,152 B, permuter; later FUNCTIONAL, MATCHING again in m7-stagesingle1 r5, renamed in the r5 fix round): entry 0 of the mode table `D_801313DC` (`StgFn`), the set-up of the stage object with the sub-record at +0x308 that `func_801137AC` runs (when the mode byte is 0): the mode and flags by the kind bits of byte +3, a companion object (type 0x1A, linked at the sub-record's +0x34, field `comp`; made by `func_80031418`, the object freed by `func_80031824` when the pool has none) and, for the kinds without flag bit 9, the per-kind rows of `D_80131790` and the recording of companion and object in `D_801380A0` / `D_801380B8` (kind 2 also makes a second object at `D_80138094`). Parameter `obj` (was `arg0`), locals `sub` (the `St05Rec308` view at +0x308) and `ground` (the ground height read for the placement). The globals keep their names (what the kind tables mean was not seen on screen).

`st05:func_80116254` (MATCHING, m7-card-t9z; 300 B) keeps its name: the hit reaction of the stage objects with the sub-record at +0x308 (called by `func_801143D8`; it returns 1, which the callers ignore, so its declaration is `s32`, once, in `include/ovl/st05obj.h`; the five other st05 files' conflicting `void` copies were removed in m7-card-t9z r2): the word at +0x31C is the hit (low 24 bits the damage, bits 27 to 29 "it hurts"), the life +0x6E is reduced, the companion object at +0x33C is told (its bytes +0xE / +0xF), and the sounds 0xA0 / 0xA2 / 0xA3 (`func_8001A050`) say hurt / done for / not hurt. Parameter `obj` (was `arg0`), locals `hit`, `dmg`, `sub`. The mask is written `0x00FFFFFF` so the PC lint's OT-link rule (`otmask`) does not take the damage mask for an ordering-table address.

`st05:func_80111898` (MATCHING, m7-card-t9za; 1,108 B) keeps its name: the entry of the dispatch table `D_8012D95C` (`ObjCall`), the per-frame step of a stage object with the sub-record at +0x328 and a companion object (the twin of `func_801137AC` for the +0x308 kind); it is the Leave choice's stop after `func_80116254` (`pc_game --support-at` run, docs/pc-card-t9.md T9za). Parameter `h` (an `ObjHdr`), local `obj`, `sub` (`St05Rec328`, `include/ovl/st05obj.h`); the shared declaration is asserted against `ObjCall` in `wraps.c`. The pointer fields of the sub-record are stored addresses (`PS1_P`).

`st05:func_80111CEC` (MATCHING, m7-card-t9za; 660 B) keeps its name: entry 0 of the mode table `D_80131380`, the set-up of that object (flags, near-object entry, ground, mode and sub-state, companion object). Parameter `obj` (was `arg0`), locals `sub`, `comp`, `ent`, `ground`, `kind`. The `kind` local, the three copies of the halfword store at +0xA and the `ground` local are the matching form.

`st05:func_8011214C` (MATCHING, m7-card-t9za; 228 B) keeps its name: entry 5 of `D_80131380`, the step by sub-state (the table `D_80131398`) of that object when its table entry has bit 2 in byte +0xF. Parameter `obj`, local `sub`.

`st05:func_801134E0` (MATCHING, m7-card-t9za; 396 B) keeps its name: entry 4 of the sub-state table `D_80131398` (called by `func_8011214C`): the part of the object with the sub-record at +0x328 turns toward the player (the sounds 0xE1 / 0xE2, the heading `+0x56` and the two pitch angles at sub-record +0x40 / +0x42 by up to 0x80 per frame). Parameter `obj`, locals `sub`, `yaw`, `pitch_a`, `pitch_b`; the `switch` on the step byte `+0xA` falls through from step 0 to 1 to 2.

`main:func_80031CA4` (MATCHING, m7-card-t9za; 184 B) keeps its name: the pitch twin of `func_80031BEC` (the same limited turn with the elevation `func_8003129C` in place of the bearing `func_80031198`); declared in `include/stgturn.h`. Parameters `a`, `b`, `base`, `lim` as its twin's.

`main:func_80053AA4` (MATCHING, m7-card-t9za; 156 B) keeps its name: it stops one message window (the number in the low byte of `slot`), the single-window twin of `func_80053A30` (which stops all five): if the window has the flag 0x40000 the CD side is stopped with `Cd_enqueue_2(0, 1, 0)`, then the window's halfword +0xC2 is set to 0xFF, its flags cleared, and its bit `0x08000000 >> slot` and the bits of the mask 0xBFC1FFFF cleared in `D_80098A58`. Called by the SUPPORT overlay (`Support:func_801DAB58`, steps 5 and 10 of the weapon list: `func_80053AA4(1)`, `(3)`); declared in `include/gamehelpers.h`. The meaning of the `D_80098A58` bits is not known beyond "a request is pending", so the name stays.

### The message-window (Moji) command handlers and map probes (m7-names2, 2026-10-13)
The script engine of the message windows (`src/main/game_800485E4.c`, from `func_80053B40`) reads one opcode byte at a time: below 0x84 it is a glyph, from 0x84 on the *draw* handler (`MojiDrawFn`, run while the stretch of text is drawn) comes from the table at `0x8008AAC4 + 4 * opcode` (the table proper starts at `0x8008ACD4`) and the *command* handler (`MojiCmdFn`, run while the window parses its script) from `D_8008A91C + 4 * opcode` (the table proper starts at `0x8008AB2C`); each has 0x6A entries, opcodes 0x84..0xED (decoded from `asm/us/main/data/data.data.s`). A handler is named `Moji_cmd_XX_what` / `Moji_draw_XX_what` after the first opcode XX that uses it, or `Moji_cmd_skipN` / `Moji_draw_skipN` when it only steps the parse or draw position by N and many opcodes share it (the shared ones list their opcodes). The FUNCTIONAL and asm handlers of the tables keep their `func_` names until they are converted, then take this scheme. The names are local to what the tables and the handlers' own code show; the player-visible meaning of an opcode is left out where the code does not say.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800542FC` | `Moji_draw_skip1` | func | behaviour: MojiDrawFn: steps the draw position by 1; the draw handler of opcodes 0x94, 0x95, 0x98, 0x9F, 0xA1, 0xA2, 0xA8, 0xA9, 0xB2..0xB4, 0xBD, 0xC6 |
| `0x80054310` | `Moji_draw_skip2` | func | behaviour: MojiDrawFn: steps the draw position by 2 (opcodes 0x8D, 0xA3, 0xB1, 0xBC, 0xC4) |
| `0x80054324` | `Moji_draw_skip3` | func | behaviour: MojiDrawFn: steps the draw position by 3 (opcodes 0x84, 0x87, 0x8A, 0x8B, 0x8E, 0x99..0x9B, 0x9D, 0xA4, 0xAC, 0xC2 and the step-by-n table D_8008AB08) |
| `0x80054338` | `Moji_draw_skip4` | func | behaviour: MojiDrawFn: steps the draw position by 4 (opcodes 0xB9, 0xC3) |
| `0x8005434C` | `Moji_draw_skip5` | func | behaviour: MojiDrawFn: steps the draw position by 5 (opcodes 0x8F, 0x9C, 0xA6, 0xB5, 0xBB, 0xEB) |
| `0x80054360` | `Moji_draw_skip6` | func | behaviour: steps the draw position by 6 (in no table; the sibling of the skip handlers above and below) |
| `0x80054374` | `Moji_draw_skip7` | func | behaviour: MojiDrawFn: steps the draw position by 7 (opcodes 0x8C, 0xB8, 0xBE) |
| `0x80054388` | `Moji_draw_skip9` | func | behaviour: MojiDrawFn: steps the draw position by 9 (opcodes 0xA7, 0xCA) |
| `0x8005439C` | `Moji_draw_skip11` | func | behaviour: MojiDrawFn: steps the draw position by 11 (opcode 0xA5) |
| `0x800543B0` | `Moji_cmd_skip1` | func | behaviour: MojiCmdFn: steps the parse position by 1 (opcodes 0xC0, 0xC5) |
| `0x800543C8` | `Moji_cmd_skip2` | func | behaviour: MojiCmdFn: steps the parse position by 2 (opcodes 0x89, 0xB0) |
| `0x800543E0` | `Moji_cmd_skip3` | func | behaviour: MojiCmdFn: steps the parse position by 3 (opcodes 0xA0, 0xAE, 0xB6, 0xCD) |
| `0x800543F8` | `Moji_cmd_skip5` | func | behaviour: MojiCmdFn: steps the parse position by 5 (opcode 0xDB) |
| `0x80054410` | `Moji_read_u16` | func | behaviour: the little-endian halfword at a byte pointer (the script's operands) |
| `0x80054424` | `Moji_read_u32` | func | behaviour: the little-endian word at a byte pointer |
| `0x80054450` | `Moji_cmd_84_wait_stop` | func | behaviour: MojiCmdFn of opcode 0x84: loads a delay counter from the halfword after the opcode, counts it down (returns 0 meanwhile), then either calls the draw handler of the sub-opcode kept in +0x7C or ends the text (clears the running flags, steps the parse position by 3, stops a CD-side text, sets +0xC2 to 0xFF) |
| `0x800545C8` | `Moji_cmd_87_wait_color` (was `func_800545C8`) | func | behaviour and the message command table: opcode 0x87 of `D_8008A91C` (entry at 0x8008AB38, six slots before `Moji_cmd_8D_wait_window`): waits the halfword count after the opcode, then resets the slot's colour set to its colour, clears +0x71..+0x73 and moves the script on by 3. MATCHING (m7-retry34c); renamed with `tools/rename.py` |
| `0x8005457C` | `Moji_cmd_86_newline` | func | behaviour: MojiCmdFn of opcode 0x86: bumps the line counter byte (+0x3B) and steps the parse position by 1 |
| `0x8005459C` | `Moji_draw_86_newline` | func | behaviour: MojiDrawFn of opcode 0x86: glyph column back to the window origin, glyph row down by 12, colour restored from +0x70, draw position +1 |
| `0x80054694` | `Moji_draw_89_color` | func | behaviour: MojiDrawFn of opcode 0x89: the colour (+0x3E) is the byte after the opcode; draw position +2 |
| `0x800546B0` | `Moji_cmd_8A_speed` | func | behaviour: MojiCmdFn of opcode 0x8A: speed (+0x3F) and delay counter (+4) from the operand; parse position +3 |
| `0x80054700` | `Moji_cmd_8B_wait` | func | behaviour: MojiCmdFn of opcode 0x8B: loads a delay counter from the halfword after the opcode and counts it down, returning 0 until it is spent; then +3 |
| `0x80054798` | `Moji_cmd_8C_window_rect` | func | behaviour: MojiCmdFn of opcode 0x8C: the window origin (+8, +0xA) and size in cells (+0x7E, +0x7F) from the operands; parse position +7 |
| `0x800548C4` | `Moji_cmd_8F_cd_load` | func | behaviour: MojiCmdFn of opcode 0x8F: enqueues a CD load of the 4-byte id after the opcode (Cd_enqueue_4_id) and holds until func_8001D878 reports the drive reading (status bit 0x20: the load has started, not finished); then it sets the delay counter to 5, marks the CD-side text active (flag 0x40000, which the stop handler later uses to stop the running CD operation) and advances the parse position by 5 |
| `0x80054AB4` | `Moji_draw_91_return` | func | behaviour: MojiDrawFn of opcode 0x91: pops the saved draw position (the reverse of the call draw handler Moji_draw_C1_call) |
| `0x80054ADC` | `Moji_cmd_93_sub` | func | behaviour: MojiCmdFn of opcode 0x93: keeps the byte after the opcode as the sub-opcode (+0x7C) and calls the draw handler D_8008AAC0 holds for it |
| `0x80054B4C` | `Moji_draw_93_sub` | func | behaviour: MojiDrawFn of opcode 0x93: calls the handler D_8008AB08 holds for the sub-opcode in +0x7C |
| `0x80054B88` | `Moji_cmd_94_set_bit27` | func | behaviour: MojiCmdFn of opcode 0x94: sets flag bit 0x08000000; parse position +1 |
| `0x80054BAC` | `Moji_cmd_nop` | func | behaviour: MojiCmdFn of opcode 0x95: does nothing |
| `0x80054BB4` | `Moji_cmd_96_choice` | func | behaviour: MojiCmdFn of opcode 0x96: sets flags 0x400800, clears the halfword +0xBC, bumps the byte +0x72; parse position +3 |
| `0x80054BEC` | `Moji_draw_96_choice_cursor` | func | behaviour: MojiDrawFn of opcode 0x96: the choice cursor of a menu script (the script bytes at the draw position hold the cursor targets per pad direction) |
| `0x80055304` | `Moji_draw_97_skip_choice` | func | behaviour: MojiDrawFn of opcodes 0x97 and 0xE8: steps the draw position by the signed byte at +0x72 plus 2 |
| `0x8005531C` | `Moji_cmd_98_clear_bit27` | func | behaviour: MojiCmdFn of opcode 0x98: clears flag bit 0x08000000 (the one Moji_cmd_94_set_bit27 sets); parse position +1 |
| `0x80055344` | `Moji_cmd_99_text_request` | func | behaviour: MojiCmdFn of opcode 0x99: starts the message in the window the first operand names (func_8005382C), from the window's own text table or D_8008CACC; parse position +3 |
| `0x800553A8` | `Moji_cmd_9A_sce_flag_set` | func | behaviour: MojiCmdFn of opcode 0x9A: sets the scene flag whose number is the halfword after the opcode (func_8001DA8C); parse position +3 |
| `0x80055438` | `Moji_cmd_9C_sce_flag_branch` | func | behaviour: MojiCmdFn of opcode 0x9C: tests the scene flag whose number is the halfword after the opcode (func_8001DA58) and jumps to the string table entry the matching operand names (0xFF: continue, +5) |
| `0x80055688` | `Moji_cmd_9F_wait_button` | func | behaviour: MojiCmdFn of opcode 0x9F: the wait-for-a-button command (a counter of 10 frames, then waits for the button) |
| `0x800555F4` | `Moji_draw_A0_advance_x` | func | behaviour: MojiDrawFn of opcode 0xA0: the glyph cursor x advances by the halfword after the opcode; draw position +3 |
| `0x8005563C` | `Moji_cmd_A1_set_bit29` | func | behaviour: MojiCmdFn of opcode 0xA1: sets flag bit 0x20000000; parse position +1 |
| `0x80055660` | `Moji_cmd_A2_clear_bit29` | func | behaviour: MojiCmdFn of opcode 0xA2: clears flag bit 0x20000000; parse position +1 |
| `0x80055C1C` | `Moji_cmd_A9_clear_bit16` | func | behaviour: MojiCmdFn of opcode 0xA9: when flag 0x10000 is set, calls func_80039E18 and clears the flag; parse position +1 |
| `0x80056128` | `Moji_cmd_AF_newline_n` | func | behaviour: MojiCmdFn of opcode 0xAF: bumps the line counter byte (+0x3B); parse position +2 |
| `0x80056148` | `Moji_draw_AF_newline_n` | func | behaviour: MojiDrawFn of opcode 0xAF: like Moji_draw_86_newline, but the glyph row advances by the byte after the opcode |
| `0x80056180` | `Moji_draw_B0_shade` | func | behaviour: MojiDrawFn of opcode 0xB0: the shade is the byte after the opcode; draw position +2 |
| `0x80057124` | `Moji_cmd_BA_copy_game_word` | func | behaviour: MojiCmdFn of opcode 0xBA: copies the word Game_work + 0x1C into +0x40; parse position +1 (m7-retry18c r1: MATCHING, plain C in the twin's order; no locals) |
| `0x80057144` | `Moji_draw_BA_copy_game_word` | func | behaviour: MojiDrawFn of opcode 0xBA (m7-card-t9z, MATCHING; the twin of `Moji_cmd_BA_copy_game_word`, table position 0xBA of `D_8008AAC4`): copies the Zenny word into +0x40, steps the draw position by 1 and has `Moji_write_number` write the six digits of it at the draw position |
| `0x8005BF10` | `Moji_write_number` | func | behaviour: writes a value as six decimal glyph codes (leading zeros blank) at a text address, then the glyph of 0 at +6 (m7-card-t9z, MATCHING; called from `Moji_draw_BA_copy_game_word` and four asm commands). MATCHING again since m7-mainrule1 (was FUNCTIONAL, devicelint D4): the constant 1 is the named local `written` (named const local, user 2026-11-01) |
| `0x80057708` | `Moji_draw_C1_call` | func | behaviour: MojiDrawFn of opcode 0xC1: pushes the draw position + 1 on the window's stack and jumps to the text D_8008CBA4 holds for D_80098830 |
| `0x80057A94` | `Moji_draw_C7_call` | func | behaviour: MojiDrawFn of opcode 0xC7: the same code as Moji_draw_C1_call |
| `0x80058C08` | `Moji_cmd_D8_layer` | func | behaviour: MojiCmdFn of opcode 0xD8: the window's layer is the byte after the opcode; parse position +2 |
| `0x80058AEC` | `Moji_cmd_D9_choice_answer` | func | behaviour: MojiCmdFn of opcode 0xD9: the choice with an answer: after a counter of 5, the window's buttons (hBA) store the byte at +0x71 (0x4000) or the byte at +0x72 less one (0x1000) in the answer field of D_80098A58; MATCHING 2026-10-28 (m7-mainretry1: the answer ORed straight into D_80098A58, the +0x72 byte read signed and masked with & 0xFF; `buttons` caches hBA) |
| `0x80058D64` | `Moji_draw_DB_glyph_pos` | func | behaviour: MojiDrawFn of opcode 0xDB: the glyph cursor (+0x10, +0x12) is the two halfwords after the opcode; draw position +5 |
| `0x8005A858` | `Moji_draw_ED_advance12` | func | behaviour: MojiDrawFn of opcode 0xED: the glyph column advances by 12; draw position +1 |
| `0x80053788` | `Moji_work_reset` | func | behaviour: waits for the CD queue, then clears the flags and parse position of the five windows of `Moji_work`, numbers them, and clears the request words |
| `0x80048BEC` | `Map_cell_index` | func | behaviour: the cell number of a point (halfwords x, z; 512-unit cells from the map origin at scratchpad 0x40) or 0 outside the map |
| `0x80048CEC` | `Map_tile_by_index` | func | behaviour: the halfword `cell` of the table at scratchpad 0x48 |

### The main program's pad and display start-up (m7-names2, 2026-10-13)

`src/main/game.c` holds the same pad and display code as the LOGO program (the LOGO names were chosen first); the main-program names follow them.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80011F04` | `Game_system_init` | func | behaviour: resets callbacks and the CD loader, GPU reset and video mode 0, GTE offset (0xA0, 0x78) and screen distance 0x180, zeroes the three pad-sized blocks and starts the two pads (`InitPAD`, `StartPAD`), sets up the display buffers and thread slots, installs the VSync callback, fills the 64-entry cosine and sine tables; the twin of `Logo_system_init` |
| `0x800120A8` | `Game_display_setup` | func | behaviour: `SetDefDrawEnv` / `SetDefDispEnv` for the two 320 x 240 buffers (draw y 0 / show y 0x100 and the reverse), then `Game_buf_reset` on each |
| `0x8001215C` | `Game_buf_reset` | func | behaviour: empties the buffer's ordering table, display y 0 and a clear-to-black drawing environment; `Logo_buf_reset` is the same code |
| `0x800121AC` | `Pad_update` | func | behaviour: derives type, `now`, pressed, released, `data2` from a pad's receive buffer and runs the double-tap bookkeeping; `Logo_pad_update` is the same code |
| `0x80012298` | `Pads_update` | func | behaviour: `Pad_update` on both pad records; `Logo_pads_update` is the same code |
| `0x800122D0` | `Pad_double_tap_update` | func | behaviour: runs `Pad_double_tap_button` for the masks 0x10, 0x40, 0x80, 0x20, 0x400, 0x800 as slots 0..5 |
| `0x80012350` | `Pad_double_tap_button` | func | behaviour: first press starts a frame count, a second press within 6 frames sets the button's bit in `held` for a frame (state 0 / 1 / 2) |
| `0x8001DA58` | `Sce_flag_test` | func | name: TCRF's published source excerpts (the name the project already used in `CLAUDE.md`); behaviour: returns whether scene flag `n` is set (bit `0x80 >> (n & 7)` of `Sce_flag[n >> 3]`); renamed with every consumer by `tools/rename.py` (m7-names3) |
| `0x80053A30` | `Moji_work_stop_all` | func | name: Capcom-style `Subsys_verb_noun` on the `Moji_work` table (key-facts, 0x800BB6B8), the all-windows twin of the one-window `func_80053AA4`; behaviour: for each of the five message windows clears the flags and sets halfword +0xC2 to 0xFF, stops the CD side with `Cd_enqueue_2(0, 1, 0)` if any window had flag 0x40000, then clears `D_80098A58`; renamed with every consumer by `tools/rename.py` (m7-names3) |
| `0x80048C60` | `Map_cell_tile` | func | name: Capcom-style `Subsys_verb_noun`, beside the project's `Map_cell_index` (the cell number of the same point); behaviour: returns the halfword tile of the map cell of the point (x at +0, z at +4) from the table whose address is stored at scratchpad 0x48, indexed by x + z * width, 0 outside the map; renamed with every consumer by `tools/rename.py` (m7-names3) |
| `0x800BB6B8` | `Moji_work` | data | name: the project's own key-facts name (`docs/key-facts.md`, `CLAUDE.md`), matching `Moji_work_reset`/`Moji_work_stop_all`; the array of five 0xC4-byte `MojiSlot` message-window records (`include/mojislot.h`); the aliases `D_800BB6BE`/`D_800BB700` named in the brief do not occur anywhere in src, include, config or docs (the slot fields are reached as `Moji_work[n].field`), so there was nothing to fold in; renamed with every consumer by `tools/rename.py` (m7-names3) |
| `0x800BE378` | `Sce_flag` | data | behaviour: the 0x100-byte scene flag area (the 64 words `func_8001D8C0` clears; the bit n is `0x80 >> (n & 7)` of byte `n >> 3`, tested by `func_8001DA58`, set by `func_8001DA8C`); CLAUDE.md lists the name as a key fact |

### The memory-card layer and the save image (m7-names2, 2026-10-13)

`src/main/game_80064060.c`. The card events are the eight handles `Card_init` opens (software class IOE, ERROR, TIMEOUT, NEW; hardware class the same); the file layer works on slot 0 or 1.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8006479C` | `Card_init` | func | behaviour: `EnterCriticalSection`, eight `OpenEvent` calls (classes 0xF4000001 and 0xF0000011, specs 4, 0x8000, 0x100, 0x2000), `EnableEvent` on each, `InitCARD(1)`, `StartCARD`, `_bu_init` |
| `0x8006491C` | `Card_wait_sw_event` | func | behaviour: polls the four software events in a fixed order and returns on the first hit (0 IOE, 1 TIMEOUT, 2 NEW, 3 ERROR) |
| `0x80064984` | `Card_wait_hw_event` | func | behaviour: the same over the hardware events (0 IOE, 1 TIMEOUT, 2 ERROR, 3 NEW) |
| `0x800649EC` | `Card_flush_sw_events` | func | behaviour: one `TestEvent` per software event, which takes a ready one |
| `0x80064A34` | `Card_flush_hw_events` | func | behaviour: one `TestEvent` per hardware event |
| `0x80064B60` | `Card_probe` | func | behaviour: `_card_info` and the software wait: TIMEOUT 0 (no card), NEW and IOE 1, ERROR -1 |
| `0x80064CB8` | `Save_header_build` | func | behaviour: writes the save header frame: "SC", 0x11, 1, the 64-byte title, zeroes, the 32-byte palette at +0x60 and the 128-byte icon at +0x80 |
| `0x80064D74` | `Card_file_write` | func | behaviour: ready check, free-block count, open for write (created with the needed blocks when missing), `write`, `close` |
| `0x80064EA4` | `Card_file_read` | func | behaviour: ready check, free-block count, open for read, `read`, `close` |
| `0x80064F8C` | `Card_format` | func | behaviour: ready check, `format("bu0N:")`, ready check again; -1 when no card |
| `0x80065064` | `Save_image_build` | func | behaviour: packs the 0x1F00-byte save image in `Cd_sector_ring`: the header frame, the stage and display glyphs, the fields of `Game_work` and `Player_work` and the six blocks |

### The LOGO executable (m7-names2, 2026-10-13)
The program that shows the Capcom logo and the intro movie, then starts the main executable (`src/logo/main.c`, with `Logo_movie_read_start` in `main_80011940.c` and the rest after it in `main_80011A64.c` for its own compiler setting; `Logo_` names are local to the LOGO unit). Its pad and display code is the same as
the main program's (`PadState` and `GameDB` in `src/main/game.c`). Functions: all 30 plain-C ones that have a one-line behaviour; `func_800110E4` (empty) and the three asm ones (`func_800110EC`, `func_80011940`,
`func_80011DA8`) kept their names (`func_800110EC` became `Logo_strip_get` in m7-swfix17, `func_80011940` `Logo_movie_read_start` in m7-leftover1 r2).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800107E8` | `Logo_main` | func | behaviour: the program's main loop after `__main`: set-up, then once per game frame waits for the vsync count, shows the finished buffer, draws its ordering table, polls the pads, swaps buffers and runs the scene and the CD command step |
| `0x800108EC` | `Logo_system_init` | func | behaviour: callbacks, CD state, `SsInit`, GPU and MDEC reset, `InitPAD` on `Logo_pad0`/`Logo_pad1`, the two display buffers, frames-per-update 2, `VSyncCallback(Logo_vsync_cb)`, serial volume 0x7F |
| `0x800109F8` | `Logo_display_setup` | func | behaviour: sets both buffers' display and draw environments for the width `Logo_width_table[width_idx]` by 240 (draw y 0 / show y 0x100 and the reverse) and resets them |
| `0x80010AC4` | `Logo_buf_reset` | func | behaviour: empties the buffer's ordering table, DRAWENV `isbg` 1 with colour 0, `dtd` and `dfe` 0, DISPENV `screen.y` 0 (the offsets are `DISPENV`/`DRAWENV` fields, `include/psyq/libgpu.h`) |
| `0x80010B14` | `Logo_pad_update` | func | behaviour: derives type, `now`, `edge.half[1]`, `released`, `data2` from a pad's receive buffer; the main program's `func_800121AC` is the same code |
| `0x80010BE0` | `Logo_pads_update` | func | behaviour: `Logo_pad_update` on both pad records |
| `0x80010C18` | `Logo_vsync_cb` | func | behaviour: adds 1 to `Logo_vsync_count` and returns it; installed with `VSyncCallback` |
| `0x80010C40` | `Logo_debug_scroll_view` | func | behaviour: not called from the C of this program: scrolls the display with pad 2's direction buttons until Start or R2 goes down, then restores both pad records |
| `0x80011004` | `Logo_cd_init` | func | behaviour: `CdInit` until it succeeds, clears the CD flags, sends CdlSetmode with mode 0 and empties `Logo_cmd_queue` (16 records of 16 bytes) |
| `0x8001115C` | `Logo_strip_release` | func | behaviour: clears `Logo_strip_ready[Logo_strip_read_idx]` and advances the read index modulo 4; `Logo_cd_ready_cb` sets the flags in the same order |
| `0x80011194` | `Logo_movie_step` | func | behaviour: the code-5 handler of `Logo_cmd_handlers`: state machine on `Logo_movie_state` (0..5) that clears the screen, waits for the drive, starts the read, and per frame decodes the next strip with the MDEC in twenty 16-pixel slices; ends at the command's last frame, on a skip button or on an error |
| `0x80011614` | `Logo_slice_done_cb` | func | behaviour: `DecDCToutCallback`: counts decoded slices, requests the next `DecDCTout` of 0x780 words until twenty are done, then clears the busy flag and removes itself |
| `0x80011680` | `Logo_movie_upload` | func | behaviour: while the movie is on, `LoadImage` of the twenty slice rectangles of the current buffer from the decoded frame. MATCHING (m7-leftover1) |
| `0x80011730` | `Logo_cd_step` | func | behaviour: on an error flag drops the CD callbacks and resets the drive, then calls `Logo_cmd_handlers[head code]` |
| `0x800117AC` | `Logo_cmd_pop` | func | behaviour: removes the head record of `Logo_cmd_queue` (later ones shift down), steps the tail back and resets the movie state |
| `0x80011830` | `Logo_cd_set_volume` | func | behaviour: `CdMix` with left to left and right to right at the given volume |
| `0x80011860` | `Logo_cd_stop` | func | behaviour: fades the CD volume from 0x7F to 1, clears the error flags, installs `Logo_cd_sync_cb` and issues CdlPause (9) |
| `0x800118CC` | `Logo_cd_sync_cb` | func | behaviour: CdSync callback: result 2 marks the drive idle, any other sets status 0x80 and error flag 8 |
| `0x80011A64` | `Logo_cd_ready_cb` | func | behaviour: CdReady callback: copies each movie sector into the strip buffer being filled (header 0x20 bytes into a table by sector number, 0x7E0 data bytes behind it), marks the buffer ready on its last sector; anything but result 1 sets status 0x80 and error flag 4 |
| `0x80011C1C` | `Logo_cd_control` | func | behaviour: waits for `CdSync(1)`, then repeats `CdControl` until accepted (the main program's `Cd_control_retry`) |
| `0x80011C84` | `Logo_cd_control_b` | func | behaviour: the same with `CdControlB` |
| `0x80011CEC` | `Logo_cd_set_mode` | func | behaviour: sends CdlSetmode when the mode byte changes; wait counter 2 when bit 0x80 changed |
| `0x80011D5C` | `Logo_cmd_enqueue_movie` | func | behaviour: appends the record {5, src, last_frame, skip_mask} |
| `0x80011D8C` | `Logo_cmd_pending` | func | behaviour: nonzero while the command queue holds a record |
| `0x80011F88` | `Logo_fade_draw` | func | behaviour: sets the colour of the logo's 80 polygons (this buffer's set) to the grey level and adds them and the five draw-mode packets to the ordering table |
| `0x80012094` | `Logo_scene_fade` | func | behaviour: scene 0: grey level up by 4 a frame to 0x80, held 100 frames, down by 4 to below 0, drawing the logo each frame; then the next scene |
| `0x800121D8` | `Logo_scene_wait` | func | behaviour: scene 1: display set-up for width index 0, then waits until `Logo_cmd_pending` is false |
| `0x80012264` | `Logo_scene_movie` | func | behaviour: scene 2: display set-up, queues the movie (source 0xD0, last frame 0x91, skip mask 0x2008), waits until the queue is empty |
| `0x80012300` | `Logo_scene_launch` | func | behaviour: scene 3: loads two small images and builds the sprite and draw-mode packets, then shuts the pad down and starts the main executable with `LoadExec` |
| `0x800125E8` | `Logo_scene_run` | func | behaviour: calls `Logo_scene_table[Logo_scene]` |
| `0x80059BC0` | `Logo_vsync_count` | data | behaviour: vsyncs since the last game frame; `Logo_vsync_cb` adds 1, `Logo_main` waits for it to reach the frames-per-update byte and zeroes it |
| `0x80059BCC` | `Logo_cur_buf` | data | behaviour: pointer to the display buffer being drawn (`Logo_bufs[scratchpad byte 0]`) |
| `0x8005B5A8` | `Logo_bufs` | data | behaviour: the two display buffers (DISPENV, DRAWENV and an eight-entry ordering table each) |
| `0x8005B570`, `0x8005B6C8` | `Logo_pad0`, `Logo_pad1` | data | behaviour: the two pad records, passed to `InitPAD` as receive buffers and updated by `Logo_pad_update` |
| `0x8005B348` | `Logo_cmd_queue` | data | behaviour: 16 records of 16 bytes: the command queue (`Logo_cmd_enqueue_movie` appends at `Logo_cmd_tail`, `Logo_cmd_pop` removes the head) |
| `0x80059C38`, `0x80059C08` | `Logo_cmd_head`, `Logo_cmd_tail` | data | behaviour: pointers to the first record (being run) and past the last record of `Logo_cmd_queue` |
| `0x80059C50`, `0x80059C51` | `Logo_scene`, `Logo_scene_step` | data | behaviour: the index into `Logo_scene_table` (0 to 3: the scene advances by 1 when its scene is done) and the current scene's own step counter (`Logo_scene_step`, reset to 0 between scenes) |
| `0x8001DF94`, `0x8001DF7C` | `Logo_scene_table`, `Logo_cmd_handlers` | data | behaviour: the four scene functions; the six command handlers by code (0..4 `Logo_cmd_nop`, which does nothing; 5 `Logo_movie_step`) |
| `0x80059C20` | `Logo_movie_state` | data | behaviour: the step of `Logo_movie_step` (0..5) |
| `0x80059BD8` | `Logo_movie_on` | data | behaviour: 1 while a movie plays: `Logo_movie_step` sets it when the read starts and clears it in its last state; `Logo_movie_upload` uploads only while it is set |
| `0x800110E4` | `Logo_cmd_nop` | func | behaviour: an empty body; the handler of command codes 0..4 in `Logo_cmd_handlers`. MATCHING |
| `0x80059BA0`, `0x80059BB8` | `Logo_slice_count`, `Logo_slice_dst` | data | behaviour: the MDEC output slices of the frame being decoded: `Logo_movie_step` zeroes the count and points `Logo_slice_dst` at the frame buffer before the first `DecDCTout`; the output callback adds 1 to the count and 0x1E00 to the pointer and asks `DecDCTout` for the next slice while the count is below 0x14 |
| `0x80059C2C` | `Logo_decode_busy` | data | behaviour: `Logo_movie_step` sets it to 1 before a frame's decode and spins while it is non-zero; the MDEC output callback clears it after the last slice |
| `0x80059C54`, `0x80059C55` | `Logo_fade_level`, `Logo_fade_hold` | data | behaviour: `Logo_scene_fade`'s grey level (raised by 4 a frame to 0x80, lowered by 4 a frame, passed to `Logo_fade_draw`) and its hold counter (step 1 adds 1 a frame and moves on at 0x64) |
| `0x80059B24` | `Logo_exec_path` | data | behaviour: the path string `Logo_scene_launch` passes to `LoadExec` |
| `0x80059BC8` | `Logo_cd_status` | data | behaviour: the movie CD status byte: 1 when `Logo_movie_read_start` starts a read, 0 after `Logo_cd_init` and when `Logo_cd_sync_cb` sees the pause complete, 0x80 on a read or pause error (with an error flag in `Logo_cd_errors`) |
| `0x80059C3C` | `Logo_frame_parity` | data | behaviour: which of the two frames (`LOGO_FRAME_BUF`, 0x25800 apart) and MDEC input buffers `Logo_movie_step` uses next; toggled once per decoded frame, zeroed by `Logo_movie_read_start`; `Logo_movie_upload` sends frame 1 - parity |
| `0x80059BD0`, `0x80059C04`, `0x80059C58` | `Logo_strip_ready`, `Logo_strip_read_idx`, `Logo_strip_write_idx` | data | behaviour: ready flags of the four 0x8000-byte strip buffers at `LOGO_STRIP_BUF`, the one the decoder reads next, the one the CD callback fills |
| `0x8005AC30` | `Logo_slice_rects` | data | behaviour: two sets of twenty 16-wide slice rectangles of the movie frame (the second set 0x100 lines down) |
| `0x80059BCB`, `0x80059BDC` | `Logo_cd_mode`, `Logo_cd_errors` | data | behaviour: the CdlSetmode byte last sent; the error bits the CD callbacks and `Logo_movie_step` set (4 ready, 8 sync, 0x10 no strip) |
| `0x8001D3D8` | `Logo_width_table` | data | behaviour: the display widths 0x140 and 0x280 selected by `Logo_display_setup` |
| `0x80011940` | `Logo_movie_read_start` (was `func_80011940`) | func | behaviour: starts the movie read: clears the strip, error and wait flags, sets the strip writer to the first buffer, installs `Logo_cd_ready_cb`, sends Setfilter, Setloc (the file's LBA) and ReadS. MATCHING since m7-leftover1 r2 (own file, -fno-expensive-optimizations) |
| `0x8001D3DC` | `Logo_file_table` | data | behaviour: 248 entries {lba, size, first4} (`LogoFileEntry`, main's `CdFileEntry` layout; size 0xBA0, ends at `Logo_cmd_handlers`); `Logo_movie_read_start` reads entry `file` |
| `0x80059BB0` | `Logo_last_frame` | data | behaviour: the frame number that ends the movie: `Logo_movie_step` sets it from the command's `last_frame` and compares each strip's frame number with it (`Logo_movie_read_start` stores the file's size there first) |
| `0x80059BA8` | `Logo_strip_write_addr` | data | behaviour: start address of the strip buffer `Logo_cd_ready_cb` fills (`LOGO_STRIP_BUF` + 0x8000 x `Logo_strip_write_idx`) |
| `0x80059BD4` | `Logo_cd_idle` | data | behaviour: 1 while the drive is paused (`Logo_cd_sync_cb` on a completed pause, `Logo_cd_init`), 0 once a read starts; `Logo_movie_step` waits on it |
| `0x80059C40` | `Logo_cd_result` | data | behaviour: the 8-byte result buffer passed to every `Logo_cd_control`/`Logo_cd_control_b` call |

## File names (user decision 2026-10-12)
A `src/**/game_XXXXXXXX.c` or `text_XXXXXXXX.c` file that holds **one understood subsystem** gets a descriptive name (`cd_loader.c`
style: lower case, the subsystem's name); a file of mixed subsystems keeps its address name until it is understood well enough to
name. A rename is its own commit, done between batches (no lane editing the file), and moves every consumer of the old path or stem:
- the file itself (`git mv`), the splat C and `.rodata` segment names (`config/splat.us.*.yaml`), and the folder strings of its
  `INCLUDE_ASM` / `INCLUDE_RODATA` lines (the nonmatchings directory is named after the segment);
- the per-file entries in `config/compilers.yaml`, `config/shift_acknowledged.us.yaml` and `config/pc_lint_acknowledged.yaml`
  (generated acknowledgement files through their own documented update procedure, not by hand);
- the PC side: `tools/pc/configure_pc.py` (`FUNCTEST_DOUBLES` keys on source paths, and a double whose object path vanished is
  skipped without an error);
- repository-dependent tests that name real paths or unit stems (`tests/test_configure.py`, `test_compilers_config.py`,
  `test_next.py`, `test_progress.py`, `test_permute.py`, `test_expected.py`, and any other the search finds);
- the docs that name the file.

Then `grep -rn '<old stem>' --exclude-dir={asm,build,expected,extract,assets,disks,bin,.venv} .` must find only history
(handoffs, past task files), and `make check`, `make pc-check`, `make pc-test` and the pytest suite must pass.

Done with `tools/rename.py file OLD NEW --unit main` (names1 r1, 2026-10-12; `docs/commands.md`), one `[sym]` commit each:

| Old | New | Why |
|---|---|---|
| `src/main/game_80031418.c` | `src/main/pool_alloc.c` | the four pool allocators `func_80031418`, `func_80031498`, `func_80031518`, `func_80031598`: each takes the first free slot of a fixed pool (in-use bits in a global word), clears its header and returns it; the file is the `-G0` cut (D1 amendment, `docs/compiler.md`) | <!-- rename:keep -->
| `src/main/game_800341BC.c` | `src/main/nearobj_table.c` | `func_800341BC` and `func_8003430C`: append one or two records to the near-object table `D_800A2F48` (`include/nearobj.h`); the second `-G0` cut | <!-- rename:keep -->
| `src/main/game_800320B8.c` | `src/main/actor_anim.c` | an actor record's animation and pose: choose an animation and entry (`func_800320B8`, `func_800321C8`, `func_800322A8`), step it (`func_8003234C`, `func_80032488`, `func_80032538`, `func_800323FC`), build the pose with the matrix stack (`func_800325D4`, `func_800329D4`, `Actor_bone_pose_build`, `func_800333A0`..`func_80033598`) | <!-- rename:keep -->

Kept (address names, reasons in the names1 r1 report): `game_80014AC0.c` (stage-object set-up, motion script, handler dispatch and the scene start object: two subsystems), `game_80031618.c` (pool allocators and frees for six pools, then the bit-set clean-up and angle/vector maths), `game_80047318.c` (handler dispatchers and small handlers of several objects; most functions are asm), `game_80043F34.c` (the stage effect records' dispatchers and handlers: several different objects, only their dispatch shape in common), `game.c` and `game_envelope.c` (already named), `game_8001F23C.c`, `game_80064060.c`, and the files a lane edits (`game_800155A4.c`, `game_80017618.c` (the CD loader: renamed when the decomp lane has finished with it), `game_8003450C.c`, `game_80037534.c`, `game_8003BE40.c`, `game_800426F8.c`, `game_800485E4.c`). LOGO's `src/logo/main.c` is the whole LOGO executable (pad, CD, SPU set-up and the logo screen): kept.

## Where names live
`config/symbols.us.main.txt` (splat's `symbol_addrs_path` for the main EXE; `symbols.us.logo.txt` for LOGO), one line
`name = 0x8XXXXXXX; // type:func` (data: no attribute). The overlay splat configs list the main file too, so overlay asm
that calls a named main function uses the name and links. Do not write `word:` or any other `key:` in a comment: splat
parses it as an attribute and stops (`Missing attribute value in 'word:'`).

Declarations of the split overlays `st0c` and `st1b` live once per overlay in `include/ovl/st0c_decls.h` and `include/ovl/st1b_decls.h`
(m7-headers16: the types and asserts, then the externs sorted by name, then the function prototypes sorted by name; every split `text_*.c`
includes it after its own includes; a new extern or prototype of these overlays goes there, in its sorted place, not into a `.c` file).
Scalar externs whose address is used are declared as arrays (`extern u8 D_8010C608[];`), so an `&` of them stays a plain pointer; a
byte view of a record that does not follow the record's type carries `/* PS1-layout */` (C7).
The same holds for `st0e`, `st1a`, `st06` and `st1d` (m7-headers17): `include/ovl/st0e_decls.h`, `st1a_decls.h`, `st06_decls.h` and
`st1d_decls.h`, one per overlay, written by hoisting every file-scope type, extern and prototype out of the overlay's `src/ovl/<ov>/*.c`
(the asm-only functions that were `()` there got their real parameter lists; a prototype whose parameter type would change a call site's
codegen, such as a `char` one, uses `s32`). A byte view the code really takes across a record's fields carries `/* PS1-layout */` or, when
the stage-record field at that offset has another type, `/* PS1-layout: fNN as <type> */`.

**Stage names** (m7-stageenum1, user 2026-11-14: keep the `stNN` ids, folders and symbols, add the names): the stage index
(`Game_stage`) has one name per unit in `include/stage_id.h` (`enum StageId`, `STAGE_<NAME> = 0xNN`, 31 units), and
`STAGE_AREA(stage, area)` names the stage+area halfword a few tests read as one value. Source: `docs/stages.md`, "Verified by
playthrough (2026-11)": the game's save-location label (`D_8008CE94[stage]`) where it names a place, else the scene the input
routes identified (`STAGE_TITLE`, `STAGE_ATTRACT_DEMO`, `STAGE_EPILOGUE`, ...; the labels there are `STAGEn` placeholders, and stage
0 shows the empty-slot label "No data."). Where two units share a label, the name says which one, from that table and its notes:
Cardon Forest is `STAGE_CARDON_FOREST` (st03, the island arrival) and `STAGE_CARDON_FOREST_FLUTTER` (st1b, where the takeoff scene
leads; its area 6 holds the Flutter); Clozer Woods is `STAGE_CLOZER_WOODS_SUB_GATE` (st0a, the user's mark) and `STAGE_CLOZER_WOODS`
(st11); Main Gate is `STAGE_OLD_CITY_SOUTH_GATE` (st12, the user's mark) and `STAGE_MAIN_GATE` (st1a, label and mark agree); City
Hall is `STAGE_CITY_HALL` (st06) and `STAGE_CITY_HALL_RETURN` (st0f, the return room); Uptown is `STAGE_UPTOWN` (st08) and
`STAGE_ART_MUSEUM` (st1c, the Kattelox Art Museum). The same names stand as `name:` in `config/overlays.us.yaml` (written by
`tools/inventory.py` from the header) and on the first line of each stage overlay's `text.c`. Code compares the stage byte
by these names, never by a raw number.

## Renaming a symbol (what the build does)
1. Add the line to the symbols file. `configure.py` re-runs splat when that file's mtime is newer than splat's stamp
   (`splat_inputs`: the yaml, the symbol files, the EXE), so a plain `make` does it, for the main unit and every overlay.
   Splat does **not** re-run for a change in a C file alone.
2. Replace the name in every C file (`src/`, a word-boundary replace of `func_XXXXXXXX` / `D_XXXXXXXX`; asm callers need
   nothing: they are regenerated) and in the docs that name it (`docs/hard.md` bodies; its `###` headings are
   `INCLUDE_ASM` functions, which keep their `func_` names).
3. `make check`. The names change no byte: the object code, the EXE, the overlay payloads and the disc come out identical.
   Also `make expected`: `tools/permute.py` (and `tests/test_permute.py`) refuse an `expected/` older than the symbols file.
4. **The PC side keys on the name too** (`make check` does not build it): `tools/pc/configure_pc.py` (`FUNCTEST_DOUBLES` and its
   real aliases, the main and overlay `--wrap` lists), `src/pc/functest/` (the test file, its doubles, `__wrap_func_X` /
   `__real_func_X`, which a word-boundary replace of `func_X` misses), shared declarations in `include/`, and any other harness
   reference (`grep -rn 'func_X' src include tools tests config`). Update every one, then `make pc-check` and `make pc-test`.
   This applies to every rename, a MATCHING function's included and a FUNCTIONAL one's when it matches.

What happens elsewhere (measured on the loader rename):
- **Plain-C function:** splat writes no `nonmatchings/<unit>/<name>.s` for a function the C file defines (it looks for an
  `INCLUDE_ASM` of that name). The old `func_XXXXXXXX.s` stays on disk, stale and gitignored; nothing reads it.
  `expected/` (objdiff's full disassembly) and the asm callers get the new name.
- **Data:** splat splits `.data` at every address something references, so a table indexed from an interior address has
  its own auto symbol (`D_80082CD8`, 8 bytes into `Cd_file_table`, `D_800A3A50` in `Cd_request_queue`). Either name it
  (the C then uses that name, no size needed) or give the containing symbol a `size:` in the symbols file: splat then
  writes `Cd_file_table + 0x8` and the C can say `Cd_file_table[i].first4` with the relocation matching (done for
  `Cd_file_table` 0xBA0 and `Cd_request_queue` 0x100; `Cd_file_table_first4` was removed).
- **`INCLUDE_ASM` function:** splat decides whether to write `<name>.s` by finding `INCLUDE_ASM("<dir>", <name>)` in the C
  file. Rename only the symbols line and splat leaves `func_X.s` (old label) in place while callers `jal <name>`: an
  undefined symbol at link (reasoned from the files, not built). Rename the `INCLUDE_ASM` line to the new name **and** touch/edit the symbols file so splat re-runs
  (verified: `<name>.s` appears with `glabel <name>`). The old `.s` is stale again.
- Tools: `tools/diff.py`, `tools/next.py` (same scores and the same HARD/BLOCKED lists before and after the loader renames,
  main and ovl-stage), `tools/progress.py`, `tools/gprobe.py`, `make report`, `tools/permute.sh --prepare` all work with a named
  function. Known soft spots, not blocking: `tools/decompile.py` types an unknown name `func_*` as a function and any other
  unknown address-taken name as `extern s32` (`fix_declaration`); `tools/permute.py` derives a function's address from its
  `func_XXXXXXXX` name only to resolve branches to labels in a neighbouring function (`text_base`), so a named function with
  such a branch may fail its target check (not exercised).

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `st1a 0x80104EC8` | `MainGate_step_arena_entry_setup` | func | Behaviour (m7-stgsingle2 r1). `st1a:D_80130508[2]`; sets the stage and entry request bytes from `include/stgreq_ids.h` and calls `func_8011F27C`. |
| `st1a 0x8010441C` | `MainGate_step_camera_entry` | func | Behaviour (m7-stgsingle2 r1). `st1a:D_80130498` sequence row 6; `func_80103B34(2, ...)` starts the camera and `func_801039DC(5)` advances the sequence. |
| `st1a 0x80104CE8` | `MainGate_step_title_input` | func | Behaviour (m7-stgsingle2 r1). `st1a:D_80130508[1]` via `func_80105200`; loads the `D_80130498` callback record and latches `func_8001DE84` input. |
| `st1a 0x8010493C` | `MainGate_cue_0B_place_player_and_camera` | func | Behaviour (m7-stgsingle2 r1). `st1a:D_80130498` sequence row 0x0B at 0x801304F0; `func_80103B34` sets view 2 and `func_801039DC` selects the linked step. |
| `st1a 0x80104BAC` | `MainGate_begin_title_sequence` | func | Behaviour (m7-stgsingle2 r1). `st1a:D_80130508[0]` via `func_80105200`; installs `D_80130000`, then `Cd_enqueue_4_id` runs before the transition to entry 1. |
| `st1a 0x801146D8` | `MainGate_step_scene_timed_actor` | func | Behaviour (m7-stgsingle2 r1). `st1a:D_8012D580[6]`; uses scene 0x1B and 0x1D and the `func_80114B20` / `func_80114B48` cue setters. |
| `st1b:func_80101FBC` (proposed) | `Flutter_cue_02_step_scene_49_actors` | func | Behaviour (m7-stgsingle2 r1). `D_8010DF28` cue 2 changes actors' modes and starts the fade. The scene slot 5 pointer is loaded by casting across the declared `StgPos` halfwords at +0x38. |
| `st1b:func_8010208C` (proposed) | `Flutter_cue_03_step_scene_49_actors` | func | Behaviour (m7-stgsingle2 r1). `D_8010DF28` cue 3 releases earlier actors and starts new modes. It also reads the slot 5 pointer through a cast across the `StgPos` halfwords at +0x38. |
| `st1b:func_80101724` (proposed) | `Flutter_cue_01_step_scene_48_actor_2` | func | Behaviour (m7-stgsingle2 r1). `D_8010DD68` cue 1 advances and resets actor slot 2. Its `PS1_P_LOW` access to slot 5 still reads the address by casting across `StgPos` at +0x38. The low-RAM write is documented in `docs/playthrough/4-maingate-ending.md`. |
| `st1b 0x8010218C` | `Flutter_cue_05_advance_scene_49_actor_0` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DF28` cue 5; increments the state of the actor linked at 0x24. |
| `st1b:func_801051F4` (proposed) | `Flutter_step_actor_rise` | func | Behaviour (m7-stgsingle2 r1). `D_8010E6F8[1]` updates Y and vertical velocity. Formlint matched widening the state local to s32 and removing a u8 cast. The naming pass keeps both forms. |
| `st1b 0x80106C2C` | `Flutter_step_actor_retreat` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E794[5]` via `func_80106D54`; `func_8002FEA4` applies -0x40 along the actor's facing. |
| `st1b 0x801066F4` | `Flutter_init_facing_dialogue_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E788[0]`; computes heading delta via `func_80031BEC` for the interaction logic in `func_80106810`. |
| `st1b 0x80106604` | `Flutter_update_facing_dialogue_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C5C0[5]`; dispatches the setup, dialogue and release handlers in `D_8010E788`. |
| `st1b 0x801064E4` | `Flutter_step_scene_actor_cue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C5B8[0]` via `func_801065AC`; the 32-entry cycle in `D_8010E724` or the static bytes in `D_8010E764` fill fFC after dispatch through `D_8010E768`. |
| `st1b:func_801060F8` (proposed) | `Flutter_step_linked_actor_anim_08` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E71C[1]`; checks the f98 link while `func_8010617C` updates the actor. `D_8010E71C[1]` waits on the linked actor after starting animation 8. Formlint found two plain matching rewrites (widen the local to u32 and remove a byte cast); both are outside this naming pass. |
| `st1b 0x80109988` | `Flutter_step_actor_anim_7_to_8` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010EA40[5]`; its last movement waits for the actor linked at f98 to have f00 == 0x11. |
| `st1b:func_80109228` (proposed) | `Flutter_step_talk_actor_turn` | func | Behaviour (m7-stgsingle2 r1). Talk state 1 adjusts heading toward the player. Halfword reads and stores cast across the declared f4E0 byte array. |
| `st1b:func_801092C8` (proposed) | `Flutter_step_talk_actor_anim_09` | func | Behaviour (m7-stgsingle2 r1). Talk state 2 continues turning and waits for the animation signal. Its exit clears a flag through a halfword cast into f4E0. |
| `st1b:func_80109358` (proposed) | `Flutter_restore_talk_actor_heading` | func | Behaviour (m7-stgsingle2 r1). Talk state 3 turns toward the saved heading and restores the saved animation on exit. It accesses f4E0 headings and flags as cast halfwords. |
| `st1b:func_80109084` (proposed) | `Flutter_set_actor_idle_timer` | func | Behaviour (m7-stgsingle2 r1). Uses rand() and D_8010E91C to seed the idle timer through a halfword cast into f4E0[8]. |
| `st1b:func_801090D0` (proposed) | `Flutter_count_actor_idle_timer` | func | Behaviour (m7-stgsingle2 r1). Counts down the timer at f4E0[8] through halfword casts and selects animation 9 at zero. |
| `st1b:func_801093EC` (proposed) | `Flutter_begin_target_actor_talk` | func | Behaviour (m7-stgsingle2 r1). Matches the address against D_800B5334 and sets the talk mode. Changes the flags through a halfword cast at f4E0[0]. |
| `st1b 0x80108EDC` | `Flutter_step_talk_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E8FC[1]`; samples the interaction latch, dispatches `D_8010E908`, refreshes animation and queues a hit test through `func_80051B68` when allowed. |
| `st1b 0x80109844` | `Flutter_step_actor_walk_anim_02` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010EA40[1]`; moves along the actor's heading via `func_8002FEA4`. |
| `st1b 0x80102148` | `Flutter_cue_04_set_scene_49_actor_bytes` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DF28` cue 4, actor link 0x30. |
| `st1b 0x801018AC` | `Flutter_cue_04_place_scene_48_actor_4` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 4, actor link 0x34. |
| `st1b 0x801017B0` | `Flutter_cue_02_place_scene_48_actor_2` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 2, actor link 0x2C. |
| `st1b 0x801018E8` | `Flutter_cue_05_set_scene_48_pair_mode` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 5, actor links 0x30 and 0x34. |
| `st1b 0x80101AF8` | `Flutter_cue_0D_set_scene_48_pair_modes` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68` cue 0x0D, actor links 0x28 and 0x2C. |
| `st1b 0x80101EFC` | `Flutter_cue_01_step_scene_49_actor_3` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DF28` cue 1; slot 3 is the scene link at 0x30. |
| `st1b 0x80101A1C` | `Flutter_cue_0A_step_scene_48_actor_4` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 0x0A; actor slot 4 at scene work offset 0x34. |
| `st1b 0x80101920` | `Flutter_cue_06_place_scene_48_pair` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 6; writes both actor links at offsets 0x28 and 0x2C. |
| `st1b 0x80101A9C` | `Flutter_cue_0B_step_scene_48_actor_3` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 0x0B; follows the actor link at 0x30. |
| `st1b 0x80100724` | `Flutter_end_scene_dialogue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C574[2]`; runs after `Flutter_step_scene_dialogue`. |
| `st1b:func_8010915C` (proposed) | `Flutter_begin_actor_talk_turn` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E92C[0]`, reached after the interaction check in `func_801093EC`. `func_80031BEC` measures heading change toward the player. Entry 0 in `D_8010E92C` saves the heading and animation before the actor turns. Formlint found three byte-identical cast removals; a naming pass cannot change those expressions. |
| `st1b 0x80108E2C` | `Flutter_init_talk_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E8FC[0]`; clears motion fields and saves the heading before starting animation 0. |
| `st1b 0x80108D94` | `Flutter_update_talk_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C600[1]` dispatches `D_8010E8FC`; both calls to `func_8002D320` pass zero delta for record pairs 0x10/0x11 and 0x12/0x13. |
| `st1b 0x80109120` | `Flutter_run_talk_actor_state` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010E908[1]` dispatches the turn, facing and return states in `D_8010E92C` through `f4E0[3]`. |
| `st1b 0x80101400` | `Flutter_check_entry_7_story` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D950[7]`; flags 0x238/0x239 and 0x2A/0x249 select `D_8010D988` and `D_8010DA8C` respectively. |
| `st1b 0x80100E64` | `Flutter_setup_area_6_scene` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D12C`, `D_8010D150`, `D_8010D174` and `D_8010D198` slot 6, selected by `func_80100A6C` via `D_8010D204[7..10]`. |
| `st1b 0x80100C68` | `Flutter_setup_story_area_2` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D1BC[2]` in the chapter 4 and 11 table; list `D_8010D948` and tracked actor release `func_8001E20C` in `src/main/game_8001DDE4.c`. |
| `st1b 0x801014E4` | `Flutter_check_entry_8_story` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D950[8]`; clears 0x22D or calls the actor-row selector `func_8010157C`, then sets flag 0x1FF. |
| `st1b 0x80100CFC` | `Flutter_check_story_area_6_scene` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D1BC[6]` in the chapter 4 and 11 table; the one-time gate is scene flag 0x33. |
| `st1b 0x80100B84` | `Flutter_step_area_1_story` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D1BC[1]`; chapter 4 and 11 area 1 table, with Roll and flag 0x4E traced for chapter 11 in `docs/playthrough/4-maingate-ending.md`, “Stage 27 in chapter 11”. |
| `st1b:func_801021BC` (proposed) | `Flutter_begin_ending_departure` | func | Behaviour (m7-stgsingle2 r1). `func_801022D4` state 4; installs `st1b:D_8010DF28` and its actor rows. The scene-to-ending transfer is traced in `docs/playthrough/4-maingate-ending.md`. Its only caller, `func_801022D4`, has a refused D16 wide store at `StgRec+0x0C`. The reference rename would pull that function into the changed-range device gate. |
| `st1b 0x80101B30` | `Flutter_cue_0E_place_scene_48_actors` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 0x0E at 0x8010DDB8; links at 0x28–0x34, with delayed mode changes on frames 5, 0x3C and 0x41. |
| `st1b 0x801017E8` | `Flutter_cue_03_update_scene_48_pair` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 3 at 0x8010DD78; scene work links at 0x2C and 0x30. |
| `st1b 0x80101984` | `Flutter_cue_07_update_scene_48_actor` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010DD68`, cue 7 at 0x8010DD98; it accesses only the link to slot 3 at scene work offset 0x30. |
| `st1b:func_80101CB0` (proposed) | `Flutter_step_post_maingate_scene` | func | Behaviour (m7-stgsingle2 r1). Controls the chapter 11 scene in the Flutter. Its body includes a refused D16 access across declared fields. |
| `st1b:func_801022D4` (proposed) | `Flutter_step_ending_departure` | func | Behaviour (m7-stgsingle2 r1). Scene 0x49 leads to the ending. This handler writes a word across the declared byte fields at +0x0C (D16). |
| `st1b:func_80106810` (proposed) | `Flutter_step_facing_dialogue` | func | Behaviour (m7-stgsingle2 r1). D_8010E788[1] steps the player-facing dialogue. Its byte record uses a refused D16 access. |
| `st1b 0x801004B4` | `Flutter_step_scene_dialogue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C574[1]`; message IDs and re-entry request in `text.c`, camera object in `src/main/game_8001DDE4.c`. |
| `st1b 0x80100378` | `Flutter_begin_scene_dialogue` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010C574[0]`; player and camera stores in `text.c`, paired with `Flutter_step_scene_dialogue` at slot 1. |
| `st1b 0x8010026C` | `Flutter_finish_uptown_departure` | func | Behaviour (m7-stgsingle2 r1). Destination stage `STAGE_UPTOWN` in `include/stage_id.h`; request fields and flag write in `st1b/text.c`, and `func_80101250` consumes flag 0x22D. |
| `st1b 0x80101250` | `Flutter_check_uptown_return_scene` | func | Behaviour (m7-stgsingle2 r1). `st1b:D_8010D950[0]`; scene 0x54 call and 0x22D gate shared with `Flutter_finish_uptown_departure`. |
| `st1c 0x80102F50` | `Museum_wait_receptionist_talk` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_8010446C[0]`; interaction target `D_800B5334` and the transitions to slots 1 and 2. |
| `st1c 0x80100234` | `Museum_setup_entry_gallery` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_80103C3C`; area 0 list traced in `docs/pc-playthrough.md`, “The crystal's visitor”. |
| `st1c 0x80103178` | `Museum_step_relic_donation` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_8010446C[2]`; flag pair 0x54B+i and 0x38+i; the donation route in `docs/pc-playthrough.md`, “The crystal's visitor”. |
| `st1c 0x80102FD0` | `Museum_step_receptionist_intro` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_8010446C[1]`; selected by `func_80102F50` while flag 0x40 is clear. |
| `st1c 0x801034C8` | `Museum_step_relic_display` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_801037E4[0x22]`; upper gallery setup spawns kind 0x22 for each flag at 0x38+i and stores i in f0C. The position, heading and message come from that index. |
| `st1c 0x80102E3C` | `Museum_init_receptionist` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_80104478[0]`; slot 1 is the receptionist dispatcher through `D_8010446C` (intro and donation). |
| `st1c 0x801002B0` | `Museum_setup_upper_gallery` | func | Behaviour (m7-stgsingle2 r1). `st1c:D_80103C5C`; kind 0x22 and relic index written to new objects. Area 1 and its score bands are traced in `docs/pc-playthrough.md`, “The crystal's visitor”. |
| `st1d 0x8010F7F0` | `Subcity_step_actor_turn` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80114ED0[4]`; `func_8010F738` chooses the target, and this step advances the 12-bit angle. |
| `st1d 0x8010F6D0` | `Subcity_start_actor_anim_02` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80114ED0[2]`; animation call and state write in `text_8010F180.c`; state 3 moves using the halfword at 0x44. |
| `st1d:func_8011174C` (proposed) | `Subcity_update_key_door` | func | Behaviour (m7-stgsingle2 r1). `D_80114394[53]` (entry 0x80114468). Swfix d8dd48306 and c366ce6c7 change this section; leave the address name until integration. |
| `st1d:func_80111300` (proposed) | `Subcity_update_tile_pair` | func | Behaviour (m7-stgsingle2 r1). `D_80114394[52]` (entry 0x80114464). swfix d8dd48306 and c366ce6c7 change this section. |
| `st1d:func_80112D3C` (proposed) | `Subcity_step_key_count` | func | Behaviour (m7-stgsingle2 r1). D_8011558C[1] increments pending chapter when all keys are present. Live entries 3–5 index beyond the three-word D_801155A0 into D_801155AC. |
| `st1d 0x80112BB0` | `Subcity_step_street_messages` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_8011558C[0]`; `D_80115598` and `D_801155A0` give the three street thresholds and flags. The street-clear flags are traced in `docs/playthrough/4-maingate-ending.md`. |
| `st1d 0x80112ED0` | `Subcity_step_street_sequence_fade` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_8011558C[2]`; flags 0x616–0x618 in `D_801155B8`; main's `func_8001AEF0` applies fade mask 0x10 to SEQ/SEP slot volume. |
| `st1d 0x801118E0` | `Subcity_step_key_door` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[1]`; outer and inner door roles traced in `docs/playthrough/4-maingate-ending.md`, “The east door”. |
| `st1d 0x80111830` | `Subcity_init_key_door` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[0]`; same door table and street flags as `Subcity_step_key_door`; `docs/playthrough/4-maingate-ending.md`, “The east door”. |
| `st1d 0x80111BA8` | `Subcity_wait_key_door_transfer` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[4]`; flag 0x5F read here and set by `Subcity_step_key_door`; `docs/playthrough/4-maingate-ending.md`, “The east door”. |
| `st1d 0x80111BEC` | `Subcity_restore_key_door_node` | func | Behaviour (m7-stgsingle2 r1). `st1d:D_80115000[5]`; indexed tile node store, as in `Stg_tile_restore_tick` at slot 3. |
| `st1e:func_80101E28` (proposed) | `Ending_step_actor_rot_z` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A38[4]`; rotation vector at record +0x54 in `src/main/actor_anim.c` and `StgMove`. Removing the existing `(u16)` cast is a PLAIN MATCH (formlint). |
| `st1e 0x80100530` | `Ending_cue_0A_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0A]`; two actor mode stores in `text.c`. |
| `st1e 0x80100780` | `Ending_cue_11_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x11]`; two actor mode stores in `text.c`. |
| `st1e 0x80100C2C` | `Ending_cue_17_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x17]`; two actor mode stores in `text.c`. |
| `st1e 0x80100C64` | `Ending_cue_18_place_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x18]`; actor coordinate and mode stores in `text.c`. |
| `st1e 0x80101B5C` | `Ending_move_actor_forward_slow` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A24[1]`; speed argument to `func_8002FEA4` in `text.c`. |
| `st1e 0x8010061C` | `Ending_cue_0D_advance_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0D]`; actor state and flag stores in `text.c`. |
| `st1e 0x80101BAC` | `Ending_turn_and_move_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A24[3]`; motion offsets in `StgMove`, and `func_8002FEA4` in `src/main/game_8002D004.c`. |
| `st1e 0x801006E0` | `Ending_cue_0F_place_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0F]`; actor position, heading and mode stores in `text.c`. |
| `st1e 0x80101CB8` | `Ending_init_entry_mode_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A4C[0]`; scale and colour stores and call to `func_80101E3C`. |
| `st1e 0x801004F8` | `Ending_cue_09_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x09]`; two actor mode stores in `text.c`. |
| `st1e 0x80101AF0` | `Ending_init_forward_actor` | func | Behaviour (m7-stgsingle2 r1). Init call in `func_80101C74`; the actor's movement table is `st1e:D_80104A24`. |
| `st1e 0x80100720` | `Ending_cue_10_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x10]`; initial mode stores and delayed state advance in `text.c`. |
| `st1e 0x801002F0` | `Ending_start_scene` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010440C[11]` selects `D_801043D4`; transition 0x4C and the observed Roll-and-credits route in `docs/pc-ahead.md`. |
| `st1e 0x80101CF8` | `Ending_start_actor_anim_02_at_3B` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A38[0]`; `func_800322A8` selects animation and entry in `src/main/actor_anim.c`. |
| `st1e 0x80100568` | `Ending_cue_0B_advance_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0B]`; initial flag clear and state advance in `text.c`. |
| `st1e 0x80100998` | `Ending_cue_14_start_actor_pair` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x14]`; flag, coordinate and delayed mode writes in `text.c`. |
| `st1e 0x80100A14` | `Ending_cue_15_reposition_actors` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x15]`; coordinate, heading and mode stores in `text.c`. |
| `st1e 0x80100E60` | `Ending_cue_1B_set_actor_pose` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x1B]`; entry request and actor stores in `text.c`. |
| `st1e:func_801005B0` (proposed) | `Ending_cue_0C_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0C]`; initial mode assignments and later state advance in `text.c`. Removing either of two existing `(u8)` casts is a PLAIN MATCH (formlint). |
| `st1e:func_80101E3C` (proposed) | `Ending_run_actor_entry_mode` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104A4C[1]` and call from the initial state; `func_8002F9C4` uses `ENTRY_TABLE_STAGE` in `src/main/game_8002D004.c`. The existing call passes the address of the first byte where the callee expects the record (extentlint); the form needs a separate change. |
| `st1e 0x801008F0` | `Ending_cue_13_set_actor_flags` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x13]`; six flag writes at frame zero in `text.c`. |
| `st1e 0x801003A0` | `Ending_cue_07_place_actor` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x07]`; entry request, fixed-point coordinate stores and actor flag writes in `text.c`. |
| `st1e 0x801022F0` | `Ending_step_actor_anim_10` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80104E1C[0]`; `func_80102698` gates the actor position and animation updates on the f0D byte. |
| `st1e 0x80101EC4` | `Ending_step_actor_pose` | func | Behaviour (m7-stgsingle2 r1). `st1e:D_80103DAC` object loop; `D_80104A4C` state dispatch, `func_80030150` and animation steps in `src/main/actor_anim.c`. |
| `st1e 0x80100664` | `Ending_cue_0E_set_actor_modes` | func (proposed) | Behaviour (m7-stgsingle2 r1). `st1e:D_8010496C[0x0E]` sets three modes and advances one actor later. `formlint` matched two cast removals. The naming pass leaves the body as written. |
| `st1e 0x80102AFC` | `Ending_chain_actor_anim_01` | func | Behaviour (m7-stgsingle2 r1). Ending object animation table `st1e:D_801052D4[0]` and the three animation starts in `text_80102AFC.c`. |
| `st1e 0x80102ED8` | `Ending_queue_fixed_shadow` | func | Behaviour (m7-stgsingle2 r1). Ending object table at `st1e:0x8010418C`; `func_8002CA10` queues the position for `Shadow_draw_queued_quad` in `src/main/game_8002C794.c`. |
| `st1e 0x80102E4C` | `Ending_init_shadow_position` | func | Behaviour (m7-stgsingle2 r1). One-time call from `Ending_queue_fixed_shadow`; selected D_801052EC triplet in `text_80102AFC.c`. |
| `st1e 0x80102C04` | `Ending_step_actor_anim_04` | func | Behaviour (m7-stgsingle2 r1). Ending object animation table `st1e:D_801052D4[2]`; pose setup in `src/main/actor_anim.c:func_80032304`. |
| `st1e 0x80100C9C` | `Ending_cue_19_toggle_actor_motion` | func | Behaviour (m7-stgsingle2 r1). Cue 0x19 of D_8010496C times motion flag f0D in the two linked actors and switches the f30 actor to mode 4. |
| `st1e 0x8010238C` | `Ending_step_actor_anim_11` | func | Behaviour (m7-stgsingle2 r1). Slot 1 of D_80104E1C starts animation 0x11 and uses the animation byte to time motion gating and X movement. |
| `st1e 0x8010258C` | `Ending_step_actor_anim_13` | func | Behaviour (m7-stgsingle2 r1). Slot 3 of D_80104E1C chains animations 0x13 to 0x15 at animation-byte values 0x18 and 0x0B. |
| `st1e 0x8010043C` | `Ending_cue_08_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). Cue 0x08 of D_8010496C requests entry 1 and sets linked modes 0, 0 and 2 before advancing the f2C actor at frame 0xBA. |
| `st1e 0x80100ED4` | `Ending_step_script_close` | func | Behaviour (m7-stgsingle2 r1). Final cue 0x1C of D_8010496C sequences CD work and effects through f05, then advances f04. |
| `st1e 0x80100A90` | `Ending_cue_16_set_actor_modes` | func | Behaviour (m7-stgsingle2 r1). Cue 0x16 of D_8010496C requests entry 1, sets three linked actors' modes and advances the f28 actor at frame 0x78. |
| `st1e 0x801007B8` | `Ending_cue_12_spawn_effects` | func | Behaviour (m7-stgsingle2 r1). Cue 0x12 of D_8010496C requests entry 2 and attempts eleven kind 0x2A effect allocations. |
| `st1e 0x80102468` | `Ending_step_actor_anim_12` | func | Behaviour (m7-stgsingle2 r1). Slot 2 of D_80104E1C starts animation 0x12 and gates the motion update through f0D. |
| `0x8005851C` | `Moji_cmd_D1_patch_weapon_text` | func | Behaviour (m7-restorename1 r1). Parse table D_8008A91C slot 0xD1. Patches the next eight script bytes with a template selected by the weapon row. |
| `0x8005861C` | `Moji_cmd_D4_call_by_weapon_row` | func | Behaviour (m7-restorename1 r1). Parse table D_8008A91C slot 0xD4. Pushes the parse return position and calls one of three labels selected by the weapon row. |
| `0x80058740` | `Moji_draw_D4_call_by_weapon_row` | func | Behaviour (m7-restorename1 r1). Draw table D_8008AAC4 slot 0xD4. Pushes the draw return position and calls the label selected by the parser. |
| `0x8005C75C` | `Hud_life_gauge_check_idle` | func | Behaviour (m7-restorename1 r1). D_8008D7B4 slot 0. Tracks frame and stationary counts against saved player coordinates and closes the gauge on timeout. |
| `0x8005D528` | `Hud_life_gauge_close` | func | Behaviour (m7-restorename1 r1). Starts the six-step closing animation for an open or opening life gauge when the record allows it. |
| `0x800402C4` | `Actor_try_walk_forward` | func | Behaviour (m7-restorename1 r1). Starts Actor_action_walk when the held inputs meet both the +0x124 and +0x134 masks and clears the reverse direction byte. |
| `0x8004030C` | `Actor_try_walk_backward` | func | Behaviour (m7-restorename1 r1). Starts Actor_action_walk with the reverse direction byte set when held or edge inputs meet the +0x126 and +0x134 masks. |
| `0x80033D80` | `Actor_pose_compose` | func | Behaviour (m7-restorename1 r1). Copies the input matrix to POSE_MAT, applies the supplied rotation and translation, and copies the composed matrix to the output. |
| `0x80017210` | `Actor_step_pool_60` | func | Behaviour (m7-restorename1 r1). Dispatches eligible class-0x60 pool records during Game_step_frame. Kinds below 0x80 use the table from scratchpad +0x60. The others use D_80089820. |
| `st13 0x80108090`, `st0e 0x8010C968`, `st14 0x80104058` | `Stg_row_spawn_walk` (were `func_80108090`, `func_8010C968`, `func_80104058`); `slot` (the 0xE0 record, was `r`) | func / locals | behaviour (m7-cgenfam2 r1, MATCHING family): walks the spawn-row list of `table` and makes an object per row of kind 0x20 / 0x60 (actor pools) or 0xE0 (func_80031734), the scene flags of rec f2C/f30/f34 skipping rows; the name was the header inline it replaces. [m7-cgenfam2 r1](naming-log.md#m7-cgenfam2-r1) |
| `0x80047C64` | `Effect_scale_spray_phase` (was `func_80047C64`) | func | Linked D_8008A708[3]. Entered via the scale effect’s 0xFF setup path, and forwards to the timing step. |
| `0x80047C84` | `Effect_scale_spray_init` (was `func_80047C84`) | func | The 0xFF setup branch in func_80047354 calls this just before StgFx_spray. Loads row 0 from D_8008A6C8. |
| `0x80047CD8` | `Effect_scale_spray_step` (was `func_80047CD8`) | func | Effect_scale_spray_phase calls it. Reloads the next timing row from D_8008A6C8 and frees the effect on a zero duration. |
| `0x8005E9F8` | `Map_draw_marker_frame` (was `func_8005E9F8`) | func | Map_stage_marker_draw passes the square behind the marker. Sets RGB 0x80 and command 0x2A on the flat quad before linking it. |
| `0x80015840` | `Game_spawn_state` (was `func_80015840`) | func | Linked D_80082114[2]. Calls the spawn-position helper and stage initializer in sub-step 0, then runs func_80038648 and func_8001F3C8 before selecting normal play. |
| `0x80057924` | `Moji_cmd_C4_charge_count_fee` (was `func_80057924`) | func | Linked parser table D_8008A91C[0xC4]. Calls Game_zenny_add with the negated difference fee shown by Moji_draw_C5_write_count_fee, or the other fee selected by its operand. |
| `0x80050808` | `Map_wall_probe_step_x` (was `func_80050808`) | func | func_8004F44C uses it for the default x-axis step probe. It tests the magnitude against scratchpad 0xD0 and the direction against bits 1 or 0 at 0xFF. |
| `0x800508BC` | `Map_wall_probe_step_z` (was `func_800508BC`) | func | func_8004F44C uses it for the default z-axis step probe. Scratchpad 0xD4 supplies the distance and bits 3 or 2 at 0xFF gate the sign. |
| `0x80050970` | `Map_wall_probe_step_y` (was `func_80050970`) | func | func_8004F44C uses it for the default y-axis step probe. Scratchpad 0xD2 supplies the distance and bits 5 or 4 at 0xFF gate the sign. |
| `0x8005ECE0` | `Start_select_main_step` (was `func_8005ECE0`) | func | Linked D_8008DBB0[1]. Reads the answered choice after drawing the status strip, or opens steps 7 and 8 on Select and Start respectively. Step 7 is Start_confirm_return_to_title. |
| `0x8001D990` | `Scene_step_transition` (was `func_8001D990`) | func | Game_play_state calls it on each play-state frame. D_80088FA8 provides the stage entry hooks, and D_80089024 dispatches the current D_800C4C48 scene mode, including the door transition. |
| `0x8005C0E4` | `Moji_write_two_digits` (was `func_8005C0E4`) | func | Moji_draw_CD_write_number_glyphs supplies command + 8 for a small decimal value. Looks up the two digits in D_8008D028 and substitutes 0x4F for a leading zero. |
| `0x8005FAE4` | `Start_choice_show_message` (was `func_8005FAE4`) | func | Start_step_choice_menu sends choices 5–11 and 13 here with START_TEXT entries 0x45–0x47 in state byte 5. The handler checks Start_choice_flag_offsets and opens the caller’s message. |
| `0x80017528` | `Actor_step_pool_E0` (was `func_80017528`) | func | Game_step_frame calls this update directly. Actor-pool initialization in game_8002D004.c assigns D_800BF118 the 0xE0 slot identifiers. Dispatches by kind through the stage table at scratchpad +0x6C. |
| `0x80017478` | `Actor_step_pool_C0` (was `func_80017478`) | func | Game_step_frame calls this update directly. Actor-pool initialization in game_8002D004.c assigns D_800A2D08 the 0xC0 slot identifiers. Dispatches by kind through the stage table at scratchpad +0x68. |
| `0x800173B4` | `Effect_step_main_pool` (was `func_800173B4`) | func | Game_step_frame calls this update directly. Actor-pool initialization in game_8002D004.c assigns D_800A3B40 the 0x80 slot identifiers. The kind filter selects main effects, with D_80089858[0x88..0x8A] reaching the effect dispatchers in game_80047318.c. |
| `0x80017154` | `Actor_step_pool_10` (was `func_80017154`) | func | Game_step_frame calls this update directly. Actor-pool initialization in game_8002D004.c assigns D_800BFB20 the 0x10 slot identifiers. Dispatches by kind through D_80089820. |
| `0x8001CF98` | `Cd_ring_read_start` (was `func_8001CF98`) | func | CD ring reader func_8001BB4C calls it in state 2. Sets the file LBA/size and empty-ring state, installs Cd_ready_cb_ring and issues ReadN with the position parameter. |
| `0x80029A38` | `Actor_draw_pools_10C` (was `func_80029A38`) | func | The frame renderer func_80027678 calls it for the two 0x10C-byte actor pools. Dispatches visible slots through D_800898D0, whose targets draw their primitives from the supplied position. |
| `0x80029B10` | `Actor_draw_pool_48` (was `func_80029B10`) | func | The next pass of func_80027678, using the same renderer table for the 64 0x48-byte slots at D_800A3B40. |
| `0x80029B94` | `Actor_draw_pool_50` (was `func_80029B94`) | func | The next pass of func_80027678, using the same renderer table for the 32 0x50-byte slots at D_800BF118. |
| `0x80051A78` | `Stage_trigger_request_scene` (was `func_80051A78`) | func | Called by func_80050C2C on matching stage triggers before preparing the normal transfer. Dispatches scene requests 0x1B, 0x18 and 0x27 by kind and event flag. |
| `0x80023C08` | `Map_draw_visible_models` (was `func_80023C08`) | func | func_800238B4 calls it at linked address 0x80023BC8 after preparing the view. Map_cell_cull sets the bits in the two 64-word maps. func_80024BAC and func_800267AC visit the set bits and dispatch the model draws by scaled depth. |
| `0x80042A40` | `Weapon_step_special_recoil` (was `func_80042A40`) | func | Weapon_special_handlers slot 3 at linked entry 0x8008A098. Starts negative forward speed at the row attack frame and passes the decaying speed to Actor_move_local. Clears the weapon request when its animation ends. |
| `0x80036D40` | `Chase_step_toward_object` (was `func_80036D40`) | func | Nearobj_pick_nearest steps four 0x14-byte records in D_8009A300. The routine resolves the stored object ID, steers the slot toward that object, checks collisions and signals arrival through the stored word. The native fixture checks the full step, half-step collision probe and arrival flag. |
| `0x8005C868` | `Hud_weapon_charge_dispatch` (was `func_8005C868`) | func | The HUD frame handler passes record 1 every frame. D_8008D7C0 has one entry, the normal weapon charge updater. |
| `0x8005C8A4` | `Weapon_refill_normal_row_one` (was `func_8005C8A4`) | func | D_8008D7C0 slot 0. While normal weapon row 1 is selected, restores its +0x4FA halfword to its configured maximum on the HUD timer. Actor_try_weapon_request gates firing on that halfword; func_80035724 spends it on weapon effects. |
| `0x8005DAEC` | `Weapon_charge_selected_special` (was `func_8005DAEC`) | func | The B3 parser opcode increases the menu-selected special weapon charge by 16; the B5 predicate probes the same value. Player_work +0x172 indexes the row copied into the equipped special slot by func_8001F3C8. The table caps +0x4FA, which func_8005CCF4 draws and Actor_try_weapon_request checks before firing. |
| `0x800561E8` | `Moji_cmd_B3_wait_weapon_charge` (was `func_800561E8`) | func | MojiCmdFn opcode 0xB3 at linked entry 0x8008ABE8. Waits for Weapon_charge_selected_special to report full and then skips the opcode byte. |
| `0x80036B40` | `Fog_restore_stage` (was `func_80036B40`) | func | Restores the fog from the D_800BC7F8 copy written by the stage environment setup func_800371A0. Sets GTE far colour and near distance and copies the record to D_8009A350. |
| `0x80036A78` | `Fog_set_depth_limit` (was `func_80036A78`) | func | Writes the same scratchpad halfword +0x76 that the three adjacent fog setup routines fill with their depth limits. |
| `0x80019D18` | `Music_start_area_sequence` (was `func_80019D18`) | func | The stage-entry and START-return paths in game_800155A4.c call it. Runs the stage hook from D_800823A0 and queues the sequence selected by the D_80082320 table and entry point. |
| `0x8005C720` | `Hud_life_gauge_dispatch` (was `func_8005C720`) | func | The HUD frame handler passes record 0 immediately before Hud_draw_life_gauge. Dispatches through D_8008D7B4 by the mode byte. |
| `0x800476A4` | `Effect_scale_draw_step` (was `func_800476A4`) | func | Slot 1 of D_8008A708 for effect kind 0x88. Runs the D_8008A718 scale substate and submits a positioned shape through func_800341BC. |
| `0x80047BD8` | `Effect_scale_release` (was `func_80047BD8`) | func | Slot 2 of D_8008A708 for effect kind 0x88. Forwards the record to func_80031988, the 0x48-byte pool release. |
| `0x8003C418` | `Actor_mode_step` (was `func_8003C418`) | func | Player_step_input calls it after assigning input to each live record. D_80089F94 selects the mode, followed by animation request and advancement for both channels. |
| `0x8003C7B0` | `Actor_mode_init` (was `func_8003C7B0`) | func | Linked D_80089F94[0]. Clears the actor’s state, sets mode 1, then calls Actor_anim_request and Actor_anim_select. |
| `0x80061840` | `Start_load_bar_targets` (was `func_80061840`) | func | The START-DOWN handler func_80060618 loads widths before Start_buster_bars_blend draws mode 1. The five picks in Player_work +0x4F4..0x4F8 select columns in D_8008D7E8, with 0xFF marking an empty bar. |
| `0x800485E4` | `Scene_door_dispatch` (was `func_800485E4`) | func | Door transition in the second-door trace recorded in docs/naming.md. The linked D_80089024 points here, then scene byte +4 selects a phase from D_8008A778. |
| `0x80048620` | `Scene_door_phase0` (was `func_80048620`) | func | Linked D_8008A778[0]. Sets player flags, waits for readiness, selects the transfer camera script and advances to Scene_door_phase1. |
| `0x8002D004` | `Actor_texture_select_cells` (was `func_8002D004`) | func | m7-mainname3 r1. Actor_frame_update supplies the signed cell bytes at actor offsets +0x168 and +0x169. The six-column grid supplies the U/V offsets for the two texture blocks. |
| `0x8002D0D0` | `Actor_texture_apply_uv_offset` (was `func_8002D0D0`) | func | m7-mainname3 r1. Actor_texture_select_cells passes each packed U/V offset. The 0x20- and 0x28-byte packet halves use the POLY_FT3 and POLY_FT4 texture-word offsets, with reads from the base copies of each list. |
| `0x80019A70` | `Music_set_stage13_sequence` (was `func_80019A70`) | func | Linked D_800823A0[0x13]. Updates entry 11 in the linked stage 0x13 table at 0x800822C0 based on scene flag 0x1E1. |
| `0x80019AE0` | `Music_set_stage1B_sequence` (was `func_80019AE0`) | func | Linked D_800823A0[0x1B]. Updates entry 6 in D_8008220C, the sequence table also used by stage 0x1B. |
| `0x80019B14` | `Music_set_stage1D_sequence` (was `func_80019B14`) | func | Linked D_800823A0[0x1D]. Updates one entry in Music_stage1D_sequences before func_80019C20 or the current-stage hook looks up the requested or current sequence. |
| `0x80082314` | `Music_stage1D_sequences` (was `D_80082314`) | data | Linked D_80082320[0x1D]. The music hook writes the sequence ID or the no-sequence value; the music update reads the table at the stage entry index. |
| `0x80060F84` | `Buster_sort_parts_by_stat1` (was `func_80060F84`) | func | Moji_cmd_97_choice_select, command 0xEA and cursor 1. Sorts player +0x454 descending by signed row byte +4 in D_8008FE60, the same column used by the buster bars. |
| `0x80061064` | `Buster_sort_parts_by_stat2` (was `func_80061064`) | func | Moji_cmd_97_choice_select, command 0xEA and cursor 2. Sorts player +0x454 descending by signed row byte +5 in D_8008FE60, the same column used by the buster bars. |
| `0x80061144` | `Buster_sort_parts_by_stat3` (was `func_80061144`) | func | Moji_cmd_97_choice_select, command 0xEA and cursor 3. Sorts player +0x454 descending by signed row byte +6 in D_8008FE60, the same column used by the buster bars. |
| `0x80061224` | `Buster_sort_parts_by_stat4` (was `func_80061224`) | func | Moji_cmd_97_choice_select, command 0xEA and cursor 4. Sorts player +0x454 descending by signed row byte +7 in D_8008FE60, the same column used by the buster bars. |
| `0x80061640` | `Start_buster_bars_add_equipped` (was `func_80061640`) | func | Start_buster_bars_sum passes the equipped part from player record +0x450. Adds that row’s four stat bytes to the current bar targets. |
| `0x80061740` | `Start_buster_bars_add_preview` (was `func_80061740`) | func | Start_buster_bars_sum passes the equipped or highlighted part depending on window and pad state. Adds the row’s stat bytes to the alternate targets used by Start_buster_bars_blend. |
| `0x80015634` | `Game_init_state` (was `func_80015634`) | func | Slot 0 of D_80082114. Chooses new-game initialization or saved-work restore, prepares system state and advances to slot 1. |
| `0x80015734` | `Game_entry_state` (was `func_80015734`) | func | Slot 1 of D_80082114. Applies entry flags, places the player from D_800C3558 when enabled, runs Stage_main_step and enters state 2. |
| `0x80015EE8` | `Player_place_at_spawn` (was `func_80015EE8`) | func | Game_entry_state and the two following state handlers use this helper to copy the SpawnRec coordinates and heading into the player pose, fixed-point pose and kind-3 saved pose. |
| `0x80016BC0` | `Game_update_play_time` (was `func_80016BC0`) | func | The main loop calls this once per iteration. The status display reads the D_800C1B1C frame count with divisors 108000 and 1800 for hours and minutes. |
| `0x80016BF4` | `Game_check_soft_reset` (was `func_80016BF4`) | func | The main loop calls this on each iteration. PadState.now bits 0 and 3 (SELECT and START) advance the hold timer. At the threshold it schedules the same title task as the START menu confirmation. |
| `0x800333A0` | `Actor_pose_stack_reset` (was `func_800333A0`) | func | Actor_pose_build resets this before traversing bones. Sets the current stack address to its empty position at D_800BC728. |
| `0x800333B4` | `Actor_pose_stack_push` (was `func_800333B4`) | func | Actor_pose_build saves the parent transform before visiting child bones. Decrements the pose stack address by the matrix size and copies the matrix. |
| `0x8003340C` | `Actor_pose_stack_pop` (was `func_8003340C`) | func | Actor_pose_build restores the parent transform between branches. Copies the top matrix then advances the pose stack address. |
| `0x80098A80` | `Actor_pose_stack_top` (was `D_80098A80`) | data | Actor_pose_stack_reset sets it to the empty stack address. Actor_pose_stack_push and Actor_pose_stack_pop track the current PS1 matrix address here. |
| `0x800554E4` | `Moji_cmd_9D_scroll_after_delay` (was `func_800554E4`) | func | m7-mainname3 r1. D_8008A91C[0x9D]. Reads the delay from the script and adjusts lineh until the total scroll distance is reached. |
| `0x80059D20` | `Moji_cmd_E7_call_stock_choice` (was `func_80059D20`) | func | m7-mainname3 r1. D_8008A91C[0xE7]. Uses the stock choices built by opcode 0xE6 to compute the missing amount, write it to the script and call the corresponding text in D_8008CE5C. |
| `0x80059E24` | `Moji_draw_E7_call_stock_choice` (was `func_80059E24`) | func | m7-mainname3 r1. D_8008AAC4[0xE7]. Pushes the draw return position and calls the same text as the parser handler. |
| `0x8005721C` | `Moji_cmd_BC_try_pay_list_price` (was `func_8005721C`) | func | m7-mainname3 r1. D_8008A91C[0xBC] selects an item in the answer list, uses the affordability test on the price table when the scene flag allows and records success. |
| `0x80058788` | `Moji_cmd_D7_choice` (was `func_80058788`) | func | m7-mainname3 r1. D_8008A91C[0xD7]. Pairs with Moji_draw_D7_choice_cursor and increments the choice-record count. |
| `0x80058EA0` | `Moji_cmd_DD_list_choice` (was `func_80058EA0`) | func | m7-mainname3 r1. D_8008A91C[0xDD]. Pairs with Moji_draw_DD_list_cursor and resets the marked list answer. |
| `0x800563A8` | `Moji_draw_B6_select_list_entry` (was `func_800563A8`) | func | D_8008AAC4[0xB6]. Reads the selected answer from the scrolled list, updates the result consumed by Moji_cmd_C1_call and optionally requests text. |
| `0x800570B0` | `Moji_cmd_B9_request_text_if_choice` (was `func_800570B0`) | func | D_8008A91C[0xB9]. Compares the answer at D_80098A58 against its first operand. Requests text in the same two ways as Moji_cmd_99_text_request. |
| `0x80057184` | `Moji_cmd_BB_request_text_if_var` (was `func_80057184`) | func | D_8008A91C[0xBB]. Tests the selected byte variable through D_8008D0D4, then requests text as Moji_cmd_99_text_request does. |
| `0x80057744` | `Moji_cmd_C2_branch_on_counts` (was `func_80057744`) | func | D_8008A91C[0xC2]. Equal and unequal counts select different script entries. A selected entry is resolved through the message tables also used by Moji_cmd_C3_branch_on_funds. |
| `0x800579D8` | `Moji_draw_C5_write_count_fee` (was `func_800579D8`) | func | D_8008AAC4[0xC5]. Prints ten times the count difference via Moji_write_number, the amount charged by command 0xC4 for operand zero. |
| `0x8001A744` | `Sound_voice_start` (was `func_8001A744`) | func | Sound_command_start_voices calls it for each eligible voice. Sets volume and tone attributes, records priority and calls SpuSetKeyOnWithAttr. |
| `0x8001A834` | `Sound_voice_can_start` (was `func_8001A834`) | func | `Sound_command_start_voices` checks each command against the active voice priority and positional distance limits before calling `Sound_voice_start`. |
| `0x80066D60` | `Card_show_unavailable_step` (was `func_80066D60`) | func | D_8008FD20 slot 2, entered on a missing card from Card_probe or the card file operations. Displays the D_8008CB04 message for the current card. |
| `0x8006779C` | `Card_show_no_saves_step` (was `func_8006779C`) | func | D_8008FD20 slot 6, selected for the load screen after five missing-file results. Displays the D_8008CAD8 message for the current card. |
| `0x80066E48` | `Card_show_no_space_step` (was `func_80066E48`) | func | Slot 3 of D_8008FD20. Card_slot_save_load selects it for Card_file_write result 2. The slot scan selects it if all five reads return 2, which Card_file_read uses for a missing file without enough free blocks. |
| `0x80067884` | `Save_slots_init` (was `func_80067884`) | func | The save screen calls it at entry and Card_load_slots calls it before loading. Calls Save_header_build and restores the five 0x180-byte slot records and their display buffers to defaults. |
| `0x80047318` | `Effect_88_dispatch` (was `func_80047318`) | func | func_800173B4 indexes D_80089858 by the effect kind. Kind 0x88 resolves to 0x80089A78. Byte +8 of the record selects the handler from D_8008A708. |
| `0x80047D9C` | `Effect_radial_dispatch` (was `func_80047D9C`) | func | Kind 0x89 of D_80089858 resolves to 0x80089A7C. The three phase entries in D_8008A724 initialize, draw or release the radial effect. |
| `0x80047DD8` | `Effect_radial_init` (was `func_80047DD8`) | func | Entry 0 of D_8008A724. Loads eight randomized arm yaws relative to the player, then advances to Effect_draw_radial_lines. |
| `0x80048268` | `Effect_radial_release` (was `func_80048268`) | func | Entry 2 of D_8008A724. Requests sound 0x8F and returns the record to the effect pool. |
| `0x800482A8` | `Effect_radial_check_gate` (was `func_800482A8`) | func | Called by Effect_radial_init and Effect_draw_radial_lines. Tests the mask pair in the order selected by byte +3 and advances the effect to release when the player state or selected mask clears. |
| `0x80048354` | `Effect_8A_dispatch` (was `func_80048354`) | func | func_800173B4 indexes D_80089858 by the effect kind. Kind 0x8A resolves to 0x80089A80 and this dispatcher uses the phase byte to index D_8008A76C. |
| `0x80048390` | `Effect_8A_init_rows` (was `func_80048390`) | func | Slot 0 of D_8008A76C. Sets up effect 0x8A, selects the first row by variant and enters state 1. |
| `0x80048484` | `Effect_8A_step_rows` (was `func_80048484`) | func | Slot 1 of D_8008A76C. Advances the selected timed row list and hands off to release on the 0x80 marker. |
| `0x800485C4` | `Effect_8A_release` (was `func_800485C4`) | func | Slot 2 of D_8008A76C, where Effect_8A_step_rows sends the effect on completion. Calls func_80031988 to release its pool slot. |
| `0x80060C70` | `Start_confirm_return_to_title` (was `func_80060C70`) | func | m7-mainname3 r1. D_8008DBB0[7]. The second affirmative answer hands control to the title task func_80013420 through func_80012F78, the same task installed by the title restart path. |
| `0x8005FFBC` | `Start_choice_show_if_unlocked` (was `func_8005FFBC`) | func | m7-mainname3 r1. Start_step_choice_menu choices 14 through 17. Tests three flags per choice, opens message 0x47 when any is set and returns to the choice list. |
| `0x80061320` | `Buster_levels_rebuild` (was `func_80061320`) | func | Moji shop and inventory swap commands call it after changes to equipped parts. Reads the same part rows as Start_buster_bars_sum and writes the four capped sums in Player_work. |
| `0x8002694C` | `Model_draw_sections_mode3` (was `func_8002694C`) | func | Handler 2 of mode 3 in D_80089890, at slot 14. Uses the scratchpad coordinate comparisons to select side sections, gates section 6 at the depth limit and calls func_80026B04 for each selected entry. |
| `0x80025748` | `Model_draw_sections_mode2` (was `func_80025748`) | func | Handler 2 of mode 2 in D_80089890, at slot 10. Uses the scratchpad coordinate comparisons to select side sections, gates section 6 at the depth limit and calls func_80025900 for each selected entry. |
| `0x80024D4C` | `Model_draw_sections_mode1` (was `func_80024D4C`) | func | Handler 2 of mode 1 in D_80089890, at slot 6. Uses the scratchpad coordinate comparisons to select side sections, gates section 6 at the depth limit and calls func_80024F30 for each selected entry. |
| `0x80023CF0` | `Model_draw_sections_mode0` (was `func_80023CF0`) | func | Handler 2 of mode 0 in D_80089890, at slot 2. Uses the scratchpad coordinate comparisons to select side sections, gates section 6 at the depth limit and calls func_80023EA8 for each selected entry. |
| `0x8003A538` | `Light_stage_models` (was `func_8003A538`) | func | Stage_idx_hed_init calls it after resetting scene lighting. Sets the GTE colour and light matrices and reads the six list headers per STAGE_HED block and passes their items to func_8003A918. |
| `0x8003A744` | `Light_fixed_models` (was `func_8003A744`) | func | Support_screen_state calls it to set GTE lighting and traverse the six fixed lists at DRAW_LIST_FIRST. Shares the primitive-lighting item handler func_8003A918 with Light_stage_models. |
| `0x8003CBF8` | `Actor_action_walk` (was `func_8003CBF8`) | func | Action table D_80089FA4[1]. The forward and backward input handlers select direction, and Actor_move_local moves along the facing using signed speed. Requests animation 0xC or 0xD and footstep sound 0x90. |
| `0x8003F288` | `Actor_action_hold_saved_pose` (was `func_8003F288`) | func | D_80089FA4[0xF]. Copies the current pose to the prior-frame fields and reloads savedFix, savedPos and savedRot at their offsets in PL_WORK. The last phase enters Actor_action_reel_from_hit. |
| `0x80020A4C` | `Map_window_draw` (was `func_80020A4C`) | func | Called by func_800238B4 for scene draw mode 1. Culls the nonzero tiles in the scratchpad window via Map_cell_cull, clears the overlapping bitmap bits and drains the draw queue. |
| `0x80015FE8` | `Start_menu_state` (was `func_80015FE8`) | func | D_80082114[4] is the START path out of Game_play_state. Its per-frame dispatcher func_8005EC34 reaches Start_choice_list_step through D_8008DBB0. |
| `0x80016528` | `Map_view_state` (was `func_80016528`) | func | D_80082114[7] is the SELECT path when the stage map flag is set. Calls Map_view_reset and Map_view_update, then resumes play on a close input. |
| `0x8001663C` | `Island_map_screen_state` (was `func_8001663C`) | func | D_80082114[8] is the other SELECT path out of Game_play_state. Stages CD files and runs Island_map_reset and Island_map_step. |
| `0x800534E0` | `Contact_carry_position` (was `func_800534E0`) | func | Contact_move_target and func_80051F08 call it to apply object translation and the rotated offset to the previous position. |
| `0x8005A634` | `Moji_cmd_EC_swap_answers` (was `func_8005A634`) | func | Parse table D_8008A91C slot 0xEC. Marks one answer, exchanges it with the next answer confirmed in D_800B5604, and rebuilds the Buster levels. |
| `0x80098851` | `Moji_answer_marked_index` (was `D_80098851`) | data | Moji_cmd_EC_swap_answers stores the marked answer index (0xFF for none). The answer draw handler tests it to shade that row. |
| `0x800572C8` | `Moji_cmd_BD_apply_shop_price` (was `func_800572C8`) | func | Parse table D_8008A91C slot 0xBD. Charges the selected item price through Game_zenny_add and applies the item effect, or credits a quarter price under flag 0x2EE. |
| `0x80057574` | `Moji_draw_C0_write_price` (was `func_80057574`) | func | Draw table D_8008AAC4 slot 0xC0. Writes the selected answer’s price with Moji_write_number, using the alternate table when D_80098850 is set and a quarter price under flag 0x2EE. |
| `0x800576C4` | `Moji_cmd_C1_call` (was `func_800576C4`) | func | Parse table D_8008A91C slot 0xC1. Pushes the parse return position and branches to the selected text in D_8008CBA4, paralleling Moji_draw_C1_call. |
| `0x800577FC` | `Moji_cmd_C3_branch_on_funds` (was `func_800577FC`) | func | Parse table D_8008A91C slot 0xC3. Uses the Zenny check and fade level to select one of three text entries or skip the command for entry 0xFF. |
| `0x8003FE1C` | `Actor_action_choose_followup` | func | Behaviour (m7-restorename1 r1). D_80089FF8[4] runs after collision and tries weapon, jump and directional action starters for the pending input. |
| `0x8003E6B0` | `Actor_action_slide_from_hit` | func | Behaviour (m7-mainname1 r1). D_80089FA4[0xB] via Actor_action_step; Actor_hit_reaction_start picks this slot for a surviving grounded actor without heavy-hit flags. The handler slows the signed local speed to zero. |
| `0x8004E304` | `Map_classify_wall_box` | func (proposed) | Behaviour (m7-mainname1 r1). D_8008AA24 slots 0 and 1. The classifier's code selects two diagonal comparison bits after a bounds test. Rename reaches shared collision fixtures. |
| `0x80053158` | `Contact_carry_actor (proposed)` | func (proposed) | Code: Actor_frame_update actions 1 and 2 apply translation and yaw change from the stage record at actor +0xC0. Overlay callers remain on the address name. |
| `0x80030628` | `Actor_probe_player_direction (proposed)` | func (proposed) | Code: func_80030604 supplies actor yaw; RotTrans and the axis comparisons produce the direction bits. Callers include shl_09 and other overlays. The shared overlay callers retain the address name. The old-style definition needs separate form-lint support before a body edit. |
| `0x80060B00` | `Start_pad_layout_step` | func | Code: D_8008DBB0[6], reached via L1 from START; it applies D_800C1B64 with Actor_pad_masks_load. |
| `0x80060248` | `Start_buster_bars_begin_blend` | func | Behaviour (m7-mainname1 r1). The START routines call it before Start_buster_bars_blend. It stores the displayed values in the blend's source cells and starts the timer. |
| `0x8006147C` | `Start_buster_bars_sum` | func | Behaviour (m7-mainname1 r1). Start_buster_bars_draw calls it before blending. The slots at Player_work +0x450 hold equipped buster parts (docs/pc-ahead.md, Equipment fields); func_80061640 and func_80061740 add the parts' stats. |
| `0x800392CC` | `Camera_step_behind_player` | func (proposed) | Behaviour (m7-mainname1 r1). func_80038894 calls it in hold mode. It aims from the player's position and reverse yaw and blends toward the selected distance. The rename conflicts with ongoing camera and fixture changes in master. |
| `0x80042DF8` | `Weapon_step_special_lunge` | func | Behaviour (m7-mainname1 r1). Slot 9 of the special-weapon handler table (0x8008A0B0), advances against the equipped row's animation thresholds and passes +0x44 as Actor_move_local's forward component. |
| `0x800437F8` | `Projectile_init_homing` | func (proposed) | Behaviour (m7-mainname1 r1). Slot 0 of `D_8008A0D8` sets up the projectile before the homing step `Projectile_step_homing`. The eight-byte SVECTOR copy includes its unwritten pad, and the colour-table value is carried across unrelated stores before use (D15). |
| `0x8008A0C4` | `Weapon_normal_handlers` | data | Behaviour (m7-mainname1 r1). Two linked handler addresses indexed by the normal weapon request in `Weapon_dispatch_normal`. Both select `func_80042F78`. |
| `0x8008A08C` | `Weapon_special_handlers` | data | Behaviour (m7-mainname1 r1). Fourteen linked handler addresses indexed by the equipped special weapon in `Weapon_dispatch_special`. Slots 4, 7, 12 and 13 select `Weapon_step_sustained_special`. |
| `0x80042734` | `Weapon_dispatch_normal` | func | Behaviour (m7-mainname1 r1). `Actor_action_step` selects this when +0x174 & 0xC0 is 0x80. The +0x171 weapon index comes from the normal weapon request setup. |
| `0x800426F8` | `Weapon_dispatch_special` | func | Behaviour (m7-mainname1 r1). `Actor_action_step` selects this when +0x174 & 0xC0 is 0x40 or 0xC0. The +0x170 weapon index comes from the equipped special slot in the request setup. |
| `0x80036294` | `Nearobj_lookup_id` | func (proposed) | Behaviour (m7-mainname1 r1). `Nearobj_pick_nearest` and stage callers resolve the class and slot parts of an object ID through `func_8002FE74` and the pool record strides. The rename would reach active overlay files. |
| `0x8005D0FC` | `Hud_draw_stage_health_bar` | func | Code: HUD record 5 in func_8005C2B8; st17/text_8011552C.c caps D_800C1B6C at D_800C1B6E and uses their ratio in a stage controller. |
| `0x80059728` | `Moji_cmd_E2_answer_branch` | func | Code: command table word 0x8008ACA4 (opcode E2); pad input selects one of two message starts via func_8005382C. |
| `0x80057E50` | `Moji_draw_CD_write_number_glyphs` | func | Code: draw table word 0x8008ADF8 (opcode CD); Timer_write_glyphs and the cached clock template write the digits in place. |
| `0x80059B44` | `Moji_cmd_E6_build_stock_choices` | func | Behaviour and dispatch position (m7-mainname1 r1). Moji command table at 0x8008ACB4, immediately before E7; func_80059D20 uses the selected stock deficit and st06 func_8010E4C4 replenishes the six counters during purchase. |
| `0x800207F8` | `Debug_text_format_number` | func (proposed) | Behaviour (m7-mainname1 r1). The numeric conversion branch of func_8001FE38 supplies the encoded base, prefix, width and destination cursor. The call is in the FAKEMATCH(ps1-varargs) body, which keeps its original tokens. |
| `0x80019760` | `Load_screen_transform_points` | func | Code: the loading spin step func_80018534 sets angle and scale and consumes the transformed quad corners from D_80099190. |
| `0x8001AC58` | `Sound_command_start_sep` | func | Behaviour (m7-mainname1 r1). D_80082C64[1] handles sound command rows of kind 1. It resolves a bank and SEP, compares the slot priority, and calls SsSepOpen and SsSepPlay. |
| `0x8003E4A8` | `Actor_action_clear_obstruction` | func | Behaviour (m7-mainname1 r1). `D_80089FA4[0xA]` is selected by the nonzero direction from map probe `func_8004AF28` in `Actor_action_step`. Moves the actor in that direction and advances once the probe clears. |
| `0x8003F5D8` | `Actor_action_choose_idle` | func | Behaviour (m7-mainname1 r1). Slot 0 of `D_80089FF8` through `Actor_action_step`, paired with `Actor_action_stand` in the body table. Checks targeting, held and newly pressed buttons and tries weapon and movement starters. |
| `0x8003DA34` | `Actor_action_jump` | func | Behaviour (m7-mainname1 r1). `func_800406A8` enters slot 7 of `D_80089FA4` on a newly pressed jump button. After the take-off animation it sets negative vertical speed, steers with `Actor_stick_step` and applies a stronger deceleration after release. |
| `0x80041B8C` | `Actor_step_scripted_pose` | func | Behaviour (m7-mainname1 r1). Slot 3 of `D_80089F94` through `func_8003C418`. The item pickup in `st0d/text_80104C9C.c` sets player mode 3 and writes the request at +0x448. The handler holds the saved pose until the scene returns the actor to mode 1. |
| `0x80067B7C` | `Moji_format_stage_clock` | func (proposed) | Behaviour (m7-mainname1 r1). st15/text.c calls it before opening the clock text; the stage's elapsed counter is converted to glyphs with D_8008D028. The rename reaches st15. |
| `0x80066F40` | `Card_format_step` | func | Behaviour (m7-mainname1 r1). D_8008FD20[4] is the save/load screen route for this step. It polls with Card_probe and runs Card_format after a confirmed save-side request. |
| `0x8003E224` | `Actor_action_leap_sideways` | func | Behaviour (m7-mainname1 r1). Actor_action_step dispatches D_80089FA4[9]. func_80040710 and func_80040764 select the side. The handler first applies signed sideways speed, then forward movement with gravity and a landing transition. |
| `0x8003E860` | `Actor_action_reel_from_hit` | func | Behaviour (m7-mainname1 r1). Actor_action_step dispatches D_80089FA4[0xC]. Actor_hit_reaction_start selects this slot for an airborne hit, a hit with mask 0x41000000 or depleted life, and Player_hit_react also selects it when the accumulated damage passes its threshold. |
| `0x8003C07C` | `Player_step_input` | func | behaviour: Game_step_frame calls it to copy the controller or scripted input, then advance each live player mode; D_800C0C26 is PadState.now (include/padstate.h). |
| `0x80042B58` | `Weapon_step_sustained_special` | func | behaviour: slots 4, 7, 12 and 13 in Weapon_special_handlers agree with the special-weapon menu order at D_8008DBF8; a held trigger and positive slot count keep the action going. |
| `0x80098568` | `Nearobj_switch_cooldown` | data | behaviour: Nearobj_pick_nearest sets 0x18 frames on a change, counts down and rejects a different candidate while nonzero; Nearobj_state_clear zeros it. |
| `0x80098564` | `Nearobj_selected_id` | data | behaviour: Nearobj_pick_nearest holds the selected record's ID here for its switch cooldown; Nearobj_state_clear zeros it. |
| `0x80063334` | `Dbg_menu_step_headgear` | func | behaviour: D_8008DBE0 slot 2; the two labels at D_8008DCF8 identify the headgear option; syncs f16A with sound entry selection. |
| `0x80063604` | `Dbg_menu_step_pad_layout` | func | behaviour: D_8008DBE0 slot 3; D_8008DD18 has two layout rows and Actor_pad_masks_load applies the selected row. |
| `0x80063058` | `Dbg_menu_step_normal_weapon` | func | behaviour: D_8008DBE0 slot 0; the two rows at D_8008DCD8 select the mode used for normal weapon dispatch at Weapon_dispatch_normal. |
| `0x800150E0` | `Motion_step_object` | func (proposed) | Behaviour (m7-mainname1 r1). Active state from `func_80014AC0` and slot 1 of `D_80082104`. Steps `Motion_script_run`, applies velocity and handles sound and animation. The coordinate update shifts signed velocity values; reviewing that expression is outside the naming pass. |
| `0x80021548` | `Map_scan_rows` | func | behaviour: alternate yaw path of func_80020BB4; walks rows, clips column spans and sends nonzero tiles to Map_cell_cull. |
| `0x8005C9BC` | `Hud_draw_life_gauge` | func | Behaviour (m7-mainname1 r1). Called by `func_8005C2B8` when HUD bit 1 is set. Selects the gauge frame, uses the maximum-life halfword at 0x800B5260 for its height and the current-life halfword at 0x800B521E for the fill. Draws each part with `func_8005D298`. |
| `0x80033A28` | `Actor_anim_unpack_pose` | func (proposed) | Behaviour (m7-mainname1 r1). Called when `func_800322A8` or `func_80032304` selects an animation frame. `func_80017684` copies the packed pose, then this routine decodes 25 scratchpad vectors including the signed root. Symbol deferred because references reach active overlay code. |
| `0x80065AA8` | `Game_restore_saved_work` | func | Behaviour (m7-mainname1 r1, m7-globpair1 r1). Restore path of `Game_init_state` when mask 0x01 of Game_work byte 0x82 is set. Copies saved fields from 0x800B5ED8 and 0x800B7AB0, clears out-of-range counters and resets the timer setup requests with `PS1_SET_BYTE_PAIR` (user 2026-11-20 #17). |
| `0x80043A8C` | `Projectile_step_homing` (was `func_80043A8C`) | func | Slot 1 of `D_8008A0D8`, dispatched by `func_800437A8`. Copies the full steering vector from `func_80033F04`, advances the position and handles collisions. The typed vector copy and unsigned position updates both match. |
| `0x8002AB70` | `Stg_model_draw_colour_attributes` | func | Behaviour (m7-mainname1 r1). Slot 4 in `D_800898D0`. Projects the model position, selects a list by depth, builds the camera-relative matrix and calls `func_8002AEE4`; the drawer uses supplied colour attributes. |
| `main 0x800364B0` | kept, proposal `Chase_step_toward_player` | func | Behaviour (m7-mainname1 r1). func_8003648C and stage callers supply the actor and yaw. func_80033F04 steers toward the player, func_80049C54 checks the move, and func_8005EBD4 gates the arrival result. Shared declarations, stage callers and fixtures defer the symbol rename. |
| `main 0x80036D40` | `Chase_step_toward_object` (proposed in m7-mainname1 r1, applied in m7-mainname3 r1) | func | Behaviour (m7-mainname1 r1). The four-slot caller supplies near-object chase records. The routine steers toward each target, frees the slot on termination, and sets the stored flag on arrival. The later pass updated the shared PC fixtures with the name. |
| `0x8005ED9C` | `Start_choice_list_step` | func | Behaviour (m7-mainname1 r1). Entry 2 in D_8008DBB0. Opens the START choice list, prompts for the selected choice, dispatches its action on confirmation and clears the screen state on exit. |
| `0x80056820` | `Moji_draw_B7_scroll_choice_cursor` | func | Behaviour (m7-mainname1 r1). Moji draw table D_8008AAC4 entry 0xB7. Moves the scripted cursor, adjusts and draws scroll arrows at the list edges, and starts the selected entry through func_8005382C. |
| `0x8003D1E0` | `Actor_action_steer_forward` | func | Behaviour (m7-mainname1 r1). Entry 3 of the D_80089FA4 action table in Actor_action_step. Reads held and newly pressed buttons, requests animation and pool commands, and steers local movement before slowing and clearing the action. |
| `main 0x800150E0` | `Motion_step_object` (proposal) | func | Behaviour. D_80082104 state 1. Updates a stage object, reading motion steps through `Motion_script_run`. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800150E0` | `Motion_step_object` | func | Behaviour. State 1 in `D_80082104` steps the object and its motion state. It advances `Motion_script_run` on expiry, applies motion deltas, and updates sound and animation. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80014AC0` | `Motion_init_object` | func | Behaviour. D_80082104 state 0. Looks up a stage object’s script and initializes its motion or selects release. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800153EC` | `Motion_dispatch_object` | func | Behaviour. Title_scene_motion_handlers entry that dispatches the stage object using its motion state. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800153CC` | `Motion_release_object` | func | Behaviour. D_80082104 state 2. Calls the deferred pool release helper `func_80031824`. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E068` | `Scene_release_spawned_actors` (proposal) | func | Behaviour. Walks `Scene_spawned_actor_mask` and releases each tracked actor through its class-specific handler. The st19 and st1b callers are in overlay units. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E20C` | `Scene_release_spawned_actor` (proposal) | func | Behaviour. Releases one actor tracked by `Scene_spawned_actor_mask` and clears its bit. Callers include the st08, st11, st12, st19 and st1b overlays. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DFEC` | `Scene_spawn_list_entry` | func | Behaviour. Calls `func_8001EAE8` for the selected spawn entry and records the actor in the table and mask consumed by `func_8001E068`. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E7E4` | `Camera_set_motion_position` | func | Behaviour. Stores the position triple that the camera worker `func_8001E550` reads and that `func_8001E6C0` initializes. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x8001E810` | `Camera_set_motion_angles` | func | Behaviour. Stores the three words that `func_8001E6C0` initializes from the camera’s 12-bit angles. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x800C4CEC` | `Scene_script_record_address` | data | Behaviour. func_8001F20C stores the first script record's PS1 address. func_8001F070 and func_8001F158 read and advance that address by one eight-byte record. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800C4C5C` | `Scene_script_total_frames` | data | Behaviour. func_8001DDE4 clears the word on transition and func_8001F070 increments it once per update, across record and selector changes. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800C4C60` | `Scene_script_first_selector_frames` | data | Behaviour. func_8001F070 increments the word each frame. Both record advance paths clear it when the first selector byte changes. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8001E550` | `Camera_update_scene_view` (proposal) | func | Behaviour. Builds the eye from a fixed-point camera position or a tracked scene actor and updates the angle- or target-driven view. The rename reaches decomp's `game_80037534.c`. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8001E968` | `Scene_alloc_actor_for_slot` (proposal) | func | Behaviour. The spawn record decoder passes slot, kind, class and spawn data. The class selects the pool and the returned actor is published to the scene slot table. The rename reaches st1a and the body has F1/F2 layout devices. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80068388` | `Scene_step_takeoff_row_03` | func | Behaviour. Row 0x03 of `Scene_takeoff_handler_rows` sequences actor slot 1 by the row timer and writes its final palette and part bytes. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068BE4` | `Scene_step_takeoff_row_13` | func | Behaviour. Row 0x13 of `Scene_takeoff_handler_rows` selects request 1 and changes actor slot 1 from phase 9 to phase 0xA. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8006890C` | `Scene_step_takeoff_row_0D` | func | Behaviour. Row 0x0D of `Scene_takeoff_handler_rows` selects request 0 and resets actor slot 0 to phase 1 on entry. The table has a separate handler with the same body in row 0x0F. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x80068A24` | `Scene_step_takeoff_row_0F` | func | Behaviour. Row 0x0F of `Scene_takeoff_handler_rows` repeats row 0x0D’s request 0 and actor visibility changes via a distinct handler address. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x80068AB0` | `Scene_step_takeoff_row_10` | func | Behaviour. Row 0x10 of `Scene_takeoff_handler_rows` selects request 1, clears slot 0’s low flags, starts slot 1 in phase 8 and enables slots 1 and 2. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068998` | `Scene_step_takeoff_row_0E` | func | Behaviour. Takeoff handler row 0x0E at 0x8009040C selects request 1 and starts actor slot 2 in phase 6. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068B3C` | `Scene_step_takeoff_row_11` | func | Behaviour. Takeoff handler row 0x11 at 0x80090424 selects request 0 and moves the visibility mask to actor slot 0. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x800687D8` | `Scene_step_takeoff_row_08` | func | Behaviour. Takeoff handler row 0x08 at 0x800903DC starts slot 1 in phase 6 and switches slot 2 to phase 3 at tick 0x66. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068760` | `Scene_step_takeoff_row_07` | func | Behaviour. Takeoff handler row 0x07 at 0x800903D4 initializes actor slots 2 and 1, then returns slot 2 to phase 0 at tick 0x11. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068344` | `Scene_step_takeoff_row_02` | func | Behaviour. Takeoff handler row 0x02 at 0x800903AC puts actor slot 2 in phase 1 on its first tick. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068728` | `Scene_step_takeoff_row_06` | func | Behaviour. Takeoff handler row 0x06 at 0x800903CC starts actor slot 2 in phase 1, clears +0x64 and sets slot 3's byte +0xE. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8006888C` | `Scene_make_takeoff_pool_slot` | func | Behaviour. Takeoff handler row 0x0A at 0x800903EC calls st18's func_80101D94 at tick 0x0A to allocate and initialize a kind-1 pool slot. The PC build calls the st18_pool_slot_make hook. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8006885C` | `Scene_step_takeoff_row_09` | func | Behaviour. Takeoff handler row 0x09 at 0x800903E4 starts actor slot 2 in phase 4 on its first tick. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800688BC` | `Scene_step_takeoff_row_0B` | func | Behaviour. Takeoff handler row 0x0B at 0x800903F4 starts actor slot 2 in phase 5 on its first tick. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800820E0` | `Motion_script_rows` | data | Layout and behaviour. Nine PS1 addresses in main .data. `Motion_init_object` selects a row by kind at +0xC and a script within it by the actor index at +3. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80015428` | `Title_step_scene_objects` | func | Behaviour. `Title_start_scene` starts this substate and the shared title backdrop frame helper `func_800137D4` steps it. It attempts to allocate 16 actor records, supplies their motion-script kind and advances that kind when the counter expires. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800688E4` | `Scene_step_takeoff_row_0C` | func | Behaviour. Takeoff row 0x0C at 0x800903FC starts actor slot 1 at phase 7 with its step byte cleared. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068CB8` | `Scene_step_takeoff_row_14` | func | Behaviour. Takeoff row 0x14 at 0x8009043C starts actor slot 2 at phase 7 with its step byte cleared. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068BC0` | `Scene_step_takeoff_row_12` | func | Behaviour. Takeoff row 0x12 at 0x8009042C sets the step byte of actor slot 0 to 2 on entry. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80068DA4` | `Scene_idle_takeoff_hook` | func | Behaviour. `Scene_step_flutter_takeoff` calls this empty hook when the scene word at +0x14 is 0x4680. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80012FA4` | `Thread_set_slot_flag_40` | func | Behaviour. Thread routine table word 5 at 0x80080884 sets the selected slot's state mask 0x40. The scheduler's ready, running and blocked checks compare the entire state, so the mask changes eligibility. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80012FC8` | `Thread_clear_slot_flag_40` | func | Behaviour. Thread routine table word 6 at 0x80080888 clears the same state mask as Thread_set_slot_flag_40, preserving the other bits. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80013418` | `Boot_idle_task_state` | func | Behaviour. Boot_task_handlers row 2 at 0x8008089C returns without reading the task record or advancing its state. The boot task yields after the call. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E83C` | `Math_heading_between_xz` (proposal) | func | Behaviour. Computes the heading from two XZ pairs using the quadrant table and catan. Its fixed-point arithmetic now matches. The st1a caller is under an active lane1 claim. [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800891F0` | `Math_heading_quadrant_bases` | data | Four 32-bit base angles indexed by the X and Z sign bits in the heading calculation at 0x8001E83C. [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x8001DF10` | `Scene_spawn_list` (proposal) | func | Behaviour. Spawns the entire list, tracks each new slot and clears its actor's mask 0x20. The assignment in its loop test is a documented register-allocation device. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001EAE8` | `Scene_spawn_record` (proposal) | func | Behaviour. Spawns one record, with slot at byte 0 and kind at byte 1. Shared overlay callers keep the name proposed. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E3F0` | `Scene_add_fade_step` (proposal) | func | Behaviour. Adds a table step to the fade level, clamps it and refreshes the darkened palette. The function has overlay callers and PC wraps. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E460` | `Scene_update_paired_slot_flags` (proposal) | func | Behaviour. Sets slot + 0x7E0 if set and slot + 0x7C0 if set and set_both, clearing the corresponding flags otherwise. Callers span several overlay units and FAKEMATCH func_8001E4C4. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DE84` | `Scene_check_skip_request` (proposal) | func | Behaviour. Scene handlers test the pad press and the override or scene-specific flag before taking their skip path. Several stage overlays call this entry. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DEE4` | `Scene_clear_spawn_tracking` (proposal) | func | Behaviour. Clears the tracked slot mask and the 32 saved actor words. Shared overlay callers keep the name proposed. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80044AA0` | `StgFx_idle_growing_model_3` | func | Behaviour. `StgFx_growing_model_handlers` state 3 at 0x8008A22C takes the effect record and returns without changing it. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80044AA8` | `StgFx_idle_growing_model_4` | func | Behaviour. `StgFx_growing_model_handlers` state 4 at 0x8008A230 takes the effect record and returns without changing it. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8004492C` | `StgFx_idle_effect_substate_1` (proposal) | func | Behaviour. `D_8008A214` row 1 at 0x8008A218 is empty. The dispatcher passes the effect record as an ObjFn argument while the definition takes no arguments. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80044934` | `StgFx_idle_effect_substate_2` (proposal) | func | Behaviour. `D_8008A214` row 2 at 0x8008A21C is empty. The dispatcher passes the effect record as an ObjFn argument while the definition takes no arguments. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800137D4` | `Title_update_scene_frame` | func | Behaviour. The title menu, continue states and Title_draw_backdrop use this helper to step the title objects and camera, then link the large ordering table behind slot 4 of the current display buffer. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8002037C` | `Debug_clear_text_queue` | func | Behaviour. Game_system_init calls it after initializing the display and trigonometry tables. Clears the first queue byte, resets the end pointer to the start and clears both debug state bytes. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80012424` | `Debug_toggle_trap_flag` | func | Behaviour. When pad 1 holds mask 0x0F00 and pad 2 holds mask 0x2000, it toggles the low bit of D_80097864. The frame loop checks that flag before entering the debug break 1,0 path. The caller is unverified. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DEDC` | `Scene_idle_handler` | func | Behaviour. The empty body is the filler at address 0x8001DEDC in overlay handler tables. The title dispatcher uses the TitleCtl signature and the Stage and s32 dispatchers use the PC typed twins described in docs/pc-port.md. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001F070` | `Scene_step_script_record` (proposal) | func | Behaviour. The scene step in game_envelope.c and the st19 script handler call it once per frame. It advances at the duration halfword and tracks the two selector bytes. The rename reaches decomp's game_800485E4.c and overlay callers. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DDE4` | `Scene_start_transition` (proposal) | func | Behaviour. The st00 flag dispatcher and st18 transition routine pass a mode to publish in the active transition record. The rename reaches decomp's game_800485E4.c and many overlays. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001F158` | `Scene_advance_script_record` (proposal) | func | Behaviour. The st17 and st19 scene handlers call it to advance the active eight-byte record immediately. A rename reaches overlay declarations, calls and the PC wrapper. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001EB98` | `Scene_spawn_preserving_slot` (proposal) | func | Behaviour. The st0f caller uses the returned actor while st13 uses the spawn side effect. The helper restores the overwritten PS1 address for the specified slot. The rename reaches those and other overlays. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E390` | `Scene_select_flag` (proposal) | func | Behaviour. The st0d caller selects flag 0x2EA and the takeoff path selects 0x2EB. The branch within the loop sets the chosen flag and clears every other flag in the group. The rename reaches multiple overlay callers. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DDC0` | `Load_copy_halfword` | func | Behaviour. Copies two supplied bytes to the shared pair that the loader stream reader `func_8001DD88` uses and returns them as a signed halfword. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089714` | `Stage_overlay_init_handlers` | data | Layout and behaviour. The 31 words at 0x80089714 are overlay code addresses indexed by Game_stage in Stage_main_step, including st00 func_80100324 and st18 Stg_install_object_tables. Those two handlers install pointers for the current stage in scratchpad. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089790` | `Stage_overlay_entry_handlers` | data | Layout and behaviour. The 31 words at 0x80089790 are overlay code addresses indexed by Game_stage in func_8001F3C8. Slots 0, 1 and 0x18 point to their overlays’ Stg_entry_setup routines, which set up the selected entry. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800896D4` | `Stage_reverb_presets` | data | Layout and behaviour. Stage_main_step passes the halfword indexed by Game_stage to func_80019F94, which selects the four-byte reverb settings record used by the sound worker. Main .data contains 32 halfwords including the final zero. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800988D8` | `Debug_exception_event_handle` | data | Layout and behaviour. The word at 0x800988D8 receives the OpenEvent handle for exception event 0xF0000010 in func_80012938. The next call enables the same handle. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800891B4` | `Scene_fade_level_steps` | data | Layout and behaviour. func_8001E3F0 adds the selected halfword as a signed step, clamps to 0..255 and refreshes the palette. The linked label spans 30 halfwords. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A378` | `StgFx_spray_phase_words` | data | Layout and behaviour. The 128 words in main .data at 0x8008A378 form four 32-word tables. StgFx_refill_spray_entries selects five words per table with the scratchpad phase and a stride of ten, as checked by its PC fixture. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A6A8` | `Stage_pickup_handlers` | data | Layout and behaviour. Stage_pickup_update indexes eight linked words by the pickup state at +8. The rows point to start, move, wait, blink, free, take hop, take rise and take end. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800808A8` | `Title_scene_environment` | data | Layout and behaviour. Title_start_scene passes the full 0x28-byte record to func_800371A0. The callee copies the record and uses +0x20..+0x22 for the far colour, +0x23 for scratchpad +0x78 and +0x24 for fog start. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800808A4` | `Title_scene_kind_handlers` | data | Layout and behaviour. Title_start_scene installs this one-word list of handler-table addresses at scratchpad +0x58. Its sole word points to Title_scene_motion_handlers; the stage object dispatcher indexes it by kind before selecting the handler by substate. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800808A0` | `Title_scene_motion_handlers` | data | Layout and behaviour. The sole word at 0x800808A0 is the address of Motion_dispatch_object. The kind table at 0x800808A4 points here. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800979D8` | `Thread_reopen_pending` | data | Layout and behaviour. func_80012F78 sets this request before switching to the main thread. The scheduler in func_80012C80 clears it and reopens the running slot with the saved entry address. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097EE8` | `Stage_pickup_sprite_radii` | data | Layout and behaviour. Stage_pickup_update selects one of the four linked bytes (12, 16, 24, 32) by the pickup type at +0xA and stores it in the queued quad at +0x18. The queue renderer func_8002D50C uses the word at +0x18 to offset both projected axes. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800979DC` | `Title_scene_camera_eye` | data | Layout and behaviour. func_800137D4 passes this linked four-word vector (0, -224, 512, 0) as the eye. func_80038370 copies all 16 bytes to the camera state and uses the first three words in the view calculation. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800979EC` | `Title_scene_camera_target` | data | Layout and behaviour. func_800137D4 passes this linked four-word vector (0, -448, -512, 0) as the target. func_80038370 uses the first three words to compute the view direction from Title_scene_camera_eye. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800979FC` | `Motion_object_collision_bounds` | data | Layout and behaviour. Motion_init_object stores this linked six-halfword box (-32, 32, -32, 32, -32, 0) in the record pointer at +0x78. The collision code reads the X and Z pairs and the last halfword at +0xA from that pointer. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800988E8` | `Scene_spawned_actor_mask` | data | Layout and behaviour. One word at 0x800988E8. Scene_spawn_list_entry records the actor in bit 31 minus its slot; func_8001E068 and func_8001E20C clear the bit after dispatching the corresponding actor. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A240` | `StgFx_animated_sprite_frame_holds` | data | Layout and behaviour. StgFx_init_animated_sprite takes the first hold, and func_80044BA0 selects later holds by frame index for byte +0xB. The six active frames each hold for one tick. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A248` | `StgFx_animated_sprite_radii` | data | Layout and behaviour. StgFx_init_animated_sprite sets the radius halfword at +0x24 from entry zero. func_80044BA0 selects subsequent radii by the elapsed tick byte +9. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A278` | `StgFx_scaled_sprite_frame_holds` | data | Layout and behaviour. StgFx_init_scaled_sprite starts with entry zero, and func_80045170 loads the next hold into f0B by step. The six active frames each hold for one tick. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A280` | `StgFx_scaled_sprite_radii` | data | Layout and behaviour. StgFx_init_scaled_sprite and func_80045170 select a base radius by elapsed tick, multiply by the signed scale byte f0C, then shift right four for f24. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097DE0` | `StgFx_entry_lookup_kinds` | data | Layout and behaviour. The four linked bytes are 0x80, 0x8B, 0x8C and 0x80. StgFx_init_effect selects one by f0E as the entry lookup kind at +2. The stage entry lookup func_8002FA38 compares this record byte with the entry kind, then the initializer restores 0x80. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800981BC` | `Stage_cardon_forest_bank_id` | data | Layout and behaviour. The stage sound pointer at 0x800893C8 selects the Cardon Forest halfword list at 0x800981BC. Stage_set_cardon_forest_sound_ids writes its first halfword, and Stage_main_step reads it as the bank ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800981BE` | `Stage_cardon_forest_entry_0_sound_id` | data | Layout and behaviour. The first entry sound ID, one halfword after the Cardon Forest bank ID. Stage_set_cardon_forest_sound_ids writes it, and Stage_main_step reads list[entry + 1] for entry 0. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800981C0` | `Stage_cardon_forest_entry_1_sound_id` | data | Layout and behaviour. The entry 1 sound ID, two halfwords after the Cardon Forest bank ID. Stage_set_cardon_forest_sound_ids writes it, and Stage_main_step reads list[entry + 1] for entry 1. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800981D0` | `Stage_apple_market_bank_id` | data | Layout and behaviour. The stage sound pointer at 0x800893CC selects the Apple Market halfword list at 0x800981D0. Stage_set_apple_market_sound_ids writes its first halfword, and Stage_main_step reads it as the bank ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800981E0` | `Stage_downtown_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x05 (`STAGE_DOWNTOWN`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800981EC` | `Stage_city_hall_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x06 (`STAGE_CITY_HALL`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80098210` | `Stage_uptown_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x08 (`STAGE_UPTOWN`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80098234` | `Stage_clozer_woods_sub_gate_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x0A (`STAGE_CLOZER_WOODS_SUB_GATE`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80098238` | `Stage_lake_jyun_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x0B (`STAGE_LAKE_JYUN`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80098258` | `Stage_boat_shop_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x0D (`STAGE_BOAT_SHOP`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800982F8` | `Stage_cardon_forest_flutter_bank_id` | data | Layout and behaviour. The linked stage sound pointer in row 0x1B (`STAGE_CARDON_FOREST_FLUTTER`) selects this two-byte bank ID. Stage_main_step reads the first halfword when changing banks. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800979AC` | `Debug_memory_word_row_format` | data | Layout and behaviour. Debug_mem_view_draw passes the linked %08x %08x %08x format to the text formatter with one memory row address and two words. The linked string and its padding occupy 16 bytes, and the PC fixture injects distinct formats at the symbols and checks the resulting text. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800979BC` | `Debug_memory_halfword_row_format` | data | Layout and behaviour. Debug_mem_view_draw passes the linked %08x %04x %04x %04x %04x format with one memory row address and four halfwords. The linked string and its padding occupy 28 bytes, and the PC fixture injects distinct formats at the symbols and checks the resulting text. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80098208` | `Stage_attract_demo_entry_5_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 6. Stage_main_step uses that index for the entry 5 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009820A` | `Stage_attract_demo_entry_6_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 7. Stage_main_step uses that index for the entry 6 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009820C` | `Stage_attract_demo_entry_7_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 8. Stage_main_step uses that index for the entry 7 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009820E` | `Stage_attract_demo_entry_8_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x07 row, func_8001FB24 writes the halfword at index 9. Stage_main_step uses that index for the entry 8 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80098236` | `Stage_clozer_woods_sub_gate_entry_0_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x0A row, func_8001FB8C writes the halfword at index 1. Stage_main_step uses that index for the entry 0 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009823E` | `Stage_lake_jyun_entry_2_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x0B row, func_8001FBC4 writes the halfword at index 3. Stage_main_step uses that index for the entry 2 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009827C` | `Stage_yass_plateau_bank_id` | data | Layout and behaviour. The linked sound table’s stage 0x10 row points to this halfword list. func_8001FD3C writes the first halfword, used by Stage_main_step as the bank ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009828C` | `Stage_clozer_woods_bank_id` | data | Layout and behaviour. The linked sound table’s stage 0x11 row points to this halfword list. func_8001FD90 writes the first halfword, used by Stage_main_step as the bank ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800982FA` | `Stage_cardon_forest_flutter_entry_0_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x1B row, func_8001FDE4 writes the halfword at index 1. Stage_main_step uses that index for the entry 0 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800982FC` | `Stage_cardon_forest_flutter_entry_1_sound_id` | data | Layout and behaviour. In the linked sound table’s stage 0x1B row, func_8001FDE4 writes the halfword at index 2. Stage_main_step uses that index for the entry 1 sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F7C` | `Stage_downtown_reset_tag` | data | Layout and behaviour. The linked word is 0x00040000. In Downtown, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x1C. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F80` | `Stage_downtown_count_tag` | data | Layout and behaviour. The linked word is 0x81000000. In Downtown, func_8003BC44 passes it as the first object tag to func_8003BDC0 for the count byte at Game_stage +0x16. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F84` | `Stage_city_hall_reset_tag_0` | data | Layout and behaviour. The linked word is 0x00040000. In City Hall, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x28. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F88` | `Stage_city_hall_reset_tag_1` | data | Layout and behaviour. The linked word is 0x00020000. In City Hall, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x24. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F8C` | `Stage_city_hall_reset_tag_2` | data | Layout and behaviour. The linked word is 0x00030000. In City Hall, func_8003BC44 passes it as the object tag to func_8003BD0C for the counter at Game_stage -0x20. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F90` | `Stage_city_hall_count_tag` | data | Layout and behaviour. The linked word is 0x81000000. In City Hall, func_8003BC44 passes it as the first object tag to func_8003BDC0 for the count byte at Game_stage +0x17. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8009828E` | `Stage_clozer_woods_entry_0_sound_id` | data | Layout and behaviour. The linked stage 0x11 sound row at 0x80089400 points to the halfword list at 0x8009828C. func_8001FD90 selects 0x9F, 0xA0 or 0xA1 for index 1, which Stage_main_step reads as entry 0’s sound ID. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001E6C0` | `Camera_init_scene_motion` (proposal) | func | Behaviour. Captures the current eye and angles for mode 3 and stores the eye offsets used by func_8001E550. The name reaches decomp's game_800485E4.c, overlays and PC wraps. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001F1DC` | `Scene_reset_script_counters` (proposal) | func | Behaviour. The st03 and st0a callers clear the frame and selector counters at scene start. Overlay callers and the PC wrap keep the name proposed. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089200` | `Stage_player_headwear_sound_ids` | data | Layout and behaviour. The linked halfwords are 0x1C and 0x1B. func_8001F5E4 indexes them by Player_work +0x16A and queues a changed ID. The second debug menu selector Dbg_menu_step_headgear writes that byte from the HELMET and HAIR rows at 0x8008DCF4. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089204` | `Stage_player_mode_sound_ids` | data | Layout and behaviour. The linked halfwords are 0x1F and 0x20. func_8001F5E4 indexes the pair by the signed Player_work +0x16B byte shifted right by one. The setting handler func_8005F9E8 toggles that byte’s bit 1. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089208` | `Stage_player_slot_sound_ids` | data | Layout and behaviour. The linked table holds 14 halfword sound IDs. func_8001F5E4 selects by the player slot at +0x172 when it is at least 2; func_80062CF0 stores the selected slot from the corresponding 14-row menu. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8002CFA4` | `Stage_reset_low_work` | func | Behaviour. `Title_start_scene` and `func_8001F3C8` call this to clear the low stage work range and quad queue count and reset scratchpad state. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089F04` | `Stage_choice_groups` (proposal) | data | Behaviour. Stage_choice_set in active game_80037534.c uses the signed byte for the stage as the packed choice group and checks the negative sentinel. Renaming reaches that unit. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097D74` | `Stage_city_hall_level_choices` (proposal) | data | Behaviour. func_8003BA58 selects seven choices from one of four rows by City Hall's computed level. Active game_80037534.c also declares this linked label. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001DD88` | `Load_read_stream_halfword` (proposal) | func | Behaviour. Reads the next two bytes from the saved stream address, advances that address, stores the shared byte pair and returns the signed halfword. The inherited FAKEMATCH form preserves store order for overlaps. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097DE4` | `StgFx_sprite_phase_holds` (proposal) | data | Behaviour and layout. The setup and later countdown reads use three four-byte rows by variant. The first byte is a separate label and needs a bounded table view with the adjoining labels. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097DF0` | `StgFx_shot_effect_defaults` (proposal) | data | Behaviour and layout. The initializer reads two 12-byte variant rows through the typed defaults declaration. The linked label covers the first word of the split rows. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800986D0` | `StgFx_cached_spray_phase` (proposal) | data | Behaviour and layout. StgFx_refill_spray_entries stores the scratchpad phase in the first word. The spray update compares that word with scratchpad +2. The second word's use is unverified. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097EE0` | `Stage_pickup_base_scales` (proposal) | data | Behaviour and layout. The four halfwords supply pickup field +0x3E by type. The shrink step subtracts one eighth of the same value. Type 4 in func_80046B34 reads the next linked halfword at Stage_pickup_sprite_radii. The name stays proposed until the table boundary is settled. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097E7A` | `StgFx_spray_angle_steps` | data | Layout and behaviour. Seventeen linked halfwords give the angular step by count. StgFx_spray caps the count at sixteen before indexing. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8008A2B0` | `StgFx_spray_type_rows` | data | Layout and behaviour. StgFx_spray caps the row at five and picks one of its sixteen type bytes with the low four random bits. The linked rows contain types zero through five. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80097E9C` | `StgFx_spray_horizontal_speeds` | data | Layout and behaviour. StgFx_spray selects one of the six linked halfwords by type and uses it with sine and cosine for X and Z velocity. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8008A5A8` | `Stage_pickup_spray_type_rows` | data | Layout and behaviour. Seven linked rows hold sixteen type bytes each. Both bursts in func_80046B34 select the row from the packed descriptor and use the low four random bits within that row. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80097CF4` | `Bearing_default_target` (proposal) | data | Behaviour and layout. The linked eight bytes are an all-zero SVECTOR. FUNCTIONAL func_80031F84 uses it for the fallback bearing. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80035508` | `Nearobj_project_and_clear_vertices` (proposal) | func | Behaviour and layout. Projects object +0xBC for each occupied near slot selected by D_80098798 and clears both words at +0xBC and +0xC0. The FAKEMATCH definition has an inherited frame pad and FUNCTIONAL func_80034EB8 calls it. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80098B1C` | `Boot_task_state` (proposal) | data | Behaviour and layout. func_800131FC clears both bytes of TaskStateRec and passes it to the dispatch handler. The linked label covers the first byte and the D1 absolute-extern configuration names that label. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80012ECC` | `Thread_exit` (proposal) | func | Behaviour and layout. Frees the running slot, closes its BIOS thread and switches to thread 0. The loading and fade tasks in active game_80017618.c call it. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80012E98` | `Thread_yield_to_scheduler` (proposal) | func | Behaviour and layout. Publishes the yield value and state 1 in the running slot and switches to thread 0. Active game_800155A4.c and game_80017618.c call it. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80012E10` | `Thread_open_slot` (proposal) | func | Behaviour and layout. Opens a BIOS thread with the supplied entry and the selected slot's stack and global pointers, then marks the slot ready. FAKEMATCH func_80011C90 calls it. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800131FC` | `Boot_run_task` | func | Behaviour. Clears the two-byte task record, dispatches Boot_task_handlers by state, and yields between steps. The frame entry installs it in thread slot 0. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800133D8` | `Boot_start_title_task` (proposal) | func | Behaviour. Boot_task_handlers entry 1 clears the three title task record words and requests a restart at func_80013420. FUNCTIONAL with an unresolved D1 Z tail. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80063BA8` | `Scene_clear_player_request` (proposal) | func | Behaviour and layout. Clears the three words of the request record stepped by func_80063C30. Active callers include game_800155A4.c and game_8005ECE0.c, and master changes the same definition to use ReqRec. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800638D8` | `Dbg_menu_step_size_choice` (proposal) | func | Behaviour and layout. The fifth debug menu dispatcher row controls SMALL and BIG. The apply step writes Player_work+0x16B, refreshes the setting and waits for CD idle. The dispatcher and definition disagree on the callback type, and b0c9084ba edits the same definition. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A138` | `StgFx_effect_fade_defaults` (proposal) | data | Behaviour and layout. StgFx_init_effect selects a pair of halfwords for f44 and f46 by effect kind and f0D. The first halfword is a separate linked label and the other label covers the remaining 110 bytes. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A578` | `StgFx_spray_repeat_words` (proposal) | data | Behaviour and layout. StgFx_refill_spray_entries duplicates each of the first six source words four times. The purpose of the latter six linked words is unverified. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097EC0` | `Stage_pickup_frame_uvs` (proposal) | data | Behaviour and layout. The pickup renderer loads four texture halfwords per frame from D_80097EC0, D_80097EC2, D_80097EC4 and D_80097EC6. The 32 bytes span four linked labels, with three two-byte extents. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A26C` | `StgFx_scaled_sprite_uvs` (proposal) | data | Behaviour and layout. The kind 0x84 sprite reads six pairs via two labels at D_8008A26C and D_8008A26D. The split needs a bounded six-pair declaration. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008A234` | `StgFx_animated_sprite_uvs` (proposal) | data | Behaviour and layout. The kind 0x82 sprite reads six pairs via two labels at D_8008A234 and D_8008A235. The split needs a bounded six-pair declaration. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80045074` | `StgFx_dispatch_scaled_sprite` (proposal) | func | Behaviour and layout. D_80089858[0x84] at 0x80089A68 dispatches here. The outer ObjCall takes ObjHdr *, while the C definition takes u8 *. The inner StgFxFn uses the typed StgFx record. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800893BC` | `Stage_sound_id_lists` (proposal) | data | Behaviour and layout. Stage_main_step and the entry routines index the first 31 words to find the halfword sound-bank ID and entry IDs. The linked extent includes other data. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80089248` | `Stage_halfword_copy_rows` (proposal) | data | Behaviour and layout. Stage_copy_halfwords reads a 12-byte count/source/destination row per stage. The first linked symbol covers only the initial count word. A bounded view requires reconciling the split labels. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8008980C` | `Stage_entry_setup_handlers` (proposal) | data | Behaviour and layout. func_8001F740 selects by Game_stage. The 31 logical words span linked slots 0–4 here, slots 5–18 at D_80089820 and slots 19–30 at D_80089858. The symbols also serve object callbacks with different dispatch types. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001F820` | `Stage_idle_entry_setup` (proposal) | func | Behaviour and layout. Raw table words at 0x8008980C, 0x80089810 and 0x80089814 target the empty handler through StageFn. The word at 0x80089830 targets it through ObjCall. Its C definition takes ObjHdr *. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800ACD40` | `Scene_spawned_actor_addresses` (proposal) | data | Behaviour and layout. The spawn, release and clear routines use 32 PS1 address words. The last word has its own linked symbol D_800ACDBC. A bounded declaration must cover the pair. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x8001F20C` | `Scene_start_script` (proposal) | func | Behaviour and layout. Installs the first 8-byte script record and the stop-word address, then copies the first record's two selector bytes. Callers include st15, st1b and st1e. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80082104` | `Motion_object_handlers` (proposal) | data | Behaviour and layout. Motion_dispatch_object indexes the first three linked words to initialize, step or release the motion object. The fourth word is D_80097A08 and needs its own extent before the callback table is named. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x800808D0` | `Title_scene_tile_uvs` (proposal) | data | Behaviour and layout. Title_start_scene passes this to func_800371A0. The linked prefix holds 16 UV/CLUT pairs, and Tile_faces reads such pairs from D_800BADB0. The callee copies 256 bytes through the adjoining title state table. Resolve the bounded source of the whole copy before renaming. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80080870` | `Thread_routine_defaults` | data | Layout and behaviour. func_80012BC4 copies the nine linked routine addresses to THREAD_ROUTINES during scheduler setup. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80098158` | `Thread_reopen_entry` (proposal) | data | Behaviour and layout. The scheduler uses the first word as the saved PS1 entry address for a reopen. The label is also at BSS_START and spans a second word. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80097864` | `Debug_trap_enabled` (proposal) | data | Behaviour and layout. Debug_toggle_trap_flag toggles bit 0 of the first word. The FAKEMATCH frame loop reads that word before break 1,0. The linked symbol spans more than the word used here. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `main 0x80012F78` | `Thread_request_reopen` (proposal) | func | Behaviour and layout. Sets Thread_reopen_pending and switches to the main thread. The scheduler consumes the pending flag and the saved entry. The source and fixture references include active main and overlay callers. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1) |
| `st13 0x80108090`, `st0e 0x8010C968`, `st14 0x80104058` | `Stg_row_spawn_walk` (were `func_80108090`, `func_8010C968`, `func_80104058`); `slot` (the 0xE0 record, was `r`) | func / locals | behaviour (m7-cgenfam2 r1, MATCHING family): walks the spawn-row list of `table` and makes an object per row of kind 0x20 / 0x60 (actor pools) or 0xE0 (func_80031734), the scene flags of rec f2C/f30/f34 skipping rows; the name was the header inline it replaces. [m7-cgenfam2 r1](naming-log.md#m7-cgenfam2-r1) |
| `0x8003FE1C` | `Actor_action_choose_followup` | func (proposed) | The existing local width triggers formlint. Code: D_80089FF8[4] runs after collision and tries weapon, jump and directional action starters for the pending input. |
| `0x8003E6B0` | `Actor_action_slide_from_hit` | func | Behaviour (m7-mainname1 r1). D_80089FA4[0xB] via Actor_action_step; Actor_hit_reaction_start picks this slot for a surviving grounded actor without heavy-hit flags. The handler slows the signed local speed to zero. |
| `0x8004E304` | `Map_classify_wall_box` | func (proposed) | Behaviour (m7-mainname1 r1). D_8008AA24 slots 0 and 1. The classifier's code selects two diagonal comparison bits after a bounds test. Rename reaches shared collision fixtures. |
| `0x80053158` | `Contact_carry_actor (proposed)` | func (proposed) | Code: Actor_frame_update actions 1 and 2 apply translation and yaw change from the stage record at actor +0xC0. Overlay callers remain on the address name. |
| `0x80030628` | `Actor_probe_player_direction (proposed)` | func (proposed) | Code: func_80030604 supplies actor yaw; RotTrans and the axis comparisons produce the direction bits. Callers include shl_09 and other overlays. The shared overlay callers retain the address name. The old-style definition needs separate form-lint support before a body edit. |
| `0x80060B00` | `Start_pad_layout_step` | func | Code: D_8008DBB0[6], reached via L1 from START; it applies D_800C1B64 with Actor_pad_masks_load. |
| `0x80060248` | `Start_buster_bars_begin_blend` | func | Behaviour (m7-mainname1 r1). The START routines call it before Start_buster_bars_blend. It stores the displayed values in the blend's source cells and starts the timer. |
| `0x8006147C` | `Start_buster_bars_sum` | func | Behaviour (m7-mainname1 r1). Start_buster_bars_draw calls it before blending. The slots at Player_work +0x450 hold equipped buster parts (docs/pc-ahead.md, Equipment fields); Start_buster_bars_add_equipped and Start_buster_bars_add_preview add the parts' stats. |
| `0x800392CC` | `Camera_step_behind_player` | func (proposed) | Behaviour (m7-mainname1 r1). func_80038894 calls it in hold mode. It aims from the player's position and reverse yaw and blends toward the selected distance. The rename conflicts with ongoing camera and fixture changes in master. |
| `0x80042DF8` | `Weapon_step_special_lunge` | func | Behaviour (m7-mainname1 r1). Slot 9 of the special-weapon handler table (0x8008A0B0), advances against the equipped row's animation thresholds and passes +0x44 as Actor_move_local's forward component. |
| `0x800437F8` | `Projectile_init_homing` | func (proposed) | Behaviour (m7-mainname1 r1). Slot 0 of `D_8008A0D8` sets up the projectile before the homing step `func_80043A8C`. The eight-byte SVECTOR copy includes its unwritten pad, and the colour-table value is carried across unrelated stores before use (D15). |
| `0x8008A0C4` | `Weapon_normal_handlers` | data | Behaviour (m7-mainname1 r1). Two linked handler addresses indexed by the normal weapon request in `Weapon_dispatch_normal`. Both select `func_80042F78`. |
| `0x8008A08C` | `Weapon_special_handlers` | data | Behaviour (m7-mainname1 r1). Fourteen linked handler addresses indexed by the equipped special weapon in `Weapon_dispatch_special`. Slots 4, 7, 12 and 13 select `Weapon_step_sustained_special`. |
| `0x80042734` | `Weapon_dispatch_normal` | func | Behaviour (m7-mainname1 r1). `Actor_action_step` selects this when +0x174 & 0xC0 is 0x80. The +0x171 weapon index comes from the normal weapon request setup. |
| `0x800426F8` | `Weapon_dispatch_special` | func | Behaviour (m7-mainname1 r1). `Actor_action_step` selects this when +0x174 & 0xC0 is 0x40 or 0xC0. The +0x170 weapon index comes from the equipped special slot in the request setup. |
| `0x80036294` | `Nearobj_lookup_id` | func (proposed) | Behaviour (m7-mainname1 r1). `Nearobj_pick_nearest` and stage callers resolve the class and slot parts of an object ID through `func_8002FE74` and the pool record strides. The rename would reach active overlay files. |
| `0x8005D0FC` | `Hud_draw_stage_health_bar` | func | Code: HUD record 5 in func_8005C2B8; st17/text_8011552C.c caps D_800C1B6C at D_800C1B6E and uses their ratio in a stage controller. |
| `0x80059728` | `Moji_cmd_E2_answer_branch` | func | Code: command table word 0x8008ACA4 (opcode E2); pad input selects one of two message starts via func_8005382C. |
| `0x80057E50` | `Moji_draw_CD_write_number_glyphs` | func | Code: draw table word 0x8008ADF8 (opcode CD); Timer_write_glyphs and the cached clock template write the digits in place. |
| `0x80059B44` | `Moji_cmd_E6_build_stock_choices` | func | Behaviour and dispatch position (m7-mainname1 r1). Moji command table at 0x8008ACB4, immediately before E7; Moji_cmd_E7_call_stock_choice uses the selected stock deficit and st06 func_8010E4C4 replenishes the six counters during purchase. |
| `0x800207F8` | `Debug_text_format_number` | func (proposed) | Behaviour (m7-mainname1 r1). The numeric conversion branch of func_8001FE38 supplies the encoded base, prefix, width and destination cursor. The call is in the FAKEMATCH(ps1-varargs) body, which keeps its original tokens. |
| `0x80019760` | `Load_screen_transform_points` | func | Code: the loading spin step func_80018534 sets angle and scale and consumes the transformed quad corners from D_80099190. |
| `0x8001AC58` | `Sound_command_start_sep` | func | Behaviour (m7-mainname1 r1). D_80082C64[1] handles sound command rows of kind 1. It resolves a bank and SEP, compares the slot priority, and calls SsSepOpen and SsSepPlay. |
| `0x8003E4A8` | `Actor_action_clear_obstruction` | func | Behaviour (m7-mainname1 r1). `D_80089FA4[0xA]` is selected by the nonzero direction from map probe `func_8004AF28` in `Actor_action_step`. Moves the actor in that direction and advances once the probe clears. |
| `0x8003F5D8` | `Actor_action_choose_idle` | func | Behaviour (m7-mainname1 r1). Slot 0 of `D_80089FF8` through `Actor_action_step`, paired with `Actor_action_stand` in the body table. Checks targeting, held and newly pressed buttons and tries weapon and movement starters. |
| `0x8003DA34` | `Actor_action_jump` | func | Behaviour (m7-mainname1 r1). `func_800406A8` enters slot 7 of `D_80089FA4` on a newly pressed jump button. After the take-off animation it sets negative vertical speed, steers with `Actor_stick_step` and applies a stronger deceleration after release. |
| `0x80041B8C` | `Actor_step_scripted_pose` | func | Behaviour (m7-mainname1 r1). Slot 3 of `D_80089F94` through `Actor_mode_step`. The item pickup in `st0d/text_80104C9C.c` sets player mode 3 and writes the request at +0x448. The handler holds the saved pose until the scene returns the actor to mode 1. |
| `0x80067B7C` | `Moji_format_stage_clock` | func (proposed) | Behaviour (m7-mainname1 r1). st15/text.c calls it before opening the clock text; the stage's elapsed counter is converted to glyphs with D_8008D028. The rename reaches st15. |
| `0x80066F40` | `Card_format_step` | func | Behaviour (m7-mainname1 r1). D_8008FD20[4] is the save/load screen route for this step. It polls with Card_probe and runs Card_format after a confirmed save-side request. |
| `0x8003E224` | `Actor_action_leap_sideways` | func | Behaviour (m7-mainname1 r1). Actor_action_step dispatches D_80089FA4[9]. func_80040710 and func_80040764 select the side. The handler first applies signed sideways speed, then forward movement with gravity and a landing transition. |
| `0x8003E860` | `Actor_action_reel_from_hit` | func | Behaviour (m7-mainname1 r1). Actor_action_step dispatches D_80089FA4[0xC]. Actor_hit_reaction_start selects this slot for an airborne hit, a hit with mask 0x41000000 or depleted life, and Player_hit_react also selects it when the accumulated damage passes its threshold. |
| `0x8003C07C` | `Player_step_input` | func | behaviour: Game_step_frame calls it to copy the controller or scripted input, then advance each live player mode; D_800C0C26 is PadState.now (include/padstate.h). |
| `0x80042B58` | `Weapon_step_sustained_special` | func | behaviour: slots 4, 7, 12 and 13 in Weapon_special_handlers agree with the special-weapon menu order at D_8008DBF8; a held trigger and positive slot count keep the action going. |
| `0x80098568` | `Nearobj_switch_cooldown` | data | behaviour: Nearobj_pick_nearest sets 0x18 frames on a change, counts down and rejects a different candidate while nonzero; Nearobj_state_clear zeros it. |
| `0x80098564` | `Nearobj_selected_id` | data | behaviour: Nearobj_pick_nearest holds the selected record's ID here for its switch cooldown; Nearobj_state_clear zeros it. |
| `0x80063334` | `Dbg_menu_step_headgear` | func | behaviour: D_8008DBE0 slot 2; the two labels at D_8008DCF8 identify the headgear option; syncs f16A with sound entry selection. |
| `0x80063604` | `Dbg_menu_step_pad_layout` | func | behaviour: D_8008DBE0 slot 3; D_8008DD18 has two layout rows and Actor_pad_masks_load applies the selected row. |
| `0x80063058` | `Dbg_menu_step_normal_weapon` | func | behaviour: D_8008DBE0 slot 0; the two rows at D_8008DCD8 select the mode used for normal weapon dispatch at Weapon_dispatch_normal. |
| `0x800150E0` | `Motion_step_object` | func (historic proposal) | Behaviour (m7-mainname1 r1). Active state from `func_80014AC0` and slot 1 of `D_80082104`. Steps `Motion_script_run`, applies velocity and handles sound and animation. The coordinate update shifts signed velocity values; reviewing that expression is outside the naming pass. The name was applied in [m7-mainname6 r1](naming-log.md#m7-mainname6-r1). |
| `0x80021548` | `Map_scan_rows` | func | behaviour: alternate yaw path of func_80020BB4; walks rows, clips column spans and sends nonzero tiles to Map_cell_cull. |
| `0x8005C9BC` | `Hud_draw_life_gauge` | func | Behaviour (m7-mainname1 r1). Called by `func_8005C2B8` when HUD bit 1 is set. Selects the gauge frame, uses the maximum-life halfword at 0x800B5260 for its height and the current-life halfword at 0x800B521E for the fill. Draws each part with `func_8005D298`. |
| `0x80033A28` | `Actor_anim_unpack_pose` | func (proposed) | Behaviour (m7-mainname1 r1). Called when `func_800322A8` or `func_80032304` selects an animation frame. `func_80017684` copies the packed pose, then this routine decodes 25 scratchpad vectors including the signed root. Symbol deferred because references reach active overlay code. |
| `0x80065AA8` | `Game_restore_saved_work` | func (proposed) | Behaviour (m7-mainname1 r1). Restore path of `Game_init_state` when mask 0x01 of Game_work byte 0x82 is set. Copies the saved fields from the backing globals at 0x800B5ED8 and 0x800B7AB0, bounds the saved counters and resets transient requests. The adjacent globals passed to `PS1_SET_BYTE_PAIR` require a layout ruling before a symbol rename. |
| `0x80043A8C` | `Projectile_step_homing` | func (proposed) | behaviour: func_800437A8 dispatches slot 1 of D_8008A0D8; uses func_80033F04 to steer toward the target. The existing StgPos view of a local SVECTOR and its fourth halfword need a layout review before renaming. |
| `0x8002AB70` | `Stg_model_draw_colour_attributes` | func | Behaviour (m7-mainname1 r1). Slot 4 in `D_800898D0`. Projects the model position, selects a list by depth, builds the camera-relative matrix and calls `func_8002AEE4`; the drawer uses supplied colour attributes. |
| `main 0x800364B0` | kept, proposal `Chase_step_toward_player` | func | Behaviour (m7-mainname1 r1). func_8003648C and stage callers supply the actor and yaw. func_80033F04 steers toward the player, func_80049C54 checks the move, and func_8005EBD4 gates the arrival result. Shared declarations, stage callers and fixtures defer the symbol rename. |
| `main 0x80036D40` | kept, proposal `Chase_step_toward_object` | func | Behaviour (m7-mainname1 r1). The four-slot caller supplies near-object chase records. The routine steers toward each target, frees the slot on termination, and sets the stored flag on arrival. Shared PC fixtures defer the symbol rename. |
| `0x8005ED9C` | `Start_choice_list_step` | func | Behaviour (m7-mainname1 r1). Entry 2 in D_8008DBB0. Opens the START choice list, prompts for the selected choice, dispatches its action on confirmation and clears the screen state on exit. |
| `0x80056820` | `Moji_draw_B7_scroll_choice_cursor` | func | Behaviour (m7-mainname1 r1). Moji draw table D_8008AAC4 entry 0xB7. Moves the scripted cursor, adjusts and draws scroll arrows at the list edges, and starts the selected entry through func_8005382C. |
| `0x8003D1E0` | `Actor_action_steer_forward` | func | Behaviour (m7-mainname1 r1). Entry 3 of the D_80089FA4 action table in Actor_action_step. Reads held and newly pressed buttons, requests animation and pool commands, and steers local movement before slowing and clearing the action. |
| `main 0x80031A4C` | `Pool_defer_classE0_free` (proposed) | func | Records the slot's bit in the pending word for the class 0xE0 pool at D_800BF118, masks it by in-use bits and clears the active byte. func_8002EE90 and stage overlays share the entry. The existing native fixture covers every slot. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031824` | `Pool_defer_class20_free` (proposed) | func | Adds the slot from D_8009F108 (stride 0x3C0) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step and stage actor callers hand it class 0x20 records. The existing fixture covers the address-zero sentinel and the PS1 shift count. The callers span main and stage lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003187C` | `Pool_defer_class40_free` (proposed) | func | Adds the slot from D_800C3580 (stride 0x5A4) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step hands it class 0x40 records, and stage overlay callers use the same pool. The callers span main and stage lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800318D8` | `Pool_defer_class60_free` (proposed) | func | Adds the slot from D_8009CF88 (stride 0x10C) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step and overlay callers use the 32-slot class 0x60 pool. Its existing fixture enumerates all 32 slots. The callers span main and stage lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031930` | `Pool_defer_child_effect_free` (proposed) | func | Adds the slot from D_800BFB20 (stride 0x10C) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step and effect callers release slots from the 16-slot child-effect pool. Its existing fixture checks the pending word and record byte. The callers span main and stage lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800319F4` | `Pool_defer_classC0_free` (proposed) | func | Adds the slot from D_800A2D08 (stride 0x24) to the pending-free bits, masked by the occupied slots, and clears the first byte. The main object release step releases class 0xC0 records. Its existing fixture checks the pending word and the active byte. The callers span main and stage lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800123FC` | `Frame_vsync_cb` | func | Behavioural name, the main counterpart of Logo_vsync_cb. Game_system_init installs it through VSyncCallback, and func_80012C80 reinstalls it after restoring callbacks. It increments Frame_vsync_count and returns the volatile value. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80011C90` | `Game_run_frame_loop` (proposal) | func | Behaviour. Initializes the system and boot thread, paces the game on VSync, flips display buffers and runs the thread and draw work. FAKEMATCH(volatile). [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8001246C` | `Debug_draw_crash_screen` (proposal) | func | Behaviour. The exception event handler draws register and memory pages from the faulting thread and cycles them from pad input. FUNCTIONAL. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80010000` | `Debug_exception_name_table` | data | Layout and behaviour. func_8001246C copies sixteen linked PS1 string addresses and indexes them by the exception code. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80080858` | `Debug_crash_header_rows` | data | Layout and behaviour. Three linked CrashRow records select coordinates and a text pointer for the title and the two recognized break codes in func_8001246C. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x800979A4` | `Debug_crash_hex_format` | data | Layout and behaviour. The linked %08x string formats the EPC, register values and unfamiliar break codes in func_8001246C. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80012938` | `Debug_install_crash_handler` | func | Behaviour. Registers and enables BIOS exception event 0xF0000010 with func_8001246C when the debug flag is clear. The handle is saved in Debug_exception_event_handle. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x80012424` | kept | func | Toggles D_80097864 when pad 1 has mask 0x0F00 and pad 2 has mask 0x2000. Its registration or caller is unverified. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004559C` | `StgFx_begin_shot_sprite` (proposed) | func | behaviour: state 5 of `StgFx_shot_effect_handlers` sets the first sprite origin, advances the state and plays positional sound 0x121. The origin tables are separate halfword labels within the same six-halfword span. A bounded declaration and index are needed before changing this function. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045608` | `StgFx_advance_shot_sprite` (proposed) | func | behaviour: state 6 sets the second sprite origin and advances to state 7. Shares the split halfword table and signed shift in `func_8004559C`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045650` | `StgFx_finish_shot_sprite` (proposed) | func | behaviour: state 7 sets the final sprite origin and selects state 4, which releases the record. Shares the split halfword table and signed shift in `func_8004559C`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004557C` | `StgFx_free_shot_effect` | func | behaviour: state 4 of `StgFx_shot_effect_handlers` is selected by the moving and sprite sequences. It releases the effect record through `func_80031988`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045980` | `StgFx_spray_release` | func | behaviour: state 4 of `StgFx_spray_handlers` releases its record through `func_80031988` after the non-contact countdown. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800316BC` | `Pool_take_classC0_object` (proposed) | func | behaviour: func_8002EA50 takes class 0xC0 objects from this 16-slot pool with a 0x24-byte stride. FUNCTIONAL with a registered first-free fixture. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031734` | `Pool_take_classE0_object` (proposed) | func | behaviour: func_8002EA50 and the scene-spawn path in func_8001E968 use this first-free allocator for class 0xE0. FUNCTIONAL with a registered fixture. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800317AC` | `Pool_take_classE0_slot` (proposed) | func | behaviour: reserves the requested index of the 0x50-byte class 0xE0 pool, unlike the first-free allocator. Overlay callers cross lanes and pass indices 0 through 31. The code guards only the upper bound. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031988` | `Pool_release_small_effect` (proposed) | func | behaviour: StgFx and overlay effect handlers release a 0x48-byte record by setting the pending-free bit in its bank and clearing its first byte. func_80031AA4 removes the bit from the in-use word. Shared callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031418` | `Pool_take_class20_actor` (proposed) | func | behaviour: `func_8001E968` and the spawn decoder in `game_8002D004.c` use this allocator for class 0x20. It takes the first free 0x3C0-byte slot; both callers are in decomp files. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031498` | `Pool_take_class40_actor` (proposed) | func | behaviour: `func_8001E968` and the spawn decoder in `game_8002D004.c` use this allocator for class 0x40. It takes the first free 0x5A4-byte slot; both callers are in decomp files. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031518` | `Pool_take_class60_actor` (proposed) | func | behaviour: `func_8001E968` and the spawn decoder in `game_8002D004.c` use this allocator for class 0x60. It takes the first free 0x10C-byte slot of the 32-slot bank; both callers are in decomp files. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031598` | `Pool_take_child_effect` (proposed) | func | behaviour: `func_80035724` and the SHL06/SHL09 effect spawners use the 16-slot 0x10C-byte bank. The rename would reach those overlays. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031DCC` | `Bearing_in_opposed_windows_vec` (proposed) | func | behaviour: shot and contact overlay callers test a VECTOR bearing against two windows, rotating the second by half a turn. Shared callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031E60` | `Bearing_in_windows_vec` (proposed) | func | behaviour: the stage 9 contact tests use two VECTOR bearing windows without an opposed center. Shared callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031EF0` | `Bearing_in_opposed_windows_svec` (proposed) | func | behaviour: short-vector counterpart of func_80031DCC, with the same half-turn adjustment of the second window. Shared callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031D5C` | `Bearing_step_toward_angle` (proposed) | func | behaviour: returns the signed halfword step toward the target angle along the selected arc, using the supplied limit when the residual reaches it. FUNCTIONAL with fixture coverage. Shared callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068290` | `Scene_prepare_takeoff_entry_1` | func | behaviour: row 1 of Scene_takeoff_handler_rows selects Flutter takeoff entry 1 in its first frame. Sets initial actor phase and flags for that entry. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8006849C` | `Scene_prepare_takeoff_entry_2` | func | behaviour: row 4 selects Flutter takeoff entry 2 when word0C is zero and clears flag mask 0x02 on actors 1 and 2. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) [m7-mainform2 r1](naming-log.md#m7-mainform2-r1) |
| `main 0x80068244` | `Scene_prepare_takeoff_entry_0` | func | behaviour: row 0 of Scene_takeoff_handler_rows resets the first actor's phase and selects Flutter takeoff entry 0 in its first frame. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80012BC4` | `Thread_init_slots` (proposed) | func | Initializes the thread slots and each slot's BIOS TCB status, copies nine routine addresses to THREAD_ROUTINES and selects slot 0. FUNCTIONAL with src/pc/functest/func_80012BC4.c. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001319C` | `Thread_clear_slot_tail` (proposed) | func | Uses the running slot address for two zeroing loops. The last byte store reaches +0x80, one byte beyond a ThreadSlot, through the inherited ThreadSlotClear view. Call path unconfirmed and the name remains proposed pending a layout review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80012F24` | `Thread_close_slot` | func | The linked word at 0x8008087C is copied into THREAD_ROUTINES by func_80012BC4. The handler clears the selected slot's state and calls CloseTh on its handle inside a critical section. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044A00` | `StgFx_step_growing_model` | func | behaviour: the state 1 row of `StgFx_growing_model_handlers` grows the record matrix by 0x1115 per axis, reduces its packed color, and advances to the release state when its timer expires. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044998` | `StgFx_init_growing_model` | func | behaviour: the state 0 row of `StgFx_growing_model_handlers` initializes the effect's model binding from its owner, sets the packed color to 0x02808080 and arms a 16-frame countdown. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004495C` | `StgFx_dispatch_growing_model` (proposed) | func | behaviour: the kind 0x81 entry at 0x80089A5C indexes `StgFx_growing_model_handlers` by byte 8. The outer dispatcher uses `ObjCall(ObjHdr *)` and this function takes `u8 *`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044A80` | `StgFx_finish_growing_model` | func | behaviour: state 2 in `StgFx_growing_model_handlers`; clears the effect's flag byte and calls `func_80031988` to release its pool slot. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A220` | `StgFx_growing_model_handlers` | data | behaviour: table followed by `func_8004495C` for kind 0x81, with initialization, growth and fade, release, and two empty handlers. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80043F34` | `StgFx_dispatch_effect` (proposed) | func | behaviour: kind 0x80 reaches the first word of the stage effect dispatch row at 0x80089A58. This handler selects its setup, update and release callbacks by byte +8. The outer ObjCall accepts ObjHdr *, while this handler has a u8 * parameter. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004493C` | `StgFx_finish_effect` | func | behaviour: state 2 in the kind 0x80 table. Returns the effect record to its 0x48-byte pool as the release counterpart to StgFx_init_effect. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A208` | `StgFx_effect_handlers` | data | behaviour: three PS1 addresses at 0x8008A208, selected by the kind 0x80 dispatcher. StgFx_init_effect, func_800441CC and StgFx_finish_effect take u8 * as the ObjFn call expects. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013578` | `Title_toggle_stage` | func | behaviour: `Title_state_handlers[0]`; toggles between the title and attract-demo stage, clears the entry index, sets the transition byte and restarts the main task. `main_task_controls.c` exercises both selectors. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013F8C` | `Title_advance_kind_after_fade` | func | behaviour: called after drawing the title backdrop during the title hold. Once the fade countdown is zero, advances the task kind and clears its step. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013F60` | `Title_advance_step_after_fade` | func | behaviour: title fade waits call this to advance the task step once `D_80098A72` reaches zero. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013890` | `Title_reset_task_state` | func | behaviour: `Title_state_handlers[3]` resets the title task kind and step, which sends it back to kind 0 on the next scheduler iteration. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045170` | `StgFx_step_scaled_sprite` (proposed) | func | behaviour: kind 0x84 state 1 refreshes its texture frame and scaled radius at countdown expiry and releases the record after six texture frames. The U/V reads step through alias labels D_8008A26C and D_8008A26D and need a row declaration before the rename. The linked D_8008A278 holds are six ones, so elapsed radius reads run through indices 1–5 of the eight-byte radius table. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800450B0` | `StgFx_init_scaled_sprite` | func | behaviour: kind 0x84 state 0 scales the initial billboard radius by signed f0C / 16, chooses the initial texture coordinates and hold, and advances to state 1. The kind 0x84 producer at st05 `func_8011D044` supplies f0C = 0x20 in `text_8011A194.c`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044BA0` | `StgFx_step_animated_sprite` (proposed) | func | behaviour: kind 0x82 state 1 advances a six-entry texture sequence and reads the radius at the elapsed count. The U/V reads index beyond the linked byte at D_8008A234 and need a bounded row view before changing the symbol. The first six entries in D_8008A240 each hold for one tick, so the eight-byte radius table covers the elapsed reads. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044AEC` | `StgFx_init_animated_sprite` | func | behaviour: kind 0x82 state 0 installs the initial billboard texture and radius, randomizes the angle and sets the first hold. With a nonzero byte at +0xC it plays positional sound 0x9B. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044AB0` | `StgFx_dispatch_animated_sprite` (proposed) | func | behaviour: main's kind 0x82 reaches this dispatcher at 0x80089A60. It selects the animated sprite's setup and frame handlers by byte +8. The outer `ObjCall(ObjHdr *)` expects a different parameter type from this function's `u8 *`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A250` | `StgFx_animated_sprite_handlers` | data | behaviour: two addresses for kind 0x82, indexed by `func_80044AB0` using byte +8, with setup at state 0 and the animation loop at state 1. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A288` | `StgFx_scaled_sprite_handlers` | data | behaviour: two addresses for kind 0x84, indexed by `func_80045074` using byte +8, with setup at state 0 and the scaled animation loop at state 1. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800136B8` | `Title_step_scene_hold` | func | behaviour: `Title_state_handlers[2]`; runs the backdrop and fade-in, draws `Title_draw_lower_quads` during the 0x384-frame hold, then starts and runs fade-out. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80012FEC` | `Thread_load_slot_program` | func | behaviour: opens a program over the development link, loads the named thread slot and its image, flushes the cache, and starts that thread via `func_80012E10`. Its linked word at 0x8008088C is copied to the RAM thread jump table by func_80012BC4. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800135DC` | `Title_start_scene` | func | behaviour: `Title_state_handlers[1]`; clears the pools and ordering scratch, installs the title tables, then starts kind 2 (`Title_step_scene_hold`). [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80012988` | `Debug_move_memory_cursor` (proposed) | func | behaviour: called by the 0xF0000010 crash viewer to move the current memory page by a pad-selected stride within its original RAM or scratchpad region. `actor_anim.c` and `game_80017618.c` cite the shared frame and are active in decomp. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800130D0` | `Thread_reload_current_program` | func | behaviour: reads the program into the running slot over the development link, flushes the cache, and requests a reopen via `func_80012F78`. Its linked word at 0x80080890 is copied to the RAM thread jump table by func_80012BC4. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031AA4` | `Pool_flush_pending_frees` (proposed) | func | behaviour: the stage frame steps flush each pending-free word into its paired in-use word. `src/pc/functest/func_80031AA4.c` covers all eight pairs and checks neighboring state. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031F84` | `Bearing_turn_quadrant` (proposed) | func | behaviour: picks a rotated bearing and window code; callers include overlay actor turn handlers. FUNCTIONAL; the callers' interpretation of the upper bits is unverified. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031BEC` | `Bearing_step_yaw` (proposed) | func | behaviour: uses `func_80031198` for the yaw toward the second position and returns a signed turn step. Overlay callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031CA4` | `Bearing_step_pitch` (proposed) | func | behaviour: uses `func_8003129C` for elevation and returns a signed turn step, the pitch twin of `func_80031BEC`. Overlay callers cross lanes. The inherited signed shift of the step limit also needs a ruling or approved form. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80031618` | `Pool_take_small_effect` (proposed) | func | behaviour: takes the first free 0x48-byte record of the two effect banks and clears its header. `StgFx_spray` and the effect-spawn paths in `game_8002D004.c` and `game_800426F8.c` initialize these slots. Active callers cross lanes. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80046B34` | `Stage_pickup_spray` (proposed) | func | The drop selectors func_80047148 and func_80047228 pass the first word of a row, which packs two (count, type row) pairs. The function allocates pickup records of object kind 0x87. Their handler path reaches Stage_effect_pickup_test and its zenny or refill award. FUNCTIONAL with a registered equivalence fixture. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80047148` | `Stage_pickup_drop_first` (proposed) | func | Selects a drop list by the caller's animation class and entry byte, then passes the first row's packed burst descriptor to func_80046B34. Shared overlay callers from the m7-callmap1 call map extend beyond this lane. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80047228` | `Stage_pickup_drop_row` (proposed) | func | Like func_80047148, but selects the caller's supplied row index from the 16-byte drop descriptors. Shared overlay callers from the m7-callmap1 call map extend beyond this lane. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80035724` | `Player_start_hit_effect` (proposed) | func | behaviour: The player hit pass in `game_8003450C.c` passes the `PL_WORK` record and side to allocate an effect, copy the side's position and decrement its eligible hit counter. FUNCTIONAL, with a registered equivalence fixture. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800355F0` | `Player_build_view_matrix` (proposed) | func | behaviour: Produces the inverse view transform. The argument supplies the negated X rotation, two player-record angle halfwords supply Y rotation, and the slot's position supplies translation. The inherited copy uses `Words32` over a `MATRIX`; a ruling on the copy form is needed before a rename. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003545C` | `Nearobj_slot_take` | func | behaviour: `func_80035724` passes an effect record and a row of `D_800A2F50` to take the first free near-object slot, set the slot bit in the global and row masks, and store the record's PS1 address. It is the allocation counterpart of `Nearobj_mask_clear`. `src/pc/functest/Nearobj_slot_take.c` exercises the real function. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068290` | kept | func | behaviour: takeoff script row 1 selects request entry 1, phases 0x0B and 0 for actor slots 1 and 2, and mask 0x02 for all four spawn records. The class 0x20 and 0x40 actor slots reach `func_80028DE0`, where mask 0x02 gates model drawing. The on-screen identities of the actors remain unverified. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068CE0` | `Scene_start_takeoff_script` | func | behaviour: `Scene_step_flutter_takeoff` calls this at scene step 3 to initialize the camera, install its command stream and the scene handler rows, spawn four records, and clear the word controlling the color overlay. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068508` | `Scene_step_joint_color` | func | behaviour: `Scene_step_color_ramp` calls this on the first ten joints. The halfword at 0x186 plus eight bytes per joint is the color read by the joint projector in `game_800203A8.c`; the RGB555 increment raises each channel by one. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068D64` | `Scene_run_takeoff_handler` | func | behaviour: `Scene_step_flutter_takeoff` calls the code address in the current script row via the word at +0xA4, while the state byte has a value other than 0xFF. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800680BC` | `Scene_set_takeoff_request` | func | behaviour: the takeoff script's rows call this with entries 0, 1 and 2. It writes STAGE_FLUTTER_TAKEOFF and the entry byte to the request block read by `func_80019C20` and the stage entry code in `game_8001F23C.c`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8009039C` | `Scene_takeoff_handler_rows` | data | behaviour: script address installed by the Flutter takeoff initializer. Its rows supply the per-state handlers and end conditions tested by the scene step. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008FF88` | `Scene_takeoff_spawn_records` | data | behaviour: the Flutter takeoff initializer passes four consecutive 0x14-byte entries from here to `func_8001EAE8` to spawn its scene objects. The linked slot words are 0, 1, 2 and 3. `func_8001E968` publishes the resulting addresses at D_800C4C6C, which is `StateRec.sub24` through `sub30`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008FFD8` | `Scene_takeoff_camera_commands` | data | behaviour: the Flutter takeoff initializer assigns this to the camera object's command cursor at D_800BC730 + 0xC0. `func_8001EC0C` advances the cursor by opcode and stops at -1. The linked stream begins at 0x8008FFD8 and ends at 0x80090398. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800459C0` | `StgFx_spray_hop` | func | behaviour: state 6 in `StgFx_spray_handlers` advances only the vertical component, shrinks the effect and advances to state 7 at nonnegative vertical speed. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800456D8` | `StgFx_spray_start` | func | behaviour: state 0 registers the kind 0x86 record with the stage bank, plays sound 0x9B, advances the state and prepares the tumble and contact test. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004569C` | `StgFx_spray_dispatch` (proposed) | func | behaviour: main object table `D_80089858[0x86]` selects this function, which dispatches `StgFx_spray_handlers` by the object's byte at +8. The outer main dispatch at `Effect_step_main_pool` calls this entry as `ObjCall(ObjHdr *)`; the C body is `void(u8 *)`. The name stays proposed pending typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045A7C` | `StgFx_spray_finish` | func | behaviour: state 7 of the kind 0x86 spray plays positional sound 0xCF and then releases the effect record. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800459A0` | `StgFx_spray_start_hop` | func | behaviour: contact sends the spray record to state 5, which sets initial vertical velocity and acceleration for `StgFx_spray_hop` and advances to it. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004548C` | `StgFx_move_shot_effect` | func | behaviour: kind 0x85 state 3 probes the path, integrates acceleration and velocity, updates packed RGB from the countdown, and advances to the free handler on expiry or collision. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045338` | `StgFx_prepare_shot_effect` | func | behaviour: kind 0x85 state 1 releases a record with the 0xFFFF angle sentinel. Otherwise prepares the next movement state and backs the position up by the inherited shot velocity when the billboard radius at +0x24 is at least 0x40. It then halves the radius. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045274` | `StgFx_init_shot_effect` (proposed) | func | behaviour: kind 0x85 state 0 loads the variant defaults and next state, with a billboard radius override for variants 0x10 and up. Its typed 12-byte rows span the separately linked words and bytes at 0x80097DF0 through 0x80097E07. Keep the initializer name proposed pending a bounded two-row declaration. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045400` | `StgFx_launch_shot_effect` | func | behaviour: kind 0x85 state 2 sets 16 steps of motion, sets velocity from the stored angle and a random Y component, and supplies vertical acceleration. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045238` | `StgFx_dispatch_shot_effect` (proposed) | func | behaviour: object dispatch kind 0x85 routes here; `Stg_shot_fx_spawn` in `st05/text_8011A194.c` and its peer in `shl_02/text.c` set that kind. The outer main dispatch at `Effect_step_main_pool` calls this entry as `ObjCall(ObjHdr *)`; the C body is `void(u8 *)`. The name stays proposed pending typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A290` | `StgFx_shot_effect_handlers` | data | behaviour: `func_80045238` indexes the kind 0x85 handlers with the byte at +8. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044D5C` | `StgFx_step_sprite_phase_1` (proposed) | func | behaviour: handler 1 for kind `0x83`; `Actor_draw_pool_48` passes slot +0x14 to `func_80029C18`, which reads the position, color, texture origin and radius. Updates vertical position, radius and color per variant until phase 2. The timer lookup indexes beyond the one-byte linked symbol D_80097DE5 for variants 1 and 2, so the name is proposed pending a bounded table view. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044E50` | `StgFx_step_sprite_phase_2` (proposed) | func | behaviour: handler 2 for kind `0x83` in `D_8008A258`; applies a packed-color decrement to all variants and variant 2 shrinks until phase 3. The timer lookup indexes beyond the one-byte linked symbol D_80097DE6 for variants 1 and 2, so the name is proposed pending a bounded table view. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044F44` | `StgFx_step_sprite_phase_3` (proposed) | func | behaviour: handler 3 for kind `0x83` in `D_8008A258`; lowers variant 0's Y by two per frame, then advances to `StgFx_countdown_free`. The timer lookup indexes beyond the one-byte linked symbol D_80097DE7 for variants 1 and 2, so the name is proposed pending a bounded table view. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044C94` | `StgFx_init_sprite` | func | behaviour: handler 0 of `StgFx_sprite_handlers`; sets the sprite primitive defaults, radius and initial timer. The renderer at `D_800898D0[0]` consumes the record starting at +0x14. Registered equivalence test retained. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80044C58` | `StgFx_dispatch_sprite` (proposed) | func | behaviour: linked `D_80089858[0x83]` dispatches via `StgFx_sprite_handlers`; spawners for kind `0x83` include `src/ovl/st03/text_8010EC54.c` and `src/ovl/st04/text_801061D8.c`. The outer main dispatch at `Effect_step_main_pool` calls this entry as `ObjCall(ObjHdr *)`; the C body is `void(u8 *)`. The name stays proposed pending typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A258` | `StgFx_sprite_handlers` | data | linked table of the kind `0x83` sprite initializer, three timed phases and `StgFx_countdown_free`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F580` | `Stage_queue_sound_entry` (proposed) | func | behaviour: queues a stage entry with `Cd_enqueue_6`, optionally frees the pools below the entry area and stores the ID in `Game_work.sound_entry`. Shared stage-overlay callers and PC wrap registrations keep the symbol proposed. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FCA4` | `Stage_set_boat_shop_entry_sound_id` (proposed) | func | behaviour: chooses the first entry file ID in `D_800893BC[STAGE_BOAT_SHOP]` at `0x80098258 + 2`, using the saved selector. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FB54` | `Stage_set_uptown_entry_sound_id` (proposed) | func | behaviour: chooses the first entry file ID in `D_800893BC[STAGE_UPTOWN]` at `0x80098210 + 2`, using the saved selector. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FB8C` | `Stage_set_clozer_sub_gate_entry_sound_id` (proposed) | func | behaviour: chooses the first entry file ID in `D_800893BC[STAGE_CLOZER_WOODS_SUB_GATE]` at `0x80098234 + 2`, using the saved selector. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FB24` | `Stage_set_attract_demo_sound_ids` (proposed) | func | behaviour: sets entry file IDs for entry indices 5 through 8 in `D_800893BC[STAGE_ATTRACT_DEMO]`. The table base is `0x800981FC`; the handler writes +0xC through +0x12. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FCE4` | `Stage_set_city_hall_return_entry_sound_id` (proposed) | func | behaviour: writes one entry file ID in `D_800893BC[STAGE_CITY_HALL_RETURN]` (base `0x80098270`, field `+6`) from saved selector +0x52. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FC50` | `Stage_set_south_cardon_sound_bank` (proposed) | func | behaviour: writes the bank ID in `D_800893BC[STAGE_SOUTH_CARDON]` (base `0x8009824C`) from saved selector +0x52 and scene flag 0x30. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FD3C` | `Stage_set_yass_plateau_sound_ids` (proposed) | func | behaviour: writes the bank and first entry file IDs at `D_800893BC[STAGE_YASS_PLATEAU]` (base `0x8009827C`). The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FD90` | `Stage_set_clozer_woods_sound_ids` (proposed) | func | behaviour: writes the bank and first entry file IDs at `D_800893BC[STAGE_CLOZER_WOODS]` (base `0x8009828C`). The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FDE4` | `Stage_set_cardon_flutter_sound_ids` (proposed) | func | behaviour: writes the first three entry file IDs at `D_800893BC[STAGE_CARDON_FOREST_FLUTTER]` (base `0x800982F8`), leaving them alone for saved selectors outside 0..4 and 11. The stage dispatcher calls the linked entry as void(void), while the body takes ObjHdr *; the name is proposed pending a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F9AC` | `Stage_set_downtown_entry_sound_id` (proposed) | func | behaviour: writes the first entry-specific file ID in `D_800893BC[STAGE_DOWNTOWN]` (base `0x800981E0`, field `+2`) using scene flags and the saved selector at `Game_work+0x52`. `Stage_main_step` and the stage request path consume that table. `docs/pc-card-t9.md` records the Continue path to this setter. The text address is in the stage callback table and the overlapping ObjCall table; its void parameter list needs a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F8DC` | `Stage_set_apple_market_sound_ids` | func | behaviour: writes the bank and first entry file IDs at `D_800893BC[STAGE_APPLE_MARKET]` (base `0x800981D0`). [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F828` | `Stage_set_cardon_forest_sound_ids` | func | behaviour: writes the bank and first three entry file IDs at `D_800893BC[STAGE_CARDON_FOREST]` (base `0x800981BC`). Existing RAM equivalence fixture retained under the new name. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FA94` | `Stage_set_city_hall_sound_ids` (proposed) | func | behaviour: writes the first and third entry file IDs at `D_800893BC[STAGE_CITY_HALL]` (base `0x800981EC`, fields `+2` and `+6`). The text address is in the stage callback table and the overlapping ObjCall table; its void parameter list needs a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001FBC4` | `Stage_set_lake_jyun_sound_ids` (proposed) | func | behaviour: writes three entry file IDs at `D_800893BC[STAGE_LAKE_JYUN]` (base `0x80098238`, fields `+2`, `+6` and `+8`). The text address is in the stage callback table and the overlapping ObjCall table; its void parameter list needs a typed dispatch review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F3C8` | `Stage_step_without_counters` (proposed) | func | behaviour: alternate of `Stage_main_step` without its frame counters; runs the stage step and sound, pool and player housekeeping. Dispatcher references reach decomp's `game_800155A4.c`. `PS1_SET_BYTE_QUAD` clears the four bytes at `PL_WORK+8` in a linked word store. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F5E4` | `Stage_sync_player_sounds` (proposed) | func | behaviour: queues one of three sound IDs when the corresponding player setting selects a different ID. Its callers include `Stage_main_step` and decomp's `game_800155A4.c`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F6C4` | `Stage_queue_sound_file` (proposed) | func | behaviour: chooses the requested stage's bank or the entry-specific ID and queues its file if the chosen sound is new; also called from decomp's `game_800485E4.c`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8001F740` | `Stage_refresh_entry_tables` (proposed) | func | behaviour: both main step variants refresh stage halfword lists via `Stage_copy_halfwords` and then call the active stage's setup entry in `D_8008980C`. This void(void) dispatcher indexes entries carrying ObjHdr * parameters, including its empty handler; the native call types need review. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80012C80` | `Thread_slots_run` | func | Behaviour. Runs one scheduler pass over four slots. The state byte and countdown select runnable slots, and a pending request closes and reopens the current slot. The main frame loop calls it once per pass. [m7-mainname6 r1](naming-log.md#m7-mainname6-r1) |
| `main 0x8001326C` | `Boot_init_task` | func | behaviour: entry 0 in the boot task table `Boot_task_handlers` initializes two black cover tiles and draw modes, resets screen-effect, message and stage work, queues CD file 0x1D and advances to the title entry. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013CA0` | `Title_continue_step` | func | behaviour: kind 5 in the title table `Title_state_handlers` opens and steps the memory-card load screen, then starts the main task on success or returns to the title menu. `Title_menu_step` selects kind 5 on Continue. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013420` | `Title_task` (proposed) | func | behaviour: establishes the title mode and dispatches the object handlers in `Title_state_handlers` until another task replaces it. Earlier proposal retained because the task is also published to overlays st01, st07 and st15. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80013E0C` | `Title_message_step` | func | behaviour: kind 6 in `Title_state_handlers` opens the text from `D_8008CB64` and returns to the menu on pad bit 0x08 or the option flag 0x40000000. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80080894` | `Boot_task_handlers` | data | behaviour: `func_800131FC` selects the boot handler with the state byte of `TaskStateRec`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80080950` | `Title_state_handlers` | data | behaviour: `func_80013420` selects the current title handler with the state byte of `TaskRec`, including kind 4 `Title_menu_step`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003BA58` | `Stage_apply_city_hall_level` (proposed) | func | behaviour: in the City Hall stage, applies the seven choices for the counter-derived level, with scene flags 0x243 and 0x23D. Its callers reach main files in the decomp pass. The seven record IDs depend on all slots being supplied by the stage records. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003B8B0` | `Stage_apply_record_level` (proposed) | func | behaviour: applies the counter-derived level to records with the requested tag, updates the counter and sets or clears the supplied scene flags. Its callers reach main files in the decomp pass. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003BC44` | `Stage_prepare_downtown_city_hall` (proposed) | func | behaviour: initializes counts and tagged records only in Downtown and City Hall, from `game_80037534.c` in the decomp pass. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003BD0C` | `Stage_reset_tagged_counter` (proposed) | func | behaviour: the Downtown and City Hall setup resets the supplied counter when an active stage record passes the tag and choice checks. The inherited cursor walks between struct members and needs a layout ruling before rename. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003BDC0` | `Stage_count_tagged_records` (proposed) | func | behaviour: the Downtown and City Hall setup counts records with a zero status halfword and either of the two supplied object tags. The inherited cursor walks between struct members and needs a layout ruling before rename. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045750` | `StgFx_spray_move` | func | behaviour: step 1 of the kind 0x86 effect spawned by `StgFx_spray` (`D_80089858[0x86]` dispatches through `StgFx_spray_handlers` at 0x8008A358). Integrates the effect's movement, resolves stage collisions and advances the state once the bounce slows. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045BC8` | `StgFx_spray_test_reach` | func | behaviour: called by steps 0 and 1 of kind 0x86. Tests the two target positions against the effect's box and selects the hop state 5 on contact. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80045AB4` | `StgFx_spray_tumble` | func | behaviour: kind 0x86's start and move steps call this to add two randomized turns, rebuild the rotation matrix and scale it uniformly. The rotation and scale operations match `Stage_pickup_tumble`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8008A358` | `StgFx_spray_handlers` | data | behaviour: the dispatcher for effect kind 0x86 indexes this table with the state byte at +8. Slots 0 and 1 start and move the spray record. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80097E64` | `StgFx_spray_scales` | data | behaviour: `StgFx_spray` uses this halfword table to initialize the scale for each effect type. The hop update uses one eighth of the same scale for its per-frame decrease. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80097E70` | `StgFx_spray_reaches` | data | behaviour: the contact check reads one halfword per effect type to set the extent of the test box for both target positions. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80014394` | `Title_draw_lower_quads` | func | behaviour: after `Title_draw_backdrop`, step 3 of the title hold object in `game.c` queues this pair of opaque quads at y 176 and 208. The name describes their screen placement. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8003430C` | `Nearobj_append_pair` (proposed) | func | behaviour: appends two linked near-object entries and copies the midpoint to selected objects. `game_800426F8.c` and overlay callers cross lane boundaries. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800341BC` | `Nearobj_append_single` (proposed) | func | behaviour: appends one linked near-object entry and copies its source to selected objects. `game_8003BE40.c`, `game_80047318.c` and overlay callers cross lane boundaries. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80063C30` | `Player_step_request` (proposed) | func | behaviour: starts each half of the posted request on the first player, waits on the message flags and applies the completion flags. FUNCTIONAL, with a registered equivalence fixture and caller in decomp's `game_800155A4.c`. Lane6's `34da81314` owns the current change to the request handler, so the local names stay as they are. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80063F28` | `Screen_fx_stop` (proposed) | func | behaviour: stops one screen effect or clears all four slots and notifies the sound/effect handler when a slot had started; callers include decomp's `game_8005ECE0.c`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80063EF0` | `Screen_fx_clear_slots` (proposed) | func | behaviour: clears all three words in each screen effect slot; callers include decomp's `game_800155A4.c`. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8004441C` | `Stage_fade_step` (proposed) | func | behaviour: the effect-step table drives the record's fade counter, grey colour and rotated scale, advancing the state on completion. Existing FUNCTIONAL proposal retained. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80043F70` | `StgFx_init_effect` | func | behaviour: handler 0 in the stage-effect dispatcher `func_80043F34` initializes the fade rates and matrix, selects the starting mode and advances the 0x48-byte record to step 1. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x800441CC` | `StgFx_step_effect` (proposed) | func | behaviour: handler 1 in `func_80043F34` runs the record's effect callback and either appends a near-object effect or updates the proximity counter. FUNCTIONAL, with a registered equivalence fixture. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068DAC` | `Scene_step_flutter_takeoff` | func | Behaviour. Scene start object runs this handler from its table at 0x800890E4. It queues the opening read, starts and drives the scene script, then sets flags 0x2EB and 0x55 for the transfer. The stage-18 chapter-6 route identifies scene 30 as Flutter takeoff (docs/pc-playthrough.md). [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x8006854C` | `Scene_step_color_ramp` | func | Behaviour. The scene script table D_8009039C selects this frame handler. It sets up the sub-records, steps ten entries and raises the three overlay colour channels to 0xFF. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `main 0x80068120` | `Scene_draw_color_overlay` | func | Behaviour. The takeoff step passes the script RGB channels and draw mode. This helper queues a full-screen semitransparent tile and its draw mode in the active ordering table. [m7-mainname2 r1](naming-log.md#m7-mainname2-r1) |
| `st14 0x801023E4` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st0e 0x8010A2A4` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st0b 0x80110B5C`, `st0b 0x80110EDC` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st0a 0x80111C3C`, `st0a 0x80111FBC` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st09 0x80116104`, `st09 0x801161E0` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st06 0x8011D4AC`, `st06 0x8011D82C` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st00 0x8010F674` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `main 0x8001E4C4`, `main 0x8001E968` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st1a 0x80116C10` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st19 0x80110630` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st14 0x8010EFF8`, `st14 0x8010F110`, `st14 0x8010F268`, `st14 0x8010FDB0`, `st14 0x80110130` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st1a 0x8010F9A8` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st09 0x8010F780` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st06 0x80108F6C` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st17 0x80109A58` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st0e 0x8010645C`, `st0e 0x80106380` | kept | func | Short behavior comments. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st03 0x8010F060` | `Stg_intro_step` | func | [m7-names64 r1](naming-log.md#m7-names64-r1) |
| `st10 0x80109074` | `Stg_intro_step` | func | m7-names64 r1 |
| `st12 0x80105DA0` | same | func | kept for now, proposed `Stg_intro_step` |
| `st1b 0x80107DCC` | `Stg_intro_step` | func | m7-names64 r1 |
| `st0a 0x80101F80` | `Stg_actor_shadow_step` | func | m7-names64 r1 |
| `st06 0x80108520` | `Stg_actor_shadow_step` | func | m7-names64 r1 |
| `st0c 0x80101E90` | same | func | kept for now, proposed `Stg_actor_shadow_step` |
| `st10 0x80101510` | `Stg_actor_shadow_step` | func | m7-names64 r1 |
| `st11 0x801007CC` | same | func | kept for now, proposed `Stg_actor_shadow_step` |
| `st0b 0x80104364` | same | func | kept for now, proposed `Stg_actor_setup_model_animation` |
| `st0a 0x80115900` | `St0a_shadow_handlers` | data | m7-names64 r1 |
| `st06 0x80124964` | `St06_shadow_handlers` | data | m7-names64 r1 |
| `st10 0x80113E90` | `St10_shadow_handlers` | data | m7-names64 r1 |
| `st0c 0x8010CE80` | `St0c_shadow_handlers` | data | m7-names64 r1 |
| `st11 0x80109C28` | `St11_shadow_handlers` | data | m7-names64 r1 |
| `include/ovl/stgrec.h` | `StgProbeRec` (`probe`) | type | behaviour (m7-matchsweep4 r1, corrected in m7-matchsweep4fix r1): the kinds that copy one of `f180[0..2]` into +0xC4 as one eight-byte SVECTOR copy (st0a `func_8010A6C0` and its st0c/st10/st11 copies); the reader of those positions is `func_80030418` (record and player +0xC4/+0xC6/+0xC8), called by the walker right after the `f180[0]` copy; the probe `func_80030628` reads +0x14/+0x16/+0x18 instead and writes its turned offset through its fourth argument (corrected again in m7-matchsweep4fix2 r1); `docs/record-kinds.md` "The shooter kind and the probe kinds" |
| `include/ovl/stgrec.h` | `StgShooterRec` (`probe`, `shooter`), `StgShooter308` (`cooldown`, `burst`, `countdown`) | type | behaviour (m7-matchsweep4 r1): the st0a/st0c/st10/st11 shooter: `func_8010B0A8` fires a shot, sets `countdown` = 0x46 and decrements `burst`; `func_8010B374` counts `countdown` down and reloads `burst` = 3, `cooldown` = 0x3C; `func_8010AF04` counts `cooldown` down. m7-matchsweep4fix r1: `prev_f80` (0x348, renamed from `f80_init` in m7-matchsweep4fix2 r1: `func_8010AC9C` stores f80 there, `func_8010B548` compares f80 with it and stores the current f80 back before it returns, so it holds the previous update's f80), `probe_shift` (SVECTOR 0x34C, 2/9/4 from `func_8010AC9C`, `func_80030628`'s third argument), `probe_offset` (VECTOR 0x354, the turned offset `func_80030628` writes) |
| `st0d 0x80102B14` (type) | `St0dVertexRec` (`vtx`) | type | behaviour (m7-matchsweep4 r1; extent cut to 20 in m7-matchsweep4fix r1): 20 eight-byte vertices from +0x180 whose pad halfword `func_80102B14` sets to a brightness (0x4210, 0xC210); 0x220..0x2C7 opaque (`pad220`), no handler of the kind reads it |
| `st19 0x80111B1C` | `St19_load_stage_request` | func | Copies a table row into the stage request at `D_800C3558`, sets the stage index to 0x19, and stores the supplied entry index. [m7-names61 r1](naming-log.md#m7-names61-r1) |
| `st19 0x80114E60` | `St19_setup_stage_entry` | func | Selects sound and sub-record setup calls from the stage ID in `D_800C4C58`. [m7-names61 r1](naming-log.md#m7-names61-r1) |
| `st17 0x80100BD0` | `St17_init_row_table` | func | Sets up a stage object and three row entries before calling `Stg_row_table_alloc`. [m7-names61 r1](naming-log.md#m7-names61-r1) |
| `st19 0x80104B80` | `St19_step_part_damage` | func | Applies damage to two tracked parts and spawns or moves their markers after their hit points fall below zero. [m7-names61 r1](naming-log.md#m7-names61-r1) |
| `st17 0x8010052C` | `St17_install_scratchpad_tables` | func | Installs six stage table addresses in scratchpad 0x58 through 0x6C and clears `D_800B5320`. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st17 0x80117A40` | `St17_request_entry_2arg` | func | Requests stage 0x17 with the supplied entry mode and resets the associated fields in the stage request record identified in `include/stgreq_ids.h`. Its first argument is unused. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st17 0x80117BEC` | `St17_copy_title_record_entry` | func | Reads a descriptor from `D_801219C8` and copies its halfwords into the selected title record in `D_800BBA94`. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st17 0x80119A14` | `St17_request_entry` | func | Requests stage 0x17 with the supplied entry mode and resets the associated fields in the stage request record identified in `include/stgreq_ids.h`, like st1e's `Stg_request_entry`. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st17 0x80119A78` | `St17_draw_screen_tint` | func | Queues a full-screen semitransparent tile and its draw mode, selecting its red value from scratchpad flags. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st19 0x8010FC58` | `St19_step_timed_sparks` | func | Advances the spark record counter on scratchpad mask 0x01, calls the spark drawing routine, and calls `func_80031988` at the table-selected time. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st19 0x8010FEC4` | `St19_init_table_model` | func | Selects a model table entry from `D_801183C0`, builds the record matrix with `RotMatrixYXZ` and `ScaleMatrix`, and copies the entry position. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st19 0x8010FCD4` | `St19_sparks_step_draw` | func | Proposed for the FUNCTIONAL routine. Advances the sixteen spark counters in the record and fills one primitive from `func_8002D464` per spark. [m7-names60 r1](naming-log.md#m7-names60-r1) |
| `st05 0x8010573C` | `St05_step_flag_606` | func | Consumes scene flag 0x606 to advance the handler and update the first record in `D_80138038`. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st05 0x8010582C` | `St05_step_flag_607` | func | Consumes scene flag 0x607 to advance the handler and update the record at `D_8013803C`. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st05 0x80105944` | `St05_step_flag_608` | func | Consumes scene flag 0x608 to advance the handler, then uses its timer and later scene flags to update the record at `D_80138040`. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st05 0x80105AA8` | `St05_step_flag_609` | func | Consumes scene flag 0x609 and updates the record at `D_80138044` as the handler and its timer advance. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st05 0x8012B484` | `St05_spawn_kind_1F` | func | Allocates a record with `func_80031518` and initializes kind 0x1F, position, sub-kind, owner index and slot. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st05 0x8012AFA0` | `St05_finish_scene_from_flags` | func | Requires flags 0x671 and 0x672, then selects a scene from 0x575 and 0x576 and updates completion flags. [m7-names61 r1](naming-log.md#m7-names61-r1) |
| `st05 0x8012C1F4` | `St05_step_message_32` | func | Requests message 0x32 through `func_80053A08` after the player readiness check and waits for the message and sound before resetting the record. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st05 0x8012C29C` | `St05_step_message_34` | func | Requests message 0x34 through `func_80053A08` after the player readiness check and waits for the message and sound before resetting the record. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st1a 0x80126780` | `Stg_init_tile_pair_flag_56` | func | Tests scene flag 0x56 during initialization and uses `Map_cell_tile` and `func_8003AC9C` to update two tiles when set. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st1a 0x80126550` | `Stg_init_tile_pair_flag_5A` | func | Tests scene flag 0x5A during initialization and uses `Map_cell_tile` and `func_8003AC9C` to update two tiles when set. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st1a 0x801265F4` | `Stg_init_tile_pair_flag_5B` | func | Tests scene flag 0x5B during initialization and uses `Map_cell_tile` and `func_8003AC9C` to update two tiles when set. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st1a 0x80126698` | `Stg_init_tile_pair_flag_5C` | func | Tests scene flag 0x5C during initialization and uses `Map_cell_tile` and `func_8003AC9C` to update two tiles when set. [m7-names59 r1](naming-log.md#m7-names59-r1) |
| `st08 0x80111A2C` | `Stg_five_tile_anim_init` | func | Initializes the five tile frame and tick slots advanced by `func_80111B08`. It is the first entry in state table `D_8011847C`. [m7-names56 r1](naming-log.md#m7-names56-r1) |
| `st08 0x80111D60` | `Stg_two_tile_anim_init` | func | Initializes the tile frame and tick slots advanced by `Stg_tile_anim_step`. It is the first entry in state table `D_80118508`. [m7-names56 r1](naming-log.md#m7-names56-r1) |
| `st1a 0x801130D0` | `Stg_text_advance_cursor` | func | m7-formfix1 r1. Advances the scrolling-text cursor once per frame. The markers 0x7E and 0x7F hold and restart it, respectively. |
| `st0e 0x8010381C` | `Stg_state_tint_step` | func | m7-names54 r1. Runs the stage record’s state handler and advances the packed tint or counts down its hold. The 272 B body shares the master family name from st13. |
| `st08 0x80108040` | `Stg_init_animated_object` | func | m7-remh0b r1: Initializes the animated object from the first table entry and stores its continuation table. |
| `st03 0x8010B6D0` | `Stg_init_fixed_position_object` | func | m7-remh0b r1: Initializes the stage object at a fixed position and facing, then starts animation zero. |
| `st08 0x80106254` | `Stg_init_inward_slide` | func | m7-remh0b r1: Initializes a mover from a random side facing inward and allocates its helper. |
| `st08 0x801055A4` | `Stg_init_paired_mover` | func | m7-remh0b r1: initializes the side-dependent mover and its linked helper; observed behaviour. |
| `st17 0x80102A44` | `func_80102A44` (retained) | func | m7-rul111h r1: spark packet; primitive identity unproven. Readable parameters/locals; [log](naming-log.md#m7-rul111h-r1). |
| `st1b 0x8010C3EC` | `func_8010C3EC` (retained) | func | m7-rul111h r1: stage-change handler; owning actor identity unproven. Readable parameters/locals; [log](naming-log.md#m7-rul111h-r1). |
| `st00 0x8010388C` | `func_8010388C` (retained) | func | m7-rul111h r1: step mover; owning actor identity unproven. Readable parameters/locals; [log](naming-log.md#m7-rul111h-r1). |
| `st0b 0x8010B6D8` | `func_8010B6D8` (retained) | func | m7-rul111h r1: group initializer; owning actor identity unproven. Readable parameters/locals; [log](naming-log.md#m7-rul111h-r1). |
| `st0b 0x8010D118` | `func_8010D118` (retained) | func | m7-rul111h r1: group initializer; owning actor identity unproven. Readable parameters/locals; [log](naming-log.md#m7-rul111h-r1). |
| `st0b 0x8011285C` | `func_8011285C` (retained) | func | m7-rul111h r1: camera sequence handler; owning actor identity unproven. Readable parameters/locals; [log](naming-log.md#m7-rul111h-r1). |
| `st1a 0x80101AC0` | `func_80101AC0` (retained) | func | m7-rul111g r1: initializes an effect and calls the screen flash helper; owning stage object unidentified. `rec`, `effect`, `linked_record` already describe their roles; [log](naming-log.md#m7-rul111g-r1-st1a). |
| `st18 0x80101A40` | `func_80101A40` (retained) | func | m7-rul111g r1: spawns an effect then lowers its fixed height; effect identity unknown. Parameter `rec`, local `position`; [log](naming-log.md#m7-rul111g-r1-st18). |
| `st0a 0x80109364` | `func_80109364` (retained) | func | m7-rul111g r1: table-driven spark packet; primitive/effect identity unknown. Locals `spark`, `color`, `table_value`, `last_value`; [log](naming-log.md#m7-rul111g-r1-st0a). |
| `st00 0x80104A08`, `st09 0x801088B0` | `Stg_kind_actor_init` | func | m7-rul29a r2: MATCHING (F730); every path sets the actor up from its per-kind descriptor (`D_80098844[f02]`: effect byte 0xF, hit points byte 8), then grounds it or, as variant 1 with its scene flag clear, hides it. Same name as the twins in both overlays. Locals `actor`, `hit_points`, `effect`; `D_8011BF50` / `D_8011DFAC` (stored in f78) and `D_80098844` keep their names. [Log](naming-log.md#m7-rul29a-r2) |
| `st13 0x80111E90` | `func_80111E90` (retained) | func | m7-solsw133 r1: MATCHING waiting-state handler; actor kind unknown, family copy st00 `func_8010AD08` outside pool. Parameter `obj`, locals `sub` and `countdown`; existing equivalence fixture retained. |
| `0x800B5206` | `Player_heading` | data | proposed; m7-solsw125 r1: player heading passed to the bearing-window test in st1a func_80116EBC; shared main and overlay users are outside this pool, so D_800B5206 stays unchanged. |
| `st02/text` | `Stg_scene_pair_spawn`, `Stg_scene_init_script`, `Stg_scene_step_spinning_actor`, `Stg_start_sequence_c`, `Stg_start_sequence_d` | funcs | These helpers spawn objects, initialize scripts, update actors or start sequences; [the log](naming-log.md#m7-solsw87-r1) gives evidence (m7-solsw87 r1). |
| `st02/text` | [93 proposals](naming-log.md#m7-solsw87-r1) | names | These proposed names follow the behaviour documented for each symbol in the linked log (m7-solsw87 r1). |
| `st02 0x80106108` | `Stg_texture_spawn_set` | func | proposed; m7-solsw88 r1: Allocates five stage-selected texture animators and releases the source. |
| `st02 0x801066E4` | `Stg_texture_update` | func | proposed; m7-solsw88 r1: Creates the texture-animator set on f0F == 0; otherwise dispatches by f03. |
| `st02 0x8010A628` | `Stg_glow_entries` | data | m7-solsw88 r1: Stg_glow_init seeds ten entries; func_8010469C draws them. |
| `st02 0x80107AD4` | `Stg_fx_parent_sprite_frames` | data | m7-solsw88 r1: func_80104D88 copies four texture frames into f22/f23/f24. |
| `st02 0x80107B14` | `Stg_burst_entries` | data | m7-solsw88 r1: Four quad records supply offsets and dimensions for Stg_burst_step. |
| `st02 0x80107B04` | `Stg_fx6_handlers` | data | m7-solsw88 r1: func_80105298 dispatches this table by f03. |
| `st02 0x80107B44` | `Stg_fx7_handlers` | data | m7-solsw88 r1: func_801056E8 dispatches this table by f3. |
| `st02 0x80107D0C` | `Stg_anim_scripts` | data | m7-solsw88 r1: Stg_anim_start selects a script address by script_id. |
| `st02 0x80107D78` | `Stg_anim_palette_bases` | data | m7-solsw88 r1: Palette bases are indexed by script_id * 3. |
| `st02 0x80107D7A` | `Stg_anim_palette_counts` | data | m7-solsw88 r1: Palette colour counts are indexed by script_id * 3. |
| `st02 0x80107D7C` | `Stg_anim_palette_fades` | data | m7-solsw88 r1: Palette fade flags are indexed by script_id * 3. |
| `st02 0x80107E1C` | `Stg_anim_handlers` | data | m7-solsw88 r1: func_80105D20 dispatches this table by f08. |
| `st02 0x80107EA0` | `Stg_texture_handlers` | data | m7-solsw88 r1: func_801066E4 dispatches this table by f03. |
| `StgFx +3` | `subtype` | field | proposed; m7-solsw88 r1: f3 selects the kind-7 subtype handler; the shared header stays unchanged. |
| `st02 0x80106054` | `Stg_anim_advance` | func | proposed; m7-solsw88 r1: Advances or jumps animation commands, updates images and returns -1 at completion. |
| `st02 0x80106200` | `Stg_texture_scroll_tile4` | func | proposed; m7-solsw88 r1: Cycles tile-4 UV columns from f0C and writes them through func_8002DE04. |
| `st02 0x8010628C` | `Stg_texture_animate_tile4` | func | proposed; m7-solsw88 r1: Cycles 14 tile-4 frames using D_80107E4C indices and D_80107E4D durations. |
| `st02 0x8010636C` | `Stg_texture_animate_tile5` | func | proposed; m7-solsw88 r1: Cycles five tile-5 frames using D_80107E4C indices and D_80107E69 durations. |
| `st02 0x8010644C` | `Stg_texture_animate_tile6` | func | proposed; m7-solsw88 r1: Cycles nine tile-6 frames using D_80107E4C indices and D_80107E75 durations. |
| `st02 0x8010652C` | `Stg_texture_animate_tile7` | func | proposed; m7-solsw88 r1: Uses D_80107E88 indices and D_80107E89 durations to cycle 12 frames in both tile-7 slots. |
| `st02 StgBurst +8/+10` | `height` / `width` | fields | proposed; m7-solsw88 r1: Stg_burst_draw uses w for y extent and h for x extent; w/h stay unchanged. |
| `st02 0x80105724` | `Stg_fx7_spawn` | func | proposed; m7-solsw88 r1: Allocates kind 7 at absolute coordinates or a yaw-rotated random parent offset. |
| `st02 0x80105884` | `Stg_fx_follow_spawn` | func | proposed; m7-solsw88 r1: Allocates a parent-following kind-7 sprite with offsets and mask 0x20. |
| `st02 0x8010592C` | `Stg_burst_draw` | func | m7-solsw88 r1: Draws a textured quad: w sets y extent, h sets x extent and tag selects texture. |
| `st02 0x80105A48` | `Stg_burst_spawn` | func | m7-solsw88 r1: Allocates a kind-7 subtype-3 burst at x/y and stores aux_value in f26. |
| `st02 0x80105DF8` | `Stg_anim_update` | func | proposed; m7-solsw88 r1: Advances expired commands, frees ended records and steps the palette. |
| `st02 0x80105E60` | `Stg_anim_palette_step` | func | proposed; m7-solsw88 r1: Blends palette RGB when fade is set; otherwise copies the previous image at tick zero. |
| `st02 0x801051EC` | `Stg_fx_source_child_update` | func | proposed; m7-solsw88 r1: Initializes a source and spawns pairs; children use the expansion update. |
| `st02 0x80105298` | `Stg_fx6_dispatch` | func | proposed; m7-solsw88 r1: Releases state-2 records; otherwise dispatches Stg_fx6_handlers by f03. |
| `st02 0x801052F4` | `Stg_fx6_spawn` | func | proposed; m7-solsw88 r1: Allocates a kind-6 source with parent, offset and subtype; returns NULL if full. |
| `st02 0x80105380` | `Stg_fx_fade_expand` | func | m7-solsw88 r1: Fades grey, moves y by -1 and grows size by 6; releases at timer zero. |
| `st02 0x80105464` | `Stg_fx_fade_expand_fast` | func | m7-solsw88 r1: Fades grey, moves y by -8 and grows size by 8; releases at timer zero. |
| `st02 0x8010554C` | `Stg_fx_follow_parent` | func | m7-solsw88 r1: Follows the parent fixed-point position plus stored offsets; releases in state 2. |
| `st02 0x80105618` | `Stg_burst_step` | func | m7-solsw88 r1: Decrements y; releases when y <= 0, otherwise draws four translated burst entries. |
| `st02 0x801056E8` | `Stg_dispatch_subtype` | func | proposed; m7-solsw88 r1: Dispatches Stg_fx7_handlers by the f3 subtype selector. |
| `st02 0x80104A4C` | `Stg_fx_trail_init` | func | proposed; m7-solsw88 r1: Initializes stage-specific trail texture, grey colour and motion accumulators. |
| `st02 0x80104AB8` | `Stg_fx_trail_step` | func | proposed; m7-solsw88 r1: Follows the parent, cycles frames and attempts a child spawn every four calls. |
| `st02 0x80104CCC` | `Stg_fx_source_child_update` | func | proposed; m7-solsw88 r1: Initializes/steps a source trail; detached children use the orbit update. |
| `st02 0x80104D30` | `Stg_fx_parent_sprite_init` | func | proposed; m7-solsw88 r1: Initializes stage-selected sprite texture, grey colour and frame zero. |
| `st02 0x80104D88` | `Stg_fx_parent_sprite_step` | func | proposed; m7-solsw88 r1: Rotates the parent-relative offset and cycles Stg_fx_parent_sprite_frames. |
| `st02 0x80104EC8` | `Stg_fx_parent_sprite_update` | func | proposed; m7-solsw88 r1: Initializes and steps the parent-relative sprite only when f0D == 0. |
| `st02 0x80104F1C` | `Stg_fx_expand_step` | func | proposed; m7-solsw88 r1: Steps D_80107AE4 colours, grows size to 0x120 and releases at frame 8. |
| `st02 0x80104F9C` | `Stg_fx_child_update` | func | proposed; m7-solsw88 r1: Sets mask 0x02 once, then calls the expanding-child step. |
| `st02 0x80104FF8` | `Stg_fx_expand_spawn_pair` | func | proposed; m7-solsw88 r1: Spawns two differently sized children at a yaw-rotated parent offset. |
| `st02 0x80104550` | `Stg_glow_init` | func | m7-solsw88 r1: Seeds ten glow entries and advances f08. |
| `st02 0x8010469C` | `Stg_glow_draw` | func | proposed; m7-solsw88 r1: When f0D != 0, draws scaled glow entries into the ordering table. |
| `st02 0x80104870` | `Stg_glow_update` | func | proposed; m7-solsw88 r1: When f0D != 0, initializes glow state once, then draws the glow. |
| `st02 0x801048C0` | `Stg_fx_orbit_step` | func | proposed; m7-solsw88 r1: Steps radius/angle, rotates by yaw and adds the parent position. |
| `st02 0x80104A04` | `Stg_fx_child_update` | func | proposed; m7-solsw88 r1: Sets mask 0x02 once, then calls the detached-child orbit step. |
| `st1e St1eScroll +0x06` | `St1eScroll.line_in_row` (keeps `h`) | field | proposed (m7-solsw91 fix 1): within-row line counter read/reset/advanced by `func_80102FD8`; member spelling unchanged. |
| `st1e 0x801033B4` | `Stg_anim_start` | func | proposed (m7-solsw91): Loads script/first command by script_id, initializes duration/image/ticks, then enters state 1. |
| `st1e 0x80103450` | `Stg_anim_update` | func | proposed (m7-solsw91): Counts shown ticks, advances expired entries, requests release on end, and updates the palette. |
| `st1e 0x801034B8` | `Stg_anim_palette_step` | func | proposed (m7-solsw91): Blends previous/current RGB15 palettes by shown/entry ticks, or copies the previous palette once. |
| `st1e 0x801036AC` | `Stg_anim_advance` | func | proposed (m7-solsw91): Advances/jumps a four-byte command list, returns -1 at timed end, and reloads duration/image. |
| `st1e 0x80103760` | `Stg_spawn_node_animators` | func | proposed (m7-solsw91): Allocates five kind-6 nodes indexed 0..4, loads stage-selected node headers, propagates mask 0x20, releases spawner. |
| `st1e 0x80103858` | `Stg_step_node_pair4_cycle` | func | proposed (m7-solsw91): Node sublist 0, pair 4: mask 0x18 of the incremented counter selects four even bytes in table row 0. |
| `st1e 0x801038E4` | `Stg_step_node_pair4_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 4: a 14-frame cell/tick sequence updates four even bytes of table row 0. |
| `st1e 0x801039C4` | `Stg_step_node_pair5_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 5: a five-frame cell/tick sequence updates four even bytes of table row 0. |
| `st1e 0x80103AA4` | `Stg_step_node_pair6_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 6: a nine-frame cell/tick sequence updates four even bytes of table row 0. |
| `st1e 0x80103B84` | `Stg_step_node_pair7_sequence` | func | proposed (m7-solsw91): Node sublist 0, pair 7: a 12-frame sequence on a six-column sheet updates coordinate bytes in table rows 0 and 1. |
| `st1e 0x80102FA4` | `Stg_init_sprite_scroll` | func | behaviour (m7-solsw91): D_801058DC state 0 clears scroll control/counters; pool dispatcher; no family; `rename.py`. |
| `st1e 0x801031D8` | `Stg_finish_sprite_scroll` | func | behaviour (m7-solsw91): D_801058DC state 2 increments scene byte +5 and releases scroll record; no family; `rename.py`. |
| `st1e 0x8010320C` | `Stg_draw_scroll_sprite` | func | behaviour (m7-solsw91): called three times per row by the pool scroll; emits/links an FT4 from sprite UVs; no family; `rename.py`. |
| `st1e 0x80105330` | `Stg_scroll_sprite_data` | data | behaviour (m7-solsw91): 195 four-byte sprite entries then 168 four-byte scroll rows; users confined to pool and its PC fixture; `rename.py`. |
| `st1e 0x801000AC` | `Stg_install_object_tables` | func | behaviour (m7-names62 r1): Installs six object-table addresses in scratchpad 0x58..0x6C and clears D_800B5320. |
| `st1e 0x8010029C` | `Stg_dispatch_entry_controller` | func | proposed (m7-solsw91): Stage/entry bytes select a nested handler table; invokes it on D_800989F8. |
| `st1e 0x80101118` | `Scene_call_active_handler` | func | proposed (m7-solsw91): Unless f08 is 0xFF, calls word 1 of the callback table at fA4 on the record. |
| `st1e 0x80101158` | `Stg_step_scene_controller` | func | behaviour (m7-names62 r1): Waits for player/fade/cue, starts the script, steps callbacks, then prepares a stage-0x15 request. |
| `st1e 0x80101930` | `Stg_spawn_radial_effect_38` | func | behaviour (m7-names62 r1): Allocates kind 0x38 and stores its center x/z, zero radius, heading and radial speed. |
| `st1e 0x801019C0` | `Stg_step_radial_effect` | func | behaviour (m7-names62 r1): Grows fDC by fE0; positions x/z around fCC/fD4 using sine/cosine of fDE; updates position and matrix. |
| `st1e 0x8010033C` | `Stg_request_entry` | func | behaviour (m7-solsw91): stage 0x1E + entry request; `stgreq_ids.h`, six pool callers; `rename.py`. |
| `st1e 0x80101078` | `Stg_start_scene_script` | func | behaviour (m7-solsw91): state 3 of `Stg_step_scene_controller`; starts D_8010496C, spawns 12 actors + kind-6 effect; `rename.py`. |
| `main 0x8003BE6C` | `Actor_reset_stage` (proposed; `func_8003BE6C` retained) | func | behaviour: reset an actor for a stage, copying its D_8008A04C row (func_800425FC) and restoring defaults or Cd_sector_ring save fields. MATCHING, m7-solsw50 r1; a complete rename reaches PC fixtures outside this worker's source pool. |
| `st05 0x801090AC` | `Stg_turn_relative_to_player` | func | behaviour: updates the heading from the player and object positions through `func_80031BEC`. Same 236 B body as the named st03 copy at `0x8010641C`. MATCHING (D7 R2). [m7-names55 r1](naming-log.md#m7-names55-r1) |
| `main 0x80013578` | `Title_toggle_stage` (proposed; `func_80013578` retained) | func | m7-solsw20 r1: title task kind 0 toggles task byte 3, selects stage 1 or 7, clears the sub-index, writes the transition byte and restarts the main task; MATCHING. A complete rename reaches PC fixtures outside this worker's source pool. |
| `st1d 0x8010D27C` | `func_8010D27C` (retained) | func, FUNCTIONAL | Initializes actor type, descriptor life, hit flags, motion and animation; actor kind uncertain. Readable `actor_bytes`, `tail`, `type_life` locals retained in the restored FUNCTIONAL body; private tail view removed after D7 review (m7-solsw16 r1). |
| `st0e 0x80102724`, `st1d 0x80108670` | `Stg_actor_variant_init` (retained) | func, FUNCTIONAL | Initializes actor life, descriptor flags, motion and animation. Short comment and readable `actor`, `block`, `type_life`, `type_flags` locals retained in the restored FUNCTIONAL bodies; +0x384 remains uncertain and the private tail view is removed (m7-solsw16 r1). |
| `st0e 0x80104A80`, `st1d 0x8010A9CC`, `st1d 0x8010F5DC` | `Stg_actor_reaction_begin` / `Stg_actor_reaction_begin_alt` | func, FUNCTIONAL | Animation D/E from the hit flag, heading saved at +0x380 and one-frame tint hold at +0x387. Short comments and readable `actor`, `reaction`, `tint` locals retained in the restored FUNCTIONAL bodies; private tail view removed after D7 review (m7-solsw16 r1). |
| `main 0x800534E0` | `Contact_carry_position` (applied in m7-mainname3 r1) | func | m7-solsw1 r1: carries the previous position with an object's translation and change of rotation for the contact helpers; MATCHING. The earlier pass deferred the rename because it reached PC fixtures outside its source pool. |
| `st0d 0x801060A4` | `func_801060A4` (retained) | func | m7-solsw11 r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st03 0x8010885C` | `func_8010885C` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st04 0x80102E34` | `func_80102E34` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st0a 0x801056F0` | `func_801056F0` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st0b 0x80107F78` | `func_80107F78` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st10 0x80103010` | `func_80103010` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st11 0x801022CC` | `func_801022CC` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st12 0x801027E0` | `func_801027E0` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st19 0x80101B4C` | `func_80101B4C` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; FUNCTIONAL (D7 countdowns pointer refused, m7-mfdemote1b) |
| `st1a 0x8010A218` | `func_8010A218` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; MATCHING |
| `st1b 0x801031BC` | `func_801031BC` (retained) | func | m7-retry7c r1: random action chooser; actor identity unknown; readable action/countdown locals and three-field tail; MATCHING |
| `st10 0x8010AF9C` | `Stg_shot_init` (was `func_8010AF9C`) | func | behaviour: shot initialization, random aim spread, matrix and velocity, effect and nearby registration; MATCHING family of st05 Stg_shot_init (m7-retry7b r1) |
| `st11 0x801076F8` | `Stg_shot_init` (was `func_801076F8`) | func | behaviour: shot initialization, random aim spread, matrix and velocity, effect and nearby registration; MATCHING family of st05 Stg_shot_init (m7-retry7b r1) |
| `st0a 0x801131C4` | `Stg_shot_init` (was `func_801131C4`) | func | behaviour: shot initialization, random aim spread, matrix and velocity, effect and nearby registration; MATCHING family of st05 Stg_shot_init (m7-retry7b r1) |
| `st0c 0x8010A5E0` | `Stg_shot_init` (was `func_8010A5E0`) | func | behaviour: shot initialization, random aim spread, matrix and velocity, effect and nearby registration; MATCHING family of st05 Stg_shot_init (identical asm, `tools/families.py`; the last `func_` copy; m7-names45 r1) |
| `0x8001B3E4` | `Cd_loader_init` | func | behaviour: `CdInit` retry loop, resets the loader's state and zeroes the request queue, sends CdlSetmode (0xE) |
| `0x8001B4CC` | `Cd_state_read_buffer` | func | behaviour: four-step state handler: wait for the drive, `Cd_set_mode(0xA0)`, start the buffered read of file `[req+4]` into `[req+8]` (installs `Cd_ready_cb_buffer`), wait up to 0x96 frames (error bit 2), finish |
| `0x8001B858` | `Cd_state_dispatch` | func | behaviour: calls the handler `D_80087670[<request word at +8>]` |
| `0x8001C7F0` | `Cd_sync_cb_advance` | func | behaviour: sync callback `Cd_state_seek` installs: advances `Cd_state` and clears the sync callback |
| `0x8001C824` | `Cd_state_seek` | func | behaviour: four-step state handler: converts the sector number at `[req+8]` with `CdIntToPos`, issues command 0x16 (SeekP in psx-spx; SeekL is 0x15), waits for the sync callback (0x96-frame timeout, error bit 2), then finishes the request |
| `0x8001CAAC` | `Cd_request_finish` | func | behaviour: removes the head record of `Cd_request_queue` (shifts the rest down 0x10, steps `Cd_request_tail` back), resets `Cd_state` and the sub-state |
| `0x8001CB30` | `Cd_pause_plain` | func | behaviour: clears `Cd_error_flags`, the ready callback, installs `Cd_sync_cb`, issues command 9 (CdlPause); unlike `Cd_pause_drive` it has no volume loop, no bit-0x8000 update at 0x800AD142 and does not clear `D_800988D0` or `D_80098AB8[0]` |
| `0x8001CB7C` | `Cd_pause_drive` | func | behaviour: runs `Cd_set_mix_volume` for 0x7F down to 1, sets bit 0x8000 of the word at 0x800AD142, clears `Cd_error_flags` and the ready callback, installs `Cd_sync_cb`, issues command 9 (CdlPause); does not touch the queue (`Cd_request_finish` does). The task brief proposed `Cd_request_finish` for this address; the code pauses the drive and leaves the request alone |
| `0x8001CC08` | `Cd_sync_cb` | func | behaviour: CdSync callback: clears itself; result 2 (CdlComplete) sets the ready word at 0x80098964 and clears the busy byte, any other result sets busy 0x80 and error bit 8 |
| `0x8001CD60` | `Cd_ready_cb_buffer` | func | behaviour: CdReady callback (result 1 = CdlDataReady) that copies sectors into the caller's buffer, checking the sector position and the first word against the file table; errors set `Cd_error_flags` |
| `0x8001D078` | `Cd_ready_cb_ring` | func | behaviour: CdReady callback that reads each sector into `Cd_sector_ring[Cd_ring_write_idx]`, checks its position, marks the slot in `Cd_ring_flags`; a slot still full sets error bit 1 |
| `0x8001D254` | `Cd_control_retry` | func | behaviour: spins on `CdSync(1)`, then on `CdControl(cmd, param, result)` until the command is accepted |
| `0x8001D2BC` | `Cd_control_b_retry` | func | behaviour: as `Cd_control_retry` with `CdControlB` |
| `0x8001D324` | `Cd_set_mode` | func | behaviour: if the byte differs from `Cd_mode`, stores it and sends CdlSetmode (0xE); sets the loader's wait counter to 2 when bit 0x80 changes |
| `0x8001D394` | `Cd_set_mix_volume` | func | behaviour: fills the four CdlATV bytes (0x800AD154..57) from the argument, all four when bit 0 of the word at 0x800AD142 is set, else bytes 0 and 2 only, then `CdMix` |
| `0x8001D414` | `Cd_enqueue_4` | func | behaviour: appends the record {4, a, b} at `Cd_request_tail`; code 4 is a read of file `a`, no semantics claimed beyond the code |
| `0x8001D440` | `Cd_enqueue_6` | func | behaviour: appends the record {6, a}; named by its code |
| `0x8001D468` | `Cd_enqueue_1` | func | behaviour: appends the record {1, a, b}; named by its code |
| `0x8001D494` | `Cd_enqueue_2` | func | behaviour: appends {2, a, b, c}; if b is 1 it first scans the pending records from the second one (`Cd_request_queue[1]`, the head is not looked at) up to `Cd_request_tail` and removes each code-2 record whose third word is 1, shifting the later records down by 0x10; the scan steps on after a removal, so the record that moved into the removed slot is not tested |
| `0x8001D58C` | `Cd_enqueue_4_id` | func | behaviour: appends a code-4 record built from a packed id (bits 28-29 table, 16-27 index, 0-15 record; tables `D_80088F9C`, `D_80088EF8`), saves the id and the current request's words 2 and 3 |
| `0x8001D6D8` | `Cd_enqueue_7` | func | behaviour: appends {7, -, a}; first scans the pending records from the second one (`Cd_request_queue[1]`, the head is not looked at) up to `Cd_request_tail` and removes each code-7 record found, shifting the later records down by 0x10; the scan steps on after a removal, so the record that moved into the removed slot is not tested (adjacent code-7 records can survive); MATCHING in plain C (m7-mainsecond1: the zero-index local of the FUNCTIONAL form was not needed once `CdRequest` is typed) |
| `0x8001D7AC` | `Cd_enqueue_7_file` | func | behaviour: `Cd_enqueue_7` with the lba of file table entry `a` |
| `0x8001D7E4` | `Cd_wait_idle` | func | behaviour: calls `func_80012E98(1)` until `Cd_request_tail` reaches the start of the queue |
| `0x8001D838` | `Cd_is_busy` | func | behaviour: nonzero while the queue holds a record (`Cd_request_tail` != queue start) |
| `0x80082CD0` | `Cd_file_table` | data | behaviour: 248 entries of {lba, size, first4} (12 bytes), indexed by file id; CLAUDE.md "Key facts" and the loader's reads (`Cd_file_table[idx].lba`, `.first4`; the `first4` column once had its own symbol) |
| `0x800988EC` | `Cd_mode` | data | behaviour: the CdlSetmode byte the loader last sent (`Cd_set_mode`, `Cd_loader_init` pass its address as the parameter) |
| `0x8009896C` | `Cd_error_flags` | data | behaviour: bits OR-ed in by the sync/ready callbacks when a command or read goes wrong (1, 2, 4, 8, 0x20, 0x40), cleared when a request starts |
| `0x80098998` | `Cd_ring_write_idx` | data | behaviour: slot index into `Cd_sector_ring`, advanced and wrapped at 10 by `Cd_ready_cb_ring` |
| `0x800989A4` | `Cd_request_tail` | data | behaviour: the `Cd_enqueue_*` functions write a record here and advance it by 0x10; `Cd_request_finish` steps it back |
| `0x800989C4` | `Cd_state` | data | behaviour: step counter of the running state handler (0..3), advanced by the handlers, reset by `Cd_request_finish` |
| `0x80098A84` | `Cd_cur_request` | data | behaviour: pointer to the request record being served, the head of `Cd_request_queue` |
| `0x80098B38` | `Cd_ring_flags` | data | behaviour: one byte per ring slot, set to 1 by `Cd_ready_cb_ring` once the slot holds a sector |
| `0x800A3A40` | `Cd_request_queue` | data | behaviour: array of 16-byte records, `Cd_loader_init` zeroes it, a zero first word ends the list |
| `0x800B5DB0` | `Cd_sector_ring` | data | behaviour: ten 0x800-byte slots filled by `Cd_ready_cb_ring` (the buffer reader uses the first as header scratch) |

All the `Cd_*` rows above are in `src/main/game_80017618.c` (the CD loader, M4). Their addresses are the original ones; the unit's
own `INCLUDE_ASM` functions (`func_8001B89C`, `func_8001BB4C`, `func_8001C95C`, `func_8001CC7C`, `func_8001CF98`)
keep `func_` names: they are not C yet. Left unnamed on purpose, although they are C: `func_8001D648` (builds the argument of
`Cd_enqueue_7` from a packed id; its name is kept), `func_8001B4C4` and
`func_8001B63C` (empty), `func_8001B644` and `func_8001B6FC` (the same state machine with the stored value 1 and 2 into
`D_80098B42`, whose meaning is open), `func_8001B7B4` (a toggle of two saved words), `func_8001D854`, `func_8001D878`,
`func_8001D974`, and the globals `D_80098964`, `D_800988C0`, `D_80098828`, `D_800989C8`, `D_80098B42`, `D_80098A98` (meaning
not certain from the C).

Three globals named in M5 that are not CD-loader names (their users are other units):

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80098B48` | `Sound_voice_priority` | data | behaviour: 0x18 bytes, one per SPU voice (index = voice 0..23, `& 0x1F` of a request byte). `Sound_voice_start` stores the low nibble of the request's byte +2 at `[voice]` just before `SpuSetKeyOnWithAttr`; `Sound_voice_can_start` reads it and, while `SpuGetKeyStatus` says the voice is still keyed on, refuses (returns 0) a request whose nibble is lower. "Priority" is the reading of that compare, not an attested name. It is not a menu variable: the word at 0x80098B5C is voice 20's slot, which a menu sound effect fills with 7 |
| `0x800C1CF0` | `Sound_voice_distance` (was `D_800C1CF0`) | data | 24 signed halfwords, one per SPU voice. The eligibility check records the distance of an accepted positional source, and the voice start routine passes that slot to `Sound_calc_volume`. |
| `0x800C1B60` | `Game_stage` | data | behaviour: signed byte at `Game_work+0x50` (`Game_work` 0x800C1B10). The stage-entry function `func_8001F23C` loads it (`lb`) and uses it as the index into `D_800896D4` (halfwords, by 2) and `D_800893BC` (pointers, by 4); `Game_work+0x51` (0x800C1B61) is the area read beside it; `docs/stages.md` ("$s1 as a stage index"). Values seen on the original disc: 0 before the game's overlay runs, 1 while the title screen shows (the title is stage 1's overlay, `st01`), 0 on the New Game menu and in the first stage's opening. It is the stage index, not a title flag |
| `0x00..0x1E` (stage index) | `enum StageId` (`STAGE_OPENING_RUIN` .. `STAGE_ENDING`, `include/stage_id.h`) | type | m7-stageenum1: the values of `Game_stage`, from `docs/stages.md` "Verified by playthrough (2026-11)" (save labels; see "Where names live", Stage names) |
| `0x80098888` | `Frame_vsync_count` | data | behaviour: a word. `func_800123FC` (installed with `VSyncCallback` by `func_80011F04` and `func_80012C80`) adds 1 and returns it, once per vsync; the main loop `func_80011C90` spins until it is >= the byte at `0x1F800001` (scratchpad, the frames-per-update count) and then stores 0 (`0x80011D0C`). So it counts vsyncs since the last game frame ended, and the main loop's zeroing is the game-frame heartbeat. Seen in Redux on the original disc (first stage, 600 vsyncs): a value other than the previous one + 1 (a zeroing) at least every 14 vsyncs, usually every 1-2; with the guest looped on a `j .` the count kept rising by 1 each vsync and no zeroing was seen in 300 vsyncs while the RAM checksum changed every vsync. Name is behavioural, not attested |
| `0x800B51B0` | `PL_WORK` | type | TCRF's published source excerpts name the player work type `PL_WORK` (CLAUDE.md "Names", `docs/PLAN.md` "Names"); behaviour: the 0x5F4-byte record at `Player_work` shares the actor mover part (pos 0x14, fix 0x1C, rot 0x54) with the stage records. The type is `include/plwork.h`; the symbol keeps `D_800B51B0` (its other members have their own symbols, `D_800B51C4`, `D_800B521E`), no rename |
| `0x800B521E` | `PL_WORK.life` | field | behaviour + data: the halfword at Player_work + 0x6E climbs by 2 a call towards the maximum at +0xB0 (`PL_WORK.fB0`) in `Player_life_charge`, the START screen's gauge tops it up from the count, and `func_8001DDE4` declines the scene request while it is negative; the START screen's `Start_choice_refill_life` / `func_80061E0C` and `func_8001DDE4` (-G0) read it as `((PL_WORK *)D_800B51B0)->life` (m7-userpath47 r2); no symbol of its own in C. The name is ours (Capcom's is not attested) |
| `0x80047BF8` | `Math_distance_3s16` | func | behaviour: the square root (`SquareRoot0`) of the summed squared differences of two triples of `s16`, i.e. the distance between two points; callers pass two position triples |
| `0x800320B8` | `Actor_anim_start` | func | behaviour: starts animation `anim_id` (entry `entry_idx`) of an actor record: picks the animation's table from the number (high nibble, two record flags), stores the table, the entry, the number and the entry's first word in the record, then rebuilds the pose (`func_800329D4`) and draws it (`func_800325D4`) |
| `0x800321C8` | `Actor_anim_select` | func | behaviour: the same choice of table and entry as `Actor_anim_start` (stores table, entry, number and the entry's first word in the record) without the pose rebuild; the second parameter is unused |
| `0x80016E90` | `Screen_curtain_draw` | func | proposed (FUNCTIONAL, `func_80016E90`): behaviour: two black flat quads across the screen, the top one over y 0..0x78 - `D_800C1B18`, the bottom one over `D_800C1B18` + 0x77..0xF0, linked into entry 1 of the display buffer; no rename until it matches |
| `0x80016798` | `Game_over_state` | func (proposed) | D_80082114[9]. Loads and draws the game-over screen. Step 2 calls func_8001A008 with only its command, leaving two queued words undefined. |
| `0x80016DAC` | `Game_over_draw` | func | behaviour: one gray-modulated textured quad (256 x 128 texels from texture page (0x140, 0x100), CLUT (0, 0x1F0)) over x 0x20..0x11F, y 0x38..0xB8, linked into the current display buffer's small-OT entry 2; run every frame by steps 3-5 of the game-over actor handler `func_80016798`. Evidence: a PC run with it made a no-op leaves the frame black where the red GAME OVER lettering is (2026-10-12) |
| `0x800354E0` | `Nearobj_mask_clear` | func | behaviour (MATCHING since the -G0 cut of m7-userpath30, renamed): clears bit (31 - n) of the near-object mask word `D_80098798` (n the signed byte it is given, low 5 bits used); func_800341BC reads that mask to pick the objects it joins, and the stage-effect start-up `func_800433FC` and `func_800437F8` call it with the record's byte +0xD; it matches only at -G0, in `game_8003545C.c` |
| `st0d 0x80108468`, `st0a 0x80108334`, `st0b 0x80109CB0`, `st17 0x80101A14` | `Stg_rowtab_create` | func | behaviour: allocates a record with `func_80031418`, initialises it as a table of 1..6 rows: a contiguous tag-byte array (record + 0x8C + row) and, 0x80 bytes apart from record + 0x9C, eight 0x10-byte entries per row whose bytes +0..+7 are written (the table's reader is not identified), returns it or NULL |
| `st1b 0x801034FC`, `st03 0x80108B9C`, `st04 0x80103174`, `st05 0x8010E418`, `st06 0x8010A360`, `st08 0x80103BAC`, `st0a 0x80105A30`, `st0b 0x801082B8`, `st0c 0x80103CD0`, `st0d 0x801063E4`, `st0f 0x80101F8C`, `st10 0x80103350`, `st11 0x8010260C`, `st12 0x80102B20`, `st13 0x80109F2C`, `st19 0x80101E8C`, `st1a 0x8010A558`, `st1c 0x80101400` | `Stg_turn_step` | func | behaviour: mode handler that turns the record's heading f56 by the signed turn `func_80031D5C` returns (sign set by f362), flips the tail flags and ends in state 1 when the turn is 0 or a countdown runs out, or starts state 6 when the overlay's hit-test helper (called with `obj, 0x40, 0x64`; `func_80104E4C` in the st1b representative, a different address in each overlay, named in that copy's comment) reports a hit; reached through the overlay's handler table |
| `st0e 0x8010B338`, `st13 0x80106FA8`, `st14 0x80103478` | `Stg_player_contact` | func | behaviour: contact test of the object with the player (`func_800302E4` within 0x384, then `func_80031DCC`); on a hit sets f09 = 1, starts an effect at a side offset chosen by f0C and plays sound 0x175 |
| `st0e 0x8010B89C`, `st13 0x8010750C`, `st14 0x801039DC` | `Stg_obj_init_child` | func | behaviour: mode handler that sets the words +0x18..+0x34 (0x1000 at +0x18, +0x20, +0x28 and +0x2C, 0 at the others), flags |= 6, f40 = 0x2E808080, creates a child record (type 0x16; only its header fields, mode, state and position are written) at a position chosen by `Game_stage`, links it at +0x48 and calls the overlay's next setup routine |
| `st05 0x80126F10`, `st0a 0x80113744`, `st0c 0x8010AB60`, `st10 0x8010B51C`, `st11 0x80107C78`, `st17 0x80112E44`, `shl_02 0x800D8DC4` | `Stg_near_obj_register` | func | behaviour: registers the record in the near-object table (`func_8003430C`) with its position doubled minus the copy at +0x2C, flag 0xA000 / 0x6000 / 0x4000 chosen by bit 6 of +3 and the signed byte +0xC, and the player's table value as tag |
| `st00 0x8011983C`, `st02 0x80105D5C`, `st03 0x801133F0`, `st05 0x8012D518`, `st08 0x80111644`, `st0b 0x80116340`, `st0d 0x80109C28`, `st14 0x80112464`, `st15 0x801020BC`, `st16 0x80102DBC`, `st17 0x801143B0`, `st1a 0x8012B538`, `st1d 0x8011276C` | `Stg_anim_start` | func | behaviour: `StgAnim.script_id` selects the per-overlay script; initializes command duration, shown ticks and image address, handles control and sets f08 = 1. The listed copies are named MATCHING forms; st1e remains proposed. Prior evidence: [row 01](naming-log.md#m7-solsw91-row-01). |
| `st01 0x80100098`, `st02 0x801000B0`, `st04 0x80100268`, `st05 0x801008F4`, `st07 0x801000B0`, `st08 0x80100384`, `st09 0x80100398`, `st0b 0x801003E4`, `st0c 0x80100C18`, `st0d 0x801001EC`, `st0e 0x80100174`, `st0f 0x801000CC`, `st10 0x80100354`, `st12 0x8010023C`, `st13 0x80100350`, `st14 0x80100250`, `st15 0x8010009C`, `st16 0x8010010C`, `st17 0x8010059C`, `st18 0x80100074`, `st19 0x801005CC`, `st1a 0x80100768`, `st1b 0x80100818`, `st1c 0x8010008C`, `st1d 0x801002F8`, `st1e 0x8010011C`, `st03 0x80100524` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 02](naming-log.md#m7-solsw91-row-02). |
| `st00 0x80119940`, `st0b 0x80116444`, `st0d 0x80109D2C`, `st14 0x80112568`, `st15 0x801021C0`, `st16 0x80102EC0`, `st17 0x801144B4`, `st1a 0x8012B63C`, `st08 0x80111748`, `st1d 0x80112870` | `Stg_anim_palette_step` | func | behaviour: script row gives palette base, colour count and fade flag. Blends previous/current RGB15 by shown/entry ticks with mask 0x8000, or copies the previous palette at tick zero. Listed copies keep their names; st1e is proposed. Prior evidence: [row 03](naming-log.md#m7-solsw91-row-03). |
| `ovl/stganim.h` +offset | `StgAnim.script_id` | field | behaviour: (was `f03`) the byte at +0x03: the index into the overlay's table of script addresses (`Stg_anim_start` reads `D_xxx[script_id]`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.entry_ticks` | field | behaviour: (was `fC`) the signed byte at +0x0C: the ticks the current script entry is shown (`Stg_anim_start` stores the entry's duration byte there; the step compares it with `ticks_shown`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.ticks_shown` | field | behaviour: (was `fD`) the signed byte at +0x0D: the ticks shown so far (cleared by `Stg_anim_start`, counted by each overlay's per-tick step; the palette step blends by `ticks_shown / entry_ticks`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `st0b 0x80114FB4` | `Stg_effect_fade_step` | func | behaviour: state 2 of the st0b effect record's state table `D_8011BE20` (`func_80114E5C` runs the table): counts the lifetime halfword +0x30 down (the state byte +0x08 moves on at zero), writes the packet colour word +0x18 as code 0x2E with the remaining lifetime x 8 as a grey in all three colour bytes (the effect fades out), and moves the record by its velocities +0x28/+0x2A/+0x2C after adding the acceleration +0x2E to +0x2A. MATCHING (the farm's HIT0 form). Identical asm exists as `st0e 0x8010D944` (still `INCLUDE_ASM`: it takes this name when it is C) |
| `st13 0x80107D40` | `func_80107D40`, proposed `Stg_area_dispatch` | func | proposed, behaviour: the step of an area record after `func_801078D4` has found the entry the player stands in (f0C = the entry's index, f09 = its mode byte): calls the mode's handler `D_80117828[f09]` with the record, the entry's address in the stage's table (`D_801177FC[D_800C1B61[0]] + f0C * 10`) and the byte offset `f09 * 4`. What the handlers do is not read, so the name says only the dispatch. FUNCTIONAL (`src/pc/functest/st13_func_80107D40.c`): the matching form needs a test of an unset local (the farm's HIT0 form, undefined C), renamed when it matches |
| `st13 0x8010DA34` | `Stg_state_tint_step` | func | behaviour: an object-loop step: runs the per-state handler `D_801184D0[state]`, then for f03 == 2 steps a tint: with the countdown f387 at zero it packs the 5-bit channels in the bytes +0x64..+0x66 into f15E (top bit set) and ramps them (+0x66 by one, then +0x64/+0x65 by four), else it counts f387 down and clears the ramp. What f15E colours is not read. MATCHING (the farm's HIT0). Identical asm exists as `st09 0x8010BFE4` and `st0e 0x8010381C` (still `INCLUDE_ASM`: they take this name when they are C) |
| `st1d 0x80109768` | `Stg_state_tint_step_alt` | func | behaviour: runs `D_80114D00[state]`, then, when f03 is 2, packs and ramps the three tint channels at +0x64..+0x66 and f15E if f387 is zero, or decrements f387 and clears the channels otherwise. The assembly family already uses `Stg_state_tint_step`; `_alt` distinguishes the existing st1d copy at 0x8010E384. |
| `st03 0x80107BC0`, `st04 0x80102198`, `st05 0x8010D43C`, `st06 0x80109384`, `st08 0x80102BD0`, `st0a 0x80104A54`, `st0b 0x801072DC`, `st0c 0x80102CF4`, `st0d 0x80105408`, `st0f 0x80100FB0`, `st10 0x80102374`, `st11 0x80101630`, `st12 0x80101B44`, `st13 0x80108F50`, `st19 0x80100EB0`, `st1a 0x8010957C`, `st1b 0x80102520`, `st1c 0x80100424` | `Stg_near_actor_init` | func | behaviour: set-up of a "near actor", a stage object stepped, drawn and tested for collision only while the player is near: sets bit 1 of f00, registers the record with `func_8002F9C4`, picks the size words f158/f15C by the kind f02 (0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; else 0x200), sets the tint f15E to 0x4210, fills the sub-record at 0x348 (flags 2, half-width f368 of the near box 0x2710 or 0x1388 by bit 4 of f0D, position, heading), points f10 at a stage-local table, clears the motion fields, sets the state to 1 of the table (`f08 = 1`, `state = 0`, mode `f09 = f0D & 7`), starts animation 0 and runs `Stg_near_actor_step` once. What the actor is on screen is not read. 18 copies, identical asm; MATCHING (m7-sweep68; renamed and commented in all 18 by m7-names4) |
| `st03 0x80107D80`, `st04 0x80102358`, `st05 0x8010D5FC`, `st06 0x80109544`, `st08 0x80102D90`, `st0a 0x80104C14`, `st0b 0x8010749C`, `st0c 0x80102EB4`, `st0d 0x801055C8`, `st0f 0x80101170`, `st10 0x80102534`, `st11 0x801017F0`, `st12 0x80101D04`, `st13 0x80109110`, `st19 0x80101070`, `st1a 0x8010973C`, `st1b 0x801026E0`, `st1c 0x801005E4` | `Stg_near_actor_step` | func | behaviour: an actor's per-frame step while the player is near (state 1 of `D_8010C73C`; `Stg_near_actor_init` runs it once at the end of its set-up): only when the player is inside the box of half-width f368 around the actor (`func_80104AC4`, no look-ahead) it copies the position, fixed-point position and rotation to their second copies, resets the tint f15E to 0x4210, runs the mode handler `D_8010C748[f09]`, grounds the height (`func_80048E6C`) unless bit 0x20 of f0D, starts the animation (`func_800322A8`) when fAC changed else steps it (`func_80032488`), draws with the row `D_8010C1E0[f02]` (`func_8002C8CC`) when flag 2 of f00, and queues the collision test (`func_80051B68`, kind 1 or 3 by flag 2 of the sub-record). What the actor is on screen is not read. the same function in 18 stage overlays (identical asm, `tools/families.py`; the table and callee symbols differ per overlay, the box test is `func_80104AC4` in st04). MATCHING (m7-sweep68; renamed and commented in all 18 by m7-names4) |
| `ovl/stganim.h` +offset | `StgAnim.prev_image` | field | behaviour: (was `f14`) the word at +0x14: the address of the previous frame's image words (the step copies the current one there; the palette step blends from it); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.cur_image` | field | behaviour: (was `f18`) the word at +0x18: the address of the current frame's image words, `D_800AD168` + 2 * the entry's frame index; every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.script` | field | behaviour: (was `f1C`) the word at +0x1C: the address of the script's first entry (the jump-back target is `script + 4 * (ctl & 0x7F)`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.entry` | field | behaviour: (was `f20`) the word at +0x20: the address of the current script entry (advanced by 4 per step, or set back into the script); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `st09 0x8010116C`, `st1d 0x8010329C` | `Stg_obj_init_links` | func | behaviour: mode handler that clears the halfwords f54, f58 and the words +0x44, +0x48, +0x64, sets its constants, looks up three linked records with `func_80036294` (addresses at +0x368, +0x36C, +0x370), points f78 at an overlay table and calls `func_800322A8` |
| `st1b 0x8010AD68`, `st03 0x80111D64`, `st05 0x80124260`, `st06 0x8012067C`, `st08 0x8010BA88`, `st0c 0x8010A35C`, `st12 0x80107910`, `st19 0x8010C034` | `Stg_facing_check` | func | behaviour: handler for the record that is the player's selection (`D_800B5334`): clears the selection and, when the player's heading `D_800B5206` is within 0x180 of the record's f56, starts `func_80063BC8` (stage 0x1B, state 0 to 1) or sets `D_800C1B91` (any other stage) |
| `st05 0x80122E88`, `st0e 0x80105D94` | `Stg_move_hit_step` | func | behaviour: per-frame step: adds acceleration to speed and speed to the fixed-point position, rounds it (`func_80030150`), and on a hit (`func_8004B414` & 0x1000) halves two speeds, turns the heading by f66 and sets flags in fBC |
| `st09 0x8010F2D4`, `st13 0x8010FE28`, `st1a 0x8010F4FC` | `Stg_push_step` | func | behaviour: pushes the record along its heading (distance ramps 0, 0x15, 0xA, 0 by frame count) and, when the animation ends, sets mode 2 or 6 |
| `st05 0x8012897C`, `st08 0x8010DED4`, `st10 0x8010CABC`, `st19 0x8010D5C4` | `Stg_selected_react` | func | behaviour: when the record is the player's selection (`D_800B5334`), picks f09 and f0B (0xCA..0xCC) from the flag byte f0C and returns 1, else returns 0 |
| `st0a 0x80110A0C`, `st0b 0x801101EC`, `st17 0x8011142C`, `st19 0x8010A86C` | `Stg_row_prims_emit` | func | behaviour: allocates six packets with func_8002D464 and fills each from fixed words plus two words of the record's table at +0xD4 (stride 8) and a step of 0x18 in the word at +0x18 |

`func_801D9C74` (FUNCTIONAL, m7-card-t9w) keeps its name: the per-frame draw and update of the weapon list of the SUPPORT screen's "Change Weapon" and "Enhance Weapon" steps (`func_801D9504` and `func_801DB1C0` are its only callers, both one-call wrappers); what the forty work records at `SUPPORT_WORK_FIRST` show was not seen on screen, so no name. Locals: `sel` (the chosen entry), `work` (the first record), `rec`, `p` (the primitive being filled); `SupScreen` (a view of the state block `D_801DC208`) names the words it reads: `f0A` (the scroll counter D_801DC212), `x`/`y` (the panel corner), `scale0`/`scale`, `ax`/`ay`/`az` (the turn of the chosen record, `ay` grows by 0x30 a frame), `col` (the highlighted line).

### The headers-pass-5 conversions (m7-headers5 r2, 2026-10-14): names kept
Eleven functions converted to C by m7-headers5 got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: each is a per-frame step or state handler of a stage object whose kind the code does not
show (the mode handlers they call through `D_80118448`, `D_80118590`, `D_80118480`, `D_8011B410`, `D_80114EC4`, `D_80132200`, `D_80131998` were not read in this pass; the groups at +0x308 (st13 `func_8010BFC4`, the st0b state handlers) and +0x348 (the two st13 steps) have no known purpose, while st1a's +0x348 is a scrolling-text cursor and st19's +0x2E8 is working storage for rotation and scale vectors, which still does not say what the object is), so any `Subsys_verb_noun` would
be a guess; the one-line behaviour is in each function's comment. Their tables and the other globals they use keep `D_` for the same reason (the tables are shared by handlers whose behaviour is not read yet). Fields keep their offset names: none of
the uses fixes a meaning beyond what the comments say (e.g. `f15E` is a colour halfword, written by the colour routines `func_8010BFC4`, `func_8010C764` and `func_8010EE48` among these eleven, `f56` is a 12-bit heading, `fAC`/`fAD` the animation number and its previous value).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st13 0x8010BFC4`, `st13 0x8011070C`, `st13 0x8010C764` | same | func | kept: per-frame steps of three stage objects (mode tables `D_80118448`, `D_80118590`, `D_80118480`); the objects are unknown |
| `st0b 0x80116444` | same | func | kept: the animation slot's image-word step (blend or copy into `D_800AD168`); an honest name needs the meaning of the image-word table, which main's loader code only shows as pages of 0x200 bytes |
| `st0b 0x8010C060`, `st0b 0x8010C1EC` | same | func | kept: `D_8011B410` state handlers; `func_8010C1EC` continues in asm (`func_8010C264`, `func_8010C3B0`), `func_8010C060` does not |
| `st1d 0x8010EE48`, `st1a 0x801125F8`, `st05 0x8011AFA0`, `st19 0x801064A0` | same | func | kept: per-frame steps / state handlers of unknown objects |
| `st05 0x8011D0E8` | same | func | kept: its core, `func_80030418`, is asm and unread |

### The headers-pass-6 conversion (m7-headers6 r1, 2026-10-14): name kept
One function converted to C by m7-headers6, `st0b 0x8010B914`, got its comment and readable parameters (`obj`, `grp`; "The naming pass" above). **It is not renamed**: it is a state step of a stage object whose kind the code does not show (it tests the flags 0x02/0x40/0x04/0x800/0x200/0x400/0x01 of the object and steps its `f09` state machine, then calls `func_8010BBA0`/`func_8010BAFC`; neither callee is read yet). The two stores shared by case 1's and case 2's arms are written as `goto` labels (`set3`, `set4`), the only spelling that kept the shared `sb v0,9` tail (the C is MATCHING, `make check` byte-identical); `make pc-check` and `make hygiene` accept them.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0b 0x8010B914` | same | func | kept: the state step of a stage object of unknown kind (flags 0x02/0x40/0x04/0x800/0x200/0x400/0x01 and the `f09` state machine); the callees `func_8010BBA0`, `func_8010BAFC` are unread |

### The headers-pass-10 conversions (m7-headers10 r1, 2026-10-15): names kept
Six functions converted to C by m7-headers10 got their comments and readable locals and parameters ("The naming pass" above): `st05 0x80101420` (parameters `arg0` the title object record, `p` the player's f09 byte, `v` the saved player vector), `st05 0x801079D0` (`c` the title controller), `st19 0x80106CF4` (`owner` the object func_80036294 returns, `fx` the pool object, `dmg` the damage, `row`, `slot`) `st17 0x80109A58` (`cur` the text-cursor sub-record at +0x4E0, `scene` the scene record) `st17 0x801064E4` (`life`; the spark stays `arg1` cast at each use, the table type is `void (StgRec *, s32 *)`) and `st0a 0x8010FF18` (`idx` the table index, `ret`; the view `StgFxView` from 0x8C). **None is renamed**: the first is a six-state handler of the title (setup, waits, the player's start at the title position and the camera aim); the second a state machine of the title controller reached through the stage table `D_80130970` whose handlers return a flag (hence `TitleFnR` in `st05/text_801060D4.c`, `func_80106C08` calls the table through it); neither tells what screen of the title it belongs to (the scene flags 0x204/0x212/0x209/0x246 are the pad bits of the title menu, unread). Fields keep their offset names.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st05 0x80101420` | same | func | kept: title state handler (f04 the state), stages the player's start at the title position; screen role unread |
| `st05 0x801079D0` | same | func | kept: title controller handler (state 0 / 0xA / 0xFE / 0xFF) that starts scenes 0x16 and 0x17 from pad flags; the menu entries are unread |
| `st19 0x80106CF4` | same | func | kept: the damage step of a stage object with a body and two parts (state 3, marker objects); the object is unknown |
| `st17 0x80109A58` | same | func | kept: the scene-driven step of a stage-17 object that sets its two text cursors (scene words 0x14, 0x4B, 0x69, ...); the object is unknown |
| `st0a 0x8010FF18` | same | func | kept: the step of a timed flying piece (flashing colour table, motion, hit word at 0xBC); the object is unknown |
| `st17 0x801064E4` | same | func | kept: the step of a scatter-effect spark (`StgSpark`), sibling of `func_801061CC` and `func_80102368`; the effect is unnamed |
| `st0a` `StgFxView` (type) | new | type | named for its offset: the 16 bytes from 0x8C of that record (colour word, saved position halfwords, two table bytes, hit radius, phase) |
| `st19` `StgSub2E8` (type) | new | type | named for its offset: the 0x74-byte sub-record at +0x2E8 of the stage record (two row objects, a third, the row timers and halfwords) |

### The headers-pass-9 conversion (m7-headers9 r1, 2026-10-15): names kept
Three functions converted to C by m7-headers9 got their comments and readable locals and parameters ("The naming pass" above): `st0b 0x8010C8C0`, `st09 0x80113D08`, `st17 0x80116B04`. **None is renamed**: the first is a handler of the same family as `func_8010C69C` (a group of three kind-5 effects shaded by height; the owning object is unknown), the second the step of a moving object (phase cycle 0,2,4,6, a trail effect every second frame, a landing test) and the third a state of the stage sequence (its neighbour `func_80116D94` is the next phase); none of the three tells what object or stage they belong to. Fields keep their offset names.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0b 0x8010C8C0` | same | func | kept: a StgFn2 handler (record and the group sub-record at record + 0x308, flag halfword at group + 0x14) that spawns and fades three effects while the record climbs; the object is unknown |
| `st09 0x80113D08` | same | func | kept: the step of a moving object with a phase cycle and a trail effect; kind unknown |
| `st17 0x80116B04` | same | func | kept: a sub-stepped state of the stage sequence (setup, wait for the player, CD request, wait, next phase); stage role unread |

### The headers-pass-8 conversion (m7-headers8 r1, 2026-10-15): names kept, two types named
Five functions converted to C by m7-headers8 got their comments and readable locals and parameters ("The naming pass" above): `st05 0x80124CAC` and `0x80123124`, `st09 0x80100DF4`, `st15 0x80100B34`, `st0b 0x80106278`. **None is renamed**: all five are per-frame or state steps of stage objects whose kind the code does not show (the mode tables `D_80132294`, `D_801321BC`, `D_8011DDD4` were not read in this pass; the st15 function sequences the leave of a stage but its callees are unread, the st0b one is a four-step sequence on one part of a larger boss-like record). Fields keep their offset names. Two types are named for what they hold: `Stg09Mark` (a position record the st09 object writes for each of its two marks; the marks are `PS1_P` addresses in the group) and `Stg09GrpFx` (the 0x50-byte group at +0x328 of that object: flags, turn halfword, the two mark addresses and the loop index), both in `src/ovl/st09/text.c`; `StgBlk2E8` (st0c, the 0x2E8 block: damage word, hit counter, flag bytes) is named for its offset until `func_801065E4` is converted.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st05 0x80124CAC` | same | func | kept: the step of a scaled object (matrix rebuilt from the +0xE6 scale and the angles at +0x54); kind unknown |
| `st05 0x80123124` | same | func | kept: the step of a stage effect (`D_801321BC` handlers, matrix scaled to 0x200); kind unknown |
| `st09 0x80100DF4` | same | func | kept: the step of an object with two marks; kind unknown |
| `st15 0x80100B34` | same | func | kept: the leave-sequence step (CD requests, then the stage hand-off); callees unread |
| `st0b 0x80106278` | same | func | kept: the four-step spawn sequence of one part of a larger record; kind unknown |

### The headers-pass-7 conversion (m7-headers7 r1, 2026-10-15): names kept, one data name added
Six functions converted to C by m7-headers7 got their comments and readable locals and parameters ("The naming pass" above): `st14 0x8010B840`, `st15 0x80100EA8` and `0x801013DC`, `st05 0x80120D34`, `st04 0x801065FC`, `st06 0x8011D4AC`. **None is renamed**: the first, fourth and fifth are per-frame steps of stage objects whose kind the code does not show (their mode-handler tables `D_80115BEC`, `D_80132134`, `D_8010CA34` were not read in this pass), and `st06 0x8011D4AC` is the step of a moving object (a knock-away from the player's heading, then a countdown), also of unknown kind. The two st15 functions run two trigger schedules (a list of 6-byte entries: a scene key, a second key and a table index, ended by an 0xFF low byte) and hand a table word to a handler pair; the schedules and the handlers are not read, so they keep `D_` and `func_`. Fields keep their offset names, as in the earlier passes.

`D_800C4C50` gets **no** second C name (m7-headers7 r2): the first attempt declared `Scene_key` as an `__asm__("D_800C4C50")` alias of the symbol, which the permuter's `base.c` cannot parse (`tools/permute.sh --prepare` failed). The halfword over the scene record's bytes +8 (`D_800C4C50`, low) and +9 (`D_800C4C51`, high) that stage code compares with constants such as 0x1B00 and 0x1C00 is read as `*(u16 *)(D_800C4C48 + 8)` (PS1-layout), the form st00, st07 and st1b already use; it gives the same `lui/lhu` pair as the original's `lhu %lo(D_800C4C50)` for st15 `func_80100EA8` and `func_801013DC`. Asm readers of the halfword by symbol: st00 (2 functions), st02 (2), st1e (2), st1a `func_80129EC4`, st15 (these two); the byte users in main and the overlays keep the `u8` name.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st14 0x8010B840`, `st04 0x801065FC`, `st05 0x80120D34` | same | func | kept: per-frame steps of stage objects (mode tables `D_80115BEC`, `D_8010CA34`, `D_80132134`); the objects are unknown |
| `st06 0x8011D4AC` | same | func | kept: the step of a moving object (velocity from the player's heading D_800B5206, then a countdown of f0C to 0x96); the kind is unknown |
| `st15 0x80100EA8`, `st15 0x801013DC` | same | func | kept: the two trigger schedules of the stage (cursors `D_80108504/08` and `D_8010851C/20`); the handlers `func_80100CC8`, `func_80100D24`, `func_801011FC`, `func_80101258` are unread |

`st05:func_801228EC` (MATCHING, m7-card-t9zb; 432 B) keeps its name: an entry of the dispatch table `D_8012DB2C` (`ObjCall`, shared declaration in `include/ovl/st05obj.h`, `FT_SAME_TYPE` in `src/pc/functest/wraps.c`), the per-frame step of the stage object the Leave choice of the SUPPORT screen runs (its first stop after `func_80116254`'s walk); which object it is on screen was not seen. Parameter `obj` (was `h`; the slot is viewed through the casts `OBJ` / `MOVE` at each use, a local copy costs a register), local `mtx` (the matrix at +0x8C), `sp28` (the scale vector). It copies position, fixed-point position and rotation to the previous-frame fields, calls the sub-handler `D_80132184[f08]`, rebuilds the matrix and, by flags, calls `func_8002C8CC` and `func_800341BC`.

`st05:func_80122A9C` (MATCHING, m7-card-t9zb; 264 B) keeps its name: entry 0 of the sub-handler table `D_80132184`, the set-up of the object `func_801228EC` runs. Parameter `arg0` stays (the record `StgRec`), locals `mtx`, `sp10`. `D_801321A8` (what +0x78 points at) was not read.

`st05:func_80108324` (MATCHING, m7-card-t9zb; 620 B, `text_801060D4.c`) keeps its name: entry 1 of the mode table `D_80130A44` (selected by `f08` in `func_80107E08`; it dispatches the handler table `D_80130A50` by `f09`, the table of `func_80109E84` too): the per-frame step of a stage object with the tail sub-record at +0x348 that picks the next state when a handler sets sub flag 1. Parameter `obj` (was `arg0`), locals `sub`, `child` (the object linked at the sub-record's +0x38). `StgTail348` got `f8` and `fA` (the countdown that runs to 0). The states' meaning on screen was not seen.

`st05:func_80109E84` (MATCHING, m7-card-t9zb; 256 B) keeps its name: entry 16 of `D_80130A50`, a rise (4 a frame, eight frames) then a drop (8 a frame, eight frames) of a stage object, with the animation byte `fAC` = 0x11 and the bytes +0x10B / +0x10F set to -1. Local `sub`. The object was not seen.

`st05:func_8011366C` (MATCHING, m7-card-t9zb; 320 B) keeps its name: entry 5 of the sub-state table `D_80131398` (`func_8011214C` calls the table; entry 4 is the turn of `func_801134E0`): the sounds 0xDF and 0xE0 (`func_8001A050`) with an eight-frame countdown each, driven by the flag bits 0x10 / 0x20 of the byte +0xF of the record that `St05Rec328.f34` points to. Parameter `obj`, locals `sub`, `b` (the flag byte). `St05Rec328.f4` became a word/halfword union (the countdown halfword and the word `func_80110D38` clears).

`main:func_8005861C` (MATCHING, m7-card-t9zb; 292 B) keeps its name: a message-window command (`MojiCmdFn`, right after `func_8005851C` in the command table, Enhance Weapon's next stop after the walk): a three-way call on the weapon rows of the SUPPORT screen (labels in command bytes 2, 3, 4; the flag bit 0x20000 of `D_80098A58` follows the choice). Parameter `slot` (the message window), locals `bank` (`D_800989D4`), `entry`, `row`, `pick`, `next`. What the rows mean in the game's terms was not read, so no name (`Moji_cmd_..._branch` would claim more than seen).

`st05:func_80105F2C` (MATCHING, m7-card-t9zc; 256 B, `text.c`) keeps its name: one slot of the object run loop `func_80105D08`: if slot `slot` (a signed byte, 0..31) has its bit in the mask `D_8012F454` it runs the queued call (class 0x20 or 0x60 by `func_8002FE74`, the scratchpad tables 0x58 / 0x60) and clears the bit. Parameter `slot` (was `arg0`); the declaration is one line in `include/ovl/st05obj.h` (the twelve local copies are gone). The stage-start code calls it for slots 3, 4 and 5; what those objects are was not seen.

`st05:func_801145D0` (MATCHING, m7-card-t9zc; 156 B, `text_80113E6C.c`) keeps its name: entry 2 of the mode table `D_801313DC` (`StgFn`): gives the object's slot back (`func_80031824`), runs the other object at +0x33C through the scratchpad table at 0x58 (byte +8 = 2 first) and, when bit 6 of that object's byte +0xF is set, calls `func_800318D8` with `D_80138094`. Parameter `obj`, local `tgt`. Neither object was seen on screen.

`st05:func_80116380` (MATCHING, m7-card-t9zc; 424 B, `text_80113E6C.c`) keeps its name: the hit reaction of the stage objects with the sub-record at +0x308 and a damage counter at +0x35C, the sibling of `func_80116254` (sounds 0xA0, 0xA2, 0xA3 by `func_8001A050`, scene flags 0x605 and 0x610). Parameter `obj`, locals `hit`, `dmg`, `left`. What the flags 0x605 / 0x610 stand for, what `func_8005D620` does and what the object is was not read.

`st05:func_80111F80` (MATCHING, m7-card-t9zc; 460 B, `text_80111F80.c`) keeps its name: entry 1 of the mode table `D_80131380` (`StgFn`), the step of the sub-record at +0x328 with the hand-over of the sub-state at the end (the twin of `func_8011214C`). Parameter `obj`, local `state`. The sub-states' meaning was not read.

`st05:func_80112284` (MATCHING, m7-card-t9zc; 448 B, `text_80111F80.c`) keeps its name: what `func_80112264` (entry 0 of `D_80131398`) calls, the approach of the stage object to the object linked at +0x35C (heading turn by +0x66, a 0x20-frame countdown). Parameter `obj`. `D_80137F30` / `D_80137F38` are scratch copies of the target's 16-bit and fixed-point position; the new type `St05P16` (four words copied as one unit) is in `include/ovl/st05obj.h`.

`main:func_80058740` (MATCHING, m7-card-t9zc; 72 B, `game_800485E4.c`) keeps its name: entry 195 of the message command table `D_8008AB08` (the table that holds `func_8005861C` at entry 89 and `Moji_draw_C1_call` at 176): pushes the draw position + 5 on the slot's stack (index `hBE`) and jumps by the label that `func_8005861C` stored in `sC2`. Parameter `slot`. It is Enhance Weapon's stop that the walk after the three-way call reaches; the command's game name was not read.

`st05:func_80112230` (`text_80111F80.c`; C since T9za) now reaches the companion's pool slot through `PS1_P_LOW`: a zero link (the allocation failed, the pool was full) crashed the PC build at the end of the Leave object.

### Leave and Enhance Weapon (m7-card-t9zd r1, 2026-10-15; naming pass in r2)

See [historical naming note 1](naming-log.md#historical-naming-note-1) in the naming log.

See [historical naming note 2](naming-log.md#historical-naming-note-2) in the naming log.

`main:Moji_cmd_A7_screen_fx` (was `func_80055B14`; MATCHING, m7-card-t9zd; 156 B, `game_800485E4.c`) **renamed** with `tools/rename.py` (m7-card-t9zd r2): opcode 0xA7 of the message command table `D_8008A91C` ((0x8008ABB8 − 0x8008A91C) / 4 = 0xA7, between `Moji_cmd_A6_stage_jump` and `func_80055BB0`), the scheme `Moji_cmd_XX_what`: the screen effect command; a nonzero halfword at +1 stops the screen effect slot named at +3 (`func_80063F28`, a negative slot stops all four), else it starts the effect with the slot (unsigned) and the word at +5 (`Screen_fx_start`); the parse position steps by 9.

`main:Moji_sub_01_frame_anim` (was `func_8005B454`; MATCHING, m7-card-t9zd; 388 B, `game_800485E4.c`) **renamed** with `tools/rename.py` (m7-card-t9zd r2): the draw handler `D_8008AAC0[1]` (0x8008AAC4), the handlers of this table are indexed from 1 by the sub-opcode byte that `Moji_cmd_93_sub` and `Moji_cmd_84_wait_stop` pass (`slot->endIdx`), hence `Moji_sub_NN_what`, NN the sub-opcode in hex; behaviour: the open/close animation of a window frame: phase `b7D` 0 sets the whole-screen frame and flags, phase 1 grows the three bytes at +0xB0 by 8 up to 0x80, phase 2 shrinks them. Parameter `m`.

See [historical naming note 3](naming-log.md#historical-naming-note-3) in the naming log.

`main:func_8005B5D8` (FUNCTIONAL with test, m7-card-t9zd; 644 B, `game_800485E4.c`) keeps its name (**proposed** `Moji_sub_0A_frame_flash`: sub-opcode 10 of the same table, as `Moji_sub_01_frame_anim` is 1; the C keeps `func_` until it matches): the draw handler `D_8008AAC0[10]` (0x8008AAE8), the flash of a window frame: one semi-transparent flat quad from the colour bytes +0xB0..+0xB2 and the corners `quad[0..7]` between two DR_MODEs. Parameter `r`, locals `prim_ptr`, `q`, `p`, `mode`, `db`. The `MojiDB` type is the display buffer's ordering-table window as the message windows use it.

### Enhance Weapon's price steps and Leave's sub-states 7 and 8 (m7-card-t9ze r1, 2026-10-15)
The opcode of a message command or draw handler is the index of its slot in `D_8008A91C` / `D_8008AAC4`. `func_80113100` and `func_801132AC` keep their names (no honest name: which stage objects use sub-states 7 and 8 is not known); `func_80112444` (sub-state 2) and `func_80112B58` (6) are still asm.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80057B70` | `Moji_cmd_C8_add_price_zenny` (was `func_80057B70`) | func | behaviour: MojiCmdFn of opcode 0xC8 (slot 0x8008AC3C: (0x8008AC3C - 0x8008A91C) / 4; not reached by the T9ze runs [A]): `Game_zenny_add(D_80098AF4, 0, 0)`, parse position + 1, returns 1 (the price word is the one the SUPPORT screen's weapon step hands to `func_8005C224`) |
| `0x80057BB4` | `Moji_cmd_D2_pay_price_zenny` (was `func_80057BB4`) | func | behaviour: MojiCmdFn of opcode 0xD2 (slot 0x8008AC64): `Game_zenny_add(-D_80098AF4, 0, 0)`, parse position + 1, returns 1: not reached by the T9ze runs [A] (Enhance Weapon pays from `func_801DAB58` with `Game_zenny_add(-340, 0, 0)` directly) |
| `0x80057BFC` | `Moji_draw_price_number` (was `func_80057BFC`) | func | behaviour: MojiDrawFn of the opcodes 0xC8, 0xD2 and 0xD3 (slots 0x8008ADE4, 0x8008AE0C, 0x8008AE10): draw position + 1, `Moji_write_number(1, D_80098AF4, draw)`: the price in the text (the word 340 shows as 3400 in "It'll cost 3400, OK?": the glyph 0 follows the digits); the name has no opcode because three slots hold it |
| `0x80043294` | `Game_zenny_add` (was `func_80043294`) | func | behaviour: with mode 0 adds `amount` to the Zenny (`Game_work` + 0x1C): a gain is clamped to 999,999, a payment (amount 0 or less) wraps the unsigned Zenny and a result above 999,999 sets them to 0, and the payment is added up in the spend counter + 0x20 (which 0) or + 0x24; callers: `func_801DAB58` (the payment of Enhance Weapon, amount -340 in the T9ze run), `func_80046A0C`, `Moji_cmd_C8_add_price_zenny`, `Moji_cmd_D2_pay_price_zenny` |
| `0x80113100` | same | func | kept: sub-state 7 of `D_80131398` (f09 = 7; no store of 7 into `f09` of this class was found, so it comes from the creation data [A]): the object turns toward the vector `D_801380A0[f0D] + 0x14`, then waits for that object's bit 4 and counts `+0xCA` down; parameter `obj`, local `sub`, `yaw` |
| `0x801132AC` | same | func | kept: sub-state 8 of `D_80131398` (f09 = 8, same): the same turn with a countdown, then the companion at the sub-record's `+0x44` gets the byte, the 8 bytes `+0x54` and the height `+0x182 - 0xD0`; parameter `obj`, locals `sub`, `yaw` |

### Leave's sub-states 2 and 6 and the shot of the stage objects (m7-card-t9zf r1, 2026-10-16)
All four are MATCHING and keep their names: no honest name says more than the table slot (which stage objects use the +0x328 sub-record, and what the shot is, is not known). Their comments (the block above each definition) were written with the conversion. **Correction of the T9ze rows above:** a creation value cannot start the sub-states 7 and 8 either: `func_80111CEC` (mode 0) overwrites `f08`/`f09` with 5/4, 1/3 or 1/1, so {0, 2, 6, 7, 8} are reached only by the hand-over of `func_80111F80` or by a debugger poke (`docs/pc-card-t9.md`, T9zf).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80112444` | same | func | kept: sub-state 2 of `D_80131398` (f09 = 2), "the throw": sets up the animation, countdown and heading, restarts the companion and spawns a kind-5/0x42 object; reached only by a gdb poke of `f09` [M] |
| `0x80112B58` | same | func | kept: sub-state 6 of `D_80131398` (f09 = 6), the second turn-and-shoot part (steps 0-3 of the byte +0xA, then the phase byte +0xB 0-4); reached only by a gdb poke of `f09` [M] |
| `0x80126990` | `Stg_shot_init` (was `func_80126990`) | func | behaviour: entry 0 of the shot table `D_80132400` (`StgFn`, run by `func_80126940` by `f08`): the set-up of a shot (aim with a random spread, velocity, effect 0x120); entry 1 is `func_80126D98`. Renamed in m7-card-t9zf r2 (review finding 4: a MATCHING function gets its honest name now; the owner class is still unknown, so the name is generic) |
| `0x80127054` | `Stg_shot_fx_spawn` (was `func_80127054`) | func | behaviour: spawns the effect record kind 1 / 0x85 for a shot (called with mode 0 by `Stg_shot_init` and with 1 by `func_80126D98`); renamed in m7-card-t9zf r2 (review finding 4) |

### The next START-screen and play-path stops (m7-userpath40 r1, 2026-10-15)
Five functions of `game_800485E4.c` converted to C by m7-userpath40 got their comments, readable locals and honest names ("The naming pass" above); the opcode of each is derived from the handler tables: `D_8008A91C[cmd]` (commands, from 0x84) and `D_8008AAC4[cmd]` (draw) overlap in the data, so the opcode of a handler is the index of the table slot that holds its address (not the handler's code address): (slot − 0x8008A91C) / 4 for a command, (slot − 0x8008AAC4) / 4 for a draw handler (e.g. (0x8008AC84 − 0x8008A91C) / 4 = 0xDA). The symbol and C renames are separate commits from the conversions (the `DA` rename came right after its conversion, `bb4ca4a7`). `func_80046F38` (FUNCTIONAL, `game_80043F34.c`) keeps its name: the types of the four entries of `D_8009A6C0` are not read.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80058C28` | `Moji_cmd_DA_call_if_flag` | func | behaviour: MojiCmdFn of opcode 0xDA: pushes the parse position + 3 on the second stack; when the scene flag `Moji_read_u16(position + 1)` is set the position becomes `D_8008BAA4[flag]`, else `D_8008CE58[0]` |
| `0x800592FC` | `Moji_cmd_DC_list_choice_answer` | func | behaviour: MojiCmdFn of opcode 0xDC, the sibling of `Moji_cmd_D9_choice_answer` with the list offset `D_8009899C` (answer = entry of `D_800BE2F8` + 0x40; the effects 0x2001A / 0x2001B mark more entries above / below) |
| `0x8005958C` | `Moji_cmd_E1_call_by_scenario_list` | func | behaviour: MojiCmdFn of opcode 0xE1: jumps to the text `D_8008CBA0[(s8)entry]` that an entry of the scenario-flag list (`D_800B5604 + offset`, or `D_800B5600` in mode 0) picks, after pushing the position + 3 |
| `0x80058DEC` | `Moji_draw_DF_answer_list_build` | func | behaviour: MojiDrawFn of opcode 0xDF, the draw twin of `Moji_cmd_DF_answer_list_clear`: builds the answer list `D_800BE2F8` from the 64 bits of `D_800BE420` (count in `D_800989A8`, the rest 0xFF) |
| `0x80059660` | `Moji_draw_E1_call_by_scenario_list` | func | behaviour: MojiDrawFn of opcode 0xE1, the draw twin of `Moji_cmd_E1_call_by_scenario_list` (stack `hBE`, compares the byte at +3 with `b71`) |
| `0x80046F38` | same | func | kept: refills the per-type tables `D_8009A6C0` / `D_8009A710` of the stage effects from the scratchpad phase (+2); what the four types are is unknown |

### The START-screen and play-path stops of m7-userpath41 (m7-userpath41 r1, 2026-10-15)
Six functions got their comments, readable locals and honest names ("The naming pass" above). The opcode of a draw handler is the index of its slot in the draw table `D_8008AAC4`: (slot − 0x8008AAC4) / 4.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800587F8` | `Moji_draw_D7_choice_cursor` (was `func_800587F8`) | func | behaviour: MojiDrawFn of opcode 0xD7 (slot 0x8008AE20: (0x8008AE20 − 0x8008AAC4) / 4 = 0xD7), the five-byte-record sibling of `Moji_draw_96_choice_cursor`: the record's bytes +1..+4 are the cursor targets for the pad bits 0x10, 0x40, 0x80, 0x20 (a byte each) |
| `0x80058CC8` | `Moji_draw_DA_call_if_flag` (was `func_80058CC8`) | func | behaviour: MojiDrawFn of opcode 0xDA (slot 0x8008AE2C: (0x8008AE2C − 0x8008AAC4) / 4 = 0xDA), the draw twin of `Moji_cmd_DA_call_if_flag` (stack `hBE`, same flag table `D_8008BAA4`, same else text `D_8008CE58`) |
| `0x80058F18` | `Moji_draw_DD_list_cursor` (was `func_80058F18`; renamed when it matched, m7-retry44m) | func | behaviour: MojiDrawFn of opcode 0xDD (slot 0x8008AE38: (0x8008AE38 − 0x8008AAC4) / 4 = 0xDD), the draw twin of the list commands: the cursor of `Moji_draw_D7_choice_cursor` plus the scroll offset `D_8009899C` (up/down at the ends of the visible list scrolls it by 2, with the sound 0x81 and the window's bit of `D_80098B30` set again) |
| `0x800461A4` | same | func | kept: the first step of a stage effect record (flag bit 1, the bank entry for the kind, state +8 up by one, the effect 0x9B at the record's position, kind 0 turn matrix `func_800469A4` or `func_80046890`, then the pick-up test `func_80046A0C`); what the effect is (a drop that falls and turns?) is unknown |
| `0x800469A4` | same | func | kept: the turn matrix of that record (scale `f3E` on the diagonal, rotation about Y by `f0C`, `f0C` += 0x100 per call) |
| `0x80046A0C` | same | func | kept: the pick-up test of that record: the player (`D_800B51C4..C8`) inside the box `reach = D_80097EEC[kind][entry]` (x, z: reach + 0x32; y: from −reach to reach + 0x96) sets the state `f08` to 5 and hands the amount of `D_8008A678` (kind 0, `func_80043294`: Zenny) or `D_8008A680` (other kinds, `func_80043340`) to the pick-up routine; "pick-up" is the reading of the Zenny add in `func_80043294`, not attested |

### The headers-pass-11 conversions (m7-headers11 r1, 2026-10-15): names kept
Functions converted to C by m7-headers11 got their comments and readable locals and parameters ("The naming pass" above). None is renamed unless a row says so.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0e 0x80107DE0` | same | func | kept: the per-frame step of a stage object that can be hurt (hit word at +0xD4: low 24 bits damage, bit 0x20000000 a state-only hit; hit points +0x6E; states 1 and 2; the handler `D_801104E0[state]`; a pair of markers drawn while the block at +0xCC has its flag); the object is unknown |
| `st03 0x80106E54` | same | func | kept: the six-state slide-and-drift step of a stage object (timer at +0x34C, offset f44/f46, animation index fAC, hit mask from `func_8004B414`); the object is unknown |
| `st10 0x80108AC8` | same | func | kept: the initial state of a three-kind stage object (shade `D_80114740[f0E]` into +0x158..+0x15C, floor height into +0x16, state and animation by f03); the object is unknown |

### The state-0 handler of the shot's effect record (m7-card-t9zg r1, 2026-10-16)
`func_80045274` (MATCHING, 196 B) keeps its name: it is entry 0 of `D_8008A290`, the state table of an effect record; in the poke run it is the first handler to run after `func_80127054` spawned the shot's effect record (kind 1 / 0x85) [M], but the dispatch from the record's kind to `func_80045238` was not read and what the effect looks like is not known, so no honest name says more than the slot (`func_800450B0`, its twin of `D_8008A288`, keeps its name for the same reason). Comment written with the conversion; local `t` -> `lowered`; the table `D_80097DF0` is read as 12-byte rows `StgFxDef` (`w14`, `w18`, `b22`, `b23`, `b24`, `b08`, named by the record offsets they fill, since the meaning of the fields is not known).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80045274` | same | func | kept: state 0 of the effect record `D_8008A290` dispatches (`D_8008A290[0]`, run by `func_80045238`): sets the flag bits 0x22 and copies row `+3` of `D_80097DF0` into the record (the words +0x14/+0x18, the bytes +0x22/+0x23, +0x24 and the next state +8); a `+3` of 0x10 or more gives +0x24 = 0x40 and the row of `+3 - 0x10`; reached by the debugger poke of `docs/pc-card-t9.md` T9zf/T9zg [M] |
| `0x80097DF0` | same (`StgFxDef[]`) | data | kept: 12-byte defaults rows of that record, indexed by its byte +3; the row count is not known |

### The other states of the shot's effect record (m7-card-t9zh r1, 2026-10-16)
The six handlers of `D_8008A290` after state 0 got their comments, a shared `StgFxMv` view (halfword position/animation/velocity fields) and readable locals. **None is renamed**: the record's purpose is still unread (the dispatch from the record's kind to `func_80045238` was never found), and "effect record state N" says no more than the address does.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80045338` | same | func | kept: state 1 (`D_8008A290[1]`): +0x40 == 0xFFFF frees the record (`func_80031988`); else bytes +0x22/+0x23 = 0xA0/0x40, state 2, and while the halfword +0x24 is 0x40 or more the position +0x1C..+0x20 moves back by the velocity halves +0x30..+0x34 / 256; +0x24 halves [M: one call in the poke run] |
| `0x80045400` | same | func | kept: state 2: +0x26 = rand() & 0x3F, +0xA = 0x10, state 3; velocity = (-rsin / 512, (rand() & 3) - 0x14, -rcos / 512) of the angle word +0x40; animation halves cleared and +0x2A = 5 [M: one call] |
| `0x8004548C` | same | func | kept: state 3: while `func_80049C54` (position +0x1C twice, no vector, byte +1) finds nothing and the counter +0xA is not 0: colour words +0x14 = 0x3D48002E and +0x18 from the counter, velocity += acceleration, position += velocity, +0x26 += 8; else state 4 [M: 16 calls; the cause of the exit (counter or probe) not measured] |
| `0x8004559C`, `0x80045608`, `0x80045650` | same | func | kept: states 5, 6, 7: +0x22/+0x23 from the row (state - 5) of `D_80097E08`/`D_80097E0A`; 5 and 6 move on, 7 sets state 4 (frees); 5 also plays sound 0x121 at +0x1C. Reached only from row 1 of `D_80097DF0` (next state 5): a gdb poke of +3 = 1 at state 0 calls each once [M]; the run without the poke (a record whose +3 is 0x10 at state 0) takes states 0..3 and 4 |
| `0x80097E08` / `0x80097E0A` | same (`u8[]`, two halfword tables) | data | kept: the halfwords at +0 and +2 of 4-byte rows; the pair of the three rows is the +0x22/+0x23 bytes of states 5..7 |
| `StgFxMv` fields (T9zh r2) | `state` (+8), `steps_left` (+0xA), `acc_x`/`acc_y`/`acc_z` (+0x28/+0x2A/+0x2C) | field | evidence: +8 is incremented or set by every handler and is the index `func_80045238` dispatches on (`D_8008A290`); +0xA is set to 0x10 in state 2 and counted down in state 3, which ends the state at 0; +0x28..+0x2C are added to the velocity halves +0x30..+0x34 each step in state 3 (state 2 clears x and z, sets y to 5). `f40` and the byte pair `f22`/`f23` keep their offset names (their wider roles are unread) |

### The START-screen and play-path stops of m7-userpath42 (m7-userpath42 r1, 2026-10-15)
Six functions got their comments, readable locals and honest names ("The naming pass" above). Opcodes: command table slots from 0xDC at 0x8008AC8C (4 bytes per opcode); draw slots (slot − 0x8008AAC4) / 4.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800594CC` | `Moji_cmd_E0_call_by_list_answer` (was `func_800594CC`) | func | behaviour: MojiCmdFn of opcode 0xE0 (slot 0x8008AC9C: 0xDC is at 0x8008AC8C, so 0xDD, 0xDE, 0xDF, 0xE0 follow at +4 each; the opcode was unread before), pushes the parse position + 1 on the slot's second stack and jumps to the text `D_8008CCA4[...]` that the list entry `D_8009899C` + the signed byte `b72` picks |
| `0x80059530` | `Moji_draw_E0_call_by_list_answer` (was `func_80059530`) | func | behaviour: MojiDrawFn of opcode 0xE0 (slot 0x8008AE44: (0x8008AE44 − 0x8008AAC4) / 4 = 0xE0), the draw twin of the above (stack `hBE`, byte `b73`) |
| `0x80056558` | `Moji_draw_DE_list_text_request` (was `func_80056558`) | func | behaviour: MojiDrawFn of opcode 0xDE (slot 0x8008AE3C: (0x8008AE3C − 0x8008AAC4) / 4 = 0xDE), the answer-list twin of `Moji_draw_D6_text_request` (was `func_800564C8`): the entry or text is picked by the command byte plus the answer `D_800BE2F8[b71 + D_8009899C]` |
| `0x80056610` | `Moji_draw_E3_scenario_text_request` (was `func_80056610`) | func | behaviour: MojiDrawFn of opcode 0xE3 (slot 0x8008AE50: (0x8008AE50 − 0x8008AAC4) / 4 = 0xE3), the scenario-list twin of `Moji_draw_DE_list_text_request`: the entry or text is picked by the command byte plus the list entry `D_800B5604[b71 + D_8009899C]` (the E1 command's list) |
| `0x80060E64` | same | func | kept: the START screen's answer-wait helper (pad halfword `D_800C0C2A` bit 0x8 or 0x1000: sound 0x83, windows closed, effects stopped, CD command 0x16, returns 1); the screen is not identified, so the name stays |
| `0x8002B2C8` | `Stg_model_draw_indexed_colours` | func | Behaviour (m7-mainname1 r1). Slot 5 in `D_800898D0`. Projects the model position, selects a list by depth, builds the camera-relative matrix and calls `func_8002B644`; the drawer scales colours indexed by vertex. |
| `0x8004622C` | same | func | kept: the move step of a stage effect record (velocities into speeds into the position at +0x38, the collision move `func_8004B5CC`, the vertical speed halved on a floor hit and a restart below 2); what the effect is is unknown |
| `0x8004B5CC` | same | func | kept: the collision move of that record's position (the table entry of its kind as the box-test vector, `func_8004B6AC`, the corrected coordinates from the scratchpad); a general name needs the other callers read |

### The new-variant stops of m7-userpath44 (m7-userpath44 r1, 2026-10-16)
Seven functions got their comments and readable locals; none of the effects is identified well enough for a name, so the names stay ("The naming pass" above). `func_80043340` had no comment: it got one here.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80046890` | same | func | kept: the random turn and scale of a stage effect record's matrix (the arm of `func_800461A4` / `func_8004622C` for byte +3 not 0); the effect is unknown |
| `0x8002D464` | same | func | kept: takes the next 0x28-byte primitive of a queued effect record; the queue is drawn by `func_8002D50C` |
| `0x8002BD48` | `Stg_model_draw_sequential_colours` | func | Behaviour (m7-mainname1 r1). Slot 6 in `D_800898D0`. Projects the model position, selects a list by depth, builds the camera-relative matrix and calls `func_8002C0C4`; the drawer scales colours read in primitive order. |
| `0x8002C0C4` | `Stg_model_draw_flat_colours` (proposed; kept) | func (proposed) | behaviour: the twin of `func_8002B644` (proposed `Stg_model_draw_gouraud`) that reads its colour table in order and uses the constant codes 0x36 / 0x3E |
| `0x8003F7F0` | same | func | kept: the standing actor's action chooser, the second one next to `Actor_action_choose_idle` |
| `0x8005F210` | `Start_step_choice_menu` | func | Behaviour (m7-mainname1 r1). D_8008DBB0[3] via func_8005EC34; opens START_TEXT 0x19, handles cancel or records the answer and dispatches choices 0 through 17. |
| `0x80043340` | same | func | kept: adds an amount to a player record's halfword +0x6E, capped at +0xB0; probably the life, not confirmed |

### The stops of m7-userpath45 (m7-userpath45 r1, 2026-10-16)
Six functions got their comments and readable names. Two are renamed by their opcode, the others keep their names (the screens and actors they belong to are not identified); `func_8006430C` is FUNCTIONAL, so its name is a proposal.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80055CC4` | `Moji_cmd_AD_choice_toggle` (was `func_80055CC4`) | func | behaviour: MojiCmdFn of opcode 0xAD (entry 0xAD of `D_8008A91C`: `0x8008ABD0 - 0x8008A91C = 0x2B4`, `/ 4 = 0xAD`); the same setup as `Moji_cmd_96_choice` (clear +0xBC, bump +0x72, flags 0x404000, parse position +7) for the seven-byte on/off entries that its draw handler reads |
| `0x80055CFC` | `Moji_draw_AD_choice_toggle_cursor` (was `func_80055CFC`) | func | behaviour: MojiDrawFn of opcode 0xAD (entry 0xAD of `D_8008AAC4`: `0x8008AD78 - 0x8008AAC4 = 0x2B4`); the cursor moves of `Moji_draw_96_choice_cursor`, plus the set / clear / toggle of a game variable (`D_8008D0D4[byte +3]`) on the pad edge bits 0x80, 0x20 and 0x4000 |
| `0x8006430C` | `Fx_grid_draw` (proposed; the name `func_8006430C` kept: its test and the `D_8008DD64` table carry it) | func (proposed) | behaviour: the effect handler `func_80064060` calls through `D_8008DD64[1]` (a sibling of `Fx_strip_draw`): one sprite per 16-byte table entry on a grid of 6 columns, its texture word chosen by the entry's mode and scene flags; what the grid is on screen was not seen (START-L2-CROSS) |
| `0x80060B00` | same | func | kept: a START screen step (L1 route of the sweep): the screen is not identified |
| `0x8003D7D4` | `Actor_action_snap_turn` | func | Code: D_80089FA4[5] picks a fixed yaw step by facing direction, advances yaw and the turn counter, then ends the action. |
| `0x8005FAE4` | same | func | kept: the handler of `Start_step_choice_menu` for the choices 5 to 13 (a scene flag picks the cue and the message); the list is not identified |

### The throw's object of m7-card-t9zj (m7-card-t9zj r1, 2026-10-17)
Six functions of st05's object that Leave's mode-5 object spawns through `D_80130AAC` (the poke path of "T9zj" in `docs/pc-card-t9.md`) got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: what the object is on screen was not seen (the sub-record at +0x348, the sub-state tables `D_80130AAC` and `D_80130AB8` and the twins of `func_80107E08` are the evidence), so the `func_` names stay; the tables keep theirs.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st05 0x8010A860` | same | func | kept: entry 0 of `D_80130AAC`, the set-up of the object (the bank wrapper `func_8002F9C4`, the draw words, the hit points from the record `D_80098844` gives for f02, the mode `f08 = 1`, `f09` by the byte +3: 0, 2 (clearing flags bit 8) or 3, then `St05_actor_shadow_step`); parameter `obj` |
| `st05 0x8010A9EC` | `St05_actor_shadow_step` | func | FAKEMATCH (`st05_func_8010A9EC.c`). Entry 1 of `D_80130AAC`, the per-frame step (the twin of `func_80107E08`): previous-frame copies, the damage handler `func_8010B5BC`, the mode handler `D_80130AB8[f09]`, the countdowns, the animation, the effect and the shadow primitive; parameter `actor`, local `tail` |
| `st05 0x8010AECC` | same | func | kept: entry 2 of `D_80130AB8`, the hop (animation 0x25..0x28); parameter `obj` (was `arg0`), locals `sub` (was `t`: the tail sub-record), `countdown` (was `c`), `next_countdown` (was `d`), `rise`, `hit` (r2: role names for the locals, the T9zj review) |
| `st05 0x8010ACFC` | same | func | kept: entry 1 of `D_80130AB8`, a flatter hop (animation 0x21..0x23); same locals, renamed the same way (r2) |
| `st05 0x8010B5BC` | same | func | kept: the damage handler `St05_actor_shadow_step` calls with sub flags bits 2 and 8 (the low 24 bits of +0x35C are the damage, bits 27..29 the "takes the hit" mask): hit points +0x6E, four effect objects on death, the turn on bit 3; parameter `obj` (was `arg0`), locals `sub` (was `t`), `damage` (was `m`: the damage, then the limit byte), `damage_word` (was `w`), `fx`, `i`, `turn_result` (was `r`), `damage_total` (was `a`) (r2: role names, the T9zj review) |
| `st05 0x8010BBFC` | `St05_init_offset_actor` | func | MATCHING. Initializes the actor's offset point from its facing and position, installs its animation table, and calls its first update. [m7-exclretry2 r1](naming-log.md#m7-exclretry2-r1) |
| `st05 0x80122FE4` | same | func | kept: a mode handler of `D_80132190` (through `func_80122BA4`): a falling record's hop (the speed f46 = -0x32 and the acceleration f4E = 4 added each frame, the floor hit sets state 2 and bit 0 of fBC); parameter `obj` (was `arg0`), local `y` |

### The stops of m7-card-t9zk (m7-card-t9zk r1, 2026-10-17)
Six functions got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: what the throw's object, the bobbing object and the D_80131988 object are on screen was not seen, `func_8005D7C0` clears rows of a table whose meaning was not read, and `func_8002F9EC` is a wrapper whose table (0x80190000) is not identified.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st05 0x8010AC90` | same | func | kept: entry 0 of `D_80130AB8` (the mode handler of the throw's object for `f09` = 0): waits for a hit (the low 24 bits of the word at +0x35C of the stage record are the damage; any hit sets bit 0 of the sub-record's flags); parameter `obj`, local `sub` (the tail sub-record at +0x348); MATCHING |
| `st05 0x80122C54` | same | func | kept (FUNCTIONAL, `st05_func_80122C54.c`): a mode handler of `D_80132190` (through `func_80122BA4`, `f09` = 0): the object sinks while a counter runs down, then bobs on the sine table `D_800BBCF8` and turns, and is taken by the player's touch (|dy| < 0x80, dx^2 + dz^2 < 0x400: the sound 5, `f09` = 4, state 0); parameter `obj` (was `arg0` in the draft), locals `sub` (the flag / counter group at +0xBC), `next_state`, `dx`, `dy`, `dz`, `obj_z`, `player_z` |
| `main 0x8005D7C0` | same | func | kept: clears `D_80098AF0` and the first eight words of each of the three 0x24-byte rows of `D_800BBDC0` (the table `func_8005C2B8` reads); MATCHING |
| `st05 0x8011A9EC` | same | func | kept: the per-frame step of a stage object of the `D_80131988` mode table (the twin of `St05_actor_shadow_step` for `D_80130AB8`): previous-frame copies, the 14 halfwords at +0x186 set to 0x4210, a random halfword and the square root of +0x80 in the sub-record at +0x440, the mode handler `D_80131988[f08]`, the animation start, the window of `D_801319D4` the player (+0xEC) and the object (+0xED) stand in, the shadow draws; parameter `obj`, locals `sub` (the sub-record at +0x440), `prev` / `cur` (the animation bytes +0xAD / +0xAC), `px`, `pz`, `ox`, `oz` (position >> 9), `v`; the table row type `St05Win` (`minx`, `minz`, `maxx`, `maxz` as signed bytes); MATCHING |
| `st05 0x8011ADB4` | same | func | kept: entry 0 of `D_80131988` (the set-up of that object: flags, the sub-record at +0x440, nine cleared 16-byte rows, hit points from byte +8 of the `D_8009884C` record shifted by 6, mode 1 for +3 = 0 else 3); parameter `obj`, locals `sub`, `i`, `hp`; MATCHING |
| `main 0x8002F9EC` | same | func | kept: the entry lookup `func_8002FA38` over the table at `ENTRY_TABLE_ALT` (0x80190000, name tentative in `memmap.h`); the sibling of `func_8002F9C4` (stage table) and `func_8002FA10` (SUPPORT table); MATCHING; parameters `rec` and `key` (the roles of `func_8002FA38`'s, m7-card-t9zk r2) |

### The bearing pair of m7-card-t9zi (m7-card-t9zi r1, 2026-10-16)
Two functions got their comments and readable locals and parameters ("The naming pass" above). **Neither is renamed**: they are the word-position twins of `func_80031198` and `func_80031EF0`, which also keep their names, and no honest name distinguishes the pair from them without renaming all four (a separate `[sym]` step if wanted).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800310CC` | same | func | kept: the bearing (0..0xFFF) from `a` to `b`, both `VECTOR`s of 16.16 words (x +0, z +8): `catan(dx / (dz >> 12)) + 0x800`, the `dz == 0` case 0xC00 for `dx >= 0` else 0x400; the locals `dz`, `dx`, `result`; MATCHING |
| `0x80031DCC` | same | func | kept: is the bearing from `a` to `b` (`func_800310CC`) inside two windows modulo 0x1000 (`((w1 + t - base1) & 0xFFF) <= 2 * (s16)w1` and `((w2 + t - (base2 - 0x800)) & 0xFFF) <= 2 * (s16)w2`); the shot / contact tests of many stages call it with the object's `+0x1C` and the player's `fix`; parameters `a`, `base1`, `w1`, `b`, `base2`, `w2` as in `func_80031EF0`, locals `ang`, `b2`, `d1`, `d2`; MATCHING (nested ifs, m7-mainseventeenth1) |

### The stops of m7-userpath47 (m7-userpath47 r1, 2026-10-16)
Nine functions got their comments and readable locals; none is renamed (the stage window records, the START list and the actor slot's kind are not identified); `Stage_choice_setup` and `func_8003B540` are FUNCTIONAL, so a name would only be a proposal and the evidence does not carry one.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8005FDE4` | `Start_choice_find_support_destination` | func | Behaviour (m7-mainname1 r1). Start_choice_open_support consumes Game_work +0x79/+0x7A on success. The active/parked car triple is documented in docs/playthrough/3-clozer.md; flags 0x318 through 0x31F also drive Support_roll_car_menu. |
| `0x8003B360` | same | func | kept: the choice (0..3) recorded for a stage window record in the bitmap `D_800BD3B8`; "stage window" is the working name of the comment, not a Capcom name |
| `0x8003B540` | same | func | kept: FUNCTIONAL; the setter of that choice (`Stage_choice_set` proposed in m7-solsw2, below) |
| `0x8003B8B0`, `0x8003BA58` | same | func | kept: arm a stage-window record from a word counter for the scene flags `flag`..`flag + 6` (stage 5) / 0x243, 0x23D (stage 6) |
| `0x8003B5B4` | same | func | kept: FUNCTIONAL; the stage 5 / 6 timer set-up that `func_8003AD14` calls when `D_800C1B74` / `D_800C1B75` is set |
| `0x80102884` | same | func | kept: an st00 actor slot's state handler (set-up and count-down, then a flag-tested hand-over to +0x9 = 3); the actor's kind is not identified |
| `0x80102AE0` | same | func | kept: an st00 actor slot's state handler, the twin of `func_80103B58` with a constant turn |

### The stops of m7-userpath46 (m7-userpath46 r1, 2026-10-16)
Six functions got their comments and readable locals; one is renamed by its opcode, the others keep their names (the START list and the window frame animations are not identified); `func_8005B98C` is FUNCTIONAL, its twin `func_8005A874` too, so their names stay proposals.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800560D0` | `Moji_draw_AE_var_shade` (was `func_800560D0`) | func | behaviour: MojiDrawFn of opcode 0xAE (entry 0xAE of `D_8008AAC4`: `0x8008AD7C - 0x8008AAC4 = 0x2B8`, `/ 4 = 0xAE`; its command, entry 0xAE of `D_8008A91C`, is `Moji_cmd_skip3`): shade byte +0x78 = 0x80 when the game variable `D_8008D0D4[byte +1]` equals the byte at +2, else 0x40; the draw position steps by 3 (the neighbours 0xAC / 0xAD use the same variable table) |
| `0x8005F3D0` | `Start_choice_refill_life` | func | Behaviour (m7-mainname1 r1). Start_step_choice_menu selects this handler for choice 0. The confirmation path consumes START_COUNT and adds life up to PLAYER_LIFE_MAX. |
| `0x8005F608` | `Start_choice_toggle_setting` | func | Behaviour (m7-mainname1 r1). START choices 1 to 4 in `Start_step_choice_menu`: queries the scene flag for the chosen player setting, displays its state, then changes it after a confirmed reply and waits for the window to close. |
| `0x8008DAF4` | `Start_choice_flag_offsets` | data | Behaviour (m7-mainname1 r1). Indexed by the START choice byte in `game_8005ECE0.c`. The handlers add each entry to 0x520 for `Sce_flag_test`; choices 14 to 17 test the next two flags as well. |
| `0x8005FBB4` | `Start_choice_open_support` | func | Behaviour (m7-mainname1 r1). Start_step_choice_menu choice 12 copies the selected stage and area into Game_work +0x50 and +0x51 and enters Support_screen_state (mode 5) at sub-step 2. |
| `0x8005B98C` | `Moji_sub_08_frame_open_close` (proposed; the name `func_8005B98C` kept: it calls `func_8005A874`) | func (proposed) | behaviour: FUNCTIONAL; entry 8 of `D_8008AAC0` (`0x8008AAE0 - 0x8008AAC0 = 0x20`), the same asm as entry 0 (`func_8005A874`, proposed `Moji_sub_00_frame_open_close`): the window frame's open / close animation step; rename both when `func_8005A874` matches |

### The START-screen and play-path stops of m7-userpath43 (m7-userpath43 r1, 2026-10-15)
Three functions got their comments and readable locals; the effects they belong to are not identified, so their names stay ("The naming pass" above).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80046438` | same | func | kept: the falling-height step of a stage effect record with a `rand()` restart of its countdown; the effect is unknown |
| `0x800465C8` | same | func | kept: its blinking twin (flag bit 1 flips, no restart) |
| `0x8002B644` | `Stg_model_draw_gouraud` (proposed; the name `func_8002B644` kept: its test and doubles carry it) | func (proposed) | behaviour: FUNCTIONAL, the shaded list drawer that `Stg_model_draw_indexed_colours` calls; same head as `func_8002A6E8` (flat), one POLY_GT3 / POLY_GT4 per record; rename when it matches |

### The header pass 12 (m7-headers12 r1, 2026-10-16)
Functions converted to C by m7-headers12 got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: each is a per-frame step or state handler of a stage object whose kind the code does not identify.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st05 0x8010C37C` | same | func | kept: the per-frame step of a stage object with the flag group at +0x348 (block test `func_8003648C` sets flag 0x10, handler `D_80130B48[f09]`, flag 1 puts sub-states 0..2 and 5 back to 4, a countdown at +0xA, the animation step `func_800322A8` / `func_80032488`, a shadow record queued with `func_800341BC`); the object is unknown |
| `st06 0x8010FD0C` | same | func | kept: the two-state step (`state` 0/1, `f0B` first-frame flag) of a stage object that counts a countdown, steps by 0x100/0x200 and probes the hit word `func_80049C24`, spawns the effect by main's `func_80037BB4` result; the object is unknown |
| `st1d 0x80102F24` | same | func | kept: the per-frame step of a stage object with the group at +0x328 that drives two child records (mode handler `D_80114BA0[f08]`, two turned/moved passes with `func_8002FEA4`, a queued shadow); the object is unknown |
| `st1d 0x80103870` | same | func | kept: mode 2 of that object's handler table: frees the two children at +0x36C/+0x370 (`func_80031988`) after `func_80031824` |
| `st03 0x8010AFC0` | same | func | kept: the 15-step sequence (`f08`) of a stage object that takes over the player (binds on `f184`, sets the title record's state byte `D_800989F8 + 4` to 4, shows messages 0xD..0x11 with `func_80053A08`, turns toward the player, then toward `D_80100294`, then walks); the object is unknown. The global `D_800989FC` the worker met is `TitleCtl.state` (the word that `D_800989F8`'s record reaches at +4), not a separate object |

### The headers-pass-13 conversions (m7-headers13 r1, 2026-10-16): names kept
Five copies of one steering handler converted to C by m7-headers13 got a comment and the parameter `obj`: `st03 0x8010EC54`, `st12 0x80105994`, `st08 0x8010890C`, `st10 0x80108C68` and the older `st13 0x80110A10`. **None is renamed**: the object is unknown (a walking stage object with the block at +0x348, `StgSteerSub` in `include/ovl/stgsteer.h`); the comment has the sub-states.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st03 0x8010EC54`, `st12 0x80105994`, `st08 0x8010890C`, `st10 0x80108C68`, `st13 0x80110A10` | same | func | kept: the per-frame step of a walking stage object (sub-states 0, 1, 2, 3, 10, 11, 15, 20: random countdown, walk at 0x40/0x80 by the distance to the player, turn toward `sub->target` or the heading `sub->heading`); the object is unknown |
| `StgSteerSub` (type) | new | type | named for its use: the 0x2C-byte block at +0x348 of the stage record as the steering handler sees it (flags, heading, countdown, distance, flag word, target position) |
| `StgSteerSub.f2`, `.f4`, `.f8` | `heading`, `countdown`, `dist` | field | named for their use (m7-headers13 r2): `f2` is the heading the turn state 20 steers toward (passed to `func_80031D5C` with the object's `f56`/`f64`); `f4` the countdown the walk/wait states draw at random and count down to 0; `f8` the distance to the player (`func_80030254`'s result, stored every frame, walk speed switches at 300). Types, order and `PS1_LAYOUT` unchanged; `fC` (flag word) keeps its offset name until its bits are read |

### The headers-pass-13 st17 conversions (m7-headers13 r1, 2026-10-16): names kept
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st17 0x801180B4`, `st17 0x80119068` | same | func | kept: scene-start steps of the stage-17 sequence (sub-step `f05`: player set-up and CD queue, player reset and sound 0x5E, CD wait, scene-record words); siblings of `func_80116E28`; the sequence's scene is unnamed. Parameter `obj`; the swarm's "needs header" reason was a stale-ELF refusal, no header was missing |

### The headers-pass-13 st0a conversion (m7-headers13 r1, 2026-10-16): name kept
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0a 0x80111C3C` | same | func | kept: the per-frame step of a thrown piece of the stage-0a effect family (launch on hit bit `0x20000000`, spawn effect and remove on a hit or `f7C`, 0x96-frame life); the object is unnamed. Parameter `obj`; the comment above the function describes it |

### The headers-pass-14 st1b conversion (m7-headers14 r1, 2026-10-16): name kept
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1b 0x801079C0` | same | func | kept: the same per-frame step of a walking stage object as `st03 0x8010EC54` (see that row; callees `func_801084A0` hit check, `func_80108654` ready check, `func_80108558`/`func_80108424`/`func_801085E4` move/steer passes, in the order of st03's `func_8010F734`, `F8E8`, `F7EC`, `F6B8`, `F878`); parameter `obj`, the comment above the function is the st03 one |
| `st1a 0x80103ECC` | same | func | kept: no honest Capcom-style name yet (it initialises the player and the D_800B55xx block and spawns the effects of the stage-1a start-up); comment added, parameter `arg0` -> `obj` (m7-headers14) |

### The headers-pass-15 st0c conversions (m7-headers15 r1, 2026-10-16): names kept
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0c 0x80105CA8` | same | func | kept: the step handler of a stage object that talks to the player, the same function as `st03 0x8010BF4C` (init, ready wait, turn toward the player with `func_80031BEC`, sound 0x2A and animation 8, a wait for `D_80098A58` bit 27, a final wait for `func_8003A13C`); which object it drives was not seen. Parameter `obj`, local `turn` (the signed turn `func_80031BEC` returns; r2: was `temp_v0`) (the second argument the first draft carried was dropped: the handler table calls it with the record alone, tablecheck); the comment above the function describes it. `func_80105794` is typed `void (StgRec *)` in the three st0c files that declare it |
| `st0c 0x80102370` | same | func | kept: the one-shot hop of a stage object (the same function as `st05 0x8010C8A0`: animations 0x25..0x28, a short arc with a wall check on hit bits 0xF00 and a ground check on 0x1000, then flags `0x109` and `f110` = 6); which object it drives was not seen. Parameter `obj`; locals `sub`, `left1`..`left4` (the countdown after its decrement), `step`, `hit`; the comment above the function describes it |
| `st0c 0x8010B064` | same | func | kept: the set-up step of a short stage effect (the same function as `st10 0x8010EB64`), an `StgFx` slot filled by its sub-type byte (shape word, colour word, size bytes, lifetime, next state; sub-type 3 takes its lifetime and a new `f0C` from the byte triples `D_801000E4`/`D_801000E8`); the effect was not identified. Parameter `rec` with the `fx` view, local `tables` (the two byte triples copied to the stack; r2: was `sp`); the comment above the function describes it. The `Tri3` typedef and the two externs are local to the file as in st10 |
| `st0c 0x8010BBD4` | same | func | kept: the step of a scene object that takes the player over for a short sequence (the same function as `st10 0x8010DFB8`: player animations 0x34/0x35, a matrix turn while `D_80098A58` bit 27 is set, an effect and a sound from the tables `D_8010D8F0`/`D_8010D8B0`); which scene it belongs to was not seen. Parameter `obj`, locals `pl`, `sc`, `m`, `n`, `fl`; the comment above the function describes it |
| `st0c 0x801019A8` | same | func | kept: the step handler of the stage-start scene (the same function as `st0b 0x80118D40`: queues the stage's CD file, waits, runs the record's handler table, copies the player's saved position into the camera words and sets camera mode 2 with the stage's fixed camera); no honest short name for the scene yet. Parameter `hdl`; the comment above the function describes it |
| `st0c 0x80102568` | same | func | kept: the state handler of a stage object that launches itself, hops and spawns four effects from a vector table (the same function as `st11 0x80100EA4`, which has the same comment); which object it is was not seen. Parameter `obj`, locals `sub` (the group at +0x348, `StgSubHit`), `i`, `hit`, `r`, `fx`; the comment above the function describes it. The `StgSubHit` typedef moved above the function (it was not in st0c yet) |
| `st0c 0x80109B1C` | same | func | kept: the mode-driven behaviour step of a stage object (a mode byte at +0xEC: 2, 5, 7, 10, 12, 13; waits on `D_80098A58` bit 27 and on flag bits of the byte at +0xEE, plays effects 0x17B..0x17E and sounds, calls `func_8010979C`); no twin in another overlay (the `st08` function of the same address is an unrelated wrapper), which object it is was not seen. Parameter `obj`, locals `sub` (the bytes at +0xCC), `st`, `dist`; the comment above the function describes it. Matching form: the state chain of mode 2 is an `if`/`else` on a `u8` copy |

### The userpath48 conversions (m7-userpath48 r1, 2026-10-17): names kept
Six functions converted to C by m7-userpath48 got their comments and readable locals and parameters ("The naming pass" above). **None is renamed** (the objects behind them are not identified): `func_8004678C` is the rising phase of a hopping effect record (locals `half_size`, `vspeed`; the record is whatever `func_8004676C` starts, not read), `func_8001663C` is main state 8 of `D_80082114`, a full-screen menu entered with SELECT in play (its two callees `func_8006259C`, `func_800625DC` are asm and unread: a name such as `Menu_...` would guess what it offers), `func_800169AC` the twin of `func_80016798` for state 10, and `st00 func_801126DC`, `func_801127A0`, `func_801128CC` are states 2, 3 and 4 of the door object whose state 1 is `func_80112568` (parameter `arg0` -> `door`; fields keep offset names). The door's fields are tied to the events 0x7B1 / 0x7B2 and the trigger test of `func_80050C2C` only by the comments.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8004678C` | same | func | kept: rising phase of an effect record's hop (size shrinks by `D_80097EE0[type] / 8`, speed += gravity, state + 1 at the top of the arc); which effect is unknown |
| `main 0x8001663C`, `main 0x800169AC` | `Island_map_screen_state`, `Game_over_alt_state` | func | State 8 now has named island map callees. State 10 remains a proposal because the game-over handler queues a sound without defining two of its command words. |
| `st00 0x801126DC`, `st00 0x801127A0`, `st00 0x801128CC` | same | func | kept: the door object's states 2 to 4 (timer f0B = 0x10 in each phase, matrix scale coefficient at +0x18 plus rotation about Y from f0C; state 2 ends with sound 0x185 and clears event 0x7B2, state 3 plays 0x106 and sets 0x7B2, state 4 ends with 0x186 and clears 0x7B2; 0x105 belongs to state 1) |
| `D_800C356E`, `D_800C356F` | same | data | kept: the request record's stage index and entry point bytes; `s8 []` in `include/stgreq_ids.h` (was `u8 []` until m7-userpath48 r2); every overlay except st05 takes it from there since m7-headers18 |

### The userpath49 conversions (m7-userpath49 r1, 2026-10-17): names kept
Seven functions of `src/ovl/st00/text_80111718.c` converted to C, each with its comment and readable locals (`record_words`, `next_state`; "The naming pass" above). **None is renamed** (the objects are not identified beyond their behaviour: a door and a model that scales about Y).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st00 0x80112968` | same | func | kept: the door object's state 5 (puts the IDX node of the tile in word +0x44 back to the word kept at +0x2C by the init, state back to 0); `D_8011C928` is the door's state table (0 `func_801124B0` init, 1 `func_80112568`, 2 `func_801126DC`, 3 `func_801127A0`, 4 `func_801128CC`, 5 this) |
| `st00 0x80112994`, `st00 0x801129D4`, `st00 0x80112B28` | same | func | kept: the object-loop handler of the kind-2 slot of the pool `D_800BF118` (`D_8011A6CC[2]`), its init and its per-pass step: an object that scales a model about Y, the percent in f0D; what it is in the game is not known (reached only by a memory poke) |
| `st00 0x80112AB4`, `st00 0x80112AC0`, `st00 0x80112AF4` | same | func | kept: entries 0..2 of the sub-state table `D_8011C94C` of that object (take f0C; count f0D down to 10; count f0D up to 100) |

### func_8006259C (m7-userpath49 r2/r3, 2026-10-17): back to asm, name kept
The r2 conversion (MATCHING with an `__asm__("D_800987F4")` second name) was reverted in r3: the alias idiom is not accepted (`docs/hard-ptrorder.md`, state 8 stops), and no single declaration matches. The function is `INCLUDE_ASM` again, so there is nothing to name yet. What r2 read from the asm for the day it goes FUNCTIONAL: `D_800987F0` is the step (a byte read and written through `$gp`, cleared as a word by this function), `D_800987F4` the mode (word cleared, then its low byte set from `D_800C1B62`), `D_800987F5` the cursor byte; what the menu offers is for `func_800625DC` (and `func_80062880`, `func_800627D8`) to say, so the names stay.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8006259C` | same | func | kept: resets the state-8 menu (step word 0, mode word 0, mode byte = `D_800C1B62` >= 9); asm |

### The island map screen (m7-userpath50 r1, 2026-10-18): main state 8
Main state 8 (`func_8001663C`, entered with SELECT in play when the map flag `D_80098004` is 0) shows a picture of the island with a blinking blue marker; the pad turns between pages (the town with its districts, the gates and portals). **Source of the identification: our own PC build**, `--state-at pass:9000 8 0` on the SHORT prefix with frame dumps at vblank 18500 (the district map, a red marker on the player's position) and 19100 (after RIGHT: the gate and portal page), 2026-10-18; and two no-op experiments: with `func_800627D8` empty the picture is gone and only the marker is left, with `func_80062880` empty the picture stays and the marker is gone. No Capcom name is attested, so the names are `behaviour:` names.

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x800627D8` | `Island_map_draw` | func | behaviour: queues the island picture (a flat-grey textured quad over x 0x20..0x11F, y 0..0xF0) into the display buffer's ordering table; called every frame by `func_800625DC` step 0. MATCHING, renamed with the four steps ("Renaming a symbol") |
| `main 0x80062880` | `Island_map_marker_draw` (was `func_80062880`) | func | behaviour: queues the animated island-map marker using stage and entry point. MATCHING after natural paired corner stores and an explicit entry clamp; renamed in m7-mainretry3. |
| `main 0x8008DB34` | `Island_map_marker_points` (was `D_8008DB34`) | data | behaviour: array of signed-halfword x/y marker points; the marker selects one by stage and entry point. Shared game work `D_800C1B10` and display-buffer array `D_80098934` retain their names because this draw identifies only their map-facing use. Private MapGameWork fields are `stage` and `entry_point`. |
| `main 0x8006259C` | `Island_map_reset` (was `func_8006259C`; renamed in m7-swfix23) | func | behaviour: clears the screen's state words and sets the mode (two pages below `b52` 9, three otherwise). FUNCTIONAL (`func_800625DC.c`) |
| `main 0x800625DC` | `Island_map_step` (was `func_800625DC`; renamed in m7-swfix23) | func | behaviour: step machine: step 0 draws and reads the pad (TRIANGLE / START / SELECT leave with sound 0x83; CROSS / R1 / RIGHT and L1 / LEFT turn the page with sound 0x82), step 1 queues the page's CD file, step 2 waits for the CD. FUNCTIONAL (`func_800625DC.c`) |
| type `IslandMap` (`include/islandmap.h`, was `SelectMenu`) | `IslandMap` | type | behaviour: the screen's state at `D_800987F0` / `D_800987F4`: `step`, `mode`, `cursor` (the page shown), a spare byte; the fields keep their names (their meaning is the page counter, one comment each) |

The earlier "kept" rows for `func_8001663C`, `func_8006259C` and `func_800625DC` (m7-userpath48 / 49) stand: `func_8001663C` is the handler of the island map state and is not renamed until the whole state is understood (its step 3/4 CD file 0x15 is the play data).

### The scene transition of a door (m7-userpath50 r1, addendum 1, 2026-10-18): names kept
`func_8001D990` steps the scene record `D_800C4C48` (byte 0 nonzero while a transition runs, byte 1 the mode); for the mode that opening a door starts (the user's stop at the second door of the game) it calls `func_800485E4`, which dispatches on the record's byte +4 (the phase) through `D_8008A778`; phase 0 is `func_80048620`. Both MATCHING, comments written. **Names kept:** what the mode is called in the original, and what the later phases do, is not read (the next stop is phase 1, `Scene_door_phase1`, 828 B); `Scene_door_...` would guess.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x800485E4` | same | func | kept: handler of the scene record's door-transition mode, one table dispatch on byte +4 through `D_8008A778` |
| `main 0x80048620` | same | func | kept: phase 0 of that transition (player flag |= 3, `func_8002EE90(8, 0x80)`, waits for `func_80042238`, then loads `D_800BC7F0` from `D_8008A9D4` by the request's h10 >> 10 and steps to phase 1) |

### The second door's transition, phase 1 and the object behind it (m7-userpath51, 2026-10-18): names kept
`func_800485E4` dispatches the scene record's phase byte +4 through `D_8008A778`; phase 0 is `func_80048620`, phase 1 **`Scene_door_phase1`** (14 steps on byte +5; its steps 3 and 11 call `Scene_door_wait_fade`). The door object (st00) runs `func_801068A8` (actor wrapper over the handler row `D_8011C020`), `func_80106B10` (state handler over `jtbl_801000D4`), whose state 0 calls `func_80106974` (set-up) and `func_801074F0` (the rotated offset). All six carry a comment for humans; no name is invented, because what the transition is called in the original (and which door object this is) is not attested.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x80048704` | `Scene_door_phase1` | func | Behaviour (m7-mainname1 r1). Slot 1 of the door table `D_8008A778` through `func_800485E4`. Places the player at the source and destination in the request record, sequences the camera and fade steps through `Scene_door_wait_fade`, then advances to `func_80048A40`. |
| `0x80048A9C` | `Scene_door_wait_fade` | func | Behaviour (m7-restorename1 r1). Scene_door_phase1 uses this in steps 3 and 11 and reads the stage-indexed duration table. |
| `st00 0x801068A8` | same | func | kept: the per-frame actor wrapper (motion block copy, handler row `D_8011C020[f03]`, `func_8002C8CC` when flag 2 of byte +0 is set) |
| `st00 0x80106B10` | same | func | kept: the interactive stage object's state handler (FUNCTIONAL, `st00_func_80106B10.c`); proposed `Door_object_state` when the object is confirmed to be the door |
| `st0e 0x8010148C` | same | func | kept (m7-sweep70): the same interactive stage object state handler as `st00 0x80106B10`, also `st09 0x8010A13C`, `st13 0x8010BB8C`, `st14 0x80108290` (identical asm under masking of the relocations, checked). MATCHING, the C of the st00 copy; header comment, `obj`, `player`, `nextState`, `kind`, `amount`, `flagIdx` for its parameter and locals. The family would take one name (`Door_object_state` proposed) when the object is confirmed to be the door |
| `st00 0x80106974` | same | func | kept: the object's set-up (flag bits 1 and 2, size words 0x200, colour 0x4210, animation rows `D_8011C03C` / `D_8011C048`, the box (-0x30, -0x48, 0, 0x48), the position copy at +0x310) |
| `st00 0x801074F0` | same | func | kept: `(x, y, z)` offset rotated by `yaw` about Y into a `StgPos` (mirrored when x is negative), by an identity matrix and `RotMatrixY` / `ApplyMatrixSV` |
| `main 0x8003B5B4` | same | func | kept: the stage 5 / 6 timers' set-up (FUNCTIONAL, 30 lines off, `docs/hard.md` "m7-userpath51"; now the `-G0` file `game_8003B5B4.c`) |

### The T9zl conversions (m7-card-t9zl r1, 2026-10-18): names kept
Six functions converted by m7-card-t9zl got their comments and readable parameters and locals ("The naming pass" above). **None is renamed**: the objects behind them are not identified beyond their behaviour. `func_8002CA10`'s parameters are `pos`, `flags8`, `div64`, `low12`; `func_8002FBF4` (comment since the conversion; locals `rec`, `bits`, `i`, `j`; renamed `Pool_free_below_entry_area` by m7-lane6big1 r2); `func_8011B0B4` (`obj`, `sub`, `i`, `ang`, `t`); `func_80101A70` (`obj`, `table`); `func_8011E92C` (`obj`, `q`, `prev`, `cur`, `val`, `tint`); `func_8011CF8C` (`obj`, `fx`, `step`, `vx`). The in-use words `D_800989F0`, `D_800987E8`, `D_80098B20`, `D_800987CC`, `D_800989CC` stay scalar `u32` in the committed source (an experiment with `u32 []` is in `docs/hard.md`).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8002CA10` | same | func | kept: queues one record from a position (the height from the probe `func_80048EA4`) for `func_8002CB18`; no Capcom name known |
| `main 0x8002FBF4` | `Pool_free_below_entry_area` (since m7-lane6big1 r2; row in "Main's big FUNCTIONAL functions") | func | frees the live records of the actor pools whose pointer word is outside the entry area (the clean-up before the next entry); no Capcom name known |
| `st05 0x8011B0B4` | same | func | kept: entry 3 of `D_80131988`, the state machine (by `f09`) of the object that `func_8011ADB4` sets up |
| `st05 0x80101A70` | same | func | kept: the title loader's set-up after its CD read (state 4 of `func_801017C4`); FUNCTIONAL form parameter `loader` (m7-stageasm30) |
| `st05 0x801188C0` | same | func | kept: steps a stage record, updates motion, and handles collisions; FUNCTIONAL locals `rec`, `pl`, `hit`, `count`, and `fx` (m7-stageasm30) |
| `st05 0x8011E92C` | same | func | kept: entry 6 of the ObjCall table `D_8012D9A4`, the per-step handler of the object `Stg_init_animation_block` sets up; calls `D_80131B10[f08]` |
| `st05 0x8011CF8C` | same | func | kept: spawns four effect records (kind 3) from the four 0x18-byte steps of the record's `f180` vectors; called by `func_8011B0B4` (state 2 on odd counts, state 6 at the landing) |
| `D_80131B10` | same | data | kept: the 3-entry state table of that object (`Stg_init_animation_block`, `func_8011EBAC`, `func_8011EBFC`); called as `StgFn` (the record only) |

Six functions converted by m7-card-t9zm got their comments and readable locals ("The naming pass" above). **None is renamed**: the objects behind them are not identified beyond their behaviour.

| Old | New | Kind | Why |
|---|---|---|---|
| `st05 0x8011EC1C` | same | func | kept: entry 0 of `D_80131B1C`, the animation-block step of the state object (locals `blk`, `frame_table`) |
| `st05 0x80110850` | same | func | kept: the per-frame step of the `D_80131358` object; its callee `func_80110B78` now takes `StgRec *` |
| `st05 0x8012D518` | same | func | kept: state 0 of the animation slot (`D_80137D98` via `func_8012D4DC`; locals `first`, `script`, `ticks`) |
| `st05 0x8012D61C` | same | func | kept: the palette step of an animation slot (blends the colour table half-way or fully, or copies it; called by `func_8012D5B4`) |
| `st05 0x801021D4` | same | func | kept: a handler of the title controller's table `D_8012EE38`; sets the sprite object's mode to 4 at counter 0x19 |
| `st05 0x801024FC` | same | func | kept: a handler of `D_8012EE38`; puts the fifth object at its rest position at counter 0 |
| `main 0x8002CA10`, `0x8002CFA4` | same | func | now MATCHING at `-G0` (only in the field-array spelling with a scalar count; the `QueueRec` spelling is 49 lines at both settings; `docs/compiler.md`, ninth amendment); `func_8002C794`, `func_8002C8CC` stay FUNCTIONAL (`func_8002CB18` MATCHING since m7-mainrule1 r2) |

Six functions converted by m7-card-t9zn got their comments and readable locals ("The naming pass" above). **None is renamed**: no Capcom name is attested and the objects behind them are identified only by behaviour.

| Old | New | Kind | Why |
|---|---|---|---|
| `main 0x800384A4` | same | func | kept: the camera aim called by `func_8001E550`; parameters renamed in the `[sym]` commit |
| `st05 0x8011EFF8` | same | func | kept: the animation-block step of the second state handler |
| `st05 0x80101C24` | same | func | kept: a title state handler in three steps (the st0b overlay has its own different `func_80101C24`) |
| `main 0x8005D620` | same | func | kept: takes a free row of the three rows at `D_800BBD78 + 0x48`; `D_80098AF0` counts the rows taken |
| `main 0x8005C978` | same | func | kept: the update dispatch of a HUD record through `D_8008D7C4` (one entry: `func_8005C9B4`) |
| `0x8005CEFC` | `Hud_draw_object_bar` | func | Behaviour (m7-mainname1 r1).  func_8005C2B8 sends active HUD records 2 through 4. The handler reads the linked object, scales its values with the HUD record shift, and selects outline and fill sprites. |
| `D_800C356E`, `D_800C356F` | same | data | the one declaration of the pair is in `include/stgreq_ids.h` (13 files lost their own) |

Six functions converted by m7-card-t9zo got their comments and readable locals ("The naming pass" above). **None is renamed**: no Capcom name is attested and the objects behind them are identified only by behaviour.

| Old | New | Kind | Why |
|---|---|---|---|
| `main 0x8005D39C` | same | func | kept: the HUD sprite draw with a colour word (a `POLY_FT4` sibling of `func_8005D298`; the fifth argument `extra` becomes the colour word) |
| `main 0x80048A40` | same | func | kept: phase 2 of the door transition (the scene record's handler `D_8008A778[rec[4]]`) |
| `st05 0x8011DA0C` | same | func | kept: the damage step of a stage object (rows of hit words at +0x450, hit points at +0x6E) |
| `st05 0x8011B3CC` | same | func | kept: entry 0 of the handler table `D_80131998` (waits out the counter at +0x444) |
| `st05 0x8011D6F8` | same | func | kept: the object turns to the player and takes its next state (tables `D_80131A34`, `D_80131A14`) |
| `0x80030418` | `Math_test_local_direction (proposed)` | func | Behaviour (m7-mainname1 r1). Sibling func_80030628 and RotTrans establish the coordinate conversion; st03 and st05 use the returned mask to choose movement. Shared overlay callers and the existing MATRIX word view keep the symbol at its address. |

Six functions converted by m7-userpath52 got their comments and readable locals ("The naming pass" above). **None is renamed**: all are handlers of the stage objects behind the second door whose kind the code does not show.

| Old | New | Kind | Why |
|---|---|---|---|
| `st00 0x80115EAC` | same | func | kept: the init of an actor slot (key byte at +3; frees the record when the scene event 0x608 / 0x609 is set; local `event`) |
| `st00 0x80115480`, `0x801155A4`, `0x801156C8` | same | func | kept: opcode handlers of `func_80114504`, siblings of `func_8011466C` (the events 0x61D / 0x61E / 0x620-0x622); parameters `obj` (the stage record) and `entry` (the table entry, whose bytes +1 and +8 are the message and the state; review P3 of userpath52) |
| `st00 0x801161D4` | same | func | kept: the per-pass handler of a breakable object (local `hit`, `sel` the pointer to the selection word, `PL_WORK.f184` of the player record (was an `extern u32 D_800B5334[]`, dropped in the userpath52 review)); `StgCell` and `Eight` are PS1-layout views |
| `st00 0x80116750` | same | func | kept: the per-pass handler of the key 0xA0 slot of `func_80115EAC` (pulses the model's colour tables; locals `phase`, `shade`, `sub`, `entries`, `palette`); `or_word` is the inline OR helper the permuter found |
| `main 0x8002DC84` | `func_8002DC84`, proposed `Stg_node_pair_read` | func | proposed, behaviour: reads pair `a3` of the sublist `a2` of a stage node `a1` (sublist address = word at node + 0x18 + 4 * a2; head word whose low byte counts the header words that follow, then 8-byte pairs of packed pointers) and writes four words to `a0`: the head word, the tag byte of the pair's second word, then the two addresses as KSEG0 pointers. What the node is for is not read, so the name is a proposal. FUNCTIONAL (`src/pc/functest/func_8002DC84.c`): 18 differing lines on register choices (m7-sweep71), renamed when it matches |
| `main 0x8002DD1C` | same | func | done by lane 4 (master): the converted function and its naming row are master's (m7-lane4a/4b); my m7-sweep71 conversion was dropped in the merge |
| `main 0x80048D08` | same | func | done by lane 4 (master): the converted function and its naming row (below, `0x80048D08`) are master's; my m7-sweep71 conversion was dropped in the merge |
| `main 0x8002D27C` | `Model_table_entry_set` | func | renamed in m7-swfix17 (was kept): writes the first two words of an 8-byte buffer into an entry of a model's packed table, the entry `Model_table_entry` returns for the same `model` and `index` (the same address arithmetic, then two word stores); parameters `model`, `index`, `value`, local `slot`; `entries` is the permuter's unused first read (a byte read since m7-swfix17) |
| `main 0x800302E4` | same | func | kept: the 3D distance between two halfword points (`SVECTOR d` local; 26 callers declare it `s32 f(u8 *, u8 *)`), no honest Capcom-style name beyond that (m7-card-t9zp) |
| `st05 0x8011D1E0` | same | func | kept: the stage object's next move by its state f09 (states 1..10: turn towards an entry of `D_80131A14`, wait counters, arrival tests); locals `ang`, `h`, `gap`, `around`, `wanted`, `cur`, `e`, `pl` (m7-card-t9zp) |
| `st05 0x8011C9B0` | same | func | kept: spawns the shot effect of the object `func_8011BCF4` steps (kind-3 record from `func_80031518`; locals `made`/`e` the record, `spread`, `ang`, `sn`, `c`, `flags` the +0x440 base, `pl` the player record; `PL_WORK.f3AA`, `fC4` used) (m7-card-t9zp) |
| `0x80030EE8` | `Effect_aim_velocity (proposed)` | func | Behaviour (m7-mainname1 r1). The st05, st1a and st1d callers aim effects at a position using constant speeds. The function sets velocity and step count. The shared stage references and unproven arithmetic domain keep the symbol at its address. |
| `st05 0x80120560` | same | func | kept: the set-up of the sprite effect record that `func_801204C4` steps (state 0 of `D_80131CDC`); local `flags` the flag byte f0F; fields used `f88`, `f8C` (packet header, colour), `f0B` (lifetime), `f0E` (kind) (m7-card-t9zp) |
| `main 0x80037738` | same | func | kept: the hit-mask step of `func_80037694` on its own (parameters `mask`, `arg1`) (m7-card-t9zp) |
| `st05 0x8012098C` | same | func | kept: the end of a stage object (takes a pool record when there is one and fills it by bit 0 of the flag byte f0F with `func_801209F8` or `func_80120A38`, then clears f00 and frees the object); parameter `obj` the stage object, local `fx` the effect record (m7-card-t9zq) |
| `main 0x8003777C` | same | func | kept: the damage to an IDX record (parameters `rec_no`, `damage`; locals `p` the halfword at +6, `hp_word` its value (low 12 bits a count, top 4 a shift), `left`); the name stays because what the records stand for is not identified (m7-card-t9zq) |

m7-swfix3 (swfix lane): the functions converted this round got comments and readable locals and parameters ("The naming pass" above). **None is renamed**: they are state handlers and per-frame steps of stage actors and objects whose identity is not read from the code.

| Old | New | Kind | Why |
|---|---|---|---|
| `st1b 0x801054DC` and its copies `st08 0x80106910`, `st03 0x8010BB0C`, `st06 0x8010C698`, `st10 0x8010558C`, `st0a 0x801077D4`, `st12 0x801046B8` | same | func | kept: the state handler of a ground-walking actor (states 0..6 and 8 in `f08`; locals `actor`, `probe`, `ground_y`, `turn_8`) |
| `st09 0x80101EA8`, `st1d 0x80103FD8` | same | func | kept: the state handler of an actor that keeps turning toward a target record (target address at group +0x58; local `group`) |
| `st0c 0x80107E84`, `st0a 0x8010AF04`, `st10 0x80107BA8`, `st11 0x801067C0` | same | func | kept: the per-frame step of an actor with a timer at `f36C` and a probe by `func_80030628` |
| `st0c 0x80107640`, `st0a 0x8010A6C0`, `st10 0x80107364`, `st11 0x80105F7C` | same | func | kept: the per-frame step of an actor with two probes (`func_80030628`, `func_80030418`), a cooldown at +0x2E8+0x53 and an attack state 3 |
| `st1a 0x80123260` | same | func | kept: the per-frame step of a part of a multi-part object (owner at `blk->owner`, index `f0D`; locals `part`, `blk`, `col`, `rgb`) |
| `st06 0x80101470` | same | func | kept: the 23-step state machine of an opening scene (`TitleCtl *h`, step `h->sub`); the scene itself is not identified |
| `st14 0x80101F2C`, `st13 0x80105A5C` (twin of `st0e 0x80109DEC`) | same | func | kept: the setup of a stage entry object (the stages 0xE, 0x13, 0x14 and the others; `D_800C1CA4` is the used flag) |
| `st19 0x80109304`, `st10 0x80109E50`, `st06 0x8011B998`, `st17 0x8010FEC4`, `st0b 0x8010EC84` | same | func | kept: the per-frame step of a homing projectile (0x2C-byte table row by `f03`; locals `proj`, `heading`, `dir`, `to_target`, `hit`, `speed`, `speed_max`, `turn_a`, `turn_b`) |
| `st09 0x801144E8` | same | func | kept: the per-frame step of a record that follows its parent's vector and matrix (locals `obj`, `tail`) |
| `st09 0x80114A10`, `st0b 0x8010F0FC`, `0x8010F158`, `0x8010F1B4`, `0x8010F1D4` | same | func | kept: empty or one-call table handlers; the parameter is the `StgRec *` the tables pass |
| `st09 0x80111650` | same | func | kept: the stage-9 spawn/hit step (locals `actor`, `seq`, `effect`, `saved_pos`, `saved_fix`, `player`, `linked`, `frames`, `step`; comment added) |
| `st1a 0x8011B000` | same | func | kept: the per-frame step of a stage-1A object with the `StgTail440C` block (locals `obj`, `tail`, `obj_pos`, `effect`, `ground_y`, `count`; comment added) |
| `st08 0x801105AC` | same | func | kept: the step handler (steps 0..9) of a stage-8 object that walks the table `D_80114230` by the round counter `D_800C1C60` and shows numbered messages; locals `verdict`, `round_ptr`, `round_bump`, parameter `obj`; the scene is not identified |
| `st0b 0x8010FC18` | same | func | kept: the per-frame step of a homing projectile with the table words `D_8011B640`/`D_8011B64C` selected by `f0D` (a life counter `f0B`, a six-entry position history from `0xD4`; locals `obj`, `hit`, `life`, `target`, `heading`; comment added; m7-swfix5) |

Five functions converted by m7-userpath54 got their comments and readable locals ("The naming pass" above). **None is renamed**: all are per-frame or set-up steps of actor records whose kind the code does not show (the ledge-grab step, the fall start, the wrapper and set-up of a slot with its group at +0x4E0).

| Old | New | Kind | Why |
|---|---|---|---|
| `0x8003EB08` | `Actor_action_step_ledge` | func | Behaviour (m7-mainname1 r1). `func_80040818` enters action 13 in `D_80089FA4` after its ledge probes agree. The handler probes the floor ahead with `func_80048EA4`, adjusts the actor height when it can step up and invokes `Actor_fall_start` on the drop path. |
| `main 0x80040178` | same | func | kept: starts the fall of a record in phase 1 when the floor under it drops below the block's height at +0xA; locals `height`, `floor` |
| `main 0x8003EE68` | same | func | kept: starts the fall (mode 7, phase 4, animation 0x12); the common tail of `Actor_action_step_ledge` and `func_80040178`-style handlers |
| `st00 0x8010A68C` | same | func | kept: per-frame wrapper of a slot whose group sits at +0x4E0 (twin of `func_8010226C`); parameter `obj`, local `grp` |
| `st00 0x8010A844` | same (MATCHING since m7-swfix14) | func | kept: set-up of the same kind of slot (twin of `func_80102410`); parameter `obj`, locals `grp`, `life`, `height`, `tbl` (the table word `D_8009884C`), `kind` (the record's byte +2) |

Fourteen functions converted by m7-userpath55 got their comments and readable locals ("The naming pass" above; the effect record's comments and names are in `63fb96f7`, the others carry theirs in the commit that converted them). **None is renamed**: all are per-frame, state or damage steps of records whose kind the code does not show (the D_8011CAE4 / D_8011CAF0 effect records, the slot with its group at +0x4E0, the height probes).

Six functions converted by m7-userpath56 (`func_8010B1C0`, `func_8010B4B0`, `func_8010B6C8`, `func_8010BDF0`, `func_8010BED4`, `func_8010AD08`) got their header comments (phases, group fields, descriptor table `D_8009884C`) and readable locals (`obj`, `g`, `pl`, `count`, `top`, `hit`) in the commit that converted them. **None is renamed**: they are state steps of a slot whose kind the code does not show.

| Old | New | Kind | Why |
|---|---|---|---|
| `main 0x80049448` | same | func | kept: the wrapper of `func_80049470` (position, vector word, class byte of a record); returns `s32` |
| `main 0x80049470` | same (FUNCTIONAL) | func | kept: the ceiling height probe over the 3x3 tiles; the tile list is built on the scratchpad |
| `st00 0x80113EE0..0x80114370` | same | func | kept: the handlers of the effect record at D_8011CAE4 (set-up, per-frame step, damage) and of D_8011CAF0 (states 0-2); locals `obj`, `words`, `variant`, `flag_hw` |
| `st00 0x8010A9C8` | same | func | kept: the per-frame state step of the +0x4E0 slot; locals `dx`, `dz` (the box distances) |
| `st00 0x8010AE00`, `0x8010AFF8`, `0x8010C294`, `0x8010C070` | same | func | kept: the waiting state, the walking state, the next-state pick (weights, locals `roll`, `pick`) and the walk to a spot (`D_80122458` is the target point) |
| `st00 0x8010C35C` | same (FUNCTIONAL) | func | kept: the damage step of the slot (amount in the word at group +0x14, descriptor byte +9 * 16 as the limit); locals `left`, `sum`, `y`, `fx` |

### The T9zr conversions (m7-card-t9zr r1, 2026-10-20): names kept, one proposed
Five functions of `game_80037534.c` converted by m7-card-t9zr got their comments and readable parameters and locals ("The naming pass" above): `func_80037C50` (`rec`, `p`, `n`), `func_80037818` (`rec`, `idx`, `p`, `h`), `func_80037CD8` (`cell`, `x`, `z`, `i`, `nx`, `nz`, `c`, `rec`; the unused `pad` is a codegen device), `func_80037890` (`bits1`, `bits2`, `rec`, `pos`, `shift`, `hed`, `scatter`, `radius`, `count1`, `count2`, `angle`, `step_a`, `step_b`, `rnd`, `piece`, `theta`) and `func_800398F8` (`power`, `near`, `far`, `pos`, `d`, `dist`). **None is renamed**: the IDX records (12-byte records at `0x8015C000`: a position, a hit-point count with a shift in the top four bits, a node word) are tile objects whose kind the code does not show (they are hit, flood-filled by their record number in the tile window and burst into debris when destroyed), and an honest name needs that kind. No Capcom name is known for any of them. `func_80037890` is FUNCTIONAL, so its proposed name is only in the comment; the five stay `func_` until the kind of the object is known.

| Old | New | Kind | Why |
|---|---|---|---|
| `main 0x80037C50` | same | func | kept: queues the cell (x and z in tiles, relative to the tile window) of an IDX record on the entry stack `D_8009A378` (count `D_80097D24`) |
| `main 0x80037818` | same | func | kept: kills an IDX record (clears its count halfword) and starts the debris bursts of `func_80037890`, with the old shift deciding the first burst's size |
| `main 0x80037CD8` | same | func | kept: one step of the flood fill over the tile window (`func_80037F60` repeatedly dispatches the current top of the entry stack to it; the step itself pops the entry, on its no-hit-points branch only, the other branch leaves the entry while it queues the neighbours and clears the record): a record with hit points spreads to its equal neighbours, an empty one to the neighbours of the same kind that still have hit points |
| `main 0x80037890` | `Stage_idx_debris` (was `func_80037890`) | func | m7-lane6big16 naming pass: MATCHING since m7-lane6big16; the two debris bursts of a killed IDX record (pieces from the pool `func_80031618`, types 5 and 1) |
| `main 0x800411DC` | `Actor_seek_target` (was `func_800411DC`) | func | m7-lane6big16 name retained; m7-solsw32 r1 MATCHING: chooses the nearest live, reachable object among four actor pools and stores its distance and PS1 address when within 0xD0. The fourth pool uses one typed 0x50-byte slot cursor. Existing assembly-derived fixture `src/pc/functest/Actor_seek_target.c` retained. |
| `main 0x8001A274` | `Sound_calc_volume` (was `func_8001A274`) | func | m7-lane6big16 naming pass: MATCHING since m7-lane6big16; works out a voice's left and right volumes from a 12-byte source record (`src`: kind 0 pans and attenuates by its two words, kind 1 pans by the cosine of the bearing from the player and fades by `dist` out of 5000), the larger of both in mono, then scales both by the two 7-bit master levels `D_800AD148`/`D_800AD150` (kept: which master each is was not seen). Called by `func_8001A744` before `SpuSetKeyOnWithAttr`. Parameters `src`, `vol`, `left`, `right`, `dist`; locals `ang`, `k` (the bearing masked to 0..0xFFF), `c` (the cosine on 0..0x80) |
| `0x8004FBE8` | `Map_wall_resolve_xy` | func | behaviour: func_8004F44C and Bdc8 send x-edge cases here; func_80050A24/func_80050AFC probe the x and y pushes and the chosen axis updates the working point. |
| `0x8004F8BC` | `Map_wall_resolve_yz` | func | behaviour: func_8004F44C and Bdc8 send z-edge cases here; func_80050A90/func_80050AFC probe the z and y pushes and the chosen axis updates the working point. |
| `0x80021258` | `Map_scan_columns` | func | behaviour: func_80020BB4 selects this path by yaw; walks columns, clips row spans and sends nonzero tiles to Map_cell_cull. |
| `main 0x800398F8` | same | func | kept: sets the byte `D_800A395F` (what `func_800398E0` sets from a plain argument) from the distance to the point at scratchpad 0x28; the byte's meaning is not read yet (a shake or rumble strength is the likely guess, not proven) |
| `D_800A395F` | same | data | kept: written by `func_800398E0` and `func_800398F8`, tested against 0 by st1a `text_8012B97C.c`; its meaning is not read |
| `main 0x8001A968` | `Sound_command_start_voices` (was `func_8001A968`) | func | m7-retry31a naming pass: MATCHING since m7-retry31a; entry 2 of the sound-command handler table `D_80082C64` (the per-frame sound step runs `D_80082C64[kind]` on each queued command). Reads the command's `D_8008241C` record (bank slot, tone block, first voice and the count of further voices) and starts each voice below 24 that `Sound_voice_can_start` accepts with `Sound_voice_start`. Locals `cmd`, `slot`, `tone`, `voice`, `extra` (was `n`), `vab` |

### The T9zs conversions (m7-card-t9zs r1, 2026-10-21): names kept
(The rows below: the three of `game_8002D004.c`, then `st05:func_8011B534` and `main:func_80037BB4`, each in its own naming-pass commit.)
Three functions of `game_8002D004.c` converted by m7-card-t9zs got their comments and readable parameters and locals ("The naming pass" above): `func_80030934` (`obj`, `tgt`, `speed`, `cap`), `func_80030968` (`obj`, `tgt`, `speed`, `cap`, `lead`) and `func_800309E0` (`from`, `to`, `vel`, `steps`, `speed`, `cap`, `lead`; locals `d` the offset, `v` the velocity, `dist`, `flat`). The parameters are words in the prototypes (the overlays declare `s32`, xdeclcheck) and are narrowed to halfwords in the prologue, as the original does.

| Old | New | Kind | Why |
|---|---|---|---|
| `main 0x80030934` | same | func | kept: aims a record at a target record with the lead 0x100 (`func_80030968`); the aim-with-lead chain's entry for the overlays (st03, st05) |
| `main 0x80030968` | same | func | kept: the aim step: velocity from the record's position to the target's position copy (+0xC4) into the record's +0x44..+0x48, the step count into the target's +0xCA, the lead into +0x4E |
| `0x800309E0` | `Math_launch_velocity (proposed)` | func | behaviour: func_80030968 calls it for a shot between two positions; it computes 8.8 velocity and a step count. The signed distance squares are unproven across the exposed position range. |
| `st05 0x8011B534` | same | func | kept: a state handler (0..3) of a stage object: state 0 swings the heading f56 between two halfwords over 14 steps, state 1 counts down and then puts the object on a table position, probes the player and chooses a turn direction, state 2 turns by 64 per step in that direction, state 3 raises a flag when the animation ends (fA7 = -1); what the object is (a swinging door, a turret) is not known. Locals `blk` (the +0x440 block), `step`, `mix`, `hit`, `ang`, `turn`, `dir`; `D_800B5274` is the player record's +0xC4 (`PL_WORK` +0xC4, as in the st08/st10/st13 overlays) |
| `main 0x80037BB4` | same | func | kept: the tile of a hit word (a positive word with an IDX record number in its low 16 bits and a flag in bits 16..19: the record's halfword at +6, low 12 bits; 0 = none, -1 = not a counting hit); the overlays call it `tile_row` (`st06 func_8010EE38`), whose reading of the result as a row stays a guess |

See [historical naming note 4](naming-log.md#historical-naming-note-4) in the naming log.

See [historical naming note 5](naming-log.md#historical-naming-note-5) in the naming log.

See [historical naming note 6](naming-log.md#historical-naming-note-6) in the naming log.

### The T9zt conversions (m7-card-t9zt r1, 2026-10-21): names kept

See [historical naming note 7](naming-log.md#historical-naming-note-7) in the naming log.

### The T9zu conversions (m7-card-t9zu r1, 2026-10-21): names kept

`main:func_80055BB0` is opcode 0xA8 of the message command table `D_8008A91C` ((0x8008ABBC − 0x8008A91C) / 4 = 0xA8, between `Moji_cmd_A7_screen_fx` and `Moji_cmd_A9_clear_bit16`); what the command is for in a script is not known (it calls the draw handler indexed by +0x7C when flag 0x4000000 is set), so the `Moji_cmd_A8_` name waits. `main:func_80053158` takes `(rec, o)`: `rec` the player record of `Actor_frame_update`, `o` the record whose word +0xC0 it holds (moved along with it); the name waits for the second record's identity. `st05:func_8012CD7C` (a spark step with `life`), `func_80103744` (steps the byte f08 of the object at f24 and clears its f09), `func_801103D8` (the sibling of `func_80110850`) and `func_8011061C` (a counter-driven mode handler): names kept, the roles are read off the field offsets only. The `D_80131344` handlers' third parameter is `StgCnt *` (the counter group at +0x348) and the second the scene record `StgRec *`.

See [historical naming note 8](naming-log.md#historical-naming-note-8) in the naming log.

See [historical naming note 9](naming-log.md#historical-naming-note-9) in the naming log.

### The m7-swfix9 conversions (r1, 2026-10-21): names kept

See [historical naming note 10](naming-log.md#historical-naming-note-10) in the naming log.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8001FB54..0x8001FDE4` (six setters) | same | func | kept: they store numbers whose table is not read |
| `main 0x80033500`, `0x80012424`, `0x8001319C`, `0x800424D4`, `0x80042528`, `0x800482A8` | same | func | kept: behaviour clear, purpose not |

`main:func_8001DDC0` (`game_8001DD88.c`, converted by m7-swfix9 after the eleventh D1 amendment) got its comment and the parameter name `arg0` stays (the caller is not read): it stores a byte pair in the gp-window halfword `D_80098198` (low byte) and the byte `D_80098199`
and returns the halfword. **Not renamed**: what the pair is (and the stream `func_8001DD88` reads it from through `D_80098B60`) is not known; the globals keep `D_`.

See [historical naming note 11](naming-log.md#historical-naming-note-11) in the naming log.

Three functions converted by m7-userpath61 (nothing is renamed; the names are proposals): `st00 0x80115CA4` (the countdown step after `func_80115C4C`: at 0 it calls `func_8001B2F0(0xF)` and `func_80031A4C` (the call the dying state also makes), at 0x10 it copies the word +0x2C into the IDX node of the record +0x44; propose `Stg_countdown_step` once the actor is identified), `main 0x8001FA94` and `0x8001FBC4` (per-stage table setters of `game_8001F23C.c` that pick halfwords of the stage's object table from the Game_work byte +0x52 and scene flags 0x630 / 0x1C / 0x1B; with `func_8001F828`, `func_8001FB24`, `func_8001FB54`.. propose `Stage_set_table_*` once the table is named). No Capcom name is attested for any of them.

### The m7-swfix10 conversions (r1, 2026-10-21): names kept

See [historical naming note 12](naming-log.md#historical-naming-note-12) in the naming log.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x80012F24`, `0x8001E390`, `0x8001E3F0`, `0x8001DFEC`, `0x8006849C`, `0x80068CE0`, `0x80019AA4`, `0x80019A70`, `0x80019AE0`, `0x8001FC50`, `0x80036A88`, `0x80044A00` | same | func | kept: behaviour clear, purpose not |

### The m7-swfix11 conversions (r1, 2026-10-22): names kept

See [historical naming note 13](naming-log.md#historical-naming-note-13) in the naming log.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x800629F0`, `0x80062A50`, `0x80062C6C`, `0x80068290`, `0x80068BE4`, `0x80047CD8`, `0x800130D0`, `0x800459C0`, `0x80045AB4`, `0x80045BC8`, `0x8001F8DC`, `0x80042A40` | same | func | kept: behaviour clear, purpose not |
| `Func62C6C_Rec` -> `ChannelBlock` | renamed | type | `game_8006259C.c`: five 8-byte channels from +0x10 (the name of the type only; it is a local typedef) |

### The T9zw conversions (m7-card-t9zw r1, 2026-10-22)

Four functions have a header comment and role names; one is renamed (r2), the others stay `func_` (no honest name yet). `st03:func_80102224(ctl)` (the title controller's intro scene handler: a `TitleScn` view, new in `include/ovl/titlectl.h`, with the player `pl`, the record `r`, `turn`); `st03:func_8010D7C4(obj)` (a three-state actor handler: `pl`, `turn`); `st03:func_80108EC0(obj)` (an idle-choice step: tables `pick` / `calm` / `wait`, the table byte `action`, the box test `dx` / `dz` / `w` / `h`); `main:func_80039D38` -> **`Camera_translate(disp)`** (r2, `tools/rename.py func`, six consumers; evidence: the body adds the same three-halfword displacement to the camera position `D_800A39C0` and to the target `D_800A39E0`, i.e. moves the whole camera rigidly; its one caller `game_800155A4.c:274` passes a scene vector; no Capcom name is attested, so Capcom style `Subsys_verb_noun`) (adds the three-halfword displacement `disp` to the camera's two triples). **One new type**: `CamPos` in `src/main/game_80037534.c` (the camera block at `D_800A39C0`: position `x`/`y`/`z`, the target triple `tx`/`ty`/`tz` 0x20 further; `D_800A39E0`, `D_800A39C4` .. `D_800A39E8` are its fields now). **Proposal, not applied**: `func_80108EC0` -> an `Actor_idle_choose` name when the owner of the tables (the kind 0x2A actor of stage 3) is known. (r2 review: the earlier `Camera_shift` proposal needed no second camera function; applied as `Camera_translate`.)

### The T9zv conversions (m7-card-t9zv r1, 2026-10-21; review fixes in m7-card-t9zw)

Six st05 functions (`func_8010B8B0`, `func_8010B9E4`, `func_8011070C`, `func_80102E3C`, `func_8010D5FC`, `func_8010FD68`) have a header comment each (the review fix added the two for `func_8010B8B0` and `func_8010B9E4`, the first two mode handlers of an object whose identity is not read) and role names for every parameter and local. Parameters: `obj` (the stage object) in `func_8010B8B0`, `func_8010B9E4`, `func_80102E3C` and `func_8010D5FC`; `func_8011070C(obj, scene, group)` (the object, the scene record, the counter group at +0x348); `func_8010D5FC`'s `temp_a1` is `animation`. **One rename**: `func_8010FD68` is `Stg_player_in_front_box` (`tools/rename.py func`, the nine st05 declarations moved with it; source: behaviour, it tells whether the player stands inside a box centred about `ahead` position units in front of the object along its heading, with half-width `margin`; the object's kind does not matter to the name). Its parameters are `obj`, `ahead` (the second argument; the `<< 4` only adapts the fixed-point scale of `func_80030058`, which the comment now says) and `margin`; its locals `offset` (the VECTOR), `offset_x` / `offset_z` (the two halfwords read from it), `dx`, `dz`, `lim`. The other five keep their names: what the stage objects are in the game is not known. Proposal only: `func_8010D5FC` ~ `Stg_obj_step_table` (it dispatches through `D_801310F4`).

### The m7-sweep63 conversions (r1, 2026-10-22): names kept

See [historical naming note 14](naming-log.md#historical-naming-note-14) in the naming log.

### The m7-sweep64 conversions (r1, 2026-10-22): names kept

See [historical naming note 15](naming-log.md#historical-naming-note-15) in the naming log.

### The T9zx conversions (m7-card-t9zx r1, 2026-10-22)

`st03:func_80100BF8` (FUNCTIONAL, with a functest) has a header comment and role names: the parameter `ctl` (the `TitleCtl`, whose state byte `ctl->state` the switch reads), `spawned` (the object `func_8001EAE8` returns for the table at `D_80116754`) and `val` (the saved first actor slot in state 4, otherwise the argument of `func_8001DA8C`; one local because the FUNCTIONAL form shares it). The function keeps its `func_` name: its states are chosen by flag queries whose meaning is not read (0 picks the next screen from the flags 6, 0x17, 1+2, 0x1A, 0xC, 0xE, 0xD, 4; 2 and 3 wait for 6, 0x604 or 0x1A; 4 and 5 save and free slot 0 of `D_800C4C6C`), so no honest name yet. Source of the structure: the asm and the functest rows (`docs/pc-card-t9.md`, "T9zx").

The five MATCHING functions of the task have a header comment each and keep their `func_` names: `func_80111F98` and `func_8010FE24` (a stage object's spawn setup: the copies of position, vector and angles, the matrix from the angles at a scale of 0x200, the first handler through a table; parameter `ObjHdr *arg0` because the table `D_801144E8` is called with it), `func_80112098` and `func_8010FF4C` (the same setup; `func_8010FF4C` picks the step and phase bytes from the kind byte f03), `func_80112240` (the three-state handler of an object that binds the player, the twin of `func_80111EBC`). No name is honest yet: what the objects are is not read from the routes. Parameter and local names (r2 review, `[sym]`): the stage object in all five is `obj` (`func_80111F98`, `func_80112098`, `func_8010FE24`, `func_8010FF4C`, `func_80112240`; `func_80111F98`'s byte view of it stays `r`), and `func_80112240`'s `temp_a0` is `state` (the object's state byte); types and order unchanged.

### The m7-swfix13 conversions (r1, 2026-10-22): names kept

See [historical naming note 16](naming-log.md#historical-naming-note-16) in the naming log.

### The m7-swfix14 conversions (r1, 2026-10-22): names kept

See [historical naming note 17](naming-log.md#historical-naming-note-17) in the naming log.

T9zy (m7-card-t9zy): `st03:func_8010263C` (MATCHING, 1,920 B) has a header comment and the local names `actor` (the one pointer local the original reloads per record: one local for all records, a local per record gets `v1` where the original has `a2`) and `look` (the target vector it hands to `Camera_move_start`: four words since the r3 review P1, the fourth set by `PS1_RESIDUE`); it keeps its `func_` name (the title controller's second scene handler; no honest name yet). `st03:func_8011006C` (MATCHING, 188 B, the stage object's per-frame step through the table `D_801171F0`) has its header comment and the parameter `obj`; `func_8011027C` (an empty table entry) is now `void (StgRec *)` for the table.

T9zy (m7-card-t9zy, r3 review P3): `main:Camera_move_start` (was `func_80039FFC`; MATCHING, 320 B, starts a camera move: the target vector, distance, goal yaw and pitch word into the camera block D_800A3958, the yaw taking the short way round) has a header comment and the parameters `target`, `dist`, `yaw`, `pitch`. Its source form is the camera block as `CAMW`/`CAMB` offsets, which keeps each store a separate lui (the per-symbol array form got the address hoisted). The name rests on behaviour (table below), renamed with `tools/rename.py` (the four steps; the functest file `src/pc/functest/func_80039FFC.c` is now `Camera_move_start.c`).

T9zy (m7-card-t9zy): `main:func_8002F884` (MATCHING, 164 B, the pool handler `func_8002F420` passes a record and an offset to) has a header comment (it adds the 2D offset `v` to the record's halfword pairs at +0x14/+0x18 and +0x2C/+0x30 and, shifted to 16.16, to the words at +0x1C/+0x24 and +0x34/+0x3C) and keeps the parameters `rec` and `v`; it keeps its `func_` name (no attested name, the record type is not yet known).

See [historical naming note 18](naming-log.md#historical-naming-note-18) in the naming log.

T9zy (m7-card-t9zy, r3 review P3): `main:Camera_start_player` (was `func_80039E50`, MATCHING since retry36d, `6468cc0b7`, with the functest `src/pc/functest/Camera_start_player.c`) has a header comment (the camera's start on the player) and the locals `cur` (the camera's current yaw, masked to 0xFFF) and `yaw` (the goal yaw: the player's turn plus half a turn). Retry36d matched it using the typed `CameraWork` record.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80039FFC` | `Camera_move_start` | func | behaviour: starts a camera move to a new aim: copies the 16-byte target vector to the camera block (+0x88), stores the distance (+0x3C), the goal yaw (masked, +0x40) and the pitch (+0x44), loads the move's defaults and lets the yaw take the short way round. MATCHING. Sibling of `Camera_translate` (0x80039D38) in the same file. Callers: `Moji_cmd_A5_aim_camera`, st03 `func_8010263C`, st08 `func_80102498` |
| `0x80055868` | `Moji_cmd_A5_aim_camera` | func | behaviour: the message-script command of opcode 0xA5 (an entry of the command table `D_8008A91C`, `MojiCmdFn`): reads the script's target, height, distance, turn and tilt and starts the camera aimed at it (`func_80039FAC`, or `Camera_move_start` when the scene flag `D_800C4C48` is set), then waits for the move and steps the script 0xB bytes. MATCHING |
| `0x80039E50` | `Camera_start_player` (was `func_80039E50`) | func | behaviour: starts the camera on the player: the target is the player's position lowered by 0x96, the goal yaw the player's turn plus half a turn (short way round as in `Camera_move_start`), distance 0x200, pitch 0x30. MATCHING since retry36d (`6468cc0b7`). |

### The m7-sweep65 conversions (r1, 2026-10-22): names kept

See [historical naming note 19](naming-log.md#historical-naming-note-19) in the naming log.

### The m7-sweep66 conversions (r3, 2026-10-22): names kept, locals renamed

See [historical naming note 20](naming-log.md#historical-naming-note-20) in the naming log.

Locals and parameters (no table row needed): the animation start `a` -> `obj` (the stage object, the `StgRec *` of the dispatch type, viewed as `StgAnim`), `c` -> `cur` (the current script entry, read for its duration), `d` -> `first` (the script's first entry, read for its frame index); in the four set-ups `off` -> `rect_off` (the byte offset 8 * entry into the rectangle table, reused for the entry's word once the corners are read: a matching form, said in a comment on the declaration). `x`, `y`, `w`, `h`, `entry`, `rec`, `extra`, `rect`, `pl` were role names already.

Globals and fields: none renamed. `D_800C1B61` (the title entry), `D_800B55FE`, `D_800C1B88/89/8A`, `D_800C356D` and `D_800989FC` have users in many functions that are not read (the title controller, the sound and the pad code) and keep their names; the function comments say what each holds as far as read. The `StgAnim` fields are renamed in the r4 follow-up (a separate `[sym]` commit, rows below): `f03` -> `script_id`, `fC` -> `entry_ticks`, `fD` -> `ticks_shown`, `f14` -> `prev_image`, `f18` -> `cur_image`, `f1C` -> `script`, `f20` -> `entry`; `f00` and `f08` keep their offset names (`f08` is the state byte of the object record, not read as an animation field).

### The m7-swfix15 conversions (naming pass in m7-swfix16, 2026-10-23): six proposed names taken

Twelve overlay functions converted from FUNCTIONAL to MATCHING by m7-swfix15 had their header comments (written when they became FUNCTIONAL, the codegen notes updated at the conversion). Six of them carried a **proposed** name that waited for the match; they are renamed now with `tools/rename.py` (the four steps of "Renaming a symbol": the symbols files, the C, `include/support.h` / `include/ovl/st05obj.h`, the functests `git mv`ed and their harness names in `functest.h`, `main.c`, `wraps.c`, `wraps.h` and `tools/pc/configure_pc.py`'s overlay-doubles list; `make check` byte-identical, `make pc-check` and the functests pass):

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8824` | `Support_roll_talk_step` (was `func_801D8824`) | func (support) | the row of m7-card-t9r above (measured: the "Talk to Roll" branch). MATCHING since m7-swfix15 |
| `0x801DB8F8` | `Support_data_talk_step` (was `func_801DB8F8`) | func (support) | the row of m7-card-t9s above (measured: the "Talk to Data" branch). MATCHING since m7-swfix15 |
| `0x801D8F68` | `Support_roll_change_weapon` (was `func_801D8F68`) | func (support) | the row of m7-card-t9v above (behaviour + menu text: sub-step 2 of `Support_roll_weapons_menu`, "Change Weapon"). MATCHING since m7-swfix15 |
| `0x801DAB58` | `Support_roll_enhance_weapon` (was `func_801DAB58`) | func (support) | the row of m7-card-t9v above (behaviour + menu text: sub-step 3 of `Support_roll_weapons_menu`, "Enhance Weapon"). MATCHING since m7-swfix15 |
| `0x801D99CC` | `Support_roll_enhance_choice` (was `func_801D99CC`) | func (support) | behaviour (m7-card-t9zd's paragraph above): step 5 of `Support_roll_enhance_weapon`, the column choice of "Enhance Weapon" (the pad moves the column, each move prices the part and starts its text; the confirm keys test the Zenny). MATCHING since m7-swfix15 |
| `0x801126CC` | `Stg_turn_shoot_substate` (was `func_801126CC`) | func (st05) | behaviour (m7-card-t9zd's paragraph above): sub-state 3 of the sub-record at +0x328 (an entry of `D_80131398`): turns a vector of the object toward the player's record (heading limit 0x20, pitch limit 0x10) and drops a shot object (kind 0x40 or 0x41, sound 0xE3). Which stage object it belongs to is not known; the name says only what it does. MATCHING since m7-swfix15. st19's `func_801126CC` is another function (same address, other overlay) and keeps its name |

The other six **keep their `func_` names**, because the code shows the steps but not which object or screen each belongs to: st05 `func_80118DE0` (the per-step driver of a stage object: the kind handler of `D_801318F4`, then its animation, collision and effect steps; which objects use the table is not read), st01 `func_8010049C` and st05 `func_80103B10` (state handlers of a title controller: the first waits for the player's record and the CD and hands over to the main loop, the second runs the Continue path; neither screen was identified), st05 `func_801008F4` (the draw-parameter set-up of the entry `D_800C1B61` selects, the twin of st07 `func_801000B0` and st1e `func_8010011C`: its name and locals come with the `Stg_entry_setup` family rename of mml-coder2's sweep67, so this pass leaves it as it is), st05 `func_8010301C` (a step of the intro sequence that walks the player by setting the pad word `D_800C0F96`) and support `func_801D81B0` (one step of the SUPPORT screen's state block, assumed to be entry 0 of `D_801DC174`; the assumption is not checked, so no name).

Locals and parameters (no type or order change; `make check` byte-identical): `func_80118DE0` `h` -> `obj`, `s` -> `sub` (the sub-block at +0x328), `r` -> `hit` (the collision flags `func_8004B414` returns), `a1` -> `anim` (the animation index +0xAC), `sp` -> `scratch` (the scratchpad halfwords at 0x128), `t` -> `val` (one local for three values, the halfword put at scratchpad 0x12C, the height and the ninth argument of `func_800341BC`: the match needs it shared); `func_8010049C` and `func_80103B10` `c` -> `ctl` (the `TitleCtl`); `Support_roll_change_weapon` and `Support_roll_enhance_weapon` `w` -> `scroll` (the pointer to the scroll word `D_801DC270`). The rest were already role names (`rec`, `pl`, `scene`, `step`, `sub`, `yaw`, `pitch`, `ang`, `moved`, `pad`, `price`, `off`, `entry`, `col`, `position`, `sel`, `cmd_b`). No global or field got a name: the tables and words these functions read (`D_801318F4`, `D_80131398`, `D_80138024`, `D_800C0F96`, `D_801DC270`, `D_801DC298`) have other users this pass did not read.

### The m7-sweep67 conversions (r1, 2026-10-23): family names taken, locals kept
Six functions converted by m7-sweep67 got their header comments and readable locals at conversion (`rect_off`, `x y w h`, `entry`, `rec`, `pl`, `first`, `script`, `ticks`, `color` and the stage object `obj`), and the three families they belong to were named in their own `[sym]` commits (rows above): `Stg_anim_start` (the st0b copy joined: eleven MATCHING copies), `Stg_anim_palette_step` (eight MATCHING copies; the palette step of `st17:func_801144B4` was the same code as `st0b:func_80116444`, and the asm of all 16 copies in 16 overlays is identical under masking) and `Stg_entry_setup` (21 MATCHING copies of the entry set-up; this reverses the sweep66 r3 decision to leave them unnamed: the reason given there, that the screen the entry stands for is not read, still holds and is stated in the row, but the behaviour of the skeleton is read and the family rule names same-behaviour copies together). `st1d:func_80111300` (a stage object's per-frame step: free on script 0xFF, else a colour by the player's heading) keeps its `func_` name: no honest name for what the object is. Globals (`D_800C1B61`, `D_800B55FE`, `D_800C1B62`, `D_8010AABB`, `D_8010AAA2`, `D_8010C47E`, `D_800B5321`) keep their names: many unread users. No struct field was named.

### The m7-sweep68 conversions of the farm's HIT0s (r1, 2026-10-23): three names, three functions
`st0b:func_80114FB4`, `st13:func_80107D40` and `st13:func_8010DA34` (the three score-0 candidates of the first farm run) became MATCHING in their own commits (`st13:func_80107D40` is FUNCTIONAL since m7-sweep68 r2: it keeps its `func_` name, `Stg_area_dispatch` is proposed) and were named in the `[sym]` commits that follow: `Stg_effect_fade_step`, `Stg_state_tint_step` (rows above). Their locals have role names (`fx`, `ticks level grey`; `area`; `obj ramp hold tint`); the forms the permuter needed stay and carry their measured alternatives in comments. Globals and fields keep their names: `f15E`, `f387`, `f0C`, `f09` are used by many functions that are not read.

### T9zz (m7-card-t9zz)

See [historical naming note 21](naming-log.md#historical-naming-note-21) in the naming log.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80105620` (st0c) | `Stg_player_in_front_box` | func | as st05's (T9zv): behaviour, the player stands inside a box centred `ahead` position units in front of the object along its heading, half-width `margin`. MATCHING; renamed in the t9zz review P3 (its ten callers' formlint findings resolved in the same commit) |
| `0x80039FAC` | `Camera_move_start_scene_hold` | func | behaviour: saves the scene bytes `D_800C4C49` / `D_800C4C48` in `D_80098674` / `D_80098670`, sets them to 0xFF and 1, then calls `Camera_move_start`. MATCHING; ~50 overlay callers (a scene state or stage object that aims the camera); renamed in the t9zz review P3 |
| `0x80039E18` | `Camera_move_end_scene_restore` | func | behaviour: writes the two saved bytes back, then `Camera_start_player`. MATCHING; renamed in the t9zz review P3 |
| `0x8010D400` (st03) | `Stg_face_near_obj_step` | func (proposed) | behaviour: a handler (entry 2 of the state-handler table `D_80117110`, also called by `func_80105178` at stage 5) whose states 0 and 1 copy the position of the near-object `rec->f0C` names to +0x354 and turn +0x56 toward it by `func_80031BEC`'s angle, state 0 first clearing +0xAC, setting the turn limit +0x64 = 0x20 and stepping on. FUNCTIONAL (`src/pc/functest/st03_func_8010D400.c`); the symbol stays `func_8010D400` until it matches |

At the merge into master (2026-10-23) `st0c:func_80100C18` kept m7-sweep67's conversion (`Stg_entry_setup`, the family's form); T9zz's duplicate conversion of it was dropped.

### The m7-swfix16 conversions (r1, 2026-10-23): two names, two proposed, eight kept

Twelve functions converted from FUNCTIONAL to MATCHING by m7-swfix16 (eight overlay functions, four in main) have header comments (written when they became FUNCTIONAL, the codegen notes updated at the conversion; `func_80051B40` got one at the conversion). Two main functions are **renamed** with `tools/rename.py` (the symbols file, the C, the functests with their file names, the harness names in `functest.h`, `main.c`, `wraps.c`, `wraps.h` and `tools/pc/configure_pc.py`):

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80051B40` | `Hit_queues_reset` (was `func_80051B40`) | func | behaviour: points the two queue cursors at the start of their buffers, the hit-test queue `D_80098894` at `D_800BC058` and the target queue `D_80098898` at `D_800BC360`; the two functions after it in `game_800485E4.c` append to the queues and the third runs the tests and resets the target cursor the same way. Called once from `game_8001F23C.c`. MATCHING since m7-swfix16 |
| `0x8003777C` | `Stage_idx_damage` (was `func_8003777C`) | func | behaviour: takes `damage >> shift` (the top 4 bits of the record's halfword +6) off the hit points (its low 12 bits) of IDX record `rec_no`; at none left the record goes to `func_80037818` or `func_80037C50` by the sign of the word its node points to, else the new hit points are stored. MATCHING since m7-swfix16 |

Two more get a **proposed** name and keep `func_` for now, because a rename reaches code this task does not own: `tools/rename.py --dry-run` lists the files.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8003AC9C` | `Stage_idx_swap_node` | func (proposed) | behaviour: stores in the node word (+8) of IDX record `slot` (`IdxRecord` at `STAGE_IDX`) the node address the HED lookup `func_8003AC24` pairs with `key` (0 when absent) and returns the word it replaced. MATCHING since m7-swfix16. Not renamed: its callers are in about forty functions of other overlays (st04, st05, st06, st08, st0a, st0c, st0e, st10, st11, st1a, ...; 28 files), several of them m2c-style code that `tools/formlint.py --range` then reports (PLAIN MATCHES and uncommented NEEDED sites) |
| `0x8002D22C` | `Model_table_entry` | func | behaviour: the address of a 12-byte entry of a model's packed table (the model's word table at +0x70, a 0x14-byte row, the row's word at +0x18, the entry). MATCHING since m7-swfix16; renamed in m7-swfix17 with its sibling `Model_table_entry_set` (was `func_8002D27C`, the store into the same entry) through `tools/rename.py`, the st03 call site included (allowed for this rename). Its parameters are `model` and `index`, as in the sibling |

The eight overlay functions **keep their `func_` names**, because the code shows the steps but not which stage object or screen each belongs to: st00 `func_80111718` (a kind switch that marks an object's flag bytes), st00 `func_80116ED4` (an effect spawner, every fourth call), st00 `func_8010038C` (a stage's start: the rectangle of `STAGE_RECT_TABLE` into the scratchpad and the player's set-up), st00 `func_801010C4` (a title-controller step), st00 `func_80102FC0` and st00 `func_80106B10` (state handlers of stage objects), st05 `func_80122C54` (a state handler of an st05 object) and st05 `func_8011DA0C` (the damage step of the object `func_8011AFA0` steps).

Locals and parameters (no type or order change; `make check` byte-identical): `func_80111718` `b` -> `bytes`, `w` -> `words` (the byte and word views of the record); `func_80116ED4` `a` -> `src` (the spawning object), `e` -> `fx` (the new effect); `func_8010038C` `o` -> `rect` (the rectangle's offset in the table, then its word); `func_801010C4` `c` -> `ctl` (the `TitleCtl`, as in st01's and st05's title-controller steps); `func_80102FC0` `arg0` -> `obj`, `s` -> `grp` (the group at +0x328), `h` -> `desc_val` (byte +0xC of the descriptor row, stored at group +0x34), in the function and its `MOVE_GROUND` macro; `func_8002D22C` `arg0` -> `model`, `arg1` -> `index`. The other functions already had role names (`obj`, `sub`, `pl`, `grp`, `next`, `sum`, `dmg`, `slot`, `key`, `rec_no`, `damage`, `hp_word`, `left`). `func_8011DA0C`'s file-local views are `StgDmgRows`, `StgHitRow` and `StgDmgSub` (with `HIT_DAMAGE_MASK`).

### The m7-sweep69 conversions (2026-10-23)
Each function converted by m7-sweep69 has its header comment and role names for its locals from the conversion commit; the rename follows in a `[sym]` commit of its own (rows below). Globals and fields keep their names (many unread users).

| Address | Name | Kind | Source |
|---|---|---|---|
| `st08 0x80111E3C` | `Stg_tile_anim_step` | func | behaviour: state 2 of the st08 object's state table `D_80118508` (the neighbour of `func_80111D60`, the set-up that zeroes the two slots' bytes): for each of the two slots (frame index at +0x14+i, tick counter at +0x16+i) counts the ticks down and at zero takes the next (frame, ticks) pair of the slot's table `D_80118484[i]` (a frame of 0xFF wraps to the first pair), then rewrites the slot's four texture corners through `func_8002DC84` / `func_8002DD1C` / `func_8002DE04`: the frame's column (frame & 3) times 64 and row (frame >> 2) times 48 are added to the base corners `D_801184F8` / `D_80118500` (rows of four, per slot). What the object is on screen is not read; the name says what the code does. MATCHING (m7-sweep69). The tables are read as `StgFramePair D_80118484[][29]` (a plain `u8` array makes cc1 hoist the address, 14 to 21 differing lines) |
| `st1a 0x80100768` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 04](naming-log.md#m7-solsw91-row-04). |
| `st09 0x80100398` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 05](naming-log.md#m7-solsw91-row-05). |
| `st14 0x801044F8` | `func_801044F8` (kept) | func | a per-frame step of an st14 object with a state table `D_801159C8` (byte +0x08): at +0x03 == 0xFF it calls `func_80104B38` and `func_80031A4C` and stops; else it runs the state handler and, unless scene flag 0x7B0 is set, sets the colour word at +0x40 (0x2404040 or 0x808080) from a three-point projection test (the player's `D_800B51C4`, an edge point, the object's position). What the object is is not shown by the code (a door is a guess), so no `Subsys_verb_noun`. MATCHING (uses `gte_ctc2_rt` / `gte_ctc2_tr`) |
| `st10 0x80100354` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 06](naming-log.md#m7-solsw91-row-06). |
| `st13 0x80105F14` | `func_80105F14` (kept) | func | a per-frame step of an st13 object the player can open or enter (state byte +0x0A: 0 waits for the player's heading to lie in a window around the halfword at +0x32 and for the player to be bound to the object (f184), then goes to 1 with a sound request; 1 starts the use animation when the message-window word `D_80098A58` is non-negative with a zero low byte and `func_80042238(player)` holds, else clears the player's bit 6 of +0xBD and goes back to 0); the code does not show what the object is (a door is a guess), so no `Subsys_verb_noun`. MATCHING (found by the permuter: the x word `fix_x` computed before the heading copy) |
| `st05 0x801008F4` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 07](naming-log.md#m7-solsw91-row-07). |
| `st03 0x80100524` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 08](naming-log.md#m7-solsw91-row-08). |
| `st00 0x8010038C` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 09](naming-log.md#m7-solsw91-row-09). |

### The T9zz3 conversion (m7-card-t9zz3 r1, 2026-10-23): name kept

`st02:func_80101CC0` (MATCHING) has a header comment and role names (`hdl` -> `scn`, the scene record whose step byte the switch reads). **It is not renamed**: it is the stage-2 copy of the stage-start scene step handler (the same shape as `st0c:func_801019A8` and `st0b:func_80118D40`, which kept their names for the reason in their row: the stage's table handlers and the stage's fixed camera values are not read), and the stage's own data (`D_8010A5E0..D_8010A5F4`, `D_801074B4`, `D_801074BC`) is a set of mode bytes and camera tables whose meaning the code does not show. The globals it shares with the siblings keep `D_`; `D_80098A72` is the flag the three share (read, never written here).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st02 0x80101CC0` | same | func | kept: the stage-2 start scene's step handler, the family of `st0c 0x801019A8` |

### The m7-swfix17 conversions (r1, 2026-10-23): seven names, two proposed, two kept

Twelve functions became MATCHING in m7-swfix17: main's ten `[]`-extern FUNCTIONALs, LOGO's `func_800110EC` (was INCLUDE_ASM) and, as item 3, the renamed pair `Model_table_entry` / `Model_table_entry_set` (see the m7-swfix16 table above). All have header comments. The ten got theirs when they became FUNCTIONAL; the codegen notes were updated at the conversion, and `func_800397E8`, `func_8003697C`, `func_80033EBC`, `func_80015428` and `func_8003A480` got new ones. Seven are **renamed** with `tools/rename.py`, which updates the symbols file, the C, and the functests with their file names and harness names:

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8003A218` | `Camera_yaw_distance` (was `func_8003A218`) | func | behaviour: the shorter angular distance, on a circle of 0x1000, between a yaw and the camera's own yaw `D_800A3968`; the scene camera's step `func_80038894` calls it with the player's yaw turned round. MATCHING since m7-swfix17 |
| `0x8003A154` | `Camera_yaw_limit` (was `func_8003A154`) | func | behaviour: limits a yaw to the camera's yaw: the shorter way round picks the side, `step` is the largest step from the current yaw and `margin` the margin kept beyond it; the same caller. MATCHING since m7-swfix17 |
| `0x800397E8` | `Camera_distances_reset` (was `func_800397E8`) | func | behaviour: puts the camera block's distances back to their defaults (`D_800A396C` 0x30, the follow distance `D_80097D2C` and `D_800A3964` 0x200, the byte `D_800A3962` -1) and clears the player's byte `D_800B55FD`. Its only caller is `func_80038648`. MATCHING since m7-swfix17 |
| `0x8003A480` | `Light_reset_defaults` (was `func_8003A480`) | func | behaviour: loads the default scene lighting that `func_8003A538` hands to the GTE: the light matrix `D_80098870`, the colour matrix bytes `D_80098858` (0xA0 and 0x60 greys) and the back colour words `D_80098900`. MATCHING since m7-swfix17 |
| `0x80033EBC` | `Nearobj_state_clear` (was `func_80033EBC`) | func | behaviour: clears the near-object state: the record count `D_800988E0`, the slot mask `D_80098798` (0xFF: every slot free), the ids of the four entries of the list `D_8009A300`, its count `D_80098560` and the two words after it (`include/nearobj.h`). MATCHING since m7-swfix17 |
| `0x80036C50` | `Nearobj_list_add` (was `func_80036C50`) | func | behaviour: adds an id and an object address to the first free entry of the four-entry near-object list `D_8009A300` (byte +6 the id, word +0x10 the address, flag byte +0xF toggled) and raises its count `D_80098560`; does nothing if the id is listed already or the count is 4 or more. MATCHING since m7-mainrule1 (was FUNCTIONAL, devicelint D4): the flag value 1 is the named local `set` declared where the search starts (named const local, user 2026-11-01). Name: the `Nearobj_` family of `Nearobj_state_clear`, which clears this list |
| `0x8004B1E0` | `Map_cells_around_point` (was `func_8004B1E0`) | func | behaviour: lists the collision-grid cells under the four corners of the square around a point (each axis 0x7E00 or 0x8200 from the grid step by bit 8 of the coordinate) into the halfword list at scratchpad 0x118: a cell is listed when its tile (`Map_tile_by_index`) is nonzero or the parameter `list_empty` is set, unless a listed cell has the same positive tile; a corner outside the grid ends the scan; returns the count. MATCHING since m7-mainrule1 (was FUNCTIONAL: if/else per axis, `break` at the grid edge). Name: the `Map_` family of `Map_tile_by_index` / `Map_cell_index`, whose cells it lists |
| `0x8001389C` | `Title_menu_step` (was `func_8001389C`) | func | behaviour: the title menu object: waits for the fade, then moves the cursor (signed byte +0xC, four entries) with Up and Down, draws the tab strip `func_8001456C` at the cursor, steps the byte `Game_work+0x5B` with Left and Right, and acts on a confirm press (entries 1 and 2 switch it to kinds 5 and 6; kind 5 is the Continue object, `func_80013CA0`). MATCHING since m7-swfix17 |
| LOGO `0x800110EC` | `Logo_strip_get` (was `func_800110EC`) | func | behaviour: the counterpart of `Logo_strip_release`: returns 0 while `Logo_strip_ready[Logo_strip_read_idx]` is clear, else 1 with the strip buffer's start (`LOGO_STRIP_BUF` + 0x8000 per buffer) and its data (start + 32 x the halfword at +6), which the movie player decodes. MATCHING since m7-swfix17 (the literal-address form) |

Two more get a **proposed** name and keep `func_`: `tools/rename.py` reaches `src/ovl/st03/`, which this task may touch only for item 3's site, and about forty files of other overlays.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80039820` | `Camera_reset_to_player` | func (proposed) | behaviour: puts the camera back behind the player: `Camera_distances_reset`, the height offset `D_800A39B4` 0x96, the player's position as the camera's position and target, and the camera yaw = the player's yaw + 0x800. MATCHING since m7-swfix17. Not renamed: the rename was run and reached st03 (`text.c`, `text_801048E0.c`) and 40 overlay files, so it was reverted with `tools/rename.py` in reverse |
| `0x8003697C` | `Fog_first_setup` | func (proposed) | behaviour: the first fog set-up: the scratchpad's shift byte (0x74) 0, the two depth limits (0x06, 0x76) 0xE00, and `SetFogNear` at the stored distance `D_800BC81C` with the screen distance 0x180. MATCHING since m7-swfix17. Not renamed: its callers include st03 (`text_801048E0.c`) and about thirty other overlay files |

Two **keep their `func_` names**, because the code shows the steps but not which screen each serves: `func_800135DC` and `func_80015428` (the scene-start object and its sub-state machine: the kinds they dispatch to are known, the screen is not).

Locals and parameters (no type or order change; `make check` byte-identical): `Camera_yaw_limit` `arg0` -> `yaw`, `arg1` -> `margin`, `arg2` -> `step`, `a` -> `want` (the masked yaw), `c` -> `cam` (the masked camera yaw), `v` -> `out` (the candidate result), `t` -> `want_low` (`want - 0x1000`), with `down`, `up` and `limit` kept; `Camera_yaw_distance` `arg0` -> `yaw`, `a` -> `want`, `c` -> `cam`; `Title_menu_step` `arg0` -> `obj`, `v` -> `opt` (the signed option byte `Game_work+0x5B`), `a0` -> `sound` (the id handed to the sound request `func_8001A008`); `func_800135DC` `arg0` -> `obj`; `func_80015428` `arg0` -> `obj`, `p` -> `rec` (the pool record `func_80031418` hands out); `Logo_strip_get` takes `strip` and `header`, as the caller's locals are named. The header comments of `Camera_yaw_limit` and `Camera_yaw_distance` were rewritten to use the new names. The renamed byte-view lines of `Title_menu_step`, `func_800135DC` (21) and `func_80015428` (16) got `/* PS1-layout */` tags (extentlint sees a renamed line as a new one).

`st17 func_80118BB4` (the farm's near-miss, m7-farmhits3; MATCHING) got its comment and readable names: `arg0` -> `player` (a `PL_WORK *`, so the two stores are `f168`/`f169`; the two callers cast `D_800B51B0`), `vp` -> `voice` (the `StgVoicePair` view at `D_80122B78`: two script addresses, the entry now and before, the position), `c` -> `next` (the entry after the position). **Not renamed**: what the two scripts drive (the callers `func_80118340`/`func_801184CC` set them through `func_80118B44`/`func_80118B7C`; nothing reads the player's bytes 0x168/0x169 here). The first script's position stays the separate global `D_80122B82` (the original reads it through its own symbol, not through the struct; the plain struct read does not match).

`st0b func_8010C264` (the farm's near-miss, m7-farmhits3; MATCHING) got its comment and typed parameters: `arg0` -> `obj` (`StgRec *`), `arg1` -> `sub` (`StgChase *`, the group at +0x308 whose flags are at +0x14; the typedef moved above the function, the caller `func_8010C1EC` casts), `yaw` is the heading offset of each of the two spawned effects (-0x100, +0x100). **Not renamed**: the object is unknown (its caller `func_8010C1EC` is a handler of the table `D_8011B410` and the other continuation `func_8010C3B0` is asm). The farm's candidate wrapped the cases in `do { } while (0)`: that imitated a strength-reduced induction variable; with the offset written `i * 0x200 - 0x100` in the loop the plain switch matches.

`st0b func_80114360` (the farm's near-miss, m7-farmhits3; MATCHING) got its comment and readable names: `arg0` -> `fx` (`StgFx`), `sp0` / `sp8` -> `lut_a` / `lut_b` (the 3-byte tables `D_801002AC` / `D_801002B0` copied to the stack and indexed by `fx->f0C` in variant 3). **Not renamed**: it sets up an effect record of unknown kind (variants 0..4 of `f3`, handler index `f08` for the table `D_8011BCBC` that `func_80114324` dispatches). The farm's candidate stored `f14` first and held the colour switch in a local; the plain order (the `f14` store after the others, the switch on the read) matches, and only the `f3` re-read and the `f14` order need comments.

| `st13 0x80108530` | `func_80108530` (kept) | func | the same per-frame step as `st14 0x801044F8` (row above; identical asm under masking of the relocations: also `st09 0x80119A5C`, `st0e 0x8010CE08`, `st1a 0x80125840`, still `INCLUDE_ASM`), on the state table `D_80117C94` and the callee `func_80108B70`. MATCHING (m7-sweep70), the C of the st14 copy |
| `st0e 0x80107BB4` | `func_80107BB4` (kept) | func | an actor slot's per-frame wrapper: copies the position (8 bytes at +0x14) and the words +0x1C..+0x28 to +0x2C..+0x40 (the second copy of the motion block), runs the handler `D_801104B0[f03]` and clears the word +0xD4. MATCHING (m7-sweep70 r2: the position copy plus one `StgQuad` copy of the four words, plain stores) |
| `st0e 0x80107C94` | `func_80107C94` (kept) | func | the set-up of the hurtable stage object that `func_80107DE0` steps: position copy to +0xAC, x/z angles, speeds and +0x64/+0x70 cleared, flags bits 1 and 2 set, registered in the stage bank, unit-scale matrix at +0x8C, light 0x808080, state 1, hit points 1, hit word cleared; the heading (+0x56) zero or not picks one of two requests. MATCHING (m7-sweep71: plain stores; the sub-record pointer `sub` for the final clear is needed for the schedule) |
| `st09 0x80119074` | `func_80119074` (kept) | func | the per-frame step of an st09 object with a state table `D_8011E5CC` (byte +0x08), the shape of `st14 0x801044F8` (row above) with its own edge point (0x100, 0, 0) and turn angle (`f0C * 0x400 + f03 * 0x800 + 0x800`) and the callee `func_801196C0`; sets the colour word +0x40 (0x2404040 or 0x808080) from the three-point projection test. MATCHING (m7-sweep71), the st13 port with two changes; the two locals `turn` and `ang` keep the sum from being reassociated |
| `st09 0x80118308` | `func_80118308` (kept) | func | the per-frame step of an st09 stage object with a state table `D_8011E4C0` (byte +0x08), the sibling of `st09 0x80119074` (row above): after the handler, kind (+0x0D) 0xA clears flag bit 1 and stores the word +0x30 as the node of the stage entry the word +0x44 names, scene flag 0x606 with kind 0x17 clears flag bit 1; unless scene flag 0x7B0 it sets the colour word +0x40 (0x2404040 or 0x808080) from the same three-point projection test. MATCHING (m7-farmhits18), the `func_80119074` form (`gte_ctc2_rt/tr`); the two rereads are NEEDED (formlint figures in the C); its st00 twin `func_8011216C` has the same form (row below) |
| `st00 0x8011216C` | `func_8011216C` (kept) | func | the per-frame step of an st00 stage object with a state table `D_8011C928` (byte +0x08), the twin of `st09 0x80118308` (row above), same body: kind (+0x0D) 0xA clears flag bit 1 and stores the word +0x30 as the node of the stage entry the word +0x44 names, scene flag 0x606 with kind 0x17 clears flag bit 1; unless scene flag 0x7B0 it sets the colour word +0x40 (0x2404040 or 0x808080) from the three-point projection test. MATCHING (m7-farmhits19, was FUNCTIONAL with the functest `st00_func_8011216C` kept), the `func_80118308` form; the two rereads are NEEDED (formlint figures in the C); locals named `obj`, `edge`, `view_a..c`, `scr_a..c`, `rot` |
| `st09 0x801196C0`, `st13 0x80108B70`, `st14 0x80104B38`, `st1d 0x801113A4` | `func_...` (kept), proposed `Stg_spawn_pass` | func | proposed, behaviour: the stage spawn pass (`include/ovl/stgspawnpass.h`; the same asm in st13, st14 and st1d; st09's differs in the objects it makes: class 0x21, `f03` the object index k, `f0C` the whole kind byte of the row, the offset table read at `4 * f03 + 8 * (s8)f0C`, and its running count is in `fp`): the stage table (`D_8011E55C` etc.) entry for (`Game_stage`, entry byte) names a list of 16-byte spawn rows; for each scratchpad tile-window cell (`TILEWIN_*`) with a tile index > 0 and each row whose key matches the tile node, two objects (class 0x2F; st1d: 0x34; st09: 0x21) are made at the tile position plus the row's offsets and the turn's offset pair; `D_800C1B8E` is bumped once per row. FUNCTIONAL, one C body in three units and st09's own C (`src/pc/functest/stg_spawn_pass.c`, m7-sweep72, st09 corrected in m7-sweep73); the family copies st0e `func_8010D448`, st1a `func_80125E80` are coder3's |
| `st10 0x801006FC` | `func_801006FC` (kept) | func | the screen dispatch of the title-style family (`st03 0x8010089C`): scene flag 0x1FF clear runs `D_8010FA44[stage]` on the title controller `D_800989F8`; set runs `D_8010FA04[sub-stage][stage]`. MATCHING (m7-sweep70) |
| `st1a 0x8012BB54` | `func_8012BB54` (kept) | func | a state step that waits on scene flag 0x35: with the flag clear `func_8012C1C0` (given a copy of the 4 rodata bytes `D_801006E4`) decides; a nonzero answer sets scene flag 0x604; then bit 1 of the halfword `D_800C1C8A` is set and the state byte +8 becomes 1 (flag set: straight to that). MATCHING (m7-sweep70) |
| `st1a 0x8012AD08` | `func_8012AD08` (kept) | func | the per-frame step of a particle emitter: the tick counter (+0x0B) counts to 8, then one particle (class 1, kind 0x21) is made at the emitter's position with random 0..15 offsets on x and z, a heading mirrored about 0x40 plus a random 0..14, a random byte at +0x22 and the emitter as owner (+0x2C); the particle step `func_8012ABE0` runs once per pending step (+0x26), which is cleared, and the counter restarts at a random 0..3. FUNCTIONAL (m7-farmhits20 r2: the permuter's `heading` form kept the f14 store after the position stores, and with it moved up the match is lost; the old wrapper is back); locals `fx`, `i`, `jitter`, `base`, `zjitter`, parameter `emitter` |
| `st1a 0x8012C1C0` | `func_8012C1C0`, proposed `Stg_player_in_box` | func | proposed, behaviour: whether the player's cell (`D_800B51C4` x, `D_800B51C8` z, each halfword >> 9) lies in the box of a 4-byte blob: the cell minus the signed low corner (`b[0]` x, `b[1]` z), as 16 bits, is below the extent (`b[2]`, `b[3]`); z only when x passes; 1 or 0; `arg0` unused. FUNCTIONAL (`src/pc/functest/st1a_func_8012C1C0.c`, m7-sweep72): 15 differing lines on register choices |

### The T9zz4 conversions (m7-card-t9zz4 r1, 2026-10-23)

`st05:func_80119EE8` and `func_8011A094` (both MATCHING) are entries 1 and 2 of the stage object's phase table `D_80131900` (entry 0 is `func_80119E3C`, entry 3 `func_8011A194`; `func_80119188` indexes it with the object's phase byte +9). The names say only that and nothing about what the object is (the code shows a flag-driven countdown and a facing test, not which enemy or prop), so the family stays small and honest: **`Stg_obj_phase1_step`** and **`Stg_obj_phase2_step`**; the other two entries keep their `func_` names (not converted in this task; a later pass can join them as `Stg_obj_phase0_step` / `Stg_obj_phase3_step`). Locals and parameters: `arg0`/`arg1` -> `rec` and `s` (the record and the flag halfword of the sub-block, as in the table's other handlers), `temp_s2` -> `r` (the work block's result), `pl` the player record.

| Address | Old name | New name | Kind | Source |
|---|---|---|---|---|
| `st05 0x80119EE8` | `func_80119EE8` | `Stg_obj_phase1_step` | func | code: entry 1 of `D_80131900` |
| `st05 0x8011A094` | `func_8011A094` | `Stg_obj_phase2_step` | func | code: entry 2 of `D_80131900` |


### The m7-lane4a conversions (r1, 2026-10-23): one name, two proposed, five kept

Eight main functions went from `INCLUDE_ASM` to MATCHING (`game_80037534.c`: three; `game_8002D004.c`: five), each with a header comment.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8003ACF4` | `Stage_idx_set_node` (was `func_8003ACF4`) | func | behaviour: stores `node` in the node word (+8) of IDX record `rec` (`IdxRecord` at `STAGE_IDX`), the setter beside `Stage_idx_swap_node` (`func_8003AC9C`, proposed); nothing but its own definition mentions it, so the rename reaches no other file |
| `0x8003786C` | `Stage_idx_clear_count` | func (proposed) | behaviour: clears the halfword at +6 of IDX record `rec`; kept `func_` because the callers are in `src/ovl/st0c` and `st19` (`tools/rename.py --dry-run` lists them) |
| `0x80037C14` | `Stage_idx_hit_points` | func (proposed) | behaviour: the low 12 bits of that halfword, or -1 past 0x8000 records; kept `func_` because the callers are in `src/ovl/st06` |

Kept `func_`: `func_8002F998` (adds a 2D offset to a pool record: which pool is not known), `func_8002D4B8` (the 0x20-byte twin of `func_8002D464`, whose own name is not settled), `func_8002DD68` and `func_8002DD1C` (byte-aligned row copies: a name would only restate the copy), `func_8002D2DC` (the packed-table lookup beside `func_8002D22C`, which is mml-coder5's).

### The m7-lane4b conversions (r1, 2026-10-23): names kept

Eight functions converted to C by m7-lane4b got their comments and readable parameters and locals ("The naming pass" above). **None is renamed**: each is either a helper whose subsystem the code does not settle
or has overlay callers that `tools/rename.py` would have to move together with their declarations, and the one-line behaviour is in each comment.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x800303CC` | same | func | kept: the squared horizontal distance of two halfword points (`func_80030374` without the square root, itself unnamed); the callers are in `src/ovl/st0b` |
| `0x8002DDA0` | same | func | kept: copies words 1..3 of a 16-byte table row to a byte-aligned destination (`func_8002DD68`'s twin); which table is not read |
| `0x8002FA38` | same | func | kept: the entry lookup behind `func_8002F9C4` / `func_8002F9EC` / `func_8002FA10` (count word, then 16-byte `EntryRec` entries matched on class, byte +1 and an optional key); MATCHING since m7-retry19c r1; what the tables hold is not identified, so no name |
| `0x8002D320` | same | func | kept: offsets words 0 and 1 of each 12-byte entry of a target record's two lists (table of 0x14-byte records at model+0x70, counts in the target's word +0x14) by a source record's plus a delta; MATCHING since m7-retry19c r1; the records' meaning (vertex lists of an animation frame?) is not proven, so no name |
| `0x8002F928` | same | func | kept: adds a 2D offset to one of two halfword pairs of a pool record; which pool is not known (as `func_8002F998`) |
| `0x80030604` | same | func | kept: `func_80030628` with the angle from the halfword at +0x56 of the actor record; that function keeps its name for the same reason |
| `0x8003B2D4` | same | func | kept: the 2-bit stage choice read by stage and record (`func_8003B360` / `func_8003B420` read the same bitmap `D_800BD3B8`); the choice's meaning is not read |
| `0x80048D08` | same | func | kept: the value of a walk-map cell at a position; the table at `STAGE_RECT_TABLE` serves the overlays' draw set-up as well, its purpose is not settled; callers in `src/ovl/st0e` |
| `0x8005A598`, `0x80056778` | same | func | kept: `MojiSlot` command handlers; the command bytes they answer to are not identified |
| `st06 0x8010051C` | `Stg_entry_setup` | func | behaviour: selected entry sets the scratchpad rectangle/width/height, map word, clear-area and extra-table word; starts its spawn list/block/record and controller reset. Existing addresses and names retained. st1e is FUNCTIONAL and its body is protected by the brief. Prior evidence: [row 10](naming-log.md#m7-solsw91-row-10). |
| `st06 0x8010130C` | `func_8010130C` (kept) | func | the title record's first-scene handler (states f05 0 and 1: the request lists reset and the animation set started, then the player placed at the saved position (0, -1, -0x8C) with heading 0x800): which scene of the title it is is not read. It takes the record in `a0` (its one caller `func_801012CC` now passes it). MATCHING (m7-sweep73) |
| `st06 0x8011320C`, `st06 0x8010ECE8` | `func_8011320C`, `func_8010ECE8` (kept) | func | per-frame step of a record: saves pos/fix/rot as pos2/fix2/rot2, calls the handler `f03` picks from the overlay's table (`D_80125404`, `D_801251F0`), starts the animation `fAC` names or steps it, `func_8002C8CC` with the radius 0x50 / 0x30 when `f00` has bit 2. The two copies differ only in the table and the radius; no honest name for which objects use them. MATCHING (m7-sweep73) |
| `st13 0x80105088` | `func_80105088` (kept) | func | the per-frame watch of a stage record (the same code as `st00:func_80111810`; types `StgWatch`, `STG_EDGE` in `include/ovl/stgwatch.h`): entries of the record's list whose key is the record's set flags from the pad's edges, the others, when the player is in their box, call the object handlers or set flags. FUNCTIONAL (m7-sweep73) |
| `st1d 0x801109A4` | `func_801109A4` (kept) | func | the third copy of the per-frame watch of a stage record (row above: `st00:func_80111810`, `st13:func_80105088`; FUNCTIONAL, its test is the st00 test's third unit): proposed name with the family when it matches |
| `st09 0x801179AC` | `func_801179AC` (kept) | func | the fourth copy of the per-frame watch of a stage record (rows above: `st00:func_80111810`, `st13:func_80105088`, `st1d:func_801109A4`; FUNCTIONAL, its test is the st00 test's fourth unit): proposed name with the family when it matches |
| `st0e 0x8010918C` | `func_8010918C` (kept) | func | the per-frame watch of a stage record (FUNCTIONAL; the same asm as `st00:func_80111810`, 1,216 B, data 0x11814 below st00's; the `st00_func_80111810` test's fifth unit): proposed name `Stg_watch_update` with the family when it matches |
| `st09 0x80104430` | `func_80104430` (kept) | func | a bouncing-object state handler of an actor slot whose group sits at +0x328 (MATCHING since m7-stagebig1; the same asm as `st00:func_8010324C`, 776 B, no unit-specific symbol; the `st00_func_8010324C` test runs it as a unit) |
| `st14 0x80106E00` | `func_80106E00` (kept) | func | the same handler (MATCHING since m7-stagebig1, a unit of the same test) |
| `st1a 0x80108318` | `func_80108318` (kept) | func | the same handler (MATCHING since m7-stagebig1, a unit of the same test) |
| `st1d 0x80106560` | `func_80106560` (kept) | func | the same handler (MATCHING since m7-stagebig1, a unit of the same test) |
| `st14 0x801012CC` | `func_801012CC` (kept) | func | the per-frame watch of a stage record (FUNCTIONAL; same asm, data 0xC28C below st00's; the test's sixth unit): proposed name `Stg_watch_update` |
| `st1a 0x80124158` | `func_80124158` (kept) | func | the per-frame watch of a stage record (FUNCTIONAL; same asm, data 0x17270 *above* st00's; the test's seventh unit): proposed name `Stg_watch_update` |
| `st09 0x8011A09C` | `func_8011A09C` (kept) | func | the stage spawn pass of st09 (the same asm as `st13:func_80108B70`, class 0x2F objects; st09's other pass `func_801196C0` makes class 0x21 ones; FUNCTIONAL, its test is the stg_spawn_pass test's fifth unit): proposed name `Stg_spawn_pass` with the family when it matches |
| `st0e 0x8010D448` | `func_8010D448` (kept) | func | the stage spawn pass of st0e (the same asm as `st13:func_80108B70` under masking, class 0x2F objects, tables `D_801109D4` / `D_80110B14`; FUNCTIONAL, the `stg_spawn_pass` test's sixth unit): proposed name `Stg_spawn_pass` with the family when it matches |
| `st1a 0x80125E80` | `func_80125E80` (kept) | func | the stage spawn pass of st1a (the same asm as `st13:func_80108B70` under masking, class 0x2F objects, tables `D_80133458` / `D_80133598`; FUNCTIONAL, the `stg_spawn_pass` test's seventh unit): proposed name `Stg_spawn_pass` with the family when it matches |
| `st13 0x80108090` | `func_80108090` (kept) | func | the spawn-row walker (FUNCTIONAL; the same asm as `st0e 0x8010C968` and `st14 0x80104058`, a functest of its own, `src/pc/functest/st13_func_80108090.c`): for each 0x14-byte row of the list the caller's table gives, a row of the kind 0x20, 0x60 or 0xE0 makes an object from the pool of `func_80031418`, `func_80031518` or `func_80031734` and copies the row's bytes and halfwords into it; a 0x35 row (0x20) and a 0x2A row (0x60) are skipped when a scene flag of the stage record's words +0x2C..+0x34 is set. Proposed name `Stg_row_spawn_walk` (the C body's name in `include/ovl/stgrowspawn.h`); the functions keep `func_` names while FUNCTIONAL |
| `st1d 0x8011174C`, `st1d 0x80111830`, `st1d 0x801108AC`, `st1d 0x801118E0`, `st1d 0x80111AF0`, `st1d 0x80111D78` | same (kept) | func | the stage object of the st1d overlay (the object `func_801108AC` sets up and its ticks and spawn pass; stage 29): set-up (class 1, the start word from `D_80114F30` by stage and entry point, the spawn list ended, the scenario flag cleared for stages 0/9/14/19/20/26/29), first tick (state 7, flag 0x66-0x68 by entry point), step (free, or the `D_80115000` handler and a colour word from the heading), idle tick (flags 0x616-0x618, the release of the player), the tick of a tile-spawned object and its spawn pass (class 0x35, two row groups; `func_80111D78` and `func_80111AF0` FUNCTIONAL with their tests); kept `func_`: what the object is in the game is not read. Locals and parameters are named (`obj`, `flag`, `start`, `cnt`, `off`) |

### The m7-farmhits5 conversions (r1, 2026-10-24): names kept

58 stage-overlay functions converted from the farm's HIT0 rows got their comments and readable parameters and locals ("The naming pass" above), one `[sym]` commit per unit.
**None is renamed**: nearly all are per-frame steps, fades or state handlers of objects whose kind the code does not show, or controller phases of title-style screens whose
purpose is not settled; the one-line behaviour is in each comment. Local names follow the role they play (`obj`, `tail`/`grp`/`blk` for the sub-record at a fixed offset, `mat` for the
matrix, `chan`/`red`/`green`/`blue` for the 5-bit colour channels of the fade steps, `hp`/`damage`/`hit_word` in the two damage handlers).

### The m7-swfix18 conversions (r1, 2026-10-23): six names, six proposed

Twelve main functions became MATCHING in m7-swfix18 (three with the C unchanged after the m7-swfix17 `[]` ruling, three more found plain by
measuring every small main block, six with new C; the codegen notes are at each definition and in each commit). All have header comments
from their FUNCTIONAL days; the conversion put a MATCHING note above each. Six are **renamed** with `tools/rename.py` (symbols file, C,
functest file and harness names, docs mentions); `make check` stays byte-identical.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800369C0` | `Fog_second_setup` (was `func_800369C0`) | func | behaviour: the second fog set-up, as `Fog_first_setup` (proposed, `0x8003697C`) with the scratchpad's shift byte (0x74) 1 and the two depth limits (0x06, 0x76) 0x680: `SetFogNear` at twice the stored distance `D_800BC81C`, or the distance itself when twice it reaches 0x3333; `func_8001DDE4`'s fog switch is the only caller |
| `0x80036A1C` | `Fog_third_setup` (was `func_80036A1C`) | func | behaviour: the third, with the shift byte 2, the limits 0x300 and four times the distance; the same caller |
| `0x8003A3B4` | `Stage_idx_hed_init` (was `func_8003A3B4`) | func | behaviour: for every IDX record (`IdxRecord` at `STAGE_IDX`) with a node, looks the node's address up in the stage's HED records (`HedRecord` at `STAGE_HED`) and on a hit sets the record's halfword `d` from the node's first sublist; then `Light_reset_defaults` and `func_8003A538`. `Stage_main_step` calls it when the stage's sound bank changes (a stage load) |
| `0x8005DCDC` | `Map_clear_near_bits` (was `func_8005DCDC`) | func | behaviour: while `D_80098004` bit 0 is set, clears the bits of the map bitmap `D_8009882C` for the player's cell and the eight around it (the two offset lists `D_80098038` / `D_80098044`), inside the map's width and height from the stage table's row. What a clear bit means on the map screen is not traced, so the name says what it does to the bits |
| `0x8001F23C` | `Stage_main_step` (was `func_8001F23C`) | func | behaviour: the stage's per-frame step: its set-up, the sound bank load when the stage's bank changed, the stage's own step from `D_80089714`, the frame counter and the eight-word table of Game_work; `Start_choice_open_support`'s stage state runs it |
| `0x800180D4` | `Load_screen_begin_step0` (was `func_800180D4`) | func | behaviour: entry 0 of the loading task's step table `D_800821BC`, the same code as entry 7 `Load_screen_begin_step` (whose naming row said entry 0 would get the name when it matched) |

Six get a **proposed** name and keep `func_`, because `tools/rename.py --dry-run` reaches `src/ovl/` callers this task may not edit:

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80052528` | `Actor_pools_each` | func (proposed) | behaviour: calls `func_80052644(arg0, slot)` for every slot in use of the four pools (Player_work, `D_8009F108`, `D_800C3580`, `D_8009CF88`, each with its in-use mask). 25 overlay files call it |
| `0x8001F5E4` | `Sound_settings_sync` | func (proposed) | behaviour: keeps the three sound ids Game_work remembers (`StepWork.sound_last`) in step with the player's three sound settings and queues a changed one with `Cd_enqueue_6`. One overlay file calls it |
| `0x8003B140` | `Stage_idx_choices_set` | func (proposed) | behaviour: sets or clears the 2-bit choices of the stage's group in `D_800BD3B8` from the IDX records' nodes' flag words. One overlay file calls it |
| `0x80042238` | `Actor_end_check` | func (proposed) | behaviour: the per-frame check of an actor record that returns 1 (after clearing +0xB4 and keying off voices 0x16/0x17) when the record ends. 85 overlay files call it |
| `0x80048E6C` | `Record_height_probe` | func (proposed) | behaviour: calls the height probe `func_80048EA4` with the record's position, its stored vector and its two height halfwords. 104 overlay files call it |
| `0x8005DC10` | `Map_stage_lookup` | func (proposed) | behaviour: looks the current stage (`Game_stage`) up in the map table `D_8008D19C` (rows of 12 bytes, ended by 0xFF) and, on a hit with a nonzero argument, sets `D_80098004` to 3 and records the argument, the row index `D_80098794` and the row's word `D_8009882C` (the map bitmap `Map_clear_near_bits` clears). The stage overlays' `Stg_entry_setup` family calls it |

Fields and locals (no type or order change; `make check` byte-identical): `StepWork` (`src/main/game_8001F23C.c`, Game_work's view there)
`b50` -> `mode` (the mode byte `Stage_main_step` tests against 5, 6 and 0xF), `s62` -> `frames` (counted up once per `Stage_main_step`), and
the new fields `sound_bank` (+0x68) and `sound_entry` (+0x6A) of the conversion; `func_80042238` and `func_80048E6C` `arg0` -> `rec`. The other
locals already read as what they hold (`dist`/`start`, `i`/`j`/`node`, `dx`/`dy`/`w`/`h`/`cx`/`cy`/`ox`/`oy`, `stage`/`entry`/`id`/`snd`/`last`/`mode`,
`grp`/`g`/`s`/`n`/`bits`/`base`, `slot`/`bits`).

### The m7-swfix19 conversions (r1, 2026-10-23): four names

Main functions that became MATCHING in m7-swfix19 (the codegen notes are at each definition and in each commit). Four are **renamed** with
`tools/rename.py` (symbols file, C, functest file and harness names, docs mentions; no overlay caller); `make check` stays byte-identical.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80017ED0` | `Fade_task` (was `func_80017ED0`) | func | behaviour: the task (it never returns; a yield each frame) that steps the fade level `hE` of its control record `FadeCtl` (`D_80098A68`) down or up by the rate `hC`, then counts the hold down and ends itself (`func_80012ECC`) |
| `0x80018050` | `Load_screen_task` (was `func_80018050`) | func | behaviour: the loading task that runs, once per frame, the step routine of `D_800821BC` named by the phase and step bytes; its steps are the `Load_screen_*` functions (`Load_screen_begin_step0`, `Load_screen_begin_step`, ...) |
| `0x800557B8` | `Moji_cmd_A4_wait_frames` (was `func_800557B8`) | func | behaviour and the message command table: opcode 0xA4 of `D_8008A91C` (its entry `0x8008ABAC`, read from the EXE), just before the camera command 0xA5; it reads a halfword frame count after the opcode and counts it down while flag 0x40000 is set, then steps the parse position by 3 (the functest file moved with it) |
| `0x800182D4` | `Load_screen_end_step1` (was `func_800182D4`) | func | behaviour and its slot: entry 1 of the loading step table `D_800821BC`; it waits for the buffer byte and `D_80098824`, puts the two display records back (offsets 0x100, flags 1), clears the busy flags and, in sub-step 1, ends the fade task (`func_80012ECC`). A near twin of entry 8 (`func_8001840C`, proposed `Load_screen_end_step`) that also clears `D_80098864`; the index suffix as `Load_screen_begin_step0`'s |

`func_8001FB24` keeps its name. It sets entries 5–8 of the attract-demo sound list for stage 0x07 to 0x67 or 0x66 according to Game_work +0x52.
The neighbouring helpers `func_8001FA94` and `func_8001FB54` write the per-stage lists for City Hall (0x06) and Uptown (0x08). Each list starts with its bank ID and follows with entry sound IDs. These helpers remain proposals because of the stage and object callback dispatch types. [m7-mainname4 r1](naming-log.md#m7-mainname4-r1)
`func_8001326C` (MATCHING later in the task) keeps its name too: a handler of the state table `D_80080894` that `func_800131FC` runs; which
state it is has not been traced. Its parameter `arg0` -> `state` (the task's state byte, stepped at the end).
Locals: `Fade_task` `c` -> `fade`, `Moji_cmd_A4_wait_frames` `arg0` -> `slot` (as its siblings); `Load_screen_task`'s new local is `steps`.

### The m7-swfix20 conversions (r1, 2026-10-23)

Main functions that became MATCHING in m7-swfix20 (the codegen notes are at each definition and in each commit).

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80013420` | `Title_task` | func (proposed) | behaviour and its tables: the task `func_800133D8` (entry 1 of `func_800131FC`'s state table `D_80080894`, read from the EXE) installs; it runs the handler of the title object's kind from the table `D_80080950` (entries read from the EXE: kind 0 `func_80013578`, 1 `func_800135DC`, ..., kind 4 `Title_menu_step`), and in kind 2 a confirm press switches to kind 4, the menu. `tools/rename.py func --dry-run` reaches `src/ovl/st01/text.c`, `st07/text.c` and `st15/text.c` (their exits start it again), so it keeps `func_` |
| `0x8004174C` | `Player_hit_react` | func | behaviour: its one caller is the player record's per-frame step `func_8003C88C` (the play path's player); it reads the hit word +0x188 (damage in the low 24 bits), drops the life `PL_WORK.life` (+0x6E) by the damage and moves the record to action 0xC or to `func_80041A44`'s reaction. `tools/rename.py func --dry-run` reaches no `src/ovl/` file. What +0x16C, +0x73 and action 0xC mean is not known, so the name says no more than a hit and its reaction |
| `0x80052674` | `Contact_probe_floor` | func | behaviour: its one caller is the contact test `func_80051F08`; it walks the object's box list (the table at +0x88) with the target's position (flag 0: moved into the object's frame by the negated object angles) and returns 1 with the floor height in `D_80098AC0.vy` (`D_80098AC4`) when a box's floor lies at most 0x20 below the probe, else 0 |
| `0x800196A0` | `Load_screen_quads_init` | func | behaviour: its two callers are loading-screen steps of `game_80017618.c` whose comments say they build the loading screen's primitives here; it fills in the texture pages and coordinates of the two sets of ten quads at `D_80098E70` (a 5-strip picture, the last strip 0x3F wide; the data name is left as it is) |

Locals: `func_80013420` `r` -> `obj` (the title object `D_80098AA8`, as `Title_menu_step`'s parameter). `Player_hit_react` `v` -> `quad` (the quadrant byte +0x71), `p` -> `src` (the hit's position block +0x190), `t` -> `count` (the counter +0x73), `r` -> `jitter`, `h` -> `life`. `Actor_draw_pools_10C` `f` -> `flag` (the slot's flag byte); the function keeps `func_`: what its two pools of 0x10C-byte slots (`D_800BFB20`, `D_8009CF88`) hold is not known, and its matched sibling `Actor_draw_pool_48` (one pool of 0x48-byte slots) has no name either. `Weapon_refill_normal_row_one` `arg0` -> `rec`, Player_work as `PL_WORK *pl`; it keeps `func_` for the reason its sibling `Weapon_charge_selected_special` does (the player slot's halfword at +0x4FA it stores is not settled). `func_80044C94` (parameter `fx`, no locals) keeps `func_`: it is state 0 (the set-up) of an effect record whose dispatcher `func_80044C58` and four other states are unnamed, and what the effect is has not been seen. `Contact_probe_floor` `t` -> `tgt` (the target record), the unused fifth parameter `mode` -> `flip` (the name its caller's comment gives it). `Load_screen_quads_init`: the counters are `set` and `i` (the C was written with them in the MATCHING commit).
Locals: `func_80013420` `r` -> `obj` (the title object `D_80098AA8`, as `Title_menu_step`'s parameter). `Player_hit_react` `v` -> `quad` (the quadrant byte +0x71), `p` -> `src` (the hit's position block +0x190), `t` -> `count` (the counter +0x73), `r` -> `jitter`, `h` -> `life`. `func_80029A38` `f` -> `flag` (the slot's flag byte); the function keeps `func_`: what its two pools of 0x10C-byte slots (`D_800BFB20`, `D_8009CF88`) hold is not known, and its matched sibling `func_80029B10` (one pool of 0x48-byte slots) has no name either. `func_8005C8A4` `arg0` -> `rec`, Player_work as `PL_WORK *pl`; it keeps `func_` for the reason its sibling `func_8005DAEC` does (the player slot's halfword at +0x4FA it stores is not settled). `StgFx_init_sprite` (parameter `fx`, no locals) keeps `func_`: it is state 0 (the set-up) of an effect record whose dispatcher `func_80044C58` and four other states are unnamed, and what the effect is has not been seen. `Contact_probe_floor` `t` -> `tgt` (the target record), the unused fifth parameter `mode` -> `flip` (the name its caller's comment gives it). `Load_screen_quads_init`: the counters are `set` and `i` (the C was written with them in the MATCHING commit).

### m7-lane4c r1 (2026-10-23): names kept
Eleven main functions converted (twelve until r2 returned func_80057A24 to asm) to MATCHING by m7-lane4c r1 got their comments and readable locals and parameters in the conversion commits; **none is renamed**. The Moji script handlers (`func_800570B0`, `func_80057184`, `func_80057744`, `func_800579D8`) have no certain opcode numbers or Capcom names in the sources read for this pass (`Moji_cmd_99_text_request` and `Moji_draw_C1_call` name only their neighbours); `func_8005D9EC` is a one-line refill of the player's life whose caller (a Moji command) is unread; `func_80031324`, `func_8003FDA8`, `func_80048E18`, `func_8004AE88` work on records whose kind is unknown (an owner/destination pair, an actor record, a map-cell table, a spawn speed), so any `Subsys_verb_noun` would be a guess; `func_80064BB4` and `func_80064FF0` are card helpers beside `Card_probe` whose use is not traced (the comments say what they return). Globals and fields keep their names.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `func_80031324`, `func_8003FDA8`, `func_80048E18`, `func_8004AE88`, `func_8005D9EC` | same | func | kept: behaviour in the comment, subsystem not settled |
| `func_800570B0`, `func_80057184`, `func_80057744`, `func_800579D8` | same | func | kept: Moji script handlers, opcode numbers not attested |
| `func_80064BB4`, `func_80064FF0` | same | func | kept: card helpers, callers not traced |

### m7-lane4d r1 (2026-10-23): names kept
Thirty-seven main functions converted to MATCHING by m7-lane4d r1 got their comments and readable locals and parameters in the conversion commits (or in a `[sym]` commit after them); **none is renamed**. The stage-effect record steps (`StgFx_spray_move`, `Effect_scale_draw_step`, `func_80030CB8`, `func_80030CF0`) and the model-block draws (`Model_draw_sections_mode0`, `Model_draw_sections_mode1`, `Model_draw_sections_mode2`, `Model_draw_sections_mode3`, `func_80026A78`) work on records and blocks whose kind is not identified, and the HUD bar and menu helpers (`Hud_draw_stage_health_bar`, `Moji_cmd_E6_build_stock_choices`) and the Moji helpers have no certain Capcom names in the sources read; any `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
Thirty-seven main functions converted to MATCHING by m7-lane4d r1 got their comments and readable locals and parameters in the conversion commits (or in a `[sym]` commit after them); **none is renamed**. The stage-effect record steps (`func_80045750`, `Effect_scale_draw_step`, `func_80030CB8`, `func_80030CF0`) and the model-block draws (`Model_draw_sections_mode0`, `Model_draw_sections_mode1`, `Model_draw_sections_mode2`, `Model_draw_sections_mode3`, `func_80026A78`) work on records and blocks whose kind is not identified, and the HUD bar and menu helpers (`Hud_draw_stage_health_bar`, `Moji_cmd_E6_build_stock_choices`) and the Moji helpers have no certain Capcom names in the sources read; any `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
Thirty-seven main functions converted to MATCHING by m7-lane4d r1 got their comments and readable locals and parameters in the conversion commits (or in a `[sym]` commit after them); **none is renamed**. The stage-effect record steps (`StgFx_spray_move`, `func_800476A4`, `func_80030CB8`, `func_80030CF0`) and the model-block draws (`func_80023CF0`, `func_80024D4C`, `func_80025748`, `func_8002694C`, `func_80026A78`) work on records and blocks whose kind is not identified, and the HUD bar and menu helpers (`Hud_draw_stage_health_bar`, `Moji_cmd_E6_build_stock_choices`) and the Moji helpers have no certain Capcom names in the sources read; any `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
### Main's big FUNCTIONAL functions (m7-lane6big1, 2026-10-23)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800158F0` | `Game_play_state` (was `func_800158F0`) | func | behaviour: main state 3 (`D_80082114[3]`, the main loop's state table; the sibling of `Support_screen_state`, state 5): the play state's step machine on the `Game_work` state record (the fade waits, the spawn's camera move, the pad's menu states 4 / 7 / 8, the request byte +0x81 to states 5 and 6); renamed with `tools/rename.py`. Its locals already had role names; `D_800A39F0` / `D_800A3A00` (the camera block and its snapshot) keep `D_` (what the block's four words are is not read here) |
| `0x800325D4` | `Actor_pose_build` (was `func_800325D4`) | func | behaviour: builds an actor record's pose, the matrices and points of its fifteen bones stored in the record (through `Actor_bone_pose_build` and the matrix stack at scratchpad 0xC0), from the two frames `func_800329D4` unpacked and the bone-vector table at the address in `D_800DD600`; called by `Actor_anim_start`, `func_8003234C` and `Actor_frame_update`. Not a draw (the callers' comments said "draws it": corrected). Locals: `a` -> `root_pos`, `v` -> `point`, `bones` -> `bone_table`, `p0` / `p3` / `p4` -> `frame_b0` / `frame_b2` / `frame_b5` (the frame of bones 0..1, 2..4, 5..7). `D_800DD600` keeps `D_` (which skeleton the table is, is not read here); renamed with `tools/rename.py` (the functest file moved with it) |
| `0x80032488` | `Actor_anim_tick_b` | func (proposed) | behaviour: the animation tick of an actor record (the twin of `func_8003234C`, same form): counts the delay byte +0xA5 down; at 0 reads the control byte (+3) of the entry at +0x98 (-1 restarts the delay from entry byte +1, another negative value jumps to entry `b & 0x7F` of the animation at +0x94, else the next entry) and loads the entry's word into +0xA4; then calls `func_80033A28` and `func_8003346C`. About 29 overlay files call it, so the name stays a proposal (no code rename). Locals: `arg` -> `rec`, `scratch` -> `flag`, `word_ptr` -> `pose_word`, `next` -> `next_entry` |
| `0x80033598` | `Actor_joint_pose_build` (was `func_80033598`) | func | behaviour: builds a jointed record's pose from a root matrix: the joint matrices (at +0x1E8, or +0x240 for class 0x40), each its parent's times a scratchpad rotation or a copy of joint 0's, scaled by the halfwords +0x158..+0x15C (with flag 0x40 of byte +6 times a per-joint byte triple), and the joint positions at +0x180; the sibling of `Actor_pose_build` for records with their own joint table (+0xF9 count, entries from +0xFC). Callers `func_8003346C`, `func_800334C4` and st1d's objects. The old comment called the scale halfwords angles: corrected. Locals: `tmp` -> `rot`, `tab` -> `offset_table`, `scl` -> `scale_bytes`, `n` -> `count`, `sp120` -> `frame`, `pp` -> `pos`, `ent` -> `entry`, `par` -> `parent`, `ix` -> `vec_index`; renamed with `tools/rename.py` |
| `0x80054E54` | `Moji_cmd_97_choice_select` (was `func_80054E54`) | func | behaviour: MojiCmdFn of opcodes 0x97, 0xE8 and 0xEA (entries 0x97, 0xE8, 0xEA of `D_8008A91C`, read from `build/us/main.elf`'s data; named after the first, per the scheme above): waits for the choice of the list `Moji_cmd_96_choice` set up (cross chooses, triangle or start take the last entry) and applies it: the cursor into `D_80098A58`'s low byte, the 0xEA handlers for cursors 1..4, else the entry's target script as the parse position. Locals: `cursor` (+0x71), `entry` (the target byte), `list_flags` (script byte 1), `table` (+0x44) |
| `0x8002FBF4` | `Pool_free_below_entry_area` (was `func_8002FBF4`) | func | behaviour (m7-lane6big1 r2, the review's P2): for the six actor pools (`D_8009F108`, `D_800C3580`, `D_800BFB20`, `D_8009CF88`, the two banks of `D_800A3B40`, `D_800BF118`) it frees every live record (its bit set in the pool's in-use word) whose pointer word (+0x88 in the four big pools, +0x14 in the two small ones) is at or below `ENTRY_AREA_BELOW` (0x8018FFFF, the last address below the entry area), i.e. a record that does not point into the entry area: `func_80052528` with the record's address first (not for `D_800A3B40`), then the pool's release function. "Pool" for the six pools and their release functions, "free" for what it does, "below_entry_area" for the one test (the name of the memmap constant it compares with). Not certain: why a record pointing into the entry area survives (the clean-up before the next entry is a reading of its one caller, st05 `func_80101ED0`, which calls it before `Cd_enqueue_6(0x55)`, not attested). Renamed with `tools/rename.py` (symbols, st05's 13 declarations and its one call, the functest `src/pc/functest/Pool_free_below_entry_area.c` and its harness names); locals `rec`, `bank_rec`, `bits`, `i`, `j` and the parameter `unused` already had role names |
| `0x8006689C` | `Card_load_slots` (was `func_8006689C`) | func | behaviour (m7-lane6big2, MATCHING): sub-state 1 of the load screen (`docs/pc-card.md` T8, Group C): after a wait it reads the five slot files from the card (`Card_file_read` into the 0x180-byte record, DASH0..4) and sorts each by the result (missing, valid: the slot's text and bytes filled, other sub-states for the card errors, a broken file reset to the defaults); then the shown text and the wait for bit 19 of `D_80098A58`. `Card_` as the card functions it drives (`Card_file_read`); uncertain: whether the five are the game's save slots or its file list (the screen's texts are not read) |
| `0x80067174` | `Card_slot_save_load` (was `func_80067174`) | func | behaviour (m7-lane6big6, MATCHING): sub-state 5 of the card screens (`docs/pc-card.md` T8, Group C, where it keeps its old name: that file is at the hygiene size limit): the slot texts, then a slot is picked from `D_80098A58` (5 is back); in state 1 it is saved (`Save_image_build`, `Save_image_seal`, `Card_file_write` of the ring `Cd_sector_ring`), in state 2 loaded (`Card_file_read`, the checksums of `Save_image_check`), the card results leading to sub-states 2, 3 and 4. Which screen sets state 1 or 2 is not read here; `+0x109` of the slot record (0 for a load, under 3 for a save) keeps its offset name |
| `0x80065E08` | `Save_image_check` (was `func_80065E08`) | func | behaviour (m7-lane6big6, MATCHING): checks the save image in `Cd_sector_ring` after a load: the three sums of each of the six blocks (its words, its seed word) against the result words after the seed, then the four combined words; 3 at the first that differs, else 0. Called by `Card_slot_save_load`; `Save_image_seal` writes what it checks. `docs/pc-card.md` keeps the old name (hygiene size limit) |
| `0x80014BCC` | `Motion_script_run` (was `func_80014BCC`) | func | behaviour (m7-lane6big7, MATCHING): runs a stage object's motion script (the state `MotionSub` at +0x348 of the record) until a step ends it: opcodes 1..25 set the position, angle, speed, offset, sound and delta fields of the record and the state, 26 jumps, 27 puts the record in state 2, 0 ends the step with the countdown; called by `func_800150E0` when the countdown is 0 |
| `0x8001EC0C` | `Camera_run_script` | func (proposed) | behaviour (m7-lane6big2, MATCHING): runs the camera object `D_800BC730`'s script (the PS1 address in its word +0xC0) until a command blocks: waits on the scene record's frame word, bytes and words, sets object bytes, loads the position / rate / camera vectors, calls the fog set-ups, stops at 0xFF; then advances the three position vectors by their rates. Not applied: overlay files declare it (`src/ovl/*`, the overlays' `_decls.h`); deferred to a coordinated rename. The local command word and per-frame stop condition are named in m7-mainname1 |
| `0x8003DC5C` | `Actor_action_jump_land` | func (proposed) | m7-mainname3 r1. D_80089FA4[8] is the action entered by func_800406DC on the jump edge. Handles takeoff, midair movement and facing-dependent landing. The complete fixture relocation exposes inherited extentlint findings. |
| `0x8003F97C` | `Actor_action_choose_by_facing` | func | Behaviour (m7-mainname1 r1). Entry 2 of `D_80089FF8` through `Actor_action_step`. Uses the actor's facing to order the action starters, tests held buttons for the run transition and newly pressed buttons for facing 2's special case, and defaults to the stand action or clamps the delay. The actor kind remains unverified. |


### m7-lane4e r1 (2026-10-24): names kept
Three main functions converted to MATCHING (`func_8001E068`, `func_8001E20C`, `Weapon_step_sustained_special`) got their comments and readable locals in the conversion commits; **none is renamed**. The first two are the per-slot dispatch of the actors in the mask `D_800988E8` (class tables in the scratchpad), the third the actor-record step with the animation select; the subsystem is not settled and no Capcom name is attested, so `Subsys_verb_noun` would be a guess. Globals and fields keep their names.

### m7-lane4f r1 (2026-10-24): names kept
Three main functions converted to MATCHING (`func_80013E0C`, `func_8006854C`, `func_80068DAC`) got their comments and readable locals in the conversion commits; **none is renamed**: the three are step handlers and a bit-field helper of record layouts only partly known (`StateRec`/`StateSub` fields are still offsets), so a name would claim more than the code shows.

### m7-sweep76 naming pass (done in m7-sweep78 r1, 2026-10-24; the review's P2)
The seven MATCHING functions of m7-sweep76 (stage 18's stops) got their comments and readable names. Two are renamed (the four steps of "Renaming a symbol": the symbols line, the C files of the unit, `make check`
and `make expected`, `make pc-check`; no PC harness refers to either), five keep their address names.

| Address | Name | Kind | Source |
|---|---|---|---|
| `st12 0x80104470` | `Stg_player_in_front_box` | func | the same function as st05 `0x8010FD68` and st0c `0x80105620`, which carry this name (identical asm, `tools/families.py`): the player lies in a box in front of the object (centre displaced along its heading, half-size `margin`). The other copies in overlays that have no symbols line for it keep `func_`; this one is named because the three st12 files that call it declare it, so the rename is one unit |
| `main 0x80052970` | `Contact_move_target` | func | behaviour: its three callers are the contact test's kinds 0, 2, 4 and 6 (`func_80051F08`'s sibling loop in `game_800485E4.c`); it moves one target record against an object after `Contact_probe_floor` found ground: the target's two position vectors are carried with the object's move and moved by the collision, and the corrected axes are stored back. `Contact_probe_floor` (`0x80052674`) is the probe it starts with |

Kept as `func_`: `st12 0x80102E44` (the idle choice of a roaming enemy: what the states and the three tables hold is not decoded; same function as st05 `func_8010E73C`), `0x80104518`, `0x80105218`, `0x80105690` (per-frame
steps of three object kinds of the overlay: the callers are the object table's, and the state handler tables are undecoded) and `0x801057F4` (the set-up of one of them: tables not decoded). The comment of each says what it does
and why it keeps its address.
Locals and parameters: `func_80102E44` `arg0` -> `enemy`, `t` -> `box`, `s` -> `action`, `st` -> `next`; `func_80104518` `h` -> `obj`, local `arg0` -> `rec`; `func_80105218` and `func_80105690` (master's whole versions after the merge with master: `obj`, `tail`; my comment on the first); `func_801057F4` `arg0` -> `rec`, `temp_v1` -> `size`. `Contact_move_target`'s parameters and locals already had their names (`obj`, `target`, `tgt`, `cur`, `sav`).

### The m7-swfix21 conversions (r1, 2026-10-24): two names, four kept

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80051A78` | same | func | kept (m7-swfix21, MATCHING): the scene start of a trigger entry by its kind (`Stg_ent.kind`): kind 1 (while the byte `D_800C1B62` is 0, and scene flag 0x2C is set) and kinds 2 and 3 (scene flag 0x28 / 0x29 clear, which `func_8001DA8C` then sets) call `func_8001DDE4` with 0x1B / 0x18 / 0x27 and return 1; any other kind returns 0. Its caller is the trigger walk `func_80050C2C`. No name: what `func_8001DDE4` starts, and what the three flags and `D_800C1B62` mean, is not read. Its one local is the parameter `ent`, already named |
| `0x8003F188` | `Actor_turn_heading` (was `func_8003F188`) | func | behaviour (m7-swfix21, MATCHING): turns the heading halfword +0x56 of an actor record towards its bearing +0x10A: a turn (the heading minus the bearing, as its one caller `func_8003EEC0` computes it) of less than 0x80 either way snaps the heading to the bearing and clears the step +0xB4, else the step is 0x80 against the turn's sign and is added to the heading; with the flag the animation `func_80041DDC` (0 snapped, 0xD moving). Its parameters `rec`, `turn` and `flag` were already named |
| `0x8001840C` | `Load_screen_end_step` (was `func_8001840C`) | func | behaviour (m7-swfix21, MATCHING; the name proposed at the definition since m7-card-t9p): entry 8, the last, of the loading-screen step table `D_800821BC`: sub-state 0 waits for the frame's buffer byte (scratchpad 0), then resets the two display records' drawing offsets and clip flags; sub-state 1 clears the busy flags `D_80098810` / `D_80098A72` and ends the loading task (`func_80012ECC`). Next to `Load_screen_begin_step` and `Load_screen_end_step1`. No locals |
| `0x80058EA0` | same | func | kept (m7-swfix21, MATCHING): a message command (a `MojiCmdFn` of the START-CROSS path): sets the window's flags 0x402800, steps the position counter `b72` and the parse position `w6C` by 5, stores 0xFF in the marked entry `D_80098851` and clears the window's bit (0x20000 << window number) of `D_80098B30`. The later m7-mainname3 pass traced parser opcode 0xDD. |
| `0x80058788` | same | func | kept (m7-swfix21, MATCHING): the sibling of `func_80058EA0` without the byte store (START-DOWN path; flags 0x400800). The later m7-mainname3 pass traced parser opcode 0xD7 |

### The m7-swfix22 conversions (r1, 2026-10-24)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x800566CC` | `Moji_draw_E5_short_list_text_request` (was `func_800566CC`) | func | behaviour (m7-swfix22, MATCHING): MojiDrawFn of opcode 0xE5 (slot 0x8008AE58: (0x8008AE58 − 0x8008AAC4) / 4 = 0xE5, read from `build/us/main.elf`'s data): starts the text of the slot named by the command's byte 1 with `func_8005382C`, the index being the command's byte 2 plus the entry of the 3-byte scenario-flag list `D_800B5600` picked by the signed byte +0x71 (with the message data word +0x44: that data with the sum less 1 as the entry; else the text `D_8008CAC8[sum]` with no entry); steps the draw position by 3. "short_list" for the 3-byte list, against `Moji_draw_E3_scenario_text_request`, which reads the 0x20-byte list `D_800B5604`; renamed with `tools/rename.py` (the functest moved with it). Locals `cmd`, `text`, `entry`, `num` already had role names |
| `0x800564C8` | `Moji_draw_D6_text_request` (was `func_800564C8`) | func | m7-swfix22, MATCHING: see the row at the top of this file |

### st09 `func_80107334` (m7-sweep79, 2026-10-24): name kept
MATCHING since m7-sweep78. Locals named for their roles (`actor`, `group` = the group at +0x328, `slot`, `child`, `extra` / `extra_rec` = the fifth, table-filled record at group + 0x4C, `kind_row`, `hit_points`); the comment above it was already written. The function keeps its name: it is the set-up half of an actor whose kind the code does not show (the per-frame steps above it were not decoded either), and an honest one-line behaviour needs that. Fields and tables keep their offset names for the same reason.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st09 0x80107334` | same | func | kept: set-up of a stage 9 actor with four child records and a table-filled fifth; the actor is unknown |

### st1d `func_8010B988` (m7-sweep79, 2026-10-24): name kept
MATCHING (the stage 29 stop of the sweep79 walks). Comment written, locals named (`actor`, `group` = the group at +0x348, `tmr` = the state timer record at +0x1D8 (`StgTmr`, taken up front like `group`, as func_8010BAEC and func_8010C070 do), `hit_points`). The name stays: it is the set-up half of an actor of stage 29 whose kind the code does not show.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010B988` | same | func | kept: set-up of a stage 29 actor (hit points from the per-kind record `D_80098844[byte +2]`); the actor is unknown |

### main `func_8003354C` (m7-sweep79, 2026-10-24): name kept
MATCHING (the stage 29 walks' second stop). Comment written (the 14 byte triples at +0x388 are, by the reading of `Actor_joint_pose_build`, the per-axis scale factors / 32 of the root matrix and the joints of a flag-0x40 record; the function resets them to 0x20 and sets the flag), locals named. The name stays (its sibling `func_80033500`, the +0x540 form, is not named either; which actor classes use which is not traced). Its six overlay callers now pass the record.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x8003354C` | same | func | kept: resets the joint scale triples at +0x388 to unity and sets flag 0x40; an honest name needs the actor classes that call it (st09, st0e, st13, st14, st1d set-ups) |

### The m7-swfix23 conversions (r1, 2026-10-24)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8006259C` | `Island_map_reset` (was `func_8006259C`) | func | behaviour (m7-swfix23, MATCHING; the name proposed above since m7-userpath49): main state 8's reset of the island map screen, step 1 of `func_8001663C`: clears the two state words `D_800987F0` / +4 and sets the mode, 0 (two pages) when the game byte `b52` (`D_800C1B62`) is below 9, else 1 (three). Renamed with `tools/rename.py`; no locals |
| `0x800625DC` | `Island_map_step` (was `func_800625DC`) | func | behaviour (m7-swfix23, MATCHING; the name proposed since m7-userpath49): main state 8's step machine of the island map screen, step 2 of `func_8001663C`: step 0 draws the page and reads the pad (leave, or turn the page with sound 0x82), step 1 queues the page's CD file, step 2 waits for the CD. Renamed with `tools/rename.py` (the functest moved with it, `src/pc/functest/Island_map_step.c`); locals `map`, `pad`, `cur` named in the conversion |
| `0x8001F798` | `Stage_copy_halfwords` (was `func_8001F798`) | func | behaviour (m7-swfix23, MATCHING): copies the stage's list of halfwords (`D_80089248[stage]`: count, source, destination) from its source to its destination; called by `func_8001F740` before the stage's routine |
| `Game_work +0x7E` | `StepWork.b7E` | field | behaviour (m7-swfix23): a byte `func_8001F3C8` clears every frame; its use not identified, so a neutral name |
| `Game_work` (`D_800C1B10`) | `GameWork` | type | layout (m7-q34type1 r2): a typed view of Game_work in `include/scene.h`, for code whose asm reaches several fields from one base register (`Stage_choice_setup`); the other units keep their own views (`GameRec`, `StepWork`) or byte arrays |
| `Game_work +0x50` | `GameWork.stage` | field | attested: the stage index, `Game_stage` (`config/symbols.us.main.txt`, Game_work+0x50); `f28`..`f3C` (the six counters, st06's `D_800C1B38`..`D_800C1B4C`) and `f66` / `f67` (`D_800C1B76` / `D_800C1B77`) keep offset names |
| `Player_work +0x172`, `+0x173` | `PL_WORK.f172`, `f173` | field | behaviour (m7-swfix23): copied into `f170` / `f171` by `func_8001F3C8` while `f44E` is positive; neutral names |
| `Player_work +0x44F` | `PL_WORK.f44F` | field | behaviour (m7-swfix23): a signed byte (`lb`) next to `f44E`; when zero `func_8001F3C8` clears `f170` instead of copying `f172`; neutral name |

Kept (m7-swfix23, MATCHING; comments and readable locals already there, no honest name yet): `func_80023C08`, `func_8003D6DC`,
`func_8003C2D8`, `Player_step_input`, `func_80048A40`, `func_80065AA8`, `func_8001F3C8`, `func_800179FC`, `Stage_set_cardon_forest_sound_ids` (a per-stage table setter, as its
`func_8003C2D8`, `Player_step_input`, `func_80048A40`, `func_80065AA8`, `func_8001F3C8`, `func_800179FC`, `func_8001F828` (a per-stage table setter, as its
unnamed siblings `func_8001FA94` / `func_8001FBC4`).


### The m7-swfix24 conversions (r1, 2026-10-24)

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x800BBD78` | `HudRow` (the row view of `Hud`) | type | behaviour (m7-swfix24): the same 0x24-byte records as `HudRec`, the way `Hud_row_take` takes rows 2..4 and `func_8005D844` sets up row 5: `mode` (+0, 0 free, 3 taken), `bC` / `bD`, `w10`, `h18` / `h1A`, `obj` (+0x20, the PS1 address of the row's object). `Hud` is now a union of `rec[6]` and `row[6]`. Neutral field names: the bytes' and halfwords' meanings are not identified |
| `main 0x8005D620` | `Hud_row_take` (was `func_8005D620`) | func | behaviour (m7-swfix24, MATCHING): takes the first free row of the three (2..4) while fewer than three are taken (`D_80098AF0`) and fills it from its five arguments; the parameters are named after the fields they set (`obj`, `h18`, `h1A`, `bC`, `w10`). Proposed in m7-swfix24, renamed in m7-swfix25 with `tools/rename.py` (the orchestrator's go-ahead named the st05 / st0a call sites; the symbol is also declared and called in st06, st0b, st13, st14, st19 and st1a, which the rename had to reach too: declarations and calls only; the functest moved with it) |
| `main 0x8002D004` | parameters `rec`, `cell_a`, `cell_b`; locals `row`, `col` | locals | behaviour (m7-swfix24, MATCHING): each cell (the actor's signed bytes +0x168 / +0x169 in `Actor_frame_update`) is a place in a six-column grid, its row giving 0x33 << 8 of the shift blocks' offset and its column 0x2A; `rec` is the caller's record, unused. The texture packet layout was identified in m7-mainname3 r1, which applied `Actor_texture_select_cells` |

### The m7-swfix25 conversions (r1, 2026-10-24)

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x80064C08` | `Card_free_blocks` (was `func_80064C08`) | func | behaviour (m7-swfix25, MATCHING): the free blocks of the memory card in slot 0 / 1, 0x1E000 bytes (15 blocks) less the size word (+0x18) of every entry `firstfile` / `nextfile` return for the pattern `"bu00:*"` / `"bu10:*"`, shifted right by 13; named with the card layer it sits beside (`Card_probe`, `Card_file_write`, `Card_file_read`, `Card_format`); renamed with `tools/rename.py` (the functest moved with it). Locals `ent`, `pat`, `left` already had role names |
| `main 0x80066764` | `Card_choose_card` (was `func_80066764`) | func | behaviour (m7-swfix25, MATCHING): sub-state 0 of the card screens (`D_8008FD20[0]`, before `Card_load_slots`): starts the screen's three texts (the load or the save set by the state), then waits for the choice in `D_80098A58` (bit 30, the low byte): 0 / 1 are memory card 1 / 2 (kept in `D_80098A48`, on to sub-state 1), 2 is back (state 3); "card" not "slot", which `Card_load_slots` uses for the five save files. Local `choice` already named |
| `main 0x8002D0D0` | locals kept (`hdr`, `aw`, `n1`, `n2`, `saw`, `bw`, `sbw`, `i`) | locals | behaviour (m7-swfix25, MATCHING): the header word `hdr` is also the inner loop counter once its two counts are taken (NEEDED, the user's ruling of 2026-10-24); the texture packet layout was identified in m7-mainname3 r1, which applied `Actor_texture_apply_uv_offset` |

### The m7-swfix27 conversions (r1, 2026-10-25)

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x800C356E`, `0x800C356F` | type `u8` scalars (names kept) | type | behaviour (m7-swfix27): the stage request's area and entry bytes (Stg_req b16 / b17); every read is an `lbu`. A type fact, not a name |
| `main 0x80019C20` | locals `hook`, `table`, `need`, `id` (the function keeps `func_`) | locals | behaviour (m7-swfix27, MATCHING): runs the requested area's music hook, then asks for the music change unless the area's table and the current stage's name the same entry; `table` holds one table word, then the other. The role is clear, the Capcom name is not, so it stays `func_80019C20` |

### The m7-swfix26 conversions (r1, 2026-10-24)

| Address | Name | Kind | Source |
|---|---|---|---|
| `main 0x80019D18` | locals `hook`, `table`, `id`, `found` (the function keeps `func_`) | locals | behaviour (m7-swfix26, MATCHING): runs the stage's music hook, then starts the sequence the stage's table names for the entry point or steps the running ones; `found` is the test the asm computes as a value. The function's role is clear but not its Capcom name, so it stays `func_80019D18` |
| `main 0x8001A008` | parameter `id` as `u16` (the function keeps `func_`) | param | behaviour (m7-swfix26): `func_80019D18` hands the table's halfword over unextended, so the command number is unsigned 16-bit; a type fact, not a name |
| `main 0x8002DC84` | locals `rec`, `w` (the function keeps `func_`) | locals | behaviour (m7-swfix26, MATCHING): `rec` walks from the sublist's head word to the pair, and `w` holds the head word, then the pair's second word. The stage node's sublists are not understood well enough for a function name |

### m7-lane4g r1 (2026-10-24): names kept
Two main functions converted to MATCHING (`Moji_draw_CD_write_number_glyphs`, `Thread_load_slot_program`; `func_8003B4BC` and `func_80012988` went back to `INCLUDE_ASM` after the review) got their comments and readable locals in the conversion commits; **none is renamed**. `func_8003B4BC` is the saturating raise of a 2-bit choice (the sibling of `func_8003B540`, whose group table is not identified); `Moji_draw_CD_write_number_glyphs` is a message-window draw command for the number templates (its callee `func_8005BFC0` and the record `D_800C1B94` are not named); `func_80012988` moves a memory-viewer cursor (the viewer itself is not read); `Thread_load_slot_program` is the development loader for a slot, the twin of `Thread_reload_current_program`. No Capcom name is attested for any, and `Subsys_verb_noun` would be a guess. Globals and fields keep their names.
Two main functions converted to MATCHING (`Moji_draw_CD_write_number_glyphs`, `func_80012FEC`; `func_8003B4BC` and `func_80012988` went back to `INCLUDE_ASM` after the review) got their comments and readable locals in the conversion commits; **none is renamed**. `func_8003B4BC` is the saturating raise of a 2-bit choice (the sibling of `func_8003B540`, whose group table is not identified); `Moji_draw_CD_write_number_glyphs` is a message-window draw command for the number templates (its callee `func_8005BFC0` and the record `D_800C1B94` are not named); `func_80012988` moves a memory-viewer cursor (the viewer itself is not read); `func_80012FEC` is the development loader for a slot, the twin of `func_800130D0`. No Capcom name is attested for any, and `Subsys_verb_noun` would be a guess. Globals and fields keep their names.

### m7-farmhits10 r1 (2026-10-25): name kept
`main 0x8006888C` (`func_8006888C`, converted to MATCHING by hand from the autodecomp draft) got its comment and the typed record parameter; **not renamed**: it is a four-instruction guard (state word 0xA calls the stage-18 pool-slot maker), and the code does not say what state 0xA is, so any name would be a guess. The PC hook it needed is `st18_pool_slot_make` (`include/pc_hooks.h`), named after what `func_80101D94` does.

### m7-stops9 r1 (2026-10-24): names proposed for two FUNCTIONAL stage 9 set-ups
`st09:func_80105870` (text_80103E80.c) and `st09:func_801088B0` (text_801059D4.c) are FUNCTIONAL with their functests; each got its comment and readable names (`actor`, `hit_points`). Neither is renamed (FUNCTIONAL: its `INCLUDE_ASM` side and the functest key on the name): the names below are proposed for when they match. Both are set-ups of a stage 9 actor (record `StgRec`) of the same shape as `func_80107334`: the sub-record at +0x348 and the hit points from byte +8 of the per-kind record `D_80098844[byte +2]`; which actors they set up, and what the sub-record's fields stand for, is not decoded, so the proposal names the role only.

| Address | Proposed name | Kind | Source |
|---|---|---|---|
| `st09 0x80105870` | `Stg09_actor_init_a` | func | proposal retained after the stageasm49 retry; behaviour: clears the motion words, writes the byte pair `D_8011E948/9[byte +0xD * 2]`, fills the sub-record (flags 0xEE), height 0x32 above the ground, animation 0xC, colour 0x4210. MATCHING since m7-stagesingle4 r2 (2026-11-01); kept `func_` (which actor is not known), see the r2 section |
| `st09 0x801088B0` | `Stg09_actor_init_b` | func | proposed, behaviour: as `func_80105870` with flags 0xE, branches on byte +3 (kind 1 with the scene flag at +0x37C clear starts in state 1/4 with state byte 0xFF). FUNCTIONAL |

### m7-stops9 r1 (2026-10-24): names proposed for three more FUNCTIONAL stops of the stage 9 re-walk
`st09:func_80116C14`, `main:func_80031E60` and `main:func_80031F84` are FUNCTIONAL with their functests; each has its comment (above the `#ifdef NON_MATCHING`) and readable names. None is renamed (FUNCTIONAL); the proposals below are for when they match.

| Address | Proposed name | Kind | Source |
|---|---|---|---|
| `st09 0x80116C14` | `Stg09_fx_init` | func | proposed, behaviour: sets up an effect record (`StgFx`) by the kind in byte +3 (0..4; picture words +0x14 / +0x18, halfwords +0x24 / +0x26, state bytes); kind 3 reads the two three-byte tables `D_8010029C` / `D_801002A0` by the index in +0xC. FUNCTIONAL |
| `0x80031E60` | `Bearing_in_windows_vec` | func | proposed, behaviour: `func_80031DCC`'s twin without the 0x800 in the second window (is the bearing from a to b inside two windows modulo 0x1000); the name rests on that sibling's meaning (`bearing.h`). MATCHING (nested ifs, m7-mainseventeenth1) |
| `0x80031EF0` | same | func | kept: `func_80031DCC` on `SVECTOR`s (bearing `func_80031198`); parameters `a`, `base1`, `w1`, `b`, `base2`, `w2`, locals `ang`, `b2`, `d1`, `d2`; MATCHING (nested ifs, m7-mainseventeenth1) |
| `0x80031F84` | `Bearing_turn_quadrant` | func | proposed, behaviour: the quadrant of the bearing between two positions against an angle, as a result word (the bearing, or the bearing turned by 0x400 / 0x800, with 0x10000 / 0x20000 / 0x30000 flags); `b->pad` bit 0 clear takes the static position `D_80097CF4`. FUNCTIONAL |

### st14 `func_801011D4` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st14 0x801011D4` | same | func | kept: the watch-record set-up shared with the st13 sibling, what is watched is not decoded |

### st12 `func_80105DA0` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st12 0x80105DA0` | same | func | kept: the scene-end handler of an actor, its role is not decoded |

### st1a `func_80116874` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1a 0x80116874` | same | func | kept: an object step, what the object is is not decoded |

### st1a `func_8010E6A8` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1a 0x8010E6A8` | same | func | kept: a ground-walking object step, the object is not decoded |

### m7-families11 (lane 3, 2026-10-25): five families, names kept
Five families of identical asm became MATCHING C (st03/st05 620 B, st00/st09 628 B, st03/st05 664 B, st00/st09 656 B, st00/st09 764 B). Each source function got a comment for
humans, the parameter `arg0` became `obj`, and the copies a line naming their source. None is renamed: each is a per-frame step or set-up of a stage object whose kind
the code does not decode, so no honest name exists (the rule of "The naming pass").

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st03 0x80106950`, `st05 0x801095E0` | same | func | kept: an object step, the object is not decoded |
| `st00 0x80107FAC`, `st09 0x8011047C` | same | func | kept: a patrol step, the object is not decoded |
| `st03 0x801072F4`, `st05 0x80109F84` | same | func | kept: a step of an object with a child, not decoded |
| `st00 0x801078B8`, `st09 0x8010FD88` | same | func | kept: the set-up of an object with two children, not decoded |
| `st00 0x801084D4`, `st09 0x801109A4` | same | func | kept: a patrol step that throws three effects, not decoded |
| `st1a 0x8011FFAC` | `func_8011FFAC`, proposed `Stg_trail_effect_step` | func | proposed, behaviour: the per-tick step of an effect object that leaves a trail: saves the motion block (`fix2 = fix`, `pos2 = pos`), counts `f0B` down and ends the object (`func_800318D8`) at 0; else the state `+0xA` steps 0, 2, 4, 6, 0 and indexes the byte tables `D_801330A4` / `D_801330A5` (bytes `+0x96` / `+0x97`), the phase `+0x9A` advances by 8 mod 64, the velocity (`f44 + f4C`, `f46`, `f48 + f50`, 16.16) moves `fix` and `func_80030150` rounds it to `pos`; the signed counter `f0E` spawns a trail effect (`func_80031618`, kind 1, the previous position `+0x90..+0x94`) when it is or reaches 0; then a hit (`func_80049C24` nonzero or `f9C & 0x02000000`) sets the state 4 and the bytes 0 / 0x40, else `f00 & 1` starts `func_800341BC` on `pos`; `f9C` is cleared. FUNCTIONAL (`src/pc/functest/st1a_func_8011FFAC.c`, m7-sweep84): 13 differing lines on the order of the `func_80030150` arguments' address computation (`docs/hard-m7-sweep83.md`) |

### m7-lane6big10 r1 (2026-10-25): locals named, names kept
`func_80038894` (FUNCTIONAL, improved, a new functest) got readable locals: the ten scratch words the asm keeps in registers are now `ang`, `goal`,
`other`, `step`, `gap`, `wrap`, `total`, `fade`, `rest` and `speed`, with a comment at the declaration on what each holds in which state (they are
reused across the states, as the asm's registers are; the declaration order is unchanged and the score stays 2,200). **It is not renamed**: it is
the scene camera's step, but its caller and the camera block `D_800A3958` are not named either, and a name for the step alone would be a guess
next to `Camera_yaw_limit` / `Camera_yaw_distance`; a later camera pass can name the three with the block. `func_8003AD14` (FUNCTIONAL, improved)
keeps its name and its readable locals (`tbl`, `stage`, `grp`, `bits`, `base`, the counters `i` / `j` / `k`); the stage's 2-bit choice table it
reads has no name, so it keeps `func_8003AD14`. Globals and fields keep their names.

### The placed model drawer (m7-lane6big11 r1, 2026-10-25)
| Address | Name | Kind | Source |
|---|---|---|---|
| `0x8002A160` | `Model_draw_placed` (was `func_8002A160`) | func | behaviour: MATCHING; draws one placed model (the record's +0 head address, its own rotation at +4 and position at +0x24): the position through the camera (RTPS), dropped outside the depth limit (scratchpad 6, the floor 0x30 >> the scale byte at 0x74) or the screen window unless flags bit 6 keeps it, the mesh list picked by depth (head +0x70 / +0x74 / +0x78), the fog word, the camera times the model's matrix and the moved translation loaded into the GTE, then the mesh drawer `func_8002A6E8`. Entries 1 and 3 of the model draw table `D_800898D0` (words at 0x800898D4 and 0x800898DC) and the call of the support overlay's `func_801D9C74`. Its three siblings `Stg_model_draw_colour_attributes` / `Stg_model_draw_indexed_colours` / `Stg_model_draw_sequential_colours` keep their names |

### m7-farmhits13 r1 (2026-10-25): st1d, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st1d `0x80102614` | same | func | kept (MATCHING): step handler of a stage object linked to one other object by the byte at record +0x43A (0xFF: none); plays sound 0x1C5 for the link's position and unlinks (+0x0A, +0x42E, fAC, f0C, `func_800322A8`). Locals `rec`, `bytes`, `other`. No name: what the link and the +0xA7 byte mean is not read |
| st1d `0x80112D3C` | same | func | kept (MATCHING): five-state step handler on f09 waiting on scene flags (`D_801155A0[D_800C1B61[0]]`, the three of `D_801155AC`) and bits of `D_80098A58`; sets scene flag 0x2B when all three are set. Locals `fx`, `i`, `found`. No name: what the flags stand for is not read |
| st1d `0x8010CDE4` | same | func | kept (MATCHING; step table `D_80114E2C`, state 0, signature checked by `tools/tablecheck.py`): sets a stage object up and makes two kind 0x48 children from the position pairs at 0x188 / 0x190, links them in f0D / f0E of the record and of the object f0C names. Locals `rec`, `child`, `target`, `i`. No name: what kind 0x48 is is not read |
| st1d `0x801045F0` | same | func | kept (MATCHING): step handler with a countdown in the group at 0x328 (f04: 7, 6, 10, 7 frames over states 1-4); state 3 follows the ground height from `func_80048E6C` and snaps back to the position saved at +0x2E when it is more than 0x20 away; state 4 sets bits 0x21 in the group flags. Locals `rec`, `grp`, `dy`. No name: what the object is is not read |

### The sweep86 conversions (m7-sweep86 r1, 2026-10-25): names kept
About 69 overlay functions converted to C by m7-sweep86 (st00, st0e, st11, st13, st15 to st1e) got a block comment and readable parameters and locals (`obj`, `rec`, `fx`, `pos`, `idx`, `mode`; "The naming pass" above). **None is renamed**: each is a per-frame step, state handler or spawn helper of a stage object reached through a handler table whose owner is not read yet, so the one-line behaviour is only as far as each comment says. Their tables and globals keep `D_`; fields keep their offset names. The three Sonnet subagents that wrote the comments did not build; `make check` proves the bytes.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log cd9f8af40..HEAD` | same | func | kept: handlers and helpers of objects whose kind is unknown; the comments say what each does |

### The sweep87 conversions (m7-sweep87 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep87 (st00 TitleCtl handlers and state steps, st05 `func_80125124`, st1a `func_8010C484`, `func_80113E04`, `func_801231A0` and the `text_80124060.c` partner/sub-record family) got a block comment and readable parameters and locals (`obj`, `fx`, `partner`, `sub`, `pos`). **None is renamed**: each is a per-frame step or init of a stage object reached through a handler table or a caller not yet read, so the comments say only what the body shows. Tables and globals keep `D_`.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log ea0e6124b..HEAD` | same | func | kept: handlers whose owner object is not read yet |

### The jointed model drawers (m7-lane6big12 r1, 2026-10-25)
| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80028F90` | `Model_draw_jointed` (was `func_80028F90`) | func | behaviour: MATCHING; draws one jointed model record (the pools func_80028DE0 steps, and the SUPPORT overlay's two command buffers): projects the record's position, drops it outside the depth limit or the screen window unless byte +0 bit 6 keeps it, sets the on-screen bit, picks the near / middle / far block list by depth and, for each joint, turns its matrix and offset through the world matrix into scratchpad 0xC0 and hands the block to func_80029608; locals `col` (the base colour) and `joint_col` |
| `0x8002831C` | `Model_draw_jointed_st17` (was `func_8002831C`) | func | behaviour: MATCHING; Model_draw_jointed's twin that func_80028DE0 calls on stage 0x17 (`Game_stage == 0x17`): the same body with func_800289A0 as the block drawer and IR0 set to the scratchpad address 0x1F8000EC before a joint's own colour; locals as above |
| `0x8002DEEC` | same | func | kept: FUNCTIONAL; the same drawer for the 0x560-byte records func_8002DE5C walks (no flag byte, its own offsets, func_8002E3D0 as the block drawer); the records are not identified, so a name would be a guess; locals as above |
| `0x8002E3D0` | `Model_block_draw` (proposed) | func | behaviour: FUNCTIONAL (test `func_8002E3D0.c`); the block drawer func_8002DEEC hands each joint's model block (a `ModelHead`): projects the vertices into the scratchpad (screen xy 0x100, depth 0x300), adds each front-facing triangle (code 0x24) and quad (code 0x2C) to the ordering table, colour from the scratchpad word 0xE4 (`sxy[-7]`), while the head's `w` is texture state (high half into the CLUT field of `prim[3]`, low half into the texture-page field of `prim[5]`). Renamed when it matches; locals renamed (`nvert`, `texture_state`, `depth`, `prim`, `face`, `vtx_in`, `corners`, `next0`..`next5`) in the naming pass (mainfifth1 r1; `tint` -> `texture_state` in r2, review P3). Proposal only, `include/jointdraw.h` is lane 6's: rename `ModelHead.w` to `tex_state` |
| `0x8003CD4C` | `Actor_turn_action` (proposed) | func | behaviour: MATCHING (m7-mainfifth1 r1, functest dropped); entry 2 of the action table `D_80089FA4`, a state machine on the phase byte +0xA of an actor record: phase 0 sets the angle +0x116 (0, 0x400, 0x800, -0x400 for the facing +0x112 = 0..3) and starts the turn animation (4/5/7/9 by the facing +0x113); phases 1..4 wait for the animation flags, 5 starts the closing animation, 6 clears the state. Name proposed, not yet applied; local `pick` renamed `anim` in the naming pass |
| `include/jointdraw.h` | `ModelHead`, `JOINT_COLOR_WORD`, `JOINT_COLOR_DPCS`, `JOINT_TURN` | type, macros | behaviour: the model block head the three hand on (moved from game_800203A8.c), the colour word of a 5-bit-per-channel halfword at scratchpad 0xE4 and its DPCS, the joint matrix turned into scratchpad 0xC0 |

### m7-farmhits14 r1 (2026-10-25): st04, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st04 `0x801094D8` | same | func | kept (MATCHING; jump table `jtbl_8010019C`): five-state step handler (states 0-3 fall through) of a turning object: starts sound 0x13C at its position unless f0D is 1, sets the target heading f0F = f0B + 0x10 (6 bits), turns f0B a step at a time rebuilding the matrix at 0x18 (as `func_80109754` does) until it reaches f0F, posts f0E through `func_80063BC8`, then waits for bit 27 of `D_80098A58` to clear and resets. Locals `obj`, `rot`, `idx`. No name: what the object is is not read |

### m7-farmhits14 r1 (2026-10-25): st19, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st19 `0x8010DC10` | same | func | kept (MATCHING; jump table `jtbl_8010040C`): the st19 copy of st04's `func_801094D8` (five-state step handler of a turning object; table `D_801182C0` of eight turn angles). Locals `obj`, `rot`, `idx`. No name: what the object is is not read |

### m7-farmhits14 r1 (2026-10-25): st1c, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st1c `0x80102FD0` | same | func | kept (MATCHING): four-state cutscene step of a stage object (camera hold 0x92 above it via `Camera_move_start_scene_hold`, `func_8003A13C` waits, `Camera_move_end_scene_restore`, back to state 0), then the common step `func_80032488` unless state 1 or 3 finished. Parameter `obj`, local `look` (the four-word camera target). No name: what the object is is not read |

### m7-farmhits14 r1 (2026-10-25): st0a, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st0a `0x80111118` | same | func | kept (MATCHING): init of a stage record: sets flags 6, clears the words at 0xC4/0xC8, fills the four words at 0xCC with the 0x88 word through `func_8002F9C4` (index in `f03`), seeds the 0xAC block from `pos`, builds a rotation and a 0x200-scaled matrix, a velocity from the facing `f56`, two random timers, then `func_80111864` and sound 0xF9. Parameter `rec`, locals `blk`, `i`, `vec`. No name: what the record is is not read |

### m7-farmhits14 r1 (2026-10-25): st00, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st00 `0x80115848` | same | func | kept (MATCHING): five-state script step on `entry[8]`, run while scene flag 0x608 is clear: sets the 0x40 player flag, counts D_8011CCE0 to 0x3D, waits for `func_801159F8`, holds actors with `func_8002EE90(0x2FF, ...)`, queues the CD request `D_8011CCC0[(D_80098A58 + 1) & 0xFF]` and finally clears the flag and scene flag 0x608. Parameters `rec`, `entry`, locals `player`, `track`. No name: what the script is is not read |

### m7-farmhits14 r1 (2026-10-25): st05, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st05 `0x8012C344` | same | func | kept (MATCHING): four-state sequence step of a st05 record, the sibling of func_8012C6A0 with message 0x35: counts D_800C1BA0[index].count up to 3, requests messages 2 and index + 3, skips to state 3 when D_80138018 >= 3, then func_8012B8FC resets the record. Parameter `rec`, local `count`. No name: what the record is is not read |


### m7-farmhits14 r1 (2026-10-25): st09, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st09 `0x80102844` | same | func | kept (MATCHING): five-state approach of a st09 record towards the player: a 10 frame ramp grows f46 (fed to func_8002FEA4), state 2 waits for func_8004B414 bit 0x1000, state 3 waits 3 frames and picks a turn step (a third of func_80031BEC's angle), state 4 turns the heading f56 by it and sets flag bit 0 when its 3 frames are up. Parameter `rec`, locals `grp`, `turn_step`; local struct `Stg09Approach` fields `flags`, `timer`, `player`. No name: what the record is is not read |


### The map cell cull (m7-lane6big15 r1, 2026-10-25)
| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80021834` | `Map_cell_cull` (was `func_80021834`) | func | behaviour: MATCHING; for one map cell (x, y, tile) the map walk func_80020BB4 and its quadrant loops Map_scan_columns / Map_scan_rows hand it: sets the point's height from the tile, rotates it with the GTE, drops it outside the depth limit (scratchpad 0x76) or the depth-scaled reach, then sends a negative tile to func_8002196C or sets the tile's bit in one of the two bitmaps at STAGE_CLEAR_LOW_FIRST by depth; locals `mac` (the rotated point), `reach` (the depth over 4, then the reach). The bitmaps' meaning for the drawer is not established, so they keep their memmap name |
| `0x80020A4C` | `Map_window_draw` (applied in m7-mainname3 r1) | func | Initially deferred in m7-solsw6 r1 because its PC fixture and doubles were outside that worker's source pool. |

### The sweep88 conversions (m7-sweep88 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep88 (the st15/st18/st1e init handlers `func_80100FF0`, `func_80101644`, `func_8010227C`, `func_80102A88`, the st1e trigger handlers `func_80102134`, `func_80102940`, st0e `func_80100BAC`, st0c `func_801008FC`, the queued-object runners st04 `func_80101F58` and st09 `func_80100BF0`) got a block comment and readable parameters and locals (`rec`, `entry`, `scene_rec`). **None is renamed**: each is a state handler or runner reached through a handler table whose owner is not read yet.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 56734938b..HEAD` | same | func | kept: handlers whose owner object is not read yet |

### The families13 conversions (m7-families13 r1, 2026-10-25): names kept
`st0b 0x80112004` and its copy `st0d 0x80104444` (956 B, identical asm) got their comment and readable parameters (`rec` the stage record, `aim` the aim sub-record at +0xCC, `entry` / `first` the table entries). **Neither is renamed**: each steps an aim record (the countdown, the next table entry, the move of the record and the player by the entry's position, the hit-word damage taken from the health) but the code does not show what object owns the record or what the table `D_8011BB48` (st0b) / `D_8010DB90` (st0d) holds beyond its 12-byte rows, so any `Subsys_verb_noun` would be a guess. The damage mask is `HIT_DAMAGE_MASK` (the same name and meaning as st05's, acknowledged in `config/pc_lint_acknowledged.yaml`). Fields keep their offset names.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0b 0x80112004`, `st0d 0x80104444` | same | func | kept: the per-frame step of a record with an aim sub-record (table rows of 12 bytes, countdown, deltas from `func_801123C0` / `func_80104800`); the owner object is unknown |
| `st1a 0x80121710` | same | func | kept: sweeps a record along its velocity in f0F one-step segments, spawns an effect record (kind 1) where `func_80049C54` reports the first blocked segment, returns the free step count plus one (caller: `func_801210B8`); the owner object is unknown |
| `st1d 0x801036B0` | same | func | kept: the per-frame step of an object with a state-handler table (`D_80114BB4`): handler call, state change when the done flag is set, countdown that spawns an effect record (kind 5) and frees the linked objects; the owner object is unknown |
| `st1d 0x80104974` | same | func | kept: four-state step (fallthrough switch on the state byte) that ramps f46 over 10 frames, then turns the heading f56 toward the record at grp->f58 in `func_80031BEC` steps of one third of the angle, setting flag 1 when the second countdown ends; the owner object is unknown |

### The sweep89 conversions (m7-sweep89 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep89 (support `func_801DBD78`, st1e `func_801019C0`, st1a `func_801031C8` and `func_801022DC`, st1d `func_80101F08`, st0d `func_80102B14`, st19 `func_801039B8`) got a block comment and readable parameters and locals (`rec`, `target`, `cam_obj`, `init`, `row`). **None is renamed**: each is a state handler or helper reached through a handler table (or called from handlers) whose owner is not read yet.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 0dcb8d178..HEAD` | same | func | kept: handlers whose owner object is not read yet |

### The sweep90 conversions (m7-sweep90 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep90 (st0c `func_80100A40`, st1a `func_80118560`, st0a `func_8010FBD0` and `func_8010F0F4`, st17 `func_80106760` and `func_80108A28`, st00 `func_8010E500`) got a block comment and readable parameters and locals (`self`, `target`, `rec`, `block`, `timer`, `spark`, `new_anim`, `cam_x`, `cursor`). **None is renamed**: each is a state handler, step or helper reached through a handler table or queue whose owner object is not read yet.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 5dc09dfc3..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The sweep91 conversions (m7-sweep91 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep91 (st00 `func_8010DE68`, `func_8010E20C`, `func_8010EBA8`, `func_8010EEA4`, `func_8010EF7C`, `func_80118AE0`, `func_80118FB8`: one-line dispatchers of a handler table indexed by the record's state byte (+0x0A) or f08 (+0x08); st1a `func_80123F24`: an object step) got a block comment and a readable parameter (`obj`, `h`). **None is renamed**: each is a handler or step reached through a table whose owner object is not read yet.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 314143e8a..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The sweep92 conversions (m7-sweep92 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep92 (st00 `func_8010148C`: a title-controller step that puts the sprite object in mode 4; `func_8010E248`, `func_8010EA34`: object state steps that start an animation; `func_8010EC54`: the per-frame step that publishes the record's position to the camera words, an `ObjCall` table entry; st1e `func_801003A0`: a scene-script step that parks the sprite object at a fixed position) got a block comment and readable parameters (`c`, `obj`, `h`/`rec`, `ctl`). **None is renamed**: each is a handler or step reached through a table or a script whose owner object is not read yet.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log affc1c60e..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |
| 0x80108BA4 | `func_80108BA4` (kept) | func | kept: the enemy owner object is not read yet; locals `player`, `tail`, `turn_step`, `wall_hit`, `ground_y`; comment only |
| 0x8010808C | `func_8010808C` (kept) | func | kept: the owner object is not read yet; locals `ground_y`, `dy`; comment only |

### The sweep93 conversions (m7-sweep93 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep93 (st1e `func_801007B8`: a scene-script step that clears the flag 2 of three objects and spawns eleven effect records; st06 `func_80107F24`: a state step of the player record with saved-position set-up; st14 `func_80100580`: a scene-script handler with a 0xFF "done" state; st06 `func_8010EE38` / `func_8011335C`: twin state handlers of a scripted actor that turn it toward the player; st16 `func_80100F68`: a seven-state ramp machine on a halfword at +0xE) got a comment for humans and readable parameters (`ctl`, `player`, `actor`, `obj`); the names stay `func_` (what the objects are is not read yet).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log c62994cab..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The m7-ovlbig1 r1 conversions (lane 3, 2026-10-25): names kept
`st06 0x801197D0` (the seven-slot group step), `st1a 0x80104EC8` (the start-up state machine of an st1a record) and `st05 0x8011DFD4` (the per-frame step of an object that plays the animation table `D_80131A70`) got their comment and readable locals (`rec` the record, `slot` / `link` / `linked` / `back` / `peer` the slot records and link words, `row` / `ticks` the table row and frame counter, `pl` the player block, `at` the effect position). **None is renamed**: the owner object of each is unknown.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st06 0x801197D0`, `st1a 0x80104EC8`, `st05 0x8011DFD4` | same | func | kept: each is a state handler or step whose owner was not seen on screen |
| `st0a 0x8010D6C0`, `st1d 0x80107788` | same | func | kept: the first is the seven-state step beside `func_8010D2F4` (owner not seen on screen); the second is the per-frame wrapper of a slot with the group at 0x328, a twin of st09 `func_80106FCC` (also unnamed) |
| `st00 0x80109BD8`, `st00 0x80109F6C` | same | func | kept: two phase handlers of the +0x4E0 slot, twins of st09 `func_801120A8` (owner not seen on screen) |
| `st0d 0x80101644` | same | func | kept: the start-up state machine of an st0d record (state byte f05); the caller was not seen, so no name |

### The sweep94 conversions (m7-sweep94 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep94 (st1e `func_80100A90`: a scene-script step that clears the flag 2 of nine objects and puts three of them into modes 3, 1 and 2, with `TitleCtl` f4C/f50 named; st03 `func_80101B70`: a scene-flag timer step that advances a two-bit state held in the flags 0x23A/0x23B and hands the matching record rows to `func_8001EB98`) got a comment for humans and readable locals and parameters (`ctl`, `obj`, `last`, `flag_hi`, `sel`, `cnt`); the names stay `func_` (what the objects are is not read yet).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 238874cd9..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The sweep95 conversions (m7-sweep95 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep95 (st13 `func_80106248`: a vertical slide step of a stage object that moves the halfword y at +0x3A by the signed step f0E and ends by a frame count (stages 0xE, 0x14, 0x13) or by reaching the limit f2C; st14 `func_80111FF4`: the start-up step of an effect record that builds its rotation matrix from the heading, moves it 25 units along the heading and saves the position) got a comment for humans and readable locals and parameters (`obj`, `dist`, `new_y`, `rec`, `matrix`); the names stay `func_` (what the objects are is not read yet).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st13 0x80106248`, `st14 0x80111FF4` | same | func | kept: both are steps of records whose owner was not seen on screen |
| `st00 0x80101B9C` | same | func | kept: a step of the title scene controller that spawns effects at frames 0xE6..0x104; params `ctl`, locals `target`, `base_x/y/z`, `at` (the effect spawn point); the effect function and the D_8012243C..4C slots are not understood well enough to name |
| `st1e 0x80102FD8` | `Stg_scroll_sprite_list` | func | proposed (m7-solsw91, FUNCTIONAL): three sprites per row, 18 frames per line, stop at row 0xA5; guarded dead read; own fixture. |
| `st1d 0x80104180` | same | func | kept: a six-state handler of a pushed record (push f44/f46, hit mask from func_8004B414 stored at group +0x5C; 0xF00 bits stop f44, 0x1000 bit advances the state); params `actor`, locals `group` (StgGrp328 view at +0x328), `hit`, `elapsed` (ticks since the countdown f04 started, 3 - f04), `count`, `left`; the object's role was not seen on screen, so no function name |
| `st1d 0x801043B8` | same | func | kept: the mirror of func_80104180 (same six states, push f44/f46 with the opposite sign); params and locals named as its twin (`actor`, `group`, `hit`, `elapsed`, `count`, `left`); the object's role was not seen on screen, so no function name |
| `st19 0x80107DD4` | same | func | kept: the per-frame update of a stage record while it is within 0x1F40 of the player (snapshot pos/fix/rot, state handler from D_80117ECC[f09], animation restart on a new fAC, effect, status word at +0x360); param `actor`, local `tail` (the +0x348 group, local type StgTail107DD4); the record's role was not seen on screen, so no function name |
| `st0b 0x8010BBA0` | same | func | kept: the five-state dash step of the stage record func_8010B914 handles (speed ramp to a limit, fixed-speed turn, slow-down; spawns two kind-1 effects while flag 0x1000 is set); params `obj`, `grp` (new StgDash view of the sub-record at +0x308: flags 0x14, distance 0x1C, limit 0x1E, mode 0x20, turn counter 0x22); the caller now passes grp (it relied on a leftover $a1); what the dash looks like in play was not seen, so no function name |


### m7-farmhits17 (2026-10-26): names kept
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st08 0x80106428` | same | func | kept: per-frame step of a stage object that slides along X in scene state 5 (frees itself past +-0x2BC, advances the scene byte counter from the +0x350 flag word); what the object is was not seen. Locals `obj`, `yaw`, `flag_rec`, `hit_pos`; `D_800C4C52`/`D_800C4C53`/`D_800C4C54` keep `D_` (the scene record's counter, its addend and the scene flags, roles from this function only) |
| `st11 0x80108DA4` | same | func | kept: step table (f09) of a stage event that takes hold of the player (pose 0x34/0x35, marker spun while a button bit is held, gives the player back at step 10); what the event is was not seen. Locals `pl`, `m`, `scale`, parameter `evt`; `W18` macro kept |
| `st14 0x80110130` | same | func | kept: per-frame step of a small object launched away from the player's yaw (hit word f9C, frame-table bytes at 0x96/0x97, blinking colour, ends after 0x1E frames or on a hit with an effect spawned). Parameter `obj`, locals `yaw`, `bit`; the same function as `st0b 0x80110EDC` |
| `st0b 0x80110EDC` | same | func | kept: same as `st14 0x80110130` (own callees func_8011164C/func_80111558/func_801112BC) |
| `st05 0x80126160` | same | func | kept: per-frame step of a stage object that bursts (two pattern copies, a marker, a third copy at its linked record) when its energy f44 runs out or func_8004B414 reports a hit; what it is was not seen. Parameter `obj`, locals `spawn`, `mark`, `fx` |
| `st05 0x80121770` | same | func | kept (MATCHING since m7-fakematch3, unwritten-pad ruling 2026-11-16; functest removed): tilts a stage object to the ground slope (two func_8004920C height samples step apart along x or z add 3 x the difference to the pitch halfword f54, then f4C damps f54); the object kind was not seen, only its one caller func_80120D34. Parameter `rec`, locals `probe`, `dir_bits`, `h_back`, `h_fwd`, `speed` |
| `st05 0x80118090` | same | func | kept (MATCHING): camera cut of a stage object (camera held on the midpoint of f180[0] and the player at bearing - 0x500, then a 0xA8 step D_80138098/D_801380AC and sub = 1 when the player is within 0x80); the object kind was not seen. Parameter `obj`, locals `look_at`, `bearing`, `away_ang` |
| `st05 0x80120F50` | same | func | kept (MATCHING): advance of a stage record along its cell; the sub-record at +0xCC is `StgSubCCCell` (dir 0..3 picks the cell edge). Parameter `rec`, locals `cell` (the sub-record), `side` (+1/-1 from the descriptor bit 0x10) |

See [historical naming note 22](naming-log.md#historical-naming-note-22) in the naming log.

### The names4 stage-object families (m7-names4 r1, 2026-10-27): names kept
Three families of three handlers each, two identical copies in each of 18 overlays (st03-st06, st08, st0a-st0d, st0f-st13, st19, st1a-st1c; 36 functions per family, MATCHING). They are the sub-states of a stage object's "turn to face the player" routine, selected through a per-overlay handler table by the sub-record counter `sub.cnt`. The second copy of each pair sits 0x3E8 bytes after the first and belongs to another table; which objects they drive was not seen, and the two copies in an overlay cannot share one name, so the names stay `func_` and the comment above each function says what is known. Parameter `arg0` -> `obj`; locals (`sub`, `pl`, `delta`) were already named.
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st03 0x80109448`, `st03 0x80109830`, `st04 0x80103A20`, `st04 0x80103E08`, `st05 0x8010ECC4`, `st05 0x8010F0AC`, `st06 0x8010AC0C`, `st06 0x8010AFF4`, `st08 0x80104458`, `st08 0x80104840`, `st0a 0x801062DC`, `st0a 0x801066C4`, `st0b 0x80108B64`, `st0b 0x80108F4C`, `st0c 0x8010457C`, `st0c 0x80104964`, `st0d 0x80106C90`, `st0d 0x80107078`, `st0f 0x80102838`, `st0f 0x80102C20`, `st10 0x80103BFC`, `st10 0x80103FE4`, `st11 0x80102EB8`, `st11 0x801032A0`, `st12 0x801033CC`, `st12 0x801037B4`, `st13 0x8010A7D8`, `st13 0x8010ABC0`, `st19 0x80102738`, `st19 0x80102B20`, `st1a 0x8010AE04`, `st1a 0x8010B1EC`, `st1b 0x80103DA8`, `st1b 0x80104190`, `st1c 0x80101CAC`, `st1c 0x80102094` | same | func | kept: behaviour: sub-state 0 (begin): steps `sub.cnt`, saves the heading f56 in `sub.f4` and the animation byte fAC in `sub.f2`, picks a new animation for the kind f02 with the stage's own helper, sets the turn limit `sub.f6` to an eighth of the absolute angle to the player (`func_80031BEC`, limit 0x800), calls `func_80063BC8` with the position |
| `st03 0x80109534`, `st03 0x8010991C`, `st04 0x80103B0C`, `st04 0x80103EF4`, `st05 0x8010EDB0`, `st05 0x8010F198`, `st06 0x8010ACF8`, `st06 0x8010B0E0`, `st08 0x80104544`, `st08 0x8010492C`, `st0a 0x801063C8`, `st0a 0x801067B0`, `st0b 0x80108C50`, `st0b 0x80109038`, `st0c 0x80104668`, `st0c 0x80104A50`, `st0d 0x80106D7C`, `st0d 0x80107164`, `st0f 0x80102924`, `st0f 0x80102D0C`, `st10 0x80103CE8`, `st10 0x801040D0`, `st11 0x80102FA4`, `st11 0x8010338C`, `st12 0x801034B8`, `st12 0x801038A0`, `st13 0x8010A8C4`, `st13 0x8010ACAC`, `st19 0x80102824`, `st19 0x80102C0C`, `st1a 0x8010AEF0`, `st1a 0x8010B2D8`, `st1b 0x80103E94`, `st1b 0x8010427C`, `st1c 0x80101D98`, `st1c 0x80102180` | same | func | kept: behaviour: sub-state 1 (track): unless f0D bit 6, turns f56 toward the player by at most `sub.f6`; on bit 21 of the window flags `D_80098A58` picks the second animation and steps `sub.cnt`; when `D_800987B0[0]` is 0 aborts (`sub.cnt` = 3, clears `sub.flags` bit 2, first animation again) |
| `st03 0x80109730`, `st03 0x801099F0`, `st04 0x80103D08`, `st04 0x80103FC8`, `st05 0x8010EFAC`, `st05 0x8010F26C`, `st06 0x8010AEF4`, `st06 0x8010B1B4`, `st08 0x80104740`, `st08 0x80104A00`, `st0a 0x801065C4`, `st0a 0x80106884`, `st0b 0x80108E4C`, `st0b 0x8010910C`, `st0c 0x80104864`, `st0c 0x80104B24`, `st0d 0x80106F78`, `st0d 0x80107238`, `st0f 0x80102B20`, `st0f 0x80102DE0`, `st10 0x80103EE4`, `st10 0x801041A4`, `st11 0x801031A0`, `st11 0x80103460`, `st12 0x801036B4`, `st12 0x80103974`, `st13 0x8010AAC0`, `st13 0x8010AD80`, `st19 0x80102A20`, `st19 0x80102CE0`, `st1a 0x8010B0EC`, `st1a 0x8010B3AC`, `st1b 0x80104090`, `st1b 0x80104350`, `st1c 0x80101F94`, `st1c 0x80102254` | same | func | kept: behaviour: sub-state 3 (restore): turns f56 back toward the saved `sub.f4` by at most `sub.f6` (`func_80031D5C`); when the turn is 0, f0D bit 7 is set or the stage's predicate says so, restores fAC from `sub.f2`, sets `sub.flags` bit 1 and f09 = f0D & 7 |

The historical names4 wrapper, dispatcher and countdown notes are in
[naming-log.md](naming-log.md#archived-names4-wrapper-and-dispatcher-notes).

### The farmhits22 conversion (m7-farmhits22 r1, 2026-10-27): name kept
`support 0x801DB800` became C (MATCHING) and got its comment (the naming pass, "The naming pass" above). **It is not renamed**: the effect of its step-0 calls (`func_80017C30(0x17)`, `func_8001D854(0x10)`) and of `func_80016D64` / `func_80019C20` is not read, so a `Subsys_verb_noun` would be a guess. Its step byte `D_801DC20B` and the table `D_801DC138` keep their names (shared with the other Roll-menu steps).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `support 0x801DB800` | same | func | kept: the hand-over from the SUPPORT screen to the picked stage (writes the stage request bytes, runs the stage's first steps, sets the screen result to -1); the helpers it calls are unread |

Three more functions became MATCHING (`ba7aaf632`, typed `StgPosUV` for the size bytes at +0x96/+0x97) and got their comments and readable locals: `shl_05 0x800D8D60` (locals `x`, `y`, `z`, `fx`), `shl_05 0x800D8FEC` and `shl_06 0x800D8E44` (parameters kept). **None is renamed**: what the thrown object is (the stage overlays' shared record family) is not shown by these functions.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `shl_05 0x800D8D60` | same | func | kept: end of the record's flight, display set up from the fixed-point position, an effect record handed to func_800D9450, the record released |
| `shl_05 0x800D8FEC` | same | func | kept: sets the record up for its next placement (display words, position refresh, size bytes, bit 1 of the flags) |
| `shl_06 0x800D8E44` | same | func | kept: throws the record off at a random heading/speed from the player's value, sets display and size bytes, goes on to func_800D8CB8/func_800D8D28 |

`shl_0d 0x800D8988` stays FUNCTIONAL (its MATCHING promotion `dce787774` was reverted in r2: the typed byte-pair sub-record reaches one distinct field, so the D7 ruling is not met). It got its comment and the locals `level`, `new_level`; the byte identity at `423a9d9c3` remains the only equivalence proof (no functest).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `shl_0d 0x800D8988` | same | func | kept (FUNCTIONAL): per-frame step of a lit effect (level ramp, end by func_800D8A6C or the player's timer, sound 0x137); the helpers it calls are unread |

### m7-nearmiss1 (2026-10-26)
`func_80030058` became MATCHING (halfword offset parameters, the swfix20 lead). Named from its behaviour: it builds the identity, turns it about Y by the heading (`RotMatrixY`), applies it to the offset (`side`, `up`, `-forward`, each shifted from a halfword to 16.4) and stores the four-word vector; its callers (`func_8002FEA4`, the player and actor movement steps) name the arguments forward, up and side.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80030058` | `Offset_rotate_y` | func | behaviour: turns the offset (side, up, -forward) by a yaw about Y into the four words at `out`; a negative `forward` flips `forward` and `side` and adds half a turn first. MATCHING. Locals `local`, `rotated`, `turn`, parameters `yaw`, `forward`, `up`, `side` |
| `0x80110AF0` | `func_80110AF0` | func | kept (no honest name yet): applies the hit word at f340 to f6E (see the comment). MATCHING. Locals `group`, `hit`, `damage` |
| `0x80118708` | `func_80118708` | func | kept (no honest name yet): ray step from the record to func_80049C54 / func_80037BB4 (see the comment). MATCHING. Parameter `rec`, local `hit` |


### m7-mainasm2 (2026-10-27)
`func_8005331C` (second-position sibling of `func_80053158`) became MATCHING (`func_8001AA8C`, the SEQ twin of `Sound_command_start_sep`, went back to asm in r2: no device-free form). Function names kept (the siblings are still `func_`; a pair is renamed together once the family is named). Locals only: `func_8005331C` has `pos` (the copy of the fixed-point position at +0x428), `o_pos`, `o_pivot` (o's vectors at +0x1C and +0x34), `turn_back` (the negated angles at +0x5C) and `turn` (the angles at +0x54).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x8005331C` | `Contact_carry_actor_saved_pose (proposed)` | func (proposed) | Code: Actor_frame_update action 3 uses the same carry for the secondary pose at +0x428/+0x438. Overlay callers remain on the address name. |
| `0x8001AA8C` | same | func | kept (MATCHING): starts a plain SEQ for a sound request; twin of `Sound_command_start_sep` (SEP) |
| `0x80043F70` | same | func | kept (MATCHING): the init handler of the stage effect dispatcher `func_80043F34` (comment above it); locals, parameter and fields already named by the earlier pass |
| `0x80065064` | `Save_image_build` | func | kept (MATCHING): packs the save image in `Cd_sector_ring` from Game_work and Player_work (comment above it); PL_WORK gained `f454`/`f474`/`f4F4` for the three copy sources (`f4F4` is the `PlTail` sub-record, 0x100 bytes, whose `words`/`f4FC`..`f4FF` replace the old 8-byte array, so the 256-byte copy reads inside one object; m7-mainmid1-r2); locals `pw`, `gw`, `sv`, `i` already named |

### m7-lane6gap1 (2026-10-27)
`func_800364B0` and `func_80036D40` became MATCHING once their vectors were declared with their real size (`s32 [3]`). Both got their comments and the
locals `step`, `dir`, `target`, `delta` (and `state`, the parameter `check_arg` in `func_800364B0`). The two vectors `D_80097D0C` / `D_80097D18` keep `D_`:
the collision probe `func_80049C54` takes them for its cell list, but what they select is not read.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x800364B0` | same | func | kept: steps a 0x10-byte record that leaves an actor and chases the player (states 0..2, the move probed twice by func_80049C54, func_8005EBD4 on arrival); what the record stands for is not known |
| `0x80036D40` | same | func | kept: steps a 0x14-byte near-object record that leaves the player and chases the object (states 0..1), setting bit 0 of a stored word on arrival; what the record and the bit stand for are not known |
`Nearobj_pick_nearest` became MATCHING (the `&&` / `else if` tail, byte masks). Its locals got the names `actor`, `count`, `nearest`, `nearest_d2`, `byte1`
(the actor's byte +1, which picks the mask and the object bits), `obj_word`, `dist2`, `at`, `here`; the function keeps `func_`: what the near objects
are in the game and what the mask bytes select is not known.
`func_80033A28` became MATCHING (the original's unrolled unpack: three passes of nine words, then the 25th vector, then the root's sign
extension through an `SVECTOR` pointer). Its locals got the names `sets` (the table of frame tables), `frames`, `packed` (the frame copy at
scratchpad 0x180), `out` (the vectors at scratchpad 0x120), `root`, `pass`.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x80033A28` | same | func | kept: unpacks one animation frame (25 vectors of 12-bit fields) to the scratchpad for the actor's skeleton; the record type at its argument is not typed yet, so a subsystem name would guess at its owner |

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x800358F0` | `Nearobj_pick_nearest` | func | Behaviour (m7-mainname1 r1). `func_8003450C` stores the return. Refreshes four chase slots, collects eligible nearby records and returns the closest eligible object through `func_80036294`, subject to the result-change cooldown. |
`func_8004E304` became MATCHING (the head's four reads through one scratchpad base pointer `sp`, which gives the asm's order). Its parameter
`arg1` became `type` (the part type the box-test table passes; not read) and the result local `sides`.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x8004E304` | same | func | kept: the box test in D_8008AA24's slots 0 and 1 (point in box, then which side of the two interpolated edges); which collision shapes the slots stand for is not attested |
`func_8003C88C` became MATCHING (the position copies as `SVECTOR` / `VECTOR` struct assignments, the byte pair at +9 tested as one masked word).
Its locals got the names `result` (the collision result, then func_8004B414's flags), `hurt_state` (the signed byte +0x110), `blink` (the
countdown +0x111, whose bit 1 toggles the draw flag) and `mode_bits` (bits 6 and 7 of +0x174).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x8003C88C` | same | func | kept: the per-frame step of a player-type record (position save, collision test, hurt blink, the two action-table handlers); which records it runs for besides the player is not known |
`func_800371A0` became MATCHING (the 0x28-byte record copies through a byte-aligned struct, which gives the asm's run-time alignment test).
Its parameter `p` became `env` (the 0x28-byte environment record: far colour, fog start, the scratchpad byte); `src` stays.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x800371A0` | `Scene_apply_environment` | func (proposed) | Behaviour (m7-mainname1 r1). Stage entry callers supply the tile texture parameters and fog record. Tile_faces uses D_800BADB0 for UV and texture fields, and tile and model drawers index D_800C0DC0 by depth for fog. Cross-stage callers remain on the address name. |

`func_80040B68` became MATCHING (the 12-byte row struct for D_80089A88 and an s16 request local). Its locals `s4`, `s3` and `s1` became
`kind_a`, `kind_b` (the first bytes of the rows that +0x170 / +0x171 pick) and `held` (the halfword +0x11C, as in `func_80041044`); the
parameter `arg1` became `request`.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x80040B68` | `Actor_try_weapon_request` | func | Behaviour (m7-mainname1 r1, m7-layout1 r1). The action choosers ask this handler to start the normal or special weapon from the held masks or queued request. Weapon indexes +0x171 and +0x170 feed the same normal and special paths in `game_800426F8.c`. Sends accepted requests to `func_80040E00` and clears the queue. The two caller mask forms were measured against the linked PS1 build in m7-layout1 r1. |

### The farmhits24 conversions (m7-farmhits24 r1, 2026-10-27): names kept
Six overlay functions became MATCHING and got their comment, role names for locals and parameters, and (for `func_801189B4`) an `s32` return type. All names are kept: the comments say what each function does to its record, but what the records are in the game (effect, event, object kind) was not seen, so a name would claim more than the code shows.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st06 0x801215CC` | same | func | kept: fills 16 points of `D_8012BB88[f0E]` from `D_8012B954[f0E]` with random and per-point drops; the effect's identity is unknown. Locals `fx`, `point` |
| `st06 0x801189B4` | same | func | kept: spawns six objects round the owner (positions from `f180`, rotations from `f54`/`f56`, `RotMatrixYXZ` plus scale 0x200), returns 0; what the objects are is unknown. Locals `fxrot`, `piece`, `n` |
| `st1a 0x80105598` | same | func | kept: two-step event (steps 0/1); what the event is in the stage was not seen. Parameter `event` |
| `st17 0x8010C1C4` | same | func | kept: step table on `f09`, step 3 waits on `target->f10 < 0x97`, ends with `func_8002FEA4`; the object is unknown. Parameters `obj`, `target` |
| `st17 0x8011A2FC` | same | func | kept: sets `D_800BC7F0` to the address of `D_80122768` and the word at +0xA4 to the address of `D_801227C4`; the purpose is unknown. Locals `pl`, `saved_mode` |
| `st09 0x80115A0C` | same | func | kept: the per-frame step of one st09 object kind (pos copies, rand() noise, handler `D_8011E310[f09]`, scaled matrix, near-object record); the object is unknown. Locals `move`, `kind` (the file-local view `St09Tail8C`) |
| `st09 0x80115BF0` | same | func | kept: per-frame pacing of an object that moves back and forth (`f0A` negated at each turn), states 0/1/2 and the `f0C` angle advance; the object is unknown. Local `sw` |
| `st17 0x80100ACC` | same | func | kept: per-frame step of a stage object with a mode handler `D_8011AEE8[f08]` (called with the object and its 0x328 group); copies pos/fix/rot to their second copies, stores a random halfword in f32E, starts the animation (`func_800322A8`) when fAC differs from fAD else steps it (`func_80032488`), queues the collision test (`func_80051B68`, kind 1); the object is unknown. Parameter `obj`, local `grp` (`&f328`, `grp[3]` is f32E). MATCHING (m7-smallasm1) |
| `st1a 0x8011C790` | same | func | kept: per-frame step of a stage record: pos2 / fix2 refreshed, mode handler `D_80132EF0[f09]`, then the animation request count (f98) in the 0x440 sub-record starts the animation named by f9A / f9B, zero count calls `func_80032488`; the record is unknown. Local `s` -> `sub`; field f9C added to `StgSub440` |
| `st0e 0x801028BC`, `st09 0x8010B084` | same | func | kept: per-tick update of a record that takes hits (hit word at +0x350 taken off f6E, f09 / state / animation chosen, mode handler, sounds 0x159 / 0x15A); the kind is unknown. Locals `tail`, `flags`, `cnt`, `bytes64` (the typed 3-byte view of +0x64, `StgBytes64`; m7-functd7) |
| `main 0x8001F3C8` | same | func | kept: second kind of stage main step (see Stage_main_step; no frame counters); sound id queued from the stage table when changed, then the stage step `D_80089790[stage]` and the player flag tidy-up. Locals `stage`, `entry`, `w` (StepWork view of Game_work), `pl`, `snd` |
| `main 0x80022FD4` | same | func | kept: fills the eleven 0x38-byte records at D_800BBA90 (`TitleRec`) from the halfword tables listed by its argument; a record whose byte at +1 is set also gets its x / y pair copied (`TitleXY`). Parameter `tables`, locals `rec`, `src`. MATCHING (m7-functd7 r2) |
| `st1a 0x8011925C` | same | func | kept: per-frame handler of a foe-type stage object (state handler `D_80132DA0[f08]`, then the 0x200 flag of the 0x440 sub-record set or cleared by `D_800B521E`). Local `sub` (`StgFoeFlags`: `flags.w` = packed flags halfword +0x440 and random halfword +0x442; mask `0x10200` tests flag `0x200` plus the low bit of the random halfword; +0x18). MATCHING (m7-functd7 r2) |
| `st06 0x80117160` | same | func | kept: mode 0 of `D_80125884` (`func_8011710C`'s table), the set-up of one st06 object kind (motion words, +0x440..+0x4CC work fields, scale/colour, descriptor byte +8 to f6E/fB0/fB2, modes 1/6, then `func_80117290`); the object is unknown. Locals `obj`, `desc_value` |


### m7-farmhits25 (2026-10-27)
`st0c 0x8010B064` became MATCHING (farm permuter hit: plain `Tri3` locals, `(char)` on the `f24` store; r1fix: the store orders of cases 1 and 2 are now plain groupings that match, no scheduling comment). Its comment already said what it does; the two table copies got role names.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st0c 0x8010B064` | same | func | kept: set-up of a short effect by sub-type `f3` (the same function as st10 `func_8010EB64`); the effect is unknown. Parameter `rec`, local `fx`; table copies `lifetimes` (`D_801000E4`, read by `f0C`) and `next_f0C` (`D_801000E8`, read by `f0C`) |
| `st10 0x8010EB64` | same | func | kept: set-up of a short effect by sub-type `f3` (the same function as st0c `func_8010B064`); the effect is unknown. Parameter `rec`, local `fx`; table copies `lifetimes` (`D_801002D0`, read by `f0C`) and `next_f0C` (`D_801002D4`, read by `f0C`) |

### The title backdrop (m7-lane6cut1 r1, 2026-10-27)
`func_80013FB8` became MATCHING in its own `-G0` file (D1 amendment 2026-10-27, fourteenth). Its comment and locals (`p`, `g`, `db`,
`bigOt`) came with the cut; the function got a name.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80013FB8` | `Title_draw_backdrop` (was `func_80013FB8`) | func | behaviour: queues the title scene's backdrop (three textured quads, two gradient strips and a draw-mode packet) into the big ordering table and slots 7 / 6 of the display buffer's table, then calls `func_800137D4`; its only callers are title code in `src/main/game.c` (`func_800136B8`, `Title_menu_step`, the Continue object `func_80013CA0` and `func_80013E0C`). MATCHING since m7-lane6cut1 |
| `0x8001456C` | `Title_menu_tabs_draw` (was `func_8001456C`) | func | behaviour: the title screen objects in `game.c` call it every frame of their menu steps with the cursor byte; it queues the menu's tab sprites (the cursor's tab with the highlighted palette row) and a plate into ordering-table slot 2 of the display buffer. MATCHING (m7-retry34c); renamed with `tools/rename.py` |
| `main 0x80064A7C` | `Card_ready_check` (proposal, was `func_80064A7C`; not applied: the name is used by the card functests, `src/pc/cardtest` and `tools/pc/redux_libcard.py`) | func | behaviour (m7-mainsecond3, MATCHING with a goto retry): `_card_info` and the software wait (TIMEOUT 1, ERROR 3), for a NEW card the hardware flush, `_card_clear` and wait, then `_card_load`, `VSync(72)` and the software wait: IOE 0, NEW 4, else 3; called by the `Card_file_*` functions |

`func_80025874` (m7-mainuntried2) got its comment and readable parameter (`block`, the model block) and local comments ("The naming pass" above). **Not renamed**: it is the tile-map sibling of `func_80023E1C` (a ModelFn that walks a block's 8-byte entries through `func_80025900`), but what the entries draw on screen was not seen. `i` is the head word first and then the counter, as in the sibling (the reuse is what gives the asm's register order).

### m7-statefam1 (2026-10-28)
Four cursor-menu steps (FUNCTIONAL in r1; three MATCHING since the -G0 cut and r2, `Dbg_menu_step_headgear` FUNCTIONAL again since r3: its only matching forms use a constant-in-a-local device) in `game_80063058.c`; their purpose was unconfirmed at the time of the conversion. Types in `include/dbgmenu.h` (`DbgMenuRec`, `DbgMenuSub`) and `include/cornerrec.h` (`CornerRec`, shared with `func_800425FC`).

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x800638D8` | `func_800638D8` | locals | D_8008DBE0 slot 4 and two size rows at D_8008DD38; the affected object is unverified. Added a short comment and cursor locals. |

### m7-mainretry2 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8001E6C0` | same | func | kept: starts the scene camera's move to a target position (mode byte 3, rates cleared, current position and angles saved as the start); what the camera state's other words hold is open. Parameters `to_x`, `to_y`, `to_z` (the target position; `D_800A39A0..` is the camera position it copies as the start); short comment |

### m7-maineleventh1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8005D8C4` | same | func | kept: starts or restarts the cursor state machine of D_800BBD85 (the menu is unknown). Parameter `restart` (was `force`), local `state`; comment shortened. |

### m7-maintenth1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x80047DD8` | same | func | kept: once the step test `func_800482A8` is false, flags the record (flag 0x20), fills eight (slot, yaw) pairs with a random yaw near the player's and requests sound 0x8D; what the record is stays open. Parameter `rec` kept; `pl` -> `player`, `sp` -> `ys`; type `SlotPair` -> `YawSlots` (`a`/`b` -> `yaw`/`slot`, 0x20 bytes at record +0x28). m7-maintwentieth1 converted it in parallel (`s16 *ang` form); this typed form was kept at the lane3 merge |

### The two-quad overlay (m7-cut80014394 r1, 2026-10-28)
`func_80014394` became MATCHING in the -G0 file `game_80014394.c` (D1 amendment 2026-10-28, sixteenth). Its locals (`prim_ptr`, `p`, `db`) came
with the cut; its comment now says where it is called from.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x80014394` | same | func | kept: the only caller is state 3 of the title object in `src/main/game.c`, right after `Title_draw_backdrop`; it queues two textured quads (y 0xB0..0xC0 and 0xD0..0xE8) of the menu page, but what they show is not known, so no name. MATCHING since m7-cut80014394 |

### m7-mainthirteenth1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x80068388` | same | func | kept: steps the actor record's sub-record at +0x28 through five states keyed on the counter word at +0x10 (0, 0x3E, 0x52, 0x79, 0xD2); the halfwords it fills at +0x18E..+0x21E are 15-bit colours (0x2108, 0x2D6B) of what, not known, so the fields keep their offset names (`h18E`, ...). |
| `main 0x8003E4A8` | same | func | kept: the phase-0 direction (+0xB, 1..8) and what the pool record from `func_80031618` is for are not known; cmd/rec names follow the neighbours in game_8003BE40.c. |

### m7-mainninth2, m7-mainseventh1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x80063C30` | same | func | kept (FUNCTIONAL since m7-mainseventh1-r2: the read D_800987B1[-1] is undefined C): steps the two-phase request that `func_80063BC8` posts in `D_800987B0` (active byte, flags, phase 0..3, two arguments for `func_80053A08`) on the first player's record; what the request is for is not known, so no name. Local `st` renamed `req`, short comment added; the absolute read of the active byte and the `[]` extern `D_80098A58` carry their figures in the source. |
| `main 0x80017C30` | same | func | kept (MATCHING, m7-mainninth2): starts a screen fade (mode, time and rate from `D_80097A44`/`D_80097A48` by request, or a mode-2 hold with sub-mode `D_80098A69`) and builds the two full-screen TILEs and draw modes; callers pass codes whose meaning is not settled, so no name. Parameter `req`, locals `buf`, `tile`; comment shortened to three lines |

### m7-maintwentyfirst1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x80018850` | `Load_screen_expand_ring` | func | Behaviour (m7-mainname1 r1). Slot 3 of `D_800821BC`, dispatched by `Load_screen_task`. Sets up the sine/cosine table and 32 quads per buffer, grows the ring four pixels per frame, then enables the fade overlay and advances the step. |

### m7-mainfourteenth1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x8005D574` | same | func | kept (m7-mainfourteenth1, MATCHING): the four-argument twin of `Hud_row_take` (same row search, same stores, but it leaves the row's word +0x10 alone). No caller was found in `src/`, so no name is proposed: its purpose is not evidenced. Comment and loop counter (`n`) named |

### m7-maintwentieth1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x80047DD8` | same | func | kept (m7-maintwentieth1, MATCHING): a handler of the `D_8008A724` table (entry 0), purpose not evidenced beyond what the body does (eight angles around the player's rot.y plus a random 0..255, then call func_8001A008(0x8D,0,0)), so no name is proposed. Locals `player`, `ang` (the angle slots at +0x28), `jitter`; comment added. |


### m7-cut80012988 r1 (2026-10-28)
| Address | Kept name | Kind | Source |
|---|---|---|---|
| `main 0x80012988` | same | func | kept (MATCHING, no -G0 cut needed): a memory-viewer cursor step (second pad `D_800C0D8E`: subtract/add 8 * step, range-checked in RAM or the scratchpad); the viewer that calls it is not read, so a `Subsys_verb_noun` would be a guess. Parameter `cursor`, locals `saved`, `step`; the limits are `PS1_KSEG0_CURSOR_LIMIT` / `PS1_SCRATCH_CURSOR_LIMIT` in `memmap.h` |

### m7-d1lane1-r1 (2026-10-28)
| Address | New name | Kind | Source |
|---|---|---|---|
| `main 0x8001C95C` | `Cd_supervise` | func | `Cd_` prefix of the loader's CD code (`Cd_state_seek`, `Cd_pause_drive`, ...); named for what the body does and where it is called: once per frame from `src/main/game.c`, it resets the drive after an error, polls the status while a ranged read runs, then runs the current request's state handler. No Capcom name attested. |

### m7-stageasm4 r1 (2026-10-28): st19, names kept
| Unit addr | Name | Kind | Source |
|---|---|---|---|
| st19 `0x80111458` | same | func | kept (FUNCTIONAL; functest `st19_func_80111458`): f10 state handler of a stage record (cases 0, 0xA, 0x32, then nudges `savedPos.z`); locals `rec` and `pl`, param `h`. No name: what the record is is not read |
| st19 `0x80110630` | same | func | kept (FUNCTIONAL, 1 line off): wait step that runs the fA4 table callback; param `rec`. No name: purpose not read |
| st19 `0x80109A38` | same | func | kept (MATCHING since m7-retry8b; st17 `0x801105F8` is the same body): fills four GPU code-0x2E packets from the record's quads (`St19QuadRec`) and the u/v table `D_80118044`; param `rec`. No name: what the packets draw is not proven |
| st19 `0x80111B1C` | same | func | kept (FUNCTIONAL, 20 lines off): copies a four-halfword table entry into D_800C3560 and neighbours; params `idx`, `flag`. No name: purpose of the block not read |
| st19 `0x80114E60` | same | func | kept (FUNCTIONAL, functest `st19_func_80114E60`): switch on the scene word `D_800C4C58` that calls `func_800322A8` and/or `func_80114FC4` with the sub-record at +0x4E0; param `rec`. No name: what the scene numbers stand for is not read |
| st19 `0x80114E60` | same | func | MATCHING (m7-stagesingle3 r5, typed sub-record ruling b): param `rec`, local `ent` (the St19Ent sub-record at +0x4E0, passed to `func_80114FC4`); comment rewritten. Still no name: what the stage ids stand for is not read |
| st19 `0x80107724` | same | func | kept (MATCHING): init step of a stage record (copies position to the saved copy at 0x348, clears state bytes, bumps f08); param `arg0`. No name: what the record is is not read |

### m7-stageasm1-r1 (2026-10-28)
| Address | New name | Kind | Source |
|---|---|---|---|
| `st1a 0x801289F4` | `Stg_fx_spark_init` (proposed; also st13 `func_80104B68`) | func | behaviour: resets a new spark effect record (state 1, shade 0x80, random f41 0..3 picks the f22/f23 colour pair, copies f1C/f1E/f20 to f38/f3A/f3C) and starts the 0x20-frame motion via `func_800341BC`. MATCHING; the rename waits (it needs the four steps in both overlays, and the data table that points at it). Locals renamed (`fx`). No Capcom name attested. |
| `st1a 0x8012A118` | `Stg_fx_init_sprite` (proposed) | func | behaviour: sets state bit 2, loads the two texture words from `D_80138E10/E12` (index f03 low nibble, f0D), colour `0x02808080`, sets f18/f20/f28 to 0x1000 and then clears their low halfwords (they end 0), picks a frame index for `func_8002F9C4` (low nibble of f03 kept when 4..6, else 4 or 5; +2 when f0E is 0, so 6 becomes 8), and calls `func_8001A050(0xA1, &f38)` when f0C is set. MATCHING; rename waits (symbols file and data-table steps). |
| `st0e 0x8010E8A0` | (name kept) | func | comment + names: `arg0` -> `rec`, `i` -> `slot` (zone slot 0..5 whose D_80110C90 box accepts the player position); MATCHING. No rename: the owning subsystem (trigger zones, shared with st0e `func_8010EA14`) is not understood well enough. m7-stagesingle4 r3: MATCHING again with its data-count shifts as `PS1_SRAV`; the comment names `D_800C1C84` as the zones-done mask (bit f0C set by `func_8010EA14`); still no rename. |
| `st0e 0x80104624` | (name kept) | func | comment + names: `arg0` -> `rec`, `s1` -> `hit` (the +0xC4 bounce/hit block), `s2` -> `blk`, `c` -> `ch` (colour bytes +0x64..+0x66), `col` -> `tint`, `v` -> `floor_y`; MATCHING, same body as st1d `func_8010A570`, st13 `func_8010E83C`. No rename: the drifting-object family is shared by six overlays and not yet understood well enough. |

### m7-stageasm16-r1 (2026-10-29)
| Address | New name | Kind | Source |
|---|---|---|---|
| `st0a 0x80104740` | (name kept) | func | comment + names: `arg0` -> `rec`; MATCHING (f110 stored before the f328 mask in state 0, no local needed). No rename: what the two partner objects at +0x364/+0x368 are is not read. |
| `st0a 0x80108478` | (name kept) | func | comment + names: `row_ptr` -> `row`; params `actor`/`kind`/`entry_val` and locals `rec`/`table`/`entry` were already readable. No rename: the record's owner (what the table of 3/6 rows of 8 entries drives) is not read yet. |
| `st18 0x80101CE8` | (name kept) | func | comment + names: `arg0` -> `rec`, `sp10` -> `words`, fields `f0C`/`f0D`/`f1C` -> `tick`/`step`/`key`. MATCHING (the unused `sp20` is the frame slot of the st1e/st17/st02 siblings). No rename: what the 4x4 stepping animates is not read yet. |
| `st16 0x801003D8` | (name kept) | func | names: `p` -> `flags`, `v` -> `cleared` (the comment was already there); `rec` is reused for the f24 record as the asm does. MATCHING. No rename: what the record at f24 and the byte at f28 belong to is not read. |
| `st14 0x8010CB98` | (name kept) | func | comment + names: `arg0` -> `rec`, `sel` -> `turn_sel`. MATCHING. No rename: what the wandering record is (an NPC or a creature) is not read yet. |
| `st09 0x801106F0` | same | func | kept (MATCHING): per-frame step of a stage record (owner not seen on screen), state 1 tests the player against three s16 rects (`D_8011E1B4`, `D_8011E22C`, `D_8011E1C0`, now declared `s16[4]` x/z/w/d) and picks f09/f0D, uses `func_80031DCC` for the angle test, else moves the record and resets it outside its own rect. Twin of st00 `func_80108220` (not converted here). Locals renamed (`player`, `tail`, `dist_x`, `dist_z`, `ground_y`). |
| `st09 0x8010CDEC` | same | func | kept (MATCHING): per-frame step of a stage record, identical code in st0e `func_80104624`, st13 `func_8010E83C`, st14 `func_8010AF40` and st1d `func_8010A570` (carried over from the st1d C). Locals renamed (`p348`, `p0C4`, `chan`: byte pointers into the record at +0x348, +0xC4, +0x64). |
| `st13 0x8010E244` | same | func | kept (FUNCTIONAL + functest): colour fade step of a stage record, same function as st14 `func_8010A948`, st09, st0e, st1d copies. Comment added; local `b` renamed `fade` (the `StgBytes64` view of +0x64..0x66: red, green, blue-step counter). Name left `func_` until the family is renamed together. |
| `st13 0x8010E30C` | same | func | kept (FUNCTIONAL + functest): turn step (`f56` += `func_80031BEC` result, `state = 0` when `fA7 == -1`) plus the colour fade of `func_8010E244`; same function as st14 `func_8010AA10`, st09 `func_8010C8BC`, st0e `func_801040F4`. Comment present; locals `fade` (`StgBytes64` view of +0x64..0x66) and `turn`. Name left `func_` until the family is renamed together. |
| `st13 0x8010DEF4` | same | func | kept (FUNCTIONAL + functest): fade step (state 2: packs the +0x64..0x66 bytes into `f15E`, steps them) plus the `fA7 == -1` exit, after a `func_8010D928` call while `fA6 == 0`; same function as st14 `func_8010A5F8`, st09 `func_8010C4A4`, st0e `func_80103CDC`, st1d `func_80109C28`. Comment present; locals `fade`, `group`, `flags`. Name left `func_` until the family is renamed together. |
| `st13 0x8010D928` | same | func | kept (FUNCTIONAL + functest): turn and move step (`f56` += `func_80031BEC` result, then `func_8002FEA4` by `f44`); state 2 with mode word `0x60000` counts `padCB[0]` (+0xCB) up to 0xB4, then clears it and sets `f09 = 1`; the 60 B `func_8010D9F8` is its tail (split cut, stays ASM). Comment present; params and locals already readable (`rec`). Stageasm49 retry retained the proposal and readable `rec` parameter; name left `func_` until its callers (`func_8010DEF4` and the family copies) are renamed together. |
| `st13 0x80114BC8` | same | func | kept (MATCHING): init step that spawns three type-0x11 objects at the (x, z) pairs of the table at 0x80118C54 and keeps their addresses in 0x80118D50..58; params and locals renamed (`stage`, `slot`, `obj`); the name stays `func_` until its callers or copies are renamed |
| `st13 0x80100CA0` | same | func | kept (FUNCTIONAL + functest since m7-stageasm18 r2; the permuter's MATCHING form held a D7 address local): per-frame actor update (saves pos/fix/rot to the `*2` copies, stores 1 or `func_8003648C` of the +0x4E0 sub-record at +0x4F0, runs the `D_80117518[f09]` state handler, then `func_8010103C`, `func_80100FA4` unless `f08 == 2`); local `r` renamed `res`; the name stays `func_` until its callers or copies are renamed |
| `st13 0x80101A84` | same | func | kept (MATCHING): if `fA7` is set, `func_800322A8(rec, 0xD, 0)` and bump the byte at +0x0A, else `func_80032488(rec)`; the name stays func_ until its callers or copies (st1a 0x80117658) are renamed |
| `st13 0x8010405C` | same | func | kept (MATCHING, typed `StgSubCC *sub`, `f0A` = +0xD6 split out of `pad08`): steps the angle f56 by 0x40 toward the target at +0xD6, f54 by 0x20 toward 0, or calls `func_80103A4C` when f56 has reached the target; the name stays func_ until `func_80103A4C` is understood |
| `st13 0x80103B44` | same | func | kept (FUNCTIONAL + functest): turn the actor toward its target bearing (`func_80031F84`) and start the move (`func_8002FEA4`); the name stays func_ until the bearing record at +0x100 is understood |
| `st13 0x8010EC98` | same | func | kept (FUNCTIONAL + functest): start animation 0xD or 0xE by `f1DA` bit 0 and reset the actor's state fields; the name stays func_ until the animation numbers are understood |
| `st13 0x80107340` | same | func | kept (FUNCTIONAL + functest): takes scene flag 0x605/0x606/0x604 by `f05`, plays sound 0x11E if it was clear, then resets f2C, f09, f0B; name stays func_ until the flags' meaning is known |

`st05:func_8011061C` and `func_8011070C` (both MATCHING since m7-stageasm21): the two counter-driven mode handlers of `D_80131344` take `(obj, scene, group)` like their siblings (the object, the scene record, the counter group at +0x348); `func_8011061C`'s `arg0..arg2` became these, with `ang` for the halfword f08 and `c` for the count. Names of the functions themselves are kept: the roles are read off the field offsets only.
| `st17 func_8010A7E4` | `func_8010A7E4` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm9): `arg0` -> `obj` (StgRec). Behaviour: while f09 != 3, the first of the eight 8-byte entries of `D_80122AC8` with a nonzero low 24 bits is taken off the life f6E, sound 0xA0 is requested, f15E set to 0x7FFF, and `func_8010B68C` runs when the life is 0 or less. |
| `st17 func_80100E5C` | `func_80100E5C` kept (no honest name yet) | func | MATCHING (m7-stageasm9): `arg0` -> `rec` (StgRec), `arg1` -> `obj`. Behaviour: for the three 8-byte hit entries at obj+0x3C it calls `func_800341BC` with the entry slot at +0x24 and clears the hit word. |
| `st17 func_8011696C` | `func_8011696C` kept (no honest name yet) | func | MATCHING (m7-stageasm9): `arg0` -> `st` (StgRec). Behaviour: scroll animation of the 12-byte records at STAGE_IDX + 0x10 driven by the counter `D_800C1C86[0]` (first call -0x200 offset, then +0x40 per call, wrap at 0x200). |
| `st17 func_801033E4` | `func_801033E4` kept (no honest name yet) | func | MATCHING (m7-stageasm11). Behaviour: zeroes the Stg17Sub308 block at +0x308 (f0C = -1), copies byte 0xA of the `D_80098844[rec->f02]` entry to f08 and byte 0xC << 4 to the record's f6E/fB0/fB2, sets flag bit 2, f78 = D_8011B054, words +0x158/+0x15C set. `D_80098844` is a pointer table word read as `PS1_P(u32, ...)[idx]` (st05 `text_8010AECC.c` form). |
| `st17 func_8010A884` | `func_8010A884` kept (no honest name yet: what the eight near objects stand for was not seen) | func | MATCHING (m7-stagesingle3 r4: the clear indexed by `i << 3`; functest kept). Parameter `obj` (StgRec), counter `i`. Behaviour: eight rounds, each clears the first word of an 8-byte entry of `D_80122AC8`, copies the object's vector `+0x180 + 8 * D_8011BCF0[i]` into `D_80122A88`, and calls `func_800341BC` (near-object table) with the halfword `D_8011BCF8[i]`, the object's byte f01 and the entry (argument 0x80 except in round 0). |
| `st17 func_80118578` | `func_80118578` kept (no honest name yet) | func | MATCHING since m7-retry8b (FUNCTIONAL in m7-stageasm9), naming pass done (m7-stageasm11): comment, `v` -> `flags`, `pl` -> `player`, arg0 -> `stg`. Behaviour: on `f10 == 0` clears bit 1 of the flag byte of the player, of the `f28` object and of the `f24` object, resets D_800B55F8, and issues two func_8001EAE8 calls and a func_8011896C(D_800C3558, 1) request; on `f10 == 1` takes a pool slot with func_800316BC and initialises its bytes +0, +2, +0xF. |
| `st17 func_8010D908` | `func_8010D908` kept (no honest name yet) | func | MATCHING (m7-stageasm11, 396 B): comment, `ctr`/`sel`/`base`/`y`/`flags` locals. Behaviour: sibling of func_8010D6EC on the same counter record; at state 0 saves pos.y into +0x1C and clears +0x18, then +0x18 counts to 0x100 (func_8010EFC8 on every 24th step below 0xC0, func_8010ECD4 at the wrap) and pos.y = +0x1C + a table wave. |
| `st17 func_80113234` | `func_80113234` kept (no honest name yet) | func | MATCHING (m7-stagesingle3, s16 offsets; functest `st17_func_80113234` kept; FUNCTIONAL since m7-stageasm11). Locals `self` (the handler's record), `rnd`/`rnd16` (the rand() word and its s16 copy), `dx`/`dz` (s16 offsets, the StgPos coordinate type). Behaviour: effect handler; every fifth frame spawns a record at the position stored at +0x44, jittered by one rand() word (x, z signed 9-bit, y raised by 0x400 less a byte); calls func_80031988 after 41 frames. |
| `st17 func_801136C4` | `func_801136C4` kept (no honest name yet) | func | MATCHING (m7-stagesingle3, s16 offsets; functest `st17_func_801136C4` kept; FUNCTIONAL since m7-stageasm11). Locals `self` (the handler's record), `rnd`/`rnd16` (the rand() word and its s16 copy), `dx`/`dy` (s16 offsets, the StgPos coordinate type). Behaviour: twin of func_80113234 with the jitter on x/y and z lowered by 0x280 less a byte; calls func_80031988 after 51 frames. |
| `st17 func_80113894` | `func_80113894` kept (no honest name yet) | func | MATCHING (m7-stagesingle3, typed {x, z} offset table; FUNCTIONAL before for a parked stride 2 (D4) and a single-use `pz`; no functest, byte identity is the proof). Locals `fx` (the record as StgFx), `obj` (func_80036294(f0C)), `in`/`out`/`mtx`/`pos` (offset, transformed point, slot matrix at +0x1E8 + f0D * 0x20, slot position at +0x180 + f0D * 8). Type `St17FxOffset` {u16 x; u16 z;} for `D_8011C2A4` (the former D_8011C2A4/D_8011C2A6 pair, lhu loads); the global keeps its D_ name. Behaviour: effect init, places the effect on a slot of the entry. |
| `st19 func_801046A0` | `func_801046A0` kept (no honest name yet: which object fires was not seen) | func | MATCHING (m7-stagesingle3 r3, store-order ruling 2026-11-01; no functest, byte identity is the proof). Parameter `h` -> `obj`, locals `rec` (the StgRec view), `work` (`StgSt19Sub` at +0x2C8), `offset`, `slot` (byte +0x34F), `side`, `point` (f180 index), `shot`, `angle`; fields `StgSt19Sub.f7C` -> `timer`, `f87` -> `volleys`. Behaviour: every 6 frames sound 0x1B3 and, per side with hp above 0, a moving record (a shot) from f180[3] or [1] offset and aimed by the D_80117A14 row; 12 volleys, then a 0xB4-frame rest. |
| `st16 func_801006A8` | `func_801006A8` kept (no honest name yet: which scene step it drives was not seen) | func | MATCHING (m7-stagesingle3 r4, store-order ruling 2026-11-01; functest kept). Parameter `h` kept; local `scene` (main's scene record D_800C4C48, byte +0xA). Behaviour: waits for the player, starts CD load 0x20010010..12 picked by rand() (D_8010E050), waits for it, two frames, then per frame func_80100668 + main updates; in state 0xA fills the D_800C356x request block and calls Cd_enqueue_2(0, 1, 0). |
| `st17 func_80114060` | `func_80114060` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm14, functest `st17_func_80114060`): comment and names set in the FUNCTIONAL commit. Behaviour: 12-quad sphere effect. |
| `st17 func_80111AB8` | `func_80111AB8` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm14, functest `st17_func_80111AB8`): comment (burst/walk slot initialisation) and names (`rec`, `slot`; register-choice figures in `docs/hard-m7-stageasm14.md`) completed in the `[sym]` commit of m7-stageasm14-r2. Behaviour: spawns the burst (f03 0/1) or walk (f03 2) effect slot. |
| `st17 func_80115C24` | `func_80115C24` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm14, functest `st17_func_80115C24`): comment and names (`owner`, `pool_rec`, `level`) completed in the `[sym]` commit of m7-stageasm14-r2. Behaviour: pool-slot setup that takes slots from the two pools and a HUD row. |
| `st17 func_8010B68C` | `func_8010B68C` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm11 r2, functest `st17_func_8010B68C`): `arg0` -> `obj` (StgRec), `sp18` -> `point`, `cur` -> `cursor` (StgCursorFx). Behaviour: start of the cursor effect group; four pool records at effect points, addresses kept at +0x504..0x510. |
| `st00 func_80117D80`, `st02 func_80104AB8` | kept (no honest name yet; st16 `func_801024B8` is the third copy and keeps its name for now) | func | MATCHING family (m7-stageasm19): `arg0` -> `fx`, `src` -> `parent`, inner `fx` -> `child`, `mtx` -> `yaw_mtx`, `rx`/`rz` -> `off_x`/`off_y`; tables `D_8011CE10/11` and `D_80107AC4/5` kept. Behaviour: effect step that rotates its offset by the parent's yaw, follows the parent and spawns a child every 4th call. |
| `st00 func_80114460` | `func_80114460` kept (no honest name yet) | func | MATCHING (m7-stageasm19): `i` -> `slot`, `p` -> `row`; the state/f0B clear uses the `StgStateHw` view. Behaviour: sets f08 = 1, clears f09/state/f0B, clears f8 of every row in every table of `D_8011CC9C`. |
| `st00 func_80112F70` | `func_80112F70` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm19): `w` -> `mat`, `act` -> `actor`. Behaviour: record matrix at 0x18 = RotMatrix of 0x400 about x, position from the slot-0 actor halfwords at 0x180..0x184 (x less 0x14), f40 = 0x02808080. |
| `st08 func_80101604` | `func_80101604` kept (no honest name yet) | func | FUNCTIONAL (m7-stageasm25, functest `st08_func_80101604`): `arg0` -> `rec` (StgRec), `obj` -> `slot`, `cnt` -> `frames`; `D_800C4C54` kept (frame counter, scalar in `text_80102498.c` made `[]` to match xdecl). Behaviour: counts frames; at 900 sets f04 = 6; every 300 frames takes a pool slot; narrows the button masks `D_800C0C26/2A` to the pad bits and clears the left/right bits on a stick over +-0xC8. |
| `st08 func_801082F0` | `func_801082F0` kept (what scene it is was not seen on screen) | func | FUNCTIONAL (m7-stageasm25 r2; functest `st08_func_801082F0`): `arg0` -> `rec`, `slot` -> `target`, `vec` -> `cam`. Behaviour: 4-state camera scene on `rec->state`: hold the camera on the record `func_80107FF8` returns and clear flag 2 of the player and `rec`; start `func_80063BC8`; restore the camera and flag 2; reset the animation bytes +0x358..+0x35A and end the scene. |
| `st08 func_8010A418` | `func_8010A418` kept (ground-slope tilt, no better name attested) | func | MATCHING (m7-fakematch3, unwritten-pad ruling 2026-11-16; functest removed; FUNCTIONAL since m7-stageasm25 r2), derived from st05 `func_80121770`: `rec`, `step`, `probe`, `dir_bits`, `h_back`, `h_fwd`, `speed`. Tilts the record pitch f54 to the ground slope sampled by `func_8004920C`. The st06 copy `func_8011CEB4` is still ASM. |
| `st08 func_80109BF8` | `func_80109BF8` kept (cell-track mover, no better name attested) | func | MATCHING (m7-stageasm25), the st05 `func_80120F50` form carried over: `arg0` -> `rec`, `cell` is the sub-record at 0xCC (`StgSubCCCell`), `side`, `cdir`. Advances fDE by speed; past 0x400 it moves to the next cell and sets pos/f1C/f24; otherwise calls `func_80109FBC`. The st06 copy `func_8011C694` is MATCHING (m7-stageasm35). |

### Main model helpers (m7-mainbig3, 2026-10-29)

FUNCTIONAL proposals; symbols stay unchanged. No global or field was renamed:
these helpers use scratchpad state and existing typed views. Local names describe
face/UV words, depth/clip results, grid corners and primitive links.

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80026B04` | `Model_draw_entry_grid` | func (proposed) | behaviour: draws the packed face/UV entry passed by func_8002694C and func_80026A78; projects, culls and links textured quads, calling func_8002466C for subdivision. FUNCTIONAL; its own assembly-model test |
| `0x8002626C` | `Model_emit_grid` | func (proposed) | behaviour: projects scratchpad quad subdivisions, emits textured quads/triangles, links the primitive chain into the scratchpad OT slot and returns the last quad's PS1 address. FUNCTIONAL; caller path unidentified |
| `0x800289A0` | `Model_draw_block_bounded` | func (proposed) | behaviour: Model_draw_jointed_st17's ModelHead block renderer; projects vertices and links textured triangles/quads only when their depth slot is below 0x800, retaining reserved space and coordinate writes for rejected faces. FUNCTIONAL; boundary rows and assembly model |
| `0x800477A0` | `Effect_step_scale_fade` | func (proposed) | behaviour: func_800476A4 dispatches this through D_8008A718; advances halfword velocity and scale, applies the low-nibble fade rule, updates state bytes and rebuilds the matrix before RotMatrixY. FUNCTIONAL; effect kind unknown. Locals: rec, mode, grey, speed, size, colour, matrix; globals and fields unchanged |

### The m7-mainbig2 conversions (lane 6)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80056D10` | `Moji_cmd_B8_answer_list_build` (was `func_80056D10`) | func | the scheme of the message script engine (`Moji_cmd_XX_what`, XX the opcode): the command table `D_8008A91C` holds it at opcodes 0xB8 and 0xBE (slots 0x8008ABFC and 0x8008AC14 of the data, read from the asm's `.data`); it fills the answer list `D_800BE2F8` (the list `Moji_cmd_DF_answer_list_clear` empties) with the entries of list `D_80098850` whose scene-flag bits say so. FUNCTIONAL; renamed with `tools/rename.py` (the functest moved with it). Its locals already had role names (`first`, `seen`, `known`, `entry`, `cnt`, `text_base`, `text_pos`) |
| `0x80057FF8` | `Moji_cmd_CE_name_entry` (was `func_80057FF8`) | func | the same scheme: the command table `D_8008A91C` holds it at opcode 0xCE (slot 0x8008AC54, as `include/mojislot.h` already said); the pad cycles the characters of a name held in the 3-byte cells before the parse position through `D_8008D0AC`, and the commit writes them to the record `D_800C1B94[D_800989D4]`. FUNCTIONAL; renamed with `tools/rename.py` (the functest moved with it). Locals `buttons`, `i`, `ret`, `cur`, `len` already had role names |
| `0x80059E74` | `Moji_cmd_E9_number_entry` (was `func_80059E74`) | func | the same scheme: the command table `D_8008A91C` holds it at opcode 0xE9 (slot 0x8008ACC0 of the data, read from the asm's `.data`); the digit twin of `Moji_cmd_CE_name_entry`: the pad cycles the digits held in the 3-byte cells before the parse position and their value goes to `D_800987E0` (the st06 shop reads it). FUNCTIONAL; renamed with `tools/rename.py` (the functest moved with it). Locals `i`, `ret`, `lim`, `cur` already had role names |
| `0x80045CE8` | `StgFx_spray` (was `func_80045CE8`) | func | descriptive: sprays up to 16 StgFx records from the pool (`func_80031618`) round a position at the angle steps of `D_80097E7A`, type and speed from tables, the `+0x44` entry picked by four odds bytes; its only caller `func_80047354` sprays 3 from a record's `+0x38` position. FUNCTIONAL; renamed with `tools/rename.py` (the functest moved with it). The odds copy local is `odds_v` |

### m7-stageasm7-r1 (2026-10-29)
| Address | New name | Kind | Source |
|---|---|---|---|
| `st1d 0x8010F180` | locals `ext`, `ctl`, `chan`, `color`, `red`, `green`, `blue`, `ground_y`; the function keeps its name | locals | behaviour: the +0x64..+0x66 bytes are 5-bit colour channels folded into f15E; `func_80048E6C` is compared with `pos.y`. Same function as st1d `func_8010A570` (f44 0x80 instead of 0x50). Function rename waits for a name the whole six-overlay family shares. |
| `st1d 0x80101DFC` | locals `grp`, `other`; the function keeps its name | locals | behaviour: `grp` is the group at +0x3E0 whose byte 0x5A holds the id; `other` is the object `func_80036294` finds; pairs with `func_80101F08`, which reads the id byte at +0x43A |
| `st1d 0x80113788` | parameter `rec`; the function keeps its name | parameter | behaviour: the parameter is the object record; `grp` is the group at +0x308 whose second word is reset; byte +0xA is its countdown |
| `st14 0x8010A5F8` | `Stg_actor_update_fade` (proposed); parameter `rec`, local `col` | func | behaviour: FUNCTIONAL (test `st14_Stg_actor_update_fade.c`); when fA6 == 0 runs func_8010A02C, in state 2 steps the colour fade, when fA7 == -1 leaves the state; the +0x64..+0x66 bytes are 5-bit colour channels folded into f15E (as in the st1d row above) |
| `st14 0x8010A948` | `Stg_actor_fade_step` (proposed); local `col` | func | behaviour: FUNCTIONAL (test `st14_Stg_actor_fade_step.c`); fAC = 5, state = 6 and one colour-fade step on the bytes +0x64..+0x66 (blue counts to 0x10, then red and green rise by 4) |
| `st14 0x8010AA10` | `Stg_actor_turn_fade` (proposed); local `col` | func | behaviour: FUNCTIONAL (test `st14_Stg_actor_face_player_fade.c`); turns f56 toward D_800B51C4 (Player_work + 0x14, the player's position) by func_80031BEC with limit f382, state = 0 when fA7 == -1, then the same colour fade |
| `st14 0x8010B714` | same (proposed `Stg_actor_init`); parameter `rec`, local `type_word` | func | kept: FUNCTIONAL (test `st14_func_8010B714.c`), same asm as st1a func_8010D7E8; the set-up of an actor record from its object-type record (life/gauge from byte +8, word +0x378 from byte +0xB). `type_word` is that word before the store |
| `st14 0x80105D28` | `Stg_fx_spark_line` (proposed); parameters `end_xy`, `end_z`, `start_xy`, `start_z`, `bright`, locals `red`, `green`, `blue`, `line` | func | behaviour: FUNCTIONAL (test `st14_func_80105D28.c`); one LINE_G2 (code 0x52) slot from func_8002D4B8: xy0 = third argument, xy1 = first, z word = (fourth << 16) + second, each channel (rand() & 7) + 6 times the fifth |
| `st10 0x8010925C` | same; parameter `rec`, locals `speed`, `decel`, `contact` | func | MATCHING (556 B, s16 locals as the lh widths); an actor state machine: init (state 0) then follow/slow by f44 against the decay at sub+0x1C; no name proposed (what the actor is is not shown); same asm as st03/st08/st12/st13/st1b twins |
| `st03 0x8010F248` | same; parameter `rec`, locals `speed`, `decel`, `contact` (carried over from st10) | func | MATCHING (556 B, family copy of `st10 0x8010925C`); comment carried over, no name proposed (what the actor is is not shown) |
| `st12 0x80105F88` | same; parameter `rec`, locals `speed`, `decel`, `contact` (carried over from st10) | func | MATCHING (556 B, family copy of `st10 0x8010925C`); comment carried over, no name proposed (what the actor is is not shown) |
| `st13 0x80111004` | same; parameter `rec`, locals `speed`, `decel`, `contact` (carried over from st10) | func | MATCHING (556 B, family copy of `st10 0x8010925C`); comment carried over, no name proposed (what the actor is is not shown) |
| `st1b 0x80107FB4` | same; parameter `rec`, locals `speed`, `decel`, `contact` (carried over from st10) | func | MATCHING (556 B, family copy of `st10 0x8010925C`); comment carried over, no name proposed (what the actor is is not shown) |
| `st10 0x80108AC8` | same; parameter `obj`, locals `sub`, `floor_y`, `shade` | func | MATCHING (384 B, typed 0x348 sub-record `St10Init348`); resets a stage object by kind f03 (0/other, 1, 2); no name proposed; same asm as the twins in st03/st08/st12/st13/st1b |
| `st0d 0x801042D0` | same; parameters `rec`, `aim`, local `fx` | func | behaviour: FUNCTIONAL (372 B vs 364 B device-free, test `st0d_func_801042D0.c`, twin `st0b 0x80111E90`); starts an aim state: position copied into the aim record (`aim`) shifted << 16, entry table picked by f03, two effect slots, row table at +0x14; no name proposed |
| `st0b 0x80111E90` | same; parameters `rec`, `aim`, local `fx` | func | same body as `st0d 0x801042D0` (tables D_8011B788 / D_8011B9EC), tested by the same member of `st0d_func_801042D0.c` |
| `st19 0x80111458`, `st19 0x80114E60`, `st19 0x80107724` | locals `rec`, `pl`, `sub` kept; comments from the conversion kept | func | `0x80107724` MATCHING, `0x80111458` and `0x80114E60` FUNCTIONAL with functests (m7-stageasm22 r2); no function names proposed: what the actors are is not shown (`0x80111458` switches on f10, `0x80114E60` on the stage id D_800C4C58, `0x80107724` is an actor init) |

### m7-stageasm29-r1

| Address | Name | Kind | Source |
|---|---|---|---|
| `st0b 0x80114DAC` | master version | func | superseded by master (lane3 m7-stageasm18/21) |
| `st00 0x80108C18` | same; parameter `rec`, locals `turnState`, `pl`, `turn` | func | MATCHING: turns toward the player, counts twelve steps and plays a periodic sound. The actor role is unknown. |
| `st0b 0x80113324` | master version | func | superseded by master (lane3 m7-stageasm18/21) |
| `st0b 0x80114A14` | master version | func | superseded by master (lane3 m7-stageasm18/21) |
| `st0b 0x80117B14` | master version | func | superseded by master (lane3 m7-stageasm18/21) |
| `st0b 0x80105DF4` | same; parameter `rec`, locals `index`, `entry`, `pl`, `vertex`, `shot`, `turn`, `aim`, `dy` | func | FUNCTIONAL: updates a turret entry and may allocate a shot; the owner role is unknown. |
| `st0b 0x80116728` | same; parameter `rec`, local `pl` | func | FUNCTIONAL: initializes encounter state and the player position; the encounter role is unknown. |
| `st00 0x80108220` | same; parameter `rec`, locals `patrol`, `pl`, `height`, `dx`, `dz` | func | FUNCTIONAL: updates movement and ground contact for a patrol actor; its precise role is unknown. |
| `st00 0x801174CC` | `func_801174CC` kept (no honest name yet); parameter `a` -> `fx` | func | MATCHING (m7-retry18c r1): effect step: f1E += 6, f22 = low byte of `D_8011CDA8[f0A]`, f0A++, and the state f08 advances when the next entry is the -1 terminator. |
| `st07 0x80100ED0` | same; parameter `h`, local `c` | func | FUNCTIONAL: clears the title object's active bit and selected title-record modes; its scene role is unknown. |
| `st07 0x80101810` | same; parameter `h`, local `c` | func | FUNCTIONAL: clears the title object's active bit and selected title-record modes; its scene role is unknown. |
| `st16 0x80100A7C` | same; parameter `h`, locals `rec`, `obj` | func | FUNCTIONAL: initializes title objects and clears the player's active flag. |
| `st16 0x801006A8` | same; parameter `h`, local `step` | func | FUNCTIONAL: advances a scene sequence and issues its exit request; the scene role is unknown. |
| `st18 0x80100AE8` | same; parameter `rec`, local `i` | func | FUNCTIONAL: initializes schedule cursors and brightness values for a display record. |
| `st18 0x80101CE8` | same; parameter `h`, locals `rec`, `out` | func | FUNCTIONAL: animates four frames and frees the object after its fourth cycle. |
### The m7-mainbig4 conversions (lane 5)

| Address | Name | Kind | Source |
|---|---|---|---|
| `func_8001DD88` | `Scene_stream_read_s16` (proposed) | func | reads/advances D_80098B60, returns the signed shared byte pair; m7-mainbig4 |
| `func_800177F8` | `Memory_range_is_clear` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Checks an inclusive word range for the cleared value -1. Returns zero when every word is clear, otherwise -1; writes no memory. Globals with unproved ownership/meaning retain address names. |
| `func_8001AA8C` | `Sound_command_start_sequence` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Reads a queued sound command and the bank/sequence tables. Replaces the selected player slot through libsnd when priority permits; a successful open starts playback and resets the fade halfword. Globals with unproved ownership/meaning retain address names. |
| `func_80045FE4` | Address name retained; `record` and `anim_class` | func | FAKEMATCH; looks up the class of the unsigned record byte at +1 and returns the full result of func_8002FE74. The calling context and record ownership are unverified. |
| `func_80046008` | Address name retained; `record` and `anim_class` | func | FAKEMATCH; passes the unsigned record byte at +1 to func_8002FE74 and returns its full result. The identical body of func_80045FE4 gives no evidence of a distinct role for this entry. |
| `func_80057A24` | `Moji_cmd_call_selected` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Pushes the next message selector onto the slot stack and sets its flag. Reloads the selected table entry after the flag helper returns. Globals with unproved ownership/meaning retain address names. |
| `func_8005D6E8` | `Hud_row_remove_object` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Finds the first active HUD row for the supplied object in slots 2..4. Decrements its count and clears its 32-byte payload, keeping the object word. Globals with unproved ownership/meaning retain address names. |
| `0x8005BFC0` | `Timer_write_glyphs` (was `func_8005BFC0`) | func | behaviour: writes a 30 Hz frame count as five glyphs of the digit table `D_8008D028` at out+6 (the frame within the tenth), +5 (tenths), +3, +2 (seconds) and +0 (minutes); called by the number-template MojiDrawFn (game_800485E4.c) with `D_800989E0` or a `D_800C1B94` entry, neither named. MATCHING since m7-cgen1a r2 (was FUNCTIONAL with this proposed name) |
| `func_8003B4BC` | `Stage_choice_increment` (proposed); readable parameters/locals kept | func | FUNCTIONAL (m7-solsw2 r1: its match was a device, demoted in review); increments a packed two-bit choice selected by the signed group byte D_80089F04. Negative inputs fail; value 3 returns zero without a store. Rename would reach PC fixture files outside the pool; tables keep address names because their wider role is unknown. |
| `0x8003B540` | `Stage_choice_set` (proposed) | func | FUNCTIONAL (m7-solsw2 r1: its match was a device, demoted in review); sets the selected packed choice in D_800BD3B8, using the signed group byte D_80089F04. The state is not masked. Rename would reach callers and PC fixtures outside the pool; the tables retain address names pending wider ownership evidence. |
| `0x8003A264` | `Camera_reset_behind_player` (was `func_8003A264`) | func | MATCHING since retry36d (`23358a3e2`). Copies the current camera setup and resets its pivot to the player, with Y minus 150. Aims yaw opposite the player heading using the strict shorter arc; exact half-turn ties keep the yaw values. Globals with unproved ownership/meaning retain address names. |
| `func_8006227C` | `Number_draw_narrow` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Appends narrow decimal digit sprites to the supplied packet cursor. The low flag byte limits width; upper flags select zero handling. Returns the advanced cursor, retaining its PS1 address segment. Globals with unproved ownership/meaning retain address names. |
| `func_80067B7C` | same (main) | func | kept (m7-retry10c r1, MATCHING): frame counter `D_800C1B24` to six h:mm:ss digit glyphs (`D_8008D028`) at `D_80097FF4..FB`; locals `sec`, `min`, `hr`, `d` (the current digit). The old proposal `Save_timer_write_clock` is dropped: the clock text's owner is not proven. |
| `0x800679B8` | `Game_format_play_time` | func | Behaviour (m7-mainname1 r1). Game_step_frame calls it on Game_work +0xC; Save_image_build copies its glyphs from D_80097FD4 into the card image at +0x101. |
| `func_80030D30` | `Math_launch_pitch` (proposed); readable parameters/locals kept | func | MATCHING (m7-retry11b); Computes launch pitch from two signed positions, speed, gravity and a distance cap. Uses the real square-root and atan helpers; does not alter either position. Globals with unproved ownership/meaning retain address names. |
| `func_8002D9A0` | `Effect_draw_queued_squares` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Consumes and clears the queued square count, projecting each record. Applies depth culling and optional fog, then links visible packets through the scratchpad ordering table and writes their screen corners. Globals with unproved ownership/meaning retain address names. |
| `func_80035C90` | `Actor_select_forward_target` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Searches the two actor pools for the strongest forward candidate. Applies flag, distance and turned-side gates with normalized XZ direction; keeps the first candidate on a tie and writes no actor data. Globals with unproved ownership/meaning retain address names. |
| `func_80047354` | `Effect_start_scale` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Initializes the effect record from its kind and mode bytes. Sets motion, color, matrix and scale, with optional spray or child spawns; advances state and emits the distance-gated sound when appropriate. Globals with unproved ownership/meaning retain address names. |
| `0x80047EC8` | `Effect_draw_radial_lines` | func | Behaviour (m7-mainname1 r1). Entry 1 of the `D_8008A724` effect table dispatched by `func_80047D9C`. Uses player attachments and heading to draw eight arms of randomized line segments and requests sound 0x8D. |
| `func_800272D0` | `Effect_draw_radial_mesh` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Allocates eleven rings of sixteen textured quads from the packet cursor. Projects radial coordinates through the sine/direction tables; only packets with every UV below 256 are linked to the active ordering table. Globals with unproved ownership/meaning retain address names. |
| `func_8002AEE4` | `Model_draw_gouraud_attributes` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Projects indexed triangles and quads with their supplied color attributes. Culls nonpositive winding, allocates visible Gouraud packets and links them by GTE depth through the scratchpad ordering table. Globals with unproved ownership/meaning retain address names. |

| `st1a 0x80117B0C` | `St1a_actor_init_with_owner` (proposed); parameters `record`, `owner`, local `rec` | func | Initializes through `func_80117AB4`, increments the reloaded phase byte f08, then calls `func_80118138(rec, owner)`. Keeps the exact `StgFnSub` signature. Shared field f08 retains its address name because other handlers use it differently; m7-swfixst1a r1. |

| `st1a 0x8011C080` | `St1a_choose_next_state` (proposed); `choice`, `weights`, `weightSum`, `prefixWeight`, `weightIndex`, `stateIndex` | func | Alternates probability banks using flag 0x40 and life; excludes repeated states from the modulus total while retaining the original weights in selection. `St1aChoice` names flags, random, movement, previous and repeats; address globals remain shared table names pending their other users. m7-swfixst1a r1. |

| `st1a 0x80118270` | `St1a_init_actor_owner_states` (proposed); `record`, `owner`, `rec` | func | Initializes the actor, sets the owner states to 4 and 7, starts animation 0x16, and advances phase f08 after the calls. Exact `StgFnSub` entry type; state fields retain address names shared with other handlers. m7-swfixst1a r1. |

| `st1a 0x8010160C` | `St1a_step_tile_transition` (proposed); `record`, `ctl`, `object`, `phase` | func | Frame-zero initialization, timed raising of the tile and three related records, then flag clearing and tile restoration. The phase read controls both dispatch and the phase-2 mask; shared TitleCtl fields and stage globals keep their existing names. m7-swfixst1a r1. |

| `st1a 0x80122A24` | `St1a_spawn_heading_effects_and_fade` (proposed); `rec`, `heading`, `count`, `effect` | func | Starts the fade, optionally spawns effects aimed toward the player using the five-angle table, then counts down to release and packs the countdown into the color word. Shared address globals and StgRec fields retain their names; m7-swfixst1a r1. |

| `st1a 0x80122268` | `St1a_init_carrier_attachment` (proposed); `rec`, typed `motion` view | func | Handles special entry kinds or copies the carrier attachment into position and fixed coordinates, saves direction/position, advances phase/count, steps, and sounds. Shared record fields and script address keep their names pending other users; m7-swfixst1a r1. |

| `st1a 0x80121418` | `St1a_register_motion_segments` (proposed); `rec`, `step`, `end`, `start`, `distance` | func | Registers eight-step position pairs and a signed remainder through the near-object helper, then clears the per-segment link pair. Uses defined wrapping arithmetic and eight-byte position buffers; shared fields and globals retain their established names. m7-swfixst1a r1. |

| `st1a 0x80102DD8` | `St1a_draw_circular_fade` (proposed); `rec`, `frame`, `brightness` | func | Initializes the linked object on entry, clears the first title flag, and draws the 32-frame rise/hold/fall fade through the fan helper. The shared title array and stage fields retain their existing names; m7-swfixst1a r1. |

| `st1a 0x801254E8` | `St1a_draw_age_faded_quad` (proposed); `age`, `position`, `packet` | func | Reads the partner frame to choose a rising, held or falling red shade. Allocates one quad, then writes its position, depth and texture fields. Position loads retain their order when the record aliases the output packet. Shared address fields and globals retain their existing names; m7-swfixst1a r1. |

| `st1a 0x80129714` | `St1a_draw_nine_panel_strip` (proposed); `panelIndex`, `point`, `packet` | func | Draws nine adjacent textured panels using the record's current y coordinate. Captures each point before allocation and writes both coordinate words; the original unassigned point halfword is defined as zero in C. Shared address fields and globals retain their existing names; m7-swfixst1a r1. |

| `st1a 0x80121ED4` | `St1a_step_spinning_fade` (proposed); `draw`, `scale`, `shade` | func | Releases the effect when its countdown expires, then rotates its matrix. Shrinks and clamps the signed size, updates depth for mode zero, and scales. Packs the size reloaded after the matrix calls into the draw color. Shared address fields and globals retain their existing names; m7-swfixst1a r1. |

| `st1a 0x80129BD8` | `St1a_place_camera_facing_sprite` (proposed, function kept as `func_`); `rec`, `owner`, `eye`, `angle`, `offset`, `color` | func | MATCHING in m7-stagesingle4 r3. Copies its owner position and faces the captured camera x/z point. Applies sine/cosine offsets and a vertical drop, reads both texture bytes for the signed frame f0F (two reads, as the original), then packs the gray shade f0B into the code word. The `frame` local of the FUNCTIONAL body is gone; shared address fields and globals retain their existing names; m7-swfixst1a r1, m7-stagesingle4 r3. |
### m7-stageasm21-r2 naming pass

| Address | Name | Kind | Source |
|---|---|---|---|
| `st04 0x80107264` | kept; `obj`, `player`, `turn`, `saved_a`, `saved_b` | func | Four-state player interaction; its purpose is not certain enough to name. |
| `st05 0x80125F34` | kept; `obj`, `entry` | func | Tests proximity to a state-selected coordinate; the table purpose is unknown. |
| `st05 0x8012B948` | kept; `index`, `count`, `distance` | func | Sends a count-dependent row value to `func_8005C224`; the value purpose is unknown. |

### st1a flash (m7-swfixst1b r1)

| Address | Proposed name | Kind | Source |
|---|---|---|---|
| st1a `0x801022DC` | `Stg_flash_draw` | func (proposed) | behaviour: random bank shade and blend mode, full-screen tile and draw-mode packets linked into the display OT; FUNCTIONAL with packet equivalence test. |
| st1a `0x8012F710` | `Stg_flash_palette` | data (proposed) | behaviour: flat 24-byte palette accessed at bank * 7 + random column 0..7; public users stay unchanged. |
| st1a `0x80122DEC` | `Stg_colour_fade_step` (proposed); `record`, `fade`, `step` | func | FUNCTIONAL; four-channel signed fade, callback-aware counter reload, release after the last step. Shared endpoint/step fields keep their established names; m7-swfixst1b r1. |
| st1a `0x80122FA0` | `Stg_colour_fade_step_alt` (proposed); `record`, `fade`, `step` | func | FUNCTIONAL; alternate entry with the same color/near fade and release rule. Shared globals retain their names; m7-swfixst1b r1. |
| st1a `0x8011BA74` | `Stg_halo_effect_step` (proposed); `record`, `actor`, `effect`, `height`, `ground` | func | FUNCTIONAL; initializes the halo, moves over the ground/sine offset and releases its children at the last angle. Shared record fields and address globals retain their names; m7-swfixst1b r1. |
| st1a `0x80103CB8` | `Stg_transition_step` (proposed); `record`, `slot`, `effect`, `source_address` | func | FUNCTIONAL; delayed owner-point effects and staged music/disc transition. Shared state and globals retain their names; m7-swfixst1b r1. |
| st1a `0x8010441C` | `Stg_camera_entry_step` | func (proposed) | Timed player placement and camera entry; FUNCTIONAL proposal. |
| st1a `0x80125628` | `Stg_object_matrix_step` | func (proposed) | Owner matrix attachment and substate rotation; FUNCTIONAL proposal. |
| st1a `0x80129EC4` | `Stg_place_owner_orbit_sprite` | func (proposed) | Owner/player-relative orbit sprite; FUNCTIONAL proposal. |
| st1a `0x801066A0` | `Stg_cutscene_player_track_step` | func (proposed) | Age-driven player placement and track calls; FUNCTIONAL proposal. |
| st1a `0x8011BDD8` | `Stg_draw_radial_bands` | func (proposed) | Typed radial-band table and packet renderer; FUNCTIONAL proposal. |
| st1a `0x80121968` | `Stg_init_scaled_motion` | func (proposed) | Kind-dependent movement initialization and initial matrix; FUNCTIONAL proposal. |
| st1a `0x80121C14` | `Stg_step_scaled_motion` | func (proposed) | Vertical motion, impact and difficulty-dependent player follow; FUNCTIONAL proposal. |
| st1a `0x8011CB80` | `Stg_choose_history_state` (proposed, function kept as `func_`: a table handler); `record`, `history`, `attempts`, `choice`; type `StgChoiceHistory` (`mode`, `choice`, `previous`..`previous3`) | func (proposed) | MATCHING in m7-stagesingle4 r3. Mode-dependent state probabilities, life threshold and bounded history retries (goto retry loops, NEEDED). |

The scratchpad word +0x70 is the packet cursor and D_80098934 holds display addresses. Their public names and shared fields remain unchanged across lanes.

### m7-ovlbig2: st0b VRAM strip step (2026-10-29)

st0b `func_80117F30` (FUNCTIONAL) has a short comment and readable `obj`, `scroll`, `rc`, `dm`, `prim_ptr`, `ot` locals. Proposed name: `Stg_scroll_vram_strips` (observed behaviour; owning screen unknown). The byte fields and display-buffer global keep offset names because their wider roles are not established.

### m7-ovlbig2: st05 paired actor update (2026-10-29)

st05 `func_80113E6C` (FUNCTIONAL): proposed `Stg_update_paired_actor`, from the distance-based pair selection and actor dispatch. The comment and locals name the actors, companion, pair, distance components and timer. Globals and byte fields retain address/offset names because their wider ownership is unknown.

### m7-ovlbig2: st0b multi-part actor update (2026-10-29)

st0b `func_801048FC` (FUNCTIONAL): proposed `Stg_update_multi_part_actor`, from its companion, animation, effect placement and table dispatch. Parameter `obj` identifies the actor; locals are `data`, `companion`, `player`, `move`, `i`, `phase` and `y`. Globals and fields keep address/offset names where their wider roles are unknown.

### m7-ovlbig2: st08 score scene (2026-10-29)

st08 `func_801018CC` (FUNCTIONAL): proposed `Stg_update_score_scene`, from the motion, score/rank, reward and message states. The comment, `record` parameter and `controller`, `motion`, `player`, `message`, `flag` locals describe the observed roles. `St08SceneMotion` names the shared motion view; individual offsets and globals retain their existing names until their wider meaning is established.

### m7-ovlbig3 (2026-10-30)

| Address / overlay | Proposed name | Kind | Source |
|---|---|---|---|
| `0x801058E4` / st0b | `Stg_waypoint_component_step` | func (proposed) | Behaviour: waypoint motion, player-distance speed changes and component retirement; FUNCTIONAL with `st0b_func_801058E4.c` equivalence test. Caller and component identities remain unknown. |
| `0x80125880` / st05 | `Stg_hit_spin_step` | func (proposed) | Behaviour: hit handling, cooldown, spin decay and matrix/effect calls; FUNCTIONAL with `st05_func_80125880.c` equivalence test. Globals and fields retain existing names where wider ownership is unknown. |
| `0x80103ECC` / st1a | `Stage_intro_effect_step` | func (proposed) | Behaviour: saved player pose, staged bursts and linked-effect lifetime; FUNCTIONAL with `st1a_func_80103ECC.c` equivalence test. Globals and fields retain existing names where wider ownership is unknown. |
| `0x801226E4` / st1a | `Stg_homing_trail_step` | func (proposed) | Behaviour: target steering, trail allocation, fixed-point motion and lifetime; FUNCTIONAL with `st1a_func_801226E4.c` equivalence test. Globals and fields retain existing names where wider ownership is unknown. |

### m7-stageasm28 (2026-10-30)

| Address / overlay | Proposed name | Kind | Source |
|---|---|---|---|
| `0x80105578` / st14 | `Stg_effect_motion_step` | func (proposed) | Motion, fading, child spawn and matrix update; FUNCTIONAL with an equivalence test. |
| `0x8010AF40` / st14 | `Stg_drifting_tint_step` | func (proposed) | Tint, movement, animation and floor collision; FUNCTIONAL with an equivalence test. |
### st13 `func_80110E1C` (m7-stageasm32): name kept
FUNCTIONAL. The short comment and locals describe the state, record and player; the actor's precise role is not established.

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st13 0x80110E1C` | same | func | kept: stage-intro scene handler, actor identity unknown; sibling st12 `func_80105DA0` |

### m7-stageasm34: actor initialiser family

| Address / overlay | Kept name | Kind | Source |
|---|---|---|---|
| `st0a 0x8010AC9C`, `st0c 0x80107C1C`, `st10 0x80107940`, `st11 0x80106558` | same | func | Actor setup and descriptor-based height; actor identity unknown. FUNCTIONAL. |

| m7-stageasm34 | st0a `func_8010B548` and st0c/st10/st11 copies | pitch update: comments and readable target/current locals; names remain proposals until the actor role is known |

| m7-stageasm34 | st0a `func_8010B0A8` and st0c/st10/st11 copies | projectile burst update: comments describe the observed behavior; actor identity remains unknown |

| m7-stageasm34 | st0a `func_8010A02C` and st0c/st10/st11 copies | attack spawner: comments describe the observed behavior; actor identity remains unknown |

| m7-stageasm34 | st0a `func_80110AC4` and st0b/st17 copies | expanding packet ring: comment describes the observed emission; effect identity remains unknown |

| m7-stageasm34 | st0a `func_80110D60` and st0b/st17 copies | fading packet ring: comment describes the observed emission; effect identity remains unknown |

| m7-stageasm34 | st0a `func_80101F80` | actor tick and dispatch: comments describe the observed behavior; actor identity remains unknown |

| m7-stageasm34 | st14 `func_8010C39C`, `func_801059A8`, `func_80112868` | landing impulse, spark update, and strip scroll: comments describe observed behavior; object and effect identities remain unknown |

| m7-stageasm34 | st0a `func_801099DC` and st0c/st10/st11 copies | heading, movement, and sound timers: comments describe observed behavior; actor identity remains unknown |

### m7-stageasm27-r2 naming pass

| Address | Name | Kind | Source |
| `st06 0x80103438` | `St06_step_intro` (proposed); `rec`, `player` | func | Steps the intro state machine; shared fields retain established names. |
| `st06 0x8011EEBC` | kept; damage and effect locals | func | Applies a hit and creates effects; the object purpose remains uncertain. |
| `st0e 0x8010E8A0` | `St0e_choose_region_prompt` (proposed); `rec`, `player`, `i` | func | Chooses a map region and advances its prompt. |
| `st0e 0x80104F10` | `St0e_update_animation` (proposed); `rec`, `move`, `collision` | func | Saves motion and runs the handler, animation and effects. |
| `st0e 0x8010DC00` | kept; `kind`, `idx`, `count`, `start`, `end`, `angle`, `step` | func | Allocates and initializes radial effects; the object purpose remains uncertain. |
| `st19 0x80106238` | `St19_choose_direction` (proposed); `rec`, `pl`, `work`, `direction`, `choice` | func | Selects a direction with collision fallback; shared fields retain established names. |
| `st19 0x80104124` | kept; `rec`, `pl`, `work`, `child`, `side`, `turn`, `joint` | func | Aims and releases a spawned body part; its exact identity remains uncertain. |
| `st1a 0x8011C260` | kept; `rec`, `hit`, `hit_word`, `damage`, `under_threshold`, `remaining`, `pad_address`, `pad_fill` | func | Damage reaction and threshold sounds; foe kind and descriptor identity unknown. |
| `st04 0x801061D8` | kept; `target_pos`, `heading_delta`, `shared_frame` | func | behaviour: scripted player/camera sequence and actor release; the actor identity and camera-record layout remain uncertain (m7-solsw13 r1). |
| `st06 0x80117BF0` | kept; `obj`, `player`, `child`, `tail`, `turn` | func | Turns toward the player, launches a child and waits for its f0C to become nonzero; object identity unknown. |
| `st13 0x8011465C` | kept; `rec`, `record_bytes`, `first_node`, `second_node` | func | Loads two HED nodes, resets animation row counters and seeds countdowns. The stage object kind and table ownership are unknown (m7-solsw18). |
| `st1a 0x80122A24` | kept; `rec`, `heading`, `effect_count`, `effect_index`, `effect` | func | Starts a countdown, emits direction effects and packs the countdown into the draw color. FUNCTIONAL after review round 1; the stage object kind is unknown (m7-solsw18). |

| `0x80039630` | `Camera_update_aim_pitch` | func (proposed) | Behaviour (m7-mainname1 r1). func_8003EEC0 passes the signed aim pitch at actor +0x108. The current camera unit overlaps ongoing master work. |

| `st03 0x80113DB8` | kept; `rec`, `record_bytes`, `first_node`, `second_node` | func | Loads two HED nodes, resets animation row counters and seeds countdowns; stage object kind and table ownership unknown (m7-solsw42 r1). |
| `0x80065384` | `Save_image_seal` (was `func_80065384`) | func | behaviour (m7-bigcodegen3, MATCHING): seeds and checksums the six blocks in `Cd_sector_ring` and writes four combined words before `Card_slot_save_load` writes the card file. |
| `st06 0x8010BCB0` | `func_8010BCB0`, proposed `Stg_player_in_front_box` | func | proposed (m7-names24 r2; `func_8010BCB0` kept): the same function as st05 `0x8010FD68`, st0c `0x80105620` and st12 `0x80104470`, which carry this name (identical asm, `tools/families.py`). The r1 rename was reverted: its callers `func_8010A8AC` and `func_8010B2B4` (`src/ovl/st06/text_80107B94.c`) have PLAIN formlint findings that need body changes, so their BASE spellings came back and the call sites with them (`docs/lane-rules.md`: a rename resolves its callers' formlint findings or stays a proposal) |
| `st19 0x801037DC` | `func_801037DC`, proposed `Stg_player_in_front_box` | func | proposed (m7-names24 r2; `func_801037DC` kept): the same function as st05 `0x8010FD68`, st0c `0x80105620` and st12 `0x80104470`, which carry this name (identical asm, `tools/families.py`). The r1 rename was reverted: its caller `func_80102DE0` in `src/ovl/st19/text.c` has an open extentlint finding (`Player_work` read as `pl[0x14]`) and `text.c` repeats the declaration (lines 470, 755, 979); both need body changes outside a naming pass |
| `st04 0x80104AC4` | `func_80104AC4`, proposed `Stg_player_in_front_box` | func | proposed (m7-names44 r1; `func_80104AC4` kept): the same function as st05 `0x8010FD68`, st0c `0x80105620` and st12 `0x80104470`, which carry this name (identical asm, `tools/families.py`). Not renamed: its callers `func_801036C0` and `func_801040C8` (`src/ovl/st04/text.c`) have PLAIN formlint findings at BASE that need body changes (`docs/lane-rules.md`: a rename resolves its callers' formlint findings or stays a proposal) |
| `st17 0x80107C38` | `func_80107C38` kept (no honest name yet) | func | MATCHING (m7-padfields1 r1): state handler of an st17 scripted actor; its StgInit record at +0x4E0 is `cursor` (the name `func_80107EA8` gives it), `a` is `anim`, `h` is `hdr`. Which actor it is is not known. |
| `st17 0x80108B28` | `func_80108B28` kept (no honest name yet) | func | MATCHING (m7-padfields1 r1): an init step of an st17 scripted actor; `blk` is `cursor_arg`, its typed view `cursor` (StgInit). Which actor it is is not known. |
| `st06 0x80115128` | `func_80115128` kept (no honest name yet) | func | MATCHING (m7-macretry1 r1): resets an st06 record (bank registration, scale/colour, motion fields, animation 0x10) and steps its mode f08, or sets mode 6 when f0C is 0xFF. Local `v` is `mode`. Which object it is is not known. |
| `st06 0x80110CFC` | `func_80110CFC` kept (no honest name yet) | func | MATCHING (m7-macretry1 r1): init of an st06 record that points +0x364 at entry f03 of D_80125278; local `hp` is `hit_points`. Which object it is is not known. |
| `st03 0x8010A788`, `0x8010C7E8`, `0x8010D268`, `0x8010DAE8` | kept (no honest name yet) | func | MATCHING (m7-macretry1 r1): the per-frame updates of four st03 record kinds (pos2/fix2/rot2 copies, rand() seed in sub.f2/sub.cnt, f09 handler from each one's table, animation restart). The kinds are not known; locals already readable (`anim`). |
| `st0d 0x8010A670` | `func_8010A670` kept (no honest name yet) | func | MATCHING (m7-macretry1 r1): spawns a linked child record, then resets the record's matrix at +0x18 and turns it about Y by f0F. Local `child` already readable. Which object it is is not known. |
| `st09 0x8010A68C`, `st1d 0x80113788`, `st09 0x8011661C`, `st13 0x8010405C`, `st09 0x8010BED8`, `st09 0x8010E94C`, `st05 0x801090AC`, `st11 0x80101218`, `st14 0x80111330` | kept (no honest name yet) | funcs | MATCHING (m7-rul111c r1, D7 R1/R2 and small Q5; the F789 pair st13 0x80100CA0 / st1a 0x80116874 went back to FUNCTIONAL in r2): per-frame steps, timed step handlers and init steps of stage objects whose kind the code does not show; comments and locals in [the log](naming-log.md#m7-rul111c-r1). |
| `main 0x8003B4BC`, `main 0x8003B540` | `Stage_choice_increment`, `Stage_choice_set` | func | behaviour (m7-retry34a r1, MATCHING): the setters of the 2-bit stage choice in `D_800BD3B8` that `func_8003B2D4` reads (increment with a full-choice test; set unmasked); the names proposed in m7-solsw2 are applied now that both match. "Stage choice" is the working name of the comments, not a Capcom name; the getter keeps its `func_` name |
| `main 0x80046A0C` | `Stage_effect_pickup_test` (was `func_80046A0C`) | func | behaviour (m7-retry34a r1, MATCHING): the pick-up test of a stage effect record (the closing step of its four movers): the player inside the record's box (reach `D_80097EEC[kind][entry]`) sets f08 = 5 and hands the row's amount to `Game_zenny_add` (kind 0) or `func_80043340`. "Stage effect" is the working name of the comments (as `Stage_effect_spray`, proposed), not a Capcom name |
| `st1c 0x8010001C` | `Stg_install_object_tables` | func | Stores six object table addresses in scratchpad 0x58..0x6C and clears D_800B5320. Identical to the st16 copy in the family scan. |
| `st1c 0x80100360` | `St1c_scene_flag_score_band` | func | Totals the weights of set scene flags 0x38..0x3F and returns the 0..3 band used by two scene handlers. |
| `st1c 0x80103C8C` | `St1c_scene_flag_weights` | data | The score helper indexes this byte table directly by scene flag. |
| `st1c 0x80102DF8` | `St1c_first_set_flag_index_54B` | func | Returns the first set flag's index relative to 0x54B, or 0xFF when all eight are clear. |
| `st15 0x80100CC8` | `St15_apply_vertex_pair_0F_10` | func | Resets the script counter and applies the current value to vertices 0x0F and 0x10. |
| `st15 0x80100D24` | `St15_apply_vertex_pair_11_12` | func | Resets the script counter and applies the current value to vertices 0x11 and 0x12. |
| `st15 0x801011FC` | `St15_apply_vertex_pair_10_11` | func | Resets the script counter and applies the current value to vertices 0x10 and 0x11. |
| `st15 0x80101258` | `St15_apply_vertex_pair_12_13` | func | Resets the script counter and applies the current value to vertices 0x12 and 0x13. |
| `st15 0x80100EA8` | `St15_trigger_vertex_scripts_0F_12` | func | Compares two six-byte schedules against scene keys, selects scripts for pairs 0x0F/0x10 and 0x11/0x12, and advances the matching cursors. |
| `st15 0x801013DC` | `St15_trigger_vertex_scripts_10_13` | func | Compares two six-byte schedules against scene keys, selects scripts for pairs 0x10/0x11 and 0x12/0x13, and advances the matching cursors. |
| `st15 0x80108504` | `St15_vertex_schedule_0F_10` | data | Points to the next six-byte scene trigger for vertices 0x0F and 0x10. |
| `st15 0x80108508` | `St15_vertex_schedule_11_12` | data | Points to the next six-byte scene trigger for vertices 0x11 and 0x12. |
| `st15 0x8010851C` | `St15_vertex_schedule_10_11` | data | Points to the next six-byte scene trigger for vertices 0x10 and 0x11. |
| `st15 0x80108520` | `St15_vertex_schedule_12_13` | data | Points to the next six-byte scene trigger for vertices 0x12 and 0x13. |
| `main 0x80015DB4` | `Game_step_frame` (was `func_80015DB4`) | func | Runs the stage's actor, camera, sound and effect updates and links the selected ordering table for display. [m7-cgen2a r1](naming-log.md#m7-cgen2a-r1) |
| `st19 0x801141F4` | `func_801141F4` (kept) | func | FAKEMATCH. Saves the actor's transform and initializes its script cursor on entry. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st19 0x801158C4` | `func_801158C4` (kept) | func | FAKEMATCH. Saves the actor's transform and initializes its script cursor on entry. [m7-names65 r1](naming-log.md#m7-names65-r1) |
| `st04 0x8010901C`, `st05 0x80128B0C`, `st08 0x8010E064`, `st0d 0x8010A010`, `st10 0x8010CC4C`, `st19 0x8010D754` | `Stg_award_a_init` (was `func_`) | func | m7-stgname1 r1: behaviour: the set-up handler of the award object A (first entry of its kind row, beside `Stg_award_a_update` and `Stg_award_a_end`): moves +0x3E to the word +0x44 when +3 is 0, then the bank wrapper, the identity matrix turned by +0xF, colour 0x808080, the table at +0x10. Award object A: a stage object that gives the item f0E (or `((f0D & 0x7F) << 8) \| f0E` Zenny when f0D has mask 0x80) through the item message `func_8005C150` and then sets scene flag 0x400 + f0C; it has a moving part record (kinds 1 and 2). [log](naming-log.md#m7-stgname1-r1) |
| `st04 0x801090CC`, `st05 0x80128BBC`, `st08 0x8010E114`, `st0d 0x8010A0C0`, `st10 0x8010CCFC`, `st19 0x8010D804` | `Stg_award_a_update` (was `func_`) | func | m7-stgname1 r1: behaviour: the per-frame handler of award object A: runs the kind handler (+3: 0 the state step, 1 `Stg_award_a_part_pose`, 2 `Stg_award_a_part_move`), draws (`func_80051B68`) unless kind 2 and starts its effect (`func_800341BC`) |
| `st04 0x8010919C`, `st05 0x80128C8C`, `st08 0x8010E1E4`, `st0d 0x8010A190`, `st10 0x8010CDCC`, `st19 0x8010D8D4` | `Stg_award_a_end` (was `func_`) | func | m7-stgname1 r1: behaviour: the end handler of award object A's kind row: starts a record (f00 5, f02 0x80, f03 0x41) at its position lowered by 0x28 and frees itself (`func_80031A4C`). Same asm as `Stg_award_b_end` (the lower-addressed copy of each unit) |
| `st04 0x80109254`, `st05 0x80128D44`, `st08 0x8010E29C`, `st0d 0x8010A248`, `st10 0x8010CE84`, `st19 0x8010D98C` | `Stg_award_a_wait` (was `func_`) | func | m7-stgname1 r1: behaviour: state 0 of award object A (`D_801376A8`-style table, entry 0): the player's grab target `D_800B5334` being this record starts `Stg_award_a_give`; the word +0x48 with mask 0x20000000 picks `Stg_award_a_turn` when `Stg_award_a_ready`, else spawns the part (`Stg_award_a_part_spawn`, effect 0x13D) |
| `st04 0x801092F8`, `st05 0x80128DE8`, `st08 0x8010E340`, `st0d 0x8010A2EC`, `st10 0x8010CF28`, `st19 0x8010DA30` | `Stg_award_a_give` (was `func_`) | func | m7-stgname1 r1: behaviour: entry 1: holds the player (kind 3), when `Stg_award_a_ready` posts f0E through `func_80063BC8` (f0D 0) or shows the item / Zenny message (`func_8005C150` modes 0 / 1) and sets scene flag 0x400 + f0C (else the empty message, mode 2), waits for the message window (`D_80098A58` mask 0x08000000) and releases the player |
| `st04 0x801094D8`, `st05 0x80128FC8`, `st08 0x8010E520`, `st0d 0x8010A4CC`, `st10 0x8010D108`, `st19 0x8010DC10` | `Stg_award_a_turn` (was `func_`) | func | m7-stgname1 r1: behaviour: entry 2: sound 0x13C (not when f0D is 1), turns f0B one eighth of a turn to f0F (rebuilding the matrix), posts f0E through `func_80063BC8` when f0D is 1, waits for the message window and resets |
| `st04 0x8010967C`, `st05 0x8012916C`, `st08 0x8010E6C4`, `st0d 0x8010A670`, `st10 0x8010D2AC`, `st19 0x8010DDB4` | `Stg_award_a_part_spawn` (was `func_`) | func | m7-stgname1 r1: behaviour: starts the part record (`func_80031734`) with the parent's f00 / f02 and its position 0x50 lower, sets the part's kind byte f03 to 2 and its word +0x44 to the parent's address (the part links to the parent), clears both state bytes f09, and sets the parent's kind byte f03 to 1 with its matrix reset to the f0F turn |
| `st04 0x80109754`, `st05 0x80129244`, `st08 0x8010E79C`, `st0d 0x8010A748`, `st10 0x8010D384`, `st19 0x8010DE8C` | `Stg_award_a_part_pose` (was `func_`) | func | m7-stgname1 r1: behaviour: kind 1 of award object A: the matrix at +0x18 turned about Z by the f0B & 7 entry of the tilt table and about Y by f0B * 64 |
| `st04 0x801097E0`, `st05 0x801292D0`, `st08 0x8010E828`, `st0d 0x8010A7D4`, `st10 0x8010D410`, `st19 0x8010DF18` | `Stg_award_a_part_move` (was `func_`) | func | m7-stgname1 r1: behaviour: kind 2: the part rises from the record at +0x44 with a slowing speed (+0x48 / +0x4C), starts the three-record burst (`Stg_award_a_burst_spawn`) on the way and, above the parent, settles the parent and frees itself |
| `st04 0x801099D8`, `st05 0x801294C8`, `st08 0x8010EA20`, `st0d 0x8010A9CC`, `st10 0x8010D608`, `st19 0x8010E110` | `Stg_award_a_ready` (was `func_`) | func | m7-stgname1 r1: behaviour: 1 when the word +0xC & 0xFFFF00 is not 0x100100, the gate flag +0x44 is 0 or set (`Sce_flag_test`), scene flag 0x400 + f0C is clear and f0E is not -1 (an award is still to give); else 0 |
| `st04 0x80109A60`, `st05 0x80129550`, `st08 0x8010EAA8`, `st0d 0x8010AA54`, `st10 0x8010D690`, `st19 0x8010E198` | `Stg_award_a_burst_spawn` (was `func_`) | func | m7-stgname1 r1: behaviour: three records (`func_80031418`, f00 1, f02 0x10) at the given record's position, headings 0, 0x600, 0xC00 |
| `st04 0x80109B28`, `st05 0x80129618`, `st08 0x8010EB70`, `st0d 0x8010AB1C`, `st10 0x8010D758`, `st19 0x8010E260` | `Stg_award_b_update` (was `func_`) | func | m7-stgname1 r1: behaviour: the per-frame handler of award object B (the same award without a part): runs its state table by f08 (`Stg_award_b_init`, `_wait`, `_give`, `_end`) and starts its effect (`func_800341BC`) |
| `st04 0x80109BE8`, `st05 0x801296D8`, `st08 0x8010EC30`, `st0d 0x8010ABDC`, `st10 0x8010D818`, `st19 0x8010E320` | `Stg_award_b_init` (was `func_`) | func | m7-stgname1 r1: behaviour: state 0 of award object B: flags mask 6, moves the word f38 to +0x44 (the gate flag), the matrix turned by f0F, colour 0x808080, the table at +0x10, next state |
| `st04 0x80109C8C`, `st05 0x8012977C`, `st08 0x8010ECD4`, `st0d 0x8010AC80`, `st10 0x8010D8BC`, `st19 0x8010E3C4` | `Stg_award_b_wait` (was `func_`) | func | m7-stgname1 r1: behaviour: state 1: the next state when the player's grab target `D_800B5334` is this record; a negative word +0x48 sets state 3 (`Stg_award_b_end`) |
| `st04 0x80109CCC`, `st05 0x801297BC`, `st08 0x8010ED14`, `st0d 0x8010ACC0`, `st10 0x8010D8FC`, `st19 0x8010E404` | `Stg_award_b_give` (was `func_`) | func | m7-stgname1 r1: behaviour: state 2: `Stg_award_a_give`'s steps with `Stg_award_b_ready` as the check and f09 as the step; back to state 1 at the end |
| `st04 0x80109EB8`, `st05 0x801299A8`, `st08 0x8010EF00`, `st0d 0x8010AEAC`, `st10 0x8010DAE8`, `st19 0x8010E5F0` | `Stg_award_b_end` (was `func_`) | func | m7-stgname1 r1: behaviour: state 3: the same asm as `Stg_award_a_end` (the higher-addressed copy of each unit) |
| `st04 0x80109F34`, `st05 0x80129A24`, `st08 0x8010EF7C`, `st0d 0x8010AF28`, `st10 0x8010DB64`, `st19 0x8010E66C` | `Stg_award_b_ready` (was `func_`) | func | m7-stgname1 r1: behaviour: `Stg_award_a_ready` without the +0xC test |
| `st00 0x8010324C`, `st09 0x80104430`, `st14 0x80106E00`, `st1a 0x80108318`, `st1d 0x80106560` | `Stg_bounce_update` (was `func_`) | func | m7-stgname1 r1: behaviour: the state handler of a bouncing actor (group at +0x328): aims the speeds +0x44 / +0x48 along the turn +0x56, moves it under gravity, bounces the speeds off `func_8004B414`'s wall hits (sound 0xDE) and retires it (flags 0x41) when its 0x73-frame counter runs out or on group flag bit 25. Functest renamed with it (`src/pc/functest/st00_Stg_bounce_update.c`). [log](naming-log.md#m7-stgname1-r1) |
| `st03 0x8010089C`, `st04 0x801004F4`, `st06 0x80100764`, `st08 0x801005F0`, `st0c 0x80100E34`, `st0f 0x8010025C`, `st10 0x801006FC`, `st11 0x801002D0`, `st12 0x801003C8`, `st13 0x8010051C` | `Stg_area_handler_run` (was `func_`) | func | m7-stgname1 r1: behaviour: runs the stage's handler for the area `D_800C1B61[0]` with the controller block `D_800989F8`: from the stage's first table while scene flag 0x1FF is clear, from the row `D_800C1B62[0]` of the second table once it is set |
| `st03 0x80105F14`, `st05 0x80108BA4` | `Stg_actor_chase_player` (was `func_`) | func | m7-stgname1 r1: behaviour: after a wind-up state, turns the actor toward the player and walks at it; switches to its attack action (f09 6 or 7 by f0C) when facing the player within 0x10 and close, to action 5 on the reach test, to action 0xC when the ground rises more than 0x10 |
| `st00 0x80103FAC`, `st09 0x80105190`, `st14 0x80107B60`, `st1a 0x80109078`, `st1d 0x801072C0` | `Stg_turn_pick_weighted` (was `func_`) | func | m7-stgname1 r1: behaviour: picks one of four outcomes by the weights of a four-entry table against the roll (low nibble of +0x32A): 0, 1, 2 set the turn step +0x66 to 0, 0x10, -0x10 and phase 2; any other pick sets +9 to 0. Returns 1 |
| `st05 0x801289E4`, `st08 0x8010DF3C`, `st10 0x8010CB24`, `st19 0x8010D62C` | `Stg_flags_220_advance` (was `func_`) | func | m7-stgname1 r1: behaviour: steps the scene-flag pair 0x220 / 0x221 as a counter: neither set sets 0x220; 0x220 alone becomes 0x221; both set clears both and calls `func_8001E390(0x2E0)` (`func_8001DA8C` sets, `func_8001DCD0` clears a flag). [log](naming-log.md#m7-stgname1-r1) |
| `st00 0x80105D10`, `st09 0x80109BB8` | `Stg_react_pick_weighted` (was `func_`) | func | m7-stgname1 r1: behaviour: picks a reaction from the low nibble of the group halfword +0x34A against the running sums of a four-entry weight table: +9 = 3, or the turn step +0x66 0, 0x10, -0x10 with +9 = 1. Returns 1 |
| `st03 0x80107878`, `st05 0x8010A508` | `Stg_drift_pick_weighted` (was `func_`) | func | m7-stgname1 r1: behaviour: picks the next drift step from the low nibble of +0x34A against a six-entry weight table (by f03's parity): the yaw step f66 0, +6, -6, or +0x10 / -0x10 with mode 4 and a 0x40 countdown |
| `st09 0x80107C28`, `st1d 0x801083E4` | `Stg_actor_damage_take` (was `func_`) | func | m7-stgname1 r1: behaviour: the damage handler of an actor (its per-frame update calls it on group flag 2): with a hit amount in the word +0x33C and a mask 0x38000000 hit, subtracts it from the life f6E (old value in fB2), flashes f15E = 0x7FFF and plays sound 0xA0, or 0xA2 with state 1 when the life runs out; any other hit plays 0xA3. Returns 1. Locals `n`, `m`, `id`, `p` -> `hit_word`, `damage`, `sound`, `at`. [log](naming-log.md#m7-stgname1-r1) |
| `st05 0x80128930`, `st08 0x8010DE88`, `st10 0x8010CA70`, `st19 0x8010D578` | `Stg_player_in_reach` (was `func_`) | func | m7-stgname1 r1: behaviour: whether the player record is in reach of the object's position +0x38 in the direction its byte +3 gives (`func_80031EF0`, limits 0x1FF) |
| `st05 0x80128A90`, `st08 0x8010DFE8`, `st10 0x8010CBD0`, `st19 0x8010D6D8` | `Stg_flag_681_set` (was `func_`) | func | m7-stgname1 r1: behaviour: on Downtown area 1 (`STAGE_AREA(STAGE_DOWNTOWN, 1)`) sets scene flag group * 4 + 0x681 + index (`func_8001DA8C`) |
| `st06 0x80120A2C`, `st08 0x8010BCBC` | `Stg_fx_matrix_build` (was `func_`) | func | m7-stgname1 r1: behaviour: copies the 8 bytes at +0x14 to +0xAC and builds the matrix at +0x8C from the angles at +0x54 (`RotMatrixYXZ`), scaled by the factor on each axis |
| `st03 0x801018F8`, `st04 0x80101B24`, `st06 0x801010C4`, `st08 0x80101404`, `st0c 0x80101330`, `st0f 0x80100F54`, `st13 0x80100968`, `st1b 0x8010155C` | `Stg_flag_1FF_set` (was `func_`) | func | m7-stgname1 r1: behaviour: an area handler that sets scene flag 0x1FF (the flag `Stg_area_handler_run` switches tables on) and returns 0. st10's two copies (`func_80100B94`, `func_80100BB4`) keep `func_`: one name cannot cover two functions of one unit |
| `st18 0x80101AE4`, `st1b 0x80105178` | `Stg_step_sine_height` (was `func_`) | func | m7-stgname1 r1: behaviour (the name the earlier st18 pass proposed): state 0 clears the phase f0C; later frames step it and set the height f20 = rsin(phase << 6) * 0x140 + 0xFC180000, a bob. st1b local `temp` -> `phase`. [log](naming-log.md#m7-stgname1-r1) |
| `st09 0x80103170`, `st1d 0x801052A0` | `Stg_branch_pick_weighted` (was `func_`) | func | m7-stgname1 r1: behaviour: picks one of two weighted branches (the group index f4C, returned: 0 or 1) from the low nibble of +0x32A against the running sums of a two-entry weight table; when neither sum exceeds the roll it returns 2 (no selection), which the caller's switch (cases 0 and 1) skips. The st1d copy has the same path. Sibling of `Stg_turn_pick_weighted` |
| `st03 0x80105C64`, `st05 0x801088F4` | `Stg_move_arc_timed` (was `func_`) | func | m7-stgname1 r1: behaviour: a timed (0x5A frames) move step: turns the heading f56 by f66 each frame, moves forward (`func_8002FEA4`, 0x30) and snaps to the ground; a drop of 0x11 or more restores the saved position (state 0xC), a wall (mask 0x0F00) turns it round. [log](naming-log.md#m7-stgname1-r1) |
| `st03 0x80105DC4`, `st05 0x80108A54` | `Stg_move_straight_timed` (was `func_`) | func | m7-stgname1 r1: behaviour: the straight sibling of `Stg_move_arc_timed`: 0xF frames forward at 0x80 without turning, same ledge and wall handling |
| `st09 0x80102844`, `st1d 0x80104974` | `Stg_approach_player` (was `func_`) | func | m7-stgname1 r1: behaviour: the five-state approach towards the player: a speed ramp, a wait for `func_8004B414` bit 0x1000, a 3-frame pause, then 3 frames turning the heading by a third of the angle to the player |
| `st13 0x801137D0`, `st19 0x80111EFC` | `Stg_script_cursors_advance` (was `func_`) | func | m7-stgname1 r1: behaviour: advances two byte-string cursors (code 0x7E stays, 0x7F rewinds, else steps) and copies the bytes they reach into the player's f168 / f169 |

| `main 0x800331A0` | `Actor_bone_pose_build` (was `func_800331A0`) | func | Behaviour in `actor_anim.c`. `Actor_pose_build` passes a bone index, rotation, and position. This routine composes the scratchpad transform and writes the bone matrix and point. |
| `main 0x80097CFC` | `Actor_pose_scale` (was `D_80097CFC`) | data | `Actor_bone_pose_build` applies the shifted value to all three axes of each stored bone matrix. `Actor_anim_select` and `Actor_pose_build` fixtures seed the same scalar. |

## Per-task naming notes

The per-task sections (one per task or review round: the names a task gave, kept or proposed, with their evidence) live in
**`docs/naming-log.md`** (split off 2026-11-03: this file had reached the 512 KiB hygiene limit). Add new per-task sections there;
add rows of the table above here.
| Address | Name | Kind | Evidence |
|---|---|---|---|
| `st06 0x8011C694` | kept; `rec`, `dispatch_arg`, `side`, `direction`, `cell`; `blend`, `edge_x`, `edge_z` | func / fields | Advances the cell-edge turn and returns to state 1. The object's identity is uncertain, so the public symbol remains unchanged. |

| `st16 801002D4` | `Stg_begin_transition_31` | func (proposed) | The name is proposed because lint needs a body edit. |
| `st16 80100328` | `Stg_begin_transition_32` | func (proposed) | The name is proposed because lint needs a body edit. |
| `st16 80100374` | `Stg_request_10` | func | It initializes request code 0x10 and the supplied id. |
| `st18 8010023C` | `Stg_begin_transition_30` | func | It calls func_8001DDE4(0x30) once when f04 is zero. |
| `st18 801005D0` | `StgFx_begin_emission_5` | func (proposed) | The name is proposed because lint needs a body edit. |
| `st18 801005E8` | `StgFx_emit_every_5` | func (proposed) | The name is proposed because lint needs a body edit. |
| `st18 8010072C` | `StgFx_spawn_type_0E` | func | It allocates a type-0x0E effect with position, radius and variant. |
| `st18 80100CF0` | `Stg_chain_animation_1B_15` | func | It starts animation 0x1B, then selects 0x15 when frame 0x35 arrives. |
| `st18 80100D70` | `Stg_start_animation_16` | func | It rounds the position and starts animation 0x16 on phase entry. |
| st18 `D_801078B4 / D_801078BC` | `Stg_vertex5_script_{10,12}` | data (proposed) | These proposed script names require a separate lint-clearing body edit. |
| st18 `D_801078B8 / D_801078C0` | `Stg_vertex5_ticks_{10,12}` | data (proposed) | These proposed script names require a separate lint-clearing body edit. |
| st18 `D_801078C4 / D_801078C8` | `Stg_vertex5_schedule_10 / Stg_vertex5_schedule_12` | data | These cursors address six-byte scene triggers for slot 5. |
| `st16 0x8010009C` | `Stg_install_object_tables` | func | Installs six scratchpad object tables and clears D_800B5320. The family scan identifies the same body in st1c. |
| `st16 80100280` | `Stg_dispatch_entry` | func | The proposed name denotes stage and entry table dispatch. |
| `st16 80100668,80100C44` | `Stg_dispatch_entry_{A,B}_step` | func | The proposed names denote active dispatch through word 1 at fA4. |
| `st16 80100970` | `Stg_request_0A` | func | The proposed name denotes request code 0x0A; its caller is frozen. |
| `st16 80100A7C` | `Stg_switch_linked_records` | func | The proposed function sets the f24 record to phase 2 (f09), state 0. |
| st18 `D_801078CC / D_801078D4` | `Stg_vertex6_script_{10,12}` | data (proposed) | These proposed script names require a separate lint-clearing body edit. |
| st18 `D_801078D0 / D_801078D8` | `Stg_vertex6_ticks_{10,12}` | data (proposed) | These proposed script names require a separate lint-clearing body edit. |
| st18 `D_801078DC / D_801078E0` | `Stg_vertex6_schedule_10 / Stg_vertex6_schedule_12` | data | These cursors address six-byte scene triggers for slot 6. |
| `st16 80101210` | `Stg_step_animation_1` | func | The proposed name denotes animation-1 initialization and per-frame stepping. |
| `st16 80101264,80101CE8` | `Stg_dispatch_vertex_{A,B}_phase` | func | The proposed names denote the f09-indexed phase dispatchers. |
| `st16 801014A4,80101F34,80101F84` | `Stg_select_vertex_{A,B,C}_first_script` | func | The proposed names denote selection and reset of the first byte scripts. |
| `st16 801014CC,80101F5C,80101FAC` | `Stg_select_vertex_{A,B,C}_second_script` | func | The proposed names denote selection and reset of the second byte scripts. |
| `st16 801014F4,80101FD4` | `Stg_step_vertex_{A,B}_scripts` | func | The proposed names denote vertex updates with script hold and loop controls. |
| `st16 0x801022C0` | `StgFx_step_radial_fall` | func | Updates parent-relative radial motion under acceleration and frees the effect below zero radius. |
| `st16 0x8010244C` | `StgFx_init_particle_emitter` | func | Initializes the type-6 emitter sprite and radial state. |
| `st16 801024B8` | `StgFx_step_particle_emitter` | func | The proposed name denotes rotated attachment and four-tick particle emission. |
| `st16 0x80102730` | `StgFx_init_attached_sprite` | func | Initializes the attached sprite texture words and tint, and resets its frame. |
| `st16 0x80102788` | `StgFx_step_attached_sprite` | func | Updates the parent-relative position and advances the four-frame sprite cycle. |
| `st16 0x8010291C` | `StgFx_step_growing_fade` | func | Steps the tint table, grows the sprite up to 0x120 and frees it at tick eight. |
| `st16 801029E4` | `Stg_advance_record_state` | func | The proposed name denotes incrementing record byte 0x08. |
| `st16 0x801029F8` | `StgFx_spawn_sprite_pair` | func | Allocates two parent-relative type-6 sprites with sizes 0x90 and 0x24. |
| st16 `StgScriptCur` | `script/value/previous/index_{10,12}` | fields (proposed) | The proposed names describe both byte-script cursors; member names stay unchanged. |
| `st16 80102CF4` | `StgFx_spawn_attached` | func | The proposed name denotes type-6 allocation with parent, offset and variant. |
| `st16 80102E58` | `Stg_anim_step` | func | The proposed name denotes entry timing and palette stepping. |
| `st16 801030B4` | `Stg_anim_advance_entry` | func | The name is proposed because lint needs a body edit. |
| `st18 0x80100004` | `Stg_install_object_tables` | func | Writes six scratchpad table pointers and clears D_800B5320. |
| `st18 801001E8` | `Stg_dispatch_entry` | func | The proposed name denotes stage and entry table dispatch. |
| `st18 0x801007C0` | `Stg_apply_slot5_vertex_pair_10` | func | Resets tick and applies script byte to 0x110010. |
| `st18 0x8010131C` | `Stg_apply_slot6_vertex_pair_10` | func | Resets tick and applies script byte to 0x110010. |
| `st18 0x8010081C` | `Stg_apply_slot5_vertex_pair_12` | func | Resets tick and applies script byte to 0x130012. |
| `st18 0x80101378` | `Stg_apply_slot6_vertex_pair_12` | func | Resets tick and applies script byte to 0x130012. |
| `st18 80100878,801013D4` | `Stg_step_slot{5,6}_vertex_scripts` | func | The name is proposed because lint needs a body edit. |
| `st18 0x801009A0` | `Stg_trigger_slot5_vertex_scripts` | func | Selects scripts from six-byte scene entries and steps them. |
| `st18 0x801014FC` | `Stg_trigger_slot6_vertex_scripts` | func | Selects scripts from six-byte scene entries and steps them. |
| `st18 0x80100AE8` | `Stg_init_vertex_schedule_and_brightness` | func | Sets schedule cursors and 24 brightness halfwords. |
| `st18 0x80100B74` | `Stg_start_animation_10` | func | Starts 0x10 once at state zero. |
| `st18 0x80100BC0` | `Stg_start_animation_11` | func | Starts 0x11 once at state zero. |
| `st18 0x80100C0C` | `Stg_start_animation_12` | func | Starts 0x12 once at state zero. |
| `st18 0x80100C58` | `Stg_start_animation_13` | func | Starts 0x13 once at state zero. |
| `st18 0x80100CA4` | `Stg_start_animation_14` | func | Starts 0x14 once at state zero. |
| `st18 0x80100DCC` | `Stg_start_animation_17` | func | Starts 0x17 once at state zero. |
| `st18 0x80100E18` | `Stg_start_animation_18` | func | Starts 0x18 once at state zero. |
| `st18 0x80100E64` | `Stg_start_animation_19` | func | Starts 0x19 once at state zero. |
| `st18 0x80100EB0` | `Stg_start_animation_1A` | func | Starts 0x1A once at state zero. |
| `st18 801016B8` | `Stg_start_animation_1` | func | The proposed names identify one-shot animation selection in address order. |
| `st18 80101704` | `Stg_start_animation_2` | func | The proposed names identify one-shot animation selection in address order. |
| `st18 0x80101750` | `Stg_start_animation_3` | func | Starts 0x3 once at state zero. |
| `st18 0x8010179C` | `Stg_start_animation_4` | func | Starts 0x4 once at state zero. |
| `st18 0x801017E8` | `Stg_start_animation_5` | func | Starts 0x5 once at state zero. |
| `st18 0x80101834` | `Stg_start_animation_6` | func | Starts 0x6 once at state zero. |
| `st18 0x80101880` | `Stg_start_animation_7` | func | Starts 0x7 once at state zero. |
| `st18 0x801018CC` | `Stg_start_animation_8` | func | Starts 0x8 once at state zero. |
| `st18 0x80101918` | `Stg_step_scheduled_animation` | func | Dispatches phase, ticks animation, and steps scheduled scripts. |
| `st18 80101AE4` | `Stg_step_sine_height` | func | The name is proposed because lint needs a body edit. |
| `st18 80101C08` | `Stg_build_object_matrix` | func | The proposed name denotes object-matrix and intensity construction. |
| `st18 80101D94` | `Stg_spawn_type_0B` | func | The proposed name denotes allocation of a type-0x0B small-pool slot. |
| `StgInitA.f04/fC/fD/fE; StgInitB.f08/fF/f10/f11` | `first_{script,value,previous,index}; second_{script,value,previous,index}` | fields | The proposed names describe first and second vertex-script cursor fields. |
| `st1e/text` `func_80100D84` | `Stg_reset_linked_records` | func | adopted m7-remb3 r1 (MATCHING, fixture removed); see the m7-remb3 adoption row below. At frame zero requests entry 5, resets f24 and clears mask 0x02 in three linked records. |
| `shl_0a func_800D8854` | `Shl_initialize_ballistic_shell` | func | behaviour: state 0 of D_800D8F50; player pitch and record heading form velocity, player variant selects width/damage, sound 0x12F. Unique body; callers/table are in this unit. |
| `shl_0a func_800D8A88` | `Shl_update_ballistic_shell` | func | proposed; behaviour: hit/f7C termination with radial burst and sound 0x130, otherwise ballistic motion and size animation. Rename deferred: existing D12 identical arms cannot be changed in this naming-only task. |
| `shl_0a func_800D8BE8` | `Shl_spawn_shell_burst` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): termination helper allocates a central effect and four/eight radial effects selected by D_800B56F4. The FUNCTIONAL flight caller `func_800D8A88` only has its call renamed (PC wraps renamed by tools/rename.py). |
| `shl_0a func_800D8E48` | `Shl_update_shell_contact` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): width at +0x98, current/saved positions and player damage feed func_8003430C with f0C-dependent contact mask. |
| `shl_0a D_800D8F10` | `Shl_shell_widths` | data | behaviour: initializer selects width at +0x98 by player variant; the contact helper passes that halfword as both endpoint widths. All users are in this file. |
| `shl_0b func_800D8854` | `Shl_initialize_timed_effect` | func | behaviour: state 0 of D_800D8F88 sets timer 240, player-selected tint/damage, matrix/velocity, contact mask 0x4000 and sound 0x132. Unique body; callers/table are in this unit. |
| `shl_0b func_800D8AAC` | `Shl_update_airborne_effect` | func | behaviour: state 1 advances the effect, transitions to grounded state on collision and frees it on missing floor/f7C/empty tile. Unique body; state table is in this unit. |
| `shl_0b func_800D8C1C` | `Shl_update_grounded_effect` | func | behaviour: state 2 snaps motion to floor and decrements the existing timer, then reloads 60 and selects timed state 3; refreshes contact mask 0x6000. Unique body; state table is in this unit. |
| `shl_0b func_800D8E64` | `Shl_update_effect_contact` | func | behaviour: state helpers register contact at position y minus 0x28 with caller mask and tail.ending damage, then clear the four result words. Unique body; game callers are all in this file; PC doubles/configuration move with it. |
| `shl_0b func_800D8EF4` | `Shl_spawn_ending_effect` | func | behaviour: ending states allocate one effect at the source position with f0D picked by tail.alternate through the ending-variant table. Unique body; game callers are all in this file; PC doubles/configuration move with it. |
| `shl_0b D_800D8F98` | `Shl_ending_effect_variants` | data | behaviour: ending-effect allocation maps tail.alternate to StgFx.f0D. All users are in this file. |
| `shl_0c func_800D8840` | `Shl_initialize_player_bound_effect` | func | behaviour: state 0 of D_800D90EC seeds aim, scale and position from the player, registers contact and plays sound 0x134. Unique body; state table is in this unit. |
| `shl_0c func_800D8A88` | `Shl_update_player_bound_effect` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): state 1 of `Shl0c_state_handlers`: follows the player aim and f3C8, reports contact/proximity at player +0x44C, ends on the player gate or the +0x55A timer with sound 0x135. The formlint plain forms (s16 casts, u32 locals) applied, the two `& 0xFF` masks commented NEEDED. |
| `shl_0c func_800D8D28`, `shl_0d func_800D8A6C` | `Shl_test_player_effect_end` | func | behaviour (m7-shlname1 r1, the earlier proposal applied to both copies): termination gate returns zero only for overlapping player flag masks and successful func_8004324C; the shl_0d copy takes an unused record parameter. |
| `shl_0c func_800D8D74` | `Shl_update_player_effect_contact` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): two func_800341BC areas ahead of the fixed position use D_800D90AC[f0F], then clears their results. The s16 casts removed (formlint plain form). |
| `shl_0c func_800D8E8C` | `Shl_test_nearby_record_bearing` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): scans D_8009CF88 live records with squared distance <=999999 and an open bearing interval around player yaw, half-angle from the variant table. |
| `shl_0c D_800D90CC` | `Shl_record_bearing_half_angles` | data | behaviour: nearby-record query selects the open bearing-window half-angle by f0F. All users are in this file; same-address symbols in shl_06/08 belong to separate overlays. |
| `shl_0d 0x800D8840` | `Shl_initialize_segmented_beam` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): state 0 seeds the beam from the player's slot-0xD variant, builds transform and contact segments and plays sound 0x136. The extentlint finding fixed: the row view goes through `PL_WORK.f4F4` (tools/diff.py MATCH). |
| `shl_0d 0x800D8988` | `Shl_update_segmented_beam` | func | proposed; FUNCTIONAL: grow level, probe path, expire on player gate/timer. |
| `shl_0d 0x800D8AB8` | `Shl_update_beam_transform` | func | behaviour (m7-shlname1 r1, the earlier proposal applied): aim/origin matrix from D_800B5578, path step and level-dependent beam length. |
| `shl_0d 0x800D8D08` | `Shl_update_beam_contact` | func | proposed; FUNCTIONAL: register full/short beam segments, clear contacts. |
| `shl_0d 0x800D9010` | `Shl_probe_beam_path` | func | behaviour: first path hit index plus one; optional effect 0x8A at start. |
| `shl_0d 0x800D91FC` | `Shl_test_beam_contact` | func | behaviour: any full-segment contact word has flags outside address mask. |
| `shl_0d D_800D9268` | `Shl_beam_widths` | data | proposed; width at +0xC0 feeds contact endpoints; initializer extent finding defers it. |

| Address | Name | Kind | Source |
|---|---|---|---|
| main `0x800394AC` | `Camera_reverse_transition` | func | proposed: reverses active camera progress, restores its saved view and derives target Y from the player; otherwise resets motion settings. MATCHING m7-solsw96; callers and fixture consumers outside pool, symbol retained. |
| main `0x800A3958` | `Camera_work` | data | proposed: the 0xE4-byte CameraWork scene-camera block. Shared consumers outside pool; symbol retained. |
| main `0x800B51C6` | `Player_pos_y` | data | proposed: signed PL_WORK.pos.y halfword (playerpos.h), used for target height. Shared consumers outside pool; symbol retained. |
| `shl_02 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_02 func_800D8C4C` | `Shl_update_aimed_shot` | func | Behaviour (m7-solsw92 r1 proposal, applied to this copy by m7-shlname1 r1): This function updates the aimed shot and its saved positions, then registers its collision span. The stage copies keep their address names (lane6 files); the family name is proposed for them: `st05:func_80126D98`, `st0a:func_801135CC`, `st0c:func_8010A9E8`, `st10:func_8010B3A4`, `st11:func_80107B00`, `st17:func_80112CCC`. |
| `shl_02 func_800D8F08` | `Stg_shot_fx_spawn` | func | Behaviour (m7-solsw92 r1 proposal, applied to this copy by m7-shlname1 r1): This function copies shot position and velocity into an allocated effect. The stage copies keep their address names (lane6 files); the family name is proposed for them: `st05:Stg_shot_fx_spawn`, `st0a:func_80113888`, `st0c:func_8010ACA4`, `st10:func_8010B660`, `st11:func_80107DBC`, `st17:func_80112F88`. |
| `shl_02 D_800D9014` | `Shl02_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_06 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_06 func_800D8854` | `Shl06_initialize_spread_shots` | func | Behaviour (proposed; m7-solsw92 r1): This function aims the original shot, then attempts two extra shots and up to two additional pairs. The name remains proposed while the function is FUNCTIONAL, and its existing assembly-derived fixture is retained. |
| `shl_06 func_800D8C2C` | `Shl06_spawn_impact` | func | Behaviour (m7-solsw92 r1): This function allocates an impact effect at the shot position when contact ends flight. |
| `shl_06 func_800D8D28` | `Shl06_register_collision` | func | Behaviour (m7-solsw92 r1): This function registers the current and previous shot positions with extent 0x20. |
| `shl_06 func_800D8DD8` | `Shl06_copy_shot` | func | Behaviour (m7-solsw92 r1): This function copies the shot's type, owner, position, fixed-point coordinates and heading to a fresh slot. |
| `shl_06 func_800D8E44` | `Shl06_launch_shot` | func | Behaviour (m7-solsw92 r1): This function launches a shot using the supplied pitch and yaw with random pitch and speed variation. |
| `shl_06 D_800D90CC` | `Shl06_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_06 D_800D909C` | `Shl06_display_size_pairs` | data | Behaviour (m7-solsw92 r1): Six word pairs in this table supply shot display bytes +0x96 and +0x97, with f09 selecting the pair. |
| `shl_03 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_03 func_800D8854` | `Shl03_initialize_shot` | func | Behaviour (m7-solsw92 r1): This function initializes an accelerating shot from the player aim and heading. |
| `shl_03 func_800D8C6C` | `Shl03_spawn_impact` | func | Behaviour (m7-solsw92 r1, renamed when MATCHING in m7-retry20c r1): This function allocates an impact effect at the shot position when contact ends its flight. |
| `shl_03 func_800D8D5C` | `Shl03_register_collision` | func | Behaviour (m7-solsw92 r1): This function registers the current and previous shot positions with the player-selected extent. |
| `shl_03 D_800D8E34` | `Shl03_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses byte +0x08 to index this state-handler table. |
| `shl_03 D_800D8E24` | `Shl03_collision_extents` | data | Behaviour (m7-solsw92 r1): The initializer copies the selected byte to +0x98, and collision registration uses that value for both extents. |
| `shl_03 D_800D8E2C` | `Shl03_impact_variants` | data | Behaviour (proposed; m7-solsw92 r1): The impact helper writes the player-selected byte from this table to effect f0D. The name is proposed because its substitution selects lint that requires a body edit. |
| `shl_04 func_800D8804` | `Stg_dispatch_state` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08 through its local handler table. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_04 func_800D8840` | `Shl04_initialize_follow` | func | Behaviour (m7-solsw92 r1): This function clears the near-object mask and frame counter, then enters the follow state. |
| `shl_04 func_800D89F8` | `Shl04_register_follow_collision` | func | Behaviour (m7-solsw92 r1): This function registers the followed object's transformed position and its extrapolated position. |
| `shl_04 func_800D8AE4` | `Shl04_update_follow_matrix` | func | Behaviour (proposed; m7-solsw92 r1): This function transforms D_800DD600's offset through the followed object's base matrix. The name remains proposed while the function is FUNCTIONAL, and its existing assembly-derived fixture is retained. |
| `shl_04 D_800D8C44` | `Shl04_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_07 func_800D8804` | `Stg_dispatch_state` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08 through its local handler table. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_07 func_800D8840` | `Shl07_initialize_attraction` | func | Behaviour (proposed; m7-solsw92 r1): This function clears the near-object mask and frame counter, then enters the attraction state. The name is proposed because unused frame space has only an other-overlay witness. |
| `shl_07 func_800D888C` | `Shl07_attract_effects` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function moves nearby variant-0x87 effects toward the owner using the selected radius and speed. |
| `shl_07 D_800D8C28` | `Shl07_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_07 D_800D8C30` | `Shl07_attraction_speeds` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): D_800B56E0 selects a speed from this table; positive values scale normalized effect motion, and nonpositive values select relocation. |
| `shl_08 func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function runs the shell state selected by f08, then queues its contact target and clears f7C. The complete family membership is recorded in [the task log](naming-log.md#m7-solsw92-r1). |
| `shl_08 func_800D8854` | `Shl08_initialize_homing_shot` | func | Behaviour (m7-solsw92 r1): This function initializes an aimed shot with random spread, a matrix and four saved trail positions. |
| `shl_08 func_800D8AE0` | `Shl08_update_homing_shot` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function updates shot history, steering toward stored target coordinates while homing is active. |
| `shl_08 func_800D8E38` | `Shl08_register_collision` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function registers current and previous shot positions with extent 0x30. |
| `shl_08 func_800D8F0C` | `Shl08_spawn_impact` | func | Behaviour (m7-solsw92 r1, renamed when MATCHING in m7-retry20c r1): This function allocates an impact effect at the source position after shot contact. |
| `shl_08 func_800D8F98` | `Shl08_draw_trail` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function queues four shaded 3D lines from the shot through its four saved positions. |
| `shl_08 D_800D90E8` | `Shl08_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher uses f08 to index this state-handler table. |
| `shl_08 D_800D90F0` | `Shl08_impact_variants` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): The impact helper writes the selected byte from this table to effect f0D. |
| `shl_08 D_800D90D8` | `Shl08_speed_scales` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): D_800B56E6 selects a value from this table that multiplies each shot velocity component. |
| `shl_08 D_800D90F8` | `Shl08_trail_colours` | data | Behaviour (m7-solsw92 r1): Five colours in this table supply successive shaded-line endpoints along the four-segment trail. |
| `shl_05 func_800D8804` | `Shl05_dispatch_and_register_shot` | func | Behaviour (m7-solsw92 r1): This function runs the shot state, then registers its display position for contact. |
| `shl_05 func_800D8928` | `Shl05_initialize_shot` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-rul28b r1 once MATCHING): state 0 of a shot (the siblings `Shl05_update_flying_shot`, `Shl05_update_landed_shot` are states 1 and 3); sets the velocity from the aim and the player-selected scale, the display fields and the distance, and queues the firing sound. |
| `shl_05 func_800D8B90` | `Shl05_update_flying_shot` | func | Behaviour (m7-solsw92 r1): This function advances the flying shot, motion history and six-frame display cycle. |
| `shl_05 func_800D8D60` | `Shl05_release_shot` | func | Behaviour (m7-solsw92 r1): This function refreshes the shot's display and position from its fixed-point coordinates. |
| `shl_05 func_800D8DF4` | `Shl05_update_landed_shot` | func | Behaviour (m7-solsw92 r1): This function advances the landed shot and display cycle, updating the distance value. |
| `shl_05 func_800D8FEC` | `Shl05_refresh_shot_display` | func | Behaviour (m7-solsw92 r1): This function refreshes the shot's display position and motion history from fixed-point coordinates. |
| `shl_05 func_800D90B0` | `Shl05_resolve_shot_contact` | func | Behaviour (m7-solsw92 r1): This function tests terrain contact, reflects or stops the shot and returns whether it settled. |
| `shl_05 0x800D935C`, `st00 0x80110070`, `st05 0x80122764`, `st06 0x8011DEA8`, `st09 0x80113878`, `st0a 0x80112638`, `st0b 0x80111558`, `st13 0x80102C7C`, `st14 0x801107AC` | `Stg_integrate_clamped_velocity` | func | Behaviour (proposed m7-solsw92 r1; adopted m7-famren1 r1, one `[sym]` commit for all nine, identical asm): adds acceleration to the shot velocity, clamps each component and advances fixed-point position. MATCHING since m7-selfstore1 (six copies) and m7-selfstore2 (`st05`, `st0a`, `st13`). |
| `shl_05 func_800D9450` | `Shl05_fill_impact_effect` | func | Behaviour (m7-solsw92 r1): This function initializes an allocated impact effect at the source shot position. |
| `shl_05 func_800D94C0` | `Shl05_update_distance_value` | func | Behaviour (m7-solsw92 r1): This function stores the scaled distance from the player to the shot in D_800D9600. |
| `shl_05 func_800D9508` | `Shl05_distance_3s16` | func | Behaviour (m7-solsw92 r1 proposal `Math_distance_3s16`, applied by m7-shlname1 r1 under an overlay name): returns the integer distance between two three-coordinate positions using SquareRoot0. Main's copy holds `Math_distance_3s16`, a global the overlay cannot define again; st05 `func_80118D74` keeps its address name (lane6). |
| `shl_05 func_800D9574` | `Stg_fill_position_effect_19` | func | Behaviour (m7-solsw92 r1 proposal, applied to this copy by m7-shlname1 r1): This function fills a kind-1, variant-0x19 effect at the source position. The stage copies keep their address names (lane6 files); the family name is proposed for them: `st00:func_801101BC`, `st05:func_801228B0`, `st06:func_8011DFF4`, `st09:func_801139C4`, `st0a:func_80112784`, `st0b:func_801116A4`, `st13:func_80102DC8`, `st14:func_801108F8`. |
| `shl_05 D_800D95EC` | `Shl05_state_handlers` | data | Behaviour (m7-solsw92 r1): The dispatcher indexes this state-handler table with f08 before registering the shot display position. |
| `shl_05 D_800D9600` | `Shl05_player_distance` | data | Behaviour (m7-solsw92 r1): The distance helper stores the player-to-shot distance divided by 64 below 0x1C00, or 0x80 at and above that threshold. |
| `shl_05 D_800D95BC` | `Shl05_display_size_pairs` | data | Behaviour (m7-solsw92 r1): Six word pairs in this table supply display bytes +0x96 and +0x97, with f09 selecting the pair. |
| `shl_05 D_800D95C0` | `Shl05_display_heights` | data | Behaviour (m7-solsw92 r1): This interior symbol starts four bytes into Shl05_display_size_pairs, and stride-two reads supply display byte +0x97. |
| `shl_09 func_800D8804` | `Shl09_dispatch_effect` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function clears mask 0x80 from the effect selector and runs the selected D_800D9730 handler. |
| `shl_09 func_800D8848` | `Shl09_dispatch_attached_state` | func | Behaviour (m7-solsw92 r1 proposal `Stg_dispatch_state`, applied by m7-shlname1 r1 with an own name): runs the effect state selected by f08 through `Shl09_attached_states`. shl_09 holds three copies of the dispatch family, so each takes its table's name instead of the family name. |
| `shl_09 func_800D8884` | `Shl09_initialize_attached_effect` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function initializes an effect at the player attachment position and copies its motion history. |
| `shl_09 func_800D896C` | `Shl09_update_attached_effect` | func | Behaviour (m7-solsw92 r1): This function follows the player attachment position and refreshes matrix and collision until the timer expires. |
| `shl_09 func_800D8A5C` | `Shl09_dispatch_flying_state` | func | Behaviour (m7-solsw92 r1 proposal `Stg_dispatch_state`, applied by m7-shlname1 r1 with an own name): runs the effect state selected by f08 through `Shl09_flying_states`. shl_09 holds three copies of the dispatch family, so each takes its table's name instead of the family name. |
| `shl_09 func_800D8A98` | `Shl09_initialize_flying_effect` | func | Behaviour (m7-solsw92 r1): This function initializes a flying effect at the player attachment position using current aim and yaw. |
| `shl_09 func_800D8C64` | `Shl09_update_flying_effect` | func | Behaviour (m7-solsw92 r1): This function advances the flying effect and its saved positions, then refreshes collision. |
| `shl_09 func_800D8D68` | `Shl09_fade_flying_effect` | func | Behaviour (m7-solsw92 r1): This function shrinks the flying effect matrix and fades its colour using the remaining-frame counter. |
| `shl_09 func_800D8E2C` | `Shl09_dispatch_transient_state` | func | Behaviour (m7-solsw92 r1 proposal `Stg_dispatch_state`, applied by m7-shlname1 r1 with an own name): runs the effect state selected by f08 through `Shl09_transient_states`. shl_09 holds three copies of the dispatch family, so each takes its table's name instead of the family name. |
| `shl_09 D_800D9730` | `Shl09_mode_handlers` | data | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): The dispatcher indexes this mode-handler table with f3 after clearing mask 0x80. |
| `shl_09 D_800D973C` | `Shl09_attached_states` | data | Behaviour (m7-solsw92 r1): The first mode dispatcher indexes this state-handler table with f08. |
| `shl_09 D_800D9744` | `Shl09_flying_states` | data | Behaviour (m7-solsw92 r1): The flying-mode dispatcher indexes this state-handler table with f08. |
| `shl_09 D_800D9750` | `Shl09_transient_states` | data | Behaviour (m7-solsw92 r1): The third mode dispatcher indexes this state-handler table with f08. |
| `shl_09 func_800D8E68` | `Shl09_initialize_transient_effect` | func | Behaviour (m7-solsw92 r1): This function initializes the transient effect display, first table-driven size pair and frame counter. |
| `shl_09 func_800D8EDC` | `Shl09_update_transient_effect` | func | Behaviour (m7-solsw92 r1): This function advances the transient effect frame and loads its display size pair from D_800D9724/D_800D9725. |
| `shl_09 func_800D8F50` | `Shl09_register_attached_effect` | func | Behaviour (proposed; m7-solsw92 r1): This function builds the effect matrix from the player matrix and registers its offset collision span. The name is proposed because its substitution selects lint that requires a body edit. |
| `shl_09 func_800D922C` | `Shl09_register_forward_span` | func | Behaviour (m7-solsw92 r1): This function registers a forward span below the player using current aim and the player's slot-9 contact value. |
| `shl_09 func_800D9398` | `Shl09_register_flying_collision` | func | Behaviour (m7-solsw92 r1): This function registers the flying effect's current and previous positions with radii 8 and 0x5C. |
| `shl_09 func_800D942C` | `Shl09_spawn_flying_child` | func | Behaviour (m7-solsw92 r1, renamed when MATCHING in m7-retry20c r1): This function allocates a flying-mode child carrying the source effect type and owner. |
| `shl_09 func_800D947C` | `Shl09_spawn_forward_effect` | func | Behaviour (m7-solsw92 r1, renamed in m7-retry20c r1, FUNCTIONAL with its test since r2): This function allocates a transient effect carrying the source effect type and owner. |
| `shl_09 func_800D9570` | `Shl09_copy_attachment_position` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function copies D_800B5578 into the effect's position, fixed-point coordinates and display position. |
| `shl_09 func_800D9608` | `Shl09_calculate_forward_step` | func | Behaviour (m7-solsw92 r1 proposal, applied by m7-shlname1 r1): This function writes a three-component forward step from current aim, player yaw and the supplied length. |
| `shl_09 D_800D9724` | `Shl09_display_size_pairs` | data | Behaviour (m7-solsw92 r1): Byte pairs in this table supply transient-effect display bytes +0x96 and +0x97. |
| `shl_09 D_800D9725` | `Shl09_display_heights` | data | Behaviour (m7-solsw92 r1): This interior symbol starts one byte into Shl09_display_size_pairs, and stride-two reads supply display byte +0x97. |
| `shl_09 D_800D9758` | `Shl09_attachment_offsets` | data | Behaviour (m7-solsw92 r1): The player level selects a multiplier from this table for the collision offset derived from the player matrix. |
| `shl_09 D_800D9778` | `Shl09_attachment_radii` | data | Behaviour (m7-solsw92 r1): The player level selects a radius from this table for both extents of attached-effect collision registration. |
| `shl_09 D_800D9798` | `Shl09_attachment_scales` | data | Behaviour (m7-solsw92 r1): The player level selects y and xz matrix scale adjustments from this table, and each adjustment is added to 0x1000. |
| `shl_09 D_800D9704` | `Shl09_flying_contact_values` | data | Behaviour (m7-solsw92 r1): The player level selects the flying-effect contact value from this table. |
| `shl_09 D_800D97D8` | `Shl09_forward_radii` | data | Behaviour (m7-solsw92 r1): The player level selects a radius from this table for both extents of the forward collision span. |
| `shl_03 func_800D8CF4`, `shl_06 func_800D8CC0` | `Shl_spawn_trail_effect` | func | Behaviour (m7-solsw92 r1): This function allocates a kind-1, variant-0x83 trail effect at the source position. The 104-byte exact family contains only the shl_03 and shl_06 copies, and Shl03_update_shot is the only direct C caller. |
| `StgRec.f08`, `StgHdlRec.f08`, `StgFx.f08` | `step` | field | Behaviour (proposed; m7-solsw92 r1): The byte at +0x08 selects state handlers and advances during initialization. The field name is proposed because the shared headers and their other users are outside this pass. |
| main `0x800331A0` | `Actor_bone_pose_build` | func | proposed; behaviour: builds one bone pose matrix and weighted point. Rename reaches the non-pool Actor_pose_build caller and shared fixture references. |
| `st05 func_8011CF8C` | `func_8011CF8C` (retained) | func | m7-retry15b r1/r2: Allocates four kind-3 effects from four source steps, reading each source halfword directly at its store. The visual effect is unidentified; address name retained. |
| `0x80018534` | `Load_screen_spin_step` | func (proposed) | m7-lastasm3 r1, behaviour: a loading-task step (its slot in the step table not checked): rotates and scales the 18 points (`Load_screen_transform_points`) by the step counter `D_80098A6C` (no turn for picture 1), fills and links the buffer's ten POLY_FT4s with the picture's colour and page; after 0x40 steps turns the fade overlay on and advances the step. FUNCTIONAL, `src/pc/functest/func_80018534.c`; locals `step`, `pic`, `col`, `page`, `corner` |
| `0x8001CC7C` | `Cd_read_buffer_start` | func (proposed) | m7-lastasm3 r1, behaviour: state 2 of `Cd_state_read_buffer` calls it: resets the CD state bytes, takes the LBA and size of `Cd_file_table[file]`, installs `Cd_ready_cb_buffer` and sends the seek and the read. FUNCTIONAL, `src/pc/functest/func_8001CC7C.c` |
| `0x80012A5C` | `Debug_mem_view_draw` (was `func_80012A5C`) | func | Behaviour (m7-structural1): the crash viewer prints 16 eight-byte rows as words, halfwords or bytes. MATCHING. |
| `0x8002DE5C` | `func_8002DE5C` (retained) | func | m7-lastasm3 r1: two backward sweeps handing every flagged 0x560-byte record to `func_8002DEEC`; the records are not identified (see the `0x8002DEEC` row), so no name. FUNCTIONAL, `src/pc/functest/func_8002DE5C.c` |
| `st0a 0x80107380`, `st0b 0x80109C08`, `st11 0x80103F5C`, `st1b 0x80104E4C` | `Stg_player_in_front_box` | func (proposed) | Rotates a forward offset by f56 and tests the player X/Z against the resulting unsigned bounds; attested master family name. Deferred because st0b callers expose inherited form findings; [task log](naming-log.md#m7-names18-r1). Still deferred: the decomp, lane4 and lane6 branches change other copies' files; [task log](naming-log.md#m7-names42-r1). m7-names45 r1 adds st1b `0x80104E4C`, deferred because the other `func_` copies lie in overlays other lanes are renaming; [task log](naming-log.md#m7-names45-r1). |
| `st0a 0x80113888`, `st11 0x80107DBC`, `st0c 0x8010ACA4` | `Stg_shot_fx_spawn` | func (proposed) | Allocates and initializes a shot effect; attested master st05 family name. Deferred because lane3 changes the st17 family file; [task log](naming-log.md#m7-names18-r1). Still deferred: the decomp and farmhits branches change the st17 and st10 copies' files; [task log](naming-log.md#m7-names42-r1). m7-names45 r1 adds st0c `0x8010ACA4`, deferred for the same reason; [task log](naming-log.md#m7-names45-r1). |
| `st11 0x8010011C` | `Stg_entry_setup` | func (proposed) | FUNCTIONAL copy of the master `Stg_entry_setup` family (st0a, st17, st1d copies already FUNCTIONAL under that name), so it keeps `func_8010011C`. Deferred because the decomp branch changes the st17 and st1d copies' files; [task log](naming-log.md#m7-names42-r1). |


### m7-solsw136 r1

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st1a 0x80118440` | `func_80118440` | func | kept (MATCHING): copies the prior pose, dispatches a step with the cursor block, updates the byte sequences and animation, and gates func_8002C8CC on block byte +0x12. The object kind is unknown. Locals: header, obj, anim_id, cursor_block. |
| `st0d func_80102068` | `func_80102068` (retained) | func | Behaviour (m7-solsw127 r1): Copies the actor motion to its previous-frame fields, dispatches D_8010D440[f08] with its init cursor, then updates the animation when fAC changes. The actor kind is unidentified, and the st17 family member is outside this pool. |
| `st0d func_80103828` | `func_80103828` (retained) | func | Behaviour (m7-solsw127 r1): Copies actor motion to its previous-frame fields, calls the state and init-script steps, then updates animation when fAC changes. The actor kind is unidentified; the function and shared globals retain their address names. |
| `st1d 0x8010253C` | `Stg_link_wait_step` | func (proposed) | Proposed in m7-solsw126 r1. Advances the signed timer at +0x430 to 60, then starts animation 7 for target 0xFF or updates the linked object's flags, resets the timer and advances state. See [m7-retry40b r1](naming-log.md#m7-retry40b-r1) for the typed timer form. |
| `st02 0x80100694` | `Stg_scene_link_flags_init` | func (proposed) | When the scene phase is zero, initializes scene globals and a linked record's flag, then starts the effect using the target at f30. See [m7-retry40b r1](naming-log.md#m7-retry40b-r1). |
| `st19 0x80113460` | `func_80113460` (retained) | func | Starts animation 6 on entry. In stages 0xA and 0x1E, applies selector 0xF to the actor's 0x4E0 block. The actor kind is unknown. |
| `st08 0x8010F6C4` | `Stg_route_limit_speed` | func (proposed) | Uses the relative position and speed of a route actor ahead on the same axis cell to limit this actor's target speed. See [m7-retry40b r1](naming-log.md#m7-retry40b-r1). |
| `st14 0x8010A138` | `Stg_state_tint_step` | func (proposed) | This function dispatches state handlers and updates tint bytes. The name is attested in master st13 and remains proposed because swfix changes st09 and st13 family files; [task log](naming-log.md#m7-names21-r1). |
| `st05 0x80118D74` | `Math_distance_3s16` | func (proposed) | This function returns the square root of the sum of three squared coordinate differences. The name is attested in master main and remains proposed because swfix changes st05 and shl_05 family files; [task log](naming-log.md#m7-names21-r1). |
| `st1c 0x80102D50` | `Stg_player_in_front_box` | func | the same function as st05 `0x8010FD68`, st0c `0x80105620` and st12 `0x80104470`, which carry this name (identical asm, `tools/families.py`): the player lies in a box in front of the object, half-size `margin`. MATCHING; m7-names33 r1: the rename stays in st1c (its nine call sites and three declarations, all in text.c) |
| `st05 func_8012B680` | `func_8012B680` (retained); `St05Row` fields `posX`, `posZ`, `rotY` at +0x18/+0x1A/+0x1C of `D_801379F8` | func, field | m7-retry17b r1: sets the player record's kind 3, f09 1 and fBD bit 0x10, then its saved position and y-rotation from the `D_801379F8` row of the object's f0F. What the row stands for (a door or warp target) is not proved, so the function keeps its address name. MATCHING; [task log](naming-log.md#m7-retry17b-r1) |

### m7-retry16e r2

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `st05 0x8011F660` | `func_8011F660` | func | kept (MATCHING): copies pos/fix/rot to their second copies, then calls the D_80131B9C handler at f08 and func_80120120 with the record and its +0x4E0 block; the object kind is unknown. Parameter `hdr`. |
| `main 0x8001F070` | `func_8001F070` | func | kept: one step of a scene-script record player (four frame counters, 8-byte records, -1 ends); the script format and its starter `func_8001F20C` are unidentified. Local `frame`. |
| `main 0x8001F158` | `func_8001F158` | func | kept: the record advance of `func_8001F070` without its frame test; same reasons. |
| `main 0x8002CA10` | `func_8002CA10` | func | kept (see the m7-card-t9zl rows): queues one record from a position for `func_8002CB18`. Locals `slot`, `height`. |
| `st1a 0x8011C620` | `func_8011C620` | func | kept: the init of one st1a object kind (scale/colour, row word from `D_800C1B6B`, pos/fix, an animation request served at once); the object is unknown. Local `sub`; file-local view `St1aRecTail` (`sub`, `flags` at 0x51C, `row` at 0x520). |
| `st1a 0x8011F3E0` | `func_8011F3E0` | func | kept: a two-state step (init with animation 0x14, then `func_8002FEA4` with f44 and an animation request in f0C/f0D); the object is unknown. Parameter `header`. |
| `main 0x80039A60` | `func_80039A60`; field `CameraWork.follow_state` (+5) | func / field | kept: runs one queued camera command (m7-cgen1b r1). The field is the state byte `func_80038894` switches on (0..6); this function sets it to 0, 4 or 6. The queue's users are not identified, so the function keeps its name. |
| `main 0x8002F420` | `Pool_free_or_shift` (was `func_8002F420`) | func | behaviour (m7-regperm1 r1, MATCHING): for each pool whose bit is set in `pools` (0x2..0x100: the actor, effect and object pools), every live slot with mask 0x20 of its byte +6 goes to the pool's shift handler with the 2D `offset` (`func_8002F884` / `func_8002F928` / `func_8002F998` add it to the record's positions; skipped when `offset` is NULL), every other live slot to the pool's free function (`func_80031824` and its five siblings). `Game_play_state` calls it with `0x1FE` and the camera move, or NULL. Parameters `pools`, `offset`; one record pointer per pool, `rec02` .. `rec100`, named by the pool's bit. Renamed with the four steps ("Renaming a symbol") |
| `0x8003B5B4` | `Stage_choice_setup` | func | Behaviour (m7-mainname1 r1). `func_8003AD14` calls it on a stage timer request. Clears the request, initializes the stage flag records through `func_8003B8B0` and `func_8003BA58`, and calls `Stage_choice_set` for matching Downtown or City Hall IDX records. |
| `st00 0x80119580` | `Stg_anim_palette16_step` | func | proposed (m7-frc2; MATCHING, but lane6 changes two st00 files that declare it, so the rename waits): the 16-colour twin of `Stg_anim_palette_step`, blending the previous and current RGB15 colours by `ticks_shown` / `entry_ticks` or copying the previous palette once at tick zero. `D_8011CF38` / `D_8011CF3A` (palette slot, fade flag, pairs by `script_id * 2`) keep their names. Locals already readable. |
| `st13 0x8010FD0C` | `func_8010FD0C` | func | kept (m7-frc2): forward drift along the +0x354 heading word, then on the animation's end an effect plus mode 7, or the fAC choice by sub flags mask 0x08; the object is unknown. Its twins st09 `func_8010F1B8` and st1a `func_8010F3E0` (other lanes' files) take one name together later. Locals `r`, `sub`, `fx`. |
| `st1a 0x80122A24` | `func_80122A24` | func | kept (m7-frc2, MATCHING now): the fade, the three or five heading effects toward the player and the countdown packed into the fB4 colour word; the object kind is unknown (the m7-swfixst1a proposal was dropped in review). Locals `heading`, `effect_count`, `effect_index`, `effect`. |
| `st0d 0x80108468` | `Stg_rowtab_create` | func | kept (m7-frc2, MATCHING now; the name and the long comment stand). Locals already readable. |

| `st0a 0x80108334`, `st17 0x80101A14` | `Stg_rowtab_create` | func | kept (m7-rul111a r1, Carry Q1 MATCHING family); behaviour and existing long comments stand; `row_entries` names the current row's group of eight entries. See [naming audit](naming-log.md#m7-rul111a-r1). |
| `main 0x800123FC` | `Frame_vsync_cb` | func (proposed) | behaviour (m7-rul111b r1, MATCHING): the VSync callback (`VSyncCallback` in `func_80011F04` and `func_80012C80`): adds 1 to `Frame_vsync_count` and returns it; the main-EXE twin of `Logo_vsync_cb`. Kept `func_`: the rename needs `config/symbols.us.main.txt`, which master changed after this branch's base. |
| `main 0x8002D464` | `Effect_take_prim28` | func (proposed) | behaviour (m7-rul111b r1, MATCHING): takes the next 0x28-byte primitive from the cursor at scratchpad 0x70, queues its address in `D_800BE6D8` (count `D_800988FC`, drawn by `func_8002D50C`) and returns it; 0 with 0x100 queued. Local `n` to `count`. Kept `func_`: the overlays' callers are in other lanes' files and `config/symbols.us.main.txt` changed on master. |
| `main 0x8002D4B8` | `Effect_take_prim20` | func (proposed) | behaviour (m7-rul111b r1, MATCHING): `func_8002D464` for 0x20-byte primitives. Local `n` to `count`. Kept `func_` for the same reasons. |
| `main 0x8002DDA0` | `func_8002DDA0` | func | kept (m7-rul111b r1, MATCHING): copies words 1..3 of a 16-byte table row to an unaligned destination through a stack temporary; nothing calls it by name and the table is not identified (its twin `func_8002DD68` is unnamed too). Local `word1` (the carry Q2 temp). |
| `main 0x8003D6DC` | `func_8003D6DC` | func | kept (m7-mainr1 r1, MATCHING): an actor's turn action: picks animation 0x40 / 0x60, 0 (standing) or 0xD (turning) from +0x174 and the turn buttons +0x11C / +0x128 / +0x12A, then steps the turn with `func_80042044`. Which action-table slot runs it is not identified, so the function keeps `func_`. Locals `a` / `b` to `turn_step` / `turn_limit` (`func_80042094`'s parameter names), `w` to `left`, `both` to `turn_buttons`. |
| `st0d 0x80109498` | `func_80109498` | func | kept (m7-rul111i r2, MATCHING): Writes a spark quad from the life-indexed UV table and the supplied color. It runs only in the first two phases; the spark family has no established name. |
| `st00 0x80113C30` | `func_80113C30` | func | kept (m7-rul111i r2, MATCHING): Spawns a kind-1, sub-kind-4 effect at the record's f38 x/z position. The owning object and its caller are unidentified, so the function keeps its offset name. |
| `st06 0x801188E4` | `func_801188E4` | func | kept (m7-rul111i r2, MATCHING): Allocates a record, copies pose fields and initializes its HUD row. Returns 1 on allocation failure. The owning object is unidentified. |
| `st0b 0x80109CB0` | `Stg_rowtab_create` | func | kept (m7-rul111i r2, MATCHING): Builds a row table owned by the supplied stage record; returns NULL on failure. The table callers and meaning of its tag bytes remain unidentified. |
| `st17 0x8010D908` | `func_8010D908` | func | kept (m7-rul111i r2, MATCHING): Advances the 0x100-step counter ramp, dispatches its 24-step selections and updates pos.y. The owning object and the wave table remain unidentified, so the offset names stay. |
| `st13 0x8010C64C` | `func_8010C64C` | func | kept (m7-rul111i r2, MATCHING): Spawns a positioned effect, restores the source pose and plays sound 0xB2. Returns whether allocation succeeded; the owning object is unidentified. |
| `st13 0x80107340` | `func_80107340` | func | kept (m7-rul111i r2, MATCHING): Checks scene flags for the record selection, plays its sound and sets its timer. The scripted object is unidentified, so its offset name stays. |
| `st13 0x8010750C` | `Stg_obj_init_child` | func | kept (m7-rul111i r2, MATCHING): Initializes the object and its child, then runs the next setup step. The child purpose and the remaining offset fields are unidentified. |
| `st13 0x80107640` | `func_80107640` | func | kept (m7-rul111i r2, MATCHING): Runs the scene-flag wait and timer step, updating the player and child on completion. The owning scripted object is unidentified, so its offset name stays. |
| `st13 0x8010F4A0` | `func_8010F4A0` | func | kept (m7-rul111i r2, MATCHING): Advances the motion action and chooses the next state from its collision result and flags. The object kind is unidentified, so its offset name stays. |
| `st13 0x8010C0DC` | `func_8010C0DC` | func | kept (m7-rul111i r2, MATCHING): Runs the record state step, including player checks, sound and control-field updates. The object kind is unidentified, so its offset name stays. |
| `st1a 0x801206A0` | `func_801206A0` | func | kept (m7-rul111i r2, MATCHING): Initializes animation and motion, clamps the height against ground minus 0x82 and seeds the sub-record. The object kind and motion table are unidentified, so their offset names stay. |
| `st05 0x801244DC` | `func_801244DC` | func | kept (m7-rul111i r2, MATCHING): Initializes animation and motion, clamps the height against ground minus 0x82 and seeds the sub-record. The object kind and motion table are unidentified, so their offset names stay. |
| `st15 0x80101DF8` | `func_80101DF8` | func | kept (m7-smb1 r1, MATCHING): the init step of the spinning object `func_80101FA4` (model, scale, grey pad on the six f180 entries, spin angle f0E/f0F cleared); the object is unknown. Locals `i`, `bright`. [Log](naming-log.md#m7-smb1-r1) |
| `st1a 0x80119320` | `func_80119320` | func | kept (m7-smb1 r1, MATCHING): set-up of a foe record (four effect objects, hit points from `D_8009884C`, 90/60/40/10 % thresholds in `D_80139738`, a HUD row); the foe kind is unknown. Locals `blk`, `effect`, `hit_points`. [Log](naming-log.md#m7-smb1-r1) |
| `st0d 0x80104C9C` | `func_80104C9C` | func | kept (m7-remb1f r1, MATCHING): runs the player handover/camera sequence; its actor kind is unidentified. Locals `player`, `sound_id`, `set_flag_id`, `test_flag_id`, `camera_entry` replace register names. Camera fields and tables keep offset names pending field identity. |
| `st0d 0x8010A670` | `func_8010A670` | func | kept (m7-remb1f r1, MATCHING): allocates the companion record, copies its pose and initializes the parent matrix. Existing `rec` and `child` are descriptive; actor identity and dispatch role are unidentified, so global and field names remain. |
| `st05 0x8012916C` | `func_8012916C` | func | kept (m7-remb1f r1, MATCHING): allocates and links a companion, copies the parent pose and initializes its matrix. Parameter `obj` becomes `parent`; `child` stays. The owning actor kind and dispatch role are unidentified, so the function and fields keep their offset names. |
| `st1d 0x8010CDE4` | `func_8010CDE4` | func | kept (m7-remb2 r1, FUNCTIONAL after m7-remb3 review fix): Initializes two kind-0x48 children from the parent stored points and shares their slots with the linked record. Header, parent, linked record and child index locals are named; the object kind is unidentified. |
| `st13 0x8010EFD4` | `func_8010EFD4` | func | kept (m7-remb2 r1, FUNCTIONAL after m7-remb3 review fix): Runs the object step, follows ground height and emits effects from its stored point. Names the header, record, effects, next action and height locals; object kind and state meanings are unidentified, so function, table and member names stay. |
| `st1a 0x801131DC` | `func_801131DC` | func | kept (m7-remb3 r1, MATCHING): Advances the scene-driven script reset and cursors, then restores the pose and starts the next action. Names the scene record and event locals; object kind and event meanings remain unidentified. |
| `st1e 0x80100D84` | `Stg_reset_linked_records` (was `func_80100D84`) | func | behaviour (m7-remb3 r1, MATCHING): At f10 == 0, requests entry 5, clears mask 0x02 in three linked records and resets the f24 record pose, scale and action. Adopts the existing proposed name; linked actor roles remain unidentified. |
| `st03 0x8010641C` | `Stg_turn_relative_to_player` | func | behaviour (m7-remb5f r1, MATCHING): advances yaw against the player-position pair, choosing its order from f03/f0C; f66 limits the step and sub.flags mask 0x01 marks completion. `rec`, `sub`, `turn` describe their roles; remaining shared fields retain offset names. |
| `st04 0x8010967C` | `func_8010967C` | func | kept (m7-remb5f r1, MATCHING): Allocates and links a companion, copies the parent pose and initializes its matrix. The actor kind and dispatch role are unidentified; function and shared field names stay. Locals: `parent`. |
| `st05 0x80111CEC` | `func_80111CEC` | func | kept (m7-remb5f r1, MATCHING): Initializes the +0x328 object state from its near-object entry, places it on the ground and creates its companion. The object kind and motion table remain unidentified; function and shared field names stay. Locals: `companion`, `entry`. |
| `st08 0x8010683C` | `func_8010683C` | func | kept (m7-remb5f r1, MATCHING): Initializes motion and sub-state fields, grounds the record and installs D_80113AE8. The actor kind and table identity remain unidentified; function, global and shared field names stay. Locals: `rec`, `ground_height`. |
| `st09 0x80111218` | `Stg_turn_to_box_midpoint` | func | behaviour (m7-remh0 r1, MATCHING): chooses a box midpoint from the facing/player turn test, derives a twelve-frame yaw step, then turns and marks the sub-record complete. Locals `rec`, `turn_state`, `player`, `goal`; box tables and shared fields retain offset names. |
| `st0d 0x8010390C` | `Stg_step_scene_animation` | func | behaviour (m7-remh0 r1, MATCHING): advances the animation script against the scene phase/tick, applies movement and yaw, and selects the next script. Locals `fixed_step`, `position_step`, `scene_tick` describe their values; actor identity, script tables and shared fields retain offset names. |
| `st0f 0x80103A74` | `Stg_step_player_turn_sequence` | func | behaviour (m7-remh0 r1, MATCHING): turns toward the player, waits for the scene camera, turns back toward the saved sub-record yaw, and restores player flags. `pl` becomes `player`; `rec`, `sub`, `turn`, `phase` already describe their roles. Actor identity and shared fields retain offset names. |
| `st00 0x80108D48` | `Stg_turn_to_box_midpoint` | func | behaviour (m7-names58 r1, MATCHING): exact assembly family copy of st09 `Stg_turn_to_box_midpoint` at 0x80111218. Selects a box midpoint from player position and actor facing, then steps yaw and marks the linked turn complete. |
| `st00 0x80100598` | `St00_start_transition_from_event` | func | behaviour (m7-names58 r1, MATCHING): scans D_8011ADF8 and passes the first set scenario flag's transition mode to func_8001DDE4. |
| `st13 0x801079DC` | `St13_request_area_message_once` | func | behaviour (m7-names58 r1, MATCHING): requests stage text slot 4, entry 7 when scenario flags 0x4C and 0x644 are clear. Sets the message latch 0x644 on request and clears the area state. |
| `st03 0x8010E5C8`, `st05 0x80116668`, `st06 0x80115BAC`, `st08 0x80107C70`, `st0a 0x8010B938`, `st0c 0x801088B8`, `st10 0x801085DC`, `st12 0x80105308`, `st1b 0x80107334` | `Stg_leash_obj_init` | func | behaviour (m7-rulings2 r1, MATCHING, 9 copies): state 0 sets up the leash kind, saves its ground-relative position as home, seeds the wander countdown and starts animation. |
| `st0b 0x8010AE94` | `St0b_init_oscillating_actor` | func | behaviour (m7-rulings2 r1, MATCHING): initializes the oscillation and signed yaw step for kind 0x1D. |
| `st04 0x801067A8` | `St04_init_kind_13` | func | Kind 0x13 initializer. [Evidence](hard-m7-foundwork1.md) |
| `st17` record kind of `func_8010B7A4` / `func_8010B68C` | `St17CursorRec` (`points` 0x180, `cursor` 0x4E0) | type | layout (m7-matchsweep5 r1): fifteen 8-byte effect points read by index 0..14 and the cursor block whose words 0x24..0x30 hold the four effect records; offsets asserted. |
| `st17 0x8011BCC8` (`D_8011BCC8`) | `St17PointPick` (`point`, `drop`) | type | layout (m7-matchsweep5 r1): four 2-byte picks; splat's `D_8011BCC9` is `.drop` of entry 0. The table keeps its `D_` name (data only, no source name). |
| `0x80046F38` | `StgFx_refill_spray_entries` (was `func_80046F38`) | func | descriptive (m7-codegen5 r1): refills the five-word spray entries of `D_8009A6C0` (four types) from the 32-word tables of `D_8008A378` at the scratchpad phase, then the four-word entries of `D_8009A710` from `D_8008A578`; the spray code (`StgFx_spray` and its twin) points records at these entries. Its inlined helper is `StgFx_fill_spray_entry` (one entry of five words). Locals `phase`, `entry`. Renamed with `tools/rename.py` (the functest moved with it) |
| `st0d 0x80109944` | `St0d_animation_preview_init` | func | behaviour (m7-partstore1 r1, MATCHING): initializes the kind 0x55 preview actor and its selector. [Dispatch and field proof](hard-m7-partstore1.md#st0d-animation-preview) |
| st05 record kind of `func_8012BD2C` / `func_8012BF74` | `St05TrialRec` (`timer` 0x48) | type | layout (m7-ubmisc1 r1): the timed-trial kind; +0x48 is one 32-bit timer (cleared as a word, counted per frame, compared unsigned with `D_801379E4[f0F].limit[count]`, m7-union1 R1); offset asserted. |
| `0x8001FE38` | `func_8001FE38` → `Debug_text_append` (proposal) | func | Behaviour (m7-structural1). Writes the positioned debug text header, formatted bytes and a terminator at the shared cursor. Rename reaches callers in active lanes. |
| `main 0x800203A8` | `Debug_draw_text` (was `Debug_draw_text`) | func | Draws queued 8x8 debug glyphs, handles pad repeat and control bytes, and rewinds the queue. MATCHING. [Naming evidence](naming-log.md#m7-maincg2-r1) |

### m7-gtevz1

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `0x8002CBDC` | `Shadow_draw_queued_quad` (was `Shadow_draw_queued_quad`, then `Effect_draw_queued_billboard`) | func | Behaviour: projects a semi-transparent textured quad in the XZ plane at the shadow record's height and links it at OTZ / 2 after AVSZ4. Called by the queue drain `func_8002CB18`. MATCHING. |

### Actor reach box (m7-nearmain1 r1)

| Address | Name | Kind | Source |
| --- | --- | --- | --- |
| `main 0x800414F0` | `Actor_probe_reach_box` (was `Actor_probe_reach_box`) | func | Behaviour in `Actor_seek_target`: tests a pool object's rotated reach-box center against three probes along the actor's facing and returns the horizontal distance on a hit. |
| `shl_0a func_800D8804`, `shl_0b func_800D8804` | `Stg_dispatch_and_queue_contact` | func | Behaviour (m7-shlname1 r1, family name of m7-solsw92's proposal): runs the state handler selected by f08, then `func_80051BAC` queues the record and clears f7C; the same family as shl_02/03/06/08. The main and stage copies keep their address names (other lanes). |
| `shl_0c func_800D8804`, `shl_0d func_800D8804` | `Stg_dispatch_state` | func | Behaviour (m7-shlname1 r1, family name of m7-solsw92's proposal): runs the state handler selected by f08 through the overlay's table; the same family as shl_04/07. |
| `shl_0a D_800D8F50`, `shl_0b D_800D8F88`, `shl_0c D_800D90EC`, `shl_0d D_800D92B4` | `Shl0a_state_handlers`, `Shl0b_state_handlers`, `Shl0c_state_handlers`, `Shl0d_state_handlers` | data | Behaviour (m7-shlname1 r1): the overlay's dispatcher indexes this table by f08 and calls the entry, as `Shl02_state_handlers` ... `Shl08_state_handlers`. |
| `support 0x801D81B0` | `Support_open_step` | func | behaviour (m7-shlname1 r1): entry 0 of `Support_screen_handlers` (the table read in the split's data): sets the view and model command words and the player's start values, waits for the music request to clear, then moves to handler 1 with sound 0x2B. Test file renamed with it (`src/pc/functest/support_Support_open_step.c`). |
| `support 0x801D82DC` | `Support_main_menu_step` | func | behaviour (m7-shlname1 r1): entry 1 of `Support_screen_handlers`: the car menu (text entry 1); the choice indexes `Support_menu_choice_states` (handlers 3, 4, 2: Roll's talk, Data's talk, Leave); scene flag 0x24 jumps to handler 5. |
| `support 0x801D8448` | `Support_wait_text_set_result` | func | behaviour (m7-shlname1 r1): entry 6 of `Support_screen_handlers`: once the text state is not negative, the screen result `D_801DC210` takes the signed byte `D_801DC2A8`; then the draw. The step that selects handler 6 is not traced. |
| `support 0x801D8490` | `Support_draw_frame` | func | behaviour (m7-exclretry1 proposal, applied by m7-shlname1 r1): runs the four draw routines, then links the current big ordering table into entry 4 of the display buffer's table. Its test file moves with it (`support_Support_draw_frame.c`). |
| `support 0x801D816C` | `Support_step_screen` | func | proposed (m7-shlname1 r1): the per-frame entry: runs `Support_screen_handlers[D_801DC208[0]]` and returns the screen result `D_801DC210`. Main's `Support_screen_state` (`src/main/game_800155A4.c`) calls it by name, a file of another lane: the name stays a proposal. |
| `support D_801DC174` | `Support_screen_handlers` | data | behaviour (m7-shlname1 r1): seven screen handlers (open, car menu, Leave, Roll's talk, Data's talk, `func_801DBD78`, `Support_wait_text_set_result`) indexed by the state block's first byte. |
| `support D_801DC190` | `Support_menu_choice_states` | data | behaviour (m7-shlname1 r1): three index/step words (3, 4, 2) the car menu's choice stores into the state block's first word. |
| `support 0x801D8524` | `Support_draw_view` | func | behaviour (m7-shlname1 r1): the third draw routine: `Scene_view_draw` with the screen's four view words and the three words after them. |
| `support 0x801D85D4`, `support 0x801D869C` | `Support_model_a_init`, `Support_model_a_animate` | func | behaviour (m7-shlname1 r1): handlers 0 and 1 of `Support_model_a_handlers` (read in the split's data): place the first model record and select animation 1, then the per-frame animation tick (`func_80032488`). Handler 2 (`func_801D86BC`) is empty and keeps its address name. |
| `support 0x801D8704`, `support 0x801D87CC` | `Support_model_b_init`, `Support_model_b_animate` | func | behaviour (m7-solsw129 proposal for the init, applied by m7-shlname1 r1): handlers 0 and 1 of `Support_model_b_handlers`: place the second model record, then play a pending `Support_model_b_anim_request` or tick the animation. Its functest file moves with it. Handler 2 (`func_801D881C`) is empty. Which character each model is was not traced. |
| `support D_801DC19C`, `support D_801DC1A8` | `Support_model_a_handlers`, `Support_model_b_handlers` | data | behaviour (m7-shlname1 r1): three handlers each (init, animate, empty), indexed by the model record's byte +8. |
| `support D_801DC29C` | `Support_model_b_anim_request` | data | behaviour (m7-shlname1 r1): a halfword animation id the steps of Roll's screens set to 8 and `Support_model_b_animate` starts and clears; `Support_model_b_init` clears it. |
| `support 0x801D8B68` | `Support_interpolate_view` | func | behaviour (m7-shlname1 r1): each frame of a camera move sets the six live view words to (start * t + target * (16 - t)) >> 4 with the counter t. |
| `support 0x801D8CC8` | `Support_start_view_move` | func | behaviour (m7-shlname1 r1): copies the live view words to the move's start, takes the target from a row of the view table and sets the 16-frame counter. |
| `support 0x801DBC5C` | `Support_set_player_start` | func | behaviour (m7-shlname1 r1): writes a start table entry into the player's position (`Player_work` +0x14.., both copies) and the halfword at +0x56, and clears the motion fields; `Support_open_step` and the hand-over to the stage call it. |
