"""Synthetic branch cutover controls: no game data, real Git histories."""
import ast
import importlib.util
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import branches
import branchclash
import checksummary
import mergepreflight


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True).strip()


def load_nested(name, path):
    spec = importlib.util.spec_from_file_location(name, ROOT / path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def test_default_and_shell(monkeypatch, tmp_path):
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    (tmp_path / "config").mkdir()
    config = tmp_path / "config/branches.yaml"
    config.write_text("integration: master\nrelease_1_0_tag: null\n")
    monkeypatch.setattr(branches, "CONFIG", config)
    (tmp_path / "tools").mkdir()
    helper = tmp_path / "tools/branches.py"
    helper.write_text((ROOT / "tools/branches.py").read_text())
    assert branches.integration_branch() == "master"
    assert subprocess.check_output([sys.executable, str(helper), "integration"], text=True).strip() == "master"


def test_one_line_setting(monkeypatch, tmp_path):
    config = tmp_path / "branches.yaml"
    config.write_text("integration: mml1-1.0\nrelease_1_0_tag: null\n")
    monkeypatch.setattr(branches, "CONFIG", config)
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    assert branches.integration_branch() == "mml1-1.0"


def test_full_runner_import_needs_no_branch_helper(tmp_path):
    """The sanitizer's full runner can import its selector in an isolated tree."""
    selector = tmp_path / "functest_select.py"
    selector.write_text((ROOT / "tools/pc/functest_select.py").read_text())
    subprocess.run([sys.executable, "-c", "import functest_select"], cwd=tmp_path, check=True)


@pytest.mark.parametrize("value", ["", "--all", "bad..ref", "foo//bar", "foo.lock", "foo/.bar", "foo;echo", "foo bar"])
def test_invalid_override(monkeypatch, value):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", value)
    with pytest.raises(ValueError):
        branches.integration_branch()


def test_converted_tools_use_override(monkeypatch, tmp_path, capsys):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    assert subprocess.check_output([sys.executable, str(ROOT / "tools/branches.py"), "integration"], text=True).strip() == "mml1-1.0"
    repo = tmp_path / "repo"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "mml1-1.0")
    git(repo, "config", "user.name", "synthetic")
    git(repo, "config", "user.email", "synthetic@example.invalid")
    (repo / "a").write_text("base\n")
    (repo / "tools").mkdir()
    (repo / "tools/routelint.py").write_text((ROOT / "tools/routelint.py").read_text())
    git(repo, "add", "a", "tools")
    git(repo, "commit", "-qm", "base")
    base = git(repo, "rev-parse", "HEAD")
    git(repo, "checkout", "-qb", "lane")
    (repo / "a").write_text("lane\n")
    git(repo, "commit", "-qam", "lane")
    tip = git(repo, "rev-parse", "HEAD")
    # No branch named master exists. A hard-wired range either fails or returns
    # HEAD; the expected merge base is the earlier integration commit.
    select = load_nested("intbranch_select", "tools/pc/functest_select.py")
    assert select.default_base(repo) == base
    assert branchclash.main(["--repo", str(repo), "--branches", "mml1-1.0"]) == 0
    assert "branchclash: OK" in capsys.readouterr().out
    assert "mml1-1.0 " in checksummary.lane_refs_now(repo)
    # msmerge chooses the side already on the integration history as its order.
    ms = load_nested("intbranch_ms", "tools/orch/msmerge.py")
    assert ms.default_order(repo, tip, base) == "theirs"
    # Real Git merge-base calls exercise the target; unrelated route/release
    # lints are stubbed because this repository deliberately contains no game data.
    # Public CLI defaults and preflight's callable default agree on the target.
    calls = []
    real_git = mergepreflight.git
    def record_git(tree, *args):
        calls.append(args)
        return real_git(tree, *args)
    monkeypatch.setattr(mergepreflight, "git", record_git)
    report = repo / "report.md"
    report.write_text(f"Review range: {base}..{tip}\n")
    monkeypatch.setattr(mergepreflight, "lint_ranges", lambda *args: [])
    monkeypatch.setattr(mergepreflight.reportlint, "lint", lambda *args: [])
    assert mergepreflight.preflight(report, tree=repo) == ([], [])
    assert mergepreflight.main([str(report), "--tree", str(repo)]) == 0
    assert any("mml1-1.0" in c for c in calls)


# Only operational ref literals are checked. Comments/docstrings, historical
# merge subjects and synthetic fixture text are not operational Git refs.
# intbranch1 left tools/flowreport.py as a live-owned follow-up; m7-cutprep1 converted it, so no file is exempt.
LIVE_FOLLOWUP = {}
# A ref string that starts with master (`master..X`, `origin/master`) or names it after a range operator (`HEAD..master`,
# `X...master`, the `"..master"` constant of f"{base}..master"; intbranch1 review #1, m7-toolcarry2).
REF = re.compile(r"^(?:\.\.\.?)?(?:refs/heads/|refs/remotes/origin/|origin/)?master(?:$|[.:^~])|\.\.\.?(?:origin/)?master(?:$|[.:^~])")


def literal_findings(path, text):
    if path.endswith(".py"):
        return [(node.lineno, node.value) for node in ast.walk(ast.parse(text))
                if isinstance(node, ast.Constant) and isinstance(node.value, str)
                and REF.search(node.value)]
    return [(n, line) for n, line in enumerate(text.splitlines(), 1)
            if not line.lstrip().startswith("#")
            and re.search(r"\bgit\s+(?:merge|merge-base|diff|rev-list|rev-parse|log)\b[^\n]*\bmaster\b", line)]


