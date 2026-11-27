"""tools/demotecheck.py (m7-demtrip1): the demotion tripwire. Synthetic tier maps for the judgement, a fixture git repo for the
whole run (its unit C file classified by the real preprocessor through tools/progress.py), and the brief's `Demote` lines."""
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import demotecheck as dc  # noqa: E402


# --- synthetic tier maps -----------------------------------------------------------------------------------------------------------

def judge(base, tip, brief="", allow=(), base_syms=None, tip_syms=None):
    pairs = dc.compare(base, tip, base_syms, tip_syms)
    return dc.judge(pairs, dc.demote_names(brief), allow)


def unnamed(dem):
    return [(l, b) for l, b, _, _, _, how in dem if how is None]


def test_demotion_named_passes():
    dem, promo = judge({("main", "Foo"): "matching"}, {("main", "Foo"): "functional"}, "Demote: Foo (D7 refused, user 11-26)\n")
    assert [(d[3], d[4], d[5]) for d in dem] == [("matching", "functional", "named")]
    assert unnamed(dem) == [] and promo == 0


def test_demotion_unnamed_fails():
    dem, _ = judge({("main", "Foo"): "matching", ("main", "Bar"): "matching"},
                   {("main", "Foo"): "asm", ("main", "Bar"): "matching"}, "Demote: Baz\n")
    assert unnamed(dem) == [("main", "Foo")]


def test_promotion_passes():
    dem, promo = judge({("st05", "func_80112345"): "asm", ("st05", "func_80112400"): "functional"},
                       {("st05", "func_80112345"): "matching", ("st05", "func_80112400"): "fakematch"})
    assert dem == [] and promo == 2


@pytest.mark.parametrize("frm,to", [("matching", "fakematch"), ("fakematch", "functional"), ("functional", "asm"),
                                    ("matching", "asm")])
def test_every_step_down_counts(frm, to):
    dem, _ = judge({("main", "F"): frm}, {("main", "F"): to})
    assert unnamed(dem) == [("main", "F")]


def test_unit_qualified_name_only_names_that_unit():
    base = {("st05", "func_80110000"): "matching", ("st06", "func_80110000"): "matching"}
    tip = {k: "functional" for k in base}
    dem, _ = judge(base, tip, "- Demote st05:func_80110000\n")
    assert unnamed(dem) == [("st06", "func_80110000")]


def test_rename_paired_by_address_and_named_by_either_name():
    base = {("main", "func_80012345"): "matching"}
    tip = {("main", "Pl_move_step"): "functional"}
    syms = {"main": {"Pl_move_step": 0x80012345}}
    dem, _ = judge(base, tip, tip_syms=syms)
    assert [(d[1], d[2], d[4]) for d in dem] == [("func_80012345", "Pl_move_step", "functional")]
    assert unnamed(dem) == [("main", "func_80012345")]
    dem, _ = judge(base, tip, "Demote: Pl_move_step\n", tip_syms=syms)
    assert unnamed(dem) == []
    # a rename that keeps the tier is no demotion
    dem, _ = judge(base, {("main", "Pl_move_step"): "matching"}, tip_syms=syms)
    assert dem == []


def test_missing_c_function_is_a_demotion_missing_asm_is_not():
    dem, _ = judge({("main", "Gone"): "matching", ("main", "AsmGone"): "asm"}, {})
    assert [(d[1], d[4]) for d in dem] == [("Gone", None)]


def test_allow_option():
    dem, _ = judge({("main", "Foo"): "matching"}, {("main", "Foo"): "functional"}, allow=("main:Foo",))
    assert dem[0][5] == "allowed" and unnamed(dem) == []


def test_demote_line_format():
    text = """# Task x
**No demotions unless named (user 2026-11-26).** A task demotes a MATCHING function only when
demotes it in prose: NotNamed
Demote: st05:func_80112345, Foo_bar (the D7 view, ruling 11-02)
- Demote `Baz` and Qux
  * **Demoted:** Quux
Demotes: Corge
> Demote Grault
Something else: Demote NotThis
DEMOTE: NotUpper
"""
    named = {n for _, n in dc.demote_names(text)}
    assert {"func_80112345", "Foo_bar", "Baz", "Qux", "Quux", "Corge", "Grault"} <= named
    assert not {"NotNamed", "NotThis", "NotUpper"} & named
    assert ("st05", "func_80112345") in dc.demote_names(text)


