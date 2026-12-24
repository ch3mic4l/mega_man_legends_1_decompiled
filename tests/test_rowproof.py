"""Synthetic evidence only. Exercise reportlint's reader boundary as well as the table parser."""
import random
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import reportlint as lint
import rowproof

JOB = "261222-000100-ab1234"
ENTRY = "entered save screen"
EXIT = "left save screen"
RECORD = dict(id=JOB, state="done", exit=0)
MATRIX = "## Contract matrix"
SITUATIONS = "SITUATIONS TABLE (required)"
HEADER = "\n| Row | Result | Evidence |\n| --- | --- | --- |\n"
ROW = f'RUN | {JOB} "{ENTRY}" "{EXIT}"'
FILES = {"t.py": "def test_exists(): pass", "a.c": "one\ntwo\n"}


def check(row, brief=MATRIX, heading=MATRIX, record=RECORD, output=ENTRY + "\n" + EXIT):
    lines = (heading + HEADER + "| state | " + row + " |").splitlines()
    return rowproof.check(lines, brief, FILES.get, lambda p: p == "shot.png", lambda _: record, lambda _: output)


def test_trigger():
    assert check("PASS", "mentions Contract matrix")[0] == []
    assert check("PASS", MATRIX + "\nThe contract matrix does not apply.")[0] == []
    assert check("PASS", SITUATIONS + "\nThe situations table does not apply.")[0] == []
    replaced = SITUATIONS + "\nThe situations table is replaced by item 5."
    assert check("PASS", replaced, "Situations (item 5 replaces visible feature table)") == ([], [], 0)
    assert check("PASS", replaced + "\n" + MATRIX)[0]
    assert check("PASS", SITUATIONS + "\nWhere the brief above says the situations table does not apply or is replaced, that holds.",
                 "## Situations")[0]
    assert check("PASS", "```\n" + MATRIX + "\n```")[0] == []
    assert check("PASS", MATRIX, "## Other")[0]
    assert check("PASS", MATRIX, "```\n" + MATRIX)[0]
    assert check("PASS", MATRIX + "\n" + SITUATIONS)[0][1][0] == 1


@pytest.mark.parametrize("row", ["PASS | t.py::test_exists", "PASS | shot.png", "READ | a.c:2", ROW])
def test_supported(row):
    assert check(row) == ([], [], 1)


@pytest.mark.parametrize("row", ["PASS | t.py::test_other", "PASS | no.py::test_exists", "PASS | gone.png",
                                 "READ | a.c:3", "READ | a.c:0", "READ | b.c:1", "READ", "NOT RUN | ",
                                 "PASS | bare_test", "PASS | " + JOB,
                                 'PASS | "entered save screen"', 'PASS | ' + JOB + ' "too short"'])
def test_bad_reference(row):
    assert check(row)[0]


def test_reason():
    assert check("NOT RUN | no route")[1]


def test_python_nodes():
    src = "class TestA:\n async def test_method(self): pass"
    assert rowproof.test_exists(src, "TestA::test_method")
    for bad in ["#", "def test_method(): pass", "class TestA: pass", "broken ("]:
        assert not rowproof.test_exists(bad, "TestA::test_method")


def test_quote():
    assert check(ROW, output=ENTRY)[0]
    assert check(ROW, output=ENTRY.replace(" ", "\n") + "\n" + EXIT)[0]
    assert check(ROW, output=ENTRY + "\n" + EXIT.replace("save", "shop"))[0]


@pytest.mark.parametrize("output", [None, "", "   "])
def test_unchecked(output):
    errors, gaps, count = check(ROW, output=output)
    assert not errors and gaps and count == 0


@pytest.mark.parametrize("record", [{}, [], {**RECORD, "id": "other"}, {**RECORD, "exit": None},
                                   *({**RECORD, "state": s} for s in ("running", "queued", "unknown"))])
def test_jobs(record):
    assert check(ROW, record=record)[0]


def test_status():
    assert check(ROW, record=None)[1]
    failed = dict(id=JOB, state="failed", exit=1)
    assert check(ROW, record=failed)[0]
    assert check(ROW.replace("RUN", "RUN failed"), record=failed) == ([], [], 1)
    for record in (failed, dict(RECORD, exit=1)):
        assert check(ROW.replace("RUN", "PASS failed"), record=record)[0]


