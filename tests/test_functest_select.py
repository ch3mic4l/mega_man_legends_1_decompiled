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

TESTS = ["func_8001F798", "Pool_take_class20_actor", "st05_func_80103B10", "st00_func_80103B10", "support_Support_open_step", "Chase_step_toward_player_with_yaw", "fntwins"]
OBJ = "build/pc/obj/"


def write(root, rel, text):
    p = Path(root) / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


# what the scratch build compiles: source -> (headers it includes); the test units include their own header chain
UNITS = {
    "src/pc/functest/func_8001F798.c": ["include/common.h", "src/pc/functest/functest.h", "src/pc/functest/fullmem.h"],
    "src/pc/functest/Pool_take_class20_actor.c": ["include/common.h", "src/pc/functest/functest.h"],
    "src/pc/functest/st05_func_80103B10.c": ["include/common.h", "src/pc/functest/functest.h"],
    "src/pc/functest/st00_func_80103B10.c": ["include/common.h", "src/pc/functest/functest.h"],
    "src/pc/functest/support_Support_open_step.c": ["include/common.h", "src/pc/functest/functest.h"],
    "src/pc/functest/Chase_step_toward_player_with_yaw.c": ["include/common.h", "src/pc/functest/functest.h", "include/gamehelpers.h"],
    "src/pc/functest/fntwins.c": ["include/common.h", "src/pc/functest/functest.h"],
    "src/pc/functest/wraps.c": ["include/common.h", "src/pc/functest/functest.h", "include/gamehelpers.h"],           # the shared harness
    "src/pc/runtime/ram.c": ["include/common.h", "include/memmap.h"],                                                  # the runtime
    "src/main/game_8001F000.c": ["include/common.h"],                                                                  # defines func_8001F798
    "src/main/game_80031000.c": ["include/common.h"],                                                                  # defines Pool_take_class20_actor
    "src/main/game_80036000.c": ["include/common.h", "include/gamehelpers.h"],                                         # defines Chase_step_toward_player_with_yaw
    "src/main/untested.c": ["include/common.h", "include/onlyuntested.h"],                                             # defines no tested function
    "src/ovl/st05/text_80103B10.c": ["include/common.h"],
    "src/ovl/st00/text_80103B10.c": ["include/common.h"],
    "src/ovl/support/support_screen.c": ["include/common.h"],
}
SOURCES = {
    "src/main/game_8001F000.c": "int x;\nvoid func_8001F798(int a) {\n}\n",
    "src/main/game_80031000.c": "static int Pool_take_class20_actor_helper(void) { return 0; }\nint x = Pool_take_class20_actor(1);\nvoid Pool_take_class20_actor(void) {\n}\n",
    "src/main/game_80036000.c": "s32 Chase_step_toward_player_with_yaw(s32 a) {\n}\n",
    "src/main/untested.c": "void func_8009ABCD(void) {\n}\n",
    "src/ovl/st05/text_80103B10.c": "s32 func_80103B10(void) {\n}\n",
    "src/ovl/st00/text_80103B10.c": "s32 func_80103B10(void) {\n}\n",
    "src/ovl/support/support_screen.c": "void Support_open_step(void) {\n}\n",
}


def ninja_text():
    lines = ["rule cc", "  command = x", ""]
    objs = []
    for src in UNITS:
        o = OBJ + src[:-2] + ".o"
        objs.append(o)
        lines.append(f"build {o}: cc {src}")
    libs = [o for o in objs if "/functest/" not in o]
    lines.append("build build/pc/libgame.a: ar " + " $\n    ".join(libs))
    tests = [o for o in objs if "/functest/" in o]
    lines.append("build build/pc/pc_functest: linkfunctest " + " $\n    ".join(tests) + " | build/pc/libgame.a")
    # a unit of another program, not linked into pc_functest
    lines.append(f"build {OBJ}src/pc/other/o.o: cc src/pc/other/o.c")
    lines.append("build build/pc/pc_other: link " + OBJ + "src/pc/other/o.o")
    return "\n".join(lines) + "\n"


def fake_deps(root):
    d = {OBJ + src[:-2] + ".o": [src] + hdrs for src, hdrs in UNITS.items()}
    d[OBJ + "src/pc/other/o.o"] = ["src/pc/other/o.c", "include/other.h"]
    return d


