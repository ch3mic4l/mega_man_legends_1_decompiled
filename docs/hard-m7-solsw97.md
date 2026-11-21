# m7-solsw97 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`; branch `solsw97`, no merge.
Result: **0 promoted / 8 fresh misses / 14 screened without a fresh form**.
All 22 assigned entries retain their original source, guards and fixtures.
No compiler setting, shared declaration, name or claim row is retained.

## Deadline and scope

The orchestrator clarified at 21:10 PST on November 4 that conversion ends
at **02:00 Thursday 2026-11-05**, with the report due at 02:30 that night.
The earlier documentation commit `fa9a089a9` misread the date of the cutoff;
this continuation supersedes its deadline conclusion and resumed conversions.
The 45-minute per-function limits are upper bounds, not measured runtimes;
no function needed the full limit once the explicit candidates missed.
No permuter, farm test or local PC test ran. All production probes were restored.

## Measurement method

The initial `make expected` and configured `tools/diff.py FUNC --nonmatching`
census covers all 22 names. game_8002C794.c uses its -G0 override; the other
two main files use -G32. No compiler setting changed. Successful compiler
runs used the approved execution path after the sandbox emitted no assembly.
The scratch trials compile complete translation units with only the selected
FUNCTIONAL guard enabled, leaving other FUNCTIONAL functions as assembly.
Each group has a same-context control and uses the current linked main ELF
and original-symbol resolver. No by-name fallback or generated search ran.
Do not compare isolated scores with whole-unit NON_MATCHING scores as gains.
Figures below are differing lines / score / built:expected bytes.

The first FA38 scratch selector mistakenly found the name in a comment and
measured its assembly body. Those zeroes are invalid and discarded. The
normal linked trial rejected that result at 16 / 435, 440:444 B, before any
promotion commit. The selector now masks comments before finding the actual
definition. Corrected C controls and both typed payload forms are below.
Initial missing scratch declarations and sandbox failures are not scores.

## Fresh attempts, closest candidates first

### StgFx_spray (about 4 focused minutes)

11-02 consumed-value reuse: the incoming probability word is fully copied before it becomes the random pick, speed sample, or pick then type. Existing clamp, counter, store-order and scoped-step forms were not repeated.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 4 / 46 / 764:764 |
| probability_then_pick | 4 / 46 / 764:764 |
| probability_then_speed | 22 / 161 / 764:764 |
| probability_then_pick_then_type | 10 / 266 / 764:764 |

No promotion; unchanged production source and equivalence fixture retained.

### func_8002FA38 (about 4 focused minutes)

10-26 / 11-03 real typed subrecord: EntryData is embedded at +4 and its three existing address fields are accessed through payload; set it for each entry or only on a hit. No dead alias or one-use pointer was added.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 16 / 435 / 440:444 |
| typed_payload_each_entry | 16 / 435 / 440:444 |
| typed_payload_on_hit | 32 / 820 / 436:444 |

No promotion; unchanged production source and equivalence fixture retained.

### Stage_effect_pickup_test (about 2 focused minutes)

10-26 real typed record views: use the actual PL_WORK position for x/z/y, alone or with the existing StgInitRec owner. Both fresh forms remove the old row16 assignment device and use word-sized reach. Native reward pointers are retained; no integer address round trip.

| Explicit form | Lines / score / bytes |
|---|---|
| device_control | 10 / 610 / 296:296 |
| plain_control | 8 / 550 / 296:296 |
| player_position | 8 / 550 / 296:296 |
| owner_and_player | 8 / 550 / 296:296 |

No promotion; unchanged production source and equivalence fixture retained.

### func_8002D320 (about 2 focused minutes)

10-26 / 11-01 real records and array cursors: walk 12-byte vertices (two changed words, one untouched), then combine with 20-byte frame slots addressed at index + 1. All four stored list addresses are loaded before loop A; a final form counts records rather than words. No helper or frame pad.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 44 / 2025 / 232:228 |
| typed_vertices | 44 / 2025 / 232:228 |
| typed_frames_and_vertices | 46 / 2245 / 240:228 |
| typed_records_count | 56 / 2260 / 216:228 |

