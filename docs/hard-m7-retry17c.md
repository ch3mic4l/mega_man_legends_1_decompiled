# m7-retry17c: pool functions that stay FUNCTIONAL

Lane swfix (mml-coder5), base `82c8fd1f5`, no master merge. Figures come from `tools/diff.py FUNC` on the lane tree, measured on
2026-11-08. Pool: st0d `func_8010A670` and `func_8010BB48` (`src/ovl/st0d/text_80104C9C.c`) and their family copies.
`func_8010A670` and its st04, st10 and st19 copies are MATCHING (`deb88c9b5`). The rows below are what is left.

| Function | Size | Forms tried (differing lines) | Why it misses |
|---|---|---|---|
| st0d `func_8010BB48` | 264 B | Kept device C (carry temps `px`/`pz` read from `((u32 *)&p)[0/1]`): MATCH. Without the temps, stores in index order: 19 lines (score 800). Without the temps, stores reordered (`[1] [3] [5] [7] [9] [6] [8]`, then `[2]`, `[4]` from the cast words): 4 lines at best, 268 vs 264 B (score 305). Other orders: 5 to 14 lines | The original stores `p.x`/`p.y`/`p.z` as halfwords to the stack, then loads them back as two words (word 1 = `p.z` plus the unwritten `p.w`, stack residue) before the `packet[6]`/`[8]` stores. Every form that gives those two `lw` reads the halfword struct through `(u32 *)&p`: the two-word cast copy was refused on 2026-11-08 (st0b copy) and the carry temps on 2026-11-02. Without the temps, the second `lw` is scheduled late and needs a `nop`, which costs 4 bytes. No honest form covers it, so no permuter was run. Question for the user in the lane report: would a named macro like `STG_SET_SCALEZ_COLOUR` (11-07) be allowed for this copy? |
| st0b `func_8011602C` | 264 B | Not tried here | The only family copy of `func_8010BB48`, with the same two-word copy (refused 2026-11-08). It shares the fate of the st0d copy. |
| st05 `func_8012916C` | 216 B | Not tried: lane6 changes `src/ovl/st05/text_8011A194.c` | A copy of the `func_8010A670` family (MATCHING in st0d/st04/st10/st19 with the f00-first store order, ruling 11-01). Port it after lane6 merges. |
| st08 `func_8010E6C4` | 216 B | Not tried: lane4 changes `src/ovl/st08/text_8010B248.c` | The same family. Port it after lane4 merges. |