@pytest.fixture
def tree(tmp_path, monkeypatch):
    write(tmp_path, "build/pc/build.ninja", ninja_text())
    for src, text in SOURCES.items():
        write(tmp_path, src, text)
    monkeypatch.setattr(fs, "_ninja_deps", fake_deps)
    return tmp_path


def sel(tree, *changed, tests=TESTS):
    return fs.changed_tests(tree, tests, list(changed))


def test_a_changed_test_selects_itself_and_only_itself(tree):
    assert sel(tree, "src/pc/functest/fntwins.c") == ({"fntwins"}, [], "")
    assert sel(tree, "src/pc/functest/Chase_step_toward_player_with_yaw.c") == ({"Chase_step_toward_player_with_yaw"}, [], "")


def test_a_header_selects_the_tests_whose_test_unit_or_production_unit_includes_it(tree):
    got, unmapped, why = sel(tree, "include/gamehelpers.h")
    assert why                                                  # wraps.c includes it too: the shared harness changed
    # without the harness including it: the test's own unit and the production unit of the function both count
    UNITS_BACKUP = dict(UNITS)
    try:
        UNITS["src/pc/functest/wraps.c"] = ["include/common.h", "src/pc/functest/functest.h"]
        got, unmapped, why = sel(tree, "include/gamehelpers.h")
        assert got == {"Chase_step_toward_player_with_yaw", "fntwins"} and why == "" and unmapped == []      # fntwins names no function: it depends on every non-test file
        UNITS["src/pc/functest/Chase_step_toward_player_with_yaw.c"] = ["include/common.h", "src/pc/functest/functest.h"]       # only the production unit includes it
        got, _, why = sel(tree, "include/gamehelpers.h")
        assert got == {"Chase_step_toward_player_with_yaw", "fntwins"} and why == ""
        got, _, why = sel(tree, "src/pc/functest/fullmem.h")      # a functest header: the one test whose unit includes it
        assert got == {"func_8001F798"} and why == ""
    finally:
        UNITS.clear()
        UNITS.update(UNITS_BACKUP)


def test_a_slow_test_is_selected_by_an_include_change_through_the_real_selection(tree):
    """The reviewer's control: an include/ change selects the slow test whose units include it, and `select` then runs it."""
    UNITS["src/pc/functest/wraps.c"] = ["include/common.h", "src/pc/functest/functest.h"]
    try:
        hit, _, why = sel(tree, "include/gamehelpers.h")
        assert why == "" and "Chase_step_toward_player_with_yaw" in hit
        run, skipped = fs.select(["Chase_step_toward_player_with_yaw", "Pool_take_class20_actor"], {"Chase_step_toward_player_with_yaw": 53.3, "Pool_take_class20_actor": 80.0}, hit, 30.0)
        assert run == ["Chase_step_toward_player_with_yaw"] and skipped == [("Pool_take_class20_actor", 80.0)]
    finally:
        UNITS["src/pc/functest/wraps.c"] = ["include/common.h", "src/pc/functest/functest.h", "include/gamehelpers.h"]


def test_a_shared_harness_or_runtime_file_runs_everything(tree):
    for f in ("src/pc/functest/wraps.c", "src/pc/functest/functest.h", "src/pc/runtime/ram.c", "include/memmap.h", "include/common.h"):
        got, _, why = sel(tree, f)
        assert why and f in why, f


def test_a_changed_production_file_selects_the_tests_named_for_what_it_defines(tree):
    assert sel(tree, "src/main/game_8001F000.c")[0] == {"func_8001F798", "fntwins"}      # fntwins names no function: it depends on every non-test file
    assert sel(tree, "src/ovl/st05/text_80103B10.c")[0] == {"st05_func_80103B10", "fntwins"}      # not st00's, the same address
    assert sel(tree, "src/ovl/st00/text_80103B10.c")[0] == {"st00_func_80103B10", "fntwins"}
    assert sel(tree, "src/ovl/support/support_screen.c")[0] == {"support_Support_open_step", "fntwins"}


