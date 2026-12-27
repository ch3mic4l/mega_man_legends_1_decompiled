"""The mask for what has no motion data in the game (tools/pc/reactive_play.sh, a disposable GPU job). No picture leaves the job.

    reactive_play.py [GROUP ...]        the groups of velocity_play.GROUPS and `window` (none given: all of them), each a process of
                                        its own, SIDE at a time; a group's lines are printed when it ends

The twin definition: two runs with the same presses are twins when every pass has the same display area, the same 2 MB of RAM and
the same colour in the display area, and the run the same sound and the same chain of RAM hashes. BASE against the tip with the
switch off also: the same memory taken by the renderer and the same number of draw calls after every pass. The first pass that differs is
printed. Then two stretches of the route are upscaled with and without the mask, against the same passes drawn at 4x: first drawn
with the moving sample point (RV_JITTER, tests/vk_reactive_capture.h), as a temporal upscaler will have them, and judged; then
with the points standing, shown only. Each group's lines are also kept as $GAME_WORK/reactive-groups/GROUP.log when it ends, so a
job that is cut off loses only the groups still running."""
import os
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import velocity_play as v
from velocity_play import reject, require

FIELDS = ("pass", "x", "y", "width", "height", "movie", "blank", "RAM", "colour", "memory", "draws")
WITH_BASE = ("played", "boss", "weapons")
REPLAYED = ("scene", "boss")
SIDE = 6
STRETCH = 36        # passes replayed: reactive_upscale's FRAMES
CLASSES = v.CLASSES
stages = defaultdict(Counter)


def table(text, passes):
    rows = [line.split()[1:] for line in text.splitlines() if line.startswith("R ")]
    require(len(rows) == passes > 0, f"R lines: {len(rows)}, expected {passes}")
    for i, row in enumerate(rows, 1):
        require(len(row) == len(FIELDS) and row[0] == str(i), f"R line {i} is not pass {i}")
    return rows


def twins(a, b, fields, what):
    require(len(a) == len(b) > 0, f"{what}: {len(a)} passes against {len(b)}")
    for x, y in zip(a, b):
        for i, name in enumerate(FIELDS):
            require(name not in fields or x[i] == y[i], f"{what}: {name} differs first at pass {x[0]}")


def marks(text, passes, floors):
    """pass -> the numbers of its M line; every pass has one, and no pixel without a vector lies below its floor."""
    out = {}
    lines = [line.split()[1:] for line in text.splitlines() if line.startswith("M ")]
    require(len(lines) == passes > 0, f"M lines: {len(lines)}, expected {passes}")
    for i, row in enumerate(lines, 1):
        require(row[0] == str(i) and (row[1:] == ["none"] or len(row) == 17), f"M line {i} is not pass {i}")
        if row[1:] == ["none"]:
            continue
        numbers = [int(x) for x in row[1:]]
        for low, floor, name in zip(numbers[13:15], floors, ("reactive", "transparency")):
            require(low >= floor, f"pass {i}: {name} {low} below {floor} on a pixel without a vector")
        out[i] = numbers
    require(out, "no pass with a mask")
    return out


def shifts(text, ref, first, last):
    """The J lines of the passes first..last of a run with the moving sample point: every picture was begun for the place it is
    shown at, with its own shift, and its colour is not the standing run's (ref: that run's R rows) in most passes."""
    lines = {int(row[1]): row[2:] for row in (line.split() for line in text.splitlines() if line.startswith("J ")) if len(row) == 7}
    got = []
    for p in range(first, last+1):
        require(p in lines, f"pass {p}: no J line")
        begun, x, y, reset, cuts = lines[p]
        require(begun == "1", f"pass {p}: its picture was not begun with a shift")
        require(abs(float(x)) <= .5 and abs(float(y)) <= .5 and (float(x), float(y)) != (0, 0), f"pass {p}: shift {x} {y}")
        got.append((float(x), float(y)))
    require(all(a != b for a, b in zip(got, got[1:])) and len(set(got)) >= 8, f"passes {first}..{last}: the shifts repeat: {got[:10]}")
    rows = [line.split()[1:] for line in text.splitlines() if line.startswith("R ")]
    moved = sum(rows[p-1][8] != ref[p-1][8] for p in range(first, last+1))
    require(2*moved > last-first+1, f"passes {first}..{last}: the picture is the standing run's in all but {moved} passes")
    return f"{len(got)} passes, {len(set(got))} different shifts, the picture another than the standing run's in {moved}"


def stretch(rows, column):
    """the last pass of the STRETCH consecutive passes in which column (moving pixels) is largest over the last ten"""
    best = (0, 0)
    for last in rows:
        span = range(last-STRETCH+1, last+1)
        if all(p in rows and (p == span[0] or not rows[p][1]) for p in span) and len({sum(rows[p][2:9]) for p in span}) == 1:
            best = max(best, (min(rows[p][column] for p in span[-10:]), last))
    return best


