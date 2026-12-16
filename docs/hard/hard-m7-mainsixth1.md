# m7-mainsixth1: six `game_800203A8.c` FUNCTIONALs that stay FUNCTIONAL (lane 4, r1)

Figures are in-place measurements (the `#ifdef NON_MATCHING` guard dropped or the body swapped, `ninja`, `tools/diff.py FUNC --nonmatching`,
then the source restored). Size cells are the `function size: built N bytes, expected M bytes` line of `tools/diff.py`, checked against the
expected object's symbol sizes (0x430, 0x480, 0x450, 0x540, 0x540, 0x540).
Earlier rows are in `docs/hard/hard-m7-lane6.md`, `docs/hard-ptrorder.md`, `docs/hard/hard-m7-mainasm1.md` and `docs/hard/hard-m7-mainthird1.md`.

| Function (unit) | Size built / expected | Best figure now | Variants tried this round | Why it stays FUNCTIONAL |
|---|---|---|---|---|
| `func_80029608` (`game_800203A8.c`) | 1,052 / 1,072 B | 147 lines, score 4417 (r2 parked-constant device form: 126 lines, score 2651) | explicit `head`/`tag` whole-word link block (no change in score); r2: parked constants, 126 lines at best (see "r2" below) | the target keeps 0xFFFFFF, 0x07000000 and 0x09000000 in saved registers (`s2`, `s1`, ...) above the loops; only a constant parked in a local reproduces that, which is a device |
| `func_8002A6E8` (`game_800203A8.c`) | 1,128 / 1,152 B | 137 lines, score 3561 (r2 parked-constant device form: 71 lines, score 550) | none new (same form as `hard-ptrorder.md`); r2: parked constants, 71 lines, score 550 at best (see "r2" below) | same hoisted link constants as `func_80029608`; no device-free expression form moves them |
| `Debug_draw_text` (`game_800203A8.c`) | 1,048 / 1,104 B | 119 lines, score 3770 (scalar `extern s8 Debug_text_page_shown`) | `extern s8 Debug_text_page_shown[]` with `[0]` uses: 119 lines, 1,088 B, score 4035 (worse: the loads still get `addiu` + `0(v1)` where the target uses `lui`/`lbu %lo` per access and `lui at`/`sb` for stores) | the target addresses `Debug_text_page_shown` and `Debug_text_queue_end` with `lui` on every access (the -G0 form) in a -G32 unit; a `[]` extern does not reproduce it and a -G0 cut needs the user's approval |
| `func_80022A94` (`game_800203A8.c`) | 1,500 / 1,344 B | 284 lines, score 17999 | none new (twin of `func_8002626C`, `hard-m7-mainasm1.md`) | hand-scheduled GTE code; no C form near the target (156 B too big) |
| `func_8002466C` (`game_800203A8.c`) | 1,352 / 1,344 B | 21 lines, score 565 | r2: `do`/`while` loop shape 18 lines, score 500; pad-store forms all 21 (see "r2" below) | the only diffs are three `sh zero` pad stores the target lacks plus a loop-tail order; the asm reads halves of the stack record that are never written (`lwc2`), so the C reads an unset local (UB) and cannot be MATCHING |
| `func_80029C18` (`game_800203A8.c`) | 1,480 / 1,344 B | 276 lines, score 19571 | none new | same hand-GTE family as `func_80022A94`; 136 B too big, no C form near |

## r2: figures per variant (scratch measurements; the source was restored after each, nothing in `src/` or `config/` changed)

Method as above: patch `src/main/game_800203A8.c` in place, `tools/diff.py FUNC --nonmatching`, restore the file. Figures are "lines, score".

### `func_8002466C` (base 21 lines, score 565, 1,352 / 1,344 B)
| Variant | Figure |
|---|---|
| `do { ... k += 3; ... } while (k < 28)` for the triangle loop, step after the three index reads (best) | 18 lines, score 500 |
| post-increment pointer in the triangle loop | 38, 1800 |
| pointer-walking loop (`ptrloop`) | 41, 1895 |
| `for` loop with the step moved up (`kpp`) | 31, 1060 |
| uv loads reordered (several orders) | 18, 500 (same as the `do`/`while` form) or worse |
| register / statement shuffles of the two quad loops | about 53 |
| a temporary for the first index (`tmpA`) | 55, 3170 |
| swap of the lines at 194 (`swap194`) | 24, 560 |
| move of the line at 196 (`mv196`) | 29, 1685 |
| `s190` | 47, 1225 |
| write pointer read through a temporary, in several places | 18, 500 or worse |
| `p` loaded first | 25, 730 |
| pad halves zeroed in a different place: before the second RTPT / in the order 11, 7, 3 / three separate statements next to the vector writes / three word stores through a `u32 *` view | 21, 565 each |

