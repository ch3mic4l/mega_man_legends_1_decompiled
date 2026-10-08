"""The Jev player's pure-Python parts without Redux and without a network (tools/pc/jev_client.py, jev_agent.py, pressscript.py, the log
parser of jev_run.py, jev_play.py's argument handling): the request body shape, the API key rules and redaction, the budget caps (queries,
seconds, dollars, the estimate when a response has no usage), retries, the press-script round trip, the pad recording to presses, stuck
detection and the agent's fall-backs, and what the agent puts into a request (numbers and our own words only). HTTP is mocked: no key is
ever needed."""
import json
import os
import stat
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import jev_agent as ja  # noqa: E402
import jev_client as jc  # noqa: E402
import jev_play  # noqa: E402
import jev_run  # noqa: E402
import pressscript as ps  # noqa: E402

KEY = "sk-test-0123456789abcdef"


# --- the key --------------------------------------------------------------------------------------------------------------

def test_key_from_environment_wins(tmp_path):
    f = tmp_path / "k"
    f.write_text("filekey\n")
    f.chmod(0o600)
    assert jc.load_key({"TYPESAFE_API_KEY": " envkey "}, f) == "envkey"


def test_key_from_file(tmp_path):
    f = tmp_path / "k"
    f.write_text(KEY + "\n")
    f.chmod(0o600)
    assert jc.load_key({}, f) == KEY


def test_key_missing_says_where_to_put_it(tmp_path):
    with pytest.raises(jc.KeyProblem) as e:
        jc.load_key({}, tmp_path / "nope")
    assert "TYPESAFE_API_KEY" in str(e.value) and ".config/typesafe/api_key" in str(e.value)


@pytest.mark.parametrize("mode", [0o640, 0o604, 0o644, 0o660])
def test_key_file_readable_by_others_is_refused(tmp_path, mode):
    f = tmp_path / "k"
    f.write_text(KEY)
    f.chmod(mode)
    with pytest.raises(jc.KeyProblem, match="readable by group or others"):
        jc.load_key({}, f)


def test_key_file_symlink_is_refused(tmp_path):
    real = tmp_path / "real"
    real.write_text(KEY)
    real.chmod(0o600)
    link = tmp_path / "link"
    link.symlink_to(real)
    with pytest.raises(jc.KeyProblem, match="symbolic link"):
        jc.load_key({}, link)


def test_key_file_not_a_file_and_empty(tmp_path):
    d = tmp_path / "d"
    d.mkdir()
    with pytest.raises(jc.KeyProblem, match="not a plain file"):
        jc.load_key({}, d)
    f = tmp_path / "empty"
    f.write_text("  \n")
    f.chmod(0o600)
    with pytest.raises(jc.KeyProblem):
        jc.load_key({}, f)


def test_key_error_text_never_holds_the_key(tmp_path):
    f = tmp_path / "k"
    f.write_text(KEY + " second\n")
    f.chmod(0o600)
    with pytest.raises(jc.KeyProblem) as e:
        jc.load_key({}, f)
    assert KEY not in str(e.value)


def test_redact():
    assert KEY not in jc.redact(f"failed with {KEY} here", KEY)
    out = jc.redact("Authorization: Bearer abc.def-123, next", None)
    assert "abc.def" not in out and "Bearer [redacted]" in out
    assert repr(jc.JevClient(KEY, jc.Budget())) == "JevClient(key=[redacted])"


# --- the request ----------------------------------------------------------------------------------------------------------

def reply(option, conf=0.9, usage=None, extra=None):
    body = {"answers": {"step": {"type": "choice", "choice": option, "probabilities": {option: conf}, "confidence": conf}}}
    if usage is not False:
        body["usage"] = usage or {"input_tokens": 700, "output_tokens": 5}
    if extra:
        body.update(extra)
    return 200, {}, json.dumps(body).encode()


class Transport:
    def __init__(self, *responses):
        self.responses = list(responses)
        self.calls = []

    def __call__(self, data, headers, timeout):
        self.calls.append((json.loads(data), dict(headers), timeout))
        r = self.responses.pop(0) if len(self.responses) > 1 else self.responses[0]
        if isinstance(r, Exception):
            raise r
        return r


OPTIONS = {"forward": "walk ahead", "wait": "do nothing"}