def test_transitions():
    def situation(row, **kw):
        return check(row, SITUATIONS, "## Situations table", **kw)
    assert situation(ROW) == ([], [], 1)
    assert situation(ROW.replace(EXIT, ENTRY))[0]
    assert situation(f'RUN | {JOB} "{ENTRY}"')[0]
    combined = ENTRY + " then " + EXIT
    assert situation(f'RUN | {JOB} "{combined}"', output=combined) == ([], [], 1)


def test_revision(tmp_path):
    def git(*args):
        return subprocess.run(["git", *args], cwd=tmp_path, check=True, capture_output=True, text=True).stdout.strip()
    git("init")
    path = tmp_path / "t.py"
    path.write_text(FILES["t.py"])
    git("add", "t.py")
    git("-c", "user.name=test", "-c", "user.email=t@example.org", "commit", "-m", "sample")
    rev = git("rev-parse", "HEAD")
    path.write_text("def test_changed(): pass")
    report = MATRIX + HEADER + "| a | PASS | t.py::test_exists |\nTested: " + rev + "\nSTATUS: DONE"
    def errors(text):
        return [x for x in lint.lint_text(text, MATRIX, tmp_path) if x[0] == "Z8"]
    assert not errors(report)
    assert errors(report.replace("test_exists", "test_changed"))
    assert errors(report.replace(rev, "deadbeef"))


def test_severity(monkeypatch):
    monkeypatch.setattr(lint.shutil, "which", lambda _: "mjs")
    monkeypatch.setattr(lint, "evidence_job", lambda _: RECORD)
    monkeypatch.setattr(lint.checksummary, "mjs_out", lambda *_: ENTRY + "\n" + EXIT)
    infos = []
    text = MATRIX + HEADER + "| a | PASS | none |\n| b | " + ROW + " |"
    assert not any(x[0] == "Z8" for x in lint.lint_text(text, MATRIX, None, infos=infos))
    assert any("class=docs" in i for i in infos)
    monkeypatch.setattr(lint.checksummary, "mjs_out", lambda *_: None)
    notes = []
    assert any(x[0] == "Z8" for x in lint.lint_text(text, MATRIX, None, notes=notes))
    assert any(x[0] == "Z8" for x in notes)


def test_two_jobs():
    second = "261222-010000-000000"
    lines = ("## Situations before final gate" + HEADER +
             f'| save | RUN | {JOB} "{ENTRY}" {second} "{EXIT}" |').splitlines()
    def trial(records, logs):
        return rowproof.check(lines, SITUATIONS, FILES.get, None, records.get, logs.get)
    records = {JOB: RECORD, second: dict(RECORD, id=second)}
    assert trial(records, {JOB: ENTRY, second: EXIT}) == ([], [], 1)
    assert trial(records, {JOB: ENTRY, second: "wrong line"})[0]
    assert trial(records, {JOB: ENTRY})[1]
    assert trial({second: {}}, {})[0]


def test_table_forms():
    def run(body):
        return rowproof.check((MATRIX + "\n" + body).splitlines(), MATRIX, FILES.get, None, None, None)
    assert run("Row | Result | proof\n:---|---:|---\nitem | **PASS** | `t.py::test_exists`") == ([], [], 1)
    assert run("Row|Result\nitem|PASS")[0]
    assert run("Row|Result\n---|---\nitem")[0]
    assert run("Row|Result\n---|---\nitem|READ a.c:1\n## Other\n" + HEADER + "a|PASS|")[1]


def test_mixed():
    assert check("READ a.c:1 and RUN | no route", SITUATIONS, "## Situations")[0]
    assert check("NOT RUN here but RUN there | no proof", SITUATIONS, "## Situations")[0]
    assert check("`PASS` | t.py::test_exists") == ([], [], 1)


def test_trial_prose():
    assert check("READ a.c:2. No interactive window run.", SITUATIONS, "## Situations") == ([], [], 1)
    assert check(ROW.replace(JOB, f"`{JOB}`")) == ([], [], 1)
    assert check(f'RUN | `{JOB}` "{ENTRY}"', SITUATIONS, "## Situations")[0]


