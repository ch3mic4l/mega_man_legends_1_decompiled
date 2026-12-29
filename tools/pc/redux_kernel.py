#!/usr/bin/env python3
"""Measure the BIOS kernel calls the game makes in PCSX-Redux (docs/pc-port/kernel-and-events.md, "Kernel and events"; M7 task 3).

    .venv/bin/python tools/pc/redux_kernel.py [--cue build/us/MML.cue] [--elf build/us/main.elf] [--frames 450]
                                              [--timeout 300] [--out build/pc/kernel] [--redux PATH] [--log FILE]

Runs the boot smoke (redux/boot_smoke.lua: title -> New Game menu -> first stage -> --frames live frames, headless, interpreter)
with redux/kernel_probe.lua loaded through MML_SMOKE_PROBE. The probe is passive (Exec breakpoints, reads of RAM and registers, no
write to the guest). Three things are measured:

1. The kernel calls. The watched functions come from the ELF and `objdump -d` of it, not from a list: every function whose first
   three instructions are one of the BIOS call shapes (`li t2,0xA0|0xB0|0xC0; jr t2; li t1,N`: the A0/B0/C0 table jumps, and
   `li a0,N; syscall; jr ra`: the exception-vector calls) and that has a `jal` in main.elf, plus the memory-card, pad and
   root-counter library functions (EXTRA below) that call them. Every call is logged at its entry (`a0..a3`, `ra`, where the caller
   is: library text, game code, or an overlay; the running thread's index, from the kernel's own words at KUSEG 0x108/0x110) and its
   `v0` at the return site (`jal` + 8; matched to the pending call of that thread by `ra`; a call made from an overlay has no return
   site watched and is only counted). A thread switch is the one call that does not come back to its site: the thread a `ChangeTh`
   left for a restart (`CloseTh`, `OpenTh` on the same slot) never resumes, so an `OpenTh` that takes the slot clears what is still
   pending on it (`clear` lines).
2. The cold start of InitGeom: the 32 GTE control registers and CP0 Status at the entry of `__main` (before any ROCK_NEO code ran),
   at InitGeom's entry and at its return, compared with what `src/pc/psyq/libgte.c`'s InitGeom writes (read from the source).
3. `__main`: the instructions executed, the stores made to RAM and the distinct program counters between its entry and its return,
   the 4 KiB pages of the 2 MiB that changed (page hashes before and after), and the `.ctors`/`__CTOR_LIST__` evidence of the
   linked ELF and its map.

Facts only: names, addresses, arguments, return values, register values and counts; never memory contents. The tool prints per smoke
state the calls and their return values, the thread-switch classes against the study's numbers (A.1), the InitGeom table and the
`__main` counts. The raw log goes to --out/kernel.log; --out/kernel.json holds every call in order and the analysis.

The disc image is the one `make disc` builds, the ELF its main. A run only counts if the smoke itself passes (the log of a failed run
is kept). Everything the tool writes stays under build/ (an outside --out is a setup error); Redux runs under `nice -n 10` in a
process group of its own with a wall-clock timeout. --log and the final log and JSON must resolve under build/ and not be symlinks,
checked before anything starts, and no two of the three may be the same file; the writes go through buildpath.publish_confined (the rule
judged again at the write, directory descriptors opened without following links, temporary file, fsync, rename: an existing complete
file survives a failed write).

Exit status: 0 the run completed, 1 the smoke failed or the probe's log is malformed, incomplete or reports an error, 2 setup error
(no Redux, disc image or ELF, a symbol missing from the ELF, an --out, --log or output outside build/ or a symlink), 128+n a
terminating signal n.
"""
import argparse
import collections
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
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import redux_fncov  # noqa: E402
import buildpath  # noqa: E402
import redux_libcd  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "kernel_probe.lua"
FNV = ROOT / "redux" / "ramhash_fnv.lua"
LIBGTE = ROOT / "src" / "pc" / "psyq" / "libgte.c"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "kernel"
SCRATCH_PARENT = BUILD / "pc" / "kernel-work"
SCHEMA = 1

# Library functions that are not BIOS table jumps themselves but make the kernel calls of the memory card, the pads and the root
# counters (the M7 study C.2). Watched when the ELF has them and main calls them.
EXTRA = ("InitCARD", "StartCARD", "StopCARD", "_ExitCard", "InitPAD", "StartPAD", "StopPAD", "PAD_init", "SetRCnt", "GetRCnt",
         "StartRCnt", "StopRCnt", "ResetRCnt")
INIT_GEOM, MAIN_FN = "InitGeom", "__main"
NORETURN = ("ReturnFromException",)      # the exception handler's exit: it restores the interrupted context, it does not come back
STATE_ORDER = ("LOGO", "TITLE", "MENU", "DWELL", "STAGE", "LIVE")
TABLES = {160: "A0", 176: "B0", 192: "C0"}
CTRL_NAMES = ("R11R12", "R13R21", "R22R23", "R31R32", "R33", "TRX", "TRY", "TRZ", "L11L12", "L13L21", "L22L23", "L31L32", "L33",
              "RBK", "GBK", "BBK", "LR1LR2", "LR3LG1", "LG2LG3", "LB1LB2", "LB3", "RFC", "GFC", "BFC", "OFX", "OFY", "H", "DQA",
              "DQB", "ZSF3", "ZSF4", "FLAG")
# The study's counts (.team/m7-design-r1-report.md, A.1: 450 live frames, the default menu timing), per smoke state: (OpenTh, CloseTh,
# ChangeTh from the scheduler to a task, ChangeTh back to the scheduler (the study splits it into a yield site and a restart/exit
# site: 139 + 2 in LOGO), EnterCriticalSection in all, or None where the study gives no number). The study's "up to the menu" row
# is the MENU state alone (OpenTh "5 (+3)": 3 more already in LOGO).
A1 = collections.OrderedDict([
    ("LOGO", (3, 2, 141, 141, 15)),
    ("MENU", (5, 4, 309, 309, None)),
    ("STAGE", (2, 2, 46, 46, None)),
    ("LIVE", (1, 2, 297, 297, 3)),
])


class SetupError(Exception):
    pass


