"""tools/pc/redux_libsnd.py and redux/libsnd_probe.lua without Redux: the log format and its parser, its validation, the analysis (the
counts per state, the VAB transfers against the sizes the header implies, the head-read runs), the symbol hand-over to the Lua side,
the JSON file, the rule that outputs stay under build/, the runner with Redux mocked (smoke.run_group), and static checks of the Lua
file."""
import errno
import hashlib
import io
import json
import os
import re
import sys
import wave
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import pressscript  # noqa: E402
import redux_frame  # noqa: E402
import redux_libsnd as rl  # noqa: E402
import smoke  # noqa: E402

LOGO = "LOGO/win=0x80010160/gs=0"
LIVE = "LIVE/win=0x13/gs=0"


def call(seq, phase, fn, a=(0, 0, 0, 0), ra=0x80015000, side="game"):
    return (f"call {seq} {phase} {fn} a0=0x{a[0]:08x} a1=0x{a[1]:08x} a2=0x{a[2]:08x} a3=0x{a[3]:08x} ra=0x{ra:08x} from={side}\n")


def ret(seq, v0):
    return f"ret {seq} v0=0x{v0 & 0xFFFFFFFF:08x}\n"


# one bank: id 3, 2 programs, 2 VAGs of 0x1000 bytes each (the transfer takes 4 calls of 0x800), a head of 0xE20 bytes
HEAD = 0x80118000
LOG = (
    "libsnd 1\n"
    + call(1, LOGO, "SsInit", (16, 0x80090000, 0, 0x2000)) + ret(1, 60)
    + call(2, LOGO, "SpuSetKey", (0, 0xFFFFFF, 0, 0x200), side="lib", ra=0x80068500) + ret(2, 0)
    + call(3, LOGO, "SsSetReservedVoice", (0xF, 0, 0, 0)) + ret(3, 15)
    + call(4, LOGO, "SsVabOpenHeadSticky", (HEAD, 3, 0x28000, 0x7F)) + ret(4, 3)
    + "vab 4 id=3 head=0x80118000 form=1 ver=7 fsize=11808 ps=2 ts=16 vs=2 vagtab=0xc20 vagsum8=8192 vagn=2 hsize=3616 "
      "changed=100 ranges=0x28-0x2f,0x38-0x3f\n"
    + call(5, LOGO, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0)) + ret(5, -2)
    + call(6, LOGO, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0)) + ret(6, -2)
    + call(7, LOGO, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0)) + ret(7, -2)
    + call(8, LOGO, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0)) + ret(8, 3)
    + call(9, LIVE, "SpuGetKeyStatus", (0x20000, 0, 0, 0)) + ret(9, 1)
    + "headread LIVE/win=0x13/gs=0 id=3 from=game off=0x862 w=2 n=5\n"
    + "headread LIVE/win=0x13/gs=0 id=3 from=game off=0x864 w=2 n=1\n"
    + "headread LIVE/win=0x13/gs=0 id=3 from=lib off=0x0 w=4 n=2\n"
    + f"phase {LOGO} frames=10\n"
    + f"phase {LIVE} frames=450\n"
    + "end errors=0 calls=9 rets=9\n"
)
BODY = LOG.rsplit("end errors=", 1)[0]


def test_parse_log_calls_returns_vabs_reads_and_frames():
    log = rl.parse_log(LOG)
    assert log["version"] == 1 and len(log["calls"]) == 9
    c = log["calls"][0]
    assert (c["seq"], c["state"], c["fn"], c["args"], c["from"], c["v0"]) == (1, "LOGO", "SsInit", [16, 0x80090000, 0, 0x2000], "game", 60)
    assert log["calls"][1]["from"] == "lib" and log["calls"][2]["v0"] == 15
    assert log["calls"][4]["v0"] == 0xFFFFFFFE
    v, = log["vabs"]
    assert v["seq"] == 4 and v["id"] == 3 and v["head"] == HEAD and v["form_ok"] and v["ps"] == 2 and v["vagtab"] == 0xC20
    assert v["vagsum8"] == 8192 and v["ranges"] == [(0x28, 0x2F), (0x38, 0x3F)]
    assert log["reads"][0] == {"phase": LIVE, "id": 3, "from": "game", "off": 0x862, "w": 2, "n": 5}
    assert log["frames"] == {LOGO: 10, LIVE: 450} and log["end"] == {"errors": 0, "calls": 9, "rets": 9} and not log["after_end"]


def test_a_vab_line_without_changed_bytes_has_no_ranges():
    text = LOG.replace("changed=100 ranges=0x28-0x2f,0x38-0x3f", "changed=0 ranges=-")
    assert rl.parse_log(text)["vabs"][0]["ranges"] == []


@pytest.mark.parametrize("text, what", [
    ("", "no `libsnd 1`"),
    ("libsnd 3\n", "no `libsnd 1`"),
    ("libsnd 1\nbogus\n", "line 2"),
    ("libsnd 1\n" + call(1, LOGO, "SsInit") + call(1, LOGO, "SsInit"), "call 1 logged twice"),
    ("libsnd 1\nret 5 v0=0x00000000\n", "ret for call 5, which was not logged"),
    ("libsnd 1\n" + call(1, LOGO, "SsInit") + ret(1, 0) + ret(1, 0), "returned twice"),
    ("libsnd 1\n" + call(1, LOGO, "SsInit") + "vab 1 id=0 head=0x80118000 form=1 ver=7 fsize=1 ps=1 ts=1 vs=1 vagtab=0x820 vagsum8=1 "
     "vagn=1 hsize=1 changed=0 ranges=-\n", "not a SsVabOpenHeadSticky call"),
    ("libsnd 1\n" + call(1, LOGO, "SsInit").replace("from=game", "from=somewhere"), "not a libsnd line"),
])
def test_parse_log_refuses_what_it_does_not_know(text, what):
    with pytest.raises(ValueError, match=re.escape(what)):
        rl.parse_log(text)


def test_validate_log_accepts_a_finished_clean_log():
    assert rl.validate_log(rl.parse_log(LOG)) == []


@pytest.mark.parametrize("text, what", [
    (BODY, "no `end` line"),
    (LOG + "phase X/win=0x1/gs=0 frames=1\n", "lines after the `end` line"),
    (BODY + "error 1 handler error: boom\nend errors=1 calls=9 rets=9\n", "recorded 1 error(s): handler error: boom"),
    (BODY + "end errors=4 calls=9 rets=9\n", "recorded 4 error(s)"),
    (BODY + "end errors=0 calls=8 rets=9\n", "counts 8 call(s)"),
    (BODY + "end errors=0 calls=9 rets=8\n", "9 call(s)"),
    (LOG.replace(f"phase {LIVE} frames=450\n", ""), "no LIVE frame"),
    ("libsnd 1\n" + f"phase {LIVE} frames=3\nend errors=0 calls=0 rets=0\n", "no call was logged"),
    (LOG.replace("SsInit", "SsPlayBack"), "not watched: SsPlayBack"),
    (re.sub(r"vab 4 id=3.*\n", "", LOG), "without a `vab` line"),
    (LOG.replace(ret(8, 3), ""), "1 call(s) without a recorded return: #8 SsVabTransBodyPartly"),
    (LOG.replace(ret(1, 60), "").replace(ret(5, -2), ""), "2 call(s) without a recorded return: #1 SsInit, #5 SsVabTransBodyPartly"),
])
def test_validate_log_names_every_reason_a_log_is_not_a_measurement(text, what):
    log = rl.parse_log(text)
    assert any(what in p for p in rl.validate_log(log)), rl.validate_log(log)


def test_counts_group_by_state_and_function_with_signed_returns():
    c = rl.counts(rl.parse_log(LOG))
    assert list(c) == ["LOGO", "LIVE"]
    assert c["LOGO"]["SsVabTransBodyPartly"] == {"n": 4, "game": 4, "rets": {-2: 3, 3: 1}, "unreturned": 0}
    assert c["LOGO"]["SpuSetKey"]["game"] == 0 and c["LIVE"]["SpuGetKeyStatus"]["rets"] == {1: 1}


def test_an_unreturned_call_is_counted_as_such():
    log = rl.parse_log("libsnd 1\n" + call(1, LOGO, "SsStart"))
    assert rl.counts(log)["LOGO"]["SsStart"]["unreturned"] == 1


def test_transfers_count_calls_until_the_first_return_that_is_not_more():
    t, = rl.transfers(rl.parse_log(LOG))
    assert t["id"] == 3 and t["calls"] == 4 and t["final"] == 3 and t["done"] and t["sizes"] == [0x800] and t["first_buffer"] == 0x80119000


def test_transfers_of_two_ids_are_kept_apart_and_a_reopen_starts_again():
    text = ("libsnd 1\n"
            + call(1, LOGO, "SsVabOpenHeadSticky", (HEAD, 0, 0, 0)) + ret(1, 0)
            + call(2, LOGO, "SsVabOpenHeadSticky", (HEAD, 3, 0, 0)) + ret(2, 3)
            + call(3, LOGO, "SsVabTransBodyPartly", (0, 0x800, 3, 0)) + ret(3, -2)
            + call(4, LOGO, "SsVabTransBodyPartly", (0, 0x800, 0, 0)) + ret(4, 0)
            + call(5, LOGO, "SsVabTransBodyPartly", (0, 0x800, 3, 0)) + ret(5, 3)
            + call(6, LOGO, "SsVabOpenHeadSticky", (HEAD, 0, 0, 0)) + ret(6, 0)
            + call(7, LOGO, "SsVabTransBodyPartly", (0, 0x800, 0, 0)) + ret(7, -2))
    a, b, c = rl.transfers(rl.parse_log(text))
    assert (a["id"], a["calls"], a["final"]) == (0, 1, 0)
    assert (b["id"], b["calls"], b["final"]) == (3, 2, 3)
    assert (c["id"], c["calls"], c["final"], c["done"]) == (0, 1, None, False)


def test_implied_counts_are_ceil_of_the_body_over_0x800():
    vab = {"fsize": 3616 + 0x1001, "hsize": 3616, "vagsum8": 0x1001}
    assert rl.implied_counts(vab) == {"fsize_minus_head": 3, "vag_sum": 3}
    assert rl.implied_counts({"fsize": 3616, "hsize": 3616, "vagsum8": 0}) == {"fsize_minus_head": 0, "vag_sum": 0}
    assert rl.implied_counts({"fsize": 10, "hsize": 3616, "vagsum8": 0x800}) == {"fsize_minus_head": 0, "vag_sum": 1}


def test_head_read_runs_join_touching_loads_per_phase_and_side():
    runs = rl.head_read_runs(rl.parse_log(LOG)["reads"])
    assert runs[(LIVE, 3, "game")] == {"distinct": 2, "total": 6, "runs": [(0x862, 0x865, 6)]}
    assert runs[(LIVE, 3, "lib")]["runs"] == [(0, 3, 2)]
    gap = rl.head_read_runs([{"phase": LIVE, "id": 0, "from": "game", "off": 0x10, "w": 4, "n": 1},
                             {"phase": LIVE, "id": 0, "from": "game", "off": 0x20, "w": 2, "n": 3}])
    assert gap[(LIVE, 0, "game")]["runs"] == [(0x10, 0x13, 1), (0x20, 0x21, 3)]


