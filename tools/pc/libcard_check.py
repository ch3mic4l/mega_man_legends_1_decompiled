#!/usr/bin/env python3
"""The replay check of the memory-card HLE against the retained Redux captures (docs/pc-card.md, "Memory card", "T5: replay check";
`make pc-libcard`; needs `make pc` (the program), `make` (the plan resolves against `build/us/main.elf`) and the retained logs of
`tools/pc/redux_libcard.py` in `build/pc/libcard/`; it never runs Redux).

    .venv/bin/python tools/pc/libcard_check.py [--set NAME ...] [--variant V ...] [--program build/pc/pc_cardtest] [--out build/pc/libcard-check]
                                               [--acknowledged FILE] [--no-build] [--mutants] [--suggest] [--data] [--table]

For every retained variant of a capture set (`config/pc_libcard_acknowledged.yaml`, `sets:`: a directory of `<variant>.log` files, the BIOS the
capture ran on) the plan of `redux_libcard.py` (the same code that validated the capture) is written as an input of
`pc_cardtest --libcard-replay IN OUT`: the card calls in the log's order, on one model, with the images the variant started with. The
program plays them through `src/pc/psyq/libcard.c` with a sink that records the `UnDeliverEvent` calls of the vector-visible (software class)
part and of the internal (hardware class) part apart, and with a counterpart of the probe's `r_wait_all`. This script judges what it wrote
against the log by the rules of the design note (2.4): the model's state is carried from step to step (the logged start vector is a check:
exact outside an asynchronous unit, where a mismatch is reported and the replay goes on from the logged vector, and a lag subset inside it);
C1 the return of every card call, C2 the end vector, C3 the set and number of events a wait took (the order is not compared), C4 an
asynchronous call's own end vector (counted), C5 the `UnDeliverEvent` pairs the log shows through the B vector against the model's
vector-visible list, plus the check that no logged pair is hardware class. A difference the acknowledged list covers is `ACK`; any other is
`FAIL`; a count that changed is a `FAIL` too. `--mutants` runs the seven changed HLEs of the design (each must fail some step); `--suggest`
prints the counts as the list's YAML; `--data` also compares what a read brought back and the directory entries (beyond C1-C5; not
part of the check: it finds the 16 attribute differences of the `present` and `swapped` captures, see the doc). Nothing of a card or of RAM is printed: numbers, names and steps.

Last line `pc-libcard: PASS (...)` / `pc-libcard: FAIL (...)`; exit 0 / 1 / 2 setup error (a missing log, program or plan input, a malformed
list, an unusable output path). The same output-path rules as `pc-cd`.
"""
import argparse
import collections
import os
import re
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import cd_check  # noqa: E402
import group_run  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import mcd_inspect  # noqa: E402
import redux_libcard as rc  # noqa: E402
from cd_check import SetupError  # noqa: E402

ACK_FILE = ROOT / "config" / "pc_libcard_acknowledged.yaml"
PROGRAM = "build/pc/pc_cardtest"
TIMEOUT = 120
READY = 0x4000
SW_CLASS, HW_CLASS = 0xF4000001, 0xF0000011
UNDELIVER_FN = 32
NEV = 8
SET_NAME = re.compile(r"[A-Za-z0-9][A-Za-z0-9_-]*")

SETUP_STEPS = ("ResetCallback", "InitPAD", "StartPAD", "r_setup_events")
PASS_STEPS = ("VSync", "ChangeClearPAD")
ASYNC_STEPS = ("_card_info", "_card_load", "_card_clear", "_card_write")
WAIT_STEP, PEEK_STEP = "r_wait_all", "r_peek"
KIND_OF = {"InitCARD": "init_card", "StartCARD": "start_card", "_bu_init": "bu_init", "_card_info": "info", "_card_load": "load",
           "_card_clear": "clear", "_card_write": "cwrite", "_new_card": "new_card", "open": "open", "close": "close", "read": "read",
           "write": "fwrite", "format": "format", "firstfile": "first", "nextfile": "next"}

