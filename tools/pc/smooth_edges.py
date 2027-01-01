#!/usr/bin/env python3
"""The option "Smooth edges" on the game itself (docs/design-2.0/smooth-edges.md; task m7-smoothedge20a). The synthetic half is
tests/test_pc_smoothedges.py.

    .venv/bin/python tools/pc/smooth_edges.py pictures [--captures build] [--base REV] [--sheets DIR] [--jobs 4]
    .venv/bin/python tools/pc/smooth_edges.py moments [--group NAME ...] [--sheets DIR] [--jobs 4]
    .venv/bin/python tools/pc/smooth_edges.py states [--only NAME ...] [--scales 1 2 4] [--jobs 3] [--program build/pc/pc_game]
    .venv/bin/python tools/pc/smooth_edges.py play [--group NAME ...] [--sheets DIR] [--jobs 4]
    .venv/bin/python tools/pc/smooth_edges.py cost [--captures build] [--passes 60]

pictures  the nine captured frames (tools/pc/vk_scale.sh captures: title stage street talk items parts options map shop) replayed
          by tests/pc_smoothedges.c through the window, read back at N times the original size:
            * flat pictures: at N = 1 to 4 every pixel that no polygon of the scene reaches (the mask: that program's scene_mask, made
              on the original renderer) is the same with the option on and off. One exception (tied_pixels): at N = 1 a pixel whose
              last drawing is a stretched flat picture at a half-texel tie may show the other texel. The count outside the mask is printed for each
              picture: none there is a failure (but for WHOLE_SCENE, where there can be none), and so is a menu page with fewer than half of its pixels flat;
            * off is BASE: at N = 1 to 8 the window with the option off equals the window of the renderer and presenter of --base;
            * seams: dark_lines below, on and off, at N = 1 to 4; more of them with the option on, over all captures, is a failure;
            * something changed: a picture with a scene in it that is the same on and off is a failure.
          --sheets DIR (outside the checkout: game output): the picture sheets for people; with them one of the talk's close-up at
          scale 4 in a window of 1920 x 1440: neither filter, the option, FSR 1, both. Two of these four alike are a failure.
moments   the same rules, without the comparison with BASE, on captures made here at other moments (MOMENTS below: the save screen's pages,
          a fight, the game over, the story after it, the shop's choice and list, a START page, indoors). Two of them that show one
          picture are a failure: a moment was not reached.
states    pc_game headless, one run from power-on and one per card (scale_play.py's groups): the original renderer against the Vulkan
          one at each scale with the option on, and one run with the option switched at 7 random vblanks. THE DEFINITION: with the
          same input every pass has the same game RAM, and the RAM hash chain and the sound are the same. No exception.
play      pc_game in a window (SDL's offscreen driver), whole stretches of play (PLAY below), the window written at up to 48 vblanks spread
          evenly over each, so the moments are not picked. Five runs a group with the same input: the original renderer headless; scale 1
          with the option; scale 2 without it; scale 1 without it; scale 1 with the option switched 7 times. At every one of the vblanks:
            * the option's window is, pixel for pixel, the mean in linear light of the 2 x 2 samples of the scale 2 window, worked out
              here in double precision: within 1 of 255, and exact where the four are equal (text, menus, every flat picture);
            * the switched run's window equals the window of the run whose setting is in force: nothing stale;
            * where the title shows our own label "Select Quit game" (read off the windows: its whole frame, in the disc's own shades), which is
              drawn after the picture is made smaller: that vblank's picture without the label (captured there, replayed at both scales) is held
              to the mean, whole; the windows are that picture outside the label's rectangle, and the label over it inside (judge_label);
          and `states`'s definition holds for all four. A group in which the option changed no pixel is a failure. --sheets DIR: the
          windows as one contact sheet a group, on over off, to see which part of the game each vblank shows.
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

import gpu_run  # noqa: E402
import scale_play as sp  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build/pc/smoothedges"
CAPTURES = ("title", "stage", "street", "talk", "items", "parts", "options", "map", "shop")
WHOLE_SCENE = ("map",)     # two gradients over the whole screen, and cells that are translucent over them: no pixel without a polygon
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


def tied_pixels(off, on, mask, ties, twice):
    """The flat pixels of the original size that differ and may: `ties` (the harness's tie_mask) says that the last thing drawn there
    is a stretched flat picture at a point exactly half way between two texels, where the driver chooses at the original size and
    every larger drawing takes the higher texel (renderer-scale.md); and the option shows what scale 2 without it shows, one colour."""
    h, w = mask.shape
    if off.shape != (h, w, 3) or on.shape != off.shape or ties.shape != mask.shape or twice.shape != (2 * h, 2 * w, 3):
        raise Problem(f"pictures of {off.shape}, {on.shape} and {twice.shape} with masks of {mask.shape} and {ties.shape}")
    same = np.ones((h, w), bool)
    for dy in range(2):
        for dx in range(2):
            same &= (twice[dy::2, dx::2] == on).all(axis=2)
    return (off != on).any(axis=2) & (mask == 0) & (ties != 0) & same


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
            if name in WHOLE_SCENE and flat == 0:
                report.append(f"flat    {name} scale {n}: a polygon under every pixel: says nothing about flat pictures")
            elif flat == 0 or (name in PAGES and flat * 2 < flat + scene):
                problems.append(f"{name} at scale {n}: only {flat} of {flat + scene} pixels are flat: nothing shown about flat pictures")
            tied = np.zeros(on.shape[:2], bool)
            if n == 1 and wrong:
                tied = tied_pixels(off, on, mask, read(f"{name}-ties.pgm"), read(f"{name}-2-1.ppm"))
                soft = int((tied & (on == read(f"{name}-soft.ppm")).all(axis=2)).sum())
                wrong -= int(tied.sum())
                report.append(f"ties    {name} scale 1: {int(tied.sum())} of them on a half-texel tie, the texel every larger scale shows; "
                              f"{soft} as the original renderer has it")
            if wrong:
                where = np.argwhere((off != on).any(axis=2) & (np.repeat(np.repeat(mask, n, 0), n, 1) == 0) & ~tied)[:5]
                problems.append(f"{name} at scale {n}: {wrong} flat pixels changed, at x,y " + " ".join(f"{x},{y}" for y, x in where))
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
    "D": (28, 18, 17, 17, 17, 18, 28), "G": (14, 17, 16, 23, 17, 17, 15),
    "F": (31, 16, 16, 30, 16, 16, 16), "R": (30, 17, 17, 30, 20, 18, 17), "B": (30, 17, 17, 30, 17, 17, 30)}
SHEETS = ("stage", "street", "talk", "shop", "map", "title")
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


FILTERED = ("SCALE 4", "SCALE 4 + SMOOTH EDGES", "SCALE 4 + FSR 1", "SCALE 4 + BOTH")     # pc_smoothedges filters: NAME-filters-0 to -3


def filter_sheet(read, dest, name):
    """(problems, the file made): the close-up of `sheets` in the four windows of 1920 x 1440, each pixel three times as large."""
    x, y = busiest(read(f"{name}-4-2.ppm"), read(f"{name}-4-1.ppm"), 64, 48)
    pics = [read(f"{name}-filters-{i}.ppm") for i in range(4)]
    for pic in pics:
        if pic.shape != (1440, 1920, 3):
            raise Problem(f"{name}: a filtered window of {pic.shape}")
    alike = [f"{name}: the same window with {FILTERED[i]} and {FILTERED[j]}" for i in range(4) for j in range(i) if np.array_equal(pics[i], pics[j])]
    cells = []
    for pic, text in zip(pics, FILTERED):
        part = enlarge(pic[y * 6:(y + 48) * 6, x * 6:(x + 64) * 6], 3)
        cells.append(np.vstack([label(text, part.shape[1]), part]))
    sheet = np.vstack([np.hstack(cells[:2]), np.hstack(cells[2:])])
    sp.write_png(dest / f"{name}-filters.png", sheet.shape[1], sheet.shape[0], sheet.tobytes())
    return alike, f"{name}-filters.png"


# ---- the program -------------------------------------------------------------------------------------------------------------------

def compile_harness(out, base=None):
    """tests/pc_smoothedges.c; with `base` the renderer and the presenter of that revision before the library's, and its headers."""
    import vk_sdk
    out.parent.mkdir(parents=True, exist_ok=True)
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
    return run_harness(program, dest, [str(n), str(k)], files)


def run_harness(program, dest, how, files):
    """`scenes` at how = [N, K], or `filters` at how = []."""
    dest.mkdir(parents=True, exist_ok=True)
    env = {x: y for x, y in os.environ.items() if x not in ("DISPLAY", "WAYLAND_DISPLAY", "MML_VK_PRESENT", "MML_VK_DEVICE")}
    env.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_FRAMEBUFFER_ACCELERATION="0")
    if gpu_run.CARD in env:
        env.update(gpu_run.program_screen(env))
    p = subprocess.run([str(program), "scenes" if how else "filters", str(dest), *how, *map(str, files)], env=env, capture_output=True, text=True, timeout=1800)
    if p.returncode or "smoothedges: PASS" not in p.stdout:
        raise Problem(f"{program.name} {'scale {} drawn {} times larger'.format(*how) if how else 'filters'}: exit status {p.returncode}\n{(p.stdout + p.stderr)[-2000:]}")
    try:
        gpu_run.check_program(p.stderr, f"smooth_edges {program.name} {' '.join(how) or 'filters'}", env)
    except gpu_run.CardError as e:
        raise Problem(str(e)) from e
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
        made = sheets(lambda name: read_pnm(dest / name), sheets_dir(a), SHEETS)
        run_harness(tip, dest, [], [f for f in files if f.stem == "talk"])
        alike, path = filter_sheet(lambda name: read_pnm(dest / name), sheets_dir(a), "talk")
        problems += alike
        print("sheets  " + " ".join([*made, path]))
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


