#!/usr/bin/env python3
"""A test command on the real graphics card, inside a `tools/mjs/run.py --gpu` job (docs/mjs.md, "GPU jobs"; m7-gpujobs20a).

    .venv/bin/python tools/pc/gpu_run.py [--selftest] [--window-manager | --desktop] [--screen WxH] [--asked-only] [-- CMD ARG ...]

It starts a hidden screen (Xvfb: a real X11 window and swapchain, so the shipped presenter is what runs),
names the card by `nvidia-smi` and runs CMD. Every run of the game CMD starts (game_run.run, skip_compare.py) is judged by the game's
own lines: the device that draws AND the device that shows must be that card, from the start to the end. A fall back to the
standard or original renderer, a CPU driver in either place, or a line that is missing or cannot be read fails that run, and one
failed run fails the whole. Runs that ask for the original renderer are not judged and do not count. A program of this checkout's build/
that was started with `--renderer vulkan` or `shadow` (or `--option graphics.renderer=high`) by anything else, so that nobody judged it, fails the whole too.

`--window-manager` starts openbox on the hidden screen: full screen needs one (SDL asks it, and waits for its answer). The window tests
(`tests/test_pc_vkpresent.py`, `tests/test_pc_scaleplay.py` with MML_VK_TEST=1) then run their program there, each device it names checked.

`--screen WxH`: the hidden screen's size (3840x2160 without it). A test whose runs on other machines have SDL's 1024x768 screen without a
display (tools/pc/optionpairs.py) asks for that size, so that full screen and Resolution = display mean the same on the card.

`--desktop` gives the game a real desktop's way to show a picture instead: sway, a Wayland compositor that draws on the same card with no
monitor (3840x2160). Xvfb copies every picture through the processor, so a speed seen there is Xvfb's; here the picture stays on the card.
sway is not in the image: Ubuntu's own packages are fetched into the job's folder (apt checks their signatures), nothing is installed.

`--asked-only` is for a CMD that starts the game only to ask it something (`optionpairs.py --list`): it passes when at least one question was
asked, every one of them started the card's driver and no other, and nothing was drawn. Without it such a CMD fails, for it judged no run.

`--selftest` (needs pc_game, the disc and `vk_sdk.py swdriver`): one good run and two planted ones that must be refused: the window
on llvmpipe, and a window without a Vulkan surface (the standard renderer).

Last line `gpu-run: PASS|FAIL|NO RESULT ...`. Exit status: 0 pass, CMD's own when it failed, 1 a run was not on the card or none was judged,
2 set-up, 75 the job was stopped (the user may switch the card off at any time): no result, neither good nor bad."""
import argparse
import contextlib
import json
import os
import re
import select
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CARD, LEDGER, SCREEN, PLANT, DESKTOP = "MML_CARD", "MML_CARD_LEDGER", "MML_CARD_SCREEN", "MML_CARD_PLANT", "MML_CARD_DESKTOP"
SCREEN_PID = "MML_CARD_SCREEN_PID"
SCREEN_SIZE, MANAGED = "MML_CARD_SCREEN_SIZE", "MML_CARD_MANAGED"     # the hidden screen's size, and 1 when a window manager runs on it: for own_screen
ICDS = ("/etc/vulkan/icd.d/nvidia_icd.json", "/usr/share/vulkan/icd.d/nvidia_icd.json")
DRI = Path("/dev/dri")
PLANTS = {"cpu-presenter": "shows on", "no-surface": "fell back"}   # and what the judge must say of each
STOPPED = 75
SCREEN_LOOK = 10.0      # the last seconds of a run that does not end in time, in which game_run.run looks at the hidden screen's processor time (no_end)
SCREEN_BUSY = 0.02      # of one processor: a screen that gets no picture takes none

