"""config/compilers.yaml must agree with the gate D1 decision (docs/compiler.md) and with the
constants the M2 harness (tools/compiler_matrix.py) used to reach it. The per-file `-G` and `opt` overrides
(`files:` of a unit) are resolved by configure.unit_compiler; see the tests at the end."""
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import compiler_matrix as cm  # noqa: E402
import configure  # noqa: E402

CONFIG = yaml.safe_load((ROOT / "config" / "compilers.yaml").read_text())


def unit(name):
    """Effective settings for a unit: the default block with the unit's own keys on top."""
    return {**CONFIG["default"], **CONFIG["units"][name]}


def test_units_are_main_overlays_logo():
    assert set(CONFIG["units"]) == {"main", "overlays", "logo"}


def test_d1_table():
    for name in ("main", "overlays", "logo"):
        u = unit(name)
        assert u["cc1"]["version"] == "2.7.2-psx"
        assert u["char"] == "unsigned"
        assert u["aspsx"] == "2.56"
        assert u["opt"] == "-O2"
    assert unit("main")["g"] == 32
    assert unit("overlays")["g"] == 0
    assert unit("logo")["g"] == 0


def test_main_g_is_marked_provisional_and_only_main():
    assert CONFIG["units"]["main"]["g_provisional"] is True
    assert "g_provisional" not in CONFIG["units"]["overlays"]
    assert "g_provisional" not in CONFIG["units"]["logo"]


def test_overlay_kinds_match_the_inventory():
    inventory = yaml.safe_load((ROOT / "config" / "overlays.us.yaml").read_text())
    assert set(CONFIG["units"]["overlays"]["kinds"]) == {u["kind"] for u in inventory["units"]}


def test_cc1_path_matches_version():
    d = CONFIG["default"]["cc1"]
    assert d["path"] == f"bin/gcc-{d['version']}/cc1"


def test_agrees_with_harness_constants():
    d = CONFIG["default"]
    assert d["cc1"]["version"] in cm.CC1_VERSIONS
    assert d["aspsx"] in cm.ASPSX_VERSIONS
    assert unit("main")["g"] in cm.G_VALUES
    assert d["cc1_flags"] == cm.BASE_CC1_FLAGS
    assert d["as"]["flags"] == cm.AS_FLAGS
    assert d["maspsx"]["flags"] == ["--expand-div"]
    assert d["cpp"]["flags"] == ["-undef", "-nostdinc", "-Iinclude", "-DVERSION_US"]


def test_pipeline_docs_pass_unit_g_to_maspsx_and_keep_final_as_at_g0():
    """maspsx defaults its small-data limit to 0 and does not inherit cc1's -G, so every written
    pipeline must hand it the unit's -G explicitly; the final assembler stays at -G0."""
    for rel in ("docs/PLAN.md", "docs/compiler.md"):
        lines = (ROOT / rel).read_text().splitlines()
        maspsx = [l for l in lines if "tools/maspsx/maspsx.py" in l]
        assert len(maspsx) == 1, rel
        assert "--expand-div" in maspsx[0] and "-G<g>" in maspsx[0], rel
        cc1 = [l for l in lines if "gcc-2.7.2-psx/cc1" in l and "-O2" in l]
        assert cc1 and all("-G<g>" in l for l in cc1), rel
        assert_as = [l for l in lines if "mipsel-linux-gnu-as" in l and "-no-pad-sections" in l]
        assert assert_as and all(l.split("-O1")[1].split()[0] == "-G0" for l in assert_as), rel
    assert "-G0" in CONFIG["default"]["as"]["flags"]


# --- per-file -G and opt overrides (`files:` of a unit; D1 amendments 2026-09-30) ---------------------------------

