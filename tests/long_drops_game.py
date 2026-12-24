"""2.0 "Drops last longer" in the real game (docs/pc-port.md, "Drops last longer"). Run inside an MJS game job, from the checkout:

    build/tip_game   pc_game of the revision under test
    build/base_game  pc_game of BASE (src/ and include/ of the integration branch the task started from), the control

`explore` prints what the sprays of each type row give at the test's standing place; `check` runs the cases and exits 1 on
the first that fails. The expected numbers (150 passes lying, a blink of 30 to 37, twice that with the option on) are the
brief's and the original's, none is read from the feature's code. No card, RAM or disc data leaves the job.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import hashlib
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


def prefix(before):
    return "".join(line for line in ROUTE.read_text().splitlines(True)
                   if not line.startswith("pass:") or int(line.split(":")[1].split()[0]) < before)


def play(name, frames, *args, binary=TIP, presses=None, dumps=None, env=None, check=True):
    """One headless run. Returns its folder: trace (the drop trace, the tip only), jev (the state lines of every pass), jev.<pass>.ram."""
    folder = SCRATCH / name
    shutil.rmtree(folder, ignore_errors=True)
    folder.mkdir(parents=True)
    (folder / "input.press").write_text(presses if presses is not None else ROUTE.read_text())
    cmd = [binary, "--chd", "disks/us/MEGAMAN_LEGENDS.chd", "--no-card1", "--no-audio", "--frames", str(frames),
           "--press-file", str(folder / "input.press"), "--jev-log", str(folder / "jev"), "--jev-step", "1", *args]
    if dumps:
        cmd += ["--jev-ramdump", dumps]
    if binary == TIP:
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
KINDS = {(kind, size) for kind in (0, 1) for size in range(5)}
failures = []


def verdict(name, problems, said):
    if problems:
        failures.append(name)
        print(f"FAIL {name}: {problems[0]}" + (f" (and {len(problems) - 1} more)" if len(problems) > 1 else ""), flush=True)
    else:
        print(f"OK {name}: {said}", flush=True)


def wrong_lives(got, factor):
    """The timeout drops whose passes are not the expected ones: lying WAIT x factor, blinking factor x its own countdown of 30 to 37."""
    return [f"slot {d['slot']} from {d['from']}: lay {d['wait']}, blinked {d['blink']} (countdown {d['first_blink']})"
            for d in got if d["end"] == "timeout" and not (d["wait"] == WAIT * factor and BLINK[0] <= (d["first_blink"] or 0) <= BLINK[1]
                                                           and d["blink"] == factor * d["first_blink"])]


def sprayed(name, stand, sprays, after, *args, extra="", **kw):
    return play(name, stand + after, *[a for s in sprays for a in ("--drop-spray", s)], *args, presses=prefix(stand) + extra, **kw)


def case_kinds(stand):
    """Every kind and size: 150 + countdown with the option off, 300 + twice the countdown with it on; the same drops fall and come to rest."""
    def one(job):
        row, mode = job
        folder = sprayed(f"kinds-{row}-{mode}", stand, [f"{stand + 20}:{spec(row)}:300"], 420 if mode == "off" else 640, *(ON if mode == "on" else ()))
        return row, mode, drops(folder)[0]
    with ThreadPoolExecutor(4) as pool:
        results = list(pool.map(one, [(row, mode) for row in range(16) for mode in ("off", "on")]))
    problems, counts = [], {}
    for mode, factor in (("off", 1), ("on", 2)):
        lives = [d for row, m, got in results if m == mode for d in got]
        timed = [d for d in lives if d["end"] == "timeout"]
        problems += [f"{mode}: {text}" for text in wrong_lives(lives, factor)]
        missing = KINDS - {(d["kind"], d["size"]) for d in timed}
        if missing:
            problems.append(f"{mode}: no drop of kind and size {sorted(missing)} ran out its time: not every kind and size was seen")
        counts[mode] = {key: sum(1 for d in timed if (d["kind"], d["size"]) == key) for key in sorted(KINDS)}
        counts[mode + " ends"] = {end: sum(1 for d in lives if d["end"] == end) for end in sorted({d["end"] for d in lives})}
    for row in range(16):
        off, on = ([(d["slot"], d["from"], d["rest"], d["kind"], d["size"]) for d in got] for r, m, got in sorted(results, key=lambda x: x[1], reverse=True) if r == row)
        if off != on:
            problems.append(f"row {row}: the drops' slots, first passes, passes of coming to rest, kinds or sizes differ between off and on")
    verdict(f"kinds at {stand}", problems, f"timeout drops per (kind, size): off {counts.get('off')}, on {counts.get('on')}; ends off {counts.get('off ends')}, on {counts.get('on ends')}")
    rows = [row for row, m, got in results if m == "off" and sum(d["end"] == "timeout" for d in got) >= 6]
    return rows[0] if rows else 0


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
    problems += wrong_lives(got, 1) + wrong_lives(got_on, 2)
    verdict("on and off on the recorded route", problems, f"the same to pass {end}; state lines first differ at {differs[:1] or 'no pass'}; ends off "
            f"{[(d['kind'], d['size'], d['wait'], d['blink'], d['end']) for d in got]}, on {[(d['kind'], d['size'], d['wait'], d['blink'], d['end']) for d in got_on]}; "
            f"last state line off: {b[max(b)][:200]} on: {c[max(c)][:200]}; pool high off {closing['high']}, on {closing_on['high']}")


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


def case_twin(stand, row, seeds=(1, 2, 3, 4, 5, 6)):
    """The definition: with the same input the trace, the state lines and the RAM are the same with the option on as with it off on every pass
    before the one that ends a drop's original wait of 150; from there they differ. Random input, fixed seeds."""
    def one(seed):
        extra, sprays = random_presses(seed, stand + 1, 460), [f"{stand + 20}:{spec(row)}:300"]
        end = first_wait_end(sprayed(f"twin-{seed}-probe", stand, sprays, 480, extra=extra))
        if end is None:
            return seed, [f"seed {seed}: no drop's wait ended: nothing compared"], ""
        dumps = f"{stand + 25},{stand + 60},{stand + 120},{end - 6}-{end + 2}"
        off = sprayed(f"twin-{seed}-off", stand, sprays, 480, extra=extra, dumps=dumps)
        on = sprayed(f"twin-{seed}-on", stand, sprays, 480, *ON, extra=extra, dumps=dumps)
        lines_off, lines_on, a, b = trace_lines(off), trace_lines(on), states(off), states(on)
        trace_differs = [n for n in sorted(set(lines_off) | set(lines_on)) if lines_off.get(n) != lines_on.get(n)]
        state_differs = [n for n in sorted(a) if a[n] != b.get(n)]
        passes = sorted(int(path.name.split(".")[1]) for path in off.glob("jev.*.ram"))
        ram_differs = [n for n in passes if ram(off, n) != ram(on, n)]
        problems = []
        if trace_differs[:1] != [end]:
            problems.append(f"seed {seed}: a first wait ended at {end}, the traces first differ at {trace_differs[:1]}")
        if state_differs and state_differs[0] < end:
            problems.append(f"seed {seed}: the state lines differ at {state_differs[0]}, before {end}")
        if len(passes) != 12 or not ram_differs or ram_differs[0] not in (end - 1, end):
            problems.append(f"seed {seed}: RAM dumps {passes}; first differing {ram_differs[:1]}, a first wait ended at {end}")
        taken = sum(d["end"] == "taken" for d in drops(off)[0])
        return seed, problems, f"seed {seed}: trace differs first at {end}, RAM at {ram_differs[:1]}, state lines at {state_differs[:1] or 'none'}, {taken} taken"
    with ThreadPoolExecutor(3) as pool:
        results = list(pool.map(one, seeds))
    verdict(f"twin on / off at {stand}, random input", [p for _, problems, _ in results for p in problems], "; ".join(said for _, _, said in results))


