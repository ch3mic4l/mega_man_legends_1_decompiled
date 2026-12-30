"""The mask for what has no motion data in the game (tools/pc/reactive_play.sh, a disposable GPU job). No picture leaves the job.

    reactive_play.py [GROUP ...]        the groups of velocity_play.GROUPS and `window` (none given: all of them), each a process of
                                        its own, SIDE at a time; a group's lines are printed when it ends
    reactive_play.py --stretch GROUP effect|figure FIRST LAST      those 36 passes alone with the moving sample point, replayed and
                                        shown (pc_reactive_upscale's variants of the mask); no verdict, no PASS line

The twin definition: two runs with the same presses are twins when every pass has the same display area, the same 2 MB of RAM and
the same colour in the display area, and the run the same sound and the same chain of RAM hashes. BASE against the tip with the
switch off also: the same memory taken by the renderer and the same number of draw calls after every pass. The first pass that differs is
printed. Then two stretches of the route are upscaled with and without the mask, against the same passes drawn at 4x: first drawn
with the moving sample point (RV_JITTER, tests/vk_reactive_capture.h), as a temporal upscaler will have them, and judged; then
with the points standing, shown only. Each group's lines are also kept as $GAME_WORK/reactive-groups/GROUP.log when it ends, so a
job that is cut off loses only the groups still running.

Three situations more (m7-reactive20afix1). A jump: the group `weapons` presses CROSS at pass 5810, and the height the game keeps
for the player must leave the ground and come back (jitter_play.jump). Quitting: the window is run twice more to the START menu's
"Quit game" and Yes, so the program ends inside the question, by the player's own way; a third run answers No and must be told
apart. A movie: no pass of any run shows a 24-bit picture (the game has no movie: its only one is the logo program's, which the
PC game does not run), and the column is checked on every run."""
import os
import re
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import jitter_play as jp
import velocity_play as v
from velocity_play import reject, require

FIELDS = ("pass", "x", "y", "width", "height", "movie", "blank", "RAM", "colour", "memory", "draws")
WITH_BASE = ("played", "boss", "weapons")
REPLAYED = ("scene", "boss")
SIDE = 6
STRETCH = 36        # passes replayed: reactive_upscale's FRAMES
JUMP = {"spec": "pass:5810", "button": "CROSS", "hold": 18}     # in the first weapon's stretch, before its presses (jitter_play.play)
# the window's way out: Up twice in the START menu (the cursor on "Quit game"), then OK; passes after swg.PAUSE
QUIT_KEYS = ((50, "Up", 1), (54, "Up", 0), (70, "Up", 1), (74, "Up", 0), (90, "Z", 1))
# inside the question (the stop is the question's n-th reading of the buttons): OK let go, Right (Yes), OK
YES = ((2, "Z", 0), (4, "Right", 1), (6, "Right", 0), (8, "Z", 1))
NO = ((2, "Z", 0), (8, "Z", 1))                 # the game goes on: OK is let go at a pass (NO_AFTER)
NO_AFTER = (99, "Z", 0)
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


def no_movie(rows, what):
    """No pass shows a 24-bit picture. With one the capture keeps no colour for the replay and the masks have nothing to say."""
    shown = [r[0] for r in rows if r[FIELDS.index("movie")] != "0"]
    require(not shown, f"{what}: a 24-bit picture (a movie) at pass {shown[:1]}, {len(shown)} passes: nothing here was made for one")
    return len(rows)


def jumped(text, what):
    """The jump of the group `weapons`: the lines `jump PASS ACTION HEIGHT` of the passes 5700..6120 hold a take-off and a landing."""
    samples = [(int(p), int(a), int(y)) for p, a, y in (line.split()[1:] for line in text.splitlines() if line.startswith("jump "))]
    require(samples, f"{what}: no jump line")
    jp.jump(samples)
    return samples


def quit_run(states, text, end, yes):
    """A window run that was sent to "Quit game": the passes it had. The START menu was up when the passes stopped, the question
    read the buttons, and with `yes` the program then ended by its own words before `end`; without, it went on to the end."""
    last = max(states)
    stops = [int(line.split()[1]) for line in text.splitlines() if line.startswith("question-stops ")]
    require(stops and stops[0] >= 8, f"the Quit question was never asked ({stops} readings of its buttons)")
    closed = text.count("pc_game: window closed")
    if yes:
        require(closed == 1 and last < end - 2, f"the game did not end by the question: {closed} closing lines, {last} passes of {end}")
        require(states[last][0] == 4, f"the game's last pass {last} is in main state {states[last][0]}, not in the START menu (4)")
    else:
        require(closed == 0 and last >= end - 2, f"the answer No ended the game: {closed} closing lines, {last} passes of {end}")
    return last, stops[0]


