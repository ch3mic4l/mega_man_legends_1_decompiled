"""The quick tier's choice of `pc_functest` functions (`make pc-test-quick`, `tools/pc/functest_par.py --quick`; docs/commands.md).

A function is RUN in the quick tier when
  1. its test or its production source changed since a base ref (`changed_tests`), or
  2. the last full run took `slow_over` seconds or less (`build/pc/functest-times.json`), or
  3. no time is recorded for it (a new test, or no times file yet: nothing is skipped without a measurement).
Every other function is SKIPPED and listed by the runner. Nothing here changes what the full run (`make pc-test`) does.

What "changed" means (`changed_files`): the files `git diff --name-only REF` names (working tree against the ref, staged and unstaged) plus
untracked ones. A changed `src/pc/functest/<test>.c` selects `<test>`; a changed functest header selects every test that includes it (through
other functest headers too); a changed production `.c` file under `src/main`, `src/logo` or `src/ovl/<stage>` selects the tests named for a
function it defines or declares (`func_8001F798` in `src/main`, `st05_func_80103B10` in `src/ovl/st05`, `support_func_801D81B0` in `src/ovl/support`...). Any
other changed file (include/ headers, the runtime, libgte...) selects nothing: the runner reports how many such files there were, because only
the full run covers them.
"""
import re
import subprocess
from pathlib import Path

FUNCTEST_DIR = "src/pc/functest"
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
PREFIXED_RE = re.compile(r"^([a-z0-9]+)_(func_[0-9A-Fa-f]{8})$")
DEF_RE_FMT = r"^[A-Za-z_][\w \t\*]*[ \t\*]{name}[ \t]*\("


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


def _stage_dir(prefix):
    return "src/ovl/" + prefix


def production_dirs(name):
    """(base function name, [source directories]) of the test `name`: `func_X` is in src/main and src/logo, `stNN_func_X` in src/ovl/stNN,
    `support_func_X` in src/ovl/support... A test not named for a function (`fntwins`, `card_pack`) has none."""
    m = PREFIXED_RE.match(name)
    if m:
        return m.group(2), [_stage_dir(m.group(1))]
    if re.match(r"^func_[0-9A-Fa-f]{8}$", name):
        return name, ["src/main", "src/logo"]
    return None, []


def defines(text, func):
    return re.search(DEF_RE_FMT.format(name=re.escape(func)), text, re.M) is not None


def _read(path):
    try:
        return Path(path).read_text(errors="replace")
    except OSError:
        return ""


def header_users(root, tests):
    """{functest header file name: set of test names that include it, directly or through other functest headers}."""
    fdir = Path(root) / FUNCTEST_DIR
    direct = {}
    for p in sorted(fdir.glob("*.h")) + [fdir / (t + ".c") for t in tests]:
        if p.is_file():
            direct[p.name] = {Path(i).name for i in INCLUDE_RE.findall(_read(p)) if (fdir / i).is_file()}
    users = {}

    def reach(f, seen):
        for h in direct.get(f, ()):
            if h not in seen:
                seen.add(h)
                reach(h, seen)
        return seen

    for t in tests:
        for h in reach(t + ".c", set()):
            users.setdefault(h, set()).add(t)
    return users


def changed_tests(root, tests, changed):
    """(set of the test names the changed files select, [changed files that select nothing])."""
    root = Path(root)
    tests = list(tests)
    chosen, unmapped = set(), []
    users = None
    for f in changed:
        p = Path(f)
        hit = set()
        if f.startswith(FUNCTEST_DIR + "/"):
            if p.suffix == ".c" and p.stem in tests:
                hit.add(p.stem)
            elif p.suffix == ".h":
                users = users if users is not None else header_users(root, tests)
                hit |= users.get(p.name, set())
        elif p.suffix == ".c" and (root / f).is_file():
            text = _read(root / f)
            for t in tests:
                func, dirs = production_dirs(t)
                if func and any(f.startswith(d + "/") for d in dirs) and defines(text, func):
                    hit.add(t)
        if hit:
            chosen |= hit
        elif not (f.startswith(FUNCTEST_DIR + "/") and p.name == "main.c") and not f.startswith(("docs/", "tests/", ".team/", "handoffs/")) \
                and not f.endswith((".md", ".txt", ".yaml", ".yml", ".json")):
            unmapped.append(f)
    return chosen, unmapped


def select(names, times, changed_names, slow_over):
    """(run, skipped): `names` split in the order given. skipped is [(name, seconds)]."""
    run, skipped = [], []
    for n in names:
        if n in changed_names or n not in times or times[n] <= slow_over:
            run.append(n)
        else:
            skipped.append((n, times[n]))
    return run, skipped
