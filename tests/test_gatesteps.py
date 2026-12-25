"""m7-gatesteps20a: a passed step of a tip gate counts although another step of the same gate is red, when the job is a gate.py
job of exactly the reviewed tip that ran to its end, every red step is claimslint, branchclash or mergeloss, and the report
quotes the orchestrator's ruling for each red step in the fixed form (tools/gateresult.py RULING_FORM).

Three layers, each with its refused cases: checksummary.gate_red_steps (the job and its log), the record (`# gate red steps:`,
still failed closed in the summary tool) and reportlint's Runs.gate_rulings ([U1], [H7], [H8], [H11]). The expected side
never comes from the code under test: the accepted steps are a literal list here, the real cases are four recorded MJS jobs
(tests/data/gatesteps_real.json: their own commands and gate lines), and the random run has its own oracle."""
import json
import random
import shlex
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import checksummary  # noqa: E402
import gate  # noqa: E402
import gateplan  # noqa: E402
import gateresult  # noqa: E402
import reportlint as rp  # noqa: E402

TASK = "m7-x-r1"
JID = "261224-100000-aaaaaa"
OTHER_JID = "261224-100001-bbbbbb"
REV = "1" * 40
ACCEPTED = ("claimslint", "branchclash", "mergeloss")           # the brief's list, written out: not read from the tool
NEVER = ("make check", "make pc-check", "make hygiene", "pytest", "make mergetests-range", "git diff --check", "make expected")
STEPS = ("make check", "make pc-check", "claimslint", "mergeloss", "branchclash", "pytest", "make mergetests-range")
REAL = json.loads((ROOT / "tests" / "data" / "gatesteps_real.json").read_text())
QUOTE = "a clash with another open 2.0 lane is accepted when both sides only add lines"


def ruling(step, jid=JID, when="orchestrator 2026-12-23 19:2x", quote=QUOTE):
    return f'Gate ruling: MJS {jid} step {step}: {when}, "{quote}"'


def results_of(red=(), warn=(), steps=STEPS):
    return [(n, "FAIL" if n in red else "WARN" if n in warn else "PASS") for n in steps]


# the commands gate.py gives the steps a red gate is cited for, written out here (test_the_written_commands_are_gate_pys
# compares them with gate.steps)
KEEP = ('>"${TMPDIR:-/tmp}/gate-mergetests.log" 2>&1; rc=$?; '
                   "awk '/^mergetests\\| / {print; next} {tail[n++ % 30]=$0} "
                   "END {for(i=(n>30?n-30:0);i<n;i++) print tail[i%30]}' "
                   '"${TMPDIR:-/tmp}/gate-mergetests.log" || exit 2; exit $rc')
OWN = {"make check": ('f="${TMPDIR:-/tmp}/gate-make-check.log"; make check >"$f" 2>&1; rc=$?; grep -E "^make check: all [0-9]+ files" '
                      '"$f"; tail -n 30 "$f" | grep -v -E "^make check: all [0-9]+ files"; exit $rc'),
       "make pc-check": "make pc-check 2>&1 | tail -n 30", "make hygiene": "make hygiene 2>&1 | tail -n 30",
       "make mergetests-range": f"MERGETESTS_CAP=2700 make mergetests-range BASE={'b' * 40} {KEEP}"}


def gate_job(rev, results, kind="tip", task=TASK, legacy=False, jid=JID, state="failed", exit=1, half="single", cmds=None):
    """(job record, log, plan line) of a one-job gate as gate.py submits it and its script prints it. CMDS: {step: another
    command} for a hand-made job (its plan id is then the id of that command, as a forger would compute it)."""
    checks = [(n, {**OWN, **(cmds or {})}.get(n, f"echo {i}")) for i, (n, _w) in enumerate(results)]
    body = gate.script(checks, legacy=legacy)
    head = gateplan.header(gateplan.plan_id(task, kind, rev, [(half, body)]), task, kind, rev, half)
    argv = ["./game/entry.sh", rev, "bash", "-c", "set -o pipefail\n" + gate.script(checks, head, legacy=legacy)]
    job = {"id": jid, "key": "K", "state": state, "exit": exit, "active": False, "argv": argv, "cmd": shlex.join(argv),
           "cwd": "/w", "started": 1.0, "ended": 2.0}
    return job, log_text(rev, head, results), head


