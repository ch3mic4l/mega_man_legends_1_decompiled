"""One confinement rule for every output path of the PC-port runners and wrappers (`redux_*.py`, `cd_check.py` and the tools built on it).

`under_build(path, what, build=..., error=...)` judges the **lexical** spelling of `path`: no `..` component, it lies below `build`, and no
existing component from `build` itself down to the final name is a symbolic link (checked with `lstat`, before anything is resolved).
Resolving first would forget which link led where: a directory link to another place inside build/ would pass as that place, a link
swapped in later would pass for whatever it points to at that moment, and a linked build/ would become the root. Missing components are
fine (the tools create them as plain directories afterwards). The lexical absolute path is returned; with no link on the way it equals
the resolved path.

This is about outputs only: a tool that reads an input outside build/ (an absolute `--cue` outside the repository) does not use it.
Each tool keeps its own `SetupError` and wording by passing its class as `error` (the message is `<what> <path> ...`, or `<path> ...`
without `what`).

Besides the rule for one path the module has what every runner needs around it: `check_output_file` / `write_output_file` (a final
file is a plain file with one hard link, opened without following a link and checked on the descriptor), `publish_confined` (all or
nothing through directory descriptors opened without following links, the rule judged again at the write), `check_tree` (the entries
already in an output directory a subprocess will write into) and `Preflight`, which collects every path a run will write (directories,
final files, the scratch parent) and judges them all, in one place, before the first directory is created, file written or subprocess
started. Tests: `tests/test_buildpath.py`.
"""

import fnmatch
import os
import re
import stat
from pathlib import Path


class BuildPathError(Exception):
    pass


def under_build(path, what=None, *, build, error=BuildPathError, allow_root=False):
    """The absolute path of an output below `build` by its own spelling; `error` (an Exception class taking a message) otherwise.
    `allow_root`: `build` itself is a valid answer (its own link check stays)."""
    prefix = lambda p: f"{what} {p}" if what else f"{p}"          # noqa: E731
    raw = Path(path)
    if ".." in raw.parts:
        raise error(f"{prefix(raw)} is not under {build}: a `..` component (every output of this tool stays under build/)")
    p = Path(os.path.abspath(raw))
    root = Path(os.path.abspath(build))
    if (p == root and not allow_root) or not p.is_relative_to(root):
        raise error(f"{prefix(p)} is not under {root}: every output of this tool stays under build/")
    here = root
    for part in (None, *p.relative_to(root).parts):
        if part is not None:
            here = here / part
        try:
            st = os.lstat(here)
        except FileNotFoundError:
            break
        except OSError as e:
            raise error(f"{prefix(p)}: {here}: {e.strerror or e}") from e
        if stat.S_ISLNK(st.st_mode):
            raise error(f"{prefix(p)}: {here} is a symbolic link, so the output is not under build/ by its own spelling: "
                        f"every output of this tool is a plain file in a real directory tree under build/")
    return p


def check_output_file(path, what="the log", error=BuildPathError):
    """An existing `path` must be a plain file with one hard link: a symbolic link, another kind of file or a second name would let
    the write reach outside build/ (or somewhere else) through it. Missing is fine."""
    try:
        st = os.lstat(path)
    except FileNotFoundError:
        return
    except OSError as e:
        raise error(f"{what} {path}: {e.strerror or e}") from e
    if stat.S_ISLNK(st.st_mode):
        raise error(f"{what} {path} is a symbolic link; refusing to write through it")
    if stat.S_ISDIR(st.st_mode):
        raise error(f"{what} {path} exists and is a directory, not a plain file")
    if not stat.S_ISREG(st.st_mode):
        raise error(f"{what} {path} exists and is not a plain file")
    if st.st_nlink != 1:
        raise error(f"{what} {path} has {st.st_nlink} hard links; refusing to truncate a file with another name")


