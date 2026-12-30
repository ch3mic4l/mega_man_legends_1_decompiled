#!/usr/bin/env python3
"""The PC side of the same-moment frame comparison, run and compared (`make pc-frame`; docs/pc-port/same-moment-frames.md, "Same-moment frames"; M7 task 17).

    .venv/bin/python tools/pc/frame_run.py [--program build/pc/pc_game] [--cue disks/us/MML.cue] [--timeout 180] [--out build/pc/frame]
                                           [--moments config/pc_frame_moments.yaml] [--only NAME ...]
                                           [--acknowledged config/pc_frame_acknowledged.yaml] [--require-all] [--cd-timing off|cpu]

Runs `pc_game --dump-at SPEC <out>/pc/<name>.png ... --exit-after-dumps` (`tools/pc/game_run.py`'s way: its own process group, no core dump,
a wall-clock timeout, the disc image and the EXE's SHA-1 from config/disc.us.yaml; output in <out>/pc_game.log) for the moments of
`config/pc_frame_moments.yaml`, then compares each picture with `<out>/redux/<name>.png` (what `tools/pc/redux_frame.py` wrote into
`<out>/redux.json`; needs `make redux`). A moment is named by game events both sides see (`pass:P`, `cd:N+K`), never by a vblank number.

For each moment, in this order of checks:
  * the game's state words at the moment must agree: `Game_stage`, the word at 0x80100000 (the overlay window; compared once either side holds
    a chunk id, not while both hold what the memory held before), the display buffer index
    (scratchpad byte 0) and the display buffer address (`D_80098934`); the pass counter (scratchpad u16 at 2) must be the same function of
    the pass number on both sides. A difference means the two sides are not at the same game moment: `DIFF <name>: state: ...`.
  * the display area: size, then every pixel as 8-bit RGB (both sides software GPUs): `MATCH`, or `DIFF <name>: N px differ, bbox X0,Y0-X1,Y1,
    max channel difference D` with `<out>/diff/<name>.png` (the Redux picture dimmed, differing pixels red), or `ACK <name>: ...` when the
    list (`config/pc_frame_acknowledged.yaml`: per moment a class (`gpu` with the R items of `make pc-vram`, `timing`, `functional`), a
    one-line reason, and the pixel count) says so; a listed moment whose count changed is a DIFF, one that now matches a `note:`.
A moment the PC run did not reach (it stopped at a `pc_missing_*` stub first) is `PENDING <name>` (an error with `--require-all`).
Card moments (m7-cardframe1, `card: NAME`): one pc_game run per card after the run of the moments without one, with `--card1
build/pc/frame/cards/NAME.mcd --card1-scratch` (tools/pc/frame_card.py makes or reuses it: `card    NAME: made|cached <sha256>`; the card
is never written), the card's `press:` list, and its log as <out>/pc_game-NAME.log. redux.json must have been taken with the same card
bytes (its `cards:` record), else a setup error asks for `make pc-frame REDUX=1`.

Last line `pc-frame: N moments, M match, K acknowledged, U unexpected, P pending (Redux <commit> -interpreter -softgpu)`.
Exit status: 0 every moment reached matches or is acknowledged, 1 an unexpected difference, a PC run that failed (another abort, a signal,
a hang) or, with `--require-all`, a pending moment; 2 setup error (no program, disc image, redux.json or Redux picture, a malformed list,
an output outside build/). Everything written stays under build/; the pictures are game output and are never committed.
"""
import argparse
import hashlib
import json
import re
import sys
import tempfile
from contextlib import nullcontext
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import frame_card  # noqa: E402
import game_run  # noqa: E402
import pressscript  # noqa: E402
import redux_frame as rf  # noqa: E402
import smoke  # noqa: E402
import yaml  # noqa: E402

SetupError = rf.SetupError
DEFAULT_OUT = "build/pc/frame"
ACK_FILE = ROOT / "config" / "pc_frame_acknowledged.yaml"
CLASSES = ("gpu", "timing", "functional")

