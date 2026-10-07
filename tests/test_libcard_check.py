"""tools/pc/libcard_check.py (`make pc-libcard`, docs/pc-port.md "T5: replay check"): the replay program's carried state and sink lists on hand-written (masks in decimal)
inputs, the judge's rules on synthetic logs (an asynchronous unit, the start check and its lag subset, the error reported once), the acknowledged
list's validation, and, when build/pc/pc_cardtest and the retained captures exist, the real tool: the design's table, the counts, the seven changed
HLEs. No card bytes, no game data: numbers and names only. Run with `--basetemp` outside the repository."""
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import libcard_check as lc  # noqa: E402

PROGRAM = ROOT / "build/pc/pc_cardtest"
READY, BUSY = 0x4000, 0x2000
OPENBIOS = ROOT / "build/pc/libcard-old"
needs_program = pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_cardtest is not built (make pc-libcard builds it)")
needs_captures = pytest.mark.skipif(not (OPENBIOS / "present.log").is_file() or not PROGRAM.is_file(),
                                    reason="the retained OpenBIOS captures or pc_cardtest are missing")


def words(mask):
    return [READY if mask & (1 << i) else BUSY for i in range(8)]


def run(tmp_path, text, mutant=None):
    """The replay program on a hand-written (masks in decimal) input; the parsed output."""
    inp, out = tmp_path / "in.txt", tmp_path / "out.txt"
    inp.write_text(text)
    with open(tmp_path / "log.txt", "w") as log:
        lc.run_program(PROGRAM, inp, out, log, mutant)
    return lc.parse_out(out.read_text())


HEAD = "libcard-replay 1\nslot 1 fresh\nslot 2 none\nop 0 s=- e=- setup\n"


# ---- the program: the carried state, the two reset lists ----------------------------------------------------------------------------------

@needs_program
def test_an_async_calls_deliveries_reach_its_wait(tmp_path):
    o = run(tmp_path, HEAD + "op 1 s=0 e=- bu_init\nop 2 s=- e=- info 0\nop 3 s=- e=- wait 255\n")
    # inside the unit the model keeps its own state: the info's own end vector is the delivered one, the wait takes both IOE events
    assert o[2]["ret"] == 1 and o[2]["end"] & 0x11 == 0x11
    assert o[3]["mask"] == 0x11 and o[3]["hits"] == 2 and sorted(o[3]["seen"]) == [0, 4] and o[3]["end"] == 0


@needs_program
def test_the_start_vector_is_reported_once_and_the_replay_resumes_from_the_logged_one(tmp_path):
    # step 1 is told the log ended with 0x11 ready: the model ended with 0, so it is set (sync bit 1) and step 2 starts from the log's state
    o = run(tmp_path, HEAD + "op 1 s=0 e=17 pass\nop 2 s=17 e=- peek 255\nop 3 s=0 e=- peek 255\n")
    assert o[1]["end"] == 0 and o[1]["sync"] & 2
    assert o[2]["start"] == 0x11 and o[2]["ret"] == 1 and not o[2]["sync"] & 1
    # step 3 is told 0: the model had 0x11, the program reports it (start field) and sets the logged vector
    assert o[3]["start"] == 0x11 and o[3]["sync"] & 1 and o[3]["ret"] == 0


@needs_program
def test_the_two_reset_lists_are_recorded_apart(tmp_path):
    o = run(tmp_path, HEAD + "op 1 s=0 e=- bu_init\n")
    sw = {(c, s) for c, s in o[1]["v"]}
    assert len(o[1]["v"]) == 4 and {c for c, _ in sw} == {lc.SW_CLASS}
    assert o[1]["i"] and {c for c, _ in o[1]["i"]} == {lc.HW_CLASS}


