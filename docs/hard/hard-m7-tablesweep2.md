# m7-tablesweep2: handlers of unresolved tables agree with each other

Task m7-tablesweep2 (lane 4, 2026-10-26), after m7-tablesweep1 (`docs/hard/hard-m7-tablesweep1.md`). tablesweep1 retyped every C handler to the type its table is *called* through. A table with no resolved call (the call is in asm, in a script interpreter or in another overlay) was out of its reach, so its handlers could still disagree with each other, and at most one type is right. `tools/tablecheck.py --consensus` checks that; this sweep retypes the minority side. Range base: 054e606ee (master merged into `lane4`).

## Census of the unresolved tables (after the merge, base 054e606ee)

**79 tables, 319 C functions** in 44 units (the task text said 87 / 340 before master's tablesweep1 and later work). One reason per table; the first column letter is the class. Class counts: A 53, B 6, C 2, D 7, E 4, F 3, G 4.

- **A** asm caller: the dispatch is in a function still INCLUDE_ASM, so there is no C call to type against.
- **B** installed into a record field (`PS1_A(table)` or `slot->fn = table[i]`) and run by a script interpreter or by main through a pointer type the C never names for this table.
- **C** the table is reached as a neighbour symbol plus an offset, so the call's base symbol is another one.
- **D** a descriptor record, not a pure handler table (see 'Mixed by design').
- **E** passed to the loader `func_8001F20C`, which stores it and dispatches in asm.
- **F** indexed by a computed value or stored through a field the call check cannot follow.
- **G** no referrer in the unit's C or asm (reached from another unit or from a script).
- An **H** mark means the table's handlers are also called from another overlay's C (st00 D_8011C054 from st0b, st02 St02_sequence_d_triggers from st18, st05 D_80130638 from st1a, st17 D_8011C0C0 and D_8011C204 from st0b, st1a D_80131B9C from st05, st1d D_80114A94 from st10); those calls type the handler there, and tablecheck binds it.

| unit | table | C functions | class |
|---|---|---:|---|
| st00 | D_8011C028 | 3 | A |
| st00 | D_8011C054 | 2 | A H |
| st00 | D_8011C068 | 8 | A |
| st00 | D_8011C86C | 2 | A |
| st01 | D_80100F7C | 1 | B |
| st02 | D_801078D0 | 4 | B H |
| st02 | D_80107B54 | 1 | G |
| st03 | D_80116870 | 18 | C |
| st03 | D_80117380 | 2 | D |
| st03 | D_8011C69C | 1 | G |
| st04 | D_8010BFCC | 1 | B |
| st04 | D_8010BFD8 | 1 | B |
| st05 | D_80130638 | 12 | B H |
| st05 | D_80130668 | 1 | F |
| st05 | D_80130B48 | 6 | C |
| st05 | D_801321E8 | 2 | D |
| st05 | D_801323C0 | 3 | A |
| st06 | D_80123188 | 3 | F |
| st06 | D_801238A4 | 4 | G |
| st06 | St06_shadow_handlers | 5 | A |
| st06 | D_8012B87C | 2 | D |
| st07 | D_80106C08 | 3 | A |
| st08 | D_8011402C | 2 | D |
| st09 | D_8011DD7C | 1 | B |
| st09 | D_8011E04C | 5 | A |
| st09 | D_8011E4C0 | 5 | A |
| st0a | St0a_shadow_handlers | 5 | A |
| st0a | D_80116154 | 5 | A |
| st0a | D_80116168 | 3 | A |
| st0a | D_80116530 | 2 | A |
| st0b | D_8011AB24 | 3 | A |
| st0b | D_8011AB30 | 1 | A |
| st0b | D_8011AB40 | 2 | A |
| st0b | D_8011B4A8 | 5 | A |
| st0b | D_8011BBB0 | 2 | A |
| st0c | St0c_shadow_handlers | 5 | A |
| st0c | D_8010D730 | 2 | D |
| st0e | D_80110348 | 5 | A |
| st0e | D_801103B0 | 5 | A |
| st0e | D_80110414 | 6 | A |
| st0e | D_8011068C | 3 | A |
| st0e | D_80110C78 | 2 | A |
| st10 | St10_shadow_handlers | 5 | A |
| st10 | D_8011487C | 2 | A |
| st11 | St11_shadow_handlers | 5 | A |
| st11 | D_8010A450 | 2 | A |
| st12 | D_801093FC | 3 | A |
| st12 | D_8010940C | 3 | A |
| st12 | D_80109420 | 2 | A |
| st12 | D_80109428 | 2 | A |
| st13 | D_80117518 | 7 | A |
| st14 | D_80115B84 | 5 | A |
| st15 | D_80102A78 | 11 | E |
| st17 | D_8011AEE8 | 1 | A |
| st17 | D_8011C0C0 | 2 | A H |
| st17 | D_8011C204 | 2 | A H |
| st19 | D_80117B48 | 1 | A |
| st19 | D_80117B50 | 7 | A |
| st19 | D_80117ECC | 8 | A |
| st19 | D_80118190 | 2 | A |
| st19 | D_80118198 | 2 | D |
| st19 | D_80119D68 | 1 | A |
| st1a | D_80131B9C | 9 | A H |
| st1a | D_80131DC8 | 4 | A |
| st1a | D_80131E5C | 8 | A |
| st1a | D_801326D8 | 2 | A |
| st1a | D_80132EF0 | 6 | A |
| st1a | D_801331B4 | 1 | F |
| st1b | D_8010C560 | 1 | G |
| st1b | D_8010DD68 | 11 | E |
| st1b | D_8010DF28 | 5 | E |
| st1b | D_8010EA90 | 2 | D |
| st1c | D_80104234 | 9 | A |
| st1d | D_80114A74 | 1 | A |
| st1d | D_80114A94 | 3 | A H |
| st1d | D_80114C7C | 3 | A |
| st1d | D_80114D00 | 5 | A |
| st1d | D_80114D30 | 3 | A |
| st1e | D_8010496C | 19 | E |

## Consensus findings before and after

`tablecheck --consensus` over all 44 units: **28 findings before** (one per minority handler) and **7 after the first round**; r2 retyped those 7 (section below), leaving **1** (the st00 finding that arrived with master, 8 at the r2 start); no table gained or lost its "unresolved" status (79 before, 79 after: this sweep makes the handlers agree, it does not find the callers). Fixed, one commit per unit, `make check` byte-identical each: st02 St02_sequence_d_triggers, st07 D_80106C08, st09 D_8011E04C, st0a D_80116154 and D_80116168, st0b D_8011BBB0, st0e D_80110348 and D_8011068C, st12 D_801093FC and D_80109428, st14 D_80115B84, st1d D_80114A94 and D_80114D00, st05 D_80130638. Where a handler also sits in a resolved table the resolved table's type wins (st0b func_80111A9C stayed). Where the typed form did not match, a `(T *)h` cast at entry or at use (tagged `PS1-layout`, with the formlint figures) kept it MATCHING; no function went FUNCTIONAL.

## The 7 descriptor tables: resolved in r2

The review of this sweep (P2) asked for evidence before treating these seven findings as intentional: different callback roles do not establish different argument records, and the sweep had none. r2 traced the consumer of each table. The symbol is not a separate descriptor: it is the effect table (`D_xxxx`, the dispatcher's table) plus 0x34, so its first word is **entry 13 (the release wrapper)** and its second word **entry 14 (the step)**. One call site in the unit dispatches every entry with the same object, `PS1_FN(StgFxFn | StgFn, table[arg0->f3])(arg0)`, so the wrapper's `u8 *` was only a byte view of the object `StgRec *`, as in st12 (95e1fff9b). Each wrapper is now `void F(StgRec *arg0) { func_800318D8((u8 *)arg0); }`, with its prototypes retyped; no function went FUNCTIONAL, and `make check` was byte-identical for each commit.

| unit | table (effect table / descriptor symbol) | consumer (the dispatcher) | step (entry 14) | wrapper (entry 13) | outcome |
|---|---|---|---|---|---|
| st03 | D_8011734C / D_80117380 | text_8010EC54.c `func_80110BEC` | func_80111EBC | func_80111F78 | retyped `StgRec *` |
| st05 | D_801321B4 / D_801321E8 | stage_objects.c `D_801321B4[arg0->f3]` | func_801243B8 | func_80124474 | retyped `StgRec *` |
| st06 | D_8012B848 / D_8012B87C | flyers_and_routes.c `func_8011F504` | func_801207D4 | func_80120890 | retyped `StgRec *` |
| st08 | D_80113FF8 / D_8011402C | walkers_and_painter.c | func_8010BBE0 | func_8010BC9C | retyped `StgRec *` |
| st0c | D_8010D6FC / D_8010D730 | turning_and_leashed_actors.c | func_8010A4B4 | func_8010A570 | retyped `StgRec *` |
| st19 | D_80118164 / D_80118198 | proximity_actor_shots.c | func_8010C18C | func_8010C248 | retyped `StgRec *` |
| st1b | D_8010EA5C / D_8010EA90 | route_actor.c | func_8010AEC0 | func_8010AF7C | retyped `StgRec *` |

A caveat the check cannot remove: `tablecheck --consensus` checks **agreement only**. A table whose handlers all share one wrong type passes it, so a clean consensus is not evidence that the type is right; the call site (the consumer traced above, or `tablecheck`'s call check once the table is resolved) is.

## `tablecheck --consensus` in the default run

Not enabled by default: it adds about 10 s to a full run and exits 1 while a finding stands (one stands today: st00 `func_80110854` in D_8011C86C, a `void (void)` definition among `StgRec *` handlers, not part of this sweep). It can join `make pc-check` once that is fixed. It checks agreement only (see above).
