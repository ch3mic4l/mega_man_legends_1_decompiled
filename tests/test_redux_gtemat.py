"""tools/pc/redux_gtemat.py, tools/pc/gtemat_check.py and redux/gtemat_probe.lua without Redux: the log format and its parser, the plan
(cases, the exclusions of the inputs that hang the original), the text formats, the structure layouts, the output-path rules, the
comparer (what it reports, the negative control), the plan's coverage of the computed tables, the cache identity and the runner with the probe mocked."""
import json
import math
import os
import re
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import gtemat_check as gc  # noqa: E402
import redux_gtemat as rg  # noqa: E402
import smoke  # noqa: E402

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its runner tests share build/pc/gtemat-work (each removes it when empty), so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = pytest.mark.xdist_group("redux_gtemat_work")

I32_MIN, I32_MAX = -0x80000000, 0x7FFFFFFF

TITLE_RUNG = ["SetBackColor", "SetFarColor", "SetColorMatrix", "SetLightMatrix", "SetFogNear", "RotMatrix", "RotMatrixYXZ", "RotMatrixY",
              "TransposeMatrix", "MulMatrix0", "ApplyMatrix", "ApplyMatrixLV", "ScaleMatrix", "SquareRoot0", "ratan2"]
STAGE_RUNG = ["OuterProduct0", "NormalColorCol", "VectorNormal", "VectorNormalS", "ApplyMatrixSV", "RotMatrixX", "RotMatrixZ", "MulMatrix", "MulMatrix2"]

PLAY_RUNG = ["SetRotMatrix", "SetTransMatrix", "RotTrans", "OuterProduct12", "catan", "ccos"]

W = " ".join(f"{i:08x}" for i in range(64))


def log_text(tag="a0", fn="00012345", args="00000001,00000002,00000003,00000004", mem=True):
    t = f"case c\nstep {tag} fn={fn} args={args}\npre {W}\nrb {W}\nret 0000002a 00000007\npost {W}\n"
    if mem:
        t += "mem o 801c0300 0102ff\n"
    return t + "idle\ndone\n"


def test_fingerprint_matches_the_lua_formula():
    assert rg.fingerprint(0) == 0x7F4A7C15
    assert rg.fingerprint(1) == (0x9E3779B1 + 0x7F4A7C15) & 0xFFFFFFFF
    lua = (ROOT / "redux" / "gtemat_probe.lua").read_text()
    assert "i * 0x9E3779B1 + 0x7F4A7C15" in lua
    c = (ROOT / "src" / "pc" / "libgtetest" / "libgtetest.c").read_text()
    assert "i * 0x9E3779B1u + 0x7F4A7C15u" in c


def test_parse_log_reads_a_step():
    (st,) = rg.parse_log(log_text())
    assert (st.case, st.tag, st.fn, st.args) == ("c", "a0", 0x12345, [1, 2, 3, 4])
    assert st.ret == (0x2A, 7) and st.post[63] == 63 and st.idle
    assert st.mem == {"o": (0x801C0300, bytes([1, 2, 0xFF]))}


@pytest.mark.parametrize("bad", ["step x fn=1 args=1\n", "pre 00\n", "bogus line\n", "case c\nstep a fn=00000001 args=1,2,3,4\n"])
def test_parse_log_rejects_what_it_does_not_know(bad):
    with pytest.raises(ValueError):
        rg.parse_log(bad)


def test_parse_log_rejects_a_short_register_line_and_a_double_one():
    with pytest.raises(ValueError):
        rg.parse_log(log_text().replace(f"post {W}", "post 00000000"))
    with pytest.raises(ValueError):
        rg.parse_log(log_text().replace("ret 0000002a", f"post {W}\nret 0000002a"))


def planned(tag="a0", look=("o",)):
    return [{"case": "c", "tag": tag, "fn": "SquareRoot0", "look": [(t, 0, 4) for t in look], "ramdiff": False}]


def test_validate_flags_missing_wrong_and_incomplete_steps():
    logs = rg.parse_log(log_text())
    assert rg.validate(logs, planned()) == []
    assert any("1 of 2" in p for p in rg.validate(logs, planned() + planned("a1")))
    assert any("where the plan has" in p for p in rg.validate(logs, planned("zz")))
    assert any("memory looks" in p for p in rg.validate(logs, planned(look=("o", "p"))))
    assert any("incomplete" in p for p in rg.validate(rg.parse_log(log_text().replace("idle\n", "")), planned()))


def test_result_text_zeroes_the_return_of_void_functions():
    logs = rg.parse_log(log_text())
    st = [{"case": "c", "tag": "a0", "fn": "SetBackColor"}]
    assert "ret 00000000" in rg.result_text(logs, st)
    st = [{"case": "c", "tag": "a0", "fn": "SquareRoot0"}]
    assert "ret 0000002a" in rg.result_text(logs, st)


