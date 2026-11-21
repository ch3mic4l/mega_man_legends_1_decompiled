# m7-mainretry4 r1: main FUNCTIONAL retries (lane4)

Step 0 measured all 41 functions from the preceding report's Next table before source edits,
on master merge `7cfbd63702052ffe76290c6a956e564206bf2975` (2026-10-31).
`tools/diff.py FUNC --unit UNIT --nonmatching` completed for every row. Lines count the full
diff, including relocation references; bytes are the compiled / expected symbol sizes.
Compiler settings resolve through `configure.unit_compiler`; no flags or file cuts change.
`tools/dupes.py --list` was rerun; none of the 41 shares a reported family (including uncertain
candidates) with the active overlays st05/st08/st09/st13/st04/st1e/shl_0d/st0c/st0d/st10/st11.
`func_8001B89C` remains measured in the inventory but is excluded by the brief's D1 rule.
Forty retained their preceding measured lines and sizes after the master merge.
The excluded `func_8001B89C` remeasures at 91 rather than 93 lines (676 / 688 B); no body edit is made.

## Step 0 inventory

| Function | Unit | Previous lines | Start lines | C / expected B | Eligibility / fixture |
|---|---|---:|---:|---:|---|
| `func_80027678` | `main/game_800203A8` | 70 | 70 | 476 / 500 | eligible; fixture required before retry |
| `func_800441CC` | `main/game_80043F34` | 70 | 70 | 560 / 592 | eligible; existing fixture |
| `Camera_reverse_transition` | `main/game_80037534` | 71 | 71 | 316 / 316 | eligible; existing fixture |
| `Light_stage_models` | `main/game_80037534` | 71 | 71 | 536 / 524 | eligible; fixture required before retry |
| `func_8004E750` | `main/game_800485E4` | 71 | 71 | 704 / 704 | eligible; existing fixture |
| `Moji_cmd_B8_answer_list_build` | `main/game_800485E4` | 74 | 74 | 928 / 928 | eligible; existing fixture |
| `func_80027D94` | `main/game_800203A8` | 75 | 75 | 472 / 484 | eligible; existing fixture |
| `func_8004ECD0` | `main/game_800485E4` | 77 | 77 | 704 / 704 | eligible; existing fixture |
| `func_8005BCE4` | `main/game_800485E4` | 77 | 77 | 576 / 556 | eligible; existing fixture |
| `func_8003A264` | `main/game_80037534` | 78 | 78 | 332 / 336 | eligible; existing fixture |
| `func_80027BE0` | `main/game_800203A8` | 80 | 80 | 408 / 436 | eligible; existing fixture |
| `func_8004920C` | `main/game_800485E4` | 84 | 84 | 596 / 572 | eligible; existing fixture |
| `func_80048EA4` | `main/game_800485E4` | 87 | 87 | 940 / 872 | eligible; existing fixture |
| `func_80039630` | `main/game_80037534` | 89 | 89 | 440 / 440 | eligible; existing fixture |
| `func_80067E6C` | `main/game_80064060` | 89 | 89 | 388 / 396 | eligible; existing fixture |
| `func_800501E8` | `main/game_800485E4` | 92 | 92 | 532 / 536 | eligible; existing fixture |
| `func_8001B89C` | `main/game_80017618` | 93 | 91 | 676 / 688 | excluded: D1 measure-first; explicitly excluded by this brief |
| `func_80061C50` | `main/game_8005ECE0` | 96 | 96 | 412 / 444 | eligible; existing fixture |
| `func_8004EF90` | `main/game_800485E4` | 97 | 97 | 412 / 448 | eligible; existing fixture |
| `func_8004AF28` | `main/game_800485E4` | 99 | 99 | 720 / 696 | eligible; existing fixture |
| `func_80061E0C` | `main/game_8005ECE0` | 99 | 99 | 596 / 540 | eligible; existing fixture |
| `func_80024BAC` | `main/game_800203A8` | 101 | 101 | 32 / 416 | eligible; fixture required before retry |
| `func_80061A2C` | `main/game_8005ECE0` | 111 | 111 | 528 / 548 | eligible; existing fixture |
| `func_80049470` | `main/game_800485E4` | 116 | 116 | 780 / 764 | eligible; existing fixture |
| `func_80027F78` | `main/game_800203A8` | 118 | 118 | 864 / 932 | eligible; existing fixture |
| `func_8004FF14` | `main/game_800485E4` | 120 | 120 | 768 / 724 | eligible; existing fixture |
| `func_8002D9A0` | `main/game_8002D004` | 125 | 125 | 824 / 740 | eligible; existing fixture |
| `func_80040818` | `main/game_8003BE40` | 125 | 125 | 760 / 724 | eligible; existing fixture |
| `Effect_draw_radial_lines` | `main/game_80047318` | 128 | 128 | 860 / 928 | eligible; existing fixture |
| `func_8004EA10` | `main/game_800485E4` | 134 | 134 | 660 / 704 | eligible; existing fixture |
| `func_8003A918` | `main/game_80037534` | 136 | 136 | 724 / 780 | eligible; fixture required before retry |
| `func_8003606C` | `main/game_800358F0` | 138 | 138 | 212 / 552 | eligible; fixture required before retry |
| `func_80037FB4` | `main/game_80037534` | 147 | 147 | 876 / 880 | eligible; fixture required before retry |
| `func_800238B4` | `main/game_800203A8` | 149 | 149 | 872 / 852 | eligible; fixture required before retry |
| `func_8004F150` | `main/game_800485E4` | 152 | 152 | 736 / 764 | eligible; existing fixture |
| `func_8002E7A8` | `main/game_8002D004` | 161 | 161 | 412 / 680 | eligible; existing fixture |
| `func_80051BE4` | `main/game_800485E4` | 162 | 162 | 700 / 804 | eligible; fixture required before retry |
| `func_80047354` | `main/game_80047318` | 204 | 204 | 668 / 848 | eligible; existing fixture |
| `func_800272D0` | `main/game_800203A8` | 212 | 212 | 952 / 936 | eligible; existing fixture |
| `func_8002E3D0` | `main/game_8002D004` | 214 | 214 | 980 / 984 | eligible; existing fixture |
| `func_8002AEE4` | `main/game_800203A8` | 251 | 251 | 600 / 996 | eligible; existing fixture |

