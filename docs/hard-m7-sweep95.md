# m7-sweep95 (decomp lane, r1): hard log

Range base: `69b7c7959` (the merge commit at the start). Candidates: overlay `INCLUDE_ASM` functions of 400-600 B, smallest first, still assembly on master and every lane branch,
not hard-logged, not in a claimed unit, no copy in another overlay (`tools/families.py`). Scores are `tools/diff.py` figures (lower is closer).

### func_8011C890 (`src/ovl/st06/text_80117290.c`, 456 B)
Size matches (456 B), but the best plain-C form still differs in 26 lines (score 930). The farm permuter (`tools/permute_farm.py`, 10 min, 8 cores, 38,648 iterations) ended at
best score 380 with no match, so the function stays assembly.