def test_descriptive_and_renamed_test_names_map_to_their_c_definitions(tmp_path):
    """m7-shlname1 review: a test named for a function's descriptive C name (any identifier), in a stage directory with an underscore
    (`shl_02`), with the `_dbl` suffix, or keeping the address name of a function renamed since (through the symbol list), maps to the
    file that defines it; a name nothing defines (`st05_orb_shift`) maps to none, and a prefix never leaks into another stage."""
    srcs = {
        "src/ovl/support/support_screen.c": "void Support_open_step(StgRec *rec) {\n}\nstatic s32 Support_draw_frame(void) {\n}\n",
        "src/ovl/shl_02/aimed_shot.c": "void Shl_initialize_aimed_shot(StgRec *rec) {\n}\n",
        "src/ovl/st05/text_8010A000.c": "void St05_actor_shadow_step(StgRec *rec) {\n}\nvoid Stg_entry_setup(void) {\n}\n",
        "src/ovl/st06/area_spawns_and_city_hall_scenes.c": "void Stg_entry_setup(void) {\n}\nvoid orb_shift_helper(void) {\n}\n",
        "src/main/game_80015000.c": "s32 Camera_reset_behind_player(void) {\n}\nvoid Moji_cmd_A5_aim_camera(void) {\n}\n",
    }
    for src, text in srcs.items():
        write(tmp_path, src, text)
    write(tmp_path, "config/symbols.us.ovl.st05.txt", "// st05\nSt05_actor_shadow_step = 0x8010A9EC; // type:func\n")
    graph = type("G", (), {"tus": {s: {s} for s in srcs}})()
    tests = ["support_Support_open_step", "support_Support_draw_frame", "shl_02_Shl_initialize_aimed_shot", "st05_func_8010A9EC",
             "st05_Stg_entry_setup_dbl", "st06_Stg_entry_setup", "Camera_reset_behind_player", "main_Moji_cmd_A5_aim_camera",
             "st05_orb_shift", "fntwins", "st06_func_8010A9EC"]
    got = fs.BuildGraph.production_units(graph, tmp_path, tests)
    assert got == {
        "support_Support_open_step": {"src/ovl/support/support_screen.c"},
        "support_Support_draw_frame": {"src/ovl/support/support_screen.c"},
        "shl_02_Shl_initialize_aimed_shot": {"src/ovl/shl_02/aimed_shot.c"},
        "st05_func_8010A9EC": {"src/ovl/st05/text_8010A000.c"},          # renamed since: the st05 symbol list names it
        "st05_Stg_entry_setup_dbl": {"src/ovl/st05/text_8010A000.c"},    # not st06's copy of the same name
        "st06_Stg_entry_setup": {"src/ovl/st06/area_spawns_and_city_hall_scenes.c"},
        "Camera_reset_behind_player": {"src/main/game_80015000.c"},
        "main_Moji_cmd_A5_aim_camera": {"src/main/game_80015000.c"},
        "st05_orb_shift": set(), "fntwins": set(),
        "st06_func_8010A9EC": set(),                                     # the st05 rename does not leak into st06
    }


def test_a_prototype_in_another_linked_unit_is_not_a_definition(tmp_path):
    """m7-shlname1fix review: only a definition (a body follows the parameter list) claims a source. st05 `Stg_entry_setup` is defined in
    one unit and only declared in another linked unit; a renamed address name resolves to the defining unit only, too. A parameter list
    over several lines and a comment before the body still define."""
    srcs = {
        "src/ovl/st05/title_intro_raid_scenes.c": "void Stg_entry_setup(StgRec *rec,\n                     s32 mode) /* entry */\n{\n}\n",
        "src/ovl/st05/roamers_and_spawns.c": "void Stg_entry_setup(StgRec *rec, s32 mode);\nvoid St05_shadow_step(StgRec *rec);\n"
                                        "s32 (*hook)(void) = 0;\nvoid caller(void) {\n    Stg_entry_setup(0, 1);\n}\n",
        "src/ovl/st05/text_8010A000.c": "void St05_shadow_step(StgRec *rec)\n{\n}\n",
    }
    for src, text in srcs.items():
        write(tmp_path, src, text)
    write(tmp_path, "config/symbols.us.ovl.st05.txt", "St05_shadow_step = 0x8010A9EC; // type:func\n")
    graph = type("G", (), {"tus": {s: {s} for s in srcs}})()
    got = fs.BuildGraph.production_units(graph, tmp_path, ["st05_Stg_entry_setup", "st05_func_8010A9EC", "st05_caller", "st05_hook"])
    assert got == {
        "st05_Stg_entry_setup": {"src/ovl/st05/title_intro_raid_scenes.c"},                 # not the unit that only declares it
        "st05_func_8010A9EC": {"src/ovl/st05/text_8010A000.c"},          # the renamed target's definition, not its prototype
        "st05_caller": {"src/ovl/st05/roamers_and_spawns.c"},
        "st05_hook": set(),                                              # a function-pointer object is no definition
    }
    assert fs.defined_names("int f(void);\nint g(int (*cb)(int)) {\n}\nint h(void) // c\n{\n}\n") == {"g", "h"}


