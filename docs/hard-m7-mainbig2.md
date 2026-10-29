# m7-mainbig2 (lane 6, r1): hard log

Range base `227590e34` (the merge of master, `make check` green). Four main functions over 700 B left `INCLUDE_ASM`, all FUNCTIONAL first
(big stops). Scores are `tools/diff.py FUNC --nonmatching` (lower is closer, 0 = match); permuter scores are the permuter's own scale.

| function | size | tier | functest | best plain form | permuter |
|---|---|---|---|---|---|
| `Moji_cmd_B8_answer_list_build` (`game_800485E4.c`) | 928 B | FUNCTIONAL | `Moji_cmd_B8_answer_list_build.c` | score 2543, 74 lines | 30 min x 8 cores, 191,833 iterations, best 1125 |
| `Moji_cmd_CE_name_entry` (`game_800485E4.c`) | 1,316 B | FUNCTIONAL | `Moji_cmd_CE_name_entry.c` | score 1493, 51 lines, 1320 vs 1316 B | 30 min x 8 cores, 196,290 iterations, best 865 |
| `Moji_cmd_E9_number_entry` (`game_800485E4.c`) | 1,828 B | FUNCTIONAL | `Moji_cmd_E9_number_entry.c` | score 5973, 180 lines, 1832 vs 1828 B | not run (too far) |
| `func_80045CE8` (`game_80043F34.c`) | 764 B | FUNCTIONAL | `func_80045CE8.c` | score 171 (prologue save order only) | 30 min x 8 cores, 80,391 iterations, best 30 (its `odds` copy local taken: 226 -> 171) |

## Why each one stays FUNCTIONAL

- **`Moji_cmd_B8_answer_list_build`** (the answer-list builder, a `MojiCmdFn`). Our C keeps one more callee-saved register (`s6`) than the target, so the
  frame layout and every register after it shift (74 lines). The permuter's best form (1125) still saved the extra register.
- **`Moji_cmd_CE_name_entry`** (the name entry command). The target loads the record word into `v0` and the mask into `a0` and tests `a1`; our C
  swaps the roles (`a0`/`a1`/`v0`) and keeps the cursor in `s1` where the target uses `a1`. The size is 4 B over. The permuter got to 865,
  not near 0.
- **`Moji_cmd_E9_number_entry`** (the number entry command). The target's frame is 0x80 B against our 0x90 (four words of locals fewer), and it
  clears the `+0xBC`/`+0x86` halfwords in the first block where our C does it later. 180 lines apart, so no permuter run.
- **`func_80045CE8`** (the spark spray). From 2116 to 226 by: the 0x3E store ahead of the 0xC/0xE stores (as the asm orders them),
  `D_8008A2B0` typed as its real `u8 [][16]` rows (no `types` pointer local), and one running `t +=` threshold for the odds bytes. What is
  left was the prologue's parameter copies (the target moves `a2`→`s5`, `a3`→`s0`, `a1`→`s7`, ours `a1`, `a2`, `a3`). The
  permuter's form, `odds` copied to a local the odds bytes are read from, takes it to 171: the target still saves and copies `s5` before `s7`,
  ours `s7` first (four lines; the rest are the relocation offsets that follow). The copy set after the clamps scored 584, the `row` clamp
  first 326. Tried without a
  change or worse: `odds` as `s32` (826), `count` as `s32` (426), `row` as `s32` (426), `pos` as `u8 *` (226), the clamps swapped (381).
