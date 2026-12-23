#!/usr/bin/env python3
"""The option "Smooth edges" on the game itself (docs/design-2.0/smooth-edges.md; task m7-smoothedge20a). The synthetic half is
tests/test_pc_smoothedges.py.

    .venv/bin/python tools/pc/smooth_edges.py pictures [--captures build] [--base REV] [--sheets DIR] [--jobs 4]
    .venv/bin/python tools/pc/smooth_edges.py states [--only NAME ...] [--scales 1 2 4] [--jobs 3] [--program build/pc/pc_game]
    .venv/bin/python tools/pc/smooth_edges.py cost [--captures build] [--passes 60]

pictures  the nine captured frames (tools/pc/vk_scale.sh captures: title stage street talk items parts options map shop) replayed
          by tests/pc_smoothedges.c through the window, read back at N times the original size:
            * flat pictures: at N = 1 to 4 every pixel that no polygon of the scene reaches (the mask: that program's scene_mask, made
              on the original renderer) is the same with the option on and off. The count outside the mask is printed for each
              picture: none there is a failure, and so is a menu page with fewer than half of its pixels flat;
            * off is BASE: at N = 1 to 8 the window with the option off equals the window of the renderer and presenter of --base;
            * seams: dark_lines below, on and off, at N = 1 to 4; more of them with the option on, over all captures, is a failure;
            * something changed: a picture with a scene in it that is the same on and off is a failure.
          --sheets DIR (outside the checkout: game output): the picture sheets for people.
states    pc_game headless, one run from power-on and one per card (scale_play.py's groups): the original renderer against the Vulkan
          one at each scale with the option on, and one run with the option switched at 7 random vblanks. THE DEFINITION: with the
          same input every pass has the same game RAM, and the RAM hash chain and the sound are the same. No exception.
cost      for a real graphics card: the time of a whole frame, replayed and shown, at each scale with the option on and off.

Last line `smooth-edges: PASS|FAIL ...`. Exit status: 0 pass, 1 a check failed, 2 setup error. A capture, picture or run that is
missing or cannot be read is a failure, never left out."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import scale_play as sp  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build/pc/smoothedges"
CAPTURES = ("title", "stage", "street", "talk", "items", "parts", "options", "map", "shop")
PAGES = ("items", "parts", "options")   # START pages: mostly flat
SCALES = (1, 2, 3, 4)                   # where the option works
ALL_SCALES = (1, 2, 3, 4, 5, 6, 7, 8)
CHANGED_FILES = ("src/pc/gpu/gpu_select.c", "src/pc/gpu/vk/gpu_vk.c", "src/pc/gpu/vk/vk_backend.c", "src/pc/gpu/vk/present.c")
DARKER = 24                             # dark_lines: of 255


class Problem(Exception):
    pass


# ---- the pictures' rules --------------------------------------------------------------------------------------------------------

def read_pnm(path):
    """A PPM as (h, w, 3) or a PGM as (h, w) of uint8."""
    data = Path(path).read_bytes() if Path(path).is_file() else b""
    m = re.match(rb"P([56])\n(\d+) (\d+)\n255\n", data)
    if not m:
        raise Problem(f"{path}: no picture")
    w, h, deep = int(m[2]), int(m[3]), 3 if m[1] == b"6" else 1
    if len(data) - m.end() != w * h * deep:
        raise Problem(f"{path}: cut short")
    a = np.frombuffer(data, np.uint8, offset=m.end())
    return a.reshape(h, w, 3) if deep == 3 else a.reshape(h, w)


def flat_differences(off, on, mask):
    """(flat pixels, flat pixels that differ, scene pixels that differ) of two windows N times the mask's size."""
    n = off.shape[0] // mask.shape[0]
    if off.shape != on.shape or off.shape != (mask.shape[0] * n, mask.shape[1] * n, 3):
        raise Problem(f"pictures of {off.shape} and {on.shape} with a mask of {mask.shape}")
    flat = np.repeat(np.repeat(mask, n, 0), n, 1) == 0
    differ = (off != on).any(axis=2)
    return int(flat.sum()), int((flat & differ).sum()), int((~flat & differ).sum())


def luma(rgb):
    return rgb.astype(np.float64) @ np.array([0.299, 0.587, 0.114])


