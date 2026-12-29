#!/usr/bin/env python3
"""Runs `build/pc/pc_game` and says where it stopped (`make pc-game`; docs/pc-port/closure.md, "Closure", "How to read a stop line").

    .venv/bin/python tools/pc/game_run.py [--program build/pc/pc_game] [--cue FILE | --chd FILE] [--timeout 20]
                                          [--log build/pc/pc_game.log] [--frames 600] [--dump N [N ...]]
                                          [--dump-frame N FILE]... [--press MOMENT BUTTON[,HOLD]]... [--press-file FILE]... [--trace-state] [-- ARG ...]

The program is given the disc: `--cue FILE` or `--chd FILE` (default `disks/us/MML.cue`, else `disks/us/MEGAMAN_LEGENDS.chd`)
and `--exe-sha1` from `config/disc.us.yaml` (ROCK_NEO.EXE), unless ARG ... already has `--cue` or `--chd` (then that one is used,
with the SHA-1 still passed) or no
image exists: that is a skipped run, `pc-game: skipped: ...`, exit 2. The program loads ROCK_NEO.EXE from it (docs/pc-port/pc-game-start-up.md,
"pc_game start-up"). Its own exit status 2 (`pc_game: setup error: ...` on stderr: another EXE than the SHA-1, a malformed EXE, an
unusable `--ramhash` path) is this script's exit 2 too: the run did not happen.

While most of main is asm, the game program ends in the first stub the closure generated: `pc_missing_func: <name> (...)` for a game function
that is not C yet, `pc_missing_lib: <name> (...)` for a Psy-Q library call without an HLE, then an abort (SIGABRT). That is the expected
way for a run to end today and the progress meter of the decomp lane. The program runs in a process group of its own with the core dump
off (the distribution's crash handler takes a second per abort). Timeouts below 60 s measure time without a new pass, with a
wall limit of five times that interval. Longer timeouts remain wall limits. Output (both streams) goes to the log
(under build/), and `tools/pc/closure.py --report --log FILE` reads it.

The program also gets `--frames N` (default 600, `--frames 0` for none; not added when ARG ... has its own): the game's frame loop ends the run
by itself, exit 0 and a `pc_game: frames N reached` line, after N passes (docs/pc-port.md, "Idle hook"). A stop at a `pc_missing_*` stub
before that is the same stop as ever. **With a dump asked for (`--dump`, `--dump-frame`, or `--dump-at` in ARG ...) and no `--frames` of
its own, the default bound does not apply**: a pass is not a vblank (a wait already satisfied spends none, a wait can spend three), so no
bound derived from the vblank number is safe, and a fixed 600 could never reach `--dump 8700`. The program then gets `--frames 0
--exit-after-dumps`: it runs until the last dump is written (`pc_game: dumps done`, exit 0), a stop at a `pc_missing_*` stub, or the
timeout (`--timeout`, default 20 s, raise it for a late vblank). An own `--frames N` (or `--exit-after-dumps`, `--window`, `--ramhash` in
ARG ...) is kept as given: a dump beyond that bound is the program's `the run ended at vblank M`, exit 1.

Pictures (docs/pc-port/video.md, "Video"): `--dump N [N ...]` writes the display area at each vblank N of the virtual clock as
`build/pc/frames/vblank<N>.png` (`make pc-game DUMP="300 600"`; an earlier PNG of that name is replaced by the run: the program writes a temporary
file and renames it over a plain single-link destination, and refuses, exit 2 with its own setup error, a symlink, a hard-linked file or
a directory there); `--dump-frame N FILE` is the program's own option, passed on (FILE under
build/). Both headless: the window (`pc_game --window`) is never opened by this script. A dump the run ended before is the program's exit
status 1 (`pc-game: FAIL (--dump-frame N: the run ended at vblank M)`); after a stop at a `pc_missing_*` stub the line
`pc-game: dumps: written ...; not reached ...` says which were taken. PNGs are game output and stay under build/.

Scripted input (docs/pc-port/clock-and-pad.md, "Clock and pad", "Scripted input"): `--press MOMENT BUTTON[+BUTTON...][,HOLD]` (repeatable) is the
program's own option, passed on: the button goes down at a game moment (`pass:P` or `cd:N+K`, never a vblank number) and up HOLD passes
of the frame loop later (default 6), through the pad core; `--trace-state` makes the program print a `pc_game: state ...` line whenever
`Game_stage` or the stage window's word changes (and `main state S step N` / `seq 0/0 playing V` lines, D9 S13). `make pc-game PRESS="cd:9+400 START" TRACE=1` finds the New Game menu this way. Both
are headless-only (`--press` is refused with `--window`). A run with presses and no `--frames` of its own gets the bound that reaches
its latest press (`press_bound`: `pass:P` -> P + hold + 600, a `cd:` moment -> 6000 passes; pictures asked for still mean no bound);
afterwards `pc-game: presses: all N went down` or which never did (a press the bound cut off is a FAIL, exit 1).
`--press-file FILE` (repeatable) is the program's own option for a long route: the press script of `tools/pc/pressscript.py` (one
`MOMENT BUTTON[+BUTTON...][,HOLD]` a line, `#` comments; up to 200,000 presses), each line parsed by the program's `--press` grammar. This script
reads the file too, for the frame bound (the latest press, as for `--press`) and the `presses:` line; `--press` and `--press-file` are numbered in
the order they were given (the program's `press K` lines), and a file named after `--` is read the same way. The file is read as given (a relative
path from this script's working directory) and must be readable (else exit 2).

Card generator (docs/pc-card-t9.md, "T9a"): `--save-at MOMENT INDEX --save-card NAME [--save-card-from CARD] [--save-stage N] [--save-entry N] [--save-pos X,Y,Z,ANG] [--save-car STAGE,AREA]` (`--save-at`, `--save-stage`, `--save-entry`, `--save-pos` and `--save-car` up to five times: several saves in one new card, T9i; `--save-entry` sets the title-controller entry D_800C1B61[0] the save holds, 0..127, as `--save-stage` sets the stage) are the program's own options, passed on
and nothing more (this wrapper makes no directory and checks no path for them): NAME is one plain file name, the new card in build/pc/cards/,
which the program opens relative to a directory descriptor it walks to from the repository root without following a link; a name with a `/`
(or `.`/`..`), a name that exists and any `--card1` option with it are refused (exit 2). With them the wrapper passes no default scratch card.

State harness (docs/pc-card-t9.md, "T9l"): `--state-at MOMENT STATE SUB` is the program's own option, passed on and nothing more: at the moment the
state and sub bytes of the game record are written (STATE, SUB 0..255) and, for STATE 6 (the card screens), the screen record is zeroed; the run goes on,
so a `--press` walks the screen.

SUPPORT request (docs/pc-card-t9.md, "T9q"): `--support-at MOMENT` is the program's own option, passed on and nothing more: at the moment the request byte
of the game record is set to 1 (what nine stage objects do), only while the game is in state 3 (in a stage); the game's own state-3 handler takes it to
state 5, the SUPPORT screen, and a `--press` walks it. In another state nothing is written and the run is a setup error, exit 2; a moment the frame bound
cut off is the program's exit 1 (`pc_game: --support-at MOMENT: the run ended at pass P`), this script's FAIL.

Memory cards (docs/pc-card.md, "Memory card", "T4: host side"): **an automated run never touches the user's card.** Unless ARG ... or an own
option names card 1 (`--card1`, `--no-card1`, `--card1-scratch`), the program gets `--card1 build/pc/cards/game_run.mcd --card1-scratch`
(`card_args`; the tools that start the program themselves do the same with their own file name): card 1 is played from memory, a blank
formatted card unless that file exists, nothing is created, locked or written, so every run starts from the same card and the file the
user's play creates under `${XDG_DATA_HOME:-$HOME/.local/share}/mml-port/cards/` is never read or written. `--card1 PATH`, `--card2 PATH`,
`--no-card1`, `--no-card2`, `--card1-scratch`, `--card2-scratch` are the program's own options, passed on (a `--card1 PATH` alone is a real,
persistent card: the program creates, locks and saves it).

Result, one line:
  `pc-game: stopped at <stop line>`          SIGABRT after exactly one pc_missing_* line and nothing but that stub's own
                                             `thread:`/`from:` lines: exit 0
  `pc-game: exited with status 0`            the program returned: exit 0 (a ` (pc_game: frames N reached)` follows when the frame bound ended it)
  `pc-game: setup error: ...`                the program's exit status 2 with its setup-error line: exit 2 (not a failure of the code)
  `pc-game: FAIL (...)`                      anything else: an abort with another message (`ps1: ...`, a runtime contract, also one after
                                             a stop line), a second stop line (a returning stub), another signal, another exit status,
                                             no stop line, or a hang past the timeout: exit 1
`MML_PC_MISSING` is forced to `abort` for the child. A timeout, and SIGINT/SIGTERM/SIGHUP to this script, stop the program's whole
process group (SIGTERM, SIGKILL 2 s later, 0.3 s after a signal; also when the leader exited) and end with 128+n.
Exit 2: setup error (no program, no disc image, an unusable log path, the program's own setup error). The log must be under build/ and not a symlink.
"""
import argparse
import math
import os
import re
import resource
import shlex
import signal
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import gpu_run  # noqa: E402
import pressscript  # noqa: E402
import smoke  # noqa: E402  (its group cleanup and signal guard)

