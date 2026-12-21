# m7-retry7b: lane4 stage FUNCTIONAL retries (r1, 2026-11-03)

Base: `56e077e9eb8e3c91d47f9eead9bc5de4279f0224`. No master merge.
Two free shot-initializer copies become MATCHING. The same defined arithmetic is ported to the existing MATCHING st05/st10 copies; all other production bodies remain unchanged.

## Selection and scope

The eleven retry7a pool files and their 69 remaining entries were screened against `hard-m7-retry7a.md` and its cited histories; those measured baselines and logged forms are not claimed as new retries. D7 pointers, self-stores, early reads/addresses, carry locals and unsupported frame gaps remain refused. In particular st02 `func_80100B6C` has only one mask use; the new reused-mask exception does not apply. The st1a mask candidates are in foreign `finale_scene.c`. Explicit brief exclusions remain untouched.

The five secondary files actually contain 16 FUNCTIONAL entries (st11 seven, st12 two, st0a four plus one, st0b two), rather than the brief's parenthetical counts. All 16 were freshly compiled with `tools/diff.py FUNC --unit UNIT --nonmatching`; the table records measurements, not 16 new forms. Earlier forms/permuters were not replayed. No new permuter was justified for a previously searched near miss.

## Shot family: new form and byte proof

The old demotion cited the order of distinct clears/table-address/flag stores, and the scale-vector y/z/x initialization. The 11-01 ruling permits independent stores to distinct fields with no read or call between them. The table address is a symbol address, not an intervening memory read. No single-use saved pointer, carry local, self-store or artificial frame slot is introduced. The typed matrix pointer is passed to three matrix operations.

The bodies also change: convert each vector component to u32 before multiplying, so the product wraps as a PS1 word before the logical shift; convert the fixed-point position to u32 before adding the signed-halfword velocity product, so position advancement wraps without signed overflow. This is executable defined-C work, not merely deleting old device comments. All four free functions are 1032 B and pass the linked full-disc byte comparison. Scratch --nonmatching baselines reported 14 relocation/context lines each, not substantive instruction differences.

The st11 assembly-derived fixture is retained, with a third matrix-output vector containing signed word extremes and an edge starting-position pair to exercise modular addition. Its oracle continues to compute word products via shift/add/subtract and extracts signed-halfword velocities; the 240 cases check record bytes and library/overlay call boundaries, not GTE mathematics. The existing registry entry remains stable; the production symbol reference follows the naming pass. st0a byte identity is the equivalence proof; no new duplicate fixture is claimed.

| Overlay | Original entry | Disposition |
| --- | --- | --- |
| st05 | Stg_shot_init (80126990) | Existing MATCHING; same defined word arithmetic ported, bytes retained |
| st0a | func_801131C4 | Free: promoted and named Stg_shot_init |
| st0c | func_8010A5E0 | Existing MATCHING, foreign lane6 route_and_facing_actors.c, untouched |
| st10 | func_8010AF9C | Existing MATCHING; same defined arithmetic ported and named Stg_shot_init, bytes retained |
| st11 | func_801076F8 | Free: promoted and named Stg_shot_init |
| st17 | func_801128C4 | Became foreign lane3 point_actors_shots.c at the first pre-commit ownership refresh; scratch port restored, no retained edits |

Ownership is re-read from `master...decomp`, `master...lane3`, `master...lane6`, `master...farmhits`, and `master...swfix` before every commit. The initial st17 port passed byte identity but is not part of this range. The four remaining free copies (two promotions and two existing matches) are the complete retained port.

## Secondary census

Sizes are current/target. A zero-line FUNCTIONAL baseline is not permission to promote a device. Rows marked unchanged received no new committed source form.