# --- the symbols handed to the probe ---------------------------------------------------------------------------------------

def merge_ranges(ranges):
    """[(lo, hi)] sorted with touching or overlapping ranges joined (hi exclusive)."""
    out = []
    for lo, hi in sorted(ranges):
        if out and lo <= out[-1][1]:
            out[-1] = (out[-1][0], max(out[-1][1], hi))
        else:
            out.append((lo, hi))
    return out


INSN_RE = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*?)\s*$")
JAL_RE = re.compile(r"^\s*([0-9a-f]+):\s+jal\s+([0-9a-f]+)")
J_RE = re.compile(r"^\s*([0-9a-f]+):\s+j\s+([0-9a-f]+)")


def parse_insns(objdump_text):
    """{address: (mnemonic, operands)} of an `objdump -d --no-show-raw-insn` listing."""
    out = {}
    for line in objdump_text.splitlines():
        m = INSN_RE.match(line)
        if m:
            out[int(m.group(1), 16)] = (m.group(2), m.group(3).split(" <")[0].strip())
    return out


def parse_jumps(objdump_text, jal=True):
    """[(instruction address, target)] of every `jal` (jal=True) or plain `j` of the listing."""
    rx = JAL_RE if jal else J_RE
    return [(int(m.group(1), 16), int(m.group(2), 16)) for m in map(rx.match, objdump_text.splitlines()) if m]


def wrapper_shape(insns, addr):
    """The BIOS call shape at `addr` as ('A0'|'B0'|'C0'|'syscall', N), or None. `li t2,0xB0; jr t2; li t1,N` is the table jump (the
    delay slot loads the function number); `li a0,N; syscall; jr ra` the exception-vector call (N 1 EnterCriticalSection, 2 Exit)."""
    i0, i1, i2 = insns.get(addr), insns.get(addr + 4), insns.get(addr + 8)
    if not (i0 and i1 and i2):
        return None
    if i0[0] == "li" and i0[1].startswith("t2,") and i1 == ("jr", "t2") and i2[0] == "li" and i2[1].startswith("t1,"):
        try:
            table, n = int(i0[1][3:], 0), int(i2[1][3:], 0)
        except ValueError:
            return None
        return (TABLES[table], n) if table in TABLES else None
    if i0[0] == "li" and i0[1].startswith("a0,") and i1[0] == "syscall" and i2 == ("jr", "ra"):
        try:
            return ("syscall", int(i0[1][3:], 0))
        except ValueError:
            return None
    return None


def canonical(names):
    """One name for an address that has several (an alias): the one without a leading underscore first, then alphabetical."""
    return sorted(names, key=lambda n: (n.startswith("_"), n))[0]


def find_watched(funcs, insns, jals):
    """({address: {'name', 'aliases', 'shape': (table, N) or None}}, notes): the kernel-call functions main.elf has and calls. A
    wrapper (wrapper_shape) or an EXTRA function with at least one `jal` to it. `funcs`: elf_functions' result, `insns`:
    parse_insns', `jals`: parse_jumps'."""
    called = {t for _, t in jals}
    by_addr = collections.defaultdict(list)
    for n, a, _ in funcs:
        by_addr[a].append(n)
    out, notes = {}, []
    for addr, names in sorted(by_addr.items()):
        shape = wrapper_shape(insns, addr)
        extra = [n for n in names if n in EXTRA]
        if shape is None and not extra:
            continue
        if addr not in called:
            notes.append(f"{canonical(names)} (0x{addr:08X}) has no jal in main.elf: not watched")
            continue
        out[addr] = {"name": canonical(names), "aliases": sorted(set(names) - {canonical(names)}), "shape": shape}
    present = {n for n, _, _ in funcs}
    for n in EXTRA:
        if n not in present:
            notes.append(f"{n} is not in the ELF")
    return out, notes


def probe_symbols(funcs, tiers, jals, insns, symbols):
    """The chunk the probe loads, as a dict: Funcs {name: addr}, Sites [(return address, name)], Lib [(lo, hi)] (main's functions
    that are in no C unit: the Psy-Q library), Game_stage, Main_gp, Main_lo, Main_hi, Init_geom, Main_fn, and `watched` (the detection
    result). `funcs`: elf_functions' result, `tiers`: the game functions' names, `jals`: parse_jumps', `insns`: parse_insns',
    `symbols`: smoke.elf_symbols' result. A symbol missing from the ELF is a SetupError."""
    by_name = {n: (a, s) for n, a, s in funcs}
    data = {n: a for n, a, _, _ in symbols}
    missing = [n for n in (INIT_GEOM, MAIN_FN) if n not in by_name] + [n for n in ("Game_stage", "_gp") if n not in data]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    watched, notes = find_watched(funcs, insns, jals)
    for special in (INIT_GEOM, MAIN_FN):
        a = by_name[special][0]
        if a not in watched:
            watched[a] = {"name": special, "aliases": [], "shape": None}
    fn_addr = {w["name"]: a for a, w in watched.items()}
    if len(fn_addr) != len(watched):
        raise SetupError("two watched functions share a name")
    sites = sorted({(src + 8, watched[t]["name"]) for src, t in jals if t in watched and watched[t]["name"] != MAIN_FN})
    lib = merge_ranges((a, a + s) for n, a, s in funcs if n not in tiers and s)
    text_lo = min(a for _, a, _ in funcs)
    text_hi = max(a + s for _, a, s in funcs)
    return {"Funcs": fn_addr, "Sites": sites, "Lib": lib, "Game_stage": data["Game_stage"], "Main_gp": data["_gp"],
            "Main_lo": text_lo, "Main_hi": text_hi, "Noreturn": [n for n in NORETURN if n in fn_addr],
            "Init_geom": INIT_GEOM, "Main_fn": MAIN_FN, "watched": watched, "notes": notes}


