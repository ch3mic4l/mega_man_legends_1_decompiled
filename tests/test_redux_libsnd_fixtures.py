"""tools/pc/redux_libsnd_fixtures.py: the opt-in libsnd fixture runner (m7-sndprobe2) parses its log, checks it, compares runs,
builds a plan only from linked functions, and drives Redux (mocked here) twice, writing only under build/."""
import json
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tests"))

import redux_libsnd as rl  # noqa: E402
import redux_libsnd_fixtures as rf  # noqa: E402
import smoke  # noqa: E402
from test_redux_libsnd import LOG as PROBE_LOG  # noqa: E402  (a valid passive-probe log)

NAMES = ["a_rep1", "b_close"]

FLOG = """\
fixture 1 probe-only
env sp=0x801ffe00 region=0x800d8400 zero=1
vab id=0 head=0x800f0000 prog=0 tones=4 min=36 max=84 note=60
poke slots addr=0x800d8400 n=32
poke seq addr=0x800d8500 n=39 program=0 note=60
fx drop b_stop reason=SsSeqStop_not_linked_in_the_EXE
fx key - on 0x020000 t=0 frame=2300 main=1
start a_rep1 frame=2317
fx call a_rep1 SsSeqOpen t=0 a0=0x800d8500 a1=0
fx ret a_rep1 SsSeqOpen t=0 v0=0x0 s=0
fx call a_rep1 SsSeqPlay t=0 a0=0 a1=1 a2=1
fx ret a_rep1 SsSeqPlay t=0 v0=0x0 s=0
fx eos a_rep1 t=0 v0=1
fx key a_rep1 on 0x000001 t=2 frame=2319 main=0
fx tick a_rep1 t=1 tbyt=1 half=0 trap=1 suppressed=0
fx tick a_rep1 t=2 tbyt=1 half=0 trap=1 suppressed=0
fx tick a_rep1 t=3 tbyt=0 half=0 trap=0 suppressed=1
fx key a_rep1 off 0x000001 t=16 frame=2333 main=0
fx ks a_rep1 t=4 voice=0 v=1 envx=0x7fff
fx poll a_rep1 t=4 eos=1 ks=0x000001
fx eos a_rep1 t=60 v0=0
fx call a_rep1 SsSeqClose t=90 a0=0
fx ret a_rep1 SsSeqClose t=90 v0=0xffff s=0
fx end a_rep1 t=92
start b_close frame=2925
fx call b_close SsSeqOpen t=0 a0=0x800d8500 a1=0
fx ret b_close SsSeqOpen t=0 v0=0x0 s=0
fx end b_close t=60
region foreign_writes=0 seq_intact=1 slots_intact=1
done errors=0 fixtures=2 calls=5
"""


# --- the log ---------------------------------------------------------------------------------------------------------------

def test_parse_a_clean_log():
    log = rf.parse_fixture_log(FLOG)
    assert log["version"] == 1 and log["order"] == NAMES
    assert log["vab"]["note"] == 60 and log["env"]["region"] == 0x800D8400
    assert [p["what"] for p in log["pokes"]] == ["slots", "seq"] and log["pokes"][1]["n"] == 39
    assert log["drops"] == [("b_stop", "SsSeqStop_not_linked_in_the_EXE")]
    assert log["outside_keys"] == [{"on": True, "mask": 0x20000, "t": 0, "frame": 2300, "main": 1}]
    a = log["fixtures"]["a_rep1"]
    assert a["frame"] == 2317 and a["end"] == 92 and a["incomplete"] is None and a["dropped"] is None
    assert [c["fn"] for c in a["calls"]] == ["SsSeqOpen", "SsSeqPlay", "SsSeqClose"] and len(a["rets"]) == 3
    assert a["keys"][1] == {"on": False, "mask": 1, "t": 16, "frame": 2333, "main": 0}
    assert a["ks"] == [{"t": 4, "voice": 0, "v": 1, "envx": 0x7FFF}]
    assert a["polls"] == [{"t": 4, "eos": 1, "ks": 1}] and log["fixtures"]["b_close"]["polls"] == []
    assert log["region"] == {"foreign_writes": 0, "seq_intact": 1, "slots_intact": 1}
    assert log["done"] == {"errors": 0, "fixtures": 2, "calls": 5}
    assert rf.fixture_problems(log, NAMES) == []


def test_parse_drops_incomplete_and_errors():
    text = FLOG.replace("fx end b_close t=60\n", "fx incomplete b_close t=12 reason=SsSeqOpen returned -1\n")
    text = text.replace("fx end a_rep1 t=92\n", "fx drop a_rep1 reason=no_voice\nfx end a_rep1 t=92\n")
    text += "error the slot at 0x800d8400 changed\nfx drop all reason=no_vab\n"
    log = rf.parse_fixture_log(text)
    assert log["fixtures"]["b_close"]["incomplete"] == (12, "SsSeqOpen returned -1")
    assert log["fixtures"]["a_rep1"]["dropped"] == "no_voice" and log["drops"] == [("b_stop", "SsSeqStop_not_linked_in_the_EXE")]
    assert log["errors"] == ["the slot at 0x800d8400 changed"] and log["drop_all"] == "no_vab"


