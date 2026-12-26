#!/usr/bin/env python3
"""Write coder/reviewer briefs from a trusted Python spec calling brief(...).

The spec is executed as Python; use only orchestrator-authored input. Existing
specs keep the brief(name, lane, title, body, checks, review_focus, codex) API;
optional coder= ('opus', 'sol', 'astra', 'neon') sets both the task model label
and the cross-provider review sentence consistently.

Contract matrix (m7-retrotool33; retro 2026-12-17 #1): a tool brief gets a
"Contract matrix" section after its body and one review line; rows (a) Identity and (b) Fail closed
(retrotool33), (c) Exit status, (d) Oracle and (e) Foreign syntax (m7-retrotool34; retro 2026-12-18 #1) and (f) Input states
(m7-retrotool35; retro 2026-12-19 #3, the "row (d)" that retro adds to 12-18's three), each with a required test. tool=True forces
it, tool=False leaves it out, tool=None (the default) decides from the text: a
brief whose title or body names a path under `tools/` is a tool brief. Any
other tool= value is refused: an unknown answer is never read as "no matrix".

scope="rename-only" (m7-renametool20a) writes the line `Scope: rename-only`, which tools/renamescope.py (pre-commit) enforces, and a
review line. None (the default) writes neither; any other value is refused.

planted=True (default; m7-mkbriefrules1) prints the standing PLANTED FAULT paragraph in the coder brief and a one-line review
check; planted=False leaves both out (documents-only tasks). Any other value is refused.

WHAT COUNTS (m7-brieftext20a; retro 2026-12-23 #1 (b)) is printed after the body of every coder brief and after the Focus line of
every reviewer brief; the coder brief also gets the MUST RUN line (retro 2026-12-23 #2) after it. Matrix rows (b) and (f) and the
review line cover the states something can reach today or the brief names as coming.

scratch=(path, branch, base) (m7-mkbriefrules1) replaces Step 0 with a scratch-worktree Step 0 that does not merge in the
lane's own tree; None (the default) keeps Step 0 unchanged byte for byte. Any other value is refused.
"""
import argparse
import os
import re
import runpy
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from branches import integration_branch  # noqa: E402
T = str(ROOT / ".team") + "/"
OBL = None
NAME_MAX = 100          # bytes of a task name: every file named after it stays far below the file system's 255
LANES={
 "lane1":("mml-coder","Claude Opus 5.6","~/MML1-farmhits","farmhits"),
 "decomp":("mml-coder2","Claude Opus 5.6","~/MML1-decomp","decomp"),
 "lane4":("mml-coder4","Claude Opus 5.6","~/MML1-lane4","lane4"),
 "lane3":("mml-coder3","Codex GPT-6.1 Sol medium","~/MML1-lane3","lane3"),
 "lane6":("mml-coder6","Claude Opus 5.6","~/MML1-lane6","lane6"),
 "swfix":("mml-coder5","Claude Fable 5.2 medium","~/MML1-swfix","swfix"),   # user 11-30 20:3x: coder5 Fable, 10 batches
 "lane7":("mml-coder7","Codex GPT-6.2 Astra medium","~/MML1-lane7","lane7"),
 "lane8":("mml-coder8","Codex GPT-6.3 Astra medium","~/MML1-lane8","lane8"),
 "lane9":("mml-coder9","Codex GPT-6.3 Astra medium","~/MML1-lane9","lane9"),
 None:("the coder the queue gave this task to","Claude Opus 5.6",None,None),   # unbound (user 2026-11-26 item 11): any free Opus pane
}
CODERS={
 "opus":("Claude Opus 5.6","Codex"),
 "sol":("Codex GPT-6.1 Sol medium","Claude Opus"),
 "astra":("Codex GPT-6.3 Astra medium","Claude Opus"),
 "neon":("agy Gemini 4 Neon medium","Codex"),
}
TOOLS_PATH_RE = re.compile(r"(?<![A-Za-z0-9_.-])tools/")   # `tools/x.py`, ~/MML1/tools/..., never `mytools/`
MATRIX = """## Contract matrix (tool task; retro 2026-12-17 #1, rows (c)-(e) retro 2026-12-18 #1, row (f) retro 2026-12-19 #3)
The report holds a table headed `Contract matrix` with every row below, each with its evidence (the test names) and a result. A row without a result is a finding.
| Row | Required |
| --- | --- |
| (a) Identity | List every input that decides a cache, a reuse key or a selection: each resolved range endpoint (the full sha, never the name it was given as), the attempt, the full task name, and any other input the tool reads to decide. One test per input: it changes only that input and asserts no reuse / no selection. An input left out of a key is a finding even when today's callers never vary it. |
| (b) Fail closed | List every error, unknown and partial state the tool can meet that something can reach today, or that the brief names as coming (a missing or unreadable file, a failed or timed-out command, a record it cannot parse, a half-written result). Each maps to a GAP line or a finding, never to clean; one test per state. A state nothing reaches is one line in the report. |
| (c) Exit status | Every child process the tool starts (subprocess, shell pipeline, MJS client, git) has its exit status collected; a non-zero status is a finding or a GAP line, never ignored and never read as clean (a pipeline runs with pipefail or checks each part). One test per child: it makes only that child exit non-zero and asserts the finding or GAP. |
| (d) Oracle | A verifier never builds its expected result from the input it checks: the expected side comes from an independent source (a fixed table, the other revision, a recorded run). One test per verifier: it corrupts the checked input and asserts a finding (an oracle derived from that input would agree with it and stay clean). |
| (e) Foreign syntax | A parser of YAML, Python strings or git revisions (or another syntax it does not own) lists the forms it accepts, each named from that syntax's spec, tests each, and fails closed on any other form (a finding or a GAP, never a silent accept). One test per accepted form, one per refused form. |
| (f) Input states | Every state something can reach today, or that the brief names as coming, of each input the code reads (a scheduler or job state, a file's presence, the order of IDs or records, a regex's group count) is decided by a closed list of the states the code accepts, written in the code or the report; a state nothing reaches is one line in the report. A state outside the list, a missing input or an input out of order is a finding or a GAP line, never clean. One test per listed state, and one per state outside the list, missing or out of order. |
"""
MATRIX_REVIEW = ("**Contract matrix (tool task):** check the report's `Contract matrix` table against the code: (a) every input "
                 "that decides a cache, reuse key or selection is in the key and has its own test changing only that input; (b) "
                 "every error, unknown or partial state something can reach today, or that the brief names as coming, ends as a GAP "
                 "or a finding, never as clean; (c) every child process's exit "
                 "status is collected and a non-zero one is a finding or a GAP; (d) no verifier builds its expected result from the "
                 "input it checks; (e) a parser of a foreign syntax (YAML, Python strings, git revisions) lists and tests the forms it "
                 "accepts from that syntax's spec and fails closed on any other; (f) every state something can reach today, or that "
                 "the brief names as coming, of each input the code reads (scheduler state, file presence, ID order, regex group count) "
                 "is decided by a closed list, and a state outside it, a missing or an unordered input is a "
                 "finding or a GAP, each state with its test. A missing input, a state read as clean, an ignored "
                 "exit status, a self-made oracle, an unlisted accepted form or an unlisted input state is class=code.\n")


