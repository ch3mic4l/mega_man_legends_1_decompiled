#!/usr/bin/env python3
"""The game on the Vulkan renderer and in shadow mode, over moments of config/pc_frame_moments.yaml (`make pc-vk-shadow`;
docs/design-2.0/renderer-plan.md, "The sink switch"; task m7-vksink20a).

    .venv/bin/python tools/pc/vk_shadow.py [--program build/pc/pc_game] [--cue CUE] [--out build/pc/vkshadow] [--every N]
                                           [--timeout SECONDS] [--only NAME ...] [--pictures DIR] [--base-program FILE]
                                           [--frame-list N [--list-over K]]

Needs a pc_game built with the Vulkan renderer (`make pc-vk-game`), the disc image and a Vulkan driver (the pinned CPU one will
do: `make pc-vk-shadow VK_SWDRIVER=1`). For every group of moments (the ones without a card in one run from power-on, each card's
in a run of its own after Continue, as `make pc-frame` runs them) pc_game first runs once without the switch up to the last moment
(`--exit-after-dumps`), which gives the pass of the frame loop the group ends at, and then three times with the same scripted input and
that frame bound (`--frames`: pc_game does not take `--exit-after-dumps` together with `--ramhash`):

    off      no switch: the original renderer, as every other run of the game
    vulkan   --renderer vulkan
    shadow   --renderer shadow:N (both renderers, compared every N-th frame, default 15)

each with `--dump-at` for the group's moments and `--ramhash` (a hash of the game's RAM at every completed CD request). Checked:

  * the RAM hash chain of `vulkan` and of `shadow` equals `off`'s, checkpoint by checkpoint (the option changes no game state);
  * every moment's picture was written in all three runs, and `shadow`'s equals `off`'s byte for byte (shadow mode shows the
    original renderer);
  * `vulkan` did not fall back, and `shadow` ended `inside the tolerance` (gpu_select.h: the plan's tolerance without the
    texel-distance test, which the capture harness pc_gpuvkcmp runs).

`--base-program FILE` (m7-vksink20afix1): a pc_game built from an earlier revision, one without the switch. It runs a fourth
time per group, `base`, with `off`'s arguments, and its RAM hash chain and its pictures must equal `off`'s: the switch, left off,
changes nothing of the game against the revision before it.

`--frame-list N` (m7-framelist20a): two more runs per group, `vulkan-list` and `shadow-list`: the modes above with
`--frame-list check:N` (the frame lists of src/pc/gpu/vk/framelist.h are kept, and every N-th list is drawn again at its flip
and compared with the direct run, all of VRAM). Checked: their RAM hash chains equal `off`'s; `vulkan-list`'s pictures equal
`vulkan`'s and `shadow-list`'s equal `off`'s, byte for byte (keeping the lists changes neither the game nor the picture); the
run's line `gpu_select: frame list: drawn again every N: checked=C differing=D not replayable=R unsure=U` is there with C at
least 1, D = 0, U = 0 and R at most `--list-over K` (default 0: lists over the ceiling that were due for a check; they cannot
be drawn again, so they count as not checked). A run without that line fails.

Printed per moment: the pixels of the `vulkan` picture that differ from `off`'s (a figure, not judged here: it includes the gaps
the plan still lists, dithering, the texture window and lines). Printed per run: the switch's own lines (`gpu_select: ...`), which
hold the gaps by class with their counts and shadow mode's table. The pictures are game output: under build/ only, never
committed; `--pictures DIR` copies them (off/, vulkan/) to a folder outside the checkout.

Default moments: intro-start (the story scene the game opens with; the game has no film), title-logo, menu-new-game, door-pre (the
first stage), boss-dark-left (a boss room, card ruin-boss) and tree-green (the town, card town).

Last line `pc-vk-shadow: PASS|FAIL ...`. Exit status: 0 pass, 1 a check failed or a run failed, 2 setup error."""
import argparse
import json
import re
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import frame_card  # noqa: E402
import game_run  # noqa: E402
import pressscript  # noqa: E402
import redux_frame as rf  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_OUT = "build/pc/vkshadow"
DEFAULT_MOMENTS = ("intro-start", "title-logo", "menu-new-game", "door-pre", "boss-dark-left", "tree-green")
MODES = ("off", "vulkan", "shadow")
LIST_MODES = ("vulkan-list", "shadow-list")     # --frame-list: MODES[1:] with the frame lists kept and checked
LIST_RE = re.compile(r"gpu_select: frame list: drawn again every (\d+): checked=(\d+) differing=(\d+) not replayable=(\d+) unsure=(\d+)")
DUMPED_PASS_RE = re.compile(r"^pc_game: dumped moment .*: pass=(\d+) cd=", re.M)
FRAME_MARGIN = 2    # passes of the frame loop run past the last moment's
MAX_CHECKPOINTS = 1000  # --checkpoints: under pc_game's limit (1024), so the frame bound ends the run, not the hash file's stop rule
SWITCH_RE = re.compile(r"^(?:gpu_select: |pc_game: (?:Vulkan|renderer=)).*$", re.M)


