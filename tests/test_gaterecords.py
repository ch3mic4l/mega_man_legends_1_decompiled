"""m7-gaterecords1 (retro 2026-12-13 #2): gate collection (tools/mjs/gate.py --verdict, tools/commitgate.py --collect-only)
writes the per-section checksummary records itself, and reportlint [U1] meets them: a green job's sections are recorded PASS; a
failed job's sections are recorded failed closed and a PASS claim on one is a finding. Synthetic git trees and MJS records."""
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "mjs"))
import checksummary  # noqa: E402
import commitgate  # noqa: E402
import gate  # noqa: E402
import gateplan  # noqa: E402
import reportlint as rp  # noqa: E402

TASK = "m7-x-r1"
BRIEF = "Checks: `make check`, `make pc-check`, `make hygiene`, `git diff --check`.\n"


def git(tree, *args):
    env = {**os.environ, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t",
           "GIT_COMMITTER_EMAIL": "t@t"}
    return subprocess.run(["git", *args], cwd=tree, check=True, capture_output=True, text=True, env=env).stdout.strip()


def commit(tree, text):
    (tree / "a.txt").write_text(text)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", text.strip())
    return git(tree, "rev-parse", "HEAD")


@pytest.fixture
def tree(tmp_path):
    t = tmp_path / "tree"
    t.mkdir()
    git(t, "init", "-q", "-b", "master")
    (t / ".gitignore").write_text(".team/\n")
    commit(t, "base\n")
    commit(t, "tip\n")
    (t / ".team").mkdir()
    return t


HALVES = (("home", "K-home", ["make check", "make hygiene"]), ("code", "K-code", ["make pc-check", "git diff --check"]))


def make_plan(tree, rev, jobs, kind="tip", plan="abc123abc123"):
    rec = gateplan.new(TASK, kind, rev, "split", [(h, k, c, False) for h, k, c in HALVES], plan)
    for h, j in zip(rec["halves"], jobs):
        h["job"] = j
    rec["complete"] = True
    return rec, gateplan.save(rec, gateplan.path_for(rec, tree))


def log_of(rec, half, results, total=True):
    """A gate half's log: its plan line, then a section per (check, PASS|FAIL|None) (None: the job ended inside it)."""
    out = [gateplan.header(rec["plan"], rec["task"], rec["kind"], rec["rev"], half)]
    for name, word in results:
        out += [f"gate: >>> {name}", f"output of {name}"]
        if word is None:
            return "\n".join(out) + "\n"
        out.append(f"gate: {name}: PASS" if word == "PASS" else f"gate: {name}: FAIL (exit 2)")
    if total:
        n = sum(w == "PASS" for _n, w in results)
        out.append(f"gate: {n}/{len(results)} passed")
    return "\n".join(out) + "\n"


def job(jid, key, state="done", exit=0):
    return {"id": jid, "key": key, "state": state, "exit": exit, "active": False, "cmd": "bash -ec gate", "cwd": "/w",
            "started": 1.0, "ended": 2.0}


def records(tree):
    return {p.name: checksummary.parse_output(p, p.read_text(), tree, None) for p in (tree / ".team").glob(f"{TASK}-*.txt")}


def u1(tree, head, checks):
    p = tree / ".team" / f"{TASK}-report.md"
    p.write_text(f"# {TASK} report\n## Summary\n- x\n## Checks\n{checks}\nTested: {head} (make check)\nSTATUS: DONE\n")
    found = rp.lint_text(p.read_text(), BRIEF, tree, report_path=p, notes=[])
    return [x for r, _l, x in found if r == "U1"]


ALL_PASS = {"home": [("make check", "PASS"), ("make hygiene", "PASS")],
            "code": [("make pc-check", "PASS"), ("git diff --check", "PASS")]}


