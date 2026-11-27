# m7-settingprobe1: compiler-setting probe of the six "setting" rows (WITHDRAWN)

Lane 3, 2026-11-19. **Withdrawn by the orchestrator (m7-settingprobe1wd).**

## What was attempted
Six FUNCTIONAL functions triaged `setting` (main `func_80018534`, `func_80027678`, `func_80028DE0`; st08 `func_80105F1C`;
st06 `func_8011C890`; st11 `func_80106E04`) were compiled in scratch under single compiler settings (`-G`, `-O`, single `-f`
flags, other cc1 versions, signed char, maspsx versions) and flag pairs, to see whether a setting change (gate D1) would match
any of them. The fix round (m7-settingprobe1fix) added a probe tool, `tools/settingprobe.py`; it has been reverted and is no
longer on the branch.

## Why it was withdrawn
- `/home/chris/MML1/.team/m7-settingprobe1-r1-review.md`: the probe matrix was not reproducible (harness deleted, counts did not
  reconcile), `func_80028DE0`'s best allowed body was not swept, and the collateral and address conclusions overreached.
- `/home/chris/MML1/.team/m7-settingprobe1fix-r1-review.md`: the tool put the probed flags before the unit's `cc1_flags`, so
  defaults such as `-fpeephole` overrode the `-fno-*` probes; the matrix did not apply the flags its labels name, and the
  per-variant address and collateral evidence was not reproducible.

**No figure in the history of this file is evidence.** The earlier versions (commits `0d1a98589` and `5dbdf32f2`) are kept in
git history only as a record of the attempt; do not cite their counts, line figures or collateral figures.

## State
No change to `config/compilers.yaml`, `configure.py` or any C file came from this study, and no D1 amendment is proposed. The six
`setting` rows stay FUNCTIONAL, with their earlier hard-log figures (e.g. `docs/hard/hard-m7-retry33b.md`, `docs/hard/hard-m7-retry28b.md`,
`docs/hard/hard-m7-retry34c.md` and the other hard logs that triaged them) as the standing record.