def test_reader_failures(monkeypatch, tmp_path):
    def fail(*args, **kwargs):
        return subprocess.CompletedProcess(args, 1, stdout="partial", stderr=b"missing")
    monkeypatch.setattr(subprocess, "run", fail)
    assert lint.show_strict(tmp_path, "HEAD:t.py")[0] is None
    assert lint.checksummary.mjs_job(JOB) is None
    assert lint.checksummary.mjs_out("logs", JOB) is None


def test_unknown(monkeypatch):
    monkeypatch.setattr(lint.checksummary, "mjs_out", lambda *_: "null\n")
    record = lint.evidence_job(JOB)
    assert "no such job" in check(ROW, record=record)[0][0][1]
    for value in (None, "broken"):
        monkeypatch.setattr(lint.checksummary, "mjs_out", lambda *_: value)
        assert lint.evidence_job(JOB) is None
    second = "261222-010000-000000"
    lines = (MATRIX + HEADER + f'| save | {ROW} {second} "this never happened" |').splitlines()
    records = {JOB: RECORD}
    def trial():
        return rowproof.check(lines, MATRIX, None, None, records.get, lambda _: ENTRY + "\n" + EXIT)
    assert "this never happened" in trial()[1][0][1]
    records[second] = record
    assert "no such job" in trial()[0][0][1]


@pytest.mark.parametrize("title", ["The situations table", "Player situations", "3. Situations table",
                                   "Item 4: situations table", "Table of situations"])
def test_sections(title):
    lines = ("#### " + title + HEADER + "| play | " + ROW + " |\n##### START pages" + HEADER +
             "| Shop | RUN | works fine |\n| Save | unknown | ? |\n#### Other" + HEADER +
             "| boss | RUN | missing |").splitlines()
    errors, gaps, proven = rowproof.check(lines, SITUATIONS, None, None, lambda _: RECORD,
                                         lambda _: ENTRY + "\n" + EXIT)
    assert (proven, len(errors), len(gaps)) == (1, 1, 2)
    assert errors[0][0] == 8
    assert [n for n, _ in gaps] == [9, 13]


def test_quote_forms():
    decorated = ROW + ' `src/pc/card/card20.h` `make check "ignored argument"` `test_really_long`'
    assert check(decorated, SITUATIONS, "###### Player situations") == ([], [], 1)
    for row in (ROW.replace('"', "`"), ROW.replace(EXIT, "entered save"),
                f'RUN | "{ENTRY}" {JOB} "{EXIT}"'):
        assert check(row, SITUATIONS, "## Situations")[0]
    assert check("PASS | t.py::test_exists, test_gone")[0]


def test_no_client(monkeypatch):
    monkeypatch.setattr(lint.shutil, "which", lambda _: None)
    infos, notes = [], []
    text = MATRIX + HEADER + "| a | PASS | none |\n| b | " + ROW + " |"
    errors = lint.lint_text(text, MATRIX, None, notes=notes, infos=infos)
    assert not any(x[0] == "Z8" for x in errors)
    assert ("Z8", 5, "could not look: no MJS client here") in notes
    assert "[Z8] rows=2 proven=0 findings=1 could not look=1" in infos
    assert any("class=docs" in i for i in infos)


@pytest.mark.parametrize("separator", ["\n", "### START pages\n", "\n| Row | Result | Evidence |\n"])
def test_headerless(separator):
    lines = (MATRIX + HEADER + "| Play | READ | a.c:2 |\n" + separator +
             "| Shop | works | fine |\n| Save | | |").splitlines()
    errors, gaps, proven = rowproof.check(lines, MATRIX, FILES.get, None, None, None)
    assert not errors and proven == 1
    assert [n for n, _ in gaps] == list(range(6, len(lines) + 1))


def test_block_initial_delimiter_pair():
    lines = [MATRIX, "| arbitrary | heading |", "| --- | --- |", "| Shop | works |"]
    inventory = []
    errors, gaps, proven = rowproof.check(lines, MATRIX, None, None, None, None, inventory=inventory)
    assert inventory == [4]
    assert not errors and not proven and [n for n, _ in gaps] == [4]