def test_request_body_shape_follows_the_api_reference():
    t = Transport(reply("forward"))
    c = jc.JevClient(KEY, jc.Budget(), transport=t)
    c.choose({"hp": 80}, "Pick one.", OPTIONS)
    body, headers, _ = t.calls[0]
    assert set(body) == {"state", "model", "questions"}
    assert body["model"] == "jev-latest" and body["state"] == {"hp": 80}
    q = body["questions"]["step"]
    assert q == {"type": "choice", "instructions": "Pick one.", "criteria": OPTIONS}
    assert headers["Authorization"] == f"Bearer {KEY}" and headers["Content-Type"] == "application/json"
    assert jc.API_URL == "https://api.typesafe.ai/v1/systemone"


def test_answer_parsing_and_unknown_option():
    c = jc.JevClient(KEY, jc.Budget(), transport=Transport(reply("forward", 0.6)))
    assert c.choose({}, "i", OPTIONS)[:2] == ("forward", 0.6)
    c = jc.JevClient(KEY, jc.Budget(), transport=Transport(reply("jump")))
    with pytest.raises(jc.ApiFailure, match="not one of the options"):
        c.choose({}, "i", OPTIONS)
    bad = (200, {}, json.dumps({"answers": {}}).encode())
    with pytest.raises(jc.ApiFailure, match="malformed"):
        jc.JevClient(KEY, jc.Budget(), transport=Transport(bad)).choose({}, "i", OPTIONS)
    with pytest.raises(jc.ApiFailure, match="not JSON"):
        jc.JevClient(KEY, jc.Budget(), transport=Transport((200, {}, b"<html>"))).choose({}, "i", OPTIONS)


def test_request_log_receives_the_body_without_the_key():
    logged = []
    c = jc.JevClient(KEY, jc.Budget(), transport=Transport(reply("wait")), log=logged.append)
    c.choose({"hp": 1}, "i", OPTIONS)
    assert logged[0]["request"]["state"] == {"hp": 1} and logged[0]["answer"] == "wait"
    assert KEY not in json.dumps(logged)


# --- errors, retries ------------------------------------------------------------------------------------------------------

def test_rate_limit_is_retried_with_backoff_then_succeeds():
    sleeps = []
    t = Transport((429, {"Retry-After": "3"}, b"slow down"), (529, {}, b""), reply("forward"))
    c = jc.JevClient(KEY, jc.Budget(), transport=t, sleep=sleeps.append)
    assert c.choose({}, "i", OPTIONS)[0] == "forward"
    assert sleeps == [3.0, 2.0] and len(t.calls) == 3


def test_retries_are_bounded_then_a_clean_failure():
    sleeps = []
    t = Transport((429, {}, b""))
    b = jc.Budget()
    c = jc.JevClient(KEY, b, transport=t, sleep=sleeps.append)
    with pytest.raises(jc.ApiFailure, match="HTTP 429 after 5 attempts"):
        c.choose({}, "i", OPTIONS)
    assert len(t.calls) == 5 and sleeps == [1.0, 2.0, 4.0, 8.0] and b.queries == 0


def test_connection_errors_are_retried():
    t = Transport(OSError("reset"), reply("wait"))
    assert jc.JevClient(KEY, jc.Budget(), transport=t, sleep=lambda s: None).choose({}, "i", OPTIONS)[0] == "wait"


@pytest.mark.parametrize("status", [401, 422, 400])
def test_hard_errors_are_not_retried_and_never_echo_the_key(status):
    t = Transport((status, {}, f"bad Bearer {KEY} and {KEY}".encode()))
    c = jc.JevClient(KEY, jc.Budget(), transport=t, sleep=lambda s: None)
    with pytest.raises(jc.ApiFailure) as e:
        c.choose({}, "i", OPTIONS)
    assert len(t.calls) == 1 and e.value.status == status and KEY not in str(e.value)


def test_retry_after_is_capped():
    sleeps = []
    t = Transport((429, {"Retry-After": "9999"}, b""), reply("wait"))
    jc.JevClient(KEY, jc.Budget(), transport=t, sleep=sleeps.append).choose({}, "i", OPTIONS)
    assert sleeps == [jc.MAX_RETRY_AFTER]


# --- the budget -----------------------------------------------------------------------------------------------------------

