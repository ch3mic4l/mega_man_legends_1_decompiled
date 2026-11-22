#!/usr/bin/env python3
"""Measure the original memory-card library in PCSX-Redux (docs/pc-card.md, "Memory card", "Measured record"; M7 task 19, part 1).

    .venv/bin/python tools/pc/redux_libcard.py [--variant present|nocard ...] [--only CASE ...] [--out build/pc/libcard]
                                               [--timeout S] [--redux PATH] [--list] [--full] [--revalidate DIR]

The library is a black box here: a stub of ours (tools/pc/redux/libcard_stub.S, assembled under build/) is put into RAM after the game's
own crt0 has run (`-exe` of the built ROCK_NEO.EXE, byte-identical to the original) and calls the game's own card functions (libcard's
InitCARD / StartCARD / _bu_init / _card_info / _card_load / _card_clear / _new_card / _card_write, the BIOS file calls open / read /
write / close / format / firstfile / nextfile on "bu00:" and "bu10:", and VSync) with chosen arguments, one per step, in the order the
game's own card layer (Card_init .. Card_write_sector_zero) uses them. The 8 card events the game opens (classes 0xF4000001 and 0xF0000011,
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
import mcd_inspect  # noqa: E402
import psxexe  # noqa: E402
import redux_libcd as rc  # noqa: E402
import redux_rand  # noqa: E402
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
                "r_setup_events", "r_wait_all", "r_spin", "r_peek")
CYCLES_PER_SECOND = rc.CYCLES_PER_SECOND
TICK = rc.TICK                           # one CD model tick (1/9000 s) in CPU cycles
VBLANK = CYCLES_PER_SECOND / 60          # the nominal 60 Hz frame; the measured vblanks (`vs` lines) are what the tool counts
DATA = rc.DATA                           # buffers: below the stub (0x801E0000), above anything crt0 and the libraries use

# the 8 events, in the stub's order (class, spec): what the game's Card_init opens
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

def step(case, tag, fn, *args, delay=0, setup=False, wait=False, pre=(), fill=(), look=(), hashes=(), expect=None, fd=None, opens=False,
         cards=()):
    """One step: `fn` is a symbol (the game's library or the stub's), `args` ints or symbol names; `expect` a dict of what `validate`
    demands beyond the common observations (`EXPECT_KEYS`): `ret` `"fd"` (the call returned a descriptor, not -1) or `"nonzero"` (the
    call returned something other than 0): a trial's set-up step must have worked, or the trial measured an invalid-descriptor path;
    `start_ready` [event indices]: exactly those events' status words read ready at the step's start (every other one is not): the stale
    flags the trial is about.
    `opens`: the step is an `open` whose return is a file descriptor (True: the
    last one; a string: also remembered under that name); `fd`: the 1-based position of an argument that is the descriptor the last
    `open` returned, or `(position, name)` for the one a named `open` returned (the plan cannot know it; the probe fills it in and the
    log shows the value). `cards`: [(tag, slot)], the card files to copy and describe at the end of the step (tags unique in a plan)."""
    return dict(case=case, tag=tag, fn=fn, args=list(args), delay=delay, setup=setup, wait=wait, pre=list(pre), fill=list(fill),
                look=list(look), hashes=list(hashes), expect=expect or {}, fd=fd, opens=opens, cards=list(cards))


EXPECT_KEYS = ("ret", "start_ready")


def fd_spec(fd):
    """(argument position, name of the `open` it takes the descriptor of or None) from a step's `fd`."""
    if not fd:
        return None, None
    return (fd, None) if isinstance(fd, int) else tuple(fd)


def wait_step(case, tag, rounds=None, quiet=None, mask=None, **kw):
    """A wait of the stub's `r_wait_all`; `mask`: the events it tests (bit i = event i; None = all 8; SW_MASK / HW_MASK the game's classes)."""
    args = [WAIT_ROUNDS if rounds is None else rounds, WAIT_QUIET if quiet is None else quiet]
    if mask is not None:
        args.append(mask)
    return step(case, tag, "r_wait_all", *args, wait=True, **kw)


REST = 40                  # vertical blanks of rest before a stale trial's producer
PEEK_ROUNDS = 300000       # `r_peek`'s budget: far more than the 3 vertical blanks the slowest delivery needs


def peek_step(case, tag, mask, **kw):
    """The stub's `r_peek`: returns (event index + 1) once one of the `mask` events is ready, reading the status words only (nothing is taken)."""
    return step(case, tag, "r_peek", PEEK_ROUNDS, mask, **kw)


