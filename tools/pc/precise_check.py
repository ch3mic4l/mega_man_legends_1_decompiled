#!/usr/bin/env python3
"""The lookup of the exact corners in the game (src/pc/features/precise/lookup.h; docs/design-2.0/precise-lookup.md; renderer-plan.md,
row P2): the twin runs, the counts per stage beside P5's sample, and the cost. Needs the disc image and `build/pc/pc_game` (for a
Vulkan mode: `make pc-vk-game` and a Vulkan driver). Everything it writes goes under build/ (game output: never committed).

    precise_check.py twin  [--case ROUTE[:SEED]]... [--modes off,vulkan,shadow] [--frames N] [--frame-list N] [--jobs J]
    precise_check.py stages [--stages 0-30] [--frames 12000] [--jobs J]
    precise_check.py cost  [--stage 3] [--frames 12000] [--pairs 3] [--base-program FILE]

A ROUTE is `new` (power on, New Game) or a stage number (the forged card of `tools/pc/ssweep.sh`: New Game, a card saved at pass
8000 as that stage, then Continue). With `:SEED` the run also gets the random input of `tools/pc/walkgen.py SEED` from pass 5600 on
(the seed replays it).

twin    THE DEFINITION: with the lookup on, every GP0 word that reaches either renderer, the game's RAM, its timing and every
        picture are the same as with it off. Per case and renderer mode two runs of pc_game that differ only in `--precise off` /
        `--precise count`, both with `--precise-trace`: a line per pass of the frame loop with a running hash of every word, data
        word, GP1 word and read that reached the GPU's ports (the software GPU hears every call in every mode) and, every
        --ram-every-th pass, a hash of the whole RAM and the scratchpad. Compared: the trace lines one by one (the first differing
        pass is printed with both lines), the trace's closing line, the `--ramhash` checkpoint chains, the pictures of three
        passes byte for byte, and the renderer switch's own lines (which in shadow mode hold the comparison's counts, and with
        --frame-list the check of every N-th kept list). The pass a word arrives in is part of the line, so a run whose timing
        moved differs too. In a Vulkan mode EACH run by itself must also have stayed on the renderer that was asked for: equal
        twins that both lost it prove nothing about it (RENDERER below).
stages  one Continue run of --frames passes per stage with `--precise count`; the share of corners with an exact place, per stage,
        beside P5's table (parsed from docs/design-2.0/gte-record.md, "Continue sweep after P5": its probe build counted the same
        routes with every hand-made corner reporting itself; its "before" column must be P1's first sample). A row is the stage of
        its own route, as in both tables. A row is equal when its exact corners, all its corners and its whole-pixel corners by
        group are P5's; any other is DIFFERENT and the run fails (--report-different:
        the row is printed and the run goes on; the report then has to explain each).
cost    --pairs times: one run with the lookup off and one with it on, in turn, the original renderer; the processor time of
        each run and the difference per pass. With --base-program also a run of that program (an earlier revision, no switch):
        off against it is the cost of the lookup when off.

A CHECK THAT CANNOT JUDGE FAILS. Each of these is a FAIL line, never a skipped row: a run that does not end at its frame bound
(a stop, a hang, a setup error); a log without trace lines, with a trace line that does not parse, with fewer lines than passes,
with passes out of order, without a RAM hash, or whose GPU heard nothing (a run without a picture has no GPU: every run here asks
for pictures); twins with different numbers of lines; a run with the lookup on that looked up no polygon, or whose report is not
there or does not parse; a run with the lookup off that printed a count or whose table line (all 0) is not there; a missing or empty checkpoint chain; a missing picture;
a table that overflowed, was not allocated, or refused an id; RENDERER, in a Vulkan mode, for each of the two runs: no startup line
`pc_game: renderer=...`, more than one, or one that names another mode than the one asked for (`vulkan`; `original, shadowed by
vulkan` for shadow); any line that says the Vulkan GPU was lost (`Vulkan stopped`, `Vulkan cannot start`, `using the original
renderer`), also when both twins have the same one; no closing line `gpu_select: renderer=... fallbacks=N`, more than one, one that
names another renderer than the one asked for, or one with N not 0; in `stages` a stage without its line where P5 has one, or either
table not found in the document, not 31 rows long, or the two not agreeing on what came before P5; in `cost` a difference that cannot be told from the spread of the runs is printed
as such, with the spread. tests/test_precise_check.py has a test per line of this paragraph."""
import argparse
import concurrent.futures
import json
import re
import resource
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = "build/pc/precise"
P1_DOC = "docs/design-2.0/gte-record.md"
MODES = ("off", "vulkan", "shadow")
TRACE_RE = re.compile(r"^precise: pass (\d+) stage (-?\d+) events (\d+) words (\d+) hash ([0-9a-f]{8})(?: ram ([0-9a-f]{8}))?$")
END_RE = re.compile(r"^precise: trace: passes=(\d+) events=(\d+) words=(\d+) hash=([0-9a-f]{8}) ram=([0-9a-f]{8})$", re.M)
STAGE_RE = re.compile(r"^precise: stage (\d+|other): polygons (\d+) \(all=(\d+), some=(\d+), none=(\d+), no address=(\d+)\); corners "
                      r"exact=(\d+) of (\d+) \((\d+) permille\); whole-pixel corners by group:((?: [0-9A-F]{2}h=\d+){8})$", re.M)