## Retry figures

| Function | Start lines | End lines | Form | C / expected B | Remaining difference / attempt |
|---|---:|---:|---|---:|---|
| `func_80027678` | 70 | 43 | FUNCTIONAL | 500 / 500 | Typed PL_WORK for both players, selector reload after projection, unsigned timer wrap; frame, timer address load and relocations remain. |
| `func_800441CC` | 70 | 65 | FUNCTIONAL | 572 / 592 | Nested kind dispatch and unsigned squared-distance sum; kind branches, distance registers and drawing tails remain. |
| `Camera_reverse_transition` | 71 | 67 | FUNCTIONAL | 316 / 316 | Direct transition byte at use; camera/vector snapshots did not improve register and load order. |
| `Light_stage_models` | 71 | 25 | FUNCTIONAL | 520 / 524 | Typed HED records and column RGB, KUSEG header; item/counter registers, a four-byte body gap and relocations remain. |
| `func_8004E750` | 71 | 71 | FUNCTIONAL | 704 / 704 | 16 typed bounds/guard/product forms; no improvement; original retained. |
| `Moji_cmd_B8_answer_list_build` | 74 | 72 | FUNCTIONAL | 928 / 928 | 16 flag, loop, height and nested-condition forms; no improvement; original retained. |
| `func_80027D94` | 75 | 67 | FUNCTIONAL | 460 / 484 | KUSEG record/vertex translation; typed fog and counter forms rejected; primitive registers and GTE masks remain. |
| `func_8004ECD0` | 77 | 77 | FUNCTIONAL | 704 / 704 | 16 typed bounds/guard/product forms; no improvement; original retained. |
| `func_8005BCE4` | 77 | 51 | FUNCTIONAL | 552 / 556 | Actual four-byte gradient records, per-store slot reload; allocation registers and gradient base scheduling remain. |
| `func_8003A264` | 78 | 28 | FUNCTIONAL | 336 / 336 | Shared camera block and strict shorter-arc test; source/global loads and copy registers remain. |
| `func_80027BE0` | 80 | 70 | FUNCTIONAL | 396 / 436 | Same KUSEG record/vertex form as quad; typed fog forms rejected; primitive registers and GTE masks remain. |
| `func_8004920C` | 84 | 58 | FUNCTIONAL | 592 / 572 | Typed cell, chain, box and parts plus complete eight-byte point snapshot; copy/loop registers and frame remain. |
| `func_80048EA4` | 87 | 66 | FUNCTIONAL | 904 / 872 | Typed cells, bounds and parts, KUSEG chain and aligned-independent point snapshot; copy/loop registers and frame remain. |
| `func_80039630` | 89 | 38 | FUNCTIONAL | 440 / 440 | Shared camera block; global references and final follow-player loads remain. |
| `func_80067E6C` | 89 | 75 | FUNCTIONAL | 372 / 396 | Actual b/c sub-record of each complete 16-byte parent; table and destination address registers remain. |
| `func_800501E8` | 92 | 88 | FUNCTIONAL | 532 / 536 | Explicit signs and inclusive magnitude comparison; mode dispatch and vector registers remain. |
| `func_80061C50` | 96 | 96 | FUNCTIONAL | 412 / 444 | 16 typed vertex/packet/advance forms; no improvement; original retained. |
| `func_8004EF90` | 97 | 93 | FUNCTIONAL | 412 / 448 | Typed bounds and explicit unsigned edge-sum/product wrap; edge registers and final division/branches remain. |
| `func_8004AF28` | 99 | 72 | FUNCTIONAL | 720 / 696 | Typed cells, bounds and parts; reverse loop and whole point snapshot; copy/dispatch registers remain. |
| `func_80061E0C` | 99 | 90 | FUNCTIONAL | 552 / 540 | Complete Packet20, real returned primitive address and whole-word libgpu links; tag/store registers remain. |
| `func_80024BAC` | 101 | 22 | FUNCTIONAL | 416 / 416 | Expand forwarding body with typed Record12/Tail8, real ModelFn and explicit SRAV masking; relocations and loop registers remain. |
| `func_80061A2C` | 111 | 111 | FUNCTIONAL | 528 / 548 | 16 typed vertex/packet/advance forms; no improvement; original retained. |
| `func_80049470` | 116 | 109 | FUNCTIONAL | 768 / 764 | Typed cells, bounds and parts, reverse loop and whole point snapshot; copy and loop registers remain. |
| `func_80027F78` | 118 | 118 | FUNCTIONAL | 864 / 932 | Defined negative fixed-point doubling; typed fog/loop forms rejected; original code generation retained. |
| `func_8004FF14` | 120 | 114 | FUNCTIONAL | 744 / 724 | Typed Point6 and unsigned low-word products; mode, division and vector registers remain. |
| `func_8002D9A0` | 125 | 125 | FUNCTIONAL | 824 / 740 | 16 queue/packet/snapshot forms; lower-line loop has a worse score and was rejected; original retained. |
| `func_80040818` | 125 | 125 | FUNCTIONAL | 760 / 724 | Complete byte-aligned point snapshots and defined fixed-point shifts; typed variants worse; retained code generation. |
| `Effect_draw_radial_lines` | 128 | 81 | FUNCTIONAL | 924 / 928 | Assembly-supported byte arm/segment and halfword radius/step; phase/amplitudes stay full width; address and trig registers remain. |
| `func_8004EA10` | 134 | 134 | FUNCTIONAL | 660 / 704 | Eight raw/typed sum/product forms; typed form has fewer lines but worse score and was rejected; original retained. |
| `func_8003A918` | 136 | 122 | FUNCTIONAL | 808 / 780 | Typed Prim16, KUSEG pointer and natural maximum-absolute-component form; normal/scaling registers and frame remain. |
| `func_8003606C` | 138 | 78 | FUNCTIONAL | 452 / 552 | Complete typed pool records and inline loops with player snapshot, unsigned squared sum and strict cutoff; player/loop addresses and flag branch remain. |
| `func_80037FB4` | 147 | 106 | FUNCTIONAL | 908 / 880 | Actual VECTOR/MATRIX copies, defined low-word arithmetic and five-bit variable shifts; complete offsets before backing up globals (including input alias); frame and vector/trig registers remain. |
| `func_800238B4` | 149 | 149 | FUNCTIONAL | 872 / 852 | Not reached within the task time box; original FUNCTIONAL retained. Fixture required before retry. |
| `func_8004F150` | 152 | 152 | FUNCTIONAL | 736 / 764 | Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_8002E7A8` | 161 | 161 | FUNCTIONAL | 412 / 680 | Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_80051BE4` | 162 | 164 | FUNCTIONAL | 700 / 804 | Not reached within the task time box; original FUNCTIONAL retained. Fixture required before retry. |
| `func_80047354` | 204 | 204 | FUNCTIONAL | 668 / 848 | Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_800272D0` | 212 | 213 | FUNCTIONAL | 952 / 936 | Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_8002E3D0` | 214 | 214 | FUNCTIONAL | 980 / 984 | Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |
| `func_8002AEE4` | 251 | 251 | FUNCTIONAL | 600 / 996 | Not reached within the task time box; original FUNCTIONAL retained. Existing fixture available. |

