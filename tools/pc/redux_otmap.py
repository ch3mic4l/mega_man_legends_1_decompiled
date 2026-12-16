#!/usr/bin/env python3
"""Measure the game's ordering tables and primitive buffers in PCSX-Redux (docs/pc-ordering.md, "Game ordering tables and
primitive buffers"; M6 task 7).

    .venv/bin/python tools/pc/redux_otmap.py [--cue build/us/MML.cue] [--elf build/us/main.elf] [--frames 1200]
                                             [--timeout 300] [--out build/pc/otmap] [--redux PATH]

Runs the boot smoke (redux/boot_smoke.lua: title -> New Game menu -> first stage -> --frames live frames, the game plays
itself, headless, interpreter) with redux/otmap_probe.lua loaded through MML_SMOKE_PROBE. The probe puts Exec breakpoints on the
library's ClearOTag / ClearOTagR / AddPrim / DrawOTag / PutDrawEnv / PutDispEnv and, at every DrawOTag, walks the list the GPU
would walk (24-bit links through RAM): the 4 KiB pages the ordering-table entries and the primitives lie in, the number of
tags, primitives and primitive bytes per frame, the scratchpad words the game keeps its buffers in, and the buffer mode. It
records addresses, sizes and counts only (no memory contents); this tool prints them per phase (smoke state / overlay window
word / Game_stage), with the ELF's symbol names where an address lies inside a sized object, and keeps the raw log under --out.

The disc image is the one `make disc` builds (byte-identical to the original), the ELF its main. A run only counts if the smoke
itself passes (the log of a failed run is kept: it is the diagnostic). Everything the tool writes stays under build/ (an
outside --out is a setup error); Redux runs under `nice -n 10` in a process group of its own with a wall-clock timeout.

A run counts only if the probe itself finished cleanly: the log must end with the probe's `end` line (written by the final dump
that boot_smoke.lua's finish() asks for), record no `error` (a handler error, a log write that failed) and hold at least one LIVE
frame with its chain. --log and the final otmap.log must resolve under build/ and must not be symlinks, checked before anything
starts.

Exit status: 0 the run completed, 1 the smoke failed or the probe's log is malformed, incomplete or reports an error, 2 setup
error (no Redux, disc image or ELF, a symbol missing from the ELF, an --out, --log or final log outside build/ or a symlink),
128+n a terminating signal n.
"""
import argparse
import os
import re
import shutil
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "otmap_probe.lua"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "otmap"
SCRATCH_PARENT = BUILD / "pc" / "otmap-work"

# The probe's name for an address -> the ELF symbol (main's data and library, default splat names). Db_ptr is the pointer to the
# current display state (a DISPENV, a DRAWENV and an 8-entry OT, two of them in a row), Buf_mode the word that selects which row
# of Buf_table gives the primitive buffer base (two words per row: index 0 and 1 of the double buffer).
PROBE_SYMBOLS = {
    "AddPrim": "AddPrim",
    "ClearOTag": "ClearOTag",
    "ClearOTagR": "ClearOTagR",
    "DrawOTag": "DrawOTag",
    "PutDrawEnv": "PutDrawEnv",
    "PutDispEnv": "PutDispEnv",
    "Game_stage": "Game_stage",
    "Db_ptr": "D_80098934",
    "Buf_mode": "Frame_prim_bank",
    "Buf_table": "Frame_prim_starts",
}


class SetupError(Exception):
    pass


# --- the log ------------------------------------------------------------------------------------------------------------

HEX = r"0x[0-9a-f]{8}"
PHASE = r"(?P<phase>[A-Z]+/win=0x[0-9a-f]+/gs=-?\d+)"
LINE_RES = {
    "otmap": re.compile(r"otmap (?P<version>\d+)$"),
    "phase": re.compile(rf"phase {PHASE} frames=(?P<frames>\d+)$"),
    "call": re.compile(rf"call {PHASE} (?P<fn>\w+) a0=(?P<a0>{HEX}) a1=(?P<a1>{HEX}|-) n=(?P<n>\d+)$"),
    "addprim": re.compile(rf"addprim {PHASE} n=(?P<n>\d+) a0=(?P<a0lo>{HEX})\.\.(?P<a0hi>{HEX}) \((?P<distinct>\d+)\) "
                          rf"a1=(?P<a1lo>{HEX})\.\.(?P<a1hi>{HEX})$"),
    "chain": re.compile(rf"chain {PHASE} tags_max=(?P<tags>\d+) ot_tags_max=(?P<ot_tags>\d+) prims_max=(?P<prims>\d+) "
                        rf"prim_bytes_max=(?P<prim_bytes>\d+) unterminated=(?P<unterminated>\d+) outside_ram=(?P<outside>\d+)$"),
    "range": re.compile(rf"range {PHASE} (?P<kind>ot|prim) (?P<lo>{HEX})-(?P<hi>{HEX}) tags=(?P<tags>\d+)$"),
    "static": re.compile(rf"static {PHASE} (?P<addr>{HEX}) words=(?P<words>\d+) n=(?P<n>\d+)$"),
    "slot": re.compile(rf"slot {PHASE} (?P<slot>\d) ot4096=(?P<ot4096>\d+) prim=(?P<prim>\d+) small=(?P<small>\d+) "
                       rf"end=(?P<end>\d+) other=(?P<other>\d+)$"),
    "error": re.compile(r"error (?P<k>\d+) (?P<text>.+)$"),
    "end": re.compile(r"end errors=(?P<errors>\d+) frames=(?P<frames>\d+)$"),
    "buffer": re.compile(rf"buffer {PHASE} mode=(?P<mode>\d+) idx=(?P<idx>\d+) base=(?P<base>{HEX}) ot=(?P<ot>{HEX}) "
                         rf"end_min=(?P<end_min>{HEX}) end_max=(?P<end_max>{HEX}) n=(?P<n>\d+)$"),
}


