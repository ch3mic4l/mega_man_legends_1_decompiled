"""tools/reportlint.py: a report's status line, tested revision, release evidence, the brief's checks and DONE against undone items, in a temp
git tree; and tools/pc/release_check.py's `dirty` list, which the evidence rule reads."""
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

import recipe_cases

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import namepreflight  # noqa: E402
import reportlint as rp  # noqa: E402
import reportaudit as ra  # noqa: E402


def audit_commit(tree, path, text, subject):
    p = tree / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    git(tree, "add", path)
    git(tree, "commit", "-qm", subject)
    return git(tree, "rev-parse", "HEAD")


def test_audit_per_commit_rejects_combined_tree(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = audit_commit(tree, "src/main/a.c", "int One(void) { return 1; }\n", "[sym] one")
    tip = audit_commit(tree, "config/a.txt", "two\n", "[sym] two")
    lines = [f"make check at {tip}: exit 0, byte-identical",
             f"make check at {first}: not checked alone; combined tree byte-identical"]
    found = ra.per_commit(tree, base, tip, lines, "Checks: `make check` per commit")
    assert len(found) == 1 and first in found[0][2] and found[0][0] == "H1"


def test_audit_per_commit_accepts_exact_shas_and_docs_only(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = audit_commit(tree, "include/a.h", "int One(void);\n", "[sym] one")
    tip = audit_commit(tree, "docs/a.md", "prose\n", "[docs] evidence")
    assert not ra.per_commit(tree, base, tip, [f"make check {first[:10]}: exit 0"],
                             "Checks: `make check` per commit")


def test_audit_per_commit_does_not_accept_failed_exit(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "Makefile", "all:\n", "[tools] build")
    assert ra.per_commit(tree, base, tip, [f"make check {tip}: exit 2"], "make check per commit")


@pytest.mark.parametrize("path,summary,status,revision,expected", [
    ("src/a.c", "7/7", "exit 0", "own", False),
    ("src/a.c", "6/7", "exit 0", "own", True),
    ("src/a.c", "7/7", "exit 1", "own", True),
    ("src/a.c", "7/7", "exit 0", "other", True),
    ("src/a.c", "7/7", "exit 0", "missing", True),
    ("src/a.c", "7/7", "exit 0 cancelled", "own", True),
    ("src/a.c", "7/7", "timed-out", "own", True),
    ("Makefile", "7/7", "exit 0", "own", True),
])
def test_audit_per_commit_code_gate(tree, monkeypatch, path, summary, status, revision, expected):
    import commitgate
    # Synthetic repository has no LOGO/configure graph. The fixed packer list
    # stays real, including Makefile; only the absent dynamic graph is empty.
    monkeypatch.setattr(commitgate._gate(), "logo_inputs", lambda rev: [])
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, path, "synthetic\n", "[tools] synthetic gate input")
    token = {"own": tip[:10], "other": base, "missing": ""}[revision]
    line = f"Source commit {token}: code-only commit gate MJS 261210-100455-3101ac, `gate: {summary} passed`, {status}."
    found = ra.per_commit(tree, base, tip, [line], "make check per commit")
    assert bool(found) == expected
    if expected:
        assert tip in found[0][2] and "gate must show that rev" in found[0][2]


# m7-carrysweep4 (retrotool30 review P3): the [H1] finding names which condition rejected a code-only gate line.
@pytest.mark.parametrize("path,summary,status,revision,reason", [
    ("src/a.c", "gate: 6/7 passed", "exit 0", "own", "summary `gate: 6/7 passed` is not every check passed"),
    ("src/a.c", "gate: 7/7 passed", "exit 1", "own", "shows no `exit 0`"),
    ("src/a.c", "gate: 7/7 passed", "exit 0 cancelled", "own", "names a failed, red, partial, timed-out or cancelled state"),
    ("src/a.c", "no summary", "exit 0", "own", "has no `gate: N/N passed` summary"),
    ("Makefile", "gate: 7/7 passed", "exit 0", "own", "changes a packer input"),
    ("src/a.c", "gate: 7/7 passed", "exit 0", "other", None),
    ("src/a.c", "gate: 7/7 passed", "exit 0", "missing", None),
])
def test_audit_per_commit_code_gate_names_the_reject_reason(tree, monkeypatch, path, summary, status, revision, reason):
    import commitgate
    monkeypatch.setattr(commitgate._gate(), "logo_inputs", lambda rev: [])
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, path, "synthetic\n", "[tools] synthetic gate input")
    token = {"own": tip[:10], "other": base, "missing": ""}[revision]
    line = f"Source commit {token}: code-only commit gate MJS 261210-100455-3101ac, `{summary}`, {status}."
    [finding] = ra.per_commit(tree, base, tip, [line], "make check per commit")
    if reason:
        assert "rejected: " in finding[2] and reason in finding[2]
    else:
        assert "rejected:" not in finding[2]


@pytest.mark.parametrize("state,exit_code,summary,path,expected", [
    ("done", 0, "gate: 7/7 passed", "src/a.c", False),
    ("failed", 1, "gate: 6/7 passed", "src/a.c", True),
    ("done", 0, "", "src/a.c", True),
    ("cancelled", 0, "gate: 7/7 passed", "src/a.c", True),
    ("done", 0, "gate: 7/7 passed", "Makefile", True),
])
def test_audit_per_commit_code_snapshot(tree, monkeypatch, state, exit_code, summary, path, expected):
    import commitgate
    gate = commitgate._gate()
    import code_entry
    import gateplan
    monkeypatch.setattr(gate, "ROOT", tree)
    monkeypatch.setattr(gate, "logo_inputs", lambda rev: [])
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, path, "synthetic\n", "[tools] synthetic gate input")
    body = gate.script([gate.CODE_BUILD, *gate.COMMIT_CODE], gateplan.header("e" * 12, "m7-x-r1", "commit", tip, "code"))
    argv = code_entry.bootstrap(tip, "/mjs/runs/mml-codesnap/split-" + "c" * 64, "d" * 64, ["bash", "-c", body])
    snap = tree / ".team" / "commitgate-m7-x-r1.txt"
    snap.parent.mkdir(exist_ok=True)
    snap.write_text(json.dumps({"version": 2, "records": {}, "jobs": [
        {"id": "J9", "state": state, "exit": exit_code, "argv": argv, "cmd": " ".join(argv)}], "logs": {"J9": summary}}))
    assert bool(ra.per_commit(tree, base, tip, [f"Commit gate at {tip}: snapshot J9"],
                              "make check per commit", stem="m7-x-r1")) == expected


def gate_commit(tree, path, minute):
    """A commit at a fixed committer time (minutes after 2026-01-01T00:00Z) for the [H6] timing cases."""
    (tree / path).parent.mkdir(parents=True, exist_ok=True)
    (tree / path).write_text(f"{path} {minute}\n")
    git(tree, "add", path)
    stamp = f"@{1767225600 + 60 * minute} +0000"
    git(tree, "commit", "-qm", f"[main] {path}", env={"GIT_AUTHOR_DATE": stamp, "GIT_COMMITTER_DATE": stamp})
    return git(tree, "rev-parse", "HEAD")


def gate_snapshot(tree, runs, stem="m7-x-r1"):
    path = tree / ".team" / f"commitgate-{stem}.txt"
    path.parent.mkdir(exist_ok=True)
    path.write_text(json.dumps({"version": 2, "logs": {}, "records": {}, "jobs": [
        {"id": f"j{i}", "state": "done", "exit": 0, "cmd": f"/opt/mml/entry.sh {rev} bash -ec 'make check'",
         "submitted": 1767225600 + 60 * minute} for i, (rev, minute) in enumerate(runs)]}))


def test_audit_commit_gate_late_check(tree):
    """[H6] (SR7-Q1 (b)): a check submitted after the next code commit is a finding naming the standing rule."""
    base = git(tree, "rev-parse", "HEAD")
    first = gate_commit(tree, "src/a.c", 10)
    tip = gate_commit(tree, "src/b.c", 20)
    gate_snapshot(tree, [(first, 25), (tip, 26)])
    found = ra.commit_gate(tree, base, tip, [], "Checks: `make check` per commit", stem="m7-x-r1")
    assert len(found) == 1 and found[0][0] == "H6" and first[:10] in found[0][2] and "SR7-Q1 (b)" in found[0][2]


def test_audit_commit_gate_in_time_and_scope(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = gate_commit(tree, "src/a.c", 10)
    gate_commit(tree, "docs/x.md", 12)
    tip = gate_commit(tree, "include/b.h", 20)
    gate_snapshot(tree, [(first, 11), (tip, 40)])
    assert not ra.commit_gate(tree, base, tip, [], "Checks: `make check` per commit", stem="m7-x-r1")
    # no per-commit ask: no [H6], whatever the timing
    gate_snapshot(tree, [(first, 30), (tip, 40)])
    assert not ra.commit_gate(tree, base, tip, [], "Checks: `make check`", stem="m7-x-r1")


def test_audit_commit_gate_untimed_report_evidence(tree):
    """A run cited only in the report text satisfies [H1] but has no start time: [H6] asks for the snapshot. A commit with no
    run at all is [H1]'s finding only."""
    base = git(tree, "rev-parse", "HEAD")
    first = gate_commit(tree, "src/a.c", 10)
    second = gate_commit(tree, "src/b.c", 20)
    tip = gate_commit(tree, "src/c.c", 30)
    lines = [f"make check at {first}: exit 0", f"make check at {tip}: exit 0"]
    found = ra.commit_gate(tree, base, tip, lines, "make check per commit", stem="m7-x-r1")
    assert [f[0] for f in found] == ["H6"] and first[:10] in found[0][2] and "--collect-only" in found[0][2]
    assert found[0][2].startswith(first[:10]) and not any(f[2].startswith(second[:10]) for f in found)


def test_audit_commit_gate_tie_and_retry_are_notes(tree):
    """m7-h6gate1: a submission in the descendant's commit second (a tie) and a late green retry after an in-time job that
    died in configure are commitgate notes, not [H6] findings; [H1] with the task's stem counts the snapshot's green run."""
    base = git(tree, "rev-parse", "HEAD")
    first = gate_commit(tree, "src/a.c", 10)
    tip = gate_commit(tree, "src/b.c", 20)
    path = tree / ".team" / "commitgate-m7-x-r1.txt"
    path.parent.mkdir(exist_ok=True)
    t20 = 1767225600 + 60 * 20

    def snap(jobs, logs=None):
        path.write_text(json.dumps({"version": 2, "logs": logs or {}, "records": {}, "jobs": jobs}))

    def j(jid, rev, when, **kw):
        return {"id": jid, "state": "done", "exit": 0, "cmd": f"/opt/mml/entry.sh {rev} bash -ec 'make check'",
                "submitted": when, **kw}
    snap([j("j1", first, t20 + 0.5), j("j2", tip, t20 + 60)])
    assert not ra.commit_gate(tree, base, tip, [], "Checks: `make check` per commit", stem="m7-x-r1")
    snap([j("j1", first, t20 + 1.0), j("j2", tip, t20 + 60)])
    assert ra.commit_gate(tree, base, tip, [], "Checks: `make check` per commit", stem="m7-x-r1")
    snap([j("j0", first, t20 - 5, state="failed", exit=2), j("j1", first, t20 + 30), j("j2", tip, t20 + 60)],
         {"j0": "configure: splat failed\nmake: *** [Makefile:128: configure] Error 1\nmjs-entry: exit=2\n"})
    assert not ra.commit_gate(tree, base, tip, [], "Checks: `make check` per commit", stem="m7-x-r1")
    # [H1]: the report text mixes the retry with the failed job's wording, so only the snapshot shows the exact-SHA green
    lines = [f"make check at {first}: PASS exit=0 (first job failed in configure)", f"make check at {tip}: exit 0"]
    assert ra.per_commit(tree, base, tip, lines, "make check per commit")
    assert not ra.per_commit(tree, base, tip, lines, "make check per commit", stem="m7-x-r1")
    snap([j("j0", first, t20 - 5, state="failed", exit=2), j("j2", tip, t20 + 60)],
         {"j0": "make: *** [Makefile:128: configure] Error 1\n"})
    assert ra.per_commit(tree, base, tip, lines, "make check per commit", stem="m7-x-r1")   # an aborted job is no green


def test_audit_commit_gate_old_snapshot_refused(tree):
    """[H6] refuses a pre-evaluated `runs` snapshot (the old --save format, whole-job attribution): collect it again."""
    base = git(tree, "rev-parse", "HEAD")
    first = gate_commit(tree, "src/a.c", 10)
    tip = gate_commit(tree, "src/b.c", 20)
    path = tree / ".team" / "commitgate-m7-x-r1.txt"
    path.parent.mkdir(exist_ok=True)
    path.write_text(json.dumps({"runs": [{"rev": first, "exit": 0, "job": "j0", "source": "mjs", "submitted": 1767225600}]}))
    found = ra.commit_gate(tree, base, tip, [], "Checks: `make check` per commit", stem="m7-x-r1")
    assert len(found) == 1 and found[0][0] == "H6" and "--collect-only" in found[0][2] and "cannot be read" in found[0][2]


def test_commit_gate_wired_into_lint(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = gate_commit(tree, "src/a.c", 10)
    tip = gate_commit(tree, "src/b.c", 20)
    gate_snapshot(tree, [(first, 25), (tip, 26)])
    text = (f"# m7-x r1\nReview range: {base}..{tip}\nmake check per commit: {first} exit 0; {tip} exit 0\n"
            f"Tested: {tip}\nSTATUS: DONE\n")
    found = rp.lint_text(text, "Checks: `make check` per commit", tree, revision=tip)
    assert any(f[0] == "H6" and first[:10] in f[2] for f in found)


@pytest.mark.parametrize("offset", [2, 1])
def test_audit_apply_diff_unbalanced_function_uses_exact_context(offset):
    source = "int Broken(void) {\n    return 1;\n"
    patch = f"@@ -{offset} +{offset} @@\n-    return 1;\n+    return 2;\n"
    assert ra.apply_diff(source, patch, "Broken") == source.replace("return 1", "return 2")
    with pytest.raises(ValueError, match="missing or ambiguous"):
        ra.apply_diff(source, patch.replace("return 1", "return 9"), "Broken")


@pytest.mark.parametrize("audit, rule", [("per_commit", "H1"), ("pre_rename", "H2"),
                                       ("item_rows", "O12"), ("variants", "H4")])
def test_audit_unexpected_exception_fails_closed(tree, monkeypatch, audit, rule):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "docs/a.md", "prose\n", "[docs] tip")

    def broken(*args, **kwargs):
        raise RuntimeError("synthetic audit failure")

    monkeypatch.setattr(ra, audit, broken)
    text = f"Review range: {base}..{tip}\nTested: {tip}\nSTATUS: DONE\n"
    found = rp.lint_text(text, None, tree, revision=tip)
    assert any(tag == rule and "could not be checked: synthetic audit failure" in message
               for tag, _, message in found)


@pytest.mark.parametrize("command", ["fakematch", "namepreflight"])
def test_audit_pre_rename_rejects_final_tree_and_substitutes(tree, command):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "src/main/a.c", "int Renamed(void) { return 0; }\n", "[sym] rename")
    brief = f"Check before you rename: tools/{command}.py on the function range."
    assert ra.pre_rename(tree, base, tip, [f"{command} at {tip}: 0 findings", "empty bodies; skipped checks"], brief)


@pytest.mark.parametrize("command", ["fakematch", "namepreflight"])
def test_audit_pre_rename_accepts_parent_and_earlier_ancestor(tree, command):
    base = git(tree, "rev-parse", "HEAD")
    first = audit_commit(tree, "src/main/a.c", "int Renamed(void) { return 0; }\n", "[sym] rename")
    tip = audit_commit(tree, "src/main/b.c", "int Next(void) { return 0; }\n", "[sym] rename next")
    brief = f"Pre-rename checks: tools/{command}.py before a rename."
    assert not ra.pre_rename(tree, base, tip, [f"{command} at {base}: 0 findings"], brief)
    assert ra.pre_rename(tree, base, tip, [f"{command} at {first}: 0 findings"], brief)


def test_audit_pre_rename_rejects_sibling(tree):
    base = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-qb", "sibling")
    sibling = audit_commit(tree, "other.txt", "other\n", "other")
    git(tree, "checkout", "--detach", base)
    tip = audit_commit(tree, "src/main/a.c", "int Renamed(void) { return 0; }\n", "[sym] rename")
    assert ra.pre_rename(tree, base, tip, [f"fakematch at {sibling}: 0 findings"], "Pre-rename checks: fakematch")


def audit_rows(text):
    return rp.obligation_rows(("## Obligation table\n\n| Obligation | Evidence | Result |\n|---|---|---|\n" + text).splitlines())[0]


def test_audit_item_rows_rejects_aggregate_pool_and_bodies(tree):
    base = git(tree, "rev-parse", "HEAD")
    audit_commit(tree, "config/symbols.us.main.txt", "One_table = 0x80012340;\nTwo_table = 0x80012350;\n", "[sym] data")
    tip = audit_commit(tree, "src/main/a.c", "int First(void) { return 1; }\nint Second(void) { return 2; }\n", "[sym] bodies")
    rows = audit_rows("| Pool rows (2 applied) | two rows | PASS |\n| Edited bodies | checks | PASS |")
    found = ra.item_rows(tree, base, tip, "one obligation table row per edited function; each pool row", rows)
    assert len(found) == 6
    assert all(any(name in message for _, _, message in found)
               for name in ["One_table", "Two_table", "main:First", "main:Second"])


def test_audit_item_rows_accepts_per_item_with_shared_evidence(tree):
    base = git(tree, "rev-parse", "HEAD")
    audit_commit(tree, "src/main/a.c", "int First(void) { return 1; }\n", "[sym] bodies")
    tip = audit_commit(tree, "config/symbols.us.main.txt", "One_table = 0x80012340;\n", "[sym] data")
    rows = audit_rows("| main:First | shared check | PASS |\n| One_table | shared check | PASS |")
    assert not ra.item_rows(tree, base, tip, "one obligation table row per edited function; each pool row", rows)


def test_audit_item_rows_requires_pending_pool_and_row_identity(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "docs/a.md", "prose\n", "[docs] pool")
    brief = "one row per pool row\n\n## Retry pool\n- main:First\n- main:Second\nAllowed exclusions: none\nRetry evidence: required\n"
    rows = audit_rows("| main:First | main:Second shares the check | PASS |")
    found = ra.item_rows(tree, base, tip, brief, rows)
    assert len(found) == 1 and "main:Second" in found[0][2]


def _rename_fixture(tree, extra=""):
    """A unit including include/rec.h, then one commit renaming Rec's member f10 -> count with the body's access (plus `extra`)."""
    (tree / "config").mkdir(exist_ok=True)
    (tree / "config/units.us.yaml").write_text("overlays: {compiler: overlays}\n")
    (tree / "config/compilers.yaml").write_text(
        "default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
        "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")
    git(tree, "add", "config")
    audit_commit(tree, "include/rec.h", "typedef struct Rec { int lead; int f10; } Rec;\n", "[docs] header")
    body = '#include "rec.h"\nint func_A(Rec *r) {\n    return r->%s%s;\n}\n'
    base = audit_commit(tree, "src/ovl/st05/title_intro_raid_scenes.c", body % ("f10", ""), "[st05] func_A")
    (tree / "include/rec.h").write_text("typedef struct Rec { int lead; int count; } Rec;\n")
    git(tree, "add", "include/rec.h")
    tip = audit_commit(tree, "src/ovl/st05/title_intro_raid_scenes.c", body % ("count", extra), "[sym] rec: name Rec count")
    return base, tip


def test_audit_item_rows_skips_a_proved_member_rename_with_a_header_row(tree):
    # m7-renameproof1 item 2: the body's only change is the proved rename of Rec.f10, and a row names the header: no row of its own.
    base, tip = _rename_fixture(tree)
    rows = audit_rows("| rec: Rec f10 -> count (include/rec.h) | make check | PASS |")
    brief = "one obligation table row per edited function"
    assert not ra.item_rows(tree, base, tip, brief, rows)
    # Without a row for the header, the body still needs its row.
    found = ra.item_rows(tree, base, tip, brief, audit_rows("| something else | make check | PASS |"))
    assert len(found) == 1 and "st05:func_A" in found[0][2]


def test_audit_item_rows_keeps_a_rename_with_another_body_change(tree):
    # The same rename plus another token change: not rename-only, so the body keeps its row although the header has one.
    base, tip = _rename_fixture(tree, " + 1")
    rows = audit_rows("| rec: Rec f10 -> count (include/rec.h) | make check | PASS |")
    found = ra.item_rows(tree, base, tip, "one obligation table row per edited function", rows)
    assert len(found) == 1 and "st05:func_A" in found[0][2]


def test_audit_item_rows_reports_an_unreadable_rename_provenance(tree, monkeypatch):
    # m7-filenames1fix1 (fail closed): a rename walk that raises ProvenanceError is an O12 finding, and the body keeps its row.
    import lint_accepted
    base, tip = _rename_fixture(tree)

    def broken(*args):
        raise lint_accepted.ProvenanceError("git name-status record with an unknown status 'Rbogus'")
    monkeypatch.setattr(ra, "rename_only_headers", broken)
    rows = audit_rows("| rec: Rec f10 -> count (include/rec.h) | make check | PASS |")
    found = ra.item_rows(tree, base, tip, "one obligation table row per edited function", rows)
    assert any(rule == "O12" and "rename provenance unreadable" in msg and "Rbogus" in msg for rule, _, msg in found), found
    assert any("missing individual obligation row for `st05:func_A`" in msg for _, _, msg in found), found


def _broken_walk_child(monkeypatch, how):
    """lint_accepted._run_git with one real child of the rename walk broken: `log`/`merge-base` run against the all-zero revision
    (git exits non-zero), `garbage` adds a malformed record to git log's output, `partial` drops its oldest record."""
    import re
    import lint_accepted
    real = lint_accepted._run_git
    monkeypatch.setattr(lint_accepted, "_ANCESTOR", {})

    def fake(*args):
        if args[0] == how:
            args = (args[0], *(re.sub(r"\b[0-9a-f]{40}\b", "0" * 40, a) for a in args[1:]))
        r = real(*args)
        if args[0] == "log" and how in ("garbage", "partial"):
            lines = r.stdout.split("\n")
            out = lines[:1] + ["garbage"] + lines[1:] if how == "garbage" else lines[:-2] + [""]
            r = subprocess.CompletedProcess(r.args, r.returncode, "\n".join(out), r.stderr)
        return r
    monkeypatch.setattr(lint_accepted, "_run_git", fake)


# m7-filenames1fix2 (review finding 1 of filenames1fix1): the walk's real git children, broken one at a time, end in the O12
# provenance finding through reportaudit (not in the ordinary "not rename-only" result), and the body keeps its own row.
@pytest.mark.parametrize("how, why", [("log", "exited"), ("merge-base", "exited"), ("garbage", "fields"),
                                      ("partial", "partial history")],
                         ids=["git-log-fails", "merge-base-fails", "malformed-record", "partial-history"])
def test_audit_item_rows_reports_a_broken_rename_walk_child(tree, monkeypatch, how, why):
    base, tip = _rename_fixture(tree)
    rows = audit_rows("| rec: Rec f10 -> count (include/rec.h) | make check | PASS |")
    brief = "one obligation table row per edited function"
    assert not ra.item_rows(tree, base, tip, brief, rows)          # control: the unbroken walk proves the rename
    _broken_walk_child(monkeypatch, how)
    found = ra.item_rows(tree, base, tip, brief, rows)
    assert any(rule == "O12" and "rename provenance unreadable" in msg and why in msg for rule, _, msg in found), found
    assert any("missing individual obligation row for `st05:func_A`" in msg for _, _, msg in found), found


def variant_fixture(tree, *, prerequisite=False, count=1, figure=True, whitespace=False):
    source = "typedef unsigned char u8;\nextern u8 Pool[];\nint Actor_test(void) {\n    return Pool[0];\n}\n"
    base = audit_commit(tree, "src/main/a.c", source, "[tools] synthetic base")
    diff = "--- BASE/src/main/a.c\n+++ form/src/main/a.c\n@@ -4 +4 @@\n-    return Pool[0];\n+    return ((RoomSlot *)Pool)[0].flags;\n"
    appendix = f"BASE `{base}`\n\n## Actor_test\n\n### typed-slot\n\n"
    if figure:
        appendix += "Linked figure: 2/100, 20/24 B.\n\n"
    if prerequisite:
        appendix += "Prerequisite: `room-slot`\n\n"
    appendix += f"```diff\n{diff}```\n"
    if prerequisite:
        appendix += "\n## Prerequisite edits\n\n**`room-slot`**\n\n```diff\n--- BASE/src/main/a.c\n+++ room-slot/src/main/a.c\n@@ -1 +1,2 @@\n typedef unsigned char u8;\n+typedef struct { u8 flags; u8 kind; } RoomSlot;\n```\n"
    if whitespace:
        appendix += "Trailing spaces here.  \n"
    audit_commit(tree, "docs/hard/hard-m7-case-variants.md", appendix, "[docs] forms")
    tip = audit_commit(tree, "docs/hard/hard-m7-case.md",
                       f"| Function | BASE | Cause | Variants |\n|---|---|---|---|\n| `Actor_test` | 0/0 | synthetic | {count} measured |\n", "[docs] log")
    return base, tip


def test_audit_variants_rejects_rooms_slot_without_definition(tree):
    base, tip = variant_fixture(tree)
    found, _ = ra.variants(tree, base, tip, "", ["docs/hard/hard-m7-case-variants.md"])
    assert any(rule == "H4" and "RoomSlot" in message for rule, _, message in found)


def test_audit_variants_accepts_shared_prerequisite(tree):
    base, tip = variant_fixture(tree, prerequisite=True)
    assert ra.variants(tree, base, tip, "", ["docs/hard/hard-m7-case-variants.md"]) == ([], [])


@pytest.mark.parametrize("citation", ["hard-m7-case.md", "hard-m7-case-variants.md"])
def test_audit_variants_ignores_unchanged_legacy_citation(tree, citation):
    appendix = "docs/hard/hard-m7-case-variants.md"
    audit_commit(tree, appendix, "Legacy appendix without candidate sections.\n", "[docs] legacy")
    base = audit_commit(tree, "docs/hard/hard-m7-case.md", f"See {appendix}\n", "[docs] legacy log")
    tip = audit_commit(tree, "docs/a.md", "Unrelated update.\n", "[docs] tip")
    report = f"See docs/hard/{citation}"
    assert ra.variants(tree, base, tip, report, ["docs/a.md"]) == ([], [])
    text = f"Review range: {base}..{tip}\n{report}\nTested: {tip}\nSTATUS: DONE\n"
    assert not rp.lint_text(text, None, tree, revision=tip)


@pytest.mark.parametrize("changed", [
    ["docs/hard/hard-m7-case.md"],
    ["docs/hard/hard-m7-case-variants.md"],
    ["docs/hard/hard-m7-case.md", "docs/hard/hard-m7-case-variants.md"],
])
def test_audit_variants_keeps_changed_log_and_appendix_in_scope(tree, changed):
    _, base = variant_fixture(tree)
    log = "docs/hard/hard-m7-case.md"
    appendix = "docs/hard/hard-m7-case-variants.md"
    for path in changed:
        addition = "See hard-m7-case-variants.md\n" if path == log else "\nUpdated appendix.\n"
        audit_commit(tree, path, (tree / path).read_text() + addition, "[docs] update evidence")
    tip = git(tree, "rev-parse", "HEAD")
    assert set(git(tree, "diff", "--name-only", base, tip).splitlines()) == set(changed)
    found, _ = ra.variants(tree, base, tip, "", changed)
    if appendix in changed:
        assert any(rule == "H4" and "RoomSlot" in message for rule, _, message in found)
    else:
        assert not any(rule in {"H3", "H4"} for rule, _, _ in found)
        text = f"Review range: {base}..{tip}\nTested: {tip}\nSTATUS: DONE\n"
        assert not any(rule in {"H3", "H4"} for rule, _, _ in rp.lint_text(text, None, tree, revision=tip))


@pytest.mark.parametrize("cell, heading, expected", [
    ("Evidence", "Retry dispositions", True),
    ("Exclusion", "Retry dispositions", False),
    ("Evidence", "Other section", False),
])
def test_audit_variants_selects_unchanged_appendix_only_in_retry_evidence(tree, cell, heading, expected):
    _, base = variant_fixture(tree)
    tip = audit_commit(tree, "docs/a.md", "prose\n", "[docs] tip")
    appendix = "docs/hard/hard-m7-case-variants.md"
    evidence = appendix if cell == "Evidence" else ""
    exclusion = appendix if cell == "Exclusion" else ""
    report = (f"## {heading}\n\n| Function | Disposition | Exclusion | Evidence |\n"
              f"|---|---|---|---|\n| main:Actor_test | FUNCTIONAL | {exclusion} | {evidence} |\n")
    found, _ = ra.variants(tree, base, tip, report, ["docs/a.md"])
    assert bool(found) == expected
    if expected:
        assert any(rule == "H4" and "RoomSlot" in message for rule, _, message in found)


def test_audit_variants_rejects_missing_forms_figures_and_committed_whitespace(tree):
    base, tip = variant_fixture(tree, prerequisite=True, count=2, figure=False, whitespace=True)
    found, _ = ra.variants(tree, base, tip, "", ["docs/hard/hard-m7-case-variants.md"])
    assert {rule for rule, _, _ in found} == {"H3", "H5"}
    assert not git(tree, "diff", "--check")  # plain working-tree check misses it


def test_audit_variants_accepts_explicit_reduced_count(tree):
    base, tip = variant_fixture(tree, prerequisite=True, count=2)
    found, _ = ra.variants(tree, base, tip, "Variant count: Actor_test = 1 (reduced from 2; form second carried: source lost)",
                           ["docs/hard/hard-m7-case-variants.md"])
    assert not found


@pytest.mark.parametrize("replacement", ["((RoomSlot *)Pool)[0].missing", "Unretained_global"])
def test_audit_variants_rejects_unresolved_field_or_global(tree, replacement):
    base, tip = variant_fixture(tree, prerequisite=True)
    p = tree / "docs/hard/hard-m7-case-variants.md"
    text = p.read_text().replace("((RoomSlot *)Pool)[0].flags", replacement)
    tip = audit_commit(tree, str(p.relative_to(tree)), text, "[docs] broken prerequisite use")
    found, _ = ra.variants(tree, base, tip, "", [str(p.relative_to(tree))])
    assert any(rule == "H4" and ("missing" in message or "Unretained_global" in message) for rule, _, message in found)


def test_audit_per_commit_keeps_isolated_clause_before_combined_statement(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = audit_commit(tree, "src/main/a.c", "int One;\n", "[sym] one")
    tip = audit_commit(tree, "src/main/b.c", "int Two;\n", "[sym] two")
    lines = [f"Per-commit make check: {first} checked alone (byte-identical). {tip} checked together on the combined tree (byte-identical)."]
    found = ra.per_commit(tree, base, tip, lines, "make check per commit")
    assert len(found) == 1 and tip in found[0][2]


def test_audit_pre_rename_optional_namepreflight_does_not_waive_fakematch(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "src/main/a.c", "int Name;\n", "[sym] rename")
    brief = "Check before you rename: tools/fakematch.py before the rename commit (tools/namepreflight.py where it fits)."
    found = ra.pre_rename(tree, base, tip, [], brief)
    assert len(found) == 1 and "fakematch" in found[0][2]


def test_audit_legacy_base_and_tested_activates_individual_obligations(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "src/main/a.c", "int Named(void) { return 0; }\n", "[sym] rename")
    text = f"BASE = `{base}`\n## Obligation table\n| Obligation | Evidence | Result |\n|---|---|---|\n| Edited bodies | shared | PASS |\nTested: {tip} (make check)\nSTATUS: DONE\n"
    assert ra.legacy_bounds(tree, text, tip) == (base, tip)
    found = rp.lint_text(text, "one row per edited function", tree, revision=tip)
    assert any(rule == "O12" and "main:Named" in message for rule, _, message in found)


def test_audit_context_reads_committed_headers_and_ignores_inactive_includes(tree):
    audit_commit(tree, "include/layout.h", "typedef struct { int flags; } RoomSlot;\n", "[tools] header")
    base = audit_commit(tree, "src/main/a.c", '#include "layout.h"\n#ifdef VERSION_PC\n#include <nonexistent.h>\n#endif\nRoomSlot slot;\nint Read(void) { return slot.flags; }\n', "[tools] source")
    (tree / "include/layout.h").write_text("not valid C\n")
    code, errors = ra.Context(tree, base).compile("src/main/a.c", {})
    assert code == 0, errors


def test_audit_context_reads_each_path_once_including_failures(monkeypatch):
    # Carried row 197: a failed lookup is cached per (rev, path) and raises the same text again.
    calls = []
    def fake_git(tree, *args):
        calls.append(args)
        if args[-1].endswith(":missing.h"):
            raise ValueError("git show rev:missing.h: fatal: path does not exist")
        return "int x;\n"
    monkeypatch.setattr(ra, "git", fake_git)
    one, two = ra.Context("tree", "aaaa111"), ra.Context("tree", "bbbb222")
    errors = []
    for _ in range(3):
        assert one.read("present.h") == "int x;\n"
        with pytest.raises(ValueError) as caught:
            one.read("missing.h")
        errors.append(str(caught.value))
    assert errors == [errors[0]] * 3 and "missing.h" in errors[0]
    assert calls == [("show", "aaaa111:present.h"), ("show", "aaaa111:missing.h")]
    # Another revision's Context shares nothing: no stale hit across revisions.
    assert two.read("present.h") == "int x;\n"
    with pytest.raises(ValueError):
        two.read("missing.h")
    assert calls[2:] == [("show", "bbbb222:present.h"), ("show", "bbbb222:missing.h")]


def test_audit_pre_rename_range_start_is_not_run_revision(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "src/main/a.c", "int New_name;\n", "[sym] rename")
    brief = "Pre-rename checks: fakematch"
    for line in [f"fakematch --range {base} --head {tip}: 0 findings",
                 f"fakematch --range {base} HEAD: 0 findings",
                 f"fakematch range {base}..{tip} at {tip}: 0 findings"]:
        assert ra.pre_rename(tree, base, tip, [line], brief)
    assert not ra.pre_rename(tree, base, tip, [f"fakematch --range {base} --head {base}: 0 findings"], brief)


def test_audit_per_commit_requires_exit_or_bytes_and_binds_range_tip(tree):
    base = git(tree, "rev-parse", "HEAD")
    first = audit_commit(tree, "src/main/a.c", "int First;\n", "[sym] first")
    tip = audit_commit(tree, "src/main/b.c", "int Second;\n", "[sym] second")
    found = ra.per_commit(tree, base, tip, [f"make check {first}: clean", f"make check range {first}..{tip} at {tip}: exit 0",
                                         f"make check: byte-identical at {first}..{tip}",
                                         f"make check --head {first}..{tip}: exit 0"],
                          "make check per commit")
    assert len(found) == 1 and first in found[0][2]


@pytest.mark.parametrize("path", ["tools/maspsx", "tools/split_asm.py", "tools/extern_absolute.py", "tools/build_arc.py"])
def test_audit_per_commit_includes_assembler_build_inputs(tree, path):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, path, "synthetic\n", "[tools] build input")
    assert ra.per_commit(tree, base, tip, [], "make check before every commit")


def test_audit_item_rows_does_not_treat_control_macro_calls_as_definitions(tree):
    base = git(tree, "rev-parse", "HEAD")
    source = "#define FL_BIT(x) (1 << (x))\nint Named(int x) {\n    if (FL_BIT(x)) { x++; }\n    if (FL_BIT(x)) { x++; }\n    return x;\n}\n"
    tip = audit_commit(tree, "src/main/a.c", source, "[sym] data reader")
    found = ra.item_rows(tree, base, tip, "one obligation row per edited function", audit_rows("| Edited bodies | checks | PASS |"))
    assert any("main:Named" in message for _, _, message in found)
    assert not any("could not" in message or "FL_BIT" in message for _, _, message in found)


def test_audit_variants_ratio_inside_source_is_not_a_measurement(tree):
    base, tip = variant_fixture(tree, prerequisite=True, figure=False)
    path = "docs/hard/hard-m7-case-variants.md"
    text = (tree / path).read_text().replace("((RoomSlot *)Pool)[0].flags", "((RoomSlot *)Pool)[0].flags + 4 / 2")
    tip = audit_commit(tree, path, text, "[docs] ratio is C")
    found, _ = ra.variants(tree, base, tip, "", [path])
    assert any(rule == "H3" and "measured figure" in message for rule, _, message in found)


def test_audit_variants_reduced_count_must_name_the_actual_original(tree):
    base, tip = variant_fixture(tree, prerequisite=True, count=9)
    found, _ = ra.variants(tree, base, tip, "Variant count: Actor_test = 1 (reduced from 2; second carried)",
                           ["docs/hard/hard-m7-case-variants.md"])
    assert any(rule == "H3" and "original measured count" in message for rule, _, message in found)

BRIEF = """# Task m7-x
**Time box:** 4 h. Keep going.
Checks: `make check`, `make pc-check`, `git diff --check`, `.venv/bin/python tools/routelint.py --range BASE HEAD` (no finding left), `tools/branchclash.py` (CONFLICT -> revert).
Also: `.venv/bin/python -m pytest -q tests/test_release_check.py tests/test_pc_frame.py` on the final tree.
"""


def git(tree, *args, env=None):
    run_env = {**os.environ, **env} if env else None
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True, capture_output=True, text=True, env=run_env).stdout.strip()


@pytest.fixture
def tree(tmp_path):
    git(tmp_path, "init", "-q")
    (tmp_path / ".gitignore").write_text(".team/\nbuild/\n")
    (tmp_path / "a.txt").write_text("one\n")
    git(tmp_path, "add", "-A")
    git(tmp_path, "commit", "-qm", "base",
        env={"GIT_AUTHOR_DATE": "2026-01-01T00:00:00Z", "GIT_COMMITTER_DATE": "2026-01-01T00:00:00Z"})
    (tmp_path / "a.txt").write_text("two\n")
    git(tmp_path, "commit", "-qam", "[tools] the route",
        env={"GIT_AUTHOR_DATE": "2026-01-01T00:01:00Z", "GIT_COMMITTER_DATE": "2026-01-01T00:01:00Z"})
    (tmp_path / ".team").mkdir()
    (tmp_path / "brief.md").write_text(BRIEF)
    return tmp_path


def evidence(tree, run, rev, n=3, dirty=()):
    d = tree / "build/pc/release-check" / run
    d.mkdir(parents=True)
    (d / "results.json").write_text(json.dumps({"results": [{"id": str(i), "pass": True} for i in range(n)], "revision": rev, "dirty": list(dirty)}))


def report(tree, head, status="DONE", summary="- street 3 cleared by inputs, carded", checks=None, tested=True, times="Start 09:00, end 12:50.",
           empty_range=False):
    checks = checks if checks is not None else ("- make check: OK\n- make pc-check: OK\n- git diff --check: clean\n- routelint.py --range: 0 findings\n"
                                                "- branchclash.py: no conflict\n- pytest trio: 12 passed\n- release check 3/3 at the tip: "
                                                "build/pc/release-check/run-abc/results.json\n")
    # empty_range (m7-retrotool35): the report-only field `HEAD..HEAD (empty: report only)` a --pre-review run needs since [Y1] dropped
    # its no-commit exemption; written after the checks so the earlier lines keep their numbers
    text = f"# m7-x r1 report\n## Summary\n{summary}\n## Times\n{times}\n## Checks\n{checks}\n" \
        + (f"Review range: `{head}..{head}` (empty: report only)\n" if empty_range else "") + (f"Tested: {head} (make check)\n" if tested else "") \
        + (f"STATUS: {status}\n" if status else "")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(text)
    return p


