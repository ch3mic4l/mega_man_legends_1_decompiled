"""tools/pc/libsnd_check.py: the replay file, the comparison in each return type's width, the acknowledged list, the output safety
rules, and (when build/pc/pc_sndtest is built) the whole check on a synthetic recording through the real C stubs."""
import json
import shutil
import subprocess
import sys
import types
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import libsnd_check as lc  # noqa: E402
from ninja_state import out_of_date  # noqa: E402

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its tests write the same build/pc/libsnd-pytest/libsnd.json and an autouse fixture removes that directory, so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = pytest.mark.xdist_group("libsnd_pytest_work")

PROGRAM = ROOT / "build/pc/pc_sndtest"


def c(seq, fn, args=(0, 0, 0, 0), v0=0, side="game"):
    return {"seq": seq, "phase": "LOGO/win=0x0/gs=0", "state": "LOGO", "fn": fn, "args": list(args), "ra": 0x80015000, "from": side, "v0": v0}


# one bank: 2 programs, 2 VAGs of 0x1000 bytes (4 transfer calls)
VAB = {"seq": 3, "id": 3, "head": 0x80118000, "form_ok": True, "ver": 7, "fsize": 3616 + 0x2000, "ps": 2, "ts": 16, "vs": 2, "vagtab": 0xC20,
       "vagsum8": 0x2000, "vagn": 2, "hsize": 3616, "changed": 0, "ranges": []}


def doc(calls=None, vabs=None):
    calls = calls if calls is not None else [
        c(1, "SsInit", v0=60),
        c(2, "SpuSetKey", (0, 0xFFFFFF, 0, 0x200), side="lib"),
        c(3, "SsVabOpenHeadSticky", (0x80118000, 3, 0x28000, 0x7F), v0=3),
        c(4, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0), v0=0xFFFFFFFE),
        c(5, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0), v0=0xFFFFFFFE),
        c(6, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0), v0=0xFFFFFFFE),
        c(7, "SsVabTransBodyPartly", (0x80119000, 0x800, 3, 0), v0=3),
        c(8, "SsVabTransCompleted", (1, 0, 0, 0), v0=1),
        c(9, "SsSetReservedVoice", (0xF, 0, 0, 0), v0=15),
        c(10, "SsUtSetReverbType", (2, 0, 0, 0), v0=2),
        c(11, "SsUtKeyOffV", (0x16, 0, 0, 0), v0=0),
        c(12, "SpuGetKeyStatus", (0x20000, 0, 0, 0), v0=0),
        c(13, "SsVabClose", (3, 0, 0, 0), v0=7),
    ]
    return {"schema": 1, "calls": calls, "vabs": vabs if vabs is not None else [VAB]}


def test_signed_takes_the_low_bits_as_two_complement():
    assert lc.signed(0xFFFFFFFE, 16) == -2 and lc.signed(0xFFFE, 16) == -2 and lc.signed(0x7FFF, 16) == 0x7FFF
    assert lc.signed(0xFFFFFF0F, 8) == 15 and lc.signed(0x80, 8) == -128 and lc.signed(0xFFFFFFFF, 32) == -1


def test_the_function_tables_cover_the_36_stubs_once():
    assert len(lc.RETURN_BITS) + len(lc.VOID) == 36 and not set(lc.RETURN_BITS) & set(lc.VOID)
    assert lc.RETURN_BITS["SsSepOpen"] == 16 and lc.RETURN_BITS["SsIsEos"] == 16
    assert lc.RETURN_BITS["SsSeqOpen"] == 16 and "SsSeqPlay" in lc.VOID


def test_game_calls_take_the_seq_pair():
    d = doc([c(1, "SsSeqOpen"), c(2, "SsSeqPlay")])
    assert [x["fn"] for x in lc.game_calls(d)] == ["SsSeqOpen", "SsSeqPlay"]


def test_game_calls_keeps_the_games_own_calls_only_and_refuses_a_foreign_name():
    calls = lc.game_calls(doc())
    assert [x["seq"] for x in calls] == [1] + list(range(3, 14))
    with pytest.raises(lc.SetupError, match="SsPlayBack"):
        lc.game_calls(doc([c(1, "SsPlayBack")]))


def test_replay_text_puts_a_head_line_before_each_open_and_hex_arguments():
    text = lc.replay_text(doc(), lc.game_calls(doc())).splitlines()
    i = text.index("call 3 SsVabOpenHeadSticky 80118000 3 28000 7f")
    assert text[i - 1] == f"head 80118000 2 2 2 {0x2000} {3616 + 0x2000}"
    assert text[0] == "call 1 SsInit 0 0 0 0" and not any(ln.startswith("call 2 ") for ln in text)


def test_replay_text_refuses_an_open_without_a_header_measurement_or_with_a_foreign_form():
    with pytest.raises(lc.SetupError, match="no header measurement"):
        lc.replay_text(doc(vabs=[]), lc.game_calls(doc(vabs=[])))
    bad = dict(VAB, form_ok=False)
    with pytest.raises(lc.SetupError, match="VAB form"):
        lc.replay_text(doc(vabs=[bad]), lc.game_calls(doc(vabs=[bad])))


def test_parse_results():
    assert lc.parse_results("ret 1 void\nret 3 -2\nret 4 15\n") == {1: None, 3: -2, 4: 15}
    for bad in ("ret 1\n", "bogus 1 2\n", "ret x 1\n"):
        with pytest.raises(ValueError):
            lc.parse_results(bad)


def test_compare_uses_each_return_types_width_and_ignores_void_stubs():
    calls = lc.game_calls(doc())
    results = {1: None, 3: 3, 4: -2, 5: -2, 6: -2, 7: 3, 8: 1, 9: 15, 10: 2, 11: 0, 12: 0, 13: None}
    diffs, compared, ignored, missing = lc.compare(calls, results)
    assert diffs == [] and missing == [] and ignored == {"SsInit": 1, "SsVabClose": 1}
    assert compared["SsVabTransBodyPartly"] == 4 and compared["SsVabOpenHeadSticky"] == 1
    results[4] = 0xFFFE            # the same -2 in 16 bits is equal; 0xFFFF is not
    assert lc.compare(calls, results)[0] == []
    results[4] = -1
    (d,), *_ = lc.compare(calls, results)
    assert d[0]["seq"] == 4 and d[1] == -1 and d[2] == -2


def test_compare_reports_missing_and_void_that_returned_a_value():
    calls = lc.game_calls(doc())
    diffs, compared, ignored, missing = lc.compare(calls, {1: None})
    assert 3 in missing
    diffs, compared, ignored, missing = lc.compare(calls[:1], {1: 5})
    assert missing == [1]