TABLE_RE = re.compile(r"^precise: table: ids=(\d+) frames=(\d+) largest frame=(\d+) largest kept=(\d+) of (\d+); overflow=(\d+) "
                      r"no table=(\d+) expired=(\d+); lookups=(\d+)$", re.M)
SOME_RE = re.compile(r"^precise: some exact: code ([0-9A-F]{2})h, corners ([01]{4}) \(corner 0 first\): (\d+)$", re.M)
CODE_RE = re.compile(r"^precise: stage (\d+|other) code ([0-9A-F]{2})h: all=(\d+) some=(\d+) none=(\d+) no address=(\d+)$", re.M)
SWITCH_RE = re.compile(r"^(?:gpu_select: |pc_game: (?:Vulkan|renderer=)).*$", re.M)
# The renderer a run was on, from the three kinds of line the game prints about it (src/pc/features/renderer_opt.c: the startup
# line and `Vulkan cannot start`; src/pc/gpu/gpu_select.c: `Vulkan stopped` and the closing line of gpu_select_report).
STARTUP_RE = re.compile(r"^pc_game: renderer=(.*?) \((.*)\)$")
STARTUP_NAME = {"vulkan": "vulkan", "shadow": "original, shadowed by vulkan"}
LOST_RE = re.compile(r"Vulkan stopped|Vulkan cannot start|using the original renderer")
CLOSING_RE = re.compile(r"^gpu_select: renderer=(\w+)(?: \(.*\))? frames=(\d+) commands=(\d+) fallbacks=(\d+)$")
P5_ROW_RE = re.compile(r"^\| (\d+) \| (\d+) \| (\d+|—) \| (\d+|=|—) \| ([^|]*) \| ([^|]*) \|$", re.M)
P1_ROW_RE = re.compile(r"^\| (\d+) \| (\d+|—) \| (\d+) \| ([^|]*) \|$", re.M)
NEW_GAME = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS"]
CONTINUE = ["--press", "cd:9+400", "START", "--press", "cd:9+700", "DOWN", "--press", "cd:9+800", "CROSS", "--press", "cd:9+1100", "CROSS",
            "--press", "cd:9+1300", "CROSS", "--press", "cd:9+1500", "CROSS"]
CARD_PASS = 8000        # ssweep.sh's
MARGIN = 2              # a trace may be this many lines short of --frames (the limit ends the run inside a pass)


class Fail(Exception):
    pass


# ---- reading a log ------------------------------------------------------------------------------------------------------------

def trace(text):
    """The trace lines of a log as [(pass, stage, events, words, hash, ram or None, line)]; raises Fail for a trace nobody can
    compare (none, a broken line, passes out of order)."""
    rows = []
    for line in text.splitlines():
        if not line.startswith("precise: pass "):
            continue
        m = TRACE_RE.match(line)
        if m is None:
            raise Fail(f"a trace line does not parse: {line[:120]!r}")
        rows.append((int(m[1]), int(m[2]), int(m[3]), int(m[4]), m[5], m[6], line))
    if not rows:
        raise Fail("no trace line (was the run started with --precise-trace?)")
    if [r[0] for r in rows] != list(range(1, len(rows) + 1)):
        raise Fail("the trace's passes are not 1, 2, 3, ...")
    return rows


def judge_trace(rows, frames):
    """Problems of one run's trace by itself."""
    problems = []
    if len(rows) < frames - MARGIN:
        problems.append(f"{len(rows)} trace lines for {frames} passes")
    if rows[-1][2] == 0 or rows[-1][3] == 0:
        problems.append("the GPU heard nothing (a run without a picture has no GPU)")
    if not any(r[5] for r in rows):
        problems.append("no trace line has a RAM hash")
    return problems


def compare_traces(off, on):
    """None when the two traces are equal, else one line naming the first differing pass."""
    for a, b in zip(off, on):
        if a[6] != b[6]:
            what = "the RAM" if a[:5] == b[:5] else "the words to the GPU" if a[1] == b[1] else "the stage"
            return f"first differing pass {a[0]} ({what}): off `{a[6]}`, on `{b[6]}`"
    if len(off) != len(on):
        return f"{len(off)} trace lines off, {len(on)} on"
    return None