# the classes of acknowledged difference, in the order the design lists them, and what each is judged on
CLASSES = ("times", "async-own-vector", "hit-order", "load-incomplete", "load-hw-ioe-reset", "info-refused")
# the classes of the step list (`steps:` of the acknowledged list): differences of the T1 captures that the design's rules do not cover, each
# listed by its set, variant, step index and tag with the problems the judge finds there (the list is data: a changed step fails)
STEP_CLASSES = ("hw-decay", "late-delivery", "past-end", "ready-incomplete")
ALL_CLASSES = CLASSES + STEP_CLASSES
COUNTED = ALL_CLASSES[1:]
# the seven changed HLEs of the design (2.4) and the failing steps it recorded for them on the five OpenBIOS captures
DESIGN_FIVE = ("present", "swapped", "nocard", "infoq", "loadq")       # the OpenBIOS captures behind the design note's mutant counts
MUTANTS = (("info-sw-only", 29), ("clear-sw", 10), ("write-sw-left", 16), ("closenext-hw-clear", 36), ("closenext-no-vector", 36),
           ("first-no-vector", 17), ("internal-via-vector", 2))


# --- the plan's steps -------------------------------------------------------------------------------------------------------------

def step_class(p):
    """setup | pass | async | wait | peek | card, from the plan step's function name."""
    f = p["fname"]
    if f in SETUP_STEPS:
        return "setup"
    if f in PASS_STEPS:
        return "pass"
    if f in ASYNC_STEPS:
        return "async"
    if f == WAIT_STEP:
        return "wait"
    if f == PEEK_STEP:
        return "peek"
    if f in KIND_OF:
        return "card"
    raise SetupError(f"step {p['tag']}: {f} is not a call the replay knows")


def string_table(plan):
    """{address: text} of the C strings the plan writes into RAM before its first step (the names and patterns the calls take)."""
    out = {}
    for addr, data in plan[0]["pre"]:
        if data.endswith(b"\0") and data[:-1].isascii() and data[:-1] and b"\0" not in data[:-1]:
            out[addr] = data[:-1].decode()
    return out


def ready_mask(words):
    return sum(1 << i for i, w in enumerate(words) if w == READY)


def wait_mask_arg(p):
    return p["args"][2] if len(p["args"]) > 2 else 0xFF


def replay_input(plan, logs, slots, resync_end=True):
    """The program's input text: the slots (`none`, `fresh` or `file PATH`, index 0 = slot 1), then one `op` line per step. A step's start
    mask is given (`s=`) where the judge's check is exact, so the model resumes from the logged vector there; inside an asynchronous unit
    it is `-` and the model keeps its own state. The end mask (`e=`) is the logged end vector of every step the judge compares it on (a card
    call, a wait): a difference is reported by that step once, and the model goes on from the logged vector (an asynchronous call's own end
    and the pass-through steps keep the model's); `resync_end=False` gives no `e=` at all: the design's carried-state replay, which the changed
    HLEs run on (a wrong end vector then shows again in the steps after it, so their failing-step counts are the design's)."""
    strings = string_table(plan)
    lines = ["libcard-replay 1"]
    for n, s in enumerate(slots, 1):
        lines.append(f"slot {n} {s}")
    unit = False
    for k, (p, lg) in enumerate(zip(plan, logs)):
        cls = step_class(p)
        if cls == "setup":
            if p["fname"] == "r_setup_events":
                lines.append(f"op {k} s=- e=- setup")
            continue
        start = ready_mask(lg.evs_call) if lg.evs_call is not None else None
        if start is None:
            raise SetupError(f"step {k} {p['tag']}: no start vector in the log")
        s = "-" if unit else f"{start}"
        a = lg.args
        opts = ""
        for tag, addr, n in p["hashes"]:
            if tag == "dst":
                opts += f" hash={n}"
        if p["look"]:
            opts += " look"
        if p["fill"]:
            opts += " fill=D" if p["fill"][0][0] == rc.DIR else f" fill={p['fill'][0][1]}"
        f = p["fname"]
        if cls == "pass":
            body = "pass"
        elif cls == "wait":
            body = f"wait {wait_mask_arg(p)}"
        elif cls == "peek":
            body = f"peek {p['args'][1]}"
        elif f == "InitCARD":
            body = f"init_card {p['args'][0]}"
        elif f in ("StartCARD", "_bu_init", "_new_card"):
            body = KIND_OF[f]
        elif f in ("_card_info", "_card_load", "_card_clear"):
            body = f"{KIND_OF[f]} {p['args'][0]}"
        elif f == "_card_write":
            body = f"cwrite {p['args'][0]} {p['args'][1]}"
        elif f == "open":
            name = strings.get(p["args"][0])
            if name is None:
                raise SetupError(f"step {k} {p['tag']}: the name's address is not one of the plan's strings")
            body = f"open {name} {p['args'][1]}"
        elif f == "close":
            body = f"close {a[0]}"
        elif f in ("read", "write"):
            body = f"{KIND_OF[f]} {a[0]} {p['args'][2]}"
        elif f == "format":
            body = f"format {strings[p['args'][0]]}"
        elif f == "firstfile":
            body = f"first {strings[p['args'][0]]}"
        else:
            body = "next"
        e = f"{ready_mask(lg.evs_idle)}" if resync_end and cls in ("card", "wait") else "-"
        lines.append(f"op {k} s={s} e={e} {body}{opts}")
        if cls == "async":
            unit = True
        elif cls in ("wait", "card"):
            unit = False
    return "\n".join(lines) + "\n"


