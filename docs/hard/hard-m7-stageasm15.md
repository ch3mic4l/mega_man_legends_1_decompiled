# m7-stageasm15 r1: st10 `INCLUDE_ASM` give-ups (lane 4, 2026-10-29)

st10, plain `INCLUDE_ASM` functions smallest first, then the FUNCTIONAL-without-functest group. Lines off = `tools/diff.py --nonmatching` differing lines; size = our object vs the expected symbol size. Overlay build, -G0.

Landed MATCHING (no row needed): `func_8010925C`, `func_80108AC8` (typed `St10Init348` sub-record).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `Stg_intro_step` | `walker_and_shots` | 440 / 472 | 46-50 | FUNCTIONAL (`st12_func_80105DA0`, which runs it and the st12, st03 and st1b twins). Five device-free forms; the plain form is 440 B, farm permuter best score 520. |
| `func_80106FF4` | `npcs_and_shooters` | 200 / 212 | 13 | FUNCTIONAL (`st10_Stg_timed_retreat_step`, also runs the st0c and st11 twins). Score 414; hand mutant `0x2F` killed.; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| `func_80103010` | `text` | 352 / 364 | 22 | FUNCTIONAL (`st10_func_80103010`). Score 454; hand mutant `+0x801` killed; 14 model-only controls. The final `sh` goes to rec+0x350 (`StgSubTail.f8`). |
| `func_801083B4` | `npcs_and_shooters` | 84 / 88 | 8 | Skipped: identical asm still `INCLUDE_ASM` in st0a (`func_8010B710`). Five device-free forms, score 140. The permuter job `tqfnxq05` was lost before collection (the farm no longer has it).; MATCHING in m7-famport3 (see hard-m7-famport3.md) |
| `func_80101F5C` | `text` | 376 / 388 (device-free form) | 11 | Not reached; stays FUNCTIONAL without a functest. Prior figures: the matching form needs a pointer local held across a call (D7 device); the device-free form is 11 lines off; farmhits25 permuter reached score 0 only with a `u8 *new_var` device. |

## Skipped by the overlap guard

The same asm is still `INCLUDE_ASM` in a guarded overlay, so the copy there is owned by its lane. Not touched here.

| st10 function | Guarded copies still ASM |
|---|---|
| `func_801083B4` | st0a `func_8010B710` (the st10 copy is MATCHING since m7-famport3, see hard-m7-famport3.md) |
| `func_8010840C` | st0a `func_8010B768` (the st10 copy is MATCHING since m7-famport3, see hard-m7-famport3.md) |
| `func_8010A584` | st0b `func_8010F3B8`, st17 `func_801105F8`, st06 `func_8011C0CC` |
| `func_801080E8` | st0a `func_8010B444` |
| `func_80107940` | st0a `func_8010AC9C` |
| `func_801081EC` | st0a `func_8010B548` |
| st10 `Stg_actor_shadow_step` | st0a `Stg_actor_shadow_step`, st06 `Stg_actor_shadow_step` |
| `func_80107D4C` | st0a `func_8010B0A8` |
| `func_80106CD0` | st0a `func_8010A02C` |
| `func_80106680` | st0a `func_801099DC` |

Unguarded twins (st0c, st11, st05, st19) are INCLUDE_ASM too; they follow when the st10 form lands.
