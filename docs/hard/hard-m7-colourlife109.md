# F109 Model_block_draw colour lifetime

Tried the overlap lever from modelblkshape1. Keep FUNCTIONAL. The load at
8002E4B0 feeds triangle packets throughout the list. The load at 8002E608
takes a fresh sample for quads. The stores at 8002E5BC and 8002E738 use
those held values. In the synthetic fixture, UV2 of a triangle starting
at scratch +C8 or UV3 of a quad starting at +C0 overwrites colour at +E4.
The next packet starts at +E8. Its colour at +EC must ignore that write
within a list and observe it across lists. The old per-face C failed both
same-list rows. The test supplies scratch link offsets via a test-only
wrapper because the PC link arena excludes scratch. This says nothing
about whether normal game scenes allocate packets there.

MJS 261217-183833-4ce0e2 at 759bea20e9, tools/diff.py Model_block_draw
--nonmatching --unit main/game_8002E3D0 --by-name. Per-face control
214 differing lines, 992 vs 984 bytes, score 14197. Each cell below gives
differing lines / compiled bytes / score against the same 984-byte target.
Both loops use the indicated setup order. N loads the count, C samples
colour, F loads the face pointer. Command combines the opcode at C, raw
ORs it at the packet store, split ORs it after all three setup statements.
The for loop decrements i and advances face in its update. The guarded do
advances face at the bottom and tests --i. Retained NCF command for, tied
for best at 12652. No byte match in 36 variants.

| Setup | Command for | Command do | Raw for | Raw do | Split for | Split do |
| --- | --- | --- | --- | --- | --- | --- |
| NCF | 215/992/12652 | 215/992/12657 | 213/992/12897 | 213/992/12907 | 215/992/12672 | 215/992/12677 |
| NFC | 215/992/12652 | 215/992/12657 | 213/992/12917 | 213/992/12927 | 215/992/12672 | 215/992/12677 |
| CNF | 215/992/12652 | 215/992/12657 | 215/992/13477 | 215/992/13482 | 215/992/13052 | 215/992/13057 |
| CFN | 217/1000/13292 | 217/1000/13297 | 215/992/13477 | 215/992/13482 | 217/1000/13297 | 217/1000/13302 |
| FNC | 217/1000/13292 | 217/1000/13297 | 215/992/13467 | 215/992/13472 | 217/1000/13302 | 217/1000/13307 |
| FCN | 217/1000/13292 | 217/1000/13297 | 215/992/13467 | 215/992/13472 | 217/1000/13302 | 217/1000/13307 |
