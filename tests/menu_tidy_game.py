"""The menus without our play time, and the Crosshair row, in the running game (m7-menutidy20a; docs/design-2.0/save-timer.md, docs/playing.md).

Run in an MJS game-data job after `make` and `make pc`, outside pytest: .venv/bin/python tests/menu_tidy_game.py FOLDER [PART...]
  menus    a new player's game: START, the save list, a save, GAME OVER, the title's load list, Continue, START again; once with the play
           timer as a player has it (on) and once off. No list of things drawn over the picture, in any pass, holds a line of the play time.
  ending   the release check's route through the last fight, the ending and the epilogue to the title (about 80,000 passes, after the chain of
           replays that makes its card): the clear-time screen has the line "Real time HH:MM:SS" with the option on, and not with it off;
           before that screen neither run has one.
  twin     the crosshair on and off over the same random input (fixed seeds; the mouse, then a gamepad): the game's memory and its picture
           are the same on every pass, the off twin never has an aiming mark, the on twin has; the sample on the Controls page the same way.
  pages    the Controls page at its top, on the new row, with it off, on a greyed row and at its end: everything drawn lies in its window.
  oldfile  a settings file from before the row left the page, with game.play_timer on and off: no word about it, and its line stays when the
           Options screen saves another row.
  places   the crosshair on and off as `twin` judges it, where the start test (tests/player_start_game.py) has a new player's script and card:
           a boss fight (random turns, shots, lock-on, quick turns and the special weapon's button, then START and its Save), a shop, every
           page of START and a lost focus in play (in town, where no sight is drawn with the option on either), the title's demo
           with a lost focus, and GAME OVER with the title's load list and Continue.
           places:SEED: another fight.
A part may be given numbers (twin:MOUSE_SEED:PAD_SEED...): other seeds than the kept ones. MENU_TIDY_MORE in the environment: more words for both
twins' command lines (`--option graphics.frame_rate=60`: the pictures in between two passes draw the mark through the same function).
The pictures of every part are written to FOLDER/look (they stay on the machine: pictures of the game are never committed).
Each part prints what it found and one line `menu_tidy: PART ok`; anything else ends the command with exit 1 and the findings.
The judges are plain functions over a run's lines; tests/test_menu_tidy.py feeds each of them a fault it has to name.
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import random
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))

CLOCK = re.compile(r"(?:^|[|\[])([^|\[]*\btime \d\d:\d\d:\d\d[^|\]]*)")       # any line of the layer that tells a time; a mark's overlay is [text|text|]
REAL = re.compile(r"(?:^|[|\[])(Real time \d\d:\d\d:\d\d(?: \(imported\))?)\|")
REASON = "Crosshair is off"
SAME = ("pass", "vblank", "main", "stage", "scene", "x", "y", "z", "yaw", "pitch", "act", "fire", "pad", "seen", "moves", "text", "page", "row", "sub")
MARK_ROWS = ("Crosshair color", "Crosshair size", "Crosshair opacity")


# --- the judges: no program is needed -------------------------------------------------------------------------------------------------------

def counted(run):
    """(lists handed to the window, with a clock, with an aiming mark, too long to judge) up to the run's last mark; None without a mark."""
    last = max(run.marks.values(), key=lambda m: int(m.get("sets", -1)), default=None)
    return None if last is None or "sets" not in last else tuple(int(last[k]) for k in ("sets", "clocks", "sights", "full"))


def clock_faults(run, wanted, passes=600):
    """What is wrong with a run that must show no play time of ours: `wanted` are the marks it has to have reached (START, the lists, ...)."""
    out = [f"no mark {name}" for name in wanted if name not in run.marks]
    got = counted(run)
    if got is None:
        return [*out, "no mark with the lists' counts: nothing was looked at"]
    sets, clocks, _, full = got
    if sets < passes:
        out.append(f"only {sets} lists were handed to the window, fewer than {passes}: the run was too short to say anything")
    if clocks:
        out.append(f"{clocks} of {sets} lists hold a play time")
    if full:
        out.append(f"{full} lists were too long to judge")
    out += [f"mark {name}: {CLOCK.search(m.get('overlay', ''))[1]!r} is drawn" for name, m in run.marks.items() if CLOCK.search(m.get("overlay", ""))]
    return out