# ---- the game in a window ------------------------------------------------------------------------------------------------------------

DUMPS, SWITCHES, SETTLE = 48, 7, 17
CONTINUE = "config/pc_play_seg_maingate_ending.press"
# group: what is played. `card`: a card of config/pc_frame_moments.yaml; `made`: a card file vk_scale.sh captures leaves behind; `save`: a
# save made here by a committed route. `script`: a press file; `more`: presses after it; `random`: passes of random input after `end`.
PLAY = {
    "intro": {"what": "power-on without input: the story scene, the title, the demonstration", "end": 6000},
    "ruin": {"what": "New Game, talk, walking, fights with the lock-on, doors, a stage change; then random input (jumps, turns, START, the map)",
             "script": "config/pc_play_area2.press", "end": 4060, "random": 1500, "cd": 11},
    "boss": {"what": "Continue at the first ruin's boss door, the boss room, then random input there", "card": "ruin-boss", "end": 5500, "random": 1500, "cd": 11},
    "shop": {"what": "Continue in the Market, a talk, the shop's lists", "made": "build/pc/cards/v9-story-4.mcd", "script": CONTINUE,
             "more": [("pass:5300", "UP", 28), ("pass:5350", "CIRCLE", 6), ("pass:5400", "CIRCLE", 6), ("pass:5450", "CIRCLE", 6)]
             + [(f"pass:{p}", "CROSS", 5) for p in range(5550, 6250, 65)], "end": 6400, "random": 600, "cd": 11},
    "save": {"what": "Continue, the support car, a talk with a choice, the save screen, a save", "script": "config/pc_play_savepoint.press", "end": 10500, "cd": 11,
             "save": ("config/pc_play_citygate.press", 26560, ["--save-entry", "1", "--save-pos", "-3306,-1,1664,1024", "--save-car", "3,1"])},
    "death": {"what": "New Game, the first fight lost, GAME OVER, the attract scene, the title again", "script": "config/pc_play_death.press", "end": 7000, "cd": 11},
    "start": {"what": "Continue in the town, running, the Junk Shop's talk and lists, the START pages, a part equipped, indoors again", "card": "junk-shop",
              "moments": "config/pc_scale_play_moments.yaml", "end": 11000, "cd": 11},
}
MOMENTS = {     # PLAY's group: the moments of its input that are captured
    "save": [("save-choice", "cd:13+2200"), ("save-card", "cd:13+2800"), ("save-file", "cd:13+3480"), ("save-confirm", "cd:13+3860"), ("save-done", "cd:13+4500")],
    "death": [("death-fight", "pass:2500"), ("death-game-over", "pass:2900"), ("death-story", "pass:6900")],
    "start": [("shop-choice", "pass:7580"), ("shop-list", "pass:7920"), ("start-parts", "pass:9280"), ("shop-indoors", "pass:10980")]}

