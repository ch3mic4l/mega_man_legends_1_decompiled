#!/usr/bin/env python3
"""Measure the BIOS random generator, A(2Fh) rand() and A(30h) srand(seed), in PCSX-Redux (docs/pc-port.md, "BIOS random generator").

    .venv/bin/python tools/pc/redux_rand.py [--out build/pc/rand] [--runs 2] [--timeout 120] [--redux PATH]
                                            [--replay build/pc/pc_threadtest]

  1. our own guest (tools/pc/redux/rand_player.S, wrapped as a PS-X EXE) runs a plan of BIOS calls, entered the way every program enters
     them (`li t2,0xA0; jr t2; li t1,N`), and stores each call's v0; redux/rand_probe.lua writes the plan in and the results out. Black
     box: nothing of the BIOS is read, only what the calls return. Redux runs headless (`-no-ui -interpreter -softgpu`, own process
     group, `nice -n 10`, a scratch directory with no pcsx.json: Redux's defaults, so Redux's own BIOS search: in this checkout it finds the user's Scph7001.bin next to the binary, which the run prints), `--runs` times; the runs must agree;
  2. the plan: the first 64 rand() after the EXE starts (no srand: the start state), then for 11 seeds srand(x) and 40 rand(), srand(1)
     twice with 8 rand() each, and a rand() after a srand's own return value;
  3. the results are judged against psx-spx's formula (`x = x * 41C64E6Dh + 3039h`, result `(x / 10000h) AND 7FFFh`: "BIOS Misc Functions"):
     per case `MATCH` or `DIFF`; the initial state (psx-spx is silent about it) is searched for among the 2^32 values that give the first
     64 results and printed. Last line `pc-rand: PASS (...)` / `FAIL (...)`;
  4. OUT/redux.rand keeps the plan and the results (`step I CASE OP ARG RESULT`, numbers only), the file `--replay` reads: `pc_threadtest
     --rand-replay IN OUT` plays the same plan through the PC's rand/srand and the two result columns are compared. Exit 0 / 1 a
     difference or a failed run / 2 setup error.
  5. `--game` (a second measurement, own run): the boot smoke (the disc image, LOGO then ROCK_NEO.EXE, title, New Game menu, first stage;
     `make disc` first) with redux/rand_game_probe.lua, passive: the values the game's own rand() calls return. They are fitted to the sequence
     from the start value of step 3 (at which draw number does the game's first call sit?): the offset comes from the first 64 results, then
     every result is verified against it. The probe's footer (`end calls= rets= errors=`) must be there once, with no errors and one return
     per call, else FAIL. `--bios FILE` reaches this run too. Output OUT/game.log (first lines `bios ...`, `redux ...`: the BIOS Redux says it
     loaded, which decides the start value). Last line `pc-rand-game: ...`.
Every output is a fixed name inside --out (plain mode: redux.rand, redux.log = Redux's stdout of the last run, pc.plan, pc.result; `--game`:
game.log, game-redux.log), so no output path is user-chosen and two outputs cannot collide. --out is under build/ with no symlink in it or its
ancestors; an input (the Redux binary, the BIOS, the cue, the ELFs, the replay program) that resolves into --out or into the scratch directory
is refused. Both are exit 2, judged before anything is created or started."""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import redux_vram as rv  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
PLAYER_S = ROOT / "tools" / "pc" / "redux" / "rand_player.S"
PLAYER_LD = ROOT / "tools" / "pc" / "redux" / "rand_player.ld"
LUA = ROOT / "redux" / "rand_probe.lua"
GAME_LUA = ROOT / "redux" / "rand_game_probe.lua"
PC_START = 0x00AFB97F          # the start value of the PC generator (src/pc/runtime/kernel.h)
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "rand"
SCRATCH_PARENT = BUILD / "pc" / "rand-work"
PLAN_BUF, RES_BUF = 0x80020000, 0x80030000
PLAYER_SYMBOLS = ("mailbox", "sync_point", "finished_spin")

MUL, ADD, MASK32 = 0x41C64E6D, 0x3039, 0xFFFFFFFF
SEEDS = (0, 1, 2, 3, 0x7FFF, 0x8000, 0x12345678, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xDEADBEEF)
RAND, SRAND, SPIN = 0, 1, 2


class SetupError(Exception):
    pass


