"""m7-lintrename1: the range lints (devicelint, extentlint, fakematch --check --range) carry a finding their comparison base already
had across steps the shared rename proof accepts (tools/lint_accepted.py, RangeBase), and only those.

Each case builds a small git repository with no baseline files at all: commit BASE holds a finding, later commits are range-checked
against BASE. A pure rename ([sym], scoped symbol row) or a comment-only edit keeps the base's finding inherited; a body edit, an
unproven rename, a new function and another text count. The unit cases cover the contract matrix: identity (the resolved base sha, the
tool, the rule, the path, the function the walk reaches), fail closed (every read of the base that fails is a LoadError, exit 2),
child exit statuses (git rev-parse, git show, git archive / tar), the oracle (the base's findings, never the head's) and the git
revision forms RangeBase accepts."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import lint_accepted  # noqa: E402

TOOLS = ROOT / "tools"
BODY = ("    u8 *g = (u8 *)a + 0x348;\n    if (a->f03 == 2) {\n        func_8002F9C4(a);\n        return;\n    }\n"
        "    a->f56 = g[0];\n    func_8002F9C4(a);\n}\n")
SRC = "/* st05 */\nvoid func_8002F9C4(StgRec *a);\n\nvoid func_80101000(StgRec *a) {\n" + BODY
UNIT = "src/ovl/st05/title_intro_raid_scenes.c"
SYMS = "func_8002F9C4 = 0x8002F9C4;\n"
NAMED_SYMS = SYMS + "Stg_test_hold = 0x80101000;\n"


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


def py(repo, tool, *args, ok=(0, 1)):
    return run(repo, sys.executable, str(TOOLS / tool), *args, ok=ok)


@pytest.fixture
def repo(tmp_path):
    run(tmp_path, "git", "init", "-q")
    (tmp_path / "include").mkdir()
    (tmp_path / "include/common.h").write_text("/* empty */\n")
    base = commit(tmp_path, {UNIT: SRC, "config/symbols.us.ovl.st05.txt": SYMS}, "base")
    return tmp_path, base


def named(src=SRC):
    return {UNIT: src.replace("void func_80101000", "/* What it does. */\nvoid Stg_test_hold"),
            "config/symbols.us.ovl.st05.txt": NAMED_SYMS}


def tag(base):
    return f"BASELINE (range-base@{base[:12]})"


# --- devicelint --------------------------------------------------------------------------------------------------------------------

def test_devicelint_inherits_a_base_finding_over_a_proved_rename(repo):
    repo, base = repo
    head = commit(repo, named(), "[sym] st05: name it")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 0, r.stdout + r.stderr
    assert tag(base) + ": src/ovl/st05/title_intro_raid_scenes.c:" in r.stdout and ": Stg_test_hold: [D7 early-address]" in r.stdout
    assert ("devicelint --range: 0 finding(s), 1 baseline finding(s) skipped (1 of them inherited from the range base)"
            in r.stderr), r.stderr


@pytest.mark.parametrize("files,why", [
    ({UNIT: SRC.replace("a->f03 == 2", "a->f03 == 3")}, "a body edit, same finding text"),
    ({UNIT: SRC.replace("void func_80101000", "void Stg_test_hold")}, "a rename with no symbol row"),
    ({**named(SRC.replace("a->f03 == 2", "a->f03 == 4"))}, "a proved rename plus a body edit"),
])
def test_devicelint_counts_what_the_proof_refuses(repo, files, why):
    repo, base = repo
    head = commit(repo, files, "[sym] st05: " + why)
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, why + "\n" + r.stdout + r.stderr


def test_devicelint_counts_a_new_function(repo):
    repo, base = repo
    head = commit(repo, {UNIT: SRC + "\nvoid func_80101100(StgRec *a) {\n" + BODY}, "add a twin")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 1 and ": func_80101100: [D7 early-address]" in r.stdout and "BASELINE" not in r.stdout, r.stdout


def test_devicelint_counts_an_edit_then_a_restore_before_a_rename(repo):
    """Every step after the base is proved on its own: an edit and its restore are two unproved steps."""
    repo, base = repo
    commit(repo, {UNIT: SRC.replace("a->f03 == 2", "a->f03 == 3")}, "edit")
    commit(repo, {UNIT: SRC}, "restore")
    head = commit(repo, named(), "[sym] st05: name it")
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


# --- extentlint --------------------------------------------------------------------------------------------------------------------

EX_SRC = (SRC.replace("    a->f56 = g[0];", "    a->f56 = *((u8 *)a + 0xEC);").replace("(StgRec *a) {", "(StgRec *arg0) {")
          .replace("a->", "arg0->").replace("(a)", "(arg0)").replace("(u8 *)a ", "(u8 *)arg0 "))


def test_extentlint_inherits_a_base_hit_over_a_proved_rename(repo):
    repo, _ = repo
    base = commit(repo, {UNIT: EX_SRC}, "a byte view without its tag")
    head = commit(repo, {UNIT: EX_SRC.replace("void func_80101000", "/* a comment */\nvoid Stg_test_hold").replace("arg0", "rec"),
                         "config/symbols.us.ovl.st05.txt": NAMED_SYMS}, "[sym] st05: name it")
    r = py(repo, "extentlint.py", "--range", base, head)
    assert r.returncode == 0 and tag(base) + ": LINT src/ovl/st05/title_intro_raid_scenes.c: line " in r.stdout, r.stdout + r.stderr
    assert "extentlint --range: 0 hit(s), 2 baseline finding(s) skipped (2 of them inherited from the range base)" in r.stderr
    edit = commit(repo, {UNIT: (repo / UNIT).read_text().replace("== 2", "== 5")}, "edit")
    r = py(repo, "extentlint.py", "--range", base, edit)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_extentlint_counts_a_hit_the_base_did_not_have(repo):
    """The oracle is the base's own lint, never the head's: a byte view the range adds counts, with the renames around it."""
    repo, _ = repo
    base = commit(repo, {UNIT: EX_SRC.replace("*((u8 *)arg0 + 0xEC)", "arg0->f56")}, "typed")
    head = commit(repo, {UNIT: EX_SRC.replace("arg0", "rec"), "config/symbols.us.ovl.st05.txt": NAMED_SYMS},
                  "[sym] st05: name the parameter")
    r = py(repo, "extentlint.py", "--range", base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    assert any(l.startswith("LINT src/ovl/st05/title_intro_raid_scenes.c: line ") and "0xEC" in l for l in r.stdout.splitlines()), r.stdout


LONG = "    func_8002F9C4((u8 *)arg0 + 0x14, 0x28, 0, 0x8000, arg0->f03, (u8 *)arg0 + 0x48, 0x04000000, 0, 0x80);\n"
CLIP_SRC = EX_SRC.replace("    arg0->f56 = *((u8 *)arg0 + 0xEC);\n", LONG).replace("(StgRec *a);", "();")


@pytest.mark.parametrize("new,carried", [
    ("Nearobj_append_single", True),    # longer: the head's quote is cut sooner, the renamed base text runs on past the cut
    ("Nearobj_append", True),           # one character longer: still past the cut
    ("Near", True),                     # shorter: the base linted under the proved callee rename quotes the head's own text
])
def test_extentlint_inherits_a_cut_quote_over_a_callee_rename(repo, new, carried):
    """Class (a) of the lane8 stack (Nearobj_append_single in st0b/st19, 13 of the last 17 extentlint hits): extentlint quotes a
    source line cut at 90 characters, so a [sym] callee rename that lengthens the name moves the cut. A callee (address-name)
    rename is applied to the base before it is linted (`address_renames`), so the base's quote is cut where the head's is, a
    shorter name included; a body edit inside the cut still counts."""
    repo, _ = repo
    assert len(LONG.strip()) > 90
    base = commit(repo, {UNIT: CLIP_SRC}, "a long call with a byte view")
    head = commit(repo, {UNIT: CLIP_SRC.replace("func_8002F9C4", new),
                         "config/symbols.us.ovl.st05.txt": SYMS.replace("func_8002F9C4", new)}, "[sym] st05: name the callee")
    r = py(repo, "extentlint.py", "--range", base, head)
    lines = [l for l in r.stdout.splitlines() if new + "((u8 *)arg0 + 0x14" in l]
    assert lines, r.stdout + r.stderr
    if carried:
        assert r.returncode == 0 and all(l.startswith(tag(base)) for l in lines), r.stdout + r.stderr
    else:
        assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    edit = commit(repo, {UNIT: (repo / UNIT).read_text().replace("0x8000", "0x8001")}, "edit inside the cut")
    r = py(repo, "extentlint.py", "--range", base, edit)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


@pytest.mark.parametrize("new,carried", [
    ("record_long", True),              # longer local name: the head's 90-character quote starts the renamed base text
    ("r", False),                       # shorter: the head quote reaches past the base's own cut (tail unknown): counts
])
def test_extentlint_cut_quote_over_a_local_rename(repo, new, carried):
    """A local (parameter) rename is never applied to the base text before it is linted (globals only), so a lengthening one is
    carried only by `clipped_equal`, and a shortening one, whose head quote runs past where the base's cut stopped, counts."""
    repo, _ = repo
    base = commit(repo, {UNIT: CLIP_SRC}, "a long call with a byte view")
    head = commit(repo, {UNIT: CLIP_SRC.replace("arg0", new)}, "[sym] st05: name the parameter")
    r = py(repo, "extentlint.py", "--range", base, head)
    lines = [l for l in r.stdout.splitlines() if "func_8002F9C4((u8 *)" + new + " + 0x14" in l]
    assert lines, r.stdout + r.stderr
    if carried:
        assert r.returncode == 0 and all(l.startswith(tag(base)) for l in lines), r.stdout + r.stderr
    else:
        # Only the cut-quote line counts: the short `u8 *g = (u8 *)r + 0x348;` line is whole in both quotes and is carried by
        # the scoped local-rename proof (arg0 -> r), so it stays BASELINE.
        assert r.returncode == 1 and lines and all(l.startswith("LINT ") for l in lines), r.stdout + r.stderr
        assert "extentlint --range: 1 hit(s)" in r.stderr, r.stderr