# --- the program's output ---------------------------------------------------------------------------------------------------------

def parse_pairs(text):
    if text == "-":
        return []
    out = []
    for t in text.split(","):
        m = re.fullmatch(r"([0-9A-F]{8}):([0-9A-F]{4})", t)
        if not m:
            raise ValueError(f"bad pair {t!r}")
        out.append((int(m.group(1), 16), int(m.group(2), 16)))
    return out


def parse_out(text):
    """{step index: dict} from the program's lines (see replay.c)."""
    out = {}
    for ln in text.splitlines():
        m = re.fullmatch(r"(\d+) ret=([0-9A-F]+|-) start=([0-9A-F]+) end=([0-9A-F]+) sync=(\d) v=(\S+) i=(\S+) mask=([0-9A-F]+) hits=(\d+) "
                         r"seen=(\S+) dst=([0-9A-F]{8}) dent=([0-9A-F]{8})", ln)
        if not m:
            raise ValueError(f"bad replay line: {ln!r}")
        k = int(m.group(1))
        if k in out:
            raise ValueError(f"step {k} twice")
        out[k] = dict(ret=None if m.group(2) == "-" else int(m.group(2), 16), start=int(m.group(3), 16), end=int(m.group(4), 16),
                      sync=int(m.group(5)), v=parse_pairs(m.group(6)), i=parse_pairs(m.group(7)), mask=int(m.group(8), 16),
                      hits=int(m.group(9)), seen=[] if m.group(10) == "-" else [int(x) for x in m.group(10).split(",")],
                      dst=int(m.group(11), 16), dent=int(m.group(12), 16))
    return out


# --- the judge ----------------------------------------------------------------------------------------------------------------------

class Result:
    """One step's verdict: `status` setup / pass / ack / fail, the acknowledged classes it fell under, and what failed."""

    def __init__(self, k, tag, cls):
        self.k, self.tag, self.cls = k, tag, cls
        self.acks, self.problems = [], []

    @property
    def status(self):
        if self.cls == "setup":
            return "setup"
        return "fail" if self.problems else ("ack" if self.acks else "pass")


def fnv1a(data):
    return rc.fnv1a(data)


def wait_list_problems(who, seen, mask, hits, allowed):
    """What is wrong with one wait's own record (the log's or the replay's): an event index out of 0-7 or taken twice, a mask that is not the
    set of the events taken, an event outside the wait's mask, a hit count that is not the number of events taken."""
    out = []
    if any(not 0 <= i < NEV for i in seen) or len(set(seen)) != len(seen):
        return [f"{who}: events taken {seen} are not distinct event indices"]
    if sum(1 << i for i in seen) != mask:
        out.append(f"{who}: the mask {mask:X} is not the set of the events taken {seen}")
    if sum(1 << i for i in seen) & ~allowed:
        out.append(f"{who}: an event outside the wait's mask {allowed:X} was taken")
    if len(seen) != hits:
        out.append(f"{who}: the hit count {hits} is not the number of events taken ({len(seen)})")
    return out


