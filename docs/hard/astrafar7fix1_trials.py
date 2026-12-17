"""Link F112 forms in an MJS checkout of the fix round's claim commit (9154d39b42)."""
import os
import re
import subprocess
from pathlib import Path

SOURCE = Path("src/main/game_8002D004.c")
UNIT = "main/game_8002D004"
FUNCTION = "func_8002EE90"
MEMBERS = "Pool_player_in_use[0]"
BIT = "((1u << 31) >> i)"
CLEAR = f"{MEMBERS} &= ~{BIT};"
ACTIVE = "(s32)(occupied << i) < 0"
LOOP = "for (i = 0; i < 2; ++i, ++cursor)"
CURSOR = "PL_WORK *cursor = (PL_WORK *)D_800B51B0;"
CALL = "Pool_apply_hold_flags((u8 *)cursor, flags);"


def once(text, old, new):
    if text.count(old) != 1:
        raise ValueError(f"expected one occurrence of {old!r}")
    return text.replace(old, new)


def forms(player):
    yield "direct", player
    yield "local-slot-bit", once(player, CLEAR,
        "u32 slot_bit = (1u << 31) >> i;\n                    Pool_player_in_use[0] &= ~slot_bit;")
    yield "live-word", once(player, CLEAR,
        "u32 live = Pool_player_in_use[0];\n                    Pool_player_in_use[0] = live & ~((1u << 31) >> i);")
    yield "bit-number", once(player, BIT, "(1u << (31 - i))")
    yield "test-slot-bit", once(player, ACTIVE, f"occupied & {BIT}")
    yield "shift-snapshot", once(once(player, ACTIVE, "(s32)occupied < 0"),
        LOOP, "for (i = 0; i < 2; ++i, ++cursor, occupied <<= 1)")
    yield "cursor-bound", once(player, "i < 2", "cursor != (PL_WORK *)D_800B51B0 + 2")
    yield "postincrement", once(player, LOOP, "for (i = 0; i < 2; i++, cursor++)")
    indexed = once(player, CURSOR, "PL_WORK *players = (PL_WORK *)D_800B51B0;")
    indexed = once(indexed, LOOP, "for (i = 0; i < 2; ++i)")
    indexed = once(indexed, "cursor->f00", "players[i].f00")
    yield "indexed-players", once(indexed, "(u8 *)cursor", "(u8 *)&players[i]")
    direct_arms = ("if (flags & 0x80) {\n                    " + CLEAR +
        "\n                    cursor->f00 = 0;\n                } else {\n                    " + CALL)
    hold_first = ("if (!(flags & 0x80)) {\n                    " + CALL +
        "\n                } else {\n                    " + CLEAR + "\n                    cursor->f00 = 0;")
    yield "hold-first", once(player, direct_arms, hold_first)
    guarded = once(player, f"if ({ACTIVE}) {{\n                if (flags & 0x80) {{",
        "if ((s32)(occupied << i) >= 0) {\n                continue;\n            }\n            if (flags & 0x80) {")
    guarded = once(guarded, CALL + "\n                }\n            }", CALL + "\n            }")
    yield "skip-empty", guarded
    shifted_bit = once(player, CURSOR, CURSOR + "\n        u32 slot_bit = 1u << 31;")
    shifted_bit = once(shifted_bit, LOOP, "for (i = 0; i < 2; ++i, ++cursor, slot_bit >>= 1)")
    shifted_bit = once(once(shifted_bit, ACTIVE, "occupied & slot_bit"), BIT, "slot_bit")
    yield "walk-slot-bits", shifted_bit
    yield "walk-two-player-bits", once(shifted_bit,
        "for (i = 0; i < 2; ++i, ++cursor, slot_bit >>= 1)",
        "for (; slot_bit >= (1u << 30); ++cursor, slot_bit >>= 1)")
    yield "walk-to-end", once(shifted_bit,
        "for (i = 0; i < 2; ++i, ++cursor, slot_bit >>= 1)",
        "for (; cursor != (PL_WORK *)D_800B51B0 + 2; ++cursor, slot_bit >>= 1)")
    unsigned_slot = once(player, CURSOR, CURSOR + "\n        u32 player;")
    yield "unsigned-player", re.sub(r"\bi\b", "player", unsigned_slot)
    local_index = once(player, CURSOR, CURSOR + "\n        s32 player;")
    yield "local-player", re.sub(r"\bi\b", "player", local_index)
    yield "mask-per-bank", once(once(player, CURSOR, CURSOR + "\n        s32 remove = flags & 0x80;"),
        "if (flags & 0x80)", "if (remove)")
    yield "paired-slot-tests", once(once(player, ACTIVE, f"occupied & {BIT}"), direct_arms, hold_first)


def main():
    job = os.environ["MJS_JOB_ID"]
    out = Path("/mjs/jobs") / job / "work"
    subprocess.run(["git", "diff", "--quiet", "HEAD", "--", str(SOURCE)], check=True)
    original = SOURCE.read_text()
    start = original.index("static inline void Player_release_slot(")
    end = original.index("/* Applies hold or removal flags", start)
    without_helper = original[:start] + original[end:]
    bank = without_helper.index("    if (pool_mask & 1)", without_helper.index("void " + FUNCTION + "("))
    after = without_helper.index("    if (pool_mask & 2)", bank)
    player = once(without_helper[bank:after], "Player_release_slot(cursor, i);",
                  CLEAR + "\n                    cursor->f00 = 0;")
    expected = f"diff: {FUNCTION} ({UNIT}): "
    try:
        with (out / "f112-results.txt").open("w") as results:
            for name, candidate in forms(player):
                SOURCE.write_text(without_helper[:bank] + candidate + without_helper[after:])
                build = subprocess.run(["ninja", "-j" + os.environ["MJS_CPUS"], "build/us/main.elf"],
                                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                if build.returncode:
                    raise RuntimeError(f"{name} link failed:\n{build.stdout[-4000:]}")
                result = subprocess.run([".venv/bin/python", "tools/diff.py", FUNCTION, "--unit", UNIT],
                                        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                verdict = result.stdout.rstrip().splitlines()[-1]
                if result.returncode not in (0, 1) or not verdict.startswith(expected):
                    raise RuntimeError(f"{name} has no normal linked verdict:\n{result.stdout[-2000:]}")
                size = re.search(r"function size: built (\d+) bytes, expected (\d+) bytes", result.stdout)
                sizes = "/".join(size.groups()) if size else "1304/1304"
                line = f"{name} | {sizes} | {verdict}"
                print(line, flush=True)
                print(line, file=results, flush=True)
                if name == "direct":
                    (out / "f112-direct-comparison.txt").write_text(result.stdout)
                if result.returncode == 0:
                    break
    finally:
        SOURCE.write_text(original)


if __name__ == "__main__":
    main()
