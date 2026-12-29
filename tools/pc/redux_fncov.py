#!/usr/bin/env python3
"""Which functions the game executes on its way to the title screen, the New Game menu and the first stage, measured in
PCSX-Redux (docs/pc-port/function-coverage.md, "Function coverage"; D4' of docs/PLAN.md).

    .venv/bin/python tools/pc/redux_fncov.py [--cue build/us/MML.cue] [--elf build/us/main.elf] [--ovl-dir build/us/ovl]
                                             [--frames 1200] [--menu-dwell N] [--pass-size 600] [--timeout 600]
                                             [--out build/pc/fncov] [--json FILE] [--plan] [--redux PATH]

The universe is the built ELFs': every game function of main (a function symbol that one of the `main/*` C units of objdiff.json
defines, whether in C or still `INCLUDE_ASM`; the rest of main's function symbols is the Psy-Q library) and of the overlays the
smoke reaches (`st01`, the title/menu overlay, `st00`, the first stage, and SUPPORT), plus the library functions that game or
overlay code calls directly (a `jal`/`j` in `objdump -d` whose target is a library function's entry). Each function's tier comes
from its C source like `tools/progress.py` (the real preprocessor: `INCLUDE_ASM` = asm, else C; C under `NON_MATCHING` only is
FUNCTIONAL).

The probe (redux/fncov_probe.lua, loaded through the boot smoke's MML_SMOKE_PROBE) puts an Exec breakpoint on every one of those
entries and counts entries per (smoke state, Game_stage, word at 0x80100000) while gp is ROCK_NEO.EXE's. LuaJIT allows about
600 live FFI callbacks, so the list is split into balanced passes of at most --pass-size breakpoints; each pass boots the
game again (~2 min) and its log is kept as <out>/pass<N>.log. The smoke is deterministic enough that the passes agree on the
frame of every state change; if they do not, a `note:` says so and the counts may differ by that run-to-run noise.

--menu-dwell N (vsyncs, default 0 = the smoke as `make smoke` runs it) holds the New Game menu for N vsyncs with no input before
the stage is started (boot_smoke.lua's MML_SMOKE_MENU_DWELL), so the menu's own work is separated from the stage load. The menu
rung then means the title plus the dwell; without it, the one frame in which the smoke sees the menu flag.

Output (facts only: names, counts, sizes, addresses; no memory contents): per smoke phase the functions entered and how many were
new, then per rung (each includes the earlier ones: boot = the LOGO state, title, menu, stage-load = the STAGE state until the
overlay changes, stage = the live frames) the game functions entered split asm / C and by overlay, the asm bytes and size buckets,
the largest asm functions, those new since the previous rung, and the library functions entered split by whether the PC runtime
has an HLE for them. The rule for "has HLE": the name is a non-static function defined at file scope in src/pc/psyq/*.c (a name
read from the source, not a list; a conditionally compiled definition counts). `--json FILE` writes everything (name lists
included) for later comparisons; `--plan` prints the universe and the pass plan and stops (no Redux needed).

What it does not say: it counts entries made in one run in which nobody plays (a stage's 20 seconds with the game playing itself),
a function entered through a jump into its middle is not seen, and library functions the game reaches only through other library
functions or through a function pointer are not in the list (only direct calls from game code are).

The disc image is the one `make disc` builds, the ELFs the build's. A run counts only if every pass's smoke passes and its probe
log is complete: it must end with the probe's `end` line, record no `error`, set a breakpoint for every address of its list and
have hit counts adding up (a pass whose functions are never entered is a valid zero; a run with no entry at all is not). Everything the tool writes stays under build/ (an outside --out/--json, or a symlink, is a setup error,
checked before Redux starts); Redux runs under `nice -n 10` in a process group of its own with a wall-clock timeout per pass.

Exit status: 0 the run completed, 1 a smoke failed or a probe log is malformed, incomplete or reports an error, 2 setup error (no
Redux, disc image, ELF or objdiff.json, a ScanError of a C source, an output path outside build/ or a symlink), 128+n a
terminating signal n.
"""
import argparse
import bisect
import collections
import glob
import json
import math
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
import buildpath  # noqa: E402
import configure  # noqa: E402
import progress  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
SCRIPT = ROOT / "redux" / "boot_smoke.lua"
PROBE = ROOT / "redux" / "fncov_probe.lua"
PSYQ_DIR = ROOT / "src" / "pc" / "psyq"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "fncov"
SCRATCH_PARENT = BUILD / "pc" / "fncov-work"