### func_80027678

Twelve typed-player and ordering-table forms were compiled; the direct table expression with
both players using PL_WORK fields reaches 43 lines. Unsigned timer subtraction has the same
figures and defines counter wrap. Projection may alter the scratch selector, so drawing
reloads it as the assembly does. An unused frame pad or literal timer address is not used.
The fixture landed first in `39cf706cc`. It checks the whole RAM at each call, signed flags,
zero/nonzero project results, selector changes, all five timing outputs and counter wrap.
The wrong timer mask mutant fails 2,938 / 21,462 checks; caching the selected table fails
40 / 21,701. The corrected body passes 21,701 checks. Existing caller, projection and drawing
fixtures pass (39,168 / 4,560 / 2,593 checks). The three other same-unit step routines have
no named fixture; their inactive forwarding paths are covered by final farm tests.

### func_800441CC

The nested kind-1/kind-0 dispatch improves the starting 70 lines to 65. Typed position
sub-record variants, explicit kind-range guards and a shared draw tail did not improve it.
Unsigned products and addition define the assembly's low-word squared-distance sum.
The existing independent fixture passes 89,659 checks, including handlers that alter the record.

### Camera_reverse_transition

Typed vector/camera and field-copy forms did not improve the original. Reading the transition
byte directly at its use improves the form without changing size (67 final full-diff lines). Existing fixture
passes 6,027 checks, with literal cases, random states and 15 rejected flawed models.

