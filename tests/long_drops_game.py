"""2.0 "Drops last longer" in the real game (docs/pc-port/extern-object-bounds-and-decl-vs-decl-alias-hazards-m7-pcbounds1-r1-m7-pcbounds1fix-r1.md, "Drops last longer"). Run inside an MJS game job, from the checkout:

    build/tip_game   pc_game of the revision under test
    build/base_game  pc_game of BASE (src/ and include/ of the integration branch the task started from), the control

`explore` prints what the sprays of each type row give at the test's standing place; `check` runs the cases and exits 1 on
the first that fails. The expected numbers (150 passes lying, a blink of 30 to 37, twice that with the option on) are the
brief's and the original's, none is read from the feature's code. No card, RAM or disc data leaves the job.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, "tools/pc")
import drop_trace  # noqa: E402

TIP, BASE = "build/tip_game", "build/base_game"
ROUTE = Path("config/pc_play_area2.press")
STAND = 740     # open ground of the first ruin (tests/run_shoot_game.py's checkpoint): the player stands there when the presses end
ON = ("--option", "game.long_drops=on")
SCRATCH = Path("build/long-drops")


def press_pass(line):
    return int(line.split(":")[1].split()[0])


def prefix(before):
    return "".join(line for line in ROUTE.read_text().splitlines(True) if not line.startswith("pass:") or press_pass(line) < before)


def shifted(first, before, by):
    """The route's presses of the passes first to before - 1, each `by` passes later."""
    return "".join(f"pass:{press_pass(line) + by} {line.split(None, 1)[1]}" for line in ROUTE.read_text().splitlines(True)
                   if line.startswith("pass:") and first <= press_pass(line) < before)


def play(name, frames, *args, binary=None, presses=None, dumps=None, env=None, check=True, card=True):
    """One headless run. Returns its folder: trace (the drop trace, the tip only), jev (the state lines of every pass), jev.<pass>.ram."""
    folder = SCRATCH / name
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    (folder / "input.press").write_text(presses if presses is not None else ROUTE.read_text())
    binary = binary or TIP
    cmd = [binary, "--chd", "disks/us/MEGAMAN_LEGENDS.chd", *(["--no-card1"] if card else []), "--no-audio", "--frames", str(frames),
           "--press-file", str(folder / "input.press"), "--jev-log", str(folder / "jev"), "--jev-step", "1", *args]
    if dumps:
        cmd += ["--jev-ramdump", dumps]
    if binary != BASE:
        cmd += ["--drop-trace", str(folder / "trace")]
    done = subprocess.run(cmd, capture_output=True, text=True, env=env)
    (folder / "out.txt").write_text(done.stdout + done.stderr)
    if check and done.returncode != 0:
        raise SystemExit(f"long_drops_game: FAIL: {name}: pc_game exit {done.returncode}: {(done.stdout + done.stderr)[-600:]}")
    return folder


def states(folder):
    """pass -> the Jev state line of that pass (stage, place, life, mode, the count of rand() calls, ...)."""
    found = {}
    for line in (folder / "jev").read_text(errors="replace").splitlines():
        m = re.match(r"S pass=(\d+) ", line)
        if m:
            found[int(m.group(1))] = line
    return found


def fact(line, name):
    m = re.search(rf"\b{name}=(-?\d+)", line)
    if not m:
        raise SystemExit(f"long_drops_game: FAIL: no {name}= in the state line {line[:120]!r}")
    return int(m.group(1))


def trace_lines(folder):
    """pass -> the trace's text after the pass and vblank numbers (use, full, gave, the drops' bytes)."""
    found = {}
    for line in (folder / "trace").read_text().splitlines():
        m = re.match(r"pass (\d+) vb \d+ (.*)", line)
        if m:
            found[int(m.group(1))] = m.group(2)
    return found


def drops(folder):
    got, closing = drop_trace.read(str(folder / "trace"))
    return got, closing


def ram(folder, number):
    data = (folder / f"jev.{number}.ram").read_bytes()
    if len(data) != 0x200000:
        raise SystemExit(f"long_drops_game: FAIL: {folder}: the RAM of pass {number} has {len(data)} bytes")
    return hashlib.sha256(data).hexdigest()


def spec(row, count=16):
    return f"{count | row << 8 | count << 16 | row << 24:x}"


def explore():
    def one(job):
        row, dx = job
        folder = play(f"explore-{row}-{dx}", STAND + 420, "--drop-spray", f"{STAND + 20}:{spec(row)}:{dx}", presses=prefix(STAND))
        got, closing = drops(folder)
        kinds = sorted({(d["kind"], d["size"]) for d in got})
        ends = sorted({d["end"] for d in got})
        last = states(folder)[STAND + 400]
        return (f"row {row} dx {dx}: {len(got)} drops, kinds and sizes {kinds}, ends {ends}, waits {sorted({d['wait'] for d in got})}, pool high "
                f"{closing['high']}, full {closing['full']}; at {STAND + 400}: hp {fact(last, 'hp')} stage {fact(last, 'stage')} x {fact(last, 'x')} z {fact(last, 'z')}")
    jobs = [(row, 300) for row in range(16)] + [(0, dx) for dx in (0, 150, 600, -300)]
    if len(sys.argv) > 2 and sys.argv[2].isdigit():
        globals()["STAND"] = int(sys.argv[2])
    with ThreadPoolExecutor(4) as pool:
        for line in pool.map(one, jobs):
            print(line, flush=True)
    # the route as recorded: which drops its fights leave, and how they end
    folder = play("explore-route", 4400)
    got, closing = drops(folder)
    for d in got:
        print(f"route: drop slot {d['slot']} from {d['from']} rest {d['rest']} kind {d['kind']} size {d['size']} wait {d['wait']} blink {d['blink']} "
              f"still {d['still']} end {d['end']}")
    print(f"route: pool high {closing['high']} at {closing['at']}, full {closing['full']}, {closing['passes']} passes")
    for number in (STAND, 1400, 1700, 2000, 2400, 3000, 3400, 4000, 4390):
        line = states(folder).get(number, "")
        print(f"route: pass {number}: {line[:230]}")


WAIT, BLINK = 150, (30, 37)     # the original's: passes lying, the blink's countdown
TABLE = 0x8A5A8                 # Stage_pickup_spray_type_rows in the game's memory (src/pc/functest/Stage_pickup_spray.c): rows of 16 type bytes
failures = []
PLANT = set()                   # planted faults in a case's own input (plant())
ROW = [0]                       # a type row whose sprays leave drops that run out their time at the standing place (case_kinds finds it)


def verdict(name, problems, said):
    if problems:
        failures.append(name)
        print(f"FAIL {name}: {problems[0]}" + (f" (and {len(problems) - 1} more)" if len(problems) > 1 else "") + f" [{said[:700]}]", flush=True)
    else:
        print(f"OK {name}: {said}", flush=True)


def wrong_lives(got, factor, blink_factor=None, on_from=None):
    """The timeout drops whose passes are not the expected ones: lying WAIT x factor, blinking blink_factor x its own countdown of 30 to 37.
    on_from: the option was switched on at the top of that pass, so a drop has the long time when its original wait ended in that pass or later."""
    bad = []
    for d in got:
        if d["end"] != "timeout":
            continue
        f = factor if on_from is None else 2 if d["wait150"] is not None and d["wait150"] >= on_from else 1
        fb = f if blink_factor is None else blink_factor
        if not (d["wait"] == WAIT * f and BLINK[0] <= (d["first_blink"] or 0) <= BLINK[1] and d["blink"] == fb * d["first_blink"]):
            bad.append(f"slot {d['slot']} from {d['from']}: lay {d['wait']}, blinked {d['blink']} (countdown {d['first_blink']}); expected {WAIT * f} and {fb} x the countdown")
    return bad


def sprayed(name, stand, sprays, after, *args, extra="", **kw):
    return play(name, stand + after, *[a for s in sprays for a in ("--drop-spray", s)], *args, presses=prefix(stand) + extra, **kw)


def type_rows(folder, number, rows=32):
    data = (folder / f"jev.{number}.ram").read_bytes()
    if len(data) != 0x200000:
        raise SystemExit(f"long_drops_game: FAIL: {folder}: the RAM of pass {number} has {len(data)} bytes")
    return [list(data[TABLE + 16 * row:TABLE + 16 * row + 16]) for row in range(rows)]