def common_data():
    """What every plan writes into RAM first: the strings, the pad buffers, the card sector and the pattern."""
    pre = []
    for s in (0, 1):
        pre.append((STR_SCAN[s], cstr(f"bu{s}0:*")))
        pre.append((STR_FMT[s], cstr(f"bu{s}0:")))
        for n in (0, 1):
            pre.append((FILE_NAMES[(s, n)], cstr(fname(s, n))))
    for t, a in T1_ADDR.items():
        pre.append((a, cstr(t)))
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
    """The game's card check (Card_ready_check and its siblings), one library call per step, each followed by a wait."""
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
    """File traffic the way Card_free_blocks / Card_file_write / Card_file_read / Card_format make it: scan, open for write (a miss), create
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


# --- T1: the images, the game's own sequences, the stale starts (docs/pc-card.md, "Memory card", "T1 results") ------------------------

SW_MASK, HW_MASK = 0x0F, 0xF0      # r_wait_all's events: the four software / the four hardware ones (the game's two waiters' classes)

# strings of the T1 cases, one fixed address each (all of ours); per slot s: the five save names, patterns, three more names, eight stale-test names
T1_STRINGS = []
for _s in (0, 1):
    _p = f"bu{_s}0:"
    T1_STRINGS += [_p + f"BASLUS-00603-DASH0{k}" for k in range(5)]
    T1_STRINGS += [_p + t for t in ("BASLUS*", "BESLES*", "BASLUS-00603-DASH0?", "BESLES-00001OTHER", "BESLES-00001GONE", "NOSUCH-FILE")]
    T1_STRINGS += [_p + f"BASLUS-00603-STL0{k}" for k in range(8)]
T1_ADDR = {t: DATA + 0x600 + 0x30 * k for k, t in enumerate(T1_STRINGS)}
assert len(T1_STRINGS) * 0x30 <= 0x1A00 and len(set(T1_STRINGS)) == len(T1_STRINGS)


def sv(text):
    return T1_ADDR[text]


def save_name(slot, k):
    return sv(f"bu{slot}0:BASLUS-00603-DASH0{k}")


def stale_name(slot, k):
    return sv(f"bu{slot}0:BASLUS-00603-STL0{k}")


def pat(slot, text):
    return STR_SCAN[slot] if text == "*" else sv(f"bu{slot}0:{text}")


def card_snap(c, tag, slot, **kw):
    """A step that does nothing (`VSync(0)`) and copies the card file of `slot` at its end (a card file is rewritten by Redux after every
    sector it changes, so the copy at the end of a step that waited is what the BIOS has done)."""
    return step(c, tag, "VSync", 0, cards=[(f"{c}:{tag}", slot)], **kw)


def aflush(c, tag, **kw):
    return wait_step(c, tag, rounds=1, quiet=0, **kw)


def sflush(c, tag, **kw):
    return wait_step(c, tag, rounds=1, quiet=0, mask=SW_MASK, **kw)


def hflush(c, tag, **kw):
    return wait_step(c, tag, rounds=1, quiet=0, mask=HW_MASK, **kw)


def swait(c, tag, **kw):
    return wait_step(c, tag, mask=SW_MASK, **kw)


def hwait(c, tag, **kw):
    return wait_step(c, tag, mask=HW_MASK, **kw)


def ready_steps(c, slot, p="", long_wait=True):
    """The game's ready check (Card_ready_check, the card present and formatted): VSync(0); SW flush; _card_info; SW wait; SW flush;
    _card_load; VSync(72); SW wait; then one more wait over all eight events (the HW IOE, the end of the load)."""
    ch = chan(slot)
    st = [step(c, f"{p}sync", "VSync", 0), sflush(c, f"{p}sw-flush-1"),
          step(c, f"{p}info", "_card_info", ch), swait(c, f"{p}sw-wait-info"),
          sflush(c, f"{p}sw-flush-2"), step(c, f"{p}load", "_card_load", ch), step(c, f"{p}VSync-72", "VSync", 72),
          swait(c, f"{p}sw-wait-load")]
    if long_wait:
        st.append(wait_step(c, f"{p}wait-rest"))
    return st


def new_branch_steps(c, slot, p=""):
    """The NEW branch of Card_ready_check as 3.2 gives it, call for call: VSync(0); SW flush; _card_info; SW wait (the NEW trigger is not
    producible in Redux: it takes IOE); HW flush; _card_clear; HW wait; SW flush; _card_load; VSync(72); SW wait; the rest."""
    ch = chan(slot)
    return [step(c, f"{p}sync", "VSync", 0), sflush(c, f"{p}sw-flush-1"),
            step(c, f"{p}info", "_card_info", ch), swait(c, f"{p}sw-wait-info"),
            hflush(c, f"{p}hw-flush"), step(c, f"{p}clear", "_card_clear", ch), hwait(c, f"{p}hw-wait-clear"),
            sflush(c, f"{p}sw-flush-2"), step(c, f"{p}load", "_card_load", ch), step(c, f"{p}VSync-72", "VSync", 72),
            swait(c, f"{p}sw-wait-load"), wait_step(c, f"{p}wait-rest")]


def case_ready1():
    c = "ready1"
    return ready_steps(c, 0, "r1-") + ready_steps(c, 0, "r1b-")


def case_ready2():
    c = "ready2"
    return ready_steps(c, 1, "r2-")


def case_newbr1():
    c = "newbr1"
    return new_branch_steps(c, 0, "n1-") + new_branch_steps(c, 1, "n2-")


def case_loadc():
    """Loads to completion in the four shapes that ended incomplete: after `_card_clear` and an info (status), after an info alone, after
    a clear (infoq), and the game's own ready; each load is followed by the game's VSync(72), a wait and a second, long wait."""
    c = "loadc"
    st = []
    for slot in (0, 1):
        ch = chan(slot)
        k = slot + 1
        st += [step(c, f"a{k}-sync", "VSync", 0), aflush(c, f"a{k}-flush"),
               step(c, f"a{k}-clear", "_card_clear", ch), wait_step(c, f"a{k}-wait-clear"),
               step(c, f"a{k}-info", "_card_info", ch), wait_step(c, f"a{k}-wait-info"),
               step(c, f"a{k}-load", "_card_load", ch), step(c, f"a{k}-VSync-72", "VSync", 72), wait_step(c, f"a{k}-wait-load"),
               wait_step(c, f"a{k}-wait-load-2")]
    for slot in (0, 1):
        ch = chan(slot)
        k = slot + 1
        st += [step(c, f"b{k}-sync", "VSync", 0), aflush(c, f"b{k}-flush"),
               step(c, f"b{k}-info", "_card_info", ch), wait_step(c, f"b{k}-wait-info"),
               step(c, f"b{k}-load", "_card_load", ch), step(c, f"b{k}-VSync-72", "VSync", 72), wait_step(c, f"b{k}-wait-load"),
               wait_step(c, f"b{k}-wait-load-2")]
    st += ready_steps(c, 0, "g1-") + ready_steps(c, 1, "g2-")
    st.append(wait_step(c, "wait-last"))
    return st


def case_newc1():
    """The change-flag branch's trigger as far as Redux can give it: the first card calls with no `_bu_init` before (the init case here
    leaves it out), both slots; then the game's ready and, as a second contact, the NEW branch's calls."""
    c = "newc1"
    return ([step(c, "info-1", "_card_info", chan(0)), wait_step(c, "wait-info-1"),
             step(c, "info-2", "_card_info", chan(1)), wait_step(c, "wait-info-2")]
            + ready_steps(c, 0, "r1-") + new_branch_steps(c, 0, "n1-"))


def case_newc2():
    """What the change flag and `_new_card` do, on slot 2 (the flag is still set there: `newc1` never touched it): an info (control);
    `_new_card` and then a load; an info; `_new_card` and then an info; a load; `_card_write` of frame 63 alone (no `_new_card`) and then
    an info and a load; the card file is copied before the write and after it."""
    c = "newc2"
    ch = chan(1)

    def info(tag):
        return [step(c, f"{tag}-info", "_card_info", ch), wait_step(c, f"{tag}-wait-info")]

    def load(tag):
        return [step(c, f"{tag}-load", "_card_load", ch), step(c, f"{tag}-VSync-72", "VSync", 72), wait_step(c, f"{tag}-wait-load"),
                wait_step(c, f"{tag}-wait-load-2")]

    def new(tag):
        return [step(c, f"{tag}-new", "_new_card"), aflush(c, f"{tag}-flush")]

    return ([step(c, "sync", "VSync", 0), aflush(c, "flush-0")] + info("c0")
            + new("a") + load("a1") + info("a2")
            + new("b") + info("b1") + load("b2")
            + [card_snap(c, "snap-before", 1), step(c, "_card_write", "_card_write", ch, 63, CARD_BUF),
               wait_step(c, "wait-card-write")] + info("w1") + load("w2") + [card_snap(c, "snap-after", 1)])


def case_initn():
    c = "initn"
    st = [s for s in case_init() if s["tag"] != "_bu_init"]
    for s in st:
        s["case"] = c
    return st


def case_fresh1():
    """A Redux card file nobody made for it: both are read at the start, before any card call, after the game's ready, after a `firstfile`."""
    c = "fresh1"
    return ([card_snap(c, "snap-boot-1", 0), card_snap(c, "snap-boot-2", 1)]
            + ready_steps(c, 0, "r1-") + [card_snap(c, "snap-ready-1", 0),
                                          step(c, "firstfile", "firstfile", STR_SCAN[0], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent")),
                                          step(c, "open-miss", "open", FILE_NAMES[(0, 0)], 1, opens=True)])


def case_bad(name="bad1", fmt=False):
    """A card the BIOS should refuse: the game's ready sequence, the status calls, `firstfile`, `open` (a miss, a create), then (`fmt`)
    `format` and the ready sequence again."""
    c = name
    ch = chan(0)
    st = [card_snap(c, "snap-start", 0)]
    st += ready_steps(c, 0, "r1-")
    st += [step(c, "firstfile-1", "firstfile", STR_SCAN[0], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent"))]
    st += [step(c, f"nextfile-1{k}", "nextfile", DIR, look=dir_look("dirent")) for k in "abcd"]
    st += [step(c, "open-read", "open", save_name(0, 0), 1, opens=True),
           step(c, "close-read", "close", 0, fd=1),
           step(c, "open-create", "open", save_name(0, 1), (1 << 16) | 0x200, opens=True),
           step(c, "close-create", "close", 0, fd=1),
           aflush(c, "flush-files"),
           card_snap(c, "snap-files", 0),
           step(c, "load-direct", "_card_load", ch), step(c, "VSync-72", "VSync", 72), wait_step(c, "wait-load-direct")]
    if fmt:
        st += [step(c, "format", "format", STR_FMT[0]), wait_step(c, "wait-format"), card_snap(c, "snap-format", 0),
               step(c, "firstfile-2", "firstfile", STR_SCAN[0], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent"))]
        st += ready_steps(c, 0, "r2-")
        st.append(card_snap(c, "snap-end", 0))
    return st


def case_unf1():
    return case_bad("unf1", True)


def case_bad1():
    return case_bad("bad1")


def case_pop1():
    """The populated card read-only: the walks and the DIRENTRY fields: `*`, a title prefix, a `?` pattern, the other title's name, the
    deleted name, a name that does not exist."""
    c = "pop1"
    st = [card_snap(c, "snap-start", 0)]
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))

    def walk(tag, pattern, n):
        st.append(step(c, f"first-{tag}", "firstfile", pat(0, pattern), DIR, **d))
        for i in range(n):
            st.append(step(c, f"next-{tag}-{i + 1}", "nextfile", DIR, look=dir_look("dirent")))

    walk("all", "*", 5)
    walk("basl", "BASLUS*", 3)
    walk("besl", "BESLES*", 2)
    walk("q", "BASLUS-00603-DASH0?", 3)
    walk("other", "BESLES-00001OTHER", 1)
    walk("gone", "BESLES-00001GONE", 1)
    walk("none", "NOSUCH-FILE", 1)
    return st


def case_game1():
    """The game's own file traffic on the populated card (one 8 KiB block per save, the five names, sizes 0x180 and 0x1F00): `Card_file_read`
    (load: open 1, read, close) for DASH00 at 0x180 and 0x1F00, `Card_file_write` (save: open 2, write, close; on a miss the create, close,
    open 2, write, close) for each of the five names."""
    c = "game1"
    st = [card_snap(c, "snap-start", 0)]
    st += ready_steps(c, 0, "ready-")
    n80, n1f = 0x180, 0x1F00

    def load(tag, k, n):
        return [step(c, f"open-r-{tag}", "open", save_name(0, k), 1, opens=True),
                step(c, f"read-{tag}", "read", 0, DST, n, fd=1, fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, n)]),
                wait_step(c, f"wait-read-{tag}", hashes=[("dst", DST, n)]),
                step(c, f"close-r-{tag}", "close", 0, fd=1)]

    st += load("a", 0, n80) + load("b", 0, n1f)
    for k in range(5):
        nm = save_name(0, k)
        st += [step(c, f"open-w-{k}", "open", nm, 2, opens=True)]
        if k in (0, 2):                               # the populated card has DASH00 and DASH02
            st += [step(c, f"write-{k}", "write", 0, SRC, n1f, fd=1, hashes=[("src", SRC, n1f)]),
                   wait_step(c, f"wait-write-{k}"), step(c, f"close-w-{k}", "close", 0, fd=1)]
        else:
            st += [step(c, f"create-{k}", "open", nm, (1 << 16) | 0x200, opens=True),
                   step(c, f"close-create-{k}", "close", 0, fd=1),
                   step(c, f"open-w2-{k}", "open", nm, 2, opens=True),
                   step(c, f"write-{k}", "write", 0, SRC, n1f, fd=1, hashes=[("src", SRC, n1f)]),
                   wait_step(c, f"wait-write-{k}"), step(c, f"close-w-{k}", "close", 0, fd=1)]
        st.append(card_snap(c, f"snap-save-{k}", 0))
    st += load("c", 4, n1f)
    st += load("d", 2, 3 * 0x80)
    st.append(aflush(c, "flush-end"))
    return st


def case_desc1():
    """Descriptors and edges: two files open at once and their numbers, a read past the end, a read at the end, a write past the end,
    reuse of a closed descriptor's number, a bad descriptor, a create on an existing name."""
    c = "desc1"
    n = BLOCK
    st = [step(c, "open-A", "open", save_name(0, 0), 1, opens="A"),
          step(c, "open-B", "open", save_name(0, 2), 1, opens="B"),
          step(c, "read-A-1", "read", 0, DST, n, fd=(1, "A"), fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, n)]),
          wait_step(c, "wait-read-A-1", hashes=[("dst", DST, n)]),
          step(c, "read-A-2", "read", 0, DST, 0x80, fd=(1, "A"), hashes=[("dst", DST, 0x80)]),
          wait_step(c, "wait-read-A-2"),
          step(c, "read-B-big", "read", 0, DST, 2 * n, fd=(1, "B"), fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, 2 * n)]),
          wait_step(c, "wait-read-B-big", hashes=[("dst", DST, 2 * n)]),
          step(c, "close-A", "close", 0, fd=(1, "A")),
          step(c, "open-C", "open", save_name(0, 0), 1, opens="C"),
          step(c, "open-D", "open", save_name(0, 2), 1, opens="D"),
          step(c, "close-B", "close", 0, fd=(1, "B")),
          step(c, "close-C", "close", 0, fd=(1, "C")),
          step(c, "close-D", "close", 0, fd=(1, "D")),
          step(c, "open-E", "open", save_name(0, 0), 1, opens="E"),
          step(c, "read-E-over", "read", 0, DST, 2 * n, fd=(1, "E"), fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, 2 * n)]),
          wait_step(c, "wait-read-E-over", hashes=[("dst", DST, 2 * n)]),
          step(c, "read-E-end", "read", 0, DST, 0x80, fd=(1, "E"), hashes=[("dst", DST, 0x80)]),
          step(c, "close-E", "close", 0, fd=(1, "E")),
          step(c, "open-W", "open", save_name(0, 0), 2, opens="W"),
          step(c, "write-W-big", "write", 0, SRC, 2 * n, fd=(1, "W"), hashes=[("src", SRC, 2 * n)]),
          wait_step(c, "wait-write-W-big"),
          step(c, "write-W-more", "write", 0, SRC, 0x80, fd=(1, "W")),
          wait_step(c, "wait-write-W-more"),
          step(c, "close-W", "close", 0, fd=(1, "W")),
          step(c, "read-bad-fd", "read", 99, DST, 0x80), wait_step(c, "wait-read-bad-fd"),
          step(c, "write-bad-fd", "write", 99, SRC, 0x80), wait_step(c, "wait-write-bad-fd"),
          step(c, "close-bad-fd", "close", 99),
          step(c, "close-again", "close", 0, fd=(1, "A")),
          step(c, "create-exists", "open", save_name(0, 0), (1 << 16) | 0x200, opens="X"),
          step(c, "close-X", "close", 0, fd=(1, "X")),
          step(c, "open-V", "open", save_name(0, 0), 1, opens="V"),
          step(c, "read-V", "read", 0, DST, 0x80, fd=(1, "V"), fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, 0x80)]),
          wait_step(c, "wait-read-V", hashes=[("dst", DST, 0x80)]),
          step(c, "close-V", "close", 0, fd=(1, "V")),
          aflush(c, "flush-end"),
          card_snap(c, "snap-end", 0)]
    return st


def case_popfmt():
    c = "popfmt"
    return [card_snap(c, "snap-before", 0), step(c, "format", "format", STR_FMT[0]), wait_step(c, "wait-format"),
            card_snap(c, "snap-after", 0),
            step(c, "firstfile", "firstfile", STR_SCAN[0], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent"))] + ready_steps(c, 0, "r1-")


def case_full1():
    c = "full1"
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))
    st = [card_snap(c, "snap-start", 0)] + ready_steps(c, 0, "r1-")
    st.append(step(c, "first-all", "firstfile", STR_SCAN[0], DIR, **d))
    for i in range(16):
        st.append(step(c, f"next-{i + 1}", "nextfile", DIR, look=dir_look("dirent")))
    st += [step(c, "create-new", "open", stale_name(0, 0), (1 << 16) | 0x200, opens=True),
           step(c, "create-exists", "open", save_name(0, 0), (1 << 16) | 0x200, opens="X"),
           step(c, "close-X", "close", 0, fd=(1, "X")),
           step(c, "open-w", "open", save_name(0, 1), 2, opens="W"),
           step(c, "write-W", "write", 0, SRC, 0x1F00, fd=(1, "W")),
           wait_step(c, "wait-write-W"),
           step(c, "close-W", "close", 0, fd=(1, "W")),
           aflush(c, "flush-end"), card_snap(c, "snap-end", 0)]
    return st


