#!/usr/bin/env python3
"""The Redux side of the same-moment frame comparison (docs/pc-port.md, "Same-moment frames"; M7 task 17).

    .venv/bin/python tools/pc/redux_frame.py [--moments config/pc_frame_moments.yaml] [--only NAME ...] [--runs 2]
                                             [--cue build/us/MML.cue] [--elf build/us/main.elf] [--exe build/us/ROCK_NEO.EXE]
                                             [--timeout 600] [--out build/pc/frame] [--redux PATH] [--log FILE]

Boots the disc in PCSX-Redux (redux/boot_smoke.lua with MML_SMOKE_NO_INPUT=1: headless, `-interpreter -softgpu`, no pad input of the
smoke's own; the optional `press:` list of the moments file is the only input, pressed by the probe at game events: docs/pc-port.md,
"Scripted input") with redux/frame_probe.lua loaded through MML_SMOKE_PROBE. The probe stops the game at each moment of the list and
reads the display area as Redux's software GPU shows it (PCSX.GPU.takeScreenShot()). A moment is named by game events both sides see,
never by a vblank number: `pass:P` is the P-th arrival at the top of the game's frame loop (counted from 1 since the first entry of
`main`), `cd:N+K` the K-th arrival after the N-th entry of Cd_request_finish (the list is `config/pc_frame_moments.yaml`: name, spec,
what it is). The loop top is func_80011C90 + 0x58, checked here against the built EXE (`lbu $v1, 0($s2)` after the `addiu $s1` that ends
the set-up): the address of the instruction `PC_HOOK(frame)` marks in the C.

Result: `build/pc/frame/redux.json` (schema `SCHEMA` below: the Redux commit, the ELF's SHA-1, per moment the game's state words at the
moment, the display area's size and depth, the SHA-1 of its RGB bytes) and `build/pc/frame/redux/<name>.png` (the picture as 8-bit RGB,
each 5-bit channel c expanded to (c << 3) | (c >> 2), the mask bit ignored: the conversion `src/pc/gpu/display.c` makes, so the two sides
compare in RGB). The runs (default 2, never fewer: `--runs 1` is a setup error) must agree byte for byte: Redux (BIOS not recorded, probably SCPH-7001) is
deterministic at these moments, so a difference is a failure of the comparison's premise, and a reference no two boots agreed on is never
written. `frame_run.py` refuses a redux.json that does not say `runs` >= 2 and `run_to_run_identical`. `tools/pc/frame_run.py` (`make pc-frame`) runs the PC side and compares. The pictures are game
output: they stay under build/ and are never committed.

Everything the tool writes stays under build/ (an outside path, or one with a symbolic link in any existing component from build/ down,
build/ itself included, is a setup error, checked with lstat before Redux starts); Redux
runs under `nice -n 10` in a process group of its own with a wall-clock timeout per run.

Exit status: 0 PASS, 1 FAIL (the smoke or the probe failed, a moment never came, a log malformed or incomplete, the runs differ), 2 setup
error (no Redux, disc image, ELF or EXE; a symbol or the loop top missing; a malformed moments list; an output outside build/), 128+n a
terminating signal n.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import stat
import struct
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import psxexe  # noqa: E402
import redux_libcd  # noqa: E402
import redux_otmap  # noqa: E402
import redux_vram  # noqa: E402
import smoke  # noqa: E402
import yaml  # noqa: E402

SetupError = redux_otmap.SetupError

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "frame_probe.lua"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "frame"
SCRATCH_PARENT = BUILD / "pc" / "frame-work"
MOMENTS_FILE = ROOT / "config" / "pc_frame_moments.yaml"
SCHEMA = 1
MIN_RUNS = 2                     # boots that must agree before a reference is written (and `frame_run.py` consumes one)

# The probe's names -> ELF symbols (default splat names). func_80011C90 is `main`; D_80098934 the word that holds the current display
# buffer (GameDB address), which both sides print at a moment.
PROBE_SYMBOLS = {
    "Game_stage": "Game_stage",
    "Main_entry": "func_80011C90",
    "Cd_request_finish": "Cd_request_finish",
    "Frame_buf": "D_80098934",
}
TRACE_SYMBOLS = ("VSync", "DrawSync", "PutDispEnv", "DrawOTag", "CdControl", "CdControlB", "Cd_ready_cb_ring", "Cd_ready_cb_buffer",
                 "Cd_sync_cb", "func_8001BB4C",
                 "Cd_state", "D_80098828", "D_80098A98", "D_80098AB8")    # the calls and the loader's words the pass trace counts (redux/frame_probe.lua, TRACE_CALLS)
LIVE_FRAMES = 1_000_000           # the smoke's own end of a run (450 live frames by default) is out of the way: the probe ends the run, a moment as late as the
                                  # door scene (about 2,200 vsyncs after the stage's chunk is in) would otherwise never come
LOOP_TOP_OFFSET = 0x58            # .L80011CE8 - func_80011C90: the frame loop's first instruction, where PC_HOOK(frame) stands
LBU_V1_0_S2 = 0x92430000          # lbu $v1, 0($s2): the loop top's instruction
ADDIU_S1_S1 = 0x26310000          # addiu $s1, $s1, imm: the instruction before it (upper 16 bits)

BUTTONS = ("SELECT", "START", "UP", "RIGHT", "DOWN", "LEFT", "L1", "L2", "R1", "R2", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE")
DEFAULT_HOLD = 6                  # passes, pc_game --press's default (src/pc/runtime/pad_script.h)
MIN_REDUX_HOLD = 4                # passes; the Redux comparison's shortest hold (redux/frame_probe.lua MIN_HOLD): a pass takes at least one
                                  # vsync and the smoke's pad use is never shorter than four frames. pc_game --press alone accepts 1.
MAX_PRESSES = 32
MAX_HOLD = 1000000

NAME_RE = re.compile(r"[a-z0-9][a-z0-9-]{0,39}$")
PASS_RE = re.compile(r"pass:([1-9][0-9]{0,9})$")
CD_RE = re.compile(r"cd:([1-9][0-9]{0,9})\+([1-9][0-9]{0,9})$")


# --- moments ------------------------------------------------------------------------------------------------------------

def valid_spec(spec):
    """True for `pass:P` / `cd:N+K` (digits only, each at least 1, at most 2^31 - 1: the PC's own parser's rule)."""
    m = PASS_RE.fullmatch(spec) or CD_RE.fullmatch(spec)
    return bool(m) and all(int(g) <= 0x7FFFFFFF for g in m.groups())


def load_moments(path=MOMENTS_FILE):
    """[{name, spec, what}] from the moments list; a malformed list is a SetupError. Names are file-name safe and unique, specs valid
    and unique (two names for one moment would compare the same frame twice)."""
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"{path}: {e}") from e
    if not isinstance(doc, dict) or not isinstance(doc.get("moments"), list) or not doc["moments"]:
        raise SetupError(f"{path}: no `moments:` list")
    out, names, specs = [], set(), set()
    for i, e in enumerate(doc["moments"], 1):
        if not isinstance(e, dict) or set(e) - {"name", "spec", "what"} or not {"name", "spec", "what"} <= set(e):
            raise SetupError(f"{path}: moment {i} needs exactly name, spec and what")
        name, spec, what = e["name"], e["spec"], e["what"]
        if not isinstance(name, str) or not NAME_RE.fullmatch(name):
            raise SetupError(f"{path}: moment {i}: the name {name!r} is not lower-case letters, digits and '-'")
        if not isinstance(spec, str) or not valid_spec(spec):
            raise SetupError(f"{path}: moment {name}: the spec {spec!r} is not pass:P or cd:N+K with counts of at least 1")
        if not isinstance(what, str) or not what.strip():
            raise SetupError(f"{path}: moment {name}: no description")
        if name in names or spec in specs:
            raise SetupError(f"{path}: moment {name}: the name or the spec {spec} is listed twice")
        names.add(name)
        specs.add(spec)
        out.append({"name": name, "spec": spec, "what": what.strip()})
    return out


def load_presses(path=MOMENTS_FILE):
    """[{spec, button, hold}] from the optional `press:` list of the moments file (scripted pad input at game events: both sides press the
    same button at the same moment and release it `hold` loop tops later; docs/pc-port.md, "Scripted input"). `button` is one name or names
    joined by '+' (kept in BUTTONS' order, each once: the text both sides print in their press lines; any chord of the 14 is accepted, no
    length limit), `hold` a count of passes (default DEFAULT_HOLD, at least MIN_REDUX_HOLD: the pad is never shown a tap shorter than four
    frames; a shorter hold is for `pc_game --press` by hand only). No list: no input at all. A malformed list is a SetupError."""
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"{path}: {e}") from e
    raw = doc.get("press", []) if isinstance(doc, dict) else []
    if raw is None:
        raw = []
    if not isinstance(raw, list) or len(raw) > MAX_PRESSES:
        raise SetupError(f"{path}: `press:` must be a list of at most {MAX_PRESSES} entries")
    out = []
    for i, e in enumerate(raw, 1):
        if not isinstance(e, dict) or set(e) - {"spec", "button", "hold"} or not {"spec", "button"} <= set(e):
            raise SetupError(f"{path}: press {i} needs spec and button (and optionally hold)")
        spec, button, hold = e["spec"], e["button"], e.get("hold", DEFAULT_HOLD)
        if not isinstance(spec, str) or not valid_spec(spec):
            raise SetupError(f"{path}: press {i}: the spec {spec!r} is not pass:P or cd:N+K with counts of at least 1")
        if not isinstance(button, str) or not button.split("+") or not all(b in BUTTONS for b in button.split("+")):
            raise SetupError(f"{path}: press {i}: {button!r} is not button names ({' '.join(BUTTONS)}) joined by '+'")
        if not isinstance(hold, int) or isinstance(hold, bool) or not MIN_REDUX_HOLD <= hold <= MAX_HOLD:
            raise SetupError(f"{path}: press {i}: the hold must be a count of passes in {MIN_REDUX_HOLD}..{MAX_HOLD} "
                             f"(the Redux pad needs at least four frames; shorter holds are for pc_game --press by hand)")
        names = set(button.split("+"))
        out.append({"spec": spec, "button": "+".join(b for b in BUTTONS if b in names), "hold": hold})
    return out


def press_env(presses):
    """The probe's MML_FRAME_PRESS text: `MOMENT|BUTTON[+BUTTON...]|HOLD`, ';'-separated."""
    return ";".join(f"{p['spec']}|{p['button']}|{p['hold']}" for p in presses)