def case_kinds(stand):
    """Every kind and size: 150 + countdown with the option off, 300 + twice the countdown with it on; the same drops fall and come to rest.
    Which sizes there are is read from the game's own table in its memory (types 0 to 4; a higher byte makes no drop), not from the feature."""
    table = type_rows(play("kinds-table", stand + 12, presses=prefix(stand), dumps=str(stand + 10)), stand + 10)
    needed = {(kind, size) for kind in (0, 1) for row in table[:16] for size in row if size < 5}
    beyond = sorted({size for row in table[16:] for size in row if size < 5} - {size for _, size in needed})

    def one(job):
        row, mode = job
        folder = sprayed(f"kinds-{row}-{mode}", stand, [f"{stand + 20}:{spec(row)}:300"], 420 if mode == "off" else 640, *(ON if mode == "on" else ()))
        return row, mode, drops(folder)[0]
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(one, [(row, mode) for row in range(16) for mode in ("off", "on")]))
    problems, counts = [], {}
    if not needed:
        problems.append(f"the table at {TABLE:#x} holds no type below 5 in its rows 0 to 15: {table[:2]}")
    for mode, factor in (("off", 1), ("on", 2)):
        lives = [d for row, m, got in results if m == mode for d in got]
        timed = [d for d in lives if d["end"] == "timeout"]
        problems += [f"{mode}: {text}" for text in wrong_lives(lives, factor)]
        missing = needed - {(d["kind"], d["size"]) for d in timed}
        if missing:
            problems.append(f"{mode}: no drop of kind and size {sorted(missing)} ran out its time: not every kind and size of the table was seen")
        extra = {(d["kind"], d["size"]) for d in timed} - needed
        if extra:
            problems.append(f"{mode}: drops of kind and size {sorted(extra)}, which the table's rows 0 to 15 do not hold")
        counts[mode] = {key: sum(1 for d in timed if (d["kind"], d["size"]) == key) for key in sorted(needed)}
        counts[mode + " ends"] = {end: sum(1 for d in lives if d["end"] == end) for end in sorted({d["end"] for d in lives})}
    for row in range(16):
        off, on = ([(d["slot"], d["from"], d["rest"], d["kind"], d["size"]) for d in got] for r, m, got in sorted(results, key=lambda x: x[1], reverse=True) if r == row)
        if off != on:
            problems.append(f"row {row}: the drops' slots, first passes, passes of coming to rest, kinds or sizes differ between off and on")
    verdict(f"kinds at {stand}", problems, f"the table's rows 0 to 15 hold the sizes {sorted({size for _, size in needed})} (rows 16 to 31 also {beyond}); timeout drops per (kind, size): "
            f"off {counts.get('off')}, on {counts.get('on')}; ends off {counts.get('off ends')}, on {counts.get('on ends')}")
    good = sorted((-sum(d["end"] == "timeout" for d in got), row) for row, m, got in results if m == "off")
    ROW[:] = [row for count, row in good if -count >= 6] or [good[0][1]]


def first_wait_end(folder):
    """The first pass whose sample shows a blinking drop: the pass before it ended a wait of 150."""
    for number, text in sorted(trace_lines(folder).items()):
        if re.search(r" \d+:\d+:\d+:3:\d+:\d", text):
            return number
    return None


def case_base():
    """The recorded route, option off (a developer run's default): the same state lines on every pass and the same RAM as BASE's program."""
    probe = play("route-probe", 4400)
    end = first_wait_end(probe)
    dumps = (f"{end - 3}-{end + 3}," if end else "") + "1500,2000,3000,4000,4390"
    base, tip = play("route-base", 4400, binary=BASE, dumps=dumps), play("route-off", 4400, dumps=dumps)
    a, b = states(base), states(tip)
    problems = [] if len(a) > 4000 and sorted(a) == sorted(b) else [f"{len(a)} state lines of BASE, {len(b)} of the tip"]
    problems += [f"the state line of pass {n} differs" for n in sorted(a) if a[n] != b.get(n)][:1]
    passes = sorted(int(path.name.split(".")[1]) for path in base.glob("jev.*.ram"))
    if len(passes) < 5:
        problems.append(f"only {len(passes)} RAM dumps")
    problems += [f"the RAM of pass {n} differs" for n in passes if ram(base, n) != ram(tip, n)][:1]
    got, closing = drops(tip)
    problems += wrong_lives(got, 1)
    verdict("off = BASE on the recorded route", problems, f"{len(a)} state lines and the RAM of passes {passes} equal; {len(got)} drops, ends "
            f"{sorted({d['end'] for d in got})}, a first wait ended at {end}; pool high {closing['high']}")
    on = play("route-on", 4400, *ON)
    c = states(on)
    differs = [n for n in sorted(b) if b[n] != c.get(n)]
    lines_off, lines_on = trace_lines(tip), trace_lines(on)
    trace_differs = [n for n in sorted(set(lines_off) | set(lines_on)) if lines_off.get(n) != lines_on.get(n)]
    problems = []
    if end is None:
        if differs or trace_differs:
            problems.append(f"no wait ended, yet on differs from off at pass {(differs + trace_differs)[0]}")
    elif (trace_differs[:1] or [None])[0] != end or (differs and differs[0] < end):
        problems.append(f"a first wait ended at {end}; the traces first differ at {trace_differs[:1]}, the state lines at {differs[:1]}")
    got_on, closing_on = drops(on)
    problems += wrong_lives(got_on, 2)
    verdict("on and off on the recorded route", problems, f"the same to pass {end}; state lines first differ at {differs[:1] or 'no pass'}; ends off "
            f"{[(d['kind'], d['size'], d['wait'], d['blink'], d['end']) for d in got]}, on {[(d['kind'], d['size'], d['wait'], d['blink'], d['end']) for d in got_on]}; "
            f"pool high off {closing['high']}, on {closing_on['high']}")


def random_presses(seed, first, count):
    rng, lines, n = random.Random(seed), [], first
    while n < first + count:
        hold = rng.choice((2, 4, 8, 16, 30))
        keys = {rng.choice("UP DOWN LEFT RIGHT UP+LEFT UP+RIGHT DOWN+LEFT DOWN+RIGHT".split() + [""])}
        keys |= {rng.choice(("L1", "R1", "", "")), rng.choice(("SQUARE", "", "")), rng.choice(("CROSS", "", "", "")), rng.choice(("R2", "", "", "")),
                 rng.choice(("TRIANGLE", "", "", "", "")), rng.choice(("CIRCLE", "", "", "", ""))}
        mask = "+".join(sorted(filter(None, keys)))
        if mask:
            lines.append(f"pass:{n} {mask},{hold}\n")
        n += hold
    return "".join(lines)


def allowed_end(folder):
    """The first pass at whose top the trace shows what ends the twin rule: a drop the player has taken after it lay or blinked 180
    passes or more (150 and the shortest blink: the original could have lost it), or a drop that gave way. None: never."""
    lay, state, gave_before, last = {}, {}, 0, None
    for line in (folder / "trace").read_text().splitlines():
        m = drop_trace.LINE.match(line)
        if not m:
            continue
        number, gave = int(m.group(1)), int(m.group(5))
        if last is not None and number != last + 1:
            lay, state = {}, {}
        if gave > gave_before:
            return number
        now = {}
        for item in m.group(10).split():
            slot, _kind, _size, at, _timer, _shown = map(int, item.split(":"))
            now[slot] = at
            if at < 2:
                lay[slot] = 0
            elif at in (2, 3):
                lay[slot] = lay.get(slot, 0) + 1
            elif at >= 5 and state.get(slot) in (2, 3) and lay.get(slot, 0) >= WAIT + BLINK[0]:
                return number
        lay = {slot: count for slot, count in lay.items() if slot in now}
        state, gave_before, last = now, gave, number
    return None


