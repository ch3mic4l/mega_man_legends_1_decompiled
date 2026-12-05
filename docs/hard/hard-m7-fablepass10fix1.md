# Fable form pass 10, fix round (m7-fablepass10fix1 r1)

BASE `9e85dff7a1` (Step 0 merge of master). Claude Fable 5.2, 2026-12-05. The fix round of the m7-fablepass10 review
(`docs/hard/hard-m7-fablepass10.md` holds the first pass).

## Result

| Row | Function | BASE | Tip | Why |
|---|---|---|---|---|
| F125 | st00 `Stg_step_sequences_ab` | FAKEMATCH(volatile) | **FUNCTIONAL** | the match needs `*(u32 *)&cursor += ...` on an `extern volatile u32`: undefined C (review P2 rule); no form that keeps the volatile access matches |
| F136 | st02 `Stg_step_sequences_ab` | FAKEMATCH(volatile) | **FUNCTIONAL** | as F125 (one family, identical asm) |
| F137 | st02 `Stg_step_sequences_cd` | FAKEMATCH(volatile) | **FUNCTIONAL** | as F125 over the c/d cursors |
| F126 | st00 `Stg_step_sprite_sequences` | FAKEMATCH(volatile, F1, D12) | FAKEMATCH(volatile, F1, D12) | body unchanged; returned to FUNCTIONAL in one commit and promoted afresh in the next, so the promoted body is the final one (`next_ticks` as `s32`) |
| F127 | st00 `Stg_step_sprite_sequences_alt` | FAKEMATCH(volatile, F1, D12) | FAKEMATCH(volatile, F1, D12) | as F126 |

The three FUNCTIONAL bodies are device-free: the plain globals (the cursors keep their `volatile` declaration, every access
through it), `s16 duration`, `u16 count`. That is the body the functests proved before m7-fablepass10, with that pass's local
names. The functests are kept unchanged but for the tier text of their header comments.

## The volatile cursor: forms measured (F125, 90 forms, about 40 minutes)

Measured as `tools/diff.py Stg_step_sequences_ab --unit st00/text_8010A9C8 -m --by-name` in MJS on off-branch scratch commits,
each form with `duration` as `s32` and as `s16` (the width changes nothing except where noted).

| Form of the backward jump's add | Lines off |
|---|---:|
| `*(u32 *)&cursor += duration * 4` (the refused plain view; control) | 0 |
| `*(volatile u32 *)&cursor += duration * 4`; the same with `<< 2`, `* sizeof(StgSeq)`, a `u32` cast, a `volatile s32` view, written `x = x + ...`, `(&cursor)[0] += ...`, the counter clear after it, a comma in place of the `;` | 4 |
| the volatile view with the offset formed first (`duration *= 4`, `duration <<= 2`, a `step` local, the `cursor` local), added with `+=` or as `step + x` | 18 (14 once, 22 once with `s16`) |
| the volatile view written `x = duration * 4 + x` (the shift first in the text), also with `<< 2`, a cast, as `x -= -duration * 4` | 21, 356 B |
| the plain global `cursor += duration * 4` and its spellings (`x = x + ...`, offset first, a `step` local) | 21 to 30, 356 B |
| a `volatile u32 *` local set to `&cursor` (in the block, ahead of it, with the offset first, with a value local) | 20 to 24, 352 to 356 B |
| the volatile view through a value local (`cursor = x; x = cursor + ...`) | 23 to 25, 356 B |
| the offset formed ahead of the `if` | 20 to 24, 348 to 356 B |
| the counter clear through its volatile view as well | 27 to 29, 364 B |

**Why 4 lines stay.** The original has the shift in the delay slot of the `duration <= 0` branch and a `nop` after the cursor
load. cc1 gives the address in `v0` and the load, add and store through it only for a compound assignment through a view. With
the volatile view the shift is placed after the cursor load (it fills the load's delay) and the delay-slot pass leaves it
there, so the branch keeps a `nop`; with the plain view the same shift moves into the branch's delay slot. Every form that
writes the shift ahead of the volatile read changes the registers or folds the address away. No per-function compiler setting
was tried: none is ruled for these functions.

**Reopen with:** a ruling that admits one named PS1/PC macro for this add (PS1 arm the plain-view add, PC arm the volatile
access), or a form that puts the shift ahead of the volatile load without a second register.

## Body history (review P2 lint)

`tools/fakematch.py --check --range` compared each body with the one promoted in m7-fablepass10, before formlint's `s16` to
`s32` widening. F126 and F127: commit `ace9b8270b` returns both to FUNCTIONAL with the body unchanged, commit `8051549cc4`
promotes that body unchanged. F125, F136 and F137 are FUNCTIONAL, so they carry no promotion history.

## Jobs

Grids: `261205-130601-275f20` (no figures: the harness read the stale-ELF note as the verdict; fixed), `261205-131128-c499d3`
(64 forms), `261205-131534-7e1058` (30 forms, 4 of them repeats). Commit checks are listed in the task report.

## Tip checks

The first tip (`b5170daecb`) failed `make hygiene`: the three FUNCTIONAL comments named the earlier tier by its marker word, which
`tools/fakematch.py --check` reads as a malformed marker. `2c2e724587` rewords them and corrects the measured device-free counts
(st00 40 lines, st02 46 lines each); `fb22cbb7e6` raises the pinned size of the accepted list in `tests/test_lint_accepted.py` to 33.