def log_text(rev, head, results, total=True):
    out = [f"mjs-entry: rev={rev} cpus=4 uid=1000", head]
    for name, word in results:
        out += [f"gate: >>> {name}", f"{name}: output", "make check: all 12 files byte-identical" if name == "make check" else
                "mergetests: 5 test files passed" if name == "make mergetests-range" else "ok"]
        out.append(f"gate: {name}: FAIL (exit 1)" if word == "FAIL" else f"gate: {name}: {word}")
    if total:
        warns = sum(w == "WARN" for _n, w in results)
        out.append(f"gate: {sum(w != 'FAIL' for _n, w in results)}/{len(results)} passed" + (f", {warns} WARN" if warns else ""))
        out.append(f"mjs-entry: exit=1 wall=5s rev={rev}")
    return "\n".join(out) + "\n"


def judge(job, log, rev=REV, header=None):
    return checksummary.gate_red_steps(job, log, rev, header)


# --- the job and its log (checksummary.gate_red_steps) -------------------------------------------------------------------------

@pytest.mark.parametrize("red", [("claimslint",), ("branchclash",), ("mergeloss",), ("claimslint", "branchclash"),
                                 ("claimslint", "mergeloss", "branchclash")])
@pytest.mark.parametrize("legacy", [False, True])
def test_a_gate_red_only_by_accepted_steps_names_them(red, legacy):
    job, log, head = gate_job(REV, results_of(red), legacy=legacy)
    got, why = judge(job, log, header=head)
    assert why is None and sorted(got) == sorted(red)


def test_a_final_gate_and_a_warn_beside_the_red_step_count():
    job, log, _h = gate_job(REV, results_of(("claimslint",), warn=("branchclash",)), kind="final")
    assert judge(job, log) == (["claimslint"], None)


@pytest.mark.parametrize("step", NEVER)
@pytest.mark.parametrize("beside", [(), ("branchclash",)])
def test_any_other_red_step_is_never_accepted(step, beside):
    job, log, _h = gate_job(REV, results_of((step, *beside), steps=(*STEPS, "make hygiene", "git diff --check", "make expected")))
    got, why = judge(job, log)
    assert got is None and "never accepted" in why and step in why


def test_a_green_gate_is_not_this_case():
    job, log, _h = gate_job(REV, results_of(), state="done", exit=0)
    assert judge(job, log)[0] is None


@pytest.mark.parametrize("state,exit,active", [("done", 0, False), ("done", 1, False), ("failed", 0, False), ("failed", 2, False),
                                               ("failed", 124, False), ("failed", 137, False), ("failed", True, False),
                                               ("failed", None, False), ("failed", 1, True), ("lost", 1, False),
                                               ("cancelled", 1, False), ("running", None, True), (None, 1, False)])
def test_only_a_job_mjs_ended_failed_with_exit_1_counts(state, exit, active):
    job, log, _h = gate_job(REV, results_of(("branchclash",)), state=state, exit=exit)
    job["active"] = active
    got, why = judge(job, log)
    assert got is None and "not `failed` exit 1" in why


def test_another_revision_is_refused_wherever_it_shows():
    job, log, _h = gate_job(REV, results_of(("branchclash",)))
    other = "2" * 40
    assert "not " + other[:10] in judge(job, log, rev=other)[1]                    # the reviewed tip is another commit
    assert judge(job, log, rev=None)[0] is None
    j2 = {**job, "argv": [job["argv"][0], other, *job["argv"][2:]]}               # the entry argument alone names another
    assert judge(j2, log)[0] is None and judge(j2, log, rev=other)[0] is None
    assert "names the revision" in judge(job, log.replace(f"exit=1 wall=5s rev={REV}", f"exit=1 wall=5s rev={other}"))[1]
    assert "names the revision" in judge(job, log.replace(f"mjs-entry: rev={REV}", f"mjs-entry: rev={other}"))[1]


def mutate_cmd(job, fn):
    return {**job, "argv": [*job["argv"][:4], fn(job["argv"][4])]}