def case_twin(stand, row, seeds=(0,) + tuple(range(1, 13)), dx=300, least=6, label=""):
    """The definition: with the same input the state lines (place, life, mode, windows, the count of rand() calls, ...) are the same with
    the option on as with it off on every pass until the player takes a drop the original could have lost or a drop gives way
    (allowed_end); the trace and the RAM are the same before the pass that ends a drop's original wait of 150 and differ there (the
    drop lies on). A second, smaller spray on the other side 280 passes after the standing pass (after the first sprays' waits have
    ended) throws the same pieces. Random input, fixed seeds; seed 0 is no input at all: nothing is taken, so it must be the same to its
    last pass, the second spray's own waits and blinks included. At least `least` seeds must have a wait that ends, and at least 2 the
    second spray inside the compared passes."""
    second = stand + 280

    def one(seed):
        extra = random_presses(seed, stand + 1, 540) if seed else ""
        sprays = [f"{stand + 20}:{spec(row)}:{dx}", f"{second}:{spec(row, 6)}:{-dx}"]
        end = first_wait_end(sprayed(f"twin-{seed}-probe", stand, sprays, 560, extra=extra))
        dumps = f"{stand + 25},{stand + 60},{stand + 120}," + (f"{end - 6}-{end + 2}" if end else f"{stand + 300}-{stand + 308}")
        off = sprayed(f"twin-{seed}-off", stand, sprays, 560, extra=extra, dumps=dumps)
        on = sprayed(f"twin-{seed}-on", stand, sprays, 560, *ON, extra=extra, dumps=dumps)
        lines_off, lines_on, a, b = trace_lines(off), trace_lines(on), states(off), states(on)
        stop = allowed_end(on)
        limit = stop if stop is not None else max(a) + 1
        trace_differs = [n for n in sorted(set(lines_off) | set(lines_on)) if lines_off.get(n) != lines_on.get(n)]
        state_differs = [n for n in sorted(a) if n < limit and a[n] != b.get(n)]
        passes = sorted(int(path.name.split(".")[1]) for path in off.glob("jev.*.ram"))
        ram_differs = [n for n in passes if ram(off, n) != ram(on, n)]
        ends = sorted({d["end"] for d in drops(off)[0]})
        thrown = [sorted((d["kind"], d["size"]) for d in drops(folder)[0] if second <= d["from"] <= second + 1) for folder in (off, on)]
        problems, pieces = [], None
        if len(a) < 550 or len(passes) != 12 or sorted(a) != sorted(b):
            problems.append(f"seed {seed}: {len(a)} state lines off, {len(b)} on, RAM dumps {passes}")
        if state_differs:
            n = state_differs[0]
            problems.append(f"seed {seed}: the state lines differ at pass {n} (rand_calls off {fact(a[n], 'rand_calls')}, on {fact(b[n], 'rand_calls')}), before the "
                            f"rule's end at {stop}; a first wait ended at {end}")
        if limit > second + 2:
            pieces = len(thrown[0])
            if thrown[0] != thrown[1] or not thrown[0]:
                problems.append(f"seed {seed}: the second spray at {second} threw {thrown[0]} with the option off and {thrown[1]} with it on")
        if seed == 0 and (stop is not None or pieces is None or end is None):
            problems.append(f"seed 0 (no input): the rule ended at {stop}, a first wait ended at {end}: it must run to the last pass")
        if end is None:
            if trace_differs or ram_differs:
                problems.append(f"seed {seed}: no wait ended (ends {ends}), yet on differs from off: trace {trace_differs[:1]}, RAM {ram_differs[:1]}")
            return seed, problems, None, pieces, f"seed {seed}: no wait ended (ends {ends}), on = off to the last pass"
        if trace_differs[:1] != [end]:
            problems.append(f"seed {seed}: a first wait ended at {end}, the traces first differ at {trace_differs[:1]}")
        if not ram_differs or ram_differs[0] not in (end - 1, end):
            problems.append(f"seed {seed}: RAM dumps {passes}; first differing {ram_differs[:1]}, a first wait ended at {end}")
        taken = sum(d["end"] == "taken" for d in drops(off)[0])
        return seed, problems, end, pieces, (f"seed {seed}: first wait's end {end}, state lines and rand() the same to pass {limit - 1}"
                                           f"{'' if stop else ' (the last)'}, second spray {'not compared' if pieces is None else f'{pieces} pieces the same'}, {taken} taken")
    with ThreadPoolExecutor(3) as pool:
        results = list(pool.map(one, seeds))
    problems = [p for _, found, _, _, _ in results for p in found]
    compared = sum(end is not None for _, _, end, _, _ in results)
    sprays = sum(pieces is not None for _, _, _, pieces, _ in results)
    if compared < least or sprays < 2:
        problems.append(f"{compared} of {len(seeds)} seeds had a wait that ended ({least} needed), {sprays} the second spray inside the compared passes (2 needed)")
    verdict(f"twin on / off at {stand}, random input{label}", problems, f"{compared} of {len(seeds)} seeds with a wait's end, {sprays} with the second spray compared; "
            + "; ".join(said for _, _, _, _, said in results))


def case_switchfull(stand, row):
    """The option switched off while drops lie in their added time, then a full pool (the review's finding 2): those drops still give
    way, and no take gets nothing while one of them stays (kept_through_full). The drops sprayed after the switch have the original's
    time and never give way. A run with the option off all along: the same sprays fill the pool and takes get nothing (the pool was full)."""
    switch = stand + 260        # the first spray's original waits have ended by then (they end by stand + 215 in the switch case)
    sprays = [f"{stand + 20}:{spec(row)}:300"] + [f"{switch + 2 + 10 * k}:{spec(row)}:{(-300, 500, -500, 300)[k % 4]}" for k in range(8)]
    extra = "".join(f"pass:{switch + 12 * k} R2+SQUARE,4\n" for k in range(30))
    off = sprayed("switchfull-off", stand, sprays, 720, extra=extra)
    on = sprayed("switchfull-on", stand, sprays, 720, *ON, "--drop-switch", f"{switch}:off", extra=extra)
    (got_off, end_off), (got_on, end_on) = drops(off), drops(on)
    problems = wrong_lives(got_off, 1)
    if end_off["full"] == 0 or end_off["gave"] != 0:
        problems.append(f"off: the pool was full {end_off['full']} times and {end_off['gave']} drops gave way: nothing proven")
    gave = [d for d in got_on if d["end"] == "gave"]
    first = [d for d in got_on if d["from"] < switch]
    if end_on["switches"] != [(switch, False)]:
        problems.append(f"on: switches read {end_on['switches']}")
    if not gave or len(gave) != end_on["gave"]:
        problems.append(f"on: the program counted {end_on['gave']} give-ways after the switch at {switch}, the trace shows {len(gave)} (pool full {end_on['full']} times; "
                        f"{sum(d['wait'] > WAIT for d in first)} of the first spray's {len(first)} drops lay past 150)")
    problems += [f"on: the drop of slot {d['slot']} from {d['from']} gave way after lying {d['wait']} passes: it is not one in its added time"
                 for d in gave if d["from"] >= switch or d["wait"] < WAIT + BLINK[0] or d["gone"] <= switch]
    kept, lost = kept_through_full(on / "trace")
    problems += [f"on: {text}" for text in kept]
    # the drops of after the switch: the original's time (those of before it: the added wait as begun, the blink not doubled)
    problems += wrong_lives([d for d in got_on if d["from"] >= switch], 1) + wrong_lives(first, 2, 1)
    verdict("switched off, then a full pool", problems, f"off all along: pool full {end_off['full']} times, 0 gave way; on, off at {switch}: pool full {end_on['full']} times, "
            f"{len(gave)} drops in their added time gave way (after lying {sorted({d['wait'] for d in gave})[:4]}... passes), takes that got nothing in {lost} passes, "
            f"none with such a drop kept; {sum(d['from'] >= switch for d in got_on)} drops of after the switch, none gave way")


def window_passes(lines, test):
    return [n for n in sorted(lines) if test(fact(lines[n], "msg"), fact(lines[n], "ask"))]


