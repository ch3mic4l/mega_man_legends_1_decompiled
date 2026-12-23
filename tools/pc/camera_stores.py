"""N7 source inventory. Inspect both arms, before C preprocessing.

This is a source audit for this tree, not a general C parser. Find the
destinations in both camera blocks, including the aliases in symbols.us.main,
the overlapping fixed-point scripted object, and the final view. Expand the
three vector macros at their uses. Keep staging and derived stores too.
"""
from pathlib import Path
import re

# Camera_work 0x800A3958..3A3B and Camera_eye_object 0x800BC730..7EF.
ROOT = re.compile(
    r"\b(?:D_800(?:A39[5-9A-F][0-9A-F]|A3A[0-3][0-9A-F]|BC7[3-9A-E][0-9A-F])|"
    r"Camera_(?:work|eye_object|eye_target|yaw|yaw_offset|pitch_offset|position_\w+|"
    r"view_\w+|orbit_\w+|follow_(?:actor|slot|position\w*|offset_\w+|blend_\w+|distance)|"
    r"move_(?:start|destination)_(?:distance|yaw|pitch)|motion_\w+|aim_mode)|"
    r"CAMW4|OW(?=\(0x))\b")
WRITE = re.compile(r"(?<![=!<>])=(?!=)|\+\+|--|<<=|>>=")
COMMENT = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
CONTROL = re.compile(r"(\w+)(?:->|\.)(?:mode|state|follow_state|lock|transition|ticks|"
                   r"f00|f03|f04|f18|homeLift|probe[XYZ]|blendWeight)\b")
OTHER = re.compile(r"\bD_800A395[89A-F]\b|\bD_800A396[0-3]\b|\bD_800A3970\b")


# Game definitions start at column zero and end at a standalone closing
# brace. Both preprocessor arms count, just as in destinations().
DEFINITION = re.compile(r"^\w[\w* \t]*?\b(\w+)\s*\([^;{}]*\)\s*\{", re.M)


def functions(source):
    """Map physical lines to their enclosing definition, including its header."""
    clean = COMMENT.sub(lambda m: " " + "\n"*m[0].count("\n"), source)
    names = {}
    lines = clean.splitlines()
    start, offset = 1, 0
    for match in DEFINITION.finditer(clean):
        start += clean.count("\n", offset, match.start())
        offset = match.start()
        for n in range(start, len(lines)+1):
            names[n] = match[1]
            if lines[n-1].rstrip() == "}":
                break
    return names


def destinations(source):
    aliases = {}
    clean = COMMENT.sub(lambda m: " " + "\n"*m[0].count("\n"), source)
    for number, raw in enumerate(clean.splitlines(), 1):
        line = raw.strip()
        if raw == "}":
            aliases.clear()
        if not line or line.startswith("#") or line.endswith("\\"):
            continue
        call = re.fullmatch(r"CAM_FOLLOW_(PLAYER|TARGET)\(\);", line)
        if call:
            for axis in range(3):
                yield number, f"{call[0][:-1]} home[{axis}]"
            continue
        if line.startswith("LOAD_VEC("):
            offsets = re.fullmatch(r"LOAD_VEC\((0x\w+), (0x\w+), (0x\w+)\);", line)
            if not offsets:
                raise ValueError(f"unknown vector at {number}")
            for offset in offsets.groups():
                yield number, "OW(" + offset + ")"
            continue
        binding = re.fullmatch(r"\w+\s+\*(\w+)\s*=\s*(.+);", line)
        if binding and (ROOT.search(binding[2]) or any(re.search(rf"\b{k}\b", binding[2]) for k in aliases)):
            aliases[binding[1]] = any(re.search(rf"\b{k}\b", binding[2])
                                      for k in ["Camera_work", *[a for a in aliases if aliases[a]]])
            continue
        for stmt in line.split(";"):
            copy = re.match(r"\s*(?:memcpy|memset|memmove|bzero|Memory_range_zero)\s*\(([^,]+),", stmt)
            op = WRITE.search(stmt)
            if copy:
                lhs = copy[1]
            elif op:
                lhs = stmt[:op.start()].strip()
                if not lhs and op[0] in ("++", "--"):
                    lhs = stmt[op.end():]
            else:
                continue
            if not (ROOT.search(lhs) or any(re.search(rf"\b{k}\b", lhs) for k in aliases)):
                continue
            member = CONTROL.search(lhs)
            if member and (member[1] == "Camera_work" or aliases.get(member[1])):
                continue
            if OTHER.search(lhs) or "camera + 0xC0" in lhs:
                continue
            yield number, stmt.strip()


def inventory(root=Path("src")):
    for folder in ("main", "ovl"):
        paths = sorted((root / folder).rglob("*.c"))
        if not paths:
            raise ValueError(f"missing {folder}")
        for path in paths:
            source = path.read_text()
            stores = list(destinations(source))
            if not stores:
                continue
            names = functions(source)
            for line, store in stores:
                yield f"{path.relative_to(root)}:{names[line]}\t{store}"


if __name__ == "__main__":
    print(*inventory(), sep="\n")
