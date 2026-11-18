"""Player config/path tests use temporary homes and synthetic text, never a disc.

The small integration tests use the user's read-only disc when a built game is available.
"""
import os
from pathlib import Path
import shlex
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build/pc/pc_game"


def run(args, **kwargs):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=30, **kwargs)


@pytest.fixture(scope="module")
def parser(tmp_path_factory):
    work = tmp_path_factory.mktemp("player-parser")
    source = work / "probe.c"
    source.write_text(r'''
#include "user_config.h"
#include <string.h>
int main(int argc, char **argv) {
    PcUserPaths paths;
    PcUserConfig config;
    char err[512];
    int i, created;
    if (pc_user_paths(&paths, err, sizeof(err)) != 0) {
        fprintf(stderr, "%s\n", err); return 2;
    }
    printf("config=%s\ndata=%s\ncard=%s\n", paths.config, paths.data, paths.card1);
    if (argc > 1 && strcmp(argv[1], "paths") == 0) return 0;
    if (pc_user_config_load(paths.config, &config, &created, err, sizeof(err)) != 0) {
        fprintf(stderr, "%s\n", err); return 2;
    }
    printf("created=%d\n", created);
    printf("disc=%s\nscale=%d\nfullscreen=%d\nlatency=%d\n", config.disc, config.scale, config.fullscreen, config.audio_latency);
    for (i = 0; i < PC_USER_BUTTONS; i++) {
        printf("key.%s=%s\npad.%s=%s\n", pc_user_button_name(i), config.keyboard[i], pc_user_button_name(i), config.gamepad[i]);
    }
    return 0;
}
''')
    program = work / "probe"
    p = run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-Isrc/pc/game", source,
             "src/pc/game/user_config.c", "src/pc/game/user_paths.c", "-o", program], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    return program