def lua_text(syms):
    """The text of the chunk MML_KERNEL_SYMS names."""
    lines = ["-- generated by tools/pc/redux_kernel.py from the build's ELF; do not edit", "return {",
             f"    Game_stage = 0x{syms['Game_stage']:08X},", f"    Main_gp = 0x{syms['Main_gp']:08X},",
             f"    Main_lo = 0x{syms['Main_lo']:08X},", f"    Main_hi = 0x{syms['Main_hi']:08X},",
             f"    Init_geom = \"{syms['Init_geom']}\",", f"    Main_fn = \"{syms['Main_fn']}\",", "    Funcs = {"]
    lines += [f"        [\"{n}\"] = 0x{a:08X}," for n, a in sorted(syms["Funcs"].items())]
    lines += ["    },", "    Noreturn = {" + ", ".join(f'"{n}"' for n in syms["Noreturn"]) + "},", "    Sites = {"]
    lines += [f"        {{ addr = 0x{a:08X}, fn = \"{n}\" }}," for a, n in syms["Sites"]]
    lines += ["    },", "    Lib = {"]
    lines += [f"        {{ 0x{lo:08X}, 0x{hi:08X} }}," for lo, hi in syms["Lib"]]
    lines += ["    },", "}"]
    return "\n".join(lines) + "\n"


# --- the log ---------------------------------------------------------------------------------------------------------------

HEX = r"0x[0-9a-f]{8}"
PHASE = r"(?P<phase>[A-Z]+/win=0x[0-9a-f]+/gs=-?\d+)"
CREGS = r"(?P<regs>(?:r\d+=0x[0-9a-f]{8} ?){32})"
LINE_RES = {
    "kernel": re.compile(r"kernel (?P<version>\d+) poison=(?P<poison>[01])$"),
    "call": re.compile(rf"call (?P<seq>\d+) {PHASE} th=(?P<th>-?\d+) (?P<fn>\w+) a0=(?P<a0>{HEX}) a1=(?P<a1>{HEX}) a2=(?P<a2>{HEX}) "
                       rf"a3=(?P<a3>{HEX}) ra=(?P<ra>{HEX}) from=(?P<from>game|lib|ovl) watch=(?P<watch>[01])$"),
    "ret": re.compile(rf"ret (?P<seq>\d+) th=(?P<th>-?\d+) v0=(?P<v0>{HEX})$"),
    "clear": re.compile(r"clear (?P<seq>\d+) th=(?P<th>-?\d+) n=(?P<n>\d+)$"),
    "cp2c": re.compile(rf"cp2c (?P<label>main|geom-natural|geom-before|geom-after) seq=(?P<seq>\d+) sr=(?P<sr>{HEX}) {CREGS}$"),
    "main": re.compile(r"main (?P<kind>entry|ret|pages|pc|control) ?(?P<rest>.*)$"),
    "phase": re.compile(rf"phase {PHASE} frames=(?P<frames>\d+)$"),
    "error": re.compile(r"error (?P<k>\d+) (?P<text>.+)$"),
    "end": re.compile(r"end errors=(?P<errors>\d+) calls=(?P<calls>\d+) rets=(?P<rets>\d+) cleared=(?P<cleared>\d+) "
                      r"pending=(?P<pending>\d+) unwatched=(?P<unwatched>\d+)$"),
}
MAIN_RES = {
    "entry": re.compile(rf"ra=(?P<ra>{HEX})$"),
    "ret": re.compile(r"instr=(?P<instr>\d+) stores=(?P<stores>\d+) pcs=(?P<pcs>\d+)$"),
    "pages": re.compile(r"differ=(?P<n>\d+)(?: (?P<list>\d+(?:,\d+)*))?$"),
    "pc": re.compile(rf"(?P<pc>{HEX}) n=(?P<n>\d+)$"),
    "control": re.compile(r"stores=(?P<stores>\d+) pages=(?P<pages>\d+)$"),
}


def parse_log(text):
    """The probe's log -> {'version', 'calls': [dict], 'clears': [dict], 'cp2c': [dict], 'main': dict, 'frames': {phase: n},
    'errors': [text], 'end': dict or None, 'after_end': bool}. A call dict has seq, phase, state, th, fn, args [a0..a3], ra, from,
    watch, v0 (None until its `ret` line) and ret_th. A line that is not in the format, a `ret` for a call that was not logged
    or twice are a ValueError naming it."""
    out = {"version": None, "poison": False, "calls": [], "clears": [], "cp2c": [],
           "main": {"pcs": [], "entry": None, "ret": None, "pages": None, "control": None},
           "frames": {}, "errors": [], "end": None, "after_end": False}
    by_seq = {}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        word = line.split(None, 1)[0]
        rx = LINE_RES.get(word)
        m = rx.match(line) if rx else None
        if not m:
            raise ValueError(f"line {n}: not a kernel line: {line!r}")
        d = m.groupdict()
        if out["end"] is not None:
            out["after_end"] = True
        if word == "kernel":
            out["version"] = int(d["version"])
            out["poison"] = d["poison"] == "1"
        elif word == "call":
            seq = int(d["seq"])
            if seq in by_seq:
                raise ValueError(f"line {n}: call {seq} logged twice")
            c = {"seq": seq, "phase": d["phase"], "state": d["phase"].split("/")[0], "th": int(d["th"]), "fn": d["fn"],
                 "args": [int(d[k], 16) for k in ("a0", "a1", "a2", "a3")], "ra": int(d["ra"], 16), "from": d["from"],
                 "watch": d["watch"] == "1", "v0": None, "ret_th": None}
            by_seq[seq] = c
            out["calls"].append(c)
        elif word == "ret":
            c = by_seq.get(int(d["seq"]))
            if c is None:
                raise ValueError(f"line {n}: ret for call {d['seq']}, which was not logged")
            if c["v0"] is not None:
                raise ValueError(f"line {n}: call {d['seq']} returned twice")
            c["v0"], c["ret_th"] = int(d["v0"], 16), int(d["th"])
        elif word == "clear":
            if int(d["seq"]) not in by_seq:
                raise ValueError(f"line {n}: clear for call {d['seq']}, which was not logged")
            out["clears"].append({"seq": int(d["seq"]), "th": int(d["th"]), "n": int(d["n"])})
        elif word == "cp2c":
            regs = [int(x.split("=")[1], 16) for x in d["regs"].split()]
            out["cp2c"].append({"label": d["label"], "seq": int(d["seq"]), "sr": int(d["sr"], 16), "regs": regs})
        elif word == "main":
            sub = MAIN_RES[d["kind"]].match(d["rest"])
            if not sub:
                raise ValueError(f"line {n}: not a `main {d['kind']}` line: {line!r}")
            s = sub.groupdict()
            if d["kind"] == "entry":
                out["main"]["entry"] = {"ra": int(s["ra"], 16)}
            elif d["kind"] == "ret":
                out["main"]["ret"] = {k: int(v) for k, v in s.items()}
            elif d["kind"] == "control":
                out["main"]["control"] = {k: int(v) for k, v in s.items()}
            elif d["kind"] == "pages":
                out["main"]["pages"] = {"n": int(s["n"]), "list": [int(x) for x in s["list"].split(",")] if s["list"] else []}
            else:
                out["main"]["pcs"].append({"pc": int(s["pc"], 16), "n": int(s["n"])})
        elif word == "phase":
            out["frames"][d["phase"]] = int(d["frames"])
        elif word == "error":
            out["errors"].append(d["text"])
        elif word == "end":
            out["end"] = {k: int(v) for k, v in d.items()}
    if out["version"] != 1:
        raise ValueError("no `kernel 1` header line (an empty or foreign log)")
    return out


