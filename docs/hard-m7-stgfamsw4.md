# m7-stgfamsw4 r1: FUNCTIONAL rows of 29-60 census lines (swfix)

BASE `13a54335f4` (the master merge). Census `tools/functriage.py --measure -j 8` at BASE: 334 FUNCTIONAL rows; the pool is the 59 rows of
29 to 60 lines (33,340 B), smallest first. `st00:Stg_scaling_object_init` and the four `$sp` `Stack_*` helpers are not in that range. No live claim
of another lane covers a pool file. lane4's m7-promo2 r1 report did not exist when this ran; its rows are the 28-line-or-fewer ones, outside this
range. 23 rows (13,804 B) are `branch-changed` (list in `docs/hard-m7-framesib4.md`, m7-stgfamsw4 r1 section).

Figures are `tools/diff.py` differing lines in place (the FUNCTIONAL body with its wrapper removed) unless another basis is named. "Census" is the
measured figure of the census row.

| Function | Bytes | Census | In place | Newest figure (form) | Kept because |
|---|---:|---:|---:|---|---|
| `main:Moji_sub_03_frame_place` | 304 | 46 | 46 | **MATCH** (the permsweep1 output-10 body, `slot->hB4 = slot->hB6 = margin`) | promoted to MATCHING (`ce169e17b1`) |
| `main:Actor_aim_turn_step` | 192 | 29 | 27 | 27; permsweep1 best 65 reads an unset local and adds a dead `if (held)` (not a source form) | the forms that keep `held` live (1 line off) store `held`; honest forms 27+ (`docs/hard-ptrorder.md`) |
| `main:Actor_draw_all` | 500 | 32 | 2 | 2 | the target loads `D_800D9BE4` as a lui/ori literal: a memmap literal for a game variable (refused 2026-11-04) |
| `main:Cd_read_buffer_start` | 228 | 33 | 23 (232 / 228 B) | 23 | the original rebuilds the `D_80098814` / `D_80098A98` addresses before each call; only a scalar extern for the array reaches that (refused, UB), as for `Cd_supervise` |
| `st1a:St1a_choose_next_state` | 480 | 36 | 24 | 24 | two causes: the target forms the `D_80132ECC` bank address after the `f6E`/`fB0` compare (ours before it), and the `choice` pointer / `weightSum` get `t2`/`t1` (ours `t1`/`t2`). if/else, `<` / `>=` / `<=` and `!` forms, a ternary, a compare temp, the flag clear first (484 B, worse), the flags through `rec->f440`, `D_80132EBC + 0x10` and three declaration orders: all 24 or worse. permsweep1 best 120 only through pointer copies (devices) |
| `main:Moji_cmd_E4_answer_swap` | 636 | 36 | 22 | 22; a volatile read 35 (score 419, size equal); a volatile local 57; declaration order unchanged | the original loads `text = slot->w44` early into `s3`; not a near-miss. permsweep1 best 180 through a pointer copy |
| `main:Sound_init` | 436 | 38 | 25 | **5** (PARKED: 0x7F parked in the loop counter `i` before `D_80098840 = 4`, the permsweep1 output-130 device; any position from the `D_80098938` store to the `D_800AD144` one gives 5) | see "Sound_init" below |
| `main:Cd_flush_marked_image_pages` | 152 | 38 | 38 (build fails: size) | 38 | hand-written asm: lui/ori literal addresses of `D_80098868` / `D_800AD168`, the page copy inlined as an 8-word `lw`/`sw` loop (no call to `func_800176DC`), `$ra` saved at `0($sp)`, `$t8`/`$t9` in use: not cc1 output |
| `main:Cd_supervise` | 336 | 39 | 19 | 19 | a match only with a scalar extern for the array `D_80098A98` plus `-fno-expensive-optimizations` (both refused; about 20 earlier hard-log rows) |
| `st02:Stg_scene_step_start` | 792 | 42 | 42 (804 / 792 B) | 42 | permsweep1 best 320 parks 0xFF in `cd_extra` and is not a match; the residual-a2 decision stands (`docs/hard-m7-stageasm54.md`) |
| `main:Hud_draw_sprite_coloured` | 292 | 43 | 41 (build fails: size) | 41 (screened, no new form) | the D16 word stores over r0..code and u0/v0/clut have no allowed macro; the permuter's score-0 seed also needs `x1++; x1--;` (no class) |
| `st1a:St1a_draw_packet_row` | 252 | 44 | 44 (204 / 252 B) | 31 (240 / 252 B): u/v locals `u0 = 0x40, u1 = 0x5F, v0 = 0, v1 = 0x1F` with `packet[3] = (0x3D48 << 16) \| (v0 << 8) \| u0`, `packet[5] = (0x2E << 16) \| (v0 << 8) \| u1`, `packet[7]`/`[9]` as `(v1 << 8) \| 0x40` / `0x5F`; 35 (248 / 252 B) with `[7]`/`[9]` from `u0`/`u1` and `PS1_RESIDUE(point.half[3])` | the target's frame (0x38) and `s0`-`s6` come back only with the locals: it hoists `0x3D480040`, `0x5F`, `0x1F40`, `0x1F5F` and a 0 into `s1`/`s5`/`s4`/`s3`/`s6`, but builds `packet[5]` in the loop as `0x2E0000 \| s5 \| s6`, so one of `packet[5]`'s operands was loop-variant in the original; six OR orders and an in-loop `tpage` local (folded by cse) leave 35. It also never stores `point.half[3]` (unset local: `PS1_RESIDUE`, the ps1-split R2 macro, if a form ever matches). Plain constants (204-212 B) are not hoisted at all |
| `st1d:St1d_step_countdown_point_fx` | 340 | 44 | 44 (build fails: size) | not tried | the body is raw `record_bytes[0x34E..0x350]` offsets and an unaligned `Bytes8U` copy; a promotion needs typed fields at +0x340..+0x350 first (no new byte-offset arithmetic) |
| `st02:Stg_step_sequences_ab` | 360 | 46 | 40 (build fails: size) | 40 (screened) | the best form known (swfix14, the st00 copy) uses both devices (the counter's address in a pointer local, a volatile cursor pointer) and still is 20 lines, not a match; `st02:Stg_step_sequences_cd` is the same code (census error) |
| `main:func_8005D6E8` | 216 | 48 | 48 (build fails: size) | 48 (screened) | the asm clears the row's eight words through `D_800BBD78`'s own address (`%lo(D_800BBD78)(at)`, then `base + 4k + off`), a word view over a `HudRow` with pads (incompatible view); its 8-byte frame is unexplained |
| `main:Sound_mixer_step` | 1,024 | 49 | 19 | 13 (1,036 / 1,024 B, score 745): the loop on `sl->acc`, `D_80098AF8[i].mode` and `.seq`, plus `u32 want = s->reverb` used for `rev`, the case-0 compare and the `reverbCur` store; the original loop (`D_80098AFA[i * 8]`) with `want` 13 (1,024 B, score 110); a `u32` loop counter 14; `seq` as `D_80098AFA[i * 8 + 2]` 35 | the target walks one pointer at `D_80098AF8 + 4` with the mode at -2 (strength reduction of the mode/seq address): no form here gives it |
| `main:Map_probe_trigger_part` | 696 | 54 | 49 (build fails: size) | 49 (screened) | permsweep1 best 75 drops the `Bytes8` snapshot (the direct copy is UB on the functest's overlapping source, m7-retry31afix); the permuter's only match is the refused `do { } while (0)` |

## Sound_init

The FUNCTIONAL body is 25 lines in place: the stores are in the target's order already; the target holds 0x7F in `v1` from the start of the
store run and orders the loop invariants differently. Parking 0x7F in the loop counter `i` (the parked-const FAKEMATCH class, D4) before the
store run gives 5 differing lines (score 125): the target's `li v1,0x7f` comes after the `D_800BE4F8` address (`lui`/`addiu v0`), ours before
`move a0,zero`; and the second loop's `move v1,zero` comes after `li a1,-1` / `li a0,0xff` in the target, before them in ours. (The fifth line
is the target's `lui v0,0x800c` printed without its relocation: the same bytes.) A new local for 0x7F (`s32`, `u8`, `s16`, `u32 vol`) is 25;
a separate loop variable is 25; the second loop as `while`, as `for (; ...)` after `i = 0`, or counting elements (`i < 4`, `i * 8`) is 5, 5 and
25. One farm permuter job (25 min, deadline 1,800 s, job `w1u7pipk`) ran from the 5-line base: 1,500 s on newfarm, 139,085 iterations, best score 130, which only copies -1 into a new variable for the second loop's
`D_80098AFA[i] = -1` (a device, no better than the base). Kept FUNCTIONAL at 5 lines.
(A first submission, `w1spp5f4`, was cancelled after a minute with its cleanup confirmed: it had taken a wrong base from the tree.)
