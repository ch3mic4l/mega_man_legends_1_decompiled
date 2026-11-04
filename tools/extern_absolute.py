#!/usr/bin/env python3
"""Runs maspsx with chosen `.extern` symbols addressed absolutely: the build's per-symbol absolute extern (D1).

Usage: extern_absolute.py --symbol SYM [--symbol SYM...] -- MASPSX-COMMAND...

cc1's assembly (stdin) is passed on to the command after `--` with every `.extern SYM, N` of a listed symbol rewritten
to `.extern SYM, 0`. Everything else is left unchanged. cc1 still compiles at the unit's -G and with the object's real size, so its code
is what it was. Only the patched maspsx's choice is changed: size 0 means "unknown, stays absolute"
(tools/maspsx-patches/0001-extern-small-data.patch), so that one symbol is built with `lui`/`%lo` and not with `$gp`, as the
original's own assembler did for it. Set per C file by `absolute_externs:` in config/compilers.yaml (`files:`);
configure.cc_stages adds the wrapper. Exits with the command's status.
"""
import argparse
import re
import subprocess
import sys


def rewrite(text, symbols):
    """`text` with the size of each listed symbol's `.extern` line set to 0."""
    names = "|".join(re.escape(s) for s in sorted(symbols))
    return re.sub(rf"^(\s*\.extern\s+(?:{names}))\s*,\s*[0-9]+[ \t]*$", r"\1, 0", text, flags=re.M)


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if "--" not in argv:
        raise SystemExit("extern_absolute.py: missing `--` before the maspsx command")
    split = argv.index("--")
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--symbol", action="append", required=True, help="a symbol to address absolutely")
    args = parser.parse_args(argv[:split])
    command = argv[split + 1:]
    if not command:
        raise SystemExit("extern_absolute.py: no command after `--`")
    return subprocess.run(command, input=rewrite(sys.stdin.read(), args.symbol), text=True).returncode


if __name__ == "__main__":
    sys.exit(main())
