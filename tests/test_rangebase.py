"""Synthetic lane history for report and gate range selection."""
from pathlib import Path
import subprocess
import sys

import pytest

TOOLS = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS))
sys.path.insert(0, str(TOOLS / "mjs"))
import gate
import rangebase
import reportlint
import formlint


def git(root, *args):
    return subprocess.check_output(["git", "-c", "user.name=test", "-c", "user.email=t@example.org",
                                    *args], cwd=root, text=True).strip()


def commit(root, label, files):
    for path, text in files.items():
        file = root / path
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_text(text)
    git(root, "add", "-A")
    git(root, "commit", "-qm", label)
    return git(root, "rev-parse", "HEAD")


SHARED = "src/main/shared.c"
BEFORE = "docs/hard/before-variants.md"
AFTER = "docs/hard/after-variants.md"
FOREIGN = "docs/hard/imported-variants.md"
OWN = {BEFORE, AFTER, SHARED, "src/main/after.c"}


def source(first, last):
    return (f"int first(void) {{\n    return {first};\n}}\n\n"
            f"int last(void) {{\n    return {last};\n}}\n")


def bad(name):
    return f"void {name}_probe();\nvoid {name}(StgRec *a) {{\n    s32 pad[4];\n    a->f00 = 2;\n}}\n"


