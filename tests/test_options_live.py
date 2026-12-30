"""The options of the 2.0 pages, switched in the game's own menus by a player at the keyboard, and what each then does (docs/pc-options-pages.md).

The program runs as a player starts it, with a window of SDL's dummy driver; tests/pc_options_live.c is the player. Needs `make pc` and the disc."""
from concurrent.futures import ThreadPoolExecutor
import os
import random
from pathlib import Path
import re
import subprocess
import threading
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import original
from test_pc_overlay import BUILD, DISC, DUMMY, ROOT, build_game

pytestmark = pytest.mark.skipif(not (BUILD / "pc_game").is_file() or not DISC.is_file(), reason="make pc and the disc first")
WRAPS = ["pc_hook_frame", "pc_video_open_player", "pc_video_set_overlay", "pc_input_set_screen", "SDL_RenderPresent",
         "pc_video_present", "vkback_set_picture", "vkback_start", "pc_options_menu_pass", "pc_hook_key_name", "pc_input_steer", "pc_input_handle_event",
         "SDL_WaitEventTimeout"]
WORKERS = min(8, len(os.sched_getaffinity(0)))


def build(folder):
    return build_game(folder, (ROOT / "tests/pc_options_live.c").read_text(), WRAPS)


class Live:
    """One run's lines: `mark` by name, `state`, and what the program said."""
    def __init__(self, text, errors, code):
        self.text, self.errors, self.code = text, errors, code
        self.marks = {m[1]: dict(re.findall(r"(\w+)=(\[.*?\]|\S+)", m[2])) for m in re.finditer(r"^mark (\S+) (.*)$", text, re.M)}


