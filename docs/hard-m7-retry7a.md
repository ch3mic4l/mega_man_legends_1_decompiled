# m7-retry7a: lane4 stage FUNCTIONAL retries (r1, 2026-11-03)

Base: `44b24e6b18ee439bfa83661a322cf1144dabe418`. No master merge, as the brief requires.
Measured 72 FUNCTIONAL entries in the eleven primary files; the table records those baselines, not 72 new source-form attempts. Selection then favored near matches reopened by the 11-01/11-02 rulings. The 536 B family adds one free st08 copy outside that primary census. No secondary pool sweep was claimed.

Four functions became MATCHING: st06 `Stg_linked_slot_create` and the three-copy `Stg_stage_slots_create` family. Other bodies were retained. The original-byte check, rather than relocation-only diff figures, is the promotion gate.

## New forms and ruling evidence

- st06 `func_80119B78` (276 B): typed reciprocal peer words at +0x328, a real prototype matching the caller, explicit narrow argument locals, and unsigned bit shifting produce an exact match. The independent f04/f03 stores and the f56 read versus f58/f54 stores are covered by the 11-01/11-02 independent-order rulings. No raw pointer local is held for a later single use. The existing assembly-derived fixture and its registration were retained under the new symbol.
- `func_80129ACC` (st05), `func_80119EFC` (st06), `func_8010F024` (st08), 536 B each: ported one common typed form to all three free family copies. `const s8 *game_work` reads the named global address once, with no intervening call. This is the 11-02 mainrule1 exception, not D7 across a call. Making the pointer itself const gives 25 differing lines and 532/536 B in st06. The pointed-to bytes are read-only. All three final copies pass full PS1 byte identity. No other copy appears in the family census.
- st05 `func_8011B0B4` (792 B): removed the old parked state-5 value in scratch, then measured all 120 permutations of the five independent case-4 field assignments (f09/fAD/f56/f1C/f24). This combines the newly allowed read/store orders with device removal; it does not add carry temporaries. Best: 32 differing lines, score 725, 788/792 B. The committed device-bearing baseline remains 20 lines / score 440; no improvement was retained.

## Primary census

A zero-line baseline can still be a refused device. “Measured only” means no additional source form was selected in this bounded pass. Earlier records are pointers for the retained forms; they are not claims of new reruns.

