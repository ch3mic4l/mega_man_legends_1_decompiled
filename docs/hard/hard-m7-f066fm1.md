# m7-f066fm1: main `Effect_scale_start` towards FAKEMATCH (F066-Q1 (a))

BASE `0087049bc5` (the Step 0 merge of master into decomp). Coder: Claude Opus 5.5, 2026-12-06.

**Result: the macro is registered and used; the function stays FUNCTIONAL.** F066-Q1 (a) (user 2026-12-05 20:4x) admitted a
registered ps1-split macro for the eight-word matrix reset and `PS1_COPY_OVERLAP` for the two child-position copies. Both are
now in the body (`cdbf120960`): `PS1_SET_BYTES_MATRIX(rec + 0x18, ...)` (new, `include/ps1ops.h`, PC helper
`ps1_set_bytes_matrix_` in `include/psyq/libgte.h`) and the diagonal clears through the existing `PS1_SET_BYTES_HALF`. The
FUNCTIONAL body is still byte-identical in its guard.

Promotion stops on [P4], not on codegen. The function is a table handler on a `u8 *` record (`Effect_scale_phase_handlers[0]`),
and apart from the matrix reset its body reaches the record through about twenty more pointer casts over byte offsets:
the colour word at +0x40 (six arms), the spray arm's words at +0x18/+0x1C and halfword at +0x20, the velocity view at +0x44,
the scale at +0x3E, the position at +0x38/+0x3A passed to `Map_ground_height`, `Math_distance_3s16` and `func_8001A050`,
the two `SVECTOR` views inside `PS1_COPY_OVERLAP`, the `s8` view of +0xC, and the seven `(u8 *)&entry` mode arguments of
`func_8002F9C4`. [P4] allows none of them in a ps1-split body; the F066-Q1 ruling covered only the matrix reset and the copies.

Diagnostic (MJS `261206-092653-2d43dc`, at `cdbf120960`, the promotion applied in the job's clone only: guard dropped, marker
`FAKEMATCH(ps1-split, edited body)`): `make check` green, so the promoted body links byte-identical; `tools/devicelint.py --range
0087049bc5`: 54 findings, all D17 on `Effect_scale_start`; `tools/fakematch.py --check --range 0087049bc5`: 54 findings.

## F066FM-Q1 (for the user)

How should the remaining byte-offset casts be handled?
- (a) keep FUNCTIONAL (as now; byte-identical in its guard, functest kept). Recommended until the tag.
- (b) a scoped ruling admitting this function's existing byte-offset views as accepted ps1-split findings (like the overlay
  baseline rows `bl-fakematch-ovl.*-split-*`).
- (c) type the record: the parameter as `ScaleFadeRecord *` (the 0x48-byte layout its phase neighbour `Effect_scale_step_fade`
  already takes, a FAKEMATCH(ps1-split) table handler too). FP7FIX-Q1 calls a typed table-handler parameter [P5]
  `incompatible-call`, so this needs an exception like that neighbour's.
- (d) register more byte-pointer split macros (word store and copy at a byte pointer, typed pointer views for calls); several
  new macros, each needing its own ruling.

Ruled (a) by the user 2026-12-06 10:2x ("Go with your recommendations"): `Effect_scale_start` stays FUNCTIONAL; `PS1_SET_BYTES_MATRIX` stays for later use.