DUMPED_RE = re.compile(
    r"^pc_game: dumped moment (?P<spec>\S+) \((?P<w>\d+)x(?P<h>\d+)(?P<depth>, 24-bit)?\) to (?P<path>.+): pass=(?P<pass>\d+) cd=(?P<cd>\d+) "
    r"since=(?P<since>\d+) vblank=(?P<vblank>\d+) stage=(?P<stage>-?\d+) window=(?P<window>0x[0-9a-f]{8}) buf=(?P<buf>\d+) "
    r"counter=(?P<counter>\d+) db=(?P<db>0x[0-9a-f]{8}) off=(?P<off>[01]) sx=(?P<sx>\d+) sy=(?P<sy>\d+) mode=(?P<mode>\d+)$", re.M)


PC_PRESS_RE = re.compile(
    r"^pc_game: press (?P<k>\d+) (?P<spec>\S+) (?P<buttons>\S+) (?P<what>down|up) at pass=(?P<pass>\d+) cd=(?P<cd>\d+) "
    r"since=(?P<since>\d+) ", re.M)


def parse_pc_press_events(text):
    """[{k, spec, buttons, what, pass, cd, since}] from the program's `press K SPEC BUTTONS down|up at ...` lines, in order."""
    return [{"k": int(m["k"]), "spec": m["spec"], "buttons": m["buttons"], "what": m["what"], "pass": int(m["pass"]), "cd": int(m["cd"]),
             "since": int(m["since"])} for m in PC_PRESS_RE.finditer(text)]


def press_coordinate(spec, e):
    """What an event is compared by: a `cd:` press by (CD request count, tops since it), the coordinate both sides count the same;
    a `pass:` press by the pass number (each side counts it from its own `main`, and the spec names that number)."""
    return (e["cd"], e["since"]) if spec.startswith("cd:") else (e["pass"],)


def compare_press_events(presses, ref_events, pc_events, ref_limit, pc_limit):
    """[problem, ...]: the PC's press and release events against what the Redux probe observed. `presses` is the asked list
    ([{spec, button, hold}]); each event is {k, what, pass, cd, since}. Only the events up to the last moment both sides reached are
    compared: Redux's with pass <= ref_limit (Redux's own pass number of that moment), the PC's with pass <= pc_limit (the PC's). A
    `cd:` event is compared by (cd, since), a `pass:` event by its pass; a missing, extra, shifted or early event is a problem line."""
    out = []
    ref = {(e["k"], e["what"]): e for e in ref_events if e["pass"] <= ref_limit}
    pc = {}
    for e in pc_events:
        if e["pass"] <= pc_limit:
            key = (e["k"], e["what"])
            if key in pc:
                out.append(f"press {e['k']} {e['what']} twice on the PC")
            pc[key] = e
    for key in sorted(set(ref) | set(pc)):
        k, what = key
        if not 1 <= k <= len(presses):
            out.append(f"press {k} {what}: not in the list of presses")
            continue
        spec = presses[k - 1]["spec"]
        r, c = ref.get(key), pc.get(key)
        if r is None:
            out.append(f"press {k} ({spec}) {what} on the PC at pass {c['pass']} (cd {c['cd']}+{c['since']}), not in Redux")
        elif c is None:
            out.append(f"press {k} ({spec}) {what} missing on the PC: Redux has it at pass {r['pass']} (cd {r['cd']}+{r['since']})")
        elif press_coordinate(spec, r) != press_coordinate(spec, c):
            out.append(f"press {k} ({spec}) {what}: PC at {press_coordinate(spec, c)} (pass {c['pass']}), "
                       f"Redux at {press_coordinate(spec, r)} (pass {r['pass']})")
    return out


def parse_pc_log(text):
    """{spec: {pass, cd, since, vblank, stage, window, buf, counter, db, off, sx, sy, mode, w, h, depth24}} from the program's `dumped moment` lines."""
    out = {}
    for m in DUMPED_RE.finditer(text):
        d = m.groupdict()
        out[d["spec"]] = {"pass": int(d["pass"]), "cd": int(d["cd"]), "since": int(d["since"]), "vblank": int(d["vblank"]),
                          "stage": int(d["stage"]), "window": int(d["window"], 16), "buf": int(d["buf"]), "counter": int(d["counter"]),
                          "db": int(d["db"], 16), "off": int(d["off"]), "sx": int(d["sx"]), "sy": int(d["sy"]),
                          "mode": int(d["mode"]), "w": int(d["w"]), "h": int(d["h"]), "depth24": bool(d["depth"])}
    return out


# --- the comparison -----------------------------------------------------------------------------------------------------