# The overlays the smoke reaches. The stage-window word (0x80100000) says which of the two stage overlays is loaded: the values
# are boot_smoke.lua's TITLE_WORD and STAGE_WORD. SUPPORT lives above the stage window (its vram, config/overlays.us.yaml).
OVERLAYS = ("st01", "st00", "support")
WINDOW_OVERLAY = {0x14: "st01", 0x13: "st00"}
SEGMENTS = ("main", *OVERLAYS)
STATE_ORDER = ("LOGO", "TITLE", "MENU", "DWELL", "STAGE", "LIVE")
SIZE_BUCKETS = ((64, "<=64"), (200, "65-200"), (400, "201-400"), (1000, "401-1000"), (None, ">1000"))
LARGEST = 5
NEW_LIST_LIMIT = 12      # a rung's new asm functions are listed by name up to this many

# (name, what it adds, predicate on (state, Game_stage)); a rung includes every earlier one.
RUNGS = (
    ("boot", "LOGO state: ROCK_NEO.EXE up to the title overlay's load", lambda s, g: s == "LOGO"),
    ("title", "+ TITLE and the wait for START (PRESS START screen)", lambda s, g: s == "TITLE" or (s == "MENU" and g != 0)),
    ("menu", "+ the New Game menu (its flag frame, and the dwell if there was one)", lambda s, g: (s == "MENU" and g == 0) or s == "DWELL"),
    ("stage-load", "+ STAGE: the title overlay until the stage overlay appears", lambda s, g: s == "STAGE"),
    ("stage", "+ LIVE: the first stage's frames", lambda s, g: s == "LIVE"),
)


class SetupError(Exception):
    pass


# --- the universe: ELFs, C sources, calls -------------------------------------------------------------------------------------

Fn = collections.namedtuple("Fn", "seg name addr size tier")     # tier: asm | functional | matching | library


def elf_functions(elf):
    """[(name, addr, size)] of the function symbols of an ELF (a `.NON_MATCHING` twin or a local label is not one). A size of 0 is
    kept: library entry points the linker only knows as absolute symbols (`func_8007A704`, ...) are called like any other."""
    out = {}
    for name, addr, size, kind in smoke.elf_symbols(elf):
        if kind == "func" and not name.startswith((".", "$")) and ".NON_MATCHING" not in name:
            out[name] = (addr, size)
    return sorted((n, a, s) for n, (a, s) in out.items())


def source_tiers(unit_prefix, project=ROOT):
    """{function: tier} over the C files of the objdiff units named `<unit_prefix>/...` (tools/progress.py's classification)."""
    try:
        units = [u for u in progress.load_units(project) if u["name"].split("/")[0] == unit_prefix]
    except SystemExit as e:
        raise SetupError(str(e)) from e
    if not units:
        raise SetupError(f"no objdiff unit for {unit_prefix} in objdiff.json (run `make`)")
    tiers = {}
    try:
        for u in units:
            tiers.update(progress.classify_source(u["source"], progress.unit_cpp_flags(u["name"], u["source"]), project))
    except (progress.ScanError, OSError) as e:
        raise SetupError(f"{unit_prefix}: {e}") from e
    return tiers


JUMP_RE = re.compile(r"^\s*([0-9a-f]+):\s+(?:jal|j)\s+([0-9a-f]+)")


def parse_calls(objdump_text):
    """[(instruction address, target address)] of every direct `jal`/`j` in `objdump -d` output. The caller is found by where the
    instruction lies, not by the label above it (objdump prints one label per address, an alias or a mid-function symbol would
    mislead)."""
    out = []
    for line in objdump_text.splitlines():
        m = JUMP_RE.match(line)
        if m:
            out.append((int(m.group(1), 16), int(m.group(2), 16)))
    return out


def objdump_calls(elf):
    try:
        r = subprocess.run([f"{configure.TOOLS}objdump", "-d", "--no-show-raw-insn", str(elf)], capture_output=True, text=True)
    except FileNotFoundError:
        raise SetupError(f"{configure.TOOLS}objdump not found (apt: binutils-mipsel-linux-gnu)") from None
    if r.returncode:
        raise SetupError(f"objdump failed on {elf}: {r.stderr.strip()[:200]}")
    return parse_calls(r.stdout)


def container(funcs):
    """A function `addr -> the Fn of `funcs` ({addr: Fn}) whose extent holds addr, or None`."""
    starts = sorted(funcs)

    def find(addr):
        i = bisect.bisect_right(starts, addr) - 1
        if i < 0:
            return None
        f = funcs[starts[i]]
        return f if addr < f.addr + f.size else None
    return find