No promotion; unchanged production source and equivalence fixture retained.

### func_800441CC (about 1 focused minute)

11-02 disjoint-value lifetimes: the special interaction branch can consume the old colour value and use that local for x displacement, and/or share the mutually exclusive shape and half-width local. The handler stays first and no memory access moves.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 65 / 2925 / 572:592 |
| color_then_x_delta | 65 / 2915 / 572:592 |
| shape_or_half_width | 65 / 2925 / 572:592 |
| both_consumed_lifetimes | 65 / 2915 / 572:592 |

No promotion; unchanged production source and equivalence fixture retained.

### func_80046B34 (about 1 focused minute)

11-02 consumed-value reuse: after all four bytes of spec are decoded, reuse its parameter for the random sample, selected type, or loop counter. The two sprays and every call remain in order.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 64 / 1855 / 1032:1028 |
| spec_then_random | 64 / 2222 / 1036:1028 |
| spec_then_type | 75 / 2100 / 1032:1028 |
| spec_then_counter | 81 / 2481 / 1036:1028 |

No promotion; unchanged production source and equivalence fixture retained.

### func_8002D9A0 (about 4 focused minutes)

Defined GTE inputs and C6: replace the raw primitive link pairs with addPrimLen; replace whole-array zero initialization with writes to the three padding halfwords, first beside the coordinates and then immediately before the GTE loads. Every coordinate and pad read remains initialized.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 125 / 7702 / 824:740 |
| standard_primitive_links | 125 / 7702 / 824:740 |
| only_input_pads_initialized | 99 / 5182 / 732:740 |
| pads_at_input_load | 99 / 5166 / 732:740 |

Bounded retry: byte-copy the original packed coordinate words into the real
corner buffer before its later use for projected corners; also give the
source a genuine 40-byte record type so its two word fields are aligned.
No union, cast word store/read or fake view is used.

| Retry form | Lines / score / bytes |
|---|---|
| pads_at_use_control | 99 / 5166 / 732:740 |
| reuse_corner_buffer_for_input | 109 / 5801 / 764:740 |
| aligned_record_source | 106 / 4696 / 748:740 |

Best distance is 99 lines (732:740 B); the typed-source retry has lower
score 4696 but 106 lines and 748:740 B. Neither is an exact match.

No promotion; unchanged production source and equivalence fixture retained.

### func_8002E3D0 (about 1 focused minute)

11-02 consumed-value reuse and a real array: reuse the completed vertex count as face-corner indices, or put the six pending vertex words into next[6], or combine them. All six loads remain before GTE output stores; no colour snapshot is hoisted over packet stores.

| Explicit form | Lines / score / bytes |
|---|---|
| control | 214 / 14197 / 992:984 |
| vertex_count_then_corner_indices | 218 / 14227 / 992:984 |
| real_six_word_preload_array | 236 / 16623 / 1084:984 |
| preload_array_and_reuse | 235 / 16578 / 1084:984 |

No promotion; unchanged production source and equivalence fixture retained.

## Complete original census

The following are whole-unit NON_MATCHING baselines, including relocation
layout effects and historical refused forms. The measurement minutes here
are compiler wall time only, not conversion time. Fresh attempt minutes
are approximate focused time above, excluding shared setup/history/checks.
Every source is still at base `897f4a11d801ea639da51f2c7fd929d30d2514c4`.
The eight functions above are fresh misses; all other rows are untried forms.

