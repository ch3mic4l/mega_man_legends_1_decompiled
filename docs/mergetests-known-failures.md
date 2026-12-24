# mergetests: known BASE failures

The merge gate's test selection (`tools/orch/mergetests.py --base-compare`, `make mergetests-range`; m7-mergebase1, user ruling
2026-12-14) passes a tip that adds no failure over BASE: it runs the same selection at BASE in the same MJS job on the same host and
requires the same failing pytest node id, ordered failure phases, qualified exception types and first nonblank message
lines after normalization of run-specific paths and volatile fields. Strict XPASS uses its reason. A missing or different
proof is UNPROVED and fails the comparison. Every failure both sides share prints `mergetests: KNOWN DATE MJS JOB BASE SHA ID`;
`tools/orch/mergetip.sh` appends the merge job's lines below after the merge (`--record-known`, one row per job and test) and commits
this file alone.

This list is information, never a skip list: nothing reads it to excuse a failure. A listed test that fails on the tip and not at BASE
is a new failure and fails the gate. A test that keeps showing up here is a test or host to fix, not a test to ignore.

| date | MJS job | BASE | test (pytest node id) |
| --- | --- | --- | --- |