@pytest.fixture
def lane(tmp_path, monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    monkeypatch.delenv("MML_RANGE_INTEGRATION", raising=False)
    git(tmp_path, "init", "-q", "-b", "mml1-1.0")
    commit(tmp_path, "common", {SHARED: source(0, 0), "include/header.h": ""})
    git(tmp_path, "checkout", "-qb", "lane")
    base = commit(tmp_path, "previous task", {"old": "already here\n"})
    commit(tmp_path, "before", {BEFORE: "invalid\n", SHARED: source(1, 0)})
    git(tmp_path, "checkout", "-q", "mml1-1.0")
    side = commit(tmp_path, "another task", {FOREIGN: "invalid  \n", SHARED: source(0, 2),
                                             "tests/test_other.py": "", "src/main/imported.c": bad("imported")})
    git(tmp_path, "checkout", "-q", "lane")
    git(tmp_path, "merge", "-q", "--no-ff", "-m", "custom subject", "mml1-1.0")
    tip = commit(tmp_path, "after", {AFTER: "invalid\n", "src/main/after.c": bad("after")})
    return tmp_path, base, side, tip


def test_report_and_gate(lane, monkeypatch):
    root, base, side, tip = lane
    monkeypatch.setattr(gate, "ROOT", root)
    assert set(gate.changed(base, tip)) == OWN
    assert not gate.deleted(base, tip)
    paths, error = reportlint.changed_names(root, base, tip, tip)
    assert not error and set(paths) == OWN
    text = f"Review range: {base}..{tip}\nTested: {tip}\nSTATUS: DONE\n"
    findings = reportlint.lint_text(text, None, root, revision=tip)
    assert {msg.split(":")[0] for rule, _, msg in findings if rule == "H3"} == {BEFORE, AFTER}
    assert not any(rule in ("H7", "G1") or FOREIGN in msg for rule, _, msg in findings)
    assert git(root, "status", "--porcelain") == ""
    # Detached gate clones receive the verified side SHA, not a local tree object.
    assert rangebase.integration_parent(root, base, tip) == side
    git(root, "branch", "-D", "mml1-1.0")
    monkeypatch.setattr(gate, "PY", sys.executable)
    (root / "tools").symlink_to(TOOLS)
    cmds = dict(gate.steps("tip", "t", base, tip, OWN, [], ["tools/rangebase.py " + base + " " + tip], side=side))
    assert "pytest" not in cmds and "make mergetests-range" not in cmds
    subprocess.run(["bash", "-c", cmds["git diff --check"]], cwd=root, check=True)
    tree = subprocess.check_output(["bash", "-c", cmds["tools/rangebase.py " + base + " " + tip]], cwd=root, text=True)
    assert set(git(root, "diff", "--name-only", tree.strip(), tip).splitlines()) == OWN


@pytest.mark.parametrize("tool, finding", [("extentlint", "after_probe"), ("devicelint", "D5 unused-local")])
def test_range_diagnostics(lane, tool, finding):
    root, base, _, tip = lane
    run = subprocess.run([sys.executable, str(TOOLS / (tool + ".py")), "--range", base, tip],
                         cwd=root, capture_output=True, text=True)
    assert run.returncode == 1 and finding in run.stdout, run.stdout + run.stderr
    assert "imported" not in run.stdout


def test_conflict_keeps_base_only_for_conflicted_paths(tmp_path, monkeypatch, capsys):
    root = tmp_path
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    monkeypatch.delenv("MML_RANGE_INTEGRATION", raising=False)
    monkeypatch.setattr(gate, "ROOT", root)
    deleted = "docs/old name.md"
    git(root, "init", "-q", "-b", "mml1-1.0")
    commit(root, "common", {SHARED: source(0, 0), deleted: "old\n", "include/header.h": ""})
    git(root, "checkout", "-qb", "lane")
    (root / deleted).unlink()
    base = commit(root, "previous task", {SHARED: source(1, 0)})
    git(root, "checkout", "-q", "mml1-1.0")
    commit(root, "integration", {SHARED: source(2, 0), deleted: "new\n",
                                 "src/main/imported.c": bad("imported")})
    git(root, "checkout", "-q", "lane")
    with pytest.raises(subprocess.CalledProcessError) as conflict:
        git(root, "merge", "--no-edit", "mml1-1.0")
    assert conflict.value.returncode == 1
    git(root, "checkout", "--theirs", "--", SHARED, deleted)
    commit(root, "resolve with integration", {})
    later = "src/main/after.c"
    tip = commit(root, "later lane edit", {later: bad("after")})

    assert set(gate.changed(base, tip)) == {SHARED, deleted, later}
    assert not gate.deleted(base, tip)
    warning = capsys.readouterr().err
    assert warning.count(SHARED) == warning.count(deleted) == 1
    tree = rangebase.comparison_base(root, base, tip)
    assert git(root, "show", f"{tree}:{SHARED}") == source(1, 0).strip()
    assert git(root, "status", "--porcelain") == ""
    run = subprocess.run([sys.executable, str(TOOLS / "extentlint.py"), "--range", base, tip],
                         cwd=root, capture_output=True, text=True)
    assert run.returncode == 1 and "after_probe" in run.stdout, run.stdout + run.stderr
    assert "imported" not in run.stdout


def test_shared_file(lane, monkeypatch):
    root, base, _, tip = lane
    monkeypatch.setattr(formlint.diff, "load_units", lambda root: [{"source": SHARED, "name": "main/shared"}])
    monkeypatch.setattr(formlint.progress, "classify_source", lambda *args: {"first": "matching", "last": "matching"})
    assert formlint.functions_changed(root, base, tip)[0] == [(SHARED, "first")]


def test_multiple_merges_and_false_subject(lane):
    root, base, side, tip = lane
    git(root, "checkout", "-q", "mml1-1.0")
    commit(root, "more integration", {"other": "other\n"})
    git(root, "checkout", "-qb", "topic")
    commit(root, "unverified side", {"topic": "must remain visible\n"})
    git(root, "checkout", "-q", "lane")
    git(root, "merge", "-q", "--no-ff", "--no-edit", "mml1-1.0")
    git(root, "merge", "-q", "--no-ff", "-m", "Merge branch 'mml1-1.0' into lane", "topic")
    before = rangebase.comparison_base(root, base, "HEAD")
    assert set(git(root, "diff", "--name-only", before, "HEAD").splitlines()) == OWN | {"topic"}
    assert rangebase.comparison_base(root, tip, "HEAD", side) == tip


def test_fakematch_skips_imported_body_but_checks_registry(lane):
    root, base, _, tip = lane
    git(root, "checkout", "-q", "mml1-1.0")
    registry = "src/pc/functest/main.c"
    commit(root, "marked function", {
        "src/ovl/st05/title_intro_raid_scenes.c": "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"
                              "void func_A(void) {}\n",
        registry: '} tests[] = {\n    {"st05_func_A", t},\n',
    })
    git(root, "checkout", "-q", "lane")
    git(root, "merge", "-q", "--no-ff", "--no-edit", "mml1-1.0")

    def check():
        return subprocess.run([sys.executable, str(TOOLS / "fakematch.py"), "--check", "--range", base],
                              cwd=root, capture_output=True, text=True)

    run = check()
    assert run.returncode == 0 and "body check: 0 of 1" in run.stderr, run.stdout + run.stderr
    commit(root, "remove registry row", {registry: "} tests[] = {\n"})
    run = check()
    assert run.returncode == 1 and "lost its functest" in run.stdout, run.stdout + run.stderr