def play(label, floors, replay):
    base, tip, ms, presses, opts, windows, plan, at, states, end, frames = v.prepare(label, 1907)
    require(ms, f"no moments for {label}")
    passes = frames + 1

    def game(program, name, reactive, n=2, velocity=True, dump=None, version=0, moving=False):
        until = dump[1] + 1 if dump else frames     # a dump ends early: the moments' pictures are the full run's
        os.environ.update(RV_MODE="1", MML_VK_REACTIVE=str(int(reactive)), RV_TABLE=str(version), MML_VK_DEPTH=str(int(velocity)))
        for key in ("RV_DUMP", "RV_FILE", "RV_JITTER"):
            os.environ.pop(key, None)
        if moving:
            os.environ["RV_JITTER"] = "1"
        if dump:
            os.environ.update(RV_DUMP=f"{dump[0]}-{dump[1]}", RV_FILE=str(dump[2]))
        one = v.run(program, label, name, n, True, [] if dump else ms, presses, opts, until, velocity=velocity, capture="s", start=end, weapons=plan, states=states)
        print(one.line())
        require(one.ok, one.text[-1500:])
        require(not v.sp.judge_vulkan(one, [n]), v.sp.judge_vulkan(one, [n]))
        one.rows = table(one.text, until + 1)
        return one

    def judge(ref, one, fields, what):
        errors, lines = v.sp.judge_definition(ref, one)
        print(*lines, sep="\n")
        require(not errors, errors)
        require(ref.states == one.states, f"{what}: state lines differ")
        twins(ref.rows, one.rows, fields, what)
        print(f"twin    {label} {what}: {passes} passes, equal in {' '.join(fields[1:])}; at the end memory {one.rows[-1][9]} draws {one.rows[-1][10]}")

    off = game(tip, "off", False)
    if label in WITH_BASE:
        judge(game(base, "base", False), off, FIELDS, "BASE and off")
        require(int(off.rows[-1][9]) and int(off.rows[-1][10]), "nothing was drawn")
        for i, name in enumerate(FIELDS[7:], 7):
            bad = [r.copy() for r in off.rows]
            bad[-1][i] += "1"
            reject(lambda: twins(off.rows, bad, FIELDS, "planted"), f"{name} differs first at pass {passes}")
        reject(lambda: table(off.text.partition("\nR 9 ")[0], passes), "R lines")
    if label == "played":
        judge(game(base, "base-plain", False, velocity=False), game(tip, "off-plain", False, velocity=False), FIELDS, "BASE and off, no velocity picture")
    on = game(tip, "on", True)
    judge(off, on, FIELDS[:9], "off and on")
    rows = marks(on.text, passes, floors[0])
    if label == "played":
        reject(lambda: marks(on.text, passes, (256, 0)), "below 256")
        reject(lambda: marks(on.text.replace("\nM 9 ", "\nM 8 ", 1), passes, floors[0]), "is not pass 9")
    for r in rows.values():
        s = stages[r[0]]
        s.update(passes=1, us=r[15], semi=r[9], moved=r[10], lost=r[11], marked=r[12])
        s.update({name: count for name, count in zip(CLASSES, r[2:9])})
    for m in ms:
        require(on.picture(m["name"]) is not None, f"missing {m['name']}")
    print("moments", label, *(m["name"] for m in ms))
    for name, w in windows.items():
        issues, lines = v.sc.judge_needs(name, w, on.states, presses, None, 0) if w["needs"] else ([], [])
        require(not issues, issues)
        print("situation", label, name, w["first"], w["last"], *lines)
        if name in v.FIRED.get(label, {}):
            print(v.judge_fired(on.text, name, w["first"], w["last"], *v.FIRED[label][name]))
    if plan:
        print(*v.judge_weapons(on.text, at), sep="\n")
    if label not in replay:
        return
    for what, column in (("effect", 10), ("figure", 11)):
        moving, last = stretch(rows, column)
        print(f"stretch {label} {what}: passes {last-STRETCH+1}..{last}, at least {moving} moving pixels a pass in the last ten")
        if moving < 300:
            print(f"stretch {label} {what}: too little moves, not replayed")
            continue
        first = last-STRETCH+1
        with tempfile.TemporaryDirectory(dir=v.PC) as folder:
            files = [Path(folder)/name for name in ("move0", "move1", "high", "low0", "low1")]
            for version in (0, 1):      # the deciding run first: the moving sample point
                one = game(tip, f"move{version}", True, dump=(first, last, files[version]), version=version, moving=True)
                twins(on.rows[:last+2], one.rows, FIELDS[:8], "on and its dump with the moving sample point")
                marks(one.text, last+2, floors[version])
                print(f"shifts  {label} {what} {version}: {shifts(one.text, on.rows, first, last)}")
                if version == 0:
                    reject(lambda: shifts(one.text.replace(f"\nJ {last} 1 ", f"\nJ {last} 0 "), on.rows, first, last), "was not begun")
                    reject(lambda: shifts(one.text, one.rows, first, last), "is the standing run's")
                    reject(lambda: shifts(on.text, on.rows, first, last), "no J line")
            high = game(tip, "high", False, n=4, dump=(first, last, files[2]))
            twins(on.rows[:last+2], high.rows, FIELDS[:8], "2x and 4x")
            moved = subprocess.run([v.PC/"pc_reactive_upscale", "replay", f"{label}-{what}", "moving", *files[:3]])
            for version in (0, 1):
                one = game(tip, f"dump{version}", True, dump=(first, last, files[3+version]), version=version)
                twins(on.rows[:last+2], one.rows, FIELDS[:9], "on and its dump")
                marks(one.text, last+2, floors[version])
            subprocess.run([v.PC/"pc_reactive_upscale", "replay", f"{label}-{what}", "still", *files[3:], files[2]], check=True)
            require(moved.returncode == 0, f"{label} {what}: the replay with the moving sample point ended with {moved.returncode}")
            print(f"replayed {what}")