def test_structure_layouts():
    assert len(rg.matrix_bytes()) == 32 and len(rg.svector_bytes()) == 8 and len(rg.vector_bytes()) == 16
    m = rg.matrix_bytes(((1, 2, 3), (4, 5, 6), (7, 8, -9)), (10, -20, 30), 0xBEEF)
    assert m[:4] == b"\x01\x00\x02\x00" and m[16:20] == b"\xf7\xff\xef\xbe" and m[20:24] == (10).to_bytes(4, "little")
    assert rg.vector_bytes(1, -1, 0, 0x7FFFFFFF)[4:8] == b"\xff\xff\xff\xff"
    assert rg.s16(0x8000) == -0x8000 and rg.s16(-0x8001) == 0x7FFF


def test_plan_covers_the_title_rung_deterministically():
    a = rg.make_steps(None, 20, 1)
    assert {s["fn"] for s in a} == set(TITLE_RUNG + STAGE_RUNG + PLAY_RUNG)
    assert a == rg.make_steps(None, 20, 1) and a != rg.make_steps(None, 20, 2)
    assert {s["fn"] for s in rg.make_steps({"ratan2"}, 5, 1)} == {"ratan2"}
    for fn in TITLE_RUNG + STAGE_RUNG + PLAY_RUNG:
        tags = [s["tag"] for s in a if s["fn"] == fn]
        assert len(tags) == len(set(tags)) > 20 and all(re.fullmatch(r"\S+", t) for t in tags)
    assert set(rg.BUILDERS) <= set(rg.FUNCTIONS)


def test_square_root_plan_holds_the_negative_inputs():
    steps = rg.make_steps({"SquareRoot0"}, 50, 3)
    neg = [s for s in steps if s["args"][0] < 0]
    assert len(neg) > 100 and len(steps) - len(neg) > 300
    assert {s["args"][0] for s in neg} >= {-1, I32_MIN, I32_MIN + 1, -0x40000000, -256}
    assert len({s["tag"] for s in steps}) == len(steps)     # no tag is used twice
    assert steps == rg.make_steps({"SquareRoot0"}, 50, 3)


def test_plan_avoids_the_inputs_that_hang_the_original():
    steps = rg.make_steps(None, 2000, 3)
    for s in steps:
        a = s["args"]
        if s["fn"] == "SetFogNear":
            assert a[1] != 0
        elif s["fn"] == "SquareRoot0":
            assert I32_MIN <= a[0] <= I32_MAX      # negative inputs are planned too: the original returns a value for each
        elif s["fn"] == "ratan2":
            y, x = (v if v < 1 << 31 else v - (1 << 32) for v in a[:2])
            ay, ax = abs(y) if y != I32_MIN else y, abs(x) if x != I32_MIN else x
            mx = ay if ay >= ax else ax
            assert mx != 0 or (y, x) == (0, 0)   # (0, 0) returns 0 in the original; a zero max with INT_MIN hangs
        elif s["fn"] in ("VectorNormal", "VectorNormalS"):
            addr, data = next(m for m in s["mem"] if m[0] == a[0])
            comps = struct.unpack("<3i", data[:12])
            total = sum(rg.s16(c) ** 2 for c in comps)
            assert 0 < total < 1 << 31
        assert len(a) == 4 and all(0 <= v < 1 << 32 or -(1 << 31) <= v < 0 for v in a)


def test_plan_buffers_stay_in_the_data_area_and_under_the_stub():
    for s in rg.make_steps(None, 10, 1):
        for addr, data in s["mem"]:
            assert rg.DATA <= addr and addr + len(data) <= 0x801E0000
        for _, addr, n in s["look"]:
            assert rg.DATA <= addr and addr + n <= 0x801E0000


def test_replay_in_format():
    text = rg.replay_in(rg.make_steps({"SetFogNear"}, 2, 1))
    lines = text.splitlines()
    assert lines[0].startswith("# gtemat replay input") and lines[1].startswith("case ")
    assert re.fullmatch(r"step \S+ SetFogNear( [0-9a-f]{8}){4}", lines[2])
    assert lines[-1] == "end" and text.count("\nstep ") == text.count("\nend")


def test_vector_for_idx_hits_every_table_index():
    for idx in range(64, 256):
        v = rg.vector_for_idx(idx)
        assert idx << 22 <= rg.wrapped_sum(v) < (idx + 1) << 22