@pytest.fixture
def player_env(tmp_path):
    return {**os.environ, "HOME": str(tmp_path / "home"), "XDG_CONFIG_HOME": str(tmp_path / "config"),
            "XDG_DATA_HOME": str(tmp_path / "data"), "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}


def settings(env, text):
    path = Path(env["XDG_CONFIG_HOME"]) / "mml-pc/config.ini"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    return path


def parsed(parser, env):
    p = run([parser], env=env)
    assert p.returncode == 0, p.stderr
    return dict(line.split("=", 1) for line in p.stdout.splitlines()), p.stderr


def test_xdg_resolution_has_no_side_effects(parser, player_env, tmp_path):
    p = run([parser, "paths"], env=player_env, cwd=tmp_path)
    assert p.returncode == 0
    values = dict(line.split("=", 1) for line in p.stdout.splitlines())
    assert values == {"config": f"{tmp_path}/config/mml-pc/config.ini", "data": f"{tmp_path}/data/mml-pc",
                      "card": f"{tmp_path}/data/mml-pc/card1.mcd"}
    assert not list(tmp_path.iterdir())


@pytest.mark.parametrize("xdg", ["", "relative/path"])
def test_home_fallback_and_first_use(parser, player_env, xdg):
    player_env.update(XDG_CONFIG_HOME=xdg, XDG_DATA_HOME=xdg)
    got, warnings = parsed(parser, player_env)
    assert got["config"] == player_env["HOME"] + "/.config/mml-pc/config.ini"
    assert got["card"] == player_env["HOME"] + "/.local/share/mml-pc/card1.mcd"
    assert got["scale"] == "2" and got["fullscreen"] == got["latency"] == "0" and not warnings
    assert got["created"] == "1"
    template = Path(got["config"])
    before = template.read_bytes()
    again, _ = parsed(parser, player_env)
    assert template.read_bytes() == before and again["created"] == "0"
    assert not Path(got["card"]).exists()  # card creation belongs to the validated game startup


def test_absolute_xdg_does_not_require_home(parser, player_env):
    player_env.pop("HOME")
    assert run([parser, "paths"], env=player_env).returncode == 0


def test_missing_or_relative_home_without_xdg_is_an_error(parser, player_env):
    player_env.update(HOME="relative", XDG_CONFIG_HOME="", XDG_DATA_HOME="")
    p = run([parser], env=player_env)
    assert p.returncode == 2 and "absolute HOME" in p.stderr


def test_long_paths_fail_without_truncation(parser, player_env):
    player_env["XDG_CONFIG_HOME"] = "/" + "x" * 4095
    assert run([parser], env=player_env).returncode == 2


def test_settings_whitespace_relative_disc_and_all_buttons(parser, player_env):
    names = "select l3 r3 start up right down left l2 r2 l1 r1 triangle circle cross square".split()
    path = settings(player_env, " ; comment\r\n[game]\r\n disc = images/my disc.chd \r\nscale=8\nfullscreen=true\naudio_latency=180\n"
                    "[keyboard]\n" + "".join(f"{n}=Space\n" for n in names) +
                    "[gamepad]\n" + "".join(f"{n}=south\n" for n in names))
    got, warnings = parsed(parser, player_env)
    assert not warnings
    assert got["disc"] == str(path.parent / "images/my disc.chd")
    assert (got["scale"], got["fullscreen"], got["latency"]) == ("8", "1", "180")
    assert all(got[f"key.{n}"] == "Space" and got[f"pad.{n}"] == "south" for n in names)


@pytest.mark.parametrize("key,value,field,default", [
    ("scale", "0", "scale", "2"), ("scale", "9", "scale", "2"), ("scale", "2junk", "scale", "2"),
    ("scale", "99999999999999999999999", "scale", "2"), ("fullscreen", "yes", "fullscreen", "0"),
    ("audio_latency", "19", "latency", "0"), ("audio_latency", "181", "latency", "0"),
    ("audio_latency", "-20", "latency", "0"), ("disc", "", "disc", "")])
def test_invalid_values_warn_once_and_default(parser, player_env, key, value, field, default):
    settings(player_env, f"{key}={value}\n")
    got, warnings = parsed(parser, player_env)
    assert got[field] == default
    assert len(warnings.splitlines()) == 1 and f"invalid {key}; using default" in warnings


def test_bad_duplicate_resets_to_default(parser, player_env):
    settings(player_env, "scale=4\nscale=bad\nfullscreen=1\nfullscreen=bad\naudio_latency=20\naudio_latency=bad\n")
    got, warnings = parsed(parser, player_env)
    assert (got["scale"], got["fullscreen"], got["latency"]) == ("2", "0", "0")
    assert len(warnings.splitlines()) == 3


def test_bad_lines_and_sections_do_not_hide_following_settings(parser, player_env):
    path = settings(player_env, "")
    path.write_bytes(b"x" * 5000 + b"\nscale=3\n[unknown]\nscale=8\n[game]\nno equals\nscale=6\x00junk\nfullscreen=1\n")
    got, warnings = parsed(parser, player_env)
    assert got["scale"] == "3" and got["fullscreen"] == "1"
    assert len(warnings.splitlines()) == 5


def test_bindings_too_long_empty_and_unknown_button(parser, player_env):
    settings(player_env, "[keyboard]\ncross=\ntriangle=" + "z" * 64 + "\nwrong=Z\n[gamepad]\nl2=left_trigger\n")
    got, warnings = parsed(parser, player_env)
    assert got["key.cross"] == got["key.triangle"] == "" and got["pad.l2"] == "left_trigger"
    assert len(warnings.splitlines()) == 3


def test_parent_that_is_a_file_is_an_error(parser, player_env):
    Path(player_env["XDG_CONFIG_HOME"]).write_text("keep")
    p = run([parser], env=player_env)
    assert p.returncode == 2 and "cannot open config" in p.stderr
    assert Path(player_env["XDG_CONFIG_HOME"]).read_text() == "keep"


def test_sdl_bindings_and_fullscreen_on_dummy_driver(tmp_path):
    """Real SDL mapping calls, synthetic keys and a virtual gamepad; no physical devices or display."""
    install = ROOT / "build/pc/sdl3/install"
    if not (install / "lib/pkgconfig/sdl3.pc").is_file():
        pytest.skip("build SDL3 first")
    source = tmp_path / "sdl_probe.c"
    source.write_text(r'''
#include "video.h"
#include "pad_sdl.h"
#include <assert.h>
#include <string.h>
PcPadSource pc_pad_set_source(PcPadSource source) { (void)source; return NULL; }
static void key(SDL_Scancode sc, int down) {
    SDL_Event e; memset(&e, 0, sizeof(e));
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP; e.key.scancode = sc; e.key.down = down;
    pc_pad_sdl_handle_event(&e);
}
static bool admit(SDL_JoystickID id, void *user) { return id == *(SDL_JoystickID *)user; }
int main(void) {
    char err[256]; PcVideo *v; SDL_JoystickID id; SDL_Joystick *stick; SDL_VirtualJoystickDesc desc;
    SDL_Window **windows; SDL_Event e; int count;
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_AUTO_UPDATE_JOYSTICKS, "0");
    assert(pc_video_bind(0, PC_PAD_CROSS, "Space") == 0);
    assert(pc_video_bind(0, PC_PAD_START, "Tab") == 0);
    assert(pc_video_bind(0, PC_PAD_SQUARE, "none") == 0);
    assert(pc_video_bind(0, PC_PAD_CIRCLE, "not a key") == -1);
    assert(pc_video_bind(0, PC_PAD_CIRCLE, "Escape") == -1);
    assert(pc_video_bind(0, PC_PAD_CIRCLE, "F11") == -1);
    assert(pc_video_bind(1, PC_PAD_CROSS, "east") == 0);
    assert(pc_video_bind(1, PC_PAD_CIRCLE, "none") == 0);
    assert(pc_video_bind(1, PC_PAD_L2, "south") == 0);
    assert(pc_video_bind(1, PC_PAD_R2, "left_trigger") == 0);
    assert(pc_video_bind(1, PC_PAD_TRIANGLE, "invalid") == -1);
    pc_pad_sdl_set_admit_filter(admit, &id); id = 0;
    v = pc_video_open(2, 0, err, sizeof(err)); assert(v);
    key(SDL_SCANCODE_Z, 1); key(SDL_SCANCODE_RETURN, 1); key(SDL_SCANCODE_KP_ENTER, 1); key(SDL_SCANCODE_A, 1);
    assert(pc_pad_sdl_mask() == 0);
    key(SDL_SCANCODE_SPACE, 1); key(SDL_SCANCODE_TAB, 1); key(SDL_SCANCODE_X, 1);
    assert(pc_pad_sdl_mask() == (PC_PAD_CROSS | PC_PAD_START | PC_PAD_CIRCLE));
    memset(&e, 0, sizeof(e)); e.type = SDL_EVENT_WINDOW_FOCUS_LOST; pc_pad_sdl_handle_event(&e);
    assert(pc_pad_sdl_mask() == 0);
    memset(&desc, 0, sizeof(desc)); desc.version = sizeof(desc); desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT; desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT; desc.name = "player binding test";
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1; desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
    id = SDL_AttachVirtualJoystick(&desc); assert(id); stick = SDL_OpenJoystick(id); assert(stick);
    assert(pc_video_pump(v) == 0); assert(pc_pad_sdl_gamepad_count() == 1);
    assert(SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768));
    assert(SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768));
    assert(SDL_SetJoystickVirtualButton(stick, SDL_GAMEPAD_BUTTON_EAST, true)); SDL_UpdateJoysticks();
    assert(pc_pad_sdl_mask() == PC_PAD_CROSS);
    assert(SDL_SetJoystickVirtualButton(stick, SDL_GAMEPAD_BUTTON_EAST, false));
    assert(SDL_SetJoystickVirtualButton(stick, SDL_GAMEPAD_BUTTON_SOUTH, true)); SDL_UpdateJoysticks();
    assert(pc_pad_sdl_mask() == PC_PAD_L2);
    assert(SDL_SetJoystickVirtualButton(stick, SDL_GAMEPAD_BUTTON_SOUTH, false));
    assert(SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 32767)); SDL_UpdateJoysticks();
    assert(pc_pad_sdl_mask() == PC_PAD_R2);
    windows = SDL_GetWindows(&count); assert(windows && count == 1);
    assert(pc_video_set_fullscreen(v, 1, err, sizeof(err)) == 0);
    assert(SDL_GetWindowFlags(windows[0]) & SDL_WINDOW_FULLSCREEN);
    memset(&e, 0, sizeof(e)); e.type = SDL_EVENT_KEY_DOWN; e.key.scancode = SDL_SCANCODE_F11;
    assert(SDL_PushEvent(&e)); assert(pc_video_pump(v) == 0);
    assert(!(SDL_GetWindowFlags(windows[0]) & SDL_WINDOW_FULLSCREEN));
    e.key.repeat = true; assert(SDL_PushEvent(&e)); assert(pc_video_pump(v) == 0);
    assert(!(SDL_GetWindowFlags(windows[0]) & SDL_WINDOW_FULLSCREEN));
    e.key.repeat = false; assert(SDL_PushEvent(&e)); assert(pc_video_pump(v) == 0);
    assert(SDL_GetWindowFlags(windows[0]) & SDL_WINDOW_FULLSCREEN);
    SDL_free(windows); SDL_CloseJoystick(stick); assert(SDL_DetachVirtualJoystick(id)); pc_video_close(v);
    return 0;
}
''')
    env = {**os.environ, "PKG_CONFIG_PATH": str(install / "lib/pkgconfig")}
    flags = run(["pkg-config", "--static", "--libs", "sdl3"], env=env)
    assert flags.returncode == 0, flags.stderr
    program = tmp_path / "sdl_probe"
    p = run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude",
             "-Isrc/pc/runtime", "-Isrc/pc/sdl", f"-I{install}/include", source, "src/pc/sdl/video.c", "src/pc/sdl/pad_sdl.c",
             "-o", program, *shlex.split(flags.stdout)], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    p = run([program], cwd=tmp_path)
    assert p.returncode == 0, p.stderr


