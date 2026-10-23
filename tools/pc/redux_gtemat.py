#!/usr/bin/env python3
"""Measure the original libgte matrix and light calls in PCSX-Redux (docs/pc-port.md, "libgte set-up and libsys"; M7 task gtemat).

    .venv/bin/python tools/pc/redux_gtemat.py [--only NAME ...] [--count N] [--seed N] [--out build/pc/gtemat]
                                              [--timeout 600] [--redux PATH] [--list] [--explore]

The library is a black box here: a stub of ours (tools/pc/redux/gtemat_stub.S, assembled under build/) is put into RAM after the
game's own crt0 has run (`-exe` of the built ROCK_NEO.EXE, byte-identical to the original) and calls the game's own library
functions with chosen arguments and chosen GTE register values (data and control registers 0..63, loaded by MTC2 / CTC2 before the
call). redux/gtemat_probe.lua records, per call, the registers as they read back after the load, the return registers v0 / v1, all
64 registers after the call and the memory the case asked to see. This tool prints those facts and writes, under --out only:

  gtemat.log     the probe's raw log (kept for a failed run too)
  replay.in      the plan in the text format `pc_libgtetest --replay` reads (arguments, register overrides, memory, the areas to look at)
  redux.out      what the original returned and left, in the format `pc_libgtetest --replay` writes (tools/pc/gtemat_check.py compares the two)

Nothing is read from the library's code, and nothing the tool writes leaves build/. Every file is a plain file under build/ with one
hard link, written through redux_libcd.write_output_file (no link followed); Redux runs under `nice -n 10` in a process group of its
own with a wall-clock timeout.

Exit status: 0 the run completed, 1 the run failed (a CPU exception, a timeout, a Lua error, an unfinished plan, a malformed log),
2 setup error (a missing tool or file, an unusable --out or scratch directory), 128+n a terminating signal n.
"""
import argparse
import math
import os
import random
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
import psxexe  # noqa: E402
import redux_libcd  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
LUA = ROOT / "redux" / "gtemat_probe.lua"
STUB_S = ROOT / "tools" / "pc" / "redux" / "gtemat_stub.S"
STUB_LD = ROOT / "tools" / "pc" / "redux" / "gtemat_stub.ld"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "gtemat"
SCRATCH_PARENT = BUILD / "pc" / "gtemat-work"
EXE = BUILD / "us" / "ROCK_NEO.EXE"
ELF = BUILD / "us" / "main.elf"
HOOK = "func_80011C90"             # the function crt0 calls: where the stub takes over
STUB_SYMBOLS = ("mailbox", "_start", "sync_point", "call_point", "ret_point", "idle_point", "finished_spin")
DATA = 0x801C0000                  # the part of RAM the cases use for buffers: below the stub (0x801E0000), above anything crt0 uses
SCHEMA = 1
PLAN_CHUNK = 200                   # steps per Lua function in plan.lua


class SetupError(Exception):
    pass


def fingerprint(i):
    """The value register `i` (0..63) is loaded with when a step does not override it (redux/gtemat_probe.lua and
    src/pc/libgtetest/libgtetest.c use the same formula)."""
    return (i * 0x9E3779B1 + 0x7F4A7C15) & 0xFFFFFFFF


# --- the functions ---------------------------------------------------------------------------------------------------------

# name -> (number of arguments, what it returns: 'ptr' a PS1 address, 'int', 'void'). The signatures are the public ones of the
# library's functions (names and argument registers only, docs/legal.md).
FUNCTIONS = {
    "SetBackColor": (3, "void"),
    "SetFarColor": (3, "void"),
    "SetFogNear": (2, "void"),
    "SetColorMatrix": (1, "void"),
    "SetLightMatrix": (1, "void"),
    "RotMatrix": (2, "ptr"),
    "RotMatrixY": (2, "ptr"),
    "RotMatrixYXZ": (2, "void"),
    "MulMatrix0": (3, "ptr"),
    "ApplyMatrix": (3, "ptr"),
    "ApplyMatrixLV": (3, "ptr"),
    "ApplyMatrixSV": (3, "ptr"),
    "RotMatrixX": (2, "ptr"),
    "RotMatrixZ": (2, "ptr"),
    "MulMatrix": (2, "ptr"),
    "MulMatrix2": (2, "ptr"),
    "ScaleMatrix": (2, "ptr"),
    "TransposeMatrix": (2, "ptr"),
    "SquareRoot0": (1, "int"),
    "ratan2": (2, "int"),
    "catan": (1, "int"),
    "ccos": (1, "int"),
    "OuterProduct0": (3, "void"),
    "VectorNormal": (2, "int"),
    "NormalColorCol": (3, "void"),
    "VectorNormalS": (2, "void"),
    "SetRotMatrix": (1, "void"),
    "SetTransMatrix": (1, "void"),
    "RotTrans": (3, "int"),
    "OuterProduct12": (3, "void"),
}


# --- the log -------------------------------------------------------------------------------------------------------------

class StepLog:
    """One step as the probe logged it: case, tag, fn, args (4), pre (64 words loaded), rb (64 words read back after the load), ret
    (v0, v1), post (64 words after the call), mem {tag: (addr, bytes)}, ramdiff (n, [(addr, len)]) and scratch (n, [(off, old, new)])
    or None."""

    def __init__(self, case, tag, fn, args):
        self.case, self.tag, self.fn, self.args = case, tag, fn, args
        self.pre = self.rb = self.post = self.ret = self.ramdiff = self.scratch = None
        self.mem = {}
        self.idle = False


def _words(rest, line):
    w = rest.split()
    if len(w) != 64 or not all(re.fullmatch(r"[0-9a-f]{8}", x) for x in w):
        raise ValueError(f"bad register line: {line!r}")
    return [int(x, 16) for x in w]


