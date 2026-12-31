"""tools/mjs/gate.py (m7-slmjs1 r1; session-log review 2026-12-07 item 1b and 1d): the gate job command it builds (checks per
kind, sizes, key, the branchclash fetch of the other tips, the pytest and mergetests selection) and the job script's verdict
lines, without submitting anything."""
import json
import os
import random
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
# gate.py adds its own ROOT's folders; a test that points ROOT at a made-up repository needs the real ones here, whatever ran before it
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import gate  # noqa: E402
import test_gitrec_guard  # noqa: E402

B, R = "b" * 40, "a" * 40


def names(checks):
    return [n for n, _c in checks]


@pytest.mark.parametrize("cmd", ["tools/x.py --range A B", "./tools/x.py"])
def test_pair_bare_script(cmd):
    assert gate.pair(cmd) == (cmd, f"{gate.PY} {cmd}")


@pytest.mark.parametrize("cmd", [f"{gate.PY} tools/x.py", "make check", "git status", f"{gate.PY} tools/x.py | tail",
                                 "make check && git status | tail -n 3", "mytools/x.py", "tools/x.pyc"])
def test_pair_other_commands(cmd):
    assert gate.pair(cmd) == (cmd, cmd)


PY = gate.PY
# the gatepy2 review's two commands, exact (MJS probe 261215-023613-c65dc8)
REVIEW1 = "printf '%s\\n' \"$(printf '%s' \"a|tools/x.py b\")\""
REVIEW2 = "echo ok|tools/x.py>out"


@pytest.mark.parametrize("cmd, want", [
    # m7-gatepy2 (gatepy1 review P3): a piped bare tool got no interpreter and failed exit 126
    ("tools/extentlint.py --range A B | tail -n 5", f"{PY} tools/extentlint.py --range A B | tail -n 5"),
    ("make check && tools/x.py", f"make check && {PY} tools/x.py"),
    ("a && tools/x.py", f"a && {PY} tools/x.py"),
    ("git status; ./tools/x.py -q || tools/y.py", f"git status; {PY} ./tools/x.py -q || {PY} tools/y.py"),
    ("tools/x.py 2>&1 | tools/y.py", f"{PY} tools/x.py 2>&1 | {PY} tools/y.py"),
    ("make 2>&1 |& tools/y.py &>out; tools/z.py", f"make 2>&1 |& {PY} tools/y.py &>out; {PY} tools/z.py"),
    ("tools/x.py >| tools/y.py", f"{PY} tools/x.py >| tools/y.py"),
    # m7-gatepy2fix1 (gatepy2 review P2 2): an unquoted redirect ends the tool word, spaced or not
    (REVIEW2, f"echo ok|{PY} tools/x.py>out"),
    ("tools/x.py<input | tail", f"{PY} tools/x.py<input | tail"),
    ("tools/x.py>out", f"{PY} tools/x.py>out"),
    ("a; tools/x.py>>log", f"a; {PY} tools/x.py>>log"),
    ("tools/x.py&>all | tools/y.py", f"{PY} tools/x.py&>all | {PY} tools/y.py"),
    ("tools/x.py 2>err", f"{PY} tools/x.py 2>err"),
    ("a | tools/x.py 2>err >out", f"a | {PY} tools/x.py 2>err >out"),
])
def test_pair_prefixes_each_stage(cmd, want):
    assert gate.pair(cmd) == (cmd, want)


@pytest.mark.parametrize("cmd, want", [
    # quoted text is an argument, never a stage
    ('git grep "tools/x.py | y"', 'git grep "tools/x.py | y"'),
    ("echo 'a && tools/x.py; tools/y.py'", "echo 'a && tools/x.py; tools/y.py'"),
    ('tools/x.py "a | tools/y.py" | tail', f'{PY} tools/x.py "a | tools/y.py" | tail'),
    ('echo "a \\" | tools/y.py" && tools/z.py', f'echo "a \\" | tools/y.py" && {PY} tools/z.py'),
    ("echo a\\|tools/x.py", "echo a\\|tools/x.py"),
    # already prefixed stages stay as they are
    (f"{PY} tools/x.py | {PY} tools/y.py && tools/z.py", f"{PY} tools/x.py | {PY} tools/y.py && {PY} tools/z.py"),
    # constructs the scanner does not follow: rewritten only up to them (the leading stage is still a command position)
    ("tools/x.py && (tools/y.py)", f"{PY} tools/x.py && (tools/y.py)"),
    ("tools/x.py $(git rev-parse HEAD) | tools/y.py", f"{PY} tools/x.py $(git rev-parse HEAD) | tools/y.py"),
    ("a | tools/x.py # | tools/y.py", f"a | {PY} tools/x.py # | tools/y.py"),
    ("echo 'open | tools/x.py", "echo 'open | tools/x.py"),
    # m7-gatepy2fix1 (gatepy2 review P2 1): a substitution or ${...} inside "..." has its own quotes: the scan stops there
    (REVIEW1, REVIEW1),
    ('echo "$(echo "x $(echo "a|tools/x.py") y" | cat)" | tools/y.py',
     'echo "$(echo "x $(echo "a|tools/x.py") y" | cat)" | tools/y.py'),
    ('tools/x.py "$(echo "a|tools/y.py")" | tools/z.py', f'{PY} tools/x.py "$(echo "a|tools/y.py")" | tools/z.py'),
    ('echo "`echo "a|tools/x.py"`"', 'echo "`echo "a|tools/x.py"`"'),
    ("echo `echo a|tools/x.py`", "echo `echo a|tools/x.py`"),
    ('tools/x.py `date` | tools/y.py', f'{PY} tools/x.py `date` | tools/y.py'),
    ('echo "${v:-"a|tools/x.py"}"', 'echo "${v:-"a|tools/x.py"}"'),
    ("echo $'a\\'|tools/x.py b'", "echo $'a\\'|tools/x.py b'"),
    # escaped substitution openers inside "..." are literal text: the scan goes on past them
    ('echo "\\$(a" | tools/x.py', f'echo "\\$(a" | {PY} tools/x.py'),
])
def test_pair_quotes_and_unparsed_left_alone(cmd, want):
    assert gate.pair(cmd) == (cmd, want)


@pytest.mark.parametrize("cmd", [
    REVIEW1,
    'echo "$(echo "x $(echo "a|tools/x.py") y" | cat)"',
    'echo "`echo "a|tools/x.py"`"',
])
def test_pair_substitution_output_unchanged(cmd):
    """gatepy2 review P2 1: the command text and what it prints stay the same (bash runs both; nothing calls tools/x.py)."""
    _name, got = gate.pair(cmd)
    assert got == cmd
    run = [subprocess.run(["bash", "-c", c], capture_output=True, text=True, check=True).stdout for c in (cmd, got)]
    assert run[0] == run[1] and "a|tools/x.py" in run[0]


def test_pair_named_piped_keeps_its_name():
    assert gate.pair(("ext", "tools/x.py | tail")) == ("ext", f"{PY} tools/x.py | tail")


def test_pair_named_script():
    assert gate.pair(("range check", "tools/x.py")) == ("range check", f"{gate.PY} tools/x.py")


def test_commit_gate_is_make_check_and_the_guard_where_rev_has_it(monkeypatch):
    assert names(gate.steps("commit", "mml-m7-x-r1", None, R, [], [], [])) == ["make check"]        # R holds no guard
    monkeypatch.setattr(gate, "has_guard", lambda rev: rev == R)
    got = gate.steps("commit", "mml-m7-x-r1", None, R, [], [], ["tools/routelint.py"])             # no BASE, no file list
    assert names(got) == ["make check", "tab-split guard", "tools/routelint.py"]
    assert "make expected" not in names(gate.expected_first(got))


def test_the_guard_is_looked_up_at_the_revision(monkeypatch):
    seen = []
    monkeypatch.setattr(gate, "git", lambda *a, **_k: seen.append(a) or gate.GITREC_GUARD)
    assert gate.has_guard(R) and seen == [("ls-tree", "--name-only", R, "--", gate.GITREC_GUARD)]
    for nothing in ("", None):
        monkeypatch.setattr(gate, "git", lambda *_a, **_k: nothing)
        assert not gate.has_guard(R)


def test_a_new_tab_split_fails_the_commit_gate(tmp_path, monkeypatch):
    """The commit gate's own script, make check replaced, over a copy of the guard and the files it allows: clean, then one new split."""
    for rel in {".gitmodules", gate.GITREC_GUARD, *(f for f, _function in test_gitrec_guard.ALLOWED)}:
        (tmp_path / rel).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(ROOT / rel, tmp_path / rel)
    monkeypatch.setattr(gate, "has_guard", lambda _rev: True)
    checks = [(n, "true" if n == "make check" else c.replace(PY, sys.executable)) for n, c in gate.steps("commit", "t", None, R, [], [], [])]
    run = lambda: subprocess.run(["bash", "-c", gate.script(checks)], cwd=tmp_path, capture_output=True, text=True)  # noqa: E731
    r = run()
    assert r.returncode == 0 and "gate: 2/2 passed" in r.stdout, r.stdout + r.stderr
    (tmp_path / "tools" / "new_reader.py").write_text('def f(out):\n    return out.split("\\t")\n')
    r = run()
    assert r.returncode == 1 and "gate: tab-split guard: FAIL" in r.stdout and "gate: 1/2 passed" in r.stdout
    assert "tools/new_reader.py: f: 1 split(s) at a tab, 0 allowed" in r.stdout