| Overlay | Function | Fresh baseline | Result and prior-attempt boundary |
| --- | --- | --- | --- |
| st11 | `func_80105298` | 182 differing lines, size 1216 vs 1328 bytes (score 5299) | Unchanged FUNCTIONAL; turn/vector call setup, 1328 B path. Prior typed/inlined bridge failed (`hard-m7-famport4.md`); no new applicable mask or frame ruling. |
| st11 | `func_801058E8` | 255 differing lines, size 1248 vs 804 bytes (score 16340) | Unchanged FUNCTIONAL; camera turn/copy setup. Prior signed first-halfword forms and two-turn-call audit in `hard-m7-famport3.md` / `hard-m7-famport4.md`. |
| st11 | `func_80106558` | 27 differing lines, size 352 vs 316 bytes (score 2745) | Unchanged FUNCTIONAL; defined flag-word copy retained, clears/call scheduling remains (`hard-m7-famport4.md`). Broad/named clears already rejected. |
| st11 | `func_80106964` | 142 differing lines, size 832 vs 716 bytes (score 9755) | Unchanged FUNCTIONAL; attack vector copies and call setup. Prior semantic scopes and copy bridges logged in `hard-m7-famport4.md`. |
| st11 | `func_80106D00` | 16 differing lines, size 276 vs 260 bytes (score 1045) | Unchanged FUNCTIONAL; two position copies plus real byte-reset loop. Named-byte/memset/zero-image variants already rejected (`hard-m7-famport4.md`); no new device-free reset form. |
| st11 | `func_80106E04` | 109 differing lines, size 512 vs 456 bytes (score 5614) | Unchanged FUNCTIONAL; pitch packing/call setup. Typed subrecord reused for read/write worsened to 119 lines in `hard-m7-famport4.md`; not repeated. |
| st11 | `func_801076F8` | 14 differing lines (score 70) | MATCHING, 0 / 1032 B linked; defined unsigned word products and position advances; independent-store ruling 11-01. Named Stg_shot_init. |
| st12 | `func_80105DA0` | 50 differing lines, size 440 vs 472 bytes (score 1073) | Unchanged FUNCTIONAL; zero local held for field additions remains a device in the matching sibling (`hard-m7-stagefam5.md`). A one-use/zero addition is not the new reused-mask exception. |
| st12 | `func_80106F28` | 44 differing lines, size 436 vs 424 bytes (score 1952) | Unchanged FUNCTIONAL; copy/call setup and frame gap. No single original sibling supplied for the unused aggregate (`hard-m7-stagefam5.md`); prior permuters not repeated. |
| st0a | `func_80110AC4` | 172 differing lines, size 688 vs 668 bytes (score 12825) | Unchanged FUNCTIONAL; shot-family movement/copy scheduling (`hard-m7-stagefam7.md`, `hard-m7-famport4.md`), no new device-free form. |
| st0a | `func_80110D60` | 175 differing lines, size 712 vs 764 bytes (score 12246) | Unchanged FUNCTIONAL; 764 B shot step, retained defined vector copies and call setup (`hard-m7-stagefam7.md`, `hard-m7-famport4.md`). |
| st0a | `func_80112638` | 38 differing lines, size 220 vs 244 bytes (score 1605) | Unchanged FUNCTIONAL; self-store needed for historical zero form (D2). Independent-store ruling does not permit a self-store. |
| st0a | `func_801131C4` | 14 differing lines (score 70) | MATCHING, 0 / 1032 B linked; defined unsigned word products and position advances; independent-store ruling 11-01. Named Stg_shot_init. |
| st0a | `func_801056F0` | MATCH | Unchanged FUNCTIONAL despite measured zero; one-use tail pointer survives rand calls (D7). New non-const mask ruling does not remove D7. |
| st0b | `func_80117B14` | 7 differing lines (score 255) | Unchanged FUNCTIONAL; comparison load order. Prior typed rows, signed differences, lazy gates and protected j422 search already logged (`hard-m7-stageasm44.md`, `hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, `hard-m7-stagesingle2.md`). |
| st0b | `func_80117F30` | 100 differing lines, size 1204 vs 1228 bytes (score 3053) | Unchanged FUNCTIONAL; 1228 B graphics path, packet/OT scheduling. Prior ylyx2had search found only copy-local/device variants (`hard-m7-stagesingle2.md`); not repeated. |

## Primary leftovers (historical measurements, no reruns)

All 69 entries below remain unchanged in this task. Figures and earlier attempts are inherited from retry7a; its already-promoted three primary entries and one outside-pool family port are omitted. This is a disposition list, not a fresh measurement claim.

| Overlay | Function | Target B | retry7a baseline lines | Retained blocker / disposition | Earlier records |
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
| st05 | `func_8011CC64` | 440 | 1 | Unchanged FUNCTIONAL: one-line relocation gap hides an early flag pointer/device; prior honest form 29 lines. | `hard-m7-devsweep2.md`, `hard-m7-stageasm33.md`, `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md` |
| st06 | `func_8010C0F4` | 280 | 2 | Unchanged FUNCTIONAL: delayed overlapping halfword store is dependent; retry2a family copies excluded. | `hard-m7-farmhits25.md`, `hard-m7-stageasm39.md`, `hard-m7-stageasm47.md`, `hard-m7-stagefam6.md` |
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

## Questions and remaining work

No new ruling requested. Foreign st17 can use this same defined arithmetic when its owner retries the shot family. The unchanged rows retain their prior FUNCTIONAL fixtures and ASM build path. Nothing here claims new behavior coverage for those bodies.

Validation results and the exact tested revision are in `.team/m7-retry7b-report.md`; final normal and sanitizer suites run on the farm.