Q = "x" * 80


@pytest.mark.parametrize("want,have,width,ok", [
    (f"line +1: `Long_name({Q})` tail", f"line +1: `Long_name({Q}"[:9 + 1 + 90] + "` tail", 90, True),
    (f"line +1: `ab` tail", "line +1: `ab` tail", 90, True),                            # equal
    (f"line +1: `Long_name({Q})` tail", f"line +1: `Long_name({Q}"[:9 + 1 + 90] + "` other", 90, False),   # another part
    (f"line +1: `Long_name({Q})` tail", f"line +1: `Long_name({Q}"[:9 + 1 + 89] + "` tail", 90, False),   # not cut at 90
    (f"line +1: `Long_name({Q})` tail", f"line +1: `Lonx_name({Q}"[:9 + 1 + 90] + "` tail", 90, False),   # not a prefix
    (f"line +1: `Near({Q})` tail", f"line +1: `Near({Q})xxxxx"[:9 + 1 + 90] + "` tail", 90, False),       # base shorter than the cut
    (f"line +1: `Long_name({Q})` tail", f"line +1: `Long_name({Q}"[:9 + 1 + 90] + "` tail", None, False),  # no width: the tool cuts nothing
    (f"line +1: `Long_name({Q})` tail", f"line +1: `Long_name({Q}"[:9 + 1 + 90] + "` `x` tail", 90, False),  # part count differs
    (f"Long_name({Q}) `a` tail", f"Long_name({Q})"[:90] + " `a` tail", 90, False),     # an unquoted (even) part is never cut
])
def test_clipped_equal(want, have, width, ok):
    assert lint_accepted.clipped_equal(want, have, width) is ok


def test_quote_widths_are_the_lints_own_cuts():
    """The table is fixed, and each width is the cut the tool's format string makes (a changed cut must change the table)."""
    assert lint_accepted.QUOTE_WIDTH == {"extentlint": 90, "devicelint": 60}
    ex, dl = (TOOLS / "extentlint.py").read_text(), (TOOLS / "devicelint.py").read_text()
    assert "{txt[:90]}" in ex and "{l.strip()[:90]}" in ex and "{rhs.strip()[:60]}" in dl