def test_a_job_not_started_by_gate_py_is_refused():
    job, log, head = gate_job(REV, results_of(("branchclash",)))
    plan = head.split()[2]
    cases = {
        "another program": {**job, "argv": ["/usr/bin/env", *job["argv"][1:]]},
        "no argv, only cmd text": {k: v for k, v in job.items() if k != "argv"},
        "a hand-run job whose log only prints the gate's text": {**job, "argv": ["./game/entry.sh", REV, "bash", "-c",
                                                                                 f"cat saved-gate.log  # {head}"]},
        "an extra word": {**job, "argv": [*job["argv"], "x"]},
        "a run() that always prints PASS": mutate_cmd(job, lambda b: b.replace('echo "gate: $1: FAIL (exit $e)"; fail=$((fail+1))',
                                                                               'echo "gate: $1: PASS"')),
        "a check skipped with `|| true`": mutate_cmd(job, lambda b: b.replace("'echo 5'", "'echo 5 || true'")),
        "an extra command line": mutate_cmd(job, lambda b: b.replace("\nrun ", "\ntrue\nrun ", 1)),
        "another plan id": mutate_cmd(job, lambda b: b.replace(plan, "0" * 12)),
        "no plan line": mutate_cmd(job, lambda b: "\n".join(x for x in b.split("\n") if not x.startswith("echo 'gate: plan"))),
        "a check named twice": mutate_cmd(job, lambda b: b.replace("run pytest", "run claimslint")),
    }
    for name, j in cases.items():
        log2 = log.replace(plan, "0" * 12) if name == "another plan id" else log
        got, why = judge(j, log2)
        assert got is None and why, name
    # the plan id is rebuilt from the command: one changed check command makes another plan
    j = mutate_cmd(job, lambda b: b.replace("'echo 5'", "'echo 9'"))
    assert "not the id of its own command" in judge(j, log)[1]
    assert "not the plan's" in judge(job, log, header=head.replace(plan, "0" * 12))[1]


HAND_MADE = {
    "make check runs `true`": {"make check": "true"},
    "make check without its status": {"make check": OWN["make check"].replace("exit $rc", "exit 0")},
    "make check || true": {"make check": OWN["make check"] + " || true"},
    "make pc-check of another target": {"make pc-check": "make pc-check-help 2>&1 | tail -n 30"},
    "make hygiene without pipefail's pipe": {"make hygiene": "make hygiene 2>&1 | tail -n 30; true"},
    "mergetests-range of a named base": {"make mergetests-range": OWN["make mergetests-range"].replace("b" * 40, "mml1-2.0")},
    "mergetests-range of no base": {"make mergetests-range": f"MERGETESTS_CAP=2700 make mergetests-range {KEEP}"},
    "mergetests-range with the status dropped": {"make mergetests-range": OWN["make mergetests-range"].replace("exit $rc", "true")},
    "a step that moves the tree": {"pytest": "git checkout HEAD~1 && echo 5"},
    "a reset in an accepted step": {"claimslint": "git -C . reset --hard HEAD~1; echo 2"},
}


@pytest.mark.parametrize("name", HAND_MADE)
def test_a_hand_made_gate_whose_cited_step_runs_something_else_is_refused(name):
    """The forger's best case: gate.py's script, a plan id rebuilt for the changed command, a whole log, failed/1."""
    steps = (*STEPS, "make hygiene")
    assert set(HAND_MADE[name]) <= set(steps), "the changed step is not in the gate: the case would test nothing"
    job, log, head = gate_job(REV, results_of(("branchclash",), steps=steps), cmds=HAND_MADE[name])
    assert all(shlex.quote(c) in job["argv"][4] for c in HAND_MADE[name].values()), "the hand-made command is not in the job"
    got, why = judge(job, log, header=head)
    assert got is None and "is not gate.py's" in why, (name, got, why)
    # the control: the same job with gate.py's commands counts
    job, log, head = gate_job(REV, results_of(("branchclash",), steps=steps))
    assert judge(job, log, header=head) == (["branchclash"], None)


def reforge(job, log, head, fn=lambda b: b, line_rev=REV):
    """(job, log, plan line) as a forger would make them: the script changed by FN, the plan id rebuilt for the changed script
    and LINE_REV, the plan line in the command and in the log replaced by the new one."""
    body = fn("\n".join(job["argv"][4].removeprefix("set -o pipefail\n").split("\n")[1:]))
    head2 = gateplan.header(gateplan.plan_id(TASK, "tip", line_rev, [("single", body)]), TASK, "tip", line_rev, "single")
    argv = [*job["argv"][:4], "set -o pipefail\n" + f"echo {shlex.quote(head2)}\n" + body]
    return {**job, "argv": argv, "cmd": shlex.join(argv)}, log.replace(head, head2), head2


def test_each_layer_refuses_by_itself():
    """Three of the conditions are asked twice (a later check would also refuse the same job). Each is shown here to refuse
    by its own words, so taking one out is seen (planted faults 2, 3, 6)."""
    job, log, head = gate_job(REV, results_of(("branchclash",)))
    other = "2" * 40
    assert judge(*reforge(job, log, head)[:2]) == (["branchclash"], None)        # the control: reforge alone changes nothing
    # the entry argument names another revision
    j2 = {**job, "argv": [job["argv"][0], other, *job["argv"][2:]]}
    assert f"command runs {other[:10]}, not {REV[:10]}" in judge(j2, log)[1]
    # the plan line names another revision, its id rebuilt for that revision
    j3, log3, _h = reforge(job, log, head, line_rev=other)
    assert f"plan line names rev {other[:10]}, not {REV[:10]}" in judge(j3, log3)[1]
    # a run() that prints PASS whatever happens, the plan id rebuilt for the changed script
    always = lambda b: b.replace('echo "gate: $1: FAIL (exit $e)"; fail=$((fail+1))', 'echo "gate: $1: PASS"')
    j6, log6, h6 = reforge(job, log, head, always)
    assert j6["argv"][4] != job["argv"][4]
    assert "is not gate.py's script of its own checks" in judge(j6, log6, header=h6)[1]