@needs_program
def test_internal_via_vector_puts_the_hardware_pairs_in_the_vector_list(tmp_path):
    o = run(tmp_path, HEAD + "op 1 s=0 e=- bu_init\n", "internal-via-vector")
    assert any(c == lc.HW_CLASS for c, _ in o[1]["v"]) and o[1]["i"] == []


# ---- the judge on synthetic logs ----------------------------------------------------------------------------------------------------------

def step(tag, fname, args=()):
    return {"tag": tag, "fname": fname, "args": list(args), "pre": [], "fill": [], "look": [], "hashes": []}


def log(start, end, ret=None, wait=None, kb=()):
    return SimpleNamespace(evs_call=words(start), evs_idle=words(end), ret=(ret,) if ret is not None else None, wait=wait, kb=list(kb), hashes={},
                           mem={}, args=[0])


def out(start, end, ret=None, mask=0, seen=(), v=()):
    return dict(ret=ret, start=start, end=end, sync=0, v=list(v), i=[], mask=mask, hits=len(seen), seen=list(seen), dst=0, dent=0)


def sw_pairs():
    return [(lc.SW_CLASS, s) for s in (0x4, 0x8000, 0x2000, 0x100)]


def test_an_async_unit_is_judged_at_its_wait_and_its_own_vector_is_counted():
    plan = [step("i", "_card_info", [0]), step("w", "r_wait_all", [1, 2, 0xFF])]
    logs = [log(0x00, 0x00, ret=1), log(0x00, 0x00, ret=0x11, wait=dict(mask=0x11, hits=2, seen=[0, 4], rounds=1))]
    outs = {0: out(0, 0x11, ret=1), 1: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 4])}
    res = lc.judge(plan, logs, outs)
    assert [r.status for r in res] == ["ack", "pass"] and res[0].acks == ["async-own-vector"]


def test_inside_a_unit_the_start_check_is_a_lag_subset():
    plan = [step("i", "_card_info", [0]), step("p", "peek")]
    plan[1]["fname"] = "r_peek"
    plan[1]["args"] = [100, 0xFF]
    # the log lags (nothing ready yet) while the model has delivered: a subset, no problem
    ok = lc.judge(plan, [log(0, 0, ret=1), log(0x00, 0x11, ret=0)], {0: out(0, 0x11, ret=1), 1: out(0x11, 0x11, ret=0)})
    assert ok[1].status == "pass"
    # the log has an event the model lacks: reported
    bad = lc.judge(plan, [log(0, 0, ret=1), log(0x40, 0x40, ret=7)], {0: out(0, 0x11, ret=1), 1: out(0x11, 0x11, ret=0)})
    assert bad[1].status == "fail" and "lag" in bad[1].problems[0]


def test_outside_a_unit_the_start_vector_must_equal_the_logged_one():
    plan = [step("c", "close", [0])]
    res = lc.judge(plan, [log(0x10, 0x00, ret=2)], {0: out(0x00, 0x00, ret=2)})
    assert res[0].status == "fail" and res[0].problems == ["start vector: model 00, log 10"]
    assert lc.judge(plan, [log(0x10, 0x00, ret=2)], {0: out(0x10, 0x00, ret=2)})[0].status == "pass"


def test_the_vector_visible_pairs_are_compared_and_a_hardware_class_pair_is_reported():
    plan = [step("c", "close", [0])]
    kb = [(lc.UNDELIVER_FN, c, s, 0, 0) for c, s in sw_pairs()]
    assert lc.judge(plan, [log(0, 0, ret=2, kb=kb)], {0: out(0, 0, ret=2, v=sw_pairs())})[0].status == "pass"
    missing = lc.judge(plan, [log(0, 0, ret=2, kb=kb)], {0: out(0, 0, ret=2)})[0]
    assert missing.status == "fail" and "vector-visible" in missing.problems[0]
    hw = kb + [(lc.UNDELIVER_FN, lc.HW_CLASS, 0x4, 0, 0)]
    r = lc.judge(plan, [log(0, 0, ret=2, kb=hw)], {0: out(0, 0, ret=2, v=sw_pairs() + [(lc.HW_CLASS, 4)])})[0]
    assert r.status == "fail" and any("hardware-class" in p for p in r.problems)


