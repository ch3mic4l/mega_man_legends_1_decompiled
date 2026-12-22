"""tools/lint_accepted.py: the exact accepted-findings list of devicelint and fakematch (m7-linttool1fix2, orchestrator 2026-11-22 11:50)."""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import lint_accepted  # noqa: E402

DEVICELINT = ROOT / "tools" / "devicelint.py"
FAKEMATCH = ROOT / "tools" / "fakematch.py"
LIST = ROOT / "config" / "lint_accepted.yaml"

# The D7 shape of Stg_chase_player_timed: the calls before the one read sit in an arm that returns. The lint flags it (no relaxation).
D7_SRC = ("void f(StgRec *a) {\n    u8 *g = (u8 *)a + 0x348;\n    if (a->f03 == 2) {\n        Table_lookup_entry_stage(a);\n        return;\n    }\n"
          "    a->f56 = g[0];\n    Table_lookup_entry_stage(a);\n}\n")
TWIN = D7_SRC.replace("void f(", "void h(")


def write_list(root, entries, review=True):
    if review:
        (root / "review.md").write_text("verdict\n")
    lines = ["# test list"]
    for e in entries:
        for i, (k, v) in enumerate(e.items()):
            lines.append(("- " if i == 0 else "  ") + f"{k}: {json.dumps(v)}")
    (root / "config").mkdir(exist_ok=True)
    (root / "config/lint_accepted.yaml").write_text("\n".join(lines) + "\n")


def tree(tmp_path, text):
    d = tmp_path / "src/ovl/st05"
    d.mkdir(parents=True, exist_ok=True)
    (d / "text.c").write_text(text)
    r = subprocess.run([sys.executable, str(DEVICELINT), "--tree", "src/ovl"], cwd=tmp_path, capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def d7_entry(tmp_path, text, func="f"):
    (tmp_path / "config/lint_accepted.yaml").unlink(missing_ok=True)     # the finding as the tool prints it with no list
    rc, out, _ = tree(tmp_path, text)
    line = next(l for l in out.splitlines() if f": {func}: [D7 early-address] " in l)
    return {"id": "t-d7", "tool": "devicelint", "rule": "D7 early-address", "file": "src/ovl/st05/title_intro_raid_scenes.c", "function": func,
            "text": line.split("[D7 early-address] ", 1)[1], "body_sha256": lint_accepted.body_sha256(text, func),
            "review": "review.md", "ruling": "test ruling"}


def test_an_accepted_devicelint_finding_is_printed_and_not_counted(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, D7_SRC)
    assert rc == 0, out + err
    assert out.startswith("ACCEPTED (t-d7): src/ovl/st05/title_intro_raid_scenes.c:2: f: [D7 early-address]"), out
    assert "devicelint --tree: 0 finding(s)" in err


def test_one_changed_body_byte_counts_again(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, D7_SRC.replace("a->f03 == 2", "a->f03 == 3"))    # same finding text, one body byte changed
    assert rc == 1 and "ACCEPTED" not in out and ": f: [D7 early-address]" in out, out + err


# m7-gatexp1: the devicelint hash is the definition's token list (comments removed): a comment-only edit (a naming pass) keeps the
# entry; one code token still counts again (t868: a comment-only edit re-opened d22-st0d-near-mode2-walk under the raw-byte hash)
# The comments sit on existing lines: a D7 text names the file line of the first use, so an added line moves it (carried, m7-gatexp1).
COMMENTED = D7_SRC.replace("+ 0x348;\n", "+ 0x348;   /* the record's +0x348 byte: the chase timer */\n").replace(
    "        return;\n", "        return;   // caught\n")


def test_a_comment_only_edit_stays_accepted(tmp_path):
    assert COMMENTED != D7_SRC
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, COMMENTED)
    assert rc == 0 and out.startswith("ACCEPTED (t-d7): src/ovl/st05/title_intro_raid_scenes.c:2: f: [D7 early-address]"), out + err
    assert lint_accepted.body_sha256(COMMENTED, "f") == lint_accepted.body_sha256(D7_SRC, "f")


def test_one_code_token_after_a_comment_edit_counts_again(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, COMMENTED.replace("a->f03 == 2", "a->f03 == 3"))     # same text, one token changed
    assert rc == 1 and "ACCEPTED" not in out and ": f: [D7 early-address]" in out, out + err


def test_a_finding_not_in_the_list_counts(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, D7_SRC + TWIN)       # h: the same text and the same shape, but no entry of its own
    assert rc == 1 and "ACCEPTED (t-d7):" in out and "devicelint --tree: 1 finding(s)" in err, out + err
    assert [l for l in out.splitlines() if not l.startswith("ACCEPTED")][0].split(": ")[1] == "h"


@pytest.mark.parametrize("field,value", [("rule", "D7 other"), ("file", "src/ovl/st06/area_spawns_and_city_hall_scenes.c"), ("function", "g"),
                                         ("text", "pointer `g` ..."), ("tool", "fakematch")])
def test_each_field_must_match(tmp_path, field, value):
    e = d7_entry(tmp_path, D7_SRC)
    e[field] = value
    if field == "tool":
        e.update(commits="0" * 40, rule="fakematch history")
    write_list(tmp_path, [e])
    rc, out, err = tree(tmp_path, D7_SRC)
    assert rc == 1 and "ACCEPTED" not in out, out + err


def test_an_entry_with_no_reviewer_file_is_a_load_error(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)], review=False)
    rc, out, err = tree(tmp_path, D7_SRC)
    assert rc == 2 and "no reviewer verdict file review.md" in err, out + err
    e = d7_entry(tmp_path, D7_SRC)
    del e["review"]
    write_list(tmp_path, [e])
    rc, out, err = tree(tmp_path, D7_SRC)
    assert rc == 2 and "missing review" in err, out + err


@pytest.mark.parametrize("bad,msg", [
    ('- id: "a"\n  tool: devicelint\n', "not `- key"),
    ('  id: "a"\n', "before the first"),
    ('- id: "a"\n  id: "b"\n', "given twice"),
])
def test_the_subset_parser_refuses(bad, msg):
    with pytest.raises(lint_accepted.LoadError, match=msg):
        lint_accepted.parse(bad)


def test_bad_values_are_load_errors(tmp_path):
    base = d7_entry(tmp_path, D7_SRC)
    (tmp_path / "review.md").write_text("verdict\n")
    for k, v, msg in (("body_sha256", "abc", "64 lower-case"), ("ruling", " ", "ruling is empty"), ("rule", "D7", "<Dn> <name>"),
                      ("extra", "x", "unknown extra")):
        e = dict(base, **{k: v})
        with pytest.raises(lint_accepted.LoadError, match=msg):
            lint_accepted.validate([e], root=str(tmp_path))
    with pytest.raises(lint_accepted.LoadError, match="given twice"):
        lint_accepted.validate([base, dict(base)], root=str(tmp_path))
    hist = base | {"tool": "fakematch", "rule": "fakematch history"}
    for commits, msg in (("abc", "full 40-digit"), ("1" * 40 + "  " + "2" * 40, "full 40-digit"), ("1" * 40 + " " + "1" * 40, "twice")):
        with pytest.raises(lint_accepted.LoadError, match=msg):
            lint_accepted.validate([hist | {"commits": commits}], root=str(tmp_path))
    with pytest.raises(lint_accepted.LoadError, match="missing commits"):
        lint_accepted.validate([hist], root=str(tmp_path))
    with pytest.raises(lint_accepted.LoadError, match="unknown commit"):        # the m7-linttool1fix2 single-commit key is gone
        lint_accepted.validate([hist | {"commits": "1" * 40, "commit": "1" * 40}], root=str(tmp_path))