START_RE = re.compile(r"pc_game: renderer=(?:vulkan|original, shadowed by vulkan) \((.+)\)")
WINDOW_RE = re.compile(r"pc_game: video=\S+ renderer=vulkan \((.+)\)")
# --perf-log says once more what shows; it names no device, so it stands beside the window's line and never for it
PERF_RE = re.compile(r"pc_game: perf video=\S+ renderer=vulkan vsync=0 target=\d+Hz")
SDL_RE = re.compile(r"pc_game: video=\S+ renderer=(\S+) startup=\S+")
AGAIN_RE = re.compile(r"pc_game: Vulkan: .+; started again on (.+)")
END_RE = re.compile(r"gpu_select: renderer=(?:vulkan|shadow) \((.+)\) frames=(\d+) commands=(\d+) fallbacks=(\d+)")
DRAWING_RE = re.compile(r"drawing device: (.+)")      # the test programs of tests/, once they draw through Vulkan
LEFT_RE = re.compile(r"Vulkan (?:cannot start|stopped)|using the (?:standard|original) renderer")
PROGRAM_RE = re.compile(r"renderer=(?:vulkan|shadow|original) \((.+?)\)(?: startup=\S+| frames=\d.*)?")
CPU_RE = re.compile(r"llvmpipe|lavapipe|swiftshader|softpipe", re.I)


class CardError(Exception):
    pass


def asks_vulkan(args):
    """1 when the game's arguments ask for the Vulkan renderer (alone or in shadow mode)."""
    args = [str(a) for a in args]
    return any(a == "--renderer" and re.match(r"vulkan$|shadow", b) or a == "--option" and b == "graphics.renderer=high"
               for a, b in zip(args, args[1:]))


def judge(text, args, card):
    """The reasons why a run of the game with `args` and the log `text` is no run on `card`; [] when it is one, None when it asked for
    no Vulkan and shows none. `card` comes from nvidia-smi, never from the log."""
    window = "--window" in [str(a) for a in args]
    lines = [line.rstrip() for line in text.splitlines()]
    if not asks_vulkan(args) and not any("vulkan" in line.lower() for line in lines if "renderer=" in line or "Vulkan" in line):
        return None
    problems, starts, windows, ends, other, order = [], [], [], [], [], []
    for line in lines:
        for kind, regex, to in (("start", START_RE, starts), ("window", WINDOW_RE, windows),
                                ("end", END_RE, ends), ("again", AGAIN_RE, other)):
            m = regex.fullmatch(line)
            if m:
                to.append(m)        # its device is compared with the card below
                order.append(kind)
                break
        else:
            if CPU_RE.search(line):
                problems.append(f"a CPU driver is named: {line[:120]}")
            if SDL_RE.fullmatch(line):
                problems.append(f"the window is not shown through Vulkan: {line}")
            elif not PERF_RE.fullmatch(line) and re.search(r"(?:pc_game: |gpu_select: |video=\S+ )renderer=", line):
                problems.append(f"a renderer line that cannot be read: {line[:120]}")
        if LEFT_RE.search(line):
            problems.append(f"fell back: {line[:200]}")
    for what, found, want in (("start of the drawing", starts, 1), ("window's", windows, int(window)), ("end of the drawing", ends, 1)):
        if len(found) != want:
            problems.append(f"{len(found)} lines of the {what} device, not {want}")
    want_order = ["start", "window", "end"] if window else ["start", "end"]
    core_order = [k for k in order if k != "again"]
    if len(starts) == 1 and len(windows) == int(window) and len(ends) == 1:
        if core_order != want_order:
            problems.append(f"device lines out of order: {' -> '.join(core_order)}, not {' -> '.join(want_order)}")
        elif "again" in order:
            after = order.index("window") if window else order.index("start")
            before = order.index("end")
            if not window or any(i < after or i > before for i, k in enumerate(order) if k == "again"):
                problems.append(f"device lines out of order: {' -> '.join(order)}")
    for what, found in (("draws on", starts), ("shows on", windows), ("started again on", other), ("ended drawing on", ends)):
        problems += [f"{what} {m[1]}, not {card}" for m in found if m[1] != card]
    for m in ends:
        if int(m[2]) == 0 or int(m[3]) == 0:
            problems.append("no frame was drawn")
        if m[4] != "0":
            problems.append(f"{m[4]} falls back to the original renderer")
    return problems


def note(what, problems, env=os.environ, game=False):
    """One line of the ledger gpu_run.py's verdict is made from; `game`: a run of the game, which Starts counts too."""
    with open(env[LEDGER], "a") as f:
        f.write(json.dumps({"run": what, "problems": problems, "game": game}) + "\n")


