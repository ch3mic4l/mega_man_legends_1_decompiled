# m7-solsw94 r1: bounded FUNCTIONAL retry census

Base: `897f4a11d801ea639da51f2c7fd929d30d2514c4`, branch `solsw94`.
All 30 pool entries belong to `src/main/game_800203A8.c`, using its configured
`-G32` pipeline. Compiler configuration and all source files are unchanged.

## Cutoff and disposition

The orchestrator clarified the deadline at 21:10 on 2026-11-04: stop
conversions at **02:00 Thursday 2026-11-05**, report by 02:30 that night.
Conversion work resumed on top of the existing census commit `7d7ccca9d`;
that commit is retained. The initial interpretation of the cutoff is
superseded. The table below retains the initial baseline census; fresh retry
results and final dispositions follow it.

Expected objects were generated with `make expected`. Sandboxed cc1 failed
before producing assembly (MASPSX reported `FileNotFoundError: '-G32'`); the
same configured pipeline succeeded outside the sandbox. Each pool symbol was
requested with `tools/diff.py FUNC --nonmatching --context 0`, without
`--by-name`, compiler overrides, or source changes. Raw measurements and
machine-readable results are local under `.team/m7-solsw94-*`.

`Tile_faces` is a static inline helper, not an expected-object function symbol:
its direct score request returns exit 2. Its non-subdividing emitted wrapper
`func_80021B14` is measured separately; the other emitted wrapper,
`func_8002235C`, is itself in the pool. This does not authorize editing the
non-pool wrapper.

## Prior attempts and applicable restrictions

The existing `hard-m7-solsw6.md`, `hard-m7-solsw7.md`, and
`hard-m7-retry10d.md` describe earlier trials in this file. They were consulted
for context; none of their forms was repeated. In particular, the 2026-11-04
rulings refuse the game-variable memmap address for `func_80027678` and the
cast word stores for `func_80027BE0` / `func_80027D94`. The gap in
`func_8002786C` still requires complete evidence from one main sibling;
several siblings cannot be combined. The fresh forms below use the array, typed-record, consumed-local,
complete-arm and loop-constant rulings; none reached MATCHING.

## Families and naming

The fresh `tools/families.py --json` scan finds these pool pairs:

- `func_80023EA8` / `func_80026B04` (1,988 expected bytes).
- `func_8002466C` / `func_8002626C` (1,344 expected bytes).
- `func_80024BAC` / `func_800267AC` (416 expected bytes).

These families have no members outside this pool. No production form was
ported; the walker array form was measured on its in-pool twin. There
is no newly finished function, rename, proposed name, fixture retirement, or
`[sym]` commit. The task's entry is appended to `docs/naming-log.md`.

## Initial baseline measurements

| Function, closest first | Differing lines | Score | Scoring minutes | Disposition |
|---|---:|---:|---:|---|
| `func_800221E0` | 10 | 250 | 0.07 | unchanged; no fresh form |
| `func_8002466C` | 21 | 565 | 0.08 | unchanged; no fresh form |
| `func_8002626C` | 21 | 565 | 0.07 | unchanged; no fresh form |
| `func_80024BAC` | 22 | 823 | 0.08 | unchanged; no fresh form |
| `func_800267AC` | 22 | 823 | 0.08 | unchanged; no fresh form |
| `func_8002196C` | 24 | 815 | 0.07 | unchanged; no fresh form |
| `func_80027D94` | 31 | 1360 | 0.11 | unchanged; no fresh form |
| `func_80027678` | 32 | 355 | 0.07 | unchanged; no fresh form |
| `func_8002786C` | 38 | 476 | 0.07 | unchanged; no fresh form |
| `func_80027BE0` | 49 | 1440 | 0.07 | unchanged; no fresh form |
| `func_800238B4` | 113 | 4361 | 0.08 | unchanged; no fresh form |
| `func_80020BB4` | 116 | 1992 | 0.08 | unchanged; no fresh form |
| `func_80027F78` | 118 | 5205 | 0.11 | unchanged; no fresh form |
| `Debug_draw_text` | 131 | 3830 | 0.08 | unchanged; no fresh form |
| `func_800289A0` | 133 | 6233 | 0.10 | unchanged; no fresh form |
| `func_8002A6E8` | 137 | 3561 | 0.11 | unchanged; no fresh form |
| `func_800272D0` | 140 | 6110 | 0.07 | unchanged; no fresh form |
| `func_80029608` | 147 | 4417 | 0.10 | unchanged; no fresh form |
| `func_8002AEE4` | 151 | 3201 | 0.12 | unchanged; no fresh form |
| `func_80023144` | 172 | 4295 | 0.09 | unchanged; no fresh form |
| `func_80024F30` | 176 | 5698 | 0.07 | unchanged; no fresh form |
| `func_80025900` | 181 | 6428 | 0.07 | unchanged; no fresh form |
| `func_80023EA8` | 188 | 5856 | 0.08 | unchanged; no fresh form |
| `func_80026B04` | 199 | 7087 | 0.07 | unchanged; no fresh form |
| `func_8002C0C4` | 279 | 7960 | 0.12 | unchanged; no fresh form |
| `func_80029C18` | 282 | 19601 | 0.11 | unchanged; no fresh form |
| `func_80022A94` | 284 | 17999 | 0.08 | unchanged; no fresh form |
| `func_8002B644` | 326 | 9390 | 0.11 | unchanged; no fresh form |
| `func_8002235C` | 455 | 44119 | 0.07 | unchanged; no fresh form |
| `Tile_faces` | n/a (inline) | n/a | 0.02 | unchanged; no expected symbol |