LOADER = "src/main/game_80017618.c"
ZONE = "src/main/game_800155A4.c"          # D1 amendment 2026-10-02 (docs/compiler.md, "Current settings")
POOL = "src/main/pool_alloc.c"             # D1 amendment 2026-10-11 (the 0x80031418 block)
NEAROBJ = "src/main/nearobj_table.c"       # D1 amendment 2026-10-11, fifth (the 800341BC..8003430C block)
NEARMASK = "src/main/game_8003545C.c"      # D1 amendment 2026-10-12, sixth (the block around Nearobj_mask_clear)
STARTSCR = "src/main/game_8005ECE0.c"     # D1 amendment 2026-10-14, seventh (Start_select_main_step..Player_resume_sounds)
TIMERS = "src/main/game_8003B5B4.c"       # D1 amendment 2026-10-18, eighth (Stage_choice_setup)
QUEUE = "src/main/game_8002C794.c"        # D1 amendment 2026-10-18, ninth (Shadow_queue_actor_unclamped..Stage_reset_low_work)
DEBUGQ = "src/main/game_8002037C.c"       # D1 amendment 2026-10-19, tenth (Debug_clear_text_queue)
LOADER2 = "src/main/game_8001DDE4.c"      # D1 amendment 2026-10-21, eleventh (the loader file after the -G32 block game_8001DD88.c)
DEBUGFMT = "src/main/game_8001FE38.c"     # D1 amendment 2026-10-25, twelfth (Debug_text_append)
POOLFREE = "src/main/game_80031618.c"     # D1 amendment 2026-10-26, thirteenth (Pool_take_classE0_object_at..Pool_defer_classE0_free)
TITLEBG = "src/main/game_80013FB8.c"      # D1 amendment 2026-10-27, fourteenth (Title_draw_backdrop)
DBGMENU = "src/main/game_80063058.c"      # D1 amendment 2026-10-28, fifteenth (the four cursor-menu steps)
TWOQUAD = "src/main/game_80014394.c"      # D1 amendment 2026-10-28, sixteenth (Title_draw_lower_quads, the two-quad overlay)
TASKREC = "src/main/game.c"               # D1 amendments 2026-11-04, twenty-first (Boot_task_state absolute: Boot_run_task), and 2026-11-11, twenty-fourth (Frame_vsync_count: Frame_vsync_cb) and twenty-fifth (D_80098934: Game_run_frame_loop), BOOTG-Q1 (Title_task_rec: Boot_start_title_task)
TABLEREC = "src/main/game_80043F34.c"     # D1 amendment 2026-11-10, twenty-second (D_80098844 absolute: Stage_pickup_drop_first, Stage_pickup_drop_row)
QUEUECNT = "src/main/game_8002D004.c"     # D1 amendment 2026-11-11, twenty-third (Effect_sprite_queue_count absolute: Effect_take_sprite_primitive, Effect_take_line_primitive)
STREAM = "src/main/game_8001DD88.c"       # D1 amendment, user approval 2026-11-10 Q35 (Load_stream_cursor absolute: Load_read_stream_halfword)
TEXTDRAW = "src/main/game_800203A8.c"     # D1 amendment, user approval 2026-11-10 Q35 (debug cursor and queue end); twenty-ninth, user 2026-12-02 FP8-Q2 (b) (Map_tile_queue_count scalar, absolute: Tile_draw_by_depth)
REQREC = "src/main/game_80063BA8.c"       # D1 amendment 2026-11-19, twenty-seventh (D_800987B0 absolute: Player_post_request; user 2026-11-19)
MOJIFLASH = "src/main/game_800485E4.c"    # D1 amendment 2026-11-27, twenty-eighth (D_80098934 scalar, absolute: Moji_sub_0A_frame_flash; user 2026-11-27 mainq1 Q1)
OLDASPSX = "src/main/model_jointed_unflagged.c"   # D1 amendment 2026-12-03, thirtieth (Model_draw_jointed_pools_unflagged, Model_draw_jointed_unflagged; user TG1-Q1 (b))
SPAWNBIT = "src/main/game_8002E3D0.c"   # D1 amendment 2026-12-04, thirty-first (Pool_player_in_use scalar, absolute: Stage_spawn_entry_list and Pool_apply_flags; user OF6-Q1)
LOGOCUT = "src/logo/main_80011940.c"     # D1 amendment 2026-11-02 (logo func_80011940, its own opt)