def rules(found):
    return [f[0] for f in found]


def test_a_clean_report(tree, capsys):
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    p = report(tree, head)
    assert rp.lint(p, tree / "brief.md", tree) == []
    # the tree is found from the report; its PASS claims, with no recorded run kept, are printed unchecked (m7-retrotool4 r1)
    assert rp.main([str(p), "--brief", str(tree / "brief.md")]) == 0 and capsys.readouterr().out == (
        "reportlint: advisory: no finding is not proof; the reviewer and the gate decide\n"
        f"reportlint: unchecked [U1] {p}:7: 3 PASS claim(s) (line(s) 7, 8, 9) and the task retains no recorded runs "
        "(`tools/checksummary.py run`): unchecked, not a pass; run each check through "
        "`tools/checksummary.py run --task ID --check NAME -- COMMAND` and paste its `summary`\n"
        "reportlint: 1 claim note(s) unchecked (no finding, and no pass)\nreportlint: 0 findings\n")
    assert rp.lint(report(tree, head[:9]), tree / "brief.md", tree) == []          # a short sha that is HEAD


@pytest.mark.parametrize("pre_review", [False, True])
def test_range_label_warning_is_advisory(tree, capsys, pre_review):
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    span = git(tree, "rev-parse", "HEAD~1") + ".." + head
    p = report(tree, head, summary=f"Range: {span}")
    args = [str(p)] + (["--pre-review"] if pre_review else [])
    # the warning is advisory in both modes; --pre-review also has [Y1] (m7-retrotool35: a report that lists no commit is no longer
    # exempt, and a `Range:` line is not the field)
    assert rp.main(args) == (1 if pre_review else 0)
    out = capsys.readouterr().out
    assert "warning: line 3 uses `Range:`. Use `Review range: BASE..TIP`" in out
    assert ("[Y1] " in out and "lists no commit and has only a `Range:` line (line 3)" in out) is pre_review

    p = report(tree, head, summary=f"Range: {span}\nReview range: {span}")
    infos = []
    rp.lint_text(p.read_text(), None, tree, infos=infos)
    assert not any("uses `Range:`" in msg for msg in infos)


# [Y1] (m7-retrotool33; retro 2026-12-17 #2): --pre-review wants a `Review range:` field in a report that lists commits

Y1_SHA = "1a2b3c4d5e"


def y1(text):
    """The [Y1] findings of TEXT (the rule reads the report's lines only: no tree, no brief)."""
    found = rp.missing_range_field(rp.report_lines(text))
    assert all(rule == "Y1" for rule, _line, _message in found)
    return found


def y1_report(extra=""):
    return f"# m7-x r1 report\n## Summary\n- done\n{extra}## Commits\n- `{Y1_SHA}` [tools] a change\n\nTested: {Y1_SHA} (make check)\nSTATUS: DONE\n"


def test_y1_commits_without_a_review_range_field():
    found = y1(y1_report())
    assert len(found) == 1 and found[0][1] == 5, found
    assert "lists 1 commit line(s) (the first: `1a2b3c4d5e`)" in found[0][2] and "no `Review range:` line" in found[0][2]


@pytest.mark.parametrize("line,finding", [
    ("Review range: `aaaa111..bbbb222`\n", None),
    ("**Review range:** aaaa111..bbbb222\n", None),
    ("- Review range: `aaaa111..bbbb222`.\n", None),
    ("Review range: ..bbbb222\n", None),                     # an invalid field is [M1]'s finding (with a tree), never a second one here
    ("Review range:\n", None),
    ("Range: `aaaa111..bbbb222`\n", "only a `Range:` line (line 4)"),
    ("- **Range**: aaaa111..bbbb222\n", "only a `Range:` line (line 4)"),
    ("The review range is `aaaa111..bbbb222`.\n", "a range named in prose is not the field"),
    ("BASE aaaa111, tip bbbb222.\n", "no `Review range:` line"),
])
def test_y1_only_the_field_counts(line, finding):
    """One input changes per case: the line that names the range; the commit list stays."""
    found = y1(y1_report(line))
    if finding is None:
        assert found == []
    else:
        assert len(found) == 1 and finding in found[0][2] and found[0][1] == 6 and "lists 1 commit line(s)" in found[0][2], found


Y1_NO_COMMIT = ("# r\n## Summary\n- survey only, no commit; commit `1a2b3c4d5e` of lane3 was read\n{field}## Commits\n- none (the range holds no commit)\n"
                "## Checks\n- 20261217 rows, 1048576 B\n| 1048576 | bytes |\n- defaced\n```\n- `1a2b3c4d5e` pasted log outside a commit section\n```\n"
                "Tested: 1a2b3c4d5e (make check)\nSTATUS: DONE\n")


def test_y1_a_report_that_lists_no_commit_needs_the_field_too():
    """m7-retrotool35 (retro 2026-12-19 #2): the no-commit exemption is gone: a report-only or research report with no field is a
    finding that names the empty-range form; the filled form (reportfill's) or any valid field clears it."""
    text = Y1_NO_COMMIT.format(field="")
    assert rp.listed_commits(rp.report_lines(text)) == []
    found = y1(text)
    assert len(found) == 1 and found[0][1] == 1, found
    assert "lists no commit and has no `Review range:` line" in found[0][2] and "`Review range: `BASE..BASE` (empty: report only)`" in found[0][2]


@pytest.mark.parametrize("field", [
    "Review range: `1a2b3c4d5e..1a2b3c4d5e` (empty: report only)\n",     # the filled report-only form
    "Review range: 1a2b3c4d5e..1a2b3c4d5e (empty: report only)\n",       # no backticks
    "Review range: `aaaa111..bbbb222`\n",                                 # any field: [M1] judges its value with a tree
])
def test_y1_a_report_that_lists_no_commit_clears_with_a_field(field):
    assert y1(Y1_NO_COMMIT.format(field=field)) == []


def test_y1_a_report_that_lists_no_commit_with_only_a_range_line():
    found = y1(Y1_NO_COMMIT.format(field="Range: `1a2b3c4d5e..1a2b3c4d5e`\n"))
    assert len(found) == 1 and found[0][1] == 4 and "lists no commit and has only a `Range:` line (line 4)" in found[0][2], found


@pytest.mark.parametrize("value,want", [
    ("`1a2b3c4..1a2b3c4` (empty: report only)", True),
    ("1a2b3c4..1a2b3c4 (Empty: Report Only)", True),
    ("`1a2b3c4..1a2b3c4` ( empty : report only )", True),
    ("`1a2b3c4..1a2b3c4`", False),
    ("`1a2b3c4..1a2b3c4` (empty)", False),                 # the marker is the whole phrase, never a part of it
    ("`1a2b3c4..1a2b3c4` empty: report only", False),      # without its brackets
])
def test_empty_range_marker_forms(value, want):
    assert rp.empty_range_marked([f"Review range: {value}"]) is want
    assert rp.empty_range_marked([f"Range: {value}"]) is False          # only the field carries the marker


def test_y1_listed_commits_shapes():
    full = "0123456789" * 4
    lines = ["- `1a2b3c4d5e` subject", "* 1a2b3c4 subject", "1. **`1a2b3c4d5e`** subject", "| `1a2b3c4d5e` | subject |", f"- {full}: all digits, full length",
             "1a2b3c4 a bare line outside a commit section", "- see 1a2b3c4d5e mid-line", "- 1a2b3c4d5ez not a sha", "- 1234567 a size",
             "### Own commits (3)", "1a2b3c4 subject", "```", "2b3c4d5 pasted git log", "# 3c4d5e6 a comment in the fence, no heading", "```",
             "## Checks", "4d5e6f7 bare again"]
    assert rp.listed_commits(lines) == [(1, "1a2b3c4d5e"), (2, "1a2b3c4"), (3, "1a2b3c4d5e"), (4, "1a2b3c4d5e"), (5, full),
                                        (11, "1a2b3c4"), (13, "2b3c4d5")]


# m7-retrotool33fix1 (retrotool33 review P2): in a commit context any hex run is a sha: git abbreviates to letters only
# (`dddeacbbfb`, `ddfceecdee` are commits of this repository) and to digits only (`7172167518`).

Y1_ODD_SHAS = ["dddeacbbfb", "ddfceec", "7172167518", "4393313", "abcdefa" * 5 + "bcdef"]   # letters, digits; the last a full 40 of letters


def y1_odd_report(sha, extra=""):
    return f"# m7-x r1 report\n## Summary\n- done\n{extra}## Commits\n- `{sha}` [sym] a change\n\nTested: {sha} (make check)\nSTATUS: DONE\n"


@pytest.mark.parametrize("sha", Y1_ODD_SHAS)
def test_y1_letter_only_and_digit_only_shas_with_no_range_field(sha):
    found = y1(y1_odd_report(sha))
    assert len(found) == 1 and found[0][1] == 5, found
    assert f"lists 1 commit line(s) (the first: `{sha}`)" in found[0][2] and "no `Review range:` line" in found[0][2]


@pytest.mark.parametrize("sha", Y1_ODD_SHAS)
def test_y1_letter_only_and_digit_only_shas_with_only_a_range_line(sha):
    """The `Range:` line names no sha range here, so the commit list alone decides the finding."""
    found = y1(y1_odd_report(sha, "Range: the Step 0 merge to the tip\n"))
    assert len(found) == 1 and found[0][1] == 6, found
    assert f"lists 1 commit line(s) (the first: `{sha}`)" in found[0][2] and "only a `Range:` line (line 4)" in found[0][2]


@pytest.mark.parametrize("sha", Y1_ODD_SHAS)
def test_y1_letter_only_and_digit_only_shas_clear_with_a_valid_review_range(sha):
    assert y1(y1_odd_report(sha, f"Review range: `ddfceecdee..{sha}`\n")) == []
    assert rp.listed_commits(rp.report_lines(y1_odd_report(sha))) == [(5, sha)]


# Contract matrix (a): one case per input that decides whether a line lists a commit. Each case is a heading at line 1 and
# the body lines after it; `want` is the [(line, sha)] listed_commits must return.
@pytest.mark.parametrize("heading,body,want", [
    # context 1: under a commit heading every row shape, a bare line and a fenced line count, whatever the hex digits
    ("## Commits", ["- dddeacbbfb [sym] x"], [(2, "dddeacbbfb")]),                    # list item, letters, no backticks
    ("## Commits", ["- 7172167518 [sym] x"], [(2, "7172167518")]),                    # list item, digits, no backticks
    ("## Commits", ["1. **`ddfceec`** x"], [(2, "ddfceec")]),                         # numbered, bold, backticked
    ("## Commits", ["| `4393313` | [docs] x |"], [(2, "4393313")]),                   # table row, digits
    ("## Commits", ["ddfceecdee [tools] x"], [(2, "ddfceecdee")]),                    # bare line (git log --oneline)
    ("### Own commits (2)", ["```", "dddeacb x", "7172167 y", "```"], [(3, "dddeacb"), (4, "7172167")]),   # fenced paste
    ("## Commits", ["- none (the range holds no commit)"], []),                       # no sha at the start
    ("## Commits", ["- see dddeacbbfb mid-line"], []),                                # not at the start of the row
    ("## Commits", ["- dddeac too short"], []),                                       # 6 digits
    ("## Commits", ["- dddeacbbfbz not hex"], []),
    ("## Commits", ["- DDDEACBBFB upper case"], []),                                  # git prints lower case
    ("## Commits", ["## Checks", "dddeacbbfb bare after the next heading"], []),      # the section ends at a heading
    # context 2: elsewhere, backticks mark the run as a revision
    ("## Notes", ["- `dddeacbbfb` [sym] x"], [(2, "dddeacbbfb")]),
    ("## Notes", ["| `7172167518` | namepass | green |"], [(2, "7172167518")]),
    ("## Notes", ["* **`ddfceec`**: x"], [(2, "ddfceec")]),
    ("## Notes", ["- the fix is `dddeacbbfb`"], []),                                  # backticked, but mid-line prose
    ("## Notes", ["`dddeacbbfb` a bare line outside a commit section"], []),          # no row marker
    ("## Notes", ["```", "- `dddeacbbfb` pasted outside a commit section", "```"], []),
    ("## Notes", ["Range: `dddeacbbfb..ddfceecdee`"], []),                            # a `Range:` line lists no commit (m7-p3sweep5)
    ("## Notes", ["Range: 7172167518..4393313"], []),
    ("## Notes", ["- **Range**: `7172167518..4393313`"], []),
    ("## Commits", ["Range: `dddeacbbfb..ddfceecdee`"], []),                          # nor under a commit heading
    ("## Notes", ["Range: `mml1-1.0..HEAD`"], []),                                    # names, no shas
    ("## Notes", ["Range: `dddeacbbfb`"], []),                                        # one revision is no range
    ("## Notes", ["Range: the Step 0 merge to the tip"], []),
    ("## Notes", ["The range dddeacbbfb..ddfceecdee was reviewed."], []),             # prose, no label
    # context 3: elsewhere without backticks only a mixed run or a full 40 is taken for a sha
    ("## Notes", ["- 1a2b3c4 [sym] x"], [(2, "1a2b3c4")]),
    ("## Notes", ["- " + "0123456789" * 4 + " x"], [(2, "0123456789" * 4)]),
    ("## Notes", ["- " + "abcdefabcd" * 4 + " x"], [(2, "abcdefabcd" * 4)]),
    ("## Notes", ["- defaced the old row"], []),                                      # a word
    ("## Notes", ["- 20261217 rows"], []),                                            # a date
    ("## Notes", ["| 1048576 | bytes |"], []),                                        # a size
    ("## Notes", ["| 80110850 | `st05:func_8012D518` |"], []),                        # an address
])
def test_y1_listed_commits_contract_matrix(heading, body, want):
    assert rp.listed_commits([heading, *body]) == want


@pytest.mark.parametrize("value", ["`dddeacbbfb..ddfceecdee`", "7172167518..4393313", "`1a2b3c4d5e..2b3c4d5e6f`"])
def test_y1_a_sha_range_on_a_range_line_alone_lists_no_commit(value):
    """A report whose only commit mention is `Range: A..B` lists no commit: no [Y1]; the advisory `Range:` warning is its
    whole answer (m7-p3sweep5, test_range_label_warning_is_advisory). The same line beside a commit list: the list decides."""
    text = f"# r\n## Summary\n- done\nRange: {value}\nTested: ddfceecdee (make check)\nSTATUS: DONE\n"
    assert rp.listed_commits(rp.report_lines(text)) == [] and y1(text.replace("Range:", "Review range:")) == []
    found = y1(text)                    # m7-retrotool35: no commit listed, but no field either: the no-commit finding
    assert len(found) == 1 and found[0][1] == 4 and "lists no commit and has only a `Range:` line (line 4)" in found[0][2], found
    found = y1(text.replace("Tested:", "## Commits\n- dddeacbbfb [sym] x\n\nTested:"))
    assert len(found) == 1 and found[0][1] == 6 and "(the first: `dddeacbbfb`)" in found[0][2] and "only a `Range:` line (line 4)" in found[0][2]


def test_y1_pre_review_exit_and_ack(tree, capsys):
    """The whole path: --pre-review fails on [Y1] with its how-to-clear line; the field or an ack of its own clears it; without
    --pre-review the same report has no [Y1]."""
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", head)
    listed = f"- street 3 cleared by inputs, carded\n- `{head}` the commit"
    p = report(tree, head, summary=listed)
    assert rp.main([str(p), "--pre-review"]) == 1
    out = capsys.readouterr().out
    assert f"reportlint: [Y1] {p}:4: the report lists 1 commit line(s)" in out
    assert f"reportlint: how to clear [Y1]: {rp.HOW_TO_CLEAR['Y1']}" in out
    assert "reportlint: pre-review: 1 not accounted for (0 accounted)" in out
    assert rp.main([str(p)]) == 0 and "[Y1]" not in capsys.readouterr().out
    p = report(tree, head, summary=listed + f"\nRange: {base}..{head}")
    assert rp.main([str(p), "--pre-review"]) == 1
    assert "only a `Range:` line (line 5)" in capsys.readouterr().out
    p = report(tree, head, summary=listed + "\n- reportlint ack [Y1] `the report lists 1 commit line(s)`: the listed commit belongs to another task")
    assert rp.main([str(p), "--pre-review"]) == 0
    assert "reportlint: pre-review: 0 not accounted for (1 accounted)" in capsys.readouterr().out
    p = report(tree, head, summary=listed + f"\nReview range: `{base}..{head}`")
    rp.main([str(p), "--pre-review"])
    assert "[Y1]" not in capsys.readouterr().out


def test_y1_m1_report_only_range_with_a_tree(tree, capsys):
    """m7-retrotool35: the whole --pre-review path on a report that lists no commit. No field: [Y1]. `HEAD..HEAD` marked
    `(empty: report only)`: neither [Y1] nor [M1]. The same range unmarked: [M1] (one revision). The marker on a range that holds a
    commit, or on a BASE past TIP: [M1] (the marker claims one revision)."""
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", head)

    def run(field):
        p = report(tree, head, summary="- survey only, no commit" + (f"\n{field}" if field else ""))
        rp.main([str(p), "--pre-review"])
        out = capsys.readouterr().out
        return [r for r in ("Y1", "M1") if f"[{r}] " in out], out

    assert run(None)[0] == ["Y1"]
    assert run(f"Review range: `{head}..{head}` (empty: report only)")[0] == []
    found, out = run(f"Review range: `{head}..{head}`")
    assert found == ["M1"] and "is one revision (BASE is TIP)" in out and "(empty: report only)" in out, out
    found, out = run(f"Review range: `{base}..{head}` (empty: report only)")
    assert found == ["M1"] and "is marked `(empty: report only)` but" in out and "commits 1" in out, out
    found, out = run(f"Review range: `{head}..{base}` (empty: report only)")
    assert found == ["M1"] and "is marked `(empty: report only)` but" in out, out


def test_h13_a_report_only_range_needs_no_tip_gate(tree, capsys):
    """m7-retrotool35: [H13]'s "no tip gate cited" GAP is for a range that holds commits. A report-only field (the marker, one
    revision: the same text, or a short and a full sha of one commit) needs no tip gate; the same range unmarked, or the marker on
    two revisions, still has the GAP (and [M1] judges the marker)."""
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", head)

    def h13(field):
        p = report(tree, head, summary=f"- survey only, no commit\n{field}")
        rp.main([str(p), "--pre-review"])
        out = capsys.readouterr().out
        return "[H13] " in out and "cites no tip gate job" in out

    assert not h13(f"Review range: `{head}..{head}` (empty: report only)")
    assert not h13(f"Review range: `{head[:10]}..{head}` (empty: report only)")      # one commit, two spellings (resolved in the tree)
    assert h13(f"Review range: `{head}..{head}`")                                    # no marker: not declared report only
    assert h13(f"Review range: `{base}..{head}` (empty: report only)")               # the marker on two revisions
    assert h13(f"Review range: `{head}..nosuchref` (empty: report only)")            # an end that does not resolve: never a pass


@pytest.mark.parametrize("tok,tree_needed,want", [
    ("aaaa111..aaaa111", False, True),       # the same text: one revision without a tree
    ("aaaa111..bbbb222", False, False),      # two texts and no tree to resolve them: not report only
])
def test_report_only_range_without_a_tree(tok, tree_needed, want):
    lines = [f"Review range: `{tok}` (empty: report only)"]
    assert rp.report_only_range(lines, None, tok) is want
    assert rp.report_only_range([f"Review range: `{tok}`"], None, tok) is False      # no marker: never


def test_status_and_tested_revision(tree):
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", head)
    assert rules(rp.lint(report(tree, head, status=None), None, tree)) == ["S1"]
    assert rules(rp.lint(report(tree, head, tested=False), None, tree)) == ["T1"]
    f = rp.lint(report(tree, "1234567"), None, tree)
    assert rules(f) == ["T1"] and "names no commit" in f[0][2]
    f = _head_lint(report(tree, base, checks="- make check: OK\n"), None, tree)
    assert rules(f) == ["T1"] and "is not the tree's HEAD" in f[0][2] and "1 commit(s) follow it" in f[0][2] and "[tools] the route" in f[0][2]


def test_release_evidence_must_be_of_the_tested_revision_clean_and_counted(tree):
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    evidence(tree, "run-abc", base)                                               # run before the last commit
    f = rp.lint(report(tree, head), None, tree)
    assert rules(f) == ["R1"] and f"records revision {base[:9]}, not the tested {head[:9]} (1 file(s) differ: a.txt)" in f[0][2]
    evidence(tree, "run-dirty", head, dirty=["config/release_milestones.yaml"])
    f = rp.lint(report(tree, head, checks="- release check 3/3: build/pc/release-check/run-dirty/results.json\n"), None, tree)
    assert rules(f) == ["R1"] and "uncommitted changes (config/release_milestones.yaml)" in f[0][2]
    evidence(tree, "run-count", head, n=212)
    f = rp.lint(report(tree, head, checks="- release check 213/213 PASS at the tip (build/pc/release-check/run-count)\n"), None, tree)
    assert rules(f) == ["R1"] and "says 213/213" in f[0][2] and "holds 212 results" in f[0][2]
    f = rp.lint(report(tree, head, checks="- release check 3/3 PASS\n"), None, tree)
    assert rules(f) == ["R1"] and "no `.../release-check/<run>/results.json` is cited" in f[0][2]
    f = rp.lint(report(tree, head, checks="- release check 3/3: build/pc/release-check/run-gone/results.json\n"), None, tree)
    assert rules(f) == ["R1"] and "is not there" in f[0][2]


def test_checks_the_brief_names(tree):
    head = git(tree, "rev-parse", "HEAD")
    assert [c for c, _ in rp.brief_checks(BRIEF)] == ["make check", "make pc-check", "git diff --check", ".venv/bin/python tools/routelint.py --range BASE HEAD",
                                                      "tools/branchclash.py", ".venv/bin/python -m pytest -q tests/test_release_check.py tests/test_pc_frame.py"]
    f = rp.lint(report(tree, head, checks="- make check: OK\n- git diff --check: clean\n- pytest: 12 passed\n"), tree / "brief.md", tree)
    assert rules(f) == ["C1", "C1", "C1"] and [x[2].split("`")[1] for x in f] == ["make pc-check", ".venv/bin/python tools/routelint.py --range BASE HEAD",
                                                                                 "tools/branchclash.py"]


def test_d1_not_done_as_written_and_superseded(tree):
    """m7-reportcarry1: the m7-namepass32fix1 report's line; the step was replaced, not left open."""
    head = git(tree, "rev-parse", "HEAD")
    line = ("Not done as written: the old report's lines 190 and 215 were not edited, because the file is in `~/MML1/.team` and the "
            "brief forbids touching that tree. They are superseded below.")
    d1 = lambda x: [f for f in rp.lint(report(tree, head, summary=x), None, tree) if f[0] == "D1"]  # noqa: E731
    assert d1(line) == []
    assert len(d1("Not done as written: street 3 is still open.")) == 1
    assert len(d1(line + " Street 3 not cleared.")) == 1
    assert len(d1("Not done: the old report's lines. They are superseded below.")) == 1


def test_done_with_an_undone_item_and_the_time_box(tree):
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    f = rp.lint(report(tree, head, summary="- both cars destroyed\n- **Street 3 not cleared** (flag 0x68 unset)", times="11:38 to 13:57"), tree / "brief.md", tree)
    assert rules(f) == ["D1"] and f[0][1] == 4 and "Street 3 not cleared" in f[0][2] and "2.3 h of the brief's 4 h time box were used" in f[0][2]
    f = rp.lint(report(tree, head, summary="- item 2: no attempt was made"), None, tree)
    assert rules(f) == ["D1"] and "time box" not in f[0][2]
    assert rp.lint(report(tree, head, status="BLOCKED", summary="- street 3 not cleared"), tree / "brief.md", tree) == []      # said honestly
    assert rp.lint(report(tree, head, summary="- cleared; nothing was forged", times="09:00-12:55"), tree / "brief.md", tree) == []


def test_usage(tree, tmp_path, capsys):
    assert rp.main([str(tree / "nope.md")]) == 2
    lone = tmp_path.parent / "lone-report.md"
    lone.write_text("STATUS: DONE\n")
    assert rp.main([str(lone)]) in (1, 2)                                         # no tree of its own: an error unless a parent is a repository
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, status=None)
    assert rp.main([str(p), "--tree", str(tree)]) == 1 and "[S1]" in capsys.readouterr().out


def test_release_check_lists_uncommitted_tracked_files(tree, monkeypatch):
    import release_check as rc
    monkeypatch.setattr(rc, "ROOT", tree)
    monkeypatch.delenv("MML_RELEASE_REVISION", raising=False)
    assert rc.dirty() == []
    (tree / "a.txt").write_text("three\n")
    (tree / "new.txt").write_text("untracked files do not count\n")
    assert rc.dirty() == ["a.txt"]
    monkeypatch.setenv("MML_RELEASE_REVISION", "a" * 40)
    assert rc.dirty() is None                                                     # a packed run: this tree cannot say


def probe(tree, rows, end="end pass=30000 hp=64 buster_attack=3\n"):
    d = tree / "build/pc/fight"
    d.mkdir(parents=True, exist_ok=True)
    (d / "probe.log").write_text("jev 1 mode=replay backend=pc\n" + "".join(
        f"S pass={p} " + " ".join(f"{k}={v}" for k, v in kv.items()) + "\n" for p, kv in rows) + end)


def test_v1_report_figures_against_the_named_probe_log(tree):
    head = git(tree, "rev-parse", "HEAD")
    # segroute100's review: the door card has attack 5 / part0 6, the fight script's menu inputs leave attack 3 / part0 14 / part1 11
    probe(tree, [(4940, dict(hp=112, buster_attack=5, part0=6)), (5540, dict(hp=112, buster_attack=3, part0=14)),
                 (9600, dict(hp=112, buster_attack=3, part0=14, part1=11)), (19164, dict(hp=64, buster_attack=3, part0=14, part1=11))])
    ok = "- make check: OK\n- Evidence: build/pc/fight/probe.log passes 9600-19164: buster_attack=3 part0=14 part1=11 hits=1 hp@end=64\n"
    assert "V1" not in rules(rp.lint(report(tree, head, checks=ok), None, tree))
    bad = "- make check: OK\n- Evidence: build/pc/fight/probe.log passes 9600-19164: buster_attack=5 part0=6\n"
    found = [f for f in rp.lint(report(tree, head, checks=bad), None, tree) if f[0] == "V1"]
    assert [x for _, _, x in found] == [rp.v1_fix("`buster_attack=5`: build/pc/fight/probe.log has buster_attack=3 in passes 9600-19164"),
                                        rp.v1_fix("`part0=6`: build/pc/fight/probe.log has part0=14 in passes 9600-19164")]
    assert found[0][2].endswith(": change the claim to what the log records, or cite the log that holds it")    # m7-reportfill1
    gone = "- Evidence: build/pc/nope/probe.log: hits=0\n"
    assert "is not there" in [f for f in rp.lint(report(tree, head, checks=gone), None, tree) if f[0] == "V1"][0][2]
    pointer = "- Evidence: build/pc/nope/probe.log (the walk)\n"
    assert "V1" in rules(rp.lint(report(tree, head, checks=pointer), None, tree))
    assert "V1" not in rules(rp.lint(report(tree, head, checks=pointer.replace("Evidence:", "Note:")), None, tree))


def test_t2_and_v1_over_the_whole_review_range(tree):
    base = git(tree, "rev-parse", "HEAD")
    probe(tree, [(9600, dict(hp=112)), (9772, dict(hp=64)), (19336, dict(hp=16)), (19486, dict(hp=64))])
    (tree / "docs").mkdir()
    # segroute102's review: the doc said phase 1's only hit was 19336; the retained log has two (9772 and 19336)
    (tree / "docs/route.md").write_text("Phase 1's only hit at 19336.\nEvidence: build/pc/fight/probe.log passes 9600-19400: hits=1 hp@19336=16\n")
    git(tree, "add", "docs/route.md")
    git(tree, "commit", "-qm", "[docs] route")
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n")
    found = [f for f in _head_lint(p, None, tree) if f[0] in ("V1", "T2")]
    assert [(r, x) for r, _, x in found] == [("V1", rp.v1_fix("docs/route.md:2: `hits=1`: build/pc/fight/probe.log has 2 hits in passes 9600-19400"))]
    (tree / "docs/route.md").write_text("Evidence: build/pc/fight/probe.log passes 9600-19400: hits=2\n")   # uncommitted: HEAD's text is read
    assert [f[0] for f in _head_lint(p, None, tree) if f[0] == "V1"] == ["V1"]
    git(tree, "commit", "-qam", "[docs] two hits")
    found = [f for f in _head_lint(p, None, tree) if f[0] in ("V1", "T2")]
    assert [r for r, _, _ in found] == ["T2"] and f"the review range ends at {head}" in found[0][2]


def test_n1_a_summary_count_that_its_table_does_not_hold(tree):
    """m7-retrolint3: tools/tablesum.py runs as [N1] over the report (tests/test_tablesum.py has the forms)."""
    head = git(tree, "rev-parse", "HEAD")
    rep = tree / ".team" / "r.md"
    body = ("# r\n\n## Summary\n\n- 3 functions promoted.\n\n## Units\n\n| unit | functions |\n|---|---|\n| st00 | 1 |\n| st01 | 1 |\n"
            "| **total** | **{n}** |\n\nTested: {head} (make check)\n\nSTATUS: DONE\n")
    rep.write_text(body.format(n=3, head=head))
    assert [f[0] for f in rp.lint(rep, tree=tree)] == ["N1"]
    rep.write_text(body.format(n=2, head=head))
    assert rp.lint(rep, tree=tree) == []


POOL = """## Retry pool
Allowed exclusions: section-conflict
- main:DrawClip
- st03:DrawMarker
- st03:DrawShadow
- st04:DrawMarker
"""

DISPOSITIONS = """## Retry dispositions
| Function | Disposition | Exclusion |
|---|---|---|
| main:DrawClip | MATCHING | |
| `st03:DrawMarker`, `st04:DrawMarker` | FUNCTIONAL | |
| st03:DrawShadow | excluded | section-conflict |
"""


def pool_findings(tree, report_text=DISPOSITIONS, brief_text=POOL, status="DONE", with_brief=True):
    path = tree / ".team/pool-report.md"
    path.write_text(f"# Retry report\nTested: {git(tree, 'rev-parse', 'HEAD')}\n\n{report_text}\nSTATUS: {status}\n")
    brief = tree / "brief.md"
    brief.write_text(brief_text)
    return [message for rule, _, message in rp.lint(path, brief if with_brief else None, tree) if rule == "P1"]


def test_retry_pool_expands_a_family_row(tree):
    assert pool_findings(tree) == []


def test_retry_pool_accepts_prose_and_ignores_fenced_examples(tree):
    brief = POOL.replace(
        "- st03:DrawMarker",
        "The stage copies share a disposition.\n"
        "```markdown\n## Retry pool\n- st99:Example\n```\n"
        "- st03:DrawMarker",
    )
    rows = DISPOSITIONS.replace(
        "| Function", "The table covers both units.\n\n| Function",
    )
    rows += "Notes: st03:DrawShadow has a section conflict.\n~~~markdown\n## Retry dispositions\n~~~\n"
    assert pool_findings(tree, rows, brief) == []


def test_retry_pool_still_rejects_malformed_list_items(tree):
    brief = POOL.replace("- st03:DrawMarker", "- misplaced prose")
    assert pool_findings(tree, brief_text=brief) == [
        "brief line 4: expected a unique '- unit:function' pool entry",
    ]


def test_retry_pool_exclusion_covers_only_the_named_function_in_an_overlay(tree):
    rows = DISPOSITIONS.replace("`st03:DrawMarker`, ", "")
    assert pool_findings(tree, rows) == ["st03:DrawMarker: missing disposition"]
    rows = DISPOSITIONS.replace("section-conflict", "file-conflict")
    assert pool_findings(tree, rows) == ["st03:DrawShadow: exclusion 'file-conflict' is not allowed by the brief"]


@pytest.mark.parametrize("tier", ["MATCHING", "FAKEMATCH"])
def test_retry_pool_rejects_an_off_list_promotion(tree, tier):
    rows = DISPOSITIONS + f"| st05:DrawMarker | {tier} | |\n"
    assert pool_findings(tree, rows) == ["st05:DrawMarker: promotion outside the declared pool"]


def test_retry_pool_reports_a_missing_disposition(tree):
    rows = DISPOSITIONS.replace("| main:DrawClip | MATCHING | |\n", "")
    assert pool_findings(tree, rows) == ["main:DrawClip: missing disposition"]


def test_retry_pool_rejects_duplicate_family_members(tree):
    rows = DISPOSITIONS + "| st04:DrawMarker | FUNCTIONAL | |\n"
    assert pool_findings(tree, rows) == ["st04:DrawMarker: duplicate disposition"]


def test_retry_pool_rejects_a_file_as_a_disposition(tree):
    rows = DISPOSITIONS.replace("st03:DrawShadow", "src/ovl/st03/draw.c")
    assert any("use unit:function IDs" in finding for finding in pool_findings(tree, rows))


def test_retry_pool_requires_both_sections_at_closure(tree):
    assert pool_findings(tree, "") == ["missing Retry dispositions table for the pool declared in the brief"]
    assert pool_findings(tree, with_brief=False) == ["Retry dispositions require --brief with a Retry pool section"]
    assert pool_findings(tree, "", status="BLOCKED") == []
    assert pool_findings(tree, "", brief_text="# Unscoped brief") == []


def test_retry_pool_rejects_an_exclusion_if_the_brief_allows_none(tree):
    brief = POOL.replace("section-conflict", "none")
    assert pool_findings(tree, brief_text=brief) == [
        "st03:DrawShadow: exclusion 'section-conflict' is not allowed by the brief",
    ]


MALFORMED = {"null": b"null", "a list": b"[]", "empty results": None, "results not a list": None, "a row not an object": None,
             "no revision": None, "dirty not a list": None, "empty file": b"", "not UTF-8": b"\xff\xfe{}", "not JSON": b"{results"}


@pytest.mark.parametrize("kind", MALFORMED)
def test_a_malformed_or_empty_release_run_is_a_finding_never_a_pass_or_a_crash(tree, kind):
    # m7-retrolint4fix2 review, finding 1: `"results": []` with the tested sha passed, JSON null raised AttributeError
    head = git(tree, "rev-parse", "HEAD")
    good = {"results": [{"id": "a", "pass": True}], "revision": head, "dirty": None}             # null: a packed run
    d = tree / "build/pc/release-check/run-abc"
    d.mkdir(parents=True)
    (d / "results.json").write_text(json.dumps(good))
    rep = report(tree, head, checks="- release check 1/1: build/pc/release-check/run-abc/results.json\n")
    assert rp.lint(rep, None, tree) == []                                                         # the baseline
    shape = {"empty results": {**good, "results": []}, "results not a list": {**good, "results": {"a": 1}},
             "a row not an object": {**good, "results": ["leg"]}, "no revision": {**good, "revision": None},
             "dirty not a list": {**good, "dirty": "a.txt"}}
    raw = MALFORMED[kind] if MALFORMED[kind] is not None else json.dumps(shape[kind]).encode()
    (d / "results.json").write_bytes(raw)
    f = rp.lint(rep, None, tree)
    assert rules(f) == ["R1"], f
    assert ("is malformed" if MALFORMED[kind] is None or kind in ("null", "a list") else "not readable UTF-8 JSON") in f[0][2]


# m7-retrolint4fix3 review, finding 1: `"results": [{}]` passed and `"dirty": [null]` raised TypeError. The accepted shape
# (tools/reportlint.py RESULTS_FIELDS, ROW_FIELDS): each required field missing / wrong type / empty is a named R1, never a crash.
ROW = {"id": "a", "pass": True}
SHAPE_CASES = {
    "revision missing": ({"results": [ROW], "dirty": None}, "`revision` is missing"),
    "revision wrong type": ({"revision": 5}, "`revision` is 5"),
    "revision empty": ({"revision": ""}, "`revision` is ''"),
    "results missing": ({"results": None}, "`results` is missing"),
    "results wrong type": ({"results": {"a": 1}}, "`results` is {'a': 1}"),
    "results empty": ({"results": []}, "`results` is []"),
    "row not an object": ({"results": ["leg"]}, "`results[0]` is a JSON str"),
    "row with no result": ({"results": [{}]}, "`results[0]`: `id` is missing"),
    "id wrong type": ({"results": [{"id": 3, "pass": True}]}, "`results[0]`: `id` is 3"),
    "id empty": ({"results": [{"id": " ", "pass": True}]}, "`results[0]`: `id` is ' '"),
    "pass missing": ({"results": [ROW, {"id": "b"}]}, "`results[1]`: `pass` is missing"),
    "pass wrong type": ({"results": [{"id": "a", "pass": "yes"}]}, "`results[0]`: `pass` is 'yes'"),
    "pass null": ({"results": [{"id": "a", "pass": None}]}, "`results[0]`: `pass` is None"),
    "dirty wrong type": ({"dirty": "a.txt"}, "`dirty` is 'a.txt'"),
    "dirty holds null": ({"dirty": [None]}, "`dirty` is [None]"),
    "dirty holds an empty path": ({"dirty": [""]}, "`dirty` is ['']"),
}


@pytest.mark.parametrize("kind", SHAPE_CASES)
def test_the_release_artifact_schema_table(tree, kind):
    head = git(tree, "rev-parse", "HEAD")
    good = {"results": [ROW], "revision": head, "dirty": []}
    change, want = SHAPE_CASES[kind]
    res = {**good, **change}
    if kind == "revision missing":
        del res["revision"]
    if kind == "results missing":
        del res["results"]
    assert rp.results_schema(good) is None and rp.results_schema({**good, "dirty": None}) is None
    assert want in (rp.results_schema(res) or ""), rp.results_schema(res)
    d = tree / "build/pc/release-check/run-abc"
    d.mkdir(parents=True)
    (d / "results.json").write_text(json.dumps(res))
    f = rp.lint(report(tree, head, checks="- release check 1/1: build/pc/release-check/run-abc/results.json\n"), None, tree)
    assert rules(f) == ["R1"] and "is malformed" in f[0][2] and want in f[0][2], f