# --- a fixture repo, classified by the real preprocessor -----------------------------------------------------------------------------

def sh(cwd, *args):
    return subprocess.run(args, cwd=cwd, capture_output=True, text=True, check=True).stdout.strip()


A_BASE = """#include "include_asm.h"
void func_80010000(void) { }
void func_80010010(void) { }
#ifdef NON_MATCHING
void func_80010020(void) { }
#else
INCLUDE_ASM("asm/us/main/nonmatchings/a", func_80010020);
#endif
INCLUDE_ASM("asm/us/main/nonmatchings/a", func_80010030);
"""


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    (r / "src/main").mkdir(parents=True)
    (r / "include").mkdir()
    shutil.copy(ROOT / "include/include_asm.h", r / "include/include_asm.h")
    (r / "objdiff.json").write_text(json.dumps({"units": [{
        "name": "main/a", "target_path": "expected/us/main/src/main/a.c.o",
        "metadata": {"progress_categories": ["main"], "source_path": "src/main/a.c"}}]}))
    (r / "src/main/a.c").write_text(A_BASE)
    sh(r, "git", "init", "-q", "-b", "master")
    sh(r, "git", "-c", "user.name=t", "-c", "user.email=t@t", "add", "-A")
    sh(r, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "base")
    sh(r, "git", "checkout", "-qb", "lane")
    return r


