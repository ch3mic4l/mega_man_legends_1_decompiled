"""The Jev player's pure-Python parts without Redux and without a network (tools/pc/jev_client.py, jev_agent.py, pressscript.py, the log
parser of jev_run.py, jev_play.py's argument handling): the request body shape, the API key rules and redaction, the budget caps (queries,
seconds, dollars, the estimate when a response has no usage), retries, the press-script round trip, the pad recording to presses, stuck
detection and the agent's fall-backs, and what the agent puts into a request (numbers and our own words only). HTTP is mocked: no key is
ever needed."""
import collections
import json
import os
import stat
import sys
import types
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
import ready_clock  # noqa: E402

KEY = "sk-test-0123456789abcdef"


def _isolate_key(monkeypatch, tmp_path):
    for name in jc.KEY_ENVS:
        monkeypatch.delenv(name, raising=False)
    monkeypatch.setattr(jc, "KEY_FILE", tmp_path / "no-key-file-here")


@pytest.fixture(autouse=True)
def _no_key_no_emulator_no_network(monkeypatch, tmp_path):
    """Every test runs as if the machine had no key, no emulator and no network, whatever the parent environment holds: every name in
    jc.KEY_ENVS is removed (a real JEV_API_TOKEN of the person running the suite must not turn a test into live play), the key file is
    an absent path, and the ways out of the process (the Redux launcher; an http.client connection to any host but the loopback, which the socket tests'
    own servers use) fail at once and are also recorded, so a caller that swallows the exception still fails the test at teardown. A test that needs one of
    them replaces it with its own mock (a later monkeypatch wins) and is not affected."""
    _isolate_key(monkeypatch, tmp_path)
    reached = []

    def boundary(what):
        def refuse(*a, **k):
            reached.append(what)
            raise AssertionError(f"a test reached {what} without a mock")
        return refuse

    monkeypatch.setattr(jev_run.smoke, "run_group", boundary("the Redux launcher (smoke.run_group)"))

    def connection(real, what):
        def make(host, *a, **k):                                     # the socket tests talk to a server of their own on the loopback
            if host not in ("127.0.0.1", "localhost", "::1"):
                reached.append(what)
                raise AssertionError(f"a test reached {what} to {host!r} without a mock")
            return real(host, *a, **k)
        return make

    # jev_client's own view of http.client is replaced, not the stdlib module: http.client's classes look themselves up by module
    # global (super(HTTPSConnection, self)), so a function put in their place would break them
    real = jc.http.client
    shim = types.SimpleNamespace(**{cls: connection(getattr(real, cls), f"http.client.{cls}") for cls in ("HTTPSConnection", "HTTPConnection")})
    monkeypatch.setattr(jc, "http", types.SimpleNamespace(client=shim))

    # the default transport opens its TCP socket (name lookup, connect) and wraps it in TLS before it constructs any http.client object, so
    # the real way out is jc._open_socket: refuse and record every host but the loopback there, before any DNS/TCP/TLS (the TLS wrap needs
    # a socket, so it is never reached either); the loopback goes to the real opener
    real_open = [jc._open_socket]                                     # a cell, so a test can put a recorder behind the guard

    def open_socket(host, port, timeout):
        if host not in ("127.0.0.1", "localhost", "::1"):
            reached.append("jev_client._open_socket")
            raise AssertionError(f"a test reached jev_client._open_socket to {host!r}:{port} without a mock")
        return real_open[0](host, port, timeout)

    open_socket.real_open = real_open
    monkeypatch.setattr(jc, "_open_socket", open_socket)
    yield reached
    assert not reached, reached


# --- the key --------------------------------------------------------------------------------------------------------------

def test_key_from_environment_wins(tmp_path):
    f = tmp_path / "k"
    f.write_text("filekey\n")
    f.chmod(0o600)
    assert jc.load_key({"TYPESAFE_API_KEY": "envkey\n"}, f) == "envkey"


def test_key_from_file(tmp_path):
    f = tmp_path / "k"
    f.write_text(KEY + "\n")
    f.chmod(0o600)
    assert jc.load_key({}, f) == KEY


def test_key_missing_says_where_to_put_it(tmp_path):
    with pytest.raises(jc.KeyProblem) as e:
        jc.load_key({}, tmp_path / "nope")
    assert all(w in str(e.value) for w in ("JEV_API_TOKEN", "TYPESAFE_API_KEY", ".config/typesafe/api_key"))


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
    with pytest.raises(jc.ApiFailure, match="not a valid choice"):
        jc.JevClient(KEY, jc.Budget(), transport=Transport(bad)).choose({}, "i", OPTIONS)
    with pytest.raises(jc.ApiFailure, match="not JSON"):
        jc.JevClient(KEY, jc.Budget(), transport=Transport((200, {}, b"<html>"))).choose({}, "i", OPTIONS)


def test_request_log_receives_the_body_without_the_key():
    logged = []
    c = jc.JevClient(KEY, jc.Budget(), transport=Transport(reply("wait")), log=logged.append)
    c.choose({"hp": 1}, "i", OPTIONS)
    assert [r["event"] for r in logged] == ["request", "outcome"] and logged[0]["attempt"] == logged[1]["attempt"]
    assert logged[0]["request"]["state"] == {"hp": 1} and logged[1]["answer"] == "wait"
    assert logged[1]["usage"] == {"input_tokens": 700, "output_tokens": 5}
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
    assert len(t.calls) == 5 and sleeps == [1.0, 2.0, 4.0, 8.0] and b.queries == 5 and b.unconfirmed == 5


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


def test_dollars_are_the_reported_input_tokens_at_the_published_rate():
    b = jc.Budget()
    c = jc.JevClient(KEY, b, transport=Transport(reply("wait", usage={"input_tokens": 60_000, "output_tokens": 500})))
    c.choose({}, "i", OPTIONS)
    assert b.dollars == pytest.approx(0.00252) and b.output_tokens == 500 and b.held == 0
    assert "$0.0025" in b.summary()


def test_dollar_cap_stops_cleanly_and_keeps_what_was_spent():
    t = Transport(reply("wait", usage={"input_tokens": 60_000, "output_tokens": 1}))
    b = jc.Budget(max_dollars=0.005)
    c = jc.JevClient(KEY, b, transport=t)
    c.choose({}, "i", OPTIONS)                  # $0.00252 spent
    with pytest.raises(jc.BudgetStop, match="--max-dollars 0.01"):
        c.choose({}, "i", OPTIONS)              # 0.00252 + the reservation of one attempt ($0.00275) would cross: not sent
    assert len(t.calls) == 1 and b.queries == 1 and b.dollars < 0.005


def test_dollar_cap_never_crossed_over_a_long_run():
    b = jc.Budget(max_dollars=0.01, max_queries=10_000)
    seen = []

    def watch(data, headers, timeout):
        seen.append(b.committed)                 # the figure the cap is held against, with this attempt's reservation in flight
        return reply("wait", usage={"input_tokens": 700, "output_tokens": 2})

    c = jc.JevClient(KEY, b, transport=watch)
    n = 0
    with pytest.raises(jc.BudgetStop):
        while True:
            c.choose({"n": n}, "i", OPTIONS)
            n += 1
    assert 0.0072 < b.dollars <= 0.01 and n == b.queries and max(seen) <= 0.01 and b.inflight == 0


def test_actual_usage_above_the_estimate_cannot_overspend():
    """Review r1 #4: two answers of 600,000 input tokens each were accepted under --max-dollars 0.05 (spend $0.0504). The reservation is the API's
    documented per-request limit, not an estimate from the body: the first answer exceeds it, which stops the run before a second attempt."""
    b = jc.Budget(max_dollars=0.05)
    t = Transport(reply("forward", usage={"input_tokens": 600_000, "output_tokens": 3}))
    c = jc.JevClient(KEY, b, transport=t)
    c.choose({}, "i", OPTIONS)
    with pytest.raises(jc.BudgetStop, match="more input tokens than the API's documented limit"):
        c.choose({}, "i", OPTIONS)
    assert len(t.calls) == 1 and b.dollars <= 0.05 and b.committed <= 0.05
    # and a pre-check that does not rely on that: a cap smaller than one reservation sends nothing at all
    t2 = Transport(reply("wait"))
    with pytest.raises(jc.BudgetStop):
        jc.JevClient(KEY, jc.Budget(max_dollars=0.002), transport=t2).choose({}, "i", OPTIONS)
    assert t2.calls == []


@pytest.mark.parametrize("failure", [TimeoutError(), OSError("reset"), (503, {}, b"x"), (200, {}, b"not json"),
                                     (200, {}, json.dumps({"answers": {}}).encode()), reply("wait", usage=False)])
def test_unknown_outcomes_keep_their_reservation_and_stay_under_the_cap(failure):
    """Retries whose billing is unknown each hold a reservation as spent; the cap holds with them."""
    cap = 0.01                                         # three reservations of $0.00275 fit, a fourth would not
    b = jc.Budget(max_dollars=cap)
    seen = []

    def watch(data, headers, timeout):
        seen.append(b.committed)
        if isinstance(failure, Exception):
            raise failure
        return failure

    c = jc.JevClient(KEY, b, transport=watch, sleep=lambda s: None)
    n = 0
    with pytest.raises((jc.BudgetStop, jc.ApiFailure)):
        while True:
            c.choose({}, "i", OPTIONS)
            n += 1
            assert n < 10
    assert max(seen) <= cap and b.dollars <= cap and b.inflight == 0
    assert b.held == b.unconfirmed * jc.MAX_INPUT_TOKENS and b.unconfirmed >= 1
    assert "reserved for" in b.summary()


def test_failed_attempts_with_a_reported_usage_are_reconciled():
    """A malformed choice that still reports usage settles at the reported count, not at the reservation."""
    b = jc.Budget()
    c = jc.JevClient(KEY, b, transport=Transport(reply("jump", usage={"input_tokens": 700, "output_tokens": 1})))
    with pytest.raises(jc.ApiFailure):
        c.choose({}, "i", OPTIONS)
    assert b.confirmed == 700 and b.held == 0


# --- per-attempt query and time limits (review r1 #3) ----------------------------------------------------------------------

def test_every_http_attempt_counts_against_max_queries():
    t = Transport((429, {}, b""))
    b = jc.Budget(max_queries=1)
    c = jc.JevClient(KEY, b, transport=t, sleep=lambda s: None)
    with pytest.raises(jc.BudgetStop, match="--max-queries 1"):
        c.choose({}, "i", OPTIONS)
    assert len(t.calls) == 1 and b.queries == 1
    t = Transport((429, {}, b""))
    c = jc.JevClient(KEY, jc.Budget(max_queries=3), transport=t, sleep=lambda s: None)
    with pytest.raises(jc.BudgetStop):
        c.choose({}, "i", OPTIONS)
    assert len(t.calls) == 3


def test_retries_stop_at_the_time_cap_and_the_transport_gets_the_time_left():
    now = [0.0]
    timeouts = []

    def sleep(w):
        now[0] += w

    def transport(data, headers, timeout):
        timeouts.append(timeout)
        now[0] += 0.5
        return 429, {}, b""

    b = jc.Budget(max_queries=100, max_seconds=1, clock=lambda: now[0])
    c = jc.JevClient(KEY, b, transport=transport, sleep=sleep)
    with pytest.raises(jc.BudgetStop, match="--max-seconds"):
        c.choose({}, "i", OPTIONS)
    assert len(timeouts) <= 2 and timeouts[0] == pytest.approx(1.0) and all(t <= 1.0 for t in timeouts) and now[0] <= 1.5


def test_one_slow_request_is_bounded_by_the_remaining_time():
    seen = []
    now = [0.0]
    b = jc.Budget(max_seconds=7, clock=lambda: now[0])
    c = jc.JevClient(KEY, b, transport=lambda d, h, timeout: (seen.append(timeout), reply("wait"))[1])
    c.choose({}, "i", OPTIONS)
    assert seen == [7.0]                              # the transport's deadline is the time left, not a fixed 30 s
    now[0] = 6.9999
    c.choose({}, "i", OPTIONS)
    assert seen[1] == pytest.approx(0.0001, abs=1e-6) or seen[1] <= 0.001


def test_the_escape_override_is_under_the_time_cap_too():
    now = [0.0]
    b = jc.Budget(max_seconds=10, clock=lambda: now[0])
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 30), budget=b)
    a.decide(state(1))
    replies = []
    for i in range(1, 9):
        replies.append(a.decide(state(1 + 6 * i)))                  # never moves: from the 5th step on the code's escape answers
    assert a.overrides >= 1 and all(r.startswith("A") for r in replies)
    now[0] = 11.0
    r = a.decide(state(99))                                         # still stuck, would be an escape override; the clock says stop
    assert r.startswith("Q --max-seconds") and a.stop_reason.startswith("--max-seconds")


def test_dry_run_decider_counts_attempts_and_spends_nothing():
    b = jc.Budget(max_queries=2)
    d = ja.CappedDecider(ja.RandomDecider(1), b)
    d.choose({}, "", {k: "d" for k in ja.OPTIONS})
    d.choose({}, "", {k: "d" for k in ja.OPTIONS})
    with pytest.raises(jc.BudgetStop):
        d.choose({}, "", {k: "d" for k in ja.OPTIONS})
    assert b.queries == 2 and b.dollars == 0 and b.inflight == 0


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


def test_script_min_hold_for_pc_only_scripts(tmp_path):
    # m7-pcplay8: a pc_game-only script (a hand-placed 3-pass hold) loads with min_hold 1; the Redux default still refuses it
    assert ps.parse_script("pass:5 UP,3", min_hold=1) == [{"spec": "pass:5", "button": "UP", "hold": 3}]
    assert ps.format_script(ps.parse_script("pass:5 UP,3", min_hold=1), min_hold=1) == "pass:5 UP,3\n"
    with pytest.raises(ps.ScriptError, match="out of range"):
        ps.format_script([{"spec": "pass:5", "button": "UP", "hold": 3}])
    with pytest.raises(ps.ScriptError, match="1..1000000"):
        ps.parse_script("pass:5 UP,0", min_hold=1)
    f = tmp_path / "pre.press"
    f.write_text("pass:5 UP,3\n")
    assert jev_play.load_script_file(f, min_hold=1)[0]["hold"] == 3
    with pytest.raises(jev_play.SetupError, match="four frames"):
        jev_play.load_script_file(f)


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

def state(p, x=0, z=0, hp=80, msg=0, yaw=0, gmode=3, ask=0, sel=0, txt=0, stun=0, lock=0, fire=0):
    return {"pass": p, "cd": 19, "stage": 0, "win": 19, "x": x, "y": 0, "z": z, "yaw": yaw, "hp": hp, "gmode": gmode, "mode": 0, "msg": msg,
            "ask": ask, "sel": sel, "txt": txt, "stun": stun, "lock": lock, "fire": fire}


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
    assert a.stop_reason == "the player died" and a.summary()["stop_reason"] == "the player died"
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)]))
    assert a.decide(state(4500, gmode=9)).startswith("Q") and a.dead


def test_visited_cells_and_neighbour_counts():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 5))
    a.decide(state(1, x=0, z=0))
    a.decide(state(7, x=10, z=10))                     # same cell
    a.decide(state(13, x=ja.CELL + 5, z=0))            # next cell in x
    rs = a.request_state(state(19, x=0, z=0))
    assert rs["cells_visited_total"] == 2 and rs["visits_to_current_cell"] == 2
    # yaw 0: ahead is -z, the left is +x (measured); the cell at +x was visited once, the three others never
    assert rs["what_each_move_leads_to"] == {"forward": "unvisited", "back": "unvisited", "sidestep_left": "visited_1_times",
                                             "sidestep_right": "unvisited"}
    assert "neighbour_cell_visits" not in rs


def test_stuck_detection_escape_and_effects():
    d = ja.ScriptedDecider([("forward", 1.0)] * 20)
    a = ja.Agent(d)
    a.decide(state(1))
    seen = []
    for i in range(1, 8):
        seen.append(a.decide(state(1 + 6 * i)))           # never moves
    assert a.effects["forward"] == "blocked" and a.max_streak >= ja.ESCAPE_AFTER
    assert not a.stuck or a.nomove_streak >= ja.STUCK_AFTER
    assert a.overrides >= 1 and seen[-1] != "A UP 6"       # the code overrode Jev's repeated forward with the escape sequence
    assert a.request_state(state(99))["stuck"] is True


def test_stuck_is_not_counted_in_a_message_window():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 20))
    a.decide(state(1, msg=1))
    for i in range(1, 6):
        a.decide(state(1 + 6 * i, msg=1))
    assert a.nomove_streak == 0 and not a.stuck


def test_a_question_is_answered_by_the_code_not_by_jev():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 10))
    assert a.decide(state(1, msg=1, ask=1, sel=0, txt=100)) == "A RIGHT 6"     # the first answer is selected: move to the second
    assert a.decide(state(7, msg=1, ask=1, sel=1, txt=100)) == "A CROSS 4"     # the second is selected: take it
    assert a.asked == 0 and a.window_rule_steps == 2
    assert a.request_state(state(13, msg=1, ask=1, sel=1, txt=100))["question_open"] is True


def test_a_text_that_starts_again_after_a_confirmed_question_flips_the_answer():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 10))
    a.decide(state(1, msg=1, txt=500))                                           # text: Jev (confirm)
    assert a.decide(state(7, msg=1, ask=1, sel=1, txt=900)) == "A CROSS 4"       # the question, second answer taken
    a.decide(state(13, msg=1, txt=300))                                          # the text began again (the parse position jumped back)
    assert a.want_sel == 0 and a.answer_flips == 1 and a.win_restarts == 1
    assert a.decide(state(19, msg=1, ask=1, sel=1, txt=900)) == "A LEFT 6"       # now the first answer is wanted
    assert a.decide(state(25, msg=1, ask=1, sel=0, txt=900)) == "A CROSS 4"


def test_a_restart_without_a_confirmed_question_does_not_flip():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 10))
    a.decide(state(1, msg=1, txt=900))
    a.decide(state(7, msg=1, txt=300))
    assert a.want_sel == 1 and a.win_restarts == 1


def test_a_window_with_nothing_changing_gets_the_escape_buttons_one_per_step():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 200))
    replies = [a.decide(state(1 + 6 * i, msg=1, txt=700)) for i in range(ja.WINDOW_IDLE_AFTER + 10)]
    assert set(replies[:ja.WINDOW_IDLE_AFTER]) == {"A CROSS 4"}                  # until then Jev's confirm
    tail = replies[ja.WINDOW_IDLE_AFTER:]
    want = [ja.OPTIONS[n] for n in ja.WINDOW_ESCAPE]
    assert tail[:3] == [f"A {b} {4 if h else 6}" for b, h, _ in want[:3]] and a.window_escapes == 10
    assert tail[0] == "A CIRCLE 4"                                              # cancel first
    assert len(set(tail[:len(ja.WINDOW_ESCAPE)])) >= 6                           # then other buttons, not the same one again


def test_a_window_open_for_ever_is_tried_even_while_its_text_moves():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 400))
    last = None
    for i in range(ja.WINDOW_MAX_STEPS + 3):
        last = a.decide(state(1 + 6 * i, msg=1, txt=1000 + i * 3))               # always moving forward: never idle, never restarting
    assert a.window_escapes == 4 and a.max_win_steps == ja.WINDOW_MAX_STEPS + 3 and last == "A LEFT 6"


def test_a_window_that_keeps_restarting_gets_the_escape_buttons():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 400))
    t = 2000
    for i in range(12):
        a.decide(state(1 + 6 * i, msg=1, txt=t))
        t = 2000 if i % 2 else 2400 - 4 * i                                      # the parse position goes back again and again
        t += i % 3 * 2
    assert a.win_restarts >= ja.WINDOW_RESTARTS and a.window_escapes >= 1


def test_a_constant_open_window_ends_the_run_after_the_recovery_allowance():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 3000))
    replies = [a.decide(state(1 + 6 * i, msg=1, txt=1389009)) for i in range(1500)]
    q = [i for i, r in enumerate(replies) if r.startswith("Q ")]
    assert q and q[0] == ja.WINDOW_IDLE_AFTER + ja.WINDOW_RECOVERY_STEPS            # idle threshold, then the allowance, then the quit
    assert replies[q[0]].startswith("Q stuck in a message window") and a.stop_reason.startswith("stuck in a message window")
    assert a.window_escapes == ja.WINDOW_RECOVERY_STEPS and len(set(replies[ja.WINDOW_IDLE_AFTER:q[0]])) >= 6


def test_progress_resets_the_recovery_allowance():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 3000))
    n = ja.WINDOW_IDLE_AFTER + ja.WINDOW_RECOVERY_STEPS - 5
    for i in range(n):
        assert not a.decide(state(1 + 6 * i, msg=1, txt=700)).startswith("Q")
    assert a.win_recovery == ja.WINDOW_RECOVERY_STEPS - 5
    a.decide(state(1000, msg=1, txt=701))                                           # the text got further than ever: progress
    assert a.win_recovery == 0 and a.stop_reason is None
    for i in range(ja.WINDOW_IDLE_AFTER + 3):
        a.decide(state(1006 + 6 * i, msg=1, txt=701))
    assert a.win_recovery == 4                                                      # (the 30th idle step is the first escape)
    a.decide(state(2000, x=900, msg=1, txt=701))                                    # the player moved: the count restarts (this step escapes)
    assert a.win_recovery == 1


def test_a_looping_text_is_not_progress():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 3000))
    out = []
    for i in range(1500):
        out.append(a.decide(state(1 + 6 * i, msg=1, txt=1000 + (i % 40) * 8)))      # forward, then back to the start, again and again
        if out[-1].startswith("Q"):
            break
    assert out[-1].startswith("Q stuck in a message window") and len(out) < 400


def test_a_question_after_an_escape_threshold_is_answered_before_any_escape():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 400))
    for i in range(ja.WINDOW_MAX_STEPS - 1):
        a.decide(state(1 + 6 * i, msg=1, txt=1000 + i * 3))                          # 299 open pages, the text advancing
    assert a.win_steps == ja.WINDOW_MAX_STEPS - 1 and a.window_escapes == 0
    t = 1000 + 299 * 3
    r1 = a.decide(state(2000, msg=1, ask=1, sel=0, txt=t))                           # past the threshold now, and a question appears
    assert r1 == "A RIGHT 6" and a.window_escapes == 0                               # select the wanted (second) answer, no escape
    assert a.decide(state(2006, msg=1, ask=1, sel=1, txt=t)) == "A CROSS 4"          # confirm it
    assert a.window_escapes == 0 and a.confirmed_question and a.confirmed_sel == 1
    a.decide(state(2012, msg=1, txt=t - 400))                                        # the text began again: the answer flips
    assert a.want_sel == 0 and a.answer_flips == 1
    assert a.decide(state(2018, msg=1, ask=1, sel=1, txt=t)) == "A LEFT 6"           # the other answer now, still before any escape
    assert a.decide(state(2024, msg=1, ask=1, sel=0, txt=t)) == "A CROSS 4"


def test_a_question_after_restarts_is_answered_before_any_escape():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 400))
    t = 3000
    for i in range(10):
        a.decide(state(1 + 6 * i, msg=1, txt=t - (i % 2) * 300))
    assert a.win_restarts >= ja.WINDOW_RESTARTS
    esc = a.window_escapes
    assert a.decide(state(500, msg=1, ask=1, sel=1, txt=t)) == "A CROSS 4" and a.window_escapes == esc


def test_an_escape_mode_confirm_of_a_question_counts_for_the_flip():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 400))
    r = [a.decide(state(1 + 6 * i, msg=1, ask=1, sel=1, txt=900)) for i in range(ja.WINDOW_IDLE_AFTER + 2)]  # a question that never changes
    assert r[:ja.WINDOW_IDLE_AFTER - 1] == ["A CROSS 4"] * (ja.WINDOW_IDLE_AFTER - 1)       # the code's own confirms, until the idle rule
    assert r[-2:] == ["A CIRCLE 4", "A CROSS 4"] and a.confirmed_question and a.confirmed_sel == 1  # then the escape sequence: its confirm answers
    a.decide(state(1100, msg=1, txt=300))
    assert a.want_sel == 0 and a.answer_flips == 1


def test_a_question_loop_with_a_flipping_selection_ends_the_run():
    a = ja.Agent(ja.TutorialDecider())
    replies = [a.decide(state(1 + 6 * i, msg=1, ask=1, sel=i % 2, txt=900)) for i in range(1500)]
    q = [i for i, r in enumerate(replies) if r.startswith("Q ")]
    assert q and q[0] == ja.WINDOW_RECOVERY_STEPS                                    # 80 question actions, then the quit: 81 steps, ~486 passes
    assert a.stop_reason.startswith("stuck in a message window") and a.window_escapes == 0


def test_a_question_loop_with_a_looping_text_ends_the_run():
    a = ja.Agent(ja.TutorialDecider())
    replies = []
    for i in range(1500):
        replies.append(a.decide(state(1 + 6 * i, msg=1, ask=1, sel=a.want_sel, txt=900 if i % 2 == 0 else 300)))
        if replies[-1].startswith("Q"):
            break
    assert replies[-1].startswith("Q stuck in a message window") and len(replies) <= ja.WINDOW_RECOVERY_STEPS + 1
    assert a.window_escapes == 0


def test_a_new_question_counts_against_the_budget_but_text_progress_restores_it():
    a = ja.Agent(ja.TutorialDecider())
    a.decide(state(1, msg=1, txt=500))
    for i in range(10):                                                              # ten questions, each its select/confirm, the text moving on
        a.decide(state(7 + 24 * i, msg=1, ask=1, sel=0, txt=600 + 50 * i))
        a.decide(state(13 + 24 * i, msg=1, ask=1, sel=1, txt=600 + 50 * i))
        a.decide(state(19 + 24 * i, msg=1, ask=0, txt=620 + 50 * i))
    assert a.stop_reason is None and a.win_recovery <= 2


def test_a_confirmed_answer_stays_pending_across_a_non_question_state():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 20))
    a.decide(state(1, msg=1, txt=500))
    assert a.decide(state(7, msg=1, ask=1, sel=1, txt=900)) == "A CROSS 4"
    a.decide(state(13, msg=1, ask=0, txt=900))                                       # the question is gone, the text has not moved
    assert a.confirmed_question and a.want_sel == 1
    a.decide(state(19, msg=1, ask=0, txt=900))
    a.decide(state(25, msg=1, ask=0, txt=300))                                       # now the text began again: that answer flips
    assert a.want_sel == 0 and a.answer_flips == 1 and not a.confirmed_question
    assert a.decide(state(31, msg=1, ask=1, sel=1, txt=900)) == "A LEFT 6"


def test_an_escape_confirm_stays_pending_across_a_non_question_state():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 400))
    r = [a.decide(state(1 + 6 * i, msg=1, ask=1, sel=1, txt=900)) for i in range(ja.WINDOW_IDLE_AFTER + 2)]
    assert r[-1] == "A CROSS 4" and a.confirmed_question
    a.decide(state(1100, msg=1, ask=0, txt=900))
    a.decide(state(1106, msg=1, ask=0, txt=900))
    a.decide(state(1112, msg=1, ask=0, txt=300))
    assert a.want_sel == 0 and a.answer_flips == 1


def test_the_pending_answer_is_consumed_by_its_outcome():
    def pending():
        a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 20))
        a.decide(state(1, msg=1, txt=500))
        a.decide(state(7, msg=1, ask=1, sel=1, txt=900))
        assert a.confirmed_question
        return a
    a = pending()
    a.decide(state(13, msg=1, ask=0, txt=950))                                       # the text went past its high-water mark: it worked
    assert not a.confirmed_question
    a.decide(state(19, msg=1, ask=0, txt=300))
    assert a.want_sel == 1 and a.answer_flips == 0
    a = pending()
    a.decide(state(13, msg=1, ask=0, txt=900))
    a.decide(state(19, msg=1, ask=1, sel=0, txt=900))                                # a different question appears
    assert not a.confirmed_question
    a.decide(state(25, msg=1, ask=0, txt=300))
    assert a.answer_flips == 0
    a = pending()
    a.decide(state(13, x=300))                                                       # the window closed
    assert not a.confirmed_question