`Tile_faces` wrapper `func_80021B14`: 427 differing lines, 1,384 / 1,740
bytes, score 39,158. The helper has no standalone exact-match verdict.

All other direct requests returned DIFFERENT (exit 1), not MATCH; there were
no other score errors. Scoring minutes measure the baseline tool invocation,
not conversion time in that initial census. Fresh forms are recorded below.
No source, fixture, compiler, claims, or queue change was made in the census. No permuter,
farm test, or local PC test was run.

## Resumed conversion phase: first close candidates

The clarification supersedes the initial cutoff interpretation. Each probe
compiles a temporary copy of the complete unit through its configured -G32
pipeline and compares with the current linked ELF and expected object. A
control reproduces 22 lines / score 823 for the walker. Production source is
unchanged; no form below is a promotion. No compiler flags or test scope changed.

### Walker family: func_80024BAC / func_800267AC (about 7 minutes shared)

New forms cover a real four-word mode-row array, genuine groups of 32 records,
a six-word LOD index, array-backed three-word records / two-word tails,
a natural record continuation, consumed model-cursor reuse, an explicit
record-loop back-edge, and complete LOD arms. These exercise the typed-array,
dead-local-reuse, goto-loop and arm-duplication rulings. The group form adds a
live group cursor, not a fake frame object. No new non-const mask is used.
The best fresh forms tie the 22-line / score-823 baseline. The best array
form was also measured on the in-pool twin: 22 / 823 / 416 B. All copies
remain FUNCTIONAL, and both existing fixtures remain. No outside-pool copy exists.

### func_80027D94 (about 2 minutes)

The standard whole-word `addPrimLen` macro expresses the two OT/tag writes
without the refused cast-store spelling; unused named masks/lengths are
removed. Also try real XY field addresses, and reuse the consumed NCLIP
result for depth. Best fresh form: 35 lines / score 2810 / 456 vs 484 B;
production baseline: 31 / 1360 / 464 B. Constant materialization and the
primitive/index cursors still differ. No alias-forcing cast or scalar-stride
cursor is introduced. All probes discarded; FUNCTIONAL retained.

### func_80027BE0 (about 1 minute)

The corresponding standard-link form gives 44 lines / score 2350 / 400 vs
436 B. A typed clip/depth result record and a natural cull continuation both
tie it. Fewer lines than production's 49 / 1440 / 416 B have a worse score
and do not match. All probes discarded; FUNCTIONAL retained.

### func_80020BB4 (about 2 minutes)

Earlier notes `hard-m7-solsw6.md`, `hard-m7-mainbig5.md`,
`hard-m7-lane6big16.md`, and `hard-m7-mainfourth1.md` were consulted. New
consumed-local forms reuse the dead centre coordinates or adjusted yaw angles
as the final cell counters. A third form duplicates the complete cell-walk
tail into each map-draw arm. Best fresh result: 119 / 2007 / 1708 vs 1700 B,
worse than production's 116 / 1992 / 1708 B. No old vy initialization is
removed again; all forms preserve the calls and scratchpad reloads.
All probes discarded; FUNCTIONAL retained.

