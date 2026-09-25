# Handoff

Written: 2026-09-24 23:47 by Claude Code

## Goal
Matching decompilation of Mega Man Legends (US, SLUS-00603), later a native PC port (`docs/PLAN.md`).
Current milestone is **M1 recon**. It is done when all 205 DAT archives round-trip (**met**), the 44
overlay units are inventoried and deduplicated, at least 95% of library code is named, and
libgs/libpress usage is known.

## Status
- **Done and verified** (each reviewed by mml-reviewer before commit):
  - `tools/wake.sh` (`567a014`): workers end every task with `tools/wake.sh "<msg>"`, which types the
    message into the orchestrator's session through Herdr. It was tested end to end.
  - M1 #1 `tools/exeinfo.py` → `docs/exe-layout.md` (`a3f4481`), and the CLAUDE.md LOGO gp fact
    (`dcea49a`). ROCK_NEO gp 0x80097864 and BSS-clear 0x80098158–0x800C5688 are derived from crt0;
    there are 689 gp-relative accesses in game `.text`, and LOGO has 0.
  - M1 #3 `tools/mmlarc.py unpack|pack|verify` + `docs/formats/archive.md` (`ccbe42b`).
    `.venv/bin/python tools/mmlarc.py verify --all` gives **205/205** byte-identical round-trips;
    `pytest tests/` gives 67/67 (both run after the final change). The rules come from ROCK_NEO's chunk-type dispatch
    at 0x80010284:
    - types 4/9/10 take 1 sector;
    - type 1 takes declared−1 unless param is −1;
    - types 0/3/5/8 take the declared count;
    - a 0xFFFFFFFF sentinel ends each chain.

    Type-1 (image) headers carry a CLUT at +0x100, of length colors(+0x14) × palettes(+0x18) × 2,
    per the handler at 0x8001BD98. **0 bytes of unexplained residue.** As a structural check, all
    3,737 non-sentinel chunks start with a `..\` path.
- **In progress:** nothing. The coder and reviewer panes are idle.
- **Not started:** M1 #2 `psyq_detect.py`/`psyq_sigs.py`, #4 `inventory.py`, #5 `dupes.py`, #6
  `boot-flow.md` and the PCSX-Redux stage trace; M2 `compiler_matrix.py`.

## Working tree
Branch: master
Commit: ccbe42b (this handoff will be committed on top of it)
Uncommitted changes: none (except this file)
Stashes: none

## Decisions
- mmlarc: headers are regenerated from manifest fields, never raw-copied. Residue is allowed only for
  fields whose location is known, and it is counted. An opaque-tail fallback was rejected because it
  would have covered ~190/205 archives.
- When the data is ambiguous, derive the rule from the game's own code (disassembly stays in the
  scratchpad; docs cite addresses only). This is what cracked mmlarc.
- The LOGO gp wording says "suggests `-G0`"; M2 pins compiler flags.
- exeinfo's headline gp count scans only game `.text` [load, entry), not the heuristic library range.

## Dead ends
- Guessing archive strides from "plausible next header" resync gave false positives and
  non-constant corrections. Types 9/10 are 1-sector descriptors, not strides.
- exeinfo's library/data boundary heuristic can't be made accurate (it was either too early or too
  late). Leave it provisional; `psyq_detect.py` settles it.

## Next steps
1. Send M1 #4 to mml-coder: `tools/inventory.py` → `config/overlays.us.yaml` + `docs/memory-map.md`,
   built on `mmlarc.walk_archive`. It should find the 44 unique code units (31 stage / 12 SHL /
   1 SUPPORT) by SHA-1 dedup. Caveat: type-0 chunks include **data** (IDX/MDT/STG/HED/EBD at
   addresses such as 0x8015C000, inside the stage range). Tell code from data using the path
   (`PROGBIN`, `PLBIN`, …) and content, not just the address. Explain the 12 type-0 load addresses
   outside the known ranges (`docs/formats/archive.md`, "Relevance to the code-overlay inventory").
2. M1 #2 `tools/psyq_detect.py` + `psyq_sigs.py`: pin the lab313ru signature data in
   `tools/tools.lock`, then settle the library `.text` range (expected 0x80067FF8–0x800806C4).
3. Start `docs/boot-flow.md` (M1 #6) from what's already known: chunk dispatch 0x80010284, type-1
   handler 0x8001BD98, file table 0x80082CD0.

## Open questions
- None blocking. Later in M1 the user will play for about an hour in PCSX-Redux with a tracing script
  (stage files → areas). PCSX-Redux still needs a stable download URL for `tools/tools.lock`.

## Environment notes
- Team loop: give the coder the task → it ends with `tools/wake.sh "done:"/"blocked:"` → send the diff
  to the reviewer → it ends with `tools/wake.sh "review: …"` → commit on APPROVE. Wake messages
  sometimes arrive pasted by the user; treat them the same.
- `/clear` or a new session reruns `tools/team.sh`, which closes and recreates the worker panes (fine
  now; both are idle).
- `master` is 6 commits ahead of `origin`; push only when the user asks.
- `/handoff` is user-invoked only (`disable-model-invocation`); when asked, follow
  `~/.claude/skills/handoff/SKILL.md` by hand.