### Light_stage_models

The fixture landed separately in `08bbd861f`, before production changes. It checks whole RAM
at each GTE/item hook, signed light coefficients, colour byte boundaries, zero/one/many HED
entries, all six slots, item counts 0/1/2/31/63 and header sizes 0/1/7/128/255. A five-bit
count-mask mutant fails 198 / 11,518 checks. Restored and revised C pass 12,030 checks; the
related `Light_fixed_models` fixture passes 2,004. The six-slot typed-node and alternative inner
loop forms did not beat the retained 25 lines. No pad local is used to close the 4-byte gap.

### func_80027D94

KUSEG pointer conversion follows the assembly's direct addresses and still translates zero
into native low RAM. The quad fixture passes 3,135 checks; the paired triangle fixture
passes 3,123 and their drawing caller passes 2,593. Counter/loop and typed fog sub-record
variants do not improve the retained direct-record form. No constants are parked.

### func_8005BCE4

Four-byte gradient records remove the negative index into the old interior symbol. The
primitive pointer is still reloaded for each byte store, preserving slot-pointer overlap.
Sixteen typed-colour/gradient and eight cursor forms were compiled; the retained form
passes 943,986 checks, including unaligned stores and table/slot aliasing cases.

### func_80027BE0

Applies the same KUSEG translation as the quad builder. The existing triangle fixture
passes 3,123 checks, the quad 3,135 and their drawing caller 2,593. Typed fog and counter
variants did not improve the retained form; no padding local or parked constant is used.

### func_8003A264

The actual 0xE4-byte camera block gives a coherent typed view of its startup fields and
two vectors. Comparing the two arc lengths keeps half-turn ties unchanged. Typed player,
source record and alternate condition forms do not beat the retained form (28 final full-diff lines at the exact symbol size).
The existing fixture covers all 4,096 yaws at zero, neighbouring and exact half-turn
deltas, plus 10,000 random cases. It passes 187,456 checks; changing both strict arc
comparisons to inclusive ones fails 8,193. Restored production passes 187,456 again.

### func_8004920C

The 12-byte cell/chain, 16-byte box and 8-byte part layouts replace interior and negative
offsets. A local eight-byte point snapshot preserves both source words before overlapping
scratchpad stores. Sixteen combinations were measured; the typed form passes 12,262
checks, including overlap, both chain slots, all eight production box tests and whole-memory
comparisons. Existing deliberately flawed models are rejected in the same run.