def case_dirty1():
    """A formatted card whose data blocks hold a constant: `_card_clear` (frame 63), a create (does it clear the block?), the game's write
    of 0x1F00 (do frames 62 and 63 of the block keep what they had?), a write of two blocks' worth into a one-block file (which frames
    change?), then `format` (does it clear data?)."""
    c = "dirty1"
    d = dict(hashes=[("ram0", 0, 0x80)])
    st = [card_snap(c, "snap-start", 0), step(c, "clear", "_card_clear", chan(0), **d), wait_step(c, "wait-clear"),
          card_snap(c, "snap-clear", 0, **d),
          step(c, "create", "open", save_name(0, 0), (1 << 16) | 0x200, opens=True),
          step(c, "close-create", "close", 0, fd=1), aflush(c, "flush-create"), card_snap(c, "snap-create", 0),
          step(c, "open-w", "open", save_name(0, 0), 2, opens=True),
          step(c, "write", "write", 0, SRC, 0x1F00, fd=1), wait_step(c, "wait-write"),
          step(c, "close-w", "close", 0, fd=1), aflush(c, "flush-write"), card_snap(c, "snap-write", 0),
          step(c, "create-2", "open", save_name(0, 1), (2 << 16) | 0x200, opens=True),
          step(c, "close-create-2", "close", 0, fd=1), aflush(c, "flush-create-2"), card_snap(c, "snap-create-2", 0),
          step(c, "open-over", "open", save_name(0, 0), 2, opens=True),
          step(c, "write-over", "write", 0, SRC, 2 * BLOCK, fd=1), wait_step(c, "wait-write-over"),
          step(c, "close-over", "close", 0, fd=1), aflush(c, "flush-over"), card_snap(c, "snap-over", 0),
          step(c, "format", "format", STR_FMT[0]), wait_step(c, "wait-format"), card_snap(c, "snap-format", 0)]
    return st


# --- the stale starts ----------------------------------------------------------------------------------------------------------------

def stale_x(c, slot, kind, k, present=True):
    """(prep steps, the call step, after steps) for the call `kind` on `slot` with the card present, as they are tried after a
    producer has left events ready. `k` numbers the trial (create names). `present`: the slot holds a card with the files the trial
    needs (DASH00 for the open/read/write/close kinds): the set-up steps (an `open` that must return a descriptor, a `firstfile` that must
    find a file) then carry `expect`, and `validate` fails a capture whose set-up did not work. The `-badfd` kinds are the labelled
    invalid-descriptor trials: no set-up, the descriptor argument is -1 on purpose."""
    ch = chan(slot)
    scan, fmt = STR_SCAN[slot], STR_FMT[slot]
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))
    t = f"{k}-{kind}"
    ok_fd = {"ret": "fd"} if present else None
    ok_file = {"ret": "nonzero"} if present else None
    if kind == "firstfile":
        return [], step(c, f"X{t}", "firstfile", scan, DIR, **d), []
    if kind == "nextfile":
        return ([step(c, f"P{t}-first", "firstfile", scan, DIR, expect=ok_file, **d)],
                step(c, f"X{t}", "nextfile", DIR, look=dir_look("dirent")), [])
    if kind == "open-miss":
        return [], step(c, f"X{t}", "open", sv(f"bu{slot}0:NOSUCH-FILE"), 1, opens=True), []
    if kind == "open-exist":
        return [], step(c, f"X{t}", "open", save_name(slot, 0), 1, opens=True), [step(c, f"Z{t}-close", "close", 0, fd=1)]
    if kind == "create":
        return [], step(c, f"X{t}", "open", stale_name(slot, k % 8), (1 << 16) | 0x200, opens=True), [step(c, f"Z{t}-close", "close", 0, fd=1)]
    if kind == "read":
        return ([step(c, f"P{t}-open", "open", save_name(slot, 0), 1, opens=True, expect=ok_fd)],
                step(c, f"X{t}", "read", 0, DST, 0x100, fd=1, fill=[(DST, 0x200)], hashes=[("dst", DST, 0x100)]),
                [wait_step(c, f"Z{t}-wait", hashes=[("dst", DST, 0x100)]), step(c, f"Z{t}-close", "close", 0, fd=1)])
    if kind == "write":
        return ([step(c, f"P{t}-open", "open", save_name(slot, 0), 2, opens=True, expect=ok_fd)],
                step(c, f"X{t}", "write", 0, SRC, 0x100, fd=1),
                [wait_step(c, f"Z{t}-wait"), step(c, f"Z{t}-close", "close", 0, fd=1)])
    if kind == "close":
        return [step(c, f"P{t}-open", "open", save_name(slot, 0), 1, opens=True, expect=ok_fd)], step(c, f"X{t}", "close", 0, fd=1), []
    if kind == "read-badfd":
        return [], step(c, f"X{t}", "read", BAD_FD, DST, 0x100, fill=[(DST, 0x200)], hashes=[("dst", DST, 0x100)]), [wait_step(c, f"Z{t}-wait")]
    if kind == "write-badfd":
        return [], step(c, f"X{t}", "write", BAD_FD, SRC, 0x100), [wait_step(c, f"Z{t}-wait")]
    if kind == "close-badfd":
        return [], step(c, f"X{t}", "close", BAD_FD), []
    if kind == "format":
        return [], step(c, f"X{t}", "format", fmt), [wait_step(c, f"Z{t}-wait")]
    if kind == "info":
        return [], step(c, f"X{t}", "_card_info", ch), [wait_step(c, f"Z{t}-wait")]
    if kind == "load":
        return [], step(c, f"X{t}", "_card_load", ch), [step(c, f"Z{t}-VSync-72", "VSync", 72), wait_step(c, f"Z{t}-wait")]
    raise KeyError(kind)


BAD_FD = 0xFFFFFFFF        # the descriptor of the invalid-descriptor trials: what a failed `open` returns


def stale_trial(c, producer, slot, kind, k, peek, long_settle=False, present=True):
    """One trial: flush; the call's own set-up (open a file...); flush; the producer (an asynchronous call left unconsumed); `peek` (the
    events whose first ready one ends the wait, read only: the call follows ~34 cycles later, the kernel has not reset anything); the call;
    whatever it needs to finish; a flush that takes what is left. The call step's start and end vectors are the measurement, and the call
    step's `expect` names the two events the peeks found ready: `validate` requires them ready at its start (unless `long_settle`).
    `long_settle`: `VSync(0)` and `VSync(6)` instead of the peek, the way r2's trials settled (the kernel's own reset of the hardware
    events shows); the start vector is then whatever is left and is not required. `present`: see `stale_x`."""
    prep, call, after = stale_x(c, slot, kind, k, present)
    pn, pargs = producer
    if long_settle:
        wait = [step(c, f"S{k}-{kind}-sync", "VSync", 0), step(c, f"S{k}-{kind}-settle", "VSync", 6)]
    else:
        wait = [peek_step(c, f"S{k}-{kind}-peek-sw", 1 << peek[0]), peek_step(c, f"S{k}-{kind}-peek-hw", 1 << peek[1])]
        call["expect"] = dict(call["expect"], start_ready=list(peek))
    # a rest first: `_card_info` is refused (returns 0) for a while after an earlier operation on its channel (the `infoq` record), and
    # a refused producer leaves nothing stale
    return ([step(c, f"R{k}-{kind}-sync", "VSync", 0), step(c, f"R{k}-{kind}-rest", "VSync", REST), aflush(c, f"F{k}-{kind}-a")] + prep + [aflush(c, f"F{k}-{kind}-b"), step(c, f"S{k}-{kind}", pn, *pargs)] + wait
            + [call] + after + [aflush(c, f"F{k}-{kind}-c")])


PRESENT_KINDS = ("firstfile", "nextfile", "open-miss", "open-exist", "create", "read", "write", "close", "info", "load")
BADFD_KINDS = ("read-badfd", "write-badfd", "close-badfd")
ABSENT_KINDS = ("firstfile", "nextfile", "open-miss", "create", "format", "info", "load")


def stale_trials(c, producer, slot, kinds, k0, peek, present=True):
    st = []
    for i, kind in enumerate(kinds):
        st += stale_trial(c, producer, slot, kind, k0 + i, peek, present=present)
    return st


def case_stale_i():
    """(i) `_card_info` on the empty slot 2 left unconsumed (SW and HW TIMEOUT ready), then each call on slot 1 (card present); (iii) the
    HW TIMEOUT is the stale HW event before a present-card call."""
    c = "stale_i"
    prod = ("_card_info", (chan(1),))
    return [step(c, "VSync-0", "VSync", 0)] + stale_trials(c, prod, 0, PRESENT_KINDS, 0, (2, 6))


def case_stale_z():
    """The trials that end in a `format` (it empties the card, so they come last) and the two with the long settle of r2's trials: the
    kernel's own reset of the hardware events shows there (a peek would have caught the flag before it)."""
    c = "stale_z"
    return ([step(c, "VSync-0", "VSync", 0)]
            + stale_trial(c, ("_card_info", (chan(1),)), 0, "format", 20, (2, 6))
            + stale_trial(c, ("_card_info", (chan(0),)), 0, "format", 21, (0, 4))
            + stale_trial(c, ("_card_info", (chan(1),)), 0, "firstfile", 40, (2, 6), long_settle=True)
            + stale_trial(c, ("_card_info", (chan(0),)), 0, "firstfile", 41, (0, 4), long_settle=True))


def case_stale_ii():
    """(ii) `_card_info` on slot 1 left unconsumed (SW and HW IOE ready), then each call on slot 1 (and the absent-card calls on slot 2:
    the stale HW IOE before an absent-card call, (iii))."""
    c = "stale_ii"
    prod = ("_card_info", (chan(0),))
    st = [step(c, "VSync-0", "VSync", 0)] + stale_trials(c, prod, 0, PRESENT_KINDS, 0, (0, 4))
    st += stale_trials(c, prod, 1, ABSENT_KINDS, 10, (0, 4), present=False)
    return st


# (iii) the two combined stale states reached in these trials. The four flags SW IOE (0), SW TIMEOUT (2), HW IOE (4) and HW TIMEOUT (6) were
# never seen ready together (T1 r3: no four-flag overlap observed in these trials, two sampled gaps after `VSync(0)`; that they cannot
# coincide is an ASSUMPTION, unproven: no phase or gap scan was made, and the explanation "the driver runs one operation at a time" is
# contradicted by state A's own delivery order, slot 1's SW IOE before slot 2's SW TIMEOUT). Observed: slot 2's no-card info delivers its
# TIMEOUTs at the third vertical blank after its call (V3), and a hardware event is reset at the blank after the one that delivered it.
# The two states, each a (gap, ready events, order of the peeks) triple:
#   A  slot 2's info, slot 1's info at once: both IOEs at V1, both TIMEOUTs at V3; the HW IOE is reset at V2, so at V3..V4 0, 2 and 6 are ready
#   B  slot 1's info 1.75 blanks after slot 2's: its IOEs come at V4 (the HW TIMEOUT was reset at V4, just before); at V4..V5 0, 2 and 4
#      are ready
STALE_III_STATES = {"A": dict(base=30, gap=0, ready=(0, 2, 6), peeks=(6, 0, 2)),
                    "B": dict(base=40, gap=120000, ready=(0, 2, 4), peeks=(4, 0, 2))}   # gap: spin iterations (8.2 cycles each) after slot 2's info