def ack_entry(count=2, ours=0, redux=(1,)):
    return {"reason": "stub 0; the game's path is the same", "count": count, "ours": ours, "redux": list(redux) if redux != "nonzero" else redux}


def test_judge_acknowledges_a_listed_count_and_fails_anything_else():
    def d(seq, fn, ours=0, redux=1):
        return (c(seq, fn), ours, redux)

    acks = {"SpuGetKeyStatus": ack_entry()}
    lines, n_ack, n_bad = lc.judge([d(1, "SpuGetKeyStatus"), d(2, "SpuGetKeyStatus")], acks)
    assert (n_ack, n_bad) == (2, 0) and lines[0].startswith("ACK    SpuGetKeyStatus: 2 call(s)")
    lines, n_ack, n_bad = lc.judge([d(1, "SpuGetKeyStatus")], acks)
    assert (n_ack, n_bad) == (0, 1) and lines[0].startswith("DIFF   call #1 SpuGetKeyStatus: ours 0 Redux 1 (listed as 2")
    assert "found 1 such of 1" in lines[0]
    lines, n_ack, n_bad = lc.judge([d(5, "SsUtKeyOffV")], acks)
    assert n_bad == 1 and "call #5 SsUtKeyOffV: ours 0 Redux 1" in lines[0] and "note:  SpuGetKeyStatus is in the acknowledged list" in lines[1]


@pytest.mark.parametrize("ours, redux", [(-1, 1), (5, 1), (0, 0), (0, 2), (0, -1)])
def test_a_difference_outside_the_entry_is_a_diff_even_when_the_count_matches(ours, redux):
    acks = {"SpuGetKeyStatus": ack_entry(count=2)}
    diffs = [(c(1, "SpuGetKeyStatus"), 0, 1), (c(2, "SpuGetKeyStatus"), ours, redux)]
    lines, n_ack, n_bad = lc.judge(diffs, acks)
    # the permitted one alone is one call, the entry says two: nothing is acknowledged
    assert (n_ack, n_bad) == (0, 2), lines
    assert all(ln.startswith("DIFF") for ln in lines)


def test_the_permitted_differences_are_acknowledged_and_the_others_stay_diffs():
    acks = {"SpuGetKeyStatus": ack_entry(count=1)}
    diffs = [(c(1, "SpuGetKeyStatus"), 0, 1), (c(2, "SpuGetKeyStatus"), -1, 1)]
    lines, n_ack, n_bad = lc.judge(diffs, acks)
    assert (n_ack, n_bad) == (1, 1)
    assert lines[0].startswith("ACK    SpuGetKeyStatus: 1 call(s)") and "call #2 SpuGetKeyStatus: ours -1 Redux 1" in lines[1]


def test_the_shipped_list_rejects_a_changed_stub_return_with_the_same_count():
    acks = lc.load_acknowledged(lc.ACK_FILE)
    n = acks["SpuGetKeyStatus"]["count"]
    same = [(c(i, "SpuGetKeyStatus"), 0, 1) for i in range(n)]
    assert lc.judge(same, acks)[1:] == (n, 0)
    changed = [(c(i, "SpuGetKeyStatus"), -1, 1) for i in range(n)]        # the stub now returns -1: the reason no longer holds
    lines, n_ack, n_bad = lc.judge(changed, acks)
    assert (n_ack, n_bad) == (0, n) and all(ln.startswith("DIFF") for ln in lines[:n])


def test_nonzero_permits_any_reference_value_but_zero_and_only_the_listed_stub_value():
    acks = {"SsUtGetVagAddr": ack_entry(count=2, redux="nonzero")}
    ok = [(c(1, "SsUtGetVagAddr"), 0, 0x8D60), (c(2, "SsUtGetVagAddr"), 0, 0x16280)]
    assert lc.judge(ok, acks)[1:] == (2, 0)
    for ours, redux in ((-1, 0x8D60), (0, 0)):
        lines, n_ack, n_bad = lc.judge([ok[0], (c(2, "SsUtGetVagAddr"), ours, redux)], acks)
        assert (n_ack, n_bad) == (0, 2)


def test_the_shipped_acknowledged_list_loads():
    acks = lc.load_acknowledged(lc.ACK_FILE)
    assert set(acks) <= set(lc.RETURN_BITS) and all(a["count"] >= 1 and a["reason"] for a in acks.values())
    assert acks["SpuGetKeyStatus"]["ours"] == 0 and acks["SpuGetKeyStatus"]["redux"] == [1, 3]
    assert "SsUtGetVagAddr" not in acks


