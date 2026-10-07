"""tools/pc/redux_libcard.py without Redux: the probe's log format and its parser, the plan handed to the Lua probe, the case list, what
`validate` demands (and the deletion sweep: removing a kind of observation from a complete log must fail it unless the kind is listed as
not required), the printed record, and the rule that the tool's outputs stay under build/. The stub is assembled when the MIPS binutils are
there. No game data: the log is built from the plan, synthetic."""
import os
import re
import shutil
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_libcard as rl  # noqa: E402
import smoke  # noqa: E402

needs_mips = pytest.mark.skipif(shutil.which("mipsel-linux-gnu-as") is None or shutil.which("mipsel-linux-gnu-ld") is None,
                                reason="needs the MIPS binutils")

VB = int(rl.VBLANK)
ADDR = {}


def addr_of(name):
    return ADDR.setdefault(name, 0x80070000 + 4 * len(ADDR))


def plan(variant="present", only=None):
    return rl.resolve_plan(rl.make_steps(variant, only), addr_of)


def hx(v):
    return f"{v & 0xFFFFFFFF:08x}"


# steps whose call blocks and makes the kernel deliver events on its own (the file calls, `_bu_init`, the sector writes)
BLOCKING = {"_bu_init", "open", "write", "read", "format", "firstfile", "_card_clear", "_card_write"}
VS0 = 500        # the first vertical blank of the synthetic run; then every rl.VS_PERIOD cycles


