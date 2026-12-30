"""Every tool and test that starts the game "the old way" (tools/pc/original.py): the command it REALLY builds, caught where it would start the program.

Before m7-padcross20a no such command named "Fix flicker": the program's default followed the renderer that draws, off with the original one and on
with the Vulkan one. Since then a run with --play has the player's default, on, so each of these commands names the old value itself, and it must be
the one of the renderer the same command draws with (m7-padcross20afix1: tools/pc/backdrop_play.py drew with Vulkan and named Off; tools/pc/win/vk_run.py
drew with the original renderer and named On).

What is expected is this file's own table (EXPECT) and its own reading of the words (reading), not original.checked. The list of callers is a search
of the sources (callers), compared with the table: a new caller without a row here is red."""
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time
from types import SimpleNamespace
import zipfile

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOGETHER = {0: 1}      # how many commands a tool starts side by side: the trap lets none stop before all are kept
sys.path[:0] = [str(ROOT / "tools/pc/win"), str(ROOT / "tests"), str(ROOT / "tools/pc")]

DIR = r"C:\MML1\mml-test"
# the old rows, written out here: the scheme and the eight of the Game page (`game.pause_background` came with mml1-2.0's "Pause in background",
# m7-padcross20afix2: a replay whose window is not in front must not stop)
NINE = ["controls.scheme=1.0", "game.run_and_shoot=off", "game.fast_loading=off", "game.save_anywhere=off", "game.play_timer=off",
        "game.skip_cutscenes=off", "game.mash_text=off", "game.long_drops=off", "game.pause_background=off"]
ORIGINAL, VULKAN = (["original"], ["off"]), (["vulkan"], ["on"])       # the renderer words and the Fix flicker words of one command
# caller: what its command must name. The renderer is the one the tool's own text says it draws with.
EXPECT = {
    "backdrop_play live-1.0": VULKAN, "backdrop_play live-2.0": VULKAN, "backdrop_play weapon-5": VULKAN,
    "crosshair_join": ORIGINAL, "crosshair_join --renderer vulkan": VULKAN,
    "lock_aim": ORIGINAL, "lock_aim --cd-timing": ORIGINAL,
    "lock_shots original": ORIGINAL,     # its other runs are a player's (no word of the helper, the player's default: nothing compared with an older picture)
    "soak": ORIGINAL, "bindings_game": ORIGINAL,
    "card_run windows": ORIGINAL, "win_window windows": ORIGINAL, "win_window linux": ORIGINAL,
    "run_remote parity": ORIGINAL, "run_remote zip_proof": ORIGINAL,
    "package20 replays": ORIGINAL,
    "vk_run window": ORIGINAL,      # both of vk_run.ps1's runs draw with the original renderer: MML_VK_PRESENT is the window's presenter
}
# the files that call original.options, and the rows above that catch each one's command; the last four only read the helper in tests
FILES = {
    "tools/pc/backdrop_play.py": ["backdrop_play live-1.0", "backdrop_play live-2.0", "backdrop_play weapon-5"],
    "tools/pc/crosshair_join.py": ["crosshair_join", "crosshair_join --renderer vulkan"],
    "tools/pc/lock_aim.py": ["lock_aim", "lock_aim --cd-timing"],
    "tools/pc/lock_shots.py": ["lock_shots original"],
    "tools/pc/soak.py": ["soak"], "tests/bindings_game.py": ["bindings_game"],
    "tools/pc/win/card_run.py": ["card_run windows"], "tools/pc/win/win_window.py": ["win_window windows", "win_window linux"],
    "tools/pc/win/run_remote.py": ["run_remote parity", "run_remote zip_proof"], "tools/pc/win/vk_run.py": ["vk_run window"],
    "tools/pc/win/package20.py": ["package20 replays"],
    "tests/test_option_table.py": [], "tests/test_vk_run.py": [], "tests/test_run_remote.py": [], "tests/test_original_callers.py": []}
