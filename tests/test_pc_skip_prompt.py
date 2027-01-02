"""The Skip Cutscene prompt on screen (src/pc/features/skip/skip_prompt.c; docs/pc-skip.md, "The prompt on screen").

The layer test runs it on the real overlay lists with everything else made up (tests/pc_skip_prompt.c); each planted fault is a change of one
line of the source that this program must refuse. The game tests reach a ruin scene with a scripted pad, in a window without a
screen (tools/pc/skip_prompt_shots.py, skip_prompt_probe.c); they need `make pc` and the disc. The prompt's checks for a whole run are
`faults`, and the probe can break the prompt to show that they see it.
"""
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import sys

import pytest

from shared_build import once
from tools.pc import skip_prompt_shots as shots

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/pc/features/skip/skip_prompt.c"
START, CROSS = "30-34:8", "4000"
LIFE = {"HOLD": f"{START},60-150:{CROSS},200-420:{CROSS}", "AFTER": 90, "END": 40000}     # to 90 vertical blanks after the scene
ROUTES = {"dark": ("boss-kattelox", "00/02"), "box": ("card-earned-woods-license", "06/1a"), "bright": ("seg_lake_takeoff", "07/24")}
YELLOW = (255, 208, 64)


def layer(tmp_path, text):
    source, out = tmp_path / "skip_prompt.c", tmp_path / "layer"
    source.write_text(text.replace('#include "../', '#include "features/').replace('#include "skip', '#include "features/skip/skip'))
    p = subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-Iinclude", "-Isrc/pc",
                        "-Isrc/pc/runtime", "-Isrc/pc/gpu", "tests/pc_skip_prompt.c", str(source), "src/pc/features/glyph_art.c", "src/pc/features/overlay/overlay.c",
                        "src/pc/features/overlay/overlay_layers.c", "src/pc/features/overlay/overlay_font.c", "-lm", "-o", str(out)],
                       cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert p.returncode == 0, p.stderr
    return subprocess.run([out], capture_output=True, text=True, timeout=60)


def test_layer(tmp_path):
    p = layer(tmp_path, SOURCE.read_text())
    assert (p.returncode, p.stdout) == (0, "pc-skip-prompt: PASS\n"), p.stderr


@pytest.mark.parametrize("line, fault", [
    ("state.show == PC_SKIP_HIDDEN || ", ""),                                       # stays up when the scene is over
    ("D_800C4C48[0] == 0 || ", ""),                                                  # and for the passes the skip needs to see that
    ("pc_options_screen_up() || ", ""),                                             # over the Options screen
    (" || pc_options_screen_overlay() != NULL", ""),
    ("0.0f, state->progress, filled", "0.0f, state->progress * 0.99f, filled"),     # a ring that is not the progress
    ("state->show == PC_SKIP_SKIPPING ? \"Skipping\" : ", ""),                      # still asks to hold while it skips
    ("if (state->show == PC_SKIP_SHOWN) {", "{"),
    ("LINE, LINE, ++s.version}", "LINE, LINE, s.version}"),                         # the old button picture is kept
    ("PC_GLYPH_SIDE, ++s.version}", "PC_GLYPH_SIDE, s.version}"),
    ("s.button.w != PC_GLYPH_SIDE || memcmp(glyph, &s.glyph, sizeof(s.glyph)) != 0", "s.button.w != PC_GLYPH_SIDE"),  # another button, the same picture
    ("s.button.w != LINE || ", ""),                                                  # the sharp picture stays when the option goes off
    ("if (pc_glyph_layout() != GLYPH_OFF) {", "if (1) {"),                          # off does not give the game's cell
    ("if (pc_glyph_layout() != GLYPH_OFF) {", "if (0) {"),                          # the coarse cell, as before
    ("(!state.unseen && !is_free(s.top, now))", "0"),                               # does not get out of a box's way
    ("(!state.unseen && !is_free", "(state.show == PC_SKIP_SHOWN && !is_free"),     # not while the scene's own skip shows the picture
    ("(!state.unseen && !is_free", "(!is_free"),                                    # jumps about for boxes nobody sees
    ("if (is_free(HIGHEST, now)) return HIGHEST;", ""),
    ("for (int top = LOWEST - 1; top > HIGHEST; top--)", "for (int top = 0; top > HIGHEST; top--)"),
    ("now - s.box[i].seen < LINGER", "now == s.box[i].seen"),                       # forgets a box that is still on the picture
    ("+ slot->hcells * LINE + frame", "+ slot->hcells * LINE"),                     # forgets the box's frame
    ("(s16)slot->y - frame", "(s16)slot->y"),
    ("if (!s.up || ", "if ("),                                                      # a new prompt keeps the last one's place
], ids=lambda v: None)
def test_layer_refuses_a_planted_fault(tmp_path, line, fault):
    text = SOURCE.read_text()
    assert text.count(line) == 1
    p = layer(tmp_path, text.replace(line, fault))
    print(p.stderr.strip())
    assert p.returncode == 1 and "tests/pc_skip_prompt.c" not in p.stdout and "pc_skip_prompt.c:" in p.stderr


