# m7-halfpair227: st1a `Stg_step_scaled_motion` (F227): the halfword-pair lead, tried: MATCHING

TAILPLAN-Q2 (a), one attempt at the lead [hardhand5](hard-m7-hardhand5.md#left) left: the fixed position typed as halfword pairs,
with a live 16-byte stack object. The lead is tried and the function matches (`86f2408431`, linked `tools/diff.py` MATCH; 704 B,
frame 0x40). The halfword-pair half of the lead was right. The stack-object half was not: no 16-byte object is needed.

## What matched

- **Position block.** The integer parts of the 16.16 position are read as the high halfwords of the fixed words through the
  existing view `StgRecPosHalves` (`f1C_hi`, `f24_hi`, `f20_hi`; `include/ovl/stgrec.h`), and pos.y is assigned twice: first the
  new fixed y (its low half), then, with x and z, its integer part. That gives the target's three halfword loads and both pos.y
  stores. Shifts of the whole word (`>> 16`) never did.
- **Draw pointer.** The pointer to the draw record is taken once, between the first pos.y store and the three saved-coordinate
  stores, and feeds the matrix words and both matrix calls.
- **Frame.** The 0x40 frame comes from the velocity clamp, not from a stack object: each arm has its own s16 bound (`limit`),
  read from the table once, and compares through two s32 values (`lower`, `upper`). The s16 bound widened for the compare is the
  target's signed load followed by a register copy. With `limit` as s32 the function differs in 14 lines (first arm) or 17
  (second arm; formlint).

## Forms measured

All trials ran in MJS on scratch commits (never on the branch); a harness compiled each candidate body and compared it with the
expected object, then `tools/diff.py` (linked, by name) scored the leading forms. "Lines" below are `tools/diff.py` differing
lines against the 704 B target (frame 0x40, two pos.y stores, three high-half loads).

| Round (MJS job) | Forms | What varied | Best |
|---|---:|---|---|
| control | 1 | the FUNCTIONAL body as committed | 46 lines, 704 B, frame 0x30, one pos.y store, no high-half load |
| 2 (`261217-191952-30fe27`) | 16,704 | position access (direct, pointer), halfword views (record view, union, struct of lo/hi pairs), where pos.y is stored, where the draw pointer is taken, clamp local types, live 16-byte stack objects (a `VECTOR` copy of the fixed position, a halfword-pair struct copy, before or after the fixed-y store) | record view + double pos.y store + draw pointer mid-block: 16 lines, 712 B, frame 0x40. Every stack-object form: frame 0x40 or 0x50, 736 to 768 B, 35 to 44 lines by the harness count (the copies stay) |
| 3 (`261217-193826-861e81`) | 5,040 | the leading family, more clamp types and draw-pointer places | 16 lines, 712 B, frame 0x40; with all-s32 clamp locals 18 lines, 704 B, frame 0x30 (the position block already exact) |
| 4 (`261217-195118-31f0e9`) | 2,016 | separate types for the two compare values, table index forms | 9 lines, 716 B, frame 0x40: only the clamp differs (two loads of the bound where the target has one load and a copy) |
| 5 (`261217-200055-39b1f0`) | 1,950 | per-arm clamp forms with a copy of the bound | 9 lines, 716 B still best; 13 lines, 704 B, frame 0x38 |
| 6 (`261217-201009-c8397a`) | 11,664 | per-arm statement orders, locals scoped per arm or per function, all type pairs | **MATCH**: s16 bound and s32 compare values declared in each arm's own block. Nearest others: 8 lines, 704 B |

Round 1 (`261217-190034-be27ce`) only failed to compile (a missing typedef in the harness).

## Points for the reviewer

- The double pos.y assignment, the place of the draw pointer and the per-arm clamp locals are each what the target's own
  instructions show (two stores, the pointer computed in that block, one signed load and a copy per arm). devicelint reports no
  finding on the body; formlint marks both `limit` types NEEDED (commented in the source).
- If the per-arm `lower` / `upper` values are ruled a frame device ([M1]), the body is byte-identical as it stands and the
  marker route ([P1], an edited body) or a return to FUNCTIONAL is a one-line change; the functest stays either way.