@pytest.mark.parametrize("line,msg", [
    ("fx key a_rep1 on 0x1 t=0 frame=1 main=0", "line 1: event of fixture a_rep1 before its start line"),
    ("fx wobble a_rep1 t=0", "unknown fx event wobble"),
    ("bogus 1", "unknown line kind bogus"),
    ("start a_rep1", "line 1: malformed"),
    ("fx drop b_stop", "malformed"),
    ("fixture", "malformed"),
    ("fixture one", "line 1: invalid literal"),
])
def test_parse_errors(line, msg):
    with pytest.raises(ValueError, match=msg):
        rf.parse_fixture_log(line + "\n")


@pytest.mark.parametrize("edit,problem", [
    (lambda t: t.replace("fixture 1 probe-only\n", ""), "no `fixture 1` line"),
    (lambda t: t + "fx drop all reason=no_vab\n", "every fixture dropped: no_vab"),
    (lambda t: t + "error boom\n", "1 error(s): boom"),
    (lambda t: t.replace("done errors=0 fixtures=2 calls=5\n", ""), "no `done` line (the run was cut off)"),
    (lambda t: t.replace("done errors=0", "done errors=3"), "the done line counts 3 error(s)"),
    (lambda t: t.replace("region foreign_writes=0 seq_intact=1 slots_intact=1\n", ""), "no `region` line"),
    (lambda t: t.replace("foreign_writes=0", "foreign_writes=2"), "2 write(s) by the game into the scratch region"),
    (lambda t: t.replace("seq_intact=1", "seq_intact=0"), "the SEQ or the call slots changed during the run"),
    (lambda t: t.replace("slots_intact=1", "slots_intact=0"), "the SEQ or the call slots changed during the run"),
    (lambda t: t.replace("fx end b_close t=60\n", ""), "b_close: no end line"),
    (lambda t: t.replace("fx end b_close t=60\n", "fx incomplete b_close t=5 reason=dead\n"), "b_close: incomplete at t=5: dead"),
    (lambda t: t.replace("fx end b_close t=60\n", "fx drop b_close reason=x\nfx end b_close t=60\n"), "b_close: dropped: x"),
    (lambda t: t.replace("fx ret b_close SsSeqOpen t=0 v0=0x0 s=0\n", ""), "b_close: 1 call(s), 0 return(s)"),
])
def test_fixture_problems(edit, problem):
    assert problem in rf.fixture_problems(rf.parse_fixture_log(edit(FLOG)), NAMES)


def test_problems_never_started_and_drop_all_without_region():
    log = rf.parse_fixture_log(FLOG)
    assert rf.fixture_problems(log, NAMES + ["c_ks"]) == ["c_ks: never started"]
    text = FLOG.replace("region foreign_writes=0 seq_intact=1 slots_intact=1\n", "") + "fx drop all reason=no_vab\n"
    assert "no `region` line" not in rf.fixture_problems(rf.parse_fixture_log(text), NAMES)


# --- the plan checks ------------------------------------------------------------------------------------------------------

def plan_log(fixtures, eos_t=60):
    """A fixture log that measures every plan fixture as planned: each step's call and return at its `at`, SsIsEos sampled from
    t=0 (and at eos_t when it is still polled then), a key-on of voice 0 at t=2 (and for a ks poll a key status sample there), a
    poll line for every game frame (even t) that polls (SsIsEos from the open to before the close, voice 0's key status from its
    key-on to the end), one tick line per vblank t=1..end, the planned window suppressed (logged one vblank late)."""
    lines = ["fixture 1 probe-only", "vab id=0 head=0x800f0000 prog=0 tones=4 min=36 max=84 note=60"]
    for i, f in enumerate(fixtures):
        n, end = f["name"], f["len"] + 2
        lines.append(f"start {n} frame={2300 + 200 * i}")
        for s in f["steps"]:
            a = [0x800D8500 if x == "seq" else 0 if x in ("vab", "acc") else x for x in s["args"]] + [0, 0]
            lines += [f"fx call {n} {s['fn']} t={s['at']} a0={a[0]:#x} a1={a[1]:#x} a2={a[2]:#x}",
                      f"fx ret {n} {s['fn']} t={s['at']} v0=0x0 s=0"]
        o = next(s["at"] for s in f["steps"] if s["fn"] == "SsSeqOpen")
        c = next((s["at"] for s in f["steps"] if s["fn"] == "SsSeqClose"), end)
        c += c % 2                                          # an odd `at` runs at the next game VSync
        lines += [f"fx eos {n} t=0 v0=1", f"fx key {n} on 0x000001 t=2 frame=0 main=0"]
        if eos_t < c:
            lines.append(f"fx eos {n} t={eos_t} v0=0")
        ks = f["poll"].get("ks")
        if ks:
            lines.append(f"fx ks {n} t=2 voice=0 v=1 envx=0x7fff")
        for t in range(0, end, 2):
            e, k = int(f["poll"].get("eos", False) and o <= t < c), int(bool(ks) and t >= 2)
            if e or k:
                lines.append(f"fx poll {n} t={t} eos={e} ks=0x{k:06x}")
        w = f.get("suppress")
        for t in range(1, end + 1):
            sup = int(w is not None and w["from"] < t <= w["from"] + w["n"])
            lines.append(f"fx tick {n} t={t} tbyt={1 - sup} half=0 trap={1 - sup} suppressed={sup}")
        lines.append(f"fx end {n} t={end}")
    lines += ["region foreign_writes=0 seq_intact=1 slots_intact=1", f"done errors=0 fixtures={len(fixtures)} calls=0"]
    return "\n".join(lines) + "\n"