| Function | Baseline verdict | Measurement min | Boundary / earlier record |
|---|---|---:|---|
| `func_8002C794` | func_8002C794 (main/game_8002C794) (nonmatching): 64 differing lines, size 304 vs 312 bytes (score 2170) | 0.10 | Packed queue fields/count alias schedule; complete-arm and typed-queue forms already logged (solsw51/69). |
| `func_8002C8CC` | func_8002C8CC (main/game_8002C794) (nonmatching): 47 differing lines, size 320 vs 324 bytes (score 1858) | 0.10 | Queue/index alias schedule; typed cursor and duplicated tails already logged (solsw51/69). |
| `Shadow_draw_queued_quad` | Shadow_draw_queued_quad (main/game_8002C794) (nonmatching): 7 differing lines, size 984 vs 968 bytes (score 433) | 0.10 | Defined GTE input requires initialized padding; unwritten halfword reads are not a permitted match (retry4a, solsw51/69). |
| `func_8002D320` | func_8002D320 (main/game_8002D004) (nonmatching): 44 differing lines, size 232 vs 228 bytes (score 2025) | 0.11 | Record address order and helper frame; previous register forms logged (retry11b, solsw4). |
| `func_8002D464` | func_8002D464 (main/game_8002D004) (nonmatching): 8 differing lines (score 245) | 0.10 | Never-false branch device; scalar-for-array replacement is refused (retry11b, solsw4). |
| `func_8002D50C` | func_8002D50C (main/game_8002D004) (nonmatching): 78 differing lines, size 1176 vs 1172 bytes (score 1884) | 0.09 | Vector work-slot halves and setup; preserve defined output storage (retry11b, solsw4). |
| `func_8002D9A0` | func_8002D9A0 (main/game_8002D004) (nonmatching): 125 differing lines, size 824 vs 740 bytes (score 7712) | 0.10 | GTE allocation/scheduling; sixteen earlier forms logged (retry11b, solsw4). |
| `func_8002DD1C` | func_8002DD1C (main/game_8002D004) (nonmatching): MATCH | 0.09 | Measured MATCH retains the two-local pair-copy device explicitly refused on 2026-11-02 (mainrule1, retry14a). |
| `func_8002E3D0` | func_8002E3D0 (main/game_8002D004) (nonmatching): 214 differing lines, size 992 vs 984 bytes (score 14197) | 0.09 | Hoisted constants and register schedule; three fresh forms missed this round (see above; retry11b, solsw4). |
| `func_8002E7A8` | func_8002E7A8 (main/game_8002D004) (nonmatching): 117 differing lines, size 548 vs 680 bytes (score 6820) | 0.08 | Shared record-array representation work spans eight files; outside this pool (retry11b, solsw4). |
| `Spawn_head` | func_8002EA50 (main/game_8002D004) (nonmatching): 67 differing lines, size 1096 vs 1088 bytes (score 2240) (containing function) | 0.03 | Static inline helper in func_8002EA50, six calls; containing-function score only (retry14a). |
| `func_8002EE90` | func_8002EE90 (main/game_8002D004) (nonmatching): 157 differing lines (score 1433) | 0.08 | Absolute scalar/array addressing at fixed -G32; compiler changes barred by D1 (retry11b, solsw4). |
| `func_8002F420` | func_8002F420 (main/game_8002D004) (nonmatching): 99 differing lines (score 973) | 0.07 | Array-extern address generation and allocation; scalar indexing is refused (retry11b, solsw4). |
| `func_8002FA38` | func_8002FA38 (main/game_8002D004) (nonmatching): 16 differing lines, size 440 vs 444 bytes (score 435) | 0.07 | Save order/dead alias; no new alias device permitted (retry11b, solsw4). |
| `func_800441CC` | func_800441CC (main/game_80043F34) (nonmatching): 65 differing lines, size 572 vs 592 bytes (score 2925) | 0.07 | Kind dispatch and shared tails; preserve reloads after callback (solsw60, retry11c). |
| `Stg_fx_matrix` | func_8004441C (main/game_80043F34) (nonmatching): 115 differing lines, size 1308 vs 1296 bytes (score 1360) (containing function) | 0.03 | Static inline helper in func_8004441C; containing-function score only. No separate target or promotion proof. |
| `StgFx_spray` | StgFx_spray (main/game_80043F34) (nonmatching): 25 differing lines (score 151) | 0.09 | Prologue save order; independent-store orders and scoped step forms already logged (retry11c, solsw60). |
| `func_80045FE4` | func_80045FE4 (main/game_80043F34) (nonmatching): 2 differing lines (score 260) | 0.07 | Dead result/return delay slot; matching redundant branch remains refused (mainrule1, retry11c). |
| `func_80046008` | func_80046008 (main/game_80043F34) (nonmatching): 2 differing lines (score 260) | 0.07 | Same in-pool 36-byte family and redundant-branch refusal as func_80045FE4 (retry11c). |
| `Stage_effect_pickup_test` | Stage_effect_pickup_test (main/game_80043F34) (nonmatching): 22 differing lines (score 810) | 0.06 | Native table rows and local reuse already logged; old assignment device is not promoted (solsw60). |
| `func_80046B34` | func_80046B34 (main/game_80043F34) (nonmatching): 65 differing lines, size 1032 vs 1028 bytes (score 1875) | 0.06 | Real spray/scale records and consumed-row reuse already logged (solsw60). |
| `StgFx_refill_spray_entries` | StgFx_refill_spray_entries (main/game_80043F34) (nonmatching): 131 differing lines, size 208 vs 528 bytes (score 12525) | 0.06 | Unrolled stores/cursors already logged; independent-store ruling does not authorize moved reads or compiler changes (retry11c, solsw60). |