SCOPES = {"rename-only": (
    "Scope: rename-only\n"
    "Source paths, identifiers and their build or config consumers only; the pre-commit hook (`tools/renamescope.py`) refuses any other "
    "change under src/ or tools/: it moves to a tools task. Documents wait for the one `tools/renamedocs.py` run after the last rename "
    "set (`tools/rename.py file ... --no-docs`); claim rows and the naming documents are free.\n\n",
    "**Scope: rename-only:** any change under src/, include/, config/ or tools/ beyond identifiers and paths is class=rule.\n")}

PLANTED_FAULT = (
    "PLANTED FAULT (orchestrator 2026-12-22 10:2x): five of the last seven CHANGES found a check, not the program, at fault: "
    "it could not fail, or it read the same source as the thing it checks. So every new or changed check, comparison or test "
    "helper gets a planted fault: break the checked thing once on purpose (one wrong pair, pixel, row, id), see the check go "
    "red, and put one row per check in the report: check, planted fault, what it printed. A maximum, list or count that the "
    "check takes from the checked code itself proves nothing: take it from elsewhere. A loosened rule (an exception, a "
    "tolerance, a skip) needs the nearest case that must still be refused, for each input the rule reads.\n\n"
)
PLANTED_FAULT_REVIEW = "**Planted fault:** each new check has a planted fault in the report: a missing one is a finding.\n"

