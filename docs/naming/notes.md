# Naming notes

Part of `docs/naming.md` (split by tools/namingsplit.py, m7-namesplit1): the headings and prose of the name sections, in the old order. Their tables are in `docs/naming/<unit>.md`, each row under the same heading.

### The map view (m7-userpath31, 2026-10-13)
The SELECT screen of the play path (main state 7, `Map_view_state`) shows the stage map: step 0 centres the view, step 1 runs the per-frame step. The name rests on the code: the function is gated by bit 1 of
`D_80098004` (the bit `Map_stage_marker_draw` draws the stage marker for), it takes the map's width and height in cells from the stage table row (`D_8008D19C` rows, +2 / +3, the same row
`func_8005DCDC` uses to mark visited cells in a bitmap), and it pans by the D-pad within +-0x20 pixels. Two halfwords named with it; `D_80098004`, `D_80098034` (the scale, also read by `func_8005E144`) and
`D_80098794` (the row index) have other users and keep their names.


### The screen effects (m7-userpath31, 2026-10-13)
The START screen's first step (main state 4, step 2, `func_8005EC80`) starts an effect through the record writer, and `func_80064060` steps the four 12-byte records every frame through `Screen_fx_handlers[kind]`
(its own comment). The names say what the code does with them: the writer fills a record from a preset row (`D_8008ECDC`, 8 bytes a row) and marks it active and, for a non-negative argument, started.


### The START screen's strip and the message window's commands (m7-userpath32, 2026-10-13)
FUNCTIONAL functions keep their `func_` names (the `INCLUDE_ASM` side and the test harness would both move); the proposed names are in the function comments. The names say what the code does.


### The named-variant stops (m7-userpath35, 2026-10-14)
Four MATCHING stops kept their names (the actor slot of each is not seen); the one FUNCTIONAL stop has a proposed name, in its comment.


### The START-screen steps and two actor steps (m7-userpath36, 2026-10-14)
Five MATCHING functions and one FUNCTIONAL (`st00:func_8010324C`) got comments for humans and kept their names: the screens and records they belong to are not identified (the START screen's step routines are reached through the table `D_8008DBB0` by the state word `D_800A38F0`, whose byte 1 is the sub-step; the actor and effect records are not seen as a kind). Locals and parameters of the five MATCHING functions had role names in the conversion commits (`state_word`, `flags`, `pad`, `mask`, `pick`, `slot`, `row`, `tbl`, `player`, `rec`, `fx`); `st00:func_8010324C` did not (the first draft of this section said so wrongly) and got them in m7-userpath36 r2: `arg0` -> `rec`, `s` -> `grp` (the group at +0x328), `c` -> `count` (the group counter, signed), `y` -> `y_before` (the height compared with the probe), `hit` / `hit_x` / `hit_z` (the hit mask as probed, reloaded before the x bounce, reloaded before the z bounce; `hit_z` first holds the 0x200 test), `v` / `new_x` (the x bounce: the absolute speed, the speed stored) and `v4` / `v5` -> `abs_z_dn` / `abs_z_up` (the absolute z speed of the 0x400 and the 0x800 arm); no global or field was named: `D_80098A58` (the message window's flags: bit 30 answered, the low byte the answer, bit 27 open) and `D_80098B30` (the pad word of the choices) have many users in the START functions that stay asm.


### The next play-path stops (m7-userpath37, 2026-10-14)
One rename, five kept names. The START screen's helpers and the actor slots they belong to are still not identified.


Locals and parameters of the functions finished in m7-userpath37 (the r2 naming pass; no function, global or field name changed, MATCH kept, `make check` identical):
`st00:func_80103FAC` `arg0` -> `rec` (the actor record, as in `func_8010324C`); `func_80047228` `arg` -> `row_index` (the row of the 16-byte list), `r` -> `bytes` (the record as bytes), `off` -> `entry_off`
(offset of the table entry), `row` -> `rows` (the list the entry points at); `Start_buster_bars_begin_blend` `s` -> `rec` (the state word's record as bytes); `func_80060618` `v` -> `choice` (the choice byte
`D_80098B2D`, whose copy `flags` the permuter's form shares) and `sel` -> `list_pos` (the list position, state byte +5). `tab` in `func_80047228` keeps its name (the table word, then the row's address:
the artificial reuse is the matching form) and `state_word` / `player` / `slot` / `ans` / `pad` were already role names.