@pytest.mark.parametrize("text", [
    "functions: []\n", "other: {}\n", "functions:\n  SsInit:\n    reason: x\n    count: 1\n    ours: 0\n    redux: [1]\n",  # a void stub
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n", "functions:\n  SpuGetKeyStatus:\n    reason: ''\n    count: 1\n    ours: 0\n    redux: [1]\n",
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 0\n    ours: 0\n    redux: [1]\n",
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: true\n    ours: 0\n    redux: [1]\n",
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    ours: 0\n    redux: [1]\n    extra: 1\n", "{",
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n",                                    # no ours / redux
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    ours: 0\n",                    # no redux
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    redux: [1]\n",                  # no ours
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    ours: '0'\n    redux: [1]\n",   # ours not an integer
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    ours: 0\n    redux: []\n",      # an empty list
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    ours: 0\n    redux: any\n",     # not nonzero
    "functions:\n  SpuGetKeyStatus:\n    reason: x\n    count: 1\n    ours: 1\n    redux: [1]\n",     # not a difference
    "functions:\n  SsUtGetVagAddr:\n    reason: x\n    count: 1\n    ours: 0\n    redux: nonzero\n    extra: 1\n",
    "functions:\n  SsUtKeyOffV:\n    reason: x\n    count: 1\n    ours: 99999\n    redux: [1]\n",     # wider than 16 bits
])
def test_a_malformed_acknowledged_list_is_a_setup_error(tmp_path, text):
    p = tmp_path / "a.yaml"
    p.write_text(text)
    with pytest.raises(lc.SetupError):
        lc.load_acknowledged(p)


def test_load_json_refuses_a_foreign_file(tmp_path):
    p = tmp_path / "x.json"
    for text in ("{", "[]", json.dumps({"schema": 3, "calls": [], "vabs": []}), json.dumps({"schema": 1, "calls": []})):
        p.write_text(text)
        with pytest.raises(lc.SetupError):
            lc.load_json(p)


def test_load_json_takes_both_schemas(tmp_path):
    p = tmp_path / "x.json"
    for schema in (1, 2):
        p.write_text(json.dumps({**doc(), "schema": schema}))
        assert lc.load_json(p)["schema"] == schema


def test_write_new_replaces_a_plain_file_and_refuses_a_link(tmp_path):
    p = tmp_path / "a"
    p.write_text("old")
    lc.write_new(p, "new")
    assert p.read_text() == "new"
    outside = tmp_path / "outside"
    outside.write_text("keep")
    link = tmp_path / "l"
    link.symlink_to(outside)
    with pytest.raises(lc.SetupError):
        lc.write_new(link, "x")
    assert outside.read_text() == "keep"
    hard = tmp_path / "h"
    hard.hardlink_to(outside)
    with pytest.raises(lc.SetupError):
        lc.write_new(hard, "x")


def test_main_refuses_paths_outside_build_and_skips_a_missing_recording(capsys, tmp_path):
    assert lc.main(["--out", str(tmp_path / "elsewhere"), "--no-build"]) == 2
    assert "not under" in capsys.readouterr().out
    # an absent capture is a missing local prerequisite: SKIP and exit 0, before any build (no program exists at this path)
    assert lc.main(["--json", str(ROOT / "build" / "pc" / "libsnd-no-such" / "libsnd.json"), "--no-build",
                    "--program", str(ROOT / "build" / "pc" / "libsnd-no-such" / "prog")]) == 0
    out = capsys.readouterr().out
    assert "pc-libsnd: SKIP (" in out and "is missing" in out and "FAIL" not in out


def test_main_skips_a_missing_extract_when_the_recording_needs_it(capsys, tmp_path, monkeypatch):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    j = work / "libsnd.json"
    j.write_text(json.dumps(doc([c(1, "SsUtGetVagAddr", (0, 0, 0, 0), v0=0x1010)])))
    monkeypatch.setattr(lc, "dat_dir", lambda: tmp_path / "no-extract")
    rc = lc.main(["--json", str(j), "--out", str(work), "--no-build", "--program", str(work / "no-such-prog")])
    out = capsys.readouterr().out
    assert rc == 0 and "pc-libsnd: SKIP (no extracted DAT archives" in out


def test_main_keeps_a_malformed_recording_a_setup_error(capsys):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    j = work / "libsnd.json"
    j.write_text("{ not json")
    rc = lc.main(["--json", str(j), "--out", str(work), "--no-build", "--program", str(work / "no-such-prog")])
    out = capsys.readouterr().out
    assert rc == 2 and "setup error" in out and "SKIP" not in out


needs_program = pytest.mark.skipif(not PROGRAM.is_file() or out_of_date("build/pc/pc_sndtest", "build/pc/build.ninja"),
                                   reason="build/pc/pc_sndtest is missing or older than its sources (make pc, or ninja -f build/pc/build.ninja build/pc/pc_sndtest)")


@pytest.fixture(autouse=True)
def scratch():
    yield
    shutil.rmtree(ROOT / "build" / "pc" / "libsnd-pytest", ignore_errors=True)


def run_check(tmp_path, document, *extra):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    (work / "libsnd.json").write_text(json.dumps(document))
    ack = tmp_path / "ack.yaml"
    ack.write_text(yaml.safe_dump({"functions": {}}) if not extra else extra[0])
    r = subprocess.run([sys.executable, str(ROOT / "tools/pc/libsnd_check.py"), "--no-build", "--json", str(work / "libsnd.json"),
                        "--out", str(work), "--acknowledged", str(ack)], capture_output=True, text=True)
    return r.returncode, r.stdout


SEP = [c(1, "SsSetTableSize", (0x80090000, 4, 4, 0)),
       c(2, "SsSepOpen", (0x8013B000, 4, 2, 0), v0=0),
       c(3, "SsSepPlay", (0, 0, 1, 1), v0=0),
       c(4, "SsIsEos", (0, 0, 0, 0), v0=1),
       c(5, "func_80070694", (0, 0, 0x64, 0x64), v0=0),
       c(6, "SsSepClose", (0, 0, 0, 0)),
       c(7, "SsIsEos", (0, 0, 0, 0), v0=0)]


def run_two(tmp_path, first, second):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    (work / "libsnd.json").write_text(json.dumps(first))
    (work / "libsnd-sep.json").write_text(json.dumps(second))
    ack = tmp_path / "ack.yaml"
    ack.write_text(yaml.safe_dump({"functions": {}}))
    r = subprocess.run([sys.executable, str(ROOT / "tools/pc/libsnd_check.py"), "--no-build", "--json", str(work / "libsnd.json"),
                        "--json", str(work / "libsnd-sep.json"), "--out", str(work), "--acknowledged", str(ack)],
                       capture_output=True, text=True)
    return r.returncode, r.stdout


@needs_program
def test_two_recordings_are_replayed_each_on_fresh_stubs(tmp_path):
    # the second recording opens access number 0 again: it only gets 0 if the first one's state was reset
    first = doc([c(1, "SsSetTableSize", (0x80090000, 1, 2, 0)), c(2, "SsSepOpen", (0x8013B000, 4, 2, 0), v0=0)], vabs=[])
    rc, out = run_two(tmp_path, first, doc(SEP, vabs=[]))
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("pc-libsnd: PASS (2 recording(s), 9 game calls replayed, 4 returns compared")
    assert (ROOT / "build/pc/libsnd-pytest/replay-libsnd-sep.out").is_file()


@needs_program
def test_a_difference_in_the_second_recording_is_named_with_its_file(tmp_path):
    bad = [dict(x) for x in SEP]
    bad[3]["v0"] = 0                         # SsIsEos while playing: Redux says 0, the stub 1
    rc, out = run_two(tmp_path, doc(), doc(bad, vabs=[]))
    assert rc == 1 and "call #4 [libsnd-sep] SsIsEos: ours 1 Redux 0" in out


@needs_program
def test_the_whole_check_passes_on_a_recording_the_stubs_reproduce(tmp_path):
    rc, out = run_check(tmp_path, doc())
    assert rc == 0, out
    assert out.splitlines()[-1].startswith("pc-libsnd: PASS (1 recording(s), 12 game calls replayed, 10 returns compared")
    assert out.splitlines()[-1].endswith("Redux's recording: BIOS unknown (not recorded in the JSON))")      # doc() has no `bios` field


@needs_program
def test_the_pass_line_names_the_bios_the_recording_ran_on(tmp_path):
    d = doc()
    d["bios"] = "SCPH-7001 (US) (502224b6)"
    rc, out = run_check(tmp_path, d)
    assert rc == 0 and out.splitlines()[-1].endswith("Redux's recording: BIOS SCPH-7001 (US) (502224b6))")


def test_recorded_bios_wording():
    assert lc.recorded_bios({"bios": "SCPH-7001 (US) (502224b6)"}) == "BIOS SCPH-7001 (US) (502224b6)"
    assert lc.recorded_bios({"bios": "?"}) == "BIOS unknown (Redux printed no start-up line)"
    assert lc.recorded_bios({}) == "BIOS unknown (not recorded in the JSON)"


@needs_program
def test_the_whole_check_fails_with_the_call_number_when_a_return_differs(tmp_path):
    d = doc()
    d["calls"][6]["v0"] = 0xFFFFFFFE         # the 4th transfer call: Redux says "more", the stubs complete the bank
    rc, out = run_check(tmp_path, d)
    assert rc == 1 and "call #7 SsVabTransBodyPartly: ours 3 Redux -2" in out and out.splitlines()[-1].startswith("pc-libsnd: FAIL (1 of")


@needs_program
def test_a_transfer_that_needs_one_call_more_than_the_header_implies_is_caught(tmp_path):
    d = doc()
    d["calls"][5]["v0"] = 3                  # Redux finished a call early
    rc, out = run_check(tmp_path, d)
    assert rc == 1 and "call #6 SsVabTransBodyPartly: ours -2 Redux 3" in out


@needs_program
def test_an_acknowledged_difference_passes_and_a_wrong_count_fails(tmp_path):
    d = doc()
    d["calls"][11]["v0"] = 1                 # SpuGetKeyStatus: Redux 1, stub 0
    ack = yaml.safe_dump({"functions": {"SpuGetKeyStatus": {"reason": "stub returns 0", "count": 1, "ours": 0, "redux": [1]}}})
    rc, out = run_check(tmp_path, d, ack)
    assert rc == 0 and "ACK    SpuGetKeyStatus: 1 call(s)" in out and "1 acknowledged;" in out.splitlines()[-1]
    ack = yaml.safe_dump({"functions": {"SpuGetKeyStatus": {"reason": "stub returns 0", "count": 2, "ours": 0, "redux": [1]}}})
    rc, out = run_check(tmp_path, d, ack)
    assert rc == 1 and "listed as 2" in out and "found 1 such of 1" in out
    # the same count, but the reference value is not one the entry names
    d["calls"][11]["v0"] = 2
    ack = yaml.safe_dump({"functions": {"SpuGetKeyStatus": {"reason": "stub returns 0", "count": 1, "ours": 0, "redux": [1]}}})
    rc, out = run_check(tmp_path, d, ack)
    assert rc == 1 and "DIFF   call #12 SpuGetKeyStatus: ours 0 Redux 2" in out


def test_address_replay_uses_independent_local_size_metadata(monkeypatch):
    sizes = (0, 0x180, 0x280) + (0,) * 253
    key = (2, 2, 3616 + 0x2000, 0x2000)
    monkeypatch.setattr(lc, "local_vag_tables", lambda: {key: {sizes}})
    d = doc(doc()["calls"] + [c(14, "SsUtGetVagAddr", (3, 2, 0, 0), v0=0x28C00)])
    text = lc.replay_text(d, lc.game_calls(d))
    assert "vag 0 0\nvag 1 384\nvag 2 640\n" in text
    assert lc.sample_sizes(VAB) == sizes
    monkeypatch.setattr(lc, "local_vag_tables", lambda: {})
    with pytest.raises(lc.SetupError, match="no extracted DAT archives under extract/us/disc/CDDATA/DAT"):
        lc.sample_sizes(VAB)
    monkeypatch.setattr(lc, "local_vag_tables", lambda: {key: {sizes, (0, 1, 1023) + (0,) * 253}})
    with pytest.raises(lc.SetupError, match="matched 2"):
        lc.sample_sizes(VAB)


def test_local_size_tables_parse_and_deduplicate_synthetic_headers(tmp_path, monkeypatch):
    import mmlarc
    from types import SimpleNamespace

    dat = tmp_path / "extract/us/disc/CDDATA/DAT"
    dat.mkdir(parents=True)
    (dat / "TEST.BIN").write_bytes(b"synthetic archive placeholder")
    head = bytearray(0xE20)  # two stored program tone tables
    head[12:16] = (0xE20 + 0x2000).to_bytes(4, "little")
    head[18:20] = (2).to_bytes(2, "little")
    head[22:24] = (2).to_bytes(2, "little")
    head[0xC22:0xC24] = (384).to_bytes(2, "little")
    head[0xC24:0xC26] = (640).to_bytes(2, "little")
    chunk = lambda kind, data: SimpleNamespace(header=SimpleNamespace(type=kind), payload=data)
    monkeypatch.setattr(mmlarc, "walk_archive", lambda data: [chunk(4, head), chunk(5, head),
                                                          chunk(5, head), chunk(5, head[:32])])
    monkeypatch.setattr(lc, "ROOT", tmp_path)
    lc.local_vag_tables.cache_clear()
    try:
        sizes = (0, 384, 640) + (0,) * 253
        assert lc.local_vag_tables() == {(2, 2, 0xE20 + 0x2000, 0x2000): {sizes}}
    finally:
        lc.local_vag_tables.cache_clear()


def test_local_vab_payload_skips_the_sector_pad(monkeypatch, tmp_path):
    """The stored payload pads the head to a sector: the logical VAB is the head, then the body from the next sector, whole."""
    from types import SimpleNamespace
    import mmlarc
    dat = tmp_path / "extract/us/disc/CDDATA/DAT"
    dat.mkdir(parents=True)
    (dat / "TEST.BIN").write_bytes(b"synthetic archive placeholder")
    body = bytes(range(1, 65)) * 8                  # 512 bytes, one VAG of 64 units, no zero byte
    head = bytearray(0xC20)                         # one stored program: head 0xC20, so the body starts at 0x1000
    put(head, 12, 0xC20 + len(body), 4)
    put(head, 18, 1, 2)
    put(head, 22, 1, 2)
    put(head, 0xA22, 64, 2)
    stored = bytes(head) + bytes(0x1000 - 0xC20) + body + bytes(0x800 - len(body))
    chunk = SimpleNamespace(header=SimpleNamespace(type=5), payload=stored)
    monkeypatch.setattr(mmlarc, "walk_archive", lambda data: [chunk])
    monkeypatch.setattr(lc, "ROOT", tmp_path)
    lc.local_vab_payloads.cache_clear()
    try:
        found = lc.local_vab_payloads()[(1, 1, 0xC20 + len(body), len(body))]
    finally:
        lc.local_vab_payloads.cache_clear()
    assert list(found.values()) == [bytes(head) + body]


@needs_program
def test_replay_applies_sample_sizes_before_open(tmp_path):
    replay_in, replay_out = tmp_path / "vab.in", tmp_path / "vab.out"
    replay_in.write_text("head 80118000 2 2 2 8192 11808\n"
                         "vag 1 384\nvag 2 640\n"
                         "call 1 SsVabOpenHeadSticky 80118000 3 28000 0\n"
                         "call 2 SsUtGetVagAddr 3 2 0 0\n")
    r = subprocess.run([str(PROGRAM), "--replay", str(replay_in), str(replay_out)], capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    assert lc.parse_results(replay_out.read_text()) == {1: 3, 2: 0x28C00}


# The bank replay (D9 S12) on a built-in bank and score, as pc_sndtest's own test_replay_synthetic builds them: one tone (VAG 1,
# 64 bytes), one SEP record that keys note 60 on at delta 0, off 2 ticks later, and ends 2 ticks after that. Natively the note is
# dispatched in tick 1, its off in tick 2 and the end in tick 4; each tick's keys reach the SPU at the next tick's start (D9 S18):
# voice 0 on in tick 2, off in tick 3, off again in tick 5.
def put(b, off, v, n):
    b[off:off + n] = v.to_bytes(n, "little")


def bank_vh():
    vh = bytearray(0xC20)
    vh[0:4] = b"pBAV"
    put(vh, 12, 0xC20 + 64, 4)
    put(vh, 18, 1, 2)
    put(vh, 22, 1, 2)
    vh[24], vh[25], vh[0x20], vh[0x21], vh[0x24] = 127, 64, 1, 127, 64
    t = 0x820
    vh[t + 2], vh[t + 3], vh[t + 4], vh[t + 7], vh[t + 12], vh[t + 13] = 127, 64, 60, 127, 2, 12
    put(vh, t + 22, 1, 2)
    put(vh, 0xA22, 8, 2)
    return bytes(vh)


def bank_sep():
    events = bytes([0, 0x90, 60, 127, 2, 60, 0, 2, 0xFF, 0x2F, 0])
    r = bytearray(13)
    r[3], r[4], r[5], r[6], r[7], r[8], r[12] = 60, 0x0F, 0x42, 0x40, 4, 2, len(events)
    return b"pQES\0\0" + bytes(r) + events


BANK_VAB = {"seq": 1, "id": 0, "head": 0x80100000, "form_ok": True, "ver": 7, "fsize": 0xC20 + 64, "ps": 1, "ts": 1, "vs": 1,
            "vagtab": 0xA20, "vagsum8": 64, "vagn": 1, "hsize": 0xC20, "changed": 0, "ranges": []}


def key(seq, ra, mask):
    k = c(seq, "SpuSetKey", (1 if ra != lc.SEP_RA_TICK_OFF else 0, mask, 0, 0), side="lib")
    k["ra"] = ra
    return k


def bank_doc(off3=1, eos=(1, 1, 1, 0)):
    """The recording the native replay reproduces: tick N is the pair (key off, key on) of library SpuSetKey calls, a game SsIsEos
    poll after each of the first four ticks (`eos` its answers); `off3` the recorded key-off mask of tick 3. Tick 5 writes the end of the score
    (tick 4) and keys off voice 0 again: rule K, every voice the score keyed (docs/sound-d9-alloc.md)."""
    calls = [c(1, "SsVabOpenHeadSticky", (0x80100000, 0, 0x2000, 0), v0=0),
             c(2, "SsSetTableSize", (0, 4, 4, 0)),
             c(3, "SsSetReservedVoice", (3, 0, 0, 0), v0=3),
             c(4, "SsSepOpen", (0x80150000, 0, 1, 0), v0=0),
             c(6, "SsSepPlay", (0, 0, 1, 1))]
    offs, ons = (0, 0, off3, 0, 1), (0, 1, 0, 0, 0)
    seq = 10
    for i in range(5):
        calls += [key(seq, lc.SEP_RA_TICK_OFF, offs[i]), key(seq + 1, lc.SEP_RA_TICK_ON, ons[i])]
        calls += [c(seq + 2, "SsIsEos", (0, 0, 0, 0), v0=eos[i])] if i < len(eos) else []
        seq += 3
    return {"schema": 1, "calls": calls, "vabs": [dict(BANK_VAB)]}


def run_bank(monkeypatch, capsys, tmp_path, document, ack=None, *extra):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    (work / "libsnd.json").write_text(json.dumps(document))
    a = tmp_path / "ack.yaml"
    # The returns replay has no ticks, so its last SsIsEos still answers 1 (playing); the bank replay is the one that judges it.
    a.write_text(yaml.safe_dump(dict(ack or {}, functions={"SsIsEos": {"reason": "t", "count": 1, "ours": 1, "redux": [0]}})))
    files = {lc.bank_name(BANK_VAB): bank_vh(), lc.score_name(document["calls"][3]): bank_sep()}
    monkeypatch.setattr(lc, "bank_files", lambda d: (files, ""))
    rc = lc.main(["--no-build", "--json", str(work / "libsnd.json"), "--out", str(work), "--acknowledged", str(a), *extra])
    return rc, capsys.readouterr().out


TICK3_DROPPED = "tick 3: native off 000001 on 000000, recorded off 000000 on 000000"


@needs_program
def test_the_bank_replay_passes_a_recording_it_reproduces(monkeypatch, capsys, tmp_path):
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc())
    assert rc == 0 and "pc-libsnd: PASS" in out and "DIFF" not in out, out
    assert "natural ends recorded: 1" in out


@needs_program
def test_a_dropped_key_off_fails_the_command(monkeypatch, capsys, tmp_path):
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(off3=0))
    assert rc == 1 and "pc-libsnd: FAIL" in out and "DIFF   bank libsnd tick: 1 difference(s)" in out, out