@pytest.mark.parametrize("doc", ["docs/Route Notes.md", "docs/rôute.md"])
def test_v1_reads_a_changed_doc_with_a_space_or_non_ascii_name(tree, doc):
    # m7-retrolint4fix2 review, finding 3: `git diff --name-only` split on lines kept Git's quoting of a non-ASCII name, and the
    # failed `git show` of the quoted name was skipped silently
    base = git(tree, "rev-parse", "HEAD")
    probe(tree, [(9600, dict(hp=112)), (9772, dict(hp=64)), (19336, dict(hp=16))])
    (tree / "docs").mkdir()
    (tree / doc).write_text("Evidence: build/pc/fight/probe.log passes 9600-19400: hits=1\n")
    git(tree, "add", "-A", "docs")
    git(tree, "commit", "-qm", "[docs] route")
    head = git(tree, "rev-parse", "HEAD")
    found = [f for f in rp.lint(report(tree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n"), None, tree) if f[0] == "V1"]
    assert [x for _, _, x in found] == [rp.v1_fix(f"{doc}:1: `hits=1`: build/pc/fight/probe.log has 2 hits in passes 9600-19400")]
    git(tree, "rm", "-q", doc)                                                          # deleted at the tip: no claim, no finding
    git(tree, "commit", "-qm", "[docs] drop")
    head = git(tree, "rev-parse", "HEAD")
    assert not [f for f in rp.lint(report(tree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n"), None, tree) if f[0] == "V1"]


def test_v1_a_changed_doc_git_cannot_show_is_a_finding(tree, monkeypatch):
    # finding 3: a failed blob lookup was skipped silently
    base = git(tree, "rev-parse", "HEAD")
    (tree / "docs").mkdir()
    (tree / "docs/route.md").write_text("a doc\n")
    git(tree, "add", "-A", "docs")
    git(tree, "commit", "-qm", "[docs] route")
    head = git(tree, "rev-parse", "HEAD")
    real = rp.subprocess.run
    monkeypatch.setattr(rp.subprocess, "run", lambda cmd, *a, **k: real(["git", "show", "nope:nope"], *a, **k)
                        if cmd[:2] == ["git", "show"] else real(cmd, *a, **k))
    found = [f for f in rp.lint(report(tree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n"), None, tree) if f[0] == "V1"]
    assert len(found) == 1 and found[0][2].startswith(f"docs/route.md: cannot read it at {head[:9]}")


# --- [M1] rename evidence (m7-orchtool1; m7-orchtool1fix2: checked against a real namepreflight run) ------------------------------
CLAIMS_HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"


@pytest.fixture
def ntree(tmp_path):
    """A repo whose master has a symbols file, one C file and an open claim of lane3 on it; branch swfix renames func_80010000."""
    t = tmp_path / "n"
    t.mkdir()
    git(t, "init", "-q", "-b", "master")
    (t / ".gitignore").write_text(".team/\nbuild/\n")
    (t / "config").mkdir()
    (t / "config/symbols.us.main.txt").write_text("Boot_start = 0x800133D8; // type:func\n")
    (t / "src/main").mkdir(parents=True)
    (t / "src/main/cd.c").write_text("void f(void) {\n    func_80010000();\n}\n")
    (t / "docs").mkdir()
    (t / "docs/claims.md").write_text(CLAIMS_HEAD + "| lane3 | m7-cd1 r1: `src/main/cd.c` | in progress |\n")
    git(t, "add", "-A")
    git(t, "commit", "-qm", "base")
    git(t, "checkout", "-q", "-b", "swfix")
    (t / ".team").mkdir()
    return t


def sym_rename(t, old="func_80010000", new="Cd_read"):
    sym = t / "config/symbols.us.main.txt"
    sym.write_text(sym.read_text() + f"{new} = 0x80010000; // type:func\n")
    (t / "src/main/cd.c").write_text((t / "src/main/cd.c").read_text().replace(old, new))
    git(t, "commit", "-qam", f"[sym] main: {new}")
    return git(t, "rev-parse", "HEAD")


def real_preflight(t, base, tip, master="master", deferrals=""):
    """What tools/namepreflight.py prints over BASE..TIP (with --skipped of a report holding only DEFERRALS), as a report would paste it."""
    empty = t / ".team/empty.md"
    empty.write_text(deferrals)
    buf = __import__("io").StringIO()
    with __import__("contextlib").redirect_stdout(buf):
        namepreflight.main([f"{base}..{tip}", "--repo", str(t), "--master", master, "--skipped", str(empty)])
    return buf.getvalue()


def preflight(base, tip, table=True, result="namepreflight: OK (1 rename(s) in 1 file(s))", skipped="Skipped files (from the report's deferrals):\n\n- none named\n"):
    t = ("| file | rename | claim row | lane/task | disposition |\n|---|---|---|---|---|\n"
         "| src/a.c | func_80010000 -> Cd_read (abc1234) | docs/claims.md:9 | swfix / m7-x r1 | own lane |\n") if table else ""
    return f"## namepreflight {base[:10]}..{tip[:10]} (lane swfix, master master)\n\n{t}\n{skipped}\n{result}\n"


def m1(tree, head, extra):
    p = report(tree, head, checks=f"- make check: OK\n\nReview range: `{git(tree, 'rev-list', '--max-parents=0', 'HEAD')}..{head}`.\n{extra}")
    return [(line, x) for r, line, x in rp.lint(p, None, tree) if r == "M1"]


def test_m1_a_sym_commit_needs_the_pasted_preflight(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    found = m1(ntree, base, "")                                         # ROOT..ROOT: m7-harden7 (retro 2026-11-23 #2), an
    assert len(found) == 1 and "one revision (BASE is TIP)" in found[0][1], found   # empty range is a finding, never "nothing asked"
    (ntree / "plain.txt").write_text("x\n")
    git(ntree, "add", "plain.txt")
    git(ntree, "commit", "-qm", "[docs] plain")
    assert m1(ntree, git(ntree, "rev-parse", "HEAD"), "") == []         # no [sym] commit in the range: nothing asked
    head = sym_rename(ntree)
    found = m1(ntree, head, "")
    assert len(found) == 1 and "1 `[sym]` commit(s)" in found[0][1] and "pastes no tools/namepreflight.py result" in found[0][1]
    real = real_preflight(ntree, base, head)
    assert "| UNRELEASED |" in real and "namepreflight: UNRELEASED 1 claim row(s)" in real, real
    assert m1(ntree, head, real) == []                                  # the real result over the review range
    assert m1(ntree, head, "Some prose.\n\n" + real.replace("\n- none named\n", "\n- none named\n\nThe run as printed.\n")) == []


def test_m1_a_sym_commit_without_renames_pastes_none(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    (ntree / "a.txt").write_text("x\n")
    git(ntree, "add", "a.txt")
    git(ntree, "commit", "-qm", "[sym] docs only")
    head = git(ntree, "rev-parse", "HEAD")
    real = real_preflight(ntree, base, head)
    assert "No renames in the range." in real and m1(ntree, head, real) == []
    assert m1(ntree, head, real.replace("Skipped files (from the report's deferrals):\n\n- none named\n", "Skipped files: none\n")) == []


def test_m1_a_partial_or_wrong_range_preflight(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    first = sym_rename(ntree)
    head = sym_rename(ntree, "Cd_read", "Cd_read2")
    real = real_preflight(ntree, base, head)
    msgs = lambda extra: [x for _, x in m1(ntree, head, extra)]  # noqa: E731
    assert msgs(real) == []
    assert any("has no complete last line" in x for x in msgs(real.rsplit("namepreflight:", 1)[0]))
    assert any("no skipped-file owner list" in x for x in msgs(real.replace("Skipped files (from the report's deferrals):\n\n- none named\n", "")))
    wrong = msgs(real_preflight(ntree, first, head))
    assert any(f"ran over {first[:10]}..{head[:10]}, not the review range" in x for x in wrong), wrong


def test_m1_a_sym_commit_a_merge_brought_in_is_not_the_lanes(tree):
    """A [sym] commit of another branch merged into the range is not the lane's own rename (first parent, no merges)."""
    head0 = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-q", "-b", "other")
    (tree / "b.txt").write_text("b\n")
    git(tree, "add", "b.txt")
    git(tree, "commit", "-qm", "[sym] st05: other lane's rename")
    git(tree, "checkout", "-q", "-")
    git(tree, "merge", "-q", "--no-ff", "-m", "Merge other", "other")
    head = git(tree, "rev-parse", "HEAD")
    assert head != head0 and m1(tree, head, "") == []


def test_m1_the_advisory_evidence_block_is_not_the_verdict_block(ntree):
    """m7-reportcarry1: the m7-namepass29fix1 report pasted the plain run and then the --evidence run; M1 read the second as the verdict."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    plain, advisory = real_preflight(ntree, base, head), evid(base, head)
    both = f"```\n{plain}```\n\nnamepreflight `--evidence`, exit 0:\n\n```\n{advisory}```\n"
    assert m1(ntree, head, both) == []
    assert m1(ntree, head, f"```\n{advisory}```\n\n```\n{plain}```\n") == []
    # the plain run's own faults still fire, and the advisory block alone is no verdict
    assert any("has no complete last line" in x for _, x in m1(ntree, head, both.replace("namepreflight: OK (", "namepreflight: (", 1)
                                                               .replace("namepreflight: UNRELEASED", "namepreflight: (", 1)))
    found = m1(ntree, head, f"```\n{advisory}```\n")
    assert len(found) == 1 and "pastes no tools/namepreflight.py result" in found[0][1]


def test_m1_an_empty_or_placeholder_paste_is_a_finding(ntree):
    """m7-orchtool1fix (review P2 #5): the review's probe passed [M1] with the right heading, the table's column headings, an empty
    skipped-files heading and the truncated `namepreflight: OK (`; separate markers anywhere after the heading also counted."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    msgs = lambda extra: [x for _, x in m1(ntree, head, extra)]  # noqa: E731
    probe = (f"## namepreflight {base[:10]}..{head[:10]}\n\n| file | rename | claim row | lane/task | disposition |\n"
             "|---|---|---|---|---|\n\nSkipped files (from the report's deferrals):\n\nnamepreflight: OK (\n")
    found = msgs(probe)
    assert any("has no complete last line" in x for x in found), found
    assert any("table has no rows" in x for x in found) and any("\"Skipped files\" section has no entries" in x for x in found)
    # the parts in another section after the paste do not count
    elsewhere = (f"## namepreflight {base[:10]}..{head[:10]}\n\nsee below\n\n## Notes\n\n"
                 "| file | rename | claim row | lane/task | disposition |\n|---|---|---|---|---|\n| a | b | c | d | e |\n\n"
                 "Skipped files: none\n\nnamepreflight: OK (1 rename(s) in 1 file(s))\n")
    found = msgs(elsewhere)
    assert any("has no complete last line" in x for x in found) and any("has no table" in x for x in found)
    assert any("no skipped-file owner list" in x for x in found)
    real = real_preflight(ntree, base, head)
    assert any("without its file, rename" in x for x in msgs(real.replace("| `src/main/cd.c` |", "|  |")))


def test_m1_the_paste_is_checked_against_a_real_run(ntree):
    """m7-orchtool1fix2 (review P2 #1): the review's probes passed [M1] with a row of TODO cells, a TODO skipped entry and
    `OK (999 rename(s) in 0 file(s))`, or a no-renames line and `OK (0 rename(s) in 0 file(s))`, while the real run had unreleased
    rows. Now reportlint runs namepreflight over the range itself and compares."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    real_end = real.strip().splitlines()[-1]
    msgs = lambda extra: [x for _, x in m1(ntree, head, extra)]  # noqa: E731
    heading = real.splitlines()[0]
    todo = (f"{heading}\n\n| file | rename | claim row | lane/task | disposition |\n|---|---|---|---|---|\n"
            "| TODO | TODO | TODO | TODO | TODO |\n\nSkipped files (from the report's deferrals):\n\n- `TODO`: TODO\n\n"
            "namepreflight: OK (999 rename(s) in 0 file(s))\n")
    found = msgs(todo)
    assert any(f"prints `{real_end}`" in x for x in found), found
    assert any("prints the UNRELEASED row" in x and "src/main/cd.c" in x for x in found), found
    assert any("`| TODO | TODO | TODO | TODO | TODO |` is not one namepreflight prints" in x for x in found), found
    none = f"{heading}\n\nNo renames in the range.\n\nSkipped files: none\n\nnamepreflight: OK (0 rename(s) in 0 file(s))\n"
    found = msgs(none)
    assert any("pasted result line is `namepreflight: OK (0 rename(s) in 0 file(s))`" in x for x in found), found
    assert any("prints the UNRELEASED row" in x for x in found), found
    # the UNRELEASED row left out of a paste that keeps the real last line
    rows = [x for x in real.splitlines() if "| UNRELEASED |" in x]
    cut = real.replace(rows[0] + "\n", "| `src/main/cd.c` | other | docs/claims.md:5 | lane3 / m7-cd1 r1 | own lane |\n")
    found = msgs(cut)
    assert any("prints the UNRELEASED row" in x for x in found) and any("is not one namepreflight prints" in x for x in found), found
    # a different count on the last line
    assert any("pasted result line is" in x for x in msgs(real.replace("UNRELEASED 1 claim row(s)", "UNRELEASED 2 claim row(s)")))
    # a file the report defers (its real skipped entry pasted) may stand for its UNRELEASED row
    defer = "## Deferrals\n\n- `src/main/cd.c`: lane3 holds it\n\n"
    with_entry = real_preflight(ntree, base, head, deferrals=defer)
    entry = next(x for x in with_entry.splitlines() if x.startswith("- `src/main/cd.c`: "))
    deferred = cut.replace("| `src/main/cd.c` | other | docs/claims.md:5 | lane3 / m7-cd1 r1 | own lane |\n", "")
    deferred = deferred.replace("- none named", entry)
    assert msgs(defer + deferred) == []
    assert any("is not one namepreflight prints for this report's deferrals" in x for x in msgs(deferred))   # not deferred


def test_m1_a_run_that_cannot_be_done_is_a_finding(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    found = [x for _, x in m1(ntree, head, real.replace("master master)", "master no-such-ref)", 1))]
    assert any("cannot run tools/namepreflight.py" in x and "no-such-ref" in x for x in found), found


def test_m1_only_exact_skipped_entries_stand_for_a_row(ntree):
    """m7-orchtool1fix3 (review P2 #1): a skipped entry with a fabricated owner (`TODO`) cleared an UNRELEASED row, and so did a
    bullet after the result line while the skipped section said `Skipped files: none`. An entry counts only when it is the real
    run's entry (the report's deferrals, the real owners), inside the skipped section, for a file the range changes."""
    (ntree / "src/main/other.c").write_text("void g(void) {}\n")
    git(ntree, "add", "-A")
    git(ntree, "commit", "-qm", "other.c, before the range")
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    msgs = lambda extra: [x for r, _, x in rp.lint(report(ntree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n"
                                                         f"{extra}"), None, ntree) if r == "M1"]  # noqa: E731
    defer = "## Deferrals\n\n- `src/main/cd.c`, `src/main/other.c`: left to lane3\n\n"
    real = real_preflight(ntree, base, head, deferrals=defer)
    row = next(x for x in real.splitlines() if "| UNRELEASED |" in x)
    entry = next(x for x in real.splitlines() if x.startswith("- `src/main/cd.c`: "))
    no_row = real.replace(row + "\n", "")
    others = [x for x in real.splitlines() if x.startswith("- `") and x != entry]
    for x in others:
        no_row = no_row.replace(x + "\n", "")
    assert msgs(defer + no_row) == []                                         # the real entry, the file deferred and changed
    todo = no_row.replace(entry, "- `src/main/cd.c`: TODO")
    found = msgs(defer + todo)
    assert any("`- `src/main/cd.c`: TODO` is not one namepreflight prints" in x for x in found), found
    assert any("prints the UNRELEASED row" in x for x in found), found
    outside = no_row.replace(entry + "\n", "").replace("Skipped files (from the report's deferrals):\n\n", "Skipped files: none\n\n")
    outside = outside.rstrip("\n") + "\n" + entry + "\n"                    # the bullet after the result line
    found = msgs(defer + outside)
    assert any("prints the UNRELEASED row" in x for x in found), found
    # a real entry for a file the range does not change stands for nothing (and the row stays missing)
    unchanged = next(x for x in real.splitlines() if x.startswith("- `src/main/other.c`: "))
    found = msgs(defer + no_row.replace(entry, unchanged))
    assert any("`src/main/other.c` names a file the review range does not change" in x for x in found), found
    assert any("prints the UNRELEASED row" in x for x in found), found


def test_m1_a_skipped_row_with_its_address_is_no_deferred_rename(ntree):
    """m7-extfam3 (lane1 stgapply35: 11 false M1 findings): a row skipped for a stated reason (a live claim, a lint, a body
    difference) names its file and function address, and the range leaves that file alone on purpose: namepreflight's entry for it
    is no finding. A deferral of the file without an address (a really deferred rename) still is, and the digits of the file's own
    name are no address."""
    (ntree / "src/main/game_80010100.c").write_text("void g(void) {}\n")
    git(ntree, "add", "-A")
    git(ntree, "commit", "-qm", "game_80010100.c, before the range")
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    msgs = lambda extra: [x for r, _, x in rp.lint(report(ntree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n"
                                                         f"{extra}"), None, ntree) if r == "M1"]  # noqa: E731
    flagged = "`src/main/game_80010100.c` names a file the review range does not change"
    for defer, want in (("## Skipped rows by reason\n\n- **Live claim: lane3 m7-cd1 r1.** `src/main/game_80010100.c`: func_80010200 "
                         "(`Game_step`) stays a proposal.\n\n", False),
                        ("## Skipped rows by reason\n\n- Inherited lint: main `game_80010100.c` 0x80010204 (formlint 1 PLAIN MATCHES).\n\n", False),
                        ("## Deferrals\n\n- `src/main/game_80010100.c`: the rename waits for lane3\n\n", True)):
        real = real_preflight(ntree, base, head, deferrals=defer)
        assert any(x.startswith("- `src/main/game_80010100.c`: ") for x in real.splitlines()), real
        found = msgs(defer + real)
        assert any(flagged in x for x in found) == want, (defer, found)
        assert all(flagged in x for x in found), found                      # nothing else: the real run pasted


def test_m1_one_result_line_equal_to_the_real_one(ntree):
    """m7-orchtool1fix3 (review P2 #2): `Real result for reference: <the real UNRELEASED line>` followed by
    `namepreflight: OK (999 ...)` passed, the structure check reading one line and the comparison another."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    msgs = lambda extra: [x for _, x in m1(ntree, head, extra)]  # noqa: E731
    real = real_preflight(ntree, base, head)
    real_end = real.strip().splitlines()[-1]
    probe = real.replace(real_end, f"Real result for reference: {real_end}\nnamepreflight: OK (999 rename(s) in 0 file(s))")
    found = msgs(probe)
    assert any("holds 2 result-like" in x for x in found), found
    assert any("pasted result line is `Real result for reference:" in x for x in found), found
    assert any("2 result-like" in x for x in msgs(real.replace(real_end, f"{real_end}\n{real_end}")))   # a second copy, too
    assert any("byte for byte" in x for x in msgs(real.replace(real_end, f"`{real_end}`")))              # not the same bytes


@pytest.mark.parametrize("which", ["base", "tip"])
def test_m1_an_unresolved_review_range_is_a_finding(ntree, which):
    """m7-orchtool1fix3 (review P2 #3): a valid Tested tip with a review BASE that resolves to no commit skipped every M1 check."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    bogus = "0123456789abcdef0123456789abcdef01234567"
    a, b = (bogus, head) if which == "base" else (base, bogus)
    p = report(ntree, head, checks=f"- make check: OK\n\nReview range: `{a}..{b}`.\n{real}")
    found = [x for r, _, x in rp.lint(p, None, ntree) if r == "M1"]
    assert any("does not resolve" in x and bogus in x for x in found), found


# --- m7-orchtool2: the carried [M1] gaps of m7-orchtool1fix3's review ----------------------------------------------------------
def test_m1_an_ownerless_skipped_entry_stands_for_no_row(ntree):
    """m7-orchtool2 (review P2 #1): deferring a file nobody claims on the cited master gave the entry `no open claim on MASTER`,
    and that entry still cleared the file's UNRELEASED rows. An entry without an owner covers nothing: the rows must be pasted."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    git(ntree, "branch", "-q", "noclaim", "master")
    git(ntree, "checkout", "-q", "noclaim")
    (ntree / "docs/claims.md").write_text(CLAIMS_HEAD + "| lane3 | m7-cd1 r1: `src/main/cd.c` | merged |\n")
    git(ntree, "commit", "-qam", "claim closed")
    git(ntree, "checkout", "-q", "swfix")
    defer = "## Deferrals\n\n- `src/main/cd.c`: left to lane3\n\n"
    real = real_preflight(ntree, base, head, master="noclaim", deferrals=defer)
    entry = next(x for x in real.splitlines() if x.startswith("- `src/main/cd.c`: "))
    assert "no open claim on noclaim" in entry, real
    row = next(x for x in real.splitlines() if "| UNRELEASED" in x)       # open at the parent, closed on noclaim only later
    msgs = lambda body: [x for r, _, x in rp.lint(report(ntree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n"
                                                        f"{body}"), None, ntree) if r == "M1"]  # noqa: E731
    assert msgs(defer + real) == []                                                     # the row pasted: fine
    found = msgs(defer + real.replace(row + "\n", ""))
    assert any("prints the UNRELEASED row" in x and "names no owner" in x for x in found), found


@pytest.mark.parametrize("declared", ["@{{BOGUS}}..{tip}", "..{tip}", "", "BASE..<tip>", "{base}.."])
def test_m1_a_malformed_review_range_is_a_finding(ntree, declared):
    """m7-orchtool2 (review P2 #2): a review BASE of `@{BOGUS}` or an empty one gave zero M1 findings (the range parser found no
    `A..B`, so no M1 check ran). A declared range that is not two revisions is a finding before any other M1 check."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    d = declared.format(tip=head, base=base)
    p = report(ntree, head, checks=f"- make check: OK\n\nReview range: `{d}`.\n{real}")
    found = [x for r, _, x in rp.lint(p, None, ntree) if r == "M1"]
    assert any("is not `BASE..TIP` with two revisions" in x for x in found), found
    ok = report(ntree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n{real}")
    assert [x for r, _, x in rp.lint(ok, None, ntree) if r == "M1"] == []
    bold = report(ntree, head, checks=f"- make check: OK\n\nReview range: **`{base}..{head}`**.\n- start of review range: `{base}`\n{real}")
    assert [x for r, _, x in rp.lint(bold, None, ntree) if r == "M1"] == []      # bold, and a one-revision span, are no finding


@pytest.mark.parametrize("pad", [" ", "\t ", "  lead"])
def test_m1_the_result_line_has_no_whitespace_slack(ntree, pad):
    """m7-orchtool2 (review P2 #4): a tab and a space after the real result line passed (both lines were stripped)."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    end = real.strip().splitlines()[-1]
    bad = real.replace(end, ("  " + end) if pad == "  lead" else end + pad)
    found = [x for _, x in m1(ntree, head, bad)]
    assert any("byte for byte" in x for x in found), found
    assert not any("byte for byte" in x for x in [x for _, x in m1(ntree, head, real)])


# --- m7-harden2: carried row 3 (2026-11-22 09:50, m7-orchtool2 review) --------------------------------------------------------
@pytest.mark.parametrize("field", ["Review range: HEAD", "Review range: `HEAD`", "Review range:", "**Review range:** none"])
def test_harden2_row3_1_a_review_range_field_without_two_revisions(ntree, field):
    """Carried row 3 #1 (m7-orchtool2 review P2 #1): `Review range: HEAD`, a one-revision span or a blank field gave zero findings
    (no later range in the report), so a [sym] range skipped its rename evidence. A field is a declaration whatever its value."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    p = report(ntree, head, checks=f"- make check: OK\n\n{field}\n- start of review range: `{base}`\n")
    found = [x for r, _, x in rp.lint(p, None, ntree) if r == "M1"]
    assert any("review range field holds" in x for x in found), found


def test_harden2_row3_1_the_field_gives_the_m1_endpoints(ntree):
    """Carried row 3 #1: M1 uses the field's endpoints and line, not an earlier prose `review range a..b` mention."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    prose = f"The previous review range {base}..{base} was empty.\n"
    p = report(ntree, head, checks=f"- make check: OK\n\n{prose}Review range: `{base}..{head}`.\n{real}")
    assert [x for r, _, x in rp.lint(p, None, ntree) if r == "M1"] == []
    q = report(ntree, head, checks=f"- make check: OK\n\n{prose}Review range: `{base}..{head}`.\n")
    found = [(n, x) for r, n, x in rp.lint(q, None, ntree) if r == "M1"]
    line = next(i for i, x in enumerate(q.read_text().splitlines(), 1) if x.startswith("Review range:"))
    assert found and found[0][0] == line and "1 `[sym]` commit(s)" in found[0][1], found


@pytest.mark.parametrize("sep", ["\v", "\f", "\x1c", " "])
def test_harden2_row3_4_an_embedded_line_separator_reaches_the_byte_comparison(ntree, sep):
    """Carried row 3 #4 (m7-orchtool2 review P3 #4): a vertical tab or form feed before the result's LF gave zero findings
    (str.splitlines() split there and dropped it)."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    real = real_preflight(ntree, base, head)
    end = real.strip().splitlines()[-1]
    found = [x for _, x in m1(ntree, head, real.replace(end, end + sep))]
    assert any("byte for byte" in x for x in found), found


# --- m7-harden2: carried row 4 (2026-11-22 16:28 m7-stgpair5fix2 P3, 17:45 m7-stgsingle22fix P2) ------------------------------
RL_BRIEF = "# m7-x r1\nChecks: `make check`, `.venv/bin/python tools/reportlint.py REPORT --brief BRIEF` (run last).\n"


@pytest.mark.parametrize("line", ["- reportlint: 0 findings (run last)", "- `reportlint`: 0 findings (run last).",
                                  "- reportlint: exit 0, run last.", "- `tools/reportlint.py`: 0 findings (run last)."])
def test_harden2_row4_the_reportlint_result_line_counts(tree, line):
    """Carried row 4: the stgpair5fix2 report's `- reportlint: exit 0, run last.` drew [C1] (the key was `reportlint.py`): a line
    that gives the result under the tool's own prefix counts, and `reportlint: 0 findings (run last)` is the line to write."""
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, checks=f"- make check: OK\n{line}\n")
    assert [x for r, _, x in rp.lint_text(p.read_text(), RL_BRIEF, tree) if r == "C1"] == []


def test_harden2_row4_the_c1_message_names_the_line_to_write(tree):
    """Carried row 4: the stgsingle22fix report had no reportlint line at all (reportlint runs after the report is written). The
    message says exactly which line to write and where, and a prose mention of the tool elsewhere does not count."""
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, checks="- make check: OK\n- the reportlint run comes later\n")
    found = [x for r, _, x in rp.lint_text(p.read_text(), RL_BRIEF, tree) if r == "C1"]
    assert len(found) == 1 and "write `- reportlint: 0 findings (run last)`" in found[0] and "above `Tested:`" in found[0], found
    brief = "# m7-x r1\nChecks: `.venv/bin/python tools/routelint.py --range BASE HEAD`.\n"
    found = [x for r, _, x in rp.lint_text(report(tree, head, checks="- make check: OK\n").read_text(), brief, tree) if r == "C1"]
    assert len(found) == 1 and "write `- routelint: <its result>`" in found[0], found


# --- m7-harden3: carried row 1 (2026-11-22 21:40, m7-harden2 review) ----------------------------------------------------------
@pytest.mark.parametrize("field", ["Review range: HEAD", "Review range: `HEAD`", "Review range:", "**Review range:** none"])
def test_harden3_row1_1_an_earlier_prose_range_hides_no_invalid_field(ntree, field):
    """Carried row 1 #1 (m7-harden2 review P2 #1): `Earlier review range TIP..TIP was empty.` before `Review range: HEAD` gave zero
    findings: the declaration scan stopped at the prose, and the invalid field fell back to the prose range. The field, wherever it
    stands, is the declaration; prose is read only when there is no field."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    prose = f"Earlier review range {head}..{head} was empty.\n"
    p = report(ntree, head, checks=f"- make check: OK\n\n{prose}{field}\n- start of review range: `{base}`\n")
    found = [x for r, _, x in rp.lint(p, None, ntree) if r == "M1"]
    assert any("review range field holds" in x for x in found), found
    assert not any(f"{head}..{head}" in x for x in found), found      # the prose range is never the one M1 checks


def test_harden3_row1_1_prose_still_declares_when_there_is_no_field(ntree):
    """Carried row 1 #1: with no `Review range:` field, the first prose declaration is still read (an invalid one is a finding)."""
    base = git(ntree, "rev-parse", "HEAD")
    head = sym_rename(ntree)
    p = report(ntree, head, checks=f"- make check: OK\n\nThe review range `..{head}` is this one.\n")
    found = [x for r, _, x in rp.lint(p, None, ntree) if r == "M1"]
    assert any("is not `BASE..TIP` with two revisions" in x for x in found), found


@pytest.mark.parametrize("line", ["- reportlint:", "- reportlint:   ", "- `reportlint`:", "- reportlint: \t", "- reportlint: ."])
def test_harden3_row1_4_an_empty_script_label_is_no_result(tree, line):
    """Carried row 1 #4 (m7-harden2 review P3): a bare `- reportlint:` (or whitespace or punctuation after it) satisfied C1. The
    label needs a result, or a reason the script was skipped, after it."""
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, checks=f"- make check: OK\n{line}\n")
    found = [x for r, _, x in rp.lint_text(p.read_text(), RL_BRIEF, tree) if r == "C1"]
    assert len(found) == 1 and "reportlint" in found[0], found
    ok = report(tree, head, checks="- make check: OK\n- reportlint: not run (tool missing in this tree)\n")
    assert [x for r, _, x in rp.lint_text(ok.read_text(), RL_BRIEF, tree) if r == "C1"] == []


# --- m7-harden7: retro 2026-11-23 proposal 2 (boundary cases through the production command) ------------------------------------
def cli(p, tree):
    """The production command `tools/reportlint.py REPORT` run in TREE: (exit code, its M1 lines)."""
    r = subprocess.run([sys.executable, str(Path(rp.__file__).resolve()), str(p)], capture_output=True, text=True, cwd=tree)
    return r.returncode, [x for x in (r.stdout + r.stderr).split("\n") if "[M1]" in x]


@pytest.mark.parametrize("field", ["Review range:", "Review range:  \t ", "Review range: HEAD", "Review range: `{tip}`",
                                   "Review range: {tip}", "Review range: `{tip}..{tip}`", "Review range: `{tip}..{base}`"])
def test_harden7_blank_or_single_revision_ranges_never_skip_m1(ntree, field):
    """Retro 2026-11-23 #2 (m7-orchtool2 review P2 #1): a blank field, `HEAD`, one revision and an empty span (`TIP..TIP`, or a
    BASE past TIP: no commit, so no `[sym]` commit to ask evidence for) each give an M1 finding and exit 1 from the CLI. Before
    m7-harden7 `TIP..TIP` and `TIP..BASE` exited 0."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    p = report(ntree, tip, checks=f"- make check: OK\n\n{field.format(base=base, tip=tip)}\n")
    code, found = cli(p, ntree)
    assert code == 1 and found, found


def test_harden7_a_valid_two_endpoint_range_with_its_preflight_passes(ntree):
    """Passing control for retro #2: the real `BASE..TIP` field with the unchanged preflight paste: exit 0, no M1 line."""
    base = git(ntree, "rev-parse", "HEAD")
    claims = ntree / "docs/claims.md"          # m7-retrotool16 [X1]: a clean range claims its files before the edit
    claims.write_text(claims.read_text() + "| swfix | m7-x r1: `config/symbols.us.main.txt`, `src/main/cd.c` | live |\n")
    git(ntree, "commit", "-qam", "[docs] m7-x r1: claim row")
    tip = sym_rename(ntree)
    real = real_preflight(ntree, base, tip)
    # m7-retrotool22 [H7]/[H8]: the range changes config/ and src/, so the clean control names its tip runs
    p = report(ntree, tip, checks=f"- make check at {tip[:10]}: exit 0, byte-identical\n- make mergetests-range at {tip[:10]}: PASS\n"
               f"\nReview range: `{base}..{tip}`.\n{real}")
    assert cli(p, ntree) == (0, [])


@pytest.mark.parametrize("where", ["start", "mid", "end"])
@pytest.mark.parametrize("sep", ["\v", "\f"])
def test_harden7_a_vertical_tab_or_form_feed_inside_the_result_line(ntree, sep, where):
    """Retro 2026-11-23 #2 (m7-orchtool2 review P3 #4): a vertical tab or form feed at the start, inside or at the end of the
    claimed preflight result line is a byte-comparison finding from the CLI; the unchanged line is the control above."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    real = real_preflight(ntree, base, tip)
    end = real.strip().splitlines()[-1]
    k = len(end) // 2
    bad = {"start": sep + end, "mid": end[:k] + sep + end[k:], "end": end + sep}[where]
    p = report(ntree, tip, checks=f"- make check: OK\n\nReview range: `{base}..{tip}`.\n{real.replace(end, bad)}")
    code, found = cli(p, ntree)
    assert code == 1 and any("byte for byte" in x for x in found), found


# --- m7-harden7: retro 2026-11-23 proposal 1 (naming evidence, [E1]-[E4]) ------------------------------------------------------
NAMING_BRIEF = ("# m7-x r1\nChecks: `make check`, `tools/namepreflight.py BASE..<tip>` (paste the table), `tools/formlint.py --range "
                "BASE`, `tools/devicelint.py --range BASE`, extentlint, `tools/claimslint.py`, `tools/reportlint.py` (run last).\n")
LINTS = ("- formlint: 1 function in the range: clean\n- `tools/devicelint.py --range BASE HEAD`: `devicelint --range: 0 finding(s)`\n"
         "- .venv/bin/python tools/extentlint.py --range BASE HEAD: 0 hit(s)\n- claimslint: exit 0\n")


def evid(base, tip, renames=1, table=True, last=True, counts="1 historical", rows=None, verdicts=None):
    """A namepreflight --evidence output over BASE..TIP, as tools/namepreflight.py prints it (VERDICTS: one per table row)."""
    row = "| `src/main/cd.c` (abc1234567) | docs/claims.md:9 at master | lane3 / m7-cd1 r1 | **{v}** | servbot ... |\n"
    verdicts = verdicts or ["historical"] * (rows or 1)
    rows = ("| file (rename) | claim row | lane / task | verdict | citations |\n|---|---|---|---|---|\n"
            + "".join(row.format(v=v) for v in verdicts) if table else "")
    end = f"namepreflight: OK evidence ({renames} rename(s) in 1 file(s); {counts})\n" if last else ""
    return (f"## namepreflight {base[:10]}..{tip[:10]} (lane swfix, master master) -- advisory evidence (ruling 22): no verdict "
            f"releases a claim\n\n{rows}\n{end}")


def e_rules(tree, tip, checks, brief=NAMING_BRIEF):
    p = report(tree, tip, checks=checks)
    return [(r, x) for r, _, x in rp.lint_text(p.read_text(), brief, tree) if r.startswith("E")]


def good(base, tip, evidence=None, lints=LINTS, refs=None, fm=""):
    refs = refs if refs is not None else f"- namepreflight --evidence run at {tip[:10]}; lane refs: swfix {tip[:10]}, lane3 {base[:10]}\n"
    return (f"- make check: OK\n\nReview range: `{base}..{tip}`.\n{lints}{refs}{fm}\n"
            + (evidence if evidence is not None else evid(base, tip)) + "\n")


def test_harden7_e_rules_only_for_a_naming_brief(ntree):
    """A brief whose checks do not name tools/namepreflight.py gets no [E] finding (this brief, for one)."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    assert e_rules(ntree, tip, "- make check: OK\n", brief="# m7-x r1\nChecks: `make check`.\n") == []


def test_harden7_complete_naming_evidence_passes(ntree):
    """Passing control: the pasted evidence over the review range, lane refs by branch and sha, one line per lint."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    assert e_rules(ntree, tip, good(base, tip)) == []


def test_harden7_e1_the_evidence_table_is_retained_over_the_range(ntree):
    """Retro #1 (m7-stgapply11fix review P3 #1, m7-stgapply10 review): a summary is no table: the output is pasted or attached."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found = e_rules(ntree, tip, good(base, tip, evidence="namepreflight: OK evidence (1 rename(s) in 1 file(s); 1 historical)\n"))
    assert [r for r, _ in found] == ["E1"] and "retains no" in found[0][1], found
    (ntree / ".team/m7-x-r1-npf-evidence.txt").write_text(evid(base, tip))
    attached = good(base, tip, evidence="Full output in `.team/m7-x-r1-npf-evidence.txt` (8 lines).\n")
    assert e_rules(ntree, tip, attached) == []
    found = e_rules(ntree, tip, good(base, tip, evidence=evid(base, base)))
    assert [r for r, _ in found] == ["E1"] and "not the review range" in found[0][1], found
    found = e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, last=False)))
    assert [r for r, _ in found] == ["E1"] and "no last line" in found[0][1], found
    found = e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, table=False)))
    assert [r for r, _ in found] == ["E1"] and "retains 0 table row(s)" in found[0][1], found
    assert e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, renames=0, table=False, counts="no claim rows"))) == []


@pytest.mark.parametrize("refs", ["- run against master and the lane refs.\n", ""])
def test_harden7_e2_lane_refs_by_branch_and_sha(ntree, refs):
    """Retro #1 (m7-mainname14fix review P2 #4): `against master and the lane refs` names none; nothing at all names none."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found = e_rules(ntree, tip, good(base, tip, refs=refs))
    assert [r for r, _ in found] == ["E2"], found


def test_harden7_e3_one_result_line_per_lint(ntree):
    """Retro #1 (m7-mainname14fix review P2 #1-#3): each of formlint, devicelint, extentlint and claimslint has its own result line;
    `- devicelint/extentlint: 0` gives neither, and two lints on one line give the second none."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    lints = "- formlint: clean. `tools/devicelint.py --range BASE`: 0 findings.\n- devicelint/extentlint: 0\n- `claimslint`:\n"
    found = e_rules(ntree, tip, good(base, tip, lints=lints))
    assert sorted(x.split(" for ")[1].split(":")[0] for r, x in found if r == "E3") == ["claimslint", "devicelint", "extentlint"]
    assert e_rules(ntree, tip, good(base, tip, lints="- extentlint `--range BASE HEAD`: `extentlint --range: 0 hit(s)`\n"
                                    "- formlint (after ninja): clean\n- devicelint: 0\n- `tools/claimslint.py` (exit 0): no output\n")) == []


def test_harden7_e4_fakematch_counts_come_from_the_retained_output(ntree):
    """Retro #1: a stated FAKEMATCH finding count must be the retained output's: its summary line, else its finding lines."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    out = "```\nsrc/a.c:9: f: FAKEMATCH body differs\nsrc/b.c: g: FAKEMATCH function has no functest registry row\nfakematch --check: 2 finding(s)\n```\n"
    assert e_rules(ntree, tip, good(base, tip, fm="- `tools/fakematch.py --check --range BASE` (exit 1): 2 findings\n" + out)) == []
    found = e_rules(ntree, tip, good(base, tip, fm="- `tools/fakematch.py --check --range BASE` (exit 1): 3 findings\n" + out))
    assert [r for r, _ in found] == ["E4"] and "hold 2" in found[0][1], found
    found = e_rules(ntree, tip, good(base, tip, fm="- fakematch: 44 findings at the tip and 44 at BASE\n"))
    assert [r for r, _ in found] == ["E4"] and "retains no" in found[0][1], found
    (ntree / ".team/fm.txt").write_text("src/a.c:9: f: FAKEMATCH body differs\nACCEPTED (x): src/c.c: FAKEMATCH ok\n")
    assert e_rules(ntree, tip, good(base, tip, fm="- fakematch: 1 finding (full output `.team/fm.txt`)\n")) == []
    assert e_rules(ntree, tip, good(base, tip, fm="- `func_80010000` FAKEMATCH(D7) 0 findings\n")) == []   # a marker, no run


# --- m7-harden7fix r1: harden7 review findings 2-6 -------------------------------------------------------------------------------
def test_harden7fix_e1_unclaimed_only_output_passes(ntree):
    """P2 #3: tools/namepreflight.py prints no table when no claim row reaches a renamed file: its unclaimed-files line and the
    footer `no claim rows` are the whole output, and they pass; without the unclaimed line the output is truncated."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    hdr = f"## namepreflight {base[:10]}..{tip[:10]} (lane swfix, master master) -- advisory evidence (ruling 22): x\n\n"
    foot = "namepreflight: OK evidence (2 rename(s) in 2 file(s); no claim rows)\n"
    ok = hdr + "\nUnclaimed renamed files (no claim row reaches them): `src/a.c`, `src/b.c`\n\n" + foot
    assert e_rules(ntree, tip, good(base, tip, evidence=ok)) == []
    found = e_rules(ntree, tip, good(base, tip, evidence=hdr + foot))
    assert [r for r, _ in found] == ["E1"] and "Unclaimed renamed files" in found[0][1], found


def test_harden7fix_e1_table_rows_match_the_footer_counts(ntree):
    """P2 #3: a multirow run with one row removed fails (footer `2 historical`, one row); the complete table passes."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    assert e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, counts="2 historical", rows=2))) == []
    assert e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, counts="1 LIVE, 2 historical",
                                                             verdicts=["historical", "LIVE", "historical"]))) == []
    found = e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, counts="2 historical", rows=1)))
    assert [r for r, _ in found] == ["E1"] and "counts 2 claim row(s)" in found[0][1] and "retains 1" in found[0][1], found


@pytest.mark.parametrize("brief, naming", [
    ("**Live-claim test per file/section (ruling 23):** for every other-lane claim row ... Historical rows (done, no open fix) "
     "do not block. Paste `tools/namepreflight.py --evidence` output per file as advisory (ruling 22), but the live test "
     "decides.\nChecks: `make check` per commit.\n", True),                                       # m7-stgapply12-18, fnname11
    ("**Ruling 23:** live claims only. Paste `tools/namepreflight.py --evidence` per file as advisory (ruling 22); the live test "
     "decides.\nChecks: `make check`.\n", True),                                                  # m7-mainname15/16
    ("Still required: `tools/namepreflight.py --evidence` output is advisory (ruling 22): paste it, but the live test decides.\n"
     "Checks: `make check`.\n", True),                                                             # ruling 23's own text
    ("A naming pass renames only functions in files no other lane has claimed (`tools/namepreflight.py` shows no other-lane "
     "claim row).\nChecks: `make check`.\n", False),                                              # a mention, no request
    ("Fix `tools/namepreflight.py --evidence` so that a comparison closes no review.\nChecks: `make check`.\n", False),
])
def test_harden7fix_naming_brief_forms(brief, naming):
    """P2 #2: the brief forms in use that ask for the --evidence output in prose require it; a brief that only mentions the tool
    does not."""
    assert rp.naming_brief(brief) is naming


def test_harden7fix_e_rules_run_for_a_live_claim_brief(ntree):
    """P2 #2: a live-claim brief (no namepreflight on its Checks line) gets the [E] rules: no evidence is an E1."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    brief = ("# m7-x r1\nLive-claim test. Paste `tools/namepreflight.py --evidence` output per file as advisory (ruling 22), "
             "but the live test decides.\nChecks: `make check`.\n")
    found = e_rules(ntree, tip, good(base, tip, evidence=""), brief=brief)
    assert "E1" in [r for r, _ in found], found
    assert e_rules(ntree, tip, good(base, tip), brief=brief) == []


OPEN_BRIEF = NAMING_BRIEF + ("Live-claim test: `docs/claims.md` on master and on every open lane branch: `~/MML1-farmhits`, "
                             "`~/MML1-lane3`, `~/MML1-swfix`). Paste `tools/namepreflight.py --evidence` output per file.\n")


@pytest.mark.parametrize("refs, bad", [
    ("- lane refs: lane3 1234567, farmhits (sha omitted)\n", "farmhits without a sha"),
    ("- lane refs: lane3 1234567, farmhits `89abcde`, lane4\n", "lane4 without a sha"),
    ("- lane refs: lane3 1234567\n", "leave out the open lane branch(es) farmhits"),
    ("- lane refs read: master `8c8d30b4cc`, farmhits\n  `87ece12587`\n", "leave out the open lane branch(es) lane3"),
])
def test_harden7fix_e2_each_lane_entry_and_coverage(ntree, refs, bad):
    """P2 #4: a mixed complete/incomplete list fails, and so does one that leaves out an open lane branch the brief lists (the
    report's own lane, swfix, aside); a wrapped list naming every lane with its sha passes."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found = e_rules(ntree, tip, good(base, tip, refs=refs), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"] and bad in found[0][1], found
    ok = "- lane refs read: master `8c8d30b4cc`, farmhits\n  `87ece12587`, lane3 `8764ca5670`.\n"
    assert e_rules(ntree, tip, good(base, tip, refs=ok), brief=OPEN_BRIEF) == []
    table = ("### Lane refs\n\n| ref | worktree | at this run |\n|---|---|---|\n| farmhits | `~/MML1-farmhits` | `538e49a137` |\n"
             "| lane3 | `~/MML1-lane3` | `15b85cceaf` |\n\n")
    assert e_rules(ntree, tip, good(base, tip, refs=table), brief=OPEN_BRIEF) == []
    found = e_rules(ntree, tip, good(base, tip, refs=table.replace("`15b85cceaf`", "(not read)")), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"] and "lane3 without a sha" in found[0][1], found


def test_e2_an_explicitly_empty_ref_set(ntree):
    """m7-reportcarry1: the m7-retrotool18fix1 report's run read no lane branch (an MJS clone has none) and its range renames nothing."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    none = ("- namepreflight lane refs: none. The MJS job checks out one committed revision, so the run read no lane branches "
            "(its header says `lane ,`).\n")
    empty = evid(base, tip, renames=0, table=False, counts="no claim rows").replace("(lane swfix,", "(lane ,")
    assert e_rules(ntree, tip, good(base, tip, evidence=empty, refs=none)) == []
    # still findings: no statement, a run that renames something, a run that had a lane, an open lane the brief lists, another run's refs
    for refs, ev, brief in (("", empty, NAMING_BRIEF), (none, evid(base, tip), NAMING_BRIEF),
                            (none, empty.replace("(lane ,", "(lane swfix,"), NAMING_BRIEF), (none, empty, OPEN_BRIEF),
                            ("- lane refs: none (earlier run).\n", empty, NAMING_BRIEF),
                            ("- lane refs: none of them were kept\n", empty, NAMING_BRIEF)):
        found = e_rules(ntree, tip, good(base, tip, evidence=ev, refs=refs), brief=brief)
        assert "E2" in [r for r, _ in found], (refs, found)


def test_agykind1_the_neon_lane_is_a_lane_name(ntree):
    """m7-agykind1 r1: `neon` (the Neon lane's branch) is a lane name even with no local `neon` branch: an entry without a sha
    is flagged, one with its sha passes."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    refs = "- lane refs read: master `8c8d30b4cc`, farmhits `87ece12587`, lane3 `8764ca5670`, neon (not read)\n"
    found = e_rules(ntree, tip, good(base, tip, refs=refs), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"] and "neon without a sha" in found[0][1], found
    ok = refs.replace("neon (not read)", "neon `1a2b3c4d5e`")
    assert e_rules(ntree, tip, good(base, tip, refs=ok), brief=OPEN_BRIEF) == []


@pytest.mark.parametrize("line", ["- formlint: ...", "- formlint: TBD", "- formlint: `<result>`", "- formlint: …"])
def test_harden7fix_e3_a_placeholder_is_no_result(ntree, line):
    """P3 (E3): a placeholder after the label is no result."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    lints = LINTS.replace("- formlint: 1 function in the range: clean", line)
    found = e_rules(ntree, tip, good(base, tip, lints=lints))
    assert [r for r, _ in found] == ["E3"] and "placeholder" in found[0][1], found


def test_harden7fix_e3_two_result_lines_for_one_lint(ntree):
    """P3 (E3): two (here contradictory) result lines for one lint fail; one line passes (the control is the good report)."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found = e_rules(ntree, tip, good(base, tip, lints=LINTS + "- formlint: 3 findings\n"))
    assert [r for r, _ in found] == ["E3"] and "2 result lines for formlint" in found[0][1], found
    # a bold prose label is no second result line (m7-stgapply12fix r1 report: `- **Formlint:** r1's lint output was not kept`)
    assert e_rules(ntree, tip, good(base, tip, lints="- **Formlint:** r1's output was not kept, so the rows are rebuilt.\n" + LINTS)) == []


def test_harden7fix_e4_every_count_on_the_line(ntree):
    """P3 (E4): `2 findings at tip and 99 findings at BASE` with retained outputs of 2 and 3 fails on the BASE count; the
    correct pair passes."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    (ntree / ".team/fm-tip.txt").write_text("fakematch --check: 2 finding(s)\n")
    (ntree / ".team/fm-base.txt").write_text("fakematch --check: 3 finding(s)\n")
    fm = "- fakematch: {t} findings at tip and {b} findings at BASE (`.team/fm-tip.txt`, `.team/fm-base.txt`)\n"
    assert e_rules(ntree, tip, good(base, tip, fm=fm.format(t=2, b=3))) == []
    found = e_rules(ntree, tip, good(base, tip, fm=fm.format(t=2, b=99)))
    assert [r for r, _ in found] == ["E4"] and "left for 99" in found[0][1], found
    found = e_rules(ntree, tip, good(base, tip, fm=fm.format(t=2, b=2)))
    assert [r for r, _ in found] == ["E4"] and "left for 2" in found[0][1], found


# --- m7-harden8 r1: harden7fix review findings 2-5 ------------------------------------------------------------------------------
@pytest.mark.parametrize("counts, verdicts", [
    ("1 LIVE, 1 historical", ["historical", "historical"]),       # the review's probe: a LIVE row missing, the total right
    ("2 historical", ["historical", "LIVE"]),
    ("1 own-lane, 1 historical", ["historical", "LIVE"]),
])
def test_harden8_e1_footer_counts_per_verdict(ntree, counts, verdicts):
    """harden7fix review P2 #2: the footer's count per verdict must be the verdict column's, not only the row total."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found = e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, counts=counts, verdicts=verdicts)))
    assert [r for r, _ in found] == ["E1"] and "verdict column holds" in found[0][1], found


def test_harden8_e1_a_correct_mixed_verdict_table_passes(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    for counts, verdicts in (("1 LIVE, 1 historical", ["LIVE", "historical"]),
                             ("1 LIVE, 1 historical, 1 own-lane", ["own-lane", "historical", "LIVE"])):
        assert e_rules(ntree, tip, good(base, tip, evidence=evid(base, tip, counts=counts, verdicts=verdicts))) == []


def test_harden8_e2_an_earlier_runs_sha_completes_no_list(ntree):
    """harden7fix review P2 #3: the reviewed run's lane refs leave farmhits without a sha; an earlier run's passage that has
    `farmhits 4444444` does not complete them. Controls: the current run's list complete, with or without the earlier passage."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    earlier = "- Earlier run (r1, before the fix): lane refs: lane3 2222222, farmhits 4444444\n"
    cur = "- lane refs for current run: lane3 1111111, farmhits (not recorded)\n"
    for refs in (earlier + cur, cur + earlier):
        found = e_rules(ntree, tip, good(base, tip, refs=refs), brief=OPEN_BRIEF)
        assert [r for r, _ in found] == ["E2"] and "farmhits without a sha" in found[0][1], (refs, found)
    ok = "- lane refs for current run: lane3 1111111, farmhits 3333333\n"
    assert e_rules(ntree, tip, good(base, tip, refs=earlier + ok), brief=OPEN_BRIEF) == []
    assert e_rules(ntree, tip, good(base, tip, refs=ok), brief=OPEN_BRIEF) == []
    # an earlier run's list alone is not the reviewed run's
    found = e_rules(ntree, tip, good(base, tip, refs=earlier), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"], found


def test_harden8_e3_a_bold_label_with_a_contradictory_result(ntree):
    """harden7fix review P3 #4: `- formlint: exit 0` and `- **Formlint:** 3 findings` are two result lines (the bold label no
    longer hides a result); the earlier-output prose control under a bold label still passes."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found = e_rules(ntree, tip, good(base, tip, lints=LINTS.replace("1 function in the range: clean", "exit 0")
                                     + "- **Formlint:** 3 findings\n"))
    assert [r for r, _ in found] == ["E3"] and "2 result lines for formlint" in found[0][1], found
    assert e_rules(ntree, tip, good(base, tip, lints="- **Formlint:** r1's output was not kept, so the rows are rebuilt.\n"
                                    + LINTS)) == []
    assert e_rules(ntree, tip, good(base, tip, lints=LINTS.replace("- formlint:", "- **formlint:**"))) == []   # one, bold


@pytest.mark.parametrize("where", ["attached", "fenced"])
def test_harden8_e4_swapped_tip_and_base_counts(ntree, where):
    """harden7fix review P3 #5: with outputs labelled Tip (2) and BASE (3), `3 findings at tip and 2 findings at BASE` fails;
    the right pair passes, for attachments named for their run and for fenced blocks under a run label."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    if where == "attached":
        (ntree / ".team/fm-tip.txt").write_text("fakematch --check: 2 finding(s)\n")
        (ntree / ".team/fm-base.txt").write_text("fakematch --check: 3 finding(s)\n")
        fm = "- fakematch: {t} findings at tip and {b} findings at BASE (`.team/fm-tip.txt`, `.team/fm-base.txt`)\n"
    else:
        fm = ("- fakematch: {t} findings at tip and {b} findings at BASE\n\nTip (2):\n```\nfakematch --check: 2 finding(s)\n```\n"
              "BASE (3):\n```\nfakematch --check: 3 finding(s)\n```\n")
    assert e_rules(ntree, tip, good(base, tip, fm=fm.format(t=2, b=3))) == []
    found = e_rules(ntree, tip, good(base, tip, fm=fm.format(t=3, b=2)))
    assert [r for r, _ in found] == ["E4"] and "left for 3, 2" in found[0][1], found
    # the run before the count (`tip: 2 findings`) binds the same way
    found = e_rules(ntree, tip, good(base, tip, fm=fm.format(t=2, b=3).replace(
        "2 findings at tip and 3 findings at BASE", "BASE: 2 findings, tip: 3 findings")))
    assert [r for r, _ in found] == ["E4"], found


def test_harden8_e2_a_quoted_example_is_no_lane_ref(ntree):
    """The false-positive sweep of m7-harden8 r1 (the m7-harden7fix r1 report): prose that quotes a test string
    (`lane3 1234567, farmhits (sha omitted)`) is no lane-refs entry; the copied lane-rules form in backticks still counts."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    prose = ("- E2 fixed: each lane-refs passage is read; the test covers a mixed list (`lane3 1234567, farmhits (sha "
             "omitted)`).\n")
    ok = "- lane refs: lane3 1111111, farmhits 3333333\n"
    assert e_rules(ntree, tip, good(base, tip, refs=prose + ok), brief=OPEN_BRIEF) == []
    assert e_rules(ntree, tip, good(base, tip, refs="- `lane refs: lane3 1111111, farmhits 3333333`\n"), brief=OPEN_BRIEF) == []
    found = e_rules(ntree, tip, good(base, tip, refs="- `lane refs: lane3 1111111, farmhits`\n"), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"] and "farmhits without a sha" in found[0][1], found


def test_harden8_e2_a_passage_naming_no_lane_selects_nothing(ntree):
    """The m7-harden7fix r1 report again: a prose passage that names the tip's sha and no lane is no run's lane refs, so it
    does not displace the passage that has them."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    refs = (f"- E2 (lane refs) fixed in `{tip[:10]}`: every lane a passage names needs a sha.\n"
            "- lane refs at the run: lane3 1111111, farmhits 3333333\n")
    assert e_rules(ntree, tip, good(base, tip, refs=refs), brief=OPEN_BRIEF) == []


def test_harden8_e2_a_cited_review_is_no_lane_ref_source(ntree):
    """m7-harden8 r1's sweep (the m7-harden7fix r1 report): a cited `.team/` review that quotes a probe
    (`lane refs: lane3 1234567, lane4 (sha omitted)`) adds no lane refs; an attached evidence output with its refs still does."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    (ntree / ".team/m7-y-r1-review.md").write_text("1. **[P2]** The probe `lane refs: lane3 1234567, lane4 (sha omitted)` passed.\n")
    refs = "- lane refs: lane3 1111111, farmhits 3333333 (the review `.team/m7-y-r1-review.md` asked for them)\n"
    assert e_rules(ntree, tip, good(base, tip, refs=refs), brief=OPEN_BRIEF) == []
    (ntree / ".team/m7-y-r1-npf.txt").write_text("lane refs: lane3 1111111, farmhits\n\n" + evid(base, tip))
    found = e_rules(ntree, tip, good(base, tip, refs="", evidence="Full output: `.team/m7-y-r1-npf.txt`.\n"), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"] and "farmhits without a sha" in found[0][1], found


# --- m7-harden8fix r1 (harden8 review P2 #7, P3 #9) --------------------------------------------------------------------------


def test_harden8fix_e2_an_older_attachment_adds_no_lane_refs(ntree):
    """P2 #7: the report names only lane3; an attachment whose evidence output covers another range (an older run, not labelled
    an earlier one) supplies farmhits: still an E2. Control: an attachment over the review range supplies them."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    refs = "- lane refs: lane3 1111111\n"
    (ntree / ".team/m7-z-r1-npf-old.txt").write_text("lane refs: lane3 2222222, farmhits 4444444\n\n" + evid(base, base))
    found = e_rules(ntree, tip, good(base, tip, refs=refs + "- The older run: `.team/m7-z-r1-npf-old.txt`.\n"), brief=OPEN_BRIEF)
    assert [r for r, _ in found] == ["E2"] and "farmhits" in found[0][1], found
    (ntree / ".team/m7-z-r1-npf.txt").write_text("lane refs: lane3 1111111, farmhits 3333333\n\n" + evid(base, tip))
    assert e_rules(ntree, tip, good(base, tip, refs="", evidence="Full output: `.team/m7-z-r1-npf.txt`.\n"),
                   brief=OPEN_BRIEF) == []


@pytest.mark.parametrize("where", ["attached", "fenced"])
def test_harden8fix_e4_a_labelled_count_needs_its_own_run(ntree, where):
    """P3 #9: `2 findings at tip` with only a BASE-labelled output of 2 fails (no fallback to every output); a count with no
    run label still matches any output, and the tip's own output passes."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    if where == "attached":
        (ntree / ".team/fm-base.txt").write_text("fakematch --check: 2 finding(s)\n")
        fm = "- fakematch: {c} (`.team/fm-base.txt`)\n"
    else:
        fm = "- fakematch: {c}\n\nBASE (2):\n```\nfakematch --check: 2 finding(s)\n```\n"
    found = e_rules(ntree, tip, good(base, tip, fm=fm.format(c="2 findings at tip")))
    assert [r for r, _ in found] == ["E4"] and "left for 2" in found[0][1], found
    assert e_rules(ntree, tip, good(base, tip, fm=fm.format(c="2 findings"))) == []
    assert e_rules(ntree, tip, good(base, tip, fm=fm.format(c="2 findings at BASE"))) == []


def test_pre_review_counts_only_findings_the_report_does_not_account_for(tree, capsys):
    """--pre-review (m7-prereview1): Servbot's check before a review. A finding the report acknowledges on an ack line of its own (its rule tag,
    words of its message and why it is wrong; m7-prereview1fix) is accounted for; any other finding fails the check, with short output."""
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    brief = str(tree / "brief.md")
    p = report(tree, head, empty_range=True)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 0
    assert capsys.readouterr().out.splitlines()[-1] == "reportlint: pre-review: 0 not accounted for (0 accounted)"
    undone = "- street 3 not cleared"
    p = report(tree, head, empty_range=True, summary=undone)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1
    # the report-only field's [X1-info] line (no docs/claims.md in this tree; m7-retrotool35) is info, not a finding: left out here
    out = [x for x in capsys.readouterr().out.splitlines() if "[X1-info]" not in x]
    assert out[1].startswith("reportlint: [D1] ") and out[-1].startswith("reportlint: pre-review: 1 not accounted for (0 accounted); fix each")
    # the advisory line, the finding, its how-to-clear line (m7-slpre1fix1), the summary; and (m7-retrotool4 r1) the unchecked
    # PASS claims' note and its count line
    assert out[2] == f"reportlint: how to clear [D1]: {rp.HOW_TO_CLEAR['D1']}"
    assert len(out) == 6 and out[3].startswith("reportlint: unchecked [U1] ") and "claim note(s) unchecked" in out[4]
    base = "- make check: OK\n- make pc-check: OK\n- git diff --check: clean\n- routelint.py --range: 0 findings\n- branchclash.py: no conflict\n" \
           "- pytest trio: 12 passed\n- release check 3/3 at the tip: build/pc/release-check/run-abc/results.json\n"
    p = report(tree, head, empty_range=True, summary=undone, checks=base + "- reportlint: 0 findings (run last)\n")
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1   # a result line that names no tag accounts for nothing
    capsys.readouterr()
    p = report(tree, head, empty_range=True, summary=undone, checks=base + "- reportlint: 1 finding ([D1] wrong: street 3 is named as not done, best result and lever given)\n")
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1   # the tag named on the result line is no acknowledgment any more
    capsys.readouterr()
    ack = "- reportlint ack [D1] `street 3 not cleared`: wrong, street 3 is named as not done with its best result and lever\n"
    p = report(tree, head, empty_range=True, summary=undone, checks=base + "- reportlint: 1 finding\n" + ack)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 0
    assert capsys.readouterr().out.splitlines()[-1] == "reportlint: pre-review: 0 not accounted for (1 accounted)"
    p = report(tree, head, empty_range=True, summary=undone, checks=base + "- notes: [D1] is mentioned here only\n")
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1   # a tag elsewhere is no acknowledgment
    assert rp.main([str(p), "--brief", brief]) == 1                    # the plain mode is unchanged
    capsys.readouterr()
    with pytest.raises(SystemExit) as e:
        rp.main(["--brief", brief, "--pre-review"])
    assert e.value.code == 2


def test_pre_review_acknowledges_findings_one_by_one(tree, capsys):
    """m7-prereview1fix (review m7-prereview1-r1 finding 2): a raw pasted diagnostic is no acknowledgment, one ack covers one finding and not
    a second of the same rule, an ack needs a rationale and a subject long enough to name its finding, and a well-formed ack passes."""
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    brief = str(tree / "brief.md")
    two_missing = "- make check: OK\n- git diff --check: clean\n- routelint.py --range: 0 findings\n- pytest trio: 12 passed\n" \
                  "- release check 3/3 at the tip: build/pc/release-check/run-abc/results.json\n"   # no pc-check, no branchclash line
    p = report(tree, head, empty_range=True, checks=two_missing)
    assert rules(rp.lint(p, tree / "brief.md", tree)) == ["C1", "C1"]
    out_of = lambda: capsys.readouterr().out.splitlines()
    # a raw pasted diagnostic (it even quotes the missing command) neither acknowledges the finding nor stands in for its result line
    raw = "reportlint: [C1] .team/m7-x-r1-report.md:9: the brief's checks name `make pc-check`; the report has no line for it\n" \
          "reportlint: [C1] .team/m7-x-r1-report.md:9: the brief's checks name `tools/branchclash.py`; the report has no line for it\n"
    p = report(tree, head, empty_range=True, checks=two_missing + raw)
    assert rules(rp.lint(p, tree / "brief.md", tree)) == ["C1", "C1"]
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1
    assert out_of()[-1].startswith("reportlint: pre-review: 2 not accounted for (0 accounted)")
    # one acknowledged finding does not cover a second of the same rule
    ack1 = "- reportlint ack [C1] \"name `make pc-check`\": not run, the PC build is untouched by a docs-only range\n"
    p = report(tree, head, empty_range=True, checks=two_missing + ack1)
    assert rules(rp.lint(p, tree / "brief.md", tree)) == ["C1", "C1"]   # the ack line is no result line for the check either
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1
    out = out_of()
    assert [x for x in out if x.startswith("reportlint: [C1]")] and all("branchclash" in x for x in out if x.startswith("reportlint: [C1]"))
    assert out[-1].startswith("reportlint: pre-review: 1 not accounted for (1 accounted)")
    # the same ack twice covers the one finding it names, never the other; the spare line is reported as a repeat
    p = report(tree, head, empty_range=True, checks=two_missing + ack1 + ack1)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1
    out = out_of()
    assert out[-1].startswith("reportlint: pre-review: 1 not accounted for (1 accounted)")
    assert any(x.startswith("reportlint: ack ") and "repeats the ack on line" in x for x in out)
    # an ack of the wrong rule, without a rationale, or with a subject too short to name its finding accounts for nothing
    for bad in ("- reportlint ack [D1] \"name `make pc-check`\": not run, the PC build is untouched\n",
                "- reportlint ack [C1] \"name `make pc-check`\": ok\n",
                "- reportlint ack [C1] `check`: not run, the PC build is untouched\n",
                "- reportlint ack [C1] name make pc-check, not run, the PC build is untouched\n"):
        p = report(tree, head, empty_range=True, checks=two_missing + ack1.replace("make pc-check", "tools/branchclash.py") + bad)
        assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1, bad
        assert out_of()[-1].startswith("reportlint: pre-review: 1 not accounted for (1 accounted)"), bad
    # each finding acknowledged on its own line: the check passes, and the plain mode still reports both
    ack2 = "- reportlint ack [C1] `tools/branchclash.py`: no lane branch is open beside this one, so there is nothing to test-merge\n"
    p = report(tree, head, empty_range=True, checks=two_missing + ack1 + ack2)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 0
    assert out_of()[-1] == "reportlint: pre-review: 0 not accounted for (2 accounted)"
    assert rp.main([str(p), "--brief", brief]) == 1 and out_of()[-1] == "reportlint: 2 findings"
    left, done, bad, unused = rp.account([("C1", 9, "the brief's checks name `make pc-check`; x")], ack1)
    assert (left, done, bad, unused) == ([], 1, [], [])


def test_pre_review_ack_subject_must_identify_one_finding(tree, capsys):
    """m7-prereview1fix2 (review m7-prereview1fix-r1 finding 1): an ack is resolved against the whole finding set before coverage counts.
    The review's probe: the shared boilerplate `the brief's checks name` twice for the missing `make pc-check` and `tools/branchclash.py`
    checks is ambiguous, so neither line covers anything and branchclash stays unaccounted (exit 1); a unique subject written twice stays
    on its finding; `[RULE line N]` names a finding by its line; the same diagnostic printed twice is one finding."""
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    brief = str(tree / "brief.md")
    two_missing = "- make check: OK\n- git diff --check: clean\n- routelint.py --range: 0 findings\n- pytest trio: 12 passed\n" \
                  "- release check 3/3 at the tip: build/pc/release-check/run-abc/results.json\n"   # no pc-check, no branchclash line
    out_of = lambda: capsys.readouterr().out.splitlines()
    shared = "- reportlint ack [C1] \"the brief's checks name\": pc-check is irrelevant for this docs-only change\n"
    p = report(tree, head, empty_range=True, checks=two_missing + shared + shared)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1
    out = out_of()
    assert out[-1].startswith("reportlint: pre-review: 2 not accounted for (0 accounted)")
    left = [x for x in out if x.startswith("reportlint: [C1]")]
    assert len(left) == 2 and any("branchclash" in x for x in left) and any("make pc-check" in x for x in left)
    assert sum("is ambiguous: 2 findings hold it" in x for x in out) == 2
    # the shared subject beside a unique ack for pc-check: still ambiguous, so branchclash stays unaccounted
    ack1 = "- reportlint ack [C1] \"name `make pc-check`\": not run, the PC build is untouched by a docs-only range\n"
    p = report(tree, head, empty_range=True, checks=two_missing + ack1 + shared)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 1
    out = out_of()
    assert out[-1].startswith("reportlint: pre-review: 1 not accounted for (1 accounted)")
    assert [x for x in out if x.startswith("reportlint: [C1]")] and all("branchclash" in x for x in out if x.startswith("reportlint: [C1]"))
    # a duplicate of a unique ack placed before the other finding's own ack never takes it over
    ack2 = "- reportlint ack [C1] `tools/branchclash.py`: no lane branch is open beside this one, so there is nothing to test-merge\n"
    p = report(tree, head, empty_range=True, checks=two_missing + ack1 + ack1 + ack2)
    assert rp.main([str(p), "--brief", brief, "--pre-review"]) == 0
    out = out_of()
    assert out[-1] == "reportlint: pre-review: 0 not accounted for (2 accounted)"
    assert sum("repeats the ack on line" in x for x in out) == 1
    # identity at the account() level: a line names one of two findings that share a message; a repeated diagnostic is one identity
    same = "the brief's checks name `make pc-check`; x"
    found = [("C1", 9, same), ("C1", 12, same)]
    why = ": not run, the PC build is untouched by a docs-only range\n"
    left, done, bad, notes = rp.account(found, "- reportlint ack [C1] \"name `make pc-check`\"" + why)
    assert (left, done, bad) == (found, 0, []) and "is ambiguous" in notes[0][1] and "[C1 line N]" in notes[0][1]
    left, done, bad, notes = rp.account(found, "- reportlint ack [C1 line 12] \"name `make pc-check`\"" + why)
    assert (left, done, bad, notes) == ([found[0]], 1, [], [])
    left, done, bad, notes = rp.account(found, "- reportlint ack [C1 line 7] \"name `make pc-check`\"" + why)
    assert (left, done) == (found, 0) and "no [C1 line 7] finding" in notes[0][1]
    left, done, bad, notes = rp.account([found[0], found[0]], "- reportlint ack [C1] \"name `make pc-check`\"" + why)
    assert (left, done, bad, notes) == ([], 2, [], [])


# --- m7-retrotool2 r1 (retro 2026-11-24 #2): [K1]-[K3] paired controls, results against their retained run records -------------


def rec(tree, name, check, line, exit=0, label="", refs="lane3 1111111111, lane4 2222222222", rev=""):
    """A retained output under tools/checksummary.py's record header (what `checksummary run` writes)."""
    (tree / ".team" / name).write_text(f"# checksummary: record v1\n# check: {check}\n# label: {label}\n# command: tools/{check}.py "
                                       f"--range BASE\n# rev: {rev}\n# range: \n# lane refs: {refs}\n# dirty: 0\n# exit: {exit}\n"
                                       f"# ---\n{line}\n")


def k_rules(tree, head, checks, brief=None):
    base = git(tree, "rev-parse", "HEAD~1")
    p = report(tree, head, checks=f"- make check: OK\n\nReview range: `{base}..{head}`.\n{checks}")
    return [(r, x) for r, _, x in rp.lint_text(p.read_text(), brief, tree) if r.startswith("K")]


def test_retrotool2_k1_lane_refs_of_one_run(tree):
    """(a) Valid: a lane-refs line whose shas are all one retained run's. Invalid: lane3 from run A and lane4 from run B (no run
    holds both); and a line naming output A with run B's lane4 sha."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-formlint.txt", "formlint", "formlint: 0 functions in the range: clean",
        refs="lane3 1111111111, lane4 2222222222")
    rec(tree, "m7-x-r1-devicelint.txt", "devicelint", "devicelint --range: 0 finding(s)",
        refs="lane3 4444444444, lane4 3333333333")
    cite = "- outputs: `.team/m7-x-r1-formlint.txt`, `.team/m7-x-r1-devicelint.txt`\n"
    assert k_rules(tree, head, cite + "- lane refs: lane3 1111111111, lane4 2222222222\n") == []
    assert k_rules(tree, head, cite + "- lane refs: lane3 4444444444, lane4 3333333333\n") == []
    found = k_rules(tree, head, cite + "- lane refs: lane3 1111111111, lane4 3333333333\n")
    assert [r for r, _ in found] == ["K1"] and "different runs" in found[0][1], found
    found = k_rules(tree, head, "- formlint: 0 functions (lane refs: lane3 1111111111, lane4 3333333333; output "
                                "`.team/m7-x-r1-formlint.txt`)\n")
    assert [r for r, _ in found] == ["K1"] and "lane4 3333333333 (recorded 2222222222)" in found[0][1], found
    # an earlier run's refs are set aside, as [E2] does
    assert k_rules(tree, head, cite + "- the earlier run's lane refs: lane3 1111111111, lane4 3333333333\n") == []


@pytest.mark.parametrize("named", ["label", "sha"])
def test_retrotool2_k2_base_and_tip_counts_swapped(tree, named):
    """(b) Valid: each count stated for the run whose output holds it. Invalid: BASE's count stated for the tip and the tip's for
    BASE. The run comes from the record's label, or from the sha in an older output's file name against the review range."""
    head = git(tree, "rev-parse", "HEAD")
    base = git(tree, "rev-parse", "HEAD~1")
    if named == "label":
        b, t = "m7-x-r1-devicelint-base.txt", "m7-x-r1-devicelint-tip.txt"
        rec(tree, b, "devicelint", "devicelint --range: 3 finding(s)", exit=1, label="base")
        rec(tree, t, "devicelint", "devicelint --range: 2 finding(s)", exit=1, label="tip")
    else:
        b, t = f"m7-x-r1-devicelint-head-{base[:10]}.txt", f"m7-x-r1-devicelint-head-{head[:10]}.txt"
        (tree / ".team" / b).write_text("devicelint --range: 3 finding(s)\n")
        (tree / ".team" / t).write_text("devicelint --range: 2 finding(s)\n")
    line = "- devicelint: {t} findings at tip and {b} findings at BASE (`.team/" + b + "`, `.team/" + t + "`)\n"
    assert k_rules(tree, head, line.format(t=2, b=3)) == []
    found = k_rules(tree, head, line.format(t=3, b=2))
    assert [r for r, _ in found] == ["K2"] and "swapped" in found[0][1], found


def test_retrotool2_k3_a_result_its_retained_output_contradicts(tree):
    """(c) Valid: the count and exit status the retained output holds. Invalid: another count; another exit status."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-formlint.txt", "formlint", "formlint: 2 functions in the range: findings", exit=1)
    at = "`.team/m7-x-r1-formlint.txt`"
    assert k_rules(tree, head, f"- formlint: `formlint: 2 functions in the range: findings` (exit 1; output {at})\n") == []
    found = k_rules(tree, head, f"- formlint: 0 functions in the range: clean (exit 1; output {at})\n")
    assert [r for r, _ in found] == ["K3"] and "states 0 for formlint" in found[0][1], found
    found = k_rules(tree, head, f"- formlint: 2 functions, exit 0 (output {at})\n")
    assert [r for r, _ in found] == ["K3"] and "recorded exit 1" in found[0][1], found
    # a count in another sentence of the line is about something else (the m7-stgsingle18fix2 report, the sweep)
    assert k_rules(tree, head, f"- formlint: rerun beside {at} (its 2 functions). That is 59 functions in all units.\n") == []
    # an older output without a record header gives no exit status: an exit stated for it is not checked
    (tree / ".team/m7-x-r1-formlint.txt").write_text("formlint: 2 functions in the range: findings\n")
    assert k_rules(tree, head, f"- formlint: 2 functions, exit 0 (output {at})\n") == []


def test_retrotool2_checksummary_lines_pass_reportlint(tree):
    """The helper's own lines, pasted, are silent: `checksummary run` retains the output, `summary` prints the line."""
    import checksummary
    head = git(tree, "rev-parse", "HEAD")
    cmd = [sys.executable, "-c", "print('extentlint --range: 2 hit(s)'); raise SystemExit(1)"]
    buf = __import__("io").StringIO()
    with __import__("contextlib").redirect_stdout(buf):
        assert checksummary.main(["run", "--task", "mml-m7-x-r1", "--check", "extentlint", "--tree", str(tree), "--", *cmd]) == 1
    line = buf.getvalue().strip()
    assert line.startswith("- extentlint: `extentlint --range: 2 hit(s)`") and "exit 1;" in line, line
    assert k_rules(tree, head, line + "\n") == []
    assert [r for r, _ in k_rules(tree, head, line.replace("exit 1;", "exit 0;") + "\n")] == ["K3"]


# m7-retrotool2fix r1 (retrotool2 review P2 #1): the recorded exit status is compared for every kind, not only the kinds with a
# count noun; a file-qualified pytest kind compares its `passed` count as `pytest` does
K3_KINDS = [("make pc-check", "pc-check: 226 files compile clean, lint: 69 sites acknowledged"),
            ("make hygiene", "chain_table: ok: the release-chain table matches the manifest"),
            ("git diff --check", ""),
            ("pytest test_checksummary test_reportlint", "197 passed in 12.99s")]


def k3_line(tree, check, out):
    """The canonical line `checksummary run --check CHECK` prints for a run whose output is OUT, exit 0."""
    import checksummary
    cmd = [sys.executable, "-c", f"print({out!r})" if out else "pass"]
    buf = __import__("io").StringIO()
    with __import__("contextlib").redirect_stdout(buf):
        assert checksummary.main(["run", "--task", "mml-m7-x-r1", "--check", check, "--tree", str(tree), "--", *cmd]) == 0
    return buf.getvalue().strip()


@pytest.mark.parametrize("check,out", K3_KINDS, ids=[k for k, _ in K3_KINDS])
def test_retrotool2fix_k3_exit_of_a_kind_without_a_count_noun(tree, check, out):
    """The reviewer's probe: the helper's canonical line for make pc-check, make hygiene, git diff --check and a qualified pytest
    run is silent; the same line with `exit 0;` changed to `exit 1;` gives K3 (before the fix it gave nothing)."""
    head = git(tree, "rev-parse", "HEAD")
    line = k3_line(tree, check, out)
    assert f"- {check}: " in line and "exit 0;" in line, line
    assert k_rules(tree, head, line + "\n") == []
    found = k_rules(tree, head, line.replace("exit 0;", "exit 1;") + "\n")
    assert [r for r, _ in found] == ["K3"] and f"states exit 1 for {check}" in found[0][1], found


def test_retrotool2fix_k3_qualified_pytest_count(tree):
    """A file-qualified pytest kind compares its count: `197 passed` is silent, `196 passed` gives K3."""
    head = git(tree, "rev-parse", "HEAD")
    line = k3_line(tree, *K3_KINDS[3])
    assert k_rules(tree, head, line + "\n") == []
    found = k_rules(tree, head, line.replace("`197 passed", "`196 passed") + "\n")
    assert [r for r, _ in found] == ["K3"] and "states 196 for pytest test_checksummary test_reportlint" in found[0][1], found


def test_retrotool2_e4_an_output_named_for_its_revision(ntree):
    """The m7-stgapply41fix r1 naming (`fakematch-head-<sha>.txt`): the output's run is its sha against the review range, so
    `head-<BASE sha>` is BASE's output, not the tip's; the swapped counts still fail."""
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    (ntree / f".team/fm-head-{base[:10]}.txt").write_text("fakematch --check: 3 finding(s)\n")
    (ntree / f".team/fm-head-{tip[:10]}.txt").write_text("fakematch --check: 2 finding(s)\n")
    fm = (f"- fakematch: {{t}} findings at tip and {{b}} findings at BASE (`.team/fm-head-{tip[:10]}.txt`, "
          f"`.team/fm-head-{base[:10]}.txt`)\n")
    assert e_rules(ntree, tip, good(base, tip, fm=fm.format(t=2, b=3))) == []
    assert [r for r, _ in e_rules(ntree, tip, good(base, tip, fm=fm.format(t=3, b=2)))] == ["E4"]


# --- m7-retrotool4 r1 (retro 2026-11-25 #3): [K4] [U1] [U2] [F1] paired controls, synthetic fixtures ---------------------------


def new_rules(tree, checks, brief=None, base=None, head=None, tested=True):
    """([(rule, text)] of the K4/K3/U1/U2/F1 findings, [(rule, text)] of the unchecked notes) for a report holding CHECKS."""
    head = head or git(tree, "rev-parse", "HEAD")
    base = base or git(tree, "rev-parse", "HEAD~1")
    p = report(tree, head, checks=f"Review range: `{base}..{head}`.\n{checks}", tested=tested)
    notes = []
    found = rp.lint_text(p.read_text(), brief, tree, report_path=p, notes=notes)
    return [(r, x) for r, _, x in found if r in ("K3", "K4", "U1", "U2", "F1")], [(r, x) for r, _, x in notes]


def test_retrotool4_k4_a_required_checks_exit_is_stated(tree):
    """Item 1 (retrotool2 review P2 #1): a required check's retained run that exited 1 must have its result stated, with or
    without a count. Failing: the report names the output with no exit, failure or count; or does not name it at all.
    Passing: the exit, a FAIL, or checksummary's own line. Without a brief nothing is required."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-make-hygiene.txt", "make hygiene", "chain_table: ok", exit=1, rev=head)
    brief = "Checks: `make hygiene`.\n"
    at = "`.team/m7-x-r1-make-hygiene.txt`"
    for bad in (f"- make hygiene: see {at}\n", "- nothing about it\n"):
        found, _ = new_rules(tree, bad, brief)
        assert [r for r, _ in found] == ["K4"] and "recorded exit 1, and no line states it" in found[0][1], found
    for good_line in (f"- make hygiene: exit 1 ({at})\n", f"- make hygiene: FAIL, inherited ({at})\n"):
        assert new_rules(tree, good_line, brief)[0] == []
    assert new_rules(tree, f"- make hygiene: see {at}\n", None)[0] == []


def test_retrotool4_k3_each_exit_binds_to_its_own_output(tree):
    """A sentence naming two outputs: each `exit N` is the output named last before it; `both exit N` is every one's."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-fm-base.txt", "fakematch", "fakematch --check: 3 finding(s)", exit=1, label="base")
    rec(tree, "m7-x-r1-fm-tip.txt", "fakematch", "fakematch --check: 3 finding(s)", exit=1, label="tip", rev=head)
    b, t = "`.team/m7-x-r1-fm-base.txt`", "`.team/m7-x-r1-fm-tip.txt`"
    assert new_rules(tree, f"- fakematch: BASE {b} exit 1, tip {t} exit 1\n")[0] == []
    assert new_rules(tree, f"- fakematch: 3 findings at BASE and at tip ({b}, {t}; both exit 1)\n")[0] == []
    found, _ = new_rules(tree, f"- fakematch: BASE {b} exit 1, tip {t} exit 0\n")
    assert [r for r, _ in found] == ["K3"] and "exit 0 for `.team/m7-x-r1-fm-tip.txt`" in found[0][1], found
    found, _ = new_rules(tree, f"- fakematch: 3 findings at BASE and at tip ({b}, {t}; both exit 0)\n")
    assert [r for r, _ in found] == ["K3", "K3"], found


@pytest.mark.parametrize("exit", [0, 1])
def test_retrotool4_u1_a_pass_its_retained_run_does_not_back(tree, exit):
    """Item 3a: `fakematch: PASS` with the tip's retained fakematch run exit 0 is silent; exit 1 is U1."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-fakematch.txt", "fakematch", "fakematch --check: 0 finding(s)", exit=exit, rev=head)
    found, _ = new_rules(tree, "- fakematch: PASS (`.team/m7-x-r1-fakematch.txt`)\n")
    assert [r for r, _ in found] == (["U1"] if exit else []), found
    if exit:
        assert "recorded exit 1" in found[0][1]


def test_retrotool4_u1_a_missing_run_of_a_required_check(tree):
    """Item 3a: a PASS for a check the brief requires and the task does not retain is U1 (the task keeps recorded runs); the same
    claim for a check the brief does not require, or at a revision with no run of a check it does not require, is unchecked."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-devicelint.txt", "devicelint", "devicelint --range: 0 finding(s)", rev=head)
    found, notes = new_rules(tree, "- make check: green\n- devicelint: 0 findings\n", "Checks: `make check`, devicelint.\n")
    assert [r for r, _ in found] == ["U1"] and "a check the brief requires" in found[0][1] and notes == [], (found, notes)
    found, notes = new_rules(tree, "- make check: green\n", "Checks: devicelint.\n")
    assert found == [] and len(notes) == 1 and "not a check the brief requires" in notes[0][1], (found, notes)
    found, notes = new_rules(tree, "- devicelint clean at BASE\n", "Checks: devicelint.\n")
    assert [r for r, _ in found] == ["U1"] and "is of BASE" in found[0][1], found
    found, notes = new_rules(tree, "- devicelint clean at BASE\n", "Checks: `make check`.\n")
    assert found == [] and "is of BASE" in notes[0][1], (found, notes)


def test_retrotool4_u1_without_recorded_runs_is_unchecked(tree):
    """A task from before the retained-run rule (no record header anywhere): its PASS claims are one unchecked note, no pass."""
    found, notes = new_rules(tree, "- make check: green\n- make pc-check: OK\n", "Checks: `make check`, `make pc-check`.\n")
    assert found == [] and len(notes) == 1 and notes[0][1].startswith("2 PASS claim(s)"), (found, notes)


def test_retrotool4_u1_a_negated_or_failed_word_is_no_pass(tree):
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-fakematch.txt", "fakematch", "fakematch --check: 2 finding(s)", exit=1, rev=head)
    for line in ("- fakematch: not clean (2 findings; exit 1)\n", "- fakematch: FAIL, then clean after the fix? no\n",
                 "- `make mergetests-range BASE=abc`: not run\n"):
        assert [r for r, _ in new_rules(tree, line)[0] if r == "U1"] == [], line


@pytest.mark.parametrize("exit", [0, 1])
def test_retrotool4_u1_a_committed_doc_line(tree, exit):
    """Item 3a, the m7-stgfamsw1 r1 case: a doc line the range added that names the task and says the check passes, against the
    tip's retained run; a doc line that does not name the task is not read."""
    base = git(tree, "rev-parse", "HEAD")
    (tree / "docs").mkdir()
    (tree / "docs/naming.md").write_text("| a | Applied by m7-x r1: renames (`tools/fakematch.py --check --range` passes) |\n"
                                         "| b | other: `make check` green |\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[docs] naming")
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-fakematch.txt", "fakematch", "fakematch --check: 0 finding(s)", exit=exit, rev=head)
    rec(tree, "m7-x-r1-make-check.txt", "make check", "make check: all 3 files byte-identical", exit=1, rev=head)
    found, _ = new_rules(tree, "- fakematch: see `.team/m7-x-r1-fakematch.txt` (exit 1)\n" if exit else "- none\n", base=base)
    u1 = [x for r, x in found if r == "U1"]
    assert len(u1) == exit and all(x.startswith("docs/naming.md:1: the committed line says") for x in u1), found


def chron_tree(tree):
    """BASE, TIP, and a commit SIDE on another line of history whose commit date is before both."""
    base, tip = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    side = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit-tree", f"{base}^{{tree}}", "-m", "side"],
                          cwd=tree, check=True, capture_output=True, text=True,
                          env={**__import__("os").environ, "GIT_COMMITTER_DATE": "2000-01-01T00:00:00Z"}).stdout.strip()
    return base[:10], tip[:10], side[:10]


@pytest.mark.parametrize("claim,bad", [
    ("`{b}` precedes `{t}`", False), ("`{t}` precedes `{b}`", True), ("`{b}`, then `{t}`", False), ("`{t}`, then `{b}`", True),
    ("`{t}` came after `{b}`", False), ("`{b}` came after `{t}`", True), ("`{t}` followed by `{b}`", True),
    ("`{b}` came first, `{t}` later", False), ("`{t}` came first, `{b}` later", True),
    ("`{t}` and `{t}` were committed **before** `{b}`, which first listed their files", True),
    ("`{b}` was committed before `{t}`, which first listed it", False),
    ("`{s}` precedes `{t}` (another line, by date)", False), ("`{t}` precedes `{s}` (another line, by date)", True),
    ("a copy saying `{t} precedes {b}` gives the finding", False), ("`{t}` precedes `{b}`, then `{t}` precedes `{b}`", True)])
def test_retrotool4_u2_chronology_against_history(tree, claim, bad):
    """Item 3b (the m7-mainname29 r1 case): a stated order of two commits is checked against ancestry, else commit date."""
    b, t, s = chron_tree(tree)
    found, _ = new_rules(tree, "- " + claim.format(b=b, t=t, s=s) + ".\n")
    assert [r for r, _ in found] == (["U2"] if bad else []), found          # one finding per pair of commits


def test_retrotool4_u2_what_cannot_be_checked_is_unchecked(tree):
    """`every extension preceded edits to its listed files` (the mainname29 sentence) names no commit: unchecked, not a pass;
    a bare `before each commit` is no chronology of two commits."""
    found, notes = new_rules(tree, "- every extension preceded edits to its listed files\n- make check before each commit\n")
    assert found == [] and [r for r, _ in notes if r == "U2"] == ["U2"] and "names 0 commit(s)" in notes[-1][1], notes


FARM_BRIEF = "Checks: `make check`; one `make pc-test-farm` on the final tip.\n"


def farm_line(rev):
    return f"pc-functest FARM: PASS (12 checks, 3 function(s); 1 job(s) in group(s) abc123de, 5 s wall, peak 9 MB, rev {rev[:12]})"


def test_retrotool4_f1_the_farm_run_is_of_the_final_tip(tree):
    """Item 4 (the m7-maincopy1 r1 case): a brief that requires a farm check needs a passing farm run of the tip, or of a
    commit with the tip's tree. Failing: the run of an earlier tip; a lane-tip delegation with no run. Passing: the tip's
    run, retained or quoted on `Tested:`; the run of a commit with the same tree."""
    base, head = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-farm.txt", "farm", farm_line(base), rev=base)
    found, _ = new_rules(tree, "- farm: `.team/m7-x-r1-farm.txt` (exit 0)\n", FARM_BRIEF)
    assert [r for r, _ in found] == ["F1"] and f"`.team/m7-x-r1-farm.txt` at {base[:10]}" in found[0][1], found
    assert new_rules(tree, "- farm\n", None)[0] == []                       # no brief: nothing required
    rec(tree, "m7-x-r1-farm.txt", "farm", farm_line(head), rev=head)
    assert new_rules(tree, "- farm: `.team/m7-x-r1-farm.txt` (exit 0)\n", FARM_BRIEF)[0] == []
    git(tree, "commit", "-q", "--allow-empty", "-m", "[docs] nothing")
    tip = git(tree, "rev-parse", "HEAD")
    assert new_rules(tree, "- farm: `.team/m7-x-r1-farm.txt` (exit 0)\n", FARM_BRIEF, base=base, head=tip)[0] == []


def test_retrotool4_f1_tested_line_forms(tree):
    head = git(tree, "rev-parse", "HEAD")
    deleg = f"Tested: {head} (make check, make pc-check; farm test: lane tip, orchestrator)\n"
    found, _ = new_rules(tree, deleg, FARM_BRIEF, tested=False)
    assert [r for r, _ in found] == ["F1"] and "hands it to the lane-tip test" in found[0][1], found
    quoted = f"Tested: {head} (make check; `{farm_line(head)}`)\n"
    assert new_rules(tree, quoted, FARM_BRIEF, tested=False)[0] == []
    dirty = f"Tested: {head} (make check; `{farm_line(head)[:-1]}+dirty)`)\n"
    assert [r for r, _ in new_rules(tree, dirty, FARM_BRIEF, tested=False)[0]] == ["F1"]


@pytest.mark.parametrize("worker,bad", [("memory cap 16384 MiB (systemd user scope, MemoryMax)", False),
                                        ("no memory cap (neither systemd-run --user --scope nor prlimit works)", True)])
def test_retrotool4_item5_a_failed_closed_run_is_no_pass(tree, worker, bad):
    """Item 5 (the m7-parpytest1 r1 case): a mergetests run that exited 0 without its memory cap failed closed: its `passed`
    line is U1, and a report that does not say so is K4 (its `exit 0` citing the failed-closed output is K3 too since
    m7-checksumjob1fix1); the capped run is silent."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-mergetests.txt", "make mergetests-range",
        f"mergetests: 8 xdist workers (-n 8 --dist loadgroup), {worker}\nmergetests: 3 test files passed (12 s)", rev=head)
    found, _ = new_rules(tree, "- make mergetests-range: `mergetests: 3 test files passed (12 s)` (exit 0; "
                               "`.team/m7-x-r1-mergetests.txt`)\n", "Checks: `make mergetests-range BASE=x`.\n")
    assert sorted(r for r, _ in found) == (["K3", "K4", "U1"] if bad else []), found


# --- m7-retrotool4fix r1 (retrotool4 review P2 #1, #2): exit claims with no output named; a PASS bound to the output it names ---


def test_retrotool4fix_k4_an_exit_claim_naming_no_output(tree):
    """Review P2 #1, the reviewer's probe: a discovered tip record of make hygiene exit 1 and a report that says only
    `- make hygiene: exit 0` (no output named, no count) is K4; `exit 1` is silent; with or without a brief. A claim about
    BASE is not compared with the tip's run."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-make-hygiene.txt", "make hygiene", "chain_table: ok", exit=1, rev=head)
    for brief in (None, "Checks: `make hygiene`.\n"):
        found, _ = new_rules(tree, "- make hygiene: exit 0\n", brief)
        assert [r for r, _ in found] == ["K4"] and "m7-x-r1-make-hygiene.txt` exit 1" in found[0][1], found
        assert new_rules(tree, "- make hygiene: exit 1\n", brief) == ([], [])
    assert new_rules(tree, "- make hygiene at BASE: exit 0\n")[0] == []