def test_extentlint_at_root_restores_the_callers_headers(tmp_path):
    import extentlint
    extentlint.BY_STRUCT.clear()
    extentlint.BY_STRUCT["Head"] = {"f00": 4}
    extentlint.ROOT_OVERRIDE = "/head"
    try:
        with pytest.raises(RuntimeError):
            with extentlint.at_root(str(tmp_path)):
                assert extentlint.ROOT_OVERRIDE == str(tmp_path) and extentlint.BY_STRUCT == {}
                extentlint.BY_STRUCT["Base"] = {"f00": 2}
                raise RuntimeError("a lint that fails on the base")
        assert extentlint.ROOT_OVERRIDE == "/head" and extentlint.BY_STRUCT == {"Head": {"f00": 4}}
    finally:
        extentlint.ROOT_OVERRIDE = None
        extentlint.BY_STRUCT.clear()


# --- fakematch ---------------------------------------------------------------------------------------------------------------------

MARK = "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"


def history_repo(tmp_path):
    """A promotion whose body is not the FUNCTIONAL one it replaced: a history finding at P (no baseline file)."""
    run(tmp_path, "git", "init", "-q")
    fun = ("#ifdef NON_MATCHING\nvoid func_80101000(StgRec *arg0) {\n    arg0->f04 = 1;\n}\n#else\n"
           "INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n',
                      "config/symbols.us.ovl.st05.txt": SYMS, "include/common.h": "\n"}, "base")
    promoted = MARK + "void func_80101000(StgRec *arg0) {\n    arg0->f04 = 2;\n}\n"
    return commit(tmp_path, {UNIT: promoted}, "promote"), promoted


def test_fakematch_inherits_a_history_finding_over_a_proved_rename(tmp_path):
    p, promoted = history_repo(tmp_path)
    commit(tmp_path, {UNIT: promoted.replace("arg0", "rec")}, "[sym] st05: name the parameter")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 0 and tag(p) + ": src/ovl/st05/title_intro_raid_scenes.c: func_80101000: " in r.stdout, r.stdout + r.stderr
    assert "(1 of them inherited from the range base)" in r.stderr
    # --all-bodies re-judges every body on purpose: no range-base carry
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "--all-bodies", "src")
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


@pytest.mark.parametrize("subject,edit", [
    ("rename the parameter", lambda t: t.replace("arg0", "rec")),                     # no [sym] commit: no proved step
    ("[sym] st05: an edit", lambda t: t.replace("= 2;", "= 3;")),                       # a body edit
    ("[sym] st05: mark it edited", lambda t: t.replace("(D7)", "(D7, edited body)")),   # a marker class change (body_changed)
    ("[sym] st05: reword", lambda t: t.replace("held across", "kept across")),          # a marker note change
])
def test_fakematch_counts_what_the_proof_refuses(tmp_path, subject, edit):
    p, promoted = history_repo(tmp_path)
    commit(tmp_path, {UNIT: edit(promoted)}, subject)
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_fakematch_inherits_when_a_proved_rename_also_renames_the_marker_note(tmp_path):
    """The marker is compared with the base's, its note renamed by the proved maps (lint_accepted._renamed_marker): a [sym] commit
    that renames the parameter in the body and in the note keeps the base finding inherited."""
    run(tmp_path, "git", "init", "-q")
    fun = ("#ifdef NON_MATCHING\nvoid func_80101000(StgRec *arg0) {\n    arg0->f04 = 1;\n}\n#else\n"
           "INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n',
                      "config/symbols.us.ovl.st05.txt": SYMS, "include/common.h": "\n"}, "base")
    mark = MARK.replace("a pointer", "arg0")
    promoted = mark + "void func_80101000(StgRec *arg0) {\n    arg0->f04 = 2;\n}\n"
    p = commit(tmp_path, {UNIT: promoted}, "promote")
    commit(tmp_path, {UNIT: promoted.replace("arg0", "rec")}, "[sym] st05: name the parameter")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 0 and tag(p) + ": src/ovl/st05/title_intro_raid_scenes.c: func_80101000: " in r.stdout, r.stdout + r.stderr
    assert "marker and body edited together" not in r.stdout + r.stderr


@pytest.mark.parametrize("subject,edit", [
    ("name the parameter", lambda t: t.replace("arg0", "rec")),                             # no [sym] commit
    ("[sym] st05: name it", lambda t: t.replace("arg0", "rec").replace("held", "kept")),   # the note changed beyond the rename
    ("[sym] st05: name it", lambda t: t.replace("arg0", "rec").replace("(D7)", "(D5)")),   # a marker class changed with it
    ("[sym] st05: name it", lambda t: t.replace("arg0->", "rec->").replace("arg0)", "rec)").replace("arg0 held", "x held")),
])                                                                                             # the note renamed by another map
def test_fakematch_marker_body_event_kept_unless_the_note_follows_the_rename(tmp_path, subject, edit):
    """Negative cases of marker_note_renamed: the marker-and-body event still reports."""
    run(tmp_path, "git", "init", "-q")
    fun = ("#ifdef NON_MATCHING\nvoid func_80101000(StgRec *arg0) {\n    arg0->f04 = 1;\n}\n#else\n"
           "INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n',
                      "config/symbols.us.ovl.st05.txt": SYMS, "include/common.h": "\n"}, "base")
    promoted = MARK.replace("a pointer", "arg0") + "void func_80101000(StgRec *arg0) {\n    arg0->f04 = 2;\n}\n"
    p = commit(tmp_path, {UNIT: promoted}, "promote")
    commit(tmp_path, {UNIT: edit(promoted)}, subject)
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 1 and "marker and body edited together" in r.stdout, r.stdout + r.stderr