@pytest.mark.parametrize("eos", [(1, 0, 0, 0), (1, 1, 0, 0), (1, 1, 1, 1)])
@needs_program
def test_an_eos_one_tick_off_fails_the_command(monkeypatch, capsys, tmp_path, eos):
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(eos=eos))
    assert rc == 1 and "pc-libsnd: FAIL" in out and "DIFF   bank libsnd eos:" in out, out


@needs_program
def test_the_bank_diagnostic_reports_and_passes(monkeypatch, capsys, tmp_path):
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(off3=0), None, "--bank-diagnostic")
    assert rc == 0 and "INFO   bank libsnd tick: 1 difference(s)" in out and "DIFF" not in out, out


@needs_program
def test_a_bank_entry_acknowledges_its_exact_identities_only(monkeypatch, capsys, tmp_path):
    # The identity is the whole line: tick 3's native key-off mask 1 against the recorded mask 0.
    good = {"count": 1, "digest": lc.bank_digest([TICK3_DROPPED]), "reason": "test"}
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(off3=0), {"bank": {"libsnd": {"tick": good}}})
    assert rc == 0 and "ACK    bank libsnd tick: 1" in out, out
    bad = dict(good, digest=lc.bank_digest(["tick 4: native off 000000 on 000000, recorded off 000000 on 000000"]))
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(off3=0), {"bank": {"libsnd": {"tick": bad}}})
    assert rc == 1 and "DIFF   bank libsnd tick" in out, out
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(), {"bank": {"libsnd": {"tick": good}}})
    assert rc == 0 and "no longer differs" in out, out