def test_retrotool4fix_k4_exit_claims_against_disagreeing_runs(tree):
    """Two tip records of one check that disagree (exit 1, exit 0): a stated exit one of them holds is an unchecked note (the
    line names neither); an exit neither holds is K4; a line naming one output is K3's, against that output alone."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-synthetic-one.txt", "make hygiene", "chain_table: ok", exit=1, rev=head)
    rec(tree, "m7-x-r1-synthetic-two.txt", "make hygiene", "chain_table: ok", exit=0, rev=head)
    found, notes = new_rules(tree, "- make hygiene: exit 0\n")
    assert found == [] and [r for r, _ in notes] == ["K4"] and "different exits" in notes[0][1], (found, notes)
    found, _ = new_rules(tree, "- make hygiene: exit 2\n")
    assert [r for r, _ in found] == ["K4"], found
    found, _ = new_rules(tree, "- make hygiene: exit 0 (`.team/m7-x-r1-synthetic-one.txt`)\n")
    assert [r for r, _ in found] == ["K3"], found
    assert new_rules(tree, "- make hygiene: exit 1 (`.team/m7-x-r1-synthetic-one.txt`)\n")[0] == []


def test_retrotool4fix_u1_a_pass_is_judged_against_the_output_it_names(tree):
    """Review P2 #2, the reviewer's mixed-outcome probe: two tip records of make hygiene, synthetic-one exit 1 and
    synthetic-two exit 0. Failing: `PASS (synthetic-one)`, also after a true `exit 1 (synthetic-one)` line. Passing:
    `PASS (synthetic-two)`. A PASS naming neither is an unchecked note while they disagree, a pass with the failed record
    gone, U1 with the passing one gone."""
    head = git(tree, "rev-parse", "HEAD")
    one, two = "`.team/m7-x-r1-synthetic-one.txt`", "`.team/m7-x-r1-synthetic-two.txt`"
    rec(tree, "m7-x-r1-synthetic-one.txt", "make hygiene", "chain_table: ok", exit=1, rev=head)
    rec(tree, "m7-x-r1-synthetic-two.txt", "make hygiene", "chain_table: ok", exit=0, rev=head)
    for bad in (f"- make hygiene: PASS ({one})\n", f"- make hygiene: exit 1 ({one})\n- make hygiene: PASS ({one})\n"):
        found, _ = new_rules(tree, bad)
        assert [r for r, _ in found] == ["U1"] and "the output it names, `.team/m7-x-r1-synthetic-one.txt`" in found[0][1], \
            (bad, found)
    assert new_rules(tree, f"- make hygiene: PASS ({two})\n") == ([], [])
    found, notes = new_rules(tree, "- make hygiene: PASS\n")
    assert found == [] and [r for r, _ in notes] == ["U1"] and "names neither" in notes[0][1], (found, notes)
    (tree / ".team/m7-x-r1-synthetic-one.txt").unlink()
    assert new_rules(tree, "- make hygiene: PASS\n") == ([], [])
    rec(tree, "m7-x-r1-synthetic-one.txt", "make hygiene", "chain_table: ok", exit=1, rev=head)
    (tree / ".team/m7-x-r1-synthetic-two.txt").unlink()
    found, _ = new_rules(tree, "- make hygiene: PASS\n")
    assert [r for r, _ in found] == ["U1"] and "recorded exit 1" in found[0][1], found


def test_retrotool4fix_u1_a_cited_failed_closed_run_is_no_pass(tree):
    """A failed-closed record is no pass even when another run of the check passed: citing it is U1, citing the other is not."""
    head = git(tree, "rev-parse", "HEAD")
    w = "mergetests: 8 xdist workers (-n 8 --dist loadgroup), {}\nmergetests: 3 test files passed (12 s)"
    rec(tree, "m7-x-r1-mt-uncapped.txt", "make mergetests-range", w.format("no memory cap (systemd-run and prlimit not found)"),
        rev=head)
    rec(tree, "m7-x-r1-mt-capped.txt", "make mergetests-range", w.format("memory cap 16384 MiB (systemd user scope, MemoryMax)"),
        rev=head)
    found, _ = new_rules(tree, "- make mergetests-range: PASS (`.team/m7-x-r1-mt-uncapped.txt`)\n")
    assert [r for r, _ in found] == ["U1"] and "failed closed" in found[0][1], found
    assert [r for r, _ in new_rules(tree, "- make mergetests-range: PASS (`.team/m7-x-r1-mt-capped.txt`)\n")[0]] == []


# --- m7-lane4harden1 r1 (retrotool4fix review P2 #1): cited exit claims K3 cannot resolve stay covered by K4 ---


def test_harden1_item3_continuation_and_basename_cited_exit_claims(tree):
    """Paired controls: a continuation-line citation (full path or basename) and a same-line basename citation cannot be
    resolved by K3, so K4 must check them: differing exit is K4, matching exit is silent."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-make-hygiene.txt", "make hygiene", "chain_table: ok", exit=0, rev=head)
    forms = [
        "- make hygiene: exit {n}\n  (`.team/m7-x-r1-make-hygiene.txt`)\n",
        "- make hygiene: exit {n} (`m7-x-r1-make-hygiene.txt`)\n",
        "- make hygiene: exit {n}\n  (`m7-x-r1-make-hygiene.txt`)\n",
    ]
    for tpl in forms:
        found, notes = new_rules(tree, tpl.format(n=1))
        assert [r for r, _ in found] == ["K4"] and "m7-x-r1-make-hygiene.txt` exit 0" in found[0][1], (tpl, found, notes)
        assert new_rules(tree, tpl.format(n=0)) == ([], []), tpl


