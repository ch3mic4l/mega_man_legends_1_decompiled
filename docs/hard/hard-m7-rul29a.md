# m7-rul29a: `D_80098844` as a scalar `u32` (user ruling 2026-11-10, questions 29 and 30)

Task m7-rul29a r2 (lane6), BASE `2aec36a54` (m7-rec384f1 r2 parked on this branch), no master merge. r1 stopped at the main
measurement; the user then approved a D1 amendment (question 30). Figures are `tools/diff.py FUNC` (differing lines / score).

## 1. Main

| Change | Result |
|---|---|
| `game_80064060.c`: `extern u32 D_80098844[1];` to the scalar, `D_80098844[0] = ...` to `D_80098844 = ...` | byte-identical alone (r1) |
| `game_80043F34.c`: `extern u32 D_80098844[];` to the scalar, `tab = D_80098844[0];` (x2) to `tab = D_80098844;` | alone: `func_80047148` 7 lines / 135 (220 vs 224 B), `func_80047228` 7 / 135 (236 vs 240 B): `$gp` instead of `lui`/`%lo` (r1) |
| plus `src/main/game_80043F34.c: {absolute_externs: [D_80098844]}` (D1 amendment, twenty-second, `docs/compiler.md`) | both MATCH; `make check` byte-identical, -G tripwire 744 functions in 20 units, shift census 4,543 sites acknowledged |

The other three table words in `game_80043F34.c` (`Stage_class_40_kind_table`, `Stage_class_60_kind_table`, `Stage_class_E0_kind_table`) keep their `[]` form: the ruling names
`D_80098844` only.

## 2. Overlays

Thirty-odd overlay units already declared the scalar. The last array forms: st00 (7 files), st09 `text_801059D4.c`, st0a (3
files). All take the scalar and `[0]` becomes the plain word: `make check` byte-identical, no function changes (st0a's other
functions measured by that). The st09 xdecl exception for the mixed forms (`config/xdecl_exceptions.yaml`) is gone. No
`config/pc_native_data.yaml` entry names the symbol; the functests already declared it scalar.

Three MATCHING functions the declaration commit touched carried a hand-written `*(u16 *)((u8 *)rec + 0xA) = 0` (devicelint D16,
class A): st00 `func_80105974`, st09 `func_80106D1C` (2 sites), `func_8010981C`. They take `STG_SET_BYTE_PAIR(rec->state,
rec->f0B, 0, 0)`, byte-identical. A fourth site in st09 `func_80108A8C` is outside the range and was left for the sweep.
formlint over the range also asked for st0a `func_80109664` (touched by the declaration): `left`, `flags`, `b` as `u32` (PLAIN
MATCHES), NEEDED comments on `at` (u16; u32 or s32: 3 lines) and the two `f332` reads (one before the branch: 29 lines).

## 3. Families

| Family | Function(s) | Result | Why |
|---|---|---|---|
| F730 (476 B) | st00 `func_80104A08`, st09 `func_801088B0`, now `Stg_kind_actor_init` | **MATCHING** | Pair macros at +0x64, +0x34C (`sub.f4`/`f6`), +0x350; byte pair for `state`/`f0B`; `f37C`/`f37E` by name; the typed effect view (`Stg00Fx` / `Stg09Obj`, `w0` and `w4` both cleared, 11-10 two-field view ruling) set where it is used. With the scalar the table load passes the effect clears. With `STG_SET_HALF_PAIR` for the effect words instead: 6 lines / 130 (a cast store blocks the load; see rul28a, "F360 and `D_80098844`"). Functests dropped after passing on these bodies (30,066 and 15,105 checks). |
| F360 (316 B) | st0a `func_8010AC9C`, st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558` | **FUNCTIONAL** (PS1 MATCH, question); **MATCHING** since m7-rul31a (user ruling 2026-11-10, question 33: `SVECTOR.pad` is a pair field) | All four MATCH with the plain form: pair macros at +0x310, +0x31C, +0x320, +0x324, +0x328, +0x32C, +0x330, +0x334, `STG_SET_SCALEZ_COLOUR`, `STG_SET_HALF_BYTE_BYTE_WORD(r->sub.flags, r->sub.f2, r->sub.cnt, r->f80)`, `*((u8 *)r + 0x36B)` PS1-layout as in the MATCHING sibling st0c `func_80107E84`. devicelint D16 refuses one call: `STG_SET_HALF_PAIR(r->f320.vz, r->f320.pad, 0, 0)`, a field named `pad` (the 11-10 padding refusal). The macro body is kept as the `NON_MATCHING` body; functest `st0a_func_8010AC9C` PASS (513 checks), mutant (f2 / cnt swapped) caught. |
| 776 B (`func_8010324C` and four copies) | st00, st09, st14, st1a, st1d | already MATCHING | Converted by earlier tasks; nothing to do. |
| `Stg_ground_obj_init` | st09 | already MATCHING | Its unit always had the scalar; the dropped xdecl exception only guarded the other declarations. |

### The question: SVECTOR's fourth halfword in the pair macros

`StgRec.f320` is an `SVECTOR` (`vx, vy, vz, pad`, the SDK's names). The F360 setup clears it as two words (`sw` at +0x320 and
+0x324). The second word covers `vz` and `pad`. devicelint's macro limits refuse any field named `pad`. That rule was made for
real padding (the `MATRIX` bytes after `m[3][3]`, refused 2026-11-10). Here +0x326 holds data: st19 reads `r->f320.pad` as a y
offset (`fx->f38.y = r->f180[slot].vy + r->f320.pad`, st19 `text.c`), and st0a / st0c copy the whole SVECTOR. Options:
- (a) Allow `SVECTOR.pad` as a pair-macro field (devicelint learns it: an `SVECTOR` member, not a pad array or `MATRIX` padding).
  The four F360 functions then go MATCHING by removing their `#ifdef`. (recommended)
- (b) A two-word typed view of +0x320 (like `Stg09Obj`). It would avoid the name, but it would be a view made to get around
  the lint; not taken.
- (c) Keep them FUNCTIONAL until the post-1.0 per-kind record types.

## Tools

`PS1_SET_HALF_BYTE_BYTE_WORD(h0, b2, b3, word)` / `STG_SET_HALF_BYTE_BYTE_WORD` (`include/ps1ops.h`, `include/ovl/stgrec.h`):
the computed word over a halfword and two bytes (11-10, question 21). PS1: one word store written as the member of a one-word
struct laid over `h0` (rul28a: a plain `*(u32 *)` cast leaves st10/st11 at 3 / 65, the member form matches); PC: three plain
stores through an inline helper. devicelint D16 checks its limits and `--classify` suggests it for a computed word over 2+1+1
bytes; formlint treats its three fields as lvalues. Tests: `tests/test_ps1_macro_identity.py` (PS1 pair),
`tests/test_ps1ops_pc.py` (PC bytes), `tests/test_devicelint.py`.

Pre-existing, not from this range: `tests/test_formlint.py::test_real_func_80104E64_s16_h_widens` and
`::test_real_func_80106218_nx_widening_breaks` fail at the base too. Their d48e5653 source names
`asm/us/ovl/st00/nonmatchings/text_80102C9C/func_801050E8.s`, which today's split does not write.