TO_LIGHT = np.array([c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in np.arange(256) / 255.0])


def block_mean(big):
    """(the mean in linear light of each 2 x 2 block, 0 to 255 and not rounded; where a block's four samples are equal)."""
    if big.ndim != 3 or big.shape[0] % 2 or big.shape[1] % 2:
        raise Problem(f"a picture of {big.shape} has no 2 x 2 blocks")
    four = np.stack([big[0::2, 0::2], big[0::2, 1::2], big[1::2, 0::2], big[1::2, 1::2]])
    m = TO_LIGHT[four].mean(axis=0)
    out = 255.0 * np.where(m <= 0.0031308, m * 12.92, 1.055 * np.maximum(m, 0.0031308) ** (1 / 2.4) - 0.055)
    same = (four == four[0]).all(axis=(0, 3))
    out[same] = four[0][same]
    return out, same


LABEL_SIZE, LABEL_DOWN = (0.68, 0.09), 103 / 240    # the title label's window (src/pc/game/frontend.c, quit_layer), in heights of the picture
WINDOW_COLOURS, WINDOW_SHADES = 0x80097F6C, 0x80097F78      # Moji_window_colours, Moji_window_gradients (config/symbols.us.main.txt)


def label_style(exe):
    """(the edges' corner shades [4, 4]; the colour added to and the one taken from what lies behind) of the game's message window."""
    if exe[:8] != b"PS-X EXE":
        raise Problem("the game's program is no PS-X EXE")
    load = int.from_bytes(exe[0x18:0x1C], "little")
    raw = [exe[a - load + 0x800:a - load + 0x800 + n] if a >= load else b"" for a, n in ((WINDOW_COLOURS, 6), (WINDOW_SHADES, 16))]
    if [len(r) for r in raw] != [6, 16]:
        raise Problem("the game's program ends before the message window's colours")
    five = np.frombuffer(raw[0], np.uint8).astype(int) >> 3
    five = five << 3 | five >> 2
    return np.frombuffer(raw[1], np.uint8).astype(int).reshape(4, 4), five[:3], five[3:]