def case_pool(stand, row):
    """The pool filled by sprays of up to 32 drops every 40 passes. On: a take finds the pool full for good (no drop gives way) only in
    passes in which no drop past its original time (lying 181 passes or more since it came to rest) was there before and is there after."""
    sprays = [f"{stand + 20 + 40 * k}:{spec(row)}:{(300, -300, 500)[k % 3]}" for k in range(16)]
    extra = "".join(f"pass:{stand + 30 + 12 * k} R2+SQUARE,4\n" for k in range(80))
    off = sprayed("pool-off", stand, sprays, 20 + 40 * 16 + 300, extra=extra)
    on = sprayed("pool-on", stand, sprays, 20 + 40 * 16 + 300, *ON, extra=extra)
    (got_off, end_off), (got_on, end_on) = drops(off), drops(on)
    problems = []
    if end_off["full"] == 0 or end_off["high"] != drop_trace.SLOTS:
        problems.append(f"off: the pool was never full (high {end_off['high']}, full {end_off['full']}): nothing proven")
    if end_off["gave"] != 0:
        problems.append(f"off: {end_off['gave']} drops gave way")
    if end_on["gave"] == 0:
        problems.append("on: no drop gave way")
    # on: the passes in which a take got nothing, and the drops past their original time that stayed through them
    rest, before, fails_before, lost_passes = {}, {}, 0, 0
    for line in (on / "trace").read_text().splitlines():
        m = drop_trace.LINE.match(line)
        if not m:
            continue
        number, fails = int(m.group(1)), int(m.group(4)) - int(m.group(5))
        now = {int(i.split(":")[0]): tuple(map(int, i.split(":")[1:])) for i in m.group(10).split()}
        for slot, (kind, size, state, timer, shown) in now.items():
            if state < 2 or slot not in before or before[slot][:2] != (kind, size):
                rest.pop(slot, None)
            if state == 2 and slot not in rest:
                rest[slot] = number - 1
        for slot in set(rest) - set(now):
            del rest[slot]
        if fails > fails_before:
            lost_passes += 1
            kept = [slot for slot in rest if slot in before and before[slot][2] in (2, 3) and number - 1 - rest[slot] >= 181]
            if kept:
                problems.append(f"on: pass {number}: {fails - fails_before} takes got nothing while the drops of slots {kept} were past their original time")
        before, fails_before = now, fails
    per = {mode: [sum(1 for d in got if d["from"] == int(s.split(":")[0])) for s in sprays] for mode, got in (("off", got_off), ("on", got_on))}
    verdict(f"full pool at {stand}", problems, f"off: high {end_off['high']}, takes that got nothing {end_off['full']}, drops per spray {per['off']}; on: high {end_on['high']}, "
            f"pool full {end_on['full']} times, {end_on['gave']} drops gave way, takes that got nothing {end_on['full'] - end_on['gave']} in {lost_passes} passes, "
            f"none with a drop past its original time kept; drops per spray {per['on']}; ends on "
            f"{ {end: sum(d['end'] == end for d in got_on) for end in sorted({d['end'] for d in got_on})} }")


