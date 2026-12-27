#!/usr/bin/env python3
"""The game's replays at each scale of the Vulkan renderer (`make pc-vk-scaleplay`; docs/design-2.0/scale-play.md; task
m7-scaleplay20a). The synthetic half is tests/test_pc_scaleplay.py.

    .venv/bin/python tools/pc/scale_play.py [--part chains|twins|shown|pace ...] [--only NAME ...] [--scales 1 2 4] [--seeds 11 12]
                                            [--random-passes N] [--changes N] [--pictures DIR] [--out build/pc/scaleplay]
                                            [--moments FILE [--press-file FILE]]
                                            [--by-rows] [--program build/pc/pc_game] [--cue CUE] [--timeout SECONDS]

Needs a pc_game built with the Vulkan renderer (`make pc-vk-game`), the disc image and a Vulkan driver (the pinned CPU one will
do: `make pc-vk-scaleplay VK_SWDRIVER=1`). The moments and their groups are tools/pc/vk_shadow.py's (one run from power-on for
the moments without a card, one per card after Continue); every run of a group has the same scripted input and the same frame
bound, and `--trace-passes`: a hash of the whole of the game's RAM at the top of every pass of the frame loop.

THE DEFINITION this judges (the twin test): with the same input, a run on the Vulkan renderer at any scale, with or without
changes of scale on the way, gives on every pass the same game RAM as the run on the original renderer, the same RAM hash
chain at the CD checkpoints and the same sound, sample for sample. No exception. Where two runs part, the first differing
pass is printed.

  chains   headless. Per group: `off` (the original renderer), `vulkan` at each of --scales from the start, and `change`: the
           Vulkan renderer with --changes changes of scale at random vblanks (seeded; `--scale-at`). Judged: the definition;
           no fall back; `pc_game: scale N` printed; every moment's picture (the display area at the original size) equal
           among all the Vulkan runs, the change run included. Printed: the seconds per pass of each run (information).
  twins    headless. Per group and seed of --seeds: after the group's last moment --random-passes passes of random pad input
           (seeded: buttons and chords of all 14, holds of 1 to 40 passes), `off` against `vulkan` at a scale the seed picks,
           with one change of scale at a random vblank. Judged: the definition.
  shown    in a window on SDL's offscreen video driver (set here), `--dump-shown`: the pictures are the window's own pixels.
           Per group three runs in a window of four times the original size: scale 4, scale 1, and `change`, which goes
           from 1 to 4 and back at --changes random vblanks. Around each change the window is written at the vblanks -1, 0,
           1, 4, 16, 64 and 256 from it (the later ones only while that scale is in force; with the moments' own at most
           64 pictures a run, the program's bound: a plan over it is refused before any run). Judged: the definition;
           one vblank before a change the window equals the run that has the old scale throughout; from 16 vblanks after
           it, the run that has the new scale throughout, but for the pixels the game has not drawn again (kept_or_wrong:
           equal to the old scale's run, and unchanged in both runs since the change; a still picture during a load keeps
           its enlarged pixels until the game draws). Printed per change: the pixels that differ from that run at each of
           the vblanks, kept and wrong apart. `--pictures DIR`: for every moment the window at scale 1 beside the window
           at scale 4 as one PNG, and for a change with kept pixels the change run beside the new scale's run, in DIR
           (outside the checkout; game output). The window does not wait for 1/60 s (`--unpaced`), which the next part allows.
  pace     only when asked for: what `--unpaced` may change, which is nothing but the time. Per group and seed two runs of the
           Vulkan renderer in the same window with --random-passes passes of random input after the last moment, one paced
           at 60 vblanks a second and one not. Judged: the definition between the two, and the window's pixels at the moments
           and at 12 random vblanks; the paced run took its vblanks' time (else nothing was tested).

`--by-rows` (chains and twins): the renderer and its first scale are chosen by the option rows a player has (graphics.renderer,
graphics.resolution) and not by --renderer and --scale.

Last line `pc-vk-scaleplay: PASS|FAIL ...`. Exit status: 0 pass, 1 a check failed or a run failed, 2 setup error."""
import argparse
import hashlib
import os
import random
import re
import struct
import sys
import tempfile
import time
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import frame_card  # noqa: E402
import game_run  # noqa: E402
import pressscript  # noqa: E402
import redux_frame as rf  # noqa: E402
import vk_shadow as vs  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_OUT = "build/pc/scaleplay"
PARTS = ("chains", "twins", "shown")     # by default; "pace" only when asked for
PASS_RE = re.compile(r"^pc_game: pass (\d+) ram=([0-9a-f]{16}) scale=(\d)$", re.M)
MOMENT_RE = re.compile(r"^pc_game: dumped moment (\S+) .*: pass=(\d+) cd=\d+ since=\d+ vblank=(\d+) ", re.M)
SHOWN_RE = re.compile(r"^pc_game: dumped the window of vblank (\d+) \((\d+)x(\d+), scale (\d)\) to ", re.M)
SCALE_RE = re.compile(r"^pc_game: scale .*$", re.M)
OFFSETS = (-1, 0, 1, 4, 16, 64, 256)    # the vblanks around a change the `shown` part writes the window at
MAX_DUMPS = 64                          # the pictures one run of pc_game writes (PC_FRONTEND_MAX_DUMPS; tests/test_scale_play.py
                                        # reads the header and holds the two together)
