# hard.md continued: m7-families3

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-families3 (lane 3): families that did not convert

Figures are the plain `tools/diff.py` on the built tree, measured in place (temporary edit, `nice ninja -j16`, `tools/diff.py FUNC`,
then restored with `git checkout`). Nothing from these attempts is committed.

- **128 B x 3, st09 `func_8010E248` (with st14 `func_8010C39C`, st1a `func_8010E470`; st00 `func_8010E248`... and st10 stay ASM).** The state step
  of a handler pair: `func_8010E33C`, then when `(s8)f74 == 0` `f44 = 0x40`, `f46` = -0xE0 (`f09 == 6`) or -0xA0, `f4E = 0x20`, `state += 1`, then
  `func_8010E360`. families2 converted it with `do { arg0->f4E = 0x20; } while (0);` (the review, P2 3, forbids that scheduling device) and the
  three copies went back to ASM. The target keeps the `lbu` of `state` after the `sh` of `f4E` (`li v0,0x20; sh v0,0x4e; lbu v0,0xa; nop;
  addiu; sb`); every plain form lets cc1 hoist the load above the `li` (`lbu v0,0xa; li v1,0x20; sh; addiu; sb`: 7 differing lines, 124 vs 128 B,
  score 180): `arg0->state++`, `state += 1`, a `u8 st` temporary (`st = arg0->state; arg0->state = st + 1`) all gave that; routing the 0x20
  through `var_v0` gave 10 lines (score 195). Left as ASM.