def test_harden1_item3_cited_exit_picks_the_named_run_among_disagreeing_runs(tree):
    """With two tip runs that disagree (exit 1 vs exit 0), a continuation-line basename citation judges against the cited
    run alone: false exit is K4, matching exit is silent."""
    head = git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-hyg-fail.txt", "make hygiene", "chain_table: ok", exit=1, rev=head)
    rec(tree, "m7-x-r1-hyg-ok.txt", "make hygiene", "chain_table: ok", exit=0, rev=head)
    found, _ = new_rules(tree, "- make hygiene: exit 0\n  (`m7-x-r1-hyg-fail.txt`)\n")
    assert [r for r, _ in found] == ["K4"] and "m7-x-r1-hyg-fail.txt` exit 1" in found[0][1], found
    assert new_rules(tree, "- make hygiene: exit 1\n  (`m7-x-r1-hyg-fail.txt`)\n") == ([], [])


# --- m7-retrotool5 r1: T1/T2 later-task HEAD moves, F1 no-code ranges, U2 all-digit short shas ---


def _head_lint(report, brief, tree):
    # Legacy moving-HEAD checks remain covered through the explicit override.
    return rp.lint_text(report.read_text(), brief, tree, report_path=report,
                        revision=git(tree, "rev-parse", "HEAD"))


def _range_report(tree, base, tip, checks="- make check: OK\n"):
    text = (f"# m7-x r1 report\n## Summary\n- done\nReview range: `{base}..{tip}`\n"
            f"## Checks\n{checks}\nTested: {tip} (make check)\nSTATUS: DONE\n")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(text)
    return p


def test_retrotool5_t1_t2_moved_by_later_task(tree, capsys):
    """Control (a): tip + Step 0 master merge + commits naming a later task -> submitted-tip selection, no T1/T2 finding, exit 0."""
    base, tip = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    p = _range_report(tree, base, tip)
    git(tree, "checkout", "-qb", "lane4", tip)
    git(tree, "branch", "-f", "master", base)
    git(tree, "checkout", "-q", "master")
    (tree / "master_file.txt").write_text("from master\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[docs] unrelated master commit")
    git(tree, "checkout", "-q", "lane4")
    git(tree, "merge", "--no-ff", "--no-edit", "-q", "master")
    (tree / "other.txt").write_text("later\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[docs] Claim m7-other r1: later work")
    (tree / "other.txt").write_text("later 2\n")
    git(tree, "commit", "-qam", "[tools] m7-other r1: finish later work")
    assert rp.lint_text(p.read_text(), None, tree, report_path=p) == []
    rc = rp.main([str(p)])
    out = capsys.readouterr().out
    assert rc == 0, out
    assert f"[revision] judging submitted tip {tip}" in out, out
    assert "[T1-info]" not in out, out
    assert "reportlint: 0 findings" in out, out


def test_retrotool5_t1_t2_own_task_merge_is_finding(tree, capsys):
    """P2 #1 control: a merge whose subject names the report's own task never suppresses T1/T2."""
    base, tip = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    branch = git(tree, "rev-parse", "--abbrev-ref", "HEAD")
    p = _range_report(tree, base, tip)
    git(tree, "checkout", "-qb", "own-fix-side", base)
    (tree / "own_side.txt").write_text("own fix\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] m7-x r1: side fix")
    git(tree, "checkout", "-q", branch)
    git(tree, "merge", "--no-ff", "-m", "[tools] m7-x r1: merge own-task fix", "-q", "own-fix-side")
    found = rp.lint_text(p.read_text(), None, tree, report_path=p)
    assert sorted(rules(found)) == ["T1", "T2"], found
    rc = rp.main([str(p)])
    out = capsys.readouterr().out
    assert rc == 1 and "[T1-info]" not in out, out


def test_retrotool5_t1_t2_own_task_commit_is_finding(tree, capsys):
    """Control (b): valid later-task move first gives [T1-info] + exit 0, then an own-task commit restores T1/T2."""
    base, tip = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    p = _range_report(tree, base, tip)
    (tree / "other.txt").write_text("later\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] m7-other r1: later work")
    assert rp.lint_text(p.read_text(), None, tree, report_path=p) == []
    rc_ok = rp.main([str(p)])
    out_ok = capsys.readouterr().out
    assert rc_ok == 0 and "[revision] judging submitted tip" in out_ok, out_ok
    (tree / "a.txt").write_text("three\n")
    git(tree, "commit", "-qam", "[tools] m7-x r1: extra edit after report")
    found = rp.lint_text(p.read_text(), None, tree, report_path=p)
    assert sorted(rules(found)) == ["T1", "T2"], found
    rc = rp.main([str(p)])
    out = capsys.readouterr().out
    assert rc == 1 and "[T1-info]" not in out, out


def test_retrotool5_t1_t2_unprefixed_commit_is_finding(tree, capsys):
    """Control (c): valid later-task move first gives [T1-info] + exit 0, then an unprefixed commit restores T1/T2."""
    base, tip = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    p = _range_report(tree, base, tip)
    (tree / "other.txt").write_text("later\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] m7-other r1: later work")
    assert rp.lint_text(p.read_text(), None, tree, report_path=p) == []
    rc_ok = rp.main([str(p)])
    out_ok = capsys.readouterr().out
    assert rc_ok == 0 and "[revision] judging submitted tip" in out_ok, out_ok
    (tree / "a.txt").write_text("three\n")
    git(tree, "commit", "-qam", "[tools] stray tweak with no task id")
    found = rp.lint_text(p.read_text(), None, tree, report_path=p)
    assert sorted(rules(found)) == ["T1", "T2"], found
    rc = rp.main([str(p)])
    out = capsys.readouterr().out
    assert rc == 1 and "[T1-info]" not in out, out


def test_retrotool5_t1_t2_tip_not_ancestor_is_finding(tree, capsys):
    """Control (d): ancestor tip moved by later task gives [T1-info] + exit 0; non-ancestor tip keeps T1/T2."""
    base, tip = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    branch = git(tree, "rev-parse", "--abbrev-ref", "HEAD")
    git(tree, "checkout", "-qb", "side-tip", base)
    (tree / "side.txt").write_text("side\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] m7-x r1: side commit")
    side_tip = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-q", branch)
    (tree / "other.txt").write_text("later\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] m7-other r1: later work")
    p_ok = _range_report(tree, base, tip)
    assert rp.lint_text(p_ok.read_text(), None, tree, report_path=p_ok) == []
    rc_ok = rp.main([str(p_ok)])
    out_ok = capsys.readouterr().out
    assert rc_ok == 0 and "[revision] judging submitted tip" in out_ok, out_ok
    p = _range_report(tree, base, side_tip)
    found = rp.lint_text(p.read_text(), None, tree, report_path=p)
    assert sorted(rules(found)) == ["T1", "T2"], found
    rc = rp.main([str(p)])
    out = capsys.readouterr().out
    assert rc == 1 and "[T1-info]" not in out, out


def test_retrotool5_f1_no_code_range_vs_code_range(tree):
    """A report-only waiver never drops the brief obligation, including on docs/tools-only ranges."""
    base = git(tree, "rev-parse", "HEAD")
    (tree / "docs").mkdir()
    (tree / "tools").mkdir()
    (tree / "config").mkdir()
    (tree / "docs/notes.md").write_text("notes\n")
    (tree / "tools/helper.py").write_text("x = 1\n")
    (tree / "config/lint_accepted.yaml").write_text("accepted: []\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[docs] docs/tools/lint registry only")
    tip_nocode = git(tree, "rev-parse", "HEAD")
    # m7-lintcarry1: only the brief authorizes skipping a required farm item.
    found, _ = new_rules(tree, "- farm: no farm run is needed (docs/tools only)\n", FARM_BRIEF, base=base, head=tip_nocode)
    assert [r for r, _ in found] == ["F1"], found
    waived = FARM_BRIEF + "\nNO FARM ITEM in this round: drop that check."
    assert new_rules(tree, "- farm: omitted\n", waived, base=base, head=tip_nocode)[0] == []
    # Without the no-farm sentence, F1 still fires
    found_silent, _ = new_rules(tree, "- make check: OK\n", FARM_BRIEF, base=base, head=tip_nocode)
    assert [r for r, _ in found_silent] == ["F1"], found_silent
    # Control (f): range touching one src/ file -> F1 as before even with the no-farm sentence
    (tree / "src/main").mkdir(parents=True)
    (tree / "src/main/foo.c").write_text("int foo(void) { return 0; }\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[main] add foo.c")
    tip_src = git(tree, "rev-parse", "HEAD")
    found_src, _ = new_rules(tree, "- farm: no farm run is needed\n", FARM_BRIEF, base=base, head=tip_src)
    assert [r for r, _ in found_src] == ["F1"], found_src
    # Build config change (config/compilers.yaml) also still requires F1
    (tree / "config/compilers.yaml").write_text("units: {}\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] touch build config")
    tip_cfg = git(tree, "rev-parse", "HEAD")
    found_cfg, _ = new_rules(tree, "- farm: no farm run is needed\n", FARM_BRIEF, base=tip_src, head=tip_cfg)
    assert [r for r, _ in found_cfg] == ["F1"], found_cfg


def test_retrotool5_f1_rename_out_of_code_requires_farm(tree):
    """P2 #2 control: moving src/main/foo.c to docs/foo.c still counts as code and requires F1."""
    (tree / "src/main").mkdir(parents=True)
    (tree / "docs").mkdir(exist_ok=True)
    (tree / "src/main/foo.c").write_text("int foo(void) { return 0; }\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[main] add foo.c")
    base = git(tree, "rev-parse", "HEAD")
    git(tree, "mv", "src/main/foo.c", "docs/foo.c")
    git(tree, "commit", "-qm", "[docs] move foo.c out of src")
    tip = git(tree, "rev-parse", "HEAD")
    found, _ = new_rules(tree, "- farm: no farm run is needed\n", FARM_BRIEF, base=base, head=tip)
    assert [r for r, _ in found] == ["F1"], found


def _digit_commit(tree, parent, tree_sha, ts):
    """Create a real commit in TREE whose 7-char short sha is all digits."""
    n = 0
    while True:
        body = (f"tree {tree_sha}\nparent {parent}\n"
                f"author t <t@t> {ts} +0000\ncommitter t <t@t> {ts} +0000\n\ndigit-sha {n}\n").encode()
        sha = hashlib.sha1(f"commit {len(body)}\0".encode() + body).hexdigest()
        if sha[:7].isdigit():
            written = subprocess.run(["git", "hash-object", "-t", "commit", "-w", "--stdin"],
                                     cwd=tree, input=body, check=True, capture_output=True).stdout.decode().strip()
            assert written == sha
            return sha
        n += 1


def test_retrotool5_u2_all_digit_short_sha(tree):
    """Item 4 control: all-digit 7-char commit shas are resolved by U2; non-commit numbers stay unresolved."""
    head = git(tree, "rev-parse", "HEAD")
    tree_sha = git(tree, "rev-parse", "HEAD^{tree}")
    c1 = _digit_commit(tree, head, tree_sha, 1700000100)
    c2 = _digit_commit(tree, c1, tree_sha, 1700000200)
    git(tree, "reset", "--hard", "-q", c2)
    b7, t7 = c1[:7], c2[:7]
    assert b7.isdigit() and t7.isdigit()
    found_bad, _ = new_rules(tree, f"- `{t7}` precedes `{b7}`.\n", base=c1, head=c2)
    assert [r for r, _ in found_bad] == ["U2"], found_bad
    found_ok, _ = new_rules(tree, f"- `{b7}` precedes `{t7}`.\n", base=c1, head=c2)
    assert [r for r, _ in found_ok] == [], found_ok
    found_num, _ = new_rules(tree, "- `98765432` precedes `12345678`.\n", base=c1, head=c2)
    assert [r for r, _ in found_num] == [], found_num


# --- m7-retrotool7 r1 (retro 2026-11-26 #1): regression pairs for the controls the last reviews exposed. Each test holds a
# failing control (BASE's tool missed it) and a clean control (no finding before or after). ---


def g_rules(tree, base, tip, brief=None, checks="- make check: OK\n", rules=("G1", "G2", "A1", "K5")):
    """([(rule, text)] findings, [(rule, text)] unchecked notes) of RULES for a report whose review range is BASE..TIP."""
    p = _range_report(tree, base, tip, checks)
    notes = []
    found = rp.lint_text(p.read_text(), brief, tree, report_path=p, notes=notes)
    return [(r, x) for r, _, x in found if r in rules], [(r, x) for r, x in ((r, x) for r, _, x in notes) if r in rules]


def _commit(tree, path, text, msg):
    (tree / path).parent.mkdir(parents=True, exist_ok=True)
    (tree / path).write_text(text)
    git(tree, "add", "--", path)
    git(tree, "commit", "-qm", msg)
    return git(tree, "rev-parse", "HEAD")


@pytest.mark.parametrize("check,line", [
    ("fakematch", "fakematch --check: 2 finding(s)"),
    ("devicelint", "devicelint --range: 3 finding(s)"),
    ("make pc-check", "pc-check: FAIL"),
    ("farm", "pc-functest FARM: FAIL (40 checks, rev 0123456789, groups abcdef12)"),
])
def test_retrotool7_class1_cited_pass_and_exit_against_the_result_line(tree, check, line):
    """Class 1 (retrotool4 review :1/:5, retrotool4fix :1): a PASS or `exit 0` claim must agree with the cited output's exit
    code and its result line. Failing control (BASE silent): the output recorded exit 0 (a `| tail` pipeline) but its result
    line reports findings or FAIL. Clean control: the same claims against an output whose result line passed."""
    head = git(tree, "rev-parse", "HEAD")
    name = f"m7-x-r1-{check.replace(' ', '-')}.txt"
    at = f"`.team/{name}`"
    rec(tree, name, check, line, exit=0, rev=head)
    word = {"farm": "make pc-test-farm", "make pc-check": "make pc-check"}.get(check, check)
    found, _ = new_rules(tree, f"- {word}: PASS ({at})\n")
    assert [r for r, _ in found] == ["U1"] and "result line" in found[0][1], found
    found, _ = new_rules(tree, f"- {word}: exit 0 ({at})\n")
    assert [r for r, _ in found] in (["K3"], ["K4"]) and "result line" in found[0][1], found
    found, _ = new_rules(tree, f"- {word}: exit 0\n  ({at})\n")
    assert [r for r, _ in found] == ["K4"] and "result line" in found[0][1], found
    clean = {"fakematch": "fakematch --check: 0 finding(s)", "devicelint": "devicelint --range: 0 finding(s)",
             "make pc-check": "pc-check: 226 files compile clean",
             "farm": "pc-functest FARM: PASS (40 checks, rev 0123456789, groups abcdef12)"}[check]
    rec(tree, name, check, clean, exit=0, rev=head)
    for good in (f"- {word}: PASS ({at})\n", f"- {word}: exit 0 ({at})\n", f"- {word}: exit 0\n  ({at})\n"):
        assert [r for r, _ in new_rules(tree, good)[0]] == [], good



# m7-retrotool7fix r1 (retrotool7 review P2): a sentence citing two or more outputs binds each stated `exit 0` to its output(s)
# (the one named last before it; `both`/`all`/`each exit 0`: every one), and each bound output's result line is checked too
# (`make hygiene` has no summary line of its own, so `line_failure` has no result line to read: it is a passing target here)
MULTI_FAIL = {"make pc-check": "pc-check: FAIL", "devicelint": "devicelint --range: 3 finding(s)"}
MULTI_PASS = {"make pc-check": "pc-check: 226 files compile clean", "make hygiene": "chain_table: ok",
              "devicelint": "devicelint --range: 0 finding(s)"}


def _multi(tree, failing):
    """Retained exit-0 outputs of pc-check, hygiene and devicelint; those in FAILING carry a failing result line."""
    head = git(tree, "rev-parse", "HEAD")
    at = {}
    for check in MULTI_PASS:
        name = f"m7-x-r1-{check.replace(' ', '-')}.txt"
        rec(tree, name, check, (MULTI_FAIL if check in failing else MULTI_PASS)[check], exit=0, rev=head)
        at[check] = f"`.team/{name}`"
    return at


def _k3s(found):
    return sorted(x.split("`")[1] for r, x in found if r == "K3")


@pytest.mark.parametrize("first,second,failing", [
    ("make pc-check", "make hygiene", "make pc-check"),   # the review's probe: the first of two fails
    ("make pc-check", "devicelint", "devicelint"),        # the second of two fails
])
def test_retrotool7fix_one_of_two_cited_outputs_against_its_result_line(tree, first, second, failing):
    """Failing control (BASE silent, retained run): `A exit 0, B exit 0` where one of the two outputs recorded exit 0 but its
    result line says FAIL or reports findings -> one K3 naming that output. Clean control: both result lines pass -> none."""
    at = _multi(tree, {failing})
    line = f"- {first} {at[first]} exit 0, {second} {at[second]} exit 0\n"
    found, _ = new_rules(tree, line)
    assert [r for r, _ in found] == ["K3"] and "result line" in found[0][1], found
    assert _k3s(found) == [at[failing].strip("`")], found
    _multi(tree, set())
    assert new_rules(tree, line)[0] == []


@pytest.mark.parametrize("form", ["both", "all", "each"])
def test_retrotool7fix_all_of_n_cited_outputs_against_their_result_lines(tree, form):
    """Failing control (BASE silent, retained run): `A, B and C: all exit 0` (`both` over two) where one of the outputs recorded
    exit 0 but its result line reports findings or FAIL -> one K3 naming it, the passing outputs none. Clean control: every
    result line passes -> no finding."""
    names = ["make pc-check", "devicelint"] if form == "both" else list(MULTI_PASS)
    failing = "devicelint" if form != "all" else "make pc-check"
    at = _multi(tree, {failing})
    cited = " and ".join(f"{n} {at[n]}" for n in names) if form == "both" else \
        f"make pc-check {at['make pc-check']}, make hygiene {at['make hygiene']} and devicelint {at['devicelint']}"
    line = f"- {cited}: {form} exit 0\n"
    found, _ = new_rules(tree, line)
    assert [r for r, _ in found] == ["K3"] and "result line" in found[0][1], found
    assert _k3s(found) == [at[failing].strip("`")], found
    _multi(tree, set())
    assert new_rules(tree, line)[0] == []


def _lanes(tree):
    """master and lane4 at the fixture's HEAD, plus a lane6 branch with one commit; lane4 checked out. -> BASE (lane4's start)."""
    base = git(tree, "rev-parse", "HEAD")
    git(tree, "checkout", "-qb", "lane6", base)
    git(tree, "branch", "-f", "master", base)
    _commit(tree, "lane6.txt", "lane6 work\n", "[tools] m7-y r1: lane6 work")
    git(tree, "checkout", "-q", "master")
    _commit(tree, "master_file.txt", "from master\n", "[docs] a master commit")
    git(tree, "checkout", "-qb", "lane4", base)
    _commit(tree, "own.txt", "own\n", "[tools] m7-x r1: the work")
    return base


def test_retrotool7_class2_merges_in_the_range(tree):
    """Class 2 (retrotool5 review :3): a merge commit in BASE..TIP that is not a Step 0 / permitted master merge is [G1].
    Failing controls (BASE silent): merging another lane's branch; an own-task merge of a side branch; another lane's branch
    under a forged `Merge branch 'master'` subject. Clean control: a Step 0 master merge, under git's subject or another."""
    base = _lanes(tree)
    start = git(tree, "rev-parse", "HEAD")
    for subject in ("Merge lane6 at 1234567", "[tools] m7-x r1: merge own-task fix", "Merge branch 'master' into lane4"):
        git(tree, "reset", "-q", "--hard", start)
        git(tree, "merge", "-q", "--no-ff", "lane6", "-m", subject)
        tip = _commit(tree, "own2.txt", "more\n", "[tools] m7-x r1: more")
        found, _ = g_rules(tree, base, tip)
        assert [r for r, _ in found] == ["G1"] and "not a Step 0 master merge" in found[0][1], (subject, found)
    for subject in ("Merge branch 'master' into lane4", "[docs] m7-x r1: Step 0 master merge"):
        git(tree, "reset", "-q", "--hard", start)
        git(tree, "merge", "-q", "--no-ff", "master", "-m", subject)
        tip = _commit(tree, "own2.txt", "more\n", "[tools] m7-x r1: more")
        assert g_rules(tree, base, tip) == ([], []), subject


@pytest.mark.parametrize("case", ["authorized", "unauthorized", "mismatched_parent", "report_only"])
def test_reportlintg1_brief_merge_authorization_pair(tree, case):
    """Every pair accepts an exact brief authorization and rejects a corresponding unsafe control.

    Synthetic Git history only: no game inputs. The accepted half fails with BASE's G1.
    """
    base = _lanes(tree)
    parent = git(tree, "rev-parse", "lane6")
    git(tree, "merge", "-q", "--no-ff", "lane6", "-m", "Merge branch 'master' into lane4")
    tip = git(tree, "rev-parse", "HEAD")
    # A later branch move cannot change what the authorization identifies.
    git(tree, "branch", "-f", "lane6", base)
    authorization = f"Authorized merge: {parent} (take the requested tooling fix)"
    brief = "# Task m7-x\n" + authorization + "\n"
    p = _range_report(tree, base, tip)
    infos = []
    found = rp.lint_text(p.read_text(), brief, tree, report_path=p, infos=infos, revision=git(tree, "rev-parse", "HEAD"))
    assert not [x for x in found if x[0] == "G1"], found
    assert any("[G1-info]" in x and "brief line 2" in x and authorization in x for x in infos), infos

    if case == "authorized":
        # Full and unambiguous short commit SHAs are both accepted; the reason is required.
        short = authorization.replace(parent, parent[:10])
        assert g_rules(tree, base, tip, "# Task m7-x\n" + short + "\n", rules=("G1",)) == ([], [])
        bad_brief = f"# Task m7-x\nAuthorized merge: {parent}\n"
        report_line = ""
    elif case == "unauthorized":
        bad_brief, report_line = "# Task m7-x\n", ""
    elif case == "mismatched_parent":
        wrong = git(tree, "rev-parse", "master")
        bad_brief = f"# Task m7-x\nAuthorized merge: {wrong} (different parent)\n"
        report_line = ""
    else:
        bad_brief, report_line = "# Task m7-x\n", authorization + "\n"
    found, notes = g_rules(tree, base, tip, bad_brief, checks=report_line, rules=("G1",))
    assert len(found) == 1 and found[0][0] == "G1" and parent[:10] in found[0][1], found
    assert notes == []