PLAN = rf.fixtures()[0]


def plan_problems(edit):
    return rf.fixture_problems(rf.parse_fixture_log(edit(plan_log(PLAN))), PLAN)


def drop(pattern):
    """An edit that removes the log lines matching the regex `pattern`."""
    return lambda t: "".join(ln for ln in t.splitlines(True) if not re.match(pattern, ln))


def shift_window(text, k):
    """Move d_tick's suppressed window k vblanks later (earlier for k < 0), its length kept."""
    def line(t):
        sup = int(8 + 1 + k <= t <= 8 + 10 + k)
        return f"fx tick d_tick t={t} tbyt={1 - sup} half=0 trap={1 - sup} suppressed={sup}"
    return re.sub(r"fx tick d_tick t=(\d+) .*", lambda m: line(int(m.group(1))), text)


def test_a_log_measured_as_planned_has_no_problem():
    assert plan_problems(lambda t: t) == []
    assert rf.fixture_problems(rf.parse_fixture_log(FLOG), NAMES) == []       # bare names: the structural checks only


@pytest.mark.parametrize("edit,problem", [
    (drop(r"fx (call|ret) b_pause SsSeqPlay t=8 "),
     "b_pause: calls SsSeqOpen SsSeqPlay SsSeqPlay SsSeqClose, planned SsSeqOpen SsSeqPlay SsSeqPlay SsSeqPlay SsSeqClose"),
    (drop(r"fx (call|ret) b_close "), "b_close: calls none, planned SsSeqOpen SsSeqPlay SsSeqClose"),
    (lambda t: t.replace("fx call b_close SsSeqClose t=8 ", "fx call b_close SsSeqClose t=11 ")
                .replace("fx ret b_close SsSeqClose t=8 ", "fx ret b_close SsSeqClose t=11 "),
     "b_close: SsSeqClose (step 2) at t=11, planned t=8"),
    (lambda t: t.replace("fx call a_rep2 SsSeqPlay t=0 a0=0x0 a1=0x1 a2=0x2", "fx call a_rep2 SsSeqPlay t=0 a0=0x0 a1=0x1 a2=0x1"),
     "a_rep2: SsSeqPlay (step 1) a2=1, planned 2"),
    (lambda t: t.replace("fx ret a_rep0 SsSeqPlay t=0 ", "fx ret a_rep0 SsSeqPlay t=1 "),
     "a_rep0: return 1 is SsSeqPlay at t=1, the call SsSeqPlay at t=0"),
    (drop(r"fx eos a_rep1 "), "a_rep1: no SsIsEos sample"),
    (drop(r"fx eos a_rep1 t=0 "), "a_rep1: the first SsIsEos sample at t=60, the first poll at t=0"),
    (drop(r"fx poll a_rep1 t=(40|42) "),            # unchanged samples write no line; a missing poll line is a gap
     "a_rep1: SsIsEos not polled for t=39..43 (planned every game frame from t=0 to the close at t=89)"),
    (lambda t: t.replace("fx poll a_rep1 t=0 eos=1", "fx poll a_rep1 t=0 eos=0"),
     "a_rep1: SsIsEos sample(s) at t=0 with no poll line"),
    (lambda t: re.sub(r"(fx poll c_ks t=(30|32|34) eos=1) ks=0x000001", r"\1 ks=0x000000", t),   # SsIsEos polled, voice 0 not
     "c_ks: voice 0 key status not polled for t=29..35 (planned every game frame from its key-on at t=2 to the end at t=92)"),
    (drop(r"fx ks c_ks "), "c_ks: no key status sample"),
    (drop(r"fx key c_ks "), "c_ks: no key-on to sample the key status of"),
    (drop(r"fx tick a_rep1 t=40 "), "a_rep1: tick observations do not cover t=1..92 once each (91 line(s))"),
    (lambda t: t.replace("fx tick a_rep1 t=5 tbyt=1 half=0 trap=1 suppressed=0", "fx tick a_rep1 t=5 tbyt=0 half=0 trap=0 suppressed=1"),
     "a_rep1: 1 suppressed tick(s), none planned"),
    (drop(r"fx tick d_tick .*suppressed=1"), "d_tick: no suppressed tick observed, 10 planned from t=8"),
    (lambda t: t.replace("fx tick d_tick t=18 tbyt=0 half=0 trap=0 suppressed=1", "fx tick d_tick t=18 tbyt=1 half=0 trap=1 suppressed=0"),
     "d_tick: suppressed ticks at t=9..17 (9), planned t=9..18 (10 vblanks from t=8, each logged 1 vblank later)"),
    (lambda t: shift_window(t, 1), "d_tick: suppressed ticks at t=10..19 (10), planned t=9..18 (10 vblanks from t=8, each logged 1 vblank later)"),     # the right length, late
    (lambda t: shift_window(t, -1), "d_tick: suppressed ticks at t=8..17 (10), planned t=9..18 (10 vblanks from t=8, each logged 1 vblank later)"),     # early: the offset unread
    (lambda t: t.replace("fx tick d_tick t=12 tbyt=0 half=0 trap=0 suppressed=1", "fx tick d_tick t=12 tbyt=1 half=0 trap=0 suppressed=1"),
     "d_tick: the tick ran on a suppressed vblank"),
    (lambda t: "".join(ln.replace("tbyt=1", "tbyt=0") if ln.startswith("fx tick d_tick") else ln for ln in t.splitlines(True)),
     "d_tick: no tick observed on both sides of the suppressed window"),
])
def test_plan_problems(edit, problem):
    assert problem in plan_problems(edit)