| Overlay | Function | Target B | Baseline differing lines | Result / ruling | Earlier records |
| --- | --- | ---: | ---: | --- | --- |
| st0b | `func_80103858` | 104 | 0 | Unchanged FUNCTIONAL: single-use record pointer survives a call (D7); no new ruling angle. | `hard-m7-functd7.md`, `hard-m7-stageasm44.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md` |
| st14 | `func_8010E03C` | 116 | 0 | Unchanged FUNCTIONAL: single-use +0x500 pointer across calls remains D7. | `hard-m7-farmhits25.md`, `hard-m7-stageasm45.md`, `hard-m7-stageasm51.md`, `hard-m7-stageasm55.md` |
| st0b | `func_80104364` | 160 | 0 | Unchanged FUNCTIONAL: single-use record pointer survives a call (D7); no new ruling angle. | `hard-m7-functd7.md`, `hard-m7-stageasm44.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md` |
| st0b | `func_8010179C` | 200 | 0 | Unchanged FUNCTIONAL: delayed overlapping link read; prior six independent-store permutations exhausted. | `hard-m7-devsweep2.md`, `hard-m7-stageasm44.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md` |
| st00 | `func_80110070` | 244 | 0 | Unchanged FUNCTIONAL: 244 B family self-store/address device; no newly covered form. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stagefam4.md` |
| st05 | `func_80122764` | 244 | 0 | Unchanged FUNCTIONAL: 244 B family self-store/address device; no newly covered form. | `hard-m7-stageasm51.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stagefam4.md` |
| st06 | `func_8011DEA8` | 244 | 0 | Unchanged FUNCTIONAL: 244 B family self-store/address device; no newly covered form. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stagefam4.md` |
| st14 | `func_801107AC` | 244 | 0 | Unchanged FUNCTIONAL: 244 B family self-store/address device; no newly covered form. | `hard-m7-stageasm51.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stagefam4.md` |
| st14 | `func_8010E0B0` | 252 | 0 | Unchanged FUNCTIONAL: single-use +0x500 pointer across calls remains D7. | `hard-m7-farmhits23.md`, `hard-m7-stageasm45.md`, `hard-m7-stageasm55.md`, `hard-m7-stagefam7.md` |
| st0b | `func_8010295C` | 332 | 0 | Unchanged FUNCTIONAL: single-use record pointer survives a call (D7); no new ruling angle. | `hard-m7-devsweep2.md`, `hard-m7-stageasm44.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md` |
| st0b | `func_80107F78` | 364 | 0 | Unchanged FUNCTIONAL: one tail field after calls; D7, not two distinct fields. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stageasm56.md` |
| st19 | `func_80101B4C` | 364 | 0 | Unchanged FUNCTIONAL: same 364 B one-field tail family as st0b 80107F78; D7. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stageasm56.md` |
| st06 | `func_80117BF0` | 516 | 0 | Unchanged FUNCTIONAL: one-field +0x440 pointer and carry counter remain devices. | `hard-m7-devsweep2.md`, `hard-m7-stageasm39.md`, `hard-m7-stageasm47.md`, `hard-m7-stagesingle1.md` |
| st06 | `func_80119EFC` | 536 | 0 | MATCHING, 536 B; named-global-address ruling; all three free family copies ported. | `hard-m7-stageasm47.md`, `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stagefam2.md` |
| st05 | `func_8011CC64` | 440 | 1 | Unchanged FUNCTIONAL: one-line relocation gap hides an early flag pointer/device; prior honest form 29 lines. | `hard-m7-devsweep2.md`, `hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md` |
| st06 | `func_8010C0F4` | 280 | 2 | Unchanged FUNCTIONAL: delayed overlapping halfword store is dependent; retry2a family copies excluded. | `hard-m7-farmhits25.md`, `hard-m7-stageasm39.md`, `hard-m7-stageasm47.md`, `hard-m7-stagefam6.md` |
| st06 | `func_80119B78` | 276 | 3 | MATCHING, 276 B; typed peer word, prototype and narrow locals; independent store/read orders allowed. | `hard-m7-stageasm47.md`, `hard-m7-stageasm6.md`, `hard-m7-stagesingle1.md`, `hard-m7-swarm31.md` |
| st05 | `func_80121770` | 308 | 3 | Unchanged FUNCTIONAL: callee reads all eight probe bytes; fourth halfword cannot be dropped. | `hard-m7-stageasm53.md`, `hard-m7-stagefam2.md`, `hard-m7-sweep100.md`, `hard-m7-walkstops1.md` |
| st06 | `func_80108F6C` | 388 | 4 | Unchanged FUNCTIONAL: one subrecord field after calls; D7, shared with st11 80101218. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm56.md`, `hard-m7-stagefam3.md` |
| st11 | `func_80101218` | 388 | 4 | Unchanged FUNCTIONAL: one subrecord field after calls; D7, shared with st06 80108F6C. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm56.md`, `hard-m7-stagefam3.md` |
| st00 | `func_8010C35C` | 628 | 4 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-farmperm4.md`, `hard-m7-stageasm47.md`, `hard-m7-swfix14.md`, `hard.md` |
| st14 | `func_8010CDB0` | 1076 | 4 | Unchanged FUNCTIONAL: singlerule1 already measured product/read orders and local reuse; no repeated forms. | `hard-m7-stagefam8.md`, `hard-m7-stagesingle4.md`, `hard-m7-sweep100.md`, `hard-m7-sweep98.md` |
| st05 | `func_8011CE1C` | 368 | 5 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-devsweep3.md`, `hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md` |
| st02 | `func_80100B6C` | 292 | 6 | Unchanged FUNCTIONAL: one mask use does not satisfy the reused-mask ruling; early record read remains. | `hard-m7-farmhits25.md`, `hard-m7-stageasm45.md`, `hard-m7-stageasm51.md`, `hard-m7-stagesingle1.md` |
| st06 | `func_8011EEBC` | 760 | 6 | Unchanged FUNCTIONAL: remaining shift/register choice; prior farm hit parks 0xF without target-held register evidence. | `hard-m7-stageasm50.md`, `hard-m7-stagesingle1.md`, `hard-m7-sweep100.md`, `hard-ptrorder.md` |
| st0b | `func_801048FC` | 2076 | 6 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm50.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`, `hard.md` |
| st1a | `func_8011C260` | 868 | 7 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-devsweep2.md`, `hard-m7-farmhits25.md`, `hard-m7-stageasm42.md`, `hard-m7-stagesingle4.md` |
| st02 | `func_80100694` | 148 | 8 | Unchanged FUNCTIONAL: independent store orders and guard variants already logged; no new form selected. | `hard-m7-stageasm19.md`, `hard-m7-stageasm45.md`, `hard-m7-stageasm51.md`, `hard-m7-stagesingle1.md` |
| st06 | `func_8011C0CC` | 224 | 8 | Unchanged FUNCTIONAL: 224 B five-copy family; prior closer hit uses cancelling index operations. | `hard-m7-stageasm56.md`, `hard-m7-stageasm6.md`, `hard-m7-stagefam6.md`, `hard-m7-sweep91.md` |
| st1a | `func_80122DEC` | 436 | 8 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`, `hard-m7-stagefam1.md`, `hard-m7-swfixst1b.md` |
| st1a | `func_80122FA0` | 436 | 8 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`, `hard-m7-stagefam1.md`, `hard-m7-swfixst1b.md` |
| st1a | `func_80118270` | 108 | 9 | Unchanged FUNCTIONAL: prior zero-score forms use parked value or empty block; no newly allowed form. | `hard-m7-stageasm24.md`, `hard-m7-stageasm42.md`, `hard-m7-sweep92.md`, `hard-m7-swfixst1a.md` |
| st02 | `func_80100F88` | 332 | 10 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm51.md`, `hard-m7-stagesingle1.md`, `hard-m7-sw29.md`, `hard-m7-sweep88.md` |
| st02 | `func_80100524` | 360 | 10 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-sweep63.md`, `hard-m7-sweep69.md`, `hard-m7-swfix18.md`, `hard-ptrorder.md` |
| st0b | `func_801071D0` | 200 | 11 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm50.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`, `hard-m7-sweep86.md` |
| st19 | `func_80106238` | 616 | 12 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm47.md`, `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stagesingle3.md` |
| st1a | `func_80122268` | 480 | 13 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stagesingle4.md`, `hard-m7-sw29.md`, `hard-m7-sweep95.md`, `hard-m7-swfixst1a.md` |
| st00 | `func_8011085C` | 836 | 13 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stagebig1.md`, `hard-m7-stagefam4.md` |
| st11 | `func_801022CC` | 364 | 16 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm51.md`, `hard-m7-stageasm53.md`, `hard-m7-stageasm55.md`, `hard-m7-stageasm56.md` |
| st05 | `func_8011B0B4` | 792 | 20 | Unchanged FUNCTIONAL: 120 new independent case-4 orders with state-5 device removed; best 32 lines, score 725, 788/792 B. | `hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md`, `hard.md` |
| st06 | `func_8011CEB4` | 308 | 21 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm53.md`, `hard-m7-stageasm6.md`, `hard-m7-stagefam2.md`, `hard-m7-sweep100.md` |
| st1a | `func_80121ED4` | 300 | 22 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm24.md`, `hard-m7-stageasm42.md`, `hard-m7-stagesingle4.md`, `hard-m7-swfixst1a.md` |
| st0b | `func_80105DF4` | 748 | 23 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`, `hard-m7-swarm31.md`, `hard-ptrorder.md` |
| st05 | `func_80129ACC` | 536 | 24 | MATCHING, 536 B; named-global-address ruling; all three free family copies ported. | `hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stagefam2.md` |
| st19 | `St19_fire_muzzle` | 540 | 25 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm39.md`, `hard-m7-stageasm4.md`, `hard-m7-stageasm41.md`, `hard-m7-stageasm47.md` |
| st05 | `func_8012A16C` | 572 | 25 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm53.md`, `hard-m7-stageasm6.md`, `hard-m7-stageasmfam1.md`, `hard-m7-stagefam2.md` |
| st02 | `func_80101CC0` | 792 | 27 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-sweep66.md`, `hard-m7-sweep67.md`, `hard-m7-sweep70.md`, `hard-m7-swfix27.md` |
| st05 | `func_8011B534` | 956 | 27 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md`, `hard.md` |
| st0b | `func_801058E4` | 1252 | 27 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stagesingle2.md`, `hard-m7-sweep98.md`, `hard-m7-sweep99.md`, `hard.md` |
| st06 | `func_8011FC94` | 424 | 30 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm56.md`, `hard-m7-stageasm6.md`, `hard-m7-stagefam5.md`, `hard-m7-sweep100.md` |
| st1a | `func_80122A24` | 420 | 31 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stagesingle4.md`, `hard-m7-sw29.md`, `hard-m7-sweep94.md`, `hard-m7-swfixst1a.md` |
| st19 | `func_8010720C` | 440 | 31 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm47.md`, `hard-m7-stagesingle3.md`, `hard-m7-sw29.md`, `hard-m7-sweep94.md` |
| st00 | `func_8010D9A8` | 312 | 35 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm47.md`, `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stagefam6.md` |
| st00 | `func_8010E6E0` | 312 | 35 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm47.md`, `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stagefam6.md` |
| st1a | `func_8011C080` | 480 | 36 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stagesingle4.md`, `hard-m7-sweep100.md`, `hard-m7-sweep95.md`, `hard-m7-swfixst1a.md` |
| st00 | `func_8010C6B8` | 360 | 40 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-families3.md`, `hard-m7-stageasm47.md`, `hard-m7-stagefam6.md`, `hard-m7-swfix14.md` |
| st02 | `func_8010348C` | 360 | 42 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm45.md`, `hard-m7-stageasm51.md`, `hard-m7-stagesingle1.md`, `hard-ptrorder.md` |
| st05 | `func_80123878` | 424 | 45 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm53.md`, `hard-m7-stageasm56.md`, `hard-m7-stagefam5.md`, `hard-m7-sweep100.md` |
| st02 | `func_80102ADC` | 360 | 46 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm45.md`, `hard-m7-stageasm51.md`, `hard-m7-stagefam6.md`, `hard-m7-stagesingle1.md` |
| st1a | `func_80121968` | 684 | 52 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`, `hard-m7-stagesingle4.md`, `hard-m7-swfixst1b.md` |
| st1a | `func_80121C14` | 704 | 56 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`, `hard-m7-stagesingle4.md`, `hard-m7-swfixst1b.md` |
| st05 | `func_801214A0` | 720 | 59 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm6.md`, `hard-m7-stageasmfam1.md`, `hard-m7-stagefam2.md`, `hard-m7-sweep100.md` |
| st05 | `func_80125880` | 980 | 72 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-ovlbig3.md`, `hard-m7-stageasm33.md`, `hard-m7-stagesingle1.md`, `hard-m7-swarm31.md` |
| st05 | `func_8011D1E0` | 928 | 73 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm49.md`, `hard-m7-stageasm53.md`, `hard-m7-stagesingle1.md`, `hard.md` |
| st14 | `func_801115E0` | 772 | 75 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm55.md`, `hard-m7-stagebig1.md`, `hard-m7-stagefam5.md`, `hard-m7-sweep100.md` |
| st1a | `func_80120950` | 772 | 75 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm53.md`, `hard-m7-stagebig1.md`, `hard-m7-stagefam5.md`, `hard-m7-sweep100.md` |
| st05 | `func_8012478C` | 772 | 76 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm55.md`, `hard-m7-stagebig1.md`, `hard-m7-stagefam5.md`, `hard-m7-sweep100.md` |
| st1a | `func_801226E4` | 832 | 91 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-singlerule1.md`, `hard-m7-stageasm42.md`, `hard-m7-stagesingle4.md`, `hard-m7-sw29.md` |
| st06 | `Stg_actor_shadow_step` | 644 | 92 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm53.md`, `hard-m7-stageasm56.md`, `hard-m7-stagefam3.md`, `hard-m7-sweep100.md` |
| st11 | `func_801007CC` | 644 | 92 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm53.md`, `hard-m7-stageasm56.md`, `hard-m7-stagefam3.md`, `hard-m7-sweep100.md` |
| st1a | `func_8011BDD8` | 680 | 114 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm42.md`, `hard-m7-stageasm52.md`, `hard-m7-stagesingle4.md`, `hard-m7-swfixst1b.md` |
| st19 | `func_80104124` | 912 | 140 | Unchanged FUNCTIONAL; measured only, no new form selected in this bounded pass. | `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stagesingle3.md`, `hard-ptrorder.md` |

## Boundaries and exclusions

The free-file union was recalculated before every commit against `master...decomp`, `master...lane3`, `master...lane6`, `master...farmhits`, and `master...swfix`. All three edited stage files and the retained PC fixture remained free. st1a `text_80105278.c` is foreign and its mask candidates were not touched.

The brief’s retry2a functions, st16 80100A7C, st17/st1d Stg_entry_setup, the 456 B family, the 396 B empty-block family, main files and all explicit never-touch functions were excluded from source changes. retry2a’s current log was read from the main worktree because it is absent here. In particular, no source change was made to the excluded overlapping-store siblings of st06 8010C0F4.

No new permuter was started: the retained misses either have prior completed searches or no new legal matching angle; the bounded new field-order probe is recorded above. Existing full suites run only through the final task-scoped farm job. No unresolved ruling was used for a MATCHING promotion.