### Measured forms

| Probe | Function | Lines | Score | C / expected bytes |
|---|---|---:|---:|---|
| `mode_rows` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `typed_groups` | `func_80024BAC` | 57 | 2065 | 432 / 416 |
| `lod_index` | `func_80024BAC` | 35 | 1895 | 416 / 416 |
| `array_record` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `tail_array` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `array_record_rows` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `array_record_continue` | `func_80024BAC` | 22 | 823 | 416 / 416 |
| `quad_link_macro` | `func_80027D94` | 35 | 2810 | 456 / 484 |
| `quad_link_xy_fields` | `func_80027D94` | 41 | 3240 | 464 / 484 |
| `quad_link_reuse_gte_result` | `func_80027D94` | 38 | 3118 | 452 / 484 |
| `reuse_model_cursor` | `func_80024BAC` | 33 | 1120 | 424 / 416 |
| `record_goto` | `func_80024BAC` | 45 | 1590 | 400 / 416 |
| `lod_complete_arms` | `func_80024BAC` | 65 | 2386 | 452 / 416 |
| `tri_link_macro` | `func_80027BE0` | 44 | 2350 | 400 / 436 |
| `tri_link_result_record` | `func_80027BE0` | 44 | 2350 | 400 / 436 |
| `tri_link_cull_continue` | `func_80027BE0` | 44 | 2350 | 400 / 436 |
| `array_record_twin` | `func_800267AC` | 22 | 823 | 416 / 416 |
| `map_reuse_centres_for_cells` | `func_80020BB4` | 119 | 2007 | 1708 / 1700 |
| `map_reuse_angles_for_cells` | `func_80020BB4` | 149 | 2849 | 1716 / 1700 |
| `map_complete_draw_arms` | `func_80020BB4` | 209 | 9583 | 1944 / 1700 |

## Remaining resumed retries

All times below are approximate active minutes, below the 45-minute cap.
The final three walker probes are the bounded retry after the earlier miss;
no permuter is permitted in this swarm. Lower scores or fewer lines alone do
not establish MATCHING, and no probe below is retained in production.

### func_800289A0 (about 4 minutes)

Whole-word 32/40-byte GPU packet records remove the packet byte/halfword
word-casts; a real SVECTOR source cursor and their combination tie 133 lines /
6233 / 1076 vs 1088 B. Named const or non-const packet word counts scoped to
the real triangle/quad loops and passed through `addPrimLen` give 158 / 5731 /
1084 B. Both spellings give the same result; no non-const exception is needed.
Two-field scratch work views (array and checked record at +0x3C/+0x70) give
139 / 7002 / 1044 B. Best fresh score improves but differs in more lines;
no exact match, FUNCTIONAL retained. Earlier typed-face, CLUT/tpage and mask
forms from solsw7/mainsixth1 were not repeated.

### func_8002A6E8 (about 2 minutes)

Real SVECTOR source arrays and a combined 12-byte UV/index-byte face record
both tie 137 / 3561 / 1128 vs 1152 B. Const and non-const packet counts passed
through `addPrimLen` both give 133 / 3432 / 1140 B; a shared two-word scratch
array view gives 154 / 4702 / 1096 B. The former is closer but still differs
in constant placement/register allocation; no exact match or retained edit.

### func_800272D0 (about 2 minutes)

A fresh consumed-state spelling uses `accumulated` for the current phase and
then the next accumulated value: add the old increment at entry, add 16 at
exit after incrementing the increment. This preserves every phase and bound
because `(old_accumulated + old_increment) + 16` is the old next accumulated
value. Try it alone, with standard `addPrim`, and with a complete 40-byte
packet (whole tag/colour words, genuine XY/UV fields). All give 167 / 6750 /
900 vs 936 B, worse than baseline 140 / 6110 / 908 B. No synthetic state or
extra cancelling operation; all probes discarded.

### func_80029608 (about 2 minutes)

Whole-word GPU packets, typed SVECTOR source arrays and a natural cull
continuation tie 147 / 4417 / 1052 vs 1072 B. Real loop-scoped packet counts
passed through the required GPU macros give 142 / 4187 / 1060 B. No manual
link-mask replacement is used. The fresh gain is still not an exact match;
production and the fixture remain unchanged.

### func_8002AEE4 (about 4 minutes)

