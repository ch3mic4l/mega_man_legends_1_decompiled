#!/usr/bin/env python3
"""Opt-in libsnd fixtures in PCSX-Redux: play a synthetic SEQ through the game's own libsnd and log what the library does (m7-sndprobe2).

    .venv/bin/python tools/pc/redux_libsnd_fixtures.py [--runs 2] [--dwell 2400] [--timeout 1500] [--out build/pc/libsnd-fixtures]

The passive probe (tools/pc/redux_libsnd.py, redux/libsnd_probe.lua) only watches what the game calls. This runner turns on the probe's
opt-in fixture hook (redux/libsnd_fixture.lua, MML_LIBSND_FIXTURE): while the boot smoke holds the New Game menu (MML_SMOKE_MENU_DWELL),
the Lua side writes a synthetic SEQ (tools/pc/seq_build.py; bytes from the public format, never from the disc) and a few call slots
into a scratch region of main RAM, then calls the EXE's own SsSeqOpen / SsSeqPlay / SsSeqClose / SsIsEos / SpuGetKeyStatus at
planned frames and logs key-on/off, SsIsEos, SpuGetKeyStatus with the voice's ENVX register, and the sequencer tick per vblank.
Every fixture and every poke is logged as probe-only; nothing here is a contract of the PC build by itself (docs/sound-d9-study.md,
"Fixture observations", holds the numbers).

The fixtures (t = frames after the fixture's first call, its open + play):
    a_rep1 / a_rep2 / a_rep0   SsSeqPlay(acc, 1, l_count) with l_count 1, 2, 0 (0 = endless); SsIsEos polled every frame
    b_pause                    play, then SsSeqPlay(acc, 0, 1) at t=8 (mode 0: the "pause" form), SsSeqPlay(acc, 1, 1) at t=38
    b_close                    play, then SsSeqClose at t=8 while the first note sounds
    c_ks                       SpuGetKeyStatus and ENVX of every voice the sequence keyed on, every frame
    d_tick                     the tick entry point (SsSeqCalledTbyT) skipped for N vblanks from t=8
A fixture the EXE cannot run is dropped with its reason (SsSeqStop and SsSeqPause/SsSeqReplay are not linked in this EXE).

Every run is repeated (--runs, default 2) and the runs are compared on their frame-relative events. Outputs, all under build/:
<out>/run<N>/{libsnd.log, libsnd.json, fixture.log, plan.lua, fixture.seq}, <out>/summary.json, <out>/figures.txt.

Each fixture log is also checked against the plan (the Lua side skips a step whose precondition fails without a word): the
planned calls in order, each within CALL_SLACK vblanks of its frame with its planned arguments and its return; the polls (one
`fx poll` line per polled frame, so an unchanged value reads apart from a poll that never ran): SsIsEos in every game frame from
the open's to the close's, each keyed voice's key status and ENVX in every game frame from its first key-on's to the end, every
sample on a poll line; one tick observation per vblank; and the planned suppressed window exactly, no other (its
start and end, logged TICK_REPORT_OFFSET = 1 vblank late).

Exit status: 0 every run passed the smoke, logged every fixture cleanly and as planned and the runs agree; 1 a run failed, a fixture
log is incomplete, has errors or misses a planned call or measurement (even when the runs agree), or the runs disagree (summary.json and figures.txt are still written when every log parsed); 2 setup error
(no Redux / cue / ELF, a missing symbol, an output outside build/ or a symlink, a bad option).
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import libsnd_r2  # noqa: E402
import redux_libsnd as rl  # noqa: E402
import seq_build  # noqa: E402
import smoke  # noqa: E402

FIXTURE_LUA = ROOT / "redux" / "libsnd_fixture.lua"
DEFAULT_OUT = rl.BUILD / "pc" / "libsnd-fixtures"
SetupError = rl.SetupError

REQUIRED = ("VSync", "SsVabClose", "SsIsEos", "SpuGetKeyStatus", "SsSeqOpen", "SsSeqPlay", "SsSeqClose", "_gp")
OPTIONAL = ("SsSeqCalledTbyT", "_SsSeqCalledTbyT_1per2", "_SsTrapIntrVSync", "SsSeqStop", "SsSeqPause", "SsSeqReplay") + \
    libsnd_r2.FUNCTIONS
# the scratch region the Lua side uses (REGION in libsnd_fixture.lua) and where the SEQ sits in it
REGION = 0x200
SEQ_OFFSET = 0x100
R2_STUB_OFFSET = 0x110            # D9 R2: 16 called functions plus the ENVX stub's slot fill 0x110 bytes; the stub, then the SEQ
R2_SEQ_OFFSET = 0x120
DEFAULT_SCRATCH = 0x800D8400      # the tail of main's last BSS object, zero and unwritten through the menu (checked by the Lua side)
RAM_END = 0x80200000
# A tick line is written by the GPU::Vsync listener after the probe's vblank counter has advanced, so what was counted (or
# suppressed) while the fixture frame was t is logged at t+1: the planned window from F for N vblanks is logged at t=F+1..F+N.
# The offset is fixed by the listener order, the same every vblank and run, so the window is checked exactly, no tolerance.
TICK_REPORT_OFFSET = 1

QUESTIONS = {"a": "SEQ repeats", "b": "pause and close", "c": "key status and ENVX", "d": "tick across suppressed vblanks"}


def fixtures(suppress_from=8, suppress_n=10):
    """The fixture plan: (fixtures, drops). Steps' args are numbers or "acc" / "seq" / "vab" (the Lua side resolves them)."""
    open_ = {"at": 0, "fn": "SsSeqOpen", "args": ["seq", "vab"]}

    def play(at, mode, count):
        return {"at": at, "fn": "SsSeqPlay", "args": ["acc", mode, count]}

    def close(at):
        return {"at": at, "fn": "SsSeqClose", "args": ["acc"]}

    eos = {"eos": True}
    fx = [
        {"name": "a_rep1", "len": 90, "steps": [open_, play(0, 1, 1), close(89)], "poll": eos},
        {"name": "a_rep2", "len": 180, "steps": [open_, play(0, 1, 2), close(179)], "poll": eos},
        {"name": "a_rep0", "len": 150, "steps": [open_, play(0, 1, 0), close(149)], "poll": eos},
        {"name": "b_pause", "len": 120, "steps": [open_, play(0, 1, 1), play(8, 0, 1), play(38, 1, 1), close(119)], "poll": eos},
        {"name": "b_close", "len": 60, "steps": [open_, play(0, 1, 1), close(8)], "poll": eos},
        {"name": "c_ks", "len": 90, "steps": [open_, play(0, 1, 1), close(89)], "poll": {"eos": True, "ks": True}},
        {"name": "d_tick", "len": 90, "steps": [open_, play(0, 1, 1), close(89)], "poll": eos,
         "suppress": {"from": suppress_from, "n": suppress_n}},
    ]
    return fx, []