def read_universe(main_elf, ovl_dir, project=ROOT):
    """The functions the probe watches and how they are classified:
    {'main': {addr: Fn}, 'library': {addr: Fn}, 'ovl': {id: {addr: Fn}}, 'called': {library name: callers}, 'support_vram': int,
    'breakpoints': [addr, ...]}."""
    main_elf, ovl_dir = Path(main_elf), Path(ovl_dir)
    tiers = source_tiers("main", project)
    main, library = {}, {}
    for name, addr, size in elf_functions(main_elf):
        if name in tiers:
            main[addr] = Fn("main", name, addr, size, tiers[name])
        else:
            library[addr] = Fn("main", name, addr, size, "library")
    calls = {"main": objdump_calls(main_elf)}
    ovl = {}
    for oid in OVERLAYS:
        elf = ovl_dir / f"{oid}.elf"
        if not elf.is_file():
            raise SetupError(f"no overlay ELF (make): {elf}")
        ot = source_tiers(oid, project)
        ovl[oid] = {}
        for name, addr, size in elf_functions(elf):
            if name not in ot:
                raise SetupError(f"{elf}: function {name} is in no C unit of {oid} (objdiff.json)")
            ovl[oid][addr] = Fn(oid, name, addr, size, ot[name])
        calls[oid] = objdump_calls(elf)
    called = collections.Counter()
    for seg, jumps in calls.items():
        find = container(main if seg == "main" else ovl[seg])       # library code calling library code is not game code
        for src, target in jumps:
            if target in library and find(src) is not None:
                called[library[target].name] += 1
    by_name = {f.name: f for f in library.values()}
    support_vram = overlay_vram("support", project)
    bps = set(main) | {a for per in ovl.values() for a in per} | {by_name[n].addr for n in called}
    return {"main": main, "library": library, "ovl": ovl, "called": dict(called), "support_vram": support_vram,
            "breakpoints": sorted(bps)}


def overlay_vram(oid, project=ROOT):
    try:
        cfg = configure.load_yaml("config/overlays.us.yaml")
        return int(next(u["vram"] for u in cfg["units"] if u["id"] == oid), 0)
    except (OSError, KeyError, StopIteration, ValueError, TypeError) as e:
        raise SetupError(f"config/overlays.us.yaml has no vram for {oid}: {e}") from e


def plan_passes(addrs, size):
    """The addresses split into the fewest passes of at most `size`, as equal as possible."""
    if size < 1:
        raise ValueError("pass size must be at least 1")
    n = max(1, math.ceil(len(addrs) / size))
    base, extra = divmod(len(addrs), n)
    out, i = [], 0
    for k in range(n):
        step = base + (1 if k < extra else 0)
        out.append(list(addrs[i:i + step]))
        i += step
    return out


# --- "has HLE": a rule, read from src/pc/psyq ------------------------------------------------------------------------------

def strip_c(text):
    """C source without comments, string and character literals (replaced by empty ones) and preprocessor lines."""
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\\n])*'", "''", text)
    out, cont = [], False
    for line in text.split("\n"):
        if cont or line.lstrip().startswith("#"):
            cont = line.rstrip().endswith("\\")
            continue
        out.append(line)
    return "\n".join(out)


def defined_functions(text):
    """The names of the non-static functions defined at file scope in C source text (a header `name(...) {` at brace depth 0,
    not an initialiser or a struct body); conditional compilation is not evaluated, so a definition in any branch counts; a function returning a function pointer
    (`void (*f(int))(void) {`) is not recognised, and none of src/pc/psyq is one."""
    names, stmt, depth, i, text = [], [], 0, 0, strip_c(text)
    while i < len(text):
        ch = text[i]
        if depth == 0:
            if ch == ";":
                stmt = []
            elif ch == "{":
                head = "".join(stmt)
                bare = re.sub(r"\([^()]*\)", "", head)           # a parameter list of a function pointer, an attribute
                m = re.search(r"\b([A-Za-z_]\w*)\s*\((?:[^()]|\([^()]*\))*\)\s*$", head)
                if m and "=" not in bare and not re.match(r"\s*(typedef|struct|union|enum)\b[^()]*$", head) \
                        and not re.search(r"\bstatic\b", head):
                    names.append(m.group(1))
                stmt = []
                depth = 1
            else:
                stmt.append(ch)
        elif ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
        i += 1
    return names


def hle_names(psyq_dir=PSYQ_DIR):
    names = set()
    for f in sorted(Path(psyq_dir).glob("*.c")):
        names.update(defined_functions(f.read_text(errors="replace")))
    return names


# --- the probe's log --------------------------------------------------------------------------------------------------------