def press_args(presses):
    """pc_game's arguments for the same presses: `--press MOMENT BUTTON[+BUTTON...],HOLD` for each."""
    return [w for p in presses for w in ("--press", p["spec"], f"{p['button']},{p['hold']}")]


def select_moments(moments, only):
    """The moments named by --only, in list order; an unknown name is a SetupError."""
    if not only:
        return list(moments)
    known = {m["name"] for m in moments}
    bad = [n for n in only if n not in known]
    if bad:
        raise SetupError("no such moment: " + ", ".join(bad) + " (listed: " + ", ".join(sorted(known)) + ")")
    return [m for m in moments if m["name"] in only]


# --- the picture --------------------------------------------------------------------------------------------------------

def expand_1555(data, w, h):
    """The screenshot's 16 bpp bytes (little-endian halfwords, mask bit in bit 15) as RGB bytes: each 5-bit channel c -> (c << 3) | (c >> 2)."""
    if len(data) != w * h * 2:
        raise ValueError(f"{len(data)} bytes for a {w}x{h} 16 bpp picture")
    out = bytearray(w * h * 3)
    lut = [(c << 3) | (c >> 2) for c in range(32)]
    for i in range(w * h):
        v = data[2 * i] | (data[2 * i + 1] << 8)
        out[3 * i], out[3 * i + 1], out[3 * i + 2] = lut[v & 31], lut[(v >> 5) & 31], lut[(v >> 10) & 31]
    return bytes(out)


