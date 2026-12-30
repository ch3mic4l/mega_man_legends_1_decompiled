"""The 2.0 option table (src/pc/features/options/), its config section, --option, and fast loading, the first row in use.

tests/pc_option_table.c runs the real table, config parser and fast loading notification, built twice: as shipped, and
with every feature in the build. The last tests need `make pc`; the load one also the disc.
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import original  # noqa: E402

PROGRAM = ROOT / "build/pc/pc_game"
CHD = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
NOT_BUILT = "Not included in this build"
SCHEME, RENDERER = "Needs control scheme 2.0", "Needs the High resolution renderer"
UNLISTED = "not on screen"      # the page cell of a row no page shows
CROSSHAIR_OFF = "Crosshair is off"

# The table as the user agreed it: key -> (values, a player's default, a developer run's, page, label, when it applies). A new row states both
# defaults, a changed one is changed here too. The developer run's is 1.0's behaviour: the kept replays and comparisons depend on it.
ROWS = {
    "controls.scheme": ("1.0|2.0", "2.0", "1.0", "Controls", "Control scheme", "on close"),
    "controls.mouse_sensitivity": ("1..10", "5", "5", "Controls", "Mouse sensitivity", "now"),
    "controls.stick_sensitivity": ("1..10", "5", "5", "Controls", "Stick sensitivity", "now"),
    "controls.invert_stick": ("off|on", "off", "off", "Controls", "Invert right stick", "now"),
    "controls.crosshair_color": ("white|red|orange|yellow|green|cyan|blue|pink", "white", "white", "Controls", "Crosshair color", "now"),
    "controls.crosshair_size": ("1..10", "4", "4", "Controls", "Crosshair size", "now"),
    "controls.crosshair_opacity": ("10|20|30|40|50|60|70|80|90|100", "100", "100", "Controls", "Crosshair opacity", "now"),
    "controls.button_pictures": ("shapes|ybax|xaby|auto", "auto", "shapes", "Controls", "Button pictures", "now"),
    "controls.bindings": ("-", "-", "-", "Controls", "Key bindings", "now"),
    "graphics.display": ("windowed|fullscreen", "windowed", "windowed", "Graphics", "Display", "now"),
    "graphics.renderer": ("original|high", "original", "original", "Graphics", "Renderer", "restart"),
    "graphics.resolution": ("original|2x|3x|4x|6x|8x|display", "original", "original", "Graphics", "Resolution", "now"),
    "graphics.smooth_edges": ("off|on", "off", "off", "Graphics", "Smooth edges", "now"),
    "graphics.upscaler": ("off|fsr1|fsr2.3|fsr3.1", "off", "off", "Graphics", "Upscaler", "now"),
    "graphics.upscaler_quality": ("native|quality|balanced|performance|ultra", "native", "native", "Graphics", "Upscaler quality", "now"),
    "graphics.frame_rate": ("30|60", "30", "30", "Graphics", "Frame rate", "now"),
    "graphics.fix_flicker": ("off|on", "on", "off", "Graphics", "Fix flicker", "now"),      # a developer run's: with the original renderer
    "graphics.steady_models": ("off|on", "off", "off", "Graphics", "Steady models", "now"),
    "graphics.scaling": ("4:3|integer|stretch", "4:3", "4:3", "Graphics", "Scaling", "now"),
    "graphics.filter": ("nearest|linear", "nearest", "nearest", "Graphics", "Filter", "now"),
    "game.run_and_shoot": ("off|on", "on", "off", "Game", "Run and shoot", "on close"),
    "game.fast_loading": ("off|on", "on", "off", "Game", "Fast loading", "next load"),
    "game.save_anywhere": ("off|on", "on", "off", "Game", "Save anywhere", "on close"),
    "game.play_timer": ("off|on", "on", "off", UNLISTED, "Play timer", "now"),        # a valid key that stands on no page (the user, 2026-12-29)
    "game.skip_cutscenes": ("off|on", "on", "off", "Game", "Skip cutscenes", "now"),
    "game.mash_text": ("off|on", "on", "off", "Game", "Mash through text", "now"),
    "game.long_drops": ("off|on", "on", "off", "Game", "Drops last longer", "now"),
    "game.pause_background": ("off|on", "on", "off", "Game", "Pause in background", "now"),
    # the newest id is the last; on the Controls page the row stands above Crosshair color (pc_option_in_menu). On in a developer run too: 1.0 has no mark to turn off
    "controls.crosshair": ("off|on", "on", "on", "Controls", "Crosshair", "now"),
}
ELSEWHERE = {"graphics.display": "[game] fullscreen", "graphics.scaling": "[display] fit", "graphics.filter": "[display] filter"}
MARK = ("controls.crosshair_color", "controls.crosshair_size", "controls.crosshair_opacity")      # greyed while the Crosshair row is Off
LOOK = ("controls.crosshair", "controls.crosshair_opacity", "controls.crosshair_size", "controls.crosshair_color", "controls.mouse_sensitivity", "controls.stick_sensitivity", "controls.invert_stick")
HIGH = ("graphics.resolution", "graphics.smooth_edges", "graphics.frame_rate", "graphics.steady_models")        # in the build, and usable while the High resolution renderer runs
IN_USE = ("controls.scheme", *LOOK, "controls.button_pictures", "controls.bindings", "graphics.renderer", *HIGH, "graphics.upscaler", "graphics.upscaler_quality", "graphics.fix_flicker",
          *ELSEWHERE, *(key for key in ROWS if key.startswith("game.")))
FLICKER = "graphics.fix_flicker"       # on for a player too; a developer run's follows the renderer, so it has no one old value
PLAYER_ON = [key for key, row in ROWS.items() if row[1] != row[2] and row[0] in ("off|on", "1.0|2.0")]     # the ten a player starts with on
PLAYER_OTHER = [key for key, row in ROWS.items() if row[1] != row[2] and key not in PLAYER_ON]              # first-fix: the button pictures follow the controller
OLD_WAY = [key for key in PLAYER_ON if key != FLICKER]      # the nine whose old way is one value (tools/pc/original.py ROWS: the scheme and the eight of the Game page, `game.pause_background` the newest); Fix flicker's goes by the renderer
IN_CONFIG = [key for key in ROWS if key not in ELSEWHERE and key != "controls.bindings"]


def names(key):
    values = ROWS[key][0]
    return [str(n) for n in range(1, 11)] if ".." in values else values.split("|")


def index(key, name):
    """The number a value has in the program."""
    return int(name) if ".." in ROWS[key][0] else names(key).index(name)


@pytest.fixture(scope="module")
def programs(tmp_path_factory):
    out = tmp_path_factory.mktemp("options")
    for name, later, joined in (("shipped", 0, 1), ("all", 1, 1), ("before", 0, 0)):      # before: a program whose picture path takes no upscaler
        p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", f"-DPC_OPTION_LATER={later}",
                            f"-DPC_FSR_JOINED={joined}", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/cd", "-Isrc/pc/game", "tests/pc_option_table.c",
                            "src/pc/features/options/option_table.c", "src/pc/features/fast_loading/fast_loading.c",
                            "src/pc/game/user_config.c", "src/pc/game/user_paths.c", "-o", out / name],
                           cwd=ROOT, capture_output=True, text=True)
        assert p.returncode == 0, p.stderr
    return out


@pytest.fixture(scope="module")
def run(programs):
    def steps(*args, build="all", err=False):
        p = subprocess.run([programs / build, *map(str, args)], capture_output=True, text=True, timeout=30)
        assert p.returncode == 0, p.stderr
        return (p.stdout.splitlines(), p.stderr.splitlines()) if err else p.stdout.splitlines()
    return steps


def listed(lines):
    return {f[0]: tuple(f[1:]) for f in (line.split("\t") for line in lines)}


def test_the_table_is_the_agreed_one(run):
    got = listed(run("list", build="shipped"))
    assert list(got) == list(ROWS)
    for key, row in ROWS.items():
        assert len(row) == 6, f"{key}: state a player's and a developer run's default"
        assert got[key] == (*row[:2], *row[3:], SCHEME if key in LOOK else RENDERER if key in HIGH else "Needs an upscaler" if key == "graphics.upscaler_quality" else "-" if key in IN_USE else NOT_BUILT)
        assert re.fullmatch(r"(controls|graphics|game)\.[a-z_]+", key) and row[3] in (key.split(".")[0].capitalize(), UNLISTED)
    assert [key for key, row in ROWS.items() if row[3] == UNLISTED] == ["game.play_timer"]


@pytest.mark.parametrize("build", ["shipped", "all"])
def test_every_feature_reads_as_off_in_a_developer_run(run, build):
    for line in run("start", "rows", build=build):
        key, fields = line.split(" ", 1)
        row = dict(f.split("=", 1) for f in re.sub(r"(setting=)(.*)( read=)", lambda m: m[1] + m[2].replace(" ", "_") + m[3], fields).split())
        assert row["read"] == row["off"], line
        assert row["fallback"] == ("-1" if key == "controls.button_pictures" or key in PLAYER_ON else row["off"])     # -1: nobody chose
        assert row["player"] == ("3" if key == "controls.button_pictures" else "1" if key in PLAYER_ON else "0")     # 3: auto
        assert ROWS[key][2] == "-" or int(row["off"]) == index(key, ROWS[key][2])
        assert row["setting"].replace("_", " ") == ELSEWHERE.get(key, "-")
        assert row["built"] == ("1" if build == "all" or key in IN_USE else "0")


@pytest.mark.parametrize("build", ["shipped", "all"])
def test_the_default_of_every_row_for_a_player_and_for_a_developer(run, build):
    assert PLAYER_ON == ["controls.scheme", "graphics.fix_flicker", *(key for key in ROWS if key.startswith("game."))] and len(PLAYER_ON) == 10
    assert PLAYER_OTHER == ["controls.button_pictures"]
    assert original.ROWS == {key: ROWS[key][2] for key in OLD_WAY} and len(OLD_WAY) == 9 and "game.pause_background" in OLD_WAY       # what the tools with --play name
    assert original.FLICKER == FLICKER and FLICKER not in original.ROWS and [key for key, row in ROWS.items() if row[1] != row[2]] == [
        *PLAYER_ON[:1], *PLAYER_OTHER, *PLAYER_ON[1:]] and PLAYER_ON[1] == FLICKER
    nine = [arg for key in OLD_WAY for arg in ("--option", f"{key}={ROWS[key][2]}")]
    # Fix flicker as a developer run has it with the renderer that draws, which the helper names with it (tests/test_original_callers.py)
    assert original.options(renderer="original") == [*nine, "--option", f"{FLICKER}=off", "--renderer", "original"]
    assert original.options(renderer="vulkan") == [*nine, "--option", f"{FLICKER}=on", "--renderer", "vulkan"]
    assert original.options(renderer="original", cd_timing=True) == [*original.options(renderer="original")[:4], *original.options(renderer="original")[6:]]
    assert original.CONFIG.splitlines() == ["[options]", *nine[1::2]]
    gets = [step for key in ROWS for step in ("get", key)]
    for steps, column in ((["player", "start"], 1), (["start"], 2)):
        for (key, row), line in zip(ROWS.items(), run(*steps, *gets, build=build), strict=True):
            if key != "controls.bindings":      # an action has no value
                assert re.match(r"(\d+)/(\d+) ", line).groups() == (str(index(key, row[column])),) * 2, (key, steps, line)


def shown(run, *steps, build="shipped"):
    """{key: is the row on a page of the Options screen}, as the pages themselves ask (options_menu.c row_at: pc_option_shown)."""
    rows = [line.split() for line in run(*steps, "shown", build=build)]
    assert [key for key, _ in rows] == list(ROWS) and all(flag in ("0", "1") for _, flag in rows), rows      # every row answers, none twice
    return {key: flag == "1" for key, flag in rows}


@pytest.mark.parametrize("build", ["shipped", "all", "before"])
@pytest.mark.parametrize("steps", [("start",), ("player", "start"), ("player", "set", "game.play_timer=off", "start"), ("set", "game.play_timer=on", "start")])
def test_play_timer_stands_on_no_page_and_every_other_row_does(run, build, steps):
    """The Game page has seven rows; the timer's is on none, for a player and in a developer run, whatever it is set to. The rows a build leaves out
    are the only others a player's pages leave out (a developer run greys them), so the new flag hides this one row and nothing else. Since FSR 2.3
    and 3.1 joined the picture every build has Upscaler quality; only `before`, a program whose picture path takes no upscaler, leaves it out."""
    got = shown(run, *steps, build=build)
    left_out = {"game.play_timer"} | ({"graphics.upscaler_quality"} if build == "before" and steps[0] == "player" else set())
    assert {key for key, there in got.items() if not there} == left_out
    assert [key for key in ROWS if key.startswith("game.") and got[key]] == [
        "game.run_and_shoot", "game.fast_loading", "game.save_anywhere", "game.skip_cutscenes", "game.mash_text", "game.long_drops", "game.pause_background"]


def menu_order():
    """The rows as the pages order them: the ids' order, but Crosshair, the newest id, directly above Crosshair color."""
    want = [key for key in ROWS if key != "controls.crosshair"]
    want.insert(want.index("controls.crosshair_color"), "controls.crosshair")
    return want


