"""The lint baseline (user 2026-11-26 "Baseline them"; m7-lintbase1; tools/lint_accepted.py "the baseline", config/lint_baseline/).

Each case builds a small git repository: commit A holds a finding, `lint_accepted.py --baseline A --write` records it, and later
commits are range-checked against A. A rename-only commit skips the baseline finding; a body edit, a new finding and an unproven
rename count."""
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import lint_accepted  # noqa: E402

TOOLS = ROOT / "tools"
# The D7 shape (an address held across a call for one later read): devicelint flags it in every MATCHING function.
BODY = ("    u8 *g = (u8 *)a + 0x348;\n    if (a->f03 == 2) {\n        func_8002F9C4(a);\n        return;\n    }\n"
        "    a->f56 = g[0];\n    func_8002F9C4(a);\n}\n")
SRC = "/* st05 */\nvoid func_8002F9C4(StgRec *a);\n\nvoid func_80101000(StgRec *a) {\n" + BODY
UNIT = "src/ovl/st05/text.c"
SYMS = "config/symbols.us.ovl.st05.txt"


def run(cwd, *args, ok=(0,)):
    r = subprocess.run(list(args), cwd=cwd, capture_output=True, text=True)
    assert r.returncode in ok, r.stdout + r.stderr
    return r


def commit(repo, files, msg):
    for path, text in files.items():
        p = repo / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    run(repo, "git", "add", "-A")
    run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", msg)
    return run(repo, "git", "rev-parse", "HEAD").stdout.strip()


@pytest.fixture
def repo(tmp_path):
    run(tmp_path, "git", "init", "-q")
    (tmp_path / "include").mkdir()
    (tmp_path / "include/common.h").write_text("/* empty */\n")
    base = commit(tmp_path, {UNIT: SRC, SYMS: "func_8002F9C4 = 0x8002F9C4;\n"}, "base")
    return tmp_path, base


def py(repo, tool, *args, ok=(0, 1)):
    return run(repo, sys.executable, str(TOOLS / tool), *args, ok=ok)


def write_baseline(repo, base, *tools):
    r = py(repo, "lint_accepted.py", "--baseline", base, *[a for t in tools for a in ("--tool", t)], "--write", ok=(0,))
    return r


def devicelint(repo, a, b):
    return py(repo, "devicelint.py", "--range", a, b)