def test_describe_prints_facts_without_ambiguous_return_formatting():
    text = rl.describe(rl.parse_log(LOG))
    assert "[LOGO] 10 vsync(s)" in text and "SsVabTransBodyPartly: n=4 g=4 ret: v0=-2 (x3) v0=3 (x1)" in text
    assert "SsSetReservedVoice: (0xf) -> 15 [LOGO, game]" in text
    assert "VAB id 3 head 0x80118000: open returned 3; fsize=11808 ps=2" in text
    assert "transfer: 4 SsVabTransBodyPartly call(s) of size(s) 0x800 until it returned 3" in text
    assert "fsize_minus_head=4* vag_sum=4*" in text
    assert "head reads [LIVE/win=0x13/gs=0] id 3 by game: 2 distinct load(s), 6 read(s): 0x862-0x865 x6" in text


def test_to_json_holds_the_sequence_and_the_analysis():
    d = rl.to_json(rl.parse_log(LOG))
    assert d["schema"] == 2 and len(d["calls"]) == 9 and d["calls"][4]["v0"] == 0xFFFFFFFE and d["calls"][0]["from"] == "game"
    assert d["vabs"][0]["id"] == 3 and d["transfers"][0]["calls"] == 4 and d["implied"] == {"4": {"fsize_minus_head": 4, "vag_sum": 4}}
    assert d["head_reads"][0]["runs"] and d["frames"][LIVE] == 450
    json.dumps(d)


# --- the symbol hand-over --------------------------------------------------------------------------------------------------------

def elf_world(skip=()):
    funcs = [(n, 0x80070000 + 0x40 * i, 0x30) for i, n in enumerate(rl.WATCHED + (rl.TICK_FN,)) if n not in skip]
    funcs += [("Game_run_frame_loop", 0x80011C90, 0x100), ("Psyq_lib", 0x80068000, 0x20), ("Psyq_lib2", 0x80068020, 0x20)]
    symbols = [("Game_stage", 0x800B0000, 4, "data"), ("_gp", 0x80097864, 0, "data")]
    # a game function (in a C unit) calls SsInit and SpuSetKey; a library function (not in tiers) calls SsStart
    calls = [(0x80011D00, funcs[0][1]), (0x80011D10, funcs[12][1]), (0x80068010, funcs[6][1])]
    return funcs, {"Game_run_frame_loop"}, calls, symbols


def test_probe_symbols_has_every_watched_function_the_return_sites_and_the_library_ranges():
    syms = rl.probe_symbols(*elf_world())
    assert set(syms["Funcs"]) == set(rl.WATCHED) and len(rl.WATCHED) == 36
    # the 24 of the first task, then the sequence calls and the sound set-up calls of the SEP path (task m7-sndsep)
    assert rl.WATCHED[24:] == ("SsSepOpen", "SsSepPlay", "SsSepClose", "SsSeqClose", "func_80070114", "_SsSndPlay_8007013c",
                               "SsIsEos", "SsSetMono", "func_80070634", "func_80070694", "SsSeqOpen", "SsSeqPlay")
    assert syms["Game_stage"] == 0x800B0000 and syms["Main_gp"] == 0x80097864
    assert (0x80011D00 + 8, "SsInit") in syms["Sites"] and (0x80011D10 + 8, "SpuSetKey") in syms["Sites"]
    # the library range holds the non-C functions (the 24 watched ones too) and touching ones are one range
    assert (0x80068000, 0x80068040) in syms["Lib"]
    assert all(lo < hi for lo, hi in syms["Lib"]) and syms["Lib"] == sorted(syms["Lib"])


def test_probe_symbols_reports_a_missing_function_or_symbol():
    with pytest.raises(rl.SetupError, match="SsStart"):
        rl.probe_symbols(*elf_world(skip=("SsStart",)))
    funcs, tiers, calls, symbols = elf_world()
    with pytest.raises(rl.SetupError, match="_gp"):
        rl.probe_symbols(funcs, tiers, calls, symbols[:1])


def test_merge_ranges_joins_touching_and_overlapping_ranges():
    assert rl.merge_ranges([(10, 20), (0, 5), (5, 8), (18, 30), (40, 41)]) == [(0, 8), (10, 30), (40, 41)]
    assert rl.merge_ranges([]) == []


def test_lua_text_is_a_chunk_with_the_numbers_of_the_elf():
    text = rl.lua_text(rl.probe_symbols(*elf_world()))
    assert text.startswith("-- generated") and "return {" in text and "Game_stage = 0x800B0000," in text and "Main_gp = 0x80097864," in text
    for name in rl.WATCHED:
        assert re.search(rf"^\s*{name} = 0x[0-9A-F]{{8}},$", text, re.M), name
    assert re.search(r'\{ addr = 0x80011D08, fn = "SsInit" \},', text) and re.search(r"\{ 0x[0-9A-F]{8}, 0x[0-9A-F]{8} \},", text)


def test_the_outputs_stay_under_build(tmp_path, monkeypatch):
    monkeypatch.setattr(rl, "BUILD", tmp_path / "build")
    (tmp_path / "build").mkdir()
    assert rl.under_build(tmp_path / "build" / "pc" / "libsnd", "--out") == (tmp_path / "build" / "pc" / "libsnd").resolve()
    for bad in (tmp_path, tmp_path / "build", tmp_path / "elsewhere", tmp_path / "build" / ".." / "x"):
        with pytest.raises(rl.SetupError, match="not under"):
            rl.under_build(bad, "--out")


# --- the runner and the CLI, with Redux mocked -------------------------------------------------------------------------------

class Fake:
    def __init__(self, log_text=LOG, result="PASS state=LIVE frames=450", returncode=0, timed_out=False, exception=None,
                 stdout=b"redux says hello\n", during=None, bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",),
                 frame_log=None, wav_bytes=None):
        self.bios_lines = list(bios_lines)
        self.frame_log = frame_log
        self.wav_bytes = wav_bytes
        self.log_text, self.result, self.returncode = log_text, result, returncode
        self.timed_out, self.exception = timed_out, exception
        self.stdout, self.during = stdout, during
        self.calls, self.logs = [], []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, env, timeout))
        self.logs.append(log)
        if log is not None:
            Path(log).write_bytes(self.stdout)      # what smoke.run_group does with its log argument
        if self.during:
            self.during()
        if self.log_text is not None:
            Path(env["MML_LIBSND_LOG"]).write_text(self.log_text)
        if self.frame_log is not None and "MML_FRAME_LOG" in env:
            Path(env["MML_FRAME_LOG"]).write_text(self.frame_log)       # the chained frame probe's log (scripted runs only)
        if self.wav_bytes is not None:
            Path(env["MML_REDUX_SPU_WAV"]).write_bytes(self.wav_bytes)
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
    monkeypatch.setattr(rl, "BUILD", build)
    monkeypatch.setattr(rl, "DEFAULT_OUT", build / "pc" / "libsnd")
    monkeypatch.setattr(rl, "SCRATCH_PARENT", build / "pc" / "libsnd-work")
    monkeypatch.setattr(rl, "universe", lambda elf: elf_world())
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
        rc = rl.main([*world["args"], *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_a_clean_run_exits_0_writes_the_log_and_the_json(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--frames", "300")
    assert rc == 0 and err == "" and "== libsnd: smoke PASS" in out and "9 calls, 1 VAB open(s)" in out
    (cmd, env, timeout), = fake.calls
    assert env["MML_SMOKE_LIVE_FRAMES"] == "300" and env["MML_SMOKE_PROBE"] == str(rl.PROBE) and timeout == 300.0
    assert "nice" in cmd and "-no-ui" in cmd and "-interpreter" in cmd
    d = world["build"] / "pc" / "libsnd"
    assert (d / "libsnd.log").read_text() == LOG
    assert json.loads((d / "libsnd.json").read_text())["transfers"][0]["calls"] == 4
    assert list((world["build"] / "pc" / "libsnd-work").glob("mml-libsnd-*")) == []


def test_the_bios_reaches_the_json_and_the_result_line(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(stdout=b"nothing about a BIOS\n"))       # no --log: read from the stream
    assert rc == 0 and "(BIOS SCPH-7001 (US) (502224b6))" in out, err
    assert json.loads((world["build"] / "pc" / "libsnd" / "libsnd.json").read_text())["bios"] == "SCPH-7001 (US) (502224b6)"


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios_lines=()))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert json.loads((world["build"] / "pc" / "libsnd" / "libsnd.json").read_text())["bios"] == "?"


def test_the_symbols_handed_to_lua_are_the_elfs(world, capsys):
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        seen["probe"] = Path(env["MML_LIBSND_SYMS"]).read_text()
        return Fake()(cmd, cwd, env, timeout, log=log)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and "SsVabOpenHeadSticky = 0x" in seen["probe"] and "Main_gp = 0x80097864," in seen["probe"]


def test_a_failed_smoke_is_exit_1_and_the_log_is_kept(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(result="FAIL stage reason=timeout", returncode=1))
    assert rc == 1 and "did not pass" in err
    assert (world["build"] / "pc" / "libsnd" / "libsnd.log").read_text() == LOG
    assert not (world["build"] / "pc" / "libsnd" / "libsnd.json").exists()


def test_a_timeout_and_a_cpu_exception_are_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(timed_out=True, returncode=-9, result=None))
    assert rc == 1 and "wall-clock timeout" in err
    rc, out, err = run_main(world, capsys, Fake(exception="Exception: AdEL", result=None))
    assert rc == 1 and "CPU exception" in err


def test_a_malformed_or_missing_log_is_exit_1(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text="libsnd 1\nnonsense\n"))
    assert rc == 1 and "malformed probe log" in err and "libsnd.log" in err
    rc, out, err = run_main(world, capsys, Fake(log_text=None))
    assert rc == 1 and "malformed probe log" in err


def test_an_incomplete_log_or_one_with_probe_errors_is_exit_1_and_writes_no_json(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(log_text=BODY))
    assert rc == 1 and "no `end` line" in err and not (world["build"] / "pc" / "libsnd" / "libsnd.json").exists()
    text = BODY + "error 1 handler error: libsnd_probe.lua:99: attempt to index a nil value\nend errors=7 calls=9 rets=9\n"
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "recorded 7 error(s)" in err and "attempt to index a nil value" in err
    assert (world["build"] / "pc" / "libsnd" / "libsnd.log").read_text() == text


def test_a_call_without_a_return_is_exit_1_even_when_the_end_counts_agree_and_writes_no_json(world, capsys):
    # one transfer return removed and the end marker lowered to match: internally consistent, yet incomplete evidence
    text = LOG.replace(ret(7, -2), "").replace("end errors=0 calls=9 rets=9", "end errors=0 calls=9 rets=8")
    assert rl.validate_log(rl.parse_log(text)) == ["1 call(s) without a recorded return: #7 SsVabTransBodyPartly"]
    rc, out, err = run_main(world, capsys, Fake(log_text=text))
    assert rc == 1 and "without a recorded return: #7 SsVabTransBodyPartly" in err and "libsnd.log" in err
    assert not (world["build"] / "pc" / "libsnd" / "libsnd.json").exists()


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


@pytest.mark.parametrize("name", ["libsnd.log", "libsnd.json"])
def test_a_final_output_that_is_a_symlink_is_refused_and_untouched(world, capsys, tmp_path, name):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    d = world["build"] / "pc" / "libsnd"
    d.mkdir(parents=True)
    (d / name).symlink_to(outside)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and outside.read_text() == "keep me"


