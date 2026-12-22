"""Where a new game C file was cut from, for the range lints (m7-lane6carry1).

A file cut moves whole functions out of a file that stays (`src/main/model_tables.c` -> `actor_math.c`). The lints compare a file
with its own text at BASE, so every moved, unchanged function of the new file looked new. `cut_texts` gives each such file the text to
compare with instead: the old file at BASE, in which every function the cut did not move into this file is blanked (a copy of a function
the old file still has is new code, and so is a function the old file never had). An edited body still differs and is still judged.

A cut is read from the two trees alone: the new file is absent at BASE, and a file of the same folder that exists at both ends lost at
least one function the new file defines (the file that lost the most wins). The PC layer (`src/pc/`) is not considered, nor is a
whole-file rename: each lint keeps its own rule for those.
"""
import os
import re

import gitrec

# the comments that end a text, each starting on its own line
COMMENTS_ABOVE = re.compile(r"(?:^[ \t]*/\*(?:(?!\*/).)*\*/\s*)+\Z", re.M | re.S)


def _names(text):
    import lint_accepted
    return {name for _, _, name in lint_accepted.spans(text)}


def _only(text, keep):
    """`text` without the function definitions outside `keep`: each one, with its own-line comments directly above, becomes blank lines (a
    FAKEMATCH marker left behind would pass to the next function). Nothing is declared in their place."""
    import lint_accepted
    lines = text.split("\n")
    for first, last, name in lint_accepted.spans(text):
        if name not in keep:
            above = COMMENTS_ABOVE.search("\n".join(lines[:first - 1]))
            start = above.string.count("\n", 0, above.start()) if above else first - 1
            lines[start:last] = [""] * (last - start)
    return "\n".join(lines)


def cut_texts(git, a, b=None, read=None):
    """{new file: (old file, text to compare with)} of the files cut out of another between the commits `a` and `b` (None: the working
    tree, read with `read`). `git(*args)` returns a git command's output; `read(path)` a file's text at `b`."""
    read = read or (lambda path: git("show", f"{b}:{path}"))
    added, changed = [], []
    for row in gitrec.name_status(git("diff", "--no-renames", "--name-status", "-z", "--diff-filter=AM", a, *([b] if b else []), "--", "src")):
        status, path = row.status, row.new
        if path.endswith(".c") and not path.startswith("src/pc/"):
            (added if status == "A" else changed).append(path)
    lost = {}
    for old in changed:
        if any(os.path.dirname(new) == os.path.dirname(old) for new in added):
            before = git("show", f"{a}:{old}")
            gone = _names(before) - _names(read(old))
            if gone:
                lost[old] = (before, gone)
    out = {}
    for new in added:
        have = _names(read(new))
        best = max((old for old in sorted(lost) if os.path.dirname(old) == os.path.dirname(new)),
                   key=lambda old: len(lost[old][1] & have), default=None)
        if best and lost[best][1] & have:
            out[new] = (best, _only(lost[best][0], lost[best][1] & have))
    return out
