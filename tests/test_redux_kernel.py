"""tools/pc/redux_kernel.py and redux/kernel_probe.lua without Redux: the log format and its parser, its validation, the analysis (the
thread calls per state against the study's numbers, the InitGeom comparison, `__main`), the detection of the BIOS call wrappers from
objdump text, the symbol hand-over to the Lua side, the rule that outputs stay under build/, the runner with Redux mocked
(smoke.run_group), and static checks of the Lua file."""
import json
import os
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import redux_kernel as rk  # noqa: E402
import smoke  # noqa: E402

LOGO = "LOGO/win=0x80010160/gs=0"
MENU = "MENU/win=0x14/gs=1"
LIVE = "LIVE/win=0x13/gs=0"
CTRL = {i: 0 for i in range(32)}


def call(seq, phase, fn, a=(0, 0, 0, 0), ra=0x80015000, side="game", th=0, watch=1):
    return (f"call {seq} {phase} th={th} {fn} a0=0x{a[0]:08x} a1=0x{a[1]:08x} a2=0x{a[2]:08x} a3=0x{a[3]:08x} ra=0x{ra:08x} "
            f"from={side} watch={watch}\n")


def ret(seq, v0, th=0):
    return f"ret {seq} th={th} v0=0x{v0 & 0xFFFFFFFF:08x}\n"


def cp2c(label, seq, regs, sr=0x40020401):
    d = {**CTRL, **regs}
    return f"cp2c {label} seq={seq} sr=0x{sr:08x} " + " ".join(f"r{i}=0x{d[i]:08x}" for i in range(32)) + "\n"


BEFORE = {24: 0x01400000, 25: 0x00F00000, 26: 0x400, 27: 0xFFFFF9E9, 28: 0x01400000, 29: 0x155, 30: 0x100}
AFTER = {24: 0, 25: 0, 26: 0x3E8, 27: 0xFFFFEF9E, 28: 0x01400000, 29: 0x155, 30: 0x100}

# main: __main, InitGeom, one scheduler round trip (th 0 -> task 1 -> th 0, the task yields), a restart that leaves a ChangeTh behind
# (the thread is closed and its slot taken again by an OpenTh), an overlay call (no return expected), an exception return
LOG = (
    "kernel 1 poison=0\n"
    + cp2c("main", 0, BEFORE)
    + "main entry ra=0x80011ca8\n"
    + "main ret instr=2 stores=0 pcs=2\n"
    + "main pages differ=0\n"
    + "main pc 0x80067ff8 n=1\n"
    + "main pc 0x80067ffc n=1\n"
    + "main control stores=3 pages=1\n"
    + call(1, LOGO, "InitHeap", (0x800c568c, 0x132978, 0, 0x86a0), side="lib", ra=0x80068094) + ret(1, 0x200000)
    + call(2, LOGO, "InitGeom", ra=0x80011d08) + cp2c("geom-before", 2, BEFORE) + ret(2, 0) + cp2c("geom-after", 2, AFTER)
    + call(3, LOGO, "OpenTh", (0x800131fc, 0x801fec00, 0x80097864, 0), ra=0x80012e68) + ret(3, 0xFF000001) + "clear 3 th=1 n=0\n"
    + call(4, LOGO, "ChangeTh", (0xFF000001, 0, 0, 0), ra=0x80012d54, th=0)
    + call(5, LOGO, "ChangeTh", (0xFF000000, 0, 0, 0), ra=0x80012ec4, th=1) + ret(4, 1, th=0)
    + call(6, LOGO, "ChangeTh", (0xFF000001, 0, 0, 0), ra=0x80012d54, th=0) + ret(5, 1, th=1)
    + call(7, LOGO, "ChangeTh", (0xFF000000, 0, 0, 0), ra=0x80012f9c, th=1)                     # a restart: never returns
    + ret(6, 1, th=0)
    + call(8, LOGO, "CloseTh", (0xFF000001, 0, 0, 0), ra=0x80012dc0, th=0) + ret(8, 1)
    + call(9, LOGO, "OpenTh", (0x80013420, 0x801fec00, 0x80097864, 0), ra=0x80012e68) + ret(9, 0xFF000001) + "clear 9 th=1 n=1\n"
    + call(10, MENU, "rand", ra=0x80120000, side="ovl", watch=0)
    + call(11, MENU, "ReturnFromException", side="lib", ra=0x800771a0, watch=0)
    + call(12, MENU, "EnterCriticalSection", ra=0x80016000) + ret(12, 1)
    + call(13, LIVE, "EnterCriticalSection", ra=0x80016000) + ret(13, 1)
    + f"phase {LOGO} frames=10\n" + f"phase {MENU} frames=5\n" + f"phase {LIVE} frames=450\n"
    + "end errors=0 calls=13 rets=10 cleared=1 pending=0 unwatched=2\n"
)
BODY = LOG.rsplit("end errors=", 1)[0]


def test_the_sample_log_parses_and_is_clean():
    log = rk.parse_log(LOG)
    assert log["version"] == 1 and not log["poison"] and len(log["calls"]) == 13
    c = log["calls"][3]
    assert (c["seq"], c["state"], c["th"], c["fn"], c["from"], c["watch"], c["v0"], c["ret_th"]) == (
        4, "LOGO", 0, "ChangeTh", "game", True, 1, 0)
    assert log["clears"] == [{"seq": 3, "th": 1, "n": 0}, {"seq": 9, "th": 1, "n": 1}]
    assert log["main"]["entry"] == {"ra": 0x80011CA8} and log["main"]["ret"] == {"instr": 2, "stores": 0, "pcs": 2}
    assert log["main"]["pages"] == {"n": 0, "list": []} and log["main"]["control"] == {"stores": 3, "pages": 1}
    assert [p["pc"] for p in log["main"]["pcs"]] == [0x80067FF8, 0x80067FFC]
    assert log["frames"][LIVE] == 450 and log["end"]["unwatched"] == 2
    assert rk.validate_log(log) == []