def vblanks(t0, t1):
    """The synthetic run's vertical blanks in (t0, t1]."""
    first = max(0, -(-(t0 + 1 - VS0) // rl.VS_PERIOD))
    out, k = [], first
    while VS0 + k * rl.VS_PERIOD <= t1:
        out.append(VS0 + k * rl.VS_PERIOD)
        k += 1
    return out


CARD = rl.mcd_inspect.image("populated")       # what the synthetic probe "copied" at every card step
CARD_FNV = rl.fnv1a(CARD)
EV_SPEC = {i: spec for i, (_cls, spec) in enumerate(rl.EVENTS)}


def step_events(p, t, state):
    """The timed lines of one planned step after setup, [(t, line)], and the new event state: a blocking call leaves the hardware event
    (4) ready after three deliveries the kernel took itself, and the software event (0) ready after a DeliverEvent through the B vector;
    a wait step takes every ready event with its TestEvent (a ready event's store back to busy, then the stub's hit)."""
    ev, state = [], dict(state)
    if p["fname"] in BLOCKING:
        c = t + 10
        for _ in range(3):
            if state[4] == rl.READY:
                ev.append((c, f"evw 4 status={hx(rl.BUSY)} pc={hx(0x2648)} t={c}"))
                state[4] = rl.BUSY
                c += 3
            ev.append((c, f"evw 4 status={hx(rl.READY)} pc={hx(0x259C)} t={c}"))
            state[4] = rl.READY
            c += 3
        ev.append((c, f"kb 32 a0={hx(0xF4000001)} a1={hx(0x0004)} a2={hx(0)} t={c}"))
        c += 3
        ev.append((c, f"kb 7 a0={hx(0xF4000001)} a1={hx(0x0004)} a2={hx(0)} t={c}"))
        if state[0] == rl.BUSY:
            ev.append((c + 95, f"evw 0 status={hx(rl.READY)} pc={hx(0x259C)} t={c + 95}"))
            state[0] = rl.READY
    elif p.get("wait"):
        c = t + 10
        mask = p["args"][2] if len(p["args"]) > 2 and p["args"][2] else 0xFF        # the events this wait takes (r_wait_all's mask; 0 = all)
        if not any(state[i] == rl.READY for i in range(8) if (mask >> i) & 1):
            # the lowest tested event of each class becomes ready (a software one by a DeliverEvent through the B vector)
            todo = [i for i in (0, 4) if any((mask >> j) & 1 for j in range(i, i + 4))]
            todo = [next(j for j in range(i, i + 4) if (mask >> j) & 1) for i in todo]
            if todo[0] < 4:
                ev.append((c, f"kb 7 a0={hx(0xF4000001)} a1={hx(EV_SPEC[todo[0]])} a2={hx(0)} t={c}"))
            for i in todo:
                c += 5
                ev.append((c, f"evw {i} status={hx(rl.READY)} pc={hx(0x259C)} t={c}"))
                state[i] = rl.READY
        for i in range(8):
            if state[i] == rl.READY and (mask >> i) & 1:
                c += 20
                ev.append((c, f"evw {i} status={hx(rl.BUSY)} pc={hx(0xBFC0577C)} t={c}"))
                ev.append((c + 13, f"pollhit {i} t={c + 13}"))
                state[i] = rl.BUSY
                c += 13
    elif p["fname"] == "r_peek":
        mask = p["args"][1]
        i = next(j for j in range(8) if (mask >> j) & 1)
        if state[i] != rl.READY:
            c = t + 10
            if i < 4:
                ev.append((c, f"kb 7 a0={hx(0xF4000001)} a1={hx(EV_SPEC[i])} a2={hx(0)} t={c}"))
            ev.append((c + 5, f"evw {i} status={hx(rl.READY)} pc={hx(0x259C)} t={c + 5}"))
            state[i] = rl.READY
    return ev, state


def step_text(p, t, last_open, state, setup_done, named=None):
    """The log of one planned step from time `t`; returns (text, next t, last open's return, new event state, setup done). `named`: the
    returns of the named opens (updated here); every open returns a different descriptor."""
    named = {} if named is None else named
    args = list(p["args"]) + [0] * (4 - len(p["args"]))
    if p.get("fd"):
        pos, key = rl.fd_spec(p["fd"])
        args[pos - 1] = named[key] if key else last_open
    if p.get("opens"):
        ret = 0x2 if p["opens"] is True else 3 + len(named)
    elif p["fname"] == "r_peek":
        ret = 1 + next(j for j in range(8) if (p["args"][1] >> j) & 1)
    else:
        ret = 0x10 if p.get("wait") else 1
    if isinstance(p.get("opens"), str):
        named[p["opens"]] = ret
    out = [f"step {p['tag']} fn={hx(p['fn'])} args={','.join(hx(a) for a in args)} delay={p.get('delay', 0)}"]
    cycles = 2 * VB if p.get("wait") or p["fname"] == "VSync" else 100
    live = setup_done and not p.get("setup")
    if live:
        out.append("evs call " + ",".join(hx(state[i]) for i in range(8)))
    out.append(f"call 1 t={t}")
    timed, new_state = [], state
    if live:
        timed, new_state = step_events(p, t, state)
    timed += [(v, f"vs t={v}") for v in vblanks(t, t + cycles + 5)]
    kinds = [ln for _, ln in timed]
    if p.get("setup"):
        out.append("evcbtab base=00008d08 size=000001c0")
        for i, (cls, spec) in enumerate(rl.EVENTS):
            out.append(f"evcb {i} handle={hx(0xF1000000 + i)} class={hx(cls)} status={hx(rl.BUSY)} spec={hx(spec)} mode={hx(rl.EVENT_MODE)}")
        setup_done = True
    out += [ln for _, ln in sorted(timed, key=lambda x: x[0])]
    out.append(f"ret 1 {hx(ret)} cycles={cycles} at={t + cycles}")
    hits = [int(ln.split()[1]) for _, ln in sorted(timed, key=lambda x: x[0]) if ln.startswith("pollhit")]
    if p.get("wait"):
        mask = sum(1 << h for h in hits)
        out.append(f"wait mask={mask:08x} hits={len(hits)} rounds=7 seen={','.join(str(h) for h in hits)}")
    if setup_done:
        out.append("evs idle " + ",".join(hx(new_state[i]) for i in range(8)))
        r, b = [0] * 8, [0] * 8
        for ln in kinds:
            if ln.startswith("evw"):
                parts = ln.split()
                i, status = int(parts[1]), int(parts[2].split("=")[1], 16)
                (r if status == rl.READY else b)[i] += 1
        j = lambda xs: ",".join(map(str, xs))  # noqa: E731
        out.append(f"evn r={j(r)} b={j(b)} o={j([0] * 8)}")
    out.append(f"kbn d={sum(1 for ln in kinds if ln.startswith('kb 7'))} u={sum(1 for ln in kinds if ln.startswith('kb 32'))}")
    out.append(f"vsn n={sum(1 for ln in kinds if ln.startswith('vs '))}")
    out.append("sio txw=1 rxr=2 ctlw=3")
    for tag, slot in p.get("cards", ()):
        out.append(f"card {tag} slot={slot} len={rl.mcd_inspect.SIZE} fnv={CARD_FNV:08x}")
    for tag, addr, n in p.get("look", ()):
        out.append(f"mem {tag} {hx(addr)} {'a5' * n}")
    for tag, addr, n in p.get("hashes", ()):
        out.append(f"hash {tag} {hx(addr)} {n} 12345678")
    out.append(f"idle t={t + cycles + 5}")
    return "\n".join(out) + "\n", t + cycles + 10, (ret if p.get("opens") else last_open), new_state, setup_done


def good_log(pl):
    out, t, lo, case = [], 1000, 0xFFFFFFFF, None
    state, setup_done, named = {i: rl.BUSY for i in range(8)}, False, {}
    for p in pl:
        if p["case"] != case:
            case = p["case"]
            out.append(f"case {case}\n")
        txt, t, lo, state, setup_done = step_text(p, t, lo, state, setup_done, named)
        out.append(txt)
    out.append("done\n")
    return "".join(out)


def check(pl, text):
    logs = rl.parse_log(text)
    return rl.validate(pl, logs, text, f"PASS steps={len(pl)}")


# --- the plan ---------------------------------------------------------------------------------------------------------------------

def test_the_variants_and_only():
    names = lambda v, only=None: [c for c in dict.fromkeys(s["case"] for s in rl.make_steps(v, only))]  # noqa: E731
    assert names("present") == ["init", "idle", "status1", "files1", "status2", "files2"]
    assert names("swapped") == ["init", "idle", "status2", "files2", "status1", "files1"]
    assert names("nocard") == ["init", "idle", "nocard"]
    assert names("present", ["files2"]) == ["init", "idle", "files2"]


def test_tags_are_unique_per_case_and_every_function_is_named():
    for v in rl.VARIANT_CASES:
        seen = set()
        for s in rl.make_steps(v):
            assert (s["case"], s["tag"]) not in seen, s["tag"]
            seen.add((s["case"], s["tag"]))
            assert isinstance(s["fn"], str)
        # the BIOS file calls and the library's card calls are all there
    fns = {s["fn"] for s in rl.make_steps("present")}
    assert {"InitCARD", "StartCARD", "_bu_init", "_card_info", "_card_load", "_card_clear", "_new_card", "_card_write", "open",
            "read", "write", "close", "format", "firstfile", "nextfile", "VSync"} <= fns


def test_descriptor_arguments_follow_an_open():
    pl = rl.make_steps("present", ["files1"])
    for k, s in enumerate(pl):
        if s.get("fd"):
            before = [x for x in pl[:k] if x["case"] == s["case"] and x["fn"] != "r_wait_all"]
            assert before and before[-1].get("opens") or before[-1]["fn"] in ("write", "read", "close"), s["tag"]


def test_plan_lua_carries_the_steps():
    syms = {n: 0x801E0000 + 4 * i for i, n in enumerate(rl.STUB_SYMBOLS)}
    syms["load"] = 0x801E0000
    kernel = {k: 0x80080000 + i for i, k in enumerate(rl.KERNEL_NAMES)}
    pl = plan("present", ["status1"])
    text = rl.plan_lua(Path("/x/stub.bin"), syms, 0x80011C90, kernel, Path("/x/probe.log"), pl)
    assert text.count("case = ") == len(pl)
    assert "stub = " in text and 'log = "/x/probe.log"' in text and f"hook = {0x80011C90}" in text
    assert "setup = true" in text and "wait = true" in text and "open = false" in text


def test_settings_json_has_the_second_slot_empty_only_for_nocard():
    import json
    assert json.loads(rl.settings_json("present"))["emulator"]["Mcd2Inserted"] is True
    assert json.loads(rl.settings_json("swapped"))["emulator"]["Mcd2Inserted"] is True
    assert json.loads(rl.settings_json("nocard"))["emulator"]["Mcd2Inserted"] is False
    assert json.loads(rl.settings_json("nocard"))["emulator"]["Mcd1Inserted"] is True


def test_the_synthetic_pattern_is_a_formula_and_the_hash_is_fnv1a():
    assert rl.pattern(4) == bytes([0x5A, 0x61, 0x68, 0x6F])
    assert rl.fnv1a(b"") == 0x811C9DC5 and rl.fnv1a(b"a") == 0xE40C292C


@needs_mips
def test_the_stub_assembles_and_exports_its_symbols(tmp_path):
    flat, syms = rl.build_stub(tmp_path)
    assert flat.stat().st_size > 0x100
    assert syms["load"] == 0x801E0000 and syms["mailbox"] == 0x801E0000
    assert syms["_start"] > syms["mailbox"] and set(rl.STUB_SYMBOLS) <= set(syms)


# --- the log ----------------------------------------------------------------------------------------------------------------------

def test_parse_log_reads_every_line_kind():
    pl = plan("present", ["files1"])
    logs = rl.parse_log(good_log(pl))
    assert len(logs) == len(pl) and logs[0].case == "init" and logs[0].calls == 1
    setup = next(s for s in logs if s.evcbtab)
    assert setup.evcbtab == (0x8D08, 0x1C0) and len(setup.evcb) == 8 and setup.evcb[0][2:] == (0xF4000001, rl.BUSY, 4, rl.EVENT_MODE)
    w = next(s for s in logs if s.wait)
    assert w.wait == dict(mask=0x11, hits=2, rounds=7, seen=[0, 4]) and [h for h, _ in w.pollhits] == [0, 4]
    assert [e[:2] for e in w.evw][:2] == [(0, rl.BUSY), (4, rl.BUSY)]     # the hits take what the blocking step before left ready
    assert setup.evs_call is None and w.evs_call is not None and w.evn['b'][0] == 1 and w.kbn == (0, 0) and w.vsn == len(w.vs)
    assert any(s.hashes for s in logs) and any(s.mem for s in logs) and logs[0].sio == dict(txw=1, rxr=2, ctlw=3)


@pytest.mark.parametrize("line", ["bogus 1", "call x t=1", "ret 1 zz cycles=1 at=2", "wait mask=1", "vs 5", "evw 1 status=1", "sio txw=1"])
def test_parse_log_refuses_what_it_does_not_know(line):
    with pytest.raises(ValueError):
        rl.parse_log(f"case c\nstep T fn=80070000 args=00000000,00000000,00000000,00000000 delay=0\n{line}\n")


def test_a_line_before_the_first_step_is_an_error():
    with pytest.raises(ValueError):
        rl.parse_log("case c\ncall 1 t=1\n")


def test_unknown_values_parse_as_none():
    (s,) = rl.parse_log("case c\nstep T fn=80070000 args=00000000,00000000,00000000,00000000 delay=0\n"
                        "evw 3 status=? pc=00002000 t=5\nevcb 3 handle=f1000003 class=? status=? spec=? mode=?\n")
    assert s.evw == [(3, None, 0x2000, 5)] and s.evcb == [(3, 0xF1000003, None, None, None, None)]


def test_brief_prints_facts_with_times_in_ticks_and_vblanks():
    pl = plan("present", ["status1"])
    logs = rl.parse_log(good_log(pl))
    w = next(s for s in logs if s.wait)
    line = rl.brief(w)
    assert "ret=0x10" in line and "polled:" in line and "F4000001/IOE" in line and "F0000011/IOE" in line
    assert "busy" in rl.brief(w, full=True)
    assert "sio tx=1 rx=2 ctl=3" in line
    assert "c " in rl.brief(w, 1) or "c)" in rl.brief(w, 1)
    blk = next(s for s in logs if s.tag == "_bu_init")
    assert "F0000011/IOE ready x3" in rl.brief(blk) and "B-calls: Deliver(0xf4000001,0x4), UnDeliver x1" in rl.brief(blk)


# --- validate and the deletion sweep -----------------------------------------------------------------------------------------------

@pytest.mark.parametrize("variant", sorted(rl.VARIANT_CASES))
def test_a_complete_log_validates(variant):
    pl = plan(variant)
    assert check(pl, good_log(pl)) == []


def line_kind(line):
    head, _, rest = line.partition(" ")
    return f"evs-{rest.split()[0]}" if head == "evs" else head


STRUCTURE = {"case", "step", "done"}
KINDS = ["call", "ret", "vs", "vsn", "evcbtab", "evcb", "evs-call", "evs-idle", "evn", "evw", "pollhit", "wait", "kb", "kbn", "sio", "mem",
         "hash", "card", "idle"]
# observations `validate` can do without, each with its reason: none (every kind of line a log has is evidence for a claim)
NOT_REQUIRED = {}


def step_ranges(lines):
    """[(first line, one past the last)] of each step: from its `step` line to the next `step`, `case` or `done`."""
    out, start = [], None
    for k, ln in enumerate(lines + ["done"]):
        head = ln.split(" ")[0]
        if head in ("step", "case", "done"):
            if start is not None:
                out.append((start, k))
                start = None
            if head == "step":
                start = k
    return out


def mutate(text, fn, step=None, kinds=None):
    """The log with `fn(line)` applied to every line (of kinds `kinds`, of the step number `step` only if given); `fn` returns the new
    line or None to delete it."""
    lines = text.splitlines()
    ranges = step_ranges(lines)
    lo, hi = ranges[step] if step is not None else (0, len(lines))
    out = []
    for k, ln in enumerate(lines):
        if lo <= k < hi and ln.split(" ")[0] not in STRUCTURE and (kinds is None or line_kind(ln) in kinds):
            ln = fn(ln)
            if ln is None:
                continue
        out.append(ln)
    return "\n".join(out) + "\n"


def delete(text, kind, step=None):
    return mutate(text, lambda ln: None, step, {kind})


def verdict(pl, text):
    """The problems `validate` finds in `text`, a log that does not parse counting as one."""
    try:
        return check(pl, text)
    except ValueError as e:
        return [f"does not parse: {e}"]


def survivors_of_deleting(pl, text):
    """[(step number or None, kind)] whose deletion (all lines of the kind, from one step or from the whole log) `validate` does not notice."""
    out = []
    steps = step_ranges(text.splitlines())
    for kind in KINDS:
        if f"\n{kind} " in text or kind.startswith("evs") and f"\nevs {kind[4:]} " in text:
            if not verdict(pl, delete(text, kind)):
                out.append((None, kind))
    for n, (lo, hi) in enumerate(steps):
        for kind in sorted({line_kind(ln) for ln in text.splitlines()[lo:hi]} - STRUCTURE):
            if not verdict(pl, delete(text, kind, n)):
                out.append((n, kind))
    return out


BLANKS = {"evw": lambda ln: re.sub(r"status=[0-9a-f]{8}", "status=?", ln),
          "evcb-class": lambda ln: re.sub(r"class=[0-9a-f]{8}", "class=?", ln),
          "evcb-status": lambda ln: re.sub(r"status=[0-9a-f]{8}", "status=?", ln),
          "evcb-spec": lambda ln: re.sub(r"spec=[0-9a-f]{8}", "spec=?", ln),
          "evcb-mode": lambda ln: re.sub(r"mode=[0-9a-f]{8}", "mode=?", ln)}


def survivors_of_blanking(pl, text):
    """[(step number or None, field)] whose unrecovered form (`?`) `validate` accepts: on every line of the kind of one step, and of all."""
    out = []
    steps = step_ranges(text.splitlines())
    for field, fn in BLANKS.items():
        kind = field.split("-")[0]
        if not verdict(pl, mutate(text, fn, None, {kind})):
            out.append((None, field))
        for n, (lo, hi) in enumerate(steps):
            if any(line_kind(ln) == kind for ln in text.splitlines()[lo:hi]) and not verdict(pl, mutate(text, fn, n, {kind})):
                out.append((n, field))
    return out


def test_every_line_kind_the_parser_knows_is_swept_or_listed():
    kinds = set()
    for v in rl.VARIANT_CASES:
        kinds |= {line_kind(line) for line in good_log(plan(v)).splitlines()} - STRUCTURE
    assert kinds - set(KINDS) - set(NOT_REQUIRED) == set()
    assert set(KINDS) <= kinds, set(KINDS) - kinds


@pytest.mark.parametrize("variant", sorted(rl.VARIANT_CASES))
def test_deleting_any_kind_from_any_step_or_the_whole_log_fails_the_run(variant):
    """The mechanical sweep: every kind of line, removed from one step at a time and from the whole log, on the synthetic capture."""
    pl = plan(variant)
    text = good_log(pl)
    assert survivors_of_deleting(pl, text) == []


@pytest.mark.parametrize("variant", sorted(rl.VARIANT_CASES))
def test_an_unrecovered_field_fails_the_run(variant):
    pl = plan(variant)
    assert survivors_of_blanking(pl, good_log(pl)) == []


REAL = os.environ.get("MML_LIBCARD_REAL_LOGS")


@pytest.mark.skipif(not REAL, reason="set MML_LIBCARD_REAL_LOGS to the directory of retained captures (build/pc/libcard)")
@pytest.mark.parametrize("variant", sorted(rl.VARIANT_CASES))
def test_the_sweeps_on_a_retained_capture(variant):
    """The same sweeps on a real capture (what the review asked for): every kind, every step, every unrecovered field."""
    path = Path(REAL) / f"{variant}.log"
    if not path.is_file():
        pytest.skip(f"{path} not captured")
    pl = rl.capture_plan(variant)
    text = path.read_text()
    assert check(pl, text) == [], "the retained capture is not valid"
    assert survivors_of_deleting(pl, text) == []
    assert survivors_of_blanking(pl, text) == []


# --- the review's findings, each as the case it described -----------------------------------------------------------------------

def step_number(pl, case, tag):
    return next(k for k, p in enumerate(pl) if (p["case"], p["tag"]) == (case, tag))


def test_event_stores_of_a_blocking_call_are_required_one_step_at_a_time():
    """Finding 1: a write's 130 deliveries are evidence of that step: deleting its `evw` lines, or blanking their values, fails."""
    pl = plan("present")
    text = good_log(pl)
    n = step_number(pl, "files1", "write-1blk")
    assert any(line_kind(ln) == "evw" for ln in text.splitlines()[slice(*step_ranges(text.splitlines())[n])])
    assert verdict(pl, delete(text, "evw", n))
    assert verdict(pl, mutate(text, BLANKS["evw"], n, {"evw"}))


def test_deleting_every_busy_store_throughout_fails():
    pl = plan("present")
    text = good_log(pl)
    stripped = mutate(text, lambda ln: None if ln.startswith("evw") and f"status={hx(rl.BUSY)}" in ln else ln)
    assert any("ready" in p or "replay" in p or "counts" in p or "count" in p for p in verdict(pl, stripped))


def test_deleting_the_ready_stores_leaves_polls_without_a_cause():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    stripped = mutate(text, lambda ln: None if ln.startswith("evw") and f"status={hx(rl.READY)}" in ln else ln)
    assert any("does not follow the kernel's store" in p or "replay" in p for p in verdict(pl, stripped))


def test_an_old_ready_store_does_not_satisfy_a_later_hit():
    """The r1 check counted all earlier ready stores against all earlier hits: a ready that was cleared long ago must not explain a hit
    that has no transition of its own. One hit is moved to an event whose ready/busy pair is elsewhere in the step."""
    pl = plan("present", ["status1"])
    text = good_log(pl)
    lines = text.splitlines()
    k = next(i for i, ln in enumerate(lines) if ln.startswith("pollhit 4"))
    lines.insert(k + 1, lines[k])                       # the same hit twice: one transition cannot explain two hits
    assert any("hits" in p or "two TestEvent hits" in p for p in verdict(pl, "\n".join(lines) + "\n"))


def test_a_hit_far_from_its_transition_fails():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    k = next(ln for ln in text.splitlines() if ln.startswith("pollhit 4"))
    t = int(k.split("t=")[1])
    moved = text.replace(k, f"pollhit 4 t={t + rl.POLL_GAP + 50}")
    assert verdict(pl, moved)


def test_a_transition_that_replays_wrongly_fails():
    """Two ready stores in a row, or a store that does not lead to the state the control block was read in, fails."""
    pl = plan("present", ["status1"])
    text = good_log(pl)
    k = next(ln for ln in text.splitlines() if ln.startswith("evw 4") and f"status={hx(rl.READY)}" in ln)
    doubled = text.replace(k, k + "\n" + k, 1)
    assert any("twice in a row" in p or "out of order" in p or "replay" in p or "count" in p for p in verdict(pl, doubled))


def test_a_start_state_that_is_not_the_last_end_state_fails():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    n = step_number(pl, "status1", "_card_info-1")
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[n]
    k = next(i for i in range(lo, hi) if lines[i].startswith("evs call"))
    words = lines[k].split(" ")[2].split(",")
    words[3] = hx(rl.READY)
    lines[k] = "evs call " + ",".join(words)
    assert any("start differ" in p or "replay" in p for p in verdict(pl, "\n".join(lines) + "\n"))


def test_a_status_that_is_neither_ready_nor_busy_fails():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    k = next(ln for ln in text.splitlines() if ln.startswith("evw 4"))
    bad = text.replace(k, re.sub(r"status=[0-9a-f]{8}", "status=00001000", k), 1)
    assert any("neither ready nor busy" in p for p in verdict(pl, bad))


def test_a_log_out_of_time_order_fails():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    k = next(ln for ln in text.splitlines() if ln.startswith("evw 4"))
    t = int(k.split("t=")[1])
    assert any("out of order" in p for p in verdict(pl, text.replace(k, k.replace(f"t={t}", "t=5"), 1)))


def test_a_run_that_timed_out_is_never_a_pass(world, capsys):
    """Finding 2: a complete log, `PASS` in the result file and exit status 0, but the wrapper had to stop Redux: a FAIL."""
    code, out, err = run_main(world, capsys, Fake(timed_out=True))
    assert code == 1 and out.startswith("== present: wall-clock timeout") and not out.startswith("== present: PASS")
    code, out, err = run_main(world, capsys, Fake(timed_out=True, returncode=-9))
    assert code == 1 and "timeout" in out


def test_the_b_vector_lines_are_required_and_correlated():
    """Finding 3: the 300 UnDeliverEvent calls of `_bu_init` and the DeliverEvent before every software-class delivery are evidence."""
    pl = plan("present", ["files1"])
    text = good_log(pl)
    n = step_number(pl, "init", "_bu_init")
    assert any(ln.startswith("kb 32") for ln in text.splitlines())
    assert verdict(pl, delete(text, "kb", n))
    assert verdict(pl, delete(text, "kbn", n))
    assert verdict(pl, delete(text, "kb"))
    # a DeliverEvent with no store of a matching event after it
    k = next(ln for ln in text.splitlines() if ln.startswith("kb 7"))
    lines = text.splitlines()
    i = lines.index(k)
    del lines[i + 1:i + 4]
    assert verdict(pl, "\n".join(lines) + "\n")
    # a software-class ready store with no DeliverEvent through the B vector before it
    stripped = mutate(text, lambda ln: None if ln.startswith("kb 7") else ln)
    assert any("DeliverEvent" in p or "B-vector" in p for p in verdict(pl, stripped))
    # a B-vector call for a class the stub did not open
    bad = text.replace(k, k.replace("a0=f4000001", "a0=f4000009"), 1)
    assert any("no event the stub opened" in p for p in verdict(pl, bad))


def test_the_setup_needs_eight_distinct_events_and_a_usable_table():
    """Finding 5: eight copies of one record, a missing or duplicate index, equal handles, a table that is not RAM or too small."""
    pl = plan("present", ["status1"])
    text = good_log(pl)
    lines = text.splitlines()
    recs = [i for i, ln in enumerate(lines) if ln.startswith("evcb ")]
    assert len(recs) == 8

    def edit(fn):
        ls = list(lines)
        fn(ls)
        return "\n".join(ls) + "\n"

    def copies(ls):
        for i in recs:
            ls[i] = ls[recs[0]]
    assert any("indices" in p or "distinct" in p for p in verdict(pl, edit(copies)))

    def missing(ls):
        del ls[recs[3]]
    assert any("indices" in p for p in verdict(pl, edit(missing)))

    def dup_index(ls):
        ls[recs[3]] = ls[recs[3]].replace("evcb 3 ", "evcb 2 ", 1)
    assert any("indices" in p for p in verdict(pl, edit(dup_index)))

    def same_handle(ls):
        ls[recs[5]] = ls[recs[5]].replace(f"handle={hx(0xF1000005)}", f"handle={hx(0xF1000004)}", 1)
    assert any("not distinct" in p for p in verdict(pl, edit(same_handle)))

    def not_a_handle(ls):
        ls[recs[5]] = ls[recs[5]].replace(f"handle={hx(0xF1000005)}", f"handle={hx(0x00000005)}", 1)
    assert any("is not a handle" in p for p in verdict(pl, edit(not_a_handle)))

    tab = next(i for i, ln in enumerate(lines) if ln.startswith("evcbtab"))
    for what, line in (("bad base and size", "evcbtab base=fffffff0 size=00000000"), ("unaligned", "evcbtab base=00008d09 size=000001c0"),
                       ("outside RAM", "evcbtab base=00200000 size=000001c0"), ("past the end of RAM", "evcbtab base=001fff00 size=000001c0"),
                       ("too small for the handles", "evcbtab base=00008d08 size=000000c0"), ("empty", "evcbtab base=00008d08 size=00000000"),
                       ("a bus address", "evcbtab base=1f801000 size=000001c0")):
        def table(ls, line=line):
            ls[tab] = line
        assert any("table" in p or "outside" in p for p in verdict(pl, edit(table))), what


def test_the_table_may_be_addressed_through_kseg0_or_kuseg():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    assert verdict(pl, text.replace("evcbtab base=00008d08", "evcbtab base=80008d08")) == []
    assert verdict(pl, text.replace("evcbtab base=00008d08", "evcbtab base=a0008d08")) == []


def test_a_vertical_blank_count_must_agree_and_the_blanks_be_a_period_apart():
    pl = plan("present", ["idle"])
    text = good_log(pl)
    k = next(ln for ln in text.splitlines() if ln.startswith("vs t="))
    assert any("vertical blank" in p for p in verdict(pl, text.replace(k + "\n", "", 1)))
    t = int(k.split("t=")[1])
    assert any("apart" in p or "missing" in p or "counted" in p for p in verdict(pl, text.replace(k, f"vs t={t + 3 * rl.VS_PERIOD // 2}", 1)))


def test_a_setup_that_reads_other_control_blocks_than_it_opened_fails():
    pl = plan("present", ["status1"])
    text = good_log(pl).replace(f"class={hx(0xF0000011)}", f"class={hx(0xF0000012)}", 1)
    assert any("not what was opened" in p for p in check(pl, text))


def test_the_identity_of_each_step_must_match_the_plan():
    pl = plan("present", ["status1"])
    text = good_log(pl).replace("step _card_load", "step _card_loadX", 1)
    assert any("identity" in p for p in check(pl, text))
    text = good_log(pl).replace(f"fn={hx(addr_of('_card_load'))}", f"fn={hx(0x1234)}", 1)
    assert any("identity" in p for p in check(pl, text))


def test_a_descriptor_argument_must_be_the_last_opens_return():
    pl = plan("present", ["files1"])
    text = good_log(pl)
    lines = text.splitlines()
    k = next(i for i, ln in enumerate(lines) if ln.startswith("step close-create-1blk"))
    lines[k] = lines[k].replace("args=00000002", "args=00000007")
    assert any("descriptor" in p for p in check(pl, "\n".join(lines) + "\n"))


def test_a_vsync_zero_needs_a_vertical_blank():
    pl = plan("present", ["idle"])
    assert any("vertical blank" in p for p in check(pl, delete(good_log(pl), "vs")))


def test_counts_and_the_final_marker():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    assert any("done" in p for p in check(pl, text.replace("done\n", "")))
    assert any("steps logged" in p for p in check(pl[:-1], text))
    logs = rl.parse_log(text)
    assert any("PASS" in p for p in rl.validate(pl, logs, text, "PASS steps=1"))


def test_a_step_that_does_not_wait_may_not_show_wait_observations():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    k = next(i for i, ln in enumerate(text.splitlines()) if ln.startswith("step _card_info-1"))
    lines = text.splitlines()
    lines.insert(k + 2, "pollhit 0 t=5")
    assert any("does not wait" in p for p in check(pl, "\n".join(lines) + "\n"))


def test_a_second_line_of_a_once_per_step_kind_is_malformed():
    pl = plan("present", ["status1"])
    text = good_log(pl)
    for prefix in ("evcbtab", "evs call", "evs idle", "evn", "kbn", "vsn"):
        k = next(ln for ln in text.splitlines() if ln.startswith(prefix))
        with pytest.raises(ValueError):
            rl.parse_log(text.replace(k, k + "\n" + k, 1))


def test_event_states_start_from_the_opened_status():
    pl = plan("present", ["status1"])
    per = rl.event_states(rl.parse_log(good_log(pl)))
    assert per[0][0][2] == rl.BUSY and any(s == rl.READY for _, _, s in per[0])


def test_the_summary_line_counts_the_b_vector_and_the_ready_stores_by_class():
    pl = plan("present")
    line = rl.bvector_summary(rl.parse_log(good_log(pl)))
    assert line.startswith("B vector: DeliverEvent F4000001 ") and "F0000011 0;" in line and "ready stores F4000001 " in line


# --- running with Redux mocked -------------------------------------------------------------------------------------------------------

class Fake:
    """smoke.run_group replaced: writes the probe's log and result the way the Lua side would."""

    def __init__(self, variant="present", log_text=None, result=None, returncode=0, timed_out=False, exception=None, raises=None, only=None,
                 bios_lines=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios_lines = list(bios_lines)
        self.variant, self.only = variant, only
        self.log_text, self.result, self.returncode = log_text, result, returncode
        self.timed_out, self.exception, self.raises = timed_out, exception, raises
        self.calls = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, cwd, timeout, env))
        if self.raises:
            raise self.raises
        pl = plan(self.variant, self.only)
        text = self.log_text if self.log_text is not None else good_log(pl)
        result = self.result if self.result is not None else f"PASS steps={len(pl)}"
        Path(env["MML_LIBCARD_PLAN"]).with_name("probe.log").write_text(text)
        for p in pl:
            for tag, _slot in p.get("cards", ()):
                (Path(env["MML_LIBCARD_PLAN"]).with_name("snap") / f"{tag}.mcd").write_bytes(CARD)
        if result != "none":
            Path(env["MML_LIBCARD_RESULT"]).write_text(result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        run.bios_lines.extend(self.bios_lines)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("ROCK_NEO.EXE", "main.elf", "MML.bin"):
        (build / "us" / name).write_bytes(b"x")
    (build / "us" / "MML.cue").write_text('FILE "MML.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    for mod_name, value in (("BUILD", build), ("DEFAULT_OUT", build / "pc" / "libcard"), ("SCRATCH_PARENT", build / "pc" / "libcard-work"),
                            ("DEFAULT_CUE", build / "us" / "MML.cue"), ("EXE", build / "us" / "ROCK_NEO.EXE"), ("ELF", build / "us" / "main.elf")):
        monkeypatch.setattr(rl, mod_name, value)
    monkeypatch.setattr(rl.rc, "BUILD", build)
    names = {s["fn"] for s in rl.make_steps("present")} | set(rl.KERNEL_NAMES.values()) | {rl.HOOK}
    names = {n for n in names if n not in rl.STUB_SYMBOLS}
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 4 * i, 4, "func") for i, n in enumerate(sorted(names))])
    syms = {s: 0x801E0000 + 4 * i for i, s in enumerate(rl.STUB_SYMBOLS)}
    syms["load"] = 0x801E0000
    ADDR.clear()
    ADDR.update({n: 0x80070000 + 4 * i for i, n in enumerate(sorted(names))})
    ADDR.update(syms)
    monkeypatch.setattr(rl, "build_stub", lambda work: (work / "stub.bin", syms))
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux)


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        code = rl.main(["--redux", str(world["redux"]), *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return code, cap.out, cap.err


def test_a_clean_run_exits_0_keeps_the_log_and_prints_one_line_per_step(world, capsys):
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 0, err
    assert "== present: PASS steps=" in out and out.count("\n") == len(rl.make_steps("present")) + 2     # + the B-vector summary
    assert "B vector: DeliverEvent F4000001" in out
    assert (world["build"] / "pc" / "libcard" / "present.log").read_text().endswith("done\n")
    cmd, cwd, timeout, env = fake.calls[0]
    assert "-memcard1" in cmd and "-memcard2" in cmd and str(cwd).startswith(str(world["build"]))
    assert Path(env["MML_LIBCARD_PLAN"]).parent == cwd
    assert not list((world["build"] / "pc" / "libcard-work").iterdir())      # the scratch directory is removed


def test_the_bios_reaches_the_retained_record_and_the_result_line(world, capsys):
    code, out, err = run_main(world, capsys, Fake())
    assert code == 0 and "BIOS SCPH-7001 (US) (502224b6))" in out, err
    assert (world["build"] / "pc" / "libcard" / "present.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n"
    assert (world["build"] / "pc" / "libcard" / "present.log").read_text().endswith("done\n")       # the strictly parsed log is untouched


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    code, out, err = run_main(world, capsys, Fake(bios_lines=()))
    assert code == 0 and "BIOS unknown (Redux printed no BIOS start-up line)" in out
    assert (world["build"] / "pc" / "libcard" / "present.bios").read_text() == "bios ?\n"


class Sequence:
    """smoke.run_group replaced by one Fake per call, in order."""

    def __init__(self, *fakes):
        self.fakes = list(fakes)
        self.n = 0

    def __call__(self, *a, **kw):
        fake = self.fakes[min(self.n, len(self.fakes) - 1)]
        self.n += 1
        return fake(*a, **kw)


OTHER = ("Known BIOS detected: OpenBIOS",)


def test_two_variants_on_different_bioses_fail_and_keep_every_runs_diagnostics(world, capsys):
    fakes = Sequence(Fake("present"), Fake("swapped", bios_lines=OTHER))
    code, out, err = run_main(world, capsys, fakes, "--variant", "present", "--variant", "swapped")
    assert code == 1 and "the runs loaded different BIOSes" in err and "OpenBIOS" in err and "SCPH-7001 (US) (502224b6)" in err
    d = world["build"] / "pc" / "libcard"
    assert (d / "present.bios").read_text() == "bios SCPH-7001 (US) (502224b6)\n" and (d / "swapped.bios").read_text() == "bios OpenBIOS\n"
    assert (d / "present.log").is_file() and (d / "swapped.log").is_file()


def test_two_variants_with_one_unknown_bios_are_not_a_mismatch(world, capsys):
    code, out, err = run_main(world, capsys, Sequence(Fake("present"), Fake("swapped", bios_lines=())), "--variant", "present", "--variant", "swapped")
    assert code == 0 and "different BIOSes" not in err and "BIOS unknown" in out
    code, out, err = run_main(world, capsys, Sequence(Fake("present", bios_lines=()), Fake("swapped", bios_lines=())),
                              "--variant", "present", "--variant", "swapped")
    assert code == 0 and err == ""


def test_a_symlink_where_the_bios_record_goes_is_a_setup_error(world, capsys, tmp_path):
    out_dir = world["build"] / "pc" / "libcard"
    out_dir.mkdir(parents=True)
    (out_dir / "present.bios").symlink_to(tmp_path / "elsewhere")
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and "BIOS record" in err and fake.calls == [] and not (tmp_path / "elsewhere").exists()


def test_the_nocard_variant_writes_its_own_settings(world, capsys):
    seen = []

    class F(Fake):
        def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
            seen.append((Path(cwd) / "pcsx.json").read_text())
            return super().__call__(cmd, cwd, env, timeout, log=log, **kw)

    code, out, err = run_main(world, capsys, F("nocard"), "--variant", "nocard")
    assert code == 0, err
    assert '"Mcd2Inserted": false' in seen[0]


def test_only_selects_cases_and_keeps_init_and_idle(world, capsys):
    code, out, err = run_main(world, capsys, Fake(only=["files2"]), "--only", "files2")
    assert code == 0, err
    assert "status1/" not in out and "files2/" in out and "init/" in out and "idle/" in out


def test_an_unknown_case_and_list(world, capsys):
    code, out, err = run_main(world, capsys, Fake(), "--only", "nope")
    assert code == 2 and "unknown case" in err
    code, out, err = run_main(world, capsys, Fake(), "--list")
    assert code == 0 and out.splitlines()[0] == "present: init: ResetCallback"


def test_a_missing_redux_a_missing_exe_or_an_outside_out_is_a_setup_error(world, capsys, tmp_path):
    assert rl.main(["--redux", str(tmp_path / "none")]) == 2
    assert "make redux" in capsys.readouterr().err
    code, out, err = run_main(world, capsys, Fake(), "--out", str(tmp_path / "elsewhere"))
    assert code == 2 and "build" in err
    (world["build"] / "us" / "ROCK_NEO.EXE").unlink()
    code, out, err = run_main(world, capsys, Fake())
    assert code == 2 and "make" in err


def test_a_symlinked_log_is_refused_before_redux_starts(world, capsys, tmp_path):
    out = world["build"] / "pc" / "libcard"
    out.mkdir(parents=True)
    target = tmp_path / "victim"
    target.write_text("keep")
    (out / "present.log").symlink_to(target)
    fake = Fake()
    code, o, err = run_main(world, capsys, fake)
    assert code == 2 and not fake.calls and target.read_text() == "keep"


def revalidate_world(world, monkeypatch):
    """A retained capture under build/rv and a build_stub that records whether anything was assembled."""
    rv = world["build"] / "rv"
    rv.mkdir()
    (rv / "present.log").write_text(good_log(plan("present")))
    assembled = []
    real = rl.build_stub
    monkeypatch.setattr(rl, "build_stub", lambda work: assembled.append(work) or real(work))
    return rv, assembled


def test_revalidate_works_and_removes_its_scratch_directory(world, capsys, monkeypatch):
    rv, assembled = revalidate_world(world, monkeypatch)
    code = rl.main(["--revalidate", str(rv)])
    out = capsys.readouterr()
    assert code == 0, out.err
    assert assembled and not assembled[0].exists()
    assert "capture BIOS not recorded" in out.out          # a capture from before the record existed says so


def test_revalidate_prints_the_bios_of_the_capture(world, capsys, monkeypatch):
    rv, assembled = revalidate_world(world, monkeypatch)
    (rv / "present.bios").write_text("bios SCPH-7001 (US) (502224b6)\n")
    assert rl.main(["--revalidate", str(rv)]) == 0
    assert "capture BIOS SCPH-7001 (US) (502224b6)" in capsys.readouterr().out


@pytest.mark.parametrize("where", ["parent", "ancestor"])
def test_revalidate_refuses_a_symlinked_scratch_parent_or_ancestor_before_creating_anything(world, capsys, monkeypatch, tmp_path, where):
    rv, assembled = revalidate_world(world, monkeypatch)
    victim = tmp_path / "victim"
    victim.mkdir()
    link = rl.SCRATCH_PARENT if where == "parent" else rl.SCRATCH_PARENT.parent
    link.parent.mkdir(parents=True, exist_ok=True)
    link.symlink_to(victim)
    code = rl.main(["--revalidate", str(rv)])
    err = capsys.readouterr().err
    assert code == 2 and "symbolic link" in err and "setup error" in err
    assert not assembled and list(victim.iterdir()) == []


def test_revalidate_scratch_failures_are_setup_errors(world, capsys, monkeypatch):
    rv, assembled = revalidate_world(world, monkeypatch)
    rl.SCRATCH_PARENT.parent.mkdir(parents=True, exist_ok=True)
    rl.SCRATCH_PARENT.write_text("a file where the directory should be")
    assert rl.main(["--revalidate", str(rv)]) == 2
    assert "setup error" in capsys.readouterr().err and not assembled
    rl.SCRATCH_PARENT.unlink()
    monkeypatch.setattr(rl.tempfile, "mkdtemp", lambda **kw: (_ for _ in ()).throw(PermissionError(13, "Permission denied")))
    assert rl.main(["--revalidate", str(rv)]) == 2
    assert "Permission denied" in capsys.readouterr().err and not assembled


def test_a_probe_that_logged_too_few_steps_fails(world, capsys):
    pl = plan("present")
    code, out, err = run_main(world, capsys, Fake(log_text=good_log(pl[:-3]) ))
    assert code == 1 and "evidence is incomplete" in out and "steps logged" in out


def test_pass_needs_the_final_marker(world, capsys):
    code, out, err = run_main(world, capsys, Fake(log_text=good_log(plan("present")).replace("done\n", "")))
    assert code == 1 and "done" in out


def test_a_malformed_log_is_a_failure_not_a_traceback(world, capsys):
    code, out, err = run_main(world, capsys, Fake(log_text="case c\nbogus line\n"))
    assert code == 1 and "does not parse" in out


def test_a_failed_run_is_exit_1_and_keeps_its_log(world, capsys):
    code, out, err = run_main(world, capsys, Fake(result="FAIL kaboom", returncode=1, log_text="case init\n"))
    assert code == 1 and "kaboom" in out
    assert (world["build"] / "pc" / "libcard" / "present.log").exists()


def test_a_cpu_exception_and_a_timeout_are_exit_1(world, capsys):
    code, out, err = run_main(world, capsys, Fake(exception="exception 4 at pc=80070000"))
    assert code == 1 and "CPU exception" in out
    code, out, err = run_main(world, capsys, Fake(result="none", timed_out=True, log_text="case init\n"))
    assert code == 1 and "timeout" in out


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    code, out, err = run_main(world, capsys, Fake(raises=smoke.Terminated(15)))
    assert code == 128 + 15 and "signal 15" in err


def _sidecar_dir(world):
    return world["build"] / "pc" / "libcard"


def test_the_bios_record_is_refused_as_a_hard_link_or_a_directory_before_anything_runs(world, capsys, tmp_path):
    out_dir = _sidecar_dir(world)
    out_dir.mkdir(parents=True)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    rec = out_dir / "present.bios"
    os.link(sentinel, rec)
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and "hard links" in err and fake.calls == [] and sentinel.read_text() == "keep me\n"
    rec.unlink()
    rec.mkdir()                                               # not a plain file
    fake = Fake()
    code, out, err = run_main(world, capsys, fake)
    assert code == 2 and ("not a plain file" in err or "is a directory" in err) and fake.calls == []


def test_a_link_put_where_the_bios_record_goes_after_the_check_is_not_followed(world, capsys, tmp_path):
    """Between the preflight and the write (while Redux runs) the record's place becomes a link: refused, the target untouched."""
    out_dir = _sidecar_dir(world)
    sentinel = tmp_path / "sentinel.txt"
    sentinel.write_text("keep me\n")
    inner = Fake()

    def swapping(cmd, cwd, env, timeout, log=None, **kw):
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / "present.bios").symlink_to(sentinel)
        return inner(cmd, cwd, env, timeout, log, **kw)

    code, out, err = run_main(world, capsys, swapping)
    assert code == 2 and "symbolic link" in err and "Traceback" not in err, err
    assert sentinel.read_text() == "keep me\n"


# --- T1: the peek, the masked waits, the card copies, the images, the BIOS option ------------------------------------------------------

def replace_in_step(text, pl, case, tag, old, new):
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[step_number(pl, case, tag)]
    out = [ln.replace(old, new) if lo <= k < hi else ln for k, ln in enumerate(lines)]
    return "\n".join(out) + "\n"


def test_a_peek_must_find_a_ready_event_that_is_still_ready():
    pl = plan("stale", ["stale_iii"])
    text = good_log(pl)
    assert check(pl, text) == []
    k = next(p for p in pl if p["fname"] == "r_peek")
    ret_hex = f"{1 + next(j for j in range(8) if (k['args'][1] >> j) & 1):08x}"
    assert ret_hex in text
    bad = replace_in_step(text, pl, k["case"], k["tag"], f"ret 1 {ret_hex}", "ret 1 00000000")
    assert any("peek found no ready event" in p for p in check(pl, bad))
    # an event outside the mask: the returned index must be one of the peeked ones
    other = 1 + next(j for j in range(8) if not (k["args"][1] >> j) & 1)
    bad = replace_in_step(text, pl, k["case"], k["tag"], f"ret 1 {ret_hex}", f"ret 1 {other:08x}")
    assert any("peek found no ready event" in p for p in check(pl, bad))
    # an event that is not ready at the end of the step
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[step_number(pl, k["case"], k["tag"])]
    idle = next(i for i in range(lo, hi) if lines[i].startswith("evs idle"))
    cells = lines[idle].split(" ")[2].split(",")
    cells[int(ret_hex, 16) - 1] = hx(rl.BUSY)
    lines[idle] = "evs idle " + ",".join(cells)
    assert check(pl, "\n".join(lines) + "\n")                           # the end state no longer matches the replay either


def test_a_peek_step_may_not_show_wait_observations():
    pl = plan("stale", ["stale_iii"])
    text = good_log(pl)
    k = next(p for p in pl if p["fname"] == "r_peek")
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[step_number(pl, k["case"], k["tag"])]
    lines.insert(hi - 1, "wait mask=00000010 hits=1 rounds=3 seen=4")
    assert any("wait observations" in p for p in check(pl, "\n".join(lines) + "\n"))


def test_the_stale_variant_peeks_after_each_producer_and_the_trials_are_numbered_apart():
    steps = rl.make_steps("stale")
    peeks = [s for s in steps if s["fn"] == "r_peek"]
    assert len(peeks) >= 40 and all(s["args"][0] == rl.PEEK_ROUNDS for s in peeks)
    for s in peeks:
        i = steps.index(s)
        assert steps[i + 1]["fn"] in ("r_peek", "firstfile", "nextfile", "open", "read", "write", "close", "format", "_card_info",
                                         "_card_load")                    # the call follows at once: nothing between the peek and it
    tags = [(s["case"], s["tag"]) for s in steps]
    assert len(tags) == len(set(tags))


def test_a_wait_with_a_mask_takes_only_the_events_of_its_mask():
    pl = plan("gameseq")
    text = good_log(pl)
    waits = [(k, p) for k, p in enumerate(pl) if p.get("wait") and len(p["args"]) > 2 and p["args"][2]]
    assert waits and check(pl, text) == []
    k, p = waits[0]
    out_of_mask = next(j for j in range(8) if not (p["args"][2] >> j) & 1)
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[k]
    hit = next(i for i in range(lo, hi) if lines[i].startswith("pollhit"))
    lines[hit] = f"pollhit {out_of_mask} t={lines[hit].split('t=')[1]}"
    assert any("outside the wait's mask" in x for x in check(pl, "\n".join(lines) + "\n"))


def test_the_card_copies_are_asked_for_by_the_plan_and_checked():
    pl = plan("fresh")
    text = good_log(pl)
    ask = [(p["case"], p["tag"], c) for p in pl for c in p.get("cards", ())]
    assert ask and check(pl, text) == []
    case, tag, (ctag, slot) = ask[0]
    wrong_slot = replace_in_step(text, pl, case, tag, f"card {ctag} slot={slot}", f"card {ctag} slot={1 - slot}")
    assert any("is slot" in x for x in check(pl, wrong_slot))
    short = replace_in_step(text, pl, case, tag, f"len={rl.mcd_inspect.SIZE}", "len=131071")
    assert any("131071 bytes" in x for x in check(pl, short))
    extra = replace_in_step(text, pl, case, tag, f"card {ctag} ", "card extra-copy ")
    got = check(pl, extra)
    assert any("did not ask for" in x for x in got) and any("is missing" in x for x in got)


def test_a_live_run_compares_each_card_line_with_the_copy_the_probe_wrote():
    pl = plan("fresh")
    logs = rl.parse_log(good_log(pl))
    tags = [c[0] for p in pl for c in p.get("cards", ())]
    snaps = {t: CARD for t in tags}
    assert rl.validate(pl, logs, good_log(pl), f"PASS steps={len(pl)}", snaps) == []
    assert any("not there" in x for x in rl.validate(pl, logs, good_log(pl), f"PASS steps={len(pl)}", {k: v for k, v in snaps.items() if k != tags[0]}))
    assert any("hash" in x for x in rl.validate(pl, logs, good_log(pl), f"PASS steps={len(pl)}", {**snaps, tags[0]: b"\x01" + CARD[1:]}))
    assert any("bytes" in x for x in rl.validate(pl, logs, good_log(pl), f"PASS steps={len(pl)}", {**snaps, tags[0]: CARD[:100]}))


def test_the_card_record_of_a_retained_capture_is_tied_to_its_log():
    pl = plan("fresh")
    logs = rl.parse_log(good_log(pl))
    rl.attach_cards(logs, {c[0]: CARD for p in pl for c in p.get("cards", ())})
    text = rl.cards_text(logs)
    assert sum(1 for ln in text.splitlines() if ln.startswith("== ")) == sum(len(p.get("cards", ())) for p in pl)
    assert "header: magic=MC" in text and "changed since nothing earlier" in text and "changed since fresh1:snap-boot-1: none" in text
    assert rl.cards_problems(pl, logs, text) == []
    assert rl.cards_problems(pl, logs, None) == ["the card record (<variant>.cards.txt) is missing"]
    assert rl.cards_problems(pl, logs, text.replace("fnv=", "fnv=0", 1))
    lines = text.splitlines()
    last = max(k for k, ln in enumerate(lines) if ln.startswith("== "))
    assert rl.cards_problems(pl, logs, "\n".join(lines[:last]))                 # the last copy's header is gone
    assert rl.cards_problems(plan("present"), rl.parse_log(good_log(plan("present"))), None) == []      # no card step: no record needed
    assert "\\x" not in text


def test_the_variants_start_from_images_the_formula_builds_and_slot_two_is_empty_only_where_stated(world):
    import json
    for v, imgs in rl.VARIANT_IMAGES.items():
        assert v in rl.VARIANT_CASES
        for slot, name in imgs.items():
            assert slot in (0, 1) and (name in rl.mcd_inspect.IMAGES or name.startswith("file:build/pc/card-image/"))
    for v in rl.VARIANT_CASES:
        has2 = json.loads(rl.settings_json(v))["emulator"]["Mcd2Inserted"]
        assert has2 == (v not in rl.SLOT2_EMPTY), v
    assert set(rl.SLOT2_EMPTY) == {"nocard", "stale", "emptywr"}


def test_the_variants_images_are_written_where_redux_reads_them_and_the_card_steps_pass(world, capsys):
    seen = {}

    class F(Fake):
        def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
            seen["cmd"] = cmd
            seen["mc1"] = (Path(cwd) / "mc1.mcd").exists() and (Path(cwd) / "mc1.mcd").read_bytes()
            return super().__call__(cmd, cwd, env, timeout, log=log, **kw)

    code, out, err = run_main(world, capsys, F("populated"), "--variant", "populated")
    assert code == 0, err
    assert seen["mc1"] == rl.mcd_inspect.image("populated")
    assert "card " in out and "-bios" not in seen["cmd"]
    cards = (world["build"] / "pc" / "libcard" / "populated.cards.txt").read_text()
    assert cards.startswith("== ") and "BASLUS-00603-DASH00" in cards


def test_the_bios_option_puts_the_file_before_the_image_and_a_missing_file_is_a_setup_error(world, capsys, tmp_path):
    bios = tmp_path / "bios.bin"
    bios.write_bytes(b"x")
    seen = {}

    class F(Fake):
        def __call__(self, cmd, *a, **kw):
            seen["cmd"] = cmd
            return super().__call__(cmd, *a, **kw)

    code, out, err = run_main(world, capsys, F(), "--bios", str(bios))
    assert code == 0, err
    cmd = seen["cmd"]
    assert cmd[cmd.index("-bios") + 1] == str(bios.resolve()) and cmd.index("-bios") < cmd.index("-iso")
    code, out, err = run_main(world, capsys, Fake(), "--bios", str(tmp_path / "nope.bin"))
    assert code == 2 and "bios" in err.lower()


def test_the_default_bios_is_the_scph7001_beside_the_redux_binary_and_none_leaves_redux_its_fallback(world, capsys):
    seen = {}

    class F(Fake):
        def __call__(self, cmd, *a, **kw):
            seen["cmd"] = cmd
            return super().__call__(cmd, *a, **kw)

    code, out, err = run_main(world, capsys, F())
    assert code == 0, err
    assert "-bios" not in seen["cmd"]                                   # no file beside the binary: Redux's own choice
    beside = world["redux"].parent / "Scph7001.bin"
    beside.write_bytes(b"x")
    code, out, err = run_main(world, capsys, F())
    assert code == 0, err
    cmd = seen["cmd"]
    assert cmd[cmd.index("-bios") + 1] == str(beside) and cmd.index("-bios") < cmd.index("-iso")
    code, out, err = run_main(world, capsys, F(), "--bios", "none")
    assert code == 0, err
    assert "-bios" not in seen["cmd"]


# --- review r1 finding 2: the BIOS input may not be, or live in, what the run writes ---------------------------------------------------

@pytest.mark.parametrize("where", ["present.log", "present.bios", "present.cards.txt", "other-name.bin"])
def test_a_bios_that_is_an_output_or_lives_in_the_output_directory_is_refused_untouched(world, capsys, where):
    out = world["build"] / "pc" / "libcard"
    out.mkdir(parents=True)
    bios = out / where
    bios.write_bytes(b"the user's BIOS")
    before = sorted(p.name for p in out.iterdir())
    fake = Fake()
    code, o, err = run_main(world, capsys, fake, "--bios", str(bios))
    assert code == 2 and ("output" in err or "inside" in err), err
    assert bios.read_bytes() == b"the user's BIOS" and sorted(p.name for p in out.iterdir()) == before
    assert not fake.calls and not (world["build"] / "pc" / "libcard-work").exists()           # Redux never started, no scratch directory


def test_a_bios_reached_through_a_symlink_or_a_hard_link_to_an_output_is_refused(world, capsys, tmp_path):
    out = world["build"] / "pc" / "libcard"
    out.mkdir(parents=True)
    (out / "present.log").write_bytes(b"old log")
    link = tmp_path / "bios-link.bin"
    link.symlink_to(out / "present.log")
    fake = Fake()
    code, o, err = run_main(world, capsys, fake, "--bios", str(link))
    assert code == 2 and not fake.calls and (out / "present.log").read_bytes() == b"old log"
    hard = tmp_path / "bios-hard.bin"
    os.link(out / "present.log", hard)
    code, o, err = run_main(world, capsys, fake, "--bios", str(hard))
    assert code == 2 and not fake.calls and hard.read_bytes() == b"old log"          # (the output itself has two links now: refused either way)


def test_a_bios_in_the_scratch_directory_is_refused_and_the_default_bios_beside_redux_is_not(world, capsys):
    work = world["build"] / "pc" / "libcard-work"
    work.mkdir(parents=True)
    (work / "bios.bin").write_bytes(b"x")
    fake = Fake()
    code, o, err = run_main(world, capsys, fake, "--bios", str(work / "bios.bin"))
    assert code == 2 and not fake.calls and (work / "bios.bin").read_bytes() == b"x"
    (world["redux"].parent / "Scph7001.bin").write_bytes(b"x")
    code, o, err = run_main(world, capsys, Fake())
    assert code == 0, err


def test_the_redux_binary_and_the_disc_image_are_protected_the_same_way(world, capsys, tmp_path):
    out = world["build"] / "pc" / "libcard"
    out.mkdir(parents=True)
    redux = out / "present.log"
    redux.write_text("")
    fake = Fake()
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        code = rl.main(["--redux", str(redux)])
    finally:
        mp.undo()
    assert code == 2 and not fake.calls and "output" in capsys.readouterr().err


# --- review r1 finding 3: a retained card record must be a complete structural record, tied to the log -------------------------------------

CARD_IMAGES = ("populated", "dirty", "formatted", "full")


def cards_world(variant, images=CARD_IMAGES):
    """(plan, logs, text): the variant's card copies, each a different image in turn (so `changed since` has real content), the log's
    hashes those of the copies, and the record `cards_text` makes of them."""
    pl = plan(variant)
    logs = rl.parse_log(good_log(pl))
    snaps, n = {}, 0
    for st in logs:
        for tag, (slot, size, _h) in list(st.cards.items()):
            data = rl.mcd_inspect.image(images[n % len(images)])
            n += 1
            st.cards[tag] = (slot, size, rl.fnv1a(data))
            snaps[tag] = data
    rl.attach_cards(logs, snaps)
    return pl, logs, rl.cards_text(logs)


def record_lines(text):
    """[(index in the file's lines, is a body line)]: the record's lines, headers apart."""
    return [(i, not ln.startswith("== ")) for i, ln in enumerate(text.splitlines())]


def record_mutations(text):
    """[(what, mutated text)] over every body line: deleted, blanked, its last token dropped; and every kind of line deleted from the
    whole record, and every body deleted with the headers kept."""
    lines = text.splitlines()
    out = []
    for i, ln in enumerate(lines):
        if ln.startswith("== "):
            continue
        out.append((f"delete line {i}", "\n".join(lines[:i] + lines[i + 1:]) + "\n"))
        out.append((f"blank line {i}", "\n".join(lines[:i] + ["  ?"] + lines[i + 1:]) + "\n"))
        # a directory line's trailing ` padding-nonzero` is an optional flag: the token before it (the sum) goes with it
        short = ln.rsplit(" ", 2 if ln.endswith(" padding-nonzero") else 1)[0]
        out.append((f"drop the last token of line {i}", "\n".join(lines[:i] + [short] + lines[i + 1:]) + "\n"))
        if ln.lstrip().startswith("chain "):
            # the chain's content changed against the directory it was derived from (review r2 finding 4): each block number, each state,
            # a block appended, the termination marker toggled, the name
            head, _, tail = ln.partition(": blocks ")
            blocks, _, rest = tail.partition(" ")
            seq = blocks.split("->")
            states = ln.rsplit(" states ", 1)[1].split("/")
            variants = []
            for j in range(len(seq)):
                alt = seq[:]
                alt[j] = str(int(alt[j]) % 15 + 1)
                variants.append((f"block {j}", f"{head}: blocks {'->'.join(alt)} {rest}"))
            variants.append(("a block appended", f"{head}: blocks {'->'.join(seq + ['15'])} {rest}"))
            for j in range(len(states)):
                alt = states[:]
                alt[j] = "0x52" if alt[j] != "0x52" else "0x53"
                variants.append((f"state {j}", ln.rsplit(" states ", 1)[0] + " states " + "/".join(alt)))
            variants.append(("the termination", ln.replace(" (chain does not end)", "") if "(chain does not end)" in ln
                             else ln.replace(" states ", " (chain does not end) states ")))
            variants.append(("the name", ln.replace(head.strip(), "chain 'ELSEWHERE'", 1)))
            for what, new_line in variants:
                if new_line != ln:
                    out.append((f"chain line {i}: {what}", "\n".join(lines[:i] + [new_line] + lines[i + 1:]) + "\n"))
    kinds = {re.match(r"\s+(\S+(?: frames| since)?)", ln).group(1) for ln in lines if not ln.startswith("== ")}
    for kind in sorted(kinds):
        keep = [ln for ln in lines if ln.startswith("== ") or not re.match(r"\s+" + re.escape(kind) + r"(?=\s|$)", ln)]
        out.append((f"delete every `{kind}` line", "\n".join(keep) + "\n"))
    out.append(("delete every body", "\n".join(ln for ln in lines if ln.startswith("== ")) + "\n"))
    return out


def record_survivors(pl, logs, text):
    assert rl.cards_problems(pl, logs, text) == [], rl.cards_problems(pl, logs, text)[:2]
    return [what for what, mutated in record_mutations(text) if not rl.cards_problems(pl, logs, mutated)]


CARD_VARIANTS = sorted(v for v in rl.VARIANT_CASES if any(p.get("cards") for p in plan(v)))


@pytest.mark.parametrize("variant", CARD_VARIANTS)
def test_the_card_record_sweeps_catch_every_deleted_blanked_or_truncated_line(variant):
    pl, logs, text = cards_world(variant)
    assert record_survivors(pl, logs, text) == []


def test_all_bodies_deleted_with_the_headers_kept_fails_where_the_old_check_passed():
    pl, logs, text = cards_world("fresh")
    headers = "\n".join(ln for ln in text.splitlines() if ln.startswith("== ")) + "\n"
    got = rl.cards_problems(pl, logs, headers)
    assert got and "not a complete structural record" in got[0]


@pytest.mark.skipif(not REAL, reason="set MML_LIBCARD_REAL_LOGS to the directory of retained captures (build/pc/libcard)")
@pytest.mark.parametrize("variant", CARD_VARIANTS)
def test_the_card_record_sweeps_on_a_retained_capture(variant):
    log, rec = Path(REAL) / f"{variant}.log", Path(REAL) / f"{variant}.cards.txt"
    if not log.is_file():
        pytest.skip(f"{log} not captured")
    pl = rl.capture_plan(variant)
    logs = rl.parse_log(log.read_text())
    assert rec.is_file(), "the retained capture has no card record"
    assert record_survivors(pl, logs, rec.read_text()) == []


def test_each_description_names_the_copy_before_it_and_says_none_only_for_equal_hashes():
    pl, logs, text = cards_world("populated")
    parts = rl.split_cards_text(text)
    # two bodies swapped: each now names a copy that is not the one before it in the log, or disagrees with the hashes
    a, b = 2, 5
    swapped = [(h, body) for h, body in parts]
    swapped[a], swapped[b] = (parts[a][0], parts[b][1]), (parts[b][0], parts[a][1])
    out = "\n".join(h + "\n" + "\n".join("  " + x for x in body) for h, body in swapped) + "\n"
    assert rl.cards_problems(pl, logs, out)
    # the same images in a row: `none` is right, and a listed change is wrong
    same = cards_world("populated", ("populated",))
    assert rl.cards_problems(*same) == []
    flipped = same[2].replace("none", "1 frames: 1 (block 0)", 1)
    assert any("`changed since` lists" in x for x in rl.cards_problems(same[0], same[1], flipped))
    # different images in a row: `none` is wrong
    pl2, logs2, text2 = cards_world("populated", ("populated", "dirty"))
    assert rl.cards_problems(pl2, logs2, text2) == []
    first_change = next(ln for ln in text2.splitlines() if "changed since" in ln and "frames:" in ln)
    assert any("`changed since` lists" in x for x in rl.cards_problems(pl2, logs2, text2.replace(first_change, first_change.split(": ")[0] + ": none", 1)))


def test_a_description_that_is_not_a_card_record_is_not_accepted_as_a_body():
    pl, logs, text = cards_world("fresh")
    first = next(i for i, ln in enumerate(text.splitlines()) if ln.startswith("== "))
    lines = text.splitlines()
    lines[first + 1:first + 2] = ["  size 100: not a card image"]
    assert any("complete structural record" in x for x in rl.cards_problems(pl, logs, "\n".join(lines) + "\n"))
    assert rl.cards_problems(pl, logs, "stray line\n" + text)


def test_a_live_run_whose_own_description_fails_the_record_check_is_not_a_pass(world, capsys, monkeypatch):
    monkeypatch.setattr(rl.mcd_inspect, "describe", lambda data: ["size 1: not a card image"])
    code, out, err = run_main(world, capsys, Fake("fresh"), "--variant", "fresh")
    assert code == 1 and "complete structural record" in out


# --- review r1 finding 4: the stale-NEW file trials run on real files; finding 5: the combined stale start ---------------------------------

def stale_calls(steps, case):
    """The call steps of a case's trials (the `X...` tags) and the `P...` set-up steps."""
    return ([s for s in steps if s["case"] == case and s["tag"].startswith("X")], [s for s in steps if s["case"] == case and s["tag"].startswith("P")])


def test_unfmt_gives_slot_two_the_populated_image_so_the_file_trials_open_real_files():
    assert rl.VARIANT_IMAGES["unfmt"] == {0: "unformatted", 1: "populated"}
    assert rl.settings_json("unfmt") and "unfmt" not in rl.SLOT2_EMPTY
    steps = rl.make_steps("unfmt")
    calls, preps = stale_calls(steps, "stale_err")
    opens = [s for s in preps if s["fn"] == "open"]
    assert {s["tag"].split("-")[1] for s in opens} == {"read", "write", "close"}
    assert all(s["expect"] == {"ret": "fd"} for s in opens)                   # the set-up must have returned a descriptor
    assert all(s["expect"] == {"ret": "nonzero"} for s in preps if s["fn"] == "firstfile")
    # the file the trials open is on slot 2 (index 1) and the image the variant gives that slot has it
    assert all(s["args"][0] == rl.save_name(1, 0) for s in opens)
    assert b"BASLUS-00603-DASH00" in rl.mcd_inspect.image(rl.VARIANT_IMAGES["unfmt"][1])


def test_every_stale_err_trial_that_is_not_a_set_up_failure_on_purpose_starts_with_the_new_flags_ready():
    steps = rl.make_steps("unfmt")
    calls, _ = stale_calls(steps, "stale_err")
    plain = [s for s in calls if "badfd" not in s["tag"]]
    assert len(plain) >= 11 and all(s["expect"].get("start_ready") == [3, 7] for s in plain)
    bad = [s for s in calls if "badfd" in s["tag"]]
    assert {s["fn"] for s in bad} == {"read", "write", "close"} and all(s["args"][0] == rl.BAD_FD for s in bad)
    assert all(s["expect"].get("start_ready") == [3, 7] for s in bad) and not any(s["expect"].get("ret") for s in bad)


def test_a_set_up_that_failed_or_a_start_without_the_flags_fails_the_run():
    pl = plan("unfmt", ["stale_err"])
    text = good_log(pl)
    assert check(pl, text) == []
    k = next(p for p in pl if p["case"] == "stale_err" and p["tag"].startswith("P") and p["fname"] == "open")
    # the set-up open returned -1 (the descriptor argument of the call after it is then -1 too: the log says the same)
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[step_number(pl, k["case"], k["tag"])]
    ret = next(i for i in range(lo, hi) if lines[i].startswith("ret "))
    lines[ret] = re.sub(r"ret 1 [0-9a-f]{8}", "ret 1 ffffffff", lines[ret])
    got = [x for x in check(pl, "\n".join(lines) + "\n") if "invalid descriptor" in x]
    assert got and k["tag"] in got[0]
    # a call that started with a flag not ready
    x = next(p for p in pl if p["case"] == "stale_err" and p["tag"].startswith("X") and p["expect"].get("start_ready"))
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[step_number(pl, x["case"], x["tag"])]
    evs = next(i for i in range(lo, hi) if lines[i].startswith("evs call"))
    cells = lines[evs].split(" ")[2].split(",")
    cells[x["expect"]["start_ready"][0]] = hx(rl.BUSY)
    lines[evs] = "evs call " + ",".join(cells)
    assert any("was not ready at the step's start" in y for y in check(pl, "\n".join(lines) + "\n"))
    # a firstfile set-up that found nothing
    nx = next(p for p in pl if p["case"] == "stale_err" and p["tag"].startswith("P") and p["fname"] == "firstfile")
    lines = text.splitlines()
    lo, hi = step_ranges(lines)[step_number(pl, nx["case"], nx["tag"])]
    ret = next(i for i in range(lo, hi) if lines[i].startswith("ret "))
    lines[ret] = re.sub(r"ret 1 [0-9a-f]{8}", "ret 1 00000000", lines[ret])
    assert any("returned 0" in y for y in check(pl, "\n".join(lines) + "\n"))


def test_an_expectation_the_tool_does_not_know_is_a_problem():
    pl = plan("unfmt", ["stale_err"])
    pl[3] = dict(pl[3], expect={"nonsense": 1})
    assert any("does not know" in x for x in check(pl, good_log(pl)))


def test_stale_iii_prepares_each_target_first_and_starts_it_in_one_of_the_two_combined_states():
    steps = [s for s in rl.make_steps("stale") if s["case"] == "stale_iii"]
    targets = [k for k, s in enumerate(steps) if s["tag"].startswith("X")]
    assert [steps[k]["fn"] for k in targets] == ["close", "nextfile", "firstfile"] * 2
    # no four-flag overlap was observed (an unproven exclusion: two sampled gaps): two states of three
    assert {n: (st["ready"], st["peeks"], st["gap"]) for n, st in rl.STALE_III_STATES.items()} == {
        "A": ((0, 2, 6), (6, 0, 2), 0), "B": ((0, 2, 4), (4, 0, 2), 120000)}
    for n, k in enumerate(targets):
        state = list(rl.STALE_III_STATES.values())[n // 3]
        call = steps[k]
        assert call["expect"]["start_ready"] == list(state["ready"]) and call["tag"].startswith(f"X{state['base'] + n % 3}-")
        # nothing between the last peek and the call; the peeks are the state's events in its order; the producers before them; the prep before
        peeks = steps[k - 3:k]
        assert [s["fn"] for s in peeks] == ["r_peek"] * 3 and [s["args"][1] for s in peeks] == [1 << e for e in state["peeks"]]
        before = steps[:k - 3]
        info = [i for i, s in enumerate(before) if s["fn"] == "_card_info"][-2:]
        assert [before[i]["args"] for i in info] == [[rl.chan(1)], [rl.chan(0)]]
        assert before[info[0]]["delay"] == state["gap"]
        preps = [i for i, s in enumerate(before) if s["tag"].startswith("P")]
        assert all(i < info[0] for i in preps)                        # the set-up (open, firstfile) is done before either producer runs
    assert [s["tag"] for s in steps if s["fn"] == "_card_info"][:2] == ["S30-close-info-2", "S30-close-info-1"]


def test_a_stale_iii_call_that_lost_one_of_its_flags_fails():
    pl = plan("stale", ["stale_iii"])
    text = good_log(pl)
    assert check(pl, text) == []
    for x in (p for p in pl if p["case"] == "stale_iii" and p["tag"].startswith("X")):
        lines = text.splitlines()
        lo, hi = step_ranges(lines)[step_number(pl, x["case"], x["tag"])]
        evs = next(i for i in range(lo, hi) if lines[i].startswith("evs call"))
        for event in x["expect"]["start_ready"]:
            cells = lines[evs].split(" ")[2].split(",")
            cells[event] = hx(rl.BUSY)
            mutated = lines[:evs] + ["evs call " + ",".join(cells)] + lines[evs + 1:]
            assert any(f"event {event} " in y and "not ready at the step's start" in y for y in check(pl, "\n".join(mutated) + "\n")), (x["tag"], event)


def _start_vector_mutations(pl, case, text):
    """Every call of `case` that names a start set, with each one of the eight events turned to the other state in turn, in the log's own
    `evs call` line: (step, event, expected to be ready, the problems the full validation finds)."""
    lines = text.splitlines()
    ranges = step_ranges(lines)
    out = []
    for x in (p for p in pl if p["case"] == case and p["expect"].get("start_ready")):
        lo, hi = ranges[step_number(pl, x["case"], x["tag"])]
        evs = next(i for i in range(lo, hi) if lines[i].startswith("evs call"))
        for event in range(8):
            cells = lines[evs].split(" ")[2].split(",")
            wanted = event in x["expect"]["start_ready"]
            cells[event] = hx(rl.BUSY if wanted else rl.READY)
            mutated = lines[:evs] + ["evs call " + ",".join(cells)] + lines[evs + 1:]
            out.append((x, event, wanted, check(pl, "\n".join(mutated) + "\n")))
    return out


def test_a_call_that_started_with_an_extra_ready_flag_fails_for_every_unexpected_event():
    # the stale_iii states (A: 0, 2, 6; B: 0, 2, 4) and the NEW trials (3, 7), and the plain stale trials: each of the 8 events in turn
    for variant, case in (("stale", "stale_iii"), ("stale", "stale_i"), ("stale", "stale_ii"), ("unfmt", "stale_err")):
        pl = plan(variant, [case])
        text = good_log(pl)
        assert check(pl, text) == []
        seen_extra = seen_missing = 0
        for x, event, wanted, problems in _start_vector_mutations(pl, case, text):
            if wanted:
                seen_missing += 1
                assert any(f"event {event} " in y and "not ready at the step's start" in y for y in problems), (x["tag"], event)
            else:
                seen_extra += 1
                assert any(f"event {event} " in y and "was ready at the step's start" in y for y in problems), (x["tag"], event)
        assert seen_extra and seen_missing, case


def test_the_stale_iii_flag_that_would_make_four_ready_is_refused():
    # the review's case: a hardware IOE delivery during the peeks makes a state-A call start with 0, 2, 4, 6: not the planned 0, 2, 6
    pl = plan("stale", ["stale_iii"])
    text = good_log(pl)
    x = next(p for p in pl if p["case"] == "stale_iii" and p["tag"] == "X30-close")
    assert x["expect"]["start_ready"] == [0, 2, 6]
    got = [y for e, ev, w, probs in _start_vector_mutations(pl, "stale_iii", text) if e is x and ev == 4 for y in probs]
    assert any("event 4 " in y and "was ready" in y for y in got)


# --- T6 r3: the drained trials -------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("variant, stem", [("nfcd", "dfirst"), ("nfed", "dopen")])
def test_a_drained_trial_takes_the_calls_completion_before_the_info_pair(variant, stem):
    steps = plan(variant)
    tags = [p["tag"] for p in steps if p["case"] == variant]
    names = tags[tags.index(f"X3-{stem}"):]
    # the call, (the close of an open), the drain, the rest, the flush that must find nothing, then the pair, each info waited out
    want = [f"Z3-{stem}-drain", f"Z3-{stem}-settle", f"Z3-{stem}-flush", f"I3-{stem}", f"I3-{stem}-wait", f"I3-{stem}-again", f"I3-{stem}-again-wait"]
    assert [n for n in names if n in want] == want
    by = {p["tag"]: p for p in steps if p["case"] == variant}
    for tag in (f"I3-{stem}", f"I3-{stem}-again"):
        # both infos must start with no event ready and be accepted (a nonzero return): the pair is the pending state's, not a stale one
        assert by[tag]["expect"] == {"ret": "nonzero", "start_ready": []}
    # the undrained kinds keep their plan (no expectations on the pair)
    assert "expect" not in by["I1-firstfile"] or by["I1-firstfile"]["expect"] == {}