def test_plan_checks_wait_for_a_complete_fixture():
    probs = plan_problems(lambda t: t.replace("fx end b_close t=62\n", "fx incomplete b_close t=5 reason=dead\n"))
    assert [p for p in probs if p.startswith("b_close")] == ["b_close: incomplete at t=5: dead"]


# --- summaries and comparison ----------------------------------------------------------------------------------------------

def test_tick_runs_merge_consecutive_equal_vblanks():
    t = lambda i, x=1, h=0, tr=1, s=0: {"t": i, "tbyt": x, "half": h, "trap": tr, "suppressed": s}  # noqa: E731
    assert rf.tick_runs([]) == []
    assert rf.tick_runs([t(1), t(2), t(3), t(4, 0, 0, 0, 1), t(5, 0, 0, 0, 1), t(7, 0, 0, 0, 1), t(8)]) == [
        [1, 3, 1, 0, 1, 0], [4, 5, 0, 0, 0, 1], [7, 7, 0, 0, 0, 1], [8, 8, 1, 0, 1, 0]]


def test_summarize():
    s = rf.summarize(rf.parse_fixture_log(FLOG)["fixtures"]["a_rep1"])
    assert s["calls"][0] == ["SsSeqOpen", 0, 0x800D8500, 0, None] and s["calls"][1] == ["SsSeqPlay", 0, 0, 1, 1]
    assert s["rets"][2] == ["SsSeqClose", 90, -1]        # v0 read as a signed short
    assert s["keys"] == [["on", "0x000001", 2, 0], ["off", "0x000001", 16, 0]]
    assert s["eos"] == [[0, 1], [60, 0]] and s["ks"] == [[4, 0, 1, "0x7fff"]]
    assert s["ticks"] == [[1, 2, 1, 0, 1, 0], [3, 3, 0, 0, 0, 1]]
    assert (s["end"], s["incomplete"], s["dropped"]) == (92, None, None)
    assert json.loads(json.dumps(s)) == s


def test_compare_ignores_absolute_frames_and_reports_differences():
    log = rf.parse_fixture_log(FLOG)
    one = {k: rf.summarize(v) for k, v in log["fixtures"].items()}
    shifted = rf.parse_fixture_log(FLOG.replace("frame=2317", "frame=2401").replace("frame=2319", "frame=2403"))
    assert rf.compare([one, {k: rf.summarize(v) for k, v in shifted["fixtures"].items()}]) == []
    assert rf.compare([]) == [] and rf.compare([one]) == []
    late = rf.parse_fixture_log(FLOG.replace("fx eos a_rep1 t=60 v0=0", "fx eos a_rep1 t=62 v0=0"))
    diffs = rf.compare([one, {k: rf.summarize(v) for k, v in late["fixtures"].items()}])
    assert [(a, b) for a, b, _ in diffs] == [("a_rep1", "eos")] and "run 2" in diffs[0][2]
    fewer = dict(one)
    del fewer["b_close"]
    assert rf.compare([one, fewer]) == [("b_close", "present", "run 1 has it, run 2 lacks it")]
    assert rf.compare([fewer, one]) == [("b_close", "present", "run 1 lacks it, run 2 has it")]


def test_figures_text():
    log = rf.parse_fixture_log(FLOG)
    text = rf.figures(log, {k: rf.summarize(v) for k, v in log["fixtures"].items()})
    assert text.startswith("vab id=0 prog=0 note=60 tones=4\n")
    assert "drop b_stop: SsSeqStop_not_linked_in_the_EXE" in text and "[a_rep1] end=92" in text
    assert "SsSeqClose@90=-1" in text and "eos:  t=0:1, t=60:0" in text and "t=4 v0=1 envx=0x7fff" in text


# --- the plan --------------------------------------------------------------------------------------------------------------

