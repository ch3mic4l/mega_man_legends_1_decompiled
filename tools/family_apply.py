#!/usr/bin/env python3
"""Apply a family's MATCHING member to its ASM copies (docs/commands.md, m7-families1).

    tools/family_apply.py FUNC [--source UNIT:NAME] [--only UNIT:NAME,...] [--skip UNITS] [--write] [--list]

FUNC is any member of a family of `tools/families.py` (`NAME` or `UNIT:NAME`). The source is the family's MATCHING member (the first one, named
members before `func_` ones; `--source UNIT:NAME` picks another). Each ASM copy (not FUNCTIONAL) is rewritten in place:

* the source's C definition with the comment block right above it is copied over the copy's `INCLUDE_ASM` line;
* the symbols are renamed **by position**: the symbol sequence of the source's asm against the copy's (`families.py`'s `syms`), every whole-word
  occurrence in the copied text (a symbol the source uses that the sequence does not list is reported, the copy keeps the source's spelling);
* the copy keeps its own function name (`func_ADDR`); a named source is renamed afterwards with `tools/rename.py func` (family form);
* a one-line sentence at the end of the comment says whose copy it is;
* the declarations the copy needs (one per renamed symbol, taken from the source's translation unit: its file and the headers it includes, a
  column-0 `extern T x[...];` or prototype line) and that the copy's translation unit does not declare yet are added, to the unit's
  `include/ovl/<unit>_decls.h` when the copy's file includes it, else just above the copy. A symbol the copy's unit declares with another
  type is reported (`TYPE`): the copy then needs a hand-made decision (adapt the body, or the declaration).

Without `--write` nothing is changed and the plan is printed. It never builds and never commits: build, `tools/diff.py` each copy and `make check`
before a commit. `--list` prints the family (members, states, shapes) only. Exit 0 done / planned, 1 something to look at (a warning), 2 usage error.
The output holds names and counts only (docs/legal.md). Run it as `.venv/bin/python tools/family_apply.py ...`."""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import families  # noqa: E402
import xdeclcheck  # noqa: E402

INCLUDE = re.compile(r'^#include\s+"([^"]+)"', re.M)
SYMBOL_LIKE = re.compile(r"\b(?:D_[0-9A-Fa-f]{8}|func_[0-9A-Fa-f]{8}|jtbl_\w+)\b")


def read_unit_file(unit: str, stem: str, root: Path = ROOT) -> Path:
    return root / "src/ovl" / unit / f"{stem}.c"


def find_definition(text: str, name: str):
    """(start, end) of `name`'s C definition in `text`, from the comment block right above it (if any) to the closing `}` at column 0; None if absent."""
    m = re.search(r"^(?!static\b)[A-Za-z_][^;{}\n=]*?\b%s\s*\([^;{}]*\)\s*\{\n" % re.escape(name), text, re.M)
    if not m:
        return None
    end = text.find("\n}\n", m.end() - 1)
    if end < 0:
        return None
    start = m.start()
    pre = text[:start]
    if pre.endswith("*/\n"):
        c = pre.rfind("/*", 0, len(pre) - 2)
        if c >= 0 and (c == 0 or pre[c - 1] == "\n"):
            start = c
    return start, end + 3


def collect_text(path: Path, root: Path = ROOT, seen=None) -> str:
    """The file's text and, recursively, the text of the repository headers it includes (not the system ones)."""
    seen = set() if seen is None else seen
    if path in seen or not path.is_file():
        return ""
    seen.add(path)
    text = path.read_text(errors="replace")
    out = [text]
    for inc in INCLUDE.findall(text):
        for base in (root / "include", path.parent):
            if (base / inc).is_file():
                out.append(collect_text(base / inc, root, seen))
                break
    return "\n".join(out)


def collect_pieces(path: Path, root: Path = ROOT, seen=None, limit=None) -> list:
    """[(path, text)] of the file and the repository headers it includes, recursively; `limit`: only the includes in the file's first `limit` characters."""
    seen = set() if seen is None else seen
    if path in seen or not path.is_file():
        return []
    seen.add(path)
    text = path.read_text(errors="replace")
    out = [(path, text)]
    for inc in INCLUDE.findall(text if limit is None else text[:limit]):
        for base in (root / "include", path.parent):
            if (base / inc).is_file():
                out += collect_pieces(base / inc, root, seen)
                break
    return out


