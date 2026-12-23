#!/usr/bin/env python3
"""elemcensus.py [--check | --write] [--root DIR]: every place of the game's C that queues a shadow, a sprite or a line.

N9 (docs/design-2.0/interpolation.md) pairs a queued element of one logic pass with the same element of the next. A
wrong pair is worse than no pair, so an element gets a key only with an identity the game gives it:
  - a shadow of a record (Shadow_queue_actor, Shadow_queue_actor_unclamped): the record;
  - a sprite, a line or a shadow at a position: the place that queues it and a number that place declares in the
    line before (`PC_HOOK(key_part, n);`). A place without the line gets no key.
This tool lists every such place (src/main/*.c and src/ovl/*/*.c, the PC build's view of the #if arms), says what its
identity is and checks the declarations:
  E1  a declaration must stand directly before a statement that is the call itself (`x = Writer(...);` or
      `Writer(...);`): under an `if` of its own, or before anything else, it would wait for another place's call;
  E2  a declaration before a record shadow, or one with no call after it;
  E3  a number that cannot differ (a literal) at a call inside a loop: every round would be the same element;
  E4  two declarations with one file name and line (the place the store sees is the file's name and the line);
  E5  a writer named without a call (its address taken), or in a #define: the place cannot be listed;
  E6  an append to a queue outside the writers, other than the two known (they get no key);
  E7  a file that does not parse (braces or #if arms that do not close), or a call outside any function;
  E8  the listed rows do not add up to an independent count of the writers' names in the file.
The table is docs/design-2.0/element-sites.md: --write makes it, --check (the default) fails when it is not the
tree's, or on any E line. Exit 0 clean, 1 findings, 2 usage. Nothing is compiled; no game data is read.

What the tool cannot see, and what stands in for it: a function still INCLUDE_ASM (listed by count per file; the PC
build runs none of them but the hand-written ones, docs/PLAN.md); an address of a writer stored in data that is not C;
how often a function that holds a place is called in a pass (the store withholds at run time: one owner, place and
number twice in a pass and the place gets no key for the rest of the run).
"""
import argparse
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOC = "docs/design-2.0/element-sites.md"
RECORD = ("Shadow_queue_actor", "Shadow_queue_actor_unclamped")
PLACED = ("Effect_take_sprite_primitive", "Effect_take_line_primitive", "Shadow_queue_at_ground")
WRITERS = RECORD + PLACED
KIND = {"Shadow_queue_actor": "shadow", "Shadow_queue_actor_unclamped": "shadow", "Shadow_queue_at_ground": "shadow",
        "Effect_take_sprite_primitive": "sprite or square", "Effect_take_line_primitive": "line"}
# The files that define the writers, and the two overlay files that append to the sprite queue themselves.
HOME = {"src/main/model_tables.c", "src/main/shadow.c"}
INLINE = {"src/ovl/st00/ruin_objects.c": 1, "src/ovl/st09/tile_triggers_and_shootables.c": 1}
APPEND = re.compile(r"\bEffect_sprite_queue_count\s*=\s*\w+\s*\+\s*1\s*;|\bShadow_queue_count\)?\s*=[^=]")
NAME = re.compile(r"\b(" + "|".join(sorted(WRITERS, key=len, reverse=True)) + r")\b")
DECLARE = re.compile(r"\bPC_HOOK\s*\(\s*key_part\s*,")
# The PC build's view: the name of a condition -> whether it holds.
DEFINED = {"NON_MATCHING": True, "VERSION_PC": True}


class Unparsed(Exception):
    pass


