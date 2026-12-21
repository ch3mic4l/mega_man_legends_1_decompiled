# hard.md continued: m7-stageasm13

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm13 (lane3, r1): st09 `INCLUDE_ASM` functions, smallest first

Each function: 45 min box for a device-free MATCH; a near miss (8 lines or fewer) got one 30 min farm permuter run. "Lines" is
`tools/diff.py FUNC --unit U --nonmatching` (reloc-notation `i` lines included in the count).

| Function (unit) | Size | State | Figure | Note |
|---|---|---|---|---|
| `func_8010E248` (st09/ground_objects) | 128 | FUNCTIONAL + functest | 124 B vs 128 B, 8 lines | only the forbidden empty `do {} while (0)` matches; the permuter run found nothing else |
| `func_8010C7F4`, `func_8010C8BC`, `func_8010C4A4` | 200, 236, 340 | skipped | - | identical copies are still `INCLUDE_ASM` in st1d (lane4): overlap guard |
| `func_8010D5C0` (ground_objects) | 300 | FUNCTIONAL + functest | 292 B vs 300 B, 24 lines | form carried over from the st14/st1a family |
| `func_801110E8` (ground_objects) | 304 | FUNCTIONAL + functest | 300 B vs 304 B, 5 lines | count / `f8` store order |
| `func_80118704` (tile_triggers_and_shootables) | 372 | FUNCTIONAL + functest | 376 B vs 372 B, 36 lines | st00 `func_80112568` form |
| `func_801106F0` (ground_objects) | 692 | MATCHING | 0 lines | st1d form carried over, + `[sym]` |
| `func_8010CDEC` (ground_objects) | 724 | MATCHING | 0 lines | st1d form carried over, + `[sym]` |
| `func_80114A18` (slam_and_throwables) | 836 | FUNCTIONAL + functest | same size as the asm, 3 lines | the same function as st00 `func_8011085C` (`docs/hard/hard-m7-families13.md`); the prologue sets up `s4 = s2 + 0x14` before `s1 = s0 + 0x14` in the target and cc1 emits the reverse; one 30 min farm permuter run found only devices |
| `func_801174E0` (sprite_fx) | 920 | not reached | - | scroll-strip twin of st0e `func_8010E424`, st11 `func_801090A8`, st14 `func_80112868`; best known form is 42 lines at 904 B (`docs/hard/hard-m7-farmhits24.md`), all four copies still `INCLUDE_ASM` |
