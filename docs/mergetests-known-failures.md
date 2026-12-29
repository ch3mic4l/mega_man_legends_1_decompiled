# mergetests: known BASE failures

The merge gate's test selection (`tools/orch/mergetests.py --base-compare`, `make mergetests-range`; m7-mergebase1, user ruling
2026-12-14) passes a tip that adds no failure over BASE: it runs the same selection at BASE in the same MJS job on the same host and
requires the same failing pytest node id, ordered failure phases, qualified exception types and first nonblank message
lines (last nonblank line for collection, so the import cause survives the wrapper) after normalization of run-specific paths and volatile fields. Strict XPASS uses its reason. A missing or different
proof is UNPROVED and fails the comparison. Every failure both sides share prints `mergetests: KNOWN DATE MJS JOB BASE SHA ID`;
`tools/orch/mergetip.sh` appends the merge job's lines below after the merge (`--record-known`, one row per job and test) and commits
this file alone.

Comparison runs request full pytest assertion values before limiting the displayed traceback.
The hook replaces the longest known path at each position (checkout, HOME, launcher scratch,
pytest basetemp, current tmp_path), including after flags and escaped newlines. A letter, digit,
underscore, hyphen or dot followed by a letter continues a name. Directory names of the form
`tmp` plus eight tempfile characters directly below scratch are volatile when followed by
a slash. Descendants remain significant. The pytest process ID and labelled pid numbers,
object addresses, elapsed times, clocks, ephemeral loopback ports and linker intermediates
also vary between runs.

Known limits: a child can truncate its own output or use custom temporary prefixes.
Unrecognized differences stay UNPROVED for manual review. Messages identical on the
compared line can differ elsewhere, and a literal shaped like a volatile field can collide.

This list is information, never a skip list: nothing reads it to excuse a failure. A listed test that fails on the tip and not at BASE
is a new failure and fails the gate. A test that keeps showing up here is a test or host to fix, not a test to ignore.

| date | MJS job | BASE | test (pytest node id) |
| --- | --- | --- | --- |
| 2026-12-29 | 261229-001833-e57c2d | a08a0d805781 | `tests/test_tool_symbols.py::test_no_uncovered_symbol_lookup_in_tools` |
| 2026-12-29 | 261229-021807-b18636 | 0694f65b0de8 | `tests/test_tool_symbols.py::test_no_uncovered_symbol_lookup_in_tools` |