class Diff:
    """The differing pixels of two equal-size RGB pictures: count, bounding box (x0, y0, x1, y1 inclusive) and the largest per-channel
    difference."""

    def __init__(self, count, bbox, maxdiff):
        self.count, self.bbox, self.maxdiff = count, bbox, maxdiff


def compare_pixels(a, b, w, h):
    """None when the RGB byte strings are equal, else a Diff and the list of differing pixel indexes (y * w + x)."""
    if a == b:
        return None, []
    idx, maxdiff = [], 0
    x0 = y0 = 1 << 30
    x1 = y1 = -1
    for i in range(w * h):
        o = 3 * i
        if a[o:o + 3] != b[o:o + 3]:
            idx.append(i)
            x, y = i % w, i // w
            x0, y0, x1, y1 = min(x0, x), min(y0, y), max(x1, x), max(y1, y)
            maxdiff = max(maxdiff, abs(a[o] - b[o]), abs(a[o + 1] - b[o + 1]), abs(a[o + 2] - b[o + 2]))
    return Diff(len(idx), (x0, y0, x1, y1), maxdiff), idx


def diff_picture(redux_rgb, idx, w, h):
    """The Redux picture dimmed to a quarter, the differing pixels (indexes `idx`) pure red."""
    out = bytearray(bytes(c >> 2 for c in redux_rgb))
    for i in idx:
        out[3 * i:3 * i + 3] = b"\xff\x00\x00"
    return bytes(out)


STATE_KEYS = ("stage", "buf", "db", "off", "sx", "sy", "mode")


def chunk_loaded(window):
    """The overlay window's first word is a loaded chunk's id (a small nonzero number) or not: an address there is what the memory held before
    (LOGO.EXE's leftover in Redux, zero or the same leftover on the PC), the rule of ramhash_compare.py."""
    return 0 < window < 0x80000000


def state_problems(pc, redux):
    """[text, ...] where the two sides' state at the moment differ: the game's words (stage, window, buf, db, the pass counter) and the display
    state the game commanded through the GP1 port (off, sx, sy, mode). `pc`/`redux` carry them as ints."""
    out = []
    if (chunk_loaded(pc["window"]) or chunk_loaded(redux["window"])) and pc["window"] != redux["window"]:
        out.append(f"window PC 0x{pc['window']:08x} Redux 0x{redux['window']:08x}")
    for k in STATE_KEYS:
        if pc[k] != redux[k]:
            fmt = (lambda v: f"0x{v:08x}") if k == "db" else str
            out.append(f"{k} PC {fmt(pc[k])} Redux {fmt(redux[k])}")
    if pc["counter"] - pc["pass"] != redux["counter"] - redux["pass"]:
        out.append(f"pass counter minus pass number: PC {pc['counter'] - pc['pass']} Redux {redux['counter'] - redux['pass']}")
    return out


def describe_diff(name, d, spec):
    x0, y0, x1, y1 = d.bbox
    return f"{name} ({spec}): {d.count} px differ, bbox {x0},{y0}-{x1},{y1}, max channel difference {d.maxdiff}"


# --- the acknowledged list ----------------------------------------------------------------------------------------------

ACK_STATE_KEYS = ("buf", "db", "sx", "sy")      # the state words a `timing` acknowledgement may list: what the display buffer's phase decides


class Ack:
    def __init__(self, cls, items, note, px, state=(), alt=None):
        self.cls, self.items, self.note, self.px, self.state, self.alt = cls, items, note, px, tuple(state), alt

    def label(self):
        return f"{self.cls}{'/' + '+'.join(self.items) if self.items else ''}: {self.note}"


