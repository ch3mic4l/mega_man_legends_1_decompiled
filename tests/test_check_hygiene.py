"""Synthetic Git trees: old hard-log locations fail staged and whole-tree hygiene."""
import subprocess
import sys
from pathlib import Path

import pytest

TOOL = Path(__file__).resolve().parents[1] / "tools/check_hygiene.py"


@pytest.mark.parametrize("path,rejected", [
    ("docs/hard-m7-late.md", True),
    ("docs/hard/hard-m7-late.md", False),
    ("docs/hard.md", False),
    ("docs/hard-ptrorder.md", False),
])
def test_hard_log_location(tmp_path, path, rejected):
    def git(*args):
        subprocess.run(["git", "-C", str(tmp_path), *args], check=True, capture_output=True)

    git("init", "-q")
    git("config", "user.name", "Synthetic")
    git("config", "user.email", "synthetic@example.invalid")
    doc = tmp_path / path
    doc.parent.mkdir(parents=True, exist_ok=True)
    doc.write_text("# Synthetic log\n")
    git("add", path)
    for mode in ("--staged", "--all"):
        if mode == "--all":
            git("commit", "-qm", "synthetic log")
        result = subprocess.run([sys.executable, str(TOOL), mode], cwd=tmp_path,
                                capture_output=True, text=True)
        assert result.returncode == int(rejected), result.stderr
        if rejected:
            assert f"fix: git mv {path} docs/hard/" in result.stderr


# --pre-push (m7-pushhyg1): content rules on every pushed blob, layout rules only on the pushed tip's tree.
ZERO = "0" * 40


class Repo:
    def __init__(self, root):
        self.root = root
        self.git("init", "-q")
        self.git("config", "user.name", "Synthetic")
        self.git("config", "user.email", "synthetic@example.invalid")
        self.write("README.md", b"synthetic\n")
        self.commit("base")
        self.base = self.head()

    def git(self, *args):
        return subprocess.run(["git", "-C", str(self.root), *args], check=True, capture_output=True,
                              text=True).stdout.strip()

    def write(self, path, data):
        f = self.root / path
        f.parent.mkdir(parents=True, exist_ok=True)
        f.write_bytes(data)
        self.git("add", path)

    def commit(self, msg):
        self.git("commit", "-qm", msg)

    def head(self):
        return self.git("rev-parse", "HEAD")

    def pre_push(self, remote=None):
        line = f"refs/heads/master {self.head()} refs/heads/master {remote or self.base}\n"
        return subprocess.run([sys.executable, str(TOOL), "--pre-push"], cwd=self.root, input=line,
                              capture_output=True, text=True)


def test_pre_push_historical_hard_log_moved_passes(tmp_path):
    r = Repo(tmp_path)
    r.write("docs/hard-m7-x.md", b"# old place\n")
    r.commit("old place")
    (tmp_path / "docs/hard").mkdir()
    r.git("mv", "docs/hard-m7-x.md", "docs/hard/hard-m7-x.md")
    r.commit("move")
    res = r.pre_push()
    assert res.returncode == 0, res.stderr


def test_pre_push_tip_hard_log_old_place_refused(tmp_path):
    r = Repo(tmp_path)
    r.write("docs/hard-m7-x.md", b"# old place\n")
    r.commit("old place")
    res = r.pre_push()
    assert res.returncode == 1
    assert "fix: git mv docs/hard-m7-x.md docs/hard/" in res.stderr


def test_pre_push_tip_layout_checked_even_if_already_on_remote(tmp_path):
    r = Repo(tmp_path)
    r.write("docs/hard-m7-x.md", b"# old place\n")
    r.commit("old place")
    remote = r.head()
    r.write("notes.md", b"later\n")
    r.commit("later")
    res = r.pre_push(remote)
    assert res.returncode == 1 and "docs/hard-m7-x.md" in res.stderr


@pytest.mark.parametrize("path,data,problem", [
    ("disc/track.bin", b"synthetic", "forbidden extension (.bin)"),
    ("notes/exe.txt", b"PS-X EXE\0" + b"x" * 64, "PS-X EXE"),
])
def test_pre_push_historical_game_data_refused(tmp_path, path, data, problem):
    r = Repo(tmp_path)
    r.write(path, data)
    r.commit("game data")
    r.git("rm", "-q", path)
    r.commit("removed again")
    res = r.pre_push()
    assert res.returncode == 1 and problem in res.stderr, res.stderr