def test_marker_note_renamed_unit(monkeypatch):
    """Oracle: fixed before/after texts; the expected verdicts are written here, not derived from the texts."""
    import fakematch
    before = MARK.replace("a pointer", "arg0") + "void f(int arg0) {\n    g(arg0);\n}\n"
    ok = lambda *a: {"arg0": "rec"}             # a fixed proof table (m7-lintrename1fix1): the map the rename proof accepted
    rn = lambda b, a, proved=ok: fakematch.marker_note_renamed("f", b, a, proved)
    assert rn(before, before.replace("arg0", "rec"))
    assert not rn(before, before.replace("arg0", "rec"), lambda *a: None)                     # the proof refuses the step
    assert not rn(before, before.replace("arg0", "rec"), lambda *a: {})                       # the proof proves no pair
    assert not rn(before, before.replace("arg0", "rec"), lambda *a: {"arg0": "other"})        # it proves another map
    assert not rn(before, before.replace("arg0", "rec").replace("g(", "h("), lambda *a: {"arg0": "rec"})   # a pair it lacks
    assert not rn(before, before.replace("g(arg0)", "g(rec)").replace("int arg0", "int rec"))
    assert not rn(before, before.replace("arg0", "rec").replace("g(", "h(").replace("held", "kept"))
    assert not rn(before, before.replace("arg0", "rec").replace("g(rec);", "g(rec); g(rec);"))
    assert not rn(before, "void f(int rec) {\n    g(rec);\n}\n")         # marker dropped
    assert not rn("void f(int arg0) {\n}\n", "void f(int rec) {\n}\n")  # no marker before
    assert not rn(before, MARK + "void q(int arg0) {\n}\n")               # no such function
    seen = []
    rn(before, before.replace("arg0", "rec"), lambda *a: seen.append(a[:2]) or {"arg0": "rec"})
    assert seen == [("f", "f")]                 # the proof is asked about the function's own (old, new) names


def _proof_repo(tmp_path, header):
    """A promotion (history finding at P) of a function that writes StgRec's f08 and f04 through a header, its marker note naming
    f08. The history quote (`-> f04 = 1 ; }` -> `-> f04 = 2 ; }`) holds f04 only, so a rename of f08 leaves the quote as it is."""
    run(tmp_path, "git", "init", "-q")
    (tmp_path / "config").mkdir()
    (tmp_path / "config/units.us.yaml").write_text("overlays: {compiler: overlays}\n")
    (tmp_path / "config/compilers.yaml").write_text(
        "default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
        "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")
    inc = '#include "rec.h"\n'
    fun = inc + ("#ifdef NON_MATCHING\nvoid func_80101000(StgRec *arg0) {\n    arg0->f08 = 0;\n    arg0->f04 = 1;\n}\n#else\n"
                 "INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n',
                      "config/symbols.us.ovl.st05.txt": SYMS, "include/rec.h": header, "include/common.h": "\n"}, "base")
    promoted = inc + MARK.replace("a pointer", "f08") + "void func_80101000(StgRec *arg0) {\n    arg0->f08 = 0;\n    arg0->f04 = 2;\n}\n"
    return commit(tmp_path, {UNIT: promoted}, "promote"), promoted


REC_H = "typedef struct StgRec { int f04; int f08; } StgRec;\n"


def test_fakematch_marker_body_event_kept_for_an_unproved_access_rename_then_restore(tmp_path):
    """m7-lintrename1 review P2 counter-example (here on f08: f08 -> f09) in the access and the note with no declaration change, then restored,
    both [sym] commits. Neither step has a rename proof, so both marker/body events report (before fix1 both were dropped and the
    restored body hid them from the body check)."""
    p, promoted = _proof_repo(tmp_path, REC_H)
    commit(tmp_path, {UNIT: promoted.replace("f08", "f09")}, "[sym] st05: name the field")
    commit(tmp_path, {UNIT: promoted}, "[sym] st05: give the name back")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 1, r.stdout + r.stderr
    assert r.stdout.count("marker and body edited together") == 2, r.stdout + r.stderr


def test_fakematch_marker_body_event_dropped_under_a_proved_shared_header_rename(tmp_path):
    """Positive case: the record declaration renames f08 -> count in the same [sym] commit as the access and the note: the
    shared-header proof accepts the pair, so the marker/body event is dropped and the base finding stays inherited."""
    p, promoted = _proof_repo(tmp_path, REC_H)
    commit(tmp_path, {UNIT: promoted.replace("f08", "count"), "include/rec.h": REC_H.replace("f08", "count")},
           "[sym] st05: name the field")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert "marker and body edited together" not in r.stdout + r.stderr, r.stdout + r.stderr
    assert r.returncode == 0 and tag(p) + ": src/ovl/st05/title_intro_raid_scenes.c: func_80101000: " in r.stdout, r.stdout + r.stderr


def test_fakematch_marker_body_event_kept_when_the_header_renames_another_member(tmp_path):
    """Negative: the header renames f04, the access and the note rename f08: the proof does not hold f08 -> count."""
    p, promoted = _proof_repo(tmp_path, REC_H)
    commit(tmp_path, {UNIT: promoted.replace("f08", "count"), "include/rec.h": REC_H.replace("f04", "count")},
           "[sym] st05: name the field")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 1 and "marker and body edited together" in r.stdout, r.stdout + r.stderr


def test_marker_body_event_kept_when_git_log_fails(tmp_path, monkeypatch):
    """Exit status: the subject read (git log) failing reads as no [sym] commit, so the event is kept."""
    import fakematch
    run(tmp_path, "git", "init", "-q")
    fun = MARK.replace("a pointer", "arg0") + "void func_80101000(StgRec *arg0) {\n    arg0->f04 = 2;\n}\n"
    p = commit(tmp_path, {UNIT: fun}, "promote")
    h = commit(tmp_path, {UNIT: fun.replace("arg0", "rec")}, "[sym] st05: name the parameter")
    monkeypatch.chdir(tmp_path)
    assert list(fakematch.marker_body_events(p, h)) == []
    real = fakematch.git_lines
    monkeypatch.setattr(fakematch, "git_lines", lambda *a: [] if a[:1] == ("log",) else real(*a))
    assert [e[1] for e in fakematch.marker_body_events(p, h)] == ["func_80101000"]