def test_the_g0_files_are_the_only_overrides_and_only_set_g():
    """Every -G0 file is a D1 amendment the user approved (docs/compiler.md): a new one is added here with its date."""
    assert CONFIG["units"]["main"]["files"] == {LOADER: {"g": 0}, ZONE: {"g": 0}, POOL: {"g": 0}, NEAROBJ: {"g": 0},
                                                  NEARMASK: {"g": 0}, STARTSCR: {"g": 0}, TIMERS: {"g": 0}, QUEUE: {"g": 0}, DEBUGQ: {"g": 0}, LOADER2: {"g": 0},
                                                  DEBUGFMT: {"g": 0}, POOLFREE: {"g": 0}, TITLEBG: {"g": 0}, DBGMENU: {"g": 0}, TWOQUAD: {"g": 0},
                                                  TASKREC: {"absolute_externs": ["D_80098934", "Title_task_rec", "Boot_task_state", "Frame_vsync_count"]},
                                                  TABLEREC: {"absolute_externs": ["D_80098844"]},
                                                  QUEUECNT: {"absolute_externs": ["Effect_sprite_queue_count"]},
                                                  STREAM: {"absolute_externs": ["Load_stream_cursor"]},
                                                  TEXTDRAW: {"absolute_externs": ["Debug_text_page_shown", "Debug_text_queue_end", "Map_tile_queue_count"]},
                                                  REQREC: {"absolute_externs": ["D_800987B0"]},
                                                  MOJIFLASH: {"absolute_externs": ["D_80098934"]},
                                                  SPAWNBIT: {"absolute_externs": ["Pool_player_in_use"]}, OLDASPSX: {"aspsx": "2.34"}}
    assert "files" not in CONFIG["units"]["overlays"]
    assert CONFIG["units"]["logo"]["files"] == {LOGOCUT: {"opt": "-O2 -fno-expensive-optimizations"}}
    assert all((ROOT / f).is_file() for f in (LOADER, ZONE, POOL, NEAROBJ, NEARMASK, STARTSCR, TIMERS, QUEUE, DEBUGQ, LOADER2, DEBUGFMT, POOLFREE, TITLEBG, DBGMENU, TWOQUAD, TASKREC, TABLEREC, QUEUECNT, STREAM, REQREC, TEXTDRAW, MOJIFLASH, SPAWNBIT, OLDASPSX, LOGOCUT))


def test_unit_compiler_resolves_a_files_g_and_leaves_the_rest_alone():
    main = configure.unit_compiler(CONFIG, "main")
    assert main["g"] == 32 and main["g_provisional"] is True            # the unit itself: unchanged
    other = configure.unit_compiler(CONFIG, "main", "src/main/game_80014AC0.c")
    assert other == main                                                 # a file with no override: the unit's
    loader = configure.unit_compiler(CONFIG, "main", LOADER)
    assert loader["g"] == 0 and not loader.get("g_provisional")          # fixed, so not probed
    assert {k: v for k, v in loader.items() if k not in ("g", "g_provisional")} == \
        {k: v for k, v in main.items() if k not in ("g", "g_provisional")}
    assert configure.unit_compiler(CONFIG, "main", ROOT / LOADER)["g"] == 0   # an absolute path is the same file


def test_file_override_reaches_every_stage_of_the_pipeline():
    loader = configure.unit_compiler(CONFIG, "main", LOADER)
    cpp, cc1, maspsx, _ = configure.cc_stages(loader, loader["g"])
    assert "-G0" in cc1 and "-G0" in maspsx and "-G32" not in cc1 + maspsx
    assert configure.INCLUDE_ASM_HACK_DEFINE not in cpp
    other = configure.unit_compiler(CONFIG, "main", "src/main/game_80014AC0.c")
    cpp, cc1, maspsx, _ = configure.cc_stages(other, other["g"])
    assert "-G32" in cc1 and "-G32" in maspsx and configure.INCLUDE_ASM_HACK_DEFINE in cpp