def test_the_written_commands_are_gate_pys(monkeypatch):
    """OWN above is written out, not read from gate.py: gate.steps must still give exactly these (a drift fails here)."""
    monkeypatch.setattr(gate, "has_mergeloss", lambda rev: True)
    monkeypatch.setattr(gate, "has_guard", lambda rev: False)
    for kind in ("tip", "final"):
        got = dict(gate.steps(kind, TASK, "b" * 40, REV, ["tests/test_x.py", "src/a.c"], [("mml1-2.0", "c" * 40)], []))
        assert {n: got[n] for n in OWN} == OWN, kind
        job, log, _h = gate_job(REV, [(n, "FAIL" if n == "branchclash" else "PASS") for n in got], kind=kind, cmds=got)
        assert judge(job, log) == (["branchclash"], None), kind


@pytest.mark.parametrize("kind,half", [("commit", "single"), ("tip", "home"), ("tip", "code"), ("final", "suite")])
def test_a_commit_gate_or_one_half_of_a_split_gate_is_refused(kind, half):
    job, log, _h = gate_job(REV, results_of(("branchclash",)), kind=kind, half=half)
    got, why = judge(job, log)
    assert got is None and "one-job tip or final gate" in why


def log_faults(log, head):
    """{name: log} one fault each: a cut log, a step line missing, twice or out of order, counts that disagree, text after the end."""
    lines = log.splitlines()
    at = lambda text: lines.index(text)
    drop = lambda i: "\n".join(lines[:i] + lines[i + 1:]) + "\n"
    ins = lambda i, text: "\n".join(lines[:i] + [text] + lines[i:]) + "\n"
    swap = lambda i, j: "\n".join(lines[:i] + [lines[j]] + lines[i + 1:j] + [lines[i]] + lines[j + 1:]) + "\n"
    total = at("gate: 6/7 passed")
    return {
        "empty": "", "no plan line": drop(at(head)), "two plan lines": ins(at(head), head),
        "another plan line first": ins(at(head), head.replace(TASK, "m7-y-r1")),
        "cut after the make check PASS line": "\n".join(lines[:at("gate: make check: PASS") + 1]) + "\n",
        "cut inside make check": "\n".join(lines[:at("gate: make check: PASS")]) + "\n",
        "cut before the total": "\n".join(lines[:total]) + "\n",
        "no marker of make check": drop(at("gate: >>> make check")),
        "no result of make check": drop(at("gate: make check: PASS")),
        "two PASS lines of make check": ins(at("gate: make check: PASS"), "gate: make check: PASS"),
        "PASS then FAIL of make check": ins(at("gate: make check: PASS") + 1, "gate: make check: FAIL (exit 2)"),
        "result before its marker": swap(at("gate: >>> make check"), at("gate: make check: PASS")),
        "two markers of make check": ins(at("gate: >>> make check"), "gate: >>> make check"),
        "steps in another order": swap(at("gate: >>> pytest"), at("gate: >>> make mergetests-range")),
        "a result of another step in the section": drop(at("gate: make check: PASS")).replace(
            "gate: >>> make pc-check", "gate: make pc-check: PASS\ngate: >>> make pc-check", 1),
        "a section the command does not have": ins(total, "gate: >>> extra\ngate: extra: PASS"),
        "the last step missing": "\n".join(lines[:at("gate: >>> make mergetests-range")] + lines[total:]) + "\n",
        "total counts one more pass": log.replace("gate: 6/7 passed", "gate: 7/7 passed"),
        "total counts one step fewer": log.replace("gate: 6/7 passed", "gate: 6/6 passed"),
        "two totals": ins(total, "gate: 6/7 passed"),
        "a step after the total": ins(total + 1, "gate: >>> make check\ngate: make check: PASS"),
        "a PASS with an exit status": log.replace("gate: make check: PASS", "gate: make check: PASS (exit 0)"),
        "a FAIL without an exit status": log.replace("gate: branchclash: FAIL (exit 1)", "gate: branchclash: FAIL"),
        "a FAIL with exit 0": log.replace("gate: branchclash: FAIL (exit 1)", "gate: branchclash: FAIL (exit 0)"),
        "a WARN the total does not count": log.replace("gate: mergeloss: PASS", "gate: mergeloss: WARN"),
        "no FAIL line at all": log.replace("gate: branchclash: FAIL (exit 1)", "gate: branchclash: PASS").replace("6/7", "7/7"),
    }


