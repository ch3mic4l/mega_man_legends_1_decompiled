# m7-rul31a: the byte-pair read macro and `SVECTOR.pad` (user rulings 2026-11-10, questions 31 and 33)

Task m7-rul31a r1 (lane6), BASE `38f1dd8d9` (other tasks parked on this branch), no master merge. Figures are `tools/diff.py FUNC`
and `make check` over whole files.

## Done

| Item | Change | Result |
|---|---|---|
| Q31 macro | `PS1_GET_BYTE_PAIR_HALF(lo, hi)` (`include/ps1ops.h`), `STG_GET_BYTE_PAIR_HALF` (`include/ovl/stgrec.h`): `*(u16 *)&lo` on PS1, `(u16)(lo \| hi << 8)` on PC | identity pairs (`tests/test_ps1_macro_identity.py`), PC values (`tests/test_ps1ops_pc.py`) |
| Q31 lint | devicelint D16 checks the read like its store twin (`FIELD_MACROS`), plus two adjacent byte globals by address (`D_` names or `config/symbols.us.*.txt`); formlint never caches the read's fields | `tests/test_devicelint.py`, `tests/test_formlint.py` |
| +0x36A | `u8 f36A; u8 f36B;`; four `rand()` seed stores and four FUNCTIONAL `pos.w` stores through `STG_SET_BYTE_PAIR_HALF`, st06's `0x1400` through `STG_SET_BYTE_PAIR`, the three st05 `lhu` reads (`func_8010BE64`, `func_8010BFF8`, `func_80117608`) through `STG_GET_BYTE_PAIR_HALF`; 51 byte casts become the fields | byte-identical; no MATCHING function lost |
| Game_stage | st10 `func_8010619C` (its file's `extern u16 Game_stage` view replaced by `extern s8 Game_stage[]`), F356 st0a `func_801094F8`, st0c `func_80106478`, st11 `func_80104DB4`: `PS1_GET_BYTE_PAIR_HALF(Game_stage[0], D_800C1B61[0]) == 0xA` | all MATCH; three functests dropped |
| st16 | `func_801010D4`: `pos.y = STG_GET_BYTE_PAIR_HALF(f0E, f0F)` | MATCH; functest dropped |
| Q33 | devicelint: an `SVECTOR`'s scalar member `pad` is a real field (`REAL_PAD_MEMBERS`); pad arrays, `MATRIX` padding and other pad members stay refused | the F360 family (st0a `func_8010AC9C`, st0c `func_80107C1C`, st10 `func_80107940`, st11 `func_80106558`) MATCHING by removing the `#ifdef`; functest `st0a_func_8010AC9C` dropped |
| st10 overlay | one `Game_stage` declaration in all six files (xdeclcheck): `extern s8 Game_stage[]`; the two `== 0x105` halfword tests (`func_8010CBD0`, the ORB step in `walker_and_shots.c`) through the read macro, the `*(s8 *)&Game_stage` low-byte casts as `Game_stage[0]` | byte-identical |
| Range lints | st05 `func_8010FF58` (touched by the seed store) had two D16 cast word stores at +0x38 / +0x3C: now the `StgMove` copies of its sibling `func_8010BD0C`; st10 `func_80105360` (touched by the declaration) clears `state`/`f0B` through `STG_SET_BYTE_PAIR` instead of a hand cast halfword store; formlint's PLAIN MATCHES applied (casts in st05 `func_8010FF58`, st06 `func_80110400`, st10 `func_80107A7C`) | all MATCH |

## Left (no miss: not in this task's scope, or skipped by the open-branch rule)

- st19 `text.c`: its two `*(u8 *)&r->f36A` byte casts stay (lane4 changes the file); they compile the same with the `u8` field.
- st00 `func_80105DEC` and st09 `func_80109C94` (`rec->f36A & 1`, `lhu` + `andi 1`) stay FUNCTIONAL for their early pointer (11-03).