def shifts(text, ref, first, last):
    """The J lines of the passes first..last of a run with the moving sample point: every picture was begun for the place it is
    shown at, with another shift than the pass before unless it begins anew (reset: a cut starts the shifts again,
    src/pc/features/upscale/jitter.h; pc_reactive_upscale's shifts_wrong has the same rule), and its colour is not the standing
    run's (ref: that run's R rows) in most passes."""
    lines = {int(row[1]): row[2:] for row in (line.split() for line in text.splitlines() if line.startswith("J ")) if len(row) == 7}
    got, anew = [], 0
    for p in range(first, last+1):
        require(p in lines, f"pass {p}: no J line")
        begun, x, y, reset, cuts = lines[p]
        require(begun == "1", f"pass {p}: its picture was not begun with a shift")
        require(abs(float(x)) <= .5 and abs(float(y)) <= .5 and (float(x), float(y)) != (0, 0), f"pass {p}: shift {x} {y}")
        require(reset in ("0", "1") and (reset == "1") == (cuts != "0"), f"pass {p}: reset {reset} with cuts {cuts}")
        if got and got[-1] == (float(x), float(y)) and reset == "0":     # a picture that begins anew (a cut) starts the shifts again
            raise ValueError(f"passes {first}..{last}: the shifts repeat: pass {p} has the shift {x} {y} of the pass before and does not begin anew")
        anew += reset == "1" and p > first
        got.append((float(x), float(y)))
    require(len(set(got)) >= 8, f"passes {first}..{last}: the shifts repeat: {len(set(got))} different ones, {got[:10]}")
    if ref is None:     # a stretch alone (play's `only`): there is no standing run to hold it against
        return f"{len(got)} passes, {len(set(got))} different shifts, {anew} begin anew, not held against a standing run"
    rows = [line.split()[1:] for line in text.splitlines() if line.startswith("R ")]
    moved = sum(rows[p-1][8] != ref[p-1][8] for p in range(first, last+1))
    require(2*moved > last-first+1, f"passes {first}..{last}: the picture is the standing run's in all but {moved} passes")
    return f"{len(got)} passes, {len(set(got))} different shifts, {anew} begin anew, the picture another than the standing run's in {moved}"


def stretch(rows, column):
    """the last pass of the STRETCH consecutive passes in which column (moving pixels) is largest over the last ten"""
    best = (0, 0)
    for last in rows:
        span = range(last-STRETCH+1, last+1)
        if all(p in rows and (p == span[0] or not rows[p][1]) for p in span) and len({sum(rows[p][2:9]) for p in span}) == 1:
            best = max(best, (min(rows[p][column] for p in span[-10:]), last))
    return best


def sheets(folder):
    """The replay's pictures of the last pass (REACTIVE_SHEET: P6 files in `folder`) as PNG in the job's private folder; how many."""
    made = 0
    for ppm in sorted(Path(folder).glob("*.ppm")):
        data = ppm.read_bytes()
        head = data.split(b"\n", 3)
        require(len(head) == 4 and head[0] == b"P6" and head[2] == b"255", f"{ppm.name} is no P6 picture")
        w, h = map(int, head[1].split())
        require(len(head[3]) == 3*w*h, f"{ppm.name}: {len(head[3])} bytes for {w}x{h}")
        dest = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"] / f"reactive-{ppm.stem}.png"
        v.sp.write_png(dest, w, h, head[3])
        print(f"sheet   {dest} ({w}x{h}: above the pass at 4x, upscaled without the mask, with it; below the places and how far each is off)")
        made += 1
    return made


def stretches_done(ended):
    """ended: one reason for each stretch whose replay with the moving sample point failed. A failed stretch does not keep the
    other one from being judged and printed, and the group still fails with every reason."""
    require(not ended, "; ".join(ended))