def judge(plan, logs, outs, data=False):
    """[Result] for every step of a capture: `plan` and `logs` as `redux_libcard` gives them, `outs` the parsed replay. `data`: also compare
    what a read brought back and the directory entries (beyond the design's C1-C5: `--data`)."""
    res = []
    unit = None                      # the open asynchronous unit: dict(call=Result, fname, slot_after_load)
    last_card = None                 # the function name of the last card call (not a wait, VSync or peek)
    for k, (p, lg) in enumerate(zip(plan, logs)):
        cls = step_class(p)
        r = Result(k, p["tag"], cls)
        res.append(r)
        if cls == "setup":
            continue
        o = outs.get(k)
        if o is None:
            r.problems.append("the replay has no line for the step")
            continue
        f = p["fname"]
        lstart, lend = ready_mask(lg.evs_call), ready_mask(lg.evs_idle)
        # the start check
        if unit is None:
            if o["start"] != lstart:
                r.problems.append(f"start vector: model {o['start']:02X}, log {lstart:02X}")
        elif lstart & ~o["start"]:
            r.problems.append(f"start vector (lag): the log has {lstart & ~o['start']:02X} ready that the model lacks")
        # C5, and the hardware-class check
        logged = {(a0, a1) for fn, a0, a1, _a2, _t in lg.kb if fn == UNDELIVER_FN}
        if any(c == HW_CLASS for c, _s in logged):
            r.problems.append("the log shows a hardware-class UnDeliverEvent through the vector")
        if logged != set(o["v"]):
            r.problems.append(f"vector-visible UnDeliverEvent pairs: model {len(set(o['v']))}, log {len(logged)}")
        ret = lg.ret[0] if lg.ret else None
        if cls == "async":
            # C1 (the call's return), C4 counted
            if f == "_card_info" and ret == 0 and o["ret"] == 1 and last_card == "_card_load":
                r.acks.append("info-refused")
            elif ret != o["ret"]:
                r.problems.append(f"return: model {o['ret']:X}, log {ret:X}")
            r.acks.append("async-own-vector")
            unit = dict(call=r, fname=f, refused="info-refused" in r.acks)
            last_card = f
            continue
        if cls == "card":
            if f in ("firstfile", "nextfile"):
                same = (ret != 0) == (o["ret"] != 0)
            elif f == "_new_card":
                same = True
            else:
                same = ret == o["ret"]
            if not same:
                r.problems.append(f"return: model {o['ret']:X}, log {ret:X}")
            if o["end"] != lend:
                r.problems.append(f"end vector: model {o['end']:02X}, log {lend:02X}")
            if data:
                for tag, (_addr, n, h) in lg.hashes.items():
                    if tag == "dst" and o["dst"] != h:
                        r.problems.append("the data read back differs")
                if "dirent" in lg.mem and o["dent"] != fnv1a(lg.mem["dirent"][1]):
                    r.problems.append("the directory entry differs")
            unit = None
            last_card = f
        elif cls == "wait":
            w = lg.wait
            lm, mm = w["mask"], o["mask"]
            if ret is not None and ret != lm:
                r.problems.append(f"the log's return {ret:X} is not its mask {lm:X}")
            # both waits are validated before any acknowledgement applies: the events taken are distinct indices of the wait's mask, the mask is
            # their set, the hit count their number (and the replay's return is its mask)
            bad = wait_list_problems("log", w["seen"], lm, w["hits"], wait_mask_arg(p))
            bad += wait_list_problems("replay", o["seen"], mm, o["hits"], wait_mask_arg(p))
            if o["ret"] != mm:
                bad.append(f"replay: the return {o['ret']:X} is not its mask {mm:X}")
            r.problems += bad
            ext = mm & ~lm
            if lm == mm:
                if sorted(w["seen"]) != sorted(o["seen"]):
                    r.problems.append(f"events taken: model {o['seen']}, log {w['seen']}")
                elif w["seen"] != o["seen"] and not bad:
                    r.acks.append("hit-order")
            elif not bad and lm & ~mm == 0 and unit is not None and unit["fname"] == "_card_load" and (lm, mm) == (0x10, 0x11):
                r.acks.append("load-incomplete")                 # the model has taken bit 0 too: exactly that one event more
            elif not bad and lm & ~mm == 0 and unit is not None and unit["fname"] == "_card_load" and (lm, mm) == (0x01, 0x11):
                r.acks.append("load-hw-ioe-reset")
            elif not bad and lm & ~mm == 0 and unit is not None and unit["fname"] == "_card_info" and unit["refused"] and (lm, mm) == (0x10, 0x11):
                r.acks.append("info-refused-wait")
            else:
                r.problems.append(f"wait mask: model {mm:02X}, log {lm:02X}")
            if o["end"] != lend:
                r.problems.append(f"end vector: model {o['end']:02X}, log {lend:02X}")
            if data:
                for tag, (_addr, n, h) in lg.hashes.items():
                    if tag == "dst" and o["dst"] != h:
                        r.problems.append("the data read back differs")
            unit = None
        elif cls == "peek":
            if ret != o["ret"]:
                r.problems.append(f"peek: model {o['ret']:X}, log {ret:X}")
        # pass-through steps: the checks above are all there are
    return res