def test_ratan2_plan_covers_every_table_ratio():
    """ratan2 indexes a 1,025-entry table of its own computation: the plan must reach every entry through (i, 1024), i = 0 .. 1024."""
    pairs = {tuple(v if v < 1 << 31 else v - (1 << 32) for v in st["args"][:2]) for st in rg.make_steps({"ratan2"}, 5, 1)}
    assert {i for i in range(1025) if (i, 1024) in pairs} == set(range(1025))


def signed(v):
    return v if v < 1 << 31 else v - (1 << 32)


def test_catan_plan_covers_every_16_bit_input_and_the_wrap_edges():
    xs = [signed(st["args"][0]) for st in rg.make_steps({"catan"}, 5, 1)]
    assert set(range(-0x8000, 0x8000)) <= set(xs)
    assert {I32_MIN, I32_MIN + 1, 0x7FFFFFFF, 0x10000, -0x10000, 0x3FFFFFFF} <= set(xs)
    assert max(x.bit_length() for x in xs) >= 31 and all(len(st["args"]) == 4 and st["args"][1:] == [0, 0, 0] for st in rg.make_steps({"catan"}, 5, 1))
    assert len(xs) == len(set(st["tag"] for st in rg.make_steps({"catan"}, 5, 1)))


def test_ccos_plan_covers_three_turns_of_angles_and_the_extremes():
    xs = [signed(st["args"][0]) for st in rg.make_steps({"ccos"}, 5, 1)]
    assert set(range(-0x1000, 0x2000)) <= set(xs)
    assert {I32_MIN, 0x7FFFFFFF, -0x8000, 0x8000, 0x7FFFF800} <= set(xs)
    assert rg.FUNCTIONS["ccos"] == (1, "int") and rg.FUNCTIONS["catan"] == (1, "int")


def test_vnorm_plan_covers_every_scale_index():
    steps = rg.make_steps({"VectorNormal"}, 5, 1)
    seen = set()
    for st in steps:
        data = [m for m in st["mem"] if m[0] == st["args"][0]][-1][1]
        total = sum(rg.s16(c) ** 2 for c in struct.unpack("<3i", data[:12]))
        n = 32 - total.bit_length()           # the sign-bit count of a non-negative sum
        seen.add((total << (n & ~1)) >> 24 if total else 0)
    assert set(range(64, 256)) <= seen


def test_no_table_of_library_results_is_in_the_repository():
    """The scale and angle tables are computed (docs/legal.md): no array of the library's own results."""
    assert not list((ROOT / "src" / "pc" / "psyq").glob("*_table.h"))
    text = (ROOT / "src" / "pc" / "psyq" / "libgte.c").read_text()
    assert "vnorm_table[192]" in text and "ratan_table[1025]" in text and "= {" not in text.split("static u16 vnorm_table", 1)[1].split("init_tables", 1)[0]


def test_output_paths_must_stay_under_build(tmp_path):
    with pytest.raises(rg.SetupError):
        rg.under_build(tmp_path / "x", "--out")
    with pytest.raises(rg.SetupError):
        rg.checked_destination(ROOT / "README-not-build.txt", "--log")
    link = ROOT / "build" / "gtemat-test-link"
    link.parent.mkdir(exist_ok=True)
    try:
        link.symlink_to(tmp_path)
        with pytest.raises(rg.SetupError):
            rg.checked_destination(link, "--log")
    finally:
        link.unlink()


# ---- the comparer -----------------------------------------------------------------------------------------------------------

def out_text(rows):
    """rows: [(id, ret, {index: word}, {tag: (addr, hex)})]"""
    t = ""
    for sid, ret, regs, mem in rows:
        w = [f"{regs.get(i, 0):08x}" for i in range(64)]
        t += f"step {sid}\nret {ret}\npost {' '.join(w)}\n"
        for tag, (addr, hx) in mem.items():
            t += f"mem {tag} {addr} {hx}\n"
        t += "end\n"
    return t


PLAN = [{"case": "c", "tag": "a", "fn": "RotMatrix"}, {"case": "c", "tag": "b", "fn": "RotMatrix"}, {"case": "d", "tag": "x", "fn": "ratan2"}]


def rows(regs_b=None, ret_b="00000001", mem_b="0011"):
    return [("c a", "00000001", {}, {"o": ("801c0300", "0011")}), ("c b", ret_b, regs_b or {}, {"o": ("801c0300", mem_b)}), ("d x", "00000002", {}, {})]


def test_parse_output_roundtrip_and_errors():
    steps = gc.parse_output(out_text(rows()))
    assert [s[0] for s in steps] == ["c a", "c b", "d x"] and steps[0][1]["mem"] == {"o": ("801c0300", "0011")}
    for bad in ("ret 0\n", "step a\nret 1\nend\n", "step a\nret 1\npost 00\nend\n", "step a\nret 1\n", "step a\nwhat\n"):
        with pytest.raises(ValueError):
            gc.parse_output(bad)