def case_stale_iii():
    """(iii) both stale producers in one: slot 2's info and slot 1's info both left unconsumed, then the calls that matter to the game:
    close, nextfile, firstfile, each in the two combined states of `STALE_III_STATES`. Each target is prepared first (the open, the first
    `firstfile`), then the producers are run and peeked immediately before it, so that the call itself starts in the combined state: its
    `expect` names the ready events, and `validate` fails a capture whose call did not start with exactly those ready. (The first version
    of this case expected all four, and called slot 1's info 0.7 blank after slot 2's; neither the four nor the state it did reach existed; the four were not seen in the two sampled gaps either, which does not prove they cannot coincide.)
    """
    c = "stale_iii"
    st = [step(c, "VSync-0", "VSync", 0)]
    for name, state in STALE_III_STATES.items():
        for i, kind in enumerate(("close", "nextfile", "firstfile")):
            k = state["base"] + i
            prep, call, after = stale_x(c, 0, kind, k)
            call["expect"] = dict(call["expect"], start_ready=list(state["ready"]))
            st += ([step(c, f"R{k}-{kind}-sync", "VSync", 0), step(c, f"R{k}-{kind}-rest", "VSync", REST), aflush(c, f"F{k}-{kind}-a")] + prep
                   + [aflush(c, f"F{k}-{kind}-b"), step(c, f"S{k}-{kind}-align", "VSync", 0),
                      step(c, f"S{k}-{kind}-info-2", "_card_info", chan(1), delay=state["gap"]),
                      step(c, f"S{k}-{kind}-info-1", "_card_info", chan(0))]
                   + [peek_step(c, f"S{k}-{kind}-peek-{e}", 1 << e) for e in state["peeks"]]
                   + [call] + after + [aflush(c, f"F{k}-{kind}-c")])
    return st


def case_stale_err():
    """(iv) the NEW events left ready by `_card_load` on slot 1 (the unformatted image: the load ends with NEW, no ERROR event has been seen
    anywhere), then each call on slot 2, which holds the populated image (DASH00-02 and the other title's files: the open, read, write,
    close and nextfile trials need a file that exists, and each trial's set-up step must have worked: `stale_x`'s `expect`). The three
    `-badfd` trials at the end are the invalid-descriptor paths (descriptor -1 on purpose), kept apart by their names. Runs before `unf1`,
    which formats slot 1."""
    c = "stale_err"
    prod = ("_card_load", (chan(0),))
    return ([step(c, "VSync-0", "VSync", 0)] + stale_trials(c, prod, 1, PRESENT_KINDS, 0, (3, 7))
            + stale_trials(c, prod, 1, BADFD_KINDS, 30, (3, 7)) + stale_trial(c, prod, 1, "format", 20, (3, 7)))


# --- T6: images across, and the [A] rows T5 left (docs/pc-card.md, "T6: images across") ------------------------------------------------

# The save traffic of `xout` / the files of `xin` (name, blocks, bytes written/read), per slot, in the order the directory lists them. One list,
# three readers: the plan (what Redux writes or reads), tools/pc/card_image_check.py (what the HLE must list and return) and the HLE-side
# writer of the images `xin` starts from. Data is `pattern(n)`, the prefix of the formula every write of this tool uses.
XOUT_FILES = {0: [("DASH00", 1, 0x1F00), ("DASH01", 1, 0x1F00), ("DASH02", 1, 0x1F00), ("DASH03", 1, 0x1F00), ("DASH04", 1, 0x1F00),
                  ("STL00", 2, 0x4000)],
              1: [("DASH02", 1, 0x1F00)]}
XIN_FILES = {0: [("DASH00", 1, 0x1F00), ("DASH01", 1, 0x1F00), ("STL00", 2, 0x4000), ("DASH04", 1, 0x1F00)],
             1: [("DASH02", 1, 0x1F00)]}
TITLE = "BASLUS-00603-"


def xname(slot, nm):
    return sv(f"bu{slot}0:{TITLE}{nm}")


def save_steps(c, slot, nm, blocks, n, tag):
    """The game's save (Card_file_write) on an empty name: open for write (a miss), create with the block count, close, open for write,
    write `n` bytes of the pattern, close."""
    a = xname(slot, nm)
    return [step(c, f"{tag}-open-miss", "open", a, 2, opens=True),
            step(c, f"{tag}-create", "open", a, (blocks << 16) | 0x200, opens=True),
            step(c, f"{tag}-close-create", "close", 0, fd=1),
            step(c, f"{tag}-open-w", "open", a, 2, opens=True),
            step(c, f"{tag}-write", "write", 0, SRC, n, fd=1, hashes=[("src", SRC, n)]),
            wait_step(c, f"{tag}-wait-write"),
            step(c, f"{tag}-close-w", "close", 0, fd=1)]


def read_steps(c, slot, nm, n, tag):
    """The game's load (Card_file_read) of `n` bytes: open for read, read, wait, close; the bytes read are hashed."""
    return [step(c, f"{tag}-open-r", "open", xname(slot, nm), 1, opens=True),
            step(c, f"{tag}-read", "read", 0, DST, n, fd=1, fill=[(DST, 2 * BLOCK)], hashes=[("dst", DST, n)]),
            wait_step(c, f"{tag}-wait-read", hashes=[("dst", DST, n)]),
            step(c, f"{tag}-close-r", "close", 0, fd=1)]


def list_steps(c, slot, count, tag):
    """`firstfile` on `*` and `nextfile` until the end: `count` files, so one `firstfile` and `count` `nextfile` (the last finds nothing)."""
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))
    return ([step(c, f"{tag}-first", "firstfile", pat(slot, "*"), DIR, **d)]
            + [step(c, f"{tag}-next-{i + 1}", "nextfile", DIR, look=dir_look("dirent")) for i in range(count)])


def read_all_steps(c, slot, files, tag):
    st = []
    for i, (nm, _blocks, n) in enumerate(files):
        st += read_steps(c, slot, nm, n, f"{tag}-f{i}")
    return st


def case_xout():
    """Cross-image direction 1: Redux's BIOS writes the cards. Slot 1 (Redux's own fresh card): the game's ready, the five saves and a
    two-block file written the game's way, the listing, every file read back; slot 2 (the `populated` image): the game's format flow
    (ready, `format`, ready) and one save. The card file of each slot is copied at the start and at the end; the end copies are what the HLE
    loads (`make pc-card-image`)."""
    c = "xout"
    st = [card_snap(c, "snap-start-1", 0), card_snap(c, "snap-start-2", 1)]
    st += ready_steps(c, 0, "r1-")
    for i, (nm, blocks, n) in enumerate(XOUT_FILES[0]):
        st += save_steps(c, 0, nm, blocks, n, f"s1-{i}")
    st += [aflush(c, "flush-saves-1")]
    st += list_steps(c, 0, len(XOUT_FILES[0]) + 1, "l1") + read_all_steps(c, 0, XOUT_FILES[0], "g1")
    st += [aflush(c, "flush-end-1"), card_snap(c, "snap-end-1", 0)]
    st += ready_steps(c, 1, "r2-")
    st += [step(c, "format", "format", STR_FMT[1]), wait_step(c, "wait-format")]
    st += ready_steps(c, 1, "r3-")
    for i, (nm, blocks, n) in enumerate(XOUT_FILES[1]):
        st += save_steps(c, 1, nm, blocks, n, f"s2-{i}")
    st += [aflush(c, "flush-saves-2")]
    st += list_steps(c, 1, len(XOUT_FILES[1]) + 1, "l2") + read_all_steps(c, 1, XOUT_FILES[1], "g2")
    st += [aflush(c, "flush-end-2"), card_snap(c, "snap-end-2", 1)]
    return st


def case_xin():
    """Cross-image direction 2: cards the HLE wrote (`tools/pc/card_image_check.py` writes them; `VARIANT_IMAGES` names the files) are
    read by Redux's BIOS: the game's ready on each slot (`_card_info`, `_card_load`), the listing, every file read back and hashed. Read
    only: the card is copied at the start and at the end and the two must be the same. The events must show no ERROR."""
    c = "xin"
    st = [card_snap(c, "snap-start-1", 0), card_snap(c, "snap-start-2", 1)]
    for slot in (0, 1):
        files = XIN_FILES[slot]
        st += ready_steps(c, slot, f"r{slot + 1}-")
        st += list_steps(c, slot, len(files) + 1, f"l{slot + 1}") + read_all_steps(c, slot, files, f"g{slot + 1}")
    st += [aflush(c, "flush-end"), card_snap(c, "snap-end-1", 0), card_snap(c, "snap-end-2", 1)]
    return st


def nocard_steps(c, slot, p=""):
    """The calls the game makes on a slot that holds no card, as `case_nocard` makes them on slot 2: info twice, load, the file calls."""
    ch = chan(slot)
    return [wait_step(c, f"{p}flush", rounds=1, quiet=0),
            step(c, f"{p}_card_info-1", "_card_info", ch), wait_step(c, f"{p}wait-info-1"),
            step(c, f"{p}_card_info-2", "_card_info", ch), wait_step(c, f"{p}wait-info-2"),
            step(c, f"{p}_card_load", "_card_load", ch), step(c, f"{p}VSync-72", "VSync", 72), wait_step(c, f"{p}wait-load"),
            step(c, f"{p}firstfile", "firstfile", STR_SCAN[slot], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent")),
            step(c, f"{p}open-read", "open", FILE_NAMES[(slot, 0)], 1),
            step(c, f"{p}open-create", "open", FILE_NAMES[(slot, 0)], (1 << 16) | 0x200),
            step(c, f"{p}format", "format", STR_FMT[slot]), wait_step(c, f"{p}wait-format")]


def case_emptywr():
    """[A] `emptywr`: `_card_write` and `_card_clear` on a slot that holds no card (slot 2 here), each followed by a wait and an info on
    the empty slot (does anything stay?); slot 1 (a card) is the control. The sector is 5 (not the header) and 63 (what `_card_clear`
    writes)."""
    c = "emptywr"
    e, p = chan(1), chan(0)
    return [wait_step(c, "flush", rounds=1, quiet=0),
            step(c, "_card_info-empty", "_card_info", e), wait_step(c, "wait-info-empty"),
            step(c, "_card_write-5", "_card_write", e, 5, CARD_BUF), wait_step(c, "wait-write-5"),
            step(c, "_card_write-63", "_card_write", e, 63, CARD_BUF), wait_step(c, "wait-write-63"),
            step(c, "_card_clear", "_card_clear", e), wait_step(c, "wait-clear"),
            step(c, "_card_info-after", "_card_info", e), wait_step(c, "wait-info-after"),
            step(c, "_new_card", "_new_card"), wait_step(c, "wait-new-card", rounds=1, quiet=0),
            step(c, "_card_write-new", "_card_write", e, 5, CARD_BUF), wait_step(c, "wait-write-new"),
            step(c, "_card_info-present", "_card_info", p), wait_step(c, "wait-info-present")]


def case_slot1none():
    """[A] `slot1none` (`Mcd1Inserted` false, slot 2 present): the empty slot is slot 1 now. First what the game does on the card in slot 2
    with slot 1 empty (info, load, scan, open for read, read, close: does an empty slot 1 change anything on slot 2?), then the calls the game
    makes on an empty slot, on slot 1 (`nocard_steps`), then the scan on slot 2 again."""
    c = "slot1none"
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))
    a0 = save_name(1, 0)
    first = [wait_step(c, "flush", rounds=1, quiet=0),
             step(c, "_card_info-2", "_card_info", chan(1)), wait_step(c, "wait-info-2"),
             step(c, "_card_load-2", "_card_load", chan(1)), step(c, "VSync-72-2", "VSync", 72), wait_step(c, "wait-load-2"),
             step(c, "firstfile-2", "firstfile", STR_SCAN[1], DIR, **d),
             step(c, "nextfile-2", "nextfile", DIR, look=dir_look("dirent")),
             step(c, "open-r-2", "open", a0, 1, opens=True),
             step(c, "read-2", "read", 0, DST, 0x80, fd=1, fill=[(DST, 0x100)], hashes=[("dst", DST, 0x80)]),
             wait_step(c, "wait-read-2", hashes=[("dst", DST, 0x80)]),
             step(c, "close-r-2", "close", 0, fd=1)]
    return (first + nocard_steps(c, 0, "e-")
            + [step(c, "firstfile-2b", "firstfile", STR_SCAN[1], DIR, **d), step(c, "nextfile-2b", "nextfile", DIR, look=dir_look("dirent"))])