def test_file_override_may_only_set_g_and_opt():
    bad = {"default": CONFIG["default"], "units": {"main": {**CONFIG["units"]["main"], "files": {LOADER: {"cc1": "x"}}}}}
    with pytest.raises(SystemExit, match=r"unsupported key\(s\) \['cc1'\] \(only \['absolute_externs', 'aspsx', 'g', 'opt'\]\)"):
        configure.unit_compiler(bad, "main", LOADER)


def with_files(files, name="main"):
    """CONFIG with unit `name`'s `files:` replaced."""
    units = {**CONFIG["units"], name: {**CONFIG["units"][name], "files": files}}
    return {"default": CONFIG["default"], "units": units}


@pytest.mark.parametrize("g", ["0", "32", False, True, None, 0.0, 1.5, -1, [0]])
def test_file_override_g_must_be_a_non_negative_int(g):
    with pytest.raises(SystemExit, match=rf"unit 'main' file '{LOADER}': g must be a non-negative integer"):
        configure.unit_compiler(with_files({LOADER: {"g": g}}), "main")


def test_file_override_with_an_invalid_g_is_rejected_for_any_lookup():
    bad = with_files({LOADER: {"g": "0"}})
    for source in (None, "src/main/game_80014AC0.c", LOADER):   # the file lookup of another file cannot bypass it either
        with pytest.raises(SystemExit, match="non-negative integer"):
            configure.unit_compiler(bad, "main", source)


@pytest.mark.parametrize("over", [None, 0, "g", [], {}])
def test_file_override_must_be_a_mapping_that_sets_g(over):
    with pytest.raises(SystemExit, match=rf"unit 'main' file '{LOADER}'"):
        configure.unit_compiler(with_files({LOADER: over}), "main")


def test_files_must_be_a_mapping():
    with pytest.raises(SystemExit, match="`files` must map"):
        configure.unit_compiler(with_files([LOADER]), "main")


def test_file_override_path_must_exist_in_the_unit():
    with pytest.raises(SystemExit, match=rf"unit 'main' file 'src/main/does_not_exist.c': not a C source this unit builds"):
        configure.unit_compiler(with_files({"src/main/does_not_exist.c": {"g": 0}}), "main", LOADER)


def test_file_override_path_of_another_unit_is_rejected():
    logo_source = next(s for s in sorted(configure.compiler_sources("logo")))
    with pytest.raises(SystemExit, match=rf"'{logo_source}': not a C source this unit builds .*'logo'"):
        configure.unit_compiler(with_files({logo_source: {"g": 0}}), "main")


@pytest.mark.parametrize("spelling", [f"./{LOADER}", f"{ROOT / LOADER}", LOADER.replace("/", "\\")])
def test_file_override_path_must_be_spelt_repo_relative(spelling):
    with pytest.raises(SystemExit, match="not a C source this unit builds"):
        configure.unit_compiler(with_files({spelling: {"g": 0}}), "main")


# --- a stale local split (m7-pcresplit1): the error names the cause and the fix command ------------------------

def stale_split(monkeypatch, by_time):
    """A checkout whose last split predates LOADER: main's linker script lacks it, its splat yaml lists it. `by_time`:
    what splat's own staleness test (input newer than the stamp) says; a raise stands for a missing input."""
    real = configure.compiler_sources
    monkeypatch.setattr(configure, "compiler_sources",
                        lambda c, v="us": real(c, v) - {LOADER} if c == "main" else real(c, v))

    def is_stale(yaml_path, force=False):
        if isinstance(by_time, BaseException):
            raise by_time
        return by_time
    monkeypatch.setattr(configure, "splat_is_stale", is_stale)


def test_splat_c_sources_reads_the_c_segments_of_a_yaml():
    main = configure.splat_c_sources("config/splat.us.main.yaml")
    assert LOADER in main and "src/main/game.c" in main
    assert all(s.startswith("src/main/") and s.endswith(".c") for s in main)