def case_start(stand, row):
    """START open while drops lie: time stands still for them, and their counted passes stay 150 + countdown (300 + twice with the option on)."""
    for mode, factor in (("off", 1), ("on", 2)):
        extra = f"pass:{stand + 150} START,2\npass:{stand + 290} START,2\n"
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
    """The START menu's Save (Save anywhere on) and its screen while drops lie (the presses of tests/test_start_menu_save.py)."""
    for mode, factor in (("off", 1), ("on", 2)):
        extra = f"pass:{stand + 150} START,2\n" + "".join(f"pass:{stand + 400 + 100 * k} {key},2\n" for k, key in enumerate(["DOWN"] * 5 + ["CROSS"]))
        extra += f"pass:{stand + 1300} TRIANGLE,2\npass:{stand + 1400} TRIANGLE,2\npass:{stand + 1500} START,2\n"
        folder = sprayed(f"save-{mode}", stand, [f"{stand + 20}:{spec(row)}:300"], 1500 + 480 + 220 * (factor - 1), "--option", "game.save_anywhere=on",
                         *(ON if mode == "on" else ()), extra=extra)
        got = drops(folder)[0]
        lying = [d for d in got if d["rest"] is not None and d["rest"] < stand + 150]
        gone_inside = [d for d in lying if stand + 160 < d.get("gone", 10 ** 9) < stand + 1300]
        problems = wrong_lives(got, factor)
        if not lying or gone_inside or min(d["still"] for d in lying) < 1000:
            problems.append(f"{len(lying)} drops lay when START opened, {len(gone_inside)} went while the menu was open, still {sorted({d['still'] for d in lying})[:4]}")
        out = (folder / "out.txt").read_text()
        verdict(f"the save screen while drops lie, {mode}", problems, f"{len(lying)} drops stood still {sorted({d['still'] for d in lying})} passes; ends "
                f"{ {end: sum(d['end'] == end for d in lying) for end in sorted({d['end'] for d in lying})} }; the program said: "
                f"{[line for line in out.splitlines() if 'START' in line or 'save' in line.lower()][:6]}")


