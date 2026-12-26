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
    ("opus", "Claude Opus 5.6", "Codex"),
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


def test_contract_matrix_has_every_required_row_between_body_and_checks(tmp_path):
    task, review = matrix_briefs(tmp_path, body="Fix tools/a.py.\nLast body line.")
    flat = " ".join(task.split())
    assert task.index("Last body line.") < task.index("## Contract matrix") < task.index("\nChecks (ALL as MJS jobs")
    for part in ("| (a) Identity |", "each resolved range endpoint", "the attempt", "the full task name",
                 "One test per input: it changes only that input and asserts no reuse / no selection",
                 "| (b) Fail closed |", "Each maps to a GAP line or a finding, never to clean",
                 "The report holds a table headed `Contract matrix` with every row below"):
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


# Rows (c)-(e) (m7-retrotool34; retro 2026-12-18 #1): exit status, oracle, foreign syntax, each with its required test

ROWS_CDE = [
    # (row heading, the rule's words, the required test's words)
    ("| (c) Exit status |", "Every child process the tool starts (subprocess, shell pipeline, MJS client, git) has its exit status collected; "
     "a non-zero status is a finding or a GAP line, never ignored and never read as clean",
     "One test per child: it makes only that child exit non-zero and asserts the finding or GAP."),
    ("| (d) Oracle |", "A verifier never builds its expected result from the input it checks",
     "One test per verifier: it corrupts the checked input and asserts a finding"),
    ("| (e) Foreign syntax |", "A parser of YAML, Python strings or git revisions (or another syntax it does not own) lists the forms it "
     "accepts, each named from that syntax's spec, tests each, and fails closed on any other form",
     "One test per accepted form, one per refused form."),
    # row (f) (m7-retrotool35; retro 2026-12-19 #3, its "row (d)")
    ("| (f) Input states |", "Every state something can reach today, or that the brief names as coming, of each input the code reads (a scheduler or "
     "job state, a file's presence, the order of IDs or records, a regex's group count) is decided by a closed list of the states the code accepts",
     "A state outside the list, a missing input or an input out of order is a finding "
     "or a GAP line, never clean. One test per listed state, and one per state outside the list, missing or out of order."),
]


@pytest.mark.parametrize("row,rule,test", ROWS_CDE, ids=["exit_status", "oracle", "foreign_syntax", "input_states"])
def test_contract_matrix_rows_c_to_e_each_carry_their_rule_and_required_test(tmp_path, row, rule, test):
    task, _review = matrix_briefs(tmp_path, body="Fix tools/a.py.")
    line = next(x for x in task.splitlines() if x.startswith(row))
    assert rule in line and test in line and line.endswith("|")


def test_contract_matrix_rows_are_in_order_a_to_e_and_form_one_table(tmp_path):
    task, _review = matrix_briefs(tmp_path, body="Fix tools/a.py.")
    sec = task[task.index("## Contract matrix"):task.index("\nChecks (ALL as MJS jobs")]
    rows = [x.split("|")[1].strip() for x in sec.splitlines() if x.startswith("| (")]
    assert rows == ["(a) Identity", "(b) Fail closed", "(c) Exit status", "(d) Oracle", "(e) Foreign syntax", "(f) Input states"]
    table = [x for x in sec.splitlines() if x.startswith("|")]
    assert table[:2] == ["| Row | Required |", "| --- | --- |"] and all(x.count("|") == 3 for x in table)


def test_contract_matrix_review_line_checks_rows_c_to_e(tmp_path):
    _task, review = matrix_briefs(tmp_path, body="Fix tools/a.py.")
    line = next(x for x in review.splitlines() if x.startswith("**Contract matrix (tool task):**"))
    for part in ("(c) every child process's exit status is collected", "(d) no verifier builds its expected result from the input it checks",
                 "(e) a parser of a foreign syntax (YAML, Python strings, git revisions)",
                 "(f) every state something can reach today, or that the brief names as coming, of each input the code reads (scheduler "
                 "state, file presence, ID order, regex group count) is decided by a closed list, and a state outside it",
                 "a missing or an unordered input is a finding or a GAP", "an ignored exit status, a self-made oracle, an "
                 "unlisted accepted form or an unlisted input state is class=code"):
        assert part in line, part