## Screened exclusions and history boundaries

These fourteen entries were screened rather than assigned another old form:

| Entry | Reason for skipping a fresh form | Earlier evidence |
|---|---|---|
| func_8002DD1C | Its baseline MATCH uses the explicitly refused two-local pair copy (11-02). Honest aggregate/copy forms and the prior large search are logged. | mainrule1, maineighteenth1, retry14a |
| func_80045FE4 / func_80046008 | Exact dead-result copy needs redundant branches; width/temp variants are already measured. Both are the same 36-byte family. | mainbig4, mainnineteenth1, retry3a |
| Shadow_draw_queued_quad | Four GTE-read padding halves require initialization; dropping their stores reads never-assigned bytes. | mainninth2, retry4a, solsw51/69 |
| func_8002D464 | Never-false branch is refused; current array count contract leaves the known absolute-address/CSE barrier. No new compiler approval. | lane4b, maineighteenth1, retry11b |
| func_8002C794 / func_8002C8CC | Real queue-record forms and arm duplication were already tried. Their closer scalar-count forms lose the required overlap order; manufactured array/count aliases are not a promotion. | mainsecond2, mainretry3, retry4a, solsw51/69 |
| func_8002D50C | Original GTE reads include unwritten vector storage, which defined C initializes; the unit also has an absolute scalar/array addressing gap. | mainbig5, retry11b |
| func_8002E7A8 | Honest shared pool representation needs eight files and declaration work outside this pool. | retry11b, solsw4 |
| Spawn_head | Static inline helper in non-pool func_8002EA50, with six call sites. It has no standalone linked target or independently promotable guard. Earlier enclosing-function typed forms are logged. | retry14a, mainbig5 |
| Stg_fx_matrix | Static inline helper used only by non-pool func_8004441C. No standalone target; its parent is not authorized for conversion. Prior genuine motion-subrecord trials already miss. | source, solsw9/27 |
| func_8002EE90 | Absolute scalar/array addressing barrier at the fixed configured -G32; D1 changes are forbidden. | mainrule1, retry11b |
| func_8002F420 | Prior typed pool/filter and nested forms exhausted the measured gain; scalar-for-array addressing is refused and the existing 1124-byte body remains far off. | mainbig5, retry11b, solsw4 |
| StgFx_refill_spray_entries | D1 array/per-word address barrier plus an unused original 0x28 frame; unrolled forms and a real five-index array were already tested. No single meaningful sibling covers a new frame gap. No moved read is justified by the independent-store ruling. | mainrule1, mainseventh1, solsw9, retry11c |

## Families, naming and questions

The fresh families census found 1,102 families. The only intersecting family
is main func_80045FE4 / func_80046008 (36 bytes), both in this pool; no
outside-pool copy exists for that family and no form was ported.

No function finished, so no new naming pass, symbol proposal or [sym] commit
is due. The m7-solsw97 r1 section at the end of docs/naming-log.md records
that disposition. No new form-ruling question arose. The inline-helper pool
entries require containing-function measurements and cannot be treated as
independent promotion proof. Final exact-tip checks are in the task report.
