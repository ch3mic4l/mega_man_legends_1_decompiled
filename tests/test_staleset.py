"""Tests for tools/orch/staleset.py (m7-staleset20a): stale settings detection for servbot-dispatch."""
import os
from pathlib import Path
import subprocess
import sys
import time

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from orch import staleset as ss  # noqa: E402

T0 = 1_798_000_000  # base commit timestamp


def _git(repo, *args, commit_ts=None):
    env = dict(os.environ)
    if commit_ts is not None:
        stamp = f"{commit_ts} +0000"
        env["GIT_AUTHOR_DATE"] = stamp
        env["GIT_COMMITTER_DATE"] = stamp
    return subprocess.check_output(["git", "-C", str(repo), *args], text=True, env=env).strip()


def _make_repo(tmp_path, tracked_text, overlay_text=None, commit_ts=T0, overlay_mtime=None):
    repo = tmp_path / "repo"
    repo.mkdir()
    _git(repo, "init", "-q", "-b", "mml1-2.0")
    _git(repo, "config", "user.name", "Test")
    _git(repo, "config", "user.email", "test@example.org")
    cfg = repo / "config" / "servbot.yaml"
    cfg.parent.mkdir(parents=True)
    cfg.write_text(tracked_text)
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "init", commit_ts=commit_ts)
    if overlay_text is not None:
        ov = repo / "config" / "local" / "servbot.local.yaml"
        ov.parent.mkdir(parents=True, exist_ok=True)
        ov.write_text(overlay_text)
        mt = commit_ts if overlay_mtime is None else overlay_mtime
        os.utime(ov, (mt, mt))
    return repo


def _systemctl_out(active="active", sub="running", pid="12345", start_ts=T0 + 10, load="loaded"):
    return (
        f"LoadState={load}\n"
        f"ActiveState={active}\n"
        f"SubState={sub}\n"
        f"MainPID={pid}\n"
        f"ExecMainStartTimestamp=@{start_ts}\n"
    )


def _make_runner(systemctl_resp, git_override=None):
    """Fake systemctl + real git (with optional per-subcommand override)."""
    def runner(cmd):
        if cmd[0] == "systemctl":
            if callable(systemctl_resp):
                return systemctl_resp(cmd)
            return systemctl_resp
        if cmd[0] == "git" and git_override is not None:
            res = git_override(cmd)
            if res is not None:
                return res
        p = subprocess.run(cmd, capture_output=True, text=True, timeout=15)
        return p.returncode, p.stdout, p.stderr
    return runner


BASE_YAML = (
    "overlay: local/servbot.local.yaml\n"
    "review_lint:\n"
    "  command: [python, old_lint.py]\n"
    "pre_review:\n"
    "  command: [python, old_pre.py]\n"
    "panes:\n"
    "  pane_a: {model: alpha, enabled: true}\n"
)

OVERLAY_YAML = "panes:\n  pane_a: {model: beta, enabled: true}\n"


# --- Brief item 2 core cases -------------------------------------------------

def test_tracked_file_changed(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0)
    # Service starts at T0 + 10.
    start_ts = T0 + 10
    # Later commit at T0 + 60 changes review_lint and pre_review.
    cfg = repo / "config/servbot.yaml"
    cfg.write_text(BASE_YAML.replace("old_lint.py", "new_lint.py").replace("old_pre.py", "new_pre.py"))
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "update checks", commit_ts=T0 + 60)

    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=start_ts), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert res.changed_keys == ("pre_review", "review_lint")
    assert res.line is not None
    assert "SETTINGS changed since servbot-dispatch started " in res.line
    assert "pre_review, review_lint" in res.line
    assert 'restart it after a "pass:" line' in res.line


def test_tracked_file_changed_across_merge_commit(tmp_path):
    """--first-parent catches a branch commit authored before service start but merged after start."""
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0)
    _git(repo, "checkout", "-q", "-b", "feature")
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_lint.py", "merged_lint.py"))
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "branch change", commit_ts=T0 + 5)
    _git(repo, "checkout", "-q", "mml1-2.0")
    # Service starts at T0 + 10 (before the merge at T0 + 60, after the branch commit at T0 + 5).
    _git(repo, "merge", "--no-ff", "-qm", "merge feature", "feature", commit_ts=T0 + 60)

    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert res.changed_keys == ("review_lint",)


def test_overlay_changed(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0 + 50)
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert res.changed_keys == ("panes",)
    assert "panes" in res.line
    assert "prior overlay values not known" in res.line
    assert 'restart it after a "pass:" line' in res.line