def judge_window(name, runs, opened, least_open):
    """A window (`opened(msg, ask)` of a pass's state line) held open while drops are in the pool; runs: mode -> (folder, the pass of the
    spray, the factor). Each mode: the window was open `least_open` passes or more in a row; drops of the spray were in the pool when it
    opened and stayed through it; what they did meanwhile is measured (passes counted, passes standing still) and must be what a text
    that stops play does: the same with the option on as off, and every counted wait and blink the full time. Returns (problems, words) per mode."""
    found = {}
    for mode, (folder, at, factor) in runs.items():
        got, lines = drops(folder)[0], states(folder)
        open_passes = window_passes(lines, opened)
        run = [n for k, n in enumerate(open_passes) if n == open_passes[0] + k]     # the first unbroken row of passes
        mine = [d for d in got if at <= d["from"] < at + 5]
        through = [d for d in mine if run and d["from"] < run[0] and d.get("gone", 10 ** 9) > run[-1]]
        lying = [d for d in through if d["rest"] is not None and d["rest"] < run[0]]
        problems = wrong_lives(mine, factor)
        if len(run) < least_open:
            problems.append(f"the window was open in {len(run)} passes in a row from {run[:1]} ({least_open} needed): nothing proven")
        elif not through or not any(d["end"] == "timeout" for d in through):
            problems.append(f"no drop was in the pool from the window's opening at {run[0]} to its end at {run[-1]} and then ran out its time: {len(mine)} sprayed at {at}, "
                            f"ends {sorted({d['end'] for d in mine})}, came to rest at {sorted({d['rest'] for d in mine if d['rest'] is not None})[:3]}")
        still = sorted({d["still"] for d in lying})
        found[mode] = (problems, len(lying), still, f"open in passes {run[:1]} to {run[-1:]} ({len(run)}; msg {sorted({fact(lines[n], 'msg') for n in run})}, ask "
                       f"{sorted({fact(lines[n], 'ask') for n in run})}, sel {sorted({fact(lines[n], 'sel') for n in run})}); {len(through)} drops of the spray at {at} were in the pool "
                       f"through it, {len(lying)} of them lying when it opened: these stood still {still} passes; {sum(d['end'] == 'timeout' for d in through)} then ran "
                       f"out their time: lay {WAIT * factor}, blinked {factor} x their countdown")
    if len(found) == 2 and not any(found[mode][0] for mode in found) and found["off"][1:3] != found["on"][1:3]:
        found["on"][0].append(f"the window held {found['off'][1]} lying drops {found['off'][2]} passes with the option off, {found['on'][1]} drops {found['on'][2]} with it on")
    for mode, (problems, _count, _still, said) in found.items():
        verdict(f"{name}, {mode}", problems, said)
    return found


def case_choice(row, hold=220):
    """A choice: the tutorial's question of the recorded route (Yes / No, the state line's ask) held open `hold` passes while sprayed
    drops are in the pool. The route's walk into the tutorial is played 60 passes late, so that the drops of a spray at pass 745 lie
    before the first text opens; if no drop lies when the question opens that way, the spray comes 100 passes before the question."""
    late = 60
    probe = states(play("choice-probe", 1500 + late, presses=prefix(742) + shifted(742, 1327, late)))
    asked = window_passes(probe, lambda msg, ask: ask != 0)
    if not asked:
        verdict("a choice while drops lie", [f"the route played {late} passes late opens no question by pass {1500 + late}"], "")
        return
    answer = "" if "the question answered at once" in PLANT else None
    for at in (745, asked[0] - 100):
        runs = {}
        for mode, factor in (("off", 1), ("on", 2)):
            wait = 0 if answer == "" else hold
            presses = prefix(742) + shifted(742, 1327, late) + f"pass:{asked[0] + wait} RIGHT,4\npass:{asked[0] + wait + 12} CROSS,4\n"
            folder = play(f"choice-{mode}", asked[0] + hold + 1300, "--drop-spray", f"{at}:{spec(row)}:300",
                          *(("--drop-switch", f"{at - 10}:on") if mode == "on" else ()), presses=presses)
            runs[mode] = (folder, at, factor)
        lines = states(runs["off"][0])
        opened = window_passes(lines, lambda msg, ask: ask != 0)
        lying = [d for d in drops(runs["off"][0])[0] if at <= d["from"] < at + 5 and d["rest"] is not None and opened and d["rest"] < opened[0] < d.get("gone", 10 ** 9)]
        if lying or at != 745 or answer == "":
            break
        print(f"a choice: the spray at {at} leaves no drop lying when the question opens at {opened[:1]}: the next try", flush=True)
    judge_window("a choice (the tutorial's question) while drops lie", runs, lambda msg, ask: ask != 0, 150)


LIST_ROUTE = Path("config/pc_play_stage12door.press")    # the recorded route with a text over a list (`windows`: two windows and a question of five rows)
LIST_BY = 60000                                         # the passes of it that are searched for the list (`windows` found it before pass 58500)


def is_list(msg, ask):
    """Two text windows at once (the state line's msg has a bit a window) and a question in one of them: a text over a list."""
    return ask != 0 and bin(msg).count("1") >= 2


def case_list(row, hold=220):
    """A text over a list: the first one of LIST_ROUTE (found in a run of the route as recorded, not written here), held open `hold` passes
    while sprayed drops are in the pool. The spray comes before the talk that leads to the list begins, beside the player on his way
    there; the sides and passes are tried in turn until a drop lies when the list opens. The route's presses of the list and of the
    talk after it are played `hold` passes late; when the talk is over no button is pressed, so that the drops run out their time."""
    text = LIST_ROUTE.read_text()
    probe = states(play("list-probe", LIST_BY, presses=text))
    listed = window_passes(probe, is_list)
    if not listed:
        verdict("a list while drops lie", [f"{LIST_ROUTE} as recorded shows no text over a list in its first {LIST_BY} passes"], "")
        return
    opens = listed[0]
    talk = [n for n in sorted(probe) if fact(probe[n], "msg") != 0]
    begins = opens
    while any(begins - 40 <= n < begins for n in talk):       # the talk the list belongs to: no 40 passes without a window
        begins = min(n for n in talk if begins - 40 <= n < begins)
    ends = opens
    while any(ends < n <= ends + 40 for n in talk):
        ends = max(n for n in talk if ends < n <= ends + 40)
    place = tuple(fact(probe[opens], name) for name in ("stage", "area", "gmode", "x", "z"))
    answer = "the list answered at once" in PLANT
    wait = 0 if answer else hold
    presses = "".join(line if not line.startswith("pass:") or press_pass(line) < opens else f"pass:{press_pass(line) + wait} {line.split(None, 1)[1]}"
                      for line in text.splitlines(True) if not line.startswith("pass:") or press_pass(line) <= ends)
    frames, runs, tried = ends + hold + 520, {}, []
    for at, dx in ((begins - 100, 300), (begins - 100, -300), (begins - 200, 300), (begins - 200, -300), (begins - 60, 150)):
        folder = play("list-off", frames, "--drop-spray", f"{at}:{spec(row)}:{dx}", presses=presses)
        got, lines = drops(folder)[0], states(folder)
        opened = window_passes(lines, is_list)
        mine = [d for d in got if at <= d["from"] < at + 5]
        lying = [d for d in mine if d["rest"] is not None and opened and d["rest"] < opened[0] < d.get("gone", 10 ** 9)]
        tried.append(f"spray at {at} side {dx}: {len(mine)} drops, {len(lying)} lying at the list's opening {opened[:1]}, ends {sorted({d['end'] for d in mine})}")
        if lying and any(d["end"] == "timeout" for d in lying) or answer or (at, dx) == (begins - 60, 150):
            shutil.rmtree(SCRATCH / "list-kept", ignore_errors=True)
            folder = folder.rename(SCRATCH / "list-kept")
            runs["off"] = (folder, at, 1)
            runs["on"] = (play("list-on", frames, "--drop-spray", f"{at}:{spec(row)}:{dx}", "--drop-switch", f"{at - 10}:on", presses=presses), at, 2)
            break
    print(f"a list: {LIST_ROUTE}: the talk of passes {begins} to {ends}, the list opens at {opens} (stage, area, mode, x, z {place}); {'; '.join(tried)}", flush=True)
    judge_window("a list (a text over a list of the recorded route) while drops lie", runs, is_list, 150)


def kept_through_full(path):
    """The passes of a trace in which a take found the pool full and got nothing although a drop in its second wait of 150 past the
    original's shortest time (30 passes into that wait, or blinking after it) lay there before the pass and after it: such a drop had to
    give way. Returns (the problems, the number of passes in which a take got nothing)."""
    problems, before, second, fails_before, last, lost = [], {}, set(), 0, None, 0
    for line in Path(path).read_text().splitlines():
        m = drop_trace.LINE.match(line)
        if not m:
            continue
        number, fails = int(m.group(1)), int(m.group(4)) - int(m.group(5))
        now = {int(i.split(":")[0]): tuple(map(int, i.split(":")[1:])) for i in m.group(10).split()}
        if last is None or number != last + 1:
            before, second = {}, set()      # passes without a line: no drop lay in the pool, so none was kept through them
        same = {slot for slot, (kind, size, state, timer, shown) in now.items()
                if slot in before and before[slot][:2] == (kind, size) and not (state < 2 <= before[slot][2])}
        second &= same      # the drops that were in their second wait before this pass (one whose first wait ends in it is not past its time)
        if fails > fails_before:
            lost += 1
            kept = sorted(slot for slot in second if now[slot][2] in (2, 3) and (before[slot][2] == 3 or before[slot][3] <= WAIT - BLINK[0]))
            if kept:
                problems.append(f"{path}: pass {number - 1}: {fails - fails_before} takes got nothing while the drops of slots {kept} were past their original time")
        second |= {slot for slot in same if now[slot][2] == 2 and before[slot][2] == 2 and now[slot][3] > before[slot][3]}
        before, fails_before, last = now, fails, number
    return problems, lost