def play(game, home, script, *options, shots=None, driver=DUMMY, timeout=900, new=False, more=None, heard=None):
    """The player's program in a home folder of its own, which the next run may take over. Its settings start as 1.0's; `new`: there are none.
    heard(line): called with each line of stderr at the moment the program writes it, the program still running."""
    home.mkdir(parents=True, exist_ok=True)
    settings = home / "config/mml-pc/config-2.0.ini"
    if not new and not settings.exists():
        settings.parent.mkdir(parents=True, exist_ok=True)
        settings.write_text(original.CONFIG)
    env = {**driver, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"), "LIVE": script, **(more or {})}
    if shots is not None:
        shots.mkdir(parents=True, exist_ok=True)
        env["LIVE_SHOTS"] = str(shots)
    mode = [] if "--window" in options else ["--play"]
    words = [str(game), *mode, "--no-launcher", "--chd", str(DISC), *([] if new or "--card1" in options else ["--no-card1"]), "--no-audio",
             "--trace-state", *options]
    if heard is None:
        p = subprocess.run(words, cwd=ROOT, env=env, capture_output=True, text=True, timeout=timeout)
        return Live(p.stdout, p.stderr, p.returncode)
    with open(home / "stdout", "w+") as kept, subprocess.Popen(words, cwd=ROOT, env=env, stdout=kept, stderr=subprocess.PIPE, text=True) as p:
        late = threading.Timer(timeout, p.kill)     # a run that hangs ends as a failed one
        late.start()
        try:
            lines = []
            for line in p.stderr:
                lines.append(line)
                heard(line)
            code = p.wait()
        finally:
            late.cancel()
        kept.seek(0)
        return Live(kept.read(), "".join(lines), code)


def away(run):
    """The `away` lines of a run, one for each *away of its script."""
    lines = re.findall(r"^away (.*)$", run.text, re.M)
    got = [{k: int(v) for k, v in re.findall(r"(\w+)=(-?\d+)", line)} for line in lines]
    assert all(tuple(g) == ("pass", "ms", "took", "passes", "waits", "rel", "cursor") for g in got), f"unparsed: {lines}"
    return got


def went_on(line):
    """What an `away` line says against Pause in background, or None: from the loss of the focus to its return no pass was computed (the one in
    which it returns is the 1), the return came by real time, and meanwhile the mouse was free."""
    if line["passes"] != 1 or line["waits"] < 1:
        return "the game went on without the focus"
    if line["took"] < line["ms"]:
        return "the game went on before the focus was back"
    if line["rel"] != 0 or line["cursor"] != 1:
        return "the mouse was not free without the focus"
    return None


def played(folder, n, path):
    """A script file; its first line may be `# OPTION...` for the program, `# new OPTION...` for a new player's start."""
    text = path.read_text()
    first, _, rest = text.partition("\n")
    options = first[1:].split() if first.startswith("#") else []
    new = options[:1] == ["new"]
    return play(program, folder / f"home{n}", rest if options else text, *options[new:], shots=folder / f"shots{n}", new=new)


GAME = {"game.run_and_shoot": 1, "game.fast_loading": 2, "game.save_anywhere": 3, "game.play_timer": 4, "game.skip_cutscenes": 5, "game.mash_text": 6, "game.long_drops": 11, "game.pause_background": 12}
TIMER = "game.play_timer"       # a valid option that stands on no page (the user, 2026-12-29): it stays as the file or the default has it
PAGE = [key for key in GAME if key != TIMER]        # the seven rows of the Game page, top to bottom
GAME_PRESSES = " Down ".join(["{0}"] * len(PAGE))
PICTURES = " ".join(["Down"] * 8)       # on the Controls page: down to Button pictures, the ninth row since Crosshair
WALKS = ".30 +Up+X .20 ={0}0 +Up+X+A .20 ={0}1 - .20"     # walk, then fire while walking
NEW_GAME = "title~Return .30 Return ?game "
# Also imported as PROMPT by the bindings-page walk. No OK press until control returns.
OPENING = "scene~Z .160 =opening Return .30 =fade ?free =control "
PROMPT = OPENING
TEXT = "free~Z text~Up =text @8~A:140 =read "        # the first door, and the box behind it


def saved(home):
    """The option rows of the settings file."""
    return dict(re.findall(r"^((?:game|controls|graphics)\.\w+)\s*=\s*(\S+)", next((home / "config").rglob("config-2.0.ini")).read_text(), re.M))


def walked(run, name):
    """How far Mega Man came in the 20 passes with the fire button down, walking before and meanwhile."""
    a, b = run.marks[name + "0"], run.marks[name + "1"]
    return abs(int(a["x"]) - int(b["x"])) + abs(int(a["z"]) - int(b["z"]))


def moves(run, a, b):
    return int(run.marks[b]["moves"]) - int(run.marks[a]["moves"])


def timer(mark):
    return re.search(r"\d\d:\d\d:\d\d", mark["overlay"]) is not None


def no_clock(run):
    """Every list of things drawn over the picture, from the run's start to its last mark (tests/pc_options_live.c counts them as they are handed
    to the window): none held the play time's line, none was too long to judge, and there were some."""
    last = max(run.marks.values(), key=lambda m: int(m["sets"]))
    assert int(last["sets"]) > 100, last["sets"]
    return int(last["clocks"]) == 0 and int(last["full"]) == 0


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return build(tmp_path_factory.mktemp("live"))


def ok(run):
    """The run, played to its script's end: a window closed on the way ends with exit code 0 too. tests/test_menu_keys_live.py has the runs it refuses."""
    assert run.code == 0, run.text[-900:] + run.errors[-900:]
    assert "end" in run.marks, "the script did not end: " + run.text[-900:]
    return run


def opening_exit(run):
    """One Start in 00/01 reaches player control within the opening load, without holding OK."""
    before, fade, control = (run.marks[name] for name in ("opening", "fade", "control"))
    assert before["stage"] == "0" and before["scene"].endswith("/01") and not before["scene"].startswith("0/")
    assert "opening prompt active" not in run.errors
    assert control["stage"] == "0" and control["scene"] == "0/01" and control["main"] == "3"
    assert fade["owner"] == "0" and "Skip Cutscene" not in fade["overlay"]
    assert "run fast" not in run.errors
    assert 0 < int(control["pass"]) - int(before["pass"]) < 240


def test_on_from_the_title_off_from_start(game, tmp_path):
    """Every option switched on from the title is saved and acts after a restart; switched off from START it stops acting, and stays off."""
    ok(play(game, tmp_path, f"title~Return .30 Down Down Z ?options .30 1 .20 {GAME_PRESSES.format('Right')} .20 1 .20 1 .20 {PICTURES} Left Left .20 S ?title .20"))
    rows = saved(tmp_path)
    assert {k: rows.get(k) for k in PAGE} == dict.fromkeys(PAGE, "on") and rows["controls.button_pictures"] == "ybax", rows
    assert rows[TIMER] == "off"     # the old file's own line: no page changes it, and the save does not lose it

    run = ok(play(game, tmp_path, f"{NEW_GAME}{OPENING}{TEXT}play~Right,Z .20 =play {WALKS.format('s')} menu~Return .20 =menu "
                  f"Up Up Up Up .10 Z ?options .30 1 .20 {GAME_PRESSES.format('Left')} .20 1 .20 1 .20 {PICTURES} Left .20 S ?menu .20 play~Return .30 =off "
                  f"{WALKS.format('u')} menu~Return .20 =menu2"))
    m = run.marks
    assert m["fade"]["options"][11:] == "11" and m["off"]["options"][11:] == "00"
    assert m["fade"]["options"].startswith("1111011") and m["off"]["options"].startswith("0010000")     # fast loading: the program's next start; the timer's line: the file's off
    opening_exit(run)
    assert "fast wait begin" in run.text + run.errors
    assert not any(timer(m[k]) for k in ("play", "menu", "off", "menu2")) and no_clock(run)
    mashed = moves(run, "text", "read")
    assert walked(run, "s") > 0 and walked(run, "u") < walked(run, "s") / 2, (walked(run, "s"), walked(run, "u"))
    rows = saved(tmp_path)
    assert all(rows.get(k, "off") == "off" for k in GAME) and rows.get("controls.button_pictures", "shapes") == "shapes", rows

    run = ok(play(game, tmp_path, f"{NEW_GAME}{OPENING}{TEXT}"))
    assert moves(run, "text", "read") > mashed * 3 // 2, (mashed, moves(run, "text", "read"))     # a mashed line is there at once, not letter by letter
    assert run.marks["fade"]["options"][11:] == "00"
    opening_exit(run)
    assert run.marks["fade"]["options"].startswith("0000000")
    assert "run fast" not in run.errors and "fast wait begin" not in run.text + run.errors


def test_on_from_start(game, tmp_path):
    """The same from START: nothing acts before, everything after, Save and Options open and close in turn, and a restart finds them on."""
    run = ok(play(game, tmp_path, f"{NEW_GAME}{OPENING}{TEXT}play~Right,Z .20 =before {WALKS.format('u')} menu~Return .20 =menu Up Up Up .10 Z ?options .30 1 .20 "
                  f"{GAME_PRESSES.format('Right')} .20 S ?menu .20 =menuon play~Return .30 =on {WALKS.format('s')} menu~Return .20 Up Up Up .10 Z ?main6 .60 =save S .60 ?play =back "
                  "menu~Return .20 Up Up Up Up .10 Z ?options .30 =again S ?menu .20 Up Up Up .10 Z ?main6 .60 =save2 S .60 ?play =end"))
    m = run.marks
    opening_exit(run)
    assert not any(timer(m[k]) for k in ("before", "menu", "menuon", "on", "save", "again", "save2")) and no_clock(run)     # START, the save list: the game's own time only
    assert m["on"]["options"].startswith("3101011")
    assert walked(run, "s") > 0 and walked(run, "u") < walked(run, "s") / 2, (walked(run, "s"), walked(run, "u"))
    assert m["save"]["main"] == m["save2"]["main"] == "6" and m["again"]["main"] == "4" and m["back"]["main"] == "3"
    assert {k: saved(tmp_path).get(k) for k in PAGE} == dict.fromkeys(PAGE, "on") and saved(tmp_path)[TIMER] == "off"
    slow = moves(run, "text", "read")
    run = ok(play(game, tmp_path, f"{NEW_GAME}{OPENING}{TEXT}"))
    assert slow > moves(run, "text", "read") * 3 // 2 and "fast wait begin" in run.text + run.errors
    assert run.marks["fade"]["options"][11:] == "11"
    opening_exit(run)
    assert run.marks["fade"]["options"].startswith("3111011")


def test_a_new_players_defaults_and_a_choice_of_the_old_way(game, tmp_path):
    """No settings: scheme 2.0 and the eight Game options, seven of them rows of the Game page. All eight of the pages put back to 1.0's in the Options screen are written and there at the next start; so are the new
    ones chosen again. A choice from START is written the same way."""
    old, new = dict(dict.fromkeys(PAGE, "off"), **{"controls.scheme": "1.0"}), dict(dict.fromkeys(PAGE, "on"), **{"controls.scheme": "2.0"})
    run = ok(play(game, tmp_path, f"title~Return .30 =fresh S S .10 Space ?options .30 =page 2 .20 A .20 2 .20 2 .20 {GAME_PRESSES.format('A').replace('Down', 'S')} .20 E ?title .30 =off",
                  new=True))
    assert run.marks["fresh"]["options"][1:8] == "1111111" and run.marks["fresh"]["options"][11:] == "11" and run.marks["page"]["owner"] == "2" and run.marks["page"]["captured"] == "0"
    assert saved(tmp_path) == old
    run = ok(play(game, tmp_path, f"title~Return .30 =kept Down Down .10 Z ?options .30 2 .20 Right .20 2 .20 2 .20 {GAME_PRESSES.format('Right')} .20 S ?title .30", new=True))
    # the timer's line: nobody chose, and no page can: a player's default
    assert run.marks["kept"]["options"][1:8] == "0001000" and  run.marks["kept"]["options"][11:] == "00" and "fast loading" not in run.text + run.errors
    assert saved(tmp_path) == new
    run = ok(play(game, tmp_path, f"title~Return .30 =again Return ?game scene~Space .60 Return .30 Space:120 .10 free~Space text~W @8~F:400 .30 D .10 Space "
                  f"play~D,Space menu~Return .20 W W W W .10 Space ?options .30 2 .20 A .20 E ?menu .20 =old", new=True))
    assert run.marks["again"]["options"][1:8] == "1111111" and run.marks["again"]["options"][11:] == "11" and run.marks["old"]["options"][7] == "0"
    assert saved(tmp_path) == {**new, "controls.scheme": "1.0"}


def test_every_way_to_start_has_its_defaults(game, tmp_path):
    """The nine options as the running game reads them (the scheme, then the Game page), for each way in: a player's start has the new ones where nobody
    chose, a run without --play has 1.0's, whatever the settings file says; 1.0 chosen stays, over restarts and out of a copied 1.0 file."""
    disc = ["--chd", str(DISC), "--no-audio"]
    no_flags = f"[game]\ndisc={DISC}\n[launcher]\nskip=1\n"
    old = original.CONFIG
    new, none = "111111111", "000000000"
    ways = {        # name: (what it reads, arguments, config-2.0.ini, 1.0's config.ini)
        "play": (new, ["--play", *disc], None, None),
        "play_no_launcher": (new, ["--play", "--no-launcher", *disc], None, None),
        "play_last": (new, [*disc, "--play"], None, None),
        "play_headless": (new, ["--play", "--headless", *disc], None, None),
        "play_fullscreen": (new, ["--play", "--fullscreen", *disc], None, None),
        "no_arguments": (new, [], no_flags, None),
        "no_launcher_alone": (new, ["--no-launcher"], no_flags, None),
        "other_settings": (new, ["--play", *disc], "[audio]\nvolume=60\n[options]\n", None),
        "empty_settings": (new, ["--play", *disc], "", None),
        "copied_settings": (new, ["--play", *disc], None, "[audio]\nvolume=60\n[keyboard]\ncross=F\n"),
        "scheme_by_flag": ("0" + new[1:], ["--play", *disc, "--option", "controls.scheme=1.0"], None, None),
        "loading_by_flag": ("110111111", ["--play", *disc, "--option", "game.fast_loading=off"], None, None),
        "scheme_chosen": ("0" + new[1:], ["--play", *disc], "[options]\ncontrols.scheme=1.0\n", None),
        "scheme_copied": ("0" + new[1:], ["--play", *disc], None, "[options]\ncontrols.scheme=1.0\n"),
        "all_chosen": (none, ["--play", *disc], old, None),
        "all_chosen_no_arguments": (none, [], old + no_flags, None),
        "developer": (none, disc, None, None),
        "developer_window": (none, ["--window", *disc], None, None),
        "developer_no_launcher": (none, ["--no-launcher", *disc], None, None),
        "developer_frames": (none, ["--frames", "100", *disc], None, None),
        "developer_beside_settings": (none, disc, "[options]\ncontrols.scheme=2.0\ngame.mash_text=on\n", None),
        "drops_by_flag": ("111111101", ["--play", *disc, "--option", "game.long_drops=off"], None, None),
        "pause_by_flag": ("111111110", ["--play", *disc, "--option", "game.pause_background=off"], None, None),
        "developer_option": ("100000000", [*disc, "--option", "controls.scheme=2.0"], None, None)}

    def read(name):
        want, args, settings, legacy = ways[name]
        folder = tmp_path / name / "config/mml-pc"
        folder.mkdir(parents=True)
        for file, text in (("config-2.0.ini", settings), ("config.ini", legacy)):
            if text is not None:
                (folder / file).write_text(text)
        env = {**DUMMY, "HOME": str(tmp_path / name), "XDG_CONFIG_HOME": str(tmp_path / name / "config"), "XDG_DATA_HOME": str(tmp_path / name / "data"), "LIVE": ".20 =m"}
        got = []
        for _ in range(2):      # the second start finds what the first one left
            p = subprocess.run([str(game), *args], cwd=ROOT, env=env, capture_output=True, text=True, timeout=300)
            m = re.search(r"^mark m .*options=(\d+)", p.stdout, re.M)
            got.append(m[1][7] + "".join(m[1][i] for i in GAME.values()) if m and p.returncode == 0 else (p.stdout + p.stderr)[-400:])
        return got

    with ThreadPoolExecutor(min(4, len(os.sched_getaffinity(0)))) as pool:
        got = dict(zip(ways, pool.map(read, ways)))
    assert got == {name: [way[0]] * 2 for name, way in ways.items()}


def test_button_pictures_with_a_gamepad(game, tmp_path):
    """Each value has its own pictures. Auto, which a player starts with, has the shapes for a gamepad that says nothing about itself, and the rest of that texture page is never touched."""
    run = ok(play(game, tmp_path, "*pad title~Return .30 Down Down Z ?options .30 2 .20 =shapes " + PICTURES + " Left .20 =xaby Left .20 =ybax Left .20 =back"))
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
    menu = ("menu~Return .20 W W W .10 Space ?options .30 =general 2 .20 =page S S S S S S S S S .10 *down .10 =clicked E .10 =page2 E ?menu .20 =inmenu play~Return .10 =closed *up .4 *down .4 =again *up .20 "
            "*pad .20 =n0 *stick:0,-20000 .10 =n1 *stick:0,0 .10") if two else ""
    run = ok(play(game, tmp_path, f"title~Return .30 {pick}Return ?game scene~{'Space' if two else 'Z'} .160 =opening Return .30 =fade ?free =control "
                  f"free~{'Space' if two else 'Z'} play~{'Space' if two else 'Z'} .100 =l0 *look:100,0 .3 =l1 *down .4 =shot *up .20 {menu}", "--option", "game.skip_cutscenes=on"))
    m = run.marks
    opening_exit(run)
    assert (m["l0"]["yaw"] != m["l1"]["yaw"]) == two and (m["shot"]["fire"] != "00") == two
    if two:
        assert saved(tmp_path)["controls.scheme"] == "2.0"
        assert m["general"]["owner"] == m["page"]["owner"] == m["clicked"]["owner"] == m["inmenu"]["owner"] == "2" and m["closed"]["owner"] == "0"
        assert m["closed"]["fire"] == "00" and m["again"]["fire"] != "00" and m["n0"]["pitch"] != m["n1"]["pitch"]
        assert (m["clicked"]["sub"], m["page2"]["sub"], m["page2"]["page"], m["page2"]["row"]) == ("1", "0", "1", "8"), (m["clicked"], m["page2"])


    # Follow the recorded boss fight in 1.0. Switch only once the boss is down.
    switch = "*modern " if two else ""
    script = f".13700 ?scene {switch}.20 =before Return .30 =prompt *down .200 =held *up .10 ?free =back"
    run = ok(play(game, tmp_path / "boss", script, "--jev-record", "--jev-log", f"build/pc/skip-{os.getpid()}-{scheme}.pad",
                  "--press-file", "config/pc_play_kattelox.press", "--option", "game.skip_cutscenes=on"))
    prompt = run.marks["prompt"]
    assert prompt["stage"] == "0" and prompt["scene"] == "1/03" and prompt["options"][7] == str(int(two))
    assert prompt["owner"] == "1" and "Skip Cutscene" in prompt["overlay"]
    assert "skip: stage 00 scene 03 run fast" in run.errors and run.marks["back"]["scene"] == "0/03"


def test_a_quit_question_is_answered_only_when_the_script_says_so(game, tmp_path):
    """The Quit question holds the game and with it the script (tests/pc_options_live.c). `*questions` answers each one with Escape (No) and the run
    goes on; `*question` answers the next one only; without either the run ends red (exit 7, `stuck question`) instead of hanging or passing."""
    ask = "menu~Return .20 Up Up .10 Z .65 "            # START, Quit game (two entries up; Options is three), OK
    start = f"{NEW_GAME}free~Z play~Right,Z .20 "
    run = ok(play(game, tmp_path / "all", f"*questions {start}{ask}=one play~Return .30 {ask}=two play~Return .30 =play"))
    asked = re.findall(r"^mark question pass=(\d+)", run.text, re.M)
    assert len(asked) == 2 and all("Quit the game?" not in run.marks[k]["overlay"] for k in ("one", "two", "play")), (asked, run.marks)
    assert int(asked[0]) < int(run.marks["one"]["pass"]) <= int(asked[1]) < int(run.marks["two"]["pass"])
    for name, word, marks in (("none", "", 0), ("next", "*question ", 1)):
        run = play(game, tmp_path / name, f"{word}{start}{ask}=one play~Return .30 {ask}=two")
        assert run.code == 7 and "stuck question" in run.text and "two" not in run.marks and ("one" in run.marks) == bool(marks), (name, run.code, run.text[-600:])
        assert len(re.findall(r"^mark question ", run.text, re.M)) == marks


def test_a_script_that_waits_for_the_focus_for_ever_ends_and_says_why(game, tmp_path):
    """A player's start pauses without the focus, so a script that counts passes there would never give it back: it ends by its own
    guard with the reason (how long that takes in all is the machine's: the way to `before` is most of it, and no limit is set here). With the option off the same script goes on, and *away comes back by itself. A word *away cannot mean is refused."""
    script = "?start .20 =before *blur .5 =blur *focus .5 =focus"
    run = play(game, tmp_path / "stuck", script, new=True)      # a script that never ends: TimeoutExpired, the limit every script here has
    stood = [tuple(map(int, m)) for m in re.findall(r"^live: stood still (\d+) ms, (\d+) ms at the look before, the guard is (\d+) ms$", run.errors, re.M)]
    print("stuck:", stood)
    assert len(stood) == 1 and stood[0][1] <= stood[0][2] < stood[0][0] and stood[0][2] == 15000, stood        # at its first look past its time
    assert run.code == 7 and "stuck focus " in run.text and set(run.marks) == {"before"}, (run.code, run.marks.keys())
    assert "live: the game waits for the window's focus (Pause in background is on)" in run.errors and "stopped before `.5`" in run.errors, run.errors[-600:]
    on = ok(play(game, tmp_path / "off", script, "--option", "game.pause_background=off", new=True))
    assert on.marks["before"]["options"][12] == "0" and {"blur", "focus"} <= set(on.marks)
    back = ok(play(game, tmp_path / "away", "?start .20 =before *away:1500 .5 =focus", new=True))
    assert back.marks["before"]["options"][12] == "1" and [went_on(a) for a in away(back)] == [None], away(back)
    random_player = "*returns " + script.replace("=focus", "*blur .5 *focus .5 =focus")      # the game may stand still at any *blur, and goes on by itself
    runs = [ok(play(game, tmp_path / f"returns{n}", random_player, new=True)) for n in range(2)]
    assert all(r.marks["before"]["options"][12] == "1" and {"blur", "focus"} <= set(r.marks) for r in runs)
    assert runs[0].marks["focus"]["pass"] == runs[1].marks["focus"]["pass"]
    for word in ("*away", "*away:", "*away:99", "*away:10001", "*away:500x", "*away:500:3", "*away:500:3,4,5"):
        run = play(game, tmp_path / "bad", f"?start .20 {word} =never", new=True)
        assert run.code == 8 and f"live: {word}: *away:MS" in run.errors and "never" not in run.marks, (word, run.code, run.errors[-300:])


@pytest.fixture(scope="module")
def quit_game(tmp_path_factory):
    probe = "#define LIVE_OWN_PRESENT 1\n" + "\n".join((ROOT / "tests" / name).read_text() for name in ("pc_options_live.c", "pc_quit_live.c"))
    return build_game(tmp_path_factory.mktemp("quit"), probe, [*WRAPS, "pc_video_pump"])


@pytest.mark.parametrize("case", ["keyboard", "mouse", "pad", "start", "save", "window"])
def test_confirm(quit_game, tmp_path, monkeypatch, case):
    shots = Path(os.environ.get("QUIT_SHOTS", tmp_path)) / case
    options = ["--scale", "2"]
    if case in ("keyboard", "window"):
        if case == "window":
            options += ["--window", "--frames", "5000"]
        script = ("title~Return .45 !title =title *blur Escape .65 *focus *repeat .65 =focused "
                  "Escape:90 .65 =alive Escape .65 Escape .65 Escape .65")
        answers = "ncey"
    elif case == "mouse":
        options += ["--option", "controls.scheme=2.0"]
        script = "title~Return .65 =alive Escape .65"
        answers = "m"
    elif case == "pad":
        script = "*pad title~Return .45 !title Right_Shift .65 =alive Right_Shift .65"
        answers = "cy"
    else:
        if case == "save":
            options.append("--save-anywhere")
        script = (NEW_GAME + PROMPT + TEXT + "play~Right,Z .30 Escape:90 ?menu .30 =alive !menu "
                  "Escape ?play .65 =closed Escape ?menu .30 Up Up .10 !quit Z .65 =back Z .65")
        answers = "ey"
    monkeypatch.setitem(DUMMY, "ANSWERS", answers)
    run = play(quit_game, tmp_path, script, *options, shots=shots, timeout=300)
    print(run.text[-3000:], run.errors[-800:])
    assert run.code == 0 and "pc_game: window closed" in run.text
    assert run.text.count("question open ") == run.text.count("answer send ") == len(answers)
    assert "alive" in run.marks and "end" not in run.marks
    if case in ("keyboard", "window"):
        assert run.text.index("mark focused ") < run.text.index("question open ")
    if case in ("start", "save"):
        assert [run.marks[k]["main"] for k in ("alive", "closed", "back")] == ["4", "3", "4"]
        choices = 8 if case == "save" else 7
        assert f"START cursor={choices-2} choices={choices} edge=4000" in run.errors
    else:
        assert "Select   Quit game" in run.marks["alive"]["overlay"]


@pytest.mark.parametrize("scheme,seed", [("1.0", 403), ("2.0", 827)])
def test_escape_twins(quit_game, tmp_path, monkeypatch, scheme, seed):
    """Random directions during boot and the opening script. Escape must be inert on every pass."""
    monkeypatch.setitem(DUMMY, "LIVE_TWIN", "1")
    rng = random.Random(seed)
    changes = [(rng.choice(["Left", "Up", "Right", "Down"]), rng.randrange(2, 14)) for _ in range(24)]

    def trace(escape):
        words = [f"{key}{'+Escape' if escape else ''}:{length}" for key, length in changes]
        script = " ".join(words[:5] + ["=boot .65", NEW_GAME, "?scene =scene"] + words[5:] + [".65 =alive"])
        run = ok(play(quit_game, tmp_path / str(escape), script, "--option", "controls.scheme=" + scheme))
        assert run.marks["scene"]["scene"].split("/")[0] != "0"
        assert int(run.marks["alive"]["pass"]) > int(run.marks["scene"]["pass"]) + 65
        rows = re.findall(r"^twin (\d+) ([0-9a-f]{16}) ([0-9a-f]{16}) [0-9a-f]{8} [0-9a-f]{16} [0-9a-f]{16}$", run.text, re.M)   # pass, RAM, VRAM (the line is first-fix's)
        assert [int(row[0]) for row in rows] == list(range(1, int(run.marks["end"]["pass"]) + 1))
        return rows

    baseline, attempted = trace(False), trace(True)
    for a, b in zip(baseline, attempted, strict=True):
        assert a == b, f"seed {seed}, first differing pass {a[0]}: {a} vs {b}"
    print("Escape twins", seed, len(baseline), "passes")


def check_title_question(run, direct):
    """Seven scripted pumps, then the very next present in the same vblank."""
    print(run.text[-1800:], run.errors[-500:])
    ok(run)
    assert run.marks["before"]["title"] == run.marks["after"]["title"] == "2"
    assert "Select   Quit game" in run.marks["before"]["overlay"]
    assert run.text.count("question open ") == run.text.count("answer send ") == 1
    assert run.text.index("mark before ") < run.text.index("question open ") < run.text.index("mark after ")
    pictures = [line for line in run.text.splitlines() if line.startswith("picture ")]
    assert len(pictures) == 8, pictures
    first = re.fullmatch(r"picture held direct=\d+ rgb=([0-9a-f]{8})", pictures[0])
    assert first, pictures
    rgb = first[1]
    for i, (picture, phase) in enumerate(zip(pictures, ["held"] * 7 + ["back"], strict=True)):
        assert picture == f"picture {phase} direct={direct} rgb={rgb}", (i, picture, direct, rgb)


@pytest.mark.parametrize("direct", [0, 1, 2] if os.environ.get("MML_VK_TEST") == "1" else [0])
def test_title_picture(quit_game, tmp_path, monkeypatch, direct):
    monkeypatch.setitem(DUMMY, "ANSWERS", "c")
    args = ["--renderer", "original"]
    if direct:
        monkeypatch.setitem(DUMMY, "SDL_VIDEO_DRIVER", "offscreen")
        monkeypatch.setitem(DUMMY, "MML_VK_PRESENT", "1")
        args = ["--renderer", "vulkan", "--scale", str(direct)]
        if direct == 1:
            args.append("--smooth-edges")
    run = play(quit_game, tmp_path, "?hold .12 =before Escape .65 =after", *args)
    check_title_question(run, direct)
    if direct == 1:
        assert "Smooth edges on" in run.errors


@pytest.mark.parametrize("screen,keys", [("6", "Down Down Z ?options .40"), ("5", "Down Z .150")])
def test_title_escape(quit_game, tmp_path, screen, keys):
    run = ok(play(quit_game, tmp_path, f"title~Return .60 {keys} =inside Escape .90 =outside"))
    print(run.text[-1200:])
    assert run.marks["inside"]["title"] == screen
    assert run.marks["outside"]["title"] == "4"
    assert "Select   Quit game" in run.marks["outside"]["overlay"]


def returned_title(game, home, route, pad, *args):
    """Disc regression caller supplies a private card or the death replay and ANSWERS=c."""
    key = "*pad Right_Shift" if pad else "Escape"
    run = play(game, home, route + f" ?hold .15 =before {key} .65 =after", *args)
    check_title_question(run, 0)
    return run


def test_quit_after_soft_reset(quit_game, tmp_path, monkeypatch):
    """Continue a private stage 4 save and quit before pressing Start on the returned title."""
    import uuid
    card = BUILD / "cards" / f"quit-{uuid.uuid4().hex}.mcd"
    monkeypatch.setitem(DUMMY, "ANSWERS", "c")
    subprocess.run([sys.executable, "tools/pc/game_run.py", "--timeout", "300", "--trace-state",
                    "--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS", "--frames", "8100",
                    "--save-at", "pass:8000", "0", "--save-card", card.name, "--save-stage", "4",
                    "--save-entry", "0", "--save-pos=-3584,-1,3072,2048", "--", "--no-audio", "--cd-timing", "cpu"],
                   cwd=ROOT, check=True, timeout=330)
    try:
        route = "title~Return .60 Down Z .120 @8~Z:300 stage4~Z .90 =play Return+Right_Shift:70"
        for pad in (False, True):
            run = returned_title(quit_game, tmp_path / str(pad), route, pad, "--card1", str(card), "--card1-scratch")
            assert run.marks["play"]["main"] == "3"
            assert run.marks["play"]["stage"] == run.marks["before"]["stage"] == "4"
            assert "Quit game" not in run.marks["play"]["overlay"]
    finally:
        card.unlink()


if __name__ == "__main__":      # FOLDER SCRIPT...: plays each script and prints what it saw, to write a new one
    folder = Path(sys.argv[1]).resolve()
    program = build(folder)
    with ThreadPoolExecutor(WORKERS) as pool:
        for n, run in enumerate(pool.map(lambda job: played(folder, job[0], Path(job[1])), enumerate(sys.argv[2:]))):
            print(f"== {sys.argv[2 + n]}: exit {run.code}")
            print("\n".join(line for line in run.text.splitlines() if re.match(r"mark|state|stuck|pc_game: fast", line)))
            print(run.errors)


@pytest.mark.parametrize("renderer", ["original", "vulkan"] if os.environ.get("MML_VK_TEST") == "1" else ["original"])
@pytest.mark.parametrize("entry", ["title", "start"])
def test_options_windows_every_pass(game, tmp_path, renderer, entry):
    """Each visit starts on General. S and Return are Triangle and START on the original bindings."""
    from test_gfx_rows_live import gpu_run, on_vulkan, screen_env

    title = entry == "title"
    script = "title~Return .30 Down Down " if title else NEW_GAME + PROMPT + TEXT + "play~Right,Z .20 "
    exits = [(page, key) for key in ("S", "Return") for page in (1, 0, 2, 3)]
    for i, (page, key) in enumerate(exits):
        if not title:
            script += "menu~Return .30 Up Up Up Up .10 "
        script += f"Z ?options .30 =open{i} " + "2 .15 " * page
        script += f"=leave{i} {key} ?{'title' if title else 'menu'} .40 =back{i} "
        if not title:
            script += f"play~Return .30 =play{i} "
    run = ok(play(game, tmp_path / "home", script, "--renderer", renderer, "--scale", "1",
                  "--option", "game.save_anywhere=on", "--option", "game.skip_cutscenes=on",
                  driver=screen_env() if renderer == "vulkan" else DUMMY, more={"LIVE_WINDOWS": "1"}))
    assert on_vulkan(run) == (renderer == "vulkan"), run.errors[-800:]
    if renderer == "vulkan":
        gpu_run.check_program(run.errors, f"options windows {entry}")      # in a card run: the card
    windows = [line.split() for line in run.text.splitlines() if line.startswith("window ")]
    outside = [line.split() for line in run.text.splitlines() if line.startswith("outside ")]
    # The title box isn't a message slot. Identify it and the START list by their top left corners.
    corner = ("96", "144") if title else ("84", "76")
    for i, (page, key) in enumerate(exits):
        opened, leave, back = (run.marks[f"{name}{i}"] for name in ("open", "leave", "back"))
        assert opened["page"] == "0" and leave["page"] == str(page), (i, key, leave)
        start = int(run.marks[f"back{i-1}"]["pass"]) if i else 0
        slots = {slot for _, at, slot, rgb in windows if start < int(at) <= int(opened["pass"])}
        assert len(slots) == 3, (i, slots)
        assert any(int(leave["pass"]) < int(at) <= int(back["pass"]) and (x, y) == corner and rgb == "000000"
                   for _, at, x, y, rgb in outside), (i, key, back)
