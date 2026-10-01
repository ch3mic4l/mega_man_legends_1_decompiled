#!/usr/bin/env python3
"""Rewrites the object paths of a splat linker script from one build tree to another.

splat names every object `<build_path>/<source>.o` with `build_path` under `build/<version>` (the 46
`config/splat.*.yaml` hardcode it), so a link in another tree (`configure.py --build-dir`) needs a copy of
the script whose objects point into that tree. Only the object lines change: each is
`<indent><path>.o(<sections>);`, and its path must start with the old directory. Any other line that
mentions the old directory or looks like an object (`.o(`) is an error naming the line, never a guess.

Usage: ld_rebase.py --from build/us --to build/us-alt [-o OUT] SCRIPT
"""
import argparse
import re
import sys
from pathlib import Path

OBJ_RE = re.compile(r"^(?P<indent>\s*)(?P<obj>\S+\.o)\((?P<sec>[^)]*)\);\s*$")


def rebase(text, old, new):
    """`text` with every object path under directory `old` moved under `new`. ValueError (naming the line) on
    an object line outside `old` and on any other line that mentions `old` or contains `.o(`."""
    old_prefix, new_prefix = old.rstrip("/") + "/", new.rstrip("/") + "/"
    out = []
    for no, line in enumerate(text.splitlines(keepends=True), 1):
        m = OBJ_RE.match(line.rstrip("\r\n"))
        if m:
            obj = m["obj"]
            if not obj.startswith(old_prefix):
                raise ValueError(f"line {no}: object outside {old_prefix}: {obj}")
            line = line[:m.start("obj")] + new_prefix + obj[len(old_prefix):] + line[m.end("obj"):]
        elif old_prefix in line or ".o(" in line:
            raise ValueError(f"line {no}: cannot map this line (not a plain object line): {line.strip()}")
        out.append(line)
    return "".join(out)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--from", dest="old", required=True, help="the build directory the script names (build/us)")
    ap.add_argument("--to", dest="new", required=True, help="the build directory to name instead")
    ap.add_argument("-o", "--output", help="output script (default: stdout)")
    ap.add_argument("script")
    args = ap.parse_args(argv)
    try:
        text = rebase(Path(args.script).read_text(), args.old, args.new)
    except ValueError as e:
        print(f"ld_rebase: {args.script}: {e}", file=sys.stderr)
        return 1
    if args.output:
        Path(args.output).parent.mkdir(parents=True, exist_ok=True)
        Path(args.output).write_text(text)
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