def test_green_gate_verdict_records_each_section_pass(tree, capsys):
    head = git(tree, "rev-parse", "HEAD")
    rec, path = make_plan(tree, head, ["261213-100000-aaaaaa", "261213-100001-bbbbbb"])
    fetched = {h["job"]: (job(h["job"], h["key"]), log_of(rec, h["half"], ALL_PASS[h["half"]])) for h in rec["halves"]}
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 0
    out = capsys.readouterr().out
    assert "gate: combined: PASS" in out and out.count("gate: recorded: ") == 4, out
    got = records(tree)
    assert sorted(got) == sorted(f"{TASK}-{n}.txt" for n in ("make-check", "make-hygiene", "make-pc-check", "git-diff-check"))
    for o in got.values():
        assert o["exit"] == 0 and not o["failed_closed"] and o["rev"] == head and checksummary.passed(o), o
    assert u1(tree, head, "- make check: PASS\n- make pc-check: PASS\n- make hygiene: clean\n- git diff --check: clean\n") == []
    # --no-record: the verdict alone, nothing written
    for p in (tree / ".team").glob(f"{TASK}-make-*.txt"):
        p.unlink()
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree, record=False) == 0
    assert "gate: recorded" not in capsys.readouterr().out and not list((tree / ".team").glob(f"{TASK}-make-*.txt"))


def test_failed_gate_sections_fail_closed_and_a_pass_claim_is_u1(tree, capsys):
    """The code half failed (MJS state `failed`, killed inside `git diff --check`): its PASS section `make pc-check` is recorded
    failed closed (the job's state), `git diff --check` failed closed (no result line of its own); the home half stays green.
    A PASS claim on either code check is a U1 finding; the green `make check` claim is not."""
    head = git(tree, "rev-parse", "HEAD")
    rec, path = make_plan(tree, head, ["261213-100000-aaaaaa", "261213-100001-bbbbbb"])
    code_log = log_of(rec, "code", [("make pc-check", "PASS"), ("git diff --check", None)])
    fetched = {rec["halves"][0]["job"]: (job(rec["halves"][0]["job"], "K-home"), log_of(rec, "home", ALL_PASS["home"])),
               rec["halves"][1]["job"]: (job(rec["halves"][1]["job"], "K-code", state="failed", exit=137), code_log)}
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 1
    got = records(tree)
    pc, gd = got[f"{TASK}-make-pc-check.txt"], got[f"{TASK}-git-diff-check.txt"]
    assert "is failed" in pc["failed_closed"] and checksummary.passed(pc) is False, pc
    assert "no `gate: git diff --check: PASS|FAIL` line" in gd["failed_closed"] and checksummary.passed(gd) is False, gd
    assert checksummary.passed(got[f"{TASK}-make-check.txt"])
    found = u1(tree, head, "- make check: PASS\n- make pc-check: PASS\n- git diff --check: clean\n- make hygiene: clean\n")
    assert len(found) == 2 and any("make-pc-check" in x for x in found) and any("git-diff-check" in x for x in found), found
    # a `done` job that exited non-zero because one check FAILed keeps the other sections' own PASS
    fetched[rec["halves"][1]["job"]] = (job(rec["halves"][1]["job"], "K-code", exit=1),
                                        log_of(rec, "code", [("make pc-check", "PASS"), ("git diff --check", "FAIL")]))
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 1
    got = records(tree)
    assert checksummary.passed(got[f"{TASK}-make-pc-check.txt"]) and got[f"{TASK}-git-diff-check.txt"]["exit"] == 2
    found = u1(tree, head, "- make pc-check: PASS\n- git diff --check: clean\n")
    assert len(found) == 1 and "git-diff-check" in found[0], found


def test_unfinished_or_foreign_jobs_are_not_recorded(tree, capsys):
    head = git(tree, "rev-parse", "HEAD")
    rec, path = make_plan(tree, head, ["261213-100000-aaaaaa", "261213-100001-bbbbbb"])
    fetched = {rec["halves"][0]["job"]: (job(rec["halves"][0]["job"], "K-home", state="running", exit=None), ""),
               rec["halves"][1]["job"]: (job(rec["halves"][1]["job"], "K-other"), log_of(rec, "code", ALL_PASS["code"]))}
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 2
    out = capsys.readouterr().out
    assert out.count("gate: not recorded: ") == 3 and not records(tree), out


def fake_client(tmp_path, monkeypatch, jobs, logs):
    d = tmp_path / "client"
    d.mkdir(exist_ok=True)
    (d / "jobs.json").write_text(json.dumps(jobs))
    for jid, text in logs.items():
        (d / f"{jid}.log").write_text(text)
    client = d / "mjs"
    client.write_text(f"#!/bin/sh\n[ \"$1\" = ls ] && cat {d / 'jobs.json'}\n[ \"$1\" = logs ] && cat {d}/$2.log\nexit 0\n")
    client.chmod(0o755)
    monkeypatch.setenv("CHECKSUMMARY_MJS", str(client))