def apply_steps(sname, variant, res, steps, used):
    """Moves a failing step to its list entry's class when the list names this very step (tag) and exactly the problems the judge found."""
    for r in res:
        e = steps.get((sname, variant, r.k))
        if r.status == "fail" and e is not None and e["tag"] == r.tag and e["problems"] == r.problems:
            r.acks = [e["class"]]
            r.problems = []
            used.add((sname, variant, r.k))


def tally(res):
    """Counts of one capture: steps by verdict, the acknowledged classes by step."""
    c = collections.Counter(r.status for r in res)
    acks = collections.Counter()
    for r in res:
        if r.status == "setup":
            continue
        for a in r.acks:
            acks[a] += 1
    return c, acks


# --- the acknowledged list ----------------------------------------------------------------------------------------------------------

def load_acknowledged(path):
    """(sets, classes, steps) from the list: `sets` {name: dict(dir, bios or None, variants [..])}, `classes` {class: dict(reason, counts)},
    `steps` {(set, variant, step index): entry}."""
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise SetupError(f"acknowledged list {path}: {e}") from e

    def bad(msg):
        raise SetupError(f"acknowledged list {path}: {msg}")

    if not isinstance(doc, dict) or not {"sets", "acknowledged", "steps"} <= set(doc) <= {"sets", "acknowledged", "steps", "refused"} \
            or not isinstance(doc["sets"], dict) or not isinstance(doc["acknowledged"], dict) or not doc["sets"] \
            or not isinstance(doc["steps"], list) or not isinstance(doc.get("refused", []), list):
        bad("expected a mapping with the keys `sets`, `acknowledged`, `steps` and optionally `refused`")
    sets = {}
    for name, e in doc["sets"].items():
        if not isinstance(name, str) or not SET_NAME.fullmatch(name):
            bad(f"set name {name!r}: one path component of letters, digits, `_` and `-` (it names a directory under the output directory)")
        if not isinstance(e, dict) or set(e) != {"dir", "bios", "variants"} or not isinstance(e["dir"], str) \
                or not (e["bios"] is None or isinstance(e["bios"], str)) or not isinstance(e["variants"], list) or not e["variants"] \
                or not all(isinstance(v, str) and v in rc.VARIANT_CASES for v in e["variants"]) or len(set(e["variants"])) != len(e["variants"]):
            bad(f"set {name!r} needs `dir`, `bios` (the BIOS text of the capture's .bios file, or null: none recorded) and `variants` "
                f"(distinct names of retained variants)")
        sets[name] = e
    classes = {}
    for name, e in doc["acknowledged"].items():
        if name not in ALL_CLASSES:
            bad(f"{name!r} is not one of the classes {', '.join(ALL_CLASSES)}")
        if not isinstance(e, dict) or not isinstance(e.get("reason"), str) or not e["reason"].strip():
            bad(f"{name!r} needs a `reason`")
        if name == "times":
            if set(e) != {"reason"}:
                bad("`times` is not counted: only a `reason`")
            classes[name] = dict(reason=e["reason"], counts={})
            continue
        if set(e) != {"reason", "counts"} or not isinstance(e["counts"], dict):
            bad(f"{name!r} needs `reason` and `counts` ({{set: {{variant: n}}}})")
        for sname, per in e["counts"].items():
            if sname not in sets or not isinstance(per, dict):
                bad(f"{name!r}: counts for {sname!r}: not a set of this list, or not a mapping")
            for v, n in per.items():
                if v not in sets[sname]["variants"] or not isinstance(n, int) or isinstance(n, bool) or n < 1:
                    bad(f"{name!r}: {sname}/{v}: a variant of the set with a positive integer count")
        classes[name] = dict(reason=e["reason"], counts=e["counts"])
    missing = [c for c in ALL_CLASSES if c not in classes]
    if missing:
        bad(f"missing classes: {', '.join(missing)}")
    steps = {}
    for e in doc["steps"]:
        if not isinstance(e, dict) or set(e) != {"set", "variant", "step", "tag", "class", "problems"}:
            bad("a `steps` entry needs `set`, `variant`, `step`, `tag`, `class` and `problems`")
        if e["set"] not in sets or e["variant"] not in sets[e["set"]]["variants"] or not isinstance(e["step"], int) \
                or isinstance(e["step"], bool) or e["step"] < 0 or not isinstance(e["tag"], str) or e["class"] not in STEP_CLASSES \
                or not isinstance(e["problems"], list) or not e["problems"] or not all(isinstance(x, str) for x in e["problems"]):
            bad(f"a `steps` entry is malformed or names an unknown set, variant or class: {e!r}")
        key = (e["set"], e["variant"], e["step"])
        if key in steps:
            bad(f"step {key} is listed twice")
        steps[key] = e
    refused = {}
    for e in doc.get("refused", []):
        if not isinstance(e, dict) or set(e) != {"set", "variant", "message", "reason"} or e["set"] not in sets \
                or e["variant"] not in sets[e["set"]]["variants"] or not all(isinstance(e[k], str) and e[k].strip() for k in ("message", "reason")):
            bad(f"a `refused` entry needs `set`, `variant` (of the set), `message` and `reason`: {e!r}")
        if (e["set"], e["variant"]) in refused:
            bad(f"{e['set']}/{e['variant']} is listed twice under `refused`")
        refused[(e["set"], e["variant"])] = e
    return sets, classes, steps, refused


