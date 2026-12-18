"""tools/filecut.py: a file cut out of another keeps its moved functions' lint identity in extentlint and xdeclcheck ranges; an edited, copied
or new function there is still judged. (formlint's case: tests/test_formlint.py.) Throwaway git repositories; no game data."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

KEPT = "void kept(void) {\n    h(1);\n}\n"
MOVED = ("extern u8 D_80100000;\nvoid dup(s32 a);\nvoid dup(s32 a);\n"
         "void moved(void) {\n    Math_round_fixed_to_s16((s32 *)&x, (s16 *)&y);\n}\n")        # a finding in the body itself, check 3e
OLD, NEW, PEER = "src/ovl/st99/text.c", "src/ovl/st99/text_2.c", "src/ovl/st99/peer.c"


def tool(name, *args, cwd):
    r = subprocess.run([sys.executable, str(ROOT / "tools" / name), *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout + r.stderr


@pytest.fixture
def repo(tmp_path):
    def git(*a):
        return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *a], cwd=tmp_path, check=True, capture_output=True,
                              text=True).stdout.strip()

    def commit(files):
        for p, text in files.items():
            (tmp_path / p).parent.mkdir(parents=True, exist_ok=True)
            (tmp_path / p).write_text(text)
        git("add", "-A")
        git("commit", "-qm", "c")
        return git("rev-parse", "HEAD")
    git("init", "-q")
    (tmp_path / "include").mkdir()
    (tmp_path / "include/x.h").write_text("\n")
    return tmp_path, commit


def both(d, a, b):
    """The exit codes and the output of the two range lints."""
    e, eo = tool("extentlint.py", "--range", a, b, cwd=d)
    x, xo = tool("xdeclcheck.py", "--base", a, "--head", b, cwd=d)
    return e, x, eo + xo


def test_a_moved_unchanged_function_is_not_new(repo):
    d, commit = repo
    a = commit({OLD: KEPT + MOVED, PEER: "extern u16 D_80100000;\n"})
    e, x, out = both(d, a, commit({OLD: KEPT, NEW: MOVED}))
    assert (e, x) == (0, 0), out


def test_an_edited_moved_function_is_judged(repo):
    d, commit = repo
    a = commit({OLD: KEPT + MOVED})
    e, _, out = both(d, a, commit({OLD: KEPT, NEW: MOVED.replace("&y);", "&z);")}))
    assert e == 1 and "LINT " + NEW in out


def test_a_duplicate_declaration_the_cut_adds_is_judged(repo):
    d, commit = repo
    a = commit({OLD: KEPT + MOVED})
    e, x, out = both(d, a, commit({OLD: KEPT, NEW: "void dup(s32 a);\n" + MOVED}))
    assert (e, x) == (1, 1) and "dup: declared 3 times" in out


def test_a_copy_of_a_function_the_old_file_keeps_is_judged(repo):
    d, commit = repo
    kept = "void kept(void) {\n    Math_round_fixed_to_s16((s32 *)&x, (s16 *)&y);\n}\n"
    a = commit({OLD: kept + "void moved(void) {\n    h(1);\n}\n"})
    e, _, out = both(d, a, commit({OLD: kept, NEW: kept + "void moved(void) {\n    h(1);\n}\n"}))
    assert e == 1 and "LINT " + NEW in out


def test_a_new_file_that_took_nothing_is_judged_whole(repo):
    d, commit = repo
    a = commit({OLD: KEPT + MOVED.replace("moved", "gone")})
    e, _, out = both(d, a, commit({OLD: KEPT, NEW: MOVED}))
    assert e == 1 and "LINT " + NEW in out


@pytest.mark.parametrize("new", ["void kept(void) {\n}\n", "void kept(void);\n"])
def test_a_new_signature_of_a_function_the_old_file_keeps_is_judged(repo, new):
    """The text to compare with declares nothing for a function left out of it: no `void kept(void)` to inherit from."""
    d, commit = repo
    kept, moved = "s32 kept(s32 a) {\n    return a;\n}\n", "void moved(void) {\n    h(1);\n}\n"
    a = commit({OLD: kept + moved})
    _, x, out = both(d, a, commit({OLD: kept, NEW: new + moved}))
    assert x == 1 and any(NEW in line and "kept" in line and "inherited" not in line for line in out.splitlines()), out


def test_a_marker_above_a_function_left_out_does_not_pass_to_the_next():
    import fakematch
    import filecut
    text = "extern u8 x;\n/* FAKEMATCH(split): why */\ns32 kept(s32 a) {\n    return a;\n}\nvoid moved(void) {\n}\n"
    only = filecut._only(text, {"moved"})
    assert only == "extern u8 x;\n\n\n\n\nvoid moved(void) {\n}\n" and not fakematch.marked(only)
