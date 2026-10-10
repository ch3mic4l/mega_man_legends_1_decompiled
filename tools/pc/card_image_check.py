#!/usr/bin/env python3
"""Card images across Redux's BIOS and the HLE, both directions (docs/pc-card.md, "Memory card", "T6: images across"; M7 task 19, T6).

    .venv/bin/python tools/pc/card_image_check.py [--write-images] [--captures DIR] [--out DIR] [--program PATH] [--no-build]

`make pc-card-image`. Needs `make`, `make redux`'s captures of `tools/pc/redux_libcard.py --variant xout --variant xin --variant xinbadsum
--variant xinbadsize` in --captures (default build/pc/libcard); never runs Redux.

(a) Redux -> HLE. `xout` is a Redux run in which the original BIOS wrote the cards: slot 1 Redux's own fresh card with the game's saves
    (DASH00-04 and a two-block STL00, formula data), slot 2 the `populated` image formatted and given one save. The tool judges that run
    (every return of the ready steps, the creates, the writes and the format as logged, in the logged 32-bit width: `0xFFFFFFFF` is -1), then
    loads the card copies the run kept (`xout.slot1.mcd`, `xout.slot2.mcd`: their FNV-1a must be the one the log records) into
    `pc_cardtest --card-image read` (the HLE: ready, `firstfile`/`nextfile`, `open`/`read`/`close`) and requires: the same names and sizes,
    in the same order, that Redux's own `firstfile`/`nextfile` listed; the formula bytes (FNV-1a of the first N bytes) and the length N from
    every `read`; the ready results; no ERROR event; and the checksums of the image (header, the 15 directory frames, the 20 broken-sector
    frames, frame 63) valid by `tools/pc/mcd_ref.py`, a second implementation of the rules, whose own listing must equal the HLE's.
(b) HLE -> Redux. `pc_cardtest --card-image write` makes the cards the HLE writes (create, write, format: no delete call exists in the HLE)
    from the game's save sequence into build/pc/card-image/hle1.mcd and hle2.mcd and its writes, format and ready results are judged;
    `mcd_ref.py` validates every checksum, its listing and the bytes it reads equal the formula. Redux then loaded them as
    `-memcard1`/`-memcard2` (variant `xin`): the tool requires, from that capture, that the starting card copies are the files just written
    (FNV-1a pinned: a different file is "stale capture", exit 1), that the card was not changed, that Redux's listing has the same names and
    sizes, that its `read` of every file returns the formula bytes (the hash) and the length, that every open, ready and load returned what it
    returns on a good card, and that no ERROR event became ready.
Negative controls (eight), each judged by the consumer it is fed to: a card with one checksum byte of a directory frame changed (the frame
    of DASH01), and one with that entry's size changed (the checksum made right again). The HLE's card is given to `mcd_ref.py` and to Redux
    (variants `xinbadsum`, `xinbadsize`); Redux's card is given to `mcd_ref.py` and to the HLE. A control passes only when (1) its capture or
    run is valid (the card Redux started from is the very file fed, the program finished, no unrelated failure) and (2) that consumer, alone
    and without the reference's help, shows exactly the expected defect: for the checksum, the entry gone from the listing and its open and
    read failing while every other file lists, opens and reads as on the good card; for the size, the entry listed with the changed size and
    every other file as on the good card. A capture that is stale, a consumer that accepts the changed card, and a failure that is not the
    defect are all findings, never a passing control.

Everything is written under build/ (the confinement rules of the other `pc-*` checks); the data is a formula of ours, no game bytes. Output:
one line per check and a last line `pc-card-image: PASS (...)` / `FAIL (...)`. Exit 0 / 1 a difference / 2 setup error (a missing capture or
program, an unusable output path, a program that exits 2 or times out) / 128+n a terminating signal. The program runs under `group_run.py`
(its own process group, cleaned up on a timeout, an exit and SIGINT/SIGTERM/SIGHUP). `--write-images` only writes the HLE's cards (and the
two changed ones) and exits 0: the step before the Redux capture of the `xin` variants.
"""
import argparse
import re
import subprocess
import sys
from collections import namedtuple
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import buildpath  # noqa: E402
import cd_check  # noqa: E402
import group_run  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import mcd_inspect  # noqa: E402
import mcd_ref  # noqa: E402
import redux_libcard as rc  # noqa: E402
from cd_check import SetupError  # noqa: E402

