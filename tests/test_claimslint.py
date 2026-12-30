"""tools/claimslint.py, the lint that keeps the docs/claims.md table in one piece: a clean table, text after it, the split the m7-famport3
review found (a blank line among the rows), cell counts with pipes in backticks or escaped, the `<!-- rename:keep -->` marker, and the
command line (exit 0 clean, 1 problems, 2 unreadable file). Nothing here needs game data."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "claimslint.py"
sys.path.insert(0, str(ROOT / "tools"))
import claimslint  # noqa: E402

HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"


def run(*args, cwd=ROOT):
    r = subprocess.run([sys.executable, str(TOOL), *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout, r.stderr


def test_clean_table_with_text_after():
    assert claimslint.check(HEAD + "| lane1 | a | done |\n| lane3 | b | active |\n\n## Coordination\n\ntext\n") == []


def test_blank_line_splits_table():
    problems = claimslint.check(HEAD + "| lane1 | a | done |\n\n| lane3 | b | active |\n")
    assert len(problems) == 1 and "line 7" in problems[0] and "a blank line at line 6" in problems[0]


def test_text_line_splits_table():
    problems = claimslint.check(HEAD + "| lane1 | a | done |\nnote\n| lane3 | b | active |\n")
    assert len(problems) == 1 and "a line that is not a row" in problems[0]


def test_cell_counts():
    assert "2 cells" in claimslint.check(HEAD + "| lane1 | a |\n")[0]
    assert "4 cells" in claimslint.check(HEAD + "| lane1 | a | b | c |\n")[0]
    assert "empty state cell" in claimslint.check(HEAD + "| lane1 | a |  |\n")[0]


def test_pipes_in_code_and_escapes_are_not_borders():
    assert claimslint.check(HEAD + "| lane1 | `a | b` and x \\| y | done |\n") == []


def test_marker_and_unclosed_row():
    assert claimslint.check(HEAD + "| lane1 | a | done | <!-- rename:keep -->\n") == []
    assert "does not end" in claimslint.check(HEAD + "| lane1 | a | done\n")[0]


def test_missing_header_or_delimiter():
    assert "header" in claimslint.check("| lane1 | a | done |\n")[0]
    assert "followed by" in claimslint.check("| lane | scope | state |\n| lane1 | a | done |\n")[0]


def test_command_line(tmp_path):
    good, bad = tmp_path / "good.md", tmp_path / "bad.md"
    good.write_text(HEAD + "| lane1 | a | done |\n")
    bad.write_text(HEAD + "| lane1 | a | done |\n\n| lane3 | b | active |\n")
    assert run(str(good))[0] == 0
    rc, _, err = run(str(bad))
    assert rc == 1 and err.startswith("claimslint: ")
    assert run(str(tmp_path / "missing.md"))[0] == 2


def test_repository_file_is_clean():
    assert run()[0] == 0


# --- m7-orchtool1: --ours (mergetip.sh's union check) and --stale (report only) ---------------------------------------------------
def test_union_copies():
    ours = HEAD + "| lane1 | a | done |\n| lane3 | b | active |\n"
    assert claimslint.union_copies(ours + "| lane5 | c | open |\n", ours) == []
    p = claimslint.union_copies(ours + "| lane1 | a | done |\n", ours)
    assert len(p) == 1 and p[0].startswith("line 7: an exact copy of a row the ours side already has: | lane1 | a | done |")
    p = claimslint.union_copies(ours + "| lane5 | c | open |\n| lane5 | c | open |\n", ours)
    assert len(p) == 1 and "line 8: a row the union put in twice" in p[0]
    # a row ours itself holds twice may stay twice, not three times
    twice = ours + "| lane1 | a | done |\n"
    assert claimslint.union_copies(twice, twice) == [] and len(claimslint.union_copies(twice + "| lane1 | a | done |\n", twice)) == 1


def test_a_union_copy_above_the_header_is_found(tmp_path):
    """m7-orchtool1fix (review P2 #4): a three-way union where the incoming side adds a claim where master added one and repeats
    master's row above the header; both validators started below the header and found nothing."""
    base = HEAD + "| lane1 | a | done |\n"
    ours = base + "| lane1 | x | open |\n"
    theirs = "| lane1 | x | open |\n" + base + "| lane5 | y | open |\n"
    files = {}
    for name, text in (("base", base), ("ours", ours), ("theirs", theirs)):
        files[name] = tmp_path / name
        files[name].write_text(text)
    subprocess.run(["git", "merge-file", "--union", files["ours"], files["base"], files["theirs"]], check=True)
    union = files["ours"].read_text()
    assert union.count("| lane1 | x | open |") == 2 and union.index("| lane1 | x | open |") < union.index("| lane | scope |")
    assert any("line 1: row outside the table: above the" in p for p in claimslint.check(union))
    assert any("line 7: an exact copy of a row the ours side already has: | lane1 | x | open |" in p
               for p in claimslint.union_copies(union, ours))
    assert claimslint.check(HEAD.replace("# Claims", "| a | b | c |")) and claimslint.check("|x\n" + HEAD)
    assert claimslint.check(base) == []


def test_ours_on_the_command_line(tmp_path):
    ours, f = tmp_path / "ours.md", tmp_path / "claims.md"
    ours.write_text(HEAD + "| lane1 | a | done |\n")
    f.write_text(HEAD + "| lane1 | a | done |\n| lane1 | a | done |\n")
    code, _, err = run("--ours", str(ours), str(f))
    assert code == 1 and "an exact copy of a row the ours side already has" in err
    f.write_text(HEAD + "| lane1 | a | done |\n| lane1 | b | done |\n")
    assert run("--ours", str(ours), str(f))[0] == 0
    assert run("--ours", str(tmp_path / "missing.md"), str(f))[0] == 2


def g(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


def test_stale(tmp_path):
    """Rows not `released` whose task is done (--tasks) and named by a commit on master; the merge that brought it in is named."""
    r = tmp_path / "repo"
    r.mkdir()
    g(r, "init", "-q", "-b", "master")
    g(r, "config", "user.name", "Claimslint test")
    g(r, "config", "user.email", "claimslint@example.invalid")
    g(r, "commit", "-q", "--allow-empty", "-m", "init")
    g(r, "checkout", "-q", "-b", "lane")
    g(r, "commit", "-q", "--allow-empty", "-m", "[sym] m7-alpha r1: a rename")
    g(r, "commit", "-q", "--allow-empty", "-m", "[docs] m7-gamma r2: docs")
    g(r, "checkout", "-q", "master")
    g(r, "merge", "-q", "--no-ff", "-m", "Merge lane at x: alpha", "lane")
    g(r, "commit", "-q", "--allow-empty", "-m", "[tools] direct\n\nbody names m7-beta r1")
    (r / "docs").mkdir()
    (r / "docs/claims.md").write_text(HEAD + "| swfix | m7-alpha r1: names | review |\n"          # line 5: stale, via the merge
                                      "| swfix | m7-beta r1: tool | done |\n"                     # line 6: stale, on master directly
                                      "| swfix | m7-gamma r2: docs | released 11-21 |\n"         # released: not listed
                                      "| swfix | m7-delta r1: open | active |\n"                  # no commit: not listed
                                      "| swfix | m7-gamma r1: old attempt | review |\n"          # r1 not done, r2's commit not r1's
                                      "| swfix | m7-probe r1: x | active: needs m7-alpha r1 |\n"  # P3 #6: its own task is probe
                                      "| swfix | `func_1` (m7-beta r1) | open |\n"               # own task not told: unsure
                                      "| m7-alpha-r1 | tool | review |\n")                       # line 12: first cell, dash form
    (tmp_path / "tasks").write_text("mml-m7-alpha-r1 done\nm7-beta-r1 done  # short form\nmml-m7-gamma-r2 done\n"
                                    "mml-m7-delta-r1 done\nmml-m7-gamma-r1 running\nmml-m7-probe-r1 running\n")
    code, out, err = run("--stale", "--tasks", str(tmp_path / "tasks"), cwd=r)
    assert code == 0, err
    lines = out.splitlines()
    assert len(lines) == 5 and lines[-2].startswith("claimslint: --stale: 3 row(s) of done, merged tasks not marked released")
    assert lines[-1] == "claimslint: --stale: 1 row(s) not released whose own task cannot be told (unsure, left out)"
    assert lines[2].startswith("claimslint: stale: docs/claims.md:12: m7-alpha r1 done;")
    assert ":10:" not in out and ":11:" not in out
    assert lines[0].startswith("claimslint: stale: docs/claims.md:5: m7-alpha r1 done; named by ") and "[sym] m7-alpha r1" in lines[0]
    assert "first on master in " in lines[0] and "Merge lane at x: alpha" in lines[0]
    assert lines[1].startswith("claimslint: stale: docs/claims.md:6: m7-beta r1 done;") and lines[1].endswith("[tools] direct")
    assert (r / "docs/claims.md").read_text().count("review") == 3        # report only: nothing edited
    # a task servbot does not know (no --tasks entry) is never listed
    (tmp_path / "tasks").write_text("")
    assert run("--stale", "--tasks", str(tmp_path / "tasks"), cwd=r)[1].splitlines() == [
        "claimslint: --stale: 0 row(s) of done, merged tasks not marked released (report only, nothing edited)",
        "claimslint: --stale: 1 row(s) not released whose own task cannot be told (unsure, left out)"]


# --- m7-claimsarch1: docs/claims.md keeps the live rows, docs/claims-archive.md the moved ones -------------------------------------
AHEAD = "# Claims archive\n\nAppend-only.\n\n| lane | scope | state |\n|---|---|---|\n"


def test_archive_moves_released_rows_and_drops_archived_copies():
    text = (HEAD + "| lane3 | m7-new r1: x | in progress |\n| lane6 | m7-old r1: y | released: done |\n"
            "| decomp | m7-gone r1: z | done |\n\n## Note\n\ntext\n")
    archive = AHEAD + "| decomp | m7-gone r1: z | done |\n"
    new, arch, why = claimslint.archive_rows(text, archive)
    assert new == HEAD + "| lane3 | m7-new r1: x | in progress |\n\n## Note\n\ntext\n"   # live row and the text after stay
    assert arch == archive + "| lane6 | m7-old r1: y | released: done |\n"                # appended at the end, never twice
    assert why == {"released": 1, "already archived (dropped)": 1}
    assert claimslint.archive_rows(new, arch) == (new, arch, {})                         # a second sweep changes nothing


def test_archive_with_servbot_states():
    """--servbot: a row is over when every attempt and fix round of its task is finished, or Servbot has no record of it."""
    rows = ["| a | m7-done r1: x | in progress |", "| a | m7-fixing r1: x | in progress |",
            "| a | m7-older: x | in progress |", "| a | m7-live r2: x | review |", "| a | notes only | in progress |",
            "| a | notes only | done |", "| a | m7-again r1: x | in progress |"]
    states = {"mml-m7-done-r1": "done", "mml-m7-fixing-r1": "done", "mml-m7-fixingfix-r1": "queued",
              "mml-m7-live-r1": "done", "mml-m7-live-r2": "running", "mml-m7-again-r1": "done", "mml-m7-again-r2": "queued",
              "mml-m7-done-r1-review": "queued"}       # a review of a done task does not keep its row live
    new, arch, why = claimslint.archive_rows(HEAD + "".join(r + "\n" for r in rows), AHEAD, states)
    kept = [line for _, line in claimslint.table_rows(new)]
    assert kept == [rows[1], rows[3], rows[4], rows[6]]   # open fix round, running attempt, open state, a newer attempt queued
    assert [line for _, line in claimslint.table_rows(arch)] == [rows[0], rows[2], rows[5]]
    assert why == {"task finished in Servbot": 1, "task has no Servbot record (historical)": 1, "no task named, state closed": 1}


def test_archived_copy_is_refused(tmp_path):
    """A row the archive holds word for word is back in docs/claims.md (a union merge resurrected it): refused, with the fix."""
    claims, archive = tmp_path / "claims.md", tmp_path / "archive.md"
    claims.write_text(HEAD + "| lane3 | m7-new r1: x | in progress |\n| decomp | m7-gone r1: z | done |\n")
    archive.write_text(AHEAD + "| decomp | m7-gone r1: z | done |\n")
    assert run(str(claims))[0] == 0                       # another FILE: no archive unless named
    rc, _, err = run("--archive-file", str(archive), str(claims))
    assert rc == 1 and "line 6: a row docs/claims-archive.md already holds" in err and "--archive" in err
    archive.write_text(AHEAD + "| decomp | m7-gone r1: z | done |\n\n| split | table | x |\n")
    rc, _, err = run("--archive-file", str(archive), str(tmp_path / "missing.md"))
    assert rc == 2
    rc, _, err = run("--archive-file", str(archive), str(claims))
    assert rc == 1 and f"claimslint: {archive}: line 9: row outside the table" in err


def test_archive_command_line(tmp_path):
    (tmp_path / "docs").mkdir()
    claims, archive = tmp_path / "docs/claims.md", tmp_path / "docs/claims-archive.md"
    claims.write_text(HEAD + "| lane3 | m7-new r1: x | in progress |\n| lane6 | m7-old r1: y | released |\n")
    assert run("--archive", cwd=tmp_path)[0] == 2         # no archive yet: its header comes from the move, never invented
    archive.write_text(AHEAD)
    tasks = tmp_path / "tasks.txt"
    tasks.write_text("m7-new-r1 done\n")
    rc, out, _ = run("--archive", "--tasks", str(tasks), cwd=tmp_path)
    assert rc == 0 and out.splitlines()[-1] == "claimslint: --archive: 2 row(s) out of docs/claims.md, 0 left; 2 in docs/claims-archive.md"
    assert claims.read_text() == HEAD and run(cwd=tmp_path)[0] == 0
    claims.write_text(HEAD + "| lane6 | m7-old r1: y | released |\n")    # a merge brought it back
    rc, _, err = run(cwd=tmp_path)                        # the default FILE is compared with the default archive
    assert rc == 1 and "already holds" in err


def test_staged_checks_the_archive(tmp_path):
    r = tmp_path / "repo"
    (r / "docs").mkdir(parents=True)
    g(r, "init", "-q", "-b", "master")
    (r / "docs/claims.md").write_text(HEAD + "| lane6 | m7-old r1: y | released |\n")
    (r / "docs/claims-archive.md").write_text(AHEAD + "| lane6 | m7-old r1: y | released |\n")
    g(r, "add", "docs/claims.md")
    g(r, "-c", "user.name=t", "-c", "user.email=t@example.invalid", "commit", "-q", "-m", "claims")
    g(r, "add", "docs/claims-archive.md")                 # only the archive staged: still checked against claims.md
    rc, _, err = run("--staged", cwd=r)
    assert rc == 1 and "docs/claims.md (staged): line 5: a row docs/claims-archive.md already holds" in err


def test_archive_keeps_a_changes_review_whose_work_is_not_on_master():
    """Ruling 23: a done task an attempt of which had a CHANGES review stays live while that attempt's own work is not proved in
    master (PENDING(id)); once it is, or when no attempt's latest review said CHANGES, the row is over."""
    rows = ["| a | m7-redo r1: x | in progress |", "| a | m7-landed r1: x | in progress |", "| a | m7-again: x | in progress |",
            "| a | m7-older: x | in progress |"]
    text = HEAD + "".join(r + "\n" for r in rows)
    states = {"mml-m7-redo-r1": "done", "mml-m7-landed-r1": "done", "mml-m7-again-r1": "done", "mml-m7-again-r2": "done",
              "mml-m7-older-r1": "done", "mml-m7-older-r2": "done"}
    changes = {"mml-m7-redo-r1", "mml-m7-landed-r1", "mml-m7-again-r1", "mml-m7-older-r1"}
    pending = lambda tid: tid in ("mml-m7-redo-r1", "mml-m7-older-r1")   # older-r1's work is off master, older-r2 approved
    new, _, why = claimslint.archive_rows(text, AHEAD, states, changes, pending)
    assert [line for _, line in claimslint.table_rows(new)] == [rows[0], rows[3]]   # an earlier attempt's CHANGES counts too
    assert why == {"task finished in Servbot": 2}


def test_archive_keeps_a_finished_fix_round_with_an_open_changes_review():
    """m7-claimsarch1fix (claimsarch1 review P2): the CHANGES check covers the fix rounds too. A finished fix round whose own
    review said CHANGES keeps its parent's row live while the fix's work is not in master; an APPROVEd fix round, or a CHANGES
    fix round whose work landed, lets the sweep move it. At fe331c0403 the first row was archived ("task finished in Servbot")."""
    row = "| lane3 | m7-demo r1: src/main/example.c | in review |"
    states = {"mml-m7-demo-r1": "done", "mml-m7-demofix-r1": "done", "mml-m7-demofix-r1-review": "done"}
    new, arch, why = claimslint.archive_rows(HEAD + row + "\n", AHEAD, states, {"mml-m7-demofix-r1"}, lambda tid: True)
    assert [line for _, line in claimslint.table_rows(new)] == [row] and why == {}       # live: retained, nothing moved
    assert claimslint.table_rows(arch) == []
    for changes, pending in (((), lambda tid: True),                                    # the fix round was approved
                             ({"mml-m7-demofix-r1"}, lambda tid: tid != "mml-m7-demofix-r1")):   # its work landed in master
        new, arch, why = claimslint.archive_rows(HEAD + row + "\n", AHEAD, states, changes, pending)
        assert claimslint.table_rows(new) == [] and [line for _, line in claimslint.table_rows(arch)] == [row]
        assert why == {"task finished in Servbot": 1}
    states2 = dict(states, **{"mml-m7-demofix2-r1": "done"})                            # every fix round, not just the first
    new, _, _ = claimslint.archive_rows(HEAD + row + "\n", AHEAD, states2, {"mml-m7-demofix2-r1"}, lambda tid: True)
    assert [line for _, line in claimslint.table_rows(new)] == [row]


def test_servbot_states_uses_the_latest_verdict_and_each_reviewed_tasks_landing(tmp_path, monkeypatch):
    """--servbot shares namepreflight's ruling-23 classification: CHANGES is a task's latest finished verdict (a later APPROVE
    clears it, a queued review leaves it), and PENDING(id) holds until that reviewed task's own work is proved in master."""
    r = tmp_path / "repo"
    r.mkdir()
    g(r, "init", "-q", "-b", "master")
    g(r, "-c", "user.name=t", "-c", "user.email=t@example.invalid", "commit", "-q", "--allow-empty", "-m", "[docs] m7-old r1: on master")
    g(r, "checkout", "-q", "-b", "lane3")
    g(r, "-c", "user.name=t", "-c", "user.email=t@example.invalid", "commit", "-q", "--allow-empty", "-m", "[sym] m7-redofix r1: names")
    g(r, "checkout", "-q", "master")
    monkeypatch.chdir(r)
    ch, ok = "VERDICT: CHANGES REQUESTED", "VERDICT: APPROVE"
    rev = lambda of, note, fin, state="done": {"id": f"{of}-review", "of": of, "state": state, "note": note, "finished": fin,
                                                "created": fin}
    tasks = [{"id": "mml-m7-old-r1", "state": "done"}, {"id": "mml-m7-redo-r1", "state": "done"},
             {"id": "mml-m7-redofix-r1", "state": "done"}, {"id": "mml-m7-twice-r1", "state": "done"},
             rev("mml-m7-old-r1", ch, 100.0), rev("mml-m7-redofix-r1", ch, 100.0), rev("mml-m7-redo-r1", ok, 90.0),
             rev("mml-m7-twice-r1", ch, 100.0), dict(rev("mml-m7-twice-r1", ok, 200.0), id="mml-m7-twice-r1-review2"),
             dict(rev("mml-m7-redofix-r1", None, None, "queued"), id="mml-m7-redofix-r1-review2")]
    monkeypatch.setattr(claimslint, "servbot_json", lambda *a: tasks if a == ("ls", "--all") else [])
    states, changes, pending = claimslint.servbot_states()
    assert changes == {"mml-m7-old-r1", "mml-m7-redofix-r1"} and states["mml-m7-redofix-r1"] == "done"
    assert pending("mml-m7-redofix-r1") and not pending("mml-m7-old-r1")   # off master / its own attempt named on master
    row = "| lane3 | m7-redo r1: x | in review |"
    new, _, _ = claimslint.archive_rows(HEAD + row + "\n", AHEAD, states, changes, pending)
    assert [line for _, line in claimslint.table_rows(new)] == [row]


# --- m7-retrotool8 r1 (retro 2026-11-27 #3): only a genuine release leaves docs/claims.md. With Servbot's states, a row that says
# `released` while its task still holds the claim (the release came in the task's last commit, before it was over, or before a
# parked farm test; m7-stgfam5plus6 r1 review P3 #4: pcbounds3 "released" while parked) stays live. ---
def test_archive_with_servbot_moves_a_released_row_only_when_its_task_is_over():
    """Failing control (BASE moved all five): a released row whose task is running, parked, ready or queued again, or done
    with a CHANGES review whose work is not in master, stays. Valid counterpart: the task done (no CHANGES), done with its
    CHANGES fix landed, or unknown to Servbot (before the queue), and a released row that names no task: moved."""
    held = ["| a | m7-run r1: x | released: committed |", "| a | m7-park r1: x | released: farm test parked |",
            "| a | m7-ready r1: x | released |", "| a | m7-redo r1: x | released |", "| a | m7-chg r1: x | released |"]
    over = ["| a | m7-done r1: x | released |", "| a | m7-fixed r1: x | released |", "| a | m7-old r1: x | released |",
            "| a | notes only | released |"]
    states = {"mml-m7-run-r1": "running", "mml-m7-park-r1": "parked", "mml-m7-ready-r1": "ready",
              "mml-m7-redo-r1": "failed", "mml-m7-redo-r2": "queued", "mml-m7-chg-r1": "done",
              "mml-m7-done-r1": "done", "mml-m7-fixed-r1": "done", "mml-m7-fixedfix-r1": "done"}
    changes = {"mml-m7-chg-r1", "mml-m7-fixed-r1"}
    pending = lambda tid: tid == "mml-m7-chg-r1"                      # fixed-r1's CHANGES work landed through its fix round
    text = HEAD + "".join(r + "\n" for r in held + over)
    kept = []
    new, arch, why = claimslint.archive_rows(text, AHEAD, states, changes, pending, kept)
    assert [line for _, line in claimslint.table_rows(new)] == held and kept == held
    assert [line for _, line in claimslint.table_rows(arch)] == over and why == {"released": 4}
    # without Servbot (mergetip's staged sweep) the release text alone decides, as before
    new, arch, why = claimslint.archive_rows(text, AHEAD)
    assert claimslint.table_rows(new) == [] and why == {"released": 9}


def test_archive_command_line_keeps_a_released_row_of_a_parked_task(tmp_path):
    """The command line (--tasks, the --servbot file form): the parked task's released row stays, with its own count line."""
    (tmp_path / "docs").mkdir()
    claims, archive = tmp_path / "docs/claims.md", tmp_path / "docs/claims-archive.md"
    claims.write_text(HEAD + "| lane3 | m7-park r1: x | released |\n| lane6 | m7-old r1: y | released |\n")
    archive.write_text(AHEAD)
    tasks = tmp_path / "tasks.txt"
    tasks.write_text("m7-park-r1 parked\nm7-old-r1 done\n")
    rc, out, _ = run("--archive", "--tasks", str(tasks), cwd=tmp_path)
    assert rc == 0 and out.splitlines() == [
        "claimslint: --archive: 1 row(s): released",
        "claimslint: --archive: 1 released row(s) kept: the task is still live in Servbot (not over yet)",
        "claimslint: --archive: 1 row(s) out of docs/claims.md, 1 left; 1 in docs/claims-archive.md"], out
    assert claims.read_text() == HEAD + "| lane3 | m7-park r1: x | released |\n"
    tasks.write_text("m7-park-r1 done\nm7-old-r1 done\n")             # the task is over: the next sweep moves it
    rc, out, _ = run("--archive", "--tasks", str(tasks), cwd=tmp_path)
    assert rc == 0 and claims.read_text() == HEAD, out


def test_finished_states_are_servbots_states_that_hold_no_claim():
    """claimslint's FINISHED (a row is over only when every attempt and fix round is in one) is exactly Servbot's task states less
    queued and core.HOLDING, so no state whose claim Servbot still enforces is read as over (skipped without Servbot's source)."""
    import os
    import re

    import pytest
    src = Path(os.environ.get("SERVBOT_SRC") or Path.home() / "servbot") / "servbot" / "core.py"
    if not src.is_file():
        pytest.skip(f"no Servbot source at {src.parent.parent} (set SERVBOT_SRC)")
    text = src.read_text()
    got = {}
    for name in ("TASK_STATES", "HOLDING"):
        m = re.search(rf"^{name} = \(([^)]*)\)", text, re.M)
        assert m, f"servbot core.{name} not found"
        got[name] = set(re.findall(r'"(\w+)"', m.group(1)))
    assert set(claimslint.FINISHED) == got["TASK_STATES"] - got["HOLDING"] - {"queued"}, got


# --- m7-toolcarry5 r1 (carried row 223): lanes write `LIVE` claim rows; they and the other open words lanes use read open -----
@pytest.mark.parametrize("state", ["LIVE", "live", "LIVE: in progress", "live: step 2 of 4", "LIVE (reopened 2026-12-02)",
                                   "Live; fix round", "running; BASE abc", "active; review fixes only",
                                   "done, review pending (decomp)", "done 2026-11-10, parked on the farmtest: R1"])
def test_live_and_other_open_words_read_open(state):
    assert not claimslint.is_closed(state)


@pytest.mark.parametrize("state", ["released", "released: LIVE work landed", "done 2026-10-09", "dropped", "finished",
                                   "released 2026-12-01: parked-copy promoted"])
def test_closed_words_stay_closed(state):
    assert claimslint.is_closed(state)


# --- --range BASE..TIP --task ID: claim coverage (m7-retrotool16, retro 2026-12-02 #1) ----------------------------------------
# Each fixture is a small repo whose range has the shape of one cited review (each must flag), plus a clean range, a row that
# grows mid-range before its edit, and a master merge in the range (skipped). TASK's row is what the range must stay inside.
TASK = "mml-m7-demo-r1"


class Range:
    def __init__(self, tmp_path):
        self.r = tmp_path / "repo"
        self.r.mkdir()
        g(self.r, "init", "-q", "-b", "master")
        g(self.r, "config", "user.name", "Claimslint test")
        g(self.r, "config", "user.email", "claimslint@example.invalid")
        (self.r / "docs").mkdir()
        self.rows = ["| lane9 | m7-other r1 (mml-m7-other-r1): `tools/other.py` | live |"]
        self.commit("init", {"docs/claims.md": None, "tools/a.py": "a\n", "tools/b.py": "b\n"})
        self.base = g(self.r, "rev-parse", "HEAD")
        g(self.r, "checkout", "-q", "-b", "lane")

    def commit(self, msg, files):
        for path, text in files.items():
            if path == "docs/claims.md":
                text = HEAD + "".join(x + "\n" for x in self.rows)
            p = self.r / path
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)
            g(self.r, "add", path)
        g(self.r, "commit", "-q", "-m", msg)
        return g(self.r, "rev-parse", "--short", "HEAD")

    def claim(self, scope, state="live", msg="[docs] demo: claim row"):
        self.rows = [x for x in self.rows if "m7-demo r1" not in x] + [f"| lane | m7-demo r1 (mml-m7-demo-r1): {scope} | {state} |"]
        return self.commit(msg, {"docs/claims.md": None})

    def lint(self, task=TASK):
        return run("--range", f"{self.base}..HEAD", "--task", task, cwd=self.r)


def findings(out):
    return [x for x in out.splitlines() if x.startswith("claimslint: range:")]


def test_range_clean_passes(tmp_path):
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/a.py` (the fix), `tests/` (new tests), `src/ovl/st00/**` to `src/ovl/st02/**`")
    w.commit("[tools] a", {"tools/a.py": "a2\n", "tests/test_a.py": "t\n", "src/ovl/st01/x.c": "x\n"})
    w.claim("`docs/claims.md` (own row), `tools/a.py`, `tests/`", state="released: done; local test: lane tip (orchestrator)")
    rc, out, err = w.lint()
    assert rc == 0, out + err
    assert out.splitlines()[-1].endswith("3 own commit(s), 0 merge(s) skipped, 5 path edit(s), 0 finding(s)")


def test_range_row_grown_mid_range_before_the_edit_passes(tmp_path):
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    w.claim("`docs/claims.md` (own row), `tools/a.py`, `tools/b.py` (scope grew)", msg="[docs] demo: extend the claim")
    w.commit("[tools] b", {"tools/b.py": "b2\n"})
    w.claim("`docs/claims.md` (own row), `tools/a.py`, `tools/b.py`", state="released: done")
    rc, out, err = w.lint()
    assert rc == 0 and findings(out) == [], out + err


def test_range_master_merge_is_skipped(tmp_path):
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    g(w.r, "checkout", "-q", "master")
    w.commit("[tools] other lane", {"tools/other.py": "o\n"})
    g(w.r, "checkout", "-q", "lane")
    g(w.r, "merge", "-q", "--no-ff", "--no-edit", "master")
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    rc, out, err = w.lint()
    assert rc == 0, out + err
    assert "1 merge(s) skipped" in out.splitlines()[-1]


def test_range_edits_after_the_release_commit_fail(tmp_path):
    # m7-fablepass5-r1-review.md:5: the claim is released, then more edit commits follow without a new LIVE claim
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/a.py`, `docs/hard/hard-m7-demo.md`")
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    w.claim("`docs/claims.md` (own row), `tools/a.py`, `docs/hard/hard-m7-demo.md`", state="released: done")
    w.commit("[tools] a again", {"tools/a.py": "a3\n"})
    w.commit("[docs] hard log", {"docs/hard/hard-m7-demo.md": "h\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 2, out + err
    assert all("already released at the parent (an edit after the release commit)" in x for x in f)


def test_range_paths_never_claimed_fail(tmp_path):
    # m7-namepass18-r1-review.md:7: the row names main C, but the range edits src/ovl/** and test/tool paths it never claims
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `src/main/**` (renamed identifiers only; not Foo bodies), `include/*.h` main declarations")
    w.commit("[sym] main: names (+ uses)", {"src/main/a.c": "m\n", "include/a.h": "h\n", "src/ovl/st05/title_intro_raid_scenes.c": "o\n",
                                             "include/ovl/st05.h": "h\n", "tests/test_decompile.py": "t\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1, out + err
    assert sorted(x.split(": ")[-2] for x in f) == ["include/ovl/st05.h", "src/ovl/st05/title_intro_raid_scenes.c", "tests/test_decompile.py"]
    assert all("not in m7-demo r1's LIVE row at the parent" in x for x in f)


def test_range_file_claimed_only_in_the_release_commit_fails(tmp_path):
    # m7-renameproof1-r2-review.md:11: the test file was edited first and only named in the row by the release commit
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/fakematch.py`")
    w.commit("[tools] fakematch: proof", {"tools/fakematch.py": "f\n", "tests/test_rename_proof_matrix.py": "t\n"})
    w.claim("`docs/claims.md` (own row), `tools/fakematch.py`, `tests/test_rename_proof_matrix.py`", state="released: done")
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 1 and ": tests/test_rename_proof_matrix.py: not in m7-demo r1's LIVE row" in f[0], out + err


def test_range_scope_grew_without_an_extension_fails(tmp_path):
    # m7-decompprep1-r1-review.md:5: the claim lists 4 baseline files, the commit edits 21
    w = Range(tmp_path)
    four = [f"config/lint_baseline/devicelint.ovl.st0{k}.yaml" for k in range(4)]
    w.claim("`docs/claims.md` (own row), " + ", ".join(f"`{p}`" for p in four))
    w.commit("[tools] lint baseline: re-key", {f"config/lint_baseline/devicelint.ovl.st{k:02x}.yaml": "b\n" for k in range(21)})
    w.claim("`docs/claims.md` (own row), " + ", ".join(f"`{p}`" for p in four), state="released: done")
    rc, out, err = w.lint()
    assert rc == 1 and len(findings(out)) == 17, out + err


def test_range_extension_that_misses_files_fails(tmp_path):
    # m7-namepass20-r1-review.md:5: the row (and its extension) claim one functest file; the range edits nine more
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `src/ovl/st08/**` to `src/ovl/st11/**`, `src/pc/functest/st03_Stg_near_mode2_pick.c`")
    w.claim("`docs/claims.md` (own row), `src/ovl/st08/**` to `src/ovl/st11/**`, `src/pc/functest/st03_Stg_near_mode2_pick.c`, "
            "`docs/naming-log/st08.md`", msg="[docs] demo: extend")
    w.commit("[sym] st08-st11: names", {"src/ovl/st0a/x.c": "x\n", "src/pc/functest/st03_Stg_near_mode2_pick.c": "f\n",
                                         "src/pc/functest/st09_Stg_actor_update.c": "f\n",
                                         "src/pc/functest/st11_Stg_entry_setup.c": "f\n"})
    rc, out, err = w.lint()
    f = findings(out)
    assert rc == 1 and len(f) == 2, out + err


def test_range_no_own_row_and_usage(tmp_path):
    w = Range(tmp_path)
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    rc, out, err = w.lint()
    assert rc == 1 and "no row of m7-demo r1 in docs/claims.md at the parent" in out
    assert run("--range", "x..y", cwd=w.r)[0] == 2
    assert run("--range", f"{w.base}..HEAD", "--task", "bogus", cwd=w.r)[0] == 2


def test_range_brief_no_claim_rows_waives_only_rowless_edits(tmp_path):
    # m7-rel10name1-r1-review.md:7: "Replace Step 0: NO master merge, no claim rows" gave 26 [X1] lines on a scratch-worktree task
    w = Range(tmp_path)
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    w.commit("[tools] b", {"tools/b.py": "b2\n"})
    brief = tmp_path / "brief.md"
    brief.write_text("Work and commit there. **Replace Step 0: NO master merge, no claim rows** (the orchestrator merges).\n")
    rc, out, err = run("--range", f"{w.base}..HEAD", "--task", TASK, "--brief", str(brief), cwd=w.r)
    assert rc == 0 and findings(out) == [], out + err
    assert 'exempts claim rows ("NO master merge, no claim rows"): 2 path edit(s)' in out
    assert w.lint()[0] == 1                                              # without the brief: findings as before
    quoted = tmp_path / "quoted.md"
    quoted.write_text('reportlint does not honour a brief\'s explicit "no claim rows" exemption; footer `no claim rows`.\n')
    rc, out, err = run("--range", f"{w.base}..HEAD", "--task", TASK, "--brief", str(quoted), cwd=w.r)
    assert rc == 1 and len(findings(out)) == 2, out + err
    # a task that claims anyway is judged by its row: an edit outside it still fails
    w.claim("`docs/claims.md` (own row), `tools/a.py`")
    w.commit("[tools] b again", {"tools/b.py": "b3\n"})
    rc, out, err = run("--range", f"{w.base}..HEAD", "--task", TASK, "--brief", str(brief), cwd=w.r)
    assert rc == 1 and len(findings(out)) == 1 and "tools/b.py: not in m7-demo r1's LIVE row" in findings(out)[0], out + err
    assert run("--range", f"{w.base}..HEAD", "--task", TASK, "--brief", str(tmp_path / "none.md"), cwd=w.r)[0] == 2


def test_range_brief_that_begins_with_no_claim_rows(tmp_path):
    # m7-postsweep1-r1-review.md #1: an exemption at the very start of the brief was lost (empty `before` passed the quote guard)
    w = Range(tmp_path)
    w.commit("[tools] a", {"tools/a.py": "a2\n"})
    brief = tmp_path / "brief.md"
    brief.write_text("No claim rows. Edit only docs/example.md.\n")
    rc, out, err = run("--range", f"{w.base}..HEAD", "--task", TASK, "--brief", str(brief), cwd=w.r)
    assert rc == 0 and findings(out) == [], out + err
    assert 'exempts claim rows ("No claim rows"): 1 path edit(s)' in out


@pytest.mark.parametrize("text,said", [
    ("**Replace Step 0: NO master merge, no claim rows** (the orchestrator merges `rel10name`)", "NO master merge, no claim rows"),
    ("**Step 0: NONE.** No master merge and no claim rows (the branch must stay)", "No master merge and no claim rows"),
    ("Edit only `docs/design-2.0/glyphs.md`. No claim row (2.0-only files).", "No claim row"),
    ("the orchestrator's merge).\n\nNo claim row on that branch.", "No claim row"),
    ("**Orchestrator 14:4x: NO claim row and NO commit in this task**", "NO claim row"),
    ('do not honour a brief\'s explicit\n   "no claim rows" exemption', None),
    ("accept namepreflight's output (footer `no claim rows`)", None),
    ("which `ce8da1499f` changed with no claim row before that edit", None),
    ("(b) the same with the report absent and no claim row ->\n   findings stay", None),
    ("namepreflight: OK evidence (0 rename(s) in 0 file(s); no claim rows)", None),
    ("Commit a LIVE claim row listing every file you will edit", None),
    ("", None),
    ("No claim rows. Edit only docs/example.md.", "No claim rows"),        # beginning of the brief (m7-postsweep1 review P2)
    ("**No claim rows.** Edit only docs/example.md.", "No claim rows"),
])
def test_brief_exemption(text, said):
    assert claimslint.brief_exemption(text) == said


def test_claim_patterns_and_covers():
    pats, spans = claimslint.claim_patterns(
        "`docs/claims.md` (own row), `src/pc/runtime/pad.{h,c}`, `include/` decls, `config/symbols.us.ovl.st08.txt` to "
        "`config/symbols.us.ovl.st11.txt` (the units), `Makefile`, tools/bare.py, `tools/**/x.py`")
    cov = lambda p: claimslint.covers(pats, spans, p)
    assert cov("src/pc/runtime/pad.c") and cov("src/pc/runtime/pad.h") and not cov("src/pc/runtime/pad.o")
    assert cov("include/ovl/a.h") and cov("Makefile") and not cov("Makefile.pc") and cov("tools/bare.py")
    assert cov("config/symbols.us.ovl.st0a.txt") and cov("config/symbols.us.ovl.st11.txt")
    assert not cov("config/symbols.us.ovl.st12.txt") and not cov("config/symbols.us.ovl.st0a.txt.bak")
    assert cov("tools/x.py") and cov("tools/a/b/x.py") and not cov("tools/y.py")
    assert claimslint.task_key("mml-m7-demo-r1") == claimslint.task_key("m7-demo r1") == "m7-demo r1"
    assert claimslint.is_live("live") and claimslint.is_live("in progress") and not claimslint.is_live("released: x")


# --- --staged-coverage: the same coverage before the commit (m7-retrotool20, retro 2026-12-03 #3) -----------------------------
# Range's repo on its branch `lane`, whose rows name the lane `lane`; each refused shape is one a cited review found after the commit.
def stage(w, *paths):
    for path in paths:
        p = w.r / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text("staged edit\n")
        g(w.r, "add", path)


def coverage(w):
    return run("--staged-coverage", cwd=w.r)


def refused(w, *paths):
    rc, out, err = coverage(w)
    lines = err.splitlines()
    assert rc == 1 and out == "", out + err
    assert [x.split(": ")[1] for x in lines[:-1]] == list(paths)
    assert "LIVE row" in lines[-1] and "in its own commit" in lines[-1]


def test_staged_edit_before_the_claim_is_refused(tmp_path):      # m7-namepass29: the row was widened after the edits
    w = Range(tmp_path)
    w.claim("`docs/claims.md` (own row), `tools/b.py`")
    stage(w, "tools/a.py")
    refused(w, "tools/a.py")
    g(w.r, "reset", "-q")
    w.claim("`docs/claims.md` (own row), `tools/b.py`, `tools/a.py`")
    stage(w, "tools/a.py", "tools/b.py")
    assert coverage(w) == (0, "", "")


def test_staged_claim_in_the_same_commit_as_its_edit_is_refused(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/b.py`")
    row = "| lane | m7-demo r1 (mml-m7-demo-r1): `tools/a.py` | live |\n"
    (w.r / "docs/claims.md").write_text(HEAD + row)
    g(w.r, "add", "docs/claims.md")
    stage(w, "tools/a.py")
    refused(w, "tools/a.py")


@pytest.mark.parametrize("archived", [False, True])
def test_staged_edit_after_the_release_is_refused(tmp_path, archived):   # m7-opusform3, m7-of1split1
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    w.claim("`tools/a.py`", state="released, local test: lane tip (orchestrator)")
    if archived:    # the sweep took the lane's last row: the branch is still a lane
        row, w.rows = w.rows[-1], w.rows[:-1]
        w.commit("sweep", {"docs/claims.md": None, "docs/claims-archive.md": HEAD + row + "\n"})
    stage(w, "tools/a.py")
    refused(w, "tools/a.py")


def test_staged_file_missing_from_the_row_is_refused(tmp_path):  # m7-namepass23: src/ovl/st00/** does not hold the fixtures
    w = Range(tmp_path)
    w.claim("`src/ovl/st00/**`, `tools/a.py`")
    stage(w, "src/ovl/st00/x.c", "src/pc/functest/st00_x.c", "tools/a.py")
    refused(w, "src/pc/functest/st00_x.c")


def test_staged_rename_needs_both_sides(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/c.py`")
    g(w.r, "mv", "tools/a.py", "tools/c.py")
    refused(w, "tools/a.py")


def test_another_lanes_row_does_not_cover(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`")
    stage(w, "tools/other.py")       # lane9's live row
    refused(w, "tools/other.py")


@pytest.mark.parametrize("scope", ["`tools/a.py` (the fix), `src/x/y.c`", "`tools/`, `src/`", "`tools/*.py`, `src/**`"])
@pytest.mark.parametrize("state", ["live", "running", "active", "parked on the final tests"])
def test_staged_covered_edits_pass(tmp_path, scope, state):
    w = Range(tmp_path)
    w.claim(scope, state=state)
    stage(w, "tools/a.py", "src/x/y.c")
    assert coverage(w) == (0, "", "")


def test_staged_claim_commit_passes(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/a.py`", state="released")
    stage(w, "docs/claims.md")
    assert coverage(w) == (0, "", "")


def test_staged_coverage_exemptions(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/b.py`")
    stage(w, "tools/a.py")
    refused(w, "tools/a.py")
    for checkout in (["-b", "scratch-try"], ["--detach"]):       # no row names scratch-try
        g(w.r, "checkout", "-q", *checkout)
        assert coverage(w) == (0, "", ""), checkout
    g(w.r, "checkout", "-q", "lane")
    refused(w, "tools/a.py")
    g(w.r, "branch", "-q", "-D", "master")
    g(w.r, "branch", "-q", "-m", "lane", "master")
    assert coverage(w) == (0, "", "")


def test_staged_merge_in_progress_passes(tmp_path):
    w = Range(tmp_path)
    w.claim("`tools/b.py`")
    g(w.r, "checkout", "-q", "master")
    w.rows = w.rows[:1]
    w.commit("master's own edit", {"tools/a.py": "master\n"})
    g(w.r, "checkout", "-q", "lane")
    g(w.r, "merge", "-q", "--no-ff", "--no-commit", "master")
    assert g(w.r, "diff", "--cached", "--name-only") == "tools/a.py"
    assert coverage(w) == (0, "", "")


def test_pre_commit_hook_runs_the_coverage_check_after_the_table_check():
    hook = (ROOT / ".githooks/pre-commit").read_text()
    assert 0 < hook.index("claimslint.py\" --staged ||") < hook.index("claimslint.py\" --staged-coverage || exit 1")


@pytest.mark.parametrize("how", ["hang", "fail", "{}"])
def test_archive_servbot_with_an_unreadable_tip_listing_writes_nothing(tmp_path, monkeypatch, capsys, how):
    """m7-tiplookup20a: a tip listing that hangs, fails or is no list is exit 2 with both files untouched, never "no merged tip".
    The stand-in `servbot` really hangs; only the wait is shortened."""
    (tmp_path / "servbot").write_text(f"""#!{sys.executable}
import sys, time
if sys.argv[1] == "ls":
    print("[]")
elif {how!r} == "hang":
    time.sleep(60)
elif {how!r} == "fail":
    print("[]")
    sys.exit("servbot: database is locked")
else:
    print({how!r})
""")
    (tmp_path / "servbot").chmod(0o755)
    monkeypatch.setenv("PATH", f"{tmp_path}:{os.environ['PATH']}")
    run, asked = subprocess.run, []

    def short(cmd, **kw):
        if cmd[0] == "servbot":
            asked.append(kw["timeout"])
            kw["timeout"] = 1 if how == "hang" and cmd[1] == "tip" else 30
        return run(cmd, **kw)
    monkeypatch.setattr(subprocess, "run", short)
    claims, archive = tmp_path / "claims.md", tmp_path / "archive.md"
    claims.write_text(HEAD + "| a | m7-old r1: x | released |\n")
    archive.write_text(AHEAD)
    before = claims.read_text(), archive.read_text()
    monkeypatch.setattr(sys, "argv", ["claimslint.py", "--archive", "--servbot", "--archive-file", str(archive), str(claims)])
    assert claimslint.main() == 2 and asked == [300, 300]
    assert "claimslint: --archive: " in capsys.readouterr().err
    assert (claims.read_text(), archive.read_text()) == before
