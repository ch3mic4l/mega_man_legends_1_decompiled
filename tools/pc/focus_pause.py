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


def instrument(seed):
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
    if (getenv("FOCUS_FAST")) v->pace = 0;
    fprintf(stderr, "XID %llu\n", (unsigned long long)SDL_GetNumberProperty(
        SDL_GetWindowProperties(v->window), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));""")
        insert("sdl/video.c", "    while (pc_video_background(v)) {", r"""
    SDL_Event noise = {0};
    noise.type = SDL_EVENT_KEY_DOWN;
    noise.key.down = true;
    noise.key.scancode = SDL_SCANCODE_ESCAPE;
    if (!SDL_PushEvent(&noise)) abort();
    noise.key.scancode = SDL_SCANCODE_Z;
    if (!SDL_PushEvent(&noise)) abort();
    if (getenv("FOCUS_CLOSE")) {
        SDL_Event close = {0};
        close.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
        fprintf(stderr, "CLOSE in background\n");
        if (!SDL_PushEvent(&close)) abort();
    }""")
        insert("sdl/video.c", "    background_ms += SDL_GetTicks() - start;", r"""
    if (v->escape || pc_video_buttons(v)) {
        fprintf(stderr, "stray background input\n");
        abort();
    }""")
        insert("game/pc_main.c", "    on_feature_pass(ev);", r"""
    if (getenv("FOCUS_WEAPON") && ev->pass >= 1395) {
        /* Equip as in tests/pc_lock_live.c, one load per game. */
        extern void Stage_sync_player_sounds(void);
        unsigned slot = atoi(getenv("FOCUS_WEAPON"));
        u8 *player = (u8 *)Player_work;
        if (ev->pass == 1395) {
            player[0x170] = player[0x172] = slot;
            Stage_sync_player_sounds();
            player[0x44F] = 1;
            player[0x4FA + slot * 8] = 200;
            player[0x4FB + slot * 8] = 0;
        }
        if (ev->pass == 1510 && (player[0x170] != slot || player[0x172] != slot || Game_work[0] != 3)) abort();
    }
    unsigned long long hash = 14695981039346656037ull;
    for (unsigned i = 0; i < PS1_RAM_SIZE; i += 8) {
        unsigned long long word;
        memcpy(&word, ps1ram + i, sizeof(word));
        hash = (hash ^ word) * 1099511628211ull;
    }
    fprintf(stderr, "STATE %u %u %u %u %d %u %u %016llx\n", ev->pass, ev->cd, ev->since,
            pc_clock_vblanks(), (int)Game_stage, Game_work[0], Game_work[1], hash);
    char needle[32];
    if (getenv("FOCUS_ADVANCE")) {
        snprintf(needle, sizeof(needle), ",%u,", ev->pass - 1);
        if (strstr(getenv("FOCUS_POINTS"), needle)) {
            fprintf(stderr, "REFOCUS\n");
            if (getchar() != 'y') abort();
        }
    }
    snprintf(needle, sizeof(needle), ",%u,", ev->pass);
    if (strstr(getenv("FOCUS_POINTS"), needle)) {
        if (getenv("FOCUS_OPTIONS") && ev->pass == 2140 && !pc_options_screen_up()) abort();
        fprintf(stderr, "AT %u cd=%u+%u stage=%d main=%d/%d title=%d screen=%d skip=%d/%.3f\n",
                ev->pass, ev->cd, ev->since, (int)Game_stage, Game_work[0], Game_work[1],
                Title_task_rec.b.state, input_screen(), pc_skip_state().show, pc_skip_state().progress);
        fprintf(stderr, "SWITCH %u\n", ev->pass);
        if (getchar() != 'y') abort();
    }
    if (ev->pass == 1 && !getenv("FOCUS_NATIVE")) {
        char why[256];
        pc_pad_set_source(NULL);
        if (pc_pad_script_add_file(getenv("FOCUS_ROUTE"), why, sizeof(why)) <= 0) abort();
    }
""")
        insert("game/pc_main.c", "    return skip_window ? pc_input_ok_held()", """
    if (getenv("FOCUS_HOLD")) return pc_pad_mask() & PC_PAD_CROSS;""")
        insert("game/pc_main.c", "        if (changed && mask) pc_glyph_script_pad();", """
            if (getenv("FOCUS_HOLD") && ev->pass >= 13800 && ev->pass <= 13839) {
                mask = ev->pass < 13806 ? PC_PAD_START : (ev->pass >= 13815 && ev->pass < 13839 ? PC_PAD_CROSS : 0);
                changed = 1;
            }
            static unsigned rng = SEED;
            rng = rng * 1664525u + 1013904223u;
            if (ev->pass > 830 && getenv("FOCUS_RANDOM")) {
                changed = 1;
                if (rng & 0x40000) mask |= (rng & 0x80000) ? PC_PAD_LEFT : PC_PAD_RIGHT;
            }
