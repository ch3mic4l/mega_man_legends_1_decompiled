"""60 FPS in a window that changes, loses the focus and is paused, and over a skipped scene, for an MJS game-data job, outside pytest
(`.venv/bin/python tests/frame_rate_window_game.py [window] [skip] [quit] [keys]`, all four without a name; m7-pace60x20a, docs/design-2.0/interpolation.md, "N5 and N6 as built").

The game runs in a window (SDL's offscreen driver, the `high` renderer at 2x) under gdb, which at the top of named passes gives the window
another size, presses F11 (full screen on and off), takes and gives the focus and holds the OK key. Four parts:

  window   the way into the first ruin and a walk (a press script), then two sizes, full screen on and off, START (the pause) with a change of
           size in it, the focus lost and back. Every picture at 60 is held to three runs at 30, one in each size from the start.
  skip     START in the opening scene and OK held: "Skip cutscene" runs it fast, with Fast loading on. 60 against 30, every picture.
           The prompt comes, and its ring fills while OK is held, by the time and not by the pass: a finished pass at 60 has the prompt of its
           own vertical blank, one before 30 shows that pass. A run at 30 whose START and OK come one pass later has just that prompt over
           that pass; it is asked only about the passes from START to the last of the hold.
  quit     START, "Quit game", No; a walk; START, "Quit game", Yes: the program ends, its log whole. Every picture up to there.
  keys     no press script: real key events, so that the focus really takes the pad away (tests/steady_window_game.py's run and its judge of
           the walk, the standing still and the pause). Pads, states, positions and RAM at 60 are 30's. No hashes of the window there.

Planted faults: the window run judged without the runs of the other sizes, and with one picture of another vblank, must fail; so must the
skip judged without the run whose START and OK come later, without the rule for the fast run, and with a picture of the game in it.

Needs build/pc/pc_game (make pc-vk-game), the disc and gdb, which sends the events (this file is its script too).
"""
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

WALK, END = 740, 1300
SIZES = ((640, 480), (900, 500))
OPTIONS = ["--option", "graphics.renderer=high", "--option", "graphics.resolution=2x"]
# passes; the player walks to and fro over all of it but the pause
CHANGES = [(780, "size", SIZES[1]), (840, "size", SIZES[0]), (880, "key", ("F11", 1)), (882, "key", ("F11", 0)), (940, "key", ("F11", 1)),
           (942, "key", ("F11", 0)), (980, "focus", "lost"), (1010, "focus", "gained"), (1090, "size", SIZES[1]), (1150, "size", SIZES[0]),
           (1220, "size", SIZES[1])]
PAUSE, RESUME = 1050, 1120
# OK is held for 180 vertical blanks before the skip begins; the opening then runs fast for about 2900 passes (config/pc_steady_situations.yaml, opening-skip)
SKIP_START, SKIP_OK, SKIP_FAST, SKIP_END = 640, 660, 660 + 90, 3900


def way(last):
    """The recorded way from the title into the first ruin, up to pass `last`."""
    return [line for line in Path("config/pc_play_area2.press").read_text().splitlines() if line.startswith("pass:") and int(line[5:].split()[0]) < last]


def walk():
    # to and fro: a walk of about 40 passes ahead ends in a scene, which takes the pad and the pause away
    rows = [f"pass:{at} {('UP', 'DOWN', 'LEFT', 'RIGHT')[n % 4]},12" for n, at in enumerate(range(WALK, END - 20, 15)) if not PAUSE - 15 < at < RESUME + 10]
    return sorted([*rows, f"pass:{PAUSE} START,6", f"pass:{RESUME} START,6"], key=lambda row: int(row[5:].split()[0]))