def to_rgb(data, w, h, bpp, off=0):
    """RGB bytes of the probe's raw screenshot: 16 -> expand_1555, 24 -> the bytes as they are (R, G, B in memory order); all zero when the
    display is off (`off` 1), as the PC's pc_display_rgb makes a blanked display (the picture a screen shows)."""
    if off:
        return bytes(w * h * 3)
    if bpp == 16:
        return expand_1555(data, w, h)
    if bpp == 24:
        if len(data) != w * h * 3:
            raise ValueError(f"{len(data)} bytes for a {w}x{h} 24 bpp picture")
        return bytes(data)
    raise ValueError(f"unknown depth {bpp}")


def png_bytes(w, h, rgb):
    """An 8-bit RGB PNG (filter 0 on every row, one zlib stream)."""
    if len(rgb) != w * h * 3:
        raise ValueError("the RGB size does not match the picture")
    raw = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def read_png(data):
    """(w, h, rgb bytes) of an 8-bit RGB non-interlaced PNG whose rows all use filter 0 (what `pc_game` and `png_bytes` write); anything
    else, or a bad CRC, is a ValueError."""
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    pos, ihdr, idat, ended = 8, None, [], False
    while pos + 12 <= len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if len(body) != n or pos + 12 + n > len(data):
            raise ValueError("a chunk runs past the end of the file")
        crc = struct.unpack(">I", data[pos + 8 + n:pos + 12 + n])[0]
        if crc != zlib.crc32(kind + body) & 0xFFFFFFFF:
            raise ValueError(f"bad CRC in {kind.decode('latin1')}")
        if kind == b"IHDR":
            ihdr = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat.append(body)
        elif kind == b"IEND":
            ended = True
            break
        pos += 12 + n
    if ihdr is None or not ended:
        raise ValueError("no IHDR or no IEND")
    w, h, depth, ctype, comp, filt, interlace = ihdr
    if (depth, ctype, comp, filt, interlace) != (8, 2, 0, 0, 0):
        raise ValueError("not an 8-bit RGB non-interlaced PNG")
    raw = zlib.decompress(b"".join(idat))
    stride = w * 3 + 1
    if len(raw) != stride * h:
        raise ValueError("the pixel data does not match the size")
    rows = []
    for y in range(h):
        if raw[y * stride] != 0:
            raise ValueError("a row uses a filter other than 0")
        rows.append(raw[y * stride + 1:(y + 1) * stride])
    return w, h, b"".join(rows)


def publish_bytes(path, data, what):
    """Publishes `data` as `path` all or nothing (redux_libcd.publish_output_file's rules for bytes: the target a plain file with one
    hard link or missing, a fresh exclusive temporary beside it, fsync, rename)."""
    path = checked_destination(path, what)          # the lexical components under build/ are checked here too, whoever called
    tmp = None
    try:
        fd, tmp = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=path.parent)
        try:
            os.fchmod(fd, 0o644)
            view = memoryview(data)
            while view:
                view = view[os.write(fd, view):]
            os.fsync(fd)
        finally:
            os.close(fd)
        os.replace(tmp, path)
        tmp = None
    except OSError as e:
        raise SetupError(f"{what} {path}: {e.strerror or e}") from e
    finally:
        if tmp is not None:
            try:
                os.unlink(tmp)
            except OSError:
                pass


# --- the probe's log ----------------------------------------------------------------------------------------------------