def count_key(a):
    """The list's class a step's acknowledgement is counted under (the refused wait is part of `info-refused`)."""
    return "info-refused" if a in ("info-refused", "info-refused-wait") else a


def count_problems(setname, per_variant, classes):
    """Lines for every acknowledged count that is not the list's, and for a class counted that is not listed."""
    out = []
    for cls in COUNTED:
        want = classes[cls]["counts"].get(setname, {})
        got = {}
        for v, acks in per_variant.items():
            n = sum(c for a, c in acks.items() if count_key(a) == cls)
            if n:
                got[v] = n
        for v in sorted(set(want) | set(got)):
            if want.get(v, 0) != got.get(v, 0):
                out.append(f"count {setname}/{v} {cls}: the list says {want.get(v, 0)}, the replay found {got.get(v, 0)}")
    return out


# --- running ------------------------------------------------------------------------------------------------------------------------

def publish(path, data, what):
    """`data` as the plain file `path` under build/, through the confined writer (no link followed, one hard link, all or nothing)."""
    buildpath.publish_confined(path, data, what, build=ROOT / "build", error=SetupError)


def slots_for(variant, outdir):
    """The `slot` words of the replay input: `fresh`, `none` or `file PATH` for the image the variant starts with (as redux_libcard
    hands them to Redux): slot 1 from VARIANT_IMAGES or Redux's own fresh card, slot 2 the same unless the variant leaves it empty."""
    images = rc.VARIANT_IMAGES.get(variant, {})
    out = []
    for s in (0, 1):
        if (s == 1 and variant in rc.SLOT2_EMPTY) or (s == 0 and variant in rc.SLOT1_EMPTY):
            out.append("none")
        elif s in images:
            path = outdir / f"{variant}.slot{s + 1}.mcd"
            publish(path, rc.variant_image(images[s]), "the slot image")
            out.append(f"file {path}")
        else:
            out.append("fresh")
    return out


def run_refused(program, in_path, out_path, log, message, timeout=None):
    """The replay of a variant the model refuses on purpose (a `refused` entry): the program must stop with a signal or a non-zero exit and
    say `message` on stderr. Returns the problems found (none: it refused as listed). A timeout is a setup error, as in `run_program`. The
    program runs under `group_run` (its own process group, cleaned up on a timeout, an exit and a terminating signal)."""
    argv = ["nice", "-n", "10", str(program), "--libcard-replay", str(in_path), str(out_path)]
    r = group_run.run_captured(argv, TIMEOUT if timeout is None else timeout, cwd=ROOT)
    if r.timed_out:
        raise SetupError(f"the replay timed out after {TIMEOUT if timeout is None else timeout} s")
    log.write(f"== {' '.join(argv[3:])}: exit {r.returncode} (expected: refusal {message!r})\n{r.stdout}{r.stderr}")
    if r.returncode == 0:
        return ["the model did not refuse (the replay ran to the end)"]
    if message not in r.stderr:
        return [f"the replay stopped (exit {r.returncode}) without the listed message {message!r}"]
    return []


def run_program(program, in_path, out_path, log, mutant=None, timeout=None):
    argv = ["nice", "-n", "10", str(program), "--libcard-replay", str(in_path), str(out_path)] + (["--mutant", mutant] if mutant else [])
    r = group_run.run_captured(argv, TIMEOUT if timeout is None else timeout, cwd=ROOT)
    if r.timed_out:
        raise SetupError(f"the replay timed out after {TIMEOUT if timeout is None else timeout} s")
    log.write(f"== {' '.join(argv[3:])}: exit {r.returncode}\n{r.stdout}{r.stderr}")
    if r.returncode != 0:
        raise SetupError(f"the replay exits {r.returncode}: {cd_check.last_line(r.stdout) or cd_check.last_line(r.stderr)}")


