"""tools/orch/mkbrief.py brief text (m7-slmjs1 r1; m7-mkbriefcoder1 r1): the coder brief
names the two pane exceptions, the gate helper, the keep-working rule for the per-commit check and honest job sizes; the review brief
runs the report lint in the pane or reads the dispatcher's job; optional coder= sets task and review labels consistently."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import mkbrief  # noqa: E402


def run_mkbrief(tmp_path, spec_text, subdir="team"):
    team = tmp_path / subdir
    obl = tmp_path / "obl.md"
    obl.write_text("Obligations.")
    spec = tmp_path / f"{subdir}_spec.py"
    spec.write_text(spec_text)
    r = subprocess.run([sys.executable, str(ROOT / "tools/orch/mkbrief.py"), str(spec), "--team-dir", str(team), "--obligations", str(obl)],
                       capture_output=True, text=True)
    return r, team


def briefs(tmp_path, lane=None, codex=False, coder=None, subdir="team"):
    extra = "" if coder is None else f", coder={coder!r}"
    r, team = run_mkbrief(
        tmp_path,
        f"brief('demo', {lane!r}, 'T', 'Do.', 'pytest', 'Look.', {codex!r}{extra})\n",
        subdir=subdir,
    )
    assert r.returncode == 0, r.stderr
    return (" ".join((team / "m7-demo-r1-task.md").read_text().split()),
            " ".join((team / "m7-demo-r1-review-task.md").read_text().split()))


def test_coder_brief_names_the_pane_exceptions_and_the_gate(tmp_path):
    task, _ = briefs(tmp_path)
    assert "`tools/reportlint.py` and `tools/claimslint.py --add`/`--release`" in task
    assert "tools/mjs/gate.py --task ID --kind commit" in task and "never park on it" in task
    assert "checks `-c 4`, lints `-c 1`/`-c 2`" in task
    assert "-c 8 -m 12G -t 4h" not in task


def test_review_brief_lint_in_the_pane_or_the_dispatchers_job(tmp_path):
    _, review = briefs(tmp_path)
    assert "tools/reportlint.py REPORT --brief BRIEF --tree TREE` in the pane" in review
    assert "read the job your prompt names" in review


def test_lane9_brief_names_the_pane_model_and_worktree(tmp_path):
    task, review = briefs(tmp_path, "lane9")
    assert "**mml-coder9** (Codex GPT-6.3 Astra medium)" in task
    assert "in `~/MML1-lane9` on branch `lane9`" in task
    assert "~/MML1-lane9" in review


@pytest.mark.parametrize("lane,codex,equiv_coder", [
    (None, True, "opus"),
    (None, False, "sol"),
    ("lane8", False, "astra"),
])
def test_default_unchanged_byte_identical(tmp_path, lane, codex, equiv_coder):
    r_old, team_old = run_mkbrief(
        tmp_path,
        f"brief('demo', {lane!r}, 'T', 'Do.', 'pytest', 'Look.', {codex!r})\n",
        subdir="old",
    )
    r_none, team_none = run_mkbrief(
        tmp_path,
        f"brief('demo', {lane!r}, 'T', 'Do.', 'pytest', 'Look.', {codex!r}, coder=None)\n",
        subdir="none",
    )
    r_key, team_key = run_mkbrief(
        tmp_path,
        f"brief('demo', {lane!r}, 'T', 'Do.', 'pytest', 'Look.', {codex!r}, coder={equiv_coder!r})\n",
        subdir="key",
    )
    assert r_old.returncode == 0, r_old.stderr
    assert r_none.returncode == 0, r_none.stderr
    assert r_key.returncode == 0, r_key.stderr
    for fname in ("m7-demo-r1-task.md", "m7-demo-r1-review-task.md"):
        old_bytes = (team_old / fname).read_bytes()
        none_bytes = (team_none / fname).read_bytes()
        key_bytes = (team_key / fname).read_bytes()
        # Normalize only the per-run team directory path so byte-identity checks the full template.
        assert none_bytes.replace(str(team_none).encode(), str(team_old).encode()) == old_bytes
        assert key_bytes.replace(str(team_key).encode(), str(team_old).encode()) == old_bytes


CODER_CASES = [
    ("opus", "Claude Opus 5.5", "Codex"),
    ("sol", "Codex GPT-6.1 Sol medium", "Claude Opus"),
    ("astra", "Codex GPT-6.3 Astra medium", "Claude Opus"),
    ("neon", "agy Gemini 4 Neon medium", "Codex"),
]


@pytest.mark.parametrize("key,expected_model,expected_rv", CODER_CASES)
@pytest.mark.parametrize("codex", [True, False])
def test_coder_keyword_sets_matching_task_and_review_labels(tmp_path, key, expected_model, expected_rv, codex):
    task, review = briefs(tmp_path, lane=None, codex=codex, coder=key, subdir=f"{key}_{codex}")
    assert f"You are **the coder the queue gave this task to** ({expected_model})," in task
    assert f"The coder is {expected_model}: you are the cross-provider ({expected_rv}) reviewer." in review


def test_coder_keyword_overrides_bound_lane_model_and_reviewer(tmp_path):
    task, review = briefs(tmp_path, lane="lane4", codex=False, coder="neon", subdir="lane4_neon")
    assert "You are **mml-coder4** (agy Gemini 4 Neon medium), fresh session, in `~/MML1-lane4` on branch `lane4`." in task
    assert "The coder is agy Gemini 4 Neon medium: you are the cross-provider (Codex) reviewer." in review


def test_reviewer_provider_never_matches_coder_provider():
    assert set(mkbrief.CODERS) == {"opus", "sol", "astra", "neon"}
    for key, (model, rv) in mkbrief.CODERS.items():
        coder_tokens = set(model.lower().split())
        rv_tokens = set(rv.lower().split())
        assert coder_tokens.isdisjoint(rv_tokens), f"{key}: {model!r} overlaps reviewer {rv!r}"


@pytest.mark.parametrize("bad", ["unknown", "", "Opus", "fable"])
def test_unknown_coder_raises_and_writes_nothing(tmp_path, bad):
    r, team = run_mkbrief(
        tmp_path,
        f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, coder={bad!r})\n",
        subdir=f"bad_{bad or 'empty'}",
    )
    assert r.returncode != 0
    assert "ValueError" in r.stderr
    assert not team.exists() or list(team.iterdir()) == []


# Contract matrix for tool briefs (m7-retrotool33; retro 2026-12-17 #1)

def matrix_briefs(tmp_path, title="T", body="Do.", tool_arg="", subdir="team"):
    r, team = run_mkbrief(tmp_path, f"brief('demo', None, {title!r}, {body!r}, 'pytest', 'Look.', True{tool_arg})\n", subdir=subdir)
    assert r.returncode == 0, r.stderr
    return (team / "m7-demo-r1-task.md").read_text(), (team / "m7-demo-r1-review-task.md").read_text()


MATRIX_CASES = [
    # (case, title, body, tool keyword, matrix expected)
    ("plain", "T", "Do.", "", False),
    ("body_path", "T", "Fix `tools/orch/mkbrief.py`.", "", True),
    ("title_path", "tools/reportlint.py: one more rule", "Do.", "", True),
    ("abs_path", "T", "Read ~/MML1/tools/next.py first.", "", True),
    ("word_only", "T", "The tools are fine; mytools/x.py and my-tools/y are no tools path.", "", False),
    ("none_plain", "T", "Do.", ", tool=None", False),
    ("none_path", "T", "Fix tools/a.py.", ", tool=None", True),
    ("forced_on", "T", "Do.", ", tool=True", True),
    ("forced_off", "T", "Fix tools/a.py.", ", tool=False", False),
]


@pytest.mark.parametrize("case,title,body,tool_arg,expected", MATRIX_CASES, ids=[c[0] for c in MATRIX_CASES])
def test_contract_matrix_only_in_tool_briefs(tmp_path, case, title, body, tool_arg, expected):
    """Each input that selects the matrix (title, body, tool=) is changed alone: the other two stay at the plain brief's values."""
    task, review = matrix_briefs(tmp_path, title, body, tool_arg, subdir=case)
    assert ("## Contract matrix" in task) is expected
    assert ("**Contract matrix (tool task):**" in review) is expected