def check_run(text, args, what, env=os.environ):
    """For a tool that has just run the game: None when all is well (or this is no card run), else the reason the run does not count."""
    if CARD not in env:
        if env.get("MJS_GPU") == "1" and asks_vulkan(args):
            return "a run on the Vulkan renderer in a --gpu job outside tools/pc/gpu_run.py: nothing checks its devices"
        return None
    problems = judge(text, args, env[CARD])
    if problems is None:
        return None
    note(what, problems, env, game=True)
    return "not on the card: " + "; ".join(problems) if problems else None


CANNOT_RE = re.compile(r"pc_game: Vulkan cannot start: .+; using the original renderer")     # renderer_opt.c, start()


def check_asked(stderr, args, what, env=os.environ):
    """For a tool that started the game only to ask it something, with arguments that name the Vulkan renderer (optionpairs.py asks
    which values the program greys; without a disc it ends before any window or frame): the reason why that was no mere question,
    or None. Such a program does start its device (renderer_opt.c, start(): one line `pc_game: renderer=vulkan (DEVICE)`, or the
    line that Vulkan cannot start; MJS 261226-092203-795921) and ends it (gpu_select.c: the same device with `frames=0 commands=0
    fallbacks=0`; MJS 261226-094211-f95695), and says nothing else of a renderer. In a card run the device must be
    the card, since the answers are taken for runs on it. Starts sees such a program like any other, so a good one is noted with its
    command line, and the verdict takes exactly the programs with that command line out of the runs nobody judged; a bad one is
    noted as a run that failed."""
    if not asks_vulkan(args):
        return None
    starts, cannot, ends, problems = [], [], [], []
    for line in map(str.rstrip, stderr.splitlines()):
        if line.startswith("pc_game: --option "):       # its answers may name a renderer
            continue
        end = END_RE.fullmatch(line)
        if START_RE.fullmatch(line):
            starts.append(START_RE.fullmatch(line)[1])
        elif CANNOT_RE.fullmatch(line):
            cannot.append(line)
        elif end and end.groups()[1:] == ("0", "0", "0"):      # the device's last line: it drew nothing (gpu_select.c; MJS 261226-094211-f95695)
            ends.append(end[1])
        elif any(r.search(line) for r in (START_RE, WINDOW_RE, END_RE, AGAIN_RE, LEFT_RE)) or re.search(r"(?:pc_game: |gpu_select: |video=\S+ )renderer=", line):
            problems.append(f"asked only, but a renderer spoke: {line[:160]}")
    if len(starts) + len(cannot) > 1:
        problems.append(f"asked only, but {len(starts) + len(cannot)} lines of a device's start")
    if ends and ends != starts:
        problems.append(f"asked only, but the device's last line names {', '.join(ends)}, and started was {', '.join(starts) or 'none'}")
    if CARD in env:
        problems += [] if starts or cannot else ["asked in a card run, but no line names a device"]
        problems += [f"asked on {d}, not {env[CARD]}" for d in starts if d != env[CARD]]
        problems += [f"asked in a card run, but {line[9:160]}" for line in cannot]
        with open(env[LEDGER], "a") as f:
            f.write(json.dumps({"run": what, "problems": problems, "game": False, **({} if problems else {"asked": " ".join(map(str, args))})}) + "\n")
    return problems[0] if problems else None


def check_device(name, what, env=os.environ):
    """The same for a program without a window that names its one device."""
    if CARD in env:
        problems = [] if name == env[CARD] else [f"draws on {name}, not {env[CARD]}"]
        note(what, problems, env)
        if problems:
            raise CardError("not on the card: " + problems[0])


def check_drawing(stderr, what, draws=True, env=os.environ):
    """The same for a test program that has to draw through Vulkan: every device its lines name. One that names none is refused, outside
    a card run too: nobody could say where it drew. `draws` False: its test says that this case starts no device, and one that does is refused."""
    lines = [line.rstrip() for line in stderr.splitlines()]
    found = [m[1] for m in (r.fullmatch(line) for line in lines for r in (DRAWING_RE, START_RE, END_RE, AGAIN_RE)) if m]
    if bool(found) != draws:
        why = f"it starts {found[0]}, and was to start no device" if found else "it names no device"
        if CARD in env:
            note(what, [why], env)
        raise CardError(f"{what}: {why}: {stderr[-600:]}")
    for name in dict.fromkeys(found):
        check_device(name, what, env)


