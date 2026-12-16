# Model_block_draw compiler shape trials

Target 984 bytes, main/game_8002E3D0. Compiler settings unchanged.
MJS 261216-095339-4e5a09 at 10767abf5b measured the current body with
tailtool1's Pa/32u and Da/32u cells. The fixed-offset count favours Da
(240 to 234 differences), but diff.py --nonmatching --by-name gives
Pa 214 lines, 992 bytes, score 14197 and Da 220 lines, 984 bytes, score
13997. Only nine positions become equal in Da. Six are padding or delay
nops (+25c, +2a0, +2b0, +328, +3a8, +3d4, hexadecimal). The command at
+330, OR at +388 and return at +3d0 already occur in Pa at +334, +38c
and +3d8. Aligning sequences leaves no target position uniquely matched
by Da. There is no new register assignment to copy. The useful lead is
the shorter schedule around the face loops and exit.

## Hand forms

All counts below use the project compiler and tools/diff.py Model_block_draw
--nonmatching --unit main/game_8002E3D0 --by-name. The earlier F109
result (hard-m7-astrafar3b.md, 159 lines but 1004 bytes) survives as a
description. These trials reconstruct its grouping and cursor choices.

| MJS job | Forms | Change | Lines | Bytes | Score |
| --- | ---: | --- | ---: | ---: | ---: |
| 261216-101344-51f758 | 474 | Read all three projected depths before storing, decode indices then screen pointers, wait before NCLIP | 192 | 1024 | 12926 |
| 261216-102913-45d3c6 | 294 | Group the first three face depths instead, screen loads in 12/14/13 order, NCLIP wait | 185 | 992 | 11468 |
| same sweep | | Group the fourth quad depth too | 189 | 984 | 10868 |

The first sweep varied vertex counter, screen cursor, depth store placement,
index order, MAC0 read delay and command waits. None had target size.
The second varied face depth pointers, load grouping and cursor scheduling.
Its 189-line form omits the two slots before each AVSZ, so size alone
does not justify using that schedule. Both sweeps ran at 10767abf5b.

The target loads scratch colour once per list at 8002E4B0 and 8002E608,
then stores the precombined command word from t9. A triangle packet can
therefore precede the quad colour read. Within a list the later reads of
UVs and CLUT still follow packet stores. The existing fixture uses separate
packet and scratch storage and reads colour per face. It cannot establish
that distinction under aliasing. Vertex prefetch must still read all six
words before writing projected coordinates.