def test_a_directory_where_an_output_goes_is_a_setup_error(world, capsys):
    (world["build"] / "pc" / "libsnd" / "libsnd.json").mkdir(parents=True)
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


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    def fake(cmd, cwd, env, timeout, log=None, **kw):
        raise smoke.Terminated(15)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 128 + 15 and "stopped by signal 15" in err
    assert list((world["build"] / "pc" / "libsnd-work").glob("mml-libsnd-*")) == []


def test_an_interrupted_run_keeps_redux_stdout_and_the_probe_log_and_removes_scratch(world, capsys):
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)
    dest.write_text("an older run\n")

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        Path(log).write_bytes(b"partial stdout\n")
        Path(env["MML_LIBSND_LOG"]).write_text(LOG)
        raise smoke.Terminated(2)

    rc, out, err = run_main(world, capsys, fake, "--log", str(dest))
    assert rc == 128 + 2 and "stopped by signal 2" in err
    assert dest.read_text() == "partial stdout\n"
    assert (world["build"] / "pc" / "libsnd" / "libsnd.log").read_text() == LOG
    assert not (world["build"] / "pc" / "libsnd" / "libsnd.json").exists()
    assert list((world["build"] / "pc" / "libsnd-work").glob("mml-libsnd-*")) == []


def test_an_interrupted_run_does_not_follow_a_link_at_the_log_and_still_exits_128_plus_n(world, capsys, tmp_path):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        Path(log).write_bytes(b"partial\n")
        dest.symlink_to(outside)
        raise smoke.Terminated(15)

    rc, out, err = run_main(world, capsys, fake, "--log", str(dest))
    assert rc == 128 + 15 and outside.read_text() == "keep me" and "not published" in err
    assert list((world["build"] / "pc" / "libsnd-work").glob("mml-libsnd-*")) == []


# --- redux/libsnd_probe.lua (static: the real run needs Redux) ---------------------------------------------------------------------

LUA = (ROOT / "redux" / "libsnd_probe.lua").read_text()


def lua_code(text):
    return "\n".join(re.sub(r"--.*", "", ln) for ln in text.splitlines())


def test_the_probe_counts_failures_and_ends_with_a_marker_in_the_final_hook():
    code = lua_code(LUA)
    assert "note_error(" in code and code.count("nerrors") >= 3
    assert "handler error" in code and "cannot write the log" in code and "cannot open the log" in code
    assert 'w("end errors=%d calls=%d rets=%d' in code and re.search(r"SMOKE\.on_finish\s*=", code) and "P.finished = true" in code


def test_the_probe_takes_every_address_from_the_generated_symbols():
    # the store rule's case table (synthetic pcs and values, run by STORE.check) is not an address source
    code = lua_code(LUA[:LUA.index("-- >>> store cases")] + LUA[LUA.index("-- <<< store cases"):])
    for key in ("SYMS.Funcs", "SYMS.Sites", "SYMS.Lib", "SYMS.Game_stage", "SYMS.Main_gp"):
        assert key in code, key
    literals = {int(m, 16) for m in re.findall(r"0x[0-9A-Fa-f]{5,8}", code)}
    # RAM mask and size, the head cap, KSEG0's base and the overlay window word, the 'pBAV' form word; the SPU register window
    # and its KON/KOFF words; the physical mask, the BIOS ROM base (the pcs never fetched) and the halfword sign bit of the decoder
    assert literals <= {0x1FFFFF, 0x200000, 0x20000, 0x1FFFFFFF, 0x80000000, 0x80100000, 0x56414270, 0x1F801C00, 0x1F801D88,
                        0x1F801D8C, 0x1FC00000, 0x10000}, sorted(hex(x) for x in literals)


def test_the_probe_reports_a_pending_overflow_as_an_error_not_a_silent_drop():
    text = lua_code((ROOT / "redux" / "libsnd_probe.lua").read_text())
    i = text.index("PENDING_CAP then")
    assert "note_error(" in text[i:i + 400] and "was never seen" in text[i:i + 400]


def test_the_probe_is_passive_it_writes_no_memory_and_no_registers():
    code = lua_code(LUA)
    assert not re.search(r"\b(setMemory|writeMemory|PCSX\.pauseEmulator|\.pc\s*=|\.GPR\.[an]\.\w+\s*=(?!=))", code)
    assert "MML_LIBSND_LOG" in code and "MML_LIBSND_SYMS" in code


# --- hard-linked outputs ----------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("name", ["libsnd.log", "libsnd.json", "--log"])
def test_a_hard_linked_output_is_refused_before_redux_starts_and_the_target_is_untouched(world, capsys, tmp_path, name):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    d = world["build"] / "pc" / "libsnd"
    d.mkdir(parents=True)
    extra = []
    if name == "--log":
        dest = world["build"] / "pc" / "redux.txt"
        extra = ["--log", str(dest)]
    else:
        dest = d / name
    os.link(outside, dest)
    assert outside.stat().st_nlink == 2
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, *extra)
    assert rc == 2 and "2 hard links" in err and fake.calls == [] and outside.read_text() == "keep me"


def test_a_plain_existing_output_with_one_link_is_replaced(world, capsys):
    d = world["build"] / "pc" / "libsnd"
    d.mkdir(parents=True)
    for name in ("libsnd.log", "libsnd.json"):
        (d / name).write_text("old")
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and (d / "libsnd.log").read_text() == LOG and json.loads((d / "libsnd.json").read_text())["schema"] == 2


def test_the_writes_do_not_follow_a_link_that_appears_after_the_check(world, tmp_path):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    dest = world["build"] / "pc" / "libsnd"
    dest.mkdir(parents=True)
    (dest / "libsnd.log").symlink_to(outside)
    with pytest.raises(rl.SetupError):
        rl.write_output(dest / "libsnd.log", "overwritten", "the final log")
    (dest / "libsnd.log").unlink()
    os.link(outside, dest / "libsnd.log")
    with pytest.raises(rl.SetupError, match="hard link"):
        rl.write_output(dest / "libsnd.log", "overwritten", "the final log")
    with pytest.raises(rl.SetupError, match="hard link"):
        rl.write_json(dest / "libsnd.log", rl.parse_log(LOG))
    assert outside.read_text() == "keep me"


# --- --log: Redux's stdout reaches the destination only through write_output() ------------------------------------------------

def test_the_runner_is_never_handed_the_requested_log_and_the_log_gets_redux_stdout(world, capsys):
    dest = world["build"] / "pc" / "redux.txt"
    fake = Fake(stdout=b"line 1\nline \xff 2\n")
    rc, out, err = run_main(world, capsys, fake, "--log", str(dest))
    assert rc == 0 and fake.logs and all(p is not None and Path(p).resolve() != dest.resolve() for p in fake.logs)
    assert dest.read_text() == "line 1\nline \ufffd 2\n"
    assert list((world["build"] / "pc" / "libsnd-work").glob("mml-libsnd-*")) == []


def test_without_log_the_scratch_file_still_takes_the_stdout_and_nothing_else_is_written(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and fake.logs[0] is not None
    assert sorted(p.name for p in (world["build"] / "pc").iterdir()) == ["libsnd", "libsnd-work"]


@pytest.mark.parametrize("how", ["symlink", "hardlink"])
def test_a_link_substituted_after_validation_and_before_the_runner_is_finished_leaves_the_target_unchanged(world, capsys, tmp_path, how):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)

    def substitute():
        if how == "symlink":
            dest.symlink_to(outside)
        else:
            os.link(outside, dest)

    fake = Fake(during=substitute)
    rc, out, err = run_main(world, capsys, fake, "--log", str(dest))
    assert rc == 2 and "--log" in err and outside.read_text() == "keep me"
    assert (world["build"] / "pc" / "libsnd" / "libsnd.log").read_text() == LOG     # the diagnostic is kept
    assert list((world["build"] / "pc" / "libsnd-work").glob("mml-libsnd-*")) == []


def test_a_link_substituted_during_the_symbol_preparation_is_not_followed_either(world, capsys, tmp_path, monkeypatch):
    outside = tmp_path / "outside"
    outside.write_text("keep me")
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)

    def universe(elf):
        dest.symlink_to(outside)
        return elf_world()

    monkeypatch.setattr(rl, "universe", universe)
    rc, out, err = run_main(world, capsys, Fake(), "--log", str(dest))
    assert rc == 2 and outside.read_text() == "keep me"


def test_a_failed_run_still_publishes_the_log(world, capsys):
    dest = world["build"] / "pc" / "redux.txt"
    dest.parent.mkdir(parents=True)
    rc, out, err = run_main(world, capsys, Fake(result="FAIL state=MENU", returncode=1, stdout=b"boom\n"), "--log", str(dest))
    assert rc == 1 and dest.read_text() == "boom\n"


def test_a_clean_out_with_the_log_directly_inside_it_works(world, capsys):
    d = world["build"] / "pc" / "new-run"
    assert not d.exists()
    rc, out, err = run_main(world, capsys, Fake(), "--out", str(d), "--log", str(d / "redux.log"))
    assert rc == 0 and err == "" and (d / "redux.log").read_text() == "redux says hello\n" and (d / "libsnd.log").read_text() == LOG


def test_a_log_in_a_missing_directory_is_exit_2_before_redux_starts(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(world["build"] / "pc" / "nowhere" / "redux.txt"))
    assert rc == 2 and "does not exist" in err and fake.calls == []


def test_an_ambient_no_input_switch_is_not_passed_on(world, capsys, monkeypatch):
    monkeypatch.setenv("MML_SMOKE_NO_INPUT", "1")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and all("MML_SMOKE_NO_INPUT" not in c[1] for c in fake.calls)


# --- scripted input (--press / --until-pass) -------------------------------------------------------------------------------------

def test_parse_presses_takes_the_spelling_of_pc_game_press():
    assert rl.parse_presses([("cd:9+400", "START"), ("pass:4400", "CROSS+START,9")]) == [
        {"spec": "cd:9+400", "button": "START", "hold": redux_frame.DEFAULT_HOLD},
        {"spec": "pass:4400", "button": "START+CROSS", "hold": 9}]
    assert rl.parse_presses([]) == []


@pytest.mark.parametrize("pair", [("cd:9", "START"), ("pass:0", "START"), ("pass:5", "NOPE"), ("pass:5", "START,x"), ("pass:5", "START,3"),
                                  ("frame:5", "START")])
def test_parse_presses_refuses_what_pc_game_or_the_redux_pad_would_not_take(pair):
    with pytest.raises(rl.SetupError):
        rl.parse_presses([pair])



def test_press_file_pairs_reads_a_press_script_in_file_order(tmp_path):
    a, b = tmp_path / "a.press", tmp_path / "b.press"
    a.write_text("# a comment\ncd:9+400 START   # the title\n\npass:4400 CROSS+START,9\n")
    b.write_text("cd:14+5 SELECT+START,120\n")
    pairs = rl.press_file_pairs([a, b])
    assert pairs == [("cd:9+400", "START"), ("pass:4400", "CROSS+START,9"), ("cd:14+5", "SELECT+START,120")]
    assert rl.parse_presses(pairs)[2] == {"spec": "cd:14+5", "button": "SELECT+START", "hold": 120}


