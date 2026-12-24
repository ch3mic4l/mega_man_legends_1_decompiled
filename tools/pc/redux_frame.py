#!/usr/bin/env python3
"""The Redux side of the same-moment frame comparison (docs/pc-port.md, "Same-moment frames"; M7 task 17).

    .venv/bin/python tools/pc/redux_frame.py [--moments config/pc_frame_moments.yaml] [--only NAME ...] [--runs 2]
                                             [--cue build/us/MML.cue] [--elf build/us/main.elf] [--exe build/us/ROCK_NEO.EXE]
                                             [--timeout SECONDS] [--out build/pc/frame] [--redux PATH] [--log FILE]
                                             [--program build/pc/pc_game] [--current]

Boots the disc in PCSX-Redux (redux/boot_smoke.lua with MML_SMOKE_NO_INPUT=1: headless, `-interpreter -softgpu`, no pad input of the
smoke's own; the optional `press:` list of the moments file is the only input, pressed by the probe at game events: docs/pc-port.md,
"Scripted input") with redux/frame_probe.lua loaded through MML_SMOKE_PROBE. The probe stops the game at each moment of the list and
reads the display area as Redux's software GPU shows it (PCSX.GPU.takeScreenShot()). A moment is named by game events both sides see,
never by a vblank number: `pass:P` is the P-th arrival at the top of the game's frame loop (counted from 1 since the first entry of
`main`), `cd:N+K` the K-th arrival after the N-th entry of Cd_request_finish (the list is `config/pc_frame_moments.yaml`: name, spec,
what it is). The loop top is Game_run_frame_loop + 0x58, checked here against the built EXE (`lbu $v1, 0($s2)` after the `addiu $s1` that ends
the set-up): the address of the instruction `PC_HOOK(frame)` marks in the C.

Card moments (m7-cardframe1): a moment with `card: NAME` is taken in runs of its own, with the card the `cards:` entry NAME describes in
slot 1 (made on the PC by tools/pc/frame_card.py from a committed press file and a save moment, cached under build/pc/frame/cards/; a
fresh copy per boot, Redux may write it), the card's own `press:` list as the input (the Continue presses), and the smoke's LIVE accepting
any window word (MML_SMOKE_LIVE_ANY_WINDOW: the flight leaves the stage). The moments without a card run first, then each card's.
`--current` only checks: exit 0 when redux.json holds every listed moment and, per card, the SHA-256 of the card the PC makes now (made or
reused) and the card's presses; 1 otherwise (`make pc-frame` then takes a new reference).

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
import pressscript  # noqa: E402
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

# The probe's names -> ELF symbols (splat names or symbols-file names). Game_run_frame_loop is `main`; D_80098934 the word that holds the current display
# buffer (GameDB address), which both sides print at a moment.
PROBE_SYMBOLS = {
    "Game_stage": "Game_stage",
    "Main_entry": "Game_run_frame_loop",
    "Cd_request_finish": "Cd_request_finish",
    "Frame_buf": "D_80098934",
}
TRACE_SYMBOLS = ("VSync", "DrawSync", "PutDispEnv", "DrawOTag", "CdControl", "CdControlB", "Cd_ready_cb_ring", "Cd_ready_cb_buffer",
                 "Cd_sync_cb", "Cd_state_read_chunks",
                 "Cd_state", "Cd_state_ticks", "Cd_result", "Cd_last_status")    # the calls and the loader's words the pass trace counts (redux/frame_probe.lua, TRACE_CALLS)
LIVE_FRAMES = 1_000_000           # the smoke's own end of a run (450 live frames by default) is out of the way: the probe ends the run, a moment as late as the
                                  # door scene (about 2,200 vsyncs after the stage's chunk is in) would otherwise never come
LOOP_TOP_OFFSET = 0x58            # .L80011CE8 - Game_run_frame_loop: the frame loop's first instruction, where PC_HOOK(frame) stands
LBU_V1_0_S2 = 0x92430000          # lbu $v1, 0($s2): the loop top's instruction
ADDIU_S1_S1 = 0x26310000          # addiu $s1, $s1, imm: the instruction before it (upper 16 bits)

BUTTONS = ("SELECT", "START", "UP", "RIGHT", "DOWN", "LEFT", "L1", "L2", "R1", "R2", "TRIANGLE", "CIRCLE", "CROSS", "SQUARE")
DEFAULT_HOLD = 6                  # passes, pc_game --press's default (src/pc/runtime/pad_script.h)
MIN_REDUX_HOLD = pressscript.MIN_REDUX_HOLD  # conservative minimum for inline YAML
MIN_TIMEOUT = 600.0
SECONDS_PER_PASS = 0.12           # budget for long absolute-pass captures at about eight loop tops per second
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
    """[{name, spec, what[, card]}] from the moments list; a malformed list is a SetupError. Names are file-name safe and unique, specs valid
    and unique within one card (two names for one moment would compare the same frame twice). `card: NAME` (optional) names an entry of
    the `cards:` section (load_cards): the moment is taken after Continue from that card, in a run of its own."""
    doc = _read_doc(path)
    if not isinstance(doc, dict) or not isinstance(doc.get("moments"), list) or not doc["moments"]:
        raise SetupError(f"{path}: no `moments:` list")
    out, names, specs = [], set(), set()
    for i, e in enumerate(doc["moments"], 1):
        if not isinstance(e, dict) or set(e) - {"name", "spec", "what", "card"} or not {"name", "spec", "what"} <= set(e):
            raise SetupError(f"{path}: moment {i} needs exactly name, spec and what (and optionally card)")
        name, spec, what, card = e["name"], e["spec"], e["what"], e.get("card")
        if not isinstance(name, str) or not NAME_RE.fullmatch(name):
            raise SetupError(f"{path}: moment {i}: the name {name!r} is not lower-case letters, digits and '-'")
        if not isinstance(spec, str) or not valid_spec(spec):
            raise SetupError(f"{path}: moment {name}: the spec {spec!r} is not pass:P or cd:N+K with counts of at least 1")
        if not isinstance(what, str) or not what.strip():
            raise SetupError(f"{path}: moment {name}: no description")
        if "card" in e and (not isinstance(card, str) or not NAME_RE.fullmatch(card)):
            raise SetupError(f"{path}: moment {name}: the card {card!r} is not a card name (lower-case letters, digits and '-')")
        if name in names or (card, spec) in specs:
            raise SetupError(f"{path}: moment {name}: the name or the spec {spec} is listed twice")
        names.add(name)
        specs.add((card, spec))
        m = {"name": name, "spec": spec, "what": what.strip()}
        if card is not None:
            m["card"] = card
        out.append(m)
    return out


def _read_doc(path):
    try:
        return yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"{path}: {e}") from e


def parse_presses(raw, path, where="press"):
    """[{spec, button, hold}] of one press list (the top-level `press:` or a card's `press:`); see load_presses. A SetupError otherwise."""
    if raw is None:
        raw = []
    if not isinstance(raw, list) or len(raw) > MAX_PRESSES:
        raise SetupError(f"{path}: `{where}:` must be a list of at most {MAX_PRESSES} entries")
    out = []
    for i, e in enumerate(raw, 1):
        if not isinstance(e, dict) or set(e) - {"spec", "button", "hold"} or not {"spec", "button"} <= set(e):
            raise SetupError(f"{path}: {where} {i} needs spec and button (and optionally hold)")
        spec, button, hold = e["spec"], e["button"], e.get("hold", DEFAULT_HOLD)
        if not isinstance(spec, str) or not valid_spec(spec):
            raise SetupError(f"{path}: {where} {i}: the spec {spec!r} is not pass:P or cd:N+K with counts of at least 1")
        if not isinstance(button, str) or not button.split("+") or not all(b in BUTTONS for b in button.split("+")):
            raise SetupError(f"{path}: {where} {i}: {button!r} is not button names ({' '.join(BUTTONS)}) joined by '+'")
        if not isinstance(hold, int) or isinstance(hold, bool) or not MIN_REDUX_HOLD <= hold <= MAX_HOLD:
            raise SetupError(f"{path}: {where} {i}: the hold must be a count of passes in {MIN_REDUX_HOLD}..{MAX_HOLD} "
                             "(inline presses use a four-pass minimum)")
        names = set(button.split("+"))
        out.append({"spec": spec, "button": "+".join(b for b in BUTTONS if b in names), "hold": hold})
    return out


def load_presses(path=MOMENTS_FILE):
    """[{spec, button, hold}] from the optional `press:` list of the moments file (scripted pad input at game events: both sides press the
    same button at the same moment and release it `hold` loop tops later; docs/pc-port.md, "Scripted input"). `button` is one name or names
    joined by '+' (kept in BUTTONS' order, each once: the text both sides print in their press lines; any chord of the 14 is accepted, no
    length limit), `hold` a count of passes (default DEFAULT_HOLD, at least MIN_REDUX_HOLD: the pad is never shown a tap shorter than four
    frames; a shorter hold is for `pc_game --press` by hand only). No list: no input at all. A malformed list is a SetupError. The list is
    the input of the moments without a card; a card's moments have the card's own `press:` list (load_cards)."""
    doc = _read_doc(path)
    return parse_presses(doc.get("press", []) if isinstance(doc, dict) else [], path)


CARD_KEYS = {"what", "press_file", "save_at", "stage", "entry", "pos", "car", "cd_timing", "press", "run_press_file", "release_card"}
CAR_RE = re.compile(r"[0-9]{1,2},[0-9]{1,2}$")      # a card's `car`: pc_game's --save-car STAGE,AREA
POS_RE = re.compile(r"-?[0-9]{1,5}(,-?[0-9]{1,5}){3}$")


def repo_file(value, where, key):
    """The committed file `value` names (a path relative to the repository that exists); a SetupError otherwise."""
    if not isinstance(value, str) or not value or Path(value).is_absolute() or ".." in Path(value).parts:
        raise SetupError(f"{where}: {key} {value!r} is not a path relative to the repository")
    if not (ROOT / value).is_file():
        raise SetupError(f"{where}: the press file {value} does not exist")
    return value


def load_run_presses(value, where):
    """[{spec, button, hold}] of a card's run_press_file (a press script, tools/pc/pressscript.py)."""
    try:
        presses = pressscript.parse_script((ROOT / value).read_text(), min_hold=1)
    except (OSError, UnicodeDecodeError, pressscript.ScriptError) as e:
        raise SetupError(f"{where}: run_press_file {value}: {e}") from e
    return presses


def load_cards(path=MOMENTS_FILE, moments=None):
    """{name: {what, press_file, save_at, stage, entry, pos, car, cd_timing, run_press_file, press}} from the optional `cards:` section (m7-cardframe1): the
    cards the moments with `card:` are taken from, made on the PC by tools/pc/frame_card.py. Per card: `what` (one line), `press_file` (a
    committed press script, relative to the repository, played from power-on: it must exist), `save_at` (`pass:P`, the moment the save is
    written into the card's first file), optional `stage` (0..30), `entry` (0..127), `pos` ("X,Y,Z,ANG", each -32768..32767) forging the
    save (pc_game's --save-stage / --save-entry / --save-pos), optional `car` ("STAGE,AREA", stage 0..30 and area 0..99: --save-car, where the saved
    support car is parked; m7-steady20afix1), optional `cd_timing` (off|cpu: the timing the press file was recorded with;
    default pc_game's), and `press` (the input after power-on with the card in slot 1, pressed on both sides: the Continue presses),
    optionally followed by the presses of `run_press_file` (m7-cardframe2: a committed press script, the route walked after the Continue;
    its presses are appended to `press`, so both sides and redux.json see one list). Alternatively, `release_card` names an earned
    release milestone supplying the save recipe and its dependencies. On a source that has no save, `save_at` adds an unmodified
    save to the milestone replay for this frame card only.
    `moments` (load_moments) checks every `card:` names an entry here and every entry is used. A malformed section is a SetupError."""
    doc = _read_doc(path)
    raw = doc.get("cards", {}) if isinstance(doc, dict) else {}
    if raw is None:
        raw = {}
    if not isinstance(raw, dict):
        raise SetupError(f"{path}: `cards:` must be a mapping of card names to entries")
    out = {}
    for name, e in raw.items():
        where = f"{path}: card {name}"
        if not isinstance(name, str) or not NAME_RE.fullmatch(name):
            raise SetupError(f"{path}: the card name {name!r} is not lower-case letters, digits and '-'")
        if not isinstance(e, dict) or set(e) - CARD_KEYS or not {"what", "press"} <= set(e):
            raise SetupError(f"{where} needs what, press_file, save_at and press, or what, release_card and press")
        if "release_card" not in e and not {"press_file", "save_at"} <= set(e):
            raise SetupError(f"{where} needs what, press_file, save_at and press")
        if not isinstance(e["what"], str) or not e["what"].strip():
            raise SetupError(f"{where}: no description")
        run = e.get("run_press_file")
        run_presses = load_run_presses(repo_file(run, where, "run_press_file"), where) if run is not None else []
        presses = parse_presses(e["press"], path, f"card {name} press") + run_presses
        if len(presses) > pressscript.MAX_PRESSES:
            raise SetupError(f"{where}: more than {pressscript.MAX_PRESSES} presses in one run")
        if "save_at" in e and (not isinstance(e["save_at"], str) or not PASS_RE.fullmatch(e["save_at"]) or not valid_spec(e["save_at"])):
            raise SetupError(f"{where}: save_at {e['save_at']!r} is not pass:P")
        if "release_card" in e:
            source = e["release_card"]
            if (not isinstance(source, str) or not re.fullmatch(r"[a-z][a-z0-9_-]{0,63}", source)
                    or set(e) - {"what", "press", "run_press_file", "release_card", "save_at"}):
                raise SetupError(f"{where}: release_card must name one milestone with no state overrides")
            out[name] = {"what": e["what"].strip(), "release_card": source, "save_at": e.get("save_at"),
                         "run_press_file": run, "press": presses}
            continue
        pf = repo_file(e["press_file"], where, "press_file")
        for key, hi in (("stage", 30), ("entry", 127)):
            v = e.get(key)
            if v is not None and (not isinstance(v, int) or isinstance(v, bool) or not 0 <= v <= hi):
                raise SetupError(f"{where}: {key} {v!r} is not 0..{hi}")
        pos = e.get("pos")
        if pos is not None and (not isinstance(pos, str) or not POS_RE.fullmatch(pos)
                                or not all(-32768 <= int(x) <= 32767 for x in pos.split(","))):
            raise SetupError(f"{where}: pos {pos!r} is not \"X,Y,Z,ANG\" with each in -32768..32767")
        if e.get("cd_timing") not in (None, "off", "cpu"):
            raise SetupError(f"{where}: cd_timing {e['cd_timing']!r} is not off or cpu")
        car = e.get("car")
        if car is not None and (not isinstance(car, str) or not CAR_RE.fullmatch(car) or int(car.split(",")[0]) > 30):
            raise SetupError(f"{where}: car {car!r} is not \"STAGE,AREA\" with a stage of 0..30 and an area of 0..99")
        out[name] = {"what": e["what"].strip(), "press_file": pf, "save_at": e["save_at"], "stage": e.get("stage"),
                     "entry": e.get("entry"), "pos": pos, "cd_timing": e.get("cd_timing"), "run_press_file": run,
                     "press": presses}
        if car is not None:         # only where given (m7-steady20afix1): where the saved support car is parked
            out[name]["car"] = car
    if moments is not None:
        used = {m["card"] for m in moments if m.get("card")}
        missing = sorted(used - set(out))
        if missing:
            raise SetupError(f"{path}: no `cards:` entry for " + ", ".join(missing))
        unused = sorted(set(out) - used)
        if unused:
            raise SetupError(f"{path}: the card(s) " + ", ".join(unused) + " are used by no moment")
    return out


def card_groups(moments):
    """[(card name or None, [moments])]: one run per group, the moments without a card first, then each card in list order."""
    order = [None] + list(dict.fromkeys(m["card"] for m in moments if m.get("card")))
    groups = [(c, [m for m in moments if m.get("card") == c]) for c in order]
    return [(c, ms) for c, ms in groups if ms]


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


def press_event_problems(events, presses, reached, reached_cd=None, *, require_all_presses=False, cd_tops=None):
    """[problem, ...] for the observed press events (the parsed `press` lines of a probe log, or the `press_events` of a redux.json: k,
    what, pass, cd, since, and for a log line also spec and buttons) against the asked `presses` ([{spec, button, hold}]); the one check
    the log validation and the reference consumer share. Structure: every record is of a press in the list (and, where it names them, of
    its spec and buttons); every press due by `reached` (the last observed pass) or `reached_cd` (the last CD/offset) went down
    exactly once. A release follows its down and comes once, at the down pass + hold. Releases due by `reached` must appear.
    `require_all_presses` also requires downs for later triggers (for runs that promise the full input).
    When supplied, `cd_tops` maps each observed CD/offset to its top, so a trigger skipped by a CD finish is allowed."""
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
                if cd_tops is not None:
                    ok = ok and cd_tops.get((n, kk)) == r["pass"]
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
            m = PASS_RE.fullmatch(want["spec"])
            if not require_all_presses:
                if m and int(m.group(1)) > reached:
                    continue
                if not m:
                    phase = tuple(map(int, CD_RE.fullmatch(want["spec"]).groups()))
                    if cd_tops is not None and phase not in cd_tops:
                        continue
                    if cd_tops is None and reached_cd is not None and phase > reached_cd:
                        continue
            out.append(f"press {k} ({want['spec']} {want['button']}) never went down")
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


def validate_log(log, moments, presses=(), *, require_all_presses=False):
    """[problem, ...]: why a parsed log cannot be a finished, clean measurement of `moments` with the scripted `presses` (empty = fine):
    presses due by the observed endpoint must have fired, and all logged events must agree with the script (`press_event_problems`)."""
    records = log["moments"] + log["presses"]
    reached_cd = max(((r["cd"], r["since"]) for r in records), default=None)
    out = press_event_problems(log["presses"], presses, reached_pass(log), reached_cd, require_all_presses=require_all_presses)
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

def build_json(moments, records, rgbs, redux_commit, elf_sha1, runs, presses=(), press_events=(), bios="?", cards=None):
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
                   rgb_sha1, png[, card]}]
        cards: {name: {sha256, presses, press_events}} (only with card moments, m7-cardframe1): per card the SHA-256 of the card bytes
                 its runs had in slot 1 and that run's input and observed events (`presses`/`press_events` above are the input of the
                 moments without a card); frame_run.py refuses a reference taken with other card bytes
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
        if m.get("card"):
            out[-1]["card"] = m["card"]
    doc = {"schema": SCHEMA, "side": "redux",
            "redux": {"commit": redux_commit, "mode": "-interpreter -softgpu", "bios": bios, "runs": runs,
                      "run_to_run_identical": True},
            "elf_sha1": elf_sha1, "presses": [dict(p) for p in presses], "press_events": [dict(e) for e in press_events], "moments": out}
    if cards:
        doc["cards"] = {name: {"sha256": c["sha256"], "presses": [dict(p) for p in c["presses"]],
                               "press_events": [dict(e) for e in c["press_events"]]} for name, c in cards.items()}
    return doc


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