def play(label, floors, replay, only=None):
    """only: (what, first, last): nothing but that stretch drawn with the moving sample point and replayed, for looking at a mask;
    no twin of the whole run is made, so it is no verdict on the group."""
    base, tip, ms, presses, opts, windows, plan, at, states, end, frames = v.prepare(label, 1907)
    require(ms, f"no moments for {label}")
    passes = frames + 1
    if label == "weapons":
        require(at[min(at)] == 5700 and v.W_CHANGE == 420, f"the first weapon's stretch moved: {at}")
        presses = presses + [JUMP]

    def game(program, name, reactive, n=2, velocity=True, dump=None, version=0, moving=False):
        until = dump[1] + 1 if dump else frames     # a dump ends early: the moments' pictures are the full run's
        os.environ.update(RV_MODE="1", MML_VK_REACTIVE=str(int(reactive)), RV_TABLE=str(version), MML_VK_DEPTH=str(int(velocity)))
        for key in ("RV_DUMP", "RV_FILE", "RV_JITTER", "RV_JUMP"):
            os.environ.pop(key, None)
        if label == "weapons" and program == tip:
            os.environ["RV_JUMP"] = "1"
        if moving:
            os.environ["RV_JITTER"] = "1"
        if dump:
            os.environ.update(RV_DUMP=f"{dump[0]}-{dump[1]}", RV_FILE=str(dump[2]))
        one = v.run(program, label, name, n, True, [] if dump else ms, presses, opts, until, velocity=velocity, capture="s", start=end, weapons=plan, states=states)
        print(one.line())
        require(one.ok, one.text[-1500:])
        require(not v.sp.judge_vulkan(one, [n]), v.sp.judge_vulkan(one, [n]))
        one.rows = table(one.text, until + 1)
        no_movie(one.rows, f"{label} {name}")
        return one

    def judge(ref, one, fields, what):
        errors, lines = v.sp.judge_definition(ref, one)
        print(*lines, sep="\n")
        require(not errors, errors)
        require(ref.states == one.states, f"{what}: state lines differ")
        twins(ref.rows, one.rows, fields, what)
        print(f"twin    {label} {what}: {passes} passes, equal in {' '.join(fields[1:])}; at the end memory {one.rows[-1][9]} draws {one.rows[-1][10]}")

    if only:
        what, first, last = only
        require(last - first + 1 == STRETCH and 2 < first and last < frames, f"a stretch of {STRETCH} passes inside the run, not {first}..{last}")
        with tempfile.TemporaryDirectory(dir=v.PC) as folder:
            files = [Path(folder)/name for name in ("move0", "move1", "high")]
            for version in (0, 1):
                one = game(tip, f"move{version}", True, dump=(first, last, files[version]), version=version, moving=True)
                marks(one.text, last+2, floors[version])
                print(f"shifts  {label} {what} {version}: {shifts(one.text, None, first, last)}")
            game(tip, "high", False, n=4, dump=(first, last, files[2]))
            moved = subprocess.run([v.PC/"pc_reactive_upscale", "replay", f"{label}-{what}", "moving", *files], env={**os.environ, "REACTIVE_SHEET": folder})
            require(sheets(folder) == 2 or moved.returncode, "a replay that ended well made no sheet of each version")
        print(f"stretch {label} {what} {first}..{last} alone: the replay ended with {moved.returncode}; shown, no verdict on the group")
        return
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
    print(f"movie   {label}: no pass of {no_movie(on.rows, label)} shows a 24-bit picture, off and on")
    if label == "played":
        bad = [r.copy() for r in on.rows]
        bad[40][5] = "1"
        reject(lambda: no_movie(bad, "planted"), "a 24-bit picture (a movie) at pass ['41'], 1 passes")
    if label == "weapons":
        for one in (off, on):
            samples = jumped(one.text, f"{label} {one.name}")
        require(jumped(off.text, "off") == samples, "the jump differs between off and on")
        reject(lambda: jumped(off.text.replace("\njump ", "\nJump "), "planted"), "no jump line")
        reject(lambda: jp.jump([(p, a, samples[110][2]) for p, a, y in samples]), "no takeoff")
        reject(lambda: jp.jump([(p, a, y if p <= 5810 else -50000) for p, a, y in samples]), "no landing")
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
    ended = []      # a stretch whose moving replay failed does not keep the other stretch from being judged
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
            moved = subprocess.run([v.PC/"pc_reactive_upscale", "replay", f"{label}-{what}", "moving", *files[:3]], env={**os.environ, "REACTIVE_SHEET": folder})
            require(sheets(folder) == 2 or moved.returncode, "a replay that ended well made no sheet of each version")
            for version in (0, 1):
                one = game(tip, f"dump{version}", True, dump=(first, last, files[3+version]), version=version)
                twins(on.rows[:last+2], one.rows, FIELDS[:9], "on and its dump")
                marks(one.text, last+2, floors[version])
            subprocess.run([v.PC/"pc_reactive_upscale", "replay", f"{label}-{what}", "still", *files[3:], files[2]], check=True)
            if moved.returncode:
                ended.append(f"{label} {what}: the replay with the moving sample point ended with {moved.returncode}")
                print("FAIL", ended[-1])
                continue
            print(f"replayed {what}")
    stretches_done(ended)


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
    print(f"movie   window: no pass of {no_movie(rows, 'window off')} and {no_movie(more, 'window on')} shows a 24-bit picture")
    quitting(swg)


