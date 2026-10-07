"""tools/pc/libcard_check.py (`make pc-libcard`, docs/pc-card.md "T5: replay check"): the replay program's carried state and sink lists on hand-written (masks in decimal)
inputs, the judge's rules on synthetic logs (an asynchronous unit, the start check and its lag subset, the error reported once), the acknowledged
list's validation, and, when build/pc/pc_cardtest and the retained captures exist, the real tool: the design's table, the counts, the seven changed
HLEs. No card bytes, no game data: numbers and names only. Run with `--basetemp` outside the repository."""
import os
import shutil
import subprocess
import sys
import uuid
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

needs_scph = pytest.mark.skipif(not (ROOT / "build/pc/libcard/gameseq.log").is_file() or not PROGRAM.is_file(),
                                reason="the retained SCPH-7001 captures or pc_cardtest are missing")


def words(mask):
    return [READY if mask & (1 << i) else BUSY for i in range(8)]


@pytest.fixture
def work():
    """A fresh directory under build/pc/libcard-test: the replay program only writes under the repository's build/."""
    d = ROOT / "build/pc/libcard-test" / uuid.uuid4().hex[:12]
    d.mkdir(parents=True)
    yield d
    shutil.rmtree(d, ignore_errors=True)


def run(work, text, mutant=None):
    """The replay program on a hand-written (masks in decimal) input; the parsed output."""
    inp, out = work / "in.txt", work / "out.txt"
    inp.write_text(text)
    with open(work / "log.txt", "w") as log:
        lc.run_program(PROGRAM, inp, out, log, mutant)
    return lc.parse_out(out.read_text())


HEAD = "libcard-replay 1\nslot 1 fresh\nslot 2 none\nop 0 s=- e=- setup\n"


# ---- the program: the carried state, the two reset lists ----------------------------------------------------------------------------------

@needs_program
def test_an_async_calls_deliveries_reach_its_wait(work):
    o = run(work, HEAD + "op 1 s=0 e=- bu_init\nop 2 s=- e=- info 0\nop 3 s=- e=- wait 255\n")
    # inside the unit the model keeps its own state: the info's own end vector is the delivered one, the wait takes both IOE events
    assert o[2]["ret"] == 1 and o[2]["end"] & 0x11 == 0x11
    assert o[3]["mask"] == 0x11 and o[3]["hits"] == 2 and sorted(o[3]["seen"]) == [0, 4] and o[3]["end"] == 0


@needs_program
def test_the_start_vector_is_reported_once_and_the_replay_resumes_from_the_logged_one(work):
    # step 1 is told the log ended with 0x11 ready: the model ended with 0, so it is set (sync bit 1) and step 2 starts from the log's state
    o = run(work, HEAD + "op 1 s=0 e=17 pass\nop 2 s=17 e=- peek 255\nop 3 s=0 e=- peek 255\n")
    assert o[1]["end"] == 0 and o[1]["sync"] & 2
    assert o[2]["start"] == 0x11 and o[2]["ret"] == 1 and not o[2]["sync"] & 1
    # step 3 is told 0: the model had 0x11, the program reports it (start field) and sets the logged vector
    assert o[3]["start"] == 0x11 and o[3]["sync"] & 1 and o[3]["ret"] == 0


@needs_program
def test_the_two_reset_lists_are_recorded_apart(work):
    o = run(work, HEAD + "op 1 s=0 e=- bu_init\n")
    sw = {(c, s) for c, s in o[1]["v"]}
    assert len(o[1]["v"]) == 4 and {c for c, _ in sw} == {lc.SW_CLASS}
    assert o[1]["i"] and {c for c, _ in o[1]["i"]} == {lc.HW_CLASS}


@needs_program
def test_internal_via_vector_puts_the_hardware_pairs_in_the_vector_list(work):
    o = run(work, HEAD + "op 1 s=0 e=- bu_init\n", "internal-via-vector")
    assert any(c == lc.HW_CLASS for c, _ in o[1]["v"]) and o[1]["i"] == []


# ---- the judge on synthetic logs ----------------------------------------------------------------------------------------------------------

def step(tag, fname, args=()):
    return {"tag": tag, "fname": fname, "args": list(args), "pre": [], "fill": [], "look": [], "hashes": []}


def log(start, end, ret=None, wait=None, kb=(), hashes=None):
    return SimpleNamespace(evs_call=words(start), evs_idle=words(end), ret=(ret,) if ret is not None else None, wait=wait, kb=list(kb),
                           hashes=hashes or {}, mem={}, args=[0])


