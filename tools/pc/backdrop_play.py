"""The sky in between, in the game: two runs of one replay that differ only in `--between-draw --between-backdrop`.

    .venv/bin/python tools/pc/backdrop_play.py CASE [--scale N] [--sheets FIRST:LAST] [--against PROGRAM] [--cue CUE] [--out DIR]

Needs `make pc-vk-game`, the disc image and a Vulkan driver; a job, MJS --game-data. The case's card is made first if it needs one.
Both runs trace every pass (RAM hash, live picture, scratchpad); tools/pc/between_check.py `twins` compares them all, and
tools/pc/backdrop_check.py judges every place the second run printed. --sheets keeps the pictures of those passes (the game's, the one
in between, the game's next) under --out: game pictures, never commit them. --against PROGRAM (a pc_game built elsewhere, for the option off): the same replay with both programs instead, without the switches, once on
each renderer: every pass equal on the Vulkan one, the RAM hash chain, the sound and pictures on the software one.
The cases live-1.0 and live-2.0 need the PC test objects too (`ninja`): a player at a gamepad in the town, in either scheme (tests/pc_options_live.c
with tests/pc_lock_live.c), who turns with the stick and the buttons, looks up and down, runs, jumps, turns quickly, shoots, locks on,
opens START and comes back, loses the window's focus, and then presses at random; weapon-2 to weapon-13: that special weapon (put into his
hand by the test) shot on a Sub-City street while he locks on, runs and turns, and its own shot must have flown. Every pass's RAM is equal
in the two runs, every place is judged, and each stretch of the script must have moved the sky as much as SEEN asks. On the CPU driver, not in
a --gpu job.
Exit 0, or 1 with the first difference, also when the scene itself moved fewer layers than the case asks for.
"""
import argparse
import fcntl
import multiprocessing
import os
import random
import re
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools/pc"), str(ROOT / "tests")]
import backdrop_check  # noqa: E402
import between_check  # noqa: E402
import frame_card  # noqa: E402
import game_run  # noqa: E402
import redux_frame as rf  # noqa: E402
import scale_play as sp  # noqa: E402

FRAME = "config/pc_frame_moments.yaml"
MENU = [(0, "START", 4), (60, "RIGHT", 4), (120, "RIGHT", 4), (180, "RIGHT", 4), (240, "DOWN", 4), (300, "CROSS", 4), (360, "TRIANGLE", 4),
        (420, "TRIANGLE", 4), (480, "START", 4)]
TURN = [(0, "R1", 90), (100, "L1", 180), (290, "R1+UP", 60), (360, "L1+DOWN", 40), (410, "UP+CROSS", 20), (440, "SQUARE", 30)]


def moved(steps, base, first):
    return [{"spec": f"{base}{first + at}", "button": button, "hold": hold} for at, button, hold in steps]


def noise(seed, base, first, passes):
    presses = sp.random_presses(random.Random(seed), 0, passes)
    return [{**p, "spec": f"{base}{first + int(p['spec'].removeprefix('pass:'))}"} for p in presses]


def without_start(presses):
    """No menu, so that the scene's sky stays."""
    return [p for p in presses if "START" not in p["button"].split("+")]


