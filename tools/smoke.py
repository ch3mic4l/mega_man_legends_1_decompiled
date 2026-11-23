#!/usr/bin/env python3
"""Boot smoke test: run a built disc image in PCSX-Redux (headless, interpreter) and check it boots.

    tools/smoke.py [--cue build/us/MML.cue] [--elf build/us/main.elf] [--timeout 240] [--screenshots DIR]
                   [--frames 450] [--log FILE] [--redux PATH]

`redux/boot_smoke.lua` drives the game LOGO -> TITLE -> MENU -> STAGE -> LIVE by predicates on RAM (see its header and
docs/emulator.md, "Boot smoke") and leaves one result line in a file; this wrapper

  - writes `smoke_syms.lua` (the addresses the script reads, from the ELF: `SMOKE_SYMBOLS`, one list to extend) next
    to the ELF, never into the repo,
  - starts Redux under `nice -n 10` in a process group of its own, with fresh memory cards and a scratch directory
    (the result file, the cards, the settings file Redux writes) that is deleted afterwards,
  - watches Redux's stdout for CPU-exception lines (`EXCEPTION_PATTERNS`, the exact strings of the Redux source) and
    gives up at the wall-clock timeout,
  - on every way out (also SIGINT/SIGTERM/SIGHUP sent to this wrapper) SIGINTs the group, waits `--grace` seconds and
    SIGKILLs what is left (the group only; no pkill), then deletes the scratch directory,
  - counts a PASS only if Redux also exited with status 0 by itself afterwards (the script ends with PCSX.quit(0)); a
    PASS followed by a hang until the timeout or a crash is a FAIL,
  - prints one summary line:
        smoke: PASS <cue> (title @f1234, menu @f1500, stage @f1560, live 450 frames, longest gap between game frames 14)
        smoke: FAIL <cue>: <state> pc=<symbol+off> ra=<symbol+off> frame=N (<reason>)
    where pc/ra are resolved against the ELF when they fall inside one of its functions or objects (a hex address
    otherwise: BIOS, an overlay, or a different build's ELF).
Exit status: 0 pass, 1 fail, 2 setup error (no Redux binary, no cue, no ELF, a missing symbol, a log or screenshot
destination that cannot be used), 128+N when the wrapper was stopped by signal N.
"""
import argparse
import collections
import contextlib
import os
import re
import shutil
import signal
import struct
import subprocess
import sys
import tempfile
import threading
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import permute_guard  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"

# The symbols boot_smoke.lua reads, by the name it uses in smoke_syms.lua (the one place to extend).
SMOKE_SYMBOLS = ("Frame_vsync_count", "Game_stage")
# Functions whose extent boot_smoke.lua needs, as {name in smoke_syms.lua: symbol in the ELF}; the generated chunk gets
# `<name>_lo` (the first address) and `<name>_hi` (the first address past the function's size).
SMOKE_RANGES = {"Main_loop": "Game_run_frame_loop"}

# Lines on Redux's stdout that mean the guest CPU went wrong (bin/pcsx-redux/src: core/r3000a.cc "First chance
# exception: ... from 0x...", core/psxinterpreter.cc "Encountered reserved opcode from ...", core/psxmem.cc "<N>-bit
# read from / write to unknown address: ..."), plus the host dying.
EXCEPTION_PATTERNS = (
    "First chance exception",
    "Encountered reserved opcode",
    "from unknown address",
    "to unknown address",
    "Segmentation",
    "terminate called",
    "Assertion",
)
EXCEPTION_RE = re.compile("|".join(re.escape(p) for p in EXCEPTION_PATTERNS))


class SetupError(Exception):
    """Something the run needs is missing: exit status 2."""


class Terminated(BaseException):
    """SIGINT, SIGTERM or SIGHUP reached the wrapper; raised (by `TerminationGuard.check`) after it has been told, at
    a point where the cleanup in the `finally` blocks above it runs."""

    def __init__(self, signum):
        super().__init__(signum)
        self.signum = signum


# --- smoke_syms.lua ---------------------------------------------------------------------------------------------------

def elf_symbols(elf):
    """[(name, address, size, kind)] of the ELF's FUNC/OBJECT/NOTYPE symbols, kind 'func' or 'data'."""
    from elftools.elf.elffile import ELFFile
    out = []
    with open(elf, "rb") as f:
        symtab = ELFFile(f).get_section_by_name(".symtab")
        if symtab is None:
            raise SetupError(f"{elf}: no symbol table")
        for s in symtab.iter_symbols():
            kind = s["st_info"]["type"]
            if kind in ("STT_FUNC", "STT_OBJECT", "STT_NOTYPE") and s.name:
                out.append((s.name, s["st_value"], s["st_size"], "func" if kind == "STT_FUNC" else "data"))
    return out