def check_program(stderr, what, env=os.environ):
    """The same for a test program with the game's window code: every device its lines name. A program that names none must say that it
    shows with the standard renderer (its test wanted that)."""
    if CARD not in env:
        return
    lines = [line.rstrip().split("renderer=", 1)[1] for line in stderr.splitlines() if "renderer=" in line]
    found = [PROGRAM_RE.fullmatch("renderer=" + line) for line in lines if not re.match(r"(?:software|original) (?!\()", line)]
    found += [m for m in map(AGAIN_RE.fullmatch, map(str.rstrip, stderr.splitlines())) if m]
    if None in found or not lines:
        note(what, ["its lines name no device that can be read"], env)
        raise CardError(f"{what}: no device that can be read: {lines[:3]}")
    for name in dict.fromkeys(m[1] for m in found):
        check_device(name, what, env)


def program_screen(env=os.environ):
    """The video driver such a program takes: none that shows anything, or in a card run the hidden screen."""
    return {"SDL_VIDEO_DRIVER": "x11", "DISPLAY": env[SCREEN]} if CARD in env else {"SDL_VIDEO_DRIVER": "offscreen"}


def child_env(env, args):
    """The environment of a run of the game: unchanged outside a card run; in one, a window goes to the hidden screen, whatever video
    driver the tool chose for a machine without one."""
    if CARD not in env or "--window" not in [str(a) for a in args]:
        return env
    env = {k: v for k, v in env.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "SDL_VIDEODRIVER", "SDL_VIDEO_DRIVER")}
    if DESKTOP in env:      # DISPLAY as well: without an X screen to ask, NVIDIA's driver spins for ever in vkCreateDevice
        return {**env, "SDL_VIDEO_DRIVER": "wayland", "WAYLAND_DISPLAY": env[DESKTOP], "DISPLAY": env[SCREEN]}
    env.update(SDL_VIDEO_DRIVER="x11", DISPLAY=env[SCREEN])
    if env.get(PLANT) == "no-surface":
        env["SDL_VIDEO_DRIVER"] = "dummy"       # SDL has no Vulkan there; "offscreen" with NVIDIA's driver alone does not end
    elif env.get(PLANT) == "cpu-presenter":     # both drivers at once crash NVIDIA's on "offscreen", so the CPU driver is alone here
        env["VK_DRIVER_FILES"] = env["VK_ICD_FILENAMES"] = env["MML_CARD_CPU_ICD"]
    return env


def window_driver(env=os.environ):
    """The video driver a test's window is on: SDL's `offscreen` outside a card run, in one the driver child_env sends a window to."""
    return child_env({**env, "SDL_VIDEO_DRIVER": "offscreen"}, ["--window"])["SDL_VIDEO_DRIVER"]


def screen_time(args, env=os.environ):
    """Seconds of processor time the hidden screen has taken so far, when a window of this run is on it; else None."""
    if CARD not in env or DESKTOP in env or SCREEN_PID not in env or "--window" not in [str(a) for a in args]:
        return None
    try:
        stat = Path("/proc", env[SCREEN_PID], "stat").read_text().rsplit(")", 1)[1].split()
        return (int(stat[11]) + int(stat[12])) / os.sysconf("SC_CLK_TCK")
    except (OSError, ValueError, IndexError):
        return None


def no_end(before, after, seconds):
    """What a run that did not end in time was doing, from the hidden screen's processor time (screen_time) `seconds` before that and at
    its end: Xvfb copies every picture, so at 3840x2160 a sound program needs many times its time. Without both figures: a hang."""
    if before is None or after is None or seconds <= 0 or (after - before) / seconds < SCREEN_BUSY:
        return "hang"
    return (f"slow, or stuck with its picture still drawn; not stopped: the hidden screen took pictures to the end, {after - before:.1f} s of its "
            f"processor time in the last {seconds:.0f} s. Its speed says nothing about the game: MML_VK_HANDOVER=0 or gpu_run.py --desktop leaves it out")


def query(field):
    p = subprocess.run(["nvidia-smi", f"--query-gpu={field}", "--format=csv,noheader,nounits"], capture_output=True, text=True, timeout=30)
    rows = [r.strip() for r in p.stdout.splitlines()]
    if p.returncode != 0 or len(rows) != 1 or not rows[0]:
        raise CardError(f"nvidia-smi {field}: exit {p.returncode}, {len(rows)} answers: {(p.stderr or p.stdout).strip()[:200]}")
    return rows[0]