def test_tip_gate_checks_in_order_quick_first():
    files = ["tools/x.py", "tests/test_x.py", "docs/a.md"]
    tips = [("mml1-1.0", "1" * 40), ("lane3", "3" * 40)]
    got = names(gate.steps("tip", "mml-m7-x-r1", B, R, files, tips, ["tools/routelint.py"]))
    # `vk compile` (m7-gatevk20a) and `windows build` (m7-wingate20a): B and R are no revisions of this repository, so the
    # census cannot be read for tests/test_x.py / tools/x.py and both steps fail closed and run.
    assert got == ["make check", "make pc-check", "make hygiene", "git diff --check", "claimslint", "branchclash", "pytest",
                   "vk compile", "windows build", "make mergetests-range", "tools/routelint.py"]


def test_mergeloss_reads_the_range_and_a_merge_commit(monkeypatch):
    monkeypatch.setattr(gate, "has_mergeloss", lambda rev: rev == R)
    tip = gate.steps("tip", "t", B, R, [], [], [])
    assert names(tip)[-2:] == ["claimslint", "mergeloss"]
    assert dict(tip)["mergeloss"] == f"{PY} tools/mergeloss.py --range {B}..{R}"
    assert dict(gate.steps("tip", "t", B, R, [], [], [], side="c" * 40))["mergeloss"].endswith(f"{B}..{R} --integration {'c' * 40}")
    assert "mergeloss" in names(gate.steps("final", "t", B, R, [], [], []))
    for merge in (False, True):
        monkeypatch.setattr(gate, "is_merge", lambda rev, m=merge: m and rev == R)
        got = gate.steps("commit", "t", None, R, [], [], ["x"])
        assert names(got) == ["make check"] + ["mergeloss"] * merge + ["x"]
    assert dict(got)["mergeloss"] == f"{PY} tools/mergeloss.py --commit {R}"
    monkeypatch.setattr(gate, "has_mergeloss", lambda _rev: False)
    assert "mergeloss" not in names(gate.steps("tip", "t", B, R, [], [], []))


def test_a_merge_and_the_tool_are_looked_up_at_the_revision():
    git = lambda *a: subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True).stdout.strip()  # noqa: E731
    merge = git("rev-list", "--merges", "-n", "1", "HEAD")
    if merge:                                                       # a history without one (an archive copy) has nothing to look up
        assert gate.is_merge(merge)
        assert not gate.is_merge(git("rev-list", "--no-merges", "-n", "1", "HEAD"))
    seen = []
    with pytest.MonkeyPatch.context() as mp:
        mp.setattr(gate, "git", lambda *a, **_k: seen.append(a) or "tools/mergeloss.py")
        assert gate.has_mergeloss(R) and seen == [("ls-tree", "--name-only", R, "--", "tools/mergeloss.py")]
        for nothing in ("", None):
            mp.setattr(gate, "git", lambda *_a, **_k: nothing)
            assert not gate.has_mergeloss(R) and not gate.is_merge(R)