def test_plain_brief_has_none_of_rows_c_to_e(tmp_path):
    task, review = matrix_briefs(tmp_path)
    assert not any(row in task for row, _r, _t in ROWS_CDE) and "(e) a parser of a foreign syntax" not in review
    assert "(f) every state something can reach" not in review


def test_contract_matrix_header_names_the_row_f_retro(tmp_path):
    task, _review = matrix_briefs(tmp_path, body="Fix tools/a.py.")
    assert "## Contract matrix (tool task; retro 2026-12-17 #1, rows (c)-(e) retro 2026-12-18 #1, row (f) retro 2026-12-19 #3)" in task


# ---- m7-switch20a: the integration branch comes from tools/branches.py

def test_brief_names_the_configured_integration_branch(tmp_path, monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "some-int")
    task, review = briefs(tmp_path)
    assert "**Step 0:** `git merge --no-edit some-int`" in task and "**If some-int has `docs/naming/`" in task
    assert '"$(git merge-base HEAD some-int)" some-int`' in task
    assert "never touch some-int, the frozen mml1-1.0, master or" in task
    assert task.count("mml1-1.0") == 1 and "mml1-1.0" not in review   # only the frozen branch's own mention


def test_malformed_integration_setting_writes_no_brief(tmp_path, monkeypatch):
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "bad..ref")
    r, team = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True)\n")
    assert r.returncode != 0 and "invalid integration branch" in r.stderr
    assert not team.exists() or list(team.iterdir()) == []


def test_scope_rename_only_writes_the_line_the_hook_reads_and_a_review_line(tmp_path):
    """m7-renametool20a: the hook's own pattern finds the line; without scope= neither brief changes."""
    sys.path.insert(0, str(ROOT / "tools"))
    import renamescope
    spec = "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True{})\n"
    texts = {}
    for sub, extra in (("none", ""), ("scoped", ", scope='rename-only'")):
        r, team = run_mkbrief(tmp_path, spec.format(extra), subdir=sub)
        assert r.returncode == 0, r.stderr
        texts[sub] = [(team / f"m7-demo-r1-{kind}.md").read_text().replace(str(team), "TEAM") for kind in ("task", "review-task")]
    assert "\nScope: rename-only\n" in texts["scoped"][0] and renamescope.SCOPE_LINE.search(texts["scoped"][0])
    assert not renamescope.LIKE_SCOPE.search(texts["none"][0])
    assert [new.replace(part, "", 1) for new, part in zip(texts["scoped"], mkbrief.SCOPES["rename-only"])] == texts["none"]


@pytest.mark.parametrize("value", ["'rename'", "True", "''"])
def test_an_unknown_scope_is_refused(tmp_path, value):
    r, team = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scope={value})\n")
    assert r.returncode != 0 and "unknown scope" in r.stderr and not list(team.glob("*"))


# ---- m7-mkbriefrules1: planted fault standing text, scratch Step 0, free name on existing brief ----

EXPECTED_PLANTED_TASK = (
    "PLANTED FAULT (orchestrator 2026-12-22 10:2x): five of the last seven CHANGES found a check, not the program, at fault: "
    "it could not fail, or it read the same source as the thing it checks. So every new or changed check, comparison or test "
    "helper gets a planted fault: break the checked thing once on purpose (one wrong pair, pixel, row, id), see the check go "
    "red, and put one row per check in the report: check, planted fault, what it printed. A maximum, list or count that the "
    "check takes from the checked code itself proves nothing: take it from elsewhere. A loosened rule (an exception, a "
    "tolerance, a skip) needs the nearest case that must still be refused, for each input the rule reads.\n\n"
)
EXPECTED_PLANTED_REVIEW = "**Planted fault:** each new check has a planted fault in the report: a missing one is a finding.\n"

