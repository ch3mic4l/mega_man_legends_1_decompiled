"""tools/claimslint.py, the lint that keeps the docs/claims.md table in one piece: a clean table, text after it, the split the m7-famport3
review found (a blank line among the rows), cell counts with pipes in backticks or escaped, the `<!-- rename:keep -->` marker, and the
command line (exit 0 clean, 1 problems, 2 unreadable file). Nothing here needs game data."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / "tools" / "claimslint.py"
sys.path.insert(0, str(ROOT / "tools"))
import claimslint  # noqa: E402

HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"


def run(*args, cwd=ROOT):
    r = subprocess.run([sys.executable, str(TOOL), *args], capture_output=True, text=True, cwd=cwd)
    return r.returncode, r.stdout, r.stderr


def test_clean_table_with_text_after():
    assert claimslint.check(HEAD + "| lane1 | a | done |\n| lane3 | b | active |\n\n## Coordination\n\ntext\n") == []


def test_blank_line_splits_table():
    problems = claimslint.check(HEAD + "| lane1 | a | done |\n\n| lane3 | b | active |\n")
    assert len(problems) == 1 and "line 7" in problems[0] and "a blank line at line 6" in problems[0]


def test_text_line_splits_table():
    problems = claimslint.check(HEAD + "| lane1 | a | done |\nnote\n| lane3 | b | active |\n")
    assert len(problems) == 1 and "a line that is not a row" in problems[0]


def test_cell_counts():
    assert "2 cells" in claimslint.check(HEAD + "| lane1 | a |\n")[0]
    assert "4 cells" in claimslint.check(HEAD + "| lane1 | a | b | c |\n")[0]
    assert "empty state cell" in claimslint.check(HEAD + "| lane1 | a |  |\n")[0]


def test_pipes_in_code_and_escapes_are_not_borders():
    assert claimslint.check(HEAD + "| lane1 | `a | b` and x \\| y | done |\n") == []


def test_marker_and_unclosed_row():
    assert claimslint.check(HEAD + "| lane1 | a | done | <!-- rename:keep -->\n") == []
    assert "does not end" in claimslint.check(HEAD + "| lane1 | a | done\n")[0]


def test_missing_header_or_delimiter():
    assert "header" in claimslint.check("| lane1 | a | done |\n")[0]
    assert "followed by" in claimslint.check("| lane | scope | state |\n| lane1 | a | done |\n")[0]


def test_command_line(tmp_path):
    good, bad = tmp_path / "good.md", tmp_path / "bad.md"
    good.write_text(HEAD + "| lane1 | a | done |\n")
    bad.write_text(HEAD + "| lane1 | a | done |\n\n| lane3 | b | active |\n")
    assert run(str(good))[0] == 0
    rc, _, err = run(str(bad))
    assert rc == 1 and err.startswith("claimslint: ")
    assert run(str(tmp_path / "missing.md"))[0] == 2


def test_repository_file_is_clean():
    assert run()[0] == 0


# --- m7-orchtool1: --ours (mergetip.sh's union check) and --stale (report only) ---------------------------------------------------
def test_union_copies():
    ours = HEAD + "| lane1 | a | done |\n| lane3 | b | active |\n"
    assert claimslint.union_copies(ours + "| lane5 | c | open |\n", ours) == []
    p = claimslint.union_copies(ours + "| lane1 | a | done |\n", ours)
    assert len(p) == 1 and p[0].startswith("line 7: an exact copy of a row the ours side already has: | lane1 | a | done |")
    p = claimslint.union_copies(ours + "| lane5 | c | open |\n| lane5 | c | open |\n", ours)
    assert len(p) == 1 and "line 8: a row the union put in twice" in p[0]
    # a row ours itself holds twice may stay twice, not three times
    twice = ours + "| lane1 | a | done |\n"
    assert claimslint.union_copies(twice, twice) == [] and len(claimslint.union_copies(twice + "| lane1 | a | done |\n", twice)) == 1


def test_a_union_copy_above_the_header_is_found(tmp_path):
    """m7-orchtool1fix (review P2 #4): a three-way union where the incoming side adds a claim where master added one and repeats
    master's row above the header; both validators started below the header and found nothing."""
    base = HEAD + "| lane1 | a | done |\n"
    ours = base + "| lane1 | x | open |\n"
    theirs = "| lane1 | x | open |\n" + base + "| lane5 | y | open |\n"
    files = {}
    for name, text in (("base", base), ("ours", ours), ("theirs", theirs)):
        files[name] = tmp_path / name
        files[name].write_text(text)
    subprocess.run(["git", "merge-file", "--union", files["ours"], files["base"], files["theirs"]], check=True)
    union = files["ours"].read_text()
    assert union.count("| lane1 | x | open |") == 2 and union.index("| lane1 | x | open |") < union.index("| lane | scope |")
    assert any("line 1: row outside the table: above the" in p for p in claimslint.check(union))
    assert any("line 7: an exact copy of a row the ours side already has: | lane1 | x | open |" in p
               for p in claimslint.union_copies(union, ours))
    assert claimslint.check(HEAD.replace("# Claims", "| a | b | c |")) and claimslint.check("|x\n" + HEAD)
    assert claimslint.check(base) == []


def test_ours_on_the_command_line(tmp_path):
    ours, f = tmp_path / "ours.md", tmp_path / "claims.md"
    ours.write_text(HEAD + "| lane1 | a | done |\n")
    f.write_text(HEAD + "| lane1 | a | done |\n| lane1 | a | done |\n")
    code, _, err = run("--ours", str(ours), str(f))
    assert code == 1 and "an exact copy of a row the ours side already has" in err
    f.write_text(HEAD + "| lane1 | a | done |\n| lane1 | b | done |\n")
    assert run("--ours", str(ours), str(f))[0] == 0
    assert run("--ours", str(tmp_path / "missing.md"), str(f))[0] == 2


def g(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


def test_stale(tmp_path):
    """Rows not `released` whose task is done (--tasks) and named by a commit on master; the merge that brought it in is named."""
    r = tmp_path / "repo"
    r.mkdir()
    g(r, "init", "-q", "-b", "master")
    g(r, "config", "user.name", "Claimslint test")
    g(r, "config", "user.email", "claimslint@example.invalid")
    g(r, "commit", "-q", "--allow-empty", "-m", "init")
    g(r, "checkout", "-q", "-b", "lane")
    g(r, "commit", "-q", "--allow-empty", "-m", "[sym] m7-alpha r1: a rename")
    g(r, "commit", "-q", "--allow-empty", "-m", "[docs] m7-gamma r2: docs")
    g(r, "checkout", "-q", "master")
    g(r, "merge", "-q", "--no-ff", "-m", "Merge lane at x: alpha", "lane")
    g(r, "commit", "-q", "--allow-empty", "-m", "[tools] direct\n\nbody names m7-beta r1")
    (r / "docs").mkdir()
    (r / "docs/claims.md").write_text(HEAD + "| swfix | m7-alpha r1: names | review |\n"          # line 5: stale, via the merge
                                      "| swfix | m7-beta r1: tool | done |\n"                     # line 6: stale, on master directly
                                      "| swfix | m7-gamma r2: docs | released 11-21 |\n"         # released: not listed
                                      "| swfix | m7-delta r1: open | active |\n"                  # no commit: not listed
                                      "| swfix | m7-gamma r1: old attempt | review |\n"          # r1 not done, r2's commit not r1's
                                      "| swfix | m7-probe r1: x | active: needs m7-alpha r1 |\n"  # P3 #6: its own task is probe
                                      "| swfix | `func_1` (m7-beta r1) | open |\n"               # own task not told: unsure
                                      "| m7-alpha-r1 | tool | review |\n")                       # line 12: first cell, dash form
    (tmp_path / "tasks").write_text("mml-m7-alpha-r1 done\nm7-beta-r1 done  # short form\nmml-m7-gamma-r2 done\n"
                                    "mml-m7-delta-r1 done\nmml-m7-gamma-r1 running\nmml-m7-probe-r1 running\n")
    code, out, err = run("--stale", "--tasks", str(tmp_path / "tasks"), cwd=r)
    assert code == 0, err
    lines = out.splitlines()
    assert len(lines) == 5 and lines[-2].startswith("claimslint: --stale: 3 row(s) of done, merged tasks not marked released")
    assert lines[-1] == "claimslint: --stale: 1 row(s) not released whose own task cannot be told (unsure, left out)"
    assert lines[2].startswith("claimslint: stale: docs/claims.md:12: m7-alpha r1 done;")
    assert ":10:" not in out and ":11:" not in out
    assert lines[0].startswith("claimslint: stale: docs/claims.md:5: m7-alpha r1 done; named by ") and "[sym] m7-alpha r1" in lines[0]
    assert "first on master in " in lines[0] and "Merge lane at x: alpha" in lines[0]
    assert lines[1].startswith("claimslint: stale: docs/claims.md:6: m7-beta r1 done;") and lines[1].endswith("[tools] direct")
    assert (r / "docs/claims.md").read_text().count("review") == 3        # report only: nothing edited
    # a task servbot does not know (no --tasks entry) is never listed
    (tmp_path / "tasks").write_text("")
    assert run("--stale", "--tasks", str(tmp_path / "tasks"), cwd=r)[1].splitlines() == [
        "claimslint: --stale: 0 row(s) of done, merged tasks not marked released (report only, nothing edited)",
        "claimslint: --stale: 1 row(s) not released whose own task cannot be told (unsure, left out)"]