def test_a_missing_tool_is_said(monkeypatch, capsys):
    old = subprocess.run(["git", "rev-list", "-n", "1", "HEAD", "--", "Makefile"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    if not old:
        pytest.skip("no git history here")
    for has in (True, False):
        monkeypatch.setattr(gate, "has_mergeloss", lambda _rev, h=has: h)
        assert gate.main(["--task", "mml-m7-x-r1", "--kind", "commit", "--rev", old, "--dry-run"]) == 0
        assert ("its merges are not read for lost lines" in capsys.readouterr().err) is not has


@pytest.mark.parametrize("path, want", [("src/pc/runtime/hooks.c", 1), ("src/pc/runtime/hooks.h", 1), ("include/pc_hooks.h", 1),
                                        ("src/pc/game/pc_main.c", 1), ("tools/pc/configure_pc.py", 1), ("src/pc/runtime/clock.c", 0),
                                        ("src/pc/runtime/hooks_x/a.c", 0), ("include/pc_hooks_h", 0)])
def test_the_function_tests_objects_are_built_for_the_hook_files(path, want):
    got = names(gate.steps("tip", "t", B, R, [path], [], []))
    assert got.count("functest objects") == want
    assert "functest objects" not in names(gate.steps("final", "t", B, R, [path], [], []))      # pc-test builds them
    assert "functest objects" not in names(gate.steps("commit", "t", None, R, [path], [], []))


def test_final_gate_runs_the_long_suites_last():
    got = names(gate.steps("final", "t", B, R, [], [], ["x"]))
    assert got[-3:] == ["x", "make pc-test", "make pc-san-test"]


def test_branchclash_fetches_the_other_tips_first():
    tips = [("mml1-1.0", "1" * 40), ("lane3", "3" * 40), ("lane6", "6" * 40)]
    cmd = dict(gate.steps("tip", "t", B, R, [], tips, []))["branchclash"]
    assert cmd.startswith(f"git fetch -q --no-tags origin {'1' * 40} {'3' * 40} {'6' * 40} && ")
    assert f"--master {'1' * 40} --branches {'3' * 40},{'6' * 40}" in cmd and f"--base {B}" in cmd


def test_no_tips_no_branchclash_and_no_tests_no_pytest():
    got = names(gate.steps("tip", "t", B, R, ["docs/a.md", "tools/x.py"], [], []))
    assert "branchclash" not in got and "pytest" not in got and "make mergetests-range" not in got


def test_mergetests_when_config_changes():
    assert "make mergetests-range" in names(gate.steps("tip", "t", B, R, ["config/a.yaml"], [], []))


def test_claimslint_range_names_the_task():
    assert dict(gate.steps("tip", "mml-m7-x-r1", B, R, [], [], []))["claimslint"] == (
        f".venv/bin/python tools/claimslint.py --range {B}..{R} --task mml-m7-x-r1")


@pytest.mark.parametrize("kind,size", [("commit", ("4", "8G", "15m")), ("tip", ("4", "12G", "90m")),
                                       ("final", ("8", "16G", "4h"))])
def test_sizes_and_key(kind, size):
    argv = gate.run_argv(kind, "m7-x-r1", R, "true")
    assert argv[:5] == [".venv/bin/python", "tools/mjs/run.py", R, "--game-data", "-d"]
    i = argv.index("-c")
    assert tuple(argv[i + 1:i + 6:2]) == size
    assert argv[argv.index("--key") + 1] == f"mml-m7-x-r1-gate-{kind}-{R[:12]}-{gate.plan_digest('true')}"
    assert argv[-3:] == ["bash", "-c", "true"]


def test_only_a_large_tip_asks_for_eight_cores_below_final():
    for kind in ("commit", "tip"):
        assert int(gate.SIZES[kind][0]) <= 4
    for kind, half, want in (("tip", None, gate.TIP_LARGE), ("tip", "home", gate.TIP_LARGE), ("tip", "code", gate.CODE_SIZES["tip"])):
        argv, plain = gate.run_argv(kind, "t", R, "true", half, size=gate.TIP_LARGE), gate.run_argv(kind, "t", R, "true", half)
        assert gate.argv_size(argv) == want
        assert argv[argv.index("--key"):] == plain[plain.index("--key"):]


# --- m7-gatecarry20a: the size of a tip gate -----------------------------------------------------------------------------------
sys.path.insert(0, str(ROOT / "tools" / "orch"))
import mergetests  # noqa: E402

MT_STEP = [("make mergetests-range", f"make mergetests-range BASE={B}")]


def test_the_count_is_the_selection_itself():
    """Twin: random ranges over this tree's own files and tests, against the function the job runs."""
    tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT, text=True).split("\0")[:-1]
    texts = {p: (ROOT / p).read_text(errors="replace") for p in tracked if mergetests.TEST.fullmatch(p)}
    rng, sizes = random.Random(20251225), set()
    areas = [tracked, [p for p in tracked if p.startswith("tools/")], [p for p in tracked if p.startswith("config/")],
             [p for p in tracked if p.startswith("tests/")]]
    for n in (0, 1, 1, 2, 3, 5, 8):
        for area in areas:
            paths = rng.sample(area, n) + ["tests/test_deleted.py", "gone/README.md"][:n]
            tests = dict(rng.sample(sorted(texts.items()), 120))
            want = set(mergetests.select(paths, tests))
            assert gate.picked(paths, tests) == want, paths
            sizes.add(len(want))
    assert len(sizes) > 3 and max(sizes) > 3     # not all empty or alike; far below what any tree gives, so another file cannot turn it red
    every = {t: texts[t] for t in sorted({*mergetests.SCANS, *mergetests.EXCLUDED} & set(texts))}      # the rules by list
    for paths in (["src/main/none.c"], ["tools/none.py"], ["docs/none.md"], ["include/none.h"], sorted(mergetests.EXCLUDED)):
        assert gate.picked(paths, every) == set(mergetests.select(paths, every)), paths
    for suite in sorted(mergetests.EXCLUDED):               # a path only an excluded suite names selects nothing; the suite itself, changed, does
        alone = {suite: "tools/orch/named_here.sh"}
        assert gate.picked(["tools/orch/named_here.sh"], alone) == set(mergetests.select(["tools/orch/named_here.sh"], alone)) == set()
        assert gate.picked([suite], alone) == set(mergetests.select([suite], alone)) == {suite}


@pytest.mark.parametrize("n, large", [(0, False), (gate.LARGE_FROM - 1, False), (gate.LARGE_FROM, True), (400, True)])
def test_the_border_of_a_large_tip(n, large):
    size, line = gate.tip_size(MT_STEP, B, R, lambda base, rev: range(n) if (base, rev) == (B, R) else 1 / 0)
    assert size == (gate.TIP_LARGE if large else None)
    assert line.startswith("gate: size: large (-c 8 -m 16G -t 150m): " if large else "gate: size: ordinary (-c 4 -m 12G -t 90m): ")
    assert f"selects {n} test files" in line


def test_a_tip_without_merge_tests_is_ordinary_and_one_that_cannot_be_counted_is_large(monkeypatch):
    assert gate.tip_size([("make check", "make check")], B, R, lambda *_: 1 / 0)[0] is None
    size, line = gate.tip_size(MT_STEP, B, R)                                  # B and R name no commit: git's own failure
    assert size == gate.TIP_LARGE and "cannot count" in line
    real = subprocess.run
    for child, out in (("diff", None), ("ls-tree", None), ("cat-file", None), ("ls-tree", b"not a record\0"),
                       ("cat-file", b""), ("cat-file", b"0" * 40 + b" missing\n")):
        def run(args, **kw):
            if args[1] != child:
                return real(args, **kw)
            if out is None:
                raise subprocess.CalledProcessError(128, args)
            return subprocess.CompletedProcess(args, 0, out, b"")
        with monkeypatch.context() as mp:
            mp.setattr(gate.subprocess, "run", run)
            size, line = gate.tip_size(MT_STEP, "HEAD", "HEAD")
        assert size == gate.TIP_LARGE and "cannot count" in line, (child, out)
    assert gate.tip_size(MT_STEP, "HEAD", "HEAD")[0] is None                   # the same range, nothing failing


@pytest.fixture
def lane(tmp_path, monkeypatch):
    """A repository whose lane changes `tools/x.py`, named by COUNT tests; gate.main() on it with a fake MJS that, as the real one,
    refuses a key it knows with another size."""
    import test_mjs_rerunfail as rf
    root = tmp_path / "lane"

    def git(*args):
        return subprocess.check_output(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=root, text=True).strip()

    def make(count):
        (root / "tests").mkdir(parents=True)
        (root / "tools").mkdir()
        (root / "tools/x.py").write_text("a = 1\n")
        for i in range(count):
            (root / f"tests/test_n{i}.py").write_text("import x\n")
        (root / "tests/test_other.py").write_text("import y\n")
        git("init", "-q", "-b", "lane")
        git("add", "-A")
        git("commit", "-q", "-m", "base")
        base = git("rev-parse", "HEAD")
        (root / "tools/x.py").write_text("a = 2\n")
        (root / "tests/helper.txt").write_text("a tests/ path brings the merge tests\n")
        git("add", "-A")
        git("commit", "-q", "-m", "tip")
        monkeypatch.setattr(gate, "ROOT", root)
        monkeypatch.setattr(gate, "vk_needed", lambda *_a: False)
        monkeypatch.setattr(gate, "win_needed", lambda *_a: False)
        monkeypatch.setattr(gate, "publish_tips", lambda tips: tips)
        monkeypatch.setattr(gate, "other_tips", lambda _current: [])
        mjs, plans = rf.gate_host(tmp_path, monkeypatch)
        plain, sizes = mjs.submit, {}

        def submit(argv):
            key = argv[argv.index("--key") + 1]
            assert sizes.setdefault(key, gate.argv_size(argv)) == gate.argv_size(argv), "KeyConflict"
            return plain(argv)
        mjs.submit = submit
        return base, mjs, plans, lambda *extra: gate.main(["--task", "mml-m7-x-r1", "--kind", "tip", "--base", base, *extra])
    return make


@pytest.mark.parametrize("count, word", [(gate.LARGE_FROM - 1, "ordinary"), (gate.LARGE_FROM, "large")])
def test_a_tip_gate_is_submitted_at_the_size_of_its_range_once(lane, capsys, count, word):
    base, mjs, plans, main = lane(count)
    want = gate.TIP_LARGE if word == "large" else gate.SIZES["tip"]
    dry = subprocess.run([sys.executable, str(ROOT / "tools/orch/mergetests.py"), "--base", base, "--dry-run"], cwd=gate.ROOT,
                         capture_output=True, text=True)                       # what the job's step says it selects
    assert dry.returncode == 0 and dry.stdout.count("mergetests: selected ") == count
    assert main() == 0
    assert f"gate: size: {word} (" in capsys.readouterr().out and gate.argv_size(mjs.seen[0]) == want
    assert main() == 0 and main("--rerun-failed") == 0
    [path] = plans.glob("*.json")
    [(key, jobs)] = mjs.jobs.items()
    assert len(jobs) == 1                                                      # live: the same job each time
    jobs[-1] = (jobs[-1][0], "failed")
    assert main("--rerun-failed") == 0
    assert len(jobs) == 2 and gate.argv_size(mjs.seen[-1]) == want and [path] == list(plans.glob("*.json"))
    half = json.loads(path.read_text())["halves"][0]
    assert half["key"] == key and half["job"] == jobs[-1][0]


def test_a_plan_saved_at_another_size_is_rerun_at_that_size_under_its_key(lane, monkeypatch, capsys):
    """A plan from before this change (or before the selection's rule changed): the small job timed out, the range counts as large."""
    _base, mjs, plans, main = lane(gate.LARGE_FROM)
    with monkeypatch.context() as mp:
        mp.setattr(gate, "TIP_LARGE", gate.SIZES["tip"])
        assert main() == 0
    [(_key, jobs)] = mjs.jobs.items()
    jobs[-1] = (jobs[-1][0], "failed")
    capsys.readouterr()
    assert main("--rerun-failed") == 0
    out = capsys.readouterr().out
    assert "gate: size: the saved plan's single half keeps -c 4 -m 12G -t 90m" in out
    assert len(jobs) == 2 and gate.argv_size(mjs.seen[-1]) == gate.SIZES["tip"] and len(list(plans.glob("*.json"))) == 1


def test_the_size_changes_no_check_and_no_key():
    halves = [(None, [("make check", "make check"), *MT_STEP])]
    (rec, small), (rec2, large) = (gate.build_plan("t", "tip", R, halves, "why", size=s) for s in (None, gate.TIP_LARGE))
    assert rec == rec2 and gate.argv_size(small[0][2]) != gate.argv_size(large[0][2])
    assert small[0][1] == large[0][1] and small[0][2][-1] == large[0][2][-1]


@pytest.mark.parametrize("task,want", [
    ("mml-m7-x-r1", "m7-x-r1"),
    ("m7-x r1", "m7-x-r1"),
    ("m7-x-r2", "m7-x-r2"),
    ("mml-m7-x r1", "m7-x-r1"),
    ("m7-foo_bar-r12", "m7-foo_bar-r12"),
    ("  m7-x-r1  ", "m7-x-r1"),
])
def test_slug(task, want):
    assert gate.slug(task) == want


@pytest.mark.parametrize("bad", ["rel51", "m7-rel51", "m7-x-r", "m7-x-r1 extra", "x; rm -rf /", ""])
def test_slug_refuses_non_claimslint_task_ids(bad, monkeypatch):
    def nothing(*a, **k):
        raise AssertionError("a refused task id must not publish, stage or submit")
    monkeypatch.setattr(gate, "publish_tips", nothing)
    monkeypatch.setattr(gate, "stage_briefs", nothing)
    with pytest.raises(SystemExit) as exc:
        gate.main(["--task", bad, "--kind", "final", "--base", B, "--rev", R, "--dry-run"])
    assert str(exc.value) == f"gate: --task {bad}: want mml-m7-NAME-rN, m7-NAME-rN or 'm7-NAME rN'"


def test_script_runs_every_check_and_reports_each(tmp_path):
    body = gate.script([("one", "true"), ("two", "false | true"), ("three", "exit 3"), ("four's", "echo hi")])
    r = subprocess.run(["bash", "-c", body], capture_output=True, text=True, cwd=tmp_path)
    lines = [x for x in r.stdout.splitlines() if x.startswith("gate: ") and ">>>" not in x]
    assert lines == ["gate: one: PASS", "gate: two: FAIL (exit 1)", "gate: three: FAIL (exit 3)", "gate: four's: PASS",
                     "gate: 2/4 passed"]
    assert r.returncode == 1


def test_script_exit_zero_when_all_pass(tmp_path):
    r = subprocess.run(["bash", "-c", gate.script([("a", "true")])], capture_output=True, text=True, cwd=tmp_path)
    assert r.returncode == 0 and r.stdout.splitlines()[-1] == "gate: 1/1 passed"


def test_dry_run_submits_nothing(capsys, monkeypatch):
    def no_submit(*a, **k):
        raise AssertionError("dry run must not submit or publish")
    monkeypatch.setattr(gate, "publish_tips", no_submit)
    import codesnap
    monkeypatch.setattr(codesnap, "resolve", lambda *_a, **_k: None)   # no snapshot: the one home job
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    real_run = subprocess.run

    def guarded(args, *a, **k):
        if args[:2] == [gate.PY, "tools/mjs/run.py"]:
            raise AssertionError("dry run must not call run.py")
        return real_run(args, *a, **k)
    monkeypatch.setattr(gate.subprocess, "run", guarded)
    assert gate.main(["--task", "mml-m7-x-r1", "--kind", "commit", "--dry-run"]) == 0
    out = capsys.readouterr().out
    assert "gate: dry run, nothing submitted" in out and f"--key mml-m7-x-r1-gate-commit-{head[:12]}-" in out
    assert "gate: check make check" in out


@pytest.mark.parametrize("cmd", [".venv/bin/python tools/namepreflight.py 2b64e7e558..1d4762bb24",
                                 "cd x && python3 namepreflight.py A..B --evidence"])
def test_also_namepreflight_is_refused_before_anything_runs(cmd, capsys, monkeypatch):
    # m7-scratchwork1fix2: in the gate job's clone it failed `mml1-1.0: not a commit` (MJS 261213-072523-a76b87)
    def nothing(*a, **k):
        raise AssertionError("a refused gate must not publish, stage or submit")
    monkeypatch.setattr(gate, "publish_tips", nothing)
    monkeypatch.setattr(gate, "stage_briefs", nothing)
    assert gate.main(["--task", "mml-m7-x-r1", "--kind", "tip", "--base", "HEAD", "--also", "make hygiene",
                      "--also", cmd, "--dry-run"]) == 2
    err = capsys.readouterr().err
    assert "namepreflight cannot run in a gate job" in err and "tools/mjs/namepreflight_job.py BASE..TIP" in err


@pytest.mark.parametrize("cmd", [".venv/bin/python tools/mjs/namepreflight_job.py --collect J", "grep namepreflight.pyc x"])
def test_other_also_commands_naming_namepreflight_are_kept(cmd):
    assert not gate.NAMEPREFLIGHT.search(cmd)


def test_tip_needs_base(capsys):
    with pytest.raises(SystemExit):
        gate.main(["--task", "mml-m7-x-r1", "--kind", "tip", "--dry-run"])
    assert "--kind tip needs --base" in capsys.readouterr().err


@pytest.mark.parametrize("rc", [0, 2])
def test_make_check_step_keeps_the_summary_line_and_makes_status(tmp_path, rc):
    """The census line checksummary reads survives 100 lines of notes after it (a plain `| tail -n 40` cut it), and the
    step's status is make's."""
    (tmp_path / "bin").mkdir()
    fake = tmp_path / "bin" / "make"
    fake.write_text("#!/bin/sh\necho 'make check: all 12 files byte-identical (EXEs, payloads, archives)'\n"
                    f"i=0; while [ $i -lt 100 ]; do echo \"absrefs: note: $i\"; i=$((i+1)); done\nexit {rc}\n")
    fake.chmod(0o755)
    env = {"PATH": f"{tmp_path / 'bin'}:/usr/bin:/bin", "TMPDIR": str(tmp_path)}
    r = subprocess.run(["bash", "-o", "pipefail", "-c", dict(gate.steps("commit", "t", None, R, [], [], []))["make check"]],
                       capture_output=True, text=True, env=env)
    assert r.returncode == rc
    lines = r.stdout.splitlines()
    assert lines[0].startswith("make check: all 12 files byte-identical") and lines.count(lines[0]) == 1
    assert lines[-1] == "absrefs: note: 99" and len(lines) == 31


# m7-slmjs1fix1 (slmjs1 r1 review P2 #1): the key carries a digest of the effective script, so a changed plan at the same
# revision is a new MJS job instead of a KeyConflict (MJS `_same` compares the command).
def key_of(kind="tip", base=B, tips=(("mml1-1.0", "1" * 40), ("lane3", "3" * 40)), also=("tools/routelint.py",),
           files=("tools/x.py",)):
    body = gate.script(gate.steps(kind, "m7-x-r1", base, R, list(files), list(tips), list(also)))
    argv = gate.run_argv(kind, "m7-x-r1", R, body)
    return argv[argv.index("--key") + 1]


def test_key_same_plan_same_key():
    assert key_of() == key_of()
    assert key_of().startswith(f"mml-m7-x-r1-gate-tip-{R[:12]}-")


@pytest.mark.parametrize("change", [
    {"also": ("tools/routelint.py", "tools/formlint.py --range BASE")},
    {"also": ()},
    {"base": "c" * 40},
    {"tips": (("mml1-1.0", "1" * 40), ("lane3", "4" * 40))},
    {"tips": (("mml1-1.0", "1" * 40), ("lane3", "3" * 40), ("lane6", "6" * 40))},
])
def test_key_changes_with_the_plan(change):
    assert key_of(**change) != key_of()


# m7-slmjs1fix1 (slmjs1 r1 review P2 #2): a test file the range deletes never reaches pytest; a deletion still triggers
# mergetests.
def test_deleted_test_left_out_survivor_kept():
    files = ["tests/test_gone.py", "tests/test_kept.py"]
    cmd = dict(gate.steps("tip", "t", B, R, files, [], [], gone=["tests/test_gone.py"]))
    assert "tests/test_kept.py" in cmd["pytest"] and "tests/test_gone.py" not in cmd["pytest"]
    assert "make mergetests-range" in cmd


def test_deletion_only_range_no_pytest_but_mergetests():
    got = names(gate.steps("tip", "t", B, R, ["tests/test_gone.py"], [], [], gone=["tests/test_gone.py"]))
    assert "pytest" not in got and "make mergetests-range" in got


def test_deleted_and_changed_read_from_git(tmp_path, monkeypatch):
    def g(*args):
        return subprocess.run(["git", *args], cwd=tmp_path, check=True, capture_output=True, text=True).stdout.strip()
    g("init", "-q")
    g("config", "user.email", "t@example.invalid")
    g("config", "user.name", "t")
    (tmp_path / "tests").mkdir()
    for n in ("test_gone.py", "test_kept.py"):
        (tmp_path / "tests" / n).write_text("x = 1\n")
    g("add", "-A")
    g("commit", "-q", "-m", "base")
    base = g("rev-parse", "HEAD")
    (tmp_path / "tests" / "test_gone.py").unlink()
    (tmp_path / "tests" / "test_kept.py").write_text("x = 2\n")
    g("add", "-A")
    g("commit", "-q", "-m", "rev")
    rev = g("rev-parse", "HEAD")
    monkeypatch.setattr(gate, "ROOT", tmp_path)
    files, gone = gate.changed(base, rev), gate.deleted(base, rev)
    assert sorted(files) == ["tests/test_gone.py", "tests/test_kept.py"] and gone == ["tests/test_gone.py"]
    cmd = dict(gate.steps("tip", "t", base, rev, files, [], [], gone))
    assert cmd["pytest"].split("pytest -q -n 4 ")[1].split(" 2>&1")[0] == "tests/test_kept.py"
    assert "make mergetests-range" in cmd


# m7-retrotool29: a host `--brief` path in an `--also` check is staged into the job (retro 2026-12-09 #3; subrec90/92 MJS GAP)
HOST_BRIEF = "/home/chris/MML1/.team/m7-subrec92-r1-task.md"
PROTECT = f"{gate.PY} tools/protectlint.py --range {B}..{R} --brief {HOST_BRIEF}"


def test_host_brief_is_staged_and_protectlint_reads_the_copy(tmp_path):
    data = b"# brief\nProtect-allow: D_800B51C4\n"
    also, notes = gate.stage_briefs([PROTECT], store=tmp_path, read=lambda p: data if p == HOST_BRIEF else 1 / 0)
    import hashlib
    staged = tmp_path / "briefs" / (hashlib.sha256(data).hexdigest() + ".md")
    assert staged.read_bytes() == data
    checks = gate.steps("tip", "t", B, R, [], [], also)
    name, cmd = checks[-1]
    assert name == PROTECT                           # the check keeps the brief's own command as its name
    run = cmd.rsplit("; ", 1)[1]                     # the guard's own failure line names the host path; the check does not
    assert HOST_BRIEF not in run and run == f"{gate.PY} tools/protectlint.py --range {B}..{R} --brief {staged}"
    assert any(n.startswith(f"gate: brief: {HOST_BRIEF} -> {staged}") for n in notes)
    # the staged copy's guard passes as is, and fails with a clear line once the copy is gone
    guard = cmd.split("; " + gate.PY, 1)[0]
    assert subprocess.run(["bash", "-o", "pipefail", "-c", guard]).returncode == 0
    staged.chmod(0o644)
    staged.unlink()
    r = subprocess.run(["bash", "-o", "pipefail", "-c", guard], capture_output=True, text=True)
    assert r.returncode == 1 and "gate: brief not staged:" in r.stdout


def test_unreadable_brief_fails_the_check_never_skips(tmp_path):
    also, notes = gate.stage_briefs([PROTECT], store=tmp_path, read=lambda p: (_ for _ in ()).throw(FileNotFoundError(p)))
    name, cmd = gate.pair(also[0])
    assert name == PROTECT and "protectlint" not in cmd.split("echo", 1)[0]
    r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], capture_output=True, text=True)
    assert r.returncode == 1 and r.stdout.startswith(f"gate: brief not staged: {HOST_BRIEF}")
    assert not (tmp_path / "briefs").exists()