@pytest.mark.parametrize("text", ["cd:9+400\n", "cd:9+400 START extra\n"])
def test_press_file_pairs_refuses_a_malformed_line_or_a_missing_file(tmp_path, text):
    f = tmp_path / "bad.press"
    f.write_text(text)
    with pytest.raises(rl.SetupError, match="line 1"):
        rl.press_file_pairs([f])
    with pytest.raises(rl.SetupError, match="--press-file"):
        rl.press_file_pairs([tmp_path / "missing.press"])


def test_the_r5_route_parses_on_both_sides():
    """config/pc_r5_bgm.press (D9 R5): every line is a press both pc_game and the Redux pad take, all on CD-request anchors."""
    text = (ROOT / "config" / "pc_r5_bgm.press").read_text()
    presses = rl.parse_presses(rl.press_file_pairs([ROOT / "config" / "pc_r5_bgm.press"]))
    assert presses == pressscript.parse_script(text) and len(presses) == 17
    assert all(p["spec"].startswith("cd:") for p in presses)
    assert {"spec": "cd:15+600", "button": "SELECT+START", "hold": 120} in presses


def test_press_file_without_until_pass_is_a_setup_error(world, capsys, tmp_path):
    f = tmp_path / "r.press"
    f.write_text("cd:9+400 START\n")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--press-file", str(f))
    assert rc == 2 and "go together" in err and fake.calls == []

def test_press_and_until_pass_go_together(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--press", "cd:9+400", "START")
    assert rc == 2 and "go together" in err and fake.calls == []
    rc, out, err = run_main(world, capsys, fake, "--until-pass", "7000")
    assert rc == 2 and "go together" in err and fake.calls == []


@pytest.fixture
def press_world(world, monkeypatch):
    exe = world["build"] / "us" / "ROCK_NEO.EXE"
    exe.write_bytes(b"x")
    monkeypatch.setattr(redux_frame, "probe_syms", lambda symbols, exe_: {"Game_stage": 0x800B0000, "Main_gp": 0x80097864, "Main_entry": 0x80011C90,
                                                                          "Loop_top": 0x80011CE8, "Cd_request_finish": 0x8001D000, "Frame_buf": 0x80098934})
    monkeypatch.setattr(rl, "FRAME_PROBE", ROOT / "redux" / "frame_probe.lua")
    world["args"] = [*world["args"], "--exe", str(exe)]
    return world


SCRIPTED_ARGS = ("--press", "cd:9+400", "START", "--press", "cd:9+700", "CROSS,8", "--until-pass", "7700")
SCRIPTED_PRESSES = [{"spec": "cd:9+400", "button": "START", "hold": 6}, {"spec": "cd:9+700", "button": "CROSS", "hold": 8}]
SCRIPTED_LOG = BODY.replace("phase LIVE/win=0x13/gs=0 frames=450\n", "") + "end errors=0 calls=9 rets=9\n"


def frame_log(end_pass=7700, presses=SCRIPTED_PRESSES, drop=(), errors=(), end=True, bad_moment_pass=None):
    """What redux/frame_probe.lua writes for `pass:end_pass` and the scripted presses (each down at its moment, up `hold` passes later):
    cd:N+K moments at invented passes 3000 and 4000; `drop` lists press events ('1 down', '2 up') to leave out."""
    tail = "window=0x00000013"
    lines = ["frame 1"]
    cds = {"cd:9+400": (4400, 9, 400), "cd:9+700": (5100, 9, 700)}
    for k, p in enumerate(presses, 1):
        pass_, cd, since = cds[p["spec"]] if p["spec"] in cds else (int(p["spec"].split(":")[1]), 0, 0)
        for what, at in (("down", pass_), ("up", pass_ + p["hold"])):
            if f"{k} {what}" not in drop:
                lines.append(f"press {k} {p['spec']} {p['button']} {what} pass={at} cd={cd} since={since} frame={at * 4} stage=0 {tail}")
    for i, e in enumerate(errors):
        lines.append(f"error {i + 1} {e}")
    mp = end_pass if bad_moment_pass is None else bad_moment_pass
    lines.append(f"moment 1 pass:{end_pass} pass={mp} cd=9 since=1000 frame={mp * 4} stage=0 {tail} buf=0 counter=0 db=0x80098934 off=0 sx=0 sy=0 mode=0 "
                 "w=320 h=240 bpp=16 bytes=153600")
    if end:
        lines.append(f"end errors={len(errors)} moments=1")
    return "\n".join(lines) + "\n"


def scripted(*, wav_bytes=None, **kw):
    return Fake(result="PASS frame-probe moments=1", log_text=SCRIPTED_LOG, frame_log=frame_log(**kw), wav_bytes=wav_bytes)


def test_a_scripted_run_turns_the_smokes_taps_off_loads_the_frame_probe_and_ends_at_the_pass(press_world, capsys):
    fake = scripted()
    rc, out, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS)
    assert rc == 0 and err == "" and "== libsnd: smoke PASS" in out
    (cmd, env, timeout), = fake.calls
    assert env["MML_SMOKE_NO_INPUT"] == "1" and env["MML_LIBSND_FRAME_PROBE"] == str(ROOT / "redux" / "frame_probe.lua")
    assert env["MML_FRAME_PRESS"] == "cd:9+400|START|6;cd:9+700|CROSS|8" and env["MML_FRAME_MOMENTS"] == "pass:7700"
    assert int(env["MML_SMOKE_LIVE_FRAMES"]) >= 4 * 7700 and env["MML_SMOKE_PROBE"] == str(rl.PROBE)
    assert "-softgpu" in cmd and cmd.index("-softgpu") == cmd.index("-interpreter") + 1
    # the press events stay, as --out/frame.log (libsnd_live.py --bgm places the pause on Redux's clock with them)
    assert (press_world["build"] / "pc" / "libsnd" / "frame.log").read_text() == frame_log()


def test_a_scripted_run_publishes_the_frame_log_and_the_json_as_one_recording(press_world, capsys):
    import hashlib
    assert run_main(press_world, capsys, scripted(), *SCRIPTED_ARGS)[0] == 0
    out = press_world["build"] / "pc" / "libsnd"
    doc = json.loads((out / "libsnd.json").read_text())
    assert doc["frame_log"]["sha256"] == hashlib.sha256((out / "frame.log").read_bytes()).hexdigest()
    assert [(p["k"], p["what"], p["pass"]) for p in doc["frame_log"]["presses"]] == [(1, "down", 4400), (1, "up", 4406), (2, "down", 5100),
                                                                                       (2, "up", 5108)]


def s20_wav_bytes(sample=1):
    data = io.BytesIO()
    with wave.open(data, "wb") as capture:
        capture.setparams((2, 2, 44100, 0, "NONE", "not compressed"))
        capture.writeframes(b"\x00\x00" + sample.to_bytes(2, "little"))
    return data.getvalue()


@pytest.mark.parametrize("stock", [False, True])
def test_s20_reference_selects_and_records_terminal_readback(press_world, capsys, monkeypatch, stock):
    flag = "MML_REDUX_SPU_TERMINAL_READBACK"
    wav = press_world["build"] / "s20.wav"
    monkeypatch.setattr(rl, "ROOT", wav.parent.parent)
    wav.write_bytes(b"older capture")
    wav_bytes = s20_wav_bytes()
    bios = press_world["build"] / "fake-bios.bin"
    bios.touch()
    monkeypatch.setenv("MML_REDUX_SPU_WAV", str(wav))
    monkeypatch.delenv("MML_REDUX_SPU_LIVE", raising=False)
    monkeypatch.setenv("MML_R4_ENVX_FIX", "1")
    if stock:
        monkeypatch.setenv(flag, "0")
    else:
        monkeypatch.delenv(flag, raising=False)
    fake = scripted(wav_bytes=wav_bytes)
    opt_out = ["--stock-redux"] if stock else []
    rc, out, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS, "--s20-reference", "--bios", str(bios), *opt_out)
    assert rc == 0 and err == ""
    (cmd, env, _), = fake.calls
    assert cmd[cmd.index("-bios") + 1] == str(bios)
    assert env["MML_REDUX_SPU_LIVE"] == "1"
    assert env["MML_REDUX_SPU_WAV"] != str(wav)
    assert wav.read_bytes() == wav_bytes
    assert not list(wav.parent.glob(".s20-*"))
    assert "MML_R4_ENVX_FIX" not in env
    if stock:
        assert flag not in env
        assert f"{flag}=unset (stock comparison)" in out
    else:
        assert env[flag] == "1"
        assert f"{flag}=1" in out
    doc = json.loads((press_world["build"] / "pc" / "libsnd" / "libsnd.json").read_text())
    assert doc["s20_reference"] == {"cpu_clocked": True, "terminal_readback": not stock,
                                     "wav": "build/s20.wav", "wav_sha256": hashlib.sha256(wav.read_bytes()).hexdigest()}


def test_s20_reference_rejected_by_validate_log_keeps_the_previous_recording(press_world, capsys, monkeypatch):
    wav = press_world["build"] / "s20.wav"
    monkeypatch.setattr(rl, "ROOT", wav.parent.parent)
    monkeypatch.setenv("MML_REDUX_SPU_WAV", str(wav))
    args = (*SCRIPTED_ARGS, "--s20-reference")
    original = s20_wav_bytes()
    assert run_main(press_world, capsys, scripted(wav_bytes=original), *args)[0] == 0
    record = press_world["build"] / "pc" / "libsnd" / "libsnd.json"
    previous_json = record.read_bytes()

    rerun = scripted(wav_bytes=s20_wav_bytes(2))
    rerun.log_text = SCRIPTED_LOG.replace("end errors=0 calls=9 rets=9\n", "")
    rc, _, err = run_main(press_world, capsys, rerun, *args)
    assert rc == 1 and "FAILED: probe log: no `end` line" in err
    assert not list(wav.parent.glob(".s20-*"))
    assert record.read_bytes() == previous_json
    assert wav.read_bytes() == original


def test_s20_reference_does_not_bind_an_older_wav_when_redux_writes_none(press_world, capsys, monkeypatch):
    wav = press_world["build"] / "s20.wav"
    wav.write_bytes(b"older capture")
    monkeypatch.setenv("MML_REDUX_SPU_WAV", str(wav))
    rc, _, err = run_main(press_world, capsys, scripted(), *SCRIPTED_ARGS, "--s20-reference")
    assert rc == 1 and "Redux did not write the S20 reference WAV" in err
    assert wav.read_bytes() == b"older capture"
    assert not (press_world["build"] / "pc" / "libsnd" / "libsnd.json").exists()


def test_stock_redux_requires_the_s20_reference_mode(press_world, capsys):
    fake = scripted()
    rc, _, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS, "--stock-redux")
    assert rc == 2 and "--stock-redux needs --s20-reference" in err and not fake.calls


def test_a_failed_rerun_over_an_existing_capture_leaves_the_recording_whole(press_world, capsys):
    # m7-sndbgm1 r1 review, P2: a failed rerun replaced frame.log before validation and left the previous run's libsnd.json beside it
    assert run_main(press_world, capsys, scripted(), *SCRIPTED_ARGS)[0] == 0
    out = press_world["build"] / "pc" / "libsnd"
    first_json, first_frame = (out / "libsnd.json").read_text(), (out / "frame.log").read_text()
    rerun = scripted(drop=("2 up",))                    # another run: its press 2 is never released, so the run fails validation
    rc, _, err = run_main(press_world, capsys, rerun, *SCRIPTED_ARGS)
    assert rc == 1 and "press 2 was not released" in err
    assert (out / "frame.log").read_text() == first_frame and (out / "libsnd.json").read_text() == first_json
    assert (out / "frame-failed.log").read_text() == frame_log(drop=("2 up",)) != first_frame      # the failed run's diagnostic, apart
    rc, _, err = run_main(press_world, capsys, Fake(result="FAIL boot", log_text=SCRIPTED_LOG, frame_log=frame_log(end_pass=7700,
                                                                                                                  drop=("1 up",))),
                          *SCRIPTED_ARGS)
    assert rc == 1 and (out / "frame.log").read_text() == first_frame and (out / "libsnd.json").read_text() == first_json


