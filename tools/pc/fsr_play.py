"""FSR 1 game twins and comparison pictures. Run with the Vulkan game and tests built.
The optional sheets use the actual presenter on 1:1 captures of each rendered resolution.
"""
import argparse
import os
from pathlib import Path
import random
import re
import sys

import gpu_run
import scale_play as sp
import vk_window

SCENES = ("shop-street", "shop-indoors", "shop-choice")
# The shop card's L1/R1 turns do not turn the player in scheme 2.0.
# Off and FSR 1 windows in 261231-021549-1a228c: three outdoor views
# and the same two START pages. The later indoor shot is a black frame.
OUTDOORS = {"shop-street": "wall-corner", "shop-choice": "near-railing", "shop-list": "facing-trees"}
# RCAS filters the world underneath opaque screen draws (rcas.frag).
# These exact captures cover the world. Other menu and title shots do not.
SCREEN_ONLY = {"death-game-over", "start-items", "start-parts", "title-logo"}
SIZES = ((960, 720), (1920, 1440), (2880, 2160))


def require(ok, message):
    if not ok:
        raise sp.Problem(message)


def sheet(dest, name, w, h, panels):
    require(len(panels) == 4 and all(len(p) == w*h*3 for p in panels), "missing panel or wrong size")
    require(panels[0] != panels[1] and panels[0] != panels[2], "identical scales or missing FSR 1")
    require((panels[1] == panels[3]) == (w <= 1280), "wrong 4x bypass")
    # Full panels and a 4x nearest crop of the central quarter of each scene.
    for detail in (False, True):
        rows = []
        for y in range(h):
            start = ((3*h//8 + y//4)*w + 3*w//8 if detail else y*w)*3
            for p in panels:
                row = p[start:start+(w//4 if detail else w)*3]
                if detail:
                    row = b"".join(row[i:i+3]*4 for i in range(0, len(row), 3))
                rows.append(row)
        image = b"".join(rows)
        require(len(image) == 12*w*h, "incomplete sheet")
        path = dest / f"{name}-{w}x{h}-{'detail' if detail else 'full'}.png"
        sp.write_png(path, w*4, h, image)
        print(f"wrote {path.name} {4*w}x{h}", flush=True)


def pictures(out, dest, sources, scenes):
    sys.path.insert(0, str(sp.ROOT / "tests"))
    from test_pc_vkpresent import build_program, fsr_frames
    program = build_program(out / 'vkpresent')

    require(sp.ROOT not in (dest, *dest.parents), "pictures belong outside the checkout")
    dest.mkdir(parents=True, exist_ok=False)
    for name in scenes:
        for w, h in SIZES:
            frames = [(320*n, 240*n, w, h, on, 0, sources[n, name]) for on in (0, 1) for n in (1, 4)]
            sheet(dest, name, w, h, fsr_frames(program, out, frames))


def replay(a, label, moments, presses, card_opts):
    game = sp.ROOT / "build/pc/pc_game"
    out = sp.ROOT / "build/pc/fsr-play"
    end, at, _ = sp.probe(a, game, out, label, moments, presses, card_opts)
    names = [m["name"] for m in moments]
    require(len(at) == len(names) == len(set(at.values())) and names, "duplicate or missing moment")
    print(f"{label}: {at}", flush=True)
    presses = presses + sp.random_presses(random.Random(label+"-7321"), end+1, 180)
    ref, sources, off = None, {}, {}
    plans = [(2, 1, "off"), (2, 1, "fsr1")]
    if a.sheets:
        scenes = SCENES if a.scheme == "1.0" else tuple(OUTDOORS.values())
        require(set(scenes) <= set(names), "need all three world moments")
        plans.extend([(1, 1, "off"), (4, 4, "off")])
    for window, scale, option in plans:
        args = sp.scale_args(window, [] if window == scale else [(1, scale)])
        args += ["--option", f"graphics.upscaler={option}", "--option", f"controls.scheme={a.scheme}"]
        run = sp.Run(a, game, out, label, f"{window}-{scale}-{option}", args, moments, presses,
                     card_opts, end+180, window=True, shown=at.values())
        print(run.line(), flush=True)
        require(run.ok, run.text[-1600:])
        require(not any(s in run.text for s in ("Vulkan stopped", "cannot start", "FSR 1 unavailable", "has no effect",
                                                "Validation Error", "VUID-", "SYNC-HAZARD", "does not fit")),
                f"{run.name}: fallback or validation error")
        # the window's driver is the one the launcher asked for: `offscreen` (main, below), or in a card job the hidden screen's, where
        # game_run sends every window through gpu_run.child_env (`gpu_run.py -- fsr_play.py shop`, docs/commands/pc.md)
        issue = vk_window.problem(run.text, gpu_run.window_driver())
        require(not issue, f"{run.name}: {issue}")
        found = sorted(tuple(map(int, r)) for r in sp.SHOWN_RE.findall(run.text))
        expected = sorted((v, 320*window, 240*window, scale) for v in at.values())
        require(found == expected and run.text.count("pc_game: dumped the window") == len(expected),
                f"{run.name} dumps {found} wanted {expected}")
        require(run.chain and len(run.chain) > 1, f"{run.name} missing CD checkpoints")
        for i, row in enumerate(run.chain):
            require(row[:2] == (i, "cd_finish" if i else "main") and len(row[5]) == 512
                    and all(re.fullmatch("[0-9a-f]{8}", h) for h in row[5]), f"{run.name} bad checkpoint {i}")
        if ref is None:
            ref = run
        problems, report = sp.judge_definition(ref, run)
        print(*report, sep="\n", flush=True)
        # hooks.c calls the observer at the next loop top before enforcing --frames.
        require(not problems, str(problems))
        require([p for p, _ in run.passes] == list(range(1, end+182)),
                f"{run.name} expected consecutive passes 1..{end+181}, got {len(run.passes)}")
        for name, blank in at.items():
            image = run.window(blank)
            require(image and image[:2] == (320*window, 240*window), f"{name} missing or wrong dimensions")
            if a.pictures:
                sp.write_png(a.pictures / f"{name}-{window}-{scale}-{option}-{blank}.png", *image)
            if window != 2:
                sources[scale, name] = image[2]
            elif option == "off":
                off[name] = image[2]
            else:
                changes = sum(x != y for x, y in zip(off[name], image[2], strict=True))
                print(f"{name} {changes} changed channels", flush=True)
                if name in SCREEN_ONLY:
                    require(not changes, f"{name} FSR changed screen graphics")
                else:
                    require(changes, f"{name} no visible FSR")
    if a.sheets:
        pictures(out, a.sheets.resolve(), sources, scenes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("group", choices=("shop", "death", "story"))
    parser.add_argument("--scheme", choices=("1.0", "2.0"), default="1.0")
    parser.add_argument("--sheets", type=Path)
    parser.add_argument("--pictures", type=Path)
    parser.add_argument("--cue", default=sp.game_run.DEFAULT_CUE)
    parser.add_argument("--timeout", type=float, default=7200)
    a = parser.parse_args()
    a.game_arg = ["--option", f"controls.scheme={a.scheme}"]
    if a.sheets and a.group != "shop":
        parser.error("--sheets requires shop")
    if a.pictures:
        a.pictures = a.pictures.resolve()
        if sp.ROOT in (a.pictures, *a.pictures.parents) or a.pictures.exists():
            parser.error("--pictures needs a new folder outside the checkout")
        a.pictures.mkdir(parents=True)
    os.environ.update(MML_VK_TEST="1", SDL_VIDEO_DRIVER="offscreen", SDL_AUDIO_DRIVER="dummy")
    for key in ("DISPLAY", "WAYLAND_DISPLAY"):
        os.environ.pop(key, None)
    story = a.group == "story"
    path = str(sp.rf.MOMENTS_FILE) if story else "config/pc_scale_play_moments.yaml"
    listed = sp.rf.load_moments(path)
    cards = sp.rf.load_cards(path, listed)
    wanted = ("intro-airship", "title-logo", "menu-new-game", "door-pre", "boss-dark-left", "tree-green") if story else (
        (*SCENES, "shop-list", "start-items", "start-parts") if a.group == "shop"
        else ("death-fight", "death-game-over", "death-attract", "death-title"))
    outdoors = a.group == "shop" and a.scheme == "2.0"
    if outdoors:
        wanted = (*OUTDOORS, "start-items", "start-parts")
    moments = sp.rf.select_moments(listed, wanted)
    require(sorted(m["name"] for m in moments) == sorted(wanted), "moment selection")
    if outdoors:
        moments = [dict(m, name=OUTDOORS.get(m["name"], m["name"])) for m in moments]
        wanted = (*OUTDOORS.values(), "start-items", "start-parts")
    if story and a.scheme == "2.0":
        # The first R1 turn at cd:11+582 only works in 1.0. The old
        # tree shot is black under 2.0 (261231-033559-756133).
        moments = [dict(m, name="town-approach", spec="cd:11+570", what="town before the first R1 turn")
                   if m["name"] == "tree-green" else m for m in moments]
        wanted = (*wanted[:-1], "town-approach")
    groups = sp.rf.card_groups(moments)
    require(sorted(m["name"] for _, group in groups for m in group) == sorted(wanted), "card groups")
    for card, group in groups:
        if card is None:
            presses = sp.power_on_presses(path, None if story else "config/pc_play_death.press")
            opts = sp.game_run.card_args([], "pc_scaleplay")
        else:
            file, _, _ = sp.frame_card.ensure(card, cards[card], sp.ROOT / "build/pc/pc_game", a.cue)
            presses = cards[card]["press"]
            opts = ["--card1", str(file), "--card1-scratch"]
        replay(a, card or a.group, group, presses, opts)
    print(f"fsr-play PASS {a.group} scheme {a.scheme} {len(wanted)} moments")


if __name__ == "__main__":
    main()
