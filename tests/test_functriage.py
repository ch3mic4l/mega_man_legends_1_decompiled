"""tools/functriage.py: the FUNCTIONAL census, on a throwaway tree."""
import csv
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import functriage  # noqa: E402

SRC = """#include "common.h"

void func_80100000(void) {
}

#ifdef NON_MATCHING
void func_80100010(StgRec *rec) {
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100010);
#endif

#ifdef NON_MATCHING
void func_80100040(StgRec *rec) {
}
#else
INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100040);
#endif
"""

HARD_OLD = """| st99 | `func_80100010` | 12 lines | codegen, register choice |
| st98 | `func_80100040` | 3 lines | another unit's copy |
"""
HARD_NEW = """| st99 | `func_80100010` | 17 lines, score 85 | the row pointer is held across a call (D7) |
"""


def make_tree(tmp_path, *, legacy=False):
    (tmp_path / "src/ovl/st99").mkdir(parents=True)
    (tmp_path / "src/ovl/st99/text.c").write_text(SRC)
    asm = tmp_path / "asm/us/ovl/st99/nonmatchings/text"
    asm.mkdir(parents=True)
    (asm / "func_80100010.s").write_text("nonmatching func_80100010, 0x30\n")
    (asm / "func_80100040.s").write_text("nonmatching func_80100040, 0x8\n")
    docs = tmp_path / ("docs" if legacy else "docs/hard")
    docs.mkdir(parents=True)
    git = ["git", "-C", str(tmp_path)]
    subprocess.run(git + ["init", "-q"], check=True)
    for name, text, date in (("hard-m7-old.md", HARD_OLD, "2026-11-01T10:00:00"), ("hard-m7-new.md", HARD_NEW, "2026-11-12T10:00:00")):
        (docs / name).write_text(text)
        subprocess.run(git + ["add", str((docs / name).relative_to(tmp_path))], check=True)
        env = {"GIT_COMMITTER_DATE": date, "GIT_AUTHOR_DATE": date, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t",
               "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t", "PATH": "/usr/bin:/bin"}
        subprocess.run(git + ["commit", "-q", "-m", name], check=True, env=env)
    return tmp_path


def test_lists_only_functional_functions(tmp_path):
    root = make_tree(tmp_path)
    names = [f[2] for f in functriage.functional(root)]
    assert names == ["func_80100010", "func_80100040"]


def test_directory_move_keeps_original_retry_dates(tmp_path):
    root = make_tree(tmp_path, legacy=True)
    git = ["git", "-C", str(root)]
    (root / "docs/hard").mkdir()
    for name in ("hard-m7-old.md", "hard-m7-new.md"):
        subprocess.run(git + ["mv", "docs/" + name, "docs/hard/" + name], check=True)
    subprocess.run(git + ["-c", "user.name=t", "-c", "user.email=t@t", "commit", "-qm", "move logs"], check=True)
    row = next(r for r in functriage.census(root, since="2026-11-10") if r["function"] == "func_80100010")
    assert row["newest_row"] == "docs/hard/hard-m7-new.md:1"
    assert row["newest_date"].startswith("2026-11-12")
    assert row["rows_since"] == "1"


def test_row_fields(tmp_path):
    root = make_tree(tmp_path)
    rows = {r["function"]: r for r in functriage.census(root, since="2026-11-10")}
    r = rows["func_80100010"]
    assert r["unit"] == "st99" and r["asm_bytes"] == 0x30
    assert r["newest_row"] == "docs/hard/hard-m7-new.md:1" and r["newest_date"].startswith("2026-11-12")
    assert r["newest_fig"] == "17/s85"
    assert r["blocker_class"] == "refused-form:one-use-pointer(D7)"
    assert r["rows_since"] == "1"
    # the other unit's row is not this function's
    e = rows["func_80100040"]
    assert e["newest_row"] == "" and e["blocker_class"] == "unclassified"


def test_skip_list_and_old_class(tmp_path):
    root = make_tree(tmp_path)
    rows = {r["function"]: r for r in functriage.census(root, skip={"st99:func_80100040"})}
    assert rows["func_80100040"]["blocker_class"] == "never-touch"
    assert rows["func_80100010"]["rows_since"] == ""


