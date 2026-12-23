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


if __name__ == "__main__":      # FOLDER: where Mega Man is free around the first boss, to choose the moment of the visit
    folder = Path(sys.argv[1]).resolve()
    program = build(folder)
    boss = (ROOT / wrap_compare.LONG["kattelox"][0]).read_text().splitlines()
    presses = [line for line in boss if line.startswith("pass:")]
    title = ["cd:9+400 START", "cd:9+480 DOWN,4", "cd:9+540 DOWN,4", "cd:9+600 CROSS", "cd:9+640 R2,4", "cd:9+660 R2,4",
             *[f"cd:9+{680 + 20 * i} {b},4" for i, b in enumerate([*ROW, "RIGHT"])], "cd:9+800 TRIANGLE", "cd:9+860 UP,4", "cd:9+900 UP,4", "cd:9+1000 START"]
    with ThreadPoolExecutor(2) as pool:
        for name, run in {"boss": pool.submit(play, program, folder / "boss", presses, 15900),
                          "title": pool.submit(play, program, folder / "title", title, 7000)}.items():
            lines = run.result().read_text().splitlines()
            print(f"== {name}")
            print("\n".join(line for line in lines if re.match("AT|SUM|END", line)))
            differ = [int(n) for n in re.findall(r"^DIFF pass=(\d+)", "\n".join(lines), re.M)]
            print("differ:", " ".join(f"{n}" for i, n in enumerate(differ) if i == 0 or n - differ[i - 1] > 2 or i + 1 == len(differ) or differ[i + 1] - n > 2))