def test_the_pages_order_is_the_ids_with_crosshair_above_its_three_rows(run):
    """Every row once, in the ids' order, but the newest id: Crosshair stands directly above Crosshair color, so on the Controls page."""
    want = menu_order()
    assert run("order") == want and sorted(want) == sorted(ROWS) and list(ROWS)[-1] == "controls.crosshair"
    controls = [key for key in want if key.startswith("controls.")]
    assert controls[controls.index("controls.crosshair"):][:4] == ["controls.crosshair", *MARK] and controls.index("controls.crosshair") == 4


def test_an_old_settings_file_keeps_its_play_timer(run, tmp_path):
    """game.play_timer in a file written before the row left the page: read without a warning, in force, and still there, word for word, after the
    pages save another row; --option takes it as before; and a key that never was is still refused (the nearest thing that must not pass)."""
    for value, number in (("off", "0"), ("on", "1")):
        path = tmp_path / f"{value}.ini"
        text = f"# mine\n[game]\nscale=2\n# Options\n[options]\ngame.play_timer={value}\ngame.mash_text=off\n"
        path.write_text(text)
        got, warnings = config(run, path, err=True)
        assert not warnings and got["game.play_timer"] == number
        assert run("player", "import", path, "start", "get", "game.play_timer") == [f"{number}/{number} -"]
        run("player", "import", path, "start", "save", path, "controls.crosshair=off")
        after = path.read_text().splitlines()
        assert [line for line in after if line != "controls.crosshair=off"] == text.splitlines() and after.count("controls.crosshair=off") == 1
        assert config(run, path)["game.play_timer"] == number
    assert run("player", "start", "get", "game.play_timer", "set", "game.play_timer=off", "get", "game.play_timer") == ["1/1 -", "0/0 -"]
    assert run("start", "get", "game.play_timer") == ["0/0 -"]     # a developer run's, as before
    assert run("set", "game.play_time=off") == ["error: --option: no option of that name (see --list-options): game.play_time=off"]
    path = tmp_path / "wrong.ini"
    path.write_text("[options]\ngame.play_time=off\ngame.play_timer=maybe\n")
    got, warnings = config(run, path, err=True)
    assert got["game.play_timer"] == "-1" and [re.search(r":(\d+): invalid (\S+);", w).groups() for w in warnings] == [("2", "game.play_time"), ("3", "game.play_timer")]


