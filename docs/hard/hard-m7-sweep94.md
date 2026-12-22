# m7-sweep94 (decomp lane, r1): hard log

Range base: `238874cd9` (the master merge commit at the start). Candidates: overlay `INCLUDE_ASM` functions of 400-600 B, smallest first, still assembly on master and every lane
branch, not hard-logged, not in a claimed unit, no copy in another overlay (`tools/families.py`). Two are MATCHING (st1e `func_80100A90`, st03 `func_80101B70`). The nine below stay
assembly: each got plain-C variants within the time box (scores are `tools/diff.py` figures, lower is closer). The farm was saturated during this session: the five permuter runs
it was given produced no result (the 2400 s deadline cancelled them), so those figures are the plain-C ones.

### func_8010162C (`src/ovl/st0a/woods_scenes_and_hopper.c`, 452 B)
Six-case jump-table switch on f06. Best plain C: score 420, 456 B against 452 B, 25 differing lines. The target uses the `lhu`-loaded `D_8011B5FC` directly (no `andi`/`sra`) for the
`sh`, the `sll 16` and the `addiu -0x34`. `D_8011B5FC` is `s16` and signed in the MATCHING functions that use it, so it cannot be `u16`; a `u16`, `s16` or `s32` local gave the `andi`,
the `sra` or an extra `move`. Five variants, none under 420. No farm run.

### func_801114D0 (`src/ovl/st0a/shots_and_particles.c`, 432 B)
Best plain C: score 60, 2 differing lines. The target issues `lbu v0,0xb(s0)` right after `lhu v1,0x1e(s0)` and before `lhu a1,0x26(s0)`; the form that moves the load that way needs the
chained position stores and an early `radius` local (an order nothing in the logic explains). Five variants (60, 60, 60, 768, 1040). No farm run.

### func_80100BA4 (`src/ovl/st0d/boat_shop_scenes.c`, 432 B)
Plain C: score 1660, 404 B against 432 B. cc1 drops the empty `case 1:` from the switch tree, the f0D if/else constant lands in `s2`, and the store order differs. No farm run.

### func_80105F1C (`src/ovl/st08/near_actors.c`, 420 B)
Plain C: score 330, 416 B against 420 B, 7 differing lines: the registers of `&arg0->sub` and `&pos` are swapped, and the target has a `nop` delay slot at the `jal func_8001A050`.
No farm run.

### func_80118090 (`src/ovl/st05/paprika_and_talkers.c`, 412 B)
Best plain C: score 30, 3 differing lines (the placement of one `move s0,v0`). It needs a shaping alias (`tgt = &r->f180[0].vx`), which is a scheduling device, so it is not a conversion;
the alias-free form scores 60. Farm permuter (16 cores, 10 min): submitted, no result (cancelled at the 2400 s deadline, farm saturated).

### func_80123A64 (`src/ovl/st1a/boss_and_shots.c`, 412 B)
Plain C: score 590, 416 B against 412 B. Farm permuter: submitted, no result (farm saturated).

### func_8010DB28 (`src/ovl/st14/boss_and_lake_group.c`, 420 B)
Plain C: score 205, 416 B against 420 B; the next state is in `a2` where the target keeps it in `v0`. Farm permuter: submitted, no result (farm saturated).

### func_8010A54C (`src/ovl/st08/walkers_and_painter.c`, 420 B)
Plain C: score 2295, 428 B against 420 B. The target uses `s0`-`s3` only; the form here needs `s4` and a sign-extended copy. The sibling `func_8011CFE8` (st06, same routine with the table
`D_8012B23C`) was skipped for the same reason. Farm permuter: submitted, no result (farm saturated).

### func_80122A24 (`src/ovl/st1a/boss_and_shots.c`, 420 B)
Plain C: score 334, 23 differing lines. The frame is 0x38 against the target's 0x48 (an extra 0x10 of locals that nothing in the logic explains), and the tail `or` order and registers
differ. It needs `extern s16 D_80133160[];` in `include/ovl/st1a_decls.h`. Farm permuter: submitted, no result (farm saturated).

## Not done, found on the way
- `func_80100318` (st18, 432 B): soft-float double arithmetic.
- `func_8010FCD4` (st19 `sparks_and_particles.c`, 436 B): a packet writer of the same pattern as the demoted FUNCTIONAL siblings in st0b, st17, st0d and st0a.
- `func_8010720C` (st19 `text.c`, 440 B): `lwl`/`lwr` unaligned struct copies, m2c gives `M2C_ERROR`.
- Next in size order, untried: st05 `func_80117DFC` 456 B, st0a `func_80104740` 460 B, st08 `func_801082F0` 464 B, st02 `func_8010469C` 468 B, st1b `Stg_intro_step` 472 B, st13 `func_80110E1C` 472 B.