@pytest.mark.parametrize("shape", ["fenced", "quoted", "branch", "prose", "empty_reason", "unclosed_fence"])
def test_reportlintg1_only_exact_executable_brief_line(tree, shape):
    base = _lanes(tree)
    parent = git(tree, "rev-parse", "lane6")
    git(tree, "merge", "-q", "--no-ff", "lane6", "-m", "merge tooling")
    tip = git(tree, "rev-parse", "HEAD")
    line = f"Authorized merge: {parent} (requested fix)"
    brief = {
        "fenced": f"```text\n{line}\n```\n",
        "quoted": f"> {line}\n",
        "branch": "Authorized merge: lane6 (requested fix)\n",
        "prose": f"Example: {line}\n",
        "empty_reason": f"Authorized merge: {parent} ()\n",
        "unclosed_fence": f"```text\n{line}\n",
    }[shape]
    # The valid control also makes each boundary a BASE-fail / tip-pass pair.
    assert g_rules(tree, base, tip, line + "\n", rules=("G1",)) == ([], [])
    found, _ = g_rules(tree, base, tip, brief, rules=("G1",))
    assert [r for r, _ in found] == ["G1"], found


def _protected(tree):
    """BASE with config/foo.yaml (read by configure.py), docs/claims.md and a functest fixture registered in main.c."""
    (tree / "config").mkdir()
    (tree / "config/foo.yaml").write_text("a: 1\n")
    (tree / "configure.py").write_text('FOO = "config/foo.yaml"\n')
    (tree / "docs").mkdir()
    (tree / "docs/claims.md").write_text("| lane | scope | state |\n")
    (tree / "docs/claims-archive.md").write_text("| lane | scope | state |\n")   # m7-claimsarch1
    (tree / "src/pc/functest").mkdir(parents=True)
    (tree / "src/pc/functest/st05_func_80122C34.c").write_text("int functest_st05_func_80122C34(void) { return 0; }\n")
    (tree / "src/pc/functest/main.c").write_text('{"st05_func_80122C34", functest_st05_func_80122C34},\n{"other", functest_other},\n')
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base: protected files")
    return git(tree, "rev-parse", "HEAD")


def test_retrotool7_class3_rename_out_of_protected_paths(tree):
    """Class 3 (retrotool5 review :5): a rename in the range that moves a file out of `config/`, `docs/claims.md` or the
    functest list without the matching table update is [G2]. Failing controls (BASE silent): config/foo.yaml moved to tools/
    with configure.py still naming it; docs/claims.md moved away; a registered functest fixture moved to docs/ with its
    registry row kept. Clean controls: the same moves with the table updated, and renames inside the protected path."""
    base = _protected(tree)
    moves = [
        ("config/foo.yaml", "tools/foo.yaml", ("configure.py", 'FOO = "tools/foo.yaml"\n')),
        ("docs/claims.md", "docs/old-claims.md", None),
        ("docs/claims-archive.md", "docs/old-claims-archive.md", None),            # m7-claimsarch1
        ("src/pc/functest/st05_func_80122C34.c", "docs/st05_func_80122C34.c",
         ("src/pc/functest/main.c", '{"other", functest_other},\n')),
    ]
    for old, new, fix in moves:
        git(tree, "reset", "-q", "--hard", base)
        (tree / new).parent.mkdir(parents=True, exist_ok=True)
        git(tree, "mv", old, new)
        git(tree, "commit", "-qm", "[tools] m7-x r1: move")
        tip = git(tree, "rev-parse", "HEAD")
        found, _ = g_rules(tree, base, tip)
        assert [r for r, _ in found] == ["G2"] and old in found[0][1], (old, found)
        if fix:
            (tree / fix[0]).write_text(fix[1])
            tip = _commit(tree, fix[0], fix[1], "[tools] m7-x r1: table update")
            assert g_rules(tree, base, tip) == ([], []), old
    # the path-joined form tools and tests use (`ROOT / "config" / "foo.yaml"`): the same pair
    git(tree, "reset", "-q", "--hard", base)
    _commit(tree, "tools/read.py", 'X = ROOT / "config" / "foo.yaml"\n', "[tools] a reader")
    joined = git(tree, "rev-parse", "HEAD")
    (tree / "tools").mkdir(exist_ok=True)
    git(tree, "mv", "config/foo.yaml", "tools/foo.yaml")
    _commit(tree, "configure.py", 'FOO = "tools/foo.yaml"\n', "[tools] m7-x r1: move")
    found, _ = g_rules(tree, joined, git(tree, "rev-parse", "HEAD"))
    assert [r for r, _ in found] == ["G2"] and "tools/read.py" in found[0][1], found
    tip = _commit(tree, "tools/read.py", 'X = ROOT / "tools" / "foo.yaml"\n', "[tools] m7-x r1: reader follows")
    assert g_rules(tree, joined, tip) == ([], [])
    for old, new in (("config/foo.yaml", "config/bar.yaml"),
                     ("src/pc/functest/st05_func_80122C34.c", "src/pc/functest/st05_St05_defer_free.c")):
        git(tree, "reset", "-q", "--hard", base)
        git(tree, "mv", old, new)
        git(tree, "commit", "-qm", "[tools] m7-x r1: rename inside")
        assert g_rules(tree, base, git(tree, "rev-parse", "HEAD")) == ([], []), old


def test_retrotool7_class4_exact_acceptance_file_sets(tree):
    """Class 4 (retrotool4 review :9): a brief that names the exact files a task may touch flags a range touching others ([A1]).
    Failing control (BASE silent): `Exact files:` lists tools/x.py and tests/test_x.py, the range also edits a.txt. Clean
    controls: the range keeps to the list (plus the task's docs/claims.md row); a directory entry covers its files. A list
    that cannot be parsed reliably (no path, or a plain `Files:` line that may not be exhaustive) is an unchecked note."""
    base = git(tree, "rev-parse", "HEAD")
    _commit(tree, "tools/x.py", "x = 1\n", "[tools] m7-x r1: x")
    _commit(tree, "tests/test_x.py", "def test(): pass\n", "[tools] m7-x r1: test")
    _commit(tree, "docs/claims.md", "| decomp | m7-x r1 | released |\n", "[docs] claim")
    _commit(tree, "docs/claims-archive.md", "| decomp | m7-w r1 | released |\n", "[docs] claims: sweep")  # m7-claimsarch1
    clean = git(tree, "rev-parse", "HEAD")
    tip = _commit(tree, "a.txt", "stray\n", "[tools] m7-x r1: stray edit")
    exact = "Exact files: `tools/x.py`, `tests/test_x.py`.\nChecks: `make check`.\n"
    found, _ = g_rules(tree, base, tip, exact)
    assert [r for r, _ in found] == ["A1"] and found[0][1].split("also change ")[1].startswith("a.txt:"), found
    assert g_rules(tree, base, clean, exact) == ([], [])
    assert g_rules(tree, base, tip, "**Files (exact):** `tools/`, `tests/test_x.py`, `a.txt`.\n") == ([], [])
    found, notes = g_rules(tree, base, tip, "Exact files: the ones the last review names.\n")
    assert found == [] and [r for r, _ in notes] == ["A1"] and "cannot be parsed" in notes[0][1], (found, notes)
    found, notes = g_rules(tree, base, tip, "Files: `tools/x.py`, `tests/test_x.py` (no other lane touches them).\n")
    assert found == [] and [r for r, _ in notes] == ["A1"] and "a.txt" in notes[0][1], (found, notes)
    assert g_rules(tree, base, clean, "Files: `tools/x.py`, `tests/test_x.py`.\n") == ([], [])
    assert g_rules(tree, base, tip, "**Files:** take a function only in a file no other lane claims.\n") == ([], [])


def test_retrotool7_class5_lane_refs_of_the_final_tips_run(tree):
    """Class 5 (stgapply71 review :5; stale-tip diagnostics, lane4harden1 review :5/:7): the report's lane refs must be the
    final tip's run's. Failing controls (BASE silent): a lane-refs line naming no output whose refs are only an earlier
    (BASE) run's; one line attributing its refs to every retained record while the records disagree. Clean controls: the
    tip run's refs; refs marked as an earlier run's; the every-record line when the records agree."""
    base, head = git(tree, "rev-parse", "HEAD~1"), git(tree, "rev-parse", "HEAD")
    rec(tree, "m7-x-r1-make-check-base.txt", "make check", "make check: all 9 files byte-identical", label="base", rev=base,
        refs="lane3 aaaaaaa111, lane4 bbbbbbb222")
    rec(tree, "m7-x-r1-make-check.txt", "make check", "make check: all 9 files byte-identical", rev=head,
        refs="lane3 ccccccc333, lane4 ddddddd444")
    rec(tree, "m7-x-r1-make-hygiene.txt", "make hygiene", "chain_table: ok", rev=head, refs="lane3 ccccccc333, lane4 ddddddd444")
    stale = "- lane refs: lane3 aaaaaaa111, lane4 bbbbbbb222\n"
    found, _ = g_rules(tree, base, head, checks=stale)
    assert [r for r, _ in found] == ["K5"] and "aaaaaaa111" in found[0][1], found
    for good in ("- lane refs: lane3 ccccccc333, lane4 ddddddd444\n",
                 "- the earlier run's lane refs: lane3 aaaaaaa111, lane4 bbbbbbb222\n",
                 "- the lane refs of every retained record above: lane3 ccccccc333, lane4 ddddddd444 (tip runs)\n"):
        assert g_rules(tree, base, head, checks=good) == ([], []), good
    rec(tree, "m7-x-r1-make-hygiene.txt", "make hygiene", "chain_table: ok", rev=head, refs="lane3 eeeeeee555, lane4 ddddddd444")
    for every in ("- the lane refs of every retained record above: lane3 ccccccc333, lane4 ddddddd444\n",
                  "- lane refs: lane3 ccccccc333, lane4 ddddddd444; all retained runs share these refs\n"):
        found, _ = g_rules(tree, base, head, checks=every)
        assert [r for r, _ in found] == ["K5"] and "eeeeeee555" in found[0][1], (every, found)
    # the false-positive run's m7-stgfam5plus6 r1 report:104 form: one tip run's refs, each output keeping its own snapshot
    assert g_rules(tree, base, head, checks="Lane refs: lane3 ccccccc333, lane4 ddddddd444. Each canonical output above "
                                            "records its actual snapshot; refs changed during this run.\n") == ([], [])


def test_findings_say_what_to_change(tree):
    """m7-reportfill1 (user 2026-11-26 item 9.5): the message names the change that clears it, so no one reads this tool's source."""
    head = git(tree, "rev-parse", "HEAD")
    evidence(tree, "run-abc", head)
    (f,) = rp.lint(report(tree, head, status=None), None, tree)
    assert f[0] == "S1" and "make it the report's last line, alone" in f[2]
    (f,) = rp.lint(report(tree, head, tested=False), None, tree)
    assert f[0] == "T1" and "add one above `STATUS:`" in f[2] and "git rev-parse HEAD" in f[2]
    (f,) = rp.lint(report(tree, "1234567"), None, tree)
    assert f[0] == "T1" and f[2].endswith("name HEAD's full sha (`git rev-parse HEAD`)")
    assert rp.v1_fix("evidence x declares no claim: give one (KEY=V, ...) or drop the line").endswith("drop the line")
    assert rp.v1_fix("`hits=1`: x.log has 2 hits").endswith(rp.V1_FIX) and rp.N1_FIX.startswith(": correct the total")


# --- m7-retrotool9 r1 (retro 2026-11-27 #2): [O1]-[O9] obligation tables against the brief and the tree ([L1]/[L2] removed in m7-retrotool9fix r4).
# Each check has a failing fixture and its passing counterpart.
O_TABLE_ASK = ("**Obligation table (retro 2026-11-26 #3, Tier A).** The report holds one table with a row per obligation: each carried "
               "finding, each pool row, each census.\n")


def o_report(tree, rows, extra="", base=None, tip=None):
    """A report with an obligation table of ROWS ((obligation, required, evidence, result)), EXTRA text after it, and a review
    range BASE..TIP when given."""
    table = "| Obligation | Required | Evidence | Result |\n|---|---|---|---|\n" + "".join(f"| {' | '.join(r)} |\n" for r in rows)
    rng = f"Review range: `{base}..{tip}`\n" if base else ""
    text = (f"# m7-x r1 report\n## Summary\n- done\n{rng}## Obligation table\n\n{table}\n{extra}\n## Checks\n- make check: OK\n"
            f"Tested: {tip or 'abc1234'} (make check)\nSTATUS: DONE\n")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(text)
    return p


def o_found(tree, p, brief, rules_=None):
    notes = []
    found = rp.lint_text(p.read_text(), brief, tree, report_path=p, notes=notes)
    keep = lambda r: r[0] in "OL" if rules_ is None else r in rules_
    return [(r, x) for r, _, x in found if keep(r)], [(r, x) for r, _, x in notes if keep(r)]


def test_retrotool9_o1_obligation_table_and_its_results(tree):
    brief = "# Task m7-x\n" + O_TABLE_ASK
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text("# m7-x r1 report\n## Summary\n- done\n## Checks\n- make check: OK\nTested: abc1234 (make check)\nSTATUS: DONE\n")
    (f,), _ = o_found(tree, p, brief)
    assert f[0] == "O1" and "has none: add a table" in f[1]
    found, _ = o_found(tree, o_report(tree, [("Fixture `a`", "BASE-fail / tip-pass", "test_a", ""),
                                             ("Pool row `b`", "measure", "census", "triage"),
                                             ("Pool row `c`", "measure", "census", "pending the farm")]), brief)
    assert [r for r, _ in found] == ["O1"] * 3 and "has no result" in found[0][1] and "closed as triage" in found[1][1]
    assert o_found(tree, o_report(tree, [("Fixture `a`", "BASE-fail / tip-pass", "test_a", "PASS")]), brief) == ([], [])
    assert o_found(tree, o_report(tree, []), "# Task m7-x\nno table asked\n") == ([], [])        # no ask, no O1


def test_retrotool9_o2_baseline_census_per_lint(tree):
    brief = ("# Task m7-x\n## Why\nreviews found a census missing (context only)\n## Do\n1. **Baseline file:** generate one entry for "
             "**every** finding the gating lints (formlint, devicelint) report on master at BASE.\n" + O_TABLE_ASK)
    found, _ = o_found(tree, o_report(tree, [("devicelint baseline", "every finding", "30 entries", "PASS")]), brief)
    assert [r for r, _ in found] == ["O2"] and "formlint census" in found[0][1]
    rows = [("devicelint baseline", "every finding", "30 entries", "PASS"), ("formlint", "measure", "not measured", "carried")]
    assert o_found(tree, o_report(tree, rows), brief) == ([], [])          # an explicit unresolved disposition is a row
    # a census the brief only cites (`the census lists`) and the Why section's words owe nothing
    cited = "# Task m7-x\n## Do\n1. Then any family the census lists, smallest first.\n" + O_TABLE_ASK
    assert o_found(tree, o_report(tree, [("Pool", "rename", "x", "PASS")]), cited) == ([], [])


def test_retrotool9_o3_each_carried_repair(tree):
    brief = ("# Task m7-x\n**Also first (carried):** (1) m7-demtrip1fix r1 review P3: `tools/demotecheck.py:361` labels an included "
             "`.c` as unread; fix it. (2) Not followed yet (demtrip1fix carry): a `config/compilers.yaml` change; note it in Carried.\n"
             + O_TABLE_ASK)
    found, _ = o_found(tree, o_report(tree, [("Carried m7-demtrip1fix P3", "fix", "`tools/demotecheck.py` includers", "PASS")]), brief)
    assert [r for r, _ in found] == ["O3"] and "compilers.yaml" in found[0][1]
    ok = o_report(tree, [("Carried m7-demtrip1fix P3", "fix", "`tools/demotecheck.py` includers", "PASS")],
                  "## Carried\n- `config/compilers.yaml` cpp-flag changes are not followed (carried, no fix here)\n")
    assert o_found(tree, ok, brief) == ([], [])
    none = "# Task m7-x\n**Also first (carried):** none.\n" + O_TABLE_ASK
    assert o_found(tree, o_report(tree, [("x", "y", "z", "PASS")]), none) == ([], [])
    # a numbered `0. **Also first:**` item is named by the report's `Item 0` row
    numbered = "# Task m7-x\n## Do\n0. **Also first:** the P3 of the m7-old1 r1 review: redo the grep.\n" + O_TABLE_ASK
    assert [r for r, _ in o_found(tree, o_report(tree, [("x", "y", "z", "PASS")]), numbered)[0]] == ["O3"]
    assert o_found(tree, o_report(tree, [("Item 0 (carried P3)", "redo grep", "grep output", "PASS")]), numbered) == ([], [])


def test_retrotool9fix_o3_repairs_of_one_review_and_file(tree):
    """m7-retrotool9 r1 review P2 #2: two repairs from one review on one file shared their keys, so one row covered both."""
    brief = ("# Task m7-x\n**Also first:** (1) m7-old1 r1 review P2: fix tools/x.py output. (2) m7-old1 r1 review P3: fix "
             "tools/x.py input.\n" + O_TABLE_ASK)
    p2 = ("m7-old1 P2 output", "fix", "tools/x.py", "PASS")
    found, notes = o_found(tree, o_report(tree, [p2]), brief)
    assert [r for r, _ in found] == ["O3"] and "input" in found[0][1] and "own `(N)` number" in found[0][1] and notes == []
    assert o_found(tree, o_report(tree, [p2, ("m7-old1 P3 input", "fix", "tools/x.py", "PASS")]), brief) == ([], [])
    assert o_found(tree, o_report(tree, [p2, ("Carried (2): old1 input", "fix", "x.py", "PASS")]), brief) == ([], [])
    # the same finding id on both, and no number to tell them apart: neither row is proof of the other
    same = brief.replace("P3", "P2")
    found, _ = o_found(tree, o_report(tree, [p2]), same)
    assert [r for r, _ in found] == ["O3", "O3"]


def test_retrotool9_o4_naming_row(tree):
    brief = "# Task m7-x\n## Do\n1. Each rename gets the naming row citing the proposal's pass.\n" + O_TABLE_ASK
    found, _ = o_found(tree, o_report(tree, [("Fixture `a`", "pass", "x", "PASS")]), brief)
    assert [r for r, _ in found] == ["O4"]
    assert o_found(tree, o_report(tree, [("Naming rows (4 names)", "a row each", "docs/naming/st00.md", "PASS")]), brief) == ([], [])


def test_retrotool9_o5_symbol_names_need_naming_rows(tree):
    brief = "# Task m7-x\n## Do\n1. Each rename gets the naming row.\n" + O_TABLE_ASK
    base = git(tree, "rev-parse", "HEAD")
    _commit(tree, "docs/naming/st00.md", "## Names\n| 80100000 | St00_known | func |\n", "[docs] rows")
    tip = _commit(tree, "config/symbols.us.ovl.st00.txt", "St00_known = 0x80100000;\nSt00_new_name = 0x80100010;\n"
                  "func_80100020 = 0x80100020;\n", "[sym] st00 names")
    rows = [("Naming rows", "a row each", "docs/naming/st00.md", "PASS")]
    found, _ = o_found(tree, o_report(tree, rows, base=base, tip=tip), brief)
    assert [r for r, _ in found] == ["O5"] and "1 of 2 name(s)" in found[0][1] and "St00_new_name" in found[0][1]
    tip = _commit(tree, "docs/naming/st00.md", "## Names\n| 80100000 | St00_known | func |\n| 80100010 | St00_new_name | func |\n",
                  "[docs] row")
    assert o_found(tree, o_report(tree, rows, base=base, tip=tip), brief) == ([], [])


def test_retrotool9_o6_specified_experiments(tree):
    brief = ("# Task m7-x\n## Do\n1. A reference run on both engines with the same declared start.\n"
             "2. **First divergent stage.** Compare stage by stage and name the first.\n3. Update the docs.\n" + O_TABLE_ASK)
    found, _ = o_found(tree, o_report(tree, [("Docs", "update", "docs/x.md", "PASS")]), brief)
    assert [r for r, _ in found] == ["O6", "O6"] and "item 1" in found[0][1] and "item 2" in found[1][1]
    rows = [("Do 1: reference run", "both engines", "redux.log + native.log", "PASS"),
            ("First-stage divergence", "first stage, both values", "frame 27253 [102, 167] / [99, 164]", "PASS")]
    assert o_found(tree, o_report(tree, rows), brief) == ([], [])
    subst = [("Do 1: reference run", "both engines", "replayed the earlier capture instead of a new emulator run", "PASS"), rows[1]]
    found, _ = o_found(tree, o_report(tree, subst), brief)
    assert [r for r, _ in found] == ["O6"] and "substitute" in found[0][1]
    subst[0] = (*subst[0][:3], "unresolved: asked for an authorized alternative")
    assert o_found(tree, o_report(tree, subst), brief) == ([], [])


def test_retrotool9fix_o6_each_experiment_keeps_its_item(tree):
    """m7-retrotool9 r1 review P2 #1: one `Do 1` row covered both reference runs through the shared noun."""
    brief = "# Task m7-x\n## Do\n1. A reference run on engine A.\n2. A reference run on engine B.\n" + O_TABLE_ASK
    one = [("Do 1: reference run", "engine A", "a.log", "PASS")]
    found, _ = o_found(tree, o_report(tree, one), brief)
    assert [r for r, _ in found] == ["O6"] and "item 2" in found[0][1]
    assert o_found(tree, o_report(tree, one + [("Do 2: reference run", "engine B", "b.log", "PASS")]), brief) == ([], [])
    # a row without an item number names a repeated kind for neither item; `P2 #1` is a review finding, not item 1
    found, _ = o_found(tree, o_report(tree, [("P2 #1: reference run", "engines", "a.log, b.log", "PASS")]), brief)
    assert [r for r, _ in found] == ["O6", "O6"] and "2 items of the brief are a reference run" in found[0][1]
    # a single experiment of its kind is still named by its noun
    single = "# Task m7-x\n## Do\n1. A reference run on engine A.\n2. A bisection of the drift.\n" + O_TABLE_ASK
    rows = [("Reference run", "engine A", "a.log", "PASS"), ("Bisection", "drift", "commit x", "PASS")]
    assert o_found(tree, o_report(tree, rows), single) == ([], [])


def test_retrotool9_o7_o8_demotion_authority_and_stated_tiers(tree, monkeypatch):
    base = git(tree, "rev-parse", "HEAD")
    tip = _commit(tree, "src/ovl/st00/a.c", "void Stg_a(void) {}\n", "[st00] x")
    pairs = [("st00", "Stg_a", "Stg_a", "matching", "functional"), ("st02", "Stg_b", "Stg_b", "fakematch", "fakematch"),
             ("main", "Mem_c", "Mem_c", "functional", "matching")]
    monkeypatch.setattr(rp, "tier_pairs", lambda *a: pairs)
    rows = [("`Stg_a`", "rename", "x", "PASS"), ("st02:`Stg_b`", "promote", "census MATCH", "FAKEMATCH kept"),
            ("`Mem_c`", "promote", "linked MATCH", "PASS: FUNCTIONAL -> MATCHING")]
    brief = "# Task m7-x\n" + O_TABLE_ASK
    found, _ = o_found(tree, o_report(tree, rows, base=base, tip=tip), brief)
    assert [r for r, _ in found] == ["O7"] and "st00:Stg_a goes from MATCHING to FUNCTIONAL" in found[0][1]
    assert o_found(tree, o_report(tree, rows, base=base, tip=tip), brief + "Demote: st00:Stg_a (its D7 finding).\n") == ([], [])
    # without a brief the authority cannot be told: a note, no finding
    found, notes = o_found(tree, o_report(tree, rows, base=base, tip=tip), None)
    assert found == [] and [r for r, _ in notes] == ["O7"]
    # a stated tier the tip does not have (and a copy in another unit, which is not measured, is not judged)
    bad = rows[:2] + [("`Mem_c`", "promote", "linked MATCH", "FAKEMATCH(D7) kept")]
    found, _ = o_found(tree, o_report(tree, bad, base=base, tip=tip), brief + "Demote: Stg_a\n")
    assert [r for r, _ in found] == ["O8"] and "`Mem_c` states FAKEMATCH; the tip measures MATCHING" in found[0][1]
    other = rows[:2] + [("st00:`Stg_b`", "promote", "census", "retained FUNCTIONAL")]
    assert o_found(tree, o_report(tree, other, base=base, tip=tip), brief + "Demote: Stg_a\n") == ([], [])
    assert rp._claimed_tier("Held FUNCTIONAL: refused for MATCHING") == "functional"
    assert rp._claimed_tier("refused for MATCHING; stays FUNCTIONAL") == "functional"


def test_retrotool9_o9_fakematch_marker_citations(tree, monkeypatch):
    monkeypatch.setattr(rp, "tier_pairs", lambda *a: [])
    base = _commit(tree, "src/ovl/st05/title_intro_raid_scenes.c", "void Title_step_glyph_cues(void) {\n}\n", "[st05] sibling")
    _commit(tree, "src/ovl/st00/ruin_objects.c", "void Stg_step_jittered_sprite(void) {\n}\n", "[st00] sibling")
    base = git(tree, "rev-parse", "HEAD")
    bad = ("/* FAKEMATCH(frame-pad): unused 8-byte slot; sibling Title_step_glyph_cues is in another st00 file. */\n"
           "void Title_step_cue(void) {\n}\n")
    tip = _commit(tree, "src/ovl/st00/scene_cues.c", bad, "[st00] marker")
    found, _ = o_found(tree, o_report(tree, [], base=base, tip=tip), None)
    assert [r for r, _ in found] == ["O9"] and "it is defined in src/ovl/st05/title_intro_raid_scenes.c" in found[0][1]
    git(tree, "reset", "-q", "--hard", base)
    good = ("/* FAKEMATCH(frame-pad): unused 8-byte slot; sibling Stg_step_jittered_sprite is in st00/ruin_objects.c. */\n"
            "void Title_step_cue(void) {\n}\n")
    tip = _commit(tree, "src/ovl/st00/scene_cues.c", good, "[st00] marker")
    assert o_found(tree, o_report(tree, [], base=base, tip=tip), None) == ([], [])
    git(tree, "reset", "-q", "--hard", base)
    tip = _commit(tree, "src/ovl/st00/scene_cues.c", good.replace("Stg_step_jittered_sprite", "Stg_no_such_fn"), "[st00] marker")
    found, _ = o_found(tree, o_report(tree, [], base=base, tip=tip), None)
    assert [r for r, _ in found] == ["O9"] and "defined nowhere" in found[0][1]


# --- m7-retrotool8 r1 (retro 2026-11-27 #1): the multi-output exit/result pair on the production path. The records are written
# by `tools/checksummary.py run` itself (not the `rec()` header copy above) and the report goes through reportlint's command line,
# its exit status and printed findings: a drift between what checksummary records and what reportlint reads shows here. ---
CS = ROOT / "tools" / "checksummary.py"
RL = ROOT / "tools" / "reportlint.py"


def _cs_run(tree, check, line, code=0):
    """`checksummary.py run --task m7-x-r1 --check CHECK -- sh -c ...` in TREE: a command that prints LINE and exits CODE."""
    r = subprocess.run([sys.executable, str(CS), "run", "--task", "m7-x-r1", "--check", check, "--tree", str(tree), "--",
                        "sh", "-c", f"echo '{line}'; exit {code}"], cwd=tree, capture_output=True, text=True, timeout=120)
    assert r.returncode == code, r.stdout + r.stderr
    return f"`.team/m7-x-r1-{check.replace(' ', '-')}.txt`"


def _rl_cli(tree, line):
    """reportlint's exit status and stdout for a report whose checks hold LINE."""
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "[tools] a tip", "--allow-empty")
    head, base = git(tree, "rev-parse", "HEAD"), git(tree, "rev-parse", "HEAD~1")
    p = report(tree, head, checks=f"Review range: `{base}..{head}`.\n- make check: OK\n{line}")
    r = subprocess.run([sys.executable, str(RL), str(p), "--tree", str(tree)], cwd=tree, capture_output=True, text=True,
                       timeout=300)
    return r.returncode, r.stdout


@pytest.mark.parametrize("form", ["pair", "both"])
def test_retrotool8_multi_output_exit_against_checksummary_records_on_the_command_line(tree, form):
    """Failing control: two outputs recorded by `checksummary run`, each exit 0, one whose result line says `pc-check: FAIL`; the
    report cites both with `exit 0` (`A exit 0, B exit 0`, or `A and B: both exit 0`) -> reportlint exits 1 with one K3 naming that
    output. Valid counterpart: the same sentence over two passing records -> no K3. The failing control fails with reportlint at
    e52aca8bc5^ (the multi-output branch compared exit codes only)."""
    def cite(a, b):
        return (f"- make pc-check {a} exit 0, devicelint {b} exit 0\n" if form == "pair"
                else f"- make pc-check {a} and devicelint {b}: both exit 0\n")
    a = _cs_run(tree, "make pc-check", "pc-check: FAIL")
    b = _cs_run(tree, "devicelint", "devicelint --range: 0 finding(s)")
    code, out = _rl_cli(tree, cite(a, b))
    k3 = [l for l in out.splitlines() if l.startswith("reportlint: [K3]")]  # not its how-to-clear line (m7-slpre1fix1)
    assert code == 1 and len(k3) == 1 and a.strip("`") in k3[0] and "result line" in k3[0], out
    a = _cs_run(tree, "make pc-check", "pc-check: 226 files compile clean")
    code, out = _rl_cli(tree, cite(a, b))
    assert "[K3]" not in out, out


@pytest.mark.parametrize("refkind", ["branch", "tag"])
def test_recipewire1_authorized_hex_ref_cannot_redirect_commit(tree, refkind):
    base = _lanes(tree)
    parent = git(tree, "rev-parse", "lane6")
    short = parent[:10]
    git(tree, refkind, short, base)
    assert rp.authorized_merges(f"Authorized merge: {short} (requested fix)\n", tree) == {
        parent: (1, f"Authorized merge: {short} (requested fix)")}
    # A hex ref with no matching object prefix cannot manufacture an authorization.
    absent = "f" * 10
    assert not git(tree, "rev-parse", "--disambiguate=" + absent)
    git(tree, refkind, absent, base)
    assert rp.authorized_merges(f"Authorized merge: {absent} (requested fix)\n", tree) == {}


@pytest.mark.parametrize("kinds", [
    ("commit", "blob"), ("blob", "commit"), ("commit", "tree", "blob"),
    ("commit", "commit"), ("commit", "blob", "commit"), ("blob", "tree"), (),
])
def test_recipecarry1_authorized_prefix_counts_only_commits(monkeypatch, kinds):
    """Synthetic git responses: non-commits cannot make one commit ambiguous or authorize a merge."""
    prefix = "abcdef0"
    objects = {prefix + f"{i:033x}": kind for i, kind in enumerate(kinds)}

    def fake_git(tree, *args):
        if args == ("rev-parse", "--disambiguate=" + prefix):
            return "\n".join(objects)
        assert args[:2] == ("cat-file", "-t"), args
        return objects[args[2]]

    monkeypatch.setattr(rp, "git", fake_git)
    line = f"Authorized merge: {prefix} (requested fix)"
    commits = [oid for oid, kind in objects.items() if kind == "commit"]
    expected = {commits[0]: (1, line)} if len(commits) == 1 else {}
    assert rp.authorized_merges(line + "\n", ROOT) == expected


@pytest.mark.parametrize("body,expected_findings,expected_notes", recipe_cases.CASES)
def test_shared_recipe_matrix(body, expected_findings, expected_notes):
    text = (
        "# m7-x r1 report\n\n"
        + recipe_cases.SECTION + body
        + f"\nTested: {recipe_cases.SHA} (recipe matrix)\nSTATUS: DONE\n"
    )
    notes = []
    found = rp.lint_text(text, recipe_cases.BRIEF, tree=None, revision=recipe_cases.SHA, notes=notes)
    recipe_cases.assert_diagnostics(found, expected_findings)
    recipe_cases.assert_diagnostics(notes, expected_notes)


def _recipewire_report(tree, body, *, env=True, empty_range=True):
    head = git(tree, "rev-parse", "HEAD")
    p = report(tree, head, checks="", summary="Tooling complete.", empty_range=empty_range)   # report only: the empty-range field (m7-retrotool35)
    block = ("## For the user\n```recipe\n" + ("# env: desktop session, sound on, fresh settings\n" if env else "")
             + f"# rev: {head}\n" + body + "\n```\n")
    p.write_text(p.read_text().replace("STATUS: DONE", block + "STATUS: DONE"))
    brief = tree / "brief.md"
    brief.write_text(recipe_cases.BRIEF)
    return p, brief


@pytest.mark.parametrize("mode", [[], ["--pre-review"]], ids=["normal", "pre-review"])
@pytest.mark.parametrize("case,tag", [("missing-env", "L1"), ("removed-export", "L2")])
def test_recipewire1_broken_recipe_fails(tree, capsys, mode, case, tag):
    body = ('T=$(mktemp -d)\nexport XDG_CONFIG_HOME="$T/config"\nrm -rf "$T"\nbuild/pc/pc_game'
            if case == "removed-export" else "make pc")
    p, brief = _recipewire_report(tree, body, env=case != "missing-env")
    assert rp.main([str(p), "--brief", str(brief), *mode]) == 1
    assert f"[{tag}]" in capsys.readouterr().out


@pytest.mark.parametrize("mode", [[], ["--pre-review"]], ids=["normal", "pre-review"])
def test_recipewire1_good_recipe_passes(tree, capsys, mode):
    p, brief = _recipewire_report(tree, 'T=$(mktemp -d)\nexport XDG_CONFIG_HOME="$T/config"\n'
                                'build/pc/pc_game\nunset XDG_CONFIG_HOME\nrm -rf "$T"')
    assert rp.main([str(p), "--brief", str(brief), *mode]) == 0
    out = capsys.readouterr().out
    assert "[L1]" not in out and "[L2]" not in out
    assert ("0 not accounted for" if mode else "0 findings") in out


@pytest.mark.parametrize("mode", [[], ["--pre-review"]], ids=["normal", "pre-review"])
def test_recipewire1_note_stays_a_note(tree, capsys, mode):
    p, brief = _recipewire_report(tree, 'export X="$T/c"\nrm -rf "$T/../t"\nbuild/pc/pc_game')
    assert rp.main([str(p), "--brief", str(brief), *mode]) == 0
    out = capsys.readouterr().out
    assert "reportlint: unchecked [L2]" in out and "has a `..`" in out
    assert ("0 not accounted for" if mode else "0 findings") in out


def test_recipewire1_nonrecipe_brief_ignores_incidental_recipe(tree, capsys):
    p, brief = _recipewire_report(tree, "make pc", env=False, empty_range=False)   # the plain mode, exact output: no range field
    brief.write_text("# Task m7-x\nFix the tooling.\n")
    assert rp.main([str(p), "--brief", str(brief)]) == 0
    assert capsys.readouterr().out == (
        "reportlint: advisory: no finding is not proof; the reviewer and the gate decide\n"
        "reportlint: 0 findings\n")


def test_retrotool11_farm_obligation_uses_its_own_job_revision(tree, monkeypatch):
    monkeypatch.setenv("XDG_DATA_HOME", str(tree / "data"))
    base = git(tree, "rev-parse", "HEAD")
    tip = _commit(tree, "src/pc/example.c", "int sample;\n", "[pc] example")
    fresh = "pc-functest FARM: PASS (50 checks, 1 function(s); 1 job(s) in group(s) abcdef12, rev {})"
    old = fresh.replace("abcdef12", "abcdef11")
    quick = fresh.format(tip).replace("FARM:", "FARM QUICK:")
    local = fresh.format(tip).replace("FARM:", "LOCAL:")
    for job, result in (("j11", old.format(base)), ("j12", fresh.format(tip)), ("j13", quick), ("j14", local)):
        path = tree / "data/servbot/jobs" / job
        path.mkdir(parents=True)
        (path / "out.log").write_text(result + "\n")
        (path / "exit").write_text("0\n")
    brief = "# Task m7-x\nChecks: `make pc-test-farm`\n" + O_TABLE_ASK
    row = ("Farm test", "final tip", "Job j12", "PASS")
    good_run_elsewhere = f"## Farm log\n{fresh.format(tip)}\n"
    report = o_report(tree, [row], good_run_elsewhere, base, tip)
    assert o_found(tree, report, brief, {"O10"}) == ([], [])
    for evidence in ("Job j11", f"`{old.format(base)}`", "PASS without a citation",
                     "make pc-test-quick-farm in job j13", f"make pc-test gave `{local}` (job j14)"):
        report = o_report(tree, [(*row[:2], evidence, "PASS")], good_run_elsewhere, base, tip)
        (hit,), _ = o_found(tree, report, brief, {"O10"})
        assert hit[0] == "O10" and tip[:12] in hit[1]

    descendant = _commit(tree, "docs/claims.md", "Released\n", "[docs] release")
    quote = f"`{fresh.format(descendant)}`"
    row = (*row[:2], quote, "PASS")
    report = o_report(tree, [row], base=base, tip=tip)
    assert o_found(tree, report, brief, {"O10"})[0]
    why = f"The farm tested descendant `{descendant}` because it includes the claim release.\n"
    report = o_report(tree, [row], why, base, tip)
    assert o_found(tree, report, brief, {"O10"}) == ([], [])


def test_retrotool11_carried_evidence_names_each_path_and_symbol(tree):
    base = git(tree, "rev-parse", "HEAD")
    sibling = _commit(tree, "src/pc/sibling.c", "void Stage_fix(void) {}\n", "[pc] sibling")
    repair = _commit(tree, "src/pc/target.c", "void Stage_fix(void) {}\n", "[pc] target")
    tip = _commit(tree, "include/stage.h", "void Stage_fix(void);\n", "[pc] declaration")
    brief = ("# Task m7-x\n**Also first:** m7-old1 r1 review P2: repair `Stage_fix` in "
             "`src/pc/target.c` and `include/stage.h`.\n" + O_TABLE_ASK)
    row = ("Carried m7-old1 P2", "Fix Stage_fix in src/pc/target.c and include/stage.h", "", "PASS")
    for evidence in (f"`{repair}` and `{tip}`", "check `src/pc/target.c:1` and `include/stage.h:1` for `Stage_fix`"):
        assert o_found(tree, o_report(tree, [(*row[:2], evidence, "PASS")], base=base, tip=tip), brief, {"O11"}) == ([], [])
    for evidence, missing in ((f"`{sibling}` and `{tip}`", "src/pc/target.c"),
                              ("pytest `tests/test_stage.py:1` passed for `Stage_fix`", "src/pc/target.c"),
                              ("check src/pc/target.c:1 and include/stage.h:1 for Stage_fix_other", "Stage_fix")):
        (hit,), _ = o_found(tree, o_report(tree, [(*row[:2], evidence, "PASS")], base=base, tip=tip), brief, {"O11"})
        assert hit[0] == "O11" and f"`{missing}`" in hit[1]