def out(start, end, ret=None, mask=0, seen=(), v=(), hits=None, dst=0):
    return dict(ret=ret, start=start, end=end, sync=0, v=list(v), i=[], mask=mask, hits=len(seen) if hits is None else hits, seen=list(seen), dst=dst, dent=0)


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


# ---- the replay's own wait is validated before any acknowledgement applies (review finding 2) -------------------------------------------------

def wait_case(kind):
    """(plan, logs, outs) of one acknowledged wait: the mask case `kind` with a correct replay."""
    if kind == "hit-order":
        return ([step("w", "r_wait_all", [1, 2, 0xFF])], [log(0x11, 0, ret=0x11, wait=dict(mask=0x11, hits=2, seen=[4, 0], rounds=1))],
                {0: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 4])}, 0)
    lm = 0x01 if kind == "load-hw-ioe-reset" else 0x10
    seen = [0] if lm == 1 else [4]
    wait = dict(mask=lm, hits=1, seen=seen, rounds=1)
    outs = {0: out(0, 0x11, ret=1), 1: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 4])}
    if kind == "info-refused-wait":
        # a load, then the _card_info the original refuses (log 0, model 1), then its wait: the log has the HW IOE only, the model both
        plan = [step("l", "_card_load", [0]), step("i", "_card_info", [0]), step("w", "r_wait_all", [1, 2, 0xFF])]
        logs = [log(0, 0, ret=1), log(0, 0, ret=0), log(0, 0, ret=lm, wait=wait)]
        return plan, logs, {0: out(0, 0x11, ret=1), 1: out(0x11, 0x11, ret=1), 2: outs[1]}, 2
    plan = [step("l", "_card_load", [0]), step("w", "r_wait_all", [1, 2, 0xFF])]
    return plan, [log(0, 0, ret=1), log(0, 0, ret=lm, wait=wait)], outs, 1


ACK_CASES = ("hit-order", "load-incomplete", "load-hw-ioe-reset", "info-refused-wait")


@pytest.mark.parametrize("kind", ACK_CASES)
def test_each_acknowledged_wait_case_is_acknowledged_when_the_replay_is_exactly_the_permitted_difference(kind):
    plan, logs, outs, k = wait_case(kind)
    r = lc.judge(plan, logs, outs)[k]
    assert r.status == "ack" and r.problems == [] and r.acks[0].split("-wait")[0] == kind.split("-wait")[0], (kind, r.problems, r.acks)


TAMPER = {
    "hits 999": lambda o: o.update(hits=999),
    "hits one short": lambda o: o.update(hits=o["hits"] - 1),
    "wrong events": lambda o: o.update(seen=[1, 2, 5, 6][:len(o["seen"])], hits=999),
    "an extra event": lambda o: o.update(seen=o["seen"] + [7], hits=len(o["seen"]) + 1),
    "a duplicated event": lambda o: o.update(seen=o["seen"] + o["seen"][:1], hits=len(o["seen"]) + 1),
    "an index out of range": lambda o: o.update(seen=o["seen"][:-1] + [9]),
    "the mask is not the list": lambda o: o.update(mask=o["mask"] | 0x40),
    "the return is not the mask": lambda o: o.update(ret=0x12),
    "an event outside the wait's mask": lambda o: o.update(seen=o["seen"] + [6], mask=o["mask"] | 0x40, hits=len(o["seen"]) + 1, ret=o["mask"] | 0x40),
}


@pytest.mark.parametrize("tamper", sorted(TAMPER))
@pytest.mark.parametrize("kind", ACK_CASES)
def test_a_wrong_replay_wait_fails_under_every_acknowledged_mask_case(kind, tamper):
    plan, logs, outs, k = wait_case(kind)
    TAMPER[tamper](outs[k])
    if "outside" in tamper:
        plan[k]["args"] = [1, 2, 0x3F]
    r = lc.judge(plan, logs, outs)[k]
    assert r.status == "fail", (kind, tamper, r.acks)