LINE_RES = {
    "fncov": re.compile(r"fncov (?P<version>\d+)$"),
    "list": re.compile(r"list (?P<n>\d+)$"),
    "breakpoints": re.compile(r"breakpoints (?P<n>\d+)$"),
    "hit": re.compile(r"hit (?P<state>[A-Z]+) gs=(?P<gs>-?\d+) win=0x(?P<win>[0-9a-f]{8}) 0x(?P<addr>[0-9a-f]{8}) (?P<n>\d+)$"),
    "error": re.compile(r"error (?P<k>\d+) (?P<text>.+)$"),
    "end": re.compile(r"end errors=(?P<errors>\d+) hits=(?P<hits>\d+) vsyncs=(?P<vsyncs>\d+)$"),
}


def parse_log(text):
    """The probe's log -> {'version', 'list', 'breakpoints', 'hits': {(state, gs, win, addr): count}, 'errors': [text], 'end':
    {errors, hits, vsyncs} | None, 'after_end': bool}. A line that is not in the format (or a repeated hit key) is a ValueError."""
    out = {"version": None, "list": None, "breakpoints": None, "hits": {}, "errors": [], "end": None, "after_end": False}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        word = line.split(None, 1)[0]
        rx = LINE_RES.get(word)
        m = rx.match(line) if rx else None
        if not m:
            raise ValueError(f"line {n}: not a fncov line: {line!r}")
        d = m.groupdict()
        if out["end"] is not None:
            out["after_end"] = True
        if word == "fncov":
            out["version"] = int(d["version"])
        elif word in ("list", "breakpoints"):
            out[word] = int(d["n"])
        elif word == "hit":
            key = (d["state"], int(d["gs"]), int(d["win"], 16), int(d["addr"], 16))
            if key in out["hits"]:
                raise ValueError(f"line {n}: the hit {key} is listed twice")
            out["hits"][key] = int(d["n"])
        elif word == "error":
            out["errors"].append(d["text"])
        else:
            out["end"] = {"errors": int(d["errors"]), "hits": int(d["hits"]), "vsyncs": int(d["vsyncs"])}
    if out["version"] != 1:
        raise ValueError("no `fncov 1` header line (an empty or foreign log)")
    return out


def validate_log(log, listed):
    """[problem, ...]: why a parsed log cannot be a finished, clean pass over `listed` addresses (empty = fine)."""
    out, end = [], log["end"]
    if end is None:
        out.append("no `end` line: the probe's final dump was never written (cut-off run, or the log could not be written)")
    elif log["after_end"]:
        out.append("lines after the `end` line")
    if log["errors"] or (end and end["errors"]):
        n = end["errors"] if end else len(log["errors"])
        out.append(f"the probe recorded {n} error(s): " + "; ".join(log["errors"] or ["(texts missing)"]))
    if log["list"] != listed:
        out.append(f"the probe read {log['list']} address(es), this pass lists {listed}")
    if log["breakpoints"] != log["list"]:
        out.append(f"{log['breakpoints']} breakpoint(s) set for {log['list']} address(es) (the LuaJIT callback limit?)")
    if end is not None:
        total = sum(log["hits"].values())
        if end["hits"] != total:
            out.append(f"the `end` line counts {end['hits']} hit(s), the hit lines add up to {total}")
    return out


def merge_hits(logs):
    """{(state, gs, win, addr): count} over the passes (their address lists are disjoint, so nothing is added twice)."""
    out = {}
    for log in logs:
        for k, n in log["hits"].items():
            out[k] = out.get(k, 0) + n
    return out


# --- the analysis -------------------------------------------------------------------------------------------------------------

def bucket(size):
    for limit, label in SIZE_BUCKETS:
        if limit is None or size <= limit:
            return label


def attribute(universe, win, addr):
    """The Fn entered at `addr` while the stage-window word was `win`, or None (an address that is no entry of the overlay
    loaded then, or no overlay we know)."""
    if addr < 0x80100000:
        return universe["main"].get(addr) or universe["library"].get(addr)
    if addr >= universe["support_vram"]:
        return universe["ovl"]["support"].get(addr)
    oid = WINDOW_OVERLAY.get(win)
    return universe["ovl"][oid].get(addr) if oid else None


def state_key(state):
    return STATE_ORDER.index(state) if state in STATE_ORDER else len(STATE_ORDER)