@pytest.mark.skipif(not PROGRAM.is_file(), reason="build pc_game first")
def test_no_argument_first_run_names_config_and_disc_flags(player_env, tmp_path):
    p = run([PROGRAM], cwd=tmp_path, env=player_env)
    path = Path(player_env["XDG_CONFIG_HOME"]) / "mml-pc/config.ini"
    assert p.returncode == 2 and str(path) in p.stderr and "--chd FILE" in p.stderr and "--cue FILE" in p.stderr
    assert len(p.stderr.splitlines()) == 1 and path.is_file()
    assert f"created player settings {path}." in p.stderr and f" {ROOT}/docs/playing.md." in p.stderr
    assert not Path(player_env["XDG_DATA_HOME"]).exists()
    p = run([PROGRAM], cwd=tmp_path, env=player_env)  # a later run without a disc says so; nothing is rewritten
    assert p.returncode == 2 and len(p.stderr.splitlines()) == 1 and f"no disc is set in {path}." in p.stderr


def test_first_run_line_compiles_with_a_percent_in_the_root(tmp_path):
    """The guide path is an fprintf argument, not part of the format: a clone under `mml%s` still builds under -Werror."""
    ninja = ROOT / "build/pc/build.ninja"
    if not ninja.is_file():
        pytest.skip("configure the PC build first")
    cmd = subprocess.run(["ninja", "-f", str(ninja), "-t", "commands", "build/pc/obj/src/pc/game/pc_main.o"], cwd=ROOT,
                         capture_output=True, text=True, check=True).stdout.splitlines()[-1]
    words = shlex.split(cmd)
    root = tmp_path / "mml%s%d%n"
    words = [f'-DPC_REPO_ROOT="{root}"' if w.startswith("-DPC_REPO_ROOT=") else w for w in words]
    i = words.index("-o")
    del words[i:i + 2]
    words = [w for w in words if w not in ("-MMD",)]
    i = words.index("-MF")
    del words[i:i + 2]
    assert any(w == f'-DPC_REPO_ROOT="{root}"' for w in words)
    p = subprocess.run([*words, "-fsyntax-only"], cwd=ROOT, capture_output=True, text=True)
    assert p.returncode == 0, p.stderr[-2000:]