def test_the_list_is_read_only_when_a_finding_is_printed(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/lint_accepted.yaml").write_text("garbage\n")
    assert tree(tmp_path, "void f(void) {\n}\n")[0] == 0          # clean: never read
    assert tree(tmp_path, D7_SRC)[0] == 2                         # a finding: the bad list is an error


# --- fakematch history findings ----------------------------------------------------------------------------------------------------------

MARK = "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"


def git(cwd, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=cwd, check=True, capture_output=True,
                          text=True).stdout.strip()


# Statements after the first difference, beyond the excerpt's three tokens: a later edit there leaves the printed text the same.
TAIL = "    a->f08 = 5;\n    a->f0c = 7;\n    a->f10 = 9;\n"


def history_repo(tmp_path):
    """A promotion whose body is not the FUNCTIONAL one it replaced: a history finding naming the promotion commit."""
    (tmp_path / "src/ovl/st05").mkdir(parents=True)
    (tmp_path / "src/pc/functest").mkdir(parents=True)
    (tmp_path / "src/pc/functest/main.c").write_text('} tests[] = {\n    {"st05_func_A", t},\n    {"st05_func_B", t},\n')
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    fun = lambda n, v: (f"#ifdef NON_MATCHING\nvoid func_{n}(StgRec *a) {{\n    a->f04 = {v};\n{TAIL}}}\n#else\n"
                        f"INCLUDE_ASM(\"x\", func_{n});\n#endif\n")
    src.write_text(fun("A", 1) + fun("B", 1))
    git(tmp_path, "init", "-q")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "base")
    body = lambda n: MARK + f"void func_{n}(StgRec *a) {{\n    a->f04 = 2;\n{TAIL}}}\n"
    src.write_text(body("A") + body("B"))
    git(tmp_path, "commit", "-qam", "promote")
    return git(tmp_path, "rev-parse", "HEAD")


def fm(tmp_path):
    # --all-bodies (m7-fmrange1): these cases test the accepted-list keys of a history finding, so every marked body is judged, as
    # before range mode was scoped to the bodies a range changes (func_B and comment-only edits included).
    r = subprocess.run([sys.executable, str(FAKEMATCH), "--check", "--range", "HEAD~1", "--all-bodies", "src"], cwd=tmp_path,
                       capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def history_key(cwd, path, func, rev="HEAD"):
    r = subprocess.run([sys.executable, str(ROOT / "tools/lint_accepted.py"), "--history-key", path, func, rev], cwd=cwd,
                       capture_output=True, text=True, check=True)
    keys = dict(l.split(": ", 1) for l in r.stdout.splitlines() if not l.startswith("finding: "))
    return json.loads(keys["body_sha256"]), json.loads(keys["commits"])


def history_entry(tmp_path, sha, func="func_A"):
    (tmp_path / "config/lint_accepted.yaml").unlink(missing_ok=True)
    _, out, _ = fm(tmp_path)
    line = next(l for l in out.splitlines() if l.startswith(f"src/ovl/st05/title_intro_raid_scenes.c: {func}: "))
    body, commits = history_key(tmp_path, "src/ovl/st05/title_intro_raid_scenes.c", func)
    assert commits == sha
    return {"id": f"t-{func}", "tool": "fakematch", "rule": "fakematch history", "file": "src/ovl/st05/title_intro_raid_scenes.c", "function": func,
            "text": line.split(": ", 1)[1], "body_sha256": body, "commits": commits, "review": "review.md", "ruling": "test ruling"}


def test_an_accepted_history_finding_is_not_counted_and_others_still_count(tmp_path):
    sha = history_repo(tmp_path)
    rc, out, err = fm(tmp_path)
    assert rc == 1 and "fakematch --check: 2 finding(s)" in err and sha[:12] in out, out + err
    write_list(tmp_path, [history_entry(tmp_path, sha)])
    rc, out, err = fm(tmp_path)
    assert "ACCEPTED (t-func_A): src/ovl/st05/title_intro_raid_scenes.c: func_A: " in out, out + err
    assert rc == 1 and "fakematch --check: 1 finding(s)" in err and "\nsrc/ovl/st05/text.c: func_B: " in "\n" + out, out + err
    write_list(tmp_path, [history_entry(tmp_path, sha), history_entry(tmp_path, sha, "func_B")])
    assert fm(tmp_path)[0] == 0


def test_a_history_entry_with_another_commit_or_text_counts(tmp_path):
    sha = history_repo(tmp_path)
    base = git(tmp_path, "rev-parse", "HEAD~1")
    for change in ({"commits": base}, {"commits": "1" * 40}, {"commits": f"{sha} {base}"}, {"body_sha256": "0" * 64},
                   {"text": "func_A: something else " + sha[:12]}):
        write_list(tmp_path, [dict(history_entry(tmp_path, sha), **change)])
        rc, out, err = fm(tmp_path)
        assert rc == 1 and "ACCEPTED" not in out and "2 finding(s)" in err, (change, out + err)


@pytest.mark.parametrize("old,new", [
    ("a->f0c = 7;", "a->f0c = 8;"),             # a literal
    ("a->f0c = 7;", "a->f0c |= 7;"),            # an operator
    ("a->f10 = 9;\n", "a->f10 = 9;\n    a->f14 = 0;\n"),   # new tokens at the end of the body
])
def test_a_later_body_edit_after_an_accepted_history_finding_counts(tmp_path, old, new):
    """m7-linttool1fix3 #1/#2: the accepted finding's printed text is unchanged by a later edit past its excerpt; the compared body and
    the causal commits are not, so the finding counts again (the hole of the m7-linttool1fix2 review: a match on reachability alone)."""
    sha = history_repo(tmp_path)
    entry = history_entry(tmp_path, sha)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    text = src.read_text()
    a = text.index("void func_A")
    src.write_text(text[:a] + text[a:].replace(old, new, 1))
    git(tmp_path, "commit", "-qam", "a later edit")
    write_list(tmp_path, [entry])
    rc, out, err = fm(tmp_path)
    line = next(l for l in out.splitlines() if ": func_A: " in l)
    assert line == f"src/ovl/st05/title_intro_raid_scenes.c: {entry['text']}", out          # the same printed text ...
    assert rc == 1 and "ACCEPTED" not in out and "fakematch --check: 2 finding(s)" in err, out + err    # ... and it counts


def test_an_edit_given_back_still_counts(tmp_path):
    """The same body by an edit and its revert: the body hash holds, the causal commit set does not (two more commits)."""
    sha = history_repo(tmp_path)
    entry = history_entry(tmp_path, sha)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    text = src.read_text()
    src.write_text(text.replace("a->f0c = 7;", "a->f0c = 8;", 1))
    git(tmp_path, "commit", "-qam", "edit")
    src.write_text(text)
    git(tmp_path, "commit", "-qam", "edit back")
    assert history_key(tmp_path, "src/ovl/st05/title_intro_raid_scenes.c", "func_A")[0] == entry["body_sha256"]
    write_list(tmp_path, [entry])
    rc, out, err = fm(tmp_path)
    assert rc == 1 and "ACCEPTED" not in out, out + err


def test_a_comment_or_another_functions_edit_keeps_the_acceptance(tmp_path):
    """The untouched accepted body still passes: a later commit that changes only a comment in it, or only another function of the
    file, changes neither the compared tokens nor the causal set."""
    sha = history_repo(tmp_path)
    entry = history_entry(tmp_path, sha)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    text = src.read_text()
    a = text.index("void func_A")
    src.write_text(text[:a] + text[a:].replace("a->f0c = 7;", "a->f0c = 7; /* a comment */", 1))
    git(tmp_path, "commit", "-qam", "comment")
    write_list(tmp_path, [entry])
    rc, out, err = fm(tmp_path)
    assert "ACCEPTED (t-func_A): src/ovl/st05/title_intro_raid_scenes.c: func_A: " in out and "fakematch --check: 1 finding(s)" in err, out + err


def test_a_later_edit_after_an_accepted_d7_entry_counts(tmp_path):
    """m7-linttool1fix3 #2: the D7 returning-arm entry stops matching after any later code edit of the body, the D7 text unchanged
    (a comment-only edit keeps it since m7-gatexp1: test_a_comment_only_edit_stays_accepted)."""
    entry = d7_entry(tmp_path, D7_SRC)
    write_list(tmp_path, [entry])
    for edited in (D7_SRC.replace("a->f56 = g[0];", "a->f56 = g[0] + 1;"), D7_SRC.replace("return;", "return; ;"),
                   D7_SRC[:-2] + "    a->f57 = 0;\n}\n"):
        rc, out, err = tree(tmp_path, edited)
        finding = next(l for l in out.splitlines() if "[D7 early-address]" in l)
        assert finding.endswith(entry["text"]) and not finding.startswith("ACCEPTED") and rc == 1, (edited, out + err)
    assert tree(tmp_path, D7_SRC)[0] == 0          # the untouched body still passes


def test_a_history_entry_with_no_reviewer_file_is_a_load_error(tmp_path):
    sha = history_repo(tmp_path)
    write_list(tmp_path, [history_entry(tmp_path, sha)], review=False)
    rc, out, err = fm(tmp_path)
    assert rc == 2 and "no reviewer verdict file" in err, out + err


# --- marker/body events (invented source and history only) --------------------------------------------------------------------------------

def marker_body_repo(tmp_path, restore=True, twin=False):
    """One matching promotion, then a marker/body event. Restore only the body so the event is the only finding."""
    paths = ["src/ovl/st05/title_intro_raid_scenes.c"] + (["src/ovl/st06/area_spawns_and_city_hall_scenes.c"] if twin else [])
    body = f"void func_A(StgRec *a) {{\n    a->f04 = 1;\n{TAIL}}}\n"
    for path in paths:
        src = tmp_path / path
        src.parent.mkdir(parents=True)
        src.write_text('#ifdef NON_MATCHING\n' + body + '#else\nINCLUDE_ASM("x", func_A);\n#endif\n')
    reg = tmp_path / "src/pc/functest/main.c"
    reg.parent.mkdir(parents=True)
    reg.write_text('} tests[] = {\n    {"st05_func_A", t},\n    {"st06_func_A", t},\n')
    git(tmp_path, "init", "-q")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "base")
    for path in paths:
        (tmp_path / path).write_text(MARK + body)
    git(tmp_path, "commit", "-qam", "promote unchanged body")
    base = git(tmp_path, "rev-parse", "HEAD")
    for path in paths:
        (tmp_path / path).write_text(MARK.replace("pointer", "early pointer") + body.replace("f04 = 1", "f04 = 2"))
    git(tmp_path, "commit", "-qam", "edit marker and body")
    event = git(tmp_path, "rev-parse", "HEAD")
    if restore:
        for path in paths:
            (tmp_path / path).write_text(MARK.replace("pointer", "early pointer") + body)
        git(tmp_path, "commit", "-qam", "restore body alone")
    return base, event