def test_mid_table_delimiter():
    lines = (MATRIX + HEADER + "| Shop | RUN | works fine |\n| --- | --- | --- |\n"
             "| Save | READ | a.c:2 |").splitlines()
    errors, gaps, proven = rowproof.check(lines, MATRIX, FILES.get, None, None, None)
    assert errors == [(4, "Contract matrix: cite job and quote, file.py::test_name or picture")]
    assert not gaps and proven == 1
    print(errors)


def test_generated_tables():
    rng = random.Random(20261222)
    for case in range(500):
        lines = [MATRIX]
        expected = []
        for block in range(rng.randint(2, 5)):
            if block:
                lines.append(rng.choice(["", "### START pages"]))
            shape = rng.choice(["normal", "no header", "no delimiter", "bare"])
            if shape == "normal":
                lines.extend(HEADER.strip().splitlines())
            elif shape == "no header":
                lines.append("| --- | --- | --- |")
            elif shape == "no delimiter":
                lines.append("| Item | Result | Source |")
                expected.append(len(lines))
            for i in range(rng.randint(2, 8)):
                # In a bare block a delimiter after just one line would make that line a header.
                if i >= (2 if shape == "bare" else 1) and rng.randrange(3) == 0:
                    lines.append("| --- | --- | --- |")
                value = rng.choice(["READ | a.c:1", "RUN | works", "works | fine", " | ", "PASS | shot.png"])
                lines.append(f"| {i} | {value} |")
                expected.append(len(lines))
        inventory = []
        errors, gaps, proven = rowproof.check(lines, MATRIX, FILES.get, lambda _: True, None, None,
                                               inventory=inventory, absent=([], []))
        assert inventory == expected, (case, lines)
        assert len(errors) + len(gaps) + proven == len(expected), case
    print("500 generated tables matched the written row numbers")


def test_sorter_loss(monkeypatch):
    original = rowproof.sort_rows
    monkeypatch.setattr(rowproof, "sort_rows", lambda rows, *args: original(rows[:-1], *args))
    infos = []
    text = MATRIX + HEADER + "| Shop | RUN | none |\n| Save | | |"
    errors = lint.lint_text(text, MATRIX, None, infos=infos)
    assert "[Z8] rows=2 proven=0 findings=1 could not look=0" in infos
    assert any(rule == "Z8" and "counted 2 evidence rows but classified 1" in msg
               for rule, _, msg in errors)
    print([x for x in errors if x[0] == "Z8"])


@pytest.mark.parametrize("brief,title", [(MATRIX, MATRIX), (SITUATIONS, "## Situations")])
def test_every_job(brief, title):
    bad = "261222-999999-ffffff"
    calls = []
    def lookup(jid):
        calls.append(jid)
        return RECORD if jid == JOB else rowproof.UNKNOWN_JOB
    lines = (title + HEADER + "".join(f"| play | {result} | a.c:2 {bad} {JOB} |\n"
                                      for result in ("READ", "NOT RUN", "RUN", "PASS", "?", "")) +
             f"\n| detached | {bad} {JOB} |").splitlines()
    errors, gaps, proven = rowproof.check(lines, brief, FILES.get, None, lookup, None)
    assert calls == [bad, JOB] * 7
    assert [n for n, _ in errors] == [4, 5, 6, 7, 8, 9, 11]
    assert all("no such job" in msg for _, msg in errors)
    assert not gaps and not proven
    assert check(f"READ | a.c:2 {JOB}", brief, title) == ([], [], 1)
    assert check(f"READ | a.c:2 {JOB}", brief, title, record=None)[1]
    print(title, errors[0])