def case_openasync():
    """[A] `openasync`: `open` with the asynchronous flag 0x8000 (the plans never set it). On the populated card: open for read, a read, close; a
    create; open for write, a write, close; a miss. Each open is followed by a wait, so the events it delivers late show."""
    c = "openasync"
    a0, miss = save_name(0, 0), sv("bu00:NOSUCH-FILE")
    return [card_snap(c, "snap-start", 0), aflush(c, "flush"),
            step(c, "open-r", "open", a0, 0x8001, opens=True), wait_step(c, "wait-open-r"),
            step(c, "read", "read", 0, DST, 0x80, fd=1, fill=[(DST, 0x100)], hashes=[("dst", DST, 0x80)]),
            wait_step(c, "wait-read", hashes=[("dst", DST, 0x80)]),
            step(c, "close-r", "close", 0, fd=1), wait_step(c, "wait-close-r"),
            step(c, "open-miss", "open", miss, 0x8001, opens=True), wait_step(c, "wait-open-miss"),
            step(c, "create", "open", stale_name(0, 0), 0x8000 | (1 << 16) | 0x200, opens=True), wait_step(c, "wait-create"),
            step(c, "close-create", "close", 0, fd=1), wait_step(c, "wait-close-create"),
            step(c, "open-w", "open", a0, 0x8002, opens=True), wait_step(c, "wait-open-w"),
            step(c, "write", "write", 0, SRC, 0x80, fd=1), wait_step(c, "wait-write"),
            step(c, "close-w", "close", 0, fd=1), wait_step(c, "wait-close-w"),
            step(c, "firstfile", "firstfile", STR_SCAN[0], DIR, fill=[(DIR, 0x28)], look=dir_look("dirent")),
            aflush(c, "flush-end"), card_snap(c, "snap-end", 0)]


def case_modes():
    """[A] `modes`: a read on a descriptor opened for writing and a write on one opened for reading (the game never does either), then the
    right ones as controls; the card is copied before and after, so a write that landed shows as changed frames."""
    c = "modes"
    a0 = save_name(0, 0)
    return [card_snap(c, "snap-start", 0), aflush(c, "flush"),
            step(c, "open-W", "open", a0, 2, opens="W"),
            step(c, "read-on-W", "read", 0, DST, 0x80, fd=(1, "W"), fill=[(DST, 0x100)], hashes=[("dst", DST, 0x80)]),
            wait_step(c, "wait-read-on-W", hashes=[("dst", DST, 0x80)]),
            step(c, "close-W", "close", 0, fd=(1, "W")),
            step(c, "open-R", "open", a0, 1, opens="R"),
            step(c, "write-on-R", "write", 0, SRC, 0x80, fd=(1, "R")), wait_step(c, "wait-write-on-R"),
            card_snap(c, "snap-write-on-R", 0),
            step(c, "read-on-R", "read", 0, DST, 0x80, fd=(1, "R"), fill=[(DST, 0x100)], hashes=[("dst", DST, 0x80)]),
            wait_step(c, "wait-read-on-R", hashes=[("dst", DST, 0x80)]),
            step(c, "close-R", "close", 0, fd=(1, "R")),
            step(c, "open-W2", "open", a0, 2, opens="W2"),
            step(c, "write-on-W2", "write", 0, SRC, 0x80, fd=(1, "W2")), wait_step(c, "wait-write-on-W2"),
            step(c, "close-W2", "close", 0, fd=(1, "W2")),
            aflush(c, "flush-end"), card_snap(c, "snap-end", 0)]


DRAINED_KINDS = ("dfirst", "dopen")        # T6 r3: the file call under test, then the drained, settled `_card_info` pair
NEWFILE_KINDS = ("control", "firstfile", "control2", "nextfile", "open", "read", "close", "write", "format")


def newfile_trial(c, k, kind):
    """One trial of `newfile`: a rest, `_new_card`, the call under test, then `_card_info` twice (the answers are IOE, NEW when the call did not
    count, IOE, IOE when it cleared the pending NEW). `kind` is one of NEWFILE_KINDS, or one of the T6 r2 isolation kinds: `pfirst` (a
    successful `firstfile` before the `_new_card`, no call after it), `popen` (an open for reading before it, no call after it), and the T6 r3
    drained kinds `dfirst`/`dopen` (the call after it, then its completion taken and settled before the `_card_info` pair)."""
    ch = chan(0)
    a0 = save_name(0, 0)
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))
    t = f"{k}-{kind}"
    prep, call, after = [], None, []
    if kind.startswith("control"):
        pass
    elif kind == "firstfile":
        call = step(c, f"X{t}", "firstfile", STR_SCAN[0], DIR, **d)
    elif kind == "pfirst":
        prep = [step(c, f"P{t}-first", "firstfile", STR_SCAN[0], DIR, **d)]
    elif kind == "popen":
        prep = [step(c, f"P{t}-open", "open", a0, 1, opens=True), step(c, f"P{t}-close", "close", 0, fd=1)]
    elif kind == "dfirst":
        call = step(c, f"X{t}", "firstfile", STR_SCAN[0], DIR, **d)
    elif kind == "dopen":
        call = step(c, f"X{t}", "open", a0, 1, opens=True)
        after = [step(c, f"Z{t}-close", "close", 0, fd=1)]
    elif kind == "nextfile":
        prep = [step(c, f"P{t}-first", "firstfile", STR_SCAN[0], DIR, **d)]
        call = step(c, f"X{t}", "nextfile", DIR, look=dir_look("dirent"))
    elif kind == "open":
        call = step(c, f"X{t}", "open", a0, 1, opens=True)
        after = [step(c, f"Z{t}-close", "close", 0, fd=1)]
    elif kind == "read":
        prep = [step(c, f"P{t}-open", "open", a0, 1, opens=True)]
        call = step(c, f"X{t}", "read", 0, DST, 0x80, fd=1, fill=[(DST, 0x100)], hashes=[("dst", DST, 0x80)])
        after = [wait_step(c, f"Z{t}-wait", hashes=[("dst", DST, 0x80)]), step(c, f"Z{t}-close", "close", 0, fd=1)]
    elif kind == "close":
        prep = [step(c, f"P{t}-open", "open", a0, 1, opens=True)]
        call = step(c, f"X{t}", "close", 0, fd=1)
    elif kind == "write":
        prep = [step(c, f"P{t}-open", "open", a0, 2, opens=True)]
        call = step(c, f"X{t}", "write", 0, SRC, 0x80, fd=1)
        after = [wait_step(c, f"Z{t}-wait"), step(c, f"Z{t}-close", "close", 0, fd=1)]
    elif kind == "format":
        call = step(c, f"X{t}", "format", STR_FMT[0])
        after = [wait_step(c, f"Z{t}-wait")]
    else:
        raise ValueError(f"newfile_trial: unknown kind {kind!r}")
    st = [step(c, f"R{t}-sync", "VSync", 0), step(c, f"R{t}-rest", "VSync", REST), aflush(c, f"F{t}-a")] + prep
    st += [aflush(c, f"F{t}-b"), step(c, f"N{t}", "_new_card")]
    if call is not None:
        st += [call] + after
    if kind in DRAINED_KINDS:
        # T6 r3, finding 2: the refused call's own completion is taken and left to settle (the wait takes the HW IOE it delivered, 40 vertical
        # blanks of rest, a flush that must find nothing), the first `_card_info` starts with no event ready and is waited out to its end
        # (both its events), and the second is only issued then: it must be accepted (a nonzero return), so the pair of answers is the
        # pending state's, not an artefact of a stale event or of a call made while the first was still running
        st += [wait_step(c, f"Z{t}-drain"), step(c, f"Z{t}-settle", "VSync", REST), aflush(c, f"Z{t}-flush"),
               step(c, f"I{t}", "_card_info", ch, expect=dict(ret="nonzero", start_ready=[])), wait_step(c, f"I{t}-wait"),
               step(c, f"I{t}-again", "_card_info", ch, expect=dict(ret="nonzero", start_ready=[])), wait_step(c, f"I{t}-again-wait")]
        return st
    st += [step(c, f"I{t}", "_card_info", ch), wait_step(c, f"I{t}-wait"),
           step(c, f"I{t}-again", "_card_info", ch), wait_step(c, f"I{t}-again-wait")]
    return st


def case_newfile():
    """[A] `newfile`: does a file call count as a card call for the `_new_card` the game makes? The control (T1): after `_new_card` the first
    `_card_info` says IOE and the second NEW. Per trial: a rest, `_new_card`, the call under test, then `_card_info` twice: IOE, NEW = the call
    did not count (the control's answers), IOE, IOE = it cleared the flag, NEW first = the call used the waiver up. The calls that need a
    descriptor or a search have it set up before the `_new_card`. The card is not mounted by a `_bu_init`; the `firstfile` of the second trial
    is REFUSED (returns 0, no search) while the `_new_card` is pending and the flag set, the same call without the `_new_card` succeeds (`nfb`),
    so what it shows is the pending call, not a missing mount (T6 r2, corrected from the first reading). `control2` after it says whether the
    flag is still set for the trials that follow. One boot = one flag: once a trial clears it every later trial answers IOE, IOE, whatever the
    call, so the per-call isolation is the `nf*` variants (`case_nf`), one fresh boot each. **What this plan does not settle** (T6 r3): the
    `_card_info` pair of an undrained trial is read after the refused call's own HW IOE, still ready, has been taken by the first info wait,
    which therefore ends before the accepted info has finished; the second info is then issued while it runs. The answers of the pair after a
    refused call are measured by the drained trials `nfcd`/`nfed`."""
    c = "newfile"
    st = [step(c, "VSync-0", "VSync", 0), card_snap(c, "snap-start", 0), aflush(c, "flush-0")]
    for k, kind in enumerate(NEWFILE_KINDS):
        st += newfile_trial(c, k, kind)
    st += [aflush(c, "flush-end"), card_snap(c, "snap-end", 0)]
    return st


