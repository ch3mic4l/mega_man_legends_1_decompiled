#!/usr/bin/env python3
"""Measure the original memory-card library in PCSX-Redux (docs/pc-port.md, "Memory card", "Measured record"; M7 task 19, part 1).

    .venv/bin/python tools/pc/redux_libcard.py [--variant present|nocard ...] [--only CASE ...] [--out build/pc/libcard]
                                               [--timeout S] [--redux PATH] [--list] [--full] [--revalidate DIR]

The library is a black box here: a stub of ours (tools/pc/redux/libcard_stub.S, assembled under build/) is put into RAM after the game's
own crt0 has run (`-exe` of the built ROCK_NEO.EXE, byte-identical to the original) and calls the game's own card functions (libcard's
InitCARD / StartCARD / _bu_init / _card_info / _card_load / _card_clear / _new_card / _card_write, the BIOS file calls open / read /
write / close / format / firstfile / nextfile on "bu00:" and "bu10:", and VSync) with chosen arguments, one per step, in the order the
game's own card layer (func_8006479C .. func_80064FF0) uses them. The 8 card events the game opens (classes 0xF4000001 and 0xF0000011,
specs 0x0004, 0x8000, 0x0100, 0x2000, mode 0x2000) are opened by the stub the same way and polled with TestEvent the way the game's
polling functions do. redux/libcard_probe.lua records, per step, the return value and the cycles of the call, **every store to the
status word of each event's control block in the kernel's event table** (the kernel's own state change: ready 0x4000 after a delivery,
back to 0x2000 after a TestEvent that took it; the control block's class, spec and mode are read back right after the opens, which is
what shows the table is where the probe thinks it is), the TestEvent hits of the stub, the calls of the B-functions DeliverEvent and
UnDeliverEvent that pass the kernel's B vector, the vertical blanks, and counts of the CPU's accesses to the serial port (data
register in and out, control register out; counts only). This tool prints those facts, one line per step with times in vertical
blanks and model ticks (1/9000 s, the CD layer's unit; `--cycles`: CPU cycles; `--full`: every status store), and keeps the raw log under
--out. Nothing is read from the library's code; the data the stub writes to a card is a formula of ours (no game save data), and what
is printed is names, addresses, values, counts and hashes.

The cards are Redux's: each run gets its own fresh files (`-memcard1/-memcard2` under build/), created empty by Redux; the user's
Redux settings are never read or written (the run's working directory is its own scratch directory). `--variant present` (default):
both slots hold a card. `--variant nocard`: slot 2 is empty (`Mcd2Inserted` false in a settings file of the run's own working
directory; the tool says in its output whether Redux took it: the card calls on slot 2 must then differ from the present variant's).

A run passes only with its evidence (`validate`; a timed-out run is never a PASS): every planned step logged under its own identity with
one call, one return and its idle line; the event table and the 8 control blocks read back as the stub opened them (indices 0..7 once each,
distinct handles, an aligned RAM table that covers them); from then on, **the kernel's event state replayed in order**: each step's 8 status
words read straight from RAM at its start and end (`evs`), the probe's own count of the stores it saw (`evn`), and the `evw` lines must
agree (alternating, every value decoded, the replay ending where the control blocks were read, the start the last step's end); every
`TestEvent` hit of a wait step is matched with its own ready-to-busy store and every such store with its own hit; every step's B-vector
calls (`kb`) must add up to the probe's own count (`kbn`), name an opened event, and a software-class ready store needs its
`DeliverEvent` before it and a `DeliverEvent` its stores after it; the vertical blanks (`vs`) must add up to the probe's count (`vsn`) and
be a period apart; every planned memory look and hash, the serial-port counts, and the final `done` marker. A missing observation is a FAIL
with the raw log kept; a measured difference is a result, not a failure. `--revalidate DIR` judges retained captures (`DIR/<variant>.log`)
against the current plan without Redux.

Exit status: 0 the run completed, 1 the run failed (a CPU exception, a timeout, a Lua error, missing evidence), 2 setup error (a missing
tool or file, an unusable --out or scratch directory, an output that is a symbolic link or has another hard link), 128+n a
terminating signal n.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import psxexe  # noqa: E402
import redux_libcd as rc  # noqa: E402
import smoke  # noqa: E402

SetupError = rc.SetupError
REDUX = rc.REDUX
LUA = ROOT / "redux" / "libcard_probe.lua"
STUB_S = ROOT / "tools" / "pc" / "redux" / "libcard_stub.S"
STUB_LD = ROOT / "tools" / "pc" / "redux" / "libcard_stub.ld"
BUILD = rc.BUILD
DEFAULT_OUT = BUILD / "pc" / "libcard"
SCRATCH_PARENT = BUILD / "pc" / "libcard-work"
DEFAULT_CUE = rc.DEFAULT_CUE
EXE, ELF, HOOK = rc.EXES["main"][0], rc.EXES["main"][1], rc.EXES["main"][2]
STUB_SYMBOLS = ("mailbox", "_start", "sync_point", "call_point", "ret_point", "idle_point", "finished_spin", "setup_done", "poll_hit",
                "r_setup_events", "r_wait_all", "r_spin")
CYCLES_PER_SECOND = rc.CYCLES_PER_SECOND
TICK = rc.TICK                           # one CD model tick (1/9000 s) in CPU cycles
VBLANK = CYCLES_PER_SECOND / 60          # the nominal 60 Hz frame; the measured vblanks (`vs` lines) are what the tool counts
DATA = rc.DATA                           # buffers: below the stub (0x801E0000), above anything crt0 and the libraries use

# the 8 events, in the stub's order (class, spec): what the game's func_8006479C opens
EVENTS = [(0xF4000001, 0x0004), (0xF4000001, 0x8000), (0xF4000001, 0x0100), (0xF4000001, 0x2000),
          (0xF0000011, 0x0004), (0xF0000011, 0x8000), (0xF0000011, 0x0100), (0xF0000011, 0x2000)]
EVENT_MODE = 0x2000
READY, BUSY = 0x4000, 0x2000
SPEC_NAMES = {0x0004: "IOE", 0x8000: "ERROR", 0x0100: "TIMEOUT", 0x2000: "NEW"}
CLASS_NAMES = {0xF4000001: "F4000001", 0xF0000011: "F0000011"}

# a case's wait: rounds of TestEvent over the 8 events (each round is a few thousand cycles: the probe prints it), and the rounds to go on
# after the first event so that events that arrive close together are seen
WAIT_ROUNDS = 6000
WAIT_QUIET = 200


# --- memory map of the stub's data (all of ours) ------------------------------------------------------------------------------
STR_SCAN = {0: DATA + 0x100, 1: DATA + 0x120}            # "bu00:*" and "bu10:*"
STR_FMT = {0: DATA + 0x140, 1: DATA + 0x150}             # "bu00:" and "bu10:"
FILE_NAMES = {(s, n): DATA + 0x180 + 0x40 * (2 * s + n) for s in (0, 1) for n in (0, 1)}      # "bu0x:BASLUS-00603MMLTST0n"
DIR = DATA + 0x300                                       # a DIRENTRY (0x28 bytes) the file-scan calls fill
CARD_BUF = DATA + 0x400                                  # the sector the _card_write step writes (128 bytes)
PAD1, PAD2, PAD_LEN = DATA + 0x2000, DATA + 0x2800, 0x4C8
SRC = DATA + 0x4000                                      # the pattern written to a file (up to 0x4000 bytes)
DST = DATA + 0x8000                                      # where it is read back to (filled with 0xA5 first)
BLOCK = 0x2000                                           # one card block, the unit of a file's size


def pattern(n):
    """The synthetic data written to a card file: byte i = (7 i + 13 (i >> 8) + 0x5A) mod 256 (a formula of ours)."""
    return bytes(((7 * i + 13 * (i >> 8) + 0x5A) & 0xFF) for i in range(n))


def fnv1a(data):
    h = 0x811C9DC5
    for b in data:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def cstr(s):
    return s.encode() + b"\0"


def chan(slot):
    """The channel word the card calls take: slot << 4 (the game's `sll a0,a0,4`)."""
    return slot << 4


def fname(slot, n):
    return f"bu{slot}0:BASLUS-00603MMLTST{n:02d}"


# --- the plan ---------------------------------------------------------------------------------------------------------------------

def step(case, tag, fn, *args, delay=0, setup=False, wait=False, pre=(), fill=(), look=(), hashes=(), expect=None, fd=None, opens=False):
    """One step: `fn` is a symbol (the game's library or the stub's), `args` ints or symbol names; `expect` a dict of the
    observations `validate` demands beyond the common ones. `opens`: the step is an `open` whose return is a file descriptor; `fd`:
    the 1-based position of an argument that is the descriptor the last `open` returned (the plan cannot know it; the probe fills it in
    and the log shows the value)."""
    return dict(case=case, tag=tag, fn=fn, args=list(args), delay=delay, setup=setup, wait=wait, pre=list(pre), fill=list(fill),
                look=list(look), hashes=list(hashes), expect=expect or {}, fd=fd, opens=opens)


def wait_step(case, tag, rounds=None, quiet=None, **kw):
    return step(case, tag, "r_wait_all", WAIT_ROUNDS if rounds is None else rounds, WAIT_QUIET if quiet is None else quiet, wait=True, **kw)


def common_data():
    """What every plan writes into RAM first: the strings, the pad buffers, the card sector and the pattern."""
    pre = []
    for s in (0, 1):
        pre.append((STR_SCAN[s], cstr(f"bu{s}0:*")))
        pre.append((STR_FMT[s], cstr(f"bu{s}0:")))
        for n in (0, 1):
            pre.append((FILE_NAMES[(s, n)], cstr(fname(s, n))))
    pre.append((CARD_BUF, bytes([0xFF, 0xFF]) + bytes(126)))
    pre.append((PAD1, bytes(PAD_LEN)))
    pre.append((PAD2, bytes(PAD_LEN)))
    pre.append((SRC, pattern(2 * BLOCK)))
    return pre


def case_init():
    c = "init"
    st = [step(c, "ResetCallback", "ResetCallback"),
          step(c, "InitPAD", "InitPAD", PAD1, 8, PAD2, 8),
          step(c, "StartPAD", "StartPAD"),
          step(c, "r_setup_events", "r_setup_events", setup=True),
          step(c, "InitCARD", "InitCARD", 1),
          step(c, "StartCARD", "StartCARD"),
          step(c, "_bu_init", "_bu_init"),
          step(c, "ChangeClearPAD", "ChangeClearPAD", 0),
          wait_step(c, "wait-after-init", rounds=WAIT_ROUNDS)]
    st[0]["pre"] = common_data()
    return st


def case_idle():
    """The control: three VSync(0) calls with no card call, so the serial port's counts and the events of an idle card library are known."""
    c = "idle"
    return [step(c, "VSync-1", "VSync", 0), step(c, "VSync-2", "VSync", 0), step(c, "VSync-3", "VSync", 0),
            wait_step(c, "wait-idle")]


def status_steps(c, slot):
    """The game's card check (func_80064A7C and its siblings), one library call per step, each followed by a wait."""
    ch = chan(slot)
    return [wait_step(c, "flush", rounds=1, quiet=0),
            step(c, "_card_info-1", "_card_info", ch), wait_step(c, "wait-info-1"),
            step(c, "_card_info-2", "_card_info", ch), wait_step(c, "wait-info-2"),
            step(c, "_card_clear", "_card_clear", ch), wait_step(c, "wait-clear"),
            step(c, "_card_info-3", "_card_info", ch), wait_step(c, "wait-info-3"),
            step(c, "_card_load", "_card_load", ch), step(c, "VSync-72", "VSync", 72), wait_step(c, "wait-load"),
            step(c, "_card_info-4", "_card_info", ch), wait_step(c, "wait-info-4")]


def dir_look(tag):
    return [(tag, DIR, 0x28)]


def file_steps(c, slot):
    """File traffic the way func_80064C08 / func_80064D74 / func_80064EA4 / func_80064F8C make it: scan, open for write (a miss), create
    with the block count in the high half of the flags, close, open for write, write, close, open for read, read, close, scan again, a
    second file of two blocks, format, then the game's _new_card / _card_write pair."""
    s0, s1 = FILE_NAMES[(slot, 0)], FILE_NAMES[(slot, 1)]
    scan, fmt = STR_SCAN[slot], STR_FMT[slot]
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))

    def rw(tag, name, blocks):
        n = blocks * BLOCK
        return [step(c, f"create-{tag}", "open", name, (blocks << 16) | 0x200, opens=True),
                step(c, f"close-create-{tag}", "close", 0, fd=1),
                step(c, f"open-write-{tag}", "open", name, 2, opens=True),
                step(c, f"write-{tag}", "write", 0, SRC, n, fd=1, hashes=[("src", SRC, n)]),
                wait_step(c, f"wait-write-{tag}"),
                step(c, f"close-write-{tag}", "close", 0, fd=1),
                step(c, f"open-read-{tag}", "open", name, 1, opens=True),
                step(c, f"read-{tag}", "read", 0, DST, n, fd=1, fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, n)]),
                wait_step(c, f"wait-read-{tag}", hashes=[("dst", DST, n)]),
                step(c, f"close-read-{tag}", "close", 0, fd=1, hashes=[("dst", DST, n)]),
                step(c, f"vsync-read-{tag}", "VSync", 2, hashes=[("dst", DST, n)])]

    return ([step(c, "firstfile-empty", "firstfile", scan, DIR, **d),
             step(c, "open-miss", "open", s0, 2, opens=True)]
            + rw("1blk", s0, 1)
            + [step(c, "firstfile-1", "firstfile", scan, DIR, **d),
               step(c, "nextfile-1", "nextfile", DIR, fill=[(DIR, 0x28)], look=dir_look("dirent"))]
            + rw("2blk", s1, 2)
            + [step(c, "firstfile-2", "firstfile", scan, DIR, **d),
               step(c, "nextfile-2a", "nextfile", DIR, look=dir_look("dirent")),
               step(c, "nextfile-2b", "nextfile", DIR, look=dir_look("dirent")),
               step(c, "format", "format", fmt),
               wait_step(c, "wait-format"),
               step(c, "firstfile-formatted", "firstfile", scan, DIR, **d),
               wait_step(c, "flush-before-write", rounds=1, quiet=0),
               step(c, "_new_card", "_new_card"),
               step(c, "_card_write", "_card_write", chan(slot), 0, CARD_BUF),
               wait_step(c, "wait-card-write", quiet=2 * WAIT_QUIET * 10),
               step(c, "_card_info-after", "_card_info", chan(slot)), wait_step(c, "wait-info-after")])