def symbols(skip=()):
    names = [*rf.REQUIRED, "SsSeqCalledTbyT", "_SsSeqCalledTbyT_1per2", "_SsTrapIntrVSync", "SsInit"]
    return [(n, 0x80070000 + 0x40 * i, 0x20, "func") for i, n in enumerate(names) if n not in skip]


def test_resolve():
    addr = rf.resolve(symbols() + [("SsSeqOpen", 0x80001234, 4, "func")])
    assert addr["SsSeqOpen"] == 0x80070000 + 0x40 * rf.REQUIRED.index("SsSeqOpen")     # the first row wins
    assert "SsInit" not in addr and "SsSeqStop" not in addr
    with pytest.raises(rf.SetupError, match="not in the ELF: SsIsEos, _gp"):
        rf.resolve(symbols(skip=("SsIsEos", "_gp")))


def test_build_plan():
    addr = rf.resolve(symbols())
    plan = rf.build_plan(addr)
    names = [f["name"] for f in plan["fixtures"]]
    assert names == ["a_rep1", "a_rep2", "a_rep0", "b_pause", "b_close", "c_ks", "d_tick"]
    assert plan["drops"] == [("b_stop", "SsSeqStop_not_linked_in_the_EXE")]
    assert plan["seq_addr"] == rf.DEFAULT_SCRATCH + rf.SEQ_OFFSET and plan["seq_len"] == 39
    assert bytes.fromhex(plan["seq_hex"])[:4] == b"pQES"
    assert plan["offsets"] == {"program": [17], "note": [20, 24, 28, 32]}
    assert "_gp" not in plan["addr"] and plan["main_gp"] == addr["_gp"]
    assert addr["SsIsEos"] in plan["slot_fns"] and addr["SpuGetKeyStatus"] in plan["slot_fns"]
    assert plan["slot_fns"] == sorted(set(plan["slot_fns"]))
    assert addr["SpuGetKeyStatus"] in plan["watched"] and plan["names"][addr["SsSeqPlay"]] == "SsSeqPlay"
    tick = [f for f in plan["fixtures"] if f["name"] == "d_tick"][0]
    assert tick["suppress"] == {"from": 8, "n": 10}
    assert [f for f in rf.build_plan(addr, suppress=(4, 6))["fixtures"] if f["name"] == "d_tick"][0]["suppress"] == {"from": 4, "n": 6}


def test_build_plan_drops_d_tick_without_the_tick_function():
    plan = rf.build_plan(rf.resolve(symbols(skip=("SsSeqCalledTbyT",))))
    assert "d_tick" not in [f["name"] for f in plan["fixtures"]]
    assert ("d_tick", "SsSeqCalledTbyT_not_linked_in_the_EXE") in plan["drops"]


@pytest.mark.parametrize("scratch", [0x800D8404, 0x8000F000, rf.RAM_END - 0x100])
def test_build_plan_refuses_a_bad_scratch(scratch):
    with pytest.raises(rf.SetupError, match="16-byte aligned"):
        rf.build_plan(rf.resolve(symbols()), scratch=scratch)


def test_build_plan_refuses_an_oversized_seq():
    with pytest.raises(rf.SetupError, match="the region holds 256"):
        rf.build_plan(rf.resolve(symbols()), seq=rf.seq_build.build_fixture_seq(notes=60))


def test_lua_plan():
    plan = rf.build_plan(rf.resolve(symbols()))
    text = rf.lua_plan(plan)
    assert text.startswith("-- generated by tools/pc/redux_libsnd_fixtures.py; probe-only plan, never committed\nreturn ")
    assert "seq_len" not in text and "seq_len" in plan       # dropped from the Lua side only
    assert f"[{rf._lua(plan['watched'][0])}] = true" in text
    assert rf._lua(True) == "true" and rf._lua(7) == "7" and rf._lua(0x10000) == "0x10000"
    assert rf._lua("SsSeqOpen") == '"SsSeqOpen"' and rf._lua([1, 2]) == "{1, 2}"


@pytest.mark.parametrize("v,msg", [("a b", "not a plain Lua string"), ('x"..os.exit()', "not a plain Lua string"),
                                   ({"bad key": 1}, "not a Lua key"), (1.5, "no Lua form for"), (None, "no Lua form for")])
def test_lua_refuses(v, msg):
    with pytest.raises(ValueError, match=msg):
        rf._lua(v)


# --- the runner (Redux mocked) ---------------------------------------------------------------------------------------------

@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("MML.cue", "main.elf"):
        (build / "us" / name).write_bytes(b"x")
    monkeypatch.setattr(rl, "BUILD", build)
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: symbols())
    return dict(build=build, out=build / "pc" / "libsnd-fixtures",
                args=["--cue", str(build / "us" / "MML.cue"), "--elf", str(build / "us" / "main.elf"),
                      "--out", str(build / "pc" / "libsnd-fixtures")])


ALL = ["a_rep1", "a_rep2", "a_rep0", "b_pause", "b_close", "c_ks", "d_tick"]