# T6 r2, finding 3: which call clears the new-card flag, one fresh boot per candidate. Every variant runs the same prefix as `newfile`'s first
# three trials (the control, the `firstfile` the pending `_new_card` makes the original refuse, the second control: the flag is still set after
# them) and then one trial `NF_TRIAL[name]`, the first call of its kind that can succeed. `nfcd` and `nfed` (T6 r3) are `nfc` and `nfe` with
# the refused call's completion drained and settled before the `_card_info` pair (DRAINED_KINDS).
NF_TRIAL = {"nfb": "pfirst", "nfc": "firstfile", "nfe": "open", "nfp": "popen", "nfr": "read", "nfcd": "dfirst", "nfed": "dopen"}


def case_nf(name):
    c = name
    st = [step(c, "VSync-0", "VSync", 0), card_snap(c, "snap-start", 0), aflush(c, "flush-0")]
    for k, kind in enumerate(("control", "firstfile", "control2", NF_TRIAL[name])):
        st += newfile_trial(c, k, kind)
    st += [aflush(c, "flush-end"), card_snap(c, "snap-end", 0)]
    return st


def case_slot1ready():
    """[A] `slot1ready` (`Mcd1Inserted` false, slot 2 present): `slot1none` with the game's ready wait done first. `slot1none`'s early steps list slot
    2 with only the HW IOE of an all-events wait taken, while the SW IOE of its `_card_load` is still outstanding; here the ready flow
    (`ready_steps` on slot 2: the SW-only waits, the long wait for the rest) runs to its end, and only then the scan, the open for read, the read
    and the close. The calls the game makes on the empty slot 1 (`nocard_steps`) and the scan on slot 2 again follow, as in `slot1none`."""
    c = "slot1ready"
    d = dict(fill=[(DIR, 0x28)], look=dir_look("dirent"))
    a0 = save_name(1, 0)
    first = [wait_step(c, "flush", rounds=1, quiet=0)] + ready_steps(c, 1, "r2-") + [
        step(c, "firstfile-2", "firstfile", STR_SCAN[1], DIR, **d),
        step(c, "nextfile-2", "nextfile", DIR, look=dir_look("dirent")),
        step(c, "open-r-2", "open", a0, 1, opens=True),
        step(c, "read-2", "read", 0, DST, 0x80, fd=1, fill=[(DST, 0x100)], hashes=[("dst", DST, 0x80)]),
        wait_step(c, "wait-read-2", hashes=[("dst", DST, 0x80)]),
        step(c, "close-r-2", "close", 0, fd=1)]
    return (first + nocard_steps(c, 0, "e-")
            + [step(c, "firstfile-2b", "firstfile", STR_SCAN[1], DIR, **d), step(c, "nextfile-2b", "nextfile", DIR, look=dir_look("dirent"))])


CASES = dict(init=case_init, idle=case_idle, status1=lambda: case_status(0), infoq=case_infoq, loadq=case_loadq, status2=lambda: case_status(1),
             files1=lambda: case_files(0), files2=lambda: case_files(1), nocard=case_nocard,
             initn=case_initn, ready1=case_ready1, ready2=case_ready2, newbr1=case_newbr1, loadc=case_loadc, newc1=case_newc1, newc2=case_newc2,
             fresh1=case_fresh1, bad1=case_bad1, unf1=case_unf1, pop1=case_pop1, game1=case_game1, desc1=case_desc1, popfmt=case_popfmt,
             full1=case_full1, dirty1=case_dirty1, stale_i=case_stale_i, stale_ii=case_stale_ii, stale_iii=case_stale_iii, stale_z=case_stale_z,
             stale_err=case_stale_err,
             xout=case_xout, xin=case_xin, emptywr=case_emptywr, slot1none=case_slot1none, openasync=case_openasync, modes=case_modes,
             newfile=case_newfile, slot1ready=case_slot1ready, **{n: (lambda n=n: case_nf(n)) for n in NF_TRIAL})
VARIANT_CASES = {"present": ("init", "idle", "status1", "files1", "status2", "files2"),
                 "infoq": ("init", "idle", "infoq"),
                 "loadq": ("init", "idle", "loadq"),
                 "swapped": ("init", "idle", "status2", "files2", "status1", "files1"),
                 "nocard": ("init", "idle", "nocard"),
                 # T1 (docs/pc-card.md, "Memory card", "T1 results"): the images, the game's sequences, the stale starts
                 "fresh": ("init", "idle", "fresh1"),
                 "gameseq": ("init", "idle", "ready1", "ready2", "newbr1", "loadc"),
                 "newcard": ("initn", "idle", "newc1", "newc2"),
                 "unfmt": ("init", "idle", "stale_err", "unf1"),
                 "badhdr": ("init", "idle", "bad1"),
                 "baddir": ("init", "idle", "bad1"),
                 "full": ("init", "idle", "full1"),
                 "populated": ("init", "idle", "pop1", "game1", "desc1"),
                 "popfmt": ("init", "idle", "popfmt"),
                 "dirty": ("init", "idle", "dirty1"),
                 "stale": ("init", "idle", "stale_i", "stale_ii", "stale_iii", "stale_z"),
                 # T6: the cards Redux writes and reads (the cross-image check), and the [A] rows T5 left
                 "xout": ("init", "idle", "xout"),
                 "xin": ("init", "idle", "xin"), "xinbadsum": ("init", "idle", "xin"), "xinbadsize": ("init", "idle", "xin"),
                 "emptywr": ("init", "idle", "emptywr"),
                 "slot1none": ("init", "idle", "slot1none"),
                 "openasync": ("init", "idle", "openasync"),
                 "modes": ("init", "idle", "modes"),
                 "newfile": ("initn", "idle", "newfile"),
                 # T6 r2: which call clears the new-card flag (one fresh boot each), and the slot-1-empty game sequence after its ready wait
                 "nfb": ("initn", "idle", "nfb"), "nfc": ("initn", "idle", "nfc"), "nfe": ("initn", "idle", "nfe"), "nfp": ("initn", "idle", "nfp"),
                 "nfr": ("initn", "idle", "nfr"), "nfcd": ("initn", "idle", "nfcd"), "nfed": ("initn", "idle", "nfed"),
                 "slot1ready": ("init", "idle", "slot1ready")}
# the card image of each slot a variant starts with (`mcd_inspect.IMAGES`; slot -> name); a slot without one gets no file, so Redux makes its own
VARIANT_IMAGES = {"unfmt": {0: "unformatted", 1: "populated"}, "badhdr": {0: "badhdr"}, "baddir": {0: "baddir"}, "full": {0: "full"},
                  "populated": {0: "populated"}, "popfmt": {0: "populated"}, "dirty": {0: "dirty"}, "stale": {0: "populated"},
                  # T6: `xout` writes on Redux's own card in slot 1 and on `populated` in slot 2; `xin*` read the cards the HLE wrote
                  # ("file:" names a file under build/, written by tools/pc/card_image_check.py: `variant_image`); the `[A]` rows
                  # need files to open (`populated`) or none at all
                  "xout": {1: "populated"},
                  "xin": {0: "file:build/pc/card-image/hle1.mcd", 1: "file:build/pc/card-image/hle2.mcd"},
                  "xinbadsum": {0: "file:build/pc/card-image/hle1.badsum.mcd", 1: "file:build/pc/card-image/hle2.mcd"},
                  "xinbadsize": {0: "file:build/pc/card-image/hle1.badsize.mcd", 1: "file:build/pc/card-image/hle2.mcd"},
                  "openasync": {0: "populated"}, "modes": {0: "populated"}, "newfile": {0: "populated"}, "slot1none": {1: "populated"},
                  "nfb": {0: "populated"}, "nfc": {0: "populated"}, "nfe": {0: "populated"}, "nfp": {0: "populated"}, "nfr": {0: "populated"},
                  "nfcd": {0: "populated"}, "nfed": {0: "populated"},
                  "slot1ready": {1: "populated"}}
SLOT1_EMPTY = ("slot1none", "slot1ready")             # the variants whose first slot holds no card
SLOT2_EMPTY = ("nocard", "stale", "emptywr")        # the variants whose second slot holds no card
# the card copies a variant keeps as files beside its log (`<variant>.slot1.mcd`): slot -> the tag of the copy (the plan's `card_snap`).
# They are what Redux's BIOS wrote, the input of the cross-image check (`make pc-card-image`); formula data only, under build/
KEEP_IMAGES = {"xout": {0: "xout:snap-end-1", 1: "xout:snap-end-2"}}


def write_image_file(path, data):
    """A kept card copy, published as a plain file under build/ (no link followed, one hard link, all or nothing)."""
    buildpath.publish_confined(path, data, "the kept card copy", build=ROOT / "build", error=SetupError)


def variant_image(spec, root=None):
    """The bytes of a variant's starting image: a name of `mcd_inspect.IMAGES`, or `file:PATH` (PATH relative to the repository, a plain
    file under build/ of exactly 131,072 bytes, no link on the way)."""
    if not spec.startswith("file:"):
        return mcd_inspect.image(spec)
    root = ROOT if root is None else Path(root)
    path = buildpath.under_build(root / spec[5:], "the starting image", build=root / "build", error=SetupError)
    if path.is_symlink() or not path.is_file():
        raise SetupError(f"the starting image {spec[5:]} is missing or not a plain file (tools/pc/card_image_check.py writes it)")
    data = path.read_bytes()
    if len(data) != mcd_inspect.SIZE:
        raise SetupError(f"the starting image {spec[5:]} is {len(data)} bytes, not {mcd_inspect.SIZE}")
    return data


ALWAYS = ("init", "initn", "idle")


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
        self.cards = {}            # tag -> (slot, length, fnv): the card files the step copied
        self.card_data = {}        # tag -> the copy itself (set by the tool after a run, only for the copies a variant keeps: KEEP_IMAGES)
        self.card_desc = {}        # tag -> the structural lines of that copy (`mcd_inspect.describe`), filled in by the tool after a run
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
        elif kind == "card":
            m = re.fullmatch(r"(\S+) slot=([01]) len=(\d+) fnv=([0-9a-f]{8})", rest)
            if not m:
                raise ValueError(f"bad card line: {line!r}")
            if m.group(1) in cur.cards:
                raise ValueError(f"a second card line for {m.group(1)} in one step: {line!r}")
            cur.cards[m.group(1)] = (int(m.group(2)), int(m.group(3)), int(m.group(4), 16))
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


