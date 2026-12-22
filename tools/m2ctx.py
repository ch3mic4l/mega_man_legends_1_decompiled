#!/usr/bin/env python3
"""m2c / decomp-permuter context for one C file (docs/PLAN.md section 2.6).

    .venv/bin/python tools/m2ctx.py src/main/game.c          # -> build/us/ctx/main/game.ctx.c

The context is what `m2c --context` reads: the C file run through the build's cpp (`configure.CPP`) with the
unit's own flags (`configure.cpp_flags`, the same source of truth tools/progress.py uses: config/compilers.yaml,
plus the INCLUDE_ASM hack define for main) and `-DM2CTX`, then cleaned up so that pycparser (m2c's C parser)
takes it: no linemarkers or `#` lines, no function bodies (a definition becomes its prototype: m2c wants
types and signatures, and a body may hold anything the compiler accepts), no stray `;`. `-DM2CTX` makes
`INCLUDE_ASM` empty (include/include_asm.h) and is the switch for GTE-style inline asm in headers
(docs/PLAN.md section 2.6).

The file is `build/<version>/ctx/<unit>.ctx.c`, gitignored like the rest of build/; the unit is the one of
`objdiff.json` (`main/game`, `st05/title_intro_raid_scenes`), or, for a C file that has none yet, the same name derived from its
path (`src/main/x.c` -> `main/x`, `src/ovl/st05/x.c` -> `st05/x`, `src/logo/x.c` -> `logo/x`).

Usage: m2ctx.py C_FILE [-o OUT] [--version us] [--stdout]
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))            # configure.py
sys.path.insert(0, str(ROOT / "tools"))


class CtxError(Exception):
    """Usage or environment error (exit status 2)."""


# --- which unit --------------------------------------------------------------------------------------

def unit_name_for(root, c_file):
    """The unit name of a C file (relative to the project root): from objdiff.json if it lists the file,
    else derived from the path."""
    rel = Path(c_file).resolve().relative_to(Path(root).resolve()).as_posix()
    cfg = Path(root) / "objdiff.json"
    if cfg.is_file():
        for u in json.loads(cfg.read_text())["units"]:
            if u.get("metadata", {}).get("source_path") == rel:
                return u["name"]
    m = re.fullmatch(r"src/(logo|main)/(.+)\.c", rel) or re.fullmatch(r"src/ovl/([^/]+)/(.+)\.c", rel)
    if not m:
        raise CtxError(f"{rel}: not a unit source (src/logo/, src/main/ or src/ovl/<id>/) and not in objdiff.json")
    return f"{m.group(1)}/{m.group(2)}"


def unit_compiler(unit_name, version="us", source=None):
    """The effective compiler settings (config/compilers.yaml) of an objdiff unit (`<link unit>/<file>`); with
    `source` (its C file) the file's own, including a per-file `-G` override (`configure.unit_compiler`)."""
    import configure
    link = unit_name.split("/")[0]
    units = configure.load_units(version)
    if link not in units:
        raise CtxError(f"{unit_name}: no link unit '{link}' in config/units.{version}.yaml")
    return configure.unit_compiler(configure.load_yaml("config/compilers.yaml"), units[link]["compiler"], source, version)


def cpp_flags_for(unit_name, version="us", source=None):
    """The file's preprocessor flags, as the build uses them (`configure.cpp_flags`, which tools/progress.py
    uses too)."""
    import configure
    comp = unit_compiler(unit_name, version, source)
    return configure.cpp_flags(comp, comp["g"])


# --- running cpp and cleaning up ---------------------------------------------------------------------

def preprocess(root, c_file, flags):
    """cpp output for `c_file` with the unit's flags and -DM2CTX, run from the project root like the build.
    `-P` leaves out linemarkers; clean() drops any `#` line that is left."""
    import configure
    cmd = [configure.CPP, "-P", *flags, "-DM2CTX", str(c_file)]
    try:
        r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    except FileNotFoundError:
        raise CtxError(f"{cmd[0]} not found (apt: cpp-mipsel-linux-gnu, or cpp-12 on Ubuntu 26.04; MML_CPP overrides)") from None
    if r.returncode:
        raise CtxError(f"{c_file}: the preprocessor failed:\n{r.stderr.strip()}")
    return r.stdout


