# m7-solsw35 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, scratch branch `solsw35`.
Result: **0 promoted / 3 misses / 13 untried**. All 16 pool entries were measured.
All trial source was restored byte for byte. No production C, declarations, fixture,
compiler setting or tier change is retained. No permuter, farm test or local pc-test ran.

## Measurement context

The missing expected objects were generated with `make expected`. The sandboxed legacy
compiler produced no output, leaving MASPSX trying to open `-G0`; those failures are not
candidate scores. Successful measurements ran outside the sandbox with the configured
pipeline. Every pool file is an overlay at -G0; `config/compilers.yaml` was unchanged.
The initial full-pool scores used fresh linked ELFs and explicit objdiff units. Source
edits make the linked ELF stale, so scratch trials used `--nonmatching --by-name` and
separate comparable baselines. By-name and address-resolved scores are not interchanged.
All figures below are differing lines / score; sizes are built / expected bytes.

## Fresh misses

### st0b func_80117F30: about 3 minutes

Tried first as requested. Prior: `hard-m7-swarm31.md`, `hard-m7-stageasm44.md`,
`hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`, `hard-m7-retry7b.md`, and the
solsw4/solsw18 reports in `.team/prior/`. The split packet-read/carry temp, early
single-use link address, scroll copy and moved-call candidates remain refused.

Fresh address-resolved baseline: **100 / 3053, 1204 / 1228 B**.
Comparable by-name baseline: **87 / 2988, 1204 / 1228 B**.

| Plain C trial | By-name lines / score | Bytes |
| --- | --- | --- |
| Reuse each strip's packet pointer for its optional second packet | 79 / 3148 | 1204 / 1228 |
| Advance the packet cursor after both remaining rectangle-field stores | 111 / 4308 | 1204 / 1228 |
| Group rectangle x/width stores before loading the packet cursor | 87 / 2988 | 1204 / 1228 |
| Reuse packet pointer plus later cursor advance | 103 / 4468 | 1204 / 1228 |

These use ordinary local reuse and independent rectangle/cursor operations without
moving a call or splitting a load across an unrelated store. The 11-01/02 independent
store/read rules cover the reordered operations. None matches or improves the score;
the original FUNCTIONAL body is retained. No exact-copy family was found.

### st06 func_8011C0CC: about 1 minute

Prior: `hard-m7-stagefam6.md`, `hard-m7-families15.md`, `hard-m7-stageasm6.md`,
`hard-m7-retry7b.md`, and `.team/prior/hard-m7-solsw21.md` / `hard-m7-solsw22.md`.
Do not replay the cancelling-index permuter hit or the texture-cursor/packed-row probes.

Fresh address-resolved baseline: **8 / 50, 224 / 224 B**.
Comparable by-name baseline: **10 / 60, 224 / 224 B**.

| Plain C trial | By-name lines / score | Bytes |
| --- | --- | --- |
| Signed table index (same bounded range 0..8) | 10 / 60 | 224 / 224 |
| Put the texture-index increment in the for-loop update | 11 / 80 | 224 / 224 |
| Reuse v for the second row after finishing the first row | 17 / 355 | 224 / 224 |

A record-walking control also measured 10 / 265 at 224 B; the detailed families15
history identifies that spelling as previously tried, so it is not a new technique.
The v update consumes its first value before reassignment (11-02 dead-value reuse).
No match; the original body remains. The in-pool st10 `func_8010A584` has the same
family, but no successful form exists to port. Foreign copies are listed below.

### st0b func_80117B14: about 1 minute

Prior: `hard-m7-stageasm44.md`, `hard-m7-stageasm55.md`, `hard-m7-stagesingle2.md`,
`hard-m7-retry7b.md`, and `.team/prior/hard-m7-solsw18.md` / `hard-m7-solsw4.md`.
Earlier comparison locals, signed differences, lazy gates and reversing z alone
were not selected again. Fresh equivalent relational expressions were measured:

| Form | By-name lines / score | Bytes |
| --- | --- | --- |
| Baseline | 6 / 250 | 316 / 316 |
| Spell the nonzero-kind x test as player x < row x | 7 / 240 | 316 / 316 |
| That x spelling plus player z < row z | 10 / 160 | 320 / 316 |

The address-resolved baseline is **7 / 255, 316 / 316 B**. Neither equivalent
comparison form matches; retain the original FUNCTIONAL source. No early memory
load or carried pointer was introduced. No exact-copy family was found.

## Complete pool survey

Every row remains unchanged at the full base SHA above. Untried means measured and
screened against the prior history with no fresh candidate selected; individual
screening took under 1 minute, excluding shared setup/history reads. A zero on a
FUNCTIONAL body is only an assembly measurement, not permission to promote a device.