def smoke_syms(symbols, names=SMOKE_SYMBOLS):
    """{name: address} for `names` out of `elf_symbols`' result; a missing symbol is a SetupError."""
    by_name = {n: a for n, a, _, _ in symbols}
    missing = [n for n in names if n not in by_name]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    return {n: by_name[n] for n in names}


def smoke_ranges(symbols, ranges=SMOKE_RANGES):
    """{name_lo: start, name_hi: end} for `ranges` out of `elf_symbols`' result; a missing or unsized function is a
    SetupError."""
    by_name = {n: (a, sz) for n, a, sz, _ in symbols}
    out, bad = {}, []
    for name, sym in ranges.items():
        if sym not in by_name or not by_name[sym][1]:
            bad.append(sym)
            continue
        start, size = by_name[sym]
        out[name + "_lo"], out[name + "_hi"] = start, start + size
    if bad:
        raise SetupError("function(s) not in the ELF (or without a size): " + ", ".join(bad))
    return out


def syms_lua(syms):
    """The text of smoke_syms.lua: a Lua chunk returning {Name = 0x........, ...}."""
    lines = ["-- generated by tools/smoke.py from the build's ELF; do not edit", "return {"]
    lines += [f"    {n} = 0x{a:08X}," for n, a in sorted(syms.items())]
    lines.append("}")
    return "\n".join(lines) + "\n"


def write_syms(elf, out, names=SMOKE_SYMBOLS, ranges=()):
    """Write `out` (smoke_syms.lua) from `elf`; returns {name: address} (the `ranges` entries as `_lo`/`_hi`)."""
    symbols = elf_symbols(elf)
    syms = smoke_syms(symbols, names)
    if ranges:
        syms.update(smoke_ranges(symbols, ranges))
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_text(syms_lua(syms))
    return syms


# --- pc / ra -> symbol+off ----------------------------------------------------------------------------------------------

def resolve(addr, symbols):
    """'name+0x..' if `addr` lies inside a sized function or object of `symbols`, else '0x........'.

    A function wins over an object, then the smaller symbol (the more specific), then the later name (stable)."""
    best = None
    for name, start, size, kind in symbols:
        if size and start <= addr < start + size and not name.startswith((".", "$")) and ".NON_MATCHING" not in name:
            key = (kind != "func", size, name)
            if best is None or key < best[0]:
                best = (key, name, start)
    if best is None:
        return f"0x{addr:08x}"
    off = addr - best[2]
    return best[1] + (f"+0x{off:x}" if off else "")


# --- result file ------------------------------------------------------------------------------------------------------

def parse_result(text):
    """The script's result line -> {'kind': 'PASS'|'FAIL'|'RUNNING'|None, 'state': ..., fields...}.

    Fields are `key=value` words (ints for decimal values, `pc`/`ra` as ints from 0x.., `reason` is the rest of a FAIL
    line); `state` is the word after FAIL / RUNNING. Anything else (empty, garbage) gives kind None."""
    line = text.strip().splitlines()[0].strip() if text.strip() else ""
    m = re.match(r"(PASS|FAIL|RUNNING)\b\s*(.*)$", line)
    if not m:
        return {"kind": None, "raw": line}
    kind, rest = m.groups()
    out = {"kind": kind}
    reason = None
    if " reason=" in " " + rest:
        rest, _, reason = (" " + rest).partition(" reason=")
        rest = rest.strip()
        out["reason"] = reason.strip()
    words = rest.split()
    if kind != "PASS" and words and "=" not in words[0]:
        out["state"] = words.pop(0)
    for w in words:
        k, _, v = w.partition("=")
        if not _:
            continue
        try:
            out[k] = int(v, 0) if v.lower().startswith("0x") or k in ("pc", "ra") else int(v)
        except ValueError:
            out[k] = v
    return out


# --- terminating signals ----------------------------------------------------------------------------------------------

TERMINATING = (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)


class TerminationGuard:
    """Records a terminating signal instead of dying of it: Python's default for SIGTERM/SIGHUP skips every `finally`,
    and the Redux group runs in a session of its own, so it would outlive the wrapper. The handler only sets a flag
    (no exception from an arbitrary bytecode, no half-finished cleanup); `check()` raises `Terminated` at the safe points."""

    def __init__(self):
        self.signum = None

    def _handler(self, signum, frame):
        if self.signum is None:
            self.signum = signum

    def check(self):
        if self.signum is not None:
            raise Terminated(self.signum)


