#!/usr/bin/env python3
"""Measure the sound-library calls the game makes in PCSX-Redux (docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"; M7 task 6).

    .venv/bin/python tools/pc/redux_libsnd.py [--cue build/us/MML.cue] [--elf build/us/main.elf] [--frames 450]
                                              [--timeout 300] [--out build/pc/libsnd] [--redux PATH] [--log FILE]
                                              [--press MOMENT BUTTON[+BUTTON...][,HOLD] ... | --press-file FILE ...  --until-pass P]
                                              [--save-state FRAME FILE]

Runs the boot smoke (redux/boot_smoke.lua: title -> New Game menu -> first stage -> --frames live frames, headless, interpreter)
with redux/libsnd_probe.lua loaded through MML_SMOKE_PROBE. The probe is passive. It puts an Exec breakpoint on each of the 36
libsnd/libspu functions the game calls without an HLE (WATCHED below) and one on the return address of every `jal` to them in
main.elf (jal + 8), and logs every call (a0..a3, the caller, whether the caller is game code or library code, the virtual frame:
vsyncs since the probe started) and its return value v0. A Write breakpoint on the SPU's registers (0x1F801C00..0x1F801DFF) keeps a
shadow of the halfwords the program wrote, so every key-on and key-off write is logged with its frame, its voice mask and the
innermost pending watched call, and every voice keyed on with the attributes its registers held then (volume, pitch, sample start
and repeat address, ADSR); the end lists the writes per register (game code only) and counts the stores made by code in BIOS ROM,
which the probe never reads or decodes (docs/legal.md). Probe format 2 (`libsnd 2`); a format-1 log
still parses. The EOS changes are derived from the SsIsEos calls and their returns (the first value and every change per access
number and sequence). At every SsVabOpenHeadSticky it reads the VAB head's header fields as numbers (file size, programs, tones,
VAGs, the sum of the VAG size table), counts the bytes the call changed in the head in place (offset ranges only) and puts a Read
breakpoint on the head, so every later load from it is counted per offset with the pc's side (game code or library code). Facts
only: addresses, arguments, return values, sizes, counts and offsets, never memory contents.

This tool prints, per smoke state, the calls per function and the distinct return values; the SsSetReservedVoice sequence; per VAB
the header numbers, the in-place change and the number of SsVabTransBodyPartly calls until it returned the id (against the two
counts the header implies); the head reads per phase (offset runs and counts). The raw log goes to --out/libsnd.log; --out/libsnd.json
holds every call in order and the analysis (tools/pc/libsnd_check.py reads it: the contract check of src/pc/psyq/libsnd.c).

With --press the boot smoke runs without its own pad taps (MML_SMOKE_NO_INPUT=1) and redux/frame_probe.lua, loaded by the libsnd
probe, presses the pad at game events exactly as `pc_game --press` does (`pass:P` / `cd:N+K`, docs/pc-port/clock-and-pad.md "Scripted input"), so
the calls of a path the smoke's own taps do not take can be measured (the sequence calls of the first stage's sound commands): the run
ends at --until-pass (required with --press) instead of after --frames live frames, and no LIVE frame is demanded. --press-file FILE
reads the presses from a press script (tools/pc/pressscript.py; the file `pc_game --press-file` reads, e.g. config/pc_r5_bgm.press, D9 R5);
its presses follow the --press ones, file by file. A scripted run also keeps the frame probe's log (its `press K ... down|up pass=..
cd=.. since=.. frame=..` events: where each press went down on Redux's clock; tools/pc/libsnd_live.py --bgm reads them) as one
recording with the JSON: only a validated run writes --out/frame.log, and then the JSON last, which carries `frame_log` (the sha256 of
that file and its press events), so a frame.log beside a JSON of another run is detected; a failed run leaves both as they were and
writes its frame-probe log as --out/frame-failed.log (the diagnostic).

The disc image is the one `make disc` builds, the ELF its main. A run only counts if the smoke itself passes (the log of a failed run
is kept). Everything the tool writes stays under build/ (an outside --out is a setup error); Redux runs under `nice -n 10` in a
process group of its own with a wall-clock timeout. --log and the final log and JSON must resolve under build/ and not be
symlinks, checked before anything starts. Redux's stdout is captured in the private scratch directory and written to --log (and
the final log and JSON) afterwards through redux_libcd.write_output_file, which opens without following a link and checks the open
descriptor before it truncates: a link substituted during the run is a setup error and its target stays unchanged.

--save-state FRAME FILE saves the whole emulator at the vsync opening FRAME (positive decimal) for R4's plain playback.
FILE stays under build/, distinct from inputs and recording outputs; a missed frame is a failed run, not an old state's success.

--s20-reference enables the continuous CPU-clocked tap with patch 0007 on the scripted R4a route. Set MML_REDUX_SPU_WAV
to the absolute WAV path under build/. Add --stock-redux for a comparison capture with patch 0007 disabled. The selected
flag state is printed and recorded in libsnd.json with the published WAV's checkout-relative path and SHA-256.
Use --bios FILE to select the SCPH-7001 BIOS for the reference run.

Exit status: 0 the run completed, 1 the smoke failed or the probe's log is malformed, incomplete or reports an error, 2 setup error
(no Redux, disc image or ELF, a function missing from the ELF, an --out, --log or output outside build/ or a symlink), 128+n a
terminating signal n.
"""
import argparse
import collections
import hashlib
import json
import os
import re
import shutil
import stat
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import redux_fncov  # noqa: E402
import buildpath  # noqa: E402
import redux_frame  # noqa: E402
import pressscript  # noqa: E402
import redux_libcd  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "libsnd_probe.lua"
FRAME_PROBE = ROOT / "redux" / "frame_probe.lua"
TERMINAL_READBACK = "MML_REDUX_SPU_TERMINAL_READBACK"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "libsnd"
SCRATCH_PARENT = BUILD / "pc" / "libsnd-work"
SCHEMA = 2

# The 24 library calls without an HLE in the boot, title and stage rungs (`closure.py --report --names`, the M7 study C.4), the
# 10 more the user path reached later (`closure.py`'s `stubs_lib`: the sequence player and the sound set-up calls) and the SEQ
# twin of the SEP pair (m7-mainbig4, src/pc/runtime/snd.h): 36, the list of PC_SND_FUNCTIONS.
WATCHED = (
    "SsInit", "SsSetTableSize", "SsSetTickMode", "SsSetSerialAttr", "SsSetSerialVol", "SpuSetEnv", "SsStart", "SsSetMVol",
    "SsSetStereo", "SsSetReservedVoice", "SsUtSetReverbType", "SsUtReverbOn", "SpuSetKey", "SsUtKeyOffV", "func_80070974",
    "SsVabOpenHeadSticky", "SsVabTransBodyPartly", "SsVabTransCompleted", "SpuGetKeyStatus", "SpuSetKeyOnWithAttr",
    "SsUtGetVagAddr", "SsVabClose", "SsSetRVol", "SsUtSetReverbDepth",
    # the sequence calls of Sound_command_start_sep / Sound_command_start_sequence / Sound_stop_used_slots (task m7-sndsep) and the sound-set-up calls Sound_mixer_step and
    # Sound_seq_slot_is_playing make that the first probe did not watch
    "SsSepOpen", "SsSepPlay", "SsSepClose", "SsSeqClose", "func_80070114", "_SsSndPlay_8007013c",
    "SsIsEos", "SsSetMono", "func_80070634", "func_80070694",
    "SsSeqOpen", "SsSeqPlay",
)
EOS_FN = "SsIsEos"
TICK_FN = "SsSeqCalledTbyT"     # the library's sequencer tick (its VSync callback's call): a `tick` line per entry (D9 R1)
# Opt-in D9 measurements and R4 state capture: run() sets these only from its arguments.
MEASURE_ENV = ("MML_LIBSND_READS", "MML_LIBSND_SNAPS", "MML_LIBSND_SNAP_RAM", "MML_LIBSND_SNAP_DIR",
               "MML_LIBSND_SAVE_FRAME", "MML_LIBSND_SAVE_FILE")