DUMPS_DONE_RE = re.compile(r"^pc_game: dumps done$", re.M)
STOP_RE = re.compile(r"^pc_missing_(?:func|lib): ")
FRAMES_RE = re.compile(r"^pc_game: frames \d+ reached$", re.M)
FATAL_RE = re.compile(r"^(ps1: .*)$", re.M)
MISSED_DUMP_RE = re.compile(r"^pc_game: --dump-frame (\d+): the run ended at vblank (\d+)$", re.M)
MISSED_MOMENT_RE = re.compile(r"^pc_game: (--dump(?:-gpu)?-at|--support-at) (\S+): the run ended at pass (\d+)$", re.M)
DUMPED_RE = re.compile(r"^pc_game: dumped vblank (\d+) ", re.M)
DUMP_DIR = "build/pc/frames"
SETUP_RE = re.compile(r"^pc_game: setup error: .*$", re.M)
DISC_CONFIG = "config/disc.us.yaml"
DEFAULT_CUE = "disks/us/MML.cue"
DEFAULT_CHD = "disks/us/MEGAMAN_LEGENDS.chd"
EXE_NAME = "ROCK_NEO.EXE"
DEFAULT_FRAMES = 600
DEFAULT_PRESS_HOLD = 6              # passes, pc_game --press's default hold (src/pc/runtime/pad_script.h)
# The frame bound of a scripted run with no bound of its own. A `pass:P` press is reached at pass P, so the bound is P + its hold +
# DEFAULT_FRAMES. A `cd:N+K` press is reached at a pass nobody knows before the run (it follows the N-th CD request), so such a run gets
# one bound that covers the menu path: the New Game menu is up at pass 3820 (`cd:9+401`) and the CROSS that starts the first stage at
# pass 4119, both with room.
PRESS_CD_FRAMES = 6000
# what an aborting stub prints after its stop line (src/pc/runtime/missing.c, `where`): the thread and the frames, indented
CONTINUATION = ("  thread:", "  from:")