def case_status(slot):
    return status_steps(f"status{slot + 1}", slot)


def case_files(slot):
    return file_steps(f"files{slot + 1}", slot)


def case_infoq():
    """When does `_card_info` refuse (return 0)? The first run showed 1 before a `_card_load` and 0 after it, on the channel loaded: the
    sequence on slot 1 that separates "since the load", "since a clear", "since the next load" and "since a re-initialisation"; slot 2
    is asked in between, so a per-channel rule shows."""
    c = "infoq"
    st = []
    ch1, ch2 = chan(0), chan(1)

    def info(tag, ch):
        st.extend([step(c, f"info-{tag}", "_card_info", ch), wait_step(c, f"wait-info-{tag}")])

    info("a1", ch1)
    st.extend([step(c, "load-1", "_card_load", ch1), step(c, "VSync-72", "VSync", 72), wait_step(c, "wait-load-1")])
    info("b1", ch1)
    info("b2", ch2)
    st.extend([step(c, "clear-1", "_card_clear", ch1), wait_step(c, "wait-clear-1")])
    info("c1", ch1)
    st.extend([step(c, "load-1b", "_card_load", ch1), step(c, "VSync-72b", "VSync", 72), wait_step(c, "wait-load-1b")])
    info("d1", ch1)
    st.extend([step(c, "VSync-wait", "VSync", 30)])
    info("e1", ch1)
    st.extend([step(c, "InitCARD", "InitCARD", 1), step(c, "StartCARD", "StartCARD"), step(c, "_bu_init", "_bu_init"),
               wait_step(c, "wait-bu-init")])
    info("f1", ch1)
    info("f2", ch2)
    return st