SPU_RAM = 0x80000
# the opt-in fixture mode's variables (redux/libsnd_fixture.lua; tools/pc/redux_libsnd_fixtures.py sets them through run()'s extra_env)
FIXTURE_ENV = ("MML_LIBSND_FIXTURE", "MML_LIBSND_FIXTURE_PLAN", "MML_LIBSND_FIXTURE_LOG")
# what extra_env may set: the fixture variables and the smoke's menu dwell (the fixtures run while the New Game menu is held)
FIXTURE_EXTRA = FIXTURE_ENV + ("MML_SMOKE_MENU_DWELL",)
VERSIONS = (1, 2)           # the probe formats parse_log reads
R1_LINES = ("tick", "reg", "spuread", "snap", "snapv", "snapram")     # format-2 lines added for the D9 recordings R1/R3
VAB_OPEN, VAB_TRANS, VAB_CLOSE = "SsVabOpenHeadSticky", "SsVabTransBodyPartly", "SsVabClose"
RESERVED = "SsSetReservedVoice"
MORE = 0xFFFFFFFE           # SsVabTransBodyPartly's "more is expected": -2
CHUNK = 0x800               # the size the game passes per SsVabTransBodyPartly call
STATE_ORDER = ("LOGO", "TITLE", "MENU", "DWELL", "STAGE", "LIVE")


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


def probe_symbols(funcs, tiers, calls, symbols):
    """The chunk the probe loads, as a dict: Funcs {name: addr}, Sites [(return address, name)], Lib [(lo, hi)] (main's functions
    that are in no C unit: the Psy-Q library), Tick (the sequencer tick, TICK_FN), Game_stage, Main_gp, Vab_open, Vab_close.
    `funcs`: elf_functions' result, `tiers`:
    the game functions' names, `calls`: objdump_calls' result, `symbols`: smoke.elf_symbols' result. A watched function or a
    symbol missing from the ELF is a SetupError."""
    by_name = {n: (a, s) for n, a, s in funcs}
    missing = [n for n in WATCHED + (TICK_FN,) if n not in by_name]
    data = {n: a for n, a, _, _ in symbols}
    for need in ("Game_stage", "_gp"):
        if need not in data:
            missing.append(need)
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    fn_addr = {n: by_name[n][0] for n in WATCHED}
    rev = {a: n for n, a in fn_addr.items()}
    sites = sorted({(src + 8, rev[t]) for src, t in calls if t in rev})
    lib = merge_ranges((a, a + s) for n, a, s in funcs if n not in tiers and s)
    return {"Funcs": fn_addr, "Sites": sites, "Lib": lib, "Game_stage": data["Game_stage"], "Main_gp": data["_gp"],
            "Tick": by_name[TICK_FN][0], "Vab_open": VAB_OPEN, "Vab_close": VAB_CLOSE}


def lua_text(syms):
    """The text of the chunk MML_LIBSND_SYMS names."""
    lines = ["-- generated by tools/pc/redux_libsnd.py from the build's ELF; do not edit", "return {",
             f"    Game_stage = 0x{syms['Game_stage']:08X},", f"    Main_gp = 0x{syms['Main_gp']:08X},",
             f"    Tick = 0x{syms['Tick']:08X},",
             f"    Vab_open = \"{syms['Vab_open']}\",", f"    Vab_close = \"{syms['Vab_close']}\",", "    Funcs = {"]
    lines += [f"        {n} = 0x{a:08X}," for n, a in sorted(syms["Funcs"].items())]
    lines += ["    },", "    Sites = {"]
    lines += [f"        {{ addr = 0x{a:08X}, fn = \"{n}\" }}," for a, n in syms["Sites"]]
    lines += ["    },", "    Lib = {"]
    lines += [f"        {{ 0x{lo:08X}, 0x{hi:08X} }}," for lo, hi in syms["Lib"]]
    lines += ["    },", "}"]
    return "\n".join(lines) + "\n"


# --- the log ---------------------------------------------------------------------------------------------------------------

HEX = r"0x[0-9a-f]{8}"
SNAP_KEYS = ("endx", "ctrl", "stat", "vlout", "vrout", "eon", "mbase")
VOICE_REGS = ("vl", "vr", "pitch", "addr", "adsr1", "adsr2", "repeat")
PHASE = r"(?P<phase>[A-Z]+/win=0x[0-9a-f]+/gs=-?\d+)"
LINE_RES = {
    "libsnd": re.compile(r"libsnd (?P<version>\d+)$"),
    "call": re.compile(rf"call (?P<seq>\d+) {PHASE} (?P<fn>\w+) a0=(?P<a0>{HEX}) a1=(?P<a1>{HEX}) a2=(?P<a2>{HEX}) a3=(?P<a3>{HEX}) "
                       rf"ra=(?P<ra>{HEX}) from=(?P<from>game|lib)(?: frame=(?P<frame>\d+))?$"),
    "ret": re.compile(rf"ret (?P<seq>\d+) v0=(?P<v0>{HEX})$"),
    "vab": re.compile(rf"vab (?P<seq>\d+) id=(?P<id>\d+) head=(?P<head>{HEX}) form=(?P<form>[01]) ver=(?P<ver>\d+) "
                      rf"fsize=(?P<fsize>\d+) ps=(?P<ps>\d+) ts=(?P<ts>\d+) vs=(?P<vs>\d+) vagtab=(?P<vagtab>0x[0-9a-f]+) "
                      rf"vagsum8=(?P<vagsum8>\d+) vagn=(?P<vagn>\d+) hsize=(?P<hsize>\d+) changed=(?P<changed>\d+) "
                      rf"ranges=(?P<ranges>-|0x[0-9a-f]+-0x[0-9a-f]+(?:,0x[0-9a-f]+-0x[0-9a-f]+)*)$"),
    "headread": re.compile(rf"headread {PHASE} id=(?P<id>\d+) from=(?P<from>game|lib) off=(?P<off>0x[0-9a-f]+) w=(?P<w>\d+) "
                           rf"n=(?P<n>\d+)$"),
    "phase": re.compile(rf"phase {PHASE} frames=(?P<frames>\d+)$"),
    "key": re.compile(rf"key (?P<frame>\d+) (?P<on>on|off) (?P<mask>0x[0-9a-f]{{6}}) in=(?P<inn>\d+|-) pc=(?P<pc>{HEX})$"),
    "voice": re.compile(r"voice (?P<frame>\d+) (?P<v>\d+) " + " ".join(
        rf"{k}=(?P<{k}>0x[0-9a-f]+|\?)" for k in VOICE_REGS) + "$"),
    "spu": re.compile(rf"spu (?P<reg>{HEX}) (?P<n>\d+)$"),
    "tick": re.compile(r"tick (?P<frame>\d+) (?P<n>\d+) after=(?P<after>\d+)$"),
    "reg": re.compile(rf"reg (?P<frame>\d+) (?P<reg>{HEX}) (?P<old>0x[0-9a-f]{{4}}|\?) (?P<new>0x[0-9a-f]{{4}}) in=(?P<inn>\d+|-) "
                      rf"gp=(?P<gp>main|other) pc=(?P<pc>{HEX})$"),
    "spuread": re.compile(rf"spuread (?P<frame>\d+) (?P<addr>{HEX}) w=(?P<w>[124]) v=(?P<v>0x[0-9a-f]+|\?) in=(?P<inn>\d+|-) "
                          rf"tick=(?P<tick>\d+) pc=(?P<pc>{HEX})$"),
    "snap": re.compile(r"snap (?P<frame>\d+) " + " ".join(rf"{k}=(?P<{k}>0x[0-9a-f]+)" for k in SNAP_KEYS) + "$"),
    "snapv": re.compile(r"snapv (?P<frame>\d+) (?P<v>\d+) state=(?P<state>\d) env=(?P<env>0x[0-9a-f]+) on=(?P<on>[01]) "
                        r"stop=(?P<stop>[01]) rvb=(?P<rvb>[01]) cur=(?P<cur>-?\d+) loop=(?P<loop>-?\d+)$"),
    "snapram": re.compile(r"snapram (?P<frame>\d+) (?P<lo>0x[0-9a-f]+)-(?P<hi>0x[0-9a-f]+) file=(?P<file>spuram-\d+\.bin)$"),
    "bios_writes": re.compile(r"bios_writes (?P<n>\d+)$"),
    "error": re.compile(r"error (?P<k>\d+) (?P<text>.+)$"),
    "end": re.compile(r"end errors=(?P<errors>\d+) calls=(?P<calls>\d+) rets=(?P<rets>\d+)$"),
}