def full_log(eos_t=60):
    """A clean fixture log for every fixture of the default plan."""
    return plan_log(rf.build_plan(rf.resolve(symbols()))["fixtures"], eos_t)


class FakeRun:
    def __init__(self, logs, ok=True, probe=PROBE_LOG):
        self.logs, self.ok, self.probe, self.calls = list(logs), ok, probe, []

    def __call__(self, cue, elf, frames, timeout, out, redux, extra_env=None, **kw):
        self.calls.append(dict(out=Path(out), env=dict(extra_env or {})))
        text = self.logs.pop(0)
        if text is not None:
            Path(extra_env["MML_LIBSND_FIXTURE_LOG"]).write_text(text)
        return self.ok, "smoke PASS" if self.ok else "smoke FAIL state=TITLE", self.probe, None


def run_main(world, monkeypatch, capsys, fake, *extra):
    monkeypatch.setattr(rl, "run", fake)
    rc = rf.main([*world["args"], *extra])
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_two_agreeing_runs_exit_0(world, monkeypatch, capsys):
    fake = FakeRun([full_log(), full_log()])
    rc, out, err = run_main(world, monkeypatch, capsys, fake)
    assert rc == 0, err
    assert "2 run(s), agree" in out
    assert [c["out"] for c in fake.calls] == [world["out"] / "run1", world["out"] / "run2"]
    env = fake.calls[0]["env"]
    assert set(env) == {*rl.FIXTURE_ENV, "MML_SMOKE_MENU_DWELL"} and env["MML_SMOKE_MENU_DWELL"] == "2400"
    assert env["MML_LIBSND_FIXTURE"] == str(rf.FIXTURE_LUA)
    run1 = world["out"] / "run1"
    assert (run1 / "plan.lua").read_text().startswith("-- generated") and (run1 / "fixture.seq").read_bytes()[:4] == b"pQES"
    doc = json.loads((world["out"] / "summary.json").read_text())
    assert doc["probe_only"] is True and doc["agree"] is True and doc["problems"] == [] and doc["runs"] == 2
    assert sorted(doc["fixtures"]) == sorted(ALL) and doc["seq_bytes"] == 39
    assert "runs=2 agree=yes" in (world["out"] / "figures.txt").read_text()
    for p in world["build"].rglob("*"):         # everything it wrote is under build/
        assert world["build"] in p.parents


def test_disagreeing_runs_exit_1_and_name_the_field(world, monkeypatch, capsys):
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun([full_log(60), full_log(61)]))
    assert rc == 1 and "6 difference(s)" in out           # b_close closes at t=8, before the t=60/61 sample
    doc = json.loads((world["out"] / "summary.json").read_text())
    assert doc["agree"] is False
    assert {tuple(d[:2]) for d in doc["differences"]} == {(n, "eos") for n in ALL if n != "b_close"}
    assert "runs=2 agree=no" in (world["out"] / "figures.txt").read_text()


def test_a_missing_fixture_log_exits_1_before_any_summary(world, monkeypatch, capsys):
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun([full_log(), None]))
    assert rc == 1 and "run 2: no fixture log was written" in err
    assert not (world["out"] / "summary.json").exists() and not (world["out"] / "figures.txt").exists()


def test_a_bad_fixture_log_and_a_failed_smoke_exit_1(world, monkeypatch, capsys):
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun(["bogus\n"], ok=False), "--runs", "1")
    assert rc == 1 and "run 1: fixture log: line 1: unknown line kind bogus" in err and "smoke FAIL" in err


def test_problems_in_agreeing_runs_still_exit_1(world, monkeypatch, capsys):
    cut = full_log().replace("done errors=0", "done errors=2")
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun([cut, cut]))
    assert rc == 1 and "2 run(s), agree" in out and "the done line counts 2 error(s)" in err
    assert json.loads((world["out"] / "summary.json").read_text())["agree"] is True


@pytest.mark.parametrize("edit,problem", [
    (drop(r"fx (call|ret) b_pause SsSeqPlay t=8 "), "b_pause: calls SsSeqOpen SsSeqPlay SsSeqPlay SsSeqClose"),   # a planned play
    (drop(r"fx (eos|ks) "), "a_rep1: no SsIsEos sample"),                                                          # every status sample
    (drop(r"fx tick d_tick .*suppressed=1"), "d_tick: no suppressed tick observed"),                              # the suppressed ticks
    (lambda t: shift_window(t, 10), "d_tick: suppressed ticks at t=19..28 (10), planned t=9..18"),       # the window shifted
    (lambda t: re.sub(r"fx poll \S+ t=([6-9]|\d\d+) .*\n", "", t),     # the initial samples kept, later polling gone
     "a_rep1: SsIsEos not polled for t=5..88"),
    (lambda t: re.sub(r"(fx poll c_ks t=(\d\d+) eos=\d) ks=0x000001", r"\1 ks=0x000000", t),   # voice 0 polled until t=8 only
     "c_ks: voice 0 key status not polled for t=9..91"),
])
def test_a_measurement_missing_from_both_runs_exits_1(world, monkeypatch, capsys, edit, problem):
    cut = edit(full_log())
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun([cut, cut]))
    assert rc == 1 and "2 run(s), agree" in out and problem in err
    doc = json.loads((world["out"] / "summary.json").read_text())
    assert doc["agree"] is True and any(problem in p for p in doc["problems"])