# m7-brieftext20a: the WHAT COUNTS text is the orchestrator's (~/.cache/mml-tmp/orchfix/reach.txt, 2026-12-23 07:4x) without its date,
# copied here by hand so the test does not read it from mkbrief.py; MUST RUN is the brief's item 2.
EXPECTED_WHAT_COUNTS = (
    "WHAT COUNTS: a guarantee in this brief covers every state the game, a player, a real file or one of our own tools can reach today, "
    "or that the brief names as coming. A state nothing can reach gets no code: name it in one line of the report with the file:line "
    "that shows it cannot happen, and if it is cheap, one refusal or assertion.\n"
    "For the reviewer: a P1 or P2 needs the path that reaches it (who calls it, with what, from where). A fault that needs a state nothing "
    "reaches is P3 and is carried, also when the brief says \"never\" or \"every\". Wrong results, lost game data, a check that passes "
    "without looking, and a changed picture, sound or game memory stay P1 or P2 as before.\n"
)
EXPECTED_MUST_RUN = (
    "MUST RUN: the situations, planted faults and random twin runs this brief asks for are RUN; reading the code, \"partial\" or "
    "\"by inspection\" counts for them only with an orchestrator ruling named in the report.\n"
)
EXPECTED_WHAT_TASK = "\n" + EXPECTED_WHAT_COUNTS + EXPECTED_MUST_RUN   # after the body's own newline
EXPECTED_WHAT_REVIEW = EXPECTED_WHAT_COUNTS                            # after the Focus line


def _strip_new(task, review):
    """The tip brief without the m7-brieftext20a text, each part present exactly once."""
    assert task.count(EXPECTED_WHAT_TASK) == 1 and review.count(EXPECTED_WHAT_REVIEW) == 1
    return task.replace(EXPECTED_WHAT_TASK, "", 1), review.replace(EXPECTED_WHAT_REVIEW, "", 1)


# Fixed BASE (d5ff605490518f53e7e40a4e0f7e51f7a70241ef) oracle fixtures under tests/fixtures/mkbrief/.
# Generated by running BASE's tools/orch/mkbrief.py on BASE_ORACLE_SPECS with --obligations set to "Obligations."
# (MJS job 261222-145842-5ccb2a), normalizing only team_dir.resolve() -> <TEAM_DIR> and Path.home() -> <HOME>.
FIXTURES_DIR = ROOT / "tests/fixtures/mkbrief"
RENEW_HINT = (
    "Template changed on purpose? Re-run BASE_ORACLE_SPECS with tools/orch/mkbrief.py (--obligations 'Obligations.'), "
    "normalize team_dir-><TEAM_DIR> and Path.home()-><HOME>, and update tests/fixtures/mkbrief/<case>-{task,review-task}.md."
)
BASE_ORACLE_SPECS = [
    ("bound", 'brief("bound", "lane4", "Bound title", "Bound body.", "pytest", "Bound focus.", True)\n'),
    ("unbound", 'brief("unbound", None, "Unbound title", "Unbound body.", "pytest", "Unbound focus.", False)\n'),
    ("scratch", 'brief("scratch", None, "Scratch 2.0 title", "Scratch 2.0 body.", "pytest", "Scratch 2.0 focus.", True, coder="neon")\n'),
]


def _normalize_brief(text, team_dir):
    return text.replace(str(team_dir.resolve()), "<TEAM_DIR>").replace(str(Path.home()), "<HOME>")


def _read_pair(team, name="demo"):
    return (
        (team / f"m7-{name}-r1-task.md").read_text(),
        (team / f"m7-{name}-r1-review-task.md").read_text(),
    )


def test_planted_fault_in_every_code_and_review_brief_by_default(tmp_path):
    r, team = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Do work.', 'pytest', 'Look.', True)\n")
    assert r.returncode == 0, r.stderr
    task, review = _read_pair(team)
    assert EXPECTED_PLANTED_TASK in task
    assert task.index("**Also first (carried):** none.") < task.index(EXPECTED_PLANTED_TASK) < task.index("Do work.")
    assert EXPECTED_PLANTED_REVIEW in review
    assert review.index("Focus: Look.") < review.index(EXPECTED_PLANTED_REVIEW) < review.index("**Docs-only findings")