SETTLED = 16                            # ... and the one from which the window must equal the run with the new scale throughout,
                                        # but for what the game has not drawn again (kept_or_wrong)
WINDOW = 4                              # the `shown` part's window: this many times the original size
MIN_GAP = 40                            # vblanks between two changes of one run


class Problem(Exception):
    pass


def scale_args(scale, plan=(), by_rows=False):
    """pc_game's arguments for the Vulkan renderer at `scale`, with the changes [(vblank, scale)] of `plan`; `by_rows`: chosen by the
    option rows (--by-rows). An argument, not a global: main() once set one before it refused a call, and every later caller of the
    process got the rows."""
    if by_rows:
        out = ["--option", "graphics.renderer=high", "--option", f"graphics.resolution={'original' if scale == 1 else f'{scale}x'}"]
    else:
        out = ["--renderer", "vulkan", "--scale", str(scale)]
    for vblank, to in plan:
        out += ["--scale-at", f"{vblank}:{to}"]
    return out


def pass_rows(text):
    """[(pass, RAM hash)] of a log's --trace-passes lines, the scales the lines name in order of appearance, and what is wrong
    with the trace itself: a line that began and cannot be read (the log takes the game's stderr too, and a line from there
    once cut a trace line in two: the pass was then missing from the list, not different), passes out of order, or passes without a line."""
    found = PASS_RE.findall(text)
    rows = [(int(p), h) for p, h, _ in found]
    scales = list(dict.fromkeys(int(s) for _, _, s in found))
    wrong = []
    begun = text.count("pc_game: pass ")
    if begun != len(rows):
        wrong.append(f"{begun - len(rows)} of {begun} trace lines cannot be read")
    back = [(x[0], y[0]) for x, y in zip(rows, rows[1:]) if y[0] <= x[0]]
    if back:
        wrong.append(f"the trace's passes are out of order: pass {back[0][1]} follows pass {back[0][0]}")
    lost = [(0, rows[0][0])] if rows and rows[0][0] > 1 else []     # a pass two traces lack alike is compared by neither
    lost += [(x[0], y[0]) for x, y in zip(rows, rows[1:]) if y[0] > x[0] + 1]
    if lost and not wrong:
        wrong.append(f"the trace has no line for the passes {lost[0][0] + 1} to {lost[0][1] - 1}")
    return rows, scales, wrong


def first_differing_pass(ref, other):
    """None when the two lists of pass_rows are equal, else one line naming the first pass where they part."""
    for a, b in zip(ref, other):
        if a != b:
            return f"first differing pass {a[0]} (RAM {a[1]} against {b[1]}" + (f" at pass {b[0]}" if a[0] != b[0] else "") + ")"
    if len(ref) != len(other):
        return f"{len(ref)} passes against {len(other)}; the shorter run ends at pass {min(len(ref), len(other))}"
    return None


def plan_changes(rng, count, first, last, scales, start):
    """`count` changes [(vblank, scale)] at random vblanks of first..last, MIN_GAP apart, each to another scale than the one in force."""
    if last - first < count * MIN_GAP * 2:
        raise Problem(f"no room for {count} changes between vblank {first} and {last}")
    while True:
        at = sorted(rng.sample(range(first, last), count))
        if all(b - a >= MIN_GAP for a, b in zip(at, at[1:])):
            break
    plan, now = [], start
    for v in at:
        now = rng.choice([s for s in scales if s != now])
        plan.append((v, now))
    return plan


def random_presses(rng, first_pass, passes):
    """Random pad input for `passes` passes from `first_pass`: single buttons and chords of up to three, held 1 to 40 passes."""
    out, p = [], first_pass
    while p < first_pass + passes:
        buttons = rng.sample(pressscript.BUTTONS, rng.choice((1, 1, 1, 2, 2, 3)))
        hold = rng.randint(1, 40)
        out.append({"spec": f"pass:{p}", "button": pressscript.norm_buttons(buttons), "hold": hold})
        p += rng.randint(1, hold + 20)
    return out


