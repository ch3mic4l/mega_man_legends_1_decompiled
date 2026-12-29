#!/usr/bin/env python3
"""Measure the original libgpu in PCSX-Redux (docs/pc-port/libgpu-hle.md, "libgpu HLE"; M6 task 5, part 3b).

    .venv/bin/python tools/pc/redux_libgpu.py [--exe main|logo ...] [--out build/pc/libgpu] [--only SUBSTRING ...]
                                              [--timeout 300] [--redux PATH] [--list]

The library is a black box here: a stub of ours (tools/pc/redux/libgpu_stub.S, assembled under build/) is put into RAM
after the game's own crt0 has run (`-exe` of the built LOGO.EXE or ROCK_NEO.EXE, byte-identical to the originals), and
calls the game's own library functions with chosen arguments. redux/libgpu_probe.lua records, per call, the GP0/GP1 port
stores, the DMA channel 2/6 register stores and the linked list a started channel 2 walks, the return value, and the
memory the case asked to see. This tool prints those facts (words, offsets, values) and keeps the raw log under --out, with the BIOS Redux says it loaded (`<exe>.bios`).
Nothing is read from the library's code, and nothing the tool writes leaves build/.

A wait for DMA channels 2/6 that expires fails the run (the next steps would start on a busy DMA); a step marked `nowait`
skips the wait on purpose and is not affected. The stub's reads of the two CHCR registers are counted by the probe (a Read
breakpoint on 0x1F8010A8 / 0x1F8010E8), so a stub that polled the wrong address fails too.

Exit status: 0 the run completed, 1 the run failed (a CPU exception, a timeout, a Lua error, an expired DMA wait), 2 setup
error (a missing tool or file, an unusable --out or scratch directory), 128+n a terminating signal n.
"""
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
import psxexe  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
LUA = ROOT / "redux" / "libgpu_probe.lua"
STUB_S = ROOT / "tools" / "pc" / "redux" / "libgpu_stub.S"
STUB_LD = ROOT / "tools" / "pc" / "redux" / "libgpu_stub.ld"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "libgpu"
SCRATCH_PARENT = BUILD / "pc" / "libgpu-work"

# the EXE under test: (built EXE, its ELF, the function crt0 calls, where the stub takes over)
EXES = {
    "main": (BUILD / "us" / "ROCK_NEO.EXE", BUILD / "us" / "main.elf", "Game_run_frame_loop"),
    "logo": (BUILD / "us" / "SLUS_006.03", BUILD / "us" / "logo.elf", "Logo_main"),
}
STUB_SYMBOLS = ("mailbox", "_start", "sync_point", "call_point", "ret_point", "idle_point", "finished_spin")
# the part of RAM the cases use for buffers: below the stub (0x801E0000), above anything crt0 and the libraries use
DATA = 0x801C0000


CHCR_BUSY = 0x01000000          # DMA CHCR bit 24
BUSY_CONTROL = "dma-duration"   # the case whose DrawOTag leaves DMA2 busy and then waits it out: the probe's own check of the stub's polling


class SetupError(Exception):
    pass


# --- the log -------------------------------------------------------------------------------------------------------

class StepLog:
    """One step of a plan as the probe logged it. `events` is [(where, kind, payload)] with where 'in' (inside the call) or
    'after' (after it returned); kind gp0 / gp1 (payload: the word as hex text or '?'), dmareg ('<ch> <reg> <word>'), list
    ('<ch> <madr> <n> <packets..>') or block; the fourth member is the CPU's pc at the store (None for list/block), the fifth
    the CPU cycle counter at it (None where the log has none). `entry` is (DMA2 CHCR, DMA6 CHCR, counter) as the stub read
    them just before the call, `ret_at` the counter at the return, `chcr` the rest of the stub's controller reads (a dict:
    ret2, ret6, poll1, polls, reads2, reads6, t) and `idle_t` the counter when the step went idle."""

    def __init__(self, case, tag, fn, args):
        self.case, self.tag, self.fn, self.args = case, tag, fn, args
        self.events = []
        self.ret = None
        self.cycles = None
        self.ret_at = None
        self.entry = None
        self.chcr = None
        self.mem = {}
        self.gave_up = None

    def words(self, kind, where=None):
        return [p for w, k, p, _, _ in self.events if k == kind and (where is None or w == where)]

    def dma_starts(self, ch=2):
        """The counter at each CPU store to `ch`'s CHCR that started a transfer (bit 24 set), in order."""
        out = []
        for _, k, p, _, t in self.events:
            if k == "dmareg":
                c, reg, word = p.split()
                if int(c) == ch and reg == "chcr" and word != "?" and int(word, 16) & 0x01000000:
                    out.append(t)
        return out


def parse_log(text):
    """[StepLog] from the probe's log text; ValueError on a line it does not know (a changed log format is an error, not
    something to skip)."""
    steps, case, cur, after = [], None, None, False
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        kind, _, rest = line.partition(" ")
        if kind == "case":
            case = rest
        elif kind == "step":
            m = re.fullmatch(r"(\S+) fn=([0-9a-f]{8}) args=((?:[0-9a-f]{8},){5}[0-9a-f]{8})", rest)
            if not m:
                raise ValueError(f"bad step line: {line!r}")
            cur = StepLog(case, m.group(1), int(m.group(2), 16), [int(a, 16) for a in m.group(3).split(",")])
            steps.append(cur)
            after = False
        elif kind in ("gp0", "gp1", "dmareg", "list", "block", "memw"):
            if cur is None:
                raise ValueError(f"{kind} outside a step: {line!r}")
            m = re.fullmatch(r"(.*?)(?: pc=([0-9a-f]{8}))?(?: t=(\d+))?", rest)
            payload, pc = m.group(1), int(m.group(2), 16) if m.group(2) else None
            if kind in ("gp0", "gp1", "dmareg", "memw") and pc is None:
                raise ValueError(f"{kind} line without pc: {line!r}")
            if kind == "dmareg" and m.group(3) is None:
                raise ValueError(f"dmareg line without a counter: {line!r}")
            cur.events.append(("after" if after else "in", kind, payload, pc, int(m.group(3)) if m.group(3) else None))
        elif kind == "ret":
            m = re.fullmatch(r"([0-9a-f]{8}) cycles=(-?\d+)(?: at=(\d+))?", rest)
            if cur is None or cur.ret is not None or not m:
                raise ValueError(f"bad ret line: {line!r}")
            cur.ret, cur.cycles = int(m.group(1), 16), int(m.group(2))
            cur.ret_at = int(m.group(3)) if m.group(3) else None
            after = True
        elif kind == "entry":
            m = re.fullmatch(r"([0-9a-f]{8}) ([0-9a-f]{8}) t=(\d+)", rest)
            if cur is None or cur.entry is not None or not m:
                raise ValueError(f"bad entry line: {line!r}")
            cur.entry = (int(m.group(1), 16), int(m.group(2), 16), int(m.group(3)))
        elif kind == "chcr":
            m = re.fullmatch(r"ret=([0-9a-f]{8}),([0-9a-f]{8}) poll1=([0-9a-f]{8}) polls=(\d+) reads=(\d+),(\d+) t=(\d+)", rest)
            if cur is None or cur.chcr is not None or not m:
                raise ValueError(f"bad chcr line: {line!r}")
            cur.chcr = dict(ret2=int(m.group(1), 16), ret6=int(m.group(2), 16), poll1=int(m.group(3), 16), polls=int(m.group(4)),
                            reads2=int(m.group(5)), reads6=int(m.group(6)), t=int(m.group(7)))
        elif kind == "mem":
            m = re.fullmatch(r"(\S+) ([0-9a-f]{8}) ((?:[0-9a-f]{2})*)", rest)
            if not m or cur is None:
                raise ValueError(f"bad mem line: {line!r}")
            cur.mem[m.group(1)] = (int(m.group(2), 16), bytes.fromhex(m.group(3)))
        elif kind == "idle":
            m = re.fullmatch(r"gave_up=([01])", rest)
            if not m or cur is None:
                raise ValueError(f"bad idle line: {line!r}")
            cur.gave_up = int(m.group(1))
        elif kind == "done":
            pass
        else:
            raise ValueError(f"unknown log line: {line!r}")
    return steps