@contextlib.contextmanager
def terminate_guard():
    """Route the terminating signals into a `TerminationGuard` for the duration; the previous handlers come back on
    exit. Off the main thread (where Python cannot set handlers) the guard never fires."""
    guard = TerminationGuard()
    if threading.current_thread() is not threading.main_thread():
        yield guard
        return
    old = {s: signal.signal(s, guard._handler) for s in TERMINATING}
    try:
        yield guard
    finally:
        for s, h in old.items():
            signal.signal(s, h)


# --- running Redux ----------------------------------------------------------------------------------------------------

# The start-up lines of Redux's stdout that name the BIOS it loaded. The only thing the
# tools ever learn about a BIOS image: its image is a black box (docs/legal.md), never read, disassembled or copied.
BIOS_LINE_RE = re.compile(r"Known BIOS detected: |^OpenBIOS detected \(\w+\)|^Unknown bios loaded \(\w+\)|Loaded BIOS: ")


def bios_identity(log_text):
    """What Redux's start-up lines say it loaded: the known name with its CRC, or `OpenBIOS (crc)`, or `unknown (crc)`, with the file name
    of a BIOS loaded from a path (`Loaded BIOS: ...`); `?` when none of those lines is in the log."""
    m = re.search(r"Known BIOS detected: (.+)", log_text)
    if m:
        what = m.group(1).strip()
    else:
        m = re.search(r"^(OpenBIOS detected \(\w+\)|Unknown bios loaded \(\w+\))", log_text, re.M)
        what = m.group(1).strip() if m else None
    f = re.search(r"Loaded BIOS: (?:.*/)?(.+)", log_text)
    if what and f:
        return f"{what} [{f.group(1).strip()}]"
    return what or (f.group(1).strip() if f else "?")


def bios_text(bios):
    """`BIOS <identity>` for a result line; an identity of `?` (no start-up line in Redux's stdout) says so."""
    return f"BIOS {bios}" if bios and bios != "?" else "BIOS unknown (Redux printed no BIOS start-up line)"


def bios_record(bios):
    """The text of a `<name>.bios` file kept beside a strictly parsed log: the identity Redux printed (`?` when it printed none)."""
    return f"bios {bios or '?'}\n"


def common_bios(identities):
    """(identity, problem) of the runs of one tool: the one identity they all name, or `?` plus a problem text when two runs ran on different
    BIOSes (a measurement that mixes them is not one measurement). Runs that printed no line (`?`) are not a difference by themselves."""
    named = sorted({b for b in identities if b and b != "?"})
    if len(named) > 1:
        return "?", "the runs loaded different BIOSes: " + " vs ".join(named)
    return (named[0] if named else "?"), None


class Run:
    """What `run_group` saw: exit code, whether it hit the wall timeout, the first exception line, the output tail, and the lines of
    Redux's stdout that name the BIOS (`bios`: `bios_identity` of them, always read from the whole stream, whether or not a log is kept)."""

    def __init__(self):
        self.returncode = None
        self.timed_out = False
        self.exception = None
        self.tail = collections.deque(maxlen=60)
        self.seconds = 0.0
        self.bios_lines = []

    @property
    def bios(self):
        return bios_identity("\n".join(self.bios_lines))


def kill_group(pgid, grace, poll=0.05, sig=signal.SIGINT):
    """Send `sig` (SIGINT by default) to every process of group `pgid`, wait up to `grace` seconds, SIGKILL what is left. Only this group."""
    def alive():
        return permute_guard.group_members(pgid)
    if not alive():
        return
    try:
        os.killpg(pgid, sig)
    except ProcessLookupError:
        return
    end = time.monotonic() + grace
    while alive() and time.monotonic() < end:
        time.sleep(poll)
    if alive():
        try:
            os.killpg(pgid, signal.SIGKILL)
        except ProcessLookupError:
            pass
        end = time.monotonic() + 5
        while alive() and time.monotonic() < end:
            time.sleep(poll)