def judge_renderer(mode, lines):
    """Problems of ONE run's renderer lines (SWITCH_RE's) in the Vulkan mode `mode`: the run must have started on the renderer that
    was asked for, never lost it, and ended on it. Judged per run, never by comparing the twins: two runs that fall back alike
    have equal lines. A line this cannot read is a problem, not a pass."""
    if mode not in STARTUP_NAME:
        raise Fail(f"judge_renderer: {mode} is not a Vulkan mode")
    problems = []
    starts = [ln for ln in lines if ln.startswith("pc_game: renderer=")]
    if len(starts) != 1:
        problems.append(f"{len(starts)} startup lines `pc_game: renderer=...` (1 wanted): the run was not on the {mode} renderer")
    else:
        m = STARTUP_RE.match(starts[0])
        if m is None:
            problems.append(f"the startup line does not parse: {starts[0][:120]!r}")
        elif m[1] != STARTUP_NAME[mode]:
            problems.append(f"the run started as renderer={m[1]}, not as the {mode} renderer that was asked for (renderer={STARTUP_NAME[mode]})")
    for ln in lines:
        if LOST_RE.search(ln):
            problems.append(f"the Vulkan GPU was lost during the run: `{ln[:160]}`")
    ends = [ln for ln in lines if ln.startswith("gpu_select: renderer=")]
    if len(ends) != 1:
        problems.append(f"{len(ends)} closing lines `gpu_select: renderer=...` (1 wanted): nothing says which renderer the run ended on")
    else:
        m = CLOSING_RE.match(ends[0])
        if m is None:
            problems.append(f"the closing line does not parse: {ends[0][:120]!r}")
        else:
            if m[1] != mode:
                problems.append(f"the run ended on renderer={m[1]}, not on {mode}")
            if int(m[4]) != 0:
                problems.append(f"the switch counted fallbacks={m[4]}")
    return problems


def counts(text):
    """The report of a run with `--precise count`: {"stages": {name: {...}}, "table": {...}, "some": [...], "codes": [...]}; raises
    Fail when the report is not there or does not parse."""
    table = TABLE_RE.findall(text)
    if len(table) != 1:
        raise Fail("the report's table line is " + ("missing" if not table else "there more than once"))
    keys = ("ids", "frames", "largest_frame", "largest_kept", "capacity", "overflow", "no_table", "expired", "lookups")
    out = {"table": dict(zip(keys, map(int, table[0]))), "stages": {}, "some": [], "codes": []}
    for line in text.splitlines():
        if line.startswith("precise: stage ") and " code " not in line.split(":")[1]:
            m = STAGE_RE.match(line)
            if m is None:
                raise Fail(f"a stage line does not parse: {line[:120]!r}")
            groups = {g[:3]: int(g[4:]) for g in m[10].split()}
            row = {"polygons": int(m[2]), "all": int(m[3]), "some": int(m[4]), "none": int(m[5]), "no_address": int(m[6]),
                   "exact": int(m[7]), "corners": int(m[8]), "permille": int(m[9]), "whole": groups}
            if row["polygons"] != row["all"] + row["some"] + row["none"] + row["no_address"] or row["exact"] > row["corners"] \
                    or sum(groups.values()) != row["corners"] - row["exact"]:
                raise Fail(f"a stage line does not add up: {line[:160]!r}")
            out["stages"][m[1]] = row
    out["some"] = [(c, p, int(n)) for c, p, n in SOME_RE.findall(text)]
    out["codes"] = [(s, c, int(a), int(b), int(d), int(e)) for s, c, a, b, d, e in CODE_RE.findall(text)]
    return out


def judge_counts(c):
    """Problems of a run with the lookup on: it must have looked, and its table must have held everything."""
    t = c["table"]
    problems = []
    if t["lookups"] == 0 or not c["stages"]:
        problems.append("the lookup was on and no polygon was looked up")
    if t["capacity"] == 0 or t["no_table"]:
        problems.append(f"the table was not allocated ({t['no_table']} corners without it)")
    if t["overflow"]:
        problems.append(f"the table overflowed ({t['overflow']} corners)")
    if t["expired"]:
        problems.append(f"{t['expired']} ids were asked for after their frame")
    return problems


def judge_off(text):
    """Problems of a run with the lookup off. With the trace on the game prints the report all the same: its table line is the
    run's own word that nothing was looked up, so it must be there, once, with every number 0, and no stage, code or pattern line
    beside it."""
    table = TABLE_RE.findall(text)
    if len(table) != 1:
        return ["the run with the lookup off has " + ("no table line: it does not say what it looked up" if not table else "more than one table line")]
    if any(int(n) for n in table[0]) or STAGE_RE.search(text) or CODE_RE.search(text) or SOME_RE.search(text):
        return ["the run with the lookup off printed counts"]
    return []


def chain(path):
    """The checkpoints of a --ramhash file as comparable rows; raises Fail when there is none."""
    try:
        doc = json.loads(Path(path).read_text())
        rows = [(c["n"], c["kind"], c["frame"], c["window"], c["stage"], tuple(c["pages"])) for c in doc["checkpoints"]]
    except (OSError, ValueError, KeyError, TypeError) as e:
        raise Fail(f"no RAM hash chain in {path} ({e})") from e
    if not rows:
        raise Fail(f"the RAM hash chain in {path} is empty")
    return rows