def test_stale_split_names_the_cause_and_the_configure_command(monkeypatch):
    stale_split(monkeypatch, by_time=True)
    with pytest.raises(SystemExit) as err:
        configure.unit_compiler(with_files({LOADER: {"g": 0}}), "main")
    msg = str(err.value)
    assert f"unit 'main' file '{LOADER}': not a C source this unit builds (the local split is stale" in msg
    assert "config/splat.us.main.yaml lists it, but build/us/main.ld from the last split does not" in msg
    assert "`.venv/bin/python configure.py --version us`, then run the command again (e.g. `make pc`)" in msg


@pytest.mark.parametrize("by_time", [False, SystemExit("asm/us/main/.splat-stamp is missing")])
def test_stale_split_with_current_timestamps_asks_for_force_splat(monkeypatch, by_time):
    stale_split(monkeypatch, by_time)
    with pytest.raises(SystemExit, match=r"re-split with `\.venv/bin/python configure\.py --version us --force-splat`"):
        configure.unit_compiler(with_files({LOADER: {"g": 0}}), "main")


def test_stale_split_through_the_real_config(monkeypatch):
    """The user's case (12-04): the real compilers.yaml, whose `files:` names LOADER, on a split that predates it."""
    stale_split(monkeypatch, by_time=True)
    with pytest.raises(SystemExit, match=rf"'{LOADER}': not a C source this unit builds \(the local split is stale"):
        configure.validate_file_overrides(CONFIG, "main")


def test_a_file_no_splat_yaml_lists_keeps_the_config_error(monkeypatch):
    stale_split(monkeypatch, by_time=True)
    with pytest.raises(SystemExit, match=r"\(no such C source in its link units\)$"):
        configure.unit_compiler(with_files({"src/main/does_not_exist.c": {"g": 0}}), "main")


def test_the_real_config_validates_and_its_override_is_a_c_source_of_main():
    assert LOADER in configure.compiler_sources("main")
    configure.validate_file_overrides(CONFIG, "main")
    for name in ("logo", "overlays"):
        configure.validate_file_overrides(CONFIG, name)


def test_a_tool_lookup_cannot_bypass_the_validation(monkeypatch):
    import m2ctx
    real = configure.load_yaml
    bad = with_files({LOADER: {"g": "0"}})
    monkeypatch.setattr(configure, "load_yaml", lambda p: bad if p == "config/compilers.yaml" else real(p))
    with pytest.raises(SystemExit, match="non-negative integer"):
        m2ctx.unit_compiler("main/game_80017618", source=LOADER)


# --- per-file opt (second D1 amendment 2026-09-30) ---------------------------------------------------------

NOEXP = "-O2 -fno-expensive-optimizations"


def test_unit_compiler_resolves_a_files_opt_and_keeps_g_provisional():
    config = with_files({LOADER: {"opt": NOEXP}})
    main = configure.unit_compiler(config, "main")
    assert main["opt"] == "-O2"                                          # the unit itself: unchanged
    over = configure.unit_compiler(config, "main", LOADER)
    assert over["opt"] == NOEXP
    assert over["g"] == 32 and over["g_provisional"] is True             # only `opt` set: still probed at -G64
    assert configure.unit_compiler(config, "main", "src/main/game_80014AC0.c") == main
    both = configure.unit_compiler(with_files({LOADER: {"g": 0, "opt": NOEXP}}), "main", LOADER)
    assert both["g"] == 0 and both["opt"] == NOEXP and not both.get("g_provisional")


def test_file_opt_reaches_cc1_as_separate_flags_before_g():
    over = configure.unit_compiler(with_files({LOADER: {"g": 0, "opt": NOEXP}}), "main", LOADER)
    cpp, cc1, maspsx, _ = configure.cc_stages(over, over["g"])
    assert cc1[1:4] == ["-O2", "-fno-expensive-optimizations", "-G0"]    # one argv word per flag, not one string
    assert "-fno-expensive-optimizations" not in maspsx + cpp
    other = configure.unit_compiler(with_files({LOADER: {"opt": NOEXP}}), "main", "src/main/game_80014AC0.c")
    assert configure.cc_stages(other, other["g"])[1][1:3] == ["-O2", "-G32"]