def make_plan(delay=0):
    """[(case, op, arg)]. `delay` > 0: a counting loop of that many iterations before the first rand() (is the initial state time-dependent?)."""
    plan = ([("boot", SPIN, delay)] if delay else []) + [("boot", RAND, 0)] * 64
    for s in SEEDS:
        plan += [(f"srand-{s:08X}", SRAND, s)] + [(f"srand-{s:08X}", RAND, 0)] * 40
    plan += [("reseed", SRAND, 1)] + [("reseed", RAND, 0)] * 8 + [("reseed", SRAND, 1)] + [("reseed", RAND, 0)] * 8
    plan += [("srand-of-srand", SRAND, 5), ("srand-of-srand", SRAND, 0x1234), ("srand-of-srand", RAND, 0)]
    return plan


def plan_bytes(plan):
    return b"".join(struct.pack("<II", op, arg) for _, op, arg in plan)


def step(x):
    x = (x * MUL + ADD) & MASK32
    return x, (x >> 16) & 0x7FFF


def model(plan, x0):
    """The expected result of every step, psx-spx's formula from the state x0 (an srand result is not modelled: None)."""
    x, out = x0, []
    for _, op, arg in plan:
        if op == SPIN:
            out.append(None)
        elif op == SRAND:
            x = arg
            out.append(None)
        else:
            x, r = step(x)
            out.append(r)
    return out


def find_initial_state(results):
    """The 31-bit states x0 (bit 31 never reaches an output bit, so a fit comes in a pair, which is reported as one value below 2^31)
    whose formula outputs are `results`. Lifted bit by bit: the low k bits of the state after a step depend only on the low k bits of
    the state before it, and an output bit 16+j is a bit of the state, so a candidate mod 2^k is checked on every output bit below k."""
    cands = range(1 << 16)
    for k in range(16, 32):
        mod = (1 << k) - 1
        keep = []
        for low in cands:
            for hi in ((0,) if k == 16 else (0, 1 << (k - 1))):
                x0 = low | hi if k > 16 else low
                x, ok = x0, True
                for want in results:
                    x = (x * MUL + ADD) & mod
                    if ((x >> 16) ^ want) & ((1 << (k - 16)) - 1):
                        ok = False
                        break
                if ok:
                    keep.append(x0)
        cands = keep
    return sorted({x & 0x7FFFFFFF for x in cands})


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


def add_bios(cmd, bios, before):
    """`-bios FILE` ahead of the argument `before`: a BIOS other than the one Redux would pick (OpenBIOS: bin/pcsx-redux/src/mips/openbios/openbios.bin)."""
    if bios:
        cmd[cmd.index(before):cmd.index(before)] = ["-bios", str(Path(bios).resolve())]
    return cmd


def run_redux(redux, plan, work, timeout, log, grace=5.0, bios=None):
    """One run: (ok, message, results, the BIOS Redux says it loaded)."""
    exe, syms = rv.build_guest(work, PLAYER_S, PLAYER_LD, "rand_player", PLAYER_SYMBOLS)
    syms.update(plan_buf=PLAN_BUF, res_buf=RES_BUF)
    (work / "plan.bin").write_bytes(plan_bytes(plan))
    (work / "syms.lua").write_text("return { " + ", ".join(f"{k}=0x{v:08X}" for k, v in sorted(syms.items())) + " }\n")
    result, status = work / "result.bin", work / "status.txt"
    env = dict(os.environ, MML_RAND_SYMS=str(work / "syms.lua"), MML_RAND_PLAN=str(work / "plan.bin"), MML_RAND_RESULT=str(result),
               MML_RAND_STATUS=str(status))
    cmd = rv.redux_command(redux, exe, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    add_bios(cmd, bios, "-exe")
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=log)
    text = status.read_text().strip() if status.is_file() else ""
    log_text = Path(log).read_text(errors="replace") if log and Path(log).is_file() else ""
    bios = bios_identity(log_text)
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", [], bios
    if text.startswith("PASS") and run.returncode == 0 and result.is_file() and result.stat().st_size == 4 * len(plan):
        return True, text, list(struct.unpack(f"<{len(plan)}I", result.read_bytes())), bios
    if run.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s ({text or 'no result'})", [], bios
    return False, f"Redux stopped (status {run.returncode}): {text or 'no result'}", [], bios


def return_sites(elfs):
    """Every `jal rand` + 8 of the ELFs' text (objdump -d)."""
    sites = set()
    for elf in elfs:
        text = subprocess.run(["mipsel-linux-gnu-objdump", "-d", str(elf)], capture_output=True, text=True, check=True).stdout
        for m in re.finditer(r"^\s*([0-9a-f]{8}):\s+[0-9a-f]{8}\s+jal\s+[0-9a-f]+ <rand>", text, re.M):
            sites.add(int(m.group(1), 16) + 8)
    return sorted(sites)


