# m7-mainfourth1 (decomp, r1): eight main-range FUNCTIONALs, one MATCHING

`func_80023728` is MATCHING now (`Scene_view_draw`: `gte_ctc2_rt/tr` and direct scratchpad constants). The other seven stay FUNCTIONAL.
Figures: `tools/diff.py FUNC --nonmatching` after `ninja` (differing lines include reloc-only `i` lines). Size cells are the expected
object's symbol sizes; "built" equals expected unless a size is given.

| Function | Size | At HEAD | Best tried | Blocker |
|---|---|---|---|---|
| `Map_window_draw` | 360 B | 8 lines, 356 B (score 245) | same (column-first index; parenthesised index 20 lines, `if (y0 < y1) for` 11 lines) | the target stores the `0x320` stack local (`li`/`sh 0x16(sp)`) before the four `lbu` and copies the first one with `move s2,v0`; ours stores it after them and loads straight into s2 (4 B short); the permuter output was preprocessed and device-laden, no usable candidate |
| `func_80020BB4` (sibling, not in the list) | 1,700 B | 112 lines, 1,712 B | same | 12 B over, same index shape as 20A4C |
| `func_800221E0` | 380 B | 4 lines (score 220) | 4 lines | the target's pad store reads a local never assigned on that path (UB, so no MATCHING form) and the `D_80139F04` index is added with `addu`; every honest form moves the add |
| `func_800267AC` | 416 B | 22 lines (score 683) | `fns` after the first `bits[0] &=` 20 lines / 999; `model` after the GTE ops 42 lines; direct `*p` reads 22 lines / 683 | s5/s6 swapped, a packed word in a0 where the target has v1, and the `fns`/prologue order |
| `Island_map_marker_draw` | 352 B (0x160) | ~54 lines (score 2610) | `b51 > 3 ? 3 : b51` 49 lines / 2135 but it emits `slti ...,4`; early local vertex sums 54 lines / 2610 | scratchpad address in a0 (target) against a2, the `lui 0x2c80` constant in t1 against a3, quad `lw` order, sum order, store order, `lhu 2(spad)` placement |
| `func_8004E490` | 704 B | 67 lines (score 2150); was ~135 | `s16 *sp` scratchpad base 79 lines, both divisions into temps before the stores 67 lines; 40 random local-declaration shuffles: no gain | registers: target x0=t2 x1=t3 y0=a3 y1=t5 py=t4 dy=a1 xr=t0, ours x0=t0 x1=t4 y0=a1 py=t3 dy=a3 xr=t2; target builds `0x1f8000c0` as `lui v1; ori v1,v1,0xc0`, ours `lui a0; lh a0,0xc0(a0)`; target adds `x0+ta` after the four `sh`, ours before |
| `func_8004E750` | 704 B | 71 lines (score 2195); was 134 | the E490 form | same register and address shapes as E490 (mirror: `x1 - ta`, `y1 - tb`) |
| `func_8004ECD0` | 704 B | 77 lines (score 2360); was 136 | the E490 form | same as E490 (type nibble 5: `y0 + tb`, `yb`) |

`Island_map_marker_draw`'s jump table `jtbl_8001136C` (108 B) is a separate symbol; the old 460 B was the function plus that table.

What moved the 704 B family (one form for all three): reading the scratchpad through an `s16 *` of the same type as `box` stops gcc 2.x
type-based alias analysis from hoisting the loads (reads through `u16 *` casts let the loads move up and are worse); `x0 = box[0] += off`
keeps each box field in its register; both divisions go into `ta`/`tb` before the four stores, as the target does.

The old `func_80023728` rows in `docs/hard*.md` are obsolete (MATCHING).
