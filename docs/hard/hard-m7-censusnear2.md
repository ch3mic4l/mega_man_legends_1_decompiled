# m7-censusnear2 r1 (lane3): the functriage4 census's next near rows

BASE `c78a21e6c` (master was already merged into `lane3`: `git merge --no-edit master` printed "Already up to date", so BASE is the
lane tip). Pool: the fifteen `near` rows of lane1's m7-functriage4 table (`/home/chris/MML1-farmhits/.team/functriage4.tsv`). The brief also names `docs/hard/hard-m7-framesib4.md` for the row log; no such file exists on BASE, so every row is logged here.

**How the figures were measured.** Unless a row says otherwise, a figure is `tools/diff.py --nonmatching FUNC` (the unit compiled with
`-DNON_MATCHING` into a scratch object, compared with the expected object by asm-differ's object mode, relocations resolved through the current linked ELF's addresses
(`tools/diff.py`'s docstring); not a comparison of linked overlay bytes), printed as "N differing
lines (score S)", after `nice ninja -j16 build/us/ovl/<unit>.elf`. A "try" is a body written into the `#ifdef NON_MATCHING` block,
measured that way and reverted (scratch helper under `~/.cache/mml-tmp/censusnear2`, deleted at the end). These scratch figures are
not the census's linked figures (the census's `newest_fig` column), so the two are not compared row for row.

## Exclusions (branch-change test)

The test of the brief, run on each file: `git diff master <b> -- FILE` non-empty and `git log --no-merges master..<b> -- FILE` listing a
commit, for `b` in decomp, lane1, lane4, lane6, swfix.

| Function | File | Branch that changes it |
|---|---|---|
| st05 `func_8011B534` | `src/ovl/st05/stage_objects.c` | swfix |
| st05 `func_8012A16C` | `src/ovl/st05/stage_objects.c` | swfix |
| st05 `func_8012114C` | `src/ovl/st05/stage_objects.c` | swfix |
| st0c `func_801083C4` | `src/ovl/st0c/turning_and_leashed_actors.c` | lane6 |
| st10 `func_801080E8` | `src/ovl/st10/npcs_and_shooters.c` | lane6 |
| main `func_8001E4C4` | `src/main/game_8001DDE4.c` | decomp |

The nine other files printed no branch. All fifteen functions were FUNCTIONAL on BASE (`INCLUDE_ASM` in the `#else` of their
`#ifdef NON_MATCHING` block).

## Rows worked

| Function | Bytes | BASE body (this task's scratch measure) | Tries (measured) | Best | Result and lever |
|---|---:|---|---|---|---|
| st00 `func_801129D4` | 224 | 6 / 80 (`record_words[6]`, a word store over `pos.z` and `pos.w` through `(s32 *)obj`: the D16 class) | the word view as `PS1_SET_HALF_PAIR(obj->pos.z, obj->pos.w, 0x1000, 0)` plus plain stores to the real fields f1C..f34: 6 / 80; with a `step` carry temp read before the z lookup: 6 / 80; the z value carried to the end (store last): 6 / 80, also with the increment last: 6 / 80; with an empty `do { } while (0)` at the end: 11 / 345, 228 B; between the z read and the init stores: 20 / 950; around the z read: 23 / 1205, 232 B; before the z read: 11 / 300, 228 B; before the y store: 10 / 245, 228 B; before the x store: 6 / 80; `step` carry plus the block before the init stores: 13 / 925, 220 B, or after them: 6 / 80; farm permuter `nuu8b5a4` (8 cores, 1,500 s, rc 124, 235,305 iterations) from the pair-macro body with z carried: best score 30 (`output-30-1`: the `f08` increment moved ahead of the stores) | 6 / 80 | FUNCTIONAL, body changed (`81d4e18dc`): the D16 word view is gone (the pair macro and real fields), same figure; functest `st00_func_801129D4` PASS (682 checks). The permuter's 30 is the statement-order form refused before (`hard-m7-stageasm19.md:9`, `hard-m7-stageasm40.md:7`). The m7-retry33a byte-identical permuter form (`hard-m7-retry33a.md:15`) was not found in that task's report or tree, so it was not re-measured. |
| st0b `func_80117B14` | 316 | 7 / 255 | player operand first in both the x (`*playerX < row->x`) and the "above" z test (`D_800B51C8[0] < row->z`): 10 / 165, 320 / 316 B; the same as if/else: 10 / 165; only the x test: 8 / 245; only the z test: 9 / 175, 320 B; a local for the player x: 22 / 1390; a local for the player z: 7 / 255; both: 22 / 1390; the else arm as `row->kind != 0 ? ... : ...`: 11 / 365; four declaration orders of the player-first form: 10 / 165 each; `u32 hit`: 10 / 165; `hit` folded into `ready`: 25 / 785, 312 / 316 B; `ready = 0` as a statement: 10 / 165; **`s16 hit` with the player-first comparisons: MATCH**; **`s8 hit`: MATCH**; `u8 hit`: 5 / 215, 324 / 316 B; farm permuter `nvvmtc17` (8 cores, rc 0 after 56 s, 1,933 iterations) from the player-first `s32 hit` form: score 0 with `short hit` (plus empty braces and an `(unsigned long)` index cast), the same narrow-flag form, no `s32` form | scratch `tools/diff.py --nonmatching` MATCH with a narrow `hit` | FUNCTIONAL, not committed. Evidence: two scratch `tools/diff.py --nonmatching` MATCH verdicts (`s16`, `s8`) and farm permuter `nvvmtc17`'s score 0; no linked-bytes comparison was run in this task (correction, m7-exclretry1: an earlier wording read as byte identity). m7-exclretry1 then ran it: linked `tools/diff.py` MATCH and `make check` all 251 files byte-identical with the `s16` form in place (`docs/hard/hard-m7-exclretry1.md`). `hit` holds only a comparison result (0 or 1). The asm has no sign-extension pair or other width evidence for it, so the 2026-10-24 narrow-counter rule (MATCHING when the asm shows the width) does not cover it. A narrow local whose only effect is register choice is not one of the FAKEMATCH classes `tools/fakematch.py` allows. Question in the report. |
| st11 `func_80106D00` | 260 | 6 / 30 | a typed `SVECTOR *` for `f180[2]` in the init arm: 6 / 30; `&rec->f00` as the call's argument: 6 / 30; the three 16.16 stores in x, z, y order: 6 / 50; before the position copy: 38 / 1945; without the casts: 6 / 30; the f03 test inverted: 12 / 590, 256 B; F1 (`do { S; } while (0);`) around the x, y and z 16.16 stores: 13 / 705, 264 B; 14 / 1070, 268 B; 16 / 770, 264 B; around the position copy: 11 / 570; around the call: 9 / 300; F1 around the three stores: 13 / 935, 264 B; an empty `do { } while (0)` after the z store: 9 / 300 | 6 / 30 | FUNCTIONAL. The three 16.16 stores after `move a0,s0` use a0 as their base where the target uses s0 (register only). The BASE body also keeps two `PS1-layout` word clears at +0x08/+0x0C (a cast word store, never FAKEMATCH); the census names `STG_SET_BYTE_QUAD` for them. |
| st08 `func_80109DF4` | 456 | 6 / 80 | an empty `do { } while (0)` (reload-block) before the odd/even test: 12 / 395, 460 B; F1 around the f18 store: 12 / 395, 460 B; around the f16 store: 22 / 500; around both: 26 / 615, 460 B; an empty block before the offset sum: 15 / 475, 464 B; the odd arm as `cell_z - 0x41 + step`: 17 / 280; `direction` for the `< 2` test: 39 / 1095, 452 B; the f12 store as if/else: 18 / 1365, 464 B; `s16` / `u16` offset sum: 6 / 80 | 6 / 80 | FUNCTIONAL. The direction byte reloaded at +0xC goes to a0 where the target uses v1, and the target forms `cell_z - 0x41` before the step. Per-function compiler settings were already measured with no gain (`hard-m7-retry16c.md:12`, `hard-m7-retry28b.md:45`), so none was retried. |
| st06 `func_8011EEBC` | 760 | 6 / 320, 756 / 760 B | F1 around the z offset: 6 / 320, 756 B; `+=` and the operand order of the z offset: 6 / 320 each; `s32 rnd = (s16)rand()`: 35 / 950, 752 B; `s32 rnd` with `(s16)rnd >> 6`: 65 / 1202, 740 B; the raw `rand()` word in its own local for the x offset and the parity, the halfword for the rest: 8 / 720, 756 B | 6 / 320 | FUNCTIONAL; **cited seed not attempted** (correction, m7-exclretry1): the census seed is the 4 / 310 linked F1 form of `hard-m7-retry43o.md:24`, and this row's 6 / 320 scratch F1 try does not reproduce it. The target keeps the `rand()` word in s0, copies it to s3 and sign-extends only for the `>> 6` z offset (`sll 16; sra 22`); the BASE body's `srl 6` is one instruction short. |
| st14 `func_8010CDB0` | 1076 | 4 / 20 | none new | 4 / 20 | FUNCTIONAL. Only the second product's `mflo` register differs (t1 against v0) in the two interpolation lines. The forms on record (named products, sum and operand order, endpoint-factored: `hard-m7-retry29a.md:28`, `hard-m7-solsw20.md:47`) were not repeated. |
| st06 `func_8011A59C` | 572 | 22 / 340 | none new | 22 / 340 | FUNCTIONAL. Register allocation only (t1/t2/t3 rotated, one extra `move`). **Cited seed not attempted** (correction, m7-exclretry1): the census's 5 lines are the linked F1 seed of `hard-m7-retry43o.md:20`, which is not the body in the file; it was neither retried nor re-measured here. Both st06 rows are in m7-exclretry1's pool (`docs/hard/hard-m7-exclretry1.md`). |
| st1a `func_80122268` | 480 | 12 / 200 | none | 12 / 200 | FUNCTIONAL. The frame is 0x40 in the target against 0x18; the other differing lines follow from it. A frame-pad FAKEMATCH would still leave the body's cast word stores at +0xBC and +0xC8 and the halfword store at +0xAC (cast stores over narrower fields, never FAKEMATCH). Lever: a per-kind record type (`docs/record-kinds.md`, form 2) for +0xAC..+0xD3 first; not started (struct work beyond this row's time box). |
| st1d `func_80111D78` | 1248 | 25 / 275, 1252 / 1248 B | none new | 25 / 275 | FUNCTIONAL. The same figure as `hard-m7-retry37b.md:15` (the delay-slot steal of `li s3,1`); that row's forms and its permuter run were not repeated. |

## Corrections (m7-exclretry1, from the m7-censusnear2 r1 review)

- The search interval: the brief arrived at 09:45 and the source and this log were committed by about 10:31, so the measured
  search took about 45 minutes, not the 3.5 h the report said; the final `make pc-san-test-farm` run took 8,274 s apart from it.
  Rows worked in that interval: st00 `func_801129D4`, st0b `func_80117B14`, st11 `func_80106D00`, st08 `func_80109DF4`, st06
  `func_8011EEBC` (new tries); re-measured only: st14 `func_8010CDB0`, st06 `func_8011A59C`, st1a `func_80122268`, st1d
  `func_80111D78`. Best results and levers are in the table above.
- st0b `func_80117B14`: the narrow-`hit` result was a scratch `tools/diff.py --nonmatching` MATCH plus a farm permuter score of 0,
  not a linked-bytes comparison (row corrected above). m7-exclretry1 ran the linked comparison afterwards: `make check` byte-identical
  with the `s16` form in place (not committed).
- st06 `func_8011A59C` and `func_8011EEBC`: their cited seeds were not attempted (rows corrected above).