@contextlib.contextmanager
def hidden_screen(folder, size="3840x2160"):
    """Xvfb, a screen in memory of `size`; yields (its display's name, the process). The number is the first free one Xvfb finds itself."""
    read, write = os.pipe()
    with open(folder / "screen.log", "wb") as log:
        try:
            proc = subprocess.Popen(["Xvfb", "-displayfd", str(write), "-screen", "0", f"{size}x24", "-nolisten", "tcp"], stdout=log,
                                    stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, pass_fds=(write,))
        except OSError:
            os.close(read)
            raise
        finally:
            os.close(write)
    try:
        said, end = b"", time.monotonic() + 20
        while not said.endswith(b"\n"):
            ready = select.select([read], [], [], max(0, end - time.monotonic()))[0]
            got = os.read(read, 64) if ready else b""
            if not got:             # it ended, or said nothing in time
                raise CardError("no hidden screen: " + (folder / "screen.log").read_text(errors="replace")[-600:])
            said += got
        if not re.fullmatch(rb"\d+\n", said):
            raise CardError(f"the hidden screen's number cannot be read: {said!r}")
        yield f":{int(said)}", proc
    finally:
        os.close(read)
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()


@contextlib.contextmanager
def window_manager(folder, screen):
    """openbox on the hidden screen; yields its process once it manages windows (it runs the start-up command then)."""
    up = folder / "managed"
    with open(folder / "manager.log", "wb") as log:
        proc = subprocess.Popen(["openbox", "--sm-disable", "--startup", f"touch {up}"], stdout=log, stderr=subprocess.STDOUT,
                                stdin=subprocess.DEVNULL, env={**os.environ, "DISPLAY": screen})
    try:
        end = time.monotonic() + 20
        while not up.exists():
            if proc.poll() is not None or time.monotonic() > end:
                raise CardError("no window manager: " + (folder / "manager.log").read_text(errors="replace")[-600:])
            time.sleep(0.05)
        yield proc
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()


@contextlib.contextmanager
def own_screen(folder, env=os.environ):
    """A hidden screen for one game, as this card run's own (size, window manager), for a tool that runs several games at once: on one screen
    each new window takes the focus from another game, which then lets go of every key that is down (m7-fin20c1a: a press two passes short).
    `folder`: an empty one of its own. Yields (the variables to put over the game's environment, what has ended of the two programs)."""
    if CARD not in env or DESKTOP in env or SCREEN_SIZE not in env or env.get(MANAGED) not in ("0", "1"):
        raise CardError("no screen of its own: this is no card run on a hidden screen whose size and window manager are known")
    with hidden_screen(folder, env[SCREEN_SIZE]) as (screen, xvfb), \
            window_manager(folder, screen) if env[MANAGED] == "1" else contextlib.nullcontext() as manager:
        programs = {"hidden screen": xvfb, **({"window manager": manager} if manager else {})}
        yield {SCREEN: screen, SCREEN_PID: str(xvfb.pid)}, lambda: [f"its {what} ended (status {p.returncode})" for what, p in programs.items() if p.poll() is not None]


def fetch_sway(folder):
    """(program, library folder) of sway from Ubuntu's packages, unpacked under `folder`."""
    apt, root = folder / "apt", folder / "sway-root"
    for d in ("lists/partial", "cache/archives/partial"):
        (apt / d).mkdir(parents=True)
    shutil.copy("/var/lib/dpkg/status", apt / "status")
    get = ["apt-get", "-o", f"Dir::State={apt}", "-o", f"Dir::State::lists={apt}/lists", "-o", f"Dir::State::status={apt}/status",
           "-o", f"Dir::Cache={apt}/cache", "-o", "Debug::NoLocking=1"]
    for command in ([*get, "update"], [*get, "install", "-y", "--no-install-recommends", "--download-only", "sway"]):
        p = subprocess.run(command, capture_output=True, text=True, timeout=300)
        if p.returncode != 0:
            raise CardError(f"sway cannot be fetched: exit {p.returncode}: {p.stderr.strip()[-300:]}")
    for package in sorted((apt / "cache/archives").glob("*.deb")):
        subprocess.run(["dpkg", "-x", str(package), str(root)], check=True, timeout=60)
    program = root / "usr/bin/sway"
    if not program.is_file():
        raise CardError("sway cannot be fetched: its package holds no usr/bin/sway")
    return program, next(iter(sorted((root / "usr/lib").glob("*-linux-gnu"))), root / "usr/lib")


