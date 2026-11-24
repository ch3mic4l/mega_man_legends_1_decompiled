# m7-sweep84 (decomp lane, r1): hard log

Range base: the merge of master at the start of the task (`ecd9db49`, `make check` green).

## The walk

`tools/pc/walk_farm.py` is **not on master** (checked at the start of the task: no `tools/pc/walk_farm.py`), so item 2 (the 30-stage farm walk and the open stops it ranks) was not done.

## Converted

- **`st1a:func_8011FFAC`** (604 B): FUNCTIONAL with a functest, `src/pc/functest/st1a_func_8011FFAC.c`. The plain form stays 13 differing lines short (`docs/hard-m7-sweep83.md`: cc1 computes
  the two address arguments of `func_80030150` before the join of the state update, the original after it). The test needed a hook for `Contact_probe_actor` first (`ft_hook_Contact_probe_actor`,
  `FUNCTEST_FIXED_WRAPS`); the other four callees reuse the existing hooks (`FTG_30150`, `FTP_18D8`, `FTG_31618`, `ft_hook_func_800341BC`). The test: 5 literal rows worked out by hand
  (plain tick, timer end, state wrap with the trail effect and the frame effect, signed velocities with a NULL effect record and the f9C flag, the 0xFF state byte with the signed trail
  counter 0x80), 1500 random cases (3 placements, one not 8-aligned) against an asm model on the same start image (the call log with a record snapshot at every call, the whole of RAM and the
  scratchpad), and 32 model-only controls that must each differ from the asm model on at least three cases. Hand mutants of the production C killed: the state wrap `cur >= 6`, the x velocity
  without `f4C`, the frame effect's `f01` sign-extended. extentlint flagged `&arg0->f1C` as the 12-byte argument of `func_80030150`; the call now takes the `StgMove` `fix` and `pos` views.
