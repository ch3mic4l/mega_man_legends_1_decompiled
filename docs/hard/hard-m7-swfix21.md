# m7-swfix21: main's FUNCTIONAL blocks that stay FUNCTIONAL (swfix lane, r1)

Figures are in-place measurements unless marked otherwise: a temporary edit of the source (the `#ifdef NON_MATCHING` guard dropped, the
body swapped), `ninja`, `tools/diff.py FUNC`, then the source restored. Matched this task (each in its commit and at its definition):
`Stage_trigger_request_scene` (kind 0 as a case of its own beside the default; each case's own call and `return 1`, merged by cc1's cross-jumping),
`Actor_turn_heading` (was `func_8003F188`; the abs as `turn < 0 ? -turn : turn` in the test), `Load_screen_end_step` (was `func_8001840C`),
`Moji_cmd_D7_choice` and `Moji_cmd_DD_list_choice` (a step written `x++`, not `x += 1`: cc1 2.7 expands the two differently, and `++` gave the original's
early load; `Moji_cmd_DD_list_choice` also needed one order of its five stores), and `func_8001DCD0` (the flag byte's address formed base first:
`u8 *flag = Sce_flag; flag += arg0 >> 3;`, where `&Sce_flag[arg0 >> 3]` adds the two the other way round). `func_8001DCD0` keeps its name for now:
`Sce_flag_clear` is proposed in `docs/naming.md`, for one commit with its test and set siblings, since the rename alone touched 95 files.

Three lessons for other blocks:
- Write a step of 1 as `++` / `--` before trying store orders. A sweep of the main FUNCTIONALs with a `+= 1` or `-= 1` statement,
  after `Load_screen_end_step`, found `Moji_cmd_D7_choice` among eight.
- Form an element's address as the base, then `+=` the index, when the asm loads the base first. This gave `func_8001DCD0`, and
  takes `func_8001DA8C` from 47 to 14 lines (below).
- Write an absolute value as a conditional expression rather than `if (x < 0) x = -x;`.

The conditional abs has a cost on the PC side: the host gcc folds it to an abs that it treats as large at -0x80000000 even with `-fwrapv`,
where the asm's `negu` leaves it negative, so `Actor_turn_heading`'s test now keeps `turn` in its caller's domain (|turn| <= 0xFFFF).

### `func_80039E50` (`game_80037534.c`, 300 B): 8 differing lines, unchanged

The original loads `CAMW(0xC)` after the two `0x200` stores (`Camera_follow_distance` and `CAMW(0x3C)`); cc1's scheduler moves the load ahead of
both, which also moves the register of the constant. Tried, each still 8 lines or worse: the `0x3C` store as `Camera_move_destination_distance[0]` (its own
symbol); the load as `D_800A3964[0]` or `Camera_move_start_distance[0]`; the `CAMW(0x24) = CAMW(0xC)` statement at every position of the block; the
chained `Camera_follow_distance = CAMW(0x3C) = 0x200` (335); the two `0x200` stores swapped (335). Also no change (8 lines, 140): the `0x3C`
store, the `0x24` / `0xC` copy, or both, as indexes of the `u32` array (`Camera_work[0x3C / 4]`); `Camera_move_destination_distance[0]` and `D_800A3964[0]`
together (block-scope externs); `CAMW(0x3C) = Camera_follow_distance = 0x200`; and even a `volatile` load of `0xC`. The load always moves above
both stores.

### `func_8005B5D8` (`game_800485E4.c`): 3 differing lines (score 305), unchanged

