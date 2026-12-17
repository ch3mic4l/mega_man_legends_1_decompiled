# m7-nearperm1 r1: eight near misses through the farm permuter (lane4)

Pool: the eight `near` rows of the 2026-11-19 triage. Figures are **differing lines / score** from `tools/diff.py --nonmatching`
(scratch, by name), then built / target size. Farm jobs ran `tools/permute_farm.py FUNC --time 28m --cores 8` (1680 s under
`timeout`; client deadline 1800 s, the first job 7200 s before the orchestrator's 21:10 note lifted the one-job cap). A farm score is the
permuter's own; a job with `rc=124` ran its full 1680 s without a zero.

**First job, caps (finding 2 of the r1 review).** The first job was `oignccha` (st00 `func_801129D4`, key `mml-pm-fc50a032bd0b4020-a1`,
white-box). Its effective caps: search timeout 1680 s (`pfjob.sh 1680`), farm job limit `-t` 1980 s (`farm status --json`: `time_s`
1980, which `tools/permute_farm.py` sets to the search time + 300 s), client deadline 7200 s. Terminal result: state `done`, exit 0,
started 21:03:57 and ended 21:31:57 (1680 s, the search timeout), best score 30. Its farm job limit was above 1,800 s. **Orchestrator's
waiver, 2026-11-19 22:55:** "the user lifted the farm limits at 21:10/21:40; the result stands." No rerun. (The other nine jobs had the
same 1680 s search timeout and the same 1980 s farm job limit, with the 1800 s client deadline.)

**No farm job for the two promoted rows (finding 1 of the r1 review).** **Orchestrator's waiver, 2026-11-19 22:55:** "The brief's 'one
bounded job per function after the hand pass' meant rows still above zero; a row that MATCHes by hand needs no permuter job." It covers
st1d `func_8010CF78` and main `func_800137D4`.

**Inherited figures (finding 3 of the r1 review).** Two figures in the `func_800177F8` row were measured before this task and are not
fresh tries: the `const` sentinel at 3 lines (`docs/hard/hard-m7-retry3a.md:27`) and the do-while at 5 / 315, 44 B
(`docs/hard/hard-m7-retry34b.md:11`). They are marked *inherited* in the row. Fresh measured hand forms in this task: 21 over the six rows
that stayed FUNCTIONAL (st11 4, `func_800177F8` 11, `func_8001782C` 4, `Bearing_step_toward_angle` 2), plus one form for each promoted row.

| Function | Baseline | Hand pass (measured forms) | Farm jobs (node, final score) | Disposition |
|---|---|---|---|---|
| st1d `func_8010CF78` | 1 / 5, 268 / 268 B (the one line is the absolute `j` target; same displacement) | the two `StgPos` lvalue reads over `SVECTOR` f180[1]/f180[2] replaced by `memcpy(&links[i]->pos, &rec->f180[i + 1], sizeof(links[i]->pos))` (defined: same 8-byte size, keeps the pad halfword; plain `memcpy` already in MATCHING st14 `text_8010CB98.c`): linked MATCH | none (matched by hand) | **MATCHING** `8fe940774` |
| main `func_800137D4` | 15 / 295, 188 / 188 B | support `func_801D8490`'s tail (`u32 buffer_index` read once, `addPrims(&db->ot[4], (Main_ordering_tables + buffer_index * 0x1000 + 0x1000) - 1, Main_ordering_tables + buffer_index * 0x1000)`): linked MATCH | none (matched by hand) | **MATCHING** `998cd7c01` |
| st00 `func_801129D4` | 6 / 80, 224 / 224 B (4 lines are address representations of `D_8011C940`/`D_8011C942`; the real gap is where `lbu f08` sits) | none new (the census rows cover the block and carry forms) | `oignccha` (white-box, nfs): 30. Its best moves `obj->f08 += 1` up after the z lookup: in tree 5 / 30. Not zero, and a read moved above independent stores with no call between is refused (2026-11-04) | FUNCTIONAL |
| st11 `func_80106D00` | 6 / 30, 260 / 260 B | the two cast word clears at +0x08/+0x0C as `STG_SET_BYTE_QUAD(rec->f08, rec->f09, rec->state, rec->f0B, 0, 0, 0, 0)` and `(rec->f0C .. rec->f0F)`: 6 / 30 (honest, ties); without the `(u32)(s32)` casts: 6 / 30; the 16.16 stores before the position copy: 38 / 1945; `&rec->f00` as the call argument: 6 / 30. The gap is the 16.16 stores' base, a0 where the target has s0 | `oitxemyo` (big-box, nfs) on the quad-macro form: no output (nothing below the start, 300 at the end) | FUNCTIONAL (body unchanged) |
| st17 `func_8010B68C` | 7 / 234, 280 / 280 B | none: the target stores no sixth argument for `func_80105530`, whose `flag` parameter is read (`text_801039E0.c`), so only the refused unprototyped-args call would match | `oivots2b` (white-box, nfs), for the record: 115 | FUNCTIONAL (rule: unprototyped-args) |
| main `func_800177F8` | 3 / 210, 40 / 40 B | *inherited* (`docs/hard/hard-m7-retry3a.md:27`): `const s32 clear_word` returned: 3 / 210; `s32 result` returned: 3 / 210; *inherited* (`docs/hard/hard-m7-retry34b.md:11`): `do`/`while (last != first++)` with `return result`: 5 / 315, 44 B; with a `goto done`: 6 / 320, 44 B; `break` + `result = 0`: 11 / 1180, 60 B; `while (*first == result)`: 10 / 970, 52 B (with `break`: 11 / 1180); `result` set to -1 and 0 inside the loop: 10 / 1480, 44 B; a separate `word` cursor: 3 / 210; a `value` load local: 3 / 210; `break` to `return 0`: 3 / 210; `for (;; first++)`: 10 / 970, 52 B; postincrement test: 10 / 450, 52 B | `oiu52pmo` (athos, nfs) on the BASE body: **0** after 24,112 iterations, rejected: `new_var2 = &*first` set once outside the loop and read after `first++` (always the first word; the stale-pointer zero of mainretry3 j431). `oiuzm1br` (big-box, nfs) on the `word` cursor form: **0** after 7,619 iterations, rejected: `new_var2 = *word` read once before the loop (also the first word only). Neither is equivalent C | FUNCTIONAL |
| main `func_8001782C` | 7 / 65, 52 / 52 B | split `c` temp: 7 / 65; one-statement `*dst = *dst & (ones ^ (*src & *dst))`: 7 / 55; indexed `for (i ...)`: 12 / 875, 60 B; `u32` with postincrement: 7 / 65. Register allocation only (t0/t1/a3 against v0/v1) | `oiuci1ft` (nfs, current form): cancelled at the orchestrator's 21:35 request (`farm cancel --wait`, confirmed stopped), resubmitted `--where local` as `oj5j68aj` (chris-box): 55. `oiv7fb4b` (big-box, nfs) on the 7 / 55 form: 55 | FUNCTIONAL |
| main `Bearing_step_toward_angle` | 8 / 105, 112 / 112 B | `r = arg2` after the turn reduction: 19 / 980, 116 B; a `d` local for the reduced difference and `(s16)r` in the first test: 8 / 105 | `oiuk5jtl` (nfs, current form): cancelled at the orchestrator's 21:35 request (confirmed stopped), resubmitted `--where local` as `oj5rywfq` (chris-box): 30. `oiveuqqy` (athos, nfs) on the `d` form: 30 (a `do { } while (0)` around the reduction; not zero) | FUNCTIONAL |

Two promoted (456 B); the six others keep their FUNCTIONAL bodies and registered functests.