def case_pool(stand, row, gap=16, count=30, order=(300, -300, 500, -500), label=""):
    """The pool filled by sprays of up to 32 drops every `gap` passes. Off: the pool is full and takes get nothing (the original). On: drops
    give way, only ones past their original time, and no take gets nothing while such a drop stays (kept_through_full)."""
    sprays = [f"{stand + 20 + gap * k}:{spec(row)}:{order[k % len(order)]}" for k in range(count)]
    extra = "".join(f"pass:{stand + 30 + 12 * k} R2+SQUARE,4\n" for k in range(80))
    after = 20 + gap * count + 460
    off = sprayed("pool-off", stand, sprays, after, extra=extra)
    on = sprayed("pool-on", stand, sprays, after, *ON, extra=extra)
    (got_off, end_off), (got_on, end_on) = drops(off), drops(on)
    problems = wrong_lives(got_off, 1) + wrong_lives(got_on, 2)
    if end_off["full"] == 0 or end_off["high"] != drop_trace.SLOTS:
        problems.append(f"off: the pool was never full (high {end_off['high']}, full {end_off['full']}): nothing proven")
    if end_off["gave"] != 0 or any(d["end"] == "gave" for d in got_off):
        problems.append(f"off: {end_off['gave']} drops gave way")
    gave = [d for d in got_on if d["end"] == "gave"]
    if end_on["gave"] == 0 or len(gave) != end_on["gave"]:
        problems.append(f"on: the program counted {end_on['gave']} give-ways, the trace shows {len(gave)} drops that gave way")
    problems += [f"on: the drop of slot {d['slot']} from {d['from']} gave way after lying {d['wait']} passes, before its original time was over"
                 for d in gave if d["wait"] < WAIT + BLINK[0]]
    kept, lost = kept_through_full(on / "trace")
    problems += [f"on: {text}" for text in kept]
    if not any(d["end"] == "timeout" for d in got_on):
        problems.append("on: no drop ran out its time")
    verdict(f"full pool at {stand}{label}", problems, f"off: high {end_off['high']}, takes that got nothing {end_off['full']}, {len(got_off)} drops; on: high {end_on['high']}, "
            f"pool full {end_on['full']} times, {end_on['gave']} drops gave way (after lying {sorted({d['wait'] for d in gave})[:3]}... passes), takes that got nothing "
            f"{end_on['full'] - end_on['gave']} in {lost} passes, none with a drop past its original time kept; {len(got_on)} drops, ends on "
            f"{ {end: sum(d['end'] == end for d in got_on) for end in sorted({d['end'] for d in got_on})} }")


def case_start(stand, row):
    """START open while drops lie: time stands still for them, and their counted passes stay 150 + countdown (300 + twice with the option on)."""
    for mode, factor in (("off", 1), ("on", 2)):
        extra = "" if "START not pressed" in PLANT else f"pass:{stand + 150} START,2\npass:{stand + 290} START,2\n"
        folder = sprayed(f"start-{mode}", stand, [f"{stand + 20}:{spec(row)}:300"], 560 + 220 * (factor - 1), *(ON if mode == "on" else ()), extra=extra)
        got = drops(folder)[0]
        timed = [d for d in got if d["end"] == "timeout"]
        problems = wrong_lives(got, factor)
        if not timed or min(d["still"] for d in timed) < 100:
            problems.append(f"{len(timed)} drops ran out their time, standing still {sorted({d['still'] for d in timed})} passes: START did not hold them (ends "
                            f"{sorted({d['end'] for d in got})}; state line at {stand + 220}: {states(folder).get(stand + 220, '')[:160]})")
        verdict(f"START open while drops lie, {mode}", problems, f"{len(timed)} drops stood still {sorted({d['still'] for d in timed})} passes and then "
                f"lay {WAIT * factor} and blinked {factor} x their countdown; modes seen {sorted(set(re.findall(r'mode ([0-9.]+)', (folder / 'trace').read_text())))}")


def case_save(row, stand=3451):
    """The START menu's Save (Save anywhere on; the presses of tests/test_start_menu_save.py, a blank card in memory) while drops lie: the
    drops stand still through the menu and the save screen (main state 6) and then live their time. The option comes on at the standing
    pass, so the run to it is the recorded one."""
    for mode, factor in (("off", 1), ("on", 2)):
        keys = [(150, "START")] + [(400 + 100 * k, "DOWN") for k in range(5)] + [(900, "CROSS")] + [(1700 + 400 * k, "CROSS") for k in range(4)]
        keys += [(3300, "DOWN"), (3700, "DOWN"), (4100, "CROSS"), (4700, "START")]
        if "the START menu not opened" in PLANT:
            keys = []
        extra = "".join(f"pass:{stand + at} {key},2\n" for at, key in keys)
        folder = sprayed(f"save-{mode}", stand, [f"{stand + 20}:{spec(row)}:300"], 4700 + 480 + 220 * (factor - 1), "--option", "game.save_anywhere=on", "--trace-state",
                         "--card1-scratch", *(("--drop-switch", f"{stand}:on") if mode == "on" else ()), extra=extra, card=False)
        got = drops(folder)[0]
        lying = [d for d in got if d["rest"] is not None and d["rest"] < stand + 150 and d.get("gone", 10 ** 9) > stand + 160]
        state_of = {int(m.group(1)): int(m.group(6)) for m in map(drop_trace.LINE.match, (folder / "trace").read_text().splitlines()) if m}
        held = sum(1 for n, main in state_of.items() if n > stand + 150 and main != 3)      # passes with the menu or the save screen up
        gone_inside = [d for d in lying if "gone" in d and state_of.get(d["gone"] - 1, 3) != 3]
        modes = sorted(set(re.findall(r"mode ([0-9.]+)", (folder / "trace").read_text())))
        out = (folder / "out.txt").read_text()
        problems = wrong_lives(got, 1, on_from=stand if mode == "on" else None)
        if len([d for d in lying if d["end"] == "timeout" and d["wait"] == WAIT * factor]) < 3:
            problems.append(f"fewer than 3 of the {len(lying)} drops that lay when START opened lay {WAIT * factor} passes")
        if not lying or gone_inside or held < 3000 or min(d["still"] for d in lying) < held - 5 or not any(d["end"] == "timeout" for d in lying):
            problems.append(f"{len(lying)} drops lay when START opened, {len(gone_inside)} went while the menu was open ({held} passes), still "
                            f"{sorted({d['still'] for d in lying})[:4]}, ends {sorted({d['end'] for d in lying})}")
        if "START choice=5" not in out or not any(m.startswith("6.") for m in modes):
            problems.append(f"the menu's Save was not chosen or the save screen (main state 6) not seen with drops in the pool: modes {modes}")
        said = [line[:110] for line in out.splitlines() if "pc_game: START" in line and "cursor" not in line and "world" not in line]
        verdict(f"the save screen while drops lie, {mode}", problems, f"{len(lying)} drops stood still {sorted({d['still'] for d in lying})} passes of the {held} with the menu or the save screen up; ends "
                f"{ {end: sum(d['end'] == end for d in lying) for end in sorted({d['end'] for d in lying})} }; modes seen {modes}; the program said: {said[:8]}")