def phase_order_key(phase):
    """Sort key putting the phases (state, Game_stage, window word) in the order the smoke passes through them. Within a state
    the window word decides first (the stage-window word is the previous load's leftover, then the title overlay's 0x14, then the
    stage overlay's 0x13), then Game_stage ascending, except that the MENU state's wait for START (Game_stage != 0) comes before
    the New Game menu's flag frame (Game_stage 0). The probe logs counts, not times, so this is the smoke's known sequence."""
    state, gs, win = phase
    win_rank = {0x14: 1, 0x13: 2}.get(win, 0)
    return (state_key(state), win_rank, (gs == 0) if state == "MENU" else 0, gs, win)


def analyse(universe, hits, hle):
    """{'phases': [...], 'rungs': [...], 'unattributed': {...}} from merged hits. A phase is (state, Game_stage, window word); a
    rung is the union of the phases its predicate takes plus every earlier rung's."""
    phases, unattributed = {}, collections.Counter()
    for (state, gs, win, addr), n in hits.items():
        fn = attribute(universe, win, addr)
        ph = phases.setdefault((state, gs, win), {"hits": 0, "entered": set()})
        if fn is None:
            unattributed[(state, win)] += n
            continue
        ph["hits"] += n
        ph["entered"].add(fn)
    order = sorted(phases, key=phase_order_key)
    seen, plist = set(), []
    for k in order:
        ph = phases[k]
        game = {f for f in ph["entered"] if f.tier != "library"}
        new = game - seen
        seen |= game
        plist.append({"state": k[0], "gs": k[1], "win": k[2], "hits": ph["hits"], "entered": len(game),
                      "asm": sum(f.tier == "asm" for f in game), "c": sum(f.tier != "asm" for f in game), "new": len(new),
                      "library": len({f.name for f in ph["entered"] if f.tier == "library"})})
    rungs, cum, prev_asm, prev_game = [], set(), set(), set()
    for name, what, pred in RUNGS:
        cum |= {f for k in order if pred(k[0], k[1]) for f in phases[k]["entered"]}
        # a rung includes every earlier one: the predicates are not nested, so add by accumulation
        game = {f for f in cum if f.tier != "library"}
        asm = sorted((f for f in game if f.tier == "asm"), key=lambda f: (-f.size, f.name))
        lib = sorted({f.name for f in cum if f.tier == "library"})
        by_seg = {seg: {"asm": sum(1 for f in game if f.seg == seg and f.tier == "asm"),
                        "c": sum(1 for f in game if f.seg == seg and f.tier != "asm"),
                        "functional": sum(1 for f in game if f.seg == seg and f.tier == "functional")} for seg in SEGMENTS}
        buckets = collections.OrderedDict((label, 0) for _, label in SIZE_BUCKETS)
        for f in asm:
            buckets[bucket(f.size)] += 1
        new_asm = sorted((f for f in asm if f not in prev_asm), key=lambda f: (f.addr, f.name))
        rungs.append({
            "name": name, "what": what, "game": len(game), "by_seg": by_seg,
            "asm": len(asm), "c": len(game) - len(asm), "functional": sum(f.tier == "functional" for f in game),
            "asm_bytes": sum(f.size for f in asm), "buckets": dict(buckets),
            "largest": [(f.name, f.size) for f in asm[:LARGEST]],
            "new_game": len(game - prev_game), "new_asm": [(f.name, f.size, f.seg) for f in new_asm],
            "library": lib, "hle": [n for n in lib if n in hle], "no_hle": [n for n in lib if n not in hle],
            "asm_names": sorted(f.name for f in asm), "c_names": sorted(f.name for f in game if f.tier != "asm"),
        })
        prev_asm, prev_game = set(asm), set(game)
    return {"phases": plist, "rungs": rungs, "unattributed": {f"{s}/win=0x{w:08x}": n for (s, w), n in sorted(unattributed.items())}}