def window():
    import steady_window_game as swg
    swg.SCALE = 2
    os.environ.pop("P6_WEAPONS", None)
    os.environ.update(RV_MODE="1", RV_TABLE="0", MML_VK_DEPTH="1", MML_VK_VELOCITY="1")
    got = []
    with tempfile.TemporaryDirectory(dir=v.PC) as folder:
        for name in ("off", "on"):
            os.environ["MML_VK_REACTIVE"] = str(int(name == "on"))
            wav = Path(folder).resolve()/(name + ".wav")
            run = swg.game(Path(folder).resolve(), name, ["--audio-wav", str(wav)], swg.events())
            require(not swg.faults_of(run[1]), swg.faults_of(run[1]))
            elsewhere = v.sp.game_run.gpu_run.check_run(run[2], ["--window", "--renderer", "vulkan"], f"window {name}")
            require(elsewhere is None, elsewhere)
            got.append((run, v.sound_of(wav), table(run[2], swg.END+1)))
    (a, sound, rows), (b, other, more) = got
    require(all(a[k] == b[k] for k in (0, 1, 3)), "the window's pads, states or RAM changed")
    twins(rows, more, FIELDS[:9], "window off and on")
    marks(b[2], swg.END+1, limits[0])
    print(v.window_sound(sound, other))
    print(f"twin    window: {len(rows)} passes, the focus lost and back, equal in {' '.join(FIELDS[1:9])}")


def floors_of():
    text = subprocess.run([v.PC/"pc_reactive_upscale", "floors"], check=True, capture_output=True, text=True).stdout.split()
    require(len(text) == 4 and all(0 <= int(x) < 256 for x in text), f"floors {text}")
    require(all(max(map(int, text[k:k+2])) > 0 for k in (0, 2)), f"a version's masks may both be empty without a vector: {text}")
    return [tuple(map(int, text[:2])), tuple(map(int, text[2:]))]


def one_group(name):
    if name == "window":
        window()
        return
    play(name, limits, REPLAYED)
    for stage, s in sorted(stages.items()):
        total = sum(s[c] for c in CLASSES)
        print(f"share   {name} stage {stage}: {s['passes']} passes, the mask {s['us']/s['passes']:.0f} us a pass; of the pixels "
              + " ".join(f"{c} {s[c]/total:.2%}" for c in CLASSES)
              + f"; under semi-transparent {s['semi']/total:.2%} (changing {s['moved']/total:.2%}); without a record and changing {s['lost']/total:.2%}"
              + f"; known and marked {s['marked']/max(1, s['known']):.2%} of the known")


def verdict(asked, everything, ended):
    """ended: group -> (exit status, its text). Every group asked for ended well with its own last line, and all of them together
    replayed a stretch of each kind."""
    bad = [name for name in asked if name not in ended or ended[name][0] or f"\ngroup {name}: PASS\n" not in "\n" + ended[name][1]]
    require(not bad, f"failed groups {bad}")
    if everything:
        lines = [line for _, text in ended.values() for line in text.splitlines()]
        require(all(f"replayed {what}" in lines for what in ("effect", "figure")), "no replayed stretch of each kind")


if __name__ == "__main__":
    v.OUT.mkdir(exist_ok=True)
    if sys.argv[1:2] == ["--one"]:
        limits = floors_of()
        one_group(sys.argv[2])
        print(f"group {sys.argv[2]}: PASS")
        sys.exit(0)
    everyone = [*sorted(v.GROUPS, key=lambda g: g != "weapons"), "window"]      # the longest first
    names = sys.argv[1:] or everyone
    require(set(names) <= set(everyone), f"expected: {' '.join(everyone)}")

    def child(name):
        got = subprocess.run([sys.executable, "-u", __file__, "--one", name], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        print(got.stdout, end="", flush=True)
        if "GAME_WORK" in os.environ:       # kept beside the job: a job cut off later still has this group
            kept = Path(os.environ["GAME_WORK"])/"reactive-groups"
            kept.mkdir(exist_ok=True)
            (kept/f"{name}.log").write_text(f"exit {got.returncode}\n{got.stdout}")
        return name, (got.returncode, got.stdout)

    with ThreadPoolExecutor(SIDE) as pool:
        ended = dict(pool.map(child, names))
    verdict(names, names == everyone, ended)
    print("reactive-play: PASS", *names)