SHOPS = "config/pc_scale_play_moments.yaml"
# the card config/pc_play_savepoint.press names in its head: the support car's menu, then the save screen
SAVE = {"press_file": "config/pc_play_citygate.press", "save_at": "pass:26560", "entry": 1, "pos": "-3306,-1,1664,1024", "car": "3,1"}
# name: press file or None, card (a moments file and its name) or None, passes, presses after the route's own, arguments of both runs,
# the pass from which the scene's own sky counts (the title's layers move before it), and at least so many layers' pictures with a move
CASES = {
    "live-1.0": (None, (FRAME, "town-continue"), 0, [], [], 0, 0),
    "live-2.0": (None, (FRAME, "town-continue"), 0, [], [], 0, 0),
    **{f"weapon-{n}": (None, (FRAME, "subcity-street2-shot"), 0, [], [], 0, 0) for n in range(2, 14)},
    "opening": ("config/pc_play_death.press", None, 7000, [], [], 4000, 500),
    "idle": (None, None, 9000, [{"spec": "pass:8990", "button": "SELECT", "hold": 4}], [], 1, 11),
    "savepoint": ("config/pc_play_savepoint.press", (SAVE, "savepoint"), 10000, [], [], 5094, 1),
    "town": (None, (FRAME, "town"), 8900, moved(TURN, "cd:11+", 1800) + moved(MENU, "cd:11+", 2300) + noise(7, "cd:11+", 2850, 900), [], 5094, 100),
    "town-2.0": (None, (FRAME, "town"), 8900, moved(TURN, "cd:11+", 1800) + moved(MENU, "cd:11+", 2300) + noise(8, "cd:11+", 2850, 900),
                 ["--aim-2.0"], 5094, 100),
    "talk": (None, (FRAME, "town-scene2"), 8000, moved(TURN, "cd:24+", 40), [], 5094, 100),
    "shop": (None, (SHOPS, "junk-shop"), 11100, [], [], 5094, 100),
    "airfight": (None, (FRAME, "clozer-flight"), 7500, noise(9, "cd:12+", 400, 1900), [], 5094, 100),
    "arena": (None, (FRAME, "mb-arena"), 9750, [], [], 5094, 100),
    "attack": (None, ({"release_card": "card-attack", "press": []}, "attack"), 10500, "config/pc_play_attack_card.press", [], 5124, 100),
    "uptown-boss": (None, (FRAME, "uptown-boss"), 14300, [], [], 5094, 100),
    "streets": (None, (FRAME, "subcity-street2-shot"), 7600, moved(TURN, "cd:12+", 330) + without_start(noise(11, "cd:12+", 830, 1400)), [], 5094, 100),
    "again": ("config/pc_play_death_continue.press", (FRAME, "town"), 10900, noise(12, "pass:", 9400, 1400), [], 8000, 50),
    "takeoff": (None, (FRAME, "island-top"), 22600, [], [], 5094, 100),
    "ending": (None, (FRAME, "ending-from-win"), 9000, [], [], 5094, 100),
}


# the script of the live cases, in turn_aim.py's words (1.0's keys; =NAME starts a stretch)
# Town lacks the gauge for target tracking (Actor_action_aim_target). After LOCK levels the 2.0 view, tilt the stick while holding it.
LIVE = ("?game *pad ?play .60 =stand .30 =stick_right *stick:32000,0 .90 =stick_left *stick:-32000,0 .120 *stick:0,0 .10 =stick_slow *stick:14000,0 .60 *stick:0,0 .10 "
        "=look +2 .10 *stick:0,-32000 .25 *stick:0,32000 .50 *stick:0,-32000 .25 *stick:0,0 - .20 =look_buttons +2+1 .10 +2+1+Up .40 +2+1+Down .80 +2+1+Up .40 - .20 "
        "=button_right +W .70 - .10 =button_left +Q .120 - .10 "
        "=run +Up .40 - .10 =jump +Up+Z .10 +Up .20 - .10 =quick +Left .3 +Left+X .12 - .40 +Down .3 +Down+X .12 - .40 "
        "=shoot +A .20 - .10 +S .20 - .20 =lock *foe:600,300,0 +LOCK .10 *stick:0,32000 .20 *stick:0,0 +LOCK+A .10 - .10 *foe:-500,-300,0 +LOCK .30 - *foe:none .20 "
        "=menu menu~Return .60 =back play~Return .40 =blur *focus:0 .30 *focus:1 .30 =after_blur *stick:20000,0 +W .40 *stick:0,0 - .10 =random ")