def test_collect_only_records_plans_newest_evidence_kept(tree, tmp_path, monkeypatch, capsys):
    """commitgate --collect-only records each plan's sections; a gate at an older revision never replaces the tip's record, and
    at one revision the later submission (job ID) wins whichever order the plans are read in."""
    base = git(tree, "rev-list", "--max-parents=0", "HEAD")
    tip = git(tree, "rev-parse", "HEAD")
    mid = git(tree, "rev-parse", "HEAD~1")
    if mid == base:                                   # base..tip must hold two commits
        tip = commit(tree, "tip2\n")
        mid = git(tree, "rev-parse", "HEAD~1")
    late, _ = make_plan(tree, tip, ["261213-090000-cccccc", "261213-090001-dddddd"], plan="aaaaaaaaaaaa")
    early, _ = make_plan(tree, tip, ["261213-080000-eeeeee", "261213-080001-ffffff"], plan="bbbbbbbbbbbb")
    old, _ = make_plan(tree, mid, ["261213-100000-111111", "261213-100001-222222"], plan="cccccccccccc")
    jobs, logs = [], {}
    for rec, fail in ((late, False), (early, True), (old, True)):
        for h in rec["halves"]:
            st = ("failed", 1) if fail else ("done", 0)
            jobs.append(job(h["job"], h["key"], *st))
            logs[h["job"]] = log_of(rec, h["half"], [(n, "FAIL" if fail else "PASS") for n in h["checks"]])
    fake_client(tmp_path, monkeypatch, jobs, logs)
    assert commitgate.main(["--range", f"{base}..{tip}", "--tree", str(tree), "--task", f"mml-{TASK}", "--collect-only"]) == 0
    out = capsys.readouterr().out
    got = records(tree)
    assert len(got) == 4 and all(checksummary.passed(o) and o["rev"] == tip for o in got.values()), (out, got)
    assert all(o["mjs_job"] in (late["halves"][0]["job"], late["halves"][1]["job"]) for o in got.values())
    assert "later than" in out
    snap = json.loads((tree / ".team" / f"commitgate-{TASK}.txt").read_text())
    assert len(snap["records"]) == 4                  # the new records travel in the snapshot


def test_empty_log_of_a_green_job_records_no_pass(tree, capsys):
    """m7-gaterecords1fix1 (review of m7-gaterecords1 r1, item 1): a finished `done`/exit-0 half with its plan's key but an
    empty (unreadable) log, or a log with the plan line and no section markers, records no PASS; checksummary.passed() never
    sees one."""
    head = git(tree, "rev-parse", "HEAD")
    rec, path = make_plan(tree, head, ["261213-100000-aaaaaa", "261213-100001-bbbbbb"])
    fetched = {h["job"]: (job(h["job"], h["key"]), "") for h in rec["halves"]}
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 2
    out = capsys.readouterr().out
    assert out.count("gate: not recorded: ") == 4 and "log is empty" in out and not records(tree), out
    # the plan line alone (no `gate: >>> ` markers, no result lines): failed closed, never a pass
    fetched = {h["job"]: (job(h["job"], h["key"]),
                          gateplan.header(rec["plan"], rec["task"], rec["kind"], rec["rev"], h["half"]) + "\nall fine\n")
               for h in rec["halves"]}
    gate.verdict(str(path), lambda j: fetched[j], tree=tree)
    got = records(tree)
    assert len(got) == 4 and all(o["failed_closed"] and checksummary.passed(o) is False for o in got.values()), got
    assert len(u1(tree, head, "- make check: PASS\n- make pc-check: PASS\n")) == 2