def ending_faults(on, off, stage):
    """The two runs of the ending. `on` has the line "Real time ..." at some mark, only in the epilogue's stage, no other line with a time, and
    no list with a time before the first such mark; `off` reaches the same marks in the same stage and never has a line with a time."""
    out = []
    lines = {name: REAL.search(m.get("overlay", "")) for name, m in on.marks.items()}
    shown = [name for name, hit in lines.items() if hit]
    if not shown:
        out.append("option on: no mark has the line Real time HH:MM:SS")
    out += [f"option on: mark {name} has the line in stage {on.marks[name]['stage']}, not {stage}" for name in shown if on.marks[name]["stage"] != str(stage)]
    others = [f"{name}: {CLOCK.search(m.get('overlay', ''))[1]!r}" for name, m in on.marks.items() if CLOCK.search(m.get("overlay", "")) and not lines[name]]
    out += [f"option on: another line with a time, {o}" for o in others]
    first = min((int(on.marks[n]["pass"]) for n in shown), default=None)
    early = [n for n, m in on.marks.items() if first is not None and int(m["pass"]) < first and int(m.get("clocks", 0))]
    out += [f"option on: mark {n} before the clear-time screen already counts a list with a time" for n in early]
    if set(on.marks) != set(off.marks):
        out.append(f"the two runs have other marks: {sorted(set(on.marks) ^ set(off.marks))}")
    out += [f"option off: mark {name} is in stage {off.marks[name]['stage']}, the other run in {on.marks[name]['stage']}"
            for name in shown if name in off.marks and off.marks[name]["stage"] != on.marks[name]["stage"]]
    got = counted(off)
    if got is None or got[1] or got[3]:
        out.append(f"option off: lists, with a time, with a mark, too long: {got}")
    out += [f"option off: mark {name}: {CLOCK.search(m.get('overlay', ''))[1]!r} is drawn" for name, m in off.marks.items() if CLOCK.search(m.get("overlay", ""))]
    return out


def twins(text):
    """The `twin` lines of a run: (pass, memory, picture, button pictures, memory without the pad's record, memory without key names)."""
    return re.findall(r"^twin (\d+) ([0-9a-f]{16}) ([0-9a-f]{16}) ([0-9a-f]{8}) ([0-9a-f]{16}) ([0-9a-f]{16})$", text, re.M)


def twin_faults(on, off, previews=(), passes=1500, aims=100):
    """The crosshair on against off over one script. The same game on every pass; a mark in the on twin and never in the off twin; at the marks
    `previews`, on a row of the mark on the Controls page, the sample has its mark in the one and the reason in the other. `aims`: the least
    lists with a mark in the on twin (0 for a place where nobody aims: a shop, the demo; the off twin's count is judged all the same)."""
    a, b = twins(on.text), twins(off.text)
    out = []
    if len(a) < passes or len(a) != len(b):
        out.append(f"{len(a)} passes with the crosshair and {len(b)} without, want the same number and at least {passes}")
    first = next((x for x, y in zip(a, b) if x != y), None)
    if first:
        out.append(f"first differing pass {first[0]}: {first[1:]} with the crosshair, {b[a.index(first)][1:]} without")
    if list(on.marks) != list(off.marks):
        out.append(f"other marks: {sorted(set(on.marks) ^ set(off.marks))}")
    for name in on.marks:
        if name in off.marks:
            other = [(k, on.marks[name].get(k), off.marks[name].get(k)) for k in SAME if on.marks[name].get(k) != off.marks[name].get(k)]
            if other:
                out.append(f"mark {name}: {other[0][0]} is {other[0][1]} with the crosshair and {other[0][2]} without")
                break
    got_on, got_off = counted(on), counted(off)
    if got_on is None or got_off is None:
        return [*out, "a twin without a mark: nothing was counted"]
    if got_on[0] != got_off[0] or got_on[3] or got_off[3]:
        out.append(f"lists handed to the window: {got_on[0]} and {got_off[0]}, too long to judge {got_on[3]} and {got_off[3]}")
    if got_on[2] < aims:
        out.append(f"the twin with the crosshair shows a mark in {got_on[2]} lists only: the script does not aim")
    if got_off[2]:
        out.append(f"crosshair off: an aiming mark in {got_off[2]} of {got_off[0]} lists")
    stored = {m.get("crosshair") for m in off.marks.values()} | {"on:" + str(m.get("crosshair")) for m in on.marks.values()}
    if stored != {"0/0", "on:1/1"}:
        out.append(f"the Crosshair row as in force/stored at the marks: {sorted(stored)}, want 1/1 in the one twin and 0/0 in the other")
    for name in previews:
        m, n = on.marks.get(name), off.marks.get(name)
        if m is None or n is None:
            out.append(f"no mark {name}")
            continue
        label = next((row for row in MARK_ROWS if row in m.get("drawn", "")), None)
        if label is None or m["page"] != "1":
            out.append(f"mark {name}: not on the Controls page with the mark's rows drawn")
        if m["sight"] != "1" or REASON in m["drawn"]:
            out.append(f"mark {name}, crosshair on: the sample has {m['sight']} marks, the reason {'is' if REASON in m['drawn'] else 'is not'} drawn")
        if n["sight"] != "0" or REASON not in n["drawn"]:
            out.append(f"mark {name}, crosshair off: the sample has {n['sight']} marks, the reason {'is' if REASON in n['drawn'] else 'is not'} drawn")
    return out