def test_crosshair_off_greys_its_three_rows_and_only_with_scheme_2(run):
    """Off is in force at once and greys Color, Size and Opacity with its own reason; with the 1.0 controls the row is greyed like the color row
    (it reads On, and the three rows keep the scheme's reason, never the new one); nothing else is greyed by it."""
    marks = [step for key in MARK for step in ("get", key)]
    off = ("set", "controls.crosshair=off")
    assert run("player", "start", "get", "controls.crosshair", *marks) == ["1/1 -", "0/0 -", "4/4 -", "9/9 -"]
    chosen = ("set", "controls.crosshair_color=pink", "set", "controls.crosshair_size=9", "set", "controls.crosshair_opacity=10")
    assert run("player", "start", *chosen, *marks, *off, "get", "controls.crosshair", *marks, "set", "controls.crosshair=on", *marks) == [
        "7/7 -", "9/9 -", "0/0 -", "0/0 -", f"0/7 {CROSSHAIR_OFF}", f"4/9 {CROSSHAIR_OFF}", f"9/0 {CROSSHAIR_OFF}", "7/7 -", "9/9 -", "0/0 -"]
    assert run("player", "start", *off, "row", "controls.crosshair", *(s for key in MARK for s in ("row", key))) == ["-", *[CROSSHAIR_OFF] * 3]
    assert run("player", "watch", "controls.crosshair", "start", *off, *off, "set", "controls.crosshair=on") == ["changed 1 0", "changed 0 1"]     # at once
    old = ("set", "controls.scheme=1.0")
    assert run("player", *old, "start", "get", "controls.crosshair", *marks) == [f"1/1 {SCHEME}", f"0/0 {SCHEME}", f"4/4 {SCHEME}", f"9/9 {SCHEME}"]
    assert run("player", *old, *off, "start", "get", "controls.crosshair", *marks) == [f"1/0 {SCHEME}", f"0/0 {SCHEME}", f"4/4 {SCHEME}", f"9/9 {SCHEME}"]
    assert run("start", "get", "controls.crosshair", *off, "get", "controls.crosshair") == [f"1/1 {SCHEME}", f"1/0 {SCHEME}"]       # a developer run: scheme 1.0
    assert run("set", "controls.scheme=2.0", "start", "get", "controls.crosshair", *marks) == ["1/1 -", "0/0 -", "4/4 -", "9/9 -"]   # and its scheme 2.0 has the mark
    others = [key for key in ROWS if key not in MARK and key != "controls.crosshair" and key != "controls.bindings"]
    gets = [step for key in others for step in ("get", key)]
    assert run("player", "start", *gets) == run("player", "start", *off, *gets)
    assert run("player", "start", *off, "help", "controls.crosshair_color", "help", "controls.crosshair") == [CROSSHAIR_OFF, "Shows the aiming mark. Works at once."]


def test_a_player_finds_the_rows_of_scheme_2_usable(run):
    steps = [step for key in LOOK for step in ("get", key)]
    assert all(line.endswith(" -") for line in run("player", "start", *steps, build="shipped"))
    assert all(line.endswith(SCHEME) for line in run("player", "set", "controls.scheme=1.0", "start", *steps, build="shipped"))


@pytest.mark.parametrize("key", PLAYER_ON)
def test_a_players_choice_of_the_old_way_is_written_and_kept(run, tmp_path, key):
    """No key: the player's default, and saving something else writes none. 1.0's way is written, also over a line that is no value; so is 2.0's again."""
    path, get = tmp_path / "config.ini", ("get", key)
    old, new = names(key)
    path.write_text("[options]\n")
    assert run("import", path, "player", "start", *get) == ["1/1 -"]
    run("player", "save", path, "controls.invert_stick=on")
    assert key not in path.read_text() and run("player", "import", path, "start", *get) == ["1/1 -"]
    for value, now in ((old, "0/0 -"), (new, "1/1 -"), (old, "0/0 -")):
        run("player", "import", path, "start", "save", path, f"{key}={value}")
        assert path.read_text().count(f"{key}={value}\n") == path.read_text().count(key) == 1
        assert run("player", "import", path, "start", *get) == run("import", path, "start", *get) == [now]
    path.write_text(f"[options]\n{key}=nonsense\n")
    assert run("player", "import", path, "start", *get) == ["1/1 -"]
    for value, now in ((new, "1/1 -"), (old, "0/0 -")):
        path.write_text(f"[options]\n{key}=nonsense\n")
        run("player", "save", path, f"{key}={value}")
        assert path.read_text() == f"[options]\n{key}={value}\n" and run("player", "import", path, "start", *get) == [now]