@pytest.mark.parametrize("cmd", ["tools/protectlint.py --range X --brief docs/b.md", "tools/routelint.py", "echo --briefly"])
def test_relative_or_no_brief_unchanged(cmd, tmp_path):
    assert gate.stage_briefs([cmd], store=tmp_path, read=lambda p: 1 / 0) == ([(cmd, cmd)], [])


def test_quoted_and_equals_forms(tmp_path):
    data = b"x"
    for form in (f"--brief '{HOST_BRIEF}'", f'--brief="{HOST_BRIEF}"'):
        also, _n = gate.stage_briefs([f"tools/protectlint.py {form} --range A..B"], store=tmp_path, read=lambda p: data)
        run = also[0][1].rsplit("; ", 1)[1]
        assert HOST_BRIEF not in run and "/briefs/" in run and run.endswith("--range A..B")


def test_dry_run_writes_no_brief(tmp_path):
    also, notes = gate.stage_briefs([PROTECT], publish=False, store=tmp_path, read=lambda p: b"y")
    assert "/briefs/" in also[0][1] and not (tmp_path / "briefs").exists() and "dry run" in notes[0]


def test_dry_run_plan_stages_a_subrec_brief(capsys, monkeypatch, tmp_path):
    brief = tmp_path / "m7-subrec92-r1-task.md"
    brief.write_text("Checks: tools/protectlint.py --range BASE..TIP --brief BRIEF\n")
    import verdicts
    monkeypatch.setattr(verdicts, "STORE", tmp_path / "store")
    monkeypatch.setattr(gate, "publish_tips", lambda t: (_ for _ in ()).throw(AssertionError("no publish")))
    import codesnap
    monkeypatch.setattr(codesnap, "resolve", lambda *_a, **_k: None)
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    base = subprocess.check_output(["git", "rev-parse", "HEAD~1"], cwd=ROOT, text=True).strip()
    also = f"{gate.PY} tools/protectlint.py --range {base}..{head} --brief {brief}"
    assert gate.main(["--task", "mml-m7-subrec92-r1", "--kind", "tip", "--base", base, "--also", also, "--dry-run"]) == 0
    out = capsys.readouterr().out
    assert f"gate: brief: {brief} -> {tmp_path / 'store' / 'briefs'}/" in out
    staged = f"--brief {tmp_path / 'store' / 'briefs'}/"
    assert staged in out.split("gate: dry run", 1)[1] and f"gate: check {also} [single]" in out
    assert not (tmp_path / "store").exists()