def test_retrotool11fix1_o3_shortens_display_but_checks_full_label(tree):
    label = "m7-old1 r1 review P2: " + "a long description " * 5 + "repair `tools/target.py`."
    brief = f"# Task m7-x\n**Also first:** {label}\n" + O_TABLE_ASK
    report = o_report(tree, [("Other task", "lint", "fixture", "PASS")])
    (hit,), _ = o_found(tree, report, brief, {"O3"})
    assert hit[1].startswith(f'the brief carries "{label[:80]}" (Also first)')

    keyless = "Describe the repair in words without any file or task identifier. " * 2
    keyless_brief = f"# Task m7-x\n**Also first:** {keyless.strip()}\n" + O_TABLE_ASK
    found, (note,) = o_found(tree, report, keyless_brief, {"O3"})
    assert not found
    assert note[1].startswith(f'the brief\'s carried item "{keyless[:80]}" names no task or file')

    report = o_report(tree, [("m7-old1 P2", "lint", "pytest `tests/test_target.py` passed", "PASS")])
    (hit,), _ = o_found(tree, report, brief, {"O11"})
    assert "`tools/target.py`" in hit[1]


@pytest.mark.parametrize("command", [
    pytest.param("build/pc/native_replay --mixer", id="plain"),
    pytest.param("timeout 300 build/pc/native_replay --mixer", id="timeout"),
    pytest.param("build/pc/native_replay --mixer --frames 50", id="extra-args"),
    pytest.param("./build/pc/native_replay --mixer", id="dot-slash"),
    pytest.param(".venv/bin/python tools/checksummary.py run --task example -- "
                 "timeout -k 5 300 nice -n 10 env MODE=mixer stdbuf -o L build/pc/native_replay --frames 50 --mixer",
                 id="wrapped-and-interleaved"),
    pytest.param("{tree}/build/pc/native_replay --mixer", id="absolute-worktree-path"),
    pytest.param("nice -10 build/pc/native_replay --mixer", id="old-style-nice"),
])
def test_retrotool11_production_experiment_requires_its_command_and_result(tree, command):
    brief = ("# Task m7-x\n## Do\n"
             "1. Replay through the production mixer path with `build/pc/native_replay --mixer`.\n" + O_TABLE_ASK)
    row = ("Do 1: replay", "production mixer path",
           f"`{command.format(tree=tree)}` gave `native-replay: PASS (50 frames)`", "PASS")
    assert o_found(tree, o_report(tree, [row]), brief, {"O12"}) == ([], [])


@pytest.mark.parametrize("script", [pytest.param("native_replay.py", id="interpreter-spelling"),
                                    pytest.param("other_replay.py", id="different-script")])
def test_retrotool11_production_experiment_matches_interpreter_and_script(tree, script):
    brief = ("# Task m7-x\n## Do\n"
             "1. Replay through the production mixer path with `.venv/bin/python tools/native_replay.py --mixer`.\n"
             + O_TABLE_ASK)
    row = ("Do 1: replay", "production mixer path",
           f"`python3 tools/{script} --mixer` gave `native-replay: PASS (50 frames)`", "PASS")
    found, notes = o_found(tree, o_report(tree, [row]), brief, {"O12"})
    assert not notes
    if script == "native_replay.py":
        assert not found
    else:
        (hit,) = found
        assert hit[0] == "O12" and "quote this production experiment's command" in hit[1]


@pytest.mark.parametrize(("required", "actual", "matches"), [
    pytest.param("make pc-test", "make -j16 pc-test", True, id="make-jobs"),
    pytest.param("make pc-test", "nice make -j16 pc-test", True, id="nice-make-jobs"),
    pytest.param("make pc-test", "make -j 16 -C dir -f Makefile pc-test", True, id="make-option-values"),
    pytest.param("make pc-test", "make -j pc-test", True, id="make-bare-jobs"),
    pytest.param("make pc-test", "make V=1 pc-test", True, id="make-assignment"),
    pytest.param("make pc-test", "nice make -j16 PC_SAN=1 pc-test", True, id="nice-make-assignment"),
    pytest.param(".venv/bin/python tools/x.py --a", ".venv/bin/python -u tools/x.py --a", True, id="python-unbuffered"),
    pytest.param("make pc-test", "make -j16 other-target", False, id="different-target"),
    pytest.param("make pc-test", "make V=1 other-target", False, id="make-assignment-different-target"),
    pytest.param("make pc-test", "make -C pc-test other-target pc-test", False, id="target-after-other-target"),
    pytest.param(".venv/bin/python tools/x.py --a", ".venv/bin/python -u tools/y.py --a", False, id="different-script"),
])
def test_retrotool11_o12_launcher_options(tree, required, actual, matches):
    brief = ("# Task m7-x\n## Do\n"
             f"1. Run the production mixer path with `{required}`.\n" + O_TABLE_ASK)
    result_prefix = Path(required.split()[1]).stem
    row = ("Do 1: production run", "production mixer path", f"`{actual}` gave `{result_prefix}: PASS`", "PASS")
    found, notes = o_found(tree, o_report(tree, [row]), brief, {"O12"})
    assert not notes
    if matches:
        assert not found
    else:
        (hit,) = found
        assert hit[0] == "O12" and "quote this production experiment's command" in hit[1]


def test_retrotool11_production_experiment_rejects_unrelated_evidence(tree):
    production = "`build/pc/native_replay --mixer`"
    helper = "`python tools/probe_harness.py --mixer`"
    item = f"1. Replay through the production mixer path with {production}.\n"
    brief = f"# Task m7-x\n## Do\n{item}" + O_TABLE_ASK
    row = ("Do 1: replay", "production mixer path", "", "PASS")
    for evidence, missing in (
        (f"{helper} gave `probe-harness: PASS (50 frames)`", "command"),
        ("`build/pc/native_replay --helper` gave `native-replay: PASS (50 frames)`", "command"),
        ("`timeout 300 build/pc/other_replay --mixer` gave `native-replay: PASS (50 frames)`", "command"),
        (f"{production} gave `probe-harness: PASS (50 frames)`", "result line"),
    ):
        (hit,), _ = o_found(tree, o_report(tree, [(*row[:2], evidence, "PASS")]), brief, {"O12"})
        assert hit[0] == "O12" and missing in hit[1]
    permitted = brief.replace(item, item.rstrip() + f" You may use {helper} when the native capture is unavailable.\n")
    substitute = f"{helper} gave `probe-harness: PASS (50 frames)`; substitute because the capture was unavailable"
    assert o_found(tree, o_report(tree, [(*row[:2], substitute, "PASS")]), permitted, {"O12"}) == ([], [])
    assert o_found(tree, o_report(tree, [(*row[:2], substitute, "PASS")]), brief, {"O12"})[0]
    rule = ("1. **Experiment evidence:** a production-path experiment row must quote its command and result.\n")
    tooling_row = ("Do 1: experiment evidence regression", "Check row-specific output", "Regression fixture", "PASS")
    assert o_found(tree, o_report(tree, [tooling_row]), brief.replace(item, rule), {"O6", "O12"}) == ([], [])