def test_every_log_fault_is_refused():
    job, log, head = gate_job(REV, results_of(("branchclash",)))
    assert judge(job, log) == (["branchclash"], None)
    faults = log_faults(log, head)
    assert len(faults) == 26
    for name, bad in faults.items():
        got, why = judge(job, bad)
        assert got is None and why, name


def test_random_gates_agree_with_an_independent_rule():
    """Twin run, fixed seeds: random step lists and results, the job state and one random log fault or none. The oracle is
    written here: counted exactly when the job ended failed/1, the log is whole, at least one step is FAIL and every FAIL
    step is one of the three. The first differing case is printed."""
    pool = [*STEPS, "make hygiene", "git diff --check", "make expected", "functest objects"]
    seen = {True: 0, False: 0}
    for seed in range(400):
        rng = random.Random(seed)
        steps = rng.sample(pool, rng.randint(1, len(pool)))
        results = [(n, "FAIL" if rng.random() < (0.4 if n in ACCEPTED else 0.05) else "PASS") for n in steps]
        state, exit = rng.choice([("failed", 1)] * 6 + [("done", 0), ("failed", 124), ("done", 1)])
        job, log, _head = gate_job(REV, results, state=state, exit=exit, legacy=rng.random() < 0.5)
        fault = rng.choice([None, None, "cut", "drop", "dup"])
        lines = log.splitlines()
        gate_idx = [i for i, x in enumerate(lines) if x.startswith("gate: ")]
        if fault == "cut":
            lines = lines[:rng.choice(gate_idx)]
        elif fault == "drop":
            del lines[rng.choice(gate_idx)]
        elif fault == "dup":
            i = rng.choice(gate_idx)
            lines.insert(i, lines[i])
        red = [n for n, w in results if w == "FAIL"]
        want = fault is None and (state, exit) == ("failed", 1) and bool(red) and all(n in ACCEPTED for n in red)
        got, why = judge(job, "\n".join(lines) + "\n")
        assert (got is not None) == want, (seed, fault, state, exit, results, got, why)
        assert got is None or got == red, seed
        seen[want] += 1
    assert seen[True] >= 15 and seen[False] >= 100, seen


# --- recorded real jobs (their own commands and gate lines; MJS 2026-12-22 and 2026-12-24) ---------------------------------------

def real(name):
    r = REAL[name]
    return r["job"], "\n".join(r["gate_lines"]) + "\n", r["job"]["argv"][1]


@pytest.mark.parametrize("name,red", [("vkread", ["claimslint"]), ("distvk", ["branchclash"])])
def test_the_two_real_gates_count(name, red):
    job, log, rev = real(name)
    assert checksummary.gate_red_steps(job, log, rev) == (red, None)
    # planted: the same real job with its make check line turned red is refused
    bad = log.replace("gate: make check: PASS", "gate: make check: FAIL (exit 2)")
    assert bad != log and checksummary.gate_red_steps(job, bad, rev)[0] is None


def test_real_gates_red_for_another_reason_stay_red():
    job, log, rev = real("mergetests_red")          # 261222-054638-faf6cf: branchclash and make mergetests-range red
    got, why = checksummary.gate_red_steps(job, log, rev)
    assert got is None and "make mergetests-range are never accepted" in why
    job, log, rev = real("timeout")                 # 261222-042332-2776c0: killed at its time limit after a branchclash FAIL
    got, why = checksummary.gate_red_steps(job, log, rev)
    assert got is None and "exit 124" in why


# --- the record (checksummary.record_gate / record) and the lint (reportlint) -------------------------------------------------

def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


def commit(tree, path, text="x\n"):
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", f"[tools] {path}")
    return git(tree, "rev-parse", "HEAD")


@pytest.fixture
def tree(tmp_path):
    """BASE, then a tip that changes a make-check input and a test file: [H8] and [H7] both ask for a run of the tip."""
    t = tmp_path / "tree"
    t.mkdir()
    git(t, "init", "-q", "-b", "master")
    (t / ".gitignore").write_text(".team/\n")
    base = commit(t, "a.txt")
    (t / "tests").mkdir()
    (t / "tests" / "test_x.py").write_text("x = 1\n")
    tip = commit(t, "src/a.c")
    (t / ".team").mkdir()
    return t, base, tip


