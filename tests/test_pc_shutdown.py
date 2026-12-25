"""Real frontend/audio shutdown with dummy SDL drivers and synthetic frames; no disc.

Uses the configured game's compile/link commands so normal and sanitizer builds exercise
the same runtime libraries as pc_game. Build with make pc (and make pc-san) first.
"""
import os
from pathlib import Path
import shlex
import signal
import subprocess

import pytest

ROOT = Path(__file__).resolve().parents[1]


def run(args, **kwargs):
    return subprocess.run(args, cwd=ROOT, capture_output=True, text=True, timeout=60, **kwargs)


@pytest.fixture(scope="module", params=["pc", "pc-san"])
def shutdown_probe(request, tmp_path_factory):
    build = Path("build") / request.param
    if not (ROOT / build / "pc_game").is_file():
        pytest.skip(f"make {request.param} first")
    # The probe compiles today's pc_main.c but links the build's libraries: a stale build mixes the two (a -6 abort at SDL_Quit, 2026-11-12).
    dry = run(["ninja", "-f", str(build / "build.ninja"), "-n", str(build / "pc_game")])
    if dry.returncode != 0 or "no work to do" not in dry.stdout:
        pytest.fail(f"{build} is older than its sources: make {request.param} first")
    work = tmp_path_factory.mktemp(f"shutdown-{request.param}")
    source, obj, program = work / "probe.c", work / "probe.o", work / "probe"
    source.write_text(r'''
#define main pc_game_entry
#include "src/pc/game/pc_main.c"
#undef main
#include <SDL3/SDL.h>
#include <assert.h>
#include <signal.h>

/* Check the actual owner and SDL state at the video shutdown boundary. */
void __real_SDL_Quit(void);
void __wrap_SDL_Quit(void) {
    assert(audio == NULL);
    assert(!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO));
    puts("probe: audio closed before SDL_Quit");
    __real_SDL_Quit();
}

int main(int argc, char **argv) {
    PcFrontendOptions options;
    SDL_Event event = {0};
    char err[256];
    assert(argc == 2);
    pc_frontend_options_init(&options);
    options.window = 1;
    frontend = pc_frontend_start(&options, PC_REPO_ROOT, NULL, 0, err, sizeof(err));
    assert(frontend != NULL);
    pc_cardhost_install();
    audio = pc_audio_open(1, 0, NULL, err, sizeof(err));
    assert(audio != NULL && pc_audio_stats(audio).device);
    assert(atexit(close_audio) == 0);
    pc_clock_reset();
    pc_sound_reset();
    pc_audio_install(audio);
    pc_clock_advance(3 * 150);
    assert(pc_clock_vblanks() == 3);
    if (strcmp(argv[1], "fatal") == 0) {
        ps1_fatal("shutdown probe deliberate fatal");
    }
    if (strcmp(argv[1], "sigint") == 0 || strcmp(argv[1], "sigterm") == 0) {
        raise(strcmp(argv[1], "sigint") == 0 ? SIGINT : SIGTERM);
        return 98;
    }
    if (strcmp(argv[1], "frames") == 0) {
        frame_limit = 3;
        on_frames_reached();
    }
    if (strcmp(argv[1], "repeat") == 0) {
        close_audio();
        close_audio(); /* the registered handler will also run again */
    }
    if (strcmp(argv[1], "escape") == 0) {
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDLK_ESCAPE;
        event.key.scancode = SDL_SCANCODE_ESCAPE;
        event.key.down = true;
        assert(SDL_PushEvent(&event));
        pc_clock_advance(60 * 150);
        assert(pc_clock_vblanks() == 63);
        puts("probe: alive 60 vblanks after Escape");
        event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    } else if (strcmp(argv[1], "quit") == 0) {
        event.type = SDL_EVENT_QUIT;
    } else {
        event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    }
    assert(SDL_PushEvent(&event));
    pc_clock_advance(150); /* on_vblank -> pc_video_pump -> exit(0) */
    return 99; /* reaching here means the event did not close the frontend */
}
''')
    main_obj = str(build / "obj/src/pc/game/pc_main.o")
    commands = run(["ninja", "-f", str(build / "build.ninja"), "-t", "commands", str(build / "pc_game")])
    assert commands.returncode == 0, commands.stderr
    lines = commands.stdout.splitlines()
    compile_args = shlex.split(next(line for line in lines if f"-o {main_obj}" in line))
    compile_args[compile_args.index("src/pc/game/pc_main.c")] = str(source)
    compile_args[compile_args.index("-o") + 1] = str(obj)
    compile_args[compile_args.index("-MF") + 1] = str(work / "probe.d")
    compile_args += ["-I.", "-Ibuild/pc/sdl3/install/include"]
    result = run(["nice", "-n", "19", *compile_args])
    assert result.returncode == 0, result.stderr
    # The generated link command's sole substitution is pkg-config for pinned SDL.
    link_text = lines[-1]
    pkg = "$(PKG_CONFIG_PATH=build/pc/sdl3/install/lib/pkgconfig pkg-config --static --libs sdl3)"
    sdl = run(["pkg-config", "--static", "--libs", "sdl3"],
              env={**os.environ, "PKG_CONFIG_PATH": str(ROOT / "build/pc/sdl3/install/lib/pkgconfig")})
    assert sdl.returncode == 0, sdl.stderr
    assert pkg in link_text
    link_args = shlex.split(link_text.replace(pkg, sdl.stdout.strip()))
    link_args[link_args.index(main_obj)] = str(obj)
    link_args[link_args.index("-o") + 1] = str(program)
    link_args += ["-Wl,--wrap=SDL_Quit"]
    result = run(["nice", "-n", "19", *link_args])
    assert result.returncode == 0, result.stderr
    return program


