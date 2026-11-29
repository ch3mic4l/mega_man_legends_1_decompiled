# m7-fnlmain5 r1 — Main FUNCTIONAL audit

At BASE `d40f1be9451090f689d2ed8353d1b50a3918d32d`, the 15 assigned files contain
35 FUNCTIONAL functions (22,496 expected bytes). The inventory uses
`tools/progress.py` and `tools/diff.py FUNC --unit UNIT --nonmatching --context 2`
after `make expected`. The figures show differing lines / score / built:expected
bytes. Instruction offsets are hexadecimal offsets in the target object unless
marked current. All 35 rows retain their FUNCTIONAL tier.

The prior [triage](hard-m7-fnltriage1.md) and [farm sweep 1](hard-m7-mainperm1.md)
and [farm sweep 2](hard-m7-mainperm2.md) provide history. The lane4 fnlmain1
refresh and promotion rulings govern exclusions. The live claim was committed
before the audit. The old `padphase2` claim cited for Boot in fnltriage1 has
closed. The concurrent main batches fnlmain2, fnlmain3 and fnlmain4 cover
disjoint files. The brief excludes `Camera_scene_step` and the unresolved
class D cases `Logo_fade_setup`, `Shl05_initialize_shot` and
`Shl09_update_attachment_matrix`, which are outside the assigned files.

## Linked BASE inventory and root causes

