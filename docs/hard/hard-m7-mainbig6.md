# mainbig6: remaining large main FUNCTIONALs

Merged baseline: `dcb6b2143f026de05496bc37bcbdd89a4d9751d7`.
`tools/dupes.py --list`: none of these four has an active-overlay duplicate.

| Function | Start lines off | Built/expected B | Newest recording hard log |
| --- | ---: | ---: | --- |
| `func_80021B14` | 433 | 32/1740 | `hard-m7-mainbig5.md` |
| `func_8002235C` | 460 | 32/1848 | `hard-m7-mainbig5.md` |
| `func_800329D4` | 522 | 344/1996 | `hard-m7-mainbig5.md` |
| `func_8004BDC8` | 2565 | 2140/9532 | `hard-m7-mainbig5.md` |

Distances measured with `tools/diff.py FUNC --nonmatching` after `make expected`.
The renderer entries are forwarders; the shared body is outside their symbol extents.

## Renderer pair

The independent `Tile_faces` test landed first in `5f87bb49c`, before source
probes. Its first valid run rejected 64 dirty-OT cases in the old C; GTE and
callback traces agreed. The assembly ORs the entire old slot into the packet
and clears the slot's high byte. The shared fix preserves those whole-word
stores and gives coordinate products defined modulo-32-bit semantics, with
SLLV counts masked to 31. Face corners, UV records, tile headers and packets
now have checked PS1 layouts. No compiler flags changed (`-O2 -G32`).

| Function | Start | End | Form | Built/expected B | Remaining difference |
| --- | ---: | ---: | --- | ---: | --- |
| `func_80021B14` | 433 | 427 | FUNCTIONAL | 1384/1740 | Inlined shared typed body; corner loop, packet selection and allocation differ from scalar asm |
| `func_8002235C` | 460 | 455 | FUNCTIONAL | 1532/1848 | Same typed form; additional subdivision paths and register allocation differ |

Typed non-inline still produced 32-byte forwarders (433/460 lines). Ordinary
`static inline` improved both. Four expanded corner blocks produced 431/455
lines at 1576/1720 B and were rejected in favour of the loop. The body stays
FUNCTIONAL; neither is within eight lines, so no permuter is warranted.

## Packed pose frames

| Function | Start | End | Form | Built/expected B | Remaining difference |
| --- | ---: | ---: | --- | ---: | --- |
| `func_800329D4` | 522 | 474 | FUNCTIONAL | 2008/1996 | Explicit padded vectors and word extraction; original scratchpad in-place unpacking, table dispatch and register allocation differ |

Ordinary inline helpers gave 503 lines at 1132 B. Explicit typed vector stores
with word-window field extraction gave 476 lines at 2004 B; extracting by
three-word groups gave 487 at 2016 B and was rejected. Selecting both frame-list
slots before resolving the frame pointers gave the retained 474-line form.
The pre-existing two independent models pass all 13,312 checks across every
selector, bank flag combination, scratchpad fill and shared-frame cases.
The original final-component overwrite quirk and untouched vector pads remain.
A production hand mutant taking root x from field 1 instead of field 0 fails
6,656 of the 13,312 checks.

## Box-part collision dispatcher

| Function | Start | End | Form | Built/expected B | Remaining difference |
| --- | ---: | ---: | --- | ---: | --- |
| `func_8004BDC8` | 2565 | 1707 | FUNCTIONAL | 9064/9532 | Single 86-entry shape switch with ordinary inline shape/after helpers; shared finish calls, arithmetic ordering and allocation still differ |

Inlining everything in the original three-switch body gave 2659 lines at
12224 B, so was rejected. Inlining only the six shape helpers gave 2120 at
8632 B. The single-switch form with the same six helpers gave 1726 at 8996 B;
ordinary inlining of both contact-after helpers gave the retained 1707 at
9064 B. Extra common-tail inlining worsened these figures. Per-case contact
setup and the real contact call sequence are preserved; no callee signature
or compiler flag changed.

The retained collision form passes 400,075 checks (179 literal rows and
399,353 nontrapping cases; 647 original division traps skipped), plus the
21,584-check `func_8004B6AC` and 13,661-check `func_8004B414` caller tests.
A production hand mutant changing the lower bound from `<` to `<=` is
rejected by literal row 1 (exactly at the lower bound) and 498 total checks.

## Next round, ranked

No requested function was left unreached. All four remain FUNCTIONAL, ranked
by final distance: `func_80021B14` (427), `func_8002235C` (455),
`func_800329D4` (474), `func_8004BDC8` (1707). None is within eight lines,
so no permuter run is required. No naming promotion or D1 flag decision.
