# m7-relrehearse1: 1.0 release rehearsal (findings)

Line numbers are at REV. Rehearsal of `docs/release-audit-1.0.md` "Release procedure" steps 1-6 from one master revision,
REV `ca63dca0a1963b5d5d67fcff808e2178f7e226fd` (2026-12-02), in a scratch clone
(`~/.cache/mml-tmp/relrehearse1/clone`, tags `v1.0-linux` and `v1.0-windows` there only; nothing pushed,
uploaded or tagged in a shared repository). User ruling WP-Q1 (a) + WP-Q1b (2026-12-02): `make dist-linux` and
`make dist-windows` ran locally (nice, -j16); every Windows run went through MJS. Results are in the audit's
"Rehearsal (m7-relrehearse1)" subsection.

## Findings

| # | Step | What happened | Where | Smallest fix |
| --- | --- | --- | --- | --- |
| F1 | 4 (Linux proof) | `tools/pc/release_check.py --config <one entry>` stops with `setup error: config/release_charged.yaml: entry 'card-road-stage10' is not a manifest id, or repeats` (exit 2). Since m7-cdcharge5 the stage set-up charge is on by default, and the charged overlay must find each of its 66 ids in the given config. | `tools/pc/release_check.py:58-60` (`apply_charged`) | `apply_charged` applies only the ids present in a non-default `--config` (or an `--only ID` option); until then, step 4 says `--no-stage-setup-charge` (`boot-title` is not re-rooted by the overlay). |
| F2 | 4 (Linux proof) | With F1 bypassed, the unpacked release `pc_game` refuses the replay: `--jev-log: not under the repository's build/ directory` (exit 2). A release build's data root is the executable's folder (RP-Q2 (b)), and `release_check.py` writes its run folder under the checkout's `build/pc/release-check/`. Workaround used: the unpacked binary copied (same sha256) to the clone root, then PASS. | `src/pc/runtime/outpath.c:141`, `src/pc/game/pc_main.c:224` (`dev_root_init`), `tools/pc/release_check.py:411` | `release_check.py`: for a `--program` outside the checkout, put the run folder under `<program dir>/build/`; or step 4 names the copy-to-checkout-root workaround. |
| F3 | 5 (Windows asset) | The zip ships the developer `build/win/pc_game.exe` (37,270,853 B). `make dist-windows` only warns (`pc_game.exe embeds the build checkout path ...`); `tools/pc/dist.py --check-exe` on the unpacked exe is `REFUSED` (exit 1). Already planned: folded into m7-winproof1 (ship `build/win/release/pc_game.exe`, apply the refusal). | `tools/pc/dist.py:236` (`game_paths`), `:444` (warning) | m7-winproof1's fold (no new task). |
| F4 | 5 (Windows proof) | The procedure has no Windows proof step, and `tools/pc/win/run_remote.py` has no mode that expands the zip. The rehearsal used a scratch driver over `tools/pc/win/mjs_win.py` `step()` (Expand-Archive, the README headless command, a 300-frame `--ramhash`). | `docs/release-audit-1.0.md:132`; `tools/pc/win/run_remote.py:101` | A `run_remote.py --zip ZIP` mode, and a step "5b. Windows proof" naming it. |
| F5 | 5 (Windows asset, fresh clone) | `make dist-windows` needs MinGW at `bin/mingw-w64`; a fresh clone must first run `tools/pc/win/mingw_install.sh bin/mingw-w64` (documented in `docs/pc-windows.md:22`, not in the procedure). | `docs/release-audit-1.0.md:132` | Step 5 names the install command. |
| F6 | 3 (Linux asset) | Step 3 still says "Address the glibc and checkout-path findings above first"; both are resolved (user rulings 2026-12-01, m7-relpath1), the archive passed the path check, README-FIRST names glibc 2.43. | `docs/release-audit-1.0.md:130` | Drop the sentence or say "(resolved 2026-12-01)". |
| F7 | 6 (release notes) | The Windows section names the build target and task (`make dist-windows`, m7-winpack2) instead of the file a player downloads, `mml-pc-1.0-windows-x86_64.zip`. | `docs/release-notes-1.0.md:25` | Name the zip file, as the Linux bullet does. |