def test_both_tracked_and_overlay_changed(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0 + 50)
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_lint.py", "new_lint.py"))
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "update lint", commit_ts=T0 + 40)

    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert res.changed_keys == ("panes", "review_lint")
    assert "panes, review_lint" in res.line
    assert "prior overlay values not known" in res.line


def test_comment_only_change_gives_no_line(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0)
    (repo / "config/servbot.yaml").write_text("# explanatory comment\n" + BASE_YAML)
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "comment only", commit_ts=T0 + 60)

    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "same"
    assert res.line is None


def test_service_restarted_after_change_gives_no_line(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0 + 50)
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_lint.py", "new_lint.py"))
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "update lint", commit_ts=T0 + 40)

    # Service restarted at T0 + 100 (after both tracked commit and overlay mtime).
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(pid="22222", start_ts=T0 + 100), "")), localtime=time.gmtime)
    assert res.status == "same"
    assert res.line is None


@pytest.mark.parametrize("ts_val", ["", "n/a", "@0", "Wed 2026-12-23 03:39:52 PST", "@abc"])
def test_start_time_not_readable(tmp_path, ts_val):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    out = f"LoadState=loaded\nActiveState=active\nSubState=running\nMainPID=123\nExecMainStartTimestamp={ts_val}\n"
    res = ss.check(repo, runner=_make_runner((0, out, "")))
    assert res.status == "unknown"
    assert "could not compare" in res.line and "not known" in res.line


@pytest.mark.parametrize("where", ["tracked", "overlay", "historical"])
def test_broken_yaml_file(tmp_path, where):
    if where == "historical":
        repo = _make_repo(tmp_path, "review_lint: [unclosed\n", commit_ts=T0)
        (repo / "config/servbot.yaml").write_text(BASE_YAML)
        _git(repo, "add", "config/servbot.yaml")
        _git(repo, "commit", "-qm", "fix yaml", commit_ts=T0 + 60)
    elif where == "overlay":
        repo = _make_repo(tmp_path, BASE_YAML, "panes: [unclosed\n", commit_ts=T0, overlay_mtime=T0)
    else:
        repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
        (repo / "config/servbot.yaml").write_text("review_lint: [unclosed\n")

    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")))
    assert res.status == "unknown"
    assert "could not compare" in res.line and "not known" in res.line


# --- Contract matrix (a): Identity -------------------------------------------