def ok_input(tmp_path, name="", line="", fault=""):
    install = ROOT / "build/pc/sdl3/install"
    if not (install / "lib/pkgconfig/sdl3.pc").exists():
        pytest.skip("make pc first")
    sources = {"glyph_input.c": "src/pc/features/input", "input.c": "src/pc/features/input", "pad_sdl.c": "src/pc/sdl"}
    objects = []
    for file, folder in sources.items():
        text = (ROOT / folder / file).read_text()
        if file == name:
            assert text.count(line) == 1
            text = text.replace(line, fault)
        (tmp_path / file).write_text(text)
        objects.append(tmp_path / f"{file}.o")
        subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-Wno-unused", "-DVERSION_PC", "-DNON_MATCHING",
                        "-ffunction-sections", "-iquote", folder, "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime", "-Isrc/pc/sdl",
                        f"-I{install}/include", "-c", str(tmp_path / file), "-o", str(objects[-1])], cwd=ROOT, check=True)
    libs = subprocess.check_output(["pkg-config", "--static", "--libs", "sdl3"], text=True,
                                   env={**os.environ, "PKG_CONFIG_PATH": str(install / "lib/pkgconfig")})
    subprocess.run(["gcc", "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime",
                    "-Isrc/pc/sdl", f"-I{install}/include", "-Wl,--gc-sections", "tests/pc_skip_ok.c", *map(str, objects),
                    "-o", str(tmp_path / "ok"), *shlex.split(libs)], cwd=ROOT, check=True)
    return subprocess.run([str(tmp_path / "ok")], capture_output=True, text=True, timeout=300)


def test_the_input_shown_is_the_one_that_skips(tmp_path):
    """Random bindings of OK and Cross on a key, a mouse button and a virtual gamepad: the shown input, held 3 seconds, holds OK all the time."""
    p = ok_input(tmp_path)
    print(p.stdout, p.stderr)
    assert p.returncode == 0
    counts = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", p.stdout)}
    assert min(counts[k] for k in ("keyboard", "mouse", "gamepad", "other", "wheel")) > 100, counts


@pytest.mark.parametrize("name, line, fault", [
    ("glyph_input.c", "here && !wheel &&", "here &&"),                              # names a wheel while there is a key
    ("glyph_input.c", "!wheel && (device == PC_DEVICE_MOUSE || !key)", "!wheel && !key"),   # a key for a mouse in the hand
    ("glyph_input.c", "if (key && (here || pad < 0))", "if (key)"),
    ("glyph_input.c", '{"B","Y","A","X","LB",', '{"A","Y","B","X","LB",'),          # two buttons' pictures swapped
    ("pad_sdl.c", "return pc_pad_sdl_source(gamepad, ok_bit[gamepad != 0]);", "return pc_pad_sdl_source(gamepad, PC_PAD_CROSS);"),
], ids=lambda v: None)
def test_a_wrong_input_is_refused(tmp_path, name, line, fault):
    p = ok_input(tmp_path, name, line, fault)
    print(p.stderr.strip())
    assert p.returncode == 1 and "pc_skip_ok.c:" in p.stderr


# --- the running game ---

# the runs of one scene share a game start, so their tests go to one pytest worker
SCENES = pytest.mark.xdist_group("skip_prompt_scenes")


def prepare(folder):
    """The program and the start cards: the routes' commands in `folder`."""
    shots.link()
    (folder / "commands").write_text(json.dumps(shots.skip.prepare([route for route, _ in ROUTES.values()], 3, 900, shots.PROGRAM)[3], default=str))


@pytest.fixture(scope="module")
def alone(tmp_path_factory):
    """A run with a game start of its own."""
    if not (ROOT / "build/pc/pc_game").is_file() or not (ROOT / "disks/us/MEGAMAN_LEGENDS.chd").is_file():
        pytest.skip("make pc and the disc first")
    commands = json.loads((once(tmp_path_factory, "skip-prompt", prepare) / "commands").read_text())
    folder = tmp_path_factory.mktemp("prompt")

    def play(name, place="dark", **told):
        out = folder / name
        out.mkdir()
        route, scene = ROUTES[place]
        text = shots.run(commands[route], out / "trace", **{"SCENE": scene, "SHOTS": out, "QUICK": 1, **told})
        return text, shots.rows(out / "trace"), out
    play.commands, play.folder = commands, folder
    return play


@pytest.fixture(scope="module")
def game(alone):
    """A run from the game start all runs of its scene share. A run that fails, or a game that ends, fails the tests that wanted it and no other scene's."""
    served = {}
    try:
        for place, (route, scene) in ROUTES.items():
            (alone.folder / f"served-{place}").mkdir()
            served[place] = shots.Served(alone.commands[route], alone.folder / f"served-{place}", SCENE=scene, QUICK=1)

        def play(name, place="dark", **told):
            out = alone.folder / name
            out.mkdir()
            return *served[place].play(out, **{"SHOTS": out, **told}), out
        play.served = served
        yield play
    finally:
        for one in served.values():
            one.close()