def legacy_pair(press_world, capsys):
    """A recording made before the JSON bound frame.log: a scripted run's, with `frame_log` taken out of the JSON."""
    assert run_main(press_world, capsys, scripted(), *SCRIPTED_ARGS)[0] == 0
    out = press_world["build"] / "pc" / "libsnd"
    doc = json.loads((out / "libsnd.json").read_text())
    del doc["frame_log"]
    (out / "libsnd.json").write_text(json.dumps(doc))
    return out, (out / "libsnd.json").read_bytes(), (out / "frame.log").read_bytes()


def rerun_log():
    """Another valid run's frame-probe log: the same presses, press 1 stamped one frame later."""
    text = frame_log().replace("pass=4400 cd=9 since=400 frame=17600", "pass=4400 cd=9 since=400 frame=17601")
    assert text != frame_log()
    return text


def test_a_failure_while_publishing_over_a_legacy_pair_leaves_it_whole(press_world, capsys, monkeypatch):
    # m7-sndbgm1 r2 review, P2: r2 replaced frame.log, then wrote the JSON; a failure there left a new frame.log beside the old,
    # unbound JSON. Now both are written whole first: a write that fails (the disc full on the JSON) replaces nothing
    out, old_json, old_frame = legacy_pair(press_world, capsys)
    real_write = os.write

    def full(fd, data):
        if bytes(data[:1]) == b"{":
            raise OSError(errno.ENOSPC, "No space left on device")
        return real_write(fd, data)
    monkeypatch.setattr(os, "write", full)
    fake = Fake(result="PASS frame-probe moments=1", log_text=SCRIPTED_LOG, frame_log=rerun_log())
    rc, _, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS)
    monkeypatch.setattr(os, "write", real_write)
    assert rc == 2 and "No space left on device" in err
    assert (out / "frame.log").read_bytes() == old_frame and (out / "libsnd.json").read_bytes() == old_json
    assert not [x for x in out.iterdir() if x.name.startswith(".publish-")]          # the private directory is gone


def test_a_publication_cut_between_its_renames_is_refused_by_the_reader(press_world, capsys, monkeypatch):
    # the renames are the one window: cut after frame.log, the legacy JSON stays beside the new frame.log, and libsnd_live refuses
    # the pair (the trusted digests name the old one). r2 wrote the new recording in place, with no rename to cut
    import libsnd_live
    out, old_json, old_frame = legacy_pair(press_world, capsys)
    trusted = out.parent / "recordings.yaml"
    trusted.write_text(f"- json {hashlib.sha256(old_json).hexdigest()} frame {hashlib.sha256(old_frame).hexdigest()}\n")
    monkeypatch.setattr(libsnd_live, "TRUSTED", str(trusted))
    real_replace = os.replace

    def cut(src, dst, *a, **k):
        if str(dst).endswith("libsnd.json"):
            raise OSError(errno.EIO, "Input/output error")
        return real_replace(src, dst, *a, **k)
    monkeypatch.setattr(os, "replace", cut)
    fake = Fake(result="PASS frame-probe moments=1", log_text=SCRIPTED_LOG, frame_log=rerun_log())
    rc, _, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS)
    monkeypatch.setattr(os, "replace", real_replace)
    assert rc == 2 and "Input/output error" in err
    assert (out / "libsnd.json").read_bytes() == old_json and (out / "frame.log").read_text() == rerun_log()
    assert not [x for x in out.iterdir() if x.name.startswith(".publish-")]
    with pytest.raises(libsnd_live.SetupError, match="does not name it with"):
        libsnd_live.redux_presses(json.loads(old_json), out / "libsnd.json", [])
    # the uncut pair is the trusted one and is taken
    (out / "frame.log").write_bytes(old_frame)
    assert libsnd_live.load_trusted(str(trusted)) and libsnd_live.redux_presses(json.loads(old_json), out / "libsnd.json",
                                                                                 FAKE_PASS_CLOCK)


# the legacy pair's pass clock: one SsSetMVol a pass, pass n at frame 4n (frame_log stamps press frames as 4 x pass)
FAKE_PASS_CLOCK = [{"fn": "SsSetMVol", "frame": 4 * n} for n in range(1, 7700)]


def test_live_any_window_lets_a_scripted_route_leave_the_stage_and_is_off_otherwise(press_world, capsys, monkeypatch):
    monkeypatch.setenv("MML_SMOKE_LIVE_ANY_WINDOW", "1")          # never inherited: only the flag sets it
    fake = scripted()
    assert run_main(press_world, capsys, fake, *SCRIPTED_ARGS)[0] == 0
    assert "MML_SMOKE_LIVE_ANY_WINDOW" not in fake.calls[0][1]
    fake = scripted()
    assert run_main(press_world, capsys, fake, *SCRIPTED_ARGS, "--live-any-window")[0] == 0
    assert fake.calls[0][1]["MML_SMOKE_LIVE_ANY_WINDOW"] == "1"
    lua = (ROOT / "redux" / "boot_smoke.lua").read_text()
    assert 'os.getenv("MML_SMOKE_LIVE_ANY_WINDOW") == "1"' in lua and "~= live.word and not LIVE_ANY_WINDOW" in lua


def test_live_any_window_without_presses_is_a_setup_error(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--live-any-window")
    assert rc == 2 and "--live-any-window needs --press" in err and fake.calls == []


def test_a_plain_run_writes_no_frame_log(world, capsys):
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and not (world["build"] / "pc" / "libsnd" / "frame.log").exists()


def test_a_scripted_run_that_the_smoke_ended_before_the_pass_is_exit_1(press_world, capsys):
    fake = Fake(result="PASS state=LIVE frames=450")
    rc, out, err = run_main(press_world, capsys, fake, "--press", "cd:9+400", "START", "--until-pass", "7700")
    assert rc == 1 and "did not end at pass 7700" in err


@pytest.mark.parametrize("kw, what", [
    (dict(drop=("1 down",)), "press 1 (cd:9+400 START) never went down"),                      # an unreached press: the log has no down line
    (dict(drop=("2 down", "2 up")), "press 2 (cd:9+700 CROSS) never went down"),
    (dict(drop=("1 up",)), "press 1 was not released"),
    (dict(errors=("pad: write refused",)), "the probe recorded 1 error(s): pad: write refused"),
    (dict(end=False), "no `end` line"),
    (dict(bad_moment_pass=7600), "the endpoint moment was taken at pass 7600, not at pass 7700"),
])
def test_a_scripted_run_whose_frame_log_does_not_show_the_requested_input_is_exit_1_and_writes_no_json(press_world, capsys, kw, what):
    fake = scripted(**kw)
    rc, out, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS)
    assert rc == 1 and "the scripted input was not played as requested" in err and what in err
    assert not (press_world["build"] / "pc" / "libsnd" / "libsnd.json").exists()
    assert (press_world["build"] / "pc" / "libsnd" / "libsnd.log").read_text() == SCRIPTED_LOG       # the probe log stays as the diagnostic


def test_a_press_scheduled_after_the_endpoint_is_exit_1(press_world, capsys):
    # the endpoint is pass 7700, the second press's moment is pass 8000: the run ends first and the press never fires
    presses = [SCRIPTED_PRESSES[0], {"spec": "pass:8000", "button": "CROSS", "hold": 8}]
    fake = Fake(result="PASS frame-probe moments=1", log_text=SCRIPTED_LOG, frame_log=frame_log(presses=presses[:1]))
    rc, out, err = run_main(press_world, capsys, fake, "--press", "cd:9+400", "START", "--press", "pass:8000", "CROSS,8", "--until-pass", "7700")
    assert rc == 1 and "press 2 (pass:8000 CROSS) never went down" in err


def test_a_press_that_went_down_at_the_wrong_moment_is_exit_1(press_world, capsys):
    text = frame_log().replace("press 1 cd:9+400 START down pass=4400 cd=9 since=400", "press 1 cd:9+400 START down pass=4400 cd=9 since=399")
    fake = Fake(result="PASS frame-probe moments=1", log_text=SCRIPTED_LOG, frame_log=text)
    rc, out, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS)
    assert rc == 1 and "press 1 went down at pass 4400 (cd 9+399), not at its moment cd:9+400" in err


@pytest.mark.parametrize("text, what", [
    (None, "no frame-probe log"),                                   # no file at all
    ("", "no frame-probe log"),
    ("garbage\n", "malformed frame-probe log"),
])
def test_a_scripted_run_with_a_missing_or_malformed_frame_log_is_exit_1(press_world, capsys, text, what):
    fake = Fake(result="PASS frame-probe moments=1", log_text=SCRIPTED_LOG, frame_log=text)
    rc, out, err = run_main(press_world, capsys, fake, *SCRIPTED_ARGS)
    assert rc == 1 and what in err and not (press_world["build"] / "pc" / "libsnd" / "libsnd.json").exists()


def test_a_plain_run_does_not_read_a_frame_log_and_is_judged_as_before(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(frame_log="garbage\n"))
    assert rc == 0 and err == ""


def test_a_plain_run_has_no_frame_probe_environment(world, capsys, monkeypatch):
    for k in ("MML_FRAME_PRESS", "MML_FRAME_MOMENTS", "MML_LIBSND_FRAME_PROBE"):
        monkeypatch.setenv(k, "x")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and all(k not in fake.calls[0][1] for k in ("MML_FRAME_PRESS", "MML_FRAME_MOMENTS", "MML_LIBSND_FRAME_PROBE"))


def test_a_scripted_run_may_end_without_a_live_frame():
    log = rl.parse_log(BODY.replace("phase LIVE/win=0x13/gs=0 frames=450\n", "") + "end errors=0 calls=9 rets=9\n")
    assert rl.validate_log(log, need_live=False) == [] and any("LIVE" in p for p in rl.validate_log(log))


def test_the_probe_chains_the_frame_probes_final_dump_after_its_own():
    code = lua_code(LUA)
    assert "MML_LIBSND_FRAME_PROBE" in code and re.search(r"dofile\(FRAME_PROBE\)", code) and "frame_finish" in code
    assert code.index("dofile(FRAME_PROBE)") < code.index("SMOKE.on_finish =")


# --- format 2: frames, the SPU key/voice shadow, the EOS changes (m7-d9snd1) ------------------------------------------------

def call2(seq, phase, fn, a=(0, 0, 0, 0), ra=0x80015000, side="game", frame=0):
    return call(seq, phase, fn, a, ra, side).replace("\n", f" frame={frame}\n")