TICKS_PER_T = 16           # SEQ ticks per fixture frame t at the fixture SEQ's 480 ticks per quarter and 120 bpm (one vblank)
ALLOC_VAB = {"ps": 6, "ts": 48}      # the menu VAB the allocator patterns' notes were chosen from (docs/sound-d9-alloc.md)
ALLOC_PROGRAMS = {0: 1, 1: 2, 2: 1, 3: 1}


def parse_alloc(spec):
    """[(tick, channel, note, length, velocity), ...] of an --alloc pattern: comma-separated `T@CH:NOTE+LEN` entries, T and LEN in
    fixture frames (TICKS_PER_T SEQ ticks each), velocity 100."""
    out = []
    for item in spec.split(","):
        m = re.fullmatch(r"(\d+)@(\d+):(\d+)\+(\d+)", item.strip())
        if not m:
            raise SetupError(f"--alloc entry {item!r}: want T@CH:NOTE+LEN")
        t, ch, note, length = map(int, m.groups())
        out.append((t * TICKS_PER_T, ch, note, length * TICKS_PER_T, 100))
    return out


def parse_adsr(spec):
    """[{"prog": P, "a1": ADSR1, "a2": ADSR2 or absent}, ...] of an --adsr spec: comma-separated `PROG:ADSR1[:ADSR2]`, hex words."""
    out = []
    for item in spec.split(","):
        m = re.fullmatch(r"(\d+):([0-9a-fA-F]{1,4})(?::([0-9a-fA-F]{1,4}))?", item.strip())
        if not m or int(m.group(1)) > 127:
            raise SetupError(f"--adsr entry {item!r}: want PROG:ADSR1[:ADSR2] (hex)")
        e = {"prog": int(m.group(1)), "a1": int(m.group(2), 16)}
        if m.group(3):
            e["a2"] = int(m.group(3), 16)
        out.append(e)
    return out


def alloc_fixture(notes, tail=20):
    """The one fixture of an --alloc run: play the pattern once, poll SsIsEos and every keyed voice's key status and ENVX."""
    end = max(t + n for t, _, _, n, _ in notes) // TICKS_PER_T + tail
    return {"name": "e_alloc", "len": end, "steps": [{"at": 0, "fn": "SsSeqOpen", "args": ["seq", "vab"]},
            {"at": 0, "fn": "SsSeqPlay", "args": ["acc", 1, 1]}, {"at": end - 1, "fn": "SsSeqClose", "args": ["acc"]}],
            "poll": {"eos": True, "ks": True}}


def resolve(symbols):
    """{name: address} of the plan's functions from smoke.elf_symbols rows; SetupError names a missing required one."""
    addr = {}
    for name, a, _size, _kind in symbols:
        if name in REQUIRED or name in OPTIONAL:
            addr.setdefault(name, a)
    missing = [n for n in REQUIRED if n not in addr]
    if missing:
        raise SetupError("not in the ELF: " + ", ".join(missing))
    return addr


def parse_tone(spec):
    """[{"prog": P, "center": C, "fine": F}, ...] of a --tone spec: comma-separated `PROG:CENTER:FINE`, decimal bytes (the pitch
    rule's probe: every tone of the program keyed at that centre note and fine tune)."""
    out = []
    for item in spec.split(","):
        m = re.fullmatch(r"(\d+):(\d+):(\d+)", item.strip())
        if not m or int(m.group(1)) > 127 or int(m.group(2)) > 127 or int(m.group(3)) > 127:
            raise SetupError(f"--tone entry {item!r}: want PROG:CENTER:FINE (decimal, each 0..127)")
        out.append({"prog": int(m.group(1)), "center": int(m.group(2)), "fine": int(m.group(3))})
    return out


