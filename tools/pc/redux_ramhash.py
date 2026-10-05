#!/usr/bin/env python3
"""The Redux side of the boot-rung RAM comparison (docs/pc-port.md, "Boot-rung RAM comparison"; M7 study task 2, D-M7 in
docs/PLAN.md).

    .venv/bin/python tools/pc/redux_ramhash.py [--runs 2] [--checkpoints N] [--margin 1] [--cue build/us/MML.cue]
                                               [--elf build/us/main.elf] [--exe build/us/ROCK_NEO.EXE] [--frames 450]
                                               [--timeout 300] [--out build/pc/ramhash] [--redux PATH] [--log FILE] [--no-lines]

Runs the boot smoke (redux/boot_smoke.lua; headless, interpreter) with redux/ramhash_probe.lua loaded through MML_SMOKE_PROBE, `--runs`
times (default 2). The probe hashes the 2 MiB of RAM at checkpoint 0 (the first entry of `main`, func_80011C90, with ROCK_NEO's gp)
and at every entry of Cd_request_finish (checkpoints 1..N): 512 FNV-1a hashes of 4 KiB pages over the 32-bit little-endian words
(redux/ramhash_fnv.lua; `fnv1a_words` below is the Python reference). By default it stops at the first cd_finish whose window word
(0x80100000) is 0x14 ("title loaded") plus `--margin` (default 1) more: the margin is the request that follows, so the comparison also
shows the PC does not diverge right after the overlay lands. `--checkpoints N` takes 0..N instead.

Result: `build/pc/ramhash/redux.json` (schema `SCHEMA` below: the Redux commit, the ELF's SHA-1, the hash definition, per checkpoint
n / kind / frame / state / window / stage / 512 page hashes) and the raw probe logs `run<k>.log` beside it. The runs must agree page
for page (and in frame, state, window and stage): Redux (BIOS not recorded, probably SCPH-7001) is deterministic at these moments (M7 study H.1), so a difference
is a failure of the comparison's premise, named by checkpoint and pages. One line per checkpoint (frame, state, window word, pages equal
to the EXE image / zero / other) and a last line `ramhash: PASS (checkpoints N, pages 512, run-to-run identical)` or
`ramhash: FAIL (...)`. Only addresses, counts and hashes are printed or stored; the RAM never leaves Redux.

Line mode (default; `--no-lines` skips it): the same run also hashes every 64-byte line of the 2 MiB (the same FNV-1a, 16 words; 64
per page, 32768 per checkpoint: `fnv1a_words` over a line) and writes them as `build/pc/ramhash/redux.lines.json` (schema `SCHEMA`,
kind "lines": per checkpoint 512 strings, one per page, of 64 x 8 hex digits) with the raw `run<k>.lines.log` beside it. Both runs' line
logs must agree too. `tools/pc/ramhash_compare.py --lines-redux FILE --lines-pc FILE` narrows a differing page with it to its differing
lines; the PC writes its own with `pc_game --ramlines`. It was chosen over a second Redux run for the pages that differ (the design in
the old TODO) because the hashing is a few percent of the run, it needs no second boot, and the line files do not depend on what the
page comparison finds (the PC can be fixed and rerun without Redux).

Everything the tool writes stays under build/ (an outside or symlinked --out/--log is a setup error, checked before Redux starts);
Redux runs under `nice -n 10` in a process group of its own with a wall-clock timeout per run.

Exit status: 0 PASS, 1 FAIL (a smoke failed, a probe log malformed/incomplete/with errors, the runs differ), 2 setup error (no Redux,
disc image, ELF; a symbol missing; an output outside build/ or a symlink), 128+n a terminating signal n.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import psxexe  # noqa: E402
import redux_libcd  # noqa: E402
import redux_otmap  # noqa: E402
import redux_vram  # noqa: E402
import smoke  # noqa: E402

SetupError = redux_otmap.SetupError

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "ramhash_probe.lua"
FNV_LUA = ROOT / "redux" / "ramhash_fnv.lua"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "ramhash"
SCRATCH_PARENT = BUILD / "pc" / "ramhash-work"

RAM_BASE, RAM_SIZE, PAGE_SIZE = 0x80000000, 0x200000, 0x1000
PAGES = RAM_SIZE // PAGE_SIZE
TITLE_WORD = 0x14
FNV_OFFSET, FNV_PRIME = 0x811C9DC5, 0x01000193
HASH_DEFINITION = (f"fnv1a32-words: h = 0x{FNV_OFFSET:08X}; per 32-bit little-endian word w of the page: h = ((h ^ w) * 0x{FNV_PRIME:08X}) "
                   f"mod 2^32; {PAGES} pages of {PAGE_SIZE} bytes from 0x{RAM_BASE:08X}")
SCHEMA = 1
LINE_SIZE = 64
LINES_PER_PAGE = PAGE_SIZE // LINE_SIZE
LINES_DEFINITION = (f"fnv1a32-words: h = 0x{FNV_OFFSET:08X}; per 32-bit little-endian word w of the line: h = ((h ^ w) * 0x{FNV_PRIME:08X}) "
                    f"mod 2^32; {PAGES} pages of {PAGE_SIZE} bytes from 0x{RAM_BASE:08X}, {LINES_PER_PAGE} lines of {LINE_SIZE} bytes per page, "
                    f"{LINE_SIZE // 4} words per line")

# The probe's names -> ELF symbols (default splat names). func_80011C90 is `main`: the first game function, the one that runs the
# main loop (smoke.SMOKE_RANGES calls it Main_loop); the ELF has no symbol named main.
PROBE_SYMBOLS = {
    "Game_stage": "Game_stage",
    "Main_entry": "func_80011C90",
    "Cd_request_finish": "Cd_request_finish",
}


def fnv1a_words(data):
    """The page hash (reference implementation): `data` is a multiple of 4 bytes."""
    h = FNV_OFFSET
    for (w,) in struct.iter_unpack("<I", data):
        h = ((h ^ w) * FNV_PRIME) & 0xFFFFFFFF
    return h


def page_hashes(data):
    """[hex hash, ...] for each 4 KiB page of `data` (a multiple of the page size)."""
    return [f"{fnv1a_words(data[i:i + PAGE_SIZE]):08x}" for i in range(0, len(data), PAGE_SIZE)]


ZERO_HASH = f"{fnv1a_words(bytes(PAGE_SIZE)):08x}"


# --- the log ------------------------------------------------------------------------------------------------------------

HEX8 = r"[0-9a-f]{8}"
LINE_RES = {
    "ramhash": re.compile(r"ramhash (?P<version>\d+)$"),
    "hash": re.compile(r"hash (?P<algo>\S+) page=(?P<page>\d+) pages=(?P<pages>\d+)$"),
    "cp": re.compile(rf"cp n=(?P<n>\d+) kind=(?P<kind>main|cd_finish) frame=(?P<frame>\d+) state=(?P<state>[A-Z]+) "
                     rf"window=0x(?P<window>{HEX8}) stage=(?P<stage>-?\d+) pages=(?P<pages>{HEX8}(?:,{HEX8})*)$"),
    "error": re.compile(r"error (?P<k>\d+) (?P<text>.+)$"),
    "end": re.compile(r"end errors=(?P<errors>\d+) checkpoints=(?P<checkpoints>\d+)$"),
}


def parse_log(text):
    """The probe's log -> {'version', 'hash': (algo, page, pages), 'checkpoints': [{n, kind, frame, state, window, stage, pages}],
    'errors': [text], 'end': {...}|None, 'after_end': bool}. A line that is not in the format is a ValueError naming it."""
    out = {"version": None, "hash": None, "checkpoints": [], "errors": [], "end": None, "after_end": False}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        word = line.split(None, 1)[0]
        rx = LINE_RES.get(word)
        m = rx.match(line) if rx else None
        if not m:
            raise ValueError(f"line {n}: not a ramhash line: {line[:120]!r}")
        d = m.groupdict()
        if out["end"] is not None:
            out["after_end"] = True
        if word == "ramhash":
            out["version"] = int(d["version"])
        elif word == "hash":
            out["hash"] = (d["algo"], int(d["page"]), int(d["pages"]))
        elif word == "cp":
            out["checkpoints"].append({"n": int(d["n"]), "kind": d["kind"], "frame": int(d["frame"]), "state": d["state"],
                                       "window": int(d["window"], 16), "stage": int(d["stage"]), "pages": d["pages"].split(",")})
        elif word == "error":
            out["errors"].append(d["text"])
        else:
            out["end"] = {"errors": int(d["errors"]), "checkpoints": int(d["checkpoints"])}
    if out["version"] != 1:
        raise ValueError("no `ramhash 1` header line (an empty or foreign log)")
    return out


LINES_LINE_RES = {
    "lines": re.compile(r"lines (?P<version>\d+)$"),
    "hash": re.compile(rf"hash (?P<algo>\S+) line=(?P<line>\d+) lines=(?P<lines>\d+) pages=(?P<pages>\d+)$"),
    "cl": re.compile(rf"cl n=(?P<n>\d+) pages=(?P<pages>[0-9a-f]+(?:,[0-9a-f]+)*)$"),
    "end": re.compile(r"end checkpoints=(?P<checkpoints>\d+)$"),
}


def parse_lines_log(text):
    """The probe's lines log -> {'version', 'hash': (algo, line, lines, pages), 'checkpoints': [{n, pages: [512 strings of 512 hex
    digits]}], 'end': checkpoints|None, 'after_end': bool}. A line that is not in the format is a ValueError naming it."""
    out = {"version": None, "hash": None, "checkpoints": [], "end": None, "after_end": False}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        word = line.split(None, 1)[0]
        rx = LINES_LINE_RES.get(word)
        m = rx.match(line) if rx else None
        if not m:
            raise ValueError(f"line {n}: not a lines-log line: {line[:120]!r}")
        d = m.groupdict()
        if out["end"] is not None:
            out["after_end"] = True
        if word == "lines":
            out["version"] = int(d["version"])
        elif word == "hash":
            out["hash"] = (d["algo"], int(d["line"]), int(d["lines"]), int(d["pages"]))
        elif word == "cl":
            out["checkpoints"].append({"n": int(d["n"]), "pages": d["pages"].split(",")})
        else:
            out["end"] = int(d["checkpoints"])
    if out["version"] != 1:
        raise ValueError("no `lines 1` header line (an empty or foreign log)")
    return out


def validate_lines_log(lines, log):
    """[problem, ...]: why a parsed lines log does not belong to the (valid) page log `log` (empty = fine)."""
    out = []
    if lines["end"] is None:
        out.append("no `end` line: the lines log was never finished")
    elif lines["after_end"]:
        out.append("lines after the `end` line")
    if lines["hash"] != ("fnv1a32-words", LINE_SIZE, LINES_PER_PAGE, PAGES):
        out.append(f"the lines log's hash line is {lines['hash']}")
    cps = lines["checkpoints"]
    if [c["n"] for c in cps] != [c["n"] for c in log["checkpoints"]]:
        out.append(f"checkpoint numbers {[c['n'] for c in cps]} differ from the page log's {[c['n'] for c in log['checkpoints']]}")
    if lines["end"] is not None and lines["end"] != len(cps):
        out.append(f"the `end` line counts {lines['end']} checkpoint(s), the log holds {len(cps)}")
    for c in cps:
        if len(c["pages"]) != PAGES or any(len(g) != 8 * LINES_PER_PAGE for g in c["pages"]):
            out.append(f"checkpoint {c['n']}: not {PAGES} pages of {LINES_PER_PAGE} line hashes")
    return out


def compare_lines_logs(a, b):
    """[problem, ...] between two parsed lines logs of the same configuration (empty = identical)."""
    out = []
    if len(a["checkpoints"]) != len(b["checkpoints"]):
        out.append(f"{len(a['checkpoints'])} checkpoints vs {len(b['checkpoints'])}")
    for x, y in zip(a["checkpoints"], b["checkpoints"]):
        pages = [i for i in range(min(len(x["pages"]), len(y["pages"]))) if x["pages"][i] != y["pages"][i]]
        if pages:
            out.append(f"checkpoint {x['n']}: line hashes differ in {len(pages)} of {PAGES} pages: " + page_ranges(pages))
    return out


def build_lines_json(lines, redux_commit, elf_sha1, bios="?"):
    """The dict written as redux.lines.json: schema 1, kind "lines", side "redux", hash {algorithm, line_size, lines_per_page, pages,
    ram_base, definition}, redux {commit, bios}, elf_sha1, checkpoints [{n, pages: [512 strings of 64 x 8 hex digits]}]."""
    return {
        "schema": SCHEMA, "kind": "lines", "side": "redux",
        "hash": {"algorithm": "fnv1a32-words", "line_size": LINE_SIZE, "lines_per_page": LINES_PER_PAGE, "pages": PAGES,
                 "ram_base": f"0x{RAM_BASE:08x}", "definition": LINES_DEFINITION},
        "redux": {"commit": redux_commit, "mode": "-interpreter", "bios": bios},
        "elf_sha1": elf_sha1,
        "checkpoints": [{"n": c["n"], "pages": list(c["pages"])} for c in lines["checkpoints"]],
    }


def expected_count(cps, max_checkpoints, margin):
    """How many checkpoints a complete log has: max_checkpoints + 1 if the cap was given, else through the first cd_finish with the
    title window word plus the margin; None while the title checkpoint is missing."""
    if max_checkpoints:
        return max_checkpoints + 1
    for cp in cps:
        if cp["kind"] == "cd_finish" and cp["window"] == TITLE_WORD:
            return cp["n"] + margin + 1
    return None


def validate_log(log, max_checkpoints=0, margin=1):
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
    if log["hash"] != ("fnv1a32-words", PAGE_SIZE, PAGES):
        out.append(f"the probe's hash line is {log['hash']}, expected ('fnv1a32-words', {PAGE_SIZE}, {PAGES})")
    cps = log["checkpoints"]
    if not cps:
        return out + ["no checkpoint: `main` was never entered with ROCK_NEO's gp"]
    if [c["n"] for c in cps] != list(range(len(cps))):
        out.append(f"checkpoint numbers {[c['n'] for c in cps]} are not 0..{len(cps) - 1}")
    if cps[0]["kind"] != "main" or any(c["kind"] != "cd_finish" for c in cps[1:]):
        out.append("checkpoint kinds are not main first, then cd_finish only")
    for c in cps:
        if len(c["pages"]) != PAGES:
            out.append(f"checkpoint {c['n']} has {len(c['pages'])} page hashes, expected {PAGES}")
    if [c["frame"] for c in cps] != sorted(c["frame"] for c in cps):
        out.append("checkpoint frames are not in order")
    if end and end["checkpoints"] != len(cps):
        out.append(f"the `end` line counts {end['checkpoints']} checkpoint(s), the log holds {len(cps)}")
    want = expected_count(cps, max_checkpoints, margin)
    if want is None:
        out.append("no cd_finish checkpoint with the title window word 0x14: the title overlay was never seen loaded")
    elif len(cps) != want:
        out.append(f"{len(cps)} checkpoint(s), expected {want}"
                   + ("" if max_checkpoints else f" (through the first title-loaded one plus a margin of {margin})"))
    return out


def compare_logs(a, b):
    """[problem, ...] between two parsed logs of the same configuration (empty = identical): the first differing checkpoint with
    the pages that differ (as page ranges), or its frame/state/window/stage."""
    out = []
    ca, cb = a["checkpoints"], b["checkpoints"]
    if len(ca) != len(cb):
        out.append(f"{len(ca)} checkpoints vs {len(cb)}")
    for x, y in zip(ca, cb):
        diffs = []
        for field in ("kind", "frame", "state", "window", "stage"):
            if x[field] != y[field]:
                diffs.append(f"{field} {x[field]!r} vs {y[field]!r}")
        pages = [i for i in range(min(len(x["pages"]), len(y["pages"]))) if x["pages"][i] != y["pages"][i]]
        if pages:
            diffs.append(f"{len(pages)} of {PAGES} pages differ: " + page_ranges(pages))
        if diffs:
            out.append(f"checkpoint {x['n']} (frame {x['frame']}): " + "; ".join(diffs))
    return out


def page_ranges(pages, limit=8):
    """'0x80098000-0x80098FFF, 0x8009A000-0x8009AFFF, ...' for sorted page indexes (adjacent pages joined)."""
    runs = []
    for p in pages:
        if runs and p == runs[-1][1] + 1:
            runs[-1][1] = p
        else:
            runs.append([p, p])
    text = [f"0x{RAM_BASE + lo * PAGE_SIZE:08X}-0x{RAM_BASE + (hi + 1) * PAGE_SIZE - 1:08X}" for lo, hi in runs[:limit]]
    return ", ".join(text) + (f", ... ({len(runs)} ranges)" if len(runs) > limit else "")


# --- the EXE image ------------------------------------------------------------------------------------------------------

def exe_image_hashes(exe):
    """[hex hash, ...] of the 512 pages of RAM as it is when the EXE's text is loaded and nothing else is there: the file's payload
    at its load address, zero elsewhere. A missing or unreadable file gives None."""
    try:
        data = Path(exe).read_bytes()
        info = psxexe.parse_header(data)
    except (OSError, ValueError):
        return None
    base = info["t_addr"] & 0x1FFFFF
    payload = data[psxexe.HEADER_SIZE:psxexe.HEADER_SIZE + info["t_size"]]
    if base + len(payload) > RAM_SIZE:
        return None
    ram = bytearray(RAM_SIZE)
    ram[base:base + len(payload)] = payload
    first, last = base // PAGE_SIZE, (base + len(payload) - 1) // PAGE_SIZE
    out = [ZERO_HASH] * PAGES
    for p in range(first, last + 1):
        out[p] = f"{fnv1a_words(bytes(ram[p * PAGE_SIZE:(p + 1) * PAGE_SIZE])):08x}"
    return out


def classify(cp, image):
    """(equal to the EXE image, zero, other) page counts; an image page that is itself zero counts as zero."""
    exe = zero = other = 0
    for i, h in enumerate(cp["pages"]):
        if image is not None and h == image[i] and h != ZERO_HASH:
            exe += 1
        elif h == ZERO_HASH:
            zero += 1
        else:
            other += 1
    return exe, zero, other


def describe(log, image):
    lines = []
    for cp in log["checkpoints"]:
        exe, zero, other = classify(cp, image)
        tail = f"pages: {exe} equal to the EXE image, {zero} zero, {other} other" if image is not None else f"pages: {zero} zero, {PAGES - zero} nonzero (no EXE image)"
        lines.append(f"checkpoint {cp['n']} {cp['kind']}: frame {cp['frame']} state {cp['state']} window 0x{cp['window']:08x} "
                     f"stage {cp['stage']}; {tail}")
    return "\n".join(lines)


# --- the result file ----------------------------------------------------------------------------------------------------

def build_json(log, redux_commit, elf_sha1, runs, margin, max_checkpoints, bios="?"):
    """The dict written as redux.json. Schema (SCHEMA = 1):
        schema: 1, side: "redux"
        hash: {algorithm, offset, prime, page_size, pages, ram_base, definition}
        redux: {commit, mode: "-interpreter", bios (what Redux's start-up lines say it loaded, "?" if none), runs, run_to_run_identical: true}
        elf_sha1: SHA-1 of build/us/main.elf (the symbols the checkpoints were placed with)
        selection: {max_checkpoints: N or null, margin: M}
        checkpoints: [{n, kind: "main"|"cd_finish", frame, state, window: "0x.." (word at 0x80100000), stage (Game_stage),
                       pages: [512 hex strings, page i = RAM 0x80000000 + 4096*i]}]
    """
    return {
        "schema": SCHEMA, "side": "redux",
        "hash": {"algorithm": "fnv1a32-words", "offset": f"0x{FNV_OFFSET:08x}", "prime": f"0x{FNV_PRIME:08x}", "page_size": PAGE_SIZE,
                 "pages": PAGES, "ram_base": f"0x{RAM_BASE:08x}", "definition": HASH_DEFINITION},
        "redux": {"commit": redux_commit, "mode": "-interpreter", "bios": bios, "runs": runs, "run_to_run_identical": True},
        "elf_sha1": elf_sha1,
        "selection": {"max_checkpoints": max_checkpoints or None, "margin": margin},
        "checkpoints": [{"n": c["n"], "kind": c["kind"], "frame": c["frame"], "state": c["state"], "window": f"0x{c['window']:08x}",
                         "stage": c["stage"], "pages": list(c["pages"])} for c in log["checkpoints"]],
    }


# --- running ------------------------------------------------------------------------------------------------------------

under_build = redux_otmap.under_build


def checked_destination(path, what):
    """redux_otmap's check (under build/, not a symlink, not a directory) plus: an existing file is a plain file with exactly one
    hard link (a second name would let a write reach a file outside build/). Every output of this tool, and ramhash_compare's
    --report, is published through `publish` (redux_libcd.publish_output_file: temporary file, fsync, rename)."""
    p = redux_otmap.checked_destination(path, what)
    try:
        redux_libcd.check_output_file(p, what)
    except redux_libcd.SetupError as e:
        raise SetupError(str(e)) from e
    return p


def publish(path, text, what):
    """Atomic publication of `text` as `path` (all or nothing; a hard-linked or non-plain target is refused first)."""
    try:
        redux_libcd.publish_output_file(path, text, what)
    except redux_libcd.SetupError as e:
        raise SetupError(str(e)) from e


def probe_syms(symbols):
    """{probe name: address} plus Main_gp (the ELF's `_gp`); a missing symbol is a SetupError."""
    by_name = {n: a for n, a, _, _ in symbols}
    missing = [e for e in (*PROBE_SYMBOLS.values(), "_gp") if e not in by_name]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    out = {k: by_name[e] for k, e in PROBE_SYMBOLS.items()}
    out["Main_gp"] = by_name["_gp"]
    return out


def run_once(index, cue, elf, frames, max_checkpoints, margin, timeout, out, redux, log=None, grace=5.0, lines=False):
    """One boot with the probe. Returns (ok, message, log text, lines log text, the BIOS Redux says it loaded); the probe's raw log is kept as <out>/run<index>.log
    (and with `lines` the line mode's as run<index>.lines.log) whatever happens (hashes only)."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux).resolve()
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf),
                    ("boot script", SCRIPT), ("probe script", PROBE), ("hash module", FNV_LUA)):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    out = under_build(out, "--out")
    final_log = checked_destination(out / f"run{index}.log", "the run log")
    final_lines = checked_destination(out / f"run{index}.lines.log", "the lines run log") if lines else None
    if log:
        log = checked_destination(log, "--log")
    try:
        out.mkdir(parents=True, exist_ok=True)
        parent = under_build(SCRATCH_PARENT, "the scratch directory")
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-ramhash-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    symbols = smoke.elf_symbols(elf)
    try:
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        probe_syms_path = work / "ramhash_syms.lua"
        probe_syms_path.write_text(smoke.syms_lua(probe_syms(symbols)))
        result, probe_log = work / "result.txt", work / "ramhash.log"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_LIVE_FRAMES=str(frames),
                   MML_SMOKE_PROBE=str(PROBE), MML_RAMHASH_LOG=str(probe_log), MML_RAMHASH_SYMS=str(probe_syms_path),
                   MML_RAMHASH_FNV=str(FNV_LUA), MML_RAMHASH_MAX=str(max_checkpoints), MML_RAMHASH_MARGIN=str(margin))
        lines_log = work / "ramhash.lines.log"
        if lines:
            env["MML_RAMHASH_LINES"] = str(lines_log)
        else:
            env.pop("MML_RAMHASH_LINES", None)
        env.pop("MML_SMOKE_SHOTS", None)
        env.pop("MML_SMOKE_MENU_DWELL", None)
        env.pop("MML_SMOKE_NO_INPUT", None)       # only redux_frame.py plays without input
        cmd = smoke.redux_command(redux, cue, SCRIPT, (work / "mc1.mcd", work / "mc2.mcd"))
        r = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=log)
        text = result.read_text() if result.is_file() else ""
        log_text = probe_log.read_text() if probe_log.is_file() else ""
        lines_text = lines_log.read_text() if lines and lines_log.is_file() else ""
        # kept for a failed run too: it is the diagnostic
        publish(final_log, log_text, "the run log")
        if lines:
            publish(final_lines, lines_text, "the lines run log")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res = smoke.parse_result(text)
    if r.exception:
        return False, f"Redux reported a CPU exception: {r.exception.strip()}", log_text, lines_text, r.bios
    if r.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", log_text, lines_text, r.bios
    if res["kind"] != "PASS" or r.returncode != 0:
        return False, f"the boot smoke did not pass: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, lines_text, r.bios
    return True, f"smoke PASS ({text.strip()}) [{r.seconds:.0f} s] ({smoke.bios_text(r.bios)})", log_text, lines_text, r.bios


def sha1_of(path):
    return hashlib.sha1(Path(path).read_bytes()).hexdigest()


def fail(msg):
    print(f"ramhash: FAIL ({msg})")
    return 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--exe", default=str(ROOT / "build/us/ROCK_NEO.EXE"), help="the EXE the 'equal to the EXE image' column uses")
    ap.add_argument("--runs", type=int, default=2, help="boots, which must agree page for page (default 2)")
    ap.add_argument("--checkpoints", type=int, default=0, metavar="N",
                    help="take checkpoints 0..N (default: through the first title-loaded one plus --margin)")
    ap.add_argument("--margin", type=int, default=1, help="cd_finish checkpoints after the title-loaded one (default 1)")
    ap.add_argument("--frames", type=int, default=450, help="frames the first stage runs after it is reached (default 450, the smoke's own; fewer leave the stage still fading in: a uniform screenshot fails the smoke)")
    ap.add_argument("--timeout", type=float, default=300.0, help="wall-clock seconds per run")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="redux.json and the run logs (default build/pc/ramhash; under build/)")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--grace", type=float, default=5.0)
    ap.add_argument("--no-lines", action="store_true", help="skip the line mode (redux.lines.json)")
    args = ap.parse_args(argv)
    if args.runs < 1 or args.margin < 0 or args.checkpoints < 0:
        print("redux_ramhash: --runs must be >= 1, --margin and --checkpoints >= 0", file=sys.stderr)
        return 2
    try:
        with smoke.terminate_guard() as guard:
            out = under_build(args.out, "--out")
            json_path = checked_destination(out / "redux.json", "the result file")
            lines_path = checked_destination(out / "redux.lines.json", "the lines result file")
            for k in range(1, args.runs + 1):            # every destination is checked before the first Redux process starts
                checked_destination(out / f"run{k}.log", "the run log")
                if not args.no_lines:
                    checked_destination(out / f"run{k}.lines.log", "the lines run log")
            if args.log:
                checked_destination(args.log, "--log")
            # An earlier run's results are stale from here on: if this run fails anywhere (the smoke, a log check, a run-to-run
            # difference, a failed publication) no old redux.json / redux.lines.json may be left for `make pc-ramhash` to pick up,
            # alone or paired with the new other half.
            for stale in (json_path, lines_path):
                try:
                    stale.unlink(missing_ok=True)
                except OSError as e:
                    raise SetupError(f"{stale}: {e.strerror or e}") from e
            if args.no_lines:
                lines_path = None
            logs, line_logs, bioses = [], [], []
            for k in range(1, args.runs + 1):
                ok, msg, text, lines_text, bios = run_once(k, args.cue, args.elf, args.frames, args.checkpoints, args.margin, args.timeout,
                                                     out, args.redux, args.log, args.grace, lines=not args.no_lines)
                guard.check()
                print(f"== run {k}: {msg}")
                bioses.append(bios)
                _, why = smoke.common_bios(bioses)
                if why:
                    return fail(f"run {k}: {why} (hashes of different BIOSes are not one measurement)")
                try:
                    log = parse_log(text)
                except ValueError as e:
                    print(f"redux_ramhash: malformed probe log: {e} (raw log: {out / f'run{k}.log'})", file=sys.stderr)
                    return fail(f"run {k}: malformed probe log")
                if not ok:
                    return fail(f"run {k}: {msg}")
                problems = validate_log(log, args.checkpoints, args.margin)
                if problems:
                    for pr in problems:
                        print(f"redux_ramhash: run {k}: probe log: {pr} (raw log: {out / f'run{k}.log'})", file=sys.stderr)
                    return fail(f"run {k}: probe log: {problems[0]}")
                logs.append(log)
                if not args.no_lines:
                    try:
                        lines = parse_lines_log(lines_text)
                    except ValueError as e:
                        print(f"redux_ramhash: malformed lines log: {e} (raw log: {out / f'run{k}.lines.log'})", file=sys.stderr)
                        return fail(f"run {k}: malformed lines log")
                    problems = validate_lines_log(lines, log)
                    if problems:
                        for pr in problems:
                            print(f"redux_ramhash: run {k}: lines log: {pr} (raw log: {out / f'run{k}.lines.log'})", file=sys.stderr)
                        return fail(f"run {k}: lines log: {problems[0]}")
                    line_logs.append(lines)
            image = exe_image_hashes(args.exe)
            if image is None:
                print(f"note: no usable EXE image at {args.exe}: the 'equal to the EXE image' column is skipped")
            print(describe(logs[0], image))
            for k, other in enumerate(logs[1:], 2):
                diffs = compare_logs(logs[0], other)
                if diffs:
                    for d in diffs:
                        print(f"run 1 vs run {k}: {d}")
                    return fail(f"run 1 and run {k} differ at {diffs[0]}")
            for k, other in enumerate(line_logs[1:], 2):
                diffs = compare_lines_logs(line_logs[0], other)
                if diffs:
                    for d in diffs:
                        print(f"run 1 vs run {k}: {d}")
                    return fail(f"run 1 and run {k} differ in the line hashes: {diffs[0]}")
            bios = smoke.common_bios(bioses)[0]
            doc = build_json(logs[0], redux_vram.redux_version(args.redux), sha1_of(args.elf), args.runs, args.margin, args.checkpoints, bios)
            # The lines file first, the page file last: redux.json is what `make pc-ramhash` requires, so a failure between the two
            # leaves a lines file alone (a setup error there), never a page file without its lines; a failure of the second
            # publication removes the first.
            try:
                if lines_path is not None:
                    commit = doc["redux"]["commit"]
                    publish(lines_path, json.dumps(build_lines_json(line_logs[0], commit, doc["elf_sha1"], bios), indent=None,
                                                   separators=(",", ":")) + "\n", "the lines result file")
                publish(json_path, json.dumps(doc, indent=1) + "\n", "the result file")
            except SetupError:
                for partial in (json_path, lines_path):
                    if partial is not None:
                        partial.unlink(missing_ok=True)
                raise
            if lines_path is not None:
                print(f"wrote {lines_path}")
            n = len(logs[0]["checkpoints"])
            print(f"wrote {json_path}")
            print(f"ramhash: PASS (checkpoints {n}, pages {PAGES}, run-to-run identical"
                  + ("" if args.runs > 1 else "; one run only, not checked") + f"; {smoke.bios_text(bios)})")
            return 0
    except SetupError as e:
        print(f"redux_ramhash: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_ramhash: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_ramhash: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