def abandoned(log):
    """{seq: reason} of the calls without a return that the log explains: 'cleared' (an OpenTh took the thread slot they were
    pending on, after them). The rest is `unreturned` (see split_unreturned)."""
    out = {}
    calls = {c["seq"]: c for c in log["calls"]}
    opens = [(cl["seq"], cl["th"], cl["n"]) for cl in log["clears"] if cl["n"] > 0]
    for c in log["calls"]:
        if c["v0"] is not None or not c["watch"]:
            continue
        for seq, slot, _ in opens:
            if seq > c["seq"] and slot == c["th"]:
                out[c["seq"]] = "cleared"
                break
    del calls
    return out


def split_unreturned(log):
    """([calls cleared by an OpenTh], [calls still pending at the end]) among the watched calls with no return."""
    gone = abandoned(log)
    cleared, pending = [], []
    for c in log["calls"]:
        if c["v0"] is None and c["watch"]:
            (cleared if c["seq"] in gone else pending).append(c)
    return cleared, pending


def validate_log(log):
    """[problem, ...]: why a parsed log cannot be a finished, clean measurement (empty = fine)."""
    out = []
    end = log["end"]
    if end is None:
        out.append("no `end` line: the probe's final dump was never written (cut-off run, or the log could not be written)")
    elif log["after_end"]:
        out.append("lines after the `end` line")
    if log["errors"] or (end and end["errors"]):
        n = end["errors"] if end else len(log["errors"])
        out.append(f"the probe recorded {n} error(s): " + "; ".join(log["errors"] or ["(texts missing)"]))
    calls = log["calls"]
    if end is not None:
        rets = sum(1 for c in calls if c["v0"] is not None)
        unwatched = sum(1 for c in calls if not c["watch"])
        cleared = sum(cl["n"] for cl in log["clears"])
        if end["calls"] != len(calls) or end["rets"] != rets or end["unwatched"] != unwatched or end["cleared"] != cleared:
            out.append(f"the `end` line counts {end['calls']} call(s), {end['rets']} return(s), {end['unwatched']} unwatched and "
                       f"{end['cleared']} cleared, the log holds {len(calls)}, {rets}, {unwatched} and {cleared}")
        elif len(calls) != rets + unwatched + cleared + end["pending"]:
            out.append(f"{len(calls)} call(s) are not {rets} returned + {unwatched} unwatched + {cleared} cleared + {end['pending']} "
                       f"pending (a dropped call)")
    live = sum(n for ph, n in log["frames"].items() if ph.startswith("LIVE/"))
    if live == 0:
        out.append("no LIVE frame: the smoke's first stage was never observed")
    if not calls:
        out.append("no call was logged (no game code called a watched function while gp was ROCK_NEO's)")
    _, pending = split_unreturned(log)
    # only a thread switch (and a thread's own CloseTh, which is followed by one) may be left without its return: the context the
    # call was made from is suspended, or closed and never resumed; anything else is a return the probe lost
    odd = [c for c in pending if c["fn"] not in ("ChangeTh", "CloseTh")]
    if odd:
        out.append(f"{len(odd)} call(s) without a recorded return: " + ", ".join(f"#{c['seq']} {c['fn']}" for c in odd[:5])
                   + (", ..." if len(odd) > 5 else ""))
    if len(pending) > 4:
        out.append(f"{len(pending)} call(s) still pending at the end, more than the contexts a run can hold suspended")
    m = log["main"]
    if m["entry"] is None or m["ret"] is None or m["pages"] is None:
        out.append("`__main` was not observed from entry to return")
    elif m["ret"]["pcs"] != len(m["pcs"]):
        out.append(f"`main ret` counts {m['ret']['pcs']} distinct pc(s), the log lists {len(m['pcs'])}")
    if m["entry"] is not None and (m["control"] is None or m["control"]["stores"] == 0 or m["control"]["pages"] == 0):
        out.append("the control of the `__main` measurement is missing or saw no store / no changed page after `__main` returned "
                   f"({m['control']}): the store breakpoint or the page hash cannot be trusted")
    if not any(c["label"] == "geom-before" for c in log["cp2c"]) or not any(c["label"] == "geom-after" for c in log["cp2c"]):
        out.append("no InitGeom call with both register snapshots")
    return out


# --- the analysis ----------------------------------------------------------------------------------------------------------

def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


def state_order(state):
    return STATE_ORDER.index(state) if state in STATE_ORDER else len(STATE_ORDER)


def counts(log):
    """{state: {fn: {'n': calls, 'game': from game code, 'lib': from library code, 'ovl': from overlays, 'rets': {v0 (signed): n},
    'unreturned': n}}}."""
    out = collections.OrderedDict()
    for c in log["calls"]:
        per = out.setdefault(c["state"], {}).setdefault(c["fn"], {"n": 0, "game": 0, "lib": 0, "ovl": 0, "rets": collections.Counter(),
                                                                  "unreturned": 0})
        per["n"] += 1
        per[c["from"]] += 1
        if c["v0"] is None:
            per["unreturned"] += 1
        else:
            per["rets"][s32(c["v0"])] += 1
    return out