def parse_log(text):
    """[StepLog] from the probe's log text; ValueError on a line it does not know (a changed log format is an error)."""
    steps, case, cur = [], None, None
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        kind, _, rest = line.partition(" ")
        if kind == "case":
            case = rest
        elif kind == "step":
            m = re.fullmatch(r"(\S+) fn=([0-9a-f]{8}) args=((?:[0-9a-f]{8},){3}[0-9a-f]{8})", rest)
            if not m:
                raise ValueError(f"bad step line: {line!r}")
            cur = StepLog(case, m.group(1), int(m.group(2), 16), [int(a, 16) for a in m.group(3).split(",")])
            steps.append(cur)
        elif cur is None and kind != "done":
            raise ValueError(f"{kind} outside a step: {line!r}")
        elif kind in ("pre", "rb", "post"):
            if getattr(cur, kind) is not None:
                raise ValueError(f"two {kind} lines in step {cur.tag}")
            setattr(cur, kind, _words(rest, line))
        elif kind == "ret":
            m = re.fullmatch(r"([0-9a-f]{8}) ([0-9a-f]{8})", rest)
            if not m or cur.ret is not None:
                raise ValueError(f"bad ret line: {line!r}")
            cur.ret = (int(m.group(1), 16), int(m.group(2), 16))
        elif kind == "mem":
            m = re.fullmatch(r"(\S+) ([0-9a-f]{8}) ((?:[0-9a-f]{2})*)", rest)
            if not m:
                raise ValueError(f"bad mem line: {line!r}")
            cur.mem[m.group(1)] = (int(m.group(2), 16), bytes.fromhex(m.group(3)))
        elif kind == "ramdiff":
            m = re.fullmatch(r"(\d+) ?((?:[0-9a-f]{8}:\d+,?)*)", rest)
            if not m:
                raise ValueError(f"bad ramdiff line: {line!r}")
            cur.ramdiff = (int(m.group(1)), [(int(a, 16), int(n)) for a, n in (x.split(":") for x in m.group(2).split(",") if x)])
        elif kind == "scratch":
            m = re.fullmatch(r"(\d+) ?((?:[0-9a-f]{3}:[0-9a-f]{8}:[0-9a-f]{8},?)*)", rest)
            if not m:
                raise ValueError(f"bad scratch line: {line!r}")
            cur.scratch = (int(m.group(1)), [(int(o, 16), int(a, 16), int(b, 16)) for o, a, b in (x.split(":") for x in m.group(2).split(",") if x)])
        elif kind == "idle":
            cur.idle = True
        elif kind == "done":
            pass
        else:
            raise ValueError(f"unknown log line: {line!r}")
    return steps


def validate(logs, planned):
    """The problems of a parsed log against the plan (a list of text): a step missing, out of order or incomplete."""
    problems = []
    if len(logs) != len(planned):
        problems.append(f"the probe logged {len(logs)} of {len(planned)} steps")
    for lg, st in zip(logs, planned):
        if (lg.case, lg.tag) != (st["case"], st["tag"]):
            problems.append(f"step {lg.case}/{lg.tag} where the plan has {st['case']}/{st['tag']}")
            break
        if None in (lg.pre, lg.rb, lg.post, lg.ret) or not lg.idle:
            problems.append(f"step {lg.case}/{lg.tag} is incomplete")
            break
        if set(lg.mem) != {t for t, _, _ in st["look"]}:
            problems.append(f"step {lg.case}/{lg.tag}: its memory looks are not all logged")
            break
        if st.get("ramdiff") and (lg.ramdiff is None or lg.scratch is None):
            problems.append(f"step {lg.case}/{lg.tag}: no ramdiff / scratch line")
            break
    return problems


# --- building and running --------------------------------------------------------------------------------------------------

def build_stub(workdir):
    """Assemble and link the stub. Returns (flat image path, {symbol: address})."""
    for tool in ("mipsel-linux-gnu-as", "mipsel-linux-gnu-ld"):
        if shutil.which(tool) is None:
            raise SetupError(f"{tool} not found (apt: binutils-mipsel-linux-gnu)")
    obj, elf, flat = workdir / "stub.o", workdir / "stub.elf", workdir / "stub.bin"
    for cmd in (["mipsel-linux-gnu-as", "-march=r3000", "-no-pad-sections", "-o", str(obj), str(STUB_S)],
                ["mipsel-linux-gnu-ld", "-T", str(STUB_LD), "-o", str(elf), str(obj)]):
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            raise SetupError(f"{cmd[0]} failed: {r.stderr.strip()}")
    _, load, payload = psxexe.read_elf(elf)
    flat.write_bytes(payload)
    by_name = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    missing = [s for s in STUB_SYMBOLS if s not in by_name]
    if missing:
        raise SetupError("symbol(s) missing from the stub: " + ", ".join(missing))
    syms = {s: by_name[s] for s in STUB_SYMBOLS}
    syms["load"] = load
    return flat, syms


def lua_string(s):
    return '"' + str(s).replace("\\", "\\\\").replace('"', '\\"') + '"'


def plan_lua(flat, syms, hook, log_path, steps):
    """The Lua chunk the probe reads (steps: dicts with case, tag, fn (an address), args, pre {index: value}, mem [(addr, bytes)],
    look [(tag, addr, len)], ramdiff)."""
    out = ["return {",
           f"  stub = {lua_string(flat)}, load = {syms['load']}, start = {syms['_start']}, mailbox = {syms['mailbox']},",
           f"  sync_point = {syms['sync_point']}, call_point = {syms['call_point']}, ret_point = {syms['ret_point']}, idle_point = {syms['idle_point']},",
           f"  finished_spin = {syms['finished_spin']}, hook = {hook}, log = {lua_string(log_path)},",
           "  steps = (function()", "    local s = {}"]
    # LuaJIT keeps at most 65,535 constants in a function: each CHUNK steps are built by a function of their own
    for n, st in enumerate(steps):
        if n % PLAN_CHUNK == 0:
            out.append("    do local function chunk() return {" if n == 0 else "    } end for _, x in ipairs(chunk()) do s[#s + 1] = x end end\n    do local function chunk() return {")
        mem = ", ".join(f"{{addr = {a}, hex = {lua_string(bytes(b).hex())}}}" for a, b in st["mem"])
        look = ", ".join(f"{{tag = {lua_string(t)}, addr = {a}, len = {n}}}" for t, a, n in st["look"])
        pre = ", ".join(f"[{i}] = {v & 0xFFFFFFFF}" for i, v in sorted(st["pre"].items()))
        args = ", ".join(str(a & 0xFFFFFFFF) for a in st["args"])
        out.append(f"      {{case = {lua_string(st['case'])}, tag = {lua_string(st['tag'])}, fn = {st['fn']}, args = {{{args}}}, "
                   f"pre = {{{pre}}}, mem = {{{mem}}}, look = {{{look}}}, ramdiff = {'true' if st.get('ramdiff') else 'false'}}},")
    if steps:
        out.append("    } end for _, x in ipairs(chunk()) do s[#s + 1] = x end end")
    out += ["    return s", "  end)(),", "}", ""]
    return "\n".join(out)


def redux_command(redux, exe, script, memcards):
    return ["nice", "-n", "10", str(redux), "-no-ui", "-lua_stdout", "-interpreter", "-softgpu", "-debugger",
            "-memcard1", str(memcards[0]), "-memcard2", str(memcards[1]),
            "-exe", str(exe), "-run", "-dofile", str(script)]