HEX8 = r"0x[0-9a-f]{8}"
MOMENT_LINE_RE = re.compile(
    rf"moment (?P<k>\d+) (?P<spec>\S+) pass=(?P<pass>\d+) cd=(?P<cd>\d+) since=(?P<since>\d+) frame=(?P<frame>\d+) stage=(?P<stage>-?\d+) "
    rf"window=(?P<window>{HEX8}) buf=(?P<buf>\d+) counter=(?P<counter>\d+) db=(?P<db>{HEX8}) off=(?P<off>[01]) sx=(?P<sx>\d+) "
    rf"sy=(?P<sy>\d+) mode=(?P<mode>\d+) w=(?P<w>\d+) h=(?P<h>\d+) "
    rf"bpp=(?P<bpp>\d+) bytes=(?P<bytes>\d+)$")
PRESS_LINE_RE = re.compile(
    rf"press (?P<k>\d+) (?P<spec>\S+) (?P<buttons>\S+) (?P<what>down|up) pass=(?P<pass>\d+) cd=(?P<cd>\d+) since=(?P<since>\d+) "
    rf"frame=(?P<frame>\d+) stage=(?P<stage>-?\d+) window=(?P<window>{HEX8})$")
LINE_RES = {
    "frame": re.compile(r"frame (?P<version>\d+)$"),
    "error": re.compile(r"error (?P<k>\d+) (?P<text>.+)$"),
    "end": re.compile(r"end errors=(?P<errors>\d+) moments=(?P<moments>\d+)$"),
}


def parse_log(text):
    """The probe's log -> {'version', 'moments': [{k, spec, pass, cd, since, frame, stage, window, buf, counter, db, off, sx, sy, mode, w, h, bpp, bytes}],
    'errors': [text], 'end': {...}|None, 'after_end': bool}. A line that is not in the format is a ValueError naming it."""
    out = {"version": None, "moments": [], "presses": [], "errors": [], "end": None, "after_end": False}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        word = line.split(None, 1)[0]
        regex = MOMENT_LINE_RE if word == "moment" else PRESS_LINE_RE if word == "press" else LINE_RES.get(word, re.compile("(?!)"))
        m = regex.match(line)
        if not m:
            raise ValueError(f"line {n}: not a frame-probe line: {line[:140]!r}")
        d = m.groupdict()
        if out["end"] is not None:
            out["after_end"] = True
        if word == "frame":
            out["version"] = int(d["version"])
        elif word == "moment":
            rec = {k: (int(v, 16) if k in ("window", "db") else int(v) if k != "spec" else v) for k, v in d.items()}
            out["moments"].append(rec)
        elif word == "press":
            ints = ("k", "pass", "cd", "since", "frame", "stage")
            rec = {k: (int(v, 16) if k == "window" else int(v) if k in ints else v) for k, v in d.items()}
            out["presses"].append(rec)
        elif word == "error":
            out["errors"].append(d["text"])
        else:
            out["end"] = {"errors": int(d["errors"]), "moments": int(d["moments"])}
    if out["version"] != 1:
        raise ValueError("no `frame 1` header line (an empty or foreign log)")
    return out


def press_event_problems(events, presses, reached):
    """[problem, ...] for the observed press events (the parsed `press` lines of a probe log, or the `press_events` of a redux.json: k,
    what, pass, cd, since, and for a log line also spec and buttons) against the asked `presses` ([{spec, button, hold}]); the one check
    the log validation and the reference consumer share. Structure: every record is of a press in the list (and, where it names them, of
    its spec and buttons); every press went down exactly once (so a list asked for and an empty observation is a problem for each
    press); a release follows its own down and comes once. Timing: a down record's own counters satisfy its spec (`pass:P` at pass P,
    `cd:N+K` at cd N since K), the release is at the down pass + hold, and a press whose release was due at or before `reached` (the
    last pass the run is known to have reached) was released."""
    out, downs, ups = [], {}, {}
    for r in events:
        k = r["k"]
        if not 1 <= k <= len(presses):
            out.append(f"press {k} is not in the list")
            continue
        want = presses[k - 1]
        if "spec" in r and (r["spec"] != want["spec"] or r["buttons"] != want["button"]):
            out.append(f"press {k} is {r['spec']} {r['buttons']}, expected {want['spec']} {want['button']}")
        if r["what"] == "down":
            if k in downs:
                out.append(f"press {k} went down twice")
                continue
            downs[k] = r
            m = PASS_RE.fullmatch(want["spec"])
            if m:
                ok = r["pass"] == int(m.group(1))
            else:
                n, kk = map(int, CD_RE.fullmatch(want["spec"]).groups())
                ok = r["cd"] == n and r["since"] == kk
            if not ok:
                out.append(f"press {k} went down at pass {r['pass']} (cd {r['cd']}+{r['since']}), not at its moment {want['spec']}")
        elif k not in downs:
            out.append(f"press {k} came up before it went down")
        elif k in ups:
            out.append(f"press {k} came up twice")
        else:
            ups[k] = r
    for k, want in enumerate(presses, 1):
        if k not in downs:
            out.append(f"press {k} ({want['spec']} {want['button']}) never went down: its moment was not reached")
    for k, u in ups.items():
        d = downs[k]
        if u["pass"] != d["pass"] + presses[k - 1]["hold"]:
            out.append(f"press {k} went down at pass {d['pass']} and came up at pass {u['pass']}, "
                       f"not hold {presses[k - 1]['hold']} passes later")
    for k, d in downs.items():
        due = d["pass"] + presses[k - 1]["hold"]
        if k not in ups and due <= reached:
            out.append(f"press {k} was not released at pass {due} although the run reached pass {reached}")
    return out