def test_classify_and_figure():
    assert functriage.classify("a cast word store at +0x15C (D14)") == "refused-form:word-over-halfwords"
    assert functriage.classify("a do { } while (0) reload") == "refused-form:do-while0"
    assert functriage.classify("measured -fno-gcse, D1 amendment") == "setting"
    assert functriage.classify("3 differing lines") == "codegen"
    assert functriage.classify("read only") == ""
    assert functriage.figure("24 differing lines, score 960") == "24/s960"


def test_strip_one_promotes_one_function():
    out = functriage.strip_one(SRC, "func_80100010")
    assert "INCLUDE_ASM(\"asm/us/ovl/st99/nonmatchings/text\", func_80100010)" not in out
    assert "rec->f08++;" in out
    assert "INCLUDE_ASM(\"asm/us/ovl/st99/nonmatchings/text\", func_80100040)" in out
    assert out.count("#ifdef NON_MATCHING") == 1


NESTED = """#include "common.h"

#ifdef NON_MATCHING
void func_80100010(StgRec *rec) {
#ifdef VERSION_PC
    PC_HOOK(stage_entry_register, rec);
#else
    func_8002F9C4(rec, 0, 0);
#endif
    rec->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100010);
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/ovl/st99/nonmatchings/text", func_80100040);
#else
void func_80100040(StgRec *rec) {
#if 1
    rec->f09 = 0;
#endif
}
#endif
"""


def test_strip_one_nested_conditional():
    """The st02 Stg_init_sequence_actor_cd case: the wrapper's #else is found at its own depth, not the nested VERSION_PC one's."""
    out = functriage.strip_one(NESTED, "func_80100010")
    assert "func_80100010);" not in out and not functriage.wrapper_left(out, "func_80100010")
    assert "PC_HOOK(stage_entry_register, rec);" in out and "func_8002F9C4(rec, 0, 0);" in out and "rec->f08++;" in out
    assert out.count("#ifdef VERSION_PC") == 1 and out.count("#ifdef NON_MATCHING") == 0
    assert out.count("#endif") == NESTED.count("#endif") - 1
    out = functriage.strip_one(NESTED, "func_80100040")          # the #ifndef form, with a nested #if in the C arm
    assert not functriage.wrapper_left(out, "func_80100040") and "rec->f09 = 0;" in out and "#if 1" in out
    assert "#ifndef NON_MATCHING" not in out and "func_80100010);" in out


def test_inplace_wrapper_left_is_an_error_before_building(tmp_path):
    root = make_tree(tmp_path)
    path = root / "src/ovl/st99/text.c"
    odd = SRC.replace("#else\nINCLUDE_ASM(\"asm/us/ovl/st99/nonmatchings/text\", func_80100010);",
                      "#elif 0\n#else\nINCLUDE_ASM(\"asm/us/ovl/st99/nonmatchings/text\", func_80100010);")
    path.write_text(odd)
    run = FakeRun(path, "diff: func_80100010 (st99/text): MATCH")
    assert functriage.measure_inplace(root, "src/ovl/st99/text.c", "func_80100010", run) == "error (wrapper not removed)"
    assert run.calls == [] and path.read_text() == odd


@pytest.mark.parametrize(("result", "figure"), [
    ("MATCH", "MATCH"),
    ("4 differing lines (score 50)", "4 lines"),
    ("no differing line, size 44 vs 48 bytes (score 0)", "no differing line, size 44 vs 48 bytes"),
])
def test_inplace_by_name_verdict_and_summary(tmp_path, monkeypatch, capsys, result, figure):
    root = make_tree(tmp_path)
    path = root / "src/ovl/st99/text.c"
    note = "diff: note: build/us/st99.elf is unreadable: symbols are compared by name, not by address"
    run = FakeRun(path, f"diff: func_80100010 (st99/text) (by name): {result}", diff_err=note + "\n")
    real = functriage.census
    monkeypatch.setattr(functriage, "census", lambda *a, **k: real(*a, **k, run=run))
    out = tmp_path / "fallback.tsv"
    assert functriage.main(["--root", str(root), "--inplace", "--only", "func_80100010", "--out", str(out)]) == 0
    with out.open() as tsv:
        rows = list(csv.DictReader(tsv, delimiter="\t"))
    assert [row["inplace"] for row in rows] == [f"by-name {figure} ({note})"]
    assert "in place 0 MATCH, 1 not (1 of them by name only)" in capsys.readouterr().out