# m7-retrotool29fix2 (m7-retrotool29fix1-r1-review.md #1): the original brief-staging acceptance shapes, each asserting the exact
# rewritten command, the notes and the check's disposition (staged and guarded, left unchanged, or a failing check)
def _sha(data):
    import hashlib
    return hashlib.sha256(data).hexdigest()


@pytest.mark.parametrize("form,sep", [(f"--brief {HOST_BRIEF}", " "), (f"--brief\t{HOST_BRIEF}", " "),
                                      (f"--brief '{HOST_BRIEF}'", " "), (f'--brief "{HOST_BRIEF}"', " "),
                                      (f"--brief={HOST_BRIEF}", "="), (f"--brief='{HOST_BRIEF}'", "="),
                                      (f'--brief="{HOST_BRIEF}"', "=")])
def test_each_host_brief_form_is_rewritten_exactly(tmp_path, form, sep):
    data = b"# brief\n"
    cmd = f"tools/protectlint.py {form.replace(chr(92) + 't', chr(9))} --range A..B"
    also, notes = gate.stage_briefs([cmd], store=tmp_path, read=lambda p: data if p == HOST_BRIEF else 1 / 0)
    staged = tmp_path / "briefs" / (_sha(data) + ".md")
    [(name, body)] = also
    guard, run = body.rsplit("; ", 1)
    assert name == cmd and run == f"{gate.PY} tools/protectlint.py --brief{sep}{staged} --range A..B", run
    assert guard.startswith(f"printf '%s  %s\\n' {_sha(data)} {staged} | sha256sum -c --quiet -")
    assert notes == [f"gate: brief: {HOST_BRIEF} -> {staged} (sha256 {_sha(data)[:12]})"] and staged.read_bytes() == data


def test_home_relative_brief_is_expanded_and_staged(tmp_path, monkeypatch):
    monkeypatch.setenv("HOME", str(tmp_path / "home"))
    want = str(tmp_path / "home" / ".team/x-task.md")
    seen = []
    also, notes = gate.stage_briefs(["tools/protectlint.py --brief ~/.team/x-task.md"], store=tmp_path / "s",
                                    read=lambda p: seen.append(p) or b"h")
    staged = tmp_path / "s" / "briefs" / (_sha(b"h") + ".md")
    assert seen == [want] and also[0][1].endswith(f"; {gate.PY} tools/protectlint.py --brief {staged}")
    assert notes == [f"gate: brief: {want} -> {staged} (sha256 {_sha(b'h')[:12]})"]


@pytest.mark.parametrize("cmd", ["tools/protectlint.py --brief=docs/b.md", "tools/protectlint.py --brief .team/x-task.md",
                                 "tools/protectlint.py --brief './rel.md'", "tools/protectlint.py --brief-file /abs/x.md"])
def test_relative_or_other_flag_forms_are_left_as_they_are(cmd, tmp_path):
    # neighbouring forms: a path inside the clone (bare, `=`, quoted) and a different flag that only starts with --brief
    assert gate.stage_briefs([cmd], store=tmp_path, read=lambda p: 1 / 0) == ([(cmd, cmd)], [])
    assert not (tmp_path / "briefs").exists()


def test_store_not_writable_fails_that_check_never_skips(tmp_path):
    store = tmp_path / "store"
    store.write_text("a file where the store's folder should be")              # mkdir under it raises an OSError
    also, notes = gate.stage_briefs([PROTECT, "tools/routelint.py"], store=store, read=lambda p: b"z")
    (name, cmd), (name2, cmd2) = also
    assert name == PROTECT and cmd.startswith(f"echo 'gate: brief not staged: {HOST_BRIEF}: ") and cmd.endswith("; exit 1")
    assert (name2, cmd2) == ("tools/routelint.py", "tools/routelint.py")      # the other check is untouched
    r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], capture_output=True, text=True)
    assert r.returncode == 1 and r.stdout.startswith(f"gate: brief not staged: {HOST_BRIEF}: ") and "this check fails" in r.stdout
    assert len(notes) == 1 and notes[0].startswith(f"gate: brief not staged: {HOST_BRIEF}: ")


def test_a_differing_copy_already_in_the_store_fails_the_check(tmp_path):
    # write-once: a copy at the content address that hashes differently is a VerdictError, so the check fails, never reuses it
    staged = tmp_path / "briefs" / (_sha(b"new") + ".md")
    staged.parent.mkdir()
    staged.write_bytes(b"tampered")
    also, notes = gate.stage_briefs([PROTECT], store=tmp_path, read=lambda p: b"new")
    r = subprocess.run(["bash", "-c", also[0][1]], capture_output=True, text=True)
    assert r.returncode == 1 and "existing object differs from its content address" in r.stdout, r.stdout
    assert notes[0].startswith(f"gate: brief not staged: {HOST_BRIEF}: {staged}: existing object differs")