def changeth_class(c):
    """'sched->task' (the main thread, index 0, switches to another), 'task->sched' (another switches to thread 0) or 'other'."""
    target = c["args"][0] & 0xFFFF
    if c["th"] == 0 and target != 0:
        return "sched->task"
    if c["th"] > 0 and target == 0:
        return "task->sched"
    return "other"


def changeth_sites(log):
    """{return address: n}: the ChangeTh calls by the address they return to (jal site + 8), one per call site in the game."""
    return collections.Counter(c["ra"] for c in log["calls"] if c["fn"] == "ChangeTh")


def row_counts(calls):
    """The thread-call counts of a list of calls: OpenTh, CloseTh, ChangeTh by class (and `back_sites`: the return addresses of the
    task -> scheduler ones), EnterCriticalSection in all and by side."""
    o = {"OpenTh": 0, "CloseTh": 0, "EnterCriticalSection": 0, "EnterCriticalSection game": 0, "EnterCriticalSection lib": 0}
    ch, back = collections.Counter(), collections.Counter()
    for c in calls:
        if c["fn"] == "ChangeTh":
            ch[changeth_class(c)] += 1
            if changeth_class(c) == "task->sched":
                back[f"0x{c['ra']:08x}"] += 1
        elif c["fn"] in o:
            o[c["fn"]] += 1
            if c["fn"] == "EnterCriticalSection" and c["from"] in ("game", "lib"):
                o[f"EnterCriticalSection {c['from']}"] += 1
    return {"OpenTh": o["OpenTh"], "CloseTh": o["CloseTh"], "ChangeTh": sum(ch.values()), "sched->task": ch["sched->task"],
            "task->sched": ch["task->sched"], "other": ch["other"], "Enter": o["EnterCriticalSection"],
            "Enter game": o["EnterCriticalSection game"], "Enter lib": o["EnterCriticalSection lib"],
            "back_sites": dict(sorted(back.items()))}


def rungs(log):
    """{state: row_counts of that state's calls}, in smoke order."""
    by_state = collections.defaultdict(list)
    for c in log["calls"]:
        by_state[c["state"]].append(c)
    return collections.OrderedDict((st, row_counts(by_state[st])) for st in sorted(by_state, key=state_order))


def threads(log):
    """The handles OpenTh returned, in order, with the entry argument (a0), the stack (a1), and the thread index of the caller:
    [{'seq', 'state', 'entry', 'sp', 'gp', 'handle'}]; and the distinct (handle) CloseTh and ChangeTh targets."""
    opens = [{"seq": c["seq"], "state": c["state"], "entry": c["args"][0], "sp": c["args"][1], "gp": c["args"][2],
              "handle": c["v0"]} for c in log["calls"] if c["fn"] == "OpenTh"]
    return opens


def hle_initgeom(libgte_text):
    """{control register: value} the HLE's InitGeom writes, read from src/pc/psyq/libgte.c: `gte_ctc2(CREG_NAME, value)` in the body of
    `void InitGeom(void)`, the register numbers from the file's own enum. A call that is not of that shape is a SetupError (the
    comparison would silently miss it)."""
    enum = re.search(r"enum\s*\{(.*?)\};", libgte_text[:libgte_text.find("data register numbers")], re.S)
    if not enum:
        raise SetupError("libgte.c: no control register enum")
    cregs = {m.group(1): int(m.group(2), 0) for m in re.finditer(r"(CREG_\w+)\s*=\s*(\w+)", enum.group(1))}
    body = re.search(r"void InitGeom\(void\)\s*\{(.*?)\n\}", libgte_text, re.S)
    if not body:
        raise SetupError("libgte.c: no InitGeom definition")
    out = {}
    for stmt in (s.strip() for s in re.sub(r"/\*.*?\*/", "", body.group(1), flags=re.S).split(";")):
        if not stmt:
            continue
        m = re.fullmatch(r"gte_ctc2\((CREG_\w+),\s*(0x[0-9A-Fa-f]+|\d+)u?\)", stmt)
        if not m or m.group(1) not in cregs:
            raise SetupError(f"libgte.c: InitGeom has a statement this tool cannot read: {stmt!r}")
        out[cregs[m.group(1)]] = int(m.group(2), 0)
    return out


def initgeom_table(log, hle):
    """The InitGeom comparison. {'calls': [{'seq', 'state', 'changed': {reg: (before, after)}}], 'main': regs or None, 'first': dict,
    'rows': [{'reg', 'name', 'main', 'before', 'after', 'hle', 'verdict'}], 'verdict': 'MATCH' | 'DIFF', 'differences': [text]}. The
    table is for the first call (the cold one); `hle` is hle_initgeom's result. A register is a difference if the original changed
    it (before != after) and the HLE does not write that value, or the HLE writes a value the original did not leave."""
    snaps = {(c["label"], c["seq"]): c for c in log["cp2c"]}
    main = next((c for c in log["cp2c"] if c["label"] == "main"), None)
    seqs = sorted({s for (lab, s) in snaps if lab == "geom-before"})
    calls = []
    for s in seqs:
        b, a = snaps.get(("geom-before", s)), snaps.get(("geom-after", s))
        if not (a and b):
            continue
        call = next((c for c in log["calls"] if c["seq"] == s), None)
        calls.append({"seq": s, "state": call["state"] if call else "?",
                      "changed": {i: (b["regs"][i], a["regs"][i]) for i in range(32) if b["regs"][i] != a["regs"][i]},
                      "sr": (b["sr"], a["sr"])})
    if not calls:
        return {"calls": [], "main": main, "rows": [], "verdict": "NONE", "differences": ["no InitGeom call recorded"]}
    first = next(c for c in log["cp2c"] if c["label"] == "geom-before" and c["seq"] == calls[0]["seq"])
    natural = snaps.get(("geom-natural", calls[0]["seq"]))
    after = next(c for c in log["cp2c"] if c["label"] == "geom-after" and c["seq"] == calls[0]["seq"])
    rows, diffs = [], []
    for i in range(32):
        b, a, h = first["regs"][i], after["regs"][i], hle.get(i)
        changed = b != a
        if h is not None and h != a:
            verdict, why = "DIFF", f"HLE writes 0x{h:08X}, the original leaves 0x{a:08X}"
        elif changed and h is None:
            verdict, why = "DIFF", f"the original changes it (0x{b:08X} -> 0x{a:08X}), the HLE does not write it"
        elif h is not None and not changed:
            verdict, why = "same-value", "the HLE writes it, the original leaves it at the same value (it was already there)"
        elif changed:
            verdict, why = "ok", ""
        else:
            verdict, why = "-", ""
        if verdict == "DIFF":
            diffs.append(f"{CTRL_NAMES[i]} (cr{i}): {why}")
        rows.append({"reg": i, "name": CTRL_NAMES[i], "main": main["regs"][i] if main else None,
                     "natural": natural["regs"][i] if natural else None, "before": b, "after": a, "hle": h, "verdict": verdict})
    return {"calls": calls, "main": main, "poisoned": natural is not None,
            "first": {"seq": calls[0]["seq"], "sr": (first["sr"], after["sr"])}, "rows": rows,
            "verdict": "DIFF" if diffs else "MATCH", "differences": diffs}


