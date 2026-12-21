"""tools/protectlint.py and reportlint [X3] (m7-retrotool23 r1, retro 2026-12-06 #3) on a synthetic git repo."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import protectlint  # noqa: E402
import reportlint  # noqa: E402

BASE_C = """\
/* Steps the thing. */
void Thing_step(Rec *rec) {
    u8 *ramp = (u8 *)rec + 0x64; /* PS1-layout */
    /* NEEDED: signed byte comparison; removing the cast differs by 2 lines (272 B). */
    if ((s8)ramp[2] >= 0x10) {
        ramp[2] = 0x10; /* PS1-layout */
    }
    rec->f44 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);
    rec->f10 = 1;
    rec->f12 = 2;
}

/* Keep the permuter's spellings, including the direct casts at the other accesses. */
void Thing_turn(Rec *obj) {
    *(u16 *)((u8 *)obj + 0x4FE) = obj->f56; /* PS1-layout */
    obj->f09 = 5;
}

void Thing_free(Rec *obj) {
    *(u16 *)((u8 *)obj + 0x10) = 0; /* PS1-layout */
}
"""


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, check=True, capture_output=True, text=True).stdout.strip()


def commit(repo, text, msg, path="src/ovl/x/thing.c"):
    p = repo / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)
    git(repo, "add", "-A")
    git(repo, "commit", "-qm", msg)
    return git(repo, "rev-parse", "HEAD")


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "main")
    git(r, "config", "user.email", "t@example.invalid")
    git(r, "config", "user.name", "t")
    git(r, "config", "core.hooksPath", "/dev/null")
    (r / "config").mkdir()
    shutil.copy(ROOT / protectlint.CONFIG, r / protectlint.CONFIG)
    base = commit(r, BASE_C, "base")
    return r, base


def run(repo, base, **kw):
    found, merged, _stats = protectlint.range_findings(base, "HEAD", cwd=repo, **kw)
    return [(f["line"], f["patterns"]) for f in found], merged


def test_protected_set():
    prot = protectlint.protected_lines(BASE_C, protectlint.load_patterns((ROOT / protectlint.CONFIG).read_text()))
    assert prot[4] == ["differs-by", "needed"] and prot[5] == ["differs-by", "needed"]   # the warning and the line below it
    assert 6 not in prot and 9 not in prot                                              # untouched neighbours
    assert prot[8] == ["Player_work_pos"]
    assert all(prot.get(k) == ["direct-casts"] for k in range(13, 18))                  # the leading comment and the whole function
    assert 20 not in prot and 21 not in prot


def test_changed_needed_line_is_a_finding(repo):
    r, base = repo
    sha = commit(r, BASE_C.replace("if ((s8)ramp[2] >= 0x10) {", "if (sub->f2 >= 0x10) {"), "[st00] type the ramp")
    found, _ = run(r, base)
    assert found == [(5, ["differs-by", "needed"])]
    rec = protectlint.range_findings(base, "HEAD", cwd=r)[0][0]
    assert rec["commit"] == sha and "type the ramp" in protectlint.fmt(rec)


def test_removed_warning_is_a_finding(repo):
    r, base = repo
    commit(r, BASE_C.replace("    /* NEEDED: signed byte comparison; removing the cast differs by 2 lines (272 B). */\n", ""), "drop")
    assert [x[0] for x in run(r, base)[0]] == [4]


def test_untouched_protected_lines_are_clean(repo):
    r, base = repo
    commit(r, BASE_C.replace("rec->f10 = 1;", "rec->state = 1;").replace(
        "*(u16 *)((u8 *)obj + 0x10) = 0; /* PS1-layout */", "obj->f10 = 0;"), "[st00] type the free site")
    commit(r, (r / "src/ovl/x/thing.c").read_text().replace("rec->f12 = 2;", "rec->f12 = 2;\n    rec->f14 = 3;"), "add a line")
    assert run(r, base)[0] == []


def test_d_800b51c4_change_is_a_finding(repo):
    r, base = repo
    commit(r, BASE_C.replace("(SVECTOR *)Player_work_pos", "&Player_work.pos"), "[st1d] type the player position")
    assert run(r, base)[0] == [(8, ["Player_work_pos"])]


def test_allow_escape_is_clean(repo, tmp_path):
    r, base = repo
    commit(r, BASE_C.replace("(SVECTOR *)Player_work_pos", "&Player_work.pos"), "[st1d] type the player position")
    brief = "# Task m7-de2acc1\nProtect-allow: Player_work_pos\n"
    assert protectlint.brief_allows(brief) == {"Player_work_pos"}
    assert run(r, base, allow=protectlint.brief_allows(brief))[0] == []
    bf = tmp_path / "brief.md"
    bf.write_text(brief)
    assert protectlint.main(["--range", f"{base}..HEAD", "--brief", str(bf), "--tree", str(r)]) == 0
    assert protectlint.main(["--range", f"{base}..HEAD", "--tree", str(r)]) == 1
    assert protectlint.main(["--range", base, "--allow", "nosuch", "--tree", str(r)]) == 2


def test_function_scope_note_protects_the_body(repo):
    r, base = repo
    commit(r, BASE_C.replace("*(u16 *)((u8 *)obj + 0x4FE) = obj->f56; /* PS1-layout */", "obj->sub.f4FE = obj->f56;"), "type")
    assert run(r, base)[0] == [(15, ["direct-casts"])]


def test_moved_unchanged_line_is_clean(repo):
    r, base = repo
    # the Player_work_pos statement moves below the two stores, unchanged; a line above it shifts everything by one
    moved = BASE_C.replace(
        "    rec->f44 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);\n    rec->f10 = 1;\n    rec->f12 = 2;\n",
        "    rec->f10 = 1;\n    rec->f12 = 2;\n    rec->f44 = Bearing_step_yaw((SVECTOR *)&rec->pos, (SVECTOR *)Player_work_pos, rec->f56, 0x80);\n")
    commit(r, "/* new header line */\n" + moved, "reorder")
    assert run(r, base)[0] == []
    # followed to its new place: a later change there is still found, at its BASE line number
    commit(r, (r / "src/ovl/x/thing.c").read_text().replace("(SVECTOR *)Player_work_pos", "&Player_work.pos"), "type later")
    assert run(r, base)[0] == [(8, ["Player_work_pos"])]


def test_merge_carried_change_is_not_counted(repo):
    r, base = repo
    git(r, "checkout", "-qb", "side")
    commit(r, BASE_C.replace("(SVECTOR *)Player_work_pos", "&Player_work.pos"), "other lane")
    git(r, "checkout", "-q", "main")
    commit(r, BASE_C, "noop", path="src/ovl/x/other.c")
    git(r, "merge", "-q", "--no-edit", "side")
    found, merged = run(r, base)
    assert found == [] and [m["line"] for m in merged] == [8]


def test_reportlint_x3(repo, tmp_path):
    r, base = repo
    tip = commit(r, BASE_C.replace("if ((s8)ramp[2] >= 0x10) {", "if (sub->f2 >= 0x10) {"), "[st00] m7-x1 r1: type the ramp")
    brief = "Checks: `tools/protectlint.py --range BASE TIP --brief BRIEF`\n"
    found, notes = reportlint.protected_lines(str(r), base, tip, 1, brief)
    assert [f[0] for f in found] == ["X3"] and "thing.c:5 (BASE)" in found[0][2] and notes == []
    assert reportlint.protected_lines(str(r), base, tip, 1, "Checks: `make check`\n") == ([], [])   # not named: not run
    assert reportlint.protected_lines(str(r), base, tip, 1, brief + "Protect-allow: needed, differs-by\n")[0] == []
    assert reportlint.protected_lines(str(r), "nosuchrev", tip, 1, brief)[1][0][0] == "X3"           # an error is a note


def test_parse_diff_edge_lines():
    diff = ("diff --git a/src/a.c b/src/a.c\nindex 1..2 100644\n--- a/src/a.c\n+++ b/src/a.c\n@@ -3 +3,2 @@\n"
            "--- x\n+++ y\n+\n\\ No newline at end of file\n\n")
    assert protectlint.parse_diff(diff) == {"src/a.c": [(3, 1, 3, 2, ["-- x"], ["++ y", ""])]}


# m7-retrotool23fix1: a multiline warning whose closing delimiter stands on its own line (and an empty interior line) still
# protects the statement or function after it (the NEEDED block of st11 npcs_and_shooters.c:537-539 is written this way).
SPLIT_C = """\
void Thing_rise(Rec *r) {
    u32 limit;

    /* NEEDED (formlint plain variants): cast (s16) removed: 2 differing lines, size 120 -> 112 B.

     */
    limit = (s16) Record_height_probe((u8 *)r) - 0x7D0;
    r->f46 -= 0x10;
}

