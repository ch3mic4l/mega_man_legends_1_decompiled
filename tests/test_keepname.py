"""tools/keepname.py (m7-retrotool32, retro 2026-12-14 #3): an existing local or parameter renamed outside a [sym] commit."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import keepname  # noqa: E402

OLD = """\
#include "common.h"
/* a comment { with braces } */
void Stg_actor_hop_step(StgRec *rec, s32 mode) {
    u8 *blk;
    s32 i, n = 2;
    blk = (u8 *)rec + 0xC4; /* PS1-layout */
    *(s32 *)blk = func_8004B414((u8 *)rec);
    for (i = 0; i < n; i++) {
        if (!(blk[6] & 0x40)) {
            return;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/x", func_80010000);

#ifdef NON_MATCHING
s32 func_80010100(s32 a) {
    s32 tmp = a + 1;
    return tmp;
}
#else
INCLUDE_ASM("asm/nonmatchings/x", func_80010100);
#endif
"""

# the subrec231 case (m7-subrec231-r1-review.md:3): `blk` becomes `hit` with its type
RENAMED = OLD.replace("    u8 *blk;\n", "    StgHitC4 *hit;\n").replace(
    "blk = (u8 *)rec + 0xC4;", "hit = (StgHitC4 *)((u8 *)rec + 0xC4);").replace(
    "*(s32 *)blk = ", "hit->f0 = ").replace("blk[6]", "hit->f4.b.flags")
# the same typing with the name kept: no finding
KEPT = RENAMED.replace("hit", "blk")


def msgs(a, b):
    return [m for _f, m in keepname.renames(a, b)]


def test_local_renamed_with_its_type_is_a_finding():
    assert keepname.renames(OLD, RENAMED) == [("Stg_actor_hop_step", "local `blk` renamed (or replaced) to `hit`")]


def test_typing_that_keeps_the_name_is_clean():
    assert keepname.renames(OLD, KEPT) == []


def test_unchanged_file_is_clean():
    assert keepname.renames(OLD, OLD) == []


def test_parameter_renamed_is_a_finding_and_a_reorder_is_not():
    assert msgs(OLD, OLD.replace("StgRec *rec, s32 mode", "StgRec *actor, s32 mode").replace("rec)", "actor)").replace(
        "rec +", "actor +")) == ["parameter `rec` renamed to `actor`"]
    assert msgs(OLD, OLD.replace("StgRec *rec, s32 mode", "s32 mode, StgRec *rec")) == []


def test_functional_body_under_non_matching_is_checked():
    new = OLD.replace("s32 tmp = a + 1;\n    return tmp;", "s32 sum = a + 1;\n    return sum;")
    assert keepname.renames(OLD, new) == [("func_80010100", "local `tmp` renamed (or replaced) to `sum`")]


def test_second_declarator_on_a_line_is_read():
    new = OLD.replace("s32 i, n = 2;", "s32 i, count = 2;").replace("i < n;", "i < count;")
    assert msgs(OLD, new) == ["local `n` renamed (or replaced) to `count`"]


def test_promotion_from_include_asm_and_a_new_local_are_no_finding():
    promoted = OLD.replace('INCLUDE_ASM("asm/nonmatchings/x", func_80010000);', "void func_80010000(void) {\n    s32 x = 0;\n}")
    assert keepname.renames(OLD, promoted) == []
    added = OLD.replace("    s32 i, n = 2;\n", "    s32 i, n = 2;\n    s32 extra;\n")
    assert keepname.renames(OLD, added) == []


def test_a_name_still_used_is_no_rename():
    # a second local added while `blk` stays: nothing gone, nothing renamed
    new = OLD.replace("    u8 *blk;\n", "    u8 *blk;\n    StgHitC4 *hit;\n")
    assert keepname.renames(OLD, new) == []


def test_comments_strings_and_macros_do_not_count():
    text = OLD + '#define M(x) { int y = x; }\nconst char *s = "{ int z; }";\n'
    assert set(keepname.functions(text)) == {"Stg_actor_hop_step", "func_80010100"}
    assert keepname.functions(OLD)["Stg_actor_hop_step"][1] == ["blk", "i", "n"]


def test_statements_are_not_declarations():
    body = "return x; goto out; x = y; f(a, b); case 1: y = 2; else z = 3; s16 *p; struct Foo *q = 0; u8 buf[4];"
    assert keepname.local_names(body) == ["p", "q", "buf"]


# ---- the hook and the range mode in a repository --------------------------------------------------------------------------------

def sh(cwd, *args, env=None, check=True):
    return subprocess.run(args, cwd=cwd, capture_output=True, text=True, env=env, check=check)


@pytest.fixture
def repo(tmp_path):
    sh(tmp_path, "git", "init", "-q", "-b", "main")
    sh(tmp_path, "git", "config", "user.email", "t@example.invalid")
    sh(tmp_path, "git", "config", "user.name", "t")
    (tmp_path / "src").mkdir()
    (tmp_path / "src" / "a.c").write_text(OLD)
    (tmp_path / "tools").mkdir()
    (tmp_path / "tools" / "b.c").write_text(OLD)
    sh(tmp_path, "git", "add", "-A")
    sh(tmp_path, "git", "commit", "-qm", "[st0e] base")
    return tmp_path


def run(repo, *args, env=None):
    e = dict(os.environ)
    e.pop("MML_KEEPNAME_SKIP", None)
    e.update(env or {})
    return sh(repo, sys.executable, str(ROOT / "tools" / "keepname.py"), *args, env=e, check=False)


def test_staged_rename_in_a_non_sym_commit_exits_1(repo):
    (repo / "src" / "a.c").write_text(RENAMED)
    (repo / "tools" / "b.c").write_text(RENAMED)        # outside src/ and include/: not read
    sh(repo, "git", "add", "-A")
    msg = repo / "MSG"
    msg.write_text("[st0e] m7-x r1: typing\n\nbody\n")
    p = run(repo, "--staged", "--msg", str(msg))
    assert p.returncode == 1, p.stdout + p.stderr
    assert "keepname: src/a.c: Stg_actor_hop_step: local `blk` renamed (or replaced) to `hit`" in p.stdout
    assert "tools/b.c" not in p.stdout and "keepname: 1 finding(s)" in p.stdout


def test_staged_rename_in_a_sym_commit_passes(repo):
    (repo / "src" / "a.c").write_text(RENAMED)
    sh(repo, "git", "add", "-A")
    msg = repo / "MSG"
    msg.write_text("# comment line\n[sym] m7-x r1: names\n")
    p = run(repo, "--staged", "--msg", str(msg))
    assert p.returncode == 0 and "keepname: 0 finding(s)" in p.stdout


def test_skip_variable_passes_with_its_reason(repo):
    (repo / "src" / "a.c").write_text(RENAMED)
    sh(repo, "git", "add", "-A")
    p = run(repo, "--staged", env={"MML_KEEPNAME_SKIP": "orchestrator 2026-12-15: test"})
    assert p.returncode == 0 and "MML_KEEPNAME_SKIP set (orchestrator 2026-12-15: test)" in p.stdout


def test_range_reports_each_non_sym_commit(repo):
    base = sh(repo, "git", "rev-parse", "HEAD").stdout.strip()
    (repo / "src" / "a.c").write_text(RENAMED)
    sh(repo, "git", "commit", "-qam", "[sym] rename blk")
    (repo / "src" / "a.c").write_text(OLD)
    sh(repo, "git", "commit", "-qam", "[st0e] rename back")
    p = run(repo, "--range", f"{base}..HEAD")
    assert p.returncode == 1
    assert p.stdout.count("keepname: src/a.c") == 1 and "local `hit` renamed (or replaced) to `blk`" in p.stdout
    assert "(commit `[st0e] rename back`) at " in p.stdout


def test_usage_errors_exit_2(repo):
    assert run(repo).returncode == 2
    assert run(repo, "--range", "nodots").returncode == 2


def test_the_commit_msg_hook_runs_the_check():
    hook = (ROOT / ".githooks" / "commit-msg").read_text()
    assert "tools/keepname.py\" --staged --msg \"$1\"" in hook
    assert os.access(ROOT / ".githooks" / "commit-msg", os.X_OK)


# ---- signedness: a raw view replaced by a field of the other sign (retro 2026-12-14 #3, second half; m7-retrotool32fix1) ----------
# synthetic layouts only (no game bytes); the store case is subrec233's (`m7-subrec233-r1-review.md:5`: an s32 store to a u32 field)
HDR = {"include/rec.h": ("typedef union { u32 w; u8 b[4]; } HitWord;\n"
                         "typedef struct { s32 f0; HitWord f4; } HitC4;\n"
                         "typedef struct { u8 kind; u8 f1; s16 cnt; u16 ucnt; u8 b6; s8 b7; s32 w8; u32 wC; HitC4 hit; } Rec;\n"
                         "PS1_LAYOUT(Rec, 0x18);\n")}


def fn(body):
    return f"#include \"rec.h\"\nvoid Stg_rec_step(Rec *rec) {{\n{body}\n}}\n"


def sign_msgs(old_body, new_body):
    return [m for _f, m in keepname.sign_changes(fn(old_body), fn(new_body), HDR, HDR)]


@pytest.mark.parametrize("old,new,kind", [
    ("    *(s32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */", "    rec->wC = 0;", "store"),             # s32 view -> u32 field
    ("    g(*(s16 *)((u8 *)rec + 4)); /* PS1-layout */", "    g(rec->ucnt);", "load"),               # s16 view -> u16 field
    ("    *(u8 *)((u8 *)rec + 7) = 1; /* PS1-layout */", "    rec->b7 = 1;", "store"),              # u8 view -> s8 field
    ("    g(*(u32 *)((u8 *)rec + 8));", "    g(rec->w8);", "load"),                                  # u32 view -> s32 field
    # subrec233's form: an inline offset cast to the sub-record, then its u32 word
    ("    *(s32 *)((u8 *)rec + 0x14) = 0; /* PS1-layout */", "    ((HitC4 *)((u8 *)rec + 0x10))->f4.w = 0;", "store"),
])
def test_raw_view_replaced_by_a_field_of_the_other_sign_is_a_finding(old, new, kind):
    found = sign_msgs(old, new)
    assert len(found) == 1, found
    assert found[0].startswith(f"sign: the {kind} ") and "keep the access raw" in found[0]


@pytest.mark.parametrize("old,new", [
    ("    *(u32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */", "    rec->wC = 0;"),                   # same sign, store
    ("    g(*(s16 *)((u8 *)rec + 2)); /* PS1-layout */", "    g(rec->cnt);"),                        # same sign, load
    ("    *(u32 *)((u8 *)rec + 0x14) = 0;", "    ((HitC4 *)((u8 *)rec + 0x10))->f4.w = 0;"),          # same sign, offset cast
    ("    *(s32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */", "    *(s32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout: kept */"),  # kept raw
    ("    g(*(s16 *)((u8 *)rec + 4));", "    g((s16)rec->ucnt);"),          # a same-width cast keeps the view's sign (effective type)
    ("    *(s32 *)((u8 *)rec + 0xC) = 0;", "    rec->w8 = 0;"),                                       # another offset: no pairing
])
def test_same_sign_kept_raw_or_unpaired_is_clean(old, new):
    assert sign_msgs(old, new) == []


def test_sign_check_runs_in_the_hook_and_in_sym_commits(repo):
    (repo / "include").mkdir()
    (repo / "include" / "rec.h").write_text(HDR["include/rec.h"])
    (repo / "src" / "r.c").write_text(fn("    *(s32 *)((u8 *)rec + 0xC) = 0; /* PS1-layout */"))
    sh(repo, "git", "add", "-A")
    sh(repo, "git", "commit", "-qm", "[st0e] rec")
    (repo / "src" / "r.c").write_text(fn("    rec->wC = 0;"))
    sh(repo, "git", "add", "-A")
    msg = repo / "MSG"
    for subject in ("[st0e] m7-x r1: typing\n", "[sym] m7-x r1: names\n"):
        msg.write_text(subject)
        p = run(repo, "--staged", "--msg", str(msg))
        assert p.returncode == 1, p.stdout + p.stderr
        assert "keepname: src/r.c: Stg_rec_step: sign: the store `Rec.wC` (line 3)" in p.stdout and "declared u32" in p.stdout
    base = sh(repo, "git", "rev-parse", "HEAD").stdout.strip()
    sh(repo, "git", "commit", "-qm", "[st0e] typing", env={**os.environ, "MML_KEEPNAME_SKIP": "test"})
    p = run(repo, "--range", f"{base}..HEAD")
    assert p.returncode == 1 and "sign: the store" in p.stdout and "(commit `[st0e] typing`) at " in p.stdout