def test_a_restart_leaves_a_call_without_a_return_that_the_open_th_explains():
    log = rk.parse_log(LOG)
    cleared, pending = rk.split_unreturned(log)
    assert [c["seq"] for c in cleared] == [7] and pending == []


def test_a_call_left_pending_at_the_end_is_a_suspended_context_not_an_error_for_a_thread_call():
    text = LOG.replace(ret(6, 1, th=0), "").replace("rets=10 cleared=1 pending=0", "rets=9 cleared=1 pending=1")
    log = rk.parse_log(text)
    cleared, pending = rk.split_unreturned(log)
    assert [c["seq"] for c in pending] == [6]       # no OpenTh took thread 0's slot
    assert rk.validate_log(log) == []


@pytest.mark.parametrize("text, what", [
    (BODY, "no `end` line"),
    (LOG + "phase LIVE/win=0x13/gs=0 frames=1\n", "lines after the `end` line"),
    (BODY + "error 1 handler error: kernel_probe.lua:99: boom\nend errors=3 calls=13 rets=10 cleared=1 pending=0 unwatched=2\n",
     "recorded 3 error(s)"),
    (LOG.replace("calls=13 rets=10", "calls=14 rets=10"), "the `end` line counts 14 call(s)"),
    (LOG.replace("pending=0", "pending=1").replace("rets=10 cleared=1", "rets=10 cleared=1"), "a dropped call"),
    (LOG.replace(ret(12, 1), "").replace("rets=10", "rets=9").replace("pending=0", "pending=1"),
     "without a recorded return: #12 EnterCriticalSection"),
    (LOG.replace(f"phase {LIVE} frames=450\n", ""), "no LIVE frame"),
    (LOG.replace("main ret instr=2 stores=0 pcs=2\n", ""), "`__main` was not observed"),
    (LOG.replace("main control stores=3 pages=1\n", "main control stores=0 pages=1\n"), "control of the `__main` measurement"),
    (LOG.replace("main control stores=3 pages=1\n", ""), "control of the `__main` measurement"),
    (LOG.replace("pcs=2", "pcs=5"), "counts 5 distinct pc(s)"),
    (LOG.replace(cp2c("geom-after", 2, AFTER), ""), "no InitGeom call with both register snapshots"),
])
def test_validate_log_names_every_reason_a_log_is_not_a_measurement(text, what):
    problems = rk.validate_log(rk.parse_log(text))
    assert any(what in p for p in problems), problems


def test_more_pending_calls_than_contexts_is_a_problem():
    extra = "".join(call(20 + i, LIVE, "ChangeTh", (0xFF000000, 0, 0, 0), th=i % 3, ra=0x80012000 + i) for i in range(5))
    text = LOG.replace(f"phase {LOGO}", extra + f"phase {LOGO}").replace("calls=13", "calls=18").replace("pending=0", "pending=5")
    assert any("still pending at the end" in p for p in rk.validate_log(rk.parse_log(text)))


@pytest.mark.parametrize("text, what", [
    ("", "no `kernel 1` header"),
    ("kernel 2 poison=0\n", "no `kernel 1` header"),
    ("kernel 1 poison=0\nnonsense\n", "not a kernel line"),
    ("kernel 1 poison=0\n" + ret(1, 0), "which was not logged"),
    ("kernel 1 poison=0\n" + call(1, LOGO, "OpenTh") + call(1, LOGO, "OpenTh"), "logged twice"),
    ("kernel 1 poison=0\n" + call(1, LOGO, "OpenTh") + ret(1, 1) + ret(1, 1), "returned twice"),
    ("kernel 1 poison=0\nclear 4 th=1 n=0\n", "which was not logged"),
    ("kernel 1 poison=0\nmain entry\n", "not a `main entry` line"),
])
def test_parse_log_refuses_what_it_does_not_know(text, what):
    with pytest.raises(ValueError, match=re.escape(what)):
        rk.parse_log(text)


def test_the_poison_flag_is_read_from_the_header():
    assert rk.parse_log(LOG.replace("poison=0", "poison=1"))["poison"] is True


# --- the analysis ------------------------------------------------------------------------------------------------------------------

def test_counts_group_by_state_and_function_with_signed_returns_and_sides():
    c = rk.counts(rk.parse_log(LOG))
    assert c["LOGO"]["ChangeTh"]["n"] == 4 and c["LOGO"]["ChangeTh"]["rets"][1] == 3 and c["LOGO"]["ChangeTh"]["unreturned"] == 1
    assert c["MENU"]["rand"]["ovl"] == 1 and c["MENU"]["ReturnFromException"]["lib"] == 1
    assert c["LOGO"]["InitHeap"]["lib"] == 1 and c["LOGO"]["InitHeap"]["rets"][0x200000] == 1


def test_changeth_is_classified_by_the_thread_and_the_target():
    log = rk.parse_log(LOG)
    kinds = [rk.changeth_class(c) for c in log["calls"] if c["fn"] == "ChangeTh"]
    assert kinds == ["sched->task", "task->sched", "sched->task", "task->sched"]
    odd = {"th": 1, "args": [0xFF000002, 0, 0, 0]}
    assert rk.changeth_class(odd) == "other"
    assert rk.changeth_sites(log) == {0x80012D54: 2, 0x80012EC4: 1, 0x80012F9C: 1}


