"""Player config/path tests use temporary homes and synthetic text, never a disc.

The small integration tests use the user's read-only disc when a built game is available.
"""
import errno
import gzip
import os
from pathlib import Path
import shlex
import re
import struct
import subprocess
import tempfile
import time

import pytest

from test_chd_input import frames as pbp_frames, pbp_image

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build/pc/pc_game"
LAUNCHER_DEMO = ROOT / "build/pc/pc_launcher_demo"
CHD = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"


def run(args, timeout=30, **kwargs):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=timeout, **kwargs)


@pytest.mark.skipif(not LAUNCHER_DEMO.is_file(), reason="build pc_launcher_demo first")
def test_launcher_demo_warns_about_invalid_scale(tmp_path):
    # it draws every page: 5.9 s on a free computer, 11.7 and 14.7 s in two test jobs, more than 30 s on a full one
    p = run([LAUNCHER_DEMO, "--test"], timeout=180, env={**os.environ, "TMPDIR": str(tmp_path)})
    assert p.returncode == 0, p.stdout + p.stderr
    prefix = f"pc_game: config {tmp_path}/launcher-"
    suffix = "/settings.ini:3: invalid scale; using default"
    assert any(line.startswith(prefix) and line.endswith(suffix) for line in p.stderr.splitlines()), p.stderr


@pytest.fixture(scope="module")
def parser(tmp_path_factory):
    return build_parser(tmp_path_factory, False)