def test_job_spelling():
    bad = [
        "261222-999999-FFFFFF", "261222-999999-12345", "261222-999999-abcdefg",
        "261222-999999-abc_def", "261222-999999-",
        "261222-99999-ffffff", "26122-999999-ffffff", "261222-9999999-ffffff",
        "261222-999999", "261222-999999ffffff", "261222_999999_ffffff",
        "261222\u2011999999\u2011ffffff",
    ]
    for token in bad:
        errors, _, proven = check("PASS | t.py::test_exists MJS " + token)
        assert not proven and "malformed job ID" in errors[0][1], (token, errors)
        print(errors)
    for ok in ("2026-12-01..2026-12-22", "2026-2027", "20261201-20261222", "1000-2000", "10000-20000",
               "100000-200000", "range 100000-200000"):
        assert check("PASS | t.py::test_exists " + ok) == ([], [], 1), ok
    for pair in ("100000-200000", "261222-999999"):
        assert check(f"PASS | t.py::test_exists range {pair}") == ([], [], 1), pair
        for cited in (f"MJS {pair}", f"job {pair}", f"{pair} (MJS)", f"{pair} job"):
            errors, _, proven = check(f"PASS | t.py::test_exists {cited}")
            assert not proven and "malformed job ID" in errors[0][1], (cited, errors)
    # Job word in another cell or introducing a later valid job must not taint a numeric range.
    other_cell = (MATRIX + HEADER + "| job | PASS | t.py::test_exists range 100000-200000 |").splitlines()
    assert rowproof.check(other_cell, MATRIX, FILES.get, None, None, None) == ([], [], 1)
    assert check(f"READ | a.c:2 range 100000-200000 MJS {JOB}") == ([], [], 1)
    # Same six-digit pair in a Job/MJS column vs an Evidence column (only header word changes).
    for col, expect_bad in (("Evidence", False), ("Job", True), ("MJS job", True)):
        lines = (MATRIX + f"\n| Row | Result | {col} |\n| --- | --- | --- |\n"
                 "| state | PASS | t.py::test_exists 100000-200000 |").splitlines()
        errors, _, proven = rowproof.check(lines, MATRIX, FILES.get, None, None, None)
        if expect_bad:
            assert not proven and "malformed job ID" in errors[0][1], (col, errors)
        else:
            assert (errors, proven) == ([], 1), (col, errors)
    decorated = ROW.replace(JOB, f"MJS`{JOB}`")
    assert check(decorated) == ([], [], 1)
    errors = check(decorated, output="unrelated")[0]
    assert "quoted line absent" in errors[0][1]
    print(errors)


def test_failure_disclosure():
    failed = dict(RECORD, state="failed", exit=1)
    for word in ("no failure", "fail", "failure", "not failed", "exit 0", "exit 2", "without exit 1",
                 "0 failed", "zero failed", "none failed", "nothing failed",
                 "never once failed", "not a failed job"):
        errors = check(ROW.replace("RUN", "RUN " + word), record=failed)[0]
        assert "cannot substantiate" in errors[0][1], (word, errors)
        print(word, errors)
    for word in ("failed", "job failed", "exit 1", "1 failed"):
        assert check(ROW.replace("RUN", "RUN " + word), record=failed) == ([], [], 1), word


@pytest.mark.parametrize("interloper", ["### Situations in the shop", "Situations: see below."])
def test_other_kind_in_section(interloper):
    lines = (MATRIX + HEADER + "| a | PASS | t.py::test_exists |\n" + interloper +
             HEADER + "| b | RUN | works |").splitlines()
    inventory = []
    errors, gaps, proven = rowproof.check(lines, MATRIX, FILES.get, None, None, None, inventory=inventory)
    assert inventory == [4, 8]
    assert proven == 1 and not gaps and [n for n, _ in errors] == [8]
    # Same-level heading of the other kind leaves the section; later rows remain detached candidates.
    same_level = (MATRIX + HEADER + "| a | PASS | t.py::test_exists |\n## Situations" +
                  HEADER + "| b | RUN | works |").splitlines()
    inv2 = []
    e2, g2, p2 = rowproof.check(same_level, MATRIX, FILES.get, None, None, None, inventory=inv2)
    assert inv2 == [4, 8] and p2 == 1 and not e2 and [n for n, _ in g2] == [8]


