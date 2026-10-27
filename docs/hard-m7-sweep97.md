# m7-sweep97 (decomp lane, r1): hard log

Range base: `00d9edb05`. Candidates: overlay `INCLUDE_ASM` functions of 600-800 B, smallest first, not hard-logged, no copy in another overlay. Scores are `tools/diff.py` figures
(lower is closer); permuter scores are the permuter's own scale.

### func_80121418 (`src/ovl/st1a/text_8011C870.c`, 760 B)
Size matches (760 B) and the frame (0x60), the `s32 d[3]` array (kept on the stack, as the original does), the `u8` loop counter and the tail block all match; 2 differing lines remain (score 10): in the
loop the original computes `ori v0,s0,1; andi a2,v0,0xff` (the `| 1` temp in `v0`) where mine allocates `ori a2,s0,1; andi a2,a2,0xff`. Tried: `+` against `|`, declaration order of `i`/`lo`/`hi`,
assignment order of `lo`/`hi`, `hi` as `s32` with an explicit mask (768 B), `hi` inlined at the three uses (30 differing lines). The farm permuter (10 min, 8 cores, 1,778 iterations) reached
score 0, but only through `if (hi) { ... } else { ... }` around the initialisation, which reads `hi` uninitialised (UB) to shift the register numbering, so it is not MATCHING and no FUNCTIONAL
is needed. The function stays assembly.

### func_80116728 (`src/ovl/st0b/text_8010A110.c`, 772 B)
Size matches (772 B), frame, the `switch` on `f03`, the x/y/z fix stores and the `StgRec *` argument of `func_80117A74` all match; 5 differing lines remain (score 95), all in the tail
store block: the original stores `fC0` before `f1C`, and `sb v0,8(s0)` (`f08 = 1`) comes after the two global byte stores and the `lbu 3(s0)` where mine hoists it before them. Tried: dropping the `kind`
local (fixed a 776 B size and a hoisted `li a0,1`), the x/y/z store order, and a 15-minute random search over the order of the eight tail statements (globals kept in source order; best stayed 95, the
`fC0`-first order scores 180). The farm permuter (10 min, 8 cores, 84,704 iterations) wrote no output better than the start. The function stays assembly.

### func_800D8D08 (`src/ovl/shl_0d/text.c`, 776 B)
Frame (0x68), the `ShlBlk` view of `fBC..fC4`, the 8-byte-stride zero stores and the two `func_8003430C` calls all match, but 72 lines differ (score 2555, 792 B vs 776 B). The original keeps a masked copy
`a1 = (u8)i` in the loop preheader and in the loop-back delay slot and takes the `<< 3` from it, while the loop counter `s2` runs unmasked; mine masks mid-body into `s0` and shifts the unmasked counter.
Tried: `u8 i` (fixed a 0x70 frame from `u32 i` + `u8 idx`), `s32 i` with inline `(u8)i` (worse, 84 lines), a `u8 j = i` copy (CSE-merged, identical output), `s32 sc[3]` array in place of scalars (fixed
the register pressure). The farm permuter (10 min, 8 cores, 43,769 iterations) best was 795, reached only with a `new_var = 3` shift-count device and a `u16 k`, which are not MATCHING; no 0. The function stays assembly.

### func_801188C0 (`src/ovl/st05/text_80116F7C.c`, 784 B)
All calls, constants and the control flow match, and the size is 784 B, but 36 lines still differ (score 1885), all scheduling or width details. The switch on `(s8)f0F`, `(s8)f0E >= 3` and the `(s8)` indexing needed `lb`/`slti`
casts (without them: 3085 and 2285). Remaining: in case 0 the original loads `D_801318B8[0]` into `a0` before `lbu f0F` and `li 0x80`, and puts `sh 0x48` before the `lui a0`/`jal rsin` where mine fills the
`jal rsin` delay slot with it; in the `f0E < 2` path the original shifts `f48`/`f44` with `lh` + `sra 2`, while mine gets `lhu` + `sll 16` + `sra 18` (tried `>>=`, `x = x >> 2`, `(s32)` cast: same; `/ 4`: 792 B,
score 1670; shifts hoisted above the `f46` store: 3060). The farm permuter (10 min, 8 cores, 68,014 iterations) best was 1315 on its own scale, not 0. The function stays assembly.
