# m7-sweep100 (decomp lane, r1): hard log

Range base: `5cce16ae8`. List: 62 pure `INCLUDE_ASM` overlay functions whose `docs/hard*.md` rows name them without an attempt figure. Scores are `tools/diff.py` figures (lower is closer).
Nothing on the list is in `.team/m7-farmhits24-list.txt` or changed on the farmhits/lane3/lane4/lane6 branches.

## Matched (rows elsewhere disproved)

- `func_80110AF0` (st06): MATCHING (`87fa5666d`). The old row `docs/hard-m7-sweep86.md:28` ("FUNCTIONAL only") is disproved: it takes the record, both callers pass it, same code.
- `func_80118708` (st06): MATCHING (`63af6aaf8`). The old "unset registers" claim was a decompiler artifact; the declaration is unprototyped because two callers pass an ignored second argument.

## Attempted, not matched

### func_80105578 (`src/ovl/st14/text_801011D4.c`, 708 B)
Size matches (708 B); the second branch (`f0C`/`p[3]` growth and the `func_80031618` spawn), the `RotMatrixYXZ`/`ScaleMatrix` tail and the frame all match. 9 differing lines remain (score 235), all in
the first branch (`f03 != 0`): the original keeps `a = f0B & 0xff` in `v1` and fills the `beqz` delay slot with `sll a1,v1,2` (the `a << 2` term of the `f40` packet colour), then `sll a0,v1,0x12`, `sll v0,v1,0xa`,
`lui v1,0x200`, `or v0,v0,v1`, `or a0,a0,v0`, `lh v0,0x2c(s1)`, `or a0,a0,a1`; mine puts `a` in `a1` (or `a0`) and computes `a << 2` last. Tried: `a` as `u32` and `u8`; the OR chain in 10 operand orders
(constant first, constant last, `(a<<2)` first or last, explicitly parenthesised tree matching the target's shape: 12 lines, score 465); `rot.vz` stored before and after `rot.vy` (the order after `rot.vy` removed 2 lines);
`p[3] <= 0` branch first and `p[5] -= 0x32` before the `p[1]` update (together they took the function from 724 B / 67 lines to 708 B / 11 lines).
m7-nearmiss2 r1: a full reconstruction (`a` as `u8`, `StgPos` copy for the spawn) is 700 B, 21 lines, score 540. One farm permuter run (45 min, 8 cores, job r0c6flaq, 133k iterations) reached 410 at best, and only by a device:
an extra `r->f40 = 0x02000000;` store that the OR chain then reads back. No plain-C form scored lower. Stays assembly.

### func_80108520 (`src/ovl/st06/text_80107B94.c`, 644 B)
Best plain C: 7 lines, 640 vs 644 B (score 285). The original leaves a `nop` in the load-delay slot after `lhu v0,0xe(s1)` and sets `a0=s1+0xC`, `a1=0x28`, `a3=0x8000` after the `sh v0,0xe(s1)`; mine hoists them.
A typed `pos` view of the 8-byte position lost the frame size (636 B, 19 lines, score 653). Sibling `func_8010A9EC` (st05, `docs/hard-m7-swfix15.md:31-37`) tried a P8 copy, an `s16` halfword, a `volatile u16 *`, `+= -0x28` and a
permuter run; the permuter reached 240 only through a store reorder (a device). Twin `func_801007CC` (st11 `text.c`).
m7-nearmiss2 r1: one farm permuter run (45 min, job r06gxled) from the 7-line form. Score 0 appeared only as `do { if (obj) { *((u16 *)(sub + 0xE)) -= 0x28; } else { *((u16 *)(sub + 0xE)) -= 0x28; } } while (0);`
(a duplicated block inside a `do/while(0)`), 240 only through the store reorder of the `-= 0x28`, and 280 with an empty `do { } while (0);`. All are devices, so none counts. Stays assembly.

## Skipped: a real attempt with figures already exists

| Functions | Size | Row | Figure |
|---|---|---|---|
| `func_80106FCC`, `func_80107024`, `func_801086E8` | 88 B | `hard-families8` section 2 | 84 vs 88 B, 8 lines, score 140 |
| `func_80105D28`, `func_8010E2D4`, `func_801292AC` | 248 B | `hard-families2:28` | 256 vs 248 B, 42 lines, score 3228 |
| `func_801110E8` | 304 B | `hard-families3:56` | 2 lines, score 20 |
| `func_8011CEB4`, `func_80121770` | 308 B | `hard-families3:51`, `hard-walkstops1:32-34` | see rows |
| `func_8010C4A4`, `func_80103CDC`, `func_8010DEF4`, `func_8010A5F8`, `func_80109C28` | 340 B | `hard-families3:46` | 25 lines |
| `func_80121314`, `func_8011CA58`, `func_80109FBC` | 396 B | `hard-families3:41` | 20 lines |
| `func_80123878`, `func_8011FC94`, `func_8010B0A0`, `func_80109974`, `func_80106F28`, `func_8010B64C` (and the rest of the 424 B family) | 424 B | `hard-families3:36-38` | 61 lines, permuter best 2005 |
| `func_8010B548`, `func_801084C8`, `func_801081EC`, `func_80106E04` | 456 B | `hard-families3:68` | 61 lines |
| `func_8011C890` | | `hard-m7-sweep95:6` | 26 lines, score 930 |
| `func_8011C080` | 476 B | `hard-m7-sweep95:10` | 476 vs 480 B, score 525 |
| `func_80114060` | | `hard-m7-sweep96:7` | 55 lines |
| `func_8010601C` | | `hard-m7-sweep96:12` | 36 lines |
| `func_8011917C` | | `hard-m7-sweep96:17` | see row |
| `func_80120F50` (x3) | | `hard-families10:71-73` | 38 lines, score 975 |
| `func_80105F88`, `func_80108F00`, `func_8010925C` | 556 B | `hard-families4:22`, `hard-families10:51` | see rows |
| `func_8010F6C4`, `func_8011A59C` | 572 B | `hard-families12:29` | see row |
| `func_8010A148`, `func_8011CBE4`, `func_801214A0` | 720 B | `hard-families9:42` | see row |
| `func_8010714C`, `func_801115E0`, `func_80120950`, `func_8012478C` | 772 B | `hard-families4:17` | see row |
| `func_80117D80`, `func_80101F80` | | `hard-farmhits6:29`, `:24` | permuter hits used devices |
| `func_8011EEBC` | | `hard-ptrorder:838` | see row |
| `func_80121418`, `func_80116728`, `func_801188C0` | | `hard-m7-sweep97:6, 13, 25` | see rows |
| `func_8010CDB0` | | `hard-ovlbig1:36` | see row |
| `func_80106964` | | `hard-families7:33`, `hard-families5:51` | see rows |
| `func_80115430`, `func_801157E4` | 948 B | `hard-families9:54`, `hard-families10:78` | seven gotos |
| `func_80105298`, `func_80113E6C` | big | `hard-m7-sweep99:18-19`, `hard-m7-sweep98`, `hard-ovlbig1` | hard-logged |