def load_acknowledged(path, known):
    """{moment name: Ack} from the YAML list at `path` (`moments:` name -> {class: gpu|timing|functional, items: [R..] (gpu only,
    required there), note: one line, px: N, state: [buf|db|sx|sy, ...] (timing only, optional: the state words the moment may differ in,
    see `judge`), alt: NAME (timing only, optional, needs `state`: the moment whose Redux picture the PC's is compared with instead, `px`
    then counting against that one)}); a missing or malformed file, an unknown moment, a repeated key (yaml here is read by the same strict loader as
    pc_vram_acknowledged.yaml) is a SetupError."""
    import redux_vram
    path = Path(path)
    try:
        doc = yaml.load(path.read_text(), Loader=redux_vram._UniqueKeyLoader)  # noqa: S506 (a SafeLoader subclass)
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"acknowledged list {path}: {e}") from e
    if not isinstance(doc, dict) or set(doc) != {"moments"} or not isinstance(doc["moments"], dict):
        raise SetupError(f"acknowledged list {path}: expected a mapping with the single key `moments`")
    acks = {}
    for name, e in doc["moments"].items():
        where = f"acknowledged list {path}: moment {name!r}"
        if not isinstance(name, str) or name not in known:
            raise SetupError(f"{where}: no such moment")
        if not isinstance(e, dict) or not set(e) <= {"class", "items", "note", "px", "state", "alt"} or not {"class", "note", "px"} <= set(e):
            raise SetupError(f"{where}: expected a mapping with `class`, `note`, `px` and, for a gpu difference, `items`")
        if e["class"] not in CLASSES:
            raise SetupError(f"{where}: `class` must be one of {', '.join(CLASSES)}")
        items = e.get("items", [])
        if e["class"] == "gpu":
            if (not isinstance(items, list) or not items or not all(isinstance(i, str) and re.fullmatch(r"R[0-9]+", i) for i in items)
                    or len(set(items)) != len(items)):
                raise SetupError(f"{where}: a gpu difference needs `items`, a list of distinct R item names such as R1")
        elif "items" in e:
            raise SetupError(f"{where}: `items` belongs to class gpu only")
        state = e.get("state", [])
        if "state" in e:
            if e["class"] != "timing":
                raise SetupError(f"{where}: `state` belongs to class timing only (a state difference is never a gpu or functional one)")
            if (not isinstance(state, list) or not state or not all(isinstance(k, str) and k in ACK_STATE_KEYS for k in state)
                    or len(set(state)) != len(state)):
                raise SetupError(f"{where}: `state` must be a list of distinct names from {', '.join(ACK_STATE_KEYS)}")
        alt = e.get("alt")
        if "alt" in e:
            if e["class"] != "timing" or "state" not in e:
                raise SetupError(f"{where}: `alt` belongs to class timing with a `state` list only (the other buffer phase of the same scene)")
            if not isinstance(alt, str) or alt not in known or alt == name:
                raise SetupError(f"{where}: `alt` must name another moment of the list")
        if not isinstance(e["note"], str) or not e["note"].strip() or "\n" in e["note"].strip():
            raise SetupError(f"{where}: `note` must be a one-line, non-empty string")
        if not isinstance(e["px"], int) or isinstance(e["px"], bool) or e["px"] < 0:
            raise SetupError(f"{where}: `px` must be a non-negative integer")
        acks[name] = Ack(e["class"], list(items), e["note"].strip(), e["px"], state, alt)
    return acks


def split_state(state, ack):
    """([problem, ...] the acknowledgement lists, [problem, ...] it does not): a state problem is `<word> PC .. Redux ..`, covered when
    `<word>` is one of the entry's `state` words (class timing; the window word, the pass counter, the stage and the display mode are
    never coverable: they say the sides are not at the same game moment)."""
    listed = ack.state if ack is not None else ()
    covered = [t for t in state if t.split(" ", 1)[0] in listed]
    return covered, [t for t in state if t not in covered]