@pytest.mark.parametrize("case,spec_code", BASE_ORACLE_SPECS, ids=[c[0] for c in BASE_ORACLE_SPECS])
def test_old_specs_match_fixed_base_oracle_except_planted_fault(tmp_path, monkeypatch, case, spec_code):
    """Compare tip output for bound, unbound, and 2.0 specs against fixed BASE (d5ff605490) fixtures."""
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    base_task = (FIXTURES_DIR / f"{case}-task.md").read_text()
    base_rev = (FIXTURES_DIR / f"{case}-review-task.md").read_text()

    r, team = run_mkbrief(tmp_path, spec_code, subdir=f"{case}_tip")
    assert r.returncode == 0, r.stderr
    tip_task, tip_rev = _strip_new(*_read_pair(team, name=case))
    assert tip_task.count(EXPECTED_PLANTED_TASK) == 1
    assert tip_rev.count(EXPECTED_PLANTED_REVIEW) == 1
    assert _normalize_brief(tip_task, team).replace(EXPECTED_PLANTED_TASK, "", 1) == base_task, RENEW_HINT
    assert _normalize_brief(tip_rev, team).replace(EXPECTED_PLANTED_REVIEW, "", 1) == base_rev, RENEW_HINT

    # With planted=False, tip output matches BASE's generator output with only the m7-brieftext20a text stripped.
    opt_out_spec = spec_code.rstrip().removesuffix(")") + ", planted=False)\n"
    r_off, team_off = run_mkbrief(tmp_path, opt_out_spec, subdir=f"{case}_off")
    assert r_off.returncode == 0, r_off.stderr
    off_task, off_rev = _strip_new(*_read_pair(team_off, name=case))
    assert _normalize_brief(off_task, team_off) == base_task, RENEW_HINT
    assert _normalize_brief(off_rev, team_off) == base_rev, RENEW_HINT


def test_scratch_spec_matches_fixed_base_oracle_except_planted_fault_and_step0(tmp_path, monkeypatch):
    """A 2.0 scratch-worktree spec matches the fixed BASE (d5ff605490) fixture except planted-fault text and Step 0."""
    monkeypatch.delenv("MML_INTEGRATION_BRANCH", raising=False)
    base_task = (FIXTURES_DIR / "scratch-task.md").read_text()
    base_rev = (FIXTURES_DIR / "scratch-review-task.md").read_text()
    base_step0_lines = [line for line in base_task.splitlines() if line.startswith("**Step 0:**")]
    assert len(base_step0_lines) == 1
    base_step0 = base_step0_lines[0]

    scratch_spec = (
        'brief("scratch", None, "Scratch 2.0 title", "Scratch 2.0 body.", "pytest", "Scratch 2.0 focus.", True, '
        'coder="neon", scratch=("~/MML1-scratch", "feat/try-1", "mml1-2.0"))\n'
    )
    r, team = run_mkbrief(tmp_path, scratch_spec, subdir="scratch_tip")
    assert r.returncode == 0, r.stderr
    tip_task, tip_rev = _strip_new(*_read_pair(team, name="scratch"))
    want_step0 = (
        "**Step 0:** none in the lane's tree: work in ~/MML1-scratch on the new local branch feat/try-1 from mml1-2.0; "
        "commit a LIVE claim row there before the first edit, release it in the last commit; make check green at mml1-2.0."
    )
    assert tip_task.count(EXPECTED_PLANTED_TASK) == 1
    assert tip_task.count(want_step0) == 1
    assert "git merge --no-edit" not in tip_task
    assert tip_rev.count(EXPECTED_PLANTED_REVIEW) == 1

    restored_task = (
        _normalize_brief(tip_task, team)
        .replace(EXPECTED_PLANTED_TASK, "", 1)
        .replace(want_step0, base_step0, 1)
    )
    assert restored_task == base_task, RENEW_HINT
    assert _normalize_brief(tip_rev, team).replace(EXPECTED_PLANTED_REVIEW, "", 1) == base_rev, RENEW_HINT


@pytest.mark.parametrize("extra,sub", [
    ("", "plain"),
    (", tool=True", "tool"),
    (", scope='rename-only'", "scoped"),
])
def test_planted_opt_out_removes_only_planted_fault_text(tmp_path, extra, sub):
    """Changing only planted=True -> planted=False removes only the planted-fault text, byte for byte."""
    r_on, t_on = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True{extra})\n", subdir=f"{sub}_on")
    r_off, t_off = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True{extra}, planted=False)\n", subdir=f"{sub}_off")
    assert r_on.returncode == 0, r_on.stderr
    assert r_off.returncode == 0, r_off.stderr
    on_task, on_rev = _read_pair(t_on)
    off_task, off_rev = _read_pair(t_off)
    assert "PLANTED FAULT" not in off_task and "planted fault" not in off_rev
    norm = lambda text, team: text.replace(str(team.resolve()), "TEAM")  # noqa: E731
    assert norm(on_task, t_on).replace(EXPECTED_PLANTED_TASK, "", 1) == norm(off_task, t_off)
    assert norm(on_rev, t_on).replace(EXPECTED_PLANTED_REVIEW, "", 1) == norm(off_rev, t_off)


