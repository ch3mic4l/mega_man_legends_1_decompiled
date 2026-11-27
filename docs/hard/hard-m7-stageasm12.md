# hard.md continued: m7-stageasm12

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm12 (st0a `INCLUDE_ASM` functions, smallest first; mml-coder, r1)

Each function got the 45 min box toward a device-free MATCH; the ones that did not match landed FUNCTIONAL (`#ifdef NON_MATCHING`,
`INCLUDE_ASM` kept in the `#else`) with a passing functest. Figures: best device-free form, differing lines (`tools/diff.py`),
bytes against the expected symbol size. No function matched; the 3 h budget ended after `func_80111680`.

| Function (unit) | State | Figure | What differs |
|---|---|---|---|
| `func_8010B710`, `func_8010B768` (st0a) | MATCHING (m7-stagerule1 F403/F404, the st0c famport3 body), functest `st0a_Stg_step_angle_away` kept | 88 B, 0 lines | was: shorter schedule of the pair |
| `func_8010CB1C` (st0a) | FUNCTIONAL, functest `st0a_St0a_woods_boss_release` | 152 B = 152 B, 2 lines off | placement of `li a1,2` |
| `func_801091F0` (st0a) | MATCHING since m7-copies1 (03deb3d60, 11-01 store-order ruling; functest `st0a_func_801091F0` retired); was FUNCTIONAL | 164 B against 164 B, 19 lines off | schedule of the packet stores |
| `func_80109294` (st0a) | MATCHING since m7-copies1 (03deb3d60, 11-01 store-order ruling; functest `st0a_func_801091F0` retired); was FUNCTIONAL | 208 B against 208 B, 31 lines off | schedule of the packet stores |
| `func_8010E8A0` (st0a) | FUNCTIONAL, functest `st0a_St0a_woods_boss_step_pick_side_anim` | 172 B against 188 B, 22 lines off | shorter body, different register use |
| `func_8010A350` (st0a) | MATCHING (m7-stagerule1 F378, the famport3 typed `StgSub2E8` body), functest `st0a_Stg_timed_retreat_step` kept | 212 B, 0 lines | was: shorter body, reload schedule |
| `func_80112638` (st0a) | FUNCTIONAL, functest `st0a_func_80112638` | 220 B against 244 B, 38 lines off | shorter body, different branch layout |
| `func_8010B444` (st0a) | FUNCTIONAL, functest `st0a_func_8010B444` | 260 B = 260 B, 7 lines off | store order of the record reset |
| `func_80111680` (st0a) | FUNCTIONAL, functest `st0a_St0a_step_homing_object_fall` | 264 B = 264 B, 24 lines off | the plain cap `> 0x3200` compiles to `slti 0x3201` and reschedules the loads and stores; the MATCH needs the limit parked in a local (D4); **MATCH in m7-stagesingle2 r4** (named constant local, user ruling 2026-11-01) |

`func_80111680` was MATCHING at 359cd9866 with that local; devicelint rejects it, so the device-free form is FUNCTIONAL. Cap variants tried
(`>= 0x3201`, ternary, `(s32)f46 - 0x3200 > 0`): 24, 24, 48, 24 lines off.

### Already FUNCTIONAL at task start

`func_8010CB1C`, `func_8010E8A0`, `func_80109294`, `func_8010A350`, `func_80112638`, `func_80111680`, `func_8010037C`, `func_801056F0`,
`func_801029CC`, `func_80108478` and `func_8010BECC` were `#ifdef NON_MATCHING` C already (the brief calls them `INCLUDE_ASM`). The first six
above got a functest and a refreshed comment; the last five were not reached.

### Skipped for the overlap guard

`Stg_actor_shadow_step`, `func_80110AC4`, `func_80110D60`: an identical copy is still `INCLUDE_ASM` in another lane's overlay.

### Not reached (3 h budget)

`func_8010AC9C` (316 B), `func_8010037C` (360), `func_801056F0` (364), `func_801029CC` (388), `func_80108478` (428), `func_8010B548` (456),
`func_80104740` (460), `func_8010BECC` (468), `func_8010B0A8` (716), `func_8010A02C` (804). Forms to carry over: st17 C for
`func_8010037C`; st06 C for `func_801056F0`; st06 FUNCTIONAL for `func_801029CC`; st17 FUNCTIONAL for `func_80108478`.