def game(work, name, rate, presses, plan, end, options=(), more=None, closed=None):
    """One run: (rows and passes of its pace log, output, RAM hash file, sound, trace lines, faults).
    `closed`: the pass at which the player quits; the run ends there, before `end`, and leaves no RAM hash file."""
    import frame_rate_play as frp
    import game_run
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
    p = subprocess.run(["gdb-multiarch", "-nx", "-batch", "-x", __file__, "--args", *command], env=env, capture_output=True, text=True, timeout=3000)
    text = p.stdout + p.stderr
    assert p.returncode == 0 and ("pc_game: window closed" if closed else f"frames {end} reached") in text, (name, p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    assert (home / "plan.done").is_file(), (name, "not every event was sent", p.stdout[-1500:], p.stderr[-1500:])
    rows, walks, bad, nothing = frp.read(files["pace.log"].read_text(), name)
    print("\n".join(frp.told(name, rows, walks, nothing)))
    import scale_play as sp
    passes, _, wrong = sp.pass_rows(text)
    assert (closed - 5 < len(passes) < closed + 20) if closed else len(passes) > end - 10, (name, len(passes))
    return dict(name=name, rows=rows, walks=walks, nothing=nothing, text=text, ram=b"" if closed else files["ramhash.json"].read_bytes(), sound=files["sound.wav"].read_bytes(),
                passes=passes, bad=bad + wrong)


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
    keys = lambda late: [*way(SKIP_START - 20), f"pass:{SKIP_START + late} START,6", *(f"pass:{at} UP,25" for at in range(SKIP_END - 200, SKIP_END - 30, 30))]     # noqa: E731
    presses = keys(0)
    held = lambda late: [(2, "focus", "gained"), (SKIP_OK + late, "key", ("Space", 1)), (SKIP_OK + 110, "key", ("Space", 0))]     # noqa: E731
    plan = held(0)
    options = ["--option", "controls.scheme=2.0", "--option", "game.skip_cutscenes=on", "--option", "game.fast_loading=on"]
    low, high = (game(work, f"{rate} skip", rate, presses, plan, SKIP_END, options) for rate in (30, 60))
    seen = game(work, "30 skip, loading shown", 30, presses, plan, SKIP_END, options, {frp.SHOW_LOADING: "1"})
    later = game(work, "30 skip, a pass later", 30, keys(1), held(1), SKIP_END, options)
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
    victim = next(r for r in high["rows"] if r.clock >= dark[0] + 2000)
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
        if len(lines) != 1 or not run["nothing"]:
            faults.append(f"{run['name']}: no scene was skipped or no loading was fast")
    print(f"skip: {len(wrong)} wrong pictures")
    if sum(r.kind == "blend" for r in high["rows"]) < 100:
        faults.append("60 skip: hardly a picture in between")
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


def main():
    here = Path(__file__).resolve().parent
    sys.path[:0] = [str(here), str(here.parent / "tools/pc"), str(here.parent / "tools")]
    known = {f.__name__.removeprefix("part_"): f for f in (part_window, part_skip, part_quit, part_keys)}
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
    question, answered, answers = None, 0, []              # while the question is up no pass begins: its answers go out one at each reading of the keys
    while gdb.selected_inferior().pid != 0:
        if question is not None and question.hit_count != answered:
            if answered < len(answers):
                push(key(*answers[answered]))
            answered += 1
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
            elif kind == "focus":
                push(number(f"(int)SDL_EVENT_WINDOW_FOCUS_{how.upper()}").to_bytes(4, "little"))
            elif kind == "answer":
                question, answers = gdb.Breakpoint("pc_video_question_buttons"), how
            else:
                push(key(*how))
            done += 1
        if done == len(plan) and top.enabled and at > max(m for m, *_ in plan):
            top.enabled = False         # nothing more to send: the rest at full speed
            Path(os.environ["FRAME_RATE_PLAN"]).with_suffix(".done").write_text("all\n")
        gdb.execute("continue")
    if answered < len(answers):
        gdb.execute("quit 1")
    gdb.execute(f"quit {int(gdb.convenience_variable('_exitcode') or 0)}")


if "FRAME_RATE_PLAN" in os.environ:
    under_gdb()
elif __name__ == "__main__":
    sys.exit(main())