# a special weapon: a shot held while he locks on, stands, runs and turns
WEAPON = ("?game *pad ?play .60 *calm .4 *foe:none *weapon:%d .90 =turn *stick:32000,0 .50 *stick:-32000,0 .70 *stick:0,0 .10 =shot *foe:300,0,250 +LOCK .16 "
          "+LOCK+S .60 - .10 +S .40 - .10 +Up .6 +Up+S .24 - .10 *foe:none =shot_turn *stick:32000,0 +S .40 *stick:-32000,0 .40 - *stick:0,0 .30 ")
# stretch: at least so many layers' pictures with a move, one of at least so many pixels sideways, and one of at least so many up or down
SEEN = {"live-1.0": {"look_buttons": (30, 0, 2), "button_right": (40, 20, 0), "button_left": (80, 20, 0), "quick": (10, 20, 0), "lock": (5, 0, 3),
                     "after_blur": (20, 20, 0), "random": (100, 20, 2)},
        "live-2.0": {"stick_right": (60, 20, 0), "stick_left": (90, 20, 0), "stick_slow": (30, 1, 0), "look": (30, 0, 5), "quick": (10, 20, 0), "lock": (5, 0, 5),
                     "after_blur": (20, 5, 0), "random": (100, 20, 2)},
        **{f"weapon-{n}": {"turn": (60, 20, 0), "shot_turn": (40, 20, 0)} for n in range(2, 14)}}


def at_random(seed):
    rng, words = random.Random(seed), []
    for _ in range(70):
        keys = "+".join(rng.sample(("Up", "Down", "Left", "Right", "Q", "W", "A", "S", "Z", "X", "2"), rng.choice((1, 1, 2, 3))))
        words.append(f"*stick:{rng.choice((0, rng.randint(-32000, 32000)))},{rng.choice((0, 0, rng.randint(-32000, 32000)))} +{keys} .{rng.randint(1, 25)} - .{rng.randint(1, 12)}")
    return " ".join(words) + " *stick:0,0 .20"


def live_run(game, folder, scheme, words, card, presses, mode):
    """One run of the live program; its lines, those of its stdout first."""
    from test_options_live import DISC, DUMMY
    import original
    import turn_aim
    home = folder / mode
    home.mkdir(parents=True, exist_ok=True)
    script = home / "run.press"
    script.write_text(sp.pressscript.format_script(presses, min_hold=1))
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE_LOG": str(home / "live.log"),
           "LIVE": turn_aim.script(words, scheme == "2.0", True), "LIVE_TWIN": "1",
           **{k: os.environ[k] for k in ("VK_ICD_FILENAMES", "VK_DRIVER_FILES") if k in os.environ}}
    done = subprocess.run(original.checked(
        [str(game), "--play", "--no-launcher", "--chd", str(DISC), "--no-audio", *original.options(renderer="vulkan"),
         "--jev-record", "--jev-log", str((home / "pad").relative_to(ROOT)), "--press-file", str(script), "--card1", str(card),
         "--card1-scratch", "--option", f"controls.scheme={scheme}", *(["--between-draw", "--between-backdrop"] if mode == "on" else [])]),
        cwd=ROOT, env=env, capture_output=True, text=True, timeout=3000)
    (folder / f"{mode}.log").write_text(done.stdout + done.stderr)
    if done.returncode or "gpu_select: renderer=vulkan" not in done.stderr or not re.search(r"fallbacks=0\b", done.stderr):
        raise ValueError(f"{mode}: exit {done.returncode}, or not on the Vulkan renderer to the end\n{done.stdout[-400:]}\n{done.stderr[-1200:]}")
    return done.stdout + done.stderr


def stretches(text):
    """name -> the layers' pictures with a move in that stretch of the script, and the widest move, sideways and up or down."""
    out, name = {}, None
    for line in text.splitlines():
        if m := re.match(r"mark (\S+) ", line):
            name = m[1]
            out[name] = [0, 0, 0]
        elif name and (m := backdrop_check.LINE.fullmatch(line)) and m[11] == "placed" and m.group(3, 4) != m.group(5, 6):
            ways = []
            for a in (0, 1):
                size = int(m[9 + a])
                way = (int(m[5 + a]) - int(m[3 + a])) % size
                ways.append(min(way, size - way))
            out[name] = [out[name][0] + 1, max(out[name][1], ways[0]), max(out[name][2], ways[1])]
    return out