def in_scene(rows):
    return [r for r in rows if r["t"] is not None]


@SCENES
@pytest.mark.parametrize("scheme,start", [("2.0", "300-900:8"), ("1.0", "330-334:8,340-344:8,352-356:8")])
def test_opening_twins(alone, scheme, start):
    """Same pad, same RAM and picture every pass through the return to play."""
    rng = random.Random(scheme)
    other = [f"{t}-{t + rng.randrange(4, 20)}:{rng.choice(('10', '20', '40', '80', '4000', '1000'))}" for t in range(80, 440, 25)]
    runs = []
    for on in (False, True):
        text, rows, _ = alone(f"opening-{scheme}-{on}", on=on, SCENE="00/01", FROM="boot",
                              OPTION=f"controls.scheme={scheme}", HOLD=",".join([start, *other]), END=960, AFTER=180)
        assert bool(re.search(shots.ACTED, text)) == on
        assert any(r["scene"] == 1 for r in rows)
        assert all(not r["show"] and not r["drawn"] and not r["unseen"] for r in rows)
        assert rows[-1]["scene"] == -1 and rows[-1]["play"] == 3 and rows[-1]["t"] < 960
        runs.append(rows)
    for off, on in zip(*runs, strict=True):
        assert off == on, f"first difference at pass {off['pass']}"


@SCENES
def test_life_in_a_real_scene(game):
    """Shown, half, let go, full, skipping, and gone with the scene."""
    text, rows, _ = game("life", **LIFE)
    assert shots.faults(rows) == []
    scene = in_scene(rows)
    at = {r["t"]: r for r in scene}

    def near(t):
        return at[min(at, key=lambda k: abs(k - t))]
    assert all(r["drawn"] is None for r in rows if r["t"] is None or r["t"] < 30)
    assert near(50)["ring"] == 0 and near(50)["text"] == ["Skip_Cutscene"] and near(50)["pad"]
    for t in range(70, 150, 5):                                     # 180 vertical blanks fill it, counted from the press at 60
        r = near(t)
        assert abs(r["ring"] - (r["t"] - 60) / 180) <= 4 / 180, r
    assert abs(near(149)["ring"] - 0.5) <= 4 / 180
    assert all(r["ring"] == 0 and r["drawn"] for r in scene if 155 <= r["t"] < 198)
    first = next(r for r in scene if r["show"] == 2)
    assert 376 <= first["t"] <= 386 and first["ring"] == 1 and first["text"] == ["Skipping"] and not first["pad"]
    over = [r for r in scene if r["t"] > first["t"] and r["scene"] < 0]
    assert over and all(r["drawn"] is None for r in over)
    # the widest name of a key or mouse button leaves the prompt inside a 320 wide picture
    count, width = re.search(r"^WIDEST (\d+) (\S+) ", text, re.M).groups()
    empty = near(50)["drawn"][2]
    assert int(count) > 200 and empty - 12 + float(width) + 6 <= 312, (count, width, empty)


@SCENES
def test_it_goes_away_by_itself(game):
    _, rows, _ = game("idle", HOLD=START, END=420)
    assert shots.faults(rows) == []
    up = [r["t"] for r in in_scene(rows) if r["drawn"]]
    assert 30 <= up[0] <= 34 and 326 <= up[-1] <= 336, (up[0], up[-1])


@SCENES
@pytest.mark.parametrize("fault, says", [("late", "ring"), ("left", "drawn outside a scene")])
def test_a_planted_fault_is_seen_in_the_game(game, fault, says):
    _, rows, _ = game(f"fault-{fault}", FAULT=fault, **LIFE)
    found = shots.faults(rows)
    print(found[:2])
    assert found and says in found[0]


@SCENES
def test_a_text_box_and_the_prompt(game):
    """Start is pressed when the scene's first text box is up, found in a run without it."""
    _, rows, _ = game("boxes", "box", HOLD="", END=1200)
    boxes = [r for r in in_scene(rows) if r["boxes"]]
    assert boxes, "no text box in the scene"
    opens = boxes[0]["t"]
    t = opens + 20
    _, rows, _ = game("box-first", "box", HOLD=f"{t}-{t + 4}:8", END=t + 200)
    assert shots.faults(rows) == []
    both = [r for r in rows if r["drawn"] and r["boxes"]]
    print(both[0]["drawn"], both[0]["boxes"])
    assert len(both) > 50
    t = max(1, opens - 40)                                          # and the prompt first: it gets out of the box's way
    assert t + 6 < opens, opens
    _, rows, _ = game("prompt-first", "box", HOLD=f"{t}-{t + 4}:8", END=opens + 200)
    assert shots.faults(rows) == []
    tops = [(bool(r["boxes"]), r["drawn"][0]) for r in rows if r["drawn"]]
    print(opens, tops[0], tops[-1])
    assert tops[0] == (False, 200) and tops[-1][0] and tops[-1][1] < 200