def parse_log(text):
    """The probe's log -> {'version', 'calls': [dict], 'vabs': [dict], 'reads': [dict], 'frames': {phase: n}, 'keys': [dict],
    'voices': [dict], 'spu_writes': {register: n}, 'bios_writes': n or None (format 2: SPU stores from BIOS ROM code, counted, not
    decoded), 'errors': [text], 'end': dict or None, 'after_end': bool}. A call dict has seq,
    phase, state, fn, args [a0..a3], ra, from, frame (None in a format-1 log) and v0 (None until its `ret` line). A key dict has
    frame, on (bool), mask, inner (the seq of the innermost pending call, or None) and pc; a voice dict frame, voice and the seven
    registers (None: never written). A line that is not in the format, a `ret` for a call that was not logged or twice, a `vab` for
    a call that is not a SsVabOpenHeadSticky, a `voice` line that follows no key-on of its voice in the same frame, a register
    listed twice, a second `bios_writes` line, a format-2 line in a format-1 log and a format-2 call without its frame are a ValueError naming it."""
    out = {"version": None, "calls": [], "vabs": [], "reads": [], "frames": {}, "keys": [], "voices": [], "spu_writes": {},
           "bios_writes": None, "errors": [], "end": None, "after_end": False, "ticks": [], "regs": [], "spu_reads": [], "snaps": {}}
    by_seq = {}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        m = LINE_RES.get(line.split(None, 1)[0], None)
        m = m.match(line) if m else None
        if not m:
            raise ValueError(f"line {n}: not a libsnd line: {line!r}")
        d = m.groupdict()
        word = line.split(None, 1)[0]
        if out["end"] is not None:
            out["after_end"] = True
        if word in ("key", "voice", "spu", "bios_writes") + R1_LINES and out["version"] == 1:
            raise ValueError(f"line {n}: a format-2 `{word}` line in a `libsnd 1` log")
        if word == "libsnd":
            out["version"] = int(d["version"])
        elif word == "call":
            seq = int(d["seq"])
            if seq in by_seq:
                raise ValueError(f"line {n}: call {seq} logged twice")
            frame = None if d["frame"] is None else int(d["frame"])
            if (frame is None) != (out["version"] == 1):
                raise ValueError(f"line {n}: call {seq} " + ("without its frame in a format-2 log" if frame is None
                                                             else "with a frame in a format-1 log"))
            c = {"seq": seq, "phase": d["phase"], "state": d["phase"].split("/")[0], "fn": d["fn"],
                 "args": [int(d[k], 16) for k in ("a0", "a1", "a2", "a3")], "ra": int(d["ra"], 16), "from": d["from"],
                 "frame": frame, "v0": None}
            by_seq[seq] = c
            out["calls"].append(c)
        elif word == "ret":
            c = by_seq.get(int(d["seq"]))
            if c is None:
                raise ValueError(f"line {n}: ret for call {d['seq']}, which was not logged")
            if c["v0"] is not None:
                raise ValueError(f"line {n}: call {d['seq']} returned twice")
            c["v0"] = int(d["v0"], 16)
        elif word == "vab":
            c = by_seq.get(int(d["seq"]))
            if c is None or c["fn"] != VAB_OPEN:
                raise ValueError(f"line {n}: vab line for call {d['seq']}, which is not a {VAB_OPEN} call")
            ranges = [] if d["ranges"] == "-" else [tuple(int(x, 16) for x in r.split("-")) for r in d["ranges"].split(",")]
            out["vabs"].append({"seq": c["seq"], "id": int(d["id"]), "head": int(d["head"], 16), "form_ok": d["form"] == "1",
                                "ver": int(d["ver"]), "fsize": int(d["fsize"]), "ps": int(d["ps"]), "ts": int(d["ts"]),
                                "vs": int(d["vs"]), "vagtab": int(d["vagtab"], 16), "vagsum8": int(d["vagsum8"]),
                                "vagn": int(d["vagn"]), "hsize": int(d["hsize"]), "changed": int(d["changed"]),
                                "ranges": ranges})
        elif word == "headread":
            out["reads"].append({"phase": d["phase"], "id": int(d["id"]), "from": d["from"], "off": int(d["off"], 16),
                                 "w": int(d["w"]), "n": int(d["n"])})
        elif word == "phase":
            out["frames"][d["phase"]] = int(d["frames"])
        elif word == "key":
            out["keys"].append({"frame": int(d["frame"]), "on": d["on"] == "on", "mask": int(d["mask"], 16),
                                "inner": None if d["inn"] == "-" else int(d["inn"]), "pc": int(d["pc"], 16)})
        elif word == "voice":
            k, v = out["keys"][-1] if out["keys"] else None, int(d["v"])
            if k is None or not k["on"] or k["frame"] != int(d["frame"]) or v > 23 or not k["mask"] >> v & 1:
                raise ValueError(f"line {n}: voice {v} line follows no key-on of it in frame {d['frame']}")
            out["voices"].append({"frame": int(d["frame"]), "voice": v, "key": len(out["keys"]) - 1,
                                  **{r: None if d[r] == "?" else int(d[r], 16) for r in VOICE_REGS}})
        elif word == "spu":
            reg = int(d["reg"], 16)
            if reg in out["spu_writes"]:
                raise ValueError(f"line {n}: SPU register {reg:#010x} listed twice")
            out["spu_writes"][reg] = int(d["n"])
        elif word == "tick":
            t = {"frame": int(d["frame"]), "n": int(d["n"]), "after": int(d["after"])}
            if t["n"] != len(out["ticks"]) + 1:
                raise ValueError(f"line {n}: tick {t['n']} after {len(out['ticks'])} tick line(s)")
            out["ticks"].append(t)
        elif word == "reg":
            out["regs"].append({"frame": int(d["frame"]), "reg": int(d["reg"], 16), "old": None if d["old"] == "?" else int(d["old"], 16),
                                "new": int(d["new"], 16), "inner": None if d["inn"] == "-" else int(d["inn"]), "gp": d["gp"],
                                "pc": int(d["pc"], 16)})
        elif word == "spuread":
            out["spu_reads"].append({"frame": int(d["frame"]), "addr": int(d["addr"], 16), "w": int(d["w"]),
                                     "v": None if d["v"] == "?" else int(d["v"], 16),
                                     "inner": None if d["inn"] == "-" else int(d["inn"]), "tick": int(d["tick"]), "pc": int(d["pc"], 16)})
        elif word in ("snap", "snapv", "snapram"):
            f = int(d["frame"])
            if word == "snap":
                if f in out["snaps"]:
                    raise ValueError(f"line {n}: frame {f} snapped twice")
                out["snaps"][f] = {**{k: int(d[k], 16) for k in SNAP_KEYS}, "voices": [], "ram": None}
                continue
            snap = out["snaps"].get(f)
            if snap is None:
                raise ValueError(f"line {n}: a `{word}` line for frame {f}, which has no `snap` line")
            if word == "snapv":
                if int(d["v"]) != len(snap["voices"]):
                    raise ValueError(f"line {n}: voice {d['v']} of frame {f} out of order")
                snap["voices"].append({"state": int(d["state"]), "env": int(d["env"], 16), "on": d["on"] == "1",
                                       "stop": d["stop"] == "1", "rvb": d["rvb"] == "1", "cur": int(d["cur"]), "loop": int(d["loop"])})
            else:
                snap["ram"] = {"lo": int(d["lo"], 16), "hi": int(d["hi"], 16), "file": d["file"]}
        elif word == "bios_writes":
            if out["bios_writes"] is not None:
                raise ValueError(f"line {n}: a second `bios_writes` line")
            out["bios_writes"] = int(d["n"])
        elif word == "error":
            out["errors"].append(d["text"])
        elif word == "end":
            out["end"] = {"errors": int(d["errors"]), "calls": int(d["calls"]), "rets": int(d["rets"])}
    if out["version"] not in VERSIONS:
        raise ValueError("no `libsnd 1` or `libsnd 2` header line (an empty or foreign log)")
    return out