# --- building and running ------------------------------------------------------------------------------------------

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
    """The Lua chunk the probe reads: stub image and symbols, the hook address, the log path and the steps (dicts with
    case, tag, fn, args, delay, pre [(addr, bytes)], look [(tag, addr, len)])."""
    out = ["return {",
           f"  stub = {lua_string(flat)}, load = {syms['load']}, start = {syms['_start']}, mailbox = {syms['mailbox']},",
           f"  sync_point = {syms['sync_point']}, call_point = {syms['call_point']}, ret_point = {syms['ret_point']}, idle_point = {syms['idle_point']},",
           f"  finished_spin = {syms['finished_spin']}, hook = {hook}, log = {lua_string(log_path)},",
           "  steps = {"]
    for st in steps:
        pre = ", ".join(f"{{addr = {a}, hex = {lua_string(bytes(b).hex())}}}" for a, b in st.get("pre", ()))
        look = ", ".join(f"{{tag = {lua_string(t)}, addr = {a}, len = {n}, indirect = {'true' if ind else 'false'}}}"
                         for t, a, n, *rest in st.get("look", ()) for ind in [bool(rest and rest[0])])
        watch = ", ".join(str(a) for a in st.get("watch", ()))
        args = ", ".join(str(a & 0xFFFFFFFF) for a in st.get("args", ()))
        out.append(f"    {{case = {lua_string(st['case'])}, tag = {lua_string(st['tag'])}, fn = {st['fn']}, "
                   f"args = {{{args}}}, delay = {st.get('delay', 0)}, nowait = {'true' if st.get('nowait') else 'false'}, pre = {{{pre}}}, watch = {{{watch}}}, look = {{{look}}}}},")
    out += ["  },", "}", ""]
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


def run_plan(redux, exe_key, steps, work, timeout, log=None):
    """Run `steps` (built by `make_steps`, whose `fn` fields are symbol names) against the EXE `exe_key`. Returns
    (ok, message, [StepLog], the BIOS Redux says it loaded)."""
    try:
        return _run_plan(redux, exe_key, steps, work, timeout, log)
    except OSError as e:
        raise SetupError(f"{e.filename or work}: {e.strerror or e}") from e
    except smoke.SetupError as e:
        raise SetupError(str(e)) from e


def check_log(logs, planned):
    """The failure the parsed log shows, or None: an expired DMA wait (a step marked nowait never waits), the stub's CHCR reads not
    matching its poll count (the wait loop read some other address), a step missing."""
    for st in logs:
        c = st.chcr
        if st.gave_up:
            return f"case {st.case} step {st.tag}: the wait for DMA 2/6 expired (a channel was still busy after {c['polls'] if c else '?'} polls)"
        if c is not None and not (c["reads2"] == c["reads6"] == 2 + c["polls"]):
            return (f"case {st.case} step {st.tag}: the stub made {c['reads2']} / {c['reads6']} CPU reads of DMA2 / DMA6 CHCR, "
                    f"expected {2 + c['polls']} each")
        if st.case == BUSY_CONTROL and not (c is not None and c["ret2"] & CHCR_BUSY and c["poll1"] & CHCR_BUSY and c["polls"] > 1):
            return (f"case {st.case} step {st.tag}: the stub did not see DMA2 CHCR go busy and then idle (after the call "
                    f"{c['ret2']:08x}, first poll {c['poll1']:08x}, {c['polls']} poll(s)): its reads of the controller are not working"
                    if c is not None else f"case {st.case} step {st.tag}: no controller state logged")
    return None


def _run_plan(redux, exe_key, steps, work, timeout, log):
    exe, elf, hook_name = EXES[exe_key]
    for p in (exe, elf):
        if not p.is_file():
            raise SetupError(f"{p} is missing: run `make` first")
    symbols = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    if hook_name not in symbols:
        raise SetupError(f"{elf}: no symbol {hook_name}")
    resolved = []
    for st in steps:
        st = dict(st)
        if st.get("exes") and exe_key not in st["exes"]:
            continue
        if isinstance(st["fn"], str):
            if st["fn"] not in symbols:
                raise SetupError(f"{elf}: no symbol {st['fn']}")
            st["fn"] = symbols[st["fn"]]
        resolved.append(st)
    flat, syms = build_stub(work)
    probe_log = work / "probe.log"
    (work / "plan.lua").write_text(plan_lua(flat, syms, symbols[hook_name], probe_log, resolved))
    result = work / "result.txt"
    env = dict(os.environ, MML_LIBGPU_PLAN=str(work / "plan.lua"), MML_LIBGPU_RESULT=str(result))
    cmd = redux_command(redux, exe, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, log=log)
    bios = run.bios
    text = result.read_text().strip() if result.is_file() else ""
    logs = parse_log(probe_log.read_text()) if probe_log.is_file() else []
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", logs, bios
    bad = check_log(logs, resolved)
    if bad:
        return False, bad, logs, bios
    if text.startswith("PASS") and run.returncode == 0:
        if len(logs) != len(resolved):
            return False, f"the probe said {text} but logged {len(logs)} of {len(resolved)} steps", logs, bios
        return True, text, logs, bios
    if run.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s after {len(logs)} of {len(resolved)} steps ({text or 'no result'})", logs, bios
    return False, f"Redux stopped after {len(logs)} of {len(resolved)} steps (status {run.returncode}): {text or 'no result'}", logs, bios