def case_area(row):
    """The recorded route goes through the first ruin's door (area 1 to 2) while sprayed drops lie: the area change empties the pool
    with the option on as with it off, and drops sprayed in the new area live their full time. The option comes on just before the
    spray, so the walk to the door is the recorded one."""
    presses = prefix(3900) if "the door not reached" in PLANT else None
    tries, last = [(3900, 300), (3900, -200), (3900, 0), (3960, 0), (3840, 0), (3780, 0), (4000, 0)], None     # beside the walk first: drops in its way are taken
    for at, dx in tries:
        said, last = {}, (at, dx)
        for mode, factor in (("off", 1), ("on", 2)):
            folder = play(f"area-{mode}", 4420 + 420 + 220 * (factor - 1), "--drop-spray", f"{at}:{spec(row)}:{dx}", "--drop-spray", f"4420:{spec(row)}:300",
                          *(("--drop-switch", f"{at - 10}:on") if mode == "on" else ()), presses=presses)
            got, lines = drops(folder)[0], states(folder)
            changed = [n for n in sorted(lines) if n > at and fact(lines[n], "area") == 2]
            old, new = [d for d in got if at <= d["from"] < at + 5], [d for d in got if d["from"] >= 4420]
            cut = [d for d in old if d["end"] == "cut" and d["rest"] is not None]
            problems = wrong_lives(new, factor)
            if not changed or changed[0] > 4400:
                problems.append(f"the area did not change by pass 4400 (area {fact(lines[max(lines)], 'area')} at the end)")
            elif not cut or any(abs(d["gone"] - changed[0]) > 60 or d["gone"] >= d["rest"] + WAIT + 30 for d in cut) or any(d["end"] == "open" for d in old):
                problems.append(f"{len(cut)} lying drops went with the area (passes {sorted({d['gone'] for d in cut})}, area 2 from pass {changed[0]}); ends {sorted({d['end'] for d in old})}")
            if not any(d["end"] == "timeout" for d in new):
                problems.append(f"no drop of the new area ran out its time: {len(new)} drops, ends {sorted({d['end'] for d in new})}")
            said[mode] = (problems, f"sprayed at {at}, {dx} beside the player: {len(cut)} lying drops of {len(old)} went with the area in passes {sorted({d['gone'] for d in cut})} (area 2 from pass "
                          f"{changed[:1]}); {sum(d['end'] == 'timeout' for d in new)} drops of the new area lay {WAIT * factor} and blinked {factor} x their countdown")
            if mode == "off" and problems:
                print(f"area change: the try at pass {at}, {dx} beside the player does not serve: {problems[0][:200]} [{said[mode][1][:200]}; came to rest: "
                      f"{sum(d['rest'] is not None for d in old)} of {len(old)}, ends {sorted({d['end'] for d in old})}]", flush=True)
                break
        if "on" in said or (at, dx) == tries[-1]:
            break       # the first try at which the unchanged game walks through the door with drops lying judges both
    for mode, (problems, text) in said.items():
        verdict(f"an area change while drops lie, {mode}", problems, text)
    if "on" not in said:
        verdict("an area change while drops lie, on", ["not run: the off run did not pass the door"], "")


def case_text(row):
    """A text box of the recorded route while sprayed drops lie (the route's first text after pass 1800). What the drops do while it is open
    is measured (passes counted down, passes standing still); their counted passes must be the full time. The option comes on before the spray."""
    lines = states(play("text-probe", 4400))
    shown = [n for n in sorted(lines) if n > 1800 and fact(lines[n], "msg") != 0]
    if not shown:
        verdict("a text box while drops lie", ["the route shows no text after pass 1800"], "")
        return
    first = shown[0]
    at = first - 520 if "the spray long before the text" in PLANT else first - 70
    for mode, factor in (("off", 1), ("on", 2)):
        folder = play(f"text-{mode}", 4400, "--drop-spray", f"{at}:{spec(row)}:300", *(("--drop-switch", f"{at - 10}:on") if mode == "on" else ()))
        got, now = drops(folder)[0], states(folder)
        open_passes = [n for n in sorted(now) if at < n < at + 700 and fact(now[n], "msg") != 0]
        mine = [d for d in got if at <= d["from"] < at + 5]
        through = [d for d in mine if d["rest"] is not None and open_passes and d["rest"] < open_passes[0] < d.get("gone", 10 ** 9)]
        text_passes = set(open_passes)
        scene = sorted({int(m.group(8)) for m in map(drop_trace.LINE.match, (folder / "trace").read_text().splitlines()) if m and int(m.group(1)) in text_passes})
        problems = wrong_lives(mine, factor)
        if not through or not any(d["end"] == "timeout" for d in through):
            problems.append(f"no drop lay when the text opened and then ran out its time: {len(mine)} sprayed at {at}, text open in {len(open_passes)} passes from {open_passes[:1]}, "
                            f"ends {sorted({d['end'] for d in mine})}")
        verdict(f"a text box while drops lie, {mode}", problems, f"text open in {len(open_passes)} passes from {open_passes[:1]} (scene byte {scene}); {len(through)} drops lay when "
                f"it opened: they stood still {sorted({d['still'] for d in through})} passes, with a scene counted {sorted({d['scene_run'] for d in through})} and stood "
                f"{sorted({d['scene_still'] for d in through})}; {sum(d['end'] == 'timeout' for d in through)} ran out their time: lay {WAIT * factor}, blinked {factor} x their countdown")


def case_switch(stand, row):
    """The option changed while drops lie (as a player does in the Options screen): it counts for each step a drop has not yet reached."""
    spray = [f"{stand + 20}:{spec(row)}:300"]
    cases = (("on during the first wait", (), ("--drop-switch", f"{stand + 100}:on"), 2, 2),
             ("off during the first wait", ON, ("--drop-switch", f"{stand + 100}:off"), 1, 1),
             ("off during the second wait", ON, ("--drop-switch", f"{stand + 300}:off"), 2, 1),
             ("on while the first waits end", (), ("--drop-switch", f"{stand + 212}:on"), None, None))
    for name, start, switch, factor, blink_factor in cases:
        if name == "on during the first wait" and "the switch left out" in PLANT:
            switch = ()
        folder = sprayed("switch", stand, spray, 660, *start, *switch)
        got, closing = drops(folder)
        timed = [d for d in got if d["end"] == "timeout"]
        # the last case: a drop whose original wait ended before the switch keeps the original's time, wait and blink; the others get the long one
        problems = wrong_lives(got, factor, blink_factor) if factor else wrong_lives(got, 1, on_from=stand + 212)
        if len(timed) < 3 or len(closing["switches"]) != len(switch) // 2:
            problems.append(f"{len(timed)} drops ran out their time, switches read {closing['switches']}")
        verdict(f"switched {name}", problems, f"{len(timed)} drops ran out their time: lay {sorted({d['wait'] for d in timed})}, blinked "
                f"{sorted({d['blink'] // d['first_blink'] for d in timed if d['first_blink']})} x their countdown; switches {closing['switches']}; "
                f"original waits ended at passes {sorted({d['wait150'] for d in timed})}")


def case_again(stand, row):
    """A slot used again: a second spray after every drop of the first has gone. The drops of both sprays live the long time, and at least
    three slots held a drop that ran out its time twice (what a slot remembers of its drop is set back when the next one comes to rest)."""
    folder = sprayed("again", stand, [f"{stand + 20}:{spec(row)}:300", f"{stand + 480}:{spec(row)}:300"], 480 + 460, *ON)
    got = drops(folder)[0]
    timed = [d for d in got if d["end"] == "timeout"]
    twice = sorted(slot for slot in {d["slot"] for d in timed} if sum(d["slot"] == slot for d in timed) >= 2)
    problems = wrong_lives(got, 2)
    if len(twice) < 3:
        problems.append(f"only the slots {twice} held two drops that ran out their time ({len(timed)} such drops, first passes {sorted({d['from'] for d in got})})")
    verdict("a slot used again", problems, f"{len(timed)} drops ran out their time, lay {sorted({d['wait'] for d in timed})} and blinked "
            f"{sorted({d['blink'] // d['first_blink'] for d in timed if d['first_blink']})} x their countdown; the slots {twice} held two of them")