def under_build(path, what):
    """The absolute path of an output, which must lie under build/ **by its own spelling**: no `..` component and no symbolic link
    among the existing components from build/ down (`buildpath.under_build`, shared by every runner; lstat before anything is
    resolved). Missing components are fine. Returns the lexical path."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def checked_destination(path, what):
    """An output file: under build/, not a link, not a directory, an existing one a plain file with one hard link."""
    p = Path(path)
    if p.is_symlink():
        raise SetupError(f"{what} {p} is a symbolic link: every output of this tool is a plain file under build/")
    p = under_build(p, what)
    if p.is_dir():
        raise SetupError(f"{what} {p} is a directory")
    try:
        redux_libcd.check_output_file(p, what)
    except redux_libcd.SetupError as e:
        raise SetupError(str(e)) from e
    return p


def write_output(path, text, what):
    try:
        redux_libcd.write_output_file(path, text, what)
    except redux_libcd.SetupError as e:
        raise SetupError(str(e)) from e


def run_plan(redux, steps, work, timeout, log=None, exe=EXE, elf=ELF):
    """Run `steps` (built by `make_steps`, whose `fn` fields are function names) against the built ROCK_NEO.EXE. Returns
    (ok, message, [StepLog], raw log text, the BIOS Redux says it loaded)."""
    try:
        return _run_plan(redux, steps, work, timeout, log, exe, elf)
    except OSError as e:
        raise SetupError(f"{e.filename or work}: {e.strerror or e}") from e
    except smoke.SetupError as e:
        raise SetupError(str(e)) from e


def _run_plan(redux, steps, work, timeout, log, exe, elf):
    for p in (exe, elf):
        if not Path(p).is_file():
            raise SetupError(f"{p} is missing: run `make` first")
    symbols = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    if HOOK not in symbols:
        raise SetupError(f"{elf}: no symbol {HOOK}")
    resolved = []
    for st in steps:
        st = dict(st)
        if st["fn"] not in symbols:
            raise SetupError(f"{elf}: no symbol {st['fn']}")
        st["fn"] = symbols[st["fn"]]
        resolved.append(st)
    flat, syms = build_stub(work)
    probe_log = work / "probe.log"
    (work / "plan.lua").write_text(plan_lua(flat, syms, symbols[HOOK], probe_log, resolved))
    result = work / "result.txt"
    env = dict(os.environ, MML_GTEMAT_PLAN=str(work / "plan.lua"), MML_GTEMAT_RESULT=str(result))
    cmd = redux_command(redux, exe, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, log=log)
    text = result.read_text().strip() if result.is_file() else ""
    raw = probe_log.read_text() if probe_log.is_file() else ""
    try:
        logs = parse_log(raw)
    except ValueError as e:
        return False, f"malformed probe log: {e}", [], raw, run.bios
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", logs, raw, run.bios
    if text.startswith("PASS") and run.returncode == 0:
        bad = validate(logs, resolved)
        if bad:
            return False, "; ".join(bad), logs, raw, run.bios
        return True, text, logs, raw, run.bios
    if run.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s after {len(logs)} of {len(resolved)} steps ({text or 'no result'})", logs, raw, run.bios
    return False, f"Redux stopped after {len(logs)} of {len(resolved)} steps (status {run.returncode}): {text or 'no result'}", logs, raw, run.bios


# --- the plan's text formats -------------------------------------------------------------------------------------------------
#
# replay.in (what `pc_libgtetest --replay IN OUT` reads), one line each:
#   case <name>
#   step <tag> <function> <a0> <a1> <a2> <a3>      (hex words)
#   pre <index>=<hex> ...                          (registers that are not the fingerprint; optional)
#   mem <addr> <hex bytes>                         (memory written before the call; any number)
#   look <tag> <addr> <len>                        (memory read after the call)
#   end
# The output (redux.out from Redux, the replay's own from the PC) has per step:
#   step <case> <tag>
#   ret <v0>                                       (functions that return nothing: ret 00000000)
#   post <64 words>
#   mem <tag> <addr> <hex bytes>
#   end

def replay_in(steps):
    out = [f"# gtemat replay input, schema {SCHEMA}"]
    last = None
    for st in steps:
        if st["case"] != last:
            out.append(f"case {st['case']}")
            last = st["case"]
        out.append("step {} {} {}".format(st["tag"], st["fn"], " ".join(f"{a & 0xFFFFFFFF:08x}" for a in st["args"])))
        if st["pre"]:
            out.append("pre " + " ".join(f"{i}={v & 0xFFFFFFFF:08x}" for i, v in sorted(st["pre"].items())))
        for a, b in st["mem"]:
            out.append(f"mem {a:08x} {bytes(b).hex()}")
        for t, a, n in st["look"]:
            out.append(f"look {t} {a:08x} {n}")
        out.append("end")
    return "\n".join(out) + "\n"


def result_text(logs, planned):
    """The measured output in the format the replay writes (functions returning nothing: ret 0)."""
    out = []
    for lg, st in zip(logs, planned):
        out.append(f"step {lg.case} {lg.tag}")
        out.append("ret {:08x}".format(0 if FUNCTIONS[st["fn"]][1] == "void" else lg.ret[0]))
        out.append("post " + " ".join(f"{w:08x}" for w in lg.post))
        for tag, (addr, data) in lg.mem.items():
            out.append(f"mem {tag} {addr:08x} {data.hex()}")
        out.append("end")
    return "\n".join(out) + "\n"


# --- the cases -----------------------------------------------------------------------------------------------------------------

FILL = 0xA5


def fill(addr, n, byte=FILL):
    return (addr, bytes([byte]) * n)


def s16(v):
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def matrix_bytes(m=((0, 0, 0), (0, 0, 0), (0, 0, 0)), t=(0, 0, 0), pad=0):
    return struct.pack("<9hH3i", *[s16(x) for row in m for x in row], pad, *[((x + 0x80000000) & 0xFFFFFFFF) - 0x80000000 for x in t])


def svector_bytes(x=0, y=0, z=0, pad=0):
    return struct.pack("<3hh", s16(x), s16(y), s16(z), s16(pad))


def vector_bytes(x=0, y=0, z=0, pad=0):
    return struct.pack("<4i", *[((v + 0x80000000) & 0xFFFFFFFF) - 0x80000000 for v in (x, y, z, pad)])


def reg(i):
    """Register index of data register n (0..31) is n; control register n is 32 + n."""
    return i


C = 32      # control register offset
# the registers by name (psx-spx numbering)
IR0, IR1, IR2, IR3 = 8, 9, 10, 11
RBK, GBK, BBK = C + 13, C + 14, C + 15
RFC, GFC, BFC = C + 21, C + 22, C + 23
OFX, OFY, HREG, DQA, DQB = C + 24, C + 25, C + 26, C + 27, C + 28


def call(case, tag, fn, *args, pre=None, mem=(), look=(), ramdiff=False):
    tag = re.sub(r"[\s()]", "", tag)
    return dict(case=case, tag=tag, fn=fn, args=list(args) + [0] * (4 - len(args)), pre=dict(pre or {}), mem=list(mem), look=list(look),
                ramdiff=ramdiff)


# the buffers (all under DATA): input structures at IN0.., the output at OUT, each 0x100 apart
IN0, IN1, IN2, OUT = DATA, DATA + 0x100, DATA + 0x200, DATA + 0x300
AREA = 0x40         # the bytes a case clears around each buffer (the largest structure looked at is 0x20)


def make_steps(only=None, count=300, seed=1, stops=False):
    """The plan. `stops` adds the cases the PC build stops on (`STOP_BUILDERS`: Redux observations only; the PC replay of `pc-gtemat` cannot run them)."""
    steps = []
    for fn, builder in BUILDERS.items():
        if only and fn not in only:
            continue
        steps += builder(fn, count, random.Random(f"gtemat/{seed}/{fn}"))
        if stops and fn in STOP_BUILDERS:
            steps += STOP_BUILDERS[fn](fn, count, random.Random(f"gtemat/{seed}/{fn}/stops"))
    return steps


BUILDERS = {}
STOP_BUILDERS = {}      # function -> builder of the inputs the original survives and the PC HLE stops on (`ps1_fatal`)

I32_MIN, I32_MAX = -0x80000000, 0x7FFFFFFF


def builder(*names):
    def deco(fn):
        for n in names:
            BUILDERS[n] = fn
        return fn
    return deco


def rnd16(rng):
    """A 16-bit value: mostly small or extreme, sometimes anything."""
    return rng.choice([rng.randrange(-0x8000, 0x8000), rng.randrange(-0x1000, 0x1001), rng.randrange(-300, 300), 0, 1, -1, 0x7FFF, -0x8000,
                       0x1000, -0x1000])


def rnd32(rng):
    return rng.choice([rng.randrange(I32_MIN, I32_MAX + 1), rng.randrange(-0x40000, 0x40000), rng.randrange(-5000, 5000),
                       rng.randrange(-(1 << 20), 1 << 20), 0, 1, -1, 0x1000, -0x1000, I32_MAX, I32_MIN, 0x12345, 0xFFFF, 0x10000, -0x10000])


def rnd_matrix(rng):
    return tuple(tuple(rnd16(rng) for _ in range(3)) for _ in range(3))


def rnd_trans(rng):
    return tuple(rnd32(rng) for _ in range(3))


EDGE16 = (0, 1, -1, 0x7FFF, -0x8000, 0x1000, -0x1000)
ZERO_M = ((0, 0, 0), (0, 0, 0), (0, 0, 0))
ID_M = ((0x1000, 0, 0), (0, 0x1000, 0), (0, 0, 0x1000))
EDGE_MATRICES = (ZERO_M, ID_M, ((0x7FFF,) * 3,) * 3, ((-0x8000,) * 3,) * 3, ((1, -1, 0x7FFF), (-0x8000, 0x1000, -0x1000), (2, 3, 4)))
CLEAR = [fill(IN0, AREA), fill(IN1, AREA), fill(IN2, AREA), fill(OUT, AREA)]


@builder("SetBackColor", "SetFarColor")
def build_colors(fn, count, rng):
    edge = [(0, 0, 0), (1, 2, 3), (-1, -2, -3), (0xFF, 0x80, 0x7F), (0x7FFFFFFF, I32_MIN, 0xFFFFF), (I32_MIN, I32_MAX, -1), (0x10000000, 0xFFFFFFF, 0x8000000)]
    args = edge + [tuple(rnd32(rng) for _ in range(3)) for _ in range(count)]
    return [call(fn, f"c{i}", fn, *a) for i, a in enumerate(args)]


@builder("SetColorMatrix", "SetLightMatrix")
def build_light_matrix(fn, count, rng):
    cases = [(m, (0, 0, 0), 0) for m in EDGE_MATRICES]
    cases += [(rnd_matrix(rng), rnd_trans(rng), rng.randrange(0x10000)) for _ in range(count)]
    return [call(fn, f"m{i}", fn, IN0, mem=CLEAR + [(IN0, matrix_bytes(m, t, pad))]) for i, (m, t, pad) in enumerate(cases)]


@builder("SetFogNear")
def build_fog(fn, count, rng):
    edge = [(100, 1000), (1, 1), (0, 1), (0x7FFF, 0x180), (-5, 200), (1000, 0x7FFF), (0x10000, 3), (500, -7), (1, -1), (I32_MAX, 1), (I32_MIN, 5),
            (I32_MAX, I32_MAX), (1000, I32_MIN), (-1, I32_MAX), (0x1999999A, -1)]
    args = edge + [(rnd32(rng), rng.choice([h for h in (rnd32(rng), rng.randrange(1, 0x1000), rng.randrange(-0x1000, 0)) if h != 0] or [1]))
                   for _ in range(count)]
    return [call(fn, f"f{i}", fn, a, h) for i, (a, h) in enumerate(args)]


def angle_edges():
    pts = [0, 1, -1, 0x7FFF, -0x8000, 0x400, 0x800, 0xC00, 0x1000, -0x400, -0x800, -0xC00, -0x1000, 0x3FF, 0x401, 0x7FF, 0x801, 0xBFF, 0xC01,
           0xFFF, 0x1001, 0x2000, 0x4000, 0x7000, -0x7000]
    return pts


@builder("RotMatrix", "RotMatrixYXZ")
def build_rot(fn, count, rng):
    pts = angle_edges()
    cases = [(a, 0, 0) for a in pts] + [(0, a, 0) for a in pts] + [(0, 0, a) for a in pts]
    cases += [(rng.choice(pts), rng.choice(pts), rng.choice(pts)) for _ in range(60)]
    cases += [tuple(rng.choice([rng.randrange(-0x8000, 0x8000), rng.randrange(-0x2000, 0x2000)]) for _ in range(3)) for _ in range(count)]
    return [call(fn, f"r{i}", fn, IN0, OUT, mem=CLEAR + [(IN0, svector_bytes(*a, pad=rng.randrange(0x8000)))], look=[("m", OUT, 0x20)])
            for i, a in enumerate(cases)]


@builder("RotMatrixY")
def build_roty(fn, count, rng):
    pts = angle_edges() + [I32_MAX, I32_MIN, I32_MAX - 1023, I32_MIN + 1024, 0x12345, -0x12345, 0x40000000, 0x7FFFF000]
    cases = [(a, ID_M) for a in pts] + [(a, rnd_matrix(rng)) for a in pts]
    cases += [(rng.choice([rnd32(rng), rng.randrange(-0x2000, 0x2000)]), rnd_matrix(rng)) for _ in range(count)]
    return [call(fn, f"y{i}", fn, a, IN0, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000)))], look=[("m", IN0, 0x20)])
            for i, (a, m) in enumerate(cases)]


@builder("TransposeMatrix")
def build_transpose(fn, count, rng):
    steps = []
    ms = list(EDGE_MATRICES) + [rnd_matrix(rng) for _ in range(count)]
    for i, m in enumerate(ms):
        mem = CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000))), (OUT, matrix_bytes(rnd_matrix(rng), rnd_trans(rng), rng.randrange(0x10000)))]
        steps.append(call(fn, f"t{i}", fn, IN0, OUT, mem=mem, look=[("o", OUT, 0x20), ("i", IN0, 0x20)]))
        if i % 5 == 0:
            steps.append(call(fn, f"s{i}", fn, IN0, IN0, mem=mem, look=[("i", IN0, 0x20)]))
    return steps


@builder("MulMatrix0")
def build_mul(fn, count, rng):
    steps = []
    pairs = [(a, b) for a in EDGE_MATRICES for b in EDGE_MATRICES] + [(rnd_matrix(rng), rnd_matrix(rng)) for _ in range(count)]
    for i, (a, b) in enumerate(pairs):
        mem = CLEAR + [(IN0, matrix_bytes(a, rnd_trans(rng), rng.randrange(0x10000))), (IN1, matrix_bytes(b, rnd_trans(rng), rng.randrange(0x10000)))]
        steps.append(call(fn, f"m{i}", fn, IN0, IN1, OUT, mem=mem, look=[("o", OUT, 0x20)]))
        if i % 6 == 0:
            steps.append(call(fn, f"a{i}", fn, IN0, IN1, IN0, mem=mem, look=[("o", IN0, 0x20)]))
            steps.append(call(fn, f"b{i}", fn, IN0, IN1, IN1, mem=mem, look=[("o", IN1, 0x20)]))
    return steps


@builder("ApplyMatrix")
def build_apply(fn, count, rng):
    cases = [(m, v) for m in EDGE_MATRICES for v in ((0, 0, 0), (1, 2, 3), (0x7FFF,) * 3, (-0x8000,) * 3, (0x1000, -0x1000, 0))]
    cases += [(rnd_matrix(rng), (rnd16(rng), rnd16(rng), rnd16(rng))) for _ in range(count)]
    return [call(fn, f"a{i}", fn, IN0, IN1, OUT, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000))),
                                                              (IN1, svector_bytes(*v, pad=rng.randrange(0x8000)))], look=[("o", OUT, 0x10)])
            for i, (m, v) in enumerate(cases)]


@builder("ApplyMatrixSV")
def build_apply_sv(fn, count, rng):
    """The halfword result form: the output is looked at for 0x10 bytes (the pad halfword and what follows), and the inputs include values whose
    product overflows 16 bits (to see the saturation or the wrap) and an output that is the input vector."""
    big = ((0x7FFF,) * 3, (-0x8000,) * 3, (0x7FFF, -0x8000, 0x7FFF), (0x4000, 0x4000, 0x4000), (-0x4000, 0x4001, -0x4001))
    cases = [(m, v) for m in EDGE_MATRICES for v in ((0, 0, 0), (1, 2, 3), (0x1000, -0x1000, 0)) + big]
    cases += [(rnd_matrix(rng), (rnd16(rng), rnd16(rng), rnd16(rng))) for _ in range(count)]
    steps = [call(fn, f"s{i}", fn, IN0, IN1, OUT, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000))),
                                                               (IN1, svector_bytes(*v, pad=rng.randrange(0x8000)))], look=[("o", OUT, 0x10)])
             for i, (m, v) in enumerate(cases)]
    for i, (m, v) in enumerate(cases[::7]):       # the output is the input vector
        steps.append(call(fn, f"i{i}", fn, IN0, IN1, IN1, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000))),
                                                                       (IN1, svector_bytes(*v, pad=rng.randrange(0x8000)))], look=[("o", IN1, 0x10)]))
    return steps


@builder("RotMatrixX", "RotMatrixZ")
def build_rotxz(fn, count, rng):
    pts = angle_edges() + [I32_MAX, I32_MIN, I32_MAX - 1023, I32_MIN + 1024, 0x12345, -0x12345, 0x40000000, 0x7FFFF000]
    cases = [(a, ID_M) for a in pts] + [(a, rnd_matrix(rng)) for a in pts]
    cases += [(rng.choice([rnd32(rng), rng.randrange(-0x2000, 0x2000)]), rnd_matrix(rng)) for _ in range(count)]
    return [call(fn, f"x{i}", fn, a, IN0, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000)))], look=[("m", IN0, 0x20)])
            for i, (a, m) in enumerate(cases)]


@builder("MulMatrix")
@builder("MulMatrix2")
def build_mul2(fn, count, rng):
    """Both inputs are looked at after the call (which one the product goes to is part of the measurement), the second also as a
    separate buffer from the first and as the same one."""
    steps = []
    pairs = [(a, b) for a in EDGE_MATRICES for b in EDGE_MATRICES] + [(rnd_matrix(rng), rnd_matrix(rng)) for _ in range(count)]
    for i, (a, b) in enumerate(pairs):
        mem = CLEAR + [(IN0, matrix_bytes(a, rnd_trans(rng), rng.randrange(0x10000))), (IN1, matrix_bytes(b, rnd_trans(rng), rng.randrange(0x10000)))]
        steps.append(call(fn, f"m{i}", fn, IN0, IN1, mem=mem, look=[("a", IN0, 0x20), ("b", IN1, 0x20)]))
        if i % 6 == 0:
            steps.append(call(fn, f"s{i}", fn, IN0, IN0, mem=mem, look=[("a", IN0, 0x20)]))
    return steps


@builder("ApplyMatrixLV")
def build_apply_lv(fn, count, rng):
    big = (0x12345678, 0x1234, I32_MAX, -0x1234, 0x40000, 0x8000, 0x18000, -0x12345678, I32_MIN, 0x7FFF, 0x8000, -0x8000, -0x8001, 0x40000000,
           -0x40000000, 0x3FFFFFFF, -0x3FFFFFFF, 0x40007FFF, -0x40008000)
    cases = [(ID_M, (a, b, c)) for a, b, c in zip(big, big[3:] + big[:3], big[7:] + big[:7])]
    cases += [(m, (0, 0, 0)) for m in EDGE_MATRICES]
    cases += [(rnd_matrix(rng), (rnd32(rng), rnd32(rng), rnd32(rng))) for _ in range(count)]
    return [call(fn, f"v{i}", fn, IN0, IN1, OUT, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000))), (IN1, vector_bytes(*v, rnd32(rng)))],
                 look=[("o", OUT, 0x10)]) for i, (m, v) in enumerate(cases)]


@builder("ScaleMatrix")
def build_scale(fn, count, rng):
    cases = [(m, v) for m in EDGE_MATRICES for v in ((0, 0, 0), (0x1000,) * 3, (0x12345, -0x1000, 1), (I32_MAX, I32_MIN, -1))]
    cases += [(rnd_matrix(rng), (rnd32(rng), rnd32(rng), rnd32(rng))) for _ in range(count)]
    return [call(fn, f"s{i}", fn, IN0, IN1, mem=CLEAR + [(IN0, matrix_bytes(m, rnd_trans(rng), rng.randrange(0x10000))), (IN1, vector_bytes(*v, 0x77))],
                 look=[("m", IN0, 0x20), ("v", IN1, 0x10)]) for i, (m, v) in enumerate(cases)]


@builder("SquareRoot0")
def build_sqrt(fn, count, rng):
    xs = list(range(0, 300)) + [4 ** k + d for k in range(0, 16) for d in (-1, 0, 1) if 4 ** k + d >= 0] + [I32_MAX, I32_MAX - 1, 0x40000000, 0x3FFFFFFF]
    xs += [1000000, 999999, 1000001, 0x7FFFFF, 0x800000, 0xFFFFFF, 0x1000000]
    xs += [rng.randrange(0, 1 << rng.randrange(1, 32)) for _ in range(count)]
    return [call(fn, f"q{i}", fn, x) for i, x in enumerate(xs)]


def build_sqrt_negative(fn, count, rng):
    """Negative inputs (the game's walks reach them through a wrapped position: sums of squares past 2^31). The HLE stops on them until its
    behaviour is derived from these observations; `pc-gtemat` leaves them out (`--stops` of `redux_gtemat.py` runs them in Redux alone)."""
    xs = [-1, -2, -3, -4, -5, -255, -256, -257, -(1 << 15), -(1 << 24), -(1 << 24) - 1, -(1 << 24) + 1, -1000000, -999999, -5241024, -4585670,
          I32_MIN, I32_MIN + 1, I32_MIN + 0x1000000, -0x40000000, -0x3FFFFFFF, -0x7FFFFFFF]
    xs += [-(1 << k) + d for k in range(1, 31) for d in (-1, 0, 1)]
    xs += [-rng.randrange(1, 1 << rng.randrange(1, 32)) for _ in range(count)]
    return [call(fn, f"n{i}", fn, x) for i, x in enumerate(xs)]


STOP_BUILDERS["SquareRoot0"] = build_sqrt_negative


@builder("ratan2")
def build_atan(fn, count, rng):
    pairs = [(y, x) for y in range(-6, 7) for x in range(-6, 7)]
    pairs += [(0, 1), (0, -1), (1, 0), (-1, 0), (0, I32_MAX), (I32_MAX, 0), (0, -I32_MAX), (-I32_MAX, 0), (1000, 0), (0, 1000), (1, I32_MAX), (I32_MAX, 1),
              (I32_MAX, I32_MAX), (-I32_MAX, -I32_MAX), (I32_MIN, I32_MIN), (I32_MIN, 1), (1, I32_MIN), (I32_MIN, -1), (-1, I32_MIN), (I32_MIN, 5),
              (5, I32_MIN), (I32_MIN, I32_MAX), (I32_MAX, I32_MIN), (-5, I32_MIN), (I32_MIN, -5)]
    pairs += [(i, 1024) for i in range(0, 1025)] + [(1024, i) for i in range(1, 1025, 11)] + [(-i, -1024) for i in range(0, 1025, 13)]
    for _ in range(count):
        b1, b2 = rng.randrange(1, 33), rng.randrange(1, 33)
        y, x = rng.randrange(-(1 << (b1 - 1)), 1 << (b1 - 1)), rng.randrange(-(1 << (b2 - 1)), 1 << (b2 - 1))
        if not (y in (0, I32_MIN) and x in (0, I32_MIN)) or (y, x) in ((0, 0), (I32_MIN, I32_MIN)):
            pairs.append((y, x))
    # the range where the original's division changes (its numerator mn << 10 stops fitting 32 bits): max and min of 19 to 24 bits, and the thresholds
    for _ in range(count):
        mx = rng.randrange(1 << 19, 1 << 25)
        mn = rng.randrange(min(1 << rng.randrange(18, 25), mx), mx + 1)
        y, x = (mn, mx) if rng.random() < 0.5 else (mx, mn)
        pairs.append((y * rng.choice((-1, 1)), x * rng.choice((-1, 1))))
    for t in (1 << 20, 1 << 21, (1 << 21) - 1, (1 << 22) - 1, 1 << 22):
        for mx in (t, t + 1, t * 2, t * 2 + 1023, t * 3 // 2):
            pairs += [(t - 1, mx), (t, mx), (t + 1, mx), (mx, t)]
    return [call(fn, f"a{i}", fn, y, x) for i, (y, x) in enumerate(pairs)]


@builder("catan")
def build_catan(fn, count, rng):
    """Every 16-bit input (the ratio is a 4.12 number: -8.0 .. +8.0), then both sides of the table's sum beyond it (the CORDIC saturates; the 32-bit
    wrap-around at the extremes) and random values of every bit length."""
    xs = list(range(-0x8000, 0x8000))
    xs += [I32_MIN, I32_MIN + 1, I32_MAX, I32_MAX - 1, 0x8000, 0x8001, 0xFFFF, 0x10000, 0x10001, -0x8001, -0x10000, -0x10001, 0x3FFFFFFF, -0x40000000,
           0x40000000, 0x7FFFFFF, -0x8000000, 0x1FFFFFFF, -0x20000000]
    xs += [k << s for s in range(16, 31) for k in (1, -1, 3, -3, 5, -5) if I32_MIN <= k << s <= I32_MAX]
    xs += [rng.randrange(-(1 << rng.randrange(1, 32)), 1 << rng.randrange(1, 32)) for _ in range(count * 30)]
    return [call(fn, f"x{i}", fn, x) for i, x in enumerate(xs)]


@builder("ccos")
def build_ccos(fn, count, rng):
    """Three turns of angles (-4096 .. 8191: both signs and past one turn), the 32-bit extremes and random angles of every bit length."""
    xs = list(range(-0x1000, 0x2000))
    xs += [I32_MIN, I32_MIN + 1, I32_MAX, I32_MAX - 1, 0x7FFFF000, 0x7FFFF800, -0x7FFFF000, 0x10000, 0xFFFF, 0x8000, -0x8000, -0x8001, 0x2000, -0x2000]
    xs += [rng.randrange(-(1 << rng.randrange(1, 32)), 1 << rng.randrange(1, 32)) for _ in range(count * 10)]
    return [call(fn, f"a{i}", fn, x) for i, x in enumerate(xs)]


# --- running the tool ------------------------------------------------------------------------------------------------------------

@builder("OuterProduct0")
def build_outer(fn, count, rng):
    edge = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (2, 3, 4), (-2, 3, -4), (0x7FFF, 0x7FFF, 0x7FFF), (-0x8000,) * 3, (0x8000, 0xFFFF, 0x10000),
            (I32_MAX, I32_MIN, -1), (0x12345678, 0x1000, -5)]
    cases = [(a, b) for a in edge for b in edge[:6] + edge[-3:]]
    cases += [(tuple(rnd32(rng) for _ in range(3)), tuple(rnd32(rng) for _ in range(3))) for _ in range(count)]
    return [call(fn, f"o{i}", fn, IN0, IN1, OUT,
                 mem=CLEAR + [(IN0, vector_bytes(*a, rnd32(rng))), (IN1, vector_bytes(*b, rnd32(rng)))], look=[("o", OUT, 0x10), ("a", IN0, 0x10)])
            for i, (a, b) in enumerate(cases)]


@builder("SetRotMatrix", "SetTransMatrix")
def build_set_rt(fn, count, rng):
    """The matrix is loaded into control registers 0..4 (SetRotMatrix) or its translation into 5..7 (SetTransMatrix); the other registers keep the
    fingerprint, so a register the call also touches shows."""
    cases = [(m, (0, 0, 0), 0) for m in EDGE_MATRICES]
    cases += [(ID_M, t, 0) for t in ((1, 2, 3), (-1, -2, -3), (I32_MAX, I32_MIN, -1), (0x7FFF, -0x8000, 0x8000), (0x10000, 0xFFFF, -0x10000))]
    cases += [(rnd_matrix(rng), rnd_trans(rng), rng.randrange(0x10000)) for _ in range(count)]
    return [call(fn, f"m{i}", fn, IN0, mem=CLEAR + [(IN0, matrix_bytes(m, t, pad))]) for i, (m, t, pad) in enumerate(cases)]


def rt_pre(m, t):
    """The control registers 0..4 (RT) and 5..7 (TR) for a matrix and a translation, as the registers hold them."""
    w = [(m[0][0] & 0xFFFF) | ((m[0][1] & 0xFFFF) << 16), (m[0][2] & 0xFFFF) | ((m[1][0] & 0xFFFF) << 16),
         (m[1][1] & 0xFFFF) | ((m[1][2] & 0xFFFF) << 16), (m[2][0] & 0xFFFF) | ((m[2][1] & 0xFFFF) << 16), m[2][2]]
    pre = {C + k: v & 0xFFFFFFFF for k, v in enumerate(w)}
    for k in range(3):
        pre[C + 5 + k] = t[k] & 0xFFFFFFFF
    return pre


@builder("RotTrans")
def build_rottrans(fn, count, rng):
    """RotTrans(v0, v1, flag): the rotation and translation come from the control registers (set per case by `pre`), v0 is a halfword vector,
    v1 gets 32-bit results, *flag a word. Sensible matrices, extremes (the products saturate the 16-bit intermediate and the 32-bit sums
    overflow with a large translation: FLAG bits) and random ones."""
    vs = [(0, 0, 0), (1, 2, 3), (-1, -2, -3), (0x1000, -0x1000, 0), (0x7FFF,) * 3, (-0x8000,) * 3, (0x7FFF, -0x8000, 0x7FFF), (0x4000, -0x4000, 0x1234)]
    ts = [(0, 0, 0), (1, 2, 3), (-100, 200, -300), (0x100000, -0x100000, 0x7FFF), (I32_MAX, I32_MIN, -1), (I32_MAX, I32_MAX, I32_MAX),
          (I32_MIN, I32_MIN, I32_MIN), (0x7FFFFFFF - 0x7FFF * 0x7FFF // 0x1000, 0, 0)]
    cases = [(m, t, v) for m in EDGE_MATRICES for t in ts[:3] for v in vs[:5]]
    cases += [(ID_M, t, v) for t in ts for v in vs]
    cases += [(m, t, v) for m in EDGE_MATRICES[2:4] for t in ts[3:] for v in vs[4:]]
    cases += [(rnd_matrix(rng), rnd_trans(rng), tuple(rnd16(rng) for _ in range(3))) for _ in range(count)]
    return [call(fn, f"r{i}", fn, IN0, OUT, IN2, pre=rt_pre(m, t),
                 mem=CLEAR + [(IN0, svector_bytes(*v, pad=rng.randrange(0x8000))), (OUT, vector_bytes(*[rnd32(rng) for _ in range(4)])), (IN2, b"\xA5\xA5\xA5\xA5")],
                 look=[("o", OUT, 0x10), ("f", IN2, 4), ("i", IN0, 8)]) for i, (m, t, v) in enumerate(cases)]


@builder("OuterProduct12")
def build_outer12(fn, count, rng):
    """As OuterProduct0 (the same vectors in, the three results out); the shifted form may saturate or wrap differently, so the products are
    chosen around 2**12 and 2**15 as well."""
    edge = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (2, 3, 4), (-2, 3, -4), (0x7FFF, 0x7FFF, 0x7FFF), (-0x8000,) * 3, (0x8000, 0xFFFF, 0x10000),
            (I32_MAX, I32_MIN, -1), (0x12345678, 0x1000, -5), (0x1000, 0x1000, 0x1000), (0x1000, -0x1000, 0x800), (0x4000, 0x4000, -0x4000),
            (0xFFF, 0x1001, 0x1FFF), (-0xFFF, -0x1001, 1), (0x2000, -0x7FFF, 0x6000)]
    cases = [(a, b) for a in edge for b in edge]
    cases += [(tuple(rnd32(rng) for _ in range(3)), tuple(rnd32(rng) for _ in range(3))) for _ in range(count)]
    cases += [(tuple(rnd16(rng) for _ in range(3)), tuple(rnd16(rng) for _ in range(3))) for _ in range(count)]
    return [call(fn, f"o{i}", fn, IN0, IN1, OUT,
                 mem=CLEAR + [(IN0, vector_bytes(*a, rnd32(rng))), (IN1, vector_bytes(*b, rnd32(rng)))], look=[("o", OUT, 0x10), ("a", IN0, 0x10)])
            for i, (a, b) in enumerate(cases)]


@builder("NormalColorCol")
def build_nccol(fn, count, rng):
    """Light matrix (8..12), colour matrix (16..20) and back colour (13..15) are set per case: sensible 4.12 values, extremes, or the fingerprint."""
    def regs(kind):
        pre = {}
        if kind == 0:
            return pre
        for base in (8, 16):
            for k in range(5):
                a = rng.randrange(-0x1000, 0x1001) if kind == 1 else rnd16(rng)
                b = rng.randrange(-0x1000, 0x1001) if kind == 1 else rnd16(rng)
                pre[C + base + k] = (a & 0xFFFF) | ((b & 0xFFFF) << 16) if k < 4 else a
        for k in range(3):
            pre[C + 13 + k] = rng.randrange(0, 0x2000) if kind == 1 else rnd32(rng)
        return pre

    cases = []
    for i in range(count + 40):
        kind = i % 3 if i >= 12 else 1 if i >= 6 else 0
        normal = ((0, 0x1000, 0), (0x1000, 0, 0), (0, 0, 0x1000), (0, 0, 0), (0x7FFF, 0x7FFF, 0x7FFF), (-0x8000,) * 3)[i] if i < 6 else \
            tuple(rng.choice([rnd16(rng), rng.randrange(-0x1000, 0x1001)]) for _ in range(3))
        colour = (rng.randrange(256), rng.randrange(256), rng.randrange(256), rng.randrange(256))
        cases.append((kind, normal, colour))
    out = []
    for i, (kind, n, c) in enumerate(cases):
        out.append(call(fn, f"n{i}", fn, IN0, IN1, OUT, pre=regs(kind),
                        mem=CLEAR + [(IN0, svector_bytes(*n, rng.randrange(0x8000))), (IN1, bytes(c)), (OUT, bytes([0xA5] * 8))],
                        look=[("o", OUT, 8), ("c", IN1, 4)]))
    return out


def wrapped_sum(v):
    return sum(s16(c) ** 2 for c in v)


def vector_for_idx(idx):
    """A vector whose sum of squares lies in [idx << 22, (idx + 1) << 22), so that VectorNormal's table index is idx."""
    lo, hi = idx << 22, (idx + 1) << 22
    a = math.isqrt(lo)
    b = math.isqrt(lo - a * a) + 1
    assert lo <= a * a + b * b < hi
    return (a, b, 0)