def load_capture(dirpath, variant, bios):
    d = Path(dirpath)
    path = d / f"{variant}.log"
    if not path.is_file():
        raise SetupError(f"{cd_check.label_of(path)} is missing (a retained capture of tools/pc/redux_libcard.py)")
    if bios is not None:
        b = d / f"{variant}.bios"
        if not b.is_file() or bios not in b.read_text():
            raise SetupError(f"{cd_check.label_of(path)}: not a capture on {bios} (its .bios file says otherwise or is missing)")
    problems, logs = rc.revalidate(variant, path)
    if problems:
        raise SetupError(f"{cd_check.label_of(path)} does not validate against its plan: {problems[0]}")
    return rc.capture_plan(variant), logs


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--set", action="append", default=[], metavar="NAME", help="a capture set of the list (default: every set whose directory exists)")
    ap.add_argument("--variant", action="append", default=[], metavar="V", help="only these variants (no count check)")
    ap.add_argument("--program", default=PROGRAM)
    ap.add_argument("--out", default="build/pc/libcard-check")
    ap.add_argument("--acknowledged", default=str(ACK_FILE), metavar="FILE")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    ap.add_argument("--mutants", action="store_true", help="also run the seven changed HLEs: each must fail a step")
    ap.add_argument("--suggest", action="store_true", help="print the counts found as the list's `counts` YAML")
    ap.add_argument("--data", action="store_true", help="also compare the data a read brings back and the directory entries (beyond C1-C5)")
    ap.add_argument("--table", action="store_true", help="print the steps of each set by class (the design's table)")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except (SetupError, OSError, ValueError, KeyError, yaml.YAMLError) as e:
        print(f"pc-libcard: setup error: {e}")
        return 2
    except group_run.Terminated as e:
        print(f"pc-libcard: stopped by signal {e.signum}")
        return 128 + e.signum


def planned_outputs(chosen, sets, variants_arg, mutants):
    """Every file the run writes under the output directory, as (set, name): the replay input, the two slot images, the program's output and
    each changed HLE's output, per variant; a variant not of its set is a setup error."""
    files = []
    for sname in chosen:
        for v in variants_arg or sets[sname]["variants"]:
            if v not in sets[sname]["variants"]:
                raise SetupError(f"--variant {v}: not a variant of set {sname}")
            names = [f"{v}.in", f"{v}.out", f"{v}.slot1.mcd", f"{v}.slot2.mcd"] + \
                ([f"{v}.mut.in"] + [f"{v}.{m}.out" for m, _n in MUTANTS] if mutants else [])
            files += [(sname, n) for n in names]
    return files