def test_max_queries_stops_before_the_next_send():
    t = Transport(reply("wait"))
    c = jc.JevClient(KEY, jc.Budget(max_queries=2), transport=t)
    c.choose({}, "i", OPTIONS)
    c.choose({}, "i", OPTIONS)
    with pytest.raises(jc.BudgetStop, match="--max-queries 2"):
        c.choose({}, "i", OPTIONS)
    assert len(t.calls) == 2


def test_max_seconds_uses_the_clock():
    now = [100.0]
    b = jc.Budget(max_seconds=10, clock=lambda: now[0])
    c = jc.JevClient(KEY, b, transport=Transport(reply("wait")))
    c.choose({}, "i", OPTIONS)
    now[0] = 111.0
    with pytest.raises(jc.BudgetStop, match="--max-seconds"):
        c.choose({}, "i", OPTIONS)


def test_dollars_are_input_tokens_at_the_published_rate():
    b = jc.Budget()
    c = jc.JevClient(KEY, b, transport=Transport(reply("wait", usage={"input_tokens": 1_000_000, "output_tokens": 500})))
    c.choose({}, "i", OPTIONS)
    assert b.dollars == pytest.approx(0.042) and b.output_tokens == 500 and b.estimated == 0
    assert "$0.0420" in b.summary()


def test_dollar_cap_stops_cleanly_and_keeps_what_was_spent():
    t = Transport(reply("wait", usage={"input_tokens": 400_000, "output_tokens": 1}))
    b = jc.Budget(max_dollars=0.02)
    c = jc.JevClient(KEY, b, transport=t)
    c.choose({}, "i", OPTIONS)                  # $0.0168 spent
    with pytest.raises(jc.BudgetStop, match="--max-dollars 0.02"):
        c.choose({"big": "x" * 3_000_000}, "i", OPTIONS)   # the estimate alone would cross it: not sent
    assert len(t.calls) == 1 and b.queries == 1 and b.dollars < 0.02


def test_dollar_cap_never_crossed_over_a_long_run():
    b = jc.Budget(max_dollars=0.01, max_queries=10_000)
    c = jc.JevClient(KEY, b, transport=Transport(reply("wait", usage={"input_tokens": 700, "output_tokens": 2})))
    n = 0
    with pytest.raises(jc.BudgetStop):
        while True:
            c.choose({"n": n}, "i", OPTIONS)
            n += 1
    assert 0.0085 < b.dollars <= 0.01 and n == b.queries


def test_missing_usage_is_estimated_from_the_body_size_and_said_so():
    b = jc.Budget()
    c = jc.JevClient(KEY, b, transport=Transport(reply("wait", usage=False)))
    body = jc.build_request({}, "i", OPTIONS)
    c.choose({}, "i", OPTIONS)
    assert b.estimated == 1 and b.input_tokens == jc.estimate_tokens(body) > 0
    assert "estimated from the body size" in b.summary()


def test_estimate_scales_with_what_responses_showed():
    b = jc.Budget()
    est = 1000
    for _ in range(5):
        b.record({"input_tokens": 500, "output_tokens": 1}, est)
    assert b.ratio < 0.8 and b.next_cost(est) < 1000 * 1.1 * jc.DOLLARS_PER_MTOK / 1e6


# --- the press script -----------------------------------------------------------------------------------------------------

SCRIPT = """# header
cd:9+400 START
pass:4600 UP,100   # walk
pass:5980 SQUARE+R2,10

pass:6200 CROSS
"""


def test_script_parse_and_round_trip():
    p = ps.parse_script(SCRIPT)
    assert p[0] == {"spec": "cd:9+400", "button": "START", "hold": 6}
    assert p[2] == {"spec": "pass:5980", "button": "R2+SQUARE", "hold": 10}        # chords come back in the canonical order
    assert ps.parse_script(ps.format_script(p, ["a header", "second"])) == p
    assert ps.format_script(p).splitlines()[0] == "cd:9+400 START,6"


@pytest.mark.parametrize("line", ["pass:0 UP", "pass:5 JUMP", "pass:5 UP,3", "5 UP", "pass:5", "pass:5 up", "cd:0+4 UP", "pass:4294967296 UP"])
def test_script_rejects_bad_lines(line):
    with pytest.raises(ps.ScriptError):
        ps.parse_script(line)