def test_a_wrong_replay_wait_stays_a_failure_under_a_listed_step():
    # the hw-decay shape: the model keeps HW bits the log lost (wait mask: model 88, log 08), listed by its problem text
    plan = [step("w", "r_wait_all", [1, 2, 0xFF])]
    logs = [log(0x88, 0, ret=0x08, wait=dict(mask=0x08, hits=1, seen=[3], rounds=1))]
    entry = {("s", "v", 0): dict(tag="w", problems=["wait mask: model 88, log 08"], **{"class": "hw-decay"})}
    good = lc.judge(plan, logs, {0: out(0x88, 0, ret=0x88, mask=0x88, seen=[3, 7])})
    lc.apply_steps("s", "v", good, entry, set())
    assert good[0].status == "ack" and good[0].acks == ["hw-decay"]
    for tamper in sorted(TAMPER):
        o = out(0x88, 0, ret=0x88, mask=0x88, seen=[3, 7])
        TAMPER[tamper](o)
        res = lc.judge(plan, logs, {0: o})
        lc.apply_steps("s", "v", res, entry, set())
        assert res[0].status == "fail", tamper


def test_the_logs_own_wait_is_validated_too():
    plan = [step("w", "r_wait_all", [1, 2, 0xFF])]
    for wait in (dict(mask=0x11, hits=3, seen=[0, 4], rounds=1), dict(mask=0x11, hits=2, seen=[4, 4], rounds=1), dict(mask=0x13, hits=2, seen=[0, 4], rounds=1)):
        r = lc.judge(plan, [log(0x11, 0, ret=wait["mask"], wait=wait)], {0: out(0x11, 0, ret=0x11, mask=0x11, seen=[0, 4])})[0]
        assert r.status == "fail"


# ---- the data of a read is compared on the read step itself (review finding 5) ---------------------------------------------------------------

def test_a_read_steps_own_hash_is_compared_under_data():
    plan = [step("r", "read", [0, 0, 256])]
    plan[0]["args"] = [0, 0, 256]
    lg = log(0, 0, ret=256, hashes={"dst": (0, 256, 0x1234ABCD)})
    good, bad = out(0, 0, ret=256, dst=0x1234ABCD), out(0, 0, ret=256, dst=0xDEADBEEF)
    assert lc.judge(plan, [lg], {0: good}, data=True)[0].status == "pass"
    r = lc.judge(plan, [lg], {0: bad}, data=True)[0]
    assert r.status == "fail" and r.problems == ["the data read back differs"]
    assert lc.judge(plan, [lg], {0: bad}, data=False)[0].status == "pass"      # beyond C1-C5, only under --data


# ---- the end vector is reported once and the replay resumes from the logged one (review finding 3) -------------------------------------------

def synthetic_input(end_of_first):
    """replay_input on a plan [setup, _bu_init, wait, wait]: slot 1 fresh, slot 2 empty, so the model's _bu_init ends with HW TIMEOUT (0x40)."""
    plan = [dict(step("setup", "r_setup_events"), pre=[]), step("init", "_bu_init"), step("w1", "r_wait_all", [1, 2, 0xFF]),
            step("w2", "r_wait_all", [1, 2, 0xFF])]
    logs = [None, log(0, end_of_first, ret=0, kb=[(lc.UNDELIVER_FN, c, sp, 0, 0) for c, sp in sw_pairs()]), log(end_of_first, 0), log(0, 0)]
    for lg_ in logs[1:]:
        lg_.wait = dict(mask=0, hits=0, seen=[], rounds=1)
    return plan, logs, lc.replay_input(plan, logs, ["fresh", "none"])


def test_replay_input_gives_the_logged_end_vector_of_the_steps_whose_end_is_compared():
    _plan, _logs, text = synthetic_input(0x00)
    ops = [ln for ln in text.splitlines() if ln.startswith("op ")]
    assert ops[0] == "op 0 s=- e=- setup"
    assert ops[1].startswith("op 1 s=0 e=0 bu_init")           # a card call: the logged end
    assert ops[2].startswith("op 2 s=0 e=0 wait")              # a wait: the same
    # an asynchronous call's own end vector and the steps inside its unit keep the model's state: no `e=` for the call, `s=-` inside
    plan = [dict(step("setup", "r_setup_events"), pre=[]), step("i", "_card_info", [0]), step("w", "r_wait_all", [1, 2, 0xFF])]
    logs = [None, log(0, 0, ret=1), log(0, 0, ret=0x11, wait=dict(mask=0x11, hits=2, seen=[0, 4], rounds=1))]
    ops = [ln for ln in lc.replay_input(plan, logs, ["fresh", "fresh"]).splitlines() if ln.startswith("op ")]
    assert ops[1].startswith("op 1 s=0 e=-") and ops[2].startswith("op 2 s=- e=0")


