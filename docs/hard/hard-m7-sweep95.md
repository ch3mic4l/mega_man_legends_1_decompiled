# m7-sweep95 (decomp lane, r1): hard log

Range base: `69b7c7959` (the merge commit at the start). Candidates: overlay `INCLUDE_ASM` functions of 400-600 B, smallest first, still assembly on master and every lane branch,
not hard-logged, not in a claimed unit, no copy in another overlay (`tools/families.py`). Scores are `tools/diff.py` figures (lower is closer).

### func_8011C890 (`src/ovl/st06/flyers_and_routes.c`, 456 B)
Size matches (456 B), but the best plain-C form still differs in 26 lines (score 930). The farm permuter (`tools/permute_farm.py`, 10 min, 8 cores, 38,648 iterations) ended at
best score 380 with no match, so the function stays assembly.

### func_8011C080 (`src/ovl/st1a/foe_combat.c`, 480 B)
Plain C builds to 476 B against 480 B, score 525 at best over several branch shapes (ternary, early return, shared tail). The farm permuter (10 min, 8 cores, 80,105 iterations)
ended at best score 150 with no match, so the function stays assembly.

### func_80104CE8 (`src/ovl/st1a/title_sequence.c`, 480 B)
The plain form builds to 464 B against 480 B, score 540: the original re-reads `D_80139710` in the `|= 2` arm of case 1, while the plain C caches it from the earlier test (volatile
variants and a goto-shared tail were worse, 155 to 600, and a volatile cast is a forbidden device). The farm permuter (8 cores, 20,585 iterations, ended at 201 s) found score 0, but only
with `u32 *new_var = &D_80139710;` assigned before the callback call and dereferenced in the `& 0x81` test: an early address held in a saved register, a scheduling device, so it is not
MATCHING. The function stays assembly (a FUNCTIONAL candidate is not needed by the PC build now).

### func_80122268 (`src/ovl/st1a/boss_and_shots.c`, 480 B)
Plain C builds to 500 B against 480 B, score 1925 (41 lines). The original has a 0x40 frame (ra at 0x3C, s0 at 0x38) with about 0x28 B of unused locals, which the live variables
(frame 0x18) do not explain; only a pad array would give it, a scheduling device, so it is not MATCHING. The load order of the position halfwords (three `lhu`, then the `lh`) and the register
of the second unaligned struct copy also differ. The function stays assembly.

### func_8010160C (`src/ovl/st1a/main_gate_scenes.c`, 488 B)
Size matches (488 B) and the typed plain C is 5 differing lines (score 860). The only differences: the original keeps `-3` in `a0` (`li a0,-3` in the delay slot of the switch `beq`)
and clears bit 1 of the three records' `f00` with `and v0,v0,a0`, where GCC narrows the `f00 &= ~2` on a `u8` to `andi v0,v0,0xfd` (and the `lui a1,0x3` for the 0x31500 argument then sits
one slot later). Eight spellings of the mask (`&= ~2`, `& 0xFFFFFFFD`, `(u8)(... & ~2)`, `(s32)f00 & -3`, `& ~(u32)2`, `-= f00 & 2` and others) all give 860. Only a local holding the
constant would keep it in a register, a scheduling device, so it is not MATCHING. The function stays assembly (a FUNCTIONAL candidate is not needed by the PC build now).
