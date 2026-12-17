# m7-mainnear1 + m7-mainnear2: farm permuter runs on `src/main` near misses

Scope: `src/main` FUNCTIONAL or `INCLUDE_ASM` functions whose newest figure in `docs/hard*.md` is <= 12 differing lines and that had no farm
permuter run logged. Four qualified. Each got one `tools/permute_farm.py --time 45m --cores 8 --where nfs` run from the best plain C (the
body of its `#ifdef NON_MATCHING` block). None produced a device-free score-0 hit, so no source changed and every function keeps its tier.

| Function | Unit | Figure before | Permuter best (45 min) | Iterations | Result |
|---|---|---|---|---|---|
| `func_8002DD1C` | game_8002D004 | 2 lines, score 60 (plain `Row8 t = tbl[i]` form) | nothing better than the start | 270,268 | stays FUNCTIONAL: only the `u32 t0/t1` + `struct { u32 a, b; } t` form scores 0, and it is a device |
| `func_80037CD8` | game_80037534 | 8 lines, score 40 | 40 | 313,022 | unchanged: the frame of 0x20 still needs the unused `u8 pad[8]` |
| `func_80039E50` | game_80037534 | 8 of 87 lines | score 200 | 355,680 | unchanged (score 200 is the best output; the 87-line figure stands) |
| `func_80031E60` | game_80031618 | 10 lines, score 255 | score 150 | 200,750 | invalid: the output writes `ang = (u32) w2;` over the bearing, a semantic change; real figure stays 10 lines / 255 |

Notes:
- `func_8002DD1C`: the first run started from the device form, which already scores 0, so nothing could improve. The second run started
  from the plain base (`Row8 t; t = tbl[i]; *(Bytes8 *)dst = *(Bytes8 *)&t;`, 2 differing lines: `addiu sp,sp,-8` sits at d20 instead of d2c).
  The permuter found nothing better in 270k iterations. The frame word needs a second local the plain code does not have.
- `func_80031E60` is the twin of `func_80031DCC`; the score-150 output overwrites a live value, so it does not count.
- Not run: `func_80012BC4` (32 lines), `func_8002DE5C` (ASM, aspsx lui/ori, `hard-m7-lane6.md`), `func_80012A5C` (`.rodata` order, no C change
  can move it), and 22 functions that already have a permuter run logged.

## m7-mainnear2 (lane 4, r1): the borderline functions mainnear1 listed

Each ran once with `tools/permute_farm.py --time 45m --cores 8 --where nfs` from the best plain C (the body of its `#ifdef NON_MATCHING`
block). `func_80037890` was skipped: lane 6 already made it MATCHING (`bc2d6b136` on lane6, not merged here). No source changed.

| Function | Unit | Base score | Permuter best (45 min) | Iterations | Result |
|---|---|---|---|---|---|
| `Moji_start_slot_message` | game_800485E4 | 85 | 30 | 357,125 | unchanged, no hit |
| `Stage_effect_pickup_test` | game_80043F34 | 470 | 90 | 149,742 | unchanged, no hit |
| `Bearing_step_toward_angle` | game_80031618 | 235 | 25 | 566,738 | unchanged: the result stays in a3 instead of v1 |
| `func_80031DCC` | game_80031618 | 260 | 145 | 192,003 | unchanged, no hit (the twin of `func_80031E60`) |
| `func_80031EF0` | game_80031618 | 260 | 145 | 477,697 | unchanged, no hit |
| `func_8005B5D8` | game_800485E4 | 305 | 35 | 141,217 | unchanged, no hit |
| `Moji_cmd_EC_swap_answers` | game_800485E4 | 20 | 0 (after 95k iterations, 761 s) | 94,979 | not taken: the score-0 output needs `int new_var = old + Moji_list_scroll; do { Moji_answer_marked_index = new_var; } while (0);` |

`Moji_cmd_EC_swap_answers`: the `do { } while (0)` is a scheduling device (the permuter's wrapper), so the hit does not count. Tried in place: the
same temp without the wrapper (`sum = old + Moji_list_scroll; Moji_answer_marked_index = sum;`, `sum` declared last) is 4 differing lines (score 30), the
original's `lbu v0,0x71 / lbu v1,Moji_list_scroll / addu v0,v0,v1` against `v1/a0/v1` here. With the wrapper it is MATCH. It stays FUNCTIONAL
(3 lines); a device-free form that gives the wrapper's register split is still unknown.
