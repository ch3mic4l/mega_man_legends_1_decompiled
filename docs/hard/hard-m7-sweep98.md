# m7-sweep98 (decomp lane, r1): hard log

Range base: `42eb34562`. Task: overlay functions of 1,000-1,200 B still `INCLUDE_ASM`, smallest first, not hard-logged on any lane branch, unclaimed, no copy in another
overlay. Result: **the band is exhausted; no function qualified, nothing was attempted** (no decompile, no permuter run).

Scan: every `INCLUDE_ASM` in `src/ovl/*/*.c` (711 of them, sizes from the `nonmatching NAME, 0xSIZE` header of its `.s`), 1,000-1,200 B. Thirteen entries; four are plain
`INCLUDE_ASM`, nine sit in the `#else` of a `#ifdef NON_MATCHING` (FUNCTIONAL, so not "still INCLUDE_ASM"; lane4 re-promotes those).

| function | unit | size | why excluded |
|---|---|---|---|
| `func_801177D0` | st06 `flyers_and_routes` | 1,056 B | hard-logged (`docs/hard.md`); a C copy is on `sw29` |
| `func_80108040` | st0d `near_actors_and_awards` | 1,064 B | hard-logged (`docs/hard/hard-m7-devsweep2.md`); copies in st08 and st17 (C), C on `sw29` |
| `func_8010CDB0` | st14 `boss_and_lake_group` | 1,076 B | a C copy in st06 `roaming_npcs`; logged in `docs/hard/hard-m7-ovlbig1.md` |
| `func_80115C24` | st17 `air_battle_timeline` | 1,096 B | hard-logged (`docs/hard.md`: 37 differing lines, score 1385) |
| `func_80119320` | st1a `foe_combat` | 1,012 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep1.md`, `hard-m7-swfix26.md`) |
| `func_800D8854` | shl_02 | 1,016 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`, `-devsweep3.md`: D10 store order) |
| `func_801131C4` | st0a `shots_and_particles` | 1,032 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep3.md`: D10) |
| `func_801076F8` | st11 `npcs_and_shooters` | 1,032 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`) |
| `func_801128C4` | st17 `point_actors_shots` | 1,032 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`) |
| `func_8010A13C` | st09 `ground_objects` | 1,080 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`) |
| `func_8010CBD4` | st1a `ground_actors` | 1,080 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`, `hard-m7-swfix7.md`) |
| `func_8012AB24` | st05 `tossed_object` | 1,148 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`) |
| `func_801139EC` | st05 `companion_attackers` | 1,152 B | FUNCTIONAL; hard-logged (`hard-m7-devsweep2.md`) |

Next band by size (plain `INCLUDE_ASM`, not checked against the filters): 1,228 B `st0b:func_80117F30`, 1,252 B `st0b:func_801058E4`, 1,304 B `st1d:func_80100920`,
1,328 B `st0a:func_801099DC`, `st0c:func_8010695C`, `st10:func_80106680`, `st11:func_80105298`, 1,388 B `st05:func_80113E6C`.
