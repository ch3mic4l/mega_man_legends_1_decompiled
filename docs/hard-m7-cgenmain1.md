# m7-cgenmain1 r1: main codegen rows, 1.1–1.35 KB

BASE `22e7f199e` (lane4 merge of master). Figures are `tools/diff.py FUNC --nonmatching` (linked, by address) for the committed bodies,
and `--nonmatching --by-name` for scratch trials (the trial file made the linked ELF stale; the by-name baseline is given beside each).
Nothing was promoted; every trial was reverted. Farm permuter: 26 jobs submitted (ids below); all stayed queued behind a farm sweep
and were cancelled on the orchestrator's instruction (`farm cancel --wait`, "all 26 job(s) confirmed stopped"): **not run: farm queue**.

## Shared asm among the 1,344 B rows

Masked asm (addresses, symbols and immediates masked): `func_8002626C` and `func_80022A94` differ in 120 diff lines (same logic; one
holds a scratchpad address in a register, the other uses `lui` per access, and two temporaries swap); `func_80029C18` differs from
both in 665 lines (a different function). `func_8002626C` is asm-identical to `func_8002466C` (hard-m7-mainbig3), outside the pool.
No shared form converts more than one pool row.

## Rows

| Row | Linked start | Measured tries (best) | Disposition |
|---|---|---|---|
| `func_80060618` | 28 / 240, 1252/1256 | 70 forms of the case-3 choice store; 225-form type/use sweep; 24 local orders; 60 `list_pos`-type × copy forms. Best: `s32 choice = D_80098B2D; u16 next = choice; ST(4) = choice; ST(5) = next; if (next != 0) ST(5) = choice + 1;` 24 lines, score 133, 1256/1256 by name (baseline by name 24 / 220, 1252/1256): the choice site is then exact (`lbu v1; move v0,v1; sb v1,4; beqz v0; sb v0,5`) | FUNCTIONAL. The `u16` copy is the refused narrow copy, and it flips global allocation of `pl` / `list_pos` (s1/s2 swap, ~22 lines) |
| `func_8002626C` | 21 / 565, 1352/1344 | Without the three pad stores (refused, see below): 18 / 265, 1340/1344. Then the triangle loop's step after the three index reads (`for (list_offset = 16; list_offset < 28;) { ...; list_offset += 3; ...}`): 17 / 305, 1344/1344. UV load orders (4) and operand orders (4): no gain. Loop form with the pads kept: 20 / 605, 1356/1344 | FUNCTIONAL: unwritten pad halves (ruled, m7-ubfree1fix) |
| `func_80022A94` | 284 / 17999, 1500/1344 | none new (hand-scheduled GTE, 156 B over) | FUNCTIONAL |
| `func_80029C18` | 282 / 19601, 1480/1344 | Without the pad zeroing: 270 / 18971, 1456/1344 | FUNCTIONAL |
| `func_80023144` | 172 / 4295, 1316/1320 | diff survey only: 109 register lines, 25 structural | FUNCTIONAL |
| `func_8002EE90` | 148 / 1383, 1304/1304 | `D_8009888C` added to `absolute_externs` was not measurable without `make expected` (reverted); lane6gap1's -G0 figure (~120 lines) stands | FUNCTIONAL |
| `func_8002DEEC` | 6 / 125, 1248/1252 | none: the gap is the assembler's `ori $at` / `ori` small-constant expansions (standing decision) | FUNCTIONAL |
| `func_8001246C` | 196 / 11892, 1164/1228 | none | FUNCTIONAL |
| `func_8002D50C` | 75 / 1298, 1176/1172 | none new (unwritten vector halves + absolute-word gap, hard-m7-mainthirteenth1) | FUNCTIONAL |
| `func_8002A6E8` | 137 / 3561, 1128/1152 | survey: the original hoists `0x07000000` and `0x00FFFFFF` (the link constants) out of both face loops (t8/t9) and ours does not; 109 register lines follow from it | FUNCTIONAL |
| `Moji_cmd_CE_name_entry`, `func_800514FC`, `func_8004F44C` | - | not tried: `game_800485E4.c` busy on lane6 | excluded: branch-changed |
| `func_8004441C` | - | not tried: `game_80043F34.c` busy on lane3 | excluded: branch-changed |

## func_80060618: why the copy

The RTL (`cc1 -dr -dc -dl -dg`, scratch) shows our `if (choice != 0)` as `zero_extend:SI (reg:QI choice)` folded by combine into the
branch. The original's `move v0,v1` is that zero-extended value kept as its own insn, which needs a second user: the `ST(5)` store in the
delay slot. With the `u16` copy the site matches, but its extra insn lengthens `pl`'s live range from 172 to 174 insns, and global
allocation's priority (floor_log2(refs) × refs / live length) then puts `list_pos` (5 refs, 48 insns: 0.2083) ahead of `pl` (12 refs:
36/174 = 0.2069, was 36/172 = 0.2093). Any form with the copy needs one insn less inside `pl`'s range, or one more in `list_pos`'s.

## Unwritten pads (rows 8002626C, 8002466C, 80029C18, 8002D50C)

The originals load the stack vectors' pad halves with `lwc2` into VZ0..VZ2 and never store them. `pc_gte_lwc2` (`src/pc/gte/gte.c`)
copies all four bytes before `pc_gte_mtc2` drops the upper half, so the pads are read on PC and must be defined (m7-ubfree1fix).
A lever, not tried: `pc_gte_lwc2` reading only the low halfword for the 16-bit data registers, so nothing reads the pad on either side.

## Farm jobs (all cancelled while queued)

`8002DEEC` omn4ztqc, omsij5vp; `80060618` omnnmu7j, omt0xdin, on1rrnds, on270kva, (u16 form) ongd9gd1, ongrn18n; `8002626C`
omo7bjfy, omtkzoub, (pad-free loop form) omx27hed, omxppc8z; `8002D50C` omoq91sw, omu4b8xm; `8002EE90` omp9hcd1, omun90k8; `80023144`
ompt8c5p, omv6zawb; `8002A6E8` omqdt8ri, omvqglr4; `80029C18` omqxtjy0, omw9s87i; `80022A94` omrg7lhe, omwstabc; `8001246C` omrxws5k,
omxbe6iu. Each 16 cores, 2G, 1800 s, `--where any`.