def test_a_bad_probe_log_is_a_problem(world, monkeypatch, capsys):
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun([full_log()], probe="nonsense\n"), "--runs", "1")
    assert rc == 1 and "run 1: probe" in err


@pytest.mark.parametrize("extra,msg", [
    (["--runs", "0"], "--runs must be 1..4"), (["--runs", "5"], "--runs must be 1..4"),
    (["--dwell", "599"], "--dwell below 600"), (["--scratch", "800d8404"], "16-byte aligned"),
])
def test_setup_errors_exit_2_before_redux(world, monkeypatch, capsys, extra, msg):
    fake = FakeRun([])
    rc, out, err = run_main(world, monkeypatch, capsys, fake, *extra)
    assert rc == 2 and msg in err and fake.calls == []


def test_outputs_outside_build_and_missing_symbols_exit_2(world, monkeypatch, capsys, tmp_path):
    fake = FakeRun([])
    rc, out, err = run_main(world, monkeypatch, capsys, fake, "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and fake.calls == [] and not (tmp_path / "elsewhere").exists()
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: symbols(skip=("SsSeqPlay",)))
    rc, out, err = run_main(world, monkeypatch, capsys, fake)
    assert rc == 2 and "not in the ELF: SsSeqPlay" in err and fake.calls == []


def test_a_missing_fixture_script_exits_2(world, monkeypatch, capsys, tmp_path):
    monkeypatch.setattr(rf, "FIXTURE_LUA", tmp_path / "nope.lua")
    rc, out, err = run_main(world, monkeypatch, capsys, FakeRun([]))
    assert rc == 2 and "no fixture script" in err


def test_a_signal_exits_128_plus(world, monkeypatch, capsys):
    def stop(*a, **kw):
        raise smoke.Terminated(15)
    rc, out, err = run_main(world, monkeypatch, capsys, stop)
    assert rc == 143


def test_parse_alloc_and_adsr():
    t = rf.TICKS_PER_T
    assert rf.parse_alloc("0@1:60+4, 2@0:62+1") == [(0, 1, 60, 4 * t, 100), (2 * t, 0, 62, t, 100)]
    assert rf.parse_adsr("1:280f:1FCC,2:00ff") == [{"prog": 1, "a1": 0x280F, "a2": 0x1FCC}, {"prog": 2, "a1": 0xFF}]
    for bad in ("0@1:60", "x@1:60+1", "0@1:60+1,"):
        with pytest.raises(rf.SetupError):
            rf.parse_alloc(bad)
    for bad in ("128:280f", "1:12345", "1"):
        with pytest.raises(rf.SetupError):
            rf.parse_adsr(bad)


def test_parse_tone():
    assert rf.parse_tone("1:66:57, 2:60:0") == [{"prog": 1, "center": 66, "fine": 57}, {"prog": 2, "center": 60, "fine": 0}]
    for bad in ("1:128:0", "1:60", "1:60:-1", "1:60:0,"):
        with pytest.raises(rf.SetupError):
            rf.parse_tone(bad)
    with pytest.raises(rf.SetupError, match="--tone needs --alloc"):
        rf.build_plan(0x80100000, tone=[{"prog": 1, "center": 60, "fine": 0}])


# --- D9 R2 (tools/pc/libsnd_r2.py) -----------------------------------------------------------------------------------------

def r2_symbols(skip=()):
    return symbols() + [(n, 0x80074000 + 0x40 * i, 0x20, "func") for i, n in enumerate(rf.libsnd_r2.FUNCTIONS) if n not in skip]


def test_r2_plan_is_the_batch_on_the_alloc_vab_with_its_own_slot_layout():
    plan = rf.build_plan(rf.resolve(r2_symbols()), r2=[])
    names = [f["name"] for f in plan["fixtures"]]
    assert names[0] == "r2_ks" and names[-1] == "r2_vol" and len(names) == len(set(names)) == 21
    assert plan["drops"] == [] and plan["vab_shape"] == rf.ALLOC_VAB and plan["dump"] == [1, 2]
    assert plan["stub_offset"] == rf.R2_STUB_OFFSET and plan["seq_addr"] == rf.DEFAULT_SCRATCH + rf.R2_SEQ_OFFSET
    assert plan["seq_room"] == rf.REGION - rf.R2_SEQ_OFFSET and plan["offsets"] == {"program": [], "note": []}
    assert 16 * (len(plan["slot_fns"]) + 1) <= plan["stub_offset"]
    for f in plan["fixtures"]:
        assert len(f.get("seq_hex", "")) // 2 <= plan["seq_room"], f["name"]
        assert all(p["width"] in (1, 2) and p["area"] in ("tone", "prog", "bank") for p in f["pokes"]), f["name"]
    text = rf.lua_plan(plan)
    assert "stub_offset = 272" in text and "dump = {1, 2}" in text