GAME_ELFS = ("main.elf", "ovl/st00.elf", "ovl/st01.elf", "ovl/support.elf")


def parse_game_log(log):
    """The probe's log as (seq, why): `seq` the returns in call order, or None with the reason the log cannot be trusted. Needs exactly one
    `end calls=N rets=M errors=E` footer, E = 0, N >= 1 calls numbered 1..N once each, M = N returns, one per call (a `ret` for a call that was
    never made or twice is refused)."""
    ends = re.findall(r"^end calls=(\d+) rets=(\d+) errors=(\d+)$", log, re.M)
    if len(ends) != 1:
        return None, f"the probe's log has {len(ends)} `end` footers (one expected: incomplete run)"
    n_calls, n_rets, errors = map(int, ends[0])
    calls = [int(m.group(1)) for m in re.finditer(r"^call (\d+) ", log, re.M)]
    rets = [(int(m.group(1)), int(m.group(3), 16)) for m in re.finditer(r"^ret (\d+) ra=(0x[0-9a-f]+) v0=0x([0-9a-f]+)$", log, re.M)]
    if errors:
        return None, f"the probe reported {errors} error(s)"
    if n_calls < 1:
        return None, "the game made no rand() call (a rand() sequence needs at least one)"
    if calls != list(range(1, n_calls + 1)) or len(calls) != n_calls:
        return None, f"the call lines are not 1..{n_calls} once each ({len(calls)} lines, footer says {n_calls})"
    ids = [i for i, _ in rets]
    if len(rets) != n_rets or ids != list(range(1, n_calls + 1)):
        return None, f"{len(rets)} return lines for {n_calls} calls, footer says {n_rets}: one return per call, in order, is required"
    return [v for _, v in rets], None


def fit_game(seq, prefix=64):
    """(draws before the first call, None) when every result of `seq` is the sequence from the PC's start value, else (None, why). The
    offset is found on the first `prefix` results, then every result is verified against it (bit 31 of the state is unobservable)."""
    head = seq[:prefix]
    x, offset = PC_START, None
    for n in range(0, 2_000_000):
        y, ok = x, True
        for v in head:
            y, r = step(y)
            if v != r:
                ok = False
                break
        if ok:
            offset = n
            break
        x, _ = step(x)
    if offset is None:
        return None, f"the game's first {len(head)} results are not the sequence from 0x{PC_START:08X} (psx-spx's formula) within 2,000,000 draws"
    y = x
    for i, v in enumerate(seq):
        y, r = step(y)
        if v != r:
            return None, f"call {i + 1} returned 0x{v:04X}, the sequence (offset {offset} draws) says 0x{r:04X}: diverges after {i} matching results"
    return offset, None


def check_inputs(out, scratch, inputs):
    """Refuses (SetupError, before anything is created or started) an input `(path, what)` that is, or resolves into, the output directory `out` or
    the scratch parent `scratch`: the run would replace or delete it. `realpath` follows every symbolic link, so an input spelled elsewhere
    (outside build/, through a link) is judged by where it is; an existing one is also compared with the entries of `out` by (st_dev, st_ino)."""
    homes = [(Path(os.path.realpath(d)), what) for d, what in ((out, "the output directory"), (scratch, "the scratch directory"))]
    held = {}
    try:
        for n in os.listdir(out):
            st = os.lstat(Path(out) / n)
            held[(st.st_dev, st.st_ino)] = n
    except OSError:
        pass
    for path, what in inputs:
        real = Path(os.path.realpath(path))
        for home, where in homes:
            if real.is_relative_to(home):
                raise SetupError(f"{what} {path} resolves to {real}, inside {where} {home}, which this run writes or removes: name a file elsewhere")
        try:
            st = os.stat(path)
        except OSError:
            continue
        if (st.st_dev, st.st_ino) in held:
            raise SetupError(f"{what} {path} is the output file {held[(st.st_dev, st.st_ino)]} of this run: name a different file")


