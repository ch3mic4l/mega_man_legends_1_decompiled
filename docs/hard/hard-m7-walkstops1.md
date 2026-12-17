# m7-walkstops1 (decomp lane, r1): hard log

Range base `c3b6d0e9c` (the merge of master, `make check` green). The table is `tools/pc/walk_farm.py --stages 1-30 --seeds 1-16 --where any`
(480 walks, 36 stopped; the table file is `.team/walkstops1-table.md`, not in git). It names **8 stops**, all stage overlays, none in main. `tools/devicelint.py`
is not on master yet, so there is no devicelint result. No stop was covered by another lane's open claim.

| rank | walks | stop | size | what happened |
|---|---|---|---|---|
| 1 | 16 | `st14:Stg_test_flag529_scene_zero` | 60 B | MATCHING with retained functest (`st14_Stg_test_flag529_scene_zero.c`), promoted in m7-stageasm45; normal linked diff MATCH |
| 2 | 9 | `st0e:func_8010D9F8` | 520 B | FUNCTIONAL + functest (`st0e_func_8010D9F8.c`); 61 lines short as plain C (spark rows, `rand`, `rsin`/`rcos` loop) |
| 3 | 4 | `st1a:Stg_actor_init` | 300 B | FUNCTIONAL + functest (`st1a_Stg_actor_init.c`); 8 lines short (the `+0x358..` words land late); family with st09 `func_8010D5C0`, st14 `func_8010B714` |
| 4 | 2 | `st1a:func_80116874` | 316 B | FUNCTIONAL + functest (`st1a_func_80116874.c`); 16 lines short: the target forms `rec + 0x4E0` (`s1`) only after `func_801169B0`, in the delay slot of the branch on `f0C` |
| 5 | 2 | `st1a:MainGate_setup_area_1_intro` | 456 B | FUNCTIONAL + functest (`st1a_MainGate_setup_area_1_intro.c`); 1 line short (score 10, `addu at,v1,at` against `addu at,at,v1`), many index forms and 110,000 permuter iterations did not move it |
| 6 | 1 | `st0e:Stg_state_tint_step` | 272 B | **ASM, logged hard** (below) |
| 7 | 1 | `st12:func_80105DA0` | 472 B | **FUNCTIONAL + functest** (`st12_func_80105DA0.c`, which also runs st03 `Stg_intro_step`, the same asm); r1 had it MATCHING with st10 `Stg_intro_step`'s form (the always-0 `s16 turn` local and a state read ordered ahead of the player address), which the review ruled scheduling devices (r2). Plain form: 440 B against 472 B, 50 differing lines (the target keeps a register that is always 0 in `s2` across the calls, adds it to `f56` and tests it). Farm permuter 15 min x 8 cores: 121,985 iterations, best score 520, nothing at 0. Back to `INCLUDE_ASM`, so the walk's stop is covered only in the PC build (the C under `NON_MATCHING`) |
| 8 | 1 | `st05:func_80120AA4` | 656 B | **ASM, logged hard** (below) |

Functests: each has recording doubles for the callees (`ft_gen_hook`, `wraps.c`), a model of the asm on an image copy, a by-construction check and 13 to 15
model-only controls that must differ on at least three cases; the C was mutated (6 to 8 mutants per test) and every mutant was killed. New doubles:
`wraps.c`/`wraps.h` (`FTG_ST1A_*`, `FTG_3648C`, `FTG_F580`, `FTG_EAE8`, `FTG_EC0C`, `FTG_F070`) and the `FUNCTEST_OVL_DOUBLES` / `FUNCTEST_GEN_WRAPS` entries in `tools/pc/configure_pc.py`.

## Hard