class SetupError(Exception):
    """The run cannot be made (exit 2)."""


def exe_sha1(root=ROOT):
    """ROCK_NEO.EXE's SHA-1 from config/disc.us.yaml (the file the other disc checks read)."""
    import yaml     # here only: release_check starts win/release_replay.py with the system's Python, which need not have it
    try:
        doc = yaml.safe_load((Path(root) / DISC_CONFIG).read_text())
        sha = str(doc["files"][EXE_NAME]).lower()
    except (OSError, KeyError, TypeError, yaml.YAMLError) as e:
        raise SetupError(f"{DISC_CONFIG}: no SHA-1 for {EXE_NAME} ({e})") from e
    if len(sha) != 40 or any(c not in "0123456789abcdef" for c in sha):
        raise SetupError(f"{DISC_CONFIG}: the SHA-1 of {EXE_NAME} is not 40 hex digits")
    return sha


def disc_args(cue, extra, root=ROOT, chd=None):
    """Select an explicit CUE/CHD, or the default CUE then CHD; preserve a disc option in `extra`.
    A missing image is a SetupError saying the run is skipped."""
    sha = exe_sha1(root)
    if "--cue" in extra or "--chd" in extra:
        return ["--exe-sha1", sha] if "--exe-sha1" not in extra else []
    option = "--cue"
    if chd is not None:
        cue, option = chd, "--chd"
    elif cue is None:
        cue = DEFAULT_CUE
        if not (Path(root) / cue).exists():
            cue, option = DEFAULT_CHD, "--chd"
    path = Path(cue) if Path(cue).is_absolute() else Path(root) / cue
    if not path.is_file():
        raise SetupError(f"skipped: the disc image {cue} does not exist (`make extract` writes it)")
    return [option, str(path), *(["--exe-sha1", sha] if "--exe-sha1" not in extra else [])]


CARD_DIR = "build/pc/cards"
CARD_OPTIONS = ("--card1", "--no-card1", "--card1-scratch")


def card_args(extra, name, root=ROOT):
    """[--card1 <root>/build/pc/cards/<name>.mcd --card1-scratch] for an automated run: card 1 from memory (the file only if it exists, never
    created or written), so the run does not depend on an earlier one and never touches the user's card. [] when `extra` already names card 1."""
    if any(o in extra for o in CARD_OPTIONS):
        return []
    return ["--card1", str(Path(root) / CARD_DIR / f"{name}.mcd"), "--card1-scratch"]


def card20_name(path):
    """The file 2.0 keeps a player's card in when it is given `--card1 PATH` (or --card2) without scratch: PATH with "-2.0" before its
    extension. PATH itself is only the import source and is never written. The rule is card20_path in src/pc/card/card20.h, refusals
    included (tests/test_release_check.py compares the two)."""
    s = str(path)
    first = s.rfind("/") + 1
    dot = s.rfind(".")
    stem = dot if dot > first else len(s)
    if not s or s.endswith("/") or s[:stem].endswith("-2.0") or s.endswith("-2.0"):
        raise ValueError(f"{s!r}: no card file name, or already a 2.0 card's")
    return s[:stem] + "-2.0" + s[stem:]