def test_a_copy_changed_in_the_job_fails_its_guard(tmp_path):
    also, _n = gate.stage_briefs([PROTECT], store=tmp_path, read=lambda p: b"orig")
    staged = tmp_path / "briefs" / (_sha(b"orig") + ".md")
    guard = also[0][1].split("; " + gate.PY, 1)[0]
    staged.chmod(0o644)
    staged.write_bytes(b"changed")
    r = subprocess.run(["bash", "-o", "pipefail", "-c", guard], capture_output=True, text=True)
    assert r.returncode == 1 and r.stdout.strip() == (f"gate: brief not staged: {HOST_BRIEF}: the staged copy {staged} is "
                                                      "missing or changed in the job"), r.stdout


def test_two_briefs_in_one_command_are_both_staged(tmp_path):
    other = "/home/chris/MML1/.team/m7-other-r1-task.md"
    data = {HOST_BRIEF: b"one", other: b"two"}
    also, notes = gate.stage_briefs([f"x.py --brief {HOST_BRIEF} --brief={other}"], store=tmp_path, read=data.__getitem__)
    s1, s2 = (tmp_path / "briefs" / (_sha(d) + ".md") for d in (b"one", b"two"))
    assert also[0][1].rsplit("; ", 1)[1] == f"x.py --brief {s1} --brief={s2}" and also[0][1].count("sha256sum -c") == 2
    assert [n.split(" -> ")[0] for n in notes] == [f"gate: brief: {HOST_BRIEF}", f"gate: brief: {other}"]


def test_dry_run_names_the_same_copy_and_writes_nothing(tmp_path):
    dry, dnotes = gate.stage_briefs([PROTECT], publish=False, store=tmp_path / "d", read=lambda p: b"y")
    real, rnotes = gate.stage_briefs([PROTECT], store=tmp_path / "d", read=lambda p: b"y")
    staged = tmp_path / "d" / "briefs" / (_sha(b"y") + ".md")
    assert dry == real and dnotes == [f"gate: brief: {HOST_BRIEF} -> {staged} (sha256 {_sha(b'y')[:12]}, dry run: not written)"]
    assert rnotes == [f"gate: brief: {HOST_BRIEF} -> {staged} (sha256 {_sha(b'y')[:12]})"]


def test_dry_run_with_an_unreadable_brief_still_fails_the_check(tmp_path):
    also, notes = gate.stage_briefs([PROTECT], publish=False, store=tmp_path, read=lambda p: (_ for _ in ()).throw(
        PermissionError(13, "Permission denied", p)))
    assert also[0][1].endswith("; exit 1") and notes[0].startswith(f"gate: brief not staged: {HOST_BRIEF}: [Errno 13]")


# m7-gatexp1: `make expected` is its own check, once per job, right before the first check that reads expected/; a job with none
# of them does not build it (a tip gate's `--also` formlint failed 13/14 while it ran inside the pytest check only, MJS
# 261208-194505-8f9ac8)
def built(kind, files=(), also=(), halves=None):
    checks = gate.steps(kind, "mml-m7-x-r1", B if kind != "commit" else None, R, list(files), [], list(also))
    _rec, out = gate.build_plan("m7-x-r1", kind, R, halves(checks) if halves else [(None, checks)], "gate: route: home (test)")
    return [(h, names(part), argv[-1]) for h, part, argv in out]


def test_formlint_without_pytest_builds_expected_first():
    [(_h, got, body)] = built("tip", ["tools/x.py"], [".venv/bin/python tools/formlint.py --range " + B])
    i = got.index("make expected")
    assert got[i + 1] == ".venv/bin/python tools/formlint.py --range " + B and got.count("make expected") == 1
    assert "pytest" not in got and "run 'make expected' 'make expected 2>&1 | tail -n 5'" in body


def test_demotecheck_also_builds_expected_first():
    [(_h, got, _b)] = built("commit", also=[f".venv/bin/python tools/demotecheck.py {R} --base {B}"])
    assert got == ["make check", "make expected", f".venv/bin/python tools/demotecheck.py {R} --base {B}"]


def test_no_reader_no_expected():
    [(_h, got, body)] = built("tip", ["tools/x.py", "docs/a.md"], ["tools/routelint.py"])
    assert "make expected" not in got and "make expected" not in body
    [(_h, got, body)] = built("commit")
    assert got == ["make check"] and "make expected" not in body


def test_pytest_builds_expected_once_before_it_and_not_inside():
    [(_h, got, body)] = built("tip", ["tests/test_x.py", "config/a.yaml"], [".venv/bin/python tools/formlint.py --range " + B])
    assert got.count("make expected") == 1 and got[got.index("make expected") + 1] == "pytest"
    assert "make expected >/dev/null" not in body


def test_each_split_half_builds_its_own_expected():
    farm = {"tests/test_farm_a.py"}
    split = lambda checks: gate.split_routes(checks, farm)  # noqa: E731
    halves = lambda checks: [("home", split(checks)[0]), ("code", split(checks)[1])]  # noqa: E731
    got = dict((h, n) for h, n, _b in built("tip", ["tests/test_farm_a.py", "tests/test_local_b.py"], halves=halves))
    assert got["home"].count("make expected") == 1 and got["home"][got["home"].index("make expected") + 1] == "pytest"
    assert got["code"].count("make expected") == 1 and got["code"][got["code"].index("make expected") + 1] == "pytest (code)"


# m7-gatexp1fix1 (gatexp1 review P2 #1): an existing `make expected` (an `--also` line) is normalised to ONE step before the first
# reader; P3 #2: lint_accepted.py reads expected/ only in its `--baseline ... --tool formlint` census
FL = ".venv/bin/python tools/formlint.py --range " + B
ME = ("make expected", "make expected")
PT = ("pytest", "pytest -q x")


def test_review_p2_changed_test_with_also_make_expected():
    # the reviewer's first command line: a tip gate over a changed test file with --also 'make expected'
    [(_h, got, body)] = built("tip", ["tests/test_x.py"], ["make expected"])
    i = got.index("make expected")
    assert got.count("make expected") == 1 and i < got.index("pytest") and i < got.index("make mergetests-range")
    assert got[i + 1] == "pytest" and got[-1] == "make mergetests-range"
    assert "run 'make expected' 'make expected'" in body and "make expected 2>&1 | tail -n 5" not in body


def test_review_p2_formlint_then_also_make_expected():
    # the reviewer's second command line: --also formlint --also 'make expected'
    [(_h, got, _b)] = built("tip", ["tests/test_x.py"], [FL, "make expected"])
    i = got.index("make expected")
    assert got.count("make expected") == 1 and got[i + 1] == "pytest" and got.index(FL) > i


@pytest.mark.parametrize("checks,want", [
    # an existing step after the reader: moved to right before it
    ([("make check", "c"), PT, ME], [("make check", "c"), ME, PT]),
    # an existing step already before the reader: kept where it is, not duplicated
    ([ME, ("make check", "c"), PT], [ME, ("make check", "c"), PT]),
    # two existing steps (one before, one after): one, the first, kept in place
    ([("make check", "c"), ME, PT, ("make expected 2>&1 | tail -n 5", "make expected 2>&1 | tail -n 5")],
     [("make check", "c"), ME, PT]),
    # two existing steps, both after the reader: one, moved before it
    ([PT, ME, ME], [ME, PT]),
    # make options and a pipe still name the expected build
    ([PT, ("make -j4 expected | tail -n 3", "make -j4 expected | tail -n 3")],
     [("make -j4 expected | tail -n 3", "make -j4 expected | tail -n 3"), PT]),
    # no existing step (the neighbouring form gatexp1 supported): the gate's own step right before the first reader
    ([("make check", "c"), (FL, FL), PT], [("make check", "c"), gate.EXPECTED_STEP, (FL, FL), PT]),
    # no reader: an existing step stays (deduplicated), none is added
    ([("make check", "c"), ME, ME], [("make check", "c"), ME]),
    ([("make check", "c")], [("make check", "c")]),
    # a compound check is an ordinary check (never dropped as a duplicate); a reader after it still gets its own step
    ([("make expected && x", "make expected && x"), PT], [("make expected && x", "make expected && x"), gate.EXPECTED_STEP, PT]),
])
def test_expected_first_normalises_existing_steps(checks, want):
    assert gate.expected_first(checks) == want


# m7-gatexp1fix2 (gatexp1fix1 review P2): a make command that does not build (dry run, question, touch, or a short group holding
# one of them) is an ordinary check in its place; the real step goes before the first reader. Exact returned plans.
PTX = ("pytest", "pytest -q tests/test_x.py")
GS = gate.EXPECTED_STEP


def _c(cmd):
    return (cmd, cmd)


