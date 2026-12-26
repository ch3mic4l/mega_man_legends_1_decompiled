"""The key bindings page's model (src/pc/features/options/bindings.c) through the real input layer: tests/pc_bindings.c has the definition."""
import collections
from concurrent.futures import ThreadPoolExecutor
import os
import random
import re
import shlex
import subprocess
from pathlib import Path

import pytest

from shared_build import once

ROOT = Path(__file__).resolve().parents[1]
INSTALL = ROOT / "build/pc/sdl3/install"
DEMO = ROOT / "build/pc/pc_launcher_demo"
SOURCES = """src/pc/sdl/video.c src/pc/sdl/pad_sdl.c src/pc/sdl/video_vk.c src/pc/gpu/vk/present.c src/pc/sdl/app_identity.c
    src/pc/sdl/overlay_sdl.c src/pc/features/overlay/overlay.c src/pc/features/overlay/overlay_font.c src/pc/sdl/fsr1_sdl.c
    src/pc/features/fsr1/fsr1.c src/pc/features/options/option_table.c src/pc/features/options/bindings.c src/pc/features/input/input.c
    src/pc/game/user_config.c src/pc/game/user_paths.c""".split()
pytestmark = pytest.mark.skipif(not (INSTALL / "lib/pkgconfig/sdl3.pc").is_file(), reason="build SDL3 first")


TEST = "tests/pc_bindings.c"


FLAGS = """-std=gnu17 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -DVERSION_PC -DNON_MATCHING -Iinclude -Isrc/pc/runtime
    -Isrc/pc/sdl -Isrc/pc/game -Isrc/pc/features/options""".split() + [f"-I{INSTALL}/include"]


CHANGED = "-O2"        # a changed program is only run to see its fault told; the right one is built as ever, with every check of the sanitizers