def power_on_presses(moments_file, press_file):
    """The input of the run from power-on: the moments file's `press:` list, or the committed press script --press-file names.
    Both at once is a SetupError: the run has one input."""
    presses = rf.load_presses(moments_file)
    if not press_file:
        return presses
    if presses:
        raise rf.SetupError(f"--press-file and the `press:` list of {moments_file}: one input for the run from power-on, not two")
    return rf.load_run_presses(rf.repo_file(press_file, "--press-file", "press file"), "--press-file")


def kept_or_wrong(got, new, old, new0, old0):
    """After a change of scale, the window `got` against the window `new` of the run that has the new scale throughout, pixel by
    pixel (RGB bytes of one size). Returns (kept, wrong). A differing pixel is KEPT when it is what the game has not drawn again
    since the change, shown as the enlarged pixel it was: it equals `old` (the run with the old scale throughout, at the same
    vblank), and neither of those two runs has changed that pixel since the vblank of the change (`new0`, `old0`: their windows
    then). Every other differing pixel is WRONG: a place the game drew again that is not at the new scale, or a third value."""
    if not len(got) == len(new) == len(old) == len(new0) == len(old0) or len(got) % 3:
        raise Problem("windows of different sizes cannot be compared")
    kept = wrong = 0
    if got == new:
        return 0, 0
    for i in range(0, len(got), 3):
        px = got[i:i + 3]
        if px != new[i:i + 3]:
            if px == old[i:i + 3] and new[i:i + 3] == new0[i:i + 3] and px == old0[i:i + 3]:
                kept += 1
            else:
                wrong += 1
    return kept, wrong


def check_dumps(label, dumps):
    """The `shown` part's plan of pictures for one run: pc_game writes at most MAX_DUMPS and refuses the run otherwise, so a plan
    over it is named here, before the group's runs, with the way out."""
    if len(dumps) > MAX_DUMPS:
        raise Problem(f"{label}: the plan asks one run for {len(dumps)} pictures of the window, pc_game writes at most {MAX_DUMPS}: "
                      "fewer --changes, or fewer moments in the group")


def write_png(path, w, h, rgb):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    rows = b"".join(b"\0" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b""))


def read_ppm(path):
    data = Path(path).read_bytes()
    m = re.match(rb"P6\n(\d+) (\d+)\n255\n", data)
    if not m or len(data) - m.end() != int(m.group(1)) * int(m.group(2)) * 3:
        raise Problem(f"{path} is not a picture of the window")
    return int(m.group(1)), int(m.group(2)), data[m.end():]


class Run:
    """One run of pc_game and what it left."""

    def __init__(self, a, program, out, label, mode, args, moments, presses, card_opts, frames, window=False, shown=(), paced=False):
        self.name = f"{label} {mode}"
        folder = out / label / mode
        folder.mkdir(parents=True, exist_ok=True)
        log = rf.checked_destination(folder / "pc_game.log", "the program log")
        ramhash = rf.checked_destination(folder / "ramhash.json", "the RAM hash file")
        wav = rf.checked_destination(folder / "sound.wav", "the sound file")
        for f in (ramhash, wav):
            f.unlink(missing_ok=True)
        extra, self.files, self.shown_files = [], {}, {}
        if window:
            for v in sorted(set(shown)):
                self.shown_files[v] = rf.checked_destination(folder / f"window-{v}.ppm", "a picture")
                self.shown_files[v].unlink(missing_ok=True)
                extra += ["--dump-frame", str(v), str(self.shown_files[v])]
            extra += ["--window", "--dump-shown", *([] if paced else ["--unpaced"])]
        else:
            for m in moments:
                self.files[m["name"]] = rf.checked_destination(folder / f"{m['name']}.png", "a picture")
                self.files[m["name"]].unlink(missing_ok=True)
                extra += ["--dump-at", m["spec"], str(self.files[m["name"]])]
        extra += ["--frames", str(frames), "--ramhash", str(ramhash), "--checkpoints", str(vs.MAX_CHECKPOINTS), "--audio-wav", str(wav),
                  "--trace-passes", *game_run.disc_args(a.cue, []), *card_opts, *args]
        began = time.monotonic()
        with tempfile.TemporaryDirectory(prefix="scaleplay-input-", dir=out) as work:
            script = Path(work) / "run.press"
            script.write_text(pressscript.format_script(presses, min_hold=1))
            ok, msg = game_run.run(program, a.timeout, log, extra + ["--press-file", str(script)])
        self.seconds = time.monotonic() - began
        self.msg = msg.removeprefix("pc-game: ")
        self.text = log.read_text(errors="replace")
        self.ok = ok and f"frames {frames} reached" in msg
        self.log = log
        self.passes, self.scales, self.trace_wrong = pass_rows(self.text)
        self.chain = self.sound = None
        if self.ok:
            try:
                self.chain = vs.chain(ramhash)
            except (OSError, ValueError, KeyError):
                pass
            if wav.is_file():
                self.sound = (wav.stat().st_size, hashlib.sha256(wav.read_bytes()).hexdigest())

    def picture(self, name):
        return rf.read_png(self.files[name].read_bytes()) if self.files[name].is_file() else None

    def window(self, vblank):
        return read_ppm(self.shown_files[vblank]) if self.shown_files[vblank].is_file() else None

    def line(self):
        per = f", {1000 * self.seconds / len(self.passes):.1f} ms a pass over {len(self.passes)} passes" if self.passes else ""
        return f"run     {self.name}: {self.msg} ({self.seconds:.0f} s{per})"


