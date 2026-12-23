"""The options of the 2.0 pages, switched in the game's own menus by a player at the keyboard, and what each then does (docs/pc-options-pages.md).

The program runs as a player starts it, with a window of SDL's dummy driver; tests/pc_options_live.c is the player. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

from test_pc_overlay import BUILD, DISC, DUMMY, ROOT, build_game

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")
WRAPS = ["pc_hook_frame", "pc_video_open_player", "pc_video_set_overlay", "pc_input_set_screen", "SDL_RenderPresent"]
WORKERS = min(8, len(os.sched_getaffinity(0)))


def build(folder):
    return build_game(folder, (ROOT / "tests/pc_options_live.c").read_text(), WRAPS)


class Live:
    """One run's lines: `mark` by name, `state`, and what the program said."""
    def __init__(self, text, errors, code):
        self.text, self.errors, self.code = text, errors, code
        self.marks = {m[1]: dict(re.findall(r"(\w+)=(\[.*?\]|\S+)", m[2])) for m in re.finditer(r"^mark (\S+) (.*)$", text, re.M)}


def play(game, home, script, *options, shots=None):
    """The player's program in a home folder of its own, which the next run may take over."""
    home.mkdir(parents=True, exist_ok=True)
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script}
    if shots is not None:
        shots.mkdir(parents=True, exist_ok=True)
        env["LIVE_SHOTS"] = str(shots)
    p = subprocess.run([str(game), "--play", "--no-launcher", "--chd", str(DISC), *([] if "--card1" in options else ["--no-card1"]), "--no-audio",
                        "--trace-state", *options], cwd=ROOT,
                       env=env, capture_output=True, text=True, timeout=900)
    return Live(p.stdout, p.stderr, p.returncode)


def played(folder, n, path):
    """A script file; its first line may be `# OPTION...` for the program."""
    text = path.read_text()
    first, _, rest = text.partition("\n")
    options = first[1:].split() if first.startswith("#") else []
    return play(program, folder / f"home{n}", rest if options else text, *options, shots=folder / f"shots{n}")


if __name__ == "__main__":      # FOLDER SCRIPT...: plays each script and prints what it saw, to write a new one
    folder = Path(sys.argv[1]).resolve()
    program = build(folder)
    with ThreadPoolExecutor(WORKERS) as pool:
        for n, run in enumerate(pool.map(lambda job: played(folder, job[0], Path(job[1])), enumerate(sys.argv[2:]))):
            print(f"== {sys.argv[2 + n]}: exit {run.code}")
            print("\n".join(line for line in run.text.splitlines() if re.match(r"mark|state|stuck|pc_game: fast", line)))
            print(run.errors)
