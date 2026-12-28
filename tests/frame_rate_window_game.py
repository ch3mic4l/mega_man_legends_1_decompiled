"""60 FPS in a window that changes, loses the focus and is paused, and over a skipped scene, for an MJS game-data job, outside pytest
(`.venv/bin/python tests/frame_rate_window_game.py [window] [skip] [quit] [keys] [background]`, all five without a name; m7-pace60x20a, docs/design-2.0/interpolation.md, "N5 and N6 as built").

The game runs in a window (SDL's offscreen driver, the `high` renderer at 2x) under gdb, which at the top of named passes gives the window
another size, presses F11 (full screen on and off), takes and gives the focus and holds the OK key. Five parts:

  window   the way into the first ruin and a walk (a press script), then two sizes, full screen on and off, START (the pause) with a change of
           size in it, the focus lost and back. Every picture at 60 is held to three runs at 30, one in each size from the start.
  skip     START in the scene after the first ruin's boss (stage 00, scene 03) and OK held: "Skip cutscene" runs it fast; then the load
           of the next area, with Fast loading on, and the scene there. 60 against 30, every picture. The recorded way there needs the slow loads,
           so the player's row is set just before START and holds from the next load on. (Not the opening: there START is the game's own way out, with no prompt and no fast run.)
           The prompt comes, and its ring fills while OK is held, by the time and not by the pass: a finished pass at 60 has the prompt of its
           own vertical blank, one before 30 shows that pass. A run at 30 whose START and OK come one pass later has just that prompt over
           that pass; it is asked only about the passes from START to the last of the hold.
  quit     START, "Quit game", No; a walk; START, "Quit game", Yes: the program ends, its log whole. Every picture up to there.
  keys     no press script: real key events, so that the focus really takes the pad away (tests/steady_window_game.py's run and its judge of
           the walk, the standing still and the pause). Pads, states, positions and RAM at 60 are 30's. No hashes of the window there.
  background   "Pause in background" at 60, with FSR 1 off and on (m7-pace60join20a). THE DEFINITION: a run that is paused eight times is, vertical
           blank for vertical blank, the run that never was: game, sound, every picture and its place between the passes, the number of pictures
           in between and of their moved corners. No exception. The focus goes after a finished picture and after one in between; the picture
           the pause draws again must be the one that stood there. The same with the row switched between 30 and 60 on the way.
           With FSR 1 the game enlarges text by itself at 30 and not at 60 (features/steady_models.c, `layers`). So the pictures at 60 are
           held to a run at 30 whose renderer is kept from making the text layer, and a switched run to the one or the other by its row.

Planted faults: the window run judged without the runs of the other sizes, and with one picture of another vblank, must fail; so must the
skip judged without the run whose START and OK come later, without the rule for the fast run, and with a picture of the game in it.
So must a pause whose presenter has lost its picture (a run of its own: the pause then draws the small copy from memory).

On a card: the part `background` inside tools/pc/gpu_run.py, which gets every run's lines to judge. The windows are real there, and one that
opens takes the focus from the one before, whose game then pauses as it should: the runs that may pause have the screen for themselves.

Needs build/pc/pc_game (make pc-vk-game), the disc and gdb, which sends the events (this file is its script too).
"""
import hashlib
import json
import os
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

WALK, END = 740, 1300
UNASKED = "paused though this run did not ask for it: something else took the focus"
SIZES = ((640, 480), (900, 500))
OPTIONS = ["--option", "graphics.renderer=high", "--option", "graphics.resolution=2x"]
# passes; the player walks to and fro over all of it but the pause
CHANGES = [(780, "size", SIZES[1]), (840, "size", SIZES[0]), (880, "key", ("F11", 1)), (882, "key", ("F11", 0)), (940, "key", ("F11", 1)),
           (942, "key", ("F11", 0)), (980, "focus", "lost"), (1010, "focus", "gained"), (1090, "size", SIZES[1]), (1150, "size", SIZES[0]),
           (1220, "size", SIZES[1])]
PAUSE, RESUME = 1050, 1120
# the boss falls at pass 13773 and its scene runs: START, then OK held for 180 vertical blanks before the skip begins. The scene ends at pass
# 14752, the next area's begins at about 14827 (config/pc_play_kattelox.press; passes with the slow load)
SKIP_START, SKIP_OK, SKIP_FAST, SKIP_END = 13800, 13815, 13815 + 90, 15100


def way(last, route="config/pc_play_area2.press"):
    """The recorded way from the title into the first ruin (or another recorded way), up to pass `last`."""
    return [line for line in Path(route).read_text().splitlines() if line.startswith("pass:") and int(line[5:].split()[0]) < last]


def walk():
    # to and fro: a walk of about 40 passes ahead ends in a scene, which takes the pad and the pause away
    rows = [f"pass:{at} {('UP', 'DOWN', 'LEFT', 'RIGHT')[n % 4]},12" for n, at in enumerate(range(WALK, END - 20, 15)) if not PAUSE - 15 < at < RESUME + 10]
    return sorted([*rows, f"pass:{PAUSE} START,6", f"pass:{RESUME} START,6"], key=lambda row: int(row[5:].split()[0]))


