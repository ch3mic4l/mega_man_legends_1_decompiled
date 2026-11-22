#!/usr/bin/env python3
"""Token merge of a conflicted text file whose hunks differ only by default names against real names (m7-automerge2).

    tokenmerge.py [--root DIR] [--path FILE] BASE OURS THEIRS OUT

The last resolver step of tools/orch/mergetip.sh's fall-through (after tools/orch/renamemerge.py refused): name lists such as
tools/pc/configure_pc.py and prose such as docs/playthrough/*.md, where one lane named a function the other lane's line
still cites by its default name. `git merge-file` merges the three texts; every conflict hunk must then have two sides of
the same number of lines, each line pair splitting (into word and non-word runs) into the same number of tokens, and every
differing token pair must be a default name (`func_`/`D_`/`jtbl_` + 8 hex digits, also after a prefix ending in `_`, such
as `st05_` or `functest_st05_`) on one side against a real name with the same prefix on the other, the real name (the
prefix taken off) being defined at that address in one unit's `config/symbols.us.*.txt` file of the merged tree under DIR
(default: the current directory). The unit (m7-automerge2fix): the longest known unit name in the prefix (`functest_shl_02_`
-> shl_02, `functest_st05_` -> st05); with no prefix, the unit of the conflicted FILE (`--path`, the one known unit name its
path names, such as src/ovl/st05/...). Never any other unit's file: a prefix naming no unit or two, a bare name in a file
with no unit (prose such as docs/playthrough/*.md), or a name defined at that address only in another unit refuse. The real
name is taken. Two real names, two default names, a real name at another address (or nowhere), unequal line or token
counts, or any other difference refuse the whole file; so do a symbols file that still holds a conflict marker, an input
holding a line that looks like a conflict marker, and an input holding a carriage return or bytes that are not UTF-8
(m7-automerge2fix: the stages are read, merged and written as bytes, so every unchanged line stays byte-identical).

exit 0: OUT holds the merged text; 1: refused (the reason on stdout, nothing written); 2: usage or a git failure.
"""
import argparse
import re
import subprocess
import sys
import tempfile
from collections import defaultdict
from pathlib import Path

TOK = re.compile(r"\w+|\W+")
DEFAULT = re.compile(r"^(\w*?)(?:func|D|jtbl)_([0-9A-Fa-f]{8})$")
ENTRY = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")
SYMFILE = re.compile(r"^symbols\.us\.(?:ovl\.)?(\w+?)(?:\.psyq)?\.txt$")
MARK = re.compile(r"^(<{7}|={7}|>{7}|\|{7})( |$)")


class Refused(Exception):
    pass


def symbols(root):
    """{unit: {name: {address, ...}}} of every config/symbols.us.*.txt under ROOT (every unit with a file, empty or not)."""
    out = defaultdict(lambda: defaultdict(set))
    for f in sorted((Path(root) / "config").glob("symbols.us.*.txt")):
        m = SYMFILE.match(f.name)
        if not m:
            continue
        out[m[1]]
        for line in f.read_text().splitlines():
            if MARK.match(line):
                raise Refused(f"{f.name} still holds a conflict marker")
            e = ENTRY.match(line)
            if e:
                out[m[1]][e[1]].add(int(e[2], 16))
    return out


def units_in(text, syms):
    """The known unit names TEXT names, each the longest known unit at its place (`shl_02`, never `02`), bounded by
    anything but a letter or digit (`functest_st05_` names st05)."""
    names = sorted(syms, key=len, reverse=True)
    if not names:
        return set()
    pat = re.compile(r"(?<![A-Za-z0-9])(?:" + "|".join(map(re.escape, names)) + r")(?![A-Za-z0-9])")
    return set(pat.findall(text))


def unit_of(syms, prefix, path):
    """The one unit whose symbols file decides a default name of PREFIX in the file PATH, or Refused."""
    where, found = (f"prefix {prefix!r}", units_in(prefix, syms)) if prefix else (f"file {path!r}", units_in(path or "", syms))
    if len(found) != 1:
        raise Refused(f"{where} names {'no known unit' if not found else 'units ' + ', '.join(sorted(found))}:"
                      " a default name is checked only in its own unit's symbols file")
    return found.pop()


def defined(syms, unit, name, addr):
    """True when NAME is defined at ADDR in UNIT's symbols file (never another unit's)."""
    return addr in syms[unit].get(name, ())