def reached_pass(log):
    """The last pass a parsed log shows the run reached: the largest `pass` of its moment and press lines (0 for none)."""
    return max([r["pass"] for r in log["moments"]] + [r["pass"] for r in log["presses"]], default=0)


def validate_log(log, moments, presses=()):
    """[problem, ...]: why a parsed log cannot be a finished, clean measurement of `moments` with the scripted `presses` (empty = fine):
    every press must have gone down (once) at its own spec with its own buttons, no press that was not asked for, and a release only
    after its press, in time (`press_event_problems`)."""
    out = press_event_problems(log["presses"], presses, reached_pass(log))
    end = log["end"]
    if end is None:
        out.append("no `end` line: the probe's final dump was never written (cut-off run, or the log could not be written)")
    elif log["after_end"]:
        out.append("lines after the `end` line")
    if log["errors"] or (end and end["errors"]):
        n = end["errors"] if end else len(log["errors"])
        out.append(f"the probe recorded {n} error(s): " + "; ".join(log["errors"] or ["(texts missing)"]))
    got = {m["k"]: m for m in log["moments"]}
    if len(got) != len(log["moments"]):
        out.append("a moment is listed twice")
    for k, m in enumerate(moments, 1):
        rec = got.get(k)
        if rec is None:
            out.append(f"moment {m['name']} ({m['spec']}) was never reached")
        elif rec["spec"] != m["spec"]:
            out.append(f"moment {k} is {rec['spec']}, expected {m['spec']}")
    extra = sorted(set(got) - set(range(1, len(moments) + 1)))
    if extra:
        out.append(f"moments {extra} are not in the list")
    if end and end["moments"] != len(log["moments"]):
        out.append(f"the `end` line counts {end['moments']} moment(s), the log holds {len(log['moments'])}")
    for rec in log["moments"]:
        bytes_per_px = {16: 2, 24: 3}.get(rec["bpp"])
        if bytes_per_px is None or rec["bytes"] != rec["w"] * rec["h"] * bytes_per_px or rec["w"] == 0 or rec["h"] == 0:
            out.append(f"moment {rec['k']}: {rec['w']}x{rec['h']} at {rec['bpp']} bpp with {rec['bytes']} bytes is not a picture")
    return out


TRACE_TOP_RE = re.compile(r"T (?P<pass>\d+) cd=(?P<cd>\d+) since=(?P<since>\d+) ")
TRACE_END_RE = re.compile(r"E lines=(?P<lines>\d+) tops=(?P<tops>\d+) cds=(?P<cds>\d+) pass=(?P<pass>\d+)$")


def validate_trace(text, stop=None, min_pass=0):
    """[problem, ...]: why `text` (a pass trace of redux/frame_probe.lua or tools/pc/frametrace_gdb.py) is not a whole trace (empty = fine).
    A whole trace ends with exactly one completion marker `E lines=L tops=T cds=C pass=P` whose counters are the file's own (every other
    line, the `T` lines, the `C` lines, the last pass); its `T` lines are the passes 1, 2, ... in order, and each one's `cd=` is the number
    of `C` lines before it. `stop` ({pass, cd, since}: a moment record of the probe's log) must be one of the passes, with that `cd` and
    `since`; `min_pass`: the trace must reach at least that pass."""
    out = []
    lines = text.splitlines()
    if not lines:
        return ["the trace is empty"]
    ends = [i for i, l in enumerate(lines) if l.startswith("E ")]
    if not ends:
        return ["no completion marker (`E lines=.. tops=.. cds=.. pass=..`): a cut-off or unwritten trace"]
    if len(ends) > 1 or ends[0] != len(lines) - 1:
        return ["the completion marker is not the last line, or there are several"]
    m = TRACE_END_RE.match(lines[-1])
    if not m:
        return [f"malformed completion marker: {lines[-1][:80]!r}"]
    body = lines[:-1]
    tops = cds = last = 0
    at_stop = None
    for n, line in enumerate(body, 1):
        if line.startswith("C "):
            cds += 1
        elif line.startswith("T "):
            t = TRACE_TOP_RE.match(line)
            if not t:
                return [f"line {n}: malformed pass line {line[:80]!r}"]
            tops += 1
            p, cd = int(t["pass"]), int(t["cd"])
            if p != tops:
                return [f"line {n}: pass {p} where pass {tops} was expected (a gap or a repeat)"]
            if cd != cds:
                out.append(f"line {n}: pass {p} says cd={cd}, {cds} `C` line(s) came before it")
            if stop is not None and p == stop["pass"]:
                at_stop = t
            last = p
    for key, have in (("lines", len(body)), ("tops", tops), ("cds", cds), ("pass", last)):
        if int(m[key]) != have:
            out.append(f"the marker counts {key}={m[key]}, the file has {have}")
    if last < min_pass:
        out.append(f"the trace reaches pass {last}, not the {min_pass} asked for")
    if stop is not None:
        if at_stop is None:
            out.append(f"the trace has no pass {stop['pass']} (the stopping moment)")
        elif (int(at_stop["cd"]), int(at_stop["since"])) != (stop["cd"], stop["since"]):
            out.append(f"pass {stop['pass']} says cd={at_stop['cd']} since={at_stop['since']}, the moment says cd={stop['cd']} since={stop['since']}")
    return out