@pytest.mark.parametrize("bad", ["None", "0", "1", "'yes'", "'False'", "[]"])
def test_invalid_planted_refused_and_writes_nothing(tmp_path, bad):
    r, team = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, planted={bad})\n", subdir="bad")
    assert r.returncode != 0 and "ValueError: planted must be True or False" in r.stderr
    assert not team.exists() or list(team.iterdir()) == []


@pytest.mark.parametrize("path,branch,base", [
    ("~/MML1-scratch", "feat/try-1", "mml1-2.0"),
    ("/tmp/wt-a", "my_branch", "deadbeef1234"),
    ("~/wt", "rel-2.0", "v1.0.1"),
])
def test_scratch_step0_replaces_merge_step0_and_keeps_default_byte_identical(tmp_path, path, branch, base):
    r_def, t_def = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True)\n", subdir="def")
    r_none, t_none = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scratch=None)\n", subdir="none")
    r_sc, t_sc = run_mkbrief(
        tmp_path,
        f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scratch=({path!r}, {branch!r}, {base!r}))\n",
        subdir="sc",
    )
    assert r_def.returncode == 0 and r_none.returncode == 0 and r_sc.returncode == 0, (r_def.stderr, r_none.stderr, r_sc.stderr)
    norm = lambda text, team: text.replace(str(team.resolve()), "TEAM")  # noqa: E731
    # Without scratch (omitted or None), output is byte-identical.
    for fname in ("m7-demo-r1-task.md", "m7-demo-r1-review-task.md"):
        assert norm((t_none / fname).read_text(), t_none) == norm((t_def / fname).read_text(), t_def)
    sc_task, sc_rev = _read_pair(t_sc)
    def_task, def_rev = _read_pair(t_def)
    want_step0 = (
        f"**Step 0:** none in the lane's tree: work in {path} on the new local branch {branch} from {base}; "
        f"commit a LIVE claim row there before the first edit, release it in the last commit; make check green at {base}."
    )
    assert f"\n{want_step0}\n" in sc_task
    assert "git merge --no-edit" not in sc_task
    assert norm(sc_rev, t_sc) == norm(def_rev, t_def)
    # Only Step 0 differs between default and scratch.
    def_lines = [line for line in norm(def_task, t_def).splitlines() if not line.startswith("**Step 0:**")]
    sc_lines = [line for line in norm(sc_task, t_sc).splitlines() if not line.startswith("**Step 0:**")]
    assert sc_lines == def_lines


def test_scratch_identity_each_component_changes_output(tmp_path):
    base_spec = ("~/wt1", "br1", "base1")
    variants = [
        ("path", ("~/wt2", "br1", "base1")),
        ("branch", ("~/wt1", "br2", "base1")),
        ("base", ("~/wt1", "br1", "base2")),
    ]
    r0, t0 = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scratch={base_spec!r})\n", subdir="orig")
    assert r0.returncode == 0, r0.stderr
    orig_task = _read_pair(t0)[0].replace(str(t0.resolve()), "TEAM")
    for label, spec in variants:
        r, t = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scratch={spec!r})\n", subdir=label)
        assert r.returncode == 0, r.stderr
        assert _read_pair(t)[0].replace(str(t.resolve()), "TEAM") != orig_task


