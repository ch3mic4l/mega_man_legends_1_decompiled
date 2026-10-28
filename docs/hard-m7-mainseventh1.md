# m7-mainseventh1: six main FUNCTIONALs that stay FUNCTIONAL (lane 4, r1)

Figures are in-place measurements (the `#ifdef NON_MATCHING` guard dropped or the body swapped, `ninja`, `tools/diff.py FUNC --nonmatching`,
then the source restored). Size cells are the `function size: built N bytes, expected M bytes` line of `tools/diff.py`, checked against the
expected object's symbol sizes (480, 520, 528, 572, 696 and 704 B). `func_80063C30` (704 B) became MATCHING this round (`55ec1bbf2`) and has no row.
Earlier rows are in `docs/hard.md`, `docs/hard-ptrorder.md`, `docs/hard-m7-functd7.md` and `docs/hard-m7-mainsixth1.md`.

| Function (unit) | Size built / expected | Best figure now | Variants tried this round | Why it stays FUNCTIONAL |
|---|---|---|---|---|
| `func_8004B1E0` (`game_800485E4.c`) | 480 / 480 B | 13 lines, score 165 (farm permuter job shqufxzo, 30 min, best variant) | one 30-minute farm permuter run from the 13-line form (score 850 at the start); the best output (160) reorders the offset stores, chains the `ox`/`oz` stores and wraps the `list` assignment in `do { } while (0)` | the target loads the two `0x7E00`/`0x8200` choices into `v1` where cc1 picks `v0`, and sets `s4`/`s6` after the `sh` stores; the remaining 13 lines are those two spots, and the only forms that reach 165 use a scheduling device (`do {} while (0)`, store order nothing explains) |
| `func_8005CCF4` | 504 / 520 B | 71 lines, score 1880 | frame 0x30 against the target's 0x38 | the built frame is 0x30 against the target's 0x38 (16 bytes short in the body); no device-free form moved it, and the cause was not isolated |
| `func_80046F38` (`game_80043F34.c`) | loop form 208 / 528 B; unrolled A 440, B 540, C 536 | B: 78 lines, score 2560; C: 97 lines, 1860; A: 134 lines; loop form: 131 lines, 12530 | loop and three unrolled forms; the 23-line / score 1180 / 524 B figure in the older row did not reproduce | the loop form is far shorter than the target (208 against 528 B); the unrolled forms land within 12-88 B but differ in 78-134 lines, and the best of them needs a statement order nothing explains |
| `func_8004920C` | 584 / 572 B | 46 lines, score 1375 | none new | cc1 emits 12 bytes more than the target; the extra bytes shift every later branch, so most of the 46 lines are that shifted tail (the source of the 12 bytes was not isolated) |
| `func_8004AF28` | 704 / 696 B | 21 lines, score 660 (baseline 720 B, 100 lines, score 3624) | two-pointer form (`part` and `q = part + 6` kept apart) | cc1 merges `part` and `q = part + 6` into one induction variable; the target keeps two pointers and six saved registers where this form needs seven |
| `func_8004EA10` | 696 / 704 B | 106 lines, score 5145 (HEAD form: 660 B, 134 lines, 6250) | a 684 B / 120 line / 5200 form; `s16` locals: 115 lines, 6890 | no plain form reached the target's register assignment (106 lines at best, 696 B against 704 B); one variant lost a store (re-added: still worse) |