def test_the_window_memory_resets_when_the_window_closes():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 100))
    for i in range(ja.WINDOW_IDLE_AFTER + 2):
        a.decide(state(1 + 6 * i, msg=1, txt=5))
    assert a.window_escapes >= 1
    a.decide(state(500, x=300))
    assert (a.win_steps, a.win_idle, a.win_restarts, a.win_escape) == (0, 0, 0, 0)
    assert a.decide(state(506, x=300, msg=1, txt=5)) == "A CROSS 4"             # a new window starts clean


def test_a_health_loss_gets_lock_on_fire_from_the_code_for_a_few_steps():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 40))
    assert a.decide(state(1, hp=80)) == "A UP 6"                                    # Jev's choice while nothing hurts
    fire = ja.OPTIONS["lock_on_attack"]
    want = f"A {fire[0]} 6"
    assert [a.decide(state(7 + 6 * i, hp=72)) for i in range(ja.HURT_FIRE_STEPS)] == [want] * ja.HURT_FIRE_STEPS
    assert a.asked == 1 and a.hurt_steps == ja.HURT_FIRE_STEPS
    assert a.decide(state(40, hp=72)) == "A UP 6" and a.asked == 2                  # then Jev again
    a.decide(state(46, hp=64))                                                      # a second hit starts the fire again
    assert a.hurt_left == ja.HURT_FIRE_STEPS - 1 and a.summary()["hurt_fire_steps"] == ja.HURT_FIRE_STEPS + 1


def _ticking_budget(**kw):
    now = [0.0]
    return jc.Budget(clock=lambda: now[0], **kw)


def test_r7_review_escape_override_ends_in_a_stop_not_an_endless_loop():
    # r7 review P1, first reproduction: 1,500 never-moving states, five queries allowed, the rest escape overrides
    budget = _ticking_budget(max_queries=5)
    a = ja.Agent(jc_capped(budget), budget=budget)
    replies = [a.decide(state(1 + 6 * i)) for i in range(1500) if not a.stop_reason]
    assert replies[-1].startswith("Q") and a.stop_reason.startswith("--max-queries 5") and len(replies) < 20
    assert budget.queries == 5                                                    # the cap is judged on the code-owned step too
    # the same stream with plenty of queries: the escape override quits by its own allowance, naming the rule
    budget = _ticking_budget(max_queries=1)
    a = ja.Agent(jc_capped(budget, ja.TutorialDecider()), budget=budget, min_confidence=0.0)
    a.decide(state(1))
    for i in range(1, 3000):
        r = a.decide(state(1 + 6 * i))
        if r.startswith("Q"):
            break
    assert a.stop_reason.startswith("--max-queries 1")
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)]))                          # no budget at all: the escape's own allowance ends it
    out = [a.decide(state(1 + 6 * i)) for i in range(1500)]
    q = [i for i, r in enumerate(out) if r.startswith("Q")]
    assert q and q[0] <= 1 + ja.ESCAPE_AFTER + ja.CODE_IDLE_MAX + 3
    assert a.stop_reason.startswith("escape override:") and "no progress" in a.stop_reason


def jc_capped(budget, inner=None):
    return ja.CappedDecider(inner or ja.TutorialDecider(), budget)


def test_r7_review_repeated_hits_cannot_renew_the_fire_for_ever():
    # r7 review P1, second reproduction: health alternating 80, 79 with the constant position and one query allowed
    budget = _ticking_budget(max_queries=1)
    a = ja.Agent(jc_capped(budget), budget=budget)
    replies = []
    for i in range(1500):
        replies.append(a.decide(state(1 + 6 * i, hp=80 - i % 2)))
        if replies[-1].startswith("Q"):
            break
    assert replies[-1].startswith("Q") and a.stop_reason.startswith("--max-queries 1") and len(replies) <= 3
    # with queries allowed, the fire is bounded between two queries and a query is made
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 400))
    gap, worst = 0, 0
    for i in range(1500):
        before = a.asked
        r = a.decide(state(1 + 6 * i, x=100 * i, hp=80 - i % 2))      # the player keeps moving: the fire cap is what is tested here
        if r.startswith("Q"):
            break
        gap = 0 if a.asked > before else gap + 1
        worst = max(worst, gap)
    assert 0 < worst <= ja.HURT_FIRE_MAX and a.asked >= 1400 // (ja.HURT_FIRE_MAX + 1) - 1
    assert a.hurt_steps <= a.asked * ja.HURT_FIRE_MAX


def test_a_single_hit_keeps_its_short_fire_and_a_query_gives_the_allowance_back():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 40))
    a.decide(state(1, hp=80))
    assert [a.decide(state(7 + 6 * i, hp=70)) for i in range(ja.HURT_FIRE_STEPS)] == ["A R2+SQUARE 6"] * ja.HURT_FIRE_STEPS
    assert a.hurt_steps == ja.HURT_FIRE_STEPS and a.hurt_since_query == ja.HURT_FIRE_STEPS and a.asked == 1
    assert a.decide(state(40, hp=70)) == "A UP 6" and a.asked == 2 and a.hurt_since_query == 0     # asked again: the count is back to zero


def test_the_code_run_bound_ends_even_a_run_that_makes_progress():
    # a window rule with a player that moves every step (never a real one: the progress definition alone would never end it)
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 5))
    a.decide(state(1, msg=1, ask=1, sel=0, txt=0))
    replies = []
    for i in range(1, 400):
        replies.append(a.decide(state(1 + 6 * i, x=500 * i, msg=1, ask=1, sel=i % 2, txt=0)))
        if replies[-1].startswith("Q"):
            break
    assert replies[-1].startswith("Q") and len(replies) < 400
    assert a.stop_reason.startswith("stuck in a message window") or "in a row decided by the code" in a.stop_reason


def test_progress_restarts_the_no_progress_count_and_a_query_the_run_count():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 400))
    a.decide(state(1))
    for i in range(1, 60):
        a.decide(state(1 + 6 * i))                                                   # stuck: escapes from the 5th step
    idle = a.code_idle
    assert idle > 20 and a.code_run == idle and a.code_rule == "escape override"
    a.decide(state(500, x=900))                                                      # the player moved: nothing is stuck, Jev is asked
    assert a.code_run == 0 and a.code_idle == 0


def test_every_code_owned_step_checks_the_dollar_cap_too():
    budget = _ticking_budget(max_dollars=0.01)
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 5), budget=budget)
    assert a.decide(state(1, hp=80)) == "A UP 6"
    budget.held = 10**7                                                              # the spend (kept reservations) crossed the cap
    r = a.decide(state(7, hp=60))                                                    # the hit: this step would be code-owned fire
    assert r.startswith("Q --max-dollars") and a.stop_reason.startswith("--max-dollars") and a.asked == 1


def _flag(rng, mode, i, phase, period):
    """One step of a 0/1 diagnostic flag: stuck low/high, flickering every step (`flicker`) or in runs of `period` steps, or random."""
    if mode == "high":
        return 1
    if mode == "flicker":
        return (i + phase) % 2
    if mode == "slow-flicker":
        return ((i + phase) // period) % 2
    if mode == "mixed":
        return rng.randrange(2)
    return 0


def _random_stream(seed, n):
    import random
    rng = random.Random(seed)
    still = rng.random() < 0.5
    pmsg = rng.choice([0.0, 0.3, 1.0])
    pask = rng.choice([0.0, 0.5, 1.0])
    pdmg = rng.choice([0.0, 0.2, 1.0])
    x0, z0 = rng.randrange(-5000, 5000), rng.randrange(-5000, 5000)
    hp = 100
    p = 1
    # the knock-down flag the probe reads: absent, stuck low, stuck high, flickering every step or every few, or random per step; and the
    # diagnostic lock / fire words, constant or random (the agent reads them for evidence only, but they ride on every state)
    stun_mode = rng.choice(["none", "low", "high", "flicker", "slow-flicker", "mixed"])
    stun_phase = rng.randrange(2)
    stun_period = rng.randrange(2, 9)
    lock_mode = rng.choice(["low", "high", "mixed"])
    fire_mode = rng.choice(["low", "high", "mixed"])
    for i in range(n):
        p += rng.choice([6, 6, 6, 7])
        if rng.random() < pdmg:
            hp = max(1, rng.choice([hp - rng.randrange(1, 20), hp + rng.randrange(0, 5), 100]))
        msg = rng.randrange(1, 4) if rng.random() < pmsg else 0
        yield state(p, x=x0 if still else rng.randrange(-5000, 5000), z=z0 if still else rng.randrange(-5000, 5000),
                    hp=hp, msg=msg, yaw=rng.randrange(4096), gmode=rng.choice([1, 3, 3, 3, 5]),
                    ask=rng.randrange(2) if rng.random() < pask else 0, sel=rng.randrange(2), txt=rng.randrange(0, 2000),
                    stun=_flag(rng, stun_mode, i, stun_phase, stun_period), lock=_flag(rng, lock_mode, i, 0, 2),
                    fire=_flag(rng, fire_mode, i, 0, 2))


FIRE_REPLY = "A R2+SQUARE 6"                       # what a code-owned lock-on fire step sends (the TutorialDecider never chooses it)


def test_the_random_streams_cover_every_stun_pattern():
    modes = set()
    for seed in range(60):
        v = [s["stun"] for s in _random_stream(seed, 40)]
        modes.add("high" if set(v) == {1} else "low" if set(v) == {0} else "flicker" if v[:8] in ([0, 1] * 4, [1, 0] * 4) else "other")
        assert set(v) <= {0, 1}
    assert modes == {"high", "low", "flicker", "other"}
    assert {s["lock"] for seed in range(60) for s in _random_stream(seed, 10)} == {0, 1}
    assert {s["fire"] for seed in range(60) for s in _random_stream(seed, 10)} == {0, 1}


def test_property_every_state_stream_queries_often_or_quits():
    bound = ja.CODE_RUN_MAX + 1                                  # the most steps between two queries
    ended = 0
    for seed in range(60):
        dec = ja.TutorialDecider()
        a = ja.Agent(dec)
        gap = worst = fires = worst_fires = 0
        quit_at = None
        for i, s in enumerate(_random_stream(seed, 3000)):
            before = dec.queries
            r = a.decide(s)
            if r.startswith("Q"):
                quit_at = i
                assert a.stop_reason, (seed, i)
                break
            gap = 0 if dec.queries > before else gap + 1
            worst = max(worst, gap)
            assert gap <= bound, (seed, i, gap, a.code_rule)
            fires = 0 if dec.queries > before else fires + (a.code_rule == "hurt fire" and r == FIRE_REPLY and dec.queries == before)
            worst_fires = max(worst_fires, fires)
            assert fires <= ja.HURT_FIRE_MAX and a.hurt_since_query <= ja.HURT_FIRE_MAX, (seed, i, fires, s["stun"])
        ended += quit_at is not None
        assert worst <= bound and worst_fires <= ja.HURT_FIRE_MAX
    assert ended > 0                                                # some of the streams do quit (windows that never go away)


def test_property_the_same_with_a_budget_and_a_still_player():
    for seed in range(100, 130):
        budget = _ticking_budget(max_queries=40)
        dec = ja.CappedDecider(ja.TutorialDecider(), budget)
        a = ja.Agent(dec, budget=budget)
        n = 0
        for s in _random_stream(seed, 3000):
            n += 1
            spent = budget.queries >= 40
            r = a.decide(s)
            assert r.startswith("Q") or not spent, (seed, n, r, a.code_rule, s["stun"])   # a spent cap ends the run on the very next step, code-owned or not
            if r.startswith("Q"):
                break
        assert a.stop_reason and budget.queries <= 40
        assert n < 3000 or a.stop_reason                              # a stream of 3,000 steps ends in a stop, never exhausts silently


@pytest.mark.parametrize("stun", ["high", "low", "flicker-from-high", "flicker-from-low", "mixed"])
def test_an_exhausted_query_cap_ends_a_stunned_hurt_fire_too(stun):
    # review r1 P2: skipping code_owned_step while the player is knocked down emitted R2+SQUARE after the budget was spent. The cap is judged
    # on the knocked-down step, on every step of a flickering flag and when the flag is stuck either way.
    import random
    rng = random.Random(7)
    flags = {"high": lambda i: 1, "low": lambda i: 0, "flicker-from-high": lambda i: 1 - i % 2, "flicker-from-low": lambda i: i % 2,
             "mixed": lambda i: rng.randrange(2)}[stun]
    budget = _ticking_budget(max_queries=1)
    a = ja.Agent(jc_capped(budget, ja.ScriptedDecider([("forward", 1.0)] * 5)), budget=budget)
    assert a.decide(state(1, hp=80)) == "A UP 6" and budget.queries == 1                         # the one query is spent
    replies = [a.decide(state(7 + 6 * i, hp=60 - i, stun=flags(i))) for i in range(40) if not a.stop_reason]
    assert replies[0].startswith("Q --max-queries") and len(replies) == 1                        # the hit's own step already ends the run
    assert a.stop_reason.startswith("--max-queries 1")
    # a cap that falls later, in the middle of a fire run, ends it on the next step whatever the flag says
    budget = _ticking_budget(max_queries=2)
    a = ja.Agent(jc_capped(budget, ja.ScriptedDecider([("forward", 1.0)] * 5)), budget=budget)
    assert a.decide(state(1, hp=80)) == "A UP 6"
    assert a.decide(state(7, hp=60, stun=flags(0))) == FIRE_REPLY
    budget.attempts += 1                                                                          # (another query was made: max 2 reached)
    assert a.decide(state(13, hp=60, stun=flags(1))).startswith("Q --max-queries 2")


def test_a_message_window_comes_before_the_hurt_fire():
    a = ja.Agent(ja.ScriptedDecider([("confirm", 1.0)] * 10))
    a.decide(state(1, hp=80))
    assert a.decide(state(7, hp=72, msg=1, ask=1, sel=0, txt=5)) == "A RIGHT 6"


def test_the_tutorial_decider_confirms_in_windows_and_walks_otherwise():
    d = ja.TutorialDecider()
    assert d.choose({"message_window_open": True}, "", {})[0] == "confirm"
    assert d.choose({"message_window_open": False}, "", {})[0] == "forward" and d.queries == 2


def test_the_fire_after_a_hit_starts_when_the_knock_down_is_over():
    # the first fight (real-3): every R2+SQUARE was pressed while the player lay knocked down, the game took no pad input and no shot left.
    # The knock-down steps are fired but not counted, so HURT_FIRE_STEPS full steps follow once the player can act again.
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 60))
    a.decide(state(1, hp=80))
    assert a.decide(state(7, hp=60, stun=1)) == "A R2+SQUARE 6" and a.hurt_left == ja.HURT_FIRE_STEPS     # the hit's own step
    for i in range(5):                                                                                    # ~26 passes knocked down
        assert a.decide(state(13 + 6 * i, hp=60, stun=1)) == "A R2+SQUARE 6"
    assert a.hurt_left == ja.HURT_FIRE_STEPS and a.stun_steps == 6
    free = [a.decide(state(43 + 6 * i, hp=60, fire=1)) for i in range(ja.HURT_FIRE_STEPS)]
    assert free == ["A R2+SQUARE 6"] * ja.HURT_FIRE_STEPS and a.hurt_left == 0 and a.fire_seen == ja.HURT_FIRE_STEPS
    assert a.decide(state(103, hp=60)) == "A UP 6" and a.asked == 2                                       # then Jev again
    s = a.summary()
    assert s["stun_steps"] == 6 and s["fire_seen"] == ja.HURT_FIRE_STEPS and s["hurt_fire_steps"] == 6 + ja.HURT_FIRE_STEPS
    assert a.request_state(state(109, stun=1))["knocked_down"] is True and a.request_state(state(109))["knocked_down"] is False


def test_a_knock_down_flag_that_never_clears_cannot_hold_the_fire():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 200))
    a.decide(state(1, hp=80))
    replies = [a.decide(state(7 + 6 * i, hp=60, stun=1)) for i in range(ja.HURT_FIRE_MAX + 5)]
    assert replies[:ja.HURT_FIRE_MAX] == ["A R2+SQUARE 6"] * ja.HURT_FIRE_MAX
    assert replies[ja.HURT_FIRE_MAX:] == ["A UP 6"] * 5 and a.asked == 6 and a.hurt_left == 0     # the decider is asked again, and stays asked


def test_a_hit_in_the_fire_renews_it_but_a_state_without_the_new_fields_still_works():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 200))
    a.decide(state(1, hp=80))
    a.decide(state(7, hp=70))
    for i in range(4):
        a.decide(state(13 + 6 * i, hp=70))
    assert a.hurt_left == ja.HURT_FIRE_STEPS - 5                                  # the hit's own step and four more
    a.decide(state(40, hp=60))                                                    # a second hit: the count starts again (and its own step is spent)
    assert a.hurt_left == ja.HURT_FIRE_STEPS - 1
    old = state(46, hp=60)
    for k in ("stun", "lock", "fire"):
        del old[k]                                                                # a log of the r8 probe has no such keys
    assert a.decide(old) == "A R2+SQUARE 6" and a.stunned is False


def test_the_new_state_fields_parse_and_are_compared():
    t = "S pass=4500 cd=14 stage=0 win=19 x=1 y=-1 z=2 yaw=0 hp=80 gmode=3 mode=0 msg=1 ask=1 sel=1 txt=1388582\n"
    log = jev_run.parse_probe_log(t)
    assert log["states"][0]["ask"] == 1 and log["states"][0]["sel"] == 1 and log["states"][0]["txt"] == 1388582
    other = jev_run.parse_probe_log(t.replace("txt=1388582", "txt=1388583"))
    assert any("pass 4500" in d for d in jev_run.compare_trajectories(log, other) if "end" not in d)
    assert {"ask", "sel", "txt"} <= set(jev_run.STATE_KEYS)
    t2 = t.replace("txt=1388582", "txt=0 stun=1 lock=0 fire=0")
    log2 = jev_run.parse_probe_log(t2)
    assert log2["states"][0]["stun"] == 1 and {"stun", "lock", "fire"} <= set(jev_run.STATE_KEYS)
    assert any("pass 4500" in d for d in jev_run.compare_trajectories(log2, jev_run.parse_probe_log(t2.replace("stun=1", "stun=0")))
               if "end" not in d)


def test_effect_of_movement_and_turning_is_recorded():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0), ("turn_left", 1.0), ("sidestep_left", 1.0)]))
    a.decide(state(1))
    a.decide(state(7, x=0, z=-300))
    assert a.effects["forward"] == "moved"
    a.decide(state(13, x=0, z=-300, yaw=400))
    assert a.effects["turn_left"] == "turned" and a.nomove_streak == 0
    a.decide(state(19, x=0, z=-300, yaw=400))
    assert a.effects["sidestep_left"] == "blocked" and a.nomove_streak == 1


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
                assert isinstance(v, (bool, int, float)) or (isinstance(v, str) and v in set(ja.OPTIONS) | {"moved", "turned", "blocked"}
                                                              | set(ja.SECTORS) | {ja.NOWHERE, "wall", "unvisited"} or v.startswith("visited_"))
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
    # the parent environment of the run holds a synthetic token under every name; the isolation (the same helper the autouse fixture
    # uses) must remove all of them, and the command must stop at the missing-key diagnostic without ever reaching the probe
    for name in jc.KEY_ENVS:
        monkeypatch.setenv(name, "sk-synthetic-parent-environment")
    _isolate_key(monkeypatch, tmp_path)
    assert not [n for n in jc.KEY_ENVS if n in os.environ] and not jc.KEY_FILE.exists()
    probes = []
    monkeypatch.setattr(jev_run, "run_probe", lambda *a, **k: probes.append(a) or pytest.fail("the probe was called without a key"))
    assert jev_play.main(["play", "--out", "build/pc/jev/test-nokey"]) == 2
    out = capsys.readouterr().out
    assert all(n in out for n in jc.KEY_ENVS) and "setup error" in out and not probes
    assert "sk-synthetic" not in out


def test_the_isolation_boundary_fails_at_once_and_is_recorded(_no_key_no_emulator_no_network):
    # the autouse fixture's boundary: an unmocked launcher / transport raises, and the attempt is recorded for the teardown check
    with pytest.raises(AssertionError, match="without a mock"):
        jev_run.smoke.run_group(["redux"], cwd=".", env={}, timeout=1)
    with pytest.raises(AssertionError, match="without a mock"):
        jc.http.client.HTTPSConnection("example.invalid")
    with pytest.raises(AssertionError, match="without a mock"):
        jc.JevClient(KEY, jc.Budget())._https(b"", {}, 1.0)               # the default transport, to the real API host
    for name in jc.KEY_ENVS:
        assert name not in os.environ
    reached = _no_key_no_emulator_no_network
    # the default transport's first step is the socket opener: it is refused there, before any connection object exists
    assert len(reached) == 3 and "Redux launcher" in reached[0] and reached[2] == "jev_client._open_socket"
    reached.clear()                                                  # the teardown check would fail the test for what it provoked


def test_the_real_socket_opener_is_never_invoked_for_a_non_loopback_default_transport(monkeypatch, _no_key_no_emulator_no_network):
    # the r2 review's case: the guard sits in front of the real opener, so a refusal is recorded even when the caller swallows its exception,
    # and the real opener (and TLS) is never reached
    reached = _no_key_no_emulator_no_network
    real_calls, tls_calls = [], []
    cell = jc._open_socket.real_open                                  # the fixture's wrapper keeps the real opener in a cell
    real = cell[0]
    assert real.__name__ == "_open_socket" and real is not jc._open_socket

    def recorder(host, port, timeout):                               # behind the guard: a transport error, as the reviewer's reproduction
        real_calls.append((host, port))
        raise OSError("synthetic")

    cell[0] = recorder
    monkeypatch.setattr(jc, "_wrap_tls", lambda sock, host: tls_calls.append(host))
    try:
        c = jc.JevClient(KEY, jc.Budget())
        for _ in range(2):
            try:
                c._https(b"", {}, 1.0)                                 # the exception is caught: the record must still hold the attempt
            except AssertionError:
                pass
        assert real_calls == [] and tls_calls == []
        assert reached == ["jev_client._open_socket"] * 2
        # a loopback host is delegated to the real opener
        with pytest.raises(OSError, match="synthetic"):
            jc._open_socket("127.0.0.1", 9, 0.1)
        assert real_calls == [("127.0.0.1", 9)]
    finally:
        cell[0] = real
        reached.clear()                                              # the teardown check would fail the test for what it provoked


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
    # the cap holds: the first answer reported 600,000 tokens (above the API's 64k limit), so there is no second attempt
    assert seen["replies"][0] == "A UP 6" and all(r.startswith("Q") for r in seen["replies"][1:]) and len(t.calls) == 1


_real_client = jc.JevClient


def _client(key, budget, log, transport):
    return _real_client(key, budget, transport=transport, log=log)


# ================================================================================================================================
# Fix round r2 (review r1): one test per finding, through the agent and the persisted files where the finding was about them
# ================================================================================================================================

import fcntl  # noqa: E402
import inspect  # noqa: E402
import re  # noqa: E402
import signal  # noqa: E402
import threading  # noqa: E402

import buildpath  # noqa: E402
import smoke  # noqa: E402


def _within(seconds):
    """A FIFO or other blocking open must not hang the test."""
    def handler(signum, frame):
        raise AssertionError("blocked")
    signal.signal(signal.SIGALRM, handler)
    signal.alarm(seconds)


# --- finding 1: the key file walk ------------------------------------------------------------------------------------------

def test_key_source_order_is_jev_token_then_typesafe_then_file(tmp_path):
    f = tmp_path / "k"
    f.write_text("filekey\n")
    f.chmod(0o600)
    env = {"JEV_API_TOKEN": "jevkey\n", "TYPESAFE_API_KEY": "tskey"}
    assert jc.load_key(env, f) == "jevkey"                                           # one trailing newline stripped
    assert jc.load_key({"TYPESAFE_API_KEY": "tskey"}, f) == "tskey"
    assert jc.load_key({}, f) == "filekey"
    # an empty or whitespace-only value is absent: the next source is used
    assert jc.load_key({"JEV_API_TOKEN": "", "TYPESAFE_API_KEY": " \t\n"}, f) == "filekey"
    assert jc.load_key({"JEV_API_TOKEN": "  ", "TYPESAFE_API_KEY": "tskey"}, f) == "tskey"
    # a value with a space in it is not one key (and is not echoed)
    with pytest.raises(jc.KeyProblem) as e:
        jc.load_key({"JEV_API_TOKEN": "sk-secret and more"}, f)
    assert "sk-secret" not in str(e.value) and "JEV_API_TOKEN" in str(e.value)
    with pytest.raises(jc.KeyProblem):
        jc.load_key({"JEV_API_TOKEN": " padded"}, f)                                 # only a trailing newline is stripped


def test_key_file_behind_a_symlinked_directory_is_refused(tmp_path):
    real = tmp_path / "real"
    real.mkdir()
    k = real / "api_key"
    k.write_text(KEY)
    k.chmod(0o600)
    (tmp_path / "linkdir").symlink_to(real)
    with pytest.raises(jc.KeyProblem, match="symbolic link or not a directory"):
        jc.load_key({}, tmp_path / "linkdir" / "api_key")
    assert jc.load_key({}, k) == KEY                                                 # the same file by its real path is fine


def test_key_file_mode_changed_between_check_and_open_is_refused(tmp_path, monkeypatch):
    """The old code checked `lstat` and then opened; the mode is now judged on the opened descriptor, so a chmod just before the open (or
    after any earlier look at the path) cannot get a 0644 file read."""
    f = tmp_path / "k"
    f.write_text(KEY)
    f.chmod(0o600)
    real_open = os.open

    def racing_open(path, flags, *a, **kw):
        if path == "k" and "dir_fd" in kw:
            f.chmod(0o644)                          # the file changes right before the final open
        return real_open(path, flags, *a, **kw)

    monkeypatch.setattr(os, "open", racing_open)
    with pytest.raises(jc.KeyProblem, match="readable by group or others") as e:
        jc.load_key({}, f)
    assert KEY not in str(e.value)


def test_key_file_replaced_by_a_symlink_or_fifo_after_a_look_is_refused_without_blocking(tmp_path):
    k = tmp_path / "k"
    os.mkfifo(k, 0o600)
    _within(5)
    try:
        with pytest.raises(jc.KeyProblem, match="not a plain file"):
            jc.load_key({}, k)
    finally:
        signal.alarm(0)
    k.unlink()
    other = tmp_path / "other"
    other.write_text(KEY)
    other.chmod(0o600)
    k.symlink_to(other)
    with pytest.raises(jc.KeyProblem, match="symbolic link"):
        jc.load_key({}, k)


def test_key_file_with_a_second_hard_link_or_too_large_is_refused(tmp_path):
    a = tmp_path / "a"
    a.write_text(KEY)
    a.chmod(0o600)
    os.link(a, tmp_path / "b")
    with pytest.raises(jc.KeyProblem, match="hard links"):
        jc.load_key({}, a)
    big = tmp_path / "big"
    big.write_text("x" * 5000)
    big.chmod(0o600)
    with pytest.raises(jc.KeyProblem, match="too large"):
        jc.load_key({}, big)


# --- finding 2: nothing from the network or an exception reaches the agent, a log or stdout ----------------------------------

def test_transport_exception_text_never_reaches_the_agent_or_the_log():
    """http.client's putheader validation error carries the Authorization value."""
    logged = []

    def transport(data, headers, timeout):
        raise ValueError(f"Invalid header value b'{headers['Authorization']}'")

    c = jc.JevClient(KEY, jc.Budget(), transport=transport, sleep=lambda s: None, log=logged.append)
    a = ja.Agent(c)
    r = a.decide(state(4500))
    assert r.startswith("Q") and KEY not in r and KEY not in json.dumps(a.summary()) and KEY not in json.dumps(logged)
    assert "transport error" in a.stop_reason


