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


def play(game, home, script, *options, shots=None, timeout=900, more=None):
    """The player's program in a home folder of its own, which the next run may take over."""
    home.mkdir(parents=True, exist_ok=True)
    env = {**DUMMY, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, **(more or {})}
    if shots is not None:
        shots.mkdir(parents=True, exist_ok=True)
        env["LIVE_SHOTS"] = str(shots)
    p = subprocess.run([str(game), "--play", "--no-launcher", "--chd", str(DISC), *([] if "--card1" in options else ["--no-card1"]), "--no-audio",
                        "--trace-state", *options], cwd=ROOT,
                       env=env, capture_output=True, text=True, timeout=timeout)
    return Live(p.stdout, p.stderr, p.returncode)


def played(folder, n, path):
    """A script file; its first line may be `# OPTION...` for the program."""
    text = path.read_text()
    first, _, rest = text.partition("\n")
    options = first[1:].split() if first.startswith("#") else []
    return play(program, folder / f"home{n}", rest if options else text, *options, shots=folder / f"shots{n}")


GAME = {"game.run_and_shoot": 1, "game.fast_loading": 2, "game.save_anywhere": 3, "game.play_timer": 4, "game.skip_cutscenes": 5, "game.mash_text": 6}
SIX = " Down ".join(["{0}"] * 6)     # one press left or right on each row of the Game page
WALKS = ".30 +Up+X .20 ={0}0 +Up+X+A .20 ={0}1 - .20"     # walk, then fire while walking
NEW_GAME = "title~Return .30 Return ?game "
PROMPT = "scene~Z .60 Return .30 =prompt Z:120 .10 =after "
TEXT = "free~Z text~Up =text @8~A:140 =read "        # the first door, and the box behind it


def saved(home):
    """The option rows of the settings file."""
    return dict(re.findall(r"^((?:game|controls)\.\w+)\s*=\s*(\S+)", next((home / "config").rglob("config-2.0.ini")).read_text(), re.M))


def walked(run, name):
    """How far Mega Man came in the 20 passes with the fire button down, walking before and meanwhile."""
    a, b = run.marks[name + "0"], run.marks[name + "1"]
    return abs(int(a["x"]) - int(b["x"])) + abs(int(a["z"]) - int(b["z"]))


def moves(run, a, b):
    return int(run.marks[b]["moves"]) - int(run.marks[a]["moves"])


def timer(mark):
    return re.search(r"\d\d:\d\d:\d\d", mark["overlay"]) is not None


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return build(tmp_path_factory.mktemp("live"))


def ok(run):
    """The run, played to its script's end: a window closed on the way ends with exit code 0 too. tests/test_menu_keys_live.py has the runs it refuses."""
    assert run.code == 0, run.text[-900:] + run.errors[-900:]
    assert "end" in run.marks, "the script did not end: " + run.text[-900:]
    return run


