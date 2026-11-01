#!/usr/bin/env python3
"""Keep the docs/claims.md table in one piece (lane | scope | state).

Usage:
  claimslint.py            check docs/claims.md in the working tree
  claimslint.py --staged   pre-commit: check the staged docs/claims.md (nothing to do if it is not staged)
  claimslint.py FILE       check FILE

The table starts at its `| lane | scope | state |` header and ends at the first line that is not a row; text may
follow it, more rows may not. Every row has three non-empty cells. A blank line or any other line among the rows
splits the table, and Markdown then shows the rows after it as plain text (m7-famport3 review, 2026-10-31). Pipes inside backticks or escaped as
`\\|` do not count as cell borders, and a trailing `<!-- ... -->` marker (`rename:keep`) is allowed. Exit 0 clean,
1 problems, 2 usage.

Uses only the standard library, like tools/check_hygiene.py.
"""
import argparse
import re
import subprocess
import sys

CLAIMS = "docs/claims.md"
HEADER = "| lane | scope | state |"
DELIMITER = "|---|---|---|"
MARKER = re.compile(r"\s*<!--.*?-->\s*$")


def split_cells(line):
    """Cells of one Markdown table row, or None if the line is not a row."""
    s = MARKER.sub("", line).strip()
    if not s.startswith("|") or not s.endswith("|") or len(s) < 2:
        return None
    cells, cur, in_code, i = [], "", False, 1
    while i < len(s) - 1:
        c = s[i]
        if c == "\\" and i + 1 < len(s) - 1:
            cur += s[i:i + 2]
            i += 2
            continue
        if c == "`":
            in_code = not in_code
        if c == "|" and not in_code:
            cells.append(cur)
            cur = ""
        else:
            cur += c
        i += 1
    cells.append(cur)
    return [c.strip() for c in cells]


def check(text):
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()  # the final newline
    try:
        head = lines.index(HEADER)
    except ValueError:
        return [f"no `{HEADER}` header line"]
    if head + 1 >= len(lines) or lines[head + 1] != DELIMITER:
        return [f"line {head + 2}: the header must be followed by `{DELIMITER}`"]
    problems, ended = [], None
    for n, line in enumerate(lines[head + 2:], head + 3):
        cells = split_cells(line)
        if cells is None:
            if line.lstrip().startswith("|"):
                problems.append(f"line {n}: a row that does not end in `|`")
            elif ended is None:
                ended = n
            continue
        if ended is not None:
            what = "a blank line" if not lines[ended - 1].strip() else "a line that is not a row"
            problems.append(f"line {n}: row outside the table: {what} at line {ended} splits it")
            ended = None  # report each split once
            continue
        if len(cells) != 3:
            problems.append(f"line {n}: {len(cells)} cells, want 3 (lane | scope | state)")
        else:
            for name, cell in zip(("lane", "scope", "state"), cells):
                if not cell:
                    problems.append(f"line {n}: empty {name} cell")
    return problems


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--staged", action="store_true")
    ap.add_argument("file", nargs="?", default=CLAIMS)
    args = ap.parse_args()
    if args.staged:
        staged = subprocess.run(["git", "diff", "--cached", "--name-only", "--", CLAIMS],
                                capture_output=True, text=True, check=True).stdout.split()
        if not staged:
            return 0
        text = subprocess.run(["git", "show", f":{CLAIMS}"], capture_output=True, text=True, check=True).stdout
        name = f"{CLAIMS} (staged)"
    else:
        try:
            with open(args.file, encoding="utf-8") as f:
                text = f.read()
        except OSError as e:
            print(f"claimslint: {e}", file=sys.stderr)
            return 2
        name = args.file
    problems = check(text)
    for p in problems:
        print(f"claimslint: {name}: {p}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