def describe(result, plan_text=""):
    lines = [plan_text] if plan_text else []
    lines.append("phases (smoke state / Game_stage / word at 0x80100000): game functions entered, asm / C, new = not entered in an earlier phase")
    for p in result["phases"]:
        lines.append(f"  {p['state']:5s} gs={p['gs']:<2d} win=0x{p['win']:08x}: {p['entered']:4d} entered (asm {p['asm']} / C {p['c']}), "
                     f"{p['new']} new, {p['library']} library function(s), {p['hits']:,} entries")
    if result["unattributed"]:
        lines.append("  entries at an address that is no function of the overlay loaded then: " +
                     ", ".join(f"{k} {n:,}" for k, n in result["unattributed"].items()))
    for r in result["rungs"]:
        seg = ", ".join(f"{s} {r['by_seg'][s]['asm'] + r['by_seg'][s]['c']}" for s in SEGMENTS if r["by_seg"][s]["asm"] + r["by_seg"][s]["c"])
        lines.append("")
        lines.append(f"rung {r['name']}: {r['what']}")
        lines.append(f"  game functions entered {r['game']} ({seg}): asm {r['asm']} / C {r['c']}"
                     + (f" (of them FUNCTIONAL {r['functional']})" if r["functional"] else "") + f"; {r['new_game']} new since the previous rung")
        lines.append(f"  asm bytes {r['asm_bytes']:,}; asm by size: " + "  ".join(f"{k}: {v}" for k, v in r["buckets"].items()))
        if r["largest"]:
            lines.append("  largest asm: " + ", ".join(f"{n} {s}" for n, s in r["largest"]))
        if r["new_asm"]:
            n, size = len(r["new_asm"]), sum(s for _, s, _ in r["new_asm"])
            names = ": " + ", ".join(f"{a} {b}" for a, b, _ in r["new_asm"]) if n <= NEW_LIST_LIMIT else ""
            lines.append(f"  new asm since the previous rung: {n}, {size:,} bytes{names}")
        lines.append(f"  library functions entered {len(r['library'])}: {len(r['hle'])} with HLE, {len(r['no_hle'])} without")
        if r["no_hle"]:
            lines.append("    without HLE: " + " ".join(r["no_hle"]))
    return "\n".join(lines)


def describe_plan(universe, passes):
    tier = collections.Counter()
    for f in universe["main"].values():
        tier[("main", f.tier)] += 1
    for oid, per in universe["ovl"].items():
        for f in per.values():
            tier[(oid, f.tier)] += 1
    parts = [f"{s} {sum(v for (g, _), v in tier.items() if g == s)} (asm {tier[(s, 'asm')]})" for s in SEGMENTS]
    return (f"universe: game functions {', '.join(parts)}; library functions in main {len(universe['library'])}, "
            f"{len(universe['called'])} of them called directly from game code\n"
            f"breakpoints: {len(universe['breakpoints'])} in {len(passes)} pass(es) of " + "/".join(str(len(p)) for p in passes))


# --- running ------------------------------------------------------------------------------------------------------------------

