# mergetests: known BASE failures

The merge gate's test selection (`tools/orch/mergetests.py --base-compare`, `make mergetests-range`; m7-mergebase1, user ruling
2026-12-14) passes a tip that adds no failure over BASE: it runs the same selection at BASE in the same MJS job on the same host and
compares the failing pytest node ids. Every failure both sides share prints `mergetests: KNOWN DATE MJS JOB BASE SHA ID`;
`tools/orch/mergetip.sh` appends the merge job's lines below after the merge (`--record-known`, one row per job and test) and commits
this file alone.

This list is information, never a skip list: nothing reads it to excuse a failure. A listed test that fails on the tip and not at BASE
is a new failure and fails the gate. A test that keeps showing up here is a test or host to fix, not a test to ignore.

| date | MJS job | BASE | test (pytest node id) |
| --- | --- | --- | --- |
| 2026-12-17 | 261216-195625-677814 | c2fe9f2bd72b | `tests/test_lint_baseline.py::test_a_second_st06_row_cannot_use_the_rename_revision` |
| 2026-12-17 | 261216-195625-677814 | c2fe9f2bd72b | `tests/test_lint_baseline.py::test_the_real_baseline_loads` |
| 2026-12-17 | 261216-201539-816c01 | d3a4efcf5e67 | `tests/test_lint_baseline.py::test_a_second_st06_row_cannot_use_the_rename_revision` |
| 2026-12-17 | 261216-201539-816c01 | d3a4efcf5e67 | `tests/test_lint_baseline.py::test_the_real_baseline_loads` |
| 2026-12-17 | 261216-203204-1c6f01 | 98969c2c3337 | `tests/test_lint_baseline.py::test_the_real_baseline_loads` |
| 2026-12-17 | 261216-203204-1c6f01 | 98969c2c3337 | `tests/test_lint_baseline.py::test_a_second_st06_row_cannot_use_the_rename_revision` |