@pytest.mark.parametrize("size,refused", [(600 * 1024, False), (4 * 1024 * 1024 + 1, True)])
def test_pre_push_historical_naming_file_allowance(tmp_path, size, refused):
    r = Repo(tmp_path)
    r.write("docs/naming.md", b"| row |\n" * (size // 8) + b"|" * (size % 8))
    r.commit("old single naming file")
    r.write("docs/naming.md", b"# split\n")
    r.commit("split")
    res = r.pre_push()
    assert res.returncode == int(refused), res.stderr
    if refused:
        assert "too large" in res.stderr


def test_pre_push_tip_naming_file_oversized_refused(tmp_path):
    r = Repo(tmp_path)
    r.write("docs/naming-log.md", b"| row |\n" * (600 * 1024 // 8))
    r.commit("oversized single log at the tip")
    res = r.pre_push()
    assert res.returncode == 1 and "exception ended with the naming split" in res.stderr, res.stderr


def test_staged_naming_file_oversized_refused(tmp_path):
    r = Repo(tmp_path)
    r.write("docs/naming.md", b"| row |\n" * (600 * 1024 // 8))
    res = subprocess.run([sys.executable, str(TOOL), "--staged"], cwd=tmp_path, capture_output=True, text=True)
    assert res.returncode == 1 and "too large" in res.stderr, res.stderr


# docs/pc-port.md's 1 MiB exception ended when m7-pcportdo20a split it into docs/pc-port/: historical blobs stay pushable
# up to 1 MiB, while the tip and staged tree enforce the standard 512 KiB limit (and game-data checks still apply).
@pytest.mark.parametrize("size,refused", [
    (600 * 1024, False),
    (1024 * 1024, False),
    (1024 * 1024 + 1, True),
])
def test_pre_push_historical_pc_port_allowance(tmp_path, size, refused):
    r = Repo(tmp_path)
    r.write("docs/pc-port.md", b"| row |\n" * (size // 8) + b"|" * (size % 8))
    r.commit("old single pc-port file")
    r.write("docs/pc-port.md", b"# split index\n")
    r.commit("split")
    res = r.pre_push()
    assert res.returncode == int(refused), res.stderr
    if refused:
        assert "too large" in res.stderr


@pytest.mark.parametrize("path,data,staged_problem,push_problem", [
    ("docs/pc-port.md", b"| row |\n" * (512 * 1024 // 8), None, None),
    ("docs/pc-port.md", b"| row |\n" * (512 * 1024 // 8) + b"|", "too large", "exception ended with the pc-port split"),
    ("docs/pc-port-2.md", b"| row |\n" * (512 * 1024 // 8) + b"|", "too large", "too large"),
    ("docs/pc-port.md", b"PS-X EXE" + b"\0" * 8, "PS-X EXE", "PS-X EXE"),
], ids=["at-512KiB", "over-512KiB", "other-path", "game-data"])
def test_pc_port_size_limit_after_split(tmp_path, path, data, staged_problem, push_problem):
    r = Repo(tmp_path)
    r.write("docs/pc-port/intro.md", b"## Intro\n")
    r.commit("split dir present")
    r.write(path, data)
    staged = subprocess.run([sys.executable, str(TOOL), "--staged"], cwd=tmp_path, capture_output=True, text=True)
    r.commit("the document")
    push = r.pre_push()
    assert staged.returncode == int(staged_problem is not None), staged.stderr
    if staged_problem:
        assert staged_problem in staged.stderr
    assert push.returncode == int(push_problem is not None), push.stderr
    if push_problem:
        assert push_problem in push.stderr


@pytest.mark.parametrize("size,refused", [
    (600 * 1024, False),
    (1024 * 1024, False),
    (1024 * 1024 + 1, True),
])
def test_pre_push_presplit_pc_port_tip_allowed_up_to_1mib(tmp_path, size, refused):
    """Pre-split tips (no docs/pc-port/) keep the 1 MiB allowance in --pre-push so open lanes stay publishable."""
    r = Repo(tmp_path)
    r.write("docs/pc-port.md", b"| row |\n" * (size // 8) + b"|" * (size % 8))
    staged = subprocess.run([sys.executable, str(TOOL), "--staged"], cwd=tmp_path, capture_output=True, text=True)
    assert staged.returncode == 1 and "too large" in staged.stderr, staged.stderr
    r.commit("pre-split pc-port tip")
    res = r.pre_push()
    assert res.returncode == int(refused), res.stderr
    if refused:
        assert "too large" in res.stderr


# The README banner (user 2026-11-28): binary content is allowed for that exact path only, never by extension.
@pytest.mark.parametrize("path,rejected", [
    ("docs/images/banner.jpg", False),
    ("docs/images/banner-full.png", False),
    ("docs/images/other.jpg", True),
    ("docs/images/other.png", True),
    ("banner.jpg", True),
])
def test_binary_allowed_only_for_the_banner_path(tmp_path, path, rejected):
    repo = Repo(tmp_path)
    repo.write(path, b"\xff\xd8\xff\xe0\0\x10JFIF\0synthetic")
    result = subprocess.run([sys.executable, str(TOOL), "--staged"], cwd=tmp_path, capture_output=True, text=True)
    assert result.returncode == int(rejected), result.stderr
    assert ("is a binary file" in result.stderr) == rejected


# Local lane/session files (m7-pubaudit1): .team/, handoffs/ and the top-level HANDOFF.md are never tracked.
@pytest.mark.parametrize("path,rejected", [
    (".team/m7-x-r1-report.md", True),
    (".team/orch/notes.txt", True),
    ("handoffs/HANDOFF-2026-12-02-0100.md", True),
    ("HANDOFF.md", True),
    ("docs/team.md", False),
    ("docs/HANDOFF.md", False),
    ("tools/orch/handoffs.py", False),
    (".teamrc", False),
])
def test_local_only_files_refused(tmp_path, path, rejected):
    r = Repo(tmp_path)
    r.write(path, b"synthetic\n")
    res = subprocess.run([sys.executable, str(TOOL), "--staged"], cwd=tmp_path, capture_output=True, text=True)
    assert res.returncode == int(rejected), res.stderr
    r.commit("tracked")
    res_all = subprocess.run([sys.executable, str(TOOL), "--all"], cwd=tmp_path, capture_output=True, text=True)
    res_push = r.pre_push()
    for res in (res_all, res_push):
        assert res.returncode == int(rejected), res.stderr
        assert ("local lane/session file" in res.stderr) == rejected


def test_pre_push_historical_local_file_untracked_passes(tmp_path):
    r = Repo(tmp_path)
    r.write(".team/m7-x-r1-report.md", b"synthetic\n")
    r.commit("slipped in")
    r.git("rm", "-q", "--cached", ".team/m7-x-r1-report.md")
    r.commit("untracked again")
    res = r.pre_push()
    assert res.returncode == 0, res.stderr


# Gitlinks (m7-pubaudit1fix1): the local-only path rule covers submodule pointers too, including a gitlink that
# occupies .team or handoffs itself; the gitlink exemption stays for the blob/size (content) rules only.
def add_gitlink(r, path):
    r.git("update-index", "--add", "--cacheinfo", f"160000,{r.base},{path}")


def run_mode(r, mode):
    return subprocess.run([sys.executable, str(TOOL), mode], cwd=r.root, capture_output=True, text=True)


@pytest.mark.parametrize("path,rejected", [
    (".team/nested", True),
    (".team", True),
    ("handoffs/nested", True),
    ("handoffs", True),
    ("HANDOFF.md", True),
    ("tools/synthetic-sub", False),
    ("tools/nested/synthetic-sub", False),
])
def test_local_only_gitlinks_refused(tmp_path, path, rejected):
    r = Repo(tmp_path)
    add_gitlink(r, path)
    res = run_mode(r, "--staged")
    assert res.returncode == int(rejected), res.stderr
    r.commit("gitlink")
    for res in (run_mode(r, "--all"), r.pre_push()):
        assert res.returncode == int(rejected), res.stderr
        assert ("local lane/session file" in res.stderr) == rejected


def test_pre_push_tip_local_gitlink_refused_even_if_already_on_remote(tmp_path):
    """Tip-only layout rule: the gitlink came in an earlier commit the remote already has; the pushed tip still holds it."""
    r = Repo(tmp_path)
    add_gitlink(r, ".team")
    r.commit("gitlink")
    remote = r.head()
    r.write("docs/later.md", b"synthetic\n")
    r.commit("later")
    res = r.pre_push(remote)
    assert res.returncode == 1, res.stderr
    assert ".team: is a local lane/session file" in res.stderr


@pytest.mark.parametrize("path", [".team/nested", ".team", "handoffs", "HANDOFF.md"])
def test_pre_push_historical_local_gitlink_removed_passes(tmp_path, path):
    r = Repo(tmp_path)
    add_gitlink(r, path)
    r.commit("slipped in")
    r.git("rm", "-q", "--cached", path)
    r.commit("removed again")
    res = r.pre_push()
    assert res.returncode == 0, res.stderr