def record(t, rev, results, **kw):
    job, log, head = gate_job(rev, results, **kw)
    out = checksummary.record_gate(t, TASK, job, log, rev, [n for n, _w in results], header=head)
    assert all(rc is not None for _c, rc, _t in out), out
    return job, log, head


def parsed(t, check):
    p = t / ".team" / checksummary.output_name(TASK, check)
    return checksummary.parse_output(p, p.read_text(), t, None)


BODY = "- make check: PASS (the tip gate)\n- make mergetests-range: `mergetests: 5 test files passed`\n"
WATCHED = ("U1", "H7", "H8", "H11")


def lint(t, base, tip, body=BODY, rules=WATCHED, brief=None):
    text = f"# {TASK} report\nReview range: `{base}..{tip}`\n## Checks\n{body}\nTested: {tip}\nSTATUS: DONE\n"
    p = t / ".team" / f"{TASK}-report.md"
    p.write_text(text)
    return [(r, n, m) for r, n, m in rp.lint_text(text, brief, t, report_path=str(p), notes=[]) if r in rules]


def test_record_names_the_red_step_and_still_fails_closed(tree, capsys):
    t, _base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    mc, bc = parsed(t, "make check"), parsed(t, "branchclash")
    assert mc["gate_red"] == ["branchclash"] and checksummary.passed(mc) is False
    assert "red only by branchclash" in mc["failed_closed"] and gateresult.RULING_FORM in mc["failed_closed"]
    assert bc["gate_red"] == [] and bc["exit"] == 1                     # the red step's own record is a plain failure
    # the summary tool still prints it failed closed, with the red step named
    assert "FAILED CLOSED" in checksummary.canonical(mc, t) and "branchclash" in checksummary.canonical(mc, t)


def test_record_of_every_other_failed_job_is_as_before(tree):
    t, _base, tip = tree
    for kw, res in (({}, results_of(("make check",))), ({}, results_of(("branchclash", "pytest"))),
                    ({"exit": 124}, results_of(("branchclash",))), ({"kind": "commit"}, results_of(("branchclash",)))):
        record(t, tip, res, **kw)
        for check in ("make pc-check", "make mergetests-range"):
            o = parsed(t, check)
            assert o["gate_red"] == [] and "is failed (recorded exit 0)" in o["failed_closed"], (kw, check)
            assert "its passed steps do not count" in o["failed_closed"] and "red only by" not in o["failed_closed"]
        found = lint(t, _base, tip, BODY + "\n" + ruling("branchclash") + "\n" + ruling("claimslint") + "\n")
        assert {"H8", "H7"} <= {r for r, _n, _m in found}, (kw, found)


def test_record_by_hand_through_the_record_command(tree, monkeypatch, capsys):
    """`checksummary.py record --mjs-job` (no plan file) reaches the same check through the job's own command."""
    t, _base, tip = tree
    job, log, _head = gate_job(tip, results_of(("claimslint",)))
    monkeypatch.setattr(checksummary, "mjs_job", lambda jid: job)
    monkeypatch.setattr(checksummary, "mjs_out", lambda *a: log)
    rc = checksummary.main(["record", "--task", TASK, "--check", "make check", "--mjs-job", JID, "--tree", str(t)])
    assert rc == 1 and parsed(t, "make check")["gate_red"] == ["claimslint"]


@pytest.mark.parametrize("field,changes", [
    ("gate red steps: make check", {}), ("gate red steps: branchclash, make check", {}),
    ("gate red steps: branchclash, branchclash", {}), ("gate red steps: ", {}),
    ("gate red steps: branchclash", {"exit": "1"}), ("gate red steps: branchclash", {"mjs state": "done"}),
    ("gate red steps: branchclash", {"mjs state": "lost"}), ("gate red steps: branchclash", {"gate section": ""}),
    ("gate red steps: branchclash", {"mjs job": ""})])
def test_a_record_field_that_cannot_be_right_counts_for_nothing(field, changes):
    fields = {"exit": "0", "mjs state": "failed", "mjs job": JID, "gate section": "make check", **changes}
    k, v = field.split(": ", 1)
    fields[k] = v
    assert checksummary.record_red(fields) == []
    assert checksummary.record_red({**fields, "gate red steps": "branchclash", "exit": "0", "mjs state": "failed",
                                    "mjs job": JID, "gate section": "make check"}) == ["branchclash"]