PROGRAM = "build/pc/pc_cardtest"
TIMEOUT = 120
BLOCK = mcd_inspect.BLOCK
TITLE = rc.TITLE
READY = rc.READY
ERROR_EVENTS = (1, 5)                 # the SW and HW ERROR events of rc.EVENTS
OUT_FILES = ("hle1.mcd", "hle2.mcd", "hle1.badsum.mcd", "hle1.badsize.mcd", "card_image.log")
# what the HLE writes for `xin`: the game's save sequence per file; slot 2 first writes a file of another name and formats (the BIOS's own
# format flow), so the image it leaves is the formatted card with only the DASH file in it
HLE_EXTRA = {1: [("TMP00", 1, 100)]}
# the changes of the negative controls: the checksum byte of DASH01's directory frame, the size field of DASH01's directory frame
BADSUM_FRAME = 2
BADSIZE_FRAME = 2
BADSIZE_VALUE = 0x4000
READY_STEP = re.compile(r"r\d-(info|load)")         # the `_card_info` / `_card_load` calls of the plans' ready flow
# a defect: what was changed (`sum` the checksum byte of the entry's frame, `size` its size field), in which slot and which file (index in
# the slot's file list: the entry's frame is 1 + the blocks of the files before it)
Defect = namedtuple("Defect", "kind slot idx")
BADSUM = Defect("sum", 1, 1)
BADSIZE = Defect("size", 1, 1)


def s32(v):
    """A return value as the logged 32-bit word, signed: `0xFFFFFFFF` (what the BIOS returns for a failed call) is -1."""
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


def expected(files):
    """[(name, size, n, fnv)] of a plan's file list: the dirent name and size (blocks x 8 KiB) and the hash of the n bytes written."""
    return [(TITLE + nm, blocks * BLOCK, n, mcd_inspect.fnv1a(mcd_inspect.pattern_k(0, n))) for nm, blocks, n in files]


def seal(frame):
    frame[127] = mcd_inspect.xor_sum(frame[:127])


def change_sum(img, frame):
    """A copy of `img` with the last byte (the checksum) of 128-byte frame `frame` changed by one bit."""
    b = bytearray(img)
    b[frame * 128 + 127] ^= 1
    return bytes(b)


def change_size(img, frame, size):
    """A copy of `img` with the size field of directory frame `frame` set to `size` and the checksum made right again."""
    b = bytearray(img)
    f = bytearray(b[frame * 128:(frame + 1) * 128])
    f[4:8] = size.to_bytes(4, "little")
    seal(f)
    b[frame * 128:(frame + 1) * 128] = f
    return bytes(b)


def frame_of(files, idx):
    """The directory frame (1..15) of file `idx` of a plan's list `[(name, blocks, n)]`: the first block it occupies."""
    return 1 + sum(f[1] for f in files[:idx])


def apply_defect(img, files, d):
    """`img` (a card holding `files` [(name, blocks, n)] in order) with the defect `d` made."""
    frame = frame_of(files, d.idx)
    return change_sum(img, frame) if d.kind == "sum" else change_size(img, frame, BADSIZE_VALUE)


def file_mode(slot, idx, d):
    """How file `idx` of `slot` must behave on a card with defect `d`: `good`, `gone` (the entry is not listed and its open and read fail) or
    `free` (listed with the changed size; what its read returns is not judged)."""
    if d is None or d.slot != slot or d.idx != idx:
        return "good"
    return "gone" if d.kind == "sum" else "free"


def listing_for(slot, files, d):
    """[(name, size)] a consumer must list for `files` ([(name, size, n, fnv)]) of `slot` on a card with defect `d`."""
    out = []
    for i, w in enumerate(files):
        mode = file_mode(slot, i, d)
        if mode == "gone":
            continue
        out.append((w[0], BADSIZE_VALUE if mode == "free" else w[1]))
    return out


# --- the image, by the reference -------------------------------------------------------------------------------------------------