def any_buttons(seed):
    """A script of random presses for one scene and what comes after it. OK's presses keep 14 vertical blanks apart, so that each pass sees them."""
    rng, out, t, ok = random.Random(seed), [], 20, 0
    while t < 2600:
        kind = rng.choice(("start", "start", "tap", "tap", "hold", "hold", "long", "other", "wait"))
        n = {"start": 4, "tap": rng.randint(6, 26), "hold": rng.randint(34, 172), "long": rng.randint(200, 260),
             "other": rng.randint(4, 60), "wait": rng.randint(60, 420)}[kind]
        if kind in ("tap", "hold", "long"):
            t = max(t, ok + 14)
            ok = t + n
        if kind != "wait":
            mask = {"start": "8", "other": rng.choice(("1000", "2000", "8000", "10", "20", "40", "80"))}.get(kind, CROSS)
            out.append(f"{t}-{t + n}:{mask}")
        t += rng.randint(3, n) if rng.random() < 0.3 else n + rng.randint(5, 60)    # some begin while this one is down
    return ",".join(out)


@SCENES
def test_any_buttons(game):
    """Random buttons in three scenes, first viewings and seen ones: no ring, skip or prompt but what they earned, and never over a letter."""
    told = {f"{place}-{seed}": (place, any_buttons(f"{place}{seed}"), seed % 2) for place in ROUTES for seed in range(4)}
    with ThreadPoolExecutor(6) as pool:
        runs = dict(zip(told, pool.map(lambda k: game(f"any-{k}", told[k][0], HOLD=told[k][1], END=2700, SEEN=told[k][2] or "")[1], told)))
    total = {}
    for name, rows in runs.items():
        bad, looked = shots.promises(rows, told[name][1])
        bad += shots.faults(rows)
        looked["own"] = sum(r["show"] == 2 and not r["unseen"] for r in rows)
        looked["letters"] = sum(r["drawn"] is not None and not r["unseen"] and bool(r["letters"]) for r in rows)
        looked["after"] = sum(r["t"] is not None and r["scene"] < 0 for r in rows)
        print(name, looked, bad[:3], told[name][1] if bad else "")
        total = {k: total.get(k, 0) + v for k, v in looked.items()}
        assert bad == [], name
    print(total)
    assert total["ring"] > 2000 and min(total[k] for k in ("skip", "end", "own", "letters", "after")) > 0, total


@SCENES
def test_a_prompt_over_a_text_is_seen_by_the_letters(game):
    _, rows, _ = game("boxes-again", "box", HOLD="", END=1200)
    inside = [r for r in in_scene(rows) if any(a < q and b > p for a, b in r["boxes"] for p, q in r["letters"])]
    low = [r["t"] for r in inside if any(q > 180 and p < 200 for p, q in r["letters"])]
    print(len(inside), low[:1])
    assert len(inside) > 50 and low, "the GPU's letters are not where the boxes are"
    _, rows, _ = game("over", "box", HOLD=f"{low[0]}-{low[0] + 4}:8", END=low[0] + 200, FAULT="over")
    assert any("over the letters" in f for f in shots.faults(rows))


@SCENES
def test_a_run_leaves_the_next_one_of_its_start_alone(game, alone):
    """The same run before and after a run that dies and one with other buttons, and with a start of its own: the same trace each time."""
    told = {"HOLD": f"{START},60-100:{CROSS}", "END": 120}
    said, first, _ = game("same-1", **told)
    assert re.findall(r"^PROMPT pictures (\d+)$", said, re.M) == [str(len(first))]     # the way to the scene counts, and it is said once
    with pytest.raises(RuntimeError, match="exit 134"):                         # no folder for its picture: the probe aborts
        game("dies", HOLD=START, SHOT_AT="40", END=120, SHOTS=alone.folder / "nowhere")
    other = game("other", HOLD="30-90:1000", SEEN=1, END=120)[1]
    assert first == game("same-2", **told)[1] == alone("same-3", **told)[1] != other and len(in_scene(first)) > 40


FAKE = """
import os, sys, time
print("SERVE ready", flush=True)
for line in sys.stdin:
    number, said, *words = line.rstrip("\\n").split("\\t")
    told = dict(w.split("=", 1) for w in words)
    if told["HOLD"] == "end": os._exit(0)
    open(said, "w").write("said " + told["HOLD"])
    if told["HOLD"] != "no-trace": open(told["TRACE"], "w").write("")
    if told["HOLD"] != "hang": print("DONE", number, 7 if told["HOLD"] == "bad" else 0, flush=True)
"""