def case_loadq():
    """How long does `_card_load` take, and what does it depend on? Each load is followed by the game's `VSync(72)` and a wait, with
    a `VSync(0)` first so that the VSync counter is the same at every call: slot 1, slot 2, slot 1 again, slot 2 twice, then slot 1
    after a clear."""
    c = "loadq"
    st = []

    def load(tag, ch):
        st.extend([step(c, f"sync-{tag}", "VSync", 0), step(c, f"load-{tag}", "_card_load", ch), step(c, f"VSync-72-{tag}", "VSync", 72),
                   wait_step(c, f"wait-load-{tag}")])

    load("1a", chan(0))
    load("2a", chan(1))
    load("1b", chan(0))
    load("2b", chan(1))
    load("2c", chan(1))
    st.extend([step(c, "clear-1", "_card_clear", chan(0)), wait_step(c, "wait-clear-1")])
    load("1c", chan(0))
    return st


def case_nocard():
    c = "nocard"
    ch = chan(1)
    return [wait_step(c, "flush", rounds=1, quiet=0),
            step(c, "_card_info-1", "_card_info", ch), wait_step(c, "wait-info-1"),
            step(c, "_card_info-2", "_card_info", ch), wait_step(c, "wait-info-2"),
            step(c, "_card_load", "_card_load", ch), step(c, "VSync-72", "VSync", 72), wait_step(c, "wait-load"),
            step(c, "firstfile", "firstfile", STR_SCAN[1], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent")),
            step(c, "open-read", "open", FILE_NAMES[(1, 0)], 1),
            step(c, "open-create", "open", FILE_NAMES[(1, 0)], (1 << 16) | 0x200),
            step(c, "format", "format", STR_FMT[1]), wait_step(c, "wait-format"),
            step(c, "_card_info-present", "_card_info", chan(0)), wait_step(c, "wait-info-present")]


CASES = dict(init=case_init, idle=case_idle, status1=lambda: case_status(0), infoq=case_infoq, loadq=case_loadq, status2=lambda: case_status(1),
             files1=lambda: case_files(0), files2=lambda: case_files(1), nocard=case_nocard)
VARIANT_CASES = {"present": ("init", "idle", "status1", "files1", "status2", "files2"),
                 "infoq": ("init", "idle", "infoq"),
                 "loadq": ("init", "idle", "loadq"),
                 "swapped": ("init", "idle", "status2", "files2", "status1", "files1"),
                 "nocard": ("init", "idle", "nocard")}
ALWAYS = ("init", "idle")


def make_steps(variant="present", only=None):
    names = VARIANT_CASES[variant]
    if only:
        names = tuple(n for n in names if n in ALWAYS or n in only)
    out = []
    for n in names:
        out += CASES[n]()
    return out


# --- the log ----------------------------------------------------------------------------------------------------------------------

class StepLog:
    """One step as the probe logged it: identity, the call (t, value, cycles, return t), the vertical blanks, the kernel's stores to the event
    status words [(i, status, pc, t)], the TestEvent hits [(i, t)], the B-calls [(fn, a0, a1, a2, t)], the wait line, the serial-port
    counts, the memory looks and hashes."""

    def __init__(self, case, tag, fn, args, delay):
        self.case, self.tag, self.fn, self.args, self.delay = case, tag, fn, args, delay
        self.call_t = None
        self.ret = None            # (value, cycles, at)
        self.calls = 0
        self.vs, self.evw, self.pollhits, self.kb = [], [], [], []
        self.seq = []              # the timed lines in log order: (kind, index or fn, t)
        self.evs_call = self.evs_idle = None      # the 8 status words read at the start / end of the step
        self.evn = None            # the probe's own counts of the stores it saw: {'r': [8], 'b': [8], 'o': [8]}
        self.kbn = None            # the probe's own counts of the B-vector calls: (DeliverEvent, UnDeliverEvent)
        self.vsn = None            # the probe's own count of the vertical blanks
        self.wait = None
        self.sio = None
        self.mem, self.hashes = {}, {}
        self.evcbtab = None
        self.evcb = []
        self.idle_t = None


def parse_log(text):
    """[StepLog] from the probe's log text; ValueError on a line it does not know (a changed log format is an error, not something to
    skip)."""
    steps, case, cur = [], None, None
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        kind, _, rest = line.partition(" ")
        if kind == "case":
            case = rest
            continue
        if kind == "done":
            continue
        if kind == "step":
            m = re.fullmatch(r"(\S+) fn=([0-9a-f]{8}) args=((?:[0-9a-f]{8},){3}[0-9a-f]{8}) delay=(\d+)", rest)
            if not m:
                raise ValueError(f"bad step line: {line!r}")
            cur = StepLog(case, m.group(1), int(m.group(2), 16), [int(a, 16) for a in m.group(3).split(",")], int(m.group(4)))
            steps.append(cur)
            continue
        if cur is None:
            raise ValueError(f"a log line before the first step: {line!r}")
        if kind == "call":
            m = re.fullmatch(r"(\d+) t=(\d+)", rest)
            if not m:
                raise ValueError(f"bad call line: {line!r}")
            cur.calls += 1
            cur.call_t = int(m.group(2))
        elif kind == "ret":
            m = re.fullmatch(r"(\d+) ([0-9a-f]{8}) cycles=(\d+) at=(\d+)", rest)
            if not m:
                raise ValueError(f"bad ret line: {line!r}")
            cur.ret = (int(m.group(2), 16), int(m.group(3)), int(m.group(4)))
        elif kind == "vs":
            m = re.fullmatch(r"t=(\d+)", rest)
            if not m:
                raise ValueError(f"bad vs line: {line!r}")
            cur.vs.append(int(m.group(1)))
            cur.seq.append(("vs", 0, int(m.group(1))))
        elif kind == "evcbtab":
            m = re.fullmatch(r"base=([0-9a-f]{8}) size=([0-9a-f]{8})", rest)
            if not m:
                raise ValueError(f"bad evcbtab line: {line!r}")
            if cur.evcbtab is not None:
                raise ValueError(f"a second event table line in one step: {line!r}")
            cur.evcbtab = (int(m.group(1), 16), int(m.group(2), 16))
        elif kind == "evcb":
            m = re.fullmatch(r"(\d) handle=([0-9a-f]{8}) class=([0-9a-f]{8}|\?) status=([0-9a-f]{8}|\?) spec=([0-9a-f]{8}|\?) mode=([0-9a-f]{8}|\?)",
                             rest)
            if not m:
                raise ValueError(f"bad evcb line: {line!r}")
            vals = [None if g == "?" else int(g, 16) for g in m.groups()[2:]]
            cur.evcb.append((int(m.group(1)), int(m.group(2), 16), *vals))
        elif kind == "evw":
            m = re.fullmatch(r"(\d) status=([0-9a-f]{8}|\?) pc=([0-9a-f]{8}) t=(\d+)", rest)
            if not m:
                raise ValueError(f"bad evw line: {line!r}")
            cur.evw.append((int(m.group(1)), None if m.group(2) == "?" else int(m.group(2), 16), int(m.group(3), 16), int(m.group(4))))
            cur.seq.append(("evw", int(m.group(1)), int(m.group(4))))
        elif kind == "pollhit":
            m = re.fullmatch(r"(\d) t=(\d+)", rest)
            if not m:
                raise ValueError(f"bad pollhit line: {line!r}")
            cur.pollhits.append((int(m.group(1)), int(m.group(2))))
            cur.seq.append(("pollhit", int(m.group(1)), int(m.group(2))))
        elif kind == "kb":
            m = re.fullmatch(r"(\d+) a0=([0-9a-f]{8}) a1=([0-9a-f]{8}) a2=([0-9a-f]{8}) t=(\d+)", rest)
            if not m:
                raise ValueError(f"bad kb line: {line!r}")
            cur.kb.append((int(m.group(1)), int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16), int(m.group(5))))
            cur.seq.append(("kb", int(m.group(1)), int(m.group(5))))
        elif kind == "evs":
            m = re.fullmatch(r"(call|idle) ((?:[0-9a-f]{8},){7}[0-9a-f]{8})", rest)
            if not m:
                raise ValueError(f"bad evs line: {line!r}")
            words = [int(x, 16) for x in m.group(2).split(",")]
            if (cur.evs_call if m.group(1) == "call" else cur.evs_idle) is not None:
                raise ValueError(f"a second evs {m.group(1)} line in one step: {line!r}")
            if m.group(1) == "call":
                cur.evs_call = words
            else:
                cur.evs_idle = words
        elif kind == "evn":
            m = re.fullmatch(r"r=((?:\d+,){7}\d+) b=((?:\d+,){7}\d+) o=((?:\d+,){7}\d+)", rest)
            if not m:
                raise ValueError(f"bad evn line: {line!r}")
            if cur.evn is not None:
                raise ValueError(f"a second evn line in one step: {line!r}")
            cur.evn = {k: [int(x) for x in g.split(",")] for k, g in zip("rbo", m.groups())}
        elif kind == "vsn":
            m = re.fullmatch(r"n=(\d+)", rest)
            if not m:
                raise ValueError(f"bad vsn line: {line!r}")
            if cur.vsn is not None:
                raise ValueError(f"a second vsn line in one step: {line!r}")
            cur.vsn = int(m.group(1))
        elif kind == "kbn":
            m = re.fullmatch(r"d=(\d+) u=(\d+)", rest)
            if not m:
                raise ValueError(f"bad kbn line: {line!r}")
            if cur.kbn is not None:
                raise ValueError(f"a second kbn line in one step: {line!r}")
            cur.kbn = (int(m.group(1)), int(m.group(2)))
        elif kind == "wait":
            m = re.fullmatch(r"mask=([0-9a-f]{8}) hits=(\d+) rounds=(\d+) seen=([0-9,]*)", rest)
            if not m:
                raise ValueError(f"bad wait line: {line!r}")
            cur.wait = dict(mask=int(m.group(1), 16), hits=int(m.group(2)), rounds=int(m.group(3)),
                            seen=[int(x) for x in m.group(4).split(",") if x])
        elif kind == "sio":
            m = re.fullmatch(r"txw=(\d+) rxr=(\d+) ctlw=(\d+)", rest)
            if not m:
                raise ValueError(f"bad sio line: {line!r}")
            cur.sio = dict(txw=int(m.group(1)), rxr=int(m.group(2)), ctlw=int(m.group(3)))
        elif kind == "mem":
            m = re.fullmatch(r"(\S+) ([0-9a-f]{8}) ([0-9a-f]*)", rest)
            if not m:
                raise ValueError(f"bad mem line: {line!r}")
            cur.mem[m.group(1)] = (int(m.group(2), 16), bytes.fromhex(m.group(3)))
        elif kind == "hash":
            m = re.fullmatch(r"(\S+) ([0-9a-f]{8}) (\d+) ([0-9a-f]{8})", rest)
            if not m:
                raise ValueError(f"bad hash line: {line!r}")
            cur.hashes[m.group(1)] = (int(m.group(2), 16), int(m.group(3)), int(m.group(4), 16))
        elif kind == "idle":
            m = re.fullmatch(r"t=(\d+)", rest)
            if not m:
                raise ValueError(f"bad idle line: {line!r}")
            cur.idle_t = int(m.group(1))
        else:
            raise ValueError(f"unknown log line: {line!r}")
    return steps


