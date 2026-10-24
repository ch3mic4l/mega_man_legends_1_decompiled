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

## Addendum 2: the one-iteration `do { } while (0)` blocks of the families1 conversions go back to ASM

Orchestrator ruling: the same forbidden device as the 128 B family. Reverted (copies only): `7562a030` + `e7facf17` (116 B family: st18 `func_80101644`,
st1e `func_8010227C`, `func_80102A88`), `52b362bf` + `05f7d346` (88 B family: st0c `func_80108690`, `func_801086E8`, st11 `func_80106FCC`,
`func_80107024`), and st15's own `func_80100FF0` (the swarm's `67701b90`, source of the 116 B family) went back to `INCLUDE_ASM`.

- **116 B x 4, st15 `func_80100FF0`** (with st18 `func_80101644`, st1e `func_8010227C`, `func_80102A88`). `func_8002F9C4(rec, 0)`, then `f158 = 0x02000200`,
  the word at 0x15C = 0x42100200, `D_x = &tbl1`, `D_y = &tbl2`, `f08 += 1`. The target loads the 0x02000200 constant (`lui; ori`) ahead of the two
  address loads but stores it after the first of them (`sw 0x15C`, `lui/addiu D_x`, `sw v1,0x158`); the plain forms leave the `ori` in the `lbu` delay
  slot: 112 vs 116 B, 6 differing lines (score 230). Store orders 0x15C/f158/D_x (400), 0x15C/D_x/f158 (400), D_x/0x15C/f158 (730) and a local holding
  the constant (230) are no better.
- **88 B x 3, st0a `func_8010B710` / `func_8010B768`** (twins; copies in st0c, st11). The target copies `target` unextended into `a3` before sign-extending
  it in place (`move a3,a1; sll a1; sra a1`) and stores the raw copy; every plain form (`s32 d = target - cur;`, an `s32 t = target` local) extends into a
  fresh register: 84 vs 88 B, 8 differing lines (score 140). The st0a sources themselves are still the swarm's MATCHING with the one-pass loop
  (`67701b90`-era swarm wave); they are not family copies and are left for the orchestrator's ruling.
