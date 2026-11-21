"""mergetip.sh resolves a conflicted config/symbols.us.*.txt through tools/orch/symmerge.py (m7-symunion1): tmp git repos,
fake build tools (configure.py, ninja and make are no-ops), nothing of the real tree touched."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SYM = "config/symbols.us.st05.txt"
HEAD = "// Game symbols for ST05 (overlay).\n// CD loader, by address\n"
BASE = HEAD + "func_80120000 = 0x80120000; // type:func\nfunc_80120100 = 0x80120100; // type:func\n"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Symmerge test")
    git(r, "config", "user.email", "symmerge@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    for f in ("mergetip.sh", "symmerge.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "config").mkdir()
    (r / SYM).write_text(BASE)
    git(r, "add", ".")
    git(r, "commit", "-qm", "base")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def sides(r, ours, theirs):
    """Commit THEIRS on branch lane and OURS on master; return the lane tip."""
    git(r, "checkout", "-q", "-b", "lane")
    (r / SYM).write_text(theirs)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    (r / SYM).write_text(ours)
    git(r, "commit", "-qam", "master")
    return tip


def mergetip(r, fake, tip):
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True,
                          capture_output=True, stdin=subprocess.DEVNULL)


def test_both_appended_is_resolved(repo):
    r, fake = repo
    tip = sides(r, BASE + "Ours_new = 0x80120200; // type:func\n", BASE + "Theirs_new = 0x80120300; // type:func\n")
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / SYM).read_text() == BASE + "Ours_new = 0x80120200; // type:func\nTheirs_new = 0x80120300; // type:func\n"
    msg = git(r, "log", "-1", "--format=%B")
    assert f"{SYM}: symbols merged (symmerge.py" in msg
    assert not (r / ".git/MERGE_HEAD").exists()


def test_rename_and_append_is_resolved(repo):
    r, fake = repo
    renamed = BASE.replace("func_80120100 = 0x80120100", "Shop_draw = 0x80120100")
    ours = BASE.replace("func_80120000 = 0x80120000", "Shop_init = 0x80120000")
    tip = sides(r, ours + "Ours_new = 0x80120200; // type:func\n", renamed)
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    out = (r / SYM).read_text()
    assert out == HEAD + ("Shop_init = 0x80120000; // type:func\nShop_draw = 0x80120100; // type:func\n"
                          "Ours_new = 0x80120200; // type:func\n")
    assert "func_80120100" not in out


def test_one_address_named_differently_is_refused(repo):
    r, fake = repo
    tip = sides(r, BASE.replace("func_80120100 =", "Shop_draw ="), BASE.replace("func_80120100 =", "Shop_paint ="))
    res = mergetip(r, fake, tip)
    assert res.returncode == 1
    assert f"MERGE CONFLICT in lane: {SYM} (symmerge refused" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", SYM)
    assert "address 0x80120100 on two lines" in (r / ".team/orch/mergetip.log").read_text()


def test_duplicate_name_is_refused(repo):
    r, fake = repo
    tip = sides(r, BASE + "Shop_draw = 0x80120200; // type:func\n", BASE + "Shop_draw = 0x80120300; // type:func\n")
    res = mergetip(r, fake, tip)
    assert res.returncode == 1
    assert f"MERGE CONFLICT in lane: {SYM} (symmerge refused" in res.stdout
    assert (r / ".git/MERGE_HEAD").exists()
    assert "name Shop_draw on two lines" in (r / ".team/orch/mergetip.log").read_text()


def test_neighbouring_renames_keep_address_order():
    sys.path.insert(0, str(ROOT / "tools/orch"))
    from symmerge import merge
    h, a, b, c = "// h", "func_A = 0x10;", "func_B = 0x20;", "func_C = 0x30;"
    result, why = merge([h, a, b, c], [h, "Name_a = 0x10;", b, c], [h, a, "Name_b = 0x20;", c])
    assert why is None and result == [h, "Name_a = 0x10;", "Name_b = 0x20;", c]
    result, why = merge([h, a], [h, a, a], [h, a])
    assert result is None and "entry repeated in OURS" in why
