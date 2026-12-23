"""Fix flicker switched in the game's own Options screen, and the two scenes the user named played after it: the door scene (from the title) and the
scene after the first boss (from START). docs/pc-options-pages.md; the option itself: docs/design-2.0/flicker.md, F4.

The program runs as a player starts it, without a window, with tools/pc/wrap_probe.c in it: a second GPU that never tears draws the same picture,
so a pass "differs" exactly when the game's own picture is torn. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

from test_pc_overlay import BUILD, DISC, ROOT, build_game

sys.path.insert(0, str(ROOT / "tools/pc"))
import wrap_compare  # noqa: E402

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")
KEY = "graphics.fix_flicker"
ROW = ["UP"] * 3        # from the first row of the Graphics page: its rows go round


def build(folder):
    return build_game(folder, f'#include "{ROOT}/tools/pc/wrap_probe.c"\n#include "{ROOT}/tests/pc_fix_flicker_screen.c"\n',
                      ["pc_hook_frame", "pc_hook_pads_update"])


def play(game, folder, presses, frames, before="off", shadow="on"):
    """One run of a player whose settings file says `before`: the report's file."""
    config = folder / "config/mml-pc/config-2.0.ini"
    config.parent.mkdir(parents=True)
    config.write_text(f"[options]\n{KEY}={before}\n" if before else "[options]\n")
    script, report = folder / "presses", folder / "report"
    script.write_text("\n".join(presses) + "\n")
    env = {**os.environ, "HOME": str(folder), "XDG_CONFIG_HOME": str(folder / "config"), "XDG_DATA_HOME": str(folder / "data"),
           "WRAP_OUT": str(report), "WRAP_HASH": "1", "WRAP_SHADOW": shadow}
    p = subprocess.run([str(game), "--play", "--headless", "--no-launcher", "--chd", str(DISC), "--no-card1", "--no-audio", "--press-file",
                        str(script), "--frames", str(frames)], cwd=ROOT, env=env, capture_output=True, text=True, timeout=3000)
    assert p.returncode == 0, (p.returncode, p.stdout[-1500:], p.stderr[-1500:])
    return report


BOSS = [(int(m[1]), m[2]) for m in re.finditer(r"^pass:(\d+) (.*)$", (ROOT / wrap_compare.LONG["kattelox"][0]).read_text(), re.M)]
# START, its Options, the Graphics page, the row, and out again: passes after the first press
VISIT = [(0, "START"), *[(80 + 20 * i, "UP,4") for i in range(3)], (150, "CROSS"), (210, "R2,4"), (230, "R2,4"),
         *[(250 + 20 * i, f"{b},4") for i, b in enumerate([*ROW, "RIGHT"])], (350, "TRIANGLE"), (400, "START")]


def boss_presses(at, shift):
    """The replay to the scene after the first boss with the visit at pass `at`: its later presses come `shift` passes later."""
    return [f"pass:{p} {b}" for p, b in [*[x for x in BOSS if x[0] < at], *[(at + p, b) for p, b in VISIT], *[(p + shift, b) for p, b in BOSS if p >= at]]]


def lines(report, kind):
    return [{k: v for k, v in re.findall(r"(\w+)=(\S+)", line)} for line in report.read_text().splitlines() if line.startswith(kind + " ")]


if __name__ == "__main__":      # FOLDER PASS...: does the replay still beat the first boss with the visit at this pass?
    folder = Path(sys.argv[1]).resolve()
    program = build(folder)

    def survey(at):
        alone = play(program, folder / f"visit{at}", boss_presses(at, 90000), at + 700, shadow="none")
        states = [(int(a["pass"]), a["main"], a["free"]) for a in lines(alone, "AT") if int(a["pass"]) >= at]
        shut = next((p for p, main, _ in states if main == "4"), None)
        back = next((p for p, main, free in states if shut and p > shut and main == "3" and free == "1"), None)
        if back is None:
            return f"== {at}: the visit does not end: {states}"
        shift = back - shut
        report = play(program, folder / f"boss{at}", boss_presses(at, shift), 16000 + shift)
        rest = [line for line in report.read_text().splitlines() if re.match("AT|LOAD|SUM|END", line) and int((re.search(r"pass=(\d+)", line) or [0, at])[1]) >= at]
        differ = [int(a["pass"]) for a in lines(report, "DIFF") if int(a["pass"]) > back]
        return "\n".join([f"== {at}: shut {shut}, back {back}", *rest, f"differ after it: {len(differ)}, {differ[:1]} to {differ[-1:]}"])

    with ThreadPoolExecutor(8) as pool:
        print("\n".join(pool.map(survey, map(int, sys.argv[2:]))))