def test_the_rows_count_thread_calls_per_state_and_split_the_way_back_by_site():
    r = rk.rungs(rk.parse_log(LOG))
    assert list(r) == ["LOGO", "MENU", "LIVE"]
    logo = r["LOGO"]
    assert (logo["OpenTh"], logo["CloseTh"], logo["ChangeTh"], logo["sched->task"], logo["task->sched"]) == (2, 1, 4, 2, 2)
    assert logo["back_sites"] == {"0x80012ec4": 1, "0x80012f9c": 1}
    assert r["MENU"]["Enter"] == 1 and r["MENU"]["Enter game"] == 1 and r["LIVE"]["Enter"] == 1


def test_a1_is_the_studys_table_per_state_and_the_describe_text_marks_agreement_and_difference():
    assert list(rk.A1) == ["LOGO", "MENU", "STAGE", "LIVE"] and rk.A1["LOGO"] == (3, 2, 141, 141, 15)
    text = rk.describe(rk.parse_log(LOG))
    assert "LOGO: OpenTh 2 [differs, study 3]" in text and "CloseTh 1 [differs, study 2]" in text
    assert "LIVE: OpenTh 0 [differs, study 1]" in text
    assert "ChangeTh by return address" in text and "0x80012d54 x2" in text


def test_a_state_the_study_has_no_row_for_is_printed_without_marks():
    text = rk.describe(rk.parse_log(LOG.replace(MENU, "TITLE/win=0x14/gs=1")))
    assert re.search(r"^  TITLE: OpenTh 0; CloseTh 0;", text, re.M) and "TITLE: OpenTh 0 [" not in text


def test_threads_lists_the_open_th_calls_in_order():
    t = rk.threads(rk.parse_log(LOG))
    assert [(o["entry"], o["handle"]) for o in t] == [(0x800131FC, 0xFF000001), (0x80013420, 0xFF000001)]


# --- InitGeom ----------------------------------------------------------------------------------------------------------------------

HLE = {24: 0, 25: 0, 26: 0x3E8, 27: 0xFFFFEF9E, 28: 0x01400000, 29: 0x155, 30: 0x100}


def test_the_real_hle_source_is_read_for_its_seven_writes():
    hle = rk.hle_initgeom((ROOT / "src" / "pc" / "psyq" / "libgte.c").read_text())
    assert set(hle) == {24, 25, 26, 27, 28, 29, 30} and hle[26] == 0x3E8 and hle[27] == 0xFFFFEF9E and hle[28] == 0x01400000


def test_hle_initgeom_refuses_a_statement_it_cannot_read_and_a_missing_function():
    enum = "enum {\n CREG_OFX = 24,\n CREG_H = 26 };\n/* data register numbers */\n"
    ok = enum + "void InitGeom(void) {\n gte_ctc2(CREG_OFX, 0u);\n gte_ctc2(CREG_H, 0x3E8u);\n}\n"
    assert rk.hle_initgeom(ok) == {24: 0, 26: 1000}
    with pytest.raises(rk.SetupError, match="cannot read"):
        rk.hle_initgeom(enum + "void InitGeom(void) {\n SetGeomOffset(0, 0);\n}\n")
    with pytest.raises(rk.SetupError, match="cannot read"):
        rk.hle_initgeom(enum + "void InitGeom(void) {\n gte_ctc2(CREG_NOPE, 1u);\n}\n")
    with pytest.raises(rk.SetupError, match="no InitGeom"):
        rk.hle_initgeom(enum)


def test_initgeom_matches_when_the_hle_writes_what_the_original_left():
    t = rk.initgeom_table(rk.parse_log(LOG), HLE)
    assert t["verdict"] == "MATCH" and t["differences"] == [] and not t["poisoned"]
    rows = {r["name"]: r for r in t["rows"]}
    assert rows["OFX"]["verdict"] == "ok" and rows["DQB"]["verdict"] == "same-value" and rows["R11R12"]["verdict"] == "-"
    assert [c["seq"] for c in t["calls"]] == [2] and sorted(t["calls"][0]["changed"]) == [24, 25, 26, 27]


def test_initgeom_differs_for_a_wrong_value_a_missing_write_and_an_extra_change():
    t = rk.initgeom_table(rk.parse_log(LOG), {**HLE, 26: 0x3E9})
    assert t["verdict"] == "DIFF" and any("H (cr26): HLE writes 0x000003E9" in d for d in t["differences"])
    t = rk.initgeom_table(rk.parse_log(LOG), {k: v for k, v in HLE.items() if k != 27})
    assert t["verdict"] == "DIFF" and any("DQA (cr27): the original changes it" in d for d in t["differences"])
    other = LOG.replace(cp2c("geom-after", 2, AFTER), cp2c("geom-after", 2, {**AFTER, 5: 7}))
    t = rk.initgeom_table(rk.parse_log(other), HLE)
    assert t["verdict"] == "DIFF" and any("TRX (cr5)" in d for d in t["differences"])


def test_a_poisoned_call_shows_the_found_state_and_the_poison_in_the_table():
    poison = {i: 0x5A5A0000 + i for i in range(24, 31)}
    text = (LOG.replace("poison=0", "poison=1")
            .replace(cp2c("geom-before", 2, BEFORE), cp2c("geom-natural", 2, BEFORE) + cp2c("geom-before", 2, poison)))
    log = rk.parse_log(text)
    assert rk.validate_log(log) == []
    t = rk.initgeom_table(log, HLE)
    assert t["verdict"] == "MATCH" and t["poisoned"]
    row = next(r for r in t["rows"] if r["name"] == "DQB")
    assert (row["natural"], row["before"], row["after"], row["verdict"]) == (0x01400000, 0x5A5A001C, 0x01400000, "ok")
    assert "what the call found" in rk.describe(log, HLE)


