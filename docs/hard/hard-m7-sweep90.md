# m7-sweep90 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`5dc09dfc3`, `make check` green). Candidates came from an `INCLUDE_ASM` census (99 overlay functions up to
400 B, no identical copy in another overlay, not hard-logged, unclaimed by another lane or lane branch, smallest first).

Converted: see `git log 5dc09dfc3..HEAD`. Addendum 1 (the sweep89 review) first: st1a `func_801022DC` back to `INCLUDE_ASM` (no in-extent form of the
`rand() & 7` index that matches), the st04/st09 inner dispatches retyped to `StgRec *`, the st0d/st19 narrow counters carry the asm evidence (D9).
The sweep89 farm permuter hit for st0c `func_80100A40` became a device-free conversion; the other three sweep89 jobs gave nothing plain (below).

## Left as `INCLUDE_ASM`

| Function | Unit | Best plain form | What differs |
|---|---|---|---|
| func_8010453C | st07/attract_demo | best farm score 850, only with devices (352 B vs 356 B plain, score 2036) | the target re-materialises the 0x1000 constant for the second matrix block; every closer form parks it in a saved register |
| func_801DB800 | support/support_screen | best farm score 10, only with an empty `do { } while (0)` | plain: 8 differing lines (score 315), the original loads `D_800C1B61` once into a0, mine hoists it into a1 |
| func_80100BD0 | st17/stage_entry_and_health_hits | best farm score 170, only with early-address and pad forms | plain: 22 differing lines (score 1510), register allocation of the stride-8 loop |
| func_8010D928 | st13/objects_and_actors | not attempted | the symbol split cuts the function in two: needs a splat fix first |
| func_80113324 | st0b/effects_and_shots | 36 differing lines plain | statement order and the early address of the sub-record; farm permuter job `otrm99xa` submitted (queue) |
| func_80114CC0 | st19/group_actors | 228 B vs 236 B, score 639 | matches only with an early address for a saved register (device); not committed |
| func_80113EC8 | st17/point_actors_shots | 18 differing lines, score 1315 (244 B vs 248 B) | the target loads and increments f0D/f0F into a3/t0 before the colour sum and orders the `0xC0000` / `0xC00` shifts differently; five forms tried; farm permuter job `otv46wqr` submitted (queue) |
| func_80111E44 | st1a/ground_actors | 6 differing lines, score 30 | matches only with the z copy written before the y copy (`fix.z = fix2.z = pos.z << 16` before the y line), the target stores in x, y, z order: a statement order nothing explains, so not committed |
| func_801109C0 | st19/cutscene_cues | MATCH with `func_8001A050(0x90, (StgPos *)&D_800B55E8)` | that call reads 8 bytes over the `s16 D_800B55E8` scalar (extentlint EXTENT hit; the `/* PS1-layout */` tag does not waive it); the lint-clean `&pl->savedPos` compiles to `addiu a1,s0,0x438` (7 differing lines, 240 B vs 248 B). Needs `D_800B55E8..` declared as one `StgPos` in every unit that names it. Converted once, then restored to `INCLUDE_ASM` before review |
| func_80129714 | st1a/effects | not attempted | nine-entry primitive loop whose asm keeps the constant 0 and five more constants in saved registers (`or s6`): needs parked-constant locals |

Any farm permuter result that arrives after this task is picked up by a later one.
