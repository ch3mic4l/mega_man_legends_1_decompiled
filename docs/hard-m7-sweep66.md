# m7-sweep66 (decomp lane, r1/r2): the forged-stage sweep's next overlay stops

Five functions MATCHING (no FUNCTIONAL, no new functest): `st1d:Stg_anim_start` (156 B, stage 29), and the title draw set-up functions `st13:Stg_entry_setup` (392 B, stage 19), `st0b:Stg_entry_setup` (396 B, stage 11), `st0e:Stg_entry_setup` (408 B, stage 14) and `st19:Stg_entry_setup` (436 B, stage 25). The sixth, `st0c:Stg_entry_setup` (464 B, stage 12), is not converted (below).

- **`st1d:Stg_anim_start`** starts an animation script, the form of `st16:Stg_anim_start` (sweep65): it takes `StgRec *` (the `StgFn` dispatch type, review of sweep65) with the `StgAnim` view inside, and carries the same store-order comment (the plain order `fD = 0` before `fC = c->dur` is 4 lines and 160 B instead of 156 B).
- **`st13:Stg_entry_setup`** is the sweep65 patch (kept from sweep65's scratchpad, re-checked): no `func_80022FD4` list, the entry kept out of a local until the second half (`if (D_800C1B61[0] < 10)`), `D_800B55FE` set for the entries below 10, cleared with `func_8001DCD0(0x642)` from 10 on.
- **`st0b:Stg_entry_setup`** the entry is cached in a local for the first half, a second local holds the record index.
- **`st0e:Stg_entry_setup`** gated on `D_800C1B88` and `Sce_flag_test(0x1E)` (sets `D_800C1B89`/`D_800C1B8A`), no `func_80022FD4`.
- **`st19:Stg_entry_setup`** the x byte written through a pointer, a switch on the entry; `do {} while (0);` after case 0 is needed (found by the permuter): without it 15 differing lines, 440 B instead of 436 B (the site carries the comment). Its `D_800C356D` is declared as an array like the other st19 files (xdeclcheck, `bfb528d8`).

## Not converted: `st0c:Stg_entry_setup` (464 B, stage 12) -- 3 differing lines, register choice only
The draft (kept outside the repo) is the same draft as the family above plus a three-way tail: `D_800C1B62 == 0` takes `Sce_flag_test(0x1A)` and sets `D_800B55FE` to 0 or 1; otherwise `D_8010C47E` is 3 (below 7) or 0x1B and `PL_WORK.f44E` is set to 1. Then `func_80022FD4(D_8010C3A4[..])`, the rectangle, the word and `STAGE_CLEAR_FIRST` to scratchpad 0x4C, `0x50` from `D_8010C4D8`, `func_8002EA50`, `func_800371A0`, `func_8005DC10(0)` and `func_80100DE8()`.

- Best form (3 differing lines, 464 B, same size): `PL_WORK *pl = (PL_WORK *)D_800B51B0;` at the top and `pl->f44E = 1;` in the else branch. The only difference: the original holds `pl` in **`v1`** (`lui v1; addiu v1` between the `D_800C1B62` load and the `0x4C` store), the build in **`s0`**. The rest (the 0x48 store before the `D_800C1B62` load, the `0x4C` store after it, `j` layout) matches.
- Tried: `((PL_WORK *)D_800B51B0)->f44E = 1` with no local (folds to the symbol `D_800B55FE`: `lui at`, 460 B, 27 lines); `pl` assigned just before the `if`, or before the `0x4C` store (10 lines); `u8 *pl` with `pl[0x44E]`; `register PL_WORK *pl`. The decomp-permuter ran its 30 minutes (161,000 iterations, 12 jobs, `--stop-on-zero`): nothing below 50 (the 10-line variants); no 0.
- Next idea if someone retries: find what makes the original allocate `v1` (a pseudo that does not cross the `Sce_flag_test` call): perhaps `pl` is a different pseudo (an `s32`, a macro such as `PL_WORK_PTR`) or the `D_800B55FE` stores in the other arm go through another local.

## Checks (base `e6da40e6`)
See the report (`m7-sweep66-r2-report.md`).

## The sweep (`ssweep.sh N`, 20,000 frames; stages not re-run keep the stop of sweep65)

| stage | old stop | new stop |
|---|---|---|
| 11 | `st0b:Stg_entry_setup` (396 B) | `st0b:Stg_anim_start` (156 B, `text_8010A110.c`: mml-coder's file, recorded) |
| 12 | `st0c:Stg_entry_setup` (464 B) | not re-run (not converted) |
| 14 | `st0e:Stg_entry_setup` (408 B) | `st0e:func_8010148C` (1,080 B, `text_8010148C.c`; over 1,000 B, FUNCTIONAL-first) |
| 19 | `st13:Stg_entry_setup` (392 B) | `st13:func_80105F14` (820 B, `text_80104F90.c`: mml-coder's file, recorded) |
| 25 | `st19:Stg_entry_setup` (436 B) | none in 20,000 frames |
| 29 | `st1d:Stg_anim_start` (156 B) | `st1d:Subcity_step_spawn_rows_or_facing_tint` (164 B, `text_801108AC.c`) |

None of the new stops is on the swarm list. Next, smallest first: `st1d:Subcity_step_spawn_rows_or_facing_tint` (164), `st0c:Stg_entry_setup` (464, the three lines above), `st04:Stg_entry_setup` (484), `st17:Stg_anim_palette_step` (500), `st08:Stg_entry_setup` (500), `st1b:func_80100818` (520), `st1a:Stg_entry_setup` (532), `st09:Stg_entry_setup` (604), `st14:func_801044F8`, `st10:Stg_entry_setup`, `st02:func_80101CC0` (mml-coder5's file), `st0e:func_8010148C` (1,080 B).
