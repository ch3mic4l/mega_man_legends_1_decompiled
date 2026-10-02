# Legal and hygiene rules

This project rebuilds Mega Man Legends' code from scratch as C. It must never contain or distribute the
game itself. These rules apply to every commit, human- or AI-written.

## Never in git
- Game bytes of any kind: disc images, extracted files, executables, overlays, textures, models, audio,
  video, RAM/VRAM dumps, emulator save states and memory cards.
- Generated assembly (`asm/`) or anything produced by splitting the game's binaries.
- Sony Psy-Q SDK files (headers, libraries, objects). Our `include/psyq/*.h` are written from public
  documentation (e.g. psx-spx) and observed usage.
- Leaked Capcom material of any kind. Names from the leftover source excerpts published by TCRF may be used
  for naming only (cite them in `docs/naming.md`); never paste them.
- Code, configs or scripts from `ChrisNonyminus/mml1`: it has no license. It may be used as a reference for
  facts (addresses, formats) only.
- `lab313ru/psx_psyq_signatures` (used by `tools/psyq_sigs.py`/`tools/psyq_detect.py`, docs/PLAN.md 1.4
  item 2): it has no license either (no `LICENSE`/`COPYING` file, no license text in its README, GitHub
  reports `license: null`). Same rule as `ChrisNonyminus/mml1`: kept only as a pinned download in `bin/`
  (sha256-verified via `tools/tools.lock`, gitignored, never committed), used for facts only -- the
  committed outputs (`config/symbols.us.*.psyq.txt`, `docs/psyq.md`) hold only names, addresses, sizes,
  counts and SDK version labels derived from it, never its signature byte data.

## How it is enforced
- `.gitignore` excludes `disks/ extract/ asm/ assets/ build/ expected/ bin/ .venv/` and game file types.
- `.githooks/pre-commit` and `.githooks/pre-push` run `tools/check_hygiene.py`, which rejects game-data
  paths and extensions, binaries, files over 512 KB, assembly outside `tools/`/`tests/`, PlayStation
  executable headers, and large numeric data dumps in C files. Enable the hooks with
  `git config core.hooksPath .githooks` (done by `make setup`).
- Never bypass the hooks with `--no-verify`. If a rule is wrong, fix the rule.

## Third-party tools
Tools are pinned git submodules (`tools/`) or downloads verified by sha256 (`tools/tools.lock` → `bin/`),
never copied into the repo.

No third-party PS1 SDK reimplementation (e.g. psyz, whose PC library compiles its own decompilation of Sony's Psy-Q
libraries) is used: not as a submodule, not partially, not as reference material to read (user decision, 2026-10-01). Our
platform layer (`src/pc/`) is written from public hardware documentation (psx-spx) and from behaviour observed by running
the game in PCSX-Redux as a black box. PCSX-Redux source is GPL and is neither copied nor read for implementation. SDL3
(zlib) is the only runtime dependency and is fetched pinned by sha256, never committed. Library code from the game binary
stays assembly and is never compiled into the PC build.

## Publishing
The repo is local-only for now. Before publishing anywhere, choose a project license (MIT recommended) and
run `tools/check_hygiene.py --all`.