# Commands with --play that name a renderer without the helper: file, and why Fix flicker is what it was (or what the test wants)
PLAY_AND_RENDERER = {
    "tools/pc/crosshair_join.py": "the helper (above); the words are its usage text and the switch it reads",
    "tools/pc/original.py": "the helper itself",
    "tools/pc/win/package20.py": "up20 gives the player's High setting both by file and by hand, with the player's Fix flicker on",
    "tests/steady_window_game.py": "--renderer vulkan with the player's default: on before (Vulkan) and now",
    "tests/test_title_mouse.py": "a new player's run: the player's default is what it is about; it compares no picture with an older program",
    "tests/test_gfx_rows_live.py": "a player's settings file and the rows of the Options screen: the player's default is what it is about",
    "tests/test_options_live.py": "a player's run and a developer's, each with its own default: the table's test (test_option_table.py) says which",
    "tests/test_option_table.py": "the table's own test",
    "tests/test_pc_flickcap.py": "names Fix flicker itself wherever a picture is compared",
    # new with the option pair test (option-pairs, joined in m7-pairsjoin20a)
    "tools/pc/optionpairs.py": "a player's start with the options of one row of the pair list: Fix flicker is an option of that list, named in its own rows "
                               "and the player's default in the others; a row is compared with its own twin of the same program, never with an older picture",
    "tools/pc/try_dist.py": "the packed program's trial: a player's start with Vulkan and the player's default; it reads the program's lines, no picture",
    "tests/test_pc_try_dist.py": "the words of try_dist.py's command; it starts no game",
    "tests/test_gpu_run.py": "the words of commands tools/pc/gpu_run.py judges (does this run need the card); it starts no game",
    "tests/test_pc_dist.py": "the readme's text: a planted line with the old start switch, and the readme's example commands; it starts no game",
    "tests/test_original_callers.py": "this file"}


# The files that take the helper's table (ROWS) or its settings file (CONFIG) instead of options(): file, and what its runs draw with and why
# Fix flicker is right there. CONFIG and ROWS say nothing of Fix flicker or the renderer (test_the_settings_file_names_neither below).
TABLE_USERS = {
    "tools/pc/win/package20.py": "the player's settings in up20, paths and two, separate from the original-renderer replays",
    "tests/long_drops_game.py": "a player's start with every other row the old way; it counts drops, no picture is compared",
    # new with m7-menutidy20a: its part `oldfile` writes CONFIG with game.play_timer on and off as a player's old settings file
    "tests/menu_tidy_game.py": "an old settings file played through the Options screen and written back, and a scheme 1.0 player's file with the Crosshair row stored off against the same file without it; no picture is compared with the original's",
    "tests/steady_window_game.py": "--renderer vulkan beside CONFIG: Fix flicker on, as before (Vulkan) and as a player has it (test_the_window_run below)",
    "tests/test_bind_names.py": "the names on the bindings page, read from the game's text rows",
    "tests/test_bindings_page.py": "an old settings file that is read back; no picture is compared",
    "tests/test_fix_flicker_screen.py": "names Fix flicker itself in every settings file it writes",
    "tests/test_gfx_rows_live.py": "a player's settings file and the rows of the Options screen: the player's default is what it is about",
    "tests/test_option_table.py": "the table's own test",
    "tests/test_options_live.py": "a player's run and a developer's, each with its own default",
    "tests/test_options_screen.py": "the Options screen's rows as text and what it writes back",
    # new with mml1-2.0 at db4f97009f (m7-padcross20afix2): tools/pc/velocity_play.py's group `window` starts steady_window_game.game(), and this test of it reads CONFIG
    "tests/test_velocity_play.py": "reads the scheme's line of CONFIG only; the run it stands for is steady_window_game's (above)",
    # new with the join of start-messages (m7-inimsg20ajoin): its links to and from a 1.0 settings file hold CONFIG as the file's text
    "tests/test_start_nowrite_live.py": "the text of the settings file a link points at; it reads what is said and which files change, no picture is compared",
    # new with the branch card-browse (m7-cardbrowse20a): the settings file its launcher and game runs start from holds CONFIG as its text
    "tests/test_card_browse.py": "the settings file beside the cards: what the page says at a card's field, then Continue; no picture is compared",
    "tests/test_original_callers.py": "this file"}