def test_response_choice_is_never_interpolated_and_usage_is_reduced_to_two_counters():
    logged = []
    body = {"answers": {"step": {"type": "choice", "choice": f"bad {KEY}", "probabilities": {"x": 1}, "confidence": 0.9}},
            "usage": {"input_tokens": 700, "output_tokens": 5, "note": KEY, "trace": {KEY: KEY}}}
    c = jc.JevClient(KEY, jc.Budget(), transport=Transport((200, {}, json.dumps(body).encode())), log=logged.append)
    a = ja.Agent(c)
    r = a.decide(state(4500))
    assert r.startswith("Q") and KEY not in r and KEY not in a.stop_reason and KEY not in json.dumps(a.summary())
    outcome = logged[-1]
    assert outcome["result"] == "invalid_response" and outcome["usage"] == {"input_tokens": 700, "output_tokens": 5}
    assert KEY not in json.dumps(logged)
    # a valid answer with extra usage fields: only the two counters are logged
    body2 = {"answers": {"step": {"type": "choice", "choice": "wait", "probabilities": {"wait": 1}, "confidence": 0.9}},
             "usage": {"input_tokens": 700, "output_tokens": 5, "note": KEY}}
    logged.clear()
    jc.JevClient(KEY, jc.Budget(), transport=Transport((200, {}, json.dumps(body2).encode())), log=logged.append).choose({}, "i", OPTIONS)
    assert logged[-1]["usage"] == {"input_tokens": 700, "output_tokens": 5} and KEY not in json.dumps(logged)


@pytest.mark.parametrize("usage", [{"input_tokens": True}, {"input_tokens": -1}, {"input_tokens": 1.5}, {"input_tokens": "7"},
                                   {"input_tokens": 10**12}, {"input_tokens": 5, "output_tokens": KEY}, [KEY], KEY, None])
def test_invalid_usage_is_not_logged_and_keeps_the_reservation(usage):
    logged = []
    body = {"answers": {"step": {"type": "choice", "choice": "wait", "probabilities": {"wait": 1}, "confidence": 0.9}}, "usage": usage}
    b = jc.Budget()
    jc.JevClient(KEY, b, transport=Transport((200, {}, json.dumps(body).encode())), log=logged.append).choose({}, "i", OPTIONS)
    assert logged[-1]["usage"] is None and KEY not in json.dumps(logged) and b.held == jc.MAX_INPUT_TOKENS


def test_http_error_text_is_status_only():
    c = jc.JevClient(KEY, jc.Budget(), transport=Transport((401, {}, f'{{"error":"bad key {KEY}"}}'.encode())))
    with pytest.raises(jc.ApiFailure) as e:
        c.choose({}, "i", OPTIONS)
    assert str(e.value) == "HTTP 401" and e.value.status == 401


def test_a_decider_exception_text_is_not_kept_by_the_agent():
    class Boom:
        def choose(self, *a):
            raise RuntimeError(f"secret {KEY}")

    a = ja.Agent(Boom())
    r = a.decide(state(4500))
    assert KEY not in r and KEY not in a.stop_reason and a.stop_reason == "decider failed (RuntimeError)"


def test_play_persists_and_prints_no_key_through_the_agent(monkeypatch, capsys):
    """cmd_play with run_probe mocked: a transport that raises the key, a response that echoes it. The replies the probe would get, the
    request log, the incomplete script, result.json and stdout hold no key."""
    monkeypatch.setenv("JEV_API_TOKEN", KEY)
    mode = {"n": 0}

    def transport(data, headers, timeout):
        mode["n"] += 1
        if mode["n"] == 1:
            raise ValueError(f"Invalid header value b'{headers['Authorization']}'")
        body = {"answers": {"step": {"type": "choice", "choice": KEY, "probabilities": {"x": 1}, "confidence": 0.9}}, "usage": {"input_tokens": 5, "x": KEY}}
        return 200, {}, json.dumps(body).encode()

    monkeypatch.setattr(jc, "JevClient", lambda key, budget, log=None: _real_client(key, budget, transport=transport, log=log, sleep=lambda s: None))
    out = Path("build/pc/jev/test-nokey-leak")
    replies = []

    def fake_run(m, presses, o, **kw):
        replies.extend(kw["decide"](state(4500 + 6 * i, x=300 * i)) for i in range(3))
        kw["on_log"]("act pass=4500 buttons=UP hold=6\n")
        raise jev_run.RunFailed(f"player {KEY}", "act pass=4500 buttons=UP hold=6\n")

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    assert jev_play.main(["play", "--out", str(out)]) == 1
    texts = [capsys.readouterr().out] + replies
    for f in (jev_play.ROOT / out).iterdir():
        texts.append(f.read_text())
    assert not any(KEY in t for t in texts) and any(t.startswith("Q") for t in replies)
    assert (jev_play.ROOT / out / "requests.jsonl").read_text().count('"event": "request"') >= 2


# --- finding 5: request records before the send, failed attempts included --------------------------------------------------

def test_request_is_logged_and_flushed_before_every_attempt_and_the_outcome_after():
    seen = []
    logged = []

    def transport(data, headers, timeout):
        seen.append([r["event"] for r in logged])           # what was in the log when this attempt started
        return (401, {}, b"no")

    c = jc.JevClient(KEY, jc.Budget(), transport=transport, log=logged.append)
    with pytest.raises(jc.ApiFailure):
        c.choose({"hp": 3}, "i", OPTIONS)
    assert seen == [["request"]] and [r["event"] for r in logged] == ["request", "outcome"]
    assert logged[0]["request"]["state"] == {"hp": 3} and logged[1]["result"] == "http_401" and logged[0]["attempt"] == logged[1]["attempt"]
    assert KEY not in json.dumps(logged)


def test_every_retry_and_every_failure_kind_has_its_own_request_record():
    logged = []
    t = Transport((429, {}, b""), TimeoutError(), (200, {}, b"<html>"))
    c = jc.JevClient(KEY, jc.Budget(), transport=t, sleep=lambda s: None, log=logged.append)
    with pytest.raises(jc.ApiFailure, match="not JSON"):
        c.choose({}, "i", OPTIONS)
    assert [(r["event"], r.get("result")) for r in logged] == [
        ("request", None), ("outcome", "http_429"), ("request", None), ("outcome", "timeout"), ("request", None), ("outcome", "invalid_response")]
    assert [r["attempt"] for r in logged if r["event"] == "request"] == [1, 2, 3]


def test_nothing_is_sent_when_the_request_cannot_be_logged():
    def broken(rec):
        raise OSError("disk full")

    t = Transport(reply("wait"))
    b = jc.Budget()
    with pytest.raises(jc.ApiFailure, match="nothing was sent"):
        jc.JevClient(KEY, b, transport=t, log=broken).choose({}, "i", OPTIONS)
    assert t.calls == [] and b.queries == 0 and b.inflight == 0


# --- finding 6: the request log through confined descriptors ---------------------------------------------------------------

def mkbuild(tmp_path):
    b = tmp_path / "build"
    (b / "pc" / "jev" / "run").mkdir(parents=True)
    return b


def test_confined_log_is_written_record_by_record_and_truncated(tmp_path):
    b = mkbuild(tmp_path)
    p = b / "pc" / "jev" / "run" / "requests.jsonl"
    p.write_text("old old old\n")
    fd = buildpath.open_confined_log(p, "the request log", build=b)
    os.write(fd, b"one\n")
    assert p.read_text() == "one\n"                                  # visible at once: no buffering
    os.close(fd)


def test_confined_log_refuses_a_final_link_a_hard_link_a_fifo_and_a_missing_directory(tmp_path):
    b = mkbuild(tmp_path)
    d = b / "pc" / "jev" / "run"
    outside = tmp_path / "outside.txt"
    outside.write_text("precious")
    (d / "l").symlink_to(outside)
    with pytest.raises(buildpath.BuildPathError):
        buildpath.open_confined_log(d / "l", "the request log", build=b)
    os.link(outside, d / "h")
    with pytest.raises(buildpath.BuildPathError, match="hard link"):
        buildpath.open_confined_log(d / "h", "the request log", build=b)
    os.mkfifo(d / "f")
    _within(5)
    try:
        with pytest.raises(buildpath.BuildPathError, match="not a plain file|No such device"):     # ENXIO: no reader, not blocked
            buildpath.open_confined_log(d / "f", "the request log", build=b)
    finally:
        signal.alarm(0)
    with pytest.raises(buildpath.BuildPathError):
        buildpath.open_confined_log(b / "pc" / "nodir" / "x", "the request log", build=b)
    assert outside.read_text() == "precious"


def test_confined_log_survives_an_ancestor_swapped_after_the_check(tmp_path, monkeypatch):
    """A directory replaced by a link between the lexical check and the open: the kernel refuses to follow it, nothing outside is touched."""
    b = mkbuild(tmp_path)
    d = b / "pc" / "jev" / "run"
    outside = tmp_path / "elsewhere"
    outside.mkdir()
    (outside / "requests.jsonl").write_text("precious")
    real = buildpath.under_build

    def swapping(path, what=None, **kw):
        r = real(path, what, **kw)
        d.rmdir()
        d.symlink_to(outside)
        return r

    monkeypatch.setattr(buildpath, "under_build", swapping)
    with pytest.raises(buildpath.BuildPathError):
        buildpath.open_confined_log(d / "requests.jsonl", "the request log", build=b)
    assert (outside / "requests.jsonl").read_text() == "precious"


def test_request_log_class_uses_the_confined_open_and_refuses_after_close(monkeypatch, tmp_path):
    out = Path("build/pc/jev/test-reqlog")
    log = jev_play.RequestLog(out / "requests.jsonl")
    log({"event": "request"})
    path = jev_play.ROOT / out / "requests.jsonl"
    assert json.loads(path.read_text()) == {"n": 1, "event": "request"}
    log.close()
    with pytest.raises(OSError):
        log({"event": "request"})                                    # a worker still in a query cannot log, so the client sends nothing
    t = Transport(reply("wait"))
    with pytest.raises(jc.ApiFailure, match="nothing was sent"):
        jc.JevClient(KEY, jc.Budget(), transport=t, log=log).choose({}, "i", OPTIONS)
    assert t.calls == []
    # a link planted at the final name is refused, the file behind it untouched
    victim = tmp_path / "victim"
    victim.write_text("precious")
    link = jev_play.ROOT / out / "linked.jsonl"
    link.unlink(missing_ok=True)
    link.symlink_to(victim)
    with pytest.raises(jev_play.SetupError):
        jev_play.RequestLog(out / "linked.jsonl")
    assert victim.read_text() == "precious"
    link.unlink()


# --- run_probe(log=...) and the player thread, with Redux faked ------------------------------------------------------------

class FakeRun:
    seconds = 1.0
    bios = None
    tail = ["redux line"]
    exception = None
    timed_out = False
    returncode = 0


def fake_redux(monkeypatch, tmp_path, run_group):
    for n in ("redux", "cue", "elf", "exe"):
        (tmp_path / n).write_text("x")
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [("rand", 0x80012345, 16, "T")])
    monkeypatch.setattr(smoke, "write_syms", lambda elf, path, ranges=None: Path(path).write_text(""))
    monkeypatch.setattr(smoke, "syms_lua", lambda d: "")
    monkeypatch.setattr(jev_run.redux_frame, "probe_syms", lambda symbols, exe: {k: 0 for k in
                        ("Game_stage", "Main_entry", "Cd_request_finish", "Main_gp", "Loop_top")})
    monkeypatch.setattr(smoke, "redux_command", lambda *a, **k: ["redux", "-no-ui", "-interpreter"])
    monkeypatch.setattr(smoke, "run_group", run_group)
    return dict(redux=tmp_path / "redux", cue=tmp_path / "cue", elf=tmp_path / "elf", exe=tmp_path / "exe")


class OwnPipes(jev_run.PipeService):
    """The player's thread for a test that lets it answer AFTER run_probe has ended. run_probe closes its two pipes then, and the thread would
    write its answer to a number that another file of this process may have by now. This one has pipe ends of its own until it ends."""

    def __init__(self, state_fd, action_fd, decide, stop):
        super().__init__(os.dup(state_fd), os.dup(action_fd), decide, stop)

    def run(self):
        try:
            super().run()
        finally:
            os.close(self.state_fd)
            os.close(self.action_fd)


def own_pipes(monkeypatch):
    """run_probe starts an OwnPipes; the list it goes into, for the join after its step is released."""
    players = []

    def service(*args):
        players.append(OwnPipes(*args))
        return players[-1]
    monkeypatch.setattr(jev_run, "PipeService", service)
    return players


def test_run_probe_log_goes_through_the_scratch_directory_and_is_published_confined(monkeypatch, tmp_path):
    seen = {}

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        seen["tee"] = Path(log)
        assert Path(log).parent == Path(cwd)                        # the plain open() of run_group lands in the private scratch directory
        Path(log).write_text("tee text\n")
        Path(env["MML_JEV_LOG"]).write_text("jev mode=replay\nend pass=5 errors=0 midpass=0 reason=end_pass stage=0 win=19 x=1 y=0 z=2 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        Path(env["MML_SMOKE_RESULT"]).write_text("jev-probe ok\n")
        return FakeRun()

    kw = fake_redux(monkeypatch, tmp_path, run_group)
    out = Path("build/pc/jev/test-runlog")
    dest = Path("build/pc/jev/test-runlog-tee/redux.tee")
    victim = tmp_path / "victim"
    victim.write_text("precious")
    (jev_run.ROOT / dest).parent.mkdir(parents=True, exist_ok=True)
    (jev_run.ROOT / dest).unlink(missing_ok=True)
    (jev_run.ROOT / dest).symlink_to(victim)
    with pytest.raises(jev_run.SetupError):                          # a link at the destination: refused before Redux starts
        jev_run.run_probe("replay", [], out, end_pass=5, log=dest, **kw)
    assert victim.read_text() == "precious" and "tee" not in seen
    (jev_run.ROOT / dest).unlink()
    jev_run.run_probe("replay", [], out, end_pass=5, log=dest, **kw)
    assert (jev_run.ROOT / dest).read_text() == "tee text\n" and not seen["tee"].exists()
    # a link swapped in at the destination while Redux runs is refused at the publication, nothing outside is written
    def run_group2(cmd, cwd, env, timeout, grace=5.0, log=None, **kw2):
        r = run_group(cmd, cwd, env, timeout, grace, log)
        (jev_run.ROOT / dest).unlink()
        (jev_run.ROOT / dest).symlink_to(victim)
        return r

    monkeypatch.setattr(smoke, "run_group", run_group2)
    with pytest.raises(jev_run.SetupError):
        jev_run.run_probe("replay", [], out, end_pass=5, log=dest, **kw)
    assert victim.read_text() == "precious"
    (jev_run.ROOT / dest).unlink()


def test_the_player_thread_is_stopped_before_run_probe_returns(monkeypatch, tmp_path):
    """on_stop (the budget's cancel) runs after Redux stopped and before the join; a thread still inside a query afterwards is a RunFailed
    and the partial probe log has already been handed over."""
    order = []

    def decide(s):
        order.append("deciding")
        step.hold()
        order.append("decided")
        return "A UP 6"

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        Path(env["MML_JEV_LOG"]).write_text("jev mode=live\nact pass=4500 buttons=UP hold=6\n")
        Path(env["MML_SMOKE_RESULT"]).write_text("")
        fd = os.open(env["MML_JEV_STATE_FIFO"], os.O_WRONLY | os.O_NONBLOCK)
        os.write(fd, b"S pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        os.close(fd)
        step.wait_reached()
        r = FakeRun()
        r.timed_out = True
        return r

    kw = fake_redux(monkeypatch, tmp_path, run_group)
    players = own_pipes(monkeypatch)
    got = {}
    with ready_clock.held_step("the decision while run_probe joins its thread") as step:
        with pytest.raises(jev_run.RunFailed, match="did not stop in time") as e:
            jev_run.run_probe("live", [], Path(f"build/pc/jev/test-thread-{tmp_path.name}"), end_pass=9000, decide=decide, join_s=0.3,
                              on_log=lambda t: (order.append("on_log"), got.update(text=t)), on_stop=lambda: order.append("on_stop"), **kw)
        assert "decided" not in order
    ready_clock.join(players.pop(), "the player whose decision was held")
    assert order.index("on_stop") < order.index("on_log") and "act pass=4500" in got["text"] and "act pass=4500" in e.value.log_text


def test_cancelled_budget_and_closed_log_stop_a_lingering_worker(tmp_path):
    b = jc.Budget()
    t = Transport(reply("wait"))
    c = jc.JevClient(KEY, b, transport=t)
    b.cancel()
    with pytest.raises(jc.BudgetStop, match="the run is over"):
        c.choose({}, "i", OPTIONS)
    assert t.calls == []


# --- finding 7: the partial press script -----------------------------------------------------------------------------------

ACT_LOG = "jev mode=live\nS pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\nact pass=4500 buttons=UP hold=6\nact pass=4506 buttons=- hold=6\nact pass=4512 buttons=CROSS hold=4\nact pass=45"


@pytest.mark.parametrize("how", ["failed", "timeout", "signal"])
def test_failed_run_publishes_the_partial_script_marked_incomplete(monkeypatch, how):
    out = Path("build/pc/jev/test-partial-" + how)
    monkeypatch.setenv("TYPESAFE_API_KEY", KEY)
    monkeypatch.setattr(jc, "JevClient", lambda key, budget, log=None: _real_client(key, budget, transport=Transport(reply("forward")), log=log))

    def fake_run(m, presses, o, **kw):
        kw["on_log"](ACT_LOG)
        if how == "signal":
            raise smoke.Terminated(15)
        raise jev_run.RunFailed("wall-clock timeout of 3600 s" if how == "timeout" else "Redux reported a CPU exception", ACT_LOG)

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    rc = jev_play.main(["play", "--out", str(out)])
    assert rc == (143 if how == "signal" else 1)
    base = jev_play.ROOT / out
    text = (base / "script.txt").read_text()
    assert text.splitlines()[0].startswith("# INCOMPLETE") and "not a verified recording" in text
    presses = ps.parse_script(text)
    assert presses == ps.parse_script(jev_play.DEFAULT_PREAMBLE) + [{"spec": "pass:4500", "button": "UP", "hold": 6},
                                                                    {"spec": "pass:4512", "button": "CROSS", "hold": 4}]
    result = json.loads((base / "result.json").read_text())
    assert result["complete"] is False and result["presses"] == 5
    assert (base / "requests.jsonl").is_file()
    if how != "signal":
        assert (base / "failed-probe.log").read_text() == ACT_LOG


def test_a_setup_error_before_redux_runs_publishes_no_partial_script(monkeypatch):
    out = Path("build/pc/jev/test-partial-setup")
    monkeypatch.setenv("TYPESAFE_API_KEY", KEY)

    def fake_run(m, presses, o, **kw):
        raise jev_run.SetupError("no Redux binary")

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    assert jev_play.main(["play", "--out", str(out)]) == 2
    assert not (jev_play.ROOT / out / "script.txt").exists()


def test_acts_from_a_cut_off_log_keep_the_valid_prefix():
    assert jev_play.acts_from_log_text(ACT_LOG) == [(4500, "UP", 6), (4512, "CROSS", 4)]
    p = jev_play.presses_from_acts([], [(1, "UP+BOGUS", 6), (2, "UP", 6)])
    assert p == [{"spec": "pass:2", "button": "UP", "hold": 6}]


# ================================================================================================================================
# Fix round r3 (review r2): the whole exchange under the deadline, dispatch against shutdown, the signal guard over the cleanup, the
# logs published on every path
# ================================================================================================================================

import shutil  # noqa: E402
import socket  # noqa: E402
import subprocess  # noqa: E402
import textwrap  # noqa: E402
import time  # noqa: E402

DEADLINE_SLOP = 20.0         # seconds the caller may take beyond the deadline on a busy machine: below HTTP_TIMEOUT (30 s); the servers never end by themselves


def timed_budget(monkeypatch, seconds):
    """A budget for one exchange that only the client can end. Its time begins when the client opens the connection, so a test that loses the
    machine before that still makes the attempt; and the worker's socket has no timeout of its own, so a hang-up the server sees is the cut
    from outside and nothing else."""
    opened, real = threading.Event(), jc._open_socket

    def open_socket(*args):
        opened.set()
        sock = real(*args)
        sock.settimeout(None)
        return sock
    monkeypatch.setattr(jc, "_open_socket", open_socket)
    return jc.Budget(max_seconds=seconds, clock=ready_clock.ReadyClock(opened.is_set).monotonic)


class Loopback:
    """A one-connection HTTP server on 127.0.0.1 whose `handler(conn, server)` plays the API. `closed` is set when the peer hung up."""

    def __init__(self, handler, tls=None):
        self.tls = tls
        self.sock = socket.socket()
        self.sock.bind(("127.0.0.1", 0))
        self.sock.listen(1)
        self.url = f"http://127.0.0.1:{self.sock.getsockname()[1]}/v1/systemone"
        self.closed = threading.Event()
        self.arrived = threading.Event()            # the whole request is here, the handler has the word
        self.request = b""
        self.handler = handler
        threading.Thread(target=self._serve, daemon=True).start()

    def _serve(self):
        try:
            self._answer()
        except (OSError, EOFError):                 # the peer hung up before its request was whole
            self.closed.set()

    def _answer(self):
        conn, _ = self.sock.accept()
        if self.tls:
            conn = self.tls.wrap_socket(conn, server_side=True)
        def more():
            part = conn.recv(4096)
            if not part:
                raise EOFError
            return part
        with conn:
            buf = b""
            while b"\r\n\r\n" not in buf:
                buf += more()
            head, _, body = buf.partition(b"\r\n\r\n")
            m = re.search(rb"(?i)content-length: (\d+)", head)
            while m and len(body) < int(m.group(1)):
                body += more()
            self.request = head + b"\r\n\r\n" + body
            self.arrived.set()
            self.handler(conn, self)

    def close(self):
        self.sock.close()


def _ok_handler(option):
    def handler(conn, srv):
        data = reply(option)[2]
        conn.sendall(b"HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %d\r\n\r\n" % len(data) + data)
    return handler


def _trickle_handler(conn, srv):
    """A status line, then a header that grows by a byte every 0.15 s until the peer hangs up, and only then: no single read
    ever times out. One header, not many: http.client gives up by itself after 100."""
    try:
        conn.sendall(b"HTTP/1.1 200 OK\r\nX-Pad: ")
        while True:
            time.sleep(0.15)
            conn.sendall(b"1")
    except OSError:
        srv.closed.set()


def _stall_handler(conn, srv):
    """No answer; `closed` is set when the peer hangs up, and only then: a limit here would look like a hang-up."""
    try:
        while conn.recv(1024):
            pass
    except OSError:
        pass
    srv.closed.set()


def test_the_default_transport_talks_to_a_real_socket_with_the_key_in_the_header_only():
    srv = Loopback(_ok_handler("forward"))
    c = jc.JevClient(KEY, jc.Budget(), url=srv.url)
    assert c.choose({"hp": 5}, "i", OPTIONS)[0] == "forward"
    assert b"Authorization: Bearer " + KEY.encode() in srv.request and b'"hp":5' in srv.request.split(b"\r\n\r\n", 1)[1]
    assert KEY.encode() not in srv.request.split(b"\r\n\r\n", 1)[1]


def test_a_plain_http_url_is_accepted_for_loopback_only():
    with pytest.raises(ValueError):
        jc.JevClient(KEY, jc.Budget(), url="http://example.com/v1/systemone")
    with pytest.raises(ValueError):
        jc.JevClient(KEY, jc.Budget(), url="ftp://127.0.0.1/x")
    jc.JevClient(KEY, jc.Budget(), url="https://api.typesafe.ai/v1/systemone")
    jc.JevClient(KEY, jc.Budget(), url="http://127.0.0.1:9/x")


def test_trickling_response_headers_end_at_the_deadline_through_the_agent(monkeypatch):
    """The r2 reproduction against the real http.client parser on a real socket: a header byte every 0.15 s never trips a per-read timeout;
    the whole exchange still ends at the deadline (1 s) plus the slop, the server sees the hang-up, and the agent answers with a quit."""
    srv = Loopback(_trickle_handler)
    b = timed_budget(monkeypatch, 1.0)
    agent = ja.Agent(jc.JevClient(KEY, b, url=srv.url), budget=b)
    t0 = time.monotonic()
    reply_line = agent.decide(state(4500))
    took = time.monotonic() - t0
    assert reply_line.startswith("Q") and took < 1.0 + DEADLINE_SLOP, took
    assert srv.closed.wait(ready_clock.GUARD), "the connection was not closed at the deadline"
    assert b.inflight == 0 and b.held == b.unconfirmed * jc.MAX_INPUT_TOKENS                 # the unknown outcome keeps its reservation


def test_a_server_that_never_answers_ends_at_the_deadline_and_the_socket_is_shut(monkeypatch):
    srv = Loopback(_stall_handler)
    b = timed_budget(monkeypatch, 0.6)
    c = jc.JevClient(KEY, b, url=srv.url)
    t0 = time.monotonic()
    with pytest.raises(jc.BudgetStop):                         # the timed-out attempt is retried only if there is time: there is none
        c.choose({}, "i", OPTIONS)
    assert time.monotonic() - t0 < 0.6 + DEADLINE_SLOP
    assert srv.closed.wait(ready_clock.GUARD)


def test_a_worker_stuck_in_the_name_lookup_sends_nothing_after_the_deadline(monkeypatch):
    """The lookup is the one step no socket can interrupt: the caller still returns at the deadline, and the worker, when the lookup finally
    returns, finds the exchange cancelled, closes the socket and never sends."""
    sock_log = []

    class Fake:
        family, type, proto = socket.AF_INET, socket.SOCK_STREAM, 0

        def fileno(self):
            return 99

        def sendall(self, data):
            sock_log.append("sent")

        def settimeout(self, t):
            pass

        def close(self):
            sock_log.append("closed")

    class Handle:
        def shutdown(self, how):
            sock_log.append("shutdown")

        def close(self):
            sock_log.append("handle closed")

    def slow_open(host, port, timeout):
        step.hold()
        return Fake()

    monkeypatch.setattr(jc, "_open_socket", slow_open)
    monkeypatch.setattr(jc, "_shutdown_handle", lambda sock: Handle())
    b = timed_budget(monkeypatch, 0.5)
    c = jc.JevClient(KEY, b, url="http://127.0.0.1:9/x")
    with ready_clock.held_step("the name lookup past the deadline") as step:
        t0 = time.monotonic()
        with pytest.raises(jc.BudgetStop):
            c.choose({}, "i", OPTIONS)
        assert time.monotonic() - t0 < 0.5 + DEADLINE_SLOP
        step.wait_reached()
        assert sock_log == []                                  # still in the lookup
    ready_clock.wait_ready(lambda: "closed" in sock_log)
    assert "sent" not in sock_log


def test_the_deadline_also_cuts_a_tls_exchange_whose_server_trickles(monkeypatch, tmp_path):
    """The same over TLS (a throwaway certificate for localhost, trusted by the test only): the shutdown reaches the blocked TLS read through
    the descriptor kept before the socket was wrapped."""
    import ssl
    if not shutil.which("openssl"):
        pytest.skip("no openssl command to make a test certificate")
    key, crt = tmp_path / "k.pem", tmp_path / "c.pem"
    subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", str(key), "-out", str(crt), "-days", "1",
                    "-subj", "/CN=localhost", "-addext", "subjectAltName=DNS:localhost"], check=True, capture_output=True)
    sctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    sctx.load_cert_chain(crt, key)
    cctx = ssl.create_default_context(cafile=str(crt))
    monkeypatch.setattr(jc, "_wrap_tls", lambda sock, host: cctx.wrap_socket(sock, server_hostname=host))
    srv = Loopback(_trickle_handler, tls=sctx)
    b = timed_budget(monkeypatch, 1.0)
    c = jc.JevClient(KEY, b, url=srv.url.replace("http://127.0.0.1", "https://localhost"))
    t0 = time.monotonic()
    with pytest.raises(jc.BudgetStop):
        c.choose({}, "i", OPTIONS)
    assert time.monotonic() - t0 < 1.0 + DEADLINE_SLOP
    assert srv.closed.wait(ready_clock.GUARD)


