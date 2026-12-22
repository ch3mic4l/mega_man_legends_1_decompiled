"""List static overlay rendering and camera sites for interpolation.md.

Read C spellings (including alternative arms), not dynamic dispatch or frame
frequency. Keep projection tests, packet links and submissions separate.
"""
from collections import Counter
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2] / "src/ovl"
MASK = re.compile(r"""/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""", re.S)
FUNCTION = re.compile(r"(?m)^[\w* \t]+?\b(\w+)\s*\([^;{}]*\)\s*\{")
CALL = re.compile(r"\b(\w+)\s*\(")
SUBMIT = re.compile(
    r"Shadow_queue_(?:actor|actor_unclamped|at_ground)|Effect_take_(?:sprite|line)_primitive"
    r"|(?:Model|Mesh|Stg_model|Player|Map|Tile|Actor|Scene|Effect|Shadow)_draw_\w+"
    r"|Scene_view_draw|Tile_draw"
)
STORE = re.compile(r"\b(Effect_sprite_queue|Camera_\w+|D_800BC7F0)"
                   r"(?:\s*\[[^;\]]*\]|\.\w+)*\s*(?:[-+*/|&^]?=(?!=)|\+\+|--)")
GTE = re.compile(r"\b(?:gte_\w+|RotTrans\w*|SetRotMatrix|SetTransMatrix)\s*\(")


def sites(source):
    """Yield (function, category, token, line). Braces delimit real bodies."""
    code = MASK.sub(lambda m: "\n" * m[0].count("\n") + " ", source)
    end = 0
    for match in FUNCTION.finditer(code):
        if match.start() < end:
            continue
        depth = 1
        for brace in re.finditer("[{}]", code[match.end():]):
            depth += 1 if brace[0] == "{" else -1
            if depth == 0:
                end = match.end() + brace.start()
                break
        else:
            raise ValueError(f"unparsed body {match[1]}")
        body = code[match.end():end]
        for pattern in (CALL, STORE):
            for token in pattern.finditer(body):
                name = token[1]
                if pattern is STORE:
                    kind = "inline" if name == "Effect_sprite_queue" else "camera-write"
                elif GTE.fullmatch(token[0]):
                    kind = "gte"
                elif SUBMIT.fullmatch(name):
                    kind = "main"
                elif name in ("addPrim", "addPrims", "setaddr", "DrawPrim", "DrawOTag"):
                    kind = "link"
                elif name.startswith("Camera_"):
                    kind = "camera-call"
                else:
                    continue
                yield match[1], kind, name, code.count("\n", 0, match.end() + token.start()) + 1
    # Never silently drop an unusual definition or a macro wrapper.
    for token in GTE.finditer(code[end:]):
        yield "unparsed", "unparsed", token[0], code.count("\n", 0, end + token.start()) + 1


def census(root):
    for folder in sorted(root.iterdir()):
        if not folder.is_dir():
            continue
        totals = Counter()
        for path in sorted(folder.rglob("*.c")):
            source = path.read_text()
            rows = list(sites(source))
            counts = Counter((fn, kind, name) for fn, kind, name, line in rows)
            totals.update(kind for fn, kind, name, line in rows)
            if totals["unparsed"] or sum(kind == "gte" for _, kind, _, _ in rows) != len(
                    GTE.findall(MASK.sub(" ", source))):
                raise ValueError(f"unparsed GTE site in {path}")
            for (fn, kind, name), n in counts.items():
                line = next(i for f, k, t, i in rows if (f, k, t) == (fn, kind, name))
                print(kind, path.relative_to(root), fn, name, n, "first", line)
        print("total", folder.name, *(totals[k] for k in ("main", "inline", "gte", "link")))


if __name__ == "__main__":
    census(ROOT)