def test_no_initgeom_call_is_a_none_verdict():
    t = rk.initgeom_table(rk.parse_log(LOG.replace(cp2c("geom-before", 2, BEFORE), "").replace(cp2c("geom-after", 2, AFTER), "")), HLE)
    assert t["verdict"] == "NONE"


# --- the call wrappers in objdump text ---------------------------------------------------------------------------------------------

OBJDUMP = """
8007fec0 <DeliverEvent>:
8007fec0:\tli\tt2,176
8007fec4:\tjr\tt2
8007fec8:\tli\tt1,7
8007fecc:\tnop

8007fe80 <FlushCache>:
8007fe80:\tli\tt2,160
8007fe84:\tjr\tt2
8007fe88:\tli\tt1,68
8007fe8c:\tnop

8007ff70 <EnterCriticalSection>:
8007ff70:\tli\ta0,1
8007ff74:\tsyscall
8007ff78:\tjr\tra
8007ff7c:\tnop

80080010 <ChangeClearRCnt>:
80080010:\tli\tt2,192
80080014:\tjr\tt2
80080018:\tli\tt1,10
8008001c:\tnop

8007fc88 <InitCARD>:
8007fc88:\taddiu\tsp,sp,-24
8007fc8c:\tsw\tra,16(sp)
8007fc90:\tjal\t8007fd40 <InitCARD2>
8007fc94:\tnop

8007fea0 <not_a_wrapper>:
8007fea0:\tli\tt2,177
8007fea4:\tjr\tt2
8007fea8:\tli\tt1,7
8007feac:\tnop

80011d00 <func_80011D00>:
80011d00:\tjal\t8007fec0 <DeliverEvent>
80011d04:\tnop
80011d08:\tjal\t8007ff70 <EnterCriticalSection>
80011d0c:\tnop
80011d10:\tjal\t8007fc88 <InitCARD>
80011d14:\tnop
80011d18:\tj\t8007fe80 <FlushCache>
80011d1c:\tnop
"""
FUNCS = [("DeliverEvent", 0x8007FEC0, 16), ("FlushCache", 0x8007FE80, 16), ("EnterCriticalSection", 0x8007FF70, 16),
         ("ChangeClearRCnt", 0x80080010, 16), ("InitCARD", 0x8007FC88, 0x30), ("not_a_wrapper", 0x8007FEA0, 16),
         ("StopCARD", 0x8007FD18, 0x20), ("func_80011D00", 0x80011D00, 0x20)]


def test_wrapper_shape_reads_the_table_jumps_and_the_syscalls():
    insns = rk.parse_insns(OBJDUMP)
    assert rk.wrapper_shape(insns, 0x8007FEC0) == ("B0", 7) and rk.wrapper_shape(insns, 0x8007FE80) == ("A0", 68)
    assert rk.wrapper_shape(insns, 0x80080010) == ("C0", 10) and rk.wrapper_shape(insns, 0x8007FF70) == ("syscall", 1)
    assert rk.wrapper_shape(insns, 0x8007FEA0) is None        # table 177 is not A0/B0/C0
    assert rk.wrapper_shape(insns, 0x8007FC88) is None and rk.wrapper_shape(insns, 0x12345678) is None


def test_jumps_are_split_into_jal_and_plain_j():
    assert (0x80011D00, 0x8007FEC0) in rk.parse_jumps(OBJDUMP) and (0x80011D18, 0x8007FE80) not in rk.parse_jumps(OBJDUMP)
    assert rk.parse_jumps(OBJDUMP, jal=False) == [(0x80011D18, 0x8007FE80)]


def test_find_watched_takes_wrappers_and_extra_functions_that_main_calls_and_notes_the_rest():
    insns, jals = rk.parse_insns(OBJDUMP), rk.parse_jumps(OBJDUMP)
    watched, notes = rk.find_watched(FUNCS, insns, jals)
    assert {w["name"] for w in watched.values()} == {"DeliverEvent", "EnterCriticalSection", "InitCARD"}
    assert watched[0x8007FEC0]["shape"] == ("B0", 7) and watched[0x8007FC88]["shape"] is None
    assert any("FlushCache" in n and "no jal" in n for n in notes)      # only a plain `j` reaches it
    assert any("ChangeClearRCnt" in n for n in notes) and any("StopCARD" in n for n in notes)
    assert any("SetRCnt is not in the ELF" in n for n in notes)


def test_canonical_prefers_a_name_without_a_leading_underscore():
    assert rk.canonical(["_card_info", "card_info"]) == "card_info" and rk.canonical(["b", "a"]) == "a"


# --- the symbol hand-over ------------------------------------------------------------------------------------------------------------

def elf_world(skip=()):
    funcs = [f for f in FUNCS if f[0] not in skip] + [("InitGeom", 0x8007A4F0, 0x30), ("__main", 0x80067FF8, 8),
                                                      ("Game_run_frame_loop", 0x80011C90, 0x100), ("ReturnFromException", 0x8007FF40, 16)]
    funcs = [f for f in funcs if f[0] not in skip]
    symbols = [("Game_stage", 0x800B0000, 4, "data"), ("_gp", 0x80097864, 0, "data")]
    insns = dict(rk.parse_insns(OBJDUMP))
    insns.update({0x8007FF40: ("li", "t2,176"), 0x8007FF44: ("jr", "t2"), 0x8007FF48: ("li", "t1,23")})
    jals = rk.parse_jumps(OBJDUMP) + [(0x80011D40, 0x8007A4F0), (0x80011C98, 0x80067FF8), (0x80068100, 0x8007FF40)]
    return funcs, {"Game_run_frame_loop"}, jals, insns, symbols


