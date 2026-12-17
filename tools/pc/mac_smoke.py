#!/usr/bin/env python3
"""Headless macOS boot smoke with the user's own disc image (issue #13; `make mac-smoke`).

    .venv/bin/python tools/pc/mac_smoke.py [--disc PATH | --cue FILE | --chd FILE]
                                           [--program PATH] [--log FILE]
                                           [GAME_RUN OPTIONS ...] [-- PC_GAME OPTIONS ...]

This is a small preflight wrapper around `tools/pc/game_run.py` (the developer headless runner). It does not build
anything and never needs the PS1 matching build or game data in the repository: it requires the user's own NTSC-U
disc image (a CUE sheet for BIN/CUE, a bare `.bin` beside its `.cue`, or a `.chd`) and a built `build/pc/pc_game`
(`make mac`, docs/playing-macos.md). The image is only read by `pc_game`; all generated files stay under `build/`.

Disc selection:
  --disc PATH   .chd -> --chd PATH; .cue -> --cue PATH; .bin -> its sibling .cue (the CUE names the BIN)
  --cue FILE    a CUE sheet (BIN/CUE), as passed to game_run.py
  --chd FILE    a CHD image, as passed to game_run.py
  With none of these, $MML_DISC (or $DISC) is used; else the usual defaults `disks/us/MML.cue`, then
  `disks/us/MEGAMAN_LEGENDS.chd`. A missing image is a setup error (exit 2) naming the path and the options, never a
  skipped run.

Program/log:
  --program PATH  default $MML_PC_GAME, else build/pc/pc_game (relative to the repository root); missing is exit 2
                  with a reminder to run `make mac` first
  --log FILE      default build/pc/mac-smoke/pc_game.log; must resolve under build/ and not be a symlink (exit 2)

Every other option before `--` is passed unchanged to `tools/pc/game_run.py`: `--frames N`, `--timeout S`, `--press
MOMENT BUTTON[+BUTTON...][,HOLD]` (repeatable), `--press-file FILE` (repeatable, any press script of
`tools/pc/pressscript.py`, e.g. `config/pc_frame_newgame.press`), `--trace-state`, `--dump N ...`, `--card1 PATH`, etc.
Arguments after `--` are passed unchanged to `pc_game` (e.g. `-- --no-audio --cd-timing cpu`). The wrapper adds no
default press file: with no options game_run.py runs the plain headless default (600 passes, a scratch card). The
output is game_run.py's result line (`pc-game: stopped at pc_missing_func: ...`, `pc-game: exited with status 0
(pc_game: frames 600 reached)`, or `pc-game: FAIL (...)`), its log/summary lines, and its exit status: 0 a stop at a
closure stub or a normal return, 1 a failed run, 2 a setup error (missing disc/program, bad log or press file), 128+n
when the run was stopped by a signal. `pc_game` runs headless in its own process group with core dumps off and the
whole group stopped on timeout, exit or signal; on macOS the group lookup uses `ps` (tools/permute_guard.py).

Environment: `MML_DISC` (or `DISC`) and `MML_PC_GAME`; `make mac-smoke` wraps `DISC=PATH`, `PRESS=...`,
`PRESS_FILE=...`, `FRAMES=N`, `TIMEOUT=S`, `TRACE=1`, `DUMP="..."`, `LOG=FILE` and `MAC_SMOKE_ARGS='...'`.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_PROGRAM = "build/pc/pc_game"
DEFAULT_LOG = "build/pc/mac-smoke/pc_game.log"
DEFAULT_CUE = "disks/us/MML.cue"
DEFAULT_CHD = "disks/us/MEGAMAN_LEGENDS.chd"


class SetupError(Exception):
    """The run cannot be made (exit 2)."""


def _user_path(value, cwd):
    path = Path(str(value)).expanduser()
    return path if path.is_absolute() else Path(cwd) / path


def _cue_for_bin(path):
    """The CUE sheet beside a `.bin` image (same stem, case-insensitive `.cue`)."""
    direct = path.with_suffix(".cue")
    if direct.is_file():
        return direct
    try:
        matches = sorted(p for p in path.parent.iterdir() if p.name.lower() == path.stem.lower() + ".cue")
    except OSError:
        matches = []
    return matches[0] if matches else direct


def _disc_option(path, label="disc image"):
    """[--cue PATH] or [--chd PATH] for one explicit image path; SetupError when it is not a usable image."""
    path = Path(path)
    if not path.is_file():
        raise SetupError(f"no {label}: {path} (expected a CUE/BIN or CHD file)")
    suffix = path.suffix.lower()
    if suffix == ".chd":
        return ["--chd", str(path.resolve())]
    if suffix == ".cue":
        return ["--cue", str(path.resolve())]
    if suffix == ".bin":
        cue = _cue_for_bin(path)
        if not cue.is_file():
            raise SetupError(f"{path}: a BIN image needs its CUE sheet ({cue} does not exist); pass --cue FILE")
        return ["--cue", str(cue.resolve())]
    raise SetupError(f"{path}: not a CUE/BIN or CHD image (expected .cue, .bin with its .cue beside it, or .chd)")


def resolve_disc(disc=None, cue=None, chd=None, env=None, root=ROOT, cwd=None):
    """[--cue PATH] or [--chd PATH] for the user's image, or SetupError with a clear missing-image message.
    `disc` is a path of any accepted form; `cue`/`chd` name the form explicitly; env `MML_DISC`/`DISC` is used when
    none is given, then the repository defaults (CUE before CHD)."""
    env = os.environ if env is None else env
    cwd = Path.cwd() if cwd is None else Path(cwd)
    root = Path(root)
    chosen = [(name, value) for name, value in (("--disc", disc), ("--cue", cue), ("--chd", chd)) if value is not None]
    if len(chosen) > 1:
        raise SetupError("give only one of --disc, --cue or --chd")
    if chosen:
        name, value = chosen[0]
        if not str(value).strip():
            raise SetupError(f"{name}: an empty path is not a disc image")
        if name == "--disc":
            return _disc_option(_user_path(value, cwd))
        path = _user_path(value, cwd)
        if not path.is_file():
            raise SetupError(f"no disc image: {path} (from {name}); expected a CUE/BIN or CHD file")
        return [name, str(path.resolve())]

    for variable in ("MML_DISC", "DISC"):
        value = env.get(variable)
        if value is not None and str(value).strip():
            return _disc_option(_user_path(value, cwd), label=f"disc image (from {variable})")
    for rel in (DEFAULT_CUE, DEFAULT_CHD):
        path = root / rel
        if path.is_file():
            return _disc_option(path)
    raise SetupError(f"no disc image: neither {DEFAULT_CUE} nor {DEFAULT_CHD} exists; "
                     f"pass --disc PATH (CUE/BIN or CHD), set MML_DISC, or run `make mac-smoke DISC=PATH`")


def resolve_program(program=None, env=None, root=ROOT):
    """The built pc_game path, or SetupError naming how to build it."""
    env = os.environ if env is None else env
    root = Path(root)
    value = program
    source = "--program"
    if value is None:
        value = env.get("MML_PC_GAME") or env.get("PC_GAME")
        source = "MML_PC_GAME"
    if value is None:
        value = DEFAULT_PROGRAM
        source = "default"
    if not str(value).strip():
        raise SetupError("--program: an empty path is not a program")
    path = Path(str(value)).expanduser()
    if not path.is_absolute():
        path = root / path
    if not path.is_file():
        raise SetupError(f"built pc_game not found: {path} (from {source}); run `make mac` first "
                         f"(or pass --program PATH / set MML_PC_GAME)")
    return path.resolve()


def resolve_log(log=None, root=ROOT):
    """The run log path under build/, not a symlink; SetupError otherwise."""
    root = Path(root)
    value = DEFAULT_LOG if log is None else str(log)
    if not value.strip():
        raise SetupError("--log: an empty path is not a log file")
    raw = Path(value).expanduser()
    candidate = raw if raw.is_absolute() else root / raw
    resolved = candidate.resolve()
    build = (root / "build").resolve()
    if build not in resolved.parents or candidate.is_symlink():
        raise SetupError(f"the log must be a file under build/ and not a symlink: {value}")
    return resolved


def game_run_command(disc_args, program, log, extra, after, root=ROOT):
    """The game_run.py command line for the resolved inputs and pass-through options."""
    return [sys.executable, str(Path(root) / "tools/pc/game_run.py"),
            "--program", str(program), "--log", str(log), *disc_args, *extra, *after]


def _split_after(argv):
    """(args before `--`, ['--', *args after it]) preserving the game_run boundary to pc_game."""
    if "--" in argv:
        i = argv.index("--")
        return argv[:i], ["--", *argv[i + 1:]]
    return list(argv), []


def main(argv=None, root=None, env=None, cwd=None, run=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    root = ROOT if root is None else Path(root)
    env = os.environ if env is None else env
    cwd = Path.cwd() if cwd is None else Path(cwd)
    run = subprocess.run if run is None else run
    before, after = _split_after(argv)
    ap = argparse.ArgumentParser(prog="mac-smoke", description="Headless macOS boot smoke through game_run.py.")
    ap.add_argument("--disc", metavar="PATH", help="the user's disc image: CUE/BIN or CHD (default $MML_DISC/$DISC, else disks/us/MML.cue then MEGAMAN_LEGENDS.chd)")
    ap.add_argument("--cue", metavar="FILE", help="a CUE sheet for BIN/CUE input")
    ap.add_argument("--chd", metavar="FILE", help="a CHD image")
    ap.add_argument("--program", metavar="PATH", help=f"the built pc_game (default $MML_PC_GAME or {DEFAULT_PROGRAM})")
    ap.add_argument("--log", metavar="FILE", help=f"the run log under build/ (default {DEFAULT_LOG})")
    a, extra = ap.parse_known_args(before)
    try:
        disc_args = resolve_disc(a.disc, a.cue, a.chd, env=env, root=root, cwd=cwd)
        program = resolve_program(a.program, env=env, root=root)
        log = resolve_log(a.log, root=root)
        cmd = game_run_command(disc_args, program, log, extra, after, root=root)
    except SetupError as e:
        print(f"mac-smoke: error: {e}", file=sys.stderr)
        return 2
    proc = run(cmd, cwd=str(root), env=dict(env))
    code = getattr(proc, "returncode", proc)
    if code is None:
        return 1
    if code < 0:
        return 128 + (-code)
    return code


if __name__ == "__main__":
    sys.exit(main())
