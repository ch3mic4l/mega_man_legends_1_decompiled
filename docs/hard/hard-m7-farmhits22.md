# hard.md continued: m7-farmhits22

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues
`docs/hard/hard-m7-farmhits17.md`.)

## m7-farmhits22 (farmhits lane, r1): finish the shl and support overlays

Converted to MATCHING (naming passes in `docs/naming.md`): support `func_801DB800`, shl_05 `func_800D8D60` and `func_800D8FEC`,
shl_06 `func_800D8E44` (typed `StgPosUV` for the +0x96/+0x97 size bytes, `include/stgpos.h`). shl_0d `func_800D8988` was promoted in r1 and put back to FUNCTIONAL in r2
(review: a typed sub-record at +0xBC reaches one distinct field, `level`, the second byte is never accessed, so the D7 ruling of 2026-10-26 is not met).

The functions below stay FUNCTIONAL or `INCLUDE_ASM`. "Hard-log row" is the earlier figure that still applies; nothing in it was repeated.

| Function (unit) | State | Figure | Hard-log row |
|---|---|---|---|
| `func_801D8490` (support, 148 B) | asm | 8 differing lines, score 250: the `addPrims` call's two ends are built with a0/a1 in the other order | `docs/hard/hard-m7-swfix15.md` |
| `func_800D8894`, `func_800D8AE4` (shl_04) | FUNCTIONAL | D5: the `pad[8]` / `pad[6]` unused frame area is the only difference; no sibling with that frame, user-ruled demote-and-keep | `docs/hard/hard-m7-devsweep2.md` |
| `func_800D8A7C` (shl_03) | FUNCTIONAL | D5, same ruling | `docs/hard/hard-m7-devsweep2.md` |
| `func_800D8854`, `func_800D8A6C` (shl_06) | FUNCTIONAL | D5 `pad[8]`; `func_800D8A6C` also D8 (the +0x96/+0x97 bytes now typed `StgPosUV`, the frame pad is what remains) | devsweep1, devsweep2 |
| `func_800D8854` (shl_02) | FUNCTIONAL | D10: the set-up stores in an order (table address last) that only fixes register allocation; sibling `func_801131C4` (st0a) has the same shape | `docs/hard/hard-m7-devsweep3.md` row 22 |
| `func_800D8928` (shl_05) | FUNCTIONAL | plain form 8 B short; farm permuter best 180, no hit | `docs/hard/hard-m7-devsweep1.md` |
| `func_800D935C` (shl_05) | FUNCTIONAL | plain form 24 B short, 38 differing lines; permuter best 605 (family of nine, same asm) | `docs/hard/hard-m7-devsweep1.md` |
| `func_800D8988` (shl_0d, 228 B) | FUNCTIONAL | D7: the `sub` pointer taken before a call and used after it only to hold a saved register; the plain form is 16 B shorter and 19 lines differ; the typed two-byte sub-record is one distinct field (review r1) | `docs/hard/hard-m7-devsweep3.md` line 23 |
| `func_800D8D08` (shl_0d, 776 B) | asm | permuter best 795, no hit | `docs/hard/hard-m7-sweep97.md` |
| `func_800D8D14` (shl_0b) | FUNCTIONAL | D10 early read; plain form 12 lines differ | `docs/hard/hard-m7-devsweep2.md` line 326 |
| `func_801D8CC8` (support) | asm | long straight-line function; permuter best 2410 | `docs/hard/hard-m7-sweep88.md` |
| `func_801D9388` (support) | FUNCTIONAL | D10 early read | `docs/hard/hard-m7-devsweep2.md` line 455 |
| `func_801D9C74` (support, 2920 B) | FUNCTIONAL | 640 differing lines, 2444 vs 2920 B | `docs/hard/hard-m7-swfix15.md` |
| `func_801DA7DC` (support, 892 B) | FUNCTIONAL | 213 differing lines, 632 vs 892 B (best natural C 129) | `docs/hard/hard-m7-swfix15.md` |