| Function | Unit | BASE | Code generation and disposition |
| --- | --- | --- | --- |
| `Player_step_request` | `main/game_80063BA8` | MATCH / 704:704 | Exact bytes. The matching halfword-step form still uses the request byte as an unchecked index into the 16-byte hold-off table. The PC RAM view preserves machine behavior. P5 / R3 excludes this bound-overrun match. |
| `Actor_action_aim_target` | `main/game_8003BE40` | 1 / 200 / 712:712 | The manual-aim call's slot at `30f4` moves the record into `a0`; cc1 repeats `li a1,2` there. Four branch spellings measured below. The raw actor views would also require review under P4. |
| `Stack_restore_scratchpad` | `main/game_800155A4` | 4 / 400 / 8:24 | The restore at `2058–2064` forms the saved-SP address and loads `sp` with its delay slot. The native no-op generates only the return. M29 covers other named functions and excludes this stack mutation. |
| `func_80031F84` | `main/game_80031618` | 5 / 25 / 308:308 | Five operand differences in the `97c–9fc` block are an `s1`/`s2` exchange for the call inputs. M27 excludes the narrow prototype that coerced their ordering. |
| `Stack_switch_scratchpad` | `main/game_800155A4` | 6 / 600 / 8:32 | The switch at `2034–2048` saves `sp` at `0x80098B44`, waits, then sets `sp` to the top of scratchpad. The native no-op generates only the return. M29 excludes this stack mutation. |
| `Stage_effect_pickup_test` | `main/game_80043F34` | 7 / 35 / 296:296 | The reports at `2ae4`, `2b08` and the subsequent loads show resolved immediates against symbolic relocations. The prior matching form crosses from `Pickup_reach` into the angle table and crosses the amount-table boundaries for signed modes. The 2026-11-01 bound ruling and P5 exclude that form. |
| `func_80031D5C` | `main/game_80031618` | 8 / 105 / 112:112 | The default step is assigned to `v1` at `744`; cc1 makes the wrapped subtraction first and uses `a2` as the result. The target copies the residual in the `bgez` slot at `754`; cc1 saves the incoming limit there. Six source shapes left a miss. |
| `Boot_start_title_task` | `main/game` | 9 / 345 / 52:64 | The three zero stores at `1758–176c` each form an absolute address; cc1 uses three single `gp` stores. Private full-image MATCH under a D1 amendment, detailed below. Ruling required. |
| `Player_start_hit_effect` | `main/game_8003545C` | 17 / 1000 / 432:452 | The two side branches independently load/store z and establish the hit-slot base at `390–3a4` and the other side's join. cc1 cross-jumps the shared tails and saves 20 B. Three source shapes left a miss. The frame-gap local also lacks a sibling proof. |
| `Start_bar_draw` | `main/game_8005ECE0` | 20 / 900 / 548:548 | The packet stores and their values rotate registers around `2d90–2db8`, including the hoisted `0xC` and `0x3E83` texture fields. Changing the field schedule and sharing the column base left misses. |
| `StgFx_spray` | `main/game_80043F34` | 24 / 146 / 764:764 | The target saves odds, row and count in that order at `1db8–1dcc`; cc1 saves count, row and odds. Several reported body differences are relocation/label display. The row-first clamp reduced differing lines with a size penalty, and input copies and threshold scope left the swap. |
| `Actor_aim_turn_step` | `main/game_8003BE40` | 27 / 752 / 184:192 | The target saves the held mask in `s1` and shifts the force/result saves up to `s2/s3` at `6260–62a4`. cc1 folds the exclusive button test with a temporary held mask and a 0x20-byte frame against 0x28. Explicit alternatives left misses. |
| `Start_down_menu_step` | `main/game_8005ECE0` | 28 / 240 / 1252:1256 | The choice byte enters `v1` at `1bf4–1bf8` instead of `v0`; the related store and condition then differ. One missing word also shifts the epilogue and local helper relocations. Folding assignment into the choice initialization left the same figure. |
| `Stage_pickup_spray` | `main/game_80043F34` | 32 / 1320 / 1024:1028 | The low count byte is formed via `v0` then copied to `s7` at `2c04–2c0c`. cc1 masks directly into `s7` and hoists the angle mask and row stride before the zero-count branch at target `2c78`. Making the row index explicit in the lookup increased the delta. |
| `Pool_flush_pending_frees` | `main/game_80031618` | 42 / 1510 / 328:328 | The target snapshots scalar masks at `48c–4b8` before forming the second bank base. cc1 materializes the bank array address first, reusing it for load and clear; the live snapshot registers and `nor` schedule diverge. Equivalent declaration and index spellings left the same figure. |
| `Actor_test_pool_room` | `main/game_800358F0` | 43 / 2410 / 240:244 | The original clears sixteen count bytes with four `gp`-relative word stores at `1b60–1b6c`; cc1 lowers the byte loop to `sb/bgez`. Original flag and class loads use indexed symbol addresses at `1b70–1b94`. Indexed slots reduced score only. A shared count layout and signed-id extent need proof. |
| `StgFx_step_effect` | `main/game_80043F34` | 43 / 1335 / 576:592 | The original dispatch compares against 1 and then uses a signed range test in the delay slot at `2e4–2f8`; cc1 emits a zero-first branch followed by a jump. The calls then share different tails. Descending cases and guards missed. |
| `Nearobj_collide_pairs` | `main/game_8003450C` | 51 / 2893 / 416:416 | The original forms the VSync timestamp address with `lui/ori` at `1c–20`; cc1 uses signed `%lo` with `addiu`. At `fc–114` the target compares the high byte of the two link words with a whole-word XOR and mask before the pair call; cc1 loads the individual bytes and another argument schedule. |
| `Start_pair_digits_draw` | `main/game_8005ECE0` | 53 / 4005 / 248:236 | At target `35a4–35cc` the count is checked before calculating the seven-pixel row offset. cc1 hoists that calculation before the signed check and allocates different masks across the decimal reciprocal multiply. The packet store schedule diverges at `3628–364c`. |
| `Actor_pools_update_distances` | `main/game_800358F0` | 58 / 3075 / 520:552 | The target uses a 0x10 frame and indexed player/pool addresses at `77c–7a0` and `878/908`; cc1 uses an 8-byte frame, advances typed cursors and collapses the flags-or-one test. The per-pool distance-store scheduling diverges. |
| `Start_strip_digits_draw` | `main/game_8005ECE0` | 60 / 3495 / 252:240 | The target keeps the input value in `t2`, a count copy in `t8`, and the decimal reciprocal in `t5` at `3348–3388`. cc1 mutates the input value register and hoists the packet mask, then reorders the tag and texture writes. |
| `func_8002C8CC` | `main/game_8002C794` | 61 / 2137 / 312:324 | The queue count uses `s2`, and target 0x30-byte frame saves one extra register at `138–174`. cc1's alias-preserving array view uses `s1` and materializes the count address early around `1dc–1e4`. The old scalar schedule breaks the actor/count overlap case. |
| `Camera_build_eye` | `main/game_8001DDE4` | 63 / 2503 / 364:368 | The target interleaves fixed-point additions and stores at `7ac–7d8`, where cc1 schedules independent coordinate additions together. It also never initializes the fourth eye slot read by downstream code; P13 excludes reproducing that indeterminate read. |
| `Shadow_queue_actor_unclamped` | `main/game_8002C794` | 64 / 2170 / 304:312 | The count/actor lifetimes are assigned to `s2/s1` at `00–18` with an extra saved register and a 0x30-byte frame. cc1 uses `s1/s0` and a 0x28-byte frame; the post-height-call slot address and count load shift at `64–a0`. The overlap-sensitive load/store sequence must survive any rewrite. |
| `Effect_scale_start` | `main/game_80047318` | 71 / 3948 / 868:848 | The target frame is 0x28 versus 0x30 at `3c–4c`, and the mode byte's load/low-nibble mask at `cc–e0` are scheduled later. Source scratch locals and the case paths keep different values live over the calls. |
| `Effect_scale_step_fade` | `main/game_80047318` | 72 / 3220 / 1064:1064 | The falloff path tests scale against 0x100 and caps the grey value before packing at `534–554`; cc1 starts shifting grey in its range branch's delay slot and reloads the halfword in a different order. Equivalent conditional grey assignments missed. |
| `Screen_curtain_draw` | `main/game_800155A4` | 74 / 3919 / 328:324 | At `18ec–1918` the target keeps the scratchpad address in `s4`, the packet length in `s3` and the code in `s2`. The packet address plus later ordering-table calls leave another saved register live in cc1 and a 0x30 frame against 0x28. |
| `Score_records_init` | `main/game_80064060` | 76 / 3285 / 372:396 | The target sets the destination's +4 subrecord cursor at `3e18–3e34` before setting the source cursor. cc1 starts with the interleaved source pair, then walks an indexed destination. Using the declared record fields still missed. |
| `Math_steer_direction` | `main/actor_anim` | 99 / 3508 / 780:696 | The direction pointer is `s1` in the target and `s2` in cc1 at `1e58–1e8c`. The live operands of the first dot product and the two matrix transforms are allocated differently; the candidate-vector comparison and copy tail have different scheduling. |
| `Stage_fade_step` | `main/game_80043F34` | 115 / 1360 / 1308:1296 | The target keeps the +0x44 control-halfword cursor in `a0` beginning in the switch guard's delay slot at `508`; cc1 keeps it in `a2`. Subsequent shared stores and jump-table destinations shift across the fade states. |
| `Fx_grid_draw` | `main/game_80064060` | 120 / 3188 / 1056:1040 | The target allocates 0x50 bytes and begins packing the tag words in `v1/v0` at `2ac–2c8`. cc1 allocates 0x48 and spills/reloads the effect argument at slot +0x10 during packet setup, changing live packet registers. |
| `Nearobj_pick_screen_centre` | `main/game_8003450C` | 173 / 7271 / 1420:1444 | The target saves `ra` at +0x88 and first calls the projector at `9d0`; cc1 also saves `s8` and initializes `s7` before that call. The typed player walker and explicit best-candidate state change lifetimes across the projection pass. The unused local gap has no sibling proof. |
| `Debug_draw_crash_screen` | `main/game` | 196 / 11892 / 1164:1228 | At `7dc–7f0` the target takes the stack buffer in `a3` and sets an exception-name table cursor +0x40. The C record and string walks carry a separate saved `s0` and use a 0x150 frame against 0x148. |
| `Nearobj_pair_collide` | `main/game_8003450C` | 363 / 22672 / 2360:2060 | The target starts with two live index pointers in `t6/t7` and a 0x38 frame at `1a0–1b8`. cc1 uses an extra third pointer copy and `lwl/lwr` pairs for the initial eight-byte keep copy, with a 0x48 frame. The interpolation and rejection paths then have different live endpoints. |
| `Actor_anim_decode_frames` | `main/actor_anim` | 471 / 45041 / 2000:1996 | The target keeps the record in `s1` and saves through `s7` in a 0xc8 frame at `91c–948`. The C expands bit extraction per field and writes vectors directly into scratchpad, using `t1` for the record and a 0x20 frame. The aggregate field lifetimes and spills dominate the delta. |