def marker_body_check(tmp_path, base):
    r = subprocess.run([sys.executable, str(FAKEMATCH), "--check", "--range", base], cwd=tmp_path, capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def marker_body_entry(event):
    return {"id": "t-event", "tool": "fakematch", "rule": "fakematch marker-body", "file": "src/ovl/st05/title_intro_raid_scenes.c",
            "function": "func_A", "text": f"func_A: FAKEMATCH marker and body edited together after promotion in {event[:12]}",
            "commit": event, "review": "review.md", "ruling": "synthetic test ruling"}


def test_accepted_marker_body_event_is_printed_and_not_counted(tmp_path):
    base, event = marker_body_repo(tmp_path)
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 1 and "fakematch --check: 1 finding(s)" in err, out + err
    entry = marker_body_entry(event)
    assert out.strip() == f"{entry['file']}: {entry['text']}"
    write_list(tmp_path, [entry])
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 0 and "fakematch --check: 0 finding(s)" in err, out + err
    assert out.strip() == f"ACCEPTED (t-event): {entry['file']}: {entry['text']}"


@pytest.mark.parametrize("field", ["commit", "text", "file", "function"])
def test_each_marker_body_key_field_must_match(tmp_path, field):
    base, event = marker_body_repo(tmp_path)
    entry = marker_body_entry(event)
    # A different full SHA with the same printed 12-digit prefix must count again.
    entry[field] = {"commit": event[:-1] + ("0" if event[-1] != "0" else "1"), "text": entry["text"] + ".",
                    "file": "src/ovl/st06/area_spawns_and_city_hall_scenes.c", "function": "func_B"}[field]
    write_list(tmp_path, [entry])
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 1 and "ACCEPTED" not in out and "fakematch --check: 1 finding(s)" in err, out + err


def test_acceptance_does_not_cover_a_second_event_for_the_same_function(tmp_path):
    base, event = marker_body_repo(tmp_path, restore=False)
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(src.read_text().replace("early pointer", "pointer").replace("f04 = 2", "f04 = 1"))
    git(tmp_path, "commit", "-qam", "restore both marker and body: another event")
    second = git(tmp_path, "rev-parse", "HEAD")
    write_list(tmp_path, [marker_body_entry(event)])
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 1 and "fakematch --check: 1 finding(s)" in err, out + err
    lines = out.splitlines()
    assert len(lines) == 2 and lines[0].startswith("ACCEPTED (t-event):"), out
    assert lines[1] == f"src/ovl/st05/title_intro_raid_scenes.c: {marker_body_entry(second)['text']}"


def test_acceptance_does_not_cover_the_same_function_in_another_file(tmp_path):
    base, event = marker_body_repo(tmp_path, twin=True)
    write_list(tmp_path, [marker_body_entry(event)])
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 1 and "fakematch --check: 1 finding(s)" in err, out + err
    assert f"\nsrc/ovl/st06/text.c: {marker_body_entry(event)['text']}" in out, out
    assert out.count("ACCEPTED (t-event):") == 1


def test_marker_body_acceptance_does_not_accept_a_body_history_finding(tmp_path):
    base, event = marker_body_repo(tmp_path, restore=False)
    write_list(tmp_path, [marker_body_entry(event)])
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 1 and "fakematch --check: 1 finding(s)" in err, out + err
    assert "ACCEPTED (t-event):" in out and "body differs from the body promoted" in out, out


@pytest.mark.parametrize("field,value,error", [
    ("commit", None, "missing commit"), ("commit", "a" * 12, "full 40-digit"),
    ("commit", "A" * 40, "lower-case"), ("body_sha256", "0" * 64, "unknown body_sha256"),
    ("commits", "0" * 40, "unknown commits"), ("review", None, "missing review"),
    ("review", "missing.md", "no reviewer verdict file"), ("ruling", " ", "ruling is empty"),
    ("rule", "fakematch event", "fakematch rule must be"),
])
def test_malformed_marker_body_entry_is_an_error(tmp_path, field, value, error):
    base, event = marker_body_repo(tmp_path)
    entry = marker_body_entry(event)
    if value is None:
        del entry[field]
    else:
        entry[field] = value
    write_list(tmp_path, [entry])
    rc, out, err = marker_body_check(tmp_path, base)
    assert rc == 2 and error in err and "ACCEPTED" not in out, out + err


def test_marker_body_key_printer_names_the_exact_event_not_the_current_body(tmp_path):
    _, event = marker_body_repo(tmp_path, restore=False)
    command = [sys.executable, str(ROOT / "tools/lint_accepted.py"), "--marker-body-key", "src/ovl/st05/title_intro_raid_scenes.c", "func_A"]
    r = subprocess.run(command, cwd=tmp_path, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    key = {k: json.loads(v) for k, v in (line.split(": ", 1) for line in r.stdout.splitlines())}
    assert key == {k: v for k, v in marker_body_entry(event).items() if k not in ("id", "review", "ruling")}
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.write_text(src.read_text().replace("f04 = 2", "f04 = 1"))
    git(tmp_path, "commit", "-qam", "restore body alone")
    r = subprocess.run(command + [event[:12]], cwd=tmp_path, capture_output=True, text=True)
    assert r.returncode == 0 and f'commit: "{event}"' in r.stdout, r.stdout + r.stderr
    for args in (command, command + ["HEAD~2"], command + ["HEAD~3"], command + ["missing-revision"],
                 command[:-1] + ["func_B", event], command[:-2] + ["src/ovl/st06/area_spawns_and_city_hall_scenes.c", "func_A", event]):
        r = subprocess.run(args, cwd=tmp_path, capture_output=True, text=True)
        assert r.returncode == 2 and not r.stdout and "no marker/body event" in r.stderr, r.stdout + r.stderr


# --- the real list ------------------------------------------------------------------------------------------------------------------------

def test_the_real_list_parses_and_names_only_the_ruled_findings():
    entries = lint_accepted.parse(LIST.read_text())
    assert len(entries) == 44   # m7-promo1hits1fix1's probe entry + m7-st13retry1fix1's hit-step entry + m7-frenb1fix2's Title entry
    assert sorted(e["function"] for e in entries if e["tool"] == "devicelint") == (
        ["St05_step_actor_response_transition"] * 2 + ["Stg_actor_queue_hit_test", "Stg_anim_palette16_step"]
        + ["Stg_chase_player_timed"] * 3
        + ["Stg_near_mode2_walk", "Stg_route_actor_check_links"] + ["Stg_spark_emitter_spawn_step"] * 3)
    assert len([e for e in entries if e["rule"] == "D22 byte-offset-read"]) == 8
    # st13's four restored D22 reads (orchestrator 2026-12-06 10:3x, SR8F-Q1 (a); m7-subrec12fix1 r1): exact text, current body hash
    st13 = {e["id"]: e for e in entries if e["rule"] == "D22 byte-offset-read" and e["file"] == "src/ovl/st13/stage_entry_and_ruins_foes.c"}
    assert sorted(st13) == ["d22-st13-queue-hit-test-510", "d22-st13-spark-spawn-188", "d22-st13-spark-spawn-18a", "d22-st13-spark-spawn-18c"]
    for e in st13.values():
        assert e["text"].startswith("M39 byte-offset cast read on typed object: "), e["id"]
        assert e["body_sha256"] == lint_accepted.body_sha256((ROOT / e["file"]).read_bytes().decode("latin-1"), e["function"]), e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-subrec8fix1-r1-review.md" and "SR8F-Q1 (a)" in e["ruling"], e["id"]
    # two restored D22 accesses the fix-round briefs required or allowed (orchestrator 2026-12-06 07:3x and 08:5x, m7-subrec2fix2)
    d22 = {"d22-st0d-near-mode2-walk": ("src/ovl/st0d/near_actors_and_awards.c", "m7-subrec5fix1", "07:3x"),
           "d22-st08-route-actor-check-links": ("src/ovl/st08/awards_and_trials.c", "m7-subrec6fix1", "08:5x")}
    for e in (e for e in entries if e["id"] in d22):
        path, task, when = d22.pop(e["id"])
        assert e["tool"] == "devicelint" and e["rule"] == "D22 byte-offset-read" and e["file"] == path, e["id"]
        assert e["body_sha256"] == lint_accepted.body_sha256((ROOT / path).read_text(), e["function"]), e["id"]
        assert e["review"] == f"/home/chris/MML1/.team/{task}-r1-review.md", e["id"]
        assert e["ruling"].startswith(f"orchestrator 2026-12-06 {when}: "), e["id"]
    assert not d22
    # DEV-Q1 (a) (orchestrator 2026-12-06 10:1x): the two D22 reads subrec7fix1 restored, keyed to the body they sit in
    dev = sorted((e for e in entries if e["id"].startswith("d22-st05-response-transition-")), key=lambda e: e["id"])
    assert [e["id"] for e in dev] == ["d22-st05-response-transition-442", "d22-st05-response-transition-520"]
    for e, off in zip(dev, ("0x442", "0x520")):
        assert e["rule"] == "D22 byte-offset-read" and e["file"] == "src/ovl/st05/stage_objects.c"
        assert e["text"].endswith("( ( u8 * ) obj + " + off + " )"), e["id"]
        assert e["body_sha256"] == lint_accepted.body_sha256((ROOT / e["file"]).read_text(), e["function"]), e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-subrec7fix1-r1-review.md" and "DEV-Q1 (a)" in e["ruling"]
    palette = next(e for e in entries if e["id"] == "d5-st00-palette16-frame-r1")
    assert palette["file"] == "src/ovl/st00/sprite_palette_anim.c" and palette["rule"] == "D5 unused-local"
    assert palette["body_sha256"] == lint_accepted.body_sha256((ROOT / palette["file"]).read_text(), palette["function"])
    assert palette["review"] == "/home/chris/MML1/.team/m7-stgsingle34fix-r1-review.md"
    assert "Frame R1" in palette["ruling"] and "Stg_sprite_fx_fade_shrink" in palette["ruling"]
    reverts = {"func_8010E94C": "4cfb0e79ac", "func_8010F4A0": "e4b8f58934", "func_8010EB74": "6f07728cb5"}
    hist = [e for e in entries if e["tool"] == "fakematch" and e["function"] in reverts]
    assert sorted(e["function"] for e in hist) == sorted(list(reverts) * 2) and len({e["id"] for e in hist}) == 6
    for e in hist:
        commits = e["commits"].split()
        assert commits[0].startswith("ad04dd18e3a5") and any(c.startswith(reverts[e["function"]]) for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
    # the st06 pitch rename/give-back pair, net zero at the tip (orchestrator ruling 2026-11-23 10:12, m7-mainname15fix2)
    pitch = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Stg_init_contact_approach"]
    assert sorted(e["id"] for e in pitch) == ["fm-st06-pitch-giveback", "fm-st06-pitch-rename"]
    # family 253: six own rename/body pairs at 2f9d11ac8e45, PS1 bytes unchanged (orchestrator 2026-11-24 21:30, m7-stgfamsw1 r1 option (a));
    # the three st0b keys also hold m7-namepass40's identifier-only [sym] commits (orchestrator ruling NP40-FM, 2026-12-04)
    fam253 = {   # function: (id stem, file, promotion commit, the later commits of its key)
        "St06_table_cue_actor_update": ("fm-st06-tablecue", "src/ovl/st06/leashed_scene_actors.c", "5c965805caa5",
                                        ["2f9d11ac8e45", "05d2b5c45efc"]),
        "St0b_lake_cued_actor_update": ("fm-st0b-lakecued", "src/ovl/st0b/scene_and_near_actors.c", "77c1c1b58316",
                                        ["c6ad8c3266a6", "9fe781ec02fc", "2f9d11ac8e45", "05d2b5c45efc"]),
        "St0b_script_actor_A570_update": ("fm-st0b-a570", "src/ovl/st0b/scene_and_near_actors.c", "77c1c1b58316",
                                          ["c6ad8c3266a6", "9fe781ec02fc", "d738d6f69014", "2f9d11ac8e45"]),
        "St0b_variant_script_actor_update": ("fm-st0b-variant", "src/ovl/st0b/scene_and_near_actors.c", "77c1c1b58316",
                                             ["c6ad8c3266a6", "9fe781ec02fc", "d738d6f69014", "2f9d11ac8e45"]),
        "St17_timed_paired_script_actor_update": ("fm-st17-timedpair", "src/ovl/st17/scene_text_groups.c", "77c1c1b58316",
                                                  ["fa44f5d8f076", "2f9d11ac8e45", "47b7c783a64b", "b9df3235002f"]),
        "St17_group_0B_actor_update": ("fm-st17-group0b", "src/ovl/st17/orbit_actor.c", "77c1c1b58316",
                                       ["2f9d11ac8e45", "05d2b5c45efc"]),
    }
    fam = [e for e in entries if e["tool"] == "fakematch" and e["function"] in fam253]
    assert sorted(e["id"] for e in fam) == sorted(f"{s}-{k}" for s, *_ in fam253.values() for k in ("rename", "body"))
    for e in fam:
        stem, path, promo, later = fam253[e["function"]]
        commits = e["commits"].split()
        assert e["id"].startswith(stem + "-") and e["file"] == path and e["rule"] == "fakematch history", e["id"]
        assert [c[:12] for c in commits] == [promo] + later and all(len(c) == 40 for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-stgfamsw1-r1-review.md", e["id"]
        assert e["ruling"].startswith("orchestrator 2026-11-24 21:30 (") and "m7-stgfamsw1 r1 option (a)" in e["ruling"], e["id"]
        same = [f for f in fam if f["function"] == e["function"]]
        assert len({f["body_sha256"] for f in same}) == 1 and len({f["commits"] for f in same}) == 1, e["id"]
    # the scalar D_80098934 of collide_moji_hud.c: four FAKEMATCH bodies read it directly, PS1 bytes unchanged (user 2026-11-27 mainq1 Q1 (a), m7-mainq2 r1)
    scalar = {"Hud_draw_sprite": "3eb48bc1a9dc", "Hud_draw_sprite_coloured": "b5b7fa64139e", "Map_backdrop_draw": "b684a2920694",
              "Map_view_draw_cells": "5bbca009129b"}
    disp = [e for e in entries if e["tool"] == "fakematch" and e["function"] in scalar]
    assert sorted(e["function"] for e in disp) == sorted(scalar)
    for e in disp:
        commits = e["commits"].split()
        assert e["file"] == "src/main/collide_moji_hud.c" and e["id"].endswith("-d80098934"), e["id"]
        assert commits[0].startswith(scalar[e["function"]]) and any(c.startswith("10906fbcde") for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["ruling"] == ("user 2026-11-27 (mainq1 Q1 (a)): spelling-only change for the scalar D_80098934 D1 amendment;"
                               " no general rule"), e["id"]
    # Effect_scale_step_fade: braces-only change after its promotion, codegen unchanged (orchestrator 2026-11-30 04:1x, m7-fnlmain8 review P2 #2)
    esf = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Effect_scale_step_fade"]
    assert [e["id"] for e in esf] == ["fm-main-esf-braces"]
    for e in esf:
        commits = e["commits"].split()
        assert e["rule"] == "fakematch history" and e["file"] == "src/main/effect_scale_radial.c", e["id"]
        assert commits[0].startswith("7ad838c10a4c") and "690f4fa5b91df125d690da29e3a58ce3a5dae222" in commits, e["id"]
        assert all(len(c) == 40 for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-fnlmain8-r1-review.md", e["id"]
        assert e["ruling"].startswith("orchestrator 2026-11-30 04:1x (") and "m7-fnlmain8 review P2 #2" in e["ruling"], e["id"]
    # st0c Stg_actor_shadow_step: header rename/give-back pair, net zero at the tip (orchestrator 2026-11-30 22:2x, m7-namepass15fix1 r1)
    shadow = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Stg_actor_shadow_step"]
    assert [e["id"] for e in shadow] == ["fm-st0c-shadow-giveback"]
    for e in shadow:
        commits = e["commits"].split()
        assert e["rule"] == "fakematch history" and e["file"] == "src/ovl/st0c/subgate_scene_and_near_actors.c", e["id"]
        assert commits[0].startswith("e117fb084425") and "7136146937da6ea17e69ccbee75e03f480f477ae" in commits, e["id"]
        assert len(commits) == 7 and all(len(c) == 40 for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-namepass15-r1-review.md", e["id"]
        assert e["ruling"].startswith("rename/give-back pair, net zero at the tip, orchestrator 2026-11-30 22:2x ("), e["id"]
    # st0b Stg_update_multi_part_actor: post-promotion lint fixes inside the promoting task (orchestrator 2026-12-02 14:2x, OF1-Q2 (a))
    multipart = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Stg_update_multi_part_actor"]
    assert [e["id"] for e in multipart] == ["fm-st0b-multipart-ywiden"]
    for e in multipart:
        commits = e["commits"].split()
        assert e["rule"] == "fakematch history" and e["file"] == "src/ovl/st0b/scene_and_near_actors.c", e["id"]
        assert commits[0].startswith("ccb96961e0a7") and len(commits) == 4 and all(len(c) == 40 for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-opusform1-r1-review.md", e["id"]
        assert e["ruling"].startswith("orchestrator 2026-12-02 14:2x OF1-Q2 (a) ("), e["id"]
    # Player_draw_prepare: typed player parameter after its promotion (orchestrator 2026-12-04, FP6SPLIT2-Q1 (a))
    prepare = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Player_draw_prepare"]
    assert [e["id"] for e in prepare] == ["fm-main-player-draw-prepare-param"]
    for e in prepare:
        commits = e["commits"].split()
        assert e["rule"] == "fakematch history" and e["file"] == "src/main/world_draw.c", e["id"]
        assert [c[:12] for c in commits] == ["4576c99aac7c", "17bf2ad04ea9", "62647917e2bd"] and all(len(c) == 40 for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-fp6split2-r1-review.md", e["id"]
        assert e["ruling"] == "orchestrator 2026-12-04 FP6SPLIT2-Q1 (a)", e["id"]
    # Actor_draw_all: the one marker-and-body event of 05a3f76d16cf (orchestrator 2026-12-05 08:2x, m7-fp6sa1 review P2; m7-fablepass10fix1)
    actor = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Actor_draw_all"]
    assert [e["id"] for e in actor] == ["fm-main-actor-draw-all-marker-body"]
    for e in actor:
        assert e["rule"] == "fakematch marker-body" and e["file"] == "src/main/world_draw.c", e["id"]
        assert e["commit"] == "05a3f76d16cfac87d0ecb91684b806ac22474968" and e["text"].endswith("after promotion in 05a3f76d16cf"), e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-fp6sa1-r1-review.md", e["id"]
        assert e["ruling"] == "orchestrator 2026-12-05 08:2x (fp6sa1 review P2)", e["id"]
    # Map_probe_trigger_part: the one marker-and-body event of a90e114409c3 (orchestrator 2026-12-13 17:0x, P6; m7-promo1hits1 review
    # P2 #2; m7-promo1hits1fix1)
    probe = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Map_probe_trigger_part"]
    assert [e["id"] for e in probe] == ["fm-main-map-probe-trigger-part-marker-body"]
    for e in probe:
        assert e["rule"] == "fakematch marker-body" and e["file"] == "src/main/collide_moji_hud.c", e["id"]
        assert e["commit"] == "a90e114409c3c2476056f3eb8067edcbabd82deb" and e["text"].endswith("after promotion in a90e114409c3"), e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-promo1hits1-r1-review.md", e["id"]
        assert e["ruling"].startswith("orchestrator 2026-12-13 17:0x (P6; "), e["id"]
    # st13 Stg_enemy_hit_step: the one marker-and-body event of 6f92a4128df3 (orchestrator 2026-12-13 18:0x P6, m7-st13retry1 review P2 #1;
    # m7-st13retry1fix1)
    hit = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Stg_enemy_hit_step"]
    assert [e["id"] for e in hit] == ["fm-st13-enemy-hit-step-marker-body"]
    for e in hit:
        assert e["rule"] == "fakematch marker-body" and e["file"] == "src/ovl/st13/objects_and_actors.c", e["id"]
        assert e["commit"] == "6f92a4128df37e643efcbca832df04c75abfb53a" and e["text"].endswith("after promotion in 6f92a4128df3"), e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-st13retry1-r1-review.md", e["id"]
        assert e["ruling"].startswith("orchestrator 2026-12-13 18:0x P6 (st13retry1 review P2 #1"), e["id"]
    # st00 Title_step_cue_00_timed_actor_modes: the m7-frenb1 SceneRec retype's slots[] edit of a promoted body (orchestrator 2026-12-19,
    # m7-frenb1fix2 brief item 1; m7-frenb1fix1 review P2 #1): an edited body, not a rename pin
    title = [e for e in entries if e["tool"] == "fakematch" and e["function"] == "Title_step_cue_00_timed_actor_modes"]
    assert [e["id"] for e in title] == ["fm-st00-title-cue00-scenerec"]
    for e in title:
        commits = e["commits"].split()
        assert e["rule"] == "fakematch history" and e["file"] == "src/ovl/st00/scene_cues.c", e["id"]
        assert [c[:12] for c in commits] == ["68594d15eaed", "4c672e10ce33"] and all(len(c) == 40 for c in commits), e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
        assert e["review"] == "/home/chris/MML1/.team/m7-frenb1fix1-r1-review.md", e["id"]
        assert e["ruling"].startswith("orchestrator 2026-12-19 m7-frenb1fix2 brief item 1 ("), e["id"]
    assert (len(hist) + len(pitch) + len(fam) + len(disp) + len(esf) + len(shadow) + len(multipart) + len(prepare) + len(actor)
            + len(probe) + len(hit) + len(title) == len([e for e in entries if e["tool"] == "fakematch"]))
    # the timed-pair key re-keyed after the [sym] callee rename fa44f5d8f0 (identifier only; orchestrator 2026-11-25 12:40, m7-stgapply72fix r1)
    timed = [e for e in fam if e["function"] == "St17_timed_paired_script_actor_update"]
    assert sorted(e["id"] for e in timed) == ["fm-st17-timedpair-body", "fm-st17-timedpair-rename"]
    for e in timed:
        assert e["body_sha256"] == "3287824655bc75b74c8fa198eb8fd196d2cfa7265c25626ec581ef81b837783a", e["id"]
        assert e["commits"].split()[1] == "fa44f5d8f0763dd1ca3ebfa050a462b039d7b80b", e["id"]
        assert "orchestrator 2026-11-25 12:40" in e["ruling"] and "m7-stgapply72fix r1" in e["ruling"], e["id"]
    for e in pitch:
        commits = e["commits"].split()
        assert any(c.startswith("7f3b88db85c0") for c in commits) and any(c.startswith("ec8420c4e06a") for c in commits), e["id"]
        # the second verified pair (rename 722b1be8c7, revert 76cb784075; orchestrator 2026-11-23 18:05, m7-mainname17fix)
        assert any(c.startswith("722b1be8c776") for c in commits) and any(c.startswith("76cb78407578") for c in commits), e["id"]
        assert commits[0].startswith("d0de4e52aced") and len(commits) == 6, e["id"]
        assert lint_accepted.cited(e["text"]) <= {c[:12] for c in commits}, e["id"]
    for e in entries:
        assert e["ruling"] and e["review"].endswith("-review.md")


# --- the reviewer's probe on the real history (m7-linttool1fix2 review P2) ------------------------------------------------------------------

LANE3_TIP = "9815873fc5"      # lane3's tip the m7-stgpair4fix2 review cleared; on master since its merge
ST09 = "src/ovl/st09/text_8010A13C.c"
# Files renamed since LANE3_TIP (m7-filenames2): the list keys its entries on today's path, the pinned probes read the old one.
PINNED_PATHS = {"src/ovl/st09/ground_objects.c": ST09}


def pinned_list(tmp_path):
    """The accepted list with today's paths back to their names at LANE3_TIP (a path-only re-key, [P20b])."""
    text = LIST.read_text()
    for new, old in PINNED_PATHS.items():
        assert new in text, new
        text = text.replace(new, old)
    out = tmp_path / "lint_accepted.pinned.yaml"
    out.write_text(text)
    return out


def probe_commit(clone, old, new):
    """A commit on LANE3_TIP whose st09 file differs by one replacement, written with a scratch index (no checkout)."""
    env = dict(os.environ, GIT_INDEX_FILE=str(clone / "probe.index"))
    run = lambda *a, **k: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=clone, env=env, check=True,
                                         capture_output=True, text=True, **k).stdout.strip()
    text = run("show", f"{LANE3_TIP}:{ST09}")
    assert text.count(old) == 1
    blob = run("hash-object", "-w", "--stdin", input=text.replace(old, new) + "\n")
    run("read-tree", LANE3_TIP)
    mode = run("ls-tree", LANE3_TIP, ST09).split()[0]
    run("update-index", "--cacheinfo", f"{mode},{blob},{ST09}")
    return run("commit-tree", run("write-tree"), "-p", LANE3_TIP, "-m", "probe")


def real_history(clone, rev, listed):
    """{finding text: accepted id or None} of st09 func_8010E94C at `rev`, keyed with the real list."""
    sys.path.insert(0, str(ROOT / "tools"))
    import fakematch
    old = os.getcwd()
    os.chdir(clone)
    try:
        trace = {}
        msgs = fakematch.body_findings(ST09, "func_8010E94C", fakematch.git_show(rev, ST09), rev, notices=[], trace=trace)
        acc = lint_accepted.Accepted(path=str(listed), root=str(ROOT))
        return {m: acc.history(ST09, "func_8010E94C", m, trace) for m in msgs}
    finally:
        os.chdir(old)


@pytest.mark.skipif(subprocess.run(["git", "cat-file", "-e", f"{LANE3_TIP}^{{commit}}"], cwd=ROOT).returncode != 0,
                    reason="lane3's tip is not in this clone")
def test_the_reviewers_probe_counts_on_the_real_history(tmp_path):
    """The review's probe: st09 func_8010E94C at lane3's tip, with `>= 0xB` -> `>= 0xC` on top of the accepted revert. Both listed
    findings are accepted at the tip; after the edit the body finding's text is the same, and it counts (as does the rename one)."""
    clone = tmp_path / "clone"
    subprocess.run(["git", "clone", "-q", "--shared", "--no-checkout", str(ROOT), str(clone)], check=True, capture_output=True)
    listed = pinned_list(tmp_path)
    at_tip = real_history(clone, LANE3_TIP, listed)
    assert sorted(at_tip.values()) == ["fm-st09-watch-revert-body", "fm-st09-watch-revert-rename"], at_tip
    probe = probe_commit(clone, ">= 0xB", ">= 0xC")
    after = real_history(clone, probe, listed)
    assert set(after) == set(at_tip), after              # the same printed texts ...
    assert set(after.values()) == {None}, after          # ... and none is accepted


# --- m7-harden2: carried row 5 (m7-linttool1fix3 review P2 #1) -------------------------------------------------------------------------
HISTORY = {"src/ovl/st09/text_8010A13C.c": ("func_8010E94C", "st09"), "src/ovl/st13/text_80104F90.c": ("func_8010F4A0", "st13"),
           "src/ovl/st1a/text_8010C530.c": ("func_8010EB74", "st1a")}


def history_at(clone, path, func, rev, listed):
    """{finding text: accepted id or None} of FUNC in PATH at REV, keyed with the real list."""
    sys.path.insert(0, str(ROOT / "tools"))
    import fakematch
    old = os.getcwd()
    os.chdir(clone)
    try:
        trace = {}
        msgs = fakematch.body_findings(path, func, fakematch.git_show(rev, path), rev, notices=[], trace=trace)
        acc = lint_accepted.Accepted(path=str(LIST), root=str(ROOT))
        cur = path_now(path, rev)
        return {m: acc.history(cur, func, m.replace(path, cur), trace) for m in msgs}
    finally:
        os.chdir(old)


RENAME_STATUS = re.compile(r"[RC]([0-9]{1,3})")


class RenameRecordError(ValueError):
    """A `git diff --name-status` rename output that path_now refuses (malformed record, no destination, two destinations)."""


def rename_destination(moved, path):
    """The one destination `git diff --name-status` output `moved` gives `path`. Fail closed (m7-filenames3fix1, review P2): every
    line must be a whole rename or copy record, `R<score>` / `C<score>` (score 0-100, digits only) and exactly three tab fields;
    any other line is an error, never skipped; no record for `path`, or more than one, is an error too."""
    found = []
    for line in moved.splitlines():
        fields = line.split("\t")
        status = RENAME_STATUS.fullmatch(fields[0])
        if status is None or int(status.group(1)) > 100 or len(fields) != 3 or not fields[1] or not fields[2]:
            raise RenameRecordError(f"not a git rename/copy record: {line!r}")
        if fields[1] == path:
            found.append(fields[2])
    if len(found) != 1:
        raise RenameRecordError(f"{path}: {'no' if not found else len(found)} rename record(s), need exactly one ({found})")
    return found[0]


def path_now(path, rev, root=ROOT):
    """`path` (as named at the pinned revision `rev`) under its name at HEAD: itself, or the one path git's rename detection maps it
    to since `rev` (the 1.0.1 file renames: the list's entries name the new path, in `file` and in the finding text), else an error
    (never another file's entry). A failing git child raises CalledProcessError."""
    listed = subprocess.run(["git", "ls-tree", "--name-only", "HEAD", "--", path], cwd=root, check=True, capture_output=True,
                            text=True).stdout.splitlines()
    if listed == [path]:
        return path
    moved = subprocess.run(["git", "diff", "--name-status", "--find-renames", "-l0", "--diff-filter=R", rev, "HEAD", "--", "src/"],
                           cwd=root, check=True, capture_output=True, text=True).stdout
    return rename_destination(moved, path)


OLD, NEW = "src/ovl/st13/text_80104F90.c", "src/ovl/st13/objects_and_actors.c"


@pytest.mark.parametrize("status", ["R100", "R0", "R086", "C100", "C075"])
def test_rename_destination_accepts_whole_records(status):
    moved = f"R100\tsrc/a.c\tsrc/b.c\n{status}\t{OLD}\t{NEW}\n"
    assert rename_destination(moved, OLD) == NEW


@pytest.mark.parametrize("line", [
    f"Rbogus\t{OLD}\t{NEW}",                 # score not digits
    f"R101\t{OLD}\t{NEW}",                   # score over 100
    f"R\t{OLD}\t{NEW}",                      # no score
    f"R-1\t{OLD}\t{NEW}",                    # sign
    f"R1000\t{OLD}\t{NEW}",                  # four digits
    f"r100\t{OLD}\t{NEW}",                   # lower case
    f"M\t{OLD}",                             # unknown status, two fields
    f"X100\t{OLD}\t{NEW}",                   # unknown status letter
    f"D\t{OLD}\t{NEW}",                      # status without a score
    f"R100\t{OLD}",                          # missing destination field
    f"R100\t{OLD}\t{NEW}\textra",            # extra field
    f"R100\t{OLD}\t",                        # empty destination
    f"R100\t\t{NEW}",                        # empty source
    "",                                      # blank line
])
def test_rename_destination_refuses_malformed_records(line):
    """A bad record refuses the whole output, also when it names another file and a valid record for `path` follows."""
    with pytest.raises(RenameRecordError, match="not a git rename/copy record"):
        rename_destination(f"{line}\nR100\t{OLD}\t{NEW}\n", OLD)
    with pytest.raises(RenameRecordError, match="not a git rename/copy record"):
        rename_destination(f"R100\t{OLD}\t{NEW}\n{line.replace(OLD, 'src/other.c')}\n", OLD)


def test_rename_destination_refuses_no_match():
    with pytest.raises(RenameRecordError, match="no rename record"):
        rename_destination("R100\tsrc/a.c\tsrc/b.c\n", OLD)
    with pytest.raises(RenameRecordError, match="no rename record"):
        rename_destination("", OLD)


def test_rename_destination_refuses_two_matches():
    with pytest.raises(RenameRecordError, match="2 rename record"):
        rename_destination(f"R100\t{OLD}\t{NEW}\nC090\t{OLD}\tsrc/ovl/st13/copy.c\n", OLD)


def _repo(tmp_path):
    """A scratch repository: `src/a.c` and `src/keep.c`, then `src/a.c` renamed to `src/b.c`. Returns (repo, first commit)."""
    repo = tmp_path / "repo"
    (repo / "src").mkdir(parents=True)
    git = lambda *a: subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=repo, check=True,
                                    capture_output=True, text=True).stdout.strip()
    git("init", "-q")
    (repo / "src" / "a.c").write_text("int a(void) { return 1; }\n" * 20)
    (repo / "src" / "keep.c").write_text("int keep;\n")
    git("add", "-A")
    git("commit", "-qm", "one")
    first = git("rev-parse", "HEAD")
    git("mv", "src/a.c", "src/b.c")
    git("commit", "-qm", "two")
    return repo, first


def test_path_now_follows_one_real_rename(tmp_path):
    repo, first = _repo(tmp_path)
    assert path_now("src/a.c", first, root=repo) == "src/b.c"
    assert path_now("src/keep.c", first, root=repo) == "src/keep.c"


def test_path_now_refuses_a_path_with_no_rename(tmp_path):
    repo, first = _repo(tmp_path)
    with pytest.raises(RenameRecordError, match="no rename record"):
        path_now("src/gone.c", first, root=repo)


def test_path_now_fails_when_git_fails(tmp_path, monkeypatch):
    repo, _ = _repo(tmp_path)
    with pytest.raises(subprocess.CalledProcessError):        # the diff child: an unknown revision
        path_now("src/a.c", "0" * 40, root=repo)
    plain = tmp_path / "plain"
    plain.mkdir()
    monkeypatch.setenv("GIT_CEILING_DIRECTORIES", str(tmp_path))
    with pytest.raises(subprocess.CalledProcessError):        # the ls-tree child: not a repository
        path_now("src/a.c", "HEAD", root=plain)


@pytest.mark.skipif(subprocess.run(["git", "cat-file", "-e", f"{LANE3_TIP}^{{commit}}"], cwd=ROOT).returncode != 0,
                    reason="lane3's tip is not in this clone")
def test_harden2_row5_every_history_entry_accepts_its_untouched_finding(tmp_path):
    """Carried row 5: the st13 func_8010F4A0 body entry's text no longer equalled the diagnostic emitted at its cited revision
    (`pad1 -> pool_id, but pad1 is kept in a header`), so it accepted nothing. With the bodies untouched at lane3's tip, each of the
    six history entries accepts exactly one finding fakematch emits (st1a's other findings, callee renames and a give-back, are
    under no ruling and stay counted)."""
    clone = tmp_path / "clone"
    subprocess.run(["git", "clone", "-q", "--shared", "--no-checkout", str(ROOT), str(clone)], check=True, capture_output=True)
    listed = pinned_list(tmp_path)
    for path, (func, unit) in HISTORY.items():
        got = history_at(clone, path, func, LANE3_TIP, listed)
        ids = [v for v in got.values() if v]
        assert sorted(ids) == [f"fm-{unit}-watch-revert-body", f"fm-{unit}-watch-revert-rename"], (unit, got)


def test_whole_tree_split_cast_baseline_rejects_new_body(tmp_path):
    """Synthetic inherited cast is visible but skipped; a new cast/body never inherits its waiver."""
    inc = tmp_path / 'include'
    inc.mkdir()
    (inc / 'split.h').write_text('''/* ps1-split macros: T_SET */
#ifdef VERSION_PC
#define T_SET(x) ((x) = 1)
#else
#define T_SET(x) (*(unsigned int *)&(x) = 1)
#endif
''')
    src = tmp_path / 'src/ovl/st05/title_intro_raid_scenes.c'
    src.parent.mkdir(parents=True)
    text = '''#include "split.h"
typedef unsigned char u8;
typedef struct { int v; } MATRIX;
void g(void *);
/* FAKEMATCH(ps1-split): synthetic split baseline control */
void f(void *rec) {
    int value;
    T_SET(value);
    g((MATRIX *)((u8 *)rec + 0x18));
}
'''
    src.write_text(text)
    registry = tmp_path / 'src/pc/functest/main.c'
    registry.parent.mkdir(parents=True)
    registry.write_text('} tests[] = {\n {"st05_f", t},\n')
    git(tmp_path, 'init', '-q')
    git(tmp_path, 'add', '.')
    git(tmp_path, 'commit', '-qm', 'synthetic inherited cast')
    base = git(tmp_path, 'rev-parse', 'HEAD')
    old = lint_accepted._entry('fakematch', 'fakematch history', 'src/ovl/st05/title_intro_raid_scenes.c', 'f',
                               'synthetic retained history', base, text, commits=[base])
    directory = tmp_path / 'config/lint_baseline'
    directory.mkdir(parents=True)
    history = lint_accepted.baseline_files([old])['fakematch.ovl.st05.yaml']
    (directory / 'fakematch.ovl.st05.yaml').write_text(history)
    command = [sys.executable, str(ROOT / 'tools/lint_accepted.py'), '--baseline', base,
               '--tool', 'fakematch', '--split-casts']
    r = subprocess.run([*command, '--write'], cwd=tmp_path, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    assert (directory / 'fakematch.ovl.st05.yaml').read_text() == history
    split_path = directory / 'fakematch.ovl.st05.split.yaml'
    assert split_path.is_file()
    # The actual cast is solely in the split census, never in plain history output.
    plain = [sys.executable, str(ROOT / 'tools/lint_accepted.py'), '--baseline', base,
             '--tool', 'fakematch', '--write']
    split_text = split_path.read_text()
    r = subprocess.run(plain, cwd=tmp_path, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    assert split_path.read_text() == split_text
    for path in directory.glob('fakematch.*.yaml'):
        if not path.name.endswith('.split.yaml'):
            assert '"ps1-split"' not in path.read_text()
    r = subprocess.run([*command, '--check'], cwd=tmp_path, capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr

    def check(*args):
        return subprocess.run([sys.executable, str(FAKEMATCH), '--check', *args, 'src'], cwd=tmp_path,
                              capture_output=True, text=True)

    r = check()
    assert r.returncode == 0 and 'BASELINE (bl-fakematch-' in r.stdout, r.stdout + r.stderr
    assert '1 baseline finding(s) skipped' in r.stderr
    # Same shape in a changed body and an additional site are both findings, even before committing.
    src.write_text(text.replace('0x18', '0x20'))
    r = check()
    assert r.returncode == 1 and 'BASELINE (' not in r.stdout, r.stdout + r.stderr
    src.write_text(text.replace('    g(', '    g((MATRIX *)((u8 *)rec + 0x20));\n    g('))
    r = check()
    assert r.returncode == 1 and 'BASELINE (' not in r.stdout, r.stdout + r.stderr
    git(tmp_path, 'commit', '-qam', 'new cast')
    src.write_text(text)
    git(tmp_path, 'commit', '-qam', 'restore does not erase history')
    r = check()
    assert r.returncode == 1 and 'BASELINE (' not in r.stdout, r.stdout + r.stderr
    r = check('--range', base)
    assert r.returncode == 1 and 'BASELINE (' not in r.stdout, r.stdout + r.stderr


def test_history_regeneration_preserves_split_census(tmp_path):
    """Plain regeneration at a later revision must neither delete nor rebase the split census."""
    src = tmp_path / "src/ovl/st05/title_intro_raid_scenes.c"
    src.parent.mkdir(parents=True)
    text = "/* FAKEMATCH(ps1-split): synthetic census */\nvoid f(void) {}\n"
    src.write_text(text)
    git(tmp_path, "init", "-q")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "synthetic base")
    base = git(tmp_path, "rev-parse", "HEAD")
    entry = lint_accepted._entry("fakematch", "ps1-split", "src/ovl/st05/title_intro_raid_scenes.c", "f",
                                 "synthetic retained split", base, text)
    directory = tmp_path / "config/lint_baseline"
    directory.mkdir(parents=True)
    split = lint_accepted.baseline_files([entry])["fakematch.ovl.st05.split.yaml"]
    target = directory / "fakematch.ovl.st05.split.yaml"
    target.write_text(split)
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "retain older split census")
    command = [sys.executable, str(ROOT / "tools/lint_accepted.py"), "--baseline", "HEAD",
               "--tool", "fakematch"]
    for mode in ("--write", "--check"):
        r = subprocess.run([*command, mode], cwd=tmp_path, capture_output=True, text=True)
        assert r.returncode == 0, r.stdout + r.stderr
        assert target.read_text() == split
    assert "reported on master" not in split
    assert "A range or whole-tree check" in split


# --- m7-lintsweep1 r1 (namerekey1 review P3 (2)): the generated baseline header names the revision, not a branch ---------------------
def _baseline_entry(tool, rule, base, path="src/ovl/st05/title_intro_raid_scenes.c"):
    return {"kind": "baseline", "tool": tool, "rule": rule, "file": path, "function": "f", "text": "synthetic",
            "body_sha256": "0" * 64, "base": base, "ruling": lint_accepted.BASELINE_RULING,
            **({"commits": base} if tool == "fakematch" else {})}


@pytest.mark.parametrize("tool, rule, name", [
    ("extentlint", "LINT", "extentlint.ovl.st05.yaml"),
    ("devicelint", "D7 early-address", "devicelint.ovl.st05.yaml"),
    ("fakematch", "fakematch history", "fakematch.ovl.st05.yaml"),
    ("fakematch", "ps1-split", "fakematch.ovl.st05.split.yaml"),
])
def test_baseline_header_names_the_revision_not_master(tool, rule, name):
    """Every header form (plain, split) says `reported at <full sha>` and regenerates with that sha; no branch name (a lane merge
    commit is not on master)."""
    sha = "a" * 40
    header = lint_accepted.baseline_files([_baseline_entry(tool, rule, sha)])[name].split("\n- id:")[0]
    assert f"reported at {sha} " in header
    assert f"--baseline {sha} " in header
    assert "master" not in header


def test_baseline_header_follows_the_entry_base():
    """Identity: the header's revision is the entries' own base; changing only that base changes the header (no fixed or cached rev)."""
    one = lint_accepted.baseline_files([_baseline_entry("extentlint", "LINT", "a" * 40)])["extentlint.ovl.st05.yaml"]
    two = lint_accepted.baseline_files([_baseline_entry("extentlint", "LINT", "b" * 40)])["extentlint.ovl.st05.yaml"]
    assert "a" * 40 in one and "a" * 40 not in two and "b" * 40 in two


def test_baseline_generate_refuses_a_revision_that_is_no_commit(tmp_path):
    """Fail closed: `--baseline NAME` that resolves to no commit raises (no header, no files), never writes a header with the name."""
    subprocess.run(["git", "init", "-q", str(tmp_path)], check=True)
    with pytest.raises(lint_accepted.LoadError, match="not a commit"):
        lint_accepted.generate(str(tmp_path), "no-such-branch", ["fakematch"])
