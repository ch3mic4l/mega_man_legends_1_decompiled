"""P4 on lavapipe. Run via depth_play.sh in a disposable game-data job."""
from collections import Counter
import math
import os
from pathlib import Path
import random
import re
import struct
import sys
from types import SimpleNamespace

import frame_card
import game_run
import redux_frame as rf
import scale_play as sp

PC = Path("build/pc").resolve()
NORMAL = PC / "normal"
OUT = PC / "p4"
A = SimpleNamespace(cue=game_run.DEFAULT_CUE, timeout=1800)


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read(mode, k, n):
    raw = (PC / f"{mode}{k}.bin").read_bytes()
    size = 320*240*n*n
    require(len(raw) == size*6, "short capture")
    return raw[:2*size], struct.unpack_from(f"<{size}f", raw, 2*size)


def sheet(label):
    rows = bytearray()
    for k in (12, 36):
        colour, depth = read("r", k, 1)
        marked, mask = read("m", k, 1)
        require(colour == marked, "marker changed colour")
        missing = Counter()
        known = 0
        left, right = bytearray(), bytearray()
        for (word,), d, tag in zip(struct.iter_unpack("<H", colour), depth, mask, strict=True):
            require(0 <= d <= 1, "invalid depth")
            left.extend(((word >> shift) & 31)*255//31 for shift in (0, 5, 10))
            value = min(255, round(math.sqrt(d)*4000))
            right.extend((value,)*3)
            if tag:
                code = round(1/tag)
                require(32 <= code < 64 and abs(code*tag-1)<1e-5, "invalid opcode")
                if d:
                    known += 1
                else:
                    missing[hex(code)] += 1
            else:
                pass  # A sprite-shaped quad can itself have a record.
        total = known + sum(missing.values())
        require(known > 0, "empty depth")
        print(label, k, known, total, f"{known/total:.2%} known", missing)
        for y in range(240):
            rows += left[y*960:y*960+960] + right[y*960:y*960+960]
    dest = Path("/mjs/jobs") / os.environ["MJS_JOB_ID"] / f"{label}.png"
    sp.write_png(dest, 640, 480, rows)
    print(dest)


def play(label, ms, presses, opts, matrix):
    os.environ.pop("P4_MODE", None)
    end, _, _ = sp.probe(A, NORMAL, OUT, label, ms, presses, opts)
    frames = end + 144
    presses = presses + [{"spec": f"pass:{end+1}", "button": "R1", "hold": 42}]
    presses += sp.random_presses(random.Random(421), end+44, 100)
    for n, steady in ([(s, b) for s in (1, 2, 4) for b in (False, True)] if matrix else [(1, False)]):
        args = sp.scale_args(n) + ["--option", "graphics.steady_models=" + ("on" if steady else "off")]
        for mode in ("wrm" if n == 1 and not steady else "wr"):
            os.environ.update(P4_MODE=mode, P4_START=str(end), MML_VK_DEPTH=str(int(mode != "w")))
            for k in (12, 36):
                (PC / f"{mode}{k}.bin").unlink(missing_ok=True)
            run = sp.Run(A, PC/"pc_game" if mode == "m" else NORMAL, OUT, label, f"{mode}{n}-{steady}",
                         args, ms, presses, opts, frames)
            print(run.line())
            require(run.ok, run.text[-1400:])
            require(not sp.judge_vulkan(run, [n]), sp.judge_vulkan(run, [n]))
            seen = re.findall(r"^P4 (\d+) (\d+)$", run.text, re.M)
            require(seen == [(str(i), str(n)) for i in range(1, frames+2)], f"pass gap {len(seen)} vs {frames+1}")
            if mode == "w":
                ref = run
            else:
                errors, lines = sp.judge_definition(ref, run)
                print(*lines, sep="\n")
                require(not errors, errors)
                if mode == "m":
                    sheet(label)
                else:
                    for k in (12, 36):
                        _, d = read(mode, k, n)
                        require(all(0 <= v <= 1 for v in d) and any(d), "invalid or empty picture")
        (PC / "twin.bin").unlink()


def main():
    OUT.mkdir(exist_ok=True)
    if "ruin" in sys.argv:
        path = Path("config/pc_steady_ruin_moments.yaml")
        play("ruin", rf.load_moments(path), sp.power_on_presses(path, "config/pc_play_death.press"),
             game_run.card_args([], "pc_steady"), "matrix" in sys.argv)
    if "cards" in sys.argv:
        path = Path("config/pc_steady_moments.yaml")
        moments = rf.load_moments(path)
        cards = rf.load_cards(path, moments)
        for card, ms in rf.card_groups(moments):
            os.environ.pop("P4_MODE", None)
            path, _, _ = frame_card.ensure(card, cards[card], NORMAL, A.cue)
            play(card, ms, cards[card]["press"], ["--card1", str(path), "--card1-scratch"], False)


if __name__ == "__main__":
    main()