@pytest.mark.parametrize("checks,want", [
    # the reviewer's probe input exactly
    ([PTX, _c("make -n expected")], [GS, PTX, _c("make -n expected")]),
    # the long spelling
    ([PTX, _c("make --dry-run expected")], [GS, PTX, _c("make --dry-run expected")]),
    # a combined short group holding n
    ([PTX, _c("make -kn expected")], [GS, PTX, _c("make -kn expected")]),
    # other non-building modes
    ([PTX, _c("make -q expected")], [GS, PTX, _c("make -q expected")]),
    ([PTX, _c("make --touch expected")], [GS, PTX, _c("make --touch expected")]),
    # a non-building step BEFORE the reader stays in place, the real step still goes right before the reader
    ([_c("make -n expected"), PTX], [_c("make -n expected"), GS, PTX]),
    # neighbouring building forms the tool already supported still count (moved before the reader, nothing inserted)
    ([PTX, _c("make -k expected")], [_c("make -k expected"), PTX]),
    ([PTX, _c("make -j8 expected")], [_c("make -j8 expected"), PTX]),
])
def test_expected_first_non_building_make_is_ordinary(checks, want):
    assert gate.expected_first(checks) == want


def test_review_p2_fix2_reviewer_probe_through_the_gate():
    # the reviewer's command line: a tip gate over a changed test file with --also 'make -n expected'
    [(_h, got, body)] = built("tip", ["tests/test_x.py"], ["make -n expected"])
    i = got.index("make expected")
    assert got.count("make expected") == 1 and got[i + 1] == "pytest" and "make -n expected" in got
    assert "run 'make expected' 'make expected 2>&1 | tail -n 5'" in body


# contract matrix (retro 2026-12-09 #1): every expected-step shape and its disposition (True = the prerequisite build)
@pytest.mark.parametrize("cmd,want", [
    ("make expected", True),
    ("make expected 2>&1 | tail -n 5", True),
    ("make -j4 expected | tail -n 3", True),
    ("make -k expected", True),
    ("make -j8 expected", True),
    ("make -kj8 expected", True),
    ("make -s expected", True),
    ("make --jobs=4 expected", True),
    ("make --keep-going expected", True),
    ("make -n expected", False),
    ("make --dry-run expected", False),
    ("make --just-print expected", False),
    ("make --recon expected", False),
    ("make -kn expected", False),
    ("make -nk expected", False),
    ("make -q expected", False),
    ("make --question expected", False),
    ("make -t expected", False),
    ("make --touch expected", False),
    ("make -i expected", False),          # unknown to the allow-list: fail closed
    ("make --frobnicate expected", False),  # unknown long option: fail closed
    ("make expected && x", False),        # compound: ordinary check
    ("make expected -n", False),          # option after the target: not the pure form
])
def test_is_expected_step_allow_list(cmd, want):
    assert gate.is_expected_step(cmd, cmd) is want


def test_is_expected_step_ignores_name():
    # a dry run named like the gate's own step is still not the build
    assert gate.is_expected_step("make expected", "make -n expected") is False
    assert gate.is_expected_step(*gate.EXPECTED_STEP) is True


LA = ".venv/bin/python tools/lint_accepted.py"


@pytest.mark.parametrize("also,want", [
    # the reviewer's example and its list-only neighbour: no reader, no build
    ([f"{LA} --check"], ["make check", f"{LA} --check"]),
    ([f"{LA} --body-hash src/main/a.c func_1"], ["make check", f"{LA} --body-hash src/main/a.c func_1"]),
    ([f"{LA} --stale {B}"], ["make check", f"{LA} --stale {B}"]),
    ([f"{LA} --baseline {R} --check"], ["make check", f"{LA} --baseline {R} --check"]),
    # the census mode that compiles in the checkout's build: the build right before it
    ([f"{LA} --baseline {R} --tool formlint --check"], ["make check", "make expected", f"{LA} --baseline {R} --tool formlint --check"]),
    ([f"{LA} --baseline {R} --tool devicelint --tool formlint -j 4"],
     ["make check", "make expected", f"{LA} --baseline {R} --tool devicelint --tool formlint -j 4"]),
])
def test_lint_accepted_reader_by_mode(also, want):
    [(_h, got, _b)] = built("commit", also=also)
    assert got == want


@pytest.mark.parametrize("cmd,want", [(f"{LA} --check", False), (f"{LA} --body-hash a.c f", False),
                                      (f"{LA} --history-key a.c f", False), (f"{LA} --stale x y", False),
                                      (f"{LA} --baseline x --tool extentlint --rekey", False),
                                      (f"{LA} --baseline x --tool formlint", True),
                                      (f"{LA} --baseline x --tool formlint && echo ok", True),
                                      (FL, True), ("git diff --check a b", False)])
def test_reads_expected_is_mode_aware(cmd, want):
    assert gate.reads_expected(cmd) is want


@pytest.mark.parametrize("cmd,want", [("tools/diff.py func_1", True), ("make mergetests-range BASE=x", True),
                                      ("git diff --check a b", False), ("make check", False), ("make hygiene", False),
                                      (".venv/bin/python tools/claimslint.py --range a..b", False),
                                      (".venv/bin/python tools/dataclash.py --version us", False)])
def test_needs_expected_reads_the_command(cmd, want):
    assert bool(gate.NEEDS_EXPECTED.search(cmd)) is want


# m7-dualpath1 (user 2026-12-13): the default route is one plain --game-data job for every gate kind (MJS may place it on the
# farm, the job finding the disc and tools on home or farm paths); the code-prep split is the explicit `--route split`.
@pytest.mark.parametrize("kind", ["commit", "tip", "final"])
def test_plain_route_is_one_game_data_job(kind):
    checks = [("make check", gate.MAKE_CHECK), ("make pc-check", "make pc-check")]
    halves, why = gate.plan(kind, checks, "a" * 40, "plain",
                            resolve=lambda r: (_ for _ in ()).throw(AssertionError("no snapshot lookup")))
    assert halves == [(None, checks)] and why.startswith("gate: route: plain (one --game-data job")
    argv = gate.run_argv(kind, "m7-x-r1", "a" * 40, "true")
    assert "--game-data" in argv and "--code-portable" not in argv and "--code-only" not in argv


def test_cli_default_route_is_plain_and_split_is_opt_in(monkeypatch, capsys):
    seen = []
    monkeypatch.setattr(gate, "plan", lambda kind, checks, sha, route, *a, **k: seen.append(route) or
                        ([(None, checks)], f"gate: route: {route} (test)"))
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    for extra in ([], ["--route", "split"], ["--route", "auto"], ["--route", "home"]):
        assert gate.main(["--task", "mml-m7-x-r1", "--kind", "commit", "--rev", head, "--dry-run", *extra]) == 0
    assert seen == ["plain", "auto", "auto", "home"]


def test_mergetests_gets_the_gate_cap():
    # m7-dualpath1fix1: farm-placed gates outran mergetests' 1200 s default; the gate sets its own cap inside the tip's -t
    cmd = dict(gate.steps("tip", "t", B, R, ["tests/test_x.py"], [], []))["make mergetests-range"]
    assert cmd.startswith(f"MERGETESTS_CAP={gate.MERGETESTS_CAP} make mergetests-range BASE={B} ")
    assert gate.MERGETESTS_CAP + 30 * 60 <= 90 * 60 and gate.SIZES["tip"][2] == "90m"
    assert 2 * gate.MERGETESTS_CAP + 60 * 60 <= 150 * 60 and gate.TIP_LARGE[2] == "150m"      # with BASE's run of the selection


@pytest.mark.parametrize("rc", [0, 1, 2])
def test_mergetests_step_keeps_every_traceback_line_and_make_s_status(tmp_path, rc):
    """m7-sigintflake1: the step's `tail -n 30` cut a new failure's traceback; the `mergetests| ` lines are kept whole, then the
    last 30 other lines, and the step's status is make's (no traceback lines at all is no failure of the step)."""
    cmd = dict(gate.steps("tip", "t", B, R, ["tests/test_x.py"], [], []))["make mergetests-range"]
    tb = [f"mergetests| line {i}" for i in range(300)] if rc else []
    body = "\n".join([*(f"noise {i}" for i in range(100)), *tb, "mergetests: verdict"])
    fake = tmp_path / "bin"
    fake.mkdir()
    (fake / "make").write_text(f"#!/bin/sh\ncat <<'X'\n{body}\nX\nexit {rc}\n")
    (fake / "make").chmod(0o755)
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}", TMPDIR=str(tmp_path))
    r = subprocess.run(["bash", "-o", "pipefail", "-c", cmd], capture_output=True, text=True, env=env)
    out = r.stdout.splitlines()
    assert r.returncode == rc and out[:len(tb)] == tb and out[-1] == "mergetests: verdict", r.stdout[-500:]
    assert out[len(tb):] == [f"noise {i}" for i in range(71, 100)] + ["mergetests: verdict"]