def blank(text):
    """Comments and the contents of string and character literals as spaces (newlines kept)."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            if j < 0:
                raise Unparsed("a comment that does not close")
            out.append(re.sub(r"[^\n]", " ", text[i:j + 2]))
            i = j + 2
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                if text[j] == "\n":
                    raise Unparsed(f"a literal that does not close (line {text.count(chr(10), 0, i) + 1})")
                j += 2 if text[j] == "\\" else 1
            if j >= n:
                raise Unparsed("a literal that does not close")
            out.append(c + " " * (j - i - 1) + c)
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def condition(line):
    """A #if line -> True, False or None (not a condition of the PC view: both arms are kept)."""
    m = re.match(r"#\s*(ifdef|ifndef)\s+(\w+)", line)
    if m:
        return None if m[2] not in DEFINED else DEFINED[m[2]] == (m[1] == "ifdef")
    m = re.match(r"#\s*if\s+(.*)", line)
    terms = re.split(r"\s*&&\s*", m[1].strip()) if m else []
    values = []
    for term in terms:
        t = re.fullmatch(r"(!?)\s*defined\s*\(\s*(\w+)\s*\)", term)
        if not t or t[2] not in DEFINED:
            return None
        values.append(DEFINED[t[2]] != bool(t[1]))
    return all(values) if values else None


def pc_view(clean):
    """The text with the arms the PC build does not compile, and every preprocessor line, as spaces. Returns the text
    and, per line (from 1), whether it lies in an arm the view could not decide (both kept)."""
    lines = clean.split("\n")
    stack, out, open_arm = [], [], [False]
    continued = False
    for number, line in enumerate(lines, 1):
        directive = continued or line.lstrip().startswith("#")
        continued = directive and line.rstrip().endswith("\\")
        text = line.lstrip() if directive else ""
        if re.match(r"#\s*if", text):
            value = condition(text)
            stack.append([value, number])
        elif re.match(r"#\s*elif", text):
            if not stack:
                raise Unparsed(f"#elif without #if (line {number})")
            stack[-1][0] = None
        elif re.match(r"#\s*else", text):
            if not stack:
                raise Unparsed(f"#else without #if (line {number})")
            stack[-1][0] = None if stack[-1][0] is None else not stack[-1][0]
        elif re.match(r"#\s*endif", text):
            if not stack:
                raise Unparsed(f"#endif without #if (line {number})")
            stack.pop()
        keep = not directive and all(value is not False for value, _ in stack)
        out.append(line if keep else " " * len(line))
        open_arm.append(any(value is None for value, _ in stack))
    if stack:
        raise Unparsed(f"#if of line {stack[-1][1]} does not close")
    return "\n".join(out), open_arm


def head_of(view, brace):
    """The text of the statement head a `{` at `brace` closes: from the last ; { } before it, where the semicolons of
    a `for (a; b; c)` are inside its parentheses and so not ends of a statement."""
    end = brace
    while end and view[end - 1].isspace():
        end -= 1
    at = end
    if end and view[end - 1] == ")":
        depth = 0
        for at in range(end - 1, -1, -1):
            depth += (view[at] == ")") - (view[at] == "(")
            if not depth:
                break
        else:
            raise Unparsed(f"a parenthesis before the brace of line {view.count(chr(10), 0, brace) + 1} does not open")
    start = max(view.rfind(c, 0, at) for c in ";{}") + 1
    return view[start:brace].strip()


def blocks(view):
    """Every brace block: (open, close, kind, depth-0 function name or None). Kinds: function, for, while, do (a real
    loop), once (do { } while (0)), if, else, switch, block, data."""
    found, stack = [], []
    for m in re.finditer(r"[{}]", view):
        if m[0] == "{":
            stmt = head_of(view, m.start())
            if not stack:
                name = re.search(r"(\w+)\s*\([^()]*(?:\([^()]*\)[^()]*)*\)\s*$", stmt)
                kind = "function" if name and not stmt.rstrip().endswith("=") else "data"
                stack.append([m.start(), kind, name[1] if kind == "function" else None])
            else:
                word = re.match(r"(?:else\s+)?(for|while|if|switch|do|else)\b", stmt)
                kind = word[1] if word else ("data" if stmt.endswith("=") or stack[-1][1] == "data" else "block")
                stack.append([m.start(), kind, None])
        else:
            if not stack:
                raise Unparsed(f"a closing brace without its opening (line {view.count(chr(10), 0, m.start()) + 1})")
            start, kind, name = stack.pop()
            if kind == "do" and re.match(r"\s*while\s*\(\s*0\s*\)", view[m.end():]):
                kind = "once"
            found.append((start, m.end(), kind, name))
    if stack:
        raise Unparsed(f"a brace of line {view.count(chr(10), 0, stack[-1][0]) + 1} does not close")
    return found