def test_button_pictures_follow_the_controller_for_a_player_who_has_not_chosen(run, tmp_path):
    """Auto for a player, the shapes in a developer run. A chosen value holds in both, also one that is the default; what nobody chose is not written."""
    path, get = tmp_path / "config.ini", ("get", "controls.button_pictures")
    assert run("start", *get, "player", *get) == ["0/0 -", "3/3 -"]
    path.write_text("")
    run("save", path, "game.fast_loading=on")
    assert "button_pictures" not in path.read_text() and run("player", "import", path, "start", *get) == ["3/3 -"]
    for n, value in enumerate(("shapes", "ybax", "xaby", "auto")):
        run("player", "save", path, f"controls.button_pictures={value}")
        assert f"controls.button_pictures={value}\n" in path.read_text()
        assert run("import", path, "start", *get, "player", *get) == [f"{n}/{n} -"] * 2


def test_a_row_not_in_the_build_keeps_its_value_and_reads_as_off(run):
    assert run("set", "graphics.renderer=high", "set", "graphics.upscaler_quality=quality", "start", "get", "graphics.upscaler_quality", build="before") == [
        f"0/1 {NOT_BUILT}"]
    # a value of its own can be missing too
    assert run("set", "graphics.renderer=high", "set", "graphics.upscaler=fsr2.3", "start", "get", "graphics.upscaler", build="before") == [f"0/2 {NOT_BUILT}"]


def test_the_frame_rate_works_only_while_the_high_resolution_renderer_runs(run):
    get = ("get", "graphics.frame_rate")
    chosen = ("set", "graphics.frame_rate=60")
    assert run("start", *get, build="shipped") == [f"0/0 {RENDERER}"]
    assert run(*chosen, "start", *get, build="shipped") == [f"0/1 {RENDERER}"]
    assert run("set", "graphics.renderer=high", "start", *get, *chosen, *get, "set", "graphics.frame_rate=30", *get, build="shipped") == ["0/0 -", "1/1 -", "0/0 -"]


def test_smooth_edges_lives_and_dies_with_the_renderer_that_runs(run):
    get = ("get", "graphics.smooth_edges")
    chosen = ("set", "graphics.smooth_edges=on")
    assert run("start", *get, build="shipped") == [f"0/0 {RENDERER}"]
    assert run(*chosen, "set", "graphics.renderer=high", "start", *get, build="shipped") == ["1/1 -"]
    assert run(*chosen, "start", *get, "set", "graphics.renderer=high", *get, "start", *get, "set", "graphics.renderer=original", "start", *get) == [
        f"0/1 {RENDERER}", f"0/1 {RENDERER}", "1/1 -", f"0/1 {RENDERER}"]
    assert run("set", "graphics.renderer=high", "start", *get) == ["0/0 -"]                 # live, and off until chosen


def test_needs_and_reasons(run):
    get = ("get", "controls.mouse_sensitivity")
    assert run("set", "controls.mouse_sensitivity=9", *get, "set", "controls.scheme=2.0", *get, "close", *get) == [
        f"5/9 {SCHEME}", f"5/9 {SCHEME}", "9/9 -"]
    upscaler = ("get", "graphics.upscaler")
    assert run("set", "graphics.upscaler=fsr2.3", *upscaler, "get", "graphics.upscaler_quality",
               "set", "graphics.upscaler=fsr1", *upscaler, "get", "graphics.upscaler_quality", "check", *upscaler) == [
        f"0/2 {RENDERER}", "0/0 Needs an upscaler", "1/1 -", "0/0 Needs FSR 2.3 or 3.1", "0/1 Not supported by this graphics device"]


def test_sixty_and_the_temporal_versions_shut_each_other_out(run):
    """The one in force greys the other with its reason, whichever was first; nothing stored changes; FSR 1 goes with both."""
    up, rate = "graphics.upscaler", "graphics.frame_rate"
    both = ("get", up, "get", rate)
    ready = ("set", "graphics.renderer=high", "probe", -1, "start")
    taken, at_30 = "FSR 2.3 and 3.1 work at 30 FPS", "Works at 30 FPS"
    for n, version in ((2, "fsr2.3"), (3, "fsr3.1")):
        assert run(*ready, "set", f"{up}={version}", *both, "why", rate, 1, "why", up, 5 - n, "set", f"{rate}=60", *both, "why", up, 5 - n)[1:] == [
            f"{n}/{n} -", "0/0 -", taken, "-", f"0/{n} {at_30}", "1/1 -", at_30]
        # 60 first: the version is refused to whoever asks, and comes by itself when 60 goes
        assert run(*ready, "set", f"{rate}=60", "set", f"{up}={version}", *both, "set", f"{rate}=30", *both, "why", rate, 1)[1:] == [
            f"0/{n} {at_30}", "1/1 -", f"{n}/{n} -", "0/0 -", taken]
        # both in a settings file: 60 is in force
        assert run("set", f"{rate}=60", "set", f"{up}={version}", *ready, *both)[1:] == [f"0/{n} {at_30}", "1/1 -"]
        # a 60 that cannot run (no Vulkan renderer) greys nothing with its own reason
        assert run("set", f"{rate}=60", "set", f"{up}={version}", "probe", -1, "start", *both)[1:] == [f"0/{n} {RENDERER}", f"0/1 {RENDERER}"]
    assert run(*ready, "set", f"{up}=fsr1", "set", f"{rate}=60", *both, "why", up, 1)[1:] == ["1/1 -", "1/1 -", "-"]
    assert run(*ready, "why", rate, 1, "why", up, 2)[1:] == ["-", "-"]


def test_random_orders_never_have_both_and_never_change_what_was_chosen(run):
    import random
    dice = random.Random(20261228)
    names_of = {"graphics.upscaler": ("off", "fsr1", "fsr2.3", "fsr3.1"), "graphics.frame_rate": ("30", "60")}
    both_stored = 0
    for _ in range(60):
        steps, stored, want = [], {"graphics.upscaler": 0, "graphics.frame_rate": 0}, []
        for _ in range(12):
            key = dice.choice(list(names_of))
            stored[key] = dice.randrange(len(names_of[key]))
            steps += ["set", f"{key}={names_of[key][stored[key]]}", "get", "graphics.upscaler", "get", "graphics.frame_rate"]
            want.append(dict(stored))
        got = run("set", "graphics.renderer=high", "probe", -1, "start", *steps)[1:]
        for n, now in enumerate(want):
            up, rate = (tuple(map(int, line.split(" ")[0].split("/"))) for line in got[2 * n:2 * n + 2])
            assert (up[1], rate[1]) == (now["graphics.upscaler"], now["graphics.frame_rate"]), steps
            clash = up[1] >= 2 and rate[1] == 1
            both_stored += clash
            assert (up[0], rate[0]) == ((0, 1) if clash else (up[1], rate[1])), steps
    assert both_stored > 50