def label_frame(shape, edges):
    """((x, y, w, h) of the label in a window of `shape`; the shade of each of its frame's pixels, -1 inside), or None: no room for one."""
    high, wide = shape[:2]
    line, w, h = (max(1, int(part * high + 0.5)) for part in (1 / 240, *LABEL_SIZE))
    x, y = (wide - w) // 2, (high - h) // 2 + int(LABEL_DOWN * high + 0.5)
    if w <= 2 * line or h <= 2 * line or x < 0 or y + h > high:
        return None
    frame = np.full((h, w), -1)
    down, along = (np.arange(h) + 0.5) / h, (np.arange(w) + 0.5) / w

    def shade(edge, end, way):
        return (edges[edge][0] + (edges[edge][end] - edges[edge][0]) * way + 0.5).astype(int)
    frame[:, :line], frame[:, w - line:] = shade(2, 2, down)[:, None], shade(3, 2, down)[:, None]
    frame[:line], frame[h - line:] = shade(0, 1, along), shade(1, 1, along)     # the corners are the upper and the lower edge's
    return (x, y, w, h), frame


def label_shown(window, edges):
    """Whether the label's whole frame stands in the window, to the pixel."""
    at = label_frame(window.shape, edges)
    if at is None:
        return False
    (x, y, w, h), frame = at
    line = frame >= 0
    return bool((window[y:y + h, x:x + w][line] == frame[line][:, None]).all())


def behind_glass(bare, added, taken):
    """What the label's inside makes of the picture behind it: one colour taken away, then half and half with the other (not rounded)."""
    return np.maximum(bare.astype(int) - taken, 0) * (127 / 255) + added * (128 / 255)


def judge_label(name, windows, bare, style):
    """The windows (on, two, off) of a vblank with the label, against the same pictures without it. Returns (problems, a report line).
    The letters' pixels and colours come from the `off` window; `on` must have the same ones and `two` the same ones twice as large."""
    problems, letters, places = [], None, {}
    edges, added, taken = style
    for mode in ("off", "on", "two"):
        shown, clean = windows[mode], bare[mode]
        if clean.shape != shown.shape:
            raise Problem(f"{name}: the picture without the label has {clean.shape}, the window {shown.shape}")
        (x, y, w, h), frame = label_frame(shown.shape, edges)
        apart = (shown != clean).any(axis=2)
        apart[y:y + h, x:x + w] = False
        if apart.any():
            problems.append(f"{name}: {int(apart.sum())} pixels outside the label of the run '{mode}' are not those of the picture without it")
        want = clean.astype(float)
        inside = np.zeros(shown.shape[:2], bool)
        inside[y:y + h, x:x + w] = frame < 0
        want[inside] = behind_glass(clean, added, taken)[inside]
        want[y:y + h, x:x + w][frame >= 0] = frame[frame >= 0][:, None]
        if mode == "off":
            letters = inside & (np.abs(shown - want).max(axis=2) > 1)
            if not letters.any():
                problems.append(f"{name}: the label has no letters")
                return problems, f"label   {name}: no letters"
            ink = letters
            colours = shown
            # a line of text is one cell of 12 of the game's pixels high, 103 below the middle
            rows = np.flatnonzero(letters.any(axis=1))
            unit, middle = shown.shape[0] / 240, shown.shape[0] / 2 + LABEL_DOWN * shown.shape[0]
            if rows[0] < middle - 6 * unit or rows[-1] >= middle + 6 * unit:
                problems.append(f"{name}: letters of the run 'off' outside the label's line of text")
        elif mode == "on":
            ink, colours = letters, windows["off"]
        else:
            big, colours = letters.repeat(2, 0).repeat(2, 1), windows["off"].repeat(2, 0).repeat(2, 1)
            # centred, a line of an odd width starts half a pixel of `off`, one of `two`, further right
            moved = [(np.roll(big, by, 1), np.roll(colours, by, 1)) for by in (0, 1)]
            ink, colours = min(moved, key=lambda m: int((shown[m[0]] != m[1][m[0]]).any(axis=1).sum()))
        want[ink] = colours[ink]
        away = np.abs(shown - want).max(axis=2)
        exact = ink | (inside & (clean == bare["off"]).all(axis=2) if mode == "on" else False)
        wrong = (inside & ~ink & (away > 1)) | (ink & (away != 0))
        if mode == "on":        # the same picture behind it: the very same pixel, without the rounding's allowance
            wrong |= exact & (shown != windows["off"]).any(axis=2)
        wrong[y:y + h, x:x + w] |= (frame >= 0) & (away[y:y + h, x:x + w] != 0)
        if wrong.any():
            problems.append(f"{name}: {int(wrong.sum())} pixels of the run '{mode}' are not the label over the picture without it")
        places[mode] = f"{mode} {w} x {h} at {x},{y}, {int(ink.sum())} of letters"
    return problems, f"label   {name}: " + "; ".join(places.values())


def in_force(plan, vblank):
    """The option's state at `vblank` with the switches [(vblank, on)] of `plan`, off at the start."""
    return [0, *(on for v, on in plan if v <= vblank)][-1]