def game(work, name, rate, presses, plan, end, options=(), more=None, closed=None):
    """One run: (rows and passes of its pace log, output, RAM hash file, sound, trace lines, faults).
    `closed`: the pass at which the player quits; the run ends there, before `end`, and leaves no RAM hash file."""
    import frame_rate_play as frp
    import game_run
    import gpu_run
    from vk_shadow import MAX_CHECKPOINTS     # fewer would end the run at the last one
    home = work / name
    home.mkdir()
    (home / "run.press").write_text("\n".join(presses) + "\n")
    (home / "plan.json").write_text(json.dumps(plan))
    files = {k: home / k for k in ("pace.log", "ramhash.json", "sound.wav")}
    command = ["build/pc/pc_game", "--frames", str(end), "--window", "--dump-shown", "--unpaced", "--trace-passes", "--ramhash", str(files["ramhash.json"]),
               "--checkpoints", str(MAX_CHECKPOINTS), "--audio-wav", str(files["sound.wav"]), "--pace-log", str(files["pace.log"]), *game_run.disc_args(None, []),
               *game_run.card_args([], "pc_framerate"), *OPTIONS, "--option", f"graphics.frame_rate={rate}", *options, "--press-file", str(home / "run.press")]
    env = {**os.environ, "SDL_VIDEO_DRIVER": "offscreen", "SDL_AUDIO_DRIVER": "dummy", "MML_PC_MISSING": "abort", "FRAME_RATE_PLAN": str(home / "plan.json"), **(more or {})}
    for gone in ("DISPLAY", "WAYLAND_DISPLAY", "SDL_VIDEODRIVER"):
        env.pop(gone, None)
    env = gpu_run.child_env(env, command)       # in a --gpu job the hidden screen of the card
    p = subprocess.run(["gdb-multiarch", "-nx", "-batch", "-x", __file__, "--args", *command], env=env, capture_output=True, text=True, timeout=3000)
    text = p.stdout + p.stderr
    assert p.returncode == 0 and ("pc_game: window closed" if closed else f"frames {end} reached") in text, (name, p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    assert (home / "plan.done").is_file(), (name, "not every event was sent", p.stdout[-1500:], p.stderr[-1500:])
    elsewhere = gpu_run.check_run(text, command[1:], name)
    rows, walks, bad, nothing = frp.read(files["pace.log"].read_text(), name)
    bad += [elsewhere] if elsewhere else []
    bad += [f"{name}: {line}" for line in text.splitlines() if line.endswith(UNASKED)]
    print("\n".join(frp.told(name, rows, walks, nothing)))
    import scale_play as sp
    passes, _, wrong = sp.pass_rows(text)
    assert (closed - 5 < len(passes) < closed + 20) if closed else len(passes) > end - 10, (name, len(passes))
    return dict(name=name, rows=rows, walks=walks, nothing=nothing, text=text, ram=b"" if closed else files["ramhash.json"].read_bytes(), sound=files["sound.wav"].read_bytes(),
                passes=passes, bad=bad + wrong, seen=json.loads((home / "plan.done").read_text()))


def same_game(low, high, compared=("passes", "ram", "sound")):
    faults = low["bad"] + high["bad"]
    for what in compared:
        equal = low[what] == high[what]
        print(f"{high['name']}: {what} {'equal' if equal else 'DIFFERENT'} to {low['name']}'s ({len(low[what])})")
        if not equal or not low[what]:
            faults.append(f"{high['name']}: {what} differ")
    return faults


def part_window(work):
    import frame_rate_play as frp
    presses, faults = way(WALK) + walk(), []
    fixed = [game(work, "30 640x480", 30, presses, [(2, "size", SIZES[0])], END), game(work, "30 900x500", 30, presses, [(2, "size", SIZES[1])], END),
             game(work, "30 full screen", 30, presses, [(2, "key", ("F11", 1)), (4, "key", ("F11", 0))], END)]
    changed = [game(work, f"{rate} changed", rate, presses, [(2, "size", SIZES[0])] + CHANGES, END) for rate in (30, 60)]
    for run in (*fixed[1:], *changed):
        faults += same_game(fixed[0], run)
    others = [run["rows"] for run in fixed[1:]]
    for run in changed:
        got = frp.judge(fixed[0]["rows"], run["rows"], run["name"], others)
        seen = [sum(r.window == at.get(r.clock) for r in run["rows"]) for at in ({r.clock: r.window for r in one["rows"]} for one in fixed)]
        print(f"window: {run['name']}: {len(run['rows'])} pictures, {len(got)} wrong; the game's own display in 640x480, 900x500, full screen: {seen}")
        faults += got[:12]
        if run is changed[0] and min(seen) < 100:
            faults.append(f"a size was hardly seen: {seen}")
    high = changed[1]
    count = {kind: sum(r.kind == kind for r in high["rows"]) for kind in ("blend", "full", "display")}
    # every change of the window lies between two pictures of 60 FPS, but for the two in the pause
    for at, what, how in CHANGES:
        near = [r for r in high["rows"] if r.known and at - 2 <= r.b <= at + 2]
        kinds = {r.kind for r in near}
        print(f"window: pass {at} {what} {how}: shown around it {sorted(kinds)}")
        if not PAUSE < at < RESUME and "blend" not in kinds:
            faults.append(f"pass {at}: no picture in between around the change {what}")
    paused, walked = ({w[2] for w in high["walks"] if a < w[0] < b} for a, b in ((PAUSE + 20, RESUME), (RESUME + 40, END)))
    print(f"window: in the pause {sorted(paused)}, after it {sorted(walked)}")
    if "ok" in paused or "ok" not in walked:
        faults.append(f"not paused between the two STARTs: {sorted(paused)}, {sorted(walked)}")
    if count["blend"] < 300:
        faults.append(f"60 changed: only {count}")
    if not frp.judge(fixed[0]["rows"], high["rows"], "planted", []):
        faults.append("planted fault not found: the other sizes' pictures passed for the first size's")
    victim = next(i for i, r in enumerate(high["rows"]) if r.kind == "full" and i > 1700)
    kept, high["rows"][victim].window = high["rows"][victim].window, high["rows"][victim - 4].window
    planted = frp.judge(fixed[0]["rows"], high["rows"], "planted", others)
    high["rows"][victim].window = kept
    print("planted faults:", planted)
    if not planted:
        faults.append("planted fault not found: the picture of two passes before")
    return faults


def part_skip(work):
    import frame_rate_play as frp
    keys = lambda late: [*way(SKIP_START - 20, "config/pc_play_kattelox.press"), f"pass:{SKIP_START + late} START,6"]     # noqa: E731
    held = lambda late: [(2, "focus", "gained"), (SKIP_START - 10, "option", ("PC_OPT_FAST_LOADING", 1)), (SKIP_OK + late, "key", ("Z", 1)), (SKIP_OK + 110, "key", ("Z", 0))]     # noqa: E731
    # controls 1.0: the way was recorded with them
    options = ["--option", "controls.scheme=1.0", "--option", "game.skip_cutscenes=on", "--option", "game.fast_loading=off"]
    with ThreadPoolExecutor(4) as pool:
        jobs = [pool.submit(game, work, name, rate, keys(late), held(late), SKIP_END, options, more) for name, rate, late, more in (
            ("30 skip", 30, 0, None), ("60 skip", 60, 0, None), ("30 skip, loading shown", 30, 0, {frp.SHOW_LOADING: "1"}), ("30 skip, a pass later", 30, 1, None))]
    low, high, seen, later = (job.result() for job in jobs)
    ring = [r for r in later["rows"] if r.known and SKIP_START - 1 <= r.b <= SKIP_FAST]
    faults = same_game(low, high) + same_game(low, seen) + later["bad"]
    dark = frp.dark_run(low["rows"])
    print(f"skip: the scene runs fast, the window black, over the vblanks {dark}; at 60 {frp.dark_run(high['rows'])}; passes asked of the later run {len(ring)}")
    wrong = frp.judge(low["rows"], high["rows"], "60 skip", loading=seen["rows"], early=ring, dark=dark)
    print("skip: wrong:", *wrong[:12], sep="\n  ")
    planted = frp.judge(low["rows"], high["rows"], "planted", loading=seen["rows"], dark=dark)
    print(f"skip: planted fault, the later run left out: {len(planted)} wrong, the first {planted[:1]}")
    if not planted:
        faults.append("planted fault not found: the ring of another vertical blank passed")
    victim = next(r for r in high["rows"] if r.clock >= sum(dark) // 2)
    kept, victim.window = victim.window, next(r.window for r in low["rows"] if r.b == SKIP_OK + 20)
    planted = frp.judge(low["rows"], high["rows"], "planted", loading=seen["rows"], early=ring, dark=dark)
    victim.window = kept
    print(f"skip: planted fault, a picture of the game while the scene runs fast: {planted}")
    if len(planted) != len(wrong) + 1:
        faults.append("planted fault not found: a picture of the game in the black window")
    print("skip: finished passes the 30 run never came to show:", frp.never_shown(low["rows"], high["rows"]))
    faults += wrong[:12]
    for run in (low, high):
        lines = [line for line in run["text"].splitlines() if "pc_game: skip: stage" in line]
        print(f"skip: {run['name']}: {lines}, {run['nothing']} vblanks without a picture (fast loading), {len(run['rows'])} pictures")
        if len(lines) != 1 or "stage 00 scene 03 run fast:" not in lines[0] or not run["nothing"]:
            faults.append(f"{run['name']}: no scene was skipped or no loading was fast")
    print(f"skip: {len(wrong)} wrong pictures")
    before, after = (sum(r.kind == "blend" and side(r.clock) for r in high["rows"]) for side in (lambda at: at < dark[0], lambda at: at > dark[1]))
    print(f"skip: pictures in between before the fast run {before}, after it {after}")
    if min(before, after) < 100:
        faults.append(f"60 skip: hardly a picture in between: {before} before the fast run, {after} after it")
    return faults


def part_quit(work):
    import frame_rate_play as frp
    # the START page takes a press about 120 passes after START; Quit game is two up from its top line, below Options
    ask = lambda at: [f"pass:{at} START,6", f"pass:{at + 122} UP,4", f"pass:{at + 142} UP,4", f"pass:{at + 162} CROSS,4"]     # noqa: E731
    no_at, yes_at = 800, 1220
    steps = [f"pass:{at} {('UP', 'DOWN', 'LEFT', 'RIGHT')[n % 4]},12" for n, at in enumerate(range(no_at + 280, yes_at - 20, 15))]
    presses = [*way(WALK), *ask(no_at), f"pass:{no_at + 200} START,6", *steps, *ask(yes_at)]
    no, yes = [("Space", 1), ("Space", 0)], [("Right", 1), ("Right", 0), ("Space", 1)]
    plan = [(2, "focus", "gained"), (2, "answer", [*no, *yes])]
    low, high = (game(work, f"{rate} quit", rate, presses, plan, yes_at + 400, ["--option", "controls.scheme=2.0"], closed=yes_at + 163) for rate in (30, 60))
    faults = same_game(low, high, ("passes", "sound"))
    wrong = frp.judge(low["rows"], high["rows"], "60 quit")
    faults += wrong[:12]
    after = [r for r in high["rows"] if r.kind == "blend" and r.b > no_at + 200]
    print(f"quit: {len(high['rows'])} pictures, {len(wrong)} wrong; {len(after)} in between after the question was answered No")
    if len(after) < 60:
        faults.append(f"60 quit: only {len(after)} pictures in between after No")
    kept, after[30].window = after[30].kind, low["rows"][0].window
    after[30].kind = "full"
    if not frp.judge(low["rows"], high["rows"], "planted"):
        faults.append("planted fault not found: another picture for a finished pass after No")
    after[30].kind = kept
    return faults


def part_keys(work):
    import frame_rate_play as frp
    import steady_window_game as sw
    runs = {}
    for rate in (30, 60):
        log = work / f"keys-{rate}.log"
        *run, _, ram = sw.game(work, f"keys-{rate}", ["--option", f"graphics.frame_rate={rate}", "--pace-log", str(log)], sw.events())
        rows, walks, bad, nothing = frp.read(log.read_text().replace("window=-\n", "window=" + "0" * 40 + "\n"), f"keys {rate}")
        print("\n".join(frp.told(f"keys {rate}", rows, walks, nothing)))
        runs[rate] = (*run, ram, rows, bad)
    low, high = runs[30], runs[60]
    faults = low[-1] + high[-1] + [f"keys: {f}" for f in sw.faults_of(high[1])] + frp.judge(low[3], high[3], "keys 60")[:12]
    for what, i in (("pads", 0), ("states and positions", 1), ("RAM hash file", 2)):
        print(f"keys: {what} {'equal' if low[i] == high[i] else 'DIFFERENT'} ({len(low[i])})")
        if low[i] != high[i]:
            faults.append(f"keys: {what} differ")
    if sum(r.kind == "blend" for r in high[3]) < 100:
        faults.append("keys 60: hardly a picture in between")
    return faults


# (pass, n): the focus goes when the keys are read for the n-th time after the top of that pass, so before the first or the second of its two
# pictures; two of them on START's page (PAUSE to RESUME), the rest while he walks
AWAY = [(790, 1), (851, 2), (912, 1), (973, 2), (1034, 1), (1085, 2), (1190, 1), (1251, 2)]
SWITCHED = ["--frame-rate-at", "820:30", "--frame-rate-at", "880:60", "--frame-rate-at", "1000:30", "--frame-rate-at", "1020:60",
            "--frame-rate-at", "1160:30", "--frame-rate-at", "1210:60"]


def same_pictures(still, paused):
    """The first vertical blanks at which the paused run differs in any word of its log but the time a picture took."""
    told = lambda r: (r.clock, r.kind, r.reason, r.on, r.t, r.known, r.a, r.b, r.step, r.took, r.instead, r.window)     # noqa: E731
    a, b = [told(r) for r in still["rows"]], [told(r) for r in paused["rows"]]
    found = [f"{paused['name']}: {len(b)} pictures, not {len(a)}"] if len(a) != len(b) or not a else []
    wrong = [(x, y) for x, y in zip(a, b) if x != y]
    if wrong:
        found.append(f"{paused['name']}: {len(wrong)} pictures differ from {still['name']}'s, the first {wrong[0][1]}, not {wrong[0][0]}")
    if still["seen"]["count"] != paused["seen"]["count"] or not min(paused["seen"]["count"]):
        found.append(f"{paused['name']}: pictures in between and moved corners {paused['seen']['count']}, not {still['seen']['count']}")
    return found


def pauses(run):
    """(faults, kinds): each pause of AWAY came, stood on the last picture of the log before it and drew that one again."""
    found, kinds = [], []
    held = run["seen"]["pauses"]
    if [p["at"] for p in held] != [at for at, _ in AWAY]:
        found.append(f"{run['name']}: paused at the passes {[p['at'] for p in held]}, not {[at for at, _ in AWAY]}")
    at_clock = {r.clock: r for r in run["rows"]}
    for p in held:
        row = at_clock.get(p["clock"] - 1)
        kinds.append(row.kind if row else None)
        if row is None or p["before"] != row.window:
            found.append(f"{run['name']}: the pause at pass {p['at']} did not begin on the picture of vertical blank {p['clock'] - 1}")
        if p["again"] != p["before"]:
            found.append(f"{run['name']}: the pause at pass {p['at']} drew {p['again'][:8]} again, not the {kinds[-1]} picture {p['before'][:8]}")
    return found, kinds


def fsr_worked(plain, sharp, what):
    """FSR 1 must have changed nearly every picture of the walk, the finished ones and those in between each for themselves."""
    found = []
    for kind in ("display", "full", "blend"):
        both = [(a, b) for a, b in zip(plain, sharp, strict=True) if a.b is not None and a.b >= WALK and a.kind == b.kind == kind]
        changed = sum(a.window != b.window for a, b in both)
        print(f"background: {what}: FSR 1 changes {changed} of {len(both)} {kind} pictures from pass {WALK} on")
        if changed * 10 < len(both) * 9:
            found.append(f"{what}: FSR 1 changes only {changed} of {len(both)} {kind} pictures")
        if not both and (kind == "display") == (what == "30"):
            found.append(f"{what}: no {kind} picture to compare")
    return found


def text_by_row(whole, apart, run, switches):
    """(faults, pictures that tell): with FSR 1 each finished picture of a switched run is the 30 run's with the text enlarged apart while the
    row is 30, and with the text in the picture (`whole`) while it is 60. `switches`: --frame-rate-at's words. Around a switch either will do: a switch to
    60 at the top of a pass drops the text layer at once (gpu_vk_layers), and the picture still in the window then is that of two passes before."""
    import frame_rate_play as frp
    plan = [(int(at), rate) for at, rate in (word.split(":") for word in switches[1::2])]
    of_pass, at_whole, at_apart = {}, {r.clock: r.window for r in whole["rows"]}, {r.clock: r.window for r in apart["rows"]}
    for r in whole["rows"]:
        if r.known:
            of_pass.setdefault(r.b, set()).add(r.window)
    found, told, last = [], {"30": 0, "60": 0}, 0
    for r in run["rows"]:
        last = r.b if r.known else last
        if r.kind == "blend" or r.clock not in at_whole or any(at - (2 if to == "60" else 1) <= last <= at + 4 for at, to in plan):
            continue
        if r.kind == "full" and frp.past_the_end(whole["rows"], r):      # as frp.judge has it: the 30 run ended before it showed this pass
            continue
        rate = next((rate for at, rate in reversed(plan) if at <= last), "60")
        if r.kind == "full":
            right = rate == "60" and r.window in of_pass.get(r.b, ())
        else:
            right = r.window == (at_whole if rate == "60" else at_apart)[r.clock]
        told[rate] += at_whole[r.clock] != at_apart[r.clock]
        if not right:
            found.append(f"{run['name']}: vblank {r.clock}, pass {last}, row {rate}: the text of the {r.kind} picture is not enlarged as it is at {rate}")
    return found, told


def part_background(work):
    import frame_rate_play as frp
    presses, faults = way(WALK) + walk(), []
    count = (END - 5, "count", None)
    # the picture of 640x480 (2x) is enlarged to 960x720, so FSR 1 has work; not by --scale 3, which sets the scale drawn at as well
    size = (2, "size", (960, 720))
    still, away = [size, count], [(1, "playing", None), size, *((at, "away", n) for at, n in AWAY), count]
    lost = [(1, "playing", None), size, (851, "forget", 2), count]
    base = ["--option", "game.pause_background=on"]

    def start(pool, fsr, what, rate, plan, more=()):
        return pool.submit(game, work, f"{what}, upscaler {fsr}", rate, presses, plan, END, [*base, "--option", f"graphics.upscaler={fsr}", *more])

    jobs = {}
    with ThreadPoolExecutor(4) as pool:         # these count as automated: no focus pauses them
        for fsr in ("off", "fsr1"):
            jobs[fsr, "30"] = start(pool, fsr, "30", 30, still)
            jobs[fsr, "60"] = start(pool, fsr, "60", 60, still)
            jobs[fsr, "switched"] = start(pool, fsr, "switched", 60, still, SWITCHED)
        jobs["fsr1", "switched, the size late"] = start(pool, "fsr1", "switched, the size late", 60, [(30, *size[1:]), count], SWITCHED)
        jobs["fsr1", "30, text in the picture"] = start(pool, "fsr1", "30, text in the picture", 30, [(1, "whole", None), *still])
    with ThreadPoolExecutor(1) as alone:        # one window at a time: another one that opens on the same screen takes the focus
        for fsr in ("off", "fsr1"):
            jobs[fsr, "60 paused"] = start(alone, fsr, "60 paused", 60, away)
            jobs[fsr, "switched paused"] = start(alone, fsr, "switched paused", 60, away, SWITCHED)
        jobs["fsr1", "60 paused, picture lost"] = start(alone, "fsr1", "60 paused, picture lost", 60, lost)
    runs = {key: job.result() for key, job in jobs.items()}
    if "MML_CARD" in os.environ:                # planted: a second window beside a run that may pause
        with ThreadPoolExecutor(2) as pool:
            first = start(pool, "off", "60 paused, a window opens beside it", 60, away)
            log = work / "60 paused, a window opens beside it, upscaler off/pace.log"
            while not first.done() and not (log.is_file() and log.stat().st_size):      # it plays, so from here on it may pause
                time.sleep(0.2)
            beside = start(pool, "off", "30, the window beside it", 30, still).result()
        refused = [line for line in first.result()["bad"] if line.endswith(UNASKED)]
        print("background: planted fault, another window takes the focus:", refused)
        faults += beside["bad"]
        if not refused:
            faults.append("planted fault not found: another window took the focus")
    else:
        print("background: not on a card: the windows are not on one screen, none takes another's focus")
    for fsr in ("off", "fsr1"):
        low = runs[fsr, "30"]
        whole = runs["fsr1", "30, text in the picture"] if fsr == "fsr1" else low
        for what in ("60", "60 paused", "switched", "switched paused"):
            run = runs[fsr, what]
            apart = fsr == "fsr1" and "switched" in what
            wrong = frp.judge(whole["rows"], run["rows"], run["name"], others=(low["rows"],) if apart else ())
            if apart:
                by_row, told = text_by_row(whole, low, run, SWITCHED)
                print(f"background: {run['name']}: finished pictures that tell how the text was enlarged {told}, {len(by_row)} wrong")
                wrong += by_row
                if min(told.values()) < 50:
                    faults.append(f"{run['name']}: too few pictures tell how the text was enlarged: {told}")
            blends = sum(r.kind == "blend" for r in run["rows"])
            print(f"background: {run['name']}: {len(run['rows'])} pictures, {blends} in between, {len(wrong)} wrong; drawn in between and moved corners {run['seen']['count']}")
            faults += same_game(low, run) + wrong[:12]
            if blends < 300:
                faults.append(f"{run['name']}: only {blends} pictures in between")
        for what in ("60", "switched"):
            one, other = runs[fsr, what], runs[fsr, what + " paused"]
            got, kinds = pauses(other)
            got += same_pictures(one, other)
            print(f"background: {other['name']}: {len(kinds)} pauses, on {kinds}; {len(got)} differences from {one['name']}")
            faults += got
            if one["seen"]["pauses"]:
                faults.append(f"{one['name']}: paused {one['seen']['pauses']}")
            if what == "60" and not {"blend", "full"} <= set(kinds):
                faults.append(f"{other['name']}: no pause on both a finished picture and one in between: {kinds}")
        # a picture in between that both show is the same one, whatever was switched before
        by_clock = {r.clock: r for r in runs[fsr, "60"]["rows"]}
        both = [(r, by_clock[r.clock]) for r in runs[fsr, "switched"]["rows"] if r.kind == "blend" and by_clock[r.clock].kind == "blend"]
        differ = sum((r.a, r.b, r.t, r.window) != (o.a, o.b, o.t, o.window) for r, o in both)
        print(f"background: upscaler {fsr}: {len(both)} pictures in between shown by the switched run and by 60, {differ} different")
        if not both or differ:
            faults.append(f"upscaler {fsr}: {differ} of {len(both)} pictures in between differ once the row was switched")
    whole, apart = runs["fsr1", "30, text in the picture"], runs["fsr1", "30"]
    faults += same_game(apart, whole)
    faults += fsr_worked(runs["off", "30"]["rows"], whole["rows"], "30")
    faults += fsr_worked(runs["off", "60"]["rows"], runs["fsr1", "60"]["rows"], "60")
    # planted: the window has its size only some passes after the start
    late = runs["fsr1", "switched, the size late"]
    refused = same_pictures(runs["fsr1", "switched"], late)
    # (the pictures before the second pass are alike: no run has asked for its size yet)
    other = [(r, o) for r, o in zip(late["rows"], runs["fsr1", "switched"]["rows"]) if r.window != o.window]
    print("background: planted fault, the window's size comes late:", *[f"{len(other)} other pictures, the first at vblank {r.clock}: {r.window}, not {o.window};" for r, o in other[:1]], refused)
    faults += late["bad"]
    if not refused or not other:
        faults.append("planted fault not found: a picture in a window of another size")
    # planted: 60 held to the run with the text apart, and the two references of the switched run exchanged
    wrong_text = frp.judge(apart["rows"], runs["fsr1", "60"]["rows"], "60 against the text apart")
    exchanged, _ = text_by_row(apart, whole, runs["fsr1", "switched"], SWITCHED)
    rows = {word: sum(f"row {word}:" in line for line in exchanged) for word in ("30", "60")}
    print(f"background: planted faults, the other way of enlarging text: {len(wrong_text)} at 60; switched {rows}")
    if not wrong_text or not min(rows.values()):
        faults.append("planted fault not found: text enlarged the other way")
    # planted: one wrong picture just outside of what text_by_row leaves out, before a switch to 60, after one, and at the end of the 30 run
    run = runs["fsr1", "switched"]
    clean = text_by_row(whole, apart, run, SWITCHED)[0]
    shown = [r for r in run["rows"] if r.known and r.kind != "blend"]
    near = {"three passes before 60": [r for r in shown if r.b == 880 - 3], "five passes after 60": [r for r in shown if r.b == 880 + 5],
            "the last pass the 30 run shows": [r for r in shown if r.kind == "full" and not frp.past_the_end(whole["rows"], r)]}
    for what, victims in near.items():
        if not victims:
            faults.append(f"planted fault not placed: {what}")
            continue
        victim = victims[-1]
        kept, victim.window = victim.window, "0" * 40
        refused = [line for line in text_by_row(whole, apart, run, SWITCHED)[0] if line not in clean]
        victim.window = kept
        print(f"background: planted fault, a wrong picture at {what}: {refused}")
        if len(refused) != 1 or f"vblank {victim.clock}, pass {victim.b}," not in refused[0]:
            faults.append(f"planted fault not found: {what}")
    # planted: FSR 1 left out of the pictures in between only
    sharp, plain = runs["fsr1", "60"]["rows"], runs["off", "60"]["rows"]
    kept = [r.window for r in sharp]
    for r, o in zip(sharp, plain, strict=True):
        if r.kind == "blend":
            r.window = o.window
    left_out = fsr_worked(plain, sharp, "60")
    for r, window in zip(sharp, kept, strict=True):
        r.window = window
    print("background: planted fault, the pictures in between without FSR 1:", left_out)
    if len(left_out) != 1 or "blend" not in left_out[0]:
        faults.append("planted fault not found: FSR 1 left out of the pictures in between")
    # the planted run: one pause, whose presenter forgot its picture
    planted = runs["fsr1", "60 paused, picture lost"]["seen"]["pauses"]
    print("background: planted fault, the presenter lost its picture in the pause:", planted)
    if len(planted) != 1 or planted[0]["again"] == planted[0]["before"]:
        faults.append("planted fault not found: the pause drew the right picture although the presenter had lost it")
    run = runs["fsr1", "60 paused"]
    held, run["seen"]["pauses"] = run["seen"]["pauses"], run["seen"]["pauses"][1:]
    dropped, _ = pauses(run)
    run["seen"]["pauses"] = held
    victim = next(r for r in run["rows"][len(run["rows"]) // 2:] if r.kind == "blend")
    kept, victim.kind = victim.kind, "full"
    miscounted = same_pictures(runs["fsr1", "60"], run)
    victim.kind = kept
    print("background: planted faults, a pause that never came, a picture in between counted as finished:", dropped, miscounted)
    if not dropped or not miscounted:
        faults.append("planted fault not found: a missing pause or a miscounted picture")
    return faults


def main():
    here = Path(__file__).resolve().parent
    sys.path[:0] = [str(here), str(here.parent / "tools/pc"), str(here.parent / "tools")]
    known = {f.__name__.removeprefix("part_"): f for f in (part_window, part_skip, part_quit, part_keys, part_background)}
    parts = [known[name] for name in sys.argv[1:] or known]         # an unknown name ends here
    faults = []
    with tempfile.TemporaryDirectory(dir="build") as folder:
        work = Path(folder).resolve()
        for part in parts:
            got = part(work)
            print(f"{part.__name__}: {len(got)} faults", *got, sep="\n  ", flush=True)
            faults += got
    for f in faults:
        print("FAIL", f)
    print("frame_rate_window_game:", "FAIL" if faults else "PASS", *(f.__name__ for f in parts))
    return 1 if faults else 0


def under_gdb():
    import gdb

    plan = json.loads(Path(os.environ["FRAME_RATE_PLAN"]).read_text())
    number = lambda text: int(gdb.parse_and_eval(text))     # noqa: E731
    for line in ("pagination off", "confirm off", "breakpoint pending off", "print thread-events off"):
        gdb.execute("set " + line)
    gdb.execute("handle SIGPIPE SIGALRM nostop noprint pass")
    top = gdb.Breakpoint("pc_hook_frame")
    gdb.execute("run")
    at, memory, done = 0, None, 0
    seen = {"pauses": [], "count": None}
    keys_read = pause_begins = None         # "away": breakpoints where the window's events are read, and where the pause begins
    waiting, paused = False, 0              # the focus was taken and the pause has not begun; the pauses so far
    question, answered, answers = None, 0, []              # while the question is up no pass begins: its answers go out one at each reading of the keys
    while gdb.selected_inferior().pid != 0:
        if question is not None and question.hit_count != answered:
            if answered < len(answers):
                push(key(*answers[answered]))
            answered += 1
            gdb.execute("continue")
            continue
        if pause_begins is not None and pause_begins.hit_count != paused:       # what stands there, then draw it again, then the focus back
            paused += 1
            if not waiting:                 # a fault of the run, which goes on to its end so that its lines can be judged
                print(f"\npass {at}: {UNASKED}", flush=True)
                push(number("(int)SDL_EVENT_WINDOW_FOCUS_GAINED").to_bytes(4, "little"))
                if keys_read is not None:
                    left += 1               # the pause reads the events once more to take the focus back
                gdb.execute("continue")
                continue
            one = {"at": away_at, "clock": number("(unsigned)pc_clock_vblanks()"), "before": shown()}
            waiting = False
            if forget:
                gdb.execute("set var 'frontend.c'::active->video->vk->present->direct = 0")
            push(number("(int)SDL_EVENT_WINDOW_EXPOSED").to_bytes(4, "little"))
            keys_read = gdb.Breakpoint("pc_video_pump")
            left = 2                # the first reading takes the event, the second comes after the picture was drawn again
            gdb.execute("continue")
            continue
        if keys_read is not None and keys_read.hit_count and top.hit_count == at:
            left -= 1
            if left == 0:
                keys_read.delete()
                keys_read = None
                if one is None:
                    waiting = True
                    push(number("(int)SDL_EVENT_WINDOW_FOCUS_LOST").to_bytes(4, "little"))
                else:
                    one["again"] = shown()
                    seen["pauses"].append(one)
                    push(number("(int)SDL_EVENT_WINDOW_FOCUS_GAINED").to_bytes(4, "little"))
                    finish()
            gdb.execute("continue")
            continue
        if not top.enabled or top.hit_count != at + 1:                        # stopped by something else
            gdb.execute("bt 8")
            gdb.execute("quit 1")
        at += 1
        if memory is None:
            memory = number("(long)((void *(*)(unsigned long))malloc)(128)")

        def push(event):
            gdb.selected_inferior().write_memory(memory, event.ljust(128, b"\0"))
            assert number(f"((_Bool (*)(void *))SDL_PushEvent)((void *){memory})") == 1

        def shown():
            """SHA-1 of the window's pixels, as the pace log has it (--dump-shown)."""
            video = number("(long)'frontend.c'::active->video")
            data = number(f"(long)((const unsigned char *(*)(void *, unsigned *, unsigned *))pc_video_shown)((void *){video}, (unsigned *){memory}, (unsigned *){memory + 4})")
            assert data, "no picture"
            size = bytes(gdb.selected_inferior().read_memory(memory, 8))
            w, h = int.from_bytes(size[:4], "little"), int.from_bytes(size[4:], "little")
            return hashlib.sha1(bytes(gdb.selected_inferior().read_memory(data, w * h * 4))).hexdigest()

        def finish():
            """Every event sent and every pause over: the rest at full speed."""
            if done == len(plan) and top.enabled and at >= max(m for m, *_ in plan) and keys_read is None and not waiting:
                top.enabled = False
                Path(os.environ["FRAME_RATE_PLAN"]).with_suffix(".done").write_text(json.dumps(seen))

        def key(name, down):
            code = number(f'((int (*)(const char *))SDL_GetScancodeFromName)("{name}")')
            assert code > 0, name
            what = number("(int)SDL_EVENT_KEY_DOWN" if down else "(int)SDL_EVENT_KEY_UP")
            # SDL_KeyboardEvent: type, reserved, timestamp, windowID, which, scancode, key, mod, raw, down, repeat
            return what.to_bytes(4, "little") + bytes(20) + code.to_bytes(4, "little") + bytes(8) + bytes([down, 0])

        for moment, kind, how in plan:
            if moment != at:
                continue
            if kind == "size":
                # a window that was opened to try the driver may have had the first number
                window = next((w for n in range(1, 9) if (w := number(f"(long)((void *(*)(unsigned))SDL_GetWindowFromID)({n})"))), 0)
                assert window, "no window"
                assert number(f"((_Bool (*)(void *, int, int))SDL_SetWindowSize)((void *){window}, {how[0]}, {how[1]})") == 1
                # on a real screen the window manager answers later: without the wait a picture may still go to the old size
                for _ in range(50):
                    number(f"((_Bool (*)(void *))SDL_SyncWindow)((void *){window})")
                    number(f"((_Bool (*)(void *, int *, int *))SDL_GetWindowSize)((void *){window}, (int *){memory}, (int *){memory + 4})")
                    size = bytes(gdb.selected_inferior().read_memory(memory, 8))
                    size = [int.from_bytes(size[:4], "little"), int.from_bytes(size[4:], "little")]
                    if size == list(how):
                        break
                assert size == list(how), f"the window is {size}, not {how}"
            elif kind == "focus":
                push(number(f"(int)SDL_EVENT_WINDOW_FOCUS_{how.upper()}").to_bytes(4, "little"))
            elif kind == "playing":         # a run cut at a pass counts as automated, and no automated run pauses
                gdb.execute("set var 'frontend.c'::active->o.automated = 0")
                push(number("(int)SDL_EVENT_WINDOW_FOCUS_GAINED").to_bytes(4, "little"))
                pause_begins = gdb.Breakpoint("pc_video_wait_focus")
            elif kind == "whole":           # no text layer from here on: gpu_vk_layers returns at once
                for what in ("enabled", "page[0]", "page[1]"):
                    gdb.execute(f"set var 'gpu_vk.c'::layers.{what} = 0")
                gdb.selected_inferior().write_memory(number("(long)&gpu_vk_layers"), b"\xc3")
            elif kind in ("away", "forget"):
                assert keys_read is None and not waiting and pause_begins is not None, "the pause before is not over, or no `playing`"
                keys_read, left, one, away_at, forget = gdb.Breakpoint("pc_video_pump"), how, None, at, kind == "forget"
            elif kind == "option":          # as the player's choice on the page: it waits for the row's own moment
                assert number(f"(int)pc_option_set({how[0]}, {how[1]})") == 0, how
            elif kind == "count":
                seen["count"] = [number(f"'between.c'::{name}") for name in ("completed", "moved_corners")]
            elif kind == "answer":
                question, answers = gdb.Breakpoint("pc_video_question_buttons"), how
            else:
                push(key(*how))
            done += 1
        finish()
        gdb.execute("continue")
    if answered < len(answers):
        gdb.execute("quit 1")
    gdb.execute(f"quit {int(gdb.convenience_variable('_exitcode') or 0)}")


if "FRAME_RATE_PLAN" in os.environ:
    under_gdb()
elif __name__ == "__main__":
    sys.exit(main())
