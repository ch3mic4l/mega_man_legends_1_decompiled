"""Bounded names for generated files and MJS inputs (m7-toolfix20a; MJS 261214-141450-6eedbb retried an over-long name for six days).

`python3 tools/filenames.py check NAME...` (shell callers): exit 0, or 2 with the first name over the limit on stderr."""
import hashlib
import os
import sys
from pathlib import Path

CAP = 180               # includes extensions, leaves room for MJS's .NAME.mjs-copy
LEGACY_CAP = 200
INPUT_MAX = CAP


class NameTooLong(ValueError):
    """An MJS input holds a name its copy could not be written under."""


def size(name):
    return len(os.fsencode(name))


def cap(stem, tail="", limit=CAP, *, identity=None):
    """STEM + TAIL, unchanged within LIMIT bytes; else STEM cut (never inside a character) and ended by 12 hex digits of the whole
    name's SHA-256. Pass the original identity for lossy display names, even short ones."""
    name = stem + tail
    if identity is None and size(name) <= limit:
        return name
    end = "-" + hashlib.sha256(os.fsencode(name if identity is None else identity)).hexdigest()[:12] + tail
    room = limit - size(end)
    if room < 1:
        raise ValueError(f"no room for a name before {tail!r} in {limit} bytes")
    return os.fsencode(stem)[:room].decode("utf-8", "ignore").rstrip("-") + end


def team_file(stem, kind):
    """The `.team/` file name of the task STEM (`m7-x-r1`) for KIND (`task`, `review-task`, `report`, ...), for its writer and its
    readers alike: `STEM-KIND.md`, capped."""
    return cap(stem, f"-{kind}.md")


def check(path):
    """Raise NameTooLong when a component of PATH is over INPUT_MAX bytes."""
    for part in Path(path).parts:
        if size(part) > INPUT_MAX:
            raise NameTooLong(f"input name of {size(part)} bytes, over the {INPUT_MAX} byte limit: {path}")


def _unreadable(error):
    raise error


def check_inputs(argv):
    """Check every `--input` of the `mjs` command line ARGV (up to `--`) before it is submitted: its own path and, for a folder
    every name below it. An unreadable folder raises OSError."""
    argv = [str(a) for a in argv]
    argv = argv[:argv.index("--")] if "--" in argv else argv
    for at, word in enumerate(argv):
        if word == "--input":
            if at + 1 == len(argv):
                raise ValueError("--input without a path")
            path = argv[at + 1]
        elif word.startswith("--input="):
            path = word.removeprefix("--input=")
        else:
            continue
        if not path:
            raise ValueError("--input without a path")
        check(path)
        if os.path.isdir(path):
            for _folder, folders, files in os.walk(path, onerror=_unreadable):
                for name in (*folders, *files):
                    check(Path(_folder) / name)


def main(argv):
    if len(argv) < 2 or argv[0] != "check":
        print("usage: filenames.py check NAME...", file=sys.stderr)
        return 2
    try:
        for name in argv[1:]:
            check(name)
    except NameTooLong as error:
        print(f"filenames: {error}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