def statement(view, at, lower):
    """Start of the statement that holds `at` (after the last ; { } before it, not before `lower`)."""
    start = max(view.rfind(c, lower, at) for c in ";{}")
    return max(start + 1, lower)


def raw_count(text):
    """How often each writer's name stands in the text as a whole word: by plain search, not by the pattern the rows
    are found with (E8 compares the two)."""
    word = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"
    counts = Counter()
    for writer in WRITERS:
        at = text.find(writer)
        while at >= 0:
            end = at + len(writer)
            if (at == 0 or text[at - 1] not in word) and (end == len(text) or text[end] not in word):
                counts[writer] += 1
            at = text.find(writer, end)
    return counts


def scan(path, text):
    """One file -> (rows, errors, counts). A row: dict(file, line, function, writer, loops, conds, goto, first, part,
    identity, arm)."""
    errors, rows = [], []
    raw = raw_count(text)
    clean = blank(text)
    view, open_arm = pc_view(clean)
    found = blocks(view)
    line_of = lambda at: view.count("\n", 0, at) + 1
    seen = Counter()
    seen.update({w: 0 for w in WRITERS})
    commented = Counter(m[1] for m in NAME.finditer(text)) - Counter(m[1] for m in NAME.finditer(clean))
    hidden = Counter(m[1] for m in NAME.finditer(clean)) - Counter(m[1] for m in NAME.finditer(view))
    defines = [m for m in re.finditer(r"^[ \t]*#[ \t]*define\b.*(?:\\\n.*)*", clean, re.M) if NAME.search(m[0])]
    for m in defines:
        errors.append(f"{path}:{clean.count(chr(10), 0, m.start()) + 1}: E5 a writer named in a #define")
    declared = {}
    for m in NAME.finditer(view):
        writer, at = m[1], m.start()
        inside = sorted((b for b in found if b[0] < at < b[1]), key=lambda b: b[0])
        called = re.match(r"\s*\(", view[m.end():])
        if not inside or inside[0][2] != "function":
            if called and not inside:
                seen[writer + " declared"] += 1    # a prototype or the definition's own head
            else:
                errors.append(f"{path}:{line_of(at)}: E7 {writer} outside any function")
            continue
        if not called:
            errors.append(f"{path}:{line_of(at)}: E5 {writer} named without a call (its address taken)")
            continue
        function = inside[0]
        start = statement(view, at, function[0])
        head = view[start:at]
        loops = sum(b[2] in ("for", "while", "do") for b in inside)
        conds = sum(b[2] in ("if", "else", "switch") for b in inside)
        bare = re.match(r"\s*(?:else\s+)?(if|for|while|else)\b", head)
        if bare:
            loops += bare[1] in ("for", "while")
            conds += bare[1] in ("if", "else")
        back = any(re.search(r"\bgoto\s+" + label[1] + r"\s*;", view[at:function[1]])
                   for label in re.finditer(r"(?m)^\s*(\w+)\s*:(?!:)", view[function[0]:at]) if label[1] not in ("default",))
        depth, end = 0, m.end()
        for end in range(view.index("(", m.end()), len(view)):
            depth += (view[end] == "(") - (view[end] == ")")
            if not depth:
                break
        args = re.sub(r"\s+", " ", view[view.index("(", m.end()) + 1:end]).strip()
        first = args.split(",")[0].strip() if args else ""
        # the declaration: the statement before this one, and this one the call itself
        before = view[function[0] + 1:start]
        decl = re.search(r"PC_HOOK\s*\(\s*key_part\s*,\s*([^;]+?)\s*\)\s*;\s*$", before)
        part = None
        if decl:
            where = line_of(function[0] + 1 + decl.start())
            declared[function[0] + 1 + decl.start()] = True
            part = re.sub(r"\s+", " ", decl[1])
            direct = re.fullmatch(r"\s*(?:[\w\[\]\.\s\*>\-\(\)]*[^=!<>]=\s*)?(?:\(\s*[\w\s\*]+\)\s*)?", head)
            if writer in RECORD:
                errors.append(f"{path}:{where}: E2 a declaration before {writer} (a record's shadow is told by its record)")
            elif not direct or bare:
                errors.append(f"{path}:{where}: E1 the declaration's next statement is not the call of {writer} itself")
            elif re.fullmatch(r"(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*", part) and (loops or back):
                errors.append(f"{path}:{where}: E3 the number {part} cannot differ, and {writer} is called in a loop")
        if writer in RECORD:
            identity = "the record"
        elif part is not None:
            identity = f"declared: part {part}"
        else:
            identity = "withheld: no declaration"
        seen[writer] += 1
        rows.append(dict(file=path, line=line_of(at), function=function[3], writer=writer, loops=loops, conds=conds,
                         goto=back, first=first if writer in RECORD or writer == "Shadow_queue_at_ground" else "",
                         part=part, identity=identity, arm="either" if open_arm[line_of(at)] else "pc",
                         declared_at=line_of(function[0] + 1 + decl.start()) if decl else 0))
    for m in DECLARE.finditer(view):
        if m.start() not in declared:
            errors.append(f"{path}:{line_of(m.start())}: E2 a declaration with no call of a writer directly after it")
    appends = len(APPEND.findall(view))
    if path not in HOME and appends != INLINE.get(path, 0):
        errors.append(f"{path}: E6 {appends} append(s) to a queue outside the writers (known here: {INLINE.get(path, 0)})")
    for writer in WRITERS:
        listed = seen[writer] + seen[writer + " declared"] + commented[writer] + hidden[writer]
        wrong = sum(1 for e in errors if f" {writer} " in e and (" E5 " in e or " E7 " in e))
        if listed + wrong != raw[writer]:
            errors.append(f"{path}: E8 {writer}: {raw[writer]} in the text, {listed + wrong} accounted for")
    counts = dict(asm=len(re.findall(r"^\s*INCLUDE_ASM\s*\(", view, re.M)), appends=appends if path not in HOME else 0,
                  commented=sum(commented.values()), hidden=sum(hidden.values()),
                  declared=sum(v for k, v in seen.items() if k.endswith(" declared")))
    return rows, errors, counts