def judge_play(label, dumps, plan, on, two, off, switched, style, bare):
    """on, two, off, switched: vblank -> the window of that run. style: label_style's. bare: vblank -> {"on", "two", "off": the same picture
    without our label}, asked only where the windows show it. Returns (problems, report lines)."""
    problems, report, changed = [], [], 0
    for v in dumps:
        a, big, b, s = on(v), two(v), off(v), switched(v)
        if a.shape != b.shape or a.shape != s.shape or big.shape != (a.shape[0] * 2, a.shape[1] * 2, 3):
            raise Problem(f"{label} vblank {v}: windows of {a.shape}, {b.shape}, {s.shape} and {big.shape}")
        labelled = {mode: label_shown(w, style[0]) for mode, w in (("on", a), ("two", big), ("off", b))}
        small, larger = a, big
        if all(labelled.values()):
            clean = bare(v)
            got, line = judge_label(f"{label} vblank {v}", {"on": a, "two": big, "off": b}, clean, style)
            problems += got
            report.append(line)
            small, larger = clean["on"], clean["two"]
        elif any(labelled.values()):
            problems.append(f"{label} vblank {v}: the title's label stands whole only in {', '.join(m for m, there in labelled.items() if there)}")
        want, same = block_mean(larger)
        away = np.abs(small - want).max(axis=2)
        wrong = int(((away > 1.0) | (same & (away != 0))).sum())
        differ = int((a != b).any(axis=2).sum())
        changed += differ
        state = in_force(plan, v)
        stale = int((s != (a if state else b)).any(axis=2).sum())
        report.append(f"window  {label} vblank {v}: {int(same.sum())} of {same.size} pixels from equal samples, {wrong} wrong; on and off differ in {differ}; "
                      f"switched ({'on' if state else 'off'}): {stale} stale")
        if wrong:
            problems.append(f"{label} vblank {v}: {wrong} pixels are not the mean of the larger picture's samples")
        if stale:
            problems.append(f"{label} vblank {v}: {stale} pixels of the switched run are not those of the run with the option {'on' if state else 'off'}")
    if not dumps or changed == 0:
        problems.append(f"{label}: the option changed no pixel of {len(dumps)} windows")
    report.append(f"windows {label}: {len(dumps)}, on and off differ in {changed} pixels over all")
    return problems, report


def contact_sheet(path, dumps, on, off, columns=8):
    rows = []
    for i in range(0, len(dumps), columns):
        part = dumps[i:i + columns]
        for get in (on, off):
            cells = [get(v) for v in part]
            cells += [np.zeros_like(cells[0])] * (columns - len(cells))
            rows.append(np.hstack(cells))
    sheet = np.vstack(rows)
    sp.write_png(path, sheet.shape[1], sheet.shape[0], sheet.tobytes())


def play_input(a, program, name, g):
    """(presses up to `end`, card arguments) of a group; the group's save is made here when it needs one."""
    presses = []
    if "script" in g:
        presses = sp.pressscript.script_to_presses((ROOT / g["script"]).read_text())
    presses += [{"spec": s, "button": b, "hold": h} for s, b, h in g.get("more", [])]
    if "card" in g:
        listed = ROOT / g["moments"] if "moments" in g else a.moments
        cards = sp.rf.load_cards(listed, sp.rf.load_moments(listed))
        path, _, _ = sp.frame_card.ensure(g["card"], cards[g["card"]], program, a.cue)
        return presses + cards[g["card"]]["press"], ["--card1", str(path), "--card1-scratch"]
    if "made" in g:
        if not (ROOT / g["made"]).is_file():
            raise Problem(f"{name}: no card {g['made']} (tools/pc/vk_scale.sh captures)")
        return presses, ["--card1", str(ROOT / g["made"]), "--card1-scratch"]
    if "save" in g:
        script, at, opts = g["save"]
        card = ROOT / sp.game_run.CARD_DIR / f"smoothedges-{name}.mcd"      # pc_game writes a card it makes there only
        card.parent.mkdir(parents=True, exist_ok=True)
        card.unlink(missing_ok=True)
        ok, msg = sp.game_run.run(program, a.timeout, OUT / "play" / f"{name}-card.log",
                                  [*sp.game_run.disc_args(a.cue, []), "--press-file", str(ROOT / script), "--save-at", f"pass:{at}", "0",
                                   "--save-card", card.name, *opts, "--frames", str(at + 100)])
        if not ok or not card.is_file():
            raise Problem(f"{name}: the save was not made ({msg})")
        return presses, ["--card1", str(card), "--card1-scratch"]
    return presses, ["--no-card1"]


ARRIVED_RE = re.compile(r"^pc_game: dumped moment (pass:\d+) .*: pass=\d+ cd=(\d+) ", re.M)     # named by its spec, not by our name


def judge_arrival(name, g, text):
    """A group that says it plays in a stage has loaded one when its script ends: the game's count of CD requests there, which the
    title and its load screen do not reach. (The boss group once began its random input during the intro and never left the menus.)"""
    if "cd" not in g:
        return []
    m = [cd for spec, cd in ARRIVED_RE.findall(text) if spec == f"pass:{g['end'] - 10}"]
    if len(m) != 1:
        return [f"{name}: the run does not say where it was at pass {g['end']}"]
    return [] if int(m[0]) >= g["cd"] else [f"{name}: only {m[0]} CD requests at pass {g['end']}, not {g['cd']}: the group never got to its stage"]