WINDOWS = ((32, 12), (62, 108), (188, 24))      # the heading, the list and the help window: top and height in the game's pixels (tests/test_options_menu.py)


def boxes(mark):
    """What the Options layer draws at a mark: (x, y, width, height, text), a picture's text `#`."""
    drawn = [item.split(";", 3) for item in mark["drawn"].strip("[]").split("|") if item]
    high = [h for h in mark["high"].strip("[]").split("|") if h]
    if len(drawn) != len(high) or not drawn:
        raise ValueError(f"{len(drawn)} things drawn, {len(high)} heights")
    return [(float(x), float(y), float(w), float(h), text) for (x, y, w, text), h in zip(drawn, high)]


def page_faults(mark, has, has_not=()):
    """The Controls page at a mark: the texts `has` are drawn and `has_not` are not, and every text and picture lies inside one of the three
    windows. (The position bar of a page with more rows than lines is a box, which a mark does not list: tests/test_options_menu.py has it.)"""
    try:
        items = boxes(mark)
    except (KeyError, ValueError) as e:
        return [f"the page's drawing cannot be read: {e}"]
    texts = [i[4] for i in items]
    out = [f"{label!r} is not drawn" for label in has if label not in texts] + [f"{label!r} is drawn" for label in has_not if label in texts]
    for x, y, w, h, text in items:
        if x < 27.9 or x + w > 292.1:
            out.append(f"{text!r} reaches from x {x:g} to {x + w:g}, outside 28..292")
        if not any(top - .1 <= y and y + h <= top + height + .1 for top, height in WINDOWS):
            out.append(f"{text!r} at y {y:g}, {h:g} high, lies in none of the three windows")
    return out


# --- the runs -------------------------------------------------------------------------------------------------------------------------------

def setup():
    import player_start_game as psg
    import test_options_live as live
    return psg, live


def keep(shots, look, prefix, names):
    """The pictures `names` of a run, as look/PREFIX-NAME.png."""
    look.mkdir(parents=True, exist_ok=True)
    for name in names:
        if (shots / f"{name}.png").is_file():
            shutil.copy(shots / f"{name}.png", look / f"{prefix}-{name}.png")


def lines(run):
    return "\n".join(line[:600] for line in run.text.splitlines() if re.match(r"mark|state|stuck", line))


def menus(folder, program):
    psg, live = setup()
    script = re.sub(r"\[\[(.*?)\]\]", r"\1", psg.PLACES["over"][1].format(**psg.KEYS["on"]))
    wanted = re.findall(r"(?<= )=(\w+)", " " + script)
    bad = []
    for mode in ("on", "off"):
        shots = folder / f"shots-menus-{mode}"
        run = live.play(program, folder / f"menus-{mode}", script, *(["--option", "game.play_timer=off"] if mode == "off" else []), shots=shots, new=True, timeout=1500)
        (folder / f"menus-{mode}.txt").write_text(run.text + run.errors)
        found = psg.faults(run, script, shots) + clock_faults(run, wanted)
        places = {name: (run.marks[name]["main"], run.marks[name]["title"], run.marks[name]["stage"]) for name in wanted if name in run.marks}
        for name, main in (("start", "4"), ("card", "6"), ("slot", "6"), ("start2", "4")):
            if places.get(name, (None,))[0] != main:
                found.append(f"mark {name} is not in the game's main state {main}: {places.get(name)}")
        print(f"== menus, play timer {mode}: {counted(run)} lists/with a time/with a mark/too long; main state, title step, stage at the marks: {places}")
        print(f"   overlay at start: {run.marks.get('start', {}).get('overlay')}; at card: {run.marks.get('card', {}).get('overlay')}; at list: {run.marks.get('list', {}).get('overlay')}")
        keep(shots, folder / "look", f"menus-timer-{mode}", ("start", "card", "slot", "saved", "list", "start2"))
        bad += [f"menus {mode}: {f}" for f in found]
    return bad


EPILOGUE = 21       # the stage of the epilogue (src/ovl/st15), whose last cue draws the clear-time screen (epilogue.c, PC_HOOK(clear_time_screen))
ROUTE = "seg_heal_stage8_ending"    # the release check's own route from sub-city 1's exit through the last fight, the ending and the epilogue to the title
ROOT = Path(__file__).resolve().parents[1]
# The route is in the epilogue by pass 71576 and at the title by 76664 (its checks in config/release_milestones.yaml) and ends at 79686. A mark
# costs three passes besides its wait, so mark N stands at about 70103 + 103 N: 90 marks end near 79270, inside the route. (96 did not fit:
# the last two were never reached, and a mark that is asked for and missing is a finding.)
MARKS = (70000, 79000, 100)