def test_fences():
    inline = (MATRIX + HEADER + "| a | PASS | t.py::test_exists |\n```x``` note" +
              HEADER + "| b | RUN | works |").splitlines()
    inv = []
    errors, gaps, proven = rowproof.check(inline, MATRIX, FILES.get, None, None, None, inventory=inv)
    assert inv == [4, 8] and proven == 1 and not gaps and [n for n, _ in errors] == [8]
    for opener in ("```", "~~~"):
        unclosed = (MATRIX + HEADER + "| a | PASS | t.py::test_exists |\n" + opener +
                    "\n| b | RUN | works |").splitlines()
        e2, g2, p2 = rowproof.check(unclosed, MATRIX, FILES.get, None, None, None)
        assert not e2 and p2 == 1 and g2 == [(5, "unclosed code fence at end of report")]
    notes = []
    lint.lint_text(MATRIX + HEADER + "| a | PASS | t.py::test_exists |\n```\n| b | RUN | works |",
                   MATRIX, None, notes=notes)
    assert ("Z8", 5, "could not look: unclosed code fence at end of report") in notes
    closed = (MATRIX + HEADER + "| a | PASS | t.py::test_exists |\n```\n| b | RUN | works |\n```").splitlines()
    assert rowproof.check(closed, MATRIX, FILES.get, None, None, None) == ([], [], 1)


def _snap(jobs, fmt=rowproof.SNAPSHOT_FORMAT, captured_at=1797982000.5):
    return {"format": fmt, "captured_at": captured_at, "jobs": jobs}


def test_cited_jobs_finder():
    j2 = "261222-000200-cd5678"
    j3 = "261222-000300-ef9012"
    lines = (
        MATRIX + HEADER
        + f'| a | RUN | {JOB} "{ENTRY}" "{EXIT}" |\n'
        + f'| b | PASS | {JOB} "{ENTRY}" {j2} "{EXIT}" |\n'
        + f'| c | PASS | {j3} |\n'
        + "```\n"
        + f'| fenced | PASS | 261222-000400-112233 "{ENTRY}" |\n'
        + "```\n"
        + "## Other\n"
        + "| x | note | 261222-000500-445566 |\n"
    ).splitlines()
    found = rowproof.cited_jobs(lines, MATRIX)
    assert list(found) == [JOB, j2, j3]
    assert found[JOB] == [ENTRY, EXIT]
    assert found[j2] == [ENTRY, EXIT]
    assert found[j3] == []


def test_snapshot_readers_parity_and_states():
    # Every listed SNAPSHOT_STATUSES, MJS_STATES, and SNAPSHOT_LOG_STATES produces the live rowproof answer.
    ok_snap = _snap({JOB: {"status": "record", "record": RECORD, "log_state": "ok", "log_lines": [ENTRY, EXIT]}})
    jr, lr = rowproof.snapshot_readers(ok_snap)
    lines = (MATRIX + HEADER + "| state | " + ROW + " |").splitlines()
    assert rowproof.check(lines, MATRIX, FILES.get, None, jr, lr) == ([], [], 1)

    # Readable non-empty log with 0 matching lines -> finding (quoted line absent), NOT "unreadable".
    no_match = _snap({JOB: {"status": "record", "record": RECORD, "log_state": "ok", "log_lines": []}})
    e, g, v = rowproof.check(lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(no_match))
    assert v == 0 and not g and "quoted line absent" in e[0][1]

    # Every non-ok log_state -> "unreadable, empty or pruned log" gap, never PASS.
    for ls in ("empty", "unreadable", "cut", "not_read", "not_final"):
        snap = _snap({JOB: {"status": "record", "record": RECORD, "log_state": ls, "log_lines": []}})
        e, g, v = rowproof.check(lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(snap))
        assert v == 0 and not e and "unreadable, empty or pruned log" in g[0][1], (ls, e, g)

    # unknown -> finding "no such job"
    unk = _snap({JOB: {"status": "unknown", "record": None, "log_state": "not_read", "log_lines": []}})
    e, g, v = rowproof.check(lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(unk))
    assert v == 0 and not g and "no such job" in e[0][1]

    # unavailable -> gap "status unavailable"
    unavail = _snap({JOB: {"status": "unavailable", "record": None, "log_state": "not_read", "log_lines": []}})
    e, g, v = rowproof.check(lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(unavail))
    assert v == 0 and not e and "status unavailable" in g[0][1]

    # Non-final MJS states -> finding "missing or unfinished job record", never PASS.
    for st in ("queued", "starting", "running", "cancelled", "lost"):
        rec = {"id": JOB, "state": st, "exit": None}
        snap = _snap({JOB: {"status": "record", "record": rec, "log_state": "not_final", "log_lines": []}})
        e, g, v = rowproof.check(lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(snap))
        assert v == 0 and not g and "missing or unfinished job record" in e[0][1], (st, e, g)

    # Failed job in PASS row -> finding, never PASS.
    failed_rec = {"id": JOB, "state": "failed", "exit": 1}
    failed_snap = _snap({JOB: {"status": "record", "record": failed_rec, "log_state": "ok", "log_lines": [ENTRY, EXIT]}})
    pass_lines = (MATRIX + HEADER + "| state | " + ROW.replace("RUN", "PASS") + " |").splitlines()
    e, g, v = rowproof.check(pass_lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(failed_snap))
    assert v == 0 and not g and "cannot substantiate" in e[0][1]

    # Job missing from snapshot entirely -> fail closed ("status unavailable"), never PASS.
    empty_snap = _snap({})
    e, g, v = rowproof.check(lines, MATRIX, FILES.get, None, *rowproof.snapshot_readers(empty_snap))
    assert v == 0 and not e and "status unavailable" in g[0][1]