VOICE3 = "voice 12 3 vl=0x3fff vr=0x3fff pitch=0x1000 addr=0x1010 adsr1=0x80ff adsr2=0x1fc0 repeat=?\n"
LOG2 = (
    "libsnd 2\n"
    + call2(1, LIVE, "SsSeqClose", (1, 0, 0, 0), frame=10) + ret(1, 0)
    + call2(2, LIVE, "SsSeqOpen", (0x80120000, 4, 0, 0), frame=11) + ret(2, 1)
    + call2(3, LIVE, "SsSeqPlay", (1, 1, 1, 0), frame=11) + ret(3, 0)
    + "key 12 off 0x000008 in=- pc=0x80071000\n"
    + "key 12 on 0x000108 in=- pc=0x80071000\n"
    + VOICE3
    + "voice 12 8 vl=? vr=? pitch=? addr=? adsr1=? adsr2=? repeat=?\n"
    + call2(4, LIVE, "SsIsEos", (1, 0, 0, 0), frame=12) + ret(4, 1)
    + call2(5, LIVE, "SsIsEos", (1, 0, 0, 0), frame=13) + ret(5, 1)
    + "key 40 on 0x010000 in=6 pc=0x80071004\n"
    + "voice 40 16 vl=0x1 vr=0x2 pitch=0x3 addr=0x4 adsr1=0x5 adsr2=0x6 repeat=0x7\n"
    + call2(6, LIVE, "SsIsEos", (1, 0, 0, 0), frame=626) + ret(6, 0)
    + call2(7, LIVE, "SsIsEos", (0x10001, 0xFFFF0000, 0, 0), frame=627) + ret(7, 0xFFFF)
    + "spu 0x1f801d88 2\nspu 0x1f801c00 5\n"
    + "bios_writes 3\n"
    + f"phase {LIVE} frames=700\n"
    + "end errors=0 calls=7 rets=7\n"
)


def test_a_format_2_log_has_frames_keys_voices_and_register_counts():
    log = rl.parse_log(LOG2)
    assert log["version"] == 2 and [c["frame"] for c in log["calls"]] == [10, 11, 11, 12, 13, 626, 627]
    assert log["keys"][0] == {"frame": 12, "on": False, "mask": 8, "inner": None, "pc": 0x80071000}
    assert log["keys"][2] == {"frame": 40, "on": True, "mask": 0x10000, "inner": 6, "pc": 0x80071004}
    v3, v8, v16 = log["voices"]
    assert (v3["frame"], v3["voice"], v3["key"], v3["vl"], v3["pitch"], v3["addr"], v3["repeat"]) == (12, 3, 1, 0x3FFF, 0x1000, 0x1010, None)
    assert all(v8[r] is None for r in rl.VOICE_REGS) and v16["key"] == 2 and v16["repeat"] == 7
    assert log["spu_writes"] == {0x1F801D88: 2, 0x1F801C00: 5}
    assert rl.validate_log(log) == []


def test_a_format_1_log_still_parses_without_frames():
    log = rl.parse_log(LOG)
    assert all(c["frame"] is None for c in log["calls"]) and log["keys"] == [] and log["spu_writes"] == {}


@pytest.mark.parametrize("text, what", [
    ("libsnd 1\nkey 1 on 0x000001 in=- pc=0x80071000\n", "a format-2 `key` line in a `libsnd 1` log"),
    ("libsnd 1\nspu 0x1f801c00 1\n", "a format-2 `spu` line"),
    ("libsnd 2\n" + call(1, LIVE, "SsInit"), "call 1 without its frame in a format-2 log"),
    ("libsnd 1\n" + call2(1, LIVE, "SsInit", frame=3), "call 1 with a frame in a format-1 log"),
    ("libsnd 2\n" + VOICE3, "voice 3 line follows no key-on of it in frame 12"),
    ("libsnd 2\nkey 12 off 0x000008 in=- pc=0x80071000\n" + VOICE3, "voice 3 line follows no key-on"),
    ("libsnd 2\nkey 11 on 0x000008 in=- pc=0x80071000\n" + VOICE3, "in frame 12"),
    ("libsnd 2\nkey 12 on 0x000004 in=- pc=0x80071000\n" + VOICE3, "voice 3 line"),
    ("libsnd 2\nspu 0x1f801c00 1\nspu 0x1f801c00 2\n", "SPU register 0x1f801c00 listed twice"),
    ("libsnd 2\nkey 1 on 0x1 in=- pc=0x80071000\n", "not a libsnd line"),
    ("libsnd 2\nvoice 1 0 vl=0x1\n", "not a libsnd line"),
])
def test_format_2_lines_are_checked(text, what):
    with pytest.raises(ValueError, match=re.escape(what)):
        rl.parse_log(text)


def test_a_format_2_log_without_any_spu_write_is_not_a_measurement():
    log = rl.parse_log(LOG2.replace("spu 0x1f801d88 2\nspu 0x1f801c00 5\n", ""))
    assert any("no SPU register write was seen" in p for p in rl.validate_log(log))
    # format 1 had no SPU shadow, so it is not asked for one
    assert not any("SPU" in p for p in rl.validate_log(rl.parse_log(LOG)))


def test_eos_changes_keep_the_first_value_and_each_change_per_access_and_sequence():
    assert rl.eos_changes(rl.parse_log(LOG2)) == [
        {"frame": 12, "seq": 4, "access": 1, "sequence": 0, "value": 1},
        {"frame": 626, "seq": 6, "access": 1, "sequence": 0, "value": 0},
        # the arguments and the return are 16-bit: 0x10001 is access 1, sequence 0xFFFF0000 is 0, v0 0xFFFF is -1
        {"frame": 627, "seq": 7, "access": 1, "sequence": 0, "value": -1},
    ]


def test_eos_changes_skip_an_unreturned_call_and_keep_two_sequences_apart():
    text = ("libsnd 2\n" + call2(1, LIVE, "SsIsEos", (1, 0, 0, 0), frame=1) + ret(1, 1)
            + call2(2, LIVE, "SsIsEos", (1, 1, 0, 0), frame=1) + ret(2, 1)
            + call2(3, LIVE, "SsIsEos", (1, 0, 0, 0), frame=2))
    assert [(e["sequence"], e["value"]) for e in rl.eos_changes(rl.parse_log(text))] == [(0, 1), (1, 1)]


def test_key_summary_counts_writes_voices_and_the_frame_span():
    assert rl.key_summary(rl.parse_log(LOG2)) == {"on": 2, "off": 1, "voices_on": [3, 8, 16], "frames": (12, 40)}
    assert rl.key_summary(rl.parse_log(LOG))["frames"] is None


def test_describe_prints_the_spu_summary_and_the_eos_changes_for_format_2_only():
    text = rl.describe(rl.parse_log(LOG2))
    assert "SPU: 2 key-on and 1 key-off write(s) in frames 12..40, voices keyed on: 3,8,16; 2 register(s) written by game code, 7 write(s); 3 store(s) by BIOS ROM code (counted, not decoded)" in text
    assert "SsIsEos(access 1, seq 0) = 0 from frame 626 (call 6)" in text
    assert "SsSeqOpen: n=1 g=1 ret: v0=1 (x1)" in text
    assert "SPU:" not in rl.describe(rl.parse_log(LOG))


def test_to_json_of_format_2_holds_frames_keys_voices_eos_and_register_counts():
    d = json.loads(json.dumps(rl.to_json(rl.parse_log(LOG2))))
    assert d["schema"] == 2 and d["calls"][1]["frame"] == 11 and d["calls"][1]["fn"] == "SsSeqOpen"
    assert len(d["keys"]) == 3 and d["voices"][0]["voice"] == 3 and d["voices"][0]["repeat"] is None
    assert [e["frame"] for e in d["eos"]] == [12, 626, 627]
    assert d["spu_writes"] == {"0x1f801c00": 5, "0x1f801d88": 2} and d["bios_writes"] == 3


def test_the_probe_writes_format_2_and_shadows_the_spu_registers_passively():
    code = lua_code(LUA)
    assert 'w("libsnd 2\\n")' in code
    assert re.search(r'PCSX\.addBreakpoint\(SPU_LO, "Write", SPU_SIZE', code) and "SPU_LO, SPU_SIZE = 0x1F801C00, 0x200" in code
    assert "KON, KOFF = 0x1F801D88, 0x1F801D8C" in code
    # the key-off of a store is logged before its key-on, and only game-side (main gp) stores are logged and counted
    i, j = code.index("log_key(false, keys.off"), code.index("log_key(true, keys.on")
    assert i < j and "local main = R.GPR.n.gp == MAIN_GP" in code
    for fmt in ('"key %d %s 0x%06x in=%s pc=%s\\n"', '"voice %d %d vl=%s vr=%s pitch=%s addr=%s adsr1=%s adsr2=%s repeat=%s\\n"',
                '"spu 0x%08x %d\\n"'):
        assert fmt in code, fmt


# --- the store rule (m7-d9snd1 r2): the pure `>>> store rule` block, run for real and mirrored in Python over its case table ------
# The host has no Lua interpreter, so the block is run through the Lua 5.4 C library (ctypes, with a LuaJIT-style `bit` shim) when the
# library is installed, else skipped; the Python mirror below runs everywhere, over the same case table parsed from the probe. The
# probe itself runs STORE.check() at load and logs every mismatch as an `error` line, which fails validate_log.

STORE_BLOCK = LUA[LUA.index("-- >>> store rule"):LUA.index("-- <<< store rule")]
CASE_RE = re.compile(r'\{\s*"(\w+)",\s*(0x[0-9A-Fa-f]+),\s*(0x[0-9A-Fa-f]+),\s*(\d),\s*(0x[0-9A-Fa-f]+),\s*"(\w+)",\s*(0x[0-9A-Fa-f]+),'
                     r'\s*(0x[0-9A-Fa-f]+)\s*(?:,\s*"(delay)"\s*)?\}')
CASES = [(m[0], int(m[1], 16), int(m[2], 16), int(m[3]), int(m[4], 16), m[5], int(m[6], 16), int(m[7], 16), m[8] or None)
         for m in CASE_RE.findall(LUA[LUA.index("-- >>> store cases"):LUA.index("-- <<< store cases")])]

# LuaJIT's bit library (signed 32-bit results) on Lua 5.4 integers
BIT_SHIM = """bit = {}
local function tobit(x) x = x & 0xFFFFFFFF; if x >= 0x80000000 then x = x - 0x100000000 end; return x end
function bit.band(a, b) return tobit(a & b) end
function bit.bor(a, b) return tobit(a | b) end
function bit.lshift(a, n) return tobit(a << n) end
function bit.rshift(a, n) return tobit((a & 0xFFFFFFFF) >> n) end
function bit.bnot(a) return tobit(~a) end
"""


def run_lua54(source):
    """Runs source in a fresh Lua 5.4 state; returns what it print()ed (lines). pytest.skip when liblua5.4 is not installed."""
    import ctypes
    import ctypes.util
    name = ctypes.util.find_library("lua5.4") or "liblua5.4.so.0"
    try:
        lua = ctypes.CDLL(name)
    except OSError:
        pytest.skip("no Lua 5.4 library on this host (the Python mirror still checks the rule)")
    lua.luaL_newstate.restype = ctypes.c_void_p
    lua.luaL_openlibs.argtypes = [ctypes.c_void_p]
    lua.luaL_loadstring.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    lua.lua_pcallk.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p]
    lua.lua_tolstring.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]
    lua.lua_tolstring.restype = ctypes.c_char_p
    lua.lua_close.argtypes = [ctypes.c_void_p]
    st = lua.luaL_newstate()
    try:
        lua.luaL_openlibs(st)
        out = []
        sink = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p)(lambda L: out.append(lua.lua_tolstring(L, 1, None).decode()) or 0)
        lua.lua_pushcclosure.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int]
        lua.lua_setglobal.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
        lua.lua_pushcclosure(st, ctypes.cast(sink, ctypes.c_void_p), 0)
        lua.lua_setglobal(st, b"emit")
        rc = lua.luaL_loadstring(st, source.encode()) or lua.lua_pcallk(st, 0, 0, 0, None, None)
        if rc:
            raise AssertionError("Lua error: " + lua.lua_tolstring(st, -1, None).decode())
        return out
    finally:
        lua.lua_close(st)


