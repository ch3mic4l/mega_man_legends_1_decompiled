"""The sky in between, in the game: two runs of one replay that differ only in `--between-draw --between-backdrop`.

    .venv/bin/python tools/pc/backdrop_play.py CASE [--scale N] [--sheets FIRST:LAST] [--cue CUE] [--out DIR]

Needs `make pc-vk-game`, the disc image and a Vulkan driver; a job, MJS --game-data. The case's card is made first if it needs one.
Both runs trace every pass (RAM hash, live picture, scratchpad); tools/pc/between_check.py `twins` compares them all, and
tools/pc/backdrop_check.py judges every place the second run printed. --sheets keeps the pictures of those passes (the game's, the one
in between, the game's next) under --out: game pictures, never commit them. Exit 0, or 1 with the first difference.
"""
import argparse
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


# name: (press file, card, passes, presses after it, least layers' pictures that moved)
CASES = {
    "opening": ("config/pc_play_death.press", None, 7000, [], 1),
    "ruin": ("config/pc_play_death.press", None, 3000, moved(TURN, "pass:", 1420) + moved(MENU, "pass:", 1900) + noise(5, "pass:", 2450, 500), 0),
    "journey": ("config/pc_play_town.press", None, 26700, [], 100),
    "town": (None, "town", 5200, moved(TURN, "cd:11+", 1800) + moved(MENU, "cd:11+", 2300) + noise(7, "cd:11+", 2850, 900), 100),
    "ending": (None, "ending-from-win", 9000, [], 1),
    "airfight": (None, "clozer-flight", 4000, noise(9, "cd:11+", 1500, 900), 1),
}


def play(case, a):
    press, card, frames, more, least = CASES[case]
    program = Path("build/pc/pc_game").resolve()
    options = SimpleNamespace(cue=a.cue, timeout=2400)
    opts = game_run.card_args([], "backdrop")
    presses = rf.load_run_presses(rf.repo_file(press, "press", "press file"), "press") if press else []
    if card:
        spec = rf.load_cards(FRAME, rf.load_moments(FRAME))[card]
        path, _, _ = frame_card.ensure(card, spec, program, a.cue)
        opts, presses = ["--card1", str(path), "--card1-scratch"], spec["press"]
    if more and press:
        first = int(more[0]["spec"].removeprefix("pass:"))
        presses = [p for p in presses if not p["spec"].startswith("pass:") or int(p["spec"].removeprefix("pass:")) + p["hold"] < first]
    runs = []
    for mode in ("off", "on"):
        args = [*sp.scale_args(a.scale), "--between-trace"]
        if mode == "on":
            args += ["--between-draw", "--between-backdrop"]
            if a.sheets:
                args += ["--between-capture", a.sheets, str(a.out / case / "capture.bin")]
        run = sp.Run(options, program, a.out, case, mode, args, [], presses + more, opts, frames)
        print(run.line(), flush=True)
        wrong = [] if run.ok else [run.text[-1500:]]
        wrong += sp.judge_vulkan(run, [a.scale]) if run.ok else []
        if wrong:
            raise ValueError("; ".join(wrong))
        runs.append(run)
    if runs[0].chain is None or runs[0].chain != runs[1].chain or runs[0].sound != runs[1].sound:
        raise ValueError("the RAM hash chain or the sound differs")
    between_check.twins(runs[0].log, runs[1].log, frames, a.scale, inactive=True)
    told = backdrop_check.judge(runs[1].text)
    if told["moved"] < least:
        raise ValueError(f"too little seen: {told}")
    if a.sheets:
        first, last = map(int, a.sheets.split(":"))
        between_check.sheets(a.out / case / "capture.bin", a.out / case / "sheets", first, last, a.scale)
    return told


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("case", choices=sorted(CASES))
    parser.add_argument("--scale", type=int, choices=(1, 2, 4), default=1)
    parser.add_argument("--sheets", metavar="FIRST:LAST")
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