@pytest.mark.parametrize("bad", [
    [], None, "x",
    _snap({}, fmt=2), _snap({}, fmt="1"), _snap({}, fmt=True),
    _snap({}, captured_at=None), _snap({}, captured_at=0), _snap({}, captured_at=-1),
    _snap({}, captured_at=True), _snap({}, captured_at="now"), _snap({}, captured_at=float("nan")),
    {"format": 1, "captured_at": 100.0, "jobs": []},
    _snap({"not-a-job": {"status": "unknown", "record": None, "log_state": "not_read", "log_lines": []}}),
    _snap({JOB: "not-a-dict"}),
    _snap({JOB: {"status": "ok", "record": None, "log_state": "not_read", "log_lines": []}}),
    _snap({JOB: {"record": None, "log_state": "not_read", "log_lines": []}}),
    _snap({JOB: {"status": "unknown", "record": RECORD, "log_state": "not_read", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": None, "log_state": "ok", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": {**RECORD, "id": "261222-000100-ffffff"}, "log_state": "ok", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": {**RECORD, "state": "paused"}, "log_state": "ok", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": {**RECORD, "exit": True}, "log_state": "ok", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": {**RECORD, "exit": "0"}, "log_state": "ok", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": RECORD, "log_state": "partial", "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": RECORD, "log_lines": []}}),
    _snap({JOB: {"status": "record", "record": RECORD, "log_state": "ok", "log_lines": "not-a-list"}}),
    _snap({JOB: {"status": "record", "record": RECORD, "log_state": "ok", "log_lines": [123]}}),
])
def test_validate_snapshot_refuses_malformed_and_unlisted_states(bad):
    with pytest.raises(rowproof.SnapshotError):
        rowproof.validate_snapshot(bad)


def test_load_snapshot_and_reportlint_cli_fail_closed(tmp_path, capsys):
    missing = tmp_path / "missing.json"
    with pytest.raises(rowproof.SnapshotError):
        rowproof.load_snapshot(missing)
    nul = tmp_path / "nul.json"
    nul.write_bytes(b'{"format":1}\0')
    with pytest.raises(rowproof.SnapshotError):
        rowproof.load_snapshot(nul)
    trunc = tmp_path / "trunc.json"
    trunc.write_text('{"format": 1, "captured_at": 100, "jobs": {')
    with pytest.raises(rowproof.SnapshotError):
        rowproof.load_snapshot(trunc)

    # reportlint CLI fails closed (exit 2) on missing or corrupt --job-facts.
    subprocess.run(["git", "init", "-q"], cwd=tmp_path, check=True)
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "--allow-empty", "-qm", "init"],
                   cwd=tmp_path, check=True)
    rev = subprocess.run(["git", "rev-parse", "HEAD"], cwd=tmp_path, check=True, capture_output=True, text=True).stdout.strip()
    rep = tmp_path / "r.md"
    rep.write_text(f"Tested: {rev}\nSTATUS: DONE\n")
    for bad_path in (missing, trunc):
        assert lint.main([str(rep), "--tree", str(tmp_path), "--job-facts", str(bad_path)]) == 2
        assert "cannot read job facts" in capsys.readouterr().err