def test_the_finding_is_recorded_with_its_key(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    entries = lint_accepted.Baseline(root=str(repo)).entries()
    assert len(entries) == 1, entries
    e = entries[0]
    assert e["kind"] == "baseline" and e["tool"] == "devicelint" and e["rule"] == "D7 early-address"
    assert e["file"] == UNIT and e["function"] == "func_80101000" and e["base"] == base
    assert e["ruling"] == "user 2026-11-26 Baseline them"
    assert "line +" in e["text"], e["text"]          # a line number counted from the definition's first line
    assert (repo / "config/lint_baseline/devicelint.ovl.st05.yaml").is_file()


def test_a_rename_only_commit_skips_the_baseline_finding(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    # a [sym] naming pass: the function's own default name gets a name with its symbol row, and a comment above it
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "/* What it does. */\nvoid Stg_test_hold"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "BASELINE (bl-devicelint-ovl.st05-func_80101000-1): src/ovl/st05/text.c:" in r.stdout
    assert ": Stg_test_hold: [D7 early-address]" in r.stdout
    assert "devicelint --range: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr


def test_a_body_edit_counts_again(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    head = commit(repo, {UNIT: SRC.replace("a->f03 == 2", "a->f03 == 3")}, "edit")     # same finding text, one token changed
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    assert "devicelint --range: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr


def test_a_rename_plus_a_body_edit_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold").replace("== 2", "== 4"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_an_unproven_rename_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    # the new name has no symbol row at the old spelling's address: no rename proof
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold")}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_callee_moved_to_another_symbol_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    src = SRC.replace("void func_8002F9C4(StgRec *a);", "void func_8002F9C4(StgRec *a);\nvoid func_8002FA00(StgRec *a);")
    head = commit(repo, {UNIT: src.replace("        func_8002F9C4(a);\n        return;", "        func_8002FA00(a);\n        return;")},
                  "[sym] st05: call")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_new_finding_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    head = commit(repo, {UNIT: SRC + "\nvoid func_80101100(StgRec *a) {\n" + BODY}, "add a twin")
    r = devicelint(repo, base, head)
    assert r.returncode == 1, r.stdout + r.stderr
    assert ": func_80101100: [D7 early-address]" in r.stdout and "BASELINE" not in r.stdout
    assert "devicelint --range: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr


def test_a_changed_finding_text_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    f.write_text(f.read_text().replace("early address", "early addresses"))
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_an_unchanged_body_hash_is_required(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    text = f.read_text()
    old = json.loads(next(l for l in text.splitlines() if l.startswith("  body_sha256: ")).split(": ", 1)[1])
    f.write_text(text.replace(old, "0" * 64))
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_the_generator_reproduces_the_files(repo):
    repo, base = repo
    commit(repo, {UNIT: SRC + "\nvoid func_80101100(StgRec *a) {\n" + BODY}, "two findings")
    tip = run(repo, "git", "rev-parse", "HEAD").stdout.strip()
    write_baseline(repo, tip, "devicelint", "extentlint", "fakematch")
    first = {p.name: p.read_text() for p in (repo / "config/lint_baseline").iterdir()}
    assert py(repo, "lint_accepted.py", "--baseline", tip, "--tool", "devicelint", "--check", ok=(0,)).returncode == 0
    write_baseline(repo, tip, "devicelint", "extentlint", "fakematch")
    assert {p.name: p.read_text() for p in (repo / "config/lint_baseline").iterdir()} == first
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    f.write_text(f.read_text().replace("func_80101100-1", "func_80101100-9"))
    r = py(repo, "lint_accepted.py", "--baseline", tip, "--tool", "devicelint", "--check")
    assert r.returncode == 1 and "differs from what" in r.stdout, r.stdout + r.stderr
    # a stale file of the tool is reported too, and --write removes it
    (repo / "config/lint_baseline/devicelint.ovl.st09.yaml").write_text("# stale\n")
    assert "devicelint.ovl.st09.yaml differs" in py(repo, "lint_accepted.py", "--baseline", tip, "--tool", "devicelint",
                                                       "--check").stdout
    write_baseline(repo, tip, "devicelint")
    assert not (repo / "config/lint_baseline/devicelint.ovl.st09.yaml").exists()


@pytest.mark.parametrize("field,value,msg", [
    ("ruling", "orchestrator", "ruling must be"), ("base", "abc", "base is not"), ("kind", "accepted", "kind must be"),
    ("body_sha256", "x", "body_sha256 is not"), ("file", "src/ovl/st06/text.c", "not of this file's scope")])
def test_bad_baseline_entries_are_load_errors(repo, field, value, msg):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    lines = f.read_text().splitlines()
    lines = [f"  {field}: {json.dumps(value)}" if l.startswith(f"  {field}: ") else l for l in lines]
    f.write_text("\n".join(lines) + "\n")
    with pytest.raises(lint_accepted.LoadError, match=msg):
        lint_accepted.Baseline(root=str(repo)).entries()


def test_a_working_tree_matches_only_an_unchanged_body(repo):
    repo, base = repo
    b = lint_accepted.Baseline(root=str(repo))
    text = SRC
    e = {"id": "x", "kind": "baseline", "tool": "formlint", "rule": "PLAIN MATCHES", "file": UNIT, "function": "func_80101000",
         "text": "`g` read twice at line +6: apply it", "body_sha256": lint_accepted.definition_sha(text, "func_80101000"),
         "base": base, "ruling": lint_accepted.BASELINE_RULING}
    b._entries = [e]
    # the same body at HEAD None (a working tree): matched; the line counted from the definition (line 4)
    assert b.match("formlint", "PLAIN MATCHES", UNIT, "func_80101000", "`g` read twice at line 10: apply it", text, None) == "x"
    assert b.skipped == 1
    # renamed: no revision to prove the rename against, no match
    renamed = text.replace("func_80101000", "Stg_test_hold")
    assert b.match("formlint", "PLAIN MATCHES", UNIT, "Stg_test_hold", "`g` read twice at line 10: apply it", renamed, None) is None
    # another rule or text: no match
    assert b.match("formlint", "NEEDED without a comment", UNIT, "func_80101000", "`g` read twice at line 10: apply it", text, None) is None
    assert b.match("formlint", "PLAIN MATCHES", UNIT, "func_80101000", "`g` read twice at line 11: apply it", text, None) is None


def test_the_real_baseline_loads():
    if not (ROOT / "config/lint_baseline").is_dir():
        pytest.skip("no baseline files")
    entries = lint_accepted.Baseline(root=str(ROOT)).entries()
    assert entries and {e["base"] for e in entries} and all(e["ruling"] == lint_accepted.BASELINE_RULING for e in entries)
    assert len({e["base"] for e in entries}) == 1, "one BASE for the whole baseline"
    for p in (ROOT / "config/lint_baseline").iterdir():
        assert p.stat().st_size < 512 * 1024, p


# --- fakematch history and extentlint ------------------------------------------------------------------------------------------------

MARK = "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"
TAIL = "    a->f08 = 5;\n    a->f0c = 7;\n"


def history_repo(tmp_path):
    """A promotion whose body is not the FUNCTIONAL one it replaced: master's history finding (commit P), baselined at P."""
    run(tmp_path, "git", "init", "-q")
    fun = (f"#ifdef NON_MATCHING\nvoid func_80101000(StgRec *a) {{\n    a->f04 = 1;\n{TAIL}}}\n#else\n"
           f"INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n    {"st05_Stg_test_hold", t},\n',
                      SYMS: "func_8002F9C4 = 0x8002F9C4;\n", "include/common.h": "\n"}, "base")
    p = commit(tmp_path, {UNIT: MARK + f"void func_80101000(StgRec *a) {{\n    a->f04 = 2;\n{TAIL}}}\n"}, "promote")
    write_baseline(tmp_path, p, "fakematch")
    return p


def fm(repo, base):
    return py(repo, "fakematch.py", "--check", "--range", base, "src")


def test_a_history_finding_is_skipped_on_an_unchanged_body_and_counts_after_an_edit(tmp_path):
    p = history_repo(tmp_path)
    entries = lint_accepted.Baseline(root=str(tmp_path)).entries()
    assert [e["tool"] for e in entries] == ["fakematch"] and entries[0]["commits"] == p, entries
    head = commit(tmp_path, {UNIT: (tmp_path / UNIT).read_text().replace("    a->f04 = 2;", "    /* why */\n    a->f04 = 2;")},
                  "a comment")
    r = fm(tmp_path, head)
    assert r.returncode == 0 and "BASELINE (bl-fakematch-ovl.st05-func_80101000-1): src/ovl/st05/text.c: func_80101000: " in r.stdout, \
        r.stdout + r.stderr
    assert "fakematch --check: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr
    edit = commit(tmp_path, {UNIT: (tmp_path / UNIT).read_text().replace("a->f0c = 7;", "a->f0c = 8;")}, "an edit")
    r = fm(tmp_path, edit)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_an_extentlint_hit_is_skipped_on_a_rename_only_commit(repo):
    repo, base = repo
    # extentlint flags only changed lines: the rename (a default parameter name and the function's own) touches the hit's line
    src = (SRC.replace("    a->f56 = g[0];", "    a->f56 = *((u8 *)a + 0xEC);").replace("(StgRec *a) {", "(StgRec *arg0) {")
           .replace("a->", "arg0->").replace("(a)", "(arg0)").replace("(u8 *)a ", "(u8 *)arg0 "))
    base = commit(repo, {UNIT: src}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    assert any(e["tool"] == "extentlint" for e in lint_accepted.Baseline(root=str(repo)).entries())
    head = commit(repo, {UNIT: src.replace("void func_80101000", "/* a comment */\nvoid Stg_test_hold").replace("arg0", "rec"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = py(repo, "extentlint.py", "--range", base, head)
    assert r.returncode == 0 and "BASELINE (bl-extentlint-ovl.st05-func_80101000-1): LINT src/ovl/st05/text.c: line " in r.stdout, \
        r.stdout + r.stderr
    assert "extentlint --range: 0 hit(s), 2 baseline finding(s) skipped" in r.stderr   # both byte views of the body
    edit = commit(repo, {UNIT: (repo / UNIT).read_text().replace("== 2", "== 5")}, "edit")
    r = py(repo, "extentlint.py", "--range", base, edit)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