def sym_forms(text: str, sym: str) -> list:
    """The declaration forms (xdeclcheck's) of `sym` in `text`, one declarator at a time (xdeclcheck reads only the last name of a declarator list)."""
    out = []
    for ln in decl_lines(text, sym):
        out += [f for n, f in xdeclcheck.decls(ln + "\n") if n == sym]
    return out


def decl_lines(text: str, sym: str) -> list:
    """Column-0 declaration lines of `sym` (`extern T x[...];`, also one declarator of `extern T a[], b[], c;`, or a prototype ending in `;`) in `text`."""
    out = []
    one = re.compile(r"^(?:extern\s+)?[A-Za-z_][^;(){}=]*?\b%s\b\s*(?:\[[^\]]*\]\s*)*(?:\([^;{}]*\))?;[^\n]*$" % re.escape(sym), re.M)
    for m in one.finditer(text):
        head, tail = m.group(0).split(sym, 1)
        if "(" not in head and ("(" in tail.split(";")[0] or "," not in tail.split(";")[0]) and "," not in head:
            out.append(m.group(0))
    multi = re.compile(r"^(extern\s+)([A-Za-z_][\w ]*?[\w\* ])\s*((?:\*?\w+(?:\[[^\]]*\])*\s*,\s*)+\*?\w+(?:\[[^\]]*\])*)\s*;", re.M)
    for m in multi.finditer(text):
        for d in (x.strip() for x in m.group(3).split(",")):
            if re.match(r"\*?%s\b" % re.escape(sym), d):
                out.append(f"extern {m.group(2).strip()} {d};")
    return out


# A struct/union typedef is one line (`typedef struct { ... } T;`) or a block whose body lines are indented (or `#` lines) up to a `}` at column 0: a body
# that may start anywhere would let a one-line typedef run on to the next `\n} Name;`, through the prototypes and functions between (m7-families13).
TYPE_BLOCK = re.compile(
    r"(?P<doc>(?:/\*(?:(?!\*/).)*\*/\n)?)(?P<body>typedef\s+(?:struct|union)[ \t]*\w*[ \t]*(?:\{[^\n]*\}[ \t]*(?P<oname>\w+);[^\n]*\n"
    r"|\{[^\n]*\n(?:(?:[ \t#][^\n]*)?\n)*?\}[ \t]*(?P<name>\w+);[^\n]*\n)(?:(?:PS1_LAYOUT|NATIVE_ONLY)\(\w+[^\n]*\n)*"
    r"|typedef\s+[^;{}]*?\(?\*?\s*(?P<fname>\w+)\)?\s*(?:\([^;{}]*\))?;\n)", re.S)


def type_blocks(text: str) -> dict:
    """{type name: block text} of the file-scope typedefs of `text` (a struct/union typedef with the comment above it and its PS1_LAYOUT / NATIVE_ONLY lines,
    or a one-line typedef)."""
    out = {}
    for m in TYPE_BLOCK.finditer(text):
        out.setdefault(m.group("name") or m.group("oname") or m.group("fname"), m.group(0))
    return out


MACRO = re.compile(r"(?P<doc>(?:/\*(?:(?!\*/).)*\*/\n)?)#define[ \t]+(?P<name>\w+)(?:[^\n]*\\\n)*[^\n]*\n", re.S)


def macro_blocks(text: str) -> dict:
    """{macro name: block text} of the `#define`s of `text` (continuation lines included, the comment right above too)."""
    return {m.group("name"): m.group(0) for m in MACRO.finditer(text)}


def rename_text(text: str, mapping: dict) -> str:
    if not mapping:
        return text
    pat = re.compile(r"\b(" + "|".join(sorted(map(re.escape, mapping), key=len, reverse=True)) + r")\b")
    return pat.sub(lambda m: mapping[m.group(1)], text)


_NAMES = {}
STALE = re.compile(r"^(?:func|D)_[0-9A-Fa-f]{8}$")


