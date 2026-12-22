# m7-sweep93 (decomp lane, r1): hard log

Range base: `c62994cab` (HEAD at the start; master was already merged). Candidates: overlay `INCLUDE_ASM` functions up to 400 B from `tools/next.py --segment ovl-stage`,
then the relocation-masked family check over every `asm/us/ovl/*/nonmatchings/*/*.s` (a copy in another overlay is lane3's), then `git grep INCLUDE_ASM` on master, lane3, lane4,
lane6, swfix and farmhits, then `docs/hard*.md` and `docs/claims.md`. Ten functions were left; six are MATCHING (st1e `func_801007B8`, st06 `func_80107F24`, `func_8010EE38`,
`func_8011335C`, st14 `func_80100580`, st16 `func_80100F68`). The four below stay assembly. Each had a 10-minute farm permuter run (8 cores) on its best plain-C form.

### func_80104FE8 (`src/ovl/st19/near_actors_and_gun_foes.c`, 356 B)
Plain C: 12 differing lines, 344 B against 356 B. The target computes `(f346 & 7) * 10` twice (count kept in `v1`, result in `v0`); cc1 shares the product. Permuter best: score 40,
no score-0 hit. Stays assembly.

### func_8010358C (`src/ovl/st1a/main_gate_scenes.c`, 360 B)
Table-less state machine (switch on f05 with three cases, each calling the owner object's step at +4 of the object at +0xA4, then `func_8001EC0C`). Plain C: 19 differing lines,
344 B against 360 B (score 535): the target reloads `D_801396FC` after the call, cc1 reuses the register. The permuter found a score-0 form in 39 s, but it needs
`s32 *p = &D_801396FC;` at the top of the function, used in case 0 only: an address taken early to get a saved register, a scheduling device, not a conversion. Stays assembly.

### func_8012656C (`src/ovl/st05/stage_objects.c`, 388 B)
Plain C with the 10/20 join (`pad = f128 | f138` per arm): 24 differing lines, score 205, size equal; what differs is the register choice (`v0/v1/a0` for the pad halfwords and the
`li 0xa/0x14` constants) and the load order of `f138`. Permuter best: score 125, no score-0 hit. Stays assembly.

### func_80102864 (`src/ovl/st1d/stage_entry_and_path_actor.c`, 400 B)
Plain C: 25 differing lines, 408 B against 400 B (score 1740): the target does the `+1` on f0B and the `|= 0x80` on f0C in a different load/store order around the f44 and
+0x426 doublings (halfword `lhu`, not `lh`, so the two doublings go through `u16`). Permuter best: score 1000. Stays assembly.

## Not done, found on the way
- Everything below 268 B was already converted, hard-logged, claimed or a twin in another overlay; only these ten functions up to 400 B were open.