@pytest.mark.parametrize("who", ["task", "rev", "plan", "half", "twice"])
def test_foreign_plan_line_with_pass_sections_is_not_retained(tree, tmp_path, monkeypatch, capsys, who):
    """A log whose plan line names another task, revision, plan or half (or carries two plan lines), with PASS sections and no
    entry revision trailer, is retained by neither collection path, though its MJS record has the plan's ID and key."""
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-list", "--max-parents=0", "HEAD")
    rec, path = make_plan(tree, head, ["261213-100000-aaaaaa", "261213-100001-bbbbbb"])
    other = {**rec, **{"task": {"task": "m7-other-r1"}, "rev": {"rev": base}, "plan": {"plan": "fffffffffff0"}}.get(who, {})}

    def foreign(h):
        half = "code" if who == "half" and h["half"] == "home" else "home" if who == "half" else h["half"]
        text = log_of(other, half, ALL_PASS[h["half"]])
        if who == "twice":
            text = gateplan.header(rec["plan"], rec["task"], rec["kind"], rec["rev"], h["half"]) + "\n" + text
        return text
    fetched = {h["job"]: (job(h["job"], h["key"]), foreign(h)) for h in rec["halves"]}
    assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 2
    out = capsys.readouterr().out
    assert out.count("gate: not recorded: ") == 4 and "are not exactly" in out and not records(tree), out
    fake_client(tmp_path, monkeypatch, [fetched[h["job"]][0] for h in rec["halves"]],
                {h["job"]: fetched[h["job"]][1] for h in rec["halves"]})
    assert commitgate.main(["--range", f"{base}..{head}", "--tree", str(tree), "--task", f"mml-{TASK}", "--collect-only"]) == 0
    out = capsys.readouterr().out
    assert out.count("commitgate: not recorded: ") == 4 and not records(tree), out


def test_genuine_failed_section_still_recorded_after_header_check(tree, tmp_path, monkeypatch, capsys):
    """A job of this plan that FAILed one section (its own plan line) is still recorded by both paths: the FAIL as exit 2, the
    other section's own PASS kept; the plan line check refuses only foreign or missing evidence."""
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-list", "--max-parents=0", "HEAD")
    rec, path = make_plan(tree, head, ["261213-100000-aaaaaa", "261213-100001-bbbbbb"])
    fetched = {rec["halves"][0]["job"]: (job(rec["halves"][0]["job"], "K-home", exit=1),
                                         log_of(rec, "home", [("make check", "FAIL"), ("make hygiene", "PASS")])),
               rec["halves"][1]["job"]: (job(rec["halves"][1]["job"], "K-code"), log_of(rec, "code", ALL_PASS["code"]))}
    for collect in ("verdict", "collect-only"):
        for p in (tree / ".team").glob(f"{TASK}-*.txt"):
            p.unlink()
        if collect == "verdict":
            assert gate.verdict(str(path), lambda j: fetched[j], tree=tree) == 1
        else:
            fake_client(tmp_path, monkeypatch, [v[0] for v in fetched.values()], {k: v[1] for k, v in fetched.items()})
            assert commitgate.main(["--range", f"{base}..{head}", "--tree", str(tree), "--task", f"mml-{TASK}",
                                    "--collect-only"]) == 0
        capsys.readouterr()
        got = records(tree)
        assert len(got) == 4, (collect, got)
        mc = got[f"{TASK}-make-check.txt"]
        assert mc["exit"] == 2 and checksummary.passed(mc) is False, (collect, mc)
        assert checksummary.passed(got[f"{TASK}-make-hygiene.txt"]) and checksummary.passed(got[f"{TASK}-make-pc-check.txt"])


def test_a_record_git_cannot_order_is_kept_with_a_gap(tree, monkeypatch):
    """m7-toolfix20a: when git cannot say whether the retained record is the later one, it is kept and named, never replaced."""
    tip, mid = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    for rev, jid, word in ((tip, "261213-090000-cccccc", "PASS"), (mid, "261213-100000-111111", "FAIL")):
        rec, _ = make_plan(tree, rev, [jid, jid])
        out = checksummary.record_gate(tree, TASK, job(jid, "K-home"), log_of(rec, "home", [("make check", word)]), rev, ["make check"],
                                       header=gateplan.header(rec["plan"], TASK, "tip", rev, "home"))
        if rev == tip:
            def cannot_tell(*_a, **_k):
                raise checksummary.gitrec.GitRecordError("git merge-base exited 128")
            monkeypatch.setattr(checksummary, "is_ancestor", lambda *_a: True)       # the job's own HEAD test still answers
            monkeypatch.setattr(checksummary.gitrec, "is_ancestor", cannot_tell)
    assert any("GAP: kept" in str(why) and "exited 128" in str(why) for _c, _o, why in out), out
    assert [o["rev"] for o in records(tree).values()] == [tip]
