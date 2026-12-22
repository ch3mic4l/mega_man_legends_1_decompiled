# m7-retry25d: eleven census-listed stage FUNCTIONALs (st02, st04, st05, st0a, st0b, st1a)

Lane 5, task m7-retry25d r1, base `b31e7cb10`. Figures are `tools/diff.py --nonmatching` differing lines / bytes built vs
expected. Rulings: `docs/lane-rules.md` (11-07 `STG_SET_SCALEZ_COLOUR`, 11-08/11-10 pair macros, 10-26 typed views).

Gained 6 MATCHING: st0b `func_8010B3F4`, `func_8010E574`, `func_8010CC94`, st02 `func_80102D54` (`StgScale` view + two
`STG_SET_HALF_PAIR`), st05 `func_8010FE4C` (file-local view `St05Sub368`), st0a `func_80101DF4` (st05 `func_8010A860`'s form).

r2 (review P2): `func_8010CC94` passed scalar-member positions to `func_8002FFC4`, which indexes `[0..2]`. It now copies
through `StgPos32Arr` (`D_80120350`, declared so in all three st0b files) and the file-local view `St0bPos354Arr` at +0x354
and passes their `values` arrays: still MATCH. The five other promotions pass no scalar member to an indexing callee.

## Retried and missed

| Unit | Function | Figures | Form tried | Why it stays |
| --- | --- | --- | --- | --- |
| st0b/effects_and_shots | `func_8010AE94` | MATCH with the `s8` cast store; 1 line, 260 B with the plain store | `STG_SET_SCALEZ_COLOUR`, plain `rec->f0F = -0x10` | `StgRec.f0F` is `u8`: the plain store builds `li 0xF0` for the asm's `li -0x10`. The `s8` cast store is a device (D16). Needs `f0F` retyped `s8` in `stgrec.h` (struct work; other sites read it as `*(s8 *)&r->f0F`). |
| st0b/effects_and_shots | `func_8010B118` | MATCH with the scene pointer; 15 lines, 356 / 368 B without it | macro for both +0x15C stores; `PS1_P(StgMove, Scene_slot_actors[0])` for the scene word | the original holds `&D_800C4C48` in s1 across two calls for one read at +0x24 (the switch reads `D_800C4C50` by its own symbol): the D7 one-use pointer (11-02, 11-09). |
| st02/opening_flight_scene | `func_80103704` | MATCH with the extra-argument call (`--nonmatching`: 2 lines of relocation spelling only); 4 lines, 128 / 132 B with the plain two-argument call | `StgScale` view + two `STG_SET_HALF_PAIR`, file-local view `St02Bytes140` for +0x143/+0x147 | the original passes a third argument (a2 = 0) to `func_8002F9C4`; only the `RegisterFn3` cast call gives it. No ruling covers an extra argument through a cast function type (11-02 refused it through an unprototyped declaration): question in the report. |
| st04/gate_tour_actors | `func_801067A8` | 6 lines, 368 B | pair macros for every word/halfword clear, the descriptor read inline (the `idx`/`tab` ordering locals dropped); the read written above the +0x384/+0x386 stores gives 7 lines (and is the refused 11-04 order) | the original loads `D_80098844` before the two halfword stores at +0x384/+0x386; the macro stores (not field stores) keep them in front. The byte pair there also names `pad384[0]` / `pad386[0]`, not real fields. |
| st1a/quad_actors_shutters | `func_80124158` | 105 lines / score 3746, 1216 B (unchanged) | none new: the function has no pair store (its only word stores are the prologue, one `sw` at +4 of a record and four globals), so the 11-10 pair-macro lift does not apply | a loop-induction and register-allocation miss: the original walks the trigger table with a pointer biased by +8 (`lh -6`, `lb -4` off it) and other saved-register choices; earlier views gave 103 lines (`hard-m7-solsw13.md`). The census class `A2/A-neg` is wrong for it. |