# --- the result file ----------------------------------------------------------------------------------------------------

def build_json(moments, records, rgbs, redux_commit, elf_sha1, runs, presses=(), press_events=(), bios="?"):
    """The dict written as redux.json; `runs` is the number of boots that agreed, at least MIN_RUNS (a reference nobody cross-checked
    is not written). Schema (SCHEMA = 1):
        schema: 1, side: "redux"
        redux: {commit, mode: "-interpreter -softgpu", bios (what Redux's start-up lines say it loaded, "?" if none), runs,
                run_to_run_identical: true}
        elf_sha1: SHA-1 of build/us/main.elf (the symbols the probe was placed with)
        presses: [{spec, button, hold}] the scripted pad input of the run (the moments file's `press:` list; [] = no input); frame_run.py
                 refuses a reference whose presses are not the ones the PC is given
        press_events: [{k, what: "down"|"up", pass, cd, since}] what the probe observed: the loop top (Redux's own pass number, the CD
                 request count and the tops since it) at which press k went down and came up; frame_run.py compares the PC's events
                 with them
        moments: [{name, spec, what, pass, cd, since, frame, stage, window: "0x..", buf, counter, db: "0x..", off, sx, sy, mode, w, h, bpp,
                   rgb_sha1, png}]
    `off`, `sx`, `sy`, `mode` are what the game commanded through the GP1 port (display off, start, mode bits 0-6); the picture is black
    when `off` is 1 (the screenshot reads VRAM whatever the display state).
    """
    if runs < MIN_RUNS:
        raise ValueError(f"{runs} run(s): a reference needs {MIN_RUNS} that agree")
    out = []
    for m, rec, rgb in zip(moments, records, rgbs):
        out.append({"name": m["name"], "spec": m["spec"], "what": m["what"], "pass": rec["pass"], "cd": rec["cd"], "since": rec["since"],
                    "frame": rec["frame"], "stage": rec["stage"], "window": f"0x{rec['window']:08x}", "buf": rec["buf"],
                    "counter": rec["counter"], "db": f"0x{rec['db']:08x}", "off": rec["off"], "sx": rec["sx"], "sy": rec["sy"],
                    "mode": rec["mode"], "w": rec["w"], "h": rec["h"], "bpp": rec["bpp"],
                    "rgb_sha1": hashlib.sha1(rgb).hexdigest(), "png": f"redux/{m['name']}.png"})
    return {"schema": SCHEMA, "side": "redux",
            "redux": {"commit": redux_commit, "mode": "-interpreter -softgpu", "bios": bios, "runs": runs,
                      "run_to_run_identical": True},
            "elf_sha1": elf_sha1, "presses": [dict(p) for p in presses], "press_events": [dict(e) for e in press_events], "moments": out}


# --- running ------------------------------------------------------------------------------------------------------------

under_build = redux_otmap.under_build


def checked_destination(path, what):
    """redux_otmap's check plus: an existing file is a plain file with exactly one hard link."""
    p = redux_otmap.checked_destination(path, what)
    try:
        redux_libcd.check_output_file(p, what)
    except redux_libcd.SetupError as e:
        raise SetupError(str(e)) from e
    return p


def probe_syms(symbols, exe):
    """{probe name: address} (the ELF's symbols, `Main_gp` = `_gp`, `Loop_top` = Main_entry + 0x58); a missing symbol, or an EXE that
    does not hold the loop top's instruction there, is a SetupError."""
    by_name = {n: a for n, a, _, _ in symbols}
    missing = [e for e in (*PROBE_SYMBOLS.values(), "_gp") if e not in by_name]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    out = {k: by_name[e] for k, e in PROBE_SYMBOLS.items()}
    out["Main_gp"] = by_name["_gp"]
    out["Loop_top"] = out["Main_entry"] + LOOP_TOP_OFFSET
    try:
        data = Path(exe).read_bytes()
        info = psxexe.parse_header(data)
    except (OSError, ValueError) as e:
        raise SetupError(f"{exe}: {e}") from e
    base = info["t_addr"]

    def word(addr):
        off = psxexe.HEADER_SIZE + addr - base
        if addr < base or addr + 4 > base + info["t_size"]:
            raise SetupError(f"{exe}: 0x{addr:08x} is outside the text segment")
        return struct.unpack_from("<I", data, off)[0]

    top = out["Loop_top"]
    if word(top) != LBU_V1_0_S2 or (word(top - 4) & 0xFFFF0000) != ADDIU_S1_S1:
        raise SetupError(f"{exe}: 0x{top:08x} (func_80011C90 + 0x{LOOP_TOP_OFFSET:x}) is not the frame loop's first instruction "
                         f"(lbu $v1, 0($s2) after addiu $s1, $s1, ...)")
    return out