/* Keep the direct casts at the other accesses.
 */
void Thing_spin(Rec *obj) {
    *(u16 *)((u8 *)obj + 0x4FE) = obj->f56; /* PS1-layout */
    obj->f09 = 5;
}

void Thing_rest(Rec *obj) {
    obj->f09 = 0;
}
"""


@pytest.fixture
def split_repo(tmp_path):
    r = tmp_path / "split"
    r.mkdir()
    git(r, "init", "-q", "-b", "main")
    git(r, "config", "user.email", "t@example.invalid")
    git(r, "config", "user.name", "t")
    git(r, "config", "core.hooksPath", "/dev/null")
    (r / "config").mkdir()
    shutil.copy(ROOT / protectlint.CONFIG, r / protectlint.CONFIG)
    return r, commit(r, SPLIT_C, "base")


def test_split_delimiter_protected_set():
    prot = protectlint.protected_lines(SPLIT_C, protectlint.load_patterns((ROOT / protectlint.CONFIG).read_text()))
    assert all(prot.get(k) == ["needed"] for k in (4, 5, 6, 7))        # warning, empty interior line, lone `*/`, the statement
    assert 8 not in prot
    assert all(prot.get(k) == ["direct-casts"] for k in range(11, 17))  # comment, lone `*/`, the whole function
    assert not any(k in prot for k in range(18, 21))


def test_split_delimiter_changed_statement_is_a_finding(split_repo):
    r, base = split_repo
    commit(r, SPLIT_C.replace("limit = (s16) Record_height_probe((u8 *)r) - 0x7D0;", "limit = Record_height_probe((u8 *)r) - 0x7D0;"), "type")
    assert run(r, base)[0] == [(7, ["needed"])]


def test_split_delimiter_untouched_statement_is_clean(split_repo):
    r, base = split_repo
    commit(r, SPLIT_C.replace("r->f46 -= 0x10;", "r->speed -= 0x10;").replace("obj->f09 = 0;", "obj->state = 0;"), "type")
    assert run(r, base)[0] == []


def test_split_delimiter_function_scope(split_repo):
    r, base = split_repo
    commit(r, SPLIT_C.replace("*(u16 *)((u8 *)obj + 0x4FE) = obj->f56; /* PS1-layout */", "obj->sub.f4FE = obj->f56;"), "type")
    assert run(r, base)[0] == [(14, ["direct-casts"])]
