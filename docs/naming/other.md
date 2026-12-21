# Names: other

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the name rows of other, each under the heading and table header it had there; the prose of a section is in `docs/naming/notes.md`. A new row goes under its task's heading (add the heading and the table header when the section is new). A link `naming-log.md#x` in a row names a section now in `docs/naming-log/<unit>.md`.

### The START-screen steps and two actor steps (m7-userpath36, 2026-10-14)

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `0x8010324C` | same (st00) | func | kept (MATCHING since m7-stagebig1): the launch and bounce state handler of an actor slot of the first stage (a comment above the C says what it does); which actor it is, is not seen. Test `src/pc/functest/st00_func_8010324C.c` |

### The next play-path stops (m7-userpath37, 2026-10-14)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80103FAC` | same (st00) | func | kept: the turn pick of an actor slot of the first stage (group at +0x328); the actor is not seen |

### The save screen's real caller path (m7-card-t9p, 2026-10-12)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8130` | `Support_init` | func | behaviour: the SUPPORT overlay's first entry (main calls it once): clears the overlay's 4 KB work area and the 0xA4-byte state block at `D_801DC208` through `Memory_range_zero` |

### The card screens' route through the SUPPORT overlay (m7-card-t9q, 2026-10-12)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8594` | `Support_call_handler_a` | func | behaviour: calls the handler the table `D_801DC19C` gives for the low byte of `D_801EE008` (the first buffer's +8) with the buffer's address; the first of the four routines of `func_801D8490` |
| `0x801D86C4` | `Support_call_handler_b` | func | behaviour: the same for the second buffer (`D_801DC1A8`, `D_801EE808`, `0x801EE800`) |
| `0x801D8490` | `Support_draw_frame` | func (proposed) | behaviour: runs the four routines (the two above, `func_801D8524`, `Support_draw_models`), then links the big ordering table of the current buffer (scratchpad byte 0) into entry 4 of the display buffer's table. MATCHING (m7-exclretry1), test `src/pc/functest/support_func_801D8490.c` |

### The SUPPORT screen's steps and the scene view (m7-card-t9r, 2026-10-13)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8824` | `Support_roll_talk_step` (was `func_801D8824`) | func | measured: the "Talk to Roll" branch of the support car menu (the camera moves to Roll, her text starts at `SUPPORT_TEXT` entry 5, the menu returns when it ends: `pc_game --support-at` screenshots, docs/pc-card-t9.md T9r). MATCHING since m7-swfix15, renamed in m7-swfix16; test `src/pc/functest/support_Support_roll_talk_step.c` |
| `0x801DB8F8` | `Support_data_talk_step` (was `func_801DB8F8`) | func | measured: the "Talk to Data" branch of the support car menu (the camera moves to Data, his menu "Energy Charge / Save / Tell me... / Nothing" shows, "Save" opens the card screens: `pc_game --support-at` screenshots, docs/pc-card-t9.md T9s). MATCHING since m7-swfix15, renamed in m7-swfix16; test `src/pc/functest/support_Support_data_talk_step.c` |
| `0x801D8564` | `Support_draw_models` | func | behaviour: MATCHING; hands `func_80028F90` (a jointed model record drawer) each of the two command buffers (`SUPPORT_CMD_A`, `SUPPORT_CMD_B`) |

### The SUPPORT screen's Roll and Data branches, second part (m7-card-t9t, 2026-10-13)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8DC0` | `Support_roll_menu_talk` | func (support) | behaviour: step 4 of `func_801D8824`; the first press on Roll's menu (cursor on "Talk") lands here and her talk text (entry 10) runs; then the state block gets the word 0x203 (back to her menu). MATCHING |

### The SUPPORT screen's "Leave" and Roll's menu choices (m7-card-t9u, 2026-10-13)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8390` | `Support_leave` | func (support) | behaviour: the car menu's "Leave" (third entry); starts a text script (entry 0x1C, no window on screen: the screen fades to black), waits for it, then sets the screen's result halfword `D_801DC210` to 1 (what `func_801D816C` returns); the stage is drawn again right after. MATCHING |
| `0x801D8E84` | `Support_roll_weapons_menu` | func (support) | behaviour: step 5 of `func_801D8824`, Roll's "Special Weapons" (its sub-menu "Change Weapon / Enhance Weapon / Never Mind" is the second text, slot 1, entry 0x10); sub-steps 2 and 3 run `func_801D8F68` and `func_801DAB58`. MATCHING |
| `0x801DB1E0` | `Support_roll_item_menu` | func (support) | behaviour: step 6 of `func_801D8824`, Roll's "Item Development" ("OK, I'll take a look, all right?" with "OK / Never Mind"); sub-step 2 runs `func_801DB2AC`. MATCHING |
| `0x801DB5B8` | `Support_roll_car_menu` | func (support) | behaviour: step 7 of `func_801D8824`, Roll's "Support Car" (the answer picks the next stage and entry point: Game_stage's low byte, `D_800C1B61`; the list of destinations is built by `Moji_cmd_CA_flag_count_jump`). MATCHING |