def test_script_to_other_spellings():
    p = ps.parse_script("pass:10 UP+CROSS,7\ncd:9+400 START")
    assert ps.script_to_pc_args(p) == ["--press", "pass:10", "UP+CROSS,7", "--press", "cd:9+400", "START,6"]
    assert ps.press_env(p) == "pass:10|UP+CROSS|7;cd:9+400|START|6"


def mask(*names):
    return sum(1 << ps.BUTTON_BIT[n] for n in names)


def test_recording_to_presses_round_trip():
    changes = [(10, mask("UP")), (15, mask("UP", "CROSS")), (19, mask("UP")), (30, 0), (40, mask("L1", "R1")), (50, 0)]
    presses, notes = ps.samples_to_presses(changes, 100)
    assert presses == [{"spec": "pass:10", "button": "UP", "hold": 20}, {"spec": "pass:15", "button": "CROSS", "hold": 4},
                       {"spec": "pass:40", "button": "L1+R1", "hold": 10}] and notes == []
    down = ps.pass_masks(presses, 100)
    expect = {}
    cur = 0                                   # the recording's own pad state at every pass
    ci = iter(changes + [(10**9, 0)])
    nxt = next(ci)
    for t in range(1, 101):
        while nxt[0] <= t:
            cur = nxt[1]
            nxt = next(ci)
        expect[t] = ps.mask_buttons(cur)
    assert {t: down.get(t, set()) for t in range(1, 101)} == expect


def test_short_taps_are_stretched_and_noted_and_open_ends_stop_at_the_end():
    presses, notes = ps.samples_to_presses([(10, mask("CROSS")), (12, 0), (95, mask("UP"))], 100)
    assert presses[0] == {"spec": "pass:10", "button": "CROSS", "hold": 4} and "stretched to 4" in notes[0]
    assert presses[1] == {"spec": "pass:95", "button": "UP", "hold": 6}
    assert ps.samples_to_presses([], 50) == ([], [])


# --- the probe's log ------------------------------------------------------------------------------------------------------

LOG = """jev mode=live
S pass=4500 cd=19 stage=0 win=19 x=2822 y=-1 z=-5633 yaw=0 hp=80 gmode=3 mode=0 msg=0
act pass=4500 buttons=UP hold=6
pad 4500 0x0010
press 3 cd:9+400 down pass=4400 cd=9 since=400 frame=10
S pass=4506 cd=19 stage=0 win=19 x=2900 y=-1 z=-5633 yaw=0 hp=80 gmode=3 mode=0 msg=0
end pass=4506 errors=0 midpass=0 reason=end_pass stage=0 win=19 x=2900 y=-1 z=-5633 yaw=0 hp=80 gmode=3 mode=0 msg=0 w=320 h=240 bpp=16 bytes=153600
"""


def test_log_parse():
    log = jev_run.parse_probe_log(LOG)
    assert [s["pass"] for s in log["states"]] == [4500, 4506] and log["states"][1]["x"] == 2900
    assert log["acts"] == [(4500, "UP", 6)] and log["pads"] == [(4500, 0x10)]
    assert log["end"]["reason"] == "end_pass" and log["end"]["hp"] == 80 and log["mode"] == "live"
    with pytest.raises(ValueError):
        jev_run.parse_probe_log("what is this\n")
    with pytest.raises(ValueError):
        jev_run.parse_probe_log("pad 12 nothex\n")


def test_trajectory_comparison():
    a = jev_run.parse_probe_log(LOG)
    assert jev_run.compare_trajectories(a, jev_run.parse_probe_log(LOG)) == []
    b = jev_run.parse_probe_log(LOG.replace("x=2900", "x=2901"))
    d = jev_run.compare_trajectories(a, b)
    assert any("pass 4506" in x for x in d) and any("end x" in x for x in d)
    c = jev_run.parse_probe_log("\n".join(l for l in LOG.splitlines() if not l.startswith("end ")))
    assert jev_run.compare_trajectories(a, c) == ["a log has no end line"]


# --- the agent ------------------------------------------------------------------------------------------------------------