@needs_program
def test_an_end_vector_difference_is_one_finding_and_the_next_step_starts_from_the_logged_vector(work):
    # the model ends _bu_init with 0x40 ready (HW TIMEOUT, slot 2 empty); the log says nothing was ready: the replay reports it at that step, goes on from 0
    plan, logs, text = synthetic_input(0x00)
    inp = work / "in.txt"
    inp.write_text(text)
    with open(work / "log.txt", "w") as lgf:
        lc.run_program(PROGRAM, inp, work / "out.txt", lgf)
    outs = lc.parse_out((work / "out.txt").read_text())
    assert outs[1]["end"] == 0x40 and outs[1]["sync"] & 2 and outs[2]["start"] == 0 and outs[2]["end"] == 0
    res = lc.judge(plan, logs, outs)
    problems = [(r.k, pr) for r in res for pr in r.problems]
    assert problems == [(1, "end vector: model 40, log 00")], problems
    # the old input (no `e=`) reports the same residue a second time as the next step's start vector
    old = text.replace("e=0 ", "e=- ")
    inp.write_text(old)
    with open(work / "log.txt", "w") as lgf:
        lc.run_program(PROGRAM, inp, work / "out2.txt", lgf)
    res2 = lc.judge(plan, logs, lc.parse_out((work / "out2.txt").read_text()))
    assert sum(len(r.problems) for r in res2) == 2


@needs_scph
def test_the_real_captures_report_each_end_vector_difference_once():
    # SCPH-7001 `newcard` steps 23-24 and `unfmt` 164-165 were reported twice (the end, then the same residue as the next start vector)
    for variant, first in (("newcard", 23), ("unfmt", 164)):
        plan, logs, outs = real_replay(ROOT / "build/pc/libcard", variant, "SCPH-7001")
        res = lc.judge(plan, logs, outs)
        assert [pr for pr in res[first].problems if pr.startswith("end vector")] and not any("start vector:" in pr for pr in res[first + 1].problems), variant


# ---- the acknowledged list ------------------------------------------------------------------------------------------------------------------

def doc():
    return yaml.safe_load((ROOT / "config/pc_libcard_acknowledged.yaml").read_text())


def load(tmp_path, d):
    p = tmp_path / "ack.yaml"
    p.write_text(yaml.safe_dump(d))
    return lc.load_acknowledged(p)


def test_the_shipped_list_loads_and_every_class_has_a_reason(tmp_path):
    sets, classes, steps, _refused = lc.load_acknowledged(ROOT / "config/pc_libcard_acknowledged.yaml")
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
    sets, classes, _steps, _refused = lc.load_acknowledged(ROOT / "config/pc_libcard_acknowledged.yaml")
    import collections
    per = {"present": collections.Counter({"hit-order": 99})}
    problems = lc.count_problems("openbios", per, classes)
    assert any("hit-order" in p and "99" in p for p in problems)


@pytest.mark.parametrize("edit", [
    lambda d: d["refused"].append(dict(d["refused"][0])),
    lambda d: d["refused"][0].update({"set": "nosuchset"}),
    lambda d: d["refused"][0].update({"variant": "present"}) if False else d["refused"][0].update({"variant": "nosuchvariant"}),
    lambda d: d["refused"][0].update({"message": ""}),
    lambda d: d["refused"][0].pop("reason"),
    lambda d: d.update({"refused": "x"}),
])
def test_a_malformed_refused_entry_is_a_setup_error(tmp_path, edit):
    d = doc()
    edit(d)
    with pytest.raises(lc.SetupError):
        load(tmp_path, d)


def test_the_shipped_list_names_the_refused_variants():
    _s, _c, _st, refused = lc.load_acknowledged(ROOT / "config/pc_libcard_acknowledged.yaml")
    assert set(refused) == {("scph7001", "openasync"), ("openbios", "openasync")}


def fake_program(tmp_path, code, stderr):
    p = tmp_path / "fake.sh"
    p.write_text(f"#!/bin/sh\necho '{stderr}' >&2\nexit {code}\n")
    p.chmod(0o755)
    return p


@pytest.mark.parametrize("code, stderr, ok", [(134, "ps1: card: not modelled", True), (0, "ps1: card: not modelled", False),
                                               (134, "something else", False), (2, "", False)])
def test_run_refused_requires_a_stop_with_the_listed_message(tmp_path, code, stderr, ok):
    import io
    log = io.StringIO()
    problems = lc.run_refused(fake_program(tmp_path, code, stderr), tmp_path / "in", tmp_path / "out", log, "not modelled")
    assert (problems == []) == ok