def under_build(path, what):
    """The absolute path of an output, which must lie under build/ **by its own spelling**: no `..` component and no symbolic link
    among the existing components from build/ down (`buildpath.under_build`, shared by every runner; lstat before anything is
    resolved). Missing components are fine. Returns the lexical path."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def checked_destination(path, what):
    """The path of a file this tool writes: under build/ by its own spelling (`under_build`), not a directory, not a symlink itself. Checked before
    Redux starts or any file is opened."""
    p = Path(path)
    if p.is_symlink():
        raise SetupError(f"{what} {p} is a symbolic link: every output of this tool is a plain file under build/")
    p = under_build(p, what)
    if p.is_dir():
        raise SetupError(f"{what} {p} is a directory")
    buildpath.check_output_file(p, what, SetupError)
    return p


PROBE_SYMBOLS = ("Game_stage", "_gp")


def probe_syms(symbols):
    """{name for the probe: value} from smoke.elf_symbols' result: Game_stage and ROCK_NEO's gp (`_gp`)."""
    by_name = {n: a for n, a, _, _ in symbols}
    missing = [n for n in PROBE_SYMBOLS if n not in by_name]
    if missing:
        raise SetupError("symbol(s) not in the ELF: " + ", ".join(missing))
    return {"Game_stage": by_name[PROBE_SYMBOLS[0]], "Main_gp": by_name[PROBE_SYMBOLS[1]]}


def run_pass(index, addrs, cue, elf, frames, dwell, timeout, out, redux, log=None, grace=5.0):
    """One boot with the probe on `addrs`. Returns (ok, message, log text, smoke result dict, the BIOS Redux says it loaded). The probe's raw log is kept as
    <out>/pass<index>.log whatever happens."""
    final_log = checked_destination(Path(out) / f"pass{index}.log", "the pass log")
    if log:
        log = checked_destination(log, "--log")
    parent = under_build(SCRATCH_PARENT, "the scratch directory")
    try:
        Path(out).mkdir(parents=True, exist_ok=True)
        parent.mkdir(parents=True, exist_ok=True)
        work = Path(tempfile.mkdtemp(prefix="mml-fncov-", dir=parent))
    except OSError as e:
        raise SetupError(f"{e.filename or out}: {e.strerror or e}") from e
    try:
        smoke_syms = work / "smoke_syms.lua"
        smoke.write_syms(elf, smoke_syms, ranges=smoke.SMOKE_RANGES)
        probe_syms_path = work / "fncov_syms.lua"
        probe_syms_path.write_text(smoke.syms_lua(probe_syms(smoke.elf_symbols(elf))))
        listing = work / "list.txt"
        listing.write_text("".join(f"{a:08x}\n" for a in addrs))
        result, probe_log, redux_out = work / "result.txt", work / "fncov.log", work / "redux.log"
        env = dict(os.environ, MML_SMOKE_RESULT=str(result), MML_SMOKE_SYMS=str(smoke_syms), MML_SMOKE_LIVE_FRAMES=str(frames),
                   MML_SMOKE_PROBE=str(PROBE), MML_FNCOV_LOG=str(probe_log), MML_FNCOV_LIST=str(listing),
                   MML_FNCOV_SYMS=str(probe_syms_path))
        env.pop("MML_SMOKE_SHOTS", None)
        env.pop("MML_SMOKE_MENU_DWELL", None)
        env.pop("MML_SMOKE_NO_INPUT", None)       # only redux_frame.py plays without input
        if dwell > 0:
            env["MML_SMOKE_MENU_DWELL"] = str(dwell)
        cmd = smoke.redux_command(redux, cue, SCRIPT, (work / "mc1.mcd", work / "mc2.mcd"))

        def publish():
            """The probe's raw log (kept for a failed or interrupted run too: it is the diagnostic) and Redux's stdout to --log,
            both written without following a link."""
            text = probe_log.read_text() if probe_log.is_file() else ""
            buildpath.write_output_file(final_log, text, "the pass log", SetupError)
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
                print(f"redux_fncov: not published: {e}", file=sys.stderr)
            raise
        text = result.read_text() if result.is_file() else ""
        log_text = publish()
    finally:
        shutil.rmtree(work, ignore_errors=True)
    res = smoke.parse_result(text)
    if r.exception:
        return False, f"Redux reported a CPU exception: {r.exception.strip()}", log_text, res, r.bios
    if r.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s ({text.strip() or 'no result'})", log_text, res, r.bios
    if res["kind"] != "PASS" or r.returncode != 0:
        return False, f"the boot smoke did not pass: {text.strip() or 'no result'} (Redux status {r.returncode})", log_text, res, r.bios
    return True, f"smoke PASS ({text.strip()}) [{r.seconds:.0f} s] ({smoke.bios_text(r.bios)})", log_text, res, r.bios


def smoke_frames(res):
    return tuple(res.get(k) for k in ("title", "menu", "stage"))


def measure(args):
    """Everything: universe, passes, analysis. Returns (exit status, printed text, JSON dict or None)."""
    cue, elf, redux = Path(args.cue).resolve(), Path(args.elf).resolve(), Path(args.redux).resolve()
    needed = [("disc image cue (make disc)", cue), ("ELF (make)", elf), ("boot script", SCRIPT), ("probe script", PROBE)]
    if not args.plan:
        needed.append(("Redux binary (make redux)", redux))
    for what, p in needed:
        if not p.is_file():
            raise SetupError(f"no {what}: {p}")
    # every path a run writes is judged before the first directory is created, file written or subprocess started (read_universe
    # runs objdump): the pass count is not known yet, so what exists already under the pass names is judged by pattern, and the exact
    # names once the plan is made
    pre = buildpath.Preflight(under_build, SetupError)
    out = pre.tree(args.out, "--out", "pass[0-9]*.log")
    if args.json:
        pre.file(args.json, "--json")
    if args.log:
        base = under_build(args.log, "--log")
        buildpath.check_tree(base.parent, "--log", SetupError, glob.escape(base.name) + ".[0-9]*")
    pre.scratch(SCRATCH_PARENT)
    universe = read_universe(elf, args.ovl_dir)
    passes = plan_passes(universe["breakpoints"], args.pass_size)
    plan_text = describe_plan(universe, passes)
    hle = hle_names()
    if args.plan:
        return 0, plan_text, None
    for i in range(len(passes)):
        pre.file(out / f"pass{i}.log", "the pass log")
    logs_for = [pre.file(f"{args.log}.{i}", "--log") for i in range(len(passes))] if args.log else [None] * len(passes)
    logs, frames, bioses, status = [], [], [], 0
    for i, addrs in enumerate(passes):
        ok, msg, text, res, bios = run_pass(i, addrs, cue, elf, args.frames, args.menu_dwell, args.timeout, out, redux,
                                      logs_for[i], args.grace)
        print(f"== fncov pass {i + 1}/{len(passes)} ({len(addrs)} breakpoints): {msg}", flush=True)
        if not ok:
            print(f"redux_fncov: FAILED: pass {i + 1}: {msg} (raw log: {out / f'pass{i}.log'})", file=sys.stderr)
            return 1, "", None
        bioses.append(bios)
        _, why = smoke.common_bios(bioses)
        if why:
            print(f"redux_fncov: FAILED: pass {i + 1}: {why} (a count that mixes BIOSes is not one measurement)", file=sys.stderr)
            return 1, "", None
        try:
            log = parse_log(text)
        except ValueError as e:
            print(f"redux_fncov: malformed probe log: {e} (raw log: {out / f'pass{i}.log'})", file=sys.stderr)
            return 1, "", None
        problems = validate_log(log, len(addrs))
        if problems:
            for pr in problems:
                print(f"redux_fncov: FAILED: pass {i + 1}: probe log: {pr} (raw log: {out / f'pass{i}.log'})", file=sys.stderr)
            status = 1
            continue
        logs.append(log)
        frames.append(smoke_frames(res))
    if status:
        return status, "", None
    if not any(log["hits"] for log in logs):
        print("redux_fncov: FAILED: no function entry was seen in any pass (a measurement that saw nothing is a broken probe)",
              file=sys.stderr)
        return 1, "", None
    result = analyse(universe, merge_hits(logs), hle)
    result["passes"] = [{"breakpoints": len(a), "title": f[0], "menu": f[1], "stage": f[2], "bios": b}
                        for a, f, b in zip(passes, frames, bioses)]
    result["bios"] = smoke.common_bios(bioses)[0]
    head = [plan_text, f"Redux ran on: {smoke.bios_text(result['bios'])} (every pass)", "smoke state changes (frame) per pass: " + "; ".join(
        f"title @f{f[0]} menu @f{f[1]} stage @f{f[2]}" for f in frames)]
    if len(set(frames)) > 1:
        head.append("note: the passes disagree on the frame of a state change; counts may differ by that much run-to-run noise")
    if args.menu_dwell:
        head.append(f"menu dwell: {args.menu_dwell} vsyncs with no input (MML_SMOKE_MENU_DWELL)")
    result["menu_dwell"] = args.menu_dwell
    result["frames"] = args.frames
    result["unattributed_hits_ignored"] = sum(result["unattributed"].values())
    return 0, describe(result, "\n".join(head)), result


def json_report(result):
    """The result for --json: stable keys, sorted lists."""
    return {"version": 1, "bios": result["bios"], "frames": result["frames"], "menu_dwell": result["menu_dwell"], "passes": result["passes"],
            "phases": result["phases"], "rungs": result["rungs"], "unattributed": result["unattributed"]}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", default=str(ROOT / "build/us/MML.cue"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--ovl-dir", default=str(ROOT / "build/us/ovl"), help="the overlay ELFs (default build/us/ovl)")
    ap.add_argument("--frames", type=int, default=1200, help="frames the first stage runs after it is reached (default 1200)")
    ap.add_argument("--menu-dwell", type=int, default=0, metavar="VSYNCS",
                    help="hold the New Game menu this long with no input before starting the stage (default 0: the plain smoke)")
    ap.add_argument("--pass-size", type=int, default=600, help="most breakpoints per pass (LuaJIT's callback limit, default 600)")
    ap.add_argument("--timeout", type=float, default=600.0, help="wall-clock seconds per pass (default 600)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="raw logs (default build/pc/fncov; must be under build/)")
    ap.add_argument("--json", metavar="FILE", help="also write the full result here (under build/)")
    ap.add_argument("--plan", action="store_true", help="print the universe and the pass plan, run nothing")
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--log", metavar="FILE", help="also write Redux's stdout here (FILE.<pass>)")
    ap.add_argument("--grace", type=float, default=5.0)
    args = ap.parse_args(argv)
    if args.menu_dwell < 0 or args.pass_size < 1:
        ap.error("--menu-dwell must be >= 0 and --pass-size >= 1")
    try:
        with smoke.terminate_guard() as guard:
            status, text, result = measure(args)
            guard.check()
        if status:
            return status
        print(text)
        if args.json and result is not None:
            path = checked_destination(args.json, "--json")
            path.parent.mkdir(parents=True, exist_ok=True)
            buildpath.write_output_file(path, json.dumps(json_report(result), indent=1, sort_keys=True) + "\n", "--json", SetupError)
        return 0
    except SetupError as e:
        print(f"redux_fncov: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_fncov: setup error: {e}", file=sys.stderr)
        return 2
    except OSError as e:
        print(f"redux_fncov: setup error: {e.filename or ''}: {e.strerror or e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_fncov: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
