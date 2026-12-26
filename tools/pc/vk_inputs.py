"""Which files the Vulkan and FSR compile step reads (m7-gatevk20afix1; tools/pc/vk_compile.py selects by it and checks it).

A gate decides whether it needs the step before anything is configured or built, and the compiler can name a program's headers
only with that program's own flags, which a test's build function makes from the kit, pkg-config and build/pc/build.ninja. So
there are two lists, and the second proves the first on every run of the step:

  closure()   from a revision's text alone: the files the ROOTS include, and what those include, to the end. It may name too
              much, never too little: every `#include` line counts whatever `#if` surrounds it, and a name is taken for EVERY
              file of the tree it could mean under any -I folder. The Python side is the same for `import`, at any level, and for
              the files a test's Python, helpers included, or a root names in a string (a table it reads, a script it starts).
              Text it cannot follow (`#include MACRO`, a Python file with a syntax error) raises Opaque: the caller then takes
              every candidate path as an input, never none.
  recorded()  from the step's own run: what gcc wrote (DEPENDENCIES_OUTPUT), what ninja recorded (`ninja -t deps`) and the
              modules Python had loaded and the files it had opened, in pytest and in the configure step. unselected() gives each
              file of the checkout in it that the selection would miss.

    .venv/bin/python tools/pc/vk_inputs.py LIST SCRIPT [ARG ...]    runs the Python SCRIPT as `python SCRIPT ARG ...` would and
                                                                     writes the files it loaded or opened to read to LIST (JSON)
"""
import ast
import json
import os
from pathlib import Path
import posixpath
import re
import runpy
import sys

TREES = ("tests", "tools", "src", "include", "config")       # where an input of the step can lie, besides the Makefile
_BLANK = r"(?:[ \t\f\v]|/\*(?:[^*]|\*(?!/))*\*/)*"        # a comment is a blank, before the `#` and behind it; `%:` is the `#` too
INCLUDE = re.compile(rf"^{_BLANK}(?:#|%:){_BLANK}(?:include|include_next|import|embed)\b{_BLANK}(.*)$", re.M)
NAME = re.compile(r'"([^"\n]+)"|<([^>\n]+)>')
# a file of the tree named in a text: a source it compiles, a table it reads
FILE_NAME = re.compile(r"\b(?:tests|tools|src|include|config)/(?:[\w-]+/)*[\w-]+(?:\.\w+)+")
END_OF_PATH = re.compile(r"(?:[\w.-]+/)*[\w-]+(?:\.\w+)+")        # a string that is a path's end, as in ROOT / "tests" / "a.txt"
C_SUFFIXES = (".c", ".h", ".cpp", ".cc", ".hpp", ".inc", ".S")
# folders of the checkout that git ignores: what lies there is generated, or a pinned tool, and never in a range
IGNORED = ("build/", "bin/", "asm/", "assets/", "expected/", "extract/", "disks/", ".venv/", "objdiff.json")


class Opaque(Exception):
    """An input's own inputs cannot be listed from its text: every candidate counts as one."""


def tree_files(root):
    """Every file below the TREES of ROOT and the Python files beside them (configure.py), relative (posix), without the submodules'
    (a range names those by their folder only)."""
    root = Path(root)
    out = [p.name for p in root.glob("*.py") if p.is_file()]
    for tree in TREES:
        for folder, dirs, names in os.walk(root / tree):
            dirs[:] = [d for d in dirs if d != "__pycache__" and not os.path.lexists(os.path.join(folder, d, ".git"))]
            rel = Path(folder).relative_to(root).as_posix()
            out += [f"{rel}/{n}" for n in names]
    return out


class Tree:
    def __init__(self, root):
        self.root = Path(root)
        self.files = set(tree_files(root))
        self.by_name = {}
        for f in self.files:
            self.by_name.setdefault(f.rsplit("/", 1)[-1], []).append(f)

    def text(self, rel):
        return (self.root / rel).read_text(errors="replace")

    def meant(self, includer, name):
        """Every file `#include "NAME"` in INCLUDER can mean: beside it, or below any folder an -I option could name."""
        beside = posixpath.normpath(posixpath.join(posixpath.dirname(includer), name))
        out = {beside} & self.files
        tail = posixpath.normpath(name)
        while tail.startswith("../"):
            tail = tail[3:]
        out |= {f for f in self.by_name.get(tail.rsplit("/", 1)[-1], ()) if f == tail or f.endswith("/" + tail)}
        return out


def c_closure(tree, roots):
    seen, todo = set(), [r for r in roots if r in tree.files]
    while todo:
        f = todo.pop()
        if f in seen:
            continue
        seen.add(f)
        if not f.endswith(C_SUFFIXES):
            continue
        for line in INCLUDE.finditer(tree.text(f).replace("\\\r\n", " ").replace("\\\n", " ")):
            m = NAME.match(line.group(1))
            if m is None:
                raise Opaque(f"{f}: `{line.group(0).strip()[:80]}` names no file")
            todo += tree.meant(f, m.group(1) or m.group(2))
    return seen


def py_closure(tree, roots):
    seen, todo = set(), [r for r in roots if r in tree.files]
    while todo:
        f = todo.pop()
        if f in seen:
            continue
        seen.add(f)
        try:
            module = ast.parse(tree.text(f))
        except (SyntaxError, ValueError) as e:
            raise Opaque(f"{f} is no Python this can read ({str(e)[:80]})")
        names = set()
        for node in ast.walk(module):
            if isinstance(node, ast.Import):
                names |= {a.name for a in node.names}
            elif isinstance(node, ast.ImportFrom):
                names |= {".".join(filter(None, (node.module, a.name))) for a in node.names} | ({node.module} if node.module else set())
        for part in {p for n in names for p in n.split(".")}:
            todo += tree.by_name.get(part + ".py", ())
            todo += [g for g in tree.by_name.get("__init__.py", ()) if g.endswith(f"/{part}/__init__.py")]
    return seen


