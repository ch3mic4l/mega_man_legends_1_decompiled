"""The quick tier's choice of `pc_functest` functions (`make pc-test-quick`, `tools/pc/functest_par.py --quick`; docs/commands.md).

A function is RUN in the quick tier when
  1. a file it depends on changed since a base ref (`changed_tests`; below), or a changed file cannot be mapped to its dependents, or
  2. the last full run took `slow_over` seconds or less (`build/pc/functest-times.json`), or
  3. no time is recorded for it (a new test, or no times file yet: nothing is skipped without a measurement).
Every other function is SKIPPED and listed by the runner. Nothing here changes what the full run (`make pc-test`) does.

What "changed" means (`changed_files`): the files `git diff --name-only REF` names (working tree against the ref, staged and unstaged) plus
untracked ones. If git cannot answer, the runner runs every function.

What a function depends on (`BuildGraph`): the compiler's own dependency information, not a parse of the includes. `build/pc/build.ninja` says which
translation units (source files) are linked into `pc_functest`, `ninja -t deps` gives every object's source and headers. A test depends on
  - its own translation unit (`src/pc/functest/<test>.c` and every header it pulls in, transitively), and
  - the translation unit(s) of the production function under test (the `src/main`, `src/logo` or `src/ovl/<stage>` file that defines
    `func_XXXXXXXX`, `st05_func_XXXXXXXX` looks in `src/ovl/st05` only, `_dbl` suffix ignored) and every header that pulls in.
A test not named for a function (`fntwins`, `card_pack`, `st05_orb_shift`) has no known production file: it depends on every non-test file.
A changed file selects the tests that depend on it. If it belongs to shared code linked into every test (anything outside the test files and the
production directories: the runtime, the harness `wraps.c`/`main.c`, the generated closure stubs), or the graph cannot be read while a code file
changed, EVERY function runs and the QUICK line says why. A header that only production files no test names include (or such a production
file itself) selects nothing for them, and so does a file in no linked unit (a header nothing includes); the runner lists those, because the
tests of their callers are only covered by the full run.
"""
import re
import subprocess
from pathlib import Path

FUNCTEST_DIR = "src/pc/functest"
BUILD_NINJA = "build/pc/build.ninja"
PREFIXED_RE = re.compile(r"^([a-z0-9]+)_(func_[0-9A-Fa-f]{8})(?:_dbl)?$")
PLAIN_RE = re.compile(r"^(func_[0-9A-Fa-f]{8})(?:_dbl)?$")
DEFINED_RE = re.compile(r"^[A-Za-z_][\w \t\*]*[ \t\*](func_[0-9A-Fa-f]{8})[ \t]*\(", re.M)
PRODUCTION_DIRS = ("src/main/", "src/logo/", "src/ovl/")
CODE_SUFFIXES = (".c", ".h", ".inc", ".s", ".S", ".ld")
NOTES = ("docs/", "tests/", ".team/", "handoffs/")
NOTE_SUFFIXES = (".md", ".txt", ".yaml", ".yml", ".json")


class GraphUnavailable(Exception):
    """The build graph cannot be read (no build.ninja, no `ninja`, deps not recorded): no test can be ruled out."""


def git_lines(root, *args):
    r = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)}: {r.stderr.strip() or 'exit ' + str(r.returncode)}")
    return [ln for ln in r.stdout.splitlines() if ln]


def default_base(root):
    """The merge-base of HEAD with `master`; HEAD itself when there is no `master` (then only uncommitted changes count)."""
    try:
        return git_lines(root, "merge-base", "HEAD", "master")[0]
    except (RuntimeError, IndexError):
        return "HEAD"


def changed_files(root, ref):
    """Repo-relative paths changed since `ref` (tracked, working tree against it) and untracked, sorted. Raises RuntimeError when git fails."""
    files = set(git_lines(root, "diff", "--name-only", ref))
    files |= set(git_lines(root, "ls-files", "--others", "--exclude-standard"))
    return sorted(files)


def production_dirs(name):
    """(function name, [source directories]) of the test `name`: `func_X` is in src/main and src/logo, `stNN_func_X` in src/ovl/stNN,
    `support_func_X` in src/ovl/support... A test not named for a function (`fntwins`, `card_pack`) gives (None, [])."""
    m = PREFIXED_RE.match(name)
    if m:
        return m.group(2), ["src/ovl/" + m.group(1)]
    m = PLAIN_RE.match(name)
    if m:
        return m.group(1), ["src/main", "src/logo"]
    return None, []


def _read(path):
    try:
        return Path(path).read_text(errors="replace")
    except OSError:
        return ""


def _ninja_statements(text):
    """(outputs, rule, explicit inputs, implicit inputs) of every `build` line of a build.ninja (`$` line continuations joined)."""
    for line in text.replace("$\n", " ").splitlines():
        if not line.startswith("build "):
            continue
        outs, _, rest = line[6:].partition(":")
        words = rest.split()
        if not words:
            continue
        explicit, implicit, seen_bar = [], [], False
        for w in words[1:]:
            if w in ("|", "||"):
                seen_bar = True
            else:
                (implicit if seen_bar else explicit).append(w)
        yield outs.split(), words[0], explicit, implicit