def p1_sample(text):
    """P1's table from the document's text: {stage: (hits or None, vertices, miss groups)}; raises Fail unless it has stages 0..30."""
    at = text.find("## First sample")
    end = text.find("\n## ", at + 1)
    if at < 0:
        raise Fail(f"{P1_DOC} has no section `First sample`")
    rows = {int(s): (None if h == "—" else int(h), int(v), g.strip()) for s, h, v, g in P1_ROW_RE.findall(text[at:end if end > 0 else None])}
    if sorted(rows) != list(range(31)):
        raise Fail(f"P1's table in {P1_DOC} has {len(rows)} rows, not the stages 0 to 30")
    return rows


def p5_sample(text):
    """P5's table from the document's text: {stage: (exact or None, corners, {group: whole-pixel corners})}; raises Fail unless it has
    the stages 0..30 and its columns before P5 are P1's first sample."""
    p1 = p1_sample(text)
    at = text.find("### Continue sweep after P5")
    end = text.find("\n### ", at + 1)
    if at < 0:
        raise Fail(f"{P1_DOC} has no section `Continue sweep after P5`")
    rows = {}
    for s, corners, before, after, missed_before, missed in P5_ROW_RE.findall(text[at:end if end > 0 else None]):
        s, corners = int(s), int(corners)
        if before == "—":
            rows[s] = (None, 0, {})
            continue
        exact = int(before if after == "=" else after)
        missed = [int(n) for n in (missed_before if missed.strip() == "=" else missed).split("/")]
        if len(missed) != 4 or exact + sum(missed) != corners:
            raise Fail(f"P5's table in {P1_DOC}, stage {s}: {exact} exact and the whole-pixel corners {missed} are not its {corners} corners")
        rows[s] = (exact, corners, dict(zip(("24h", "28h", "2Ch", "38h"), missed)))
        if s in p1 and p1[s][:2] != (int(before), corners):
            raise Fail(f"P5's table in {P1_DOC}, stage {s}: before P5 {before} of {corners}, P1's sample has {p1[s][0]} of {p1[s][1]}")
    if sorted(rows) != list(range(31)) or any((rows[s][0] is None) != (p1[s][0] is None) for s in rows):
        raise Fail(f"P5's table in {P1_DOC} has {len(rows)} rows, not the stages 0 to 30 of P1's sample")
    return rows


def stage_row(stage, p5, c):
    """(verdict, text) of one stage's row: P5's sample beside this run's counts. verdict: "equal", "DIFFERENT" or "FAIL"."""
    hits, vertices, groups = p5
    row = c["stages"].get(str(stage)) if c else None
    if hits is None:        # P5 had no polygon under this stage
        if row is None:
            return "equal", f"| {stage} | no sample | no sample | as P5: no polygon under this stage |"
        return "DIFFERENT", f"| {stage} | no sample | {row['exact']} of {row['corners']} ({row['permille']} permille) | DIFFERENT: P5 had none |"
    if row is None:
        return "FAIL", f"| {stage} | {hits} of {vertices} | no line | FAIL: the run counted nothing under its stage |"
    whole = " ".join(f"{g[:2]}:{n}" for g, n in row["whole"].items() if n)
    want = " ".join(f"{g[:2]}:{n}" for g, n in groups.items() if n)
    same = row["exact"] == hits and row["corners"] == vertices and whole == want
    text = (f"| {stage} | {hits} of {vertices} ({hits * 1000 // vertices} permille) | {row['exact']} of {row['corners']} ({row['permille']} permille) | "
            f"{row['all']} / {row['some']} / {row['none']} / {row['no_address']} | {whole or '-'} | "
            + ("equal" if same else f"DIFFERENT: exact {row['exact'] - hits:+d}, corners {row['corners'] - vertices:+d}; P5's whole-pixel corners {want or '-'}") + " |")
    return ("equal" if same else "DIFFERENT"), text


# ---- running ------------------------------------------------------------------------------------------------------------------

def under_out(a, name):
    path = (ROOT / a.out / name).resolve()
    build = (ROOT / "build").resolve()
    if build not in path.parents:
        raise Fail(f"--out {a.out} is not under build/")
    path.parent.mkdir(parents=True, exist_ok=True)
    return path


def game_run(a, log, frames, args, program_args, program=None):
    """One tools/pc/game_run.py run; returns (its closing line, processor seconds of the run)."""
    cmd = [sys.executable, str(ROOT / "tools/pc/game_run.py"), "--program", str(program or a.program), *args, "--log", str(log), "--frames", str(frames),
           "--timeout", str(a.timeout), "--", *program_args]
    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    t0 = time.monotonic()
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    after = resource.getrusage(resource.RUSAGE_CHILDREN)
    lines = [ln for ln in p.stdout.splitlines() if ln.startswith("pc-game: ") and "output in" not in ln]
    msg = lines[0].removeprefix("pc-game: ") if lines else f"no result line (status {p.returncode}): {(p.stderr or p.stdout).strip()[-200:]}"
    cpu = (after.ru_utime + after.ru_stime) - (before.ru_utime + before.ru_stime)
    return msg, cpu, time.monotonic() - t0