# --- the cases -----------------------------------------------------------------------------------------------------

FILL = 0xA5


def fill(addr, n, byte=FILL):
    return (addr, bytes([byte]) * n)


def le32(*words):
    return b"".join(struct.pack("<I", w & 0xFFFFFFFF) for w in words)


def call(case, tag, fn, *args, delay=0, nowait=False, pre=(), look=(), watch=(), exes=None):
    tag = re.sub(r"[\s()]", "", tag)
    return dict(case=case, tag=tag, fn=fn, args=list(args), delay=delay, nowait=nowait, pre=list(pre), look=list(look), watch=list(watch), exes=exes)


ENV = DATA            # a DRAWENV / DISPENV scratch buffer (128 bytes)
OT = DATA + 0x1000    # an ordering table
PRIM = DATA + 0x2000  # primitives
BUF = DATA + 0x4000   # image data
OT2 = DATA + 0x3000   # a second small ordering table (the queue case)
LISTA = DATA + 0x8000  # the long list of the busy-DMA cases (LONG_N * 8 bytes)
LONG_N = 4000


def s16(v):
    """`v` as the s16 a game's RECT field would hold (wrapped)."""
    return ((v + 0x8000) & 0xFFFF) - 0x8000


def draw_env(clip=(0, 0, 320, 240), ofs=(0, 0), tw=(0, 0, 0, 0), tpage=0x0A, dtd=1, dfe=1, isbg=0, rgb=(0, 0, 0)):
    """The first 0x1C bytes of a DRAWENV as the byte probes found them: clip, ofs, tw (RECTs of s16), tpage u16, dtd, dfe,
    isbg, r0, g0, b0 (u8)."""
    return struct.pack("<4h2h4hH6B", *map(s16, clip), *map(s16, ofs), *map(s16, tw), tpage, dtd, dfe, isbg, *rgb)


def disp_env(disp=(0, 0, 320, 240), screen=(0, 0, 0, 0), isinter=0, isrgb24=0):
    """A DISPENV (20 bytes): disp and screen RECTs, isinter, isrgb24, two padding bytes."""
    return struct.pack("<4h4h4B", *map(s16, disp), *map(s16, screen), isinter, isrgb24, 0, 0)


def put_draw(case, tag, image, **kw):
    """PutDrawEnv on `image` (the environment's first bytes); the rest of the 128-byte buffer is 0xA5 so what the call writes
    into dr_env shows."""
    return call(case, tag, "PutDrawEnv", ENV, pre=[fill(ENV, 128), (ENV, image)], look=[("env", ENV, 0x5C)], **kw)


SENTINEL_DISP = struct.pack("<4h4h4B", 0, 0, 640, 480, 3, 5, 50, 60, 1, 1, 0, 0)