# --- finding 2: dispatch against shutdown ---------------------------------------------------------------------------------

def test_a_request_logged_just_before_shutdown_is_not_sent_and_its_reservation_is_released():
    """The r2 reproduction through the agent and a real RequestLog: the request record is flushed, then the budget is cancelled and the log
    closed (what the main thread does at the end of a run) before the worker reaches the send."""
    out = Path("build/pc/jev/test-race-log")
    reqlog = jev_play.RequestLog(out / "requests.jsonl")
    b = jc.Budget()
    t = Transport(reply("forward"))

    def log(rec):
        reqlog(rec)
        if rec["event"] == "request":
            b.cancel()
            reqlog.close()

    agent = ja.Agent(jc.JevClient(KEY, b, transport=t, log=log), budget=b)
    assert agent.decide(state(4500)).startswith("Q")
    assert t.calls == [] and b.attempts == 0 and b.inflight == 0 and b.dollars == 0
    recs = [json.loads(l) for l in (jev_play.ROOT / out / "requests.jsonl").read_text().splitlines()]
    assert [r["event"] for r in recs] == ["request"]


def test_the_time_running_out_after_the_log_stops_the_send_and_is_recorded():
    now = [0.0]
    b = jc.Budget(max_seconds=10, clock=lambda: now[0])
    logged = []

    def log(rec):
        logged.append(rec)
        if rec["event"] == "request":
            now[0] = 10.0                       # the clock passes the cap while the record is written
    t = Transport(reply("forward"))
    with pytest.raises(jc.BudgetStop, match="--max-seconds"):
        jc.JevClient(KEY, b, transport=t, log=log).choose({}, "i", OPTIONS)
    assert t.calls == [] and b.attempts == 0 and b.inflight == 0
    assert [(r["event"], r.get("result")) for r in logged] == [("request", None), ("outcome", "not_sent")]


def test_shutdown_waits_for_a_send_that_started_and_no_send_starts_after_it():
    calls = []

    def transport(data, headers, timeout):
        calls.append(1)
        step.hold()
        return reply("forward")

    b = jc.Budget()
    c = jc.JevClient(KEY, b, transport=transport)
    got = {}
    worker = threading.Thread(target=lambda: got.update(r=ja.Agent(c, budget=b).decide(state(4500))), daemon=True)
    done = threading.Event()
    stopper = threading.Thread(target=lambda: (got.update(drained=b.cancel(wait=2 * ready_clock.GUARD)), done.set()), daemon=True)
    with ready_clock.held_step("the send during the shutdown") as step:
        worker.start()
        step.wait_reached()
        stopper.start()
        assert not done.wait(0.3), "shutdown returned while a send was running"
    ready_clock.join(stopper, "the shutdown")
    assert got["drained"] is True
    ready_clock.join(worker, "the player whose send was held")
    assert got["r"].startswith("A")                 # the send that had started completed and was settled
    with pytest.raises(jc.BudgetStop, match="the run is over"):
        c.choose({}, "i", OPTIONS)
    assert calls == [1]


def test_shutdown_cancels_an_exchange_in_flight_on_a_real_socket(monkeypatch):
    """The exchange is in flight: the server has the whole request and never answers. Every end but the cancellation's lies past the guard."""
    srv = Loopback(_stall_handler)
    monkeypatch.setattr(jc, "HTTP_TIMEOUT", 5 * ready_clock.GUARD)
    b = timed_budget(monkeypatch, 5 * ready_clock.GUARD)
    c = jc.JevClient(KEY, b, url=srv.url)
    out = {}

    def run():
        try:
            c.choose({}, "i", OPTIONS)
        except Exception as e:                       # noqa: BLE001
            out["exc"] = e
    w = threading.Thread(target=run, daemon=True)
    w.start()
    assert srv.arrived.wait(ready_clock.GUARD) and not srv.closed.is_set()
    assert b.cancel(wait=ready_clock.GUARD) is True
    ready_clock.join(w, "the player whose exchange was cancelled")
    assert isinstance(out["exc"], jc.BudgetStop) and srv.closed.wait(ready_clock.GUARD)


def test_no_send_begins_after_cancel_returns_with_many_workers():
    t_lock, n_calls = threading.Lock(), [0]

    def transport(data, headers, timeout):
        with t_lock:
            n_calls[0] += 1
        time.sleep(0.003)
        return reply("wait")

    b = jc.Budget(max_queries=10**6, max_dollars=1e6)
    c = jc.JevClient(KEY, b, transport=transport)
    stop = threading.Event()

    def worker():
        while not stop.is_set():
            try:
                c.choose({}, "i", OPTIONS)
            except (jc.BudgetStop, jc.ApiFailure):
                return
    ws = [threading.Thread(target=worker, daemon=True) for _ in range(8)]
    for w in ws:
        w.start()
    ready_clock.wait_ready(lambda: n_calls[0] > len(ws))                # they are sending, some of them for the second time
    assert b.cancel(wait=ready_clock.GUARD) is True
    at_cancel = n_calls[0]
    for w in ws:
        ready_clock.join(w, "a worker after the cancel")
    stop.set()
    assert n_calls[0] == at_cancel > 0 and b.inflight == 0 and b._sending == 0


# --- finding 3: the signal guard over the join and the publication (a real signal in a real subprocess) -------------------------

DRIVER = textwrap.dedent('''
    import os, sys, threading, time
    from pathlib import Path
    root, variant, out, tmp = Path(sys.argv[1]), sys.argv[2], sys.argv[3], Path(sys.argv[4])
    sys.path[:0] = [str(root / "tools"), str(root / "tools" / "pc"), str(root / "tests")]
    import buildpath, jev_agent, jev_client, jev_play, jev_run, ready_clock, smoke
    for n in ("redux", "cue", "elf", "exe"):
        (tmp / n).write_text("x")
    child = tmp / "child.py"
    child.write_text(CHILD)
    smoke.elf_symbols = lambda elf: [("rand", 0x80012345, 16, "T")]
    smoke.write_syms = lambda elf, path, ranges=None: Path(path).write_text("")
    smoke.syms_lua = lambda d: ""
    jev_run.redux_frame.probe_syms = lambda symbols, exe: {k: 0 for k in ("Game_stage", "Main_entry", "Cd_request_finish", "Main_gp", "Loop_top")}
    smoke.redux_command = lambda *a, **k: [sys.executable, str(child), "-interpreter"]
    jev_run.SCRATCH_PARENT = root / "build" / "pc" / ("jev-work-" + Path(out).name.removeprefix("test-sig-"))
    os.environ["MARKER"] = str(tmp / "marker")
    os.environ["VARIANT"] = variant
    if variant == "settle":
        # a real client over a mocked transport that blocks until the budget is cancelled; the signal arrives during the cancellation and
        # the worker is slow to settle the reservation and write the outcome: both must still be in the artifacts
        jev_client.load_key = lambda *a, **k: "sk-test-0123456789abcdef"
        def https(self, data, headers, timeout):
            ev = threading.Event()
            unhook = self.budget.on_cancel(ev.set)
            Path(os.environ["MARKER"]).write_text("x")
            try:
                ev.wait()                            # the cancel ends it, no time of its own
            finally:
                unhook()
            raise TimeoutError("cancelled")
        jev_client.JevClient._https = https
        real_settle = jev_client.Budget.settle
        def settle(self, *a, **k):
            time.sleep(0.5)
            return real_settle(self, *a, **k)
        jev_client.Budget.settle = settle
        real_cancel = jev_client.Budget.cancel
        def cancel(self, *a, **k):
            os.kill(os.getpid(), 15)
            time.sleep(0.2)                          # the guard has recorded it; the cancellation goes on
            return real_cancel(self, *a, **k)
        jev_client.Budget.cancel = cancel
    elif variant == "join":
        def blocking(self, state, instructions, criteria):
            Path(os.environ["MARKER"]).write_text("x")
            threading.Event().wait()                 # never: it goes with the process
        jev_agent.RandomDecider.choose = blocking
        real_cancel = jev_client.Budget.cancel
        # the join that follows the cancellation lasts until the signal is here: its deadline is read on a clock that stands still
        jev_run.time = clock = ready_clock.ReadyClock(lambda: True)
        cancelled = []
        def cancel(self, *a, **k):
            done = real_cancel(self, *a, **k)
            clock.hold(lambda: False, "the signal never came during the join")
            cancelled.append(1)
            return done
        jev_client.Budget.cancel = cancel
        real_join = threading.Thread.join
        def join(self, timeout=None):
            if cancelled and len(cancelled) == 1:
                cancelled.append(2)
                print("JOINING", flush=True)
            return real_join(self, timeout)
        threading.Thread.join = join
    else:
        kill_at = int(variant.split("_")[1])
        real_publish, calls = buildpath.publish_confined, [0]
        def publish(*a, **k):
            calls[0] += 1
            if calls[0] == kill_at:
                os.kill(os.getpid(), 15)
                time.sleep(0.2)                      # the handler runs; a process without a guard is dead here
            return real_publish(*a, **k)
        buildpath.publish_confined = publish
    rc = jev_play.main(["play"] + ([] if variant == "settle" else ["--dry-run"]) + ["--seed", "1", "--out", out, "--redux", str(tmp / "redux"), "--cue", str(tmp / "cue"),
                        "--elf", str(tmp / "elf"), "--exe", str(tmp / "exe"), "--check-replay", "0", "--max-queries", "5",
                        "--end-pass", "5000", "--preamble", "none"])
    print("RC", rc, flush=True)
    sys.exit(rc)
''')

CHILD = textwrap.dedent('''
    import os, sys, time
    from pathlib import Path
    fd = os.open(os.environ["MML_JEV_STATE_FIFO"], os.O_WRONLY | os.O_NONBLOCK)
    os.write(fd, b"S pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\\n")
    if os.environ["VARIANT"] in ("join", "settle"):
        for _ in range(2400):                       # 2 min: a guard
            if Path(os.environ["MARKER"]).exists():
                break
            time.sleep(0.05)
        else:
            sys.exit("the fake Redux: the player thread never came to its decision")
    else:
        afd = os.open(os.environ["MML_JEV_ACTION_FIFO"], os.O_RDONLY | os.O_NONBLOCK)
        for _ in range(2400):
            try:
                if os.read(afd, 100):
                    break
            except BlockingIOError:
                pass
            time.sleep(0.05)
        else:
            sys.exit("the fake Redux: no action came")
    log = "jev mode=live\\nS pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\\nact pass=4500 buttons=UP hold=6\\n"
    if os.environ["VARIANT"] not in ("join", "settle"):
        log += "end pass=4506 errors=0 midpass=0 reason=end_pass stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\\n"
    Path(os.environ["MML_JEV_LOG"]).write_text(log)
    Path(os.environ["MML_SMOKE_RESULT"]).write_text("jev-probe ok\\n")
''')


def _run_driver(tmp_path, variant, on_line=None, case=""):
    """CASE: for a test with parameters; its cases may run at the same time, so each has folders of its own."""
    drv = tmp_path / "driver.py"
    drv.write_text("CHILD = " + repr(CHILD) + "\n" + DRIVER)
    out, scratch = f"build/pc/jev/test-sig-{variant}{case}", jev_play.ROOT / "build" / "pc" / f"jev-work-{variant}{case}"
    subprocess.run(["rm", "-rf", str(jev_play.ROOT / out), str(scratch)], check=True)
    p = subprocess.Popen([sys.executable, "-I", str(drv), str(jev_play.ROOT), variant, out, str(tmp_path)], stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, text=True)
    lines = []
    try:
        for line in p.stdout:
            lines.append(line)
            if on_line:
                on_line(p, line)
        p.wait(ready_clock.GUARD)
        err = p.stderr.read()
    finally:
        if p.poll() is None:
            p.kill()
    return p.returncode, "".join(lines), err, jev_play.ROOT / out, scratch


def _signal_on(marker, late):
    sent = []

    def on_line(p, line):
        if marker in line and not sent:
            time.sleep(late)
            p.send_signal(signal.SIGTERM)
            sent.append(1)
    return on_line


@pytest.mark.parametrize("late", [0, 5])
def test_sigterm_during_the_join_runs_the_whole_cleanup_and_exits_143(tmp_path, late):
    """The r2 reproduction: real smoke.run_group, a real child standing in for Redux, the player thread blocked in a decision; SIGTERM
    arrives while run_probe joins that thread (it says so from inside the join, which then lasts until the signal is there). The process
    must finish the cleanup (logs, partial script, result) and exit 143, not -15."""
    rc, out, err, base, scratch = _run_driver(tmp_path, "join", _signal_on("JOINING", late), case=f"-{late}")
    assert rc == 143, (rc, out, err)
    assert "RC 143" in out and "INCOMPLETE press script" in out
    assert (base / "script.txt").read_text().startswith("# INCOMPLETE") and "pass:4500 UP,6" in (base / "script.txt").read_text()
    assert json.loads((base / "result.json").read_text())["complete"] is False
    assert "act pass=4500" in (base / "probe.log").read_text() and (base / "redux.log").is_file()
    assert not scratch.exists() or not list(scratch.iterdir())                  # the scratch directory went after the publication


def test_sigterm_during_the_cancellation_keeps_the_unknown_outcome_in_the_log_and_the_result(tmp_path):
    """The r3 reproduction through `jev_play.main`, the real client and a real RequestLog (HTTP mocked, no key): a real SIGTERM arrives during
    `Budget.cancel`, the worker's exchange ends as a timeout and it is slow to settle (0.5 s). Shutdown must wait for the settlement and the
    outcome record: `requests.jsonl` holds the request and its outcome, `result.json` the 65,536-token reservation of the unknown outcome."""
    rc, out, err, base, scratch = _run_driver(tmp_path, "settle")
    assert rc == 143, (rc, out, err)
    recs = [json.loads(l) for l in (base / "requests.jsonl").read_text().splitlines()]
    assert [(r["event"], r.get("result")) for r in recs] == [("request", None), ("outcome", "timeout")], recs
    res = json.loads((base / "result.json").read_text())
    assert res["complete"] is False
    assert "0 input tokens reported + 65536 reserved for 1 attempts without usage = $0.0028" in res["budget"], res["budget"]
    assert "act pass=4500" in (base / "probe.log").read_text() and (base / "script.txt").is_file()


def test_a_successful_answer_is_pending_until_it_is_settled_and_logged():
    """The send counter covers the answer's own settlement and outcome record: a shutdown that starts while they are under way waits."""
    logged = []
    b = jc.Budget()

    def log(rec):
        if rec["event"] == "outcome":
            step.hold()
        logged.append(rec["event"])
    c = jc.JevClient(KEY, b, transport=Transport(reply("forward")), log=log)
    t = threading.Thread(target=lambda: c.choose({}, "i", OPTIONS), daemon=True)
    with ready_clock.held_step("the outcome record during the shutdown") as step:
        t.start()
        step.wait_reached()
        assert b.cancel(wait=0.2) is False and logged == ["request"]     # the outcome record is still being written
    ready_clock.join(t, "the player whose outcome record was held")
    assert b.cancel(wait=ready_clock.GUARD) is True and logged == ["request", "outcome"] and b.confirmed == 700 and b.inflight == 0


@pytest.mark.parametrize("n, complete", [(1, False), (3, True)])
def test_sigterm_during_a_publication_is_held_until_the_artifacts_are_out(tmp_path, n, complete):
    """A SIGTERM sent to itself inside the n-th publication (1 = probe.log in run_probe's cleanup; 3 = script.txt after a finished run):
    nothing is cut short, every artifact lands, the exit status is the signal's."""
    rc, out, err, base, scratch = _run_driver(tmp_path, f"pub_{n}")
    assert rc == 143, (rc, out, err)
    assert "act pass=4500" in (base / "probe.log").read_text(), err    # the fake Redux had its action; its guard ran out otherwise
    assert (base / "script.txt").is_file()
    assert json.loads((base / "result.json").read_text())["complete"] is complete
    assert not scratch.exists() or not list(scratch.iterdir())


# --- finding 4: the collected logs are published on the signal and join-failure paths ---------------------------------------

def _probe_run_group(raises, *, swap=None, victim=None):
    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        Path(log).write_text("redux line 1\nredux line 2\n")
        Path(env["MML_JEV_LOG"]).write_text("jev mode=replay\nS pass=1 cd=0 stage=0 win=19 x=1 y=0 z=2 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        if swap is not None:
            swap.unlink()
            swap.symlink_to(victim)
        raise raises
    return run_group


# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its four parameter cases write build/pc/jev/test-sig-logs, its tee and jev-work-test-sig-logs, so the cases share
# one xdist_group and run on one worker, one after another, as they did serially.
@pytest.mark.xdist_group("jev_play_test_sig_logs")
@pytest.mark.parametrize("swapped", [None, "probe", "redux", "tee"])
def test_a_signal_publishes_the_collected_logs_before_the_scratch_directory_goes(monkeypatch, tmp_path, swapped):
    out = Path("build/pc/jev/test-sig-logs")
    tee = Path("build/pc/jev/test-sig-logs-tee/redux.tee")
    root = jev_run.ROOT
    victim = tmp_path / "victim"
    victim.write_text("precious")
    for d in (out, tee.parent):
        (root / d).mkdir(parents=True, exist_ok=True)
    targets = {"probe": root / out / "probe.log", "redux": root / out / "redux.log", "tee": root / tee}
    for t in targets.values():
        t.unlink(missing_ok=True)
        t.write_text("old")
    swap = targets.get(swapped)
    scratch = root / "build" / "pc" / "jev-work-test-sig-logs"
    monkeypatch.setattr(jev_run, "SCRATCH_PARENT", scratch)
    kw = fake_redux(monkeypatch, tmp_path, _probe_run_group(smoke.Terminated(15), swap=swap, victim=victim))
    got = []
    with pytest.raises(smoke.Terminated) as e:                     # the signal outcome is what propagates, a refusal changes nothing
        jev_run.run_probe("replay", [], out, end_pass=5, log=tee, on_log=got.append, **kw)
    assert e.value.signum == 15 and victim.read_text() == "precious"
    for name, t in targets.items():
        if name == swapped:
            assert t.is_symlink()                                  # refused: the link stays, nothing was written through it
        else:
            assert not t.is_symlink() and t.read_text() != "old", name
    if swapped != "probe":
        assert "S pass=1" in targets["probe"].read_text() and "S pass=1" in got[0]
    if swapped != "redux":
        assert targets["redux"].read_text() == "redux line 1\nredux line 2\n"
    if swapped != "tee":
        assert targets["tee"].read_text() == "redux line 1\nredux line 2\n"
    assert not scratch.exists() or not list(scratch.iterdir())
    for t in targets.values():
        t.unlink(missing_ok=True)


def test_a_signal_during_a_publication_that_the_destination_refuses_still_publishes_the_other_logs(monkeypatch, tmp_path):
    """The two events together: the normal publication's first destination (probe.log) is swapped for a link and a real SIGTERM arrives
    inside that publication. The refusal ends the strict call; the cleanup still publishes redux.log and the --log copy, then the signal's
    status propagates."""
    out = Path("build/pc/jev/test-sig-pub-link")
    tee = Path("build/pc/jev/test-sig-pub-link-tee/redux.tee")
    root = jev_run.ROOT
    victim = tmp_path / "victim"
    victim.write_text("precious")
    for d in (out, tee.parent):
        (root / d).mkdir(parents=True, exist_ok=True)
    probe, redux_log = root / out / "probe.log", root / out / "redux.log"
    for t in (probe, redux_log, root / tee):
        t.unlink(missing_ok=True)
    scratch = root / "build" / "pc" / "jev-work-test-sig-pub-link"
    monkeypatch.setattr(jev_run, "SCRATCH_PARENT", scratch)

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        Path(log).write_text("redux line 1\nredux line 2\n")
        Path(env["MML_JEV_LOG"]).write_text("jev mode=replay\nS pass=1 cd=0 stage=0 win=19 x=1 y=0 z=2 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        return FakeRun()
    kw = fake_redux(monkeypatch, tmp_path, run_group)
    real, calls = buildpath.publish_confined, []

    def publish(dest, text, what, **k):
        calls.append(what)
        if what == "the probe log" and len(calls) == 1:
            probe.symlink_to(victim)
            os.kill(os.getpid(), signal.SIGTERM)
            time.sleep(0.2)                                    # the guard records it; the publication goes on and is refused
        return real(dest, text, what, **k)
    monkeypatch.setattr(buildpath, "publish_confined", publish)
    with pytest.raises(smoke.Terminated) as e:
        jev_run.run_probe("replay", [], out, end_pass=5, log=tee, **kw)
    assert e.value.signum == 15 and victim.read_text() == "precious" and probe.is_symlink()
    assert redux_log.read_text() == "redux line\n"                # r.tail of the finished run
    assert (root / tee).read_text() == "redux line 1\nredux line 2\n"
    assert not scratch.exists() or not list(scratch.iterdir())
    for t in (probe, redux_log, root / tee):
        t.unlink(missing_ok=True)


def test_a_join_that_times_out_still_publishes_the_logs_and_raises_its_own_error(monkeypatch, tmp_path):
    out = Path(f"build/pc/jev/test-join-logs-{tmp_path.name}")          # its late control may run at the same time

    def decide(s):
        step.hold()
        return "A UP 6"

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        Path(log).write_text("redux says hi\n")
        Path(env["MML_JEV_LOG"]).write_text("jev mode=live\nact pass=4500 buttons=UP hold=6\n")
        Path(env["MML_SMOKE_RESULT"]).write_text("")
        fd = os.open(env["MML_JEV_STATE_FIFO"], os.O_WRONLY | os.O_NONBLOCK)
        os.write(fd, b"S pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        os.close(fd)
        step.wait_reached()                           # Redux ends while the player thread is in its decision
        return FakeRun()

    kw = fake_redux(monkeypatch, tmp_path, run_group)
    players = own_pipes(monkeypatch)
    with ready_clock.held_step("the decision while its join times out") as step:
        with pytest.raises(jev_run.RunFailed, match="did not stop in time"):
            jev_run.run_probe("live", [], out, end_pass=9000, decide=decide, join_s=0.3, **kw)
    ready_clock.join(players.pop(), "the player whose decision was held")
    assert "act pass=4500" in (jev_run.ROOT / out / "probe.log").read_text()
    assert (jev_run.ROOT / out / "redux.log").read_text() == "redux line\n"


def test_the_late_answer_of_a_held_player_does_not_reach_a_file_that_took_its_pipes_number(tmp_path):
    state_r, state_w = os.pipe()
    action_r, action_w = os.pipe()

    def decide(s):
        step.hold()
        return "A UP 6"

    stop = threading.Event()
    player = OwnPipes(state_r, action_w, decide, stop)
    with open(tmp_path / "other", "wb") as other, ready_clock.held_step("the decision while its pipes are closed") as step:
        player.start()
        os.write(state_w, b"S pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        step.wait_reached()
        stop.set()
        os.close(state_r)                                      # what run_probe does at its end
        os.close(action_w)
        took = fcntl.fcntl(other, fcntl.F_DUPFD_CLOEXEC, action_w)
        assert took == action_w                                # the file has the number of the closed pipe
        step.release()
        ready_clock.join(player, "the player whose decision was held")
        os.close(took)
    assert (tmp_path / "other").read_bytes() == b"" and player.error is None
    assert os.read(action_r, 100) == b"A UP 6\n"               # it did answer, on its own pipe
    os.close(action_r)
    os.close(state_w)


# the tests above that hold a step, each with the name of its step: a test that is later than the guard fails in the guard's words
HELD_TESTS = [
    (test_the_player_thread_is_stopped_before_run_probe_returns, "the decision while run_probe joins its thread"),
    (test_a_worker_stuck_in_the_name_lookup_sends_nothing_after_the_deadline, "the name lookup past the deadline"),
    (test_shutdown_waits_for_a_send_that_started_and_no_send_starts_after_it, "the send during the shutdown"),
    (test_a_successful_answer_is_pending_until_it_is_settled_and_logged, "the outcome record during the shutdown"),
    (test_a_join_that_times_out_still_publishes_the_logs_and_raises_its_own_error, "the decision while its join times out"),
    (test_the_late_answer_of_a_held_player_does_not_reach_a_file_that_took_its_pipes_number, "the decision while its pipes are closed"),
]


@pytest.mark.parametrize("test, name", HELD_TESTS, ids=[t.__name__ for t, _ in HELD_TESTS])
def test_a_late_test_of_a_held_step_fails_in_the_guards_words_and_the_step_stays_held(monkeypatch, tmp_path, test, name):
    """The control: the test comes back 5 s after the thread is in the step, and the guard is 0.3 s from there."""
    real, seen = ready_clock.HeldStep.wait_reached, []

    def late(step):
        real(step)
        step.guard = 0.3
        signal.setitimer(signal.ITIMER_REAL, step.guard)
        try:
            time.sleep(5)
        finally:
            seen.append((step.error is not None, step.left))
    monkeypatch.setattr(ready_clock.HeldStep, "wait_reached", late)
    args = {"monkeypatch": monkeypatch, "tmp_path": tmp_path}
    with pytest.raises(AssertionError) as e:
        test(**{k: args[k] for k in inspect.signature(test).parameters})
    assert str(e.value) == f"the test did not end the held step within 0.3 s: {name}"
    assert seen == [(True, False)]                                      # the guard spoke, and the step had not ended


def test_play_after_a_signal_leaves_the_probe_log_with_the_partial_script(monkeypatch, tmp_path, capsys):
    out = "build/pc/jev/test-sig-play"
    monkeypatch.setattr(jev_run, "SCRATCH_PARENT", jev_run.ROOT / "build" / "pc" / "jev-work-test-sig-play")
    kw = fake_redux(monkeypatch, tmp_path, _probe_run_group(smoke.Terminated(15)))
    rc = jev_play.main(["play", "--dry-run", "--out", out, "--check-replay", "0", "--preamble", "none", "--redux", str(kw["redux"]),
                        "--cue", str(kw["cue"]), "--elf", str(kw["elf"]), "--exe", str(kw["exe"])])
    base = jev_play.ROOT / out
    assert rc == 143
    assert "S pass=1" in (base / "probe.log").read_text() and (base / "script.txt").is_file() and (base / "result.json").is_file()


# --- navigation (m7-jevnav r1): controls, walls, the unexplored direction, the turn limit and the code's walk --------------------

def _buttons():
    return {v[0]: k for k, v in ja.OPTIONS.items()}


def _sim(decider, steps, box=(2593, 4063, -11743, -1), start=(2822, -4833, 0), speed=160, turn=300, noslide=False, watch=None):
    """A flat model of the first corridor with the measured controls (docs/emulator.md, "The first corridor (m7-jevnav)"): the d-pad
    translates 160 units a 6-pass step along or across the facing, L1 / R1 turn by `turn` units and the box is the walls. Returns the agent
    and the reply that ended the run (None if it ran `steps` steps). `noslide`: a move that would leave the box in either component stands
    still (the game does not slide along a wall: the retained nav-f2 sidestep into the side wall); `watch(agent, request_state)` sees every
    request state."""
    import math
    a = ja.Agent(decider)
    x, z, yaw = start
    p = 4500
    names = _buttons()
    for _ in range(steps):
        s = state(p, x=x, z=z, yaw=yaw)
        if watch is not None:
            watch(a, a.request_state(s))
        r = a.decide(s)
        if r.startswith("Q"):
            return a, r
        _, buttons, hold = r.split()
        act = names[buttons]
        p += int(hold)
        if act in ja.TRANSLATIONS:
            vx, vz = ja.world_dir(act, yaw)
            n = math.hypot(vx, vz)
            nx, nz = round(x + speed * vx / n), round(z + speed * vz / n)
            if noslide and not (box[0] <= nx <= box[1] and box[2] <= nz <= box[3]):
                nx, nz = x, z
            x = min(box[1], max(box[0], nx))
            z = min(box[3], max(box[2], nz))
        elif act in ja.TURNS:
            yaw = (yaw + (-turn if act == "turn_left" else turn)) % 4096
    return a, None


def test_the_options_follow_the_measured_controls():
    # the d-pad strafes, L1 / R1 turn (the first four real runs had these the other way round: `left` was called "turn or move left" and
    # L1 "sidestep left"); each button belongs to exactly one option
    assert ja.OPTIONS["sidestep_left"][0] == "LEFT" and ja.OPTIONS["sidestep_right"][0] == "RIGHT"
    assert ja.OPTIONS["turn_left"][0] == "L1" and ja.OPTIONS["turn_right"][0] == "R1"
    assert len(_buttons()) == len(ja.OPTIONS)
    assert "left" not in ja.OPTIONS and "right" not in ja.OPTIONS
    assert set(ja.MOVES) <= set(ja.OPTIONS) and set(ja.ESCAPE) <= set(ja.OPTIONS) and set(ja.WINDOW_ESCAPE) <= set(ja.OPTIONS)
    for turn in ja.TURNS:
        assert "does not move" in ja.OPTIONS[turn][2]


def test_the_facing_vectors_match_the_measured_walks():
    # yaw 0 walks toward -z, its left is +x; yaw 1408 walked (-160, +107) per step, yaw 2001 sidestepped left by (-160, -12)
    import math
    assert ja.world_dir("forward", 0) == pytest.approx((0, -1), abs=1e-9) and ja.world_dir("sidestep_left", 0) == pytest.approx((1, 0), abs=1e-9)
    fx, fz = ja.world_dir("forward", 1408)
    assert fx < 0 < fz and fz / -fx == pytest.approx(107 / 160, abs=0.02)
    lx, lz = ja.world_dir("sidestep_left", 2001)
    assert lx < 0 and lz < 0 and lz / lx == pytest.approx(12 / 160, abs=0.02)
    assert ja.dominant(*ja.world_dir("forward", 1024)) == "x_minus" and ja.dominant(*ja.world_dir("forward", 2048)) == "z_plus"
    assert math.isclose(sum(c * c for c in ja.world_dir("forward", 777)), 1.0)


@pytest.mark.parametrize("yaw,direction,sector,move", [
    (0, "z_minus", "ahead", "forward"), (0, "z_plus", "behind", "back"), (0, "x_plus", "left", "sidestep_left"),
    (0, "x_minus", "right", "sidestep_right"), (1024, "x_minus", "ahead", "forward"), (1024, "z_minus", "left", "sidestep_left"),
    (2048, "x_plus", "right", "sidestep_right"), (512, "z_minus", "ahead_left", "forward"), (3584, "z_minus", "ahead_right", "forward")])
def test_a_compass_direction_in_the_players_frame(yaw, direction, sector, move):
    assert ja.sector_of(direction, yaw) == sector and ja.pure_move_toward(direction, yaw) == move


def _walk(a, steps, **kw):
    """Feed positions as if the agent had asked for `forward`; returns the last request state."""
    for i, (x, z) in enumerate(steps):
        a.decide(state(1 + 6 * i, x=x, z=z, **kw))
    return a


def test_a_wall_is_two_failed_walks_and_a_walk_through_it_clears_it():
    a = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 20))
    a.decide(state(1, x=100, z=0))
    assert a.walls == 0 and a.request_state(state(7, x=100, z=0))["what_each_move_leads_to"]["sidestep_left"] == "unvisited"
    a.decide(state(7, x=100, z=0))                          # one failed walk: not yet a wall
    assert a.walls == 0 and a.effects["sidestep_left"] == "blocked"
    a.decide(state(13, x=100, z=0))                         # the second one
    rs = a.request_state(state(19, x=100, z=0))
    assert a.walls == 1 and rs["what_each_move_leads_to"]["sidestep_left"] == "wall"
    # the cell on the other side sees the same wall
    assert a.is_wall((0, 0), "x_plus") and a.is_wall((1, 0), "x_minus") is False or a.is_wall((1, 0), "x_minus")
    # a walk that did go that way takes the count away
    a.decide(state(19, x=100 + 160, z=0))
    assert a.blocked[((0, 0), "x_plus")] == 0


def test_a_failed_walk_while_knocked_down_or_in_a_window_is_not_a_wall():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 20))
    a.decide(state(1))
    for i in range(1, 6):
        a.decide(state(1 + 6 * i, stun=1))                  # the game takes no pad input while knocked down
    assert a.walls == 0
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 20))
    a.decide(state(1, msg=1))
    for i in range(1, 6):
        a.decide(state(1 + 6 * i, msg=1))
    assert a.walls == 0