def judge(name, spec, d, state, acks, off=False, d_alt=None):
    """(status, [line, ...]): `match`, `ack`, `unexpected`. `d` is a Diff or None; `state` the list of state problems. An entry with `state`
    words (class timing) accepts a difference in exactly those words, whose cause is one pass of phase (the display buffer index and what
    follows from it); its `px` then also counts the pixels (0: the picture is the same) and a listed word that agrees now is a note.
    An entry with `alt` (the other buffer phase of a scene that changes every pass) counts `px` against the Redux picture of that other
    moment instead: `d_alt` is the PC picture's Diff against it (None: equal); the same-moment state words are still compared, and the
    same-moment count is printed. A picture unrelated to both fails: its count against the alternate is not the pinned one."""
    ack = acks.get(name)
    covered, state = split_state(state, ack)
    stale = [k for k in (ack.state if ack is not None else ()) if not any(t.startswith(k + " PC ") for t in covered)]
    notes = [f"note:   {name}: the acknowledged state word {k} now agrees: remove it from `state`" for k in stale]
    if d is None and not state and not covered:
        lines = [f"MATCH   {name} ({spec})" + (": display off on both sides" if off else "")]
        if ack is not None:
            lines.append(f"note:   {name} is in the acknowledged list ({ack.label()}) but now matches: remove the entry")
        return "match", lines
    head = []
    if state:
        head.append(f"DIFF    {name} ({spec}): the game states differ, not the same moment: " + "; ".join(state))
    if d is not None or covered:
        against = ack is not None and ack.alt is not None
        ref = d_alt if against else d
        px = 0 if ref is None else ref.count
        label = f"{name} against {ack.alt}" if against else name
        line = describe_diff(label, ref, spec) if ref is not None else f"{label} ({spec}): the display area is the same"
        if against:
            line += f" (same moment: {0 if d is None else d.count} px differ)"
        if ack is None:
            head.append("DIFF    " + line)
        elif px != ack.px:
            head.append(f"DIFF    {line} [acknowledged ({ack.label()}), but the count changed: listed {ack.px} px, now {px}]")
        elif state:
            head.append(f"DIFF    {line}")
        else:
            return "ack", [f"ACK     {line}{'; state: ' + '; '.join(covered) if covered else ''} [{ack.label()}]", *notes]
    return "unexpected", [*head, *notes]


# --- running ------------------------------------------------------------------------------------------------------------

def check_presses(doc, presses, path):
    """The reference must have been taken with the scripted input the PC is given: a SetupError otherwise (an old redux.json without a
    `presses` key means no input)."""
    have = doc.get("presses", [])
    want = [dict(p) for p in presses]
    if have != want:
        raise SetupError(f"{path} was taken with the scripted input {have!r}, the moments file now asks for {want!r}: rerun "
                         f"tools/pc/redux_frame.py (the same --moments)")
    events = doc.get("press_events")
    if not want:
        return []
    if not isinstance(events, list) or not all(
            isinstance(e, dict) and set(e) == {"k", "what", "pass", "cd", "since"} and e["what"] in ("down", "up")
            and all(isinstance(e[x], int) and not isinstance(e[x], bool) for x in ("k", "pass", "cd", "since")) for e in events):
        raise SetupError(f"{path} has no (or malformed) `press_events`: rerun tools/pc/redux_frame.py (an older result)")
    moments = doc.get("moments", [])
    reached = max((r["pass"] for r in [*moments, *events] if isinstance(r, dict) and isinstance(r.get("pass"), int)), default=0)
    reached_cd = max(((r["cd"], r["since"]) for r in [*moments, *events]
                      if isinstance(r, dict) and isinstance(r.get("cd"), int) and isinstance(r.get("since"), int)), default=None)
    problems = rf.press_event_problems(events, want, reached, reached_cd)
    if problems:
        raise SetupError(f"{path}: the observed press events are not the scripted input: " + "; ".join(problems))
    return events