# m7-brieftext20a (retro 2026-12-23 #1 (b)): in every coder and reviewer brief, the orchestrator's text of 2026-12-23 07:4x without its date.
WHAT_COUNTS = (
    "WHAT COUNTS: a guarantee in this brief covers every state the game, a player, a real file or one of our own tools can reach "
    "today, or that the brief names as coming. A state nothing can reach gets no code: name it in one line of the report with the "
    "file:line that shows it cannot happen, and if it is cheap, one refusal or assertion.\n"
    "For the reviewer: a P1 or P2 needs the path that reaches it (who calls it, with what, from where). A fault that needs a state "
    "nothing reaches is P3 and is carried, also when the brief says \"never\" or \"every\". Wrong results, lost game data, a check "
    "that passes without looking, and a changed picture, sound or game memory stay P1 or P2 as before.\n"
)
# m7-brieftext20a (retro 2026-12-23 #2, text only): the coder brief's one line on proofs that must be run.
MUST_RUN = (
    "MUST RUN: the situations, planted faults and random twin runs this brief asks for are RUN; reading the code, \"partial\" or "
    "\"by inspection\" counts for them only with an orchestrator ruling named in the report.\n"
)
# m7-compareguard20a (retro 2026-12-24 #3): brief(compares=True), for a tool that compares runs, pictures or files.
COMPARES = (
    "COMPARISONS: a tool of this task that compares two runs, pictures or files hands both sides to `tools/pc/compare_guard.py` "
    "(`Guard.pair` before it compares, `Guard.done` with every expected name before it says PASS); the report shows what it printed.\n"
)


def _validate_ref(label, value):
    if (not isinstance(value, str)
            or not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_./-]*", value)
            or any(x in value for x in ("..", "//", "/.", ".lock/"))
            or value.endswith(("/", ".", ".lock"))):
        raise ValueError(f"invalid scratch {label}: {value!r}")


def _validate_scratch(scratch):
    if scratch is None:
        return None
    if not isinstance(scratch, tuple) or len(scratch) != 3:
        raise ValueError("scratch must be None or a (path, branch, base) 3-tuple")
    path, branch, base = scratch
    if not isinstance(path, str) or not path or path != path.strip() or any(c in path for c in ("\n", "\r", "\0")):
        raise ValueError(f"invalid scratch path: {path!r}")
    _validate_ref("branch", branch)
    _validate_ref("base", base)
    return path, branch, base


def _brief_exists(team_dir, name):
    return any(os.path.lexists(team_dir / f"m7-{name}-r1-{kind}.md") for kind in ("task", "review-task"))


def next_free_name(team_dir, name):
    """Return the first slug derived from name whose task and review briefs do not exist in team_dir."""
    m = re.fullmatch(r"(.*?)([0-9]+)", name)
    if m:
        stem, n = m.group(1), int(m.group(2)) + 1
    else:
        stem, n = name, 2
    while True:
        cand = f"{stem}{n}"
        if not _brief_exists(team_dir, cand):
            return cand
        n += 1


def is_tool_brief(title, body, tool=None):
    """True when the brief gets the contract matrix: tool=True/False decides; None reads the title and body for a `tools/` path."""
    if tool is None:
        return bool(TOOLS_PATH_RE.search(title) or TOOLS_PATH_RE.search(body))
    if tool is True or tool is False:
        return tool
    raise ValueError(f"tool must be True, False or None, not {tool!r}")