def quitting(swg):
    """The player quits with the masks made on every pass: START, "Quit game", Yes. Off and on must be twins up to the last pass
    and end there; the run that answers No is the planted fault of the check that the game ended by the question."""
    keys = [e for e in swg.events() if e[0] < swg.RESUME] + [(swg.PAUSE + after, "key", name, down) for after, name, down in QUIT_KEYS]
    got = {}
    with tempfile.TemporaryDirectory(dir=v.PC) as folder:
        for name, answer in (("quit-off", YES), ("quit-on", YES), ("quit-no", NO)):
            os.environ["MML_VK_REACTIVE"] = str(int(name != "quit-off"))
            late = [(swg.PAUSE + NO_AFTER[0], "key", *NO_AFTER[1:])] if answer is NO else []
            run = swg.game(Path(folder).resolve(), name, [], sorted(keys + late), question=[list(k) for k in answer])
            elsewhere = v.sp.game_run.gpu_run.check_run(run[2], ["--window", "--renderer", "vulkan"], f"window {name}")
            require(elsewhere is None, elsewhere)
            got[name] = run
    (_, a, text, _), (_, b, other, _), (_, c, third, _) = got["quit-off"], got["quit-on"], got["quit-no"]
    last, stops = quit_run(a, text, swg.END, True)
    require(quit_run(b, other, swg.END, True) == (last, stops) and a == b, "the quitting runs differ in their passes, states or question")
    had = sum(line.startswith("R ") for line in text.splitlines())      # the capture's passes: the question came within one
    require(abs(had - last) <= 1, f"the capture had {had} passes, the game {last}")
    rows, more = table(text, had), table(other, had)
    twins(rows, more, FIELDS[:9], "quit off and on")
    marks(other, had, limits[0])
    no_movie(rows, "quit off")
    print(f"twin    window quit: the START menu from pass {min(p for p in a if a[p][0] == 4)}, the question read the buttons {stops} times, "
          f"Yes: `pc_game: window closed` after pass {last} of {swg.END}, exit 0; {len(rows)} passes equal in {' '.join(FIELDS[1:9])}, a mask line on each")
    reject(lambda: quit_run(c, third, swg.END, True), "the game did not end by the question")
    went, _ = quit_run(c, third, swg.END, False)
    reject(lambda: quit_run(a, text.replace("question-stops", "stops"), swg.END, True), "was never asked")
    print(f"planted fault (the answer No): the run went on to pass {went}")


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


# Which replayed stretches the replay asks its shift rule in (reactive_upscale.cpp, shift_rule: pixels at rest with a known vector
# are its ground). Written down from card runs, not taken from the replay: the boss's effect stretch has 377,310 such pixels a
# pass, the scripted scene's stretches none (MJS 261229-170213-183e05). A stretch that answers otherwise fails its group.
# The boss's figure stretch is the one with the most changing pixels that have NO vector. It was the passes 5563..5598 (MJS
# 261227-114513-c11afa, "asked"); every changing pixel there has a vector now (none left: MJS 261229-200612-188260), so the
# choice falls on 4503..4538, the scripted entrance, where no pixel has a record: "no ground", as in the scene group.
GROUND = {("scene", "effect"): "no ground", ("scene", "figure"): "no ground", ("boss", "effect"): "asked", ("boss", "figure"): "no ground"}
SHIFT_LINE = re.compile(r"^(\w+)-(effect|figure) +(2\.3|3\.1) shift: (.+)$", re.M)


def shifts_asked(name, text):
    """The replay's `shift:` lines of one group against GROUND: one for each version of each stretch, each with the listed answer."""
    got = {}
    for label, what, version, answer in SHIFT_LINE.findall(text):
        require((label, what, version) not in got, f"{label} {what} {version}: two shift lines")
        got[label, what, version] = answer
    want = {(label, what, version): answer for (label, what), answer in GROUND.items() if label == name for version in ("2.3", "3.1")}
    require(got == want, f"{name}: the shift rule answered {sorted(got.items())}, expected {sorted(want.items())}")


def verdict(asked, everything, ended):
    """ended: group -> (exit status, its text). Every group asked for ended well with its own last line, its replays asked the
    shift rule where GROUND says, and all of them together replayed a stretch of each kind."""
    bad = [name for name in asked if name not in ended or ended[name][0] or f"\ngroup {name}: PASS\n" not in "\n" + ended[name][1]]
    require(not bad, f"failed groups {bad}")
    for name in asked:
        shifts_asked(name, ended[name][1])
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
    if sys.argv[1:2] == ["--stretch"]:      # --stretch GROUP effect|figure FIRST LAST: that stretch alone, shown (never a PASS line)
        require(len(sys.argv) == 6 and sys.argv[2] in v.GROUPS and sys.argv[3] in ("effect", "figure"), "--stretch GROUP effect|figure FIRST LAST")
        limits = floors_of()
        play(sys.argv[2], limits, (), (sys.argv[3], int(sys.argv[4]), int(sys.argv[5])))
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
