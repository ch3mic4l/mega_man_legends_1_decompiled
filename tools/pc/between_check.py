"""Compare --trace-passes --between-trace twins, or unpack --between-capture.

The frame bound fires after the observer at the top of pass frames + 1.
Ask for the same frame bound and scale here as on both pc_game commands.
"""
import argparse
import re
import struct
from pathlib import Path

import scale_play

TRACE = re.compile(r"between: pass ([0-9]+) image=([a-f0-9]{40}) scratch=([a-f0-9]{40})")
TOTAL = re.compile(r"between: completed=([0-9]+) moved-corners=([0-9]+)")
EXTRA = re.compile(r"between: edge-polygons=([0-9]+) left-out=([0-9]+) gap-triangles=([0-9]+) flat-triangles=([0-9]+) flat-left-out=([0-9]+)")
HEADER = struct.Struct("=5I")


def read_log(path, frames, scale, enabled):
    text = path.read_text()
    ram, scales, wrong = scale_play.pass_rows(text)
    if wrong or scales != [scale] or text.splitlines().count(f"pc_game: frames {frames} reached") != 1:
        raise ValueError(f"{path}: incomplete run, scales {scales}, RAM trace errors {wrong}")
    pictures, totals, extra = [], [], 0
    for line in text.splitlines():
        if "between:" not in line:
            continue
        if m := TRACE.fullmatch(line):
            pictures.append((int(m[1]), m[2], m[3]))
        elif m := TOTAL.fullmatch(line):
            totals.append((int(m[1]), int(m[2])))
        elif EXTRA.fullmatch(line):
            extra += 1
        else:
            raise ValueError(f"{path}: malformed trace {line!r}")
    if len(totals) != int(enabled) or extra != int(enabled):        # pc_between_report() prints both, once, where --between-draw is on
        raise ValueError(f"{path}: wrong mode or missing summary: {len(totals)} of pictures, {extra} of edges, not {int(enabled)}")
    for label, rows in (("RAM", ram), ("image", pictures)):
        for n, row in enumerate(rows, 1):
            if row[0] != n:
                raise ValueError(f"{path}: expected {label} pass {n}, got {row[0]}")
        if len(rows) != frames + 1:
            raise ValueError(f"{path}: {len(rows)} {label} passes, expected {frames + 1}")
    return [(r[1], *p[1:]) for r, p in zip(ram, pictures)], totals


def twins(off, on, frames, scale, inactive=False):
    reference, _ = read_log(off, frames, scale, False)
    actual, totals = read_log(on, frames, scale, True)
    for n, (a, b) in enumerate(zip(reference, actual), 1):
        for label, x, y in zip(("RAM", "image", "scratch"), a, b):
            if x != y:
                raise ValueError(f"first differing pass {n}: {label} {x} vs {y}")
    completed, moved = totals[0]
    if completed > frames or (not completed and moved) or (not inactive and not moved):
        raise ValueError(f"unexpected coverage: completed={completed} moved={moved}")
    print(f"equal on {len(actual)} passes, completed={completed} moved={moved}")


SPLIT = b""     # in place of a second picture: its list began or ended in the middle of an upload, where it cannot be drawn again


def pictures(stream, first, last, scale, more=False):
    """(pass, the game's picture, the one half way to it) of a capture; the last is None, or SPLIT with its reason. MORE: another range of
    passes follows in the stream."""
    size = 320 * 240 * scale * scale * 4
    previous = None
    for number in range(first, last + 1):
        header = stream.read(HEADER.size)
        if len(header) != HEADER.size:
            raise ValueError(f"missing header at pass {number}")
        n, index, factor, flip, ready = HEADER.unpack(header)
        if (n != number or not index or factor != scale or ready > 2 or flip >> 24 != 5
                or (flip & 1023) > 704 or ((flip >> 10) & 511) > 272):
            raise ValueError(f"bad capture header at pass {number}")
        if previous is not None and index != previous + 1:
            raise ValueError(f"nonconsecutive lists at pass {number}")
        previous = index
        live = stream.read(size)
        private = stream.read(size) if ready == 1 else SPLIT if ready else None
        if len(live) != size or (ready == 1 and len(private) != size):
            raise ValueError(f"short pixels at pass {number}")
        yield n, live, private
    if not more and stream.read(1):
        raise ValueError("unexpected trailing capture data")


def sheets(path, folder, first, last, scale):
    if first < 1 or last <= first:
        raise ValueError("need at least two passes")
    width, height = 320 * scale, 240 * scale
    row = width * 4
    prior = None
    count = 0
    with path.open("rb") as stream:
        for n, live, mid in pictures(stream, first, last, scale):
            if prior is not None and mid:
                rgb = bytearray()
                for offset in range(0, len(live), row):
                    for image in (prior, mid, live):
                        line = bytearray(image[offset:offset + row])
                        del line[3::4]
                        rgb.extend(line)
                folder.mkdir(parents=True, exist_ok=True)
                scale_play.write_png(folder / f"pass-{n}.png", 3 * width, height, bytes(rgb))
                count += 1
                print(f"pass {n} private differs from previous={mid != prior} current={mid != live}")
            else:
                print(f"pass {n} no prior pair or no replay")
            prior = live
    if not count:
        raise ValueError("no complete triplet")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scale", type=int, choices=(1, 2, 4), required=True)
    actions = parser.add_subparsers(dest="action", required=True)
    pair = actions.add_parser("twins")
    pair.add_argument("off", type=Path)
    pair.add_argument("on", type=Path)
    pair.add_argument("frames", type=int)
    pair.add_argument("--allow-inactive", action="store_true", help="also compare runs in menus with no movement")
    sheet = actions.add_parser("sheets")
    sheet.add_argument("capture", type=Path)
    sheet.add_argument("folder", type=Path)
    sheet.add_argument("first", type=int)
    sheet.add_argument("last", type=int)
    args = parser.parse_args()
    if args.action == "twins":
        if args.frames < 1:
            parser.error("frames must be positive")
        twins(args.off, args.on, args.frames, args.scale, args.allow_inactive)
    else:
        sheets(args.capture, args.folder, args.first, args.last, args.scale)
