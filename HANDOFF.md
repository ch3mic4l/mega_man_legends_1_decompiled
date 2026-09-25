# Handoff

Written: 2026-09-24 22:40 by Claude Code

## Goal
Matching decompilation of Mega Man Legends (US, SLUS-00603), later a native PC port (`docs/PLAN.md`).
Current milestone is **M1 recon**. It is done when all 205 DAT archives round-trip, the 44 overlay
units are inventoried and deduplicated, at least 95% of library code is named, and libgs/libpress
usage is known.

## Status
- **Done and verified:**
  - M0 bootstrap. `make verify` passed at the start of this session.
  - `tools/wake.sh` (`567a014`): workers end every task with `tools/wake.sh "<msg>"`, which submits
    the message into the orchestrator's session through Herdr, so the orchestrator never polls worker
    panes. It was tested end to end (a self-test message arrived) plus its error paths, and it took
    two review rounds.
  - M1 recon #1 (`a3f4481`): `tools/exeinfo.py` → `docs/exe-layout.md`, with 16 synthetic tests
    passing and deterministic `--md` output, approved after four review rounds. Derived from the
    EXEs: ROCK_NEO load 0x80010000, entry 0x80068000, gp 0x80097864 (from crt0; header gp0 is 0),
    689 gp-relative accesses in game `.text`, and BSS-clear 0x80098158–0x800C5688. LOGO's crt0 sets
    gp = 0x80059B14, but its game code has 0 gp-relative accesses.
  - CLAUDE.md LOGO key fact reworded accordingly (`dcea49a`, reviewed).
- **In progress (in the mml-coder pane, not yet reported):** M1 recon #3, which covers:
  - `tools/mmlarc.py unpack|pack|verify`, `docs/formats/archive.md`, and synthetic pytest fixtures
    for the archives in `extract/us/disc/CDDATA/DAT/`;
  - headers regenerated from manifest fields, with unexplained bytes kept as counted "residue".

  The exit criterion is 205/205 byte-identical round-trips. The coder will `tools/wake.sh` "done:" or
  "blocked:" (it was told to stop and ask after a couple of hours rather than guess). None of its
  output has been reviewed yet.
- **Not started:** M1 #2 `psyq_detect.py`/`psyq_sigs.py`, #4 `inventory.py`, #5 `dupes.py`,
  #6 `boot-flow.md` and the PCSX-Redux stage trace; M2 `compiler_matrix.py`.

## Working tree
Branch: master
Commit: dcea49a (the handoff itself will be committed on top of it)
Uncommitted changes: HANDOFF.md (this file), plus whatever mml-coder has written for mmlarc
Stashes: none

## Decisions
- LOGO gp wording: "crt0 sets gp = 0x80059B14, but LOGO's game code makes no gp-relative accesses
  (suggests `-G0`)". "Suggests" because M2 is where compiler flags get pinned.
- Do mmlarc before psyq_detect: it needs no new download and is on the path to the overlay inventory.
- exeinfo's headline gp count scans only game `.text` [load address, entry): game objects link
  before crt0, so that range is principled. Accesses in the heuristic library range are reported
  separately as provisional.
- `MML_ORCHESTRATOR` (pane id) is the primary wake target, because the `mml-orchestrator` agent name
  is cleared on `/clear` even though `team.sh` sets it.

## Dead ends
- The library/data boundary heuristic in exeinfo (invalid-instruction density) can't be made
  accurate. Averaging windows placed the end too early (0x8007F000); requiring every window placed it
  too late (0x80082C00, expected 0x800806C4) and let misread data leak into the gp scan. Don't tune it
  further; signature matching in `psyq_detect.py` settles it.

## Next steps
1. When mml-coder wakes you about mmlarc, read its report (`herdr agent read mml-coder`), send the
   diff to mml-reviewer, loop on findings, and commit as `[tools]` on APPROVE.
2. `tools/inventory.py` → `config/overlays.us.yaml` + `docs/memory-map.md` (PLAN §1.4 item 4),
   built on mmlarc: 44 unique code units, deduplicated.
3. `tools/psyq_detect.py` + `psyq_sigs.py` (PLAN §1.4 item 2): pin the lab313ru signature data in
   `tools/tools.lock`, then settle the library `.text` range. M2's `compiler_matrix.py` can run in
   parallel.

## Open questions
- None blocking. Later in M1 the user will be asked to play for about an hour in PCSX-Redux with a
  tracing script (stage files → areas). PCSX-Redux still needs a stable download URL for
  `tools/tools.lock`.

## Environment notes
- `/clear` or a new session reruns `tools/team.sh`, which **closes and recreates** the coder and
  reviewer panes, losing work in flight. Wait for the coder's wake-up first, or start with
  `MML_TEAM=0`.
- `master` is 4 commits ahead of `origin`; push only when the user asks.
- A handoff skill exists at `~/.claude/skills/handoff` but is user-invoked only
  (`disable-model-invocation`), so it isn't in the model's skill list.