def r2_plan(addr, only=None):
    """(fixtures, drops) of the D9 R2 batch (tools/pc/libsnd_r2.py): a fixture whose function is not linked is dropped, and a
    fixture's own SEQ must fit the slot."""
    try:
        fx = libsnd_r2.select(only)
    except ValueError as e:
        raise SetupError(str(e)) from None
    keep, drops = [], []
    for f in fx:
        missing = sorted({s["fn"] for s in f["steps"] if s["fn"] != "envx" and s["fn"] not in addr})
        if missing:
            drops.append((f["name"], "not_linked_" + "_".join(missing)))
            continue
        if f.get("seq_hex") and len(f["seq_hex"]) // 2 > REGION - R2_SEQ_OFFSET:
            raise SetupError(f"{f['name']}: its SEQ is {len(f['seq_hex']) // 2} bytes, the slot holds {REGION - R2_SEQ_OFFSET}")
        keep.append(f)
    return keep, drops


def build_plan(addr, scratch=DEFAULT_SCRATCH, settle=30, gap=30, suppress=(8, 10), seq=None, alloc=None, adsr=None, tone=None,
               r2=None):
    """The plan handed to the Lua side (a dict; lua_plan writes it). Fixtures whose function is not linked are dropped. With
    `alloc` (parse_alloc notes) the plan is the one allocator fixture, its SEQ played as written (no patch offsets) and only on
    the VAB of ALLOC_VAB's shape; `adsr` (parse_adsr entries, alloc runs only) has the Lua side poke those ADSR words into every
    tone of the named programs in that VAB's header in RAM, logged, and write the old words back when the run ends; `tone`
    (parse_tone entries, alloc runs only) does the same with those programs' centre note and fine bytes. `r2` (a list of R2
    fixture names, empty for all) makes the plan the D9 R2 batch instead (r2_plan), on the allocator fixtures' VAB, each fixture
    with its own SEQ and header pokes, and the Lua side logs programs 1 and 2's header fields."""
    if adsr and not alloc:
        raise SetupError("--adsr needs --alloc")
    if tone and not alloc:
        raise SetupError("--tone needs --alloc")
    if scratch % 16 or not 0x80010000 <= scratch or scratch + REGION > RAM_END:
        raise SetupError(f"--scratch {scratch:#x}: must be 16-byte aligned and the region of {REGION:#x} bytes in main RAM")
    if r2 is not None and (alloc or adsr or tone):
        raise SetupError("--r2 runs alone (no --alloc, --adsr or --tone)")
    if alloc:
        seq = seq_build.build_notes_seq(alloc, ALLOC_PROGRAMS)
    data = seq_build.build(seq or seq_build.build_fixture_seq())
    seq_off = R2_SEQ_OFFSET if r2 is not None else SEQ_OFFSET
    if len(data) > REGION - seq_off:
        raise SetupError(f"the SEQ is {len(data)} bytes, the region holds {REGION - seq_off}")
    if r2 is not None:
        fx, drops = r2_plan(addr, r2)
    else:
        fx, drops = ([alloc_fixture(alloc)], []) if alloc else fixtures(*suppress)
    if "SsSeqStop" not in addr and r2 is None:
        drops.append(("b_stop", "SsSeqStop_not_linked_in_the_EXE"))
    if "SsSeqCalledTbyT" not in addr and r2 is None:
        fx = [f for f in fx if f["name"] != "d_tick"]
        drops.append(("d_tick", "SsSeqCalledTbyT_not_linked_in_the_EXE"))
    offs = {"program": [], "note": []} if alloc or r2 is not None else seq_build.data_offsets(data)
    fns = sorted({addr[s["fn"]] for f in fx for s in f["steps"] if s["fn"] != "envx"} | {addr["SsIsEos"], addr["SpuGetKeyStatus"]})
    funcs = {k: v for k, v in addr.items() if k != "_gp"}
    stub_off = R2_STUB_OFFSET if r2 is not None else 0x80
    if 16 * (len(fns) + 1) > stub_off:
        raise SetupError(f"{len(fns)} called functions and the stub need {16 * (len(fns) + 1):#x} bytes of slots, {stub_off:#x} free")
    return {
        "addr": funcs, "main_gp": addr["_gp"], "scratch": scratch, "seq_addr": scratch + seq_off, "seq_hex": data.hex(),
        "offsets": {"program": offs["program"], "note": offs["note"]}, "settle": settle, "gap": gap, "fixtures": fx,
        "drops": drops, "slot_fns": fns, "watched": sorted(a for n, a in funcs.items() if n in rl.WATCHED),
        "names": {a: n for n, a in funcs.items()}, "seq_len": len(data), "seq_room": REGION - seq_off,
        **({"stub_offset": stub_off} if r2 is not None else {}),
        **({"vab_shape": ALLOC_VAB} if alloc or r2 is not None else {}), **({"adsr": adsr} if adsr else {}),
        **({"tone": tone} if tone else {}), **({"dump": [1, 2]} if r2 is not None else {}),
    }