def test_linked_match_and_missing_fallback_note():
    assert functriage.verdict("diff: func_80100010 (st99/text): MATCH") == "MATCH"
    fallback = "diff: func_80100010 (st99/text) (nonmatching, by name): MATCH"
    assert functriage.verdict(fallback) == "by-name MATCH (no usable linked ELF or original symbols)"


def test_inplace_failed_restoration_build_is_reported(tmp_path, monkeypatch, capsys):
    root = make_tree(tmp_path)
    path = root / "src/ovl/st99/text.c"
    run = FakeRun(path, "diff: x: MATCH", restore_rc=1)
    try:
        functriage.census(root, do_inplace=True, run=run)
        raise AssertionError("no RestoreBuildFailed")
    except functriage.RestoreBuildFailed as e:
        assert sorted(r["inplace"] for r in e.rows) == ["MATCH", "MATCH"]       # the measurements themselves succeeded
        assert "exited 1" in str(e) and "undefined reference" in str(e)
    assert path.read_text() == SRC
    real = functriage.census
    monkeypatch.setattr(functriage, "census", lambda *a, **k: real(*a, **dict(k, run=run)))
    out = tmp_path / "t.tsv"
    assert functriage.main(["--root", str(root), "--inplace", "--out", str(out)]) == 1
    err = capsys.readouterr().err
    assert "FAIL: restoration build" in err and "undefined reference" in err and out.exists()


def test_main_writes_tsv(tmp_path, capsys):
    root = make_tree(tmp_path)
    out = tmp_path / "t.tsv"
    assert functriage.main(["--root", str(root), "--out", str(out)]) == 0
    lines = out.read_text().splitlines()
    assert lines[0].startswith("unit\tfile\tfunction\tasm_bytes") and len(lines) == 3
    assert "2 FUNCTIONAL" in capsys.readouterr().out
    assert functriage.main(["--root", str(tmp_path / "nowhere")]) == 2


MAIN_SRC = """#include "common.h"

INCLUDE_ASM("asm/us/main/nonmatchings/game", func_80020000);

s32 func_80020100(s32 *p) {
    return p[2];
}
"""


def test_main_sibling_needs_plain_c(tmp_path):
    """families.py tags every main/LOGO member MAIN: an ASM-only one is no MATCHING sibling, a plain C one is."""
    import json
    root = make_tree(tmp_path)
    (root / "src/main").mkdir(parents=True)
    (root / "src/main/game.c").write_text(MAIN_SRC)
    fams = [
        {"members": [{"unit": "st99", "name": "func_80100010", "state": "FUNCTIONAL"},
                     {"unit": "main", "name": "func_80020000", "state": "MAIN"}]},
        {"members": [{"unit": "st99", "name": "func_80100040", "state": "FUNCTIONAL"},
                     {"unit": "main", "name": "func_80020000", "state": "MAIN"},
                     {"unit": "main", "name": "func_80020100", "state": "MAIN"}]},
    ]
    fp = root / "fams.json"
    fp.write_text(json.dumps(fams))
    rows = {r["function"]: r for r in functriage.census(root, fam_path=str(fp))}
    assert rows["func_80100010"]["family"] == "x2" and rows["func_80100010"]["matching_sibling"] == ""
    assert rows["func_80100040"]["matching_sibling"] == "main:func_80020100"


def test_subject_rows_only(tmp_path):
    """A row about another function that mentions this one (a twin) is no retry of it: rows_since, retries_since, newest_row."""
    root = make_tree(tmp_path)
    twin = "- st99 `func_80100099`: 4 lines, the twin of `func_80100010` (the same loop)\n"
    (root / "docs/hard/hard-m7-twin.md").write_text(twin)
    git = ["git", "-C", str(root)]
    env = {"GIT_COMMITTER_DATE": "2026-11-14T10:00:00", "GIT_AUTHOR_DATE": "2026-11-14T10:00:00", "GIT_AUTHOR_NAME": "t",
           "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t", "PATH": "/usr/bin:/bin"}
    subprocess.run(git + ["add", "docs/hard/hard-m7-twin.md"], check=True)
    subprocess.run(git + ["commit", "-q", "-m", "twin"], check=True, env=env)
    r = {r["function"]: r for r in functriage.census(root, since="2026-11-10")}["func_80100010"]
    assert r["newest_row"] == "docs/hard/hard-m7-new.md:1"
    assert r["rows_since"] == "1"
    assert r["retries_since"] == "docs/hard/hard-m7-new.md:1@11-12(17/s85)"
    assert functriage.is_subject(twin, twin.index("func_80100010"), set()) is False
    assert functriage.is_subject("| `Cd_x` | then `func_80100010`", 12, {"Cd_x"}) is False