RUN_CASES = """
local spu = {}
for _, c in ipairs(STORE.CASES) do
    local r, m, s, f = STORE.run_case(spu, c)
    emit(string.format("%s %s 0x%06x 0x%04x %d", c[1], r, m, s, f))
end
for _, why in ipairs(STORE.check()) do emit("BAD " + why) end
"""
RUN_CASES = RUN_CASES.replace('"BAD " + why', '"BAD " .. why')


def expected_lines():
    return [f"{c[0]} {c[5]} 0x{c[6]:06x} 0x{c[7]:04x} {0 if c[5] == 'bios' else 2 if c[8] else 1}" for c in CASES]


def test_the_case_table_holds_the_review_cases_in_order():
    by = {c[0]: c for c in CASES}
    assert len(CASES) == LUA[LUA.index("-- >>> store cases"):].split("-- <<< store cases")[0].count('{ "') == 13
    names = [c[0] for c in CASES]
    # halfword 0x0100 to KON, then byte 0x01 to KON: the byte keys voice 0 only, not voice 8 again from the merged old byte
    assert names.index("kon_half_0100") + 1 == names.index("kon_byte_01_after")
    assert by["kon_half_0100"][3:8] == (2, 0x0100, "on", 0x0100, 0x0100) and by["kon_byte_01_after"][3:8] == (1, 0x01, "on", 0x0001, 0x0101)
    assert by["kon_plus1_byte"][2] == 0x1F801D89 and by["kon_plus1_byte"][6] == 0x0200       # KON+1 keys its own bits only
    assert by["kon_plus3_byte"][2] == 0x1F801D8B and by["kon_plus3_byte"][6] == 0            # KON+3 holds no voice
    # a zero byte after a nonzero key keys nothing, though the shadow keeps the other byte
    assert by["kon_zero_byte_after"][4:8] == (0, "on", 0, 0x0200) and by["koff_zero_hi_after"][4:8] == (0, "off", 0, 0x0003)
    for name in ("bios_kseg1_pc", "bios_kseg0_pc"):                                          # a store at a BIOS ROM pc
        c = by[name]
        assert c[1] & 0x1FFFFFFF >= 0x1FC00000 and c[5] == "bios" and c[6] == 0
    # ... does not touch the shadow: it still holds what the store before it left
    assert by["bios_kseg1_pc"][7] == by["delay_slot_sh"][7] and by["bios_kseg0_pc"][7] == by["koff_zero_hi_after"][7]


def test_the_lua_store_rule_runs_every_case_and_fetches_nothing_at_a_bios_pc():
    lines = run_lua54(BIT_SHIM + STORE_BLOCK + RUN_CASES)
    assert lines == expected_lines()


@pytest.mark.parametrize("old, new", [
    ("local bits = bit.band(value, enable)", "local bits = value"),                    # r1: masks from the merged halfword
    ("if STORE.in_bios(pc) then", "if false then"),                                    # r1: a BIOS pc fetched and decoded
    ("{ { a, bit.bor(bit.band(old, 0x00FF), bit.lshift(bit.band(value, 0xFF), 8)), 0xFF00 } }",
     "{ { a, bit.bor(bit.band(old, 0x00FF), bit.lshift(bit.band(value, 0xFF), 8)), 0xFFFF } }"),  # a high byte enabling both
])
def test_a_broken_lua_store_rule_is_caught_by_its_own_check(old, new):
    assert STORE_BLOCK.count(old) == 1, old
    lines = run_lua54(BIT_SHIM + STORE_BLOCK.replace(old, new) + RUN_CASES)
    assert any(ln.startswith("BAD store rule case ") for ln in lines) and lines[:len(CASES)] != expected_lines()


# the Python mirror of the block (same rule, written independently of the Lua text)
SPU_LO, SPU_END, KON, KOFF = 0x1F801C00, 0x1F801E00, 0x1F801D88, 0x1F801D8C


def py_pick(pcs, fetch, reg):
    bios = False
    for pc in pcs:
        if (pc & 0x1FFFFFFF) >= 0x1FC00000:
            bios = True
            continue
        ins = fetch(pc)
        width = {0x28: 1, 0x29: 2, 0x2B: 4}.get(ins >> 26)
        if width:
            imm = ins & 0xFFFF
            imm -= 0x10000 if imm >= 0x8000 else 0
            ea = (reg((ins >> 21) & 31) + imm) & 0x1FFFFFFF
            if SPU_LO <= ea < SPU_END:
                return ea, width, reg((ins >> 16) & 31) & {1: 0xFF, 2: 0xFFFF, 4: 0xFFFFFFFF}[width], pc
    return "bios" if bios else None


def py_apply(spu, ea, width, value):
    if width == 4:
        halves = [(ea, value & 0xFFFF, 0xFFFF), (ea + 2, value >> 16, 0xFFFF)]
    elif width == 2:
        halves = [(ea & ~1, value, 0xFFFF)]
    else:
        a, old = ea & ~1, spu.get(ea & ~1, 0)
        halves = [(a, (old & 0xFF00) | value, 0x00FF)] if ea == a else [(a, (old & 0x00FF) | (value << 8), 0xFF00)]
    keys = {}
    for a, v, enable in halves:
        if a >= SPU_END:
            continue
        spu[a] = v
        for kind, base in (("on", KON), ("off", KOFF)):
            if a == base:
                keys[kind] = keys.get(kind, 0) | (v & enable)
            elif a == base + 2:
                keys[kind] = keys.get(kind, 0) | ((v & enable & 0xFF) << 16)
    return keys


def py_run(spu, c):
    name, pc, ea, width, value, *_rest, delay = c
    at = pc - 4 if delay else pc
    ins = ({1: 0x28, 2: 0x29, 4: 0x2B}[width] << 26) | (1 << 21) | (2 << 16)
    fetched = []
    got = py_pick([pc, pc - 4], lambda p: fetched.append(p) or (ins if p == at else 0),
                  lambda i: {1: ea | 0x80000000, 2: value}.get(i, 0))
    result, mask = "none", 0
    if got == "bios":
        result = "bios"
    elif got is None:
        result = "nodecode"
    else:
        keys = py_apply(spu, *got[:3])
        if "off" in keys:
            result, mask = "off", keys["off"]
        if "on" in keys:
            result, mask = "on", keys["on"]
    return result, mask, spu.get(ea & ~1, 0), fetched


def test_the_python_mirror_of_the_store_rule_gives_every_case_and_never_fetches_a_bios_pc():
    spu = {}
    for c in CASES:
        result, mask, shadow, fetched = py_run(spu, c)
        assert (result, mask, shadow) == (c[5], c[6], c[7]), c[0]
        assert all((p & 0x1FFFFFFF) < 0x1FC00000 for p in fetched), c[0]
        assert len(fetched) == (0 if c[5] == "bios" else 2 if c[8] else 1), c[0]


def test_a_bios_pc_beside_a_ram_pc_still_decodes_the_ram_store_without_fetching_rom():
    # pc in the BIOS, pc - 4 (a delay slot) in RAM: only the RAM word is read
    fetched = []
    ins = (0x29 << 26) | (1 << 21) | (2 << 16)
    got = py_pick([0x00000004, 0x00000000], lambda p: fetched.append(p) or ins, lambda i: {1: 0x9F801D88, 2: 1}.get(i, 0))
    assert got[:3] == (0x1F801D88, 2, 1) and fetched == [4]
    fetched.clear()
    assert py_pick([0xBFC00104, 0xBFC00100], lambda p: fetched.append(p) or ins, lambda i: 0) == "bios" and fetched == []
    pick = STORE_BLOCK[STORE_BLOCK.index("function STORE.pick"):STORE_BLOCK.index("function STORE.split")]
    assert pick.index("STORE.in_bios(pc)") < pick.index("fetch(pc)") and pick.count("fetch(") == 1   # its only fetch


def test_the_probe_never_reads_bios_rom_and_counts_bios_stores_instead():
    code = lua_code(LUA)
    assert "getRomPtr" not in code and not re.search(r"\brom\b", code)
    assert "function STORE.in_bios(pc) return bit.band(pc, 0x1FFFFFFF) >= 0x1FC00000 end" in code
    handler = code[code.index("local function on_spu_write()"):]
    handler = handler[:handler.index("\nend\n")]
    assert "STORE.pick({ R.pc, R.pc - 4 }, u32," in handler and "STORE.apply(P.spu, ea, width, value)" in handler
    assert handler.index('if ea == "bios" then') < handler.index("STORE.apply(")
    assert "P.bios_writes = P.bios_writes + 1" in handler and "bios_writes = 0" in code
    assert 'w("bios_writes %d\\n", P.bios_writes)' in code
    # the rule is checked at every probe start, a mismatch is an error line
    assert re.search(r"for _, why in ipairs\(STORE\.check\(\)\) do note_error\(why\) end", code)
    # u32 masks into main RAM, so even a call with a ROM pc could not read ROM
    assert 'local function u32(a) return ffi.cast("uint32_t*", mem + bit.band(a, RAM_MASK))[0] end' in code


def test_bios_writes_is_parsed_once_and_only_in_format_2():
    assert rl.parse_log(LOG2)["bios_writes"] == 3 and rl.parse_log(LOG)["bios_writes"] is None
    with pytest.raises(ValueError, match="a second `bios_writes` line"):
        rl.parse_log(LOG2.replace("bios_writes 3\n", "bios_writes 3\nbios_writes 1\n"))
    with pytest.raises(ValueError, match=re.escape("a format-2 `bios_writes` line in a `libsnd 1` log")):
        rl.parse_log("libsnd 1\nbios_writes 0\n")
    missing = rl.parse_log(LOG2.replace("bios_writes 3\n", ""))
    assert "no `bios_writes` line in a format-2 log (the probe's final dump is incomplete)" in rl.validate_log(missing)
    assert not any("bios_writes" in p for p in rl.validate_log(rl.parse_log(LOG)))
    assert rl.validate_log(rl.parse_log(LOG2.replace("bios_writes 3\n", "bios_writes 0\n"))) == []


# --- D9 R1/R3 (m7-sndphase1-r1): the sequencer tick, reverb register values, ENVX/ENDX reads and SPU snapshots -------------------
SNAPV = "".join(f"snapv 15020 {v} state={2 if v == 5 else 4} env=0x{0x3a00 if v == 5 else 0:x} on={int(v == 5)} stop={int(v != 5)} "
                f"rvb={int(v == 5)} cur={0x1000 if v == 5 else 0} loop=-1\n" for v in range(24))
