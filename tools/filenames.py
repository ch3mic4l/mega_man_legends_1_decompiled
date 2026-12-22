"""Bounded names for generated files and MJS inputs (m7-toolfix20a; MJS 261214-141450-6eedbb retried an over-long name for six days)."""
import hashlib
import os
from pathlib import Path

CAP = 200               # bytes of a file name our tools generate
NAME_MAX = 255          # bytes of one path component on ext4, tmpfs and NFS
COPY_EXTRA = len(".") + len(".mjs-copy")    # MJS writes an input as `.NAME.mjs-copy` first (rsync's `.NAME.XXXXXX` is shorter)
INPUT_MAX = NAME_MAX - COPY_EXTRA


class NameTooLong(ValueError):
    """An MJS input holds a name its copy could not be written under."""


def size(name):
    return len(os.fsencode(name))


def cap(stem, tail="", limit=CAP):
    """STEM + TAIL, unchanged within LIMIT bytes; else STEM cut (never inside a character) and ended by 12 hex digits of the whole
    name's SHA-256, so equal names stay equal and different ones differ."""
    name = stem + tail
    if size(name) <= limit:
        return name
    end = "-" + hashlib.sha256(os.fsencode(name)).hexdigest()[:12] + tail
    room = limit - size(end)
    if room < 1:
        raise ValueError(f"no room for a name before {tail!r} in {limit} bytes")
    return os.fsencode(stem)[:room].decode("utf-8", "ignore").rstrip("-") + end


def check(path):
    """Raise NameTooLong when a component of PATH is over INPUT_MAX bytes."""
    for part in Path(path).parts:
        if size(part) > INPUT_MAX:
            raise NameTooLong(f"input name of {size(part)} bytes, over the {INPUT_MAX} MJS can copy ({NAME_MAX} less "
                              f"{COPY_EXTRA} for its temporary name): {part[:80]}...; rename the file and its citation")


def _unreadable(error):
    raise error


def check_inputs(argv):
    """Check every `--input` of the `mjs` command line ARGV (up to `--`) before it is submitted: its own path and, for a folder
    outside the share (/mjs holds published, content-named trees), every name below it. An unreadable folder raises OSError."""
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
        check(path)
        if os.path.isdir(path) and not os.path.abspath(path).startswith("/mjs/"):
            for _folder, folders, files in os.walk(path, onerror=_unreadable):
                for name in (*folders, *files):
                    check(name)
