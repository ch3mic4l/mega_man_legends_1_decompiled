# m7-mainsixth1: six `game_800203A8.c` FUNCTIONALs that stay FUNCTIONAL (lane 4, r1)

Figures are in-place measurements (the `#ifdef NON_MATCHING` guard dropped or the body swapped, `ninja`, `tools/diff.py FUNC --nonmatching`,
then the source restored). Size cells are the `function size: built N bytes, expected M bytes` line of `tools/diff.py`, checked against the
expected object's symbol sizes (0x430, 0x480, 0x450, 0x540, 0x540, 0x540).
Earlier rows are in `docs/hard-m7-lane6.md`, `docs/hard-ptrorder.md`, `docs/hard-m7-mainasm1.md` and `docs/hard-m7-mainthird1.md`.

| Function (unit) | Size built / expected | Best figure now | Variants tried this round | Why it stays FUNCTIONAL |
|---|---|---|---|---|
| `func_80029608` (`game_800203A8.c`) | 1,052 / 1,072 B | 147 lines, score 4417 | explicit `head`/`tag` whole-word link block (no change in score) | the target keeps 0xFFFFFF, 0x07000000 and 0x09000000 in saved registers (`s2`, `s1`, ...) above the loops; only a constant parked in a local reproduces that, which is a device |
| `func_8002A6E8` (`game_800203A8.c`) | 1,128 / 1,152 B | 137 lines, score 3561 | none new (same form as `hard-ptrorder.md`) | same hoisted link constants as `func_80029608`; no device-free expression form moves them |
| `func_800203A8` (`game_800203A8.c`) | 1,048 / 1,104 B | 119 lines, score 3770 (scalar `extern s8 D_800987DC`) | `extern s8 D_800987DC[]` with `[0]` uses: 119 lines, 1,088 B, score 4035 (worse: the loads still get `addiu` + `0(v1)` where the target uses `lui`/`lbu %lo` per access and `lui at`/`sb` for stores) | the target addresses `D_800987DC` and `D_8009893C` with `lui` on every access (the -G0 form) in a -G32 unit; a `[]` extern does not reproduce it and a -G0 cut needs the user's approval |
| `func_80022A94` (`game_800203A8.c`) | 1,500 / 1,344 B | 284 lines, score 17999 | none new (twin of `func_8002626C`, `hard-m7-mainasm1.md`) | hand-scheduled GTE code; no C form near the target (156 B too big) |
| `func_8002466C` (`game_800203A8.c`) | 1,352 / 1,344 B | 21 lines, score 565 | none new (`hard-m7-lane6.md` addendum 1 covers the forms) | the only diffs are three `sh zero` pad stores the target lacks plus a loop-tail order; the asm reads halves of the stack record that are never written (`lwc2`), so the C reads an unset local (UB) and cannot be MATCHING |
| `func_80029C18` (`game_800203A8.c`) | 1,480 / 1,344 B | 276 lines, score 19571 | none new | same hand-GTE family as `func_80022A94`; 136 B too big, no C form near |
