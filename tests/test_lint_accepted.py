"""tools/lint_accepted.py: the exact accepted-findings list of devicelint and fakematch (m7-linttool1fix2, orchestrator 2026-11-22 11:50)."""
import json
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
D7_SRC = ("void f(StgRec *a) {\n    u8 *g = (u8 *)a + 0x348;\n    if (a->f03 == 2) {\n        func_8002F9C4(a);\n        return;\n    }\n"
          "    a->f56 = g[0];\n    func_8002F9C4(a);\n}\n")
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
    return {"id": "t-d7", "tool": "devicelint", "rule": "D7 early-address", "file": "src/ovl/st05/text.c", "function": func,
            "text": line.split("[D7 early-address] ", 1)[1], "body_sha256": lint_accepted.body_sha256(text, func),
            "review": "review.md", "ruling": "test ruling"}


def test_an_accepted_devicelint_finding_is_printed_and_not_counted(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, D7_SRC)
    assert rc == 0, out + err
    assert out.startswith("ACCEPTED (t-d7): src/ovl/st05/text.c:2: f: [D7 early-address]"), out
    assert "devicelint --tree: 0 finding(s)" in err


def test_one_changed_body_byte_counts_again(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, D7_SRC.replace("a->f03 == 2", "a->f03 == 3"))    # same finding text, one body byte changed
    assert rc == 1 and "ACCEPTED" not in out and ": f: [D7 early-address]" in out, out + err


def test_a_finding_not_in_the_list_counts(tmp_path):
    write_list(tmp_path, [d7_entry(tmp_path, D7_SRC)])
    rc, out, err = tree(tmp_path, D7_SRC + TWIN)       # h: the same text and the same shape, but no entry of its own
    assert rc == 1 and "ACCEPTED (t-d7):" in out and "devicelint --tree: 1 finding(s)" in err, out + err
    assert [l for l in out.splitlines() if not l.startswith("ACCEPTED")][0].split(": ")[1] == "h"


@pytest.mark.parametrize("field,value", [("rule", "D7 other"), ("file", "src/ovl/st06/text.c"), ("function", "g"),
                                         ("text", "pointer `g` ..."), ("tool", "fakematch")])
def test_each_field_must_match(tmp_path, field, value):
    e = d7_entry(tmp_path, D7_SRC)
    e[field] = value
    if field == "tool":
        del e["body_sha256"]
        e.update(commit="0" * 40, rule="fakematch history")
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
    with pytest.raises(lint_accepted.LoadError, match="full 40-digit"):
        lint_accepted.validate([{k: v for k, v in base.items() if k != "body_sha256"} | {"tool": "fakematch", "rule": "fakematch history",
                                                                                         "commit": "abc"}], root=str(tmp_path))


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


def history_repo(tmp_path):
    """A promotion whose body is not the FUNCTIONAL one it replaced: a history finding naming the promotion commit."""
    (tmp_path / "src/ovl/st05").mkdir(parents=True)
    (tmp_path / "src/pc/functest").mkdir(parents=True)
    (tmp_path / "src/pc/functest/main.c").write_text('} tests[] = {\n    {"st05_func_A", t},\n    {"st05_func_B", t},\n')
    src = tmp_path / "src/ovl/st05/text.c"
    fun = lambda n, v: f"#ifdef NON_MATCHING\nvoid func_{n}(StgRec *a) {{\n    a->f04 = {v};\n}}\n#else\nINCLUDE_ASM(\"x\", func_{n});\n#endif\n"
    src.write_text(fun("A", 1) + fun("B", 1))
    git(tmp_path, "init", "-q")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "base")
    body = lambda n: MARK + f"void func_{n}(StgRec *a) {{\n    a->f04 = 2;\n}}\n"
    src.write_text(body("A") + body("B"))
    git(tmp_path, "commit", "-qam", "promote")
    return git(tmp_path, "rev-parse", "HEAD")


def fm(tmp_path):
    r = subprocess.run([sys.executable, str(FAKEMATCH), "--check", "--range", "HEAD~1", "src"], cwd=tmp_path, capture_output=True, text=True)
    return r.returncode, r.stdout, r.stderr


def history_entry(tmp_path, sha, func="func_A"):
    (tmp_path / "config/lint_accepted.yaml").unlink(missing_ok=True)
    _, out, _ = fm(tmp_path)
    line = next(l for l in out.splitlines() if l.startswith(f"src/ovl/st05/text.c: {func}: "))
    return {"id": f"t-{func}", "tool": "fakematch", "rule": "fakematch history", "file": "src/ovl/st05/text.c", "function": func,
            "text": line.split(": ", 1)[1], "commit": sha, "review": "review.md", "ruling": "test ruling"}


def test_an_accepted_history_finding_is_not_counted_and_others_still_count(tmp_path):
    sha = history_repo(tmp_path)
    rc, out, err = fm(tmp_path)
    assert rc == 1 and "fakematch --check: 2 finding(s)" in err and sha[:12] in out, out + err
    write_list(tmp_path, [history_entry(tmp_path, sha)])
    rc, out, err = fm(tmp_path)
    assert "ACCEPTED (t-func_A): src/ovl/st05/text.c: func_A: " in out, out + err
    assert rc == 1 and "fakematch --check: 1 finding(s)" in err and "\nsrc/ovl/st05/text.c: func_B: " in "\n" + out, out + err
    write_list(tmp_path, [history_entry(tmp_path, sha), history_entry(tmp_path, sha, "func_B")])
    assert fm(tmp_path)[0] == 0


def test_a_history_entry_with_another_commit_or_text_counts(tmp_path):
    sha = history_repo(tmp_path)
    base = git(tmp_path, "rev-parse", "HEAD~1")
    for change in ({"commit": base}, {"commit": "1" * 40}, {"text": "func_A: something else " + sha[:12]}):
        write_list(tmp_path, [dict(history_entry(tmp_path, sha), **change)])
        rc, out, err = fm(tmp_path)
        assert rc == 1 and "ACCEPTED" not in out and "2 finding(s)" in err, (change, out + err)


def test_a_history_entry_with_no_reviewer_file_is_a_load_error(tmp_path):
    sha = history_repo(tmp_path)
    write_list(tmp_path, [history_entry(tmp_path, sha)], review=False)
    rc, out, err = fm(tmp_path)
    assert rc == 2 and "no reviewer verdict file" in err, out + err


# --- the real list ------------------------------------------------------------------------------------------------------------------------

def test_the_real_list_parses_and_names_only_the_ruled_findings():
    entries = lint_accepted.parse(LIST.read_text())
    assert len(entries) == 9
    assert sorted(e["function"] for e in entries if e["tool"] == "devicelint") == ["Stg_chase_player_timed"] * 3
    commits = {e["commit"][:10] for e in entries if e["tool"] == "fakematch"}
    assert commits == {"4cfb0e79ac", "e4b8f58934", "6f07728cb5"}
    for e in entries:
        assert e["ruling"] and e["review"].endswith("-review.md")