@pytest.mark.parametrize("opt", ["", "  ", "O2", "-O2 fno", 5, None, False, ["-O2"]])
def test_file_override_opt_must_be_a_string_of_flags(opt):
    with pytest.raises(SystemExit, match=rf"unit 'main' file '{LOADER}': opt must be a string of cc1 flags"):
        configure.unit_compiler(with_files({LOADER: {"opt": opt}}), "main")


def test_file_override_opt_without_g_is_a_valid_override():
    configure.validate_file_overrides(with_files({LOADER: {"opt": "-O1"}}), "main")


@pytest.mark.parametrize("syms", [[], "D_1", ["D_1", "D_1"], ["1x"], [5], None, ["D_1 D_2"]])
def test_file_override_absolute_externs_must_be_distinct_symbols(syms):
    with pytest.raises(SystemExit, match=rf"unit 'main' file '{LOADER}': absolute_externs must be a non-empty list"):
        configure.unit_compiler(with_files({LOADER: {"absolute_externs": syms}}), "main")


def test_absolute_externs_wrap_maspsx_and_change_nothing_else():
    """A file's `absolute_externs` reach only the maspsx stage (under tools/extern_absolute.py); cc1 and cpp are the
    unit's, and the file keeps the unit's provisional -G (it is still probed)."""
    task = configure.unit_compiler(CONFIG, "main", TASKREC)
    main = configure.unit_compiler(CONFIG, "main", "src/main/game_80014AC0.c")
    assert task["absolute_externs"] == ["D_80098934", "Title_task_rec", "Boot_task_state", "Frame_vsync_count"] and task["g"] == 32 and task["g_provisional"] is True
    cpp, cc1, maspsx, asm = configure.cc_stages(task, task["g"])
    pcpp, pcc1, pmaspsx, pasm = configure.cc_stages(main, main["g"])
    assert (cpp, cc1, asm) == (pcpp, pcc1, pasm)
    assert maspsx[:11] == [configure.PYTHON, configure.EXTERN_ABSOLUTE, "--symbol", "Boot_task_state", "--symbol", "D_80098934", "--symbol", "Frame_vsync_count", "--symbol", "Title_task_rec", "--"]
    assert maspsx[11:] == pmaspsx
    assert configure.cc_rule("main", configure.unit_compiler(CONFIG, "main"), TASKREC) == "cc_main_abs_boot_task_state_d_80098934_frame_vsync_count_title_task_rec"
    queue = configure.unit_compiler(CONFIG, "main", QUEUECNT)
    assert queue["absolute_externs"] == ["Effect_sprite_queue_count"] and queue["g"] == 32
    assert configure.cc_stages(queue, queue["g"])[2][:5] == [configure.PYTHON, configure.EXTERN_ABSOLUTE, "--symbol", "Effect_sprite_queue_count", "--"]
    assert configure.cc_rule("main", configure.unit_compiler(CONFIG, "main"), QUEUECNT) == "cc_main_abs_effect_sprite_queue_count"


# --- per-file aspsx (D1 amendment 2026-12-03, thirtieth) ----------------------------------------------------

@pytest.mark.parametrize("ver", [2.34, "2", "", "2.3.4", "2.34 ", None, 234, ["2.34"]])
def test_file_override_aspsx_must_be_a_quoted_version(ver):
    with pytest.raises(SystemExit, match=rf"unit 'main' file '{LOADER}': aspsx must be a quoted version"):
        configure.unit_compiler(with_files({LOADER: {"aspsx": ver}}), "main")


def test_a_files_aspsx_reaches_only_maspsx_and_keeps_g_provisional():
    config = with_files({LOADER: {"aspsx": "2.34"}})
    over = configure.unit_compiler(config, "main", LOADER)
    main = configure.unit_compiler(config, "main", "src/main/game_80014AC0.c")
    assert over["aspsx"] == "2.34" and over["g"] == 32 and over["g_provisional"] is True
    assert main["aspsx"] == "2.56"
    a, b = configure.cc_stages(over, over["g"]), configure.cc_stages(main, main["g"])
    assert (a[0], a[1], a[3]) == (b[0], b[1], b[3])
    assert [x for x in a[2] if x not in b[2]] == ["--aspsx-version=2.34"]
