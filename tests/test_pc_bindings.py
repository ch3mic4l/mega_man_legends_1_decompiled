"""The key bindings page's model (src/pc/features/options/bindings.c) through the real input layer: tests/pc_bindings.c has the definition."""
import collections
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


TEST = "tests/pc_bindings.c"


def build(work, later, change=None):
    """The program; `change` = (source, old, new) builds it with that text changed, (source, None, text) with another text for the file."""
    env = {**os.environ, "PKG_CONFIG_PATH": str(INSTALL / "lib/pkgconfig")}
    libs = shlex.split(subprocess.run(["pkg-config", "--static", "--libs", "sdl3"], env=env, capture_output=True, text=True, check=True).stdout)
    sources = [str(ROOT / s) for s in (TEST, *SOURCES)]
    extra = []
    if change:
        source, old, new = change
        text = (ROOT / source).read_text()
        assert old is None or text.count(old) == 1, f"{source}: {old!r} is there {text.count(old)} times"
        changed = work / Path(source).name
        changed.write_text(new if old is None else text.replace(old, new))
        sources[(TEST, *SOURCES).index(source)] = str(changed)
        extra = [f"-I{(ROOT / source).parent}", "-Wno-error"]
    program = work / f"bindings{later}"
    p = subprocess.run(["gcc", "-std=gnu17", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        "-DVERSION_PC", "-DNON_MATCHING", f"-DPC_OPTION_LATER={later}", *extra, "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/sdl",
                        "-Isrc/pc/game", "-Isrc/pc/features/options", f"-I{INSTALL}/include", *sources,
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
    ("[keyboard]\nstart=none\n", {"keyboard.Start": "Return, Keypad Enter"}, ["start has no key or mouse button of its own; using the default key"]),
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


def one_edit(program, home, count=CASES):
    p = run(program, home, "compare", SEED, count)
    out = []
    for line in passed(p).splitlines():
        if line.startswith("CASE\x1f"):
            n, scheme, op, row, column, given, before, refused, said, after = line.split("\x1f")[1:]
            assert refused in ("refused", "allowed") and int(n) == len(out), line
            out.append(Case(int(n), int(scheme), op, row, int(column), given, table(before), refused == "refused", said, table(after)))
    assert len(out) == count, f"{len(out)} of {count} edits"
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
    return bool(cells[row, KEY].strip("*")) or bool(mouse) and mouse not in cells["OK", MOUSE].strip("*").split(", ")


MENU = {"2.0": ("Up", "Down", "Cross", "Triangle"), "this version": ("Up", "Down", "Cross", "Triangle", "Start")}
USED, GIVE, KEEP = "Used by {0}, which has no other. Change {0} first.", "Give {0} another {1} first.", "{0} must keep a key or mouse button of its own."
R2_FIRST = "Reset L2 first to give R2 the right button."


def refusal_faults(c, version):
    """What is wrong with a refused edit by itself, whatever the other version did: it leaves its whole table as it was, and it says why in
    one of its version's sentences about a row that sentence may name. Read before any allowed difference."""
    if not c.refused:
        return []
    out = []
    cells = sorted(cell for cell in c.before.keys() | c.after.keys() if c.before.get(cell) != c.after.get(cell))
    if cells:
        out.append(f"{version} refuses and changes {cells}")
    said = [USED.format(row) for row in LINES] + [KEEP.format(row) for row in MENU[version]]
    if version != "2.0":
        said.append(R2_FIRST if (c.scheme, c.row, c.column) == (1, "R2", MOUSE) else
                    GIVE.format(c.row, "gamepad button" if c.column == PAD else "key or mouse button"))
    if c.said not in said:
        out.append(f"{version} refuses with the sentence {c.said!r}")
    return out


def allowed_difference(two, tip):
    """The rule for an edit the two versions answer differently, from the table before it and the ones after it; None: no rule."""
    if two.refused and tip.refused:
        # not a difference in what is refused: the edited row's own last input, in the words 2.0 had for the four menu buttons only
        words = (f"{two.row} must keep a key or mouse button of its own.", f"Give {two.row} another key or mouse button first.")
        return "the same refusal in the new words" if (two.said, tip.said) == words and two.after == tip.after == two.before else None
    if not tip.refused and (two.scheme, two.op, two.row, two.column, two.input) == (1, "give", "R2", MOUSE, "right") and \
            two.before["L2", MOUSE] == "Right button*" and tip.after == {**two.before, ("R2", MOUSE): "Right button*"}:
        # 2.0 takes the button from L2, or refuses when L2 has no other
        return "R2's half of the right click, given" if not two.refused or two.said == USED.format("L2") else None
    if two.refused == tip.refused:
        return None
    after = tip.after if two.refused else two.after
    lost = {row: groups(two.before, row) - groups(after, row, True) for row in LINES}
    own = "pad" if two.column == PAD else "hand"
    if two.refused:
        # 2.0 did not count the half: another row takes R2's last key, and R2 still has the right button with L2
        half = all(cells[row, MOUSE] == "Right button*" for cells in (two.before, after) for row in ("L2", "R2"))
        if two.scheme and two.column == KEY and two.row != "R2" and half and two.before["R2", KEY].strip("*") and not after["R2", KEY] and not any(lost.values()) and \
                two.said == USED.format("R2"):
            return "R2's half of the right click, still there"
        return None
    if tip.said == KEEP.format("Start"):
        # 2.0 let Start lose its last key or mouse button of its own: no way past the title or into the START menu without a gamepad
        return "Start's last key or mouse button" if menu_hand(two.before, "Start") and not menu_hand(two.after, "Start") else None
    if two.scheme and two.column == MOUSE and two.row != "R2" and two.before["L2", MOUSE] == two.before["R2", MOUSE] == "Right button*" and lost["R2"] and \
            tip.said == USED.format("R2"):
        return "R2's half of the right click"
    if two.op in ("reset", "put_back") and two.after[two.row, two.column] == "*" and own in lost[two.row] and \
            tip.said == (R2_FIRST if (two.scheme, two.row, two.column) == (1, "R2", MOUSE) else
                         GIVE.format(two.row, "gamepad button" if two.column == PAD else "key or mouse button")):
        return "a reset to an empty default"
    return None


REPAIRED = "Start without a key in the settings file, repaired when read (not compared)"


def compare(two, tip):
    """(what no rule explains, how often each rule was needed)"""
    assert len(two) == len(tip) > 0, f"{len(two)} and {len(tip)} edits"
    found, rules = [], collections.Counter()
    for a, b in zip(two, tip):
        faults = refusal_faults(a, "2.0") + refusal_faults(b, "this version")      # first: no rule below excuses one
        about = f"edit {a.edit} scheme {a.scheme} {a.op} {a.row} column {a.column} {a.input}"
        if a.before != b.before:
            # the one table 2.0 could start from and this version cannot: Start without a key or mouse button of its own (repaired when read).
            # The two edits are then not one edit: nothing of them is compared, and the case is counted.
            assert a[:6] == b[:6] and not menu_hand(a.before, "Start") and menu_hand(b.before, "Start"), \
                f"edit {a.edit} does not start alike: {a[:7]} {b[:7]}"
            if faults:
                found.append(f"not compared, a refusal at fault: {about}: {'; '.join(faults)}")
            else:
                rules[REPAIRED, a.row] += 1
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
def two_0(tmp_path_factory):
    work = tmp_path_factory.mktemp("two_0")
    return one_edit(build(work, 0, (MODEL, None, at_commit(TWO_0))), work)


def test_one_edit_is_refused_as_2_0_refuses_it(programs, two_0, tmp_path):
    tip = one_edit(programs[0], tmp_path)
    found, rules = compare(two_0, tip)
    seen = collections.Counter((c.scheme, c.op, c.refused) for c in tip)
    print(f"edits {len(tip)} refused by 2.0 {sum(c.refused for c in two_0)} here {sum(c.refused for c in tip)} unexplained {len(found)}")
    for (rule, row), n in sorted(rules.items()):
        print(f"allowed difference: {rule}: {row} {n}")
    assert not found, "\n".join(found[:20])
    for scheme in (0, 1):
        for op in ("clear", "reset", "give", "take", "put_back"):
            assert seen[scheme, op, False] > 400 and (seen[scheme, op, True] or op == "put_back"), (scheme, op, seen)
    assert {rule for rule, _ in rules} == {"R2's half of the right click", "R2's half of the right click, still there", "R2's half of the right click, given",
                                           "a reset to an empty default", "the same refusal in the new words", "Start's last key or mouse button", REPAIRED}, rules
    assert sum(n for (rule, _), n in rules.items() if rule == REPAIRED) < len(tip) // 5, "too few edits were compared"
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
def test_a_wrong_refusal_is_found_by_the_comparison(two_0, tmp_path, change, said):
    found, _ = compare(two_0, one_edit(build(tmp_path, 0, change), tmp_path))
    found = [f for f in found if f.startswith(said)]
    assert found
    print(len(found), found[0])


def test_the_nearest_to_each_allowed_difference_is_found(two_0, programs, tmp_path):
    """Each input a rule reads, changed so that the rule no longer calls for the difference."""
    tip = one_edit(programs[0], tmp_path)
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
    half, still, empty = "R2's half of the right click", "R2's half of the right click, still there", "a reset to an empty default"
    refused(half, scheme=0)
    refused(half, column=KEY)
    refused(half, row="R2")
    refused(half, ("after", "R2", KEY), "K")                   # R2 has a key left
    refused(half, ("before", "R2", MOUSE), "Right button")     # the button is R2's own
    refused(still, scheme=0)
    refused(still, column=PAD)
    refused(still, row="R2")
    refused(still, ("after", "R2", MOUSE), "")                 # the half is gone
    refused(still, ("after", "L2", MOUSE), "Middle button")
    refused(still, ("before", "R2", MOUSE), "Right button")
    refused(still, ("after", "R2", KEY), "K")
    last = next(row for row in LINES if "pad" in groups(pairs[still][0].before, row))
    refused(still, ("after", last, PAD), "")                   # another row loses its last
    given = "R2's half of the right click, given"
    refused(given, scheme=0)
    refused(given, op="take")
    refused(given, row="L2")
    refused(given, column=PAD)
    refused(given, input="left")
    refused(given, ("before", "L2", MOUSE), "Right button")    # the button is L2's own
    refused(given, ("after", "R2", MOUSE), "Right button")
    refused(given, ("after", "L2", MOUSE), "")                 # L2 loses it
    refused(given, ("after", "Up", KEY), "")
    # both allow, and both refuse: another table or another sentence
    a, b = next((a, b) for a, b in zip(two_0, tip) if a.before == b.before and not a.refused and not b.refused and a.after != b.after)
    assert allowed_difference(a, b) == given and len(compare([a], [b._replace(after=a.after)])[0]) == 1
    a, b = next((a, b) for a, b in zip(two_0, tip) if a.before == b.before and a.refused and b.refused and a.said != b.said)
    assert allowed_difference(a, b)
    other = {**b.after, ("Up", KEY): "K"}
    for x, y in ((a, b._replace(said="Give Start another key or mouse button first.")), (a._replace(row="Start"), b._replace(row="Start")),
                 (a, b._replace(after=other)), (a._replace(after=other), b._replace(after=other))):
        assert "both refuse, not alike" in compare([x], [y])[0][0]
    row, column = pairs[empty][0].row, pairs[empty][0].column
    refused(empty, op="give")
    refused(empty, ("after", row, column), "K*")               # the default is not empty
    if column != PAD:
        refused(empty, ("after", row, KEY if column == MOUSE else MOUSE), "K")      # the row has another input
    start = "Start's last key or mouse button"
    refused(start, ("after", "Start", KEY), "K")               # Start has a key left
    refused(start, ("after", "Start", MOUSE), "Side button 1")  # or a mouse button that is not OK's
    refused(start, said=KEEP.format("Triangle"))               # another row's sentence
    # the tables 2.0 starts from otherwise: only Start without a key or mouse button of its own there, with one here, is let through
    a, b = next((a, b) for a, b in zip(two_0, tip) if a.before != b.before)
    assert compare([a], [b]) == ([], {(REPAIRED, a.row): 1})
    for x, y in ((a._replace(before={**a.before, ("Start", KEY): "K"}), b), (a, b._replace(before={**b.before, ("Start", KEY): "", ("Start", MOUSE): ""})),
                 (a, b._replace(row="Up" if b.row != "Up" else "Down"))):
        with pytest.raises(AssertionError, match="does not start alike"):
            compare([x], [y])


SIDES = {"R2's half of the right click": "this version", "a reset to an empty default": "this version", "Start's last key or mouse button": "this version",
         "R2's half of the right click, still there": "2.0", "R2's half of the right click, given": "2.0", "the same refusal in the new words": "both",
         REPAIRED: "this version", "alike": "both"}


def test_a_refusal_that_changes_its_table_or_says_nothing_is_found(two_0, programs, tmp_path):
    """Planted in real records of every allowed difference (and of a refusal both versions give alike): an unrelated cell changed in the
    refused version's table, its sentence emptied, its sentence another row's. Each is reported, whatever the rule would allow."""
    tip = one_edit(programs[0], tmp_path)
    pairs = {}
    for a, b in zip(two_0, tip):
        same = (a.refused, a.said, a.after) == (b.refused, b.said, b.after)
        rule = REPAIRED if a.before != b.before else "alike" if same else allowed_difference(a, b)
        if (a.refused or b.refused) and (rule != REPAIRED or (b.refused and not a.refused)):
            pairs.setdefault(rule, (a, b))
    assert pairs.keys() == SIDES.keys(), pairs.keys() ^ SIDES.keys()      # the list of rules is written here, not taken from the comparison
    planted = 0
    for rule, (a, b) in pairs.items():
        assert compare([a], [b])[0] == [], rule
        for version, c in (("2.0", a), ("this version", b)):
            if not c.refused:
                assert SIDES[rule] not in (version, "both"), (rule, version)
                continue
            assert SIDES[rule] in (version, "both"), (rule, version)
            cell = next(cell for cell in (("Start", PAD), ("Select", PAD)) if cell[0] != c.row and c.after[cell].strip("*"))
            other = next(row for row in ("Select", "L3") if row != c.row)
            for change, words in (({"after": {**c.after, cell: ""}}, f"{version} refuses and changes [{cell!r}]"),
                                  ({"said": ""}, f"{version} refuses with the sentence ''"),
                                  ({"said": KEEP.format(other)}, f"{version} refuses with the sentence '{other} must keep")):
                pair = (a._replace(**change), b) if c is a else (a, b._replace(**change))
                found = compare([pair[0]], [pair[1]])[0]
                assert len(found) == 1 and words in found[0], (rule, version, change.keys(), found)
                planted += 1
                print(f"PLANTED {rule} / {version} / {next(iter(change))}: {found[0][:60]} ... {found[0][found[0].index(words):][:90]}")
    assert planted >= 3 * len(SIDES)


def test_the_comparison_leaves_nothing_out(two_0):
    good = two_0[:2000]
    assert compare(good, good) == ([], {})
    with pytest.raises(AssertionError, match="1999 edits"):
        compare(good, good[:-1])
    other = dict(good[7].before)
    other["OK", PAD] += "x"
    with pytest.raises(AssertionError, match="edit 7 does not start alike"):
        compare(good, [*good[:7], good[7]._replace(before=other), *good[8:]])
    one = next(c for c in good if not c.refused)
    for change in ({"after": {**one.after, ("Start", PAD): "x"}}, {"said": "x"}):
        assert "both allow, not alike" in compare([one], [one._replace(**change)])[0][0]
    one = next(c for c in good if c.refused and c.row != "R2")
    assert "2.0 refuses" in compare([one], [one._replace(refused=False)])[0][0]
    with pytest.raises(AssertionError, match="no src/pc"):
        at_commit("0" * 40)


@pytest.mark.parametrize("args", [("ok",), ("defaults",), ("walk", 7071), ("walk", 7072)], ids=str)
@pytest.mark.parametrize("change", [None, OLD_LOST, NO_OK], ids=["right", "old-lost", "without-ok"])
def test_ok_follows_cross_again(tmp_path, args, change):
    p = run(build(tmp_path, 0, change), tmp_path, *args)
    print(next((x for x in p.stdout.splitlines() if x.startswith("FAIL")), p.stdout[-600:]))
    if change is None:
        passed(p)
    else:
        assert p.returncode == 1 and "FAIL" in p.stdout, p.stdout[-1000:] + p.stderr[-500:]
        assert " incomplete" not in p.stdout, p.stdout[-1000:]      # red for the wrong refusal, not for a case that never came up


def test_a_walk_that_never_came_to_a_case_is_red(tmp_path):
    p = run(build(tmp_path, 0, (TEST, "EVERY = 150", "EVERY = 100000")), tmp_path, "walk", 7071)      # no planned steps
    assert p.returncode == 1 and p.stdout.count("FAIL") == 1 and "walk 7071 incomplete" in p.stdout, p.stdout[-1000:] + p.stderr[-500:]


def test_a_right_click_that_is_not_both_after_the_other_scheme_is_found(tmp_path):
    change = (MODEL, "pc_bind_row(row) == PC_PAD_R2 && scheme_2()) continue;", "(pc_bind_row(row) & (PC_PAD_L2 | PC_PAD_R2)) && scheme_2()) continue;")
    p = run(build(tmp_path, 0, change), tmp_path, "ok")
    assert p.returncode == 1 and "right click after the other scheme: mask 0100" in p.stdout, p.stdout[-1000:]


def test_the_wrong_group_in_a_sentence_is_found(tmp_path):
    change = (MODEL, 'column == PC_BIND_GAMEPAD ? "gamepad button" : "key or mouse button"', '"key or mouse button"')
    for args in (("ok",), ("defaults",)):
        p = run(build(tmp_path, 0, change), tmp_path, *args)
        assert p.returncode == 1 and "Give OK another key or mouse button first." in p.stdout, p.stdout[-1000:]


def test_a_sentence_too_long_for_the_help_window_is_found(tmp_path):
    p = run(build(tmp_path, 0, (MODEL, '"gamepad button" : "key', '"gamepad button that nothing else needs" : "key')), tmp_path, "ok")
    assert p.returncode == 1 and "4 lines in the help window" in p.stdout, p.stdout[-1000:]