def test_the_order_of_the_hits_is_acknowledged_the_set_is_not():
    plan = [step("w", "r_wait_all", [1, 2, 0xFF])]
    wait = dict(mask=0x11, hits=2, seen=[4, 0], rounds=1)
    r = lc.judge(plan, [log(0x11, 0, ret=0x11, wait=wait)], {0: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 4])})[0]
    assert r.status == "ack" and r.acks == ["hit-order"]
    r = lc.judge(plan, [log(0x11, 0, ret=0x11, wait=wait)], {0: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 5])})[0]
    assert r.status == "fail"


def test_a_load_wait_short_of_the_hw_ioe_is_acknowledged_only_after_a_load():
    plan = [step("l", "_card_load", [0]), step("w", "r_wait_all", [1, 2, 0xFF])]
    wait = dict(mask=0x10, hits=1, seen=[4], rounds=1)
    logs = [log(0, 0, ret=1), log(0, 0, ret=0x10, wait=wait)]
    outs = {0: out(0, 0x11, ret=1), 1: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 4])}
    assert lc.judge(plan, logs, outs)[1].acks == ["load-incomplete"]
    plan[0] = step("i", "_card_info", [0])
    assert lc.judge(plan, logs, outs)[1].status == "fail"


def test_a_return_that_differs_fails():
    plan = [step("o", "open", [0, 1])]
    res = lc.judge(plan, [log(0, 0, ret=2)], {0: out(0, 0, ret=0xFFFFFFFF)})[0]
    assert res.status == "fail" and res.problems[0].startswith("return:")


def test_a_listed_step_moves_to_its_class_only_when_it_differs_exactly_as_listed():
    plan = [step("c", "close", [0])]
    res = lc.judge(plan, [log(0x10, 0x00, ret=2)], {0: out(0x00, 0x00, ret=2)})
    entry = {("s", "v", 0): dict(tag="c", problems=["start vector: model 00, log 10"], **{"class": "hw-decay"})}
    used = set()
    lc.apply_steps("s", "v", res, entry, used)
    assert res[0].status == "ack" and res[0].acks == ["hw-decay"] and used == {("s", "v", 0)}
    res = lc.judge(plan, [log(0x20, 0x00, ret=2)], {0: out(0x00, 0x00, ret=2)})
    lc.apply_steps("s", "v", res, entry, set())
    assert res[0].status == "fail"


# ---- the acknowledged list ------------------------------------------------------------------------------------------------------------------

def doc():
    return yaml.safe_load((ROOT / "config/pc_libcard_acknowledged.yaml").read_text())


def load(tmp_path, d):
    p = tmp_path / "ack.yaml"
    p.write_text(yaml.safe_dump(d))
    return lc.load_acknowledged(p)


def test_the_shipped_list_loads_and_every_class_has_a_reason(tmp_path):
    sets, classes, steps = lc.load_acknowledged(ROOT / "config/pc_libcard_acknowledged.yaml")
    assert set(classes) == set(lc.ALL_CLASSES) and all(len(c["reason"]) > 40 for c in classes.values())
    assert set(sets) == {"openbios", "scph7001"} and steps
    assert {e["class"] for e in steps.values()} <= set(lc.STEP_CLASSES)