def test_what_will_be_in_force_is_known_before_the_device_is_asked(run):
    """In a window the device is asked with the first picture: until then the row reads Off, but the size to draw at is the version's."""
    up, high = "graphics.upscaler", ("set", "graphics.renderer=high")
    for n, version in ((2, "fsr2.3"), (3, "fsr3.1")):
        ready = (*high, "set", f"{up}={version}", "await", 1, "start")
        assert run(*ready, "awaited", "get", up)[0] == f"awaited {n}"
        assert run(*ready, "get", up)[0].startswith(f"0/{n} ")                      # nothing is in force yet
        assert run(*ready, "probe", -1, "awaited", "get", up)[1:] == ["awaited 0", f"{n}/{n} -"]      # the answer ends it, yes
        assert run(*ready, "probe", n - 2, "awaited", "get", up)[1:] == ["awaited 0", f"0/{n} Not supported by this graphics card"]      # or no
        # nobody waits: no kit, the original renderer, 60 FPS in force, no window
        assert run(*high, "set", f"{up}={version}", "await", 0, "start", "awaited") == ["awaited 0"]
        assert run("set", f"{up}={version}", "await", 1, "start", "awaited") == ["awaited 0"]
        assert run(*ready, "set", "graphics.frame_rate=60", "awaited", "set", "graphics.frame_rate=30", "awaited") == ["awaited 0", f"awaited {n}"]
        assert run(*high, "set", f"{up}={version}", "start", "awaited") == ["awaited 0"]
    for version in ("off", "fsr1"):
        assert run(*high, "set", f"{up}={version}", "await", 1, "start", "awaited") == ["awaited 0"]


def test_a_version_that_stopped_is_greyed_until_it_is_tried_again(run):
    get = ("get", "graphics.upscaler")
    ready = ("set", "graphics.renderer=high", "set", "graphics.upscaler=fsr3.1", "probe", -1, "start")
    stopped = "0/3 Stopped on this graphics card"
    assert run(*ready, *get, "failed", 1, *get, "why", "graphics.upscaler", 2, "failed", -1, *get, "failed", 0, *get)[1:] == [
        "3/3 -", stopped, "-", "3/3 -", "3/3 -"]
    assert run(*ready, "failed", 1, "probe", -1, *get)[2:] == ["3/3 -"]                 # a new device answers anew
    assert run("watch", "graphics.upscaler", *ready, "failed", 1, "failed", -1)[1:] == ["changed 0 3", "changed 3 0", "changed 0 3"]


def test_what_each_quality_draws(run):
    """The library's ratios (its documentation: 1, 1.5, 1.7, 2 and 3), a whole scale, the next one up, never below 2."""
    import math
    for scale in range(1, 9):
        want = [max(2, math.ceil(scale * 10 / tenths)) for tenths in (10, 15, 17, 20, 30)]
        assert run("drawn", scale) == [" ".join(map(str, want))]


@pytest.mark.parametrize("build", ["shipped", "all", "before"])
def test_launcher_preview(run, build):
    for kit in (0, 1):
        for renderer in (0, 1):
            supported = "-" if build != "before" else "Needs depth and motion data"
            why = (supported if kit else NOT_BUILT) if renderer else RENDERER
            assert run("preview", kit, renderer, build=build) == ["-", "-", why, why]
            sixty = "Works at 30 FPS" if why == "-" else why
            assert run("preview60", kit, renderer, build=build) == ["-", "-", sixty, sixty]
            assert run("norenderer", "preview", kit, renderer, build=build) == ["-", "-", NOT_BUILT, NOT_BUILT]


def test_preview_does_not_enable_unprobed_game(run):
    for index, version in enumerate(("fsr2.3", "fsr3.1"), 2):
        assert run("preview", 1, 1, "set", "graphics.renderer=high", "set", "graphics.upscaler=" + version,
                   "start", "get", "graphics.upscaler") == ["-"] * 4 + [f"0/{index} {NOT_BUILT}"]


def test_temporal_versions(run, tmp_path):
    key = "graphics.upscaler"
    both = "FSR 2.3.7 / FSR 3.1.8"
    for i, version in enumerate(("fsr2.3", "fsr3.1")):
        chosen = f"{key}={version}"
        path = tmp_path / "settings.ini"
        path.write_text(f"[options]\n{chosen}\n")
        for source in (("import", path), ("set", chosen)):
            steps = (*source, "probe", -1, "start", "get", key, "running", "graphics.renderer", 1, "get", key)
            assert run(*steps, build="before") == [both, f"0/{i+2} {RENDERER}", f"0/{i+2} Needs depth and motion data"]
            live = f"{i+2}/{i+2} -"
            off = f"0/{i+2} Not supported by this graphics card"
            names = ["FSR 2.3 / FSR 3.1.8", "FSR 2.3.7 / FSR 3.1"]
            assert run(*steps, "probe", 1-i, "get", key, "probe", i, "get", key, "probe", -1, "get", key,
                       "probe", 2, "get", key) == [both, f"0/{i+2} {RENDERER}", live, names[1-i], live, names[i], off,
                                                  both, live, "FSR 2.3 / FSR 3.1", off]
        for level, size in (("native", "Draws 1280x960"), ("quality", "Draws 960x720"), ("balanced", "Draws 960x720"),
                            ("performance", "Draws 640x480"), ("ultra", "Draws 640x480")):
            assert run("set", "graphics.renderer=high", "probe", -1, "start", "set", chosen,
                       "set", f"{key}_quality={level}", "help", key+"_quality") == [both, size + " for 1440x1080. Works at once."]


def test_a_player_has_fix_flicker_on_with_either_renderer_until_chosen(run, tmp_path):
    """On for a player whatever draws (the user, 2026-12-25), before the start and after it and across a change of renderer; Off chosen stays Off, in
    the run and from the file; and the same steps without "player" are a developer run's, which follows the renderer (the test below)."""
    get, high, original = ("get", FLICKER), ("set", "graphics.renderer=high"), ("set", "graphics.renderer=original")
    way = (*get, "start", *get, *high, *get, "start", *get, *original, *get, "start", *get)
    assert run("player", *way) == ["1/1 -"] * 6
    assert run(*way) == ["0/0 -", "0/0 -", "0/0 -", "1/1 -", "1/1 -", "0/0 -"]
    assert run("player", "watch", FLICKER, "start", *high, "start", *original, "start") == ["changed 0 1"]       # the feature is told once, at the start, that it is on; no renderer changes it
    for value, want in (("off", "0/0 -"), ("on", "1/1 -")):
        assert run("player", "set", f"{FLICKER}={value}", "start", *get, *high, "start", *get, *original, "start", *get) == [want] * 3
    for renderer in ("original", "high"):
        assert listed(run("player", "set", f"graphics.renderer={renderer}", "start", "list"))[FLICKER][1] == "on"
        path = tmp_path / f"{renderer}.ini"
        path.write_text(f"[options]\ngraphics.renderer={renderer}\n")
        assert run("player", "import", path, "start", *get) == ["1/1 -"]
        run("player", "import", path, "start", "save", path, "game.play_timer=off")       # another choice writes no word of it
        assert FLICKER not in path.read_text() and run("player", "import", path, "start", *get) == ["1/1 -"]
        run("player", "import", path, "start", "save", path, f"{FLICKER}=off")
        assert f"{FLICKER}=off\n" in path.read_text() and run("player", "import", path, "start", *get) == ["0/0 -"]
        run("player", "import", path, "start", "save", path, "game.play_timer=on")        # and a saved Off stays through later saves
        assert f"{FLICKER}=off\n" in path.read_text() and run("player", "import", path, "start", *get) == ["0/0 -"]
        run("player", "import", path, "start", "save", path, f"{FLICKER}=on")
        assert f"{FLICKER}=on\n" in path.read_text() and run("player", "import", path, "start", *get) == ["1/1 -"]