# the retained live run nav-f2 (build/pc/jev/nav-f2/probe.log; numbers only, hp 34 throughout so that no hit starts the code's fire): (pass, x, z, yaw, hp, stun, the action the agent took there)
NAV_F2 = [
    (5574, 2624, -11316, 0, 34, 1, "back"),            # the crossing (5, -23) -> (5, -22), z_plus, at 5574 -> 5580 (a knock-down slide)
    (5580, 2624, -11220, 0, 34, 0, "wait"),
    (5766, 2593, -11743, 2627, 34, 1, "lock_on_attack"),       # the dead end, against the left wall x=2593
    (5772, 2593, -11743, 2627, 34, 1, "sidestep_left"),
    (5778, 2593, -11743, 2627, 34, 0, "sidestep_left"),         # 5778 -> 5790: two sidesteps whose vector (-0.62, +0.78) nothing came of
    (5784, 2593, -11743, 2627, 34, 0, "sidestep_left"),
    (5790, 2593, -11743, 2627, 34, 0, "forward"),
    (5796, 2593, -11743, 2627, 34, 0, "forward"),
    (5802, 2742, -11622, 2627, 34, 0, "forward"),               # the forward (+0.78, +0.63) walks
]


def _nav_f2_agent(upto):
    """The agent after the retained states up to the pass `upto`, on a corridor map of one cell column (x cell 5, z cells -23..-21 visited,
    -20 not) so that the only way to an unvisited cell leads out of (5, -23) over the edge z_plus."""
    a = ja.Agent(ja.ScriptedDecider([(act, 1.0) for *_, act in NAV_F2]))
    for k in (-23, -22, -21):
        a.visited[(5, k)] = 1
        a.blocked[((5, k), "x_minus")] = a.blocked[((5, k), "x_plus")] = ja.WALL_AFTER
    a.blocked[((5, -23), "z_minus")] = ja.WALL_AFTER
    for p, x, z, yaw, hp, stun, act in NAV_F2:
        if p > upto:
            break
        r = a.decide(state(p, x=x, z=z, yaw=yaw, hp=hp, stun=stun))
        assert not r.startswith("Q"), r
    return a


def test_nav_f2_two_failed_oblique_sidesteps_do_not_wall_off_the_corridor_behind_the_dead_end():
    a = _nav_f2_agent(5790)                                # the state after both failures (5784 -> 5790 is the second)
    here = (5, -23)
    assert a.effects["sidestep_left"] == "blocked" and a.oblique[(here, "z_plus")] == 2 and a.blocked[(here, "z_plus")] == 0
    assert (here, "z_plus") in a.crossed and not a.is_wall(here, "z_plus") and not a.is_wall((5, -22), "z_minus")
    s = state(5790, x=2593, z=-11743, yaw=2627, hp=34)
    assert a.frontier(s) == ("z_plus", 3)                  # the walk out is still searchable: three cells to the unvisited one
    rs = a.request_state(s)
    assert rs["unexplored_is"] != ja.NOWHERE and rs["unexplored_cells_away"] == 3
    assert rs["what_each_move_leads_to"]["sidestep_left"] == "blocked_from_here"       # told apart from a wall: it failed from here, at this heading
    assert a.walls == 7 and a.nowhere_steps == 0           # the seven edges the map was given, none made by the failures
    a = _nav_f2_agent(5802)                                # and the forward that walked
    assert a.nowhere_steps == 0 and a.fight_episodes == 0 and a.align_turns == 0


@pytest.mark.parametrize("start", [(2822, -4833, 0), (2593, -11743, 2627), (4063, -1, 1100), (3000, -8000, 2627), (3473, -4167, 3793)])
@pytest.mark.parametrize("decider", [ja.FrontierDecider, ja.TutorialDecider])
def test_an_independent_no_slide_collision_model_never_reports_nowhere_reachable_or_fights_while_cells_remain(start, decider):
    # the corridor box is 3 x 23 = 69 cells, every one reachable. The model does not slide: a move with a component into a wall stands
    # still (the nav-f2 dead end), starts include that corner with that heading. The old wall rule, fed this, walled off the way back.
    seen = []

    def watch(a, rs):
        if rs["unexplored_is"] == ja.NOWHERE:
            seen.append((len(a.visited), a.fight_steps))

    a, r = _sim(decider(), 900, start=start, noslide=True, watch=watch)
    assert r is None
    assert all(n == 69 for n, _ in seen), seen[:3]          # nowhere_reachable only once the whole box has been visited
    if len(a.visited) < 69:
        assert a.fight_steps == 0 and a.fight_episodes == 0 and a.nowhere_steps == 0
    assert a.walls == sum(1 for k, v in a.blocked.items() if v >= ja.WALL_AFTER and k not in a.crossed)
    for (cell, d), v in a.blocked.items():                  # every wall the agent found is a true edge of the box: its other side is outside
        if v >= ja.WALL_AFTER and (cell, d) not in a.crossed:
            nx, nz = cell[0] + ja.COMPASS4[d][0], cell[1] + ja.COMPASS4[d][1]
            assert not (5 <= nx <= 7 and -23 <= nz <= -1), (cell, d, v)


# the r2 review's states (m7-jevnav r3): the player stands flush against the side wall x = 4063 of the corridor at (4063, -7551) with yaw 4093 (3 units
# off -z: `forward` is (+0.0046, -0.99999)); the model does not slide, so the 0.0046 into the side wall stops the whole move although (7, -16) is open
SIDE_WALL_STATE = dict(x=4063, z=-7551, yaw=4093)


def test_a_nearly_cardinal_failure_beside_a_side_wall_is_no_wall_but_a_cardinal_or_a_confirming_one_is():
    key = ((7, -15), "z_minus")
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 40))
    for i in range(4):                                     # the three stationary failures of the review (passes 4902 4908 4914), and one more
        a.decide(state(4896 + 6 * i, **SIDE_WALL_STATE))
    assert a.pending[key][0] == 3 and a.blocked[key] == 0 and not a.is_wall(*key) and a.walls == 0
    assert not ja.Agent.conclusive(a.pending[key]) and 0.001 < 0.0046 / 0.99999 < 0.02       # inside the old EXACT_TAN, the old wall
    # the same spot, the heading a turn on the spot later (minor component on the other side): one of the two cannot be the side wall
    a.decide(state(4930, x=4063, z=-7551, yaw=(4093 + 300) % 4096))
    a.decide(state(4936, x=4063, z=-7551, yaw=(4093 + 300) % 4096))
    assert ja.Agent.conclusive(a.pending[key]) and a.is_wall(*key)
    # a heading exactly on the axis has no minor component to blame
    b = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 40))
    for i in range(3):
        b.decide(state(1 + 6 * i, x=4063, z=-7551, yaw=0))
    assert b.is_wall(*key) and b.pending[key][2]
    # opposite sides from different places prove nothing: a passage with a wall on each side can fail both ways
    c = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 40))
    for i in range(2):
        c.decide(state(1 + 6 * i, x=4063, z=-7551, yaw=4093))
    for i in range(2, 4):
        c.decide(state(1 + 6 * i, x=3600, z=-7551, yaw=300))
    assert not c.is_wall(*key) and not ja.Agent.conclusive(c.pending[key])


def test_opposite_sign_failures_interleaved_between_unsampled_positions_are_no_confirmation():
    # the r3 review: `forward` at yaw 4093 (+0.0046 minor) at lateral 3100 and 3300, then yaw 3 (the other side) at 3200: the nearest opposite pair is
    # 100 units apart (> SAME_SPOT), whatever lies between the two failures of one sign
    key = ((6, -15), "z_minus")
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)]))
    for yaw, lat in ((4093, 3100), (4093, 3300), (3, 3200)):
        wx, wz = ja.world_dir("forward", yaw)
        a.failure(key, wx, wz, lat)
    assert a.pending[key][0] == 3 and not ja.Agent.conclusive(a.pending[key]) and not a.is_wall(*key) and a.blocked[key] == 0
    assert a.pending[key][1] == {True: [3100, 3300], False: [3200]}
    # an observed pair within SAME_SPOT is the confirmation, wherever the other failures were
    wx, wz = ja.world_dir("forward", 3)
    a.failure(key, wx, wz, 3300 - ja.SAME_SPOT)
    assert ja.Agent.conclusive(a.pending[key]) and a.is_wall(*key)
    # the kept positions are bounded
    b = ja.Agent(ja.ScriptedDecider([("wait", 1.0)]))
    wx, wz = ja.world_dir("forward", 4093)
    for lat in range(0, 100 * 50, 100):
        b.failure(key, wx, wz, lat)
    assert len(b.pending[key][1][True]) == ja.SPOTS_MAX and not b.is_wall(*key)


def test_the_walk_confirms_a_nearly_cardinal_failure_with_a_turn_past_the_axis():
    # the corridor cell (7, -15) with its sides walled, the way on at z_minus; two failed `forward` from the side-wall state
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 400))
    cell, key = (7, -15), ((7, -15), "z_minus")
    a.visited[cell] = 1
    a.blocked[(cell, "x_minus")] = a.blocked[(cell, "x_plus")] = a.blocked[(cell, "z_plus")] = ja.WALL_AFTER
    s = state(1, **SIDE_WALL_STATE)
    a.observe(s)
    vx, vz = ja.world_dir("forward", s["yaw"])
    for _ in range(2):
        a.failure(key, vx, vz, s["x"])
    assert a.blocked[key] == 0 and a.frontier(s) == ("z_minus", 1)
    turn = a.walk_action(s)                                # asks for the other side of the minor component, not the same press again
    assert turn in ("turn_left", "turn_right") and a.align_episodes[key] == 1
    yaw = (s["yaw"] + (-300 if turn == "turn_left" else 300)) % 4096
    s2 = state(7, x=s["x"], z=s["z"], yaw=yaw)
    assert a.walk_action(s2) == "forward"                  # the turn overshot the window: the heading is tried, whatever its angle
    wx, wz = ja.world_dir("forward", yaw)
    assert (wx > 0) != (vx > 0)                            # the minor component is on the other side
    a.failure(key, wx, wz, s["x"])                         # and its failure, from the same place, is the confirmation
    assert a.is_wall(*key)


def test_the_corridor_walker_from_the_side_wall_start_finds_no_false_wall_and_still_records_walls():
    # the r2 review's start (3473, -4167, 3793): the old rule walled ((7, -15), z_minus). Every wall found is an edge of the box (its other side is
    # outside), true edges keep being recorded and the walk covers most of the box in 5,000 steps (58 of 69 cells and 32 true edges today: the
    # frontier decider stalls on an edge whose failures stay one-sided; r2 reached 69 here only through the false wall)
    a, r = _sim(ja.FrontierDecider(), 5000, start=(3473, -4167, 3793), noslide=True)
    assert r is None and len(a.visited) >= 50
    found = {k for k, v in a.blocked.items() if v >= ja.WALL_AFTER and k not in a.crossed}
    assert not any(5 <= c[0] + ja.COMPASS4[d][0] <= 7 and -23 <= c[1] + ja.COMPASS4[d][1] <= -1 for c, d in found)
    assert a.walls == len(found) >= 25


@pytest.mark.parametrize("start", [(2822, -4833, 0), (4063, -1, 1100), (3473, -4167, 3793)])
def test_a_sliding_collision_model_finds_no_false_wall_either(start):
    # the live 4506 dry run showed that a shallow move into a wall slides along it (noslide=False clamps each component on its own)
    a, r = _sim(ja.FrontierDecider(), 2500, start=start, noslide=False)
    assert r is None
    for (cell, d), v in a.blocked.items():
        if v >= ja.WALL_AFTER and (cell, d) not in a.crossed:
            nx, nz = cell[0] + ja.COMPASS4[d][0], cell[1] + ja.COMPASS4[d][1]
            assert not (5 <= nx <= 7 and -23 <= nz <= -1), (cell, d, v)
    assert len(a.visited) >= 30


def test_a_move_that_slides_along_a_wall_counts_against_the_edge_it_pointed_at_but_a_carry_does_not():
    # the live run: `sidestep_left` at yaw 1865 from (2593, -11200) is (-0.96, -0.28): x stays on the wall, z moves 44
    key = ((5, -22), "x_minus")
    a = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 20))
    for i, z in enumerate((-11200, -11244, -11288, -11332)):
        a.decide(state(1 + 6 * i, x=2593, z=z, yaw=1865))
    assert a.pending[key][2] and a.blocked[key] >= ja.WALL_AFTER and a.is_wall(*key)
    # a displacement along the other axis that is no slide: the wrong way, or much more than a step (a knock-down carries the player)
    for dz in (+44, -700):
        b = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 20))
        for i in range(4):
            b.decide(state(1 + 6 * i, x=2593, z=-11200 + (dz if i % 2 else 0), yaw=1865))
        assert b.blocked[key] == 0 and not b.is_wall(*key)
    # a move along the edge's axis is a walk through it, not a slide
    c = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 20))
    for i in range(3):
        c.decide(state(1 + 6 * i, x=2593 - 150 * i, z=-11200 - 44 * i, yaw=1865))
    assert c.blocked[key] == 0


def test_a_carry_backwards_along_the_axis_is_no_slide():
    # the r3 review: `sidestep_left` at yaw 1865 is (-0.96, -0.28); a player carried (+100, -44) each step moves 100 units AGAINST the edge x_minus
    # while its lateral component matches the command. The measured slide (dx=0, dz=-44) stays one.
    key = ((0, 0), "x_minus")
    a = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 20))
    for i in range(3):
        a.decide(state(1 + 6 * i, x=100 + 100 * i, z=300 - 44 * i, yaw=1865))
    assert a.blocked[key] == 0 and not a.is_wall(*key) and a.walls == 0 and key not in a.pending
    assert not ja.Agent.slid(-0.96, -0.28, +100, -44, -1, 0) and not ja.Agent.slid(-0.96, -0.28, +10000, -44, -1, 0)
    assert ja.Agent.slid(-0.96, -0.28, 0, -44, -1, 0) and ja.Agent.slid(-0.96, -0.28, -10, -44, -1, 0)     # no movement along the axis: a slide
    b = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 20))
    for i in range(3):                                     # a large carry, dx=10000 each step
        b.decide(state(1 + 6 * i, x=100 + 10000 * i, z=300 - 44 * i, yaw=1865))
    assert b.blocked[key] == 0 and not b.is_wall(*key) and key not in b.pending


def test_the_escape_override_first_turns_past_the_axis_for_an_edge_with_one_sided_failures():
    # nearly cardinal `sidestep_left` into a wall that cannot be told from a side wall: after ESCAPE_AFTER blocked presses the escape sequence would
    # take the player away for ever, so the walk's turn comes first
    a = ja.Agent(ja.ScriptedDecider([("sidestep_left", 1.0)] * 40))
    for d in ("x_minus", "x_plus", "z_plus"):              # the way on is z_minus, which is the player's left at this yaw
        a.blocked[((7, -15), d)] = ja.WALL_AFTER
    rules = []
    for i in range(ja.ESCAPE_AFTER + 3):
        a.decide(state(1 + 6 * i, x=4063, z=-7551, yaw=1021))
        rules.append(a.code_rule)
    assert "confirm" in rules and a.align_turns >= 1


def test_an_aligned_failure_is_a_wall_unless_the_edge_was_crossed_and_a_crossing_clears_it():
    # yaw 0: forward is -z, back is +z, exactly along the cell edge's axis (aligned)
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 20))
    for i in range(3):
        a.decide(state(1 + 6 * i, x=100, z=100))
    assert a.blocked[((0, 0), "z_minus")] == 2 and a.is_wall((0, 0), "z_minus") and a.is_wall((0, -1), "z_plus")
    a.decide(state(25, x=100, z=-ja.CELL + 100))           # the player is carried over the edge (a slide): the wall is gone
    assert ((0, 0), "z_minus") in a.crossed and not a.is_wall((0, 0), "z_minus") and not a.is_wall((0, -1), "z_plus")
    # an observed crossing is kept: later aligned failures at the same edge count but no longer make it a wall
    c = ja.Agent(ja.ScriptedDecider([("back", 1.0)] * 30))
    c.decide(state(1, x=100, z=-100))
    c.decide(state(7, x=100, z=100))                       # (0, -1) -> (0, 0) by `back`
    assert ((0, 0), "z_minus") in c.crossed and ((0, -1), "z_plus") in c.crossed
    for i in range(4):
        c.decide(state(13 + 6 * i, x=100, z=ja.CELL - 50))     # in (0, 0) near its +z edge, `back` moves nothing, aligned: failures at the far edge
    assert c.blocked[((0, 0), "z_plus")] >= ja.WALL_AFTER and c.is_wall((0, 0), "z_plus")      # an edge that was never crossed: a wall
    assert not c.is_wall((0, 0), "z_minus") and not c.is_wall((0, -1), "z_plus")                # the crossed one is not
    d = ja.Agent(ja.ScriptedDecider([("back", 1.0)] * 30))
    d.decide(state(1, x=100, z=ja.CELL - 50))
    d.decide(state(7, x=100, z=ja.CELL + 50))              # (0, 0) -> (0, 1) by `back`: z_plus crossed
    for i in range(4):
        d.decide(state(13 + 6 * i, x=100, z=ja.CELL + 50))    # `back` at the same spot, aligned, nothing moves (an enemy in the way)
    assert d.blocked[((0, 1), "z_plus")] >= ja.WALL_AFTER and d.is_wall((0, 1), "z_plus")
    assert not d.is_wall((0, 0), "z_plus") and ((0, 0), "z_plus") in d.crossed


def test_the_walk_lines_an_oblique_blocked_move_up_with_a_turn_then_tries_it_and_the_turns_are_bounded():
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 400))
    cell = (0, 0)
    for k in (0, 1):
        a.visited[(0, k)] = 1
    for k in (0, 1):                                       # a corridor along z: walls on both x sides, closed at (0, 1)'s +z end; (0, -1) is the way on
        a.blocked[((0, k), "x_minus")] = a.blocked[((0, k), "x_plus")] = ja.WALL_AFTER
    a.blocked[((0, 1), "z_plus")] = ja.WALL_AFTER
    s = state(1, x=100, z=100, yaw=300)                    # facing 26 degrees off -z: the move toward z_minus is oblique
    a.observe(s)
    a.oblique[(cell, "z_minus")] = ja.WALL_AFTER
    seen = []
    for _ in range(ja.ALIGN_TURNS_MAX + 2):
        seen.append(a.walk_action(s))
    assert seen[:ja.ALIGN_TURNS_MAX] == ["turn_left"] * ja.ALIGN_TURNS_MAX and seen[ja.ALIGN_TURNS_MAX] == "forward"
    assert a.walk_action(state(1, x=100, z=100, yaw=0)) == "forward"      # lined up: the move itself (aligned, so its failure counts)
    assert a.walk_action(state(1, x=100, z=100, yaw=3796)) in ("forward", "turn_right")      # 20 degrees the other way: lined up by a turn, or tried at once


def test_the_unexplored_direction_is_told_relative_to_the_facing():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 40))
    # a corridor along z with walls on both x sides: the only unvisited cells are ahead (-z) and behind (+z)
    for k in range(4):
        for _ in range(2):
            a.blocked[((0, k), "x_plus")] += 1
            a.blocked[((0, k), "x_minus")] += 1
        a.visited[(0, k)] = 1
    s = state(1, x=10, z=3 * ja.CELL + 10)                  # in cell (0, 3), the +z end of the visited run
    rs = a.request_state(s)
    assert rs["unexplored_is"] == "behind" and rs["unexplored_cells_away"] == 1      # facing -z: the unvisited cell at +z is behind
    rs = a.request_state(state(1, x=10, z=3 * ja.CELL + 10, yaw=2048))
    assert rs["unexplored_is"] == "ahead"
    rs = a.request_state(state(1, x=10, z=3 * ja.CELL + 10, yaw=1024))               # facing -x (a wall): +z lies to the right
    assert rs["unexplored_is"] == "right"
    assert rs["what_each_move_leads_to"]["forward"] == "wall"
    # every reachable cell visited: nowhere_reachable and no distance
    a.visited[(0, 4)] = a.visited[(0, -1)] = 1
    for k in (4, -1):
        a.blocked[((0, k), "x_plus")] = a.blocked[((0, k), "x_minus")] = 2
    a.blocked[((0, 4), "z_plus")] = a.blocked[((0, -1), "z_minus")] = 2
    rs = a.request_state(state(1, x=10, z=3 * ja.CELL + 10))
    assert rs["unexplored_is"] == ja.NOWHERE and rs["unexplored_cells_away"] == 0 and a.frontier(s) is None


def test_the_request_still_holds_only_numbers_booleans_and_our_words_and_stays_small():
    a = ja.Agent(ja.ScriptedDecider([("forward", 1.0)] * 5))
    a.decide(state(1, x=77, z=-9))
    rs = a.request_state(state(7, x=77, z=-9))
    assert set(rs) >= {"unexplored_is", "unexplored_cells_away", "what_each_move_leads_to", "what_each_action_did_last_time", "stuck"}
    assert "neighbour_cell_visits" not in rs
    crit = {k: v[2] for k, v in ja.OPTIONS.items()}
    assert len(json.dumps(jc.build_request(rs, ja.INSTRUCTIONS, crit))) < 6500


def test_a_turn_streak_is_cut_after_a_full_circle_and_counted():
    d = ja.ScriptedDecider([("turn_left", 1.0)] * 60)
    a = ja.Agent(d)
    replies = []
    for i in range(40):
        replies.append(a.decide(state(1 + 6 * i, x=i * 200, yaw=(4096 - 300 * i) % 4096)))       # the player turns (and the cells change)
    turns = ja.OPTIONS["turn_left"][0]
    assert all(r == f"A {turns} 6" for r in replies[:ja.TURN_STREAK_MAX])
    assert replies[ja.TURN_STREAK_MAX] != f"A {turns} 6"                        # the next turn answer is replaced by a step toward an unvisited cell
    assert a.turn_overrides >= 1 and a.max_turn_streak == ja.TURN_STREAK_MAX
    assert a.summary()["turn_overrides"] == a.turn_overrides and a.asked == len(replies)      # Jev was asked every time; the code only replaced the answer
    # a streak longer than the limit never happens: every override ends it
    streak = worst = 0
    for r in replies:
        streak = streak + 1 if r == f"A {turns} 6" else 0
        worst = max(worst, streak)
    assert worst <= ja.TURN_STREAK_MAX


def test_the_code_walks_to_an_unvisited_cell_after_a_stall_and_the_walk_is_bounded():
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 1000))
    walked = []
    for i in range(ja.STALL_STEPS + 3 * ja.EXPLORE_MAX + 2 * ja.EXPLORE_COOLDOWN):
        before = a.asked
        r = a.decide(state(1 + 6 * i, x=i % 2))         # standing about in one cell: nothing new
        if r.startswith("Q"):
            break
        walked.append((a.code_rule == "explore") and a.asked == before)
    assert not any(walked[:ja.STALL_STEPS - 1])                                       # not before the stall
    assert a.explore_episodes >= 1 and a.explore_steps >= 1
    # no walk is longer than EXPLORE_MAX, and the cool-down separates two walks
    run = worst = gap = 0
    for w in walked:
        run = run + 1 if w else 0
        worst = max(worst, run)
    assert worst <= ja.EXPLORE_MAX
    starts = [i for i in range(1, len(walked)) if walked[i] and not walked[i - 1]]
    assert all(b - a_ > ja.EXPLORE_COOLDOWN for a_, b in zip(starts, starts[1:]))
    assert a.summary()["explore_steps"] == a.explore_steps and a.summary()["explore_episodes"] == a.explore_episodes