## Private C trials

Each trial used the assigned unit's compiler flags and the usual
linked comparison reference. These figures are differing lines / score /
built bytes. No new permuter ran.

| Function | Source trials |
| --- | --- |
| `Actor_action_aim_target` | Explicit auto goto, positive auto guard and conditional selection each 1 / 200 / 712. Reversing the zero gates produced 29 / 800 / 704 and changes which tests are reached first. |
| `func_80031D5C` | Unsigned-wrap arithmetic 8 / 105 / 112. Signed narrow result 11 / 350 / 116, explicit branches 13 / 550 / 116, inverted tests 18 / 975 / 108, ternaries 22 / 1100 / 104 and early returns 23 / 875 / 108. |
| `Player_start_hit_effect` | Slot base before z and a C89 named first component each 17 / 1000 / 432. Selecting the side's record before the stores produced 41 / 3020 / 384. The first named-component attempt failed on a declaration after a statement and was rerun with C89 scope. |
| `Start_bar_draw` | Earlier texture stores 35 / 1060 / 548, shared column base 38 / 695 / 544, paired width test 23 / 1160 / 548. |
| `StgFx_spray` | Row clamp first 9 / 186 / 768, remaining-count loop 73 / 1780 / 748, separate weights 85 / 3356 / 804, local count 26 / 201 / 764, local row and loop-local threshold each 24 / 146 / 764. |
| `Actor_aim_turn_step` | Taking the right mask before held 27 / 752 / 184, named boolean XOR 29 / 1152 / 184, explicit exclusive gates 31 / 2221 / 204, nested gates 35 / 2142 / 208, neutral early return 37 / 1557 / 184. |
| `Start_down_menu_step` | Cached choice as the store result 28 / 240 / 1252. |
| `Stage_pickup_spray` | Inlined type row index 74 / 2566 / 1012 and direct initial count 32 / 1320 / 1024. |
| `Pool_flush_pending_frees` | Separate snapshot declarations and indexed bank lvalues each 42 / 1510 / 328. |
| `Actor_test_pool_room` | Indexed actor slots 43 / 2220 / 240 and explicit descending clear 43 / 2270 / 240. |
| `StgFx_step_effect` | Descending cases 72 / 3279 / 600 and descending guards 72 / 2984 / 604. |
| `Effect_scale_step_fade` | Conditional selection 72 / 3220 / 1064 and cap after candidate grey 74 / 3135 / 1068. |
| `Score_records_init` | Using the declared score fields directly 91 / 3580 / 388. |