def test_rangebase_marker_helpers():
    """Oracle: the base marker (a fixed text) renamed by a fixed map, compared with an independent head text."""
    base = MARK.replace("a pointer", "arg0") + "void f(int arg0) {\n}\n"
    got = lint_accepted._base_marker(base, "f")
    assert got == [(["D7"], "arg0 held across a call (refused 2026-11-02)")]
    assert lint_accepted._renamed_marker(got, [{"arg0": "rec"}]) == lint_accepted._base_marker(base.replace("arg0", "rec"), "f")
    assert lint_accepted._renamed_marker(got, [{"arg0": "rec"}]) != lint_accepted._base_marker(base, "f")
    assert lint_accepted._base_marker(base, "g") == []


def test_fakematch_inherits_over_a_proved_callee_rename_that_adds_a_hint(tmp_path):
    """Class (a) of the lane8 stack (St17_timed_paired_script_actor_update at 56af43ee6bbe): a [sym] commit renames a main callee
    declared in a shared header, with its config/symbols row. The step is proved by the symbol rows, but fakematch's finding text gains
    a `no shared-header rename proof at C` hint for it; the range base's finding is still carried."""
    run(tmp_path, "git", "init", "-q")
    hdr = "void func_8002F9C4(void *rec);\n"
    fun = ('#include "callee.h"\n#ifdef NON_MATCHING\nvoid func_80101000(StgRec *arg0) {\n    arg0->f04 = 1;\n'
           '    func_8002F9C4(arg0);\n}\n#else\nINCLUDE_ASM("x", func_80101000);\n#endif\n')
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n',
                      "config/symbols.us.ovl.st05.txt": "\n", "config/symbols.us.main.txt": "\n",
                      "include/callee.h": hdr}, "base")
    # promoted as it was, then edited after the promotion: the real case's `differs from the body promoted in` finding, which lists
    # the rename-proof hints of later steps
    promoted = '#include "callee.h"\n' + MARK + "void func_80101000(StgRec *arg0) {\n    arg0->f04 = 1;\n    func_8002F9C4(arg0);\n}\n"
    commit(tmp_path, {UNIT: promoted}, "promote")
    promoted = promoted.replace("= 1;", "= 2;")
    p = commit(tmp_path, {UNIT: promoted}, "edit after the promotion")
    renamed = {UNIT: promoted.replace("func_8002F9C4", "Actor_tick"), "include/callee.h": hdr.replace("func_8002F9C4", "Actor_tick")}
    s = commit(tmp_path, {**renamed, "config/symbols.us.main.txt": "Actor_tick = 0x8002F9C4; // type:func\n"}, "[sym] main: name the tick")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "--all-bodies", "src")
    assert r.returncode == 1 and f"no shared-header rename proof at {s[:12]}" in r.stdout + r.stderr, r.stdout + r.stderr
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 0 and tag(p) + ": src/ovl/st05/title_intro_raid_scenes.c: func_80101000: " in r.stdout, r.stdout + r.stderr
    # the same callee rename with no symbol row is no proved step: its finding counts
    run(tmp_path, "git", "reset", "-q", "--hard", p)
    commit(tmp_path, renamed, "[sym] main: name the tick")
    r = py(tmp_path, "fakematch.py", "--check", "--range", p, "src")
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


HEAD_PART = "f: FAKEMATCH body differs from the body promoted in 111111111111 (u.c): `a ( x )` -> `a ( y )`; after the promotion only"


def hint(c, why="`func_1` -> `B` in include/h.h: an ordinary name"):
    return f"; no shared-header rename proof at {c}: {why}; split the rename into its own commit"


OLD_C, NEW_C, OTHER_C = "a" * 12, "b" * 12, "c" * 12


def test_split_hints_reads_each_clause_and_refuses_another_tail():
    text = HEAD_PART + hint(NEW_C, "none; the [sym] default-name exception does not cover x") + hint(OLD_C)
    head, hints = lint_accepted.split_hints(text)
    assert head == HEAD_PART and [c for c, _ in hints] == [NEW_C, OLD_C]
    assert lint_accepted.split_hints(HEAD_PART) == (HEAD_PART, [])
    assert lint_accepted.split_hints(HEAD_PART + hint(OLD_C) + "; something else") is None


@pytest.mark.parametrize("head_text,proved,carried", [
    (HEAD_PART + hint(NEW_C) + hint(OLD_C), {NEW_C + "0" * 28}, True),                       # a proved step's hint leads
    (HEAD_PART + hint(OLD_C), set(), True),                                                  # no new hint
    (HEAD_PART + hint(NEW_C) + hint(OLD_C), {OTHER_C + "0" * 28}, False),                    # the hint's commit is no proved step
    (HEAD_PART + hint(OLD_C) + hint(NEW_C), {NEW_C + "0" * 28}, False),                      # not newest first: not the entry's tail
    (HEAD_PART + hint(NEW_C), {NEW_C + "0" * 28}, False),                                    # the entry's own hint is gone
    (HEAD_PART + hint(NEW_C) + hint(OLD_C, "another reason"), {NEW_C + "0" * 28}, False),    # the entry's hint changed
    (HEAD_PART.replace("( y )", "( z )") + hint(NEW_C) + hint(OLD_C), {NEW_C + "0" * 28}, False),  # another body difference
    (HEAD_PART + hint(NEW_C) + hint(OLD_C) + "; tail", {NEW_C + "0" * 28}, False),           # another shape
])
def test_hints_carried(head_text, proved, carried):
    """Oracle: the entry's text (the base's finding) and the proved step set, never the head text, decide."""
    assert lint_accepted.hints_carried(HEAD_PART + hint(OLD_C), [], head_text, proved) is carried


def test_hints_carried_renames_only_the_head_part():
    base = HEAD_PART.replace("( y )", "( func_1 )") + hint(OLD_C)
    head = HEAD_PART.replace("( y )", "( B )") + hint(NEW_C) + hint(OLD_C)
    assert lint_accepted.hints_carried(base, [{"func_1": "B"}], head, {NEW_C + "0" * 28})
    assert not lint_accepted.hints_carried(base, [], head, {NEW_C + "0" * 28})


# --- RangeBase: identity, fail closed, exit statuses, revision forms ----------------------------------------------------------------