@needs_program
def test_another_mask_at_an_acknowledged_tick_fails_the_command(monkeypatch, capsys, tmp_path):
    """r2 P1: the acknowledgment of tick 3 with the recorded key-off mask 0 does not admit tick 3 with the recorded mask 2: same
    position, another value, so the identity (and the digest) differ and the difference is not acknowledged."""
    good = {"count": 1, "digest": lc.bank_digest([TICK3_DROPPED]), "reason": "test"}
    rc, out = run_bank(monkeypatch, capsys, tmp_path, bank_doc(off3=2), {"bank": {"libsnd": {"tick": good}}})
    assert rc == 1 and "DIFF   bank libsnd tick: 1 difference(s)" in out and "ACK    bank libsnd tick" not in out, out
    other = lc.bank_digest(["tick 3: native off 000001 on 000000, recorded off 000002 on 000000"])
    assert f"digest {other} (listed as 1 digest {good['digest']})" in out, out


def trace_of(voices=(), attrs=(), plays=()):
    return {"ticks": [], "voices": list(voices), "attrs": list(attrs), "plays": list(plays), "eos_wants": [], "summary": None}


def voice_doc(addr=0x1010, pitch=0x1000):
    d = {"schema": 2, "calls": [key(1, lc.SEP_RA_TICK_OFF, 0), key(2, lc.SEP_RA_TICK_ON, 1)],
         "keys": [{"frame": 5, "on": True, "mask": 1, "inner": 2, "pc": 0}],
         "voices": [{"frame": 5, "voice": 0, "key": 0, "vl": 0x3FFF, "vr": 0x3FFF, "pitch": pitch, "addr": addr, "adsr1": 0x80FF,
                     "adsr2": 0x1FC0, "repeat": 0}]}
    return d


