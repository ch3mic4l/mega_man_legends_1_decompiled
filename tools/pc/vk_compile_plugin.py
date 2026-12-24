"""pytest plugin of tools/pc/vk_compile.py (m7-gatevk20a): the tests' own build functions compile their programs, nothing is run.

Loaded with `-p vk_compile_plugin` and MML_VK_COMPILE_LOG=FILE. It replaces `subprocess.Popen` (so `run`, `check_output`,
`check_call` and `call` too) for the length of the session. Each process a test or fixture starts is one of a closed list:

  tool      pkg-config, `ninja -t ...`: started as written (they only answer questions the build functions ask)
  compile   gcc, cc, g++, c++ or the kit's glslang, every input file of the command line a file of the checkout: started as
            written, with the flags the test gives it; the command, its exit status and the end of its output are logged
  variant   a compiler whose input is a file outside the checkout (a test's changed copy of a source: its mutants): not started;
            the test is skipped there. The unchanged program is what the step compiles
  other     anything else (the built program, the game, git ...): not started; the test is skipped there

So a test runs up to the first thing it would execute, and a program is compiled exactly as its test compiles it. A line of
the log is one JSON record: {"kind", "argv", "cwd", "test", "rc", "err"}; `rc` is null for a process nobody waited for. Before the
last one come the records `modules` (the files Python had loaded) and `opened` (the checkout's files it had opened to read).
"""
import json
import os
from pathlib import Path
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[2]
COMPILERS = ("gcc", "cc", "g++", "c++")
INPUT_SUFFIXES = (".c", ".cc", ".cpp", ".h", ".o", ".a", ".S", ".s", ".ld", ".vert", ".frag", ".comp", ".glsl")
# options whose next word is an output or a note, never an input
OUTPUT_OPTIONS = ("-o", "-MF", "-MT", "-MQ", "--vn")
_real_popen = subprocess.Popen
_records = []
_current = {"test": None}
_opened = set()


def words(args):
    if isinstance(args, (str, bytes, os.PathLike)):
        return [os.fsdecode(args)]
    return [os.fsdecode(a) for a in args]


def inputs(argv, cwd):
    """The input files of a compiler's command line: every word with an input's suffix that no output option owns, the
    path after `-T` and inside `-Wl,-T,PATH`, resolved against CWD."""
    out, skip = [], False
    for i, word in enumerate(argv[1:], 1):
        if skip:
            skip = False
            continue
        if word in OUTPUT_OPTIONS:
            skip = True
            continue
        if word.startswith("-Wl,-T,"):
            word = word[len("-Wl,-T,"):]
        elif word.startswith("-"):
            continue
        if word.endswith(INPUT_SUFFIXES):
            out.append((Path(cwd) / word).resolve())
    return out


def inside(path, root=ROOT):
    root = Path(root).resolve()
    return path == root or root in path.parents


def classify(argv, cwd, root=ROOT, tmp=None):
    """tool | compile | variant | other (the closed list of the module's text). TMP: pytest's base temp folder, which lies
    under the checkout's build/ in the step: a file there is a test's own copy, never a file of the checkout."""
    name = os.path.basename(argv[0]) if argv else ""
    if name == "pkg-config" or (name == "ninja" and "-t" in argv):
        return "tool"
    if name in COMPILERS or name == "glslang":
        files = inputs(argv, cwd)
        if not files:
            return "other"
        for f in files:
            if not inside(f, root) or (tmp is not None and inside(f, tmp)):
                return "variant"
        return "compile"
    return "other"


class Popen(_real_popen):
    def __init__(self, args, *a, **kw):
        argv = words(args)
        cwd = os.fspath(kw.get("cwd") or os.getcwd())
        kind = classify(argv, cwd, tmp=_current.get("tmp"))
        self._vk_record = None
        if kind != "tool":
            self._vk_record = {"kind": kind, "argv": argv, "cwd": cwd, "test": _current["test"], "rc": None, "err": ""}
            _records.append(self._vk_record)
        if kind in ("variant", "other"):
            pytest.skip(f"vk-compile: not started ({kind}): {' '.join(argv[:3])}")
        super().__init__(args, *a, **kw)

    def communicate(self, *a, **kw):
        out, err = super().communicate(*a, **kw)
        if self._vk_record is not None:
            text = err if err is not None else out
            if isinstance(text, bytes):
                text = text.decode(errors="replace")
            self._vk_record["err"] = (text or "")[-2000:]
        return out, err

    def wait(self, *a, **kw):
        rc = super().wait(*a, **kw)
        if self._vk_record is not None:
            self._vk_record["rc"] = rc
        return rc

    def poll(self):
        rc = super().poll()
        if self._vk_record is not None and rc is not None:
            self._vk_record["rc"] = rc
        return rc


def note_open(event, args):
    """Python's audit hook: each file opened for reading (a test's table counts as an input as a header does)."""
    if event == "open" and isinstance(args[0], (str, bytes)) and not (args[2] or 0) & (os.O_WRONLY | os.O_RDWR):
        _opened.add(os.path.abspath(os.fsdecode(args[0])))


def pytest_configure(config):
    subprocess.Popen = Popen
    sys.addaudithook(note_open)
    base = config.getoption("basetemp", None)
    _current["tmp"] = Path(base).resolve() if base else None


def pytest_runtest_logstart(nodeid, location):
    _current["test"] = nodeid


def pytest_collectreport(report):
    if report.failed:
        _records.append({"kind": "collect-error", "argv": [], "cwd": "", "test": report.nodeid, "rc": 1,
                         "err": str(report.longrepr)[-2000:]})


def pytest_runtest_logreport(report):
    if report.failed:
        _records.append({"kind": "test-failed", "argv": [], "cwd": "", "test": report.nodeid, "rc": 1,
                         "err": f"{report.when}: {str(report.longrepr)[-2000:]}"})


def pytest_sessionfinish(session, exitstatus):
    subprocess.Popen = _real_popen
    log = os.environ.get("MML_VK_COMPILE_LOG")
    if not log:
        raise pytest.UsageError("vk_compile_plugin: MML_VK_COMPILE_LOG is not set")
    # the files Python itself loaded for the session, of the checkout or not (vk_compile.py checks that a change of each is seen)
    loaded = sorted({os.path.abspath(m.__file__) for m in list(sys.modules.values()) if getattr(m, "__file__", None)})
    _records.append({"kind": "modules", "argv": loaded, "cwd": "", "test": None, "rc": 0, "err": ""})
    opened = sorted(p for p in _opened if inside(Path(p)) and os.path.isfile(p))
    _records.append({"kind": "opened", "argv": opened, "cwd": "", "test": None, "rc": 0, "err": ""})
    with open(log, "w") as f:
        for r in _records:
            f.write(json.dumps(r) + "\n")
        f.write(json.dumps({"kind": "end", "argv": [], "cwd": "", "test": None, "rc": int(exitstatus), "err": ""}) + "\n")
