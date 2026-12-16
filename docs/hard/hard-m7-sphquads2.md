# F215 St17_draw_sphere_quads (B7, st17)

MJS 261215-210551-ee33f8 at dbb4d4c28fc78e3f9fe4796e8b5dde97a2659efc
built two variants of sphquads1's iczr0 after make expected and ninja.
Initialize byte counter, colour and zero in that order, then signed radius.
Keep the zero ORs on words 3 and 5, PS1_RESIDUE and both half-pair reads.
Use a separate u32 mid for the unsigned command OR the colour shifted
left eight bits. Word 1 combines the high colour shift, mid and c.
Only the assignment point changes. The vertical offset stays separate.

| Assignment | diff.py --nonmatching --by-name lines | Score | Built / expected bytes |
|---|---:|---:|---:|
| Immediately after Effect_take_sprite_primitive | 26 | 2285 | 484 / 496 |
| After radius, before the loop | 63 | 3424 | 476 / 496 |

The shift stayed after allocation in the short form (instruction index 75,
last call 68). The outer form moved the shift and combines before the first
call (26–28, first call 35). Neither improved on sphquads1's 25 lines.

MJS preparation 261215-211503-2c225d and search 261215-212100-3635fe
used the short form, four cores and a 1500 s budget. Permuter score fell
from 1853 to 1323, above the prior best 1257. No zero or linked candidate.
Keep FUNCTIONAL and its fixture. The initialized zero and pair reads remain
subject to P3 and P4 if reused.