# who starts tests/steady_window_game.py's game(): by search (test_every_caller_has_its_row)
# (tests/frame_rate_window_game.py's part `keys` names the frame rate and a log beside it, no renderer and no Fix flicker)
WINDOW_RUNS = ["tests/frame_rate_window_game.py", "tests/steady_window_game.py", "tests/test_original_callers.py", "tests/test_velocity_play.py", "tools/pc/velocity_play.py",
               # the branch fsr-reactive (m7-reactive20afix2): the window runs of the moving sample point and of the mask start the same
               # game() with its own renderer word; what they add is in WINDOW_ARGS below
               "tests/test_jitter_play.py", "tests/test_reactive_play.py", "tools/pc/jitter_play.py", "tools/pc/reactive_play.py"]
# every call of game() in a tool, by search: file, and the words it adds to game()'s command, written out here (none names a renderer or Fix flicker)
WINDOW_ARGS = {
    "tools/pc/velocity_play.py": ["sound(\"plain\")", "sound(\"on\")", "sound(\"kept\")"],
    "tools/pc/jitter_play.py": ["[\"--audio-wav\",str(wav),\"--option\",\"graphics.steady_models=on\"]"],
    "tools/pc/reactive_play.py": ["[\"--audio-wav\", str(wav)]", "[]"]}


class Captured(Exception):
    """Raised where the program would start; the command is its argument."""


def reading(words):
    """This file's own reading of a command: (the values after --renderer, the values of the Fix flicker row), and the nine old rows are there, each
    first as the helper gives it."""
    words = [str(word) for word in words]
    assert not any(word.startswith("graphics.renderer=") for word in words), words
    first = {}      # a case's own word after the helper's may turn one row on again (crosshair_join's skip_cutscenes, lock_aim's KEEN): the first is the helper's
    for word in words:
        if word.split("=")[0] in [row.split("=")[0] for row in NINE[1:]]:
            first.setdefault(word.split("=")[0], word)
    assert list(first.values()) == [row for row in NINE[1:] if not ("--cd-timing" in words and row.startswith("game.fast_loading"))], words
    assert "--play" in words, words
    return ([words[i + 1] for i, word in enumerate(words[:-1]) if word == "--renderer"],
            [word.split("=", 1)[1] for word in words if word.startswith("graphics.fix_flicker=")])


@pytest.fixture
def trap(monkeypatch, tmp_path):
    """subprocess.run, subprocess.Popen and the Windows step, each stopped as it is called; a forked worker's command is kept in a file."""
    import mjs_win
    kept = tmp_path / "trap"
    kept.mkdir()

    def stop(command, *a, **kw):
        (kept / f"{os.getpid()}-{len(list(kept.iterdir()))}.json").write_text(json.dumps([str(word) for word in command]))
        # a tool that starts its runs side by side (backdrop_play's pool of two) ends them all at the first one stopped here: each waits for
        # the others' commands before it stops (MJS 261226-130129-82de21 read one command of two)
        late = time.monotonic() + 30
        while len(list(kept.glob("*.json"))) < TOGETHER[0] and time.monotonic() < late:
            time.sleep(0.01)
        raise Captured(command)

    def step(label, folder, commands, **kw):
        raise Captured(commands)        # the lines of the Windows step

    monkeypatch.setattr(subprocess, "run", stop)
    monkeypatch.setattr(subprocess, "Popen", stop)
    monkeypatch.setattr(mjs_win, "step", step)
    monkeypatch.setenv("GAME_WORK", str(tmp_path / "work"))
    return kept


