"""tools/renamedocs.py: references to renamed files in docs/, rewritten once per range (m7-renametool20a). Real git repositories."""
import io
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gitrec  # noqa: E402
import renamedocs  # noqa: E402

BODY = "".join(f"int f{n}(void) {{ return {n}; }}\n" for n in range(20))
FILES = {
    "src/main/game_800485E4.c": "main\n" + BODY,
    "src/ovl/st05/text_80113E6C.c": "five\n" + BODY,
    "src/ovl/st0b/text_80101270.c": "b\n" + BODY,
    "src/ovl/st1a/text_80101270.c": "a\n" + BODY,              # overlay addresses overlap
    "src/ovl/st1c/text.c": "c\n" + BODY,
    "src/ovl/st1d/text.c": "d\n" + BODY,
}
MOVES = {
    "src/main/game_800485E4.c": "src/main/collide_hud.c",
    "src/ovl/st05/text_80113E6C.c": "src/ovl/st05/awards.c",
    "src/ovl/st0b/text_80101270.c": "src/ovl/st0b/boss_shots.c",
    "src/ovl/st1c/text.c": "src/ovl/st1c/museum.c",
}


def git(tree, *args):
    r = subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, capture_output=True, text=True)
    assert r.returncode == 0, r.stderr
    return r.stdout.strip()


def put(tree, files, message="c"):
    for rel, text in files.items():
        path = tree / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text if isinstance(text, bytes) else text.encode())
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", message)
    return git(tree, "rev-parse", "HEAD")


class Repo:
    def __init__(self, tree, docs, moves=MOVES, files=FILES):
        self.tree = tree
        git(tree, "init", "-q", "-b", "lane")
        self.base = put(tree, {**files, "docs/zz.md": "nothing\n", **docs})
        for old, new in moves.items():
            (tree / new).parent.mkdir(parents=True, exist_ok=True)
            git(tree, "mv", old, new)
        git(tree, "commit", "-qm", "renames", "--allow-empty")
        self.tip = git(tree, "rev-parse", "HEAD")

    def run(self, *flags, rng=None):
        out = io.StringIO()
        code = renamedocs.run(self.tree, rng or f"{self.base}..{self.tip}", write="--write" in flags, out=out)
        return code, out.getvalue()

    def read(self, rel="docs/a.md"):
        return (self.tree / rel).read_bytes().decode()


def rewritten(tmp_path, text, **kw):
    repo = Repo(tmp_path, {"docs/a.md": text}, **kw)
    code, out = repo.run("--write")
    return repo.read(), code, out


@pytest.mark.parametrize("old, new", [
    ("see `src/main/game_800485E4.c:120`.", "see `src/main/collide_hud.c:120`."),
    ("[x](../src/main/game_800485E4.c)", "[x](../src/main/collide_hud.c)"),
    ("st05/text_80113E6C.c, text_80113E6C.c.", "st05/awards.c, awards.c."),
    ("unit st1c/text is small", "unit st1c/museum is small"),
    ("`main:game_800485E4` and game_800485E4", "`main:collide_hud` and collide_hud"),
    ("asm/us/main/nonmatchings/game_800485E4/f.s", "asm/us/main/nonmatchings/collide_hud/f.s"),
    ("asm/us/st0b/nonmatchings/text_80101270/f.s", "asm/us/st0b/nonmatchings/boss_shots/f.s"),
    ("build/us/src/main/game_800485E4.c.o", "build/us/src/main/collide_hud.c.o"),
    ("st0b/text_80101270.c", "st0b/boss_shots.c"),
    ("game_800485E4.dbl.o game_800485E4.yaml", "collide_hud.dbl.o collide_hud.yaml"),
])
def test_references_are_rewritten(tmp_path, old, new):
    text, code, out = rewritten(tmp_path, old + "\n")
    assert (text, code) == (new + "\n", 0), out


@pytest.mark.parametrize("text", [
    "game_800485E4_old my_game_800485E4 game_800485E4x xgame_800485E4.c",            # inside a longer word
    "hard-m7-game_800485E4 game_800485E4-notes.md",
    "the text of the museum, and text",                                              # a plain stem is a word
    "st1a/text_80101270.c st1d/text.c",                                              # the files that kept their names
    "func_80113E6C D_80113E6C",
    "game_800485E4.objdump out/game_800485E4.patch game_800485E4.tried",             # outputs of past runs
])
def test_other_words_stay(tmp_path, text):
    got, code, out = rewritten(tmp_path, text + "\n")
    assert (got, code) == (text + "\n", 0), out


@pytest.mark.parametrize("word", ["text.c", "text_80101270.c", "text_80101270"])
def test_an_ambiguous_reference_is_left_for_review(tmp_path, word):
    got, code, out = rewritten(tmp_path, f"in {word} there\n")
    assert got == f"in {word} there\n" and code == 3 and f"review docs/a.md:1: {word} (could be " in out