Actual three/four-word per-face colour records give 136 / 2856 / 988 vs
996 B, with or without the real ModelHead view. Packet counts alone give
146 / 3156 / 996 B; combine the records and counts for 132 / 2816 / 988 B
(the best fresh result, baseline 151 / 3201 / 996 B). A real two-field clip /
depth result record ties 132; a pointer used for both result fields gives
142 / 2950 / 980 B (146 / 2990 without the packet counts). No frame pad is
introduced to force the missing saved register/stack layout. Three initial
scratch-generation identifier typos were corrected before the successful
measurements; those failed compilations are not counted as C-form results.
No exact match; all production code/fixtures retained.

### func_80023144 (about 2 minutes)

A complete whole-word sprite record preserves the genuine 20-byte packet
layout and ties 172 / 4295 / 1316 vs 1320 B. Reuse the consumed coordinate
deltas for tile row/column counters: 203 / 4845 / 1324 B. Complete scroll
arms, each including its real wrap call: 177 / 4620 / 1324 B. Defined low-word
coordinate differences/products with the whole-word sprite also tie baseline.
The camera/record cast-read barriers are not declared solved; no form was
promoted. Previous command-order, read-hoist and packet-size probes are not
repeated.

### func_8002C0C4 (about 2 minutes)

Real per-face colour records, with or without typed vertex arrays, give
295 / 8337 / 1660 vs 1744 B. Named macro packet counts: 298 / 10153 /
1684 B; reusing a consumed vertex index for the first shaded colour:
299 / 8572 / 1660 B. All worsen baseline 279 / 7960 / 1656 B. No new source
or compiler change is retained.

### func_8002B644 (about 2 minutes)

A typed vertex array ties 326 / 9390 / 1728 vs 1796 B. A real four-byte
palette record with separate RGB bytes uses the equivalent per-channel
masked products: 347 / 18891 / 1712 B, with or without the vertex array.
Adding macro packet counts gives 349 / 18600 / 1728 B. The unused fourth
parameter retains its word ABI. No helper or compiler setting is changed;
all probes discarded.

### Tile_faces / func_8002235C (about 4 minutes shared)

The asm follows the face/UV addresses through KUSEG. `PS1_KUSEG_P` of the
masked stored addresses removes the PS1 KSEG0 OR while producing the same
PC expression as the existing `PS1_P(... | PS1_KSEG0_BASE)` (memmap.h).
This C1 form gives 451 / 44201 / 1516 vs 1848 B for func_8002235C.
Standard GPU links (and explicit head length restoration) give 450 / 44226 /
1512 B; the whole-word head-length composition gives 450 / 44201 / 1516 B.
Complete rotation arms: 448 / 45220 / 1592 B; complete rotation/mirror arms:
448 / 47365 / 1704 B. The corner read/write order within each iteration is
preserved; the old four-unrolled-corner form is not repeated. No snapshot
read hoist, changed ABI, undefined pad read, or frame pad is added.

The read-only comparison of the non-pool wrapper func_80021B14 gives
422 / 38925 / 1364 B for KUSEG alone and at best 421 / 38785 / 1364 B for
the word-link form; its lowest line count is 418 / 39897 / 1448 B for rotation
arms. That wrapper is never edited or promoted. Neither shared helper nor
in-pool wrapper has an exact match. No source change is retained.

Nonblocking ruling question: is `addPrimLen(head, packet, len)` followed by
`setlen(head, len)` (or `catPrimLen(head, packet, len)`) accepted C6 macro
composition when the head is a GPU primitive whose length must be restored,
rather than an OT slot? These scratch-only forms miss widely; no MATCHING
claim or source commit rests on an answer.

### Walker bounded retry (about 1 additional minute shared)

Control the outer walk by the end of its real 64-word bitmap array: 44 /
1977 / 420 vs 416 B, with either the original or array-backed record view.
Complete callback-selection arms give 31 / 1992 / 432 B. These exercise
actual array bounds and the allowed complete-arm ruling, not extra pointer
lifetimes or parked constants. The original 22 / 823 / 416 B body remains.

## Excluded entries: unchanged, no new C form

These retain their initial census scores and source at the task base. A low
score does not remove an uninitialized-read, frame, compiler or ABI barrier.
The relevant earlier attempts were consulted; refused forms are not repeated.