def ctors_evidence(elf, map_path):
    """What the linked ELF and its map say about static constructors: the `.ctors`/`.init_array`/`.dtors` sections of the ELF, symbols
    named like constructor lists, and the map's mentions. {'sections': [...], 'symbols': [...], 'map_lines': [...], 'text_calls_main':
    }; the map's and the link script's lines that mention them (None: the file is missing)."""
    out = {"sections": [], "symbols": [], "map_lines": [], "ld_lines": []}
    try:
        r = subprocess.run([f"{configure.TOOLS}readelf", "-S", "-W", str(elf)], capture_output=True, text=True)
    except FileNotFoundError:
        raise SetupError(f"{configure.TOOLS}readelf not found (apt: binutils-mipsel-linux-gnu)") from None
    if r.returncode:
        raise SetupError(f"readelf failed on {elf}: {r.stderr.strip()[:200]}")
    for line in r.stdout.splitlines():
        m = re.match(r"\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)", line)
        if m:
            out["sections"].append({"name": m.group(1), "addr": int(m.group(2), 16), "size": int(m.group(3), 16)})
    out["sections"] = [s for s in out["sections"] if s["name"] in (".main", ".shl_slot")] + [
        s for s in out["sections"] if re.match(r"\.(ctors|dtors|init_array|fini_array|init|fini|eh_frame)", s["name"])]
    rx = re.compile(r"(^|[\s_.])(ctors?|dtors?)($|[\s_.])|__do_global|init_array|fini_array", re.I)
    out["symbols"] = sorted(n for n, _, _, _ in smoke.elf_symbols(elf) if rx.search(n))
    for key, path in (("map_lines", map_path), ("ld_lines", Path(elf).with_suffix(".ld"))):
        p = Path(path)
        out[key] = [ln.strip() for ln in p.read_text(errors="replace").splitlines() if rx.search(ln)][:20] if p.is_file() else None
    return out