def mode_args(mode, every, list_every=0):
    """pc_game's arguments for one of MODES or LIST_MODES."""
    if mode == "off":
        return []
    base = mode.removesuffix("-list")
    return ["--renderer", "vulkan" if base == "vulkan" else f"shadow:{every}"] + (["--frame-list", f"check:{list_every}"] if base != mode else [])


def judge_list(lines, list_every, over):
    """The problems the frame-list check's own line shows: no line, nothing checked, a difference, a check without a verdict, more
    lists over the ceiling than `over`."""
    found = LIST_RE.findall("\n".join(lines))
    if len(found) != 1:
        return [f"the frame-list check printed {len(found)} result lines, not one"]
    every, checked, differing, unreplayable, unsure = (int(v) for v in found[0])
    problems = []
    if every != list_every:
        problems.append(f"the frame-list check ran every {every}, not every {list_every}")
    if checked < 1:
        problems.append("the frame-list check drew no list again")
    if differing:
        problems.append(f"{differing} of {checked} frame lists drawn again differ from the direct run")
    if unsure:
        problems.append(f"{unsure} frame-list checks ended without a verdict")
    if unreplayable > over:
        problems.append(f"{unreplayable} frame lists due for a check were over the ceiling (allowed: {over})")
    return problems


def chain(path):
    """The checkpoints of a --ramhash file as comparable rows: (n, kind, frame, window, stage, pages)."""
    doc = json.loads(Path(path).read_text())
    return [(c["n"], c["kind"], c["frame"], c["window"], c["stage"], tuple(c["pages"])) for c in doc["checkpoints"]]


def compare_chains(ref, other):
    """None when the two chains are equal, else one line saying where they part."""
    for i, (a, b) in enumerate(zip(ref, other)):
        if a != b:
            pages = sum(x != y for x, y in zip(a[5], b[5])) if len(a[5]) == len(b[5]) else "?"
            return f"checkpoint {a[0]} differs ({pages} pages; frame {a[2]} against {b[2]})"
    if len(ref) != len(other):
        return f"{len(ref)} checkpoints against {len(other)}"
    return None


def differing_pixels(a, b):
    """(pixels that differ, largest channel difference) of two RGB byte strings of one size."""
    count = worst = 0
    if a == b:
        return 0, 0
    for i in range(0, len(a), 3):
        if a[i:i + 3] != b[i:i + 3]:
            count += 1
            worst = max(worst, abs(a[i] - b[i]), abs(a[i + 1] - b[i + 1]), abs(a[i + 2] - b[i + 2]))
    return count, worst


def switch_lines(text):
    return SWITCH_RE.findall(text)