def _skip_literal(text, i):
    """Index just past the string or character literal that starts at text[i]."""
    quote, n = text[i], len(text)
    i += 1
    while i < n and text[i] != quote and text[i] != "\n":
        i += 2 if text[i] == "\\" else 1
    return i + 1


def _is_function_header(header):
    """True if `header` (the text of a top-level statement up to a `{`) is a function declarator: it ends in
    `)` and has no `=` outside parentheses and brackets (one that has is an initialiser, as in
    `struct S s = (struct S){1};`)."""
    if not header.rstrip().endswith(")"):
        return False
    depth, i, n = 0, 0, len(header)
    while i < n:
        ch = header[i]
        if ch in "\"'":
            i = _skip_literal(header, i)
            continue
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        elif ch == "=" and depth == 0:
            return False
        i += 1
    return True


def strip_function_bodies(text):
    """Every top-level function definition (a `{` at file scope after a function declarator) becomes its
    prototype. Struct/union/enum bodies, initialisers and compound literals (their header ends in a name or
    has an `=`) stay."""
    out, copied, i, n = [], 0, 0, len(text)
    stmt_start, depth = 0, 0
    while i < n:
        ch = text[i]
        if ch in "\"'":
            i = _skip_literal(text, i)
            continue
        if ch == "{":
            if depth == 0 and _is_function_header(text[stmt_start:i]):
                j, d = i + 1, 1
                while j < n and d:
                    if text[j] in "\"'":
                        j = _skip_literal(text, j)
                        continue
                    d += (text[j] == "{") - (text[j] == "}")
                    j += 1
                out.append(text[copied:i].rstrip() + ";")
                copied = stmt_start = i = j
                continue
            depth += 1
        elif ch == "}":
            depth -= 1
        elif ch == ";" and depth == 0:
            stmt_start = i + 1
        i += 1
    out.append(text[copied:])
    return "".join(out)


def clean(text):
    """cpp output -> a context file for m2c: see the module docstring."""
    text = "\n".join(l for l in text.split("\n") if not l.lstrip().startswith("#"))
    text = strip_function_bodies(text)
    lines = [l.rstrip() for l in text.split("\n")]
    lines = [l for l in lines if l.strip() != ";"]     # what an empty INCLUDE_ASM(...); leaves behind
    out, blank = [], False
    for l in lines:                                    # one blank line at most between two others
        if l:
            out.append(l)
            blank = False
        elif not blank and out:
            out.append(l)
            blank = True
    return "\n".join(out).strip("\n") + "\n"


def context_path(root, unit_name, version="us"):
    return Path(root) / "build" / version / "ctx" / f"{unit_name}.ctx.c"


def build_context(root, c_file, version="us"):
    """Write the context of `c_file` and return (path, unit name)."""
    root = Path(root)
    c_file = Path(c_file)
    if not c_file.is_absolute():
        c_file = Path.cwd() / c_file
    if not c_file.is_file():
        raise CtxError(f"{c_file} not found")
    name = unit_name_for(root, c_file)
    rel = c_file.resolve().relative_to(root.resolve())
    ctx = clean(preprocess(root, rel, cpp_flags_for(name, version, rel)))
    out = context_path(root, name, version)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(ctx)
    return out, name


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="Write the m2c/permuter context of a C file.")
    ap.add_argument("c_file")
    ap.add_argument("-o", "--output", help="write here instead of build/<version>/ctx/<unit>.ctx.c")
    ap.add_argument("--version", default="us")
    ap.add_argument("--stdout", action="store_true", help="also print the context")
    args = ap.parse_args(argv)
    try:
        path, name = build_context(root, args.c_file, args.version)
    except (CtxError, ValueError) as e:
        print(f"m2ctx: error: {e}", file=sys.stderr)
        return 2
    if args.output:
        Path(args.output).parent.mkdir(parents=True, exist_ok=True)
        Path(args.output).write_text(path.read_text())
        path = Path(args.output)
    if args.stdout:
        print(path.read_text(), end="")
    else:
        print(f"m2ctx: {name}: {path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