@pytest.fixture
def inside(tmp_path):
    """A folder of the test's own inside the checkout: the tools name their logs and scripts from its root, as their real runs under build/ do."""
    # one folder per test and per worker: tmp_path's name is numbered by each xdist worker for itself, so two workers had the same folder here and
    # the one that ended first removed the other's under it (the tip gate's mergetests-range, MJS 261226-172713-da97ce: [soak], FileNotFoundError)
    parent = ROOT / "build/pc/test-original-callers"
    parent.mkdir(parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix=tmp_path.name + ".", dir=parent))
    yield folder
    # soak's workers may still be writing their folders when the test is over (MJS 261226-120135-09661a: "Directory not empty"); build/ is not kept
    shutil.rmtree(folder, ignore_errors=True)


def caught(call, *args, **kw):
    with pytest.raises(Captured) as stopped:
        call(*args, **kw)
    return list(stopped.value.args[0])


def backdrop(case, trap, tmp_path, monkeypatch):
    """As backdrop_play.py CASE reaches live(): the case's card presses from config/pc_frame_moments.yaml; both runs, one process each."""
    import backdrop_play as bp
    import crosshair_join as join
    monkeypatch.setattr(join, "build", lambda folder, *a, **kw: folder / "pc_game")
    monkeypatch.setitem(TOGETHER, 0, 2)       # before live() forks its two workers
    press, (source, name), *_ = bp.CASES[case]
    spec = bp.rf.load_cards(source, bp.rf.load_moments(source))["town" if name == "town-continue" else name]
    with pytest.raises(Captured):
        bp.live(case, tmp_path / "card.mcd", spec["press"][:6], SimpleNamespace(against=None, sheets=None, scale=1, out=tmp_path / "out"))
    commands = [json.loads(path.read_text()) for path in sorted(trap.iterdir())]
    assert len(commands) == 2 and sum("--between-backdrop" in command for command in commands) == 1, commands      # the off run and the on run
    return commands


def crosshair(renderer, trap, tmp_path, monkeypatch):
    import crosshair_join as join
    monkeypatch.setattr(join, "RENDERER", renderer)        # as its main() does for `--renderer vulkan`
    return [caught(join.record, tmp_path / "pc_game", tmp_path, case, on) for case in ("stick", "menus", "stick_scene") for on in (True, False)]


def lock(cd_timing, trap, tmp_path, monkeypatch):
    import lock_aim
    # a case that turns fast loading on itself cannot have --cd-timing beside it: the program refuses the two together
    cases = {name: (script, [*args, *(["--cd-timing", "cpu"] if cd_timing else [])], scheme) for name, (script, args, scheme) in lock_aim.CASES.items()
             if not (cd_timing and "game.fast_loading=on" in args)}
    assert len(cases) >= 5 and (len(cases) < len(lock_aim.CASES)) == cd_timing
    return [caught(lock_aim.play, tmp_path / "pc_game", tmp_path, name, case) for name, case in cases.items()]


def shots(trap, tmp_path, monkeypatch):
    """lock_shots.py's runs beside the original (named here, not taken from the tool's own marks), and none of its other cases says "original"."""
    import lock_shots
    beside = {"first_original", "first_run_original"}
    assert {name for name in lock_shots.CASES if "original" in name} == beside
    commands = [caught(lock_shots.play, tmp_path / "pc_game", tmp_path, name, lock_shots.CASES[name]) for name in sorted(beside)]
    # a player's run of the same tool names neither the renderer nor Fix flicker nor a row of the helper
    player = caught(lock_shots.play, tmp_path / "pc_game", tmp_path, "first", lock_shots.CASES["first"])
    assert not [word for word in map(str, player) if word == "--renderer" or word.split("=")[0] in ("graphics.fix_flicker", "controls.scheme")], player
    return commands