def put_disp(case, tag, image, **kw):
    """PutDispEnv on `image`, after a PutDispEnv of a sentinel environment that differs from any case in every GP1 value:
    the library sends GP1(06h), (07h) and (08h) only when their value changed since its last PutDispEnv, so without
    the sentinel a step would show only what differs from the step before."""
    return [call(case, "sentinel-" + tag, "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, SENTINEL_DISP)]),
            call(case, tag, "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, image)], look=[("env", ENV, 0x14)], **kw)]


def rect_bytes(x, y, w, h):
    return struct.pack("<4h", x, y, w, h)


def tile_ot(n, base=OT):
    """An ordering-table-like chain of `n` one-word packets (GP0 E1h words) starting at `base`; the last one ends the chain.
    Returns the pre-writes."""
    data = b""   # each packet is 2 words: header and the E1h word; the link of packet i points at packet i + 1
    for i in range(n):
        link = (base + 8 * (i + 1)) & 0xFFFFFF if i < n - 1 else 0xFFFFFF
        data += struct.pack("<II", (1 << 24) | link, 0xE1000608 + (i & 7))
    return [(base, data)]


def make_steps():
    steps = [call("init", "ResetGraph(0)", "ResetGraph", 0, delay=200000)]
    # --- SetDef*Env: the defaults and the memory image, over a buffer filled with 0xA5 so an untouched byte shows
    for x, y, w, h in [(0x11, 0x22, 0x133, 0x44), (0, 0, 320, 240), (0, 240, 320, 240), (0, 0, 640, 480), (0, 0, 256, 256),
                       (0, 0, 256, 257), (-5, -7, 320, 240), (0, 0, 0, 0), (0x1234, 0x2345, 0x3456, 0x4567), (0, 0, 320, -1),
                       (0, 0, 320, 0x8000), (0, 0, 320, 255), (0, 0, 320, 0x100), (0, 0, 70000, 70000)]:
        steps.append(call("setdef-draw", f"draw-{x}-{y}-{w}-{h}", "SetDefDrawEnv", ENV, x, y, w, h,
                          pre=[fill(ENV, 128)], look=[("env", ENV, 128)]))
        steps.append(call("setdef-disp", f"disp-{x}-{y}-{w}-{h}", "SetDefDispEnv", ENV, x, y, w, h,
                          pre=[fill(ENV, 128)], look=[("env", ENV, 128)]))
    # --- byte probes: a default environment with one byte set to 0x15 (and, for the flag bytes, the others to 0)
    steps.append(call("put-draw-base", "base", "SetDefDrawEnv", ENV, 0, 0, 320, 240, pre=[fill(ENV, 128)]))
    steps.append(call("put-draw-base", "put-base", "PutDrawEnv", ENV, look=[("env", ENV, 0x5C)]))
    for k in range(0x1C):
        steps.append(put_draw("put-draw-byte", f"byte-{k:02x}", draw_env()[:k] + b"\x15" + draw_env()[k + 1:]))
    for k in (0x16, 0x17):
        steps.append(put_draw("put-draw-byte", f"zero-{k:02x}", draw_env()[:k] + b"\x00" + draw_env()[k + 1:]))
    for k in (0x19, 0x1A, 0x1B):
        img = bytearray(draw_env(isbg=1))
        img[k] = 0x15
        steps.append(put_draw("put-draw-byte", f"isbg-byte-{k:02x}", bytes(img)))
    steps.append(call("put-disp-base", "base", "SetDefDispEnv", ENV, 0, 0, 320, 240, pre=[fill(ENV, 128)]))
    steps.append(call("put-disp-base", "put-base", "PutDispEnv", ENV, look=[("env", ENV, 0x14)]))
    for k in range(0x14):
        steps += (put_disp("put-disp-byte", f"byte-{k:02x}", disp_env()[:k] + b"\x15" + disp_env()[k + 1:]))
    # --- PutDrawEnv, structured
    steps.append(put_draw("put-draw", "distinct", draw_env((0x11, 0x22, 0x133, 0x44), (0x123, 0x145), (8, 16, 32, 64), 0x0A,
                                                           0, 0, 1, (0x12, 0x34, 0x56))))
    steps.append(put_draw("put-draw", "distinct-nobg", draw_env((0x11, 0x22, 0x133, 0x44), (0x123, 0x145), (8, 16, 32, 64), 0x0A,
                                                                0, 0, 0, (0x12, 0x34, 0x56))))
    for dtd, dfe in [(0, 0), (0, 1), (1, 0), (1, 1), (2, 3), (255, 255)]:
        steps.append(put_draw("put-draw-flags", f"dtd{dtd}-dfe{dfe}", draw_env(dtd=dtd, dfe=dfe)))
    for tp in (0x0000, 0x01FF, 0x0200, 0x0400, 0x0800, 0x1000, 0x2000, 0x5FF, 0xFFFF):
        steps.append(put_draw("put-draw-tpage", f"tpage-{tp:04x}", draw_env(tpage=tp, dtd=0, dfe=0)))
    for tw in [(0, 0, 0, 0), (32, 64, 64, 128), (8, 8, 8, 8), (0, 0, 256, 256), (0, 0, 255, 255), (0, 0, 21, 21), (5, 3, 16, 16),
               (0x120, 0x130, 16, 16), (0, 0, 16, 0), (0, 0, 0, 16), (248, 248, 8, 8), (0, 0, 1, 1), (0, 0, 2, 2), (0, 0, 129, 129),
               (-8, -16, 32, 32), (0, 0, -16, -16)]:
        steps.append(put_draw("put-draw-tw", "tw-%d-%d-%d-%d" % tw, draw_env(tw=tw)))
    for clip in [(-5, -7, 10, 10), (0, 0, 2000, 1000), (0, 0, 0, 0), (1020, 508, 10, 10), (0, 0, 1024, 512), (-1, -1, 1, 1),
                 (100, 100, -50, -50), (0x400, 0x200, 10, 10), (0, 0, 1, 1)]:
        steps.append(put_draw("put-draw-clip", "clip-%d-%d-%d-%d" % clip, draw_env(clip=clip)))
    for ofs in [(-5, -7), (0x7FF, 0x7FF), (0x800, 0x800), (1023, 511), (-1024, -1024), (-1, -1)]:
        steps.append(put_draw("put-draw-ofs", "ofs-%d-%d" % ofs, draw_env(ofs=ofs)))
    for clip in [(0, 0, 320, 240), (0x11, 0x22, 0x133, 0x44), (-5, -7, 100, 100), (0, 0, 2000, 1000), (0, 0, 0, 0)]:
        steps.append(put_draw("put-draw-bg", "bg-%d-%d-%d-%d" % clip, draw_env(clip=clip, isbg=1, rgb=(0x12, 0x34, 0x56))))
    for clip in [(16, 0, 320, 240), (1, 0, 320, 240), (0, 0, 321, 240), (0, 0, 319, 240), (0, 1, 320, 240), (0, 0, 320, 241),
                 (16, 16, 16, 16), (15, 0, 16, 16), (0, 0, 16, 1), (0, 0, 15, 15), (32, 32, 48, 3), (1008, 0, 16, 16),
                 (1008, 496, 16, 16), (0, 0, 1024, 512), (0, 0, 1024, 511), (0, 0, 1023, 511), (0, 0, 1022, 510), (-16, 0, 32, 16),
                 (0, -16, 32, 16), (0, 0, 17, 17), (0, 0, 32, 17), (5, 6, 7, 8), (0, 0, 0, 10), (0, 0, 10, 0), (0, 0, -16, 16),
                 (0, 0, 16, -16), (0, 0, 1040, 16), (0, 0, 16, 600), (512, 256, 512, 256), (512, 256, 600, 300)]:
        steps.append(put_draw("put-draw-bg2", "bg-%d-%d-%d-%d" % clip, draw_env(clip=clip, isbg=1, rgb=(0x12, 0x34, 0x56))))
    for w in (0, 1, 8, 15, 16, 17, 32, 48, 63, 64, 65, 96, 128, 192, 256, 320, 384, 512, 640, 1000, 1023, 1024, 1025, 2048, 4096, 65535,
              -1, -16, -32, -64, -320, -1024, 0x7FF0, 0x8000, 0x8010):
        steps.append(put_draw("put-draw-bg-w", f"w{w}", draw_env(clip=(0, 0, w, 240), isbg=1, rgb=(0x12, 0x34, 0x56))))
    for x in (0, 1, 8, 15, 16, 17, 32, 48, 63, 64, 65, 128, 256, 512, 1008, 1023, 1024, 2048, -1, -16, -64):
        steps.append(put_draw("put-draw-bg-x", f"x{x}", draw_env(clip=(x, 0, 320, 240), isbg=1, rgb=(0x12, 0x34, 0x56))))
    for h in (0, 1, 15, 16, 17, 240, 256, 480, 511, 512, 513, 1024, -1, -16):
        steps.append(put_draw("put-draw-bg-h", f"h{h}", draw_env(clip=(0, 0, 320, h), isbg=1, rgb=(0x12, 0x34, 0x56))))
    for y in (0, 1, 15, 16, 240, 256, 480, 511, 512, 1024, -1, -16):
        steps.append(put_draw("put-draw-bg-y", f"y{y}", draw_env(clip=(0, y, 320, 240), isbg=1, rgb=(0x12, 0x34, 0x56))))
    # background kind and position with a drawing offset: does the kind follow clip.x or clip.x - ofs.x, which position does a fill take
    for x in (0, 16, 64, 128):
        for ofs in ((0, 0), (16, 0), (64, 0), (5, 0), (0, 7), (64, 64), (-64, 0), (100, 50)):
            steps.append(put_draw("put-draw-bg-ofs", f"x{x}-ofs{ofs[0]}_{ofs[1]}",
                                  draw_env(clip=(x, 8, 64, 16), ofs=ofs, isbg=1, rgb=(0x12, 0x34, 0x56))))
    for y in (0, 3, 64):
        for ofs in ((0, 0), (0, 64), (0, 3)):
            steps.append(put_draw("put-draw-bg-ofsy", f"y{y}-ofs{ofs[0]}_{ofs[1]}",
                                  draw_env(clip=(0, y, 64, 16), ofs=ofs, isbg=1, rgb=(0x12, 0x34, 0x56))))
    for x, w in [(16, 16), (16, 32), (16, 64), (32, 64), (48, 64), (64, 64), (64, 320), (128, 128), (256, 256), (512, 512), (256, 320),
                 (0, 64), (0, 128), (0, 256), (0, 1024), (512, 1024), (-16, 16), (-16, 32), (32, 32), (48, 48), (48, 16)]:
        steps.append(put_draw("put-draw-bg-xw", f"x{x}-w{w}", draw_env(clip=(x, 0, w, 16), isbg=1, rgb=(0x12, 0x34, 0x56))))
    steps.append(put_draw("put-draw-bg", "bg-flag-0x15-dfe0", draw_env(isbg=0x15, dfe=0, rgb=(1, 2, 3))))
    # --- PutDispEnv, structured
    for w in (0, 1, 200, 255, 256, 257, 319, 320, 321, 367, 368, 369, 383, 384, 385, 511, 512, 513, 639, 640, 641, 1024):
        for screen in [(0, 0, 0, 0), (0, 0, 256, 240), (4, 8, 248, 224), (0, 0, 320, 240), (0, 0, 128, 120)]:
            steps += (put_disp("put-disp-w", f"w{w}-screen-{screen[0]}-{screen[1]}-{screen[2]}-{screen[3]}",
                                  disp_env((0, 0, w, 240), screen)))
    for h in (0, 1, 200, 240, 241, 255, 256, 257, 288, 480, 512):
        for inter in (0, 1):
            steps += (put_disp("put-disp-h", f"h{h}-inter{inter}", disp_env((0, 0, 320, h), isinter=inter)))
    for rgb in (0, 1, 2):
        steps += (put_disp("put-disp-rgb", f"rgb24-{rgb}", disp_env(isrgb24=rgb)))
    for screen in [(1, 0, 0, 0), (2, 0, 0, 0), (-10, 0, 0, 0), (-1000, 0, 0, 0), (100, 0, 0, 0), (1000, 0, 0, 0), (0, 1, 0, 0),
                   (0, -10, 0, 0), (0, -1000, 0, 0), (0, 100, 0, 0), (0, 0, 1, 0), (0, 0, 100, 0), (0, 0, 255, 0), (0, 0, 257, 0),
                   (0, 0, 1000, 0), (0, 0, -5, 0), (0, 0, 0, 1), (0, 0, 0, 100), (0, 0, 0, 239), (0, 0, 0, 241), (0, 0, 0, 1000),
                   (0, 0, 0, -5)]:
        for w in (256, 320, 640):
            steps += (put_disp("put-disp-screen", "w%d-screen-%d-%d-%d-%d" % ((w,) + screen),
                                  disp_env((0, 0, w, 240), screen)))
    for disp in [(1, 0, 320, 240), (1023, 0, 320, 240), (1024, 0, 320, 240), (-1, 0, 320, 240), (0, 1, 320, 240),
                 (0, 511, 320, 240), (0, 512, 320, 240), (0, -1, 320, 240), (0x11, 0x22, 0x133, 0x44)]:
        steps += (put_disp("put-disp-pos", "disp-%d-%d-%d-%d" % disp, disp_env(disp)))
    # --- ordering tables
    for n in (1, 2, 4, 9):
        steps.append(call("cleartag", f"ClearOTag-{n}", "ClearOTag", OT, n, pre=[fill(OT, 0x80)],
                          look=[("ot", OT, 0x60), ("terminator", OT + 4 * (n - 1), 16, True)],
                          watch=[OT + 4 * i for i in range(min(n, 3))] + [OT + 4 * (n - 1)]))
        steps.append(call("cleartag-r", f"ClearOTagR-{n}", "ClearOTagR", OT, n, pre=[fill(OT, 0x80)],
                          look=[("ot", OT, 0x60), ("terminator", OT, 16, True)],
                          watch=[OT + 4 * i for i in range(min(n, 3))] + [OT + 4 * (n - 1)]))
    # --- DrawOTag, DrawSync, a queue test
    # the thresholds of the horizontal resolution code: every width where a neighbour could change it
    for w in list(range(0, 8)) + list(range(8, 1100, 1)) + [2000, 4096, 32767, 32768, 65535, -1, -300]:
        steps += put_disp("put-disp-wfine", f"w{w}", disp_env((0, 0, w, 240)))
    # the same environment twice: which of GP1(05h)..(08h) does the second call send?
    steps.append(call("put-disp-again", "first", "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, disp_env((3, 4, 640, 480), (1, 2, 300, 200)))]))
    steps.append(call("put-disp-again", "same", "PutDispEnv", ENV))
    steps.append(call("put-disp-again", "change-x", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 640, 480), (1, 2, 300, 200)))]))
    steps.append(call("put-disp-again", "change-screen-x", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 640, 480), (2, 2, 300, 200)))]))
    steps.append(call("put-disp-again", "change-screen-y", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 640, 480), (2, 3, 300, 200)))]))
    steps.append(call("put-disp-again", "change-w", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 320, 480), (2, 3, 300, 200)))]))
    steps.append(call("put-disp-again", "change-h", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 320, 240), (2, 3, 300, 200)))]))
    steps.append(call("put-disp-again", "change-inter", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 320, 240), (2, 3, 300, 200), isinter=1))]))
    steps.append(call("put-disp-again", "change-rgb", "PutDispEnv", ENV, pre=[(ENV, disp_env((5, 4, 320, 240), (2, 3, 300, 200), isinter=1, isrgb24=1))]))
    steps.append(call("put-disp-again", "same2", "PutDispEnv", ENV))
    # the clamps of GP1(06h) / GP1(07h): screen.x, .w, .y, .h one by one, and the corners together
    for sx in list(range(-150, 60)) + [-300, -500, -1000, -3000, -32768, 200, 300, 400, 1000, 32767]:
        steps += put_disp("put-disp-sx", f"sx{sx}", disp_env((0, 0, 320, 240), (sx, 0, 0, 0)))
    for sw in list(range(-10, 330)) + [400, 500, 1000, 4000, 32767, -32768]:
        steps += put_disp("put-disp-sw", f"sw{sw}", disp_env((0, 0, 320, 240), (0, 0, sw, 0)))
    for sx, sw in [(-100, 50), (-100, 300), (-30, 5), (-48, 2), (-45, 10), (-40, 1), (-50, 60), (50, 50), (50, 300), (300, 300), (-1000, 1000), (-1000, 1)]:
        steps += put_disp("put-disp-sxw", f"sx{sx}-sw{sw}", disp_env((0, 0, 320, 240), (sx, 0, sw, 0)))
    for sy in list(range(-40, 20)) + [-100, -300, 200, 240, 241, 250, 255, 256, 257, 300, 1000, -32768, 32767]:
        steps += put_disp("put-disp-sy", f"sy{sy}", disp_env((0, 0, 320, 240), (0, sy, 0, 0)))
    for sh in list(range(-10, 20)) + [100, 239, 240, 241, 245, 250, 255, 256, 257, 300, 1000, -32768, 32767]:
        steps += put_disp("put-disp-sh", f"sh{sh}", disp_env((0, 0, 320, 240), (0, 0, 0, sh)))
    for sy, sh in [(-8, 5), (-10, 30), (-16, 16), (-16, 17), (-16, 18), (-15, 2), (-20, 10), (5, 5), (100, 200), (200, 100), (250, 100), (-30, 300)]:
        steps += put_disp("put-disp-syh", f"sy{sy}-sh{sh}", disp_env((0, 0, 320, 240), (0, sy, 0, sh)))
    # one field at a time: base environment, the changed one, the changed one again
    base = bytearray(disp_env((16, 8, 640, 480), (4, 6, 300, 200)))
    for off, name in [(0, "disp.x"), (2, "disp.y"), (4, "disp.w"), (6, "disp.h"), (8, "screen.x"), (10, "screen.y"), (12, "screen.w"),
                      (14, "screen.h"), (0x10, "isinter"), (0x11, "isrgb24"), (0x12, "pad0"), (0x13, "pad1")]:
        changed = bytearray(base)
        changed[off] = (changed[off] + 1) & 0xFF
        steps.append(call("put-disp-field", f"{name}-base", "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, bytes(base))]))
        steps.append(call("put-disp-field", f"{name}-changed", "PutDispEnv", ENV, pre=[(ENV, bytes(changed))]))
        steps.append(call("put-disp-field", f"{name}-changed-again", "PutDispEnv", ENV))
    steps.append(call("drawsync", "idle-0", "DrawSync", 0))
    steps.append(call("drawsync", "idle-1", "DrawSync", 1))
    steps.append(call("drawotag", "one-packet", "DrawOTag", OT, pre=tile_ot(1), delay=1000))
    steps.append(call("drawotag", "three-packets", "DrawOTag", OT, pre=tile_ot(3), delay=1000))
    # --- a busy DMA. A long list (LONG_N packets, in storage of its own: LISTA) is started with DrawOTag and the next call follows at
    # once (`nowait`), with the stub reading the real DMA2 CHCR before and after each call (the `entry` and `chcr` lines) and the probe
    # stamping every CHCR store. The controls are the identical calls with nothing outstanding; the duration of the long list is
    # measured on its own (`dma-duration`: from its CHCR store to the first idle poll). The second list, and the environment, sit in
    # storage that the first list does not touch.
    long_list = tile_ot(LONG_N, LISTA)
    steps.append(call("dma-duration", "DrawOTag-long", "DrawOTag", LISTA, pre=long_list))
    steps.append(call("drawsync-idle", "DrawSync(0)", "DrawSync", 0))
    steps.append(call("drawsync-idle", "DrawSync(1)", "DrawSync", 1))
    steps.append(call("drawsync-busy", "DrawOTag-long", "DrawOTag", LISTA, pre=long_list, nowait=True))
    steps.append(call("drawsync-busy", "DrawSync(1)-at-once", "DrawSync", 1, nowait=True))
    steps.append(call("drawsync-busy", "DrawSync(1)-again", "DrawSync", 1, nowait=True))
    steps.append(call("drawsync-busy", "DrawSync(0)", "DrawSync", 0))
    steps.append(call("drawsync-busy", "DrawSync(0)-after", "DrawSync", 0))
    steps.append(call("drawsync-busy", "DrawSync(1)-after", "DrawSync", 1))
    distinct = draw_env((0x11, 0x22, 0x133, 0x44), (3, 4), (8, 16, 32, 64), 0x0A, 0, 0, 1, (0x12, 0x34, 0x56))
    steps.append(put_draw("put-draw-idle", "PutDrawEnv", distinct))
    steps.append(call("put-draw-busy", "DrawOTag-long", "DrawOTag", LISTA, pre=long_list, nowait=True))
    steps.append(put_draw("put-draw-busy", "PutDrawEnv", distinct))
    # PutDispEnv sends GP1(06h..08h) only for what changed since its last call, so each case first puts the sentinel, then the
    # environment under test (idle control: both idle; busy: the second one with the long list outstanding)
    other_disp = disp_env((3, 4, 640, 480), (1, 2, 300, 200), isinter=1)
    steps.append(call("put-disp-idle", "DrawSync(0)", "DrawSync", 0))
    steps.append(call("put-disp-idle", "PutDispEnv-sentinel", "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, SENTINEL_DISP)]))
    steps.append(call("put-disp-idle", "PutDispEnv", "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, other_disp)]))
    steps.append(call("put-disp-busy", "PutDispEnv-sentinel", "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, SENTINEL_DISP)]))
    steps.append(call("put-disp-busy", "DrawOTag-long", "DrawOTag", LISTA, pre=long_list, nowait=True))
    steps.append(call("put-disp-busy", "PutDispEnv", "PutDispEnv", ENV, pre=[fill(ENV, 128), (ENV, other_disp)]))
    steps.append(call("drawotag-idle", "DrawOTag-second", "DrawOTag", OT, pre=tile_ot(3)))
    steps.append(call("drawotag-busy", "DrawOTag-long", "DrawOTag", LISTA, pre=long_list, nowait=True))
    steps.append(call("drawotag-busy", "DrawOTag-second", "DrawOTag", OT, pre=tile_ot(3)))
    # several calls queued behind the long list, then DrawSync: their returns, the order they run in, and what DrawSync returns
    steps.append(call("queue", "DrawOTag-long", "DrawOTag", LISTA, pre=long_list, nowait=True))
    steps.append(call("queue", "DrawOTag-second", "DrawOTag", OT, pre=tile_ot(3), nowait=True))
    steps.append(call("queue", "DrawOTag-third", "DrawOTag", OT2, pre=tile_ot(2, OT2), nowait=True))
    steps.append(put_draw("queue", "PutDrawEnv", distinct, nowait=True))
    steps.append(call("queue", "DrawSync(1)", "DrawSync", 1, nowait=True))
    steps.append(call("queue", "DrawSync(0)", "DrawSync", 0))
    steps.append(call("queue", "DrawSync(1)-after", "DrawSync", 1))
    # --- ResetGraph modes and SetDispMask
    for mode in (0, 1, 2, 3, 4, 5):
        steps.append(call("resetgraph", f"mode-{mode}", "ResetGraph", mode, delay=200000))
    for mode in (6, 7, 8, 255, -1):
        steps.append(call("resetgraph-other", f"mode-{mode}", "ResetGraph", mode, delay=200000))
    steps.append(call("resetgraph", "mode-0-again", "ResetGraph", 0, delay=200000))
    for mask in (0, 1, 2, -1):
        steps.append(call("setdispmask", f"mask-{mask}", "SetDispMask", mask))
    # --- packet builders
    for dfe, dtd, tp, tw in [(0, 0, 0x0A, None), (1, 1, 0x0A, None), (1, 0, 0x01FF, None), (0, 1, 0x5FF, None), (2, 3, 0xFFFF, None),
                             (0, 0, 0x0A, (32, 64, 64, 128)), (0, 0, 0x0A, (0, 0, 21, 21)), (0, 0, 0x0A, (0, 0, 16, 0)),
                             (0, 0, 0x0A, (5, 3, 16, 16)), (0, 0, 0x0A, (0, 0, 255, 255)), (0, 0, 0x0A, (0, 0, 0, 0))]:
        pre = [fill(PRIM, 64)]
        arg5 = 0
        if tw is not None:
            pre.append((BUF, rect_bytes(*tw)))
            arg5 = BUF
        steps.append(call("setdrawmode", f"dfe{dfe}-dtd{dtd}-tp{tp:04x}-tw{tw}", "SetDrawMode", PRIM, dfe, dtd, tp, arg5, pre=pre,
                          look=[("prim", PRIM, 0x20)]))
    for rect, x, y in [((0x11, 0x22, 0x133, 0x44), 0x55, 0x66), ((0, 0, 0, 0), 0, 0), ((-5, -7, 10, 10), -3, -4), ((0, 0, 0, 4), 1, 2), ((0, 0, 4, 0), 1, 2),
                         ((0, 0, -4, 4), 1, 2), ((0, 0, 4, -4), 1, 2), ((3, 4, 1024, 512), 5, 6), ((3, 4, 2000, 2000), 5, 6)]:
        steps.append(call("setdrawmove", "move-%d-%d-%d-%d-to-%d-%d" % (rect + (x, y)), "SetDrawMove", PRIM, BUF, x, y,
                          pre=[fill(PRIM, 64), (BUF, rect_bytes(*rect))], look=[("prim", PRIM, 0x20)]))
    for rect in [(0x11, 0x22, 0x133, 0x44), (-5, -7, 10, 10), (0, 0, 0, 0), (1020, 500, 100, 100), (2, 3, 32767, 32767), (0, 0, -32768, -32768),
                 (32767, 32767, 2, 2), (-1, -1, 0, 0), (1, 1, 32767, 32767), (-32768, -32768, 32767, 32767), (-32768, 0, 1, 1)]:
        steps.append(call("setdrawarea", "area-%d-%d-%d-%d" % rect, "SetDrawArea", PRIM, BUF,
                          pre=[fill(PRIM, 64), (BUF, rect_bytes(*rect))], look=[("prim", PRIM, 0x20)], exes=("main",)))
    # --- LoadImage
    pix = bytes((0x10 + i) & 0xFF for i in range(0x200))
    for rect in [(0x11, 0x22, 4, 4), (0, 0, 3, 1), (7, 9, 1, 1), (0, 0, 5, 5), (0, 0, 0, 4), (0, 0, 4, 0), (0, 0, 0, 0),
                 (0, 0, -4, 4), (0, 0, 4, -4), (1020, 508, 8, 8)]:
        steps.append(call("loadimage", "rect-%d-%d-%d-%d" % rect, "LoadImage", BUF, BUF + 0x100,
                          pre=[(BUF, rect_bytes(*rect)), (BUF + 0x100, pix)], delay=1000))
    for words in (1, 2, 8, 12, 13, 14, 15, 16, 17, 18, 20, 24, 31, 32, 33, 48, 64):
        for odd in (0, 1):
            w = 2 * words - odd
            steps.append(call("loadimage-words", f"words{words}-w{w}", "LoadImage", BUF, BUF + 0x100,
                              pre=[(BUF, rect_bytes(0, 0, w, 1)), (BUF + 0x100, bytes((0x10 + i) & 0xFF for i in range(0x200)))],
                              delay=1000))
    for rect in [(0, 0, 4, 4), (0, 0, 8, 8), (3, 3, 17, 5), (0, 0, 32, 2)]:
        steps.append(call("loadimage-rect", "rect-%d-%d-%d-%d" % rect, "LoadImage", BUF, BUF + 0x100,
                          pre=[(BUF, rect_bytes(*rect)), (BUF + 0x100, bytes((0x10 + i) & 0xFF for i in range(0x200)))], delay=1000))
    # a table the library cleared, drawn: what DrawOTag sends for the terminator the library put at the end
    prim = struct.pack("<II", 0x01000000 | ((OT + 12) & 0xFFFFFF), 0xE1000608)
    steps.append(call("cleared-draw", "ClearOTag-4", "ClearOTag", OT, 4, pre=[fill(OT, 0x80)]))
    steps.append(call("cleared-draw", "DrawOTag-empty", "DrawOTag", OT, delay=1000))
    steps.append(call("cleared-draw", "DrawOTag-one-prim", "DrawOTag", OT, pre=[(PRIM, prim), (OT + 8, struct.pack("<I", PRIM & 0xFFFFFF))], delay=1000))
    prim = struct.pack("<II", 0x01000000 | ((OT + 4) & 0xFFFFFF), 0xE1000608)
    steps.append(call("cleared-draw", "ClearOTagR-4", "ClearOTagR", OT, 4, pre=[fill(OT, 0x80)]))
    steps.append(call("cleared-draw", "DrawOTag-empty-R", "DrawOTag", OT + 12, delay=1000))
    steps.append(call("cleared-draw", "DrawOTag-one-prim-R", "DrawOTag", OT + 12, pre=[(PRIM, prim), (OT + 12, struct.pack("<I", PRIM & 0xFFFFFF))], delay=1000))
    # --- GetTPage / GetClut
    for tp in (0, 1, 2, 3, 4, -1):
        steps.append(call("gettpage-tp", f"tp{tp}", "GetTPage", tp, 0, 0, 0))
    for abr in (0, 1, 2, 3, 4, -1):
        steps.append(call("gettpage-abr", f"abr{abr}", "GetTPage", 0, abr, 0, 0))
    for x in (0, 64, 128, 960, 1023, 1024, 1088, -1, -64, 0x7FFF):
        steps.append(call("gettpage-x", f"x{x}", "GetTPage", 0, 0, x, 0))
    for y in (0, 1, 255, 256, 257, 511, 512, 768, -1, -256, 0x7FFF):
        steps.append(call("gettpage-y", f"y{y}", "GetTPage", 0, 0, 0, y))
    steps.append(call("gettpage-all", "tp2-abr3-x960-y256", "GetTPage", 2, 3, 960, 256))
    steps.append(call("gettpage-all", "tp1-abr2-x64-y0", "GetTPage", 1, 2, 64, 0))
    for x in (0, 16, 32, 48, 1008, 1023, 1024, 1040, -16, -1, 0x7FFF, 8, 4):
        steps.append(call("getclut-x", f"x{x}", "GetClut", x, 0))
    for y in (0, 1, 255, 256, 511, 512, 0x3FF, 0x400, -1, -256, 0x7FFF):
        steps.append(call("getclut-y", f"y{y}", "GetClut", 0, y))
    steps.append(call("getclut-all", "x320-y480", "GetClut", 320, 480))
    return steps


# --- output --------------------------------------------------------------------------------------------------------

FILLER = 0xA5      # the byte the cases fill their buffers with: what the call wrote is what differs from it


def trim_filler(data, width=16):
    """`data` without its trailing rows that are all the filler byte (the part the call did not touch)."""
    end = len(data)
    while end > width and all(b == FILLER for b in data[end - width:end]):
        end -= width
    return data[:end]


def hexrows(data, base=0, width=16):
    return [f"  +{base + i:03x}: " + " ".join(f"{b:02x}" for b in data[i:i + width]) for i in range(0, len(data), width)]


def describe(step):
    lines = [f"[{step.case}] {step.tag}: fn={step.fn:08x} args={','.join(f'{a:x}' for a in step.args[:5])}"]
    if step.entry is not None:
        lines.append(f"  entry CHCR2 {step.entry[0]:08x} CHCR6 {step.entry[1]:08x}")
    t0 = step.entry[2] if step.entry is not None else None
    for where, kind, payload, pc, t in step.events:
        lines.append(f"  {where:5s} {kind} {payload}" + (f"  (pc {pc:08x})" if pc is not None else "")
                     + (f"  [+{t - t0} cycles]" if t is not None and t0 is not None else ""))
    if step.ret is not None:
        lines.append(f"  ret {step.ret:08x} ({step.cycles} cycles)")
    if step.chcr is not None:
        c = step.chcr
        lines.append(f"  after the call CHCR2 {c['ret2']:08x} CHCR6 {c['ret6']:08x}; wait loop {c['polls']} poll(s), first CHCR2 {c['poll1']:08x}"
                     + (f", idle {c['t'] - step.ret_at} cycles after the return" if step.ret_at is not None else ""))
    for tag, (addr, data) in step.mem.items():
        lines.append(f"  mem {tag} @{addr:08x}")
        lines += hexrows(trim_filler(data))
    if step.gave_up:
        lines.append("  (a DMA channel was still busy at the wait limit)")
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", action="append", choices=sorted(EXES), help="which EXE's library (default: main; repeatable)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="raw logs (default build/pc/libgpu; must be under build/)")
    ap.add_argument("--only", action="append", metavar="SUBSTRING", help="only the steps whose case or tag contains it (and the ResetGraph(0) that starts every plan)")
    ap.add_argument("--timeout", type=float, default=300.0)
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--list", action="store_true", help="list the steps and exit")
    args = ap.parse_args(argv)
    try:
        steps = make_steps()
        if args.only:
            steps = [s for s in steps if s["case"] == "init" or any(o in s["case"] or o in s["tag"] for o in args.only)]
        if args.list:
            for s in steps:
                print(f"{s['case']}: {s['tag']}")
            return 0
        # Redux runs with cwd=<scratch>, so a relative path would stop resolving: make it absolute once, here. (Every
        # other path handed to the child is already absolute: ROOT-based, or under the resolved scratch directory.)
        redux = os.path.abspath(args.redux)
        if not Path(redux).is_file():
            raise SetupError(f"no Redux binary {args.redux} (make redux)")
        keys = args.exe or ["main"]
        # every path this run writes is judged here, before the first directory is created, file written or subprocess started
        pre = buildpath.Preflight(under_build, SetupError)
        out = pre.dir(args.out, "--out")
        for key in keys:
            pre.file(out / f"{key}.log", "the final log")
            pre.file(out / f"{key}.bios", "the BIOS record")
        parent = pre.scratch(SCRATCH_PARENT)
        try:
            out.mkdir(parents=True, exist_ok=True)
        except OSError as e:
            raise SetupError(f"--out {out}: {e.strerror or e}") from e
        rc = 0
        bioses, mixed = [], False
        for key in keys:
            try:
                parent.mkdir(parents=True, exist_ok=True)
                work = Path(tempfile.mkdtemp(prefix="mml-libgpu-", dir=parent))
            except OSError as e:
                raise SetupError(f"scratch directory {SCRATCH_PARENT}: {e.strerror or e}") from e
            try:
                ok, msg, logs, bios = run_plan(redux, key, steps, work, args.timeout)
                # the raw log is kept for a failed run too: it is the diagnostic
                buildpath.write_output_file(out / f"{key}.log", (work / "probe.log").read_text() if (work / "probe.log").is_file() else "",
                                            "the final log", SetupError)
                # the probe log is parsed strictly (a line it does not know is an error), so the BIOS has a file of its own beside it
                buildpath.write_output_file(out / f"{key}.bios", smoke.bios_record(bios), "the BIOS record", SetupError)
            finally:
                shutil.rmtree(work, ignore_errors=True)
            if ok:
                msg = f"{msg} ({smoke.bios_text(bios)})"
            print(f"== {key}: {msg}")
            for st in logs:
                print(describe(st))
            bioses.append(bios)
            _, why = smoke.common_bios(bioses)
            if why and not mixed:
                mixed = True      # the runs' own logs and BIOS records stay: they are the diagnostic
                print(f"redux_libgpu: FAILED: {key}: {why} (a measurement that mixes BIOSes is not one measurement; see the .bios files in {out})", file=sys.stderr)
                rc = 1
            if not ok:
                print(f"redux_libgpu: {key} FAILED: {msg} (raw log: {out / (key + '.log')})", file=sys.stderr)
                rc = 1
        return rc
    except SetupError as e:
        print(f"redux_libgpu: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_libgpu: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_libgpu: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