NATIVE_VOICE = (1, 0, 0x1010, 0x1000, 0x80FF, 0x1FC0, 0x3FFF, 0x3FFF)


@pytest.mark.parametrize("addr,pitch,n", [(0x1010, 0x1000, 0), (0x1020, 0x1000, 1), (0x1010, 0x0800, 1)])
def test_a_sequencer_voice_differing_only_in_address_or_pitch_is_a_diff(addr, pitch, n):
    diffs, notes = lc.bank_diffs(voice_doc(addr, pitch), trace_of([NATIVE_VOICE]), {})
    assert [d[0] for d in diffs] == ["voice"] * n and all(d[1] == d[2] and d[1].startswith("tick 1 voice 0: ") for d in diffs)
    assert all(f"recorded start {addr:x} pitch {pitch:x}" in d[1] for d in diffs)
    assert "sequencer voices compared: 1" in notes[0]


def test_an_se_whose_programmed_start_differs_from_the_requested_address_is_a_diff():
    x = {"seq": 7, "on": 1, "addr": 0x1010, "start": 0x1010, "pitch": 0x1000, "adsr1": 0x80FF, "adsr2": 0x1FC0, "vl": 0x3FFF,
         "vr": 0x3FFF, "want_on": 1, "want_addr": 0x1010, "want_start": 0x1000, "want_pitch": 0x1000, "want_adsr1": 0x80FF,
         "want_adsr2": 0x1FC0, "want_vl": 0x3FFF, "want_vr": 0x3FFF, "bad": True}
    diffs, _ = lc.bank_diffs({"calls": []}, trace_of(attrs=[x]), {})
    assert [d[0] for d in diffs] == ["se"] and diffs[0][1] == diffs[0][2] and diffs[0][1].startswith("call #7: ")
    assert "start 1010" in diffs[0][1] and "start 1000" in diffs[0][1]


SE_VAG = 0x2000  # the native SsUtGetVagAddr(0, 1) of BANK_VAB: the first sample's SPU address


def se_doc(start=SE_VAG, pitch=0x1000):
    """bank_doc with one game SE: SsUtGetVagAddr (recorded = native), SpuSetKeyOnWithAttr in frame 3, the library's key on of voice 4
    (SEP_RA_SE_ON), and the voice record of that frame: the programmed start `start` and pitch `pitch` the replay expects."""
    d = bank_doc()
    d["schema"] = 2
    attr = c(8, "SpuSetKeyOnWithAttr", (0x801F0000, 0, 0, 0))
    attr["frame"] = 3
    d["calls"][5:5] = [c(7, "SsUtGetVagAddr", (0, 1, 0, 0), v0=SE_VAG), attr, key(9, lc.SEP_RA_SE_ON, 1 << 4)]
    d["voices"] = [{"frame": 3, "voice": 4, "key": -1, "vl": 0x3FFF, "vr": 0x3FFF, "pitch": pitch, "addr": start,
                    "adsr1": 0x80FF, "adsr2": 0x1FC0, "repeat": 0}]
    return d


def run_se(monkeypatch, capsys, tmp_path, document):
    # The returns replay sizes the VAB's one sample from the VH table (in 8-byte units, entry 0 unused); no extract needed.
    monkeypatch.setattr(lc, "sample_sizes", lambda v: (0, 8))
    return run_bank(monkeypatch, capsys, tmp_path, document)


@needs_program
def test_the_c_replay_passes_an_se_programmed_where_it_was_requested(monkeypatch, capsys, tmp_path):
    rc, out = run_se(monkeypatch, capsys, tmp_path, se_doc())
    assert rc == 0 and "pc-libsnd: PASS" in out and "DIFF" not in out, out
    assert "1 SE key ons (0 differ)" in out and "SE key ons 1: 1 same voice and address, 0 differ" in out, out


@needs_program
def test_the_c_replay_fails_an_se_whose_recorded_start_differs_from_the_requested_address(monkeypatch, capsys, tmp_path):
    """The requested address (SsUtGetVagAddr, recorded = native) and the programmed start the recording expects (0x10 later) are
    independent: the C driver programs the requested one, compares it with the expected start, and the command fails."""
    rc, out = run_se(monkeypatch, capsys, tmp_path, se_doc(start=SE_VAG + 0x10))
    assert rc == 1 and "pc-libsnd: FAIL" in out and "DIFF   bank libsnd se: 1 difference(s)" in out, out
    assert "1 SE key ons (1 differ)" in out, out