def gcc(*args):
    p = subprocess.run(["gcc", *map(str, args)], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr


def objects_key(later, more):
    """All that the unchanged sources' objects depend on and that is not the same for the whole run."""
    return f"bindings-objects{later}{''.join(more)}"


@pytest.mark.parametrize("one, other", [((0, []), (1, [])), ((0, []), (0, [CHANGED]))], ids=["later", "flags"])
def test_objects_built_another_way_are_kept_apart(one, other):
    assert objects_key(*one) != objects_key(*other)


@pytest.fixture(scope="module")
def build(tmp_path_factory):
    """build(work, later, change): the program; `change` = (source, old, new) builds it with that text changed, (source, None, text) with another text
    for the file, and with CHANGED. The sources that are not changed are compiled once for all: a changed one is no header, so it reaches no other
    source's object."""
    env = {**os.environ, "PKG_CONFIG_PATH": str(INSTALL / "lib/pkgconfig")}
    libs = shlex.split(subprocess.run(["pkg-config", "--static", "--libs", "sdl3"], env=env, capture_output=True, text=True, check=True).stdout)
    sources = (TEST, *SOURCES)

    def compile_all(folder, later, more):
        with ThreadPoolExecutor(4) as pool:
            list(pool.map(lambda i: gcc(*FLAGS, *more, f"-DPC_OPTION_LATER={later}", "-c", ROOT / sources[i], "-o", folder / f"{i}.o"), range(len(sources))))

    def one(work, later, change=None):
        more = [CHANGED] if change else []
        folder = once(tmp_path_factory, objects_key(later, more), lambda folder: compile_all(folder, later, more))
        objects = [folder / f"{i}.o" for i in range(len(sources))]
        if change:
            source, old, new = change
            text = (ROOT / source).read_text()
            assert old is None or text.count(old) == 1, f"{source}: {old!r} is there {text.count(old)} times"
            changed = work / Path(source).name
            changed.write_text(new if old is None else text.replace(old, new))
            objects[sources.index(source)] = work / "changed.o"
            gcc(*FLAGS, *more, f"-DPC_OPTION_LATER={later}", f"-I{(ROOT / source).parent}", "-Wno-error", "-c", changed, "-o", work / "changed.o")
        program = work / f"bindings{later}"
        gcc("-fsanitize=address,undefined", *objects, "-o", program, *libs)
        return program
    return one


@pytest.fixture(scope="module")
def programs(build, tmp_path_factory):
    """0: the options as built; 1: every feature in the build, so that control scheme 2.0 can be on."""
    folder = once(tmp_path_factory, "bindings-programs", lambda folder: [build(folder, later) for later in (0, 1)])
    return {later: folder / f"bindings{later}" for later in (0, 1)}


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
    assert "R2 keeps an input: schemes 2 failures 0" in passed(p), p.stdout[-600:]      # both schemes were in force, not only asked for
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
    ("[keyboard]\nl3=Return\n", {"keyboard.L3": "Enter", "keyboard.Start": "Keypad Enter"}, []),
    ("[keyboard]\nl3=Q\n", {"keyboard.L3": "", "keyboard.L1": "Q"}, ["keyboard.l3 has an input that another button needs; using default"]),
    ("[keyboard]\ncross=none\n", {"keyboard.Cross": "Z"}, ["cross has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\ntriangle=none\ncross=S\n", {"keyboard.Triangle": "Z", "keyboard.Cross": "S"},
     ["triangle has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\ntriangle=none\n[mouse]\ntriangle=left\n", {"keyboard.Triangle": "S", "mouse.Triangle": "Left click"},
     ["triangle has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\nup=none\n", {"keyboard.Up": "Up"}, ["up has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\nstart=none\n", {"keyboard.Start": "Enter, Keypad Enter"}, ["start has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\ntriangle=none\n[mouse]\ntriangle=x1\n", {"keyboard.Triangle": "", "mouse.Triangle": "Side 1"}, []),
    # R2 turns the Options pages: a file from before that rule, or edited by hand, is read as Start's is (m7-bindpage20afix3)
    ("[keyboard]\nr2=none\n", {"keyboard.R2": "2"}, ["r2 has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\nl2=none\nr2=none\n", {"keyboard.R2": "2", "keyboard.L2": ""}, ["r2 has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\nr2=none\n[mouse]\nr2=left\n", {"keyboard.R2": "2", "mouse.R2": "Left click"},
     ["r2 has no key or mouse button of its own; using the default key"]),
    ("[keyboard]\nr2=none\n[mouse]\nr2=x1\n", {"keyboard.R2": "", "mouse.R2": "Side 1"}, []),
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
    # m7-bindpage20afix3: R2 out of the buttons that stay; the right click it has with L2 counted as its own; the rule kept for a clear only
    (MODEL, "    if (bit == PC_PAD_R2) return 1;", ""),
    (MODEL, "    if (pc_bind_row(row) == PC_PAD_R2 && has(t, row_of(PC_PAD_L2), PC_BIND_MOUSE, mouse)) return 0;\n", ""),
    (MODEL, "        if (!must_stay(row) || menu_hand(t, row)) continue;",
     "        if (!must_stay(row) || menu_hand(t, row) || (pc_bind_row(row) == PC_PAD_R2 && !clear)) continue;"),
], ids=["let-go", "gamepad-gate", "waits-for-release", "five-seconds", "guide-twice", "wheel-flick", "shared-with-ok", "focus", "pump", "never-lose", "swap", "saving",
        "r2-may-go", "half-counts", "r2-swap-not-kept"])
def test_a_broken_rule_is_found(build, tmp_path, source, old, new):
    program = build(tmp_path, 1, (source, old, new))
    runs = [run(program, tmp_path / str(i), *args) for i, args in enumerate([("cases",), ("random", 1, 300), ("random", 2, 300)])
            if (tmp_path / str(i)).mkdir() is None]
    assert any(p.returncode == 1 and "FAIL" in p.stdout for p in runs), [p.stdout[-300:] + p.stderr[-300:] for p in runs]
    print("PLANTED", old.strip()[:60], "/", next(line for p in runs for line in p.stdout.splitlines() if line.startswith("FAIL"))[:240])


@pytest.mark.parametrize("old,new,said", [
    ("if (touched || !same_cell(&before, &table, row, column)) write_line", "write_line", "nobody touched changed without a need"),
    ("    write_what_differs();\n}", "}", "the saved file gives something else"),
    ("    pc_bindings_answer(1);\n    pc_bindings_label(asked_other", "    pc_bindings_answer(0);\n    pc_bindings_label(asked_other", "given "),
], ids=["writes-every-line", "writes-too-little", "no-swap"])
def test_a_broken_change_is_found(build, tmp_path, files, old, new, said):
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
    (MODEL, "if (lost(t, row, clear ? edited : -1, column))", "if (0)", "took L1's last key"),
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
def test_broken_scheme(build, tmp_path, source, old, new, said):
    p = run(build(tmp_path, 0, (source, old, new)), tmp_path, "scheme")
    assert p.returncode == 1 and said in p.stdout, p.stdout[-2000:] + p.stderr[-500:]
    print(next(line for line in p.stdout.splitlines() if said in line))


# --- OK that follows Cross, and one edit against 2.0's version of the file ---

KEPT = "available[row] & ~(sources(next, row) | followed(next, row)) & ~allowed"
OLD_LOST = (MODEL, KEPT, "available[row] & ~sources(next, row) & ~allowed")      # 1e07a2f79d: an OK that follows Cross has nothing
NO_OK = (MODEL, KEPT, "is_ok(row) ? 0 : " + KEPT)                               # OK may lose everything
TWO_0 = "90f2775e0574c4ed428a048cf7658b42c534a932"                              # the last change of the file on mml1-2.0 before pair-keys
CASES, SEED = 16000, 20251223
LINES = "Up Down Left Right Cross Circle Square Triangle L1 R1 L2 R2 Start Select L3 R3 OK".split()
KEY, MOUSE, PAD = range(3)
Case = collections.namedtuple("Case", "edit scheme op row column input before refused said after")


def at_commit(commit):
    p = subprocess.run(["git", "show", f"{commit}:{MODEL}"], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0 and "pc_bindings_reset" in p.stdout, f"no {MODEL} at {commit}: {p.stderr}"
    return p.stdout


def table(text):
    cells = text.split("|")
    assert len(cells) == 3 * len(LINES) + 1 and cells[-1] == "", text
    return {(row, column): cells[3 * i + column] for i, row in enumerate(LINES) for column in range(3)}


SHOWN, NORMAL = collections.defaultdict(set), collections.defaultdict(set)


def learn(cases):
    """What the tables call an input, read where nothing is refused: the cell of an allowed `give` or `take` shows the given input
    (SHOWN[column, input]), and a cell marked as its default shows the default (NORMAL[scheme, launcher, row, column]). Two cells are left
    out: OK's key and gamepad button, whose mark means that it follows Cross (it has no default of its own), and R2's mouse button in scheme
    2.0, whose mark means the half of L2's right click. A name with two texts is in both sets: `taken` then says it is not sure."""
    for c in cases:
        if not c.refused and c.op in ("give", "take"):
            SHOWN[c.column, c.input].add(c.after[c.row, c.column].rstrip("*"))
        for (row, column), text in c.before.items():
            if text.endswith("*") and not (row == "OK" and column != MOUSE) and not (c.scheme and row == "R2" and column == MOUSE):
                NORMAL[c.scheme, c.op in ("take", "put_back"), row, column].add(text.rstrip("*"))


# m7-bindnames20a: a key and a mouse input got the text boxes' names on the page. 2.0's model, built from its commit, still has its own;
# its tables are read by today's names, so that the two models are compared by what they bind and refuse (written down here, not read
# from either program; a name the list has not stays as it is, and the tables then do not start alike)
OLD_NAMES = {MOUSE: {"Left button": "Left click", "Middle button": "Middle click", "Right button": "Right click", "Side button 1": "Side 1",
                     "Side button 2": "Side 2"}, KEY: {"Return": "Enter"}, PAD: {}}


def todays_names(cells):
    def one(column, name):
        if column == MOUSE and re.fullmatch(r"Button \d+", name):
            return "Mouse " + name[7:]
        return OLD_NAMES[column].get(name, name)

    def text(column, shown):
        mark = "*" if shown.endswith("*") else ""
        body = shown[:len(shown) - len(mark)]
        return ", ".join(one(column, name) for name in body.split(", ")) + mark if body else shown
    return {(row, column): text(column, shown) for (row, column), shown in cells.items()}


def test_2_0s_names_are_read_as_todays():
    cells = {("Up", KEY): "Return, Keypad Enter*", ("Up", MOUSE): "Middle button", ("Up", PAD): "Button 7", ("OK", KEY): "*", ("OK", MOUSE): "Button 12*",
             ("OK", PAD): "", ("L2", MOUSE): "Wheel up", ("L2", KEY): "Left button", ("L2", PAD): "Return"}
    assert todays_names(cells) == {("Up", KEY): "Enter, Keypad Enter*", ("Up", MOUSE): "Middle click", ("Up", PAD): "Button 7", ("OK", KEY): "*",
                                   ("OK", MOUSE): "Mouse 12*", ("OK", PAD): "", ("L2", MOUSE): "Wheel up", ("L2", KEY): "Left button", ("L2", PAD): "Return"}


def one_edit(program, home, count=CASES, real=False, read=lambda cells: cells):
    """`real`: the run of a model as it is (2.0's, this version's): its tables are read for the words (learn). A run of a planted fault is not.
    `read`: how the tables' names are read (2.0's model: todays_names)."""
    return edits(passed(run(program, home, "compare", SEED, count)), count, real, read)


def edits(text, count=CASES, real=False, read=lambda cells: cells):
    """The edits in what a run said. SHOWN and NORMAL are this process's own: a worker that reads a shared run learns its words too."""
    out = []
    for line in text.splitlines():
        if line.startswith("CASE\x1f"):
            n, scheme, op, row, column, given, before, refused, said, after = line.split("\x1f")[1:]
            assert refused in ("refused", "allowed") and int(n) == len(out), line
            out.append(Case(int(n), int(scheme), op, row, int(column), given, read(table(before)), refused == "refused", said, read(table(after))))
    assert len(out) == count, f"{len(out)} of {count} edits"
    if real:
        learn(out)
    return out


def groups(cells, row, after=False):
    """The groups (key or mouse, gamepad) a row has an input in. OK's default there is Cross's input: before the edit no input of its own."""
    def has(column):
        text = cells[row, column]
        return bool(text.strip("*")) and (after or row != "OK" or column == MOUSE or not text.endswith("*"))
    return {name for name, columns in (("hand", (KEY, MOUSE)), ("pad", (PAD,))) if any(has(c) for c in columns)}


def menu_hand(cells, row):
    """A key, or a mouse button that is not OK's as well: what a row of the menus needs without a gamepad (bindings.h's rule, written again here)."""
    mouse = cells[row, MOUSE].strip("*")
    if row == "R2" and mouse in cells["L2", MOUSE].strip("*").split(", "):      # with L2 it turns no page: not R2's own
        mouse = ""
    return bool(cells[row, KEY].strip("*")) or bool(mouse) and mouse not in cells["OK", MOUSE].strip("*").split(", ")


MENU = {"2.0": ("Up", "Down", "Cross", "Triangle"), "this version": ("Up", "Down", "Cross", "Triangle", "Start", "R2")}
USED, GIVE, KEEP = "Used by {0}, which has no other. Change {0} first.", "Give {0} another {1} first.", "{0} must keep a key or mouse button of its own."
R2_FIRST = "Reset L2 first to give R2 the right button."
R2_LAST, R2_WORDS = "R2's last key or mouse button", "R2's last key, the right click with L2 still there: the words of a button that stays"
HALF = "Right click*"      # L2's and R2's mouse cell in scheme 2.0 while R2 has the half of L2's right click
R2_HALF_ONLY = "R2's half of the right click, asked for by an R2 whose only input of its own is the button it gives up for it"


def own(cells, row, column, version):
    """The inputs of a cell that are the row's own, as the table shows them. OK's key or gamepad button with the default's mark is Cross's
    (OK follows it); R2's half of the right click was no input of R2's for 2.0."""
    text = cells[row, column]
    if text.endswith("*") and row == "OK" and column != MOUSE:
        return set()
    if version == "2.0" and row == "R2" and column == MOUSE and text == cells["L2", MOUSE] == HALF:
        return set()
    return set(filter(None, text.rstrip("*").split(", ")))


def taken(c, shown, normal):
    """(the texts of the input the edit puts into its cell, None) or (None, why this is not known). A clear puts nothing there; a reset its
    default, which OK's key and gamepad button (it follows Cross again) and R2's mouse button in scheme 2.0 do not have."""
    if c.op == "clear" or (c.op in ("reset", "put_back") and ((c.row == "OK" and c.column != MOUSE) or (c.scheme and c.row == "R2" and c.column == MOUSE))):
        return set(), None
    texts = shown.get((c.column, c.input)) if c.op in ("give", "take") else normal.get((c.scheme, c.op == "put_back", c.row, c.column))
    if texts is None or len(texts) != 1:
        what = f"the input {c.input!r} of column {c.column}" if c.op in ("give", "take") else f"the default of {c.row} column {c.column} in scheme {c.scheme}"
        return None, f"no table of an allowed edit shows one text for {what}: {sorted(texts or [])}"
    return set(filter(None, next(iter(texts)).split(", "))), None


def called_for(c, version, shown=SHOWN, normal=NORMAL):
    """None when the refusal's sentence is one its own edit and its own table call for, else what is missing. Written from the rules
    (docs/design-2.0/options-menu.md, "The bindings sub-page"; docs/pc-options-pages.md), not from the model:
    `Used by X`: X is another row, and the input the edit puts into its cell is the only one X has in that group (keys and mouse buttons
    are one group, gamepad buttons the other).
    `X must keep`: X is a button of the menus; the edit is its own key or mouse cell, or takes a key or mouse button of X's; and X has no
    key or mouse button of its own for the menus outside that column (a mouse button that OK has too is not its own, nor is for R2 one
    that L2 has too).
    `Give X another ...`: X is the edited row, the words are those of the edited column's group, the edit is no clear, and all X has in
    that group is in the edited cell. `Reset L2 first`: R2's mouse cell in scheme 2.0, no clear."""
    cells, column = c.before, c.column
    group = (PAD,) if column == PAD else (KEY, MOUSE)
    gets, unsure = taken(c, shown, normal)
    if unsure:
        return unsure

    def last(row):
        """The row has an input in the edited column's group, and none of it outside the edited column."""
        return bool(own(cells, row, column, version)) and not any(own(cells, row, other, version) for other in group if other != column)

    for row in LINES:
        if c.said == USED.format(row):
            if row == c.row:
                return "the row named is the edited one"
            if not last(row) or not own(cells, row, column, version) <= gets:
                return f"{row} has {sorted(own(cells, row, column, version))} in the edited column and the edit puts {sorted(gets)} there: it does not take {row}'s last"
            return None
        if c.said == KEEP.format(row):
            if row not in MENU[version]:
                return f"{row} is no button of the menus for {version}"
            if column == PAD or not (row == c.row or own(cells, row, column, version) & gets):
                return f"the edit is not {row}'s key or mouse cell and takes none of its keys or mouse buttons"
            other = MOUSE if column == KEY else KEY
            if other == KEY and own(cells, row, KEY, version):
                return f"{row} has a key"
            shared = (set() if row == "Cross" else own(cells, "OK", MOUSE, version)) | (own(cells, "L2", MOUSE, version) if row == "R2" else set())
            if other == MOUSE and own(cells, row, MOUSE, version) - shared:
                return f"{row} has a mouse button that is not OK's"
            return None
        for words, columns in (("gamepad button", (PAD,)), ("key or mouse button", (KEY, MOUSE))):
            if c.said == GIVE.format(row, words):
                if version == "2.0":
                    return "2.0 has no such sentence"
                if row != c.row or column not in columns or c.op == "clear":
                    return f"the edit is {c.op} of {c.row} column {column}"
                return None if last(row) else f"{row} has an input of that group outside the edited cell, or none in it"
    if c.said == R2_FIRST and version != "2.0":
        return None if (c.scheme, c.row, column) == (1, "R2", MOUSE) and c.op != "clear" else f"the edit is {c.op} of {c.row} column {column} in scheme {c.scheme}"
    return "no sentence of a refusal"


def refusal_faults(c, version):
    """What is wrong with a refused edit by itself, whatever the other version did: it leaves its whole table as it was, and its sentence is
    one that its own edit and its own table call for (called_for). Read before any allowed difference."""
    if not c.refused:
        return []
    out = []
    cells = sorted(cell for cell in c.before.keys() | c.after.keys() if c.before.get(cell) != c.after.get(cell))
    if cells:
        out.append(f"{version} refuses and changes {cells}")
    why = called_for(c, version)
    if why:
        out.append(f"{version} refuses with the sentence {c.said!r}, which this edit does not call for: {why}")
    return out


def allowed_difference(two, tip):
    """The rule for an edit the two versions answer differently, from the table before it and the ones after it; None: no rule."""
    if two.refused and tip.refused:
        # not a difference in what is refused: the edited row's own last input, in the words 2.0 had for the four menu buttons only
        words = (f"{two.row} must keep a key or mouse button of its own.", f"Give {two.row} another key or mouse button first.")
        if (two.said, tip.said) == words and two.after == tip.after == two.before:
            return "the same refusal in the new words"
        # another row takes R2's last key while R2 has the right button with L2: for 2.0 R2 then had nothing (`Used by R2`), here it has
        # nothing of its own (`R2 must keep`)
        half = two.before["L2", MOUSE] == two.before["R2", MOUSE] == HALF
        if two.scheme and two.column == KEY and two.row != "R2" and half and two.before["R2", KEY].strip("*") and \
                (two.said, tip.said) == (USED.format("R2"), KEEP.format("R2")) and two.after == tip.after == two.before:
            return R2_WORDS
        return None
    if not tip.refused and (two.scheme, two.op, two.row, two.column, two.input) == (1, "give", "R2", MOUSE, "right") and \
            two.before["L2", MOUSE] == "Right click*" and tip.after == {**two.before, ("R2", MOUSE): "Right click*"}:
        # 2.0 takes the button from L2, or refuses when L2 has no other
        return "R2's half of the right click, given" if not two.refused or two.said == USED.format("L2") else None
    if two.refused == tip.refused:
        return None
    if tip.refused and tip.said == KEEP.format("R2") and (two.scheme, two.op, two.row, two.column, two.input) == (1, "give", "R2", MOUSE, "right") and \
            two.before["L2", MOUSE] == HALF:
        # 2.0 takes the button from L2 (a swap). This version would give R2 the half of L2's right click (the rule above), which is no
        # input of R2's own: the table that would give, written here, leaves R2 without one
        joined = {**two.before, ("R2", MOUSE): HALF}
        return R2_HALF_ONLY if menu_hand(two.before, "R2") and not menu_hand(joined, "R2") else None
    after = tip.after if two.refused else two.after
    lost = {row: groups(two.before, row) - groups(after, row, True) for row in LINES}
    own = "pad" if two.column == PAD else "hand"
    if two.refused:
        return None
    if tip.said == KEEP.format("Start"):
        # 2.0 let Start lose its last key or mouse button of its own: no way past the title or into the START menu without a gamepad
        return "Start's last key or mouse button" if menu_hand(two.before, "Start") and not menu_hand(two.after, "Start") else None
    if tip.said == KEEP.format("R2"):
        # 2.0 let R2 lose its last key or mouse button of its own: no way to the Controls page of Options without a gamepad
        return R2_LAST if menu_hand(two.before, "R2") and not menu_hand(two.after, "R2") else None
    if two.op in ("reset", "put_back") and two.after[two.row, two.column] == "*" and own in lost[two.row] and \
            tip.said == (R2_FIRST if (two.scheme, two.row, two.column) == (1, "R2", MOUSE) else
                         GIVE.format(two.row, "gamepad button" if two.column == PAD else "key or mouse button")):
        return "a reset to an empty default"
    return None


REPAIRED = "Start without a key in the settings file, repaired when read (not compared)"
REPAIRED_R2 = "R2 without a key of its own in the settings file, repaired when read (not compared)"
REPAIRED_BOTH = "Start and R2 without a key in the settings file, repaired when read (not compared)"
REPAIRS = {("Start",): REPAIRED, ("R2",): REPAIRED_R2, ("R2", "Start"): REPAIRED_BOTH}


def repaired(a, b):
    """The rule for two edits whose tables differ before the edit, by its actual cause: the rows of (R2, Start) that have no key or mouse
    button of their own in 2.0's table and a key in this version's, with the mouse cell as it was (the repair gives the key only).
    None: the tables differ for no such row."""
    rows = tuple(row for row in ("R2", "Start") if not menu_hand(a.before, row) and menu_hand(b.before, row) and b.before[row, KEY].strip("*") and
                 a.before[row, MOUSE] == b.before[row, MOUSE] and not a.before[row, KEY].strip("*"))
    others = [row for row in ("R2", "Start") if row not in rows and menu_hand(a.before, row) != menu_hand(b.before, row)]
    elsewhere = [cell for cell in a.before if cell[1] != KEY and a.before[cell] != b.before[cell]]      # the repair gives keys only
    return None if others or elsewhere else REPAIRS.get(rows)


def compare(two, tip, versions=("2.0", "this version")):
    """(what no rule explains, how often each rule was needed). `versions`: whose rules each side's refusals are read by; a list compared
    with itself is read by its own on both sides."""
    assert len(two) == len(tip) > 0, f"{len(two)} and {len(tip)} edits"
    found, rules = [], collections.Counter()
    for a, b in zip(two, tip):
        faults = refusal_faults(a, versions[0]) + refusal_faults(b, versions[1])      # first: no rule below excuses one
        about = f"edit {a.edit} scheme {a.scheme} {a.op} {a.row} column {a.column} {a.input}"
        if a.before != b.before:
            # the tables 2.0 could start from and this version cannot: Start, or R2, without a key or mouse button of its own (repaired
            # when read). The two edits are then not one edit: nothing of them is compared, and the case is counted under its cause.
            assert a[:6] == b[:6] and repaired(a, b), f"edit {a.edit} does not start alike: {a[:7]} {b[:7]}"
            if faults:
                found.append(f"not compared, a refusal at fault: {about}: {'; '.join(faults)}")
            else:
                rules[repaired(a, b), a.row] += 1
            continue
        assert a[:6] == b[:6], f"edit {a.edit} does not start alike: {a[:7]} {b[:7]}"
        same = (a.refused, a.said, a.after) == (b.refused, b.said, b.after)
        rule = None if same or faults else allowed_difference(a, b)
        if rule:
            rules[rule, a.row] += 1
        elif faults or not same:
            changed = {cell: (a.before[cell], a.after[cell], b.after[cell]) for cell in a.before if not a.before[cell] == a.after[cell] == b.after[cell]}
            what = "alike, a refusal at fault" if same else "both refuse, not alike" if a.refused and b.refused else \
                "2.0 refuses, the other allows" if a.refused else "this version refuses, the other allows" if b.refused else "both allow, not alike"
            found.append(f"{what}: {about}: {a.said!r} {b.said!r} {changed}" + "".join(f"; {fault}" for fault in faults))
    return found, rules


@pytest.fixture(scope="module")
def two_0(build, tmp_path_factory):
    def make(folder):
        program = build(folder, 0, (MODEL, None, at_commit(TWO_0)))
        (folder / "said").write_bytes(passed(run(program, folder, "compare", SEED, CASES)).encode())
    return edits((once(tmp_path_factory, "bindings-two_0", make) / "said").read_bytes().decode(), real=True, read=todays_names)


@pytest.fixture(scope="module")
def tip(programs, tmp_path_factory):
    """The same edits by the program as it is."""
    def make(folder):
        (folder / "said").write_bytes(passed(run(programs[0], folder, "compare", SEED, CASES)).encode())
    return edits((once(tmp_path_factory, "bindings-tip", make) / "said").read_bytes().decode(), real=True)


def test_one_edit_is_refused_as_2_0_refuses_it(two_0, tip):
    found, rules = compare(two_0, tip)
    seen = collections.Counter((c.scheme, c.op, c.refused) for c in tip)
    said = collections.Counter((version, re.sub(r"\b(%s)\b" % "|".join(LINES), "X", c.said)) for version, cases in (("2.0", two_0), ("this version", tip))
                               for c in cases if c.refused)
    for (version, sentence), n in sorted(said.items()):
        print(f"refusals of {version}: {n} {sentence!r}, each called for by its own edit and table")
    unsure = [name for name, texts in [*SHOWN.items(), *NORMAL.items()] if len(texts) != 1]
    print(f"words read from allowed edits: {len(SHOWN)} inputs, {len(NORMAL)} defaults, with two texts: {unsure}")
    print(f"edits {len(tip)} refused by 2.0 {sum(c.refused for c in two_0)} here {sum(c.refused for c in tip)} unexplained {len(found)}")
    for (rule, row), n in sorted(rules.items()):
        print(f"allowed difference: {rule}: {row} {n}")
    assert not found, "\n".join(found[:20])
    for scheme in (0, 1):
        for op in ("clear", "reset", "give", "take", "put_back"):
            assert seen[scheme, op, False] > 400 and (seen[scheme, op, True] or op == "put_back"), (scheme, op, seen)
    assert {rule for rule, _ in rules} - {REPAIRED_BOTH} == {R2_LAST, R2_WORDS, R2_HALF_ONLY, "R2's half of the right click, given", "a reset to an empty default",
                                                             "the same refusal in the new words", "Start's last key or mouse button", REPAIRED, REPAIRED_R2}, rules
    assert sum(n for (rule, _), n in rules.items() if rule in REPAIRS.values()) < len(tip) // 5, "too few edits were compared"
    # R2 has a key or a mouse button of its own in every table this version starts from or leaves
    for c in tip:
        assert menu_hand(c.before, "R2") and menu_hand(c.after, "R2"), f"edit {c.edit}: R2 has no key or mouse button of its own: {c}"
    follows = [c for c in tip if not c.refused and c.op != "clear" and groups(c.before, "OK") - groups(c.after, "OK")]
    ways = collections.Counter((c.op, c.row) for c in follows)
    print("OK back to Cross:", dict(ways))
    assert {("reset", "OK"), ("give", "Cross"), ("take", "Cross")} <= ways.keys(), ways


@pytest.mark.parametrize("change,said", [
    (OLD_LOST, "this version refuses, the other allows"),
    (NO_OK, "2.0 refuses, the other allows"),
    # the nearest that no rule allows: R2 keeps its key; L3's default is empty and its other input stays; OK's Cross has an input
    ((MODEL, "    for (row = 0; row < rows; row++) {\n        if (lost(t, row, clear", "    if (paired(&table, row_of(PC_PAD_R2), column) && "
      "!paired(t, row_of(PC_PAD_R2), column) && edited != row_of(PC_PAD_R2)) return refuse(\"R2\");\n    for (row = 0; row < rows; row++) {\n"
      "        if (lost(t, row, clear"), "this version refuses, the other allows"),
    ((MODEL, "    if (check(&next, row, column, 0) != 0) return -1;", "    if (reset && input_at(&next, row, column, 0) == PC_BIND_NONE && !is_ok(row)) "
      "return refuse(\"empty\");\n    if (check(&next, row, column, 0) != 0) return -1;"), "this version refuses, the other allows"),
    ((MODEL, 'refuse("Already used by %s.", label);', 'refuse("%s has it.", label);'), "both allow, not alike"),
    ((MODEL, "next.cell[other][column] = (Cell){1, had};", "next.cell[other][column] = (Cell){1, column == PC_BIND_GAMEPAD ? had : PC_BIND_NONE};"),
     "both allow, not alike"),
    ((MODEL, 'refuse("Used by %s, which has no other. Change %s first.", label, label);\n        }\n        if (!must_stay',
      'refuse("Used by %s.", label);\n        }\n        if (!must_stay'), "both refuse, not alike"),
], ids=["old-lost", "without-ok", "r2-with-a-key", "empty-cell", "other-question", "swap-to-nothing", "other-sentence"])
def test_a_wrong_refusal_is_found_by_the_comparison(build, two_0, tmp_path, change, said):
    found, _ = compare(two_0, one_edit(build(tmp_path, 0, change), tmp_path))
    found = [f for f in found if f.startswith(said)]
    assert found
    print(len(found), found[0])


def test_the_nearest_to_each_allowed_difference_is_found(two_0, tip):
    """Each input a rule reads, changed so that the rule no longer calls for the difference."""
    pairs = {}
    for a, b in zip(two_0, tip):
        if a.before == b.before and a.refused != b.refused:
            pairs.setdefault(allowed_difference(a, b), (a, b))

    def refused(rule, cell=None, text=None, **fields):
        """The pair of the rule with one input changed: one finding, and not for a refusal's own fault (the version that refused keeps its table)."""
        a, b = (c._replace(**fields) for c in pairs[rule])
        if cell:
            when, *cell = cell
            tables = lambda c: ("before", "after") if when == "before" and c.refused else () if when == "after" and c.refused else (when,)
            a, b = (c._replace(**{t: {**getattr(c, t), tuple(cell): text} for t in tables(c)}) for c in (a, b))
        found = compare([a], [b])[0]
        assert len(found) == 1 and "refuses and changes" not in found[0], (rule, cell, text, fields, found)

    for rule, (a, b) in pairs.items():
        assert rule and compare([a], [b])[0] == []
        other = [a._replace(refused=b.refused, after=b.after)], [b._replace(refused=a.refused, after=a.after)]
        assert len(compare(*other)[0]) == 1, f"{rule}: the other way round"
    empty = "a reset to an empty default"
    refused(R2_LAST, ("after", "R2", KEY), "K")                # R2 has a key left
    refused(R2_LAST, said=KEEP.format("Triangle"))             # another row's sentence
    refused(R2_LAST, said=USED.format("R2"))                   # the sentence of a row's last input: R2 has not lost its last in such a pair
    # R2 is left with the right click it has with L2, which is not its own: with a button of its own there the rule does not hold
    halved = next((a, b) for a, b in zip(two_0, tip) if a.before == b.before and allowed_difference(a, b) == R2_LAST and a.after["R2", MOUSE] == a.after["L2", MOUSE] == HALF)
    first, pairs[R2_LAST] = pairs[R2_LAST], halved
    refused(R2_LAST, ("after", "R2", MOUSE), "Side 2")
    refused(R2_LAST, ("after", "L2", MOUSE), "Middle click")  # the right button is then R2's alone
    pairs[R2_LAST] = first
    given = "R2's half of the right click, given"
    refused(given, scheme=0)
    refused(given, op="take")
    refused(given, row="L2")
    refused(given, column=PAD)
    refused(given, input="left")
    refused(given, ("before", "L2", MOUSE), "Right click")    # the button is L2's own
    refused(given, ("after", "R2", MOUSE), "Right click")
    refused(given, ("after", "L2", MOUSE), "")                 # L2 loses it
    refused(given, ("after", "Up", KEY), "")
    # the same edit refused: only while the half would be all R2 has of its own
    refused(R2_HALF_ONLY, scheme=0)
    refused(R2_HALF_ONLY, op="take")
    refused(R2_HALF_ONLY, row="L2")
    refused(R2_HALF_ONLY, column=PAD)
    refused(R2_HALF_ONLY, input="left")
    refused(R2_HALF_ONLY, ("before", "L2", MOUSE), "Right click")    # the button is L2's own: no half to join
    refused(R2_HALF_ONLY, ("before", "R2", KEY), "K")                  # R2 has a key: the half may be given
    refused(R2_HALF_ONLY, said=KEEP.format("Start"))                   # another row's sentence
    refused(R2_HALF_ONLY, said=USED.format("L2"))
    # both allow, and both refuse: another table or another sentence
    a, b = next((a, b) for a, b in zip(two_0, tip) if a.before == b.before and not a.refused and not b.refused and a.after != b.after)
    assert allowed_difference(a, b) == given and len(compare([a], [b._replace(after=a.after)])[0]) == 1
    words = {}
    for a, b in zip(two_0, tip):
        if a.before == b.before and a.refused and b.refused and a.said != b.said:
            words.setdefault(allowed_difference(a, b), (a, b))
    assert words.keys() == {"the same refusal in the new words", R2_WORDS}, words.keys()
    a, b = words["the same refusal in the new words"]
    other = {**b.after, ("Up", KEY): "K"}
    for x, y in ((a, b._replace(said="Give Start another key or mouse button first.")), (a._replace(row="Start"), b._replace(row="Start")),
                 (a, b._replace(after=other)), (a._replace(after=other), b._replace(after=other))):
        assert "both refuse, not alike" in compare([x], [y])[0][0]
    a, b = words[R2_WORDS]
    whole = lambda c: c._replace(before={**c.before, ("R2", MOUSE): "Middle click"}, after={**c.after, ("R2", MOUSE): "Middle click"})
    for x, y in ((a, b._replace(said="Give R2 another key or mouse button first.")), (a, b._replace(said=KEEP.format("Start"))),
                 (a._replace(scheme=0), b._replace(scheme=0)), (a._replace(row="R2"), b._replace(row="R2")),
                 (a._replace(column=MOUSE), b._replace(column=MOUSE)), (whole(a), whole(b)),      # a button of R2's own: nothing is refused for R2
                 (a, b._replace(after=other)), (a._replace(after=other), b._replace(after=other))):
        found = compare([x], [y])[0]
        assert len(found) == 1 and ("both refuse, not alike" in found[0] or "a refusal at fault" in found[0]), found
    row, column = pairs[empty][0].row, pairs[empty][0].column
    refused(empty, op="give")
    refused(empty, ("after", row, column), "K*")               # the default is not empty
    if column != PAD:
        refused(empty, ("after", row, KEY if column == MOUSE else MOUSE), "K")      # the row has another input
    start = "Start's last key or mouse button"
    refused(start, ("after", "Start", KEY), "K")               # Start has a key left
    refused(start, ("after", "Start", MOUSE), "Side 1")  # or a mouse button that is not OK's
    refused(start, said=KEEP.format("Triangle"))               # another row's sentence
    # the tables 2.0 starts from otherwise: only Start, or R2, without a key or mouse button of its own there, with a key here, is let
    # through, each for its own cause
    for row, rule in (("Start", REPAIRED), ("R2", REPAIRED_R2)):
        a, b = next((a, b) for a, b in zip(two_0, tip) if a.before != b.before and repaired(a, b) == rule and not a.refused and not b.refused)
        assert compare([a], [b]) == ([], {(rule, a.row): 1})
        # no key and no mouse button of its own, and not 2.0's table again (that would be one edit on one table, no case of this rule)
        gone = "" if a.before[row, MOUSE] != "" else b.before["OK", MOUSE].strip("*").split(", ")[0]
        assert gone != a.before[row, MOUSE] and not menu_hand({**b.before, (row, KEY): "", (row, MOUSE): gone}, row), (row, gone)
        nearest = [(a._replace(before={**a.before, (row, KEY): "K"}), b),                                   # 2.0's table has a key: nothing to repair
                   (a, b._replace(before={**b.before, (row, KEY): "", (row, MOUSE): gone})),                  # this version's has none
                   (a._replace(before={**a.before, (row, MOUSE): "Side 2"}), b),                      # 2.0's has a mouse button of its own
                   (a, b._replace(before={**b.before, (row, MOUSE): "Side 2"})),                      # the repair gave more than the key
                   (a, b._replace(before={**b.before, ("L3", PAD): "K"})),                                    # a cell no repair touches
                   (a, b._replace(row="Up" if b.row != "Up" else "Down"))]
        other = "Start" if row == "R2" else "R2"      # the other row's cause is not this one's: another rule's name, or none
        swapped = b._replace(before={**b.before, (other, KEY): "", (other, MOUSE): ""})
        assert repaired(a, swapped) is None, (row, repaired(a, swapped))
        nearest.append((a, swapped))
        for pair in nearest:
            with pytest.raises(AssertionError, match="does not start alike"):
                compare([pair[0]], [pair[1]])
    a, b = next((a, b) for a, b in zip(two_0, tip) if a.before != b.before and repaired(a, b) == REPAIRED_R2)
    halves = 0
    for button in (b.before["L2", MOUSE] or "Middle click", "Middle click", "Side 2"):
        half = b._replace(before={**b.before, ("R2", KEY): "", ("R2", MOUSE): button, ("L2", MOUSE): button})
        if half.before == a.before:      # 2.0's own table (its R2 had the right click with L2): one edit on one table, no case of this rule
            continue
        halves += 1
        assert not menu_hand(half.before, "R2")
        with pytest.raises(AssertionError, match="does not start alike"):      # the button R2 has with L2 is not a repair
            compare([a], [half])
    assert halves >= 2, halves


SIDES = {R2_LAST: "this version", R2_HALF_ONLY: "this version", "a reset to an empty default": "this version", "Start's last key or mouse button": "this version",
         R2_WORDS: "both", "R2's half of the right click, given": "2.0", "the same refusal in the new words": "both",
         REPAIRED: "this version", REPAIRED_R2: "this version", "alike": "both"}


def test_a_refusal_that_changes_its_table_or_says_nothing_is_found(two_0, tip):
    """Planted in real records of every allowed difference (and of a refusal both versions give alike): an unrelated cell changed in the
    refused version's table, its sentence emptied, its sentence another row's. Each is reported, whatever the rule would allow."""

    def bystander(c):
        """A row the edit has nothing to do with, by a rule of this test's own: not the edited row, not L2 or R2 (the right click's pair),
        and nothing at all in the edited column. None: this record has no such row."""
        return next((row for row in LINES if row not in (c.row, "L2", "R2") and not c.before[row, c.column].strip("*")), None)

    pairs = {}
    for a, b in zip(two_0, tip):
        same = (a.refused, a.said, a.after) == (b.refused, b.said, b.after)
        rule = repaired(a, b) if a.before != b.before else "alike" if same else allowed_difference(a, b)
        if rule == REPAIRED_BOTH:      # both causes at once: too rare for a record of each kind; compare() reads it by the same lines
            continue
        if (a.refused or b.refused) and (rule not in REPAIRS.values() or (b.refused and not a.refused)) and all(bystander(c) for c in (a, b) if c.refused):
            pairs.setdefault(rule, (a, b))
    assert pairs.keys() == SIDES.keys(), pairs.keys() ^ SIDES.keys()      # the list of rules is written here, not taken from the comparison
    planted, valid = 0, collections.Counter()
    for rule, (a, b) in pairs.items():
        assert compare([a], [b])[0] == [], rule
        for version, c in (("2.0", a), ("this version", b)):
            if not c.refused:
                assert SIDES[rule] not in (version, "both"), (rule, version)
                continue
            assert SIDES[rule] in (version, "both"), (rule, version)
            cell = next(cell for cell in (("Start", PAD), ("Select", PAD)) if cell[0] != c.row and c.after[cell].strip("*"))
            other = next(row for row in ("Select", "L3") if row != c.row)
            # wrong and allowed: sentences each version does say, about a row this edit cannot be about, or in the other group's words
            by = bystander(c)
            menu = next((row for row in MENU[version] if row != c.row and (c.column == PAD or not c.before[row, c.column].strip("*"))), None)
            wrong = [(USED.format(by), f"it does not take {by}'s last")]
            if menu:
                wrong.append((KEEP.format(menu), f"the edit is not {menu}'s key or mouse cell"))
            if c.said.startswith("Give "):
                words = "gamepad button" if c.column != PAD else "key or mouse button"
                wrong.append((GIVE.format(c.row, words), f"the edit is {c.op} of {c.row} column {c.column}"))
            assert all(sentence != c.said for sentence, _ in wrong), (rule, version, c.said)
            for change, words in (({"after": {**c.after, cell: ""}}, f"{version} refuses and changes [{cell!r}]"),
                                  ({"said": ""}, f"{version} refuses with the sentence ''"),
                                  ({"said": KEEP.format(other)}, f"{version} refuses with the sentence '{other} must keep"),
                                  *(({"said": sentence}, why) for sentence, why in wrong)):
                pair = (a._replace(**change), b) if c is a else (a, b._replace(**change))
                found = compare([pair[0]], [pair[1]])[0]
                assert len(found) == 1 and words in found[0], (rule, version, change, found)
                planted += 1
                if change.get("said") in [sentence for sentence, _ in wrong]:
                    valid[rule] += 1
                    print(f"PLANTED wrong but allowed sentence / {rule} / {version} / edit {c.edit}: {found[0][:70]} ... {found[0][found[0].index(version + ' refuses'):][:230]}")
                else:
                    print(f"PLANTED {rule} / {version} / {next(iter(change))}: {found[0][:60]} ... {found[0][found[0].index(words):][:90]}")
    assert planted >= 4 * len(SIDES) and valid.keys() == SIDES.keys() and valid[REPAIRED] >= 1 and valid[REPAIRED_R2] >= 1, valid


def test_a_refusal_is_called_for_by_its_edit_and_table_and_the_nearest_is_not():
    """called_for on records written down here: each sentence with an edit and a table that call for it, then one input of its rule changed.
    The words are this test's own, so it needs no run of the program."""
    blank = {(row, column): "" for row in LINES for column in range(3)}
    usual = {**blank, ("Up", KEY): "Up*", ("Cross", KEY): "Z*", ("OK", KEY): "Z*", ("OK", MOUSE): "Left click*", ("L1", KEY): "Q*", ("L1", PAD): "L1*",
             ("L2", MOUSE): HALF, ("R2", MOUSE): HALF, ("L2", KEY): "1*", ("Circle", KEY): "K", ("Circle", PAD): "Circle*"}
    shown = {(KEY, "K"): {"K"}, (KEY, "J"): {"J"}, (PAD, "K"): {"K"}, (MOUSE, "middle"): {"Middle click"}, (KEY, "both"): {"K", "Key K"}}
    normal = {(scheme, False, "L1", KEY): {"Q"} for scheme in (0, 1)}

    def why(said, op="give", row="Up", column=KEY, given="K", scheme=1, cells=usual, version="this version"):
        return called_for(Case(0, scheme, op, row, column, given, cells, True, said, cells), version, shown, normal)

    used, keep, give = USED.format("Circle"), KEEP.format("Up"), GIVE.format("L1", "key or mouse button")
    assert why(used) is None                                                                    # Up takes K, Circle's only key
    assert "does not take" in why(used, given="J")                                              # another key
    assert "does not take" in why(used, cells={**usual, ("Circle", MOUSE): "Middle click"})     # Circle has a mouse button too
    assert "does not take" in why(used, column=PAD)                                             # the other group, where Circle has another
    assert "does not take" in why(used, op="clear")                                             # a clear takes nothing
    assert "does not take" in why(USED.format("L1"))                                            # a row the edit is not about
    assert "edited one" in why(USED.format("Up"))
    half = dict(row="L2", column=MOUSE, given="middle")
    for version in ("this version", "2.0"):      # L2's mouse cell: R2 keeps a key or a button of its own here, and for 2.0 the half was no input
        assert "does not take" in why(USED.format("R2"), **half, version=version)
        assert "does not take" in why(USED.format("R2"), **half, cells={**usual, ("R2", KEY): "2*"}, version=version)
    r2, keyed = KEEP.format("R2"), {**usual, ("R2", KEY): "J*"}
    assert why(r2, op="clear", row="R2", cells=keyed) is None                                   # the right click with L2 is not R2's own
    assert why(r2, row="Up", given="J", cells=keyed) is None                                    # Up takes J, R2's only key
    assert "takes none of its keys" in why(r2, row="Up", given="K", cells=keyed)                # another key
    assert "has a mouse button" in why(r2, op="clear", row="R2", cells={**keyed, ("R2", MOUSE): "Middle click"})
    assert why(r2, op="clear", row="R2", cells={**keyed, ("R2", MOUSE): "Left click"}) is None  # that mouse button is OK's as well
    assert why(r2, op="clear", row="R2", scheme=0, cells={**keyed, ("R2", MOUSE): "", ("L2", MOUSE): ""}) is None
    assert "has a key" in why(r2, op="clear", row="R2", column=MOUSE, cells={**keyed, ("R2", MOUSE): "Middle click"})
    assert why(r2, op="clear", row="R2", column=MOUSE, cells={**usual, ("R2", MOUSE): "Middle click"}) is None
    assert "not R2's key or mouse cell" in why(r2, op="clear", row="R2", column=PAD, cells=keyed)
    assert "no button of the menus" in why(r2, op="clear", row="R2", cells=keyed, version="2.0")
    assert why(keep, op="clear") is None                                                        # Up's only key cleared
    assert "has a mouse button" in why(keep, op="clear", cells={**usual, ("Up", MOUSE): "Middle click"})
    assert why(keep, op="clear", cells={**usual, ("Up", MOUSE): "Left click"}) is None          # that mouse button is OK's as well
    assert "has a key" in why(keep, op="clear", column=MOUSE)
    assert "not Down's key or mouse cell" in why(KEEP.format("Down"), op="clear")               # another button of the menus
    assert "not Up's key or mouse cell" in why(keep, op="clear", column=PAD)
    assert "no button of the menus" in why(KEEP.format("L1"), op="clear", row="L1")
    assert "no button of the menus" in why(KEEP.format("Start"), op="clear", row="Start", cells={**usual, ("Start", KEY): "Enter*"}, version="2.0")
    assert why(KEEP.format("Start"), op="clear", row="Start", cells={**usual, ("Start", KEY): "Enter, Keypad Enter*"}) is None
    assert why(give, op="reset", row="L1") is None
    assert "the edit is reset of L1" in why(GIVE.format("L1", "gamepad button"), op="reset", row="L1")      # the other group's words
    assert "the edit is clear of L1" in why(give, op="clear", row="L1")                         # a clear may empty its own cell
    assert "the edit is give of Up" in why(give)                                                # another row
    assert "outside the edited cell" in why(give, op="reset", row="L1", cells={**usual, ("L1", MOUSE): "Middle click"})
    assert why(give, op="reset", row="L1", version="2.0") == "2.0 has no such sentence"
    first = dict(op="reset", row="R2", column=MOUSE)
    assert why(R2_FIRST, **first) is None
    assert why(R2_FIRST, **first, scheme=0) and why(R2_FIRST, **{**first, "column": KEY}) and why(R2_FIRST, **{**first, "row": "L2"}) and why(R2_FIRST, **{**first, "op": "clear"})
    assert why(R2_FIRST, **first, version="2.0") == "no sentence of a refusal"
    assert why("", op="clear") == why("Nothing changed.", op="clear") == why("Already used by Circle.") == "no sentence of a refusal"
    # NOT SURE is a fault, never a pass: an input no allowed edit showed, one shown with two texts, a default no table showed
    for given in ("unseen", "both"):
        assert "no table of an allowed edit shows one text for the input" in why(used, given=given), given
    assert "no table of an allowed edit shows one text for the default of Up" in why(used, op="reset")


def test_the_comparison_leaves_nothing_out(two_0):
    good, both = two_0[:2000], ("2.0", "2.0")       # 2.0's edits on both sides: each refusal is read by 2.0's rules
    assert compare(good, good, both) == ([], {})
    # the same list read by this version's rules on one side is not clean: 2.0 did not count R2's half of the right click
    assert any("this version refuses with the sentence 'Used by R2" in line for line in compare(good, good)[0])
    with pytest.raises(AssertionError, match="1999 edits"):
        compare(good, good[:-1])
    other = dict(good[7].before)
    other["OK", PAD] += "x"
    with pytest.raises(AssertionError, match="edit 7 does not start alike"):
        compare(good, [*good[:7], good[7]._replace(before=other), *good[8:]], both)
    one = next(c for c in good if not c.refused)
    for change in ({"after": {**one.after, ("Start", PAD): "x"}}, {"said": "x"}):
        assert "both allow, not alike" in compare([one], [one._replace(**change)], both)[0][0]
    one = next(c for c in good if c.refused and c.row != "R2")
    assert "2.0 refuses" in compare([one], [one._replace(refused=False)], both)[0][0]
    with pytest.raises(AssertionError, match="no src/pc"):
        at_commit("0" * 40)


@pytest.mark.parametrize("args", [("ok",), ("defaults",), ("walk", 7071), ("walk", 7072)], ids=str)
@pytest.mark.parametrize("change", [None, OLD_LOST, NO_OK], ids=["right", "old-lost", "without-ok"])
def test_ok_follows_cross_again(build, tmp_path, args, change):
    p = run(build(tmp_path, 0, change), tmp_path, *args)
    print(next((x for x in p.stdout.splitlines() if x.startswith("FAIL")), p.stdout[-600:]))
    if change is None:
        passed(p)
    else:
        assert p.returncode == 1 and "FAIL" in p.stdout, p.stdout[-1000:] + p.stderr[-500:]
        assert " incomplete" not in p.stdout, p.stdout[-1000:]      # red for the wrong refusal, not for a case that never came up


def test_a_walk_that_never_came_to_a_case_is_red(build, tmp_path):
    p = run(build(tmp_path, 0, (TEST, "EVERY = 150", "EVERY = 100000")), tmp_path, "walk", 7071)      # no planned steps
    assert p.returncode == 1 and p.stdout.count("FAIL") == 1 and "walk 7071 incomplete" in p.stdout, p.stdout[-1000:] + p.stderr[-500:]


def test_a_right_click_that_is_not_both_after_the_other_scheme_is_found(build, tmp_path):
    change = (MODEL, "pc_bind_row(row) == PC_PAD_R2 && scheme_2()) continue;", "(pc_bind_row(row) & (PC_PAD_L2 | PC_PAD_R2)) && scheme_2()) continue;")
    p = run(build(tmp_path, 0, change), tmp_path, "ok")
    assert p.returncode == 1 and "right click after the other scheme: mask 0100" in p.stdout, p.stdout[-1000:]


def test_the_wrong_group_in_a_sentence_is_found(build, tmp_path):
    change = (MODEL, 'column == PC_BIND_GAMEPAD ? "gamepad button" : "key or mouse button"', '"key or mouse button"')
    for args in (("ok",), ("defaults",)):
        p = run(build(tmp_path, 0, change), tmp_path, *args)
        assert p.returncode == 1 and "Give OK another key or mouse button first." in p.stdout, p.stdout[-1000:]


def test_a_sentence_too_long_for_the_help_window_is_found(build, tmp_path):
    p = run(build(tmp_path, 0, (MODEL, '"gamepad button" : "key', '"gamepad button that nothing else needs" : "key')), tmp_path, "ok")
    assert p.returncode == 1 and "4 lines in the help window" in p.stdout, p.stdout[-1000:]