def case_area():
    """The recorded route goes through the first ruin's door (area 1 to 2, pass 3900 to 4350) while sprayed drops lie: the area change
    empties the pool with the option on as with it off, and the first drops of the new area live their full time."""
    for mode, factor in (("off", 1), ("on", 2)):
        folder = play(f"area-{mode}", 4380 + 420 + 220 * (factor - 1), "--drop-spray", f"3700:{spec(0)}:300", "--drop-spray", f"4380:{spec(0)}:300",
                      *(ON if mode == "on" else ()))
        got = drops(folder)[0]
        old, new = [d for d in got if d["from"] < 4000], [d for d in got if d["from"] >= 4380]
        modes = sorted(set(re.findall(r"mode ([0-9.]+)", (folder / "trace").read_text())))
        problems = wrong_lives(new, factor)
        if not old or not new or any(d["end"] not in ("cut", "taken", "timeout") for d in old) or not any(d["end"] == "cut" for d in old) \
                or not any(d["end"] == "timeout" for d in new):
            problems.append(f"{len(old)} drops before the door, ends {sorted({d['end'] for d in old})}; {len(new)} after it, ends {sorted({d['end'] for d in new})}; modes {modes}")
        verdict(f"an area change while drops lie, {mode}", problems, f"{sum(d['end'] == 'cut' for d in old)} of {len(old)} drops went with the area (passes "
                f"{sorted({d['gone'] for d in old if d['end'] == 'cut'})}); {sum(d['end'] == 'timeout' for d in new)} drops of the new area lay {WAIT * factor}; modes seen {modes}")


def survey():
    """`survey DIR FACTOR`: the traces of a release check run with PC_DROP_TRACE_DIR=DIR (every recorded route): where the pool was fullest,
    where the most drops lay at once, how the drops ended, what they did while a scene ran, and every timeout drop's passes (FACTOR 1: the
    option off, 2: on). A trace that cannot be read fails the survey."""
    folder, factor = Path(sys.argv[2]), int(sys.argv[3])
    rows, ends, problems, scene_run, scene_still, timed = [], {}, [], 0, 0, 0
    for path in sorted(folder.glob("*.droptrace")):
        try:
            got, closing = drop_trace.read(str(path))
        except drop_trace.Broken as err:
            problems.append(str(err))
            continue
        most = max((int(m.group(9)) for m in map(drop_trace.LINE.match, path.read_text().splitlines()) if m), default=0)
        rows.append((closing["high"], most, closing["full"], closing["gave"], len(got), closing["at"], path.name.rsplit(".", 2)[0]))
        for d in got:
            ends[d["end"]] = ends.get(d["end"], 0) + 1
        scene_run += sum(d["scene_run"] for d in got)
        scene_still += sum(d["scene_still"] for d in got)
        timed += sum(d["end"] == "timeout" for d in got)
        problems += [f"{path.name}: {text}" for text in wrong_lives(got, factor)]
    if not rows:
        problems.append(f"no trace in {folder}")
    print(f"survey: {len(rows)} traces, {sum(1 for r in rows if r[4])} with drops, {sum(r[4] for r in rows)} drops, ends {dict(sorted(ends.items()))}; "
          f"{timed} ran out their time; with a scene running {scene_run} passes counted down and {scene_still} stood still; "
          f"pool full in {sum(1 for r in rows if r[2])} traces ({sum(r[2] for r in rows)} takes), {sum(r[3] for r in rows)} drops gave way")
    for title, key in (("pool's highest use", 0), ("most drops at once", 1)):
        for row in sorted(rows, key=lambda r: r[key], reverse=True)[:8]:
            print(f"survey: {title}: {row[key]} in {row[6]} (pool high {row[0]} at pass {row[5]}, most drops {row[1]}, full {row[2]}, gave {row[3]}, {row[4]} drops)")
    verdict(f"survey of {folder}, the passes of every drop that ran out its time (x{factor})", problems, f"{timed} drops")
    return 1 if failures else 0


def check():
    stand = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else STAND
    row = case_kinds(stand)
    case_base()
    case_twin(stand, row)
    case_pool(stand, row)
    case_start(stand, row)
    case_save(row)
    case_area()
    print(f"long_drops_game: {'FAIL: ' + ', '.join(failures) if failures else 'PASS'}")
    return 1 if failures else 0


if __name__ == "__main__":
    SCRATCH.mkdir(parents=True, exist_ok=True)
    try:
        sys.exit({"explore": explore, "check": check, "survey": survey}[sys.argv[1]]())
    finally:
        if "--keep" not in sys.argv and sys.argv[1] != "survey":
            shutil.rmtree(SCRATCH, ignore_errors=True)
