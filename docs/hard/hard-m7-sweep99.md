# m7-sweep99 (decomp lane, r1): hard log

Range base: `758e65c2b`. Task: overlay functions of 1,200-1,500 B still `INCLUDE_ASM`, smallest first, not hard-logged or claimed on any lane branch, no copy in another
overlay. Result: **the band is exhausted; no function qualified, nothing was attempted** (no decompile, no permuter run).

Scan: every `INCLUDE_ASM` in `src/ovl/*/*.c` (711 of them, sizes from the `nonmatching NAME, 0xSIZE` header of its `.s`), 1,200-1,500 B. Nineteen entries; nine are plain
`INCLUDE_ASM`, ten sit in the `#else` of a `#ifdef NON_MATCHING` (FUNCTIONAL, so not "still INCLUDE_ASM"; lane4 re-promotes those). Filters checked on `master`, `decomp`, `lane3`,
`lane4`, `lane6`, `swfix`, `farmhits`, `sw29` and `sw29int` (`git grep` of `INCLUDE_ASM` / the definition in `src/*`, and of the name in `docs/hard*` and `docs/claims.md`).

| function | unit | size | why excluded |
|---|---|---|---|
| `func_80117F30` | st0b `lake_encounter` | 1,228 B | hard-logged (`docs/hard/hard-m7-swarm31.md`: 127 differing lines; the 0-line form needs a split read) |
| `func_801058E4` | st0b `scene_and_near_actors` | 1,252 B | swarm near-miss in `docs/hard.md`, claimed by `swfix` (`docs/claims.md`, m7-swfix4) |
| `func_80100920` | st1d `text` | 1,304 B | hard-logged (`docs/hard/hard-m7-swarm31.md`: 14 differing lines, 2 with a frame-pad local that devicelint D5 rejects) |
| `func_801099DC` | st0a `woods_boss` | 1,328 B | the 1,328 B family (4 copies: st0a, st0c, st10, st11); `docs/hard/hard-m7-families4.md`, `-families5.md`, `-families7.md`; a C copy is on `sw29` |
| `func_8010695C` | st0c `turning_and_leashed_actors` | 1,328 B | same family; `docs/hard/hard-m7-families14.md` (6 differing lines), claimed by `swfix` |
| `func_80106680` | st10 `npcs_and_shooters` | 1,328 B | same family; swarm near-miss in `docs/hard.md`, claimed by `swfix`; a C version is on `sw29` (not `sw29int`) |
| `func_80105298` | st11 `npcs_and_shooters` | 1,328 B | same family (copies in st0a, st0c, st10) |
| `func_80113E6C` | st05 `leashed_route_actors` | 1,388 B | hard-logged (`docs/hard/hard-m7-ovlbig1.md`: 17 gotos in m2c) |
| `func_8010E4C4` | st06 `contribution_dialogue` | 1,472 B | swarm near-miss in `docs/hard.md`, claimed by `swfix`; C version on `sw29` and `sw29int` |
| `func_80111810` | st00 `text_80111718` | 1,216 B | FUNCTIONAL; boot-rung function (D-M7), lane4 re-promotes |
| `func_801179AC` | st09 `tile_triggers_and_shootables` | 1,216 B | FUNCTIONAL; 1,216 B family (`docs/hard/hard-m7-families4.md`) |
| `func_8010918C` | st0e `switches_and_objects` | 1,216 B | FUNCTIONAL; same family |
| `func_80105088` | st13 `objects_and_actors` | 1,216 B | FUNCTIONAL; same family |
| `func_801012CC` | st14 `stage_objects` | 1,216 B | FUNCTIONAL; same family |
| `func_80124158` | st1a `quad_actors_shutters` | 1,216 B | FUNCTIONAL; same family |
| `func_801109A4` | st1d `key_door` | 1,216 B | FUNCTIONAL; same family |
| `func_80111D78` | st1d `key_door` | 1,248 B | FUNCTIONAL; swfix near-miss (m7-swfix5) |
| `func_8010CFF8` | st19 `awards_and_effects` | 1,408 B | FUNCTIONAL |
| `func_8011EFF8` | st05 `stage_objects` | 1,448 B | FUNCTIONAL |

The next band (1,500 B and up) belongs to lane6 (hard Opus functions) and to the main FUNCTIONALs lane3 has; it was not scanned.