def write_output_file(path, text, what="the log", error=BuildPathError):
    """Writes `text` (str, or bytes) to `path`, replacing it: opened without following a link, checked on the open descriptor (a
    plain file, one hard link) before it is truncated."""
    try:
        fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW | os.O_NONBLOCK | getattr(os, "O_CLOEXEC", 0), 0o644)
    except OSError as e:
        raise error(f"{what} {path}: {e.strerror or e}") from e
    try:
        st = os.fstat(fd)
        if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
            raise error(f"{what} {path} is not a plain file with one hard link; not truncating it")
        os.ftruncate(fd, 0)
        data = text if isinstance(text, bytes) else text.encode()
        while data:
            data = data[os.write(fd, data):]
    except OSError as e:
        raise error(f"{what} {path}: {e.strerror or e}") from e
    finally:
        os.close(fd)


def open_confined_log(path, what, *, build, error=BuildPathError):
    """Opens `path` for streaming writes (an audit log that grows while a run goes on), truncated, and returns the descriptor.

    Same confinement as `publish_confined`: the lexical rule judged again (`under_build`), the directories walked from `build` down
    with `O_NOFOLLOW | O_DIRECTORY` descriptors (a missing one is an error), the final name opened with `O_NOFOLLOW | O_NONBLOCK`
    and no `O_TRUNC`; the opened descriptor is checked (a plain file with one hard link) and only then truncated. A refusal leaves
    what the path held untouched. The caller owns the descriptor (`os.close`)."""
    p = under_build(path, what, build=build, error=error)
    parts = p.relative_to(Path(os.path.abspath(build))).parts
    if not parts:
        raise error(f"{what} {p} is the build directory, not a file")
    flags = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | getattr(os, "O_CLOEXEC", 0)
    fds = []
    try:
        try:
            fds.append(os.open(os.path.abspath(build), flags))
            for part in parts[:-1]:
                fds.append(os.open(part, flags, dir_fd=fds[-1]))
        except OSError as e:
            raise error(f"{what} {p}: a directory on the way is missing or not a real directory ({e.strerror or e})") from e
        try:
            fd = os.open(parts[-1], os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW | os.O_NONBLOCK | getattr(os, "O_CLOEXEC", 0), 0o644,
                         dir_fd=fds[-1])
        except OSError as e:
            raise error(f"{what} {p}: {e.strerror or e}") from e
        try:
            st = os.fstat(fd)
            if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
                raise error(f"{what} {p} is not a plain file with one hard link; not truncating it")
            os.ftruncate(fd, 0)
        except BaseException:
            os.close(fd)
            raise
        return fd
    finally:
        for d in reversed(fds):
            os.close(d)