def test_rangebase_resolves_each_git_revision_form_to_the_full_sha(repo):
    """Accepted forms (gitrevisions(7)): a full <sha1>, an abbreviated <sha1>, a <refname>, <rev>~<n>, <rev>^; each resolves to the
    full 40-hex commit id, which alone keys the findings."""
    repo, base = repo
    head = commit(repo, named(), "[sym] st05: name it")
    run(repo, "git", "branch", "-f", "basebranch", base)
    for form in (base, base[:12], "basebranch", "HEAD~1", "HEAD^"):
        assert lint_accepted.RangeBase(str(repo), form).sha == base, form
    assert lint_accepted.RangeBase(str(repo), "HEAD").sha == head


@pytest.mark.parametrize("form", ["base", "base12", "basebranch", "refs/heads/basebranch", "v1.0-tag", "HEAD~1", "HEAD~",
                                  "HEAD^", "HEAD^1", "HEAD~1^0", "HEAD^~0"])
def test_rangebase_each_accepted_form_passes_the_syntax_check(repo, form):
    """m7-lintrename1fix1 contract row (e), one case per accepted family: full and abbreviated <sha1>, a branch name, a full
    refs/ path, a tag name (with `.` and `-`), <rev>~<n>, <rev>~, <rev>^, <rev>^<n>, and chained suffixes; each resolves to the
    base's full sha."""
    repo, base = repo
    commit(repo, named(), "[sym] st05: name it")
    run(repo, "git", "branch", "-f", "basebranch", base)
    run(repo, "git", "tag", "-f", "v1.0-tag", base)
    text = {"base": base, "base12": base[:12]}.get(form, form)
    lint_accepted.revision_syntax(text)
    assert lint_accepted.RangeBase(str(repo), text).sha == base, form


@pytest.mark.parametrize("form,why", [
    ("HEAD@{0}", "reflog selector"), ("basebranch@{1}", "reflog selector"), ("@{-1}", "reflog selector"),
    ("@{upstream}", "reflog selector"),
    ("HEAD^{commit}", "explicit peeling"), ("HEAD^{}", "explicit peeling"), ("HEAD^{tree}", "explicit peeling"),
    ("HEAD^{/name}", "explicit peeling"), ("HEAD^{commit}^{commit}", "explicit peeling"),
    ("HEAD:src/ovl/st05/title_intro_raid_scenes.c", "path or message search"), (":/name it", "path or message search"),
    ("HEAD~1..HEAD", "range or exclusion"), ("^HEAD", "range or exclusion"),
    ("", "empty revision"), ("@", "unsupported revision syntax"), ("-HEAD", "unsupported revision syntax"),
    ("refs//heads", "unsupported revision syntax"), ("x.lock", "unsupported revision syntax"),
    ("HEAD~x", "unsupported revision syntax"), ("HEAD weird", "unsupported revision syntax"),
])
def test_rangebase_refuses_each_unsupported_form_before_git(repo, monkeypatch, form, why):
    """Refused families, each with its named error, raised before any git command runs (git itself would resolve the reflog and
    peel forms to the tip: the review's HEAD@{0}^{commit} and HEAD^{commit}^{commit})."""
    repo, _ = repo
    monkeypatch.setattr(lint_accepted, "_git", lambda *a, **k: pytest.fail(f"git called for {form!r}"))
    with pytest.raises(lint_accepted.LoadError, match=why):
        lint_accepted.RangeBase(str(repo), form)


@pytest.mark.parametrize("form", ["no-such-ref", "HEAD~9", "deadbeef"])
def test_rangebase_refuses_a_well_formed_revision_git_cannot_resolve(repo, form):
    """Well-formed but no commit: an unknown name, a revision past the root, an abbreviated sha that names nothing."""
    repo, _ = repo
    with pytest.raises(lint_accepted.LoadError, match="not a commit"):
        lint_accepted.RangeBase(str(repo), form)


def test_rangebase_findings_are_keyed_by_the_base_sha(repo):
    """Identity: the same tool, path and function at another base sha gives that base's findings (an instance is one base)."""
    repo, base = repo
    clean = commit(repo, {UNIT: SRC.replace("    func_8002F9C4(a);\n}\n", "}\n").replace(
        "    u8 *g = (u8 *)a + 0x348;\n", "").replace("    a->f56 = g[0];\n", "")}, "no finding")
    at_base = lint_accepted.RangeBase(str(repo), base).findings("devicelint", UNIT, "func_80101000")
    at_clean = lint_accepted.RangeBase(str(repo), clean).findings("devicelint", UNIT, "func_80101000")
    assert [r for r, _, _ in at_base] == ["D7 early-address"] and "D7 early-address" not in [r for r, _, _ in at_clean]


def test_rangebase_entries_filter_by_tool_rule_and_function(repo, monkeypatch):
    """Identity: only the walked function's findings of the asked tool and rule become entries, id `range-base@<sha12>`."""
    repo, base = repo
    head = commit(repo, named(), "[sym] st05: name it")
    monkeypatch.chdir(repo)
    rb, b = lint_accepted.RangeBase(str(repo), base), lint_accepted.Baseline(root=str(repo))
    got = rb.entries(b, "devicelint", "D7 early-address", UNIT, "Stg_test_hold", head)
    assert [(e["id"], e["function"], e["base"]) for e in got] == [(f"range-base@{base[:12]}", "func_80101000", base)]
    assert rb.entries(b, "devicelint", "D5 unused-local", UNIT, "Stg_test_hold", head) == []
    with pytest.raises(lint_accepted.LoadError, match="no base findings for formlint"):
        rb.entries(b, "formlint", "D7 early-address", UNIT, "Stg_test_hold", head)        # a tool it cannot lint: fail closed
    assert rb.entries(b, "devicelint", "D7 early-address", UNIT, "No_such_function", head) == []
    assert rb.entries(b, "devicelint", "D7 early-address", "src/ovl/st05/other.c", "Stg_test_hold", head) == []


def test_rangebase_a_failed_git_show_is_a_load_error(repo):
    repo, base = repo
    with pytest.raises(lint_accepted.LoadError, match="git show src/ovl/st05/none.c failed"):
        lint_accepted.RangeBase(str(repo), base).findings("devicelint", "src/ovl/st05/none.c", "f")


