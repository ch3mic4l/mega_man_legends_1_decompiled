"""The rows Renderer, Resolution, Smooth edges and Steady models of the Graphics page (docs/design-2.0/scale-play.md, "The option"): the real option table and the
features over a made-up graphics device (tests/pc_gfx_rows.c). No Vulkan, no disc. The running game: tests/test_gfx_rows_live.py."""
import os
import random
import re
import signal
import subprocess

import pytest

from test_option_table import ROOT, names

R, S, E, M = "graphics.renderer", "graphics.resolution", "graphics.smooth_edges", "graphics.steady_models"
NEEDS, NOT_BUILT = "Needs the High resolution renderer", "Not included in this build"
NO_DEVICE = "This system has no supported graphics device"


def own_help(key):
    """The row's own line of help, read from the table's source (the program under test is not asked): what a row says when it has nothing to report."""
    table = (ROOT / "src/pc/features/options/option_table.c").read_text()
    found = re.findall(r'\{\.key = "%s",[^\n]*?\.label = "[^"]*",\s*\.help = "([^"]*)"' % re.escape(key), table)
    assert len(found) == 1 and found[0].strip(), (key, found)
    return found[0]


RESTART, PLAIN = own_help(R), own_help(S)
CRASHED = "It stopped the game at its last start. Choose it again to retry."
STOPPED = "The graphics device stopped. Original is used until a restart."
ABOVE, LIMIT = "Needs a resolution above the original", "Only up to 4 times the original resolution"
SMALL, NO_ROOM = "This window can only show the original size.", "Not enough graphics memory for this at the present resolution."
LARGER, STILL = own_help(E), own_help(M)
HIGH = ("set", f"{R}=high")
SCALES = {"original": 1, "2x": 2, "3x": 3, "4x": 4, "6x": 6, "8x": 8}


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    out = tmp_path_factory.mktemp("gfxrows") / "rows"
    p = subprocess.run(["gcc", "-std=gnu17", "-O1", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-funsigned-char", "-Iinclude",
                        "-Isrc/pc/runtime", "-Isrc/pc/gpu", "tests/pc_gfx_rows.c", "src/pc/features/renderer_opt.c", "src/pc/features/render_scale.c",
                        "src/pc/features/smooth_edges.c", "src/pc/features/steady_models.c",
                        "src/pc/features/fsr1/fsr1.c", "src/pc/features/fix_flicker/fix_flicker.c", "src/pc/features/options/option_table.c", "-lm",
                        "-o", str(out)], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return out


@pytest.fixture
def run(program):
    def go(*steps, args=(), code=0, **device):
        p = subprocess.run([program, *args, "--", *map(str, steps)], env={**os.environ, **device}, capture_output=True, text=True, timeout=30)
        assert p.returncode == code, (p.returncode, p.stdout, p.stderr)
        run.errors = p.stderr
        return p.stdout.splitlines()
    run = go
    return go


def test_nothing_chosen_asks_no_driver(run, tmp_path):
    settings = tmp_path / "s.ini"
    got = run("start", settings, "pass", 100, "scale", "get", R, "get", S, "wrap")
    assert got == ["scale 1 1", f"{R} 0/0 - | {RESTART}", f"{S} 0/0 {NEEDS} | {NEEDS}", "wrap 1"]
    assert run.errors == "" and not list(tmp_path.iterdir())


def test_the_choice_waits_for_the_next_start(run, tmp_path):
    got = run("start", tmp_path / "s.ini", *HIGH, "set", f"{S}=4x", "pass", 9, "scale", "get", R, "get", S)
    assert got == ["scale 1 1", f"{R} 0/1 - | {RESTART}", f"{S} 0/3 {NEEDS} | {NEEDS}"]
    got = run(*HIGH, "set", f"{S}=4x", "start", tmp_path / "s.ini", "pass", 9, "scale", "get", R, "get", S, "wrap")
    assert got == ["driver asked", "scale 4 4", f"{R} 1/1 - | {RESTART}", f"{S} 3/3 - | {PLAIN}", "wrap 0"]
    # back to Original while High resolution runs: what runs now stays, and with it all that needs it
    got = run(*HIGH, "start", tmp_path / "s.ini", "set", f"{R}=original", "set", f"{S}=2x", "pass", 9, "scale", "get", R, "get", S, "wrap")
    assert got == ["driver asked", "scale 2 2", f"{R} 1/0 - | {RESTART}", f"{S} 1/1 - | {PLAIN}", "wrap 0"]


@pytest.mark.parametrize("value", SCALES)
def test_every_resolution_shows_at_the_next_frame(run, value):
    other = "original" if value != "original" else "8x"
    got = run(*HIGH, "set", f"{S}={other}", "start", "-", "pass", 1, "scale", "set", f"{S}={value}", "scale", "pass", 1, "scale")
    assert got == ["driver asked", f"scale {SCALES[other]} {SCALES[other]}", f"scale {SCALES[other]} {SCALES[value]}", f"scale {SCALES[value]} {SCALES[value]}"]
    assert list(SCALES) + ["display"] == names(S)


def fitting(w, h):
    """The definition: the smallest whole scale, 1 to 8, at least as large as the picture in the window."""
    return next((s for s in range(1, 8) if 320 * s >= w and 240 * s >= h), 8)


def test_display_follows_the_window(run):
    rng = random.Random(20261223)
    sizes = [(1, 1), (320, 240), (321, 240), (320, 241), (640, 480), (641, 481), (1440, 1080), (1920, 1080), (2560, 1920), (2561, 1920), (9000, 9000)]
    sizes += [(rng.randint(1, 4000), rng.randint(1, 3000)) for _ in range(150)]
    steps = [step for w, h in sizes for step in ("window", w, h, "scale", "get", S)]
    got = run(*HIGH, "set", f"{S}=display", "start", "-", *steps)[1:]
    for (w, h), scale, line in zip(sizes, got[::2], got[1::2], strict=True):
        assert scale == f"scale {fitting(w, h)} {fitting(w, h)}" and line.endswith(f"| Follows the window. Now {fitting(w, h)}x."), (w, h, scale, line)
    # minimised: as it was; a fixed scale does not follow; chosen later, it knows the window
    assert run(*HIGH, "set", f"{S}=display", "start", "-", "window", 1280, 960, "window", 0, 0, "scale")[1:] == ["scale 4 4"]
    assert run(*HIGH, "set", f"{S}=2x", "start", "-", "window", 1280, 960, "window", 640, 480, "window", 1280, 960, "scale", "set", f"{S}=display", "pass", 1,
               "scale")[1:] == ["scale 2 2", "scale 4 4"]


def test_too_little_memory_says_so(run):
    more = f"{S} 5/5 - | Not enough graphics memory for 8x. Now 3x."
    assert run(*HIGH, "set", f"{S}=8x", "start", "-", "pass", 3, "scale", "get", S, "set", f"{S}=2x", "pass", 1, "get", S, ROOM="3")[1:] == [
        "scale 3 8", more, f"{S} 1/1 - | {PLAIN}"]
    assert run.errors.count("does not fit") == 1
    got = run(*HIGH, "set", f"{S}=display", "start", "-", "window", 2560, 1920, "asks", *["window", 2560, 1920] * 5, "asks", "get", S, ROOM="3")
    assert got[1:] == ["asks 2", "asks 2", more.replace("5/5", "6/6")] and run.errors.count("does not fit") == 1     # asked once, not at every frame


def test_the_scale_that_fits_chosen_after_one_that_did_not(run):
    """It is in force already, so nothing changes but what was asked for: the row stops talking of memory, and Smooth edges goes by the new choice."""
    short = (*HIGH, "set", f"{S}=8x", "set", f"{E}=on", "start", "-", "pass", 2, "get", S, "get", E, "shrink", "set", f"{S}=4x", "pass", 2, "scale", "get", S, "get", E, "shrink")
    assert run(*short, ROOM="4")[1:] == [f"{S} 5/5 - | Not enough graphics memory for 8x. Now 4x.", f"{E} 0/1 - | {LIMIT}", "shrink 1",
                                         "scale 4 4", f"{S} 3/3 - | {PLAIN}", f"{E} 1/1 - | {NO_ROOM}", "shrink 1"]


def test_smooth_edges_goes_with_the_scale_and_the_renderer(run):
    show = ("pass", 1, "scale", "shrink")
    assert run(*HIGH, "set", f"{S}=2x", "start", "-", *show, "set", f"{E}=on", *show, "set", f"{S}=6x", *show, "set", f"{S}=4x", *show,
               "set", f"{E}=off", *show)[1:] == ["scale 2 2", "shrink 1", "scale 2 2", "shrink 2", "scale 6 6", "shrink 1", "scale 4 4", "shrink 2", "scale 4 4", "shrink 1"]
    # over the limit and back with it on, then off: the table told no one of the first two, and the third must still arrive
    assert run(*HIGH, "set", f"{S}=4x", "set", f"{E}=on", "start", "-", *show, "set", f"{S}=6x", *show, "set", f"{S}=4x", *show, "set", f"{E}=off", *show, "asks",
               "pass", 9, "asks")[1:] == ["scale 4 4", "shrink 2", "scale 6 6", "shrink 1", "scale 4 4", "shrink 2", "scale 4 4", "shrink 1", "asks 4", "asks 4"]
    # Display across the limit and back; the device lost; the original renderer
    assert run(*HIGH, "set", f"{S}=display", "set", f"{E}=on", "start", "-", "window", 640, 480, "shrink", "window", 1920, 1440, "scale", "shrink", "window", 960, 720,
               "scale", "shrink", "lose", "pass", 1, "shrink", "get", E)[1:] == [
        "shrink 2", "scale 6 6", "shrink 1", "scale 3 3", "shrink 2", "shrink 1", f"{E} 0/1 {NEEDS} | {NEEDS}"]
    assert run("set", f"{E}=on", "start", "-", *show, "get", E) == ["scale 1 1", "shrink 1", f"{E} 0/1 {NEEDS} | {NEEDS}"] and run.errors == ""
    # switched on when the scale already lacks memory: what Resolution says stays true
    assert run(*HIGH, "set", f"{S}=4x", "start", "-", "pass", 1, "set", f"{E}=on", "pass", 1, "get", S, "shrink", ROOM="3")[1:] == [
        f"{S} 3/3 - | Not enough graphics memory for 4x. Now 3x.", "shrink 1"] and run.errors.count("does not fit") == 1


def test_the_smooth_edges_switch_says_when_it_does_nothing(run):
    """The developers' switch with the renderer the settings choose: a line when that is the original one, none when it works."""
    assert run("start", "-", "pass", 1, "shrink", args=["--smooth-edges"]) == ["shrink 1"] and run.errors == f"pc_game: no Smooth edges: {NEEDS}\n"
    assert run(*HIGH, "start", "-", "pass", 1, "shrink", args=["--smooth-edges"]) == ["driver asked", "shrink 2"] and "no Smooth edges" not in run.errors


def test_a_window_without_the_devices_picture_says_so(run):
    assert run(*HIGH, "set", f"{S}=4x", "start", "-", "shown", 0, "get", S, "shown", 4, "get", S)[1:] == [
        f"{S} 3/3 - | This window can only show the original size.", f"{S} 3/3 - | {PLAIN}"]
    # the rows of the larger picture say it too, also where only Smooth edges makes it larger; not where the window loses nothing by it
    rows = ("pass", 1, "get", S, "get", E, "get", M)
    assert run(*HIGH, "set", f"{E}=on", "set", f"{M}=on", "start", "-", "shown", 0, *rows, "shown", 1, *rows, "set", f"{E}=off", "set", f"{M}=off", "pass", 1, "shown", 0,
               *rows)[1:] == [f"{S} 0/0 - | {PLAIN}", f"{E} 1/1 - | {SMALL}", f"{M} 1/1 - | {SMALL}", f"{S} 0/0 - | {PLAIN}", f"{E} 1/1 - | {LARGER}", f"{M} 1/1 - | {STILL}",
                              f"{S} 0/0 - | {PLAIN}", f"{E} 0/0 - | {LARGER}", f"{M} 0/0 - | {STILL}"]


def test_smooth_edges_without_the_memory_says_so(run):
    show = ("pass", 1, "shrink", "get", E)
    assert run(*HIGH, "set", f"{S}=2x", "set", f"{E}=on", "start", "-", *show, "set", f"{S}=original", *show, "set", f"{S}=2x", "set", f"{E}=off", *show, ROOM="3")[1:] == [
        "shrink 1", f"{E} 1/1 - | {NO_ROOM}", "shrink 2", f"{E} 1/1 - | {LARGER}", "shrink 1", f"{E} 0/0 - | {LARGER}"]
    # switched off, it says so at once and not a frame later
    assert run(*HIGH, "set", f"{S}=2x", "set", f"{E}=on", "start", "-", *show, "set", f"{E}=off", "get", E, ROOM="3")[2:] == [f"{E} 1/1 - | {NO_ROOM}", f"{E} 0/0 - | {LARGER}"]


def test_steady_models_beside_the_other_rows(run):
    """At work exactly where the renderer draws larger than the original: by Resolution, or by Smooth edges alone. The choice is kept where it cannot work."""
    show = ("pass", 1, "steady", "get", M)
    on, off = ["steady 1 1/1", f"{M} 1/1 - | {STILL}"], ["steady 0 0/1", f"{M} 0/1 - | {ABOVE}"]
    assert run(*HIGH, "set", f"{M}=on", "start", "-", *show, "set", f"{S}=2x", *show, "set", f"{S}=original", *show, "set", f"{E}=on", *show, "set", f"{E}=off", *show,
               "set", f"{S}=8x", *show, "set", f"{M}=off", *show, "set", f"{M}=on", "lose", *show)[1:] == [
        *off, *on, *off, *on, *off, *on, "steady 0 0/0", f"{M} 0/0 - | {STILL}", "steady 0 0/1", f"{M} 0/1 {NEEDS} | {NEEDS}"]
    assert run("set", f"{M}=on", "set", f"{S}=8x", "start", "-", *show) == ["steady 0 0/1", f"{M} 0/1 {NEEDS} | {NEEDS}"]
    # no memory for more than the original size, whatever is asked
    assert run(*HIGH, "set", f"{M}=on", "set", f"{S}=8x", "set", f"{E}=on", "start", "-", *show, ROOM="1")[1:] == off


def test_the_command_line_wins_and_the_row_stays_the_players(run):
    show = ("pass", 1, "scale", "get", R, "get", S)
    fixed = "This run was started with a fixed scale: 2x."
    got = run("set", f"{S}=8x", "start", "-", *show, "set", f"{S}=4x", *show, args=["--renderer", "vulkan", "--scale", "2"])
    assert got == ["left --scale", "left 2", "driver asked", "scale 2 2", f"{R} 1/0 - | {RESTART}", f"{S} 5/5 - | {fixed}",
                   "scale 2 2", f"{R} 1/0 - | {RESTART}", f"{S} 3/3 - | {fixed}"]
    got = run(*HIGH, "set", f"{S}=display", "start", "-", "window", 2560, 1920, "scale", args=["--renderer", "vulkan", "--scale", "2"])
    assert got[-1] == "scale 2 2"
    got = run(*HIGH, "set", f"{S}=8x", "start", "-", *show, "wrap", args=["--renderer", "original"])
    assert got == ["scale 1 1", f"{R} 0/1 - | {RESTART}", f"{S} 0/5 {NEEDS} | {NEEDS}", "wrap 1"]
    assert run(*HIGH, "headless") == ["headless 1"] and run("headless") == ["headless 0"]
    assert run(*HIGH, "headless", args=["--renderer", "original"]) == ["headless 0"]


def test_no_device_is_the_original_game_and_says_why(run, tmp_path):
    settings = tmp_path / "s.ini"
    got = run(*HIGH, "set", f"{S}=4x", "set", "graphics.upscaler=fsr1", "start", settings, "pass", 100, "scale", "get", R, "get", S,
              "get", "graphics.upscaler", "wrap", DEVICE="none")
    assert got == ["driver asked", "scale 1 1", f"{R} 0/1 - | {NO_DEVICE}", f"{S} 0/3 {NEEDS} | {NEEDS}", "graphics.upscaler 1/1 - | "
                   "Clean edges when the picture is enlarged. Works at once.", "wrap 1"]
    assert run.errors.count("\n") == 1 and "Vulkan cannot start: no device; using the original renderer" in run.errors
    assert not list(tmp_path.iterdir())
    # the player can still go back: only the value that did not work is greyed
    assert run(*HIGH, "start", settings, "set", f"{R}=original", "get", R, DEVICE="none")[1:] == [f"{R} 0/0 - | {RESTART}"]


def test_a_build_without_the_renderer(run, tmp_path):
    got = run(*HIGH, "start", tmp_path / "s.ini", "pass", 2, "get", R, "get", S, NO_VULKAN="1")
    assert got == ["driver asked", f"{R} 0/1 {NOT_BUILT} | {NOT_BUILT}", f"{S} 0/0 {NEEDS} | {NEEDS}"] and not list(tmp_path.iterdir())


def test_a_device_that_stops_in_play(run):
    got = run(*HIGH, "set", f"{S}=4x", "start", "-", "pass", 5, "wrap", "lose", "pass", 1, "scale", "wrap", "get", R, "get", S, "set", f"{S}=8x", "pass", 9, "scale")
    assert got == ["driver asked", "wrap 0", "scale 1 1", "wrap 1", f"{R} 0/1 - | {STOPPED}", f"{S} 0/3 {NEEDS} | {NEEDS}", "scale 1 1"]


def test_fsr_1_goes_with_either_renderer(run):
    """Both presenters have it, so the row stays as chosen when High resolution starts, when it cannot, and when it is lost in play."""
    fsr = ("set", "graphics.upscaler=fsr1", "start", "-", "get", "graphics.upscaler")
    live = "graphics.upscaler 1/1 - | Clean edges when the picture is enlarged. Works at once."
    assert run(*fsr) == [live] and run(*HIGH, *fsr, DEVICE="none")[1:] == [live]
    assert run(*HIGH, *fsr, "lose", "pass", 1, "get", "graphics.upscaler")[1:] == [live, live]
    for later in ("fsr2.3", "fsr3.1"):
        assert run("set", f"graphics.upscaler={later}", "start", "-", "get", "graphics.upscaler")[0].endswith(f"- | {NEEDS}")
        assert run(*HIGH, "set", f"graphics.upscaler={later}", "start", "-", "get", "graphics.upscaler")[1].endswith(f"- | {NOT_BUILT}")


@pytest.mark.parametrize("device,code", [("crash", -signal.SIGKILL), ("fatal", -signal.SIGABRT)])
def test_a_start_that_took_the_game_down_is_not_repeated(run, tmp_path, device, code):
    settings = tmp_path / "s.ini"
    start = (*HIGH, "start", settings)
    assert run(*start, code=code, DEVICE=device) == ["driver asked"]
    for _ in range(3):                                          # every start after it: the game, on the original renderer
        assert run(*start, "pass", 100, "get", R, DEVICE=device) == [f"{R} 0/1 - | {CRASHED}"]
        assert "did not finish; using the original renderer" in run.errors
    # chosen again: it is tried again, and goes well this time
    assert run(*start, "chosen", "get", R) == [f"{R} 0/1 - | {RESTART}"]
    assert run(*start, "pass", 100, "get", R) == ["driver asked", f"{R} 1/1 - | {RESTART}"] and not list(tmp_path.iterdir())
    # or Original written into the file by hand: that settles it too
    run(*start, code=code, DEVICE=device)
    assert run("start", settings) == [] and not list(tmp_path.iterdir())


def test_when_a_start_counts_as_good(run, tmp_path):
    settings, start = tmp_path / "s.ini", (*HIGH, "start", tmp_path / "s.ini")
    run(*start, "pass", 59, "crash", code=-signal.SIGKILL)      # the first picture may be what the driver dies of
    assert len(list(tmp_path.iterdir())) == 1 and run(*start) == []
    for steps, code in (((*start, "chosen"), 0), ((*start, "pass", 60, "crash"), -signal.SIGKILL), ((*start, "pass", 5), 0)):
        run(*steps, code=code)                                  # a crash later on, and a game closed at once: no fault of the start
        assert not list(tmp_path.iterdir()), steps
    # a command line's choice and a run without settings leave no file
    run("start", settings, args=["--renderer", "vulkan"], code=-signal.SIGKILL, DEVICE="crash")
    run(*HIGH, "start", "-", code=-signal.SIGKILL, DEVICE="crash")
    assert not list(tmp_path.iterdir())
    # a folder that is not there: the start goes on without the guard
    assert run(*HIGH, "start", tmp_path / "gone/s.ini", "get", R) == ["driver asked", f"{R} 1/1 - | {RESTART}"]


def test_random_orders_keep_the_rows_with_the_renderer(run):
    """Whatever the order of choices, windows and failures: the rows that need the renderer live exactly while it runs, and the scale is the row's."""
    lost = 0
    for seed in range(60):
        rng, steps, want = random.Random(seed), [], []
        chosen, row, area, runs = rng.choice(["original", "high"]), rng.choice([*SCALES, "display"]), (640, 480), None
        smooth, steady = rng.random() < .5, rng.random() < .5
        steps += ["set", f"{R}={chosen}", "set", f"{S}={row}", "set", f"{E}={'on' if smooth else 'off'}", "set", f"{M}={'on' if steady else 'off'}", "start", "-"]
        runs = chosen == "high"
        for _ in range(40):
            kind = rng.choice(["renderer", "row", "row", "window", "window", "lose"] if rng.random() < .1 else ["renderer", "row", "window", "smooth", "steady"])
            if kind == "renderer":
                steps += ["set", f"{R}={rng.choice(['original', 'high'])}"]
            elif kind == "row":
                row = rng.choice([*SCALES, "display"])
                steps += ["set", f"{S}={row}"]
            elif kind == "smooth":
                smooth = not smooth
                steps += ["set", f"{E}={'on' if smooth else 'off'}"]
            elif kind == "steady":
                steady = not steady
                steps += ["set", f"{M}={'on' if steady else 'off'}"]
            elif kind == "window":
                area = (rng.randint(1, 3200), rng.randint(1, 2400))
                steps += ["window", *area]
            else:
                lost += runs
                runs = False
                steps += ["lose"]
            steps += ["window", *area, "pass", 1, "scale", "shrink", "get", S, "steady", "get", M]
            scale = SCALES.get(row) or fitting(*area)
            larger = 2 if runs and smooth and scale <= 4 else 1
            works = runs and scale * larger > 1
            want.append((scale if runs else 1, larger, NEEDS if not runs else "-", f"steady {int(steady and works)} {int(steady and works)}/{int(steady)}",
                         NEEDS if not runs else ABOVE if steady and not works else STILL))
        got = [line for line in run(*steps) if line != "driver asked"]
        seen = [(int(a.split()[1]), int(b.split()[1]), re.match(r"\S+ \S+ (.*?) \|", c)[1], d, e.split("| ")[1])
                for a, b, c, d, e in zip(*(got[i::5] for i in range(5)), strict=True)]
        assert seen == want, seed
    assert lost >= 5, "too few runs lose a device that was running"


def test_no_chain_of_starts_locks_the_player_out(run, tmp_path):
    """Starts one after the other on one settings file, the driver good, missing or deadly as it comes, the row chosen again now and then: a start that
    ends in the driver is always followed by one that reaches the game, until High resolution is chosen again; and the rows go with what runs."""
    deaths = tries = 0
    for seed in range(12):
        rng, settings = random.Random(1000 + seed), tmp_path / f"{seed}.ini"
        high, blocked = True, False
        for n in range(20):
            device = rng.choice(["good", "good", "none", "crash", "fatal"])
            tried = high and not blocked
            dies = tried and device in ("crash", "fatal")
            steps = ["set", f"{R}={'high' if high else 'original'}", "set", f"{S}=2x", "start", settings]
            if dies:
                run(*steps, "pass", 1, DEVICE=device, code=-signal.SIGKILL if device == "crash" else -signal.SIGABRT)
                blocked, deaths = True, deaths + 1
                continue
            again = rng.random() < .4       # the player goes to the page in this run and changes the row, there and perhaps back
            got = run(*steps, "pass", rng.choice([1, 59, 60, 200]), "scale", "get", R, "get", S, *(["chosen"] if again else []), DEVICE=device)
            tries += tried
            runs = tried and device == "good"
            assert ("driver asked" in got) == tried, (seed, n, device, got)
            assert got[-3] == f"scale {2 if runs else 1} {2 if runs else 1}" and got[-2].startswith(f"{R} {int(runs)}/{int(high)} - |"), (seed, n, device, got)
            assert got[-1] == (f"{S} 1/1 - | {PLAIN}" if runs else f"{S} 0/1 {NEEDS} | {NEEDS}"), (seed, n, device, got)
            if not high or again:
                blocked = False
            if again:
                high = rng.random() < .7
    assert deaths >= 10 and tries >= 30, (deaths, tries)


def test_what_the_rows_say_fits_and_names_no_one():
    source = "".join((ROOT / f"src/pc/features/{name}.c").read_text() for name in ("renderer_opt", "render_scale"))
    texts = [CRASHED, STOPPED, NO_DEVICE, SMALL, NO_ROOM,
             "This run was started with a fixed scale: %dx.", "Not enough graphics memory for %dx. Now %dx.", "Follows the window. Now %dx."]
    for text in texts:
        assert f'"{text}"' in source and len(text) <= 82 and not re.search(r"vulkan|sony|playstation|microsoft|xbox|nintendo|mml2", text, re.I), text