def publish_confined(path, text, what, *, build, error=BuildPathError):
    """Publishes `text` (str, or bytes) as `path` all or nothing, confined to `build` at the moment of the write.

    The lexical rule is judged again here (`under_build`: a directory swapped for a link since the preflight is refused), then the
    directories are walked from `build` down with descriptors opened `O_NOFOLLOW | O_DIRECTORY` (a link swapped in between the check
    and the open is refused by the kernel, not followed), every missing directory is an error (the tool created them before). In the
    last directory the existing file is checked by `fstatat` (a plain file with one hard link, or missing), the text goes to a fresh
    temporary file created there with `O_EXCL | O_NOFOLLOW`, is flushed and fsync'd, and is renamed over `path` through the two
    directory descriptors. A failure at any step removes the temporary file and leaves what `path` held before untouched."""
    p = under_build(path, what, build=build, error=error)
    parts = p.relative_to(Path(os.path.abspath(build))).parts
    if not parts:
        raise error(f"{what} {p} is the build directory, not a file")
    data = text if isinstance(text, bytes) else text.encode()
    flags = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | getattr(os, "O_CLOEXEC", 0)
    fds = []
    tmp = None
    try:
        try:
            fds.append(os.open(os.path.abspath(build), flags))
            for part in parts[:-1]:
                fds.append(os.open(part, flags, dir_fd=fds[-1]))
        except OSError as e:
            raise error(f"{what} {p}: a directory on the way is missing or not a real directory ({e.strerror or e})") from e
        dfd, name = fds[-1], parts[-1]
        try:
            st = os.stat(name, dir_fd=dfd, follow_symlinks=False)
        except FileNotFoundError:
            st = None
        except OSError as e:
            raise error(f"{what} {p}: {e.strerror or e}") from e
        if st is not None:
            if stat.S_ISLNK(st.st_mode):
                raise error(f"{what} {p} is a symbolic link; refusing to write through it")
            if not stat.S_ISREG(st.st_mode):
                raise error(f"{what} {p} exists and is not a plain file")
            if st.st_nlink != 1:
                raise error(f"{what} {p} has {st.st_nlink} hard links; refusing to replace a file with another name")
        try:
            for n in range(1000):
                tmp = f"{name}.{os.getpid()}.{n}.tmp"
                try:
                    fd = os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW | getattr(os, "O_CLOEXEC", 0), 0o644,
                                 dir_fd=dfd)
                    break
                except FileExistsError:
                    tmp = None
            else:
                raise error(f"{what} {p}: no free temporary name")
            try:
                view = memoryview(data)
                while view:
                    view = view[os.write(fd, view):]
                os.fsync(fd)
            finally:
                os.close(fd)
            os.rename(tmp, name, src_dir_fd=dfd, dst_dir_fd=dfd)
            tmp = None
        except OSError as e:
            raise error(f"{what} {p}: {e.strerror or e}") from e
        try:
            os.fsync(dfd)           # the rename is done; making the entry durable is best effort
        except OSError:
            pass
    finally:
        if tmp is not None and fds:
            try:
                os.unlink(tmp, dir_fd=fds[-1])
            except OSError:
                pass
        for fd in reversed(fds):
            os.close(fd)


def check_tree(path, what, error=BuildPathError, pattern="*"):
    """The entries already in the output directory `path` (a missing one has none) are not symbolic links, and a regular file among
    them has one hard link: a subprocess that writes there (an exporter, Redux) opens its files with plain `open`, which would follow
    them. Only the directory's own entries whose name matches `pattern` (fnmatch; a string, a compiled regular expression (full match)
    or a tuple of them) are looked at: the
    shapes of the names the tool generates, so an unrelated entry of the user's (a subdirectory of saved results) is left alone."""
    try:
        names = os.listdir(path)
    except FileNotFoundError:
        return
    except OSError as e:
        raise error(f"{what} {path}: {e.strerror or e}") from e
    patterns = (pattern,) if isinstance(pattern, (str, re.Pattern)) else tuple(pattern)
    hit = lambda n, pt: pt.fullmatch(n) if isinstance(pt, re.Pattern) else fnmatch.fnmatchcase(n, pt)    # noqa: E731
    for n in sorted(n for n in names if any(hit(n, pt) for pt in patterns)):
        check_output_file(Path(path) / n, what, error)


class Preflight:
    """Every path a run will write, judged before the run does anything.

    A tool builds one from its own `under_build` (a function `(path, what) -> Path` raising its own error) and its error class, adds
    each output (`dir` for a directory it creates, `file` for a final file, `tree` for a directory a subprocess writes into, `scratch`
    for the scratch parent) and gets the lexical path back; a refused one raises at that call. Nothing is created, written or started
    in here: the point is that all of it is called first. `paths` lists what was accepted, in order (for the tests)."""

    def __init__(self, under_build, error):
        self.under_build, self.error, self.paths = under_build, error, []

    def dir(self, path, what):
        p = self.under_build(path, what)
        if p.is_file():
            raise self.error(f"{what} {p} is a file, not a directory")
        self.paths.append(p)
        return p

    def file(self, path, what):
        p = self.under_build(path, what)
        check_output_file(p, what, self.error)         # also refuses a directory ("is not a plain file")
        self.paths.append(p)
        return p

    def tree(self, path, what, pattern="*"):
        p = self.dir(path, what)
        check_tree(p, what, self.error, pattern)
        return p

    def scratch(self, path, what="the scratch directory"):
        return self.dir(path, what)