""".replace("SEED", str(seed)))
        # Quit holds the pass loop. Use a separate switch marker inside the question,
        # then dismiss it with No after pumping the window in all three twins.
        insert("game/frontend.c", "        pump_window(f);\n        u16 held", r"""
        if (getenv("FOCUS_QUIT")) {
            fprintf(stderr, "SWITCH 0\n");
            if (getchar() != 'y') abort();
            pump_window(f);
            if (getenv("FOCUS_ADVANCE")) {
                fprintf(stderr, "REFOCUS\n");
                if (getchar() != 'y') abort();
            }
            break;
        }""")
        insert("game/frontend.c", "        int result = pc_video_wait_focus", r"""
        PcAudioStats before = pc_audio_stats(f->audio);
        unsigned presented = pc_video_presented(f->video);
        uint64_t start = pc_video_ticks_ms();
        unsigned pass = pc_hooks_frames_completed(), field = pc_clock_vblanks();
        uint64_t wall = stamp(CLOCK_MONOTONIC), cpu = stamp(CLOCK_PROCESS_CPUTIME_ID);""")
        insert("game/frontend.c", "        pc_audio_pause(f->audio, 0);", r"""
        PcAudioStats after = pc_audio_stats(f->audio);
        if (pc_video_presented(f->video) == presented) ps1_fatal("no background repaint");
        fprintf(stderr, "WAIT %u %u %u %u %llu %llu %llu %llu %llu %d\n", getenv("FOCUS_QUIT") ? 0 : pass + 1,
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


def run(folder, screen, mode, scheme, points, route, end, *, extra=(), fast=True):
    x = ct.CDLL("libX11.so.6")
    x.XOpenDisplay.restype = ct.c_void_p
    display = ct.c_void_p(x.XOpenDisplay(screen.encode()))
    if not display:
        raise RuntimeError("no X server")

    def focus(w):
        x.XSetInputFocus(display, ct.c_ulong(w), 2, 0)
        x.XSync(display, 0)

    name = f"{folder.name}-{route}-{scheme}-{mode}.mcd"
    cmd = [GAME, "--window", "--scale", "1", "--chd", "disks/us/MEGAMAN_LEGENDS.chd",
           "--option", f"controls.scheme={scheme}", "--option", "game.pause_background=" + ("off" if mode == "off" else "on"),
           "--trace-state", "--save-at", f"pass:{end}", "2" if route == "savepoint" else "0", "--save-card", name, *extra]
    env = dict(os.environ, DISPLAY=screen, SDL_VIDEO_DRIVER="x11", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software")
    env["FOCUS_POINTS"] = "," + ",".join(map(str, points)) + ","
    env["FOCUS_ROUTE"] = f"config/pc_play_{route}.press"
    if route.startswith("weapon"):
        env["FOCUS_WEAPON"] = route[6:]
        press = folder / "armed.press"
        press.write_text(Path("config/pc_play_death.press").read_text() + "\npass:1490 TRIANGLE,40\n")
        env["FOCUS_ROUTE"] = str(press)
    if route in ("market", "shop", "intro"):
        press = folder / (route + ".press")
        script = "cd:9+400 START,6\ncd:9+700 CROSS,6\n"
        if route == "intro":
            script = "pass:9000 START,6\n"
        if route == "shop":
            script = Path("config/pc_play_seg_maingate_ending.press").read_text()
            script += "\npass:5300 UP,28\npass:5350 CIRCLE,6\npass:5400 CIRCLE,6\npass:5450 CIRCLE,6\n"
            script += "".join(f"pass:{n} CROSS,5\n" for n in range(5550, 6250, 65))
        press.write_text(script)
        env["FOCUS_ROUTE"] = str(press)
    if route == "skip":
        env["FOCUS_ROUTE"] = "config/pc_play_kattelox.press"
        env["FOCUS_HOLD"] = "1"
    if route in ("map", "items", "parts", "options", "action", "quit"):
        # vk_scale.sh entry, with the extra Quit row from test_options_live.py.
        if route == "quit":
            env["FOCUS_QUIT"] = "1"
            env["FOCUS_POINTS"] = ","
        if route == "options":
            env["FOCUS_OPTIONS"] = "1"
        press = folder / (route + ".press")
        base = Path("config/pc_play_area2.press").read_text().splitlines()[:69]
        inputs = {"map": [(1900, "SELECT")], "items": [(1980, "DOWN")],
                  "parts": [(1980, "DOWN"), (2020, "DOWN")],
                  "quit": [(1980, "UP"), (2020, "UP")],
                  "options": [(1980, "UP"), (2000, "UP"), (2020, "UP")],
                  "action": [(1900, "UP"), (1910, "SQUARE"), (1960, "L1+R1"), (2000, "R2"), (2010, "TRIANGLE")]}
        keys = inputs[route]
        if route not in ("map", "action"):
            keys = [(1900, "START"), *keys, (2060, "CROSS")]
        press.write_text("\n".join(base + [f"pass:{p} {k},6" for p, k in keys]) + "\n")
        env["FOCUS_ROUTE"] = str(press)
    if fast:
        env["FOCUS_FAST"] = "1"
    if route == "area2":
        env["FOCUS_RANDOM"] = "1"
    states, switches, waits = [], [], []
    if mode == "close":
        env["FOCUS_CLOSE"] = "1"
    if mode in ("off", "auto"):
        env["FOCUS_ADVANCE"] = "1"
    closed = entered = held = False
    window = None
    with subprocess.Popen(cmd, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as game:
        try:
            for line in game.stdout:
                if line.startswith("XID "):
                    window = int(line.split()[1])
                    if not window:
                        raise ValueError("no X11 window")
                    focus(window)
                elif line.startswith("CLOSE in background"):
                    entered = True
                elif line.startswith("pc_game: window closed"):
                    closed = True
                elif line.startswith("AT ") and route == "skip":
                    print(line.strip(), flush=True)
                    held |= "skip=1/" in line and float(line.split("/")[-1]) > 0
                elif line.startswith("STATE "):
                    if int(line.split()[1]) != len(states) + 1:
                        raise ValueError("missing pass " + line)
                    states.append(line.strip())
                elif line.startswith("REFOCUS"):
                    focus(window)
                    game.stdin.write("y")
                    game.stdin.flush()
                elif line.startswith("SWITCH "):
                    switches.append(int(line.split()[1]))
                    if mode != "control":
                        focus(0)  # None, even with the pointer inside
                    game.stdin.write("y")
                    game.stdin.flush()
                    if mode == "on":
                        if route == "action":
                            x.XUnmapWindow(display, ct.c_ulong(window))
                            x.XSync(display, 0)
                        time.sleep(0.2)
                        if route == "action":
                            x.XMapWindow(display, ct.c_ulong(window))
                        x.XResizeWindow(display, ct.c_ulong(window), 400 + 32 * (len(switches) % 2), 320)
                        x.XSync(display, 0)
                        time.sleep(0.5)
                        focus(window)
                elif line.startswith("WAIT "):
                    print(line.strip(), flush=True)
                    waits.append(list(map(int, line.split()[1:])))
                elif any(token in line for token in ("AT ", "saved ", "audio: output:", "error", "failed", "fatal", "repaint", "Aborted", "stray")):
                    print(line.strip()[:240], flush=True)
            if mode == "close":
                if game.wait() or not entered or not closed or switches != points or len(states) != points[0]:
                    raise ValueError("did not close in background")
                print("PASS close while paused", flush=True)
                return
            if route == "skip" and not held:
                raise ValueError("never reached held skip prompt")
            if game.wait() or not window or len(states) != end or switches != points:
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


def faults(control, trial, points):
    states, waits, card = trial
    for label, broken in [
        ("half run", (states[:len(states)//2], waits, card)),
        ("RAM", (states[:-1] + [states[-1] + "!"], waits, card)),
        ("save", (states, waits, card[:-1] + bytes([card[-1] ^ 1]))),
        ("lost focus", (states, waits[1:], card)),
    ]:
        try:
            compare(control, broken, points)
        except ValueError as exc:
            print("planted", label, exc, flush=True)
        else:
            raise ValueError("missed " + label)
    for i, label in enumerate("pass vblank timer device mixer wall CPU played open".split(), 1):
        row = waits[0].copy()
        row[i] = 0 if i in (6, 8, 9) else 900
        try:
            compare(control, (states, [row, *waits[1:]], card), points)
        except ValueError as exc:
            print("planted", label, exc, flush=True)
        else:
            raise ValueError("missed " + label)


def main():
    if not os.environ.get("MJS_CPUS"):
        raise RuntimeError("use a disposable MJS job")
    seed = int(os.environ.get("FOCUS_SEED", "251225"))
    rng = random.Random(seed)
    points = [rng.randrange(a, b) for a, b in [(50, 100), (320, 350), (490, 590), (770, 810), (850, 930)]] + [END]
    print(f"seed={seed} focus passes={points}", flush=True)
    instrument(seed)
    with tempfile.TemporaryDirectory(dir="build") as tmp, hidden_screen(Path(tmp)) as (screen, _):
        folder = Path(tmp)
        # Keep one client alive across game exits so Xvfb never resets between runs.
        x = ct.CDLL("libX11.so.6")
        x.XOpenDisplay.restype = ct.c_void_p
        anchor = ct.c_void_p(x.XOpenDisplay(screen.encode()))
        if not anchor:
            raise RuntimeError("no X server")
        cases = [
            ("area2", s, points, END, []) for s in ("1.0", "2.0")
        ] + [
            (page, "1.0", [1940, 2010, 2140], 2180, []) for page in ("items", "parts", "options", "map")
        ] + [
            (f"weapon{slot}", "1.0", [1510], 1560, []) for slot in range(2, 14)
        ] + [
            ("intro", "2.0", [250, 950, 2090, 4190, 5600, 7100], 7400, []),
            ("market", "1.0", [8000], 8000, ["--save-stage", "4", "--save-entry", "1", "--save-pos", "-52,-1,317,0"]),
            ("shop", "1.0", [5308, 5500, 5950, 6250], 6410, ["--save-card-from", str(folder / "shop.mcd")]),
            ("skip", "1.0", [13838], 13900, ["--skip-cutscene"]),
            ("quit", "1.0", [0], 2180, []),
            ("action", "1.0", [1904, 1916, 1965, 2005, 2015], 2080, []),
            ("death", "1.0", [230, 400, 729, 750, 1360, 1520, 2800, 4300, 6800], 6950, []),
            ("city_northgate", "1.0", [505, 710, 1385, 3000, 11900, 13200, 15500, 19500,
                                       23500, 27800, 33000, 34600, 35600], 36800, []),
            ("citygate", "1.0", [26560], 26560, ["--save-stage", "3", "--save-entry", "1",
                "--save-pos", "-3306,-1,1664,1024", "--save-car", "3,1"]),
            ("savepoint", "1.0", [1050, 1500, 2500, 4400, 5700, 6500, 7400, 7900, 8200, 8500, 8750, 9200, 9700, 10550, 10930, 11005, 11030, 11570], 11700,
             ["--save-card-from", f"build/pc/cards/{folder.name}-citygate-1.0-control.mcd"]),
        ]
        routes = {case[0] for case in cases}
        selected = set(os.environ["FOCUS_CASES"].split(",")) if "FOCUS_CASES" in os.environ else routes
        if selected - routes or not selected - {"market", "citygate"}:
            raise ValueError(f"invalid focus cases {selected}")
        for route, scheme, points, end, extra in cases:
            if route not in selected:
                continue
            print(f"CASE {route} {scheme} {end}", flush=True)

            def play(mode):
                return run(folder, screen, mode, scheme, points, route, end, extra=extra, fast=route != "area2")

            if route == "area2" and scheme == "1.0":
                run(folder, screen, "close", scheme, [90], route, END)
                automated = run(folder, screen, "auto", scheme, [90, 180], route, 260,
                                extra=["--frames", "300"])
                if automated[1]:
                    raise ValueError("automated window paused")
                env = dict(os.environ, FOCUS_NATIVE="1", FOCUS_POINTS=",")
                headless = subprocess.run([GAME, "--chd", "disks/us/MEGAMAN_LEGENDS.chd",
                                           "--option", "game.pause_background=on", "--frames", "260"],
                                          env=env, text=True, capture_output=True, timeout=60, check=True)
                if "frames 260 reached" not in headless.stdout or "WAIT " in headless.stderr:
                    raise ValueError("headless run did not advance")
                print("PASS automated and headless", flush=True)
            control = play("control")
            if control[1]:
                raise ValueError("unexpected pause")
            if route == "market":
                subprocess.run([".venv/bin/python", "tools/pc/story_card.py",
                                f"build/pc/cards/{folder.name}-market-1.0-control.mcd", str(folder / "shop.mcd"),
                                "--chapter", "10", "--equipment", "maingate"], check=True)
                continue
            if route == "citygate":
                continue  # just the seed card for the in-game save
            if route == "savepoint" and control[2][266:286].rstrip(b"\0") != b"BASLUS-00603-DASH01":
                raise ValueError("game did not write file 2")
            for mode in ["off", "on"]:
                trial = play(mode)
                compare(control, trial, points if mode == "on" else [])
                print(f"PASS route={route} scheme={scheme} mode={mode} passes={end}", flush=True)
                if mode == "on" and route == "area2":
                    faults(control, trial, points)
                if mode == "off":
                    try:
                        compare(control, trial, points)
                    except ValueError as exc:
                        print("planted disabled pause:", exc, flush=True)
                    else:
                        raise ValueError("missed disabled pause")
        x.XCloseDisplay(anchor)


if __name__ == "__main__":
    main()