def pick(a, b, syms, path=None):
    """The token of the pair to keep, or Refused."""
    if a == b:
        return a
    for d, r in ((a, b), (b, a)):
        m = DEFAULT.match(d)
        if not m or (m[1] and not m[1].endswith("_")):
            continue
        prefix, addr = m[1], int(m[2], 16)
        if DEFAULT.match(r) or not r.startswith(prefix) or not r[len(prefix):] or not re.match(r"[A-Za-z_]", r[len(prefix):]):
            raise Refused(f"{a!r} vs {b!r}: not a default name against a real name with the same prefix")
        unit = unit_of(syms, prefix, path)
        if not defined(syms, unit, r[len(prefix):], addr):
            raise Refused(f"{r[len(prefix):]!r} is not defined at 0x{addr:08X} in {unit}'s merged symbols file")
        return r
    raise Refused(f"{a!r} vs {b!r}: neither is a default name")


def lines(text):
    """TEXT's lines, each with its newline: split at "\n" only (str.splitlines also splits at form feeds and others)."""
    return re.findall(r"[^\n]*\n|[^\n]+$", text)


def hunks(text):
    """[(kind, lines)]: ("same", lines) or ("conflict", (ours lines, theirs lines)) of a `git merge-file` result."""
    out, state, o, t = [], None, [], []
    for line in lines(text):
        if state is None and line.startswith("<<<<<<< "):
            state, o, t = "o", [], []
        elif state == "o" and line.rstrip("\n") == "=======":
            state = "t"
        elif state == "t" and line.startswith(">>>>>>> "):
            out.append(("conflict", (o, t)))
            state = None
        elif state == "o":
            o.append(line)
        elif state == "t":
            t.append(line)
        else:
            out.append(("same", [line]))
    if state is not None:
        raise Refused("an unterminated conflict hunk")
    return out


def decode(name, data):
    """DATA (bytes) as text, or Refused: a carriage return or bytes that are not UTF-8 refuse before any conversion."""
    if isinstance(data, str):
        data = data.encode()
    if b"\r" in data:
        raise Refused(f"{name} holds a carriage return (line endings are never normalised)")
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        raise Refused(f"{name} is not UTF-8") from None


def merge(base, ours, theirs, syms, path=None):
    """The merged text (str), or Refused. The stages are bytes (or str): written and merged as bytes, never converted."""
    texts = {}
    for name, data in (("BASE", base), ("OURS", ours), ("THEIRS", theirs)):
        texts[name] = decode(name, data)
        if any(MARK.match(x) for x in lines(texts[name])):
            raise Refused(f"{name} holds a line that looks like a conflict marker")
    with tempfile.TemporaryDirectory() as d:
        paths = []
        for name in ("OURS", "BASE", "THEIRS"):
            p = Path(d) / name.lower()
            p.write_bytes(texts[name].encode())
            paths.append(str(p))
        r = subprocess.run(["git", "merge-file", "-p", "-L", "ours", "-L", "base", "-L", "theirs", *paths],
                           capture_output=True)
    if r.returncode < 0 or r.returncode > 127:
        print(f"tokenmerge: git merge-file failed: {r.stderr.decode(errors='replace').strip()}")
        sys.exit(2)
    out, n = [], 0
    for kind, body in hunks(decode("the git merge-file result", r.stdout)):
        if kind == "same":
            out += body
            continue
        n += 1
        o, t = body
        if len(o) != len(t):
            raise Refused(f"hunk {n}: {len(o)} lines against {len(t)}")
        for x, y in zip(o, t):
            tx, ty = TOK.findall(x), TOK.findall(y)
            if len(tx) != len(ty):
                raise Refused(f"hunk {n}: token counts differ in {x.rstrip()!r}")
            out.append("".join(pick(a, b, syms, path) for a, b in zip(tx, ty)))
    if not n:
        raise Refused("no conflict hunk")
    return "".join(out), n


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--root", default=".")
    ap.add_argument("--path", default=None, help="the conflicted file's path in the tree (its unit decides bare names)")
    ap.add_argument("files", nargs=4, metavar="BASE OURS THEIRS OUT")
    a = ap.parse_args(argv)
    base, ours, theirs = (Path(p).read_bytes() for p in a.files[:3])
    try:
        text, n = merge(base, ours, theirs, symbols(a.root), a.path)
    except Refused as e:
        print(f"tokenmerge: refused: {e}")
        return 1
    Path(a.files[3]).write_bytes(text.encode())
    print(f"tokenmerge: {n} hunk(s) merged, real names over default names")
    return 0


if __name__ == "__main__":
    sys.exit(main())
