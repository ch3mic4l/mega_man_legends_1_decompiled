# hard.md continued: m7-retry10c

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

m7-retry10c r1 (decomp lane) retried the FUNCTIONALs of main `game_80064060.c`, `game_800358F0.c` and `nearobj_collide.c`, and
st15 `func_801003A0` with an honest f38 read. Figures are `tools/diff.py FUNC --nonmatching`. Two functions matched,
`func_80067B7C` and its twin `Game_format_play_time` (the h:mm:ss clocks). Each reuses one digit local, as plain C. In 800679B8 each digit's
glyph store comes before its digit store (11-01 store-order ruling: independent stores, no read or call between them). The rest
stay as they were.

## Unchanged

- st15 `func_801003A0` (20 lines, 264 / 256 B, score 1320): read f38 honestly as the halfword pair it is: the low halfword or'd
  with the high one shifted. Then 4 lines remain (264 / 256 B, score 600), because the asm reads one word. The word read needs f38
  typed as a word *and* as halfwords. That means a named union in `StgRec`, which is shared by every stage file (about 996
  uses of `f38`; the PS1 compilers have no anonymous unions). The function stays FUNCTIONAL; the union is a question in the report.
- `func_80067E6C` (76 lines, 372 / 396 B):
  - Typed as a `RecPair` member assigned by struct copy, it gives 91 lines (348 B). The target copies word by word, with separate
    b and c cursors.
  - Field-grouped order in the second loop (a9, a12, b9, c9, b12, c12, zero9, zero12) is the asm's own order. It gives 75 lines
    (score 1925 vs 3285). It moves reads, though, so the store-order rule does not cover it. Not kept.
  - Plain fields in that order give 92 lines. The loop-2 address registers remain.
- `Save_image_seal` (19 lines): only a dead assignment (refused form) gets closer.
- `func_80067D10` (10 lines, score 50): an isolated frame pad; no sibling has its frame (11-02 frame-gap ruling).
- `func_8006430C` (120 lines, 1056 / 1040 B): nothing new within the time box.
- `func_80037440` (44 lines, 240 / 244 B): `.sbss` ownership of `Actor_effect_counts_by_class` (D1, 2026-10-28); unchanged.
- `func_80035C90` (226 lines, 584 / 988 B) and `func_8003606C` (78 lines, 452 / 552 B): far off; no new form.
- `func_8003450C` (51 lines, score 2893): the two-argument call reads a stale stack slot. Only UB forms close it.
- `func_800346AC` (368 lines, 2368 / 2060 B) and `func_80034EB8` (173 lines, 1420 / 1444 B): big stops, far off.

## Follow-up outside the pool

`func_8005BFC0` (`Timer_write_glyphs`, `game_800485E4.c`) writes digit glyphs the same way. The reused-digit-local form
that matched the two clocks may apply there too.