def pass_shown(text, vblank):
    """The game's pass whose picture the window showed at `vblank`: the last one a run with --trace-passes printed before it."""
    parts = re.split(rf"^pc_game: dumped the window of vblank {vblank} ", text, flags=re.M)
    passes = re.findall(r"^pc_game: pass (\d+) ", parts[0], re.M)
    if len(parts) != 2 or not passes:
        raise Problem(f"vblank {vblank}: the run does not say on which pass its window was written")
    return int(passes[-1])


def same_game(vblank, at, captured, logs):
    """The run that captured pass `at` was the game the windows show: the same RAM on every pass up to there, in every run's trace."""
    rows, _, wrong = sp.pass_rows(captured)
    if wrong or not rows or rows[-1][0] < at - 1:      # the program may end at the top of `at` before that pass's own line
        raise Problem(f"vblank {vblank}: the capture's trace does not reach pass {at}: {'; '.join(wrong) or (rows[-1][0] if rows else 'no pass')}")
    for text in logs:
        why = sp.first_differing_pass(sp.pass_rows(text)[0][:len(rows)], rows)
        if why:
            raise Problem(f"vblank {vblank}: the capture is not of the game the windows show: {why}")


def without_label(a, program, dest, vblank, logs, presses, card_opts):
    """The picture of `vblank` as the renderer draws it, without what we lay over it: the drawing commands of its pass, captured from a run
    with the same input and replayed by tests/pc_smoothedges.c as each of the runs drew them. Without a sound output no music ever ends and the
    attract scenes run at other times: --no-audio (the silent output) keeps it the same game, and its RAM on every pass has to say so."""
    at = {pass_shown(text, vblank) for text in logs}
    if len(at) != 1:
        raise Problem(f"vblank {vblank}: the runs show the passes {sorted(at)}")
    dest.mkdir(parents=True, exist_ok=True)
    scene, script = dest / f"vblank{vblank}.scn", dest / f"vblank{vblank}.press"
    pictures = {mode: dest / f"{scene.stem}-{n}-{k}.ppm" for mode, n, k in (("on", 1, 2), ("two", 2, 1), ("off", 1, 1))}
    for old in (scene, *pictures.values()):
        old.unlink(missing_ok=True)
    script.write_text(sp.pressscript.format_script(presses, min_hold=1))
    at, log = at.pop(), dest / f"vblank{vblank}.log"
    ok, msg = sp.game_run.run(program, a.timeout, log,
                              [*sp.game_run.disc_args(a.cue, []), *card_opts, "--press-file", str(script), "--no-audio", "--trace-passes",
                               "--dump-gpu-at", f"pass:{at}", str(scene), "--gpu-lead", "3", "--exit-after-dumps"])
    if not ok or not scene.is_file():
        raise Problem(f"vblank {vblank}: no capture of the picture under the label ({msg})")
    same_game(vblank, at, log.read_text(errors="replace"), logs)
    tip = OUT / "label-replay"
    if not tip.is_file():
        compile_harness(tip)
    for n, k in ((1, 2), (2, 1), (1, 1)):
        harness(tip, dest, n, k, [scene])
    return {mode: read_pnm(path) for mode, path in pictures.items()}


def play_group(a, program, name, g):
    out = OUT / "play"
    presses, card_opts = play_input(a, program, name, g)
    frames = g["end"] + g.get("random", 0)
    if "random" in g:
        presses = presses + sp.random_presses(random.Random(f"play-{name}"), g["end"] + 1, g["random"] - 40)
    end = [{"name": "there", "spec": f"pass:{g['end'] - 10}"}, {"name": "end", "spec": f"pass:{frames - 5}"}]
    base = sp.Run(a, program, out, name, "original", [], end, presses, card_opts, frames)
    report = [f"group   {name}: {g['what']}", base.line()]
    at = [m for m in sp.MOMENT_RE.findall(base.text) if m[0] == end[1]["spec"]]
    if not base.ok or len(at) != 1:
        return [f"{base.name}: the run did not end at its frame bound ({base.msg}; log {base.log})"], report
    lost = judge_arrival(name, g, base.text)
    if lost:
        return lost, report
    last = int(at[0][2])
    step = (last - 60) // DUMPS
    if step < SETTLE:
        raise Problem(f"{name}: {last} vblanks are too few for {DUMPS} windows")
    dumps = [60 + step * (i + 1) for i in range(DUMPS)]
    at = sorted(random.Random(f"switch-{name}").sample(range(DUMPS - 1), SWITCHES))
    plan = [(dumps[i] + 1, 1 - k % 2) for k, i in enumerate(at)]       # right after a window, so the next one is `step` - 1 later
    flips = [x for v, on in plan for x in ("--smooth-edges-at", f"{v}:{on}")]
    todo = [("on", sp.scale_args(1) + ["--smooth-edges"], 1, ["pc_game: Smooth edges on"]), ("two", sp.scale_args(2), 2, []), ("off", sp.scale_args(1), 1, []),
            ("switched", sp.scale_args(1) + flips, 1, [f"pc_game: Smooth edges {'on' if on else 'off'} from vblank {v}" for v, on in plan])]
    with ThreadPoolExecutor(a.jobs) as pool:
        runs = dict(zip((t[0] for t in todo),
                        pool.map(lambda t: sp.Run(a, program, out, name, t[0], t[1], [], presses, card_opts, frames, window=True, shown=dumps), todo)))
    problems = []
    for mode, _, scale, lines in todo:
        run = runs[mode]
        report.append(run.line())
        if not run.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
            continue
        problems += [f"{run.name}: {p}" for p in sp.judge_vulkan(run, [scale]) + judge_smooth_lines(run, lines)]
        got, more = sp.judge_definition(base, run)
        problems += got
        report += more
    if any(not r.ok for r in runs.values()):
        return problems, report

    def window(mode):
        return lambda v: read_pnm(runs[mode].shown_files[v])
    exe = ROOT / "extract/us/disc/ROCK_NEO.EXE"
    if not exe.is_file():
        raise Problem(f"{exe.name} is not extracted: run `make extract`")

    def bare(v):
        return without_label(a, program, out / name / "label", v, [runs[m].text for m in ("on", "two", "off")], presses, card_opts)
    got, more = judge_play(name, dumps, plan, window("on"), window("two"), window("off"), window("switched"), label_style(exe.read_bytes()), bare)
    if a.sheets:
        contact_sheet(sheets_dir(a) / f"play-{name}.png", dumps, window("on"), window("off"))
    return problems + got, report + more


