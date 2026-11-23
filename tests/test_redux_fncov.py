"""tools/pc/redux_fncov.py and redux/fncov_probe.lua without Redux: the probe's log format and its parser, the pass plan, the
HLE rule, the analysis on a synthetic universe, the runner with Redux mocked (smoke.run_group), the rule that outputs stay
under build/, and static checks of the Lua file and of the dwell hook in redux/boot_smoke.lua."""
import json
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_fncov as rf  # noqa: E402
import smoke  # noqa: E402

Fn = rf.Fn
SUPPORT = 0x801D8000

LOG = """\
fncov 1
list 4
breakpoints 4
hit LIVE gs=1 win=0x00000013 0x80100010 7
hit LOGO gs=0 win=0x00000000 0x80011c90 3
hit LOGO gs=-1 win=0x00000000 0x80068000 2
hit MENU gs=1 win=0x00000014 0x80100010 5
end errors=0 hits=17 vsyncs=1500
"""
BODY = LOG.rsplit("end errors=", 1)[0]


def test_parse_log_reads_every_line_kind():
    log = rf.parse_log(LOG)
    assert log["version"] == 1 and log["list"] == 4 and log["breakpoints"] == 4
    assert log["hits"][("LIVE", 1, 0x13, 0x80100010)] == 7 and log["hits"][("LOGO", -1, 0, 0x80068000)] == 2
    assert log["end"] == {"errors": 0, "hits": 17, "vsyncs": 1500} and log["errors"] == [] and not log["after_end"]
    log = rf.parse_log(BODY + "error 1 handler error: x.lua:1: oops\nend errors=1 hits=17 vsyncs=1\nhit LOGO gs=0 win=0x00000000 0x80011c94 1\n")
    assert log["errors"] == ["handler error: x.lua:1: oops"] and log["after_end"]


@pytest.mark.parametrize("text", ["", "hello\n", "list 4\n", "fncov 1\nhit LOGO gs=0 win=0x0 0x80011c90 1\n",
                                  "fncov 1\nhit LOGO gs=0 win=0x00000000 0x80011c90 1\nhit LOGO gs=0 win=0x00000000 0x80011c90 2\n"])
def test_parse_log_refuses_what_it_does_not_know(text):
    with pytest.raises(ValueError):
        rf.parse_log(text)


def test_validate_log_accepts_a_finished_clean_log():
    assert rf.validate_log(rf.parse_log(LOG), 4) == []


@pytest.mark.parametrize("text, listed, what", [
    (BODY, 4, "no `end` line"),
    (LOG + "hit LOGO gs=0 win=0x00000000 0x80011c94 1\n", 4, "after the `end` line"),
    (BODY + "error 1 boom\nend errors=1 hits=17 vsyncs=1\n", 4, "recorded 1 error"),
    (BODY + "end errors=2 hits=17 vsyncs=1\n", 4, "recorded 2 error"),
    (LOG, 5, "this pass lists 5"),
    (LOG.replace("breakpoints 4", "breakpoints 3"), 4, "3 breakpoint(s) set for 4"),
    (LOG.replace("hits=17", "hits=16"), 4, "the hit lines add up to 17"),
])
def test_validate_log_names_every_reason_a_log_is_not_a_measurement(text, listed, what):
    problems = rf.validate_log(rf.parse_log(text), listed)
    assert any(what in p for p in problems), problems


def test_validate_log_accepts_a_clean_pass_without_any_entry():
    text = "fncov 1\nlist 1\nbreakpoints 1\nend errors=0 hits=0 vsyncs=3568\n"
    assert rf.validate_log(rf.parse_log(text), 1) == []


def test_merge_hits_adds_the_passes():
    a = {"hits": {("LOGO", 0, 0, 0x80011C90): 2}}
    b = {"hits": {("LOGO", 0, 0, 0x80011C94): 3, ("LOGO", 0, 0, 0x80011C90): 1}}
    assert rf.merge_hits([a, b]) == {("LOGO", 0, 0, 0x80011C90): 3, ("LOGO", 0, 0, 0x80011C94): 3}