def soak(trap, tmp_path, monkeypatch):
    spec = importlib.util.spec_from_file_location("soak", ROOT / "tools/pc/soak.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    args = SimpleNamespace(disc="disc.chd", card=None, pilot=True, loader=None, host_load=False)
    return [caught(module.run_one, mode, tmp_path, tmp_path / "pc_game", args) for mode in ("route", "menu")]


def bindings(trap, tmp_path, monkeypatch):
    import bindings_game
    command = caught(bindings_game.game, tmp_path, "run", "", ["--frames", "3"], {})
    assert command[:5] == ["gdb-multiarch", "-nx", "-batch", "-x", bindings_game.__file__]
    return [command[command.index("--args") + 1:]]


def card(trap, tmp_path, monkeypatch):
    import card_run
    import run_remote as rr
    (tmp_path / "build").mkdir()
    monkeypatch.setattr(rr, "ROOT", tmp_path)
    monkeypatch.setattr(sys, "argv", ["card_run.py", "--dir", DIR, "--route"])
    return [caught(card_run.main)[-1].split()]


def window_windows(trap, tmp_path, monkeypatch):
    import win_window
    monkeypatch.setattr(win_window, "OUT", tmp_path)        # run_game() removes an earlier run's pictures first
    return [caught(win_window.run_game, DIR, 1300, [300, 1200], {})[-1].split()]


def window_linux(trap, tmp_path, monkeypatch):
    import mjs_win
    import win_window
    (tmp_path / "build/pc").mkdir(parents=True)
    (tmp_path / "build/pc/pc_game").write_text("")
    monkeypatch.setattr(win_window, "ROOT", tmp_path)
    monkeypatch.setattr(win_window, "OUT", tmp_path)
    monkeypatch.setattr(mjs_win, "step", lambda *a, **kw: (0, ["pc_game: video=windows renderer=software", "pc_game: audio=wasapi"]))
    return [caught(win_window.run_game, DIR, 1300, [300, 1200], {})]


def parity(trap, tmp_path, monkeypatch):
    import run_remote as rr
    return [caught(rr.parity, DIR, mode, 600, 300) for mode in ("game", "release", "paths")]


def zip_proof(trap, tmp_path, monkeypatch):
    import run_remote as rr
    archive = tmp_path / "mml-pc-2.0-windows-x86_64.zip"
    with zipfile.ZipFile(archive, "w") as z:
        z.writestr(f"{archive.stem}/{rr.RELEASE_EXE}", b"MZ")
    linux = tmp_path / "linux/pc_game"
    linux.parent.mkdir()
    linux.write_text("")
    return [caught(rr.zip_proof, DIR, archive, linux, 600)]


def package_replays(trap, tmp_path, monkeypatch):
    """Catch both plans where --package stages them. The old 1.0 program and the player's route get no renderer override."""
    import player20_run as player
    from test_package20 import archives

    z = archives(tmp_path)
    plans = {}

    def linux(plan_file, archive, out, rerun, screen=False):
        plans["new" if screen else "linux"] = plan_file       # the first starts on a hidden screen are a job of their own

    def windows(label, folder, commands, **kw):
        plans["windows"] = kw["inputs"]["plan/plan.json"]
        raise Captured(commands)

    monkeypatch.setattr(player.rr, "ROOT", tmp_path)
    monkeypatch.setattr(player, "linux_job", linux)
    monkeypatch.setattr(player.rr.win, "step", windows)
    caught(player.main, ["--dir", DIR, "--package", str(z["new"]), "--from", str(z["old10"]), str(z["old20"]), "--linux", str(z["linux"])])
    commands = []
    for side, expected in (("linux", ["far"]), ("new", []), ("windows", ["u10-same-new", "far"])):
        steps = json.loads(plans[side].read_text())["steps"]
        runs = [run for step in steps for run in step.get("runs", [])]        # the replays and the starts through the launcher
        assert runs and [r["id"] for r in runs if "--renderer" in r["args"]] == expected, side
        for run in runs:
            if run["id"] in expected:
                # Start-Run passes these arguments to Start-Process. On Linux also follow the plan through to Popen.
                commands.append(run["args"] if side == "windows" else caught(player.package20.own_run, run, tmp_path, tmp_path))
    return commands


def vk_window(trap, tmp_path, monkeypatch):
    import vk_run
    monkeypatch.setattr(vk_run, "with_vulkan", lambda path: path)
    monkeypatch.setattr(vk_run, "OUT", tmp_path / "vkrun")
    (tmp_path / "pc_screencap.exe").write_bytes(b"MZ")       # the window run's capture program (m7-winfull20a): it must be built
    line = caught(vk_run.window, DIR, tmp_path, 3, False)[0]
    script = (ROOT / "tools/pc/win/vk_run.ps1").read_text()
    # the script puts $Options into its one command line of the game, which has --play and no renderer word of its own
    game, = re.findall(r'^\s*\$arguments = "(--play [^\n]*)\$Options ([^\n]*)"$', script, re.M)
    assert "renderer" not in game[0] + game[1] and "fix_flicker" not in script
    return [["--play", *re.fullmatch(r'.* -File bin\\vk_run\.ps1 -Seconds 3 -Options "([^"]+)"', line)[1].split()]]


CALLS = {
    "backdrop_play live-1.0": lambda *a: backdrop("live-1.0", *a), "backdrop_play live-2.0": lambda *a: backdrop("live-2.0", *a),
    "backdrop_play weapon-5": lambda *a: backdrop("weapon-5", *a),
    "crosshair_join": lambda *a: crosshair([], *a), "crosshair_join --renderer vulkan": lambda *a: crosshair(["--renderer", "vulkan"], *a),
    "lock_aim": lambda *a: lock(False, *a), "lock_aim --cd-timing": lambda *a: lock(True, *a),
    "lock_shots original": shots,
    "soak": soak, "bindings_game": bindings, "card_run windows": card, "win_window windows": window_windows, "win_window linux": window_linux,
    "run_remote parity": parity, "run_remote zip_proof": zip_proof, "package20 replays": package_replays, "vk_run window": vk_window}


@pytest.mark.parametrize("caller", sorted(EXPECT))
def test_the_command_names_fix_flicker_as_it_was_with_its_renderer(caller, trap, inside, monkeypatch):
    commands = CALLS[caller](trap, inside, monkeypatch)
    assert commands, caller
    for command in commands:
        assert reading(command) == EXPECT[caller], f"{caller}: {' '.join(map(str, command))}"


def callers(pattern, also=r"."):
    """The files of tools/ and tests/ (Python and PowerShell) whose text has both patterns."""
    return sorted(str(path.relative_to(ROOT)) for top in ("tools", "tests") for path in (ROOT / top).rglob("*")
                  if path.suffix in (".py", ".ps1") and "/maspsx" not in str(path) and re.search(pattern, text := path.read_text(errors="replace"))
                  and re.search(also, text))


def window_args(text):
    """The third argument of every `swg.game(` call in a tool's text, in order: up to the comma that closes it at the call's own depth."""
    found = []
    for at in [m.end() for m in re.finditer(r"\bswg\.game\(", text)]:
        depth, commas, start = 0, 0, None
        for i in range(at, len(text)):
            c = text[i]
            if c in "([{":
                depth += 1
            elif c in ")]}":
                if depth == 0:
                    break
                depth -= 1
            elif c == "," and depth == 0:
                commas += 1
                if commas == 2:
                    start = i + 1
                elif commas == 3:
                    break
        else:
            raise ValueError("a call of swg.game( that does not end")
        if start is None:
            raise ValueError("a call of swg.game( without its third argument")
        found.append(text[start:i].strip())
    return found


def test_the_window_runs_added_words_are_read_from_the_call_itself():
    """Planted: a tool that adds a renderer or Fix flicker to game()'s command, a call cut short, a call with two arguments."""
    call = 'run = swg.game(Path(folder).resolve(), name, ["--audio-wav", str(wav), "--option", "graphics.fix_flicker=off"], swg.events())'
    assert window_args(call) == ['["--audio-wav", str(wav), "--option", "graphics.fix_flicker=off"]']
    assert re.search(r"flicker|renderer", window_args(call)[0]) and re.search(r"flicker|renderer", '["--renderer", "original"]')
    assert window_args('swg.game(work, "on", sound("on"), swg.events(lose_focus=False))\nswg.game(a, b, [], c, question=[list(k) for k in d])') == ['sound("on")', "[]"]
    assert window_args("no call here") == []
    for bad, why in (("swg.game(work, name, [", "does not end"), ("swg.game(work, name)", "without its third argument")):
        with pytest.raises(ValueError, match=why):
            window_args(bad)


def test_every_caller_has_its_row():
    """Whoever calls the helper is caught above, and whoever names --play and a renderer without it is known by name."""
    assert set(CALLS) == set(EXPECT) == {row for rows in FILES.values() for row in rows}
    assert callers(r"\boriginal\.options\(") == sorted(FILES)
    assert callers(r"--play\b", r"--renderer\b|graphics\.renderer") == sorted(PLAY_AND_RENDERER)
    assert callers(r"\boriginal\.(CONFIG|ROWS)\b") == sorted(TABLE_USERS)
    assert callers(r"\bsteady_window_game\b") == sorted(WINDOW_RUNS)
    assert sorted(WINDOW_ARGS) == [name for name in sorted(WINDOW_RUNS) if name.startswith("tools/")]
    for name, words in WINDOW_ARGS.items():      # the third argument of each swg.game( call, as the tool's text has it
        assert window_args((ROOT / name).read_text()) == words, name
        assert not [word for word in words if re.search(r"flicker|renderer", word)], name
    # a caller cannot leave the renderer out: the helper has no default for it
    import original
    for call in (lambda: original.options(), lambda: original.options(True), lambda: original.options("vulkan"), lambda: original.options(renderer="high")):
        with pytest.raises((TypeError, ValueError)):
            call()


def test_the_settings_file_names_neither():
    """CONFIG and ROWS are the nine old rows, written out here, and say nothing of Fix flicker or the renderer: a run with that file alone has
    the player's Fix flicker, whatever draws."""
    import original
    assert original.CONFIG.splitlines() == ["[options]", *NINE] and [f"{key}={value}" for key, value in original.ROWS.items()] == NINE
    assert not [word for word in original.CONFIG.split() if "flicker" in word or "renderer" in word]


def test_the_window_run(trap, inside, monkeypatch):
    """tests/steady_window_game.py game(), which tools/pc/velocity_play.py's group `window` starts (mml1-2.0 at db4f97009f): a player's start that
    draws with Vulkan, beside the settings file of the nine old rows. Its command names Vulkan once and no Fix flicker, and the file it has
    written names none: the player's On, which is also what the Vulkan renderer had before m7-padcross20a."""
    import steady_window_game as swg
    monkeypatch.chdir(ROOT)
    command = caught(swg.game, inside, "plain", ["--audio-wav", str(inside / "sound.wav")], swg.events())
    assert command[:5] == ["gdb-multiarch", "-nx", "-batch", "-x", swg.__file__]
    words = [str(word) for word in command[command.index("--args") + 1:]]
    assert "--play" in words and [words[i + 1] for i, word in enumerate(words[:-1]) if word == "--renderer"] == ["vulkan"], words
    assert not [word for word in words if "fix_flicker" in word or word.startswith("graphics.renderer") or word == "--option"], words
    assert (inside / "plain/mml-pc/config-2.0.ini").read_text().splitlines() == ["[options]", *NINE]


OLD = [word for row in NINE for word in ("--option", row)]
GOOD = {"original": [*OLD, "--option", "graphics.fix_flicker=off", "--renderer", "original"],
        "vulkan": [*OLD, "--option", "graphics.fix_flicker=on", "--renderer", "vulkan"]}


def test_the_helper_names_renderer_and_fix_flicker_together():
    import original
    assert {name: original.options(renderer=name) for name in GOOD} == GOOD
    assert original.options(renderer="vulkan", cd_timing=True) == [*GOOD["vulkan"][:4], *GOOD["vulkan"][6:]]
    for words in GOOD.values():
        assert original.checked(["pc_game", "--play", *words]) == ["pc_game", "--play", *words]


# the forms of pc_game's renderer words (src/pc/features/renderer_opt.c pc_renderer_opt_args, option_table.c `renderers`): each with what draws
@pytest.mark.parametrize("words, draws", [
    (["--renderer", "original"], "original"), (["--renderer", "vulkan"], "vulkan"), (["--renderer", "shadow"], "original"),
    (["--renderer", "shadow:15"], "original"), (["--renderer", "shadow:100000"], "original"),
    (["--option", "graphics.renderer=high"], "vulkan"), (["--option", "graphics.renderer=original"], "original"),
    (["--renderer", "vulkan", "--option", "graphics.renderer=high"], "vulkan"), ([], None), (["--frames", "3"], None)])
def test_the_renderer_a_command_names(words, draws):
    import original
    assert original.draws(["pc_game", *words]) == draws


@pytest.mark.parametrize("words", [
    ["--renderer"], ["--renderer", "high"], ["--renderer", "Vulkan"], ["--renderer", "shadow:0"], ["--renderer", "shadow:"], ["--renderer", "shadow:1000000"],
    ["--renderer=vulkan"], ["--renderer-stall"], ["--option", "graphics.renderer=vulkan"], ["graphics.renderer=high"], ["--option=graphics.renderer=high"],
    ["--option", "graphics.renderer"], ["--renderer", "vulkan", "--renderer", "original"], ["--renderer", "original", "--option", "graphics.renderer=high"]])
def test_a_renderer_word_the_program_does_not_have_is_refused(words):
    import original
    with pytest.raises(ValueError):
        original.draws(["pc_game", *words])


@pytest.mark.parametrize("spoil", [
    lambda w: [x for x in w if x != "--renderer" and x not in ("original", "vulkan")],                 # no renderer named: the settings file would choose
    lambda w: [x for x in w if not x.startswith("graphics.fix_flicker")][:-3] + w[-2:],              # Fix flicker not named: the player's On
    lambda w: [{"graphics.fix_flicker=off": "graphics.fix_flicker=on", "graphics.fix_flicker=on": "graphics.fix_flicker=off"}.get(x, x) for x in w],
    lambda w: [*w[:-1], "vulkan" if w[-1] == "original" else "original"],                              # the other renderer beside the same Fix flicker
    lambda w: [*w, "--renderer", "vulkan" if w[-1] == "original" else "shadow"],                       # a second renderer word, as BASE's backdrop_play had
    lambda w: [*w, "--option", "graphics.fix_flicker=" + ("off" if w[-1] == "original" else "on")],  # named twice, the last one wins in the program
    lambda w: [*w, "--option", "graphics.fix_flicker=" + ("on" if w[-1] == "original" else "off")],
    lambda w: [*w[:-4], w[-3], *w[-2:]],                                                               # the row without --option before it
    lambda w: [*w, "--option=graphics.fix_flicker=on"]])
@pytest.mark.parametrize("renderer", sorted(GOOD))
def test_a_command_whose_words_do_not_fit_is_refused(renderer, spoil):
    import original
    words = spoil(list(GOOD[renderer]))
    assert words != GOOD[renderer]
    with pytest.raises(ValueError):
        original.checked(["pc_game", "--play", *words])