def load_redux(path, moments):
    """{name: record} from redux.json; a missing or malformed file, or one that does not hold exactly the wanted moments with the wanted
    specs, is a SetupError saying to run redux_frame.py."""
    try:
        doc = json.loads(Path(path).read_text())
    except OSError:
        raise SetupError(f"no {path}: run `.venv/bin/python tools/pc/redux_frame.py` first (needs `make redux`)") from None
    except ValueError as e:
        raise SetupError(f"{path}: {e}") from e
    if not isinstance(doc, dict) or doc.get("schema") != rf.SCHEMA or doc.get("side") != "redux" or not isinstance(doc.get("moments"), list):
        raise SetupError(f"{path}: not a redux_frame.py result (schema {rf.SCHEMA})")
    ref = doc.get("redux")
    runs = ref.get("runs") if isinstance(ref, dict) else None
    if (not isinstance(runs, int) or isinstance(runs, bool) or runs < rf.MIN_RUNS
            or not isinstance(ref, dict) or ref.get("run_to_run_identical") is not True):
        raise SetupError(f"{path} is not a verified reference (needs `runs` >= {rf.MIN_RUNS} and `run_to_run_identical`, has runs "
                         f"{runs!r}): rerun `.venv/bin/python tools/pc/redux_frame.py` (two boots that agree; `make pc-frame REDUX=1`)")
    by = {m.get("name"): m for m in doc["moments"] if isinstance(m, dict)}
    for m in moments:
        rec = by.get(m["name"])
        if rec is None or rec.get("spec") != m["spec"]:
            raise SetupError(f"{path} has no moment {m['name']} at {m['spec']}: rerun tools/pc/redux_frame.py (the list changed)")
        for key in ("pass", "counter", "stage", "buf", "off", "sx", "sy", "mode", "w", "h", "bpp"):
            if not isinstance(rec.get(key), int):
                raise SetupError(f"{path}: moment {m['name']}: bad field {key}")
        for key in ("window", "db"):
            try:
                rec[key] = int(rec[key], 16)
            except (TypeError, ValueError):
                raise SetupError(f"{path}: moment {m['name']}: bad field {key}") from None
    return doc, by


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run pc_game --dump-at and compare the pictures with the Redux ones.")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--timeout", type=float, default=180.0, help="wall-clock seconds for the PC run (default 180)")
    ap.add_argument("--out", default=DEFAULT_OUT, help="the directory of redux.json, pc/, diff/ and pc_game.log (under build/)")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE))
    ap.add_argument("--only", action="append", default=[], metavar="NAME")
    ap.add_argument("--acknowledged", default=str(ACK_FILE), metavar="FILE")
    ap.add_argument("--require-all", action="store_true", help="a moment the PC run did not reach is a failure, not PENDING")
    ap.add_argument("--cd-timing", choices=("off", "cpu"), default=None,
                    help="pc_game's --cd-timing (m7-cdlag3: cpu = the CPU-time model and no Seek bit; default: pc_game's, cpu since 2026-11-11)")
    a = ap.parse_args(argv)
    program = ROOT / a.program
    if not program.is_file():
        print(f"pc-frame: error: {a.program} not found: run `make pc-frame` (or `make pc-game`)", file=sys.stderr)
        return 2
    try:
        moments = rf.select_moments(rf.load_moments(a.moments), a.only)
        listed = rf.load_moments(a.moments)
        cards = rf.load_cards(a.moments, listed)
        acks = load_acknowledged(a.acknowledged, {m["name"] for m in listed})
        alts = {acks[m["name"]].alt for m in moments if m["name"] in acks and acks[m["name"]].alt}
        needed = moments + [m for m in listed if m["name"] in alts and m not in moments]       # the Redux pictures an `alt` compares with
        out = rf.under_build(ROOT / a.out, "--out")
        groups = rf.card_groups(moments)
        logs = {card: rf.checked_destination(out / ("pc_game.log" if card is None else f"pc_game-{card}.log"), "the program log")
                for card, _ in groups}
        pc_png = {m["name"]: rf.checked_destination(out / "pc" / f"{m['name']}.png", "a PC picture") for m in moments}
        diff_png = {m["name"]: rf.checked_destination(out / "diff" / f"{m['name']}.png", "a diff picture") for m in moments}
        doc, redux = load_redux(out / "redux.json", needed)
        presses = rf.load_presses(a.moments)
        redux_rgb = {}
        for m in needed:
            p = rf.checked_destination(out / redux[m["name"]]["png"], "a Redux picture")
            try:
                w, h, rgb = rf.read_png(p.read_bytes())
            except (OSError, ValueError) as e:
                raise SetupError(f"{p}: {e}") from e
            rec = redux[m["name"]]
            if (w, h) != (rec["w"], rec["h"]) or hashlib.sha1(rgb).hexdigest() != rec["rgb_sha1"]:
                raise SetupError(f"{p} is not the picture redux.json describes: rerun tools/pc/redux_frame.py")
            redux_rgb[m["name"]] = rgb
        plan = []
        for card, ms in groups:
            for m in ms:
                if redux[m["name"]].get("card") != m.get("card"):
                    raise SetupError(f"{out / 'redux.json'}: moment {m['name']} was taken with card {redux[m['name']].get('card')!r}, "
                                     f"the list says {m.get('card')!r}: rerun tools/pc/redux_frame.py (`make pc-frame REDUX=1`)")
            if card is None:
                own = {**doc, "moments": [r for r in doc["moments"] if isinstance(r, dict) and not r.get("card")]}
                plan.append((card, ms, presses, check_presses(own, presses, out / "redux.json"), game_run.card_args([], "pc_frame")))
                continue
            path, sha, made = frame_card.ensure(card, cards[card], program, a.cue)
            print(f"card    {card}: {'made' if made else 'cached'} {sha[:16]} ({path.relative_to(ROOT) if path.is_relative_to(ROOT) else path})")
            ref_events = check_card(doc, card, cards[card]["press"], sha, out / "redux.json")
            plan.append((card, ms, cards[card]["press"], ref_events, ["--card1", str(path), "--card1-scratch"]))
        for d in (out / "pc", out / "diff"):
            d.mkdir(parents=True, exist_ok=True)
        for p in (*pc_png.values(), *diff_png.values()):               # a stale picture of an earlier run is never compared
            p.unlink(missing_ok=True)
    except SetupError as e:
        print(f"pc-frame: error: {e}", file=sys.stderr)
        return 2
    except game_run.SetupError as e:
        print(f"pc-frame: {e}" if str(e).startswith("skipped") else f"pc-frame: error: {e}", file=sys.stderr)
        return 2
    except frame_card.CardError as e:
        print(f"pc-frame: FAIL ({e})")
        return 1
    except smoke.Terminated as e:
        print(f"pc-frame: interrupted by signal {e.signum}: the program's process group was stopped", file=sys.stderr)
        return 128 + e.signum
    counts = [0, 0, 0, 0]                                   # match, acknowledged, unexpected, pending
    for card, ms, pr, ref_events, card_opts in plan:
        got = run_group(a, program, ms, pr, ref_events, card_opts, logs[card], redux, redux_rgb, acks, pc_png, diff_png)
        if isinstance(got, int):
            return got
        counts = [x + y for x, y in zip(counts, got)]
    n_match, n_ack, n_bad, n_pending = counts
    commit = doc.get("redux", {}).get("commit", "?")
    bios = doc.get("redux", {}).get("bios")
    bios_note = "BIOS unknown (not recorded in redux.json)" if bios is None else smoke.bios_text(bios)
    tail = f"(Redux {commit} -interpreter -softgpu, {bios_note})"
    summary = f"{len(moments)} moments, {n_match} match, {n_ack} acknowledged, {n_bad} unexpected, {n_pending} pending {tail}"
    if n_bad or (a.require_all and n_pending):
        print(f"pc-frame: FAIL {summary}")
        return 1
    print(f"pc-frame: {summary}")
    return 0