# --- the pass plan ----------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("n, size", [(1, 600), (600, 600), (601, 600), (1860, 600), (1855, 600), (10, 3), (7, 7), (0, 5)])
def test_plan_passes_is_balanced_covers_everything_and_respects_the_limit(n, size):
    addrs = list(range(0x80000000, 0x80000000 + 4 * n, 4))
    passes = rf.plan_passes(addrs, size)
    assert [a for p in passes for a in p] == addrs
    assert all(len(p) <= size for p in passes) and max(map(len, passes)) - min(map(len, passes)) <= 1
    assert len(passes) == max(1, -(-n // size))


def test_plan_passes_refuses_a_size_below_one():
    with pytest.raises(ValueError):
        rf.plan_passes([1, 2], 0)


# --- the HLE rule -------------------------------------------------------------------------------------------------------------

SRC = r'''
#include "x.h"
#define F(x) int hidden_##x(void) { return 0; }
/* int in_comment(void) { return 1; } */
// int in_line_comment(void) { return 1; }
static int helper(int a) { return a; }
static const char *msg = "int in_string(void) {";
int table[] = { 1, 2, 3 };
struct S { int a; } s_var = { 1 };
typedef struct { int (*cb)(void); } T;
void VSync(void)
{
    if (1) { helper(2); }
}
u32 *ClearOTag(u32 *ot, s32 n) { return ot; }
s32 VSyncCallback(s32 (*func)(void)) { return func != 0; }
#if 0
int in_ifdef(void) { return 3; }
#endif
'''


def test_defined_functions_reads_definitions_at_file_scope_only():
    names = rf.defined_functions(SRC)
    assert names == ["VSync", "ClearOTag", "VSyncCallback", "in_ifdef"]
    for bad in ("helper", "in_comment", "in_line_comment", "in_string", "hidden_x", "table", "s_var", "if"):
        assert bad not in names


def test_hle_names_come_from_src_pc_psyq():
    names = rf.hle_names()
    assert {"VSync", "DrawOTag", "CdControl", "InitPAD", "ChangeTh", "SsInit"} <= names   # ChangeTh: the kernel HLE (M7 task 4); SsInit: a libsnd stub counts (the rule is "defined in src/pc/psyq")
    assert "wait_vblanks" not in names                 # static
    assert "DecDCTin" not in names                     # a library function with no HLE (D9; libpress, no stub)


# --- objdump parsing and the universe -----------------------------------------------------------------------------------------

OBJDUMP = """\
80011c90 <Game_run_frame_loop>:
80011c90:\taddiu\tsp,sp,-24
80011c94:\tjal\t80068000 <VSync>
80011c98:\tnop
80011c9c:\tj\t80011ca4 <Game_run_frame_loop+0x14>
80011ca0:\tjalr\tv0
"""


def test_parse_calls_keeps_direct_jumps_with_their_own_address():
    assert rf.parse_calls(OBJDUMP) == [(0x80011C94, 0x80068000), (0x80011C9C, 0x80011CA4)]


def test_container_finds_the_function_holding_an_address():
    f = {0x80011C90: Fn("main", "a", 0x80011C90, 0x20, "asm"), 0x80011CB0: Fn("main", "b", 0x80011CB0, 0x10, "matching")}
    find = rf.container(f)
    assert find(0x80011C94).name == "a" and find(0x80011CB0).name == "b" and find(0x80011CC0) is None and find(0x80011000) is None


def universe():
    main = {a: f for a, f in [(0x80011C90, Fn("main", "m_asm_small", 0x80011C90, 40, "asm")),
                              (0x80011D00, Fn("main", "m_c", 0x80011D00, 20, "matching")),
                              (0x80011E00, Fn("main", "m_asm_big", 0x80011E00, 1500, "asm")),
                              (0x80011F00, Fn("main", "m_fun", 0x80011F00, 100, "functional")),
                              (0x80012000, Fn("main", "m_asm_mid", 0x80012000, 300, "asm"))]}
    lib = {a: f for a, f in [(0x80068000, Fn("main", "VSync", 0x80068000, 64, "library")),
                             (0x80068100, Fn("main", "ChangeTh", 0x80068100, 0, "library"))]}
    ovl = {"st01": {0x80100010: Fn("st01", "t_asm", 0x80100010, 70, "asm")},
           "st00": {0x80100010: Fn("st00", "s_asm", 0x80100010, 700, "asm"), 0x80100200: Fn("st00", "s_c", 0x80100200, 8, "matching")},
           "support": {SUPPORT: Fn("support", "p_asm", SUPPORT, 200, "asm")}}
    return {"main": main, "library": lib, "ovl": ovl, "called": {"VSync": 3, "ChangeTh": 1}, "support_vram": SUPPORT,
            "breakpoints": sorted({*main, *lib, *(a for o in ovl.values() for a in o)})}


def test_attribute_picks_the_overlay_by_the_window_word_and_support_by_address():
    u = universe()
    assert rf.attribute(u, 0, 0x80011C90).name == "m_asm_small" and rf.attribute(u, 0, 0x80068000).name == "VSync"
    assert rf.attribute(u, 0x14, 0x80100010).name == "t_asm" and rf.attribute(u, 0x13, 0x80100010).name == "s_asm"
    assert rf.attribute(u, 0x15, 0x80100010) is None and rf.attribute(u, 0x14, 0x80100200) is None
    assert rf.attribute(u, 0x13, SUPPORT).name == "p_asm" and rf.attribute(u, 0x13, 0x80011C94) is None


HITS = {
    ("LOGO", 0, 0, 0x80011C90): 5, ("LOGO", 0, 0, 0x80011D00): 2, ("LOGO", 0, 0, 0x80068000): 9, ("LOGO", 0, 0, 0x80011E00): 1,
    ("TITLE", 1, 0x14, 0x80100010): 4, ("TITLE", 1, 0x14, 0x80068100): 6,
    ("MENU", 1, 0x14, 0x80011F00): 3,                      # the wait for START: the title rung
    ("MENU", 0, 0x14, 0x80012000): 1,                      # the menu flag frame
    ("DWELL", 0, 0x14, 0x80012000): 150,
    ("STAGE", 0, 0x14, 0x80100200): 2,                     # window word still the title's: no such function in st01
    ("STAGE", 0, 0x13, 0x80100010): 3,
    ("LIVE", 1, 0x13, 0x80100200): 9, ("LIVE", 1, 0x13, SUPPORT): 4,
}
HLE = {"VSync"}


def rung(res, name):
    return next(r for r in res["rungs"] if r["name"] == name)


def test_analyse_builds_cumulative_rungs_split_asm_c_and_by_size():
    res = rf.analyse(universe(), HITS, HLE)
    boot, title, menu, load, stage = (rung(res, n) for n in ("boot", "title", "menu", "stage-load", "stage"))
    assert (boot["game"], boot["asm"], boot["c"], boot["asm_bytes"]) == (3, 2, 1, 1540)
    assert boot["buckets"] == {"<=64": 1, "65-200": 0, "201-400": 0, "401-1000": 0, ">1000": 1}
    assert boot["largest"] == [("m_asm_big", 1500), ("m_asm_small", 40)]
    assert boot["library"] == ["VSync"] and boot["hle"] == ["VSync"] and boot["no_hle"] == []
    # title: + st01's t_asm, the functional m_fun (C, FUNCTIONAL counted), the library ChangeTh without HLE
    assert (title["game"], title["asm"], title["c"], title["functional"]) == (5, 3, 2, 1)
    assert title["library"] == ["ChangeTh", "VSync"] and title["no_hle"] == ["ChangeTh"] and title["new_game"] == 2
    assert title["by_seg"]["st01"] == {"asm": 1, "c": 0, "functional": 0}
    assert menu["asm"] == 4 and menu["new_asm"] == [("m_asm_mid", 300, "main")]
    assert load["game"] == menu["game"] + 1 and load["new_asm"] == [("s_asm", 700, "st00")]        # the st01 hit at 0x80100200 is no function
    assert stage["game"] == 9 and stage["by_seg"]["support"]["asm"] == 1 and stage["by_seg"]["st00"] == {"asm": 1, "c": 1, "functional": 0}
    assert stage["asm_bytes"] == 40 + 1500 + 300 + 70 + 700 + 200
    assert res["unattributed"] == {"STAGE/win=0x00000014": 2}


def test_analyse_phases_count_new_functions_once():
    res = rf.analyse(universe(), HITS, HLE)
    ph = {(p["state"], p["gs"]): p for p in res["phases"] if p["state"] != "STAGE"}
    assert [(p["state"], p["gs"], p["win"]) for p in res["phases"]] == [
        ("LOGO", 0, 0), ("TITLE", 1, 0x14), ("MENU", 1, 0x14), ("MENU", 0, 0x14), ("DWELL", 0, 0x14), ("STAGE", 0, 0x14),
        ("STAGE", 0, 0x13), ("LIVE", 1, 0x13)]
    assert ph[("DWELL", 0)]["entered"] == 1 and ph[("DWELL", 0)]["new"] == 0 and ph[("DWELL", 0)]["hits"] == 150
    assert ph[("TITLE", 1)]["library"] == 1 and ph[("LOGO", 0)]["entered"] == 3 and ph[("LOGO", 0)]["new"] == 3


def test_phase_new_counts_follow_the_smoke_order_not_the_numeric_one():
    """A function first entered in the wait for START (MENU, Game_stage 1) and again in the menu frame (Game_stage 0) is new in
    the wait, however the keys sort; within a state the window word orders: leftover word, title overlay's, stage overlay's."""
    f = rf.Fn("main", "m_both", 0x80011000, 100, "matching")
    g = rf.Fn("main", "m_later", 0x80011100, 100, "matching")
    u = {"main": {f.addr: f, g.addr: g}, "library": {}, "ovl": {"st01": {}, "st00": {}, "support": {}}, "support_vram": 0x801D8000,
         "called": {}, "breakpoints": []}
    hits = {("MENU", 1, 0x14, f.addr): 5, ("MENU", 0, 0x14, f.addr): 1, ("MENU", 0, 0x14, g.addr): 1}
    res = rf.analyse(u, hits, set())
    assert [(p["state"], p["gs"], p["new"]) for p in res["phases"]] == [("MENU", 1, 1), ("MENU", 0, 1)]
    hits = {("STAGE", 0, 0x13, f.addr): 1, ("STAGE", 0, 0x14, f.addr): 1, ("STAGE", 0, 0x13, g.addr): 1}
    res = rf.analyse(u, hits, set())
    assert [(p["win"], p["new"]) for p in res["phases"]] == [(0x14, 1), (0x13, 1)]


def test_describe_prints_facts_for_every_rung():
    text = rf.describe(rf.analyse(universe(), HITS, HLE), "plan line")
    assert text.startswith("plan line\n")
    for name in ("boot", "title", "menu", "stage-load", "stage"):
        assert f"rung {name}:" in text
    assert "asm 2 / C 1" in text and "1,540" in text and "ChangeTh" in text and "largest asm: m_asm_big 1500" in text
    assert "(of them FUNCTIONAL 1)" in text and "STAGE/win=0x00000014 2" in text


def test_describe_plan_counts_the_universe():
    text = rf.describe_plan(universe(), rf.plan_passes(universe()["breakpoints"], 4))
    assert "main 5 (asm 3)" in text and "st00 2 (asm 1)" in text and "library functions in main 2, 2 of them called" in text
    assert "breakpoints: 10 in 3 pass(es) of 4/3/3" in text


# --- the runner and the CLI, with Redux mocked ------------------------------------------------------------------------------

def log_for(addrs, state="LIVE", hits=None):
    """The probe's log for a pass over `addrs`, hitting each once in `state` (or `hits`)."""
    if hits is None:
        hits = {("LIVE", 1, 0x13, a): 1 for a in addrs}
    lines = ["fncov 1", f"list {len(addrs)}", f"breakpoints {len(addrs)}"]
    lines += [f"hit {s} gs={g} win=0x{w:08x} 0x{a:08x} {n}" for (s, g, w, a), n in sorted(hits.items())]
    lines.append(f"end errors=0 hits={sum(hits.values())} vsyncs=1500")
    return "\n".join(lines) + "\n"


class Fake:
    """smoke.run_group replaced: writes the probe's log (built from the pass's address list) and the smoke's result file."""

    def __init__(self, result="PASS title=1805 menu=2316 stage=2368 live=1200 beat_gap=14", returncode=0, timed_out=False,
                 exception=None, log=None, results=None, bios=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios = bios                            # one tuple of start-up lines for every call, or a list of them (one per call)
        self.result, self.returncode, self.timed_out, self.exception, self.log = result, returncode, timed_out, exception, log
        self.results = results                      # per call, overrides result
        self.calls = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, dict(env), timeout, Path(env["MML_FNCOV_LIST"]).read_text()))
        addrs = [int(x, 16) for x in Path(env["MML_FNCOV_LIST"]).read_text().split()]
        text = self.log(addrs) if callable(self.log) else (log_for(addrs) if self.log is None else self.log)
        if text is not None:
            Path(env["MML_FNCOV_LOG"]).write_text(text)
        result = self.results[len(self.calls) - 1] if self.results else self.result
        if result is not None:
            Path(env["MML_SMOKE_RESULT"]).write_text(result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        lines = self.bios[len(self.calls) - 1] if self.bios and isinstance(self.bios[0], (tuple, list)) else self.bios
        run.bios_lines.extend(lines)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("MML.cue", "main.elf"):
        (build / "us" / name).write_bytes(b"x")
    monkeypatch.setattr(rf, "BUILD", build)
    monkeypatch.setattr(rf, "DEFAULT_OUT", build / "pc" / "fncov")
    monkeypatch.setattr(rf, "SCRATCH_PARENT", build / "pc" / "fncov-work")
    names = {"Game_stage", "_gp", *smoke.SMOKE_SYMBOLS, *smoke.SMOKE_RANGES.values()}
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 0x40 * i, 0x20, "func") for i, n in enumerate(sorted(names))])
    monkeypatch.setattr(rf, "read_universe", lambda elf, ovl_dir, project=None: universe())
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux, args=["--redux", str(redux), "--cue", str(build / "us" / "MML.cue"),
                                                 "--elf", str(build / "us" / "main.elf"), "--pass-size", "4"])


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        rc = rf.main([*world["args"], *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def lived_hits(addrs):
    """A log in which every address of the pass is entered in a phase that fits it (main in LOGO, overlays in LIVE)."""
    u = universe()
    out = {}
    for a in addrs:
        if a < 0x80100000:
            out[("LOGO", 0, 0, a)] = 1
        elif a >= SUPPORT:
            out[("LIVE", 1, 0x13, a)] = 1
        else:
            out[("LIVE", 1, 0x13, a)] = 1
    return log_for(addrs, hits=out)


def test_a_clean_run_splits_into_passes_prints_the_rungs_and_keeps_the_logs(world, capsys):
    fake = Fake(log=lived_hits)
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and err == ""
    assert len(fake.calls) == 3 and "== fncov pass 3/3 (3 breakpoints): smoke PASS" in out
    lists = [c[3].split() for c in fake.calls]
    assert [len(x) for x in lists] == [4, 3, 3] and sorted(a for x in lists for a in x) == sorted(f"{a:08x}" for a in universe()["breakpoints"])
    cmd, env, timeout, _ = fake.calls[0]
    assert "nice" in cmd and "-no-ui" in cmd and "-interpreter" in cmd and timeout == 600.0
    assert env["MML_SMOKE_PROBE"] == str(rf.PROBE) and env["MML_SMOKE_LIVE_FRAMES"] == "1200" and "MML_SMOKE_MENU_DWELL" not in env
    for i in range(3):
        assert (world["build"] / "pc" / "fncov" / f"pass{i}.log").read_text().startswith("fncov 1\n")
    for name in ("boot", "title", "menu", "stage-load", "stage"):
        assert f"rung {name}:" in out
    assert "smoke state changes (frame) per pass: title @f1805 menu @f2316 stage @f2368; title" in out and "note:" not in out
    assert list((world["build"] / "pc" / "fncov-work").glob("mml-fncov-*")) == []          # scratch removed


def test_the_probe_symbols_and_the_pass_files_handed_to_lua(world, capsys):
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        if not seen:
            seen["syms"] = Path(env["MML_FNCOV_SYMS"]).read_text()
            seen["smoke"] = Path(env["MML_SMOKE_SYMS"]).read_text()
        return Fake(log=lived_hits)(cmd, cwd, env, timeout, log=log)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0
    for name in ("Game_stage", "Main_gp"):
        assert re.search(rf"^\s*{name} = 0x[0-9A-F]{{8}},$", seen["syms"], re.M)
    assert "Main_loop_lo" in seen["smoke"]


def test_menu_dwell_is_passed_on_and_an_ambient_value_is_not(world, capsys, monkeypatch):
    monkeypatch.setenv("MML_SMOKE_MENU_DWELL", "77")
    monkeypatch.setenv("MML_SMOKE_NO_INPUT", "1")
    fake = Fake(log=lived_hits)
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and all("MML_SMOKE_MENU_DWELL" not in c[1] and "MML_SMOKE_NO_INPUT" not in c[1] for c in fake.calls)
    fake = Fake(log=lived_hits)
    rc, out, err = run_main(world, capsys, fake, "--menu-dwell", "300")
    assert rc == 0 and all(c[1]["MML_SMOKE_MENU_DWELL"] == "300" for c in fake.calls) and "menu dwell: 300 vsyncs" in out


def test_passes_that_disagree_on_a_state_change_are_noted(world, capsys):
    fake = Fake(log=lived_hits, results=["PASS title=1805 menu=2316 stage=2368 live=1200 beat_gap=14",
                                         "PASS title=1805 menu=2316 stage=2369 live=1200 beat_gap=14",
                                         "PASS title=1805 menu=2316 stage=2368 live=1200 beat_gap=14"])
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and "note: the passes disagree" in out


def test_json_is_written_under_build(world, capsys):
    path = world["build"] / "pc" / "fncov" / "r.json"
    rc, out, err = run_main(world, capsys, Fake(log=lived_hits), "--json", str(path))
    assert rc == 0
    data = json.loads(path.read_text())
    assert data["version"] == 1 and [r["name"] for r in data["rungs"]] == ["boot", "title", "menu", "stage-load", "stage"]
    assert len(data["passes"]) == 3 and data["passes"][0]["stage"] == 2368 and "asm_names" in data["rungs"][0]


def test_the_bios_reaches_the_json_the_pass_lines_and_the_report(world, capsys):
    path = world["build"] / "pc" / "fncov" / "r.json"
    rc, out, err = run_main(world, capsys, Fake(log=lived_hits), "--json", str(path))
    assert rc == 0, err
    data = json.loads(path.read_text())
    assert data["bios"] == "SCPH-7001 (US) (502224b6)" and [p["bios"] for p in data["passes"]] == ["SCPH-7001 (US) (502224b6)"] * 3
    assert out.count("(BIOS SCPH-7001 (US) (502224b6))") == 3 and "Redux ran on: BIOS SCPH-7001 (US) (502224b6) (every pass)" in out


def test_passes_on_different_bioses_fail(world, capsys):
    other = ("Known BIOS detected: SCPH-5501 (US) (8d8cb0c8)",)
    rc, out, err = run_main(world, capsys, Fake(log=lived_hits, bios=[("Known BIOS detected: SCPH-7001 (US) (502224b6)",), other, other]))
    assert rc == 1 and "different BIOSes" in err and "SCPH-5501" in err and "SCPH-7001" in err


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    path = world["build"] / "pc" / "fncov" / "r.json"
    rc, out, err = run_main(world, capsys, Fake(log=lived_hits, bios=()), "--json", str(path))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert json.loads(path.read_text())["bios"] == "?"


def test_plan_runs_nothing(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--plan")
    assert rc == 0 and fake.calls == [] and "breakpoints: 10 in 3 pass(es) of 4/3/3" in out


def test_a_failed_smoke_is_exit_1_and_the_log_is_kept(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL stage reason=timeout", returncode=1, log=lived_hits))
    assert rc == 1 and "did not pass" in err and "pass 1" in err
    assert (world["build"] / "pc" / "fncov" / "pass0.log").is_file()


def test_a_timeout_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(timed_out=True, returncode=-9, result=None))
    assert rc == 1 and "wall-clock timeout" in err


def test_a_cpu_exception_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(exception="Exception: AdEL", result=None))
    assert rc == 1 and "CPU exception" in err


@pytest.mark.parametrize("log, what", [
    ("fncov 1\nnonsense\n", "malformed probe log"),
    (None, "malformed probe log"),
    ("fncov 1\nlist 4\nbreakpoints 4\n", "no `end` line"),
])
def test_a_malformed_or_cut_off_log_is_exit_1(world, capsys, log, what):
    rc, out, err = run_main(world, capsys, Fake(log=log if log is not None else ""))
    assert rc == 1 and what in err


def test_fewer_breakpoints_than_addresses_is_exit_1(world, capsys):
    def short(addrs):
        return log_for(addrs).replace(f"breakpoints {len(addrs)}", f"breakpoints {len(addrs) - 1}")

    rc, out, err = run_main(world, capsys, Fake(log=short))
    assert rc == 1 and "breakpoint(s) set for" in err and "callback limit" in err


def test_a_clean_pass_that_enters_none_of_its_functions_is_valid(world, capsys):
    """--pass-size 4 over 10 addresses: the middle pass (3 addresses) is entered never, which is a valid measurement."""
    def middle_silent(addrs):
        if len(addrs) == 3 and not hasattr(middle_silent, "seen"):
            middle_silent.seen = True
            return log_for(addrs, hits={})
        return lived_hits(addrs)

    rc, out, err = run_main(world, capsys, Fake(log=middle_silent))
    assert rc == 0 and err == "" and "rung stage:" in out


def test_a_run_with_no_entry_in_any_pass_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log=lambda addrs: log_for(addrs, hits={})))
    assert rc == 1 and "no function entry was seen in any pass" in err