def validate_log(log, need_live=True):
    """[problem, ...]: why a parsed log cannot be a finished, clean measurement (empty = fine). `need_live`: the smoke's first stage
    must have been observed (not demanded of a scripted-input run, which ends at a game pass)."""
    out = []
    end = log["end"]
    if end is None:
        out.append("no `end` line: the probe's final dump was never written (cut-off run, or the log could not be written)")
    elif log["after_end"]:
        out.append("lines after the `end` line")
    if log["errors"] or (end and end["errors"]):
        n = end["errors"] if end else len(log["errors"])
        out.append(f"the probe recorded {n} error(s): " + "; ".join(log["errors"] or ["(texts missing)"]))
    if end is not None:
        rets = sum(1 for c in log["calls"] if c["v0"] is not None)
        if end["calls"] != len(log["calls"]) or end["rets"] != rets:
            out.append(f"the `end` line counts {end['calls']} call(s) and {end['rets']} return(s), the log holds "
                       f"{len(log['calls'])} and {rets}")
    live = sum(n for ph, n in log["frames"].items() if ph.startswith("LIVE/"))
    if live == 0 and need_live:
        out.append("no LIVE frame: the smoke's first stage was never observed")
    if not log["calls"]:
        out.append("no call was logged (no game code called a watched function while gp was ROCK_NEO's)")
    unwatched = sorted({c["fn"] for c in log["calls"]} - set(WATCHED))
    if unwatched:
        out.append("call(s) of a function that is not watched: " + ", ".join(unwatched))
    unreturned = [c for c in log["calls"] if c["v0"] is None]
    if unreturned:
        # every call must show its return: the contract check compares returns, so a call without one is evidence the probe
        # lost (a return site not watched, a pending entry dropped), never a call that "need not return"
        out.append(f"{len(unreturned)} call(s) without a recorded return: " + ", ".join(
            f"#{c['seq']} {c['fn']}" for c in unreturned[:5]) + (", ..." if len(unreturned) > 5 else ""))
    if log["version"] == 2 and end is not None and log.get("bios_writes") is None:
        out.append("no `bios_writes` line in a format-2 log (the probe's final dump is incomplete)")
    if log["version"] == 2 and log["calls"] and not log["spu_writes"]:
        out.append("no SPU register write was seen (the probe's Write breakpoint on 0x1F801C00..0x1F801DFF never fired)")
    out += ticks_problems(log)
    opened = {v["seq"] for v in log["vabs"]}
    lost = [c["seq"] for c in log["calls"] if c["fn"] == VAB_OPEN and c["seq"] not in opened]
    if lost:
        out.append(f"{VAB_OPEN} call(s) without a `vab` line (no return seen): " + ", ".join(map(str, lost[:5])))
    return out


# --- the analysis ----------------------------------------------------------------------------------------------------------

def s32(v):
    return v - (1 << 32) if v & 0x80000000 else v


def state_order(state):
    return STATE_ORDER.index(state) if state in STATE_ORDER else len(STATE_ORDER)


def counts(log):
    """{state: {fn: {'n': calls, 'game': from game code, 'rets': {v0 (signed): n}, 'unreturned': n}}}."""
    out = collections.OrderedDict()
    for c in log["calls"]:
        per = out.setdefault(c["state"], {}).setdefault(c["fn"], {"n": 0, "game": 0, "rets": collections.Counter(), "unreturned": 0})
        per["n"] += 1
        per["game"] += c["from"] == "game"
        if c["v0"] is None:
            per["unreturned"] += 1
        else:
            per["rets"][s32(c["v0"])] += 1
    return out


def transfers(log):
    """[{'id', 'open_seq', 'calls': SsVabTransBodyPartly calls until the first that did not return -2 (None: none did),
    'final': that return (signed) or None, 'sizes': the distinct a2 (size) arguments, 'buffers': the first buffer address}] per
    SsVabOpenHeadSticky, in order. A transfer of an id belongs to the latest open of that id before it; one that never finished
    has calls = how many were made."""
    opens = []
    cur = {}
    for c in log["calls"]:
        if c["fn"] == VAB_OPEN:
            t = {"id": c["args"][1] & 0xFFFF, "open_seq": c["seq"], "calls": 0, "final": None,
                 "sizes": [], "first_buffer": None, "done": False}
            opens.append(t)
            cur[t["id"]] = t
        elif c["fn"] == VAB_TRANS:
            t = cur.get(c["args"][2] & 0xFFFF)
            if t is None or t["done"]:
                continue
            t["calls"] += 1
            if t["first_buffer"] is None:
                t["first_buffer"] = c["args"][0]
            if c["args"][1] not in t["sizes"]:
                t["sizes"].append(c["args"][1])
            if c["v0"] is not None and c["v0"] != MORE:
                t["final"] = s32(c["v0"])
                t["done"] = True
    return opens