def describe(log, hle=None, ctors=None):
    lines = []
    c = counts(log)
    states = sorted(c, key=state_order)
    lines.append("calls per smoke state (n = calls, g/l/o = from game code / library code / overlay, returns: v0 value and how often)")
    order = sorted({fn for st in c.values() for fn in st})
    for st in states:
        nframes = sum(n for ph, n in log["frames"].items() if ph.split("/")[0] == st)
        lines.append(f"[{st}] {nframes} vsync(s)")
        for fn in order:
            e = c[st].get(fn)
            if not e:
                continue
            rets = " ".join(f"v0={v} (x{k})" for v, k in sorted(e["rets"].items())[:6])
            tail = f" NO-RETURN {e['unreturned']}" if e["unreturned"] else ""
            lines.append(f"  {fn}: n={e['n']} g={e['game']} l={e['lib']} o={e['ovl']} ret: {rets or '-'}{tail}")
    cleared, pending = split_unreturned(log)
    lines.append(f"calls without a return among the watched: {len(cleared)} cleared by an OpenTh, {len(pending)} pending at the end"
                 + (" (" + ", ".join(f"#{x['seq']} {x['fn']}[th {x['th']}]" for x in pending) + ")" if pending else ""))
    lines.append("")
    lines.append("thread calls per smoke state against the study's A.1 (OpenTh, CloseTh, ChangeTh to a task / back to the scheduler, "
                 "EnterCriticalSection; the study's number in brackets)")
    r = rungs(log)
    for name, row in r.items():
        ref = A1.get(name)
        back = row["task->sched"] + row["other"]
        parts = [f"OpenTh {row['OpenTh']}", f"CloseTh {row['CloseTh']}",
                 f"ChangeTh {row['sched->task']} / {back} (total {row['ChangeTh']})",
                 f"Enter {row['Enter']} (game {row['Enter game']}, lib {row['Enter lib']})"]
        if ref:
            mine = (row["OpenTh"], row["CloseTh"], row["sched->task"], back, row["Enter"])
            marks = ["=" if ref[i] is None or ref[i] == mine[i] else f"differs, study {ref[i]}" for i in range(5)]
            parts = ([f"{x} [{m}]" for x, m in zip(parts[:2], marks[:2])]
                     + [f"ChangeTh {row['sched->task']} / {back} (total {row['ChangeTh']}) "
                        f"[{marks[2]}, {marks[3]}]", f"{parts[3]} [{marks[4]}]"])
        sites = ", ".join(f"{ra} x{n}" for ra, n in row["back_sites"].items())
        lines.append(f"  {name}: " + "; ".join(parts) + (f"; back via {sites}" if sites else ""))
    lines.append("")
    cs = changeth_sites(log)
    lines.append("ChangeTh by return address (one per call site in the game): "
                 + ", ".join(f"0x{ra:08x} x{n}" for ra, n in sorted(cs.items())))
    lines.append("")
    th = threads(log)
    lines.append("OpenTh: " + (", ".join(f"[{o['state']}] entry 0x{o['entry']:08x} sp 0x{o['sp']:08x} -> "
                                        f"{'0x%08x' % o['handle'] if o['handle'] is not None else '?'}" for o in th) or "never called"))
    lines.append("")
    if hle is not None:
        ig = initgeom_table(log, hle)
        lines.append(f"InitGeom: {len(ig['calls'])} call(s) (" + ", ".join(f"#{x['seq']} [{x['state']}]" for x in ig["calls"]) + ")")
        if ig["rows"]:
            nat = ig["poisoned"]
            lines.append("  registers: at `__main`'s entry | " + ("what the call found | " if nat else "")
                         + ("before the call (our poison)" if nat else "before the call")
                         + f" | after it | the HLE writes (verdict {ig['verdict']}); "
                         f"SR before/after: 0x{ig['first']['sr'][0]:08x}/0x{ig['first']['sr'][1]:08x}")
            for row in ig["rows"]:
                if row["verdict"] == "-" and row["main"] == row["before"]:
                    continue
                h = f"0x{row['hle']:08x}" if row["hle"] is not None else "-"
                m = f"0x{row['main']:08x}" if row["main"] is not None else "?"
                nt = f" 0x{row['natural']:08x} |" if nat else ""
                lines.append(f"  cr{row['reg']:<2} {row['name']:<7} {m} |{nt} 0x{row['before']:08x} | "
                             f"0x{row['after']:08x} | {h}  {row['verdict']}")
            for x in ig["differences"]:
                lines.append(f"  DIFF: {x}")
        for x in ig["calls"][1:]:
            changed = ", ".join(f"{CTRL_NAMES[i]} 0x{b:08x}->0x{a:08x}" for i, (b, a) in sorted(x["changed"].items()))
            lines.append(f"  call #{x['seq']} [{x['state']}] changed: " + (changed or "nothing"))
        lines.append("")
    m = log["main"]
    if m["ret"] is not None and m["pages"] is not None:
        lines.append(f"__main: {m['ret']['instr']} instruction(s) executed, {m['ret']['stores']} store(s) to RAM, "
                     f"{m['ret']['pcs']} distinct pc(s) "
                     f"({', '.join('0x%08x x%d' % (p['pc'], p['n']) for p in m['pcs'][:8])}); "
                     f"RAM pages changed (of 512): {m['pages']['n']}")
        if m["control"]:
            lines.append(f"  control, from `__main`'s return to the next kernel call: {m['control']['stores']} store(s), "
                         f"{m['control']['pages']} page(s) changed")
    if ctors is not None:
        lines.append("static constructors: sections "
                     + (", ".join(f"{s['name']} 0x{s['addr']:08x}+0x{s['size']:x}" for s in ctors["sections"]) or "-")
                     + "; symbols matching ctor/dtor/init_array: " + (", ".join(ctors["symbols"]) or "none")
                     + "; mentions in the map: " + (str(len(ctors["map_lines"])) if ctors["map_lines"] is not None else "(no map)")
                     + ", in the link script: " + (str(len(ctors["ld_lines"])) if ctors["ld_lines"] is not None else "(no script)"))
    return "\n".join(lines)


def to_json(log, hle, ctors, watched, notes, bios="?"):
    """The sequence and the analysis as a dict (written to kernel.json)."""
    cleared, pending = split_unreturned(log)
    return {
        "schema": SCHEMA,
        "watched": [{"name": w["name"], "addr": a, "aliases": w["aliases"], "shape": list(w["shape"]) if w["shape"] else None}
                    for a, w in sorted(watched.items())],
        "notes": notes,
        "bios": bios,
        "calls": [{"seq": c["seq"], "phase": c["phase"], "state": c["state"], "th": c["th"], "fn": c["fn"], "args": c["args"],
                   "ra": c["ra"], "from": c["from"], "watch": c["watch"], "v0": c["v0"], "ret_th": c["ret_th"]} for c in log["calls"]],
        "cleared": [c["seq"] for c in cleared], "pending_at_end": [c["seq"] for c in pending], "clears": log["clears"],
        "rungs": rungs(log), "changeth_sites": {f"0x{ra:08x}": n for ra, n in sorted(changeth_sites(log).items())},
        "poison": log["poison"], "a1": {k: list(v) for k, v in A1.items()},
        "initgeom": initgeom_table(log, hle) if hle is not None else None,
        "main": log["main"], "ctors": ctors, "frames": log["frames"],
    }


# --- running ---------------------------------------------------------------------------------------------------------------