def test_a_probe_error_is_exit_1_although_the_smoke_passed(world, capsys):
    def with_error(addrs):
        return log_for(addrs).replace("end errors=0", "error 1 handler error: x\nend errors=1")

    rc, out, err = run_main(world, capsys, Fake(log=with_error))
    assert rc == 1 and "recorded 1 error" in err


def test_an_out_outside_build_is_a_setup_error(world, capsys, tmp_path):
    rc, out, err = run_main(world, capsys, Fake(), "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and "setup error" in err and "under" in err


def test_a_json_outside_build_is_refused_before_anything_runs(world, capsys, tmp_path):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--json", str(tmp_path / "x.json"))
    assert rc == 2 and fake.calls == [] and "setup error" in err


def test_a_pass_log_that_is_a_symlink_is_refused_before_anything_runs(world, capsys, tmp_path):
    out_dir = world["build"] / "pc" / "fncov"
    out_dir.mkdir(parents=True)
    target = tmp_path / "victim"
    target.write_text("keep")
    (out_dir / "pass1.log").symlink_to(target)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and fake.calls == [] and "symbolic link" in err and target.read_text() == "keep"


def test_a_log_option_outside_build_is_refused(world, capsys, tmp_path):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(tmp_path / "redux.log"))
    assert rc == 2 and fake.calls == [] and "--log" in err


