"""Hidden X11 focus twins. Run in a disposable MJS GPU image checkout after make pc.

Use a private X server and the real game, sound callback, card and window. Instrument
the game only in the job to sample RAM and drive a repeatable pad at pass boundaries.
"""
import ctypes as ct
import os
from pathlib import Path
import random
import subprocess
import tempfile
import time

from gpu_run import hidden_screen

GAME = "build/pc/pc_game"
END = 950


def instrument(points, seed):
    """Build a test executable in the disposable checkout. Restore the source even on failure."""
    originals = {}

    def insert(name, anchor, code):
        path = Path("src/pc") / name
        source = path.read_text()
        originals.setdefault(path, source)
        if source.count(anchor) != 1:
            raise ValueError(f"missing or ambiguous probe site {anchor}")
        path.write_text(source.replace(anchor, code + "\n" + anchor))

    try:
        insert("sdl/video.c", "    pc_input_attach(v->window);", r"""
    fprintf(stderr, "XID %llu\n", (unsigned long long)SDL_GetNumberProperty(
        SDL_GetWindowProperties(v->window), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));""")
        insert("game/pc_main.c", "    on_feature_pass(ev);", r"""
    unsigned hash = 2166136261u;
    for (unsigned i = 0; i < PS1_RAM_SIZE; ++i) hash = (hash ^ ps1ram[i]) * 16777619u;
    fprintf(stderr, "STATE %u %u %u %u %d %u %u %08x\n", ev->pass, ev->cd, ev->since,
            pc_clock_vblanks(), (int)Game_stage, Game_work[0], Game_work[1], hash);
    if (FOCUS_POINTS) {
        fprintf(stderr, "SWITCH %u\n", ev->pass);
        if (getchar() != 'y') abort();
    }
    if (ev->pass == 1) {
        char why[256];
        pc_pad_set_source(NULL);
        if (pc_pad_script_add_file("config/pc_play_area2.press", why, sizeof(why)) <= 0) abort();
    }
""".replace("FOCUS_POINTS", " || ".join(f"ev->pass == {p}" for p in points)))
        insert("game/pc_main.c", "        if (changed && mask) pc_glyph_script_pad();", """
            static unsigned rng = SEED;
            rng = rng * 1664525u + 1013904223u;
            if (ev->pass > 830) {
                changed = 1;
                if (rng & 0x40000) mask |= (rng & 0x80000) ? PC_PAD_LEFT : PC_PAD_RIGHT;
            }
""".replace("SEED", str(seed)))
        insert("game/frontend.c", "        int result = pc_video_wait_focus", r"""
        PcAudioStats before = pc_audio_stats(f->audio);
        uint64_t start = pc_video_ticks_ms();
        unsigned pass = pc_hooks_frames_completed(), field = pc_clock_vblanks();
        uint64_t wall = stamp(CLOCK_MONOTONIC), cpu = stamp(CLOCK_PROCESS_CPUTIME_ID);""")
        insert("game/frontend.c", "        pc_audio_pause(f->audio, 0);", r"""
        PcAudioStats after = pc_audio_stats(f->audio);
        fprintf(stderr, "WAIT %u %u %u %u %llu %llu %llu %llu %llu %d\n", pass + 1,
                pc_hooks_frames_completed() - pass, pc_clock_vblanks() - field,
                (unsigned)(pc_video_ticks_ms() - start), (unsigned long long)(after.frames_device - before.frames_device),
                (unsigned long long)(after.frames_in - before.frames_in),
                (unsigned long long)((stamp(CLOCK_MONOTONIC) - wall) / 1000000),
                (unsigned long long)((stamp(CLOCK_PROCESS_CPUTIME_ID) - cpu) / 1000000),
                (unsigned long long)before.frames_device, after.device);""")
        subprocess.run(["ninja", "-j4", "-f", "build/pc/build.ninja", GAME], check=True)
    finally:
        for path, source in originals.items():
            path.write_text(source)