def parse_log(text):
    """The probe's log -> {'version': int, 'phases': {name: {...}}, 'order': [name]}. Per phase: frames, calls [(fn, a0, a1,
    n)], addprim (dict or None), chain (dict or None), ranges [(kind, lo, hi, tags)], statics [(addr, words, n)], slots [dict], buffers [dict]. Addresses are ints
    (a1 None for a call without one). A line that is not in the format is a ValueError naming it."""
    out = {"version": None, "phases": {}, "order": [], "errors": [], "end": None, "after_end": False}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        word = line.split(None, 1)[0]
        rx = LINE_RES.get(word)
        m = rx.match(line) if rx else None
        if not m:
            raise ValueError(f"line {n}: not an otmap line: {line!r}")
        d = m.groupdict()
        if out["end"] is not None:
            out["after_end"] = True
        if word == "otmap":
            out["version"] = int(d["version"])
            continue
        if word == "error":
            out["errors"].append(d["text"])
            continue
        if word == "end":
            out["end"] = {"errors": int(d["errors"]), "frames": int(d["frames"])}
            continue
        name = d["phase"]
        ph = out["phases"].get(name)
        if ph is None:
            ph = out["phases"][name] = {"frames": 0, "calls": [], "addprim": None, "chain": None, "ranges": [], "statics": [], "slots": [], "buffers": []}
            out["order"].append(name)
        if word == "phase":
            ph["frames"] = int(d["frames"])
        elif word == "call":
            ph["calls"].append((d["fn"], int(d["a0"], 16), None if d["a1"] == "-" else int(d["a1"], 16), int(d["n"])))
        elif word == "addprim":
            ph["addprim"] = {k: (int(v, 16) if v.startswith("0x") else int(v)) for k, v in d.items() if k != "phase"}
        elif word == "chain":
            ph["chain"] = {k: int(v) for k, v in d.items() if k != "phase"}
        elif word == "range":
            ph["ranges"].append((d["kind"], int(d["lo"], 16), int(d["hi"], 16), int(d["tags"])))
        elif word == "static":
            ph["statics"].append((int(d["addr"], 16), int(d["words"]), int(d["n"])))
        elif word == "slot":
            ph["slots"].append({k: int(v) for k, v in d.items() if k != "phase"})
        elif word == "buffer":
            ph["buffers"].append({k: (int(v, 16) if v.startswith("0x") else int(v)) for k, v in d.items() if k != "phase"})
    if out["version"] != 1:
        raise ValueError("no `otmap 1` header line (an empty or foreign log)")
    return out


def validate_log(log):
    """[problem, ...]: why a parsed log cannot be a finished, clean measurement (empty = fine). The probe writes the `end` line
    only in its final dump, so a missing one means the run was cut off, the log never written, or a stale earlier dump is
    all that is left; `error` lines and a non-zero error count are handler errors or failed log writes."""
    out = []
    end = log["end"]
    if end is None:
        out.append("no `end` line: the probe's final dump was never written (cut-off run, or the log could not be written)")
    elif log["after_end"]:
        out.append("lines after the `end` line")
    if log["errors"] or (end and end["errors"]):
        n = end["errors"] if end else len(log["errors"])
        out.append(f"the probe recorded {n} error(s): " + "; ".join(log["errors"] or ["(texts missing)"]))
    live = [p for k, p in log["phases"].items() if k.startswith("LIVE/") and p["frames"] > 0 and p["chain"]]
    if not live:
        out.append("no LIVE observation: no frame was drawn (with a chain) in the LIVE state")
    elif end is not None:
        total = sum(p["frames"] for p in log["phases"].values())
        if end["frames"] != total:
            out.append(f"the `end` line counts {end['frames']} drawn frame(s), the phases add up to {total}")
    return out