GP_SYMBOL = "_gp"


def probe_syms(symbols, exe):
    """{probe name: address} (the ELF's symbols, `Main_gp` = `_gp`, `Loop_top` = Main_entry + 0x58); a missing symbol, or an EXE that
    does not hold the loop top's instruction there, is a SetupError."""
    by_name = {n: a for n, a, _, _ in symbols}
    missing = [e for e in (*PROBE_SYMBOLS.values(), GP_SYMBOL) if e not in by_name]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    out = {k: by_name[e] for k, e in PROBE_SYMBOLS.items()}
    out["Main_gp"] = by_name[GP_SYMBOL]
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
        raise SetupError(f"{exe}: 0x{top:08x} (Game_run_frame_loop + 0x{LOOP_TOP_OFFSET:x}) is not the frame loop's first instruction "
                         f"(lbu $v1, 0($s2) after addiu $s1, $s1, ...)")
    return out


def run_once(index, moments, cue, elf, exe, timeout, out, redux, log=None, grace=5.0, presses=(), trace=None, card=None, tag="",
             *, route_samples=None, route_unlimited=False):
    """One boot with the probe. `card`: the bytes of the card put in slot 1 (a fresh copy in the run's scratch directory, which Redux may
    write; the smoke's LIVE then accepts any window word: a card's run leaves the stage, MML_SMOKE_LIVE_ANY_WINDOW). `tag`: the run log is
    <out>/run<tag><index>.log. With `route_samples`, trace one pass bound and sample state without taking pictures.
    Returns (ok, message, log text, [raw bytes per moment or None], the BIOS Redux says it loaded); the probe's raw log is kept as
    <out>/run<index>.log whatever happens (state words only). `trace`: a file under build/ that gets the probe's pass trace (MML_FRAME_TRACE,
    tools/pc/redux_frametrace.py), kept for a failed run too."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux).resolve()
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf),
                    ("EXE (make)", Path(exe)), ("boot script", SCRIPT), ("probe script", PROBE)):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    out = under_build(out, "--out")
    final_log = checked_destination(out / f"run{tag}{index}.log", "the run log")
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
        if trace and route_samples is None:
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
        env.pop("MML_FRAME_ROUTE", None)
        env.pop("MML_FRAME_ROUTE_SAMPLES", None)
        env.pop("MML_FRAME_ROUTE_UNLIMITED", None)
        if route_samples is not None:
            env["MML_FRAME_ROUTE"] = str(PROBE.with_name("route_state.lua"))
            env["MML_FRAME_ROUTE_SAMPLES"] = ",".join(map(str, route_samples))
            if route_unlimited:
                env["MML_FRAME_ROUTE_UNLIMITED"] = "1"
        if trace:
            env["MML_FRAME_TRACE"] = str(trace_log)
        else:
            env.pop("MML_FRAME_TRACE", None)
        env.pop("MML_FRAME_PRESS", None)
        env.pop("MML_FRAME_PRESS_FILE", None)
        if presses:
            press_file = work / "frame.press"
            press_file.write_text(press_env(presses))
            env["MML_FRAME_PRESS_FILE"] = str(press_file)
        if card is not None:
            (work / "mc1.mcd").write_bytes(card)
            env["MML_SMOKE_LIVE_ANY_WINDOW"] = "1"
        else:
            env.pop("MML_SMOKE_LIVE_ANY_WINDOW", None)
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


def group_tag(card):
    """The run logs' infix: run<k>.log for the moments without a card, run-<card>-<k>.log for a card's."""
    return "" if card is None else f"-{card}-"


def reference_stale(moments_path, json_path, program, frame_card):
    """None when `json_path` holds exactly the listed moments (name, spec, card) and, per card, the SHA-256 of the card the PC makes now
    (frame_card.ensure: made or reused) and the card's presses; else the reason. The moments without a card are covered by `make
    pc-frame`'s own mtime rule (the moments file and the probe against redux.json)."""
    listed = load_moments(moments_path)
    cards = load_cards(moments_path, listed)
    try:
        doc = json.loads(Path(json_path).read_text())
    except (OSError, ValueError) as e:
        return f"{json_path}: {e}"
    if not isinstance(doc, dict) or not isinstance(doc.get("moments"), list):
        return f"{json_path} is not a redux_frame.py result"
    have = [(m.get("name"), m.get("spec"), m.get("card")) for m in doc["moments"] if isinstance(m, dict)]
    if have != [(m["name"], m["spec"], m.get("card")) for m in listed]:
        return "the moments differ from the list"
    recorded = doc.get("cards") or {}
    for card in dict.fromkeys(m["card"] for m in listed if m.get("card")):
        _, sha, _ = frame_card.ensure(card, cards[card], program)
        rec = recorded.get(card)
        if not isinstance(rec, dict) or rec.get("sha256") != sha:
            return f"card {card}: the reference was taken with {rec.get('sha256') if isinstance(rec, dict) else 'no card'}, the PC makes {sha}"
        if rec.get("presses") != [dict(p) for p in cards[card]["press"]]:
            return f"card {card}: the reference was taken with other presses"
    return None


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
    ap.add_argument("--timeout", type=float, help="wall-clock seconds per run (default: at least 600, scaled to long pass anchors)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="redux.json, the pictures and the run logs (default build/pc/frame; under build/)")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--grace", type=float, default=5.0)
    ap.add_argument("--program", default="build/pc/pc_game", help="the PC program that makes the card moments' cards (tools/pc/frame_card.py)")
    ap.add_argument("--current", action="store_true",
                    help="only check: exit 0 when <out>/redux.json holds every listed moment and was taken with the cards the PC makes "
                         "now (made or reused here), 1 otherwise (`make pc-frame` then takes a new reference)")
    args = ap.parse_args(argv)
    if args.runs < MIN_RUNS:
        print(f"redux_frame: --runs must be >= {MIN_RUNS}: the reference is only trusted when two boots agree byte for byte", file=sys.stderr)
        return 2
    import frame_card                                   # here: frame_card imports this module
    if args.current:
        try:
            why = reference_stale(args.moments, under_build(args.out, "--out") / "redux.json", ROOT / args.program, frame_card)
        except (SetupError, frame_card.CardError, smoke.SetupError) as e:
            why = str(e)
        if why:
            print(f"redux_frame: the reference is not current: {why}")
            return 1
        return 0
    try:
        with smoke.terminate_guard() as guard:
            listed = load_moments(args.moments)
            moments = select_moments(listed, args.only)
            presses = load_presses(args.moments)
            cards = load_cards(args.moments, listed)
            groups = card_groups(moments)
            out = under_build(args.out, "--out")
            json_path = checked_destination(out / "redux.json", "the result file")
            pngs = {m["name"]: checked_destination(out / "redux" / f"{m['name']}.png", "a picture") for m in moments}
            for card, _ in groups:                       # every destination is checked before the first Redux process starts
                for k in range(1, args.runs + 1):
                    checked_destination(out / f"run{group_tag(card)}{k}.log", "the run log")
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
            card_data = {}
            for card, _ in groups:
                if card is None:
                    continue
                try:
                    path, sha, made = frame_card.ensure(card, cards[card], ROOT / args.program)
                except frame_card.CardError as e:
                    return fail(str(e))
                guard.check()
                card_data[card] = (path.read_bytes(), sha)
                print(f"== card {card}: {'made' if made else 'cached'} {sha} ({path})")
            by_name, bioses, group_docs = {}, [], {}
            for card, ms in groups:
                pr = presses if card is None else cards[card]["press"]
                tag = group_tag(card)
                label = "" if card is None else f" (card {card})"
                timeout = args.timeout
                if timeout is None:
                    passes = (int(m["spec"][5:]) for m in ms if m["spec"].startswith("pass:"))
                    timeout = max(MIN_TIMEOUT, SECONDS_PER_PASS * max(passes, default=0))
                runs = []
                for k in range(1, args.runs + 1):
                    ok, msg, text, raws, bios = run_once(k, ms, args.cue, args.elf, args.exe, timeout, out, args.redux, args.log,
                                                         args.grace, pr, card=card_data[card][0] if card else None, tag=tag)
                    guard.check()
                    print(f"== run {k}{label}: {msg}")
                    bioses.append(bios)
                    _, why = smoke.common_bios(bioses)
                    if why:
                        return fail(f"run {k}{label}: {why} (pictures of different BIOSes are not one reference)")
                    try:
                        log = parse_log(text)
                    except ValueError as e:
                        print(f"redux_frame: malformed probe log: {e} (raw log: {out / f'run{tag}{k}.log'})", file=sys.stderr)
                        return fail(f"run {k}{label}: malformed probe log")
                    if not ok:
                        return fail(f"run {k}{label}: {msg}")
                    problems = validate_log(log, ms, pr)
                    if problems:
                        for problem in problems:
                            print(f"redux_frame: run {k}{label}: probe log: {problem} (raw log: {out / f'run{tag}{k}.log'})", file=sys.stderr)
                        return fail(f"run {k}{label}: probe log: {problems[0]}")
                    recs = sorted(log["moments"], key=lambda r: r["k"])
                    rgbs = []
                    for rec, raw, m in zip(recs, raws, ms):
                        if raw is None or len(raw) != rec["bytes"]:
                            return fail(f"run {k}{label}: moment {m['name']}: the raw picture is missing or not {rec['bytes']} bytes")
                        try:
                            rgbs.append(to_rgb(raw, rec["w"], rec["h"], rec["bpp"], rec["off"]))
                        except ValueError as e:
                            return fail(f"run {k}{label}: moment {m['name']}: {e}")
                    runs.append((recs, rgbs, log['presses']))
                for k, (recs, rgbs, prs) in enumerate(runs[1:], 2):
                    if prs != runs[0][2]:
                        print(f"run 1 vs run {k}{label}: the scripted presses differ (the tops they went down / came up at)")
                        return fail(f"run 1 and run {k}{label} differ in the scripted presses")
                    for m, a, b, ra, rb in zip(ms, runs[0][0], recs, runs[0][1], rgbs):
                        keys = ("pass", "cd", "since", "stage", "window", "buf", "counter", "db", "off", "sx", "sy", "mode", "w", "h", "bpp")
                        diffs = [f"{x} {a[x]} vs {b[x]}" for x in keys if a[x] != b[x]]
                        if ra != rb:
                            diffs.append("the pictures differ")
                        if diffs:
                            print(f"run 1 vs run {k}: moment {m['name']}: " + "; ".join(diffs))
                            return fail(f"run 1 and run {k} differ at moment {m['name']}")
                recs, rgbs, _ = runs[0]
                for m, rec, rgb in zip(ms, recs, rgbs):
                    by_name[m["name"]] = (rec, rgb)
                events = [{key: r[key] for key in ("k", "what", "pass", "cd", "since")} for r in runs[0][2]]
                group_docs[card] = {"presses": pr, "press_events": events, "sha256": card_data[card][1] if card else None}
            for m in moments:
                rec, rgb = by_name[m["name"]]
                publish_bytes(pngs[m["name"]], png_bytes(rec["w"], rec["h"], rgb), "a picture")
                print(f"moment {m['name']} ({m['spec']}{', card ' + m['card'] if m.get('card') else ''}): pass {rec['pass']} cd {rec['cd']}+{rec['since']} stage {rec['stage']} "
                      f"window 0x{rec['window']:08x} buf {rec['buf']} counter {rec['counter']} db 0x{rec['db']:08x}; display "
                      f"{'off' if rec['off'] else 'on'} start {rec['sx']},{rec['sy']} mode {rec['mode']}; {rec['w']}x{rec['h']} {rec['bpp']} bpp")
            plain = group_docs.get(None, {"press_events": []})
            doc = build_json(moments, [by_name[m["name"]][0] for m in moments], [by_name[m["name"]][1] for m in moments],
                             redux_vram.redux_version(args.redux), sha1_of(args.elf), args.runs, presses, plain["press_events"],
                             bios=smoke.common_bios(bioses)[0], cards={c: d for c, d in group_docs.items() if c is not None})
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