def test_contract_matrix_has_both_required_rows_between_body_and_checks(tmp_path):
    task, review = matrix_briefs(tmp_path, body="Fix tools/a.py.\nLast body line.")
    flat = " ".join(task.split())
    assert task.index("Last body line.") < task.index("## Contract matrix") < task.index("\nChecks (ALL as MJS jobs")
    for part in ("| (a) Identity |", "each resolved range endpoint", "the attempt", "the full task name",
                 "One test per input: it changes only that input and asserts no reuse / no selection",
                 "| (b) Fail closed |", "Each maps to a GAP line or a finding, never to clean",
                 "The report holds a table headed `Contract matrix` with both rows"):
        assert part in flat, part
    assert "never as clean" in review and review.index("Focus: Look.") < review.index("**Contract matrix (tool task):**")
    assert review.rstrip().endswith("then `REVIEW: DONE`.")


def test_tool_brief_differs_from_the_plain_brief_only_by_the_matrix(tmp_path):
    """tool=True adds the section and the review line and changes nothing else (the plain brief stays byte-identical)."""
    plain_task, plain_review = matrix_briefs(tmp_path, subdir="plain")
    tool_task, tool_review = matrix_briefs(tmp_path, tool_arg=", tool=True", subdir="tool")
    norm = lambda text, sub: text.replace(str((tmp_path / sub).resolve()), "TEAM")  # noqa: E731
    assert norm(tool_task, "tool").replace("\n" + mkbrief.MATRIX, "", 1) == norm(plain_task, "plain")
    assert norm(tool_review, "tool").replace(mkbrief.MATRIX_REVIEW, "", 1) == norm(plain_review, "plain")
    assert mkbrief.MATRIX in tool_task and mkbrief.MATRIX_REVIEW in tool_review


@pytest.mark.parametrize("bad", ["'yes'", "'False'", "0", "1", "[]"])
def test_unknown_tool_value_raises_and_writes_nothing(tmp_path, bad):
    """Fail closed: a tool= value that is not True, False or None is refused, never read as "no matrix"."""
    r, team = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Fix tools/a.py.', 'pytest', 'Look.', True, tool={bad})\n", subdir="bad")
    assert r.returncode != 0 and "ValueError: tool must be True, False or None" in r.stderr
    assert not team.exists() or list(team.iterdir()) == []


def test_is_tool_brief_reads_title_and_body_only_when_undecided():
    assert mkbrief.is_tool_brief("tools/x.py", "Do.") and mkbrief.is_tool_brief("T", "see `tools/`")
    assert not mkbrief.is_tool_brief("T", "Do.") and not mkbrief.is_tool_brief("T", "footools/x")
    assert not mkbrief.is_tool_brief("tools/x.py", "tools/y.py", tool=False) and mkbrief.is_tool_brief("T", "Do.", tool=True)