def _commit_doc(root, name, text, date="2026-11-14T10:00:00"):
    (root / "docs/hard" / name).write_text(text)
    git = ["git", "-C", str(root)]
    env = {"GIT_COMMITTER_DATE": date, "GIT_AUTHOR_DATE": date, "GIT_AUTHOR_NAME": "t", "GIT_AUTHOR_EMAIL": "t@t",
           "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t", "PATH": "/usr/bin:/bin"}
    subprocess.run(git + ["add", "docs/hard/" + name], check=True)
    subprocess.run(git + ["commit", "-q", "-m", name], check=True, env=env)


def test_several_subjects_in_one_row(tmp_path):
    """docs/hard/hard-m7-cgen1c.md:18's form: one table row names two functions in its subject cell; each gets the retry."""
    root = make_tree(tmp_path)
    row = ("| Function | Before | After | Forms tried |\n|---|---|---|---|\n"
           "| st99 `func_80100040` (`text.c`), st99 `func_80100010` (`text.c`) | 100 lines, score 4221 each | unchanged |"
           " a typed view |\n")
    _commit_doc(root, "hard-m7-pair.md", row)
    rows = {r["function"]: r for r in functriage.census(root, since="2026-11-10")}
    for f in ("func_80100010", "func_80100040"):
        assert "docs/hard/hard-m7-pair.md:3@11-14(100/s4221)" in rows[f]["retries_since"], rows[f]
    assert rows["func_80100040"]["rows_since"] == "1"


def test_off_list_mention_is_no_retry(tmp_path):
    """docs/hard/hard-m7-retry33c.md:7 and :39's form: a sentence (or a table cell) that takes the function off the list is no retry."""
    root = make_tree(tmp_path)
    _commit_doc(root, "hard-m7-off.md",
                "Measured below. `func_80100040` is not counted: m7-retry33a already asks about it, so it is off this list.\n"
                "Off this list: st99 `func_80100040` (byte-identical through a word view).\n"
                "r1 left st99 `func_80100040` alone because lane4 changes its file.\n")
    r = {r["function"]: r for r in functriage.census(root, since="2026-11-10")}["func_80100040"]
    assert r["rows_since"] == "0" and r["retries_since"] == ""
    assert functriage.is_subject("| `func_80100040` | skipped: off this list |", 3, set(), None) is False
    assert functriage.is_subject("| `func_80100040` | the skipped flag copies | 3 lines |", 3, set(), None) is True
    assert functriage.is_subject("| `func_80100040` (skipped) | 3 |", 3, set(), None) is False


def test_table_result_columns_give_the_figure(tmp_path):
    """docs/hard/hard-m7-retry29a.md:30's form: the figure is the labelled `before` cell, kept as text when it is no "N lines"."""
    root = make_tree(tmp_path)
    _commit_doc(root, "hard-m7-tab.md",
                "| function | unit | before | after | form tried | why it misses |\n|---|---|---|---|---|---|\n"
                "| `func_80100040` | st99/text | 2 (105), 24/20 B | 2 (105) | `for (;;)` with break | the delay slot |\n")
    r = {r["function"]: r for r in functriage.census(root, since="2026-11-10")}["func_80100040"]
    assert r["retries_since"] == "docs/hard/hard-m7-tab.md:3@11-14(2 (105), 24/20 B)"
    assert r["newest_fig"] == "2 (105), 24/20 B"
    hdr = ["Function", "Lines / score", "Bytes"]
    assert functriage.figure("| `func_80100040` | 12 / 340 | 20/24 |", hdr) == "12 / 340"
    assert functriage.figure("| `func_80100040` | 17 lines, score 85 | x |", hdr) == "17/s85"


