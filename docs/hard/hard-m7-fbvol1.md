# m7-fbvol1: st02 F136 / F137 (+ st00 F125): plain cursors with marked volatile views (FBURN-Q1 (a))

BASE `215a8d3c4b` (Step 0 merge of mml1-1.0). Claude Opus 5.5, 2026-12-08. Ruling FBURN-Q1 (a) (user 2026-12-08 11:03): the
st02 sequence cursors may be declared plain and read through a marked volatile view `*(volatile u32 *)&cursor` where the original
reloads them, FAKEMATCH(volatile) for this family only.

## Result: the flip does not match; nothing landed

| Function | BASE | Best with plain cursors | Kept |
|---|---|---|---|
| st02 `Stg_start_sequence_a` .. `_d` (116 B) | MATCHING (cursor declared `volatile`) | 2 lines, 120 B (a volatile read view) | MATCHING, unchanged |
| st02 F136 `Stg_step_sequences_ab` (360 B) | FUNCTIONAL, 21 lines (758), 356 B | 12 lines (680), 352 B | FUNCTIONAL, unchanged |
| st02 F137 `Stg_step_sequences_cd` | FUNCTIONAL, 21 lines (758), 356 B | not measured (textual twin of F136) | FUNCTIONAL, unchanged |
| st00 F125 `Stg_step_sequences_ab` and its two setters | FUNCTIONAL / MATCHING | not tried: the brief runs st00 only after st02 closes | unchanged |

Brief item 3 applies: the declarations stay `extern volatile u32`, the setters stay MATCHING as at BASE, F136/F137 keep their
committed FUNCTIONAL bodies. F136's 12-line form is not "strictly better" in the sense the brief allows: it needs the plain
declaration, and the plain declaration costs the four MATCHING setters their match (2 lines each at best).

## Why a view is not a volatile object for cc1

With the cursor declared `volatile`, cc1 expands each access as a volatile memory reference to the symbol itself and splits the
address into `lui reg,%hi(sym)` + `lw reg,%lo(sym)(reg)`. A view `*(volatile u32 *)&sym` of a plain cursor expands the address
first (`lui reg,%hi(sym)` + `addiu reg,reg,%lo(sym)`) and then a volatile load `lw reg,0(reg)`; the passes that would fold the
`addiu` into the load's offset leave volatile references alone, so the `addiu` stays: one more instruction per volatile access
(setter: 120 B against 116 B, the reload `lw v0,%lo(...)(v0)` replaced by `addiu` + `lw v0,0(v0)`; trial 3 listing). That is the
same "address in a register" shape the original shows for the backstep's `+=` in F136/F137 (so the `+=` view fits there), but the
original's other cursor accesses are symbol-direct, which a plain declaration gives only without volatile, and the setters' reload
needs volatile. No view spelling gives a symbol-direct volatile access: the array-of-one and one-member record views keep the
`addiu` + `lw 0(reg)` pair too (trial 4, `261208-234134-ef06c3`).

## Tries (each one MJS job at `b43c4b9aa8`; `tools/diff.py FUNC --nonmatching --by-name --unit st02/opening_flight_scene`)

Setters (all four give the same figure; `S*` rows have the four cursor declarations plain):

| Form | Lines (score), size | Job |
|---|---|---|
| BASE (declared `volatile`) | MATCH | `261208-232450-741ac5` |
| plain declaration, plain accesses | 11 (550), 108 B | `261208-232450-741ac5` |
| plain declaration, read through `*(volatile u32 *)&cursor` | 2 (105), 120 B | `261208-232450-741ac5` |
| the same as `((volatile u32 *)&cursor)[0]` | 2 (105), 120 B | `261208-233124-4f9e4c` |
| read and store through the view | 9 (355) | `261208-232450-741ac5` |
| store through the view only | 7 (390), 120 B | `261208-232450-741ac5` |
| the same as `(*(volatile u32 (*)[1])&cursor)[0]` (an array-of-one view) | 2 (105), 120 B | `261208-234134-ef06c3` |
| the same as `((volatile FbvolBox0 *)&cursor)->v` (a one-member record view; tried for evidence only, a fake record view is [M1]) | 12 (1045), 120 B | `261208-234134-ef06c3` |