@pytest.mark.parametrize("waiver", [
    "NO FARM ITEM in this round (orchestrator: no code change): drop that check.",
    "**No farm suite** (the orchestrator tests the lane tip): skip the `make pc-san-test-farm` item in Checks below.",
    "The `make pc-san-test-farm` check is not needed in this round: skip it and say so.",
])
def test_lintcarry1_f1_explicit_brief_waiver(tree, waiver):
    assert new_rules(tree, "- farm: omitted\n", FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm") + "\n" + waiver)[0] == []
    # The same statement in a report is not authorization to waive a code range.
    assert [r for r, _ in new_rules(tree, waiver + "\n", FARM_BRIEF)[0]] == ["F1"]


@pytest.mark.parametrize("waiver", [
    "NO FULL SAN-TEST in this round (orchestrator: the lane tip test runs it): drop that check.",
    "No farm suite (the orchestrator tests the lane tip).",
    "No farm test of your own: the orchestrator tests the lane tip.",
    "No farm suite.",
    "The orchestrator tests the lane tip.",
])
def test_toolcarry1_f1_current_brief_waivers(tree, waiver):
    brief = FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm")
    assert new_rules(tree, "- farm: omitted\n", brief + "\n" + waiver)[0] == []
    assert [r for r, _ in new_rules(tree, waiver + "\n", brief)[0]] == ["F1"]


def test_toolcarry1_f1_sanitizer_waiver_keeps_normal_suite(tree):
    brief = FARM_BRIEF + "\nNO FULL SAN-TEST in this round: drop that check."
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


@pytest.mark.parametrize("text", [
    "Not the orchestrator tests the lane tip.",
    "Not no farm suite.",
    "No farm suite is needed unless game code changes.",
    "Not NO FULL SAN-TEST in this round.",
    # toolcarry1 review #1 (m7-toolcarry2): a negation further back in the same sentence still cancels the waiver.
    "Do not say the orchestrator tests the lane tip.",
    "The lane tip test is not done: the orchestrator tests the lane tip only after merge.",
    "Never write no farm suite.",
    "You can't say NO FULL SAN-TEST in this round.",
])
def test_toolcarry1_f1_no_unconditional_waiver(tree, text):
    brief = FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm") + "\n" + text
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


def test_toolcarry2_f1_negation_stays_in_its_sentence(tree):
    """A negation in an earlier sentence does not cancel the next sentence's waiver."""
    brief = FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm") + "\nDo not push. The orchestrator tests the lane tip."
    assert new_rules(tree, "- farm: omitted\n", brief)[0] == []


@pytest.mark.parametrize("waiver", [
    "This round changes a tool only (not the game or the PC build): no farm test; finish the report and stop.",
    "Extend it if it does not already cover the range, and run it (build/pc pc_functest --only; no farm suite: the share is read-only).",
])
def test_toolcarry2_f1_negation_in_another_clause_keeps_the_waiver(tree, waiver):
    """Wording of real briefs (sndreverb2 r3, p123fm1 r1): the negation belongs to a closed parenthesis or an earlier `;` clause."""
    brief = FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm") + "\n" + waiver
    assert new_rules(tree, "- farm: omitted\n", brief)[0] == []


@pytest.mark.parametrize("text", [
    "No waiver: the orchestrator tests the lane tip only after merge.",
    "No exemption: no farm suite.",
    "There is no farm waiver here, so the orchestrator tests the lane tip only after merge.",
    "No exemptions: NO FULL SAN-TEST in this round.",
])
def test_decompprep1_f1_negative_authorization_cancels_the_waiver(tree, text):
    """toolcarry2 review #1 (m7-decompprep1): `no waiver` / `no exemption` earlier in the clause denies the waiver that follows."""
    brief = FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm") + "\n" + text
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


@pytest.mark.parametrize("waiver", [
    "No farm suite.",
    "No farm test of your own: the orchestrator tests the lane tip.",
    "No waiver needed for docs; the orchestrator tests the lane tip.",
])
def test_decompprep1_f1_affirmative_no_farm_suite_is_no_negation(tree, waiver):
    """The affirmative waiver phrase `no farm suite` is not itself a negative authorization; a `no waiver` in an earlier `;` clause
    leaves the next clause's waiver standing."""
    brief = FARM_BRIEF.replace("pc-test-farm", "pc-san-test-farm") + "\n" + waiver
    assert new_rules(tree, "- farm: omitted\n", brief)[0] == []


def test_toolcarry2_f1_negated_skip_is_no_waiver(tree):
    brief = FARM_BRIEF + "\nDo not, whatever the range changes, skip the `make pc-test-farm` item."
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


def test_lintcarry1_f1_waiver_is_specific_to_the_farm_item(tree):
    brief = FARM_BRIEF + "\nSkip the `make pc-san-test-farm` item."
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


def test_lintcarry1_f1_one_waived_suite_keeps_the_other_required(tree):
    brief = FARM_BRIEF + "Checks: `make pc-san-test-farm`.\nSkip the `make pc-san-test-farm` item."
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


@pytest.mark.parametrize("instruction", ["Do not skip", "Never drop", "Don't waive",
    "This is not a NO FARM ITEM round: do not drop that check. Do not skip",
    "NO FARM ITEM: never drop that check. Do not skip"])
def test_lintcarry1_f1_negated_waiver_is_not_permission(tree, instruction):
    brief = FARM_BRIEF + "\n" + instruction + " the `make pc-test-farm` item."
    assert [r for r, _ in new_rules(tree, "- farm: omitted\n", brief)[0]] == ["F1"]


@pytest.mark.parametrize("skipped", [None, 0, 71])
@pytest.mark.parametrize("count", [0, 2])
def test_fmsummary_e4_reads_optional_baseline_suffix(ntree, skipped, count):
    from lint_accepted import skipped_note

    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    suffix = "" if skipped is None else skipped_note(skipped)
    summary = f"fakematch --check: {count} finding(s){suffix}"
    assert rp.FM_SUMMARY_RE.fullmatch(summary).groups() == (str(count),)
    assert rp.fakematch_count(summary) == count
    (ntree / ".team/fm.txt").write_text(summary + "\n")
    checks = good(base, tip, fm=f"- fakematch: {count} findings (output `.team/fm.txt`)\n{summary}\n")
    assert e_rules(ntree, tip, checks) == []
    found = e_rules(ntree, tip, checks.replace(f"{count} findings", f"{count + 1} findings"))
    assert [r for r, _ in found] == ["E4"], found


@pytest.mark.parametrize("kind,noun", [("fakematch", "finding"), ("devicelint", "finding"), ("extentlint", "hit")])
@pytest.mark.parametrize("skipped", [None, 0, 71])
def test_fmsummary_retained_counts_ignore_baseline_suffix(tree, kind, noun, skipped):
    from lint_accepted import skipped_note

    head = git(tree, "rev-parse", "HEAD")
    suffix = "" if skipped is None else skipped_note(skipped)
    mode = "--check" if kind == "fakematch" else "--range"
    summary = f"{kind} {mode}: 2 {noun}(s){suffix}"
    name = f"m7-x-r1-{kind}.txt"
    rec(tree, name, kind, summary, exit=1, rev=head)
    cite = f"(output `.team/{name}`; exit 1)"
    assert k_rules(tree, head, f"- {kind}: `{summary}` {cite}\n") == []
    found = k_rules(tree, head, f"- {kind}: 3 {noun}(s) {cite}\n")
    assert [r for r, _ in found] == ["K3"], found


def test_audit_edited_functions_first_parent_merge_union(tree):
    source = "int f1(void) { return 1; }\n\nint f2(void) { return 2; }\n\nint f3(void) { return 3; }\n"
    base = audit_commit(tree, "src/main/a.c", source, "seed bodies")
    git(tree, "branch", "upstream")
    audit_commit(tree, "src/main/a.c", source.replace("return 1", "return 10"), "task edits f1")
    task_branch = git(tree, "branch", "--show-current")
    git(tree, "checkout", "upstream")
    audit_commit(tree, "src/main/a.c", source.replace("return 2", "return 20"), "upstream edits f2")
    # A merge-only file must never be parsed, including ambiguous definitions.
    audit_commit(tree, "src/ovl/st00/merge_only.c",
                 "#if X\nint ambiguous(void) { return 1; }\n#else\nint ambiguous(void) { return 2; }\n#endif\n",
                 "upstream conditional bodies")
    git(tree, "checkout", task_branch)
    git(tree, "merge", "--no-edit", "upstream")
    first_merge = git(tree, "rev-parse", "HEAD")
    assert ra.edited_functions(tree, base, first_merge) == {"main:f1"}
    path = tree / "src/main/a.c"
    audit_commit(tree, "src/main/a.c", path.read_text().replace("return 3", "return 30"), "task edits f3")
    git(tree, "checkout", "upstream")
    audit_commit(tree, "src/main/a.c", path.read_text().replace("return 3", "return 300"), "upstream edits f3")
    git(tree, "checkout", task_branch)
    conflict = subprocess.run(["git", "merge", "--no-commit", "upstream"], cwd=tree, capture_output=True)
    assert conflict.returncode == 1
    # Resolve by restoring f3 to BASE and editing f2 only in the merge commit.
    audit_commit(tree, "src/main/a.c", source.replace("return 1", "return 10").replace("return 2", "return 200"),
                 "merge resolution")
    tip = git(tree, "rev-parse", "HEAD")
    assert ra.edited_functions(tree, base, tip) == {"main:f1", "main:f3"}
    rows = audit_rows("| main:f1 | synthetic task edit | PASS |\n| main:f3 | synthetic task edit | PASS |")
    assert not ra.item_rows(tree, base, tip, "one obligation row per edited function", rows)


def test_audit_edited_functions_caches_touched_revision_paths(tree, monkeypatch):
    source = "int f1(void) { int value = 1; return value; }\n"
    base = audit_commit(tree, "src/main/a.c", source, "seed")
    audit_commit(tree, "src/main/a.c", source + "/* comment only */\n", "comment")
    tip = audit_commit(tree, "src/main/a.c", source.replace("value", "renamed"), "identifier only")
    real_git, reads = ra.git, []

    def counted_git(tree, *args):
        if args[0] == "show":
            reads.append(args[1])
        return real_git(tree, *args)

    monkeypatch.setattr(ra, "git", counted_git)
    assert ra.edited_functions(tree, base, tip) == {"main:f1"}
    assert len(reads) == len(set(reads)) == 3
    # Comment-only changes do not impose a row.
    assert not ra.edited_functions(tree, base, git(tree, "rev-parse", f"{tip}^"))


def test_audit_edited_functions_keeps_conditional_definition_error(tree):
    base = git(tree, "rev-parse", "HEAD")
    tip = audit_commit(tree, "src/main/a.c",
                       "#if X\nint f(void) { return 1; }\n#else\nint f(void) { return 2; }\n#endif\n", "ambiguous")
    with pytest.raises(ValueError, match="a.c"):
        ra.edited_functions(tree, base, tip)
# --- m7-prelint1 r1: a later task of the same lane known by its report's range or its opening claim commit ---


def _lane_commit(tree, subject, files):
    for name, text in files.items():
        path = tree / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    git(tree, "add", "-A")
    git(tree, "commit", "-q", "--allow-empty", "-m", subject)
    return git(tree, "rev-parse", "HEAD")


def _claims(*rows):
    return "# Claims\n\n| lane | scope | state |\n| --- | --- | --- |\n" + "".join(r + "\n" for r in rows)


OWN_ROW = "| lane4 | m7-x r1 (mml-m7-x-r1): `docs/claims.md` (own row), `a.txt` | released: done |"
LATER_ROW = "| lane4 | m7-later r1 (mml-m7-later-r1): `b.txt` | LIVE |"


def _fm8r1_shape(tree, later_report=True, later_claim=True, branch="lane4"):
    """Own range BASE..TIP on BRANCH (its claim row names `a.txt`), a Step 0 master merge, then a later task's commits with no
    task id in their subjects (`[claim]`, `[sym]`, `[claim]` release), as lane4 after m7-fm8r1 r1 (namepass16). Returns
    (own report, base, tip, merge, head)."""
    git(tree, "checkout", "-qb", branch)
    base = git(tree, "rev-parse", "HEAD")
    tip = _lane_commit(tree, "[docs] record the probe extent repair", {"docs/claims.md": _claims(OWN_ROW), "a.txt": "three\n"})
    rec(tree, "m7-x-r1-make-check-tip.txt", "make check", "make check: all 251 files byte-identical", rev=tip, refs="")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(f"Worktree: {tree}, branch {branch}, tip {tip}\n# m7-x r1 report\n## Summary\n- done\n"
                 f"Review range: `{base}..{tip}`\n## Checks\n- make check: all 251 files byte-identical\n"
                 f"Tested: {tip} (make check)\nSTATUS: DONE\n")
    git(tree, "branch", "-f", "master", base)
    git(tree, "checkout", "-q", "master")
    _lane_commit(tree, "[docs] unrelated master commit", {"master_file.txt": "from master\n"})
    git(tree, "checkout", "-q", branch)
    git(tree, "merge", "--no-ff", "--no-edit", "-q", "master")
    merge = git(tree, "rev-parse", "HEAD")
    later_rows = (OWN_ROW, LATER_ROW) if later_claim else (OWN_ROW,)
    _lane_commit(tree, f"[claim] {branch}: reserve field users", {"docs/claims.md": _claims(*later_rows)})
    _lane_commit(tree, "[sym] support: name six view table columns", {"b.txt": "named\n"})
    head = _lane_commit(tree, f"[claim] {branch}: release naming scope",
                        {"docs/claims.md": _claims(*later_rows).replace("| LIVE |", "| released |")})
    if later_report:
        (tree / ".team/m7-later-r1-report.md").write_text(
            f"Worktree: {tree}, branch {branch}, tip {head}\n# m7-later r1 report\nReview range: `{merge}..{head}`\n"
            f"Tested: {head} (make check)\nSTATUS: DONE\n")
    return p, base, tip, merge, head


def _t_rules(p, tree, infos=None):
    found = rp.lint_text(p.read_text(), "Checks: `make check`.\n", tree, report_path=p, infos=infos, revision=git(tree, "rev-parse", "HEAD"))
    return sorted(r for r, _, _x in found if r in ("T1", "T2", "U1"))


def test_prelint1_a_later_task_known_by_its_reports_range(tree):
    """(a) fm8r1 shape: the later task's commits name no task id, its report's review range holds them -> no T1/T2/U1, a
    [T1-info] naming it, and [U1] judges the retained make check at the report's own tip. Before m7-prelint1: T1, T2, U1."""
    p, _base, tip, _merge, head = _fm8r1_shape(tree)
    infos = []
    assert _t_rules(p, tree, infos) == [], infos
    assert infos == ["[T1-info] HEAD moved by later task(s): m7-later r1"]
    assert rp.later_task_moves(tree, tip, head, "m7-x r1", p) == ["m7-later r1"]
    assert rp.later_task_moves(tree, tip, head, "m7-x r1") == ["m7-later r1"]       # from <tree>/.team without the report path


def test_prelint1_b_no_later_report_and_no_claim_row_keeps_the_findings(tree):
    """(b) The same commits with the later task's report absent and no claim row of it: nothing ties them to another task."""
    p, _base, tip, _merge, head = _fm8r1_shape(tree, later_report=False, later_claim=False)
    assert _t_rules(p, tree) == ["T1", "T2", "U1"]
    assert rp.later_task_moves(tree, tip, head, "m7-x r1", p) is None


def test_prelint1_b2_claim_row_needs_a_report_or_a_brief(tree):
    """(b) control: a later claim row alone, with neither a report nor a brief of that task in any `.team`, is not enough;
    with its brief `m7-later-r1-task.md` there (a task under way, no report yet), its claim commit opens its scope."""
    p, *_ = _fm8r1_shape(tree, later_report=False)
    assert _t_rules(p, tree) == ["T1", "T2", "U1"]
    (tree / ".team/m7-later-r1-task.md").write_text("# Task m7-later (attempt r1)\n")
    infos = []
    assert _t_rules(p, tree, infos) == [] and infos == ["[T1-info] HEAD moved by later task(s): m7-later r1"]


@pytest.mark.parametrize("where", ["own-subject-inside-later-range", "own-claim-row-inside-later-range",
                                   "own-path-in-gap", "unowned-after-later-range"])
def test_prelint1_c_own_task_commit_after_tip_keeps_the_findings(tree, where):
    """(c) A commit after TIP that is the own task's (its subject, its claim row, a path its claim row names before the
    later task's scope) or that no task owns (after the later task's range) restores T1/T2/U1."""
    git(tree, "checkout", "-qb", "lane4")
    base = git(tree, "rev-parse", "HEAD")
    tip = _lane_commit(tree, "[docs] own work", {"docs/claims.md": _claims(OWN_ROW), "a.txt": "three\n"})
    rec(tree, "m7-x-r1-make-check-tip.txt", "make check", "make check: all 251 files byte-identical", rev=tip, refs="")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(f"Worktree: {tree}, branch lane4, tip {tip}\n# m7-x r1 report\nReview range: `{base}..{tip}`\n"
                 f"- make check: all 251 files byte-identical\nTested: {tip} (make check)\nSTATUS: DONE\n")
    if where == "own-path-in-gap":
        _lane_commit(tree, "[docs] stray tweak", {"a.txt": "four\n"})
    later_base = git(tree, "rev-parse", "HEAD")
    _lane_commit(tree, "[claim] lane4: reserve", {"docs/claims.md": _claims(OWN_ROW, LATER_ROW)})
    if where == "own-subject-inside-later-range":
        _lane_commit(tree, "[docs] m7-x r1: one more fix", {"c.txt": "x\n"})
    if where == "own-claim-row-inside-later-range":
        _lane_commit(tree, "[docs] reopen a row", {"docs/claims.md": _claims(OWN_ROW.replace("released: done", "LIVE"), LATER_ROW)})
    later_tip = _lane_commit(tree, "[sym] name six globals", {"b.txt": "named\n"})
    if where == "unowned-after-later-range":
        _lane_commit(tree, "[docs] stray tweak", {"d.txt": "x\n"})
    (tree / ".team/m7-later-r1-report.md").write_text(f"Worktree: {tree}, branch lane4, tip {later_tip}\n# m7-later r1\n"
                                                      f"Review range: `{later_base}..{later_tip}`\nTested: {later_tip}\nSTATUS: DONE\n")
    assert _t_rules(p, tree) == ["T1", "T2", "U1"], where
    if where == "own-path-in-gap":           # control: the same gap commit on a path the own claim does not name is excused
        git(tree, "reset", "-q", "--hard", tip)
        _lane_commit(tree, "[docs] stray tweak", {"e.txt": "x\n"})
        later_base = git(tree, "rev-parse", "HEAD")
        _lane_commit(tree, "[claim] lane4: reserve", {"docs/claims.md": _claims(OWN_ROW, LATER_ROW)})
        later_tip = _lane_commit(tree, "[sym] name six globals", {"b.txt": "named\n"})
        (tree / ".team/m7-later-r1-report.md").write_text(f"Worktree: {tree}, branch lane4\nReview range: `{later_base}..{later_tip}`\n"
                                                          f"Tested: {later_tip}\nSTATUS: DONE\n")
        assert _t_rules(p, tree) == []


def test_prelint1_d_draft_later_report_known_by_its_claim_commit(tree):
    """(d) lane3 shape (fnlmain10fix1 then nearpass1): the later task's report is a draft (no STATUS line, no range); its scope
    starts at the commit that adds its claim row with this lane in the lane cell -> no T1/T2/U1. Controls: the row's lane cell
    names another lane, or a `BASE..HEAD` range in a finished report of another lane's task, gives no scope."""
    git(tree, "checkout", "-qb", "lane3")
    base = git(tree, "rev-parse", "HEAD")
    tip = _lane_commit(tree, "[main] place held layout annotation", {"docs/claims.md": _claims(OWN_ROW.replace("lane4", "lane3")),
                                                                    "a.txt": "three\n"})
    rec(tree, "m7-x-r1-make-check-tip.txt", "make check", "make check: all 251 files byte-identical", rev=tip, refs="")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(f"Worktree: {tree}, branch lane3, tip {tip}\n# m7-x r1 report\nReview range: `{base}..{tip}`\n"
                 f"- make check: all 251 files byte-identical\nTested: {tip} (make check)\nSTATUS: DONE\n")
    row = "| lane3 | m7-near r1 (mml-m7-near-r1): `docs/hard/hard-m7-near.md` | LIVE |"
    own3 = OWN_ROW.replace("lane4", "lane3")
    _lane_commit(tree, "[docs] claim nearpass linked retry pool", {"docs/claims.md": _claims(own3, row)})
    _lane_commit(tree, "[docs] record nine retries", {"docs/hard/hard-m7-near.md": "nine\n"})
    head = _lane_commit(tree, "[docs] trim appendix EOF and release claim",
                        {"docs/claims.md": _claims(own3, row.replace("LIVE", "released"))})
    draft = tree / ".team/m7-near-r1-report.md"
    draft.write_text(f"Worktree: {tree}, branch lane3, tip {head}\n# m7-near r1 report (draft)\n- nine retries recorded\n")
    infos = []
    assert _t_rules(p, tree, infos) == [] and infos == ["[T1-info] HEAD moved by later task(s): m7-near r1"]
    git(tree, "reset", "-q", "--hard", tip)
    _lane_commit(tree, "[docs] claim nearpass linked retry pool", {"docs/claims.md": _claims(own3, row.replace("| lane3 |", "| lane5 |"))})
    _lane_commit(tree, "[docs] record nine retries", {"docs/hard/hard-m7-near.md": "nine\n"})
    assert _t_rules(p, tree) == ["T1", "T2", "U1"]
    draft.write_text(f"Worktree: {tree}, branch lane3\nReview range: `{base}..HEAD`\nSTATUS: DONE\n")
    assert _t_rules(p, tree) == ["T1", "T2", "U1"]


# --- m7-prelint1fix1 r1: a path the own task's claim rows name is never another task's work, inside its scope too ---


@pytest.mark.parametrize("scope", ["finished-later-range", "draft-claim-scope"])
@pytest.mark.parametrize("path,owned", [("a.txt", True), ("c.txt", False)])
def test_prelint1fix1_own_claimed_path_inside_later_scope(tree, scope, path, owned):
    """An anonymous commit on `a.txt` (a path the own claim row names) inside a finished later report's sha range, or inside a
    draft task's claim scope, is the own task's correction: T1/T2/U1 stay and later_task_moves gives None. Control: the same
    commit on `c.txt` (not in the own claim) is still excused as the later task's."""
    git(tree, "checkout", "-qb", "lane4")
    base = git(tree, "rev-parse", "HEAD")
    tip = _lane_commit(tree, "[docs] own work", {"docs/claims.md": _claims(OWN_ROW), "a.txt": "three\n"})
    rec(tree, "m7-x-r1-make-check-tip.txt", "make check", "make check: all 251 files byte-identical", rev=tip, refs="")
    p = tree / ".team/m7-x-r1-report.md"
    p.write_text(f"Worktree: {tree}, branch lane4, tip {tip}\n# m7-x r1 report\nReview range: `{base}..{tip}`\n"
                 f"- make check: all 251 files byte-identical\nTested: {tip} (make check)\nSTATUS: DONE\n")
    later_base = git(tree, "rev-parse", "HEAD")
    _lane_commit(tree, "[claim] lane4: reserve", {"docs/claims.md": _claims(OWN_ROW, LATER_ROW)})
    _lane_commit(tree, "[docs] stray tweak", {path: "four\n"})
    head = _lane_commit(tree, "[sym] name six globals", {"b.txt": "named\n"})
    later = tree / ".team/m7-later-r1-report.md"
    if scope == "finished-later-range":
        later.write_text(f"Worktree: {tree}, branch lane4, tip {head}\n# m7-later r1\n"
                         f"Review range: `{later_base}..{head}`\nTested: {head}\nSTATUS: DONE\n")
    else:
        later.write_text(f"Worktree: {tree}, branch lane4, tip {head}\n# m7-later r1 report (draft)\n- six globals named\n")
    infos = []
    if owned:
        assert _t_rules(p, tree, infos) == ["T1", "T2", "U1"], (scope, infos)
        assert rp.later_task_moves(tree, tip, head, "m7-x r1", p) is None
    else:
        assert _t_rules(p, tree, infos) == [], (scope, infos)
        assert infos == ["[T1-info] HEAD moved by later task(s): m7-later r1"]
        assert rp.later_task_moves(tree, tip, head, "m7-x r1", p) == ["m7-later r1"]

# Retro 12-01: submitted revision and explicit keep-going retry boxes.
def timed_retry(tree, duration=13, record=3, claim_detail="F048"):
    base = git(tree, 'rev-parse', 'HEAD')
    def commit(path, text, subject, minute):
        p = tree / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
        git(tree, 'add', path)
        date = f'2026-01-01T{minute//60:02}:{minute%60:02}:00Z'
        git(tree, 'commit', '-qm', subject, env={'GIT_AUTHOR_DATE': date, 'GIT_COMMITTER_DATE': date})
    commit('docs/claims.md', f'| lane | {claim_detail} | LIVE |\n', '[claims] claim F048', 2)
    commit('docs/hard/retry.md', '| ID | Min | Result |\n|---|---|---|\n| F048 | 3 | stopped FUNCTIONAL |\n', '[docs] record retry', 2 + record)
    commit('docs/claims.md', '| lane | F048 | released |\n', '[claims] release retry', 2 + duration)
    return base, git(tree, 'rev-parse', 'HEAD')


RETRY_BOX = 'Do (time box about 3.5 h; keep going inside it). Spend at most ~25 min a row. docs/hard/retry.md'


def retry_report(base, tip, minutes=3, lever=''):
    return (f'Review range: {base}..{tip}\n| Row | Minutes | Result |\n|---|---|---|\n'
            f'| F048 | {minutes} | stopped FUNCTIONAL; {lever} |\nTested: {tip}\nSTATUS: DONE\n')


def time_findings(tree, base, tip, text, brief=RETRY_BOX):
    import reporttime
    return reporttime.check(text, brief, tree, base, tip, rp.git)


@pytest.mark.parametrize('duration,expected', [(13, True), (180, False), (210, False)])
def test_keepgoing_task_commit_clock(tree, duration, expected):
    base, tip = timed_retry(tree, duration)
    f = time_findings(tree, base, tip, retry_report(base, tip))
    assert bool(f) == expected
    if expected:
        assert f[0][0] == 'W1' and '13.00/210' in f[0][2]


@pytest.mark.parametrize('lever,expected', [('', True), ('no more ideas', True),
    ('exhausted the timer address forms', False),
    ('No tested overlap-safe copy removed the spill and held the x pointer across calls.', False)])
def test_keepgoing_narrow_exhausted_lever(tree, lever, expected):
    base, tip = timed_retry(tree)
    assert bool(time_findings(tree, base, tip, retry_report(base, tip, lever=lever))) == expected


def test_keepgoing_row_record_clock_caps_claimed_minutes(tree):
    base, tip = timed_retry(tree, 90, 3)
    found = time_findings(tree, base, tip, retry_report(base, tip, 40))
    assert found and 'claim-to-record bound 3.00' in found[0][2]
    assert not time_findings(tree, base, tip, retry_report(base, tip), 'time box about 3.5 h')


@pytest.mark.parametrize("claim_detail", ["F048", "F048 FUNCTIONAL retry"])
def test_keepgoing_used_row_allowance(tree, claim_detail):
    base, tip = timed_retry(tree, 90, 26, claim_detail)
    assert not time_findings(tree, base, tip, retry_report(base, tip, 25))


@pytest.mark.parametrize('outcome,credit,expected', [
    ('job 4kaz5izj cancelled while queued', 'counted as a search', True),
    ('job 4pba6y1t exited 2 on --queue-wait 300', 'bounded search is complete', True),
    ('job 4kaz5izj expired in queue', 'counted toward row minutes', True),
    ('job 4kaz5izj cancelled while queued', 'never searched; consume no searched minutes', False),
    ('job 4kaz5izj searched for 600 s, 1200 iterations, no hit', 'bounded search is complete', False),
])
def test_keepgoing_job_outcomes_offline(tree, outcome, credit, expected):
    base, tip = timed_retry(tree, 210)
    text = retry_report(base, tip) + f'\nFarm permuter {outcome}; {credit}.\n'
    found = time_findings(tree, base, tip, text)
    assert any(tag == 'W2' for tag, _, _ in found) == expected


@pytest.mark.parametrize('header', [False, True])
def test_submitted_tip_default_and_explicit_override(tree, header):
    base, tip = git(tree, 'rev-parse', 'HEAD~1'), git(tree, 'rev-parse', 'HEAD')
    text = f'# m7-x r1\nReview range: {base}..{tip}\nTested: {tip}\nSTATUS: DONE\n'
    if header:
        text = f'Worktree: {tree}, branch main, tip {tip}\n' + text
    audit_commit(tree, 'a.txt', 'later', '[tools] m7-other r1: later work')
    infos = []
    assert not {'T1', 'T2'} & set(rules(rp.lint_text(text, None, tree, infos=infos)))
    assert tip in ' '.join(infos)
    explicit_infos = []
    assert not {'T1', 'T2'} & set(rules(rp.lint_text(text, None, tree, revision=git(tree, 'rev-parse', 'HEAD'), infos=explicit_infos)))
    assert '[T1-info] HEAD moved by later task(s): m7-other r1' in explicit_infos
    assert not any('[revision]' in info for info in explicit_infos)


def test_named_nonancestor_stays_finding(tree):
    parent = git(tree, 'rev-parse', 'HEAD')
    tip = audit_commit(tree, 'a.txt', 'side', '[tools] side')
    git(tree, 'checkout', '-qb', 'other', parent)
    audit_commit(tree, 'b.txt', 'other', '[tools] other')
    assert 'T1' in rules(rp.lint_text(f'Tested: {tip}\nSTATUS: DONE\n', None, tree))


@pytest.mark.parametrize('attributed,expected', [(False, True), (True, False)])
def test_historical_release_line_revision(tree, attributed, expected):
    head, old = git(tree, 'rev-parse', 'HEAD'), git(tree, 'rev-parse', 'HEAD~1')
    evidence(tree, 'historical', old)
    text = (f'release check 3/3: build/pc/release-check/historical/results.json'
            + (f', revision `{old}`, dirty none' if attributed else '')
            + f'\nTested: {head}\nSTATUS: DONE\n')
    assert ('R1' in rules(rp.lint_text(text, None, tree))) == expected


@pytest.mark.parametrize('score,required', [('79 -> 4', 40), ('65 -> 65', 25)])
def test_keepgoing_closing_row_allowance(tree, score, required):
    import reporttime
    assert reporttime.allowance(RETRY_BOX + ' (closing may go to ~40 min)', 'F048', score) == required
    assert reporttime.allowance('1. F048: +12 min more', 'F048', score) == 12


@pytest.mark.parametrize('heading,expected', [('Search minutes', True), ('Client wall minutes including queue', False)])
def test_keepgoing_queue_job_minutes_in_separate_outcome(tree, heading, expected):
    base, tip = timed_retry(tree, 210)
    text = retry_report(base, tip).replace('Minutes', heading).replace('stopped FUNCTIONAL;', 'stopped FUNCTIONAL; job 4kaz5izj;')
    text += '\nFarm job 4kaz5izj cancelled while queued.\n'
    assert any(t == 'W2' for t, _, _ in time_findings(tree, base, tip, text)) == expected


@pytest.mark.parametrize('attributed,failed', [(False, False), (True, False), (True, True)])
def test_historical_gate_revision_line(tree, attributed, failed):
    old = git(tree, 'rev-parse', 'HEAD')
    rec(tree, 'm7-x-r1-check.txt', 'make check', 'make check: all 251 files byte-identical', exit=int(failed), rev=old)
    tip = audit_commit(tree, 'a.txt', 'later', '[tools] later own task')
    text = f'# m7-x r1\n- make check: PASS' + (f' at {old}' if attributed else '') + f'\nTested: {tip}\nSTATUS: DONE\n'
    found = rp.lint_text(text, 'Checks: `make check`.', tree)
    assert ('U1' in rules(found)) == (not attributed or failed)


def test_worktree_nonancestor_cannot_hide_behind_tested_head(tree):
    parent = git(tree, 'rev-parse', 'HEAD')
    side = audit_commit(tree, 'a.txt', 'side', '[tools] side')
    git(tree, 'checkout', '-qb', 'other', parent)
    tip = audit_commit(tree, 'b.txt', 'other', '[tools] other')
    text = f'Worktree: {tree}, branch other, tip {side}\nTested: {tip}\nSTATUS: DONE\n'
    assert 'T1' in rules(rp.lint_text(text, None, tree))


@pytest.mark.parametrize('outcome,expected', [('PASS', True), ('FAIL', False), ('mismatched PASS', False), ('no clean tree', False)])
def test_detached_ci_gate_uses_requested_revision(tree, outcome, expected):
    old = git(tree, 'rev-parse', 'HEAD')
    tip = audit_commit(tree, 'a.txt', 'launch checkout', '[tools] later lane work')
    result_rev = tip if outcome == 'mismatched PASS' else old
    result = 'FAIL' if outcome == 'FAIL' else 'PASS'
    steps = 'check, pc-san-test-farm' + (', clean tree' if outcome != 'no clean tree' else '')
    body = (f'# checksummary: record v1\n# check: farm\n# command: tools/ci_local.sh --rev {old} --steps pc-san-test-farm\n'
            f'# rev: {tip}\n# exit: 0\n# ---\nci_local: {result_rev[:10]}: {result} ({steps}) in 50s\n')
    o = rp.retained_gate('synthetic-farm.txt', body, tree, None)
    assert (o['rev'] == old and o.get('ci_farm', False)) == expected


def test_historical_gate_without_old_retention_is_unchecked(tree):
    old = git(tree, 'rev-parse', 'HEAD')
    tip = audit_commit(tree, 'a.txt', 'later', '[tools] own task')
    rec(tree, 'm7-x-r1-check.txt', 'make check', 'make check: all 251 files byte-identical', rev=tip)
    notes = []
    text = f'# m7-x r1\n- make check: PASS at {old}\nTested: {tip}\nSTATUS: DONE\n'
    assert 'U1' not in rules(rp.lint_text(text, 'Checks: `make check`.', tree, notes=notes))
    assert any('unchecked' in msg for _, _, msg in notes)


def test_keepgoing_unsearched_job_does_not_borrow_another_jobs_credit(tree):
    base, tip = timed_retry(tree, 210)
    text = retry_report(base, tip) + ('\nFarm job 4kaz5izj cancelled while queued. '
        'Farm job 4pba6y1t searched for 600 s; bounded search is complete.\n')
    assert not any(tag == 'W2' for tag, _, _ in time_findings(tree, base, tip, text))


def test_gate_base_argument_is_not_its_result_revision(tree):
    old = git(tree, 'rev-parse', 'HEAD')
    rec(tree, 'm7-x-r1-old.txt', 'make check', 'make check: all 251 files byte-identical', exit=1, rev=old)
    tip = audit_commit(tree, 'a.txt', 'later', '[tools] own task')
    rec(tree, 'm7-x-r1-tip.txt', 'make check', 'make check: all 251 files byte-identical', rev=tip)
    text = f'# m7-x r1\n- make check BASE={old}: PASS\nTested: {tip}\nSTATUS: DONE\n'
    assert 'U1' not in rules(rp.lint_text(text, 'Checks: `make check`.', tree))


@pytest.mark.parametrize('context', ['--range BASE', 'from BASE', 'BASE=abc1234',
                                     '`--range` BASE', '--range `BASE`', '`--range BASE`',
                                     '`--range` `BASE`'])
def test_run_claim_range_endpoint_is_not_a_base_run(context):
    for suffix in (f'PASS ({context})', f'{context}: PASS'):
        assert rp.u_pass_claims(f'make check: {suffix}')[0][1] == 'tip'
    assert rp.u_exit_claims(f'make check: exit 0 ({context})')[0][1] == 'tip'


@pytest.mark.parametrize('context', ['at base', 'BASE', 'at base from BASE', 'at base --range BASE'])
def test_explicit_base_run_claim_keeps_its_label(context):
    assert rp.u_pass_claims(f'make check: PASS ({context})')[0][1] == 'base'
    assert rp.u_exit_claims(f'make check: exit 0 ({context})')[0][1] == 'base'


@pytest.mark.parametrize('line,label', [
    ('`make mergetests-range BASE=abc1234`: exit 1 at BASE (`.team/x.txt`)', 'base'),
    ('`tools/formlint.py --range BASE`: exit 1 at BASE (`.team/x.txt`)', 'base'),
    ('`make mergetests-range BASE=abc1234`: exit 0, `git diff BASE HEAD` empty', 'tip'),
    ('make check (`tools/y.py --range BASE`): PASS at BASE (`x`)', 'base'),
])
@pytest.mark.parametrize('claim', ['exit', 'pass'])
def test_run_claim_preserves_quoted_spans(line, label, claim):
    if claim == 'exit':
        line = line.replace('PASS', 'exit 0')
        claims = rp.u_exit_claims(line)
    else:
        line = line.replace('exit 1', 'PASS').replace('exit 0', 'PASS')
        claims = rp.u_pass_claims(line)
    assert claims
    assert all(result[1] == label for result in claims)


@pytest.mark.parametrize('outcome', ['cancelled while queued', 'expired in queue', 'queue-wait exit 2 without search'])
@pytest.mark.parametrize('searched_job', [False, True])
def test_keepgoing_wall_minutes_for_only_unsearched_jobs(tree, outcome, searched_job):
    base, tip = timed_retry(tree, duration=60, record=40)
    jobs = 'job 4kaz5izj' + ('; job 5kaz5izj' if searched_job else '')
    text = retry_report(base, tip, minutes=25).replace('Minutes', 'Client wall minutes including queue')
    text = text.replace('stopped FUNCTIONAL;', f'stopped FUNCTIONAL; {jobs};')
    text += f'\nFarm job 4kaz5izj {outcome}.\n'
    if searched_job:
        text += '\nFarm job 5kaz5izj searched for 1500 seconds.\n'
    found = time_findings(tree, base, tip, text)
    w1 = [msg for tag, _, msg in found if tag == 'W1']
    assert bool(w1) == (not searched_job), found
    assert not any(tag == 'W2' for tag, _, _ in found), found
    if w1:
        assert 'stopped at 0.00 min' in w1[0]
        assert 'tools/reporttime.py LEVER' in w1[0]


# --- [X1] claim coverage, [X2] carried tip-only failures (m7-retrotool16 r1, retro 2026-12-02 #1 and #2) ------------------------
def x1c(tree, base, tip):
    p = report(tree, tip, checks=f"- make check: OK\n\nReview range: `{base}..{tip}`.\n")
    infos = []
    return [x for x in rp.lint_text(p.read_text(), None, tree, report_path=p, infos=infos) if x[0] == "X1"], infos


def test_x1_an_unclaimed_edit_is_a_finding(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    found, _ = x1c(ntree, base, tip)
    assert len(found) == 2
    for path, x in zip(["config/symbols.us.main.txt", "src/main/cd.c"], sorted(x[2] for x in found)):
        assert f": {path}: no row of m7-x r1 in docs/claims.md at the parent" in x


def test_x1_a_claimed_range_passes_and_an_edit_after_the_release_fails(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    claims = ntree / "docs/claims.md"
    row = "| swfix | m7-x r1: `config/symbols.us.main.txt`, `src/main/cd.c` | {} |\n"
    claims.write_text(claims.read_text() + row.format("live"))
    git(ntree, "commit", "-qam", "[docs] m7-x r1: claim row")
    tip = sym_rename(ntree)
    assert x1c(ntree, base, tip)[0] == []
    claims.write_text(claims.read_text().replace(row.format("live"), row.format("released: done")))
    git(ntree, "commit", "-qam", "[docs] m7-x r1: release claim")
    tip = sym_rename(ntree, old="Cd_read", new="Cd_read_sector")
    found, _ = x1c(ntree, base, tip)
    assert found and all("already released at the parent (an edit after the release commit)" in x[2] for x in found)


def test_x1_a_brief_that_says_no_claim_rows_waives_the_rowless_edits(ntree):
    # m7-rel10name1-r1-review.md:7 (26 [X1] on a scratch-worktree task whose brief said "NO master merge, no claim rows")
    base = git(ntree, "rev-parse", "HEAD")
    tip = sym_rename(ntree)
    p = report(ntree, tip, checks=f"- make check: OK\n\nReview range: `{base}..{tip}`.\n")
    lint = lambda brief: ([x for x in rp.lint_text(p.read_text(), brief, ntree, report_path=p, infos=infos) if x[0] == "X1"])
    infos = []
    assert lint("Work there. **Replace Step 0: NO master merge, no claim rows** (the orchestrator merges).\n") == []
    assert any('[X1-info] the brief exempts claim rows ("NO master merge, no claim rows"): 2 path edit(s)' in x for x in infos)
    infos = []
    found = lint('This sweep teaches reportlint a brief\'s "no claim rows" exemption.\n')
    assert len(found) == 2 and all("no row of m7-x r1 in docs/claims.md at the parent" in x[2] for x in found)
    assert not any("exempts claim rows" in x for x in infos)
    infos = []                                      # at the very beginning of the brief (m7-postsweep1-r1-review.md #1)
    assert lint("No claim rows. Edit only docs/example.md.\n") == []
    assert any('[X1-info] the brief exempts claim rows ("No claim rows"): 2 path edit(s)' in x for x in infos)


def x1_commit(tree, subject, path=None, row=None):
    """One commit with SUBJECT that edits PATH and/or appends the claims ROW."""
    if path:
        (tree / path).write_text((tree / path).read_text() + "int x;\n" if (tree / path).exists() else "int x;\n")
    if row:
        (tree / "docs/claims.md").write_text((tree / "docs/claims.md").read_text() + row + "\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", subject)
    return git(tree, "rev-parse", "HEAD")


def test_x1_a_mixed_task_range_is_judged_by_each_commits_own_task(ntree):
    # the subjects of the m7-of3arg1fix1 review range (34 false findings against the reporting task's rows)
    base = git(ntree, "rev-parse", "HEAD")
    x1_commit(ntree, "[docs] m7-fp6split2: claim (live)", row="| decomp | m7-fp6split2 r1: `src/main/other.c` | live |")
    x1_commit(ntree, "[main] m7-fp6split2: Player_draw_prepare takes PL_WORK *", "src/main/other.c")
    tip = x1_commit(ntree, "[main] m7-fp6split2 r1: Effect_draw_queued_squares one-line marker", "src/main/other.c")
    found, infos = x1c(ntree, base, tip)
    assert found == [] and any(x.startswith("[X1-info] 3 commit(s) judged against their own task's claim rows") for x in infos)
    # the latest claimed attempt is the one a subject without an attempt means
    x1_commit(ntree, "[docs] m7-fp6split2 r2: claim", row="| decomp | m7-fp6split2 r2: `src/main/more.c` | live |")
    tip = x1_commit(ntree, "[main] m7-fp6split2: more", "src/main/more.c")
    assert x1c(ntree, base, tip)[0] == []


def test_x1_another_tasks_unclaimed_edit_and_an_unnamed_commit_still_fire(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    x1_commit(ntree, "[docs] m7-other r2: claim", row="| decomp | m7-other r2: `src/main/other.c` | live |")
    x1_commit(ntree, "[main] m7-other: a file its row does not hold", "src/main/more.c")
    x1_commit(ntree, "[main] m7-none r3: no row at all", "src/main/more.c")
    x1_commit(ntree, "[main] m7-x: the reporting task's own unclaimed edit", "src/main/more.c")
    tip = x1_commit(ntree, "[tools] a subject that names no task", "src/main/other.c")
    found = sorted(x[2] for x in x1c(ntree, base, tip)[0])
    assert len(found) == 4
    for want in ("src/main/more.c: not in m7-other r2's LIVE row", "src/main/more.c: no row of m7-none r3",
                 "src/main/more.c: no row of m7-x r1", "src/main/other.c: no row of m7-x r1"):
        assert sum(want in x for x in found) == 1, want


# [X2] reads runs from fixed forms only (m7-retrotool19, retro 2026-12-03 #2); anything else is an `unparsed` note.
def x2(text, rbase=None, rtip=None):
    found, notes = rp.carried_failures(text.rstrip("\n").split("\n"), rbase, rtip)
    return [m for _, _, m in found], [m for _, _, m in notes]


X2_TIP = "pytest tests/test_demo.py: 1 failed, 20 passed at tip\n"


def test_x2_review_16_1_mixed_base_summary():
    assert x2(X2_TIP + "pytest tests/test_demo.py at BASE: 1 failed, 20 passed\n") == ([], [])
    found, notes = x2(X2_TIP + "pytest tests/test_demo.py at BASE: 21 passed\n")
    assert len(found) == 1 and "0 at BASE: a tip-only failure" in found[0] and notes == []


def test_x2_review_16_2_another_files_base_run():
    found, notes = x2(X2_TIP + "pytest tests/test_other.py at BASE: 20 passed\n")
    assert len(found) == 1 and "no BASE run of the same files" in found[0] and notes == []


def test_x2_review_16fix1_1_and_2_several_runs_on_a_line_are_unparsed():
    for line in ("pytest tests/test_demo.py: 1 failed, 20 passed at tip, 21 passed at BASE",
                 "| tests/test_demo.py | tip: 1 failed, 20 passed | BASE: 21 passed |",
                 "pytest tests/test_demo.py: 1 failed at tip, pytest tests/test_other.py at BASE: 20 passed"):
        assert x2("## Carried environment failure\n" + line + "\n") == ([], ["unparsed: " + line])


def test_x2_prose_is_unparsed():
    for line in ("- 56 `tests/test_permute_farm.py` failures under MJS are environment-sensitive; carried.",
                 "`make mergetests-range BASE=e141fd5138` exited 2. Pytest: **17 failed, 5221 passed**.",
                 "- an earlier pytest run had 3 failed (fixed in abc1234)",
                 "pytest -k demo tests/test_demo.py: 1 failed at tip", "pytest -x tests/test_demo.py: 1 failed at tip",
                 "pytest tests/test_reportlint.py fails at BASE too"):
        assert x2(line) == ([], ["unparsed: " + line]), line


def test_x2_well_formed_reports_pass():
    assert x2("# r\n- `pytest tests/test_a.py`: 12 passed in 3.1s (MJS 261204-061552-a11d51)\n- mergetests: 0 failed\nSTATUS: DONE\n") == ([], [])
    base = "1234567abcdef1234567abcdef1234567abcdef0"
    assert x2("pytest tests/test_a.py: 2 failed\npytest tests/test_a.py: 2 failed, 9 passed at 1234567abc\n", base) == ([], [])
    assert x2("make mergetests-range BASE=abc1234: 3 failed, 9 passed at tip\nmake mergetests-range BASE=abc1234 at BASE: 3 failed\n") == ([], [])
    # the last run listed for a selection counts: a fixed failure is not carried
    assert x2(X2_TIP + "pytest tests/test_demo.py: 21 passed at tip\n") == ([], [])
    # a pasted reportlint diagnostic is no run
    assert x2("- reportlint ack [X2] `1 failure(s) at the tip in tests/test_a.py`: 1 failed at BASE too") == ([], [])


def test_x2_checksummary_records():
    rec = ("- demo-tests: no summary line; its last line `1 failed, 20 passed in 9.49s`%s (exit 1; `timeout 600 nice .venv/bin/python "
           "-m pytest -q tests/test_demo.py --basetemp /x`; range unrecorded at %s; lane refs: master 1111111111; output `.team/x.txt`)\n")
    tip, base = rec % ("", "71df8acddc"), rec % (" at BASE", "1234567abc")
    ends = "1234567abc" + "0" * 30, "71df8acddc" + "0" * 30
    assert x2(tip + base, *ends) == ([], [])
    assert len(x2(tip, *ends)[0]) == 1
    # no label: the recorded revision tells BASE from the tip
    assert x2(tip + rec % ("", "1234567abc"), *ends) == ([], [])
    # a label never makes another revision's run the tip's
    found, notes = x2(tip + (rec % (" at tip", "deadbeef00")).replace("1 failed, 20", "21"), *ends)
    assert len(found) == 1 and len(notes) == 1


def test_x2_review_19_1_another_revision_keeps_the_tip_failure():
    base, tip, old = "1" * 40, "2" * 40, "3" * 40          # OLD: a historical commit that is neither end
    fail = X2_TIP + "pytest tests/test_demo.py at BASE: 21 passed\n"
    for sha in (old, old[:10], "deadbee"):                 # `deadbee` resolves to nothing
        line = f"pytest tests/test_demo.py at {sha}: 21 passed"
        for ends in ((base, tip), (None, None)):
            found, notes = x2(fail + line, *ends)
            assert len(found) == 1 and "a tip-only failure" in found[0] and notes == ["unparsed: " + line]
    assert x2(fail + f"pytest tests/test_demo.py at {tip[:10]}: 21 passed", base, tip) == ([], [])
    # a run that states no revision does not replace the tip's failure either
    assert len(x2(fail + "pytest tests/test_demo.py: 21 passed", base, tip)[0]) == 1


def test_x2_lint_text_passes_the_submitted_tip(tmp_path):
    g = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=tmp_path, check=True,
                                  capture_output=True, text=True).stdout.strip()
    g("init", "-q", "-b", "master")
    shas = []
    for n in range(3):
        g("commit", "-q", "--allow-empty", "-m", f"c{n}")
        shas.append(g("rev-parse", "HEAD"))
    base, mid, tip = shas
    text = (f"# r\nReview range: `{base}..{tip}`\npytest tests/test_demo.py at {tip}: 1 failed, 20 passed\n"
            f"pytest tests/test_demo.py at {base}: 21 passed\n%sSTATUS: DONE\n")
    count = lambda more: [x[0] for x in rp.lint_text(text % more, None, str(tmp_path))].count("X2")
    assert count("") == count(f"pytest tests/test_demo.py at {mid}: 21 passed\n") == 1
    assert count("pytest tests/test_demo.py at deadbee: 21 passed\n") == 1
    assert count(f"pytest tests/test_demo.py at {tip}: 21 passed\n") == 0


def test_x2_wider_base_run():
    wide = "pytest tests/test_demo.py tests/test_other.py at BASE: %s\n"
    assert "0 at BASE" in x2(X2_TIP + wide % "40 passed")[0][0]
    found, notes = x2(X2_TIP + wide % "1 failed, 40 passed")
    assert found == [] and len(notes) == 1 and "may be theirs" in notes[0]
    assert x2("pytest tests/test_demo.py::test_a: 1 failed\n" + wide % "40 passed")[0] != []


def test_x2_through_lint_text():
    assert [x[0] for x in rp.lint_text("# r\n" + X2_TIP + "STATUS: DONE\n", None, None)].count("X2") == 1


# --- m7-checksumjob1 r1 (retrodocs2 review P3 1): an MJS job record (`checksummary.py record`) backs a PASS like a `run` record --

def mjs_record(tree, monkeypatch, tmp_path, jid, rev, state="done", exit=0, check="make check",
               line="make check: all 12 files byte-identical"):
    """Record fake MJS job JID (tests/fixtures/checksummary/fake_mjs.py) as the task's CHECK, through `checksummary record`."""
    import checksummary
    d = tmp_path / "mjs"
    d.mkdir(exist_ok=True)
    monkeypatch.setenv("FAKE_MJS_DIR", str(d))
    monkeypatch.setenv("CHECKSUMMARY_MJS", f"{sys.executable} {ROOT / 'tests/fixtures/checksummary/fake_mjs.py'}")
    argv = ["/opt/mml/entry.sh", rev, "bash", "-ec", check]
    (d / f"{jid}.json").write_text(json.dumps({"id": jid, "state": state, "active": False, "exit": exit, "argv": argv,
                                               "cmd": " ".join(argv), "cwd": "/w", "started": 1.0, "ended": 2.0}))
    (d / f"{jid}.log").write_text(f"{line}\nmjs-entry: exit={exit} wall=1s rev={rev}\n")
    assert checksummary.main(["record", "--task", "m7-x-r1", "--check", check, "--mjs-job", jid, "--tree", str(tree)]) \
        in (0, 1)
    return tree / ".team" / f"m7-x-r1-{check.replace(' ', '-')}.txt"


def test_checksumjob1_u1_accepts_a_finished_mjs_job_record(tree, monkeypatch, tmp_path):
    """Passing: a done job, exit 0, at the tip backs `make check: PASS` and `exit 0` (no U1, K3 or K4). Failing: the same claim
    with the job failed (exit 1) is U1."""
    head = git(tree, "rev-parse", "HEAD")
    p = mjs_record(tree, monkeypatch, tmp_path, "jA", head)
    brief = "Checks: `make check`.\n"
    cite = f"`.team/{p.name}`"
    for line in ("- make check: PASS\n", f"- make check: exit 0 ({cite})\n", f"- make check: green, MJS job jA ({cite})\n"):
        assert new_rules(tree, line, brief)[0] == [], line
    mjs_record(tree, monkeypatch, tmp_path, "jA", head, state="failed", exit=1, line="make: *** [check] Error 1")
    found, _ = new_rules(tree, "- make check: PASS\n", brief)
    # U1 for the claim; K4 for the failed run whose exit no line states
    assert sorted(r for r, _ in found) == ["K4", "U1"] and "recorded exit 1" in found[1][1] + found[0][1], found


def test_checksumjob1fix1_u1_k4_a_failed_job_with_exit_0_is_no_pass(tree, monkeypatch, tmp_path):
    """m7-checksumjob1 r1 review P2 #1: a job MJS marked `failed` with exit 0 backs neither `make check: PASS` nor `exit 0`
    (PASS: U1, and K4 for the failed-closed run no line states; `exit 0` citing the record: K3 on its line); the same job
    `done` with exit 0 backs both."""
    head = git(tree, "rev-parse", "HEAD")
    brief = "Checks: `make check`.\n"
    p = mjs_record(tree, monkeypatch, tmp_path, "jF", head, state="failed", exit=0)
    cite = f"`.team/{p.name}`"
    found, _ = new_rules(tree, "- make check: PASS\n", brief)
    assert sorted(r for r, _ in found) == ["K4", "U1"] and all("MJS job jF is failed" in x for _r, x in found), found
    found, _ = new_rules(tree, f"- make check: exit 0 ({cite})\n", brief)
    assert "K3" in {r for r, _ in found} and all("failed closed (MJS job jF is failed" in x for r, x in found if r == "K3"), \
        found
    found, _ = new_rules(tree, "- make check: exit 0\n", brief)          # uncited: the tip's runs (K4)
    assert "K4" in {r for r, _ in found} and any("but it failed closed (MJS job jF" in x for r, x in found if r == "K4"), found
    mjs_record(tree, monkeypatch, tmp_path, "jF", head)
    for line in ("- make check: PASS\n", f"- make check: exit 0 ({cite})\n"):
        assert new_rules(tree, line, brief)[0] == [], line


def test_checksumjob1_u1_flags_unfinished_missing_or_foreign_job_records(tree, monkeypatch, tmp_path):
    """A record whose job is not finished (a hand-edited `mjs state`), a missing record of a required check, and a record of a
    revision the tip does not contain each leave `make check: PASS` a U1 finding."""
    head = git(tree, "rev-parse", "HEAD")
    brief = "Checks: `make check`.\n"
    p = mjs_record(tree, monkeypatch, tmp_path, "jB", head)
    good = p.read_text()
    p.write_text(good.replace("# mjs state: done", "# mjs state: running"))
    found, _ = new_rules(tree, "- make check: PASS\n", brief)
    assert sorted(r for r, _ in found) == ["K4", "U1"], found
    assert all("MJS job jB is running" in x for _r, x in found), found
    p.unlink()
    rec(tree, "m7-x-r1-devicelint.txt", "devicelint", "devicelint --range: 0 finding(s)", rev=head)   # the task keeps records
    found, _ = new_rules(tree, "- make check: PASS\n", brief)
    assert [r for r, _ in found] == ["U1"] and "a check the brief requires" in found[0][1], found
    # a job at a side commit, recorded there, then the tip moves back to master: the tip does not contain it
    git(tree, "checkout", "-q", "-b", "side", "HEAD~1")
    (tree / "a.txt").write_text("side\n")
    git(tree, "commit", "-qam", "side")
    side = git(tree, "rev-parse", "HEAD")
    mjs_record(tree, monkeypatch, tmp_path, "jC", side)
    git(tree, "checkout", "-q", "-")
    assert git(tree, "rev-parse", "HEAD") == head
    found, _ = new_rules(tree, "- make check: PASS\n", brief)
    u1 = [x for r, x in found if r == "U1"]
    assert len(u1) == 1 and "does not contain" in u1[0] and {r for r, _ in found} <= {"U1", "K4"}, found


# --- m7-exrekey1fix1 (m7-exrekey1-r1-review.md #2, #3): a bare-name subject `[docs] subrechdr1fix2: ...` names that task --------
def test_x1_a_bare_name_subject_with_a_claim_row_is_that_tasks_commit(ntree):
    # the reviewer's example: 88d7b4fa14 `[docs] subrechdr1fix2: subrec28 carries ...` inside m7-exrekey1's range
    base = git(ntree, "rev-parse", "HEAD")
    x1_commit(ntree, "[docs] subrechdr1fix2: claim row",
              row="| lane3 | m7-subrechdr1fix2 r1: `docs/hard/hard-m7-subrec2.md`, `docs/hard/subrec-shared-carries.md` | live |")
    (ntree / "docs/hard").mkdir(parents=True, exist_ok=True)
    x1_commit(ntree, "[docs] subrechdr1fix2: subrec28 carries as rows 46-49", "docs/hard/hard-m7-subrec2.md")
    sha = x1_commit(ntree, "[docs] subrechdr1fix2: row 42 readers", "docs/hard/subrec-shared-carries.md")
    assert rp.commit_task(ntree, sha, "[docs] subrechdr1fix2: row 42 readers", "m7-x r1") == "m7-subrechdr1fix2 r1"
    found, infos = x1c(ntree, base, sha)
    assert found == [], found
    # the claim-row commit itself has no row at its parent (the reporting task's: it touches only docs/claims.md); the two edits are
    # m7-subrechdr1fix2's
    # m7-retrotool29: the claim-row commit, which changes only m7-subrechdr1fix2's row, is that task's too
    assert any(x.startswith("[X1-info] 3 commit(s) judged against their own task's claim rows") and "(m7-subrechdr1fix2 r1)" in x
               for x in infos), infos
    # judged against ITS rows: a path its row does not hold still fires, as that task's finding
    sha = x1_commit(ntree, "[docs] subrechdr1fix2: one more file", "docs/hard/other.md")
    found = x1c(ntree, base, sha)[0]
    assert len(found) == 1 and found[0][2].endswith(
        ": docs/hard/other.md: not in m7-subrechdr1fix2 r1's LIVE row at the parent (extend the claim in a commit before the edit); "
        "claim the path in a commit before the edit and keep the row live until the last commit "
        "(`tools/claimslint.py --range BASE..TIP --task ID`)"), found


def test_x1_a_bare_word_no_row_names_and_the_m7_form_keep_their_reading(ntree):
    base = git(ntree, "rev-parse", "HEAD")
    x1_commit(ntree, "[docs] m7-other r2: claim", row="| decomp | m7-other r2: `src/main/other.c` | live |")
    a = x1_commit(ntree, "[main] m7-other: the m7- form, supported before", "src/main/other.c")
    b = x1_commit(ntree, "[docs] progress: a bare word that no claim row names", "src/main/more.c")
    c = x1_commit(ntree, "[main] other r2: a bare name with its attempt", "src/main/other.c")
    assert rp.commit_task(ntree, a, "[main] m7-other: the m7- form, supported before", "m7-x r1") == "m7-other r2"
    assert rp.commit_task(ntree, b, "[docs] progress: a bare word that no claim row names", "m7-x r1") == "m7-x r1"
    assert rp.commit_task(ntree, c, "[main] other r2: a bare name with its attempt", "m7-x r1") == "m7-other r2"
    assert rp.commit_task(ntree, c, "[main] x: the reporting task's own bare name", "m7-x r1") == "m7-x r1"
    found = [x[2] for x in x1c(ntree, base, c)[0]]
    assert len(found) == 1 and "src/main/more.c: no row of m7-x r1 in docs/claims.md at the parent" in found[0], found


# --- m7-retrotool29 (retro 2026-12-09 #3): interleaved tasks on one lane; m7-subrec83-r1-review.md #2 (subrec75's 4a8725785c) -----
def subrec83_shape(ntree):
    """The reporting task m7-x r1 (subrec83's place) claims st17; m7-subrec75 r1 (reopened on the same lane) claims st14 and
    commits its repair inside m7-x's range. Returns BASE."""
    base = git(ntree, "rev-parse", "HEAD")
    for d in ("src/ovl/st14", "src/ovl/st17", "docs/naming"):
        (ntree / d).mkdir(parents=True, exist_ok=True)
    x1_commit(ntree, "[docs] m7-x: claim row", row="| farmhits | m7-x r1: `src/ovl/st17/stage_entry_and_health_hits.c`, `docs/naming/st17.md` | live |")
    x1_commit(ntree, "[docs] claims: reopen", row="| farmhits | m7-subrec75 r1: `src/ovl/st14/stage_entry_and_scene_25.c`, `docs/naming/st17.md` "
                                                 "| live: resumed red-check repair |")
    x1_commit(ntree, "[st17] m7-x: type two ObjHdr accesses", "src/ovl/st17/stage_entry_and_health_hits.c")
    return base


def test_x1_interleaved_other_tasks_commit_is_attributed_not_a_finding(ntree):
    base = subrec83_shape(ntree)
    sha = x1_commit(ntree, "[st14] subrec75: restore byte-identical timer stores", "src/ovl/st14/stage_entry_and_scene_25.c")
    tip = x1_commit(ntree, "[st17] m7-x: one more", "src/ovl/st17/stage_entry_and_health_hits.c")
    found, infos = x1c(ntree, base, tip)
    assert found == [], found
    info = [x for x in infos if x.startswith("[X1-info]") and "claim rows" in x]
    assert len(info) == 1 and f"{sha[:10]}: other task (m7-subrec75 r1)" in info[0], infos
    # its claim-row commit names no task in its subject; it changes only m7-subrec75's row, so it is that task's as well
    assert "claim-row commit" in info[0] and info[0].startswith("[X1-info] 2 commit(s)"), infos


def test_x1_interleaved_commit_naming_two_tasks_stays_a_finding(ntree):
    base = subrec83_shape(ntree)
    x1_commit(ntree, "[st14] subrec75: restore timer stores (m7-subrec84 carry)", "src/ovl/st14/stage_entry_and_scene_25.c")
    found, _infos = x1c(ntree, base, git(ntree, "rev-parse", "HEAD"))
    assert len(found) == 1 and "ambiguous attribution: its subject names m7-subrec75 r1 and also m7-subrec84" in found[0][2], found


def test_x1_interleaved_commit_touching_the_own_claim_stays_a_finding(ntree):
    base = subrec83_shape(ntree)
    x1_commit(ntree, "[docs] subrec75: naming section", "docs/naming/st17.md")      # both rows claim it
    found, _infos = x1c(ntree, base, git(ntree, "rev-parse", "HEAD"))
    assert len(found) == 1 and ("ambiguous attribution: its subject names m7-subrec75 r1, but it touches docs/naming/st17.md, "
                                "which m7-x r1's own LIVE row claims") in found[0][2], found


def test_x1_unnamed_interleaved_commit_uses_unique_same_lane_claim(ntree):
    base = subrec83_shape(ntree)
    tip = x1_commit(ntree, "[st14] text: restore timer stores", "src/ovl/st14/stage_entry_and_scene_25.c")
    found, infos = x1c(ntree, base, tip)
    assert found == [], found
    assert any(f"{tip[:10]}: other task (m7-subrec75 r1)" in info for info in infos), infos


# m7-retrotool29fix1 (m7-retrotool29-r1-review.md #1): [X1] shares claimslint's path: the reporting task plus a second task fails closed
def test_x1_own_prefix_subject_naming_a_second_task_fails_closed(ntree):
    base = subrec83_shape(ntree)
    sha = x1_commit(ntree, "[st17] m7-x r1: repair with m7-subrec75 r1", "src/ovl/st17/stage_entry_and_health_hits.c")
    assert rp.commit_task(ntree, sha, "[st17] m7-x r1: repair with m7-subrec75 r1", "m7-x r1") == "m7-x r1"
    found, infos = x1c(ntree, base, sha)
    assert [x[0] for x in found] == ["X1"] and (f"{sha[:7]}" in found[0][2] and "ambiguous attribution: its subject names m7-x r1 "
                                                 "and also m7-subrec75 (fail closed: not attributed;" in found[0][2]), found
    # the fixture's own claim-row commit of m7-subrec75 stays attributed; this commit must not be
    assert not any(f"{sha[:10]}: other task" in x for x in infos), infos


def test_x1_own_attempt_mentioned_later_naming_a_second_task_fails_closed(ntree):
    base = subrec83_shape(ntree)
    sha = x1_commit(ntree, "[st17] m7-subrec75 r1 fix, see m7-x r1", "src/ovl/st17/stage_entry_and_health_hits.c")
    assert rp.commit_task(ntree, sha, "[st17] m7-subrec75 r1 fix, see m7-x r1", "m7-x r1") == "m7-x r1"
    found, infos = x1c(ntree, base, sha)
    assert [x[0] for x in found] == ["X1"] and "ambiguous attribution: its subject names m7-x r1 and also m7-subrec75" in found[0][2]
    # the fixture's own claim-row commit of m7-subrec75 stays attributed; this commit must not be
    assert not any(f"{sha[:10]}: other task" in x for x in infos), infos


def test_x1_subject_naming_only_the_reporting_task_keeps_own_coverage(ntree):
    # neighbouring forms that keep today's result: only the reporting task (attempt, hyphen attempt, bare m7- name), or no task
    base = subrec83_shape(ntree)
    for subject in ("[st17] m7-x r1: one more", "[st17] m7-x-r1: one more", "[st17] m7-x: one more", "[st17] text: one more"):
        tip = x1_commit(ntree, subject, "src/ovl/st17/stage_entry_and_health_hits.c")
        found, infos = x1c(ntree, base, tip)
        assert found == [] and not any("ambiguous" in x or f"{tip[:10]}: other task" in x for x in infos), (subject, found, infos)
    # an unclaimed path under the own name stays the plain own-row finding
    tip = x1_commit(ntree, "[st14] m7-x r1: st14 too", "src/ovl/st14/stage_entry_and_scene_25.c")
    found = x1c(ntree, base, tip)[0]
    assert len(found) == 1 and found[0][2].split("; claim the path")[0].endswith(
        ": src/ovl/st14/stage_entry_and_scene_25.c: not in m7-x r1's LIVE row at the parent (extend the claim in a commit before the edit)"), found


# m7-retrotool29fix2 (m7-retrotool29fix1-r1-review.md #1): [X1]'s infrastructure cases. Each asserts the returned record AND its
# disposition: an unchecked note (`unchecked, not a pass`) in the second list, no finding, and never a silent pass
X1_UNKNOWN = "the report's own task attempt (`m7-NAME rN`) is unknown: its claim coverage is unchecked, not a pass"


@pytest.mark.parametrize("own", [None, "", "m7-x", "m7-x-r1"])
def test_x1_unknown_own_task_attempt_is_unchecked_not_a_pass(ntree, own):
    base = subrec83_shape(ntree)
    tip = x1_commit(ntree, "[st14] text: an unclaimed edit", "src/ovl/st14/unclaimed.c")
    infos = []
    assert rp.claim_coverage(ntree, base, tip, 7, own, infos) == ([], [("X1", 7, X1_UNKNOWN)])
    assert infos == []
    # the neighbouring known form judges the same range: one finding, no note
    found, notes = rp.claim_coverage(ntree, base, tip, 7, "m7-x r1", [])
    assert notes == [] and len(found) == 1 and ": src/ovl/st14/unclaimed.c: not in m7-x r1's LIVE row at the parent" in found[0][2]


def test_x1_unknown_own_task_in_a_report_is_an_unchecked_note_end_to_end(ntree):
    # a report whose name and title give no `m7-NAME rN`: lint_text records the X1 note, prints no X1 finding
    base = subrec83_shape(ntree)
    tip = x1_commit(ntree, "[st14] text: an unclaimed edit", "src/ovl/st14/unclaimed.c")
    p = ntree / ".team/notes.md"
    p.write_text(f"# notes\n## Checks\n- make check: OK\n\nReview range: `{base}..{tip}`.\nTested: {tip} (make check)\nSTATUS: DONE\n")
    notes, infos = [], []
    found = rp.lint_text(p.read_text(), None, ntree, report_path=p, notes=notes, infos=infos)
    assert [x for x in found if x[0] == "X1"] == [], found
    assert [n for n in notes if n[0] == "X1"] == [("X1", 5, X1_UNKNOWN)], notes


@pytest.mark.parametrize("rng", ["bogus", "tipless"])
def test_x1_git_error_is_unchecked_not_a_pass(ntree, rng):
    base = subrec83_shape(ntree)
    tip = x1_commit(ntree, "[st14] text: an unclaimed edit", "src/ovl/st14/stage_entry_and_scene_25.c")
    if rng == "bogus":                                   # BASE names no commit; the tip still has docs/claims.md
        base = "0123456789abcdef0123456789abcdef01234567"
    else:                                                # TIP names no commit; BASE has docs/claims.md
        tip = "fedcba9876543210fedcba9876543210fedcba98"
    found, notes = rp.claim_coverage(ntree, base, tip, 9, "m7-x r1", [])
    assert found == [] and len(notes) == 1, (found, notes)
    rule, line, text = notes[0]
    assert (rule, line) == ("X1", 9) and text.startswith("claim coverage unchecked (") and text.endswith("): not a pass")
    assert "rev-list" in text or "fatal" in text, text


@pytest.mark.parametrize("error", [PermissionError(13, "Permission denied", "docs/claims.md"), OSError(5, "Input/output error")])
def test_x1_unreadable_claims_is_unchecked_not_a_pass(ntree, monkeypatch, error):
    # the claims cannot be read at all (an OSError while claimslint reads them): one unchecked note, no finding, no pass
    base = subrec83_shape(ntree)
    tip = git(ntree, "rev-parse", "HEAD")

    def boom(*_a, **_k):
        raise error
    monkeypatch.setattr(rp.claimslint, "attributed_findings", boom)
    found, notes = rp.claim_coverage(ntree, base, tip, 3, "m7-x r1", [])
    assert found == [] and notes == [("X1", 3, f"claim coverage unchecked ({str(error)[:120]}): not a pass")], notes


def test_x1_claims_unparseable_at_a_parent_fail_closed_as_a_finding(ntree):
    # docs/claims.md readable but holding no table at an edit's parent: no row of the task can be read, so the edit is a finding
    base = subrec83_shape(ntree)
    (ntree / "docs/claims.md").write_text("garbled: not a claims table\n")
    git(ntree, "commit", "-qam", "[docs] claims garbled")
    tip = x1_commit(ntree, "[st17] m7-x: one more", "src/ovl/st17/stage_entry_and_health_hits.c")
    found, notes = rp.claim_coverage(ntree, base, tip, 4, "m7-x r1", [])
    assert notes == [] and len(found) == 1, (found, notes)
    assert found[0][2].split("; claim the path")[0].endswith(
        ": src/ovl/st17/stage_entry_and_health_hits.c: no row of m7-x r1 in docs/claims.md at the parent (claim before the first edit)"), found


def test_x1_no_claims_file_at_either_end_is_info_only_not_a_pass(ntree):
    # a synthetic repo with no docs/claims.md at BASE or TIP: not covered, one info line, neither a finding nor a note
    git(ntree, "rm", "-q", "docs/claims.md")
    git(ntree, "commit", "-qm", "no claims")
    base = git(ntree, "rev-parse", "HEAD")
    (ntree / "src/main/cd.c").write_text("int y;\n")
    git(ntree, "commit", "-qam", "edit")
    infos = []
    assert rp.claim_coverage(ntree, base, git(ntree, "rev-parse", "HEAD"), 2, "m7-x r1", infos) == ([], [])
    assert infos == ["[X1-info] no docs/claims.md at BASE or TIP: claim coverage not run"]