def test_compare_match_and_the_first_difference():
    ours = gc.parse_output(out_text(rows()))
    res = gc.compare(PLAN, ours, gc.parse_output(out_text(rows())))
    assert res == {"RotMatrix": [2, []], "ratan2": [1, []]}
    assert gc.judge(res) == (["MATCH RotMatrix: 2 cases", "MATCH ratan2: 1 cases"], 0)
    theirs = gc.parse_output(out_text(rows({25: 0x12}, "00000009", "0012")))
    res = gc.compare(PLAN, ours, theirs)
    (lines, bad) = gc.judge(res)
    assert bad == 1 and lines[1] == "MATCH ratan2: 1 cases"
    assert lines[0].startswith("DIFF RotMatrix: first at b: return: ours 00000001 Redux 00000009; MAC1 (register 25): ours 00000000 Redux 00000012; "
                               "memory 'o' byte 1: ours 11 Redux 12; 1 of 2 cases differ")


def test_compare_refuses_an_output_out_of_step_with_the_plan():
    ours = gc.parse_output(out_text(rows()))
    with pytest.raises(gc.SetupError):
        gc.compare(PLAN, ours[:2], ours)
    swapped = [ours[1], ours[0], ours[2]]
    with pytest.raises(gc.SetupError):
        gc.compare(PLAN, swapped, ours)


def test_register_names_cover_the_64_registers():
    assert gc.REG_NAMES[25] == "MAC1" and gc.REG_NAMES[32] == "R11R12" and gc.REG_NAMES[63] == "FLAG" and gc.REG_NAMES[58] == "H"
    assert len(set(gc.REG_NAMES)) == 64


def test_negative_control_sees_a_changed_word_and_misses_none():
    ours = gc.parse_output(out_text(rows()))
    theirs = gc.parse_output(out_text(rows()))
    assert gc.negative_control(PLAN, ours, theirs) == []


def test_meta_changes_with_the_plan(tmp_path):
    fake = tmp_path / "redux"
    fake.write_bytes(b"x")
    addr = {"f": "00000001"}
    a = gc.meta_of(fake, "00" * 20, "plan one", addr)
    assert a == gc.meta_of(fake, "00" * 20, "plan one", addr)
    assert a != gc.meta_of(fake, "00" * 20, "plan two", addr) and a != gc.meta_of(fake, "11" * 20, "plan one", addr)
    assert a != gc.meta_of(fake, "00" * 20, "plan one", {"f": "00000002"})


def test_booted_exe_must_be_the_original(tmp_path):
    exe = tmp_path / "ROCK_NEO.EXE"
    exe.write_bytes(b"original")
    import hashlib
    want = hashlib.sha1(b"original").hexdigest()
    assert gc.booted_exe_sha1(exe, want) == want
    exe.write_bytes(b"rebuilt differently")
    with pytest.raises(gc.SetupError):
        gc.booted_exe_sha1(exe, want)
    with pytest.raises(gc.SetupError):
        gc.booted_exe_sha1(tmp_path / "missing", want)


def test_address_map_follows_the_elf_and_ignores_the_rest(tmp_path, monkeypatch):
    elf = tmp_path / "main.elf"
    elf.write_bytes(b"")
    plan = rg.make_steps({"RotMatrix", "ratan2"}, 1, 1)
    table = {rg.HOOK: 0x80011C90, "RotMatrix": 0x80020000, "ratan2": 0x80030000, "unrelated": 0x80040000}
    monkeypatch.setattr(gc.smoke, "elf_symbols", lambda p: [(n, a, 4, "func") for n, a in table.items()])
    base = gc.address_map(plan, elf)
    assert base == {rg.HOOK: "80011c90", "RotMatrix": "80020000", "ratan2": "80030000"}
    table["unrelated"] = 0x80050000                     # a symbol the probe never resolves: the same identity
    assert gc.address_map(plan, elf) == base
    table["ratan2"] = 0x80030010                        # a moved function the stub calls: another identity
    assert gc.address_map(plan, elf) != base
    del table["RotMatrix"]
    with pytest.raises(gc.SetupError):
        gc.address_map(plan, elf)


def test_pc_hle_change_keeps_the_recording_identity(tmp_path):
    """The identity names the Redux side's inputs only: nothing of src/pc/ is in it."""
    fake = tmp_path / "redux"
    fake.write_bytes(b"x")
    meta = gc.meta_of(fake, "00" * 20, "plan", {"f": "00000001"})
    assert set(meta) == {"schema", "redux", "redux_sha256", "probe_sha256", "stub_sha256", "stub_ld_sha256", "exe_sha1", "addresses", "plan_sha256"}