def has_done_marker(text):
    lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
    return bool(lines) and lines[-1] == "done"


# --- building and running ------------------------------------------------------------------------------------------------------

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


def plan_lua(flat, syms, hook, kernel, log_path, steps):
    """The Lua chunk the probe reads: stub image and symbols, the hook address, the kernel wrappers, the log path and the steps."""
    ls = rc.lua_string
    out = ["return {",
           f"  stub = {ls(flat)}, load = {syms['load']}, start = {syms['_start']}, mailbox = {syms['mailbox']},",
           f"  sync_point = {syms['sync_point']}, call_point = {syms['call_point']}, ret_point = {syms['ret_point']}, idle_point = {syms['idle_point']},",
           f"  finished_spin = {syms['finished_spin']}, setup_done = {syms['setup_done']}, poll_hit = {syms['poll_hit']},",
           f"  hook = {hook}, log = {ls(log_path)},",
           "  kernel = {" + ", ".join(f"{k} = {v}" for k, v in kernel.items()) + "},",
           "  steps = {"]
    for st in steps:
        pre = ", ".join(f"{{addr = {a}, hex = {ls(bytes(b).hex())}}}" for a, b in st.get("pre", ()))
        look = ", ".join(f"{{tag = {ls(t)}, addr = {a}, len = {n}}}" for t, a, n in st.get("look", ()))
        hs = ", ".join(f"{{tag = {ls(t)}, addr = {a}, len = {n}}}" for t, a, n in st.get("hashes", ()))
        fill = ", ".join(f"{{addr = {a}, len = {n}}}" for a, n in st.get("fill", ()))
        args = ", ".join(str(a & 0xFFFFFFFF) for a in st.get("args", ()))
        out.append("    {" + ", ".join([f"case = {ls(st['case'])}", f"tag = {ls(st['tag'])}", f"fn = {st['fn']}", f"args = {{{args}}}",
                                        f"delay = {st.get('delay', 0)}", f"setup = {rc.lua_value(bool(st.get('setup')))}",
                                        f"wait = {rc.lua_value(bool(st.get('wait')))}", f"open = {rc.lua_value(bool(st.get('opens')))}",
                                        f"fd = {st['fd'] if st.get('fd') else 'nil'}", f"pre = {{{pre}}}", f"look = {{{look}}}",
                                        f"hash = {{{hs}}}", f"fill = {{{fill}}}"]) + "},")
    out += ["  },", "}", ""]
    return "\n".join(out)


