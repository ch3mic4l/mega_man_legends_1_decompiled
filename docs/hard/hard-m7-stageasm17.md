# m7-stageasm17 r1: st0d/st03/st12/st1b `INCLUDE_ASM` give-ups (lane 4, 2026-10-29)

Plain `INCLUDE_ASM` functions of st03, st12, st1b and st0d (families first, then smallest first), then the st0d FUNCTIONALs without a functest. Lines off = `tools/diff.py --nonmatching` differing lines; size = our object vs the expected symbol size. Overlay build, -G0.

Landed MATCHING (no row needed): `func_8010925C` copies in st03 st12 st13 st1b (556 B family, from the st10 form).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_8011137C` (st03) + copies in st12 st1b st05 st08 st19 (424 B family) | `text` | 436 / 424 | 44 | FUNCTIONAL (shared functest). The device-free form needs an unused 0x48 frame local. |
| `Stg_intro_step` (st1b) | `text` | 440 / 472 | 50 | FUNCTIONAL (`st1b_Stg_intro_step`). The target keeps an always-0 register in s2; no device-free form. |
| `func_801125F8` (st03, family of 5: st05 st0e st14 st1a) | `text` | best device-free score 4166 | n/a | FUNCTIONAL (`st03_func_801125F8`). Frame 0x30 vs 0x58; the earlier `pad[6]` device form was 42 lines off, 740 / 772 B (`docs/hard/hard-m7-farmhits24.md`). |
| `func_801042D0` (st0d) + `func_80111E90` (st0b) | `near_actors_and_awards` | 364 / 372 | 22 | FUNCTIONAL (`st0d_func_801042D0`). Score 548. The `Stg_rowtab_create` call site needs UB or a declaration that disagrees with the definition (target frame 0x28, a2 stored at 0x10(sp) and 0x14(sp), a3 unset); the second effect block also schedules a load against an `li`. |
| `func_80108040` (st0d) | `near_actors_and_awards` | 1040 / 1064 | 39 | Concluded, reverted to `INCLUDE_ASM`. The C body of the sw29 case matches only with the word-view re-read device. Device-free forms: typed `St0dCamGrp`/`St0dCamEnt` with a `g` local 76 lines off (1044 B); with an `ent` local 69 off (1020 B); plain `PS1_P(St0dCamEnt, a[4])->field` at each use 39 off (score 2455). |
| `func_801060A4` (st0d) | `near_actors_and_awards` | n/a | n/a | FUNCTIONAL + functest (`st0d_func_801060A4`, row-family twin of st10 `func_80103010`). No device-free MATCH: the row pointer is a single-use pointer (D7). |
| `func_801085AC` (st0d) | `near_actors_and_awards` | 428 | 7 (rec[0] first, rec[3] before rec[4]), 13 (natural order) | FUNCTIONAL + functest (`st0d_Stg_row_table_alloc`, 13 hand mutants, 1363 checks). The byte-identical form needs the `rec[0]` store first, the `*(u32 *)(table + 0xC) = 0` store after `row_idx = 0` and repeated `& 0xFF` masks (`docs/hard/hard-m7-devsweep2.md`). |
| `func_80109324` (st0d, spark packet, family 250) | `near_actors_and_awards` | 164 | 19 (plain form, score 1040) | FUNCTIONAL + functest (`st0d_func_80109324`, 15 hand mutants). Only two store orders match byte-identically, both with the halfword +0xE store early (`docs/hard/hard-m7-devsweep2.md`). |

## Skipped by the overlap guard

The same asm is still `INCLUDE_ASM` in a guarded overlay, so the copy there is owned by its lane. Not touched here.

| Function | Guarded copies still ASM / reason |
|---|---|
| `func_8010B29C` (st0d, 620 B) | st0b `func_80115780`: lane 3 has it FUNCTIONAL + functest, not merged yet |
| `func_8010B6E8` (st0d, 660 B) | st0b `func_80115BCC`: same |
| `func_8011FC94` (st06, 424 B family) | st06 is lane 3's overlay |
| `func_80110E1C` (st13) | st13 is lane 3's overlay |
| `func_80109324` family (250) | st0a `func_801091F0` (lane 1); st17 `func_801028D0`, `func_80106848` (decomp) |
| `func_801085AC` family (279) | st0a `func_80108478` (lane 1); st17 `func_80101B58` (decomp) |

st0c and st11 were not touched. st08 `func_80108F00` stays FUNCTIONAL as it was. st08 `func_80108D18` (FUNCTIONAL with an `s16 turn = 0;` device, no functest) was not reached.