def run_game(args, out):
    """The boot smoke with the game probe; returns (exit code, message). Fits the results to the sequence from the start value."""
    # every path this run writes is judged before anything is created or started (not even objdump)
    pre = buildpath.Preflight(under_build, SetupError)
    out = pre.dir(out, "--out")
    game_log_file = pre.file(out / "game.log", "game.log")
    log_file = pre.file(out / "game-redux.log", "game-redux.log")
    parent = pre.scratch(SCRATCH_PARENT)
    cue, build = Path(args.cue), ROOT / "build" / "us"
    elfs = [build / e for e in GAME_ELFS]
    check_inputs(out, parent, [(args.redux, "the Redux binary"), (cue, "the disc image cue"), *[(e, "an ELF") for e in elfs],
                               *([(args.bios, "the BIOS file")] if args.bios else [])])
    for what, p in (("Redux binary (make redux)", Path(args.redux)), ("disc image cue (make disc)", cue), *[("ELF (make)", e) for e in elfs]):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    if args.bios and not Path(args.bios).is_file():
        raise SetupError(f"no BIOS file: {args.bios}")
    # the preflight has passed: create the directories the run writes into before any process starts
    parent.mkdir(parents=True, exist_ok=True)
    out.mkdir(parents=True, exist_ok=True)
    rand_addr = {n: a for n, a, _, _ in smoke.elf_symbols(elfs[0])}["rand"]
    sites = return_sites(elfs)
    work = Path(tempfile.mkdtemp(prefix="mml-randgame-", dir=parent))
    try:
        smoke.write_syms(elfs[0], work / "smoke_syms.lua", ranges=smoke.SMOKE_RANGES)
        (work / "game_syms.lua").write_text(f"return {{ rand = 0x{rand_addr:08X}, sites = {{ " + ", ".join(f"0x{a:08X}" for a in sites) + " } }\n")
        env = dict(os.environ, MML_SMOKE_RESULT=str(work / "result.txt"), MML_SMOKE_SYMS=str(work / "smoke_syms.lua"),
                   MML_SMOKE_LIVE_FRAMES=str(args.frames), MML_SMOKE_PROBE=str(GAME_LUA), MML_RAND_GAME_LOG=str(work / "game.log"),
                   MML_RAND_GAME_SYMS=str(work / "game_syms.lua"))
        for k in ("MML_SMOKE_SHOTS", "MML_SMOKE_MENU_DWELL", "MML_SMOKE_NO_INPUT"):
            env.pop(k, None)
        cmd = smoke.redux_command(Path(args.redux), cue.resolve(), ROOT / "redux" / "boot_smoke.lua", (work / "mc1.mcd", work / "mc2.mcd"))
        add_bios(cmd, args.bios, "-iso")
        with smoke.terminate_guard() as guard:
            guard.check()
            run = smoke.run_group(cmd, cwd=work, env=env, timeout=args.game_timeout, grace=args.grace, log=work / "redux.log")
        text = (work / "result.txt").read_text() if (work / "result.txt").is_file() else ""
        log = (work / "game.log").read_text() if (work / "game.log").is_file() else ""
        redux_log = (work / "redux.log").read_text(errors="replace") if (work / "redux.log").is_file() else ""
        bios = bios_identity(redux_log)
        buildpath.write_output_file(log_file, redux_log, "game-redux.log", SetupError)
        # the retained evidence names the BIOS this run loaded (the start value differs between BIOSes)
        buildpath.write_output_file(game_log_file, f"bios {bios}\nredux {rv.redux_version(args.redux)} -interpreter\n" + log,
                                    "game.log", SetupError)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    if run.exception or run.timed_out or smoke.parse_result(text)["kind"] != "PASS" or run.returncode != 0:
        return 1, f"the boot smoke did not pass: {text.strip() or 'no result'} (BIOS {bios})"
    if args.bios and bios == "?":
        return 1, f"--bios {args.bios} was requested but Redux's log does not say it loaded one"
    seq, why = parse_game_log(log)
    if seq is None:
        return 1, f"{why} (BIOS {bios})"
    sites_seen = len(set(re.findall(r"^call \d+ ra=(0x[0-9a-f]+)", log, re.M)))
    print(f"game: BIOS {bios}; {len(seq)} rand() calls from {sites_seen} sites, all with a result; first results "
          f"{' '.join(f'{v:04X}' for v in seq[:8])}")
    fit, why = fit_game(seq)
    if fit is None:
        return 1, f"{why} (BIOS {bios})"
    return 0, f"the game's first call is draw {fit} after the start value 0x{PC_START:08X}, all {len(seq)} results on the sequence (BIOS {bios}): " + \
        ("no rand() call before it" if fit == 0 else f"{fit} draws came before")