| Unit / function | Baseline lines / score; bytes | Disposition / next blocker |
| --- | --- | --- |
| st0b/lake_encounter func_80117F30 | 100 / 3053; 1204/1228 | miss; graphics pointer reuse and independent store grouping above |
| st06/flyers_and_routes func_8011C0CC | 8 / 50; 224/224 | miss; packet loop/value forms above |
| st06/flyers_and_routes func_8011CEB4 | 21 / 780; 304/308 | untried; probe padding and height-result allocation; eight-byte copies already tried, six-byte probe insufficient (`hard-m7-stagefam2.md`) |
| st06/flyers_and_routes func_8011DEA8 | MATCH; 244/244 | untried; explicit position self-stores remain D2; no newly allowed form (`hard-m7-stagerule1.md`, `hard-m7-retry7b.md`) |
| st06/flyers_and_routes func_8011EEBC | 6 / 320; 756/760 | untried; signed random shift; parked 0xF lacks target-held-register evidence (`hard-m7-stagesingle1.md`, `hard-ptrorder.md:838`) |
| st06/flyers_and_routes func_8011FC94 | 30 / 1493; 420/424 | untried; narrow headings, typed route and reload/shared-tail forms already tried (`hard-m7-stagefam5.md`) |
| st11/npcs_and_shooters func_80106558 | 27 / 2745; 352/316 | untried; flag-word initialization/call scheduling; broad/named clears already tried (`hard-m7-stagefam3.md`, `hard-m7-famport4.md`) |
| st11/npcs_and_shooters func_80106964 | 142 / 9750; 832/716 | untried; attack-vector copies and call setup; semantic scopes and vector-copy bridges already tried (same history) |
| st11/npcs_and_shooters func_80106D00 | 16 / 1045; 276/260 | untried; reset loop and copy/call setup; named-byte, memset and zero-image probes already tried (same history) |
| st11/npcs_and_shooters func_80106E04 | 101 / 4669; 492/456 | untried; pitch packing/call setup; distinct-field typed group already tried (`.team/prior/hard-m7-solsw21.md`) |
| st03/forest_dialog_lead func_8010D3E4 | 1 / 100; 32/28 | untried; overlapping entry owns the final delay-slot nop; no split/ABI change (`.team/prior/hard-m7-solsw4.md`) |
| st03/forest_dialog_lead func_8010D400 | 16 / 494; 176/192 | untried; overlapping-entry contract including entry at +4 (same history) |
| st0b/lake_encounter func_80117B14 | 7 / 255; 316/316 | miss; equivalent relational expressions above |
| st10/walker_and_shots Stg_intro_step | 50 / 1073; 440/472 | untried; parked arithmetic zero and test are D4/D10, not the newly allowed reused clear mask (`hard-m7-retry10b.md`) |
| st10/walker_and_shots func_8010A584 | 12 / 70; 224/224 | untried; same 224 B packet family as the fresh st06 miss; prior texture-cursor/dead-value forms miss (`.team/prior/hard-m7-solsw21.md`) |
| st06/license_scene func_801067CC | 5 / 230; 180/176 | untried; callback loop delay-slot placement; typed cursor/goto/store-order probes already tried (`.team/prior/hard-m7-solsw19.md`, `.team/prior/hard-m7-solsw13.md`) |

## Family boundaries

`tools/families.py --json` confirms these families. All listed foreign copies remain
untouched; no matching form was available for an in-pool port.

| Bytes | In-pool members | Foreign copies |
| --- | --- | --- |
| 244 | st06 func_8011DEA8 | st00 func_80110070; st05 func_80122764; st09 func_80113878; st0a func_80112638; st0b func_80111558; st13 func_80102C7C; st14 func_801107AC; shl_05 func_800D935C |
| 424 | st06 func_8011FC94 | st03 func_8011137C; st05 func_80123878; st08 func_8010B0A0; st0c func_80109974; st12 func_80106F28; st19 func_8010B64C; st1b func_8010A380 |
| 472 | st10 Stg_intro_step | st03 Stg_intro_step; st08 func_80108D18; st12 func_80105DA0; st13 func_80110E1C; st1b Stg_intro_step |
| 224 | st06 func_8011C0CC; st10 func_8010A584 | st0b func_8010F3B8; st17 func_801105F8; st19 func_80109A38 |
| 716 | st11 func_80106964 | st0a func_8010B0A8; st0c func_80108028; st10 func_80107D4C |
| 456 | st11 func_80106E04 | st0a func_8010B548; st0c func_801084C8; st10 func_801081EC |
| 316 | st11 func_80106558 | st0a func_8010AC9C; st0c func_80107C1C; st10 func_80107940 |
| 260 | st11 func_80106D00 | st0a func_8010B444; st0c func_801083C4; st10 func_801080E8 |
| 308 | st06 func_8011CEB4 | st05 func_80121770; st08 func_8010A418 |

No function was promoted, so no NON_MATCHING guard, fixture, naming row or name changes
are needed. There are no new ruling questions. Final check evidence and tested SHA are
in `.team/m7-solsw35-report.md`.
