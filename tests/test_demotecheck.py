"""tools/demotecheck.py (m7-demtrip1, m7-demtrip1fix): the demotion tripwire. Synthetic tier maps for the judgement, a fixture git
repo for the whole run (its unit C files classified by the real preprocessor through tools/progress.py, its unit index read from each
revision's own config/), and the brief's `Demote` lines. Synthetic fixtures only: no game code is read."""
import json
import os
import random
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import install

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


# b.c: an unchanged unit whose arm a header macro picks (the review's P2 #1 case)
B_SRC = """#include "include_asm.h"
#include "keep.h"
#if KEEP_C
void func_80020000(void) { }
#else
INCLUDE_ASM("asm/us/main/nonmatchings/b", func_80020000);
#endif
"""
KEEP_H = "#include \"keep_inner.h\"\n"                 # keep.h -> keep_inner.h: followed transitively


def splat_yaml(names):
    return ("options:\n  src_path: src/main\nsegments:\n  - name: main\n    type: code\n    subsegments:\n"
            + "".join(f"      - [0x{0x100 * i:x}, c, {n}]\n" for i, n in enumerate(names)))


def write_config(r, names):
    (r / "config/splat.us.main.yaml").write_text(splat_yaml(names))


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    (r / "src/main").mkdir(parents=True)
    (r / "include").mkdir()
    (r / "config").mkdir()
    shutil.copy(ROOT / "include/include_asm.h", r / "include/include_asm.h")
    (r / "config/units.us.yaml").write_text("units:\n  main:\n    splat: config/splat.us.main.yaml\n    compiler: main\n")
    (r / "config/compilers.yaml").write_text("default:\n  g: 0\n  cpp:\n    flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]\n"
                                             "units:\n  main: {}\n")
    write_config(r, ["a", "b"])
    (r / "include/keep.h").write_text(KEEP_H)
    (r / "include/keep_inner.h").write_text("#define KEEP_C 1\n")
    (r / "src/main/a.c").write_text(A_BASE)
    (r / "src/main/b.c").write_text(B_SRC)
    sh(r, "git", "init", "-q", "-b", "master")
    sh(r, "git", "-c", "user.name=t", "-c", "user.email=t@t", "add", "-A")
    sh(r, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "base")
    sh(r, "git", "checkout", "-qb", "lane")
    return r