def files(root):
    return sorted([*root.glob("src/main/*.c"), *root.glob("src/ovl/*/*.c")])


def census(root=ROOT):
    rows, errors, totals = [], [], Counter()
    asm = {}
    paths = files(root)
    if len(paths) < 2:
        errors.append("E7 no game C found under src/main and src/ovl")
    for path in paths:
        name = str(path.relative_to(root))
        try:
            got, bad, counts = scan(name, path.read_text())
        except Unparsed as error:
            errors.append(f"{name}: E7 not parsed: {error}")
            continue
        rows += got
        errors += bad
        totals.update(counts)
        if counts["asm"]:
            asm[name] = counts["asm"]
    places = Counter((Path(r["file"]).name, r["declared_at"]) for r in rows if r["part"] is not None)
    by_place = {}
    for r in rows:
        if r["part"] is not None:
            key = (Path(r["file"]).name, r["declared_at"])
            if key in by_place and by_place[key] != r["file"] or places[key] > 1:
                errors.append(f"{r['file']}:{r['declared_at']}: E4 a second declaration with this file name and line")
            by_place[key] = r["file"]
    squares = sum(len(re.findall(r"\bEffect_draw_queued_squares\s*\(", blank(p.read_text())))
                  for p in paths if p.name != "model_tables.c")
    return rows, sorted(set(errors)), totals, asm, squares


def per_pass(row):
    if row["loops"] or row["goto"]:
        return "several (in a loop)" if row["loops"] else "several (a goto loop)"
    return "one a call"


