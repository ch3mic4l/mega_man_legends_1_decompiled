# m7-retry26d: twelve census-listed stage FUNCTIONALs (st17, st1a)

Lane 5, task m7-retry26d r1, base `2b7d998ab` (no master merge). Figures are `tools/diff.py` differing lines / bytes built vs
expected. Rulings: `docs/lane-rules.md` (11-07 `STG_SET_SCALEZ_COLOUR`, 11-08/11-10 pair macros, 10-26 and 11-10 typed views).

Gained 7 MATCHING: st17 `func_8010C36C` (macro + file-local scene view `St17SceneLink`), `func_8010C6DC`, `func_8010C994`
(macro), st1a `func_801115A0`, `func_80112DF0` (macro; sibling `func_80112F48`'s byte pair), `func_80111F40`, `func_80111F60`
(the file's `StgScriptPair` view, the form of their MATCHING family members `func_80117910` / `func_80117930`).
Already MATCHING on master before this task (census rows stale): st17 `func_8010F41C`, `func_8010F23C`, `func_8010F7DC`,
st1a `func_80105DD8`.

## Retried and missed

| Unit | Function | Figures | Form tried | Why it stays |
| --- | --- | --- | --- | --- |
| st1a/text_8010C530 | `func_80111E44` | codegen identical with the macros (`--nonmatching`: 1 line, a jump target at the same function offset) | `STG_SET_SCALEZ_COLOUR(obj, 0x200, 0x4210)`; `STG_SET_HALF_PAIR` for the zero words at +0x44, +0x48, +0x64 (twice); committed in that form | the zero word at +0x74 covers the byte `f74` and `pad75[0..2]`: no pair of real fields, so neither pair macro nor the planned four-field macro applies until `StgRec` names those bytes (`include/ovl/stgrec.h`, lane6's; found work). The cast store stays (D16) and so does FUNCTIONAL, with its functest |

## Measured along the way

- st17 `func_8010C36C` without the scene pointer (plain `D_800C4C48 + 0x10` / `+ 0xA0` reads): 20 lines, 828 vs 820 B. The asm
  holds `&D_800C4C48` in s1 from before the switch; the view gives that pointer two real fields (`head.f10`, `fA0`), unlike
  retry25d's st0b `func_8010B118` (one field read across calls).