PROGRAM = ROOT / "build" / "pc" / "pc_libgtetest"


@pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_libgtetest is not built (make pc)")
def test_replay_output_open_refuses_links_made_after_the_wrappers_check(tmp_path):
    """The wrapper removes a stale output before it starts the program; a link planted after that check must not be written through."""
    import os
    import subprocess
    work = ROOT / "build" / "pc" / "gtemat-test-links"
    work.mkdir(parents=True, exist_ok=True)
    try:
        plan = work / "replay.in"
        plan.write_text("# gtemat replay input\n")
        victim = work / "victim.txt"
        victim.write_text("do not touch")
        out = work / "pc.out"

        def run():
            return subprocess.run([str(PROGRAM), "--replay", str(plan), str(out)], capture_output=True, text=True, timeout=60)

        out.symlink_to(victim)
        r = run()
        assert r.returncode == 2 and victim.read_text() == "do not touch"
        out.unlink()
        os.link(victim, out)                            # a second name for the victim: the output is not a single-link file
        r = run()
        assert r.returncode == 2 and victim.read_text() == "do not touch"
        out.unlink()
        r = run()                                       # control: a fresh name works
        assert r.returncode == 0 and out.is_file()
        out.unlink()
        out.symlink_to(work / "does-not-exist")         # a dangling link would be created through by a plain open
        r = run()
        assert r.returncode == 2 and not (work / "does-not-exist").exists()
    finally:
        for p in work.glob("*"):
            p.unlink()
        work.rmdir()


# ---- the runner with the probe mocked ---------------------------------------------------------------------------------------