def commit(r, text=None, msg="tip", path="src/main/a.c"):
    if text is not None:
        (r / path).write_text(text)
    sh(r, "git", "add", "-A")
    sh(r, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", msg)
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
    # no objdiff.json anywhere: the index is the revisions' own config/
    assert not (repo / "objdiff.json").exists()


def test_fixture_untouched_src_reads_nothing(repo, capsys):
    (repo / "README").write_text("x\n")
    sh(repo, "git", "add", "README")
    sh(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "docs")
    rc, out = run_main(repo, "HEAD", capsys=capsys)
    assert rc == 0 and "0 unit file(s) read" in out


# --- P2 #1: a header-only change that demotes an unchanged unit's function --------------------------------------------------------

def test_fixture_header_macro_demotion_fails_unless_named(repo, tmp_path, capsys):
    tip = commit(repo, "#define KEEP_C 0\n", "header only", path="include/keep_inner.h")
    assert sh(repo, "git", "diff", "--name-only", "master", tip) == "include/keep_inner.h"
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 1, out
    assert "DEMOTED main:func_80020000 MATCHING -> ASM" in out
    assert out.splitlines()[-1].startswith("demotecheck: 1 demotion(s), 1 not named") and "1 unit file(s) read" in out
    brief = tmp_path / "h-task.md"
    brief.write_text("# Task h\nDemote: func_80020000 (named)\n")
    rc, out = run_main(repo, tip, "--brief", str(brief), capsys=capsys)
    assert rc == 0 and "MATCHING -> ASM (named)" in out


def test_fixture_header_change_that_keeps_tiers_passes(repo, capsys):
    tip = commit(repo, "#define KEEP_C 1\n/* a comment */\n", "header only", path="include/keep_inner.h")
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 0 and "0 demotion(s)" in out and "1 unit file(s) read" in out     # b.c only: a.c does not include keep.h


def test_fixture_header_switch_under_non_matching_is_seen(repo, capsys):
    # a header the unit reads only in the -DNON_MATCHING build: its change makes func_80010020 asm there too (FUNCTIONAL -> ASM)
    (repo / "include/nm.h").write_text("#define NM_C 1\n")
    commit(repo, A_BASE.replace("#ifdef NON_MATCHING\nvoid func_80010020",
                                "#ifdef NON_MATCHING\n#include \"nm.h\"\n#endif\n#if defined(NON_MATCHING) && NM_C\nvoid func_80010020"),
           "base2")
    sh(repo, "git", "branch", "-f", "master", "HEAD")
    tip = commit(repo, "#define NM_C 0\n", "nm", path="include/nm.h")
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 1 and "DEMOTED main:func_80010020 FUNCTIONAL -> ASM" in out, out


# --- P2 #2: a unit file renamed with its config ------------------------------------------------------------------------------------

def rename_a(repo, text=None):
    sh(repo, "git", "mv", "src/main/a.c", "src/main/renamed.c")
    write_config(repo, ["renamed", "b"])
    return commit(repo, text, "rename", path="src/main/renamed.c")


def test_fixture_pure_rename_passes(repo, capsys):
    tip = rename_a(repo)
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("demotecheck: 0 demotion(s), 0 not named, 0 promotion(s)")
    assert "2 unit file(s) read" in out                    # src/main/a.c at the base, src/main/renamed.c at the tip


def test_fixture_rename_with_a_demotion_fails(repo, capsys):
    tip = rename_a(repo, A_BASE.replace("void func_80010010(void) { }",
                                        "INCLUDE_ASM(\"asm/us/main/nonmatchings/renamed\", func_80010010);"))
    rc, out = run_main(repo, tip, capsys=capsys)
    assert rc == 1, out
    assert "DEMOTED main:func_80010010 MATCHING -> ASM" in out
    assert out.splitlines()[-1].startswith("demotecheck: 1 demotion(s), 1 not named") and out.count("DEMOTED") == 1


def test_fixture_rename_without_its_config_is_said_not_dropped(repo, capsys):
    sh(repo, "git", "mv", "src/main/a.c", "src/main/renamed.c")
    tip = commit(repo, None, "rename, config forgotten")
    rc = dc.main([tip, "--against", "master", "--repo", str(repo)])
    out, err = capsys.readouterr()
    assert rc == 1 and "MATCHING -> MISSING" in out    # the base's functions are gone from every tip unit
    assert "src/main/renamed.c is no unit at either revision and no unit includes it: not read" in err
    rc, out = run_main(repo, tip, "--json", capsys=capsys)
    assert json.loads(out)["unread"] == ["src/main/renamed.c"]


# --- m7-demtrip1fix review P3: a changed non-unit .c that a unit includes is read through it, never reported unread ---------------

def test_fixture_included_non_unit_c_is_read_not_unread(repo, capsys):
    (repo / "src/main/shared.c").write_text("void func_80010040(void) { }\n")
    (repo / "src/main/lonely.c").write_text("int lonely;\n")              # a .c no unit includes
    commit(repo, A_BASE + '#include "shared.c"\n', "a.c includes shared.c")
    sh(repo, "git", "branch", "-f", "master", "HEAD")
    tip = commit(repo, "INCLUDE_ASM(\"asm/us/main/nonmatchings/a\", func_80010040);\n", "shared only", path="src/main/shared.c")
    (repo / "src/main/lonely.c").write_text("int lonely = 1;\n")
    tip = commit(repo, None, "lonely too")
    assert sh(repo, "git", "diff", "--name-only", "master", tip).split() == ["src/main/lonely.c", "src/main/shared.c"]
    rc = dc.main([tip, "--against", "master", "--repo", str(repo)])
    out, err = capsys.readouterr()
    assert rc == 1 and "DEMOTED main:func_80010040 MATCHING -> ASM" in out, out     # classified through a.c
    assert "1 unit file(s) read" in out
    assert "shared.c" not in err
    assert "src/main/lonely.c is no unit at either revision and no unit includes it: not read" in err
    rc, out = run_main(repo, tip, "--json", capsys=capsys)
    assert json.loads(out)["unread"] == ["src/main/lonely.c"]


def test_fixture_bad_revision_is_exit_2(repo, capsys):
    rc, out = run_main(repo, "nosuchrev", capsys=capsys)
    assert rc == 2 and "ERROR" in out


# --- the mergetip.sh step (a fake tools/demotecheck.py: the shell wiring only) -------------------------------------------------------

FAKE_DC = """import json, os, sys
if os.environ.get("DC_TIMEOUT") and "--find-tip" in sys.argv:
    print("demotecheck: ERROR servbot tip ls --all timed out after 60 seconds")
    sys.exit(2)
if "--find-tip" in sys.argv:
    print("st05:func_80112346")
    sys.exit(0)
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
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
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
    assert json.loads(argv.read_text()) == [tip, "--against", head]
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
    assert json.loads(argv.read_text()) == [tip, "--against", sh(r, "git", "rev-parse", "HEAD^1"), "--allow", "st05:func_80112345", "--allow", "Foo"]
    assert sh(r, "git", "log", "-1", "--format=%s").startswith("Merge lane at ")


# --- compiler-config-only changes: effective flags select the affected sources -----------------------------------------------------

def flags_fixture(repo, macro="DROP_C"):
    """Two synthetic unit files controlled only by a compiler define; no header changes at the tip."""
    for name, addr in (("a", "80010000"), ("b", "80020000")):
        (repo / f"src/main/{name}.c").write_text(
            f'#include "include_asm.h"\n#ifndef {macro}\n'
            f'void func_{addr}(void) {{ }}\n#else\n'
            f'INCLUDE_ASM("synthetic/{name}", func_{addr});\n#endif\n')
    commit(repo, msg="flags fixture")
    sh(repo, "git", "branch", "-f", "master", "HEAD")
    return dc.yaml.safe_load((repo / "config/compilers.yaml").read_text())


def commit_flags(repo, config):
    tip = commit(repo, dc.yaml.safe_dump(config), "flags only", path="config/compilers.yaml")
    assert sh(repo, "git", "diff", "--name-only", "master", tip) == "config/compilers.yaml"
    return tip


@pytest.mark.parametrize("scope", ["default", "unit"])
def test_fixture_flags_only_demotion(repo, capsys, scope):
    cfg = flags_fixture(repo)
    flags = [*cfg["default"]["cpp"]["flags"], "-DDROP_C"]
    target = cfg["default"] if scope == "default" else cfg["units"]["main"]
    target["cpp"] = {"flags": flags}
    rc, out = run_main(repo, commit_flags(repo, cfg), capsys=capsys)
    assert rc == 1, out
    assert "DEMOTED main:func_80010000 MATCHING -> ASM" in out
    assert "DEMOTED main:func_80020000 MATCHING -> ASM" in out
    assert "2 unit file(s) read" in out


def test_fixture_flags_only_without_tier_change(repo, capsys):
    cfg = flags_fixture(repo)
    cfg["default"]["cpp"]["flags"].append("-DUNUSED_FLAG")
    rc, out = run_main(repo, commit_flags(repo, cfg), capsys=capsys)
    assert rc == 0 and "0 demotion(s)" in out and "2 unit file(s) read" in out


def test_fixture_file_flags_only_touches_override(repo, capsys):
    cfg = flags_fixture(repo, "MASPSX_INCLUDE_ASM_HACK")
    cfg["units"]["main"]["files"] = {"src/main/a.c": {"g": 32}}
    rc, out = run_main(repo, commit_flags(repo, cfg), capsys=capsys)
    assert rc == 1 and "DEMOTED main:func_80010000 MATCHING -> ASM" in out, out
    assert "func_80020000" not in out and "1 unit file(s) read" in out


def test_fixture_unit_g_change_respects_file_override(repo, capsys):
    cfg = flags_fixture(repo, "MASPSX_INCLUDE_ASM_HACK")
    cfg["units"]["main"].update(g=32, files={"src/main/a.c": {"g": 0}})
    rc, out = run_main(repo, commit_flags(repo, cfg), capsys=capsys)
    assert rc == 1 and "DEMOTED main:func_80020000 MATCHING -> ASM" in out, out
    assert "func_80010000" not in out and "1 unit file(s) read" in out


@pytest.mark.parametrize("override", [{"absolute_externs": ["Synthetic_global"]}, {"opt": "-O1"}, {"g": 8}])
def test_fixture_config_without_effective_cpp_change_reads_nothing(repo, capsys, override):
    cfg = flags_fixture(repo)
    cfg["units"]["main"]["g"] = 32
    commit_flags(repo, cfg)
    sh(repo, "git", "branch", "-f", "master", "HEAD")
    cfg["units"]["main"]["files"] = {"src/main/a.c": override}
    rc, out = run_main(repo, commit_flags(repo, cfg), capsys=capsys)
    assert rc == 0 and "0 demotion(s)" in out and "0 unit file(s) read" in out


@pytest.mark.parametrize("rc", [0, 1])
def test_lookup_timeout_defers_before_submission_then_checks_parent(mt_repo, rc):
    r, fake, _, argv = mt_repo
    head = sh(r, "git", "rev-parse", "HEAD")
    sh(r, "git", "checkout", "-q", "lane")
    (r / "src").mkdir()
    (r / "src/test.c").touch()
    sh(r, "git", "add", ".")
    sh(r, "git", "commit", "-qm", "exercise lookup")
    tip = sh(r, "git", "rev-parse", "HEAD")
    sh(r, "git", "checkout", "-q", "master")
    res = mergetip(r, fake, tip, argv, rc, DC_TIMEOUT="1")
    assert "timed out after 60 seconds" in (r / ".team/orch/mergetip.log").read_text()
    assert res.returncode == 4 and "brief lookup unavailable" in res.stdout
    assert not argv.exists() and sh(r, "git", "rev-parse", "HEAD") == head
    assert not list((r / ".team/orch/mjs-inputs").glob("*.json"))
    res = mergetip(r, fake, tip, argv, rc)
    assert json.loads(argv.read_text()) == [tip, "--against", head, "--allow", "st05:func_80112346"]
    assert res.returncode == rc, res
    print("lookup timeout", rc, res.stdout.strip())


@pytest.mark.parametrize("answer,code", [("missing", 2), ("other", 2), ("missing", 1)])
@pytest.mark.parametrize("keep", [0, 1])
def test_unknown_task_lookup(repo, tmp_path, monkeypatch, answer, code, keep):
    tip = commit(repo, f"#define KEEP_C {keep}\n/* changed */\n", path="include/keep_inner.h")
    client = tmp_path / "servbot"
    client.write_text(f"""#!{sys.executable}
import sys, json
if sys.argv[1:] == ["tip", "ls", "--queue", "mml", "--json"]:
    print(json.dumps([dict(id="t1", rev="{tip}", tasks=["missing"])]))
else:
    assert sys.argv[1:] == ["show", "missing", "--json"]
    print("servbot: no such task: {answer}", file=sys.stderr)
    sys.exit({code})
""")
    client.chmod(0o755)
    monkeypatch.setenv("PATH", str(tmp_path) + os.pathsep + os.environ["PATH"])
    cmd = [sys.executable, str(ROOT / "tools/demotecheck.py"), tip, "--repo", str(repo)]
    lookup = subprocess.run([*cmd, "--find-tip", "--list-named"], text=True, capture_output=True)
    if answer != "missing" or code != 2:
        assert lookup.returncode == 2 and "ERROR" in lookup.stdout
        return
    assert lookup.returncode == 0 and not lookup.stdout and "no such task: missing" in lookup.stderr, lookup
    worker = subprocess.run([*cmd, "--against", "master"], text=True, capture_output=True)
    print("unknown task, no allowances", worker.returncode, worker.stdout)
    assert worker.returncode == 1 - keep
    assert ("DEMOTED main:func_80020000 MATCHING -> ASM" in worker.stdout) == (not keep)


# --- --find-tip: the open tips first, all tips only when none matches (m7-tiplookup20a) ------------------------------------------------
# A stand-in `servbot` on PATH answers as the real one does (`tip ls` open tips, `--all` closed ones too, `show ID`), logs each call and
# can hang, fail or print something else on one of them.

STAND_IN = """#!{python}
import json, sys, time
from pathlib import Path
here = Path(__file__).parent
args = sys.argv[1:]
with open(here / "calls", "a") as f:
    f.write(" ".join(args) + "\\n")
plan = json.loads((here / "plan.json").read_text())
kind = "show" if args[0] == "show" else "all" if "--all" in args else "open"
how = plan["how"].get(kind)
if how == "hang":
    time.sleep(60)
elif how == "fail":
    print("[]")
    sys.exit("servbot: database is locked")
elif how is not None:
    print(how)
elif kind == "show":
    print(json.dumps(dict(task=dict(id=args[1], brief=str(here / (args[1] + ".md"))))))
else:
    assert args == ["tip", "ls"] + ["--all"] * (kind == "all") + ["--queue", args[-2], "--json"], args
    print(json.dumps([t for t in plan["tips"] if t["queue"] == args[-2] and (kind == "all" or t["state"] == "open")]))
"""
OPEN, ALL = "tip ls --queue mml --json", "tip ls --all --queue mml --json"


def tip_record(tid, sha, state, created):
    return dict(id=tid, queue="mml", lane="lane", rev=sha, state=state, created=created, tasks=[f"task-{tid}"], fixes=[])


def stand_in(folder, tips, **how):
    """The folder to put on PATH; each tip's one task has a brief that names the demotion `for_<tip id>`."""
    folder.mkdir(exist_ok=True)
    (folder / "servbot").write_text(STAND_IN.format(python=sys.executable))
    (folder / "servbot").chmod(0o755)
    (folder / "plan.json").write_text(json.dumps(dict(tips=tips, how=how)))
    for t in tips:
        (folder / f"task-{t['id']}.md").write_text(f"Demote: `for_{t['id']}`\n")
    return folder


def lookup(folder, sha, repo, *more):
    """As mergetip.sh calls it -> (exit, names, the tip listings asked for)."""
    env = dict(os.environ, PATH=f"{folder}:{os.environ['PATH']}")
    r = subprocess.run([sys.executable, str(ROOT / "tools/demotecheck.py"), sha, "--find-tip", "--list-named", "--repo", str(repo), *more],
                       text=True, capture_output=True, env=env, stdin=subprocess.DEVNULL)
    calls = [c for c in (folder / "calls").read_text().splitlines() if c.startswith("tip")]
    return r, calls


@pytest.mark.parametrize("states,want,calls", [
    (["open"], "t1", [OPEN]),
    (["merged"], "t1", [OPEN, ALL]),
    (["dropped", "merged", "superseded"], "t3", [OPEN, ALL]),
    (["merged", "open"], "t2", [OPEN]),
    (["open", "open"], "t2", [OPEN]),
    (["open", "dropped"], "t1", [OPEN]),               # the one answer that changed: the open tip is the one that merges
    ([], None, [OPEN, ALL]),
], ids=["open", "closed", "closed-three", "closed-then-open", "two-open", "open-then-closed", "not-found"])
def test_find_tip_asks_for_the_open_tips_first(repo, tmp_path, states, want, calls):
    sha = commit(repo, "changed\n", path="include/note.h")
    tips = [tip_record(f"t{n}", sha, s, float(n)) for n, s in enumerate(states, 1)]
    # Newer tips of other revisions, listed out of order: neither the newest tip nor the last row is the answer.
    tips = [tip_record("t8", "8" * 40, "open", 8.0), *reversed(tips), tip_record("t9", sha[:12], "merged", 9.0)]
    r, asked = lookup(stand_in(tmp_path / "bin", tips), sha, repo)
    assert r.returncode == 0 and asked == calls, r
    assert r.stdout.split() == ([f"for_{want}"] if want else [])
    assert (f"demotecheck: tip {want} (lane) tasks task-{want}" if want else "no Servbot tip has revision") in r.stderr


@pytest.mark.parametrize("queue,want", [("mml", "t1"), ("other", "t2"), ("third", None)])
def test_find_tip_looks_only_in_the_queue_it_is_given(repo, tmp_path, queue, want):
    """The same revision is an open tip of one queue and a merged one of another: only --queue differs between the cases."""
    sha = sh(repo, "git", "rev-parse", "HEAD")
    tips = [tip_record("t1", sha, "open", 1.0), dict(tip_record("t2", sha, "merged", 2.0), queue="other")]
    r, asked = lookup(stand_in(tmp_path / "bin", tips), sha, repo, "--queue", queue)
    assert r.returncode == 0 and r.stdout.split() == ([f"for_{want}"] if want else []), r
    assert asked == [c.replace("mml", queue) for c in ([OPEN] if want == "t1" else [OPEN, ALL])]


@pytest.mark.parametrize("answer", ["fail", "", "null", "{}", "[1]", '[{"id": "t1"}]'])
@pytest.mark.parametrize("call", ["open", "all"])
def test_find_tip_refuses_a_failed_or_unreadable_listing(repo, tmp_path, call, answer):
    sha = sh(repo, "git", "rev-parse", "HEAD")
    r, _ = lookup(stand_in(tmp_path / "bin", [], **{call: answer}), sha, repo)
    assert r.returncode == 2 and r.stdout.startswith("demotecheck: ERROR servbot tip ls") and "no Servbot tip" not in r.stderr, r


@pytest.mark.parametrize("call,limits", [("open", [60]), ("all", [60, 300])])
def test_find_tip_timeout_is_an_error_not_an_empty_answer(repo, tmp_path, monkeypatch, capsys, call, limits):
    """The stand-in really hangs; only the wait is shortened. The limits asked for are the ones each listing needs."""
    folder = stand_in(tmp_path / "bin", [], **{call: "hang"})
    monkeypatch.setenv("PATH", f"{folder}:{os.environ['PATH']}")
    run, asked = subprocess.run, []

    def short(cmd, **kw):
        if cmd[0] == "servbot":
            asked.append(kw["timeout"])
            kw["timeout"] = 1 if len(asked) == len(limits) else 30
        return run(cmd, **kw)
    monkeypatch.setattr(subprocess, "run", short)
    rc = dc.main(["HEAD", "--find-tip", "--list-named", "--repo", str(repo)])
    out, err = capsys.readouterr()
    assert rc == 2 and "ERROR servbot tip ls" in out and "timed out" in out and "no Servbot tip" not in err
    assert asked == limits


def test_find_tip_differs_from_the_newest_of_all_only_for_a_closed_newer_tip(monkeypatch):
    """Twin: 3,000 random queues. The answer is the newest of all tips with the revision (the rule before m7-tiplookup20a), except when
    that one is closed and an open tip has the revision too: then the newest open one."""
    rng, seen = random.Random(20), dict.fromkeys(("none", "open", "closed", "changed"), 0)
    for turn in range(3000):
        tips = [tip_record(f"t{n}", rng.choice("abc"), rng.choice(["open", "merged", "superseded", "dropped"]), float(n))
                for n in range(rng.randrange(9))]
        rng.shuffle(tips)

        def answer(*args, timeout):
            return [t for t in tips if "--all" in args or t["state"] == "open"]
        monkeypatch.setattr(dc, "servbot_json", answer)
        got, old, newest_open = dc.find_tip("a", "mml"), None, None
        for t in tips:
            if t["rev"] == "a" and (old is None or t["created"] > old["created"]):
                old = t
            if t["rev"] == "a" and t["state"] == "open" and (newest_open is None or t["created"] > newest_open["created"]):
                newest_open = t
        kind = "none" if old is None else "open" if old["state"] == "open" else "changed" if newest_open else "closed"
        seen[kind] += 1
        assert got == (newest_open if kind == "changed" else old), (turn, kind, tips)
    assert min(seen.values()) > 100, seen


@pytest.mark.parametrize("how,code", [({}, 0), ({"all": "fail"}, 0), ({"open": "fail"}, 4), ({"open": "null"}, 4)])
def test_mergetip_with_the_real_lookup(mt_repo, tmp_path, how, code):
    """mergetip.sh runs the real lookup (only the tier check is the fake): an open tip needs no `--all`; a failed lookup merges nothing
    and its reason is in the log. The lookup runs under this test's Python: the scratch repo's `.venv/bin/python` link has no packages."""
    r, fake, _, argv = mt_repo
    (r / "tools/demotecheck.py").write_text(
        f"import os, sys\nif '--find-tip' in sys.argv:\n    os.execv({sys.executable!r}, [{sys.executable!r}, {str(ROOT / 'tools/demotecheck.py')!r}, "
        "*sys.argv[1:], '--repo', os.getcwd()])\n" + FAKE_DC)
    sh(r, "git", "add", ".")
    sh(r, "git", "commit", "-qm", "real lookup")
    sh(r, "git", "checkout", "-q", "lane")
    sh(r, "git", "merge", "-q", "master")
    (r / "src").mkdir()
    (r / "src/test.c").touch()
    sh(r, "git", "add", ".")
    sh(r, "git", "commit", "-qm", "exercise lookup")
    tip = sh(r, "git", "rev-parse", "HEAD")
    sh(r, "git", "checkout", "-q", "master")
    head = sh(r, "git", "rev-parse", "HEAD")
    folder = stand_in(tmp_path / "bin", [tip_record("t1", tip, "open", 1.0)], **how)
    res = mergetip(r, f"{folder}:{fake}", tip, argv, 0)
    assert res.returncode == code, res
    if code:
        assert "demotecheck: ERROR servbot tip ls --queue mml: " in (r / ".team/orch/mergetip.log").read_text()
        assert "brief lookup unavailable" in res.stdout and not argv.exists() and sh(r, "git", "rev-parse", "HEAD") == head
    else:
        assert json.loads(argv.read_text()) == [tip, "--against", head, "--allow", "for_t1"]
        assert ALL not in (folder / "calls").read_text()