def frames_args(frames, extra):
    """[--frames N] for the program: none when `frames` is 0 or `extra` already has its own."""
    return [] if frames == 0 or "--frames" in extra else ["--frames", str(frames)]


def read_press_file(path):
    """[(moment, what)] of a press script file (pressscript.file_pairs); a file that cannot be read or is not a press script is a SetupError."""
    try:
        return pressscript.file_pairs(Path(path).read_text())
    except (OSError, UnicodeDecodeError, pressscript.ScriptError) as e:
        raise SetupError(f"--press-file {path}: {e}") from e


def press_list(pairs, extra):
    """[(moment, what)] of every scripted press in the order of the program's arguments, which is the order its press numbers (K of the
    `press K ...` lines) follow: those given after `--` in `extra` (the program's own spelling, `--press` and `--press-file`) come first
    (`main` puts `a.args` before its own presses), then `pairs`, this script's own presses in the order they were given (a `--press-file`
    already expanded). A trailing `--press` with fewer than two words after it is left to the program to refuse."""
    out = []
    for i, a in enumerate(extra):
        if a == "--press" and i + 2 < len(extra):
            out.append((extra[i + 1], extra[i + 2]))
        elif a == "--press-file" and i + 1 < len(extra):
            out += read_press_file(extra[i + 1])
    out += [(m, w) for m, w in pairs]
    return out


def press_bound(presses):
    """The frame bound that reaches every press in `presses` ([(moment, what)]) and lets the game see its release, or None without presses:
    for `pass:P` P + hold + DEFAULT_FRAMES, for a `cd:N+K` moment PRESS_CD_FRAMES (its pass is unknown before the run); the largest."""
    bound = None
    for moment, what in presses:
        hold = what.partition(",")[2]
        hold = int(hold) if hold.isdigit() else DEFAULT_PRESS_HOLD
        pass_no = moment[5:] if moment.startswith("pass:") else ""
        need = int(pass_no) + hold + DEFAULT_FRAMES if pass_no.isdigit() else PRESS_CD_FRAMES
        bound = need if bound is None else max(bound, need)
    return bound


def resolve_frames(frames, dumps_asked, extra, presses=()):
    """(frames, [extra program args]) for the frame bound: an explicit `frames` is kept; with none, a run which asks for pictures
    (`dumps_asked`) has no bound and ends by itself after the last one (`--exit-after-dumps`), unless `extra` already holds an option that
    decides it (`--frames`, `--exit-after-dumps`, `--window`, `--ramhash`); else a scripted run (`presses`, see press_list) gets the bound
    that reaches its latest press (press_bound); else DEFAULT_FRAMES."""
    if frames is not None:
        return frames, []
    if dumps_asked and not any(o in extra for o in ("--frames", "--exit-after-dumps", "--window", "--ramhash")):
        return 0, ["--exit-after-dumps"]
    if presses:
        return press_bound(presses), []
    return DEFAULT_FRAMES, []


PRESS_LOST_SHOWN = 8                # how many presses that never went down the summary line names (a long route stopped early has many)
PRESS_LINE_RE = re.compile(r"^pc_game: press (\d+) \S+ \S+ down at pass=(\d+) ", re.M)


def press_summary(output, presses, frame_bound):
    """(line, failed) for the scripted `presses` ([(moment, what)]) after a run whose program output was `output`: `pc-game: presses: all N
    went down` or `pc-game: presses: K of N went down; never went down: <moment>...`. A press that never went down because the run ended
    at the frame bound (`frame_bound`: the output has `frames N reached`) is a failure (`failed`), the bound was too small; after a stop
    at a stub the line is only a note. None without presses."""
    if not presses:
        return None, False
    down = {int(k) for k, _ in PRESS_LINE_RE.findall(output)}
    lost = [f"{i}: {m} {w}" for i, (m, w) in enumerate(presses, 1) if i not in down]
    if not lost:
        return f"pc-game: presses: all {len(presses)} went down", False
    shown = lost[:PRESS_LOST_SHOWN]
    line = (f"pc-game: presses: {len(down)} of {len(presses)} went down; never went down: " + "; ".join(shown)
            + (f"; and {len(lost) - len(shown)} more" if len(lost) > len(shown) else ""))
    if frame_bound:
        return line + " (the frame bound ended the run first: raise --frames / FRAMES=)", True
    return line, False


FNCOV_DEFAULT = "build/pc/fncov/default.json"
CLOSURE_CMD = ".venv/bin/python tools/pc/closure.py"  # runnable from the clone root (the guide puts neither on PATH)