@needs_scph
def test_the_real_openasync_capture_is_refused_by_the_model_as_listed(work):
    code, text = tool("--set", "scph7001", "--variant", "openasync", "--out", str((work / "out").relative_to(ROOT)))
    assert code == 0 and "refuses it as listed" in text and "1 refused as listed" in text


# ---- every generated file is confined before anything is created (review finding 1) ---------------------------------------------------------------

@pytest.mark.parametrize("name", ["../x", "a/b", "/abs", ".hidden", "", "sp ace", "x/../y"])
def test_a_set_name_must_be_one_path_component(tmp_path, name):
    d = doc()
    d["sets"][name] = d["sets"].pop("openbios")
    for e in d["acknowledged"].values():
        e.get("counts", {}).pop("openbios", None)
    d["steps"] = [e for e in d["steps"] if e["set"] != "openbios"]
    with pytest.raises(lc.SetupError, match="one path component"):
        load(tmp_path, d)


def tool_in(work, *extra, mutants=False):
    return tool("--set", "openbios", "--variant", "present", "--out", str((work / "out").relative_to(ROOT)), *(["--mutants"] if mutants else []), *extra)


def untouched(path, text="victim"):
    return path.read_text() == text


REFUSED = ("present.in", "present.out", "present.slot1.mcd", "present.slot2.mcd", "present.mut.in", "present.info-sw-only.out", "present.internal-via-vector.out")


@needs_captures
@pytest.mark.parametrize("final", REFUSED)
def test_a_final_file_that_is_a_symbolic_link_or_has_another_name_is_refused_before_anything_is_written(work, final):
    for how in ("symlink", "hardlink"):
        shutil.rmtree(work / "out", ignore_errors=True)
        (work / "out/openbios").mkdir(parents=True)
        victim = work / "victim"
        victim.write_text("victim")
        target = work / f"out/openbios/{final}"
        if how == "symlink":
            target.symlink_to(victim)
        else:
            os.link(victim, target)
        rc_, text = tool_in(work, mutants=True)
        assert rc_ == 2 and "setup error" in text and ("symbolic link" in text or "hard link" in text), (final, how, text)
        assert untouched(victim)
        assert not (work / "out/libcard_check.log").exists()                                     # nothing was opened, built or started
        assert sorted(p.name for p in (work / "out/openbios").iterdir()) == [final]


@needs_captures
def test_a_set_directory_that_is_a_symbolic_link_is_refused_and_nothing_is_written_through_it(work):
    (work / "out").mkdir()
    elsewhere = work / "elsewhere"
    elsewhere.mkdir()
    (elsewhere / "present.in").write_text("victim")
    (work / "out/openbios").symlink_to(elsewhere)
    rc_, text = tool_in(work)
    assert rc_ == 2 and "symbolic link" in text, text
    assert untouched(elsewhere / "present.in") and [p.name for p in elsewhere.iterdir()] == ["present.in"]
    assert not (work / "out/libcard_check.log").exists()


@needs_captures
def test_a_set_directory_that_is_a_file_or_an_output_outside_build_is_refused(work, tmp_path):
    (work / "out").mkdir()
    (work / "out/openbios").write_text("x")
    rc_, text = tool_in(work)
    assert rc_ == 2 and "setup error" in text
    rc_, text = tool("--set", "openbios", "--variant", "present", "--out", str(tmp_path / "out"))
    assert rc_ == 2 and "not under" in text and not (tmp_path / "out").exists()


@needs_captures
def test_an_unknown_variant_is_refused_before_anything_is_created(work):
    rc_, text = tool("--set", "openbios", "--variant", "gameseq", "--out", str((work / "out").relative_to(ROOT)))
    assert rc_ == 2 and "not a variant" in text and not (work / "out").exists()


def run_c(args):
    return subprocess.run([str(PROGRAM), "--libcard-replay", *map(str, args)], capture_output=True, text=True, timeout=60, cwd=ROOT)


