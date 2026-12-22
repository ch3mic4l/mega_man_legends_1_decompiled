# m7-ptrpass3 r1: +0x4E0 pointer candidates left FUNCTIONAL

Base `250478c8e`. Ruling of 2026-11-08: a typed sub-record pointer computed once and passed unchanged, without a cast, to at least two
calls. Passes counted as in m7-ptrpass1: the copies of `a1 = s1` in the asm, checked against the C calls. Every function below still
matches in its FUNCTIONAL body (`tools/diff.py --nonmatching`) and keeps it.

## Step 1, st19

`func_801137F0`, `func_80113350`, `func_80113874`, `func_801135FC`, `func_80113708` were already MATCHING on arrival (`4701e19d6`, m7-pairmacro1).

| Function | File | Passes | Why it stays |
| --- | --- | ---: | --- |
| `func_80113460` | `st19/script_actors.c` | 1 | one call: refused |
| `func_80113134` | `st19/script_actors.c` | 1 | one call: refused |
| `func_80113930` | `st19/script_actors.c` | 1 | one call: refused |
| `func_80113048` | `st19/script_actors.c` | 1 | one call: refused |
| `func_80114CC0` | `st19/group_actors.c` | 1 | one call: refused (twin of `func_80113048`) |
| `func_80114DAC` | `st19/group_actors.c` | 1 | one call: refused |

## Step 2, sweep

| Function | File | Passes | Why it stays |
| --- | --- | ---: | --- |
| `func_80109D18` | `st17/orbit_actor.c` | 1 C call (3 delay-slot copies, 1 `jal`) | one call: refused |
| `func_801029D4` | `st0d/boat_shop_scenes.c` | 2 | needs a typed cursor: the table type `StgFn3` passes `u8 *`, and its handlers (`func_80102AD4`, `func_80102B14`, `func_80102C00`, `func_80102F88`, `func_80103474`), a declaration in `st0d/near_actors_and_awards.c` and their functests would all be retyped. Not attempted here; the MATCHING sibling `func_80102068` shows the form (`StgInitA *`) |
| `func_80108668` | `st17/scene_text_groups.c` | 8 | the scene base stays in a register across calls for one field (`+0x10`): the 2026-11-09 refusal. It also has gotos into shared case bodies, which no ruling covers |
| `func_80109A58` | `st17/orbit_actor.c` | 11 | the scene base across calls for one field (`+0x10`): the 2026-11-09 refusal |

### Casts to two views (question for the user)

These pass the pointer through `(StgInitA *)t` and `(StgInitB *)t`, so the ruling (no cast at the pass) does not cover them. In `include/ovl/stgrec.h` the two views name disjoint bytes of the same 0x14-byte record (A: 0x00..0x07, 0x0C..0x0E; B: 0x08..0x0B, 0x0F..0x11), so one struct could replace both.

| Function | File | Passes | Other work the promotion needs |
| --- | --- | ---: | --- |
| `func_80107C38` | `st17/scene_text_groups.c` | 9 | +0x15C macro |
| `func_8010702C` | `st17/scene_text_groups.c` | 8 | +0x15C macro; `*(u16 *)t += 1`, whose comment says a field store moves the `D_800C4C58` load (not measured) |
| `func_80108040` | `st17/scene_text_groups.c` | 10 | +0x15C macro; scene fields |
| `func_80106B70` | `st17/group_06_scripts.c` | 10 | scene fields |
| `func_80109334` | `st17/orbit_actor.c` | 22 | +0x15C macro; scene fields |
| `func_801141F4` | `st19/group_actors.c` | 32 | the scene base holds one field across calls (2026-11-09 refusal), so it stays FUNCTIONAL even with one struct; `(u16 *)` stores |
| `func_801158C4` | `st19/group_actors.c` | 58 | as `func_801141F4` |

## r2: back to FUNCTIONAL after review

Total after r2: **7 MATCHING** (r1 reported 9): st17 `func_80109E5C`, `func_80109F28`, `func_80109FD4`, `func_8010A04C`, `func_8010A1B4`, `func_8010761C`; st06 `func_8011661C`. The two below still match in their FUNCTIONAL bodies and have their functests back.

| Function | File | Passes | Why it stays |
| --- | --- | ---: | --- |
| `func_80107970` | `st17/scene_text_groups.c` | 6 argument paths, 1 `jal` (`0x80107A84`) | awaits the merged-call-site ruling: the C has six calls, the asm one handler `jal` |
| `func_80108A28` | `st17/scene_text_groups.c` | 2 (one through the table `D_8011B844`) | typing question below: the `StgTabRec *` goes to `void *` parameters |

### Questions for the user

1. Merged call sites (`func_80107970`): does "at least two calls" count C calls whose argument paths the compiler merges onto one `jal`, or only `jal`s in the asm?
2. Cursor typing (`func_80108A28`): no one honest type covers the +0x4E0 record here. The handlers and the callee view it as `StgInitA` / `StgInitB` (`func_80108B28`, `func_80108BD4`, through `func_8010919C` / `func_801091C4`), `StgMsgCur` (`func_80108BD4`) and `StgScriptCur` (`func_801091EC`), and this function reads `f02` as `StgTabRec`. One struct needs the same merge as the "Casts to two views" question above and an edit of `include/ovl/stgrec.h`, which lane6 is changing. Should the views be merged into one cursor struct once lane6 has landed?

## Not taken this round

In a file on this task's skip list: st14 `func_8010F110` (`st14/boss_and_lake_group.c`, 2 passes). `st19` `func_80113548` and `func_8011327C` stay refused (2026-11-09).