| Entry | Reason and evidence |
|---|---|
| `func_800221E0` | Unwritten vector pad consumed by LWC2; mainsixth/mainfourth1/mainrule1 notes and current pad initialization. |
| `func_8002466C` | Original loads three unwritten vector pad halves; mainsixth1 details the extra required stores. |
| `func_8002626C` | Assembly-identical to 2466C; mainbig3 identifies the true family and the same pad barrier. |
| `func_8002196C` | Unwritten vector pad; mainninth1/mainrule1 and source retain the defined-C initialization. |
| `func_80027678` | Original fixed timer address uses LUI/ORI; the 2026-11-04 retry10d ruling refuses a game-variable memmap constant. |
| `func_8002786C` | No one original main sibling proves the complete frame gap; mainrule1 r2 rejects the 534E0 layout. No padding trial repeated. |
| `func_800238B4` | Same fixed timer-address LUI/ORI in its tail (the address at 80023B84/80023BA4); solsw6/mainretry notes and the 11-04 memmap refusal apply. |
| `func_80027F78` | Three position halves plus an unwritten fourth half consumed by LWC2; solsw7 also records the honest shared s16 return-prototype barrier. |
| `Debug_draw_text` | Mixed gp/absolute references; mainsixth1's configured-G sweep found no fitting setting, and this task forbids compiler changes. |
| `func_80024F30` | The chain-head-1 draw boundary requires its safe guard (mainbig3/mainbig5/maintwentyfourth1). |
| `func_80025900` | Same unsafe head-1 draw/split boundaries; mainbig3/mainbig5, with C6 restored in retry10d. |
| `func_80023EA8` | Same documented head-1 guard boundary; mainbig3 explains the invalid load and split handoff. |
| `func_80026B04` | In-pool assembly twin of 23EA8; solsw7/mainbig3 record the same retained boundary guards. |
| `func_80029C18` | Original leaves the three projected vertices' unused pad halves unwritten; source initializes the backing words and solsw7 retains that initialization. No new ruling removes the barrier. |
| `func_80022A94` | Original mid-vector pad halves at sp+6/+E/+16 are unwritten before LWC2; the first RTPT's stores/loads establish this directly. The hand-GTE size gap was already in mainsixth1/mainrule1. |

## Final scope and evidence

**0 promoted / 15 fresh-form misses / 15 excluded and untried.** There are
66 distinct fresh compiled forms plus one baseline control, with 72 total
comparisons (the five tile-helper forms each compare both emitted wrappers).
No comparison is an exact match. All source definitions, compiler settings,
fixtures and names remain at the task base. Every probe was scratch-only;
no new source was committed. The three scanned families have no foreign
members. No permuter, farm test, local PC test, queue action, merge, push or
history rewrite was used. The final report records the new tested tip and
all required checks, independently of the earlier census closeout.

## Remaining measured forms