def test_a_run_without_an_end_or_a_trace_is_an_error(tmp_path):
    (tmp_path / "way").write_text("")
    (tmp_path / "fake.py").write_text(FAKE)
    game = shots.Served([sys.executable, str(tmp_path / "fake.py"), "--frames", "1"], tmp_path, timeout=3, SCENE="00/01")

    def play(hold):
        (tmp_path / hold).mkdir(exist_ok=True)
        return game.play(tmp_path / hold, HOLD=hold)
    try:
        assert play("good") == ("said good", [])
        for hold, why in (("bad", "exit 7: said bad"), ("hang", "no end after 3 s"), ("end", "the game ended before the run"), ("late", "the game is over")):
            with pytest.raises(RuntimeError, match=why):
                play(hold)
    finally:
        game.close()
    game = shots.Served([sys.executable, str(tmp_path / "fake.py"), "--frames", "1"], tmp_path, timeout=3, SCENE="00/01")
    try:
        with pytest.raises(FileNotFoundError):
            play("no-trace")
        with pytest.raises(AssertionError):
            game.play(tmp_path, FROM="walk")                # only looked at when the game starts
        with pytest.raises(AssertionError):
            game.play(tmp_path, OPTION="game.fast_loading=on")
    finally:
        game.close()


@SCENES
def test_the_devices(game):
    told = {"pad": {"DEVICE": "pad"}, "key": {"DEVICE": "key"}, "mouse": {"DEVICE": "mouse"}, "none": {}}
    with ThreadPoolExecutor(4) as pool:
        runs = dict(zip(told, pool.map(lambda k: game(f"device-{k}", HOLD=START, END=60, **told[k]), told)))
    names = {k: next(r for r in rows if r["drawn"]) for k, (_, rows, _) in runs.items()}
    assert names["pad"]["pad"] and names["none"]["pad"] and names["pad"]["text"] == ["Skip_Cutscene"]
    assert (names["key"]["text"], names["key"]["pad"]) == (["Z", "Skip_Cutscene"], False)
    assert (names["mouse"]["text"], names["mouse"]["pad"]) == (["Left_click", "Skip_Cutscene"], False)     # the whole name, as the Key bindings page has it (pc_bind_names)


def picture(path):
    data = path.read_bytes()
    head = re.match(rb"P6\n(\d+) (\d+)\n255\n", data)
    return int(head[1]), int(head[2]), data[head.end():]


def shown(fit, w, h):
    """Where the game's picture lies in a window (PcUserFit 0: 4:3, 1: whole multiples, 2: stretched)."""
    if fit == 2:
        return 0, 0, w, h
    scale = min(w / 320, h / 240)
    scale = int(scale) if fit == 1 else scale
    return round((w - 320 * scale) / 2), round((h - 240 * scale) / 2), round(320 * scale), round(240 * scale)


FITS = ("4:3", "integer", "stretch")
WINDOWS = {f"{place}-{name}-{FITS[fit]}": (fit, place, {"OPTION": f"graphics.scaling={FITS[fit]}", **told})
           for place in ("dark", "bright") for fit in range(3) for name, told in
           {"1": {"SCALE": 1}, "3": {"SCALE": 3}, "wide": {"SCALE": 1, "SIZE": "1000x600"}, "full": {"FULL": 1}}.items()}


def windows(pool, play, place, suffix="", **more):
    names = [k for k in WINDOWS if WINDOWS[k][1] == place]
    return dict(zip(names, pool.map(lambda k: play(k.replace(":", "") + suffix, place, HOLD=f"{START},60-150:{CROSS}", END=155, SHOT_AT="70,148" if place == "dark" else "148",
                                                   **more, **WINDOWS[k][2]), names)))


@SCENES
def test_window_sizes_and_scaling(game, alone):
    """With and without the prompt over the same picture: only its own rectangle changes, that lies in the picture, and it can be read. The bright
    scene lies minutes into its route: its runs open their windows at the scene, from one game start. The dark one is in the first ruin, so
    each of its windows is opened both ways, and the two must give the same rows and the same pictures."""
    with ThreadPoolExecutor(6) as pool:
        runs = windows(pool, alone, "dark") | windows(pool, game, "bright")
        again = windows(pool, game, "dark", "-again")
    for name, (_, rows, out) in again.items():
        files = {f.name: f.read_bytes() for f in out.glob("*.ppm")}
        assert len(files) == 4 and files == {f.name: f.read_bytes() for f in runs[name][2].glob("*.ppm")}, name
        assert rows == runs[name][1], name
        sizes = [picture(next(runs[k][2].glob("*-prompt.ppm")))[:2] for k in (name, name.replace("dark", "bright"))]
        assert sizes[0] == sizes[1], (name, sizes)
    for name, (_, rows, out) in runs.items():
        fit, place, _ = WINDOWS[name]
        # 00/02 fades up before the ring reaches halfway. Check both pictures.
        files = sorted(out.glob("*-prompt.ppm"), key=lambda p: int(p.name.split("-")[0]))
        targets = [70, 148] if place == "dark" else [148]
        for target, path in zip(targets, files, strict=True):
            t = int(path.name.split("-")[0])
            assert target <= t < target + 10, (name, target, t)
            check_window_picture(name, rows, fit, place, path, t, target)


