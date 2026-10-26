# m7-sweep96 (decomp lane, r1): hard log

Range base: `df931f45b` (the commit at the start). Candidates: overlay `INCLUDE_ASM` functions of 400-600 B, smallest first, from where sweep95 stopped, still assembly, not hard-logged,
no copy in another overlay. Only seven functions fell in the range: four became MATCHING (func_80102FD8, func_80104180, func_801043B8, func_80107DD4), three are logged here. Scores are
`tools/diff.py` figures (lower is closer); permuter scores are the permuter's own scale.

### func_80114060 (`src/ovl/st17/text_8010C36C.c`, 496 B)
Plain C builds to 480 B against 496 B, 55 differing lines; the 0x48 frame matches. The original keeps a live zero register (`s7 = 0`) that it ORs into packet words 3 and 5, spills the angle pointer at
0x18($sp) and stores the packet words in another order; only a local parked with the constant 0 would give that register, a scheduling device, and `pos.w` is read uninitialised (UB), so no
MATCHING form. The farm permuter (10 min, 8 cores) ended at best score 2125 with no match. The function stays assembly.

### func_8010601C (`src/ovl/st19/text.c`, 540 B)
Size matches (540 B); the plain form is 36 differing lines (score 408): the original has `pl` in s3 and the second record pointer in s4 (mine the other way round) and loads the effect pointer
into a0 with `li v1,3` before `li v0,0xf`. The farm permuter (10 min, 8 cores, 86,630 iterations) ended at best score 130 with no match; that best needs an extra `u8 new_var` assigned
from the `f3 = 3` store and reused for `kind`, a local only to shape the registers, so it is not MATCHING. The function stays assembly.

### func_8011917C (`src/ovl/st00/text_80118B1C.c`, 540 B)
The plain form differs in the outer loop: the original uses a separate counter (`sltiu 3`, `sll t1,t0,6` recomputed per iteration) and loads `fC` before `fB`, where every spelling of the
index expression (about ten, 30 min) strength-reduces `i * 64` into the counter (`sltiu 0xc0`). The farm permuter (10 min, 8 cores, 64,466 iterations) ended at best score 740 with no match.
The function stays assembly.