def test_probe_symbols_has_the_watched_functions_the_return_sites_the_library_ranges_and_the_noreturn_list():
    syms = rk.probe_symbols(*elf_world())
    assert set(syms["Funcs"]) == {"DeliverEvent", "EnterCriticalSection", "InitCARD", "InitGeom", "__main", "ReturnFromException"}
    assert syms["Noreturn"] == ["ReturnFromException"] and syms["Init_geom"] == "InitGeom" and syms["Main_fn"] == "__main"
    assert syms["Game_stage"] == 0x800B0000 and syms["Main_gp"] == 0x80097864
    assert (0x80011D00 + 8, "DeliverEvent") in syms["Sites"] and (0x80011D40 + 8, "InitGeom") in syms["Sites"]
    assert not any(n == "__main" for _, n in syms["Sites"])           # its return is the probe's own, from `ra`
    assert syms["Main_lo"] == 0x80011C90 and syms["Main_hi"] >= 0x80080010 + 16
    assert syms["Lib"] == sorted(syms["Lib"]) and all(lo < hi for lo, hi in syms["Lib"])
    assert (0x8007FEC0, 0x8007FED0) in syms["Lib"]


def test_probe_symbols_reports_a_missing_function_or_symbol():
    with pytest.raises(rk.SetupError, match="InitGeom"):
        rk.probe_symbols(*elf_world(skip=("InitGeom",)))
    with pytest.raises(rk.SetupError, match="__main"):
        rk.probe_symbols(*elf_world(skip=("__main",)))
    funcs, tiers, jals, insns, symbols = elf_world()
    with pytest.raises(rk.SetupError, match="_gp"):
        rk.probe_symbols(funcs, tiers, jals, insns, symbols[:1])


def test_merge_ranges_joins_touching_and_overlapping_ranges():
    assert rk.merge_ranges([(10, 20), (0, 5), (5, 8), (18, 30), (40, 41)]) == [(0, 8), (10, 30), (40, 41)]


def test_lua_text_is_a_chunk_with_the_numbers_of_the_elf():
    text = rk.lua_text(rk.probe_symbols(*elf_world()))
    assert text.startswith("-- generated") and "return {" in text and "Game_stage = 0x800B0000," in text and "Main_gp = 0x80097864," in text
    assert 'Init_geom = "InitGeom",' in text and 'Main_fn = "__main",' in text and 'Noreturn = {"ReturnFromException"},' in text
    assert re.search(r'^\s*\["DeliverEvent"\] = 0x8007FEC0,$', text, re.M)
    assert re.search(r'\{ addr = 0x80011D08, fn = "DeliverEvent" \},', text) and re.search(r"\{ 0x[0-9A-F]{8}, 0x[0-9A-F]{8} \},", text)


def test_the_outputs_stay_under_build(tmp_path, monkeypatch):
    monkeypatch.setattr(rk, "BUILD", tmp_path / "build")
    (tmp_path / "build").mkdir()
    assert rk.under_build(tmp_path / "build" / "pc" / "kernel", "--out") == (tmp_path / "build" / "pc" / "kernel").resolve()
    for bad in (tmp_path, tmp_path / "build", tmp_path / "elsewhere", tmp_path / "build" / ".." / "x"):
        with pytest.raises(rk.SetupError, match="not under"):
            rk.under_build(bad, "--out")


def test_to_json_holds_the_sequence_and_the_analysis():
    log = rk.parse_log(LOG)
    syms = rk.probe_symbols(*elf_world())
    d = rk.to_json(log, HLE, {"sections": [], "symbols": [], "map_lines": [], "ld_lines": []}, syms["watched"], syms["notes"])
    assert d["schema"] == 1 and len(d["calls"]) == 13 and d["cleared"] == [7] and d["pending_at_end"] == []
    assert d["initgeom"]["verdict"] == "MATCH" and d["rungs"]["LOGO"]["ChangeTh"] == 4 and d["main"]["ret"]["stores"] == 0
    assert d["changeth_sites"]["0x80012d54"] == 2 and d["poison"] is False
    assert {w["name"] for w in d["watched"]} >= {"DeliverEvent", "InitGeom"}
    json.dumps(d)


# --- the runner and the CLI, with Redux mocked -------------------------------------------------------------------------------------