| Probe | Function | Lines | Score | C / expected bytes |
|---|---|---:|---:|---|
| `bounded_word_packets` | `func_800289A0` | 133 | 6233 | 1076 / 1088 |
| `bounded_vertex_cursor` | `func_800289A0` | 133 | 6233 | 1076 / 1088 |
| `bounded_word_packets_vertex_cursor` | `func_800289A0` | 133 | 6233 | 1076 / 1088 |
| `bounded_packet_words_const` | `func_800289A0` | 158 | 5731 | 1084 / 1088 |
| `bounded_packet_words_live` | `func_800289A0` | 158 | 5731 | 1084 / 1088 |
| `smallmesh_vertex_array` | `func_8002A6E8` | 137 | 3561 | 1128 / 1152 |
| `smallmesh_vertex_face_arrays` | `func_8002A6E8` | 137 | 3561 | 1128 / 1152 |
| `smallmesh_packet_words_const` | `func_8002A6E8` | 133 | 3432 | 1140 / 1152 |
| `smallmesh_packet_words_live` | `func_8002A6E8` | 133 | 3432 | 1140 / 1152 |
| `radial_phase_reuse` | `func_800272D0` | 167 | 6750 | 900 / 936 |
| `radial_phase_reuse_gpu_macro` | `func_800272D0` | 167 | 6750 | 900 / 936 |
| `radial_phase_reuse_word_packet` | `func_800272D0` | 167 | 6750 | 900 / 936 |
| `bounded_scratch_words` | `func_800289A0` | 139 | 7002 | 1044 / 1088 |
| `bounded_scratch_record` | `func_800289A0` | 139 | 7002 | 1044 / 1088 |
| `smallmesh_scratch_words` | `func_8002A6E8` | 154 | 4702 | 1096 / 1152 |
| `model_word_packets` | `func_80029608` | 147 | 4417 | 1052 / 1072 |
| `model_word_packets_vertex_array` | `func_80029608` | 147 | 4417 | 1052 / 1072 |
| `model_word_packets_cull_continue` | `func_80029608` | 147 | 4417 | 1052 / 1072 |
| `model_word_packets_packet_counts` | `func_80029608` | 142 | 4187 | 1060 / 1072 |
| `attributes_colour_records` | `func_8002AEE4` | 136 | 2856 | 988 / 996 |
| `attributes_colour_records_header` | `func_8002AEE4` | 136 | 2856 | 988 / 996 |
| `attributes_packet_counts` | `func_8002AEE4` | 146 | 3156 | 996 / 996 |
| `attributes_colour_records_counts` | `func_8002AEE4` | 132 | 2816 | 988 / 996 |
| `attributes_counts_result_record` | `func_8002AEE4` | 132 | 2816 | 988 / 996 |
| `attributes_counts_result_pointer` | `func_8002AEE4` | 142 | 2950 | 980 / 996 |
| `attributes_result_pointer` | `func_8002AEE4` | 146 | 2990 | 980 / 996 |
| `background_word_sprites` | `func_80023144` | 172 | 4295 | 1316 / 1320 |
| `background_word_sprites_reuse_deltas` | `func_80023144` | 203 | 4845 | 1324 / 1320 |
| `background_word_sprites_complete_scroll` | `func_80023144` | 177 | 4620 | 1324 / 1320 |
| `background_word_sprites_defined_distance` | `func_80023144` | 172 | 4295 | 1316 / 1320 |
| `flatshade_colour_records` | `func_8002C0C4` | 295 | 8337 | 1660 / 1744 |
| `flatshade_colour_vertex_records` | `func_8002C0C4` | 295 | 8337 | 1660 / 1744 |
| `flatshade_colour_records_counts` | `func_8002C0C4` | 298 | 10153 | 1684 / 1744 |
| `flatshade_colour_records_reuse_index` | `func_8002C0C4` | 299 | 8572 | 1660 / 1744 |
| `vertexshade_vertex_array` | `func_8002B644` | 326 | 9390 | 1728 / 1796 |
| `vertexshade_palette_channels` | `func_8002B644` | 347 | 18891 | 1712 / 1796 |
| `vertexshade_palette_vertex_arrays` | `func_8002B644` | 347 | 18891 | 1712 / 1796 |
| `vertexshade_palette_packet_counts` | `func_8002B644` | 349 | 18600 | 1728 / 1796 |
| `tile_kuseg_tables` | `func_8002235C` | 451 | 44201 | 1516 / 1848 |
| `tile_kuseg_tables` | `func_80021B14` | 422 | 38925 | 1364 / 1740 |
| `tile_kuseg_gpu_links` | `func_8002235C` | 450 | 44226 | 1512 / 1848 |
| `tile_kuseg_gpu_links` | `func_80021B14` | 421 | 38830 | 1360 / 1740 |
| `tile_kuseg_gpu_word_links` | `func_8002235C` | 450 | 44201 | 1516 / 1848 |
| `tile_kuseg_gpu_word_links` | `func_80021B14` | 421 | 38785 | 1364 / 1740 |
| `tile_kuseg_rotation_arms` | `func_8002235C` | 448 | 45220 | 1592 / 1848 |
| `tile_kuseg_rotation_arms` | `func_80021B14` | 418 | 39897 | 1448 / 1740 |
| `tile_kuseg_orientation_arms` | `func_8002235C` | 448 | 47365 | 1704 / 1848 |
| `tile_kuseg_orientation_arms` | `func_80021B14` | 420 | 41686 | 1560 / 1740 |
| `walker_bitmap_bound` | `func_80024BAC` | 44 | 1977 | 420 / 416 |
| `walker_array_bitmap_bound` | `func_80024BAC` | 44 | 1977 | 420 / 416 |
| `walker_complete_callback_arms` | `func_80024BAC` | 31 | 1992 | 432 / 416 |
