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