F136 (`Stg_step_sequences_ab`; plain declarations, setters with the read view). Modes per cursor access: top duration read (T),
backstep `+=` (A), step-block read (R) and store (W): P plain, V volatile view, X `*(u32 *)&cursor` (identical to P with a plain
declaration); counter (C): V `*(volatile u16 *)&count` views as in the m7-fablepass10 body, P plain; `count` local `s32` unless noted.

| Form | Lines (score), size | Job |
|---|---|---|
| BASE body, declared `volatile` | 21 (758), 356 B | `261208-232450-741ac5` |
| BASE body (its `volatile u32 *cursor_p` backstep), plain declaration | 21 (758), 356 B | `261208-233124-4f9e4c` |
| T V, A X or P, R/W V, C V (the mirror of the refused 0-line form) | 36 (2344), 348 B | `261208-232450-741ac5` |
| T V, A X or P, R/W V, C P | 50 (3864), 348 B | `261208-232450-741ac5` |
| T V, A X or P, R/W P, C V / C P | 34 (2469), 356 B / 44 (3799), 364 B | `261208-232450-741ac5` |
| T V, A V, R/W V, C V / C P | 39 (2174), 336 B / 53 (3414), 336 B | `261208-232450-741ac5` |
| T V, A V, R/W P, C V / C P | 40 (2134), 348 B / 50 (3184), 356 B | `261208-232450-741ac5` |
| T P, A X or P, R/W V, C V / C P | 40 (2378), 328 B / 50 (3278), 336 B | `261208-232450-741ac5` |
| T P, A X or P, R/W P, C V / C P | 34 (2028), 328 B / 44 (3358), 336 B | `261208-232450-741ac5` |
| T P, A V, R/W V, C V / C P | 18 (1310), 352 B / 28 (1930) | `261208-232450-741ac5` |
| **T P, A V, R/W P, C V** (the brief's form) | **12 (680), 352 B** | `261208-232450-741ac5`, `261208-233124-4f9e4c` |
| T P, A V, R/W P, C P | 22 (2010) | `261208-232450-741ac5` |
| T P, A V, R P W P, C V, `u16 count` | 16 (1400) | `261208-233124-4f9e4c` |
| T P, A V, R P W V, C V, `s32` / `u16` | 20 (1330) / 24 (2050), 368 B | `261208-233124-4f9e4c` |
| T P, A V, R V W P, C V, `s32` / `u16` | 18 (890), 368 B / 14 (680), 376 B | `261208-233124-4f9e4c` |
| T P, A V, R V W V, C V, `s32` / `u16` | 18 (1310), 352 B / 22 (1520) | `261208-233124-4f9e4c` |
| T P, A as the array-of-one view, R/W P, C V | 12 (680), 352 B | `261208-234134-ef06c3` |
| T P, A as the one-member record view, R/W P, C V | 18 (800), 352 B | `261208-234134-ef06c3` |

`261208-231834-414874` (trial 1) gave no figures: the harness took diff.py's stale-ELF note line as the verdict (the fablepass10fix1
harness bug); fixed and rerun as trial 2 (`261208-232450-741ac5`).

About 45 minutes of the 3.5 h time box were used: the cause is the expansion of any volatile access through an address, so
further spellings of the same view were not tried; the brief stops here (item 3).

## Reopen with

A ruling that admits the declared-volatile cursor with a marked non-volatile access for the backstep (the refused 0-line form of
m7-fablepass10, `2819646df9`), for example through one named PS1/PC split macro; or a per-symbol compiler setting for these cursors
(gate D1, [M8]); a volatile view of a plain cursor cannot give the original's symbol-direct volatile loads.