def run_group(cmd, cwd, env, timeout, grace=5.0, exception_wait=2.0, log=None, poll=0.05, ignore_re=None):
    """Run `cmd` in a new process group; stop it at `timeout` seconds, or `exception_wait` seconds after the first
    output line matching EXCEPTION_RE (time for the script to write its own report), or when it exits. Always kills
    the whole group on the way out, also when a terminating signal arrives (`Terminated` is raised after the cleanup).
    An unusable `log` is a SetupError before anything is started. `ignore_re` (a compiled regex): a line it matches never counts as
    an exception (the GTE player makes Redux fire ReservedInstruction on purpose and handles it itself)."""
    run = Run()
    try:
        logf = open(log, "wb") if log else None
    except OSError as e:
        raise SetupError(f"cannot write the log {log}: {e}") from e
    child = th = None
    t0 = time.monotonic()
    seen_at = []

    def reader():
        for raw in child.stdout:
            if logf:
                try:
                    logf.write(raw)
                    logf.flush()
                except OSError:
                    pass                    # keep draining the pipe: a full pipe would stall Redux
            line = raw.decode("utf-8", "replace").rstrip("\n")
            run.tail.append(line)
            if len(run.bios_lines) < 8 and BIOS_LINE_RE.search(line):
                run.bios_lines.append(line)
            if run.exception is None and EXCEPTION_RE.search(line) and not (ignore_re and ignore_re.search(line)):
                run.exception = line
                seen_at.append(time.monotonic())

    with terminate_guard() as guard:
        try:
            guard.check()
            child = subprocess.Popen(cmd, cwd=cwd, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                     start_new_session=True)
            th = threading.Thread(target=reader, daemon=True)
            th.start()
            while True:
                guard.check()
                rc = child.poll()
                if rc is not None:
                    run.returncode = rc
                    break
                now = time.monotonic()
                if now - t0 >= timeout:
                    run.timed_out = True
                    break
                if seen_at and now - seen_at[0] >= exception_wait:
                    break
                time.sleep(poll)
        finally:
            if child is not None:
                kill_group(child.pid, grace)
                if run.returncode is None:
                    try:
                        run.returncode = child.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        pass
            if th is not None:
                th.join(timeout=2)
            if logf:
                logf.close()
            run.seconds = time.monotonic() - t0
        guard.check()                       # a signal that arrived during the cleanup
    return run


# --- verdict ----------------------------------------------------------------------------------------------------------

def verdict(result, run, symbols, cue, timeout):
    """(passed, summary line) from the parsed result file and the `Run`."""
    def at(a):
        return resolve(a, symbols) if a is not None else "?"

    where = ""
    state = result.get("state")
    if result.get("pc") is not None:
        where = f" pc={at(result.get('pc'))} ra={at(result.get('ra'))}"
    frame = f" frame={result['frame']}" if "frame" in result else ""

    if run.exception:
        why = f"CPU exception: {run.exception.strip()}"
        return False, f"smoke: FAIL {cue}: {state or '?'}{where}{frame} ({why})"
    if result["kind"] == "PASS":
        # The script ends with PCSX.quit(0), so a Redux that is still running at the timeout (it is stopped by the
        # wrapper only then) or that did not exit with status 0 did not finish cleanly; a result file alone is not enough.
        if run.timed_out:
            return False, (f"smoke: FAIL {cue}: PASS was written but Redux did not exit within the wall-clock timeout "
                           f"of {timeout:g} s")
        if run.returncode != 0:
            return False, (f"smoke: FAIL {cue}: PASS was written but Redux exited abnormally "
                           f"(status {run.returncode})")
        return True, (f"smoke: PASS {cue} (title @f{result.get('title')}, menu @f{result.get('menu')}, "
                      f"stage @f{result.get('stage')}, live {result.get('live')} frames, "
                      f"longest gap between game frames {result.get('beat_gap')}, {bios_text(run.bios)})")
    if result["kind"] == "FAIL":
        return False, f"smoke: FAIL {cue}: {state}{where}{frame} ({result.get('reason', 'no reason')})"
    if run.timed_out:
        why = f"wall-clock timeout of {timeout:g} s"
    else:
        why = f"Redux exited (status {run.returncode}) without a result"
    if result["kind"] == "RUNNING":
        return False, f"smoke: FAIL {cue}: {state}{where}{frame} ({why})"
    tail = " | ".join(list(run.tail)[-3:])
    return False, f"smoke: FAIL {cue}: no result ({why}){': ' + tail if tail else ''}"


# --- screenshots ------------------------------------------------------------------------------------------------------

