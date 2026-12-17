# m7-retry23e r1: main FUNCTIONAL retries, smallest first (decomp)

Range base `af8096166` (no master merge: the branch holds parked work). No function became MATCHING. Pool: the
`#ifdef NON_MATCHING` functions of `src/main/` (133 after the skips: `game_80064060.c`, every file another open branch
or this branch changes since master (`game_800485E4.c`), the functions m7-retry22e tried and the never-touch list),
sized from the asm. Every function up to 420 B was measured with `tools/diff.py --nonmatching --by-name`; five got new
forms (first table), the rest of the small end was triaged against its hard rows and the rulings (second table).
Figures are differing lines / score.

| function | size | forms measured | figures | why it stays |
| --- | --- | --- | --- | --- |
| `func_8002DD1C` (`game_8002D004.c`) | 76 B | the PS1 struct-return ABI (the asm returns `a0` in `v0`): `Bytes8 f(u32 table, s32 i)` with a `Row8`/`Bytes8` union temp (`t.r = tbl[i]; return t.b;`) or a cast of a `Row8` temp; `Row8` return through a local; direct `return tbl[i]`; field-wise `t.r.w[k] = tbl[i].w[k]` (struct return and `dst` signature); a row pointer | union / cast temp 2 / 60 (the frame `addiu sp` lands before the loads: the 8-byte copy is one block-move insn); `Row8` local 10 / 1260 (60 vs 76 B, aligned copy); direct 13 / 1305; field-wise 5 / 265 (aliasing keeps `lw, sw, lw, sw`); row pointer 7 / 285 | the target's `lw, lw, addiu sp, sw, sw` needs two separate loads ahead of both stores, which only the refused local-pair copy gives (11-02). A struct return would also change every caller (st00, st1e) and the PC ABI, so it is no shortcut |
| `func_8002DDA0` (`game_8002D004.c`) | 100 B | struct return with a three-word union temp (field stores; one 12-byte struct copy) | 7 / 435 (104 vs 100 B); 8 / 283 | the same figures as the logged temp-free forms; the match needs the refused carry temp (11-02) |
| `func_8001E4C4` (`game_8001DDE4.c`) | 140 B | all 6 orders of the three increments x `b` as `u8` / `s32` / `u32` x `i` as `s32` / `u8` / `s16` (54 forms); `for` loop; comma `for`; `while` with `break` | best = committed 6 / 38 (the `s1`/`s2` swap: counter against the second pointer); `for` 8 / 58; comma `for` 9 / 68; `while` 14 / 604; narrow `i` 7-11 lines, +4..12 B | allocation order only. Farm permuter: see below |
| `func_8001E968` (`game_8001DDE4.c`) | 384 B | `act`/`p`/`h4` declaration orders; `act` set at the switch; no `act` (return `p`) | 25 / 133 unchanged; without `act` 27 / 717 (368 vs 384 B) | the `s0`/`s1` swap (`d` against the result) does not move with any of them |
| `func_8001CC7C` (`game_80017618.c`) | 228 B | `-G0` and `-G8` (scratch objects, `diff.py -G`, nothing changed in the build) | `-G0` 22 / 1248 (same as `-G32`); `-G8` 32 / 1703 | the original rebuilds `Cd_read_loc` and `Cd_result` before each call, cc1 holds them in `s0`/`s1`; not a `-G` effect, so no D1 question |
| `func_800137D4` (`game.c`) | 188 B | the OT tail: `end` as `ot + 0xFFF` local; typed `u32 (*)[0x1000]` rows; `off + base` operand order; one `buf` local with `&Main_ordering_tables[(buf << 12) + 0xFFF]`; `db` first | 8 / 250 (committed figure) for the last three; 25 / 480 (184 vs 188 B) for the first two, where CSE folds `end` into `ot + 0x3FFC` | the target adds `base + off` twice (`addu t1,a1,a0`, then `addu a0,a0,a1; addiu 0x3FFC`) without CSE merging them; the same tail keeps `func_80015DB4` (308 B) at 18 / 300 |

**Farm permuter** (`func_8001E4C4`, the one near-miss of 10 lines or fewer with a defined committed form): job `ajoz4rne` on dl360, 8 cores, 1,800 s, 100,981 iterations: best score 20, not 0, and only with `do { i++; tab_a++; } while (0);` around two of the increments, the empty-block device refused 2026-11-03. Nothing usable.

Triaged, no new form (the blocker is a refused form, a user ruling, or one that 10+ earlier rounds exhausted):

| function | size | now | reason |
| --- | --- | --- | --- |
| `func_800177E0`, `func_800177F8`, `func_8001782C`, `func_800176A4`, `func_800176DC`, `func_80017734` (`game_80017618.c`) | 24-152 B | 3-38 lines | the fill / scan / copy helpers branch to their own labels with the step in the delay slot, like hand-written code; their twin `func_800177CC` exhausted every loop form in m7-retry22e |
| `func_80039B80` | 36 B | MATCH with a parked `1` | 11-04: a const local needs a loop |
| `func_80045FE4`, `func_80046008` | 36 B | 2 / 260 | the redundant branch that matches stays refused (mainrule1, retry11c) |
| `func_8002D464`, `func_8002D4B8` | 84 B | 5 / 225 | never-false test (device) / array-extern base sharing (D1, scalar form UB) |
| `Player_post_request` | 104 B | 3 / 115 | the first three stores need their own `lui` while a pointer to the same record is live; only `D_800987B1[-1]` (UB) matched |
| `Stage_choice_increment`, `Stage_choice_set` | 132 / 116 B | 2 / 15, 6 / 40 | the negated index or `PS1_A` operand order (devices) |
| `func_80017B24` | 268 B | 18 / 280 | a 0x18 frame in a leaf with no sibling on record (frame-gap rule, 11-07) |
| `func_80042094` | 192 B | 29 / 762 | the target keeps `held` in `s1` across calls that never read it again, with a 0x28 frame |
| `func_80031F84` | 308 B | 10 / 50 | 11-04 (user): the narrow parameter is refused |
| `func_800433FC` | 244 B | 8 / 154 | 11-07 (user): demoted, the frame sibling is in another file |
| `func_80027BE0`, `func_80027D94` | 436 / 484 B | 49 and 31 lines | the 11-10 pair macros lift the cast tag store, but the miss is the record walk and allocation, not the store |
| `Camera_move_start_scene_hold` | 80 B | 1 / 5 here | MATCHING on master (m7-retry22e), not yet merged to this branch |