def brief(name,lane,title,body,checks,review_focus,codex,coder=None,tool=None,scope=None,planted=True,scratch=None,compares=False):
    if len(os.fsencode(name)) > NAME_MAX:
        raise ValueError(f"name is {len(os.fsencode(name))} bytes; the limit is {NAME_MAX} bytes")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]*", name):
        raise ValueError("name must be a single task slug")
    if coder is not None and coder not in CODERS:
        raise ValueError(f"unknown coder {coder!r}; expected one of {', '.join(CODERS)}")
    if scope is not None and scope not in SCOPES:
        raise ValueError(f"unknown scope {scope!r}; expected one of {', '.join(SCOPES)}")
    if planted is not True and planted is not False:
        raise ValueError(f"planted must be True or False, not {planted!r}")
    if compares is not True and compares is not False:
        raise ValueError(f"compares must be True or False, not {compares!r}")
    scratch_spec = _validate_scratch(scratch)
    scope_task, scope_review = SCOPES[scope] if scope else ("", "")
    planted_task = PLANTED_FAULT if planted else ""
    planted_review = PLANTED_FAULT_REVIEW if planted else ""
    matrix = is_tool_brief(title, body, tool)
    integ = integration_branch()   # raises before anything is written when the setting is missing or malformed
    team_dir = Path(T)
    task_path = team_dir / f"m7-{name}-r1-task.md"
    review_path = team_dir / f"m7-{name}-r1-review-task.md"
    if _brief_exists(team_dir, name):
        free = next_free_name(team_dir, name)
        raise FileExistsError(f"brief already exists for {name}; try {free}")
    obligation = OBL if OBL is not None else (team_dir / "orch/standing-obligation-table.md").read_text().strip()
    pane,model,wt,br=LANES[lane]
    if coder is not None:
        model,rv=CODERS[coder]
    else:
        if lane is None and codex is False: model="Codex GPT-6.1 Sol medium"
        rv="Codex" if codex else "Claude Opus"
    unb=lane is None
    wtabs=None if unb else str(Path(wt).expanduser())
    where=("in your pane's own worktree and branch (any coder of this type may take this task: user 2026-11-26 item 11; the report's first line names them: "
           "`Worktree: PATH, branch NAME, tip SHA`; your claims and tips use your branch's name; the report is your one write in `~/MML1/.team/`)") if unb else f"in `{wt}` on branch `{br}`"
    revwhere="the worktree and branch its first line names" if unb else wt
    rep=f"{T}m7-{name}-r1-report.md" if unb else f"{wtabs}/.team/m7-{name}-r1-report.md"
    farm=""   # user 2026-12-01 21:56: "Farm from this pane" line dropped; the MJS rule rides in prompt_extra (config/local/servbot.local.yaml)
    if scratch_spec is None:
        lane_label = br or "your branch's name"
        step0 = (
            f"**Step 0:** `git merge --no-edit {integ}` (finish and commit it before any other edit; {integ}'s side for code hunks, "
            f"both sides in docs/claims.md and the naming files). **If {integ} has `docs/naming/` (the split, m7-namesplit1) and your "
            f"branch still has the single `docs/naming.md`:** instead `git merge --no-ff --no-commit {integ}`, then "
            f"`.venv/bin/python tools/namingsplit.py merge \"$(git merge-base HEAD {integ})\" {integ}`, then `git commit` "
            f"(`docs/lane-rules.md`, \"Start\"); `make check` green; BASE = that merge. Commit a LIVE claim row (`docs/claims.md`, "
            f"lane `{lane_label}`) listing every file you will edit, as its own commit, before the first edit "
            f"(other lanes' live rows win); a file not on it gets a row before you edit it; release the row in the last commit "
            f"(three Sol reviews 2026-11-27 found rows committed already released). Your own claim row (and its release) is always "
            f"allowed, even where a brief lists `docs/claims.md` among files not to edit (carrysweep3 review 2026-12-01).{farm}"
        )
    else:
        s_path, s_branch, s_base = scratch_spec
        step0 = (
            f"**Step 0:** none in the lane's tree: work in {s_path} on the new local branch {s_branch} from {s_base}; "
            f"commit a LIVE claim row there before the first edit, release it in the last commit; make check green at {s_base}."
        )
    s=f"""# Task m7-{name} (attempt r1): {title}

Report path: `{rep}` (last line exactly `STATUS: DONE` or `STATUS: BLOCKED`; a reason goes on the line above). Write `STATUS:` only when everything is committed and the report names the real tip.

You are **{pane}** ({model}), fresh session, {where}. Never push, never touch {integ}, the frozen mml1-1.0, master or `~/MML1`'s tree. New commits only (no reset, amend or rebase). Lean. Rules: `docs/lane-rules.md` (Coder rules). Background commands get `< /dev/null` and a `timeout`; stop only PIDs your own commands started (never pkill/killall by pattern). Scratch under `~/.cache/mml-tmp/{name}`, deleted when done. **No subagents** (user 2026-11-23). **Jobs:** EVERY job, however light (make check, make pc-check, ninja, tools/diff.py, single test files, short lints, make hygiene, suites, permuter runs), runs in MJS on a committed revision, never as a local process and never via `servbot job launch --kind local` except as the mjswake.py waiter (user 2026-12-02 16:5x; recipe in your dispatch prompt: commit, then check in MJS at that revision before anything uses it; batch quick checks into one job). git (with its hooks), file reads/edits, servbot/herdr/mjs commands are not jobs; the only pane exceptions ([C1a]; SESSLOG-Q1, CLAIMEDIT-Q1) are `tools/reportlint.py` and `tools/claimslint.py --add`/`--release`. Gates: `tools/mjs/gate.py --task ID --kind commit` after each code commit (submit it and keep working: never park on it), `--kind tip --base BASE` at the tip (`docs/mjs.md`, "Gate jobs"); other jobs sized honestly (checks `-c 4`, lints `-c 1`/`-c 2`, `-c 8` only for long suites). A job MJS cannot run is reported, not run locally.
{step0}
**Also first (carried):** none.

{planted_task}{scope_task}{body}

{WHAT_COUNTS}{MUST_RUN}{COMPARES if compares else ""}{chr(10) + MATRIX if matrix else ""}
Checks (ALL as MJS jobs on the committed tip, batched where you can; user 2026-12-02 16:5x): {checks}, `make mergetests-range BASE=<BASE>` whenever the range touches `config/` or `tests/` ([C7]; the lane-tip test does NOT run that selection; a rehearsal or script run is a job too: MJS or an `MJS GAP:` line), `git diff --check`, `make hygiene` (one `tools/mjs/gate.py --kind tip` job holds them all), `tools/reportlint.py` on this report (0, run last, in the pane).

{obligation}
"""

    r=f"""# Review m7-{name} r1
Reviewer rules: docs/lane-rules.md "Reviewer rules"; lean (no builds, no PC suites; a single `tests/` file the range changes may run only as an MJS job: user 2026-12-02 16:5x, every job through MJS). Report lint: `.venv/bin/python tools/reportlint.py REPORT --brief BRIEF --tree TREE` in the pane ([C1a], SESSLOG-Q1), or read the job your prompt names when the dispatcher submitted one (`mjs logs ID | tail -60`). Range lints: read the batch the dispatcher runs and collects in MJS, `{Path.home()}/.local/share/servbot/reviewlint/mml-m7-{name}-r1-review.rangelint.txt` (PENDING while its job runs; run a lint yourself only where it shows an `MJS GAP:` line: docs/lane-rules.md "Lean reviews"). Review `BASE..tip` named in `{rep}` in {revwhere} against `{T}m7-{name}-r1-task.md`. The coder is {model}: you are the cross-provider ({rv}) reviewer.
Focus: {review_focus}
{WHAT_COUNTS}{scope_review}{MATRIX_REVIEW if matrix else ""}{planted_review}**Docs-only findings (user 2026-11-26):** a review whose findings are ALL class `docs` is APPROVE, carried into the lane's next task; a figure or statement that changes a verdict, and class code/rule/lint, are not docs-only.
Write `{T}m7-{name}-r1-review.md`: findings as `[P1]`/`[P2]`/`[P3]` with `class=` and file:line, ending with `VERDICT: APPROVE|CHANGES REQUESTED` then `REVIEW: DONE`.
"""
    team_dir.mkdir(parents=True, exist_ok=True)
    task_path.write_text(s)
    review_path.write_text(r)


def main():
    global T, OBL
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("spec", type=Path, help="trusted Python spec calling brief(...)")
    parser.add_argument("--team-dir", type=Path, default=ROOT / ".team")
    parser.add_argument("--obligations", type=Path, help="standing obligation text (default: TEAM/orch/standing-obligation-table.md)")
    args = parser.parse_args()
    T = str(args.team_dir.resolve()) + "/"
    if args.obligations:
        OBL = args.obligations.read_text().strip()
    runpy.run_path(str(args.spec), init_globals={"brief": brief, "LANES": LANES, "CODERS": CODERS})


if __name__ == "__main__":
    main()