def plan_lua(flat, syms, hook, kernel, log_path, steps, cardfiles=("", ""), snapdir=""):
    """The Lua chunk the probe reads: stub image and symbols, the hook address, the kernel wrappers, the log path and the steps."""
    ls = rc.lua_string
    out = ["return {",
           f"  stub = {ls(flat)}, load = {syms['load']}, start = {syms['_start']}, mailbox = {syms['mailbox']},",
           f"  sync_point = {syms['sync_point']}, call_point = {syms['call_point']}, ret_point = {syms['ret_point']}, idle_point = {syms['idle_point']},",
           f"  finished_spin = {syms['finished_spin']}, setup_done = {syms['setup_done']}, poll_hit = {syms['poll_hit']},",
           f"  hook = {hook}, log = {ls(log_path)},",
           "  kernel = {" + ", ".join(f"{k} = {v}" for k, v in kernel.items()) + "},",
           f"  cardfiles = {{{ls(str(cardfiles[0]))}, {ls(str(cardfiles[1]))}}}, snapdir = {ls(str(snapdir))},",
           "  steps = {"]
    for st in steps:
        pre = ", ".join(f"{{addr = {a}, hex = {ls(bytes(b).hex())}}}" for a, b in st.get("pre", ()))
        look = ", ".join(f"{{tag = {ls(t)}, addr = {a}, len = {n}}}" for t, a, n in st.get("look", ()))
        hs = ", ".join(f"{{tag = {ls(t)}, addr = {a}, len = {n}}}" for t, a, n in st.get("hashes", ()))
        fill = ", ".join(f"{{addr = {a}, len = {n}}}" for a, n in st.get("fill", ()))
        args = ", ".join(str(a & 0xFFFFFFFF) for a in st.get("args", ()))
        cards = ", ".join(f"{{tag = {ls(t)}, slot = {n}}}" for t, n in st.get("cards", ()))
        fdpos, fdkey = fd_spec(st.get("fd"))
        okey = st["opens"] if isinstance(st.get("opens"), str) else None
        out.append("    {" + ", ".join([f"case = {ls(st['case'])}", f"tag = {ls(st['tag'])}", f"fn = {st['fn']}", f"args = {{{args}}}",
                                        f"delay = {st.get('delay', 0)}", f"setup = {rc.lua_value(bool(st.get('setup')))}",
                                        f"wait = {rc.lua_value(bool(st.get('wait')))}", f"open = {rc.lua_value(bool(st.get('opens')))}",
                                        f"fd = {fdpos or 'nil'}", f"fdkey = {ls(fdkey) if fdkey else 'nil'}",
                                        f"openkey = {ls(okey) if okey else 'nil'}", f"pre = {{{pre}}}", f"look = {{{look}}}",
                                        f"hash = {{{hs}}}", f"fill = {{{fill}}}", f"cards = {{{cards}}}"]) + "},")
    out += ["  },", "}", ""]
    return "\n".join(out)


def settings_json(variant):
    """The settings file of the run's own working directory (Redux reads `pcsx.json` from there): which slots hold a card."""
    return json.dumps({"emulator": {"Mcd1Inserted": variant not in SLOT1_EMPTY, "Mcd2Inserted": variant not in SLOT2_EMPTY}}, indent=2) + "\n"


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


def run_plan(redux, variant, cue, steps, work, timeout, log=None, bios=None):
    """Run `steps` (from `make_steps`) in the booted ROCK_NEO.EXE. Returns (ok, message, [StepLog], the BIOS Redux says it loaded)."""
    try:
        return _run_plan(redux, variant, cue, steps, work, timeout, log, bios)
    except OSError as e:
        raise SetupError(f"{e.filename or work}: {e.strerror or e}") from e
    except smoke.SetupError as e:
        raise SetupError(str(e)) from e


KERNEL_NAMES = dict(open="OpenEvent", enable="EnableEvent", test="TestEvent", enter="EnterCriticalSection", exit="ExitCriticalSection")