def settings_json(variant):
    """The settings file of the run's own working directory (Redux reads `pcsx.json` from there): which slots hold a card."""
    return json.dumps({"emulator": {"Mcd1Inserted": True, "Mcd2Inserted": variant != "nocard"}}, indent=2) + "\n"


def resolve_plan(steps, addr_of):
    """The steps with every symbol name turned into an address (`fname` keeps the function's name); ints stay."""
    out = []
    for st in steps:
        st = dict(st)
        st["fname"] = st["fn"]
        st["fn"] = addr_of(st["fn"]) if isinstance(st["fn"], str) else st["fn"]
        st["args"] = [addr_of(a) if isinstance(a, str) else a for a in st.get("args", ())]
        out.append(st)
    return out


def run_plan(redux, variant, cue, steps, work, timeout, log=None):
    """Run `steps` (from `make_steps`) in the booted ROCK_NEO.EXE. Returns (ok, message, [StepLog], the BIOS Redux says it loaded)."""
    try:
        return _run_plan(redux, variant, cue, steps, work, timeout, log)
    except OSError as e:
        raise SetupError(f"{e.filename or work}: {e.strerror or e}") from e
    except smoke.SetupError as e:
        raise SetupError(str(e)) from e


KERNEL_NAMES = dict(open="OpenEvent", enable="EnableEvent", test="TestEvent", enter="EnterCriticalSection", exit="ExitCriticalSection")


def _run_plan(redux, variant, cue, steps, work, timeout, log):
    for p in (EXE, ELF, Path(cue)):
        if not p.is_file():
            raise SetupError(f"{p} is missing: run `make` (and `make disc` for the default image) first")
    symbols = {n: a for n, a, _, _ in smoke.elf_symbols(ELF)}
    for name in (HOOK, *KERNEL_NAMES.values()):
        if name not in symbols:
            raise SetupError(f"{ELF}: no symbol {name}")
    flat, syms = build_stub(work)

    def addr_of(x):
        if x in syms:
            return syms[x]
        if x in symbols:
            return symbols[x]
        raise SetupError(f"no symbol {x} (the stub or {ELF})")

    resolved = resolve_plan(steps, addr_of)
    probe_log = work / "probe.log"
    kernel = {k: symbols[v] for k, v in KERNEL_NAMES.items()}
    (work / "plan.lua").write_text(plan_lua(flat, syms, symbols[HOOK], kernel, probe_log, resolved))
    (work / "pcsx.json").write_text(settings_json(variant))
    result = work / "result.txt"
    env = dict(os.environ, MML_LIBCARD_PLAN=str(work / "plan.lua"), MML_LIBCARD_RESULT=str(result))
    cmd = rc.redux_command(redux, EXE, cue, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, log=log)
    bios = run.bios
    text = result.read_text().strip() if result.is_file() else ""
    raw = probe_log.read_text() if probe_log.is_file() else ""
    try:
        logs = parse_log(raw)
        malformed = None
    except ValueError as e:
        logs, malformed = [], str(e)
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", logs, bios
    if run.timed_out:
        # the script ends with PCSX.quit, so a Redux still running at the timeout is stopped by the wrapper and did not finish cleanly,
        # whatever the result file and the log say (`smoke.verdict` does the same): a timeout is never a PASS
        return False, f"wall-clock timeout of {timeout:g} s after {len(logs)} of {len(resolved)} steps ({text or 'no result'})", logs, bios
    if text.startswith("PASS") and run.returncode == 0:
        if malformed:
            return False, f"the probe said {text} but its log does not parse: {malformed}", logs, bios
        problems = validate(resolved, logs, raw, text)
        if problems:
            more = f" (+{len(problems) - 3} more)" if len(problems) > 3 else ""
            return False, f"the probe said {text} but the evidence is incomplete: " + "; ".join(problems[:3]) + more, logs, bios
        return True, text, logs, bios
    return False, f"Redux stopped after {len(logs)} of {len(resolved)} steps (status {run.returncode}): {text or 'no result'}", logs, bios


# --- what the log must show ---------------------------------------------------------------------------------------------------------

VS_PERIOD = 564400       # the vertical blank's spacing in CPU cycles as Redux's GPU::Vsync events show it (measured: 564376..564421)
VS_SLACK = 1000          # what a gap, or the distance from a step's edge to its first or last blank, may differ from it
POLL_GAP = 2000          # cycles from the kernel's store that a TestEvent took an event to the stub's hit (measured: <= 13)
DELIVER_WINDOW = 5000    # cycles from a DeliverEvent through the B vector to the stores it causes (measured: <= 170)
TABLE_ENTRY = 0x1C       # one event control block


def event_states(logs):
    """The kernel's view of each event over the whole run, rebuilt from the status stores: {i: [(t, step index, status)]} starting at the
    status the control block had after the enables (`evcb` line)."""
    per = {i: [] for i in range(8)}
    for k, st in enumerate(logs):
        for i, _h, _c, status, _s, _m in st.evcb:
            if status is not None and i in per:
                per[i].append((st.call_t or 0, k, status))
        for i, status, _pc, t in st.evw:
            if i in per:
                per[i].append((t, k, status))
    return per


def table_problems(who, st):
    """The setup step's event table and control blocks: eight distinct events, indices exactly 0..7 once each, distinct valid handles, an
    aligned RAM table whose reported size covers every control block the handles name, and each block as it was opened."""
    problems = []
    if st.evcbtab is None:
        problems.append(f"{who}: no event table line")
    if sorted(e[0] for e in st.evcb) != list(range(8)):
        problems.append(f"{who}: event control blocks read for indices {sorted(e[0] for e in st.evcb)}, 0..7 once each were opened")
    handles = [e[1] for e in st.evcb]
    if len(set(handles)) != len(handles):
        problems.append(f"{who}: the handles {sorted(hex(h) for h in handles)} are not distinct")
    size = None
    if st.evcbtab is not None:
        base, size = st.evcbtab
        if base & 3 or (base >> 24) not in (0x00, 0x80, 0xA0) or (base & 0x1FFFFFFF) + size > 0x200000 or size == 0:
            problems.append(f"{who}: the event table at {base:#x} ({size:#x} bytes) is not an aligned, non-empty RAM range")
    for i, handle, cls, status, spec, mode in st.evcb:
        if i >= len(EVENTS) or (cls, spec, mode) != (EVENTS[i][0], EVENTS[i][1], EVENT_MODE) or status != BUSY:
            problems.append(f"{who}: event {i}'s control block is not what was opened (the table is not where the probe looks)")
        if handle >> 16 != 0xF100:
            problems.append(f"{who}: event {i}'s handle {handle:#x} is not a handle")
        elif size is not None and ((handle & 0xFFFF) + 1) * TABLE_ENTRY > size:
            problems.append(f"{who}: event {i}'s handle {handle:#x} names a control block outside the table of {size:#x} bytes")
    return problems