def judge_switch(mode, lines):
    """The problems the switch's own lines show for a run in `mode`."""
    problems = []
    joined = "\n".join(lines)
    if mode == "off":
        if lines:
            problems.append("the run without the switch printed switch lines")
        return problems
    if "Vulkan cannot start" in joined:
        problems.append("Vulkan did not start")
    if "Vulkan stopped" in joined or not re.search(r"fallbacks=0\b", joined):
        problems.append("the Vulkan GPU failed during the run (or no report was printed)")
    if mode not in MODES:
        raise ValueError(f"judge_switch: unknown mode {mode}")
    if mode == "vulkan" and "gpu_select: renderer=vulkan" not in joined:
        problems.append("the run did not end on the Vulkan renderer")
    if mode == "shadow":
        if "gpu_select: shadow: inside the tolerance" not in joined:
            m = re.search(r"gpu_select: shadow: outside the tolerance: .*", joined)
            problems.append(m.group(0).removeprefix("gpu_select: ") if m else "shadow mode printed no verdict")
        if not re.search(r"frames compared=[1-9]", joined):
            problems.append("shadow mode compared no frame")
    return problems


def last_pass(text):
    """The largest pass of the frame loop a `dumped moment` line of a log names, or None without such a line."""
    passes = [int(p) for p in DUMPED_PASS_RE.findall(text)]
    return max(passes) if passes else None


def probe(a, program, out, label, moments, presses, card_opts):
    """The run without the switch up to the group's last moment; returns (pass of the last moment or None, one-line result)."""
    folder = out / "probe"
    folder.mkdir(parents=True, exist_ok=True)
    log = rf.checked_destination(out / f"pc_game-{label}-probe.log", "the program log")
    extra = []
    for m in moments:
        extra += ["--dump-at", m["spec"], str(rf.checked_destination(folder / f"{m['name']}.png", "a picture"))]
    extra += ["--exit-after-dumps", *game_run.disc_args(a.cue, []), *card_opts]
    with tempfile.TemporaryDirectory(prefix="vkshadow-input-", dir=out) as work:
        script = Path(work) / "run.press"
        script.write_text(pressscript.format_script(presses, min_hold=1))
        ok, msg = game_run.run(program, a.timeout, log, extra + ["--press-file", str(script)])
    msg = msg.removeprefix("pc-game: ")
    if not (ok and "dumps done" in msg):
        return None, f"{msg}; log {log}"
    return last_pass(log.read_text(errors="replace")), msg