The form with the best figure (18 lines) is not committed: it is still FUNCTIONAL (more than 8 lines, so no permuter run), so it gains nothing. What
is left: the three pad stores (the original never writes the pad halves it loads with `lwc2`: the C must read an unset local, which is UB, or
write them, which adds three stores), an `a3`/`t0` swap, `lw a1` against `lw v0` + `move a1, v0` in the triangle loop, and branch offsets. No
device-free form drops the three stores, so the function stays FUNCTIONAL.

### `func_80029608` (base 147 lines, score 4417, 1,052 / 1,072 B) and `func_8002A6E8` (base 137, score 3561, 1,128 / 1,152 B)
The target holds 0xFFFFFF, 0x07000000 and 0x09000000 in saved registers above the loops. The compiler hoists a constant only from a variable
(`lui`/`ori` per use otherwise), so every variant that gets nearer parks the constants in locals.

| Variant | `func_80029608` | `func_8002A6E8` |
|---|---|---|
| base (explicit inline link math / `addPrimLen`) | 147, 4417 | 137, 3561 |
| explicit inline form `(u32)p & 0xFFFFFF` with whole-word tag | 147, 4417 | 137, 3561 |
| `msk` local only (mask in a local set at the top) | 133, 3373 | not run |
| `msk` + `len7` + `len9` all set at the declaration (A) | not run | 94, 1467 (1,160 / 1,152 B) |
| `msk` + `len7` set together (C) | 135, 3441 (1,064 B) | not run |
| `msk`, `len7`, `len9` declared in order len7, len9, msk (D) | 131, 3292 (1,076 B) | not run |
| constants declared first (E) | 130, 3072 (1,076 B) | 88, 1423 |
| slot read into a temporary (F) | 131, 3292 | not run |
| `len9` set before the quad loop (G) | 127, 3036 (1,068 B) | not run |
| all three set just before their loops (H) | 127, 3225 | not run |
| `len9` inline, `msk` + `len7` locals (I) | 134, 3410 | not run |
| `msk` at the declaration, `len7` before the triangle loop, `len9` before the quad loop (J, K) | 126, 2651 (1,068 / 1,072 B), best | 88, 1423 |
| J with `len9` inline (L) | 133, 2836 | not run |
| one reused `lenw` local (0x07000000 before the triangle loop, 0x09000000 before the quad loop), `msk` at the declaration (M, M2: both declaration orders) | not run | 71, 675 |
| `msk` and `lenw` both set before the triangle loop (M3) | not run | 71, 550 (best) |
| `msk` first, then `lenw`, before the triangle loop (M4) | not run | 72, 700 |
| M3 with `register` on both locals (M5) | not run | 71, 550 (no change) |
| declaration after a statement (C89 `parse error before 'msk'`) | does not compile | does not compile |

What is left in the nearest forms is register assignment and order: the saved-register numbering, the `lui t8, 0x700` / `lui t8, 0xff` order, `t0`
against `a3`, the order of two loads, and (for `func_80029608`) the frame size (0x40 against 0x38) and `arg0` in `t4` against `t2`. `register` changes
nothing (M5 = M3). A typed temporary for the constant is the same as a local here (the variants above are that form). Verdict: still FUNCTIONAL.
The only forms that move the constants park them in locals (a device by the 2026-10-23 ruling), and the explicit `(u32)p & mask` forms are not
PC-portable (`PSX_LINK` / `addPrimLen` are the portable spellings, and they inline the constants).

### `Debug_draw_text` (base 119 lines, score 3770, 1,048 / 1,104 B): -G measurement, scratch only
`tools/diff.py Debug_draw_text --nonmatching -G N` (a scratch object of the whole unit at -G N; no build, no `config/` change):

| -G | Lines | Score | Size built / expected |
|---|---|---|---|
| 0 | 129 | 4570 | 1,180 / 1,104 B |
| 8, 16, 32, 64 | 119 | 3770 | 1,048 / 1,104 B |

-G0 is worse (the function is 76 B too big instead of 56 B too small, and 10 more lines differ), so a -G0 cut (decision gate D1) would not help and
is not proposed. The size gap at -G32 is the `lui` + `lbu %lo` pairs the target uses for `Debug_text_page_shown` / `Debug_text_queue_end` against our gp-relative loads
(no -G value in the sweep gives a better figure than -G32).