def vs_problems(who, st):
    """The vertical blanks of the step are fully accounted for: as many as the probe counted, increasing, one period apart (the first within a period of the call, the
    last within a period of the end of the step; none: a step shorter than a period)."""
    problems = []
    if st.vsn is None:
        problems.append(f"{who}: no vertical-blank count")
    elif st.vsn != len(st.vs):
        problems.append(f"{who}: the probe counted {st.vsn} vertical blanks, the log has {len(st.vs)}")
    if st.call_t is None or st.idle_t is None:
        return problems
    lim = VS_PERIOD + VS_SLACK
    if not st.vs:
        if st.idle_t - st.call_t > lim:
            problems.append(f"{who}: {st.idle_t - st.call_t} cycles and no vertical blank logged")
        return problems
    if st.vs[0] - st.call_t > lim or st.idle_t - st.vs[-1] > lim:
        problems.append(f"{who}: a vertical blank is missing at the start or the end of the step")
    for a, b in zip(st.vs, st.vs[1:]):
        if abs((b - a) - VS_PERIOD) > VS_SLACK:
            problems.append(f"{who}: two vertical blanks {b - a} cycles apart (one is missing or extra)")
            break
    return problems


def ready_at(start, trans, i, t):
    """Was event `i` ready at time `t` of the step (already delivered, so a DeliverEvent then has nothing to store)?"""
    status = start[i]
    for x in trans.get(i, []):
        if x[0] > t:
            break
        status = x[2]
    return status == READY


def event_problems(plan, logs):
    """The kernel's event state replayed in log order, step by step.

    From the setup step on every step carries the 8 status words read straight from RAM at its start (`evs call`) and its end (`evs idle`),
    the probe's own count of the stores it saw per event (`evn`) and the `evw` lines; the replay of the lines (stores of 0x4000 and 0x2000
    alternating per event, every store decoded) must lead from the start state to the end state and add up to the counts, and the start
    state must be the previous step's end state. In a wait step every transition of a ready event to busy is matched with its own
    `TestEvent` hit (the last store of that event before the hit, within POLL_GAP) and every hit with its own transition. Every step carries
    `kbn`, the probe's count of the B-vector calls (the breakpoint is live from the first step on): the `kb` lines must add up to it, each
    must name an opened event, a DeliverEvent of an opened event must be followed by the stores it causes (a ready store of a matching
    event within DELIVER_WINDOW, or the event already ready) and a ready store of a software-class event (0..3) must be preceded by one."""
    problems = []
    setup_k = next((k for k, p in enumerate(plan) if p.get("setup")), None)
    state = None                                 # {event: status} at the end of the last step
    for k, (p, st) in enumerate(zip(plan, logs)):
        who = f"step {k + 1} ({st.case}/{st.tag})"
        live = setup_k is not None and k >= setup_k          # the status-word breakpoints exist from the setup step's end of opens
        # --- the B vector (live in every step)
        if st.kbn is None:
            problems.append(f"{who}: no B-vector counts")
        else:
            nd, nu = sum(1 for f, *_ in st.kb if f == 7), sum(1 for f, *_ in st.kb if f == 0x20)
            if (nd, nu) != st.kbn:
                problems.append(f"{who}: the probe counted {st.kbn[0]} DeliverEvent and {st.kbn[1]} UnDeliverEvent calls through the B vector, "
                                f"the log has {nd} and {nu}")
        for f, a0, a1, _a2, _t in st.kb:
            if (a0, a1) not in EVENTS:
                problems.append(f"{who}: a B-vector call for class {a0:#x} spec {a1:#x}, which is no event the stub opened")
                break
        # --- the status words
        if not live:
            if st.evw or st.evs_call or st.evs_idle or st.evn or st.pollhits:
                problems.append(f"{who}: event observations before the event table is known")
            continue
        if st.evs_idle is None:
            problems.append(f"{who}: no end state of the event control blocks")
        if st.evn is None:
            problems.append(f"{who}: no store counts")
        if k == setup_k:
            if st.evs_call is not None:
                problems.append(f"{who}: a start state in the setup step")
            start = {e[0]: e[3] for e in st.evcb if e[3] is not None}
            if sorted(start) != list(range(8)):
                continue             # table_problems said so
        else:
            if st.evs_call is None:
                problems.append(f"{who}: no start state of the event control blocks")
                continue
            start = dict(enumerate(st.evs_call))
            if state is not None and start != state:
                problems.append(f"{who}: the event states at its start differ from those at the end of the step before")
        cur = dict(start)
        counts = {"r": [0] * 8, "b": [0] * 8, "o": [0] * 8}
        trans = {}                                # event -> [(t, from, to)] in order
        last_t = st.call_t if st.call_t is not None else 0
        for kind, _idx, t in st.seq:
            if t < last_t:
                problems.append(f"{who}: the log's {kind} line at t={t} is out of order")
                break
            last_t = t
        for i, status, _pc, t in st.evw:
            if not 0 <= i < 8:
                problems.append(f"{who}: a store to event {i}, which does not exist")
                continue
            if status is None:
                problems.append(f"{who}: a store to event {i}'s status at t={t} whose value was not decoded")
                counts["o"][i] += 1
                continue
            if status not in (READY, BUSY):
                problems.append(f"{who}: a store of {status:#x} to event {i}'s status at t={t}, neither ready nor busy")
                counts["o"][i] += 1
                continue
            counts["r" if status == READY else "b"][i] += 1
            if status == cur[i]:
                problems.append(f"{who}: event {i} stored {status:#x} twice in a row at t={t} (a transition this tool does not classify)")
            trans.setdefault(i, []).append((t, cur[i], status))
            cur[i] = status
        if st.evs_idle is not None and [cur[i] for i in range(8)] != st.evs_idle:
            problems.append(f"{who}: the replay of the status stores ends in {[hex(cur[i]) for i in range(8)]}, the control blocks read "
                            f"{[hex(w) for w in st.evs_idle]}")
        if st.evn is not None and counts != st.evn:
            problems.append(f"{who}: the log's status stores per event {counts} differ from the probe's own count {st.evn}")
        if st.evs_idle is not None:
            state = dict(enumerate(st.evs_idle))
        # --- the TestEvent hits of a wait step: one transition each
        if p.get("wait"):
            claimed = set()
            for i, t in st.pollhits:
                prior = [x for x in trans.get(i, []) if x[0] <= t]
                if not prior or prior[-1][1:] != (READY, BUSY) or t - prior[-1][0] > POLL_GAP:
                    problems.append(f"{who}: the TestEvent hit on event {i} at t={t} does not follow the kernel's store taking it from ready to busy")
                elif (i, prior[-1]) in claimed:
                    problems.append(f"{who}: two TestEvent hits on event {i} for one ready-to-busy transition (t={prior[-1][0]})")
                else:
                    claimed.add((i, prior[-1]))
            for i, tr in trans.items():
                for x in tr:
                    if x[1:] == (READY, BUSY) and (i, x) not in claimed:
                        problems.append(f"{who}: event {i} went from ready to busy at t={x[0]} and no TestEvent hit explains it")
        # --- DeliverEvent and the stores it causes
        sw = [(t, (a0, a1)) for f, a0, a1, _a2, t in st.kb if f == 7]
        for t, key in sw:
            idxs = [i for i, e in enumerate(EVENTS) if e == key]
            if not any(ready_at(start, trans, i, t) or any(x[0] >= t and x[0] - t <= DELIVER_WINDOW and x[2] == READY for x in trans.get(i, []))
                       for i in idxs):
                problems.append(f"{who}: DeliverEvent({key[0]:#x}, {key[1]:#x}) at t={t} caused no ready store of a matching event")
        for i in range(4):
            for x in trans.get(i, []):
                if x[2] == READY and not any(t <= x[0] and x[0] - t <= DELIVER_WINDOW and key == EVENTS[i] for t, key in sw):
                    problems.append(f"{who}: software-class event {i} became ready at t={x[0]} with no DeliverEvent through the B vector before it")
    return problems