def test_without_the_form_nothing_changes(tree):
    """Twin: the same report without a `Gate ruling:` line gives the same findings (rule and line) whether the records carry
    the red-step mark or are the records the tool wrote before (the mark lines removed)."""
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    marked = lint(t, base, tip)
    assert {"H7", "H8", "U1"} <= {r for r, _n, _m in marked}
    assert all("step branchclash" in m and gateresult.RULING_FORM in m for r, _n, m in marked if r in ("H7", "H8")), marked
    for p in (t / ".team").glob(f"{TASK}-*.txt"):
        p.write_text("".join(x for x in p.read_text().splitlines(True) if not x.startswith("# gate red")))
    plain = lint(t, base, tip)
    assert [(r, n) for r, n, _m in plain] == [(r, n) for r, n, _m in marked]
    # and a ruling line changes nothing for the old records
    assert [(r, n) for r, n, _m in lint(t, base, tip, BODY + "\n" + ruling("branchclash") + "\n")] == [(r, n) for r, n, _m in plain]


def test_with_the_form_the_passed_steps_count(tree):
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    assert lint(t, base, tip, BODY + "\n" + ruling("branchclash") + "\n") == []
    assert lint(t, base, tip, BODY + "\n- " + ruling("branchclash", when="user 2026-12-23 19:25") + "\n") == []
    # the red step's own PASS claim is still a finding: the ruling counts the passed steps, it does not turn the red one green
    found = lint(t, base, tip, BODY + "- branchclash: PASS\n\n" + ruling("branchclash") + "\n")
    assert {r for r, _n, _m in found} == {"U1"} and all("branchclash" in m for _r, _n, m in found), found


def test_each_red_step_needs_its_own_ruling_for_this_job(tree):
    t, base, tip = tree
    record(t, tip, results_of(("branchclash", "claimslint")))
    both = ruling("branchclash") + "\n" + ruling("claimslint") + "\n"
    assert lint(t, base, tip, BODY + "\n" + both) == []
    for name, lines in {
            "only one of two": ruling("branchclash"),
            "the other only": ruling("claimslint"),
            "another job": ruling("branchclash", jid=OTHER_JID) + "\n" + ruling("claimslint"),
            "another step": ruling("mergeloss") + "\n" + ruling("claimslint"),
            "one step twice": ruling("claimslint") + "\n" + ruling("claimslint")}.items():
        found = lint(t, base, tip, BODY + "\n" + lines + "\n")
        assert {"H7", "H8"} <= {r for r, _n, _m in found}, name
        assert any("not quoted for this job: step" in m for _r, _n, m in found), name


BAD_FORMS = {
    "no quotation": f"Gate ruling: MJS {JID} step branchclash: orchestrator 2026-12-23 19:2x",
    "an empty quotation": ruling("branchclash", quote=""),
    "a short quotation": ruling("branchclash", quote="accepted"),
    "blanks as a quotation": ruling("branchclash", quote=" " * 30),
    "no time": ruling("branchclash", when="orchestrator 2026-12-23"),
    "no date": ruling("branchclash", when="orchestrator 19:2x"),
    "nobody": ruling("branchclash", when="2026-12-23 19:2x"),
    "the coder as the source": ruling("branchclash", when="coder 2026-12-23 19:2x"),
    "no job": f'Gate ruling: step branchclash: orchestrator 2026-12-23 19:2x, "{QUOTE}"',
    "a short job id": f'Gate ruling: MJS 261224-100000 step branchclash: orchestrator 2026-12-23 19:2x, "{QUOTE}"',
    "no step": f'Gate ruling: MJS {JID}: orchestrator 2026-12-23 19:2x, "{QUOTE}"',
    "two steps on one line": f'Gate ruling: MJS {JID} step branchclash, claimslint: orchestrator 2026-12-23 19:2x, "{QUOTE}"',
    "words after the quotation": ruling("branchclash") + " and so the gate is green",
    "in the middle of a line": "As said: " + ruling("branchclash"),
    "inside a fence": "```\n" + ruling("branchclash") + "\n```",
    "another label": ruling("branchclash").replace("Gate ruling:", "Ruling:"),
    "lower case label": ruling("branchclash").replace("Gate ruling:", "gate ruling:"),
}


@pytest.mark.parametrize("name", BAD_FORMS)
def test_a_line_that_is_not_the_form_counts_for_nothing(tree, name):
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    found = lint(t, base, tip, BODY + "\n" + BAD_FORMS[name] + "\n")
    assert {"H7", "H8", "U1"} <= {r for r, _n, _m in found}, (name, found)


def test_a_misfit_line_is_named_with_its_line_number(tree):
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    found = lint(t, base, tip, BODY + "\n" + BAD_FORMS["a short quotation"] + "\n")
    assert any("the `Gate ruling:` line 7 counts for nothing: its quotation is shorter than 20" in m for _r, _n, m in found), found
    assert gateresult.ruling_lines([ruling("make check")])[1] == [(1, "step `make check` is never accepted (only claimslint, "
                                                                      "branchclash, mergeloss)")]