def build_parser(tmp_path_factory, windows):
    work = tmp_path_factory.mktemp("player-parser")
    source = work / "probe.c"
    source.write_text(r'''
#include "user_config.h"
#include <signal.h>
#include <string.h>
#include <sys/resource.h>

int pc_user_renderer_available(const char *name) {
    return strcmp(name, "auto") == 0 || strcmp(name, "software") == 0;
}

int main(int argc, char **argv) {
    PcUserPaths paths;
    PcUserConfig config;
    char err[512];
    int i, created;
    if (pc_user_paths(&paths, err, sizeof(err)) != 0) {
        fprintf(stderr, "%s\n", err); return 2;
    }
    printf("config=%s\ndata=%s\ncard=%s\ncard2_default=%s\n", paths.config, paths.data, paths.card1, paths.card2);
    if (argc > 1 && strcmp(argv[1], "paths") == 0) return 0;
    if (pc_user_config_load(paths.config, &config, &created, err, sizeof(err)) != 0) {
        fprintf(stderr, "%s\n", err); return 2;
    }
    if (argc > 1) {
        if (strcmp(argv[1], "edit") == 0 || strcmp(argv[1], "fail") == 0) {
            config.volume = 37;
            config.mute = 1;
            strcpy(config.renderer, "software");
            config.filter = PC_USER_FILTER_LINEAR;
            config.fit = PC_USER_FIT_INTEGER;
            config.card2 = 1;
            config.skip = 1;
            strcpy(config.card1, argv[2]);
            strcpy(config.card2_path, argv[3]);
            strcpy(config.disc, argv[4]);
        }
        if (strcmp(argv[1], "fail") == 0) {
            const struct rlimit limit = {8, 8};
            if (signal(SIGXFSZ, SIG_IGN) == SIG_ERR || setrlimit(RLIMIT_FSIZE, &limit) != 0) return 3;
        }
        if (strcmp(argv[1], "look") == 0) {
            config.mouse_sensitivity = 250;
            config.stick_invert_y = 1;
            strcpy(config.mouse[15], "left");
            strcpy(config.mouse_ok, "x1");
            strcpy(config.keyboard_ok, "Space");
        }
        if (strcmp(argv[1], "recent") == 0) {
            for (i = 2; i < argc; i++) pc_user_config_add_recent(&config, argv[i]);
        }
        if (pc_user_config_save(paths.config, &config, err, sizeof(err)) != 0) {
            fprintf(stderr, "%s\n", err); return 4;
        }
    }
    printf("created=%d\n", created);
    printf("disc=%s\nscale=%d\nfullscreen=%d\nlatency=%d\n", config.disc, config.scale, config.fullscreen, config.audio_latency);
    printf("monitor=%d\nfilter=%d\nfit=%d\nrenderer=%s\nvolume=%d\nmute=%d\n",
           config.monitor, config.filter, config.fit, config.renderer, config.volume, config.mute);
    printf("card1=%s\ncard2=%d\ncard2_path=%s\nskip=%d\n", config.card1, config.card2, config.card2_path, config.skip);
    for (i = 0; i < PC_USER_RECENT_MAX; i++) printf("recent%d=%s\n", i + 1, config.recent[i]);
    for (i = 0; i < PC_USER_BUTTONS; i++) {
        printf("key.%s=%s\npad.%s=%s\n", pc_user_button_name(i), config.keyboard[i], pc_user_button_name(i), config.gamepad[i]);
        printf("mouse.%s=%s\n", pc_user_button_name(i), config.mouse[i]);
    }
    printf("key.ok=%s\npad.ok=%s\nmouse.ok=%s\n", config.keyboard_ok, config.gamepad_ok, config.mouse_ok);
    printf("sensitivity=%d\ninvert_y=%d\nstick_sensitivity=%d\nstick_invert_y=%d\n",
           config.mouse_sensitivity, config.mouse_invert_y, config.stick_sensitivity, config.stick_invert_y);
    return 0;
}
''')
    program = work / "probe"
    # Keep the host filesystem adapter, switching only the INI reader to Windows rules.
    flags = ["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-Isrc/pc/game"]
    obj = work / "config.o"
    p = run(flags + (["-D_WIN32"] if windows else []) +
            ["-c", "src/pc/game/user_config.c", "-o", obj], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    if windows:
        (work / "stub.c").write_text(OLD_PATH_STUB)
        obj = [obj, "-DPC_OLD_PATH_TEST", work / "stub.c"]
    else:
        obj = [obj]
    p = run(flags + [source, *obj, "src/pc/game/user_paths.c", "src/pc/features/options/option_table.c",
                     "-o", program], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    return program


@pytest.fixture
def player_env(tmp_path):
    return {**os.environ, "HOME": str(tmp_path / "home"), "XDG_CONFIG_HOME": str(tmp_path / "config"),
            "XDG_DATA_HOME": str(tmp_path / "data"), "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}


def settings(env, text):
    path = Path(env["XDG_CONFIG_HOME"]) / "mml-pc/config-2.0.ini"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    return path


def parsed(parser, env):
    p = run([parser], env=env)
    assert p.returncode == 0, p.stderr
    return dict(line.split("=", 1) for line in p.stdout.splitlines()), p.stderr


def test_drive_relative_config(tmp_path_factory, player_env, parser):
    windows = build_parser(tmp_path_factory, True)
    player_env = {**player_env, "OLD_PAGE": "65001"}
    for section, key, value in [("cards", "card1", "D:my.mcd"), ("cards", "card2_path", '"d:two.mcd"'),
                                ("game", "disc", "D:disc.cue"), ("cards", "card1", "D:")]:
        settings(player_env, f"[{section}]\n{key}={value}\n")
        p = run([windows], env=player_env)
        assert p.returncode == 0 and f"{key} needs a drive and a folder" in p.stderr    # the launcher can open
        assert "using default" not in p.stderr
        assert dict(line.split("=", 1) for line in p.stdout.splitlines())[key] == value.strip('"')    # shown for repair
        assert parsed(parser, player_env)[0][key].endswith("/" + value.strip('"'))
    settings(player_env, "[cards]\ncard1=D:/Games/one.mcd\n")
    assert parsed(windows, player_env)[0]["card1"].endswith("D:/Games/one.mcd")


def test_xdg_resolution_has_no_side_effects(parser, player_env, tmp_path):
    p = run([parser, "paths"], env=player_env, cwd=tmp_path)
    assert p.returncode == 0
    values = dict(line.split("=", 1) for line in p.stdout.splitlines())
    assert values == {"config": f"{tmp_path}/config/mml-pc/config-2.0.ini", "data": f"{tmp_path}/data/mml-pc",
                      "card": f"{tmp_path}/data/mml-pc/card1.mcd", "card2_default": f"{tmp_path}/data/mml-pc/card2.mcd"}
    assert not list(tmp_path.iterdir())


@pytest.mark.parametrize("xdg", ["", "relative/path"])
def test_home_fallback_and_first_use(parser, player_env, xdg):
    player_env.update(XDG_CONFIG_HOME=xdg, XDG_DATA_HOME=xdg)
    got, warnings = parsed(parser, player_env)
    assert got["config"] == player_env["HOME"] + "/.config/mml-pc/config-2.0.ini"
    assert got["card"] == player_env["HOME"] + "/.local/share/mml-pc/card1.mcd"
    assert got["scale"] == "2" and got["fullscreen"] == got["latency"] == "0" and not warnings
    assert got["monitor"] == got["filter"] == got["fit"] == got["mute"] == got["card2"] == got["skip"] == "0"
    assert got["volume"] == "100" and got["renderer"] == "auto"
    assert got["card1"] == got["card2_path"] == ""
    assert all(got[f"recent{i}"] == "" for i in range(1, 9))
    assert got["created"] == "1"
    template = Path(got["config"])
    before = template.read_bytes()
    assert run([parser, "save"], env=player_env).returncode == 0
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


OLD_CONFIG = """# Mega Man Legends PC player settings; see docs/playing.md
[game]
disc=/games/mml.chd
scale=3
fullscreen=true

[keyboard]
cross=Space

[gamepad]
cross=east

[launcher]
skip=1
"""


def test_a_1_0_config_loads_with_the_input_defaults_and_is_not_rewritten(parser, player_env):
    path = settings(player_env, OLD_CONFIG)
    got, warnings = parsed(parser, player_env)
    assert not warnings
    assert (got["disc"], got["scale"], got["fullscreen"], got["skip"]) == ("/games/mml.chd", "3", "1", "1")
    assert (got["key.cross"], got["pad.cross"]) == ("Space", "east")
    assert all(value == "" for key, value in got.items() if key.startswith("mouse.") or key.endswith(".ok"))
    assert (got["sensitivity"], got["invert_y"], got["stick_sensitivity"], got["stick_invert_y"]) == ("100", "0", "100", "0")
    p = run([parser, "save"], env=player_env)
    assert p.returncode == 0, p.stderr
    assert path.read_text() == OLD_CONFIG


def test_input_settings_load_and_save(parser, player_env):
    path = settings(player_env, "[mouse]\nsquare=left\nl1=wheel_up\nok=middle\nsensitivity=10\ninvert_y=1\n"
                    "[gamepad]\nok=south\nstick_sensitivity=500\nstick_invert_y=1\n[keyboard]\nok=Return\n")
    got, warnings = parsed(parser, player_env)
    assert not warnings
    assert (got["mouse.square"], got["mouse.l1"], got["mouse.ok"], got["mouse.cross"]) == ("left", "wheel_up", "middle", "")
    assert (got["key.ok"], got["pad.ok"]) == ("Return", "south")
    assert (got["sensitivity"], got["invert_y"], got["stick_sensitivity"], got["stick_invert_y"]) == ("10", "1", "500", "1")

    path.write_text(OLD_CONFIG)
    p = run([parser, "look"], env=player_env)
    assert p.returncode == 0, p.stderr
    assert path.read_text() == (OLD_CONFIG.replace("cross=Space\n", "cross=Space\nok=Space\n")
                                .replace("cross=east\n", "cross=east\nstick_invert_y=1\n") +
                                "# Mouse bindings and look\n[mouse]\nok=x1\nsensitivity=250\nsquare=left\n")
    got, warnings = parsed(parser, player_env)
    assert not warnings
    assert (got["sensitivity"], got["stick_invert_y"], got["mouse.square"], got["mouse.ok"], got["key.ok"]) == \
        ("250", "1", "left", "x1", "Space")


@pytest.mark.parametrize("section,key,value,field,default", [
    ("mouse", "sensitivity", "9", "sensitivity", "100"), ("mouse", "sensitivity", "501", "sensitivity", "100"),
    ("mouse", "invert_y", "2", "invert_y", "0"), ("gamepad", "stick_sensitivity", "fast", "stick_sensitivity", "100"),
    ("gamepad", "stick_invert_y", "yes", "stick_invert_y", "0"), ("mouse", "square", "", "mouse.square", "")])
def test_invalid_input_settings(parser, player_env, section, key, value, field, default):
    settings(player_env, f"[{section}]\n{key}={value}\n")
    got, warnings = parsed(parser, player_env)
    assert got[field] == default
    assert len(warnings.splitlines()) == 1 and f"invalid {key}; using default" in warnings


def test_bad_duplicate_resets_to_default(parser, player_env):
    settings(player_env, "scale=4\nscale=bad\nfullscreen=1\nfullscreen=bad\naudio_latency=20\naudio_latency=bad\n")
    got, warnings = parsed(parser, player_env)
    assert (got["scale"], got["fullscreen"], got["latency"]) == ("2", "0", "0")
    assert len(warnings.splitlines()) == 3


@pytest.mark.parametrize("section,key,value,default", [
    ("display", "monitor", "-1", "0"), ("display", "monitor", "2147483648", "0"),
    ("display", "filter", "cubic", "0"), ("display", "fit", "crop", "0"),
    ("display", "renderer", "missing", "auto"), ("audio", "volume", "101", "100"),
    ("audio", "volume", "-1", "100"), ("audio", "mute", "true", "0"),
    ("cards", "card1", '"unterminated', ""), ("cards", "card2", "2", "0"),
    ("cards", "card2_path", r'"bad\q"', ""), ("launcher", "skip", "2", "0"),
    *[("launcher", f"recent{i}", '"unterminated', "") for i in range(1, 9)],
])
def test_invalid_launcher_values(parser, player_env, section, key, value, default):
    settings(player_env, f"[{section}]\n{key}={value}\n")
    got, warnings = parsed(parser, player_env)
    assert got[key] == default
    assert len(warnings.splitlines()) == 1 and f"invalid {key}; using default" in warnings


def test_save_preserves_crlf_unknown_lines_and_shadowed_values(parser, player_env):
    path = settings(player_env, "")
    source = (b" ; heading\r\n[game]\r\n disc = before.chd \r\n"
              b"[audio]\r\nvolume=20\r\n\r\n[future]\r\nreserved = x ; #\r\n"
              b"[audio]\r\n  volume \t=  090  \r\n; audio options\r\n"
              b"[display]\r\nmonitor=2\r\n# display comment\r\n[future]\r\nkeep=yes")
    path.write_bytes(source)
    path.chmod(0o640)
    assert run([parser, "save"], env=player_env).returncode == 0
    assert path.read_bytes() == source
    first = str(path.parent / 'my é =#; " card.mcd')
    second = str(path.parent / 'path with "quotes" and a \\ ')
    disc_path = str(path.parent / "disc ending in whitespace ")
    p = run([parser, "edit", first, second, disc_path], env=player_env)
    assert p.returncode == 0, p.stderr
    updated = path.read_bytes()
    assert updated.startswith(source.replace(b" disc = before.chd ",
                                              f'# mml-pc: quoted disc paths\r\n disc = "{disc_path}" '.encode())
                              .replace(b" 090  \r\n; audio options\r\n", b" 37  \r\nmute=1\r\n; audio options\r\n")
                              .replace(b"# display comment\r\n", b"filter=linear\r\nfit=integer\r\nrenderer=software\r\n# display comment\r\n"))
    assert b"keep=yes\r\n# Memory cards\r\n[cards]\r\n" in updated
    assert updated.endswith(b"# Launcher settings and recent discs\r\n[launcher]\r\nskip=1\r\n")
    assert path.stat().st_mode & 0o777 == 0o640
    got, _ = parsed(parser, player_env)
    assert (got["card1"], got["card2_path"], got["disc"]) == (first, second, disc_path)
    assert tuple(got[key] for key in ("monitor", "filter", "fit", "renderer", "mute", "volume", "card2", "skip")) == (
        "2", "1", "1", "software", "1", "37", "1", "1")
    assert run([parser, "save"], env=player_env).returncode == 0
    assert path.read_bytes() == updated


def test_save_through_symlink_preserves_link_and_uses_config_directory(parser, player_env, tmp_path):
    path = settings(player_env, "")
    target = tmp_path / "redirected.ini"
    target.write_bytes(b"[game]\ndisc=relative.chd\n[audio]\nvolume=20\n\n# end\n")
    target.chmod(0o640)
    path.unlink()
    path.symlink_to(os.path.relpath(target, path.parent))
    p = run([parser, "edit", "", "", str(path.parent / "relative.chd")], env=player_env)
    assert p.returncode == 0, p.stderr
    assert path.is_symlink() and path.resolve() == target
    assert target.stat().st_mode & 0o777 == 0o640
    assert b"volume=37\nmute=1\n\n# end\n" in target.read_bytes()
    got, warnings = parsed(parser, player_env)
    assert not warnings and got["disc"] == str(path.parent / "relative.chd")



def test_disc_quotes_stay_literal_in_legacy_configs(parser, player_env):
    path = settings(player_env, '[game]\ndisc="literal.chd"\n')
    got, warnings = parsed(parser, player_env)
    assert not warnings and got["disc"] == str(path.parent / '"literal.chd"')


def test_save_failure_keeps_original_and_cleans_temp(parser, player_env):
    source = "[audio]\nvolume=50\n"
    path = settings(player_env, source)
    p = run([parser, "fail", "/card1", "/card2", "/disc"], env=player_env)
    assert p.returncode == 4 and "cannot save config" in p.stderr
    assert path.read_text() == source
    assert list(path.parent.iterdir()) == [path]


def test_recent_disc_paths_deduplicate_and_cap(parser, player_env, tmp_path):
    files = [tmp_path / f"disc {i} = #;é.chd" for i in range(9)]
    files[2].touch()
    alias = tmp_path / "alias.chd"
    alias.symlink_to(files[2])
    p = run([parser, "recent", *files, alias, f"./ghost/../{files[4].name}"], env=player_env, cwd=tmp_path)
    assert p.returncode == 0, p.stderr
    got, warnings = parsed(parser, player_env)
    assert not warnings
    assert [got[f"recent{i}"] for i in range(1, 9)] == [
        str(files[i]) for i in (4, 2, 8, 7, 6, 5, 3, 1)]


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
    PcUserConfig config = {.monitor = 1, .fit = PC_USER_FIT_INTEGER, .filter = PC_USER_FILTER_LINEAR, .renderer = "software"};
    SDL_RendererLogicalPresentation fit;
    static const u8 rgb[12] = {0};
    assert(pc_user_renderer_available("auto") && pc_user_renderer_available("software"));
    assert(!pc_user_renderer_available("not-a-renderer"));
    for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
        const char *name = SDL_GetRenderDriver(i);
        assert(pc_user_renderer_available(name));
        puts(name);
    }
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
    v = pc_video_open_player(2, 0, &config, 1, err, sizeof(err)); assert(v);
    assert(pc_video_present(v, rgb, 2, 2, err, sizeof(err)) == 0);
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
    SDL_Renderer *renderer = SDL_GetRenderer(windows[0]);
    assert(renderer && strcmp(SDL_GetRendererName(renderer), "software") == 0);
    assert(SDL_GetRenderLogicalPresentation(renderer, NULL, NULL, &fit) && fit == SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
    assert(SDL_GetWindowFlags(windows[0]) & SDL_WINDOW_FULLSCREEN);
    assert(SDL_GetDisplayForWindow(windows[0]) == SDL_GetPrimaryDisplay());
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
             "src/pc/sdl/video_vk.c", "src/pc/gpu/vk/present.c",
             "src/pc/sdl/app_identity.c", "src/pc/sdl/fsr1_sdl.c", "src/pc/features/fsr1/fsr1.c",
             "src/pc/features/options/option_table.c", "src/pc/features/input/input.c",
             "src/pc/sdl/overlay_sdl.c", "src/pc/features/overlay/overlay.c", "src/pc/features/overlay/overlay_font.c",
             "-o", program, *shlex.split(flags.stdout)], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    p = run([program], cwd=tmp_path, env={**os.environ, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software"})
    assert p.returncode == 0, p.stderr
    assert "software" in p.stdout.splitlines()
    print("Static SDL3 render drivers:", ", ".join(p.stdout.splitlines()))


@pytest.fixture(scope="module")
def disc_check(tmp_path_factory):
    build = ROOT / "build/pc"
    archive = build / "libpcrt.a"
    chdr = build / "chdr/libchdr-static.a"
    if not archive.is_file() or not chdr.is_file():
        pytest.skip("build PC runtime and libchdr first")
    work = tmp_path_factory.mktemp("disc-check")
    source = work / "disc_check.c"
    source.write_text(r'''
#include "user_config.h"
#include "cd_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
/* MML_TEST_FAIL_CALL="NAME N": the N-th call of that libc function fails, as on a full memory or a failing drive. */
static int fails(const char *name) {
    static int calls;
    const char *want = getenv("MML_TEST_FAIL_CALL");
    size_t n = strlen(name);
    return want && !strncmp(want, name, n) && want[n] == ' ' && ++calls == atoi(want + n);
}
void *__real_calloc(size_t, size_t);
void *__wrap_calloc(size_t n, size_t size) { return fails("calloc") ? NULL : __real_calloc(n, size); }
FILE *__real_fopen64(const char *, const char *);
FILE *__wrap_fopen64(const char *path, const char *mode) { return fails("fopen") ? NULL : __real_fopen64(path, mode); }
int __real_fseeko64(FILE *, off_t, int);
int __wrap_fseeko64(FILE *f, off_t at, int from) { return fails("fseeko") ? -1 : __real_fseeko64(f, at, from); }
size_t __real_fread(void *, size_t, size_t, FILE *);
size_t __wrap_fread(void *to, size_t size, size_t n, FILE *f) { return fails("fread") ? 0 : __real_fread(to, size, n, f); }
size_t __real___fread_chk(void *, size_t, size_t, size_t, FILE *); /* what a fortified build calls */
size_t __wrap___fread_chk(void *to, size_t room, size_t size, size_t n, FILE *f) {
    return fails("fread") ? 0 : __real___fread_chk(to, room, size, n, f);
}
int __real_pc_cd_image_read(PcCdImage *, s32, u8 *, char *, size_t);
int __wrap_pc_cd_image_read(PcCdImage *image, s32 lba, u8 *out, char *err, size_t size) {
    if (lba == 18 && getenv("MML_TEST_FAIL_EXE_READ")) {
        snprintf(err, size, "injected read failure at sector %d", lba);
        return -1;
    }
    return __real_pc_cd_image_read(image, lba, out, err, size);
}
int main(int argc, char **argv) {
    char err[512] = "unchanged";
    if (argc != 2) return 2;
    int r = pc_user_disc_check(argv[1], err, sizeof(err));
    if (err[0]) puts(err);
    return r == 0 ? 0 : 1;
}
''')
    program = work / "disc_check"
    deps = sorted((build / "chdr/deps").glob("*/*.a"))
    p = run(["gcc", "-m64", "-std=c17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-no-pie", "-Wl,--gc-sections",
             "-Isrc/pc/game", "-Isrc/pc/cd", "-Iinclude", "-Isrc/pc/runtime", "-Wl,--wrap=pc_cd_image_read",
             "-Wl,--wrap=calloc,--wrap=fopen64,--wrap=fseeko64,--wrap=fread,--wrap=__fread_chk",
             source, archive, chdr, *deps, "-lm", "-o", program], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    return program


def test_disc_check_uses_the_release_fingerprint():
    import yaml

    manifest = yaml.safe_load((ROOT / "config/disc.us.yaml").read_text())
    sha1 = manifest["files"]["ROCK_NEO.EXE"]
    assert f'#define US_EXE_SHA1 "{sha1}"' in (ROOT / "src/pc/cd/cd_exe.c").read_text()


def test_disc_check_rejects_bad_inputs(disc_check, tmp_path):
    non_disc = tmp_path / "note.txt"
    non_disc.write_text("Synthetic text file.\n")
    cue = tmp_path / "test.cue"
    cue.write_text('FILE "track.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    cases = [(tmp_path / "missing.chd", "file not found"), (non_disc, "line 1: unknown command"),
             (cue, 'Cannot open BIN:'), (tmp_path, "not a folder")]
    for path, expected in cases:
        p = run([disc_check, path], cwd=tmp_path)
        assert p.returncode == 1 and expected in p.stdout and not p.stderr, p
    (tmp_path / "track.bin").write_bytes(bytes(2352 * 20))
    p = run([disc_check, cue], cwd=tmp_path)
    assert p.returncode == 1 and p.stdout == "Cannot verify this disc. Choose Mega Man Legends (USA).\n" and not p.stderr


SHEET = b"FILE track.bin BINARY\nTRACK 01 MODE2/2352\n"
START = b"INDEX 01 00:00:00\n"


@pytest.mark.parametrize("data,reason", [
    pytest.param((SHEET + START).decode().encode("utf-16-le"), "Looks like UTF-16. Save a copy as UTF-8.", id="little"),
    pytest.param(("\tREM café\r\n" + (SHEET + START).decode()).encode("utf-16-be"),
                 "Looks like UTF-16. Save a copy as UTF-8.", id="big"),
    pytest.param(gzip.compress(SHEET + START), "Looks like gzip. Extract it, then choose the .cue, .chd or .pbp.", id="gzip"),
    pytest.param(b"F\0I\0\x01\0" + bytes(20), "Binary file. Choose the original .cue, .chd or .pbp, not a BIN or ISO.", id="binary"),
])
def test_cue_file_advice(disc_check, tmp_path, data, reason):
    cue = tmp_path / "sheet.cue"
    cue.write_bytes(data)
    p = run([disc_check, cue])
    assert p.returncode == 1 and not p.stderr and p.stdout == reason + "\n", p
    print(p.stdout.strip())


@pytest.mark.parametrize("directory", [False, True], ids=["missing", "directory"])
@pytest.mark.parametrize("name,shown", [
    ("a" * 44 + ".bin", "a" * 44 + ".bin"),
    ("a" * 45 + ".bin", "a" * 45 + ".bin"),
    ("é" * 40 + ".bin", "é" * 40 + ".bin"),
    ("é" * 88 + ".bin", None),
    ("a" * 44 + "界é.bin", "a" * 44 + "界é.bin"),
    ("a" * 43 + "🎵.bin", "a" * 43 + "🎵.bin"),
], ids=["exact", "over", "accent", "omitted", "three", "four"])
def test_bin_error_shows_whole_characters(disc_check, tmp_path, directory, name, shown):
    cue = tmp_path / "sheet.cue"
    cue.write_bytes(SHEET.replace(b"track.bin", f'"{name}"'.encode()) + START)
    if directory:
        (tmp_path / name).mkdir()
    p = run([disc_check, cue])
    expected = "BIN is not a regular file." if directory else "Cannot open BIN:"
    assert p.stdout.splitlines()[1:] == ([shown] if shown else [])
    assert p.returncode == 1 and not p.stderr and p.stdout.startswith(expected), p
    print(p.stdout.strip())


@pytest.mark.parametrize("data,reason", [
    (b"", "Empty file"), (b"PK\x03\x04" + bytes(66000), "Extract it"),
    ("FILE x".encode("utf-16"), "UTF-16"), (bytes(2352), "Binary file"),
    (b"x" * 65537, "64 KiB"), (SHEET + b"UNEXPECTED " + b"X" * 180, "unknown command"),
    (SHEET + b"TRACK 02 AUDIO", "missing INDEX 01"), (SHEET + b"FILE other.bin BINARY", "missing INDEX 01"),
    (SHEET.replace(b"MODE2/2352", b"AUDIO"), "use MODE2/2352, not AUDIO"),
    (SHEET + b"INDEX 00 00:00:00\nINDEX 01 00:00:01", "BIN size 2353 bytes"),
    (SHEET + b"INDEX 00 00:00:01\n" + START, "earlier than INDEX 00"),
    (SHEET + START + START, "second INDEX"), (SHEET + START + b"INDEX 00 00:00:00", "second INDEX"),
    (SHEET + b"PREGAP 00:02:01\n" + START, "invalid or misplaced"),
    (SHEET + START + b"POSTGAP 00:00:75", "invalid or misplaced"),
    (SHEET + b"POSTGAP 00:00:00\n" + START, "invalid or misplaced"),
    (SHEET + b"TITLE X\rINDEX 01 00:00:01\r" + START, "missing INDEX 01"),
    (SHEET + b"TITLE X\nINDEX 01 00:00:01\n" + START, "line 5: second INDEX"),
    ((SHEET + b"TITLE X\nINDEX 01 00:00:01\n" + START).replace(b"\n", b"\r"), "line 5: second INDEX"),
    (SHEET + b"FLAGSX DCP\n" + START, "line 3: unknown command"),
    (SHEET + START + b'FILE "Mega Man Legends (USA) (Track 2).bin" MP3', "MP3"),
    (SHEET + START + b'FILE "audio.wav" WAVE', "WAVE"),
    (SHEET + START + b"TRACK 02 MODE2/2352", "only AUDIO"),
    (SHEET + START + b"TRACK 02 AUDIO\n" + START, "times must increase"),
    (SHEET + START + b"TRACK 03 AUDIO", "expected TRACK 02"),
    (SHEET + START + b"FILE audio.bin BINARY\nTRACK 02 AUDIO", "missing INDEX 01"),
    (SHEET + b"INDEX 02 00:00:00", "only INDEX 00"),
    (SHEET + b"INDEX 00 00:00:00\n" * 2, "duplicate INDEX"),
    (SHEET + START, 'BIN size 2353 bytes is invalid.\ntrack.bin'),
], ids=lambda value: f"input-{len(value)}" if isinstance(value, bytes) else None)
def test_disc_reason_matches_player_cli(disc_check, tmp_path, player_env, data, reason):
    cue = tmp_path / "image.cue"
    cue.write_bytes(data)
    (tmp_path / "track.bin").write_bytes(bytes(2353))
    p = run([disc_check, cue], cwd=tmp_path)
    assert p.returncode == 1 and reason in p.stdout and len(p.stdout) < 140 and "[" not in p.stdout, p
    print(p.stdout.strip())
    if PROGRAM.is_file():
        cli = run([PROGRAM, "--play", "--cue", cue], cwd=tmp_path, env=player_env)
        assert cli.returncode == 2 and p.stdout in cli.stderr, cli


PBP_ENCRYPTED = "This game cannot read encrypted PBP files. Use a CHD or CUE instead."
PBP_BLOCK = ("This PBP uses compression the game cannot read or has a damaged compressed block. "
             "Use a CHD or CUE instead.")
PBP_TRACK = "expected one data track starting at 00:02:00"


def pbp_refusals():
    """(name, file bytes, failing libc call, the whole text a player reads after "PBP: "). Written by hand, never taken from the reader."""
    raw = pbp_frames(33)
    good, psar = pbp_image(raw), 80
    toc, index, data = psar + 2048, psar + 16384, psar + 1048576

    def patch(*edits, image=good):
        image = image.copy()
        for at, value in edits:
            image[at:at + len(value)] = value
        return image

    title = good.copy()
    title[psar:psar] = bytes(0x8000)
    title[psar:psar + 16] = b"PSTITLEIMG000000"
    slots = psar + 0x200
    title[slots:slots + 4] = struct.pack("<I", 0x8000)
    deflated = pbp_image(raw, stored=None)
    second = data + struct.unpack_from("<I", deflated, index + 32)[0]
    return [
        ("empty file", b"", None, "missing or incomplete header"),
        ("zip renamed", b"PK\3\4" + bytes(66000), None, "missing or incomplete header"),
        ("section order", patch((8, b"\0")), None, "invalid section offsets"),
        ("cut at the disc section", good[:81], None, "missing disc section"),
        ("disc list cut", title[:slots + 19], None, "incomplete disc list"),
        ("encrypted title", patch((slots, b"\0PGD"), image=title), None, PBP_ENCRYPTED),
        ("encrypted section", patch((psar, b"\0PGD")), None, PBP_ENCRYPTED),
        ("encrypted information", patch((psar + 1024, b"\0PGD")), None, PBP_ENCRYPTED),
        ("two discs", patch((slots + 4, b"\0\0\x18"), image=title), None, "multiple discs are unsupported. Use a single-disc image."),
        ("disc offset", patch((slots, b"\x13\2\0\0"), image=title), None, "invalid disc offset"),
        ("other section", patch((psar, b"X")), None, "unrecognized disc section"),
        ("cut before the data", good[:data - 1], None, "incomplete disc header or index"),
        ("two tracks", patch((toc + 17, b"\2")), None, PBP_TRACK),
        ("lead-out digits", patch((toc + 28, b"\x60")), None, "invalid lead-out time"),
        ("gap in the index", patch((index + 32, bytes(32))), None, "invalid block offset or size"),
        ("cut in the data", good[:-1], None, "invalid block offset or size"),
        ("no blocks", patch((index, bytes(96))), None, "empty block index"),
        ("missing last block", patch((index + 64, bytes(32))), None, "The lead-out extends beyond the indexed disc data."),
        ("first block damaged", patch((data, b"\xff")), None, PBP_BLOCK),
        ("second block damaged", patch((second, b"\xff"), image=deflated), None, PBP_BLOCK),
        ("memory, image", good, "calloc 1", "out of memory"),
        ("memory, reader", good, "calloc 2", "out of memory"),
        ("open denied", good, "fopen 2", "cannot open file"),
        ("seek to the end", good, "fseeko 1", "cannot seek to the end of the file"),
        ("seek to the index", good, "fseeko 6", "cannot seek to the block index"),
        ("index read fails", good, "fread 6", "incomplete block index"),
        ("first block read fails", good, f"fread {5 + 32256 + 1}", "short block read"),
        ("second block read fails", good, f"fread {5 + 32256 + 2}", "short block read"),
    ]


def test_every_pbp_refusal_reaches_the_player_whole(disc_check, tmp_path, player_env):
    path = tmp_path / "game.pbp"
    seen = set()
    for name, data, fault, text in pbp_refusals():
        path.write_bytes(data)
        p = run([disc_check, path], env={**os.environ, "MML_TEST_FAIL_CALL": fault or ""})
        print(f"{name} | {p.stdout.strip()}")
        assert (p.returncode, p.stdout, p.stderr) == (1, f"PBP: {text}\n", ""), (name, p)
        if fault is None and PROGRAM.is_file():
            cli = run([PROGRAM, "--play", "--chd", path], cwd=tmp_path, env=player_env)
            assert cli.returncode == 2 and f"pc_game: {path}: PBP: {text}\n" in cli.stderr, (name, cli)
        seen.add(text)
    # Each sentence of the reader has its row above: a new refusal without one fails here.
    source = re.sub(r"/\*.*?\*/", "", (ROOT / "src/pc/cd/cd_pbp.c").read_text(), flags=re.S)
    source = re.sub(r"(?m)^#.*$", "", source)
    said = {s for s in re.findall(r'"((?:[^"\\]|\\.)*)"', source) if " " in s and "%" not in s}
    assert said == seen, said ^ seen


def test_good_pbp_passes_to_the_disc_check(disc_check, tmp_path):
    path = tmp_path / "game.pbp"
    for stored in (1, None):
        path.write_bytes(pbp_image(pbp_frames(33), stored))
        p = run([disc_check, path])  # it opens; an invented disc is then not the game
        assert p.returncode == 1 and p.stdout == "Cannot verify this disc. Choose Mega Man Legends (USA).\n", p


def test_short_data_track_names_both_reasons(disc_check, tmp_path):
    """A sheet with audio whose data track is too short is another game or a cut copy; the length is the US disc's."""
    data, audio = tmp_path / "Game (Track 1).bin", tmp_path / "Game (Track 2).bin"
    audio.write_bytes(bytes(2352 * 400))
    one = f'FILE "{data.name}" BINARY\nTRACK 01 MODE2/2352\n'.encode() + START
    two = one + f'FILE "{audio.name}" BINARY\nTRACK 02 AUDIO\n'.encode() + START
    cue = tmp_path / "game.cue"
    short = ("Track 1 BIN is too short for Mega Man Legends (USA). Choose that game, or check your copy.\n"
             "Game (Track 1).bin\n")
    other = "Cannot verify this disc. Choose Mega Man Legends (USA).\n"
    # At the US length the reader takes the disc for the US one and also names the short audio track on stderr.
    audio_note = "CD: audio track in Game (Track 2).bin is shorter than the US disc\n"
    for sheet, sectors, expected, note in ((two, 20, short, ""), (two, 207144, short, ""), (two, 207145, other, audio_note),
                                           (one, 20, other, "")):
        cue.write_bytes(sheet)
        with data.open("wb") as f:
            f.truncate(sectors * 2352)  # sparse
        p = run([disc_check, cue])
        assert (p.returncode, p.stdout, p.stderr) == (1, expected, note), (sectors, p)


def test_picked_binary_or_denied_sheet(disc_check, tmp_path):
    for suffix in ("bin", "iso", "cue", "chd"):
        path = tmp_path / ("image." + suffix)
        path.write_bytes(b"x")
        if suffix == "cue":
            path.chmod(0)
            if os.access(path, os.R_OK):
                continue  # privileged builders can still read it
            expected = "Check read access"
        else:
            expected = "CHD:" if suffix == "chd" else "not a BIN or ISO"
        p = run([disc_check, path])
        assert p.returncode == 1 and expected in p.stdout, p
        print(p.stdout.strip())


def test_disc_check_distinguishes_read_error_from_wrong_exe(disc_check, tmp_path):
    cue = tmp_path / "test.cue"
    cue.write_text('FILE "track.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    sectors = bytearray(2352 * 20)
    for lba in range(16, 20):
        sectors[lba * 2352 + 12:lba * 2352 + 16] = bytes((0, 2, 0x16 + lba - 16, 2))
    pvd, directory = 16 * 2352 + 24, 17 * 2352 + 24
    sectors[pvd:pvd + 7] = b"\x01CD001\x01"
    sectors[pvd + 158:pvd + 162] = (17).to_bytes(4, "little")
    sectors[pvd + 166:pvd + 170] = (2048).to_bytes(4, "little")
    identifier = b"ROCK_NEO.EXE;1"
    sectors[directory] = 33 + len(identifier)
    sectors[directory + 2:directory + 6] = (18).to_bytes(4, "little")
    sectors[directory + 10:directory + 14] = (2052).to_bytes(4, "little")
    sectors[directory + 32] = len(identifier)
    sectors[directory + 33:directory + 33 + len(identifier)] = identifier
    (tmp_path / "track.bin").write_bytes(sectors)
    p = run([disc_check, cue], cwd=tmp_path)
    assert p.returncode == 1 and p.stdout == "Cannot verify this disc. Choose Mega Man Legends (USA).\n"
    p = run([disc_check, cue], cwd=tmp_path, env={**os.environ, "MML_TEST_FAIL_EXE_READ": "1"})
    assert p.returncode == 1 and p.stdout.startswith("cannot read this disc image:")
    assert "injected read failure at sector 18" in p.stdout



@pytest.mark.skipif(not CHD.is_file(), reason="user's read-only CHD needed")
def test_disc_check_accepts_us_chd(disc_check):
    start = time.perf_counter()
    p = run([disc_check, CHD])
    elapsed = time.perf_counter() - start
    assert p.returncode == 0 and not p.stdout and not p.stderr, p
    print(f"US CHD disc check including process launch: {elapsed * 1000:.1f} ms")


@pytest.mark.skipif(not PROGRAM.is_file(), reason="build pc_game first")
def test_bypass_first_run_names_the_launcher_and_the_disc_flags_and_no_file(player_env, tmp_path):
    """m7-inimsg20a: the line sends nobody to the settings file; the launcher or a flag chooses the disc."""
    path = Path(player_env["XDG_CONFIG_HOME"]) / "mml-pc/config-2.0.ini"
    want = ("pc_game: No disc chosen yet. Start without --no-launcher and --headless to choose one in the launcher, or give --chd FILE (.chd or .pbp) or "
            f"--cue FILE. See {ROOT}/docs/playing.md.\n")
    for _ in range(2):      # a later run without a disc says the same; the settings file is made once, for the launcher to fill
        p = run([PROGRAM, "--no-launcher"], cwd=tmp_path, env=player_env)
        assert p.returncode == 2 and p.stderr == want and path.is_file()
    assert not Path(player_env["XDG_DATA_HOME"]).exists()


@pytest.mark.skipif(not PROGRAM.is_file(), reason="build pc_game first")
def test_game_uses_launcher_entry_rules(player_env, tmp_path):
    player_env["SDL_VIDEO_DRIVER"] = "mml-test-no-such-driver"
    path = Path(player_env["XDG_CONFIG_HOME"]) / "mml-pc/config-2.0.ini"
    p = run([PROGRAM], cwd=tmp_path, env=player_env)
    assert p.returncode == 2 and "launcher: SDL_Init" in p.stderr and not path.exists()
    settings(player_env, "[launcher]\nskip=1\n")
    p = run([PROGRAM], cwd=tmp_path, env=player_env)
    assert p.returncode == 2 and "launcher: SDL_Init" in p.stderr
    for name in ("missing.chd", "broken.cue", "wrong.cue"):
        if name.endswith(".cue"):
            (tmp_path / name).write_bytes(SHEET + START if name == "wrong.cue" else b"?")
            (tmp_path / "track.bin").write_bytes(bytes(2352 * 20))
        settings(player_env, f"disc={tmp_path / name}\n[launcher]\nskip=1\n")
        p = run([PROGRAM, "--play"], cwd=tmp_path, env=player_env)
        assert p.returncode == 2 and "launcher: SDL_Init" in p.stderr, p
    if CHD.is_file():
        settings(player_env, f"disc={CHD}\n[launcher]\nskip=1\n")
        p = run([PROGRAM, "--play", "--frames", "2", "--card1-scratch", "--no-audio", "--scale", "1"],
                cwd=tmp_path, env={**player_env, "SDL_VIDEO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software"})
        assert p.returncode == 0 and "frames 2 reached" in p.stdout, p
    p = run([PROGRAM, "--launcher"], cwd=tmp_path, env=player_env)
    assert p.returncode == 2 and "launcher: SDL_Init" in p.stderr
    for args in (["--play", "--chd", "missing.chd"], ["--no-launcher", "--chd", "missing.chd"]):
        p = run([PROGRAM, *args], cwd=tmp_path, env=player_env)
        assert p.returncode == 2 and "missing.chd" in p.stderr and "launcher:" not in p.stderr



@pytest.mark.skipif(not PROGRAM.is_file(), reason="build pc_game first")
def test_first_run_guide_quotes_the_player(player_env, tmp_path):
    p = run([PROGRAM, "--no-launcher"], cwd=tmp_path, env=player_env)
    assert p.returncode == 2 and len(p.stderr.splitlines()) == 1, p
    line = p.stderr.strip().replace(player_env["XDG_CONFIG_HOME"], "…").replace(str(ROOT), "…")
    guide = (ROOT / "docs/building-from-your-disc.md").read_text()
    rows = [row for row in guide.splitlines() if row.startswith("| First run |")]
    assert len(rows) == 1 and f"`{line}`" in rows[0], (line, rows)
    print(line)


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
    if not PROGRAM.is_file() or not CHD.is_file():
        pytest.skip("built game and user's read-only CHD needed")
    return CHD


def test_headless_player_from_temp_cwd(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\nscale=3\nfullscreen=true\naudio_latency=20\n")
    p = run([PROGRAM, "--play", "--headless", "--frames", "2"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert "frames 2 reached" in p.stdout
    card = Path(player_env["XDG_DATA_HOME"]) / "mml-pc/card1-2.0.mcd"
    assert card.stat().st_size == 131072
    assert not (Path(player_env["XDG_DATA_HOME"]) / "mml-port").exists()


def test_no_arguments_with_disc_opens_window(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\n")
    player_env["SDL_VIDEO_DRIVER"] = "mml-test-no-such-driver"
    p = run([PROGRAM], cwd=tmp_path, env=player_env)
    assert p.returncode == 2 and "SDL_Init" in p.stderr


def test_window_player_settings_and_invalid_bindings(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\nscale=3\nfullscreen=true\naudio_latency=20\n"
                        "[display]\nmonitor=999\nfilter=linear\nfit=stretch\nrenderer=software\n"
                        "[keyboard]\ncross=not-a-key\n[gamepad]\ncross=not-a-button\n")
    player_env["SDL_RENDER_DRIVER"] = "software"
    p = run([PROGRAM, "--play", "--no-launcher", "--frames", "2", "--card1-scratch", "--no-audio", "--scale", "1"],
            cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert p.stderr.count("using default") == 2
    assert p.stderr.count("display 999 is unavailable; using the primary display") == 1
    assert "video=dummy renderer=software" in p.stderr
    assert "invalid keyboard.cross" in p.stderr and "invalid gamepad.cross" in p.stderr
    assert "frames 2 reached" in p.stdout


def test_explicit_disc_overrides_config_and_scratch_makes_no_data(disc, player_env, tmp_path):
    settings(player_env, "disc=/missing/disc.chd\n")
    p = run([PROGRAM, "--play", "--headless", "--chd", disc, "--frames", "1", "--card1-scratch"],
            cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert not Path(player_env["XDG_DATA_HOME"]).exists()


def test_developer_mode_ignores_player_config(disc, player_env, tmp_path):
    settings(player_env, "disc=/missing/disc.chd\nscale=8\nfullscreen=true\naudio_latency=180\n"
                         "[cards]\ncard1=unused.mcd\ncard2=1\ncard2_path=unused2.mcd\n")
    p = run([PROGRAM, "--chd", disc, "--frames", "1"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert (Path(player_env["XDG_DATA_HOME"]) / "mml-port/cards/card1-2.0.mcd").stat().st_size == 131072
    assert not (Path(player_env["XDG_DATA_HOME"]) / "mml-pc").exists()


def test_player_config_cards_use_host_paths_and_cli_overrides(disc, player_env, tmp_path):
    path = settings(player_env, f"disc={disc}\n[cards]\ncard1=primary.mcd\ncard2=1\ncard2_path=secondary.mcd\n")
    cmd = [PROGRAM, "--play", "--headless", "--frames", "1"]
    explicit = tmp_path / "explicit.mcd"
    p = run([*cmd, "--no-card1", "--card2", explicit], cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert not explicit.exists()
    assert (tmp_path / "explicit-2.0.mcd").stat().st_size == 131072
    assert not (path.parent / "primary.mcd").exists() and not (path.parent / "secondary.mcd").exists()
    p = run(cmd, cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert (path.parent / "primary-2.0.mcd").stat().st_size == (path.parent / "secondary-2.0.mcd").stat().st_size == 131072
    made = "pc_game: card {}: there is no 1.0 card {}: made a new, empty 2.0 card beside that name\n"
    assert made.format(1, path.parent / "primary.mcd") in p.stdout and made.format(2, path.parent / "secondary.mcd") in p.stdout
    p = run(cmd, cwd=tmp_path, env=player_env)
    assert p.returncode == 0 and "there is no 1.0 card" not in p.stdout, p.stdout + p.stderr
    settings(player_env, f"disc={disc}\n[cards]\ncard2=1\n")
    p = run([*cmd, "--card1-scratch", "--card2-scratch"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0 and not Path(player_env["XDG_DATA_HOME"]).exists(), p.stderr
    p = run([*cmd, "--card1-scratch", "--no-card2"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0 and not Path(player_env["XDG_DATA_HOME"]).exists(), p.stderr
    p = run([*cmd, "--card1-scratch"], cwd=tmp_path, env=player_env)
    assert p.returncode == 0, p.stderr
    assert (Path(player_env["XDG_DATA_HOME"]) / "mml-pc/card2-2.0.mcd").stat().st_size == 131072


def test_a_missing_default_card_is_named_and_the_others_are_silent(disc, player_env, tmp_path):
    settings(player_env, f"disc={disc}\n[cards]\ncard2=1\n")
    data = Path(player_env["XDG_DATA_HOME"]) / "mml-pc"
    old, new = [data / f"card{n}.mcd" for n in (1, 2)], [data / f"card{n}-2.0.mcd" for n in (1, 2)]
    line = "pc_game: card {}: there is no 1.0 card {}: made a new, empty 2.0 card beside that name\n"

    def said(*args):
        p = run([PROGRAM, "--play", "--headless", "--frames", "1", *args], cwd=tmp_path, env=player_env)
        assert p.returncode == 0, p.stderr
        found = [n for n in (1, 2) if line.format(n, old[n - 1]) in p.stdout]
        assert p.stdout.count("there is no 1.0 card") == len(found), p.stdout
        return found

    assert said("--card1-scratch", "--card2-scratch") == [] and not data.exists()
    assert said("--no-card2") == [1] and new[0].is_file() and not new[1].exists()
    assert said() == [2] and new[1].is_file()       # card 1 has its 2.0 card now
    assert said() == []
    for before, after in zip(old, new):             # a 1.0 card there: its copy is the first 2.0 card
        after.unlink()
        before.write_bytes(bytes(131072))
    assert said() == [] and all(card.is_file() for card in new)


@pytest.mark.parametrize("headless", [True, False], ids=["headless", "dummy-audio-device"])
def test_player_volume_and_mute_preserve_ramhash_and_wav(disc, player_env, tmp_path, headless):
    cmd = [PROGRAM, "--play", "--no-launcher", "--frames", "60", "--card1-scratch"]
    if headless:
        cmd.append("--headless")
    player_env["SDL_RENDER_DRIVER"] = "software"
    with tempfile.TemporaryDirectory(prefix="player-audio-", dir=ROOT / "build") as out:
        outputs = []
        for volume, mute in ((100, 0), (0, 1)):
            settings(player_env, f"disc={disc}\n[audio]\nvolume={volume}\nmute={mute}\n")
            ram, wav = Path(out) / f"ram-{mute}.json", Path(out) / f"audio-{mute}.wav"
            p = run([*cmd, "--ramhash", ram, "--audio-wav", wav], cwd=tmp_path, env=player_env)
            assert p.returncode == 0, p.stderr
            assert ("pc_game: audio: output:" in p.stderr) == (not headless)
            outputs.append((ram.read_bytes(), wav.read_bytes()))
        assert outputs[0] == outputs[1]
        assert len(outputs[0][1]) > 44


OLD_PATH_STUB = r'''
#include "old_path.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
/* Latin-1 stands for the old page; a path under /unplugged/ cannot be looked up */
unsigned pc_old_page(void) { return (unsigned)atoi(getenv("OLD_PAGE")); }
int pc_old_name(unsigned page, const char *s, char *out, size_t size) {
    size_t n = 0;
    (void)page;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (n + 3 > size) return -1;
        if (c < 0x80) out[n++] = (char)c;
        else { out[n++] = (char)(0xC0 | c >> 6); out[n++] = (char)(0x80 | (c & 63)); }
    }
    out[n] = 0;
    return 1;
}
PcPathThere pc_path_there(const char *path) {
    if (strncmp(path, "/unplugged/", 11) == 0) return PC_PATH_UNKNOWN;
    return access(path, F_OK) == 0 ? PC_PATH_THERE : PC_PATH_MISSING;
}
'''


@pytest.fixture(scope="module")
def old_parser(parser, tmp_path_factory):
    work = tmp_path_factory.mktemp("old-paths")
    (work / "stub.c").write_text(OLD_PATH_STUB)
    p = run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DPC_OLD_PATH_TEST", "-Isrc/pc/game", parser.with_name("probe.c"),
             work / "stub.c", "src/pc/game/user_config.c", "src/pc/game/user_paths.c",
             "src/pc/features/options/option_table.c", "-o", work / "probe"], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    return work / "probe"


def raw_settings(env, data):
    path = settings(env, "")
    path.write_bytes(data)
    return path


def raw_run(program, env, page, *args):
    p = subprocess.run([str(program), *args], capture_output=True, timeout=30, env={**env, "OLD_PAGE": str(page)})
    assert p.returncode == 0, p.stderr
    return dict(line.split(b"=", 1) for line in p.stdout.split(b"\n") if b"=" in line), p.stderr


def test_old_path_choice(tmp_path):
    """m7-rel102fix1: (bytes, code page, decodable, old name there, UTF-8 name there) -> the choice."""
    source = tmp_path / "pick.c"
    source.write_text(r'''
#include "old_path.h"
#include <assert.h>
int main(void) {
    const PcPathThere NO = PC_PATH_MISSING, YES = PC_PATH_THERE, WHO = PC_PATH_UNKNOWN;
    const char *both = "\xC3\xA9", *old = "\xE9";
    assert(pc_old_path_pick("plain", 1252, 1, YES, YES) == PC_OLD_PATH_SAME);
    assert(pc_old_path_pick(both, PC_PAGE_NONE, 1, YES, YES) == PC_OLD_PATH_SAME);
    assert(pc_old_path_pick(old, PC_PAGE_UTF8, 1, YES, NO) == PC_OLD_PATH_SAME);
    assert(pc_old_path_pick(both, 1252, 1, YES, NO) == PC_OLD_PATH_OLD);
    assert(pc_old_path_pick(both, 1252, 1, YES, YES) == PC_OLD_PATH_BOTH);
    assert(pc_old_path_pick(both, 1252, 1, NO, YES) == PC_OLD_PATH_UTF8);
    assert(pc_old_path_pick(both, 1252, 1, NO, NO) == PC_OLD_PATH_UTF8);
    assert(pc_old_path_pick(both, 1252, 1, WHO, YES) == PC_OLD_PATH_UNSURE);
    assert(pc_old_path_pick(both, 1252, 1, WHO, WHO) == PC_OLD_PATH_UNSURE);
    assert(pc_old_path_pick(old, 1252, 1, NO, WHO) == PC_OLD_PATH_OLD);
    assert(pc_old_path_pick(old, 1252, 1, WHO, WHO) == PC_OLD_PATH_OLD);
    assert(pc_old_path_pick(old, 932, 0, NO, WHO) == PC_OLD_PATH_UNSURE);
    assert(pc_old_path_pick(old, 932, 0, YES, WHO) == PC_OLD_PATH_OLD);
    assert(pc_path_utf8("\xF0\x9F\x98\x80") && !pc_path_utf8("\xC0\xAF") && !pc_path_utf8("\xED\xA0\x80") && !pc_path_utf8("\xE3\x81"));
    /* fixed bytes from the UTF-8 definition (RFC 3629): the first and last code point of each length and both sides of the surrogates */
    static const char *const good[] = {
        "", "\x01", "\x7F", "\xC2\x80", "\xC3\xA9", "\xDF\xBF", "\xE0\xA0\x80", "\xE6\x97\xA5", "\xED\x9F\xBF", "\xEE\x80\x80",
        "\xEF\xBF\xBF", "\xF0\x90\x80\x80", "\xF0\x9F\x98\x80", "\xF4\x8F\xBF\xBF", "a\xC3\xA9/\xE6\x97\xA5\xF0\x9F\x98\x80.mcd"};
    static const char *const bad[] = {
        "\x80", "\xBF",                                                         /* a continuation byte alone */
        "\xC0\x80", "\xC1\xBF", "\xE0\x80\x80", "\xE0\x9F\xBF", "\xF0\x80\x80\x80", "\xF0\x8F\xBF\xBF", /* overlong */
        "\xED\xA0\x80", "\xED\xAF\xBF", "\xED\xB0\x80", "\xED\xBF\xBF",      /* surrogates */
        "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xFF",                       /* past U+10FFFF, and no lead byte */
        "\xC3", "\xE6", "\xE6\x97", "\xF0", "\xF0\x9F", "\xF0\x9F\x98",         /* cut at the end */
        "\xC3/", "\xE6\x97/", "\xF0\x9F\x98/", "\xC3\xC3\xA9"};               /* cut by another character */
    for (unsigned i = 0; i < sizeof(good) / sizeof(good[0]); i++) if (!pc_path_utf8(good[i])) return 10 + (int)i;
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) if (pc_path_utf8(bad[i])) return 100 + (int)i;
    return 0;
}
''')
    program = tmp_path / "pick"
    p = run(["gcc", "-std=c17", "-Wall", "-Wextra", "-Werror", "-Isrc/pc/game", source, "-o", program], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    assert run([program]).returncode == 0


def test_old_card_paths_are_kept_and_marked(old_parser, player_env, tmp_path):
    saves = os.fsencode(tmp_path)
    old_name, new_name = "\u00c3\u00a9".encode(), "\u00e9".encode()
    (tmp_path / "\u00c3\u00a9.mcd").touch()
    source = b"[game]\n# mml-pc: quoted disc paths\ndisc=\"" + saves + b"/\xe9 \"\n[cards]\ncard1=" + saves + b"/\xe9.mcd\ncard1=" + \
        saves + b"/" + new_name + b".mcd\ncard2_path=" + saves + b"/\xe9.mcd\n"
    path = raw_settings(player_env, source)
    got, warnings = raw_run(old_parser, player_env, 1252)
    assert path.read_bytes() == source and not warnings
    assert got[b"card1"] == saves + b"/" + old_name + b".mcd" and got[b"card2_path"] == saves + b"/" + new_name + b".mcd"
    raw_run(old_parser, player_env, 1252, "save")
    mark = b"# mml-pc: UTF-8 path\n"
    saved = b"[game]\n" + mark + b"# mml-pc: quoted disc paths\ndisc=\"" + saves + b"/" + new_name + b" \"\n[cards]\ncard1=" + saves + \
        b"/\xe9.mcd\n" + mark + b"card1=" + saves + b"/" + old_name + b".mcd\n" + mark + b"card2_path=" + saves + b"/" + new_name + b".mcd\n"
    assert path.read_bytes() == saved
    (tmp_path / "\u00e9.mcd").touch()
    again, warnings = raw_run(old_parser, player_env, 1252, "save")
    assert path.read_bytes() == saved and not warnings and again[b"card1"] == got[b"card1"]
    # a rewritten value takes its mark along only when it needs one
    raw_run(old_parser, player_env, 1252, "edit", "/plain.mcd", "/\u00e8.mcd", "/plain.chd")
    text = path.read_bytes()
    assert b"[game]\n# mml-pc: quoted disc paths\ndisc=\"/plain.chd\"\n" in text and b"\xe9.mcd\ncard1=/plain.mcd\n" in text
    assert text.count(mark) == 1 and mark + "card2_path=/\u00e8.mcd\n".encode() in text


def test_both_names_there_says_so(old_parser, player_env, tmp_path):
    for name in ("\u00c3\u00a9.mcd", "\u00e9.mcd"):
        (tmp_path / name).touch()
    raw_settings(player_env, b"[cards]\ncard1=" + os.fsencode(tmp_path) + b"/\xc3\xa9.mcd\n")
    got, warnings = raw_run(old_parser, player_env, 1252)
    assert got[b"card1"].endswith("/\u00c3\u00a9.mcd".encode())
    assert warnings.count(b"\n") == 1 and "/\u00c3\u00a9.mcd".encode() in warnings and "/\u00e9.mcd".encode() in warnings


def test_undecided_paths_keep_their_bytes_unmarked(old_parser, player_env):
    source = b"[cards]\ncard1=/unplugged/\xc3\xa9.mcd\n[launcher]\nrecent1=/unplugged/\xc3\xa9.chd\n"
    path = raw_settings(player_env, source)
    raw_run(old_parser, player_env, 1252, "save")
    assert path.read_bytes() == source
    raw_run(old_parser, player_env, 1252, "recent", "/plain.chd")
    assert path.read_bytes() == source.replace(b"recent1=", b"recent1=/plain.chd\nrecent2=")


@pytest.mark.parametrize("page", [0, 65001])
def test_paths_that_need_no_conversion_are_never_marked(old_parser, player_env, page):
    source = b"[cards]\ncard1=/s/\xe9.mcd\ncard2_path=/s/\xc3\xa9.mcd\n"
    path = raw_settings(player_env, source)
    got, _ = raw_run(old_parser, player_env, page, "save")
    assert path.read_bytes() == source and got[b"card1"] == b"/s/\xe9.mcd"
    raw_run(old_parser, player_env, page, "edit", "/\u00e8.mcd", "", "/\u00e8.chd")
    assert b"UTF-8 path" not in path.read_bytes()


# Every library call of the save path that worked leaves LEFT in errno, as C and POSIX allow; one that failed keeps its reason.
DISTURBED = ("lstat stat mkdir mkstemp fdopen fflush fsync fchmod fclose close unlink rename free malloc strdup fputs fwrite "
             "snprintf pc_old_page").split()
DISTURBED_SAVE = r'''
#include "user_config.h"
#include "old_path.h"
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int left = -1, calls, fail_rename;
static void leave(void) { calls++; if (left >= 0) errno = left; }
#define INT(name, params, args) int __real_##name params; int __wrap_##name params; \
    int __wrap_##name params { int r = __real_##name args; if (r >= 0) leave(); return r; }
#define PTR(type, name, params, args) type __real_##name params; type __wrap_##name params; \
    type __wrap_##name params { type r = __real_##name args; if (r) leave(); return r; }
INT(lstat, (const char *p, struct stat *s), (p, s))
INT(stat, (const char *p, struct stat *s), (p, s))
INT(mkdir, (const char *p, mode_t m), (p, m))
INT(mkstemp, (char *p), (p))
INT(fflush, (FILE *f), (f))
INT(fsync, (int f), (f))
INT(fchmod, (int f, mode_t m), (f, m))
INT(fclose, (FILE *f), (f))
INT(close, (int f), (f))
INT(unlink, (const char *p), (p))
INT(fputs, (const char *s, FILE *f), (s, f))
PTR(FILE *, fdopen, (int f, const char *m), (f, m))
PTR(void *, malloc, (size_t n), (n))
PTR(char *, strdup, (const char *s), (s))
PTR(size_t, fwrite, (const void *p, size_t a, size_t b, FILE *f), (p, a, b, f))
int __real_rename(const char *a, const char *b);
int __wrap_rename(const char *a, const char *b);
int __wrap_rename(const char *a, const char *b) {
    if (fail_rename) { errno = EXDEV; return -1; }
    int r = __real_rename(a, b);
    if (r == 0) leave();
    return r;
}
void __real_free(void *p);
void __wrap_free(void *p);
void __wrap_free(void *p) { __real_free(p); leave(); }
int __wrap_snprintf(char *out, size_t size, const char *format, ...);
int __wrap_snprintf(char *out, size_t size, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    int r = vsnprintf(out, size, format, ap);
    va_end(ap);
    leave();
    return r;
}
unsigned __wrap_pc_old_page(void);
unsigned __wrap_pc_old_page(void) { leave(); return 1252; }
int pc_old_name(unsigned page, const char *s, char *out, size_t size) { (void)page; (void)s; (void)out; (void)size; return -1; }
PcPathThere pc_path_there(const char *path) { (void)path; return PC_PATH_UNKNOWN; }
int pc_user_renderer_available(const char *name) { return strcmp(name, "auto") == 0; }

/* PATH LEFT DISC FAIL_RENAME: the launcher's load (it makes nothing) and its save */
int main(int argc, char **argv) {
    static PcUserConfig config;
    char err[512] = "";
    if (argc != 5) return 3;
    if (pc_user_config_load(argv[1], &config, NULL, err, sizeof(err)) != 0) pc_user_config_init(&config);
    strcpy(config.disc, argv[3]);
    fail_rename = atoi(argv[4]);
    calls = 0;
    left = atoi(argv[2]);
    int r = pc_user_config_save(argv[1], &config, err, sizeof(err));
    left = -1;
    printf("%d calls\n%s\n", calls, r == 0 ? "saved" : err);
    return r != 0;
}
'''


@pytest.fixture(scope="module")
def disturbed_save(tmp_path_factory):
    work = tmp_path_factory.mktemp("disturbed-save")
    (work / "probe.c").write_text(DISTURBED_SAVE)
    # -fno-builtin without optimisation: each call in the source is a call that --wrap sees
    p = run(["gcc", "-std=gnu17", "-O0", "-fno-builtin", "-U_FORTIFY_SOURCE", "-Wall", "-Wextra", "-Werror", "-DPC_OLD_PATH_TEST",
             "-Isrc/pc/game", work / "probe.c", "src/pc/game/user_config.c", "src/pc/game/user_paths.c",
             "src/pc/features/options/option_table.c", *(f"-Wl,--wrap={name}" for name in DISTURBED), "-o", work / "probe"], cwd=ROOT)
    assert p.returncode == 0, p.stderr
    return work / "probe"


LEFT = [-1, 0, errno.ENOENT, errno.EACCES, errno.EEXIST]


@pytest.mark.parametrize("left", LEFT)
def test_first_save_whatever_errno_the_calls_leave(disturbed_save, tmp_path, left):
    """m7-inierr20a: a new player on Windows could not start: "cannot open config ...: No error"."""
    path = tmp_path / "new/mml-pc/config-2.0.ini"
    p = run([disturbed_save, path, left, "/discs/game.chd", 0])
    assert p.returncode == 0 and p.stdout.endswith("saved\n"), p.stdout
    assert int(p.stdout.split()[0]) > 20
    assert "disc=/discs/game.chd\n" in path.read_text() and os.listdir(path.parent) == [path.name]


@pytest.mark.parametrize("left", LEFT)
def test_a_failed_save_tells_its_own_reason(disturbed_save, tmp_path, left):
    (tmp_path / "file").write_text("x")
    path = tmp_path / "file/config-2.0.ini"        # not a missing file: its folder is a file
    p = run([disturbed_save, path, left, "/discs/game.chd", 0])
    assert p.returncode == 1 and p.stdout.splitlines()[1] == f"cannot open config {path}: {os.strerror(errno.ENOTDIR)}"
    path = tmp_path / "config-2.0.ini"
    path.write_text("[game]\nscale=3\n")
    p = run([disturbed_save, path, left, "/discs/game.chd", 1])
    assert p.returncode == 1 and p.stdout.splitlines()[1] == f"cannot save config {path}: {os.strerror(errno.EXDEV)}"
    assert path.read_text() == "[game]\nscale=3\n" and sorted(os.listdir(tmp_path)) == ["config-2.0.ini", "file"]