### The stage's subdivided tile faces (m7-card-t9v, 2026-10-14)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8F68` | `Support_roll_change_weapon` (was `func_801D8F68`) | func | behaviour + menu text: sub-step 2 of `Support_roll_weapons_menu` (Roll's "Special Weapons" sub-menu "Change Weapon / Enhance Weapon / Never Mind"; the choice's first entry runs this ten-step state machine: a camera move, a scroll set-up, the text at `SUPPORT_TEXT` entry 0x64 and the weapon list's per-frame routine `func_801D9504`, then the return to the menu word 0x503). FUNCTIONAL (m7-card-t9v), MATCHING since m7-swfix15, renamed in m7-swfix16; its run stops at `func_801D9388` |
| `0x801DAB58` | `Support_roll_enhance_weapon` (was `func_801DAB58`) | func | behaviour + menu text: sub-step 3 of `Support_roll_weapons_menu` ("Enhance Weapon"); thirteen steps (the same camera move and scroll as `Support_roll_change_weapon`, two texts (entries 0x83, 0x82), a list choice, the byte `D_800B56A4[row * 8 + column]` counted up and the cost `D_801DC2A0` taken off, the camera back). FUNCTIONAL (m7-card-t9v), MATCHING since m7-swfix15, renamed in m7-swfix16; its run stops at `func_801D9388` |

## Names

