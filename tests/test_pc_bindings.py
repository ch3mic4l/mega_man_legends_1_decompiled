"""The key bindings page's model (src/pc/features/options/bindings.c) through the real input layer: tests/pc_bindings.c has the definition."""
import os
import random
import shlex
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
INSTALL = ROOT / "build/pc/sdl3/install"
DEMO = ROOT / "build/pc/pc_launcher_demo"
SOURCES = """src/pc/sdl/video.c src/pc/sdl/pad_sdl.c src/pc/sdl/video_vk.c src/pc/gpu/vk/present.c src/pc/sdl/app_identity.c
    src/pc/sdl/overlay_sdl.c src/pc/features/overlay/overlay.c src/pc/features/overlay/overlay_font.c src/pc/sdl/fsr1_sdl.c
    src/pc/features/fsr1/fsr1.c src/pc/features/options/option_table.c src/pc/features/options/bindings.c src/pc/features/input/input.c
    src/pc/game/user_config.c src/pc/game/user_paths.c""".split()
pytestmark = pytest.mark.skipif(not (INSTALL / "lib/pkgconfig/sdl3.pc").is_file(), reason="build SDL3 first")


def build(work, later, change=None):
    """The program; `change` = (source, old, new) builds it with that text changed."""
    env = {**os.environ, "PKG_CONFIG_PATH": str(INSTALL / "lib/pkgconfig")}
    libs = shlex.split(subprocess.run(["pkg-config", "--static", "--libs", "sdl3"], env=env, capture_output=True, text=True, check=True).stdout)
    sources = [str(ROOT / s) for s in SOURCES]
    extra = []
    if change:
        source, old, new = change
        text = (ROOT / source).read_text()
        assert text.count(old) == 1, f"{source}: {old!r} is there {text.count(old)} times"
        changed = work / Path(source).name
        changed.write_text(text.replace(old, new))
        sources[SOURCES.index(source)] = str(changed)
        extra = [f"-I{(ROOT / source).parent}", "-Wno-error"]
    program = work / f"bindings{later}"
    p = subprocess.run(["gcc", "-std=gnu17", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        "-DVERSION_PC", "-DNON_MATCHING", f"-DPC_OPTION_LATER={later}", *extra, "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/sdl",
                        "-Isrc/pc/game", "-Isrc/pc/features/options", f"-I{INSTALL}/include", str(ROOT / "tests/pc_bindings.c"), *sources,
                        "-o", str(program), *libs], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr
    return program


@pytest.fixture(scope="module")
def programs(tmp_path_factory):
    """0: the options as built; 1: every feature in the build, so that control scheme 2.0 can be on."""
    work = tmp_path_factory.mktemp("bindings")
    return {later: build(work, later) for later in (0, 1)}


def run(program, home, *args, config=None):
    folder = home / "config/mml-pc"
    folder.mkdir(parents=True, exist_ok=True)
    if config is not None:
        (folder / "config-2.0.ini").write_text(config)
    env = {**os.environ, "HOME": str(home), "XDG_CONFIG_HOME": str(home / "config"), "XDG_DATA_HOME": str(home / "data"),
           "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software", "ASAN_OPTIONS": "detect_leaks=0"}
    return subprocess.run([str(program), *map(str, args)], cwd=home, env=env, capture_output=True, text=True, timeout=600)


def passed(p):
    assert p.returncode == 0, p.stdout[-4000:] + p.stderr[-4000:]
    return p.stdout


@pytest.mark.parametrize("later", [0, 1])
@pytest.mark.parametrize("seed", range(1, 7))
def test_any_sequence_does_what_the_page_shows(programs, tmp_path, seed, later):
    old = tmp_path / "config/mml-pc/config.ini"
    old.parent.mkdir(parents=True)
    old.write_text("[keyboard]\ncross=K\n")
    before = old.read_bytes(), old.stat().st_mtime_ns
    print(passed(run(programs[later], tmp_path, "random", seed, 300)))
    assert (old.read_bytes(), old.stat().st_mtime_ns) == before      # 1.0's settings
    assert sorted(f.name for f in old.parent.iterdir()) == ["config-2.0.ini", "config.ini"]


@pytest.mark.parametrize("later", [0, 1])
def test_chosen_cases(programs, tmp_path, later):
    p = run(programs[later], tmp_path, "cases", config="# mine\n[keyboard]\n")
    passed(p)
    assert p.stderr.count("using default") == 0


def test_scheme_keys(programs, tmp_path):
    output = passed(run(programs[0], tmp_path, "scheme"))
    print(output)
    assert output.count("round trip ") == 6 and "seed 20261222 edits " in output


def test_every_name_comes_back_and_is_the_launchers(programs, tmp_path):
    line = next(x for x in passed(run(programs[0], tmp_path, "names")).splitlines() if x.startswith("names"))
    keyboard, mouse, gamepad = (int(x) for x in line.split()[2::2])
    assert mouse == 34 and gamepad >= 21 + 2 and keyboard > 200, line


@pytest.mark.parametrize("seed", [1, 2, 3])
def test_no_change_made_gives_the_same_bytes(programs, tmp_path, seed):
    """One definition: with no binding changed, the buttons and OK of every pass equal those of the input layer the model never touched."""
    without = passed(run(programs[0], tmp_path, "twin", seed, 5000)).splitlines()
    with_model = passed(run(programs[0], tmp_path, "twin", seed, 5000, "start")).splitlines()
    assert len(without) == len(with_model) == 5000
    assert sum(line.split()[2] != "0000" for line in without) > 1000
    first = next((pair for pair in zip(without, with_model) if pair[0] != pair[1]), None)
    assert first is None, f"first differing pass: {first}"


def cells(p):
    return dict(line.split("=", 1) for line in passed(p).splitlines() if "." in line.split("=")[0])


@pytest.mark.parametrize("config,shown,lines", [
    ("[keyboard]\ncross=nothing-like-it\n", {"keyboard.Cross": "Z"}, ["invalid keyboard.cross; using default"]),
    ("[keyboard]\ncross=Escape\ncircle=F11\n", {"keyboard.Cross": "Z", "keyboard.Circle": "X"},
     ["invalid keyboard.cross; using default", "invalid keyboard.circle; using default"]),
    ("[mouse]\ncross=button99\n", {"mouse.Cross": ""}, ["invalid mouse.cross; using default"]),
    ("[gamepad]\ncross=\x01\x02\n", {"gamepad.Cross": "×"}, ["invalid gamepad.cross; using default"]),
    # one key for two buttons: the first row of the page keeps it
    ("[keyboard]\ncross=K\nl1=K\n", {"keyboard.Cross": "K", "keyboard.L1": "Q"},
     ["keyboard.l1 has an input that another button needs; using default"]),
    # the launcher gave Cross the key Circle has by default: the two are swapped
    ("[keyboard]\ncross=X\n", {"keyboard.Cross": "X", "keyboard.Circle": "Z"}, []),
    ("[keyboard]\nl3=Return\n", {"keyboard.L3": "Return", "keyboard.Start": "Keypad Enter"}, []),
    ("[keyboard]\nl3=Q\n", {"keyboard.L3": "", "keyboard.L1": "Q"}, ["keyboard.l3 has an input that another button needs; using default"]),
    ("[keyboard]\ncross=none\n", {"keyboard.Cross": "Z"}, ["cross has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\ntriangle=none\ncross=S\n", {"keyboard.Triangle": "Z", "keyboard.Cross": "S"},
     ["triangle has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\ntriangle=none\n[mouse]\ntriangle=left\n", {"keyboard.Triangle": "S", "mouse.Triangle": "Left button"},
     ["triangle has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\nup=none\n", {"keyboard.Up": "Up"}, ["up has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\ntriangle=none\n[mouse]\ntriangle=x1\n", {"keyboard.Triangle": "", "mouse.Triangle": "Side button 1"}, []),
    ("[gamepad]\ncross=south\nl2=left_trigger\ncircle=none\n", {"gamepad.Cross": "×", "gamepad.L2": "L2", "gamepad.Circle": ""}, []),
])
def test_a_settings_file_by_hand_or_from_the_launcher(programs, tmp_path, config, shown, lines):
    p = run(programs[0], tmp_path, "load", config=config)
    got = cells(p)
    assert {k: got[k] for k in shown} == shown
    told = [line for line in p.stderr.splitlines() if "using" in line]
    assert [line.split(": ", 2)[2] for line in told] == lines
    assert (tmp_path / "config/mml-pc/config-2.0.ini").read_text() == config      # a start writes nothing


BUTTONS = "select l3 r3 start up right down left l2 r2 l1 r1 triangle circle cross square ok".split()
NAMES = {
    # the defaults, others, a second spelling, and names nothing has
    "keyboard": ["Z", "X", "A", "S", "Q", "W", "1", "2", "Return", "Keypad Enter", "Right Shift", "Up", "Down", "Left", "Right",
                 "K", "J", "Space", "Tab", ",", "Keypad 5", "z", "SPACE", "Escape", "F11", "nothing-like-it", "\x01", "Ctrl+K"],
    "gamepad": ["a", "b", "x", "y", "back", "start", "leftshoulder", "rightshoulder", "left_trigger", "right_trigger", "leftstick",
                "rightstick", "dpup", "dpdown", "dpleft", "dpright", "guide", "paddle1", "south", "east", "north", "button99", "cross"],
    "mouse": ["left", "right", "middle", "x1", "x2", "wheel_up", "wheel_down", "button9", "button99", "none-such"],
}
SCHEMES = ["1.0", "2.0"]
FILES = 500


def settings_file(seed):
    """A settings file as anything may have written it: lines missing, one input for two buttons, a button twice, unknown names, "none",
    empty and "default" values, comments, sections in any order and twice."""
    r = random.Random(seed)
    lines = ["# mine"] if r.random() < .5 else []
    if r.random() < .3:
        lines += ["[options]", "controls.scheme=" + r.choice(SCHEMES)]
    sections = r.sample(list(NAMES), 3) + r.choices(list(NAMES), k=r.randrange(2))
    for section in sections:
        lines.append(f"[{section}]")
        names = NAMES[section]
        if r.random() < .5:
            names = r.sample(names, 4)                       # few names: the same one for many buttons
        for button in r.choices(BUTTONS, k=r.choice([0, 1, 2, 4, 8, 16])):
            lines.append(f"{button}={r.choice(names) if r.random() < .85 else r.choice(['none', '', 'default'])}")
        if r.random() < .2:
            lines.append("nobody=K")
    return "\n".join(lines) + "\n"


@pytest.fixture(scope="module")
def files(tmp_path_factory):
    work = tmp_path_factory.mktemp("files")
    paths = []
    for seed in range(FILES):
        paths.append(work / f"{seed:03}.ini")
        paths[-1].write_text(settings_file(seed))
    return paths


def by_file(text):
    """{file: {"keyboard.cross": the set of its inputs}} of `pc_bindings press` and `pc_launcher_demo --bindings`."""
    out = {}
    for line in text.splitlines():
        if line.startswith("FILE "):
            now = out[Path(line[5:]).name] = {}
        elif line.startswith(("keyboard.", "gamepad.")):
            key, value = line.split("=", 1)
            now[key] = set(value.split(", "))
    return out


def launcher_labels(files):
    """What the launcher's Controls page draws for each file."""
    p = subprocess.run([str(DEMO), "--bindings", *map(str, files)], capture_output=True, text=True, timeout=600)
    assert p.returncode == 0, p.stderr[-2000:]
    return by_file(p.stdout)


def differing(labels, live):
    assert labels.keys() == live.keys() and all(labels[f].keys() == live[f].keys() and len(live[f]) == 32 for f in live)
    return [(f, key, labels[f][key], live[f][key]) for f in live for key in live[f] if labels[f][key] != live[f][key]]


@pytest.mark.skipif(not DEMO.is_file(), reason="run `make pc` (or `make pc-launcher-demo`) first")
def test_the_launcher_shows_the_input_that_presses_each_button(programs, tmp_path, files):
    before = [f.read_bytes() for f in files]
    live = by_file(passed(run(programs[0], tmp_path, "press", *files)))
    assert len(live) == FILES
    found = differing(launcher_labels(files), live)
    assert not found, f"{len(found)} labels differ, first (file, button, label, pressed by) {found[0]}:\n{(files[0].parent / found[0][0]).read_text()}"
    assert [f.read_bytes() for f in files] == before             # looking writes nothing
    defaults = live_defaults(programs[0], tmp_path)
    assert sum(live[f][key] != defaults[key] for f in live for key in live[f]) > 1000      # the files say something


def live_defaults(program, home):
    path = home / "none.ini"
    path.write_text("")
    return by_file(passed(run(program, home, "press", path)))["none.ini"]


@pytest.mark.parametrize("later", [0, 1])
def test_launcher_and_page_in_turns(programs, tmp_path, files, later):
    copies = [tmp_path / f.name for f in files]
    for copy, f in zip(copies, files):
        copy.write_bytes(f.read_bytes())
    print(passed(run(programs[later], tmp_path, "edits", 7, *copies)).splitlines()[-2:])


def test_a_change_writes_its_own_lines_only(programs, tmp_path):
    """The bytes: comments, a bad line, a second spelling and another button's saved key stay."""
    text = "# mine\n[keyboard]\ncross=K\nl1 = nothing-like-it\nl1=Q\n\n[gamepad]\ncross=south\nstart=nonsense\n[mouse]\nl2=x1\n"
    p = run(programs[0], tmp_path, "one-change", config=text)
    passed(p)
    assert (tmp_path / "config/mml-pc/config-2.0.ini").read_text() == text.replace("cross=K\n", "cross=J\n")


MODEL, INPUT, VIDEO = "src/pc/features/options/bindings.c", "src/pc/features/input/input.c", "src/pc/sdl/video.c"


@pytest.mark.parametrize("source,old,new", [
    (INPUT, "    capture.state = PC_CAPTURE_OFF;\n    pc_bind_let_go();", "    capture.state = PC_CAPTURE_OFF;"),
    (INPUT, "return capture.state == PC_CAPTURE_OFF && (dead", "return (dead"),
    (INPUT, "capture.state == PC_CAPTURE_LET_GO && !anything_held()", "capture.state == PC_CAPTURE_LET_GO"),
    (INPUT, "if (capture.left-- <= 0 ||", "if ("),
    (INPUT, "    capture_poll();\n    if", "    if"),
    (INPUT, "wheel_dead = wheel_quiet < PC_BIND_WHEEL_QUIET;", "wheel_dead = false;"),
    (MODEL, "(is_cross(row) || !has(t, row_of(PC_INPUT_OK_BIT), PC_BIND_MOUSE, mouse))", "1"),
    (INPUT, "        if (capture_waits()) capture.state = PC_CAPTURE_GAVE_UP;\n        return false;", "        return false;"),
    (VIDEO, "if (pc_input_owns_key(&ev)) {", "if (0) {"),
    (MODEL, "        if (!must_stay(row) || menu_hand(t, row)) continue;", "        continue;"),
    (MODEL, "next.cell[other][column] = (Cell){1, had};", "(void)had;"),
    (MODEL, "    snprintf(kept, PC_USER_BINDING_MAX, \"%s\", name);\n    dirty = 1;\n    return 1;", "    dirty = 1;\n    return 0;"),
], ids=["let-go", "gamepad-gate", "waits-for-release", "five-seconds", "guide-twice", "wheel-flick", "shared-with-ok", "focus", "pump", "never-lose", "swap", "saving"])
def test_a_broken_rule_is_found(tmp_path, source, old, new):
    program = build(tmp_path, 1, (source, old, new))
    runs = [run(program, tmp_path / str(i), *args) for i, args in enumerate([("cases",), ("random", 1, 300), ("random", 2, 300)])
            if (tmp_path / str(i)).mkdir() is None]
    assert any(p.returncode == 1 and "FAIL" in p.stdout for p in runs), [p.stdout[-300:] + p.stderr[-300:] for p in runs]


@pytest.mark.parametrize("old,new,said", [
    ("if (touched || !same_cell(&before, &table, row, column)) write_line", "write_line", "nobody touched changed without a need"),
    ("    write_what_differs();\n}", "}", "the saved file gives something else"),
    ("    pc_bindings_answer(1);\n    pc_bindings_label(asked_other", "    pc_bindings_answer(0);\n    pc_bindings_label(asked_other", "given "),
], ids=["writes-every-line", "writes-too-little", "no-swap"])
def test_a_broken_change_is_found(tmp_path, files, old, new, said):
    program = build(tmp_path, 0, (MODEL, old, new))
    copies = [tmp_path / f.name for f in files[:200]]
    for copy, f in zip(copies, files):
        copy.write_bytes(f.read_bytes())
    p = run(program, tmp_path, "edits", 7, *copies)
    assert p.returncode == 1 and said in p.stdout, p.stdout[-1000:] + p.stderr[-1000:]


def test_a_label_from_the_raw_line_is_found(programs, tmp_path, files):
    """The fault of the review: the saved name, else the default, whatever another line took."""
    live = by_file(passed(run(programs[0], tmp_path, "press", *files[:50])))
    defaults, raw = live_defaults(programs[0], tmp_path), {}
    for f in files[:50]:
        config = {}
        for line in f.read_text().splitlines():
            if line.startswith("["):
                section = line[1:-1]
            elif "=" in line:
                key, value = line.split("=", 1)
                config[f"{section}.{key}"] = value
        raw[f.name] = {key: {config[key]} if config.get(key, "default") not in ("", "default") else defaults[key] for key in defaults}
    assert len(differing(raw, live)) > 100

@pytest.mark.parametrize("source,old,new,said", [
    ("src/pc/sdl/pad_sdl.c", "default_key(&map[i], modern_keys)", "map[i].fallback", "the page says"),
    (MODEL, "    before = table;\n    table = *next;", "    before = table;\n    table = *next;\n    if (column == PC_BIND_GAMEPAD) table.cell[0][0] = (Cell){1, 0};", "lost last key"),
    (MODEL, "if (paired(t, row, column)) row", "if (0) row", "paired mask"),
    (MODEL, "if (reset || input == had) return 0;", "if (reset) return 0;", "pair asked: Already used"),
    (MODEL, "if (lost(t, row, clear ? edited : -1, column))", "if (0)", "cleared R2 indirectly"),
    (MODEL, "*c = (Cell){1, input};\n    if (other", "*c = (Cell){direction(row, column) && input == 14 ? MOVED : 1, input};\n    if (other", "key 14 got 0800 expected 0020"),
    (MODEL, "    table = *next;", "    table = *next;\n    if (column == PC_BIND_GAMEPAD) table.cell[0][2] = (Cell){1, 0};", "lost pad on row"),
    (MODEL, "    write_what_differs();\n}", "    write_what_differs();\n    if (changed_column == PC_BIND_GAMEPAD) strcpy(config->gamepad[0], \"none\");\n}", "changed on reload"),
    (MODEL, "if (lost(t, row, clear ? edited : -1, column))", "if (row != edited && lost(t, row, -1, column))", "R2 reset lost"),
    (MODEL, "if (lost(t, row, clear ? edited : -1, column))", "if (row != 8 && lost(t, row, clear ? edited : -1, column))", "empty reset scheme 0 L1"),
    (MODEL, "if (lost(t, row, clear ? edited : -1, column))", "if (!is_ok(row) && lost(t, row, clear ? edited : -1, column))", "OK refusal scheme 0 pad 0 launcher 0"),
    (MODEL, "if (check(&next, row, column, 0) != 0) return -1;", "", "OK refusal scheme 0 pad 1 launcher 1"),
    (MODEL, "c->own && other == row_of(PC_PAD_L2)", "0 && other == row_of(PC_PAD_L2)", "R2 rejoin asked"),
    (MODEL, "if (!missing) continue;", "continue;", "silent scheme loss"),
    (MODEL, "if (!busy()) commit(&defaults, -1, -1);", "if (!busy()) { commit(&defaults, -1, -1); table.cell[0][2] = (Cell){1, 0}; }", "wrong page default"),
    (MODEL, "if (check(&next, row, column, 1) != 0) return -1;", "if (check(&next, row, column, 1) != 0) { message[0] = 0; return -1; }", "refusal changed bindings or was silent"),
    (MODEL, "other == row_of(PC_PAD_L2) && !table.cell[other][column].own", "other == row_of(PC_PAD_L2)", "unexpected pair with custom L2 scheme 1"),
    (MODEL, "if (paired(&table, row_of(PC_PAD_R2), column)", "if ((paired(&table, row_of(PC_PAD_R2), column) || (!scheme_2() && column == PC_BIND_MOUSE && other == row_of(PC_PAD_L2) && (had = input)))", "unexpected pair with custom L2 scheme 0"),
    (MODEL, "direction(row, column) ? MOVED : CHOSEN", "CHOSEN", "key 8 got 0080 expected 0400"),
    (MODEL, 'if (moved) name += 6;', 'if (moved) { name += 6; moved = 0; }', "key 8 got 0020 expected 0800"),
    (MODEL, "if (direction(other, column) && had != PC_BIND_NONE)", "if (0)", "key 8 got 0020 expected 0800"),
    (MODEL, "    load();\n    pc_bind_let_go();", "    load();\n    config->keyboard_ok[0] = 0;\n    pc_bind_let_go();", "changed on return"),
])
def test_broken_scheme(tmp_path, source, old, new, said):
    p = run(build(tmp_path, 0, (source, old, new)), tmp_path, "scheme")
    assert p.returncode == 1 and said in p.stdout, p.stdout[-2000:] + p.stderr[-500:]
    print(next(line for line in p.stdout.splitlines() if said in line))
