# m7-devsweep3 (lane 4, r1, 2026-10-25): the device sweep's last findings

Continues `docs/hard-m7-devsweep1.md` and `docs/hard-m7-devsweep2.md`. Range base: the master merge `423a9d9c3`. Start: `devicelint --tree src` listed 12 findings (D7 4, D10 8):
the 11 of the devsweep2 "Not done" list, plus one new D7 from code merged since (`st1a:func_8011925C`). End: 0.

## Why the demotions had failed (item 1)

Two causes, neither a problem with the C:
- **Census**: `make check` failed in `tools/absrefs.py` ("a fixed address entered the code"): once the function is `INCLUDE_ASM` again, its asm carries `abs-sym.bss` sites (`lui/addiu %hi/%lo(D_800B51B0)` and the like) that the
  acknowledged list had lowered when the function became C. Fix: raise the counts in `config/shift_acknowledged.us.yaml` by exactly the new sites (the way `1b4ea75d7` did for a function sent back to `INCLUDE_ASM`).
  Not a decision gate: the sites are the ordinary kind (symbol with a fixed address, repaired by rebasing the symbol lists), each in the same commit as its function.
- **Link**: `func_80105DEC` (st00), `func_80109C94` (st09) and `func_8010C3D8` (st08) read their local initialisers (`SVECTOR origin = {0,0,0,0}`, `s16 sc[3]`) from rodata that the C used to emit: the asm names
  `D_801000CC`, `D_80100180`, `D_801001D8`, defined by nobody once the C is under `#ifdef NON_MATCHING`. Fix: a `const` definition of the same bytes (zeros, and st08's `{0x300, 0x240, 0x180}`; its tail word
  `D_801001DE` was already defined that way) in the `#else` branch, right behind the `INCLUDE_ASM` line; `make check` proves the rodata lands at the same address. (`configure.py --force-splat` does not write a rodata `.s` for these.)

## Table

For each function the plain form was tried first (`tools/diff.py`); every one leaves lines differing, so all ten are FUNCTIONAL (`NON_MATCHING` + `INCLUDE_ASM`, the C kept as the PC body; byte identity at `423a9d9c3` is the proof, no functest).

| function | unit | rule | the device | plain form tried | commit |
|---|---|---|---|---|---|
| func_800D8854 | shl_02 | D10 | the stores of the set-up in an order (table address last) that only fixes the register allocation | store order is the logic's own? no: sibling `func_801131C4` (st0a) stores in another order for the same result | 97dae947d |
| func_800D8988 | shl_0d | D7 | `sub = arg0 + 0xBC` taken first, used after a call, only to hold a saved register | `*((u8 *)arg0 + 0xBD)` instead: 19 lines differ, 212 vs 228 B | 8fc82f3e5 |
| func_80105DEC | st00 | D7, D10 | `to_origin = &origin` pointer kept in a saved register from the start | passing `&origin` directly: the comment's own figures | abfea74b1 |
| func_80109C94 | st09 | D7, D10 | the same twin | the same | 958e2b5d6 |
| func_8011CE1C | st05 | D10 | three raw stores, then three shifts read back from the record | the shift in each store: 31 lines differ, 340 vs 368 B | bb007141a |
| func_8010C3D8 | st08 | D10 | three identical `sc[f0D]` reads kept apart | `v.vz = v.vy = v.vx = sc[...]`: 14 lines differ, 168 vs 212 B | ff77eec7c |
| func_801131C4 | st0a | D10 | store order (table address after the two clears) that only fixes the allocation | no plain order exists: the sibling uses another | 2ac56900c |
| func_80115274 | st17 | D10 | the rotation stored z, x, y (x, y, z changes 12 lines) | the natural order | 0f04be5cf |
| func_801153D0 | st17 | D10 | the same twin | the same | 0f04be5cf |
| func_8011925C | st1a | D7 | `sub = h + 0x440` taken before the call, used at the end, for a saved register | the address at the use: 12 lines differ, 188 vs 196 B | 8b7caa1ae |

New from the merge (item 2): only `func_8011925C`; `devicelint --tree src` after the merge listed nothing else that was not already in the devsweep2 list.

## Addendum 1 (the devsweep2 r2 review P2)

Done first, in `321950391`; the rows are in `docs/hard-m7-devsweep2.md` ("Addendum 1"): `st03:func_801134F4` and the four `Stg_anim_palette_step` copies (st08, st0b, st17, st1d) are FUNCTIONAL again
(an intermediate halfword store); no other two-store site in `src/`.

## The farm's "no result" on j76 and j79 (item 3)

Both failed with `functest_farm: no result and no retry for: ... (job ? not in the records: no result)`, 6 functions of 48 each time (different functions in the two runs; j76 group `oqykk117`, j79 `ou208w42`).
The `?` and "not in the records" mean `retry_batches` found no `farm ls --json` record for those batches' ids (`[bNNN]`), so neither `lost` nor `out of memory` could be read, and a missing record is treated as hopeless
(only `lost` and OOM are retried). What the logs rule out: a timeout or OOM (the record would exist, with its reason), a node problem (the same 6 of 48 on two different runs, and the other 42 ran on all nodes). What they
cannot say: why the 6 records were absent. `farm ls` holds 201 records now and keeps the last 24 h; the j76/j79 runs' records are gone although they are younger than that, and the live run `ft-7fcc4381575c08e1` has 47 of 48
(`b028` absent), so records are dropped from the list while their runs are in flight, most likely when several 48-job runs and the permuter overlap (a cap on the list near 200 records is the fit, not proven). Suggestion
for the orchestrator, no tool change made: `retry_batches` could treat a batch with no record as `lost` and resubmit it once.