def test_run_writes_the_three_files_only_for_a_good_run(monkeypatch):
    steps = rg.make_steps({"SquareRoot0"}, 1, 1)[:2]
    logs = []
    for st in steps:
        (lg,) = rg.parse_log(log_text(tag=st["tag"], mem=False).replace("case c", f"case {st['case']}"))
        logs.append(lg)
    out = ROOT / "build" / "pc" / "gtemat-test-out"
    redux = ROOT / "build" / "gtemat-test-redux"
    redux.parent.mkdir(parents=True, exist_ok=True)
    redux.write_bytes(b"")
    state = {"ok": True, "bios": "SCPH-7001 (US) (502224b6)"}
    monkeypatch.setattr(rg, "run_plan", lambda *a, **k: (state["ok"], "PASS steps=2" if state["ok"] else "FAIL no", logs, "raw log\n", state["bios"]))
    try:
        ok, msg, _, bios = rg.run(steps, out, redux, 5)
        assert ok and (out / "gtemat.log").read_text() == "raw log\n"
        assert bios == "SCPH-7001 (US) (502224b6)" and (out / "redux.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"
        assert (out / "gtemat.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"
        assert (out / "replay.in").read_text() == rg.replay_in(steps)
        assert (out / "redux.out").read_text().count("\nend\n") == 2
        (out / "redux.out").unlink()
        state["ok"], state["bios"] = False, "?"
        ok, msg, _, bios = rg.run(steps, out, redux, 5)
        assert not ok and not (out / "redux.out").exists()
        assert (out / "gtemat.bios").read_text() == "bios ?\n"         # kept for a failed run too, and says it is unknown
        assert (out / "redux.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"   # the recording's own BIOS is left alone
    finally:
        for p in out.glob("*"):
            p.unlink()
        if out.exists():
            out.rmdir()
        redux.unlink()
        wd = ROOT / "build" / "pc" / "gtemat-work"
        if wd.exists() and not any(wd.iterdir()):
            wd.rmdir()


def test_failed_refresh_never_gives_an_older_recording_the_new_bios(monkeypatch, tmp_path):
    """Success on BIOS A, a forced refresh that fails on BIOS B, then --reuse-redux: no reuse (the old metadata is gone), and the
    BIOS beside the old results is still A's."""
    steps = rg.make_steps({"SquareRoot0"}, 1, 1)[:2]
    logs = []
    for st in steps:
        (lg,) = rg.parse_log(log_text(tag=st["tag"], mem=False).replace("case c", f"case {st['case']}"))
        logs.append(lg)
    out = ROOT / "build" / "pc" / "gtemat-test-refresh"
    redux = ROOT / "build" / "gtemat-test-redux2"
    redux.parent.mkdir(parents=True, exist_ok=True)
    redux.write_bytes(b"")
    A, B = "SCPH-7001 (US) (502224b6)", "OpenBIOS"
    state = {"ok": True, "bios": A}
    monkeypatch.setattr(rg, "run_plan", lambda *a, **k: (state["ok"], "PASS steps=2" if state["ok"] else "FAIL no", logs, "raw log\n", state["bios"]))
    plan_text = rg.replay_in(steps)
    meta_dict = {"schema": gc.SCHEMA, "plan": "x"}
    try:
        reused, ok, _, bios = gc.recording(steps, plan_text, meta_dict, out, redux, 5, False)
        assert not reused and ok and bios == A
        gc.write_new(out / "redux.meta.json", json.dumps(meta_dict))
        reused, ok, _, bios = gc.recording(steps, plan_text, meta_dict, out, redux, 5, True)
        assert reused and ok and bios == A                                  # the good recording is reused with its BIOS
        state["ok"], state["bios"] = False, B
        reused, ok, _, bios = gc.recording(steps, plan_text, meta_dict, out, redux, 5, False)       # the forced refresh fails on B
        assert not reused and not ok and bios == B
        assert not (out / "redux.meta.json").exists()                       # the old recording is no longer reusable
        assert (out / "redux.bios").read_text() == f"bios {A}\n" and (out / "gtemat.bios").read_text() == f"bios {B}\n"
        reused, ok, _, bios = gc.recording(steps, plan_text, meta_dict, out, redux, 5, True)        # --reuse-redux afterwards
        assert not reused and not ok and bios == B                          # runs Redux again; never A's results under B
    finally:
        for p in out.glob("*"):
            p.unlink()
        if out.exists():
            out.rmdir()
        redux.unlink()
        wd = ROOT / "build" / "pc" / "gtemat-work"
        if wd.exists() and not any(wd.iterdir()):
            wd.rmdir()


class FakeRedux:
    """smoke.run_group replaced: writes the probe's log and result the way the Lua side would, returns a smoke.Run with Redux's start-up lines."""

    def __init__(self, steps, bios_lines):
        self.steps, self.bios_lines = steps, list(bios_lines)

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        text = "".join(log_text(tag=st["tag"], mem=False).replace("case c", f"case {st['case']}") for st in self.steps)
        Path(env["MML_GTEMAT_PLAN"]).with_name("probe.log").write_text(text)
        Path(env["MML_GTEMAT_RESULT"]).write_text(f"PASS steps={len(self.steps)}\n")
        run = smoke.Run()
        run.returncode = 0
        run.bios_lines.extend(self.bios_lines)
        return run


@pytest.fixture
def real_runner(monkeypatch, tmp_path):
    """The real run_plan/run with only smoke.run_group, the stub build and the ELF symbol table replaced."""
    steps = rg.make_steps({"SquareRoot0"}, 1, 1)[:2]
    exe, elf = tmp_path / "ROCK_NEO.EXE", tmp_path / "main.elf"
    exe.write_bytes(b"x")
    elf.write_bytes(b"x")
    names = {st["fn"] for st in steps} | {rg.HOOK}
    monkeypatch.setattr(smoke, "elf_symbols", lambda p: [(n, 0x80070000 + 4 * i, 4, "func") for i, n in enumerate(sorted(names))])
    syms = {k: 0x801E0000 + 4 * i for i, k in enumerate(rg.STUB_SYMBOLS)}
    syms["load"] = 0x801E0000
    monkeypatch.setattr(rg, "build_stub", lambda work: (work / "stub.bin", syms))
    real = rg.run_plan
    monkeypatch.setattr(rg, "run_plan", lambda *a, **k: real(*a, exe=exe, elf=elf, **k))
    out = ROOT / "build" / "pc" / "gtemat-test-real"
    redux = ROOT / "build" / "gtemat-test-redux3"
    redux.parent.mkdir(parents=True, exist_ok=True)
    redux.write_bytes(b"")
    yield steps, out, redux
    for p in out.glob("*"):
        p.unlink()
    if out.exists():
        out.rmdir()
    redux.unlink()
    wd = ROOT / "build" / "pc" / "gtemat-work"
    if wd.exists() and not any(wd.iterdir()):
        wd.rmdir()


def test_the_real_runner_carries_the_bios_from_the_startup_lines_to_the_retained_files(monkeypatch, real_runner):
    steps, out, redux = real_runner
    monkeypatch.setattr(smoke, "run_group", FakeRedux(steps, ("Known BIOS detected: SCPH-7001 (US) (502224b6)",)))
    ok, msg, _, bios = rg.run(steps, out, redux, 5)
    assert ok, msg
    assert bios == "SCPH-7001 (US) (502224b6)"
    for name in ("redux.bios", "gtemat.bios"):
        assert (out / name).read_text() == "bios SCPH-7001 (US) (502224b6)\n"
    assert gc.recorded_bios(out / "redux.bios") == "SCPH-7001 (US) (502224b6)"


def test_the_real_runner_records_an_unknown_bios_when_redux_printed_no_startup_line(monkeypatch, real_runner):
    steps, out, redux = real_runner
    monkeypatch.setattr(smoke, "run_group", FakeRedux(steps, ()))
    ok, msg, _, bios = rg.run(steps, out, redux, 5)
    assert ok, msg
    assert bios == "?" and (out / "redux.bios").read_text() == "bios ?\n" and gc.recorded_bios(out / "redux.bios") == "?"


def plan_and_logs():
    steps = rg.make_steps({"SquareRoot0"}, 1, 1)[:2]
    logs = []
    for st in steps:
        (lg,) = rg.parse_log(log_text(tag=st["tag"], mem=False).replace("case c", f"case {st['case']}"))
        logs.append(lg)
    return steps, logs


@pytest.fixture
def tree(monkeypatch, tmp_path):
    """A build tree of its own under tmp_path (the roots patched, as the other tools' fixtures do): the output directory, the scratch
    parent, a stand-in Redux binary and a sentinel file all lie on one mount, so a hard link between them works wherever pytest's
    basetemp is."""
    build = tmp_path / "build"
    build.mkdir()
    monkeypatch.setattr(rg, "BUILD", build)
    monkeypatch.setattr(rg, "SCRATCH_PARENT", build / "pc" / "gtemat-work")
    redux = tmp_path / "redux-binary"
    redux.write_bytes(b"")
    return build / "pc" / "gtemat", redux, tmp_path


@pytest.mark.parametrize("sidecar,good", [("redux.bios", True), ("gtemat.bios", False)])
def test_the_bios_sidecars_are_refused_as_a_hard_link_a_directory_or_a_link_put_in_during_the_run(sidecar, good, monkeypatch, tree):
    steps, logs = plan_and_logs()
    out, redux, tmp_path = tree
    calls = []
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")

    def fake_plan(*a, **k):
        calls.append(1)
        if during:
            (out / sidecar).symlink_to(sentinel)                     # appears after the preflight, while Redux ran
        return good, "PASS steps=2" if good else "FAIL no", logs, "raw log\n", "SCPH-7001 (US) (502224b6)"

    monkeypatch.setattr(rg, "run_plan", fake_plan)
    during = False
    out.mkdir(parents=True)
    os.link(sentinel, out / sidecar)                                 # both ends on tmp_path's mount
    with pytest.raises(rg.SetupError, match="hard links"):
        rg.run(steps, out, redux, 5)
    (out / sidecar).unlink()
    (out / sidecar).mkdir()
    with pytest.raises(rg.SetupError, match="not a plain file|is a directory"):
        rg.run(steps, out, redux, 5)
    assert calls == []                                            # refused before Redux was started
    (out / sidecar).rmdir()
    during = True
    with pytest.raises(rg.SetupError, match="symbolic link"):
        rg.run(steps, out, redux, 5)
    assert calls == [1] and sentinel.read_text() == "keep me\n"


@pytest.mark.parametrize("name", ["gtemat.log", "gtemat.bios", "replay.in", "redux.out", "redux.bios"])
@pytest.mark.parametrize("spelling", ["absolute", "relative-to-build"])
def test_a_log_that_is_one_of_the_fixed_outputs_is_refused_before_anything_runs(name, spelling, monkeypatch, tree):
    steps, logs = plan_and_logs()
    out, redux, _ = tree
    calls = []
    monkeypatch.setattr(rg, "run_plan", lambda *a, **k: calls.append(1) or (True, "PASS steps=2", logs, "raw log\n", "OpenBIOS"))
    log = out / name if spelling == "absolute" else Path("build/pc/gtemat") / name
    if spelling != "absolute":
        monkeypatch.chdir(tree[2])
    with pytest.raises(rg.SetupError, match="is one of the files this run writes"):
        rg.run(steps, out, redux, 5, log)
    assert calls == [] and not out.exists()                        # nothing written, no subprocess, no directory created


def test_a_log_named_redux_bios_cannot_replace_an_older_recordings_bios_after_a_failed_run(monkeypatch, tree):
    """Success on A, then a failed run on B with --log <out>/redux.bios: refused, the recording and its BIOS are kept."""
    steps, logs = plan_and_logs()
    out, redux, _ = tree
    A, B = "SCPH-7001 (US) (502224b6)", "OpenBIOS"
    state = {"ok": True, "bios": A}
    monkeypatch.setattr(rg, "run_plan", lambda *a, **k: (state["ok"], "PASS steps=2" if state["ok"] else "FAIL no", logs, "raw log\n", state["bios"]))
    ok, _, _, bios = rg.run(steps, out, redux, 5)
    assert ok and bios == A
    before = {p.name: p.read_bytes() for p in out.iterdir()}
    state["ok"], state["bios"] = False, B
    with pytest.raises(rg.SetupError, match="is one of the files this run writes"):
        rg.run(steps, out, redux, 5, out / "redux.bios")
    assert {p.name: p.read_bytes() for p in out.iterdir()} == before
    assert gc.recorded_bios(out / "redux.bios") == A
    # the same with --log gtemat.bios on an ordinary run: the record just written is not overwritten by Redux's stdout
    state["ok"], state["bios"] = True, B
    with pytest.raises(rg.SetupError, match="is one of the files this run writes"):
        rg.run(steps, out, redux, 5, out / "gtemat.bios")
    assert {p.name: p.read_bytes() for p in out.iterdir()} == before


def test_a_log_beside_the_fixed_outputs_is_still_published(monkeypatch, tree):
    steps, logs = plan_and_logs()
    out, redux, _ = tree
    monkeypatch.setattr(rg, "run_plan", lambda *a, **k: (True, "PASS steps=2", logs, "raw log\n", "OpenBIOS"))
    ok, *_ = rg.run(steps, out, redux, 5, out / "stdout.txt")
    assert ok and (out / "stdout.txt").exists() and (out / "redux.bios").read_text() == "bios OpenBIOS\n"


def test_lua_file_follows_the_redux_rules():
    lua = (ROOT / "redux" / "gtemat_probe.lua").read_text()
    assert "MML_GTEMAT = {" in lua and "pcall" in lua
    for line in lua.splitlines():
        if "addBreakpoint" in line:
            assert "guarded(" in line
    assert "dofile(assert(os.getenv(\"MML_GTEMAT_PLAN\")" in lua


def test_every_function_of_the_universe_has_a_signature():
    for fn, (n, kind) in rg.FUNCTIONS.items():
        assert 1 <= n <= 4 and kind in ("ptr", "int", "void")


def test_recorded_bios_reads_the_sidecar_and_says_unknown_when_it_is_missing(tmp_path):
    f = tmp_path / "redux.bios"
    assert gc.recorded_bios(f) == "?"                                 # a recording from before the BIOS was kept
    f.write_text("bios SCPH-7001 (US) (502224b6)\n")
    assert gc.recorded_bios(f) == "SCPH-7001 (US) (502224b6)"
    f.write_text("something else\n")
    assert gc.recorded_bios(f) == "?"


def test_play_path_plan_reaches_the_flag_and_saturation_cases():
    """RotTrans: the matrix and translation come from the control registers (`pre`), the translations reach the 32-bit extremes (the IR
    saturation FLAG bits), the flag word and the vector are looked at; OuterProduct12: products around 2**12 and the 32-bit extremes; the
    two setters load a matrix with its translation different from zero."""
    steps = rg.make_steps(set(PLAY_RUNG), 50, 1)
    rt = [s for s in steps if s["fn"] == "RotTrans"]
    assert all(set(s["pre"]) == set(range(32, 40)) for s in rt)
    assert {tuple(s["pre"][37 + k] for k in range(3)) for s in rt} >= {(0xFFFFFFFF & ((1 << 31) - 1),) * 3, (1 << 31,) * 3}
    assert all({t for t, _, _ in s["look"]} == {"o", "f", "i"} for s in rt)
    op = [s for s in steps if s["fn"] == "OuterProduct12"]
    firsts = {struct.unpack("<3i", dict(s["mem"])[s["args"][0]][:12]) for s in op}
    assert (0x1000, 0x1000, 0x1000) in firsts and (0x7FFF,) * 3 in firsts and (-0x8000,) * 3 in firsts
    for fn in ("SetRotMatrix", "SetTransMatrix"):
        ms = [s for s in steps if s["fn"] == fn]
        assert len({dict(s["mem"])[s["args"][0]] for s in ms}) == len(ms)
        assert any(struct.unpack("<3i", dict(s["mem"])[s["args"][0]][20:32]) != (0, 0, 0) for s in ms)


def test_rt_pre_lays_out_the_control_registers():
    pre = rg.rt_pre(((1, -2, 3), (-4, 5, -6), (7, -8, -9)), (10, -1, 1 << 31))
    assert [pre[32 + k] for k in range(5)] == [0xFFFE0001, 0xFFFC0003, 0xFFFA0005, 0xFFF80007, 0xFFFFFFF7]
    assert [pre[37 + k] for k in range(3)] == [10, 0xFFFFFFFF, 0x80000000]