def test_a_red_make_check_is_never_accepted_whatever_is_quoted(tree):
    t, base, tip = tree
    for red in NEVER[:5]:
        record(t, tip, results_of((red,)))
        quoted = "\n".join(ruling(s) for s in ACCEPTED) + "\n" + ruling(red) + "\n"
        found = lint(t, base, tip, BODY + "\n" + quoted)
        assert {"H7", "H8"} & {r for r, _n, _m in found}, (red, found)
    # a forged mark naming make check as an accepted red step, with a ruling line for it
    record(t, tip, results_of(("branchclash",)))
    p = t / ".team" / checksummary.output_name(TASK, "make mergetests-range")
    p.write_text(p.read_text().replace("# gate red steps: branchclash", "# gate red steps: make check"))
    found = lint(t, base, tip, BODY + "\n" + ruling("make check") + "\n" + ruling("branchclash") + "\n")
    assert "H7" in {r for r, _n, _m in found} and "H8" not in {r for r, _n, _m in found}, found


def test_a_gate_of_another_revision_never_counts_for_the_tip(tree):
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    later = commit(t, "docs/note.md")                       # the reviewed tip moved on: the gate is an ancestor's
    found = lint(t, base, later, BODY + "\n" + ruling("branchclash") + "\n")
    assert {"H7", "H8"} <= {r for r, _n, _m in found}
    assert any(f"not exactly the reviewed tip {later[:10]}" in m for _r, _n, m in found), found
    # a commit with the tip's very tree (an empty commit) is not the reviewed tip either
    git(t, "commit", "-q", "--allow-empty", "-m", "[docs] empty")
    empty = git(t, "rev-parse", "HEAD")
    record(t, later, results_of(("branchclash",)))
    found = lint(t, base, empty, BODY + "\n" + ruling("branchclash") + "\n")
    assert {"H7", "H8"} <= {r for r, _n, _m in found}, found
    assert lint(t, base, later, BODY + "\n" + ruling("branchclash") + "\n") == []


def test_another_reason_to_fail_closed_survives_the_ruling(tree):
    """The ruling lifts only the failed job's verdict: a mergetests section whose memory cap was not set stays failed closed."""
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    p = t / ".team" / checksummary.output_name(TASK, "make mergetests-range")
    p.write_text(p.read_text() + "mergetests: SETUP FAILED: no memory cap (systemd-run missing)\n")
    found = lint(t, base, tip, BODY + "\n" + ruling("branchclash") + "\n")
    assert "H7" in {r for r, _n, _m in found} and "H8" not in {r for r, _n, _m in found}, found


def test_required_check_h11_follows_the_ruling(tree):
    t, base, tip = tree
    record(t, tip, results_of(("branchclash",)))
    brief = "Checks: `make check`, `make mergetests-range BASE=<BASE>`.\n"
    body = f"- make check and make mergetests-range: see the tip gate MJS {JID}, 6/7, branchclash FAIL\n"
    assert "H11" in {r for r, _n, _m in lint(t, base, tip, body, brief=brief)}
    assert "H11" not in {r for r, _n, _m in lint(t, base, tip, body + "\n" + ruling("branchclash") + "\n", brief=brief)}


def test_pre_review_h13_takes_the_same_line(tree):
    t, base, tip = tree
    _job, log, _head = record(t, tip, results_of(("branchclash",)))
    lines = lambda body: rp.report_lines(f"# {TASK} report\nReview range: `{base}..{tip}`\n- tip gate MJS {JID}: 6/7\n{body}\n")
    run = lambda body: rp.tip_gate_fails(lines(body), t, tip, lambda i: False, None, fetch=lambda j: log, submitted=lambda j: 1.0)
    assert [r for r, _n, _m in run("")] == ["H13"]
    assert run(ruling("branchclash")) == []


@pytest.mark.parametrize("rc", [0, 1, 3])
def test_gate_keeps_all_failure_lines(tmp_path, rc):
    command = f"(cat; exit {rc}) " + gate.MERGETESTS_KEEP
    lines = [f"mergetests| failure line {i}\n" for i in range(4100)]
    tail = [f"rest {i}\n" for i in range(50)]
    result = subprocess.run(["bash", "-c", command], env={"TMPDIR": str(tmp_path)}, input="".join(lines + tail),
                            capture_output=True, text=True)
    assert result.returncode == rc and result.stdout == "".join(lines + tail[-30:])
