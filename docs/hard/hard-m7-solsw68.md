# m7-solsw68 r1: bounded matching retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`, branch `solsw68`.
Result: **0 promoted / 2 fresh misses / 14 untried after measurement and history review**.
The pool retains one ASM and fifteen FUNCTIONAL functions. Every temporary source
edit was restored exactly. No fixture, declaration, shared type, compiler setting,
symbol, claim row or production source change is retained. No permuter, farm test
or local pc-test ran. Conversion work ended at approximately 01:42 PST on
2026-11-04, before the 03:35 cutoff; the remaining candidates have logged blockers
or previously attempted forms, with no new clearly permitted matching form found.

## Measurement conditions

`make expected` supplied the initially absent expected objects. Inside the
sandbox the legacy compiler emitted no assembly, leaving MASPSX with no input;
successful measurements used approved execution outside that sandbox. Setup
errors are not scores. All pool files use their configured `-G0 -O2` pipeline:
overlays use the overlay default and main `game_8001DDE4.c` has its existing D1
file override. Neither optional D1-approved function is in this pool, so neither
setting was measured or changed.

The full census used `tools/diff.py FUNC --nonmatching --unit UNIT` with fresh
linked ELFs. Scratch trials used `--nonmatching --by-name` because source edits
make the normal ELF stale. Only figures in the same mode/context are compared.
A zero on an unchanged ASM body is its included assembly, not a C result.
A zero on a FUNCTIONAL body does not authorize its documented device.

## Priority miss: st08 func_8010F6C4

About 5 active minutes including assembly, history, trials and restoration.
Prior: `hard-m7-families12`, `hard-m7-stageasmfam1`, `hard-m7-stagefam2`,
`hard-m7-stageasm53`, `hard-m7-solsw25`, and prior solsw42/47 hard logs.
The earlier width/declaration searches, baseline disjoint-value reuses and
device-bearing permuter results were not repeated as new trials.

The control ports the current st05 family body into the owned st08 file only.
Both existing StgSubCC views access their actual subobjects. Each fresh form is
ordinary control flow, complete-arm duplication (11-02), or consumed-value reuse
(11-02); none introduces padding, a dead read, a scheduling barrier or an early
one-use address. Sizes below are generated / original bytes.

| By-name form | Lines / score | Bytes |
| --- | ---: | ---: |
| Current st05 C seed, adapted to st08 (control) | 22 / 340 | 572 / 572 |
| Decide cell mismatch inside each axis arm | 20 / 310 | 572 / 572 |
| Also scope the cell-coordinate locals to each axis arm | 19 / 305 | 572 / 572 |
| Instead complete the distance rejection in each direction arm | 30 / 575 | 580 / 572 |
| Complete the accepted-update tail in both braking-limit arms | 57 / 3195 | 680 / 572 |
| Branch-local cells, then reuse consumed directions for separation | 42 / 750 | 568 / 572 |
| Branch-local cells, then narrow separation once after the direction arms | 37 / 405 | 572 / 572 |
| Branch-local cells, read direction bytes through the real cell views | 19 / 305 | 572 / 572 |
| Branch-local cells, reuse consumed speed-difference local for final speed test | 46 / 480 | 572 / 572 |

The direction-view trial initially used nonexistent field names; it was corrected
to the existing `pad0C[0]` / `pad0C[1]` array before measuring. That compile error
is excluded. The best fresh form still exchanges the cell pointer and coordinate
registers, adds a product move, and reverses the final independent speed loads.
It is not MATCHING and is not retained. The function stays ASM, with no new
FUNCTIONAL body or fixture. Foreign family copies remain untouched.

## Fresh miss: st08 func_80101604

About 2 active minutes including history, trials and restoration.
Prior: `hard-m7-swarm31`, `hard-m7-stageasm25/49`, `hard-m7-stagesingle1`,
`hard-m7-retry2a`, and prior solsw4/19/38/50 hard logs. Earlier empty do/while
barriers, pointer aliases, alternate threshold tests and else-if forms were not
replayed. The final player-mask reload still moves before the global mask store.

Fresh shared-mask forms compute a meaningful mask once and use it for both pad
outputs. They add no saved address, parked constant or single-use carry across
an unrelated store. There is no opaque call between these input reads and
stores. The independent-field-read rule (11-02) permits factoring the disjoint
player-field reads; these ordinary masks still fail to reproduce the assembly.

| By-name form | Lines / score | Bytes |
| --- | ---: | ---: |
| Unchanged control | 2 / 60 | 404 / 404 |
| Share the complemented field mask within each coordinate-limit arm | 26 / 1295 | 392 / 404 |
| Share the action-mask OR expression across the two initial pad updates | 30 / 1940 | 372 / 404 |
| Combine both mask forms | 52 / 2760 | 360 / 404 |

All variants regress. Original FUNCTIONAL body and its fixture remain unchanged.

## Full measured pool

All rows remain unchanged at the base SHA above. Untried means scored and
history-screened without a fresh source variant; individual triage was under
one active minute per row, excluding common setup and shared history reads.
No conversion or naming commit exists for an unchanged function.