R1 = ("tick 11 1 after=2\ntick 12 2 after=3\n"
      "reg 11 0x1f801d98 ? 0x0020 in=- gp=main pc=0x80072000\n"
      "reg 12 0x1f801daa 0xc000 0xc080 in=3 gp=other pc=0x80072004\n"
      "spuread 12 0x1f801c5c w=2 v=0x3a00 in=- tick=2 pc=0x80072d3c\n"
      "spuread 12 0x1f801d9c w=4 v=? in=- tick=2 pc=0x80072d40\n"
      "snap 15020 endx=0xffffdf ctrl=0xc081 stat=0x0 vlout=0x5ebc vrout=0x5ebc eon=0xff mbase=0xfc18\n"
      + SNAPV + "snapram 15020 0x7e0c0-0x80000 file=spuram-15020.bin\n")
LOG_R1 = LOG2.replace("bios_writes 3\n", "bios_writes 3\n" + R1)


def test_the_r1_lines_parse_into_ticks_regs_reads_and_snapshots():
    log = rl.parse_log(LOG_R1)
    assert log["ticks"] == [{"frame": 11, "n": 1, "after": 2}, {"frame": 12, "n": 2, "after": 3}]
    assert log["regs"][0] == {"frame": 11, "reg": 0x1F801D98, "old": None, "new": 0x20, "inner": None, "gp": "main", "pc": 0x80072000}
    assert log["regs"][1]["old"] == 0xC000 and log["regs"][1]["inner"] == 3 and log["regs"][1]["gp"] == "other"
    assert log["spu_reads"][0] == {"frame": 12, "addr": 0x1F801C5C, "w": 2, "v": 0x3A00, "inner": None, "tick": 2, "pc": 0x80072D3C}
    assert log["spu_reads"][1]["v"] is None and log["spu_reads"][1]["w"] == 4
    sn = log["snaps"][15020]
    assert (sn["endx"], sn["eon"], sn["mbase"], sn["vlout"]) == (0xFFFFDF, 0xFF, 0xFC18, 0x5EBC) and len(sn["voices"]) == 24
    assert sn["voices"][5] == {"state": 2, "env": 0x3A00, "on": True, "stop": False, "rvb": True, "cur": 0x1000, "loop": -1}
    assert sn["ram"] == {"lo": 0x7E0C0, "hi": 0x80000, "file": "spuram-15020.bin"}
    assert rl.validate_log(log) == []
    j = rl.to_json(log)
    assert j["ticks"] == [[11, 2], [12, 3]] and j["snaps"]["15020"]["voices"][5]["env"] == 0x3A00 and len(j["regs"]) == 2
    text = rl.describe(log)
    assert "SsSeqCalledTbyT: 2 tick(s), frames 11..12" in text and "ENVX/ENDX reads: 2 (1 without a value)" in text
    assert "SPU snapshots: 1, frames 15020..15020, 1 with SPU RAM" in text


@pytest.mark.parametrize("text, what", [
    (LOG2.replace("bios_writes 3\n", "bios_writes 3\ntick 11 2 after=2\n"), "tick 2 after 0 tick line(s)"),
    (LOG2.replace("bios_writes 3\n", "bios_writes 3\n" + SNAPV), "which has no `snap` line"),
    (LOG_R1.replace("snapv 15020 1 ", "snapv 15020 9 "), "voice 9 of frame 15020 out of order"),
    (LOG_R1.replace("snapram 15020", "snap 15020 endx=0x0 ctrl=0x0 stat=0x0 vlout=0x0 vrout=0x0 eon=0x0 mbase=0x0\nsnapram 15020"),
     "frame 15020 snapped twice"),
    ("libsnd 1\ntick 1 1 after=0\n", "format-2"),
    (LOG2.replace("bios_writes 3\n", "bios_writes 3\nreg 11 0x1f801d98 ? 0x20 in=- gp=main pc=0x80072000\n"), "reg"),
])
def test_the_r1_lines_are_refused_when_malformed_or_out_of_order(text, what):
    with pytest.raises(ValueError, match=re.escape(what)):
        rl.parse_log(text)


def test_validation_flags_ticks_that_go_back_and_snapshots_without_their_voices():
    log = rl.parse_log(LOG_R1.replace("tick 12 2", "tick 10 2"))
    assert any("earlier frame" in p for p in rl.validate_log(log))
    log = rl.parse_log(LOG_R1.replace("".join(SNAPV.splitlines(True)[20:]), ""))
    assert any("24 voice lines: frames 15020" in p for p in rl.validate_log(log))


def test_the_probe_logs_every_tick_and_reads_the_spu_only_inside_the_read_window():
    code = lua_code(LUA)
    assert re.search(r'PCSX\.addBreakpoint\(assert\(SYMS\.Tick, [^)]*\), "Exec"', code)
    for fmt in ('"tick %d %d after=%d\\n"', '"reg %d 0x%08x %s 0x%04x in=%s gp=%s pc=%s\\n"',
                '"spuread %d 0x%08x w=%d v=%s in=%s tick=%d pc=%s\\n"', '"snapram %d 0x%x-0x%x file=%s\\n"'):
        assert fmt in code, fmt
    # the Read breakpoint exists only between the window's first and last frame (added and removed by the vsync listener)
    assert re.search(r'P\.vsync == READS_LO then\s+P\.read_bp = PCSX\.addBreakpoint\(SPU_LO, "Read", 0x1A0', code)
    assert re.search(r"P\.vsync > READS_HI then\s+P\.read_bp:remove\(\)", code)
    # a snapshot is a save state taken and decoded, never loaded
    assert "PCSX.createSaveState()" in code and "loadSaveState" not in code


def test_symbols_name_the_sequencer_tick():
    syms = rl.probe_symbols(*elf_world())
    assert syms["Tick"] == dict((n, a) for n, a, _ in elf_world()[0])[rl.TICK_FN]
    assert f"Tick = 0x{syms['Tick']:08X}," in rl.lua_text(syms)


def test_the_measurements_reach_the_probe_and_the_snapshot_ram_is_copied_to_out(world, capsys, monkeypatch):
    for k in rl.MEASURE_ENV:
        monkeypatch.setenv(k, "stale")
    fake = Fake(log_text=LOG_R1)

    def run_group(cmd, cwd, env, timeout, log=None, **kw):
        Path(env["MML_LIBSND_SNAP_DIR"], "spuram-15020.bin").write_bytes(b"\x01" * 16)
        Path(env["MML_LIBSND_SNAP_DIR"], "elsewhere.txt").write_bytes(b"x")
        return fake(cmd, cwd, env, timeout, log, **kw)

    rc, out, err = run_main(world, capsys, run_group, "--reads", "10-20,30", "--snaps", "15020", "--snap-ram", "0x7e0c0-0x80000")
    env = fake.calls[0][1]
    assert env["MML_LIBSND_READS"] == "10-20,30" and env["MML_LIBSND_SNAPS"] == "15020"
    assert env["MML_LIBSND_SNAP_RAM"] == "0x7e0c0-0x80000" and env["MML_LIBSND_SNAP_DIR"] != "stale"
    d = world["build"] / "pc" / "libsnd"
    assert (d / "spuram-15020.bin").read_bytes() == b"\x01" * 16 and not (d / "elsewhere.txt").exists()


def test_a_plain_run_has_no_measurement_environment(world, capsys, monkeypatch):
    for k in rl.MEASURE_ENV:
        monkeypatch.setenv(k, "stale")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and all(k not in fake.calls[0][1] for k in rl.MEASURE_ENV)


def test_save_state_is_published_from_this_run(world, capsys):
    target = world["build"] / "pc" / "r4" / "before.state"
    fake = Fake()

    def run_group(cmd, cwd, env, timeout, **kw):
        assert env["MML_LIBSND_SAVE_FRAME"] == "14580"
        assert Path(env["MML_LIBSND_SAVE_FILE"]) != target
        Path(env["MML_LIBSND_SAVE_FILE"]).write_bytes(b"whole emulator state")
        return fake(cmd, cwd, env, timeout, **kw)

    rc, _, err = run_main(world, capsys, run_group, "--save-state", "14580", str(target))
    assert rc == 0 and not err and target.read_bytes() == b"whole emulator state"


def test_a_missed_save_frame_fails_even_if_an_old_state_exists(world, capsys):
    target = world["build"] / "before.state"
    target.write_bytes(b"old state")
    rc, _, err = run_main(world, capsys, Fake(), "--save-state", "99999", str(target))
    assert rc == 1 and "no save state at frame 99999" in err
    assert target.read_bytes() == b"old state"


@pytest.mark.parametrize("frame", ["0", "-1", "1.5", "abc"])
def test_bad_save_frames_fail_before_starting_redux(world, capsys, frame):
    fake = Fake()
    rc, _, err = run_main(world, capsys, fake, "--save-state", frame, str(world["build"] / "before.state"))
    assert rc == 2 and "positive decimal integer" in err and not fake.calls


def test_save_state_refuses_outside_build_and_recording_collision(world, capsys):
    fake = Fake()
    for target in (world["build"].parent / "outside.state", world["build"] / "pc/libsnd/libsnd.log",
                   world["build"] / "us/main.elf", world["build"] / "us/MML.cue"):
        rc, _, _ = run_main(world, capsys, fake, "--save-state", "14580", str(target))
        assert rc == 2 and not fake.calls


def test_binary_publication_checks_a_substituted_hard_link_before_truncating(world, tmp_path, monkeypatch):
    outside, target = tmp_path / "keep.bin", world["build"] / "before.state"
    outside.write_bytes(b"keep me")
    original_open = os.open

    def substituted_open(path, flags, mode):
        os.link(outside, target)
        return original_open(path, flags, mode)

    monkeypatch.setattr(os, "open", substituted_open)
    with pytest.raises(rl.SetupError, match="one hard link"):
        rl.publish_bytes(target, b"new state", "--save-state FILE")
    assert outside.read_bytes() == b"keep me"


def test_save_state_cannot_replace_the_frame_probes_exe(world, capsys):
    target = world["build"] / "us/ROCK_NEO.EXE"
    target.write_bytes(b"keep the executable")
    fake = Fake()
    rc, _, _ = run_main(world, capsys, fake, "--exe", str(target), "--save-state", "14580", str(target))
    assert rc == 2 and not fake.calls and target.read_bytes() == b"keep the executable"


@pytest.mark.parametrize("extra, what", [
    (("--reads", "20-10"), "--reads 20-10"),
    (("--snaps", "a"), "--snaps a"),
    (("--snaps", "1", "--snap-ram", "0x7e0c0-0x80002"), "--snap-ram 0x7e0c0-0x80002"),
    (("--snap-ram", "0x7e0c0-0x80000"), "--snap-ram needs --snaps"),
])
def test_bad_measurement_options_are_setup_errors(world, capsys, extra, what):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, *extra)
    assert rc != 0 and what in err and fake.calls == []


@pytest.mark.parametrize("probe", ["libsnd_probe.lua", "frame_probe.lua"])
def test_the_probes_vsync_listeners_go_through_the_rotation(probe):
    """Redux leaks Lua stack slots on every event of a plain GPU::Vsync listener (docs/emulator.md, "Redux's limits seen by the
    cross-check"): R5's libsnd probe died of it at vsync ~21,800. Both probes of a recording register through MML_SMOKE.vsync_listener."""
    text = (ROOT / "redux" / probe).read_text()
    assert 'createEventListener("GPU::Vsync"' not in text
    assert "SMOKE.vsync_listener(" in text