def test_fix_flicker_follows_the_renderer_until_chosen(run):
    """A developer run: off by default with the original renderer and on with the other, from the restart on; what was chosen holds with both.
    `list` prints the player's default, which is on with both."""
    get, high, original = ("get", "graphics.fix_flicker"), ("set", "graphics.renderer=high"), ("set", "graphics.renderer=original")
    assert run("start", *get, *high, *get, "start", *get, *original, *get, "start", *get) == ["0/0 -", "0/0 -", "1/1 -", "1/1 -", "0/0 -"]
    for value, want in (("off", "0/0 -"), ("on", "1/1 -")):
        choose = ("set", f"graphics.fix_flicker={value}")
        assert run(*choose, "start", *get, *high, "start", *get, *original, "start", *get) == [want] * 3
    assert run("set", "graphics.fix_flicker=on", "start", *get, build="shipped") == ["1/1 -"]      # with the only renderer of this build
    for renderer in ("original", "high"):
        assert listed(run("set", f"graphics.renderer={renderer}", "start", "list"))["graphics.fix_flicker"][1] == "on"


@pytest.mark.parametrize("renderer", ["original", "high"])
def test_fix_flicker_player_default_and_saved_choice(run, tmp_path, renderer):
    get = ("get", "graphics.fix_flicker")
    select = ("set", f"graphics.renderer={renderer}")
    assert run("player", *select, "start", *get) == ["1/1 -"]
    assert listed(run(*select, "start", "list"))["graphics.fix_flicker"][1] == "on"
    path = tmp_path / "config.ini"
    for saved, want in (("", "1/1 -"), ("off", "0/0 -"), ("on", "1/1 -")):
        choice = f"graphics.fix_flicker={saved}\n" if saved else ""
        path.write_text(f"[options]\ngraphics.renderer={renderer}\n{choice}")
        run("player", "import", path, "start", "save", path, "game.fast_loading=off")
        assert re.findall(r"^graphics\.fix_flicker\s*=\s*(\S+)", path.read_text(), re.M) == ([saved] if saved else [])
        assert run("player", "import", path, "start", *get, "running", "graphics.renderer", 0, *get,
                   "running", "graphics.renderer", 1, *get) == [want] * 3


def test_fix_flicker_in_the_config_file(run, tmp_path):
    """Developer run without a key: the renderer decides, also after another option was saved. A key: it holds."""
    path, get = tmp_path / "config.ini", ("get", "graphics.fix_flicker")
    path.write_text("[options]\ngraphics.renderer=high\n")
    run("save", path, "game.fast_loading=on")
    assert "fix_flicker" not in path.read_text() and run("import", path, "start", *get) == ["1/1 -"]
    run("save", path, "graphics.renderer=original")
    assert "fix_flicker" not in path.read_text() and run("import", path, "start", *get) == ["0/0 -"]
    for value, want in (("on", "1/1 -"), ("off", "0/0 -")):
        run("save", path, f"graphics.fix_flicker={value}")
        assert f"graphics.fix_flicker={value}\n" in path.read_text() and run("import", path, "start", *get) == [want]
    run("save", path, "graphics.renderer=high")
    assert run("import", path, "start", *get) == ["0/0 -"]
    for value, renderer, other, want in (("off", "original", "high", "0/0 -"), ("on", "high", "original", "1/1 -")):
        path.write_text(f"[options]\ngraphics.renderer={renderer}\n")     # the first choice is what the option was already
        run("import", path, "start", "save", path, f"graphics.fix_flicker={value}")
        assert f"graphics.fix_flicker={value}\n" in path.read_text()
        run("save", path, f"graphics.renderer={other}")
        assert run("import", path, "start", *get) == [want]


def test_a_renderer_that_runs_otherwise_than_stored(run):
    """In a developer run what runs decides, before the start and after it; the stored value stays the player's, and so does what follows the renderer."""
    get = ("get", "graphics.renderer", "get", "graphics.resolution", "get", "graphics.fix_flicker")
    off, on = [f"0/3 {RENDERER}", "0/0 -"], ["3/3 -", "1/1 -"]
    four, high = ("set", "graphics.resolution=4x"), ("set", "graphics.renderer=high")
    assert run(*four, *high, "running", "graphics.renderer", 0, "start", *get, build="shipped") == ["0/1 -", *off]
    assert run(*four, "running", "graphics.renderer", 1, "start", *get, build="shipped") == ["1/0 -", *on]
    assert run("watch", "graphics.fix_flicker", *four, *high, "start", "running", "graphics.renderer", 0, *get, build="shipped") == [
        "changed 0 1", "changed 1 0", "0/1 -", *off]


def test_a_check_of_the_off_value_greys_the_whole_row(run):
    assert run("nocheck", "graphics.renderer", "set", "graphics.renderer=high", "start", "row", "graphics.renderer", build="shipped") == ["no such thing"]
    assert run("start", "row", "graphics.renderer", "check", "row", "graphics.upscaler", build="shipped") == ["-", "-"]


def test_the_line_of_help(run):
    """Why the value is greyed, else the feature's own text, else the value's, else the row's."""
    renderer = ("help", "graphics.renderer")
    own = ("ownhelp", "graphics.renderer")
    assert run(*renderer, *own, *renderer, "nocheck", "graphics.renderer", *renderer, build="shipped") == [
        "High resolution draws finer 3D. Works at the next start.", "as things stand", "no such thing"]
    assert run("set", "graphics.upscaler=fsr1", "help", "graphics.upscaler", "help", "graphics.resolution", build="shipped") == [
        "Clean edges when the picture is enlarged. Works at once.", RENDERER]


