"""The rows Renderer and Resolution in the running game, by a player at the keyboard (tests/pc_options_live.c): `make pc-vk-gfxrows-test`, which
builds the game with the Vulkan renderer and sets MML_VK_TEST=1 (VK_SWDRIVER=1: the pinned CPU driver). Needs the disc.

GFXROWS_SHOTS=DIR keeps the pictures of the Graphics page (game pictures: never commit them). MML_GFXROWS_BASE=PROGRAM is a pc_game of an earlier
revision: the default game is compared with it."""
import os
from pathlib import Path
import random
import re
import shutil
import subprocess
import sys

import pytest

from test_gfx_rows import ABOVE, CRASHED, NEEDS, NO_DEVICE, SCALES, SMALL, STILL, STOPPED, fitting
from test_options_live import BUILD, DISC, NEW_GAME, ROOT, build, ok, original, play, saved
from test_option_table import names
from test_options_menu import HIDDEN, KEYS as PAGE_ROWS

sys.path.insert(0, str(ROOT / "tools/pc"))
import gpu_run  # noqa: E402

pytestmark = pytest.mark.skipif(os.environ.get("MML_VK_TEST") != "1" or not (BUILD / "pc_game").is_file() or not DISC.is_file(),
                                reason="run by make pc-vk-gfxrows-test, with the disc")

