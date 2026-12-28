"""Exercise the CLI, including a first difference after a good pass."""
import struct
import subprocess
import sys

import pytest


def check(*args, error=None):
    p = subprocess.run([sys.executable, "tools/pc/between_check.py", "--scale", "1", *map(str, args)],
                       capture_output=True, text=True, timeout=30)
    if error is None:
        assert p.returncode == 0, p.stderr
    else:
        print(p.stderr.splitlines()[-1])
        assert p.returncode != 0 and error in p.stderr, p.stdout + p.stderr
    return p.stdout


def test_twins(tmp_path):
    off, on = tmp_path / "off", tmp_path / "on"
    rows = "".join(f"between: pass {p} image={p:040x} scratch={p+3:040x}\n"
                   f"pc_game: pass {p} ram={p+6:016x} scale=1\n" for p in (1, 2, 3))
    rows += "pc_game: frames 2 reached\n"
    off.write_text(rows)
    total = "between: completed=1 moved-corners=4\n"
    edges = "between: edge-polygons=7 left-out=0 gap-triangles=3 flat-triangles=2 flat-left-out=0\n"
    total += edges
    on.write_text(rows + total)
    assert "equal on 3 passes" in check("twins", off, on, 2)
    for old, new, error in [
        ("image=" + f"{2:040x}", "image=" + "f"*40, "first differing pass 2: image"),
        ("scratch=" + f"{5:040x}", "scratch=" + "e"*40, "first differing pass 2: scratch"),
        ("ram=" + f"{8:016x}", "ram=" + "a"*16, "first differing pass 2: RAM"),
        ("between: pass 2", "between: pass 1", "expected image pass 2"),
        ("between: pass 3", "broken: pass 3", "2 image passes"),
        ("pc_game: pass 3", "missing pass 3", "2 RAM passes"),
        ("scale=1", "scale=2", "incomplete run"),
        ("frames 2 reached", "early end", "incomplete run"),
        ("image=", "bad=", "malformed trace"),
        (total, "", "missing summary"),
        (edges, "", "missing summary"),
        (edges, 2*edges, "missing summary"),
        (total, 2*total, "missing summary"),
        ("edge-polygons=7", "edge-polygons=", "malformed trace"),
        ("flat-left-out=0", "flat-left-out=0 more=1", "malformed trace"),
        ("corners=4", "corners=0", "unexpected coverage"),
    ]:
        on.write_text((rows + total).replace(old, new))
        check("twins", off, on, 2, error=error)
    check("twins", off, on, 2, "--allow-inactive")
    off.write_text(rows + edges)            # the side that has it switched off prints none
    check("twins", off, on, 2, error="wrong mode")
    off.write_text(rows)
    on.write_text(rows + total.replace("completed=1", "completed=0"))
    check("twins", off, on, 2, "--allow-inactive", error="unexpected coverage")


def test_the_reader_knows_every_line_the_program_ends_with():
    """pc_between_report()'s own formats, so that a new or changed line is met here and not by the next replay."""
    import re
    sys.path.insert(0, "tools/pc")
    import between_check
    source = open("src/pc/features/interp/between.c").read()
    body = source[source.index("void pc_between_report(void) {"):]
    lines = re.findall(r'fprintf\(stderr, "(.*?)\\n"', body[:body.index("\n}")])
    assert len(lines) == 2
    for reader, line in zip((between_check.TOTAL, between_check.EXTRA), lines, strict=True):
        assert reader.fullmatch(line.replace("%llu", "12")), line


def test_sheet(tmp_path):
    capture = tmp_path / "capture"
    dest = tmp_path / "out"
    args = ("sheets", capture, dest, 7, 8)
    first = struct.pack("=5I", 7, 90, 1, 0x05000000, 0) + bytes(320 * 240 * 4)
    frames = b"\xff\0\0\0" * (320*240) + b"\0\xff\0\0" * (320*240)
    second = struct.pack("=5I", 8, 91, 1, 0x0503c000, 1)
    capture.write_bytes(first + second + frames)
    assert "previous=True current=True" in check(*args)
    import zlib
    png = (dest / "pass-8.png").read_bytes()
    at = png.index(b"IDAT") + 4
    row = b"\0" + bytes(960) + b"\0\xff\0"*320 + b"\xff\0\0"*320
    assert zlib.decompress(png[at:]) == row * 240
    for data, error in [(first, "missing header"), (first + second + frames[:-1], "short pixels"),
                        (first + second + frames + b"!", "trailing capture"),
                        (first + second[:4] + struct.pack("=I", 92) + second[8:], "nonconsecutive"),
                        (first + second[:16] + struct.pack("=I", 3), "bad capture header"),
                        # 2 = no second picture because of an upload: no triplet, and a picture after it is one too many
                        (first + second[:16] + struct.pack("=I", 2) + frames[:320*240*4], "no complete triplet"),
                        (first + second[:16] + struct.pack("=I", 2) + frames, "trailing capture"),
                        (first + second[:16] + bytes(4) + frames[:320*240*4], "no complete triplet")]:
        capture.write_bytes(data)
        check(*args, error=error)