@pytest.mark.parametrize("missing", ["MML.cue", "main.elf"])
def test_a_missing_input_is_a_setup_error(world, capsys, missing):
    (world["build"] / "us" / missing).unlink()
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "no " in err


def test_a_symbol_missing_from_the_elf_is_a_setup_error(world, capsys, monkeypatch):
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [("Game_stage", 0x80090000, 1, "data")])
    rc, out, err = run_main(world, capsys, Fake(log=lived_hits))
    assert rc == 2 and "not in the ELF" in err


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    def fake(cmd, cwd, env, timeout, log=None, **kw):
        raise smoke.Terminated(15)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 128 + 15 and "stopped by signal 15" in err
    assert list((world["build"] / "pc" / "fncov-work").glob("mml-fncov-*")) == []


# --- the real universe (needs `make`; skipped otherwise) -------------------------------------------------------------------------

@pytest.mark.skipif(not (ROOT / "objdiff.json").is_file() or not (ROOT / "build/us/main.elf").is_file()
                    or not (ROOT / "build/us/ovl/st00.elf").is_file(), reason="needs `make`")
def test_the_real_universe_is_consistent():
    u = rf.read_universe(ROOT / "build/us/main.elf", ROOT / "build/us/ovl")
    assert not set(u["main"]) & set(u["library"])
    assert u["breakpoints"] == sorted(set(u["breakpoints"]))
    names = {f.name for f in u["library"].values()}
    assert {"VSync", "ChangeTh", "CdControl"} <= names and set(u["called"]) <= names
    assert {f.tier for f in u["main"].values()} <= {"asm", "functional", "matching"}
    assert {f.name for f in u["ovl"]["support"].values()} and u["support_vram"] == 0x801D8000
    for bp in u["breakpoints"]:
        assert bp in u["main"] or bp in u["library"] or any(bp in per for per in u["ovl"].values())


