"""P4 on the reserved card. Run via depth_play.sh in a disposable game-data job."""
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
A = SimpleNamespace(cue=game_run.DEFAULT_CUE, timeout=1800, game_arg=[])


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read(mode, k, n):
    raw = (PC / f"{mode}{k}.bin").read_bytes()
    size = 320*240*n*n
    require(len(raw) == size*6, "short capture")
    return raw[:2*size], struct.unpack_from(f"<{size}f", raw, 2*size)


def pass_list(text, n, frames):
    seen = re.findall(r"^P4 (\d+) (\d+)$", text, re.M)
    require(seen == [(str(i), str(n)) for i in range(1, frames+2)], f"pass gap {len(seen)} vs {frames+1}")


def reject(action, expected):
    try:
        action()
    except ValueError as e:
        require(expected in str(e), str(e))
        print("planted:", e)
    else:
        raise ValueError("accepted fault: " + expected)


def faults():
    reject(lambda: pass_list("P4 1 1", 1, 1), "pass gap")
    for name, offset, data, why in (
            ("r", 0, b"", "short capture"),
            ("r", 153600, struct.pack("<f", -1), "invalid depth"),
            ("m", 153600, struct.pack("<f", 1), "invalid opcode"),
            ("m", 153600, bytes(307200), "empty depth"),
            ("m", 0, None, "marker changed colour")):
        path = PC / f"{name}12.bin"
        original = path.read_bytes()
        if data is None:
            data = bytes([original[0] ^ 1])
        try:
            path.write_bytes(original[:offset] + data + original[offset+len(data):] if data else b"")
            reject(lambda: sheet("fault"), why)
        finally:
            path.write_bytes(original)


def sheet(label):
    rows = bytearray()
    for k in (12, 36):
        colour, depth = read("r", k, 1)
        marked, mask = read("m", k, 1)
        require(colour == marked, "marker changed colour")
        missing = Counter()
        known = 0
        sprites = [0, 0]      # unknown, known: a sprite-shaped quad (a billboard, a square-on wall) can have a record too
        left, right = bytearray(), bytearray()
        spots = {}
        for index, ((word,), d, tag) in enumerate(zip(struct.iter_unpack("<H", colour), depth, mask, strict=True)):
            require(0 <= d <= 1, "invalid depth")
            left.extend(((word >> shift) & 31)*255//31 for shift in (0, 5, 10))
            value = min(255, round(math.sqrt(d)*4000))
            right.extend((value,)*3)
            require(0 <= tag <= 1, "invalid opcode")
            if tag:
                code = round(1/tag)
                shaped = 96 <= code < 128      # depth_play.sh tags a sprite-shaped quad 64 higher
                code -= 64*shaped
                require(32 <= code < 64 and abs((code + 64*shaped)*tag-1)<1e-5, "invalid opcode")
                if shaped:
                    sprites[d > 0] += 1
                elif d:
                    known += 1
                else:
                    missing[hex(code)] += 1
                    spots.setdefault(hex(code), (index%320, index//320))
        total = known + sum(missing.values())
        require(known > 0, "empty depth")
        print(label, k, known, total, f"{known/total:.2%} known", missing, "first xy", spots,
              f"sprite-shaped: {sprites[1]} known, {sprites[0]} unknown")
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
            problems = sp.judge_vulkan(run, [n])
            require(not problems, problems)
            pass_list(run.text, n, frames)
            if mode == "w":
                ref = run
                if label == "ruin" and n == 1 and not steady:
                    for fault in ("area", "RAM", "colour"):
                        os.environ.update(P4_MODE="r", P4_FAULT=fault, MML_VK_DEPTH="1")
                        bad = sp.Run(A, NORMAL, OUT, label, fault, args, ms, presses, opts, frames)
                        del os.environ["P4_FAULT"]
                        reason = "FAIL pass 2 " + fault
                        require(bad.ok and re.findall(r"^FAIL .*", bad.text, re.M) == [reason], bad.text[-500:])
                        print("planted:", reason)
            else:
                errors, lines = sp.judge_definition(ref, run)
                print(*lines, sep="\n")
                require(not errors, errors)
                if mode == "m":
                    faults()
                    sheet(label)
                else:
                    for k in (12, 36):
                        _, d = read(mode, k, n)
                        require(all(0 <= v <= 1 for v in d) and any(d), "invalid or empty picture")
        (PC / "twin.bin.gz").unlink()
        if matrix and n in (1, 4) and not steady:
            for enabled in ("0", "1"):
                os.environ.update(P4_MODE="t", MML_VK_DEPTH=enabled)
                timed = sp.Run(A, NORMAL, OUT, label, f"time{n}-{enabled}", args, ms, presses, opts, frames)
                require(timed.ok and not sp.judge_vulkan(timed, [n]), timed.text[-1000:])
                lines = re.findall(r"^P4 time .*", timed.text, re.M)
                require(len(lines) == 1, "missing timing")
                print(n, enabled, lines[0])


def main():
    require(set(sys.argv[1:]) in ({"ruin"}, {"cards"}, {"ruin", "matrix"}, {"ruin", "matrix", "cards"}),
            "expected ruin [matrix [cards]] or cards")
    OUT.mkdir(exist_ok=True)
    if "ruin" in sys.argv:
        path = Path("config/pc_steady_ruin_moments.yaml")
        play("ruin", rf.load_moments(path), sp.power_on_presses(path, "config/pc_play_death.press"),
             game_run.card_args([], "pc_steady"), "matrix" in sys.argv)
    if "cards" in sys.argv:
        # The old town tree timing can land on the scripted police car.
        # Take the earned City Hall route up to the street, then turn by hand.
        for label, config, card, name in (
                ("ruin-boss", "pc_steady_moments", "ruin-boss", "boss-room"),
                ("town", "pc_scale_play_moments", "junk-shop", "shop-street")):
            source = Path(f"config/{config}.yaml")
            moments = rf.load_moments(source)
            moment, = [m for m in moments if m["name"] == name and m.get("card") == card]
            spec = rf.load_cards(source, moments)[card]
            presses = spec["press"]
            if label == "town":
                end = int(moment["spec"].removeprefix("pass:"))
                presses = [p for p in presses if p["spec"].startswith("cd:") or
                           int(p["spec"].removeprefix("pass:")) + p["hold"] <= end]
            os.environ.pop("P4_MODE", None)
            path, _, _ = frame_card.ensure(card, spec, NORMAL, A.cue)
            play(label, [moment], presses, ["--card1", str(path), "--card1-scratch"], False)


if __name__ == "__main__":
    main()