def run_once(index, moments, cue, elf, exe, timeout, out, redux, log=None, grace=5.0, presses=(), trace=None):
    """One boot with the probe. Returns (ok, message, log text, [raw bytes per moment or None], the BIOS Redux says it loaded); the probe's raw log is kept as
    <out>/run<index>.log whatever happens (state words only). `trace`: a file under build/ that gets the probe's pass trace (MML_FRAME_TRACE,
    tools/pc/redux_frametrace.py), kept for a failed run too."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux).resolve()
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf),
                    ("EXE (make)", Path(exe)), ("boot script", SCRIPT), ("probe script", PROBE)):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    out = under_build(out, "--out")
    final_log = checked_destination(out / f"run{index}.log", "the run log")
    final_trace = checked_destination(trace, "the pass trace") if trace else None
    if log:
        log = checked_destination(log, "--log")
    try:
        out.mkdir(parents=True, exist_ok=True)
        parent = under_build(SCRATCH_PARENT, "the scratch directory")
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-frame-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    symbols = smoke.elf_symbols(elf)
    try:
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        probe_syms_path = work / "frame_syms.lua"
        psyms = probe_syms(symbols, exe)
        if trace:
            by_name = {n: a for n, a, _, _ in symbols}
            for name in TRACE_SYMBOLS:
                if name not in by_name:
                    raise SetupError(f"symbol not in the ELF: {name}")
                psyms[name] = by_name[name]
        probe_syms_path.write_text(smoke.syms_lua(psyms))
        raw_dir = work / "raw"
        raw_dir.mkdir()
        result, probe_log = work / "result.txt", work / "frame.log"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_NO_INPUT="1",
                   MML_SMOKE_LIVE_FRAMES=str(LIVE_FRAMES),
                   MML_SMOKE_PROBE=str(PROBE), MML_FRAME_LOG=str(probe_log), MML_FRAME_SYMS=str(probe_syms_path),
                   MML_FRAME_OUT=str(raw_dir), MML_FRAME_MOMENTS=",".join(m["spec"] for m in moments))
        trace_log = work / "trace.log"
        if trace:
            env["MML_FRAME_TRACE"] = str(trace_log)
        else:
            env.pop("MML_FRAME_TRACE", None)
        if presses:
            env["MML_FRAME_PRESS"] = press_env(presses)
        else:
            env.pop("MML_FRAME_PRESS", None)
        for k in ("MML_SMOKE_SHOTS", "MML_SMOKE_MENU_DWELL"):
            env.pop(k, None)
        cmd = smoke.redux_command(redux, cue, SCRIPT, (work / "mc1.mcd", work / "mc2.mcd"))
        cmd.insert(cmd.index("-interpreter") + 1, "-softgpu")
        r = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=log)
        text = result.read_text() if result.is_file() else ""
        log_text = probe_log.read_text() if probe_log.is_file() else ""
        raws = []
        for k in range(1, len(moments) + 1):
            p = raw_dir / f"{k}.raw"
            raws.append(p.read_bytes() if p.is_file() else None)
        trace_missing = bool(trace) and not trace_log.is_file()
        if trace and not trace_missing:
            publish_bytes(final_trace, trace_log.read_bytes(), "the pass trace")
        elif trace_missing:                 # no probe file: an earlier run's trace must not stand in for it
            try:
                final_trace.unlink(missing_ok=True)
            except OSError as e:
                raise SetupError(f"the pass trace {final_trace}: {e.strerror or e}") from e
        publish_bytes(final_log, log_text.encode(), "the run log")          # kept for a failed run too: it is the diagnostic
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res = smoke.parse_result(text)
    if trace_missing and not r.exception and not r.timed_out:
        return False, "the probe wrote no pass trace file", log_text, raws, r.bios
    if r.exception:
        return False, f"Redux reported a CPU exception: {r.exception.strip()}", log_text, raws, r.bios
    if r.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", log_text, raws, r.bios
    if res["kind"] != "PASS" or r.returncode != 0 or "frame-probe" not in text:
        return False, f"the run did not end by the probe: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, raws, r.bios
    return True, f"all moments taken ({text.strip()}) [{r.seconds:.0f} s] ({smoke.bios_text(r.bios)})", log_text, raws, r.bios


def sha1_of(path):
    return hashlib.sha1(Path(path).read_bytes()).hexdigest()


def fail(msg):
    print(f"redux-frame: FAIL ({msg})")
    return 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--moments", default=str(MOMENTS_FILE), help="the moments list (default config/pc_frame_moments.yaml)")
    ap.add_argument("--only", action="append", default=[], metavar="NAME", help="only this moment (repeatable)")
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--exe", default=str(ROOT / "build/us/ROCK_NEO.EXE"), help="the EXE the loop-top check reads")
    ap.add_argument("--runs", type=int, default=MIN_RUNS, help=f"boots, which must agree byte for byte (default and minimum {MIN_RUNS})")
    ap.add_argument("--timeout", type=float, default=600.0, help="wall-clock seconds per run")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="redux.json, the pictures and the run logs (default build/pc/frame; under build/)")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--grace", type=float, default=5.0)
    args = ap.parse_args(argv)
    if args.runs < MIN_RUNS:
        print(f"redux_frame: --runs must be >= {MIN_RUNS}: the reference is only trusted when two boots agree byte for byte", file=sys.stderr)
        return 2
    try:
        with smoke.terminate_guard() as guard:
            moments = select_moments(load_moments(args.moments), args.only)
            presses = load_presses(args.moments)
            out = under_build(args.out, "--out")
            json_path = checked_destination(out / "redux.json", "the result file")
            pngs = {m["name"]: checked_destination(out / "redux" / f"{m['name']}.png", "a picture") for m in moments}
            for k in range(1, args.runs + 1):            # every destination is checked before the first Redux process starts
                checked_destination(out / f"run{k}.log", "the run log")
            if args.log:
                checked_destination(args.log, "--log")
            try:
                (out / "redux").mkdir(parents=True, exist_ok=True)
            except OSError as e:
                raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
            # an earlier result is stale from here on: a failed run leaves no redux.json for `make pc-frame` to pick up
            try:
                json_path.unlink(missing_ok=True)
            except OSError as e:
                raise SetupError(f"{json_path}: {e.strerror or e}") from e
            runs, bioses = [], []
            for k in range(1, args.runs + 1):
                ok, msg, text, raws, bios = run_once(k, moments, args.cue, args.elf, args.exe, args.timeout, out, args.redux, args.log,
                                               args.grace, presses)
                guard.check()
                print(f"== run {k}: {msg}")
                bioses.append(bios)
                _, why = smoke.common_bios(bioses)
                if why:
                    return fail(f"run {k}: {why} (pictures of different BIOSes are not one reference)")
                try:
                    log = parse_log(text)
                except ValueError as e:
                    print(f"redux_frame: malformed probe log: {e} (raw log: {out / f'run{k}.log'})", file=sys.stderr)
                    return fail(f"run {k}: malformed probe log")
                if not ok:
                    return fail(f"run {k}: {msg}")
                problems = validate_log(log, moments, presses)
                if problems:
                    for pr in problems:
                        print(f"redux_frame: run {k}: probe log: {pr} (raw log: {out / f'run{k}.log'})", file=sys.stderr)
                    return fail(f"run {k}: probe log: {problems[0]}")
                recs = sorted(log["moments"], key=lambda r: r["k"])
                rgbs = []
                for rec, raw, m in zip(recs, raws, moments):
                    if raw is None or len(raw) != rec["bytes"]:
                        return fail(f"run {k}: moment {m['name']}: the raw picture is missing or not {rec['bytes']} bytes")
                    try:
                        rgbs.append(to_rgb(raw, rec["w"], rec["h"], rec["bpp"], rec["off"]))
                    except ValueError as e:
                        return fail(f"run {k}: moment {m['name']}: {e}")
                runs.append((recs, rgbs, log['presses']))
            for k, (recs, rgbs, prs) in enumerate(runs[1:], 2):
                if prs != runs[0][2]:
                    print(f"run 1 vs run {k}: the scripted presses differ (the tops they went down / came up at)")
                    return fail(f"run 1 and run {k} differ in the scripted presses")
                for m, a, b, ra, rb in zip(moments, runs[0][0], recs, runs[0][1], rgbs):
                    keys = ("pass", "cd", "since", "stage", "window", "buf", "counter", "db", "off", "sx", "sy", "mode", "w", "h", "bpp")
                    diffs = [f"{x} {a[x]} vs {b[x]}" for x in keys if a[x] != b[x]]
                    if ra != rb:
                        diffs.append("the pictures differ")
                    if diffs:
                        print(f"run 1 vs run {k}: moment {m['name']}: " + "; ".join(diffs))
                        return fail(f"run 1 and run {k} differ at moment {m['name']}")
            recs, rgbs, _ = runs[0]
            for m, rec, rgb in zip(moments, recs, rgbs):
                publish_bytes(pngs[m["name"]], png_bytes(rec["w"], rec["h"], rgb), "a picture")
                print(f"moment {m['name']} ({m['spec']}): pass {rec['pass']} cd {rec['cd']}+{rec['since']} stage {rec['stage']} "
                      f"window 0x{rec['window']:08x} buf {rec['buf']} counter {rec['counter']} db 0x{rec['db']:08x}; display "
                      f"{'off' if rec['off'] else 'on'} start {rec['sx']},{rec['sy']} mode {rec['mode']}; {rec['w']}x{rec['h']} {rec['bpp']} bpp")
            events = [{key: r[key] for key in ("k", "what", "pass", "cd", "since")} for r in runs[0][2]]
            doc = build_json(moments, recs, rgbs, redux_vram.redux_version(args.redux), sha1_of(args.elf), args.runs, presses, events,
                             bios=smoke.common_bios(bioses)[0])
            publish_bytes(json_path, (json.dumps(doc, indent=1) + "\n").encode(), "the result file")
            print(f"wrote {json_path}")
            print(f"redux-frame: PASS (moments {len(moments)}, {args.runs} runs, run-to-run identical; "
                  f"{smoke.bios_text(doc['redux']['bios'])})")
            return 0
    except SetupError as e:
        print(f"redux_frame: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_frame: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_frame: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
