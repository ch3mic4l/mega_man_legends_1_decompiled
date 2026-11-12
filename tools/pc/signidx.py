#!/usr/bin/env python3
"""Report (never fail on) the unsigned-index class of PC bugs: a signed term converted into an unsigned (u32) sum that
then indexes an array.

    .venv/bin/python tools/pc/signidx.py [-j N] [C_FILE ...]

On the PS1 an index such as `t * 16 + fx->f0D * 4` with `u32 t` and a negative `s8 f0D` wraps on 32 bits and lands just
before the table; on the 64-bit PC the u32 index is zero-extended and the read lands 4 GB away (P-S6.2, st1a
`func_8012A118`, docs/pc-playthrough.md). Host gcc's `-Wsign-conversion` (with `make pc-check`'s flags, from
tools/pc/pc_check.py) warns at each signed-to-unsigned conversion; this tool keeps those whose column lies inside a
`[...]` subscript on its line (rule `index`), or that assign into a variable (`u32 i = s % 6;`) which a subscript names
within the next 80 lines of the same function (rule `var`), and prints them as `signidx: FILE:LINE:COL: RULE: TEXT`. The last line is
`signidx: N sites in M files (report only)`. Each site is triaged by hand: can the signed term be negative in play?
The class sweep and its verdicts are in docs/pc-playthrough.md ("P-S6.2 class sweep").

Limits: pointer arithmetic outside `[]` (`p + u`) and an explicit `(u32)` cast (gcc does not warn about it) are not
seen, nor is a u32 index whose signed source is more than one assignment away; a `[` or `]` inside a string or comment on the line can misplace the
column. Exit 0 always (a report, `make pc-check` prints it), 2 on a setup error (gcc missing, or gcc failing on a file:
the report would be partial, so it is not printed).
"""
import argparse
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pc_check  # noqa: E402

WARN = re.compile(r"^(?P<file>[^\s:][^:]*):(?P<line>\d+):(?P<col>\d+): warning: (?P<msg>.*)\[-Wsign-conversion\]$")
TO_U32 = re.compile(r"conversion to '(?:u32|unsigned int)'")
QUOTES = str.maketrans("\u2018\u2019", "''")
FLAGS = ["-m64", "-std=gnu17", "-fsyntax-only", *pc_check.BASE_DEFS, "-Wsign-conversion"]


def in_subscript(text, col):
    """True when 1-based column `col` of `text` lies inside a [...] subscript."""
    depth = 0
    for ch in text[:col - 1]:
        depth += (ch == "[") - (ch == "]")
    return depth > 0


ASSIGN = re.compile(r"^\s*(?:[A-Za-z_][\w ]*\s+\**)?([A-Za-z_]\w*)\s*(?:[-+*|&^]|<<|>>)?=[^=]")


def used_as_index(lines, start, var):
    """True when `var` appears inside a [...] on one of the 80 lines after `start` (0-based), before a line opening `}`."""
    pat = re.compile(r"\[[^\]]*\b" + re.escape(var) + r"\b")
    for text in lines[start + 1:start + 81]:
        if text.startswith("}"):
            return False
        if pat.search(text):
            return True
    return False


def sites_of(root, rel, flags_of, lines_of):
    r = pc_check.run_gcc(root, [*FLAGS, *flags_of(root, rel), rel])
    if r.returncode != 0:
        errs = [ln for ln in r.stderr.splitlines() if ": error:" in ln or ": fatal error:" in ln]
        detail = "; ".join(errs[:3]) or (r.stderr.strip().splitlines() or ["no diagnostics"])[-1]
        raise pc_check.SetupError(f"gcc failed on {rel} (rc {r.returncode}): {detail}")
    out = set()
    for line in r.stderr.splitlines():
        m = WARN.match(line.translate(QUOTES))
        if not m or os.path.isabs(m["file"]) or not m["file"].startswith("src/"):
            continue
        lines, ln = lines_of(m["file"]), int(m["line"])
        text = lines[ln - 1] if ln <= len(lines) else ""
        a = ASSIGN.match(text)
        if in_subscript(text, int(m["col"])):
            out.add((m["file"], ln, int(m["col"]), "index", text.strip()))
        elif a and TO_U32.match(m["msg"]) and used_as_index(lines, ln - 1, a.group(1)):
            out.add((m["file"], ln, int(m["col"]), "var", text.strip()))
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("-j", "--jobs", type=int, default=16)
    ap.add_argument("files", nargs="*")
    args = ap.parse_args()
    root = pc_check.ROOT
    if args.files:
        sources = [Path(f).resolve().relative_to(root).as_posix() for f in args.files]
    else:
        sources = [p.relative_to(root).as_posix() for p in sorted((root / "src").rglob("*.c"))
                   if p.relative_to(root / "src").parts[0] not in pc_check.NOT_CHECKED_UNITS]
    cache = {}

    def lines_of(rel):
        if rel not in cache:
            cache[rel] = (root / rel).read_text(errors="replace").splitlines()
        return cache[rel]
    flags_of = pc_check.gcc_flags_memo(root)
    try:
        flags_of(root, sources[0]) if sources else None
        with ThreadPoolExecutor(max(1, min(args.jobs, 16))) as ex:
            found = set().union(*ex.map(lambda rel: sites_of(root, rel, flags_of, lines_of), sources))
    except pc_check.SetupError as e:
        print(f"signidx: setup error: {e}", file=sys.stderr)
        return 2
    for f, ln, col, rule, text in sorted(found):
        print(f"signidx: {f}:{ln}:{col}: {rule}: {text}")
    print(f"signidx: {len(found)} sites in {len({s[0] for s in found})} files (report only)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