def test_rangebase_a_failed_include_archive_is_a_load_error(repo, monkeypatch):
    repo, base = repo

    def fail(root, rev, tmp):
        raise subprocess.CalledProcessError(2, ["tar", "-x"])
    monkeypatch.setattr(lint_accepted, "_include", fail)
    with pytest.raises(lint_accepted.LoadError, match="range base"):
        lint_accepted.RangeBase(str(repo), base).findings("devicelint", UNIT, "func_80101000")


def test_rangebase_a_failed_git_archive_is_a_load_error(repo, monkeypatch):
    repo, base = repo
    real = subprocess.run

    def archive_fails(cmd, *a, **k):
        if list(cmd[:2]) == ["git", "archive"]:
            return subprocess.CompletedProcess(cmd, 128, b"", b"fatal: archive failed")
        return real(cmd, *a, **k)
    monkeypatch.setattr(subprocess, "run", archive_fails)
    with pytest.raises(lint_accepted.LoadError, match="archive failed"):
        lint_accepted.RangeBase(str(repo), base).include()


def test_rangebase_a_base_without_include_lints_with_empty_headers(tmp_path):
    """A base tree with no `include` entry (git ls-tree lists nothing, exit 0) is a known state: an empty include/, not an error
    (devicelint's own range test repositories have no headers)."""
    run(tmp_path, "git", "init", "-q")
    base = commit(tmp_path, {UNIT: SRC}, "base")
    rb = lint_accepted.RangeBase(str(tmp_path), base)
    try:
        inc = rb.include()
        assert os.listdir(os.path.join(inc, "include")) == []
        rb.findings("devicelint", UNIT, "func_80101000")
    finally:
        rb.close()


def test_rangebase_a_failed_ls_tree_is_a_load_error(repo, monkeypatch):
    repo, base = repo
    real = subprocess.run

    def ls_tree_fails(cmd, *a, **k):
        if list(cmd[:2]) == ["git", "ls-tree"]:
            return subprocess.CompletedProcess(cmd, 128, b"", b"fatal: ls-tree failed")
        return real(cmd, *a, **k)
    monkeypatch.setattr(subprocess, "run", ls_tree_fails)
    with pytest.raises(lint_accepted.LoadError, match="ls-tree failed"):
        lint_accepted.RangeBase(str(repo), base).include()


def test_rangebase_a_lint_that_raises_on_the_base_is_a_load_error(repo, monkeypatch):
    import devicelint
    repo, base = repo

    def boom(*a, **k):
        raise ValueError("cannot parse")
    monkeypatch.setattr(devicelint, "lint_source", boom)
    with pytest.raises(lint_accepted.LoadError, match="devicelint on src/ovl/st05/title_intro_raid_scenes.c: ValueError: cannot parse"):
        lint_accepted.RangeBase(str(repo), base).findings("devicelint", UNIT, "func_80101000")


@pytest.mark.parametrize("tool", ["devicelint", "extentlint"])
def test_each_range_lint_exits_2_when_the_base_cannot_be_read(repo, monkeypatch, capsys, tool):
    """Fail closed end to end: a range base that raises gives exit 2 with the reason, never 0 (clean) or a silent skip."""
    repo, base = repo
    monkeypatch.chdir(repo)
    monkeypatch.setattr(lint_accepted.RangeBase, "entries", broken)
    if tool == "devicelint":
        import devicelint
        rc = devicelint.lint_range([base, commit(repo, named(), "[sym] st05: name it")])
    else:
        import extentlint
        commit(repo, {UNIT: EX_SRC}, "a byte view")
        rc = extentlint.lint_range([base, commit(repo, {UNIT: EX_SRC.replace("arg0", "rec")}, "[sym] st05: name the parameter")])
    err = capsys.readouterr().err
    assert rc == 2 and "unreadable (test)" in err, err


def test_fakematch_exits_2_when_the_base_cannot_be_read(tmp_path, monkeypatch, capsys):
    import fakematch
    p, promoted = history_repo(tmp_path)
    commit(tmp_path, {UNIT: promoted.replace("arg0", "rec")}, "[sym] st05: name the parameter")
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(lint_accepted.RangeBase, "entries", broken)
    monkeypatch.setattr(sys, "argv", ["fakematch.py", "--check", "--range", p, "src"])
    rc = fakematch.main()
    err = capsys.readouterr().err
    assert rc == 2 and "unreadable (test)" in err, err


def broken(self, *a):
    raise lint_accepted.LoadError("range base: unreadable (test)")


# --- a lint that keys on a global's name: the base linted under the proved address renames ---------------------------------------

def keyed_lint(old, new, overlay=True, path=None):
    """A stand-in for extentlint rule 4b after the lane8 stack moved it from `D_800B51B0` to `Player_work`: it flags the callee only
    by its new name `Hold_step` at a call (the prototype is no function's line), so the base text (still `func_8002F9C4`) has no hit of its own."""
    return [f"line {i}: `{l.strip()}` reaches the keyed name" for i, l in enumerate(new.split("\n"), 1) if "Hold_step(a)" in l]


def keyed_rename(src=SRC, rows=True):
    files = named(src.replace("func_8002F9C4", "Hold_step"))
    files["config/symbols.us.ovl.st05.txt"] = (NAMED_SYMS.replace("func_8002F9C4", "Hold_step") if rows
                                               else NAMED_SYMS)
    return files


def keyed_match(repo, base, head, monkeypatch):
    import extentlint
    monkeypatch.setattr(extentlint, "lint", keyed_lint)
    monkeypatch.chdir(repo)
    b = lint_accepted.Baseline(root=str(repo))
    b.range_base = lint_accepted.RangeBase(str(repo), base)
    text = run(repo, "git", "show", f"{head}:{UNIT}").stdout
    hits = keyed_lint("", text)
    assert hits
    return [b.match("extentlint", "LINT", UNIT, "Stg_test_hold", h, text, head) for h in hits], b