@pytest.mark.parametrize("src", ['"master..HEAD"', '"origin/master"', '"HEAD..master"', '"HEAD...master"', 'f"{base}..master"',
                                 'f"{base}...origin/master"', '"refs/heads/master"', '"master~1"'])
def test_literal_lint_finds_master_in_every_range_form(src):
    assert literal_findings("x.py", f"x = {src}\n")


@pytest.mark.parametrize("src", ['"mastery"', '"HEAD..masterplan"', '"master_plan"', '"the master copy"', '"main..HEAD"',
                                 '"docs/master.md"', 'f"{base}..main"'])
def test_literal_lint_leaves_other_strings(src):
    assert literal_findings("x.py", f"x = {src}\n") == []


def test_no_new_operational_master_literals():
    files = subprocess.check_output(["git", "ls-files", "tools"], cwd=ROOT, text=True).splitlines()
    findings = []
    for path in files:
        if path in LIVE_FOLLOWUP or not path.endswith((".py", ".sh")):
            continue
        findings.extend((path, n, value) for n, value in literal_findings(path, (ROOT / path).read_text()))
    assert findings == []


# m7-switch20a: the 1.0 -> 2.0 switch found seven tools that spelled the integration branch. A string constant (docstrings and
# comments are history) naming a code branch of the project is a finding, except the two statements about mml1-1.0 itself and
# tools/orch/cutover.py, the record of the 2026-12-06 cutover.
CODE_BRANCH = re.compile(r"mml1-\d+\.\d+")
BRANCH_FACTS = ("the frozen mml1-1.0", "(mml1-1.0 and the old master are in its history)")


def code_branch_literals(path, text):
    for fact in BRANCH_FACTS:
        text = text.replace(fact, "")
    if path.endswith(".py"):
        tree = ast.parse(text)
        docs = {id(node.value) for node in ast.walk(tree) if isinstance(node, ast.Expr) and isinstance(node.value, ast.Constant)}
        return [(node.lineno, node.value) for node in ast.walk(tree) if isinstance(node, ast.Constant) and id(node) not in docs
                and isinstance(node.value, str) and CODE_BRANCH.search(node.value)]
    return [(n, line) for n, line in enumerate(text.splitlines(), 1)
            if not line.lstrip().startswith("#") and CODE_BRANCH.search(line)]


def test_no_tool_spells_a_code_branch():
    files = subprocess.check_output(["git", "ls-files", "tools"], cwd=ROOT, text=True).splitlines()
    findings = []
    for path in files:
        if path == "tools/orch/cutover.py" or not path.endswith((".py", ".sh")):
            continue
        findings.extend((path, n, value) for n, value in code_branch_literals(path, (ROOT / path).read_text()))
    assert findings == []


@pytest.mark.parametrize("path,text,found", [
    ("x.py", 'git("rev-parse", "mml1-1.0")\n', True), ("x.py", 'm = f"merge mml1-2.0 {x}"\n', True),
    ("x.sh", "git merge --no-edit mml1-2.0\n", True), ("x.py", '"""mml1-1.0 history"""\n# mml1-1.0\n', False),
    ("x.sh", "# mml1-1.0\n", False), ("x.py", 't = "never touch the frozen mml1-1.0, master"\n', False)])
def test_code_branch_lint_controls(path, text, found):
    assert bool(code_branch_literals(path, text)) is found


# m7-switch20a: every form of the `integration:` line the reader accepts, and every file state it refuses (exit 2, nothing printed on stdout).
def run_helper(tmp_path, text):
    import os
    (tmp_path / "config").mkdir()
    (tmp_path / "tools").mkdir()
    (tmp_path / "tools/branches.py").write_text((ROOT / "tools/branches.py").read_text())
    if text is not None:
        (tmp_path / "config/branches.yaml").write_text(text)
    env = {k: v for k, v in os.environ.items() if k != "MML_INTEGRATION_BRANCH"}
    return subprocess.run([sys.executable, str(tmp_path / "tools/branches.py"), "integration"], env=env, capture_output=True, text=True)


@pytest.mark.parametrize("text", [
    "integration: some-int\n", "integration: some-int   # a comment\n", "integration:\tsome-int\n", "integration: some-int",
    "# integration: other\nintegration: some-int\nrelease_1_0_tag: v1\nrelease_1_0_1_tags: v2 v3\n"])
def test_setting_accepted_forms(tmp_path, text):
    r = run_helper(tmp_path, text)
    assert (r.returncode, r.stdout) == (0, "some-int\n")


@pytest.mark.parametrize("text", [
    None, "", "release_1_0_tag: v1\n", "integration:\n", "integration: a\nintegration: b\n", 'integration: "some-int"\n',
    "integration: 'some-int'\n", "integration: [some-int]\n", "integration: &x some-int\n", "integration: |\n  some-int\n",
    "  integration: some-int\n", "integration : some-int\n"])
def test_setting_refused_states(tmp_path, text):
    r = run_helper(tmp_path, text)
    assert r.returncode == 2 and r.stdout == "" and r.stderr.startswith("branches: ")


def test_literal_lint_negative_controls():
    assert literal_findings("tools/new.py", 'git("merge-base", "HEAD", "master")\n')
    assert literal_findings("tools/new.py", 'base = "origin/master..master"\n')
    assert literal_findings("tools/new.sh", 'git merge --no-ff master\n')
    assert not literal_findings("tools/new.py", '# git merge master\nmessage = "old master history"\n')
