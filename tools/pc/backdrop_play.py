"""The sky in between, in the game: two runs of one replay that differ only in `--between-draw --between-backdrop`.

    .venv/bin/python tools/pc/backdrop_play.py CASE [--scale N] [--sheets FIRST:LAST] [--against PROGRAM] [--cue CUE] [--out DIR]

Needs `make pc-vk-game`, the disc image and a Vulkan driver; a job, MJS --game-data. The case's card is made first if it needs one.
Both runs trace every pass (RAM hash, live picture, scratchpad); tools/pc/between_check.py `twins` compares them all, and
tools/pc/backdrop_check.py judges every place the second run printed. --sheets keeps the pictures of those passes (the game's, the one
in between, the game's next) under --out: game pictures, never commit them. --against PROGRAM (a pc_game built elsewhere, for the option off): the same replay with both programs instead, without the switches, once on
each renderer: every pass equal on the Vulkan one, the RAM hash chain, the sound and pictures on the software one.
Exit 0, or 1 with the first difference, also when the scene itself moved fewer layers than the case asks for.
"""
import argparse
import fcntl
import multiprocessing
import random
import sys
from pathlib import Path
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parent))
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


SHOPS = "config/pc_scale_play_moments.yaml"
# the card config/pc_play_savepoint.press names in its head: the support car's menu, then the save screen
SAVE = {"press_file": "config/pc_play_citygate.press", "save_at": "pass:26560", "entry": 1, "pos": "-3306,-1,1664,1024", "car": "3,1"}
# name: press file or None, card (a moments file and its name) or None, passes, presses after the route's own, arguments of both runs,
# the pass from which the scene's own sky counts (the title's layers move before it), and at least so many layers' pictures with a move
CASES = {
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
    "takeoff": (None, (FRAME, "island-top"), 22600, [], [], 5094, 100),
    "ending": (None, (FRAME, "ending-from-win"), 9000, [], [], 5094, 100),
}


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
        spec = source if isinstance(source, dict) else rf.load_cards(source, rf.load_moments(source))[name]
        with open(a.out / "cards.lock", "w") as lock:       # the release cards share most of their chain: made once, not by every case
            if "release_card" in spec:
                fcntl.flock(lock, fcntl.LOCK_EX)
            path, _, _ = frame_card.ensure(name, spec, program, a.cue)
        opts, presses = ["--card1", str(path), "--card1-scratch"], presses or spec["press"]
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