def current_name(unit: str, sym: str, root: Path = ROOT) -> str:
    """The name the C uses now for `sym` as the asm spells it: a `func_ADDR` / `D_ADDR` that a symbols file has renamed (the unit's own file, then main's)
    comes back under its new name; any other name is returned as it is."""
    if not STALE.match(sym):
        return sym
    key = (str(root), unit)
    if key not in _NAMES:
        import symfile
        by_addr = {}
        files = [root / "config" / f"symbols.us.main.txt"] + ([root / "config" / f"symbols.us.ovl.{unit}.txt"] if unit not in ("main", "logo") else [])
        for f in files:                                   # the unit's own file last: it wins on a shared address
            if f.is_file():
                for name, (addr, _) in symfile.parse(f.read_text()).items():
                    by_addr[addr] = name
        _NAMES[key] = by_addr
    return _NAMES[key].get(int(sym.split("_")[1], 16), sym)


def position_map(src_syms: list, tgt_syms: list) -> dict:
    out = {}
    for a, b in zip(src_syms, tgt_syms):
        out[a] = b
    return out


def pick_source(members, requested=None):
    c = [m for m in members if m["state"] == "MATCHING"]
    if requested:
        u, n = requested.split(":")
        c = [m for m in c if m["unit"] == u and m["name"] == n]
        if not c:
            raise SystemExit(f"family_apply: {requested} is not a MATCHING member of the family")
    c.sort(key=lambda m: (m["name"].startswith("func_"), m["unit"] == "st03"))
    return c[0] if c else None