def test_the_census_uses_the_registered_names(tmp_path):
    """m7-shlname1fix review: `--unmapped` counts the registered names (`pc_functest --list`), not the test units' file stems."""
    write(tmp_path, "src/logo/logo.c", "void func_80011DA8(void) {\n}\n")
    graph = fs.BuildGraph.__new__(fs.BuildGraph)
    graph.tus = {"src/logo/logo.c": {"src/logo/logo.c"}, "src/pc/functest/func_80011DA8.c": set()}
    tests, bad = fs.unmapped_tests(tmp_path, graph, names=["logo_func_80011DA8", "fntwins", "logo_func_80011DA8"])
    assert tests == ["fntwins", "logo_func_80011DA8"] and bad == ["fntwins"]
    assert fs.unmapped_tests(tmp_path, graph) == (["func_80011DA8"], [])     # without names: the test units' stems


def test_a_call_or_a_helper_of_a_similar_name_is_not_a_definition(tree):
    got, _, why = sel(tree, "src/main/game_80031000.c")
    assert got == {"Pool_take_class20_actor", "fntwins"} and why == ""
    write(tree, "src/main/game_80031000.c", "static int Pool_take_class20_actor_helper(void) { return 0; }\nint x = Pool_take_class20_actor(1);\n")
    got, unmapped, why = sel(tree, "src/main/game_80031000.c")
    assert got == set() and unmapped == ["src/main/game_80031000.c"] and why == ""


def test_untested_production_code_and_a_file_in_no_unit_select_nothing_and_are_listed(tree):
    changed = ["src/main/untested.c", "include/onlyuntested.h", "include/other.h", "src/pc/other/o.c", "include/nothing.h"]
    got, unmapped, why = sel(tree, *changed)
    assert got == set() and why == "" and sorted(unmapped) == sorted(changed)


def test_notes_and_tools_select_nothing_and_notes_are_not_listed(tree):
    got, unmapped, why = sel(tree, "docs/commands.md", "tests/test_x.py", "config/a.yaml", "tools/pc/x.py", "Makefile")
    assert got == set() and why == "" and unmapped == ["tools/pc/x.py", "Makefile"]


def test_a_deleted_code_file_still_selects_what_depended_on_it(tree):
    assert sel(tree, "src/pc/functest/Pool_take_class20_actor.c")[0] == {"Pool_take_class20_actor"}
    got, _, why = sel(tree, "src/pc/functest/gone.h")
    assert got == set() and why == ""


def test_an_unreadable_graph_runs_everything_only_when_code_changed(tree):
    (tree / "build/pc/build.ninja").unlink()
    got, unmapped, why = sel(tree, "src/main/game_8001F000.c")
    assert got == set() and "unavailable" in why and "build.ninja" in why
    assert sel(tree, "docs/x.md")[2] == ""


def test_missing_recorded_dependencies_run_everything(tree, monkeypatch):
    monkeypatch.setattr(fs, "_ninja_deps", lambda root: {})
    assert "make pc" in sel(tree, "include/gamehelpers.h")[2]


def test_ninja_deps_output_is_parsed(monkeypatch):
    out = "build/pc/obj/a.o: #deps 2, deps mtime 1 (VALID)\n    src/a.c\n    include/x.h\n\nbuild/pc/obj/b.o: #deps 1, deps mtime 1 (STALE)\n    src/b.c\n\n"
    monkeypatch.setattr(fs.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, out, ""))
    assert fs._ninja_deps(".") == {"build/pc/obj/a.o": ["src/a.c", "include/x.h"], "build/pc/obj/b.o": ["src/b.c"]}
    monkeypatch.setattr(fs.subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 1, "", "no"))
    with pytest.raises(fs.GraphUnavailable):
        fs._ninja_deps(".")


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


def test_function_returning_function_pointer_is_a_definition():
    text = """void (*pc_ps1_fn_as(unsigned addr, unsigned kind))(void) { return 0; }
void (*prototype(unsigned addr))(void);
void (*object)(void) = 0;
int (*factory(int (*callback)(int))) /* result */ (int) // body
{ return 0; }
void (*incomplete(int x))(void)
"""
    assert fs.defined_names(text) == {"pc_ps1_fn_as", "factory"}