def test_a_new_cell_ends_the_walk_early_and_hands_back_to_jev():
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 1000))
    i = 0
    while a.explore_left == 0 and i < 200:
        a.decide(state(1 + 6 * i))
        i += 1
    assert a.explore_left > 0
    a.decide(state(1 + 6 * i, x=5 * ja.CELL))                                         # the player reached a new cell
    a.decide(state(7 + 6 * i, x=5 * ja.CELL))
    assert a.explore_left == 0 and a.explore_cool == 0
    assert a.code_rule != "explore" or a.asked > 0


def test_no_walk_when_every_reachable_cell_is_visited():
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 1000))
    for d, (dx, dz) in ja.COMPASS4.items():
        a.blocked[((0, 0), d)] = ja.WALL_AFTER
    for i in range(ja.STALL_STEPS * 3):
        a.decide(state(1 + 6 * i, x=i % 2))
    assert a.explore_steps == 0 and a.nowhere_steps > 0
    assert a.request_state(state(1))["unexplored_is"] == ja.NOWHERE


def test_the_code_fights_when_the_area_is_walked_out_and_the_bursts_are_bounded():
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 2000))
    for d in ja.COMPASS4:
        a.blocked[((0, 0), d)] = ja.WALL_AFTER                   # nothing reachable is unvisited
    fired = []
    for i in range(ja.STALL_STEPS + 4 * (ja.FIGHT_STEPS + ja.FIGHT_COOLDOWN)):
        before = a.asked
        r = a.decide(state(1 + 6 * i, x=i % 2))
        assert not r.startswith("Q"), r
        fired.append(a.code_rule == "fight" and a.asked == before)
    assert not any(fired[:ja.STALL_STEPS - 1]) and a.fight_episodes >= 3
    run = worst = 0
    for f in fired:
        run = run + 1 if f else 0
        worst = max(worst, run)
    assert worst == ja.FIGHT_STEPS
    assert a.summary()["fight_steps"] == a.fight_steps and a.asked > 0       # Jev is asked between the bursts
    # with an unvisited cell reachable there is no fight, only the walk
    b = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 500))
    for i in range(ja.STALL_STEPS * 2):
        b.decide(state(1 + 6 * i, x=i % 2))
    assert b.fight_steps == 0 and b.explore_steps > 0


def test_the_frontier_walker_covers_the_first_corridor_and_the_old_habit_does_not():
    # the model of the first corridor: 3 x 23 cells. real-4's Jev (`left` into the wall again and again) saw 16 cells; the decider that
    # follows unexplored_is covers the box, the walls it finds are the box's edges
    class Habit:
        queries = 0

        def choose(self, state, instructions, criteria):
            return "sidestep_left", 1.0, {}

    a, r = _sim(ja.FrontierDecider(), 700)
    assert r is None and len(a.visited) == 69 and a.walls > 0
    b, r = _sim(Habit(), 700)
    assert len(b.visited) < 30 and len(a.visited) > 2 * len(b.visited) - 20
    # even a decider that always walks forward gets further than the 16 cells of real-4 (with the code's walk after each stall)
    c, r = _sim(ja.TutorialDecider(), 700)
    assert len(c.visited) > 16 and c.explore_steps > 0


def test_the_frontier_walker_is_deterministic_and_leaves_the_start_cell_column():
    a1, _ = _sim(ja.FrontierDecider(), 300)
    a2, _ = _sim(ja.FrontierDecider(), 300)
    assert dict(a1.visited) == dict(a2.visited) and a1.summary() == a2.summary()
    assert {c[0] for c in a1.visited} == {5, 6, 7}


def test_property_the_code_rules_keep_their_bounds_on_random_streams_of_the_new_kind():
    # the old property (a query at least every CODE_RUN_MAX + 1 steps or a quit) with the new rules in the loop, and the turn / walk limits
    for seed in range(200, 240):
        dec = ja.RandomDecider(seed)
        a = ja.Agent(dec)
        gap = 0
        streak = 0
        walk = fight = 0
        for i, s in enumerate(_random_stream(seed, 1500)):
            before = dec.queries
            r = a.decide(s)
            if r.startswith("Q"):
                break
            gap = 0 if dec.queries > before else gap + 1
            assert gap <= ja.CODE_RUN_MAX + 1, (seed, i, a.code_rule)
            streak = streak + 1 if r in (f"A {ja.OPTIONS['turn_left'][0]} 6", f"A {ja.OPTIONS['turn_right'][0]} 6") else 0
            walk = walk + 1 if a.code_rule == "explore" and dec.queries == before else 0
            assert walk <= ja.EXPLORE_MAX, (seed, i)
            fight = fight + 1 if a.code_rule == "fight" and dec.queries == before else 0
            assert fight <= ja.FIGHT_STEPS, (seed, i)
            assert a.max_turn_streak <= ja.TURN_STREAK_MAX + ja.ALIGN_TURNS_MAX + 1, (seed, i, a.max_turn_streak)    # the code's own line-up turns add to a run of turn answers
        assert a.explore_steps <= a.steps


# --- the new rules and the budget (m7-jevnav r2): the caps and the shared counters reach every code-owned rule ----------------------------

def _spend(budget, cap):
    """Make the cap `cap` ('queries' or 'dollars') exhausted without any attempt being sent."""
    if cap == "queries":
        budget.attempts = budget.max_queries
    else:
        budget.held = int(budget.max_dollars * 1e6 / jc.DOLLARS_PER_MTOK) + 1


def _reach_rule(rule, cap):
    """An agent with a budget, driven (no query) to a step where the code-owned `rule` has just decided; returns (agent, decider, budget, next
    pass number, the state the next step will see)."""
    budget = _ticking_budget(max_queries=10_000, max_dollars=100.0)
    dec = ja.ScriptedDecider([("wait", 1.0)] * 5000)
    a = ja.Agent(ja.CappedDecider(dec, budget), budget=budget)
    yaw = 300 if rule == "align" else 0                        # 26 degrees off the axis: the walk turns first
    if rule == "fight":
        for d in ja.COMPASS4:
            a.blocked[((0, 0), d)] = ja.WALL_AFTER             # nothing reachable is unvisited
    if rule == "wall":
        s0 = lambda i: state(1 + 6 * i, x=100, z=100, yaw=0)      # noqa: E731
        for i in range(3):
            a.decide(s0(i))                                    # `wait`... the walls come from walks: three forwards, nothing moving
        a.blocked[((0, 0), "z_minus")] = ja.WALL_AFTER         # (a wall in front, found as the failed aligned walks find it)
    want = "explore" if rule in ("align", "wall") else rule
    i = 4
    for i in range(4, 400):
        before = dec.queries
        r = a.decide(state(1 + 6 * i, x=100 + i % 2, z=100, yaw=yaw))
        assert not r.startswith("Q"), (rule, i, r)
        if a.code_rule == want and dec.queries == before:
            if rule != "align" or a.prev_action in ja.TURNS:
                return a, dec, budget, 1 + 6 * (i + 1), state(1 + 6 * (i + 1), x=100 + (i + 1) % 2, z=100, yaw=yaw)
    raise AssertionError(f"the {rule} rule was never reached")


def _spent_cap_ends_the_rule(rule, cap):
    a, dec, budget, p, nxt = _reach_rule(rule, cap)
    asked = dec.queries
    _spend(budget, cap)
    r = a.decide(nxt)
    assert r.startswith("Q") and a.stop_reason and (cap in a.stop_reason or "--max-" in a.stop_reason), (rule, cap, r)
    assert dec.queries == asked and a.asked == asked           # no query was needed to find out


RULES = ["explore", "align", "wall", "fight"]


@pytest.mark.parametrize("cap", ["queries", "dollars"])
@pytest.mark.parametrize("rule", RULES)
def test_a_spent_query_or_dollar_cap_ends_each_new_code_rule_without_a_query(rule, cap):
    _spent_cap_ends_the_rule(rule, cap)


@pytest.mark.parametrize("cap", ["queries", "dollars"])
def test_a_spent_cap_ends_the_turn_cut_too_the_answer_is_never_replaced(cap):
    budget = _ticking_budget(max_queries=10_000, max_dollars=100.0)
    dec = ja.ScriptedDecider([("turn_left", 1.0)] * 200)
    a = ja.Agent(ja.CappedDecider(dec, budget), budget=budget)
    for i in range(ja.TURN_STREAK_MAX):
        a.decide(state(1 + 6 * i, x=i * 200, yaw=(4096 - 300 * i) % 4096))      # the player turns on the spot, the cells change: a streak of turns
    assert a.turn_streak == ja.TURN_STREAK_MAX and a.turn_overrides == 0
    _spend(budget, cap)
    asked, over = dec.queries, a.turn_overrides
    r = a.decide(state(1 + 6 * ja.TURN_STREAK_MAX, x=ja.TURN_STREAK_MAX * 200, yaw=0))
    assert r.startswith("Q") and a.turn_overrides == over == 0 and dec.queries == asked


@pytest.mark.parametrize("rule", ["explore", "fight"])
def test_the_guard_bypass_mutation_is_caught(rule, monkeypatch):
    # the review's mutation: code_owned_step returns at once for explore and fight, so neither the caps nor the run / idle counters apply
    real = ja.Agent.code_owned_step

    def bypass(self, rule_name):
        self.code_rule = rule_name
        return None if rule_name in ("explore", "fight") else real(self, rule_name)

    monkeypatch.setattr(ja.Agent, "code_owned_step", bypass)
    for cap in ("queries", "dollars"):
        with pytest.raises(AssertionError):
            _spent_cap_ends_the_rule(rule, cap)
    # and the shared counters stand still under the bypass: the fight steps are not counted as code-owned steps
    monkeypatch.undo()
    assert _fight_counters()[0] > 0 and _fight_counters()[1] > 0
    monkeypatch.setattr(ja.Agent, "code_owned_step", bypass)
    assert _fight_counters()[0] > 0 and _fight_counters()[1] == 0


def _fight_counters():
    a = ja.Agent(ja.ScriptedDecider([("wait", 1.0)] * 100))
    for d in ja.COMPASS4:
        a.blocked[((0, 0), d)] = ja.WALL_AFTER
    for i in range(ja.STALL_STEPS + 3):
        a.decide(state(1 + 6 * i, x=i % 2))
    return a.fight_steps, a.code_run


def _mixed_stream(seed, steps=1200):
    """A stream of the kinds the code-owned rules see together, generated from the agent's own replies by the measured controls: it stands
    in cells whose exits are walled off for a while (the area walked out: fight), then opens them (the walk), is hit now and then (the fire),
    sits in message windows, and its decider answers with long runs of turns (the turn cut) or of walks."""
    import random
    rng = random.Random(seed)
    names = _buttons()
    x, z, yaw, hp, p = rng.randrange(0, 3000), rng.randrange(-3000, 0), rng.randrange(4096), 80, 1
    answers = []
    while len(answers) < steps:
        kind = rng.choice(["turn_left", "turn_right", "forward", "sidestep_left", "wait", "lock_on_attack"])
        answers += [(kind, 1.0)] * rng.randrange(1, 30)
    budget = _ticking_budget(max_queries=rng.choice([60, 150, 10_000]), max_dollars=100.0)
    dec = ja.ScriptedDecider(answers)
    a = ja.Agent(ja.CappedDecider(dec, budget), budget=budget)
    closed = False
    msg_left = stun_left = 0
    for i in range(steps):
        if rng.random() < 0.02:
            closed = not closed
            for d in ja.COMPASS4:                                  # the cell the player stands in is walled in (or not): the walk or the fight
                cell = ja.cell_of(x, z)
                if closed:
                    a.blocked[(cell, d)] = ja.WALL_AFTER
                else:
                    a.blocked.pop((cell, d), None)
        if rng.random() < 0.01:
            hp -= rng.randrange(1, 12)
            stun_left = 5
        if msg_left == 0 and rng.random() < 0.01:
            msg_left = rng.randrange(1, 12)
        s = state(p, x=x, z=z, yaw=yaw, hp=max(1, hp), msg=1 if msg_left else 0, ask=1 if msg_left and msg_left % 2 else 0, sel=i % 2,
                  stun=1 if stun_left else 0, txt=(i * 7) % 300 if msg_left else 0)
        before = (dec.queries, a.code_run, a.code_idle, a.hurt_steps, a.explore_steps, a.fight_steps, a.window_rule_steps, a.overrides)
        spent_before = budget.attempts >= budget.max_queries
        r = a.decide(s)
        yield a, dec, budget, s, r, before, spent_before
        if r.startswith("Q"):
            return
        msg_left = max(0, msg_left - 1)
        stun_left = max(0, stun_left - 1)
        _, buttons, hold = r.split()
        act = names[buttons]
        p += int(hold)
        if act in ja.TRANSLATIONS and not stun_left:
            vx, vz = ja.world_dir(act, yaw)
            n = (vx * vx + vz * vz) ** 0.5
            nx, nz = round(x + 160 * vx / n), round(z + 160 * vz / n)
            if -2000 <= nx <= 5000 and -6000 <= nz <= 2000:
                x, z = nx, nz
        elif act in ja.TURNS:
            yaw = (yaw + (-300 if act == "turn_left" else 300)) % 4096


def test_property_mixed_rule_streams_share_the_counters_and_the_stops_and_every_rule_runs():
    seen = collections.Counter()
    for seed in range(300, 340):
        walk = fight = 0
        stops = []
        for a, dec, budget, s, r, before, spent_before in _mixed_stream(seed):
            queries0, run0, idle0 = before[0], before[1], before[2]
            asked = dec.queries > queries0
            if spent_before:
                assert r.startswith("Q"), (seed, a.code_rule, r)          # a spent cap ends the very next step, whichever rule decides it
                stops.append(a.stop_reason)
                break
            if r.startswith("Q"):
                stops.append(a.stop_reason)
                break
            if asked:
                assert a.code_run == 0 and a.code_idle == 0, (seed, a.code_rule)              # a query gives every count back
            elif a.code_rule is not None and a.hurt_steps + a.explore_steps + a.fight_steps + a.window_rule_steps + a.overrides > sum(before[3:]):
                assert a.code_run == run0 + 1, (seed, a.code_rule, run0, a.code_run)          # one code-owned step, counted once, by any rule
                assert a.code_idle in (0, idle0 + 1)
                seen[a.code_rule] += 1
            assert a.code_run <= ja.CODE_RUN_MAX and a.code_idle <= ja.CODE_IDLE_MAX
            walk = walk + 1 if a.code_rule == "explore" and not asked else 0
            fight = fight + 1 if a.code_rule == "fight" and not asked else 0
            assert walk <= ja.EXPLORE_MAX and fight <= ja.FIGHT_STEPS and a.align_streak <= ja.ALIGN_TURNS_MAX
        seen["turn cut"] += a.turn_overrides
        seen["align turns"] += a.align_turns
        seen["stops"] += bool(stops)
        for st in stops:
            assert st.startswith(("--max-queries", "explore:", "fight:", "hurt fire", "message window", "escape override", "stuck in a message window",
                                  "the player died")) or "steps" in st, st
    for rule in ("explore", "fight", "hurt fire", "message window", "escape override", "turn cut", "align turns", "stops"):
        assert seen[rule] > 0, (rule, dict(seen))               # every rule runs in these streams, none only on paper


def test_sustained_turn_answers_trigger_the_turn_cut_with_the_bound_asserted():
    for seed in range(400, 420):
        import random
        rng = random.Random(seed)
        a = ja.Agent(ja.ScriptedDecider([(rng.choice(["turn_left", "turn_right"]), 1.0) for _ in range(500)]))
        yaw, x, replies = 0, 0, []
        for i in range(200):
            replies.append(a.decide(state(1 + 6 * i, x=x, yaw=yaw)))
            if replies[-1].startswith("Q"):
                break
            _, buttons, _ = replies[-1].split()
            act = _buttons()[buttons]
            yaw = (yaw + (-300 if act == "turn_left" else 300 if act == "turn_right" else 0)) % 4096
            x += 160 if act in ja.TRANSLATIONS else 0
        assert a.turn_overrides >= 1 and a.max_turn_streak <= ja.TURN_STREAK_MAX, (seed, a.turn_overrides, a.max_turn_streak)


def test_the_frontier_decider_follows_the_words_and_never_walks_into_a_wall_it_was_told_about():
    d = ja.FrontierDecider()
    base = {"message_window_open": False, "unexplored_is": "left", "what_each_move_leads_to": {"forward": "unvisited", "back": "unvisited",
            "sidestep_left": "unvisited", "sidestep_right": "unvisited"}}
    assert d.choose(base, "", {})[0] == "sidestep_left"
    assert d.choose(dict(base, unexplored_is="behind"), "", {})[0] == "back"
    wall = dict(base["what_each_move_leads_to"], sidestep_left="wall")
    assert d.choose(dict(base, what_each_move_leads_to=wall), "", {})[0] == "forward"
    assert d.choose(dict(base, message_window_open=True), "", {})[0] == "confirm"
    assert d.choose(dict(base, unexplored_is=ja.NOWHERE), "", {})[0] == "forward"
    allwall = dict.fromkeys(base["what_each_move_leads_to"], "wall")
    assert d.choose(dict(base, what_each_move_leads_to=allwall), "", {})[0] == "wait"


def test_the_new_dry_decider_is_selectable_and_summarised(monkeypatch, capsys):
    """jev_play.cmd_play with run_probe mocked: --dry-decider frontier hands the probe loop an agent that follows unexplored_is, and the
    summary line and result.json carry the navigation counters."""
    seen = {}
    log_text = ("jev mode=live\nS pass=4500 cd=1 stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\nact pass=4500 buttons=UP hold=6\n"
                "end pass=4506 errors=0 midpass=0 reason=end_pass stage=0 win=19 x=0 y=0 z=0 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")

    def fake_run(mode, presses, out, **kw):
        seen["replies"] = [kw["decide"](state(4500 + 6 * i, x=0, z=-200 * i)) for i in range(3)]
        return types.SimpleNamespace(log=jev_run.parse_probe_log(log_text), seconds=1.0, end_sha1="0" * 40, stop_reason=None)

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    out = "build/pc/jev/test-frontier-dry"
    rc = jev_play.main(["play", "--dry-run", "--dry-decider", "frontier", "--out", out, "--check-replay", "0", "--preamble", "none"])
    text = capsys.readouterr().out
    assert rc == 0 and seen["replies"][0] == "A UP 6"            # facing -z, the unvisited cell lies ahead
    assert "frontier rule" in (jev_play.ROOT / out / "script.txt").read_text()
    assert "jev-play: map:" in text and "walls found" in text and "code walks to an unvisited cell" in text
    result = json.loads((jev_play.ROOT / out / "result.json").read_text())
    assert {"walls", "turn_overrides", "max_turn_streak", "explore_steps", "explore_episodes", "nowhere_steps", "fight_steps", "fight_episodes"} <= set(result["agent"])


# --- replay diagnostics: --watch / --wwatch / --shots (m7-jevexit) ---------------------------------------------------------

def test_parse_shots():
    assert jev_play.parse_shots(None) == () and jev_play.parse_shots("") == ()
    assert jev_play.parse_shots("6486, 6520,6600") == (6486, 6520, 6600)
    with pytest.raises(jev_play.SetupError):
        jev_play.parse_shots("6486,x")


def test_replay_passes_the_diagnostics_to_the_probe(monkeypatch, tmp_path):
    seen = {}
    script = tmp_path / "s.txt"
    script.write_text("pass:4500 UP,6\n")

    def fake_run(mode, presses, out, **kw):
        seen.update(mode=mode, kw=kw)
        raise jev_run.RunFailed("stop here", "")

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    rc = jev_play.main(["replay", str(script), "--end-pass", "5000", "--out", "build/pc/jev/test-replay-diag", "--wwatch", "0x800c1b91:1",
                        "--wwatch-from", "4400", "--wwatch-max", "50", "--watch", "0x800c1b10:0x40", "--shots", "4600,4700"])
    assert rc == 1 and seen["mode"] == "replay"
    kw = seen["kw"]
    assert kw["wwatch"] == "0x800c1b91:1" and kw["wwatch_from"] == 4400 and kw["wwatch_max"] == 50
    assert kw["watch"] == "0x800c1b10:0x40" and kw["watch_every"] == 6 and kw["shots"] == (4600, 4700)