# --- redux/fncov_probe.lua and the dwell hook in redux/boot_smoke.lua (static: the real run needs Redux) -----------------------

LUA = (ROOT / "redux" / "fncov_probe.lua").read_text()
BOOT = (ROOT / "redux" / "boot_smoke.lua").read_text()


def lua_code(text):
    return "\n".join(re.sub(r"--.*", "", ln) for ln in text.splitlines())


def test_the_probe_records_failures_for_good_and_ends_with_a_marker():
    code = lua_code(LUA)
    assert "note_error(" in code and code.count("nerrors") >= 3 and "cannot open the log" in code and "log write failed" in code
    assert 'end errors=%d hits=%d vsyncs=%d' in code and "if final then" in code
    assert "if P.final then return end" in code and "P.final = true" in code        # no intermediate dump after the marked one
    assert re.search(r"SMOKE\.on_finish\s*=", code) and "pcall(dump, true)" in code and "dump(false)" in code


def test_the_probe_keeps_its_listener_and_breakpoints_alive_and_returns_true():
    code = lua_code(LUA)
    assert re.search(r"P\.vsync\s*=\s*PCSX\.Events\.createEventListener\(", code) and "P.handles[#P.handles + 1] = h" in code
    assert re.search(r"pcall\(PCSX\.addBreakpoint, a, \"Exec\"", code) and "return true" in code
    assert "pcall(hit, addr)" in code


