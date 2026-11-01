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
