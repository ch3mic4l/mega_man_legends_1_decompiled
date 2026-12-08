# m7-f069fm1: main `Map_ground_height` (F069) to FAKEMATCH(ps1-split, F1, edited body)

F069-Q1 (a) (user 2026-12-07 11:5x) widened MC-Q1's `PS1_COPY_OVERLAP` scope to `Map_ground_height` (572 B, `src/main/game_800485E4.c`).
BASE `e67b555cf9` (the mml1-1.0 merge), lane `lane4`. Every figure below is from an MJS job.

## Landed

The fablepass3 match body (`docs/hard/hard-m7-fablepass3.md`, row 4) re-applied by hand to the BASE body, with the direct copy written as
`PS1_COPY_OVERLAP((Bytes8 *)MEMMAP_PTR(SCRATCHPAD(0xC0)), (Bytes8 *)pos);` (the cast the four sibling probes and `func_80049C54` use)
and the fourth box store as `do { box[3] = org[2] + entry->z1; } while (0);` (F1). `make check` byte-identical at the body commit
`c32f72f347` (MJS 261207-203215-57306d). The functest `src/pc/functest/Map_ground_height.c` stays and runs the promoted C; its scratchpad
0xBC rows prove the PC arm's memmove: a negative control (the PC copy as a forward byte loop, throwaway commit `7a428e4585`, never on the
branch) fails it (MJS 261207-203326-8d2aa1: `pc-functest: FAIL (1487 of 12262 checks, 1 function(s))`, first failing byte scratchpad 0xC4).

## Tries to drop F1 (step 2; each a throwaway commit on top of `c32f72f347`, plain fourth store, MJS build + `tools/diff.py`)

| Try | Form | MJS ID | Result |
| --- | --- | --- | --- |
| v1 (L4) | `u32 type;` in the outer loop block, `type = part->type;` after `part`, the call through `type` (`cf6c155885`) | 261207-204251-f4b7dc | 14 differing lines (score 95) |
| v2 (L2 (b), scope) | `Part *part;` at function scope instead of the loop block (`b5546ed63a`) | 261207-204300-7edd2d | 14 differing lines (score 95) |
| v3 | v1 and v2 together (`4fda51e9c8`) | 261207-204305-b3dca3 | 14 differing lines (score 95) |

All three give the same listing: the entry cursor giv, `part` and the count are permuted over s1/s2/s3 (want s1 = entry+8, s3 = part,
s2 = count; got s3, s2, s1), from `lhu v0,-2(s1)` (0xD60) through the outer step (0xE24..0xE28); everything else is identical. The type
local is merged with the double `part->type` read (no change at all), and moving `part` to function scope does not reorder the
allocation. F1 stays. Not tried (on the levers note's "do NOT retry" list or not reached in the time box): L2 (b)'s re-read of
`entry->count` as the loop init (that is the "loop shapes" already logged), L3 (a device-free permuter sweep from the 572-B base;
a next lever if anyone wants the F1 gone), L5 (the siblings' `continue` skeleton).