def test_changes_are_told_once_in_force(run):
    """In a developer run the renderer waits for a restart, and the row that follows it hears of the change with it."""
    assert run("watch", "graphics.renderer", "watch", "graphics.fix_flicker", "start", "set", "graphics.renderer=high",
               "close", "pass", 1, 0, "start", "start") == ["changed 0 1", "changed 0 1"]
    assert run("watch", "game.play_timer", "start", "set", "game.play_timer=on", "set", "game.play_timer=on") == ["changed 0 1"]


@pytest.mark.parametrize("key,value,now", [("graphics.upscaler", "fsr1", 1), ("game.play_timer", "on", 1),       # in force at once
                                           ("game.run_and_shoot", "on", 1), ("game.fast_loading", "on", 1),       # on close, at the next load
                                           ("graphics.renderer", "high", 1), ("controls.mouse_sensitivity", "9", 9)])
def test_start_tells_a_value_stored_at_any_time_before_it_once(run, tmp_path, key, value, now):
    """By the command line or the config file, before or after the feature installs its handler, or with the handler installed twice."""
    path = tmp_path / "config.ini"
    needs, before = (["controls.scheme=2.0"], 5) if key == "controls.mouse_sensitivity" else ([], 0)
    settings = [*needs, f"{key}={value}"]
    path.write_text("\n".join(["[options]", *settings, ""]))
    watch = ("watch", key)
    for store in ([step for setting in settings for step in ("set", setting)], ["import", path]):
        for steps in ((*store, *watch), (*watch, *store), (*store, *watch, *watch), (*watch, *store, *watch), (*store, *store, *watch)):
            assert run(*steps) == [], steps                                                     # nothing before the start
            assert run(*steps, "start", "start", "close", "pass", 1, 0) == [f"changed {before} {now}"], steps


@pytest.mark.parametrize("key", ["graphics.upscaler", "game.play_timer", "game.run_and_shoot", "game.fast_loading"])
def test_a_value_set_and_set_back_before_the_start_is_not_told(run, key):
    on, off = ("set", f"{key}={names(key)[1]}"), ("set", f"{key}={names(key)[0]}")
    for steps in ((*on, *off, "watch", key), ("watch", key, *on, *off), (*on, "watch", key, *off)):
        assert run(*steps, "start", "close", "pass", 1, 0) == [], steps


def test_a_handler_installed_after_the_start_is_told_at_once(run):
    watch = ("watch", "game.play_timer")
    assert run("set", "game.play_timer=on", "start", *watch, *watch, "set", "game.play_timer=off") == ["changed 0 1", "changed 1 0"]
    assert run("start", *watch, "set", "game.play_timer=on") == ["changed 0 1"]


@pytest.mark.parametrize("state,step,loads", [
    (3, 0, False), (3, 2, False), (3, 7, False), (4, 0, False), (6, 3, False),
    (0, 0, True), (1, 1, True), (2, 0, True), (3, 3, True), (3, 6, True)])
def test_fast_loading_waits_for_the_next_load(run, state, step, loads):
    on, off = "fast=1", "fast=0"
    got = run("fast", "start", "set", "game.fast_loading=on", "close", "timing", "pass", state, step, "timing", build="shipped")
    assert got == ([off, "pc_game: fast loading: on", on] if loads else [off, off])


def test_fast_loading_at_start_and_back(run):
    assert run("fast", "set", "game.fast_loading=on", "start", "timing", "pass", 1, 0, "set", "game.fast_loading=off", "pass", 3, 2, "timing",
               "pass", 3, 3, "timing", build="shipped") == [
        "pc_game: fast loading: on", "fast=1", "fast=1", "pc_game: fast loading: off", "fast=0"]


def test_every_value_by_command(run):
    for key in ROWS:
        for value in names(key) if key != "controls.bindings" else []:
            i = int(value) if ".." in ROWS[key][0] else names(key).index(value)
            got = run("set", f"{key}={value}", "get", key)
            assert re.match(rf"\d+/{i} ", got[0]), (key, value, got)


@pytest.mark.parametrize("text,why", [
    ("game.fast_loading", "needs KEY=VALUE"), ("game.nothing=on", "no option of that name"), ("=on", "no option of that name"),
    ("x" * 300 + "=on", "no option of that name"), ("game.fast_loading=1", "not a value"), ("game.fast_loading=", "not a value"),
    ("controls.mouse_sensitivity=0", "not a value"), ("controls.mouse_sensitivity=11", "not a value"),
    ("controls.mouse_sensitivity=5x", "not a value"), ("controls.bindings=on", "not a value")])
def test_bad_commands(run, text, why):
    got = run("set", text)
    assert len(got) == 1 and got[0].startswith("error: --option") and why in got[0]


def test_set_refuses_other_values(run):
    assert run("force", "game.fast_loading", 2, "force", "game.fast_loading", -1, "force", "controls.mouse_sensitivity", 0,
               "force", "controls.bindings", 0, "force", "game.fast_loading", 1) == ["set=-1"] * 4 + ["set=0"]


def config(run, path, err=False):
    lines, warnings = run("load", path, err=True)
    got = dict(line.split("=", 1) for line in lines)
    return (got, warnings) if err else got


def test_an_old_config_loads_unchanged(run, tmp_path):
    path = tmp_path / "config.ini"
    text = "# mine\n[game]\nscale=3\n\n[launcher]\nskip=1\n"
    path.write_text(text)
    got, warnings = config(run, path, err=True)
    assert not warnings
    assert {k: v for k, v in got.items() if v != "0"} == {"controls.mouse_sensitivity": "5", "controls.stick_sensitivity": "5",
                                                          "controls.crosshair": "1", "controls.crosshair_size": "4", "controls.crosshair_opacity": "9",
                                                          "controls.button_pictures": "-1", **dict.fromkeys(PLAYER_ON, "-1")}
    run("save", path, "controls.invert_stick=off")
    assert path.read_text() == text


def test_config_round_trip_of_every_row(run, tmp_path):
    for key in IN_CONFIG:
        path = tmp_path / f"{key}.ini"
        path.write_text("[game]\nscale=3\n")
        value = next(v for v in reversed(names(key)) if v != ROWS[key][2])
        run("save", path, f"{key}={value}")
        assert path.read_text() == f"[game]\nscale=3\n# Options\n[options]\n{key}={value}\n"
        got, warnings = config(run, path, err=True)
        assert not warnings and run("set", f"{key}={value}", "get", key)[0].split(" ")[0].endswith("/" + got[key])


def test_bad_config_lines_warn_and_take_the_default(run, tmp_path):
    path = tmp_path / "config.ini"
    path.write_text("[options]\ngame.fast_loading=yes\ngraphics.fix_flicker=2\ncontrols.mouse_sensitivity=99\ngame.nothing=on\n"
                    "graphics.display=fullscreen\ncontrols.bindings=on\n game.mash_text = on \n")
    got, warnings = config(run, path, err=True)
    assert (got["game.fast_loading"], got["graphics.fix_flicker"], got["controls.mouse_sensitivity"], got["game.mash_text"]) == ("-1", "-1", "5", "1")
    assert [re.search(r":(\d+): invalid (\S+);", w).groups() for w in warnings] == [
        ("2", "game.fast_loading"), ("3", "graphics.fix_flicker"), ("4", "controls.mouse_sensitivity"), ("5", "game.nothing"),
        ("6", "graphics.display"), ("7", "controls.bindings")]