def implied_counts(vab):
    """The two body sizes a header implies, as the number of 0x800-byte calls: from the file size minus the head, and from the sum
    of the VAG size table."""
    def ceil_div(a, b):
        return -(-a // b)
    return {"fsize_minus_head": ceil_div(max(vab["fsize"] - vab["hsize"], 0), CHUNK), "vag_sum": ceil_div(vab["vagsum8"], CHUNK)}


def head_read_runs(reads):
    """{(phase, id, from): {'distinct': offsets, 'total': reads, 'runs': [(lo, hi, reads)]}}: the offsets read (each load's bytes
    off .. off + w - 1) joined into runs of touching ranges."""
    groups = collections.defaultdict(list)
    for r in reads:
        groups[(r["phase"], r["id"], r["from"])].append(r)
    out = {}
    for key, rs in groups.items():
        rs = sorted(rs, key=lambda r: r["off"])
        runs = []
        for r in rs:
            lo, hi = r["off"], r["off"] + r["w"]
            if runs and lo <= runs[-1][1]:
                runs[-1] = [runs[-1][0], max(runs[-1][1], hi), runs[-1][2] + r["n"]]
            else:
                runs.append([lo, hi, r["n"]])
        out[key] = {"distinct": len({(r["off"], r["w"]) for r in rs}), "total": sum(r["n"] for r in rs),
                    "runs": [(lo, hi - 1, n) for lo, hi, n in runs]}
    return out


def eos_changes(log):
    """[{'frame', 'seq', 'access', 'sequence', 'value'}]: per (access number, sequence) the first SsIsEos return and every one
    that differs from the one before (value signed, 16 bits), in call order. Calls without a return are skipped."""
    last = {}
    out = []
    for c in log["calls"]:
        if c["fn"] != EOS_FN or c["v0"] is None:
            continue
        key = (c["args"][0] & 0xFFFF, c["args"][1] & 0xFFFF)
        v = c["v0"] & 0xFFFF
        v = v - 0x10000 if v & 0x8000 else v
        if last.get(key, object()) != v:
            out.append({"frame": c["frame"], "seq": c["seq"], "access": key[0], "sequence": key[1], "value": v})
            last[key] = v
    return out


def key_summary(log):
    """{'on': key-on writes, 'off': key-off writes, 'voices_on': the distinct voices keyed on, 'frames': (first, last) or None}."""
    on = [k for k in log["keys"] if k["on"]]
    voices = set()
    for k in on:
        voices |= {v for v in range(24) if k["mask"] >> v & 1}
    fr = [k["frame"] for k in log["keys"]]
    return {"on": len(on), "off": len(log["keys"]) - len(on), "voices_on": sorted(voices),
            "frames": (min(fr), max(fr)) if fr else None}


def describe(log, frames_note=""):
    lines = []
    c = counts(log)
    states = sorted(c, key=state_order)
    lines.append("calls per smoke state (n = calls, g = from game code, returns: v0 value and how often)")
    for st in states:
        nframes = sum(n for ph, n in log["frames"].items() if ph.split("/")[0] == st)
        lines.append(f"[{st}] {nframes} vsync(s)")
        for fn in WATCHED:
            e = c[st].get(fn)
            if not e:
                continue
            rets = " ".join(f"v0={v} (x{k})" for v, k in sorted(e["rets"].items()))
            tail = f" UNRETURNED {e['unreturned']}" if e["unreturned"] else ""
            lines.append(f"  {fn}: n={e['n']} g={e['game']} ret: {rets or '-'}{tail}")
    lines.append("")
    rv = [x for x in log["calls"] if x["fn"] == RESERVED]
    lines.append(f"{RESERVED}: " + (", ".join(f"({x['args'][0]:#x}) -> {s32(x['v0']) if x['v0'] is not None else '?'} [{x['state']}, {x['from']}]"
                                               for x in rv) or "never called"))
    lines.append("")
    tr = transfers(log)
    by_seq = {v["seq"]: v for v in log["vabs"]}
    for t in tr:
        v = by_seq.get(t["open_seq"])
        ret = next((s32(x["v0"]) for x in log["calls"] if x["seq"] == t["open_seq"] and x["v0"] is not None), None)
        if v is None:
            lines.append(f"VAB id {t['id']}: open call {t['open_seq']} has no header line")
            continue
        imp = implied_counts(v)
        ok = " ".join(f"{k}={n}{'*' if n == t['calls'] else ''}" for k, n in imp.items())
        lines.append(f"VAB id {t['id']} head 0x{v['head']:08x}: open returned {ret}; fsize={v['fsize']} ps={v['ps']} ts={v['ts']} "
                     f"vs={v['vs']} vagtab=0x{v['vagtab']:x} vagsum8={v['vagsum8']} vagn={v['vagn']} hsize={v['hsize']}; "
                     f"{v['changed']} byte(s) of the head changed in place" +
                     (f" ({len(v['ranges'])} range(s), 0x{v['ranges'][0][0]:x}..0x{v['ranges'][-1][1]:x})" if v["ranges"] else ""))
        lines.append(f"    transfer: {t['calls']} SsVabTransBodyPartly call(s) of size(s) "
                     f"{','.join(f'{s:#x}' for s in t['sizes']) or '-'} until it returned "
                     f"{t['final'] if t['final'] is not None else 'nothing but -2 (unfinished)'}; the header implies {ok} (* = equal)")
    lines.append("")
    runs = head_read_runs(log["reads"])
    for key in sorted(runs, key=lambda k: (state_order(k[0].split("/")[0]), k[0], k[1], k[2])):
        phase, vid, side = key
        r = runs[key]
        shown = ", ".join(f"0x{lo:x}-0x{hi:x} x{n}" for lo, hi, n in r["runs"][:10]) + (f", ... ({len(r['runs'])} runs)" if len(r["runs"]) > 10 else "")
        lines.append(f"head reads [{phase}] id {vid} by {side}: {r['distinct']} distinct load(s), {r['total']} read(s): {shown}")
    if not runs:
        lines.append("head reads: none")
    if log["version"] >= 2:
        lines.append("")
        ks = key_summary(log)
        lines.append(f"SPU: {ks['on']} key-on and {ks['off']} key-off write(s)"
                     + (f" in frames {ks['frames'][0]}..{ks['frames'][1]}" if ks["frames"] else "")
                     + f", voices keyed on: {','.join(map(str, ks['voices_on'])) or '-'}; "
                     f"{len(log['spu_writes'])} register(s) written by game code, {sum(log['spu_writes'].values())} write(s)"
                     + (f"; {log['bios_writes']} store(s) by BIOS ROM code (counted, not decoded)"
                        if log.get("bios_writes") is not None else ""))
        for e in eos_changes(log):
            lines.append(f"{EOS_FN}(access {e['access']}, seq {e['sequence']}) = {e['value']} from frame {e['frame']} (call {e['seq']})")
    if log.get("ticks"):
        t = log["ticks"]
        lines.append(f"{TICK_FN}: {len(t)} tick(s), frames {t[0]['frame']}..{t[-1]['frame']}")
    if log.get("regs"):
        lines.append(f"reverb registers: {len(log['regs'])} store line(s) of {len({r['reg'] for r in log['regs']})} register(s)")
    if log.get("spu_reads"):
        r = log["spu_reads"]
        lines.append(f"ENVX/ENDX reads: {len(r)} ({sum(1 for x in r if x['v'] is None)} without a value), frames "
                     f"{r[0]['frame']}..{r[-1]['frame']}")
    if log.get("snaps"):
        f = sorted(log["snaps"])
        lines.append(f"SPU snapshots: {len(f)}, frames {f[0]}..{f[-1]}, {sum(1 for x in f if log['snaps'][x]['ram'])} with SPU RAM")
    return "\n".join(lines)


def ticks_problems(log):
    """[problem, ...] of the D9 R1/R3 lines (empty = fine): ticks never go back in frame, a snapshot has its 24 voices."""
    out = []
    t = log.get("ticks", [])
    back = [b for a, b in zip(t, t[1:]) if b["frame"] < a["frame"]]
    if back:
        out.append(f"tick {back[0]['n']} lies at an earlier frame than the tick before it")
    bad = [f for f, sn in sorted(log.get("snaps", {}).items()) if len(sn["voices"]) != 24]
    if bad:
        out.append("snapshot(s) without their 24 voice lines: frames " + ", ".join(map(str, bad[:5])))
    return out


def to_json(log, redux_note="", bios="?"):
    """The sequence and the analysis as a dict (written to libsnd.json)."""
    tr = transfers(log)
    runs = head_read_runs(log["reads"])
    return {
        "schema": SCHEMA,
        "bios": bios,
        "calls": [{"seq": c["seq"], "phase": c["phase"], "state": c["state"], "fn": c["fn"], "args": c["args"], "ra": c["ra"],
                   "from": c["from"], "frame": c.get("frame"), "v0": c["v0"]} for c in log["calls"]],
        "keys": log.get("keys", []),
        "voices": log.get("voices", []),
        "eos": eos_changes(log),
        "spu_writes": {f"0x{a:08x}": n for a, n in sorted(log.get("spu_writes", {}).items())},
        "bios_writes": log.get("bios_writes"),
        "vabs": log["vabs"],
        "transfers": tr,
        "implied": {str(v["seq"]): implied_counts(v) for v in log["vabs"]},
        "head_reads": [{"phase": k[0], "id": k[1], "from": k[2], "distinct": r["distinct"], "total": r["total"], "runs": r["runs"]}
                       for k, r in sorted(runs.items())],
        "frames": log["frames"],
        "ticks": [[t["frame"], t["after"]] for t in log.get("ticks", [])],
        "regs": log.get("regs", []),
        "spu_reads": log.get("spu_reads", []),
        "snaps": {str(f): sn for f, sn in sorted(log.get("snaps", {}).items())},
    }


# --- running ---------------------------------------------------------------------------------------------------------------

def under_build(path, what):
    """The absolute path of an output, which must lie under build/ **by its own spelling**: no `..` component and no symbolic link
    among the existing components from build/ down (`buildpath.under_build`, shared by every runner; lstat before anything is
    resolved). Missing components are fine. Returns the lexical path."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def checked_destination(path, what):
    """The path of a file this tool writes: under build/ by its own spelling (`under_build`), not a directory, not a symlink itself and, when it
    exists, a plain file with exactly one hard link (a second name would let the truncating write reach a file outside build/).
    Checked before Redux starts or any file is opened; the writes themselves go through redux_libcd.write_output_file, which
    checks the open descriptor again."""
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
    """Replace `path` with `text` through redux_libcd.write_output_file (no symlink followed, a plain file with one link checked on
    the open descriptor before the truncation)."""
    try:
        redux_libcd.write_output_file(path, text, what)
    except redux_libcd.SetupError as e:
        raise SetupError(str(e)) from e


def universe(elf):
    """(funcs, tiers, calls, symbols) read from the ELF and the C sources, for probe_symbols."""
    funcs = redux_fncov.elf_functions(elf)
    tiers = set(redux_fncov.source_tiers("main"))
    try:
        calls = redux_fncov.objdump_calls(elf)
    except redux_fncov.SetupError as e:
        raise SetupError(str(e)) from e
    return funcs, tiers, calls, smoke.elf_symbols(elf)


def redux_command(redux, cue, script, memcards):
    return smoke.redux_command(redux, cue, script, memcards)


def frame_problems(text, presses, until_pass):
    """[problem, ...] for the chained frame probe's log of a scripted run (empty = a clean run of the requested input to the requested
    endpoint): the log must exist and parse, hold the one endpoint moment `pass:<until_pass>` (taken at that very pass) and every press
    at its own moment, in time, with no probe error (`redux_frame.validate_log`: the same judgement `make pc-frame`'s reference run gets)."""
    if not text.strip():
        return ["no frame-probe log (MML_FRAME_LOG): the input path of the run is unproven"]
    try:
        flog = redux_frame.parse_log(text)
    except ValueError as e:
        return [f"malformed frame-probe log: {e}"]
    out = redux_frame.validate_log(flog, [{"name": "end of run", "spec": f"pass:{until_pass}"}], presses, require_all_presses=True)
    out += [f"the endpoint moment was taken at pass {m['pass']}, not at pass {until_pass}" for m in flog["moments"] if m["pass"] != until_pass]
    return out


def parse_frames(spec, what):
    """A frame list "A,B-C" (decimal vsync numbers) checked and normalized, or None for None; a bad one is a SetupError."""
    if spec is None:
        return None
    parts = []
    for part in spec.split(","):
        m = re.fullmatch(r"(\d+)(?:-(\d+))?", part)
        if not m or (m.group(2) and int(m.group(2)) < int(m.group(1))) or (m.group(2) and int(m.group(2)) - int(m.group(1)) > 100000):
            raise SetupError(f"{what} {spec}: not a frame list A,B-C")
        parts.append(part)
    return ",".join(parts)


def parse_span(spec):
    """--snap-ram 0xLO-0xHI: an SPU RAM byte span (hi exclusive, at most 512 KiB), as (lo, hi)."""
    m = re.fullmatch(r"0x([0-9a-fA-F]+)-0x([0-9a-fA-F]+)", spec or "")
    lo, hi = (int(m.group(1), 16), int(m.group(2), 16)) if m else (0, 0)
    if not m or not lo < hi <= SPU_RAM:
        raise SetupError(f"--snap-ram {spec}: not 0xLO-0xHI with LO < HI <= 0x{SPU_RAM:x}")
    return lo, hi


def publish_bytes(path, data, what):
    """Write a snapshot's bytes to a checked destination under build/ (no link followed: O_NOFOLLOW, one hard link checked)."""
    p = checked_destination(path, what)
    fd = os.open(p, os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW | os.O_NONBLOCK, 0o644)
    with os.fdopen(fd, "wb") as f:
        info = os.fstat(f.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
            raise SetupError(f"{what} {p} must be a plain file with one hard link")
        f.truncate(0)
        f.write(data)


def run(cue, elf, frames, timeout, out, redux, log=None, grace=5.0, presses=(), until_pass=None, exe=None, extra_env=None,
        reads=None, snaps=None, snap_ram=None, any_window=False, frame_text_out=None, save_state=None,
        s20_terminal_readback=None, bios_file=None, s20_capture_out=None):
    """Returns (ok, message, log text, the BIOS Redux says it loaded); a scripted run appends the frame probe's log text to
    `frame_text_out` (a list) when given, and run() itself writes no frame log. `presses` (redux_frame.load_presses' dicts) with `until_pass`
    (the game pass at which the run ends) is the scripted-input mode. `extra_env` (only redux_libsnd_fixtures.py passes it) adds the
    opt-in fixture mode's variables (FIXTURE_ENV); without it they are removed, so a plain run is always the passive probe.
    `reads` / `snaps` (frame lists) and `snap_ram` ((lo, hi), with snaps) are the D9 R1/R3 measurements (MEASURE_ENV): the library's
    ENVX/ENDX loads in those frames, and SPU save-state figures with that span of SPU RAM, copied to --out/spuram-<frame>.bin. `any_window` (with
    presses) lets the route leave the first stage (MML_SMOKE_LIVE_ANY_WINDOW: the smoke's LIVE state keeps only its heartbeat).
    `save_state` is (opening vsync frame, destination under build/): the full emulator state for R4 playback.
    `s20_terminal_readback` selects patch 0007 for a continuous S20 capture; None leaves the capture environment alone.
    On a successful S20 capture, `s20_capture_out` receives (private WAV path, destination, provenance).
    The caller then owns cleanup of the private WAV directory."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux).resolve()
    if bios_file is not None:
        bios_file = Path(bios_file).resolve()
        if not bios_file.is_file():
            raise SetupError(f"no BIOS file: {bios_file}")
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf),
                    ("boot script", SCRIPT), ("probe script", PROBE), *((("frame probe script", FRAME_PROBE),) if presses else ())):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    # every path this run writes is judged here, before the first directory is created, file written or subprocess started (the
    # objdump of `universe` included)
    out = under_build(out, "--out")
    final_log = checked_destination(out / "libsnd.log", "the final log")
    checked_destination(out / "libsnd.json", "the JSON file")
    if presses:
        checked_destination(out / "frame.log", "the frame-probe log")
        checked_destination(out / "frame-failed.log", "the failed run's frame-probe log")
    if log:
        log = checked_destination(log, "--log")     # preliminary: the file itself is only opened at the end, by write_output()
    if s20_terminal_readback is not None:
        wav = Path(os.environ.get("MML_REDUX_SPU_WAV", ""))
        if not wav.is_absolute():
            raise SetupError("--s20-reference needs an absolute MML_REDUX_SPU_WAV path")
        wav = checked_destination(wav, "MML_REDUX_SPU_WAV")
        if wav in (cue, elf, redux, bios_file, log, final_log, out / "libsnd.json", out / "frame.log", out / "frame-failed.log"):
            raise SetupError("MML_REDUX_SPU_WAV must differ from capture inputs and logs")
        if (exe and wav == Path(exe).resolve()) or (save_state and wav == Path(save_state[1]).absolute()):
            raise SetupError("MML_REDUX_SPU_WAV must differ from the EXE and save-state paths")
        if snap_ram and wav.parent == out and re.fullmatch(r"spuram-\d+\.bin", wav.name):
            raise SetupError("MML_REDUX_SPU_WAV must differ from the SPU RAM snapshots")
    if save_state:
        save_frame, save_file = save_state
        if save_frame < 1:
            raise SetupError("--save-state FRAME must be positive")
        save_file = checked_destination(save_file, "--save-state FILE")
        destinations = [final_log, out / "libsnd.json", out / "frame.log", out / "frame-failed.log"]
        if save_file in destinations or (log and save_file == log):
            raise SetupError("--save-state FILE must differ from the recording logs and JSON")
        if save_file in (cue, elf, redux) or (exe and save_file == Path(exe).resolve()):
            raise SetupError("--save-state FILE must differ from the disc, ELF, EXE and Redux inputs")
        if snap_ram and save_file.parent == out and re.fullmatch(r"spuram-\d+\.bin", save_file.name):
            raise SetupError("--save-state FILE must differ from the SPU RAM snapshots")
    parent = under_build(SCRATCH_PARENT, "the scratch directory")
    try:
        funcs, tiers, calls, symbols = universe(elf)
    except redux_fncov.SetupError as e:
        raise SetupError(str(e)) from e
    syms = probe_symbols(funcs, tiers, calls, symbols)
    try:
        out.mkdir(parents=True, exist_ok=True)      # before anything inside it (--log may sit directly in --out) is opened
        if log and not log.parent.is_dir():
            raise SetupError(f"--log {log}: the directory {log.parent} does not exist")
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-libsnd-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    wav_work = None
    try:
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        probe_syms_path = work / "libsnd_syms.lua"
        probe_syms_path.write_text(lua_text(syms))
        result, probe_log, redux_out = work / "result.txt", work / "libsnd.log", work / "redux.log"
        frame_log = work / "frame.log"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_LIVE_FRAMES=str(frames),
                   MML_SMOKE_PROBE=str(PROBE), MML_LIBSND_LOG=str(probe_log), MML_LIBSND_SYMS=str(probe_syms_path))
        env.pop("MML_SMOKE_SHOTS", None)
        env.pop("MML_SMOKE_MENU_DWELL", None)
        env.pop("MML_SMOKE_NO_INPUT", None)       # only redux_frame.py and --press play without the smoke's taps
        env.pop("MML_SMOKE_LIVE_ANY_WINDOW", None)  # only --live-any-window
        env.pop("MML_FRAME_PRESS_FILE", None)  # the sound probe supplies its own inline input
        if presses:
            raw_dir = work / "raw"
            raw_dir.mkdir()
            frame_syms = work / "frame_syms.lua"
            frame_syms.write_text(smoke.syms_lua(redux_frame.probe_syms(symbols, exe)))
            # the smoke's own end (LIVE_FRAMES live frames after the stage) must not come before the pass the run is to end at
            env.update(MML_SMOKE_LIVE_FRAMES=str(max(frames, 4 * until_pass)), MML_SMOKE_NO_INPUT="1", MML_LIBSND_FRAME_PROBE=str(FRAME_PROBE), MML_FRAME_LOG=str(frame_log),
                       MML_FRAME_SYMS=str(frame_syms), MML_FRAME_OUT=str(raw_dir), MML_FRAME_MOMENTS=f"pass:{until_pass}",
                       MML_FRAME_PRESS=redux_frame.press_env(presses))
            if any_window:
                env["MML_SMOKE_LIVE_ANY_WINDOW"] = "1"
        else:
            for k in ("MML_FRAME_PRESS", "MML_FRAME_MOMENTS", "MML_LIBSND_FRAME_PROBE"):
                env.pop(k, None)
        for k in FIXTURE_ENV + MEASURE_ENV:
            env.pop(k, None)
        snap_dir = work / "snaps"
        state_path = work / "playback.state"
        if save_state:
            env.update(MML_LIBSND_SAVE_FRAME=str(save_frame), MML_LIBSND_SAVE_FILE=str(state_path))
        if reads:
            env["MML_LIBSND_READS"] = reads
        if snaps:
            env["MML_LIBSND_SNAPS"] = snaps
            if snap_ram:
                snap_dir.mkdir()
                env.update(MML_LIBSND_SNAP_RAM=f"0x{snap_ram[0]:x}-0x{snap_ram[1]:x}", MML_LIBSND_SNAP_DIR=str(snap_dir))
        if extra_env:
            unknown = sorted(set(extra_env) - set(FIXTURE_EXTRA))
            if unknown:
                raise SetupError("extra_env: not a fixture variable: " + ", ".join(unknown))
            env.update(extra_env)
        if s20_terminal_readback is not None:
            # An older destination WAV must never stand in for a capture Redux did not write.
            try:
                wav_work = Path(tempfile.mkdtemp(prefix=".s20-", dir=wav.parent))
            except OSError as e:
                raise SetupError(f"MML_REDUX_SPU_WAV {wav}: {e.strerror or e}") from e
            captured_wav = wav_work / "capture.wav"
            env["MML_REDUX_SPU_LIVE"] = "1"
            env["MML_REDUX_SPU_WAV"] = str(captured_wav)
            env.pop("MML_R4_ENVX_FIX", None)  # the earlier Lua substitution was a diagnostic
            if s20_terminal_readback:
                env[TERMINAL_READBACK] = "1"
            else:
                env.pop(TERMINAL_READBACK, None)  # patch 0007 tests for presence, including "0"
        cmd = redux_command(redux, cue, SCRIPT, (work / "mc1.mcd", work / "mc2.mcd"))
        if bios_file is not None:
            cmd.extend(("-bios", str(bios_file)))
        if presses:
            cmd.insert(cmd.index("-interpreter") + 1, "-softgpu")      # as redux_frame.py: the frame probe reads the GPU
        # Redux's stdout goes to a file in the private scratch directory, never to a name the caller chose (smoke.run_group opens
        # its log with a plain open("wb"), which follows links); --log is published by publish() through write_output().
        def publish():
            """The probe log (kept for a failed or interrupted run too: it is the diagnostic) and Redux's stdout to --log."""
            log_text = probe_log.read_text(errors="replace") if probe_log.is_file() else ""
            write_output(final_log, log_text, "the final log")
            if log:
                # undecodable bytes become U+FFFD (write_output_file takes text)
                write_output(log, redux_out.read_text(errors="replace") if redux_out.is_file() else "", "--log")
            return log_text

        try:
            r = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=redux_out)
        except smoke.Terminated:
            # SIGINT/SIGTERM: Redux is stopped; keep what it printed and what the probe logged, then propagate the signal (a refused
            # destination is reported but does not replace the signal's exit status)
            try:
                publish()
            except SetupError as e:
                print(f"redux_libsnd: not published: {e}", file=sys.stderr)
            raise
        text = result.read_text() if result.is_file() else ""
        frame_text = frame_log.read_text(errors="replace") if presses and frame_log.is_file() else ""     # read before the scratch directory goes
        log_text = publish()
        if save_state:
            if not state_path.is_file() or not state_path.stat().st_size:
                return False, f"no save state at frame {save_frame} (requested state was not published)", log_text, r.bios
            save_file.parent.mkdir(parents=True, exist_ok=True)
            publish_bytes(save_file, state_path.read_bytes(), "--save-state FILE")
        if frame_text_out is not None and presses:
            # the press events on Redux's clock: main() publishes them with the JSON once the run is validated (frame.log and the
            # JSON's frame_log binding), or as frame-failed.log for a failed run (never beside another run's JSON)
            frame_text_out.append(frame_text)
        if snap_ram and snap_dir.is_dir():
            for f in sorted(snap_dir.iterdir()):
                if re.fullmatch(r"spuram-\d+\.bin", f.name) and f.is_file() and not f.is_symlink():
                    publish_bytes(out / f.name, f.read_bytes(), "a snapshot's SPU RAM")
        res = smoke.parse_result(text)
        if r.exception:
            return False, f"Redux reported a CPU exception: {r.exception.strip()}", log_text, r.bios
        if r.timed_out:
            return False, f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", log_text, r.bios
        if presses and "frame-probe" not in text:
            return False, f"the run did not end at pass {until_pass}: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, r.bios
        if res["kind"] != "PASS" or r.returncode != 0:
            return False, f"the boot smoke did not pass: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, r.bios
        if presses:
            problems = frame_problems(frame_text, presses, until_pass)
            if problems:
                return False, "the scripted input was not played as requested: " + "; ".join(problems), log_text, r.bios
        if wav_work is not None:
            if not captured_wav.is_file() or not captured_wav.stat().st_size:
                return False, "Redux did not write the S20 reference WAV", log_text, r.bios
            try:
                with captured_wav.open("rb") as f:
                    digest = hashlib.file_digest(f, "sha256").hexdigest()
            except OSError as e:
                raise SetupError(f"MML_REDUX_SPU_WAV {wav}: {e.strerror or e}") from e
            if s20_capture_out is not None:
                provenance = {"cpu_clocked": True, "terminal_readback": s20_terminal_readback,
                              "wav": wav.relative_to(ROOT).as_posix(), "wav_sha256": digest}
                s20_capture_out.append((captured_wav, wav, provenance))
                wav_work = None
        return True, f"smoke PASS ({text.strip()}) [{r.seconds:.0f} s] ({smoke.bios_text(r.bios)})", log_text, r.bios
    finally:
        if wav_work is not None:
            shutil.rmtree(wav_work, ignore_errors=True)
        shutil.rmtree(work, ignore_errors=True)


def parse_presses(pairs):
    """redux_frame's press dicts from the command line's (MOMENT, BUTTON[,HOLD]) pairs: the spelling and limits of `pc_game --press`
    (the hold is a count of passes, at least redux_frame.MIN_REDUX_HOLD: the Redux pad is never shown a shorter tap)."""
    out = []
    for spec, what in pairs:
        button, _, hold = what.partition(",")
        names = button.split("+")
        if not redux_frame.valid_spec(spec) or not all(b in redux_frame.BUTTONS for b in names):
            raise SetupError(f"--press {spec} {what}: not MOMENT (pass:P or cd:N+K) and BUTTON[+BUTTON...][,HOLD]")
        try:
            h = int(hold) if hold else redux_frame.DEFAULT_HOLD
        except ValueError:
            raise SetupError(f"--press {spec} {what}: the hold is not a number") from None
        if not redux_frame.MIN_REDUX_HOLD <= h <= redux_frame.MAX_HOLD:
            raise SetupError(f"--press {spec} {what}: the hold must be {redux_frame.MIN_REDUX_HOLD}..{redux_frame.MAX_HOLD} passes")
        out.append({"spec": spec, "button": "+".join(b for b in redux_frame.BUTTONS if b in set(names)), "hold": h})
    return out


def press_file_pairs(paths):
    """The (MOMENT, BUTTON[,HOLD]) pairs of press scripts, split as `pc_game --press-file` splits them (pressscript.file_pairs), in the
    order of the files; an unreadable file or a malformed line is a SetupError naming the file."""
    out = []
    for path in paths:
        try:
            out += pressscript.file_pairs(Path(path).read_text())
        except (OSError, UnicodeDecodeError, pressscript.ScriptError) as e:
            raise SetupError(f"--press-file {path}: {e}") from None
    return out


def json_text(log, bios="?", frame_text=None, s20_reference=None):
    """The JSON of the sequence and analysis, with provenance for the published S20 WAV when provided.
    With `frame_text` (a scripted run's validated frame-probe log), `frame_log` holds its sha256 and press events."""
    doc = to_json(log, bios=bios)
    if s20_reference is not None:
        doc["s20_reference"] = s20_reference
    if frame_text is not None:
        presses = redux_frame.parse_log(frame_text)["presses"]
        doc["frame_log"] = {"sha256": hashlib.sha256(frame_text.encode()).hexdigest(),
                            "presses": [{k: p[k] for k in ("k", "spec", "what", "pass", "frame")} for p in presses]}
    return json.dumps(doc, indent=1, sort_keys=True) + "\n"


def write_json(path, log, bios="?", frame_text=None):
    """Publish the JSON alone (publish_recording); the destination was checked before the run."""
    publish_recording(Path(path).parent, [(Path(path).name, json_text(log, bios, frame_text), "the JSON file")])


def publish_recording(out, files):
    """Publishes `files` [(name, text, what)] into the directory `out` as one recording: every destination is checked first (a plain
    file with one hard link, or missing; no link followed), every file is written whole to a fresh private directory inside `out`
    (created exclusively) and fsync'd, and only then renamed into place in the order given (the JSON that binds frame.log last).
    A failure while writing leaves every destination as it was; the renames are the only window, and a pair cut there (a new
    frame.log beside the old JSON) is refused by its reader (libsnd_live.redux_presses: the bound sha256, or the trusted digests of
    an older recording). The private directory is removed in every case."""
    out = Path(out)
    for name, _, what in files:
        buildpath.check_output_file(out / name, what, SetupError)
    try:
        tmp = Path(tempfile.mkdtemp(prefix=".publish-", dir=out))
    except OSError as e:
        raise SetupError(f"the recording's private directory in {out}: {e.strerror or e}") from e
    try:
        for name, text, what in files:
            try:
                fd = os.open(tmp / name, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW | getattr(os, "O_CLOEXEC", 0), 0o644)
                try:
                    data = text.encode()
                    while data:
                        data = data[os.write(fd, data):]
                    os.fsync(fd)
                finally:
                    os.close(fd)
            except OSError as e:
                raise SetupError(f"{what} {out / name}: {e.strerror or e} (nothing replaced)") from e
        for name, _, what in files:
            try:
                os.replace(tmp / name, out / name)
            except OSError as e:
                raise SetupError(f"{what} {out / name}: {e.strerror or e}") from e
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--frames", type=int, default=450, help="frames the first stage runs after it is reached (default 450)")
    ap.add_argument("--timeout", type=float, default=300.0, help="wall-clock seconds for the whole run")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="log and JSON (default build/pc/libsnd; must be under build/)")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--bios", metavar="FILE", help="load this BIOS through Redux")
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--grace", type=float, default=5.0)
    ap.add_argument("--press", nargs=2, action="append", default=[], metavar=("MOMENT", "BUTTON[,HOLD]"),
                    help="scripted pad input at a game event, as pc_game --press (repeatable; needs --until-pass; the smoke's own taps are off)")
    ap.add_argument("--press-file", action="append", default=[], metavar="FILE",
                    help="presses from a press script (tools/pc/pressscript.py, as pc_game --press-file; repeatable), after the --press ones")
    ap.add_argument("--until-pass", type=int, metavar="P", help="with --press: end the run at the P-th pass of the game's frame loop")
    ap.add_argument("--live-any-window", action="store_true",
                    help="with --press: the route may leave the first stage (a soft reset, D9 R5); the smoke still needs its heartbeat")
    ap.add_argument("--exe", default=str(ROOT / "build/us/ROCK_NEO.EXE"), help="the EXE the frame-loop check reads (--press)")
    ap.add_argument("--reads", metavar="FRAMES", help="log the library's ENVX/ENDX loads, with their values, in these frames (A,B-C; D9 R1)")
    ap.add_argument("--snaps", metavar="FRAMES", help="SPU save-state figures at the vsync opening these frames (A,B-C; D9 R1/R3)")
    ap.add_argument("--snap-ram", metavar="0xLO-0xHI", help="with --snaps: also copy this SPU RAM span to --out/spuram-<frame>.bin (D9 R3)")
    ap.add_argument("--save-state", nargs=2, metavar=("FRAME", "FILE"),
                    help="save the whole emulator at the vsync opening FRAME for plain Redux playback; FILE must be under build/")
    ap.add_argument("--s20-reference", action="store_true",
                    help="use the continuous CPU-clocked S20 tap with patch 0007; set MML_REDUX_SPU_WAV")
    ap.add_argument("--stock-redux", action="store_true", help="with --s20-reference: disable patch 0007 for comparison")
    args = ap.parse_args(argv)
    s20_capture = []
    try:
        reads, snaps = parse_frames(args.reads, "--reads"), parse_frames(args.snaps, "--snaps")
        snap_ram = parse_span(args.snap_ram) if args.snap_ram else None
        save_state = None
        if args.save_state:
            if not args.save_state[0].isdecimal() or int(args.save_state[0]) < 1:
                raise SetupError("--save-state FRAME must be a positive decimal integer")
            save_state = (int(args.save_state[0]), args.save_state[1])
        if snap_ram and not snaps:
            raise SetupError("--snap-ram needs --snaps")
        presses = parse_presses(list(args.press) + press_file_pairs(args.press_file))
        if bool(presses) != (args.until_pass is not None):
            raise SetupError("--press and --until-pass go together")
        if args.live_any_window and not presses:
            raise SetupError("--live-any-window needs --press or --press-file")
        if args.stock_redux and not args.s20_reference:
            raise SetupError("--stock-redux needs --s20-reference")
        s20_terminal_readback = None
        if args.s20_reference:
            if not presses:
                raise SetupError("--s20-reference needs a scripted route and --until-pass")
            s20_terminal_readback = not args.stock_redux
            print(f"redux_libsnd: S20 CPU-clocked capture, {TERMINAL_READBACK}="
                  f"{'1' if s20_terminal_readback else 'unset (stock comparison)'}", flush=True)
        frame_box = []
        with smoke.terminate_guard() as guard:
            ok, msg, text, bios = run(args.cue, args.elf, args.frames, args.timeout, args.out, args.redux, args.log, args.grace,
                                      presses, args.until_pass, args.exe, reads=reads, snaps=snaps, snap_ram=snap_ram,
                                      any_window=args.live_any_window, frame_text_out=frame_box, save_state=save_state,
                                      s20_terminal_readback=s20_terminal_readback, bios_file=args.bios,
                                      s20_capture_out=s20_capture)
            guard.check()
        frame_text = frame_box[0] if frame_box else None

        def failed():
            """Keep the failed frame log for diagnosis, leaving the validated frame log, JSON and S20 WAV in place."""
            if frame_text is not None:
                write_output(Path(args.out) / "frame-failed.log", frame_text, "the failed run's frame-probe log")
            return 1
        print(f"== libsnd: {msg}")
        raw = Path(args.out) / "libsnd.log"
        try:
            log = parse_log(text)
        except ValueError as e:
            print(f"redux_libsnd: malformed probe log: {e} (raw log: {raw})", file=sys.stderr)
            return failed()
        print(describe(log))
        if not ok:
            print(f"redux_libsnd: FAILED: {msg}", file=sys.stderr)
            return failed()
        problems = validate_log(log, need_live=not presses)
        if snaps:
            want = {int(x) for part in snaps.split(",") for x in range(int(part.split("-")[0]), int(part.split("-")[-1]) + 1)}
            reached = {f for f in want if f <= max([c["frame"] or 0 for c in log["calls"]] + [0])}
            missing = sorted(reached - set(log["snaps"]))
            if missing:
                problems.append(f"{len(missing)} requested snapshot(s) missing in frames the run reached: " + ", ".join(map(str, missing[:5])))
            if snap_ram:
                lost = sorted(f for f, sn in log["snaps"].items() if not sn["ram"] or not (Path(args.out) / sn["ram"]["file"]).is_file())
                if lost:
                    problems.append("snapshot(s) whose SPU RAM file is missing: frames " + ", ".join(map(str, lost[:5])))
        if problems:
            for pr in problems:
                print(f"redux_libsnd: FAILED: probe log: {pr} (raw log: {raw})", file=sys.stderr)
            return failed()
        captured_wav, wav, provenance = s20_capture[0] if s20_capture else (None, None, None)
        recording = [("frame.log", frame_text, "the frame-probe log")] if frame_text is not None else []
        recording.append(("libsnd.json", json_text(log, bios, frame_text=frame_text, s20_reference=provenance), "the JSON file"))
        if captured_wav is not None:
            checked_destination(wav, "MML_REDUX_SPU_WAV")
            try:
                os.replace(captured_wav, wav)
            except OSError as e:
                raise SetupError(f"MML_REDUX_SPU_WAV {wav}: {e.strerror or e}") from e
        publish_recording(args.out, recording)
        print(f"redux_libsnd: {len(log['calls'])} calls, {len(log['vabs'])} VAB open(s); {Path(args.out) / 'libsnd.json'}")
        return 0
    except SetupError as e:
        print(f"redux_libsnd: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_libsnd: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_libsnd: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum
    finally:
        if s20_capture:
            shutil.rmtree(s20_capture[0][0].parent, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