def reached(msg, frames):
    return f"frames {frames} reached" in msg


def make_card(a, stage):
    """The forged card of stage `stage` (ssweep.sh's): build/pc/cards/precise-sN.mcd; raises Fail when it was not saved."""
    name = f"precise-s{stage}.mcd"
    card = ROOT / "build/pc/cards" / name
    for f in (card, card.with_name(name + ".lock")):
        f.unlink(missing_ok=True)
    log = under_out(a, f"card-s{stage}.log")
    entry = ["--save-entry", "0"] if stage == 18 else []
    msg, _, _ = game_run(a, log, 10000, [*NEW_GAME, "--save-at", f"pass:{CARD_PASS}", "0", "--save-card", name, "--save-stage", str(stage), *entry], [])
    text = log.read_text(errors="replace") if log.is_file() else ""
    if not card.is_file() or card.stat().st_size == 0 or not re.search(r"pc_game: saved .* result 0", text):
        raise Fail(f"stage {stage}: the card was not made ({msg})")
    return card


def route_args(a, route, seed, label, frames, cards):
    """game_run.py's arguments for a route: its card (a copy of its own: two runs never share a card file) and its presses."""
    args = []
    if route == "new":
        args += NEW_GAME
    else:
        mine = ROOT / "build/pc/cards" / f"precise-{label}.mcd"
        shutil.copyfile(cards[route], mine)
        mine.with_name(mine.name + ".lock").unlink(missing_ok=True)
        args += ["--card1", str(mine), "--card1-scratch", *CONTINUE]
    if seed is not None:
        script = under_out(a, f"{label}.press")
        p = subprocess.run([sys.executable, str(ROOT / "tools/pc/walkgen.py"), str(seed), "--end", str(frames)], capture_output=True, text=True)
        if p.returncode != 0 or not p.stdout.strip():
            raise Fail(f"walkgen.py {seed} gave no script: {p.stderr.strip()[-200:]}")
        script.write_text(p.stdout)
        args += ["--press-file", str(script)]
    return args


def mode_args(mode, every, list_every):
    if mode == "off":
        return []
    return ["--renderer", "vulkan" if mode == "vulkan" else f"shadow:{every}"] + (["--frame-list", f"check:{list_every}"] if list_every else [])


def parse_case(text):
    route, _, seed = text.partition(":")
    if route != "new" and not (route.isdigit() and int(route) <= 63):
        raise Fail(f"--case {text}: a route is `new` or a stage number")
    if seed and not seed.isdigit():
        raise Fail(f"--case {text}: a seed is a number")
    return (route if route == "new" else int(route)), (int(seed) if seed else None)


def pool(a, jobs):
    """Runs the callables in a pool of a.jobs; returns their results in order (an exception of one is raised here)."""
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, a.jobs)) as ex:
        return [f.result() for f in [ex.submit(j) for j in jobs]]


def cards_for(a, routes):
    stages = sorted({r for r in routes if r != "new"})
    return dict(zip(stages, pool(a, [lambda s=s: make_card(a, s) for s in stages])))


# ---- twin ---------------------------------------------------------------------------------------------------------------------