@pytest.mark.parametrize("edit", [
    lambda d: d["acknowledged"].pop("hit-order"),
    lambda d: d["acknowledged"].update({"nonsense": {"reason": "x", "counts": {}}}),
    lambda d: d["acknowledged"]["hit-order"].update({"reason": ""}),
    lambda d: d["acknowledged"]["hit-order"].update({"counts": {"openbios": {"present": -1}}}),
    lambda d: d["acknowledged"]["hit-order"].update({"counts": {"nosuchset": {"present": 1}}}),
    lambda d: d["steps"].append(dict(d["steps"][0])),
    lambda d: d["steps"][0].update({"class": "hit-order"}),
    lambda d: d["steps"][0].update({"problems": []}),
    lambda d: d.pop("steps"),
])
def test_a_malformed_or_unknown_entry_is_a_setup_error(tmp_path, edit):
    d = doc()
    edit(d)
    with pytest.raises(lc.SetupError):
        load(tmp_path, d)


def test_a_changed_count_is_a_finding():
    sets, classes, _steps = lc.load_acknowledged(ROOT / "config/pc_libcard_acknowledged.yaml")
    import collections
    per = {"present": collections.Counter({"hit-order": 99})}
    problems = lc.count_problems("openbios", per, classes)
    assert any("hit-order" in p and "99" in p for p in problems)


# ---- the real tool ---------------------------------------------------------------------------------------------------------------------------

def tool(*args):
    r = subprocess.run([sys.executable, str(ROOT / "tools/pc/libcard_check.py"), "--no-build", *args], capture_output=True, text=True, cwd=ROOT, timeout=900)
    return r.returncode, r.stdout + r.stderr


@needs_captures
def test_the_real_tool_reproduces_the_designs_table():
    rc_, text = tool("--set", "openbios")
    assert rc_ == 0, text
    # design 2.4: 343 steps, 236 pass, 87 acknowledged, 0 failing, 20 setup
    assert "openbios: 343 steps: 236 pass, 87 acknowledged, 0 failing, 20 setup" in text
    assert text.strip().splitlines()[-1].startswith("pc-libcard: PASS")


@needs_captures
def test_the_seven_changed_hles_each_fail_steps_on_the_retained_logs():
    rc_, text = tool("--set", "openbios", "--mutants")
    assert rc_ == 0, text
    got = {}
    for ln in text.splitlines():
        if ln.startswith("mutant "):
            name, rest = ln[len("mutant "):].split(":", 1)
            got[name] = int(rest.split("openbios")[1].split()[0])
    assert got == {"info-sw-only": 29, "clear-sw": 10, "write-sw-left": 16, "closenext-hw-clear": 36, "closenext-no-vector": 36, "first-no-vector": 17,
                   "internal-via-vector": 128}


needs_scph = pytest.mark.skipif(not (ROOT / "build/pc/libcard/gameseq.log").is_file() or not PROGRAM.is_file(),
                                reason="the retained SCPH-7001 captures or pc_cardtest are missing")


@needs_scph
def test_a_list_that_misses_a_step_fails(tmp_path):
    d = doc()
    d["steps"] = [e for e in d["steps"] if not (e["set"] == "scph7001" and e["variant"] == "gameseq")]
    p = tmp_path / "ack.yaml"
    p.write_text(yaml.safe_dump(d))
    rc_, text = tool("--set", "scph7001", "--variant", "gameseq", "--acknowledged", str(p))
    assert rc_ == 1 and "FAIL scph7001/gameseq step" in text


@needs_captures
def test_a_list_that_misses_a_count_fails(tmp_path):
    d = doc()
    d["acknowledged"]["hit-order"]["counts"]["openbios"]["present"] += 1
    p = tmp_path / "ack.yaml"
    p.write_text(yaml.safe_dump(d))
    rc_, text = tool("--set", "openbios", "--acknowledged", str(p))
    assert rc_ == 1 and "hit-order" in text and "the list says 5, the replay found 4" in text


def test_a_missing_set_directory_is_exit_2(tmp_path):
    d = doc()
    d["sets"]["openbios"]["dir"] = "build/pc/no-such-captures"
    p = tmp_path / "ack.yaml"
    p.write_text(yaml.safe_dump(d))
    rc_, text = tool("--set", "openbios", "--acknowledged", str(p))
    assert rc_ == 2 and "setup error" in text