def state(p, x=0, z=0, hp=80, msg=0, yaw=0, gmode=3):
    return {"pass": p, "cd": 19, "stage": 0, "win": 19, "x": x, "y": 0, "z": z, "yaw": yaw, "hp": hp, "gmode": gmode, "mode": 0, "msg": msg}


def test_agent_reply_lines_and_hold_rules():
    d = ja.ScriptedDecider([("forward", 0.9), ("confirm", 0.9), ("wait", 0.9), ("lock_on_attack", 0.9)])
    a = ja.Agent(d, step=6)
    assert a.decide(state(4500)) == "A UP 6"                 # movement lasts the step
    assert a.decide(state(4506, x=300)) == "A CROSS 4"       # a tap lasts 4 passes: a release gap before the next step
    assert a.decide(state(4512, x=300)) == "A - 6"
    assert a.decide(state(4518, x=300)) == "A R2+SQUARE 6"
    assert a.asked == 4


def test_agent_stops_cleanly_when_the_decider_ends():
    a = ja.Agent(ja.ScriptedDecider([]))
    r = a.decide(state(4500))
    assert r.startswith("Q the scripted answers ran out") and a.stop_reason


def test_agent_stops_on_death():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)]))
    assert a.decide(state(4500, hp=-3)) == "Q the player died" and a.dead and a.asked == 0
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)]))
    assert a.decide(state(4500, gmode=9)).startswith("Q") and a.dead


def test_visited_cells_and_neighbour_counts():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 5))
    a.decide(state(1, x=0, z=0))
    a.decide(state(7, x=10, z=10))                     # same cell
    a.decide(state(13, x=ja.CELL + 5, z=0))            # next cell in x
    rs = a.request_state(state(19, x=0, z=0))
    assert rs["cells_visited_total"] == 2 and rs["visits_to_current_cell"] == 2
    assert rs["neighbour_cell_visits"] == {"x_plus": 1, "x_minus": 0, "z_plus": 0, "z_minus": 0}


def test_stuck_detection_escape_and_effects():
    d = ja.ScriptedDecider([("forward", 1.0)] * 20)
    a = ja.Agent(d)
    a.decide(state(1))
    seen = []
    for i in range(1, 8):
        seen.append(a.decide(state(1 + 6 * i)))           # never moves
    assert a.effects["forward"] == "no_movement" and a.max_streak >= ja.ESCAPE_AFTER
    assert not a.stuck or a.nomove_streak >= ja.STUCK_AFTER
    assert a.overrides >= 1 and seen[-1] != "A UP 6"       # the code overrode Jev's repeated forward with the escape sequence
    assert a.request_state(state(99))["stuck"] is True


def test_stuck_is_not_counted_in_a_message_window():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 20))
    a.decide(state(1, msg=1))
    for i in range(1, 6):
        a.decide(state(1 + 6 * i, msg=1))
    assert a.nomove_streak == 0 and not a.stuck


def test_effect_of_movement_and_turning_is_recorded():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0), ("left", 1.0), ("forward", 1.0)]))
    a.decide(state(1))
    a.decide(state(7, x=0, z=-300))
    assert a.effects["forward"] == "z_minus"
    a.decide(state(13, x=0, z=-300, yaw=400))
    assert a.effects["left"] == "turned_in_place" and a.nomove_streak == 0


def test_low_confidence_falls_back_to_the_code_rule():
    d = ja.ScriptedDecider([("wait", 0.01), ("wait", 0.01)])
    a = ja.Agent(d)
    assert a.decide(state(1, msg=1)) == "A CROSS 4"        # a message window: confirm
    r = a.decide(state(7))
    assert a.fallbacks == 2 and a.actions["wait"] == 0 and r.startswith("A ")


def test_what_reaches_the_api_is_numbers_booleans_and_our_words():
    d = ja.ScriptedDecider([("forward", 1.0)])
    a = ja.Agent(d)
    a.decide(state(1, x=77, z=-9))
    sent, instructions, criteria = d.seen[0]

    def check(v):
        if isinstance(v, dict):
            for k, x in v.items():
                assert isinstance(k, str) and k.replace("_", "").isalnum()
                check(x)
        elif isinstance(v, list):
            for x in v:
                check(x)
        else:
                assert isinstance(v, (bool, int, float)) or (isinstance(v, str) and v in set(ja.OPTIONS) | {"no_movement", "turned_in_place"}
                                                              | {"x_plus", "x_minus", "z_plus", "z_minus"} or v.startswith(("x_", "z_")))
    check(sent)
    assert "x" not in sent and "z" not in sent and "yaw" not in sent       # no raw coordinates: only cell counts and distances
    assert set(criteria) == set(ja.OPTIONS) and len(criteria) <= 24 and all(isinstance(t, str) for t in criteria.values())
    assert len(json.dumps(jc.build_request(sent, instructions, criteria))) < 6000