def test_what_a_player_reads(run):
    texts = [line.split("\t") for build in ("shipped", "all") for line in run("texts", build=build)]
    shown = [t for _, _, t in texts] + ["Controls", "Graphics", "Game", *ROWS] + [n for key in ROWS for n in names(key)]
    for text in shown:
        assert not re.search(r"sony|playstation|microsoft|xbox|nintendo|switch|mml2|2\.0 options", text, re.I), text
    label = {key: t for kind, key, t in texts if kind == "label"}
    for kind, key, text in texts:       # a line of the page is 288 pixels, about 41 characters of the game's font; help has two lines
        assert len(text) + (len(label[key]) + 1 if kind == "value" else 0) <= (82 if kind == "help" else 41), text


@pytest.fixture
def game(tmp_path):
    if not PROGRAM.is_file():
        pytest.skip("build pc_game first")

    def run_game(*args, home=tmp_path):
        env = {**os.environ, "HOME": str(home / "home"), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"),
               "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}
        return subprocess.run([str(PROGRAM), *map(str, args)], cwd=home, env=env, capture_output=True, text=True, timeout=300)

    return run_game


def test_command_line_of_the_game(game, run):
    p = game("--list-options")
    built = p.stdout.splitlines()
    vulkan = not any(line.startswith("graphics.renderer\t") and line.endswith(NOT_BUILT) for line in built)
    want = [line[:-1] + NOT_BUILT if line.startswith("graphics.renderer\t") and not vulkan else line for line in run("list", build="shipped")]
    assert p.returncode == 0 and built == want
    for args, why in ((["--option", "game.nothing=on"], "no option of that name"), (["--option", "game.fast_loading=x"], "not a value"),
                      (["--option"], "incomplete argument"),
                      (["--cd-timing", "off", "--option", "game.fast_loading=on"], "give only one --cd-timing")):
        p = game(*args)
        assert p.returncode == 2 and why in p.stderr
    p = game("--option", "graphics.upscaler_quality=quality", "--option", "game.play_timer=off", "--chd", "missing.chd")
    assert p.returncode == 2 and [line for line in p.stderr.splitlines() if "no effect" in line] == [
        f"pc_game: --option graphics.upscaler_quality has no effect: Needs an upscaler"]
    if not vulkan:      # a build without the renderer says so, and goes on
        p = game("--option", "graphics.renderer=high", "--chd", "missing.chd")
        assert p.returncode == 2 and f"pc_game: --option graphics.renderer has no effect: {NOT_BUILT}" in p.stderr.splitlines()


def test_a_new_game_uses_the_same_loading_option_from_config_and_cli(game, tmp_path):
    """The load changes timing only after the title. Check both ways to enable it."""
    if not CHD.is_file():
        pytest.skip("the user's read-only CHD needed")

    def states(name, *args, player=False, config=None):     # each run has its own home, so they can run side by side
        home = tmp_path / name
        home.mkdir()
        if config is not None:
            path = home / "config/mml-pc/config-2.0.ini"
            path.parent.mkdir(parents=True)
            path.write_text("[options]\n" + config)
        p = game(*(["--play", "--headless"] if player else []), "--chd", CHD, "--card1-scratch", "--trace-state", "--frames", 3000,
                 "--press", "cd:9+400", "START", "--press", "cd:9+700", "START", *args, home=home)
        assert p.returncode == 0, p.stderr
        return [line for line in p.stdout.splitlines() if re.match(r"pc_game: (state|main state|stage visit) ", line)], p.stdout

    others = "".join(f"{key}={ROWS[key][2]}\n" for key in PLAYER_ON if key != "game.fast_loading")     # the way a developer run plays
    on, off = ("--option", "game.fast_loading=on"), ("--option", "game.fast_loading=off")
    with ThreadPoolExecutor(4) as pool:
        runs = {name: pool.submit(states, name, *args, **more) for name, args, more in (
            ("switch_off", ("--cd-timing", "off"), {}), ("switch_cpu", ("--cd-timing", "cpu"), {}),
            ("alias", ("--fast-loading",), {}), ("option_on", on, {}), ("no_option", (), {}), ("option_off", off, {}),
            ("config_on", (), {"player": True, "config": others + "game.fast_loading=on\n"}),
            ("config_off", (), {"player": True, "config": others + "game.fast_loading=off\n"}),
            ("player_default", (), {"player": True, "config": others}),
            ("config_on_option_off", off, {"player": True, "config": others + "game.fast_loading=on\n"}),
            ("player_switch_cpu", ("--cd-timing", "cpu"), {"player": True, "config": others}),
            ("config_on_switch_cpu", ("--cd-timing", "cpu"), {"player": True, "config": others + "game.fast_loading=on\n"}))}
        got = {name: run.result() for name, run in runs.items()}
    fast, default = got["option_on"][0], got["switch_cpu"][0]
    assert any(line.startswith("pc_game: main state 3 ") for line in default) and got["switch_off"][0] != default
    for name in ("alias", "config_on", "option_on", "player_default"):
        assert got[name][0] == fast and got[name][1].count("fast loading: on") == 1, name
    for name in ("no_option", "option_off", "config_off", "config_on_option_off", "player_switch_cpu", "config_on_switch_cpu"):
        assert got[name][0] == default and "fast loading" not in got[name][1], name


def test_scheme_and_run_shoot_close_independently(run):
    scheme, shoot = "controls.scheme", "game.run_and_shoot"
    both = ("get", scheme, "get", shoot)
    assert run("start", "set", shoot + "=on", *both, "close", *both,
               "set", scheme + "=2.0", *both, "close", *both,
               "set", scheme + "=1.0", "close", *both, build="shipped") == [
        "0/0 -", "0/1 -", "0/0 -", "1/1 -", "0/1 -", "1/1 -",
        "1/1 -", "1/1 -", "0/0 -", "1/1 -"]


@pytest.mark.parametrize("key,value,default", [("color", "purple", "0"), ("size", "0", "4"), ("size", "11", "4"),
                                               ("opacity", "5", "9"), ("opacity", "105", "9"), ("opacity", "55", "9")])
def test_invalid_crosshair_setting(run, tmp_path, key, value, default):
    path = tmp_path / "config.ini"
    name = "controls.crosshair_" + key
    path.write_text(f"[options]\n{name}={value}\n")
    got, warnings = config(run, path, err=True)
    assert got[name] == default
    assert len(warnings) == 1 and f":2: invalid {name};" in warnings[0]