### func_80048EA4 / func_80039630 / func_80067E6C / func_800501E8

The height probe's eight-byte snapshot preserves byte alignment and overlapping source stores.
Its temporary floor is kept in 32 bits: the branch proves `box[4] < best <= 32767`, so
`best` can be narrowed there without changing its value. The fixture passes 1,434 checks,
including 700 generated scenes, repeated lowerings and fourteen rejected flawed models.
The camera startup uses the same 0xE4-byte record as the short-arc setup; its fixture passes
6,023 checks, including 1,518 far-store controls and nine rejected flawed models.
The record initializer uses each actual eight-byte b/c sub-record at +4 of its own 16-byte
parent. No cursor advances past the parent array. Its fixture passes 189,962 checks.
The movement form keeps the inclusive vertical threshold and the existing call order;
its fixture passes 60,073 checks over all modes, signs and vertical/horizontal branches.

### func_8004AF28

Sixteen cell/coordinate/part and reverse-loop forms were measured. The retained form
removes the interior part cursor and keeps complete point snapshots before scratchpad
stores. Its existing fixture passes; the final farm covers all real table handlers.

### Additional retained retries

The diamond bounds test now uses unsigned low-word edge sums and products, including
12 literal signed-boundary cases (315,931 checks). The height/collision probes use actual
cell, bounds, part and point layouts; focused fixtures pass 4,566 (`49470`), 60,067
(`4FF14`) and 16,237 (`4AF28`) checks. The fog builder's negative shifts use defined
multiplication; its fixture passes 4,560 checks. The ledge check keeps its measured code
generation after rejecting worse typed forms and passes 12,413 checks. The radial-arm
builder narrows only the assembly's byte arm/segment and halfword radius/step, retaining
full-width phases/amplitudes; its fixture passes 204,800 checks.

The status strip uses complete 20-byte packets and the allocator's real address return;
whole-word primitive tags follow C6. Its independent fixture passes 1,549 checks. The
related vertex/packet forms (`61C50`, `61A2C`) and the queue (`2D9A0`) retain their original
forms after measured alternatives fail to improve them. Both bounds-test relatives
(`4E750`, `4ECD0`) and the answer-list builder likewise retain their original forms.
The eight `4EA10` forms include a typed candidate with fewer differing lines but a worse
score; that candidate is rejected.

### Bitmap walker and forwarding entry

The fixture was committed before changing `24BAC`. It independently models all 64 groups
of 32 records, all four callback modes, clearing before callbacks, GTE state and whole RAM
at every callback. Both `24BAC` and its same-form `267AC` entry pass 411,103 checks.
Changing the clip threshold by one fails 56 checks; both restored entries pass again.
The production bodies share complete Record12/Tail8 layouts and the real ModelFn type;
MIPS SLLV/SRAV counts use their low five bits. `267AC` is the same-form propagation outside
the 41-row pool, not an additional inventory attempt.

### Packed lighting (`3A918`)

The independent fixture was committed before this retry. It checks whole RAM at every
cross-product, normalizer and colour call; packed signed X/Z and unsigned negated Y,
zero/one/many records, flags and 0x6882/0x6883/0x6884 scaling boundaries on every axis are
covered. It passes 16,882 checks. Moving the scaling threshold from 0x6883 to 0x6884 fails
12 checks; restoration and both lighting callers pass. The selected typed 16-byte primitive,
KUSEG pointer and natural maximum-absolute-component expression improve the measured
form. Alternative cached maxima, nested branches and pointer forms do not improve it.

### Three distance pools (`3606C`)

The independent fixture was committed first and passes 10,836 checks, covering both players,
all 16/4/32 records, zero flags, odd negative differences and literal sums below, equal to
and above 0x10000000. Changing the strict cutoff to inclusive fails four checks; restoration
passes. Complete pool records and a player position snapshot inline the real loops. Each
signed square is representable; their sum is unsigned. The flag-OR-one test is always true
in the assembly, so all records are intentionally visited. Sixteen forms were measured;
the indexed snapshot with an explicit cutoff branch is retained.

### Camera matrix (`37FB4`)