The other inventory rows have a linked BASE comparison and an instruction
review. They need the proof or source model described in their row before a
promotion. The already refused forms were screened under their existing rulings.

## Ruling proposal

**D1, per-symbol absolute storage access (64 B).** Consider allowing
`absolute_externs: [D_80098AA8]` as an addition to the existing settings for
`src/main/game.c` to unlock `Boot_start_title_task`. A private build activated
only Boot's C in the normal PS1 translation unit, added a `u32 words[3]` view to
the 12-byte `TaskRec` union, and cleared each word through that declared member.
The normal linker command with just the object path changed produced
`Boot_start_title_task` at `0x800133d8`, MATCH (64/64 B, zero changed words).
`mipsel-linux-gnu-objcopy -O binary` and `cmp -s` against the BASE main binary
returned 0, covering every linked neighbor and loadable byte. A diagnostic
relink with the three original storage symbols also returned 0. The typed
zero-initializer-and-copy control emitted a reference to discarded `.sdata`
and did not link. The single-symbol form eliminates the PC-facing first-word
cast and the two separate aliases in this function. Keep the existing record
extent and alignment, and require the boot fixture to verify all three words
and the reopen call before promotion. The PC layout and runtime fixture are
unverified for the private variant. This is a scoped amendment to M36/M37's
D1 precedent. The brief's pool omits its header and configuration, so neither
was edited.

## Carried

- The Boot D1 decision and native fixture validation remain open.
- `Player_step_request` and `Stage_effect_pickup_test` require defined table
  bounds before revisiting their matching forms. `func_80031F84` requires its
  full-width interface. The two scratchpad stack helpers remain under M29.
- `Camera_build_eye` needs a defined source for the fourth eye word.
  `Actor_test_pool_room` needs an honest byte/word clearing layout and bounds
  for the signed id and mode indices. The shadow queue pair needs alias-order
  proof for any new record view.
- The remaining code-generation deltas are open in the inventory above. In
  particular the single manual-aim delay slot, the spray prologue register
  order, and the angle-step result register remain concrete sites for a retry.
