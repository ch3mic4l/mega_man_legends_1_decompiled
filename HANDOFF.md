# HANDOFF

_Last updated: 2026-09-24, end of the M0 (bootstrap) session._

## Done
- **Repo:** `docs/PLAN.md` (the approved plan), `docs/legal.md`, `README.md`, `CLAUDE.md`, `.gitignore`.
  Pre-commit and pre-push hooks run `tools/check_hygiene.py`; tested to reject a `.bin`, files under
  `asm/`, and PS-X EXE data.
- **Toolchain:** apt packages installed by the user. `.venv` uses pyenv 3.14.3 (user's choice) with
  pinned `requirements.txt`. Submodules: maspsx, asm-differ, decomp-permuter, mkpsxiso. `bin/` holds the
  old-gcc 0.17 compilers, objdiff 3.8.1, dumpsxiso/mkpsxiso. A smoke test of
  `cpp | cc1 2.7.2 | maspsx | as` produces a valid MIPS object.
- **Disc:** `disks/us/MEGAMAN_LEGENDS.chd` (read-only) → `disks/us/MML.{bin,cue}`. `make extract` passes
  every check: BIN SHA-1, track 1 = Redump, zero tail, `SLUS_006.03` and `ROCK_NEO.EXE` SHA-1s.
  247 disc files are in `extract/us/disc/` (205 DAT archives, 38 XA, 1 STR, 2 EXEs, SYSTEM.CNF).

## State
- M0 is complete. The exit criterion was verified from a fresh clone: `make setup tools extract`
  passes with only the disc image supplied. `master` has been pushed to `origin` (GitHub) at the
  user's request; future pushes still require the user to ask.
- Expected, harmless warning: dumpsxiso reports a 15,900-sector gap at the end of the disc
  (`ZNULL.DAT` padding plus pregap).

## Next 3 actions (M1 recon and M2 compiler pinning; `docs/PLAN.md` §1.4–1.5)
1. `tools/exeinfo.py` → `docs/exe-layout.md`: sections, gp, library range for LOGO and ROCK_NEO.
2. `tools/mmlarc.py unpack|pack|verify` until 205/205 archives round-trip byte-identically, then
   `tools/inventory.py` → `config/overlays.us.yaml` and `docs/memory-map.md`.
3. `tools/psyq_detect.py` (expect Psy-Q 4.0 everywhere); in parallel, M2's `tools/compiler_matrix.py`.

## Deferred from M0
- Add PCSX-Redux (Linux AppImage with OpenBIOS) to `tools/tools.lock`. It's needed for M1's
  stage-mapping trace and M5's boot tests. First find a stable download URL.
- Optional: JDK + Ghidra + ghidra_psx_ldr for browsing by hand.

## Questions for the user
- None blocking. During M1 you'll be asked to play about an hour in PCSX-Redux with a tracing script,
  to map stage files to areas.