def _run_plan(redux, variant, cue, steps, work, timeout, log, bios_file=None):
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
    for slot, name in VARIANT_IMAGES.get(variant, {}).items():
        (work / f"mc{slot + 1}.mcd").write_bytes(variant_image(name))
    snapdir = work / "snap"
    snapdir.mkdir()
    (work / "plan.lua").write_text(plan_lua(flat, syms, symbols[HOOK], kernel, probe_log, resolved,
                                            (work / "mc1.mcd", work / "mc2.mcd"), snapdir))
    (work / "pcsx.json").write_text(settings_json(variant))
    result = work / "result.txt"
    env = dict(os.environ, MML_LIBCARD_PLAN=str(work / "plan.lua"), MML_LIBCARD_RESULT=str(result))
    cmd = rc.redux_command(redux, EXE, cue, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    if bios_file:
        # this tool's own pcsx.json in the working directory makes Redux portable and names no BIOS, so without this flag it runs OpenBIOS
        cmd[cmd.index("-iso"):cmd.index("-iso")] = ["-bios", str(Path(bios_file).resolve())]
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
        snaps = {}
        for p in resolved:
            for tag, _slot in p.get("cards", ()):
                f = snapdir / f"{tag}.mcd"
                if f.is_file():
                    snaps[tag] = f.read_bytes()
        problems = validate(resolved, logs, raw, text, snaps)
        if not problems:
            attach_cards(logs, snaps)
            # the record this run will keep must pass the check a retained capture is held to
            problems += cards_problems(resolved, logs, cards_text(logs))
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


# The cases in which the BIOS itself delivers to events the stub did not open (the asynchronous `open`, flag 0x8000, delivers class 0x2
# spec 0x4 through the B vector, measured in T6): such a call is a result of the case, listed in the record, not missing evidence.
FOREIGN_B_CASES = ("openasync",)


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
            if (a0, a1) not in EVENTS and st.case not in FOREIGN_B_CASES:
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
            tested = st.args[2] if len(st.args) > 2 and st.args[2] else 0xFF       # the events this wait takes (0 = all eight)
            for i, tr in trans.items():
                for x in tr:
                    # an event the wait does not test goes ready to busy by the kernel's own reset (a load still running: HW IOE)
                    if x[1:] == (READY, BUSY) and (i, x) not in claimed and (tested >> i) & 1:
                        problems.append(f"{who}: event {i} went from ready to busy at t={x[0]} and no TestEvent hit explains it")
        # --- DeliverEvent and the stores it causes
        sw = [(t, (a0, a1)) for f, a0, a1, _a2, t in st.kb if f == 7]
        for t, key in sw:
            idxs = [i for i, e in enumerate(EVENTS) if e == key]
            if not idxs and st.case in FOREIGN_B_CASES:
                continue             # a delivery to an event nobody opened reaches no one
            if not any(ready_at(start, trans, i, t) or any(x[0] >= t and x[0] - t <= DELIVER_WINDOW and x[2] == READY for x in trans.get(i, []))
                       for i in idxs):
                problems.append(f"{who}: DeliverEvent({key[0]:#x}, {key[1]:#x}) at t={t} caused no ready store of a matching event")
        for i in range(4):
            for x in trans.get(i, []):
                if x[2] == READY and not any(t <= x[0] and x[0] - t <= DELIVER_WINDOW and key == EVENTS[i] for t, key in sw):
                    problems.append(f"{who}: software-class event {i} became ready at t={x[0]} with no DeliverEvent through the B vector before it")
    return problems


def card_problems(who, p, st, snaps):
    """The card copies a step was asked to make: each is logged once, from the slot the plan names, 131,072 bytes long, and (a live run) its
    hash is the one of the copy the probe wrote."""
    problems = []
    want = dict((tag, slot) for tag, slot in p.get("cards", ()))
    for tag in st.cards:
        if tag not in want:
            problems.append(f"{who}: a card copy {tag!r} the plan did not ask for")
    for tag, slot in want.items():
        c = st.cards.get(tag)
        if c is None:
            problems.append(f"{who}: the card copy {tag!r} is missing")
            continue
        if c[0] != slot or c[1] != mcd_inspect.SIZE:
            problems.append(f"{who}: the card copy {tag!r} is slot {c[0]}, {c[1]} bytes (slot {slot}, {mcd_inspect.SIZE} wanted)")
        if snaps is not None:
            data = snaps.get(tag)
            if data is None:
                problems.append(f"{who}: the probe's copy of {tag!r} is not there")
            elif len(data) != c[1] or fnv1a(data) != c[2]:
                problems.append(f"{who}: the copy of {tag!r} is {len(data)} bytes, hash {fnv1a(data):08x}; the log says {c[1]}, {c[2]:08x}")
    return problems


def expect_problems(who, p, st):
    """What the plan demanded of the step beyond the common observations (`step`'s `expect`): a set-up step that must have worked (an
    `open` that returned a descriptor, a `firstfile` that found a file), and the events that must have been ready at the step's start, and no other (the
    stale flags the trial is about, read from the control blocks)."""
    ex = p.get("expect") or {}
    problems = [f"{who}: the plan expects `{k}`, which this tool does not know" for k in ex if k not in EXPECT_KEYS]
    ret = st.ret[0] if st.ret else None
    if ex.get("ret") == "fd" and ret in (None, 0xFFFFFFFF):
        problems.append(f"{who}: the set-up `open` returned -1 ({ret if ret is None else hex(ret)}): the trial after it would measure an invalid descriptor")
    elif ex.get("ret") == "nonzero" and not ret:
        problems.append(f"{who}: the set-up call returned 0: the trial after it has nothing to continue")
    elif ex.get("ret") not in (None, "fd", "nonzero"):
        problems.append(f"{who}: unknown `ret` expectation {ex['ret']!r}")
    if "start_ready" in ex:
        want = set(ex["start_ready"])
        if st.evs_call is None:
            problems.append(f"{who}: the step's start vector is missing: events {sorted(want)} were meant to be ready")
        else:
            for i in sorted(want):
                if not 0 <= i < 8 or st.evs_call[i] != READY:
                    problems.append(f"{who}: event {i} ({ename(i)}) was not ready at the step's start, as the trial is meant to start")
            for i in range(8):
                if i not in want and st.evs_call[i] == READY:
                    problems.append(f"{who}: event {i} ({ename(i)}) was ready at the step's start, and the trial's start is exactly "
                                    f"{sorted(want)}")
    return problems


def step_identity(who, p, st, last_open, opened):
    """(problems, matched): the logged step's identity against the plan's: case, tag, function address, the four argument registers (a
    descriptor argument must be what the last `open`, or the named one, returned: `last_open`/`opened`) and the delay."""
    problems = []
    want = (p["case"], p["tag"], p["fn"], ([a & 0xFFFFFFFF for a in p.get("args", ())] + [0] * 4)[:4], p.get("delay", 0))
    got_args = list(st.args)
    if p.get("fd"):
        # the descriptor argument is what the last open (or the named one) returned (the log shows the value the probe put there)
        pos, key = fd_spec(p["fd"])
        wanted_fd = opened.get(key, 0xFFFFFFFF) if key else last_open
        if got_args[pos - 1] != wanted_fd:
            whose = f"open {key}" if key else "the last open"
            problems.append(f"{who}: the descriptor argument {got_args[pos - 1]:#x} is not the return of {whose}")
        got_args[pos - 1] = want[3][pos - 1]
    if (st.case, st.tag, st.fn, got_args, st.delay) != want:
        problems.append(f"{who}: the log's identity does not match the plan's")
        return problems, False
    return problems, True


def track_opens(p, st, last_open, opened):
    """The descriptor the last `open` returned after step `st` (`opened` {name: descriptor} updated for a named one)."""
    if p.get("opens") and st.ret is not None:
        last_open = st.ret[0]
        if isinstance(p["opens"], str):
            opened[p["opens"]] = st.ret[0]
    return last_open


def identity_problems(plan, logs):
    """The identity of every logged step against `plan` (the resolved one: function addresses, arguments, delays) and the step count: a
    capture that passes is a record of the planned calls, whatever else was or was not observed. Used where only the identity matters
    (`libcard_compare.py`: the returns are classed by the planned function, so the logged call must be that function)."""
    problems = [] if len(logs) == len(plan) else [f"{len(logs)} steps logged, the plan has {len(plan)}"]
    last_open, opened = 0xFFFFFFFF, {}
    for i, (p, st) in enumerate(zip(plan, logs)):
        ident, matched = step_identity(f"step {i + 1} ({st.case}/{st.tag})", p, st, last_open, opened)
        problems += ident
        if matched:
            last_open = track_opens(p, st, last_open, opened)
    return problems


def validate(plan, logs, raw, text, snaps=None):
    """The evidence a PASS needs, as a list of problems (empty: the run is complete). The *values* seen are never judged here, only that
    each observation the plan asks for is there, that two observers of the same fact agree and that the event state, replayed in order,
    is consistent (`event_problems`). `snaps` ({tag: bytes} of the card copies the probe wrote, a live run only): each `card` line's length
    and hash must be those of its copy; a retained capture has none and is checked by `cards_problems`."""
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
    opened = {}
    for i, (p, st) in enumerate(zip(plan, logs)):
        who = f"step {i + 1} ({st.case}/{st.tag})"
        ident, matched = step_identity(who, p, st, last_open, opened)
        problems += ident
        if not matched:
            continue
        last_open = track_opens(p, st, last_open, opened)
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
        if p["fname"] == "r_peek" and st.ret is not None:
            hit = st.ret[0]
            if hit == 0 or not (p["args"][1] >> (hit - 1)) & 1:
                problems.append(f"{who}: the peek found no ready event among {p['args'][1]:#x} (returned {hit})")
            elif st.evs_idle is not None and st.evs_idle[hit - 1] != READY:
                problems.append(f"{who}: the peek reported event {hit - 1} ready and it is not at the end of the step")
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
                if len(st.args) > 2 and st.args[2] and any(not (st.args[2] >> h) & 1 for h, _ in hits):
                    problems.append(f"{who}: a hit on an event outside the wait's mask {st.args[2]:#x}")
        elif st.wait is not None or st.pollhits:
            problems.append(f"{who}: wait observations in a step that does not wait")
        for tag, addr, n in p.get("look", ()):
            if tag not in st.mem or st.mem[tag][0] != addr or len(st.mem[tag][1]) != n:
                problems.append(f"{who}: the memory look {tag!r} is missing or of the wrong size")
        for tag, addr, n in p.get("hashes", ()):
            if tag not in st.hashes or st.hashes[tag][:2] != (addr, n):
                problems.append(f"{who}: the hash {tag!r} is missing or of the wrong range")
        problems += card_problems(who, p, st, snaps)
        problems += expect_problems(who, p, st)
        if p.get("setup"):
            setup_seen = True
            problems += table_problems(who, st)
        problems += vs_problems(who, st)
    if plan and any(p.get("setup") for p in plan) and not setup_seen:
        problems.append("the setup step was not logged")
    if len(logs) == len(plan):
        problems += event_problems(plan, logs)
    return problems


def attach_cards(logs, snaps):
    """The structural description of every card copy (`mcd_inspect.describe`) and what changed since the last copy of the same slot,
    set on the step logs; numbers and names only."""
    last = {}
    for st in logs:
        for tag, (slot, _n, _h) in st.cards.items():
            data = snaps[tag]
            lines = mcd_inspect.describe(data)
            prev = last.get(slot)
            lines.append("changed since " + (f"{prev[0]}: " + mcd_inspect.frames_text(mcd_inspect.changed_frames(prev[1], data)) if prev
                                             else "nothing earlier: -"))
            st.card_desc[tag] = lines
            st.card_data[tag] = data
            last[slot] = (tag, data)


def card_header(tag, slot, n, h):
    return f"== {tag} slot={slot} len={n} fnv={h:08x}"


def cards_text(logs):
    """The retained description of the card copies (`<variant>.cards.txt`): a header per copy as the log gives it, then its lines."""
    out = []
    for st in logs:
        for tag, (slot, n, h) in st.cards.items():
            out.append(card_header(tag, slot, n, h))
            out += [f"  {ln}" for ln in st.card_desc.get(tag, ["(no description)"])]
    return "\n".join(out) + "\n" if out else None


def split_cards_text(text):
    """[(header line, [body lines without their two-space indent])] of a card record; ValueError on a line that is neither."""
    out = []
    for ln in text.splitlines():
        if ln.startswith("== "):
            out.append((ln, []))
        elif ln.startswith("  ") and out:
            out[-1][1].append(ln[2:])
        else:
            raise ValueError(f"a line of the card record that is neither a header nor an indented description line: {ln[:40]!r}")
    return out


def cards_problems(plan, logs, text):
    """A retained capture's card record against its log. The headers must be those of the log's `card` lines, in order (slot, length and
    hash). Each description under a header was made from the copy itself, which is gone, so it cannot be re-derived: it must be
    **complete** (`mcd_inspect.parse_description`: every line kind of the structure, in order, the directory and data groups tiling the
    15 blocks, the counts agreeing with the directory, one chain per first block, the frame groups tiling their ranges) and **its own**:
    its `changed since` line names the copy of the same slot before it in the log (or nothing earlier), and says `none` exactly when
    the two copies have the same hash."""
    want = [card_header(tag, *logs[k].cards[tag]) for k, p in enumerate(plan) if k < len(logs) for tag, _ in p.get("cards", ())
            if tag in logs[k].cards]
    if not any(p.get("cards") for p in plan):
        return []
    if text is None:
        return ["the card record (<variant>.cards.txt) is missing"]
    try:
        parts = split_cards_text(text)
    except ValueError as e:
        return [str(e)]
    got = [h for h, _ in parts]
    if got != want:
        return [f"the card record has {len(got)} headers, the log {len(want)} card copies, or they differ"]
    problems = []
    last = {}
    copies = [(tag, logs[k].cards[tag]) for k, p in enumerate(plan) if k < len(logs) for tag, _ in p.get("cards", ()) if tag in logs[k].cards]
    for (tag, (slot, _n, h)), (_hdr, body) in zip(copies, parts):
        try:
            rec = mcd_inspect.parse_description(body)
        except ValueError as e:
            problems.append(f"card copy {tag!r}: its description is not a complete structural record: {e}")
            last[slot] = (tag, h)
            continue
        prev_tag, frames = rec["changed"]
        before = last.get(slot)
        if prev_tag != (before[0] if before else None):
            problems.append(f"card copy {tag!r}: `changed since` names {prev_tag!r}, the copy of slot {slot} before it in the log is "
                            f"{before[0] if before else 'none'!r}")
        elif before and bool(frames) == (before[1] == h):
            problems.append(f"card copy {tag!r}: `changed since` lists {len(frames)} ranges, but its hash is "
                            f"{'equal to' if before[1] == h else 'different from'} the earlier copy's")
        last[slot] = (tag, h)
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
            if not name.isprintable():
                parts.append(f"dirent untouched (size word {size:#x})")
            else:
                w = lambda o: int.from_bytes(data[o:o + 4], "little")  # noqa: E731
                parts.append(f"dirent name={name!r} attr={w(0x14):#x} size={size} next={w(0x1C):#x} first={w(0x20):#x} resv={w(0x24):#x}")
    for tag, (slot, n, h) in st.cards.items():
        parts.append(f"card {tag} slot={slot} len={n} fnv={h:08x}")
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
    cls = lambda d: ", ".join(f"{CLASS_NAMES.get(c, f'{c:X} (not opened)')} {n}" for c, n in d.items())  # noqa: E731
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
    problems = validate(pl, logs, text, f"PASS steps={len(pl)}")
    cards_path = Path(path).with_name(f"{variant}.cards.txt")
    if not problems and any(p.get("cards") for p in pl):
        problems += cards_problems(pl, logs, cards_path.read_text() if cards_path.is_file() and not cards_path.is_symlink() else None)
    return problems, logs


def check_inputs(out, scratch, inputs):
    """Refuses (SetupError, before any directory is created or Redux started) an input `(path, what)` that is, or resolves into, the
    output directory `out` or the scratch parent: a BIOS image named `<out>/present.log` would be replaced by the run's own log, the disc
    image or a binary in the scratch directory deleted with it. The rule is `redux_rand.check_inputs`: `realpath` (every symbolic link
    followed) judged against both directories, and an existing input compared by (st_dev, st_ino) with the entries already in `out`."""
    try:
        redux_rand.check_inputs(out, scratch, inputs)
    except redux_rand.SetupError as e:
        raise SetupError(str(e)) from e


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--variant", action="append", choices=sorted(VARIANT_CASES), help="present (both slots hold a card; default), swapped (the same with slot 2 first: whether a difference between the slots is the slot or the order) nocard (slot 2 empty), infoq (when `_card_info` refuses) or loadq (what `_card_load`'s duration depends on); T1: fresh (Redux's own card files), gameseq (the game's ready and NEW-branch sequences, loads to completion), newcard (no `_bu_init`), unfmt / badhdr / baddir / full / populated / dirty (images built by tools/pc/mcd_inspect.py in slot 1), stale (stale-ready starts, slot 2 empty); repeatable")
    ap.add_argument("--cue", default=str(DEFAULT_CUE), help="the disc image in the drive (default build/us/MML.cue; read-only)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="raw logs (default build/pc/libcard; must be under build/)")
    ap.add_argument("--only", action="append", metavar="CASE", help="only this case (and init, idle); cases: " + " ".join(CASES))
    ap.add_argument("--timeout", type=float, default=900.0)
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--list", action="store_true", help="list the steps and exit")
    ap.add_argument("--revalidate", metavar="DIR", help="no Redux: validate the retained captures DIR/<variant>.log (DIR under build/) against the current plan and print the record")
    ap.add_argument("--bios", metavar="FILE", help="run on this BIOS file (`-bios FILE`, read only). Default: the `Scph7001.bin` beside the Redux binary when there is one (this tool's pcsx.json in the scratch directory makes Redux portable and names no BIOS, and then Redux runs OpenBIOS even with that file beside it: measured 2026-10-06, docs/emulator.md); `none`: pass no `-bios`, so OpenBIOS")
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
        bios_file = args.bios
        if bios_file is None and (Path(redux).parent / "Scph7001.bin").is_file():
            # this tool's pcsx.json names no BIOS and then Redux runs OpenBIOS even with the file beside the binary (measured 2026-10-06),
            # unlike the tools that leave Redux's own search to find it: name it, so that every probe measures the same BIOS
            bios_file = str(Path(redux).parent / "Scph7001.bin")
        elif bios_file == "none":
            bios_file = None
        if bios_file and not Path(bios_file).is_file():
            raise SetupError(f"no BIOS file: {bios_file}")
        pre = buildpath.Preflight(rc.under_build, SetupError)
        out = pre.dir(args.out, "--out")
        for v in variants:
            for slot in KEEP_IMAGES.get(v, {}):
                pre.file(out / f"{v}.slot{slot + 1}.mcd", "the kept card copy")
            pre.file(out / f"{v}.log", "the final log")
            pre.file(out / f"{v}.bios", "the BIOS record")
            pre.file(out / f"{v}.cards.txt", "the card record")
        parent = pre.scratch(SCRATCH_PARENT)
        check_inputs(out, parent, [(redux, "the Redux binary"), (cue, "the disc image cue"), (EXE, "the game EXE"), (ELF, "the game ELF"),
                                   *([(bios_file, "the BIOS file")] if bios_file else [])])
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
                ok, msg, logs, bios = run_plan(redux, v, cue, plans[v], work, args.timeout, bios=bios_file)
                rc.write_output_file(out / f"{v}.log", (work / "probe.log").read_text() if (work / "probe.log").is_file() else "")
                # the probe log is parsed strictly (and revalidated), so the BIOS has a file of its own beside it
                rc.write_output_file(out / f"{v}.bios", smoke.bios_record(bios), "the BIOS record")
                ctext = cards_text(logs) if ok else None
                if ctext:
                    rc.write_output_file(out / f"{v}.cards.txt", ctext, "the card record")
                if ok:
                    for slot, tag in KEEP_IMAGES.get(v, {}).items():
                        data = next((st.card_data[tag] for st in logs if tag in st.card_data), None)
                        if data is not None:
                            write_image_file(out / f"{v}.slot{slot + 1}.mcd", data)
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