def live(case, card, presses, a):
    import crosshair_join as join
    import lock_aim
    if a.against or a.sheets or a.scale != 1:
        raise ValueError("a live case takes no --against, --sheets or --scale")
    folder = a.out / case
    weapon = int(case.removeprefix("weapon-")) if case.startswith("weapon-") else None
    scheme = "2.0" if weapon else case.removeprefix("live-")
    words = WEAPON % weapon if weapon else LIVE + at_random(21)
    game = join.build(folder / "program", "pc_lock_live.c", lock_aim.WRAPS)
    with multiprocessing.get_context("fork").Pool(2) as pool:
        waiting = [pool.apply_async(live_run, (game, folder, scheme, words, card, presses, mode)) for mode in ("off", "on")]
        off, on = (w.get() for w in waiting)
    rows = [re.findall(r"^twin .*$", text, re.M) for text in (off, on)]
    if len(rows[0]) < (5400 if weapon else 6000) or len(rows[0]) != len(rows[1]):
        raise ValueError(f"{len(rows[0])} and {len(rows[1])} passes")
    for x, y in zip(*rows, strict=True):
        if x != y:
            raise ValueError(f"first differing pass: {x} vs {y}")
    told, seen = backdrop_check.judge(on), stretches(on)
    print(f"{case}: equal on {len(rows[0])} passes; stretch: moves, widest sideways, up or down: {seen}", flush=True)
    short = {n: seen.get(n) for n, (many, wide, tall) in SEEN[case].items() if n not in seen or seen[n][0] < many or seen[n][1] < wide or seen[n][2] < tall}
    if short or "end" not in seen:
        raise ValueError(f"too little seen: {short}")
    if weapon:
        shots = {int(m[1]) for m in re.finditer(r"^T \d+ (\d+) ", (folder / "on/live.log").read_text(), re.M)}
        print(f"{case}: shots of type {sorted(shots)}", flush=True)
        if 128 + weapon not in shots:
            raise ValueError(f"no shot of weapon {weapon}: {sorted(shots)}")
    return told


def side_by_side(jobs):
    """The runs, each in a process of its own (game_run takes the signals of its main thread), all at once."""
    with multiprocessing.get_context("fork").Pool(len(jobs)) as pool:
        waiting = [pool.apply_async(sp.Run, job) for job in jobs]
        return [w.get() for w in waiting]