def case_player(stand, row):
    """Who started the program: a player's start (--play; --headless keeps it without a window) with no option given and a fresh settings
    folder has the long time, the same start with the option switched off has the original's. (A developer run with no option given is
    every `off` run of the other cases.)"""
    import original     # tools/pc: since 2.0-test4 a player's start also has scheme 2.0, Fix flicker and every other Game option on; the route's presses are 1.0's
    others = [arg for key, value in original.ROWS.items() if key != "game.long_drops" for arg in ("--option", f"{key}={value}")]
    home = (SCRATCH / "player-home").resolve()     # the player paths must be absolute (src/pc/game/user_paths.c)
    for name, args, factor in (("no option given", (), 2), ("the option switched off", ("--option", "game.long_drops=off"), 1)):
        shutil.rmtree(home, ignore_errors=True)
        env = {**os.environ, "HOME": str(home / "home"), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"),
               "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}
        folder = sprayed("player", stand, [f"{stand + 20}:{spec(row)}:300"], 660, "--play", "--headless", *others, *args, env=env, check=False)
        if not (folder / "trace").is_file() or "end passes" not in (folder / "trace").read_text():
            verdict(f"a player's start, {name}", [f"the run left no whole trace: {(folder / 'out.txt').read_text()[-500:]!r}"], "")
            continue
        got = drops(folder)[0]
        timed = [d for d in got if d["end"] == "timeout"]
        problems = wrong_lives(got, factor)
        if len(timed) < 3:
            problems.append(f"{len(timed)} drops ran out their time (ends {sorted({d['end'] for d in got})}; state line at {stand + 20}: {states(folder).get(stand + 20, '')[:160]})")
        verdict(f"a player's start, {name}", problems, f"{len(timed)} drops ran out their time: lay {sorted({d['wait'] for d in timed})}, blinked "
                f"{sorted({d['blink'] // d['first_blink'] for d in timed if d['first_blink']})} x their countdown")


def survey():
    """`survey DIR off|on|scene`: the traces of a release check run with PC_DROP_TRACE_DIR=DIR (every recorded route): where the pool was
    fullest, where the most drops lay at once, how the drops ended, what they did while a scene ran, every timeout drop's passes (off: the
    original's; on: twice; scene: PC_DROP_SWITCH_SCENE=1, twice for a drop whose original wait ended at or after the trace's switch) and, in
    every trace, that no take got nothing while a drop past its original time stayed. A trace that cannot be read fails the survey.
    scene: a drop "with the long time that lay while a scene ran" is one whose original wait ended at or after the switch, with passes under
    a scene, that then ran out the doubled time or was still lying past the original's 150 when something else ended it (the recorded scenes
    with drops are short and end with the pool emptied); one that began to blink after 150 passes is refused, however it ended."""
    folder, mode = Path(sys.argv[2]), sys.argv[3]
    if mode not in ("off", "on", "scene"):
        raise SystemExit("long_drops_game: survey DIR off|on|scene")
    rows, ends, problems, timed, lost, switched, proven, waits = [], {}, [], 0, 0, 0, [0, 0, 0, 0], []
    scenes = []
    for path in sorted(folder.glob("*.droptrace")):
        try:
            got, closing = drop_trace.read(str(path))
        except drop_trace.Broken as err:
            problems.append(str(err))
            continue
        name = path.name.rsplit(".", 2)[0]
        most = max((int(m.group(9)) for m in map(drop_trace.LINE.match, path.read_text().splitlines()) if m), default=0)
        rows.append((closing["high"], most, closing["full"], closing["gave"], len(got), closing["at"], name))
        for d in got:
            ends[d["end"]] = ends.get(d["end"], 0) + 1
        timed += sum(d["end"] == "timeout" for d in got)
        on_from = None
        if mode == "scene":
            if len(closing["switches"]) > 1 or any(not on for _, on in closing["switches"]):
                problems.append(f"{path.name}: switches {closing['switches']}")
            on_from = closing["switches"][0][0] if closing["switches"] else 10 ** 9
            switched += bool(closing["switches"])
            after = [d for d in got if d["wait150"] is not None and d["wait150"] >= on_from]
            problems += [f"{path.name}: slot {d['slot']} from {d['from']}: began to blink after {d['wait']} passes although its original wait ended at pass "
                         f"{d['wait150']}, after the switch at {on_from} (end {d['end']})" for d in after if d["end"] != "timeout" and d["wait"] <= WAIT and d["blink"]]
            long = [d for d in after if (d["scene_run"] or d["scene_still"]) and (d["end"] == "timeout" or d["wait"] > WAIT)]
            proven[0] += len(long)
            proven[1] += sum(d["scene_run"] for d in long)
            proven[2] += sum(d["scene_still"] for d in long)
            proven[3] += sum(d["end"] == "timeout" for d in long)
            waits += [d["wait"] for d in long if d["end"] != "timeout"]
        elif closing["switches"]:
            problems.append(f"{path.name}: switches {closing['switches']} in a survey without them")
        problems += [f"{path.name}: {text}" for text in wrong_lives(got, {"off": 1, "on": 2, "scene": 1}[mode], on_from=on_from)]
        kept, passes = kept_through_full(path)
        problems += kept
        lost += passes
        run, still = sum(d["scene_run"] for d in got), sum(d["scene_still"] for d in got)
        if run or still:
            scenes.append((run + still, run, still, sum(1 for d in got if d["scene_run"] or d["scene_still"]), name))
    if not rows:
        problems.append(f"no trace in {folder}")
    if mode == "scene" and (switched == 0 or proven[0] == 0):
        problems.append(f"{switched} traces with a switch, {proven[0]} drops with the long time that lay while a scene ran: nothing proven")
    print(f"survey {mode}: {len(rows)} traces, {sum(1 for r in rows if r[4])} with drops, {sum(r[4] for r in rows)} drops, ends {dict(sorted(ends.items()))}; "
          f"{timed} ran out their time; with a scene running {sum(s[1] for s in scenes)} passes counted down and {sum(s[2] for s in scenes)} stood still, in {len(scenes)} traces; "
          f"pool full in {sum(1 for r in rows if r[2])} traces ({sum(r[2] for r in rows)} takes), {sum(r[3] for r in rows)} drops gave way, "
          f"takes that got nothing in {lost} passes")
    if mode == "scene":
        print(f"survey scene: {switched} traces switched the option on at a scene; {proven[0]} drops with the long time lay while a scene ran: "
              f"{proven[1]} of their passes counted down, {proven[2]} stood still; {proven[3]} of them ran out the doubled time, {len(waits)} were ended "
              f"by something else after lying {sorted(set(waits))} passes (past the original's {WAIT})")
    for title, key in (("pool's highest use", 0), ("most drops at once", 1)):
        for row in sorted(rows, key=lambda r: r[key], reverse=True)[:8]:
            print(f"survey {mode}: {title}: {row[key]} in {row[6]} (pool high {row[0]} at pass {row[5]}, most drops {row[1]}, full {row[2]}, gave {row[3]}, {row[4]} drops)")
    for total, run, still, count, name in sorted(scenes, reverse=True)[:6]:
        print(f"survey {mode}: scene: {name}: {count} drops, {run} passes counted down, {still} stood still")
    verdict(f"survey {mode} of {folder}: every timeout drop's passes, and no take that got nothing while a drop past its original time stayed", problems,
            f"{timed} drops, {len(rows)} traces")
    return 1 if failures else 0


# Planted faults: the feature's text changed (a rebuilt program), or a case's own input broken; the named cases must then fail.
FEATURE, TABLE_FILE = Path("src/pc/features/long_drops.c"), Path("src/pc/features/options/option_table.c")
OLD_WAIT_HOOK = """    if (!in_pool(rec) || rec[TIMER] != 1 || rec[STATE] != WAITING || phase[slot_of(rec)] != SECOND) return;
    rec[STATE] = BLINKING;
    rec[TIMER] = (u8)(drawn[slot_of(rec)] + 1); /* the step that follows leaves the number drawn */
"""
MUTANTS = [
    ("a player's start leaves the option off", "        TOGGLE, .fallback = PC_OPTION_FOLLOWS, .player = 1, .built = 1},",
     "        TOGGLE, .fallback = PC_OPTION_FOLLOWS, .player = 0, .built = 1},", ["a player's start, no option given"], TABLE_FILE),
    ("blink not doubled", "    if (drops_on() && rec[TIMER] <= BLINK_MOST) rec[TIMER] *= 2;", "    ;",
     ["kinds", "on and off on the recorded route", "START open", "save screen", "area change", "text box", "switched"]),
    ("the option leaking into a developer run", "    return pc_option(PC_OPT_LONG_DROPS);", "    return 1;", ["off = BASE", "kinds"]),
    ("the byte overflowing (the start value doubled)", "    rec[STATE] = WAITING;\n    rec[TIMER] = REST;", "    rec[STATE] = WAITING;\n    rec[TIMER] = (u8)(2 * REST);", ["kinds"]),
    # the code the review sent back (a61d75be67), its two faults: the wait prolonged before the game's rand(), which is then asked 150 passes
    # late; and giving way asked the option
    ("the rand() asked 150 passes late (the reviewed code)", OLD_WAIT_HOOK,
     "    if (!in_pool(rec) || rec[TIMER] != 1 || phase[slot_of(rec)] != FIRST || !drops_on()) return;\n    phase[slot_of(rec)] = SECOND;\n    rec[TIMER] = REST + 1;\n", ["twin"]),
    ("a drop in its added time keeps its slot once the option is off (the reviewed code)", "    trace.full++;\n", "    trace.full++;\n    if (!drops_on()) return NULL;\n",
     ["switched off, then a full pool"]),
    ("no drop gives way", "    if (best < 0) return NULL;", "    return NULL;", ["full pool"]),
    ("a drop gives way before its original time is over", "rec[STATE] == WAITING && phase[slot] == SECOND && rec[TIMER] <= REST - BLINK_LEAST", "rec[STATE] == WAITING", ["full pool"]),
    ("a slot's phase kept from the drop before", "    if (in_pool(rec)) phase[slot_of(rec)] = FIRST;", "    (void)rec;", ["a slot used again"]),
    ("the first wait already differs", "    if (in_pool(rec)) phase[slot_of(rec)] = FIRST;",
     "    if (in_pool(rec)) phase[slot_of(rec)] = FIRST;\n    if (drops_on()) rec[TIMER]--;", ["twin", "kinds"]),
]
INPUTS = [("START not pressed", ["START open"]), ("the START menu not opened", ["save screen"]), ("the door not reached", ["area change"]),
          ("the spray long before the text", ["text box"]), ("the switch left out", ["switched on during the first wait"]),
          ("the question answered at once", ["a choice"]), ("the list answered at once", ["a list"])]


def run_cases(tokens, stand):
    table = {"kinds": lambda: case_kinds(stand), "off = BASE": case_base, "on and off on the recorded route": case_base,
             "twin": lambda: case_twin(stand, ROW[0]), "full pool": lambda: case_pool(stand, ROW[0]), "START open": lambda: case_start(stand, ROW[0]),
             "switched off, then a full pool": lambda: case_switchfull(stand, ROW[0]), "a choice": lambda: case_choice(ROW[0]), "a list": lambda: case_list(ROW[0]),
             "save screen": lambda: case_save(ROW[0]), "area change": lambda: case_area(ROW[0]), "text box": lambda: case_text(ROW[0]),
             "switched": lambda: case_switch(stand, ROW[0]), "a slot used again": lambda: case_again(stand, ROW[0]),
             "a player's start": lambda: case_player(stand, ROW[0])}
    done = []
    for token in tokens:
        key = max((k for k in table if token.startswith(k)), key=len)
        if table[key] not in done:
            done.append(table[key])
            table[key]()


def plant(stand, rows):
    """Each planted fault must turn its named cases red. Returns the faults that stayed green."""
    green, saved_failures = [], list(failures)
    sources = {path: path.read_text() for path in (FEATURE, TABLE_FILE)}

    def judge(name, tokens):
        failures.clear()
        run_cases(tokens, stand)
        ROW[:] = rows
        for token in tokens:
            red = [f for f in failures if token in f]
            print(f"planted fault: {name}: case {token!r}: {'RED (' + red[0] + ')' if red else 'STAYED GREEN'}", flush=True)
            if not red:
                green.append(f"{name} / {token}")
    try:
        for name, old, new, tokens, *where in MUTANTS:
            path = where[0] if where else FEATURE
            if sources[path].count(old) != 1:
                raise SystemExit(f"long_drops_game: FAIL: {path} no longer has the text the fault {name!r} replaces")
            for other, text in sources.items():
                other.write_text(text.replace(old, new) if other == path else text)
            built = subprocess.run(["ninja", "-f", "build/pc/build.ninja", "build/pc/pc_game"], capture_output=True, text=True)
            if built.returncode != 0:
                raise SystemExit(f"long_drops_game: FAIL: the mutant {name!r} does not build: {built.stdout[-800:]}")
            shutil.copy("build/pc/pc_game", "build/mutant_game")
            globals()["TIP"] = "build/mutant_game"
            judge(name, tokens)
        globals()["TIP"] = "build/tip_game"
        for name, tokens in INPUTS:
            PLANT.add(name)
            judge(name, tokens)
            PLANT.clear()
    finally:
        for other, text in sources.items():
            other.write_text(text)
        globals()["TIP"] = "build/tip_game"
        PLANT.clear()
        failures[:] = saved_failures
    return green


def windows():
    """`windows ROUTE FRAMES [ROUTE FRAMES]...`: where a recorded New Game route shows a question (the state line's ask) or more than one
    text window at once: the passes, the place and what was selected. For finding a route to a choice and to a text over a list."""
    def one(job):
        route, frames = job
        folder = play(f"windows-{Path(route).stem}", int(frames), presses=Path(route).read_text(), check=False)
        lines, runs = states(folder), []
        for n in sorted(lines):
            key = tuple(fact(lines[n], name) for name in ("msg", "ask", "stage", "area", "gmode"))
            if not runs or runs[-1][0] != key or runs[-1][2] != n - 1:
                runs.append([key, n, n, set()])
            runs[-1][2] = n
            runs[-1][3].add(fact(lines[n], "sel"))
        out = [f"windows: {route}: {len(lines)} state lines, {sum(1 for r in runs if r[0][0])} rows of passes with a window, last pass {max(lines, default=0)}"]
        shown = [r for r in runs if r[0][1] != 0 or bin(r[0][0]).count("1") >= 2]
        for (msg, ask, stage, area, gmode), first, last, sels in shown[:80]:
            line = lines[first]
            out.append(f"windows: {route}: passes {first}-{last} ({last - first + 1}): msg {msg} ask {ask} sel {sorted(sels)} stage {stage} area {area} gmode {gmode} "
                       f"x {fact(line, 'x')} z {fact(line, 'z')} hp {fact(line, 'hp')}")
        if len(shown) > 80:
            out.append(f"windows: {route}: {len(shown) - 80} more rows not printed")
        return out
    with ThreadPoolExecutor(3) as pool:
        for out in pool.map(one, zip(sys.argv[2::2], sys.argv[3::2])):
            print("\n".join(out), flush=True)
    return 0


def cases():
    """`cases [STAND] NAME...`: the named cases only, on the tip's program, without the planted faults (a trial before `check`)."""
    stand = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else STAND
    case_kinds(stand)
    run_cases([name for name in sys.argv[2:] if not name.isdigit()], stand)
    print(f"long_drops_game: cases: {'FAIL: ' + ', '.join(failures) if failures else 'PASS'}", flush=True)
    return 1 if failures else 0


def check():
    """`check [STAND]`: every case on the tip's program, then the planted faults, then the same questions asked another way (probe)."""
    stand = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else STAND
    case_kinds(stand)
    rows = list(ROW)
    run_cases(["off = BASE", "twin", "full pool", "switched off, then a full pool", "START open", "save screen", "area change", "text box", "a choice", "a list", "switched on",
               "a slot used again", "a player's start"], stand)
    print(f"long_drops_game: cases: {'FAIL: ' + ', '.join(failures) if failures else 'PASS'}", flush=True)
    green = plant(stand, rows) if "--no-plant" not in sys.argv else []
    print(f"long_drops_game: planted faults: {'FAIL: stayed green: ' + ', '.join(green) if green else 'all red'}", flush=True)
    if "--no-probe" not in sys.argv:
        # the reviewer's questions asked another way: another place, another row and side, other seeds; the pool filled faster and from other sides
        other = rows[-1]
        case_twin(1000, other, seeds=tuple(range(101, 109)), dx=-500, least=3, label=f" (probe: row {other}, 500 to the other side)")
        case_twin(stand, other, seeds=tuple(range(201, 207)), dx=600, least=2, label=f" (probe: row {other}, 600 away)")
        case_pool(stand, other, gap=10, count=40, order=(-500, 500, -300, 300, 0), label=f" (probe: row {other}, a spray every 10 passes)")
    print(f"long_drops_game: {'FAIL: ' + ', '.join(failures + green) if failures or green else 'PASS'}")
    return 1 if failures or green else 0


if __name__ == "__main__":
    SCRATCH.mkdir(parents=True, exist_ok=True)
    try:
        sys.exit({"explore": explore, "check": check, "survey": survey, "windows": windows, "cases": cases}[sys.argv[1]]())
    finally:
        if "--keep" not in sys.argv and sys.argv[1] != "survey":
            shutil.rmtree(SCRATCH, ignore_errors=True)