def check_window_picture(name, rows, fit, place, path, t, target):
    w, h, on = picture(path)
    assert (w, h) == {"1": (320, 240), "3": (960, 720), "wide": (1000, 600), "full": (1024, 768)}[name.split("-")[1]], (name, w, h)
    _, _, off = picture(path.parent / f"{t}-plain.ppm")
    x0, y0, pw, ph = shown(fit, w, h)
    top, bottom, left = next(r["drawn"] for r in rows if r["t"] == t)
    want = (x0 + pw - left * ph / 240, y0 + top * ph / 240, x0 + pw - 8 * ph / 240, y0 + bottom * ph / 240)
    changed = [(i // 3 % w, i // 3 // w) for i in range(0, len(on), 3) if on[i:i + 3] != off[i:i + 3]]
    xs, ys = [x for x, _ in changed], [y for _, y in changed]
    got = (min(xs), min(ys), max(xs) + 1, max(ys) + 1)
    print(name, (w, h), got)
    assert all(abs(a - b) <= 2 for a, b in zip(got, want)), (name, got, want)
    assert x0 <= got[0] and y0 <= got[1] and got[2] <= x0 + pw and got[3] <= y0 + ph, (name, got)

    def light(x, y, of=on):
        i = (y * w + x) * 3
        return sum(k * ((c / 255) ** 2.2) for k, c in zip((0.2126, 0.7152, 0.0722), of[i:i + 3]))
    behind = sorted(light(x, y, off) for x, y in changed)[len(changed) // 2]
    if place == "bright":
        assert behind > 0.4, (name, behind)
    elif target == 70:
        assert behind < 0.05, (name, behind)
    if target == 148:
        # half a ring: gold to the right of its middle, none to the left
        gold = [x for x, y in changed if tuple(on[(y * w + x) * 3:(y * w + x) * 3 + 3]) == YELLOW]
        middle = x0 + pw - (8 + 6 + 8) * ph / 240
        assert len(gold) >= 10 * (ph / 240) ** 2 and sum(x + 0.5 < middle - ph / 240 for x in gold) == 0, (name, len(gold))
    # the letters against what lies behind them, as WCAG counts it
    label = sorted(light(x, y) for y in range(int(want[1] + 5 * ph / 240), int(want[3] - 5 * ph / 240))
                   for x in range(int(want[0] + 8 * ph / 240), int(want[0] + 70 * ph / 240)))
    contrast = (label[int(len(label) * 0.97)] + 0.05) / (label[len(label) // 2] + 0.05)
    print(name, f"behind {behind:.3f} contrast {contrast:.1f}")
    assert contrast >= 4.5, (name, contrast)


@SCENES
def test_without_start_nothing_differs(game, alone):
    """The option on and Start never pressed in the scene: the same memory and the same pictures as with the option off. The run with the option off
    has a game start of its own, so this is also the shared start against another one."""
    with ThreadPoolExecutor(2) as pool:
        runs = [run.result()[1] for run in (pool.submit(alone, "untouched-0", on=False, HOLD="", END=1500), pool.submit(game, "untouched-1", HOLD="", END=1500))]
    assert len(runs[0]) > 1000 and not any(r["drawn"] for run in runs for r in run)
    assert [(r["ram"], r["picture"]) for r in runs[0]] == [(r["ram"], r["picture"]) for r in runs[1]]


@SCENES
def test_a_trace_that_cannot_be_written_fails_the_run(alone):
    with pytest.raises(RuntimeError, match="exit 1: (.|\n)*PROMPT the trace could not be written"):
        alone("full-disk", HOLD="", END=20, TRACE="/dev/full")


@SCENES
def test_a_trace_of_a_shared_start_that_cannot_be_written_fails(game, alone, tmp_path):
    """The trace of one run, which leaves the others alone; and that of the way to the scene, which every run needs."""
    for name in ("trace", "way"):
        (tmp_path / name).symlink_to("/dev/full")
    with pytest.raises(RuntimeError, match="exit 1: (.|\n)*PROMPT the trace could not be written"):
        game.served["dark"].play(tmp_path, HOLD="", END=20)
    assert in_scene(game("after-full-disk", HOLD="", END=20)[1])
    route, scene = "boss-kattelox", "00/01"
    start = shots.Served(alone.commands[route], tmp_path, SCENE=scene)
    try:
        with pytest.raises(RuntimeError, match="SERVE the trace could not be written"):
            start.play(tmp_path, HOLD="", END=20)
    finally:
        start.close()


def test_a_trace_line_that_does_not_parse_is_an_error(tmp_path):
    (tmp_path / "trace").write_text("12 0 0 nonsense\n")
    with pytest.raises((TypeError, KeyError)):
        shots.rows(tmp_path / "trace")


def test_a_trace_that_is_a_device_is_an_error(tmp_path):
    """/dev/null here: without the refusal it reads as an empty trace, while /dev/full would never end."""
    (tmp_path / "trace").symlink_to("/dev/null")
    with pytest.raises(RuntimeError, match="is a device, no trace"):
        shots.rows(tmp_path / "trace")


def row(**changes):
    return {**dict(t=1, scene=1, play=3, show=1, unseen=False, asks=False, progress=0.5,
                   ram="a", picture="b", drawn=(200.0, 220.0, 150.0), ring=0.5, pad=True, text=[],
                   boxes=[], letters=[]), "pass": 1, **changes}


@pytest.mark.parametrize("changes, says", [
    ({}, None),
    ({"ring": 0.4}, "ring 0.4 of 0.5"),
    ({"show": 0}, "drawn while the skip is hidden"),
    ({"drawn": None}, "not drawn"),
    ({"scene": -1}, "outside a scene"),
    ({"scene": -1, "drawn": None}, None),                           # the skip sees the end a pass later
    ({"boxes": [(150, 201)]}, "over a text box"),
    ({"boxes": [(150, 200)]}, None),                                # it ends on the row above
    ({"boxes": [(150, 201)], "show": 2, "unseen": True, "progress": 1.0, "ring": 1.0}, None),       # not on show while the scene runs unseen
    ({"boxes": [(150, 201)], "show": 2, "progress": 1.0, "ring": 1.0}, "over a text box"),          # but in its own skip
    ({"letters": [(190, 201)]}, "over the letters"),
    ({"letters": [(188, 200), (220, 232)]}, None),
])
def test_faults(changes, says):
    found = shots.faults([row(**changes)])
    assert (found == []) if says is None else says in found[0]


def walk(script, until, progress, shown=lambda t: 30 <= t):
    """A made-up trace, a picture every 2 vertical blanks."""
    return [row(t=t, show=int(shown(t)), drawn=(200.0, 220.0, 150.0) if shown(t) else None, ring=progress(t)) for t in range(20, until, 2)]


def test_promises():
    script = "30-34:8,60-150:4000"
    good = walk(script, 440, lambda t: (t - 60) / 180 if 60 <= t < 150 else 0, lambda t: 30 <= t < 450)
    assert shots.promises(good, script)[0] == []
    assert "the ring says" in shots.promises(walk(script, 440, lambda t: (t - 70) / 180 if 70 <= t < 150 else 0), script)[0][0]
    assert "the ring says" in shots.promises(walk(script, 440, lambda t: (t - 60) / 180 if 60 <= t < 170 else 0), script)[0][0]      # not emptied
    assert "without Start" in shots.promises(walk(script, 440, lambda t: 0), "60-150:4000")[0][0]
    late = walk(script, 470, lambda t: (t - 60) / 180 if 60 <= t < 150 else 0)
    assert "still up" in shots.promises(late, script)[0][0]
    early = walk(script, 470, lambda t: (t - 60) / 180 if 60 <= t < 150 else 0, lambda t: 30 <= t < 430)
    assert "gone too early" in shots.promises(early, script)[0][0]
    early[205]["asks"] = True                                       # a question may end it at any time
    assert shots.promises(early, script)[0] == []
    skip = good[:55] + [row(t=130, show=2, progress=1.0, ring=1.0)]
    assert "nobody held OK for" in shots.promises(skip, script)[0][0]


def test_a_box_of_two_pictures_ago_counts():
    boxes = {"boxes": [(150, 201)], "show": 0, "drawn": None}
    assert shots.faults([row(**boxes), row(show=0, drawn=None), row()])
    assert shots.faults([row(**boxes), row(show=0, drawn=None), row(show=0, drawn=None), row()]) == []


def test_a_picture_that_was_not_taken_is_told(tmp_path):
    for name in ("45-prompt.ppm", "104-prompt.ppm", "155-prompt.ppm", "150-plain.ppm"):
        (tmp_path / name).touch()
    assert shots.not_taken(tmp_path, [45, 100]) == []
    assert shots.not_taken(tmp_path, [45, 100, 150]) == ["no picture at 150"]


ON = "PROMPT the option is on\n"


def judged(tmp_path, off, on, frames=None, log_off="", log_on=ON, stale=False, options=(False, True), lost=0, told=True):
    """compare() on two made-up traces that both end with the game's own line and the probe's; `lost`: so many pictures fewer than it says."""
    sides = []
    for name, trace, log, option in zip(("off", "on"), (off, on), (log_off, log_on), options):
        path = tmp_path / name
        text = "".join(f"{i} 0 0 scene=1 play=3 show={r['show']} unseen=0 asks=0 progress={r['progress']} "
                       + (f"drawn={','.join(map(str, r['drawn']))} ring={r['ring']} text= " if r["drawn"] else "")
                       + f"ram={r['ram']} picture={r['picture']}\n" for i, r in enumerate(trace))
        if stale:
            path.write_text(text)
        began = shots.Started(path)
        if not stale:
            path.write_text(text)
        n = frames or max(len(off), len(on))
        sides.append(shots.side(path, began, f"{log}pc_game: frames {n} reached\n" + f"PROMPT pictures {len(trace) + lost}\n" * told, option, n))
    guard = shots.Guard("skip_prompt", "pictures")
    return *shots.compare(*sides, guard, "route"), guard


@pytest.fixture
def program(tmp_path, monkeypatch):
    (tmp_path / "probe").write_text("the program")
    monkeypatch.setattr(shots, "PROGRAM", tmp_path / "probe")


PLAIN = [row(show=0, drawn=None, ring=0.0, progress=0.0, ram=str(i)) for i in range(9)]
PROMPTED = PLAIN[:5] + [row(ram=f"z{i}") for i in range(4)]


def test_compare(tmp_path, program):
    verdict, _, guard = judged(tmp_path, PLAIN, PLAIN)
    assert verdict == "PASS" and guard.done(["route"]) == "skip_prompt: compared 9 pictures in 1 pairs"
    assert judged(tmp_path, PLAIN, PLAIN[:5] + [{**PLAIN[5], "picture": "x"}] + PLAIN[6:])[0] == "FINDING"
    verdict, _, guard = judged(tmp_path, PLAIN, PROMPTED)
    assert verdict == "PROMPT" and guard.done(["route"]) == "skip_prompt: compared 5 pictures in 1 pairs"     # up to the prompt
    assert judged(tmp_path, [row()] + PLAIN[1:], PLAIN)[0] == "FINDING"
    for n in range(9):                                              # a run that lost its end is no PROMPT, wherever it ended
        assert judged(tmp_path, PLAIN, PROMPTED[:n])[0] == judged(tmp_path, PLAIN[:n], PROMPTED)[0] == "FINDING", n


@pytest.mark.parametrize("n", range(9))
def test_two_runs_that_lost_the_same_end_are_no_pass(tmp_path, program, n):
    for on in (PLAIN, PROMPTED):
        verdict, why, _ = judged(tmp_path, PLAIN[:n], on[:n], frames=9)
        assert verdict == "FINDING" and "the off side" in why


def test_a_pair_that_shows_nothing_is_no_pass(tmp_path, program):
    assert "nobody" not in judged(tmp_path, PLAIN, PLAIN)[1]
    for says, changes in {"has to be in the log of the on side": dict(log_on=""), "and not of the off side": dict(log_off=ON),
                          "is the same run as the": dict(options=(True, True)), "older than the run": dict(stale=True),
                          "the off side has 9 pictures of 10": dict(lost=1), "the off side has 9 pictures of -1": dict(told=False),
                          "fell back": dict(log_on=ON + "pc_game: Vulkan stopped: lost; using the original renderer\n")}.items():
        verdict, why, guard = judged(tmp_path, PLAIN, PLAIN, **changes)
        assert verdict == "FINDING" and says in why
        with pytest.raises(shots.Refused):
            guard.done(["route"])
    frozen = [{**r, "ram": "0", "picture": "0"} for r in PLAIN]
    assert "one value throughout" in judged(tmp_path, frozen, frozen)[1]


@pytest.mark.parametrize("arm, body, says", [("on", "exit 3", "exit 3"), ("off", "exit 3", "exit 3"), ("on", "exec sleep 20", "timed out"), ("off", "kill -9 $$", "exit -9")])
def test_a_game_that_fails_in_one_arm_is_no_pass(tmp_path, monkeypatch, capsys, arm, body, says):
    """The other arm ends well; the failed one is named UNKNOWN and the tool ends with 1."""
    game = tmp_path / "probe"
    test = "*--skip-cutscene*) " if arm == "on" else "*--skip-cutscene*) exit 0;; *) "
    game.write_text(f'#!/bin/sh\ncase "$*" in {test}{body};; esac\n')
    game.chmod(0o755)
    (tmp_path / "build/pc").mkdir(parents=True)
    route = next(iter(dict(shots.skip.UNTOUCHED)))
    for name, value in {"ROOT": tmp_path, "PROGRAM": game, "link": lambda: None}.items():
        monkeypatch.setattr(shots, name, value)
    monkeypatch.setattr(shots.skip, "playable", lambda command: list(command))
    monkeypatch.setattr(shots.skip, "prepare", lambda *a: (None, None, None, {route: [str(game), "--frames", "9"]}))
    assert shots.main(["--untouched", route, "--timeout", "2"]) == 1
    out = capsys.readouterr().out
    assert f"skip_prompt: UNKNOWN {route}: " in out and says in out and "compared" not in out.replace("nothing was compared", "")


def test_a_variable_left_in_the_shell_ends_no_run(tmp_path, monkeypatch):
    """PROMPT_END in the caller's shell would end both runs early."""
    seen = {}
    monkeypatch.setenv("PROMPT_END", "5")
    monkeypatch.setattr(shots.skip, "playable", lambda command: list(command))
    monkeypatch.setattr(shots.subprocess, "run", lambda *a, env, **k: seen.update(env) or subprocess.CompletedProcess(a, 0, "out"))
    shots.run(["game", "--frames", "9"], tmp_path / "t", FROM="walk")
    assert {k: v for k, v in seen.items() if k.startswith("PROMPT_")} == {"PROMPT_TRACE": str(tmp_path / "t"), "PROMPT_FROM": "walk"}


def test_pictures_stay_out_of_the_repository(capsys):
    with pytest.raises(SystemExit):
        shots.main(["--out", str(ROOT / "build/pc/x")])
    assert "outside the repository" in capsys.readouterr().err