def test_the_probe_counts_only_roc_neos_code_and_takes_its_addresses_from_the_runner():
    code = lua_code(LUA)
    assert "R.GPR.n.gp ~= MAIN_GP" in code and "SYMS.Game_stage" in code and "SYMS.Main_gp" in code
    literals = {int(m, 16) for m in re.findall(r"0x[0-9A-Fa-f]{5,8}", code)}
    assert literals <= {0x1FFFFF, 0x80100000}, sorted(hex(x) for x in literals)


def test_the_probe_is_passive_it_writes_no_memory_and_no_registers():
    code = lua_code(LUA)
    assert not re.search(r"\b(setMemory|writeMemory|PCSX\.pauseEmulator|\.pc\s*=|\.GPR\.[an]\.\w+\s*=)", code)
    assert "MML_FNCOV_LOG" in code and "io.open(" in code


def test_the_dwell_is_off_by_default_in_the_boot_script():
    code = lua_code(BOOT)
    assert re.search(r'local MENU_DWELL = tonumber\(os\.getenv\("MML_SMOKE_MENU_DWELL"\) or "0"\) or 0', code)
    assert 'enter(MENU_DWELL > 0 and "DWELL" or "STAGE")' in code           # MENU_DWELL 0 enters STAGE as before
    m = re.search(r"function STEP\.DWELL\(\)(.*?)\nend", code, re.S)
    assert m and 'enter("STAGE")' in m.group(1) and "MENU_DWELL" in m.group(1)
    assert re.search(r"local DEADLINE = \{ LOGO = 4000, TITLE = 2000, MENU = 1500, STAGE = 1500 \}", code)       # no deadline for DWELL


def test_the_plain_runners_drop_an_ambient_dwell():
    for path in ("tools/smoke.py", "tools/pc/redux_otmap.py"):
        assert 'env.pop("MML_SMOKE_MENU_DWELL", None)' in (ROOT / path).read_text(), path


def test_every_boot_smoke_runner_but_the_frame_one_drops_an_ambient_no_input_switch():
    for path in ("tools/smoke.py", "tools/pc/redux_otmap.py", "tools/pc/redux_libsnd.py", "tools/pc/redux_ramhash.py",
                 "tools/pc/redux_fncov.py"):
        assert 'env.pop("MML_SMOKE_NO_INPUT", None)' in (ROOT / path).read_text(), path
    assert 'MML_SMOKE_NO_INPUT="1"' in (ROOT / "tools/pc/redux_frame.py").read_text()
