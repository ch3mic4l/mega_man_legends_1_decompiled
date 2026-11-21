# m7-fakematch4: the FAKEMATCH found work of fakematch2/3 (swfix, 2026-11-17)

The six D7-only functions that fakematch2 kept FUNCTIONAL for want of a functest, the 628 B / 660 B families' other MATCHING copies
(fakematch3's found work) and st00 `func_80102600`'s D16 site. Every changed body is the body as it was (a promotion drops the
`#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper and adds the marker; a demotion adds them); `make check` green after each commit.
Each new functest models the asm (call order, the re-reads after each call, every branch test) and kills a hand mutant of the C.

| unit | function | B | before | after | device / reason | functest, hand mutant killed |
|---|---|---:|---|---|---|---|
| st03 | `func_8010AA28` | 356 | FUNCTIONAL | FAKEMATCH `D7` | `&rec->sub` held across Sce_flag_test and func_8001DCD0 (two calls; D7 R2 covers one) | new `st03_func_8010AA28`; sub f4 0x46 -> 0x47 |
| st03 | `func_8010AB8C` | 368 | FUNCTIONAL | FAKEMATCH `D7` | as `func_8010AA28` | new `st03_func_8010AB8C`; distance bound 0x800 -> 0x801 |
| st05 | `func_8010CE38` | 396 | FUNCTIONAL | FAKEMATCH `D7` | `&rec->sub` held across four calls to its one read | new `st05_func_8010CE38`; mask 0x1FF -> 0x0FF |
| st0e | `func_8010B6D0` | 208 | FUNCTIONAL | FAKEMATCH `D7` | `&rec->f2C` held across up to three calls to its one store | new `st0e_func_8010B6D0`; flag 0x606 -> 0x605 |
| st13 | `func_80107340` | 208 | FUNCTIONAL | FAKEMATCH `D7` | the same asm as st0e's | copy, unit renamed; f0B 0x80 -> 0x81 |
| st14 | `func_80103810` | 208 | FUNCTIONAL | FAKEMATCH `D7` | the same asm as st0e's | copy, unit renamed; f09 2 -> 3 |
| st05 | `func_80121D68` | 628 | MATCHING | FUNCTIONAL | halfword stores into the s32 fields f90/f94 through casts at +0x90..+0x94 (UB-class, as st00 `func_8010F674`) | copy of `st00_Stg_throwable_idle`; pos.y - 0x10 -> 0x11 |
| st09 | `func_80112E7C` | 628 | MATCHING | FUNCTIONAL | as st05's | copy (st09's FTG_ST09 doubles); same mutant |
| st0a | `func_80111C3C` | 628 | MATCHING | FUNCTIONAL | as st05's, plus the StgPos32/StgPos raw views over +0x2C..+0x43 | copy; same mutant |
| st0b | `func_80110B5C` | 628 | MATCHING | FUNCTIONAL | as st05's | copy; same mutant |
| st14 | `func_8010FDB0` | 628 | MATCHING | FUNCTIONAL | as st0a's | copy; same mutant |
| st05 | `func_801220E8` | 660 | MATCHING | FUNCTIONAL | the s16 f44/f46 read as one word through an s32 cast at +0x44, the raw views, the f90/f94 cast stores (as st00 `func_8010F9F4`) | copy of `st00_func_8010F9F4`; same mutant |
| st06 | `func_8011D82C` | 660 | MATCHING | FUNCTIONAL | as st05's | copy (callees through `ft_hook_st06_d4`); same mutant |
| st0a | `func_80111FBC` | 660 | MATCHING | FUNCTIONAL | as st05's | copy; same mutant |
| st0b | `func_80110EDC` | 660 | MATCHING | FUNCTIONAL | as st05's | copy; same mutant |
| st13 | `func_80102600` | 660 | MATCHING | FUNCTIONAL | as st05's | its own test kept (`st13_Stg_step_launched_object_blink_out`) |
| st14 | `func_80110130` | 660 | MATCHING | FUNCTIONAL | as st05's | copy; same mutant |
| st00 | `func_80102600` | 612 | MATCHING | MATCHING | the cast halfword store over `state`/`f0B` (D16) is now `STG_SET_BYTE_PAIR` (as its st14 copy); byte-identical | existing `st00_func_80102600` (see found work) |

None of the 11 family copies could stay MATCHING or become FAKEMATCH: each holds the f90/f94 halfword cast stores, an excluded
(UB) class. Their frame-sibling pads stay as written. The copied tests double the three same-overlay callees through a private
`ft_hook_fm4` (st05, st0a, st0b, st14; `src/pc/functest/wraps.c`), so no other test that sets `ft_gen_hook` sees them.

## Found work
- st1a `func_801076CC` and st1d `func_80105914` (the 612 B family) clear `state`/`f0B` through a `StgStateHw` halfword view over the
  two byte fields; the named `STG_SET_BYTE_PAIR` macro (st00, st14) is the allowed form (the 11-10 refusal of a `u16` view over two
  byte fields).
- `st00_func_80102600`'s test covers one branch (group flags 1 and 2 clear): a mutant of the state/f0B clear survives it. Widening it
  to the state-change branch would cover the 612 B family's copies too.
- The FAKEMATCH bodies keep formlint's optional `(u16)` casts (st03 `func_8010AA28`/`func_8010AB8C`, st05 `func_8010CE38`): the
  FAKEMATCH rule keeps the FUNCTIONAL body unchanged.
