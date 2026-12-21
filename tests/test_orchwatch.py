"""tools/orch/orchwatch.py, the wake watchdog for a stalled orchestrator (m7-retrotool24): injected clock, fake herdr runner, a tmp orch
directory; never the real pane."""
import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "orch"))
import orchwatch as ow  # noqa: E402

NOW = 1_800_000_000.0
M = 60.0
CFG = dict(ow.DEFAULTS)
STARVED = ("coder_starved_minutes", "mml-coder3", "free 40m")
TIP = ("tip_ready_minutes", "lane4", "ready 45m")
CTX = ("orch_context_tokens", "mml-orchestrator", "150,000 tokens")
OTHER = ("origin_behind_hours", "master", "2 commits")


class Herdr:
    """A fake runner: records every command; `fail` = an exit code, `raise_` = an exception (herdr not installed)."""

    def __init__(self, fail=0, raise_=None):
        self.calls, self.fail, self.raise_ = [], fail, raise_

    def __call__(self, cmd):
        self.calls.append(cmd)
        if self.raise_:
            raise self.raise_
        return self.fail, "", "boom" if self.fail else ""

    def kinds(self):
        return [c[1] for c in self.calls]


def state(tmp_path):
    p = tmp_path / ow.STATE_NAME
    return json.loads(p.read_text()) if p.exists() else None


def test_stall_sends_one_prompt_and_records_it(tmp_path):
    h = Herdr()
    poll = NOW - 45 * M
    assert ow.check([STARVED, TIP, OTHER], poll, NOW, tmp_path, CFG, h) == "prompted"
    assert len(h.calls) == 1
    cmd = h.calls[0]
    assert cmd[:4] == ["herdr", "agent", "prompt", "mml-orchestrator"]
    assert "45m ago (limit 30m)" in cmd[4]
    assert "coder_starved_minutes (mml-coder3)" in cmd[4] and "tip_ready_minutes (lane4)" in cmd[4]
    assert "origin_behind_hours" not in cmd[4] and "session_cycle" not in cmd[4]
    st = state(tmp_path)
    assert st["stall_poll"] == poll and st["prompted_at"] == NOW and st["notified_at"] is None


def test_context_alert_adds_cycle_first(tmp_path):
    h = Herdr()
    assert ow.check([STARVED, CTX], NOW - 31 * M, NOW, tmp_path, CFG, h) == "prompted"
    assert "cycle first (tools/session_cycle.py)" in h.calls[0][4]


def test_second_run_same_stall_notifies_the_user_once_and_never_prompts_again(tmp_path):
    h = Herdr()
    poll = NOW - 45 * M
    ow.check([STARVED], poll, NOW, tmp_path, CFG, h)
    assert ow.check([STARVED], poll, NOW + 15 * M, tmp_path, CFG, h) == "notified"
    assert h.kinds() == ["agent", "notification"]
    n = h.calls[1]
    assert n[:4] == ["herdr", "notification", "show", "MML orchestrator stalled"] and "--body" in n
    assert "60m" in n[n.index("--body") + 1]
    assert state(tmp_path)["notified_at"] == NOW + 15 * M
    # the stall goes on: nothing more
    assert ow.check([STARVED], poll, NOW + 30 * M, tmp_path, CFG, h) == "waiting"
    assert len(h.calls) == 2


def test_new_poll_clears_the_state_and_a_later_stall_prompts_again(tmp_path):
    h = Herdr()
    ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, CFG, h)
    assert ow.check([STARVED], NOW + 10 * M, NOW + 15 * M, tmp_path, CFG, h) == "cleared"
    assert state(tmp_path) is None and len(h.calls) == 1
    # that poll goes stale too: a new stall, a new prompt (not a notification)
    assert ow.check([STARVED], NOW + 10 * M, NOW + 45 * M, tmp_path, CFG, h) == "prompted"
    assert h.kinds() == ["agent", "agent"]