@pytest.mark.parametrize("vary", [
    "unit", "main_pid", "start_ts", "start_rev", "config_rel", "overlay_mtime", "today_value",
])
def test_identity_fingerprint_changes_for_each_input(tmp_path, vary):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0 + 50)
    # Also add a second commit at T0 + 20 (still before T0 + 30) so start_rev can vary cleanly.
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_lint.py", "v2_lint.py"))
    _git(repo, "add", "config/servbot.yaml")
    _git(repo, "commit", "-qm", "v2", commit_ts=T0 + 20)
    # Add an alternate config file for config_rel test.
    alt = repo / "config/alt.yaml"
    alt.write_text(BASE_YAML)
    _git(repo, "add", "config/alt.yaml")
    _git(repo, "commit", "-qm", "alt", commit_ts=T0 + 25)
    # Working-tree edit so status is always "changed".
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_lint.py", "v3_lint.py"))
    alt.write_text(BASE_YAML.replace("old_lint.py", "v3_lint.py"))

    base = ss.check(
        repo, unit="servbot-dispatch", config_rel="config/servbot.yaml",
        runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 30), "")),
        localtime=time.gmtime,
    )
    assert base.status == "changed" and base.fingerprint

    if vary == "unit":
        other = ss.check(repo, unit="servbot-other", runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 30), "")), localtime=time.gmtime)
    elif vary == "main_pid":
        other = ss.check(repo, runner=_make_runner((0, _systemctl_out(pid="101", start_ts=T0 + 30), "")), localtime=time.gmtime)
    elif vary == "start_ts":
        other = ss.check(repo, runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 31), "")), localtime=time.gmtime)
    elif vary == "start_rev":
        other = ss.check(repo, runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 10), "")), localtime=time.gmtime)
    elif vary == "config_rel":
        other = ss.check(repo, config_rel="config/alt.yaml", runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 30), "")), localtime=time.gmtime)
    elif vary == "overlay_mtime":
        os.utime(repo / "config/local/servbot.local.yaml", (T0 + 55, T0 + 55))
        other = ss.check(repo, runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 30), "")), localtime=time.gmtime)
    elif vary == "today_value":
        (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_lint.py", "v4_lint.py"))
        other = ss.check(repo, runner=_make_runner((0, _systemctl_out(pid="100", start_ts=T0 + 30), "")), localtime=time.gmtime)
    assert other.status == "changed"
    assert other.fingerprint != base.fingerprint


# --- Contract matrix (b): Fail closed ----------------------------------------

@pytest.mark.parametrize("fault", [
    "missing_config", "non_mapping_config", "nested_overlay", "broken_symlink_overlay",
    "config_outside_repo", "systemctl_oserror", "systemctl_timeout",
    "git_revlist_empty", "git_revlist_timeout", "git_show_timeout", "missing_systemd_prop",
])
def test_fail_closed_states(tmp_path, fault):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    runner = _make_runner((0, _systemctl_out(start_ts=T0 + 10), ""))
    config_rel = "config/servbot.yaml"

    if fault == "missing_config":
        (repo / "config/servbot.yaml").unlink()
    elif fault == "non_mapping_config":
        (repo / "config/servbot.yaml").write_text("- not-a-mapping\n")
    elif fault == "nested_overlay":
        ov = repo / "config/local/servbot.local.yaml"
        ov.parent.mkdir(parents=True, exist_ok=True)
        ov.write_text("overlay: another.yaml\n")
    elif fault == "broken_symlink_overlay":
        ov = repo / "config/local/servbot.local.yaml"
        ov.parent.mkdir(parents=True, exist_ok=True)
        ov.symlink_to(repo / "config/local/does-not-exist.yaml")
    elif fault == "config_outside_repo":
        outside = tmp_path / "outside.yaml"
        outside.write_text(BASE_YAML)
        config_rel = str(outside)
    elif fault == "systemctl_oserror":
        def boom(_cmd):
            raise FileNotFoundError("systemctl")
        runner = _make_runner(boom)
    elif fault == "systemctl_timeout":
        def tout(cmd):
            raise subprocess.TimeoutExpired(cmd, 15)
        runner = _make_runner(tout)
    elif fault == "git_revlist_empty":
        runner = _make_runner((0, _systemctl_out(start_ts=T0 - 100), ""))
    elif fault == "git_revlist_timeout":
        def gtout(cmd):
            if "rev-list" in cmd:
                raise subprocess.TimeoutExpired(cmd, 15)
            return None
        runner = _make_runner((0, _systemctl_out(start_ts=T0 + 10), ""), git_override=gtout)
    elif fault == "git_show_timeout":
        def gtout(cmd):
            if "show" in cmd:
                raise subprocess.TimeoutExpired(cmd, 15)
            return None
        runner = _make_runner((0, _systemctl_out(start_ts=T0 + 10), ""), git_override=gtout)
    elif fault == "missing_systemd_prop":
        runner = _make_runner((0, "LoadState=loaded\nActiveState=active\nSubState=running\nMainPID=123\n", ""))

    res = ss.check(repo, config_rel=config_rel, runner=runner)
    assert res.status == "unknown"
    assert res.line and "could not compare" in res.line


# --- Contract matrix (c): Exit status ----------------------------------------

@pytest.mark.parametrize("child", ["systemctl", "git-rev-list", "git-show"])
def test_child_nonzero_exit_fails_closed(tmp_path, child):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    if child == "systemctl":
        runner = _make_runner((3, "", "unit error"))
    elif child == "git-rev-list":
        runner = _make_runner(
            (0, _systemctl_out(start_ts=T0 + 10), ""),
            git_override=lambda cmd: (128, "", "fatal: bad rev") if "rev-list" in cmd else None,
        )
    else:
        runner = _make_runner(
            (0, _systemctl_out(start_ts=T0 + 10), ""),
            git_override=lambda cmd: (128, "", "fatal: missing path") if "show" in cmd else None,
        )
    res = ss.check(repo, runner=runner)
    assert res.status == "unknown"
    assert "exit " in res.line


# --- Contract matrix (d): Oracle (independent source) ------------------------

def test_oracle_uses_git_baseline_not_working_tree(tmp_path):
    """Mutating only the working-tree file is caught because the baseline comes from git."""
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0)
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("old_pre.py", "mutated_pre.py"))
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert res.changed_keys == ("pre_review",)


# --- Contract matrix (e): Foreign syntax -------------------------------------

