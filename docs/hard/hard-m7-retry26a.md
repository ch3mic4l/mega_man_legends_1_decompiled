# m7-retry26a r1: census FUNCTIONAL retries that stay FUNCTIONAL

2026-11-10. Seven functions from the functriage1 census (batches lane3-1 / lane3-2). st06 `func_80117160` became MATCHING
(pair macros, `a9cde8705`). The six below stay FUNCTIONAL with their bodies and functests unchanged. Figures are
`tools/diff.py FUNC --nonmatching` (lines, size built / expected, score).

| Unit | Function | Blocker | Honest form tried | Result |
|---|---|---|---|---|
| st13 `objects_and_actors` | `func_8010EFD4` | the halfword store of `rand()` at +0x34A over the byte fields `sub.f2` / `sub.cnt` | `rec->sub.f2 = rand();` (m7-liftsub1) | 1 line (sb vs sh). A computed value over a byte pair needs the computed-pair macro of the 11-10 ruling, which does not exist yet (m7-d16macros1). The rest of the body is typed. |
| main `game_800203A8` | `func_80027BE0` | no cast store is left; the original steps three cursors (idx word, primitive, primitive + 4) by the record stride and forms the first two before the first RTPT; the bias is loaded again after the tag store | `Draw_ot_bias` as the first field of a two-word struct with `D_80098554` (experiment, not kept) | 49 → 48 lines, 416 → 420 / 436 B, score 1440 → 1340: the bias reload appears (gcc 2.x does not let a varying in-struct store alias a fixed scalar). The cursors still differ. |
| main `game_800203A8` | `func_80027D94` | as `func_80027BE0` | the same struct bias; an indexed loop (`rec[i].prim[buf]`, `rec[i].idx`, `i++`) | struct bias: 31 → 30 lines, 464 → 468 / 484 B, score 1360 → 1260. Indexed loop: 24 lines, 460 B, score 1550 (worse; `rec` stays the induction variable). Only the refused stride-cursor form (r1 of m7-retry10d) moves the cursor set-up before the first RTPT. |
| st05 `talk_npcs` | `func_80111CEC` | the companion's words at +0x8 (f08, f09, state, f0B) and +0xC (f0C..f0F): one constant word over four byte fields | none (the four-field macro of the 11-10 ruling does not exist yet) | The current body is a plain-C MATCH. Every other cast site has an existing macro: `STG_SET_HALF_PAIR` for obj +0x64 / +0x44 / +0x48 and sub +0x8 (f8/fA), `STG_SET_BYTE_PAIR` for the three +0xA halfwords (state/f0B), `STG_SET_SCALEZ_COLOUR(obj, 0x200, 0)` for +0x15C, and the `f4.w` union word (two `hs` halfwords). Port once m7-d16macros1 lands. |
| st05 `stage_objects` | `func_8012916C` | the identity matrix at +0x18 is written as eight words; the one at +0x28 covers `m[2][2]` and the MATRIX pad (refused 11-10); the word at child +0x44 is a computed pointer over f44/f46 (computed-pair macro, not yet in the tree); a carry temp for f00 | not tried: the MATRIX-pad store has no honest form | Stays FUNCTIONAL. The carry temp is not needed: the st08 sibling stores `child->f00` first (store order, 11-01). |
| st05 `stage_objects` | `func_8011DE74` | word casts at +0x520 (pool slot address) and +0x524 (a flag word) inside StgRec's `pad4F4` | file-local view `St05Words520 { u32 slot; s32 flag; }` through a pointer set after the last call | 12 lines, 356 / 352 B, score 170: the view pointer takes its own register (`sw v0,0(a1)` against `sw v0,0x520(s0)`). Real StgRec fields would match (the cast form builds the same `0x520(s0)` stores), but `include/ovl/stgrec.h` is lane6's. |

## Found work

- st09 `func_8010E480` (`ground_objects.c`) and st1a `func_8010E6A8` (`ground_actors.c`), the MATCHING siblings of st13
  `func_8010EFD4` (828 B family), still hold the hand-written cast halfword store `*(u16 *)((u8 *)rec + 0x34A) = rand();`. They
  need the computed-pair macro or a demotion. devicelint D16 does not flag them (it skips unknown records and pad fields).
- st08 `func_8010E6C4` (`awards_and_trials.c`), the MATCHING sibling of st05 `func_8012916C` (216 B family), holds the cast word
  store of the record address at child +0x44 and the identity-matrix word stores at +0x18..+0x34. The one at +0x28 writes the
  MATRIX pad, and that form is refused. The same matrix stores are in `func_8010E79C` in that file.
- st05 `func_80111CEC`: port it once the four-field macro (m7-d16macros1) exists. The other sites are listed above.
- st05 `func_8011DE74`: StgRec fields `u32 f520` and `s32 f524`. All users of +0x520/+0x524 in `stage_objects.c` read them as those
  widths (a distance, a 16.16 row, a pool slot address, a flag).
- st13 `func_8010EFD4`: port it once the computed-pair macro exists.
- `src/pc/functest/wraps.h` / `wraps.c`: the wrap `FTG_ST06_7290` and the comment naming `st06_func_80117160.c` now serve no
  test, since that functest was removed with the promotion. They were left as they are because they are shared files.

## Question

- `Draw_ot_bias` / `D_80098554` (main .bss, only `func_80027F78`, `func_80027BE0` and `func_80027D94` use them): is a two-field struct
  allowed as struct work? It is what makes the mesh pair reload the bias after the tag store. It alone does not reach a match.