def dark_lines(rgb, original=None):
    """The pixels of a thin dark line, by the picture alone: both neighbours across it, in one of the four directions, are
    brighter by DARKER of 255 or more. With `original` (the same picture at the original size) only those that are darker by
    that much than everything in the 3 x 3 original pixels around: a crack the drawing at a larger size has made, not a line
    that belongs to a texture."""
    y = luma(rgb)
    p = np.pad(y, 1, mode="edge")
    c = p[1:-1, 1:-1]
    pairs = ((p[1:-1, :-2], p[1:-1, 2:]), (p[:-2, 1:-1], p[2:, 1:-1]), (p[:-2, :-2], p[2:, 2:]), (p[:-2, 2:], p[2:, :-2]))
    line = np.zeros(y.shape, bool)
    for a, b in pairs:
        line |= np.minimum(a, b) - c >= DARKER
    if original is not None:
        n = rgb.shape[0] // original.shape[0]
        o = np.pad(luma(original), 1, mode="edge")
        h, w = original.shape[:2]
        least = np.min([o[dy:dy + h, dx:dx + w] for dy in range(3) for dx in range(3)], axis=0)
        line &= np.repeat(np.repeat(least, n, 0), n, 1) - c >= DARKER
    return int(line.sum())


def judge_pictures(read, captures=CAPTURES, base=True):
    """read(name) -> a picture. Returns (problems, report lines)."""
    problems, report = [], []
    total = {(n, k): [0, 0] for n in SCALES for k in (1, 2)}
    for name in captures:
        mask = read(f"{name}-mask.pgm")
        original = read(f"{name}-1-1.ppm")
        for n in ALL_SCALES:
            off = read(f"{name}-{n}-1.ppm")
            if base:
                before = read(f"before/{name}-{n}-1.ppm")
                same = off.shape == before.shape and np.array_equal(off, before)
                report.append(f"off     {name} scale {n}: {off.shape[1]}x{off.shape[0]}, " + ("equal to BASE's window" if same else "DIFFERENT from BASE's window"))
                if not same:
                    problems.append(f"{name} at scale {n}: the window with the option off is not BASE's")
            if n not in SCALES:
                continue
            on = read(f"{name}-{n}-2.ppm")
            flat, wrong, changed = flat_differences(off, on, mask)
            scene = off.shape[0] * off.shape[1] - flat
            report.append(f"flat    {name} scale {n}: {flat} flat pixels, {wrong} of them differ; {scene} of the scene, {changed} of them differ")
            if flat == 0 or (name in PAGES and flat * 2 < flat + scene):
                problems.append(f"{name} at scale {n}: only {flat} of {flat + scene} pixels are flat: nothing shown about flat pictures")
            if wrong:
                problems.append(f"{name} at scale {n}: {wrong} flat pixels changed")
            if scene * 20 > flat + scene and changed == 0:
                problems.append(f"{name} at scale {n}: the option changed nothing in a picture with a scene")
            cells = []
            for k, pic in ((1, off), (2, on)):
                got = (dark_lines(pic), dark_lines(pic, original) if n > 1 else 0)
                total[n, k][0] += got[0]
                total[n, k][1] += got[1]
                cells.append(f"{'on' if k == 2 else 'off'} {got[0]} dark-line pixels, {got[1]} not in the original picture")
            report.append(f"seams   {name} scale {n}: " + "; ".join(cells))
    for n in SCALES:
        off, on = total[n, 1], total[n, 2]
        report.append(f"seams   all scale {n}: off {off[0]} and {off[1]}, on {on[0]} and {on[1]}")
        if on[0] > off[0] or on[1] > off[1]:
            problems.append(f"scale {n}: more dark-line pixels with the option ({on[0]} and {on[1]}) than without ({off[0]} and {off[1]})")
    return problems, report


# ---- the sheets --------------------------------------------------------------------------------------------------------------------

GLYPHS = {      # 5 x 7, a row a number
    "0": (14, 17, 19, 21, 25, 17, 14), "1": (4, 12, 4, 4, 4, 4, 14), "2": (14, 17, 1, 2, 4, 8, 31), "3": (31, 2, 4, 2, 1, 17, 14),
    "4": (2, 6, 10, 18, 31, 2, 2), "+": (0, 4, 4, 31, 4, 4, 0), " ": (0, 0, 0, 0, 0, 0, 0), "S": (15, 16, 16, 14, 1, 1, 30),
    "C": (14, 17, 16, 16, 16, 17, 14), "A": (14, 17, 17, 31, 17, 17, 17), "L": (16, 16, 16, 16, 16, 16, 31), "E": (31, 16, 16, 30, 16, 16, 31),
    "M": (17, 27, 21, 21, 17, 17, 17), "O": (14, 17, 17, 17, 17, 17, 14), "T": (31, 4, 4, 4, 4, 4, 4), "H": (17, 17, 17, 31, 17, 17, 17),
    "D": (28, 18, 17, 17, 17, 18, 28), "G": (14, 17, 16, 23, 17, 17, 15)}