def under_build(path, what):
    """The absolute path of an output, which must lie under build/ by its own spelling (`buildpath.under_build`)."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def checked_destination(path, what):
    """The path of a file this tool writes: under build/ by its own spelling, not a directory, not a symlink itself and, when it exists,
    a plain file with exactly one hard link. Checked before Redux starts or any file is opened."""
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
    """Publishes `text` as `path` all or nothing (`buildpath.publish_confined`: the lexical rule judged again now, directories walked
    with descriptors opened without following links, temporary file, fsync, rename)."""
    buildpath.publish_confined(path, text, what, build=BUILD, error=SetupError)


def reject_overlap(destinations):
    """`destinations` is [(what, path)]: no two may be the same file, by normalised spelling or, when both exist, by identity."""
    seen = []
    for what, p in destinations:
        for w2, p2 in seen:
            same = Path(os.path.abspath(p)) == Path(os.path.abspath(p2))
            if not same and os.path.lexists(p) and os.path.lexists(p2):
                try:
                    same = os.path.samestat(os.lstat(p), os.lstat(p2))
                except OSError:
                    pass
            if same:
                raise SetupError(f"{what} {p} and {w2} {p2} are the same file: every output of this tool has its own destination")
        seen.append((what, p))


def objdump_text(elf):
    try:
        r = subprocess.run([f"{configure.TOOLS}objdump", "-d", "--no-show-raw-insn", str(elf)], capture_output=True, text=True)
    except FileNotFoundError:
        raise SetupError(f"{configure.TOOLS}objdump not found (apt: binutils-mipsel-linux-gnu)") from None
    if r.returncode:
        raise SetupError(f"objdump failed on {elf}: {r.stderr.strip()[:200]}")
    return r.stdout


def universe(elf):
    """(funcs, tiers, jals, insns, symbols) read from the ELF and the C sources, for probe_symbols."""
    funcs = redux_fncov.elf_functions(elf)
    tiers = set(redux_fncov.source_tiers("main"))
    text = objdump_text(elf)
    return funcs, tiers, parse_jumps(text), parse_insns(text), smoke.elf_symbols(elf)


def run(cue, elf, frames, timeout, out, redux, log=None, grace=5.0, poison=False):
    """Returns (ok, message, log text, the symbols given to the probe, the BIOS Redux says it loaded)."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux).resolve()
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf),
                    ("boot script", SCRIPT), ("probe script", PROBE), ("hash script", FNV)):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    # every path this run writes is judged here, before the first directory is created, file written or subprocess started
    out = under_build(out, "--out")
    final_log = checked_destination(out / "kernel.log", "the final log")
    json_path = checked_destination(out / "kernel.json", "the JSON file")
    if log:
        log = checked_destination(log, "--log")
    reject_overlap([("the final log", final_log), ("the JSON file", json_path)] + ([("--log", log)] if log else []))
    parent = under_build(SCRATCH_PARENT, "the scratch directory")
    try:
        funcs, tiers, jals, insns, symbols = universe(elf)
    except redux_fncov.SetupError as e:
        raise SetupError(str(e)) from e
    syms = probe_symbols(funcs, tiers, jals, insns, symbols)
    try:
        out.mkdir(parents=True, exist_ok=True)
        if log and not log.parent.is_dir():
            raise SetupError(f"--log {log}: the directory {log.parent} does not exist")
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-kernel-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    try:
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        probe_syms_path = work / "kernel_syms.lua"
        probe_syms_path.write_text(lua_text(syms))
        result, probe_log, redux_out = work / "result.txt", work / "kernel.log", work / "redux.log"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_LIVE_FRAMES=str(frames),
                   MML_SMOKE_PROBE=str(PROBE), MML_KERNEL_LOG=str(probe_log), MML_KERNEL_SYMS=str(probe_syms_path),
                   MML_KERNEL_FNV=str(FNV), MML_KERNEL_POISON="1" if poison else "0")
        env.pop("MML_SMOKE_SHOTS", None)
        env.pop("MML_SMOKE_MENU_DWELL", None)
        env.pop("MML_SMOKE_NO_INPUT", None)
        cmd = smoke.redux_command(redux, cue, SCRIPT, (work / "mc1.mcd", work / "mc2.mcd"))

        def publish():
            """The probe log (kept for a failed or interrupted run too: it is the diagnostic) and Redux's stdout to --log."""
            log_text = probe_log.read_text(errors="replace") if probe_log.is_file() else ""
            write_output(final_log, log_text, "the final log")
            if log:
                write_output(log, redux_out.read_text(errors="replace") if redux_out.is_file() else "", "--log")
            return log_text

        try:
            r = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=redux_out)
        except smoke.Terminated:
            try:
                publish()
            except SetupError as e:
                print(f"redux_kernel: not published: {e}", file=sys.stderr)
            raise
        text = result.read_text() if result.is_file() else ""
        log_text = publish()
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res = smoke.parse_result(text)
    if r.exception:
        return False, f"Redux reported a CPU exception: {r.exception.strip()}", log_text, syms, r.bios
    if r.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", log_text, syms, r.bios
    if res["kind"] != "PASS" or r.returncode != 0:
        return False, f"the boot smoke did not pass: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, syms, r.bios
    return True, f"smoke PASS ({text.strip()}) [{r.seconds:.0f} s] ({smoke.bios_text(r.bios)})", log_text, syms, r.bios


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--frames", type=int, default=450, help="frames the first stage runs after it is reached (default 450)")
    ap.add_argument("--timeout", type=float, default=300.0, help="wall-clock seconds for the whole run")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="log and JSON (default build/pc/kernel; must be under build/)")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--grace", type=float, default=5.0)
    ap.add_argument("--poison-geom", action="store_true",
                    help="the one active step: write garbage into InitGeom's seven registers at its entry (a cold start of the "
                         "library's set-up; the log's header says poison=1)")
    args = ap.parse_args(argv)
    try:
        with smoke.terminate_guard() as guard:
            ok, msg, text, syms, bios = run(args.cue, args.elf, args.frames, args.timeout, args.out, args.redux, args.log, args.grace,
                                      args.poison_geom)
            guard.check()
        print(f"== kernel: {msg}")
        print(f"watched: {len(syms['watched'])} function(s) ({sum(1 for w in syms['watched'].values() if w['shape'])} BIOS call shapes), "
              f"{len(syms['Sites'])} return site(s)" + "".join(f"\nnote: {n}" for n in syms["notes"]))
        raw = Path(args.out) / "kernel.log"
        try:
            log = parse_log(text)
        except ValueError as e:
            print(f"redux_kernel: malformed probe log: {e} (raw log: {raw})", file=sys.stderr)
            return 1
        hle = hle_initgeom(LIBGTE.read_text())
        elf = Path(args.elf)
        ctors = ctors_evidence(elf, elf.with_suffix(".map"))
        try:
            print(describe(log, hle, ctors))
        except (StopIteration, KeyError) as e:       # a log too incomplete to describe is reported by validate_log below
            print(f"redux_kernel: incomplete log, no table ({e!r})")
        if not ok:
            print(f"redux_kernel: FAILED: {msg}", file=sys.stderr)
            return 1
        problems = validate_log(log)
        if problems:
            for pr in problems:
                print(f"redux_kernel: FAILED: probe log: {pr} (raw log: {raw})", file=sys.stderr)
            return 1
        write_output(Path(args.out) / "kernel.json",
                     json.dumps(to_json(log, hle, ctors, syms["watched"], syms["notes"], bios), indent=1, sort_keys=True) + "\n",
                     "the JSON file")
        print(f"redux_kernel: {len(log['calls'])} calls; {Path(args.out) / 'kernel.json'}")
        return 0
    except SetupError as e:
        print(f"redux_kernel: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_kernel: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_kernel: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