def test_on_from_the_title_off_from_start(game, tmp_path):
    """Every option switched on from the title is saved and acts after a restart; switched off from START it stops acting, and stays off."""
    ok(play(game, tmp_path, f"title~Return .30 Down Down Z ?options .30 1 .20 {SIX.format('Right')} .20 1 .20 1 .20 Down Down Down Down Down Down Down Left Left .20 S ?title .20"))
    rows = saved(tmp_path)
    assert {k: rows.get(k) for k in GAME} == dict.fromkeys(GAME, "on") and rows["controls.button_pictures"] == "ybax", rows

    run = ok(play(game, tmp_path, f"{NEW_GAME}{PROMPT}{TEXT}play~Right,Z .20 =play {WALKS.format('s')} menu~Return .20 =menu "
                  f"Up Up Up .10 Z ?options .30 1 .20 {SIX.format('Left')} .20 1 .20 1 .20 Down Down Down Down Down Down Down Left .20 S ?menu .20 play~Return .30 =off "
                  f"{WALKS.format('u')} menu~Return .20 =menu2"))
    m = run.marks
    assert m["prompt"]["options"].startswith("1111111") and m["off"]["options"].startswith("0010000")     # fast loading: the program's next start
    assert m["prompt"]["owner"] == "1" and "skip: stage 00 scene 01 run fast" in run.errors
    assert "fast wait begin" in run.text + run.errors
    assert timer(m["play"]) and timer(m["menu"]) and not timer(m["off"]) and not timer(m["menu2"])
    mashed = moves(run, "text", "read")
    assert walked(run, "s") > 0 and walked(run, "u") < walked(run, "s") / 2, (walked(run, "s"), walked(run, "u"))
    rows = saved(tmp_path)
    assert all(rows.get(k, "off") == "off" for k in GAME) and rows.get("controls.button_pictures", "shapes") == "shapes", rows

    run = ok(play(game, tmp_path, f"{NEW_GAME}{PROMPT}{TEXT}"))
    assert moves(run, "text", "read") > mashed * 3 // 2, (mashed, moves(run, "text", "read"))     # a mashed line is there at once, not letter by letter
    assert run.marks["prompt"]["options"].startswith("0000000") and "Skip Cutscene" not in run.marks["prompt"]["overlay"]
    assert "run fast" not in run.errors and "fast wait begin" not in run.text + run.errors


def test_on_from_start(game, tmp_path):
    """The same from START: nothing acts before, everything after, Save and Options open and close in turn, and a restart finds them on."""
    run = ok(play(game, tmp_path, f"{NEW_GAME}{PROMPT}{TEXT}play~Right,Z .20 =before {WALKS.format('u')} menu~Return .20 =menu Up Up .10 Z ?options .30 1 .20 "
                  f"{SIX.format('Right')} .20 S ?menu .20 =menuon play~Return .30 =on {WALKS.format('s')} menu~Return .20 Up Up .10 Z ?main6 .60 =save S .60 ?play =back "
                  "menu~Return .20 Up Up Up .10 Z ?options .30 =again S ?menu .20 Up Up .10 Z ?main6 .60 =save2 S .60 ?play =end"))
    m = run.marks
    assert "Skip Cutscene" not in m["prompt"]["overlay"] and "run fast" not in run.errors and not timer(m["before"]) and not timer(m["menu"])
    assert m["on"]["options"].startswith("3101111") and timer(m["menuon"]) and timer(m["on"])
    assert walked(run, "s") > 0 and walked(run, "u") < walked(run, "s") / 2, (walked(run, "s"), walked(run, "u"))
    assert m["save"]["main"] == m["save2"]["main"] == "6" and m["again"]["main"] == "4" and m["back"]["main"] == "3"
    assert {k: saved(tmp_path).get(k) for k in GAME} == dict.fromkeys(GAME, "on")
    slow = moves(run, "text", "read")
    run = ok(play(game, tmp_path, f"{NEW_GAME}{PROMPT}{TEXT}"))
    assert slow > moves(run, "text", "read") * 3 // 2 and "fast wait begin" in run.text + run.errors
    assert run.marks["prompt"]["options"].startswith("3111111") and "Skip Cutscene" in run.marks["prompt"]["overlay"] and "run fast" in run.errors


def test_button_pictures_with_a_gamepad(game, tmp_path):
    """Each value has its own pictures. Auto, which a player starts with, has the shapes for a gamepad that says nothing about itself, and the rest of that texture page is never touched."""
    run = ok(play(game, tmp_path, "*pad title~Return .30 Down Down Z ?options .30 2 .20 =shapes Down Down Down Down Down Down Down Left .20 =xaby Left .20 =ybax Left .20 =back"))
    m = run.marks
    assert m["shapes"]["cells"] == m["back"]["cells"] and len({m[k]["cells"] for k in ("shapes", "ybax", "xaby")}) == 3
    assert len({v["font"] for v in m.values()}) == 1