@pytest.mark.parametrize("event", ["escape", "close", "quit", "repeat"])
def test_event_shutdown_orders_audio_before_sdl_quit(shutdown_probe, event):
    result = run([str(shutdown_probe), event], env={**os.environ,
                 "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
                 "ASAN_OPTIONS": "detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1",
                 "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1"})
    assert result.returncode == 0, (result.returncode, result.stdout, result.stderr)
    assert "pc_game: window closed" in result.stdout
    if event == "escape":
        assert "probe: alive 60 vblanks after Escape" in result.stdout
    assert result.stdout.count("probe: audio closed before SDL_Quit") == 1
    assert result.stderr.count("pc_game: audio:") == 2
    assert "Sanitizer" not in result.stderr and "runtime error:" not in result.stderr


def default_termination_signals():
    """The probe starts with SIGINT/SIGTERM at their defaults. A shell runs a background job (`( pytest ... ) &`, the
    gate's shards) with SIGINT ignored; that is inherited across exec, and the card host keeps an ignored signal ignored
    (a background job's choice), so raise(SIGINT) returned and the probe exited 98 (m7-pyfix1)."""
    signal.signal(signal.SIGINT, signal.SIG_DFL)
    signal.signal(signal.SIGTERM, signal.SIG_DFL)


@pytest.mark.parametrize("route,code,message", [
    ("frames", 0, "pc_game: frames 3 reached"),
    ("sigint", -signal.SIGINT, ""),
    ("sigterm", -signal.SIGTERM, ""),
    ("fatal", -signal.SIGABRT, "ps1: shutdown probe deliberate fatal"),
])
def test_other_exit_routes_keep_their_documented_status(shutdown_probe, route, code, message):
    result = run([str(shutdown_probe), route], preexec_fn=default_termination_signals, env={**os.environ,
                 "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
                 "ASAN_OPTIONS": "detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1",
                 "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1"})
    output = result.stdout + result.stderr
    assert result.returncode == code, (result.returncode, output)
    assert message in output
    assert "Sanitizer" not in output and "runtime error:" not in output
    if code == 0:
        assert "probe: audio closed before SDL_Quit" in output


def test_an_inherited_ignored_sigint_stays_ignored(shutdown_probe):
    def ignore_sigint():
        default_termination_signals()
        signal.signal(signal.SIGINT, signal.SIG_IGN)
    result = run([str(shutdown_probe), "sigint"], preexec_fn=ignore_sigint, env={**os.environ,
                 "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy", "SDL_RENDER_DRIVER": "software",
                 "ASAN_OPTIONS": "detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1",
                 "UBSAN_OPTIONS": "halt_on_error=1:print_stacktrace=1"})
    output = result.stdout + result.stderr
    assert result.returncode == 98, (result.returncode, output)    # raise() returned: neither SDL nor the card host took it
    assert "Sanitizer" not in output and "runtime error:" not in output
