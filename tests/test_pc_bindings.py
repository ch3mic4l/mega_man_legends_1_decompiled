"""The key bindings page's model (src/pc/features/options/bindings.c) through the real input layer: tests/pc_bindings.c has the definition."""
import os
import shlex
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
INSTALL = ROOT / "build/pc/sdl3/install"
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
    (MODEL, "            snprintf(kept, PC_USER_BINDING_MAX, \"%s\", name);\n            dirty = 1;", "            dirty = 1;"),
], ids=["let-go", "gamepad-gate", "waits-for-release", "five-seconds", "guide-twice", "wheel-flick", "shared-with-ok", "focus", "pump", "never-lose", "swap", "saving"])
def test_a_broken_rule_is_found(tmp_path, source, old, new):
    program = build(tmp_path, 1, (source, old, new))
    runs = [run(program, tmp_path / str(i), *args) for i, args in enumerate([("cases",), ("random", 1, 300), ("random", 2, 300)])
            if (tmp_path / str(i)).mkdir() is None]
    assert any(p.returncode == 1 and "FAIL" in p.stdout for p in runs), [p.stdout[-300:] + p.stderr[-300:] for p in runs]