def reference_problems(img, want, d=None, slot=1):
    """What `mcd_ref.py` says about an image: formatted, every checksum of frames 0, 1-15, 16-35 and 63 valid, the listing and the bytes
    (the formula's first n of each file) equal `want` ([(name, size, n, fnv)] in directory order). With a defect `d` (of `slot`) the answer
    to expect is the defect's: the damaged frame's checksum wrong (`sum`) and that entry gone from the listing, or its size changed (`size`),
    everything else as on the good card. Returns (problems, listing)."""
    c = mcd_ref.Card(img)
    problems = []
    if not c.formatted():
        problems.append("the reference: the card is not formatted")
        return problems, []
    bad_frame = None
    if d is not None and d.slot == slot and d.kind == "sum":
        bad_frame = frame_of([(w[0], w[1] // BLOCK, w[2]) for w in want], d.idx)
    for n in [0] + list(range(1, 16)) + list(range(16, 36)) + [63]:
        if n == bad_frame:
            if c.sum_ok(n):
                problems.append(f"the reference: the checksum of frame {n} is right, it was changed")
        elif not c.sum_ok(n):
            problems.append(f"the reference: the checksum of frame {n} is wrong")
    got = []
    code, e = c.first("*")
    while code == "OK":
        got.append((e["name"], e["size"], e["block"]))
        code, e = c.next()
    exp_list = listing_for(slot, want, d if d is not None and d.slot == slot else None)
    if [(a, b) for a, b, _k in got] != exp_list:
        problems.append(f"the reference lists {[(a, b) for a, b, _k in got]}, expected {exp_list}")
        return problems, got
    by_name = {nm: k for nm, _s, k in got}
    for i, (nm, size, n, h) in enumerate(want):
        if file_mode(slot, i, d) != "good":
            continue
        code, data = c.read(by_name[nm], 0, n)
        if code != "OK" or mcd_inspect.fnv1a(data) != h:
            problems.append(f"the reference's read of {nm} is {code}, hash differs" if code == "OK" else f"the reference's read of {nm} is {code}")
    return problems, got


# --- the HLE ------------------------------------------------------------------------------------------------------------------------

def run_program(program, args, log, what, timeout=None):
    """The card-image program under `group_run` (own process group, cleaned up on a timeout, an exit and a terminating signal): its stdout."""
    timeout = TIMEOUT if timeout is None else timeout
    argv = ["nice", "-n", "10", str(program), "--card-image"] + [str(a) for a in args]
    r = group_run.run_captured(argv, timeout, cwd=ROOT)
    if r.timed_out:
        log.write(f"== {what}: timed out after {timeout} s\n{r.stdout}{r.stderr}")
        raise SetupError(f"{what}: timed out after {timeout} s")
    log.write(f"== {what}: exit {r.returncode}\n{r.stdout}{r.stderr}")
    if r.returncode != 0:
        raise SetupError(f"{what}: the program exits {r.returncode}: {cd_check.last_line(r.stderr) or cd_check.last_line(r.stdout)}")
    return r.stdout


def parse_hle(text):
    """{'slots': {s: 'present'|'none'}, 'listed': {s: [(name, size)]}, 'reads': {(s, name): (n, ret, fnv)}, 'error': N, 'done': bool,
    'writes': {(s, name): (n, ret)}, 'ready': {s: ret}, 'formats': {s: ret}}."""
    out = {"slots": {}, "listed": {}, "reads": {}, "writes": {}, "ready": {}, "error": None, "done": False, "formats": {}}
    for line in text.splitlines():
        w = line.split()
        if not w:
            continue
        if w[0] == "events":
            out["error"] = int(w[1].split("=")[1])
        elif w == ["done"]:
            out["done"] = True
        elif w[0] == "slot" and len(w) >= 3:
            s = int(w[1])
            if w[2] in ("present", "none"):
                out["slots"][s] = w[2]
            elif w[2] == "ready":
                out["ready"][s] = int(w[3].split("=")[1])
            elif w[2] == "listed":
                out["listed"].setdefault(s, [])
            elif w[2] == "file":
                out["listed"].setdefault(s, []).append((w[3], int(w[5])))
            elif w[2] == "read":
                ret = w[6].split("=")[1]
                out["reads"][(s, w[3])] = (int(w[4].split("=")[1]), int(w[5].split("=")[1]), None if ret == "skipped" else int(ret),
                                           int(w[7].split("=")[1], 16))
            elif w[2] == "write":
                out["writes"][(s, w[3])] = (int(w[5].split("=")[1]), int(w[6].split("=")[1]))
            elif w[2] == "format":
                out["formats"][s] = int(w[3].split("=")[1])
    return out


def hle_read_problems(res, want, tag, d=None):
    """The HLE's answers for slot cards `want` = {slot: [(name, size, n, fnv)]} on cards with defect `d` (None: good cards): the run finished,
    no ERROR event, every slot present with the ready flow returning 1, the listing, and per file its read's length and bytes (`gone`: the
    read failed)."""
    problems = []
    if not res["done"]:
        problems.append(f"{tag}: the program did not finish")
    if res["error"] != 0:
        problems.append(f"{tag}: an ERROR event became ready ({res['error']} times)")
    for s, files in want.items():
        if res["slots"].get(s) != "present":
            problems.append(f"{tag}: slot {s} is not present")
        if res["ready"].get(s) != 1:
            problems.append(f"{tag}: slot {s} ready returned {res['ready'].get(s)}, expected 1")
        got = res["listed"].get(s)
        exp = listing_for(s, files, d)
        if got != exp:
            problems.append(f"{tag}: slot {s} listed {got}, expected {exp}")
        for i, (nm, size, n, h) in enumerate(files):
            short = nm[len(TITLE):]
            r = res["reads"].get((s, short))
            mode = file_mode(s, i, d)
            if mode == "gone":
                # the damaged entry is not listed: its open must fail, and then no read is made (a successful open that then fails to read
                # is the wrong defect: the entry was found)
                if r is None:
                    problems.append(f"{tag}: slot {s} read of {short}: no record, expected a failed open")
                elif r[1] >= 0:
                    problems.append(f"{tag}: slot {s} open of {short} returned {r[1]}, expected a failure (the entry is damaged)"
                                    + (f"; its read returned {r[2]}" if r[2] is not None else ""))
                elif r[2] is not None:
                    problems.append(f"{tag}: slot {s} read of {short} was made after a failed open ({r[2]})")
            elif mode == "good":
                if r is None:
                    problems.append(f"{tag}: slot {s} read of {short}: no record, expected open, read n={n}, fnv={h:08X}")
                elif r[1] < 0:
                    problems.append(f"{tag}: slot {s} open of {short} returned {r[1]}, expected a descriptor")
                elif r[0] != n or r[2] != n or r[3] != h:
                    problems.append(f"{tag}: slot {s} read of {short}: n={r[0]} ret={r[2]} fnv={r[3]:08X}, expected n={n} ret={n} fnv={h:08X}")
    return problems


def hle_write_problems(res, writes, formats, listing, tag):
    """The HLE writer's own answers: finished, no ERROR event, every slot's ready returned 1, every write returned its length, every format 1,
    and the listing at the end is `listing` ({slot: [(name, size)]}). `writes` [(slot, name, n)], `formats` [slot]."""
    problems = []
    if not res["done"]:
        problems.append(f"{tag}: the program did not finish")
    if res["error"] != 0:
        problems.append(f"{tag}: an ERROR event became ready ({res['error']} times)")
    for s in (1, 2):
        if res["ready"].get(s) != 1:
            problems.append(f"{tag}: slot {s} ready returned {res['ready'].get(s)}, expected 1")
    for s, nm, n in writes:
        r = res["writes"].get((s, nm))
        if r is None or r != (n, n):
            problems.append(f"{tag}: slot {s} write of {nm}: {r}, expected n={n} ret={n}")
    for s in formats:
        if res["formats"].get(s) != 1:
            problems.append(f"{tag}: slot {s} format returned {res['formats'].get(s)}, expected 1")
    for s, files in listing.items():
        if res["listed"].get(s) != files:
            problems.append(f"{tag}: slot {s} listed {res['listed'].get(s)}, expected {files}")
    return problems


def spec_read(files_by_slot):
    return [f"{s}:{nm}:{n}" for s, files in sorted(files_by_slot.items()) for nm, _b, n in files]


# --- Redux's capture --------------------------------------------------------------------------------------------------------------

def load_capture(capdir, variant):
    path = Path(capdir) / f"{variant}.log"
    if not path.is_file():
        raise SetupError(f"{cd_check.label_of(path)} is missing (a retained capture of tools/pc/redux_libcard.py --variant {variant})")
    problems, logs = rc.revalidate(variant, path)
    if problems:
        raise SetupError(f"{cd_check.label_of(path)} does not validate against its plan: {problems[0]}")
    return logs


def redux_facts(logs):
    """What a validated log of `xout` / `xin*` says, as plain facts (every return as the logged 32-bit word):
    'listed' {slot: [(name, size)]}: the steps `l<slot>-first` / `l<slot>-next-<i>` (an entry counts while the call returned a pointer);
    'reads' {(slot, i): (n, hash)}, 'read_rets' {(slot, i): ret}, 'open_rets' {(slot, i): ret}: the steps `g<slot>-f<i>-wait-read` / `-read` /
    `-open-r`; 'ready' {slot: [(step tag, ret)]}: the `_card_info` and `_card_load` steps of the ready flow (slot from the channel);
    'saves' {(slot, i): {miss, create, openw, write}}: the steps `s<slot>-<i>-open-miss/-create/-open-w/-write` (xout); 'formats' [ret];
    'errors': the READY stores to the ERROR events; 'cards' {tag: (slot, fnv)}: the card copies."""
    f = {"listed": {}, "reads": {}, "read_rets": {}, "open_rets": {}, "ready": {}, "saves": {}, "formats": [], "errors": 0, "cards": {}}
    for st in logs:
        for i, status, _pc, _t in st.evw:
            if i in ERROR_EVENTS and status == READY:
                f["errors"] += 1
        for tag, (slot, _ln, fnv) in st.cards.items():
            f["cards"][tag] = (slot, fnv)
        t = st.tag
        if t.startswith("l") and (t.endswith("-first") or "-next-" in t):
            slot = int(t[1])
            if st.ret[0] != 0:
                raw = st.mem["dirent"][1]
                name = raw[:20].split(b"\0")[0].decode("latin-1")
                f["listed"].setdefault(slot, []).append((name, int.from_bytes(raw[0x18:0x1C], "little")))
            else:
                f["listed"].setdefault(slot, [])
        elif t.startswith("g") and "-f" in t:
            slot, idx = int(t[1]), int(t.split("-f")[1].split("-")[0])
            if t.endswith("-wait-read"):
                _addr, n, h = st.hashes["dst"]
                f["reads"][(slot, idx)] = (n, h)
            elif t.endswith("-open-r"):
                f["open_rets"][(slot, idx)] = s32(st.ret[0])
            elif t.endswith("-read"):
                f["read_rets"][(slot, idx)] = s32(st.ret[0])
        elif t.startswith("s") and t[1].isdigit() and t[2] == "-":
            slot, idx = int(t[1]), int(t[3:].split("-")[0])
            rec = f["saves"].setdefault((slot, idx), {})
            key = {"open-miss": "miss", "create": "create", "open-w": "openw", "write": "write"}.get(t.split("-", 2)[2] if t.count("-") >= 2 else "")
            if key:
                rec[key] = s32(st.ret[0])
        elif t == "format":
            f["formats"].append(s32(st.ret[0]))
        if READY_STEP.fullmatch(t):
            f["ready"].setdefault((st.args[0] >> 4) + 1, []).append((t, s32(st.ret[0])))
    return f


def redux_problems(facts, want, tag, d=None, variant=None, saves=None):
    """`want` = {slot: [(name, size, n, fnv)]}: what Redux's log must show on cards with defect `d` (None: good cards): no ERROR event,
    every ready step returning 1, the listing, per file the open and read returns (as signed 32-bit values: a failure is -1) and the read's
    hash (`gone`: the open and the read failed), and, for a capture of a read-only variant, the card copies at the end equal to those at the
    start. `saves` = {slot: [(name, blocks, n)]}: Redux's own writes (xout): every miss, create, open for write and write returned what it
    returns, and every format 1."""
    problems = []
    if facts["errors"]:
        problems.append(f"{tag}: Redux made an ERROR event ready ({facts['errors']} times)")
    for s in want:
        steps = facts["ready"].get(s, [])
        if not steps:
            problems.append(f"{tag}: Redux's log has no ready steps for slot {s}")
        for t, r in steps:
            if r != 1:
                problems.append(f"{tag}: Redux's {t} returned {r}, expected 1")
    for s, files in want.items():
        got = facts["listed"].get(s)
        exp = listing_for(s, files, d)
        if got != exp:
            problems.append(f"{tag}: Redux's listing of slot {s} is {got}, expected {exp}")
        for i, (nm, _size, n, h) in enumerate(files):
            mode = file_mode(s, i, d)
            op, rd, r = facts["open_rets"].get((s, i)), facts["read_rets"].get((s, i)), facts["reads"].get((s, i))
            if mode == "gone":
                if op is None or op >= 0:
                    problems.append(f"{tag}: Redux's open of slot {s} file {nm} returned {op}, expected a failure")
                if rd is None or rd >= 0:
                    problems.append(f"{tag}: Redux's read of slot {s} file {nm} returned {rd}, expected a failure")
            elif mode == "good":
                if op is None or op < 0:
                    problems.append(f"{tag}: Redux's open for reading of slot {s} file {nm} returned {op}, expected a descriptor")
                if rd != n:
                    problems.append(f"{tag}: Redux's read of slot {s} file {nm} returned {rd}, expected {n}")
                if r is None or r != (n, h):
                    problems.append(f"{tag}: Redux's read of slot {s} file {nm}: {None if r is None else (r[0], f'{r[1]:08x}')}, "
                                    f"expected {(n, f'{h:08x}')}")
    if variant is not None:
        for slot in (1, 2):
            a, b = facts["cards"].get(f"{variant}:snap-start-{slot}"), facts["cards"].get(f"{variant}:snap-end-{slot}")
            if a is not None and b is not None and a[1] != b[1]:
                problems.append(f"{tag}: Redux changed the card of slot {slot} while reading it ({a[1]:08x} -> {b[1]:08x})")
    if saves is not None:
        for s, files in saves.items():
            for i, (nm, blocks, n) in enumerate(files):
                rec = facts["saves"].get((s, i), {})
                for key, ok, what in (("miss", lambda v: v == -1, "-1 (the name is absent)"), ("create", lambda v: v >= 0, "a descriptor"),
                                      ("openw", lambda v: v >= 0, "a descriptor"), ("write", lambda v: v == n, str(n))):
                    v = rec.get(key)
                    if v is None or not ok(v):
                        problems.append(f"{tag}: Redux's {key} of slot {s} file {nm} returned {v}, expected {what}")
        if facts["formats"] != [1]:
            problems.append(f"{tag}: Redux's format returned {facts['formats']}, expected [1]")
    return problems


# --- the verdict of a control -----------------------------------------------------------------------------------------------------

def judge_control(validity, vs_defect, vs_good):
    """(ok, text) for a negative control: `validity` the problems that make the capture or the run unusable (a stale capture, a run that did
    not finish); `vs_defect` the consumer's answers judged against the expectation for the changed card (must be none: it shows exactly the
    defect); `vs_good` its answers judged against the good card (must be some: it saw the change). Only (no validity problem, no
    unexpected, some difference) passes."""
    if validity:
        return False, f"INVALID, not a negative result ({validity[0]})"
    if vs_defect:
        return False, f"does not show the expected defect, or shows another failure ({vs_defect[0]})"
    if not vs_good:
        return False, "PASSES (it must fail): the consumer accepts the changed card"
    return True, f"FAILS as it must ({vs_good[0]})"


# --- the two directions -----------------------------------------------------------------------------------------------------------

def hle_slot_run(program, outdir, log, img1, img2, tag, files):
    """The card images through the HLE (`pc_cardtest --card-image read`): the parsed answers. `files` {slot: [(name, blocks, n)]}."""
    p1, p2 = outdir / f"{tag}.1.mcd", outdir / f"{tag}.2.mcd"
    publish(p1, img1, "a card image")
    publish(p2, img2, "a card image")
    return parse_hle(run_program(program, ["read", p1.relative_to(ROOT), p2.relative_to(ROOT)] + spec_read(files), log, f"read {tag}"))


def capture_validity(f, variant, images):
    """The problems that make a Redux capture unusable for the images fed: its starting card copies must be those files (FNV-1a pinned: a
    different file is a stale capture; a copy the log does not have is a setup error)."""
    validity = []
    for slot in (1, 2):
        got = f["cards"].get(f"xin:snap-start-{slot}")
        if got is None:
            raise SetupError(f"{variant}.log has no card copy 'snap-start-{slot}'")
        if got[1] != mcd_inspect.fnv1a(images[slot]):
            validity.append(f"stale capture: Redux's slot {slot} started from a card with hash {got[1]:08x}, the file fed now has "
                            f"{mcd_inspect.fnv1a(images[slot]):08x} (rerun redux_libcard.py --variant {variant})")
    return validity


def observe_redux(capdir, variant, images):
    """(facts, validity problems) of the capture `variant` for the images fed."""
    f = redux_facts(load_capture(capdir, variant))
    return f, capture_validity(f, variant, images)


def publish(path, data, what):
    buildpath.publish_confined(path, data, what, build=ROOT / "build", error=SetupError)


def write_hle_images(program, outdir, log):
    """The HLE's cards, then the two changed ones: returns (img1, img2, parsed output, problems)."""
    p1, p2 = outdir / "hle1.mcd", outdir / "hle2.mcd"
    spec = []
    writes, formats = [], []
    for s in (1, 2):
        files = rc.XIN_FILES[s - 1]
        if s == 2:
            spec += [f"2:{nm}:{b}:{n}" for nm, b, n in HLE_EXTRA[1]] + ["2:format"]
            writes += [(2, nm, n) for nm, _b, n in HLE_EXTRA[1]]
            formats.append(2)
        spec += [f"{s}:{nm}:{b}:{n}" for nm, b, n in files]
        writes += [(s, nm, n) for nm, _b, n in files]
    res = parse_hle(run_program(program, ["write", p1.relative_to(ROOT), p2.relative_to(ROOT)] + spec, log, "write the HLE cards"))
    listing = {s: [(w[0], w[1]) for w in expected(rc.XIN_FILES[s - 1])] for s in (1, 2)}
    problems = hle_write_problems(res, writes, formats, listing, "the HLE writer")
    img1, img2 = p1.read_bytes(), p2.read_bytes()
    publish(outdir / "hle1.badsum.mcd", apply_defect(img1, rc.XIN_FILES[0], BADSUM), "the changed card")
    publish(outdir / "hle1.badsize.mcd", apply_defect(img1, rc.XIN_FILES[0], BADSIZE), "the changed card")
    return img1, img2, res, problems


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--write-images", action="store_true", help="only write the HLE's cards and the two changed ones, then exit 0")
    ap.add_argument("--captures", default="build/pc/libcard", metavar="DIR")
    ap.add_argument("--out", default="build/pc/card-image", metavar="DIR")
    ap.add_argument("--program", default=PROGRAM)
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except (SetupError, OSError, ValueError, KeyError) as e:
        print(f"pc-card-image: setup error: {e}")
        return 2
    except group_run.Terminated as e:
        print(f"pc-card-image: stopped by signal {e.signum}")
        return 128 + e.signum


def check(args):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    capdir = cd_check.under_build(args.captures)
    cd_check.preflight(out, list(OUT_FILES) + [f"{n}.{k}.mcd" for n in ("a-good", "a-badsum", "a-badsize") for k in (1, 2)], [("", ("*.mcd",))])
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{cd_check.label_of(program)}: not built")
    findings = []
    lines = []
    n_controls = [0]

    def report(name, problems):
        lines.append(f"{name}: {'MATCH' if not problems else 'DIFF'}")
        for p in problems:
            lines.append("    " + p)
        findings.extend(problems)

    def control(name, validity, vs_defect, vs_good):
        n_controls[0] += 1
        ok, text = judge_control(validity, vs_defect, vs_good)
        lines.append(f"{name}: {text}")
        if not ok:
            findings.append(f"{name}: the negative control did not fail as it must: {text}")

    with cd_check.open_log(out / "card_image.log") as log:
        img1, img2, hle_res, wp = write_hle_images(program, out, log)
        if args.write_images:
            for p in wp:
                print(p)
            print(f"pc-card-image: wrote the HLE's cards under {cd_check.label_of(out)} (hle1 {mcd_inspect.fnv1a(img1):08x}, hle2 "
                  f"{mcd_inspect.fnv1a(img2):08x}); capture the xin variants of redux_libcard.py next")
            return 1 if wp else 0
        report("the HLE writes its cards", wp)
        # (b) the HLE's cards: the reference validates, the HLE lists and reads them back
        want_b = {1: expected(rc.XIN_FILES[0]), 2: expected(rc.XIN_FILES[1])}
        pb = []
        for s, img in ((1, img1), (2, img2)):
            pr, _ = reference_problems(img, want_b[s], slot=s)
            pb += [f"hle{s}: {p}" for p in pr]
        res = parse_hle(run_program(program, ["read", (out / "hle1.mcd").relative_to(ROOT), (out / "hle2.mcd").relative_to(ROOT)]
                                    + spec_read({1: rc.XIN_FILES[0], 2: rc.XIN_FILES[1]}), log, "read the HLE's cards back"))
        pb += hle_read_problems(res, want_b, "the HLE reads its own cards")
        report("HLE image, reference + HLE read-back", pb)
        # (b) Redux loads them
        fx, validity = observe_redux(capdir, "xin", {1: img1, 2: img2})
        report("HLE -> Redux (xin)", [f"xin: {v}" for v in validity] + redux_problems(fx, want_b, "xin: Redux", variant="xin"))
        bad = {"xinbadsum": (BADSUM, apply_defect(img1, rc.XIN_FILES[0], BADSUM), "one checksum byte wrong"),
               "xinbadsize": (BADSIZE, apply_defect(img1, rc.XIN_FILES[0], BADSIZE), "one directory size changed")}
        for variant, (d, bimg, what) in bad.items():
            fb, validity = observe_redux(capdir, variant, {1: bimg, 2: img2})
            control(f"HLE -> Redux, {what} ({variant}), Redux",
                    validity,
                    redux_problems(fb, want_b, f"{variant}: Redux", d, variant="xin"),
                    redux_problems(fb, want_b, f"{variant}: Redux", None, variant="xin"))
            rp_defect, _ = reference_problems(bimg, want_b[1], d)
            rp_good, _ = reference_problems(bimg, want_b[1])
            control(f"HLE image with {what}, reference", [], rp_defect, rp_good)
        # (a) Redux's cards
        r1, r2 = capdir / "xout.slot1.mcd", capdir / "xout.slot2.mcd"
        for p in (r1, r2):
            if not p.is_file():
                raise SetupError(f"{cd_check.label_of(p)} is missing (redux_libcard.py --variant xout writes it)")
        x1, x2 = r1.read_bytes(), r2.read_bytes()
        xf = redux_facts(load_capture(capdir, "xout"))
        want_a = {1: expected(rc.XOUT_FILES[0]), 2: expected(rc.XOUT_FILES[1])}
        pa = []
        for s, img, tag in ((1, x1, "xout:snap-end-1"), (2, x2, "xout:snap-end-2")):
            if xf["cards"].get(tag, (None, None))[1] != mcd_inspect.fnv1a(img):
                pa.append(f"{tag}: the kept card file is not the copy the log records")
        pa += redux_problems(xf, want_a, "xout: Redux's own run", saves={1: rc.XOUT_FILES[0], 2: rc.XOUT_FILES[1]})
        files_a = {1: rc.XOUT_FILES[0], 2: rc.XOUT_FILES[1]}
        for s, img in ((1, x1), (2, x2)):
            pr, _ = reference_problems(img, want_a[s], slot=s)
            pa += [f"a-good: slot {s}: {p}" for p in pr]
        pa += hle_read_problems(hle_slot_run(program, out, log, x1, x2, "a-good", files_a), want_a, "a-good: the HLE")
        report("Redux -> HLE (xout)", pa)
        for tag, d, what in (("a-badsum", BADSUM, "one checksum byte wrong"), ("a-badsize", BADSIZE, "one directory size changed")):
            bimg = apply_defect(x1, rc.XOUT_FILES[0], d)
            hres = hle_slot_run(program, out, log, bimg, x2, tag, files_a)
            control(f"Redux card with {what}, HLE", [] if hres["done"] else [f"{tag}: the HLE run did not finish"],
                    hle_read_problems(hres, want_a, f"{tag}: the HLE", d), hle_read_problems(hres, want_a, f"{tag}: the HLE"))
            rp_defect, _ = reference_problems(bimg, want_a[1], d)
            rp_good, _ = reference_problems(bimg, want_a[1])
            control(f"Redux card with {what}, reference", [], rp_defect, rp_good)
        for ln in lines:
            print(ln)
            log.write(ln + "\n")
    n_files = sum(len(v) for v in rc.XOUT_FILES.values()) + sum(len(v) for v in rc.XIN_FILES.values())
    if findings:
        print(f"pc-card-image: FAIL ({len(findings)} finding(s); log {cd_check.label_of(out / 'card_image.log')})")
        return 1
    print(f"pc-card-image: PASS (Redux -> HLE {sum(len(v) for v in rc.XOUT_FILES.values())} files in 2 slots, HLE -> Redux "
          f"{sum(len(v) for v in rc.XIN_FILES.values())} files in 2 slots, names, sizes, hashes and returns equal, no ERROR event; "
          f"{n_controls[0]} negative controls fail as they must, each in its own consumer; {n_files} file checks)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