@needs_program
def test_the_c_replay_fails_an_se_whose_pitch_alone_differs(monkeypatch, capsys, tmp_path):
    """Same voice, address and start; only the expected pitch (the attr line's WANTPITCH) differs from the one the C driver
    programs from the record."""
    orig = lc.bank_text

    def other_pitch(doc, files):
        lines = orig(doc, files).split("\n")
        assert sum(ln.startswith("attr ") and ln.endswith(" 2000 1000") for ln in lines) == 1, lines
        return "\n".join(ln[:-len("1000")] + "2000" if ln.startswith("attr ") else ln for ln in lines)

    monkeypatch.setattr(lc, "bank_text", other_pitch)
    rc, out = run_se(monkeypatch, capsys, tmp_path, se_doc())
    assert rc == 1 and "pc-libsnd: FAIL" in out and "DIFF   bank libsnd se: 1 difference(s)" in out, out
    assert "1 SE key ons (1 differ)" in out, out
    log = (ROOT / "build" / "pc" / "libsnd-pytest" / "bank-libsnd.trace").read_text()
    assert " mismatch want on 000010 addr 2000 start 2000 pitch 2000 " in log and "start 2000 pitch 1000 adsr1" in log, log


def test_a_stop_between_polls_is_not_a_natural_end():
    calls = [c(1, "SsSepPlay", (0, 0, 1, 1)), key(2, lc.SEP_RA_TICK_ON, 0), c(3, "SsIsEos", v0=1),
             key(4, lc.SEP_RA_TICK_ON, 0), c(5, "SsIsEos", v0=0)]
    assert lc.eos_transitions({"calls": calls}) == [(0, 0, 1, 2, 5)]
    stopped = calls[:4] + [c(4, "SsSepStop", (0, 0, 0, 0))] + calls[4:]
    stopped[4]["seq"] = 4.5
    assert lc.eos_transitions({"calls": stopped}) == []


def test_sep_records_counts_whole_records_only():
    one = bank_sep()
    assert lc.sep_records(one) == 1
    two = one + one[6:]
    assert lc.sep_records(two) == 2
    assert lc.sep_records(one[:-1]) is None and lc.sep_records(one + b"\0") is None


def test_score_key_is_address_bank_and_count(monkeypatch, tmp_path):
    """SsSepOpen(addr, vab_id, seq_num): the same address and bank with another count is another score (m_op01b, m_gover)."""
    import mmlarc

    assert {k[2] for k in lc.KNOWN_SCORES if k[:2] == (0x8013B000, 4)} == {1, 2}
    body = bank_sep()
    chunk = types.SimpleNamespace(header=types.SimpleNamespace(type=8, size=len(body), path="..\\sound\\x\\m_t.sep"), payload=body)
    (tmp_path / "T.BIN").write_bytes(b"")
    monkeypatch.setattr(lc, "dat_dir", lambda: tmp_path)
    monkeypatch.setattr(mmlarc, "walk_archive", lambda data: [chunk])
    monkeypatch.setattr(lc, "KNOWN_SCORES", {(0x80150000, 0, 1): ("T.BIN", 0, len(body), "m_t.sep"),
                                             (0x80150000, 0, 2): ("T.BIN", 0, len(body), "m_t.sep")})
    assert lc.score_payload(0x80150000, 0, 1) == body
    assert lc.score_payload(0x80150000, 1, 1) is None
    with pytest.raises(lc.SetupError, match="2 sequences"):
        lc.score_payload(0x80150000, 0, 2)


def test_score_names_differ_per_open():
    a, b = c(5, "SsSepOpen", (0x8013B000, 4, 2, 0), v0=0), c(9, "SsSepOpen", (0x8013B000, 4, 1, 0), v0=0)
    assert lc.score_name(a) != lc.score_name(b)


# ---- --require-evidence: the D9 S13 acceptance cannot succeed on an empty comparison ----

def test_required_evidence_makes_a_missing_recording_a_failure_and_the_smoke_stays_a_skip(capsys):
    args = ["--json", str(ROOT / "build" / "pc" / "libsnd-no-such" / "libsnd.json"), "--no-build",
            "--program", str(ROOT / "build" / "pc" / "libsnd-no-such" / "prog")]
    assert lc.main(args) == 0 and "pc-libsnd: SKIP (" in capsys.readouterr().out
    assert lc.main(args + ["--require-evidence"]) == 1
    out = capsys.readouterr().out
    assert "pc-libsnd: FAIL (required evidence missing:" in out and "is missing" in out and "SKIP" not in out


def test_required_evidence_makes_a_missing_extract_a_failure(capsys, tmp_path, monkeypatch):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    j = work / "libsnd.json"
    j.write_text(json.dumps(doc([c(1, "SsUtGetVagAddr", (0, 0, 0, 0), v0=0x1010)])))
    monkeypatch.setattr(lc, "dat_dir", lambda: tmp_path / "no-extract")
    args = ["--json", str(j), "--out", str(work), "--no-build", "--program", str(work / "no-such-prog")]
    assert lc.main(args) == 0 and "SKIP" in capsys.readouterr().out
    assert lc.main(args + ["--require-evidence"]) == 1
    out = capsys.readouterr().out
    assert "pc-libsnd: FAIL (required evidence missing: no extracted DAT archives" in out and "SKIP" not in out


def test_the_gover_acknowledged_list_loads_with_the_exact_known_counts():
    acks = lc.load_acknowledged(ROOT / "config" / "pc_libsnd_gover_acknowledged.yaml")
    assert {k: (e["count"], e["ours"], e["redux"]) for k, e in acks.items()} == {"SpuGetKeyStatus": (403, 0, [1, 3]), "SsIsEos": (73, 1, [0])}


def evidence_doc():
    """bank_doc with one sequencer voice record: all the evidence the mode asks for (tick 2's key on, call 14, keys voice 0)."""
    d = bank_doc()
    d["schema"] = 2
    d["keys"] = [{"frame": 5, "on": True, "mask": 1, "inner": 14, "pc": 0}]
    d["voices"] = [{"frame": 5, "voice": 0, "key": 0, "vl": 0x3FFF, "vr": 0x3FFF, "pitch": 0x1000, "addr": 0x1010, "adsr1": 0x80FF,
                    "adsr2": 0x1FC0, "repeat": 0}]
    return d