def output_line(log, root=None):
    """The closing `pc-game: output in LOG` line. The closure.py rung view is named only when its function-coverage JSON
    (FNCOV_DEFAULT, made by a PCSX-Redux run: tools/pc/redux_fncov.py --json) exists: a fresh clone has none, and
    closure.py --report fails without it. The named command runs from the clone root: CLOSURE_CMD, with the log path quoted."""
    root = ROOT if root is None else root
    rel = log.relative_to(root)
    if (root / FNCOV_DEFAULT).is_file():
        return f"pc-game: output in {rel}; `{CLOSURE_CMD} --report --log {shlex.quote(str(rel))}` for the rung view"
    return f"pc-game: output in {rel}"


def classify(returncode, output):
    """(ok, one-line message) for a finished run: `returncode` as subprocess reports it (negative: a signal), `output` its text.
    A stop is an abort whose output holds exactly one `pc_missing_*` line followed by nothing but that stub's own `thread:`/`from:` lines:
    a second stop line is the survey mode's (a stub that returned; this check forces the aborting mode), and any other text after it
    (`ps1: ...`, an assertion) means the abort was not the stub's."""
    lines = output.splitlines()
    stops = [i for i, l in enumerate(lines) if STOP_RE.match(l)]
    if returncode == -signal.SIGABRT and stops:
        if len(stops) > 1:
            return False, f"pc-game: FAIL (SIGABRT after {len(stops)} stop lines: a stub returned (survey mode?); last: {lines[stops[-1]]})"
        after = [l for l in lines[stops[0] + 1:] if l.strip() and not l.startswith(CONTINUATION)]
        if after:
            return False, f"pc-game: FAIL (SIGABRT, but not the stub's: after {lines[stops[0]].split(' (')[0]} came: {after[-1]})"
        return True, f"pc-game: stopped at {lines[stops[0]]}"
    if returncode == 0:
        frames = FRAMES_RE.findall(output)
        done = DUMPS_DONE_RE.findall(output)
        return True, "pc-game: exited with status 0" + (f" ({frames[-1]})" if frames else f" ({done[-1]})" if done else "")
    missed = MISSED_DUMP_RE.findall(output)
    if returncode == 1 and missed:
        return False, f"pc-game: FAIL (--dump-frame {missed[0][0]}: the run ended at vblank {missed[0][1]})"
    missed_at = MISSED_MOMENT_RE.findall(output)
    if returncode == 1 and missed_at:
        return False, f"pc-game: FAIL ({missed_at[0][0]} {missed_at[0][1]}: the run ended at pass {missed_at[0][2]})"
    if returncode == 2 and SETUP_RE.search(output):
        return False, "pc-game: setup error: " + SETUP_RE.findall(output)[-1][len("pc_game: setup error: "):]
    if returncode < 0:
        name = signal.Signals(-returncode).name if -returncode in signal.Signals._value2member_map_ else str(-returncode)
        fatal = FATAL_RE.findall(output)
        why = f"killed by {name}" + (f"; last message: {fatal[-1]}" if fatal else "; no stop line")
        return False, f"pc-game: FAIL ({why})"
    return False, f"pc-game: FAIL (exit status {returncode})"


def dump_args(vblanks):
    """[--dump-frame N build/pc/frames/vblank<N>.png ...] for `--dump N ...` (each N a count of at least 1; repeats once)."""
    out = []
    for n in dict.fromkeys(vblanks):
        if n < 1:
            raise SetupError("--dump takes vblank numbers of at least 1")
        out += ["--dump-frame", str(n), f"{DUMP_DIR}/vblank{n}.png"]
    return out


def dump_summary(output, extra):
    """`pc-game: dumps: written 300, 600; not reached 900` for the dumps `extra` asked for, from the program's `dumped vblank` lines, or None."""
    asked = [int(extra[i + 1]) for i, a in enumerate(extra) if a == "--dump-frame" and i + 1 < len(extra) and extra[i + 1].isdigit()]
    if not asked:
        return None
    done = {int(n) for n in DUMPED_RE.findall(output)}
    got, lost = [n for n in asked if n in done], [n for n in asked if n not in done]
    return "pc-game: dumps: written " + (", ".join(map(str, got)) or "none") + ("; not reached " + ", ".join(map(str, lost)) if lost else "")


SIGNAL_GRACE = 0.3      # seconds from a terminating signal to the SIGKILL of the program's group: a caller that supervises this script
                        # (tools/pc/san_test.py: SIGKILL of this script's group 0.75 s after its signal; ci_local.sh: 2 s) needs the program's
                        # group, which is in a session of its own, forcibly gone before that


