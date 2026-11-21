# m7-mainretry5 r1: main FUNCTIONAL retries (lane4)

Step 0: all 40 eligible mainretry4 functions remeasured before code edits on
master merge `b313cacd2a0b4d7170eea7faa68bdc5412a04714` (2026-10-31).
Every measurement used `tools/diff.py FUNC --nonmatching`; normal diff exit 1
means a completed nonmatch measurement. Original main compiler settings retained.
`tools/dupes.py --list` checked: no pool function shares an active foreign-overlay
family; the 24BAC/267AC pair is in the same owned main unit. All expected sizes
are <= 1,000 bytes. The brief's excluded D1 functions are outside this pool.

## Step 0 inventory

The newest prior record for every row is `docs/hard-m7-mainretry4.md`, Retry figures.
Its retained form or last attempt is reproduced below. The eight unreached rows
also inherit the earlier attempts cited in the retry log below.

| Function | Lines off | C / expected B | Newest prior note / attempted form |
|---|---:|---:|---|
| `func_80027678` | 41 | 500 / 500 | mainretry4: Typed PL_WORK for both players, selector reload after projection, unsigned timer wrap; frame, timer address load and relocations remain. |
| `func_800441CC` | 65 | 572 / 592 | mainretry4: Nested kind dispatch and unsigned squared-distance sum; kind branches, distance registers and drawing tails remain. |
| `Camera_reverse_transition` | 67 | 316 / 316 | mainretry4: Direct transition byte at use; camera/vector snapshots did not improve register and load order. |
| `Light_stage_models` | 25 | 520 / 524 | mainretry4: Typed HED records and column RGB, KUSEG header; item/counter registers, a four-byte body gap and relocations remain. |
| `func_8004E750` | 71 | 704 / 704 | mainretry4: 16 typed bounds/guard/product forms; no improvement; original retained. |
| `Moji_cmd_B8_answer_list_build` | 55 | 928 / 928 | mainretry4: 16 flag, loop, height and nested-condition forms; no improvement; original retained. |
| `func_80027D94` | 67 | 460 / 484 | mainretry4: KUSEG record/vertex translation; typed fog and counter forms rejected; primitive registers and GTE masks remain. |
| `func_8004ECD0` | 77 | 704 / 704 | mainretry4: 16 typed bounds/guard/product forms; no improvement; original retained. |
| `func_8005BCE4` | 51 | 552 / 556 | mainretry4: Actual four-byte gradient records, per-store slot reload; allocation registers and gradient base scheduling remain. |
| `func_8003A264` | 28 | 336 / 336 | mainretry4: Shared camera block and strict shorter-arc test; source/global loads and copy registers remain. |
| `func_80027BE0` | 70 | 396 / 436 | mainretry4: Same KUSEG record/vertex form as quad; typed fog forms rejected; primitive registers and GTE masks remain. |
| `func_8004920C` | 58 | 592 / 572 | mainretry4: Typed cell, chain, box and parts plus complete eight-byte point snapshot; copy/loop registers and frame remain. |
| `func_80048EA4` | 66 | 904 / 872 | mainretry4: Typed cells, bounds and parts, KUSEG chain and aligned-independent point snapshot; copy/loop registers and frame remain. |
| `func_80039630` | 38 | 440 / 440 | mainretry4: Shared camera block; global references and final follow-player loads remain. |
| `func_80067E6C` | 75 | 372 / 396 | mainretry4: Actual b/c sub-record of each complete 16-byte parent; table and destination address registers remain. |
| `func_800501E8` | 88 | 532 / 536 | mainretry4: Explicit signs and inclusive magnitude comparison; mode dispatch and vector registers remain. |
| `func_80061C50` | 96 | 412 / 444 | mainretry4: 16 typed vertex/packet/advance forms; no improvement; original retained. |
| `func_8004EF90` | 93 | 412 / 448 | mainretry4: Typed bounds and explicit unsigned edge-sum/product wrap; edge registers and final division/branches remain. |
| `func_8004AF28` | 72 | 720 / 696 | mainretry4: Typed cells, bounds and parts; reverse loop and whole point snapshot; copy/dispatch registers remain. |
| `func_80061E0C` | 90 | 552 / 540 | mainretry4: Complete Packet20, real returned primitive address and whole-word libgpu links; tag/store registers remain. |
| `func_80024BAC` | 22 | 416 / 416 | mainretry4: Expand forwarding body with typed Record12/Tail8, real ModelFn and explicit SRAV masking; relocations and loop registers remain. |
| `func_80061A2C` | 111 | 528 / 548 | mainretry4: 16 typed vertex/packet/advance forms; no improvement; original retained. |
| `func_80049470` | 109 | 768 / 764 | mainretry4: Typed cells, bounds and parts, reverse loop and whole point snapshot; copy and loop registers remain. |
| `func_80027F78` | 118 | 864 / 932 | mainretry4: Defined negative fixed-point doubling; typed fog/loop forms rejected; original code generation retained. |
| `func_8004FF14` | 114 | 744 / 724 | mainretry4: Typed Point6 and unsigned low-word products; mode, division and vector registers remain. |
| `func_8002D9A0` | 125 | 824 / 740 | mainretry4: 16 queue/packet/snapshot forms; lower-line loop has a worse score and was rejected; original retained. |
| `func_80040818` | 125 | 760 / 724 | mainretry4: Complete byte-aligned point snapshots and defined fixed-point shifts; typed variants worse; retained code generation. |
| `Effect_draw_radial_lines` | 78 | 924 / 928 | mainretry4: Assembly-supported byte arm/segment and halfword radius/step; phase/amplitudes stay full width; address and trig registers remain. |
| `func_8004EA10` | 134 | 660 / 704 | mainretry4: Eight raw/typed sum/product forms; typed form has fewer lines but worse score and was rejected; original retained. |
| `func_8003A918` | 122 | 808 / 780 | mainretry4: Typed Prim16, KUSEG pointer and natural maximum-absolute-component form; normal/scaling registers and frame remain. |
| `func_8003606C` | 78 | 452 / 552 | mainretry4: Complete typed pool records and inline loops with player snapshot, unsigned squared sum and strict cutoff; player/loop addresses and flag branch remain. |
| `func_80037FB4` | 106 | 908 / 880 | mainretry4: Actual VECTOR/MATRIX copies, defined low-word arithmetic and five-bit variable shifts; complete offsets before backing up globals (including input alias); frame and vector/trig registers remain. |
| `func_800238B4` | 147 | 872 / 852 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Fixture required before retry. |
| `func_8004F150` | 152 | 736 / 764 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_8002E7A8` | 161 | 412 / 680 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_80051BE4` | 142 | 700 / 804 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Fixture required before retry. |
| `func_80047354` | 204 | 668 / 848 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_800272D0` | 210 | 952 / 936 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_8002E3D0` | 214 | 980 / 984 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_8002AEE4` | 251 | 600 / 996 | mainretry4: Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |

## Retry figures

All twelve changed bodies also beat their originals with the final surrounding
code held fixed. The isolated comparisons remove relocation-context ambiguity:
contact 51BE4 is 151 lines / score 12884 before, 147 / 12694 after (190 points better).
The Start column retains the original Step 0 figures for provenance.

| Function | Start | End | Form | C / expected B | Attempt and remaining difference |
|---|---:|---:|---|---:|---|
| `func_800238B4` | 147 | 115 | FUNCTIONAL | 812 / 852 | Grouped real GTE matrix/translation interfaces and unsigned timer wrap. Fresh ELF: 115 lines, score 4371 versus 7655. Load scheduling, frame and calls remain. |
| `func_8004F150` | 152 | 138 | FUNCTIONAL | 700 / 764 | Complete 0x6C work and eight-byte input box records; 32-bit boundary calculation before halfword truncation. Edge, clipping and store registers remain. |
| `func_8002E7A8` | 161 | 117 | FUNCTIONAL | 548 / 680 | Inline complete pool resets in assembly clear/counter order. Fresh ELF: 117 lines, score 6820 versus 15251. Pool bases and loop registers remain. |
| `func_80051BE4` | 142 | 147 | FUNCTIONAL | 704 / 804 | Complete 0x78 work record and assembly load/store order fix demonstrated source/work overlap bug; address arithmetic precedes pointer conversion. Fresh ELF: lines 142 to 147, score 12699 to 12694, size 700 to 704 B toward 804 B. With surrounding final code held fixed, the original body measures 151 lines / score 12884 versus the retained 147 / 12694, a 190-point improvement. Dispatch and retry registers remain. |
| `func_80047354` | 204 | 153 | FUNCTIONAL | 768 / 848 | Mode-specific stores, explicit child kinds and matrix-word zeros. Fresh ELF: 153 lines, score 9548 versus 14953. Mode and allocation registers remain. |
| `func_800272D0` | 210 | 141 | FUNCTIONAL | 908 / 936 | UV-at-test and split texture-page arms. Fresh ELF: 141 lines, score 6115 versus 15083. Projection/UV registers and branches remain. |
| `func_8002E3D0` | 214 | 214 | FUNCTIONAL | 992 / 984 | Complete 0x100 control block with byte-indexed projected buffers; unsigned depth keeps the right shift logical. Standard addPrimLen retained. Global references and GTE/loop registers remain; score 14910 to 14197 with equal lines and size 980 to 992 B. |
| `func_8002AEE4` | 251 | 217 | FUNCTIONAL | 864 / 996 | Separate triangle/quad loops; complete per-vertex coordinate snapshots and standard addPrimLen. GTE loads, packet stores and registers remain. |
| `func_80024BAC` | 22 | 22 | FUNCTIONAL | 416 / 416 | Four new counted bitmap-group/distance-band forms all remain 22 lines, 416 B. Original restored; owned twin 267AC unchanged. Body restored exactly; final 22 lines / score 683 includes neighboring-function relocation changes. |
| `Light_stage_models` | 25 | 25 | FUNCTIONAL | 520 / 524 | Typed item traversal gave a provisional 12-line stale-ELF result; fresh ELF is unchanged 25 / 520, score 230. Original restored; no gain. |
| `func_8003A264` | 28 | 28 | FUNCTIONAL | 336 / 336 | Low-word unsigned arc-length and unsigned-yaw forms give 43 / 44 lines, 336 B; original 28-line form restored. |
| `func_80039630` | 38 | 38 | FUNCTIONAL | 440 / 440 | State switch gives 77 lines, 448 B; original 38-line / 440 B form restored. |
| `func_80027678` | 41 | 43 | FUNCTIONAL | 500 / 500 | Combined guards and unsigned flags give 25 / 500 but score 734 versus 424; rejected despite fewer lines. Body restored exactly; final 43 lines / score 434 includes neighboring-function relocation changes. |
| `func_8005BCE4` | 51 | 50 | FUNCTIONAL | 552 / 556 | Four explicit gradient rows give 304 / 1404 (score 24665); original restored. Body restored exactly; final 50 lines / score 2965 includes neighboring-function relocation changes. |
| `func_8004920C` | 58 | 58 | FUNCTIONAL | 592 / 572 | Independent two-word and word-array point snapshots both give 66 / 616 (score 2147); original restored. |
| `func_800441CC` | 65 | 65 | FUNCTIONAL | 572 / 592 | Accumulated distance, complete player record and both give 62 / 572, 63 / 572 and 66 / 572, each with a worse score; original restored. |
| `func_80048EA4` | 66 | 66 | FUNCTIONAL | 904 / 872 | Independent two-word and word-array point snapshots both give 70 / 928 (score 2202); original restored. |
| `func_80027D94` | 67 | 65 | FUNCTIONAL | 452 / 484 | One index-word snapshot supplies RTPT and the fourth vertex, as in the assembly. Primitive/GTE registers and tag-mask materialization remain. |
| `Camera_reverse_transition` | 67 | 67 | FUNCTIONAL | 316 / 316 | Two eight-byte halves per vector give 65 / 340; rejected for the larger copy form. Original 67 / 316 retained. |
| `func_80027BE0` | 70 | 70 | FUNCTIONAL | 396 / 436 | Index snapshot gives 71 / 392; named GTE outputs and combined form 77 / 380. All worsen lines/score; original restored. |
| `func_80067E6C` | 75 | 75 | FUNCTIONAL | 372 / 396 | Source word-pair cursor gives 90 / 344 (score 4895); original restored. |
| `func_800501E8` | 88 | 88 | FUNCTIONAL | 532 / 536 | Separate mode-bit dispatch gives 101 / 472 (score 5409); original restored. |
| `func_8004EF90` | 93 | 87 | FUNCTIONAL | 428 / 448 | Complete contiguous 0x6C diamond work record. Signed boundary and store scheduling remain. |
| `func_8004AF28` | 72 | 69 | FUNCTIONAL | 720 / 696 | Complete 16-byte collision boxes and 12-byte chain records. Fresh ELF: 69 lines, score 1701 versus 1716. Loop, callee and coordinate registers remain. |
| `func_80061E0C` | 90 | 90 | FUNCTIONAL | 552 / 540 | Life-unit induction gives 108 / 568; comparing the last cell against life times sixteen gives 102 / 552. Both worsen lines and score; original restored. |
| `func_80049470` | 109 | 106 | FUNCTIONAL | 768 / 764 | Complete 16-byte height boxes and 12-byte chain records. Fresh ELF: 106 lines, score 3627 versus 3642. Callback and result registers remain. |
| `func_80027F78` | 118 | 118 | FUNCTIONAL | 864 / 932 | SVECTOR projection gave provisional 112 / 864; fresh ELF is unchanged 118 / 864, score 5205. Original restored; no gain. |
| `func_8004FF14` | 114 | 114 | FUNCTIONAL | 744 / 724 | Separate mode-bit selection gives 116 / 668 (score 7311); original 114 / 744 restored. |
| `func_80040818` | 125 | 125 | FUNCTIONAL | 760 / 724 | Scalar displacement components give 130 / 760 (score 5745); original 125 / 760 restored. |
| `Effect_draw_radial_lines` | 78 | 81 | FUNCTIONAL | 924 / 928 | Complete radial-record alternative had no final-context gain. Original body restored exactly. Final 81 / 924, score 3795, versus Step 0 78 / 924, score 3780: changed local-callee relocation context from the neighboring 47354 retry. |
| `func_8003A918` | 122 | 122 | FUNCTIONAL | 808 / 780 | Vertex-at-a-time edge differences give 124 / 808 (score 8116); original 122 / 808 restored. |
| `func_8003606C` | 78 | 78 | FUNCTIONAL | 452 / 552 | Accumulated distance gave a provisional score 3765; fresh ELF is unchanged 78 / 452, score 3795. Original restored; no gain. |
| `func_80037FB4` | 106 | 106 | FUNCTIONAL | 908 / 880 | One complete 32-byte MATRIX snapshot gives 132 / 940 (score 10176); original matrix copy and explicit padding-byte preservation restored. |



## Retry log

The iteration figures below are provisional logs from stale linked-ELF comparisons.
A final fresh-link audit supersedes those numbers: the Retry figures table and
Next ranking are authoritative. Four apparent gains were restored in new commits.
The contact form fixes a real overlap bug and lowers the primary diff score by
five, while increasing differing lines from 142 to 147; this tradeoff is explicit.

### func_800238B4

Earlier `hard-m7-mainuntried2.md` records per-word C matrix loads and the handwritten
GTE scheduling gap. Fresh approach: the existing grouped `gte_ctc2_rt` and
`gte_ctc2_tr` interfaces, after an independent scene fixture in its own commit.
The baseline passes 1,396 checks; changing the slot kind 0x33 to 0x32 fails
172 checks (exit 1). The restored source passes again. Existing player sequence
fixture also passes 21,701 checks with the shared VSync dispatch.

### func_80051BE4 fixture first

The new instruction-derived queue oracle covers signed kinds and arguments, all eight
valid kinds, invalid kinds, self-skip, empty queues, call-time work-block images,
result truncation, retry exits and queue resets. Callee doubles fingerprint the full
RAM image at every call and mutate an object coordinate; final RAM is compared byte
for byte. Baseline and restoration pass 3,370 checks. Reducing the retry cap from nine
to eight fails 346 checks (exit 1). This fixture is committed before production retry.

### First eight retries

238B4: grouped interfaces give 95 lines / 812 B; an indexed GTE word view gives
110 / 844 and was rejected. No handwritten scheduling gap is introduced.
4F150: typed scratch and box fields give 140 / 732; keeping calculated edges in
32 bits until their assembly stores gives 138 / 700.
2E7A8: indexed complete pool records give 106 / 548; row indexing, do-loops and
countdown forms give 106 / 576. Pool clear sizes and slot count remain exact.
51BE4: ordered byte work stores give 135 / 700 (score 12674); the complete typed
work record gives 135 / 704 (score 12634), retained. Separate duplicated work
arms score 10504 but worsen the line count to 166 and size to 896 B, rejected.
Four extra fixture rows alias the object's Z source with the first work field.
Preloading Z before X is stored fails five checks; assembly order passes 3441.
47354: mode stores give 187 / 692, explicit child kinds 152 / 764, and explicit
matrix-word state 151 / 768. The unused loop index is removed.
272D0: scalar UVs and direction rows give 161 / 900, separate texture arms
137 / 908. No UV is precomputed before the assembly's corresponding branch.
2E3D0: literal primitive tag writes give no gain (215 lines), so the normal
libgpu interfaces are kept. Logical depth shift with the unsupported array form gave 213 / 984; it is
rejected. The final control-prefix / raw-buffer form gives 214 / 992, score
14197 versus starting 14910 (lines equal; size rises 980 to 992 B). The final
control record ends at 0x100; projected buffers keep the assembly byte-indexed
address range rather than introducing 128-entry C array bounds. The fixture
sweeps the full byte range and compares the full 0x600-byte touched window.
2AEE4: separate face loops give 217 / 864. Individual corner unrolling gives
229 / 1240; saved GTE values 231 / 1264, rejected. Both tag paths use addPrimLen.
All eight remain FUNCTIONAL; none reaches the eight-line permuter threshold.

### Closest retries

24BAC: counted 64-group, 32-group and combined forms, then a distance-band
offset variable, each give 22 lines / 416 B. Original restored.
3A538: typed item++ gives 12 / 520 (score 165, starting score 230); item[j >> 1]
gives 22 / 528 (score 1205), rejected. The real callee still receives u8 *.
3A264: wrapped unsigned arc lengths give 43 / 336; unsigned yaws 44 / 336.
39630: a state switch gives 77 / 448. Both original functions restored.

### Later retries

27678: combining guards or using unsigned flags reduces lines but worsens the
score from 424 to 734; rejected. 5BCE4: four explicit gradient rows are much worse;
per-byte slot-pointer reloads remain intact. 4920C / 48EA4: independent word
snapshots and word-array snapshots both spill more, rejected. 441CC: accumulated
squared distances and the complete player record each worsen the score despite
some lower line counts, rejected.
27D94: one real index word is used by all three input vertices and the fourth,
as the assembly's a3 snapshot does. It improves 67 / 460 (score 4510) to 65 / 452
(score 4065). Named GTE results give 73 / 444 and the combined form 71 / 436,
rejected. Quad, triangle and caller fixtures pass 3135 / 3123 / 2593 checks.
394AC: two eight-byte halves per vector give 65 / 340 (score 5225), rejected
in favor of the complete vector copy at 67 / 316. 27BE0: the index snapshot
and named GTE results worsen lines and score; the original is restored.
67E6C: a source word-pair cursor gives 90 / 344 (score 4895), rejected.
501E8: selecting the two mode bits separately preserves edge/coordinate load
order but gives 101 / 472 (score 5409), rejected.

### Remaining eleven retries

4AF28 and 49470: replace the partial bounds view plus raw box-tail loads with
complete 16-byte boxes and 12-byte chain records. They retain 65 / 720 (score
1681, from 1716) and 104 / 768 (score 3617, from 3642), respectively.
3606C: accumulate X and Z squared distances in the assembly order. Lines and
bytes stay 78 / 452; score improves 3795 to 3765 in the three pool walks.
47EC8: one complete 0x48 radial record gives 70 / 924 (score 3740, from 3780).
4EF90: the actual contiguous diamond work fields give 87 / 428 (score 4895,
from 7330); full-width calculated edges give 91 / 416 and are rejected.
27F78: an SVECTOR projection input gives 112 / 864 (score 5165).
61E0C: life-unit induction and a scaled last-cell comparison worsen lines and
score. 37FB4: a whole MATRIX byte snapshot worsens both. 4FF14: separate
mode-bit dispatch worsens lines and score. 3A918: vertex-at-a-time edge
calculations worsen lines and score. 40818: scalar displacement components
worsen lines and score. Those five original functions are restored.
The six retained forms pass 16237 / 4566 / 10836 / 204800 / 315931 / 4560
focused checks, in the function order 4AF28 / 49470 / 3606C / 47EC8 / 4EF90 / 27F78.

## Next ranking

All forty remain FUNCTIONAL. Twelve forms have a lower primary diff score;
twenty-one tried bodies are restored, and seven specified functions are skipped.
All thirty-three non-skipped candidates were reached. The minimum is 22 lines,
so no permuter run is required. Contact 51BE4 has five more differing lines and
a five-point lower score, and fixes the demonstrated alias failure.
All forty endpoints were measured again against the final fresh ELF. Unchanged
bodies can have different distances when neighboring code moves local callees.

| Rank | Function | Lines | C / expected B | This round |
|---:|---|---:|---:|---|
| 1 | `func_80024BAC` | 22 | 416 / 416 | retried, restored; relocation context shifted |
| 2 | `Light_stage_models` | 25 | 520 / 524 | retried, restored |
| 3 | `func_8003A264` | 28 | 336 / 336 | retried, restored |
| 4 | `func_80039630` | 38 | 440 / 440 | retried, restored |
| 5 | `func_80027678` | 43 | 500 / 500 | retried, restored; relocation context shifted |
| 6 | `func_8005BCE4` | 50 | 552 / 556 | retried, restored; relocation context shifted |
| 7 | `func_8004920C` | 58 | 592 / 572 | retried, restored |
| 8 | `func_80027D94` | 65 | 452 / 484 | improved |
| 9 | `func_800441CC` | 65 | 572 / 592 | retried, restored |
| 10 | `func_80048EA4` | 66 | 904 / 872 | retried, restored |
| 11 | `Camera_reverse_transition` | 67 | 316 / 316 | retried, restored |
| 12 | `func_8004AF28` | 69 | 720 / 696 | improved |
| 13 | `func_80027BE0` | 70 | 396 / 436 | retried, restored |
| 14 | `func_8004E750` | 71 | 704 / 704 | skipped; no new idea |
| 15 | `Moji_cmd_B8_answer_list_build` | 73 | 928 / 928 | skipped; no new idea; relocation context shifted |
| 16 | `func_80067E6C` | 75 | 372 / 396 | retried, restored |
| 17 | `func_8004ECD0` | 77 | 704 / 704 | skipped; no new idea |
| 18 | `func_8003606C` | 78 | 452 / 552 | retried, restored |
| 19 | `Effect_draw_radial_lines` | 81 | 924 / 928 | retried, restored; relocation context shifted |
| 20 | `func_8004EF90` | 87 | 428 / 448 | improved |
| 21 | `func_800501E8` | 88 | 532 / 536 | retried, restored |
| 22 | `func_80061E0C` | 90 | 552 / 540 | retried, restored |
| 23 | `func_80061C50` | 96 | 412 / 444 | skipped; no new idea |
| 24 | `func_80037FB4` | 106 | 908 / 880 | retried, restored |
| 25 | `func_80049470` | 106 | 768 / 764 | improved |
| 26 | `func_80061A2C` | 111 | 528 / 548 | skipped; no new idea |
| 27 | `func_8004FF14` | 114 | 744 / 724 | retried, restored |
| 28 | `func_800238B4` | 115 | 812 / 852 | improved |
| 29 | `func_8002E7A8` | 117 | 548 / 680 | improved |
| 30 | `func_80027F78` | 118 | 864 / 932 | retried, restored |
| 31 | `func_8003A918` | 122 | 808 / 780 | retried, restored |
| 32 | `func_8002D9A0` | 125 | 824 / 740 | skipped; no new idea |
| 33 | `func_80040818` | 125 | 760 / 724 | retried, restored |
| 34 | `func_8004EA10` | 134 | 660 / 704 | skipped; no new idea |
| 35 | `func_8004F150` | 138 | 700 / 764 | improved |
| 36 | `func_800272D0` | 141 | 908 / 936 | improved |
| 37 | `func_80051BE4` | 147 | 704 / 804 | score improved; overlap fix, +5 lines |
| 38 | `func_80047354` | 153 | 768 / 848 | improved |
| 39 | `func_8002E3D0` | 214 | 992 / 984 | improved |
| 40 | `func_8002AEE4` | 217 | 864 / 996 | improved |