def check(args):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    sets, classes, steps, refused = load_acknowledged(args.acknowledged)
    chosen = args.set or [n for n, s in sets.items() if (ROOT / s["dir"]).is_dir()]
    for n in chosen:
        if n not in sets:
            raise SetupError(f"--set {n}: not a set of the list ({', '.join(sets)})")
        if not (ROOT / sets[n]["dir"]).is_dir():
            raise SetupError(f"set {n}: {sets[n]['dir']} does not exist")
    if not chosen:
        raise SetupError("no capture set to replay: none of the list's directories exists (tools/pc/redux_libcard.py writes them)")
    # everything the run will write is judged before anything is created, built or started: the log, each set's directory (no link on the
    # way, its generated entries plain single-link files) and every generated file in it
    cd_check.preflight(out, ["libcard_check.log"] + [f"{sn}/{n}" for sn, n in planned_outputs(chosen, sets, args.variant, args.mutants)],
                       [(sn, ("*.in", "*.out", "*.mcd")) for sn in chosen])
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{cd_check.label_of(program)}: not built")
    failures = 0
    n_refused = 0
    totals = collections.Counter()
    suggest = {c: {} for c in COUNTED}
    mutant_rows = {m: collections.defaultdict(int) for m, _n in MUTANTS}
    with cd_check.open_log(out / "libcard_check.log") as log:
        for sname in chosen:
            s = sets[sname]
            variants = args.variant or s["variants"]
            sd = cd_check.under_build(out / sname)
            sd.mkdir(parents=True, exist_ok=True)
            per_variant, set_counts, used = {}, collections.Counter(), set()
            for v in variants:
                plan, logs = load_capture(ROOT / s["dir"], v, s["bios"])
                in_path, out_path = sd / f"{v}.in", sd / f"{v}.out"
                publish(in_path, replay_input(plan, logs, slots_for(v, sd)), "the replay input")
                if (sname, v) in refused:
                    for pr in run_refused(program, in_path, out_path, log, refused[(sname, v)]["message"]):
                        line = f"FAIL {sname}/{v}: {pr}"
                        print(line)
                        log.write(line + "\n")
                        failures += 1
                    n_refused += 1
                    print(f"{sname}/{v}: {len(plan)} steps captured and valid; the model refuses it as listed ({refused[(sname, v)]['message']})")
                    continue
                run_program(program, in_path, out_path, log)
                res = judge(plan, logs, parse_out(out_path.read_text()), args.data)
                if not args.data:
                    apply_steps(sname, v, res, steps, used)
                c, acks = tally(res)
                per_variant[v] = acks
                set_counts.update(c)
                for r in res:
                    for pr in r.problems:
                        line = f"FAIL {sname}/{v} step {r.k} {r.tag}: {pr}"
                        print(line)
                        log.write(line + "\n")
                n_steps = sum(c.values())
                print(f"{sname}/{v}: {n_steps} steps: {c['pass']} pass, {c['ack']} acknowledged, {c['fail']} failing, {c['setup']} setup")
                failures += c["fail"]
                if args.table:
                    cls_n = collections.Counter(r.cls for r in res)
                    print(f"    {dict(cls_n)}")
                if args.mutants:
                    mut_in = sd / f"{v}.mut.in"
                    publish(mut_in, replay_input(plan, logs, slots_for(v, sd), resync_end=False), "the replay input of the changed HLEs")
                    for m, _n in MUTANTS:
                        m_out = sd / f"{v}.{m}.out"
                        run_program(program, mut_in, m_out, log, m)
                        mres = judge(plan, logs, parse_out(m_out.read_text()), args.data)
                        if not args.data:
                            apply_steps(sname, v, mres, steps, set())
                        mutant_rows[m][(sname, v)] = sum(1 for r in mres if r.status == "fail")
            totals.update(set_counts)
            if args.suggest:
                for cls in COUNTED:
                    for v, acks in per_variant.items():
                        n = sum(c for a, c in acks.items() if count_key(a) == cls)
                        if n:
                            suggest[cls].setdefault(sname, {})[v] = n
            if not args.data:
                for key, e in sorted(steps.items()):
                    if key[0] == sname and key[1] in variants and key not in used:
                        line = f"FAIL listed step {sname}/{key[1]} step {key[2]} {e['tag']}: it does not differ as listed ({'; '.join(e['problems'])})"
                        print(line)
                        log.write(line + "\n")
                        failures += 1
            if not args.variant:
                for ln in count_problems(sname, per_variant, classes):
                    print("FAIL " + ln)
                    log.write("FAIL " + ln + "\n")
                    failures += 1
            print(f"{sname}: {sum(set_counts.values())} steps: {set_counts['pass']} pass, {set_counts['ack']} acknowledged, "
                  f"{set_counts['fail']} failing, {set_counts['setup']} setup")
        if args.mutants:
            for m, design in MUTANTS:
                by_set = collections.defaultdict(int)
                five = 0
                for (sname, v), n in mutant_rows[m].items():
                    by_set[sname] += n
                    if sname == "openbios" and v in DESIGN_FIVE:
                        five += n
                total = sum(by_set.values())
                print(f"mutant {m}: " + ", ".join(f"{sname} {n}" for sname, n in sorted(by_set.items()))
                      + f" failing steps (the design's five OpenBIOS captures: {five}, design note: {design})")
                if total == 0:
                    print(f"FAIL mutant {m}: no step fails, the check would not see it")
                    failures += 1
    if args.suggest:
        print("# suggested counts")
        print(yaml.safe_dump({k: v for k, v in suggest.items()}, sort_keys=True))
    n = sum(totals.values())
    if failures:
        print(f"pc-libcard: FAIL ({failures} finding(s) in {n} steps of {len(chosen)} set(s); log {cd_check.label_of(out / 'libcard_check.log')})")
        return 1
    print(f"pc-libcard: PASS ({n} steps in {len(chosen)} set(s): {totals['pass']} pass, {totals['ack']} acknowledged, 0 failing, "
          f"{totals['setup']} setup" + (f"; {n_refused} refused as listed" if n_refused else "") + f"; sets {', '.join(chosen)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
