# macOS playability and parity report

This is the macOS verification record for the first native port wave. Hardware/OS: Apple M1 Max (arm64),
macOS 27.2.1 (Darwin 27.2.0), Apple clang 21, CMake 4.4, Ninja 1.13. The build used the committed no-game-bytes
snapshot `config/ps1_metadata.us.json`; the user's own NTSC-U disc was verified by `tools/disc/verify.py` against
`config/disc.us.yaml` (BIN SHA-1 `83b32539…`, track-1 SHA-1 `904489e2…`). No disc or derived game data is in git.

## Build and automated tests

- `make mac` (configure_pc `--metadata` + Ninja): **PASS**. Built `build/pc/pc_game`, `build/pc/release/pc_game`,
  runtime/test programs, `libgame.a`/`libpcrt.a`/`libpcovl.a`, the Mach-O arena/symbol provider and the generated
  R4/closure tables. Closure summary: 1,147 main game functions all C (0 stubs), 44 overlays 8,844 functions all C
  (0 stubs), 1,288 R4 entries (+397 library names).
- `make mac-test`: **411 passed, 11 skipped** (skips are Linux/ELF-assembler fixtures and unavailable optional tools).
- `tools/check_hygiene.py --staged`: PASS for the snapshot/docs/tool changes (snapshot 1.79 MiB, JSON, no game bytes).

## Headless game runs

All runs used the user's disc CUE/BIN (track 1 + zero tail verified) and scratch card; logs stayed under `build/`.

| Check | Command shape | Result |
|---|---|---|
| Boot to title + New Game menu | `make mac-smoke PRESS_FILE=config/pc_frame_newgame.press TRACE=1` | **PASS** — exit 0, `frames 6000 reached`, presses 2/2 went down; title window `0x14` at pass 142; New Game/stage-0 window `0x13` at pass 4128 (area 0). |
| New Game to first ruin area 2 | `make mac-smoke PRESS_FILE=config/pc_play_area2.press TRACE=1` | **PASS** — exit 0, all 420 presses went down, `frames 4657 reached`; observed states stage 0 window `0x13`, areas 0 → 1 → 2, play/input transitions as expected. |
| Longer `pc_r5_bgm` route prefix | `make mac-smoke PRESS_FILE=config/pc_r5_bgm.press FRAMES=5000 TRACE=1` | Prefix **PASS** — title `0x14` → New Game stage-0 `0x13`, area 0 → area 1 with `play=1` at pass 4700/5000; later presses lie beyond the explicit frame bound (expected warning, not a game failure). |
| Audio/sound path | `pc_game --play --headless --frames 600 --audio-wav build/pc/mac-audio-test.wav --card1-scratch` | **PASS** — exit 0; 887,086 audio frames over 1,207 vblanks; WAV 3,548,344 bytes; 245 XA streams decoded; 0 dropped; no errors. |
| App bundle | `make mac-app` + `macos_app.py --check` | **PASS** — `build/pc/Mega Man Legends.app` (Info.plist, PkgInfo, AppIcon.icns), ad-hoc signed and verified. |
| Release package | `make dist-macos DIST_VERSION=0.1-mac-smoke` | **PASS** — `build/dist/mml-pc-0.1-mac-smoke-dirty-macos-arm64.zip` (3,505,444 bytes), Mach-O arm64 check, path check clean, Apple-aware `THIRD_PARTY_NOTICES.txt` (1,049 lines), ad-hoc signature verified. |

Known expected Linux-only/not-yet-run items on macOS:

- Full 373-milestone release replay on macOS (the scripted routes above are the first representative subset; the
  Linux matching build and Redux oracle remain the full parity reference).
- Linux-vs-macOS cross-host frame/RAM comparison (no Linux `pc_game` built in this pass).
- `pc_functest` (Linux-only by build design), `make pc-san`/`pc-san-test`, `make check`/matching build and Redux
  oracle tools: Linux x86-64/Docker only.
- Interactive human checks: a real macOS window/fullscreen session, physical controller, and audible CoreAudio
  device playback. The automated runs used SDL dummy/offscreen drivers and WAV capture.
- Developer ID signing/notarization for public distribution (ad-hoc signing only in this pass; no keys in repo).

No macOS-specific game-state deviations were observed in the runs above.

## Rebased validation (2026-12-16)

After rebasing the macOS port onto the latest `mml1-1.0` line (`d4cfa7da`) and resolving the `docs/commands` split, `Model_draw_billboard` hook, and test conflicts:

- Refreshed `config/ps1_metadata.us.json` data-symbol names and new data slots from the latest `config/symbols.us.*.txt` (no game bytes; validation passes).
- `make mac` (arm64, metadata snapshot): **PASS**.
- `make mac-test`: **455 passed, 16 skipped**.
- `make mac-universal`: **PASS**; `lipo -info` reports both `x86_64` and `arm64`; universal app ad-hoc signed and verified.
- `make mac-app` and `make dist-macos DIST_VERSION=0.1-rebased`: **PASS** (arm64 zip 3,564,332 bytes, allow-list/path/Mach-O/sign checks passed).
- `make mac-smoke DISC=<single-track US cue> PRESS_FILE=config/pc_frame_newgame.press FRAMES=6000 TRACE=1`: **PASS** (`frames 6000 reached`, presses 2/2 went down).

## Controller validation (2026-12-17)

Real USB controller check on macOS 27.2.1 (Apple M1 Max, arm64): **Logitech Dual Action** (`046d:c216`).

- SDL3 was built with Joystick/HIDAPI/IOKit plus Apple GameController/MFi. With a window open, the GameController/MFI connection arrives about 0.1 s after startup; SDL opens it as a gamepad with the standard mapping (hot-plug event path, no restart).
- `build/pc/pc_padinput --interactive --timeout 120` observed all 16 PS1 buttons on port 1 (`00 41 b2 b3`): D-pad/stick directions, cross/circle/square/triangle, L1/R1/L2/R2, Start/Select and L3/R3; idle returned to `FF FF` and the input layer reported the pad open after the connection event.
- The MAC_TEST virtual-gamepad tests remained green; the real controller uses the same SDL3/link path in `pc_game --window` and the launcher.