@pytest.mark.parametrize("line", [
    "| `src/main/game_800485E4.c` | old | <!-- rename:keep -->",
    "`collide.c` (was `game_800485E4.c`)",
    "| `src/main/game_800485E4.c` | `src/main/collide_hud.c` | why |",
    "game_800485E4 is now collide_hud",
])
def test_a_line_that_records_the_rename_is_kept(tmp_path, line):
    got, code, out = rewritten(tmp_path, line + "\n")
    assert (got, code) == (line + "\n", 0) and "kept docs/a.md:1: " in out


@pytest.mark.parametrize("rel", ["docs/claims.md", "docs/claims-archive.md", "docs/naming-log.md", "docs/naming-log/st05.md",
                                 "docs/hard/hard-m7-x.md", "docs/hard-dwaudit.md", "docs/progress.csv", "docs/lane-rules-history.md",
                                 "docs/release-notes-1.0.md", "docs/release-audit-1.0.md", "docs/fakematch-census.md",
                                 "docs/g0-survey.md", "docs/d7-study.md", "docs/ruling-candidates.md", "tools/x.md"])
def test_records_and_files_outside_docs_are_not_read(tmp_path, rel):
    repo = Repo(tmp_path, {rel: "src/main/game_800485E4.c\n"})
    code, out = repo.run("--write")
    assert code == 0 and "game_800485E4" in repo.read(rel) and rel not in out


@pytest.mark.parametrize("rel", ["docs/hard.md", "docs/naming.md", "docs/naming/st05.md", "docs/commands/pc.md", "docs/key-facts.md"])
def test_living_documents_are_read(tmp_path, rel):
    repo = Repo(tmp_path, {rel: "src/main/game_800485E4.c\r\nlast"})
    assert repo.run("--write")[0] == 0 and repo.read(rel) == "src/main/collide_hud.c\r\nlast"


def test_dry_run_lists_every_change_and_writes_nothing_and_a_second_run_changes_nothing(tmp_path):
    repo = Repo(tmp_path, {"docs/a.md": "x\ngame_800485E4 st1c/text\n", "docs/b.md": "text_80113E6C\n"})
    code, out = repo.run()
    assert code == 0 and [line for line in out.splitlines() if line.startswith("change")] == [
        "change docs/a.md:2: game_800485E4 -> collide_hud", "change docs/a.md:2: st1c/text -> st1c/museum",
        "change docs/b.md:1: text_80113E6C -> awards"]
    assert "3 reference(s) in 2 file(s) to rewrite (dry run)" in out and git(tmp_path, "status", "--porcelain") == ""
    assert repo.run("--write")[0] == 0
    first = git(tmp_path, "diff")
    assert first
    git(tmp_path, "commit", "-qam", "docs")
    code, out = repo.run("--write")
    assert code == 0 and "; 0 reference(s) in 0 file(s) rewritten" in out and git(tmp_path, "status", "--porcelain") == ""


# --- (a) identity: each endpoint decides ------------------------------------------------------------------------------------------

def test_each_endpoint_selects_the_renames(tmp_path):
    repo = Repo(tmp_path, {"docs/a.md": "game_800485E4 text_80113E6C\n"}, moves={"src/main/game_800485E4.c": "src/main/collide_hud.c"})
    first = repo.tip
    git(tmp_path, "mv", "src/ovl/st05/text_80113E6C.c", "src/ovl/st05/awards.c")
    git(tmp_path, "commit", "-qm", "second")
    changed = lambda rng: [line.split(": ", 1)[1] for line in repo.run(rng=rng)[1].splitlines() if line.startswith("change")]
    main, awards = "game_800485E4 -> collide_hud", "text_80113E6C -> awards"
    assert changed(f"{repo.base}..{first}") == [main]
    assert changed(f"{repo.base}..HEAD") == [main, awards]
    assert changed(f"{first}..HEAD") == [awards]


# --- (b), (f) states that are no clean run ----------------------------------------------------------------------------------------

def test_untrusted_renames_are_gaps(tmp_path):
    files = {"src/a/one_80000001.c": BODY, "src/a/two_80000002.c": "2\n" + BODY, "src/a/x_80000003.c": "3\n" + BODY}
    repo = Repo(tmp_path, {"docs/a.md": "one_80000001 two_80000002 x_80000003\n"}, files=files,
                moves={"src/a/two_80000002.c": "src/a/two.c", "src/a/x_80000003.c": "src/a/ex.c"})
    git(tmp_path, "mv", "src/a/one_80000001.c", "src/b.c")
    (tmp_path / "src/b.c").write_text(BODY + "int more;\n")
    tip = put(tmp_path, {}, "moved and edited")
    git(tmp_path, "mv", "src/a/ex.c", "src/a/later.c")
    put(tmp_path, {"src/a/two_80000002.c": "back\n"})
    code, out = repo.run("--write", rng=f"{repo.base}..{tip}")
    assert code == 1 and repo.read() == "one_80000001 two_80000002 x_80000003\n"
    for why in ("another folder and only", "the old path exists again", "the new path is gone"):
        assert out.count(why) == 1, out


