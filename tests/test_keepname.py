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
    *(s32 *)blk = Contact_move_actor((u8 *)rec);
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


# ---- scan cost (m7-orchtools1: the hook ran 39 min at 100% CPU on a 244-file [sym] commit, fnname16) ------------------------------
# Two repeated walks were the cost: check_change stripped the new text once per LINE of the old one, and subreclint.global_types walked
# the same file-scope text once per FUNCTION. Synthetic files only (no game bytes).
def big_file(k, callee, functions=250):
    decls = "".join(f"extern s32 *D_{k:02d}_{i:04d};\n" for i in range(200))
    body = ("    s32 i;\n    for (i = 0; i < 4; i++) {\n"
            f"        *(s32 *)((u8 *)rec + 0xC) = {callee}(i); /* PS1-layout */\n"
            "        g(*(s16 *)((u8 *)rec + 2));\n    }\n    rec->kind = 1;\n    rec->f1 = 2;\n    rec->b6 = 3;\n")
    return "#include \"rec.h\"\n" + decls + "".join(f"void Stg_rec_step_{k:02d}_{i:04d}(Rec *rec) {{\n{body}}}\n\n" for i in range(functions))


def test_a_many_file_sym_commit_is_scanned_in_seconds(repo):
    import time
    (repo / "include").mkdir()
    (repo / "include" / "rec.h").write_text(HDR["include/rec.h"])
    for k in range(8):                                    # 8 files of 250 functions, about 2,500 lines each
        (repo / "src" / f"big{k}.c").write_text(big_file(k, "Old_callee_name"))
    sh(repo, "git", "add", "-A")
    sh(repo, "git", "commit", "-qm", "[st0e] big")
    for k in range(8):                                    # the rename touches every raw-view line: the signedness half reads every function
        (repo / "src" / f"big{k}.c").write_text(big_file(k, "New_callee_name"))
    sh(repo, "git", "add", "-A")
    msg = repo / "MSG"
    msg.write_text("[sym] m7-x r1: one function name, many files\n")
    start = time.monotonic()
    p = run(repo, "--staged", "--msg", str(msg))
    elapsed = time.monotonic() - start
    assert p.returncode == 0 and "keepname: 0 finding(s)" in p.stdout, p.stdout + p.stderr
    # loose on purpose: seconds after the fix on any host, many minutes before it (one strip of the new text per line of the old one)
    assert elapsed < 120, f"keepname --staged took {elapsed:.0f} s on 8 synthetic files"


def test_file_scope_declarations_are_read_once_per_text(monkeypatch):
    import subreclint
    calls = []
    real = subreclint._read_global_types
    monkeypatch.setattr(subreclint, "_read_global_types", lambda text: calls.append(len(text)) or real(text))
    old = big_file(90, "Old_callee_name", functions=40)
    new = old.replace("*(s32 *)((u8 *)rec + 0xC) = Old_callee_name(i); /* PS1-layout */", "rec->wC = New_callee_name(i);")
    found = keepname.sign_changes(old, new, HDR, HDR)
    assert len(found) == 40 and all("sign: the store" in m for _f, m in found), found[:2]   # the check still reads every function
    assert len(calls) <= 3, calls                         # the file-scope text of each revision and the headers: not once per function


def test_global_types_gives_each_caller_its_own_dict():
    import subreclint
    text = "extern s32 *D_orchtools_a;\nvoid f(void) {\n}\n"
    first = subreclint.global_types(text)
    assert first == {"D_orchtools_a": "s32"} or "D_orchtools_a" in first
    first["local_only"] = "u8"
    assert "local_only" not in subreclint.global_types(text)


def test_only_changed_functions_are_parsed(monkeypatch):
    import subreclint
    built = []
    real = subreclint.Func

    class Counting(real):
        def __init__(self, name, *args, **kw):
            built.append(name)
            super().__init__(name, *args, **kw)
    monkeypatch.setattr(subreclint, "Func", Counting)
    old = big_file(91, "Old_callee_name", functions=40)
    one = "void Stg_rec_step_91_0007(Rec *rec) {"
    at = old.index(one)
    new = old[:at] + old[at:].replace("*(s32 *)((u8 *)rec + 0xC) = Old_callee_name(i); /* PS1-layout */", "rec->wC = New_callee_name(i);", 1)
    found = keepname.sign_changes(old, new, HDR, HDR)
    assert [f for f, _m in found] == ["Stg_rec_step_91_0007"], found
    assert built == ["Stg_rec_step_91_0007"] * 2, built   # its old and its new text; the 39 unchanged functions are not parsed
    built.clear()
    edited = old.replace("    rec->f1 = 2;", "    rec->f1 = 5;")
    assert keepname.sign_changes(old, edited, HDR, HDR) == []
    assert len(built) == 40, built                        # no raw view on a removed line: the old text of each, no new-revision parse


def _strip_c_loop(text):
    """The character loop strip_c used before m7-orchtools1 (the reference its one-pass regex must equal)."""
    import re
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j, n)
            if j < n and text[j] == c:
                j += 1
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    lines, cont = [], False
    for ln in "".join(out).split("\n"):
        if cont or ln.lstrip().startswith("#"):
            cont = ln.rstrip().endswith("\\")
            lines.append("")
        else:
            lines.append(ln)
    return "\n".join(lines)


STRIP_CASES = [
    "", "a /* b */ c", "a /*/ b */ c", "a /* open\nto the end", "x // line\ny", "x // last", 's = "a\\"b" + c;', "c = '\\'';", 'u = "open\nnext";',
    'v = "esc\\\nnext" z;', 'w = "tail\\', "q = 'x", '"/* not a comment */" /* "not a string" */ k', "// /* line\n*/ m", "/* // */ n",
    "#define A \"s\" \\\n  more\nint a;", "a / b; a /= 2; *p / *q", "'\"' \"'\" t", "\"\\\\\" u", "/**/v/***/w", "e = \"\"; f = '';\n# if 1\n", "/",
    "\"", "'", "\\", "a\\\"b\"c",
]


def test_strip_c_equals_the_loop_it_replaced():
    for text in STRIP_CASES:
        assert keepname.strip_c(text) == _strip_c_loop(text), text
    import random
    rnd = random.Random(7)
    for _ in range(3000):                                    # short random texts over the characters the scanner branches on
        text = "".join(rnd.choice("/*\"'\\\n#a ;") for _ in range(rnd.randrange(1, 24)))
        assert keepname.strip_c(text) == _strip_c_loop(text), repr(text)
    # named files, no walk of the tree (tests/test_orch_mergetests.py's guard: a ROOT glob makes a test file a scanner)
    names = ("src/main/game_800485E4.c", "src/main/game_800203A8.c", "src/main/game_8003BE40.c", "src/main/game_80017618.c",
             "tools/keepname.py", "tools/subreclint.py", "tools/claimslint.py", "tools/flowreport.py")
    for name in names:
        path = ROOT / name
        text = path.read_text(errors="replace")
        assert keepname.strip_c(text) == _strip_c_loop(text), str(path)