def check_card(doc, card, presses, sha, path):
    """The reference's record of a card's run: taken with these card bytes (`sha`, SHA-256) and this input; its observed press events.
    A SetupError otherwise (the card or its presses changed since: a new reference is needed)."""
    rec = (doc.get("cards") or {}).get(card)
    if not isinstance(rec, dict):
        raise SetupError(f"{path} has no record of card {card}: rerun tools/pc/redux_frame.py (`make pc-frame REDUX=1`)")
    if rec.get("sha256") != sha:
        raise SetupError(f"{path} was taken with card {card} {rec.get('sha256')!r}, the PC made {sha}: rerun tools/pc/redux_frame.py "
                         f"(`make pc-frame REDUX=1`)")
    own = {"presses": rec.get("presses", []), "press_events": rec.get("press_events"),
           "moments": [r for r in doc.get("moments", []) if isinstance(r, dict) and r.get("card") == card]}
    return check_presses(own, presses, f"{path} (card {card})")


def run_group(a, program, moments, presses, ref_events, card_opts, log, redux, redux_rgb, acks, pc_png, diff_png):
    """One pc_game run for the moments of one group (no card, or one card in slot 1) and their comparison: [match, acknowledged,
    unexpected, pending], or an exit status when the run itself failed."""
    extra = []
    for m in moments:
        extra += ["--dump-at", m["spec"], str(pc_png[m["name"]])]
    try:
        extra += ["--exit-after-dumps", *game_run.disc_args(a.cue, []), *card_opts]
        if a.cd_timing:
            extra += ["--cd-timing", a.cd_timing]
        scratch = tempfile.TemporaryDirectory(prefix="frame-input-", dir=log.parent) if presses else nullcontext()
        with scratch as work:
            if work is not None:
                script = Path(work) / "frame.press"
                script.write_text(pressscript.format_script(presses, min_hold=1))
                extra += ["--press-file", str(script)]
            ok, msg = game_run.run(program, a.timeout, log, extra)
    except (OSError, game_run.SetupError) as e:
        print(f"pc-frame: {e}" if str(e).startswith("skipped") else f"pc-frame: error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"pc-frame: interrupted by signal {e.signum}: the program's process group was stopped", file=sys.stderr)
        return 128 + e.signum
    text = log.read_text(errors="replace")
    if msg.startswith("pc-game: setup error:"):
        print(msg.replace("pc-game:", "pc-frame:", 1), file=sys.stderr)
        return 2
    got = parse_pc_log(text)
    if text.count("pc_game: dumped moment ") != len(got):
        print(f"pc-frame: FAIL (a `dumped moment` line of the program does not parse: log {log})")
        return 1
    if "dumps done" in msg and len(got) != len(moments):
        print(f"pc-frame: FAIL (the program ended after its dumps with {len(got)} of {len(moments)} pictures: log {log})")
        return 1
    # how the run ended: a stop at a stub or the end after the last dump are normal; the rest is a failure of the run itself
    normal = ok and (msg.startswith("pc-game: stopped at ") or "dumps done" in msg)
    missed = game_run.MISSED_MOMENT_RE.findall(text)
    if not normal and not (not ok and missed and msg.startswith("pc-game: FAIL (--dump-at")):
        print(f"pc-frame: FAIL ({msg.removeprefix('pc-game: ')}; log {log})")
        return 1
    ended = msg.removeprefix("pc-game: ")
    n_match = n_ack = n_bad = n_pending = 0
    if presses:
        reached = [m for m in moments if m["spec"] in got]
        if reached:
            last = max(reached, key=lambda m: redux[m["name"]]["pass"])
            pc_events = parse_pc_press_events(text)
            for e in pc_events:
                if (not 1 <= e["k"] <= len(presses) or e["spec"] != presses[e["k"] - 1]["spec"]
                        or e["buttons"] != presses[e["k"] - 1]["button"]):
                    print(f"DIFF    input: the PC pressed {e['spec']} {e['buttons']} as press {e['k']}, which is not what was asked")
                    n_bad += 1
            for problem in compare_press_events(presses, ref_events, pc_events, redux[last["name"]]["pass"], got[last["spec"]]["pass"]):
                print(f"DIFF    input: {problem}")
                n_bad += 1
    for m in moments:
        name, spec = m["name"], m["spec"]
        pc = got.get(spec)
        if pc is None:
            n_pending += 1
            print(f"PENDING {name} ({spec}): the PC run did not reach it ({ended})")
            continue
        try:
            w, h, pc_rgb = rf.read_png(pc_png[name].read_bytes())
        except (OSError, ValueError) as e:
            print(f"pc-frame: error: {pc_png[name]}: {e}", file=sys.stderr)
            return 2
        rec = redux[name]
        state = state_problems(pc, rec)
        if (w, h) != (rec["w"], rec["h"]) and not (pc["off"] and rec["off"]):      # a blanked display is black whatever its size
            n_bad += 1
            print(f"DIFF    {name} ({spec}): the display area is {w}x{h} on the PC and {rec['w']}x{rec['h']} in Redux"
                  + ("; state: " + "; ".join(state) if state else ""))
            continue
        if (w, h) != (rec["w"], rec["h"]):
            d, idx = None, []                                   # both displays are off: black on both sides
        else:
            d, idx = compare_pixels(pc_rgb, redux_rgb[name], w, h)
        if d is not None:
            try:
                rf.publish_bytes(diff_png[name], rf.png_bytes(w, h, diff_picture(redux_rgb[name], idx, w, h)), "a diff picture")
            except SetupError as e:
                print(f"pc-frame: error: {e}", file=sys.stderr)
                return 2
        d_alt = None
        if name in acks and acks[name].alt:
            alt_name = acks[name].alt
            if (w, h) != (redux[alt_name]["w"], redux[alt_name]["h"]):
                d_alt = Diff(w * h, (0, 0, w - 1, h - 1), 255)
            else:
                d_alt, _ = compare_pixels(pc_rgb, redux_rgb[alt_name], w, h)
        status, lines = judge(name, spec, d, state, acks, bool(pc["off"] and rec["off"]), d_alt)
        print("\n".join(lines))
        if status == "match":
            n_match += 1
        elif status == "ack":
            n_ack += 1
        else:
            n_bad += 1
    return [n_match, n_ack, n_bad, n_pending]

if __name__ == "__main__":
    sys.exit(main())