def same_pictures(names, picture):
    """Two moments of one part of the game that show the same picture: the game stood still and one of them was never reached. (The
    story after a GAME OVER was once a second capture of GAME OVER.)"""
    seen, problems = {}, []
    for n in names:
        p = picture(n)
        key = (p.shape, p.tobytes())
        if key in seen:
            problems.append(f"{n}: the same picture as {seen[key]}: the game never got to this moment")
        seen.setdefault(key, n)
    return problems


def moments(a):
    """judge_pictures on captures of its own: each a run of pc_game that ends at the moment."""
    program = game_program(a)
    dest, jobs, problems = OUT / "moments", [], []
    dest.mkdir(parents=True, exist_ok=True)
    for old in [*dest.glob("*.scn"), *dest.rglob("*.p[pg]m")]:
        old.unlink()
    for group in a.group or list(MOMENTS):
        presses, card_opts = play_input(a, program, group, PLAY[group])
        script = dest / f"{group}.press"
        script.write_text(sp.pressscript.format_script(presses, min_hold=1))
        jobs += [(name, spec, script, card_opts) for name, spec in MOMENTS[group]]

    def capture(job):
        name, spec, script, card_opts = job
        ok, msg = sp.game_run.run(program, a.timeout, dest / f"{name}.log",
                                  [*sp.game_run.disc_args(a.cue, []), *card_opts, "--press-file", str(script),
                                   "--dump-gpu-at", spec, str(dest / f"{name}.scn"), "--gpu-lead", "3", "--exit-after-dumps",
                                   "--audio-wav", str(dest / f"{name}.wav")])      # without a sound sink GAME OVER never ends
        return [] if ok and (dest / f"{name}.scn").is_file() else [f"{name}: no capture at {spec} ({msg})"]
    names = [j[0] for j in jobs]
    with ThreadPoolExecutor(a.jobs) as pool:
        for got in pool.map(capture, jobs):
            problems += got
        if problems:
            return problems, f"moments: {' '.join(names)}"
        tip = compile_harness(OUT / "tip")
        todo = [(1, 0)] + [(n, 1) for n in ALL_SCALES] + [(n, 2) for n in SCALES]
        logs = list(pool.map(lambda t: harness(tip, dest, *t, [dest / f"{n}.scn" for n in names]), todo))
    print(logs[0], end="")
    problems, report = judge_pictures(lambda name: read_pnm(dest / name), names, base=False)
    problems += same_pictures(names, lambda n: read_pnm(dest / f"{n}-1-1.ppm"))
    print("\n".join(report))
    if a.sheets:
        contact_sheet(sheets_dir(a) / f"moments-{'-'.join(a.group or MOMENTS)}.png", names, lambda n: read_pnm(dest / f"{n}-2-2.ppm"),
                      lambda n: read_pnm(dest / f"{n}-2-1.ppm"), 3)
    return problems, f"moments: {len(names)} captures, {len(todo)} replays"


def sheets_dir(a):
    where = Path(a.sheets).expanduser().resolve()
    if where == ROOT or ROOT in where.parents:
        raise Problem(f"--sheets {where} is inside the checkout: game output never goes there")
    where.mkdir(parents=True, exist_ok=True)
    return where


def game_program(a):
    program = ROOT / a.program
    if not program.is_file():
        raise Problem(f"{a.program} not found: run `make pc-vk-game`")
    os.environ.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
    for name in ("DISPLAY", "WAYLAND_DISPLAY"):
        os.environ.pop(name, None)
    (OUT / "play").mkdir(parents=True, exist_ok=True)
    return program