def named_files(tree, rel):
    """The files of the tree that the strings of the Python file REL name (its docstrings and comments do not count): by their path
    from the root, by a path's end (`ROOT / "tests" / "a.txt"`), or, below tests/, by their folder (`(ROOT / "tests/d").glob(...)`).
    A file outside tests/ and src/pc/ that is C is taken only from a file of tests/: a tool that names game C does not read it here."""
    module = ast.parse(tree.text(rel))          # it parsed in py_closure
    docs = {id(n.body[0].value) for n in ast.walk(module) if isinstance(n, (ast.Module, ast.ClassDef, ast.FunctionDef, ast.AsyncFunctionDef))
            and n.body and isinstance(n.body[0], ast.Expr)}
    out = set()
    for node in ast.walk(module):
        if not isinstance(node, ast.Constant) or not isinstance(node.value, str) or id(node) in docs:
            continue
        out |= set(FILE_NAME.findall(node.value)) & tree.files
        if END_OF_PATH.fullmatch(node.value):
            out |= tree.meant("", node.value)
        folder = node.value.strip("/")
        if folder.startswith("tests/"):
            out |= {f for f in tree.files if f.startswith(folder + "/")}
    if not rel.startswith("tests/"):
        out = {f for f in out if not f.endswith(C_SUFFIXES) or f.startswith(("tests/", "src/pc/"))}
    return out


def closure(root, c_roots, py_roots):
    tree = Tree(root)
    python, named = set(py_roots), set()
    while True:
        loaded = py_closure(tree, python)
        named = {n for f in loaded if f.endswith(".py") and (f.startswith("tests/") or f in py_roots) for n in named_files(tree, f)}
        more = {n for n in named if n.endswith(".py")} - python
        if not more:
            break
        python |= more
    return c_closure(tree, set(c_roots) | {n for n in named if n.endswith(C_SUFFIXES)}) | loaded | named


# ---------------------------------------------------------------------------------------------- what the step's run read

def make_rules(text):
    """[(target, [prerequisite])] of the make rules gcc writes (`t: a b \\` lines); a line of another form raises ValueError."""
    out = []
    for line in text.replace("\\\n", " ").splitlines():
        if not line.strip():
            continue
        target, colon, rest = line.partition(": ")
        if not colon or " " in target.replace("\\ ", ""):
            raise ValueError(f"no make rule: {line[:120]!r}")
        out.append((target, [w.replace("\\ ", " ") for w in re.findall(r"(?:\\ |\S)+", rest)]))
    return out


def ninja_deps(text):
    """({object: [input]}, the same of the stale records) of `ninja -t deps`: a head line `OBJECT: #deps N, deps mtime M (VALID)` (or
    `(STALE)`: the object is gone or newer, as after a build/pc removed by hand), N indented lines, a blank one. A record of
    another form or a short one raises ValueError; `OBJECT: deps not found` is no record."""
    out, stale, lines, i = {}, {}, text.splitlines(), 0
    while i < len(lines):
        if not lines[i].strip():
            i += 1
            continue
        m = re.fullmatch(r"(\S+): #deps (\d+), deps mtime \d+ \((VALID|STALE)\)", lines[i])
        if m is None:
            if lines[i].endswith(": deps not found"):
                i += 1
                continue
            raise ValueError(f"no head line of ninja -t deps: {lines[i][:120]!r}")
        n = int(m.group(2))
        block = lines[i + 1:i + 1 + n]
        if len(block) != n or any(not b.startswith("    ") for b in block):
            raise ValueError(f"the record of {m.group(1)} is cut")
        (out if m.group(3) == "VALID" else stale)[m.group(1)] = [b.strip() for b in block]
        i += 1 + n
    return out, stale


def in_checkout(path, root, cwd=None):
    """PATH relative to the checkout ROOT, or None: outside it, or in a folder git ignores."""
    p = Path(os.path.normpath(Path(cwd or root) / path))
    try:
        rel = p.relative_to(Path(os.path.normpath(root))).as_posix()
    except ValueError:
        return None
    return None if rel == "." or rel.startswith(IGNORED) or "__pycache__" in rel.split("/") else rel


def unselected(read, selects):
    """{file: who read it} for the files of READ ({file: reader}) for which SELECTS(file) is false."""
    return {f: who for f, who in sorted(read.items()) if not selects(f)}


def record(out, argv):
    """Runs the script ARGV[0] in this process and writes what it loaded and opened to OUT, also when it fails. Its own children are
    not seen."""
    opened = set()

    def note(event, args):
        if event == "open" and isinstance(args[0], (str, bytes)) and not (args[2] or 0) & (os.O_WRONLY | os.O_RDWR):
            opened.add(os.path.abspath(os.fsdecode(args[0])))

    sys.addaudithook(note)
    sys.argv = list(argv)
    sys.path[0] = os.path.dirname(os.path.abspath(argv[0]))
    try:
        runpy.run_path(argv[0], run_name="__main__")
    finally:
        loaded = {os.path.abspath(m.__file__) for m in list(sys.modules.values()) if getattr(m, "__file__", None)}
        Path(out).write_text(json.dumps(sorted(loaded | opened | {os.path.abspath(argv[0])})))


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit("usage: vk_inputs.py LIST SCRIPT [ARG ...]")
    record(sys.argv[1], sys.argv[2:])