def ppm_to_png(ppm, png):
    """P6 PPM (the script's raw frames) -> PNG, stdlib only."""
    data = Path(ppm).read_bytes()
    m = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255\s", data)
    if not m:
        raise ValueError(f"{ppm}: not a P6 PPM")
    w, h = int(m[1]), int(m[2])
    pix = data[m.end():m.end() + w * h * 3]
    if len(pix) != w * h * 3:
        raise ValueError(f"{ppm}: truncated")
    raw = b"".join(b"\0" + pix[y * w * 3:(y + 1) * w * 3] for y in range(h))

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    Path(png).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                          + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def convert_screenshots(directory):
    for ppm in sorted(Path(directory).glob("*.ppm")):
        try:
            ppm_to_png(ppm, ppm.with_suffix(".png"))
            ppm.unlink()
        except (OSError, ValueError) as e:
            print(f"smoke: screenshot {ppm.name}: {e}", file=sys.stderr)


# --- main -------------------------------------------------------------------------------------------------------------

def screenshot_dir(path):
    """The resolved screenshot directory, which must lie under the repo's build/ or the system temp directory (symlinks
    followed): the frames are game data and must not end up in the source tree. SetupError otherwise."""
    p = Path(path).resolve()
    roots = [(ROOT / "build").resolve(), Path(tempfile.gettempdir()).resolve()]
    if not any(p.is_relative_to(r) for r in roots):
        raise SetupError(f"--screenshots {path} resolves to {p}, outside build/ and {roots[1]} "
                         "(screenshots are game frames and must not be put anywhere else)")
    return p


def redux_command(redux, cue, script, memcards):
    return ["nice", "-n", "10", str(redux), "-no-ui", "-lua_stdout", "-interpreter", "-debugger",
            "-memcard1", str(memcards[0]), "-memcard2", str(memcards[1]),
            "-iso", str(cue), "-run", "-dofile", str(script)]


def smoke(cue, elf, timeout, frames=450, screenshots=None, log=None, redux=REDUX, script=SCRIPT, syms_out=None,
          grace=5.0):
    """Run the smoke; returns (exit status, summary line)."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux)
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue),
                    ("ELF (make)", elf), ("script", Path(script))):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    shots = screenshot_dir(screenshots) if screenshots else None
    syms_path = Path(syms_out) if syms_out else elf.parent / "smoke_syms.lua"
    write_syms(elf, syms_path, ranges=SMOKE_RANGES)
    symbols = elf_symbols(elf)
    with terminate_guard() as guard:
        if shots:
            shots.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-smoke-"))
        try:
            guard.check()
            result_path = work / "result.txt"
            env = dict(os.environ, MML_SMOKE_RESULT=str(result_path), MML_SMOKE_SYMS=str(syms_path.resolve()),
                       MML_SMOKE_LIVE_FRAMES=str(frames))
            env.pop("MML_SMOKE_SHOTS", None)          # only ever the validated --screenshots directory
            env.pop("MML_SMOKE_MENU_DWELL", None)     # the plain smoke has no dwell (only redux_fncov.py --menu-dwell)
            env.pop("MML_SMOKE_NO_INPUT", None)       # only redux_frame.py plays without input
            if shots:
                env["MML_SMOKE_SHOTS"] = str(shots)
            cmd = redux_command(redux, cue, Path(script).resolve(), (work / "mc1.mcd", work / "mc2.mcd"))
            run = run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=log)
            text = result_path.read_text() if result_path.is_file() else ""
        finally:
            shutil.rmtree(work, ignore_errors=True)
            if shots:
                convert_screenshots(shots)
        guard.check()
    passed, line = verdict(parse_result(text), run, symbols, os.path.relpath(cue, ROOT) if cue.is_relative_to(ROOT)
                           else cue, timeout)
    return (0 if passed else 1), f"{line} [{run.seconds:.0f} s]"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--timeout", type=float, default=240, help="wall-clock seconds for the whole run")
    ap.add_argument("--frames", type=int, default=450, help="frames the LIVE state lasts")
    ap.add_argument("--screenshots", metavar="DIR", help="keep the frames the script looks at (PNG); must be under build/ or the temp dir")
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--grace", type=float, default=5.0, help="seconds between SIGINT and SIGKILL")
    args = ap.parse_args(argv)
    try:
        status, line = smoke(args.cue, args.elf, args.timeout, args.frames, args.screenshots, args.log,
                             Path(args.redux), grace=args.grace)
    except SetupError as e:
        print(f"smoke: setup error: {e}", file=sys.stderr)
        return 2
    except Terminated as e:
        print(f"smoke: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum
    print(line)
    return status


if __name__ == "__main__":
    sys.exit(main())