class FakeRun:
    """Stands in for subprocess.run in --inplace: records each command and the C file as the build saw it."""

    def __init__(self, path, diff_line, build_rc=0, restore_rc=0, diff_err=""):
        self.path, self.diff_line, self.build_rc, self.calls, self.seen = path, diff_line, build_rc, [], []
        self.restore_rc, self.diff_err = restore_rc, diff_err

    def __call__(self, cmd, **kw):
        self.calls.append(cmd)
        if "ninja" in cmd and "-k" in cmd:
            self.seen.append(self.path.read_text())
            return subprocess.CompletedProcess(cmd, self.build_rc, "", "")
        if "ninja" in cmd:
            return subprocess.CompletedProcess(cmd, self.restore_rc, "", "FAILED: build/us/st99.elf\nld: undefined reference" if self.restore_rc else "")
        return subprocess.CompletedProcess(cmd, 0, self.diff_line + "\n", self.diff_err)


def test_inplace_unwraps_measures_and_restores(tmp_path):
    root = make_tree(tmp_path)
    path = root / "src/ovl/st99/text.c"
    run = FakeRun(path, "diff: func_80100010 (st99/text): 3 differing lines (score 40)")
    assert functriage.measure_inplace(root, "src/ovl/st99/text.c", "func_80100010", run) == "3 lines"
    assert "func_80100010);" not in run.seen[0] and "func_80100040);" in run.seen[0]
    assert run.calls[1][-1] == "func_80100010" and "--nonmatching" not in run.calls[1]
    assert path.read_text() == SRC
    run = FakeRun(path, "diff: func_80100010 (st99/text): MATCH", build_rc=1)
    assert functriage.measure_inplace(root, "src/ovl/st99/text.c", "func_80100010", run) == "MATCH (build failed)"
    assert path.read_text() == SRC


def test_inplace_restores_on_error_and_rebuilds_once(tmp_path):
    root = make_tree(tmp_path)
    path = root / "src/ovl/st99/text.c"

    def boom(cmd, **kw):
        raise subprocess.TimeoutExpired(cmd, 1)
    try:
        functriage.measure_inplace(root, "src/ovl/st99/text.c", "func_80100010", boom)
    except subprocess.TimeoutExpired:
        pass
    assert path.read_text() == SRC
    run = FakeRun(path, "diff: x: MATCH")
    rows = functriage.census(root, do_inplace=True, run=run)
    assert sorted(r["inplace"] for r in rows) == ["MATCH", "MATCH"]
    assert [c for c in run.calls if "ninja" in c and "-k" not in c] == [["nice", "ninja", "-j16"]]
    assert path.read_text() == SRC


def test_fm8_r4_lifted_measures_the_block(tmp_path, monkeypatch):
    """TAIL-Q2 (user 2026-12-15) lifted FM8-R R4: the nine game_80017618 functions are measured like any other."""
    names = ['Stack_switch_high', 'Stack_restore_high', 'Memory_copy_blocks16', 'func_800176DC', 'Cd_flush_marked_image_pages',
             'Memory_range_zero', 'Memory_range_clear', 'Memory_range_is_clear', 'Memory_clear_mask_bits']
    monkeypatch.setattr(functriage, 'functional', lambda root: [
        ('src/main/game_80017618.c', 'unused', name, '') for name in names])
    monkeypatch.setattr(functriage, 'func_names', lambda root: set())
    monkeypatch.setattr(functriage, 'hard_rows', lambda root: [])
    monkeypatch.setattr(functriage, 'asm_size', lambda *a: 0)
    measured = []
    def measure(root, file, func, *rest):
        measured.append(func)
        return ('diff: x: 2 lines', '')
    monkeypatch.setattr(functriage, 'measure', measure)
    rows = functriage.census(tmp_path, do_measure=True)
    assert sorted(measured) == sorted(names) and len(rows) == 9
    assert all(r['blocker_class'] != 'never-touch' and r['measured'] == 'diff: x: 2 lines' for r in rows)
    assert not functriage.HAND_ASM
    assert not any(functriage.permanent_assembly('main', name) for name in names)