def test_a_name_that_is_another_files_old_name_is_a_gap():
    change = lambda old, new: gitrec.Change("R", 100, old, new)
    a, b, c = "src/a_80000001.c", "src/b_80000002.c", "src/c.c"
    r = renamedocs.Renames([change(a, b), change(b, c)], [a, b], {b, c})
    assert r.new == {} and len(r.gaps) == 2


def test_an_unreadable_document_is_a_gap(tmp_path):
    repo = Repo(tmp_path, {"docs/a.md": b"\xff game_800485E4\n", "docs/b.md": "game_800485E4\n"})
    (tmp_path / "docs/link.md").symlink_to("b.md")
    put(tmp_path, {})
    code, out = repo.run("--write")
    assert code == 1 and "GAP: docs/a.md: not read" in out and "GAP: docs/link.md: not read (a symbolic link)" in out
    assert repo.read("docs/b.md") == "collide_hud\n"
    (tmp_path / "docs/b.md").unlink()
    assert "GAP: docs/b.md: not read" in repo.run()[1]


@pytest.mark.parametrize("rng", ["HEAD", "HEAD...HEAD", "..HEAD", "HEAD..", "-x..HEAD", "a b..HEAD", "nope..HEAD"])
def test_a_bad_range_is_refused(tmp_path, rng, capsys):
    repo = Repo(tmp_path, {})
    assert repo.run(rng=rng)[0] == 2 and capsys.readouterr().err.startswith("renamedocs: ")


@pytest.mark.parametrize("form", ["{base}..{tip}", "{base10}..{tip10}", "first..lane", "HEAD~1..HEAD", "v1.0..HEAD"])
def test_accepted_range_forms(tmp_path, form):
    repo = Repo(tmp_path, {"docs/a.md": "game_800485E4\n"})
    git(tmp_path, "branch", "first", repo.base)
    git(tmp_path, "tag", "v1.0", repo.base)
    rng = form.format(base=repo.base, tip=repo.tip, base10=repo.base[:10], tip10=repo.tip[:10])
    code, out = repo.run(rng=rng)
    assert code == 0 and f"{repo.base[:12]}..{repo.tip[:12]}; 1 reference(s)" in out


def test_endpoints_out_of_order_and_a_tip_off_this_branch_are_refused(tmp_path, capsys):
    repo = Repo(tmp_path, {})
    assert repo.run(rng=f"{repo.tip}..{repo.base}")[0] == 2
    git(tmp_path, "checkout", "-q", "-b", "other")
    off = put(tmp_path, {"x": "1"})
    git(tmp_path, "checkout", "-q", "lane")
    assert repo.run(rng=f"{repo.base}..{off}")[0] == 2
    assert capsys.readouterr().err.count("is not an ancestor of") == 2


def test_write_refuses_uncommitted_documents(tmp_path, capsys):
    repo = Repo(tmp_path, {"docs/a.md": "game_800485E4\n"})
    (tmp_path / "docs/zz.md").write_text("edited\n")
    assert repo.run()[0] == 0
    assert repo.run("--write")[0] == 2 and "uncommitted changes" in capsys.readouterr().err and repo.read() == "game_800485E4\n"


# --- (c) each git child -----------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("child", ["rev-parse", "status", "diff", "ls-tree", "ls-files"])
def test_a_failing_git_child_stops_the_run(tmp_path, child, monkeypatch, capsys):
    repo = Repo(tmp_path, {"docs/a.md": "game_800485E4\n"})
    real = gitrec.git

    def fake(cwd, *args, **kw):
        if args[0] == child:
            raise gitrec.GitRecordError(f"git {child} exited 128: x")
        return real(cwd, *args, **kw)
    monkeypatch.setattr(gitrec, "git", fake)
    assert repo.run("--write")[0] == 2
    assert f"renamedocs: git {child} exited 128" in capsys.readouterr().err and repo.read() == "game_800485E4\n"


def test_a_failing_ancestor_test_stops_the_run(tmp_path, monkeypatch, capsys):
    repo = Repo(tmp_path, {"docs/a.md": "game_800485E4\n"})

    def fail(*_a, **_k):
        raise gitrec.GitRecordError("git merge-base --is-ancestor exited 128: x")
    monkeypatch.setattr(gitrec, "is_ancestor", fail)
    assert repo.run("--write")[0] == 2 and "merge-base" in capsys.readouterr().err and repo.read() == "game_800485E4\n"