def play(case, a):
    press, card, frames, more, both, since, least = CASES[case]
    program = Path("build/pc/pc_game").resolve()
    options = SimpleNamespace(cue=a.cue, timeout=2400)
    opts = game_run.card_args([], "backdrop")
    presses = rf.load_run_presses(rf.repo_file(press, "press", "press file"), "press") if press else []
    if card:
        source, name = card
        spec = source if isinstance(source, dict) else rf.load_cards(source, rf.load_moments(source))["town" if name == "town-continue" else name]
        with open(a.out / "cards.lock", "w") as lock:       # the release cards share most of their chain: made once, not by every case
            if "release_card" in spec:
                fcntl.flock(lock, fcntl.LOCK_EX)
            path, _, _ = frame_card.ensure(name, spec, program, a.cue)
        if case in SEEN:
            return live(case, path, spec["press"][:6], a)
        opts, presses = ["--card1", str(path), "--card1-scratch"], presses or spec["press"]
    if isinstance(more, str):
        more = rf.load_run_presses(rf.repo_file(more, "press", "press file"), "press")
    presses = presses + more
    if a.against:
        return against(case, a, options, program, presses, [*opts, *both], frames)
    jobs = []
    for mode in ("off", "on"):
        args = [*sp.scale_args(a.scale), "--between-trace", *both]
        if mode == "on":
            args += ["--between-draw", "--between-backdrop"]
            if a.sheets:
                args += ["--between-capture", a.sheets, str(a.out / case / "capture.bin")]
        jobs.append((options, program, a.out, case, mode, args, [], presses, opts, frames))
    runs = side_by_side(jobs)
    for run in runs:
        print(run.line(), flush=True)
        wrong = [] if run.ok else [run.text[-1500:]]
        wrong += sp.judge_vulkan(run, [a.scale]) if run.ok else []
        if wrong:
            raise ValueError("; ".join(wrong))
    if runs[0].chain is None or runs[0].chain != runs[1].chain or runs[0].sound != runs[1].sound:
        raise ValueError("the RAM hash chain or the sound differs")
    between_check.twins(runs[0].log, runs[1].log, frames, a.scale, inactive=True)
    told = backdrop_check.judge(runs[1].text, since)
    if told["moved"] < least:
        raise ValueError(f"too little seen: {told}")
    if a.sheets:
        first, last = map(int, a.sheets.split(":"))
        between_check.sheets(a.out / case / "capture.bin", a.out / case / "sheets", first, last, a.scale)
    return told


def against(case, a, options, program, presses, opts, frames):
    """The option off against another build of the game: every pass on the Vulkan renderer, the chain, sound and 40 pictures on the software one."""
    other = a.against.resolve()
    if other.read_bytes() == program.read_bytes():
        raise ValueError(f"{other} is the same program")
    moments = [{"name": f"at-{n}", "spec": f"pass:{n}"} for n in range(frames // 40, frames, frames // 40)]
    for label, args, shots in (("vulkan", [*sp.scale_args(a.scale), "--between-trace"], []), ("software", [], moments)):
        runs = side_by_side([(options, exe, a.out, case, f"{label}-{who}", args, shots, presses, opts, frames)
                             for who, exe in (("other", other), ("this", program))])
        for run in runs:
            print(run.line(), flush=True)
            if not run.ok:
                raise ValueError(run.text[-1500:])
            if label == "vulkan" and (wrong := sp.judge_vulkan(run, [a.scale])):
                raise ValueError("; ".join(wrong))
        if runs[0].chain is None or runs[0].chain != runs[1].chain or runs[0].sound is None or runs[0].sound != runs[1].sound:
            raise ValueError(f"{label}: the RAM hash chain or the sound differs from the other program's")
        if label == "vulkan":
            rows = [between_check.read_log(run.log, frames, a.scale, False)[0] for run in runs]
            for n, (x, y) in enumerate(zip(*rows, strict=True), 1):
                if x != y:
                    raise ValueError(f"the option off: first differing pass {n}: {x} vs {y}")
        for m in shots:
            x, y = (run.picture(m["name"]) for run in runs)
            if x is None or x != y:
                raise ValueError(f"software: the picture at {m['spec']} is missing or differs")
    return f"as {other} on {frames + 1} passes, both renderers, {len(moments)} pictures"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("case", choices=sorted(CASES))
    parser.add_argument("--scale", type=int, choices=(1, 2, 4), default=1)
    parser.add_argument("--sheets", metavar="FIRST:LAST")
    parser.add_argument("--against", type=Path, metavar="PROGRAM")
    parser.add_argument("--cue", default=game_run.DEFAULT_CUE)
    parser.add_argument("--out", type=Path, default=Path("build/pc/backdrop"))
    a = parser.parse_args()
    a.out = a.out.resolve()
    (a.out / a.case).mkdir(parents=True, exist_ok=True)
    try:
        told = play(a.case, a)
    except (ValueError, sp.Problem, frame_card.CardError, rf.SetupError) as e:
        print(f"backdrop_play: FAIL {a.case}: {e}")
        return 1
    print(f"backdrop_play: PASS {a.case}: {told}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