def play(a):
    program = game_program(a)
    names, problems = a.group or list(PLAY), []
    (OUT / "label-replay").unlink(missing_ok=True)      # built from this checkout, when a window first needs it
    for name in names:
        try:
            got, report = play_group(a, program, name, PLAY[name])
        except (Problem, sp.Problem) as e:
            got, report = [str(e)], []
        print("\n".join(report), flush=True)
        problems += got
    return problems, f"play: {' '.join(names)}, {DUMPS} windows and {SWITCHES} switches a group"


COST_TIMEOUT = 150
COST_DEVICE_RE = re.compile(r"^cost: scale \d+ smooth edges (?:on|off) on (.+): [0-9.]+ ms a frame over all captures$", re.M)


def cost_env(base_env=None):
    """Environment for `cost`: inside gpu_run.py use its hidden X11 screen; in a --gpu job outside gpu_run.py refuse;
    otherwise keep the caller's display driver instead of forcing SDL_VIDEO_DRIVER=offscreen."""
    src = os.environ if base_env is None else base_env
    env = {x: y for x, y in src.items() if x != "MML_VK_PRESENT"}
    if gpu_run.CARD in env:
        for k in ("WAYLAND_DISPLAY", "SDL_VIDEODRIVER"):
            env.pop(k, None)
        env.update(gpu_run.program_screen(env))
    elif env.get("MJS_GPU") == "1":
        raise Problem("cost in a --gpu job must run through tools/pc/gpu_run.py")
    elif not any(env.get(k) for k in ("SDL_VIDEO_DRIVER", "SDL_VIDEODRIVER", "DISPLAY", "WAYLAND_DISPLAY")):
        env["SDL_VIDEO_DRIVER"] = "offscreen"
    env["SDL_AUDIO_DRIVER"] = "dummy"
    return env


def cost(a):
    files = capture_files(a.captures)
    env = cost_env()
    tip = compile_harness(OUT / "tip")
    problems = []
    for n in SCALES:
        for k in (1, 2):
            label = f"scale {n} drawn {k} times larger"
            try:
                p = subprocess.run([str(tip), "cost", str(n), str(k), str(a.passes), *map(str, files)], env=env,
                                   capture_output=True, text=True, timeout=COST_TIMEOUT)
            except subprocess.TimeoutExpired:
                problems.append(f"{label}: timed out after {COST_TIMEOUT} s")
                continue
            rows = re.findall(r"^cost: .*$", p.stdout, re.M)
            print("\n".join(rows))
            if p.returncode or len(rows) != len(files) + 1:
                problems.append(f"{label}: exit status {p.returncode}, {len(rows)} rows\n{(p.stdout + p.stderr)[-1000:]}")
            if gpu_run.CARD in env:
                try:
                    gpu_run.check_program(p.stderr, f"smooth_edges cost {label}", env)
                    m = COST_DEVICE_RE.search(p.stdout)
                    if m is None:
                        gpu_run.note(f"smooth_edges cost draw {label}", ["no drawing device line in cost output"], env)
                        raise gpu_run.CardError(f"smooth_edges cost draw {label}: no drawing device line")
                    gpu_run.check_device(m[1], f"smooth_edges cost draw {label}", env)
                except gpu_run.CardError as e:
                    problems.append(f"{label}: {e}")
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
    s.set_defaults(game_arg=[])  # scale_play.probe forwards this to vk_shadow.probe
    s.add_argument("--program", default="build/pc/pc_game")
    s.add_argument("--cue", default=sp.game_run.DEFAULT_CUE)
    s.add_argument("--moments", default=str(sp.rf.MOMENTS_FILE))
    s.add_argument("--only", action="append", default=[])
    s.add_argument("--scales", type=int, nargs="+", default=[1, 2, 4], choices=SCALES)
    s.add_argument("--jobs", type=int, default=3)
    s.add_argument("--timeout", type=float, default=7200.0)
    s = sub.add_parser("moments")
    s.add_argument("--program", default="build/pc/pc_game")
    s.add_argument("--cue", default=sp.game_run.DEFAULT_CUE)
    s.add_argument("--moments", default=str(sp.rf.MOMENTS_FILE))
    s.add_argument("--group", action="append", default=[], choices=sorted(MOMENTS))
    s.add_argument("--sheets", default="")
    s.add_argument("--jobs", type=int, default=4)
    s.add_argument("--timeout", type=float, default=7200.0)
    s = sub.add_parser("play")
    s.add_argument("--program", default="build/pc/pc_game")
    s.add_argument("--cue", default=sp.game_run.DEFAULT_CUE)
    s.add_argument("--moments", default=str(sp.rf.MOMENTS_FILE))
    s.add_argument("--group", action="append", default=[], choices=sorted(PLAY))
    s.add_argument("--sheets", default="")
    s.add_argument("--jobs", type=int, default=4)
    s.add_argument("--timeout", type=float, default=7200.0)
    s = sub.add_parser("cost")
    s.add_argument("--captures", default="build")
    s.add_argument("--passes", type=int, default=60)
    a = ap.parse_args(argv)
    try:
        problems, summary = {"pictures": pictures, "moments": moments, "states": states, "play": play, "cost": cost}[a.part](a)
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