def judge_vulkan(run, scales_wanted):
    """The problems of a Vulkan run's own lines: it started, never fell back, said its scale, and drew at the scales wanted."""
    problems = []
    if "Vulkan cannot start" in run.text or "Vulkan stopped" in run.text:
        problems.append("the Vulkan renderer did not start or fell back")
    if "gpu_select: renderer=vulkan" not in run.text or not re.search(r"fallbacks=0\b", run.text):
        problems.append("the run did not end on the Vulkan renderer without a fall back")
    if "does not fit" in run.text or "original size" in run.text:
        problems.append("a scale did not fit, or the window showed the original size: " + "; ".join(SCALE_RE.findall(run.text))[:200])
    if run.scales != list(scales_wanted):
        problems.append(f"the passes ran at the scales {run.scales}, not {list(scales_wanted)}")
    return problems


def judge_definition(ref, run):
    """The twin definition for `run` against `ref` (the original renderer): every pass's RAM, the checkpoint chain, the sound."""
    problems, report = [], []
    if not ref.passes or len(ref.passes) < 100:
        problems.append(f"{ref.name}: only {len(ref.passes)} passes traced")
    for x in (ref, run):    # a trace that is not whole is no evidence, whatever the comparison below says
        problems += [f"{x.name}: {w}" for w in x.trace_wrong]
    why = first_differing_pass(ref.passes, run.passes)
    report.append(f"passes  {run.name}: {len(run.passes)} passes, " + ("RAM equal to off's on every pass" if why is None else f"DIFFERENT: {why}"))
    if why is not None:
        problems.append(f"{run.name}: the game's RAM differs from off's: {why}")
    if ref.chain is None or run.chain is None:
        problems.append(f"{run.name}: no RAM hash chain")
    else:
        why = vs.compare_chains(ref.chain, run.chain)
        report.append(f"chain   {run.name}: {len(run.chain)} checkpoints, " + ("equal to off's" if why is None else f"DIFFERENT: {why}"))
        if why is not None:
            problems.append(f"{run.name}: the RAM hash chain differs from off's: {why}")
    if ref.sound is None or run.sound is None or ref.sound[0] < 100000:
        problems.append(f"{run.name}: no sound file to compare ({ref.sound}, {run.sound})")
    else:
        same = ref.sound == run.sound
        report.append(f"sound   {run.name}: {run.sound[0]} bytes, " + ("equal to off's" if same else "DIFFERENT from off's"))
        if not same:
            problems.append(f"{run.name}: the sound differs from off's")
    return problems, report


def judge_pictures(label, names, modes, pictures):
    """The pictures at the original size, {(mode, name): (w, h, RGB bytes) or None} with the original renderer's under "off": each
    is there, each has the size of off's, and the Vulkan runs' (`modes`, the first at the lowest scale) are equal to each other.
    How far they lie from off's is only reported: two renderers may differ inside the tolerance vk_shadow.py holds."""
    problems, report = [], []
    for name in names:
        ref, first = pictures.get(("off", name)), pictures.get((modes[0], name))
        if ref is None:
            problems.append(f"{label} off: no picture of {name}: nothing to hold the others against")
        for mode in modes:
            pic = pictures.get((mode, name))
            if pic is None:
                problems.append(f"{label} {mode}: no picture of {name}")
                continue
            if ref is not None and pic[:2] != ref[:2]:
                problems.append(f"{label} {mode}: the picture of {name} is {pic[0]}x{pic[1]}, off's is {ref[0]}x{ref[1]}")
            if first is not None and pic != first:
                n, _ = vs.differing_pixels(first[2], pic[2]) if first[:2] == pic[:2] else (-1, 0)
                problems.append(f"{label} {mode}: the picture of {name} at the original size differs from {modes[0]}'s in "
                                + (f"{n} pixels" if n >= 0 else "its size"))
        if ref is not None and first is not None and ref[:2] == first[:2]:
            n, worst = vs.differing_pixels(ref[2], first[2])
            report.append(f"picture {name}: {ref[0]}x{ref[1]}, equal among the Vulkan runs checked above; they differ from off in {n} pixels"
                          + (f" (largest channel difference {worst} of 255)" if n else ""))
    return problems, report