def ending(folder, program, first=MARKS[0], last=MARKS[1], step=MARKS[2]):
    """The real ending: the release check makes the route's start card with its own chain of replays, then the route is played twice in the test's
    window (SDL's dummy one) by its kept presses, the play time counting in both (--play-timer) and its option on and off."""
    _, live = setup()
    import skip_compare
    entries, _, _, commands = skip_compare.prepare([ROUTE], 2, 3600, program)
    words = list(commands[ROUTE])
    at = words.index("--jev-log")           # the release check's own sampling: both runs would write one file, and the marks say where the game is
    del words[at:at + 6]
    names = [f"e{i}" for i in range((last - first) // step)]
    script = f".{first} " + " ".join(f".{step} ={n} !{n}" for n in names)

    def one(mode):
        home, shots = folder / f"ending-{mode}", folder / f"shots-ending-{mode}"
        shots.mkdir(parents=True, exist_ok=True)
        home.mkdir(parents=True, exist_ok=True)
        env = {**live.DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, "LIVE_SHOTS": str(shots)}
        p = subprocess.run([*words, "--window", "--dump-shown", "--play-timer", "--option", f"game.play_timer={mode}"], cwd=ROOT, env=env, capture_output=True,
                           text=True, errors="replace", timeout=5400)
        (folder / f"ending-{mode}.txt").write_text("\n".join(line[:3000] for line in (p.stdout + p.stderr).splitlines() if not line.startswith("S ")) + "\n")
        return live.Live(p.stdout, p.stderr, p.returncode)

    with ThreadPoolExecutor(2) as pool:
        on, off = pool.map(one, ("on", "off"))
    shown = [name for name, m in on.marks.items() if REAL.search(m.get("overlay", ""))]
    print(f"== ending ({ROUTE}, {entries[ROUTE]['frames']} passes, {len(names)} marks, one about every {step + 3} passes from {first + step}): the line at {len(shown)} marks, {shown[:1]} to {shown[-1:]}: "
          f"{[REAL.search(on.marks[n]['overlay'])[1] for n in (shown[:1] + shown[-1:])]}")
    print("   stage/main at the marks, option on: " + " ".join(f"{n}:{m['stage']}/{m['main']}/{m.get('clocks')}" for n, m in on.marks.items()))
    print(f"   lists/with a time/with a mark/too long: on {counted(on)}, off {counted(off)}")
    print("   the program's own last word on the time: " + "; ".join(f"{mode}: {re.findall(r'^pc_game: play time .*$', r.errors, re.M)}" for mode, r in (("on", on), ("off", off))))
    pictures = shown[:1] + ([shown[len(shown) // 2], shown[-1]] if len(shown) > 2 else [])
    stages = sorted({m["stage"] for m in on.marks.values()}, key=int)
    for mode in ("on", "off"):
        keep(folder / f"shots-ending-{mode}", folder / "look", f"ending-timer-{mode}", pictures or names[-1:])
    found = [f"{mode}: exit {r.code}: {r.errors[-300:]}" for mode, r in (("on", on), ("off", off)) if r.code]
    found += [f"{mode}: no mark {n}" for mode, r in (("on", on), ("off", off)) for n in names if n not in r.marks][:6]
    found += [f"{mode}: no picture {n}" for mode in ("on", "off") for n in pictures if not (folder / f"shots-ending-{mode}" / f"{n}.png").is_file()]
    if str(EPILOGUE) not in stages or "1" not in stages:
        found.append(f"the route's marks are in the stages {stages}: not in the epilogue ({EPILOGUE}) and then at the title (1)")
    return [f"ending: {f}" for f in found + ending_faults(on, off, EPILOGUE)]


def visit(rng, keys, n):
    """START, Options, the Controls page, down to one of the mark's rows (the cursor only: a press to the side would change a row in the one
    twin and not in the greyed other), a mark there, and back to play."""
    down = " ".join([keys["D"]] * rng.randint(5, 7))
    return (f"menu~Return .60 {keys['D']} {keys['D']} {keys['D']} {keys['D']} {keys['OK']} ?options .30 2 .30 {down} .20 =preview{n} !preview{n} "
            f"{keys['TRI']} ?menu .30 play~Return .30 ")


def mouse_script(seed, psg):
    """A new player with the mouse: turns, aims up and down, fires, walks, jumps, holds the lock-on button, and visits the Controls page."""
    rng, keys, words, used, n = random.Random(seed), psg.KEYS["on"], [], 0, 0
    while used < 2400:
        kind = rng.random()
        if kind < .35:
            words.append(f"*look:{rng.choice([-1, 1]) * rng.randint(1, 260)},{rng.randint(-70, 70)} .{rng.randint(2, 12)}")
        elif kind < .50:
            words.append(f"*down .{rng.randint(2, 30)} *look:{rng.randint(-90, 90)},{rng.randint(-20, 20)} .{rng.randint(2, 10)} *up .{rng.randint(2, 12)}")
        elif kind < .70:
            words.append(f"+{'+'.join(rng.sample(['W', 'A', 'S', 'D'], rng.choice([1, 1, 2])))} .{rng.randint(4, 40)} - .{rng.randint(2, 8)}")
        elif kind < .78:
            words.append(f"Space:{rng.randint(2, 12)}")
        elif kind < .90:
            words.append(f"*mb:3:1 .{rng.randint(6, 40)} *look:{rng.randint(-120, 120)},{rng.randint(-30, 30)} .{rng.randint(4, 20)} *mb:3:0 .{rng.randint(2, 10)}")
        elif n < 3:
            n += 1
            words.append(visit(rng, keys, n).strip())
            used += 200
        used += 30
        if len(words) % 12 == 0:
            words.append(f"=r{len(words)}")
    while n < 2:
        n += 1
        words.append(visit(rng, keys, n).strip())
    return psg.FIRST.format(**keys) + "*look:50,0 .3 " + (psg.SKIP + psg.READ).format(**keys) + "=begin " + " ".join(words) + " - .20 =end"


PAD_WAY = "*pad .30 title~Return .30 Return ?game scene~Z .60 Return .30 Z:120 .10 ?free text~Up @8~A:800 .30 Right .20 Z .60 ?play =begin "     # tests/player_start_game.py, "pad"


def pad_script(seed, psg):
    """The same player with a gamepad: the right stick turns and aims, the left one walks, Square fires, R2 is the aim stance, L2 the lock-on."""
    rng, keys, words, used, n = random.Random(seed), psg.KEYS["off"], [], 0, 0      # with a gamepad plugged in the keys of the original bindings press its buttons
    while used < 2400:
        kind = rng.random()
        if kind < .30:
            words.append(f"*stick:{rng.choice([-1, 1]) * rng.randint(6000, 32000)},{rng.randint(-30000, 30000)} .{rng.randint(4, 30)} *stick:0,0 .{rng.randint(2, 20)}")
        elif kind < .50:
            words.append(f"*left:{rng.randint(-32000, 32000)},{rng.randint(-32000, 32000)} .{rng.randint(6, 40)} *left:0,0 .{rng.randint(2, 8)}")
        elif kind < .68:
            words.append(f"A:{rng.randint(2, 30)}")
        elif kind < .80:
            words.append(f"+2 .{rng.randint(8, 40)} *stick:{rng.randint(-20000, 20000)},{rng.randint(-20000, 20000)} .{rng.randint(4, 16)} *stick:0,0 - .{rng.randint(2, 10)}")
        elif kind < .90:
            words.append(f"+1 .{rng.randint(8, 40)} - .{rng.randint(2, 10)}")
        elif kind < .95:
            words.append(f"Z:{rng.randint(2, 10)}")
        elif n < 3:
            n += 1
            words.append(visit(rng, keys, n).strip())
            used += 200
        used += 34
        if len(words) % 12 == 0:
            words.append(f"=r{len(words)}")
    while n < 2:
        n += 1
        words.append(visit(rng, keys, n).strip())
    return PAD_WAY + " ".join(words) + " *stick:0,0 *left:0,0 - .20 =end"


MOUSE_SEEDS, PAD_SEEDS = (4101, 4102, 4103), (5201, 5202)


def twin(folder, program, *seeds):
    """`seeds` (twin:MOUSE:PAD...): other seeds than the kept ones, the first for the mouse, the rest for the gamepad."""
    psg, live = setup()
    mouse, pad = (seeds[:1], seeds[1:]) if seeds else (MOUSE_SEEDS, PAD_SEEDS)
    jobs = [("mouse", seed, mouse_script(seed, psg)) for seed in mouse] + [("pad", seed, pad_script(seed, psg)) for seed in pad]

    def one(job):
        kind, seed, script = job
        runs = {}
        for mode in ("on", "off"):
            home = folder / f"twin-{kind}-{seed}-{mode}"
            runs[mode] = live.play(program, home, script, "--option", f"controls.crosshair={mode}", *os.environ.get("MENU_TIDY_MORE", "").split(), shots=folder / f"shots-twin-{kind}-{seed}-{mode}", new=True,
                                   timeout=2400, more={"LIVE_TWIN": "1"})
            (folder / f"twin-{kind}-{seed}-{mode}.txt").write_text(runs[mode].text + runs[mode].errors)
        return job, runs

    bad = []
    with ThreadPoolExecutor(3) as pool:
        for (kind, seed, script), runs in pool.map(one, jobs):
            previews = re.findall(r"=(preview\d+)", script)
            found = [f"{mode}: {f}" for mode in runs for f in psg.faults(runs[mode], script, folder / f"shots-twin-{kind}-{seed}-{mode}")]
            found += twin_faults(runs["on"], runs["off"], previews)
            end = runs["on"].marks.get("end", {})
            print(f"== twin {kind} seed {seed}: {len(twins(runs['on'].text))} passes with the crosshair, {len(twins(runs['off'].text))} without; "
                  f"lists/with a time/with a mark/too long: on {counted(runs['on'])}, off {counted(runs['off'])}; {len(previews)} visits to the Controls page; "
                  f"at the end stage {end.get('stage')} x {end.get('x')} z {end.get('z')} yaw {end.get('yaw')} pitch {end.get('pitch')}: {'; '.join(found) or 'the same game'}")
            for mode in ("on", "off"):
                keep(folder / f"shots-twin-{kind}-{seed}-{mode}", folder / "look", f"twin-{kind}-{seed}-crosshair-{mode}", previews[:1])
            bad += [f"twin {kind} {seed}: {f}" for f in found]
    return bad


def pages(folder, program):
    psg, live = setup()
    keys = psg.KEYS["on"]
    d, labels = keys["D"], ["Control scheme", "Crosshair", *MARK_ROWS, "Button pictures", "Key bindings"]
    page = (f"title~Return .30 {d} {d} {keys['OK']} ?options .30 2 .30 =top !top {d} {d} {d} {d} .20 =row !row {keys['L']} .20 =off !off {d} .20 =greyed !greyed "
            f"{d} {d} {d} {d} .20 =bottom !bottom {keys['U']} {keys['U']} {keys['U']} {keys['U']} {keys['U']} {keys['R']} .20 =on !on {keys['TRI']} ?title .20 =title")
    play = (psg.FIRST + "*look:50,0 .3 " + psg.SKIP + psg.READ).format(**keys) + "=m0 *look:200,0 .6 =aim !aim *down .4 =fire !fire .30 *up .30 *mb:3:1 .20 =lock !lock *mb:3:0 .20 =end"
    bad = []
    shots = folder / "shots-pages"
    run = live.play(program, folder / "pages", page, shots=shots, new=True, timeout=900)
    (folder / "pages.txt").write_text(run.text + run.errors)
    found = psg.faults(run, page, shots)
    m = run.marks
    if not found:
        found += [f"top: {f}" for f in page_faults(m["top"], labels[:5], ["Key bindings"])]
        found += [f"row: {f}" for f in page_faults(m["row"], labels[:5], ["Key bindings"])]
        found += [f"off: {f}" for f in page_faults(m["off"], labels[:5])]
        found += [f"greyed: {f}" for f in page_faults(m["greyed"], labels[:5] + [REASON])]
        found += [f"bottom: {f}" for f in page_faults(m["bottom"], labels[1:], ["Control scheme"])]
        want = {"top": ("1/1", "0"), "row": ("1/1", "1"), "off": ("0/0", "0"), "greyed": ("0/0", "0"), "on": ("1/1", "1")}
        found += [f"{name}: the Crosshair row is {m[name]['crosshair']} with {m[name]['sight']} marks in the sample, want {v}" for name, v in want.items()
                  if (m[name]["crosshair"], m[name]["sight"]) != v]
        if not (m["row"]["row"] == m["off"]["row"] == m["on"]["row"] != m["greyed"]["row"]) or m["row"]["page"] != "1":
            found.append(f"the cursor's rows: {[(k, m[k]['page'], m[k]['row']) for k in want]}")
        # off and on again is the value the run began with, and the file keeps a line only for a value that changed (user_config.c): no line, or on
        if live.saved(folder / "pages").get("controls.crosshair", "on") != "on":
            found.append(f"the settings file after off and on again: {live.saved(folder / 'pages').get('controls.crosshair')}")
    print(f"== pages: rows of the cursor {[(k, v['row']) for k, v in m.items()]}; {'; '.join(found) or 'every text in its window at top, row, off, greyed, bottom'}")
    print(lines(run))
    keep(shots, folder / "look", "controls-page", ("top", "row", "off", "greyed", "bottom", "on"))
    bad += [f"pages: {f}" for f in found]
    for mode in ("on", "off"):
        shots = folder / f"shots-play-{mode}"
        run = live.play(program, folder / f"play-{mode}", play, "--option", f"controls.crosshair={mode}", shots=shots, new=True, timeout=900)
        (folder / f"play-{mode}.txt").write_text(run.text + run.errors)
        found = psg.faults(run, play, shots)
        sights = {k: v["sight"] for k, v in run.marks.items()}
        if not found and {sights["aim"], sights["fire"]} != {"1" if mode == "on" else "0"}:
            found.append(f"aiming marks at the marks: {sights}")
        print(f"== play, crosshair {mode}: aiming marks at the marks {sights}; lists/with a time/with a mark/too long {counted(run)}: {'; '.join(found) or 'ok'}")
        keep(shots, folder / "look", f"play-crosshair-{mode}", ("aim", "fire", "lock"))
        bad += [f"play {mode}: {f}" for f in found]
    return bad


def oldfile(folder, program):
    """A settings file from before the row left the page, in the real game: read without a word about it, and after the Options screen saved
    another row its line and its comment are still there, word for word, for both values."""
    _, live = setup()
    import original
    bad = []
    for value in ("on", "off"):
        home = folder / f"oldfile-{value}"
        path = home / "config/mml-pc/config-2.0.ini"
        path.parent.mkdir(parents=True, exist_ok=True)
        before = "# mine\n" + original.CONFIG.replace("game.play_timer=off", f"game.play_timer={value}")
        path.write_text(before)
        run = live.play(program, home, "title~Return .30 Down Down Z ?options .30 1 .20 Right .30 S ?title .30 =title", timeout=900)
        (folder / f"oldfile-{value}.txt").write_text(run.text + run.errors)
        after = path.read_text()
        rows = lambda text: dict(re.findall(r"^((?:game|controls|graphics)\.\w+)\s*=\s*(\S+)", text, re.M))     # noqa: E731
        changed = {k: (rows(before).get(k), v) for k, v in rows(after).items() if rows(before).get(k) != v}
        found = [f"exit {run.code}"] if run.code else []
        found += [] if "title" in run.marks else ["no mark title"]
        found += [f"the program says of it: {line[:200]}" for line in run.errors.splitlines() if "play_timer" in line]
        if f"game.play_timer={value}" not in after.splitlines() or "# mine" not in after.splitlines():
            found.append(f"the file lost the line or the comment: {after!r}")
        if len(changed) != 1 or "game.play_timer" in changed:
            found.append(f"the page should have changed one other row, and changed {changed}")
        if "title" in run.marks and run.marks["title"]["options"][4] != str(int(value == "on")):
            found.append(f"in force at the end: options={run.marks['title']['options']}, whose fifth digit is the play timer (tests/pc_options_live.c, ids)")
        print(f"== oldfile, game.play_timer={value}: the page changed {changed}; the line and the comment kept: {not found}; "
              f"options at the end {run.marks.get('title', {}).get('options')}: {'; '.join(found) or 'ok'}")
        bad += [f"oldfile {value}: {f}" for f in found]
    return bad


# name -> (the least lists with a mark in the twin with the crosshair, marks at which that twin's picture has the mark, pictures kept)
# Only the boss room has a sight to turn off. In town (shop, pages: the gate's card) the run with the crosshair on has no sight either,
# also after a look that turns him (0 of 5425 lists; why the game shows none there was not traced: the aim code is untouched by this
# option), and in the demo and at GAME OVER nobody plays: there both twins have to be without a mark, and the same game.
PLACES = {"boss": (100, ("f1", "f3", "f5"), ("fight", "f3", "start", "save")), "shop": (0, (), ("talk", "c")),
          "pages": (0, (), ("special", "weapons", "controls", "aim")), "demo": (0, (), ("d2", "menu")), "over": (0, (), ("over", "list"))}
FIGHT = 6301


def fight(seed, keys):
    """A fight with the mouse: turns, shots, the lock-on button, walking, jumps, quick turns and the special weapon's button, a mark every eighth."""
    rng, words = random.Random(seed), ["*look:60,0 .6"]
    for i in range(48):
        kind = rng.random()
        if kind < .22:
            words.append(f"*look:{rng.choice([-1, 1]) * rng.randint(1, 260)},{rng.randint(-70, 70)} .{rng.randint(2, 12)}")
        elif kind < .38:
            words.append(f"*down .{rng.randint(2, 30)} *look:{rng.randint(-90, 90)},{rng.randint(-20, 20)} .{rng.randint(2, 10)} *up .{rng.randint(2, 12)}")
        elif kind < .52:
            words.append(f"+{'+'.join(rng.sample(['W', 'A', 'S', 'D'], rng.choice([1, 1, 2])))} .{rng.randint(4, 40)} - .{rng.randint(2, 8)}")
        elif kind < .60:
            words.append(f"Space:{rng.randint(2, 12)}")
        elif kind < .72:
            words.append(f"*mb:3:1 .{rng.randint(6, 40)} *look:{rng.randint(-120, 120)},{rng.randint(-30, 30)} .{rng.randint(4, 20)} *mb:3:0 .{rng.randint(2, 10)}")
        elif kind < .86:
            words.append(f"{keys['L2']}:{rng.randint(2, 8)} .{rng.randint(6, 24)}")         # the quick turn
        else:
            words.append(f"{keys['TRI']}:{rng.randint(2, 20)} .{rng.randint(6, 24)}")       # the special weapon
        if i % 8 == 7:
            words.append(f"*look:{rng.randint(20, 90)},0 .6 =f{i // 8} !f{i // 8}")
    return " ".join(words) + " - "


def places(folder, program, seed=FIGHT):
    """The start test's own places and cards, each played twice by a new player (scheme 2.0, the mouse): the crosshair on and off."""
    psg, live = setup()
    keys, jobs = psg.KEYS["on"], []
    for name in PLACES:
        maker, text = psg.PLACES[name]
        script = re.sub(r"\[\[(.*?)\]\]", r"\1", text.format(**keys))
        for at, more in (("boss", ("=fight !fight ", fight(seed, keys))), ("pages", ("=play !play ", "*look:120,0 .6 =aim !aim "))):
            if name == at:
                if script.count(more[0]) != 1:
                    return [f"places {name}: the start test's script has no `{more[0].strip()}` any more"]
                script = script.replace(more[0], more[0] + more[1])
        jobs.append((name, maker(folder) if maker else None, script))

    def one(job):
        name, card, script = job
        runs = {}
        for mode in ("on", "off"):
            home, options = folder / f"place-{name}-{mode}", []
            home.mkdir(parents=True)
            if card is not None:
                shutil.copy(card, home / "card.mcd")
                options = ["--card1", str(home / "card.mcd")]
            runs[mode] = live.play(program, home, script, *options, "--option", f"controls.crosshair={mode}", shots=folder / f"shots-place-{name}-{mode}", new=True,
                                   timeout=2400, more={"LIVE_TWIN": "1"})
            (folder / f"place-{name}-{mode}.txt").write_text(runs[mode].text + runs[mode].errors)
        return job, runs

    bad = []
    with ThreadPoolExecutor(3) as pool:
        for (name, card, script), runs in pool.map(one, jobs):
            aims, seen, pictures = PLACES[name]
            on, off = runs["on"], runs["off"]
            found = [f"{mode}: {f}" for mode in runs for f in psg.faults(runs[mode], script, folder / f"shots-place-{name}-{mode}")]
            found += twin_faults(on, off, passes=300, aims=aims)
            found += [f"mark {n}, crosshair on: the picture has {on.marks[n].get('sight')} aiming marks" for n in seen if n in on.marks and on.marks[n].get("sight") != "1"]
            found += [f"mark {n}, crosshair off: the picture has {off.marks[n].get('sight')} aiming marks" for n in off.marks if off.marks[n].get("sight") != "0"]
            print(f"== place {name}{f' (fight {seed})' if name == 'boss' else ''}: {len(twins(on.text))} passes with the crosshair, {len(twins(off.text))} without; "
                  f"lists/with a time/with a mark/too long: on {counted(on)}, off {counted(off)}; {'; '.join(found) or 'the same game'}")
            print("   mark:main state/stage/fire/aiming marks with the crosshair: " + " ".join(f"{n}:{m.get('main')}/{m.get('stage')}/{m.get('fire')}/{m.get('sight')}" for n, m in on.marks.items()))
            print(f"   times away: {script.count('*away:')}, told {len(live.away(on))} and {len(live.away(off))}")
            for mode in ("on", "off"):
                keep(folder / f"shots-place-{name}-{mode}", folder / "look", f"place-{name}-crosshair-{mode}", pictures)
            bad += [f"place {name}: {f}" for f in found]
    return bad


PARTS = {"menus": menus, "ending": ending, "twin": twin, "pages": pages, "oldfile": oldfile, "places": places}


def main(folder, *names):
    folder = Path(folder).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    _, live = setup()
    program = live.build(folder)
    bad = []
    for name in names or list(PARTS):
        part, _, rest = name.partition(":")
        found = PARTS[part](folder, program, *map(int, rest.split(":"))) if rest else PARTS[part](folder, program)
        print(f"menu_tidy: {name} {'ok' if not found else 'NOT OK'}", flush=True)
        bad += found
    if bad:
        sys.exit("menu_tidy: NOT DONE:\n  " + "\n  ".join(bad))
    print("menu_tidy: every part as it has to be", flush=True)


if __name__ == "__main__":
    main(*sys.argv[1:])
