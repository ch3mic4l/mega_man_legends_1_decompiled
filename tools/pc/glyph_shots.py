#!/usr/bin/env python3
"""The button pictures of the text boxes as the window shows them (docs/design-2.0/glyphs.md, "Sharp pictures").

    tools/pc/gpu_run.py -- .venv/bin/python tools/pc/glyph_shots.py --out DIR [--only ROUTE ...] [--looks NAME ...] [--scales 1 4] [--jobs 3]

Only in a `tools/mjs/run.py --gpu` job, after `make` and `make pc-vk-sdk`: builds pc_game with the Vulkan renderer and a copy of it that is told
which device the player holds (glyph_shots_probe.c). Each route is played once without a window, which names the vblank of each moment, then once
in a window for every look and scale. DIR gets ROUTE-MOMENT-LOOK-SCALEx.png, each the window's own pixels (1280x960). They are game output:
DIR inside the checkout is refused. A moment that did not come, a picture missing or of another size, or a run that failed: exit 1."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools/pc")]
import game_run  # noqa: E402
from pc import probe_link  # noqa: E402
from scale_play import read_ppm, scale_args, write_png  # noqa: E402

PROGRAM = ROOT / "build/pc/glyph_shots"
WRAPS = ("pc_glyph_refresh", "pc_pad_sdl_device")
WINDOW = 4
# The press file, its moments, and how many passes the run has: the tutorial's first boxes and the question after them, and the title's Options screen.
ROUTES = {
    "talk": ("config/pc_play_area2.press", [f"pass:{n}" for n in range(1206, 1345, 6)], 1360),
    "options": ("config/pc_options_start.press", [f"cd:9+{n}" for n in range(440, 941, 20)], 3000),
}
LOOKS = {"ybax": ("pad", "ybax"), "xaby": ("pad", "xaby"), "shapes": ("pad", "shapes"), "keyboard": ("key", "auto"), "mouse": ("mouse", "auto")}
MOMENT = re.compile(r"^pc_game: dumped moment (\S+) .*: pass=(\d+) cd=\d+ since=\d+ vblank=(\d+) ", re.M)


def play(name, extra, device, work, label, timeout):
    press, _, frames = ROUTES[name]
    log = ROOT / "build/pc" / f"glyph_shots-{label}.log"
    args = ["--press-file", str(ROOT / press), "--frames", str(frames), *game_run.disc_args(None, []),
            *game_run.card_args([], f"glyph-{label}"), *extra]
    command = ["env", f"GLYPH_DEVICE=1:{device}", str(PROGRAM)]
    program = work / f"{label}.sh"      # game_run starts one program: this one sets the device, which differs between runs side by side
    program.write_text("#!/bin/sh\nexec " + " ".join(f"'{c}'" for c in command) + ' "$@"\n')
    program.chmod(0o755)
    ok, said = game_run.run(program, timeout, log, args)
    text = log.read_text(errors="replace")
    if not ok or f"GLYPH_DEVICE {device} from pass 1" not in text:
        raise SystemExit(f"glyph_shots: {label}: {said}\n{text[-1500:]}")
    return text


def survey(name, work, timeout):
    """{moment: vblank}; a moment that did not come ends the tool"""
    moments = ROUTES[name][1]
    extra = []
    for i, m in enumerate(moments):
        extra += ["--dump-at", m, str(ROOT / f"build/pc/glyph_survey-{name}-{i}.png")]
    text = play(name, extra, "pad", work, f"{name}-survey", timeout)
    came = {m: int(v) for m, _, v in MOMENT.findall(text)}
    lost = [m for m in moments if m not in came]
    if lost:
        raise SystemExit(f"glyph_shots: {name}: {len(lost)} moments did not come: {lost[:4]}")
    return came


def shots(name, look, scale, came, out, work, timeout):
    device, layout = LOOKS[look]
    label = f"{name}-{look}-{scale}x"
    files = {v: work / f"{label}-{v}.ppm" for v in came.values()}
    extra = ["--window", "--dump-shown", "--unpaced", *scale_args(WINDOW, [] if scale == WINDOW else [(1, scale)]),
             "--option", f"controls.button_pictures={layout}"]
    for v, path in files.items():
        extra += ["--dump-frame", str(v), str(path)]
    play(name, extra, device, work, label, timeout)
    for moment, v in came.items():
        w, h, rgb = read_ppm(files[v])
        if (w, h) != (320 * WINDOW, 240 * WINDOW):
            raise SystemExit(f"glyph_shots: {label} {moment}: the window is {w}x{h}")
        write_png(out / f"{name}-{re.sub('[^0-9a-z]+', '_', moment)}-{look}-{scale}x.png", w, h, rgb)
        files[v].unlink()
    return label


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--only", nargs="+", choices=ROUTES, default=list(ROUTES))
    ap.add_argument("--looks", nargs="+", choices=LOOKS, default=["ybax", "xaby", "shapes", "keyboard"])
    ap.add_argument("--scales", nargs="+", type=int, choices=(1, 2, 4, 8), default=[1, 4])
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--timeout", type=float, default=600)
    a = ap.parse_args(argv)
    out = a.out.resolve()
    if out.is_relative_to(ROOT):
        ap.error("--out: the pictures are game output and stay outside the checkout")
    out.mkdir(parents=True, exist_ok=True)
    os.environ.update(MML_VK="1", SDL_AUDIO_DRIVER="dummy")
    os.environ.setdefault("SDL_VIDEO_DRIVER", "offscreen")
    probe_link.link("tools/pc/glyph_shots_probe.c", PROGRAM, WRAPS, [
        "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-Iinclude", "-Isrc/pc", "-Isrc/pc/runtime",
        "-Isrc/pc/sdl", "-Ibuild/pc/sdl3/install/include"])
    with tempfile.TemporaryDirectory(prefix="glyph-shots-") as folder, ThreadPoolExecutor(a.jobs) as pool:
        work = Path(folder)
        came = dict(zip(a.only, pool.map(lambda n: survey(n, work, a.timeout), a.only)))
        runs = [(n, look, s) for n in a.only for look in a.looks for s in a.scales]
        for label in pool.map(lambda r: shots(*r, came[r[0]], out, work, a.timeout), runs):
            print(f"glyph_shots: {label}", flush=True)
    print(f"glyph_shots: {len(runs)} runs, {sum(len(came[n]) for n, _, _ in runs)} pictures in {out}")


if __name__ == "__main__":
    main()
