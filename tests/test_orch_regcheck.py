"""tools/orch/regcheck.py and its step in tools/orch/mergetip.sh (m7-sceneal1): the merged functest registry must hold both sides'
registered tests, read from preprocessed text. The m7-harden8fix4 r1 review P2 #1 case (OURS comments `alpha` out with delimiters split
by backslash-newline, THEIRS adds `beta` after `alpha`: tools/orch/regmerge.py puts `beta` inside the comment) and a plain two-sided
append. Synthetic registry texts and tmp repos with fake build tools; no game data."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import conflict, install

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import regcheck  # noqa: E402

pytestmark = pytest.mark.skipif(shutil.which("gcc") is None, reason="needs host gcc (the preprocessor)")


def decls(*names):
    return "".join(f"void functest_{n}(void);\n" for n in names)


HDR = "#ifndef FUNCTEST_H\n#define FUNCTEST_H\n#include <stddef.h>\n"
END = "#endif\n"
BASE = HDR + decls("a", "alpha", "z") + END
# OURS: alpha commented out; the comment's delimiters are split by backslash-newline, so each is a line of its own
OURS = HDR + decls("a") + "/\\\n*\n" + decls("alpha") + "*\\\n/\n" + decls("z") + END
THEIRS = HDR + decls("a", "alpha", "beta", "z") + END


def regmerge(tmp_path, base, ours, theirs):
    paths = []
    for name, text in (("base", base), ("ours", ours), ("theirs", theirs)):
        p = tmp_path / name
        p.write_text(text)
        paths.append(str(p))
    out = tmp_path / "out"
    res = subprocess.run([sys.executable, str(ROOT / "tools/orch/regmerge.py"), *paths, str(out)], capture_output=True, text=True)
    assert res.returncode == 0, res.stdout + res.stderr
    return out.read_text()


def test_registered_reads_preprocessed_text():
    assert regcheck.registered(BASE) == {"a", "alpha", "z"}
    assert regcheck.registered(OURS) == {"a", "z"}                      # the split-delimiter comment registers nothing
    assert regcheck.registered("#if 0\n" + decls("off") + "#endif\n" + decls("on") + "/* " + decls("c") + "*/\n") == {"on"}
    table = decls("x", "y") + 'static const struct { const char *name; void (*run)(void); } tests[] = {\n' \
        '    {"x", functest_x},\n// {"y", functest_y},\n};\n'
    assert regcheck.registered(table) == {"x=x"}                # main.c (name=function suffix): the table rows, not the declarations


def test_the_review_case_regmerge_drops_beta_and_regcheck_refuses(tmp_path):
    merged = regmerge(tmp_path, BASE, OURS, THEIRS)
    assert "void functest_beta(void);" in merged                         # the text is there...
    assert "beta" not in regcheck.registered(merged)                     # ...inside the comment
    assert regcheck.check(BASE, OURS, THEIRS, merged) == (["beta"], [])
    for name, text in (("b", BASE), ("o", OURS), ("t", THEIRS), ("m", merged)):
        (tmp_path / name).write_text(text)
    res = subprocess.run([sys.executable, str(ROOT / "tools/orch/regcheck.py"), *(str(tmp_path / n) for n in "botm")],
                         capture_output=True, text=True)
    assert res.returncode == 1 and "missing from the merged registry: beta" in res.stdout


def test_a_plain_two_sided_append_passes(tmp_path):
    base, ours, theirs = (HDR + decls(*n) + END for n in (("a",), ("a", "x"), ("a", "y")))
    merged = regmerge(tmp_path, base, ours, theirs)
    assert regcheck.registered(merged) == {"a", "x", "y"}
    assert regcheck.check(base, ours, theirs, merged) == ([], [])


def test_a_removal_on_one_side_is_kept_removed_and_a_lost_or_new_name_is_reported():
    base, ours, theirs = (HDR + decls(*n) + END for n in (("a", "old"), ("a", "new"), ("a", "old", "y")))
    assert regcheck.check(base, ours, theirs, HDR + decls("a", "new", "y") + END) == ([], [])
    assert regcheck.check(base, ours, theirs, HDR + decls("a", "new", "y", "old") + END) == ([], ["old"])
    assert regcheck.check(base, ours, theirs, HDR + decls("a", "y") + END) == (["new"], [])


def test_a_text_that_does_not_preprocess_exits_2(tmp_path):
    for n in "botm":
        (tmp_path / n).write_text(decls("a") + ("#if\n" if n == "m" else ""))
    res = subprocess.run([sys.executable, str(ROOT / "tools/orch/regcheck.py"), *(str(tmp_path / n) for n in "botm")],
                         capture_output=True, text=True)
    assert res.returncode == 2 and "cannot read the registered tests" in res.stdout


# --- the mergetip.sh step -------------------------------------------------------------------------------------------------------


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Regcheck test")
    git(r, "config", "user.email", "regcheck@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("orch/mergetip.sh", "orch/mergetests.py", "orch/regmerge.py", "orch/regcheck.py", "claimslint.py"):
        shutil.copyfile(ROOT / "tools" / f, r / "tools" / f)
    shutil.copytree(ROOT / "tools/orch/pytest_hook", r / "tools/orch/pytest_hook")
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "src/pc/functest").mkdir(parents=True)
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def merge(r, fake, base, ours, theirs):
    h = r / "src/pc/functest/functest.h"
    h.write_text(base)
    git(r, "add", "-A")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    h.write_text(theirs)
    git(r, "commit", "-qam", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    h.write_text(ours)
    git(r, "commit", "-qam", "master")
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def test_mergetip_refuses_the_review_case(repo):
    r, fake = repo
    res = merge(r, fake, BASE, OURS, THEIRS)
    assert res.returncode == 1, res.stdout + res.stderr
    assert ("MERGE CONFLICT in lane: src/pc/functest/functest.h (the merged registry is not both sides' tests: "
            "tools/orch/regcheck.py; see ") in res.stdout
    assert "missing from the merged registry: beta" in (r / ".team/orch/mergetip.log").read_text()
    assert git(conflict(r), "log", "-1", "--format=%s") == "master"


def test_mergetip_merges_a_plain_two_sided_append(repo):
    r, fake = repo
    res = merge(r, fake, *(HDR + decls(*n) + END for n in (("a",), ("a", "x"), ("a", "y"))))
    assert res.returncode == 0, res.stdout + res.stderr
    assert git(r, "log", "-1", "--format=%s").startswith("Merge lane at ")
    assert regcheck.registered((r / "src/pc/functest/functest.h").read_text()) == {"a", "x", "y"}


# m7-sceneal1 r1 review P2 #1: OURS adds `beta` after a backslash-continued line comment, THEIRS adds the same declaration
# without the comment; regmerge.py returns OURS byte for byte, so the staged file equals HEAD, and the gate must still check it
LC_BASE = HDR + decls("a", "z") + END
LC_OURS = HDR + decls("a") + "// a continued comment \\\n" + decls("beta", "z") + END
LC_THEIRS = HDR + decls("a", "beta", "z") + END


def test_the_line_comment_case_regmerge_returns_ours_and_regcheck_refuses(tmp_path):
    merged = regmerge(tmp_path, LC_BASE, LC_OURS, LC_THEIRS)
    assert merged == LC_OURS                                             # byte for byte OURS...
    assert "beta" not in regcheck.registered(merged)                     # ...whose beta is inside the comment
    assert regcheck.check(LC_BASE, LC_OURS, LC_THEIRS, merged) == (["beta"], [])


def test_mergetip_refuses_a_resolve_equal_to_head(repo):
    r, fake = repo
    res = merge(r, fake, LC_BASE, LC_OURS, LC_THEIRS)
    assert res.returncode == 1, res.stdout + res.stderr
    assert "the merged registry is not both sides' tests: tools/orch/regcheck.py" in res.stdout
    assert "missing from the merged registry: beta" in (r / ".team/orch/mergetip.log").read_text()
    assert git(conflict(r), "log", "-1", "--format=%s") == "master"