def stop_group(pgid, grace, guard, sig=signal.SIGTERM, signal_grace=SIGNAL_GRACE, poll=0.05):
    """`sig` to every process of group `pgid`, SIGKILL what is left `grace` seconds later, but no later than `signal_grace` seconds after a
    terminating signal reached this script (`guard.signum`, seen at a poll, also in the middle of this wait: a signal during a timeout
    cleanup shortens the deadline of the cleanup already running). A program that ignores `sig` is killed at the deadline. Only this group."""
    def members():
        return smoke.permute_guard.group_members(pgid)
    if not members():
        return
    try:
        os.killpg(pgid, sig)
    except ProcessLookupError:
        return
    deadline = time.monotonic() + grace
    while members():
        now = time.monotonic()
        if guard.signum is not None:
            deadline = min(deadline, now + signal_grace)
            signal_grace = float("inf")          # set once, at the first poll that sees the signal
        if now >= deadline:
            break
        time.sleep(poll)
    if members():
        try:
            os.killpg(pgid, signal.SIGKILL)
        except ProcessLookupError:
            return
        end = time.monotonic() + 5
        while members() and time.monotonic() < end:
            time.sleep(poll)


PROGRESS = re.compile(rb"^pc_game: progress ([1-9][0-9]{0,9})\n", re.M)


def run(program, timeout, log, extra, grace=2.0, poll=0.05):
    """Runs the program; returns (ok, message). `MML_PC_MISSING` is forced to the aborting mode (this is a check: the survey mode is for
    `MML_PC_MISSING=log` by hand). The program leads a process group; on a timeout, on a normal exit and when SIGINT/SIGTERM/SIGHUP
    reaches this script, the whole group gets SIGTERM and what is left `grace` seconds later SIGKILL (`stop_group`; after a signal no
    later than SIGNAL_GRACE seconds, also when it arrives during a cleanup), whatever the leader did, and the leader is reaped; an
    interruption then raises `smoke.Terminated`."""
    def child():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    env = {**gpu_run.child_env(dict(os.environ), extra), "MML_PC_MISSING": "abort"}
    if not math.isfinite(timeout) or timeout <= 0:
        raise SetupError("timeout must be finite and positive")
    watch = timeout < 60
    if watch:
        env["MML_PC_PROGRESS"] = "1"
    last_pass = offset = 0
    fragment = b""
    failure = None
    looked = screen = None      # a card run: when and at what the hidden screen's processor time stood near the end (gpu_run.no_end)
    with open(log, "w+b") as out, smoke.terminate_guard() as guard:
        guard.check()
        proc = subprocess.Popen([str(program), *extra], stdout=out, stderr=subprocess.STDOUT, env=env, preexec_fn=child,
                                start_new_session=True)
        t0 = time.monotonic()
        advanced = t0
        code = None
        try:
            while True:
                guard.check()
                code = proc.poll()
                if code is not None:
                    break
                now = time.monotonic()
                if watch:
                    # Read complete lines without moving the child's shared file offset.
                    # Scan up to the size at poll time, even if a stuck child
                    # keeps printing. Don't lose a pass before a burst of noise.
                    end = os.fstat(out.fileno()).st_size
                    while offset < end:
                        guard.check()
                        chunk = os.pread(out.fileno(), min(65536, end - offset), offset)
                        if not chunk:
                            raise SetupError("game log shortened while reading progress")
                        offset += len(chunk)
                        data = fragment + chunk
                        for match in PROGRESS.finditer(data):
                            number = int(match[1])
                            if last_pass < number <= 0xffffffff:
                                last_pass, advanced = number, now
                        # Keep the start of a split line. A longer line cannot
                        # be a progress record (prefix plus ten decimal digits).
                        fragment = data[data.rfind(b"\n") + 1:][:32]
                    now = time.monotonic()
                if looked is not None and advanced > looked:
                    looked = None                # the program went on after the look: the next quiet time gets its own
                if looked is None and now - advanced >= timeout - min(gpu_run.SCREEN_LOOK, timeout / 2):
                    looked, screen = now, gpu_run.screen_time(extra)
                if now - advanced >= timeout:
                    why = gpu_run.no_end(screen, gpu_run.screen_time(extra), now - looked)
                    failure = (f"no {'pass advance' if last_pass else 'exit'} within {timeout:g} s: {why}"
                               + (f" at pass {last_pass}" if why == "hang" else f" (at pass {last_pass})"))
                    break
                if watch and now - t0 >= 5 * timeout:
                    failure = f"wall limit {5 * timeout:g} s at pass {last_pass}"
                    break
                time.sleep(min(poll, 0.02) if watch else poll)
        finally:
            stop_group(proc.pid, grace, guard)       # also after an exit: a descendant must not outlive the run
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                pass
        guard.check()
    if failure:
        return False, f"pc-game: FAIL ({failure})"
    text = Path(log).read_text(errors="replace")
    ok, message = classify(code, text)
    elsewhere = gpu_run.check_run(text, extra, str(log)) if ok else None     # a --gpu job: drawn and shown on the card?
    return (False, f"pc-game: FAIL ({elsewhere})") if elsewhere else (ok, message)