- **`st0e:Stg_state_tint_step`** (272 B, stage 14, 1 seed). The handler runs `D_80110348[state]`, then for `f03 == 2` ramps a 5-5-5 colour (`b` first, then `r`/`g` by 4 at the cap) into the halfword `f15E`
  (`| ~0x7FFF`, masked back at the cap) or counts `f387` down and clears the colour. Best plain form: **17 differing lines**, the target loads the three colour bytes early and
  hoists the halfword store, and the constant `-0x8000` folds to `0x8000` in a `u16` field. A typed local view with separate `u8` members (no second pointer, which costs a saved register)
  got the register set right. Farm permuter 15 min x 8 cores: 127,000 iterations, best score 235, nothing at 0. The attempt is in the lane's scratchpad only; the tree has `INCLUDE_ASM`.
  Next: a FUNCTIONAL with a functest (doubles: none beyond the state table's handlers), or another form of the `f15E` composition.
- **`st05:func_80120AA4`** (656 B, stage 29, 1 seed). A spawn-init of a record from the row `D_801320CC[f0C] + f0D * 8` (the row pointer is reloaded at every use: write `PS1_P(u8, arg0->fD0 + arg0->f0D * 8)[k]` each time).
  Best form: **40 differing lines, 660 B against 656 B** (score 1530 in `diff.py`): `pos`/`fix`/`rot` through `arg0` fields (`pos.y << 16` re-read as the target does), the motion copies (`fix2`, `pos2`, `rot2`) through
  `StgMove`, `fD9 = fD8 = ...` in that order, `fDC` before `fDB`/`f78`, `f03` before `fB4`. What stays off: the scheduling of the `f00 |= 2` read against the second table load (the target loads `f00` after storing `fD0`), where
  the stores of `pos.y`, `rot.x` and `fix.y` fall, and the register for `0x808080` (`a2` against `v0`). The `func_80121770` prototype has to move above the function (it was declared below it; `extentlint` check 7).
  Farm permuter 20 min x 8 cores: 157,000 iterations, 5,071 errors, best score 760 of 1570, nothing at 0. The attempt is in the lane's scratchpad only; the tree has `INCLUDE_ASM`.
  A FUNCTIONAL needs a functest with a stand-in for `func_80121770` (asm in the overlay: a strong stand-in written by hand in `wraps.c`, as `st05__func_8010B5BC`), `func_8004920C` (`ft_hook`), `RotMatrix` and `ScaleMatrix`.

## r2: the review's device finding (`st12:func_80105DA0`, st03 `Stg_intro_step`)

The walkstops1 review (finding 1, P2) ruled the r1 MATCHING form of both a scheduling device: `s16 turn = 0` parked in a local (added to `f56`, tested `== 0`) and the state read placed ahead of the player address
only to schedule the load. A sibling with the same form (st10 `Stg_intro_step`, master) is no exemption; it is not touched here (lane 4's device sweep owns it).
The plain form (`f56 &= 0xFFF; if (Camera_is_blending() == 0) ...`, the switch on `arg0->f09`) already gets the load order right (`lbu v1,9(s0)` ahead of the `lui s1`); what it lacks is the constant register: **440 B against 472 B, 50 differing lines**
(the extra save/restore of `s2`, the `addu`/`sll`/`bnez` on it, and the shifted rodata labels). One farm permuter run (15 min x 8 cores, job on white-box): 121,985 iterations, best score 520, nothing at 0.
Both functions went back to `INCLUDE_ASM` (`make check` byte-identical, never on master), which is why they are FUNCTIONAL, not MATCHING: the PS1 build runs the asm (a walk of the PS1 build would stop there again), the PC build runs the C under `NON_MATCHING`, so the PC walk does not. One functest (`src/pc/functest/st12_func_80105DA0.c`: a model of the asm on a ps1ram image, 19 model-only controls, 1,600 cases per overlay, six hand mutants killed in both overlays, one in st03 alone).
New double: `ft_hook_camera_end_restore` (`wraps.h`/`wraps.c`, `Camera_move_end_scene_restore` in `FUNCTEST_GEN_WRAPS`), a hook of its own because other tests run that routine for real.