def twin_pair(a, route, seed, mode, cards):
    """The two runs of one case in one mode; returns (problems, report lines)."""
    name = f"{'new' if route == 'new' else f's{route}'}{'' if seed is None else f'-w{seed}'}-{mode}"
    frames = a.frames
    dumps = sorted({frames // 2, 3 * frames // 4, frames - 3})
    logs, texts, msgs, pics, chains = {}, {}, {}, {}, {}
    problems, report = [], []
    for side in ("off", "on"):
        label = f"{name}-{side}"
        log = under_out(a, f"{label}.log")
        ram = under_out(a, f"{label}.ramhash.json")
        ram.unlink(missing_ok=True)
        extra = ["--precise", "count" if side == "on" else "off", "--precise-trace", str(a.ram_every), "--ramhash", str(ram), "--checkpoints", "1000",
                 *mode_args(mode, a.every, a.frame_list)]
        for d in dumps:
            png = under_out(a, f"{label}.pass{d}.png")
            png.unlink(missing_ok=True)
            extra += ["--dump-at", f"pass:{d}", str(png)]
        msgs[side], _, _ = game_run(a, log, frames, route_args(a, route, seed, label, frames, cards), extra)
        logs[side] = log
        texts[side] = log.read_text(errors="replace") if log.is_file() else ""
        pics[side] = [under_out(a, f"{label}.pass{d}.png") for d in dumps]
        chains[side] = ram
    rows = {}
    for side in ("off", "on"):
        if not reached(msgs[side], frames):
            problems.append(f"{name} {side}: the run did not end at its frame bound ({msgs[side]}; log {logs[side]})")
            continue
        try:
            rows[side] = trace(texts[side])
            problems += [f"{name} {side}: {p}" for p in judge_trace(rows[side], frames)]
        except Fail as e:
            problems.append(f"{name} {side}: {e}")
    if len(rows) < 2:
        return problems, report
    # the lookup really was on in one run and off in the other
    try:
        c = counts(texts["on"])
        problems += [f"{name} on: {p}" for p in judge_counts(c)]
        t = c["table"]
        looked = f"{t['lookups']} polygons looked up, {t['ids']} exact corners, largest frame {t['largest_frame']}, kept {t['largest_kept']} of {t['capacity']}"
    except Fail as e:
        problems.append(f"{name} on: {e}")
        looked = "no counts"
    problems += [f"{name} off: {p}" for p in judge_off(texts["off"])]
    why = compare_traces(rows["off"], rows["on"])
    if why is not None:
        problems.append(f"{name}: the traces differ: {why}")
    ends = [END_RE.findall(texts[s]) for s in ("off", "on")]
    if len(ends[0]) != 1 or ends[0] != ends[1]:
        problems.append(f"{name}: the trace's closing lines differ or are missing (off {ends[0]}, on {ends[1]})")
    try:
        ca, cb = chain(chains["off"]), chain(chains["on"])
        if ca != cb:
            first = next((x[0] for x, y in zip(ca, cb) if x != y), min(len(ca), len(cb)))
            problems.append(f"{name}: the RAM hash chains differ, first at checkpoint {first}")
        chain_text = f"{len(ca)} checkpoints"
    except Fail as e:
        problems.append(f"{name}: {e}")
        chain_text = "no chain"
    same_pics = 0
    for pa, pb in zip(pics["off"], pics["on"]):
        if not pa.is_file() or not pb.is_file() or pa.stat().st_size == 0:
            problems.append(f"{name}: no picture {pa.name}")
        elif pa.read_bytes() != pb.read_bytes():
            problems.append(f"{name}: the picture {pb.name} is not the one of the run with the lookup off")
        else:
            same_pics += 1
    sw = [SWITCH_RE.findall(texts[s]) for s in ("off", "on")]
    if sw[0] != sw[1]:
        problems.append(f"{name}: the renderer switch's lines differ: off {sw[0]}, on {sw[1]}")
    if mode != "off":
        # each run by itself: equal lines in both twins say nothing about the renderer they ran on
        for side, lines in zip(("off", "on"), sw):
            problems += [f"{name} {side}: {p}" for p in judge_renderer(mode, lines)]
    if mode != "off" and a.frame_list and not any("frame list" in ln and "differing=0" in ln for ln in sw[1]):
        problems.append(f"{name}: no line of the frame lists' check with differing=0 ({sw[1]})")
    last = rows["on"][-1]
    report.append(f"twin    {name}: {len(rows['on'])} passes, {last[2]} GPU events, {last[3]} words, {sum(1 for r in rows['on'] if r[5])} RAM hashes, "
                  f"{chain_text}, {same_pics} of {len(dumps)} pictures equal; on: {looked}; "
                  + ("0 differences" if not problems else f"{len(problems)} PROBLEMS"))
    report += [f"        {ln}" for ln in sw[1]]
    return problems, report


def cmd_twin(a):
    cases = [parse_case(c) for c in (a.case or ["new", "0:1", "6:2"])]
    modes = a.modes.split(",")
    if any(m not in MODES for m in modes):
        raise Fail(f"--modes takes {', '.join(MODES)}")
    cards = cards_for(a, [r for r, _ in cases])
    results = pool(a, [lambda r=r, s=s, m=m: twin_pair(a, r, s, m, cards) for r, s in cases for m in modes])
    problems = []
    for got, report in results:
        print("\n".join(report), flush=True)
        problems += got
    for p in problems:
        print(f"FAIL    {p}")
    summary = f"{len(cases)} cases x {len(modes)} modes ({a.modes}), {a.frames} passes each, a pair of runs each"
    if problems:
        print(f"precise-check twin: FAIL {summary}: {len(problems)} problems")
        return 1
    print(f"precise-check twin: PASS {summary}: every trace line, closing line, RAM hash chain, picture and switch line equal with the lookup off and on")
    return 0


# ---- stages -------------------------------------------------------------------------------------------------------------------

def stage_run(a, stage, cards):
    label = f"count-s{stage}"
    log = under_out(a, f"{label}.log")
    png = under_out(a, f"{label}.png")      # a picture: the run has a GPU
    msg, _, _ = game_run(a, log, a.frames, route_args(a, stage, None, label, a.frames, cards),
                         ["--precise", "count", "--dump-at", f"pass:{a.frames - a.frames // 40}", str(png)])
    text = log.read_text(errors="replace") if log.is_file() else ""
    if not reached(msg, a.frames):
        return stage, None, f"the run did not end at its frame bound ({msg}; log {log})"
    try:
        c = counts(text)
    except Fail as e:
        return stage, None, str(e)
    return stage, c, "; ".join(judge_counts(c))


def parse_stages(text):
    out = []
    for part in text.split(","):
        lo, _, hi = part.partition("-")
        out += list(range(int(lo), int(hi or lo) + 1))
    return out


def cmd_stages(a):
    p5 = p5_sample((ROOT / P1_DOC).read_text())
    stages = parse_stages(a.stages)
    if any(s not in p5 for s in stages):
        raise Fail("--stages: P5's table has the stages 0 to 30")
    made, problems = {}, []
    for s, card in zip(stages, pool(a, [lambda s=s: card_or_error(a, s) for s in stages])):
        if isinstance(card, Path):
            made[s] = card
        else:
            problems.append(card)
    results = {s: (c, why) for s, c, why in pool(a, [lambda s=s: stage_run(a, s, made) for s in made])}
    print("| Stage | P5: hits of vertices | P2: exact of corners | polygons all / some / none / no address | whole-pixel corners by group | |")
    print("| ---: | ---: | ---: | ---: | --- | --- |")
    different = 0
    total = {"exact": 0, "corners": 0, "p5_hits": 0, "p5_vertices": 0}
    some, codes = {}, {}
    for s in stages:
        c, why = results.get(s, (None, "no card"))
        if why:
            problems.append(f"stage {s}: {why}")
        if c is None:
            print(f"| {s} | | | | | FAIL: {why} |")
            continue
        verdict, text = stage_row(s, p5[s], c)
        print(text)
        different += verdict == "DIFFERENT"
        if verdict == "FAIL":
            problems.append(f"stage {s}: no line for the stage of its own route")
        row = c["stages"].get(str(s))
        if row and p5[s][0] is not None:
            total["exact"] += row["exact"]
            total["corners"] += row["corners"]
            total["p5_hits"] += p5[s][0]
            total["p5_vertices"] += p5[s][1]
        for code, pattern, n in c["some"]:
            some[(code, pattern)] = some.get((code, pattern), 0) + n
        for st, code, al, so, no, na in c["codes"]:
            if st == str(s):
                k = codes.setdefault(code, [0, 0, 0, 0])
                for i, v in enumerate((al, so, no, na)):
                    k[i] += v
        t = c["table"]
        print(f"        stage {s}: table: largest frame {t['largest_frame']}, largest kept {t['largest_kept']} of {t['capacity']}, lookups {t['lookups']}; "
              f"other stages seen in the route: {', '.join(k for k in c['stages'] if k != str(s)) or 'none'}")
    if total["corners"]:
        print(f"total   exact {total['exact']} of {total['corners']} ({total['exact'] * 1000 // total['corners']} permille); "
              f"P5 {total['p5_hits']} of {total['p5_vertices']} ({total['p5_hits'] * 1000 // max(1, total['p5_vertices'])} permille)")
    for code in sorted(codes):
        k = codes[code]
        print(f"code    {code}h: all {k[0]}, some {k[1]}, none {k[2]}, no address {k[3]} (the routes' own stages)")
    for (code, pattern), n in sorted(some.items(), key=lambda kv: -kv[1])[:40]:
        print(f"some    code {code}h corners {pattern}: {n} (all routes, all stages)")
    for p in problems:
        print(f"FAIL    {p}")
    if different and not a.report_different:
        problems.append(f"{different} rows are not P5's")
    summary = f"{len(stages)} stages, {a.frames} passes each"
    if problems:
        print(f"precise-check stages: FAIL {summary}: {len(problems)} problems, {different} rows DIFFERENT from P5's")
        return 1
    print(f"precise-check stages: PASS {summary}: " + ("every row is P5's" if not different else f"{different} rows DIFFERENT from P5's (reported)"))
    return 0


def card_or_error(a, stage):
    try:
        return make_card(a, stage)
    except Fail as e:
        return str(e)


# ---- cost ---------------------------------------------------------------------------------------------------------------------

def cmd_cost(a):
    cards = cards_for(a, [a.stage])
    sides = ["off", "on"] + (["base"] if a.base_program else [])
    cpu = {s: [] for s in sides}
    problems = []
    lookups = None
    for pair in range(a.pairs):
        for side in sides:
            label = f"cost-s{a.stage}-{side}-{pair}"
            log = under_out(a, f"{label}.log")
            png = under_out(a, f"{label}.png")
            extra = ["--dump-at", f"pass:{a.frames - a.frames // 40}", str(png)]
            if side != "base":
                extra += ["--precise", "count" if side == "on" else "off"]
            msg, seconds, wall = game_run(a, log, a.frames, route_args(a, a.stage, None, label, a.frames, cards), extra,
                                          program=a.base_program if side == "base" else None)
            if not reached(msg, a.frames):
                problems.append(f"{label}: the run did not end at its frame bound ({msg})")
                continue
            if side == "on":
                try:
                    c = counts(log.read_text(errors="replace"))
                    problems += [f"{label}: {p}" for p in judge_counts(c)]
                    lookups = c["table"]["lookups"], c["table"]["ids"]
                except Fail as e:
                    problems.append(f"{label}: {e}")
            cpu[side].append(seconds)
            print(f"run     {label}: {seconds:.2f} s of processor time, {wall:.2f} s of wall clock, {seconds * 1e6 / a.frames:.1f} us a pass", flush=True)
    if any(len(v) != a.pairs for v in cpu.values()):
        problems.append("not every run gave a time")
    else:
        best = {s: min(v) for s, v in cpu.items()}
        spread = {s: max(v) - min(v) for s, v in cpu.items()}
        per = (best["on"] - best["off"]) * 1e6 / a.frames
        noise = max(spread.values()) * 1e6 / a.frames
        print(f"cost    stage {a.stage}, {a.frames} passes, the original renderer, best of {a.pairs}: off {best['off'] * 1e6 / a.frames:.1f} us a pass, "
              f"on {best['on'] * 1e6 / a.frames:.1f} us a pass: {per:+.1f} us a pass with the GTE record and the lookup on"
              + (f" ({lookups[0]} polygons looked up, {lookups[1]} exact corners copied: {per * a.frames * 1e3 / max(1, lookups[0]):.0f} ns a polygon)" if lookups else "")
              + f"; the runs of one kind spread by up to {noise:.1f} us a pass"
              + ("" if abs(per) > noise else ": the difference is inside the spread and CANNOT BE TOLD from it"))
        if a.base_program:
            d = (best["off"] - best["base"]) * 1e6 / a.frames
            print(f"cost    off against the base program: {d:+.1f} us a pass (base {best['base'] * 1e6 / a.frames:.1f}); spread {noise:.1f}: "
                  + ("nothing measurable" if abs(d) <= noise else "MEASURABLE"))
            if abs(d) > noise and d > 0:
                problems.append(f"the lookup off costs {d:.1f} us a pass against the base program, more than the spread of the runs ({noise:.1f})")
    for p in problems:
        print(f"FAIL    {p}")
    print(f"precise-check cost: {'FAIL' if problems else 'PASS'} stage {a.stage}, {a.pairs} pairs")
    return 1 if problems else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description="The lookup of the exact corners in the game: twin runs, counts per stage, cost.")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--out", default=OUT, help=f"logs, hash files and pictures (under build/; default {OUT})")
    ap.add_argument("--timeout", type=float, default=3600.0, help="wall-clock seconds per run (default 3600)")
    ap.add_argument("--jobs", type=int, default=1, help="runs at a time (default 1; `cost` always runs one at a time)")
    sub = ap.add_subparsers(dest="cmd", required=True)
    t = sub.add_parser("twin")
    t.add_argument("--case", action="append", metavar="ROUTE[:SEED]", help="default: new, 0:1, 6:2")
    t.add_argument("--modes", default="off", help=f"renderer modes, comma separated, of {', '.join(MODES)} (default off: the original renderer)")
    t.add_argument("--frames", type=int, default=9000)
    t.add_argument("--ram-every", type=int, default=25, help="a RAM hash every N-th pass (default 25)")
    t.add_argument("--every", type=int, default=15, help="shadow mode compares every N-th frame (default 15)")
    t.add_argument("--frame-list", type=int, default=0, metavar="N", help="the Vulkan modes keep the frame lists and check every N-th")
    s = sub.add_parser("stages")
    s.add_argument("--stages", default="0-30")
    s.add_argument("--frames", type=int, default=12000)
    s.add_argument("--report-different", action="store_true", help="a row that is not P5's is printed, not a failure")
    c = sub.add_parser("cost")
    c.add_argument("--stage", type=int, default=3)
    c.add_argument("--frames", type=int, default=12000)
    c.add_argument("--pairs", type=int, default=3)
    c.add_argument("--base-program", metavar="FILE", help="a pc_game of an earlier revision, run beside the two")
    a = ap.parse_args(argv)
    a.program = str((ROOT / a.program).resolve())
    if not Path(a.program).is_file():
        print(f"precise-check: error: {a.program} not found: run `make pc` (or `make pc-vk-game` for a Vulkan mode)", file=sys.stderr)
        return 2
    if getattr(a, "base_program", None) and not Path(a.base_program).is_file():
        print(f"precise-check: error: --base-program {a.base_program} not found", file=sys.stderr)
        return 2
    if a.frames < 1000 or a.jobs < 1 or getattr(a, "pairs", 1) < 1 or getattr(a, "ram_every", 1) < 1:
        print("precise-check: error: --frames from 1000, --jobs, --pairs and --ram-every from 1", file=sys.stderr)
        return 2
    try:
        return {"twin": cmd_twin, "stages": cmd_stages, "cost": cmd_cost}[a.cmd](a)
    except Fail as e:
        print(f"precise-check {a.cmd}: FAIL ({e})")
        return 1


if __name__ == "__main__":
    sys.exit(main())
