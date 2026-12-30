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

| Row | Original linked start | Measured tries (best) | Disposition |
|---|---|---|---|
| `func_80060618` | 28 / 240, 1252/1256 | 70 forms of the case-3 choice store; 225-form type/use sweep; 24 local orders; 60 `list_pos`-type × copy forms. Best: `s32 choice = D_80098B2D; u16 next = choice; ST(4) = choice; ST(5) = next; if (next != 0) ST(5) = choice + 1;` 24 lines, score 133, 1256/1256 by name (baseline by name 24 / 220, 1252/1256): the choice site is then exact (`lbu v1; move v0,v1; sb v1,4; beqz v0; sb v0,5`) | FUNCTIONAL. The `u16` copy is the refused narrow copy, and it flips global allocation of `pl` / `list_pos` (s1/s2 swap, ~22 lines) |
| `func_8002626C` | 21 / 565, 1352/1344 | Prior sibling `func_8002466C` ([ubfree1](hard-m7-ubfree1.md#m7-ubfree1-r1-free-census-rows-held-by-ruled-ub-classes-lane6)): removing the three pad stores gave 18 / 265, 1340/1344. Moving the triangle loop's step after the three index reads as well gave 17 / 305, 1344/1344. The original round reproduced those figures by name. Its new UV load orders (4) and operand orders (4) gave no gain, and its pad-preserving loop form gave 20 / 605, 1356/1344 by name. | FUNCTIONAL. The pad-free forms still differ. |
| `func_80022A94` | 284 / 17999, 1500/1344 | none new (hand-scheduled GTE, 156 B over) | FUNCTIONAL |
| `func_80029C18` | 282 / 19601, 1480/1344 | Without the pad zeroing: 270 / 18971, 1456/1344 | FUNCTIONAL |
| `func_80023144` | 172 / 4295, 1316/1320 | diff survey only: 109 register lines, 25 structural | FUNCTIONAL |
| `func_8002EE90` | 148 / 1383, 1304/1304 | `D_8009888C` added to `absolute_externs` was not measurable without `make expected` (reverted); lane6gap1's -G0 figure (~120 lines) stands | FUNCTIONAL |
| `func_8002DEEC` | 6 / 125, 1248/1252 | none: the gap is the assembler's `ori $at` / `ori` small-constant expansions (standing decision) | FUNCTIONAL |
| `func_8001246C` | 196 / 11892, 1164/1228 | none | FUNCTIONAL |
| `func_8002D50C` | 75 / 1298, 1176/1172 | none new (unwritten vector halves + absolute-word gap, hard-m7-mainthirteenth1) | FUNCTIONAL |
| `func_8002A6E8` | 137 / 3561, 1128/1152 | survey: the original hoists `0x07000000` and `0x00FFFFFF` (the link constants) out of both face loops (t8/t9) and ours does not; 109 register lines follow from it | FUNCTIONAL |
| `Moji_cmd_CE_name_entry`, `func_800514FC`, `func_8004F44C` | - | not tried: `collide_moji_hud.c` busy on lane6 | excluded: branch-changed |
| `func_8004441C` | - | not tried: `stage_fx.c` busy on lane3 | excluded: branch-changed |

## func_80060618: why the copy

The RTL (`cc1 -dr -dc -dl -dg`, scratch) shows our `if (choice != 0)` as `zero_extend:SI (reg:QI choice)` folded by combine into the
branch. The original's `move v0,v1` is that zero-extended value kept as its own insn, which needs a second user: the `ST(5)` store in the
delay slot. With the `u16` copy the site matches, but its extra insn lengthens `pl`'s live range from 172 to 174 insns, and global
allocation's priority (floor_log2(refs) × refs / live length) then puts `list_pos` (5 refs, 48 insns: 0.2083) ahead of `pl` (12 refs:
36/174 = 0.2069, was 36/172 = 0.2093). Any form with the copy needs one insn less inside `pl`'s range, or one more in `list_pos`'s.

## Unwritten pads (rows 8002626C, 8002466C, 80029C18, 8002D50C)

At the original review tip, `pc_gte_lwc2` copied four bytes before `pc_gte_mtc2` discarded the VZ upper halves. The later [m7-gtevz1 ruling](hard-m7-gtevz1.md) narrows those PC reads to the low halfword. The pad-free `func_8002626C` and `func_80029C18` forms still differ from the originals.

On the line path in `func_8002D50C`, the original feeds RTPT a whole unwritten third vertex. VXY2 still reads both X and Y as a full word, and the VZ2 low half is also unwritten. The lane4 FUNCTIONAL body initializes all three components. An independent absolute-word codegen gap remains ([mainthirteenth1](hard-m7-mainthirteenth1.md#func_8002d50c-model_tablesc-functional-1172-b)).

## Farm jobs (all cancelled while queued)

`8002DEEC` omn4ztqc, omsij5vp; `80060618` omnnmu7j, omt0xdin, on1rrnds, on270kva, (u16 form) ongd9gd1, ongrn18n; `8002626C`
omo7bjfy, omtkzoub, (pad-free loop form) omx27hed, omxppc8z; `8002D50C` omoq91sw, omu4b8xm; `8002EE90` omp9hcd1, omun90k8; `80023144`
ompt8c5p, omv6zawb; `8002A6E8` omqdt8ri, omvqglr4; `80029C18` omqxtjy0, omw9s87i; `80022A94` omrg7lhe, omwstabc; `8001246C` omrxws5k,
omxbe6iu. Each 16 cores, 2G, 1800 s, `--where any`.

## Follow-up r1 linked hand forms

The follow-up started at lane4 `7970fb51036371dcc54ebe4d6f08285a31613fce`, after m7-gtevz1. Each trial used the linked PS1 ELF with `tools/diff.py FUNC --nonmatching`. Figures are differing lines / score, current/target bytes. Bold marks the best new form by score, used to start the farm jobs.

| Function | Linked start | First new form | Second new form |
|---|---|---|---|
| `func_80022A94` | 284 / 17999, 1500/1344 | **Use one vertex-array base with fixed GTE offsets (274 / 17719, 1492/1344)** | Use offset-based screen GTE stores and a counted triangle loop (277 / 18034, 1456/1344) |
| `func_80023144` | 172 / 4295, 1316/1320 | Hoist the initial X remainder out of the scanline loop (190 / 7065, 1304/1320) | **Select the texture row before the inner sprite loop (189 / 5520, 1324/1320)** |
| `func_8002EE90` | 152 / 1408, 1304/1304 | **Walk the one-word occupancy snapshot for the 0x10 pool by shifting it each step (156 / 1688, 1304/1304)** | Walk a descending occupancy mask in both 32-entry bank scans (163 / 3588, 1296/1304) |
| `func_8002DEEC` | 6 / 125, 1248/1252 | **Index the fog table with unsigned depth shifted by seven after the nonnegative depth tests (14 / 935, 1232/1252)** | Pick the mask-sized fog index as an unsigned intermediate before the scratchpad store (15 / 1135, 1232/1252) |
| `func_8001246C` | 196 / 11892, 1164/1228 | Use separate screen-row loops for the two columns of the register display (225 / 14477, 1188/1228) | **Read the exception PC and cause out of the already-copied register snapshot (198 / 12142, 1164/1228)** |
| `func_8002D50C` | 75 / 1198, 1180/1172 | Split both line endpoints into component stores and keep V2 zero (97 / 2988, 1192/1172) | **Load the sprite origin directly into V0 from the record (39 / 1075, 1168/1172)** |
| `func_8002A6E8` | 137 / 3561, 1128/1152 | Hoist the mesh texture page and CLUT halves for both face loops (144 / 4552, 1112/1152) | **Advance each face cursor in the for iteration expression (137 / 3561, 1128/1152)** |

An additional `func_8002626C` trial grouped the left and right midpoint components into two signed-halfword arrays. The linked result was 93 differing lines, score 4563, 1392/1344 B. The lane4 baseline was 17 differing lines, score 305, 1344/1344 B. The trial was reverted.

## Follow-up r1 farm jobs

Each job requested 8 cores, 2G and scheduler placement with `--where any`. The search time was 1500 s with an 1800 s started-job deadline. All 14 jobs were still queued at the 2700 s limit. The farm confirmed cancellation while queued and recorded no start time for any job.

| Function | Farm jobs | Result |
|---|---|---|
| `func_80022A94` | `p0dhwmw6`, `p0cvuags` | not run: farm queue |
| `func_80023144` | `p0c8qhg5`, `p0dhwdqj` | not run: farm queue |
| `func_8002EE90` | `p0c8styb`, `p0c8qvf8` | not run: farm queue |
| `func_8002DEEC` | `p0c8x0td`, `p0esb1lo` | not run: farm queue |
| `func_8001246C` | `p0e5vm09`, `p0c7nmgh` | not run: farm queue |
| `func_8002D50C` | `p0c8x8zi`, `p0c8pj5b` | not run: farm queue |
| `func_8002A6E8` | `p0cvxbyo`, `p0ffh4o9` | not run: farm queue |

Farm searches remain pending for all seven rows. The next retry can submit the bold hand forms above when the farm has capacity. The fourteen linked hand trials yielded no match.