| Address | Name | Kind | Source |
|---|---|---|---|
| `PlayerSlot+1/+6` | `charge_level`, `charge` | fields | Linked `Player_reset_weapon_slots` and `Player_refill_selected_weapon` use byte 1 to index halfword 1 of the weapon table and copy that limit to halfword +6. The equip menu compares the same halfword with the limit returned by `func_80037604`. |
| `include/ovl/stgrec.h` | `StgProbeRec` (`probe`) | type | behaviour (m7-matchsweep4 r1, corrected in m7-matchsweep4fix r1): the kinds that copy one of `f180[0..2]` into +0xC4 as one eight-byte SVECTOR copy (st0a `func_8010A6C0` and its st0c/st10/st11 copies); the reader of those positions is `func_80030418` (record and player +0xC4/+0xC6/+0xC8), called by the walker right after the `f180[0]` copy; the probe `func_80030628` reads +0x14/+0x16/+0x18 instead and writes its turned offset through its fourth argument (corrected again in m7-matchsweep4fix2 r1); `docs/record-kinds.md` "The shooter kind and the probe kinds" |
| `include/ovl/stgrec.h` | `StgShooterRec` (`probe`, `shooter`), `StgShooter308` (`cooldown`, `burst`, `countdown`) | type | behaviour (m7-matchsweep4 r1): the st0a/st0c/st10/st11 shooter: `func_8010B0A8` fires a shot, sets `countdown` = 0x46 and decrements `burst`; `func_8010B374` counts `countdown` down and reloads `burst` = 3, `cooldown` = 0x3C; `func_8010AF04` counts `cooldown` down. m7-matchsweep4fix r1: `prev_f80` (0x348, renamed from `f80_init` in m7-matchsweep4fix2 r1: `func_8010AC9C` stores f80 there, `func_8010B548` compares f80 with it and stores the current f80 back before it returns, so it holds the previous update's f80), `probe_shift` (SVECTOR 0x34C, 2/9/4 from `func_8010AC9C`, `func_80030628`'s third argument), `probe_offset` (VECTOR 0x354, the turned offset `func_80030628` writes) |
| `StgFx +3` | `subtype` | field | proposed; m7-solsw88 r1: f3 selects the kind-7 subtype handler; the shared header stays unchanged. |

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x00..0x1E` (stage index) | `enum StageId` (`STAGE_OPENING_RUIN` .. `STAGE_ENDING`, `include/stage_id.h`) | type | m7-stageenum1: the values of `Game_stage`, from `docs/stages.md` "Verified by playthrough (2026-11)" (save labels; see "Where names live", Stage names) |
| `ovl/stganim.h` +offset | `StgAnim.script_id` | field | behaviour: (was `f03`) the byte at +0x03: the index into the overlay's table of script addresses (`Stg_anim_start` reads `D_xxx[script_id]`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.entry_ticks` | field | behaviour: (was `fC`) the signed byte at +0x0C: the ticks the current script entry is shown (`Stg_anim_start` stores the entry's duration byte there; the step compares it with `ticks_shown`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.ticks_shown` | field | behaviour: (was `fD`) the signed byte at +0x0D: the ticks shown so far (cleared by `Stg_anim_start`, counted by each overlay's per-tick step; the palette step blends by `ticks_shown / entry_ticks`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.prev_image` | field | behaviour: (was `f14`) the word at +0x14: the address of the previous frame's image words (the step copies the current one there; the palette step blends from it); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.cur_image` | field | behaviour: (was `f18`) the word at +0x18: the address of the current frame's image words, `D_800AD168` + 2 * the entry's frame index; every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.script` | field | behaviour: (was `f1C`) the word at +0x1C: the address of the script's first entry (the jump-back target is `script + 4 * (ctl & 0x7F)`); every user moved in the same commit (16 source files), types, order and layout unchanged |
| `ovl/stganim.h` +offset | `StgAnim.entry` | field | behaviour: (was `f20`) the word at +0x20: the address of the current script entry (advanced by 4 per step, or set back into the script); every user moved in the same commit (16 source files), types, order and layout unchanged |

### Enhance Weapon's price steps and Leave's sub-states 7 and 8 (m7-card-t9ze r1, 2026-10-15)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80113100` | same | func | superseded: named `Stg_step_aimed_signal` by m7-stgcensus1 r1 (row at 0x80113100 above); historical: kept: sub-state 7 of `D_80131398` (f09 = 7; no store of 7 into `f09` of this class was found, so it comes from the creation data [A]): the object turns toward the vector `D_801380A0[f0D] + 0x14`, then waits for that object's bit 4 and counts `+0xCA` down; parameter `obj`, local `sub`, `yaw` |
| `0x801132AC` | same | func | kept: sub-state 8 of `D_80131398` (f09 = 8, same): the same turn with a countdown, then the companion at the sub-record's `+0x44` gets the byte, the 8 bytes `+0x54` and the height `+0x182 - 0xD0`; parameter `obj`, locals `sub`, `yaw` |

### Leave's sub-states 2 and 6 and the shot of the stage objects (m7-card-t9zf r1, 2026-10-16)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80112444` | same | func | kept: sub-state 2 of `D_80131398` (f09 = 2), "the throw": sets up the animation, countdown and heading, restarts the companion and spawns a kind-5/0x42 object; reached only by a gdb poke of `f09` [M] |
| `0x80112B58` | same | func | kept: sub-state 6 of `D_80131398` (f09 = 6), the second turn-and-shoot part (steps 0-3 of the byte +0xA, then the phase byte +0xB 0-4); reached only by a gdb poke of `f09` [M] |
| `0x80126990` | `Stg_shot_init` (was `func_80126990`) | func | behaviour: entry 0 of the shot table `D_80132400` (`StgFn`, run by `func_80126940` by `f08`): the set-up of a shot (aim with a random spread, velocity, effect 0x120); entry 1 is `func_80126D98`. Renamed in m7-card-t9zf r2 (review finding 4: a MATCHING function gets its honest name now; the owner class is still unknown, so the name is generic) |
| `0x80127054` | `Stg_shot_fx_spawn` (was `func_80127054`) | func | behaviour: spawns the effect record kind 1 / 0x85 for a shot (called with mode 0 by `Stg_shot_init` and with 1 by `func_80126D98`); renamed in m7-card-t9zf r2 (review finding 4) |

### The other states of the shot's effect record (m7-card-t9zh r1, 2026-10-16)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFxMv` fields (T9zh r2) | `state` (+8), `steps_left` (+0xA), `acc_x`/`acc_y`/`acc_z` (+0x28/+0x2A/+0x2C) | field | evidence: +8 is incremented or set by every handler and is the index `func_80045238` dispatches on (`D_8008A290`); +0xA is set to 0x10 in state 2 and counted down in state 3, which ends the state at 0; +0x28..+0x2C are added to the velocity halves +0x30..+0x34 each step in state 3 (state 2 clears x and z, sets y to 5). `f40` and the byte pair `f22`/`f23` keep their offset names (their wider roles are unread) |

### The stops of m7-userpath47 (m7-userpath47 r1, 2026-10-16)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80102884` | same | func | kept: an st00 actor slot's state handler (set-up and count-down, then a flag-tested hand-over to +0x9 = 3); the actor's kind is not identified |
| `0x80102AE0` | same | func | kept: an st00 actor slot's state handler, the twin of `func_80103B58` with a constant turn |

### The headers-pass-13 conversions (m7-headers13 r1, 2026-10-16): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `StgSteerSub` (type) | new | type | named for its use: the 0x2C-byte block at +0x348 of the stage record as the steering handler sees it (flags, heading, countdown, distance, flag word, target position) |
| `StgSteerSub.f2`, `.f4`, `.f8` | `heading`, `countdown`, `dist` | field | named for their use (m7-headers13 r2): `f2` is the heading the turn state 20 steers toward (passed to `func_80031D5C` with the object's `f56`/`f64`); `f4` the countdown the walk/wait states draw at random and count down to 0; `f8` the distance to the player (`func_80030254`'s result, stored every frame, walk speed switches at 300). Types, order and `PS1_LAYOUT` unchanged; `fC` (flag word) keeps its offset name until its bits are read |

### The island map screen (m7-userpath50 r1, 2026-10-18): main state 8

| Address | Name | Kind | Source |
|---|---|---|---|
| type `IslandMap` (`include/islandmap.h`, was `SelectMenu`) | `IslandMap` | type | behaviour: the screen's state at `D_800987F0` / `D_800987F4`: `step`, `mode`, `cursor` (the page shown), a spare byte; the fields keep their names (their meaning is the page counter, one comment each) |

### The T9zl conversions (m7-card-t9zl r1, 2026-10-18): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `D_80131B10` | same | data | kept: the 3-entry state table of that object (`Stg_init_animation_block`, `func_8011EBAC`, `func_8011EBFC`); called as `StgFn` (the record only) |

### The m7-swfix11 conversions (r1, 2026-10-22): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `Func62C6C_Rec` -> `ChannelBlock` | renamed | type | `island_map_debug.c`: five 8-byte channels from +0x10 (the name of the type only; it is a local typedef) |

### The m7-swfix15 conversions (naming pass in m7-swfix16, 2026-10-23): six proposed names taken

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x801D8824` | `Support_roll_talk_step` (was `func_801D8824`) | func (support) | the row of m7-card-t9r above (measured: the "Talk to Roll" branch). MATCHING since m7-swfix15 |
| `0x801DB8F8` | `Support_data_talk_step` (was `func_801DB8F8`) | func (support) | the row of m7-card-t9s above (measured: the "Talk to Data" branch). MATCHING since m7-swfix15 |
| `0x801D8F68` | `Support_roll_change_weapon` (was `func_801D8F68`) | func (support) | the row of m7-card-t9v above (behaviour + menu text: sub-step 2 of `Support_roll_weapons_menu`, "Change Weapon"). MATCHING since m7-swfix15 |
| `0x801DAB58` | `Support_roll_enhance_weapon` (was `func_801DAB58`) | func (support) | the row of m7-card-t9v above (behaviour + menu text: sub-step 3 of `Support_roll_weapons_menu`, "Enhance Weapon"). MATCHING since m7-swfix15 |
| `0x801D99CC` | `Support_roll_enhance_choice` (was `func_801D99CC`) | func (support) | behaviour (m7-card-t9zd's paragraph above): step 5 of `Support_roll_enhance_weapon`, the column choice of "Enhance Weapon" (the pad moves the column, each move prices the part and starts its text; the confirm keys test the Zenny). MATCHING since m7-swfix15 |
| `0x801126CC` | `Stg_turn_shoot_substate` (was `func_801126CC`) | func (st05) | behaviour (m7-card-t9zd's paragraph above): sub-state 3 of the sub-record at +0x328 (an entry of `D_80131398`): turns a vector of the object toward the player's record (heading limit 0x20, pitch limit 0x10) and drops a shot object (kind 0x40 or 0x41, sound 0xE3). Which stage object it belongs to is not known; the name says only what it does. MATCHING since m7-swfix15. st19's `func_801126CC` is another function (same address, other overlay) and keeps its name |

### m7-lane4c r1 (2026-10-23): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| `Moji_cmd_B9_request_text_if_choice`, `Moji_cmd_BB_request_text_if_var`, `Moji_cmd_C2_branch_on_counts`, `Moji_draw_C5_write_count_fee` | same | func | kept: Moji script handlers, opcode numbers not attested |

### The m7-swfix23 conversions (r1, 2026-10-24)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Game_work +0x7E` | `StepWork.b7E` | field | behaviour (m7-swfix23): a byte `func_8001F3C8` clears every frame; its use not identified, so a neutral name |
| `Game_work` (`D_800C1B10`) | `GameWork` | type | layout (m7-q34type1 r2): a typed view of Game_work in `include/scene.h`, for code whose asm reaches several fields from one base register (`Stage_choice_setup`); the other units keep their own views (`GameRec`, `StepWork`) or byte arrays |
| `Game_work +0x50` | `GameWork.stage` | field | attested: the stage index, `Game_stage` (`config/symbols.us.main.txt`, Game_work+0x50); `f28`..`f3C` (the six counters, st06's `D_800C1B38`..`D_800C1B4C`) and `f66` / `f67` (`D_800C1B76` / `D_800C1B77`) keep offset names |
| `Player_work +0x172`, `+0x173` | `PL_WORK.f172`, `f173` | field | behaviour (m7-swfix23): copied into `f170` / `f171` by `func_8001F3C8` while `f44E` is positive; neutral names |
| `Player_work +0x44F` | `PL_WORK.f44F` | field | behaviour (m7-swfix23): a signed byte (`lb`) next to `f44E`; when zero `func_8001F3C8` clears `f170` instead of copying `f172`; neutral name |

### The sweep86 conversions (m7-sweep86 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log cd9f8af40..HEAD` | same | func | kept: handlers and helpers of objects whose kind is unknown; the comments say what each does |

### The sweep87 conversions (m7-sweep87 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log ea0e6124b..HEAD` | same | func | kept: handlers whose owner object is not read yet |

### The jointed model drawers (m7-lane6big12 r1, 2026-10-25)

| Address | Name | Kind | Source |
|---|---|---|---|
| `include/jointdraw.h` | `ModelHead`, `JOINT_COLOR_WORD`, `JOINT_COLOR_DPCS`, `JOINT_TURN` | type, macros | behaviour: the model block head the three hand on (moved from world_draw.c), the colour word of a 5-bit-per-channel halfword at scratchpad 0xE4 and its DPCS, the joint matrix turned into scratchpad 0xC0 |

### The sweep88 conversions (m7-sweep88 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 56734938b..HEAD` | same | func | kept: handlers whose owner object is not read yet |

### The sweep89 conversions (m7-sweep89 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 0dcb8d178..HEAD` | same | func | kept: handlers whose owner object is not read yet |

### The sweep90 conversions (m7-sweep90 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 5dc09dfc3..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The sweep91 conversions (m7-sweep91 r1, 2026-10-25): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 314143e8a..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The sweep92 conversions (m7-sweep92 r1, 2026-10-26): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log affc1c60e..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |
| 0x80108BA4 | `func_80108BA4` (kept) | func | kept: the enemy owner object is not read yet; locals `player`, `tail`, `turn_step`, `wall_hit`, `ground_y`; comment only |
| 0x8010808C | `func_8010808C` (kept) | func | kept: the owner object is not read yet; locals `ground_y`, `dy`; comment only |

### The sweep93 conversions (m7-sweep93 r1, 2026-10-26): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log c62994cab..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### The sweep94 conversions (m7-sweep94 r1, 2026-10-26): names kept

| Address | Kept name | Kind | Source |
|---|---|---|---|
| the functions of `git log 238874cd9..HEAD` (`[sym]` commits) | same | func | kept: handlers and steps whose owner object is not read yet |

### m7-nearmiss1 (2026-10-26)

| Address | Name | Kind | Source |
|---|---|---|---|
| `0x80110AF0` | `func_80110AF0` | func | kept (no honest name yet): applies the hit word at f340 to f6E (see the comment). MATCHING. Locals `group`, `hit`, `damage` |
| `0x80118708` | `func_80118708` | func | kept (no honest name yet): ray step from the record to func_80049C54 / func_80037BB4 (see the comment). MATCHING. Parameter `rec`, local `hit` |

### The m7-mainbig4 conversions (lane 5)

| Address | Name | Kind | Source |
|---|---|---|---|
| `Effect_draw_radial_mesh` | `Effect_draw_radial_mesh` (proposed); readable parameters/locals kept | func | FUNCTIONAL; Allocates eleven rings of sixteen textured quads from the packet cursor. Projects radial coordinates through the sine/direction tables; only packets with every UV below 256 are linked to the active ordering table. Globals with unproved ownership/meaning retain address names. |
| `Mesh_draw_colour_attributes` | `Model_draw_gouraud_attributes` (proposed); readable parameters/locals kept | func | MATCHING since m7-fablepass9 (FUNCTIONAL before); Projects indexed triangles and quads with their supplied color attributes. Culls nonpositive winding, allocates visible Gouraud packets and links them by GTE depth through the scratchpad ordering table. Globals with unproved ownership/meaning retain address names. |

### m7-stageasm34: actor initialiser family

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

## Per-task naming notes

| `StgInitA.f04/fC/fD/fE; StgInitB.f08/fF/f10/f11` | `first_{script,value,previous,index}; second_{script,value,previous,index}` | fields | The proposed names describe first and second vertex-script cursor fields. |

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgRec.f08`, `StgHdlRec.f08`, `StgFx.f08` | `step` | field | Behaviour (proposed; m7-solsw92 r1): The byte at +0x08 selects state handlers and advances during initialization. The field name is proposed because the shared headers and their other users are outside this pass. |

### m7-stgname11 r1: stage families of 4 or more copies named

| Address | Name | Kind | Source |
|---|---|---|---|
| the st05, st06, st07, st08, st0b and st19 copies of the nine rows above (st05 `func_8012CC18`..`func_8012D420`, st06 `func_80120C9C`/`func_80121560`..`func_801214A4`, st07 `func_801046A0`, st08 `func_80110D44`..`func_8011154C`, st0b `func_80113A60`..`func_80114268`, st19 `func_8010ED28`..`func_8010F530`) | **applied** (renamed by m7-stgapply6 r1 in the st05, st06, st08, st0b and st19 copies, with st10): `Stg_puff_emit_short`, `_emit_long`, `_emit_continuous`, `_emit_burst`, `Stg_puff_particle_short`, `_long`, `_fast`, `_burst`. **Still proposals, not renamed:** `Stg_puff_fx_step` (every copy; st06 holds two) and the st07 copy `func_801046A0` (all three applied by m7-stgapply67 r1: the family-154 row at the end of this table) | func | m7-stgname11 r1: every one is in a file with an open claim: st05 `timed_trial.c` (decomp m7-stgsingle20, farmhits), st06 `route_and_puff_fx.c`, st07 `text.c`, st08 `puff_and_tile_fx.c`, st0b `stage_start_step.c` (farmhits m7-stgsingle* rows), st19 `group_actors.c` (lane4 m7-stgsingle10/11/13/19). st06 holds two copies of the dispatcher (0x80120C9C and 0x80121560), which need distinct names (one per table pair). Owner: a later stgname round once the claims close. m7-stgapply6 r1 (ruling 23) renamed the st05, st06, st08, st0b and st19 copies of eight of these families together with st10 (`Stg_puff_emit_short`, `_emit_long`, `_emit_continuous`, `_emit_burst`, `Stg_puff_particle_short`, `_long`, `_fast`, `_burst`; see their rows). `Stg_puff_fx_step` stays a proposal: st06 holds two copies (0x80120C9C, 0x80121560) and the row gives one name. |
| the st0e, st13, st14 and second st1d (`gunner_and_patrol.c`) copies of the twelve rows above (`Stg_actor_close_face_player` through `Stg_actor_ground_follow`; was "the nine rows above" before m7-stgname11fix r1 split the rows, corrected in m7-stgname12 r1); st09 `func_8010C6DC`, `func_8010C6F8`, `func_8010C720`, `func_8010CC98`, `func_8010D3A4`; st1d `func_8010A844`, `func_8010AAC0`, `func_8010AB28`, `func_8010ABE0`, `func_8010AC80` | **applied** (renamed by m7-stgapply6 r1, five copies each: st09, st0e, st13, st14, st1d): `Stg_actor_approach_give_up`, `_approach_aim`, `Stg_actor_patrol_turn_back`, `_patrol_resume_walk`, `Stg_actor_hop_start`, `_hop_end`, `Stg_actor_reaction_turn_back`, `_reaction_run_start`. (m7-stgapply48 r1 renamed every copy of `Stg_actor_close_wait_event`, `_close_ramp_up` and `_close_ramp_down`, the second st1d copy `_b` by the suffix rule; see their rows.) (m7-stgfamsw2 r1 renamed every copy of `Stg_actor_hop_airborne`, the second st1d copy `_b`; see its row.) **Still proposals, not renamed:** `Stg_actor_close_face_player`, `_close_end`, `Stg_actor_patrol_look_start`, `_approach_start`, `_defeat_release` (two st1d copies each); `Stg_actor_reaction_run` is applied in all five copies by m7-stgfam5plus5 r1 (FUNCTIONAL C preserved) | func | m7-stgname11 r1: held by open claims (st0e `ruins_actors.c`, st13 `walker.c`, st14 `interactive_and_patrol_actors.c`, st09 `leapers.c`, st1d `gunner_and_patrol.c`: farmhits and lane4 m7-stgsingle* rows) or, for st09 0x8010D3A4, an inherited devicelint finding. st1d's second foe in `gunner_and_patrol.c` needs names distinct from the first's. m7-stgapply6 r1 (ruling 23) renamed every copy of `Stg_actor_approach_give_up`, `_approach_aim`, `Stg_actor_patrol_turn_back`, `_patrol_resume_walk`, `Stg_actor_hop_start`, `_hop_end`, `Stg_actor_reaction_turn_back` and `_reaction_run_start` (five copies each, one per unit: st09, st0e, st13, st14, st1d; see their rows). The families with two st1d copies (`Stg_actor_close_*`, `_patrol_look_start`, `_approach_start`, `_hop_airborne`, `_defeat_release`) stay proposals: one name cannot cover two copies in one unit. |

### m7-namecarry1 r1: proven pool-header byte

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgFx +0x01` | `pool_id` (was `pad1`) | field | The 0x48-byte slots returned by func_80031618 are in D_800A3B40; Pool_reset_actor_pools clears that bank and writes 0x80 OR slot index at byte 1. Ruling 1: initialized by the full-bank clear and subsequent byte store, not padding. |
| `StgFxNode +0x01` | `pool_id` (was `pad1`) | field | Pool_take_classC0_object returns D_800A2D08 slots; Pool_reset_actor_pools clears the bank and writes 0xC0 OR slot index at byte 1. Ruling 1: initialized by the full-bank clear and subsequent byte store, not padding. |

### m7-namepass17 r1: stage record fields (StgRec, include/ovl/stgrec.h)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgRec +0x44` | `vel_x` (was `f44`) | field | main `Motion_step_object` (`src/main/motion_script.c`): adds +0x4C to it, then adds it `<< 12` to the fixed position +0x1C, or passes (+0x44, +0x46, +0x48) to `func_8002FEA4`; the stage handlers do the same by hand (st05 `stage_objects.c`: `fix.x += vel_x << 8`; st1a `actor_chaser.c`: `func_8002FEA4(record, vel_x, vel_y, vel_z)`). |
| `StgRec +0x46` | `vel_y` (was `f46`) | field | as `vel_x`: added to +0x20 by `Motion_step_object`, `func_8002FEA4`'s up argument; the stage handlers add `accel_y` to it (st13 `actor4e0.c`, st19 `proximity_actor_shots.c`). Direction-neutral name. |
| `StgRec +0x48` | `vel_z` (was `f48`) | field | as `vel_x`: added to +0x24 by `Motion_step_object`; st1a `boss_and_shots.c` and st05 `paprika_and_talkers.c` add it to the fixed z (+0x24) by hand. |
| `StgRec +0x4C` | `accel_x` (was `f4C`) | field | `Motion_step_object` adds +0x4C to +0x44 each frame; st0c `turning_and_leashed_actors.c`, st1a `boss_and_shots.c`, st1b `route_tiles_refill.c`: `vel_x += accel_x`. |
| `StgRec +0x4E` | `accel_y` (was `f4E`) | field | `Motion_step_object` adds +0x4E to +0x46; st05 `paprika_and_talkers.c`, st13 `actor4e0.c`: `vel_y += accel_y`. The z term (+0x50) keeps `f50`: st1a reads the word at +0x50 as an address. |
| `StgRec +0x54` | `rot_x` (was `f54`) | field | main `Actor_pose_build_yxz` (`src/main/actor_anim.c`) hands +0x54..+0x59 to `RotMatrixYXZ`; `PL_WORK.rot` at the same offset; stage handlers step it by angle units (st05 `paprika_and_talkers.c`: `+= 0x20`). |
| `StgRec +0x56` | `f56` kept (proposed `rot_y`) | field | held: the y angle of the same `RotMatrixYXZ` vector (main `Actor_pose_build_yaw` builds the matrix from +0x56 alone; `func_8002FEA4` turns its offset by it; the stage handlers mask it `& 0xFFF` and turn it with `func_80031BEC`, st12 `near_actor_modes.c`, st1c `text.c`). Applied, then reverted under the skip rule: `tools/branchclash.py` CONFLICT in `src/ovl/st0b/scene_and_near_actors.c` with swfix (its unmerged `St0b_step_turret_sweep_fire` edits, commits dd97bfa56a..3b45153dca, rewrite the two lines that read +0x56). Apply once that work is on master. |
| `StgRec +0x58` | `rot_z` (was `f58`) | field | the z angle of the `RotMatrixYXZ` vector (`Actor_pose_build_yxz`); st05 `paprika_and_talkers.c`, st0b `effects_and_shots.c` step it by 8. |
| `StgRec +0x5C` | `prev_rot_x` (was `f5C`) | field | main `Motion_step_object` copies +0x54..+0x5B to +0x5C before it moves the record (the player's step, `actor_actions.c`, does the same); st0e `ruins_actors.c` compares it with `rot_x` and stores `rot_x` into it. |
| `StgRec +0x5E` | `prev_rot_y` (was `f5E`) | field | the y angle of that copy; st06 (`contribution_talkers.c` and four copies) hands (`prev_rot_y`, `f56`) to `func_80031D5C` for the turn of the frame; st1a/st1d test `f56 - prev_rot_y`. |
| `StgRec +0x60` | `prev_rot_z` (was `f60`) | field | the z angle of that copy (`Motion_step_object`); its one stage use clears it with +0x62 (st08 `walkers_and_painter.c`). |
| `StgRec +0xAC` | `anim_id` (was `fAC`) | field | main `Actor_anim_start` (`src/main/actor_anim.c`, `ActAnimSel1.id`) stores the animation number at +0xAC; `Motion_step_object` calls `func_800322A8(rec, rec[0xAC], 0)` when it differs from +0xAD; the stage handlers set it from `Stg_near_stand_anim`/`Stg_near_walk_anim` (st03 `near_actors.c`, st13 `objects_and_actors.c`) and pass it to `func_800322A8` (st1d `gunner_and_patrol.c`). |
| `StgRec +0xAD` | `prev_anim_id` (was `fAD`) | field | main `Motion_step_object` copies +0xAC to +0xAD each frame and compares them; the stage handlers do the same (st0c `turning_and_leashed_actors.c`, st06 `near_actors.c`, st09 `ground_objects.c`) and store 0xFF to force a restart (st1a `actor_chaser.c`, st17 `point_actors_shots.c`). |
| `StgRec +0x158` | `scale_xy` (was `f158`) | field | main `Actor_joint_pose_build` scales the pose by the halfwords +0x158..+0x15C (`actor_anim.c`); `StgScale` views them as x, y, z; every stage stores x and y as one word (0x02000200, 0x1D701D7: st06 `near_actors.c`, st04 `text.c`). The z and colour halfwords keep `f15C`/`f15E` (held: devicelint D14 and formlint's `STG_SET_SCALEZ_COLOUR` table key on those spellings). |
| `StgRec +0x160` | `root_matrix` (was `f160`) | field | main `Actor_joint_pose_build(rec, m)` stores `*m` at +0x160 and builds joint 0's matrix from it; st1d `gunner_and_patrol.c` copies a joint matrix into it and hands `&root_matrix` to `Actor_joint_pose_build`; st06 `leashed_scene_actors.c` turns a direction by it (`ApplyMatrix`). |

### m7-namepass17 r1: the spawn-row walker's records (include/ovl/stgrowspawn.h)

Source for every row: the walker `Stg_row_spawn_walk` (st13 `objects_and_actors.c`, st0e `switches_and_objects.c`, st14 `stage_objects.c`; same body, FAKEMATCH(narrow-latch) in all three, C in the PS1 build, functest `st13_Stg_row_spawn_walk`) and `Stg_row_spawn_walk_all` in the same files. Bytes 0, 2 and 4 of a pool slot are main's `ObjHdr` `flag`, `kind` and `sub` (`include/objhdr.h`; `Actor_step_pool_20` dispatches on `kind` then `sub`).

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSpawnRow14 +0x00` | `flag` (was `f00`) | field | copied to the new object's byte 0 (`ObjHdr.flag`); the walkers stop at the row whose byte is -1 (`while ((++row)->flag != -1)`). |
| `StgSpawnRow14 +0x02` | `obj_kind` (was `f02`) | field | copied to the object's +0x02 (`ObjHdr.kind`); 0x35 in a 0x20 row and 0x2A in a 0x60 row select the scene-flag skips. `kind` (+0x01) is the pool class, so the object's kind is `obj_kind`. |
| `StgSpawnRow14 +0x04` | `sub` (was `f04`) | field | copied to the object's +0x04 (`ObjHdr.sub`). |
| `StgSpawnRow14 +0x07` | `heading` (was `f07`) | field | stored `<< 4` at the object's +0x56 (StgRec `f56`, the heading). |
| `StgSpawnRow14 +0x08` | `flag_select` (was `f08`) | field | in a 0x2A row, 2 tests `flag_select_2`, 1 tests `flag_select_1`; also copied to the object's +0x0C. |
| `StgSpawnRow14 +0x0C`, `+0x0E`, `+0x10` | `pos_x`, `pos_y`, `pos_z` (were `f0C`, `f0E`, `f10`) | field | copied to the object's position +0x14..+0x18 (and `<< 16` to +0x1C..+0x24), or to +0x38..+0x3C of a 0xE0 record. |
| `StgRowObj +0x00`, `+0x02`, `+0x04` | `flag`, `kind`, `sub` (were `f00`, `f02`, `f04`) | field | the slot's `ObjHdr` bytes (pools 0x20 and 0x60), written from the row. |
| `StgRowObj +0x14`, `+0x16`, `+0x18` | `pos_x`, `pos_y`, `pos_z` (were `f14`, `f16`, `f18`) | field | StgRec `pos`; written from the row. |
| `StgRowObj +0x1C`, `+0x20`, `+0x24` | `fix_x`, `fix_y`, `fix_z` (were `f1C`, `f20`, `f24`) | field | the same position `<< 16` (16.16, main `Motion_step_object` adds the velocity to these). |
| `StgRowObj +0x56` | `heading` (was `f56`) | field | the row's `heading << 4` (StgRec `f56`, kept there: see the StgRec rows). |
| `StgRowRec +0x00`, `+0x02`, `+0x04` | `flag`, `kind`, `sub` (were `f00`, `f02`, `f04`) | field | the 0x50-byte record's `ObjHdr` bytes, written from the row. |
| `StgRowRec +0x38`, `+0x3A`, `+0x3C` | `pos_x`, `pos_y`, `pos_z` (were `f38`, `f3A`, `f3C`) | field | the row's position, stored as it is. |
| `StgSpawnFlags2C +0x0`, `+0x4`, `+0x8` | `flag_select_2`, `flag_select_1`, `flag_latch` (were `f0`, `f4`, `f8`) | field | the scene flag numbers the walker tests (`Sce_flag_test`): selector 2, selector 1, and the 0x35 latch. |

### m7-namepass17 r1: StgSteerSub (include/ovl/stgsteer.h)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgSteerSub +0x1C` (record +0x364) | `decel` (was `f1C`) | field | the walkers' move state (st03 `walkers.c`, st08 `walkers_and_painter.c`, st10 `walker_and_shots.c`, st12 `walker_route_actor.c`, st13 `walker.c`, st1b `walker_talk_actor.c`): st13 sets 0x18, then each frame `vel_x` loses it until `|vel_x| <= |decel|`, when both are cleared (the local is already called `decel`). `fC` (+0x354) is kept: a flag word, only bits 0x2000000 / 0x20000000 tested. |

### m7-namepass17 r1: StgActTail (include/ovl/stgacttail.h)

Source for every row: the gunner actor's step `Stg_gunner_update` (st1d `gunner_and_patrol.c`), the only reader and writer.

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgActTail +0x00`, `+0x02`, `+0x04` (record +0x348..) | `near_x`, `near_y`, `near_z` (were `f00`, `f02`, `f04`) | field | set from the vector `f180[0]` (y - 0x2E) and passed as the 8-byte source of the near-object record `func_800341BC` appends (`include/nearobj.h`). |
| `StgActTail +0x08` | `hit_damage` (was `f08`) | field | the word passed to `func_800341BC` as its record (`(u8 *)s + 8`); its low 24 bits are the damage step subtracted from the life halfword `f6E` (the code's own comment: "a 24-bit damage step"). |
| `StgActTail +0x60` | `contact` (was `f60`) | field | `func_8004B414`'s contact result, stored each frame (the walkers keep the same call's result in a local `contact`); bits 0xF00 select mode 1. |
| `StgActTail +0x66` | `damage_total` (was `f66`) | field | adds each damage step and is compared with the kind's byte +9 * 0x10 for the flinch (then cleared); counted down by 1 each frame. Kept: `f64` (one store, heading + 0x800, no reader seen), `f6C` (a flag byte, bits 4, 8, 0x10). |

### m7-namepass17 r1: StgNear4E0 (include/ovl/stgnear.h)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgNear4E0 +0x02` (record +0x4E2) | `rand_value` (was `f02`) | field | `Stg_actor4e0_frame_update` (st00 `interactive_objects.c`, st13 `walker.c`) stores `rand()` there each frame, the same role as `St05Rec328.rand_value`. Kept: `f14` (cleared each frame and filled by `func_800341BC`; what it holds is not shown) and `f38` (copied to scratchpad +0x13C, use unknown). |

### m7-namepass17 r1: StgAnim (include/ovl/stganim.h)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgAnim +0x08` | `mode` (was `f08`) | field | st00 `sprite_palette_anim.c` dispatches `St00_anim_handlers[a->mode]` and `St00_anim_script_switch_handlers[mode]`, steps it (`mode++`, `= 2`); the spawners of 11 overlays (st02, st07, st08, st0b, st0d, st13, st14, st16, st17, st1d, st1e) set 1. Kept: `f00` (no C user). |

### m7-namefin2fix1 r1 — PC function twin

| Address | Name | Kind | Source |
|---|---|---|---|
| PC twin of st11 0x80100578 | `St11_spawn_clozer_entry_flag_records_void` | func | The adapter in `src/pc/runtime/fntwins.c` calls `st11__Stg_spawn_clozer_entry_flag_records` and discards its result to satisfy `StgFn`. The registration and type checks in `src/pc/functest/fntwins.c` identify this twin. |

### m7-frenb4 r1 (row hSTG)

| Address | Name | Kind | Source |
|---|---|---|---|
| `StgBox318.f4` | `z` (was `f4`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr4:236–246); sites: `include/ovl/stgrec.h` |
| `StgTurnGateRec.f0F` | `heading_byte` (was `f0F`) | field | `.team/m7-renameplan2-r1-report.md` row hSTG (hdr5:43); sites: `include/ovl/stgrec.h` |