def plan_copy(src, tgt, src_text_unit: str, root: Path = ROOT) -> dict:
    """The new text of the copy's file and the report lines. Pure over the files on disk."""
    warns = []
    sfile = read_unit_file(src["unit"], src["file"], root)
    stext = sfile.read_text()
    span = find_definition(stext, src["name"])
    if not span:
        raise SystemExit(f"family_apply: the definition of {src['unit']}:{src['name']} is not in {sfile}")
    body = stext[span[0]:span[1]]
    ssyms = [current_name(src["unit"], x, root) for x in src["syms"]]
    tsyms = [current_name(tgt["unit"], x, root) for x in tgt["syms"]]
    mapping = position_map(ssyms, tsyms)
    mapping[current_name(src["unit"], src["name"], root)] = tgt["name"]
    mapping[src["name"]] = tgt["name"]
    full = dict(mapping)                                  # includes the symbols both spell the same: their declarations are checked too
    mapping = {a: b for a, b in mapping.items() if a != b}
    allmacros = macro_blocks(stext)
    mblocks = {n: b for n, b in allmacros.items() if re.search(r"\b%s\b" % re.escape(n), body)}
    while True:                                           # a macro used only inside another copied macro comes along: to a fixed point
        text = re.sub(r"/\*.*?\*/", "", "".join(mblocks.values()), flags=re.S)
        more = {n: b for n, b in allmacros.items() if n not in mblocks and re.search(r"\b%s\b" % re.escape(n), text)}
        if not more:
            break
        mblocks.update(more)
    code = re.sub(r"/\*.*?\*/", "", body + "".join(mblocks.values()), flags=re.S)           # a symbol named only in a comment is not a reference; the macros the body uses count
    for s in sorted(set(SYMBOL_LIKE.findall(code)) - set(ssyms) - set(src["syms"]) - {src["name"]}):
        warns.append(f"UNMAPPED {s}: the source names it but its asm sequence does not")
    new = rename_text(body, mapping)
    tfile = read_unit_file(tgt["unit"], tgt["file"], root)
    ttext = tfile.read_text()
    line = re.search(r'^INCLUDE_ASM\("[^"]*",\s*%s\);\n?' % re.escape(tgt["name"]), ttext, re.M)
    others = []
    if line and tgt.get("state") == "FUNCTIONAL":
        # a FUNCTIONAL copy: the whole `#ifdef NON_MATCHING ... #else INCLUDE_ASM #endif` block is replaced (the PC-only C goes with it)
        blk = re.search(r'^#ifdef NON_MATCHING\n(?:(?!#endif|#ifdef)(?s:.))*?^#else\n%s#endif\n?' % re.escape(line.group(0)), ttext, re.M)
        if not blk:
            raise SystemExit(f"family_apply: {tgt['unit']}:{tgt['name']}: no plain NON_MATCHING block around its INCLUDE_ASM")
        others = [n for n in re.findall(r"^\w[\w\s\*]*?\b(\w+)\([^;{]*\)\s*\{", blk.group(0), re.M) if n != tgt["name"]]
        line = blk
    if not line:
        raise SystemExit(f"family_apply: no INCLUDE_ASM line for {tgt['name']} in {tfile}")
    for n in others:
        warns.append(f"BLOCK {n}: the FUNCTIONAL block defines another function, which the replacement would drop")
    note = f"The same function as {src['unit']}'s {src['name']} (identical asm: tools/families.py)."
    if new.startswith("/*"):
        i = new.index("*/")
        new = new[:i].rstrip() + "\n * " + note + " " + new[i:]
    else:
        new = f"/* {note} */\n" + new
    # declarations: what the source's unit declares for each renamed symbol, unless the copy's unit does already
    spieces = collect_pieces(sfile, root)
    ssrc = "\n".join(t for _, t in spieces)
    # what the copy's unit declares *above* the copy (a declaration further down the file is no use to it): the headers whole, the file up to the line
    tsrc = "\n".join(t if pp != tfile else t[:line.start()] for pp, t in collect_pieces(tfile, root, limit=line.start()))
    tclean = tsrc
    add, incs, remove = [], [], []
    # types the source's own file defines (not a header) and the body uses, unless the copy's unit has the name already
    types, macros = [], []
    for name, block in mblocks.items():
        if not re.search(r"\b%s\b" % re.escape(name), tsrc):
            macros.append((name, rename_text(block, mapping)))      # the macro's symbols are renamed like the body's, and declared below
    uses = body + "".join(b for _, b in mblocks.items() if b)
    reach = new + "".join(b for _, b in macros)                     # the text that must see each declaration: the body and the macros copied with it
    for name, block in type_blocks(stext).items():
        if re.search(r"\b%s\b" % re.escape(name), uses) and not re.search(r"\b%s\b" % re.escape(name), tsrc.replace(line.group(0), "")):
            if re.search(r"^\}\s*%s;" % re.escape(name), ttext[line.end():], re.M):       # the copy's file defines it below the copy: two definitions would clash
                warns.append(f"TYPE {name}: the unit defines it below the copy (move that definition above the copy or drop it, then check the sibling functions that use it)")
            types.append((name, block))
    for s, t in full.items():
        if s in (src["name"], current_name(src["unit"], src["name"], root)) or not re.search(r"\b%s\b" % re.escape(t), reach):
            continue
        origin, lines = next(((pp, decl_lines(tt, s)) for pp, tt in spieces if decl_lines(tt, s)), (None, []))
        if not lines:
            warns.append(f"NODECL {s}: no declaration line found in the source's unit")
            continue
        want = rename_text(lines[0], {s: t})
        theirs = sym_forms(tclean, t)
        if not theirs:
            # a declaration further down the copy's own file: move it above the copy (one declaration per name), if it is a line of its own
            tail = ttext[line.end():]
            later = [ln for ln in decl_lines(tail, t) if re.search(r"^%s\n" % re.escape(ln), tail, re.M)]
            if later:
                mine = sym_forms(ssrc, s)
                forms = [f for ln in later for f in sym_forms(ln + "\n", t)]
                if mine and forms and not any(xdeclcheck.compatible(f, g) for f in mine for g in forms):
                    warns.append(f"TYPE {t}: the unit declares {xdeclcheck.show(t, forms[0])} below the copy, the source {xdeclcheck.show(t, mine[0])}")
                elif later[0] not in add:
                    add.append(later[0])
                    remove.append(later[0])
                continue
        if theirs:
            mine = sym_forms(ssrc, s)
            if mine and not any(xdeclcheck.compatible(f, g) for f in mine for g in theirs):
                warns.append(f"TYPE {t}: the unit declares {xdeclcheck.show(t, theirs[0])}, the source {xdeclcheck.show(t, mine[0])}")
            continue
        if s == t and origin.is_relative_to(root / "include") and not origin.name.endswith("_decls.h") and origin.parent == root / "include":
            inc = origin.name                           # a shared header declares it: include that, as the source does
            if inc not in incs:
                incs.append(inc)
        elif want not in add:
            add.append(want)
    hdr = root / "include/ovl" / f"{tgt['unit']}_decls.h"
    in_header = hdr.is_file() and f"ovl/{tgt['unit']}_decls.h" in ttext
    return {"body": new, "line": line, "ttext": ttext, "tfile": tfile, "add": add, "incs": incs, "types": types, "macros": macros, "hdr": hdr if in_header else None, "remove": remove, "warns": warns}