def merge_pages(ranges):
    """[(kind, lo, hi, pages, tags)]: the probe's per-page ranges with runs of adjacent pages joined (lo = the lowest byte touched
    in the run, hi = the highest)."""
    out = []
    for kind, lo, hi, tags in sorted(ranges, key=lambda r: (r[0], r[1])):
        if out and out[-1][0] == kind and (lo >> 12) - (out[-1][2] >> 12) <= 1:
            k, l0, h0, pg, t0 = out[-1]
            out[-1] = (k, l0, max(h0, hi), pg + 1, t0 + tags)
        else:
            out.append((kind, lo, hi, 1, tags))
    return out


def describe(log, symbols=()):
    """Printable text for a parsed log; an address inside a sized ELF symbol is followed by `<name+off>`."""
    def sym(a):
        r = smoke.resolve(a, symbols) if symbols else f"0x{a:08x}"
        return f"0x{a:08x}" + ("" if r.startswith("0x") else f" <{r}>")

    lines = []
    for name in log["order"]:
        ph = log["phases"][name]
        lines.append(f"[{name}] {ph['frames']} frame(s) drawn")
        for fn, a0, a1, n in ph["calls"]:
            lines.append(f"  {fn}(0x{a0:08x}{'' if a1 is None else f', {a1}'}) x{n}" if fn.startswith("ClearOT")
                         else f"  {fn}({sym(a0)}) x{n}")
        ap = ph["addprim"]
        if ap:
            lines.append(f"  AddPrim x{ap['n']}: ot entry 0x{ap['a0lo']:08x}..0x{ap['a0hi']:08x} ({ap['distinct']} distinct), "
                         f"prim 0x{ap['a1lo']:08x}..0x{ap['a1hi']:08x}")
        c = ph["chain"]
        if c:
            lines.append(f"  chain per frame (max): {c['tags']} tags, {c['ot_tags']} OT entries, {c['prims']} primitives, "
                         f"{c['prim_bytes']} primitive bytes; unterminated {c['unterminated']}, outside RAM {c['outside']}")
        for kind, lo, hi, pages, tags in merge_pages(ph["ranges"]):
            lines.append(f"  {kind:4s} {sym(lo)} - {sym(hi)} ({pages} page(s), {tags} tags seen)")
        for a, words, n in ph["statics"]:
            lines.append(f"  static primitive {sym(a)}: {words} word(s) after the tag, met {n} time(s)")
        for sl in ph["slots"]:
            lines.append(f"  OT slot {sl['slot']}: -> big OT {sl['ot4096']}, prim buffer {sl['prim']}, small OT {sl['small']}, "
                         f"end {sl['end']}, other {sl['other']}")
        for b in ph["buffers"]:
            used = f"{b['end_max'] - b['base']} bytes used at most" if b["end_max"] >= b["base"] else "pointer not set yet"
            lines.append(f"  prim buffer mode {b['mode']} idx {b['idx']}: base 0x{b['base']:08x}, OT 0x{b['ot']:08x}, write pointer at "
                         f"DrawOTag 0x{b['end_min']:08x}..0x{b['end_max']:08x} ({used}) x{b['n']}")
    return "\n".join(lines)


# --- running ------------------------------------------------------------------------------------------------------------

def under_build(path, what):
    """The absolute path of an output, which must lie under build/ **by its own spelling**: no `..` component and no symbolic link
    among the existing components from build/ down (`buildpath.under_build`, shared by every runner; lstat before anything is
    resolved). Missing components are fine. Returns the lexical path."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def checked_destination(path, what):
    """The path of a file this tool writes: under build/ by its own spelling (no `..`, no link on the way: `under_build`), not a
    directory and not a symlink itself (a link inside build/ would still make the write land on another file, and one to the
    outside would escape). Checked before Redux starts or any file is opened."""
    p = Path(path)
    if p.is_symlink():
        raise SetupError(f"{what} {p} is a symbolic link: every output of this tool is a plain file under build/")
    p = under_build(p, what)
    if p.is_dir():
        raise SetupError(f"{what} {p} is a directory")
    buildpath.check_output_file(p, what, SetupError)
    return p


def probe_syms(symbols):
    """{probe name: address} from smoke.elf_symbols' result; a missing symbol is a SetupError."""
    by_name = {n: a for n, a, _, _ in symbols}
    missing = [e for e in PROBE_SYMBOLS.values() if e not in by_name]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    return {k: by_name[e] for k, e in PROBE_SYMBOLS.items()}


def redux_command(redux, cue, script, memcards):
    return smoke.redux_command(redux, cue, script, memcards)