class Fake:
    def __init__(self, log_text=LOG, result="PASS state=LIVE frames=450", returncode=0, timed_out=False, exception=None,
                 stdout=b"redux says hello\n", during=None, bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios_lines = list(bios_lines)
        self.log_text, self.result, self.returncode = log_text, result, returncode
        self.timed_out, self.exception = timed_out, exception
        self.stdout, self.during = stdout, during
        self.calls, self.logs = [], []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, env, timeout))
        self.logs.append(log)
        if log is not None:
            Path(log).write_bytes(self.stdout)
        if self.during:
            self.during()
        if self.log_text is not None:
            Path(env["MML_KERNEL_LOG"]).write_text(self.log_text)
        if self.result is not None:
            Path(env["MML_SMOKE_RESULT"]).write_text(self.result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        run.bios_lines.extend(self.bios_lines)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("MML.cue", "main.elf"):
        (build / "us" / name).write_bytes(b"x")
    monkeypatch.setattr(rk, "BUILD", build)
    monkeypatch.setattr(rk, "DEFAULT_OUT", build / "pc" / "kernel")
    monkeypatch.setattr(rk, "SCRATCH_PARENT", build / "pc" / "kernel-work")
    monkeypatch.setattr(rk, "universe", lambda elf: elf_world())
    monkeypatch.setattr(rk, "ctors_evidence", lambda elf, m: {"sections": [], "symbols": [], "map_lines": [], "ld_lines": []})
    names = set(smoke.SMOKE_SYMBOLS) | set(smoke.SMOKE_RANGES.values())
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 0x40 * i, 0x20, "func") for i, n in enumerate(sorted(names))])
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux, args=["--redux", str(redux), "--cue", str(build / "us" / "MML.cue"),
                                                 "--elf", str(build / "us" / "main.elf")])


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        rc = rk.main([*world["args"], *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_a_clean_run_exits_0_writes_the_log_and_the_json(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--frames", "300")
    assert rc == 0 and err == "" and "== kernel: smoke PASS" in out and "13 calls" in out and "InitGeom: 1 call(s)" in out
    (cmd, env, timeout), = fake.calls
    assert env["MML_SMOKE_LIVE_FRAMES"] == "300" and env["MML_SMOKE_PROBE"] == str(rk.PROBE) and timeout == 300.0
    assert env["MML_KERNEL_FNV"] == str(rk.FNV) and env["MML_KERNEL_POISON"] == "0"
    assert "nice" in cmd and "-no-ui" in cmd and "-interpreter" in cmd
    d = world["build"] / "pc" / "kernel"
    assert (d / "kernel.log").read_text() == LOG
    assert json.loads((d / "kernel.json").read_text())["initgeom"]["verdict"] == "MATCH"
    assert list((world["build"] / "pc" / "kernel-work").glob("mml-kernel-*")) == []


def test_poison_geom_is_passed_to_the_probe_only_when_asked(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--poison-geom")
    assert fake.calls[0][1]["MML_KERNEL_POISON"] == "1"
    fake = Fake()
    run_main(world, capsys, fake)
    assert fake.calls[0][1]["MML_KERNEL_POISON"] == "0"


def test_the_symbols_handed_to_lua_are_the_elfs(world, capsys):
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        seen["probe"] = Path(env["MML_KERNEL_SYMS"]).read_text()
        return Fake()(cmd, cwd, env, timeout, log=log)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and '["EnterCriticalSection"] = 0x' in seen["probe"] and "Main_gp = 0x80097864," in seen["probe"]


def test_the_bios_reaches_the_json_and_the_result_line(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(stdout=b"nothing about a BIOS here\n"))      # no --log: read from the stream, not a file
    assert rc == 0, err
    assert "(BIOS SCPH-7001 (US) (502224b6))" in out
    data = json.loads((world["build"] / "pc" / "kernel" / "kernel.json").read_text())
    assert data["bios"] == "SCPH-7001 (US) (502224b6)"


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios_lines=()))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert json.loads((world["build"] / "pc" / "kernel" / "kernel.json").read_text())["bios"] == "?"


def test_a_failed_smoke_is_exit_1_and_the_log_is_kept(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL stage reason=timeout", returncode=1))
    assert rc == 1 and "did not pass" in err
    assert (world["build"] / "pc" / "kernel" / "kernel.log").read_text() == LOG
    assert not (world["build"] / "pc" / "kernel" / "kernel.json").exists()


def test_a_timeout_and_a_cpu_exception_are_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(timed_out=True, returncode=-9, result=None))
    assert rc == 1 and "wall-clock timeout" in err
    rc, out, err = run_main(world, capsys, Fake(exception="Exception: AdEL", result=None))
    assert rc == 1 and "CPU exception" in err


def test_a_malformed_or_missing_log_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text="kernel 1 poison=0\nnonsense\n"))
    assert rc == 1 and "malformed probe log" in err and "kernel.log" in err
    rc, out, err = run_main(world, capsys, Fake(log_text=None))
    assert rc == 1 and "malformed probe log" in err


def test_an_incomplete_log_or_one_with_probe_errors_is_exit_1_and_writes_no_json(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text=BODY))
    assert rc == 1 and "no `end` line" in err and not (world["build"] / "pc" / "kernel" / "kernel.json").exists()
    text = (BODY + "error 1 handler error: kernel_probe.lua:99: attempt to index a nil value\n"
            "end errors=7 calls=13 rets=10 cleared=1 pending=0 unwatched=2\n")
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "recorded 7 error(s)" in err and "attempt to index a nil value" in err
    assert (world["build"] / "pc" / "kernel" / "kernel.log").read_text() == text


def test_a_call_without_a_return_is_exit_1_even_when_the_end_counts_agree(world, capsys):
    text = LOG.replace(ret(12, 1), "").replace("rets=10", "rets=9").replace("pending=0", "pending=1")
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "without a recorded return: #12 EnterCriticalSection" in err
    assert not (world["build"] / "pc" / "kernel" / "kernel.json").exists()


def test_an_out_outside_build_is_a_setup_error(world, capsys, tmp_path):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and "not under" in err and fake.calls == []


def test_a_log_option_outside_build_or_a_symlink_is_refused_before_anything_starts(world, capsys, tmp_path):
    fake = Fake()
    target = tmp_path / "elsewhere.txt"
    target.write_text("keep me")
    rc, out, err = run_main(world, capsys, fake, "--log", str(target))
    assert rc == 2 and "--log" in err and "not under" in err and fake.calls == [] and target.read_text() == "keep me"
    (world["build"] / "pc").mkdir(parents=True)
    link = world["build"] / "pc" / "redux.txt"
    link.symlink_to(target)
    rc, out, err = run_main(world, capsys, fake, "--log", str(link))
    assert rc == 2 and "is a symbolic link" in err and fake.calls == [] and target.read_text() == "keep me"