@pytest.mark.parametrize("pad, kind", [(":045e:028e", "ybax"), (":057e:2009", "xaby"), ("", "shapes")])
def test_a_player_who_chose_nothing_sees_what_is_on_the_gamepad(game, tmp_path, pad, kind):
    """In the texts from the first press on; with the keyboard the names of the keys; and the old way with the option set."""
    script = f"title~Return .30 =keys *pad{pad} .20 Down .20 =pad"
    auto = ok(play(game, tmp_path / "a", script)).marks
    chosen = ok(play(game, tmp_path / "b", script, "--option", f"controls.button_pictures={kind}")).marks
    shapes = ok(play(game, tmp_path / "c", script, "--option", "controls.button_pictures=shapes")).marks
    assert auto["keys"]["cells"] == shapes["keys"]["cells"] != auto["pad"]["cells"] == chosen["pad"]["cells"]
    assert (auto["pad"]["cells"] == shapes["pad"]["cells"]) == (kind == "shapes")


@pytest.mark.parametrize("scheme", ["1.0", "2.0"])
def test_skip_with_the_mouse_and_the_scheme(game, tmp_path, scheme):
    """Holding the prompt's button skips in both schemes. Only 2.0 turns and fires with the mouse, and Options takes the mouse from play: a button
    still held as it closes fires nothing. The click is OK there, so it is made on the last row: it opens the Key bindings page, which changes nothing
    by being opened, and Triangle's key closes that page, then Options."""
    two = scheme == "2.0"
    pick = "Down Down Z ?options .30 2 .20 Right .8 S ?title .20 =set W W " if two else ""
    menu = ("menu~Return .20 W W .10 Space ?options .30 =general 2 .20 =page S S S S S S S S .10 *down .10 =clicked E .10 =page2 E ?menu .20 =inmenu play~Return .10 =closed *up .4 *down .4 =again *up .20 "
            "*pad .20 =n0 *stick:0,-20000 .10 =n1 *stick:0,0 .10") if two else ""
    run = ok(play(game, tmp_path, f"title~Return .30 {pick}Return ?game scene~{'Space' if two else 'Z'} .60 Return .30 =prompt *down .200 =held *up .10 "
                  f"free~{'Space' if two else 'Z'} play~{'Space' if two else 'Z'} .100 =l0 *look:100,0 .3 =l1 *down .4 =shot *up .20 {menu}", "--option", "game.skip_cutscenes=on"))
    m = run.marks
    assert m["prompt"]["owner"] == "1" and "skip: stage 00 scene 01 run fast" in run.errors
    assert (m["l0"]["yaw"] != m["l1"]["yaw"]) == two and (m["shot"]["fire"] != "00") == two
    if two:
        assert saved(tmp_path)["controls.scheme"] == "2.0"
        assert m["general"]["owner"] == m["page"]["owner"] == m["clicked"]["owner"] == m["inmenu"]["owner"] == "2" and m["closed"]["owner"] == "0"
        assert m["closed"]["fire"] == "00" and m["again"]["fire"] != "00" and m["n0"]["pitch"] != m["n1"]["pitch"]
        assert (m["clicked"]["sub"], m["page2"]["sub"], m["page2"]["page"], m["page2"]["row"]) == ("1", "0", "1", "8"), (m["clicked"], m["page2"])


if __name__ == "__main__":      # FOLDER SCRIPT...: plays each script and prints what it saw, to write a new one
    folder = Path(sys.argv[1]).resolve()
    program = build(folder)
    with ThreadPoolExecutor(WORKERS) as pool:
        for n, run in enumerate(pool.map(lambda job: played(folder, job[0], Path(job[1])), enumerate(sys.argv[2:]))):
            print(f"== {sys.argv[2 + n]}: exit {run.code}")
            print("\n".join(line for line in run.text.splitlines() if re.match(r"mark|state|stuck|pc_game: fast", line)))
            print(run.errors)
