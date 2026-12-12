"""tools/branchclash.py: the section-level skip rule check, on a throwaway repository."""
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import branchclash  # noqa: E402


def test_portable_branch_roster():
    assert set(branchclash.OPEN_BRANCHES) == {
        "farmhits", "decomp", "lane3", "lane4", "swfix", "lane6", "lane7", "lane8", "lane9",
    }


def run(repo, *args):
    subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True)


def write(repo, path, text):
    p = repo / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


def make_repo(tmp_path):
    repo = tmp_path / "r"
    repo.mkdir()
    run(repo, "init", "-q", "-b", "master")
    run(repo, "config", "user.email", "t@example.invalid")
    run(repo, "config", "user.name", "t")
    write(repo, "src/a.c", "".join(f"line {i}\n" for i in range(40)))
    write(repo, "docs/naming.md", "row 0\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "base")
    return repo


def commit_edit(repo, branch, path, old, new, start=None):
    run(repo, "checkout", "-q", "-B", branch, *( [start] if start else [] ))
    p = repo / path
    p.write_text(p.read_text().replace(old, new))
    run(repo, "commit", "-q", "-am", f"{branch} edit")


def test_different_sections_of_one_file_are_ok(tmp_path, capsys):
    repo = make_repo(tmp_path)
    commit_edit(repo, "other", "src/a.c", "line 2\n", "other 2\n", "master")
    commit_edit(repo, "mine", "src/a.c", "line 30\n", "mine 30\n", "master")
    assert branchclash.main(["--repo", str(repo), "--branches", "master,other"]) == 0
    assert capsys.readouterr().out.splitlines()[-1].startswith("branchclash: OK")


def test_same_section_is_a_conflict(tmp_path, capsys):
    repo = make_repo(tmp_path)
    commit_edit(repo, "other", "src/a.c", "line 2\n", "other 2\n", "master")
    commit_edit(repo, "mine", "src/a.c", "line 2\n", "mine 2\n", "master")
    assert branchclash.main(["--repo", str(repo), "--branches", "master,other"]) == 1
    assert capsys.readouterr().out.splitlines()[-1] == "branchclash: CONFLICT src/a.c with other"


def test_a_docs_conflict_is_listed_but_not_counted(tmp_path, capsys):
    repo = make_repo(tmp_path)
    commit_edit(repo, "other", "docs/naming.md", "row 0\n", "row 0\nother row\n", "master")
    commit_edit(repo, "mine", "docs/naming.md", "row 0\n", "row 0\nmy row\n", "master")
    assert branchclash.main(["--repo", str(repo), "--branches", "other"]) == 0
    out = capsys.readouterr().out
    assert "not counted: docs/naming.md" in out


def test_a_missing_branch_is_ignored(tmp_path, capsys):
    repo = make_repo(tmp_path)
    commit_edit(repo, "mine", "src/a.c", "line 2\n", "mine 2\n", "master")
    assert branchclash.main(["--repo", str(repo), "--branches", "nosuch"]) == 0
    assert "nosuch: no such branch, ignored" in capsys.readouterr().out


def test_detached_job_compares_with_integration_sha(tmp_path, capsys):
    repo = make_repo(tmp_path)
    commit_edit(repo, "mine", "src/a.c", "line 2\n", "mine 2\n", "master")
    commit_edit(repo, "master", "src/a.c", "line 2\n", "integration 2\n", "master")
    master = branchclash.git(repo, "rev-parse", "master").stdout.strip()
    run(repo, "checkout", "--detach", "mine")
    run(repo, "branch", "-D", "master", "mine")
    assert branchclash.main(["--repo", str(repo), "--master", master]) == 1
    assert capsys.readouterr().out.splitlines()[-1] == f"branchclash: CONFLICT src/a.c with {master}"
    assert branchclash.main(["--repo", str(repo), "--master", "missing", "--base", "HEAD"]) == 2


def test_the_neon_lane_is_an_open_branch_by_default(tmp_path, capsys):
    """m7-agykind1 r1: the Neon lane (branch `neon`, `~/MML1-neon`) is checked without `--branches`."""
    assert "neon" in branchclash.OPEN_BRANCHES
    repo = make_repo(tmp_path)
    commit_edit(repo, "neon", "src/a.c", "line 2\n", "neon 2\n", "master")
    commit_edit(repo, "mine", "src/a.c", "line 2\n", "mine 2\n", "master")
    assert branchclash.main(["--repo", str(repo)]) == 1
    assert capsys.readouterr().out.splitlines()[-1] == "branchclash: CONFLICT src/a.c with neon"