@needs_program
def test_the_c_entry_point_confines_its_own_output(work, tmp_path):
    inp = work / "in.txt"
    inp.write_text(HEAD + "op 1 s=0 e=- pass\n")
    ok = run_c([inp, work / "ok.out"])
    assert ok.returncode == 0 and (work / "ok.out").read_text().splitlines()[-1].startswith("1 ")
    victim = work / "victim"
    victim.write_text("victim")
    (work / "link.out").symlink_to(victim)
    os.link(victim, work / "hard.out")
    (work / "realdir").mkdir()
    (work / "dirlink").symlink_to(tmp_path)
    cases = {"outside build": tmp_path / "x.out", "final symbolic link": work / "link.out", "second hard link": work / "hard.out",
             "directory link": work / "dirlink/x.out", "no directory": Path("x.out"), "a directory": work / "realdir",
             "the repository root": ROOT / "x.out", "`..` out of build": work / "../../../../x.out"}
    for name, target in cases.items():
        r = run_c([inp, target])
        assert r.returncode == 2 and "setup error" in r.stderr, (name, r.returncode, r.stderr)
    assert untouched(victim) and not (tmp_path / "x.out").exists() and not (ROOT / "x.out").exists()and not any(tmp_path.glob("*.out"))
    assert not (ROOT / "build/x.out").exists()


def real_replay(dirpath, variant, bios):
    """(plan, logs, parsed output) of a retained capture through the real C program (everything under build/pc/libcard-test)."""
    plan, logs = lc.load_capture(dirpath, variant, bios)
    d = ROOT / "build/pc/libcard-test" / uuid.uuid4().hex[:12]
    d.mkdir(parents=True)
    try:
        inp, outp = d / "in.txt", d / "out.txt"
        inp.write_text(lc.replay_input(plan, logs, lc.slots_for(variant, d)))
        with open(d / "log.txt", "w") as lgf:
            lc.run_program(PROGRAM, inp, outp, lgf)
        return plan, logs, lc.parse_out(outp.read_text())
    finally:
        shutil.rmtree(d, ignore_errors=True)


@needs_captures
def test_a_tampered_replay_wait_fails_on_the_retained_capture():
    plan, logs, outs = real_replay(OPENBIOS, "present", None)
    base = lc.judge(plan, logs, outs)
    assert not any(r.status == "fail" for r in base)
    waits = [k for k, o in outs.items() if plan[k]["fname"] == "r_wait_all" and o["seen"]]
    assert waits
    for k in waits:                                  # every replay hit count 999: each wait that took an event now fails, acknowledged ones included
        outs[k]["hits"] = 999
    res = lc.judge(plan, logs, outs)
    assert all(res[k].status == "fail" for k in waits)
    plan, logs, outs = real_replay(OPENBIOS, "present", None)
    acked = [r.k for r in base if "load-incomplete" in r.acks or "hit-order" in r.acks]
    assert acked
    for k in acked:                                  # the acknowledged wait cases with other events and a count that fits nothing
        outs[k].update(seen=[1, 2, 5, 6][:len(outs[k]["seen"])], hits=999)
    res = lc.judge(plan, logs, outs)
    assert all(res[k].status == "fail" for k in acked)


# ---- the real tool ---------------------------------------------------------------------------------------------------------------------------

def tool(*args):
    r = subprocess.run([sys.executable, str(ROOT / "tools/pc/libcard_check.py"), "--no-build", *args], capture_output=True, text=True, cwd=ROOT, timeout=900)
    return r.returncode, r.stdout + r.stderr


FIVE = [a for v in ("present", "swapped", "nocard", "infoq", "loadq") for a in ("--variant", v)]       # the design's five OpenBIOS captures; T6 added more


@needs_captures
def test_the_real_tool_reproduces_the_designs_table():
    rc_, text = tool("--set", "openbios", *FIVE)
    assert rc_ == 0, text
    # design 2.4: 343 steps, 236 pass, 87 acknowledged, 0 failing, 20 setup
    assert "openbios: 343 steps: 236 pass, 87 acknowledged, 0 failing, 20 setup" in text
    assert text.strip().splitlines()[-1].startswith("pc-libcard: PASS")


@needs_captures
def test_the_seven_changed_hles_each_fail_steps_on_the_retained_logs():
    rc_, text = tool("--set", "openbios", "--mutants", *FIVE)
    assert rc_ == 0, text
    got = {}
    for ln in text.splitlines():
        if ln.startswith("mutant "):
            name, rest = ln[len("mutant "):].split(":", 1)
            got[name] = int(rest.split("openbios")[1].split()[0])
    assert got == {"info-sw-only": 29, "clear-sw": 10, "write-sw-left": 16, "closenext-hw-clear": 36, "closenext-no-vector": 36, "first-no-vector": 17,
                   "internal-via-vector": 128}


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