@builder("VectorNormal", "VectorNormalS")
def build_vnorm(fn, count, rng):
    """No vector whose wrapped sum of squares is 0 (the original does not return) or reaches 2**31 (an overflow trap)."""
    def ok(v):
        return 0 < wrapped_sum(v) < 1 << 31

    vecs = [(1, 0, 0), (0, 0, 1), (3, 4, 0), (1, 1, 1), (100, 200, 300), (-100, 200, -300), (0x1000, 0, 0), (5, 0, 0), (32767, 32767, 1), (32767, 32767, 0),
            (-32768, 0, 0), (46340, 0, 0), (0, 0, -32768), (0x10001, 0, 0), (-0x10001, 0x20002, 0x30003), (38624, 16281, -15134), (0x7FFFFFFF, 1, 2)]
    vecs += [vector_for_idx(i) for i in range(64, 256)]
    vecs += [(-a, b, -c) for a, b, c in (vector_for_idx(i) for i in range(64, 256, 5))]
    vecs += [(0, vector_for_idx(i)[1], vector_for_idx(i)[0]) for i in range(64, 256, 7)]
    for _ in range(count):
        bits = rng.randrange(1, 33)
        vecs.append(tuple(rng.randrange(-(1 << (bits - 1)), 1 << (bits - 1)) for _ in range(3)))
    for _ in range(count // 2):
        bits = rng.randrange(1, 17)
        vecs.append(tuple(rng.randrange(-(1 << bits), 1 << bits) for _ in range(3)))
    vecs = [v for v in vecs if ok(v)]
    return [call(fn, f"v{i}", fn, IN0, OUT, mem=CLEAR + [(IN0, vector_bytes(*v, rnd32(rng)))], look=[("o", OUT, 0x10), ("i", IN0, 0x10)])
            for i, v in enumerate(vecs)]


def universe_check(steps):
    bad = sorted({st["fn"] for st in steps if st["fn"] not in FUNCTIONS})
    if bad:
        raise SetupError("not a known function: " + ", ".join(bad))


def run(steps, out, redux, timeout, log=None):
    """Runs the plan; writes gtemat.log and gtemat.bios (`bios <identity>` from Redux's own start-up lines: gtemat.log is parsed strictly, so
    the BIOS has a file of its own; both kept for a failed run too) under `out`, and only for a good run replay.in, redux.out and redux.bios
    (the BIOS of that recording: a failed run never replaces it, so an older recording keeps the identity it was measured on).
    Returns (ok, message, logs, bios)."""
    redux = Path(redux).resolve()
    if not redux.is_file():
        raise SetupError(f"no Redux binary (make redux): {redux}")
    if not LUA.is_file():
        raise SetupError(f"no probe script: {LUA}")
    # every path this run writes is judged here, before the first directory is created, file written or subprocess started
    pre = buildpath.Preflight(under_build, SetupError)
    out = pre.dir(out, "--out")
    dests = {n: pre.file(out / n, n) for n in ("gtemat.log", "gtemat.bios", "replay.in", "redux.out", "redux.bios")}
    if log:
        log = pre.file(log, "--log")
        clash = sorted(n for n, d in dests.items() if d == log)
        if clash:       # --log is published after the sidecars: it would overwrite the record of the same name (even a good older recording's BIOS)
            raise SetupError(f"--log {log} is one of the files this run writes ({clash[0]}); give it another name")
    parent = pre.scratch(SCRATCH_PARENT)
    universe_check(steps)
    try:
        out.mkdir(parents=True, exist_ok=True)
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-gtemat-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    try:
        ok, msg, logs, raw, bios = run_plan(redux, steps, work, timeout, log=work / "redux.log")
        write_output(dests["gtemat.log"], raw, "the final log")
        write_output(dests["gtemat.bios"], smoke.bios_record(bios), "gtemat.bios")
        if log:
            rl = work / "redux.log"
            write_output(log, rl.read_text(errors="replace") if rl.is_file() else "", "--log")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    if ok:
        write_output(dests["replay.in"], replay_in(steps), "replay.in")
        write_output(dests["redux.out"], result_text(logs, steps), "redux.out")
        write_output(dests["redux.bios"], smoke.bios_record(bios), "redux.bios")
    return ok, msg, logs, bios


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--only", nargs="+", metavar="FUNCTION", help="run only these functions' cases")
    ap.add_argument("--count", type=int, default=300, help="random cases per function (default 300)")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--out", default=str(DEFAULT_OUT))
    ap.add_argument("--timeout", type=float, default=600.0)
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--list", action="store_true", help="print the plan's cases and exit (no Redux)")
    ap.add_argument("--stops", action="store_true", help="also plan the inputs the PC HLE stops on (SquareRoot0 of a negative number): Redux observations only")
    args = ap.parse_args(argv)
    try:
        steps = make_steps(set(args.only) if args.only else None, args.count, args.seed, args.stops)
        if args.list:
            cases = {}
            for st in steps:
                cases.setdefault((st["fn"], st["case"]), 0)
                cases[(st["fn"], st["case"])] += 1
            for (fn, case), n in cases.items():
                print(f"{fn:16s} {case:28s} {n} step(s)")
            print(f"{len(steps)} steps")
            return 0
        with smoke.terminate_guard() as guard:
            ok, msg, logs, bios = run(steps, args.out, args.redux, args.timeout, args.log)
            guard.check()
        print(f"== gtemat: {'PASS' if ok else 'FAIL'}: {msg} ({smoke.bios_text(bios)})")
        return 0 if ok else 1
    except SetupError as e:
        print(f"redux_gtemat: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_gtemat: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_gtemat: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