def run(cue, elf, frames, timeout, out, redux, log=None, grace=5.0):
    """Returns (ok, message, log text, the BIOS Redux says it loaded)."""
    cue, elf, redux = Path(cue).resolve(), Path(elf).resolve(), Path(redux).resolve()
    for what, p in (("Redux binary (make redux)", redux), ("disc image cue (make disc)", cue), ("ELF (make)", elf),
                    ("boot script", SCRIPT), ("probe script", PROBE)):
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    # every path this run writes is judged here, before the first directory is created, file written or subprocess started
    pre = buildpath.Preflight(under_build, SetupError)
    out = pre.dir(out, "--out")
    final_log = pre.file(out / "otmap.log", "the final log")
    bios_file = pre.file(out / "otmap.bios", "the BIOS record")
    if log:
        log = pre.file(log, "--log")
        if log in (final_log, bios_file):       # --log is published after them: it would overwrite the record of the same name
            raise SetupError(f"--log {log} is one of the files this run writes ({log.name}); give it another name")
    parent = pre.scratch(SCRATCH_PARENT)
    try:
        out.mkdir(parents=True, exist_ok=True)
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-otmap-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    symbols = smoke.elf_symbols(elf)
    try:
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        probe_syms_path = work / "otmap_syms.lua"
        probe_syms_path.write_text(smoke.syms_lua(probe_syms(symbols)))
        result, probe_log, redux_out = work / "result.txt", work / "otmap.log", work / "redux.log"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_LIVE_FRAMES=str(frames),
                   MML_SMOKE_PROBE=str(PROBE), MML_OTMAP_LOG=str(probe_log), MML_OTMAP_SYMS=str(probe_syms_path))
        env.pop("MML_SMOKE_SHOTS", None)
        env.pop("MML_SMOKE_MENU_DWELL", None)
        env.pop("MML_SMOKE_NO_INPUT", None)       # only redux_frame.py plays without input
        cmd = redux_command(redux, cue, SCRIPT, (work / "mc1.mcd", work / "mc2.mcd"))

        def publish():
            """The probe's raw log (kept for a failed or interrupted run too: it is the diagnostic) and Redux's stdout to --log,
            both written without following a link."""
            text = probe_log.read_text() if probe_log.is_file() else ""
            buildpath.write_output_file(final_log, text, "the final log", SetupError)
            if log:
                buildpath.write_output_file(log, redux_out.read_text(errors="replace") if redux_out.is_file() else "", "--log", SetupError)
            return text

        # Redux's stdout goes to a file in the private scratch directory, never to a name the caller chose (smoke.run_group opens
        # its log with a plain open("wb"), which follows links); --log is published by publish().
        try:
            r = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, grace=grace, log=redux_out)
        except smoke.Terminated:
            try:
                publish()
            except SetupError as e:
                print(f"redux_otmap: not published: {e}", file=sys.stderr)
            raise
        text = result.read_text() if result.is_file() else ""
        log_text = publish()
        # the probe log is parsed strictly, so the BIOS has a file of its own beside it
        buildpath.write_output_file(bios_file, smoke.bios_record(r.bios), "the BIOS record", SetupError)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res = smoke.parse_result(text)
    if r.exception:
        return False, f"Redux reported a CPU exception: {r.exception.strip()}", log_text, r.bios
    if r.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", log_text, r.bios
    if res["kind"] != "PASS" or r.returncode != 0:
        return False, f"the boot smoke did not pass: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, r.bios
    return True, f"smoke PASS ({text.strip()}) [{r.seconds:.0f} s] ({smoke.bios_text(r.bios)})", log_text, r.bios


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--frames", type=int, default=1200, help="frames the first stage runs after it is reached (default 1200)")
    ap.add_argument("--timeout", type=float, default=300.0, help="wall-clock seconds for the whole run")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="raw log (default build/pc/otmap; must be under build/)")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here")
    ap.add_argument("--grace", type=float, default=5.0)
    args = ap.parse_args(argv)
    try:
        with smoke.terminate_guard() as guard:
            ok, msg, text, bios = run(args.cue, args.elf, args.frames, args.timeout, args.out, args.redux, args.log, args.grace)
            guard.check()
        print(f"== otmap: {msg}")
        try:
            log = parse_log(text)
        except ValueError as e:
            print(f"redux_otmap: malformed probe log: {e} (raw log: {Path(args.out) / 'otmap.log'})", file=sys.stderr)
            return 1
        print(describe(log, smoke.elf_symbols(args.elf)))
        if not ok:
            print(f"redux_otmap: FAILED: {msg}", file=sys.stderr)
            return 1
        problems = validate_log(log)
        if problems:
            for pr in problems:
                print(f"redux_otmap: FAILED: probe log: {pr} (raw log: {Path(args.out) / 'otmap.log'})", file=sys.stderr)
            return 1
        return 0
    except SetupError as e:
        print(f"redux_otmap: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_otmap: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_otmap: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