def run(folder, screen, mode, scheme, points):
    x = ct.CDLL("libX11.so.6")
    x.XOpenDisplay.restype = ct.c_void_p
    display = ct.c_void_p(x.XOpenDisplay(screen.encode()))
    if not display:
        raise RuntimeError("no X server")

    def focus(w):
        x.XSetInputFocus(display, ct.c_ulong(w), 2, 0)
        x.XSync(display, 0)

    name = f"{folder.name}-{scheme}-{mode}.mcd"
    cmd = [GAME, "--window", "--scale", "1", "--chd", "disks/us/MEGAMAN_LEGENDS.chd",
           "--option", f"controls.scheme={scheme}", "--option", "game.pause_background=" + ("off" if mode == "off" else "on"),
           "--trace-state", "--save-at", f"pass:{END}", "0", "--save-card", name]
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER="x11", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software")
    states, switches, waits = [], [], []
    window = None
    with subprocess.Popen(cmd, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as game:
        try:
            for line in game.stdout:
                if line.startswith("XID "):
                    window = int(line.split()[1])
                    if not window:
                        raise ValueError("no X11 window")
                    focus(window)
                elif line.startswith("STATE "):
                    if int(line.split()[1]) != len(states) + 1:
                        raise ValueError("missing pass " + line)
                    states.append(line.strip())
                elif line.startswith("SWITCH "):
                    switches.append(int(line.split()[1]))
                    if mode != "control":
                        focus(1)  # PointerRoot is unsuitable when the mouse is over the game
                        focus(0)  # None, even with the pointer inside
                    game.stdin.write("y")
                    game.stdin.flush()
                    if mode != "control":
                        time.sleep(0.7)
                        focus(window)
                elif line.startswith("WAIT "):
                    print(line.strip(), flush=True)
                    waits.append(list(map(int, line.split()[1:])))
                elif not states or any(token in line for token in ("saved ", "stage visit", "main state", "audio:", "video=", "error", "failed")):
                    print(line.strip()[:240], flush=True)
            if game.wait() or not window or len(states) != END or switches != points:
                raise ValueError(f"{mode} exit={game.returncode} states={len(states)} switches={switches}")
        finally:
            if game.poll() is None:
                game.kill()
            x.XCloseDisplay(display)
    card = Path("build/pc/cards") / name
    if card.stat().st_size != 131072:
        raise ValueError("incomplete save")
    return states, waits, card.read_bytes()


def compare(control, trial, points):
    states, waits, card = trial
    for expected, actual in zip(control[0], states, strict=True):
        if expected != actual:
            raise ValueError(f"first difference {expected} vs {actual}")
    if card != control[2]:
        raise ValueError("save differs")
    if [row[0] for row in waits] != points:
        raise ValueError(f"wrong pause passes: {len(waits)} waits, expected {points}")
    for p, passes, fields, timer, consumed, produced, wall, cpu, played, device in waits:
        if passes or fields or timer > 5 or consumed or produced or wall < 400 or cpu > wall // 3 or not device or not played:
            raise ValueError(f"pause failed at pass {p}")


def main():
    if not os.environ.get("MJS_CPUS"):
        raise RuntimeError("use a disposable MJS job")
    seed = 251225
    rng = random.Random(seed)
    points = [rng.randrange(a, b) for a, b in [(50, 100), (320, 350), (490, 590), (770, 810), (850, 930)]] + [END]
    print(f"seed={seed} focus passes={points}", flush=True)
    instrument(points, seed)
    with tempfile.TemporaryDirectory(dir="build") as tmp, hidden_screen(Path(tmp)) as (screen, _):
        for scheme in ["1.0", "2.0"]:
            control = run(Path(tmp), screen, "control", scheme, points)
            if control[1]:
                raise ValueError("unexpected pause")
            for mode in ["off", "on"]:
                trial = run(Path(tmp), screen, mode, scheme, points)
                compare(control, trial, points if mode == "on" else [])
                print(f"PASS scheme={scheme} mode={mode} passes={END}", flush=True)
                if mode == "off":
                    try:
                        compare(control, trial, points)
                    except ValueError as exc:
                        print("planted disabled pause:", exc, flush=True)
                    else:
                        raise ValueError("missed disabled pause")


if __name__ == "__main__":
    main()
