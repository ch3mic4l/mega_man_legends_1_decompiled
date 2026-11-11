#!/usr/bin/env python3
"""Forge a survey save from an existing valid card; never evidence of a playable route.

story_card.py INPUT OUTPUT --chapter N [--set-flag N ...] [--clear-flag N ...]
    [--player-byte OFFSET=VALUE ...]

OUTPUT is a new file below build/. Only one BASLUS-00603 save may be present unless
--name selects it. The stage/entry/position come from pc_game's --save-* forger.
Chapter is saved at image +0x196/+0x197 (Game_work +0x52/+0x53). Continue
then copies the pending +0x53 to current +0x52 (func_80015734). Sce_flag occupies
image +0x380..0x47f. Flag operations model func_8001DA8C / func_8001DCD0, including
inventory lists and dependent flags. --player-byte addresses only the explicitly
saved selector bytes, by Player_work offset; their names/meanings are not guessed.
These facts are from src/main/game_80064060.c and game_80017618.c, not an external
save format. No stage, chapter, item or equipment combination is certified valid.
"""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import buildpath
import savesum_check as sums

ROOT = Path(__file__).resolve().parents[2]
PLAYER_BYTES = {0x16A: 0x1D4, 0x16B: 0x1D5, 0x16C: 0x1D6,
                0x170: 0x1D8, 0x171: 0x1D9, 0x172: 0x1DA, 0x173: 0x1DB,
                0x44C: 0x1DC, 0x44E: 0x1DE, 0x44F: 0x1DF}


def number(s):
    return int(s, 0)


def flag_value(image, n):
    return bool(image[0x380 + (n >> 3)] & (0x80 >> (n & 7)))


def clear_flag(image, n):
    image[0x380 + (n >> 3)] &= ~(0x80 >> (n & 7))
    if 0x500 <= n < 0x520:
        for start, size in ((0x20C, 32), (0x208, 3)):
            for i in range(start, start + size):
                if image[i] == n - 0x4FF:
                    image[i] = 0
                    break


def set_flag(image, n):
    image[0x380 + (n >> 3)] |= 0x80 >> (n & 7)
    if 0x500 <= n < 0x520:
        for i in range(0x20C, 0x22C):
            if image[i] == 0:
                image[i] = (n + 1) & 255
                break
    if image[0x1D6] and 0x53A <= n <= 0x53C:
        image[0x1D6] = sum(flag_value(image, f) for f in range(0x53A, 0x53D))
    if 0x500 <= n < 0x520 or 0x540 <= n < 0x544 or 0x558 <= n < 0x580:
        set_flag(image, n + 0x80)
    elif 0x520 <= n < 0x540:
        if n == 0x528:
            for f in (*range(0x582, 0x588), 0x5C1, 0x5C2):
                set_flag(image, f)
        if n in (0x53A, 0x53B, 0x53C):
            clear_flag(image, n + 0x80)
            if n != 0x53C:
                set_flag(image, n + 0x81)
        return
    for f in {0x2A: (0x580, 0x581, 0x5C3), 0x51: (0x5BA, 0x588, 0x589)}.get(n, ()):
        set_flag(image, f)


def forge(card, *, name=None, chapter=None, sets=(), clears=(), player=()):
    """Return a new card; reject corrupt inputs and ambiguous entry selection."""
    rows = sums.check_card(card, name)
    if len(rows) != 1:
        raise ValueError("select exactly one game save with --name")
    if rows[0][1]:
        raise ValueError("input save has invalid checksums")
    if chapter is not None and not 0 <= chapter <= 127:
        raise ValueError("chapter must be 0..127 (table validity is the caller's responsibility)")
    if any(not 0 <= f < 2048 for f in (*sets, *clears)):
        raise ValueError("scene flags must be 0..2047, the saved 256-byte region")
    if set(sets) & set(clears):
        raise ValueError("a flag cannot be both set and cleared")
    for off, val in player:
        if off not in PLAYER_BYTES or not 0 <= val <= 255:
            raise ValueError("--player-byte requires an explicitly saved selector offset and a byte")
    start = next(k for n, k in sums.entries(card) if n == rows[0][0]) * sums.BLOCK
    image = bytearray(card[start:start + sums.IMAGE])
    if chapter is not None:
        image[0x196] = image[0x197] = chapter
    for off, val in player:
        image[PLAYER_BYTES[off]] = val
    for f in clears:
        clear_flag(image, f)
    for f in sets:
        set_flag(image, f)
    out = bytearray(card)
    out[start:start + sums.IMAGE] = sums.seal(image)
    return bytes(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input", type=Path)
    ap.add_argument("output", type=Path)
    ap.add_argument("--name")
    ap.add_argument("--chapter", type=number)
    ap.add_argument("--set-flag", type=number, action="append", default=[])
    ap.add_argument("--clear-flag", type=number, action="append", default=[])
    ap.add_argument("--player-byte", action="append", default=[], metavar="OFFSET=VALUE")
    a = ap.parse_args(argv)
    try:
        output = buildpath.under_build(a.output, "the survey card", build=ROOT / "build")
        if output.exists():
            raise ValueError("output already exists; use a new survey card name")
        player = [tuple(map(number, x.split("="))) for x in a.player_byte]
        if any(len(p) != 2 for p in player):
            raise ValueError("--player-byte requires OFFSET=VALUE")
        data = forge(a.input.read_bytes(), name=a.name, chapter=a.chapter,
                     sets=a.set_flag, clears=a.clear_flag, player=player)
        output.parent.mkdir(parents=True, exist_ok=True)
        buildpath.publish_confined(output, data, "the survey card", build=ROOT / "build")
        print(f"story-card: valid survey card {output.relative_to(ROOT)} (not a route)")
        return 0
    except (OSError, ValueError, KeyError, buildpath.BuildPathError) as e:
        print(f"story-card: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