def _lua(v):
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, int):
        return f"0x{v:x}" if v > 0xFFFF else str(v)
    if isinstance(v, str):
        if not re.fullmatch(r"[A-Za-z0-9_]*", v):
            raise ValueError(f"not a plain Lua string: {v!r}")
        return f'"{v}"'
    if isinstance(v, (list, tuple)):
        return "{" + ", ".join(_lua(x) for x in v) + "}"
    if isinstance(v, dict):
        parts = []
        for k, x in v.items():
            key = f"[0x{k:x}]" if isinstance(k, int) else (k if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", k) else None)
            if key is None:
                raise ValueError(f"not a Lua key: {k!r}")
            parts.append(f"{key} = {_lua(x)}")
        return "{" + ", ".join(parts) + "}"
    raise ValueError(f"no Lua form for {v!r}")


def lua_plan(plan):
    """The Lua chunk MML_LIBSND_FIXTURE_PLAN names: `return {...}` (watched is a set, names an address map)."""
    p = dict(plan)
    p["watched"] = {a: True for a in plan["watched"]}
    p.pop("seq_len", None)
    return "-- generated by tools/pc/redux_libsnd_fixtures.py; probe-only plan, never committed\nreturn " + _lua(p) + "\n"


# --- the fixture log -------------------------------------------------------------------------------------------------------
_KV = re.compile(r"(\w+)=(\S+)")


def _num(s):
    try:
        return int(s, 0)
    except ValueError:
        return s


def _kv(rest):
    return {k: _num(v) for k, v in _KV.findall(rest)}


def parse_fixture_log(text):
    """The fixture log (libsnd_fixture.lua's grammar) as a dict: header facts, pokes, drops, errors, the per-fixture events (t
    relative), the region check and the done line. ValueError on a line it does not know."""
    log = {"version": None, "env": None, "vab": None, "pokes": [], "restores": [], "drops": [], "drop_all": None, "errors": [],
           "fixtures": {}, "order": [], "outside_keys": [], "region": None, "done": None, "vabdump": []}

    def fx(name):
        if name not in log["fixtures"]:
            raise ValueError(f"event of fixture {name} before its start line")
        return log["fixtures"][name]

    for n, line in enumerate(text.splitlines(), 1):
        if not line.strip():
            continue
        w = line.split()
        try:
            if w[0] == "fixture":
                log["version"] = int(w[1])
            elif w[0] == "env":
                log["env"] = _kv(line)
            elif w[0] == "vab":
                log["vab"] = {**(log["vab"] or {}), **_kv(line)}    # `vab id=..` then, with a shape check, `vab shape ..`
            elif w[0] in ("vabbank", "vabprog", "vabtone"):
                log["vabdump"].append({"what": w[0], **_kv(line)})       # D9 R2: header fields, numbers only
            elif w[0] == "poke":
                log["pokes"].append({"what": w[1], **_kv(line)})
            elif w[0] == "restore":
                log["restores"].append({"what": w[1], **_kv(line)})    # `restore adsr n=N`: the poked words/bytes written back
            elif w[0] == "start":
                name = w[1]
                log["fixtures"][name] = {"frame": _kv(line)["frame"], "calls": [], "rets": [], "keys": [], "eos": [], "ks": [],
                                         "polls": [], "ticks": [], "end": None, "incomplete": None, "dropped": None,
                                         "regs": [], "voices": []}
                log["order"].append(name)
            elif w[0] == "error":
                log["errors"].append(line[6:])
            elif w[0] == "region":
                log["region"] = _kv(line)
            elif w[0] == "done":
                log["done"] = _kv(line)
            elif w[0] == "fx":
                kind = w[1]
                if kind == "drop":
                    reason = _kv(line)["reason"]
                    if w[2] == "all":
                        log["drop_all"] = reason
                    elif w[2] in log["fixtures"]:
                        log["fixtures"][w[2]]["dropped"] = reason
                    else:
                        log["drops"].append((w[2], reason))
                elif kind == "call":
                    fx(w[2])["calls"].append({"fn": w[3], **_kv(line)})
                elif kind == "ret":
                    fx(w[2])["rets"].append({"fn": w[3], **_kv(line)})
                elif kind == "key":
                    ev = {"on": w[3] == "on", "mask": int(w[4], 16), **_kv(line)}
                    if w[2] == "-":
                        log["outside_keys"].append(ev)
                    else:
                        fx(w[2])["keys"].append(ev)
                elif kind == "eos":
                    fx(w[2])["eos"].append(_kv(line))
                elif kind == "ks":
                    fx(w[2])["ks"].append(_kv(line))
                elif kind == "poll":
                    fx(w[2])["polls"].append(_kv(line))
                elif kind == "reg":
                    r = _kv(line)
                    r["old"] = None if r["old"] == "?" else r["old"]
                    fx(w[2])["regs"].append(r)
                elif kind == "voice":
                    fx(w[2])["voices"].append({k: (None if v == "?" else v) for k, v in _kv(line).items()})
                elif kind == "tick":
                    fx(w[2])["ticks"].append(_kv(line))
                elif kind == "end":
                    fx(w[2])["end"] = _kv(line)["t"]
                elif kind == "incomplete":
                    m = re.match(r"fx incomplete (\S+) t=(\d+) reason=(.*)$", line)
                    fx(m.group(1))["incomplete"] = (int(m.group(2)), m.group(3))
                else:
                    raise ValueError(f"unknown fx event {kind}")
            else:
                raise ValueError(f"unknown line kind {w[0]}")
        except (IndexError, KeyError, AttributeError) as e:
            raise ValueError(f"line {n}: malformed: {line!r} ({e})") from e
        except ValueError as e:
            raise ValueError(f"line {n}: {e}") from e
    return log


CALL_SLACK = 2       # a step runs at the first game VSync at or after its `at` (the game calls VSync every second vblank)


def _gap(ts, lo, hi):
    """The first stretch (a, b) of t=lo..hi with no t of sorted list ts within CALL_SLACK of it, else None: coverage of the
    stretch at the game's VSync rate (every second vblank, so neighbouring polls are CALL_SLACK apart at most)."""
    prev = None
    for t in ts:
        if prev is None:
            if t > lo:
                return lo, t - 1
        elif t - prev > CALL_SLACK:
            return prev + 1, t - 1
        prev = t
    if prev is None:
        return lo, hi
    if hi - prev >= CALL_SLACK:
        return prev + 1, hi
    return None


def poll_problems(name, f, spec):
    """[problem, ...] why the `fx poll` lines of fixture log entry f do not cover the frames the plan polls. A sample line is
    written on a change only, so the poll lines are what tells an unchanged value from a poll that never ran.
    SsIsEos is polled in every game frame from the open's (after the open returns) up to the close's, which is skipped (the
    close is queued before the polls). Each keyed voice's key status and ENVX are polled in every game frame from its first
    key-on's (or the next) until the fixture ends."""
    out = []
    poll, polls = spec.get("poll") or {}, f["polls"]
    end = f["end"]
    calls = f["calls"]
    opens = [c["t"] for c in calls if c["fn"] == "SsSeqOpen"]
    closes = [c["t"] for c in calls if c["fn"] == "SsSeqClose"]
    eos_t = [p["t"] for p in polls if p["eos"]]
    if not poll.get("eos"):
        if eos_t:
            out.append(f"{name}: SsIsEos polled at {len(eos_t)} frame(s), none planned")
    elif not eos_t:
        out.append(f"{name}: SsIsEos never polled")
    elif opens:
        o = opens[0]
        c = closes[0] if closes else end
        if eos_t[0] != o:
            out.append(f"{name}: SsIsEos first polled at t={eos_t[0]}, the open at t={o}")
        if any(not o <= t < c for t in eos_t):
            out.append(f"{name}: SsIsEos polled outside t={o}..{c - 1} (open to close)")
        g = _gap(eos_t, o, c - 1)
        if g:
            out.append(f"{name}: SsIsEos not polled for t={g[0]}..{g[1]} (planned every game frame from t={o} to the close "
                       f"at t={c})")
        if f["eos"] and f["eos"][0]["t"] != eos_t[0]:
            out.append(f"{name}: the first SsIsEos sample at t={f['eos'][0]['t']}, the first poll at t={eos_t[0]}")
        stray = [e["t"] for e in f["eos"] if e["t"] not in set(eos_t)]
        if stray:
            out.append(f"{name}: SsIsEos sample(s) at t={stray[0]} with no poll line")
    ks_mask = 0
    for p in polls:
        ks_mask |= p["ks"]
    if not poll.get("ks"):
        if ks_mask:
            out.append(f"{name}: key status polled (voices 0x{ks_mask:06x}), none planned")
        return out
    first_on = {}
    for k in f["keys"]:
        if k["on"]:
            for v in range(24):
                if k["mask"] >> v & 1:
                    first_on.setdefault(v, k["t"])
    for v in range(24):
        if ks_mask >> v & 1 and v not in first_on:
            out.append(f"{name}: voice {v} key status polled, never keyed on")
    for v, k in sorted(first_on.items()):
        ts = [p["t"] for p in polls if p["ks"] >> v & 1]
        samples = [s["t"] for s in f["ks"] if s["voice"] == v]
        if k + CALL_SLACK >= end:
            continue              # keyed on in the fixture's last game frame: no poll is due
        if not ts:
            out.append(f"{name}: voice {v} (keyed on at t={k}) key status never polled")
            continue
        if not k <= ts[0] <= k + CALL_SLACK:
            out.append(f"{name}: voice {v} key status first polled at t={ts[0]}, keyed on at t={k}")
        if ts[-1] >= end:
            out.append(f"{name}: voice {v} key status polled at t={ts[-1]}, after the end at t={end}")
        g = _gap(ts, ts[0], end - 1)
        if g:
            out.append(f"{name}: voice {v} key status not polled for t={g[0]}..{g[1]} (planned every game frame from its "
                       f"key-on at t={k} to the end at t={end})")
        if not samples:
            out.append(f"{name}: voice {v} has no key status sample")
        elif samples[0] != ts[0]:
            out.append(f"{name}: voice {v} first key status sample at t={samples[0]}, its first poll at t={ts[0]}")
        stray = [t for t in samples if t not in set(ts)]
        if stray:
            out.append(f"{name}: voice {v} key status sample at t={stray[0]} with no poll line")
    return out


def plan_problems(name, f, spec):
    """[problem, ...] why fixture log entry f did not measure what plan fixture `spec` asks for. The Lua side skips a step
    silently when its precondition fails, so the scheduled calls, their arguments and returns, the polled samples and the tick
    observations are each checked against the plan here."""
    out = []
    steps, calls, rets = spec["steps"], f["calls"], f["rets"]
    got, want = [c["fn"] for c in calls], [s["fn"] for s in steps]
    if got != want:
        out.append(f"{name}: calls {' '.join(got) or 'none'}, planned {' '.join(want)}")
    else:
        for i, (c, s) in enumerate(zip(calls, steps)):
            if not s["at"] <= c["t"] <= s["at"] + CALL_SLACK:
                out.append(f"{name}: {c['fn']} (step {i}) at t={c['t']}, planned t={s['at']}")
            for k, a in enumerate(s["args"]):
                if isinstance(a, int) and c.get(f"a{k}") != a:
                    out.append(f"{name}: {c['fn']} (step {i}) a{k}={c.get(f'a{k}')}, planned {a}")
    for i, (c, r) in enumerate(zip(calls, rets)):
        if (r["fn"], r["t"]) != (c["fn"], c["t"]):
            out.append(f"{name}: return {i} is {r['fn']} at t={r['t']}, the call {c['fn']} at t={c['t']}")
    poll = spec.get("poll") or {}
    if poll.get("eos") and not f["eos"]:
        out.append(f"{name}: no SsIsEos sample")
    if poll.get("ks"):
        if not any(k["on"] for k in f["keys"]):
            out.append(f"{name}: no key-on to sample the key status of")
        elif not f["ks"]:
            out.append(f"{name}: no key status sample")
    out += poll_problems(name, f, spec)
    ticks = f["ticks"]
    if [k["t"] for k in ticks] != list(range(1, f["end"] + 1)):
        out.append(f"{name}: tick observations do not cover t=1..{f['end']} once each ({len(ticks)} line(s))")
    sup = [k for k in ticks if k["suppressed"]]
    window = spec.get("suppress")
    if window is None:
        if sup:
            out.append(f"{name}: {len(sup)} suppressed tick(s), none planned")
    elif not sup:
        out.append(f"{name}: no suppressed tick observed, {window['n']} planned from t={window['from']}")
    else:
        ts = [k["t"] for k in sup]
        lo, hi = window["from"] + TICK_REPORT_OFFSET, window["from"] + window["n"] - 1 + TICK_REPORT_OFFSET
        if ts != list(range(lo, hi + 1)):
            out.append(f"{name}: suppressed ticks at t={ts[0]}..{ts[-1]} ({len(sup)}), planned t={lo}..{hi} ({window['n']} "
                       f"vblanks from t={window['from']}, each logged {TICK_REPORT_OFFSET} vblank later)")
        if any(k["tbyt"] for k in sup):
            out.append(f"{name}: the tick ran on a suppressed vblank")
        if not any(k["tbyt"] for k in ticks if k["t"] < ts[0]) or not any(k["tbyt"] for k in ticks if k["t"] > ts[-1]):
            out.append(f"{name}: no tick observed on both sides of the suppressed window")
    return out


def fixture_problems(log, expected):
    """[problem, ...] why a fixture log is not a clean measurement of the `expected` plan fixtures (their dicts, as the plan
    holds them; a bare name gets the structural checks only)."""
    out = []
    if log["version"] != 1:
        out.append("no `fixture 1` line")
    if log["drop_all"]:
        out.append(f"every fixture dropped: {log['drop_all']}")
    if log["errors"]:
        out.append(f"{len(log['errors'])} error(s): " + "; ".join(log["errors"][:3]))
    if log["done"] is None:
        out.append("no `done` line (the run was cut off)")
    elif log["done"].get("errors", 0):
        out.append(f"the done line counts {log['done']['errors']} error(s)")
    reg = log["region"]
    if reg is None:
        if not log["drop_all"]:
            out.append("no `region` line")
    else:
        if reg.get("foreign_writes"):
            out.append(f"{reg['foreign_writes']} write(s) by the game into the scratch region")
        if reg.get("seq_intact") != 1 or reg.get("slots_intact") != 1:
            out.append("the SEQ or the call slots changed during the run")
    for spec in expected:
        name = spec if isinstance(spec, str) else spec["name"]
        f = log["fixtures"].get(name)
        if f is None:
            out.append(f"{name}: never started")
        elif f["incomplete"]:
            out.append(f"{name}: incomplete at t={f['incomplete'][0]}: {f['incomplete'][1]}")
        elif f["dropped"]:
            out.append(f"{name}: dropped: {f['dropped']}")
        elif f["end"] is None:
            out.append(f"{name}: no end line")
        elif len(f["calls"]) != len(f["rets"]):
            out.append(f"{name}: {len(f['calls'])} call(s), {len(f['rets'])} return(s)")
        if f is not None and not f["incomplete"] and not f["dropped"] and f["end"] is not None and not isinstance(spec, str):
            out += plan_problems(name, f, spec)
    return out


def _s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def tick_runs(ticks):
    """Run-length form of the per-vblank tick lines: [[t_from, t_to, tbyt, half, trap, suppressed], ...]."""
    out = []
    for k in ticks:
        row = (k["tbyt"], k["half"], k["trap"], k["suppressed"])
        if out and out[-1][1] == k["t"] - 1 and tuple(out[-1][2:]) == row:
            out[-1][1] = k["t"]
        else:
            out.append([k["t"], k["t"], *row])
    return out


def summarize(f):
    """The frame-relative facts of one fixture, the form the runs are compared in (absolute frames left out)."""
    return {
        "calls": [[c["fn"], c["t"]] + [c.get(f"a{i}") for i in range(3)] + [c[f"a{i}"] for i in range(3, 8) if f"a{i}" in c]
                  for c in f["calls"]],
        "rets": [[r["fn"], r["t"], _s16(r["v0"])] for r in f["rets"]],
        "keys": [["on" if k["on"] else "off", f"0x{k['mask']:06x}", k["t"], k["main"]] for k in f["keys"]],
        "eos": [[e["t"], e["v0"]] for e in f["eos"]],
        "ks": [[k["t"], k["voice"], k["v"], f"0x{k['envx']:04x}"] for k in f["ks"]],
        "polls": [[p["t"], p["eos"], f"0x{p['ks']:06x}"] for p in f["polls"]],
        "ticks": tick_runs(f["ticks"]),
        "end": f["end"], "incomplete": list(f["incomplete"]) if f["incomplete"] else None, "dropped": f["dropped"],
        **({"regs": [[r["t"], r["tk"], f"0x{r['addr']:08x}", None if r["old"] is None else f"0x{r['old']:04x}",
                      f"0x{r['new']:04x}", r["by"]] for r in f["regs"]]} if f.get("regs") else {}),
        **({"voices": [[x["t"], x["tk"], x["v"]] + [None if x.get(k) is None else f"0x{x[k]:x}"
                                                    for k in ("vl", "vr", "pitch", "addr", "adsr1", "adsr2")]
                       for x in f["voices"]]} if f.get("voices") else {}),
    }


def compare(summaries):
    """[(fixture, field, detail), ...]: where the runs' summaries differ (empty = they agree)."""
    out = []
    if not summaries:
        return out
    base = summaries[0]
    for i, s in enumerate(summaries[1:], 2):
        for name in sorted(set(base) | set(s)):
            a, b = base.get(name), s.get(name)
            if a is None or b is None:
                out.append((name, "present", f"run 1 {'has' if a else 'lacks'} it, run {i} {'has' if b else 'lacks'} it"))
                continue
            for field in a:
                if a[field] != b.get(field):
                    out.append((name, field, f"run 1 {a[field]!r:.120} vs run {i} {b.get(field)!r:.120}"))
    return out


def figures(log, summary):
    """The plain-text figures (one block per fixture): what the study table is built from."""
    lines = []
    v = log["vab"] or {}
    lines.append(f"vab id={v.get('id')} prog={v.get('prog')} note={v.get('note')} tones={v.get('tones')}")
    for d in log.get("vabdump", []):
        lines.append(" ".join([d["what"]] + [f"{k}={x}" for k, x in d.items() if k != "what"]))
    for p in log["pokes"]:
        lines.append("poke " + " ".join(f"{k}={x}" for k, x in p.items()))
    for name, reason in log["drops"]:
        lines.append(f"drop {name}: {reason}")
    for name in log["order"]:
        s = summary[name]
        lines.append(f"\n[{name}] end={s['end']} incomplete={s['incomplete']} dropped={s['dropped']}")
        lines.append("  rets: " + ", ".join(f"{fn}@{t}={v0}" for fn, t, v0 in s["rets"] if fn != "SpuGetKeyStatus"
                                            and not fn.startswith("0x")))
        calls = [c for c in s["calls"] if c[0] in ("SpuGetKeyStatus", "envx")]
        if calls and len(s["calls"]) == len(s["rets"]):
            lines.append("  status: " + ", ".join(f"{c[0]}({c[2]:#x})@{c[1]}={r[2]}" for c, r in zip(s["calls"], s["rets"])
                                                   if c[0] in ("SpuGetKeyStatus", "envx")))
        lines.append("  keys: " + ", ".join(f"{o} {m} t={t}" for o, m, t, _ in s["keys"]))
        lines.append("  eos:  " + ", ".join(f"t={t}:{x}" for t, x in s["eos"]))
        if s["ks"]:
            lines.append("  ks:   " + ", ".join(f"t={t} v{vo}={x} envx={e}" for t, vo, x, e in s["ks"]))
        lines.append("  tick: " + ", ".join(f"t={a}-{b} tbyt={x} half={h} trap={tr} supp={su}" for a, b, x, h, tr, su in s["ticks"]))
        if s.get("voices"):
            lines.append("  voice: " + ", ".join(f"t={t} tk={tk} v{v} vl={vl} vr={vr} pitch={pi} addr={ad}"
                                                  for t, tk, v, vl, vr, pi, ad, _a1, _a2 in s["voices"]))
        for t, tk, addr, old, new, by in s.get("regs", []):
            lines.append(f"  reg: t={t} tk={tk} {addr} {old}->{new} by={by}")
    return "\n".join(lines) + "\n"


# --- the runs --------------------------------------------------------------------------------------------------------------
def one_run(args, plan, out, n):
    """Run Redux once with the fixtures on. (ok, message, parsed fixture log or None, summary or None, problems)."""
    d = rl.under_build(out / f"run{n}", "--out")
    plan_path = rl.checked_destination(d / "plan.lua", "the plan")
    seq_path = rl.checked_destination(d / "fixture.seq", "the SEQ")
    flog = rl.checked_destination(d / "fixture.log", "the fixture log")
    d.mkdir(parents=True, exist_ok=True)
    rl.write_output(plan_path, lua_plan(plan), "the plan")
    seq_path.write_bytes(bytes.fromhex(plan["seq_hex"]))
    if flog.exists():
        flog.unlink()
    env = {"MML_LIBSND_FIXTURE": str(FIXTURE_LUA), "MML_LIBSND_FIXTURE_PLAN": str(plan_path),
           "MML_LIBSND_FIXTURE_LOG": str(flog), "MML_SMOKE_MENU_DWELL": str(args.dwell)}
    ok, msg, probe_text, _bios = rl.run(args.cue, args.elf, args.frames, args.timeout, d, args.redux, extra_env=env)
    problems = []
    if not ok:
        problems.append(msg)
    try:
        plog = rl.parse_log(probe_text)
        problems += [f"probe: {p}" for p in rl.validate_log(plog, need_live=False) if "LIVE" not in p]
    except ValueError as e:
        problems.append(f"probe log: {e}")
    if not flog.is_file():
        return ok, msg, None, None, problems + ["no fixture log was written"]
    try:
        log = parse_fixture_log(flog.read_text(errors="replace"))
    except ValueError as e:
        return ok, msg, None, None, problems + [f"fixture log: {e}"]
    problems += fixture_problems(log, plan["fixtures"])
    return ok, msg, log, {k: summarize(v) for k, v in log["fixtures"].items()}, problems


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--cue", default="build/us/MML.cue")
    ap.add_argument("--elf", default="build/us/main.elf")
    ap.add_argument("--redux", default=str(rl.REDUX))
    ap.add_argument("--out", default=str(DEFAULT_OUT))
    ap.add_argument("--runs", type=int, default=2)
    ap.add_argument("--dwell", type=int, default=2400, help="vsyncs the smoke holds the New Game menu (the fixtures run inside it)")
    ap.add_argument("--frames", type=int, default=30, help="live frames after the stage (the smoke's end)")
    ap.add_argument("--timeout", type=float, default=1500.0)
    ap.add_argument("--scratch", type=lambda s: int(s, 16), default=DEFAULT_SCRATCH)
    ap.add_argument("--settle", type=int, default=30)
    ap.add_argument("--gap", type=int, default=30)
    ap.add_argument("--suppress", type=int, nargs=2, default=(8, 10), metavar=("FROM", "N"))
    ap.add_argument("--alloc", metavar="PATTERN", help="run the allocator fixture e_alloc instead: comma-separated T@CH:NOTE+LEN "
                    "notes (T, LEN in vblanks; channels 0, 2, 3 program 1, channel 1 program 2 of the menu VAB)")
    ap.add_argument("--adsr", metavar="SPEC", help="with --alloc: probe-only poke of comma-separated PROG:ADSR1[:ADSR2] (hex) "
                    "into every tone of those menu VAB programs, restored at the end (a slow attack for rule A)")
    ap.add_argument("--tone", metavar="SPEC", help="with --alloc: probe-only poke of comma-separated PROG:CENTER:FINE (decimal) into "
                    "every tone of those menu VAB programs, restored at the end (the pitch rule)")
    ap.add_argument("--r2", nargs="?", const="", metavar="NAMES", help="run the D9 R2 batch (tools/pc/libsnd_r2.py) instead, "
                    "or the comma-separated fixtures of it named")
    args = ap.parse_args(argv)
    try:
        if not 1 <= args.runs <= 4:
            raise SetupError("--runs must be 1..4")
        if args.dwell < 600:
            raise SetupError("--dwell below 600 vsyncs cannot hold the fixtures")
        out = rl.under_build(Path(args.out), "--out")
        summary_path = rl.checked_destination(out / "summary.json", "the summary")
        figures_path = rl.checked_destination(out / "figures.txt", "the figures")
        if not FIXTURE_LUA.is_file():
            raise SetupError(f"no fixture script: {FIXTURE_LUA}")
        plan = build_plan(resolve(smoke.elf_symbols(Path(args.elf))), args.scratch, args.settle, args.gap, tuple(args.suppress),
                          alloc=parse_alloc(args.alloc) if args.alloc else None,
                          adsr=parse_adsr(args.adsr) if args.adsr else None,
                          tone=parse_tone(args.tone) if args.tone else None,
                          r2=None if args.r2 is None else [n for n in args.r2.split(",") if n])
        out.mkdir(parents=True, exist_ok=True)
        results = []
        for n in range(1, args.runs + 1):
            ok, msg, log, summ, problems = one_run(args, plan, out, n)
            print(f"redux_libsnd_fixtures: run {n}: {msg}")
            for p in problems:
                print(f"redux_libsnd_fixtures: run {n}: {p}", file=sys.stderr)
            results.append((log, summ, problems))
    except (SetupError, smoke.SetupError) as e:
        print(f"redux_libsnd_fixtures: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        return 128 + e.signum
    if any(log is None for log, _, _ in results):
        return 1
    diffs = compare([s for _, s, _ in results])
    doc = {"probe_only": True, "seq_bytes": plan["seq_len"], "scratch": f"{plan['scratch']:#x}", "drops": plan["drops"],
           "vab": results[0][0]["vab"], "pokes": results[0][0]["pokes"], "runs": len(results),
           "agree": not diffs, "differences": [list(d) for d in diffs],
           "problems": [p for _, _, ps in results for p in ps], "fixtures": results[0][1]}
    rl.write_output(summary_path, json.dumps(doc, indent=1) + "\n", "the summary")
    text = figures(results[0][0], results[0][1])
    text += f"\nruns={len(results)} agree={'yes' if not diffs else 'no'}\n" + "".join(f"diff {a} {b}: {c}\n" for a, b, c in diffs)
    rl.write_output(figures_path, text, "the figures")
    print(f"redux_libsnd_fixtures: {len(results)} run(s), {'agree' if not diffs else f'{len(diffs)} difference(s)'}; {figures_path}")
    return 0 if not diffs and not any(ps for _, _, ps in results) else 1


if __name__ == "__main__":
    sys.exit(main())
