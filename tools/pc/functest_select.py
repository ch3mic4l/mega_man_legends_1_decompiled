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
  - the translation unit(s) of the production function under test and every header that pulls in. The test is named for the function's C
    name, an address name or a descriptive one: `func_XXXXXXXX` or `Camera_reset_behind_player` is looked up in `src/main` and `src/logo`,
    `<dir>_<name>` (`st05_func_XXXXXXXX`, `support_Support_open_step`, `shl_02_Shl_initialize_aimed_shot`) in `src/ovl/<dir>` only
    (`main_<name>`, `logo_<name>` in `src/main`, `src/logo`), with a `_dbl` suffix ignored; a definition must exist there. A test that
    keeps the address name of a function renamed since (`st05_func_8010A9EC`) finds its new C name in the directory's symbol list
    (`config/symbols.us.ovl.st05.txt`: `St05_actor_shadow_step = 0x8010A9EC`).
A test not named for a function (`fntwins`, `card_pack`, `st05_orb_shift`: no such definition) has no known production file: it depends on
every non-test file. `python3 tools/pc/functest_select.py --unmapped [--binary B]` lists the registered tests (`B --list`, default
`build/pc/pc_functest`) that map to no definition.
A changed file selects the tests that depend on it. If it belongs to shared code linked into every test (anything outside the test files and the
production directories: the runtime, the harness `wraps.c`/`main.c`, the generated closure stubs), or the graph cannot be read while a code file
changed, EVERY function runs and the QUICK line says why. A header that only production files no test names include (or such a production
file itself) selects nothing for them, and so does a file in no linked unit (a header nothing includes); the runner lists those, because the
tests of their callers are only covered by the full run.
"""
import re
import subprocess
import sys
from pathlib import Path

FUNCTEST_DIR = "src/pc/functest"
BUILD_NINJA = "build/pc/build.ninja"
DEFINED_RE = re.compile(r"^[A-Za-z_][\w \t\*]*[ \t\*]([A-Za-z_]\w*)[ \t]*\(", re.M)
RETURN_POINTER_RE = re.compile(r"^[A-Za-z_][\w \t\*]*\(\s*\*\s*([A-Za-z_]\w*)\s*\(", re.M)
NOT_NAMES = {"if", "while", "for", "switch", "return", "sizeof", "else", "do", "case", "goto"}
SKIP_RE = re.compile(r"(?:\s+|/\*.*?\*/|//[^\n]*)*", re.S)  # whitespace and comments between a definition's `)` and its `{`


def _after_parameters(text, start):
    depth = 0
    for i in range(start, len(text)):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return SKIP_RE.match(text, i + 1).end()
    return len(text)


def defined_names(text):
    """Names with balanced parameters followed by a body, including functions returning
    a function pointer. Prototypes, calls and function-pointer objects do not define functions."""
    names = set()
    for pattern in (DEFINED_RE, RETURN_POINTER_RE):
        for m in pattern.finditer(text):
            if m.group(1) in NOT_NAMES:
                continue
            j = _after_parameters(text, m.end() - 1)
            if pattern is RETURN_POINTER_RE:
                if j >= len(text) or text[j] != ")":
                    continue
                j = SKIP_RE.match(text, j + 1).end()
                if j >= len(text) or text[j] != "(":
                    continue
                j = _after_parameters(text, j)
            if j < len(text) and text[j] == "{":
                names.add(m.group(1))
    return names
ADDRESS_RE = re.compile(r"^func_([0-9A-Fa-f]{8})$")
SYMBOL_RE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]{8})\s*;.*type:func", re.M)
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
    """The integration merge base, or HEAD when that branch is absent."""
    # Full runs import this module too, but do not select a branch or need its
    # configuration. Keep that dependency in the quick-tier path that uses it.
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    from branches import integration_branch

    try:
        return git_lines(root, "merge-base", "HEAD", integration_branch())[0]
    except (RuntimeError, IndexError):
        return "HEAD"


def changed_files(root, ref):
    """Repo-relative paths changed since `ref` (tracked, working tree against it) and untracked, sorted. Raises RuntimeError when git fails."""
    files = set(git_lines(root, "diff", "--name-only", ref))
    files |= set(git_lines(root, "ls-files", "--others", "--exclude-standard"))
    return sorted(files)


def production_dirs(name, overlays=()):
    """[(function name, [source directories])] the test `name` may be named for, most specific first: `<dir>_<rest>` for each overlay
    directory name in `overlays` (`st05`, `shl_02`, `support`) gives (`rest`, [src/ovl/<dir>]), `main_<rest>` / `logo_<rest>` give
    (`rest`, [src/main] / [src/logo]), and the whole name gives (`name`, [src/main, src/logo]). A `_dbl` suffix is dropped first. Which
    candidate is real is decided by the definitions (`BuildGraph.production_units`); `fntwins` or `card_pack` match none."""
    if name.endswith("_dbl"):
        name = name[:-4]
    out = []
    for d in sorted(overlays, key=len, reverse=True):
        if name.startswith(d + "_") and len(name) > len(d) + 1:
            out.append((name[len(d) + 1:], ["src/ovl/" + d]))
    for d in ("main", "logo"):
        if name.startswith(d + "_") and len(name) > len(d) + 1:
            out.append((name[len(d) + 1:], ["src/" + d]))
    out.append((name, ["src/main", "src/logo"]))
    return out


def symbol_file(d):
    """The symbol list (`config/symbols.us.*.txt`) of the production directory `d` (`src/main`, `src/logo`, `src/ovl/st05`)."""
    if d.startswith("src/ovl/"):
        return "config/symbols.us.ovl." + d[len("src/ovl/"):] + ".txt"
    return "config/symbols.us." + d[len("src/"):] + ".txt"


def renamed(root, func, dirs, cache):
    """The C names a test's address name `func_XXXXXXXX` now has in `dirs` (the symbol lists name a renamed function by its address), or []."""
    m = ADDRESS_RE.match(func)
    if not m:
        return []
    out = []
    for d in dirs:
        if d not in cache:
            cache[d] = {}
            for name, addr in SYMBOL_RE.findall(_read(Path(root) / symbol_file(d))):
                cache[d].setdefault(addr.upper(), []).append(name)
        out += [n for n in cache[d].get(m.group(1).upper(), []) if n != func]
    return out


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
            for name in defined_names(_read(Path(root) / src)):
                defined.setdefault(name, set()).add(src)
        overlays = {Path(s).parts[2] for s in self.tus if s.startswith("src/ovl/") and len(Path(s).parts) > 3}
        out, symbols = {}, {}
        for t in tests:
            out[t] = set()
            for func, dirs in production_dirs(t, overlays):
                found = set()
                for name in [func] + renamed(root, func, dirs, symbols):
                    found |= {s for s in defined.get(name, ()) if any(s.startswith(d + "/") for d in dirs)}
                if found:
                    out[t] = found
                    break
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