def _ninja_deps(root):
    """{object: [source, header, ...]} from `ninja -t deps` (the compiler's own list, kept by ninja after each compile)."""
    try:
        r = subprocess.run(["ninja", "-f", BUILD_NINJA, "-t", "deps"], cwd=str(root), capture_output=True, text=True)
    except OSError as e:
        raise GraphUnavailable(f"cannot run ninja ({e})")
    if r.returncode != 0:
        raise GraphUnavailable(f"`ninja -t deps` failed (exit {r.returncode})")
    deps, cur = {}, None
    for line in r.stdout.splitlines():
        if line.startswith("    "):
            if cur is not None:
                deps[cur].append(line.strip())
        elif ": #deps" in line:
            cur = line.split(": #deps")[0]
            deps[cur] = []
        else:
            cur = None
    return deps


class BuildGraph:
    """The translation units linked into `pc_functest` and what each depends on.

    `tus`: {source file: set of files it depends on, itself included} for every compiled unit reachable from the test program's link line
    (its objects, the libraries' members, the weakened and overlay-linked copies). Built from `build/pc/build.ninja` and `ninja -t deps`."""

    def __init__(self, root):
        root = Path(root)
        ninja = root / BUILD_NINJA
        if not ninja.is_file():
            raise GraphUnavailable(f"{BUILD_NINJA} is missing (make pc)")
        stmts = {}
        for outs, rule, explicit, implicit in _ninja_statements(ninja.read_text()):
            for o in outs:
                stmts[o] = (rule, explicit, implicit)
        top = "build/pc/pc_functest"
        if top not in stmts:
            raise GraphUnavailable(f"{BUILD_NINJA} has no {top}")
        deps = _ninja_deps(root)
        self.tus = {}
        seen, todo = set(), [top]
        while todo:
            node = todo.pop()
            if node in seen:
                continue
            seen.add(node)
            rule, explicit, implicit = stmts[node]
            if rule == "cc":
                if node not in deps or not deps[node]:
                    raise GraphUnavailable(f"no recorded dependencies for {node} (make pc)")
                src = explicit[0]
                self.tus.setdefault(src, {src}).update(deps[node])
                continue
            todo.extend(n for n in explicit + implicit if n in stmts and n.endswith((".o", ".a")))
        if not any(s.startswith(FUNCTEST_DIR + "/") for s in self.tus):
            raise GraphUnavailable("no test translation unit in the link of pc_functest")

    def affected(self, f):
        """The translation units that depend on file `f`."""
        return [src for src, d in self.tus.items() if f in d]

    def production_units(self, root, tests):
        """{test: set of production translation units defining the function it tests (empty: unknown)}. A source is claimed by the tests named
        for a function it defines in a directory the name allows."""
        defined = {}
        for src in self.tus:
            if src.startswith(FUNCTEST_DIR + "/") or not src.endswith(".c"):
                continue
            for name in set(DEFINED_RE.findall(_read(Path(root) / src))):
                defined.setdefault(name, set()).add(src)
        out = {}
        for t in tests:
            func, dirs = production_dirs(t)
            out[t] = {s for s in defined.get(func, ()) if any(s.startswith(d + "/") for d in dirs)} if func else set()
        return out


def is_code(f):
    return f.startswith(("include/", "src/")) and f.endswith(CODE_SUFFIXES)


def changed_tests(root, tests, changed, graph=None):
    """(the test names the changed files select, [changed files that select nothing], why every test must run or "").

    A non-empty third item means "run everything": a changed file belongs to a translation unit no test claims, or the build graph is
    unavailable while a code file changed. `graph` is a BuildGraph (default: read from `root`'s build)."""
    root = Path(root)
    tests = list(tests)
    chosen, unmapped = set(), []
    code = [f for f in changed if is_code(f)]
    for f in changed:
        if not is_code(f) and not f.startswith(NOTES) and not f.endswith(NOTE_SUFFIXES):
            unmapped.append(f)
    if not code:
        return chosen, unmapped, ""
    if graph is None:
        try:
            graph = BuildGraph(root)
        except GraphUnavailable as e:
            return set(), unmapped, f"the build graph is unavailable ({e}) and {len(code)} code file(s) changed"
    prod = graph.production_units(root, tests)
    claimed = {u for units in prod.values() for u in units}
    unknown = {t for t in tests if not prod[t]}
    for f in code:
        units = graph.affected(f)
        hit, untested = set(), False
        for u in units:
            if Path(u).parent == Path(FUNCTEST_DIR) and Path(u).stem in tests:
                hit.add(Path(u).stem)
            elif u in claimed:
                hit |= {t for t in tests if u in prod[t]} | unknown
            elif not u.startswith(PRODUCTION_DIRS):
                return set(), unmapped, f"{f} is part of {u}, shared code linked into every test (runtime, harness)"
            else:
                untested = True             # production code no test names: the tests of its callers cannot be told apart
        chosen |= hit
        if not hit and (untested or not units):
            unmapped.append(f)
    return chosen, unmapped, ""


def select(names, times, changed_names, slow_over):
    """(run, skipped): `names` split in the order given. skipped is [(name, seconds)]."""
    run, skipped = [], []
    for n in names:
        if n in changed_names or n not in times or times[n] <= slow_over:
            run.append(n)
        else:
            skipped.append((n, times[n]))
    return run, skipped