def test_random_decider_is_seeded_and_confirms_windows():
    c = {k: "d" for k in ja.OPTIONS}
    r1 = [ja.RandomDecider(7).choose({}, "", c)[0] for _ in range(1)]
    assert r1 == [ja.RandomDecider(7).choose({}, "", c)[0]]
    assert ja.RandomDecider(1).choose({"message_window_open": True}, "", c)[0] == "confirm"


def test_dry_run_decider_honours_the_query_and_second_caps():
    b = jc.Budget(max_queries=3)
    a = ja.Agent(ja.CappedDecider(ja.RandomDecider(1), b))
    replies = [a.decide(state(1 + 6 * i, x=300 * i)) for i in range(5)]
    assert [r[0] for r in replies] == ["A", "A", "A", "Q", "Q"] and b.queries == 3 and "--max-queries 3" in replies[3]
    assert b.dollars == 0


def test_the_jev_options_are_a_few_dozen_at_most_and_buttons_are_real():
    assert 2 <= len(ja.OPTIONS) <= 24
    for name, (buttons, hold, desc) in ja.OPTIONS.items():
        assert buttons == "-" or ps.norm_buttons(buttons.split("+")) == "+".join(sorted(buttons.split("+"), key=ps.BUTTONS.index))
        assert hold is None or hold >= ps.MIN_REDUX_HOLD
        assert "START" not in buttons and "SELECT" not in buttons


# --- the command line -----------------------------------------------------------------------------------------------------

def test_play_without_a_key_exits_2_with_a_message(tmp_path, monkeypatch, capsys):
    monkeypatch.delenv("TYPESAFE_API_KEY", raising=False)
    monkeypatch.setattr(jc, "KEY_FILE", tmp_path / "absent")
    assert jev_play.main(["play", "--out", "build/pc/jev/test-nokey"]) == 2
    out = capsys.readouterr().out
    assert "TYPESAFE_API_KEY" in out and "setup error" in out


def test_outputs_outside_build_are_refused(tmp_path, capsys):
    assert jev_play.main(["play", "--dry-run", "--out", str(tmp_path / "x")]) == 2
    assert "setup error" in capsys.readouterr().out


def test_record_needs_an_end_pass(capsys):
    assert jev_play.main(["record"]) == 2


def test_argument_limits(capsys):
    assert jev_play.main(["play", "--dry-run", "--max-dollars", "0"]) == 2
    assert jev_play.main(["play", "--dry-run", "--step", "2"]) == 2


def test_play_uses_the_agent_and_budget_through_the_client(monkeypatch, tmp_path):
    """jev_play.cmd_play with run_probe mocked: the decider handed to the probe loop is the agent, a budget stop ends the run with a Q reply."""
    seen = {}
    t = Transport(reply("forward", usage={"input_tokens": 600_000, "output_tokens": 3}))
    monkeypatch.setenv("TYPESAFE_API_KEY", KEY)
    monkeypatch.setattr(jc, "JevClient", lambda key, budget, log=None: _client(key, budget, log, t))

    def fake_run(mode, presses, out, **kw):
        seen["mode"] = mode
        replies = [kw["decide"](state(4500 + 6 * i, x=300 * i)) for i in range(5)]
        seen["replies"] = replies
        raise jev_run.RunFailed("stop here", "")

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    rc = jev_play.main(["play", "--max-dollars", "0.05", "--out", "build/pc/jev/test-play-mock"])
    assert rc == 1 and seen["mode"] == "live"
    assert seen["replies"][0] == "A UP 6" and seen["replies"][1].startswith("A UP") and seen["replies"][2].startswith("Q --max-dollars")


_real_client = jc.JevClient


def _client(key, budget, log, transport):
    return _real_client(key, budget, transport=transport, log=log)