def commit(r, text, msg="tip"):
    (r / "src/main/a.c").write_text(text)
    sh(r, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qam", msg)
    return sh(r, "git", "rev-parse", "HEAD")


def run_main(r, tip, *extra, capsys=None):
    rc = dc.main([tip, "--against", "master", "--repo", str(r), *extra])
    return rc, capsys.readouterr().out


def test_fixture_unnamed_demotion_fails(repo, capsys):
    # func_80010010 MATCHING -> FUNCTIONAL, func_80010000 MATCHING -> FAKEMATCH, func_80010030 ASM -> MATCHING
    tip = commit(repo, A_BASE.replace("void func_80010010(void) { }",
                                      "#ifdef NON_MATCHING\nvoid func_80010010(void) { }\n#else\n"
                                      "INCLUDE_ASM(\"asm/us/main/nonmatchings/a\", func_80010010);\n#endif")
                 .replace("void func_80010000(void) { }", "/* FAKEMATCH(D7): a test device, ruling 11-02 */\nvoid func_80010000(void) { }")
                 .replace("INCLUDE_ASM(\"asm/us/main/nonmatchings/a\", func_80010030);", "void func_80010030(void) { }"))
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 1
    assert "DEMOTED main:func_80010010 MATCHING -> FUNCTIONAL" in out
    assert "DEMOTED main:func_80010000 MATCHING -> FAKEMATCH" in out
    assert out.splitlines()[-1].startswith("demotecheck: 2 demotion(s), 2 not named, 1 promotion(s)")


def test_fixture_named_demotion_passes(repo, tmp_path, capsys):
    tip = commit(repo, A_BASE.replace("void func_80010010(void) { }",
                                      "#ifdef NON_MATCHING\nvoid func_80010010(void) { }\n#else\n"
                                      "INCLUDE_ASM(\"asm/us/main/nonmatchings/a\", func_80010010);\n#endif"))
    brief = tmp_path / "x-task.md"
    brief.write_text("# Task x\nDemote: func_80010010 (named by the user's ruling)\n")
    rc, out = run_main(repo, tip, "--brief", str(brief), capsys=capsys)
    assert rc == 0, out
    assert "DEMOTED main:func_80010010 MATCHING -> FUNCTIONAL (named)" in out
    assert "1 demotion(s), 0 not named" in out


def test_fixture_promotion_passes(repo, capsys):
    tip = commit(repo, A_BASE.replace("INCLUDE_ASM(\"asm/us/main/nonmatchings/a\", func_80010030);", "void func_80010030(void) { }"))
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 0, out
    assert "0 demotion(s), 0 not named, 1 promotion(s)" in out and "1 unit file(s) read" in out


def test_fixture_untouched_src_reads_nothing(repo, capsys):
    (repo / "README").write_text("x\n")
    sh(repo, "git", "add", "README")
    sh(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "docs")
    rc, out = run_main(repo, "HEAD", capsys=capsys)
    assert rc == 0 and "0 unit file(s) read" in out


def test_fixture_bad_revision_is_exit_2(repo, capsys):
    rc, out = run_main(repo, "nosuchrev", capsys=capsys)
    assert rc == 2 and "ERROR" in out


# --- the mergetip.sh step (a fake tools/demotecheck.py: the shell wiring only) -------------------------------------------------------

FAKE_DC = """import json, os, sys
open(os.environ["DC_ARGV"], "w").write(json.dumps(sys.argv[1:]))
rc = int(os.environ.get("DC_RC", "0"))
if rc == 1:
    print("DEMOTED st05:func_80112345 MATCHING -> FUNCTIONAL")
    print("demotecheck: 1 demotion(s), 1 not named, 0 promotion(s) (aaaa..bbbb, 1 unit file(s) read): st05:func_80112345")
elif rc == 2:
    print("demotecheck: ERROR objdiff.json is missing (run `make`)")
else:
    print("demotecheck: 0 demotion(s), 0 not named, 0 promotion(s) (aaaa..bbbb, 0 unit file(s) read)")
sys.exit(rc)
"""


@pytest.fixture
def mt_repo(tmp_path):
    r = tmp_path / "mt"
    (r / "tools/orch").mkdir(parents=True)
    sh(r, "git", "init", "-q", "-b", "master")
    sh(r, "git", "config", "user.name", "Demotecheck test")
    sh(r, "git", "config", "user.email", "demotecheck@example.invalid")
    for f in ("mergetip.sh", "mergetests.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / "tools/demotecheck.py").write_text(FAKE_DC)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "a.txt").write_text("a\n")
    sh(r, "git", "add", ".")
    sh(r, "git", "commit", "-qm", "base")
    sh(r, "git", "checkout", "-qb", "lane")
    (r / "b.txt").write_text("b\n")
    sh(r, "git", "add", "b.txt")
    sh(r, "git", "commit", "-qm", "lane")
    tip = sh(r, "git", "rev-parse", "HEAD")
    sh(r, "git", "checkout", "-q", "master")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake, tip, tmp_path / "argv.json"


def mergetip(r, fake, tip, argv, rc, **env):
    e = {k: v for k, v in os.environ.items() if k != "MERGETIP_ALLOW_DEMOTE"}
    e.update(PATH=f"{fake}:{os.environ['PATH']}", DC_RC=str(rc), DC_ARGV=str(argv), **env)
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=e, text=True, capture_output=True,
                          stdin=subprocess.DEVNULL)


def test_mergetip_holds_an_unnamed_demotion_before_any_merge(mt_repo):
    r, fake, tip, argv = mt_repo
    head = sh(r, "git", "rev-parse", "HEAD")
    res = mergetip(r, fake, tip, argv, 1)
    assert res.returncode == 1
    last = res.stdout.strip().splitlines()[-1]
    assert last.startswith("CHECK FAILED (demotions no brief names: st05:func_80112345) in lane (nothing merged"), res.stdout
    assert not (r / ".git/MERGE_HEAD").exists() and sh(r, "git", "rev-parse", "HEAD") == head
    assert json.loads(argv.read_text()) == [tip, "--against", "HEAD", "--find-tip"]
    assert "DEMOTED st05:func_80112345" in (r / ".team/orch/mergetip.log").read_text()


def test_mergetip_tool_error_refuses_without_check_failed(mt_repo):
    r, fake, tip, argv = mt_repo
    res = mergetip(r, fake, tip, argv, 2)
    assert res.returncode == 1 and "CHECK FAILED" not in res.stdout
    assert "mergetip.sh: tools/demotecheck.py failed (exit 2" in res.stdout and not (r / ".git/MERGE_HEAD").exists()


def test_mergetip_merges_a_clean_tip_and_passes_allow(mt_repo):
    r, fake, tip, argv = mt_repo
    res = mergetip(r, fake, tip, argv, 0, MERGETIP_ALLOW_DEMOTE="st05:func_80112345 Foo")
    assert res.returncode == 0, res.stdout + res.stderr
    assert json.loads(argv.read_text()) == [tip, "--against", "HEAD", "--find-tip", "--allow", "st05:func_80112345", "--allow", "Foo"]
    assert sh(r, "git", "log", "-1", "--format=%s").startswith("Merge lane at ")