@pytest.mark.parametrize("name", ["kernel.log", "kernel.json"])
def test_a_final_output_that_is_a_symlink_or_hard_link_is_refused_and_untouched(world, capsys, tmp_path, name):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    d = world["build"] / "pc" / "kernel"
    d.mkdir(parents=True)
    (d / name).symlink_to(outside)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and outside.read_text() == "keep me"
    (d / name).unlink()
    os.link(outside, d / name)
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "2 hard links" in err and fake.calls == [] and outside.read_text() == "keep me"


def test_a_directory_where_an_output_goes_is_a_setup_error(world, capsys):
    (world["build"] / "pc" / "kernel" / "kernel.json").mkdir(parents=True)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "is a directory" in err and fake.calls == []


@pytest.mark.parametrize("missing", ["redux", "cue", "elf"])
def test_a_missing_input_is_a_setup_error(world, capsys, missing):
    if missing == "redux":
        world["redux"].unlink()
    else:
        (world["build"] / "us" / {"cue": "MML.cue", "elf": "main.elf"}[missing]).unlink()
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "setup error" in err and fake.calls == []


def test_a_terminating_signal_is_128_plus_n_and_the_logs_are_kept(world, capsys):
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        Path(log).write_bytes(b"partial stdout\n")
        Path(env["MML_KERNEL_LOG"]).write_text(LOG)
        raise smoke.Terminated(15)

    rc, out, err = run_main(world, capsys, fake, "--log", str(dest))
    assert rc == 128 + 15 and "stopped by signal 15" in err and dest.read_text() == "partial stdout\n"
    assert (world["build"] / "pc" / "kernel" / "kernel.log").read_text() == LOG
    assert not (world["build"] / "pc" / "kernel" / "kernel.json").exists()
    assert list((world["build"] / "pc" / "kernel-work").glob("mml-kernel-*")) == []


def test_a_link_substituted_during_the_run_leaves_the_target_unchanged(world, capsys, tmp_path):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)
    rc, out, err = run_main(world, capsys, Fake(during=lambda: dest.symlink_to(outside)), "--log", str(dest))
    assert rc == 2 and "--log" in err and outside.read_text() == "keep me"
    assert (world["build"] / "pc" / "kernel" / "kernel.log").read_text() == LOG


@pytest.mark.parametrize("what", ["out", "log-parent"])
def test_a_parent_directory_swapped_for_a_link_during_the_run_is_exit_2_and_the_outside_is_untouched(world, capsys, tmp_path, what):
    outside = tmp_path / "outside"
    outside.mkdir()
    sentinel = outside / "kernel.log"
    sentinel.write_text("keep me")
    pc = world["build"] / "pc"
    d = pc / "kernel" if what == "out" else pc / "logs"
    d.mkdir(parents=True, exist_ok=True)

    def swap():
        d.rmdir() if not list(d.iterdir()) else None
        d.symlink_to(outside)

    extra = () if what == "out" else ("--log", str(d / "redux.txt"))
    rc, out, err = run_main(world, capsys, Fake(during=swap), *extra)
    assert rc == 2 and "symbolic link" in err
    assert sentinel.read_text() == "keep me" and sorted(p.name for p in outside.iterdir()) == ["kernel.log"]
    assert list((pc / "kernel-work").glob("mml-kernel-*")) == []


def test_a_race_after_the_lexical_check_is_stopped_by_the_descriptor_walk(world, capsys, tmp_path, monkeypatch):
    outside = tmp_path / "outside"
    outside.mkdir()
    d = world["build"] / "pc" / "kernel"
    d.mkdir(parents=True)
    real = rk.buildpath.publish_confined

    def racing(path, text, what, **kw):
        if what == "the final log":                 # the swap lands between the lexical judgement and the open
            monkeypatch.setattr(rk.buildpath, "under_build", lambda path, what, *, build, error: Path(path))
            d.rmdir()
            d.symlink_to(outside)
        return real(path, text, what, **kw)

    monkeypatch.setattr(rk.buildpath, "publish_confined", racing)
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "not a real directory" in err and list(outside.iterdir()) == []


@pytest.mark.parametrize("opt,name", [("--log", "kernel.log"), ("--log", "kernel.json")])
def test_two_outputs_that_are_the_same_file_are_refused_before_anything_starts(world, capsys, opt, name):
    d = world["build"] / "pc" / "kernel"
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, opt, str(d / name))
    assert rc == 2 and "are the same file" in err and fake.calls == [] and not d.exists()


def test_a_normalised_or_identical_spelling_of_an_output_is_the_same_file(world, capsys):
    d = world["build"] / "pc" / "kernel"
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(d / "x" / ".." / "kernel.log"))
    assert rc == 2 and fake.calls == []                          # a `..` component is refused outright
    rc, out, err = run_main(world, capsys, fake, "--log", str(world["build"] / "pc" / "." / "kernel" / "kernel.log"))
    assert rc == 2 and "are the same file" in err and fake.calls == []


def test_a_failed_publication_leaves_a_complete_existing_destination(world, capsys, monkeypatch):
    d = world["build"] / "pc" / "kernel"
    d.mkdir(parents=True)
    (d / "kernel.json").write_text('{"previous": "complete"}\n')
    (d / "kernel.log").write_text("previous log\n")
    real = os.rename

    def failing(src, dst, **kw):
        if str(dst).endswith("kernel.json"):
            raise OSError(5, "Input/output error")
        return real(src, dst, **kw)

    monkeypatch.setattr(os, "rename", failing)
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "Input/output error" in err
    assert (d / "kernel.json").read_text() == '{"previous": "complete"}\n'
    assert (d / "kernel.log").read_text() == LOG                  # the log was published before it
    assert sorted(p.name for p in d.iterdir()) == ["kernel.json", "kernel.log"]