def probe(a, program, out, label, moments, presses, card_opts):
    """vk_shadow's probe; returns (last pass, {moment name: vblank}, last vblank)."""
    end, msg = vs.probe(a, program, out / label, label, moments, presses, card_opts)
    if end is None:
        raise Problem(f"{label}: the run without the switch did not reach its moments ({msg})")
    text = (out / label / f"pc_game-{label}-probe.log").read_text(errors="replace")
    vblanks = {spec: int(v) for spec, _, v in MOMENT_RE.findall(text)}
    at = {m["name"]: vblanks.get(m["spec"]) for m in moments}
    if None in at.values():
        raise Problem(f"{label}: the probe's log does not name every moment's vblank")
    return end, at, max(at.values())


def part_chains(a, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    end, _, last = probe(a, program, out, label, moments, presses, card_opts)
    frames = end + vs.FRAME_MARGIN
    plan = plan_changes(rng, a.changes, 60, last - 20, a.scales, a.scales[0])
    report.append(f"probe   {label}: last moment at pass {end}, vblank {last}; changes of the change run: "
                  + " ".join(f"{v}:{s}" for v, s in plan))
    common = (moments, presses, card_opts, frames)
    off = Run(a, program, out, label, "off", [], *common)
    report.append(off.line())
    if not off.ok:
        return [f"{off.name}: the run did not end at its frame bound ({off.msg}; log {off.log})"], report
    if vs.switch_lines(off.text) or off.scales != [1]:
        problems.append(f"{off.name}: the run without the switch printed switch lines or ran at a scale")
    runs = [(f"vulkan-{s}", scale_args(s, by_rows=a.by_rows), [s]) for s in a.scales]
    runs.append(("change", scale_args(a.scales[0], plan, a.by_rows), list(dict.fromkeys([a.scales[0]] + [s for _, s in plan]))))
    pictures = {}
    for mode, args, scales in runs:
        run = Run(a, program, out, label, mode, args, *common)
        report.append(run.line())
        report += [f"        {ln}" for ln in SCALE_RE.findall(run.text)]
        if not run.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
            continue
        if mode == "change":    # every scale named in order: the order the plan gives, without repeats in a row
            got = [int(s) for _, _, s in PASS_RE.findall(run.text)]
            walked = [s for i, s in enumerate(got) if i == 0 or s != got[i - 1]]
            want = [a.scales[0]] + [s for _, s in plan]
            if walked != want:
                problems.append(f"{run.name}: the passes ran at the scales {walked}, the plan says {want}")
            problems += [f"{run.name}: {p}" for p in judge_vulkan(run, run.scales)]
        else:
            problems += [f"{run.name}: {p}" for p in judge_vulkan(run, scales)]
        if mode != "change" and scales[0] != 1 and not re.search(rf"^pc_game: scale {scales[0]}$", run.text, re.M):
            problems.append(f"{run.name}: no line `pc_game: scale {scales[0]}`")
        got, lines = judge_definition(off, run)
        problems += got
        report += lines
        for m in moments:
            pictures[(mode, m["name"])] = run.picture(m["name"])
    for m in moments:
        pictures[("off", m["name"])] = off.picture(m["name"])
    got, lines = judge_pictures(label, [m["name"] for m in moments], [mode for mode, _, _ in runs], pictures)
    problems += got
    report += lines
    return problems, report


def part_twins(a, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    end, _, last = probe(a, program, out, label, moments, presses, card_opts)
    frames = end + a.random_passes
    for seed in a.seeds:
        r = random.Random(f"{label}-{seed}")
        extra = random_presses(r, end + 1, a.random_passes)
        scale = r.choice(a.scales)
        # the random part's vblanks: at least one per pass after the last moment's
        plan = plan_changes(r, 1, last + 10, last + a.random_passes - 10, a.scales, scale)
        common = (moments, presses + extra, card_opts, frames)
        off = Run(a, program, out, label, f"twin-{seed}-off", [], *common)
        run = Run(a, program, out, label, f"twin-{seed}-vulkan", scale_args(scale, plan, a.by_rows), *common)
        report.append(f"twin    {label} seed {seed}: {len(extra)} random presses over passes {end + 1}..{end + a.random_passes}, "
                      f"scale {scale}, then {plan[0][1]} from vblank {plan[0][0]}")
        report += [off.line(), run.line()]
        for x in (off, run):
            if not x.ok:
                problems.append(f"{x.name}: the run did not end at its frame bound ({x.msg}; log {x.log})")
        if not (off.ok and run.ok):
            continue
        problems += [f"{run.name}: {p}" for p in judge_vulkan(run, [scale, plan[0][1]])]
        got, lines = judge_definition(off, run)
        problems += got
        report += lines
    return problems, report


def judge_pace(paced, free, vblanks, shots):
    """The problems of an unpaced run against its paced twin (the definition apart), VBLANKS long, with pictures at the vblanks SHOTS."""
    problems = []
    if paced.seconds < 0.95 * vblanks / 60:
        problems.append(f"{paced.name}: {vblanks} vblanks in {paced.seconds:.1f} s: it was not paced, so nothing was compared")
    for v in shots:
        one, two = paced.window(v), free.window(v)
        if one is None or two is None:
            problems.append(f"{free.name}: no picture of the window at vblank {v}")
        elif one != two:
            problems.append(f"{free.name}: the window at vblank {v} differs from the paced run's")
            break
    return problems


def part_pace(a, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    end, at, last = probe(a, program, out, label, moments, presses, card_opts)
    for seed in a.seeds:
        r = random.Random(f"pace-{label}-{seed}")
        extra = random_presses(r, end + 1, a.random_passes)
        shots = sorted(set(at.values()) | set(r.sample(range(60, last + a.random_passes), 12)))
        check_dumps(label, shots)
        common = (moments, presses + extra, card_opts, end + a.random_passes)
        paced, free = (Run(a, program, out, label, f"pace-{seed}-{name}", scale_args(WINDOW), *common, window=True, shown=shots, paced=name == "paced")
                       for name in ("paced", "free"))
        report += [f"pace    {label} seed {seed}: {len(extra)} random presses, pictures at the vblanks {shots}", paced.line(), free.line()]
        bad = [f"{x.name}: the run did not end at its frame bound ({x.msg}; log {x.log})" for x in (paced, free) if not x.ok]
        problems += bad
        if not bad:
            for x in (paced, free):
                problems += [f"{x.name}: {p}" for p in judge_vulkan(x, [WINDOW])]
            got, lines = judge_definition(paced, free)
            problems += got + judge_pace(paced, free, last + a.random_passes, shots)
            report += lines
    return problems, report


def part_shown(a, program, out, label, moments, presses, card_opts, rng):
    problems, report = [], []
    end, at, last = probe(a, program, out, label, moments, presses, card_opts)
    frames = end + vs.FRAME_MARGIN
    plan = plan_changes(rng, a.changes, 60, last - SETTLED - 4, (1, WINDOW), 1)
    # a change's later vblanks are written only while its scale is still in force and the run goes on
    until = [min(nxt - 1, last) for nxt in [v for v, _ in plan[1:]] + [last + 1]]
    offsets = [[k for k in OFFSETS if v + k <= end_v] for (v, _), end_v in zip(plan, until)]
    if any(SETTLED not in ks for ks in offsets):
        raise Problem(f"{label}: a change of the plan has no {SETTLED} vblanks to itself")
    dumps = sorted({v + k for (v, _), ks in zip(plan, offsets) for k in ks} | set(at.values()))
    check_dumps(label, dumps)
    report.append(f"probe   {label}: last moment at pass {end}, vblank {last}; changes: " + " ".join(f"{v}:{s}" for v, s in plan))
    common = (moments, presses, card_opts, frames)
    off = Run(a, program, out, label, "shown-off", [], *common)
    report.append(off.line())
    # every run has the window of WINDOW times the original size (--scale WINDOW); `--scale-at 1:1` then draws at scale 1 from the first vblank
    runs = {
        WINDOW: Run(a, program, out, label, f"shown-{WINDOW}", scale_args(WINDOW), *common, window=True, shown=dumps),
        1: Run(a, program, out, label, "shown-1", scale_args(WINDOW, [(1, 1)]), *common, window=True, shown=dumps),
        "change": Run(a, program, out, label, "shown-change", scale_args(WINDOW, [(1, 1)] + plan), *common, window=True, shown=dumps),
    }
    for run in runs.values():
        report.append(run.line())
        if not run.ok or not off.ok:
            problems.append(f"{run.name}: the run did not end at its frame bound ({run.msg}; log {run.log})")
            continue
        if "Vulkan cannot start" in run.text or "Vulkan stopped" in run.text or "original size" in run.text or "does not fit" in run.text:
            problems.append(f"{run.name}: the renderer or the window's presenter did not hold")
        got, lines = judge_definition(off, run)
        problems += got
        report += lines
        missing = [v for v in dumps if run.window(v) is None]
        if missing:
            problems.append(f"{run.name}: no picture of the window at the vblanks {missing[:8]}")
    if problems:
        return problems, report
    size = (320 * WINDOW, 240 * WINDOW)
    for run in runs.values():
        odd = [(w, h) for _, w, h, _ in SHOWN_RE.findall(run.text) if (int(w), int(h)) != size]
        if odd:
            problems.append(f"{run.name}: a window of {odd[0][0]}x{odd[0][1]}, not {size[0]}x{size[1]}")
    for i, (v, to) in enumerate(plan):
        old = 1 if to == WINDOW else WINDOW
        cells = []
        for k in offsets[i]:
            ref = runs[old if k < 0 else to].window(v + k)
            got = runs["change"].window(v + k)
            if ref[:2] != got[:2]:
                problems.append(f"{label}: the change at {v}: windows of two sizes at vblank {v + k}")
                continue
            n, _ = vs.differing_pixels(ref[2], got[2])
            cells.append(f"{k:+d}: {n}")
            if k < 0 and n != 0:
                problems.append(f"{label}: one vblank before the change at {v} the window differs from the scale {old} run's in {n} pixels")
            if k >= SETTLED and n != 0:
                kept, wrong = kept_or_wrong(got[2], ref[2], runs[old].window(v + k)[2], runs[to].window(v)[2], runs[old].window(v)[2])
                if to < old:    # nothing finer is kept on the way down: every differing pixel is wrong
                    kept, wrong = 0, kept + wrong
                cells[-1] += f" (kept {kept}, wrong {wrong})"
                if wrong:
                    problems.append(f"{label}: {k} vblanks after the change at {v} to scale {to} the window differs from the scale {to} "
                                    f"run's in {wrong} pixels that are not kept from before the change ({kept} are)")
                if a.pictures and k == SETTLED:    # what was kept, for the eye: the change run beside the run at the new scale
                    w, h = got[0], got[1]
                    rows = b"".join(got[2][y * w * 3:(y + 1) * w * 3] + ref[2][y * w * 3:(y + 1) * w * 3] for y in range(h))
                    dest = Path(a.pictures).expanduser().resolve()
                    dest.mkdir(parents=True, exist_ok=True)
                    write_png(dest / f"{label}-change-{v}-plus{k}-left-scale{to}-run-right.png", w * 2, h, rows)
        # the change itself is seen: the scale of the window's picture in the change run's own lines
        said = {int(m[0]): int(m[3]) for m in SHOWN_RE.findall(runs["change"].text)}
        if said.get(v - 1) != old or said.get(v) != to:
            problems.append(f"{label}: the change at {v}: the window was shown at scale {said.get(v - 1)} before and {said.get(v)} at it, not {old} and {to}")
        report.append(f"change  {label} vblank {v} scale {old} to {to}: pixels differing from the run at the "
                      f"{'old' if OFFSETS[0] < 0 else 'new'} scale at -1, from the run at the new scale after: " + ", ".join(cells))
    for m in moments:
        one, four = runs[1].window(at[m["name"]]), runs[WINDOW].window(at[m["name"]])
        n, worst = vs.differing_pixels(one[2], four[2])
        report.append(f"picture {m['name']} (vblank {at[m['name']]}): the window at scale {WINDOW} differs from the window at scale 1 in {n} of "
                      f"{one[0] * one[1]} pixels (largest channel difference {worst} of 255)")
        if a.pictures:
            w, h = one[0], one[1]
            rows = b"".join(one[2][y * w * 3:(y + 1) * w * 3] + four[2][y * w * 3:(y + 1) * w * 3] for y in range(h))
            dest = Path(a.pictures).expanduser().resolve()
            dest.mkdir(parents=True, exist_ok=True)
            write_png(dest / f"{m['name']}-scale1-left-scale{WINDOW}-right.png", w * 2, h, rows)
    return problems, report


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run the game's moments at each scale of the Vulkan renderer and compare with the original renderer.")
    ap.add_argument("--part", action="append", choices=(*PARTS, "pace"), default=[], help="default: chains, twins and shown")
    ap.add_argument("--by-rows", action="store_true", help="choose the renderer and the scale by the option rows (chains, twins)")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--out", default=DEFAULT_OUT, help="logs, RAM hash files, sound and pictures (under build/)")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE))
    ap.add_argument("--only", action="append", default=[], metavar="NAME",
                    help=f"moments (default: {' '.join(vs.DEFAULT_MOMENTS)}; with --moments: all of that file)")
    ap.add_argument("--press-file", metavar="FILE", help="a committed press script: the input of the run from power-on (the moments "
                    "without a card), instead of the moments file's `press:` list")
    ap.add_argument("--scales", type=int, nargs="+", default=[1, 2, 4], choices=range(1, 9), metavar="N")
    ap.add_argument("--seeds", type=int, nargs="+", default=[11, 12], help="the twins part's seeds")
    ap.add_argument("--random-passes", type=int, default=1200, help="the twins part: passes of random input after the last moment")
    ap.add_argument("--changes", type=int, default=7, help="changes of scale per group in the change runs (default 7: 20 or more over three groups)")
    ap.add_argument("--seed", type=int, default=20, help="the seed of the change runs' vblanks")
    ap.add_argument("--timeout", type=float, default=7200.0, help="wall-clock seconds per run")
    ap.add_argument("--pictures", metavar="DIR", help="the shown part's pictures side by side, as PNG (outside the checkout; game output)")
    ap.set_defaults(game_arg=[])        # vk_shadow.probe reads it; no option of this tool
    a = ap.parse_args(argv)
    if a.by_rows and (not a.part or set(a.part) - {"chains", "twins"} or {5, 7} & set(a.scales)):
        print("pc-vk-scaleplay: error: --by-rows is for --part chains and twins, at the scales the row has", file=sys.stderr)
        return 2
    parts = a.part or list(PARTS)
    program = ROOT / a.program
    if not program.is_file():
        print(f"pc-vk-scaleplay: error: {a.program} not found: run `make pc-vk-game`", file=sys.stderr)
        return 2
    if len(a.scales) < 2 or a.changes < 1 or a.random_passes < 100:
        print("pc-vk-scaleplay: error: --scales takes two or more, --changes one or more, --random-passes 100 or more", file=sys.stderr)
        return 2
    try:
        listed = rf.load_moments(a.moments)
        own_file = Path(a.moments).resolve() != Path(rf.MOMENTS_FILE).resolve()
        moments = rf.select_moments(listed, a.only or ([m["name"] for m in listed] if own_file else list(vs.DEFAULT_MOMENTS)))
        cards = rf.load_cards(a.moments, listed)
        presses = power_on_presses(a.moments, a.press_file)
        out = rf.under_build(ROOT / a.out, "--out")
        out.mkdir(parents=True, exist_ok=True)
        if a.pictures:
            dest = Path(a.pictures).expanduser().resolve()
            if dest == ROOT or ROOT in dest.parents:
                raise rf.SetupError(f"--pictures {dest} is inside the checkout: game output never goes there")
        plan = []
        for card, ms in rf.card_groups(moments):
            if card is None:
                plan.append(("power-on", ms, presses, game_run.card_args([], "pc_scaleplay")))
                continue
            path, sha, made = frame_card.ensure(card, cards[card], program, a.cue)
            print(f"card    {card}: {'made' if made else 'cached'} {sha[:16]}")
            plan.append((card, ms, cards[card]["press"], ["--card1", str(path), "--card1-scratch"]))
    except (rf.SetupError, game_run.SetupError, frame_card.SetupError) as e:
        print(f"pc-vk-scaleplay: error: {e}", file=sys.stderr)
        return 2
    except frame_card.CardError as e:
        print(f"pc-vk-scaleplay: FAIL ({e})")
        return 1
    if {"shown", "pace"} & set(parts):    # the window on no display: SDL's offscreen video driver, no sound device
        os.environ.update(SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
        for name in ("DISPLAY", "WAYLAND_DISPLAY"):
            os.environ.pop(name, None)
    problems, changes = [], 0
    for part in parts:
        for label, ms, pr, card_opts in plan:
            rng = random.Random(f"{part}-{label}-{a.seed}")
            try:
                got, report = {"chains": part_chains, "twins": part_twins, "shown": part_shown, "pace": part_pace}[part](a, program, out / part, label, ms, pr, card_opts, rng)
            except Problem as e:
                got, report = [str(e)], []
            print("\n".join(report), flush=True)
            problems += got
            changes += a.changes if part in ("chains", "shown") else len(a.seeds)
    for p in problems:
        print(f"FAIL    {p}")
    ran = "; ".join(f"{part} at scales {' '.join(map(str, {'shown': (1, WINDOW), 'pace': (WINDOW,)}.get(part, a.scales)))}" for part in parts)
    summary = (f"{ran}, {len(moments)} moments in {len(plan)} groups, "
               f"{changes} changes of scale while running")
    if problems:
        print(f"pc-vk-scaleplay: FAIL {summary}: {len(problems)} problems")
        return 1
    print(f"pc-vk-scaleplay: PASS {summary}: the game's RAM on every pass, the RAM hash chains and the sound equal to the original renderer's")
    return 0


if __name__ == "__main__":
    sys.exit(main())