class OrderedPress(argparse.Action):
    """--press and --press-file: each keeps its own list (`dest`) and both append to `press_order` as (dest, value), the order the program
    numbers them in."""

    def __call__(self, parser, ns, values, option_string=None):
        setattr(ns, self.dest, [*(getattr(ns, self.dest) or []), values])
        ns.press_order = [*(getattr(ns, "press_order", None) or []), (self.dest, values)]


def own_presses(order):
    """(program arguments, [(moment, what)]) for this script's own --press / --press-file options in the order given; the pairs have each
    file expanded (read_press_file)."""
    words, pairs = [], []
    for dest, value in order:
        if dest == "press":
            words += ["--press", *value]
            pairs.append(tuple(value))
        else:
            words += ["--press-file", value]
            pairs += read_press_file(value)
    return words, pairs


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run pc_game and print where it stopped.")
    ap.add_argument("--program", default="build/pc/pc_game")
    disc = ap.add_mutually_exclusive_group()
    disc.add_argument("--cue", help="the disc image's CUE sheet (default disks/us/MML.cue, else MEGAMAN_LEGENDS.chd)")
    disc.add_argument("--chd", help="read this CHD directly")
    ap.add_argument("--timeout", type=float, default=20.0,
                    help="seconds without a new pass (default 20, wall cap 5x), or a wall limit if >= 60")
    ap.add_argument("--log", default="build/pc/pc_game.log", help="its output (must be under build/)")
    ap.add_argument("--frames", type=int, default=None,
                    help=f"end the run after this many passes of the game's frame loop (default {DEFAULT_FRAMES}; with a dump asked for and "
                         "no --frames: no bound, the run ends after the last dump; 0 = no bound)")
    ap.add_argument("--dump", type=int, nargs="+", default=[], metavar="N",
                    help=f"write the display area at vblank N as {DUMP_DIR}/vblank<N>.png (each N >= 1)")
    ap.add_argument("--dump-frame", nargs=2, action="append", default=[], metavar=("N", "FILE"),
                    help="the program's own --dump-frame N FILE (FILE under build/), repeatable")
    ap.add_argument("--press", nargs=2, action=OrderedPress, default=[], metavar=("MOMENT", "BUTTON[,HOLD]"),
                    help="the program's own --press MOMENT BUTTON[+BUTTON...][,HOLD] (scripted pad input at a game moment), repeatable")
    ap.add_argument("--press-file", action=OrderedPress, default=[], metavar="FILE",
                    help="the program's own --press-file FILE: a press script (tools/pc/pressscript.py: one `MOMENT BUTTON[+BUTTON...][,HOLD]` a "
                         "line, `#` comments), repeatable; numbered with --press in the order given")
    ap.add_argument("--trace-state", action="store_true",
                    help="the program's own --trace-state (a line at every change of Game_stage / window word, main state/step, seq 0/0 playing)")
    ap.add_argument("--card1", metavar="PATH", help="the program's own --card1 PATH: card 1 is that file, a real card that is created and saved "
                    "(default: build/pc/cards/game_run.mcd from memory, --card1-scratch)")
    ap.add_argument("--card2", metavar="PATH", help="the program's own --card2 PATH (card 2 is empty without it)")
    ap.add_argument("--no-card1", action="store_true", help="the program's own --no-card1")
    ap.add_argument("--no-card2", action="store_true", help="the program's own --no-card2")
    ap.add_argument("--card1-scratch", action="store_true", help="the program's own --card1-scratch (the default for an automated run)")
    ap.add_argument("--card2-scratch", action="store_true", help="the program's own --card2-scratch")
    ap.add_argument("--save-at", nargs=2, metavar=("MOMENT", "INDEX"), action="append",
                    help="the program's own --save-at MOMENT INDEX (the card generator, docs/pc-card-t9.md \"T9a\"): needs --save-card NAME; "
                    "up to five times, one save file each (\"T9i\")")
    ap.add_argument("--save-card", metavar="NAME",
                    help="the program's own --save-card NAME: the new card file, one plain name, made in build/pc/cards/ (an existing one is refused)")
    ap.add_argument("--save-card-from", metavar="CARD",
                    help="the program's own --save-card-from CARD (with --save-card): the new card starts as a copy of CARD, which is only read")
    ap.add_argument("--save-stage", metavar="N", action="append",
                    help="the program's own --save-stage N (with --save-at): once for every save, or once per --save-at")
    ap.add_argument("--save-entry", metavar="N", action="append",
                    help="the program's own --save-entry N (with --save-at): the entry D_800C1B61[0] the save holds, once for every save, or once per --save-at")
    ap.add_argument("--save-pos", metavar="X,Y,Z,ANG", action="append",
                    help="the program's own --save-pos X,Y,Z,ANG (with --save-at): the player's position and angle the save holds (where Continue puts the player; "
                    "tools/pc/stage_spawns.py args N), once for every save, or once per --save-at")
    ap.add_argument("--save-car", metavar="STAGE,AREA", action="append",
                    help="the program's own --save-car STAGE,AREA (with --save-at): where the support car is parked in the save (Game_work +0x78..+0x7A; "
                    "docs/pc-playthrough.md, milestone 16), once for every save, or once per --save-at")
    ap.add_argument("--state-at", nargs=3, metavar=("MOMENT", "STATE", "SUB"),
                    help="the program's own --state-at MOMENT STATE SUB (docs/pc-card-t9.md \"T9l\"): writes the game record's state and sub bytes at a moment "
                    "(and zeroes the card screens' record for STATE 6); the run goes on")
    ap.add_argument("--support-at", metavar="MOMENT",
                    help="the program's own --support-at MOMENT (docs/pc-card-t9.md \"T9q\"): sets the game record's request byte to 1 at a moment, in state 3 only "
                    "(else a setup error, exit 2); the game takes it to the SUPPORT screen")
    ap.add_argument("args", nargs="*", help="arguments for the program (after --)")
    a = ap.parse_args(argv)
    program, log = (ROOT / a.program), (ROOT / a.log).resolve()
    if not program.is_file():
        print(f"pc-game: error: {a.program} not found: run `make pc-game` (or `make pc`)", file=sys.stderr)
        return 2
    build = (ROOT / "build").resolve()
    if build not in log.parents or (ROOT / a.log).is_symlink():
        print(f"pc-game: error: the log must be a file under build/ and not a symlink: {a.log}", file=sys.stderr)
        return 2
    log.parent.mkdir(parents=True, exist_ok=True)
    try:
        if a.frames is not None and a.frames < 0:
            raise SetupError("--frames must be 0 or more")
        dumps = [*dump_args(a.dump), *[w for pair in a.dump_frame for w in ("--dump-frame", *pair)]]
        asked = bool(dumps) or any(o in a.args for o in ("--dump-at", "--dump-gpu-at", "--dump-frame"))
        press_words, press_pairs = own_presses(getattr(a, "press_order", None) or [])
        scripted = press_list(press_pairs, a.args)
        frames, more = resolve_frames(a.frames, asked, a.args, scripted)
        presses = press_words + (["--trace-state"] if a.trace_state else [])
        cards = [*(["--card1", a.card1] if a.card1 else []), *(["--card2", a.card2] if a.card2 else []),
                 *(["--no-card1"] if a.no_card1 else []), *(["--no-card2"] if a.no_card2 else []),
                 *(["--card1-scratch"] if a.card1_scratch else []), *(["--card2-scratch"] if a.card2_scratch else [])]
        saves = [*[w for pair in (a.save_at or []) for w in ("--save-at", *pair)], *(["--save-card", a.save_card] if a.save_card is not None else []),
                 *(["--save-card-from", a.save_card_from] if a.save_card_from is not None else []),
                 *[w for n in (a.save_stage or []) for w in ("--save-stage", n)],
                 *[w for n in (a.save_entry or []) for w in ("--save-entry", n)],
                 *[w for n in (a.save_pos or []) for w in ("--save-pos", n)],
                 *[w for n in (a.save_car or []) for w in ("--save-car", n)]]
        presses += ["--state-at", *a.state_at] if a.state_at else []
        presses += ["--support-at", a.support_at] if a.support_at else []
        disc_options = disc_args(a.cue, a.args) if a.chd is None else disc_args(None, a.args, chd=a.chd)
        extra = [*a.args, *dumps, *presses, *saves, *more, *disc_options, *cards, *([] if saves or any(o in a.args for o in ("--save-at", "--save-card")) else card_args([*a.args, *cards], "game_run")),
                 *frames_args(frames, a.args)]
        if a.dump:
            (ROOT / DUMP_DIR).mkdir(parents=True, exist_ok=True)
        ok, msg = run(program, a.timeout, log, extra)
    except SetupError as e:
        print(f"pc-game: {e}" if str(e).startswith("skipped") else f"pc-game: error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"pc-game: interrupted by {signal.Signals(e.signum).name}: the program's process group was stopped", file=sys.stderr)
        return 128 + e.signum
    print(msg)
    setup_failed = msg.startswith("pc-game: setup error:")
    text = "" if setup_failed else log.read_text(errors="replace")
    summary = None if setup_failed else dump_summary(text, extra)
    if summary:
        print(summary)
    press_line, press_failed = (None, False) if setup_failed else press_summary(text, scripted, FRAMES_RE.search(text) is not None)
    if press_line:
        print(press_line)
    print(output_line(log))
    if setup_failed:
        return 2
    return 0 if ok and not press_failed else 1


if __name__ == "__main__":
    sys.exit(main())