def test_the_runner_is_never_handed_the_requested_log_and_the_log_gets_redux_stdout(world, capsys):
    dest = world["build"] / "pc" / "redux.txt"
    fake = Fake(stdout=b"line 1\nline \xff 2\n")
    rc, out, err = run_main(world, capsys, fake, "--log", str(dest))
    assert rc == 0 and all(p is not None and Path(p).resolve() != dest.resolve() for p in fake.logs)
    assert dest.read_text() == "line 1\nline \ufffd 2\n"


def test_an_ambient_menu_dwell_no_input_or_shots_switch_is_not_passed_on(world, capsys, monkeypatch):
    for k in ("MML_SMOKE_NO_INPUT", "MML_SMOKE_MENU_DWELL", "MML_SMOKE_SHOTS"):
        monkeypatch.setenv(k, "1")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and all(k not in fake.calls[0][1] for k in ("MML_SMOKE_NO_INPUT", "MML_SMOKE_MENU_DWELL", "MML_SMOKE_SHOTS"))


# --- the `.ctors` evidence ---------------------------------------------------------------------------------------------------------

def test_ctors_evidence_reads_the_elf_sections_symbols_and_text_files(tmp_path, monkeypatch):
    elf = tmp_path / "main.elf"
    elf.write_bytes(b"x")
    (tmp_path / "main.map").write_text("  .main 0x80010000\n  .ctors 0x80100000\n  CD_getsector\n")
    (tmp_path / "main.ld").write_text("SECTIONS { .main : { *(.text) } }\n")

    class R:
        returncode, stderr = 0, ""
        stdout = ("  [ 1] .main             PROGBITS        80010000 010000 0c8800 00 WAX  0   0 16\n"
                  "  [ 2] .ctors            PROGBITS        80100000 0e0000 000008 00  WA  0   0  4\n")

    monkeypatch.setattr(rk.subprocess, "run", lambda *a, **k: R())
    monkeypatch.setattr(smoke, "elf_symbols", lambda e: [("CD_getsector", 1, 4, "func"), ("__CTOR_LIST__", 2, 4, "data"),
                                                         ("func_x", 3, 4, "func"), ("Cd_sector_ring", 4, 4, "data")])
    ev = rk.ctors_evidence(elf, tmp_path / "main.map")
    assert [s["name"] for s in ev["sections"]] == [".main", ".ctors"] and ev["sections"][1]["size"] == 8
    assert ev["symbols"] == ["__CTOR_LIST__"]          # `getsector` and `sector` are not constructors
    assert ev["map_lines"] == [".ctors 0x80100000"] and ev["ld_lines"] == []
    assert rk.ctors_evidence(elf, tmp_path / "missing.map")["map_lines"] is None


# --- redux/kernel_probe.lua (static: the real run needs Redux) -----------------------------------------------------------------------

LUA = (ROOT / "redux" / "kernel_probe.lua").read_text()


def lua_code(text):
    return "\n".join(re.sub(r"--.*", "", ln) for ln in text.splitlines())


def test_the_probe_counts_failures_and_ends_with_a_marker_in_the_final_hook():
    code = lua_code(LUA)
    assert "note_error(" in code and code.count("nerrors") >= 3
    assert "handler error" in code and "cannot write the log" in code and "cannot open the log" in code
    assert 'w("end errors=%d calls=%d rets=%d cleared=%d pending=%d unwatched=%d' in code
    assert re.search(r"SMOKE\.on_finish\s*=", code) and "P.finished = true" in code


def test_the_probe_takes_every_address_from_the_generated_symbols():
    code = lua_code(LUA)
    for key in ("SYMS.Funcs", "SYMS.Sites", "SYMS.Lib", "SYMS.Game_stage", "SYMS.Main_gp", "SYMS.Main_lo", "SYMS.Main_hi", "SYMS.Noreturn",
                "SYMS.Init_geom", "SYMS.Main_fn"):
        assert key in code, key
    literals = {int(m, 16) for m in re.findall(r"0x[0-9A-Fa-f]{3,8}", code)}
    # RAM mask and size, KSEG0's base, the overlay window word, the kernel's PCB/TCB words and TCB size, the poison pattern, the
    # handle's slot mask
    assert literals <= {0x1FFFFF, 0x200000, 0x1FFFFFFF, 0x80000000, 0x80100000, 0x108, 0x110, 0xC0, 0x5A5A0000,
                        0xFFFF}, sorted(hex(x) for x in literals)


def test_the_probe_reports_a_pending_overflow_as_an_error_not_a_silent_drop():
    text = lua_code(LUA)
    i = text.index("PENDING_CAP then")
    assert "note_error(" in text[i:i + 400] and "was never seen" in text[i:i + 400]


def test_the_probe_is_passive_except_for_the_one_opt_in_register_write():
    code = lua_code(LUA)
    assert not re.search(r"\b(setMemory|writeMemory|PCSX\.pauseEmulator|\.pc\s*=|\.GPR\.[an]\.\w+\s*=)", code)
    writes = re.findall(r"R\.CP2C\.r\[[^\]]+\]\s*=[^=]", code)
    assert len(writes) == 1 and "POISON_VALUES" in code[code.index("R.CP2C.r[i] ="):][:40]
    i = code.index("R.CP2C.r[i] =")
    assert "if POISON then" in code[max(0, i - 200):i]                      # the write is under the opt-in
    assert 'os.getenv("MML_KERNEL_POISON") == "1"' in code and "poison=%d" in code


def test_the_probe_has_a_control_for_the_store_count_and_the_page_hash():
    code = lua_code(LUA)
    assert "main control stores=%d pages=%d" in code and "control_done()" in code and "kernel __main control" in code