def validate(plan, logs, raw, text):
    """The evidence a PASS needs, as a list of problems (empty: the run is complete). The *values* seen are never judged here, only that
    each observation the plan asks for is there, that two observers of the same fact agree and that the event state, replayed in order,
    is consistent (`event_problems`)."""
    problems = []
    m = re.fullmatch(r"PASS steps=(\d+)", text)
    if not m or int(m.group(1)) != len(plan):
        problems.append(f"result line {text!r} does not say PASS steps={len(plan)}")
    if not has_done_marker(raw):
        problems.append("no final `done` marker in the log")
    if len(logs) != len(plan):
        problems.append(f"{len(logs)} of {len(plan)} steps logged")
    setup_seen = False
    last_open = 0xFFFFFFFF
    for i, (p, st) in enumerate(zip(plan, logs)):
        who = f"step {i + 1} ({st.case}/{st.tag})"
        want = (p["case"], p["tag"], p["fn"], ([a & 0xFFFFFFFF for a in p.get("args", ())] + [0] * 4)[:4], p.get("delay", 0))
        got_args = list(st.args)
        if p.get("fd"):
            # the descriptor argument is what the last open returned (the log shows the value the probe put there)
            if got_args[p["fd"] - 1] != last_open:
                problems.append(f"{who}: the descriptor argument {got_args[p['fd'] - 1]:#x} is not the last open's return")
            got_args[p["fd"] - 1] = want[3][p["fd"] - 1]
        if (st.case, st.tag, st.fn, got_args, st.delay) != want:
            problems.append(f"{who}: the log's identity does not match the plan's")
            continue
        if p.get("opens") and st.ret is not None:
            last_open = st.ret[0]
        if st.calls != 1 or st.call_t is None:
            problems.append(f"{who}: {st.calls} calls logged, 1 planned")
        if st.ret is None:
            problems.append(f"{who}: no return line")
        elif st.call_t is not None and st.ret[2] - st.ret[1] != st.call_t:
            problems.append(f"{who}: the return's cycle count does not start at the call")
        if st.idle_t is None:
            problems.append(f"{who}: no idle line (the step never finished)")
        elif st.ret is not None and st.idle_t < st.ret[2]:
            problems.append(f"{who}: the idle line is before the return")
        if st.sio is None:
            problems.append(f"{who}: no serial-port counts")
        if p.get("wait"):
            if st.wait is None:
                problems.append(f"{who}: no wait line")
            else:
                hits = st.pollhits
                if len(hits) != st.wait["hits"]:
                    problems.append(f"{who}: the stub counted {st.wait['hits']} TestEvent hits, the probe logged {len(hits)}")
                if [h for h, _ in hits][:16] != st.wait["seen"]:
                    problems.append(f"{who}: the stub's hit order {st.wait['seen']} differs from the probe's {[h for h, _ in hits][:16]}")
                mask = 0
                for h, _ in hits:
                    mask |= 1 << h
                if mask != st.wait["mask"]:
                    problems.append(f"{who}: the mask {st.wait['mask']:#x} is not the one of the logged hits {mask:#x}")
                if st.wait["rounds"] < 1:
                    problems.append(f"{who}: no rounds")
        elif st.wait is not None or st.pollhits:
            problems.append(f"{who}: wait observations in a step that does not wait")
        for tag, addr, n in p.get("look", ()):
            if tag not in st.mem or st.mem[tag][0] != addr or len(st.mem[tag][1]) != n:
                problems.append(f"{who}: the memory look {tag!r} is missing or of the wrong size")
        for tag, addr, n in p.get("hashes", ()):
            if tag not in st.hashes or st.hashes[tag][:2] != (addr, n):
                problems.append(f"{who}: the hash {tag!r} is missing or of the wrong range")
        if p.get("setup"):
            setup_seen = True
            problems += table_problems(who, st)
        problems += vs_problems(who, st)
    if plan and any(p.get("setup") for p in plan) and not setup_seen:
        problems.append("the setup step was not logged")
    if len(logs) == len(plan):
        problems += event_problems(plan, logs)
    return problems


# --- the printed record --------------------------------------------------------------------------------------------------------------

def ename(i):
    cls, spec = EVENTS[i]
    return f"{CLASS_NAMES[cls]}/{SPEC_NAMES[spec]}"


def vblanks_between(st, t0, t1):
    """The vertical blanks of the step in (t0, t1]."""
    return sum(1 for v in st.vs if t0 < v <= t1)


def cyc(n, unit):
    return f"{n}c" if unit == 1 else f"{n / unit:.1f}t"


def brief(st, unit=TICK, full=False):
    """One line per step: return value and duration, then the kernel's stores of the ready status per event (count, first and last time
    from the call; `full`: every store, ready and busy), the TestEvent hits, the B-calls and the counts."""
    if st.ret is None or st.call_t is None:
        return f"{st.case}/{st.tag}: no return"
    ret = st.ret[0]
    sret = "-1" if ret == 0xFFFFFFFF else f"{ret:#x}"
    parts = [f"{st.case}/{st.tag}: ret={sret} {cyc(st.ret[1], unit)} ({vblanks_between(st, st.call_t, st.ret[2])} vblank)"]
    ev = []
    if full:
        for i, status, _pc, t in st.evw:
            what = {READY: "ready", BUSY: "busy"}.get(status, f"{status:#x}" if status is not None else "?")
            ev.append(f"{ename(i)} {what} +{cyc(t - st.call_t, unit)}/{vblanks_between(st, st.call_t, t)}vb")
    else:
        for i in range(8):
            ts = [t for k, status, _pc, t in st.evw if k == i and status == READY]
            if ts:
                span = f"+{cyc(ts[0] - st.call_t, unit)}" if len(ts) == 1 else f"+{cyc(ts[0] - st.call_t, unit)}..+{cyc(ts[-1] - st.call_t, unit)}"
                ev.append(f"{ename(i)} ready x{len(ts)} {span}")
    if ev:
        parts.append("kernel: " + ", ".join(ev))
    if st.pollhits:
        parts.append("polled: " + ", ".join(f"{ename(i)} +{cyc(t - st.call_t, unit)}" for i, t in st.pollhits))
    if st.wait:
        parts.append(f"rounds={st.wait['rounds']}")
    if st.kb:
        dl = [f"Deliver({a0:#x},{a1:#x})" for f, a0, a1, _a2, _t in st.kb if f == 7]
        und = sum(1 for f, *_ in st.kb if f != 7)
        parts.append("B-calls: " + ", ".join(dl + ([f"UnDeliver x{und}"] if und else [])))
    parts.append(f"sio tx={st.sio['txw']} rx={st.sio['rxr']} ctl={st.sio['ctlw']}" if st.sio else "sio ?")
    for tag, (addr, data) in st.mem.items():
        if tag.startswith("dirent"):
            name = data[:20].split(b"\0")[0].decode("ascii", "replace")
            size = int.from_bytes(data[0x18:0x1C], "little")
            parts.append(f"dirent name={name!r} size={size}" if name.isprintable() else f"dirent untouched (size word {size:#x})")
    for tag, (addr, n, h) in st.hashes.items():
        parts.append(f"hash {tag}={h:#010x}/{n}")
    return "  ".join(parts)


