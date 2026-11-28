"""tools/team_profile.py: a spec's extra_flags reach Claude panes too (m7-tokstartu1, user 2026-11-26 token savings 9.1).

The Claude reviewers share ~/MML1 with the orchestrator, so they cannot deny the tools they never use in a settings file of
their own; a profile group carries `--disallowedTools=...` instead. Codex panes keep the arguments they had.
"""

import subprocess
import sys
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(REPO / "tools"))

import team_profile  # noqa: E402

DENY = "--disallowedTools=Artifact,Workflow,Agent,ScheduleWakeup,SendFeedback,AskUserQuestion,ListAgents,ReadNotifications,ReportFindings"


def claude_spec(**extra):
    return {"agent": "claude", "model": "claude-opus-5-5", "effort": "medium", "autocompact": 120000, **extra}


def codex_spec(**extra):
    return {"agent": "codex", "model": "gpt-6.1-sol", "effort": "medium", "autocompact": 150000, **extra}


def test_a_claude_spec_without_extra_flags_keeps_its_arguments():
    args = team_profile.start_args(claude_spec(), "reviewer2", {}, "/h")
    assert args == ["--model", "claude-opus-5-5", "--effort", "medium", "-n", "MML Reviewer 2",
                    "--remote-control", "MML Reviewer 2"]


@pytest.mark.parametrize("flags", [[], None])
def test_an_empty_or_null_extra_flags_list_adds_nothing(flags):
    assert team_profile.start_args(claude_spec(extra_flags=flags), "reviewer", {}, "/h") == \
        team_profile.start_args(claude_spec(), "reviewer", {}, "/h")


def test_a_claude_spec_with_extra_flags_appends_them_after_the_title():
    args = team_profile.start_args(claude_spec(extra_flags=[DENY, "--disallowedTools Workflow,Agent", '--x "~/a"']),
                                   "reviewer", {}, "/h")
    assert args == ["--model", "claude-opus-5-5", "--effort", "medium", "-n", "MML Reviewer", "--remote-control",
                    "MML Reviewer", DENY, "--disallowedTools", "Workflow,Agent", "--x", '"/h/a"']


def test_a_claude_coder_keeps_its_model_override_and_gets_its_extra_flags():
    args = team_profile.start_args(claude_spec(extra_flags=[DENY]), "coder2", {"MML_CODER_MODEL": "claude-x"}, "/h")
    assert args[:2] == ["--model", "claude-x"] and args[-1] == DENY


def test_codex_arguments_are_unchanged():
    spec = codex_spec(extra_flags=["-c service_tier=default", "--disable fast_mode",
                                   '-c sandbox_workspace_write.writable_roots=["~/MML1/.git/worktrees"]'])
    assert team_profile.start_args(spec, "reviewer3", {}, "/h") == [
        "-m", "gpt-6.1-sol", "-c", "model_reasoning_effort=medium", "-c", "model_auto_compact_token_limit=150000",
        "-c", "service_tier=default", "--disable", "fast_mode",
        "-c", 'sandbox_workspace_write.writable_roots=["/h/MML1/.git/worktrees"]']
    assert team_profile.start_args(codex_spec(), "reviewer3", {}, "/h") == [
        "-m", "gpt-6.1-sol", "-c", "model_reasoning_effort=medium", "-c", "model_auto_compact_token_limit=150000"]


def test_the_helper_resolves_a_reviewer_group_with_extra_flags(tmp_path):
    f = tmp_path / "p.yaml"
    f.write_text(f"""active: lean
profiles:
  lean:
    opus_review_medium:
      agent: claude
      model: claude-opus-5-5
      effort: medium
      extra_flags: ["{DENY}"]
    coders: {{agent: claude, model: claude-opus-5-5, effort: medium}}
    hard_coders: lean.coders
    reviewers:
      per_pane:
        mml-reviewer: lean.opus_review_medium
        mml-reviewer2: lean.coders
""")
    out = subprocess.run([sys.executable, str(REPO / "tools" / "team_profile.py"), "--file", str(f), "reviewer", "reviewer2",
                          "coder"], capture_output=True, text=True, check=True).stdout.splitlines()
    us = team_profile.US
    assert out[0] == f"profile{us}lean"
    assert out[1] == us.join(["reviewer", "claude", "--model", "claude-opus-5-5", "--effort", "medium", "-n", "MML Reviewer",
                              "--remote-control", "MML Reviewer", DENY])
    assert out[2].split(us)[-1] == "MML Reviewer 2" and out[3].split(us)[-1] == "MML Coder"


def test_start_args_prints_one_panes_claude_arguments_one_per_line(tmp_path):
    f = tmp_path / "p.yaml"
    f.write_text("""active: lean
profiles:
  lean:
    coders: {agent: claude, model: claude-opus-5-5, effort: medium}
    hard_coders: {agent: codex, model: gpt-6.1-sol, effort: medium}
    reviewers: {agent: codex, model: gpt-6.1-sol, effort: medium}
""")
    run = lambda *a: subprocess.run([sys.executable, str(REPO / "tools" / "team_profile.py"), "--file", str(f), *a], capture_output=True, text=True)  # noqa: E731
    a, b = run("--start-args", "mml-coder2"), run("--start-args", "coder2")
    assert a.returncode == 0 and a.stdout == b.stdout == "--model\nclaude-opus-5-5\n--effort\nmedium\n-n\nMML Coder 2\n--remote-control\nMML Coder 2\n"
    c = run("--start-args", "mml-coder5")
    assert c.returncode == 4 and c.stdout == "" and "runs codex" in c.stderr
    assert run("--start-args", "mml-coder5", "--agent", "codex").returncode == 0
    assert run("--start-args", "mml-nobody").returncode == 2
    assert run("--start-args", "coder2", "coder3").returncode == 2 and run("--start-args", "coder2", "--show").returncode == 2