def render(rows, totals, asm, squares):
    out = ["# Every place that queues a shadow, a sprite or a line (N9)", "",
           "Made by `tools/pc/elemcensus.py --write`; do not edit. `--check` (tests/test_elemcensus.py) fails when it is",
           "not the tree's. What the columns mean and what the tool cannot see: the tool's own text; the rule:",
           "[interpolation.md](interpolation.md), \"N9 as built\".", "",
           "- **Owner.** A record shadow's owner is the record it is called with (the column \"record\"). Every other",
           "  element's owner is the record the pool walk is stepping when the call runs (`key_step`); outside a step",
           "  there is none and the element gets no key (`no_step_owner`).",
           "- **A pass.** \"one a call\": the call is in no loop of its function. How often the function runs for one owner",
           "  in a pass is not read here: the store checks it as the game runs (twice the same owner, place and number in",
           "  a pass: no key from that place for the rest of the run; a record with two shadows: none until its slot is",
           "  taken anew).",
           "- **Order.** \"fixed\": no `if`, `switch` or loop of its function around the call; else \"conditional\" (the",
           "  elements around it change places from pass to pass, which is why a count is never an identity).",
           "- **Identity.** \"the record\"; \"declared: part n\" (the line before the call says `PC_HOOK(key_part, n);`);",
           "  \"withheld: no declaration\" (drawn as the original draws it, counted `no_identity`).", ""]
    by = Counter((r["writer"], r["identity"].split(":")[0]) for r in rows)
    out += ["## Totals", "", "| Writer | Kind | Calls | The record | Declared | Withheld | In a loop | Conditional |",
            "|---|---|---|---|---|---|---|---|"]
    for writer in WRITERS:
        mine = [r for r in rows if r["writer"] == writer]
        out.append(f"| `{writer}` | {KIND[writer]} | {len(mine)} | {by[writer, 'the record']} | {by[writer, 'declared']} | "
                   f"{by[writer, 'withheld']} | {sum(1 for r in mine if r['loops'] or r['goto'])} | "
                   f"{sum(1 for r in mine if r['conds'])} |")
    out += ["", f"All: {len(rows)} calls in {len({r['file'] for r in rows})} files. Appends to the sprite queue outside "
            f"the writers: {totals['appends']} (the two known overlay files; no record, no key: `no_record`). Calls of "
            f"`Effect_draw_queued_squares` outside its own file: {squares} (the square kind is never drawn; its switch is "
            "off). Writer names in comments: "
            f"{totals['commented']}; in arms the PC build does not compile: {totals['hidden']}; prototypes and "
            f"definitions: {totals['declared']}. Functions still `INCLUDE_ASM` in the files read (not seen by this "
            f"tool): {sum(asm.values())} in {len(asm)} files.", ""]
    for title, pick in (("Sprites, lines and shadows at a position", PLACED), ("Shadows of a record", RECORD)):
        out += [f"## {title}", "", "| Place | Function | Writer | Record or position | A pass | Order | Identity |",
                "|---|---|---|---|---|---|---|"]
        for r in sorted((r for r in rows if r["writer"] in pick), key=lambda r: (r["file"], r["line"])):
            first = "`" + r["first"].replace("|", "\\|") + "`" if r["first"] else ""
            arm = " (an arm the tool could not decide)" if r["arm"] == "either" else ""
            out.append(f"| {r['file'].removeprefix('src/')}:{r['line']}{arm} | `{r['function']}` | "
                       f"`{r['writer'].replace('Effect_take_', '').replace('Shadow_queue_', '')}` | {first} | {per_pass(r)} | "
                       f"{'conditional' if r['conds'] or r['loops'] or r['goto'] else 'fixed'} | {r['identity']} |")
        out.append("")
    return "\n".join(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="the default: E lines, and the table must be the tree's")
    mode.add_argument("--write", action="store_true", help=f"write {DOC}")
    ap.add_argument("--root", type=Path, default=ROOT)
    a = ap.parse_args(argv)
    rows, errors, totals, asm, squares = census(a.root)
    for error in errors:
        print("elemcensus:", error)
    text = render(rows, totals, asm, squares)
    doc = a.root / DOC
    if a.write:
        doc.write_text(text)
    elif not doc.is_file() or doc.read_text() != text:
        errors.append("stale")
        print(f"elemcensus: {DOC} is not this tree's table: run tools/pc/elemcensus.py --write")
    by = Counter(r["identity"].split(":")[0] for r in rows)
    print(f"elemcensus: {len(rows)} calls in {len({r['file'] for r in rows})} files: the record {by['the record']}, "
          f"declared {by['declared']}, withheld {by['withheld']}; inline appends {totals['appends']}; "
          f"square drawer calls {squares}; {'FAIL' if errors else 'ok'} ({len(errors)} finding(s))")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
