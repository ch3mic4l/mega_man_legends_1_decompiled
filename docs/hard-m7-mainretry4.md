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
| `func_800394AC` | `main/game_80037534` | 71 | 71 | 316 / 316 | eligible; existing fixture |
| `func_8003A538` | `main/game_80037534` | 71 | 71 | 536 / 524 | eligible; fixture required before retry |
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
| `func_80047EC8` | `main/game_80047318` | 128 | 128 | 860 / 928 | eligible; existing fixture |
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
| `func_80027678` | 70 | 43 | FUNCTIONAL | 500 / 500 | Natural 0x20 frame against original 0x28; timer base addiu against ori; relocation references. Typed player records, selector reload, unsigned timer differences. |
| `func_800441CC` | 70 | 65 | FUNCTIONAL | 572 / 592 | Nested kind dispatch and unsigned squared-distance sum; remaining kind branches, distance registers and drawing tails. |
| `func_800394AC` | 71 | 66 | FUNCTIONAL | 316 / 316 | Direct byte load for the camera transition; vector snapshots and camera sub-records did not improve it. Register and global-load order remain. |
| `func_8003A538` | 71 | 23 | FUNCTIONAL | 520 / 524 | Typed HED entries, KUSEG conversion and column-wise colour triples; item/counter registers, 4-byte body gap and relocation references remain. |
| `func_80027D94` | 75 | 67 | FUNCTIONAL | 460 / 484 | KUSEG translation of record and vertex pointers; primitive registers, GTE masks and constant hoists remain. |
| `func_8005BCE4` | 77 | 52 | FUNCTIONAL | 552 / 556 | Typed four-byte gradient records; allocation registers and gradient base/constant scheduling remain. |
| `func_80027BE0` | 80 | 70 | FUNCTIONAL | 396 / 436 | Paired KUSEG record/vertex translation; primitive registers, GTE masks and constant hoists remain. |
| `func_8003A264` | 78 | 25 | FUNCTIONAL | 336 / 336 | Shared camera record and strict shorter-arc comparison; source/global load order and copy/compare registers remain. |
| `func_8004920C` | 84 | 58 | FUNCTIONAL | 592 / 572 | Typed cell, chain, box and part records; complete point snapshot; frame, copy and loop registers remain. |

| `func_80048EA4` | 87 | 66 | FUNCTIONAL | 904 / 872 | Whole point snapshot, typed cell/coordinate/part records and KUSEG chain; copy/loop registers and frame remain. |
| `func_80039630` | 89 | 42 | FUNCTIONAL | 440 / 440 | Shared camera record; global relocation references and final follow-player loads remain. |
| `func_80067E6C` | 89 | 75 | FUNCTIONAL | 372 / 396 | B/c sub-record within each 16-byte parent; table and destination address registers remain. |
| `func_800501E8` | 92 | 88 | FUNCTIONAL | 532 / 536 | Explicit sign branches and direct inclusive magnitude test; mode dispatch and local vector registers remain. |
| `func_8004AF28` | 99 | 72 | FUNCTIONAL | 720 / 696 | Typed cells, coordinate bounds and parts; reverse while loop; snapshot/copy, dispatch and loop registers remain. |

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

### func_800394AC

Typed vector/camera and field-copy forms did not improve the original. Reading the transition
byte directly at its use reduces five differing lines without changing size. Existing fixture
passes 6,027 checks, with literal cases, random states and 15 rejected flawed models.

### func_8003A538

The fixture landed separately in `08bbd861f`, before production changes. It checks whole RAM
at each GTE/item hook, signed light coefficients, colour byte boundaries, zero/one/many HED
entries, all six slots, item counts 0/1/2/31/63 and header sizes 0/1/7/128/255. A five-bit
count-mask mutant fails 198 / 11,518 checks. Restored and revised C pass 12,030 checks; the
related `func_8003A744` fixture passes 2,004. The six-slot typed-node and alternative inner
loop forms did not beat the retained 23 lines. No pad local is used to close the 4-byte gap.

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
source record and alternate condition forms do not beat 25 lines at the exact symbol size.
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