@pytest.mark.parametrize("bad", [
    "'abc'",
    "['~/w', 'br', 'base']",
    "('~/w', 'br')",
    "('~/w', 'br', 'base', 'extra')",
    "123",
    "(None, 'br', 'base')",
    "('~/w', 1, 'base')",
    "('~/w', 'br', None)",
    "('', 'br', 'base')",
    "(' ~/w', 'br', 'base')",
    "('~/w\\nbad', 'br', 'base')",
    "('~/w', 'bad..ref', 'base')",
    "('~/w', 'a//b', 'base')",
    "('~/w', 'a/.b', 'base')",
    "('~/w', 'foo.lock', 'base')",
    "('~/w', 'foo/', 'base')",
    "('~/w', '-bad', 'base')",
    "('~/w', 'a;b', 'base')",
    "('~/w', 'a b', 'base')",
    "('~/w', '', 'base')",
    "('~/w', 'br', 'bad..ref')",
    "('~/w', 'br', 'a;b')",
    "('~/w', 'br', 'foo.lock/x')",
    "('~/w', 'br', 'foo.')",
])
def test_invalid_scratch_refused_and_writes_nothing(tmp_path, bad):
    r, team = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scratch={bad})\n", subdir="bad")
    assert r.returncode != 0 and "ValueError:" in r.stderr
    assert not team.exists() or list(team.iterdir()) == []


def test_existing_brief_refused_and_names_free_name(tmp_path):
    r1, team = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True)\n", subdir="t")
    assert r1.returncode == 0, r1.stderr
    before = {p.name: p.read_bytes() for p in team.iterdir()}
    # Second call for 'demo' is refused and suggests 'demo2'.
    r2, _ = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Other.', 'pytest', 'Look.', True)\n", subdir="t")
    assert r2.returncode != 0
    assert "FileExistsError: brief already exists for demo; try demo2" in r2.stderr
    assert {p.name: p.read_bytes() for p in team.iterdir()} == before
    # The suggested name works immediately.
    r3, _ = run_mkbrief(tmp_path, "brief('demo2', None, 'T', 'Second.', 'pytest', 'Look.', True)\n", subdir="t")
    assert r3.returncode == 0, r3.stderr
    # Now both demo and demo2 exist -> suggests demo3.
    r4, _ = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Third.', 'pytest', 'Look.', True)\n", subdir="t")
    assert r4.returncode != 0
    assert "FileExistsError: brief already exists for demo; try demo3" in r4.stderr
    # A different team_dir without demo still succeeds (identity on team_dir).
    r5, _ = run_mkbrief(tmp_path, "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True)\n", subdir="other_team")
    assert r5.returncode == 0, r5.stderr


def test_existing_numbered_slug_increments_suffix(tmp_path):
    team = tmp_path / "t"
    team.mkdir()
    (team / "m7-rule1-r1-task.md").write_text("existing1")
    (team / "m7-rule2-r1-review-task.md").write_text("existing2")
    r, _ = run_mkbrief(tmp_path, "brief('rule1', None, 'T', 'Do.', 'pytest', 'Look.', True)\n", subdir="t")
    assert r.returncode != 0
    assert "FileExistsError: brief already exists for rule1; try rule3" in r.stderr
    assert (team / "m7-rule1-r1-task.md").read_text() == "existing1"
    assert not (team / "m7-rule1-r1-review-task.md").exists()


@pytest.mark.parametrize("existing_kind", ["task", "review-task", "broken-symlink"])
def test_partial_or_broken_existing_brief_refused_and_names_free_name(tmp_path, existing_kind):
    team = tmp_path / "t"
    team.mkdir()
    if existing_kind == "broken-symlink":
        target = team / "m7-part-r1-task.md"
        target.symlink_to(tmp_path / "does_not_exist.md")
    else:
        target = team / f"m7-part-r1-{existing_kind}.md"
        target.write_text("sentinel")
    r, _ = run_mkbrief(tmp_path, "brief('part', None, 'T', 'Do.', 'pytest', 'Look.', True)\n", subdir="t")
    assert r.returncode != 0
    assert "FileExistsError: brief already exists for part; try part2" in r.stderr
    assert list(team.iterdir()) == [target]
    if existing_kind != "broken-symlink":
        assert target.read_text() == "sentinel"


@pytest.mark.parametrize("name, size", [("x" * 100, 100), ("x" * 101, 101), ("é" * 51, 102)])
def test_a_name_over_100_bytes_is_refused_before_anything_is_written(tmp_path, name, size):
    """m7-smalltools20afix1: bytes count, not letters (51 letters are 102 bytes)."""
    r, team = run_mkbrief(tmp_path, f"brief({name!r}, None, 'T', 'Do.', 'pytest', 'Look.', False)\n")
    if size <= 100:
        assert r.returncode == 0, r.stderr
        assert sorted(p.name for p in team.iterdir()) == [f"m7-{name}-r1-review-task.md", f"m7-{name}-r1-task.md"]
    else:
        assert r.returncode != 0 and r.stderr.splitlines()[-1] == f"ValueError: name is {size} bytes; the limit is 100 bytes"
        assert not team.exists()