def under_build(path, what):
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--out", default=str(DEFAULT_OUT))
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--runs", type=int, default=2)
    ap.add_argument("--timeout", type=float, default=120)
    ap.add_argument("--replay", default=str(BUILD / "pc" / "pc_threadtest"), metavar="PROGRAM",
                    help="the PC test program whose --rand-replay mode plays the plan (skipped with a note when it is not built)")
    ap.add_argument("--delay", type=int, default=0, help="spin this many loop iterations before the first rand() (a measurement of its own)")
    ap.add_argument("--bios", metavar="FILE", help="run Redux with this BIOS (-bios FILE) instead of the one it finds (both modes; the BIOS each run loaded "
                    "is printed and kept in OUT/redux.rand and OUT/game.log)")
    ap.add_argument("--game", action="store_true", help="the second measurement: the game's own rand() results in the boot smoke")
    ap.add_argument("--cue", default=str(ROOT / "build" / "us" / "MML.cue"))
    ap.add_argument("--frames", type=int, default=450, help="--game: live frames of the first stage")
    ap.add_argument("--game-timeout", type=float, default=300.0)
    ap.add_argument("--grace", type=float, default=5.0)
    args = ap.parse_args(argv)
    # the children start with cwd = a scratch directory: the Redux binary is named by an absolute path (not resolved through links), the one
    # the preflight checks and the commands carry (--cue, the ELFs, --bios and the scripts are already absolute or resolved by the parent)
    args.redux = os.path.abspath(args.redux)
    plan = make_plan(args.delay)
    if args.game:
        try:
            rc, msg = run_game(args, args.out)
        except (SetupError, smoke.SetupError) as e:
            print(f"pc-rand-game: setup error: {e}", file=sys.stderr)
            return 2
        except smoke.Terminated as e:
            return 128 + e.signum
        print(f"pc-rand-game: {'PASS' if rc == 0 else 'FAIL'} ({msg})")
        return rc
    if args.bios and not Path(args.bios).is_file():
        print(f"pc-rand: setup error: no BIOS file: {args.bios}", file=sys.stderr)
        return 2
    try:
        pre = buildpath.Preflight(under_build, SetupError)
        out = pre.dir(args.out, "--out")
        rfile = pre.file(out / "redux.rand", "redux.rand")
        log = pre.file(out / "redux.log", "redux.log")
        pre.file(out / "pc.plan", "pc.plan")
        pre.file(out / "pc.result", "pc.result")
        parent = pre.scratch(SCRATCH_PARENT)
        check_inputs(out, parent, [(args.redux, "the Redux binary"), (args.replay, "the replay program"),
                                   *([(args.bios, "the BIOS file")] if args.bios else [])])
        if not Path(args.redux).is_file():
            raise SetupError(f"no Redux binary {args.redux}: make redux")
        out.mkdir(parents=True, exist_ok=True)                    # the preflight has passed: before the first process starts
        runs, bioses = [], set()
        with smoke.terminate_guard() as guard:
            for k in range(args.runs):
                guard.check()
                parent.mkdir(parents=True, exist_ok=True)
                work = Path(tempfile.mkdtemp(prefix="mml-rand-", dir=parent))
                try:
                    ok, message, res, bios = run_redux(Path(args.redux), plan, work, args.timeout, work / "redux.log", args.grace, args.bios)
                    buildpath.write_output_file(log, (work / "redux.log").read_text(errors="replace")
                                                if (work / "redux.log").is_file() else "", "redux.log", SetupError)
                finally:
                    shutil.rmtree(work, ignore_errors=True)
                if not ok:
                    print(f"pc-rand: FAIL (run {k + 1}: {message})")
                    return 1
                if args.bios and bios == "?":
                    print(f"pc-rand: FAIL (--bios {args.bios} was requested but Redux's log does not say it loaded one)")
                    return 1
                runs.append(res)
                bioses.add(bios)
    except (SetupError, smoke.SetupError) as e:
        print(f"pc-rand: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"pc-rand: stopped by signal {e.signum}", file=sys.stderr)
        return 128 + e.signum
    if any(r != runs[0] for r in runs[1:]):
        print(f"pc-rand: FAIL ({args.runs} runs differ)")
        return 1
    res = runs[0]
    # the initial state: the 32-bit values whose formula outputs are the first 64 results
    boot = [r for (c, op, _), r in zip(plan, res) if c == "boot" and op == RAND]
    inits = find_initial_state(boot)
    print(f"boot: first results {' '.join(f'{r:04X}' for r in boot[:8])} ...; initial states fitting all {len(boot)}: "
          f"{', '.join(f'0x{x:08X}' for x in inits) if inits else 'none (not psx-spx formula)'}")
    bad = 0
    cases = []
    for c, _, _ in plan:
        if c not in cases:
            cases.append(c)
    for c in cases:
        idx = [i for i, (cc, _, _) in enumerate(plan) if cc == c]
        sub = [plan[i] for i in idx]
        want = model(sub, inits[0] if inits else 0)
        got = [res[i] for i in idx]
        diffs = [(j, w, g) for j, (w, g) in enumerate(zip(want, got)) if w is not None and w != g]
        if c == "boot" and not inits:
            print(f"DIFF {c}")
            bad += 1
        elif diffs:
            print(f"DIFF {c}: {len(diffs)} of {sum(w is not None for w in want)} rand results differ, first at step {diffs[0][0]}: "
                  f"model 0x{diffs[0][1]:04X} Redux 0x{diffs[0][2]:04X}")
            bad += 1
        else:
            print(f"MATCH {c} ({sum(w is not None for w in want)} rand results)")
    lines = ["rand-measure 1", f"redux {rv.redux_version(args.redux)} -interpreter", f"bios {'; '.join(sorted(bioses))}", f"runs {args.runs} identical",
             "initial-states " + " ".join(f"{x:08X}" for x in inits)]
    lines += [f"step {i} {c} {op} {arg} {r}" for i, ((c, op, arg), r) in enumerate(zip(plan, res))]
    try:
        out.mkdir(parents=True, exist_ok=True)
        buildpath.write_output_file(rfile, "\n".join(lines) + "\n", "redux.rand", SetupError)
    except SetupError as e:
        print(f"pc-rand: setup error: {e}", file=sys.stderr)
        return 2
    rc = 1 if bad else 0
    msg = f"{len(plan)} steps, {len(cases)} cases, {len(cases) - bad} match psx-spx's formula (Redux {rv.redux_version(args.redux)} -interpreter, BIOS {'; '.join(sorted(bioses))})"
    if rc == 0 and PC_START & 0x7FFFFFFF not in inits:
        print(f"note: this BIOS starts at {', '.join(f'0x{x:08X}' for x in inits)}, the PC at 0x{PC_START:08X}: the PC comparison was skipped "
              f"(the formula and srand cases above are the comparison)")
    elif rc == 0 and Path(args.replay).is_file():
        rc = replay(Path(args.replay), plan, res, out)
    elif not Path(args.replay).is_file():
        print(f"note: {args.replay} not built: the PC comparison was skipped")
    print(f"pc-rand: {'PASS' if rc == 0 else 'FAIL'} ({msg})")
    return rc


def replay(program, plan, res, out):
    """Play the plan through `program --rand-replay IN OUT` and compare every step (the srand and spin results are not compared; the C replay
    takes op 2 as a step without a call and writes a line for it, so the plan goes in whole, with --delay too)."""
    inp, outp = out / "pc.plan", out / "pc.result"
    try:
        buildpath.write_output_file(inp, "".join(f"{op} {arg}\n" for _, op, arg in plan), "pc.plan", SetupError)
        if outp.exists() or outp.is_symlink():
            outp.unlink()
    except (SetupError, OSError) as e:
        print(f"pc-rand: setup error: {e}", file=sys.stderr)
        return 2
    r = subprocess.run([str(program), "--rand-replay", str(inp), str(outp)], capture_output=True, text=True, timeout=60)
    if r.returncode != 0 or not outp.is_file():
        print(f"DIFF pc: {program.name} --rand-replay failed ({r.returncode}): {(r.stdout + r.stderr).strip()[-300:]}")
        return 1
    ours = [int(x) for x in outp.read_text().split()]
    if len(ours) != len(plan):
        print(f"DIFF pc: {len(ours)} results for {len(plan)} steps")
        return 1
    bad = [(i, ours[i], res[i]) for i, (_, op, _) in enumerate(plan) if op == RAND and ours[i] != res[i]]
    if bad:
        i, a, b = bad[0]
        print(f"DIFF pc: {len(bad)} rand results differ, first at step {i} ({plan[i][0]}): ours 0x{a:04X} Redux 0x{b:04X}")
        return 1
    print(f"MATCH pc ({sum(op == RAND for _, op, _ in plan)} rand results equal)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