@pytest.mark.parametrize("makefile,want", [
    ("pc-vk-compile:\n\ttrue\n", True),
    ("pc-vk-compile: dep1 dep2\n\ttrue\n", True),
    ("pc-vk-compile :: dep\n\ttrue\n", True),
    ("other pc-vk-compile: dep\n\ttrue\n", True),
    ("other \\\n  pc-vk-compile: dep\n\ttrue\n", True),
    (None, True),                                                      # unreadable Makefile: fail closed (keep the step)
    ("", False),
    ("all:\n\ttrue\n", False),
    (".PHONY: pc-vk-compile\n", False),                                # phony declaration without a rule
    ("# pc-vk-compile:\n", False),
    ("\tpc-vk-compile:\n", False),
    ("pc-vk-compile := 1\n", False),
    ("pc-vk-compile ::= 1\n", False),
    ("pc-vk-compile = a:b\n", False),
    ("other: pc-vk-compile\n", False),
    ("pc-vk-compile-extra:\n", False),
])
def test_has_vk_target_parses_rules_and_fails_closed_on_unreadable(makefile, want, capsys):
    assert gate.has_vk_target(R, show=lambda _r: makefile) is want
    err = capsys.readouterr().err
    if makefile is None:
        assert "cannot read" in err and "the step runs" in err
    else:
        assert err == ""


def test_vk_compile_omitted_on_old_makefile_and_kept_when_present_or_unreadable(tmp_path, monkeypatch, capsys):
    """m7-neonsmall20g: a gate at a revision whose Makefile lacks pc-vk-compile leaves the step out and prints
    one note on stderr and in the job script; a revision that has the target or whose Makefile is unreadable keeps it."""
    def git(cwd, *args):
        return subprocess.run(["git", "-C", str(cwd), "-c", "user.name=t", "-c", "user.email=t@t", *args],
                              check=True, capture_output=True, text=True).stdout.strip()
    git(tmp_path, "init", "-q", "-b", "mml1-2.0")
    (tmp_path / "Makefile").write_text("all:\n\ttrue\n")
    git(tmp_path, "add", "Makefile")
    git(tmp_path, "commit", "-q", "-m", "base")
    base = git(tmp_path, "rev-parse", "HEAD")
    (tmp_path / "Makefile").write_text("all:\n\techo v2\n")
    git(tmp_path, "add", "Makefile")
    git(tmp_path, "commit", "-q", "-m", "no-vk-target")
    rev_old = git(tmp_path, "rev-parse", "HEAD")
    (tmp_path / "Makefile").write_text("all:\n\techo v2\npc-vk-compile:\n\ttrue\n")
    git(tmp_path, "add", "Makefile")
    git(tmp_path, "commit", "-q", "-m", "has-vk-target")
    rev_new = git(tmp_path, "rev-parse", "HEAD")

    monkeypatch.setattr(gate, "ROOT", tmp_path)
    monkeypatch.setattr(gate, "vk_kit", lambda _r: None)
    monkeypatch.setattr(gate, "fsr_kit", lambda _r: None)
    monkeypatch.setattr(gate, "other_tips", lambda _cur: [])

    # 1) Old revision without pc-vk-compile: step left out, note on stderr and in job script/log
    assert gate.main(["--task", "mml-m7-x-r1", "--kind", "final", "--base", base, "--rev", rev_old, "--dry-run"]) == 0
    captured = capsys.readouterr()
    note = gate.vk_omitted_note(rev_old)
    assert note in captured.err
    assert "gate: check vk compile" not in captured.out
    assert f"vk compile left out ({rev_old[:10]}" in captured.out
    assert "Makefile has no pc-vk-compile target)" in captured.out
    # Running script() with notes prints the note in the job log right after the plan line
    body = gate.script([("ok", "true")], head="gate: plan aaaaaaaaaaaa task m7-x-r1 kind final rev " + rev_old + " half single",
                       notes=[note])
    r = subprocess.run(["bash", "-c", body], capture_output=True, text=True, cwd=tmp_path)
    assert r.returncode == 0
    log_lines = r.stdout.splitlines()
    assert log_lines[0].startswith("gate: plan ") and log_lines[1] == note and log_lines[-1] == "gate: 1/1 passed"

    # 2) Nearest case that must still include the step: revision WITH pc-vk-compile
    assert gate.main(["--task", "mml-m7-x-r1", "--kind", "final", "--base", base, "--rev", rev_new, "--dry-run"]) == 0
    captured2 = capsys.readouterr()
    assert "vk compile left out" not in captured2.err
    assert "gate: check vk compile" in captured2.out

    # 3) Unreadable Makefile (git show fails): fail closed, step STILL included
    orig_git = gate.git
    monkeypatch.setattr(gate, "git", lambda *a, **k: None if a[:1] == ("show",) and a[1].endswith(":Makefile") else orig_git(*a, **k))
    notes = []
    names = [n for n, _c in gate.steps("final", "mml-m7-x-r1", base, rev_old, ["Makefile"], [], [], notes=notes)]
    assert "vk compile" in names and "windows build" in names and notes == []
    assert "cannot read" in capsys.readouterr().err


def test_windows_build_step_selection_notes_and_kit(tmp_path, monkeypatch, capsys):
    """m7-wingate20a: windows build runs in tip/final when a Windows input changes, stages --vk-kit when present,
    is left out with a note for docs-only ranges or old Makefiles lacking pc-win-compile, and never runs in commit gates."""
    def git(cwd, *args):
        return subprocess.run(["git", "-C", str(cwd), "-c", "user.name=t", "-c", "user.email=t@t", *args],
                              check=True, capture_output=True, text=True).stdout.strip()
    git(tmp_path, "init", "-q", "-b", "mml1-2.0")
    (tmp_path / "docs").mkdir()
    (tmp_path / "src/pc").mkdir(parents=True)
    (tmp_path / "Makefile").write_text("all:\n\ttrue\npc-win-compile:\n\ttrue\n")
    (tmp_path / "docs/a.md").write_text("v1\n")
    (tmp_path / "src/pc/a.c").write_text("int a = 1;\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-q", "-m", "base")
    base = git(tmp_path, "rev-parse", "HEAD")

    # Docs-only commit: windows build left out with a note
    (tmp_path / "docs/a.md").write_text("v2\n")
    git(tmp_path, "add", "docs/a.md")
    git(tmp_path, "commit", "-q", "-m", "docs")
    rev_docs = git(tmp_path, "rev-parse", "HEAD")

    # PC code commit: windows build included with kept VK kit
    (tmp_path / "src/pc/a.c").write_text("int a = 2;\n")
    git(tmp_path, "add", "src/pc/a.c")
    git(tmp_path, "commit", "-q", "-m", "pc")
    rev_pc = git(tmp_path, "rev-parse", "HEAD")

    monkeypatch.setattr(gate, "ROOT", tmp_path)
    monkeypatch.setattr(gate, "vk_needed", lambda *_a: False)
    monkeypatch.setattr(gate, "vk_kit", lambda _r: "tools-vkkit-0123456789abcdef")
    monkeypatch.setattr(gate, "other_tips", lambda _cur: [])

    # 1) Docs-only: omitted with note
    notes = []
    st_docs = gate.steps("tip", "mml-m7-x-r1", base, rev_docs, ["docs/a.md"], [], [], notes=notes)
    assert "windows build" not in [n for n, _c in st_docs]
    assert gate.win_not_needed_note() in notes

    # 2) PC code: included in tip and final, with MML_VK_KIT_NAME and --vk-kit in run_argv; absent in commit
    notes2 = []
    st_pc = gate.steps("tip", "mml-m7-x-r1", base, rev_pc, ["src/pc/a.c"], [], [], notes=notes2)
    assert "windows build" in [n for n, _c in st_pc]
    assert "MML_VK_KIT_NAME=tools-vkkit-0123456789abcdef make pc-win-compile" in dict(st_pc)["windows build"]
    assert "windows build" in [n for n, _c in gate.steps("final", "mml-m7-x-r1", base, rev_pc, ["src/pc/a.c"], [], [])]
    assert "windows build" not in [n for n, _c in gate.steps("commit", "mml-m7-x-r1", None, rev_pc, ["src/pc/a.c"], [], [])]
    body = gate.script(st_pc)
    argv = gate.run_argv("tip", "mml-m7-x-r1", rev_pc, body)
    assert "--vk-kit" in argv and argv[argv.index("--vk-kit") + 1] == "tools-vkkit-0123456789abcdef"

    # 3) Old Makefile without pc-win-compile: omitted with note
    monkeypatch.setattr(gate, "has_win_target", lambda _r: False)
    notes3 = []
    st_old = gate.steps("tip", "mml-m7-x-r1", base, rev_pc, ["src/pc/a.c"], [], [], notes=notes3)
    assert "windows build" not in [n for n, _c in st_old]
    assert gate.win_omitted_note(rev_pc) in notes3
    capsys.readouterr()