def registered_names(binary):
    """The registered test names, as the quick runners see them: `binary --list` (one name per line)."""
    out = subprocess.run([str(binary), "--list"], capture_output=True, text=True, timeout=60, check=True).stdout
    return [n.strip() for n in out.splitlines() if n.strip()]


def unmapped_tests(root, graph=None, names=None):
    """(the tests, sorted; those whose name maps to no production definition). `names` are the registered names (`pc_functest --list`,
    what the quick runners select by; m7-shlname1fix2 review: several tests per source and names that differ from their file stems);
    without them, the stems of the linked test units (`src/pc/functest/<name>.c`, the harness `main`/`wraps` left out)."""
    graph = graph or BuildGraph(root)
    if names is None:
        names = (Path(s).stem for s in graph.tus if Path(s).parent == Path(FUNCTEST_DIR) and Path(s).stem not in ("main", "wraps"))
    tests = sorted(set(names))
    prod = graph.production_units(root, tests)
    return tests, [t for t in tests if not prod[t]]


if __name__ == "__main__":
    import sys
    args = sys.argv[1:]
    if args[:1] != ["--unmapped"] or len(args) not in (1, 3) or (len(args) == 3 and args[1] != "--binary"):
        sys.exit("usage: functest_select.py --unmapped [--binary build/pc/pc_functest]   (run from the repo root after make pc; the\n"
                 "registered names of the binary's --list, default build/pc/pc_functest)")
    tests, bad = unmapped_tests(Path("."), names=registered_names(args[2] if len(args) == 3 else "build/pc/pc_functest"))
    for t in bad:
        print(t)
    print(f"functest_select: {len(tests)} tests, {len(tests) - len(bad)} mapped to a definition, {len(bad)} unmapped")