def run_group(a, program, out, card, moments, presses, card_opts):
    """The probe and the three runs of one group; returns (problems, report lines)."""
    label = card or "power-on"
    problems, report = [], []
    chains, pictures = {}, {}
    end, msg = probe(a, program, out, label, moments, presses, card_opts)
    if end is None:
        return [f"{label}: the run without the switch did not reach its moments ({msg})"], report
    frames = end + FRAME_MARGIN
    report.append(f"probe   {label}: last moment at pass {end}; the three runs end at pass {frames}")
    list_modes = LIST_MODES if a.frame_list else ()
    for mode in MODES + list_modes + (("base",) if a.base_program else ()):
        folder = out / mode
        folder.mkdir(parents=True, exist_ok=True)
        log = rf.checked_destination(out / f"pc_game-{label}-{mode}.log", "the program log")
        ramhash = rf.checked_destination(out / f"ramhash-{label}-{mode}.json", "the RAM hash file")
        ramhash.unlink(missing_ok=True)
        extra = []
        for m in moments:
            png = rf.checked_destination(folder / f"{m['name']}.png", "a picture")
            png.unlink(missing_ok=True)
            extra += ["--dump-at", m["spec"], str(png)]
        extra += ["--frames", str(frames), "--ramhash", str(ramhash), "--checkpoints", str(MAX_CHECKPOINTS),
                  *game_run.disc_args(a.cue, []), *card_opts, *mode_args("off" if mode == "base" else mode, a.every, a.frame_list)]
        with tempfile.TemporaryDirectory(prefix="vkshadow-input-", dir=out) as work:
            script = Path(work) / "run.press"
            script.write_text(pressscript.format_script(presses, min_hold=1))
            ok, msg = game_run.run(Path(a.base_program).resolve() if mode == "base" else program, a.timeout, log,
                                   extra + ["--press-file", str(script)])
        text = log.read_text(errors="replace")
        lines = switch_lines(text)
        report.append(f"run     {label} {mode}: {msg.removeprefix('pc-game: ')}")
        report += [f"        {ln}" for ln in lines]
        if not (ok and f"frames {frames} reached" in msg):
            problems.append(f"{label} {mode}: the run did not end at its frame bound ({msg.removeprefix('pc-game: ')}; log {log})")
            continue
        problems += [f"{label} {mode}: {p}" for p in judge_switch("off" if mode == "base" else mode.removesuffix("-list"), lines)]
        if mode in LIST_MODES:
            problems += [f"{label} {mode}: {p}" for p in judge_list(lines, a.frame_list, a.list_over)]
        try:
            chains[mode] = chain(ramhash)
        except (OSError, ValueError, KeyError) as e:
            problems.append(f"{label} {mode}: no RAM hash chain ({e})")
        for m in moments:
            png = folder / f"{m['name']}.png"
            if png.is_file():
                pictures[(mode, m["name"])] = rf.read_png(png.read_bytes())
            else:
                problems.append(f"{label} {mode}: no picture of {m['name']}")
    for mode in MODES[1:] + list_modes + ("base",):
        if "off" in chains and mode in chains:
            why = compare_chains(chains["off"], chains[mode])
            report.append(f"chain   {label} {mode}: {len(chains[mode])} checkpoints, " + ("equal to off's" if why is None else f"DIFFERENT: {why}"))
            if why is not None:
                problems.append(f"{label} {mode}: the RAM hash chain differs from off's: {why}")
    for m in moments:
        off, vk, sh = (pictures.get((mode, m["name"])) for mode in MODES)
        if off and a.base_program and pictures.get(("base", m["name"])) != off:
            problems.append(f"{label}: the base program's picture of {m['name']} is not the off run's")
        if off and sh and off != sh:
            problems.append(f"{label}: the shadow run's picture of {m['name']} is not the original renderer's")
        for mode, twin in (("vulkan-list", vk), ("shadow-list", off)) if list_modes else ():
            mine = pictures.get((mode, m["name"]))
            if mine and twin:       # a missing picture is a problem already
                same = mine == twin
                report.append(f"picture {m['name']}: {mode} " + ("equal to" if same else "DIFFERENT from") + " the run without the frame lists")
                if not same:
                    problems.append(f"{label}: the {mode} run's picture of {m['name']} is not the one without the frame lists")
        if off and vk:
            if off[:2] != vk[:2]:
                problems.append(f"{label}: the Vulkan picture of {m['name']} has another size")
                continue
            n, worst = differing_pixels(off[2], vk[2])
            report.append(f"picture {m['name']}: {off[0]}x{off[1]}, vulkan differs from off in {n} pixels"
                          + (f" (largest channel difference {worst} of 255)" if n else ""))
    return problems, report


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run the game's moments on the Vulkan renderer and in shadow mode and compare with the original.")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--out", default=DEFAULT_OUT, help="logs, RAM hash files and pictures (under build/)")
    ap.add_argument("--moments", default=str(rf.MOMENTS_FILE))
    ap.add_argument("--only", action="append", default=[], metavar="NAME", help=f"moments (default: {' '.join(DEFAULT_MOMENTS)})")
    ap.add_argument("--every", type=int, default=15, help="shadow mode compares every N-th frame (default 15)")
    ap.add_argument("--timeout", type=float, default=3600.0, help="wall-clock seconds per run (default 3600: a CPU Vulkan driver is slow)")
    ap.add_argument("--pictures", metavar="DIR", help="copy off/ and vulkan/ pictures there (outside the checkout; game output)")
    ap.add_argument("--base-program", metavar="FILE", help="a pc_game of an earlier revision: a fourth run per group with off's arguments, equal to off's")
    ap.add_argument("--frame-list", type=int, default=0, metavar="N",
                    help="two more runs per group with the frame lists kept and every N-th drawn again and compared (--frame-list check:N)")
    ap.add_argument("--list-over", type=int, default=0, metavar="K", help="frame lists over the ceiling a run may meet at a check (default 0)")
    a = ap.parse_args(argv)
    program = ROOT / a.program
    if not program.is_file():
        print(f"pc-vk-shadow: error: {a.program} not found: run `make pc-vk-game`", file=sys.stderr)
        return 2
    if a.base_program and not Path(a.base_program).is_file():
        print(f"pc-vk-shadow: error: --base-program {a.base_program} not found", file=sys.stderr)
        return 2
    if a.every < 1:
        print("pc-vk-shadow: error: --every takes a count from 1", file=sys.stderr)
        return 2
    if a.frame_list < 0 or a.list_over < 0:
        print("pc-vk-shadow: error: --frame-list and --list-over take counts from 0", file=sys.stderr)
        return 2
    try:
        listed = rf.load_moments(a.moments)
        moments = rf.select_moments(listed, a.only or list(DEFAULT_MOMENTS))
        cards = rf.load_cards(a.moments, listed)
        presses = rf.load_presses(a.moments)
        out = rf.under_build(ROOT / a.out, "--out")
        out.mkdir(parents=True, exist_ok=True)
        if a.pictures:
            dest = Path(a.pictures).expanduser().resolve()
            if dest == ROOT or ROOT in dest.parents:
                raise rf.SetupError(f"--pictures {dest} is inside the checkout: game output never goes there")
        plan = []
        for card, ms in rf.card_groups(moments):
            if card is None:
                plan.append((card, ms, presses, game_run.card_args([], "pc_vkshadow")))
                continue
            path, sha, made = frame_card.ensure(card, cards[card], program, a.cue)
            print(f"card    {card}: {'made' if made else 'cached'} {sha[:16]}")
            plan.append((card, ms, cards[card]["press"], ["--card1", str(path), "--card1-scratch"]))
    except (rf.SetupError, game_run.SetupError, frame_card.SetupError) as e:
        print(f"pc-vk-shadow: error: {e}", file=sys.stderr)
        return 2
    except frame_card.CardError as e:
        print(f"pc-vk-shadow: FAIL ({e})")
        return 1
    problems = []
    for card, ms, pr, card_opts in plan:
        got, report = run_group(a, program, out, card, ms, pr, card_opts)
        print("\n".join(report), flush=True)
        problems += got
    if a.pictures:
        for mode in ("off", "vulkan"):
            (dest / mode).mkdir(parents=True, exist_ok=True)
            for m in moments:
                src = out / mode / f"{m['name']}.png"
                if src.is_file():
                    shutil.copyfile(src, dest / mode / src.name)
        print(f"pictures copied to {dest}")
    for p in problems:
        print(f"FAIL    {p}")
    summary = f"{len(moments)} moments in {len(plan)} groups, a probe and {3 + (1 if a.base_program else 0) + (2 if a.frame_list else 0)} runs each, shadow every {a.every}"
    if problems:
        print(f"pc-vk-shadow: FAIL {summary}: {len(problems)} problems")
        return 1
    print(f"pc-vk-shadow: PASS {summary}: RAM hash chains equal, shadow inside the tolerance"
          + (", the base program's chains and pictures equal to off's" if a.base_program else "")
          + (f", every {a.frame_list}th frame list drawn again equal to the direct run, chains and pictures equal with the lists kept"
             if a.frame_list else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