@pytest.mark.parametrize("bad_line", [
    "LoadState=loaded\nActiveState=active\nNOT_A_KV_LINE\nSubState=running\nMainPID=1\nExecMainStartTimestamp=@10\n",
    "LoadState=loaded\nActiveState=active\nSubState=running\nMainPID=0\nExecMainStartTimestamp=@10\n",
    "LoadState=loaded\nActiveState=active\nSubState=running\nMainPID=abc\nExecMainStartTimestamp=@10\n",
    "LoadState=loaded\nLoadState=loaded\nActiveState=active\nSubState=running\nMainPID=1\nExecMainStartTimestamp=@10\n",
])
def test_foreign_syntax_systemd_refused(tmp_path, bad_line):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    res = ss.check(repo, runner=_make_runner((0, bad_line, "")))
    assert res.status == "unknown"


@pytest.mark.parametrize("bad_rev", [
    "",
    "abc1234",
    f"{T0} {'A' * 40}",
    f"{T0} {'a' * 39}",
    f"0 {'a' * 40}",
    f"{'a' * 40}",
    f"{T0} {'a' * 40}\n{T0} {'b' * 40}",
])
def test_foreign_syntax_git_sha_refused(tmp_path, bad_rev):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    runner = _make_runner(
        (0, _systemctl_out(start_ts=T0 + 10), ""),
        git_override=lambda cmd: (0, bad_rev + "\n", "") if "rev-list" in cmd else None,
    )
    res = ss.check(repo, runner=runner)
    assert res.status == "unknown"


# --- Contract matrix (f): Input states ---------------------------------------

@pytest.mark.parametrize("active,sub,expected", [
    ("active", "running", "same"),
    ("inactive", "dead", "inactive"),
    ("deactivating", "stop-sigterm", "inactive"),
    ("failed", "failed", "inactive"),
    ("activating", "start-pre", "unknown"),
    ("reloading", "reload", "unknown"),
    ("active", "exited", "unknown"),
    ("bogus", "running", "unknown"),
])
def test_input_states_systemd_closed_list(tmp_path, active, sub, expected):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0)
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(active=active, sub=sub, start_ts=T0 + 10), "")))
    assert res.status == expected


def test_input_states_overlay_absent_and_target_changed(tmp_path):
    # No overlay file on disk -> same.
    repo = _make_repo(tmp_path, BASE_YAML, overlay_text=None, commit_ts=T0)
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")))
    assert res.status == "same"

    # Overlay target changed in tracked config -> changed with "prior overlay values not known".
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("local/servbot.local.yaml", "local/other.local.yaml"))
    res2 = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res2.status == "changed"
    assert "prior overlay values not known" in res2.line


# --- Reviewer-question edge cases (same-second, LoadState, deleted overlay, bool/int) ---

@pytest.mark.parametrize("load_state", ["not-found", "masked", "error", "bad-setting", "stub"])
def test_unloaded_unit_fails_closed_not_inactive(tmp_path, load_state):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(active="inactive", sub="dead", pid="0", start_ts=0, load=load_state), "")))
    assert res.status == "unknown"
    assert "not known" in res.line


def test_same_second_commit_is_unknown_not_same(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0), "")))
    assert res.status == "unknown"
    assert "same second" in res.line and "not known" in res.line


def test_same_second_overlay_write_is_changed(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0 + 10)
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert "prior overlay values not known" in res.line


def test_deleted_overlay_after_start_is_changed(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, OVERLAY_YAML, commit_ts=T0, overlay_mtime=T0)
    ov = repo / "config/local/servbot.local.yaml"
    os.utime(ov.parent, (T0, T0))
    # Before deletion: same.
    res0 = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res0.status == "same"
    # Delete overlay after service start: directory mtime moves past start_ts.
    ov.unlink()
    os.utime(ov.parent, (T0 + 50, T0 + 50))
    res1 = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res1.status == "changed"
    assert res1.changed_keys == ("overlay",)
    assert "prior overlay values not known" in res1.line


def test_bool_vs_int_change_is_detected(tmp_path):
    repo = _make_repo(tmp_path, BASE_YAML, commit_ts=T0)
    (repo / "config/servbot.yaml").write_text(BASE_YAML.replace("enabled: true", "enabled: 1"))
    res = ss.check(repo, runner=_make_runner((0, _systemctl_out(start_ts=T0 + 10), "")), localtime=time.gmtime)
    assert res.status == "changed"
    assert res.changed_keys == ("panes",)