def screen_env():
    return {**{k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT")},
            **gpu_run.program_screen(), "SDL_RENDER_DRIVER": "software", "SDL_FRAMEBUFFER_ACCELERATION": "0"}
TITLE_PAGE = "title~Return .30 Down Down Z ?options .30 2 .10 2 .20 "          # the Graphics page, on Display
START_PAGE = "menu~Return .20 Up Up Up .10 Z ?options .30 2 .10 2 .20 "
VALUES = [*SCALES, "display"]
WALK = "free~Z play~Right,Z .20 "
# The Graphics page as a player has it since first-fix: the rows no build has are not shown, so Steady models lies two rows higher than in the table.
SHOWN = [key for key in PAGE_ROWS[2] if key not in HIDDEN]
RESOLUTION, SMOOTH, STEADY, LAST = (SHOWN.index(f"graphics.{key}") for key in ("resolution", "smooth_edges", "steady_models", "filter"))
assert (RESOLUTION, SMOOTH) == (2, 3) and STEADY > SMOOTH and LAST == len(SHOWN) - 1, SHOWN


@pytest.fixture(scope="module")
def game(tmp_path_factory):
    return build(tmp_path_factory.mktemp("gfxlive"))


def go(game, home, script, *options, env={}, code=0, **more):
    run = play(game, home, script, *options, driver={**screen_env(), **env}, timeout=3000, **more)
    assert run.code == code, (run.code, run.text[-900:], run.errors[-1500:])
    if code == 0 or "renderer=" in run.errors:
        gpu_run.check_program(run.errors, f"gfxrows {script[:40]}")
    return run


def settings(home, *rows, text=None):
    """Replay the recorded controls and game options. Leave Fix flicker at the player default unless explicitly set."""
    path = home / "config/mml-pc/config-2.0.ini"
    path.parent.mkdir(parents=True, exist_ok=True)
    chosen = {key: value for key, value in original.ROWS.items() if key != "graphics.fix_flicker"}
    chosen.update(row.split("=", 1) for row in rows)
    path.write_text(text if text is not None else "\n".join(["[options]", *(f"{key}={value}" for key, value in chosen.items()), ""]))
    return path


def said(mark):
    return mark["overlay"].replace("|", " ")


def window(mark):
    return tuple(map(int, mark["window"].split("x")))


def fits(mark):
    """The scale `display` must have in this window with the 4:3 fit: the picture is the largest 4:3 rectangle in it."""
    w, h = window(mark)
    return fitting(min(w, h * 4 // 3), min(h, w * 3 // 4))


def on_vulkan(run):
    return "pc_game: renderer=vulkan (" in run.errors and "using the original renderer" not in run.errors


def test_a_player_turns_it_on_from_a_fresh_settings_file(game, tmp_path):
    a = go(game, tmp_path, f"{TITLE_PAGE}Down =before Right .20 =chosen Down Right .20 =greyed S ?title .20 =title")
    m = a.marks
    assert "renderer=vulkan" not in a.errors and "Vulkan" not in a.errors
    assert [m[k]["renderer"] for k in ("before", "chosen", "greyed")] == ["0/0", "0/1", "0/1"] and {v["scale"] for v in m.values()} == {"1"}
    assert "High resolution draws finer 3D. Works at the next start." in said(m["chosen"]) and NEEDS in said(m["greyed"]) and m["greyed"]["resolution"] == "0/0"
    rows = saved(tmp_path)
    assert rows["graphics.renderer"] == "high" and "graphics.resolution" not in rows

    steps = " ".join(f"Right .20 =v{i}" for i in range(1, len(VALUES)))
    b = go(game, tmp_path, f"{TITLE_PAGE}Down Down .10 =v0 {steps} S ?title .20 =title")
    assert on_vulkan(b)
    for i, name in enumerate(VALUES):
        mark = b.marks[f"v{i}"]
        assert mark["renderer"] == "1/1" and mark["resolution"] == f"{i}/{i}" and int(mark["scale"]) == (SCALES.get(name) or fits(mark)), (name, mark)
    assert saved(tmp_path)["graphics.resolution"] == "display" and b.marks["title"]["scale"] == str(fits(b.marks["title"]))
    c = go(game, tmp_path, "title~Return .20 =title")
    assert on_vulkan(c) and c.marks["title"]["resolution"] == "6/6" and c.marks["title"]["scale"] == b.marks["title"]["scale"]
    assert not list(tmp_path.rglob("*.renderer-start"))


def test_an_old_settings_file_is_the_original_game_and_stays_as_it_is(game, tmp_path):
    text = "# mine\n[game]\nscale=2\n\n" + original.CONFIG.replace("game.play_timer=off", "game.play_timer=on")
    assert "game.play_timer=on\n" in text
    path = settings(tmp_path, text=text)
    run = go(game, tmp_path, f"{TITLE_PAGE}Down =r Down =s S ?title .20")
    assert run.marks["r"]["renderer"] == "0/0" and NEEDS in said(run.marks["s"]) and path.read_text() == text and "ulkan" not in run.errors


def test_the_scale_changes_in_play_in_start_and_in_a_scene(game, tmp_path):
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=display")
    sizes = [(1280, 960), (320, 240), (1000, 500), (641, 481)]
    scene = " ".join(f"*size:{w},{h} .6 =s{i}" for i, (w, h) in enumerate(sizes))
    run = go(game, tmp_path, f"{NEW_GAME}?scene .60 {scene} {WALK}*size:960,720 .6 =play {START_PAGE}Down Down .10 =page Left .20 =eight Left Left .20 =four "
             "S ?menu .20 =menu play~Return .30 =after .60 =later *size:640,480 .6 =fixed")
    m = run.marks
    assert on_vulkan(run)
    for i, size in enumerate(sizes):
        assert window(m[f"s{i}"]) == size and int(m[f"s{i}"]["scale"]) == fits(m[f"s{i}"]) and m[f"s{i}"]["main"] == "3", m[f"s{i}"]
    assert [m[k]["scale"] for k in ("play", "page", "eight", "four", "menu", "after", "later", "fixed")] == ["3", "3", "8", "4", "4", "4", "4", "4"]
    assert "Follows the window. Now 3x." in said(m["page"]) and saved(tmp_path)["graphics.resolution"] == "4x"


def test_display_in_full_screen(game, tmp_path):
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=display")
    run = go(game, tmp_path, "title~Return .20 =w0 F11 .20 =full F11 .20 =w1")
    m = run.marks
    assert window(m["full"]) != window(m["w0"]) == window(m["w1"]) and all(int(v["scale"]) == fits(v) for v in m.values()), m


def test_too_little_graphics_memory(game, tmp_path):
    settings(tmp_path, "graphics.renderer=high")
    run = go(game, tmp_path, f"*room:3 {TITLE_PAGE}Down Down Right .10 =two Right Right Right Right .20 =eight S ?title .20 =title")
    m = run.marks
    assert (m["two"]["scale"], m["eight"]["scale"], m["eight"]["resolution"]) == ("2", "3", "5/5")
    assert "Not enough graphics memory for 8x. Now 3x." in said(m["eight"]) and saved(tmp_path)["graphics.resolution"] == "8x"


def test_smooth_edges_beside_the_two_rows(game, tmp_path):
    """The row under Resolution, chosen by the player: at once in play, off above 4x and back with 4x, gone with the device; and it needs its memory."""
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=2x")
    run = go(game, tmp_path, f"{NEW_GAME}{WALK}{START_PAGE}Down Down Down .10 =off Right .20 =on Up Right Right Right .20 =six Left .20 =four Down Left .20 =gone Right .20 =again S ?menu play~Return .30 =play "
             "*lose .30 =lost")
    m = run.marks
    assert "pc_game: renderer=vulkan (" in run.errors
    assert [(m[k]["scale"], m[k]["smooth"]) for k in ("off", "on", "six", "four", "gone", "again", "play", "lost")] == [
        ("2", "0/1"), ("2", "1/2"), ("6", "0/1"), ("4", "1/2"), ("4", "0/1"), ("4", "1/2"), ("4", "1/2"), ("1", "0/1")]
    assert saved(tmp_path)["graphics.smooth_edges"] == "on"
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=2x", "graphics.smooth_edges=on")
    run = go(game, tmp_path, f"*room:4 {TITLE_PAGE}Down Down Right Right .20 =four Left Left .20 =two S ?title .20")
    assert [(run.marks[k]["scale"], run.marks[k]["smooth"]) for k in ("four", "two")] == [("4", "1/1"), ("2", "1/2")]
    run = go(game, tmp_path, f"{TITLE_PAGE}Down Down Down .20 =row S ?title .20", "--renderer", "original")
    assert run.marks["row"]["smooth"] == "0/1" and NEEDS in said(run.marks["row"])


def test_steady_models_beside_the_other_rows(game, tmp_path):
    """The row further down, chosen by the player: kept and dark at the original size, at work as soon as Resolution or Smooth edges draws larger, saved,
    gone with the device and with the original renderer."""
    settings(tmp_path, "graphics.renderer=high")
    down, up = "Down " * (STEADY - RESOLUTION), "Up " * (STEADY - RESOLUTION)
    run = go(game, tmp_path, f"{NEW_GAME}{WALK}{START_PAGE}Down Down {down}.10 =off Right .20 =low {up}Right .20 {down}.10 =two {up}Left .20 Down Right .20 {'Down ' * (STEADY - SMOOTH)}.10 =smooth "
             f"{'Up ' * (STEADY - SMOOTH)}Left .20 {'Down ' * (STEADY - SMOOTH)}.10 =again {up}Right .20 S ?menu play~Return .30 =play *lose .30 =lost {START_PAGE}{'Down ' * STEADY}.10 =gone S ?menu play~Return .20")
    m = run.marks
    assert "pc_game: renderer=vulkan (" in run.errors
    assert [(k, m[k]["steady"], m[k]["scale"]) for k in ("off", "low", "two", "smooth", "again", "play", "lost", "gone")] == [
        ("off", "0/0/0", "1"), ("low", "0/1/0", "1"), ("two", "1/1/1", "2"), ("smooth", "1/1/1", "1"), ("again", "0/1/0", "1"), ("play", "1/1/1", "2"), ("lost", "0/1/0", "1"),
        ("gone", "0/1/0", "1")]
    assert STILL in said(m["off"]) and ABOVE in said(m["low"]) and STILL in said(m["two"]) and STILL in said(m["smooth"]) and ABOVE in said(m["again"]) and NEEDS in said(m["gone"])
    assert saved(tmp_path)["graphics.steady_models"] == "on" and saved(tmp_path)["graphics.resolution"] == "2x"
    run = go(game, tmp_path, f"title~Return .20 =title {TITLE_PAGE}{'Down ' * STEADY}.10 =row S ?title .20")
    assert on_vulkan(run) and run.marks["title"]["steady"] == "1/1/1" and STILL in said(run.marks["row"])
    run = go(game, tmp_path, f"{TITLE_PAGE}{'Down ' * STEADY}.10 =row S ?title .20", "--renderer", "original")
    assert run.marks["row"]["steady"] == "0/1/0" and NEEDS in said(run.marks["row"]) and saved(tmp_path)["graphics.steady_models"] == "on"


def test_the_device_is_lost_in_play(game, tmp_path):
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=4x")
    run = go(game, tmp_path, f"{NEW_GAME}{WALK}=on *lose .30 =lost +Up .30 - =walked {START_PAGE}Down .20 =row Down .10 =scale S ?menu play~Return .20 =end")
    m = run.marks
    assert (m["on"]["renderer"], m["on"]["scale"], m["on"]["flicker"]) == ("1/1", "4", "1")
    assert (m["lost"]["renderer"], m["lost"]["scale"], m["lost"]["flicker"]) == ("0/1", "1", "1")
    assert (m["lost"]["x"], m["lost"]["z"]) != (m["walked"]["x"], m["walked"]["z"])
    assert STOPPED in said(m["row"]) and NEEDS in said(m["scale"])
    assert on_vulkan(go(game, tmp_path, "title~Return .20"))              # the next start tries it again


NO_DRIVER = {"VK_ICD_FILENAMES": "/no-driver.json", "VK_DRIVER_FILES": "/no-driver.json"}


def test_settings_from_a_machine_with_vulkan_on_one_without(game, tmp_path):
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=4x", "graphics.upscaler=fsr1")
    run = go(game, tmp_path, f"{NEW_GAME}{WALK}=play {START_PAGE}Down .20 =row Left .20 =back S ?menu play~Return .20 =end", env=NO_DRIVER)
    m = run.marks
    assert run.errors.count("Vulkan cannot start") == 1 and m["play"]["renderer"] == "0/1" and m["play"]["scale"] == "1" and m["play"]["fsr"] == "1"
    assert NO_DEVICE in said(m["row"]) and m["back"]["renderer"] == "0/0" and saved(tmp_path)["graphics.renderer"] == "original"
    again = go(game, tmp_path, "title~Return .20 =title", env=NO_DRIVER)
    assert "Vulkan" not in again.errors and saved(tmp_path)["graphics.resolution"] == "4x"


def test_a_driver_that_takes_the_game_down(game, tmp_path):
    settings(tmp_path, "graphics.renderer=high")
    crash = {"LIVE_CRASH": "1"}
    go(game, tmp_path, "title~Return .20", env=crash, code=-9)
    for _ in range(2):
        run = go(game, tmp_path, f"{TITLE_PAGE}Down .20 =row S ?title .20", env=crash)
        assert run.marks["row"]["renderer"] == "0/1" and CRASHED in said(run.marks["row"])
    go(game, tmp_path, f"{TITLE_PAGE}Down Left Right .20 S ?title .20", env=crash)
    assert on_vulkan(go(game, tmp_path, "title~Return .90"))              # chosen again: tried again


@pytest.mark.parametrize("at_start", [True, False])
def test_a_window_that_cannot_be_shown_through_the_device(game, tmp_path, at_start):
    """The device draws but the window gets nothing from it, from the start on or later: the player sees the game, at the original size, and is told."""
    settings(tmp_path, "graphics.renderer=high", "graphics.resolution=4x", "graphics.steady_models=on")
    run = go(game, tmp_path, f"title~Return .30 !first {'' if at_start else '*lost .20 '}{TITLE_PAGE}Down Down .30 =row !row Down .10 =smooth {'Down ' * (STEADY - SMOOTH)}.10 =steady S ?title .20 =title",
             env={"LIVE_NO_WINDOW": "1"} if at_start else {}, shots=tmp_path / "shots")
    assert "using the standard renderer" in run.errors and run.marks["row"]["renderer"] == "1/1"
    assert all(SMALL in said(run.marks[k]) for k in ("row", "smooth", "steady")), run.marks
    assert all(len((tmp_path / f"shots/{name}.png").read_bytes()) > 5000 for name in ("first", "row"))


def test_the_command_line_wins_and_is_not_saved(game, tmp_path):
    path = settings(tmp_path, "graphics.renderer=high", "graphics.resolution=8x")
    text = path.read_text()
    run = go(game, tmp_path, f"title~Return =title {TITLE_PAGE}Down .20 =row S ?title .20", "--renderer", "original")
    assert "ulkan" not in run.errors and run.marks["row"]["renderer"] == "0/1" and run.marks["title"]["scale"] == "1"
    run = go(game, tmp_path, f"title~Return .20 =title {TITLE_PAGE}Down Down .20 =row S ?title .20 =end", "--scale", "2")
    assert on_vulkan(run) and {v["scale"] for v in run.marks.values()} == {"2"} and "This run was started with a fixed scale: 2x." in said(run.marks["row"])
    assert path.read_text() == text
    text = settings(tmp_path, "graphics.resolution=4x").read_text()
    run = go(game, tmp_path, f"{TITLE_PAGE}.20 =page S ?title .20", "--renderer", "vulkan")
    assert on_vulkan(run) and run.marks["page"]["renderer"] == "1/0" and run.marks["page"]["scale"] == "4" and path.read_text() == text


def test_pictures_of_the_page(game, tmp_path):
    """The page the player sees in each renderer; not black and not the same picture."""
    shots = Path(os.environ.get("GFXROWS_SHOTS", tmp_path / "shots"))
    seen = {}
    for name, rows in (("original", []), *((v, ["graphics.renderer=high", f"graphics.resolution={v}", "graphics.steady_models=on"]) for v in ("original", "2x", "4x"))):
        name = f"{'high' if rows else 'renderer'}-{name}"
        home = tmp_path / name
        settings(home, *rows)
        run = go(game, home, f"*size:1280,960 {TITLE_PAGE}Down Down .30 !{name}-top {'Down ' * (STEADY - RESOLUTION)}.30 !{name}-steady {'Down ' * (LAST - STEADY)}.30 =end !{name}-end", shots=shots)
        assert all(word in said(run.marks["end"]) for word in ("Smooth edges", "Steady models", "Scaling", "Filter"))      # the page moved on to its last row
        for part in ("top", "steady", "end"):
            seen[name, part] = (shots / f"{name}-{part}.png").read_bytes()
    assert all(len(v) > 5000 for v in seen.values()) and len(set(seen.values())) == len(seen) == 12, {k: len(v) for k, v in seen.items()}


KEYS = "Up Down Left Right Z X S A Q W 1 2 Return".split()


def random_player(seed, passes):
    """Presses, chords and window sizes; START, the options pages and everything in them come up as they may."""
    rng, out, used = random.Random(seed), [], 0
    while used < passes:
        kind = rng.random()
        if kind < .04:
            out.append(f"*size:{rng.randint(100, 1500)},{rng.randint(100, 1100)}")
            used += 1
        elif kind < .06:
            out += ["*blur", f".{rng.randint(1, 60)}", rng.choice(KEYS), "*focus"]
            used += 80
        elif kind < .09:        # to the Graphics page the way a player goes, then some presses there
            words = ["Return", ".30", "Up", "Up", "Up", "Z", ".30", "2", ".10", "2", ".10", "Down", "Down"]
            words += [rng.choice(["Left", "Right", "Z", "Down", "Up"]) for _ in range(rng.randint(1, 12))] + ["S", ".20", "Return", ".30"]
            out += words
            used += 16 * len(words)
        else:
            held = rng.randint(1, 40) if rng.random() < .5 else 4
            out.append(f"{'+'.join(rng.sample(KEYS, rng.choice([1, 1, 1, 2, 3])))}:{held}")
            used += held + 3
    return " ".join(out)


PASS = re.compile(r"^pc_game: pass (\d+) ram=(\w+) scale=(\d)$", re.M)
SEEDS = [int(s) for s in os.environ.get("GFXROWS_SEEDS", "1 2 3 4").split()]


CHANGE = f"free~Z {START_PAGE}Down Down Right .10 Right .10 Left .10 S ?menu play~Return "      # one visit that changes the scale from any value


# the keys of control scheme 2.0 for the same buttons (pad_sdl.c, default_key); the others are the same
TWO = {"Z": "Space", "X": "Left_Shift", "S": "E", "A": "F", "Q": "3", "W": "4", "1": "Q", "Up": "W", "Down": "S", "Left": "A", "Right": "D"}


def in_scheme_2(script):
    """The script with each key replaced by scheme 2.0's key for its button: KEY, KEY+KEY:N and STATE~KEY,KEY."""
    out = []
    for word in script.split():
        state, tilde, keys = word.rpartition("~")
        if word[0] not in ".*?=!-":
            keys, colon, held = keys.partition(":")
            word = state + tilde + "".join(TWO.get(k, k) for k in re.split(r"([+,])", keys)) + colon + held
        out.append(word)
    return " ".join(out)


def trace(run, name):
    """[(pass, RAM hash, scale)] of a run with --trace-passes: every pass from the first on, or an AssertionError. A pass that two traces lack alike
    would else be compared by neither."""
    found = PASS.findall(run)
    numbers = [int(n) for n, *_ in found]
    assert numbers and numbers == list(range(numbers[0], numbers[0] + len(numbers))) and numbers[0] <= 1 and len(numbers) == run.count("pc_game: pass "), (
        f"{name}: the trace is not whole: {len(numbers)} passes, from {numbers[:1]} to {numbers[-1:]}")
    return found


def twins(game, folder, seed, passes, **env):
    """The same player on the original renderer and on High resolution; the first pass whose RAM differs, or None."""
    script = f"*questions *returns {NEW_GAME}{CHANGE}{random_player(seed, passes)}"       # it may open Quit game (answered with No), or turn Pause in background on
    if seed % 2 == 0:
        script = in_scheme_2(script)
    start, larger = random.Random(seed).choice(VALUES), ["graphics.steady_models=on", *(["graphics.smooth_edges=on"] if seed % 4 in (1, 2) else [])]
    runs = {}
    for name, rows in (("original", []), ("high", ["graphics.renderer=high", f"graphics.resolution={start}", *larger])):
        settings(folder / name, f"controls.scheme={'1.0' if seed % 2 else '2.0'}", *rows)
        runs[name] = go(game, folder / name, script, "--trace-passes", env=env)
    a, b = (trace(runs[name].text, name) for name in ("original", "high"))
    assert on_vulkan(runs["high"]) and {s for *_, s in a} == {"1"} and len({s for *_, s in b}) > 1, "no change of scale on the way"
    first = next((int(x[0]) for x, y in zip(a, b) if x[:2] != y[:2]), None)
    print(f"seed {seed}: {len(a)} and {len(b)} passes, first difference {first}, scales {sorted({s for *_, s in b})}, from {start}")
    return first, a, b, runs


def took(run):
    return [(int(n), key) for n, key in re.findall(r"^took pass=(\d+) (\S+)$", run.text, re.M)]


@pytest.mark.parametrize("seed", SEEDS)
def test_the_renderer_and_its_scale_change_nothing_else(game, tmp_path, seed):
    """THE DEFINITION: with the same input, the whole of the game's RAM is the same at the top of every pass of the frame loop, whatever the rows
    Renderer and Resolution say, whatever is chosen in them on the way and whatever size the window has. ONE EXCEPTION: the menu's sound for a press that
    changes a row of the Graphics page. A row that is greyed in one renderer takes no press there, so only the other one plays it. That sound is
    silent in both runs here (LIVE_QUIET); the next test shows that it is all there is. Even seeds play with control scheme 2.0, odd ones with 1.0."""
    passes = int(os.environ.get("GFXROWS_PASSES", "5000"))
    first, a, b, _ = twins(game, tmp_path, seed, passes, LIVE_QUIET="1")
    assert first is None and len(a) == len(b) > passes, f"first differing pass {first}; {len(a)} and {len(b)} passes"


def test_the_menus_sound_is_the_only_exception(game, tmp_path):
    """The same twins with the sound: equal up to the first press that one renderer's page takes and the other's refuses, and different from there on."""
    first, _, _, runs = twins(game, tmp_path, 1, 300)
    a, b = took(runs["original"]), took(runs["high"])
    apart = next(min(x[0], y[0]) for x, y in zip([*a, (10**9, "")], [*b, (10**9, "")]) if x != y)
    assert first is not None and 0 <= first - apart <= 2, (first, apart, a[:9], b[:9])


FRAMES = range(300, 4200, 150)      # the vblanks whose picture is asked for
KEPT = "config/mml-pc/config-2.0.ini"       # the one file a player's run leaves here: no memory card, no crash


def default_game(name, program):
    """What a run of `program` leaves with the recorded settings, play timer on and Fix flicker at its player default: its passes, its pictures by name, its other files, its messages."""
    home = BUILD / "gfxrows-default" / name       # --dump-frame writes under build/ only
    shutil.rmtree(home, ignore_errors=True)
    settings(home, "game.play_timer=on")
    dumps = [word for v in FRAMES for word in ("--dump-frame", str(v), str(home / f"{v}.png"))]
    presses = [w for at, b in ((400, "START"), (700, "START"), *((900 + 60 * i, "CROSS") for i in range(50))) for w in ("--press", f"cd:9+{at}", b)]
    p = subprocess.run([str(program), "--play", "--headless", "--no-launcher", "--chd", str(DISC), "--no-card1", "--no-audio", "--trace-passes", "--frames", "2600", *presses,
                        *dumps], env={**screen_env(), "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data")},
                       capture_output=True, text=True, timeout=3000)
    assert p.returncode == 0, p.stderr[-1500:]
    return (p.stdout, {f.name: f.read_bytes() for f in home.glob("*.png")},
            {str(f.relative_to(home)): f.read_bytes() for f in home.rglob("*") if f.is_file() and f.suffix != ".png"}, p.stderr)


def the_same_game(before, now):
    """Two runs of default_game. Each must have everything that was asked for, by the request and not by what the other one has; then they are compared."""
    passes = {}
    for name, (out, pictures, files, _) in (("before", before), ("now", now)):
        passes[name] = trace(out, name)
        assert len(passes[name]) > 2000, f"{name}: {len(passes[name])} passes"
        wanted, there = {f"{v}.png" for v in FRAMES}, {k for k, v in pictures.items() if v}
        assert there == wanted, f"{name}: missing {sorted(wanted - there)}, not asked for {sorted(there - wanted)}"
        assert set(files) == {KEPT} and files[KEPT], f"{name}: the files {sorted(files)}, not [{KEPT!r}]"
    first = next((x[0] for x, y in zip(passes["before"], passes["now"]) if x != y), None)
    assert first is None and len(passes["before"]) == len(passes["now"]), f"first differing pass {first}"
    different = [k for k in sorted(before[1]) if before[1][k] != now[1][k]]
    assert not different, f"pictures that differ: {different}"
    assert before[2] == now[2], "the settings file differs"
    assert before[3] == now[3], (before[3][-500:], now[3][-500:])


@pytest.mark.skipif("MML_GFXROWS_BASE" not in os.environ, reason="MML_GFXROWS_BASE=PROGRAM of the integration branch")
def test_the_default_game_is_the_one_before():
    """With graphics.fix_flicker unset (On for a player in this build) and game.play_timer on: memory at every pass, the pictures and the settings file, against the program of the integration branch; and the same
    two runs with one thing taken from the one, from the other and from both, which must be refused each time."""
    before, now = default_game("before", os.environ["MML_GFXROWS_BASE"]), default_game("now", BUILD / "pc_game")
    the_same_game(before, now)
    print(f"{now[0].count('pc_game: pass ')} passes, {len(now[1])} pictures, files {sorted(now[2])}")
    refuses_what_is_missing(before, now)


def without(run, what):
    out, pictures, files, said = run
    if what == "picture":
        return out, {k: v for k, v in pictures.items() if k != "1500.png"}, files, said
    if what == "empty picture":
        return out, {**pictures, "1500.png": b""}, files, said
    if what == "settings file":
        return out, pictures, {}, said
    return re.sub(r"^pc_game: pass 1500 .*\n", "", out, flags=re.M), pictures, files, said


def refuses_what_is_missing(before, now):
    for what in ("picture", "empty picture", "settings file", "pass"):
        for where, one, two in (("before", without(before, what), now), ("now", before, without(now, what)), ("both", without(before, what), without(now, what))):
            with pytest.raises(AssertionError) as refused:
                the_same_game(one, two)
            text = str(refused.value).splitlines()[0]
            print(f"planted fault: {what} missing in {where}: {text}")
            assert text.startswith(("now: " if where == "now" else "before: ")) and any(w in text for w in ("missing ['1500.png']", "the files []", "not whole")), text


def test_the_keys_of_scheme_2_are_the_programs():
    """TWO against the program's own table: every key a script presses that scheme 2.0 moves, and no other."""
    source = (ROOT / "src/pc/sdl/pad_sdl.c").read_text()
    plain = dict(re.findall(r"MAP\(SDL_SCANCODE_(\w+), (PC_PAD_\w+)\)", source[:source.index("static bool modern_keys;")]))
    table = source[source.index("static int default_key("):]
    moved = {bit: key for key, bit in re.findall(r"MAP\(SDL_SCANCODE_(\w+), (PC_PAD_\w+)\)", table[:table.index("};")])}
    assert len(moved) == 11 and {k: moved.get(plain[k.upper()], k.upper()) for k in KEYS} == {
        k: {"Left_Shift": "LSHIFT"}.get(TWO.get(k, k), TWO.get(k, k).upper()) for k in KEYS}
    assert in_scheme_2("title~Z,Return .30 ?play *size:1,2 A+Up+W:4 2 =S") == "title~Space,Return .30 ?play *size:1,2 F+W+4:4 2 =S"


def test_the_names_used_here_are_the_tables():
    assert VALUES == names("graphics.resolution")


def test_a_run_off_the_card_is_refused(tmp_path, monkeypatch):
    """In a card run, a Vulkan run on another device or without a renderer line is refused and fails the ledger."""
    import shlex
    monkeypatch.setenv(gpu_run.CARD, "Some Card")
    monkeypatch.setenv(gpu_run.SCREEN, ":0")
    ledger = tmp_path / "ledger"
    monkeypatch.setenv(gpu_run.LEDGER, str(ledger))
    fake = tmp_path / "game"

    def write(stderr, code=0):
        fake.write_text(f"#!/bin/sh\nprintf %s {shlex.quote(stderr)} >&2\nexit {code}\n")
        fake.chmod(0o755)

    write("pc_game: renderer=vulkan (Some Card)\npc_game: video=x11 renderer=vulkan (Some Card)\n")
    go(fake, tmp_path / "ok", "title~Return")
    assert gpu_run.verdict(ledger, 0)[0] == 0

    for stderr, match in [
        ("pc_game: renderer=vulkan (llvmpipe (LLVM 20.1.2, 256 bits))\n", "draws on llvmpipe"),
        ("pc_game: renderer=vulkan (Some Card)\npc_game: video=x11 renderer=vulkan (llvmpipe)\n", "draws on llvmpipe"),
        ("", "no device that can be read"),
    ]:
        write(stderr)
        with pytest.raises(gpu_run.CardError, match=match):
            go(fake, tmp_path / "bad", "title~Return")
    assert "3 not on the card" in gpu_run.verdict(ledger, 0)[1]


CROSSHAIR_PLAY = (f"{NEW_GAME}scene~Space .60 Return .30 Space:120 .10 ?free free~Space play~Space .60 =begin *look:200,0 .6 =aim *look:-150,30 .6 *down .4 =fire *up .30 "
                  "+W .20 - .10 *mb:3:1 .20 =lock *look:60,0 .6 *mb:3:0 .20 *look:-40,-20 .6 =end")


@pytest.mark.parametrize("rate", ["30", "60"])
def test_crosshair_off_on_the_high_resolution_renderer(game, tmp_path, rate):
    """Scheme 2.0 with the mouse on the High resolution renderer, at 30 and at 60 FPS (whose pictures in between draw the mark too, from the same
    function): with Crosshair off no list handed to the window has an aiming mark, with it on many have; the game's memory and its own picture
    are the same on every pass of the two runs (the first differing pass is named)."""
    runs = {}
    for mode in ("on", "off"):
        home = tmp_path / mode
        settings(home, "graphics.renderer=high", "graphics.resolution=2x", f"graphics.frame_rate={rate}", "controls.scheme=2.0", "game.skip_cutscenes=on", f"controls.crosshair={mode}")
        runs[mode] = go(game, home, CROSSHAIR_PLAY, more={"LIVE_TWIN": "1"})
        assert on_vulkan(runs[mode]), runs[mode].errors[-800:]
        assert list(runs[mode].marks) == ["begin", "aim", "fire", "lock", "end"], list(runs[mode].marks)
    twin = {mode: re.findall(r"^twin (\d+) ([0-9a-f]{16}) ([0-9a-f]{16}) ", run.text, re.M) for mode, run in runs.items()}
    assert len(twin["on"]) == len(twin["off"]) > 500, (len(twin["on"]), len(twin["off"]))
    first = next((a for a, b in zip(twin["on"], twin["off"]) if a != b), None)
    assert first is None, f"first differing pass {first[0]}"
    on, off = runs["on"].marks, runs["off"].marks
    assert {m["crosshair"] for m in on.values()} == {"1/1"} and {m["crosshair"] for m in off.values()} == {"0/0"}
    assert (on["aim"]["sight"], on["fire"]["sight"], off["aim"]["sight"], off["fire"]["sight"]) == ("1", "1", "0", "0")
    assert int(off["end"]["sights"]) == 0 and int(on["end"]["sights"]) > 60 and int(on["end"]["sets"]) == int(off["end"]["sets"]) and on["end"]["full"] == off["end"]["full"] == "0"
    assert all(on[k][f] == off[k][f] for k in on for f in ("pass", "x", "z", "yaw", "pitch", "fire", "act")), (on["end"], off["end"])
    print(f"crosshair on the High resolution renderer at {rate} FPS: {len(twin['on'])} passes the same; lists with a mark {on['end']['sights']} of {on['end']['sets']} with it, "
          f"{off['end']['sights']} of {off['end']['sets']} without")