The original reads `D_80098934` once for the last link. Every form with a `db` variable (a: 729; b, c: 689; d: 1544) puts the array
address in `s5`. The form that would fit is a `D_80098934[zero]`-style index (as in `game.c`'s `Title_draw_lower_quads`), a device that is not
accepted.

### `func_8001A6DC` (`game_80017618.c`): 11 -> 8 differing lines, not applied

The original keeps `arg0`, `arg1` and `a` in `s0` / `s1` / `s2`. Forms a, b, d, f, g, h, k: 9 lines; c (`arg0++` in place of an index):
8 lines but 100 against 104 bytes; e (the calls swapped): 10; i: 12. The farm permuter's best was a `do { } while (0)` device.

m7-mainsecond3 (2026-10-28), no match: the whole return as one expression, `((b - a) * arg1) / 128 + a`, `b = f(arg0 + 1) - a`,
`arg1 *= b - a` and the earlier statement orders: all 11 lines at 96 against 104 bytes. What differs is that the original keeps `a` in its own
register (`s2`) while `arg0` stays live in `s0` until the second call's delay slot, and copies `a1` into `s1` before the first call; cc1 puts
`a` in `s0`'s place. No further forms worth trying; stays FUNCTIONAL.

### `func_80025874` (`game_800203A8.c`): 13 differing lines, unchanged

One variable for the head word and then the counter (`u32 i = *(u32 *)arg0; ... i = 0;`) gets the original's register sharing, but `i`
and `entry` sit in `s0` / `s1` swapped (13 lines, score 575). With `arg0` reused as the entry pointer (forms g, j): 11 lines, 144 against
140 bytes. A 15-min farm permuter run (`tools/permute_farm.py`, job `makxygrf`) from the shared-variable form reached permuter score 185,
with a source the same as the input apart from the order of three statements: no match.

### `Moji_cmd_EC_swap_answers` (`game_800485E4.c`): 10 -> 4 differing lines, not applied

The sum `+0x71 + Moji_list_scroll` written straight into the store (`Moji_answer_marked_index = slot->b71 + Moji_list_scroll;`, no shared `old` local): 4
lines (score 30); what is left is its registers (`v1` / `a0` where the original has `v0` / `v1`). Not changed by a casted or swapped sum,
a byte or word local, or `other` declared in the inner block. A 15-min farm permuter run (job `mbuc2yc4`) from the 4-line form reached
score 0 only with the swap block inside a `do { } while (0)`: a device.

### `func_8001E4C4` (`game_8001DDE4.c`): 6 differing lines, unchanged

Written as a `for` loop with `arg1++; arg0++;` at the end of the body it is 6 lines (score 38), the counter and the second pointer in
`s2` / `s1` swapped; with `i` unsigned or `int`, `+= 1` steps, or a `while` loop the same or worse (8 to 13).

### `Moji_draw_D6_text_request` (`game_800485E4.c`): 9 differing lines, unchanged

Its sibling `Moji_draw_DE_list_text_request` matches only with `do { entry = 0xFF; } while (0)`. That form without the device, with the
pointer shared as in the sibling and the `0xFF` store in each of four positions, is 17 lines.

### `func_8004AC8C` (`game_800485E4.c`): 31 differing lines, unchanged

Its 14 absolute values written as conditional expressions: 31 lines (the same); folded into one store per field: 39; `x = x < 0 ? -x : x`:
63.

### `func_8001782C` (`game_80017618.c`, 52 B): 8 -> 7 differing lines, register allocation only

`while (end != src)` gives the original's `bne a2,a0` operand order (8 -> 7 lines, score 65 as before). The rest is the original's choice of
`t0` / `t1` / `a3` for the two words and the mask, skipping `v1`. Not fixed by an index loop (cc1 folds `(a & b) ^ -1` and `b` into one
`nor`: 11 lines), the mask kept in its own variable, or `src++` before the mask (7 each).

### `Title_toggle_stage` (`game.c`): 8 -> 6 differing lines, not applied

The original keeps source order: `D_800C1B61` cleared, then `-0x80` loaded and stored to `D_800C1B92`, then the address of
`func_800155A4` formed for the call. cc1's scheduler lifts the `-0x80` and the function address above the stores. The two stores
swapped: 6 lines (score 200), the `-0x80` still early. The ternary stage store: 13 lines, 92 against 100 bytes; `0x80` or `(s8)0x80`,
or `(arg0[3] ^= 1) != 0` as the test: 8 each. m7-farmperm3's hit is a `do { } while (0)` barrier, a device.

### `func_8001DA8C` (`game_80017618.c`, 580 B): 47 -> 14 differing lines, not applied

The scene-flag set, sibling of `func_8001DCD0`. Its flag store written base first (`u8 *flag = Sce_flag; flag += n >> 3;
*flag |= 0x80 >> (n & 7);`): 14 lines (score 425). What is left: the original holds the mask in `v1` and the loaded byte in `v0`, so its
`or` result lands in `v0`, which the next compare overwrites, and the store cannot move into the first branch's delay slot; here the
registers are the other way round and cc1 fills the slot with the store. Not changed by the operands swapped, `0x80u`, `(s32)0x80`,
a `(u8)` cast, `n % 8`, or `*flag = *flag | ...` (14 each); the mask in `i` or `v` (as `func_8001DCD0` has it): 18 or 19. A farm
permuter run (job `mefg7qrb`, 15 min) from the 14-line form never started: the farm was full and the job was cancelled after 45 min in
the queue.

### `func_8001B33C` (`game_80017618.c`): 9 -> 6 differing lines, not applied

`seq` set in the `for` initialiser (`for (i = 0, seq = D_80098AFC; ...)`, or `i = 0; seq = ...;` before the loop): 6 lines (score
494). Only the prologue is left: the original loads the hoisted `-1` before `seq`'s address, cc1 here after it. `seq` declared before
`voice`: 11; both pointers set in the `for`: 6 or 14. Farm job `mehm4k6s`: queued and not run (as above).

### `func_80019210` (`game_80017618.c`): 17 -> 15 differing lines, not applied

The sibling of `Load_screen_end_step`. `y2`, `x3`, `y3` of the lower band stored in that order (no chained store): 15 lines (score
90). Left: `shade_db` in `a1`, where this C puts it in `a2` and the band's row offset in `a1`. Not changed by `shade_db` declared at any
of the six positions, or loaded after the display buffer; the `++` steps change nothing, and `Fade_ctl_counter--` is 80 lines.
Farm job `meme3hyv`: queued and not run.

### `func_8003EEC0` (`game_8003BE40.c`): 1 differing line, unchanged

In place it is 1 line (its comment's figure): the delay slot of the call to `func_8003F224`, where the original has `move a0,s0`
and this C `li a1,2`, so the original sets the second argument first. `(Hud_drawn_gauges[0] & 2) == 0`, `!tgt`, the call without
`!= 0`, or `Nearobj_target[0]` read in the test: 1 line each; the test inverted with the branches swapped: 74. Farm job `mep00tzx`:
queued and not run.

### Not tried

- `func_800133D8`: its stores need non-$gp addressing, which waits for D1's file-boundary decision (its comment).
- `Moji_draw_E5_short_list_text_request`, `Actor_seek_target`, `Stage_effect_pickup_test`: register-allocation gaps that earlier tasks have already worked through with the permuter
  (their comments); nothing new to try.
- `Moji_start_slot_message`: its 11-line form needs `Frame_skip_scene_draw` declared `[]`, which lane 4 is doing (m7-lane4f).
- The `game_80031618.c` functions: the file's `-G0` question is not settled.
- `func_8002D464` / `func_8002D4B8`: lane 4's.