def test_r2_plan_drops_a_fixture_whose_function_is_not_linked_and_names_only_known_fixtures():
    plan = rf.build_plan(rf.resolve(r2_symbols(skip=("SsSetMono",))), r2=[])
    assert ("r2_mono", "not_linked_SsSetMono") in plan["drops"] and "r2_mono" not in [f["name"] for f in plan["fixtures"]]
    assert [f["name"] for f in rf.build_plan(rf.resolve(r2_symbols()), r2=["r2_vol", "r2_ks"])["fixtures"]] == ["r2_ks", "r2_vol"]
    with pytest.raises(rf.SetupError, match="unknown R2 fixture"):
        rf.build_plan(rf.resolve(r2_symbols()), r2=["r2_nope"])
    with pytest.raises(rf.SetupError, match="--r2 runs alone"):
        rf.build_plan(rf.resolve(r2_symbols()), r2=[], alloc=[(0, 0, 60)])


def test_r2_fixture_seqs_hold_their_events_in_vblanks():
    fx = {f["name"]: f for f in rf.libsnd_r2.fixtures()}
    seq = rf.seq_build.parse(bytes.fromhex(fx["r2_bend"]["seq_hex"]))
    bends = [e for e in seq.events if e.kind == "bend"]
    assert bends[0].a == 0x0000 and bends[-1].a == 0x2000 and len(bends) == 14
    assert fx["r2_hold"]["steps"][0] == {"at": 0, "fn": "SsUtKeyOnV", "args": [0, "vab", 1, 0, 60, 0, 127, 127]}
    assert [s["at"] for s in fx["r2_vol"]["steps"]] == sorted(s["at"] for s in fx["r2_vol"]["steps"])


R2LOG = """\
fixture 1 probe-only
env sp=0x801ffe00 region=0x800d8400 zero=1
vab id=0 head=0x8014b000 prog=0 tones=16 min=60 max=60 note=60
vabbank mvol=100 pan=64
vabprog p=1 tones=16 vol=127 pan=64
vabtone p=1 t=0 pri=0 mode=0 vol=16 pan=64 center=78 fine=57 min=60 max=60 pbmin=0 pbmax=0 adsr1=0x80ff adsr2=0x1fc0
poke slots addr=0x800d8400 n=256 fns=16
start r2_x frame=2317
poke field addr=0x8014b822 n=1 fx=r2_x area=tone prog=1 tone=0 off=2 old=16 new=127
fx call r2_x SsUtKeyOnV t=0 tk=0 a0=0 a1=0 a2=1 a3=0 a4=60 a5=0 a6=127 a7=127
fx ret r2_x SsUtKeyOnV t=0 v0=0x0 s=0
fx call r2_x SsSetMVol t=0 tk=0 a0=64 a1=127
fx reg r2_x t=0 tk=0 addr=0x1f801d80 old=0x3fff new=0x2040 by=SsSetMVol
fx ret r2_x SsSetMVol t=0 v0=0x0 s=0
fx reg r2_x t=1 tk=16 addr=0x1f801c00 old=? new=0x0659 by=-
fx voice r2_x t=1 tk=16 v=0 vl=0x659 vr=0x659 pitch=0x5cd addr=0x13d4 adsr1=? adsr2=?
fx key r2_x on 0x000001 t=1 frame=2318 main=0
restore field fx=r2_x n=1
fx end r2_x t=4
region foreign_writes=0 seq_intact=1 slots_intact=1
done errors=0 fixtures=1 calls=2
"""


def test_r2_log_lines_parse_summarize_and_print():
    log = rf.parse_fixture_log(R2LOG)
    assert [d["what"] for d in log["vabdump"]] == ["vabbank", "vabprog", "vabtone"]
    assert log["vabdump"][2]["center"] == 78 and log["vabdump"][2]["adsr2"] == 0x1FC0
    f = log["fixtures"]["r2_x"]
    assert f["regs"][0] == {"t": 0, "tk": 0, "addr": 0x1F801D80, "old": 0x3FFF, "new": 0x2040, "by": "SsSetMVol"}
    assert f["regs"][1]["old"] is None and f["voices"][0]["adsr1"] is None and f["voices"][0]["pitch"] == 0x5CD
    s = rf.summarize(f)
    assert s["calls"][0] == ["SsUtKeyOnV", 0, 0, 0, 1, 0, 60, 0, 127, 127]
    assert s["regs"][0] == [0, 0, "0x1f801d80", "0x3fff", "0x2040", "SsSetMVol"]
    assert s["voices"] == [[1, 16, 0, "0x659", "0x659", "0x5cd", "0x13d4", None, None]]
    text = rf.figures(log, {"r2_x": s})
    assert "vabtone p=1 t=0 pri=0" in text and "voice: t=1 tk=16 v0 vl=0x659" in text
    assert "reg: t=0 tk=0 0x1f801d80 0x3fff->0x2040 by=SsSetMVol" in text