# ---- m7-brieftext20a: WHAT COUNTS in every brief, the MUST RUN line, matrix rows (b) and (f) ----

WHAT_VARIANTS = [
    ("plain", "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True)\n"),
    ("sol_review", "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', False)\n"),
    ("bound", "brief('demo', 'lane4', 'T', 'Do.', 'pytest', 'Look.', True)\n"),
    ("tool", "brief('demo', None, 'T', 'Fix tools/a.py.', 'pytest', 'Look.', True)\n"),
    ("scoped", "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, scope='rename-only')\n"),
    ("unplanted", "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, planted=False)\n"),
    ("scratch", "brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, coder='neon', scratch=('~/wt', 'b-x', 'mml1-2.0'))\n"),
]


@pytest.mark.parametrize("case,spec", WHAT_VARIANTS, ids=[c[0] for c in WHAT_VARIANTS])
def test_what_counts_once_in_every_coder_and_reviewer_brief(tmp_path, case, spec):
    r, team = run_mkbrief(tmp_path, spec, subdir=case)
    assert r.returncode == 0, r.stderr
    task, review = _read_pair(team)
    assert task.count("WHAT COUNTS") == 1 and review.count("WHAT COUNTS") == 1
    assert "\nDo.\n" + EXPECTED_WHAT_TASK in task or "\nFix tools/a.py.\n" + EXPECTED_WHAT_TASK in task
    assert task.index(EXPECTED_WHAT_TASK) < task.index("\nChecks (ALL as MJS jobs")
    assert "Focus: Look.\n" + EXPECTED_WHAT_REVIEW in review
    assert review.index(EXPECTED_WHAT_REVIEW) < review.index("**Docs-only findings")
    assert "07:4x" not in task and "07:4x" not in review   # the text goes in without its date


@pytest.mark.parametrize("case,spec", WHAT_VARIANTS, ids=[c[0] for c in WHAT_VARIANTS])
def test_must_run_line_in_the_coder_brief_only(tmp_path, case, spec):
    r, team = run_mkbrief(tmp_path, spec, subdir=case)
    assert r.returncode == 0, r.stderr
    task, review = _read_pair(team)
    assert task.count(EXPECTED_MUST_RUN) == 1 and "MUST RUN" not in review
    assert task.index(EXPECTED_WHAT_COUNTS) < task.index(EXPECTED_MUST_RUN)


# The matrix as BASE (3d3a2ddc0d) wrote it, copied by hand: every line but rows (b) and (f) stays word for word.
BASE_MATRIX_LINES_KEPT = [
    "## Contract matrix (tool task; retro 2026-12-17 #1, rows (c)-(e) retro 2026-12-18 #1, row (f) retro 2026-12-19 #3)",
    "The report holds a table headed `Contract matrix` with every row below, each with its evidence (the test names) and a result. A row without a result is a finding.",
    "| Row | Required |",
    "| --- | --- |",
    "| (a) Identity | List every input that decides a cache, a reuse key or a selection: each resolved range endpoint (the full sha, never the name it was given as), the attempt, the full task name, and any other input the tool reads to decide. One test per input: it changes only that input and asserts no reuse / no selection. An input left out of a key is a finding even when today's callers never vary it. |",
    "| (c) Exit status | Every child process the tool starts (subprocess, shell pipeline, MJS client, git) has its exit status collected; a non-zero status is a finding or a GAP line, never ignored and never read as clean (a pipeline runs with pipefail or checks each part). One test per child: it makes only that child exit non-zero and asserts the finding or GAP. |",
    "| (d) Oracle | A verifier never builds its expected result from the input it checks: the expected side comes from an independent source (a fixed table, the other revision, a recorded run). One test per verifier: it corrupts the checked input and asserts a finding (an oracle derived from that input would agree with it and stay clean). |",
    "| (e) Foreign syntax | A parser of YAML, Python strings or git revisions (or another syntax it does not own) lists the forms it accepts, each named from that syntax's spec, tests each, and fails closed on any other form (a finding or a GAP, never a silent accept). One test per accepted form, one per refused form. |",
]
NEW_ROW_B = ("| (b) Fail closed | List every error, unknown and partial state the tool can meet that something can reach today, or that the brief "
             "names as coming (a missing or unreadable file, a failed or timed-out command, a record it cannot parse, a half-written result). "
             "Each maps to a GAP line or a finding, never to clean; one test per state. A state nothing reaches is one line in the report. |")