### The next START-screen and play-path stops (m7-userpath38, 2026-10-15)
One rename, five kept names (the START screen's helpers and the stage effect it sprays are still not identified).


Locals and parameters (the naming pass, MATCH kept, `make check` identical): `Moji_cmd_DF_answer_list_clear` `none` -> `no_answer`, `q` -> `entry`; `Start_buster_bars_sum` `n` -> `player_no`, `sel` -> `entry` (the player's picked entry byte, 0 = none); `Start_load_bar_targets` `kind` -> `row_sel` (the pointer into `D_8008DB08`), `row` -> `picks` (the per-slot pick bytes); `func_800602A4` `arg1` -> `mode` (0 draws eight cells, else five); `func_80046B34` `arg1` -> `spec` (counts and rows packed in a word), `count2` -> `count_b`, `row` / `row2` -> `types_a` / `types_b`. `tbl`, `row_off`, `last`, `count`, `step`, `angle`, `rec` and `type` were already role names; `row_off`, `last`, `no_answer` and `entry` are the artificial matching forms and carry a codegen comment in the source (userpath38 r2).

### The next START-screen and play-path stops (m7-userpath39, 2026-10-15)
This pass kept six address names. The later m7-mainname3 pass verified parser opcodes 0xDD and 0xD7 for two of these commands and renamed them.


Parameters and locals (MATCH kept, `make check` identical): `func_80061A2C` / `func_80061C50` `value` -> `width` (the quad's width; the sprite tests it against 0x58 / 0x28 / 0x46). Types of the two draws: `Ft4H` / `SprtW` (a POLY_FT4 with the texture coordinates as halfwords, a SPRT with the texture word and size as words), local to `src/main/start_menu.c`.

### The save screen's real caller path (m7-card-t9p, 2026-10-12)
The SUPPORT screen (main state 5) and the loading task's steps it needs on the PC. MATCHING functions are renamed; FUNCTIONAL ones carry a proposed name in their comment and
get it when they match (the three `proposed` rows). No global or field was named: `D_80098A69` / `D_80098A6A` / `D_80098A6B` (phase, step, sub-step) are also the fade effect's bytes
(`func_80017C30`), so their meaning is not certain; the flag words `D_80098788`, `D_80098810`, `D_80098A72` have many users in the overlays.


### The card screens' route through the SUPPORT overlay (m7-card-t9q, 2026-10-12)
The six stops of the `--support-at` path in the SUPPORT overlay (`docs/pc-card-t9.md` T9q). Two MATCHING functions are renamed; `func_801D85D4`, `func_801D82DC` stay `func_` (the entry of
the tables or the step of the screen they are is not identified); the two FUNCTIONAL ones carry no name yet (`func_801D8490` a proposed one). No global was named: the buffers at `0x801EE000` /
`0x801EE800` are called "command buffers" in comments only (their words 0x112003 / 0x52003 look like commands, but no reader of them was traced), and the constants `SUPPORT_CMD_A`, `SUPPORT_CMD_B`,
`SUPPORT_TEXT` in `include/memmap.h` are tentative.


### The SUPPORT screen's steps and the scene view (m7-card-t9r, 2026-10-13)
`main:func_80023728` (MATCHING, renamed `Scene_view_draw`, name source: behaviour) takes the camera focus, distance, yaw and pitch (parameters renamed `focus`, `dist`, `yaw`, `pitch` after the roles
`func_80037FB4` gives them; locals `words`, `block`, `pos`). The SUPPORT overlay's live camera words are `D_801DC214` (the focus: four words), `D_801DC224` (distance), `D_801DC228` (yaw), `D_801DC22C`
(pitch), interpolated between `D_801DC230..` / `D_801DC240..` and the live words by `func_801D8B68` over `D_801DC212` frames (comment names only; no global renamed, the roles are read from the two callers).
`support:func_801D8824` (FUNCTIONAL, 832 B) gets the proposed name `Support_roll_talk_step` (its steps: the camera move, the text start and wait, four asm step routines, the draw).
`support:func_801DB8F8` (FUNCTIONAL, 744 B, m7-card-t9s) gets the proposed name `Support_data_talk_step` (the same steps as Roll's, for "Talk to Data": text entry 0x8F, then the menu "Energy Charge / Save / Tell me... / Nothing"; its choice "Save" goes to `func_801DBBE0`, the card screens).
`func_801D8564` (MATCHING, 0x801D8564) is named `Support_draw_models` (behaviour: it hands `func_80028F90`, a jointed model record drawer, the two command buffers, so the buffers are model records; t9r r2). The Moji handlers T9r and T9s converted take the names2 scheme by their index in the command table (0x8008AB2C) and the draw table (0x8008ACD4; the opcodes are decoded from `asm/us/main/data/data.data.s`); their parameters are `slot` and their locals `script`, `entry`, `text_pos`, `text_base`, `parse_pos`, `other_flags`, `random_value` (t9r r2, `[sym]` commits).



### The SUPPORT screen's Roll and Data branches, second part (m7-card-t9t, 2026-10-13)
All four on-screen facts are from the PC build (`pc_game --support-at`, docs/pc-card-t9.md T9t).


`func_8005DA1C` (`D_800BBD87`, the cursor state of `func_8005D528`) and `Weapon_charge_selected_special` (the player slot's halfword at +0x4FA charged by 0x10) keep their names: what they mean for the player is not settled (their comments say what they do). `func_80037604` now returns `s32` like its siblings (`actorhelpers.h`), and `Player_row_offset` (header inline) is the 8-byte stride of the per-player words.

### The SUPPORT screen's "Leave" and Roll's menu choices (m7-card-t9u, 2026-10-13)
All on-screen facts are from the PC build (`pc_game --support-at`, docs/pc-card-t9.md T9u).


`func_801DB2AC` ("OK" of the Item Development choice) keeps its name: what `func_80017C30` and `func_801DB43C` stand for is not settled (its comment says what it does). The scene-flag reading of `D_800BE3DB` is from the address (Sce_flag 0x800BE378 + 0x63 = flags 0x318..0x31F) and from the Support Car step that sets those flags; the on-screen list of destinations was not reached (the run stops at `func_80057D00` next).

### The stage's subdivided tile faces (m7-card-t9v, 2026-10-14)
The stop behind the SUPPORT screen's "Leave" (docs/pc-card-t9.md T9v). FUNCTIONAL, so the `func_` name stays and the proposed name is in the function's comment.


`func_801D9388` (MATCHING, m7-card-t9v) keeps its name: the set-up of the weapon list (both weapon steps run it at sub-step 2): it fills forty 0x50-byte records at `SUPPORT_WORK_FIRST` from the tables `D_801DBF48`, `D_801DBF4E` and the scene flags `0x4C0 + D_801DC0AE[i]`, hands each to `func_8002FA10`, and sets `D_801DC268` from `D_801DC0A4` by the player slot; what the records are (sprites of the list's icons are likely) is not seen yet, so no name.

`func_801DB43C` (MATCHING, m7-card-t9v) keeps its name: it scans the records of `D_801DBE90` (up to three scene flags each plus a reward number), clears the flags of every record whose flags are all set, sets the flag `reward + 0x2F4` and plays the sound 0x8A (0x8B when none fired); what the flags and the rewards stand for is not settled, so `func_801DB2AC` ("OK" of Item Development, its only caller) keeps its name too.

`func_8002FA10` (MATCHING, m7-card-t9w) kept its name until [m7-mainname23 r1](../naming-log/main-80010000.md#m7-mainname23-r1) named it `Table_lookup_entry_support` (after its callee `Table_lookup_entry` and the table constant; the entries stay unidentified): it is `func_8002F9C4`'s sibling, the entry lookup `func_8002FA38` over the table at 0x801F2000 (`ENTRY_TABLE_SUPPORT`, tentative; its caller found so far is the SUPPORT overlay's weapon-list set-up), and what the table's entries are is not identified.

`st05:func_80104774` (MATCHING, m7-card-t9w) keeps its name: handler 4 of the table `D_80130638` (the four slots the title controller sets up), a sixteen-step scripted scene of the player (flags 0x60A..0x60D, the texts 8, 0xB, 0xD and 0x17); which scene of the game that is was not seen on screen, so no name. Locals: `rec` (the handler record, step and countdown), `pl` (the player's record).

`st05:func_8010FE4C` (MATCHING since m7-swfix14; FUNCTIONAL in m7-card-t9w) keeps its name: entry 0 of the step table `D_80131320` (`func_8010FE10` dispatches on the record's byte +8), the first step of a stage object: marks it live, looks its entry up (`func_8002F9C4`), clears its work words and the sub-record at +0x368, moves it to step 1, starts animation 2 and runs one frame (`func_8010FF58`); which object it drives was not seen on screen, so no name. Parameter `obj`, locals `sub` (the sub-record) and `pos` (the position copy the original makes and never reads, kept for the match).

`st05:func_80116A2C` (MATCHING since m7-swfix14; FUNCTIONAL in m7-card-t9x) keeps its name: the second init of a stage object, the one the Leave and Item Development choices of the SUPPORT screen stop at: it is `func_8010FE4C`'s shape with a position (marks the record live, looks its entry up with `func_8002F9C4`, clears the sub-record at +0x348, copies the fixed-point position at +0x1C to the scratch position `D_80137F58` and the 16-bit one at +0x14 into the sub-record, rounds them with `func_8002FFC4` by the heading at +0x56, sets the colour halfwords to 0x80 and +0x78 to `D_80131814`, moves to step 1, starts animation 0 and runs one frame, `func_80116B70`); which object it drives was not seen on screen, so no name. Parameter `obj`, local `sub` (the sub-record; the MATCHING C copies the positions as structs, so the FUNCTIONAL locals `rec`, `w0`..`w3` and `ang` are gone). `D_80137F58` and `D_80131814` keep their names (a scratch position and the address stored at +0x78: their other users were not read).

`support:func_801DA7DC` (FUNCTIONAL, m7-card-t9x; renamed `Support_draw_weapon_gauge` by m7-shlname4 r1): draws one gauge of the weapon list of Roll's "Change Weapon" and "Enhance Weapon" steps (five calls from `func_801D9C74` with `lit` 0 and one with 1 for the highlighted line): an optional box behind the full gauge and two quads, the body and a 2-pixel tip, whose length is the entry-table byte scaled by the scroll counter. A proposed name `Support_draw_gauge` rested on the shape only (the code never said the gauge was a weapon figure and the screen was not read for it), so the `func_` name stayed until m7-shlname4 r1 applied the m7-shlname2 r1 proposal `Support_draw_weapon_gauge`. Parameters `len`, `y_off`, `lit`; locals `width`, `scale`, `quad`, `right`, `buf` (the display buffer), `p`, `x`, `y`, `y2`, `tagw`. The first parameter is `s32`: the original compares the whole register with 0xFF.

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
The script engine of the message windows (`src/main/collide_moji_hud.c`, from `func_80053B40`) reads one opcode byte at a time: below 0x84 it is a glyph, from 0x84 on the *draw* handler (`MojiDrawFn`, run while the stretch of text is drawn) comes from the table at `0x8008AAC4 + 4 * opcode` (the table proper starts at `0x8008ACD4`) and the *command* handler (`MojiCmdFn`, run while the window parses its script) from `D_8008A91C + 4 * opcode` (the table proper starts at `0x8008AB2C`); each has 0x6A entries, opcodes 0x84..0xED (decoded from `asm/us/main/data/data.data.s`). A handler is named `Moji_cmd_XX_what` / `Moji_draw_XX_what` after the first opcode XX that uses it, or `Moji_cmd_skipN` / `Moji_draw_skipN` when it only steps the parse or draw position by N and many opcodes share it (the shared ones list their opcodes). The FUNCTIONAL and asm handlers of the tables keep their `func_` names until they are converted, then take this scheme. The names are local to what the tables and the handlers' own code show; the player-visible meaning of an opcode is left out where the code does not say.


### The main program's pad and display start-up (m7-names2, 2026-10-13)

`src/main/game.c` holds the same pad and display code as the LOGO program (the LOGO names were chosen first); the main-program names follow them.


### The memory-card layer and the save image (m7-names2, 2026-10-13)

`src/main/memcard_save.c`. The card events are the eight handles `Card_init` opens (software class IOE, ERROR, TIMEOUT, NEW; hardware class the same); the file layer works on slot 0 or 1.


### The LOGO executable (m7-names2, 2026-10-13)
The program that shows the Capcom logo and the intro movie, then starts the main executable (`src/logo/main.c`, with `Logo_movie_read_start` in `main_80011940.c` and the rest after it in `main_80011A64.c` for its own compiler setting; `Logo_` names are local to the LOGO unit). Its pad and display code is the same as
the main program's (`PadState` and `GameDB` in `src/main/game.c`). Functions: all 30 plain-C ones that have a one-line behaviour; `func_800110E4` (empty) and the three asm ones (`func_800110EC`, `func_80011940`,
`func_80011DA8`) kept their names (`func_800110EC` became `Logo_strip_get` in m7-swfix17, `func_80011940` `Logo_movie_read_start` in m7-leftover1 r2, `func_80011DA8` `Logo_fade_setup` (FUNCTIONAL) in m7-shlname4 r1).


## Names


All the `Cd_*` rows above are in `src/main/cd_loader.c` (the CD loader, M4). Their addresses are the original ones; the unit's
own `INCLUDE_ASM` functions (`func_8001B89C`, `Cd_state_read_chunks`, `func_8001C95C`, `func_8001CC7C`, `Cd_ring_read_start`)
keep `func_` names: they are not C yet. Left unnamed on purpose, although they are C: `func_8001D648` (builds the argument of
`Cd_enqueue_7` from a packed id; its name is kept), `func_8001B4C4` and
`func_8001B63C` (empty), `func_8001B644` and `func_8001B6FC` (the same state machine with the stored value 1 and 2 into
`D_80098B42`, whose meaning is open), `func_8001B7B4` (a toggle of two saved words), `func_8001D854`, `func_8001D878`,
`func_8001D974`, and the globals `D_80098964`, `D_800988C0`, `D_80098828`, `D_800989C8`, `D_80098B42`, `D_80098A98` (meaning
not certain from the C).

Three globals named in M5 that are not CD-loader names (their users are other units):


`func_801D9C74` (FUNCTIONAL, m7-card-t9w; renamed `Support_draw_weapon_list` by m7-shlname4 r1): the per-frame draw and update of the weapon list of the SUPPORT screen's "Change Weapon" and "Enhance Weapon" steps (`func_801D9504` and `func_801DB1C0` are its only callers, both one-call wrappers); what the forty work records at `SUPPORT_WORK_FIRST` show was not seen on screen, so it got no name then; m7-shlname4 r1 applied the m7-shlname2 r1 proposal `Support_draw_weapon_list`. Locals: `sel` (the chosen entry), `work` (the first record), `rec`, `p` (the primitive being filled); `SupScreen` (a view of the state block `D_801DC208`) names the words it reads: `f0A` (the scroll counter D_801DC212), `x`/`y` (the panel corner), `scale0`/`scale`, `ax`/`ay`/`az` (the turn of the chosen record, `ay` grows by 0x30 a frame), `col` (the highlighted line).

### The headers-pass-5 conversions (m7-headers5 r2, 2026-10-14): names kept
Eleven functions converted to C by m7-headers5 got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: each is a per-frame step or state handler of a stage object whose kind the code does not
show (the mode handlers they call through `D_80118448`, `D_80118590`, `D_80118480`, `D_8011B410`, `D_80114EC4`, `D_80132200`, `D_80131998` were not read in this pass; the groups at +0x308 (st13 `func_8010BFC4`, the st0b state handlers) and +0x348 (the two st13 steps) have no known purpose, while st1a's +0x348 is a scrolling-text cursor and st19's +0x2E8 is working storage for rotation and scale vectors, which still does not say what the object is), so any `Subsys_verb_noun` would
be a guess; the one-line behaviour is in each function's comment. Their tables and the other globals they use keep `D_` for the same reason (the tables are shared by handlers whose behaviour is not read yet). Fields keep their offset names: none of
the uses fixes a meaning beyond what the comments say (e.g. `f15E` is a colour halfword, written by the colour routines `func_8010BFC4`, `func_8010C764` and `func_8010EE48` among these eleven, `f56` is a 12-bit heading, `fAC`/`fAD` the animation number and its previous value).


### The headers-pass-6 conversion (m7-headers6 r1, 2026-10-14): name kept
One function converted to C by m7-headers6, `st0b 0x8010B914`, got its comment and readable parameters (`obj`, `grp`; "The naming pass" above). **It is not renamed**: it is a state step of a stage object whose kind the code does not show (it tests the flags 0x02/0x40/0x04/0x800/0x200/0x400/0x01 of the object and steps its `f09` state machine, then calls `func_8010BBA0`/`func_8010BAFC`; neither callee is read yet). The two stores shared by case 1's and case 2's arms are written as `goto` labels (`set3`, `set4`), the only spelling that kept the shared `sb v0,9` tail (the C is MATCHING, `make check` byte-identical); `make pc-check` and `make hygiene` accept them.


### The headers-pass-10 conversions (m7-headers10 r1, 2026-10-15): names kept
Six functions converted to C by m7-headers10 got their comments and readable locals and parameters ("The naming pass" above): `st05 0x80101420` (parameters `arg0` the title object record, `p` the player's f09 byte, `v` the saved player vector), `st05 0x801079D0` (`c` the title controller), `st19 0x80106CF4` (`owner` the object func_80036294 returns, `fx` the pool object, `dmg` the damage, `row`, `slot`) `st17 0x80109A58` (`cur` the text-cursor sub-record at +0x4E0, `scene` the scene record) `st17 0x801064E4` (`life`; the spark stays `arg1` cast at each use, the table type is `void (StgRec *, s32 *)`) and `st0a 0x8010FF18` (`idx` the table index, `ret`; the view `StgFxView` from 0x8C). **None is renamed**: the first is a six-state handler of the title (setup, waits, the player's start at the title position and the camera aim); the second a state machine of the title controller reached through the stage table `D_80130970` whose handlers return a flag (hence `TitleFnR` in `st05/roamers_and_spawns.c`, `func_80106C08` calls the table through it); neither tells what screen of the title it belongs to (the scene flags 0x204/0x212/0x209/0x246 are the pad bits of the title menu, unread). Fields keep their offset names.


### The headers-pass-9 conversion (m7-headers9 r1, 2026-10-15): names kept
Three functions converted to C by m7-headers9 got their comments and readable locals and parameters ("The naming pass" above): `st0b 0x8010C8C0`, `st09 0x80113D08`, `st17 0x80116B04`. **None is renamed**: the first is a handler of the same family as `func_8010C69C` (a group of three kind-5 effects shaded by height; the owning object is unknown), the second the step of a moving object (phase cycle 0,2,4,6, a trail effect every second frame, a landing test) and the third a state of the stage sequence (its neighbour `func_80116D94` is the next phase); none of the three tells what object or stage they belong to. Fields keep their offset names.


### The headers-pass-8 conversion (m7-headers8 r1, 2026-10-15): names kept, two types named
Five functions converted to C by m7-headers8 got their comments and readable locals and parameters ("The naming pass" above): `st05 0x80124CAC` and `0x80123124`, `st09 0x80100DF4`, `st15 0x80100B34`, `st0b 0x80106278`. **None is renamed**: all five are per-frame or state steps of stage objects whose kind the code does not show (the mode tables `D_80132294`, `D_801321BC`, `D_8011DDD4` were not read in this pass; the st15 function sequences the leave of a stage but its callees are unread, the st0b one is a four-step sequence on one part of a larger boss-like record). Fields keep their offset names. Two types are named for what they hold: `Stg09Mark` (a position record the st09 object writes for each of its two marks; the marks are `PS1_P` addresses in the group) and `Stg09GrpFx` (the 0x50-byte group at +0x328 of that object: flags, turn halfword, the two mark addresses and the loop index), both in `src/ovl/st09/stage_entry_and_linked_chaser.c`; `StgBlk2E8` (st0c, the 0x2E8 block: damage word, hit counter, flag bytes) is named for its offset until `func_801065E4` is converted.


### The headers-pass-7 conversion (m7-headers7 r1, 2026-10-15): names kept, one data name added
Six functions converted to C by m7-headers7 got their comments and readable locals and parameters ("The naming pass" above): `st14 0x8010B840`, `st15 0x80100EA8` and `0x801013DC`, `st05 0x80120D34`, `st04 0x801065FC`, `st06 0x8011D4AC`. **None is renamed**: the first, fourth and fifth are per-frame steps of stage objects whose kind the code does not show (their mode-handler tables `D_80115BEC`, `D_80132134`, `D_8010CA34` were not read in this pass), and `st06 0x8011D4AC` is the step of a moving object (a knock-away from the player's heading, then a countdown), also of unknown kind. The two st15 functions run two trigger schedules (a list of 6-byte entries: a scene key, a second key and a table index, ended by an 0xFF low byte) and hand a table word to a handler pair; the schedules and the handlers are not read, so they keep `D_` and `func_`. Fields keep their offset names, as in the earlier passes.

`D_800C4C50` gets **no** second C name (m7-headers7 r2): the first attempt declared `Scene_key` as an `__asm__("D_800C4C50")` alias of the symbol, which the permuter's `base.c` cannot parse (`tools/permute.sh --prepare` failed). The halfword over the scene record's bytes +8 (`D_800C4C50`, low) and +9 (`D_800C4C51`, high) that stage code compares with constants such as 0x1B00 and 0x1C00 is read as `*(u16 *)(D_800C4C48 + 8)` (PS1-layout), the form st00, st07 and st1b already use; it gives the same `lui/lhu` pair as the original's `lhu %lo(D_800C4C50)` for st15 `func_80100EA8` and `func_801013DC`. Asm readers of the halfword by symbol: st00 (2 functions), st02 (2), st1e (2), st1a `func_80129EC4`, st15 (these two); the byte users in main and the overlays keep the `u8` name.


`st05:func_801228EC` (MATCHING, m7-card-t9zb; 432 B) keeps its name: an entry of the dispatch table `D_8012DB2C` (`ObjCall`, shared declaration in `include/ovl/st05obj.h`, `FT_SAME_TYPE` in `src/pc/functest/wraps.c`), the per-frame step of the stage object the Leave choice of the SUPPORT screen runs (its first stop after `func_80116254`'s walk); which object it is on screen was not seen. Parameter `obj` (was `h`; the slot is viewed through the casts `OBJ` / `MOVE` at each use, a local copy costs a register), local `mtx` (the matrix at +0x8C), `sp28` (the scale vector). It copies position, fixed-point position and rotation to the previous-frame fields, calls the sub-handler `D_80132184[f08]`, rebuilds the matrix and, by flags, calls `func_8002C8CC` and `func_800341BC`.

`st05:func_80122A9C` (MATCHING, m7-card-t9zb; 264 B) keeps its name: entry 0 of the sub-handler table `D_80132184`, the set-up of the object `func_801228EC` runs. Parameter `arg0` stays (the record `StgRec`), locals `mtx`, `sp10`. `D_801321A8` (what +0x78 points at) was not read.

`st05:func_80108324` (MATCHING, m7-card-t9zb; 620 B, `roamers_and_spawns.c`) keeps its name: entry 1 of the mode table `D_80130A44` (selected by `f08` in `func_80107E08`; it dispatches the handler table `D_80130A50` by `f09`, the table of `func_80109E84` too): the per-frame step of a stage object with the tail sub-record at +0x348 that picks the next state when a handler sets sub flag 1. Parameter `obj` (was `arg0`), locals `sub`, `child` (the object linked at the sub-record's +0x38). `StgTail348` got `f8` and `fA` (the countdown that runs to 0). The states' meaning on screen was not seen.

`st05:func_80109E84` (MATCHING, m7-card-t9zb; 256 B) keeps its name: entry 16 of `D_80130A50`, a rise (4 a frame, eight frames) then a drop (8 a frame, eight frames) of a stage object, with the animation byte `fAC` = 0x11 and the bytes +0x10B / +0x10F set to -1. Local `sub`. The object was not seen.

`st05:func_8011366C` (MATCHING, m7-card-t9zb; 320 B) keeps its name: entry 5 of the sub-state table `D_80131398` (`func_8011214C` calls the table; entry 4 is the turn of `func_801134E0`): the sounds 0xDF and 0xE0 (`func_8001A050`) with an eight-frame countdown each, driven by the flag bits 0x10 / 0x20 of the byte +0xF of the record that `St05Rec328.f34` points to. Parameter `obj`, locals `sub`, `b` (the flag byte). `St05Rec328.f4` became a word/halfword union (the countdown halfword and the word `func_80110D38` clears).

`main:func_8005861C` (MATCHING, m7-card-t9zb; 292 B) keeps its name: a message-window command (`MojiCmdFn`, right after `func_8005851C` in the command table, Enhance Weapon's next stop after the walk): a three-way call on the weapon rows of the SUPPORT screen (labels in command bytes 2, 3, 4; the flag bit 0x20000 of `D_80098A58` follows the choice). Parameter `slot` (the message window), locals `bank` (`D_800989D4`), `entry`, `row`, `pick`, `next`. What the rows mean in the game's terms was not read, so no name (`Moji_cmd_..._branch` would claim more than seen).

`st05:func_80105F2C` (MATCHING, m7-card-t9zc; 256 B, `text.c`) keeps its name: one slot of the object run loop `func_80105D08`: if slot `slot` (a signed byte, 0..31) has its bit in the mask `D_8012F454` it runs the queued call (class 0x20 or 0x60 by `func_8002FE74`, the scratchpad tables 0x58 / 0x60) and clears the bit. Parameter `slot` (was `arg0`); the declaration is one line in `include/ovl/st05obj.h` (the twelve local copies are gone). The stage-start code calls it for slots 3, 4 and 5; what those objects are was not seen.

`st05:func_801145D0` (MATCHING, m7-card-t9zc; 156 B, `leashed_route_actors.c`) keeps its name: entry 2 of the mode table `D_801313DC` (`StgFn`): gives the object's slot back (`func_80031824`), runs the other object at +0x33C through the scratchpad table at 0x58 (byte +8 = 2 first) and, when bit 6 of that object's byte +0xF is set, calls `func_800318D8` with `D_80138094`. Parameter `obj`, local `tgt`. Neither object was seen on screen.

`st05:func_80116380` (MATCHING, m7-card-t9zc; 424 B, `leashed_route_actors.c`) keeps its name: the hit reaction of the stage objects with the sub-record at +0x308 and a damage counter at +0x35C, the sibling of `func_80116254` (sounds 0xA0, 0xA2, 0xA3 by `func_8001A050`, scene flags 0x605 and 0x610). Parameter `obj`, locals `hit`, `dmg`, `left`. What the flags 0x605 / 0x610 stand for, what `func_8005D620` does and what the object is was not read.

`st05:func_80111F80` (MATCHING, m7-card-t9zc; 460 B, `companion_attackers.c`) keeps its name: entry 1 of the mode table `D_80131380` (`StgFn`), the step of the sub-record at +0x328 with the hand-over of the sub-state at the end (the twin of `func_8011214C`). Parameter `obj`, local `state`. The sub-states' meaning was not read.

`st05:func_80112284` (MATCHING, m7-card-t9zc; 448 B, `companion_attackers.c`) keeps its name: what `func_80112264` (entry 0 of `D_80131398`) calls, the approach of the stage object to the object linked at +0x35C (heading turn by +0x66, a 0x20-frame countdown). Parameter `obj`. `D_80137F30` / `D_80137F38` are scratch copies of the target's 16-bit and fixed-point position; the new type `St05P16` (four words copied as one unit) is in `include/ovl/st05obj.h`.

`main:func_80058740` (MATCHING, m7-card-t9zc; 72 B, `collide_moji_hud.c`) keeps its name: entry 195 of the message command table `D_8008AB08` (the table that holds `func_8005861C` at entry 89 and `Moji_draw_C1_call` at 176): pushes the draw position + 5 on the slot's stack (index `hBE`) and jumps by the label that `func_8005861C` stored in `sC2`. Parameter `slot`. It is Enhance Weapon's stop that the walk after the three-way call reaches; the command's game name was not read.

`st05:func_80112230` (`companion_attackers.c`; C since T9za) now reaches the companion's pool slot through `PS1_P_LOW`: a zero link (the allocation failed, the pool was full) crashed the PC build at the end of the Leave object.

### Enhance Weapon's price steps and Leave's sub-states 7 and 8 (m7-card-t9ze r1, 2026-10-15)
The opcode of a message command or draw handler is the index of its slot in `D_8008A91C` / `D_8008AAC4`. `func_80113100` and `func_801132AC` keep their names (no honest name: which stage objects use sub-states 7 and 8 is not known); `func_80112444` (sub-state 2) and `func_80112B58` (6) are still asm. For `func_80113100`, superseded: named `Stg_step_aimed_signal` by m7-stgcensus1 r1 (row at 0x80113100 above)


### Leave's sub-states 2 and 6 and the shot of the stage objects (m7-card-t9zf r1, 2026-10-16)
All four are MATCHING and keep their names: no honest name says more than the table slot (which stage objects use the +0x328 sub-record, and what the shot is, is not known). Their comments (the block above each definition) were written with the conversion. **Correction of the T9ze rows above:** a creation value cannot start the sub-states 7 and 8 either: `func_80111CEC` (mode 0) overwrites `f08`/`f09` with 5/4, 1/3 or 1/1, so {0, 2, 6, 7, 8} are reached only by the hand-over of `func_80111F80` or by a debugger poke (`docs/pc-card-t9.md`, T9zf).


### The next START-screen and play-path stops (m7-userpath40 r1, 2026-10-15)
Five functions of `collide_moji_hud.c` converted to C by m7-userpath40 got their comments, readable locals and honest names ("The naming pass" above); the opcode of each is derived from the handler tables: `D_8008A91C[cmd]` (commands, from 0x84) and `D_8008AAC4[cmd]` (draw) overlap in the data, so the opcode of a handler is the index of the table slot that holds its address (not the handler's code address): (slot − 0x8008A91C) / 4 for a command, (slot − 0x8008AAC4) / 4 for a draw handler (e.g. (0x8008AC84 − 0x8008A91C) / 4 = 0xDA). The symbol and C renames are separate commits from the conversions (the `DA` rename came right after its conversion, `bb4ca4a7`). `func_80046F38` (FUNCTIONAL, `stage_fx.c`) keeps its name: the types of the four entries of `D_8009A6C0` are not read.


### The START-screen and play-path stops of m7-userpath41 (m7-userpath41 r1, 2026-10-15)
Six functions got their comments, readable locals and honest names ("The naming pass" above). The opcode of a draw handler is the index of its slot in the draw table `D_8008AAC4`: (slot − 0x8008AAC4) / 4.


### The headers-pass-11 conversions (m7-headers11 r1, 2026-10-15): names kept
Functions converted to C by m7-headers11 got their comments and readable locals and parameters ("The naming pass" above). None is renamed unless a row says so.


### The state-0 handler of the shot's effect record (m7-card-t9zg r1, 2026-10-16)
`func_80045274` (MATCHING, 196 B) keeps its name: it is entry 0 of `D_8008A290`, the state table of an effect record; in the poke run it is the first handler to run after `func_80127054` spawned the shot's effect record (kind 1 / 0x85) [M], but the dispatch from the record's kind to `func_80045238` was not read and what the effect looks like is not known, so no honest name says more than the slot (`func_800450B0`, its twin of `D_8008A288`, keeps its name for the same reason). Comment written with the conversion; local `t` -> `lowered`; the table `D_80097DF0` is read as 12-byte rows `StgFxDef` (`w14`, `w18`, `b22`, `b23`, `b24`, `b08`, named by the record offsets they fill, since the meaning of the fields is not known).


### The other states of the shot's effect record (m7-card-t9zh r1, 2026-10-16)
The six handlers of `D_8008A290` after state 0 got their comments, a shared `StgFxMv` view (halfword position/animation/velocity fields) and readable locals. **None is renamed**: the record's purpose is still unread (the dispatch from the record's kind to `func_80045238` was never found), and "effect record state N" says no more than the address does.


### The START-screen and play-path stops of m7-userpath42 (m7-userpath42 r1, 2026-10-15)
Six functions got their comments, readable locals and honest names ("The naming pass" above). Opcodes: command table slots from 0xDC at 0x8008AC8C (4 bytes per opcode); draw slots (slot − 0x8008AAC4) / 4.


### The new-variant stops of m7-userpath44 (m7-userpath44 r1, 2026-10-16)
Seven functions got their comments and readable locals; none of the effects is identified well enough for a name, so the names stay ("The naming pass" above). `func_80043340` had no comment: it got one here.


### The stops of m7-userpath45 (m7-userpath45 r1, 2026-10-16)
Six functions got their comments and readable names. Two are renamed by their opcode, the others keep their names (the screens and actors they belong to are not identified); `func_8006430C` is FUNCTIONAL, so its name is a proposal.


### The throw's object of m7-card-t9zj (m7-card-t9zj r1, 2026-10-17)
Six functions of st05's object that Leave's mode-5 object spawns through `D_80130AAC` (the poke path of "T9zj" in `docs/pc-card-t9.md`) got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: what the object is on screen was not seen (the sub-record at +0x348, the sub-state tables `D_80130AAC` and `D_80130AB8` and the twins of `func_80107E08` are the evidence), so the `func_` names stay; the tables keep theirs.


### The stops of m7-card-t9zk (m7-card-t9zk r1, 2026-10-17)
Six functions got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: what the throw's object, the bobbing object and the D_80131988 object are on screen was not seen, `func_8005D7C0` clears rows of a table whose meaning was not read, and `func_8002F9EC` is a wrapper whose table (0x80190000) is not identified.


### The bearing pair of m7-card-t9zi (m7-card-t9zi r1, 2026-10-16)
Two functions got their comments and readable locals and parameters ("The naming pass" above). **Neither is renamed**: they are the word-position twins of `func_80031198` and `func_80031EF0`, which also keep their names, and no honest name distinguishes the pair from them without renaming all four (a separate `[sym]` step if wanted).


### The stops of m7-userpath47 (m7-userpath47 r1, 2026-10-16)
Nine functions got their comments and readable locals; none is renamed (the stage window records, the START list and the actor slot's kind are not identified); `Stage_choice_setup` and `func_8003B540` are FUNCTIONAL, so a name would only be a proposal and the evidence does not carry one.


### The stops of m7-userpath46 (m7-userpath46 r1, 2026-10-16)
Six functions got their comments and readable locals; one is renamed by its opcode, the others keep their names (the START list and the window frame animations are not identified); `func_8005B98C` is FUNCTIONAL, its twin `func_8005A874` too, so their names stay proposals.


### The START-screen and play-path stops of m7-userpath43 (m7-userpath43 r1, 2026-10-15)
Three functions got their comments and readable locals; the effects they belong to are not identified, so their names stay ("The naming pass" above).


### The header pass 12 (m7-headers12 r1, 2026-10-16)
Functions converted to C by m7-headers12 got their comments and readable locals and parameters ("The naming pass" above). **None is renamed**: each is a per-frame step or state handler of a stage object whose kind the code does not identify.


### The headers-pass-13 conversions (m7-headers13 r1, 2026-10-16): names kept
Five copies of one steering handler converted to C by m7-headers13 got a comment and the parameter `obj`: `st03 0x8010EC54`, `st12 0x80105994`, `st08 0x8010890C`, `st10 0x80108C68` and the older `st13 0x80110A10`. **None is renamed**: the object is unknown (a walking stage object with the block at +0x348, `StgSteerSub` in `include/ovl/stgsteer.h`); the comment has the sub-states.


### The headers-pass-13 st17 conversions (m7-headers13 r1, 2026-10-16): names kept

### The headers-pass-13 st0a conversion (m7-headers13 r1, 2026-10-16): name kept

### The headers-pass-14 st1b conversion (m7-headers14 r1, 2026-10-16): name kept

### The headers-pass-15 st0c conversions (m7-headers15 r1, 2026-10-16): names kept

### The userpath48 conversions (m7-userpath48 r1, 2026-10-17): names kept
Six functions converted to C by m7-userpath48 got their comments and readable locals and parameters ("The naming pass" above). **None is renamed** (the objects behind them are not identified): `func_8004678C` is the rising phase of a hopping effect record (locals `half_size`, `vspeed`; the record is whatever `func_8004676C` starts, not read), `Island_map_screen_state` is main state 8 of `D_80082114`, a full-screen menu entered with SELECT in play (its two callees `func_8006259C`, `func_800625DC` are asm and unread: a name such as `Menu_...` would guess what it offers), `func_800169AC` the twin of `func_80016798` for state 10, and `st00 func_801126DC`, `func_801127A0`, `func_801128CC` are states 2, 3 and 4 of the door object whose state 1 is `func_80112568` (parameter `arg0` -> `door`; fields keep offset names). The door's fields are tied to the events 0x7B1 / 0x7B2 and the trigger test of `Stage_trigger_test` only by the comments.


### The userpath49 conversions (m7-userpath49 r1, 2026-10-17): names kept
Seven functions of `src/ovl/st00/ruin_objects.c` converted to C, each with its comment and readable locals (`record_words`, `next_state`; "The naming pass" above). **None is renamed** (the objects are not identified beyond their behaviour: a door and a model that scales about Y).


### func_8006259C (m7-userpath49 r2/r3, 2026-10-17): back to asm, name kept
The r2 conversion (MATCHING with an `__asm__("D_800987F4")` second name) was reverted in r3: the alias idiom is not accepted (`docs/hard-ptrorder.md`, state 8 stops), and no single declaration matches. The function is `INCLUDE_ASM` again, so there is nothing to name yet. What r2 read from the asm for the day it goes FUNCTIONAL: `D_800987F0` is the step (a byte read and written through `$gp`, cleared as a word by this function), `D_800987F4` the mode (word cleared, then its low byte set from `D_800C1B62`), `D_800987F5` the cursor byte; what the menu offers is for `func_800625DC` (and `func_80062880`, `func_800627D8`) to say, so the names stay.


### The island map screen (m7-userpath50 r1, 2026-10-18): main state 8
Main state 8 (`Island_map_screen_state`, entered with SELECT in play when the map flag `D_80098004` is 0) shows a picture of the island with a blinking blue marker; the pad turns between pages (the town with its districts, the gates and portals). **Source of the identification: our own PC build**, `--state-at pass:9000 8 0` on the SHORT prefix with frame dumps at vblank 18500 (the district map, a red marker on the player's position) and 19100 (after RIGHT: the gate and portal page), 2026-10-18; and two no-op experiments: with `func_800627D8` empty the picture is gone and only the marker is left, with `func_80062880` empty the picture stays and the marker is gone. No Capcom name is attested, so the names are `behaviour:` names.


The earlier "kept" rows for `Island_map_screen_state`, `func_8006259C` and `func_800625DC` (m7-userpath48 / 49) stand: `Island_map_screen_state` is the handler of the island map state and is not renamed until the whole state is understood (its step 3/4 CD file 0x15 is the play data).

### The scene transition of a door (m7-userpath50 r1, addendum 1, 2026-10-18): names kept
`Scene_step_transition` steps the scene record `D_800C4C48` (byte 0 nonzero while a transition runs, byte 1 the mode); for the mode that opening a door starts (the user's stop at the second door of the game) it calls `Scene_door_dispatch`, which dispatches on the record's byte +4 (the phase) through `D_8008A778`; phase 0 is `Scene_door_phase0`. Both MATCHING, comments written. **Names kept:** what the mode is called in the original, and what the later phases do, is not read (the next stop is phase 1, `Scene_door_phase1`, 828 B); `Scene_door_...` would guess.


### The second door's transition, phase 1 and the object behind it (m7-userpath51, 2026-10-18): names kept
`Scene_door_dispatch` dispatches the scene record's phase byte +4 through `D_8008A778`; phase 0 is `Scene_door_phase0`, phase 1 **`Scene_door_phase1`** (14 steps on byte +5; its steps 3 and 11 call `func_80048A9C`). The door object (st00) runs `func_801068A8` (actor wrapper over the handler row `D_8011C020`), `func_80106B10` (state handler over `jtbl_801000D4`), whose state 0 calls `func_80106974` (set-up) and `func_801074F0` (the rotated offset). All six carry a comment for humans; no name is invented, because what the transition is called in the original (and which door object this is) is not attested.
`Scene_door_dispatch` dispatches the scene record's phase byte +4 through `D_8008A778`; phase 0 is `Scene_door_phase0`, phase 1 **`func_80048704`** (14 steps on byte +5; its steps 3 and 11 call `Scene_door_wait_fade`). The door object (st00) runs `func_801068A8` (actor wrapper over the handler row `D_8011C020`), `func_80106B10` (state handler over `jtbl_801000D4`), whose state 0 calls `func_80106974` (set-up) and `func_801074F0` (the rotated offset). All six carry a comment for humans; no name is invented, because what the transition is called in the original (and which door object this is) is not attested.
`Scene_door_dispatch` dispatches the scene record's phase byte +4 through `D_8008A778`; phase 0 is `Scene_door_phase0`, phase 1 **`Scene_door_phase1`** (14 steps on byte +5; its steps 3 and 11 call `Scene_door_wait_fade`). The door object (st00) runs `func_801068A8` (actor wrapper over the handler row `D_8011C020`), `func_80106B10` (state handler over `jtbl_801000D4`), whose state 0 calls `func_80106974` (set-up) and `func_801074F0` (the rotated offset). All six carry a comment for humans; no name is invented, because what the transition is called in the original (and which door object this is) is not attested.


### The T9zl conversions (m7-card-t9zl r1, 2026-10-18): names kept
Six functions converted by m7-card-t9zl got their comments and readable parameters and locals ("The naming pass" above). **None is renamed**: the objects behind them are not identified beyond their behaviour. `func_8002CA10`'s parameters are `pos`, `flags8`, `div64`, `low12`; `func_8002FBF4` (comment since the conversion; locals `rec`, `bits`, `i`, `j`; renamed `Pool_free_below_entry_area` by m7-lane6big1 r2); `func_8011B0B4` (`obj`, `sub`, `i`, `ang`, `t`); `func_80101A70` (`obj`, `table`); `func_8011E92C` (`obj`, `q`, `prev`, `cur`, `val`, `tint`); `func_8011CF8C` (`obj`, `fx`, `step`, `vx`). The in-use words `D_800989F0`, `D_800987E8`, `D_80098B20`, `D_800987CC`, `D_800989CC` stay scalar `u32` in the committed source (an experiment with `u32 []` is in `docs/hard.md`).


Six functions converted by m7-card-t9zm got their comments and readable locals ("The naming pass" above). **None is renamed**: the objects behind them are not identified beyond their behaviour.


Six functions converted by m7-card-t9zn got their comments and readable locals ("The naming pass" above). **None is renamed**: no Capcom name is attested and the objects behind them are identified only by behaviour.


Six functions converted by m7-card-t9zo got their comments and readable locals ("The naming pass" above). **None is renamed**: no Capcom name is attested and the objects behind them are identified only by behaviour.


Six functions converted by m7-userpath52 got their comments and readable locals ("The naming pass" above). **None is renamed**: all are handlers of the stage objects behind the second door whose kind the code does not show.


m7-swfix3 (swfix lane): the functions converted this round got comments and readable locals and parameters ("The naming pass" above). **None is renamed**: they are state handlers and per-frame steps of stage actors and objects whose identity is not read from the code.


Five functions converted by m7-userpath54 got their comments and readable locals ("The naming pass" above). **None is renamed**: all are per-frame or set-up steps of actor records whose kind the code does not show (the ledge-grab step, the fall start, the wrapper and set-up of a slot with its group at +0x4E0).


Fourteen functions converted by m7-userpath55 got their comments and readable locals ("The naming pass" above; the effect record's comments and names are in `63fb96f7`, the others carry theirs in the commit that converted them). **None is renamed**: all are per-frame, state or damage steps of records whose kind the code does not show (the D_8011CAE4 / D_8011CAF0 effect records, the slot with its group at +0x4E0, the height probes).

Six functions converted by m7-userpath56 (`func_8010B1C0`, `func_8010B4B0`, `func_8010B6C8`, `func_8010BDF0`, `func_8010BED4`, `func_8010AD08`) got their header comments (phases, group fields, descriptor table `D_8009884C`) and readable locals (`obj`, `g`, `pl`, `count`, `top`, `hit`) in the commit that converted them. **None is renamed**: they are state steps of a slot whose kind the code does not show.


### The T9zr conversions (m7-card-t9zr r1, 2026-10-20): names kept, one proposed
Five functions of `camera.c` converted by m7-card-t9zr got their comments and readable parameters and locals ("The naming pass" above): `func_80037C50` (`rec`, `p`, `n`), `func_80037818` (`rec`, `idx`, `p`, `h`), `func_80037CD8` (`cell`, `x`, `z`, `i`, `nx`, `nz`, `c`, `rec`; the unused `pad` is a codegen device), `func_80037890` (`bits1`, `bits2`, `rec`, `pos`, `shift`, `hed`, `scatter`, `radius`, `count1`, `count2`, `angle`, `step_a`, `step_b`, `rnd`, `piece`, `theta`) and `func_800398F8` (`power`, `near`, `far`, `pos`, `d`, `dist`). **None is renamed**: the IDX records (12-byte records at `0x8015C000`: a position, a hit-point count with a shift in the top four bits, a node word) are tile objects whose kind the code does not show (they are hit, flood-filled by their record number in the tile window and burst into debris when destroyed), and an honest name needs that kind. No Capcom name is known for any of them. `func_80037890` is FUNCTIONAL, so its proposed name is only in the comment; the five stay `func_` until the kind of the object is known.


### The T9zs conversions (m7-card-t9zs r1, 2026-10-21): names kept
(The rows below: the three of `model_tables.c`, then `st05:func_8011B534` and `main:func_80037BB4`, each in its own naming-pass commit.)
Three functions of `model_tables.c` converted by m7-card-t9zs got their comments and readable parameters and locals ("The naming pass" above): `func_80030934` (`obj`, `tgt`, `speed`, `cap`), `func_80030968` (`obj`, `tgt`, `speed`, `cap`, `lead`) and `func_800309E0` (`from`, `to`, `vel`, `steps`, `speed`, `cap`, `lead`; locals `d` the offset, `v` the velocity, `dist`, `flat`). The parameters are words in the prototypes (the overlays declare `s32`, xdeclcheck) and are narrowed to halfwords in the prologue, as the original does.


See [historical naming note 4](../naming-log/main-80040000.md#historical-naming-note-4) in the naming log.

See [historical naming note 5](../naming-log/main-80040000.md#historical-naming-note-5) in the naming log.

See [historical naming note 6](../naming-log/main-80040000.md#historical-naming-note-6) in the naming log.

### The T9zt conversions (m7-card-t9zt r1, 2026-10-21): names kept

See [historical naming note 7](../naming-log/main-80040000.md#historical-naming-note-7) in the naming log.

### The T9zu conversions (m7-card-t9zu r1, 2026-10-21): names kept

`main:func_80055BB0` is opcode 0xA8 of the message command table `D_8008A91C` ((0x8008ABBC − 0x8008A91C) / 4 = 0xA8, between `Moji_cmd_A7_screen_fx` and `Moji_cmd_A9_clear_bit16`); what the command is for in a script is not known (it calls the draw handler indexed by +0x7C when flag 0x4000000 is set), so the `Moji_cmd_A8_` name waits. `main:func_80053158` takes `(rec, o)`: `rec` the player record of `Actor_frame_update`, `o` the record whose word +0xC0 it holds (moved along with it); the name waits for the second record's identity. `st05:func_8012CD7C` (a spark step with `life`), `func_80103744` (steps the byte f08 of the object at f24 and clears its f09), `func_801103D8` (the sibling of `func_80110850`) and `func_8011061C` (a counter-driven mode handler): names kept, the roles are read off the field offsets only. The `D_80131344` handlers' third parameter is `StgCnt *` (the counter group at +0x348) and the second the scene record `StgRec *`.

See [historical naming note 8](../naming-log/main-80040000.md#historical-naming-note-8) in the naming log.

See [historical naming note 9](../naming-log/main-80040000.md#historical-naming-note-9) in the naming log.

### The m7-swfix9 conversions (r1, 2026-10-21): names kept

See [historical naming note 10](../naming-log/main-80040000.md#historical-naming-note-10) in the naming log.


`main:func_8001DDC0` (`load_stream.c`, converted by m7-swfix9 after the eleventh D1 amendment) got its comment and the parameter name `arg0` stays (the caller is not read): it stores a byte pair in the gp-window halfword `D_80098198` (low byte) and the byte `D_80098199`
and returns the halfword. **Not renamed**: what the pair is (and the stream `func_8001DD88` reads it from through `D_80098B60`) is not known; the globals keep `D_`.

See [historical naming note 11](../naming-log/main-80040000.md#historical-naming-note-11) in the naming log.

Three functions converted by m7-userpath61 (nothing is renamed; the names are proposals): `st00 0x80115CA4` (the countdown step after `func_80115C4C`: at 0 it calls `func_8001B2F0(0xF)` and `func_80031A4C` (the call the dying state also makes), at 0x10 it copies the word +0x2C into the IDX node of the record +0x44; propose `Stg_countdown_step` once the actor is identified), `main 0x8001FA94` and `0x8001FBC4` (per-stage table setters of `stage_sounds.c` that pick halfwords of the stage's object table from the Game_work byte +0x52 and scene flags 0x630 / 0x1C / 0x1B; with `func_8001F828`, `func_8001FB24`, `func_8001FB54`.. propose `Stage_set_table_*` once the table is named). No Capcom name is attested for any of them.

### The m7-swfix10 conversions (r1, 2026-10-21): names kept

See [historical naming note 12](../naming-log/main-80040000.md#historical-naming-note-12) in the naming log.


### The m7-swfix11 conversions (r1, 2026-10-22): names kept

See [historical naming note 13](../naming-log/main-80040000.md#historical-naming-note-13) in the naming log.


### The T9zv conversions (m7-card-t9zv r1, 2026-10-21; review fixes in m7-card-t9zw)

Six st05 functions (`func_8010B8B0`, `func_8010B9E4`, `func_8011070C`, `func_80102E3C`, `func_8010D5FC`, `func_8010FD68`) have a header comment each (the review fix added the two for `func_8010B8B0` and `func_8010B9E4`, the first two mode handlers of an object whose identity is not read) and role names for every parameter and local. Parameters: `obj` (the stage object) in `func_8010B8B0`, `func_8010B9E4`, `func_80102E3C` and `func_8010D5FC`; `func_8011070C(obj, scene, group)` (the object, the scene record, the counter group at +0x348); `func_8010D5FC`'s `temp_a1` is `animation`. **One rename**: `func_8010FD68` is `Stg_player_in_front_box` (`tools/rename.py func`, the nine st05 declarations moved with it; source: behaviour, it tells whether the player stands inside a box centred about `ahead` position units in front of the object along its heading, with half-width `margin`; the object's kind does not matter to the name). Its parameters are `obj`, `ahead` (the second argument; the `<< 4` only adapts the fixed-point scale of `func_80030058`, which the comment now says) and `margin`; its locals `offset` (the VECTOR), `offset_x` / `offset_z` (the two halfwords read from it), `dx`, `dz`, `lim`. The other five keep their names: what the stage objects are in the game is not known. Proposal only: `func_8010D5FC` ~ `Stg_obj_step_table` (it dispatches through `D_801310F4`).

### The m7-sweep63 conversions (r1, 2026-10-22): names kept

See [historical naming note 14](../naming-log/main-80040000.md#historical-naming-note-14) in the naming log.

### The m7-sweep64 conversions (r1, 2026-10-22): names kept

See [historical naming note 15](../naming-log/main-80040000.md#historical-naming-note-15) in the naming log.

### The m7-swfix13 conversions (r1, 2026-10-22): names kept

See [historical naming note 16](../naming-log/main-80040000.md#historical-naming-note-16) in the naming log.

### The m7-swfix14 conversions (r1, 2026-10-22): names kept

See [historical naming note 17](../naming-log/main-80040000.md#historical-naming-note-17) in the naming log.

T9zy (m7-card-t9zy): `st03:func_8010263C` (MATCHING, 1,920 B) has a header comment and the local names `actor` (the one pointer local the original reloads per record: one local for all records, a local per record gets `v1` where the original has `a2`) and `look` (the target vector it hands to `Camera_move_start`: four words since the r3 review P1, the fourth set by `PS1_RESIDUE`); it keeps its `func_` name (the title controller's second scene handler; no honest name yet). `st03:func_8011006C` (MATCHING, 188 B, the stage object's per-frame step through the table `D_801171F0`) has its header comment and the parameter `obj`; `func_8011027C` (an empty table entry) is now `void (StgRec *)` for the table.

T9zy (m7-card-t9zy, r3 review P3): `main:Camera_move_start` (was `func_80039FFC`; MATCHING, 320 B, starts a camera move: the target vector, distance, goal yaw and pitch word into the camera block D_800A3958, the yaw taking the short way round) has a header comment and the parameters `target`, `dist`, `yaw`, `pitch`. Its source form is the camera block as `CAMW`/`CAMB` offsets, which keeps each store a separate lui (the per-symbol array form got the address hoisted). The name rests on behaviour (table below), renamed with `tools/rename.py` (the four steps; the functest file `src/pc/functest/func_80039FFC.c` is now `Camera_move_start.c`).

T9zy (m7-card-t9zy): `main:func_8002F884` (MATCHING, 164 B, the pool handler `func_8002F420` passes a record and an offset to) has a header comment (it adds the 2D offset `v` to the record's halfword pairs at +0x14/+0x18 and +0x2C/+0x30 and, shifted to 16.16, to the words at +0x1C/+0x24 and +0x34/+0x3C) and keeps the parameters `rec` and `v`; it keeps its `func_` name (no attested name, the record type is not yet known).

See [historical naming note 18](../naming-log/main-80040000.md#historical-naming-note-18) in the naming log.

T9zy (m7-card-t9zy, r3 review P3): `main:Camera_start_player` (was `func_80039E50`, MATCHING since retry36d, `6468cc0b7`, with the functest `src/pc/functest/Camera_start_player.c`) has a header comment (the camera's start on the player) and the locals `cur` (the camera's current yaw, masked to 0xFFF) and `yaw` (the goal yaw: the player's turn plus half a turn). Retry36d matched it using the typed `CameraWork` record.


### The m7-sweep65 conversions (r1, 2026-10-22): names kept

See [historical naming note 19](../naming-log/main-80040000.md#historical-naming-note-19) in the naming log.

### The m7-sweep66 conversions (r3, 2026-10-22): names kept, locals renamed

See [historical naming note 20](../naming-log/main-80040000.md#historical-naming-note-20) in the naming log.

Locals and parameters (no table row needed): the animation start `a` -> `obj` (the stage object, the `StgRec *` of the dispatch type, viewed as `StgAnim`), `c` -> `cur` (the current script entry, read for its duration), `d` -> `first` (the script's first entry, read for its frame index); in the four set-ups `off` -> `rect_off` (the byte offset 8 * entry into the rectangle table, reused for the entry's word once the corners are read: a matching form, said in a comment on the declaration). `x`, `y`, `w`, `h`, `entry`, `rec`, `extra`, `rect`, `pl` were role names already.

Globals and fields: none renamed. `D_800C1B61` (the title entry), `D_800B55FE`, `D_800C1B88/89/8A`, `D_800C356D` and `D_800989FC` have users in many functions that are not read (the title controller, the sound and the pad code) and keep their names; the function comments say what each holds as far as read. The `StgAnim` fields are renamed in the r4 follow-up (a separate `[sym]` commit, rows below): `f03` -> `script_id`, `fC` -> `entry_ticks`, `fD` -> `ticks_shown`, `f14` -> `prev_image`, `f18` -> `cur_image`, `f1C` -> `script`, `f20` -> `entry`; `f00` and `f08` keep their offset names (`f08` is the state byte of the object record, not read as an animation field).

### The m7-swfix15 conversions (naming pass in m7-swfix16, 2026-10-23): six proposed names taken

Twelve overlay functions converted from FUNCTIONAL to MATCHING by m7-swfix15 had their header comments (written when they became FUNCTIONAL, the codegen notes updated at the conversion). Six of them carried a **proposed** name that waited for the match; they are renamed now with `tools/rename.py` (the four steps of "Renaming a symbol": the symbols files, the C, `include/support.h` / `include/ovl/st05obj.h`, the functests `git mv`ed and their harness names in `functest.h`, `main.c`, `wraps.c`, `wraps.h` and `tools/pc/configure_pc.py`'s overlay-doubles list; `make check` byte-identical, `make pc-check` and the functests pass):


The other six **keep their `func_` names**, because the code shows the steps but not which object or screen each belongs to: st05 `func_80118DE0` (the per-step driver of a stage object: the kind handler of `D_801318F4`, then its animation, collision and effect steps; which objects use the table is not read), st01 `func_8010049C` and st05 `func_80103B10` (state handlers of a title controller: the first waits for the player's record and the CD and hands over to the main loop, the second runs the Continue path; neither screen was identified), st05 `func_801008F4` (the draw-parameter set-up of the entry `D_800C1B61` selects, the twin of st07 `func_801000B0` and st1e `func_8010011C`: its name and locals come with the `Stg_entry_setup` family rename of mml-coder2's sweep67, so this pass leaves it as it is), st05 `func_8010301C` (a step of the intro sequence that walks the player by setting the pad word `D_800C0F96`) and support `func_801D81B0` (one step of the SUPPORT screen's state block, assumed to be entry 0 of `D_801DC174`; the assumption is not checked, so no name).

Locals and parameters (no type or order change; `make check` byte-identical): `func_80118DE0` `h` -> `obj`, `s` -> `sub` (the sub-block at +0x328), `r` -> `hit` (the collision flags `func_8004B414` returns), `a1` -> `anim` (the animation index +0xAC), `sp` -> `scratch` (the scratchpad halfwords at 0x128), `t` -> `val` (one local for three values, the halfword put at scratchpad 0x12C, the height and the ninth argument of `func_800341BC`: the match needs it shared); `func_8010049C` and `func_80103B10` `c` -> `ctl` (the `TitleCtl`); `Support_roll_change_weapon` and `Support_roll_enhance_weapon` `w` -> `scroll` (the pointer to the scroll word `D_801DC270`). The rest were already role names (`rec`, `pl`, `scene`, `step`, `sub`, `yaw`, `pitch`, `ang`, `moved`, `pad`, `price`, `off`, `entry`, `col`, `position`, `sel`, `cmd_b`). No global or field got a name: the tables and words these functions read (`D_801318F4`, `D_80131398`, `D_80138024`, `D_800C0F96`, `D_801DC270`, `D_801DC298`) have other users this pass did not read.

### The m7-sweep67 conversions (r1, 2026-10-23): family names taken, locals kept
Six functions converted by m7-sweep67 got their header comments and readable locals at conversion (`rect_off`, `x y w h`, `entry`, `rec`, `pl`, `first`, `script`, `ticks`, `color` and the stage object `obj`), and the three families they belong to were named in their own `[sym]` commits (rows above): `Stg_anim_start` (the st0b copy joined: eleven MATCHING copies), `Stg_anim_palette_step` (eight MATCHING copies; the palette step of `st17:func_801144B4` was the same code as `st0b:func_80116444`, and the asm of all 16 copies in 16 overlays is identical under masking) and `Stg_entry_setup` (21 MATCHING copies of the entry set-up; this reverses the sweep66 r3 decision to leave them unnamed: the reason given there, that the screen the entry stands for is not read, still holds and is stated in the row, but the behaviour of the skeleton is read and the family rule names same-behaviour copies together). `st1d:func_80111300` (a stage object's per-frame step: free on script 0xFF, else a colour by the player's heading) keeps its `func_` name: no honest name for what the object is. Globals (`D_800C1B61`, `D_800B55FE`, `D_800C1B62`, `D_8010AABB`, `D_8010AAA2`, `D_8010C47E`, `D_800B5321`) keep their names: many unread users. No struct field was named.

### The m7-sweep68 conversions of the farm's HIT0s (r1, 2026-10-23): three names, three functions
`st0b:func_80114FB4`, `st13:func_80107D40` and `st13:func_8010DA34` (the three score-0 candidates of the first farm run) became MATCHING in their own commits (`st13:func_80107D40` is FUNCTIONAL since m7-sweep68 r2: it keeps its `func_` name, `Stg_area_dispatch` is proposed) and were named in the `[sym]` commits that follow: `Stg_effect_fade_step`, `Stg_state_tint_step` (rows above). Their locals have role names (`fx`, `ticks level grey`; `area`; `obj ramp hold tint`); the forms the permuter needed stay and carry their measured alternatives in comments. Globals and fields keep their names: `f15E`, `f387`, `f0C`, `f09` are used by many functions that are not read.

### T9zz (m7-card-t9zz)

See [historical naming note 21](../naming-log/main-80040000.md#historical-naming-note-21) in the naming log.


At the merge into master (2026-10-23) `st0c:func_80100C18` kept m7-sweep67's conversion (`Stg_entry_setup`, the family's form); T9zz's duplicate conversion of it was dropped.

### The m7-swfix16 conversions (r1, 2026-10-23): two names, two proposed, eight kept

Twelve functions converted from FUNCTIONAL to MATCHING by m7-swfix16 (eight overlay functions, four in main) have header comments (written when they became FUNCTIONAL, the codegen notes updated at the conversion; `func_80051B40` got one at the conversion). Two main functions are **renamed** with `tools/rename.py` (the symbols file, the C, the functests with their file names, the harness names in `functest.h`, `main.c`, `wraps.c`, `wraps.h` and `tools/pc/configure_pc.py`):


Two more get a **proposed** name and keep `func_` for now, because a rename reaches code this task does not own: `tools/rename.py --dry-run` lists the files.


The eight overlay functions **keep their `func_` names**, because the code shows the steps but not which stage object or screen each belongs to: st00 `func_80111718` (a kind switch that marks an object's flag bytes), st00 `func_80116ED4` (an effect spawner, every fourth call), st00 `func_8010038C` (a stage's start: the rectangle of `STAGE_RECT_TABLE` into the scratchpad and the player's set-up), st00 `func_801010C4` (a title-controller step), st00 `func_80102FC0` and st00 `func_80106B10` (state handlers of stage objects), st05 `func_80122C54` (a state handler of an st05 object) and st05 `func_8011DA0C` (the damage step of the object `func_8011AFA0` steps).

Locals and parameters (no type or order change; `make check` byte-identical): `func_80111718` `b` -> `bytes`, `w` -> `words` (the byte and word views of the record); `func_80116ED4` `a` -> `src` (the spawning object), `e` -> `fx` (the new effect); `func_8010038C` `o` -> `rect` (the rectangle's offset in the table, then its word); `func_801010C4` `c` -> `ctl` (the `TitleCtl`, as in st01's and st05's title-controller steps); `func_80102FC0` `arg0` -> `obj`, `s` -> `grp` (the group at +0x328), `h` -> `desc_val` (byte +0xC of the descriptor row, stored at group +0x34), in the function and its `MOVE_GROUND` macro; `func_8002D22C` `arg0` -> `model`, `arg1` -> `index`. The other functions already had role names (`obj`, `sub`, `pl`, `grp`, `next`, `sum`, `dmg`, `slot`, `key`, `rec_no`, `damage`, `hp_word`, `left`). `func_8011DA0C`'s file-local views are `StgDmgRows`, `StgHitRow` and `StgDmgSub` (with `HIT_DAMAGE_MASK`).

### The m7-sweep69 conversions (2026-10-23)
Each function converted by m7-sweep69 has its header comment and role names for its locals from the conversion commit; the rename follows in a `[sym]` commit of its own (rows below). Globals and fields keep their names (many unread users).


### The T9zz3 conversion (m7-card-t9zz3 r1, 2026-10-23): name kept

`st02:func_80101CC0` (MATCHING) has a header comment and role names (`hdl` -> `scn`, the scene record whose step byte the switch reads). **It is not renamed**: it is the stage-2 copy of the stage-start scene step handler (the same shape as `st0c:func_801019A8` and `st0b:func_80118D40`, which kept their names for the reason in their row: the stage's table handlers and the stage's fixed camera values are not read), and the stage's own data (`D_8010A5E0..D_8010A5F4`, `D_801074B4`, `D_801074BC`) is a set of mode bytes and camera tables whose meaning the code does not show. The globals it shares with the siblings keep `D_`; `D_80098A72` is the flag the three share (read, never written here).


### The m7-swfix17 conversions (r1, 2026-10-23): seven names, two proposed, two kept

Twelve functions became MATCHING in m7-swfix17: main's ten `[]`-extern FUNCTIONALs, LOGO's `func_800110EC` (was INCLUDE_ASM) and, as item 3, the renamed pair `Model_table_entry` / `Model_table_entry_set` (see the m7-swfix16 table above). All have header comments. The ten got theirs when they became FUNCTIONAL; the codegen notes were updated at the conversion, and `func_800397E8`, `func_8003697C`, `func_80033EBC`, `func_80015428` and `func_8003A480` got new ones. Seven are **renamed** with `tools/rename.py`, which updates the symbols file, the C, and the functests with their file names and harness names:


Two more get a **proposed** name and keep `func_`: `tools/rename.py` reaches `src/ovl/st03/`, which this task may touch only for item 3's site, and about forty files of other overlays.


Two **keep their `func_` names**, because the code shows the steps but not which screen each serves: `func_800135DC` and `func_80015428` (the scene-start object and its sub-state machine: the kinds they dispatch to are known, the screen is not).

Locals and parameters (no type or order change; `make check` byte-identical): `Camera_yaw_limit` `arg0` -> `yaw`, `arg1` -> `margin`, `arg2` -> `step`, `a` -> `want` (the masked yaw), `c` -> `cam` (the masked camera yaw), `v` -> `out` (the candidate result), `t` -> `want_low` (`want - 0x1000`), with `down`, `up` and `limit` kept; `Camera_yaw_distance` `arg0` -> `yaw`, `a` -> `want`, `c` -> `cam`; `Title_menu_step` `arg0` -> `obj`, `v` -> `opt` (the signed option byte `Game_work+0x5B`), `a0` -> `sound` (the id handed to the sound request `func_8001A008`); `func_800135DC` `arg0` -> `obj`; `func_80015428` `arg0` -> `obj`, `p` -> `rec` (the pool record `func_80031418` hands out); `Logo_strip_get` takes `strip` and `header`, as the caller's locals are named. The header comments of `Camera_yaw_limit` and `Camera_yaw_distance` were rewritten to use the new names. The renamed byte-view lines of `Title_menu_step`, `func_800135DC` (21) and `func_80015428` (16) got `/* PS1-layout */` tags (extentlint sees a renamed line as a new one).

`st17 func_80118BB4` (the farm's near-miss, m7-farmhits3; MATCHING) got its comment and readable names: `arg0` -> `player` (a `PL_WORK *`, so the two stores are `f168`/`f169`; the two callers cast `D_800B51B0`), `vp` -> `voice` (the `StgVoicePair` view at `D_80122B78`: two script addresses, the entry now and before, the position), `c` -> `next` (the entry after the position). **Not renamed**: what the two scripts drive (the callers `func_80118340`/`func_801184CC` set them through `func_80118B44`/`func_80118B7C`; nothing reads the player's bytes 0x168/0x169 here). The first script's position stays the separate global `D_80122B82` (the original reads it through its own symbol, not through the struct; the plain struct read does not match).

`st0b func_8010C264` (the farm's near-miss, m7-farmhits3; MATCHING) got its comment and typed parameters: `arg0` -> `obj` (`StgRec *`), `arg1` -> `sub` (`StgChase *`, the group at +0x308 whose flags are at +0x14; the typedef moved above the function, the caller `func_8010C1EC` casts), `yaw` is the heading offset of each of the two spawned effects (-0x100, +0x100). **Not renamed**: the object is unknown (its caller `func_8010C1EC` is a handler of the table `D_8011B410` and the other continuation `func_8010C3B0` is asm). The farm's candidate wrapped the cases in `do { } while (0)`: that imitated a strength-reduced induction variable; with the offset written `i * 0x200 - 0x100` in the loop the plain switch matches.

`st0b func_80114360` (the farm's near-miss, m7-farmhits3; MATCHING) got its comment and readable names: `arg0` -> `fx` (`StgFx`), `sp0` / `sp8` -> `lut_a` / `lut_b` (the 3-byte tables `D_801002AC` / `D_801002B0` copied to the stack and indexed by `fx->f0C` in variant 3). **Not renamed**: it sets up an effect record of unknown kind (variants 0..4 of `f3`, handler index `f08` for the table `D_8011BCBC` that `func_80114324` dispatches). The farm's candidate stored `f14` first and held the colour switch in a local; the plain order (the `f14` store after the others, the switch on the read) matches, and only the `f3` re-read and the `f14` order need comments.


### The T9zz4 conversions (m7-card-t9zz4 r1, 2026-10-23)

`st05:func_80119EE8` and `func_8011A094` (both MATCHING) are entries 1 and 2 of the stage object's phase table `D_80131900` (entry 0 is `func_80119E3C`, entry 3 `func_8011A194`; `func_80119188` indexes it with the object's phase byte +9). The names say only that and nothing about what the object is (the code shows a flag-driven countdown and a facing test, not which enemy or prop), so the family stays small and honest: **`Stg_obj_phase1_step`** and **`Stg_obj_phase2_step`**; the other two entries keep their `func_` names (not converted in this task; a later pass can join them as `Stg_obj_phase0_step` / `Stg_obj_phase3_step`). Locals and parameters: `arg0`/`arg1` -> `rec` and `s` (the record and the flag halfword of the sub-block, as in the table's other handlers), `temp_s2` -> `r` (the work block's result), `pl` the player record.



### The m7-lane4a conversions (r1, 2026-10-23): one name, two proposed, five kept

Eight main functions went from `INCLUDE_ASM` to MATCHING (`camera.c`: three; `model_tables.c`: five), each with a header comment.


Kept `func_`: `func_8002F998` (adds a 2D offset to a pool record: which pool is not known), `func_8002D4B8` (the 0x20-byte twin of `func_8002D464`, whose own name is not settled), `func_8002DD68` and `func_8002DD1C` (byte-aligned row copies: a name would only restate the copy), `func_8002D2DC` (the packed-table lookup beside `func_8002D22C`, which is mml-coder5's).

### The m7-lane4b conversions (r1, 2026-10-23): names kept

Eight functions converted to C by m7-lane4b got their comments and readable parameters and locals ("The naming pass" above). **None is renamed**: each is either a helper whose subsystem the code does not settle
or has overlay callers that `tools/rename.py` would have to move together with their declarations, and the one-line behaviour is in each comment.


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


Six get a **proposed** name and keep `func_`, because `tools/rename.py --dry-run` reaches `src/ovl/` callers this task may not edit:


Fields and locals (no type or order change; `make check` byte-identical): `StepWork` (`src/main/stage_sounds.c`, Game_work's view there)
`b50` -> `mode` (the mode byte `Stage_main_step` tests against 5, 6 and 0xF), `s62` -> `frames` (counted up once per `Stage_main_step`), and
the new fields `sound_bank` (+0x68) and `sound_entry` (+0x6A) of the conversion; `func_80042238` and `func_80048E6C` `arg0` -> `rec`. The other
locals already read as what they hold (`dist`/`start`, `i`/`j`/`node`, `dx`/`dy`/`w`/`h`/`cx`/`cy`/`ox`/`oy`, `stage`/`entry`/`id`/`snd`/`last`/`mode`,
`grp`/`g`/`s`/`n`/`bits`/`base`, `slot`/`bits`).

### The m7-swfix19 conversions (r1, 2026-10-23): four names

Main functions that became MATCHING in m7-swfix19 (the codegen notes are at each definition and in each commit). Four are **renamed** with
`tools/rename.py` (symbols file, C, functest file and harness names, docs mentions; no overlay caller); `make check` stays byte-identical.


`func_8001FB24` keeps its name. It sets entries 5–8 of the attract-demo sound list for stage 0x07 to 0x67 or 0x66 according to Game_work +0x52.
The neighbouring helpers `func_8001FA94` and `func_8001FB54` write the per-stage lists for City Hall (0x06) and Uptown (0x08). Each list starts with its bank ID and follows with entry sound IDs. These helpers remain proposals because of the stage and object callback dispatch types. [m7-mainname4 r1](../naming-log/main-80080000.md#m7-mainname4-r1)
`func_8001326C` (MATCHING later in the task) keeps its name too: a handler of the state table `D_80080894` that `func_800131FC` runs; which
state it is has not been traced. Its parameter `arg0` -> `state` (the task's state byte, stepped at the end).
Locals: `Fade_task` `c` -> `fade`, `Moji_cmd_A4_wait_frames` `arg0` -> `slot` (as its siblings); `Load_screen_task`'s new local is `steps`.

### The m7-swfix20 conversions (r1, 2026-10-23)

Main functions that became MATCHING in m7-swfix20 (the codegen notes are at each definition and in each commit).


Locals: `func_80013420` `r` -> `obj` (the title object `D_80098AA8`, as `Title_menu_step`'s parameter). `Player_hit_react` `v` -> `quad` (the quadrant byte +0x71), `p` -> `src` (the hit's position block +0x190), `t` -> `count` (the counter +0x73), `r` -> `jitter`, `h` -> `life`. `Actor_draw_pools_10C` `f` -> `flag` (the slot's flag byte); the function keeps `func_`: what its two pools of 0x10C-byte slots (`D_800BFB20`, `D_8009CF88`) hold is not known, and its matched sibling `Actor_draw_pool_48` (one pool of 0x48-byte slots) has no name either. `Weapon_refill_normal_row_one` `arg0` -> `rec`, Player_work as `PL_WORK *pl`; it keeps `func_` for the reason its sibling `Weapon_charge_selected_special` does (the player slot's halfword at +0x4FA it stores is not settled). `func_80044C94` (parameter `fx`, no locals) keeps `func_`: it is state 0 (the set-up) of an effect record whose dispatcher `func_80044C58` and four other states are unnamed, and what the effect is has not been seen. `Contact_probe_floor` `t` -> `tgt` (the target record), the unused fifth parameter `mode` -> `flip` (the name its caller's comment gives it). `Load_screen_quads_init`: the counters are `set` and `i` (the C was written with them in the MATCHING commit).
Locals: `func_80013420` `r` -> `obj` (the title object `D_80098AA8`, as `Title_menu_step`'s parameter). `Player_hit_react` `v` -> `quad` (the quadrant byte +0x71), `p` -> `src` (the hit's position block +0x190), `t` -> `count` (the counter +0x73), `r` -> `jitter`, `h` -> `life`. `Actor_draw_pools_10C` `f` -> `flag` (the slot's flag byte); the function keeps `func_`: what its two pools of 0x10C-byte slots (`D_800BFB20`, `D_8009CF88`) hold is not known, and its matched sibling `Actor_draw_pool_48` (one pool of 0x48-byte slots) has no name either. `Weapon_refill_normal_row_one` `arg0` -> `rec`, Player_work as `PL_WORK *pl`; it keeps `func_` for the reason its sibling `Weapon_charge_selected_special` does (the player slot's halfword at +0x4FA it stores is not settled). `StgFx_init_sprite` (parameter `fx`, no locals) keeps `func_`: it is state 0 (the set-up) of an effect record whose dispatcher `func_80044C58` and four other states are unnamed, and what the effect is has not been seen. `Contact_probe_floor` `t` -> `tgt` (the target record), the unused fifth parameter `mode` -> `flip` (the name its caller's comment gives it). `Load_screen_quads_init`: the counters are `set` and `i` (the C was written with them in the MATCHING commit).

### m7-lane4c r1 (2026-10-23): names kept
Eleven main functions converted (twelve until r2 returned func_80057A24 to asm) to MATCHING by m7-lane4c r1 got their comments and readable locals and parameters in the conversion commits; **none is renamed**. The Moji script handlers (`Moji_cmd_B9_request_text_if_choice`, `Moji_cmd_BB_request_text_if_var`, `Moji_cmd_C2_branch_on_counts`, `Moji_draw_C5_write_count_fee`) have no certain opcode numbers or Capcom names in the sources read for this pass (`Moji_cmd_99_text_request` and `Moji_draw_C1_call` name only their neighbours); `func_8005D9EC` is a one-line refill of the player's life whose caller (a Moji command) is unread; `func_80031324`, `func_8003FDA8`, `func_80048E18`, `func_8004AE88` work on records whose kind is unknown (an owner/destination pair, an actor record, a map-cell table, a spawn speed), so any `Subsys_verb_noun` would be a guess; `func_80064BB4` and `func_80064FF0` are card helpers beside `Card_probe` whose use is not traced (the comments say what they return). Globals and fields keep their names.


### Main's big FUNCTIONAL functions (m7-lane6big1, 2026-10-23)



### m7-lane4e r1 (2026-10-24): names kept
Three main functions converted to MATCHING (`func_8001E068`, `func_8001E20C`, `Weapon_step_sustained_special`) got their comments and readable locals in the conversion commits; **none is renamed**. The first two are the per-slot dispatch of the actors in the mask `D_800988E8` (class tables in the scratchpad), the third the actor-record step with the animation select; the subsystem is not settled and no Capcom name is attested, so `Subsys_verb_noun` would be a guess. Globals and fields keep their names.

### m7-lane4f r1 (2026-10-24): names kept
Three main functions converted to MATCHING (`func_80013E0C`, `func_8006854C`, `func_80068DAC`) got their comments and readable locals in the conversion commits; **none is renamed**: the three are step handlers and a bit-field helper of record layouts only partly known (`StateRec`/`StateSub` fields are still offsets), so a name would claim more than the code shows.

### m7-sweep76 naming pass (done in m7-sweep78 r1, 2026-10-24; the review's P2)
The seven MATCHING functions of m7-sweep76 (stage 18's stops) got their comments and readable names. Two are renamed (the four steps of "Renaming a symbol": the symbols line, the C files of the unit, `make check`
and `make expected`, `make pc-check`; no PC harness refers to either), five keep their address names.


Kept as `func_`: `st12 0x80102E44` (the idle choice of a roaming enemy: what the states and the three tables hold is not decoded; same function as st05 `func_8010E73C`), `0x80104518`, `0x80105218`, `0x80105690` (per-frame
steps of three object kinds of the overlay: the callers are the object table's, and the state handler tables are undecoded) and `0x801057F4` (the set-up of one of them: tables not decoded). The comment of each says what it does
and why it keeps its address.
Locals and parameters: `func_80102E44` `arg0` -> `enemy`, `t` -> `box`, `s` -> `action`, `st` -> `next`; `func_80104518` `h` -> `obj`, local `arg0` -> `rec`; `func_80105218` and `func_80105690` (master's whole versions after the merge with master: `obj`, `tail`; my comment on the first); `func_801057F4` `arg0` -> `rec`, `temp_v1` -> `size`. `Contact_move_target`'s parameters and locals already had their names (`obj`, `target`, `tgt`, `cur`, `sav`).

### The m7-swfix21 conversions (r1, 2026-10-24): two names, four kept


### The m7-swfix22 conversions (r1, 2026-10-24)


### st09 `func_80107334` (m7-sweep79, 2026-10-24): name kept
MATCHING since m7-sweep78. Locals named for their roles (`actor`, `group` = the group at +0x328, `slot`, `child`, `extra` / `extra_rec` = the fifth, table-filled record at group + 0x4C, `kind_row`, `hit_points`); the comment above it was already written. The function keeps its name: it is the set-up half of an actor whose kind the code does not show (the per-frame steps above it were not decoded either), and an honest one-line behaviour needs that. Fields and tables keep their offset names for the same reason.


### st1d `func_8010B988` (m7-sweep79, 2026-10-24): name kept
MATCHING (the stage 29 stop of the sweep79 walks). Comment written, locals named (`actor`, `group` = the group at +0x348, `tmr` = the state timer record at +0x1D8 (`StgTmr`, taken up front like `group`, as func_8010BAEC and func_8010C070 do), `hit_points`). The name stays: it is the set-up half of an actor of stage 29 whose kind the code does not show.


### main `func_8003354C` (m7-sweep79, 2026-10-24): name kept
MATCHING (the stage 29 walks' second stop). Comment written (the 14 byte triples at +0x388 are, by the reading of `Actor_joint_pose_build`, the per-axis scale factors / 32 of the root matrix and the joints of a flag-0x40 record; the function resets them to 0x20 and sets the flag), locals named. The name stays (its sibling `func_80033500`, the +0x540 form, is not named either; which actor classes use which is not traced). Its six overlay callers now pass the record.


### The m7-swfix23 conversions (r1, 2026-10-24)


Kept (m7-swfix23, MATCHING; comments and readable locals already there, no honest name yet): `Map_draw_visible_models`, `func_8003D6DC`,
`func_8003C2D8`, `Player_step_input`, `func_80048A40`, `func_80065AA8`, `func_8001F3C8`, `func_800179FC`, `Stage_set_cardon_forest_sound_ids` (a per-stage table setter, as its
`func_8003C2D8`, `Player_step_input`, `func_80048A40`, `func_80065AA8`, `func_8001F3C8`, `func_800179FC`, `func_8001F828` (a per-stage table setter, as its
unnamed siblings `func_8001FA94` / `func_8001FBC4`).


### The m7-swfix24 conversions (r1, 2026-10-24)


### The m7-swfix25 conversions (r1, 2026-10-24)


### The m7-swfix27 conversions (r1, 2026-10-25)


### The m7-swfix26 conversions (r1, 2026-10-24)


### m7-farmhits10 r1 (2026-10-25): name kept
`main 0x8006888C` (`func_8006888C`, converted to MATCHING by hand from the autodecomp draft) got its comment and the typed record parameter; **not renamed**: it is a four-instruction guard (state word 0xA calls the stage-18 pool-slot maker), and the code does not say what state 0xA is, so any name would be a guess. The PC hook it needed is `st18_pool_slot_make` (`include/pc_hooks.h`), named after what `func_80101D94` does.

### m7-stops9 r1 (2026-10-24): names proposed for two FUNCTIONAL stage 9 set-ups
`st09:func_80105870` (ground_attacker.c) and `st09:func_801088B0` (kind_actors.c) are FUNCTIONAL with their functests; each got its comment and readable names (`actor`, `hit_points`). Neither is renamed (FUNCTIONAL: its `INCLUDE_ASM` side and the functest key on the name): the names below are proposed for when they match. Both are set-ups of a stage 9 actor (record `StgRec`) of the same shape as `func_80107334`: the sub-record at +0x348 and the hit points from byte +8 of the per-kind record `D_80098844[byte +2]`; which actors they set up, and what the sub-record's fields stand for, is not decoded, so the proposal names the role only.


### m7-stops9 r1 (2026-10-24): names proposed for three more FUNCTIONAL stops of the stage 9 re-walk
`st09:func_80116C14`, `main:func_80031E60` and `main:func_80031F84` are FUNCTIONAL with their functests; each has its comment (above the `#ifdef NON_MATCHING`) and readable names. None is renamed (FUNCTIONAL); the proposals below are for when they match.


### st14 `func_801011D4` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.


### st12 `func_80105DA0` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.


### st1a `func_80116874` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.


### st1a `func_8010E6A8` (m7-sweep82, 2026-10-24): name kept
MATCHING (sweep82). Comment written; the name stays.


### m7-families11 (lane 3, 2026-10-25): five families, names kept
Five families of identical asm became MATCHING C (st03/st05 620 B, st00/st09 628 B, st03/st05 664 B, st00/st09 656 B, st00/st09 764 B). Each source function got a comment for
humans, the parameter `arg0` became `obj`, and the copies a line naming their source. None is renamed: each is a per-frame step or set-up of a stage object whose kind
the code does not decode, so no honest name exists (the rule of "The naming pass").


### m7-lane6big10 r1 (2026-10-25): locals named, names kept
`func_80038894` (FUNCTIONAL, improved, a new functest) got readable locals: the ten scratch words the asm keeps in registers are now `ang`, `goal`,
`other`, `step`, `gap`, `wrap`, `total`, `fade`, `rest` and `speed`, with a comment at the declaration on what each holds in which state (they are
reused across the states, as the asm's registers are; the declaration order is unchanged and the score stays 2,200). **It is not renamed**: it is
the scene camera's step, but its caller and the camera block `D_800A3958` are not named either, and a name for the step alone would be a guess
next to `Camera_yaw_limit` / `Camera_yaw_distance`; a later camera pass can name the three with the block. `func_8003AD14` (FUNCTIONAL, improved)
keeps its name and its readable locals (`tbl`, `stage`, `grp`, `bits`, `base`, the counters `i` / `j` / `k`); the stage's 2-bit choice table it
reads has no name, so it keeps `func_8003AD14`. Globals and fields keep their names.

### The placed model drawer (m7-lane6big11 r1, 2026-10-25)

### m7-farmhits13 r1 (2026-10-25): st1d, names kept

### The sweep86 conversions (m7-sweep86 r1, 2026-10-25): names kept
About 69 overlay functions converted to C by m7-sweep86 (st00, st0e, st11, st13, st15 to st1e) got a block comment and readable parameters and locals (`obj`, `rec`, `fx`, `pos`, `idx`, `mode`; "The naming pass" above). **None is renamed**: each is a per-frame step, state handler or spawn helper of a stage object reached through a handler table whose owner is not read yet, so the one-line behaviour is only as far as each comment says. Their tables and globals keep `D_`; fields keep their offset names. The three Sonnet subagents that wrote the comments did not build; `make check` proves the bytes.


### The sweep87 conversions (m7-sweep87 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep87 (st00 TitleCtl handlers and state steps, st05 `func_80125124`, st1a `func_8010C484`, `func_80113E04`, `func_801231A0` and the `quad_actors_shutters.c` partner/sub-record family) got a block comment and readable parameters and locals (`obj`, `fx`, `partner`, `sub`, `pos`). **None is renamed**: each is a per-frame step or init of a stage object reached through a handler table or a caller not yet read, so the comments say only what the body shows. Tables and globals keep `D_`.


### The jointed model drawers (m7-lane6big12 r1, 2026-10-25)

### m7-farmhits14 r1 (2026-10-25): st04, names kept

### m7-farmhits14 r1 (2026-10-25): st19, names kept

### m7-farmhits14 r1 (2026-10-25): st1c, names kept

### m7-farmhits14 r1 (2026-10-25): st0a, names kept

### m7-farmhits14 r1 (2026-10-25): st00, names kept

### m7-farmhits14 r1 (2026-10-25): st05, names kept


### m7-farmhits14 r1 (2026-10-25): st09, names kept


### The map cell cull (m7-lane6big15 r1, 2026-10-25)

### The sweep88 conversions (m7-sweep88 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep88 (the st15/st18/st1e init handlers `func_80100FF0`, `func_80101644`, `func_8010227C`, `func_80102A88`, the st1e trigger handlers `func_80102134`, `func_80102940`, st0e `func_80100BAC`, st0c `func_801008FC`, the queued-object runners st04 `func_80101F58` and st09 `func_80100BF0`) got a block comment and readable parameters and locals (`rec`, `entry`, `scene_rec`). **None is renamed**: each is a state handler or runner reached through a handler table whose owner is not read yet.


### The families13 conversions (m7-families13 r1, 2026-10-25): names kept
`st0b 0x80112004` and its copy `st0d 0x80104444` (956 B, identical asm) got their comment and readable parameters (`rec` the stage record, `aim` the aim sub-record at +0xCC, `entry` / `first` the table entries). **Neither is renamed**: each steps an aim record (the countdown, the next table entry, the move of the record and the player by the entry's position, the hit-word damage taken from the health) but the code does not show what object owns the record or what the table `D_8011BB48` (st0b) / `D_8010DB90` (st0d) holds beyond its 12-byte rows, so any `Subsys_verb_noun` would be a guess. The damage mask is `HIT_DAMAGE_MASK` (the same name and meaning as st05's, acknowledged in `config/pc_lint_acknowledged.yaml`). Fields keep their offset names.


### The sweep89 conversions (m7-sweep89 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep89 (support `func_801DBD78`, st1e `func_801019C0`, st1a `func_801031C8` and `func_801022DC`, st1d `func_80101F08`, st0d `func_80102B14`, st19 `func_801039B8`) got a block comment and readable parameters and locals (`rec`, `target`, `cam_obj`, `init`, `row`). **None is renamed**: each is a state handler or helper reached through a handler table (or called from handlers) whose owner is not read yet.


### The sweep90 conversions (m7-sweep90 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep90 (st0c `func_80100A40`, st1a `func_80118560`, st0a `func_8010FBD0` and `func_8010F0F4`, st17 `func_80106760` and `func_80108A28`, st00 `func_8010E500`) got a block comment and readable parameters and locals (`self`, `target`, `rec`, `block`, `timer`, `spark`, `new_anim`, `cam_x`, `cursor`). **None is renamed**: each is a state handler, step or helper reached through a handler table or queue whose owner object is not read yet.


### The sweep91 conversions (m7-sweep91 r1, 2026-10-25): names kept
The overlay functions converted by m7-sweep91 (st00 `func_8010DE68`, `func_8010E20C`, `func_8010EBA8`, `func_8010EEA4`, `func_8010EF7C`, `func_80118AE0`, `func_80118FB8`: one-line dispatchers of a handler table indexed by the record's state byte (+0x0A) or f08 (+0x08); st1a `func_80123F24`: an object step) got a block comment and a readable parameter (`obj`, `h`). **None is renamed**: each is a handler or step reached through a table whose owner object is not read yet.


### The sweep92 conversions (m7-sweep92 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep92 (st00 `func_8010148C`: a title-controller step that puts the sprite object in mode 4; `func_8010E248`, `func_8010EA34`: object state steps that start an animation; `func_8010EC54`: the per-frame step that publishes the record's position to the camera words, an `ObjCall` table entry; st1e `func_801003A0`: a scene-script step that parks the sprite object at a fixed position) got a block comment and readable parameters (`c`, `obj`, `h`/`rec`, `ctl`). **None is renamed**: each is a handler or step reached through a table or a script whose owner object is not read yet.


### The sweep93 conversions (m7-sweep93 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep93 (st1e `func_801007B8`: a scene-script step that clears the flag 2 of three objects and spawns eleven effect records; st06 `func_80107F24`: a state step of the player record with saved-position set-up; st14 `func_80100580`: a scene-script handler with a 0xFF "done" state; st06 `func_8010EE38` / `func_8011335C`: twin state handlers of a scripted actor that turn it toward the player; st16 `func_80100F68`: a seven-state ramp machine on a halfword at +0xE) got a comment for humans and readable parameters (`ctl`, `player`, `actor`, `obj`); the names stay `func_` (what the objects are is not read yet).


### The m7-ovlbig1 r1 conversions (lane 3, 2026-10-25): names kept
`st06 0x801197D0` (the seven-slot group step), `st1a 0x80104EC8` (the start-up state machine of an st1a record) and `st05 0x8011DFD4` (the per-frame step of an object that plays the animation table `D_80131A70`) got their comment and readable locals (`rec` the record, `slot` / `link` / `linked` / `back` / `peer` the slot records and link words, `row` / `ticks` the table row and frame counter, `pl` the player block, `at` the effect position). **None is renamed**: the owner object of each is unknown.


### The sweep94 conversions (m7-sweep94 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep94 (st1e `func_80100A90`: a scene-script step that clears the flag 2 of nine objects and puts three of them into modes 3, 1 and 2, with `TitleCtl` f4C/f50 named; st03 `func_80101B70`: a scene-flag timer step that advances a two-bit state held in the flags 0x23A/0x23B and hands the matching record rows to `func_8001EB98`) got a comment for humans and readable locals and parameters (`ctl`, `obj`, `last`, `flag_hi`, `sel`, `cnt`); the names stay `func_` (what the objects are is not read yet).


### The sweep95 conversions (m7-sweep95 r1, 2026-10-26): names kept
The overlay functions converted by m7-sweep95 (st13 `func_80106248`: a vertical slide step of a stage object that moves the halfword y at +0x3A by the signed step f0E and ends by a frame count (stages 0xE, 0x14, 0x13) or by reaching the limit f2C; st14 `func_80111FF4`: the start-up step of an effect record that builds its rotation matrix from the heading, moves it 25 units along the heading and saves the position) got a comment for humans and readable locals and parameters (`obj`, `dist`, `new_y`, `rec`, `matrix`); the names stay `func_` (what the objects are is not read yet).



### m7-farmhits17 (2026-10-26): names kept

See [historical naming note 22](../naming-log/main-80040000.md#historical-naming-note-22) in the naming log.

### The names4 stage-object families (m7-names4 r1, 2026-10-27): names kept
Three families of three handlers each, two identical copies in each of 18 overlays (st03-st06, st08, st0a-st0d, st0f-st13, st19, st1a-st1c; 36 functions per family, MATCHING). They are the sub-states of a stage object's "turn to face the player" routine, selected through a per-overlay handler table by the sub-record counter `sub.cnt`. The second copy of each pair sits 0x3E8 bytes after the first and belongs to another table; which objects they drive was not seen, and the two copies in an overlay cannot share one name, so the names stay `func_` and the comment above each function says what is known. **Named in m7-stgname3 r1** (see "m7-stgname3 r1: stage families named"): the copies are entries of the state tables of near-actor modes 4 and 5, so each takes its table's name (`Stg_near_mode4_face_begin` / `_track` / `_end`, `Stg_near_mode5_face_begin` / `_track` / `_end`). Parameter `arg0` -> `obj`; locals (`sub`, `pl`, `delta`) were already named.

The historical names4 wrapper, dispatcher and countdown notes are in
[naming-log.md](../naming-log/main-80010000.md#archived-names4-wrapper-and-dispatcher-notes).

### The farmhits22 conversion (m7-farmhits22 r1, 2026-10-27): name kept
`support 0x801DB800` became C (MATCHING) and got its comment (the naming pass, "The naming pass" above). **It is not renamed**: the effect of its step-0 calls (`func_80017C30(0x17)`, `func_8001D854(0x10)`) and of `func_80016D64` / `func_80019C20` is not read, so a `Subsys_verb_noun` would be a guess. Its step byte `D_801DC20B` and the table `D_801DC138` keep their names (shared with the other Roll-menu steps).


Three more functions became MATCHING (`ba7aaf632`, typed `StgPosUV` for the size bytes at +0x96/+0x97) and got their comments and readable locals: `shl_05 0x800D8D60` (locals `x`, `y`, `z`, `fx`), `shl_05 0x800D8FEC` and `shl_06 0x800D8E44` (parameters kept). **None is renamed**: what the thrown object is (the stage overlays' shared record family) is not shown by these functions.


`shl_0d 0x800D8988` stays FUNCTIONAL (its MATCHING promotion `dce787774` was reverted in r2: the typed byte-pair sub-record reaches one distinct field, so the D7 ruling is not met). It got its comment and the locals `level`, `new_level`; the byte identity at `423a9d9c3` remains the only equivalence proof (no functest).


### m7-nearmiss1 (2026-10-26)
`func_80030058` became MATCHING (halfword offset parameters, the swfix20 lead). Named from its behaviour: it builds the identity, turns it about Y by the heading (`RotMatrixY`), applies it to the offset (`side`, `up`, `-forward`, each shifted from a halfword to 16.4) and stores the four-word vector; its callers (`func_8002FEA4`, the player and actor movement steps) name the arguments forward, up and side.



### m7-mainasm2 (2026-10-27)
`func_8005331C` (second-position sibling of `func_80053158`) became MATCHING (`func_8001AA8C`, the SEQ twin of `Sound_command_start_sep`, went back to asm in r2: no device-free form). Function names kept (the siblings are still `func_`; a pair is renamed together once the family is named). Locals only: `func_8005331C` has `pos` (the copy of the fixed-point position at +0x428), `o_pos`, `o_pivot` (o's vectors at +0x1C and +0x34), `turn_back` (the negated angles at +0x5C) and `turn` (the angles at +0x54).


### m7-lane6gap1 (2026-10-27)
`func_800364B0` and `Chase_step_toward_object` became MATCHING once their vectors were declared with their real size (`s32 [3]`). Both got their comments and the
locals `step`, `dir`, `target`, `delta` (and `state`, the parameter `check_arg` in `func_800364B0`). The two vectors `D_80097D0C` / `D_80097D18` keep `D_`:
the collision probe `func_80049C54` takes them for its cell list, but what they select is not read.

`Nearobj_pick_nearest` became MATCHING (the `&&` / `else if` tail, byte masks). Its locals got the names `actor`, `count`, `nearest`, `nearest_d2`, `byte1`
(the actor's byte +1, which picks the mask and the object bits), `obj_word`, `dist2`, `at`, `here`; the function keeps `func_`: what the near objects
are in the game and what the mask bytes select is not known.
`func_80033A28` became MATCHING (the original's unrolled unpack: three passes of nine words, then the 25th vector, then the root's sign
extension through an `SVECTOR` pointer). Its locals got the names `sets` (the table of frame tables), `frames`, `packed` (the frame copy at
scratchpad 0x180), `out` (the vectors at scratchpad 0x120), `root`, `pass`.


`func_8004E304` became MATCHING (the head's four reads through one scratchpad base pointer `sp`, which gives the asm's order). Its parameter
`arg1` became `type` (the part type the box-test table passes; not read) and the result local `sides`.

`func_8003C88C` became MATCHING (the position copies as `SVECTOR` / `VECTOR` struct assignments, the byte pair at +9 tested as one masked word).
Its locals got the names `result` (the collision result, then func_8004B414's flags), `hurt_state` (the signed byte +0x110), `blink` (the
countdown +0x111, whose bit 1 toggles the draw flag) and `mode_bits` (bits 6 and 7 of +0x174).

`func_800371A0` became MATCHING (the 0x28-byte record copies through a byte-aligned struct, which gives the asm's run-time alignment test).
Its parameter `p` became `env` (the 0x28-byte environment record: far colour, fog start, the scratchpad byte); `src` stays.


`Actor_try_weapon_request` became MATCHING (the 12-byte row struct for D_80089A88 and an s16 request local). Its locals `s4`, `s3` and `s1` became
`kind_a`, `kind_b` (the first bytes of the rows that +0x170 / +0x171 pick) and `held` (the halfword +0x11C, as in `func_80041044`); the
parameter `arg1` became `request`.


### The farmhits24 conversions (m7-farmhits24 r1, 2026-10-27): names kept
Six overlay functions became MATCHING and got their comment, role names for locals and parameters, and (for `func_801189B4`) an `s32` return type. All names are kept: the comments say what each function does to its record, but what the records are in the game (effect, event, object kind) was not seen, so a name would claim more than the code shows.



### m7-farmhits25 (2026-10-27)
`st0c 0x8010B064` became MATCHING (farm permuter hit: plain `Tri3` locals, `(char)` on the `f24` store; r1fix: the store orders of cases 1 and 2 are now plain groupings that match, no scheduling comment). Its comment already said what it does; the two table copies got role names.


### The title backdrop (m7-lane6cut1 r1, 2026-10-27)
`func_80013FB8` became MATCHING in its own `-G0` file (D1 amendment 2026-10-27, fourteenth). Its comment and locals (`p`, `g`, `db`,
`bigOt`) came with the cut; the function got a name.


`func_80025874` (m7-mainuntried2) got its comment and readable parameter (`block`, the model block) and local comments ("The naming pass" above). **Not renamed**: it is the tile-map sibling of `func_80023E1C` (a ModelFn that walks a block's 8-byte entries through `func_80025900`), but what the entries draw on screen was not seen. `i` is the head word first and then the counter, as in the sibling (the reuse is what gives the asm's register order).

### m7-statefam1 (2026-10-28)
Four cursor-menu steps (FUNCTIONAL in r1; three MATCHING since the -G0 cut and r2, `Dbg_menu_step_headgear` FUNCTIONAL again since r3: its only matching forms use a constant-in-a-local device) in `debug_menu_items.c`; their purpose was unconfirmed at the time of the conversion. Types in `include/dbgmenu.h` (`DbgMenuRec`, `DbgMenuSub`) and `include/cornerrec.h` (`CornerRec`, shared with `func_800425FC`).


### m7-mainretry2 (2026-10-28)

### m7-maineleventh1 (2026-10-28)

### m7-maintenth1 (2026-10-28)

### The two-quad overlay (m7-cut80014394 r1, 2026-10-28)
`func_80014394` became MATCHING in the -G0 file `title_menu_draw.c` (D1 amendment 2026-10-28, sixteenth). Its locals (`prim_ptr`, `p`, `db`) came
with the cut; its comment now says where it is called from.


### m7-mainthirteenth1 (2026-10-28)

### m7-mainninth2, m7-mainseventh1 (2026-10-28)

### m7-maintwentyfirst1 (2026-10-28)

### m7-mainfourteenth1 (2026-10-28)

### m7-maintwentieth1 (2026-10-28)


### m7-cut80012988 r1 (2026-10-28)

### m7-d1lane1-r1 (2026-10-28)

### m7-stageasm4 r1 (2026-10-28): st19, names kept

### m7-stageasm1-r1 (2026-10-28)

### m7-stageasm16-r1 (2026-10-29)

`st05:func_8011061C` and `func_8011070C` (both MATCHING since m7-stageasm21): the two counter-driven mode handlers of `D_80131344` take `(obj, scene, group)` like their siblings (the object, the scene record, the counter group at +0x348); `func_8011061C`'s `arg0..arg2` became these, with `ang` for the halfword f08 and `c` for the count. Names of the functions themselves are kept: the roles are read off the field offsets only.

### Main model helpers (m7-mainbig3, 2026-10-29)

FUNCTIONAL proposals; symbols stay unchanged. No global or field was renamed:
these helpers use scratchpad state and existing typed views. Local names describe
face/UV words, depth/clip results, grid corners and primitive links.


### The m7-mainbig2 conversions (lane 6)


### m7-stageasm7-r1 (2026-10-29)

### m7-stageasm29-r1

### The m7-mainbig4 conversions (lane 5)













### m7-stageasm21-r2 naming pass


### st1a flash (m7-swfixst1b r1)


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


### m7-stageasm28 (2026-10-30)

### st13 `func_80110E1C` (m7-stageasm32): name kept
FUNCTIONAL. The short comment and locals describe the state, record and player; the actor's precise role is not established.


### m7-stageasm34: actor initialiser family










### m7-stageasm27-r2 naming pass





## Per-task naming notes

The per-task sections (one per task or review round: the names a task gave, kept or proposed, with their evidence) live in
**`docs/naming-log.md`** (split off 2026-11-03: this file had reached the 512 KiB hygiene limit). Add new per-task sections there;
add rows of the table above here.




### m7-solsw136 r1


### m7-retry16e r2



### m7-gtevz1


### Actor reach box (m7-nearmain1 r1)


### m7-stgfn1 r1: stage FUNCTIONAL functions named
The naming pass on the stage overlays' FUNCTIONAL functions still called `func_` (largest first, families first): 104 functions, 62 names, 61,228 B of asm. Per-task notes: [naming-log](../naming-log/st14.md#m7-stgfn1-r1).


### m7-stgfn2 r1: stage FUNCTIONAL functions named
The naming pass on the stage overlays' remaining FUNCTIONAL functions still called `func_` (largest first, families first), and stgfn1's section skips once free. Per-task notes: [naming-log](../naming-log/st13.md#m7-stgfn2-r1).

### m7-stgpair1 r1: stage families of 2 or 3 copies named

### m7-stgpair3 r1: stage families of 2 or 3 copies named
### m7-mainname10 r1 continued


### m7-stgpair2 r1: stage families of 2 or 3 copies named

### m7-stgname10 r1: stage families of 4 or more copies named (the hopping +0x328 actor)

### m7-stgpair4 r1: stage families of 2 or 3 copies named


### m7-stgpair5 r1: stage families of 2 or 3 copies named


### m7-stgpair6 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

Ruling 21 (user 2026-11-22): `tools/namepreflight.py` reads two historical claim rows as covering `src/ovl/` (`match` m7-headers1 and `swfix` m7-swfix), so these stay proposals until the ruling is lifted. The rows' own scope is narrower: m7-headers1 claimed only the `src/ovl/*/text.c` renames that its new header names forced (`docs/claims.md:166`), and m7-swfix claimed `src/ovl/**` except `st00/` and `st05/` (`docs/claims.md:225`); the parser's broad reading is kept here as the conservative one, so every row stays a proposal (m7-stgpair6fix r1, review #2). Sizes are one copy; the asm of each family is identical (`tools/families.py`).


stgfn2 leftovers kept (m7-stgpair6fix r1, review #1): st13 and st14 `func_8010D9F8` (60 B each) keep their address names. Neither is a function: each is the cut-off tail of a different parent (st13 `Stg_chase_player_timed`, `src/ovl/st13/objects_and_actors.c:4811`; st14 `St14_spawn_crossing_fx`, `src/ovl/st14/boss_and_lake_group.c:623`), code that runs on the parent's s0/s1 and pops its frame. Their only callers are 16 stale copies of st0e code aimed at st0e's `Stg_fx_spawn_radial_burst` at the same address; a name of their own would describe neither the tail nor what the callers meant, and one shared name would join two unrelated fragments.
### m7-stgname11 r1: stage families of 4 or more copies named

### m7-stgname12 r1: proposals for stage families of 4 or more copies (ruling 21: no file free)

Ruling 21 (user 2026-11-22) lets a naming pass rename only in files that no other lane has ever claimed. On BASE `bd99d662bf` namepreflight's claim matcher (`row_patterns`/`covers`) finds other-lane rows in `docs/claims.md` (master and the lane branches farmhits, lane4, swfix, lane3, decomp) for every one of the 178 `src/ovl/st*/*.c` files. That is matcher coverage, which ruling 21 applies as it stands; several rows' own text is narrower than the matcher's reading: match m7-headers1 (line 166) and m7-headers2 (line 168) name `src/ovl/*/text.c`, swfix m7-swfix (line 225) excepts `st00/` and `st05/`, and lane4 m7-lane4a (line 279) is main's functions and excludes `src/ovl/`; the matcher expands each of them to every stage file (correction from the stgname12 review, carried in m7-stgname13 r1). So every family below is a proposal only: no code, comment, declaration or symbol changed. Each family is all MATCHING, with every copy still `func_` and no earlier row (`tools/families.py --min-copies 4`, family numbers of that run).


### m7-stgname13 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

Ruling 21 (user 2026-11-22) still holds: on BASE `1affb78557` namepreflight's claim matcher (`row_patterns`/`covers`, the coverage the stgname12 section above describes) finds other-lane rows for every one of the 178 `src/ovl/st*/*.c` files (this side and master, farmhits, lane4, swfix, lane3, decomp; own-lane rows not counted). The lowest bins of that run were 6 files with 39 rows, 18 with 40 and 14 with 41; the other 140 files had more (a partial distribution; correction from the stgname13 review, carried in m7-stgname14 r1, whose re-run over the same seven claim files, rows deduplicated by their text, gave 44 to 111 rows per file; that run cited BASE as `b3b27b9739`, a short hash that does not resolve (the BASE was `b3b27b973390de955b8ca968caee60fe521343f8`), and did not record its companion revisions. m7-stgname14fix r1 (review m7-stgname14 r1 #3) re-ran it over BASE `b3b27b973390`, its master parent `60b1daeee9e7` and the companion tips farmhits `1c797f6771b5`, lane4 `a288d76e6fd9`, swfix `c0743896080f`, lane3 `0126ed799618` and decomp `0cdc8b5e348f`: every one of the 178 files is covered, by 45 to 112 rows). So every family below is a proposal only: no code, comment, declaration or symbol changed. Each family is all MATCHING with every copy still `func_`, has one copy per unit (one exception: family 332 has two st17 copies, its row says which) and had no earlier proposal row (`tools/families.py --min-copies 4`, family numbers of that run). Lane3's m7-stgpair6 proposals for the same spark class (`Stg_spark_groups_step_six`, `Stg_spark_groups_step`; 2-3 copies, lane3 branch) set the naming pattern of the first group. Negative Y is up (`docs/playthrough/1-forest-cardon.md`); every "rise" below rests on a falling Y.

### m7-stgsingle24 r1: st10-st1f single-function proposals (ruling 21)


### m7-stgpair7 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

Ruling 21 (user 2026-11-22) holds: `tools/namepreflight.py` finds another lane's claim row on every one of the 178 stage source files at BASE `65c1cb42cb` (among them `swfix` m7-swfix3 and `6` m7-lane6big1, which it reads as covering all of `src/ovl/`), so no file qualifies for a rename and every row below is a proposal. The rows' own scope may be narrower (see the m7-stgpair6 r1 note above); the parser's reading is kept as the conservative one. Sizes are one copy; the asm of each family is identical (`tools/families.py --min-copies 2`). The leaper cluster names one object (st09 `D_8011E314` / `D_8011E32C`, copies in st0e and st13); its tiny sub-state dispatchers (`func_80116374`, `func_8011674C`, `func_80116928`) and the hit test `func_80116104` are not in this list.


### m7-stgpair8 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

Ruling 21 (user 2026-11-22) holds: `tools/namepreflight.py`'s own matcher (`claim_rows`, `row_patterns`, `covers`) finds another lane's claim row on every one of the 178 stage source files at BASE `3c6e5d3787` (534 hits for `6` m7-lane6big1, 356 for `swfix` m7-swfix4, 178 each for `swfix` m7-swfix/2/3/5 and `match` m7-headers1/2), so no file qualifies for a rename and every row below is a proposal. Sizes are one copy; each family's asm is identical (`tools/families.py --min-copies 2`). None of the 44 addresses has a pending change on lane6, farmhits, lane4, swfix, decomp or lane1 (`git diff master...HEAD` there; lane4 only names three of them in other rows' text).


### m7-stgpair9 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

Ruling 21 (user 2026-11-22) holds: `tools/namepreflight.py`'s own matcher (`claim_rows`, `row_patterns`, `covers`) finds another lane's claim row on every one of the 178 stage source files at BASE `7cd94d88e4` (534 hits for `6` m7-lane6big1, 356 for `4`, 178 each for `match` m7-headers1/2 and the `swfix` swarm rows), so no file qualifies for a rename and every row below is a proposal. Sizes are one copy; each family groups copies that `tools/families.py --min-copies 2` hashes equal under its relocation mask (opcodes with every relocation-sensitive field masked: jal targets, `%hi`/`%lo` symbol fields, jump-table labels); that proves the same instructions and control flow with the same symbol shape, not identical linked bytes, which differ between the copies in 21 of the 24 families (m7-stgpair9 review P3 #1, corrected m7-stgpair10 r1); the sibling rows say "same family": 24 families, 54 functions, 7,824 B one copy each (17,688 B in all), the largest 2- and 3-copy families no earlier pass named or proposed. None of the 54 addresses has a pending change on lane6, lane4, swfix or decomp (`git diff master...HEAD`); lane6 names st1b `func_80106F04` and farmhits st06's own `func_80107DB0` (a different function from st04's) only in the text of other rows. Names cited as proposed are rows of this or an earlier stgpair section, not applied symbols.


### m7-stgpair10 r1: proposals for stage families of 2 or 3 copies (ruling 21: no code change)

Ruling 21 (user 2026-11-22) still holds: `tools/namepreflight.py`'s matcher (`claim_rows`, `row_patterns`, `covers`) finds another lane's claim row on every one of the 178 stage source files at BASE `b0fc7ad933` (534 hits for `6` m7-lane6big1, 356 for `swfix` m7-swfix4, 178 each for `match` m7-headers1/2 and the `swfix` swarm rows), so no file qualifies for a rename and every row below is a proposal. Each family groups copies that `tools/families.py --min-copies 2` hashes equal under its relocation mask (opcodes with every relocation-sensitive field masked): the same instructions and control flow with the same symbol shape, not identical linked bytes; the sibling rows say "same family". Three families hold a jump table (st00/st1a `func_80102C9C`, st04/st0f `func_8010506C`, st09/st1d `func_801024C0`): the tool hashes only the piece before it, so their whole bodies were compared too (same size and the same mnemonic sequence in `objdump` of the built objects), and their rows give the whole size. Sizes are one copy: 100 families, 242 functions, 12,888 B one copy each (30,684 B in all), 2- and 3-copy families (distinct overlays, all members MATCHING) no earlier pass named or proposed. They do not exhaust that pool: the census at the end of this section (m7-stgpair10fix r1, review P2 #1) lists 43 eligible groups that still lack a row for every member. None of the 242 addresses has a pending change on lane6, farmhits, lane4, swfix or decomp (`git diff master...HEAD`); lane4 mentions st13 `func_80101C94` and st19 `func_80111C6C` only in the text of other rows and comments. Names cited as proposed are rows of this or an earlier section, not applied symbols; "weak" marks a name whose role is inferred.


Census (m7-stgpair10fix r1, review P2 #1; at BASE `4c9f1c91ab`). The pool: every `tools/families.py --min-copies 2` family whose members are all in stage overlays, two or three of them, each in a different overlay, all MATCHING and all still named `func_<address>`: **241 groups**. Each member was looked up by its overlay-qualified address (`stXX 0xADDR`, `stXX:func_ADDR`, `stXX func_ADDR`, ranges `0xA..0xB`) in the address cell of every table row of `docs/naming.md` (names, proposals, kept rows) and of the function rows (kind `func`) of `docs/naming-log.md`; a mention in another row's text (a callee, a sibling) does not count. **198 groups** have a row for every member (the 100 of this section among them). **25 groups** have a row for some members only (an earlier single-copy proposal or kept row whose copies were never listed): 7,588 B one copy each. **18 groups** have no row for any member: 3,376 B one copy each. The 43 are the next pass's pool; no proposal for them here. Sizes are the whole function (`nm -S` of the built overlays, equal across each group's members); for the three jump-table groups `tools/families.py` hashed only the piece before the table, so their whole bodies still need the mnemonic comparison this section's three jump-table rows had. st1a `func_8010808C` has a kept row of the m7-sweep92 section whose address cell names no overlay; it is the only stage function of that address, so it counts as a row.


### m7-stgname14 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

Ruling 21 (user 2026-11-22) still holds: every one of the 178 stage files has other-lane claim rows (44 to 111 in this pass's run on BASE `b3b27b9733`, companion revisions not recorded; 45 to 112 in m7-stgname14fix r1's re-run at the revisions the stgname13 intro above lists), so this pass renames nothing in code. Each row is a proposal for a MATCHING family of four or more copies that no earlier pass named or proposed (or the copies an earlier proposal did not list); copies that share a unit need a suffix per copy when renamed. Left out on purpose: st0d's one-shot area handlers (families 396, 323 and 326: each copy loads its own scene descriptor, so a name is needed per area slot, not per family) and family 147 (the effect pool dispatchers; st00's four copies are already described in prose by the stgname13 rows).


### m7-stgname15 r1: proposals for stage families of 4 or more copies (ruling 21 still in force)

BASE 27d1c16552 (the Step 0 master merge). Claim census at BASE (`tools/namepreflight.py` helpers over HEAD 27d1c165525a, master 90aaf72ea3cf, farmhits 1c797f6771b5, lane4 a288d76e6fd9, swfix c0743896080f, lane3 ac4c3470d208, decomp aa9a57e9f59e; own-lane rows left out): 178 stage files, every one with at least one other-lane claim row (fewest 45, most 112), so under ruling 21 nothing is renamed and every row below is a proposal only (no code change). The carried P3 (`/* PS1-layout */` tag at `src/pc/functest/st09_Stg_actor_face_player_fadeout.c:107`) was already done in 4c008fba88 (extentlint clean). Families come from `tools/families.py --min-copies 4`; families an earlier pass named, kept or proposed (stgname2 to stgname14, the stgsingle, stgpair and mainname rows) are left out. Negative Y is up: no row below rests a name on a vertical direction.


### m7-stgsingle26 r1: more st10-st1f single-function proposals (ruling 21)

Ruling 21 (user 2026-11-22): every C file in `src/ovl/st10`..`st1f` has another lane's claim row (namepreflight's matcher), so these stay proposals: no code change. Candidates are address-named MATCHING/FAKEMATCH functions that no `docs/naming.md` row keys by address (earlier passes skipped every function any naming doc mentioned, also in local-rename rows), not in a `tools/dupes.py --list` group, and with no cross-overlay twin in the built ELFs (opcodes compared with `jal`/`lui` targets and `%lo` offsets masked); copies that differ only in constants stay singles, as before. Removed in m7-stgsingle26fix r1: st13 `func_80104654` (`St13_sprite_fx_init`), whose 656 B extent equals the 11 `Stg_sprite_fx_init` copies under the relocation mask, a family member for lane6.


### m7-stgapply12 r1: naming pass on a single-copy st09 function with no proposal (item 3, 2026-11-23)


### m7-stgapply8 r1 census names (register rows added by m7-stgapply8fix r1)

The census groups m7-stgapply8 r1 proposed and applied in one pass had their rows only in `docs/naming-log.md` (review m7-stgapply8-r1, P2 4). One row per family, every copy listed; two names corrected by m7-stgapply8fix r1 (`Stg_eighth_scale_actor_init`, was `Stg_half_scale_actor_init`; `Stg_init_and_set_tile_node`, was `Stg_setup_record_at_fixed_spawn`). The other proposals of that pass (`Stg_entry_setup_with_ten_spawns`, `Stg_release_spawned_actor_slot`, `Stg_actor_enter_phase1_clip_0F`, `Stg_spawn_list_by_index`, ...) stay in its log section.



### m7-stgapply14 r1: st10-st1f single-copy names with no earlier row


### m7-stgapply18 r1: st10-st1f single-copy names with no earlier proposal


### m7-stgapply20 r1: st10-st1f single-copy renames (proposals applied, and new names)


### m7-stgapply10 r1: stage families of 2 or 3 copies applied as renames (ruling 23, live claims only)

Every copy of a family renamed in one `[sym]` commit, `make check` byte-identical (a row marked proposed was not applied); the log section is in `docs/naming-log.md`.



### m7-stgapply17 r1: single-copy names with no earlier row (item 3, st04 / st0e, 2026-11-23)

Single copy by the full-extent masked hash (`dupes.mask_function` over every function symbol above 16 B) and `tools/dupes.py --list`;
formlint, devicelint and extentlint clean at BASE; no proposal row before this pass.


### m7-stgapply15 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)
Families with no proposal row before this pass (`tools/families.py --min-copies 2`, each checked with the full-extent masked hash against every function symbol above 16 B). Every copy of a family renamed in one `[sym]` commit, `make check` byte-identical; two copies in one unit take one name with a per-copy suffix (the kind, the route slot, or `_a`/`_b` in address order where the data alone tells them apart). A row marked proposed was not applied; the log section is in `docs/naming-log.md`.

### m7-stgnamesw1 r1: st00-st0f single-copy proposals from the Opus naming swarm (opusswarm1, proposals only)

The 158 proposals of the Opus proposal swarm of 2026-11-23 (`opusswarm1`, workers w1-w10, no tree edited), each checked against the code at BASE `8559dd2d7b` (table slot or caller, fields, constants) before it became a row; names are behaviour names, unused at BASE (`grep -rw` over `config/symbols.us.ovl.*.txt`, `include/`, `src/ovl/`, `docs/naming.md`, `docs/naming-log.md`). Sizes are the swarm's; line references are to the files at BASE. 21 proposals only confirmed an existing row (kept as it is), 4 names were already applied at BASE, 3 proposals were dropped in favour of an older row; where a new name beat an older `docs/naming.md` proposal the older row is replaced in place (it says so). Rows naming a family give one name to every copy (copies outside st00-st0f included). The apply rounds (stgapply*) write the source comments and renames.


### m7-stgapply19 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)

Families with no proposal row before this pass (`tools/families.py --min-copies 2`, each checked with the full-extent masked hash against every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`: each family has exactly its listed members). Every copy of a family is renamed in one `[sym]` commit, `make check` byte-identical. Two or three copies in one unit take one name with a per-copy suffix (`_a`/`_b`/`_c` in address order of the referenced copy first, or the caller's message number). In st06 `intro_cue_steps.c` the second copies (0x80105xxx) have no table entry and no call anywhere in st06: they are unused duplicates of the cue handlers of the scene tables `D_801242C4` (scene 2) and `D_80124374` (scene 0xC), whose entries are a header word `0xFFFF<cue><scene>` followed by the handler.


### m7-stgapply25 r1: single-copy st05 names with no earlier row (item 3, 2026-11-23)

Proposed by m7-stgapply25 r1, three of the five applied, under ruling 23 (live claims only). Each is unique by full-extent masked hash, formlint-clean at BASE, and its rename's range is lint-clean. The object behind each record is not identified, so the names say what the code does and nothing about who does it.


### m7-stgapply22 r1: new stage families of 2 or 3 copies, proposed and applied (ruling 23, live claims only)

Families with no proposal row before this pass (`tools/families.py --min-copies 2`, each checked with the full-extent masked hash against every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`: each family has exactly its listed members). Every copy of a family is renamed in one `[sym]` commit, `make check` byte-identical.


### m7-stgapply29 r1: single-copy st00-st0f names with no earlier row (item 3, 2026-11-23)

Proposed and applied by m7-stgapply29 r1 under ruling 23 (live claims only). Each function is unique by full-extent masked hash (`dupes.mask_function` over every ELF function symbol above 16 B) and not in `tools/dupes.py --list`, formlint-clean at BASE, and its rename's range is lint-clean. The objects behind most records are not identified, so the names say what the code does.


### m7-stgapply26 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)

Families with no proposal row before this pass, from the retry7d recheck (the families whose renames reach st0b `effects_and_shots.c` or st04 `gate_tour_actors.c`; m7-stgapply22fix r1 review P3): each checked with the full-extent masked hash against every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf` (each family has exactly its listed members), every copy read. Copies that share an overlay cannot share a name, so the names follow the m7-stgapply4fix r1 / m7-stgname15 r1 area-step scheme: the list number, then the low half of the area table that holds the copy and the slot in it.



### m7-stgprop1 r1: st10-st1e single-copy proposals (docs only, no claim)

Pool: the `func_` functions of st10-st1e that are MATCHING at BASE (no FAKEMATCH marker), in no `tools/families.py` family and with no proposal row, 179 (the first count, 184, also held four FAKEMATCH functions and st18 `80101D94`, already proposed as `Stg_spawn_type_0B`); a full-extent masked hash (`dupes.mask_function` over each `expected/split` symbol extent, every overlay) finds copies for 175 of them, which `families.py` drops (size or piece checks). Rows below: the true singles with an honest name (2). Dropped after review (m7-stgprop1-r1-review, fixed in m7-stgapply27fix r1): five rows outside the single-copy pool (st13 `func_80104654`, a copy of the 12-copy `Stg_sprite_fx_init` family; st19 `func_8010055C`, st1a `func_801006F8`, st1b `func_801007A8`, st1d `func_80100288`, copies of the 10-copy object-table installer family that already has `St0f_install_scratchpad_tables` (proposed) and `St17_install_scratchpad_tables`: left to a family round, which also reconciles those names and the stgname5 row's "st13's slot 0 differs"); four rows whose function is FAKEMATCH at BASE (st14 `func_8010EFF8`, st19 `func_80110630`, st19 `func_80113460`, st1d `func_80101DFC`), so not in this pool; the st19 `func_80113460` name also read `D_800C4C58` as a stage id, but it is the scene-record frame counter (`func_8001F070` steps it every frame against the script record's duration), so 0x0A and 0x1E are frame counts. The skips are listed in `docs/naming-log.md`, section m7-stgprop1 r1.


### m7-stgapply28 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)

Families with no proposal row before this pass: each found by the full-extent masked hash over every ELF function symbol above 16 B
(`dupes.mask_function`; exactly the listed copies, none in main), every copy read with its callers or table slot, and renamed in one
commit per family.

### m7-stgapply29 r1: single-copy st00-st0f names with no earlier row (item 3, 2026-11-23)

Proposed and applied by m7-stgapply29 r1 under ruling 23 (live claims only). Each function is unique by full-extent masked hash (`dupes.mask_function` over every ELF function symbol above 16 B) and not in `tools/dupes.py --list`, formlint-clean at BASE, and its rename's range is lint-clean. The objects behind most records are not identified, so the names say what the code does.


### m7-extfam1 r1: the family name on the unnamed copies `tools/families.py --extent` finds

Each family has one reviewed name on its named copies; an unnamed `func_` copy with the same masked body over its full extent
(`tools/families.py --extent`, every masked symbol a main symbol equal to the named copy's, or a local symbol of the same family or a
local data/jump-table label) takes that name through `tools/rename.py`'s family form, one `[sym]` commit per family. The copy keeps its
own behaviour comment (its addresses are its own unit's) and gains a line naming the family. [m7-extfam1 r1](../naming-log/st09.md#m7-extfam1-r1)

### m7-stgapply31 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)

Families with no proposal row before this pass, found as in m7-stgapply28 r1 (full-extent masked hash over every ELF function symbol
above 16 B, `dupes.mask_function`; exactly the listed copies, none in main); every copy read with its table slot, one commit per family.


### m7-stgapply32 r1: st02 single-copy names with no earlier row (item 3, 2026-11-23)

Proposed and applied by m7-stgapply32 r1 under ruling 23 (live claims only). Each function is unique by full-extent masked hash (`dupes.mask_function` over every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`) and is in no `tools/dupes.py --list` family; formlint, devicelint and extentlint clean for its range at BASE. Sizes from the ELF symbols.


### m7-stgapply34 r1: single-copy st00-st0f names with no earlier row (item 3, 2026-11-23)
Each function is unique under the full-extent masked hash (`dupes.mask_function` over every ELF function symbol above 16 B), lint-clean at BASE (devicelint, extentlint, formlint), and no live claim of another lane covers its files (ruling 23).


### m7-stgapply38 r1: new names for 2- and 3-copy stage families (ruling 23, live claims only)

Families with no proposal row before this pass (`tools/families.py --extent`, every copy read; the same table slot or caller in each overlay). Each rename is lint-clean at BASE `a984fcdc1a` over every function it touches (formlint, devicelint, extentlint).

### m7-stgapply30 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)

New names for the free 4+-copy families of the live-claim census (full-extent hash checked; every copy read with its callers or table slot). The reviewed proposals this pass applied are marked in their own rows above.


### m7-stgapply35 r1: single-copy st00-st0f names with no earlier row (item 3, 2026-11-24)
Each function is unique under the full-extent masked hash (`dupes.mask_function` over every ELF function symbol above 16 B), lint-clean at BASE (formlint, devicelint, extentlint), in a file no live claim of another lane names (ruling 23), and had no `(proposed)` row before this pass.


### m7-stgapply37 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)

New names for free 4+-copy families of the live-claim census (every copy read with its table slot or callers). The reviewed proposals this pass applied are marked in their own rows above.



### m7-stgapply43 r1: new 2-copy family names

New names for 2- and 3-copy stage families with no honest name before (every copy read with its caller); the reviewed proposals this pass applied are marked in their own rows above.

### m7-stgapply40 r1: single-copy st00-st0f names with no earlier row (item 3, 2026-11-24)
Each function is unique under the full-extent masked hash (`tools/families.py --extent`) and `tools/dupes.py --list`, lint-clean at BASE (formlint, devicelint, extentlint), no live row of another lane claims it (ruling 23, function level), and it had no `(proposed)` row before this pass.


### m7-extfam3 r1: same-unit family copies by the suffix rule

The copies of a one-name `tools/families.py --extent` family that share a unit with another copy (the suffix rule under "Rules"):
the lowest-address unnamed copy takes the plain name when the unit lacks it, every further copy `_b`, `_c`, ... in address order.


### m7-stgapply39 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)

Proposed and applied by m7-stgapply39 r1 under ruling 23 (live claims only). Each family has the same masked full-extent hash (`tools/families.py --extent`) in every copy; every copy was read with its callers. Copies that share a unit take `_a`, `_b` by address, as m7-stgapply37 r1 did for st17.


### m7-stgapply42 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)

Applied by m7-stgapply42 r1 under ruling 23 (live claims only), all copies of a family in one commit, lint-clean (formlint, devicelint, extentlint) at BASE 23ca0669a6. Family numbers are `tools/families.py --extent` indexes at that BASE. Copies that share a unit take `_a`, `_b`, ... by address unless a row says otherwise.


### m7-stgapply41 r1: single-copy st00-st0f names with no earlier proposal (item 3, 2026-11-24)
Each function is unique under the full-extent masked hash (`tools/families.py --extent`) and `tools/dupes.py --list`, lint-clean at BASE (formlint, devicelint, extentlint; one formlint NEEDED site got its comment), and no live row of another lane claims its files (ruling 23). Earlier rows for these addresses only kept the `func_` name ("object unknown", comment-only proposals); the tables and sibling names applied since then make the names below honest.


### m7-extfam4 r1: the rest of the `--extent` pool (single-name families, one copy per unit)


### m7-stgapply44 r1: single-copy st00-st0f renames (retried reverts, pool rows, 2026-11-24)
Each function is unique under the full-extent masked hash (`tools/families.py --extent`) and `tools/dupes.py --list`, lint-clean at BASE (formlint, devicelint, extentlint), and no hunk lies in a function a live row of another lane claims (ruling 23, section level). Rows of the m7-stgnamesw1 r1 pool are applied in place above; this section holds the names that had no proposal row.


### m7-stgapply46 r1: single-copy st00-st0f renames (item 3, new names, 2026-11-24)
Each function is unique under the full-extent masked hash (`tools/families.py --extent`) and `tools/dupes.py --list`, lint-clean at BASE (formlint, devicelint, extentlint), and no hunk lies in a function a live row of another lane claims (ruling 23, section level). Each one had a "keeps its name" or "kept" row and no proposal; that row stays as written (history) and is superseded here. `docs/pc-card-t9.md`, `docs/pc-playthrough.md` and `docs/playthrough/1-forest-cardon.md` keep the old names for now (live rows of lane3 m7-stgapply43 r1 / lane6 m7-stgapply42 r1 name those docs).


### m7-stgapply49 r1: single-copy st00-st0f renames (item 3, new names, 2026-11-24)
Each function is unique under the full-extent masked hash (`tools/families.py --extent`) and `tools/dupes.py --list`, lint-clean at BASE (formlint, devicelint, extentlint, in its callers too), and no hunk lies in a function a live row of another lane claims (ruling 23). None had a proposal; a "kept" row, where there is one, stays as written (history).


### m7-stgapply47 r1: new 2- and 3-copy family names

New names for 2- and 3-copy stage families with no row before (`tools/families.py --extent`, every copy read with its caller or table slot); same-unit copies take the suffix rule (the lowest address the plain name, then `_b`, `_c`).


### m7-maincopy1 r1: copies of main functions (the user 2026-11-24 rule, "Rules")


### m7-stgapply51 r1: single-copy st00-st0f renames (item 3 new names and one m7-stgnamesw1 r1 pool row, 2026-11-24)
Each function is unique under the full-extent masked hash (`tools/families.py --extent` and each ELF symbol extent hashed with `dupes.mask_function` against every function above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`) and absent from `tools/dupes.py --list`; lint-clean at BASE (formlint, devicelint, extentlint, in its callers too); no hunk lies in a function a live row of another lane claims (ruling 23). Older "kept" or "retained" rows stay as written (history).


### m7-stgapply48 r1: 4+-copy stage families, proposed and applied (ruling 23, live claims only)


### m7-stgapply50 r1: 2- and 3-copy family names (ruling 23, live claims only)

Proposed rows turned into renames, and new family names, for 2- and 3-copy stage families (`tools/families.py --extent`, every copy read with its table slot); same-unit copies take the suffix rule (the lowest address the plain name, then `_b`).


### m7-stgfamsw1 r1: 4+-copy stage families, smallest first (ruling 23, live claims only)


### m7-stgapply59 r1: 4+-copy stage families applied (ruling 23, live claims only)

Renames of whole stage families of four or more copies (`tools/families.py --min-copies 4 --extent` at BASE 629654aaa4), every copy in one commit, largest first; table slots read from the built ELFs.


### m7-stgapply63 r1: 4+-copy stage families applied, lint repairs first (ruling 23, live claims only)

Renames of whole stage families of four or more copies (`tools/families.py --min-copies 4 --extent` at BASE 04975b9aad), largest first, every copy of a family in one commit; a family with an inherited BASE lint finding first gets a byte-identical plain-C repair in its own commit, with its assembly-model functest passing.


### m7-stgapply64 r1: 4+-copy stage families applied, caller lint repairs first (ruling 23, live claims only)

Renames of whole stage families of four or more copies (`tools/families.py --min-copies 4 --extent`), every copy of a family in one commit; a family whose caller carries an inherited BASE lint finding first gets a byte-identical plain-C repair of that caller in its own commit per unit, with its assembly-model functest passing.


### m7-stgapply54 r1: single-copy st00-st0f renames and proposals (2026-11-24)
Each renamed function is unique under the full-extent masked hash (each ELF symbol extent hashed with `dupes.mask_function` against every function symbol in `build/us/ovl/*.elf` and `build/us/main.elf`: above 16 B, and above 8 B for the 12 B one) and absent from `tools/dupes.py --list`, and lint-clean at BASE (formlint, devicelint, extentlint). The st05 `80107950` row (item 2) is the applied m7-stgapply44 r1 row above. The two `(proposed)` rows below are not applied: each function carries a formlint `PLAIN MATCHES` finding at BASE, which a rename would bring into the range.


### m7-stgapply53 r1: 2- and 3-copy family names (ruling 23, live claims only)

New names for 2- and 3-copy stage families (`tools/families.py --extent`, every copy read with its table slot), lint-clean at BASE 8adb9b7eb6 (devicelint, extentlint, formlint on each copy and caller); same-unit copies by the suffix rule. The task report lists the families left as proposals and why.

### m7-stgapply55 r1: 4+-copy stage families applied (ruling 23, live claims only)

### m7-maincopy2 r1: LOGO copies of SDK functions (the user 2026-11-24 13:45 rule, "Rules")
Each is the same masked asm as the main SDK function (opcodes equal, only relocated operands differ: `lui`/`%lo` halves and branch targets), asm in LOGO's `psyq_text`, so only `config/symbols.us.logo.txt` changes (plus the sentence that named them in `tools/psyq_detect.py` / `docs/psyq.md`).


### m7-stgapply62 r1: 2- and 3-copy family proposals (ruling 23, live claims only; none applicable at BASE 434d8dde85)

The 2- and 3-copy stage pool (`tools/families.py --extent --min-copies 2`, no main or LOGO copy) has no family left that is lint-clean, free of live claims and branch clashes, and has one honest name, so this pass writes proposal rows (every copy read with its table slot or callers). Same-unit copies follow the suffix rule. Each row names the blocker measured at BASE.

### m7-stgapply58 r1: single-copy st00-st0f renames (2026-11-24)
Each renamed function is unique under the full-extent masked hash (`tools/families.py --extent`, and each ELF symbol extent hashed with `dupes.mask_function` against every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`), absent from `tools/dupes.py --list`, and lint-clean at BASE (formlint, devicelint, extentlint) in itself and in its callers.


### m7-stgapply61 r1: single-copy st00-st0f renames (2026-11-24)
Each renamed function is unique under the full-extent masked hash (`tools/families.py --extent --trivial`), absent from `tools/dupes.py --list`, formlint-clean at BASE, and with no extentlint or devicelint finding in itself or its callers at BASE; no live claim of another lane covers its section (ruling 23).


m7-stgapply61fix r1 reverted `st05:func_8011214C` -> `St05_step_attack_mode_reset` (its row was in this table) to a proposal: the review found a `tools/branchclash.py` CONFLICT in `include/ovl/st05obj.h`; the proposal row is in the table above (`st05 0x8011214C`).

### m7-stgapply57 r1: 2- and 3-copy family names (ruling 23, live claims only)

New names and applied proposals for 2- and 3-copy stage families (`tools/families.py --extent`, every copy read with its table slot), lint-clean at BASE c9b5805501 (devicelint, extentlint, formlint on each copy and caller; a trial rename of each family in a scratch worktree with `extentlint.py --range`, `devicelint.py --range` and `branchclash.py` clean); same-unit copies by the suffix rule (lowest address plain, then `_b`). The task report lists the families left as proposals and why.


### m7-stgunblock1 r1: lint-blocked 2- and 3-copy families repaired and applied (ruling 23, live claims only)

The lint-blocked proposals of m7-stgapply62 r1 (its section above; its review approved them, no row faulted), each first repaired in plain C where formlint found a PLAIN MATCHES form (byte-identical, `make check`; an asm-derived functest registered for every changed body, each killing a hand mutant), then renamed, every copy of a family in one commit. Same-unit copies by the suffix rule (lowest address plain, then `_b`). Family 1056 (st19 `0x80113B78` / `0x80114800`) was applied here too and reverted by m7-stgunblock1fix r1 (a branchclash with master); its row above stays proposed.


### m7-maincopy3 r1: overlay copies of main `Scene_run_takeoff_handler` (the user 2026-11-24 10:30 copy rule, "Rules")


### m7-promo3 r1: one more overlay copy of main `Scene_run_takeoff_handler` (item 3; the user 2026-11-24 10:30 copy rule, "Rules")

### m7-stgfamsw2 r1: 4+-copy stage families, smallest first, continued (ruling 23, live claims only)


### m7-stgapply66 r1: 4+-copy stage families applied (ruling 23, live claims only)

Families of four or more copies (`tools/families.py --min-copies 4 --extent`, indexes at BASE b911072dc4), every copy in one commit. Table slots were read from the built ELFs.


### m7-stgapply65 r1: single-copy st00-st0f renames (2026-11-24)
Each renamed function is unique under the full-extent masked hash (`dupes.mask_function` over every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`), absent from `tools/dupes.py --list`, and lint-clean in its range: an inherited formlint or extentlint finding was first repaired by a byte-identical plain-C form in its own commit (with an asm-derived functest where the body changed). No live claim of another lane covers its section (ruling 23).

### m7-promo2 r1: two more overlay copies of main `Scene_run_takeoff_handler` (item 3; the user 2026-11-24 10:30 copy rule, "Rules")

### m7-stgapply68 r1: single-copy st00-st0f renames, new names (2026-11-25)
Functions with no proposal row, named and applied in this pass (item 3 of the brief, largest first). Each is unique under the full-extent masked hash (`dupes.mask_function` over every function symbol above 16 B in `build/us/ovl/*.elf` and `build/us/main.elf`), absent from `tools/dupes.py --list`, MATCHING, and lint-clean in its range (formlint, devicelint, extentlint). No live claim of another lane covers its section (ruling 23).


### m7-stgunblock6 r1: new 2- and 3-copy family names (2026-11-25)
A family with no proposal row (the brief's new-family pool: `tools/families.py --extent --min-copies 2`, 2 or 3 copies, largest first), proposed and applied in one `[sym]` commit with every copy; formlint and devicelint clean on every copy at BASE; ruling 23, live claims only.




## m7-stgapply74fix r1: group 112


## m7-stgapply74fix r1: group 18


## m7-stgapply74fix r1: group 4


## m7-stgapply74fix r1: group 9


## m7-stgapply74fix r1: group 17


## m7-stgapply74fix r1: group 19


## m7-stgapply74fix r1: group 87


## m7-stgapply74fix r1: group 280


## m7-stgapply74fix r1: group 198


## m7-stgapply74fix r1: group 446









### m7-stgapply77 r1: final row-handler copy


### m7-stgapply77 r1: subtype dispatch family

The m7-solsw88 r1 proposal extends to all 36 copies of family 13 (60 bytes each): each calls its own table at byte f03, forwarding its existing arguments. The name identifies the selector, not an inferred actor kind. Suffixes follow address order within each overlay. Existing source comments identify each table.


### m7-stgapply77 r1: remaining f09 phase dispatchers

The m7-stgname3fix r1 family-8 deferral is resolved: all 26 remaining tables now have named entries or a named holding-table head. All 49 family members are named, including the 23 already named before this pass. These 60-byte functions dispatch by f09; names describe the table or its named controller, not an inferred actor identity. The st16 pair preserves its existing m7-solsw90 r1 proposal (13462c02d1). Table entries were read from each linked overlay and their handlers inspected; negative Y is up.





## m7-stgsingle30 r1 new singleton names





## m7-stgfam5plus4 r1: init-or-step object family

All six 64-B full-extent copies (`tools/families.py --extent`, family 264 at BASE) are named in one commit. Behaviour: read f08; at zero call the initializer, otherwise call the update, with no update on the init path. Source: the existing C comments and named callees in the files below (new census names, no earlier proposal). The lowest address takes the plain name; the rest take `_b` through `_f` in address order.


## m7-stgfam5plus5 r1: actor reaction run


## m7-stgfam5plus5 r1: door flag wait


## m7-stgfam5plus5 r1: st0e individual pool-release wrappers


## m7-stgfam5plus5 r1: st05 individual pool-release wrappers


## m7-stgfam5plus5 r1: st1a individual pool-release wrappers


## m7-stgfam5plus5 r1: st00 individual pool-release wrappers


## m7-stgfam5plus5 r1: st03 individual pool-release wrappers


## m7-stgfam5plus5 r1: st06 individual pool-release wrappers


## m7-stgfam5plus5 r1: st09 individually evidenced wrappers


## m7-stgfam5plus5 r1: st0b individually evidenced wrappers


## m7-stgfam5plus5 r1: st14 individually evidenced wrappers


## m7-stgfam5plus5 r1: st13 individually evidenced wrappers


## m7-stgfam5plus5 r1: st19 individually evidenced wrappers


## m7-stgfam5plus5 r1: st1d individually evidenced wrappers


## m7-stgfam5plus5 r1: st07 individually evidenced wrappers


## m7-stgfam5plus5 r1: st08 individually evidenced wrappers


## m7-stgfam5plus5 r1: st0c individually evidenced wrappers


## m7-stgfam5plus5 r1: st1b individually evidenced wrappers


## m7-stgfam5plus5 r1: st04 individually evidenced wrappers


## m7-stgfam5plus5 r1: st0a individually evidenced wrappers


## m7-stgfam5plus5 r1: st10 individually evidenced wrappers


## m7-stgfam5plus5 r1: st12 individually evidenced wrappers


## m7-stgfam5plus5 r1: st11 individually evidenced wrappers


## m7-stgfam5plus5 r1: st02 individually evidenced wrappers


## m7-stgfam5plus5 r1: st16 individually evidenced wrappers


## m7-stgfam5plus5 r1: st18 individually evidenced wrappers


## m7-stgfam5plus5 r1: st0d individually evidenced wrappers


## m7-stgfam5plus5 r1: st17 individually evidenced wrappers


## m7-stgfam5plus5 r1: st1c individually evidenced wrappers


## m7-stgfam5plus5 r1: st1e individually evidenced wrappers


## m7-stgfam5plus5 r1: st05 individually evidenced wrappers


## m7-stgfam5plus5 r1: st06 individually evidenced wrappers


## m7-stgfam5plus5 r1: st0e individually evidenced wrappers


## m7-stgfam5plus5 r1: st1a individually evidenced wrappers

## m7-stgsingle30 r1 new singleton names

## m7-namepass1 r1

Stage dispatchers were named from each linked handler table and its callers. For the 60-byte copies, every instruction agrees after masking the two table-address immediates. The per-overlay naming rows identify the tables and the behaviors that distinguish them. Eleven stand-animation helpers were named after verifying identical linked bytes without masks. Two other copies retain address names after existing caller form findings came into range. They return animation index 1 for kind byte 0x11 and 0 otherwise. The earlier m7-stgname15 proposals already have names at the in-scope linked addresses.

The stage 03 forest actor proposal remains in [st03.md](st03.md#m7-namepass1-r1). Its D7 finding requires a separate ruling or repair.

### m7-namepass3 r1

In st00 the cue selectors and state-table indices distinguish empty handlers with identical code. In main the assignment to scene +0xA4 identifies the door handler table and its single callback.

### m7-namepass15 r1

One name stem per stage-shared data role across st00..st1e. A family is a table whose named slot handlers match in every copy (each
unit's own `St<NN>_defer_record_*_free_*` slot counts as the same slot; withdrawn, see m7-namepass15fix2 r1 below), or data that the same role-specific reader reads in each unit.
The stem is namepass11's (st00..st05) when it names the role, else the one most units use. On a tie it is the `_handlers` form that
namepass11 uses for slot tables (`actor_hop_handlers`, `homing_orb_handlers`, `gunner_mode_handlers`), except `gunner_attack_pickers`,
whose slots each pick an attack. Each copy reads `St<NN>_<stem>` with its own unit number. The unit-descriptive data prefixes
(`Flutter_`, `Museum_`, `Subcity_`, `Ending_`) and the last bare `Stg_` data names gave way to `St<NN>_` on family copies only.
Per-kind subhandler tables (`*_pool_20_kind_NN_subhandlers`) are not a family: the kind id is their role. The per-unit rows cite the
kept stem's source row.

### m7-namepass15fix2 r1

The m7-namepass15 r1 family rule above read each unit's own `St<NN>_defer_record_*_free_*` slot as the same slot. That reading is
withdrawn (orchestrator ruling 2026-12-01 01:4x on review m7-namepass15fix1 r1 P2 #1): copies are compared by their exact ordered
slot handler names, and a slot whose names differ counts as the same handler only with a proof that the functions are byte-identical
modulo relocations. The eight families below each have one such slot. Read from the linked `build/us/ovl/stNN.elf` at the fix
round's BASE `39f8b8d0c5`: in every family each differing-slot function is a 32-byte wrapper and all copies are byte-identical in
full, relocated fields included (each calls the same main-EXE address: the `_3C0_` wrappers `func_80031824`, the `_10C_` wrappers
`func_800318D8`). So each family holds, and the m7-namepass15 renames (`*` = renamed by it) stay. No rename in this round.

| family (slots) | differing slot | per-unit table and that slot's handler | other slots (same in every copy) | bodies |
|---|---|---|---|---|
| `actor_frame_handlers` (3) | [2] | st00 `St00_actor_frame_handlers`: `St00_defer_record_3C0_free_2864`; st09 `St09_actor_frame_handlers`: `St09_defer_record_3C0_free_3A48`; st14* `St14_actor_frame_handlers`: `St14_defer_record_3C0_free_6418`; st1a* `St1a_actor_frame_handlers`: `St1a_defer_record_3C0_free_7930`; st1d* `St1d_actor_frame_handlers`: `St1d_defer_record_3C0_free_5B78` | [0] `Stg_actor_setup`, [1] `Stg_actor_mode_update` | 5 copies, 1 distinct body |
| `gunner_handlers` (3) | [2] | st1a* `St1a_gunner_handlers`: `St1a_defer_record_3C0_free_057C`; st1d* `St1d_gunner_handlers`: `St1d_defer_record_3C0_free_BE74` | [0] `Stg_init_actor_record`, [1] `Stg_gunner_update` | 2 copies, 1 distinct body |
| `hoverer_handlers` (3) | [2] | st03 `St03_hoverer_handlers`: `St03_defer_record_10C_free_2AF8`; st05 `St05_hoverer_handlers`: `St05_defer_record_10C_free_4C8C`; st0e `St0e_hoverer_handlers`: `St0e_defer_record_10C_free_764C`; st14* `St14_hoverer_handlers`: `St14_defer_record_10C_free_1AE0`; st1a* `St1a_hoverer_handlers`: `St1a_defer_record_10C_free_0E50` | [0] `Stg_hoverer_init`, [1] `Stg_hoverer_step` | 5 copies, 1 distinct body |
| `interactive_object_handlers` (5) | [2] | st00 `St00_interactive_object_handlers`: `St00_defer_record_3C0_free_7384`; st09* `St09_interactive_object_handlers`: `St09_defer_record_3C0_free_A9B0`; st0e `St0e_interactive_object_handlers`: `St0e_defer_record_3C0_free_1D00`; st13 `St13_interactive_object_handlers`: `St13_defer_record_3C0_free_C400`; st14* `St14_interactive_object_handlers`: `St14_defer_record_3C0_free_8B04`; st1a* `St1a_interactive_object_handlers`: `St1a_defer_record_3C0_free_D448`; st1d* `St1d_interactive_object_handlers`: `St1d_defer_record_3C0_free_3AAC` | [0] `Stg_interactive_object_talk`, [1] `Stg_interactive_object_countdown`, [3] `Stg_interactive_object_spawn_three`, [4] `Stg_interactive_object_destroy` | 7 copies, 1 distinct body |
| `route_actor_handlers` (4) | [2] | st03 `St03_route_actor_handlers`: `St03_defer_record_10C_free_1050`; st05 `St05_route_actor_handlers`: `St05_defer_record_10C_free_354C`; st06 `St06_route_actor_handlers`: `St06_defer_record_10C_free_F968`; st08 `St08_route_actor_handlers`: `St08_defer_record_10C_free_AD74`; st0c `St0c_route_actor_handlers`: `St0c_defer_record_10C_free_9648`; st12 `St12_route_actor_handlers`: `St12_defer_record_10C_free_6BFC`; st19 `St19_route_actor_handlers`: `St19_defer_record_10C_free_B320`; st1b* `St1b_route_actor_handlers`: `St1b_defer_record_10C_free_A054` | [0] `Stg_route_actor_init`, [1] `Stg_route_actor_step`, [3] `Stg_route_actor_request_stage_change` | 8 copies, 1 distinct body |
| `route_segment_origins` (2) | [0] | st03* `St03_route_segment_origins`: `St03_defer_record_10C_free_1F78`; st05* `St05_route_segment_origins`: `St05_defer_record_10C_free_4474`; st06* `St06_route_segment_origins`: `St06_defer_record_10C_free_0890`; st08* `St08_route_segment_origins`: `St08_defer_record_10C_free_BC9C`; st0c* `St0c_route_segment_origins`: `St0c_defer_record_10C_free_A570`; st12* `St12_route_segment_origins`: `St12_defer_record_10C_free_7B24`; st19* `St19_route_segment_origins`: `St19_defer_record_10C_free_C248`; st1b* `St1b_route_segment_origins`: `St1b_defer_record_10C_free_AF7C` | [1] `Stg_facing_actor_select_request` | 8 copies, 1 distinct body |
| `variant_actor_states` (4) | [2] | st09* `St09_variant_actor_states`: `St09_defer_record_3C0_free_B998`; st14 `St14_variant_actor_states`: `St14_defer_record_3C0_free_9AEC` | [0] `Stg_actor_variant_init`, [1] `Stg_actor_variant_step`, [3] `Stg_actor_variant_wait_player_near` | 2 copies, 1 distinct body |
| `walker_handlers` (8) | [2] | st03 `St03_walker_handlers`: `St03_defer_record_3C0_free_EC34`; st08 `St08_walker_handlers`: `St08_defer_record_3C0_free_88EC`; st10 `St10_walker_handlers`: `St10_defer_record_3C0_free_8C48`; st12 `St12_walker_handlers`: `St12_defer_record_3C0_free_5974`; st13 `St13_walker_handlers`: `St13_defer_record_3C0_free_09F0`; st1b* `St1b_walker_handlers`: `St1b_defer_record_3C0_free_79A0` | [0] `Stg_walker_init`, [1] `Stg_walker_step`, [3] `Stg_walker_wake_when_near`, [4] `Stg_intro_step`, [5] `Stg_walker_enter_step`, [6] `Stg_walker_slide_on_player_heading`, [7] `Stg_walker_appear_at_player` | 6 copies, 1 distinct body |

Variant note: st0e, st13 and st1d's four-slot variant tables have `Stg_actor_variant_release` in slot 2 and stay reverted (m7-namepass15fix1 r1), outside this family.

### m7-fieldname3 r1
`PL_WORK` placeholder fields renamed with `tools/rename.py field` (no textual rename). The button masks are the player's u16 pad-bit sets that the action starters in `src/main/actor_actions.c` test against the held word (+0x11C) and the pressed edge word (+0x11E).
Held (placeholders kept): `PlTail.f4FC`..`f4FF` (the four Buster levels; the m7-namepass16fix1 r1 hold on the stat-to-column mapping stands, only playthrough notes give the order), `f51E`, and every other placeholder whose uses do not fix one meaning (`f06`, `f0F`, `f71`, `fA7`, `fBD`, `fC4`, `f110`, `f111`, `f117`, `f168`..`f16B`, `f173`, `f174`, `f3A8`..`f3AC`, `f3EA`, `f449`, `f44D`, `f44F`, `f474`). Not renamable by the tool (unresolved sites, listed in the m7-fieldname3 r1 report): `f00`, `f09`, `f0A`..`f0E`, `f74`, `f75`, `f170`..`f172`, `f184`, `f448`, `f44E`.
