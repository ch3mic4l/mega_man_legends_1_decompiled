# m7-fakematch3: the unwritten-pad ruling, and the MATCHING siblings that hold forms refused since (swfix, 2026-11-16)

The user's rulings of 2026-11-16 21:30 (`docs/lane-rules.md`, "Unwritten pad" and "FAKEMATCH"). Each row is the function's newest
hard row. Every changed body is the body as it was (a demotion adds the `#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper; a FAKEMATCH adds
the marker); `make check` green. A copied functest is the FUNCTIONAL twin's test with the unit's symbols and same-overlay callees
renamed by position (`tools/families.py`: same asm), and kills a hand mutant.

| unit | function | B | result | reason |
|---|---|---:|---|---|
| st05 | `func_80121770` | 308 | MATCHING (functest removed) | unwritten pad: `probe[3]` never written; `func_8004920C` copies the 8 bytes to scratchpad 0xC0, and nothing reads 0xC6..0xC7 back (C: `Map_cell_tile`, `Map_cells_around_point`, `Map_cell_index` read x/z only; asm: no load of 0x1F8000C6/C4 words, every word read of 0xC4 follows its own function's write of the block) |
| st08 | `func_8010A418` | 308 | MATCHING (functest removed) | as st05 |
| st10 | `func_801085DC` | 256 | FUNCTIONAL (functest kept) | the whole `StgPos` copy to +0x364 through a view (11-10, until the per-kind record types); its 8 FUNCTIONAL copies stay |
| st0d | `func_80102068` | 256 | FAKEMATCH `D7` (functest kept) | the raw `+0x4E0` cursor held across two calls (as its st17 twin `func_80108A28`) |
| st0e | `func_80100B38` | 116 | FAKEMATCH `D7` (new functest) | the raw `+0x500` pointer formed before the handler call; D7 R1 covers only a typed sub-area. Its twin st14 `func_8010E03C` is FAKEMATCH too (below) |
| st00 | `func_8010F674` | 628 | FUNCTIONAL (new functest; fakematch3fix: was FAKEMATCH `frame-pad`) | `pad[6]` cites `func_80102600`, not in this file (11-07); the body also copies the positions through `StgPos32`/`StgPos` views over the u32 fields +0x2C..+0x43 and stores halfwords into the s32 fields `f90`/`f94` (UB-class, as st10 `func_801085DC`'s view) |
| st00 | `func_8010F9F4` | 660 | FUNCTIONAL (new functest; fakematch3fix: was FAKEMATCH `frame-pad`) | `pad[4]` cites siblings in other overlays (11-04 / 11-07); the speed test reads the s16 fields `f44`/`f46` as one word (`*(s32 *)((u8 *)rec + 0x44)`, a UB-class cast read; review r1), plus the same views and halfword stores as `func_8010F674` |
| st09 | `func_8010BED8` | 268 | FUNCTIONAL (new functest) | the f08..f0B mode word read through a cast (UB-class cast read), plus the D7 early `tail` |
| st0e | `func_80103710` | 268 | FUNCTIONAL (new functest) | the same copy |
| st14 | `func_8010A02C` | 268 | FUNCTIONAL (new functest) | the same copy |
| st1d | `func_8010965C` | 268 | FUNCTIONAL (new functest) | the same copy |
| st00 | `func_80106B10` | 1080 | FUNCTIONAL (functest kept) | the player word +0xC cleared by a cast word store over `PL_WORK`'s u8 fields (UB class), plus the `next` carry temp |
| st09 | `func_8010A13C` | 1080 | FUNCTIONAL (new functest) | the same copy |
| st1a | `func_8010CBD4` | 1080 | FUNCTIONAL (new functest) | the same copy |
| st14 | `func_8010E03C` | 116 | FAKEMATCH `D7` (functest kept; was FUNCTIONAL) | family member of st0e `func_80100B38`: the same raw `+0x500` pointer; the FUNCTIONAL body builds byte-identical as written |
| st06 | `func_8011D4AC` | 628 | FUNCTIONAL (unchanged) | family member of st00 `func_8010F674`: builds byte-identical as written, but its recorded refusal is D12 (identical arms), not a FAKEMATCH class |
| st09 | `func_8010E480` | 828 | **not done, still MATCHING** | the record-tail `StgPos` copy through a view (11-10) and the empty-arm `goto`: FUNCTIONAL, but it needs a functest (the twin's, st13 `func_8010EFD4`, is 539 lines with st13 doubles); out of the time box |
| st1a | `func_8010E6A8` | 828 | **not done, still MATCHING** | the same family: `*(SVECTOR *)((u8 *)g + 0x18) = obj->f180[0]` through the `StgGrp348` view; same lever |

## The family members (retry28a's 15 FUNCTIONAL ones)
None became FAKEMATCH: st10's 8 copies (view copy), st13 `func_8010EFD4` (view copy), st1d `func_8010E278` (cast read), st1d
`func_80113238` (cast store) hold UB-class forms. st09 `func_801131FC` also keeps the D12 identical arms, which no FAKEMATCH class
covers, and st06 `func_8011D4AC` keeps its D12 refusal (rows above). st14 `func_8010E03C` is the one promoted (FAKEMATCH `D7`). st17
`func_80108A28` was already FAKEMATCH.

## Found work
- The other MATCHING copies of the 628 B and 660 B families keep frame-sibling comments that cite other overlays or other files:
  st05 `func_801220E8`, `func_80121D68`; st06 `func_8011D82C`; st09 `func_80112E7C`; st0a `func_80111FBC`, `func_80111C3C`; st0b
  `func_80110EDC`, `func_80110B5C`; st13 `func_80102600`; st14 `func_80110130`, `func_8010FDB0`. Each needs its sibling checked
  (11-07: same file). They hold the same position views and halfword stores as st00's two (and the 660 B ones the +0x44 word read),
  so a copy whose pad is refused goes FUNCTIONAL with a copied functest, never FAKEMATCH(frame-pad) (fakematch3fix r1).
- st00 `func_80102600` (text_801010C4.c, MATCHING): devicelint `--tree` reports `[D16 cast-wide-store]` `*(u16 *)&rec->state`.
</content>
</invoke>