NEW_ROW_F = ("| (f) Input states | Every state something can reach today, or that the brief names as coming, of each input the code reads (a "
             "scheduler or job state, a file's presence, the order of IDs or records, a regex's group count) is decided by a closed list of "
             "the states the code accepts, written in the code or the report; a state nothing reaches is one line in the report. A state outside the list, a missing "
             "input or an input out of order is a finding or a GAP line, never clean. One test per listed state, and one per state outside the "
             "list, missing or out of order. |")


def test_matrix_rewords_only_rows_b_and_f(tmp_path):
    task, _review = matrix_briefs(tmp_path, body="Fix tools/a.py.")
    sec = task[task.index("## Contract matrix"):task.index("\nChecks (ALL as MJS jobs")].strip("\n").splitlines()
    assert sec == BASE_MATRIX_LINES_KEPT[:5] + [NEW_ROW_B] + BASE_MATRIX_LINES_KEPT[5:] + [NEW_ROW_F]
    assert "closed list of all" not in task and "Every input state the code reads" not in task


def test_review_line_rewords_only_b_and_f_and_a_missing_check_stays_p2(tmp_path):
    _task, review = matrix_briefs(tmp_path, body="Fix tools/a.py.")
    line = next(x for x in review.splitlines() if x.startswith("**Contract matrix (tool task):**"))
    for kept in ("(a) every input that decides a cache, reuse key or selection is in the key and has its own test changing only that input;",
                 "(c) every child process's exit status is collected and a non-zero one is a finding or a GAP;",
                 "(d) no verifier builds its expected result from the input it checks;",
                 "(e) a parser of a foreign syntax (YAML, Python strings, git revisions) lists and tests the forms it accepts from that syntax's "
                 "spec and fails closed on any other;",
                 "A missing input, a state read as clean, an ignored exit status, a self-made oracle, an unlisted accepted form or an unlisted "
                 "input state is class=code."):
        assert kept in line, kept
    assert ("(b) every error, unknown or partial state something can reach today, or that the brief names as coming, ends as a GAP or a "
            "finding, never as clean;") in line
    # WHAT COUNTS keeps a check that passes without looking at P1 or P2
    assert "a check that passes without looking, and a changed picture, sound or game memory stay P1 or P2 as before." in review


@pytest.mark.parametrize("case,spec", WHAT_VARIANTS, ids=[c[0] for c in WHAT_VARIANTS])
def test_the_comparison_line_only_when_the_brief_says_so(tmp_path, case, spec):
    """m7-compareguard20a: brief(compares=True) adds one line to the coder brief that names the guard, and changes nothing else."""
    pairs = {}
    for word in ("", ", compares=False", ", compares=True"):
        r, team = run_mkbrief(tmp_path, spec.rstrip().removesuffix(")") + word + ")\n", subdir=case + word[-4:].strip())
        assert r.returncode == 0, r.stderr
        pairs[word] = tuple(_normalize_brief(t, team) for t in _read_pair(team))
    plain, off, on = pairs.values()
    assert plain == off and "compare_guard" not in plain[0]
    added = [line for line in on[0].splitlines(True) if line.startswith("COMPARISONS:")]
    assert len(added) == 1 and "`tools/pc/compare_guard.py`" in added[0] and (ROOT / "tools/pc/compare_guard.py").is_file()
    assert on[0].replace(added[0], "") == plain[0] and on[1] == plain[1]


@pytest.mark.parametrize("bad", ["1", "None", "'yes'"])
def test_an_unknown_compares_value_is_refused_and_writes_nothing(tmp_path, bad):
    r, team = run_mkbrief(tmp_path, f"brief('demo', None, 'T', 'Do.', 'pytest', 'Look.', True, compares={bad})\n")
    assert r.returncode != 0 and "compares must be True or False" in r.stderr and not team.exists()