def test_no_alert_or_fresh_poll_or_no_wake_state_does_nothing(tmp_path):
    h = Herdr()
    assert ow.check([], NOW - 5 * 60 * M, NOW, tmp_path, CFG, h) == "quiet"
    assert ow.check([OTHER, CTX], NOW - 5 * 60 * M, NOW, tmp_path, CFG, h) == "quiet"
    assert ow.check([STARVED], NOW - 29 * M, NOW, tmp_path, CFG, h) == "quiet"
    assert ow.check([STARVED], None, NOW, tmp_path, CFG, h) == "no-poll"
    assert h.calls == [] and state(tmp_path) is None


@pytest.mark.parametrize("herdr", [Herdr(raise_=OSError("No such file or directory: 'herdr'")), Herdr(fail=1),
                                   Herdr(raise_=RuntimeError("cannot run herdr"))])
def test_herdr_unavailable_is_a_warning_and_records_nothing(tmp_path, capsys, herdr):
    assert ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, CFG, herdr) == "failed"
    assert state(tmp_path) is None
    assert "orchwatch: warning: herdr agent prompt mml-orchestrator failed" in capsys.readouterr().err
    # herdr back on the next run: the prompt goes out then
    h = Herdr()
    assert ow.check([STARVED], NOW - 45 * M, NOW + 15 * M, tmp_path, CFG, h) == "prompted"


def test_notification_failure_retries_next_run(tmp_path):
    ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, CFG, Herdr())
    assert ow.check([STARVED], NOW - 45 * M, NOW + 15 * M, tmp_path, CFG, Herdr(fail=2)) == "failed"
    assert state(tmp_path)["notified_at"] is None
    assert ow.check([STARVED], NOW - 45 * M, NOW + 30 * M, tmp_path, CFG, Herdr()) == "notified"


def test_dry_run_sends_and_writes_nothing(tmp_path, capsys):
    h = Herdr()
    assert ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, CFG, h, dry_run=True) == "would-prompt"
    assert "would prompt mml-orchestrator" in capsys.readouterr().out
    ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, CFG, h)
    before = (tmp_path / ow.STATE_NAME).read_text()
    assert ow.check([STARVED], NOW - 45 * M, NOW + 15 * M, tmp_path, CFG, h, dry_run=True) == "would-notify"
    assert ow.check([STARVED], NOW + 5 * M, NOW + 15 * M, tmp_path, CFG, h, dry_run=True) == "would-clear"
    assert (tmp_path / ow.STATE_NAME).read_text() == before and len(h.calls) == 1


def test_config_agent_threshold_and_switches(tmp_path):
    h = Herdr()
    cfg = ow.load({"agent": "orch2", "poll_stale_minutes": 60, "notify_user": False})
    assert ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, cfg, h) == "quiet"
    assert ow.check([STARVED], NOW - 61 * M, NOW, tmp_path, cfg, h) == "prompted"
    assert h.calls[0][3] == "orch2" and "(limit 60m)" in h.calls[0][4]
    assert ow.check([STARVED], NOW - 61 * M, NOW + 15 * M, tmp_path, cfg, h) == "waiting"  # notify_user off
    assert ow.check([STARVED], NOW - 61 * M, NOW, tmp_path, ow.load({"enabled": False}), h) == "off"
    assert len(h.calls) == 1


@pytest.mark.parametrize("section", ["x", {"bogus": 1}, {"enabled": "yes"}, {"agent": ""}, {"poll_stale_minutes": -1},
                                     {"poll_stale_minutes": True}, {"poll_stale_minutes": float("nan")}])
def test_bad_config_is_refused(section):
    with pytest.raises(ow.ConfigError):
        ow.load(section)


def test_unreadable_state_file_counts_as_no_stall(tmp_path, capsys):
    (tmp_path / ow.STATE_NAME).write_text("{not json")
    assert ow.check([STARVED], NOW - 45 * M, NOW, tmp_path, CFG, Herdr()) == "prompted"
    assert "unreadable" in capsys.readouterr().err