def write_copy(p: dict):
    ttext = p["ttext"]
    new = p["body"].rstrip("\n") + "\n"
    if p["add"] and not p["hdr"]:
        new = "\n".join(p["add"]) + "\n" + new
    if p["macros"]:
        new = "".join(b.rstrip("\n") + "\n" for _, b in p["macros"]) + new
    if p["types"]:
        new = "".join(b.rstrip("\n") + "\n" for _, b in p["types"]) + new
    tail = ttext[p["line"].end():]
    for ln in p.get("remove", []):                        # a declaration that moved above the copy leaves its old place
        tail = re.sub(r"^%s\n" % re.escape(ln), "", tail, count=1, flags=re.M)
    ttext = ttext[:p["line"].start()] + new + tail
    if p["incs"]:
        last = [m for m in re.finditer(r'^#include\s+"[^"]+"\n', ttext, re.M) if m.end() <= p["line"].start()][-1]
        ttext = ttext[:last.end()] + "".join(f'#include "{i}"\n' for i in p["incs"]) + ttext[last.end():]
    p["tfile"].write_text(ttext)
    if p["add"] and p["hdr"]:
        h = p["hdr"].read_text()
        i = h.rindex("#endif")
        p["hdr"].write_text(h[:i].rstrip("\n") + "\n" + "\n".join(p["add"]) + "\n\n" + h[i:])


def load_family(func: str):
    import dupes
    blobs, _ = dupes.gather_blobs("us")
    funcs = dupes.build_functions(blobs)
    unit, _, name = func.rpartition(":")
    fams = [families.classify(f) for f in families.build_families(funcs, families.scan_sources(ROOT), ROOT, names=families.unit_names(ROOT))]
    hit = [f for f in fams if any(m["name"] == name and (not unit or m["unit"] == unit) for m in f["members"])]
    if len(hit) != 1:
        raise SystemExit(f"family_apply: {func}: {len(hit)} families (use UNIT:NAME)" if hit else f"family_apply: {func} is in no family")
    return hit[0]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("func")
    ap.add_argument("--source", help="UNIT:NAME of the MATCHING member to copy (default: the first, a named one before a func_ one)")
    ap.add_argument("--only", default="", help="comma-separated UNIT:NAME copies to do (default: every ASM copy)")
    ap.add_argument("--skip", default="st03", help="comma-separated units whose copies are left alone (default st03: the stage-3 files are another lane's)")
    ap.add_argument("--functional", action="store_true", help="also replace the FUNCTIONAL copies (their whole NON_MATCHING block)")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args(argv)
    fam = load_family(a.func)
    print(f"family {fam['size']} B, {len(fam['members'])} members, cls {fam['cls']}, shape_ok {fam['shape_ok']}, verbatim {fam['verbatim']}")
    for m in fam["members"]:
        print(f"  {m['unit']}:{m['name']} {m['state']} {m['file']}")
    if a.list:
        return 0
    if not fam["shape_ok"]:
        print("family_apply: the members' symbol shapes differ", file=sys.stderr)
        return 2
    src = pick_source(fam["members"], a.source)
    if not src:
        print("family_apply: no MATCHING member (convert one first)", file=sys.stderr)
        return 2
    only = {x for x in a.only.split(",") if x}
    skip = {x for x in a.skip.split(",") if x}
    bad = 0
    done = []
    print(f"source {src['unit']}:{src['name']} ({src['file']}.c)")
    for t in fam["targets"] + ([m for m in fam["members"] if m["state"] == "FUNCTIONAL"] if a.functional else []):
        if (only and f"{t['unit']}:{t['name']}" not in only) or t["unit"] in skip:
            continue
        p = plan_copy(src, t, src["unit"])
        print(f"{t['unit']}:{t['name']} ({t['file']}.c): +{len(p['add'])} declaration(s) " + ("in " + p["hdr"].name if p["hdr"] else "above it") + "".join(f"\n    {w}" for w in p["warns"]))
        for d in p["add"]:
            print(f"    + {d}")
        for i in p["incs"]:
            print(f'    + #include "{i}"')
        for mn, _ in p["macros"]:
            print(f"    + macro {mn}")
        for ty, _ in p["types"]:
            print(f"    + type {ty}")
        bad |= bool(p["warns"])
        done.append(t["unit"])
        if a.write:
            write_copy(p)
    print(f"MESSAGE: [stage] family {fam['size']} B x {len(done)}: {src['unit']}:{src['name']} -> {' '.join(done)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
