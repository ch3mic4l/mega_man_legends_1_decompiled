"""tools/pc/functest_select.py (the quick tier of `make pc-test-quick`): which functions a change selects, which are skipped, on a scratch tree
and a scratch git repository (no build, no game data)."""
import importlib.util
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("functest_select", ROOT / "tools/pc/functest_select.py")
fs = importlib.util.module_from_spec(spec)
sys.modules["functest_select"] = fs
spec.loader.exec_module(fs)

TESTS = ["func_8001F798", "func_80031418", "st05_func_80103B10", "st00_func_80103B10", "support_func_801D81B0", "fntwins", "card_pack"]


def write(root, rel, text):
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


@pytest.fixture
def tree(tmp_path):
    for t in TESTS:
        write(tmp_path, f"src/pc/functest/{t}.c", '#include "functest.h"\nvoid functest_%s(void) {}\n' % t)
    write(tmp_path, "src/pc/functest/functest.h", "/* h */\n")
    write(tmp_path, "src/pc/functest/chain.h", '#include "functest.h"\n')
    write(tmp_path, "src/pc/functest/fullmem.h", '#include "chain.h"\n')
    write(tmp_path, "src/pc/functest/func_8001F798.c", '#include "fullmem.h"\nvoid functest_func_8001F798(void) {}\n')
    write(tmp_path, "src/pc/functest/fntwins.c", '#include "chain.h"\nvoid functest_fntwins(void) {}\n')
    write(tmp_path, "src/main/game_8001F000.c", "int x;\nvoid func_8001F798(int a) {\n}\n")
    write(tmp_path, "src/main/game_80031000.c", "static int func_80031418_helper(void) { return 0; }\nint x = func_80031418(1);\n")
    write(tmp_path, "src/ovl/st05/text_80103B10.c", "s32 func_80103B10(void) {\n}\n")
    write(tmp_path, "src/ovl/st00/text_80103B10.c", "s32 func_80103B10(void) {\n}\n")
    write(tmp_path, "src/ovl/support/text.c", "void func_801D81B0(void) {\n}\n")
    return tmp_path


def test_a_changed_test_selects_itself(tree):
    got, unmapped = fs.changed_tests(tree, TESTS, ["src/pc/functest/card_pack.c"])
    assert got == {"card_pack"} and unmapped == []


def test_a_changed_header_selects_every_includer_through_other_headers(tree):
    got, _ = fs.changed_tests(tree, TESTS, ["src/pc/functest/fullmem.h"])
    assert got == {"func_8001F798"}
    got, _ = fs.changed_tests(tree, TESTS, ["src/pc/functest/chain.h"])      # fntwins directly, func_8001F798 through fullmem.h
    assert got == {"fntwins", "func_8001F798"}
    got, _ = fs.changed_tests(tree, TESTS, ["src/pc/functest/functest.h"])   # every test reaches functest.h
    assert got == set(TESTS)


def test_a_changed_production_file_selects_the_tests_named_for_what_it_defines(tree):
    assert fs.changed_tests(tree, TESTS, ["src/main/game_8001F000.c"])[0] == {"func_8001F798"}
    assert fs.changed_tests(tree, TESTS, ["src/ovl/st05/text_80103B10.c"])[0] == {"st05_func_80103B10"}      # not st00's, the same address
    assert fs.changed_tests(tree, TESTS, ["src/ovl/st00/text_80103B10.c"])[0] == {"st00_func_80103B10"}
    assert fs.changed_tests(tree, TESTS, ["src/ovl/support/text.c"])[0] == {"support_func_801D81B0"}


def test_a_call_or_a_helper_of_a_similar_name_is_not_a_definition(tree):
    got, unmapped = fs.changed_tests(tree, TESTS, ["src/main/game_80031000.c"])
    assert got == set() and unmapped == ["src/main/game_80031000.c"]


def test_unmapped_files_are_reported_but_notes_and_main_c_are_not(tree):
    changed = ["include/gamehelpers.h", "src/pc/runtime/x.c", "docs/commands.md", "tests/test_x.py", "src/pc/functest/main.c", "config/a.yaml"]
    got, unmapped = fs.changed_tests(tree, TESTS, changed)
    assert got == set() and unmapped == ["include/gamehelpers.h", "src/pc/runtime/x.c"]


def test_a_deleted_file_selects_nothing_and_does_not_crash(tree):
    got, _ = fs.changed_tests(tree, TESTS, ["src/main/gone.c", "src/pc/functest/gone.h"])
    assert got == set()


def test_select_runs_changed_fast_and_unrecorded_and_skips_slow_unchanged():
    names = ["fast", "slow", "slow_changed", "new", "edge"]
    times = {"fast": 0.4, "slow": 90.0, "slow_changed": 300.0, "edge": 20.0}
    run, skipped = fs.select(names, times, {"slow_changed"}, 20.0)
    assert run == ["fast", "slow_changed", "new", "edge"] and skipped == [("slow", 90.0)]


def test_select_with_no_times_skips_nothing():
    run, skipped = fs.select(["a", "b"], {}, set(), 20.0)
    assert run == ["a", "b"] and skipped == []


def git(repo, *args):
    subprocess.run(["git", "-C", str(repo), "-c", "user.name=t", "-c", "user.email=t@t", *args], check=True, capture_output=True)


def test_changed_files_are_committed_since_the_ref_staged_unstaged_and_untracked(tmp_path):
    git(tmp_path, "init", "-q", "-b", "master")
    for n in "abc":
        write(tmp_path, n + ".c", "1\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-q", "-m", "base")
    git(tmp_path, "checkout", "-q", "-b", "work")
    write(tmp_path, "a.c", "2\n")
    git(tmp_path, "commit", "-q", "-am", "a")
    master = subprocess.run(["git", "-C", str(tmp_path), "rev-parse", "master"], capture_output=True, text=True).stdout.strip()
    assert fs.default_base(tmp_path) == master
    write(tmp_path, "b.c", "2\n")
    git(tmp_path, "add", "b.c")
    write(tmp_path, "c.c", "2\n")
    write(tmp_path, "d.c", "new\n")
    assert fs.changed_files(tmp_path, master) == ["a.c", "b.c", "c.c", "d.c"]
    assert fs.changed_files(tmp_path, "HEAD") == ["b.c", "c.c", "d.c"]


def test_default_base_without_master_is_head(tmp_path):
    git(tmp_path, "init", "-q", "-b", "other")
    write(tmp_path, "a.c", "1\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-q", "-m", "base")
    assert fs.default_base(tmp_path) == "HEAD"


def test_a_bad_ref_raises(tmp_path):
    git(tmp_path, "init", "-q", "-b", "master")
    with pytest.raises(RuntimeError):
        fs.changed_files(tmp_path, "nosuchref")