def test_extentlint_inherits_a_hit_keyed_on_a_global_renamed_in_the_range(repo, monkeypatch):
    """Class (a) of the lane8 stack (the last 3 extentlint hits: `Player_work + 0x3A8` in st0a/st17): the head's lint keys on the
    global's new name, so the base text gives it nothing; linted with the walk's proved address renames the base has the hit."""
    repo, base = repo
    head = commit(repo, keyed_rename(), "[sym] st05: name it and its callee")
    got, b = keyed_match(repo, base, head, monkeypatch)
    assert got == [f"range-base@{base[:12]}"] * 2 and b.inherited == 2, got


@pytest.mark.parametrize("files,why", [
    (lambda: keyed_rename(SRC.replace("a->f03 == 2", "a->f03 == 3")), "a proved rename plus a body edit"),
    (lambda: keyed_rename(rows=False), "a callee rename with no symbol row"),
])
def test_extentlint_counts_a_keyed_hit_when_the_proof_refuses(repo, monkeypatch, files, why):
    repo, base = repo
    head = commit(repo, files(), "[sym] st05: " + why)
    got, _ = keyed_match(repo, base, head, monkeypatch)
    assert got == [None] * len(got), why


def test_rangebase_renamed_findings_are_keyed_by_the_map(repo, monkeypatch):
    """Identity (row (a)): the renamed base's findings are keyed by the map as well as the tool and path: no map gives the base's
    own (none here, the oracle the head's name never reaches), another map gives that map's."""
    import extentlint
    repo, base = repo
    monkeypatch.setattr(extentlint, "lint", keyed_lint)
    rb = lint_accepted.RangeBase(str(repo), base)
    assert rb.findings("extentlint", UNIT, "func_80101000") == []
    got = rb.findings("extentlint", UNIT, "Stg_test_hold", {"func_80101000": "Stg_test_hold", "func_8002F9C4": "Hold_step"})
    assert [r for r, _, _ in got] == ["LINT", "LINT"] and all("Hold_step(a)" in t for _, t, _ in got)
    assert rb.findings("extentlint", UNIT, "Stg_test_hold", {"func_80101000": "Stg_test_hold", "func_8002F9C4": "Other"}) == []
    assert rb.findings("extentlint", UNIT, "func_80101000") == []        # the unrenamed verdict is not overwritten
    with pytest.raises(lint_accepted.LoadError, match="no renamed base findings for fakematch"):
        rb.findings("fakematch", UNIT, "func_80101000", {"func_8002F9C4": "Hold_step"})


class FakeSteps:
    def __init__(self, maps):
        self.maps = maps

    def step_map(self, path, base, step):
        return self.maps[step]


@pytest.mark.parametrize("maps,want", [
    ([{"func_8002F9C4": "Hold_step"}], {"func_8002F9C4": "Hold_step"}),
    ([{"func_8002F9C4": "Hold_a"}, {"Hold_a": "Hold_b"}], {"func_8002F9C4": "Hold_b"}),          # composed oldest first
    ([{"D_800B51B0": "Player_work", "arg0": "rec", "f3A8": "pos", "x[0]": "x"}], {"D_800B51B0": "Player_work"}),  # globals only
    ([{"func_8002F9C4": "Hold_step"}, None], {}),                                               # an unproved step: nothing
    ([{}], {}),
    ([{"func_8002F9C4": "Hold_a"}, {"Hold_a": "func_8002F9C4"}], {}),                           # renamed back: no rename
    ([{"D_800B51B0x": "P"}, {"func_8002F9C": "Q"}], {}),                                        # not address names
])
def test_address_renames(maps, want):
    steps = list(reversed(range(len(maps))))         # a walk's steps are newest first
    assert lint_accepted.address_renames(FakeSteps(maps), UNIT, "b" * 40, steps) == want


# --- a range that merges the integration branch (the comparison base is a tree) ---------------------------------------------------

def merged_range(repo, base, monkeypatch, lane_files):
    """BASE, then the integration branch's own commit merged into the lane, then `lane_files`: rangebase.comparison_base is then a
    tree (integration replayed onto BASE), not a commit; RangeBase must still walk from the range's own base commit."""
    import rangebase
    monkeypatch.setenv("MML_INTEGRATION_BRANCH", "mml1-1.0")
    monkeypatch.delenv("MML_RANGE_INTEGRATION", raising=False)
    run(repo, "git", "checkout", "-qb", "mml1-1.0")
    commit(repo, {"docs/other.md": "another task\n"}, "another task")
    run(repo, "git", "checkout", "-qb", "lane", base)
    run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "merge", "-q", "--no-ff", "--no-edit", "mml1-1.0")
    head = commit(repo, lane_files, "[sym] st05: name it")
    tree = rangebase.comparison_base(str(repo), base, head)
    assert tree != base and run(repo, "git", "cat-file", "-t", tree).stdout.strip() == "tree"
    return head


def test_devicelint_inherits_over_a_range_that_merges_integration(repo, monkeypatch):
    repo, base = repo
    head = merged_range(repo, base, monkeypatch, named())
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 0 and tag(base) + ": src/ovl/st05/title_intro_raid_scenes.c:" in r.stdout, r.stdout + r.stderr


def test_devicelint_counts_an_edit_in_a_range_that_merges_integration(repo, monkeypatch):
    repo, base = repo
    head = merged_range(repo, base, monkeypatch, named(SRC.replace("a->f03 == 2", "a->f03 == 4")))
    r = py(repo, "devicelint.py", "--range", base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_extentlint_inherits_over_a_range_that_merges_integration(repo, monkeypatch):
    repo, _ = repo
    base = commit(repo, {UNIT: EX_SRC}, "a byte view without its tag")
    head = merged_range(repo, base, monkeypatch,
                        {UNIT: EX_SRC.replace("void func_80101000", "/* a comment */\nvoid Stg_test_hold").replace("arg0", "rec"),
                         "config/symbols.us.ovl.st05.txt": NAMED_SYMS})
    r = py(repo, "extentlint.py", "--range", base, head)
    assert r.returncode == 0 and tag(base) + ": LINT src/ovl/st05/title_intro_raid_scenes.c: line " in r.stdout, r.stdout + r.stderr