| Function / unit | Initial NM lines / score | Bytes | Disposition and remaining boundary |
| --- | ---: | ---: | --- |
| func_8010F6C4 / st08 | ASM MATCH | 572 / 572 | Fresh C miss above; retained ASM. |
| func_80106558 / st11 | 27 / 2745 | 352 / 316 | Untried: word/byte initialization and call scheduling; named/broad clears already logged in famport3/4, retry7b and prior solsw54. |
| func_80106964 / st11 | 142 / 9750 | 832 / 716 | Untried: vector argument/copy and frame/register differences; prior solsw37 tried real array views and complete arms. |
| func_80106D00 / st11 | 16 / 1045 | 276 / 260 | Untried: byte reset loop versus two word clears and final base register; named-byte, memset, zero-image and motion views already tried in famport4, retry7b and prior solsw18. |
| func_80106E04 / st11 | 101 / 4669 | 492 / 456 | Untried: pitch/control and real four-halfword argument-array forms already tried in stagefam3, retry7b and prior solsw37/54. |
| func_8001E4C4 / main | 6 / 38 | 140 / 140 | Untried: counter/second-cursor register swap; loop shapes, sentinel locals, complete arms and cursor forms exhausted in mainsmall1, maineighteenth1 and prior solsw29/50. |
| func_8001E550 / main | 63 / 2503 | 364 / 368 | Untried: original fourth vector word is uninitialized and read by callees; preserve the defined zero (mainsecond4 and prior solsw19/50). |
| func_8001E968 / main | 26 / 143 | 384 / 384 | Untried: source/result register allocation; helpers, typed input, table-store order and result-alias removal already tried in swfix27 and prior solsw10/29/50. Empty do/while remains refused. |
| func_8010E03C / st14 | MATCH | 116 / 116 | Untried: +0x500 pointer survives calls for one pass (D7, retry7b and farmhits25). The matching st0e copy also retains that pointer; its tier does not authorize promotion here. |
| func_8010E0B0 / st14 | MATCH | 252 / 252 | Untried: +0x500 address survives animation calls for one pass (D7, stagefam7, retry7b and prior solsw51). |
| func_801107AC / st14 | MATCH | 244 / 244 | Untried: three position self-stores remain refused D2; ordinary independent-store order does not permit them (stagefam4, retry7b and prior solsw50). |
| func_80101604 / st08 | 3 / 65 | 404 / 404 | Fresh miss above; retained FUNCTIONAL. |
| func_801018CC / st08 | 140 / 6696 | 1720 / 1720 | Untried: broad state-machine, jump-table and register differences; alias removal already tried in prior solsw50. Other overlays' same-address symbols are not this function's family. |
| Stg_actor_variant_init / st1d | MATCH | 408 / 408 | Untried: one tail store through saved +0x348 address (D7). Prior solsw16's manufactured second-use promotion was reverted; descriptor-store order does not cure it. |
| func_8010965C / st1d | MATCH | 268 / 268 | Untried: saved +0x348 address accesses only f382. Repeated reads of that one field are one distinct use (stagerule1 F298 and prior solsw16/32). |
| func_801067CC / st06 | 5 / 230 | 180 / 176 | Untried: loop cursor/call delay-slot placement; typed row, cursor, goto and store-order forms tried in stagesingle1, stageasm41/47 and prior solsw13/19. Keep the real void prototype. |

## Family boundaries

`tools/families.py --json` was keyed by both unit and function, avoiding
same-address symbols in unrelated overlays. There is no successful form to port.
All copies below are outside the pool and untouched.

| In-pool member | Bytes | Foreign copies |
| --- | ---: | --- |
| st08 func_8010F6C4 | 572 | st05 func_8012A16C; st06 func_8011A59C |
| st11 func_80106558 | 316 | st0a func_8010AC9C; st0c func_80107C1C; st10 func_80107940 |
| st11 func_80106964 | 716 | st0a func_8010B0A8; st0c func_80108028; st10 func_80107D4C |
| st11 func_80106D00 | 260 | st0a func_8010B444; st0c func_801083C4; st10 func_801080E8 |
| st11 func_80106E04 | 456 | st0a func_8010B548; st0c func_801084C8; st10 func_801081EC |
| st14 Stg_title_controller_run | 116 | st0e Stg_title_controller_run |
| st14 func_8010E0B0 | 252 | st0e func_80100BAC |
| st14 func_801107AC | 244 | st00 func_80110070; st05 func_80122764; st06 func_8011DEA8; st09 func_80113878; st0a func_80112638; st0b func_80111558; st13 func_80102C7C; shl_05 func_800D935C |
| st1d Stg_actor_variant_init | 408 | st09, st0e, st13 and st14 Stg_actor_variant_init |
| st1d Stg_chase_player_timed_b | 268 | st09 func_8010BED8; st0e func_80103710; st14 func_8010A02C; st1d func_8010E278 |

## Questions and naming

No new ruling question: no fresh candidate matches. No guard removal, fixture
retirement or naming pass is triggered. `docs/naming-log.md` records the required
task closure; no name is introduced, so no names-table row is due.