def sway_problem(log, card):
    """Why the compositor with this log does not draw on `card` (which comes from nvidia-smi), or None."""
    names = re.findall(r"GL renderer: (.+)", log)
    if len(names) != 1:
        return f"{len(names)} lines of the compositor's renderer, not 1"
    return None if names[0].split("/")[0].strip() == card else f"the compositor draws on {names[0]}, not {card}"


@contextlib.contextmanager
def desktop(folder, card):
    """sway without a monitor, drawing on the card; yields (its Wayland socket's name, the process)."""
    program, libs = fetch_sway(folder)
    nodes = sorted(DRI.glob("renderD*"))
    if len(nodes) != 1:
        raise CardError(f"{len(nodes)} render nodes, not 1: the compositor could take another card")
    (folder / "sway.conf").write_text('output HEADLESS-1 resolution 3840x2160\nfor_window [title=".*"] floating enable\n')
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
    env.update(XDG_RUNTIME_DIR=str(folder), WLR_BACKENDS="headless", WLR_LIBINPUT_NO_DEVICES="1", WLR_RENDERER="gles2",
               WLR_RENDER_DRM_DEVICE=str(nodes[0]), LD_LIBRARY_PATH=str(libs))
    with open(folder / "sway.log", "wb") as log:
        proc = subprocess.Popen([str(program), "--unsupported-gpu", "-V", "-c", str(folder / "sway.conf")], env=env, stdout=log,
                                stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
    try:
        end = time.monotonic() + 20
        while not (sockets := [p for p in folder.glob("wayland-*") if p.suffix != ".lock"]):
            if proc.poll() is not None or time.monotonic() > end:
                raise CardError("no desktop: " + (folder / "sway.log").read_text(errors="replace")[-600:])
            time.sleep(0.05)
        why = sway_problem((folder / "sway.log").read_text(errors="replace"), card)
        if why:
            raise CardError(f"no desktop: {why}")
        yield sockets[0].name, proc
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait()


class Memory(threading.Thread):
    """The card's memory in use, every two seconds (all programs on it: information, not a verdict)."""

    def __init__(self):
        super().__init__(daemon=True)
        self.stop, self.seen, self.failed = threading.Event(), [], 0

    def run(self):
        while True:
            try:
                self.seen.append(int(query("memory.used")))
            except (CardError, ValueError, OSError, subprocess.SubprocessError):
                self.failed += 1
            if self.stop.wait(2):
                return

    def line(self):
        seen = f"{self.seen[0]} MiB at the start, {max(self.seen)} at most" if self.seen else "not measured"
        return seen + (f" ({self.failed} looks failed)" if self.failed else "")


class Starts(threading.Thread):
    """The programs of `build` that were started with the Vulkan renderer, looked for in /proc ten times a second: the judged runs are
    known from the tools' own notes, so a run nobody noted is found only here. A run lasts seconds; one that ends within a tenth of a
    second has drawn nothing. Two kinds are no run of ours: a process that names another gpu_run.py's ledger (that one counts it; one
    that names none is everybody's), and the copy the game forks of itself to try the window (video.c, probe_video): same program, same
    arguments as its parent."""

    def __init__(self, ledger, build=ROOT / "build"):
        super().__init__(daemon=True)
        self.mark, self.build, self.stop, self.seen = f"{LEDGER}=".encode(), str(build.resolve()) + "/", threading.Event(), {}
        self.ours = self.mark + os.fsencode(str(ledger))

    def look(self):
        for p in Path("/proc").glob("[0-9]*"):
            try:
                exe = os.readlink(p / "exe")
                if not exe.startswith(self.build):
                    continue
                line = (p / "cmdline").read_bytes()
                stat = (p / "stat").read_text().rsplit(")", 1)[1].split()
                parent, began = Path("/proc", stat[1]), stat[19]
                named = [e for e in (p / "environ").read_bytes().split(b"\0") if e.startswith(self.mark)]
            except (OSError, IndexError):
                continue        # it has ended, or is not ours
            if named and self.ours not in named:
                continue
            try:
                if os.readlink(parent / "exe") == exe and (parent / "cmdline").read_bytes() == line:
                    continue
            except OSError:
                pass            # another user's, or gone: this one counts
            args = line.decode(errors="replace").split("\0")
            if asks_vulkan(args):
                self.seen[p.name, began] = " ".join(args)

    def run(self):
        while not self.stop.wait(0.1):
            self.look()


def verdict(ledger, rc, started=(), asked_only=False):
    """(exit status, the last line) from CMD's exit status, the ledger and the runs Starts saw; a ledger that cannot be read is no pass.
    `asked_only`: CMD was to ask questions and draw nothing (--asked-only)."""
    try:
        rows = [json.loads(line) for line in Path(ledger).read_text().splitlines()]
        bad = [r for r in rows if r["problems"]]
        games = sum(bool(r["game"]) for r in rows)
        asked = {r["asked"] for r in rows if "asked" in r}      # check_asked: programs that only answered a question, by their whole command line
        started = [s for s in started if str(s).strip() not in asked]
        rows = [r for r in rows if "asked" not in r]            # and no question stands for a run: a job of questions alone judged nothing
    except (OSError, ValueError, KeyError, TypeError) as e:
        return 1, f"gpu-run: FAIL the ledger of the runs cannot be read: {e}"
    said = f"{len(rows)} runs judged, {len(bad)} not on the card"
    if bad:
        said += f" (the first: {bad[0]['run']}: {'; '.join(bad[0]['problems'])[:300]})"
    if len(started) > games:
        said += f"; {len(started)} runs on the Vulkan renderer were started and {games} judged, so {len(started) - games} may have been drawn anywhere"
    if rc != 0:
        return (rc if 0 < rc < 256 else 1), f"gpu-run: FAIL the command ended with status {rc}; {said}"
    if asked_only and not rows and not started and asked:        # a question with a wrong answer is one of `rows`
        return 0, f"gpu-run: PASS {len(asked)} questions asked on the card, nothing drawn"
    if asked_only:
        return 1, f"gpu-run: FAIL --asked-only wants questions alone: {len(asked)} questions asked on the card; {said}"
    if bad or not rows or len(started) > games:
        return 1, f"gpu-run: FAIL {said}"
    return 0, f"gpu-run: PASS {said}"


def selftest(env, folder):
    """The good run and the planted ones; the problems found."""
    sys.path.insert(0, str(ROOT / "tools"))
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import game_run
    p = subprocess.run([sys.executable, str(ROOT / "tools/pc/vk_sdk.py"), "swdriver"], capture_output=True, text=True)
    if p.returncode != 0 or not p.stdout.strip():
        raise CardError(f"--selftest: vk_sdk.py swdriver: exit {p.returncode}: {p.stderr.strip()[-200:]}")
    env = {**env, "MML_CARD_CPU_ICD": p.stdout.strip().splitlines()[-1], LEDGER: str(folder / "selftest.ledger")}
    args = ["--window", "--dump-shown", "--unpaced", "--renderer", "vulkan", "--scale", "2", "--no-audio", "--frames", "300",
            *game_run.disc_args(game_run.DEFAULT_CUE, []), *game_run.card_args([], "card_selftest")]
    problems, before = [], dict(os.environ)
    out = ROOT / "build/pc/cardrun"
    out.mkdir(parents=True, exist_ok=True)
    try:
        for plant, must in [(None, None), *PLANTS.items()]:
            os.environ.clear()
            os.environ.update(env if plant is None else {**env, PLANT: plant})
            ok, msg = game_run.run(ROOT / "build/pc/pc_game", 60, out / f"selftest-{plant or 'good'}.log", args)
            right = ok if plant is None else not ok and "not on the card" in msg and must in msg
            print(f"gpu-run: selftest {plant or 'good run'}: {'as expected' if right else 'WRONG'}: {msg[:400]}", flush=True)
            if not right:
                print((out / f"selftest-{plant or 'good'}.log").read_text(errors="replace")[-1500:], flush=True)
                problems.append(f"selftest {plant or 'good run'}")
    finally:
        os.environ.clear()
        os.environ.update(before)
    return problems


class Stopped(Exception):
    pass


def stop(signum, _frame):
    raise Stopped(signal.Signals(signum).name)


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    split = argv.index("--") if "--" in argv else len(argv)
    ap = argparse.ArgumentParser(description="Run a test command on the graphics card of a --gpu job and check that it was drawn and shown there.")
    ap.add_argument("--selftest", action="store_true")
    screens = ap.add_mutually_exclusive_group()
    screens.add_argument("--window-manager", action="store_true")
    screens.add_argument("--desktop", action="store_true")
    ap.add_argument("--screen", default="3840x2160", metavar="WxH", help="the hidden screen's size")
    ap.add_argument("--asked-only", action="store_true", help="CMD only asks the game questions and draws nothing")
    a = ap.parse_args(argv[:split])
    command = argv[split + 1:]
    if not re.fullmatch(r"[1-9]\d{2,4}x[1-9]\d{2,4}", a.screen):
        ap.error(f"--screen {a.screen}: want WIDTHxHEIGHT")
    if not command and not a.selftest:
        ap.error("no command after --")
    if os.environ.get("MJS_GPU") != "1":
        print("gpu-run: error: only inside a `tools/mjs/run.py --gpu` job (docs/mjs.md, \"GPU jobs\")", file=sys.stderr)
        return 2
    for s in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):
        signal.signal(s, stop)
    proc = None
    try:
        with tempfile.TemporaryDirectory(prefix="card-") as tmp:
            folder = Path(tmp)
            card = query("name")
            icd = [p for p in ICDS if Path(p).is_file()]
            if len(icd) != 1:
                raise CardError(f"{len(icd)} Vulkan driver files of the card, not 1")
            (folder / "ledger").touch()
            with hidden_screen(folder, a.screen) as (screen, xvfb), \
                    window_manager(folder, screen) if a.window_manager else contextlib.nullcontext() as manager, \
                    desktop(folder, card) if a.desktop else contextlib.nullcontext((None, None)) as (socket, compositor):
                print(f"gpu-run: {card}, driver {query('driver_version')}, hidden screen {a.screen} up{', a desktop on the card' if a.desktop else ''}", flush=True)
                env = {**os.environ, CARD: card, LEDGER: str(folder / "ledger"), SCREEN: screen, SCREEN_PID: str(xvfb.pid), SCREEN_SIZE: a.screen,
                       MANAGED: str(int(a.window_manager)), "XDG_RUNTIME_DIR": tmp,
                       "VK_DRIVER_FILES": icd[0], "VK_ICD_FILENAMES": icd[0]}
                if socket:
                    env[DESKTOP] = socket
                env.pop("MML_VK_DEVICE", None)      # the driver file names the card already; a step pinned to the CPU driver must still start
                wrong = selftest(env, folder) if a.selftest else []
                if wrong:
                    print(f"gpu-run: FAIL {', '.join(wrong)}")
                    return 1
                if not command:
                    print("gpu-run: PASS selftest")
                    return 0
                memory, starts, began = Memory(), Starts(folder / "ledger"), time.monotonic()
                memory.start()
                starts.start()
                proc = subprocess.Popen(command, env=env)
                rc = proc.wait()
                for t in (memory, starts):
                    t.stop.set()
                    t.join(40)
                print(f"gpu-run: {time.monotonic() - began:.0f} s, card memory {memory.line()}")
                if xvfb.poll() is not None:
                    print(f"gpu-run: FAIL the hidden screen ended (status {xvfb.returncode})")
                    return 1
                if manager is not None and manager.poll() is not None:
                    print(f"gpu-run: FAIL the window manager ended (status {manager.returncode})")
                    return 1
                if compositor is not None and compositor.poll() is not None:
                    print(f"gpu-run: FAIL the desktop ended (status {compositor.returncode})")
                    return 1
                code, line = verdict(folder / "ledger", rc, list(starts.seen.values()), a.asked_only)
                print(line)
                return code
    except Stopped as e:
        if proc is not None and proc.poll() is None:
            proc.terminate()
        print(f"gpu-run: NO RESULT (stopped by {e}): neither a pass nor a failure", flush=True)
        return STOPPED
    except (CardError, OSError, subprocess.SubprocessError) as e:
        print(f"gpu-run: error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