def test_run_probe_sets_the_write_watch_environment_and_publishes_its_files(monkeypatch, tmp_path):
    seen = {}

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        seen["env"] = dict(env)
        Path(env["MML_JEV_LOG"]).write_text("jev mode=replay\nend pass=5 errors=0 midpass=0 reason=end_pass stage=0 win=19 x=1 y=0 z=2 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        Path(env["MML_SMOKE_RESULT"]).write_text("jev-probe ok\n")
        if "MML_JEV_WWATCH_OUT" in env:
            Path(env["MML_JEV_WWATCH_OUT"]).write_text("wr 5 0x800c1b91 w1 pc=0x1 ra=0x2 old=0x00 new=0x01 Lua Breakpoint\nwsum stores=1 changed=1 unchanged=0 capped=0\n")
        raw = Path(env["MML_JEV_OUT"])
        raw.mkdir(parents=True, exist_ok=True)
        (raw / "shot5.raw").write_bytes(b"\x01\x02")
        return FakeRun()

    monkeypatch.setenv("MML_JEV_WWATCH", "0xdead:1")                  # an ambient value never leaks into a run that did not ask
    kw = fake_redux(monkeypatch, tmp_path, run_group)
    out = Path("build/pc/jev/test-wwatch")
    jev_run.run_probe("replay", [], out, end_pass=5, **kw)
    assert "MML_JEV_WWATCH" not in seen["env"]
    jev_run.run_probe("replay", [], out, end_pass=5, wwatch="0x800c1b91:1", wwatch_from=3, wwatch_max=9, shots=(5,), **kw)
    e = seen["env"]
    assert e["MML_JEV_WWATCH_LIB"] == str(jev_run.WWATCH_LUA) and jev_run.WWATCH_LUA.name == "jev_wwatch.lua"
    assert e["MML_JEV_WWATCH"] == "0x800c1b91:1" and e["MML_JEV_WWATCH_FROM"] == "3" and e["MML_JEV_WWATCH_MAX"] == "9" and e["MML_JEV_SHOTS"] == "5"
    assert (jev_run.ROOT / out / "wwatch.txt").read_text().startswith("wr 5 0x800c1b91")
    assert (jev_run.ROOT / out / "shot5.raw").read_bytes() == b"\x01\x02"


# --- the write log: old and new bytes of the same store (redux/jev_wwatch.lua, m7-jevexit r2) ---------------------------------
import ctypes  # noqa: E402
import ctypes.util  # noqa: E402

WWATCH_LUA = ROOT / "redux" / "jev_wwatch.lua"
LUAJIT = ctypes.util.find_library("luajit-5.1") or "libluajit-5.1.so.2"


def _luajit_available():
    try:
        ctypes.CDLL(LUAJIT)
        return True
    except OSError:
        return False


def _run_lua(tmp_path, chunk):
    (tmp_path / "t.lua").write_text(chunk)
    child = (
        "import ctypes, sys\n"
        f"L = ctypes.CDLL({LUAJIT!r})\n"
        "L.luaL_newstate.restype = ctypes.c_void_p\n"
        "st = L.luaL_newstate(); L.luaL_openlibs(ctypes.c_void_p(st))\n"
        "L.luaL_loadfile.argtypes = [ctypes.c_void_p, ctypes.c_char_p]\n"
        "L.lua_pcall.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int]\n"
        "L.lua_tolstring.restype = ctypes.c_char_p; L.lua_tolstring.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]\n"
        f"rc = L.luaL_loadfile(ctypes.c_void_p(st), {str(tmp_path / 't.lua').encode()!r})\n"
        "rc = rc or L.lua_pcall(ctypes.c_void_p(st), 0, 0, 0)\n"
        "if rc:\n"
        "    sys.stderr.write((L.lua_tolstring(ctypes.c_void_p(st), -1, None) or b'?').decode()); sys.exit(3)\n"
        "sys.stdout.flush()\n"
    )
    r = subprocess.run([sys.executable, "-c", child], capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr
    return r.stdout.strip().splitlines()


# A synthetic CPU: a Redux breakpoint callback runs BEFORE the store, so `step` calls the module and then applies the store to the memory.
WWATCH_DRIVER = r"""
local W = dofile(%(lib)s)
local mem = {}
local function byte(a) return mem[a] or 0 end
local function read(addr, n) local t = {} for i = 0, n - 1 do t[#t + 1] = string.char(byte(addr + i)) end return table.concat(t) end
local out = {}
local w = W.new({ ranges = { { 0x800C1B2C, 8 }, { 0x800C2000, 2 }, { 0x800C3000, 40 } }, from = %(from)d, max = %(max)d, read = read, emit = function(l) out[#out + 1] = l end })
local pc = 0x80043000
local function step(pass, addr, width, value, cause)
    pc = pc + 4
    w.store(pass, addr, width, pc, 0x80046A0C, cause or "Lua Breakpoint")           -- the callback: before the store
    for i = 0, width - 1 do mem[addr + i] = math.floor(value / 2 ^ (8 * i)) %% 256 end    -- the store
end
-- a store of explicit bytes (lowest address first), for widths beyond what a double holds
local function stepb(pass, addr, bytes, cause)
    pc = pc + 4
    w.store(pass, addr, #bytes, pc, 0x80046A0C, cause or "Lua Breakpoint")
    for i = 1, #bytes do mem[addr + i - 1] = bytes[i] end
end
%(body)s
for _, l in ipairs(out) do print(l) end
"""


def _wwatch(tmp_path, body, from_pass=0, max_lines=20000):
    return _run_lua(tmp_path, WWATCH_DRIVER % {"lib": json.dumps(str(WWATCH_LUA)), "from": from_pass, "max": max_lines, "body": body})


@pytest.mark.skipif(not _luajit_available(), reason="libluajit-5.1 is not installed")
def test_wwatch_logs_the_old_and_new_bytes_of_the_same_store(tmp_path):
    """Consecutive changed and unchanged stores, a second change back to an earlier value, the final store and the summary. The money
    counter of the r1 review (0 -> 5 -> 0xA, the last store seen only after it executed) and the case the r1 filter lost: a change
    whose old value equals the value before the previous store."""
    body = """
    step(5833, 0x800C1B2C, 4, 0)           -- 0 -> 0: unchanged
    step(5835, 0x800C1B2C, 4, 5)           -- 0 -> 5
    step(5836, 0x800C1B2C, 4, 5)           -- 5 -> 5: unchanged
    step(5868, 0x800C1B2C, 4, 0xA)         -- 5 -> 0xA
    step(5869, 0x800C1B2C, 4, 5)           -- 0xA -> 5
    step(5870, 0x800C1B2C, 4, 0xA)         -- 5 -> 0xA again (the pre-store sample of the store before was 0xA)
    w.finish()
    """
    lines = _wwatch(tmp_path, body)
    assert lines == [
        "wr 5835 0x800c1b2c w4 pc=0x80043008 ra=0x80046a0c old=0x00000000 new=0x00000005 Lua Breakpoint",
        "wr 5868 0x800c1b2c w4 pc=0x80043010 ra=0x80046a0c old=0x00000005 new=0x0000000a Lua Breakpoint",
        "wr 5869 0x800c1b2c w4 pc=0x80043014 ra=0x80046a0c old=0x0000000a new=0x00000005 Lua Breakpoint",
        "wr 5870 0x800c1b2c w4 pc=0x80043018 ra=0x80046a0c old=0x00000005 new=0x0000000a Lua Breakpoint",
        "wsum stores=6 changed=4 unchanged=2 capped=0",
    ]


@pytest.mark.skipif(not _luajit_available(), reason="libluajit-5.1 is not installed")
def test_wwatch_the_final_store_is_observed_at_the_next_pass_or_the_end(tmp_path):
    """The last store of a run is logged by `finish`, a store before a pass top by `settle` (the top of the pass): not lost, not early."""
    body = """
    step(10, 0x800C1B2C, 4, 7)
    assert(#out == 0)                      -- nothing is known yet: the store has just executed, no callback after it
    w.settle()                             -- the top of the next pass
    assert(#out == 1)
    step(11, 0x800C1B30, 4, 9)
    assert(#out == 1)
    w.finish()
    """
    lines = _wwatch(tmp_path, body)
    assert [l.split(" ")[1] for l in lines[:2]] == ["10", "11"]
    assert lines[1].endswith("old=0x00000000 new=0x00000009 Lua Breakpoint") and lines[2] == "wsum stores=2 changed=2 unchanged=0 capped=0"


@pytest.mark.skipif(not _luajit_available(), reason="libluajit-5.1 is not installed")
def test_wwatch_widths_the_range_edges_the_start_pass_and_the_cap(tmp_path):
    body = """
    step(3, 0x800C1B2C, 4, 0x11223344)     -- before the first logged pass: not kept
    step(5, 0x800C1B2D, 1, 0xAA)           -- a byte inside the word: 0x44 -> 0xAA (only that byte)
    step(6, 0x800C1B2E, 2, 0xBBCC)         -- a halfword
    step(7, 0x800C1F00, 4, 1)              -- outside every range: ignored
    step(8, 0x800C2000, 4, 0x01020304)     -- 4 bytes, 2 inside the range 0x800C2000:2: observed n2, bytes 0x0304
    step(9, 0x800C1B30, 4, 3)              -- the second word of the range (0x800C1B2C:8)
    step(10, 0x800C1B30, 4, 4)             -- over the cap of 3 lines
    w.finish()
    """
    lines = _wwatch(tmp_path, body, from_pass=5, max_lines=3)
    assert lines == [
        "wr 5 0x800c1b2d w1 pc=0x80043008 ra=0x80046a0c old=0x33 new=0xaa Lua Breakpoint",
        "wr 6 0x800c1b2e w2 pc=0x8004300c ra=0x80046a0c old=0x1122 new=0xbbcc Lua Breakpoint",
        "wr 8 0x800c2000 w4 n2 pc=0x80043014 ra=0x80046a0c old=0x0000 new=0x0304 Lua Breakpoint",
        "wsum stores=5 changed=5 unchanged=0 capped=2",
    ]


@pytest.mark.skipif(not _luajit_available(), reason="libluajit-5.1 is not installed")
def test_wwatch_formats_every_byte_of_an_eight_byte_and_a_longer_block_write(tmp_path):
    """A DMA or block write wider than a double's 53 bits: old and new are formatted byte by byte (r2 review: 0x1122334455667788 came out as
    ...6800)."""
    body = """
    stepb(1, 0x800C1B2C, { 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11 })                     -- 0x1122334455667788, from zero
    stepb(2, 0x800C1B2C, { 0xFF, 0xFE, 0xFD, 0xFC, 0xFB, 0xFA, 0xF9, 0xF8 })                     -- then 0xF8F9FAFBFCFDFEFF
    local blk, blk2 = {}, {}
    for i = 1, 40 do blk[i] = i; blk2[i] = 0xFF - i end                                           -- 40 bytes, the whole third range
    stepb(3, 0x800C3000, blk)
    stepb(4, 0x800C3000, blk2)
    w.finish()
    """
    lines = _wwatch(tmp_path, body)
    hexof = lambda bs: "0x" + "".join("%02x" % b for b in reversed(bs))
    blk = list(range(1, 41))
    blk2 = [0xFF - i for i in range(1, 41)]
    assert lines[0].endswith("old=0x0000000000000000 new=0x1122334455667788 Lua Breakpoint") and " w8 " in lines[0]
    assert lines[1].endswith("old=0x1122334455667788 new=0xf8f9fafbfcfdfeff Lua Breakpoint")
    assert lines[2].endswith(f"old={hexof([0] * 40)} new={hexof(blk)} Lua Breakpoint") and " w40 " in lines[2]
    assert lines[3].endswith(f"old={hexof(blk)} new={hexof(blk2)} Lua Breakpoint")
    assert lines[4] == "wsum stores=4 changed=4 unchanged=0 capped=0"


# --- the PC backend (m7-jevpc): jev_pcrun.py with a fake program, the cross-check, the --backend options --------------------

import jev_pcrun  # noqa: E402

PC_LINE = "stage=0 win=19 x=100 y=-1 z=-200 yaw=0 hp=80 gmode=3 mode=0 msg=0 ask=0 sel=0 txt=0 stun=0 lock=0 fire=0"


def pc_log(*lines, backend="pc", end="end pass=60 errors=0 midpass=0 reason=end_pass " + PC_LINE):
    return jev_run.parse_probe_log("\n".join([f"jev 1 mode=replay backend={backend}", *lines, *([end] if end else [])]) + "\n")


def s_line(p, extra="", base=PC_LINE):
    for kv in extra.split():
        k, v = kv.split("=")
        base = " ".join(f"{k}={v}" if w.startswith(k + "=") else w for w in base.split())
    return f"S pass={p} cd=1 {base}"


def test_the_log_header_names_the_backend():
    assert pc_log()["backend"] == "pc" and pc_log(backend="x")["backend"] == "x"
    assert jev_run.parse_probe_log(LOG)["backend"] == "redux"          # jev_probe.lua writes none


def test_the_cross_check_is_same_when_the_state_lines_agree():
    a = pc_log(s_line(1), s_line(31), s_line(60))
    b = pc_log(s_line(1), s_line(31), s_line(60), backend="redux")
    lines, first = jev_run.crosscheck(a, b)
    assert first is None and lines == ["cross-check: SAME to pass 60 (3 state lines compared)"]


def test_the_cross_check_names_the_first_pass_and_every_field_that_differs_there():
    a = pc_log(s_line(1), s_line(31), s_line(61, "x=120 hp=70"), s_line(91, "x=500"))
    b = pc_log(s_line(1), s_line(31), s_line(61), s_line(91), end="end pass=91 errors=0 midpass=0 reason=end_pass " + PC_LINE)
    a["end"]["pass"] = 91
    lines, first = jev_run.crosscheck(a, b)
    assert first == 61
    assert lines[0] == "cross-check: DIFFERENT, first at pass 61 (same to pass 31): x PC 120 vs Redux 100, hp PC 70 vs Redux 80"
    assert lines[1] == "cross-check: 2 of 4 compared state lines differ"


def r_line(p, calls, extra=""):
    return s_line(p, extra) + f" rand_calls={calls}"


R_END = "end pass=91 errors=0 midpass=0 reason=end_pass " + PC_LINE


def test_the_cross_check_names_a_rand_call_count_that_differs_alone_and_where_the_first_other_field_differs_if_any():
    """m7-jevtools: the count of rand() calls is a state field; a difference in it alone is reported as such (the draws are shifted)."""
    a = pc_log(r_line(1, 100), r_line(31, 2167), r_line(61, 2181), r_line(91, 2195), end=R_END + " rand_calls=2195")
    b = pc_log(r_line(1, 100), r_line(31, 2181), r_line(61, 2195), r_line(91, 2209), backend="redux", end=R_END + " rand_calls=2209")
    lines, first = jev_run.crosscheck(a, b)
    assert first == 31
    assert lines[0] == "cross-check: DIFFERENT, first at pass 31 (same to pass 1): rand_calls PC 2167 vs Redux 2181"
    assert lines[1] == "cross-check: 4 of 4 compared state lines differ"          # three samples and the end state
    assert lines[2] == "cross-check: the rand() call count differs alone at the first difference; first difference outside rand_calls: none"
    # the same logs with a later difference in another field: the first line is still the count, the extra line names the other field
    a = pc_log(r_line(1, 100), r_line(31, 2167), r_line(61, 2181, "yaw=3960"), end=R_END + " rand_calls=2195")
    b = pc_log(r_line(1, 100), r_line(31, 2181), r_line(61, 2195, "yaw=3704"), backend="redux", end=R_END + " rand_calls=2209")
    lines, first = jev_run.crosscheck(a, b)
    assert first == 31 and lines[0].endswith("rand_calls PC 2167 vs Redux 2181")
    assert lines[2].startswith("cross-check: the rand() call count differs alone at the first difference; first difference outside rand_calls: "
                               "pass 61: yaw PC 3960 vs Redux 3704, rand_calls PC 2181 vs Redux 2195")


def test_the_cross_check_with_the_count_and_another_field_at_the_same_pass_says_so():
    a = pc_log(r_line(1, 100), r_line(31, 2167, "yaw=3960"))
    b = pc_log(r_line(1, 100), r_line(31, 2181, "yaw=3704"), backend="redux")
    lines, first = jev_run.crosscheck(a, b)
    assert first == 31 and lines[0] == ("cross-check: DIFFERENT, first at pass 31 (same to pass 1): yaw PC 3960 vs Redux 3704, "
                                        "rand_calls PC 2167 vs Redux 2181")
    assert "the rand() call count differs with yaw at the first difference" in lines[2]


def test_the_existing_verdicts_do_not_change_with_equal_counts_or_with_an_older_log_that_has_none():
    # equal counts: the verdicts of the other fields are exactly what they were
    a = pc_log(r_line(1, 100), r_line(31, 200), r_line(61, 300, "x=120 hp=70"), end=R_END + " rand_calls=400")
    b = pc_log(r_line(1, 100), r_line(31, 200), r_line(61, 300), backend="redux", end=R_END + " rand_calls=400")
    a["end"]["pass"] = 91
    lines, first = jev_run.crosscheck(a, b)
    assert first == 61 and lines[0] == "cross-check: DIFFERENT, first at pass 61 (same to pass 31): x PC 120 vs Redux 100, hp PC 70 vs Redux 80"
    assert len(lines) == 2
    same = jev_run.crosscheck(pc_log(r_line(1, 5), r_line(31, 6)), pc_log(r_line(1, 5), r_line(31, 6), backend="redux"))
    assert same == (["cross-check: SAME to pass 60 (2 state lines compared)"], None)
    # a log from before the count existed (no field) against one that has it: the field is not compared
    old = pc_log(s_line(1), s_line(31), s_line(60))
    new = pc_log(r_line(1, 5), r_line(31, 6), r_line(60, 7), backend="redux", end=R_END.replace("pass=91", "pass=60") + " rand_calls=7")
    assert jev_run.crosscheck(old, new) == (["cross-check: SAME to pass 60 (3 state lines compared)"], None)
    assert jev_run.compare_trajectories(old, new) == []


def test_the_same_backend_comparison_sees_a_different_count():
    a = pc_log(r_line(1, 100), r_line(31, 200), end=R_END.replace("pass=91", "pass=60") + " rand_calls=300")
    b = pc_log(r_line(1, 100), r_line(31, 214), end=R_END.replace("pass=91", "pass=60") + " rand_calls=314")
    diffs = jev_run.compare_trajectories(a, b)
    assert diffs[0].startswith("pass 31: ") and any(d == "end rand_calls: 300 vs 314" for d in diffs)
    assert jev_run.compare_trajectories(a, a) == []


REDUX_RESIDUE = "win=2147549536"          # 0x80010... : what the BIOS left in the window word before the game set it


def test_the_cross_check_lets_the_window_word_be_unset_only_before_the_first_window():
    a = pc_log(s_line(1, "win=0"), s_line(31, "win=0"), s_line(59, "win=19"))
    b = pc_log(s_line(1, REDUX_RESIDUE), s_line(31, REDUX_RESIDUE), s_line(59, "win=19"), backend="redux")
    lines, first = jev_run.crosscheck(a, b)
    assert first is None and lines == ["cross-check: SAME to pass 60 (3 state lines compared)"]
    # a window word that is set on the PC side must agree
    lines, first = jev_run.crosscheck(pc_log(s_line(1, "win=19")), pc_log(s_line(1, "win=20"), backend="redux"))
    assert first == 1 and "win PC 19 vs Redux 20" in lines[0]
    # Redux's residue against a PC word that is set is a difference too
    lines, first = jev_run.crosscheck(pc_log(s_line(1, "win=19")), pc_log(s_line(1, REDUX_RESIDUE), backend="redux"))
    assert first == 1 and "win PC 19" in lines[0]


def test_the_cross_check_does_not_hide_a_window_that_went_back_to_zero_after_the_first_one():
    a = pc_log(s_line(1, "win=19"), s_line(31, "win=0"), s_line(59, "win=0"), end=None)
    b = pc_log(s_line(1, "win=19"), s_line(31, "win=19"), s_line(59, "win=19"), backend="redux", end=None)
    lines, first = jev_run.crosscheck(a, b)
    assert first == 31 and "win PC 0 vs Redux 19" in lines[0] and "(same to pass 1)" in lines[0]
    # zero against a valid Redux window id is strict from the start, residue or no residue
    lines, first = jev_run.crosscheck(pc_log(s_line(1, "win=0"), end=None), pc_log(s_line(1, "win=19"), backend="redux", end=None))
    assert first == 1 and "win PC 0 vs Redux 19" in lines[0]
    # a window the PC run showed and then lost, against Redux's residue, is a difference as well (the exemption is for the start only)
    a = pc_log(s_line(1, "win=19"), s_line(31, "win=0"), end=None)
    b = pc_log(s_line(1, "win=19"), s_line(31, REDUX_RESIDUE), backend="redux", end=None)
    assert jev_run.crosscheck(a, b)[1] == 31


def test_the_cross_check_compares_txt_strictly_by_default_and_names_the_first_text_difference():
    a = pc_log(s_line(1), s_line(31, "txt=1000"), s_line(59, "txt=1100"), s_line(60, "x=5"))
    b = pc_log(s_line(1), s_line(31, "txt=1003"), s_line(59, "txt=1000"), s_line(60), backend="redux")
    lines, first = jev_run.crosscheck(a, b)
    assert first == 31 and lines[0] == "cross-check: DIFFERENT, first at pass 31 (same to pass 1): txt PC 1000 vs Redux 1003"
    assert lines[1] == "cross-check: 3 of 4 compared state lines differ"
    assert lines[2] == "cross-check: first difference outside txt: pass 60: x PC 5 vs Redux 100"          # the movement difference is still reported
    # nothing but text: no other difference to report
    lines, first = jev_run.crosscheck(pc_log(s_line(1), s_line(31, "txt=1000")), pc_log(s_line(1), s_line(31, "txt=1003"), backend="redux"))
    assert first == 31 and lines[-1] == "cross-check: first difference outside txt: none"


def test_the_cross_check_with_a_text_tolerance_says_same_except_text_never_a_plain_same():
    a = pc_log(s_line(1), s_line(31, "txt=1000"), s_line(59, "txt=1100"))
    b = pc_log(s_line(1), s_line(31, "txt=1003"), s_line(59, "txt=1000"), backend="redux")
    lines, first = jev_run.crosscheck(a, b, 64)
    assert first == 59 and "txt PC 1100 vs Redux 1000" in lines[0]                                # 100 bytes: more than the tolerance
    a = pc_log(s_line(1), s_line(31, "txt=1000"))
    b = pc_log(s_line(1), s_line(31, "txt=1003"), backend="redux")
    lines, first = jev_run.crosscheck(a, b, 64)
    assert first is None and lines[0] == "cross-check: SAME except text to pass 60 (2 state lines compared)"
    assert lines[1] == "cross-check: txt differs by at most 64 bytes (--text-tolerance) at 1 state lines, first at pass 31, by at most 3 bytes"
    assert not any(l.startswith("cross-check: SAME to") for l in lines)
    # a text difference that is within the tolerance does not hide a difference elsewhere
    a = pc_log(s_line(1, "txt=1000 hp=70"))
    assert jev_run.crosscheck(a, pc_log(s_line(1, "txt=1003"), backend="redux"), 64)[1] == 1


def test_the_cross_check_compares_txt_of_the_end_state_too():
    end = "end pass=60 errors=0 midpass=0 reason=end_pass "
    a = pc_log(s_line(1), end=end + PC_LINE.replace("txt=0", "txt=100000"))
    b = pc_log(s_line(1), backend="redux", end=end + PC_LINE.replace("txt=0", "txt=1000"))
    lines, first = jev_run.crosscheck(a, b)
    assert first == 60 and lines[0] == "cross-check: DIFFERENT, first at pass 60 (same to pass 1): end state: txt PC 100000 vs Redux 1000"
    assert jev_run.crosscheck(a, b, 64)[1] == 60                                                      # more than the tolerance
    assert jev_run.crosscheck(a, b, 200000)[0][0] == "cross-check: SAME except text to pass 60 (1 state lines compared)"


def test_the_cross_check_ends_at_the_earlier_end_and_ignores_the_state_of_a_stop():
    a = pc_log(s_line(1), s_line(31), end="end pass=40 errors=0 midpass=0 reason=pc_missing_func:_func_80012345_(0x80012345) "
                                           + PC_LINE.replace("x=100", "x=7"))
    b = pc_log(s_line(1), s_line(31), s_line(61, "x=9"), backend="redux", end="end pass=90 errors=0 midpass=0 reason=end_pass " + PC_LINE)
    lines, first = jev_run.crosscheck(a, b)
    assert first is None and lines[0] == "cross-check: SAME to pass 40 (2 state lines compared)"      # pass 61 is past the PC run's end
    # a state line one log lacks, below the end, is a difference
    lines, first = jev_run.crosscheck(pc_log(s_line(1), end=a["end"] and "end pass=40 errors=0 midpass=0 reason=end_pass " + PC_LINE), b)
    assert first == 31 and "(line)" in lines[0]


def test_the_cross_check_compares_the_end_state_when_the_pc_run_ended_at_its_end_pass():
    a = pc_log(s_line(1), end="end pass=1 errors=0 midpass=0 reason=end_pass " + PC_LINE.replace("hp=80", "hp=79"))
    b = pc_log(s_line(1), backend="redux", end="end pass=1 errors=0 midpass=0 reason=end_pass " + PC_LINE)
    lines, first = jev_run.crosscheck(a, b)
    assert first == 1 and "end state: hp PC 79 vs Redux 80" in lines[0]


def test_synth_presses():
    got = jev_pcrun.synth_presses("100|UP|6; 200|CROSS+LEFT|10")
    assert got == [{"spec": "pass:100", "button": "UP", "hold": 6}, {"spec": "pass:200", "button": "LEFT+CROSS", "hold": 10}]
    assert jev_pcrun.synth_presses("") == []
    for bad in ("100|UP", "x|UP|6", "100|JUMP|6", "100|up|6"):
        with pytest.raises(jev_pcrun.SetupError):
            jev_pcrun.synth_presses(bad)


FAKE_PC_GAME = '''#!{python}
import os, signal, sys, time
a = sys.argv[1:]
def opt(name, n=1):
    i = a.index(name)
    return a[i + 1:i + 1 + n]
log = open(opt("--jev-log")[0], "w")
mode = os.environ.get("FAKE_MODE", "end")
live = "--jev-live" in a
log.write("jev 1 mode=%s backend=pc\\n" % ("live" if live else "replay"))
line = "stage=0 win=19 x=1 y=2 z=3 yaw=0 hp=80 gmode=3 mode=0 msg=0 ask=0 sel=0 txt=0 stun=0 lock=0 fire=0"
log.flush()
if live:
    s, r = opt("--jev-live", 2)
    sfd, rfd = os.open(s, os.O_RDWR), os.open(r, os.O_RDWR)
    os.write(sfd, ("S pass=%d cd=1 %s\\n" % (int(opt("--jev-from")[0]), line)).encode())
    reply = os.read(rfd, 100).decode().strip()
    p = int(opt("--jev-from")[0])
    log.write("S pass=%d cd=1 %s\\nact pass=%d buttons=%s hold=%s\\n" % (p, line, p, reply.split()[1], reply.split()[2]))
if mode == "midstop":
    # the stub fires in the middle of pass 77: x moves during that pass, so a run bounded at the top of 77 never gets there
    bound = int(opt("--jev-end-pass")[0]) if "--jev-end-pass" in a else 0
    if bound and bound <= 77:
        log.write("S pass=1 cd=0 %s\\nend pass=%d errors=0 midpass=0 reason=end_pass %s\\n" % (line, bound, line))
        sys.exit(0)
    log.write("S pass=1 cd=0 %s\\nend pass=77 errors=0 midpass=0 reason=abort %s\\n" % (line, line.replace("x=1 ", "x=150 ")))
    log.close()
    sys.stderr.write("pc_missing_func: func_80012345 (0x80012345, 80 bytes asm)\\n  thread: 0x0 (the scheduler/main thread)\\n  from: main\\n")
    sys.stderr.flush()
    os.kill(os.getpid(), signal.SIGABRT)
    time.sleep(5)
elif mode == "stop":
    log.write("end pass=77 errors=0 midpass=0 reason=abort %s\\n" % line)
    log.close()
    sys.stderr.write("pc_missing_func: func_80012345 (0x80012345, 80 bytes asm)\\n  thread: 0x0 (the scheduler/main thread)\\n  from: main\\n")
    sys.stderr.flush()
    os.kill(os.getpid(), signal.SIGABRT)
    time.sleep(5)
elif mode == "hang":
    open(os.environ["FAKE_HANGS"], "w").close()
    time.sleep(600)
elif mode == "error":
    log.write("end pass=5 errors=1 midpass=0 reason=bad_reply %s\\nerror 1 bad reply: (not `A BUTTONS HOLD` or `Q why`)\\n" % line)
    sys.exit(1)
elif mode == "noend":
    pass
else:
    log.write("S pass=1 cd=0 %s\\nend pass=60 errors=0 midpass=0 reason=end_pass %s\\n" % (line, line))
sys.exit(0)
'''


@pytest.fixture
def fake_pc(monkeypatch, tmp_path):
    prog = tmp_path / "pc_game"
    prog.write_text(FAKE_PC_GAME.format(python=sys.executable))
    prog.chmod(0o755)
    monkeypatch.setattr(jev_pcrun.game_run, "disc_args", lambda cue, extra: ["--cue", "x.cue"])
    out_dirs = []

    def run(mode="replay", env=None, name="t", **kw):
        out = f"build/pc/jev/test-pcrun-{name}"
        out_dirs.append(jev_pcrun.ROOT / out)
        for k, v in (env or {}).items():
            monkeypatch.setenv(k, v)
        return jev_pcrun.run_pc(mode, kw.pop("presses", []), out, program=prog, end_pass=60, from_pass=1, step=30, **kw)
    run.program = prog
    yield run
    import shutil
    for d in out_dirs:
        shutil.rmtree(d, ignore_errors=True)


def test_run_pc_returns_the_result_of_a_run_that_ends_at_its_end_pass(fake_pc):
    res = fake_pc(timeout=60)
    assert res.stop_reason == "end pass" and res.log["end"]["pass"] == 60 and res.log["backend"] == "pc" and res.seconds >= 0
    assert res.log["end"]["reason"] == "end_pass"                       # the parsed log keeps the protocol reason; the display text is the Result's
    assert (jev_pcrun.ROOT / "build/pc/jev/test-pcrun-t/probe.log").read_text().startswith("jev 1 mode=replay backend=pc")
    assert "pc_game.log" in [p.name for p in (jev_pcrun.ROOT / "build/pc/jev/test-pcrun-t").iterdir()]


def test_a_closure_stub_stop_is_the_stop_reason_and_the_log_says_so(fake_pc):
    res = fake_pc(env={"FAKE_MODE": "stop"}, timeout=60, name="stop")
    assert res.stop_reason == "pc_missing_func: func_80012345 (0x80012345)"
    assert res.log["end"]["reason"] == "pc_missing_func:_func_80012345_(0x80012345)" and res.log["end"]["pass"] == 77
    text = (jev_pcrun.ROOT / "build/pc/jev/test-pcrun-stop/probe.log").read_text()
    assert "reason=pc_missing_func:_func_80012345_(0x80012345)" in text and "reason=abort" not in text


@pytest.mark.parametrize("mode, why", [("hang", "no exit within"), ("error", "the probe reported errors"), ("noend", "no end line")])
def test_run_pc_fails_for_a_run_that_did_not_end_by_itself(fake_pc, monkeypatch, tmp_path, mode, why):
    hangs = tmp_path / "hangs"
    monkeypatch.setenv("FAKE_HANGS", str(hangs))
    if mode == "hang":                                  # its log is written by then: only the hang is timed
        ready_clock.install(monkeypatch, jev_pcrun.game_run, hangs.exists)
    with pytest.raises(jev_run.RunFailed, match=why):
        fake_pc(env={"FAKE_MODE": mode}, timeout=0.5 if mode == "hang" else 120, name=mode)


def test_run_pc_live_answers_the_state_line_on_a_thread(fake_pc):
    seen = []

    def decide(s):
        seen.append(s)
        return "A CROSS 6"
    res = fake_pc(mode="live", decide=decide, timeout=60, name="live")
    assert [s["pass"] for s in seen] == [1] and seen[0]["x"] == 1 and res.steps == 1
    assert res.log["acts"] == [(1, "CROSS", 6)] and res.log["mode"] == "live"


def test_run_pc_hands_the_preamble_to_the_program_as_a_press_file(monkeypatch, tmp_path):
    seen = {}
    monkeypatch.setattr(jev_pcrun.game_run, "disc_args", lambda cue, extra: [])

    def fake_run(program, timeout, log, extra, **kw):
        seen["extra"] = list(extra)
        seen["file"] = Path(extra[extra.index("--press-file") + 1]).read_text()
        Path(extra[extra.index("--jev-log") + 1]).write_text("jev 1 mode=replay backend=pc\nend pass=9 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n")
        Path(log).write_text("")
        return True, "pc-game: exited with status 0"

    monkeypatch.setattr(jev_pcrun.game_run, "run", fake_run)
    prog = tmp_path / "pc_game"
    prog.write_text("")
    pre = ps.parse_script("cd:9+400 START\npass:4400 UP,12\n")
    jev_pcrun.run_pc("replay", pre, "build/pc/jev/test-pcrun-pre", program=prog, end_pass=9, from_pass=3, step=2)
    x = seen["extra"]
    assert "cd:9+400 START" in seen["file"] and "pass:4400 UP,12" in seen["file"]
    assert x[x.index("--jev-from") + 1] == "3" and x[x.index("--jev-step") + 1] == "2" and x[x.index("--jev-end-pass") + 1] == "9"
    assert x[x.index("--jev-log") + 1].startswith("build/pc/jev-work/") and "--jev-live" not in x and "--card1-scratch" in x
    assert "--jev-foe" not in x
    jev_pcrun.run_pc("replay", pre, "build/pc/jev/test-pcrun-pre", program=prog, end_pass=9, from_pass=3, step=2, foe=True)
    assert "--jev-foe" in seen["extra"]          # doorroute.py walk's KITE leg reads the HUD enemy's life and point
    jev_pcrun.run_pc("replay", pre, "build/pc/jev/test-pcrun-pre", program=prog, end_pass=9, from_pass=3, step=2, foe=True, foe_sel="0x1C")
    f = seen["extra"]                            # m7-pcplay11: the foe from the pool by selector, instead of the HUD row
    assert f[f.index("--jev-foe-sel") + 1] == "0x1C" and "--jev-foe" not in f
    assert "--cd-timing" not in x                # m7-cdlag3: pc_game's own default (cpu since m7-cdflip1) unless asked
    jev_pcrun.run_pc("replay", pre, "build/pc/jev/test-pcrun-pre", program=prog, end_pass=9, from_pass=3, step=2, cd_timing="cpu")
    y = seen["extra"]
    assert y[y.index("--cd-timing") + 1] == "cpu"
    import shutil
    shutil.rmtree(jev_pcrun.ROOT / "build/pc/jev/test-pcrun-pre", ignore_errors=True)


def test_card1_is_the_same_card_image_on_both_backends_and_a_headless_pc_run_gets_the_null_sound_sink(monkeypatch, tmp_path):
    """m7-gotitle1: `--card1 MCD` gives both backends the same card 1 (pc_game reads it with --card1-scratch and never writes it; Redux gets
    a copy in its scratch directory), and a headless PC run passes --no-audio (without a sink main state 9, GAME OVER, never ends: P2)."""
    monkeypatch.setattr(jev_pcrun.game_run, "disc_args", lambda cue, extra: [])
    card = tmp_path / "c.mcd"
    card.write_bytes(bytes(range(256)) * 512)
    work = tmp_path / "w"
    work.mkdir()
    x = jev_pcrun.program_args(work, [], "replay", end_pass=9, from_pass=0, step=6, wait_s=1, card1=card)
    assert x[x.index("--card1") + 1] == str(card.resolve()) and "--card1-scratch" in x and x.count("--card1") == 1
    assert "--no-audio" in x and "--jev-wrec" not in x
    r = jev_pcrun.program_args(work, [], "replay", end_pass=9, from_pass=0, step=6, wait_s=1, card1=card, wrec="3:59,3:20")
    assert r[r.index("--jev-wrec") + 1] == "3:59,3:20"  # m7-uptown2: the stage window records on the state line
    d = jev_pcrun.program_args(work, [], "replay", end_pass=9, from_pass=0, step=6, wait_s=1)
    assert d[d.index("--card1") + 1].endswith("build/pc/cards/jev_play.mcd") and "--no-audio" in d
    w = jev_pcrun.program_args(work, [], "record", end_pass=0, from_pass=0, step=30, wait_s=1, window=True)
    assert "--no-audio" not in w                     # the user's window keeps pc_game's own audio
    # a card that is not a 128 KiB image is refused before anything runs, on both backends
    bad = tmp_path / "bad.mcd"
    bad.write_bytes(b"x" * 100)
    for c, why in ((bad, "100 bytes"), (tmp_path / "absent.mcd", "not a file")):
        with pytest.raises(jev_run.SetupError, match=why):
            jev_run.card_image(c)
        with pytest.raises(jev_pcrun.SetupError, match=why):
            jev_pcrun.run_pc("replay", [], "build/pc/jev/test-card-pc", program=card, card1=c)
    # Redux: the copy is card 1 in the scratch directory; the file itself is untouched
    seen = {}

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        seen["mc1"] = (Path(cwd) / "mc1.mcd").read_bytes()
        seen["any_window"] = env.get("MML_SMOKE_LIVE_ANY_WINDOW")
        (Path(cwd) / "mc1.mcd").write_bytes(b"written by the game")
        Path(env["MML_JEV_LOG"]).write_text("jev mode=replay\nend pass=5 errors=0 midpass=0 reason=end_pass stage=0 win=19 x=1 y=0 z=2 yaw=0 hp=80 gmode=3 mode=0 msg=0\n")
        Path(env["MML_SMOKE_RESULT"]).write_text("jev-probe ok\n")
        return FakeRun()

    kw = fake_redux(monkeypatch, tmp_path, run_group)
    jev_run.run_probe("replay", [], "build/pc/jev/test-card-redux", end_pass=5, card1=card, **kw)
    assert seen["mc1"] == card.read_bytes() == bytes(range(256)) * 512
    assert seen["any_window"] == "1"                 # a Redux run may leave the first stage (GAME OVER, the attract, a Continue)
    with pytest.raises(jev_run.SetupError, match="100 bytes"):
        jev_run.run_probe("replay", [], "build/pc/jev/test-card-redux", end_pass=5, card1=bad, **kw)
    import shutil
    shutil.rmtree(jev_run.ROOT / "build/pc/jev/test-card-redux", ignore_errors=True)


def test_card1_reaches_both_runners_from_the_command_line(monkeypatch, tmp_path):
    seen = []
    script = tmp_path / "s.txt"
    script.write_text("pass:4500 UP,6\n")

    def runner(name):
        def run(mode, presses, out, **kw):
            seen.append((name, kw.get("card1")))
            raise jev_run.RunFailed("stop " + name, "")
        return run

    monkeypatch.setattr(jev_pcrun, "run_pc", runner("pc"))
    monkeypatch.setattr(jev_run, "run_probe", runner("redux"))
    for b in ("pc", "redux"):
        jev_play.main(["replay", str(script), "--end-pass", "9", "--backend", b, "--card1", "x.mcd", "--out", "build/pc/jev/test-card-" + b])
    assert seen == [("pc", "x.mcd"), ("redux", "x.mcd")]


def test_run_pc_without_the_program_is_a_setup_error(tmp_path):
    with pytest.raises(jev_pcrun.SetupError, match="make pc-game"):
        jev_pcrun.run_pc("replay", [], "build/pc/jev/test-pcrun-none", program=tmp_path / "absent")


def test_explicit_card_is_scratch_on_pc_and_private_on_redux(monkeypatch, tmp_path):
    card = tmp_path / "input.mcd"
    original = bytes(range(256)) * 512
    card.write_bytes(original)
    args = jev_pcrun.program_args(tmp_path, [], "replay", end_pass=0, from_pass=1, step=6, wait_s=120,
                                 card1=jev_run.input_card(card))
    assert args[args.index("--card1") + 1] == str(card.resolve())
    assert "--card1-scratch" in args

    def run_group(cmd, cwd, env, timeout, **kw):
        scratch = Path(cwd) / "mc1.mcd"
        assert scratch.read_bytes() == original and scratch.resolve() != card.resolve()
        scratch.write_bytes(b"changed by the emulator")
        Path(kw["log"]).write_text("")
        Path(env["MML_JEV_LOG"]).write_text("jev mode=replay\nend pass=5 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n")
        Path(env["MML_SMOKE_RESULT"]).write_text("jev-probe ok\n")
        return FakeRun()

    kw = fake_redux(monkeypatch, tmp_path, run_group)
    jev_run.run_probe("replay", [], "build/pc/jev/test-input-card", end_pass=5, card1=card, **kw)
    assert card.read_bytes() == original


def test_explicit_card_refuses_missing_or_wrong_size(tmp_path):
    card = tmp_path / "input.mcd"
    with pytest.raises(jev_run.SetupError, match="--card1"):
        jev_run.input_card(card)
    card.write_bytes(b"short")
    with pytest.raises(jev_run.SetupError, match="a memory card image has 131072"):
        jev_run.input_card(card)


@pytest.mark.parametrize("backend", ["pc", "redux"])
def test_cli_forwards_input_card_to_the_selected_backend(monkeypatch, tmp_path, backend):
    script = tmp_path / "route.press"
    script.write_text("pass:1 CROSS,6\n")
    card = str(tmp_path / "input.mcd")
    seen = []

    def run(*args, **kw):
        seen.append(kw["card1"])
        raise jev_run.RunFailed("intentional test stop", "")

    monkeypatch.setattr(jev_pcrun if backend == "pc" else jev_run, "run_pc" if backend == "pc" else "run_probe", run)
    assert jev_play.main(["replay", str(script), "--backend", backend, "--card1", card, "--end-pass", "9"]) == 1
    assert seen == [card]


def test_the_backend_switch_picks_the_runner(monkeypatch, tmp_path):
    seen = []
    script = tmp_path / "s.txt"
    script.write_text("pass:4500 UP,6\n")

    def runner(name):
        def run(mode, presses, out, **kw):
            seen.append(name)
            raise jev_run.RunFailed("stop " + name, "")
        return run

    monkeypatch.setattr(jev_pcrun, "run_pc", runner("pc"))
    monkeypatch.setattr(jev_run, "run_probe", runner("redux"))
    assert jev_play.main(["replay", str(script), "--end-pass", "9", "--backend", "pc", "--out", "build/pc/jev/test-backend-pc"]) == 1
    assert jev_play.main(["replay", str(script), "--end-pass", "9", "--out", "build/pc/jev/test-backend-redux"]) == 1
    assert seen == ["pc", "redux"]


def test_crosscheck_needs_the_pc_backend(capsys):
    assert jev_play.main(["play", "--dry-run", "--crosscheck", "redux"]) == 2 and "needs --backend pc" in capsys.readouterr().out


def pad_log_text(*lines, end_pass=300, midpass=0):
    return ("jev 1 mode=record backend=pc\n" + "".join(l + "\n" for l in lines)
            + f"end pass={end_pass} errors=0 midpass={midpass} reason=end_pass " + PC_LINE + "\n")


def test_record_on_the_pc_backend_is_the_pad_recorder_with_the_synthetic_feed_or_the_window(monkeypatch, tmp_path, capsys):
    """`record --backend pc` runs pc_game in record mode (the `--jev-record` pad log), hands it --synth in canonical form and --window as given,
    and writes the script from the `pad` lines exactly as the Redux recorder does. No real program and no window opens here."""
    seen = []

    def fake_run(mode, presses, out, **kw):
        seen.append((mode, [p["spec"] for p in presses], kw))
        text = pad_log_text(s_line(1), "pad 100 0x0010", "pad 106 0x0000", "pad 200 0x4080", "pad 210 0x0000", midpass=3)
        return types.SimpleNamespace(log=jev_run.parse_probe_log(text), seconds=0.1, end_sha1=None, stop_reason="end pass")

    monkeypatch.setattr(jev_pcrun, "run_pc", fake_run)
    pre = tmp_path / "pre.txt"
    pre.write_text("pass:5 START\n")
    rc = jev_play.main(["record", "--backend", "pc", "--end-pass", "300", "--preamble", str(pre), "--synth", "100|UP|6;200|CROSS+LEFT|10",
                        "--check-replay", "0", "--out", "build/pc/jev/test-rec-pc"])
    assert rc == 0 and seen[0][0] == "record" and seen[0][1] == ["pass:5"]
    assert seen[0][2]["synth"] == "100|UP|6;200|LEFT+CROSS|10" and seen[0][2]["window"] is False
    script = (jev_play.ROOT / "build/pc/jev/test-rec-pc/script.txt").read_text()
    assert "pass:100 UP,6" in script and "pass:200 LEFT+CROSS,10" in script and "midpass changes ignored: 3" in script
    assert "recorded 4 pad changes -> 2 presses, end pass 300" in capsys.readouterr().out
    # the window: no end pass needed, no replay check, no synthetic feed; the user plays
    rc = jev_play.main(["record", "--backend", "pc", "--window", "--out", "build/pc/jev/test-rec-pc-window"])
    assert rc == 0 and seen[1][2]["window"] is True and seen[1][2]["synth"] == "" and seen[1][2]["step"] == 30
    assert "close the window to stop" in capsys.readouterr().out
    assert len(seen) == 2                                                    # no replay checks after a window run


def test_replay_across_backends_runs_the_compared_logs_schedule_and_prints_the_cross_check(monkeypatch, tmp_path, capsys):
    pc = tmp_path / "pc.log"
    pc.write_text("jev 1 mode=replay backend=pc\n" + s_line(1) + "\n" + s_line(31) + "\n" + s_line(61, "x=5") + "\n"
                  + "end pass=75 errors=0 midpass=0 reason=pc_missing_func:_f_(0x1) " + PC_LINE + "\n")
    seen = {}

    def fake_run(mode, presses, out, **kw):
        seen.update(kw)
        text = "jev 1 mode=replay\n" + s_line(1) + "\n" + s_line(31) + "\n" + s_line(61) + "\nend pass=75 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n"
        return types.SimpleNamespace(log=jev_run.parse_probe_log(text), seconds=0.1, end_sha1="0" * 40, stop_reason=None)

    monkeypatch.setattr(jev_run, "run_probe", fake_run)
    script = tmp_path / "s.txt"
    script.write_text("pass:5 UP,6\n")
    rc = jev_play.main(["replay", str(script), "--compare", str(pc), "--out", "build/pc/jev/test-xcheck"])
    out = capsys.readouterr().out
    assert rc == 1 and seen["end_pass"] == 75 and seen["from_pass"] == 1 and seen["step"] == 30
    assert "cross-check: DIFFERENT, first at pass 61 (same to pass 31): x PC 5 vs Redux 100" in out


def test_redux_takes_a_press_list_longer_than_one_environment_string(tmp_path):
    # m7-pcplay44: the list goes in a file (MML_JEV_PRESS_FILE), so a list over Linux's 131,072-byte environment string is not refused
    long_route = [{"spec": f"pass:{10 + 7 * i}", "button": "CROSS+UP", "hold": 6} for i in range(12000)]
    assert len(ps.press_env(long_route)) > jev_run.PRESS_ENV_MAX
    path = jev_run.press_file(tmp_path, long_route)
    assert path.read_text() == ps.press_env(long_route) + "\n"
    assert path.read_text().count(";") == len(long_route) - 1
    with pytest.raises(jev_run.SetupError, match="no Redux binary"):
        jev_run.run_probe("replay", long_route, "build/pc/jev/test-too-many", end_pass=9, redux=tmp_path / "no-redux")
    probe = (jev_run.ROOT / "redux" / "jev_probe.lua").read_text()
    assert 'env("MML_JEV_PRESS_FILE", nil)' in probe and "io.open(PRESS_FILE" in probe


def test_the_cross_check_of_a_redux_that_crashed_reaches_as_far_as_its_last_state_line():
    a = pc_log(s_line(1), s_line(31), s_line(59, "x=5"), end="end pass=90 errors=0 midpass=0 reason=end_pass " + PC_LINE)
    b = pc_log(s_line(1), s_line(31), backend="redux", end=None)
    lines, first = jev_run.crosscheck(a, b)
    assert first is None and lines[0] == "cross-check: SAME to pass 31 (2 state lines compared)"


def test_play_with_a_crosscheck_reports_the_partial_redux_run_when_redux_dies(monkeypatch, capsys):
    pc_text = ("jev 1 mode=live backend=pc\n" + s_line(4500) + "\nact pass=4500 buttons=UP hold=6\n" + s_line(4506, "x=7") + "\n"
               "end pass=4512 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n")
    partial = "jev 1 mode=replay\n" + s_line(4500) + "\n" + s_line(4506) + "\n"

    def fake_pc(mode, presses, out, **kw):
        return types.SimpleNamespace(log=jev_run.parse_probe_log(pc_text), seconds=0.1, end_sha1=None, stop_reason="end pass")

    def fake_redux(mode, presses, out, **kw):
        raise jev_run.RunFailed("Redux reported a CPU exception: terminate called without an active exception", partial)

    monkeypatch.setattr(jev_pcrun, "run_pc", fake_pc)
    monkeypatch.setattr(jev_run, "run_probe", fake_redux)
    rc = jev_play.main(["play", "--backend", "pc", "--dry-run", "--crosscheck", "redux", "--check-replay", "0", "--preamble", "none",
                        "--out", "build/pc/jev/test-xc-crash"])
    out = capsys.readouterr().out
    assert rc == 1 and "the Redux replay failed: Redux reported a CPU exception" in out
    assert "replayed the script on Redux as far as it got" in out and "DIFFERENT, first at pass 4506" in out


# --- review fix round r2 (m7-jevpc): the default replay checks through a closure stop, the end reason, the schedule of a one-sample log ------

def stop_play_args(monkeypatch, fake_pc, name):
    """`record --backend pc` on the fake program whose stub fires in the middle of pass 77, with the real default replay checks."""
    monkeypatch.setattr(jev_pcrun, "PROGRAM", fake_pc.program)
    monkeypatch.setenv("FAKE_MODE", "midstop")
    return ["record", "--backend", "pc", "--end-pass", "200", "--from-pass", "1", "--step", "30", "--out", f"build/pc/jev/test-{name}"]


def test_the_default_replay_checks_run_through_a_closure_stop_and_compare_the_state_at_the_stop(monkeypatch, fake_pc, capsys):
    import shutil
    argv = stop_play_args(monkeypatch, fake_pc, "midstop")
    try:
        rc = jev_play.main(argv)
        out = capsys.readouterr().out
        assert rc == 0, out
        assert "(pc_missing_func: func_80012345 (0x80012345))" in out
        assert out.count("MATCH") == 2 and "DIFF" not in out, out                                   # both replays reached the stub and agree at it
        # the replay was bounded after the stop pass, not at its top: that stops before the stub and sees x as it was at the top of the pass
        seen = []
        real = jev_pcrun.run_pc
        monkeypatch.setattr(jev_pcrun, "run_pc", lambda mode, presses, out_, **kw: (seen.append(kw["end_pass"]), real(mode, presses, out_, **kw))[1])
        assert jev_play.main(argv) == 0
        assert seen == [200, 78, 78], seen
    finally:
        shutil.rmtree(jev_play.ROOT / "build/pc/jev/test-midstop", ignore_errors=True)


def test_a_replay_that_misses_the_stop_or_stops_at_another_one_is_a_difference(monkeypatch, tmp_path):
    ref_text = ("jev 1 mode=replay backend=pc\n" + s_line(1) + "\nend pass=77 errors=0 midpass=0 reason=pc_missing_func:_func_80012345_(0x80012345) "
                + PC_LINE + "\n")
    args = types.SimpleNamespace(check_replay=1, backend="pc")
    ref = types.SimpleNamespace(log=jev_run.parse_probe_log(ref_text), end_sha1=None, stop_reason="pc_missing_func: func_80012345 (0x80012345)")
    for name, text in (("no stop", "jev 1 mode=replay backend=pc\n" + s_line(1) + "\nend pass=78 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n"),
                       ("other stop", ref_text.replace("func_80012345", "func_80099999").replace("0x80012345", "0x80099999"))):
        res = types.SimpleNamespace(log=jev_run.parse_probe_log(text), end_sha1=None, seconds=0, stop_reason=None)
        monkeypatch.setattr(jev_play, "run_game", lambda *a, **kw: res)
        ok, lines = jev_play.replay_checks(args, [], ref, 77, 1, 30, Path("build/pc/jev/test-x"), "run")
        assert not ok and any("end reason: pc_missing_func:_func_80012345_" in l or "end pass: 77 vs 78" in l for l in lines), (name, lines)


def test_replay_compare_runs_through_the_stop_pass_of_a_same_backend_stop_log(monkeypatch, fake_pc, tmp_path, capsys):
    import shutil
    argv = stop_play_args(monkeypatch, fake_pc, "midstop-cmp") + ["--check-replay", "0"]
    script = tmp_path / "s.txt"
    script.write_text("pass:5 UP,6\n")
    try:
        assert jev_play.main(argv) == 0
        log = jev_play.ROOT / "build/pc/jev/test-midstop-cmp/probe.log"
        capsys.readouterr()
        rc = jev_play.main(["replay", str(script), "--backend", "pc", "--compare", str(log), "--out", "build/pc/jev/test-midstop-cmp2"])
        out = capsys.readouterr().out
        assert rc == 0 and "compare with" in out and "MATCH" in out, out
    finally:
        shutil.rmtree(jev_play.ROOT / "build/pc/jev/test-midstop-cmp", ignore_errors=True)
        shutil.rmtree(jev_play.ROOT / "build/pc/jev/test-midstop-cmp2", ignore_errors=True)


def test_the_end_reason_of_a_pc_run_stays_the_protocol_text_and_both_comparison_directions_see_an_end_state_difference(fake_pc):
    """Finding 3: run_pc used to rewrite `end_pass` to `end pass` in the parsed log, which made crosscheck skip the end state. A PC run's
    result and the parsed file of the same run compare alike."""
    res = fake_pc(timeout=60, name="reason")
    published = jev_run.parse_probe_log((jev_pcrun.ROOT / "build/pc/jev/test-pcrun-reason/probe.log").read_text())
    assert res.log["end"]["reason"] == published["end"]["reason"] == "end_pass" and res.stop_reason == "end pass"
    line = "stage=0 win=19 x=1 y=2 z=3 yaw=0 hp=80 gmode=3 mode=0 msg=0 ask=0 sel=0 txt=0 stun=0 lock=0 fire=0"        # what the fake program logs
    redux = pc_log(s_line(1, base=line), backend="redux", end="end pass=60 errors=0 midpass=0 reason=end_pass " + line.replace("hp=80", "hp=79"))
    for pc_side in (res.log, published):                                    # the result of the run, and the serialized log read back
        lines, first = jev_run.crosscheck(pc_side, redux)
        assert first == 60 and "end state: hp PC 80 vs Redux 79" in lines[0], lines


def test_play_with_a_crosscheck_compares_the_end_state_of_the_result_it_just_got(monkeypatch, capsys):
    pc_text = ("jev 1 mode=live backend=pc\n" + s_line(4500) + "\nact pass=4500 buttons=UP hold=6\n"
               "end pass=4500 errors=0 midpass=0 reason=end_pass " + PC_LINE.replace("hp=80", "hp=79") + "\n")
    redux_text = "jev 1 mode=replay\n" + s_line(4500) + "\nend pass=4500 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n"
    monkeypatch.setattr(jev_pcrun, "run_pc", lambda mode, presses, out, **kw: types.SimpleNamespace(
        log=jev_run.parse_probe_log(pc_text), seconds=0.1, end_sha1=None, stop_reason="end pass"))
    monkeypatch.setattr(jev_run, "run_probe", lambda mode, presses, out, **kw: types.SimpleNamespace(
        log=jev_run.parse_probe_log(redux_text), seconds=0.1, end_sha1=None, stop_reason=None))
    rc = jev_play.main(["play", "--backend", "pc", "--dry-run", "--crosscheck", "redux", "--check-replay", "0", "--preamble", "none",
                        "--out", "build/pc/jev/test-xc-end"])
    out = capsys.readouterr().out
    assert rc == 1 and "end state: hp PC 79 vs Redux 80" in out and "jev-play: stop reason: end pass" in out


def test_schedule_of_keeps_the_pass_of_a_single_state_line_and_refuses_none():
    one = pc_log(s_line(4500), end="end pass=4500 errors=0 midpass=0 reason=end_pass " + PC_LINE)
    assert jev_play.schedule_of(one) == (4500, 1)
    assert jev_play.schedule_of(pc_log(s_line(4500), end="end pass=4520 errors=0 midpass=0 reason=end_pass " + PC_LINE)) == (4500, 21)
    assert jev_play.schedule_of(pc_log(s_line(4500), end=None)) == (4500, 6)
    assert jev_play.schedule_of(pc_log(s_line(10), s_line(40), s_line(100), end=None)) == (10, 30)
    assert jev_play.schedule_of(pc_log(end=None)) is None


def test_replay_compare_with_a_one_sample_log_replays_from_that_samples_pass(monkeypatch, tmp_path):
    log = tmp_path / "one.log"
    log.write_text("jev 1 mode=replay backend=pc\n" + s_line(4500) + "\nend pass=4500 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n")
    script = tmp_path / "s.txt"
    script.write_text("pass:4400 START\n")
    seen = {}

    def fake_run(mode, presses, out, **kw):
        seen.update(kw)
        return types.SimpleNamespace(log=jev_run.parse_probe_log(log.read_text()), seconds=0.1, end_sha1=None, stop_reason="end pass")

    monkeypatch.setattr(jev_pcrun, "run_pc", fake_run)
    assert jev_play.main(["replay", str(script), "--backend", "pc", "--compare", str(log), "--out", "build/pc/jev/test-one-sample"]) == 0
    assert (seen["from_pass"], seen["step"], seen["end_pass"]) == (4500, 1, 4500)


def test_replay_compare_with_a_log_without_state_lines_needs_the_schedule_given(monkeypatch, tmp_path, capsys):
    log = tmp_path / "none.log"
    log.write_text("jev 1 mode=replay backend=pc\nend pass=4500 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n")
    script = tmp_path / "s.txt"
    script.write_text("pass:4400 START\n")
    seen = {}

    def fake_run(mode, presses, out, **kw):
        seen.update(kw)
        return types.SimpleNamespace(log=jev_run.parse_probe_log(log.read_text()), seconds=0.1, end_sha1=None, stop_reason="end pass")

    monkeypatch.setattr(jev_pcrun, "run_pc", fake_run)
    assert jev_play.main(["replay", str(script), "--backend", "pc", "--compare", str(log), "--out", "build/pc/jev/test-no-sample"]) == 2
    assert "no state line to take the schedule from" in capsys.readouterr().out and not seen
    assert jev_play.main(["replay", str(script), "--backend", "pc", "--compare", str(log), "--from-pass", "4500", "--step", "6",
                          "--out", "build/pc/jev/test-no-sample"]) == 0
    assert (seen["from_pass"], seen["step"]) == (4500, 6)


def test_the_cross_check_text_tolerance_option_reaches_the_comparison(monkeypatch, tmp_path, capsys):
    pc = tmp_path / "pc.log"
    pc.write_text("jev 1 mode=replay backend=pc\n" + s_line(1, "txt=1000") + "\nend pass=1 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n")
    redux_text = "jev 1 mode=replay\n" + s_line(1, "txt=1003") + "\nend pass=1 errors=0 midpass=0 reason=end_pass " + PC_LINE + "\n"
    monkeypatch.setattr(jev_run, "run_probe", lambda mode, presses, out, **kw: types.SimpleNamespace(
        log=jev_run.parse_probe_log(redux_text), seconds=0.1, end_sha1=None, stop_reason=None))
    script = tmp_path / "s.txt"
    script.write_text("pass:5 UP,6\n")
    common = ["replay", str(script), "--compare", str(pc), "--out", "build/pc/jev/test-xc-tol"]
    assert jev_play.main(common) == 1 and "first at pass 1 (same to pass 0): txt PC 1000 vs Redux 1003" in capsys.readouterr().out
    assert jev_play.main(common + ["--text-tolerance", "64"]) == 0
    assert "cross-check: SAME except text to pass 1" in capsys.readouterr().out


def test_survey_card_replay_uses_private_redux_copy(monkeypatch, tmp_path):
    card = tmp_path / 'survey.mcd'
    original = bytes(range(256)) * 512
    card.write_bytes(original)
    seen = []

    def run_group(cmd, cwd, env, timeout, grace=5.0, log=None, **kw):
        private = Path(cwd) / 'mc1.mcd'
        assert private.read_bytes() == original
        private.write_bytes(bytes(131072))
        seen.append(private)
        Path(log).write_text('')
        Path(env['MML_JEV_LOG']).write_text('jev mode=replay\nend pass=5 errors=0 midpass=0 reason=end_pass\n')
        Path(env['MML_SMOKE_RESULT']).write_text('jev-probe ok\n')
        return FakeRun()

    kw = fake_redux(monkeypatch, tmp_path, run_group)
    jev_run.run_probe('replay', [], 'build/pc/jev/test-survey-card', end_pass=5, card1=card, **kw)
    assert card.read_bytes() == original and not seen[0].exists()
    card.write_bytes(b'invalid')
    with pytest.raises(jev_run.SetupError, match='a memory card image has 131072'):
        jev_run.run_probe('replay', [], 'build/pc/jev/test-survey-card', end_pass=5, card1=card, **kw)
    assert len(seen) == 1


def test_pc_survey_card_is_explicit_and_always_scratch(tmp_path, monkeypatch):
    monkeypatch.setattr(jev_pcrun.game_run, 'disc_args', lambda *a: [])
    card = tmp_path / 'survey.mcd'
    card.write_bytes(bytes(131072))
    options = dict(end_pass=5, from_pass=0, step=1, wait_s=120, card1=card)
    extra = jev_pcrun.program_args(tmp_path, [], 'replay', **options)
    assert extra[extra.index('--card1') + 1] == str(card.resolve())
    assert extra.count('--card1') == 1 and '--card1-scratch' in extra
    card.write_bytes(b'invalid')
    # the size check is jev_run.input_card's (via card_image), run by run_pc before program_args: one error text for both backends
    with pytest.raises(jev_run.SetupError, match='a memory card image has 131072'):
        jev_run.input_card(card)


def test_chapter_facts_compare_when_both_probes_have_them():
    a = {"chapter": 2, "pending_chapter": 2}
    b = {"chapter": 2, "pending_chapter": 3}
    assert jev_run.field_diffs(a, b) == [("pending_chapter", 2, 3)]
    assert jev_run.field_diffs(a, {"chapter": 3, "pending_chapter": 2}) == [("chapter", 2, 3)]
    assert jev_run.field_diffs(a, {}) == []  # historical probes lack these fields


def test_replay_min_hold(tmp_path):
    # m7-segroute62: a PC-made press file's 1-pass holds replay on Redux with --min-hold 1 (redux/jev_probe.lua MML_JEV_MIN_HOLD)
    f = tmp_path / "short.press"
    f.write_text("pass:10 UP,1\npass:20 CROSS,3\n")
    with pytest.raises(jev_play.SetupError, match="hold must be 4"):
        jev_play.load_script_file(f)
    assert [p["hold"] for p in jev_play.load_script_file(f, min_hold=1)] == [1, 3]
    for bad in ("0", "5"):
        with pytest.raises(SystemExit):
            jev_play.main(["replay", str(f), "--min-hold", bad])