@pytest.fixture
def disc():
    path = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
    if not PROGRAM.is_file() or not path.is_file():
        pytest.skip("built game and user's read-only CHD needed")
    return path


def test_headless_player_from_temp_cwd(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\nscale=3\nfullscreen=true\naudio_latency=20\n")
    p = run([PROGRAM, "--play", "--headless", "--frames", "2"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert "frames 2 reached" in p.stdout
    card = Path(player_env["XDG_DATA_HOME"]) / "mml-pc/card1.mcd"
    assert card.stat().st_size == 131072
    assert not (Path(player_env["XDG_DATA_HOME"]) / "mml-port").exists()


def test_no_arguments_with_disc_opens_window(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\n")
    player_env["SDL_VIDEO_DRIVER"] = "mml-test-no-such-driver"
    p = run([PROGRAM], cwd=tmp_path, env=player_env)
    assert p.returncode == 2 and "SDL_Init" in p.stderr


def test_window_player_settings_and_invalid_bindings(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\nscale=3\nfullscreen=true\naudio_latency=20\n"
                        "[keyboard]\ncross=not-a-key\n[gamepad]\ncross=not-a-button\n")
    p = run([PROGRAM, "--play", "--frames", "2", "--card1-scratch", "--no-audio", "--scale", "1"],
            cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert p.stderr.count("using default") == 2
    assert "invalid keyboard.cross" in p.stderr and "invalid gamepad.cross" in p.stderr
    assert "frames 2 reached" in p.stdout


def test_explicit_disc_overrides_config_and_scratch_makes_no_data(disc, player_env, tmp_path):
    settings(player_env, "disc=/missing/disc.chd\n")
    p = run([PROGRAM, "--play", "--headless", "--chd", disc, "--frames", "1", "--card1-scratch"],
            cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert not Path(player_env["XDG_DATA_HOME"]).exists()


def test_developer_mode_ignores_player_config(disc, player_env, tmp_path):
    settings(player_env, "disc=/missing/disc.chd\nscale=8\nfullscreen=true\naudio_latency=180\n")
    p = run([PROGRAM, "--chd", disc, "--frames", "1"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert (Path(player_env["XDG_DATA_HOME"]) / "mml-port/cards/card1.mcd").stat().st_size == 131072
    assert not (Path(player_env["XDG_DATA_HOME"]) / "mml-pc").exists()