SHEETS = ("stage", "street", "talk", "shop")
VIEWS = ((2, 1, "SCALE 2"), (2, 2, "SCALE 2 + SMOOTH EDGES"), (4, 1, "SCALE 4"), (4, 2, "SCALE 4 + SMOOTH EDGES"))


def label(text, width, size=4):
    bar = np.zeros((9 * size, width, 3), np.uint8)
    for i, ch in enumerate(text):
        for y, bits in enumerate(GLYPHS[ch]):
            for x in range(5):
                if bits >> (4 - x) & 1:
                    bar[(y + 1) * size:(y + 2) * size, (6 * i + x + 1) * size:(6 * i + x + 2) * size] = 255
    return bar


def enlarge(a, k):
    return np.repeat(np.repeat(a, k, 0), k, 1)


def busiest(on, off, w, h):
    """The w x h part (at the original size, on a grid of 8) where the option changes most: the close-up."""
    n = off.shape[0] // 240
    d = np.abs(on.astype(int) - off.astype(int)).sum(axis=2)
    best = max(((int(d[y * n:(y + h) * n, x * n:(x + w) * n].sum()), -y, -x) for y in range(0, off.shape[0] // n - h + 1, 8)
                for x in range(0, off.shape[1] // n - w + 1, 8)))
    return -best[2], -best[1]


def sheets(read, dest, names):
    """Per scene two PNGs: the four whole pictures at 4 times the original size, and the same close-up of each, enlarged."""
    dest.mkdir(parents=True, exist_ok=True)
    made = []
    for name in names:
        x, y = busiest(read(f"{name}-4-2.ppm"), read(f"{name}-4-1.ppm"), 64, 48)
        whole, close = [], []
        for n, k, text in VIEWS:
            pic = read(f"{name}-{n}-{k}.ppm")
            big = enlarge(pic, 4 // n)
            part = enlarge(pic[y * n:(y + 48) * n, x * n:(x + 64) * n], 16 // n)
            whole.append(np.vstack([label(text, big.shape[1]), big]))
            close.append(np.vstack([label(text, part.shape[1]), part]))
        for kind, cells in (("whole", whole), ("closeup", close)):
            sheet = np.vstack([np.hstack(cells[:2]), np.hstack(cells[2:])])
            path = dest / f"{name}-{kind}.png"
            sp.write_png(path, sheet.shape[1], sheet.shape[0], sheet.tobytes())
            made.append(path.name)
    return made


# ---- the program -------------------------------------------------------------------------------------------------------------------

def compile_harness(out, base=None):
    """tests/pc_smoothedges.c; with `base` the renderer and the presenter of that revision before the library's, and its headers."""
    import vk_sdk
    sdk = Path(vk_sdk.sdk_dir(vk_sdk.lock_entries(ROOT / "tools/tools.lock"), env=os.environ, root=ROOT)) / "include"
    env = dict(os.environ, PKG_CONFIG_PATH=str(ROOT / "build/pc/sdl3/install/lib/pkgconfig"))
    sdl = shlex.split(subprocess.check_output(["pkg-config", "--static", "--cflags", "--libs", "sdl3"], env=env, text=True))
    flags = ["-std=gnu17", "-O2", "-DVERSION_PC", "-DNON_MATCHING", "-DMML_VK", "-funsigned-char", "-fno-strict-aliasing", "-fwrapv", "-no-pie",
             "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections", "-isystem", str(sdk)]
    root, extra = ROOT, []
    if base:
        root = out.parent / "before-src"
        root.mkdir(parents=True, exist_ok=True)
        archive = subprocess.run(["git", "archive", base, "include", "src/pc", "tests/pc_scaleplay.c"], cwd=ROOT, check=True, capture_output=True).stdout
        subprocess.run(["tar", "-x", "-C", str(root)], input=archive, check=True)
        (root / "tests/pc_smoothedges.c").write_bytes((ROOT / "tests/pc_smoothedges.c").read_bytes())
        flags.append("-DBEFORE")
        extra = [str(root / f) for f in CHANGED_FILES]
    inc = [f"-I{root / d}" for d in ("include", "src/pc/sdl", "src/pc/runtime", "src/pc/gpu", "src/pc/gpu/vk", "src/pc/game", "src/pc/features")]
    p = subprocess.run(["gcc", *flags, *inc, "-Ibuild/pc/vk", str(root / "tests/pc_smoothedges.c"), *extra, "build/pc/libpcsdl.a",
                        "build/pc/libpcrt.a", *sdl, "-lm", "-o", str(out)], cwd=ROOT, env=env, capture_output=True, text=True)
    if p.returncode:
        raise Problem(f"{out.name} does not build:\n{p.stderr[-3000:]}")
    return out


def harness(program, dest, n, k, files):
    dest.mkdir(parents=True, exist_ok=True)
    env = {x: y for x, y in os.environ.items() if x not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE")}
    env.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_FRAMEBUFFER_ACCELERATION="0")
    p = subprocess.run([str(program), "scenes", str(dest), str(n), str(k), *map(str, files)], env=env, capture_output=True, text=True, timeout=1800)
    if p.returncode or "smoothedges: PASS" not in p.stdout:
        raise Problem(f"{program.name} scale {n} drawn {k} times larger: exit status {p.returncode}\n{(p.stdout + p.stderr)[-2000:]}")
    return p.stdout


def capture_files(folder):
    files = [Path(folder) / f"{name}.scn" for name in CAPTURES]
    missing = [str(f) for f in files if not f.is_file()]
    if missing:
        raise Problem("no capture " + ", ".join(missing) + " (tools/pc/vk_scale.sh captures)")
    return files


def pictures(a):
    files = capture_files(a.captures)
    tip = compile_harness(OUT / "tip")
    before = compile_harness(OUT / "before-program", a.base) if a.base else None
    dest = OUT / "pictures"
    for old in dest.rglob("*.p[pg]m"):      # nothing of an earlier run can stand in for a picture of this one
        old.unlink()
    todo = [(tip, dest, 1, 0)] + [(tip, dest, n, 1) for n in ALL_SCALES] + [(tip, dest, n, 2) for n in SCALES]
    if before:
        todo += [(before, dest / "before", n, 1) for n in ALL_SCALES]
    with ThreadPoolExecutor(a.jobs) as pool:
        logs = list(pool.map(lambda t: harness(*t, files), todo))
    print(logs[0], end="")
    problems, report = judge_pictures(lambda name: read_pnm(dest / name), base=bool(before))
    print("\n".join(report))
    if not before:
        problems.append("no --base: that off is BASE's picture was not checked")
    if a.sheets:
        where = Path(a.sheets).expanduser().resolve()
        if where == ROOT or ROOT in where.parents and "build" not in where.relative_to(ROOT).parts[:1]:
            raise Problem(f"--sheets {where} is inside the checkout: game output never goes there")
        print("sheets  " + " ".join(sheets(lambda name: read_pnm(dest / name), where, SHEETS)))
    return problems, f"pictures: {len(CAPTURES)} captures, {len(todo)} replays"


# ---- the game's state ---------------------------------------------------------------------------------------------------------------

SMOOTH_RE = re.compile(r"^pc_game: (?:no )?Smooth edges.*$", re.M)


def judge_smooth_lines(run, want):
    """The run said exactly `want` about the option."""
    said = SMOOTH_RE.findall(run.text)
    return [] if said == want else [f"the run said {said}, not {want}"]


def switch_plan(rng, count, last):
    """`count` switches [(vblank, on)] that begin with on."""
    at = sorted(rng.sample(range(60, last - 20), count))
    return [(v, 1 - i % 2) for i, v in enumerate(at)]


def group_states(a, program, label, moments, presses, card_opts):
    problems, report = [], []
    out = OUT / "states"
    end, _, last = sp.probe(a, program, out, label, moments, presses, card_opts)
    common = (moments, presses, card_opts, end + sp.vs.FRAME_MARGIN)
    plan = switch_plan(random.Random(f"smooth-{label}"), 7, last)
    todo = [("off", [], None, None)] + [(f"smooth-{n}", sp.scale_args(n) + ["--smooth-edges"], n, ["pc_game: Smooth edges on"]) for n in a.scales]
    flips = [x for v, on in plan for x in ("--smooth-edges-at", f"{v}:{on}")]
    todo.append(("switched", sp.scale_args(2) + flips, 2, [f"pc_game: Smooth edges {'on' if on else 'off'} from vblank {v}" for v, on in plan]))
    with ThreadPoolExecutor(a.jobs) as pool:
        runs = list(pool.map(lambda t: sp.Run(a, program, out, label, t[0], t[1], *common), todo))
    off = runs[0]
    first = None
    for (mode, _, scale, lines), run in zip(todo, runs):
        report.append(run.line())
        if not run.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
            continue
        if mode == "off":
            problems += [f"{run.name}: {p}" for p in judge_smooth_lines(run, [])]
            continue
        problems += [f"{run.name}: {p}" for p in sp.judge_vulkan(run, [scale]) + judge_smooth_lines(run, lines)]
        got, more = sp.judge_definition(off, run)
        problems += got
        report += more
        for m in moments:
            pic = run.picture(m["name"])
            if pic is None:
                problems.append(f"{run.name}: no picture of {m['name']}")
            elif first is not None and first.get(m["name"]) != pic:
                problems.append(f"{run.name}: the picture of {m['name']} at the original size differs from {todo[1][0]}'s")
        if first is None:
            first = {m["name"]: run.picture(m["name"]) for m in moments}
    return problems, report


def states(a):
    program = ROOT / a.program
    if not program.is_file():
        raise Problem(f"{a.program} not found: run `make pc-vk-game`")
    listed = sp.rf.load_moments(a.moments)
    moments = sp.rf.select_moments(listed, a.only or list(sp.vs.DEFAULT_MOMENTS))
    cards, presses = sp.rf.load_cards(a.moments, listed), sp.rf.load_presses(a.moments)
    (OUT / "states").mkdir(parents=True, exist_ok=True)
    problems, groups = [], 0
    for card, ms in sp.rf.card_groups(moments):
        opts, pr, name = sp.game_run.card_args([], "pc_smoothedges"), presses, "power-on"
        if card is not None:
            path, _, _ = sp.frame_card.ensure(card, cards[card], program, a.cue)
            opts, pr, name = ["--card1", str(path), "--card1-scratch"], cards[card]["press"], card
        try:
            got, report = group_states(a, program, name, ms, pr, opts)
        except sp.Problem as e:
            got, report = [str(e)], []
        print("\n".join(report), flush=True)
        problems += got
        groups += 1
    return problems, f"states: {len(moments)} moments in {groups} groups, scales {' '.join(map(str, a.scales))}, 7 switches a group"


def cost(a):
    files = capture_files(a.captures)
    tip = compile_harness(OUT / "tip")
    env = {x: y for x, y in os.environ.items() if x != "MML_VK_PRESENT"}
    env.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
    problems = []
    for n in SCALES:
        for k in (1, 2):
            p = subprocess.run([str(tip), "cost", str(n), str(k), str(a.passes), *map(str, files)], env=env, capture_output=True, text=True, timeout=1800)
            rows = re.findall(r"^cost: .*$", p.stdout, re.M)
            print("\n".join(rows))
            if p.returncode or len(rows) != len(files) + 1:
                problems.append(f"scale {n} drawn {k} times larger: exit status {p.returncode}, {len(rows)} rows\n{(p.stdout + p.stderr)[-1000:]}")
    return problems, f"cost: {len(files)} captures, {a.passes} frames each"


def main(argv=None):
    ap = argparse.ArgumentParser(description="Check the option Smooth edges on the game's own frames and runs.")
    sub = ap.add_subparsers(dest="part", required=True)
    s = sub.add_parser("pictures")
    s.add_argument("--captures", default="build")
    s.add_argument("--base", default="", help="the revision the option's off is compared with")
    s.add_argument("--sheets", default="")
    s.add_argument("--jobs", type=int, default=4)
    s = sub.add_parser("states")
    s.add_argument("--program", default="build/pc/pc_game")
    s.add_argument("--cue", default=sp.game_run.DEFAULT_CUE)
    s.add_argument("--moments", default=str(sp.rf.MOMENTS_FILE))
    s.add_argument("--only", action="append", default=[])
    s.add_argument("--scales", type=int, nargs="+", default=[1, 2, 4], choices=SCALES)
    s.add_argument("--jobs", type=int, default=3)
    s.add_argument("--timeout", type=float, default=7200.0)
    s = sub.add_parser("cost")
    s.add_argument("--captures", default="build")
    s.add_argument("--passes", type=int, default=60)
    a = ap.parse_args(argv)
    try:
        problems, summary = {"pictures": pictures, "states": states, "cost": cost}[a.part](a)
    except (Problem, sp.rf.SetupError, sp.game_run.SetupError, sp.frame_card.SetupError) as e:
        print(f"smooth-edges: error: {e}", file=sys.stderr)
        return 2
    except sp.frame_card.CardError as e:
        problems, summary = [str(e)], a.part
    for p in problems:
        print(f"FAIL    {p}")
    print(f"smooth-edges: {'FAIL' if problems else 'PASS'} {summary}" + (f": {len(problems)} problems" if problems else ""))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