The fixture was committed before retrying production. It independently checks whole RAM
and scratchpad at each library boundary, both offset vectors, low-word products rounded
down by 12 bits, exact trigonometric call order, matrix copies and previous-vector backup.
The baseline passes 17,901 checks; changing the product shift from 12 to 11 is rejected.
The extended fixture passes 26,227 checks, including input vectors aliased with either
previous-vector global, full-width coordinates/angles, INT_MIN and shifts 32/33/63/255.
The old late-Z-read/early-publication form fails 941 / 22,735 checks on bounded inputs;
all three offsets are now computed before backing up or publishing the previous vector.
The MATRIX copy includes the first apply result in the inverse translation words. Explicit
character stores also preserve its two padding bytes. All RAM and scratchpad bytes are checked.
Transpose and ApplyMatrixLV hooks preserve real pointer-returning signatures, are checked
against the library header, and call through unchanged when inactive. Production candidates
use defined unsigned low-word negation/subtraction and mask variable shifts to five bits.

## Next ranking

All forty eligible functions remain FUNCTIONAL; none reaches the eight-line permuter gate.
The following ranking uses the final full-diff measurements, including relocations.

| Function | Lines | C / expected B | This round |
|---|---:|---:|---|
| `func_80024BAC` | 22 | 416 / 416 | retried |
| `Light_stage_models` | 25 | 520 / 524 | retried |
| `func_8003A264` | 28 | 336 / 336 | retried |
| `func_80039630` | 38 | 440 / 440 | retried |
| `func_80027678` | 43 | 500 / 500 | retried |
| `func_8005BCE4` | 51 | 552 / 556 | retried |
| `func_8004920C` | 58 | 592 / 572 | retried |
| `func_800441CC` | 65 | 572 / 592 | retried |
| `func_80048EA4` | 66 | 904 / 872 | retried |
| `func_80027D94` | 67 | 460 / 484 | retried |
| `Camera_reverse_transition` | 67 | 316 / 316 | retried |
| `func_80027BE0` | 70 | 396 / 436 | retried |
| `func_8004E750` | 71 | 704 / 704 | retried |
| `Moji_cmd_B8_answer_list_build` | 72 | 928 / 928 | retried |
| `func_8004AF28` | 72 | 720 / 696 | retried |
| `func_80067E6C` | 75 | 372 / 396 | retried |
| `func_8004ECD0` | 77 | 704 / 704 | retried |
| `func_8003606C` | 78 | 452 / 552 | retried |
| `Effect_draw_radial_lines` | 81 | 924 / 928 | retried |
| `func_800501E8` | 88 | 532 / 536 | retried |
| `func_80061E0C` | 90 | 552 / 540 | retried |
| `func_8004EF90` | 93 | 412 / 448 | retried |
| `func_80061C50` | 96 | 412 / 444 | retried |
| `func_80037FB4` | 106 | 908 / 880 | retried |
| `func_80049470` | 109 | 768 / 764 | retried |
| `func_80061A2C` | 111 | 528 / 548 | retried |
| `func_8004FF14` | 114 | 744 / 724 | retried |
| `func_80027F78` | 118 | 864 / 932 | retried |
| `func_8003A918` | 122 | 808 / 780 | retried |
| `func_8002D9A0` | 125 | 824 / 740 | retried |
| `func_80040818` | 125 | 760 / 724 | retried |
| `func_8004EA10` | 134 | 660 / 704 | retried |
| `func_800238B4` | 149 | 872 / 852 | not reached |
| `func_8004F150` | 152 | 736 / 764 | not reached |
| `func_8002E7A8` | 161 | 412 / 680 | not reached |
| `func_80051BE4` | 164 | 700 / 804 | not reached |
| `func_80047354` | 204 | 668 / 848 | not reached |
| `func_800272D0` | 213 | 952 / 936 | not reached |
| `func_8002E3D0` | 214 | 980 / 984 | not reached |
| `func_8002AEE4` | 251 | 600 / 996 | not reached |

The final camera audit rejects relying on implicit struct padding: C assignment need not
preserve those two bytes. Explicit character stores preserve the complete 32-byte image.
This defined form is 106 lines / 908 B versus the starting 147 / 876 B; the value-only copy
(97 / 876) is rejected despite its better score. A full memcpy form is 132 / 940 B.

The camera-size correction changes full-diff relocation counts elsewhere in the same unit:
394AC 66 to 67, 3A538 15 to 25, 3A264 25 to 28, and 39630 42 to 38.
Those four production bodies are unchanged by this correction; the final rows above use
the refreshed whole-unit measurements.
