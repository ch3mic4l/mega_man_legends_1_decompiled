# m7-harden8: gaps left open

## The functest registry merge (`tools/orch/registrymerge.py`, dropped 2026-11-23)

**What it tried.** m7-harden8 r1 (after the four hand merges t299-t303 of 2026-11-23) added `tools/orch/registrymerge.py` for
`tools/orch/mergetip.sh`: a conflicted `src/pc/functest/functest.h` or `main.c` merged as both sides' added entries, a rename from
either side's `config/symbols.us.*.txt` applied to the other side's entries, entries either side removed dropped, and
`d16grab_restore` kept last in its list (it must run after every `d16grab.h` user). It read the registry line by line, with
entry-shaped lines found by pattern and comments by searching for their markers.

**Why it was dropped.** Four review rounds each found a placement case that merged silently and wrongly (the orchestrator's
decision, 2026-11-23 17:31: no further placement round):

| Round | Line | Case |
|---|---|---|
| harden8 r1 | ~111 | the restore-last scan stopped at the first non-entry line: a blank line between `d16grab_restore` and a later addition left that test after the restore |
| harden8 r1 | ~93 | whole-line union: one side added a trailing comment to an entry, the other removed the entry; the edited row survived as an addition |
| fix r1 | ~118 | two different edits of one BASE entry: the second side's edit was skipped, only one kept, no refusal |
| fix r1 | ~141 | the restore-last scan stopped at the first line of a multi-line block comment: an incoming test stayed after the restore |
| fix2 r1 | ~135 | the insertion anchor was an entry-shaped line inside a block comment (OURS commented out `alpha`, THEIRS added `beta` after it): `beta` landed inside the comment, so it was silently disabled |
| fix3 r1 | ~162 | comment detection per physical line: block-comment delimiters split by backslash-newline were not seen, so `beta` again landed inside the comment |

The lines are in the tool as each review saw it (`git show f8b1944b6b:tools/orch/registrymerge.py` and earlier). Each fix closed one
case of the same root problem: a line-based reader does not know what the C preprocessor and compiler will see.

**State now.** m7-harden8fix4 removed the tool, its tests and its `mergetip.sh` wiring. `functest.h`, `main.c` and `wraps.c` go
through `regmerge.py` as before m7-harden8; a wrong result fails mergetip's `make pc` and a refusal leaves the merge open, both a hand
resolve (`symunion_resolve.py` and by hand). The rest of m7-harden8 (reportlint, namepreflight, devicelint D5, the symmerge union,
`make mergetests-range`) stays.

**Safe design for a later pass.** Refuse unless a structural parse shows plain appends: run both sides and BASE through the C
preprocessor's line splicing and comment removal (or a real C parser such as pycparser on the preprocessed text), take the registry
list as the parsed initialiser (or declaration sequence), and merge only when each side's list is BASE's list with entries added
(and, optionally, renamed by the symbols map) and no other token changed; place the additions by list position, keep
`d16grab_restore` last by list position, then re-parse the result and check it equals BASE's list plus both sides' additions. Any
comment, `#if`, macro or edit inside the changed region means refuse. Test against the six cases above, each in both side orders.