def bvector_summary(logs):
    """One line of facts from validated logs: the calls through the B vector by class, and the ready stores by class (the evidence for
    "software delivery passes the B vector, hardware delivery does not": every software-class ready store has its DeliverEvent before it,
    `event_problems`; the hardware class has no DeliverEvent at all)."""
    deliver = {c: 0 for c in CLASS_NAMES}
    undeliver = 0
    ready = {c: 0 for c in CLASS_NAMES}
    for st in logs:
        for f, a0, _a1, _a2, _t in st.kb:
            if f == 7:
                deliver[a0] = deliver.get(a0, 0) + 1
            else:
                undeliver += 1
        for i, status, _pc, _t in st.evw:
            if status == READY and 0 <= i < 8:
                ready[EVENTS[i][0]] += 1
    cls = lambda d: ", ".join(f"{CLASS_NAMES[c]} {n}" for c, n in d.items())  # noqa: E731
    return f"B vector: DeliverEvent {cls(deliver)}; UnDeliverEvent {undeliver}; ready stores {cls(ready)}"


def capture_plan(variant, only=None):
    """The plan of `variant` resolved against the built ELF and the assembled stub (what a retained capture is judged against)."""
    for p in (ELF,):
        if not Path(p).is_file():
            raise SetupError(f"{p} is missing: run `make` first")
    symbols = {n: a for n, a, _, _ in smoke.elf_symbols(ELF)}
    parent = buildpath.Preflight(rc.under_build, SetupError).scratch(SCRATCH_PARENT)
    try:
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-libcard-", dir=parent))
    except OSError as e:
        raise SetupError(f"scratch directory {SCRATCH_PARENT}: {e.strerror or e}") from e
    try:
        _flat, syms = build_stub(work)
    finally:
        shutil.rmtree(work, ignore_errors=True)

    def addr_of(x):
        if x in syms:
            return syms[x]
        if x in symbols:
            return symbols[x]
        raise SetupError(f"no symbol {x} (the stub or {ELF})")

    return resolve_plan(make_steps(variant, only), addr_of)


def revalidate(variant, path, only=None):
    """(problems, logs) of a retained capture `path` against the plan of `variant`: no Redux."""
    text = Path(path).read_text()
    pl = capture_plan(variant, only)
    try:
        logs = parse_log(text)
    except ValueError as e:
        return [f"the log does not parse: {e}"], []
    return validate(pl, logs, text, f"PASS steps={len(pl)}"), logs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--variant", action="append", choices=sorted(VARIANT_CASES), help="present (both slots hold a card; default), swapped (the same with slot 2 first: whether a difference between the slots is the slot or the order) nocard (slot 2 empty), infoq (when `_card_info` refuses) or loadq (what `_card_load`'s duration depends on); repeatable")
    ap.add_argument("--cue", default=str(DEFAULT_CUE), help="the disc image in the drive (default build/us/MML.cue; read-only)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="raw logs (default build/pc/libcard; must be under build/)")
    ap.add_argument("--only", action="append", metavar="CASE", help="only this case (and init, idle); cases: " + " ".join(CASES))
    ap.add_argument("--timeout", type=float, default=900.0)
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--list", action="store_true", help="list the steps and exit")
    ap.add_argument("--revalidate", metavar="DIR", help="no Redux: validate the retained captures DIR/<variant>.log (DIR under build/) against the current plan and print the record")
    ap.add_argument("--cycles", action="store_true", help="times in CPU cycles instead of model ticks")
    ap.add_argument("--full", action="store_true", help="every store to an event's status word, not a count per event")
    args = ap.parse_args(argv)
    global WAIT_ROUNDS
    try:
        variants = args.variant or ["present"]
        if args.only:
            unknown = [c for c in args.only if c not in CASES]
            if unknown:
                raise SetupError("unknown case(s) " + " ".join(unknown) + "; cases: " + " ".join(CASES))
        plans = {v: make_steps(v, args.only) for v in variants}
        if args.list:
            for v, steps in plans.items():
                for s in steps:
                    print(f"{v}: {s['case']}: {s['tag']}")
            return 0
        if args.revalidate:
            rcode = 0
            for v in variants:
                log_path = Path(args.revalidate) / f"{v}.log"
                if not log_path.is_file():
                    raise SetupError(f"{log_path}: no retained capture")
                problems, logs = revalidate(v, log_path, args.only)
                print(f"== {v}: " + ("revalidated, evidence complete" if not problems else f"EVIDENCE INCOMPLETE ({len(problems)} problems)"))
                bios_path = Path(args.revalidate) / f"{v}.bios"
                if bios_path.is_file() and not bios_path.is_symlink():
                    print("   capture " + bios_path.read_text(errors="replace").strip()[:200].replace("bios ", "BIOS ", 1))
                else:
                    print("   capture BIOS not recorded (no " + bios_path.name + ")")
                for problem in problems[:10]:
                    print(f"   {problem}")
                if logs and not problems:
                    print(bvector_summary(logs))
                    for st in logs:
                        print(brief(st, 1 if args.cycles else TICK, args.full))
                rcode = rcode or (1 if problems else 0)
            return rcode
        redux = os.path.abspath(args.redux)
        cue = os.path.abspath(args.cue)
        if not Path(redux).is_file():
            raise SetupError(f"no Redux binary {args.redux} (make redux)")
        pre = buildpath.Preflight(rc.under_build, SetupError)
        out = pre.dir(args.out, "--out")
        for v in variants:
            pre.file(out / f"{v}.log", "the final log")
            pre.file(out / f"{v}.bios", "the BIOS record")
        parent = pre.scratch(SCRATCH_PARENT)
        try:
            out.mkdir(parents=True, exist_ok=True)
        except OSError as e:
            raise SetupError(f"--out {out}: {e.strerror or e}") from e
        rcode = 0
        bioses, mixed = [], False
        for v in variants:
            try:
                parent.mkdir(parents=True, exist_ok=True)
                work = Path(tempfile.mkdtemp(prefix="mml-libcard-", dir=parent))
            except OSError as e:
                raise SetupError(f"scratch directory {SCRATCH_PARENT}: {e.strerror or e}") from e
            try:
                ok, msg, logs, bios = run_plan(redux, v, cue, plans[v], work, args.timeout)
                rc.write_output_file(out / f"{v}.log", (work / "probe.log").read_text() if (work / "probe.log").is_file() else "")
                # the probe log is parsed strictly (and revalidated), so the BIOS has a file of its own beside it
                rc.write_output_file(out / f"{v}.bios", smoke.bios_record(bios), "the BIOS record")
            finally:
                shutil.rmtree(work, ignore_errors=True)
            if ok:
                msg = f"{msg} ({smoke.bios_text(bios)})"
            print(f"== {v}: {msg}")
            if ok:
                print(bvector_summary(logs))
            for st in logs:
                print(brief(st, 1 if args.cycles else TICK, args.full))
            bioses.append(bios)
            _, why = smoke.common_bios(bioses)
            if why and not mixed:
                mixed = True      # the runs' own logs and BIOS records stay: they are the diagnostic
                print(f"redux_libcard: FAILED: {v}: {why} (a measurement that mixes BIOSes is not one measurement; see the .bios files in {out})", file=sys.stderr)
                rcode = 1
            if not ok:
                print(f"redux_libcard: {v} FAILED: {msg} (raw log: {out / (v + '.log')})", file=sys.stderr)
                rcode = 1
        return rcode
    except SetupError as e:
        print(f"redux_libcard: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_libcard: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_libcard: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