def run_evidence(monkeypatch, capsys, tmp_path, document, *extra):
    """The check under --require-evidence --bank-diagnostic on a bank fixture (the diagnostic flag must not relax the evidence): the
    list acknowledges the one return the tickless replay gets wrong, when the recording has that return, so a FAIL is the evidence's."""
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    (work / "libsnd.json").write_text(json.dumps(document))
    polls = [x for x in document["calls"] if x["fn"] == "SsIsEos"]
    functions = {"SsIsEos": {"reason": "t", "count": 1, "ours": 1, "redux": [0]}} if polls and polls[-1]["v0"] == 0 else {}
    a = tmp_path / "ack.yaml"
    a.write_text(yaml.safe_dump({"functions": functions}))
    files = {lc.bank_name(BANK_VAB): bank_vh(), lc.score_name(bank_doc()["calls"][3]): bank_sep()}
    monkeypatch.setattr(lc, "bank_files", lambda d: (files, ""))
    rc = lc.main(["--no-build", "--json", str(work / "libsnd.json"), "--out", str(work), "--acknowledged", str(a), "--bank-diagnostic",
                  *extra])
    return rc, capsys.readouterr().out


@needs_program
def test_required_evidence_passes_when_everything_was_really_compared(monkeypatch, capsys, tmp_path):
    rc, out = run_evidence(monkeypatch, capsys, tmp_path, evidence_doc(), "--require-evidence")
    assert rc == 0, out
    assert "pc-libsnd: PASS (" in out and "EVIDENCE MISSING" not in out
    assert "required evidence libsnd:" in out and "native EOS 1" in out and "recorded sequencer voice record 1" in out


@needs_program
def test_required_evidence_fails_with_no_compared_return_where_the_smoke_passes(tmp_path, monkeypatch, capsys):
    only_void = doc([c(1, "SsInit", v0=60), c(2, "SsSetStereo"), c(3, "SsSetMVol", (127, 127, 0, 0))], vabs=[])
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    (work / "libsnd.json").write_text(json.dumps(only_void))
    a = tmp_path / "ack.yaml"
    a.write_text(yaml.safe_dump({"functions": {}}))
    args = ["--no-build", "--json", str(work / "libsnd.json"), "--out", str(work), "--acknowledged", str(a)]
    assert lc.main(args) == 0 and "0 returns compared" in capsys.readouterr().out      # the old behaviour, kept for the smoke
    assert lc.main(args + ["--require-evidence"]) == 1
    out = capsys.readouterr().out
    assert "EVIDENCE MISSING libsnd: no return compared" in out and "EVIDENCE MISSING libsnd: no bank replay" in out and "PASS" not in out


@needs_program
def test_required_evidence_fails_when_the_bank_replay_is_absent(monkeypatch, capsys, tmp_path):
    work = ROOT / "build" / "pc" / "libsnd-pytest"
    work.mkdir(parents=True, exist_ok=True)
    (work / "libsnd.json").write_text(json.dumps(doc()))
    a = tmp_path / "ack.yaml"
    a.write_text(yaml.safe_dump({"functions": {}}))
    monkeypatch.setattr(lc, "bank_files", lambda d: (None, "the fixture has no bank"))
    args = ["--no-build", "--json", str(work / "libsnd.json"), "--out", str(work), "--acknowledged", str(a)]
    assert lc.main(args) == 0 and "pc-libsnd: PASS (" in capsys.readouterr().out
    assert lc.main(args + ["--require-evidence"]) == 1
    out = capsys.readouterr().out
    assert "EVIDENCE MISSING libsnd: no bank replay" in out and "pc-libsnd: FAIL (required evidence missing:" in out


def no_recorded_key_on(d):
    for x in d["calls"]:
        if x["from"] == "lib" and x["ra"] == lc.SEP_RA_TICK_ON:
            x["args"][1] = 0


def no_recorded_voice(d):
    d["voices"] = []


def no_natural_end(d):
    for x in d["calls"]:
        if x["fn"] == "SsIsEos":
            x["v0"] = 1


@needs_program
@pytest.mark.parametrize("damage,what", [(no_recorded_key_on, "recorded sequencer key on"), (no_recorded_voice, "recorded sequencer voice record"),
                                         (no_natural_end, "recorded natural end")])
def test_required_evidence_fails_on_a_recording_without_keys_voices_or_an_end(monkeypatch, capsys, tmp_path, damage, what):
    d = evidence_doc()
    damage(d)
    rc, out = run_evidence(monkeypatch, capsys, tmp_path, d, "--require-evidence")
    assert rc == 1 and f"EVIDENCE MISSING libsnd: no {what}" in out and "PASS" not in out and "pc-libsnd: FAIL (required evidence missing:" in out
    rc, out = run_evidence(monkeypatch, capsys, tmp_path, d)
    assert rc == 0 and "pc-libsnd: PASS (" in out


@needs_program
@pytest.mark.parametrize("strip,what", [(lambda t: dict(t, ticks=[]), "native sequencer key on"), (lambda t: dict(t, voices=[]), "native sequencer voice record"),
                                        (lambda t: dict(t, plays=[p for p in t["plays"] if p[0] != "eos"]), "native EOS")])
def test_required_evidence_fails_on_a_native_replay_without_keys_voices_or_an_eos(monkeypatch, capsys, tmp_path, strip, what):
    real = lc.parse_trace
    monkeypatch.setattr(lc, "parse_trace", lambda text: strip(real(text)))
    rc, out = run_evidence(monkeypatch, capsys, tmp_path, evidence_doc(), "--require-evidence")
    assert rc == 1 and f"EVIDENCE MISSING libsnd: no {what}" in out and "PASS" not in out


# --- D9 S21: the loop rewinds of the bank replay ---------------------------------------------------------------------------------

def test_parse_trace_reads_rewind_lines():
    t = lc.parse_trace("rewind 4441 0 0 1\nrewind 7513 0 0 2\n")
    assert t["rewinds"] == [(4441, 0, 0, 1), (7513, 0, 0, 2)]


def test_rewind_lines_place_each_rewind_against_the_recorded_key_ons():
    rec = [(10, 0, 1), (20, 0, 2), (30, 0, 1), (40, 0, 2)]
    same = lc.rewind_lines(rec, list(rec), [(25, 0, 0, 1)])
    assert len(same) == 1 and "rewind 1 of access 0 sequence 0 at native tick 25: last key on before it native tick 20 recorded 20; " \
        "first after it native tick 30 recorded 30: on Redux's tick (+0); the 2 key ons to the end: native minus recorded tick +0 x2, " \
        "2 on the recorded voice" == same[0]
    late = [(10, 0, 1), (20, 0, 2), (31, 0, 1), (41, 0, 4)]
    out = lc.rewind_lines(rec, late, [(25, 0, 0, 1)])
    assert "first after it native tick 31 recorded 30: Redux's tick +1" in out[0] and "+1 x2, 1 on the recorded voice" in out[0]
    assert lc.rewind_lines(rec, rec, [(45, 0, 0, 1)])[0].endswith("no paired key on after it")
