"""tools/routelint.py: the inherited-forge header line, the end check and the frames bound of route entries, on a small manifest in a temp git tree."""
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import routelint as rl  # noqa: E402

ENTRIES = [
    {"id": "card-new", "frames": 100, "card": {"generate": True, "at": "pass:90", "files": ["a"]}},                       # an earned card: no forge
    {"id": "card-forged", "start": "card-new", "frames": 50, "card": {"generate": True, "equipment": "uptown_nolife", "chapter": 2}},
    {"id": "leg1", "start": "card-forged", "frames": 400, "press_file": "config/leg1.press", "checks": [{"pass": 390, "facts": {"stage": 3}}]},
    {"id": "card-leg1", "start": "card-forged", "frames": 250, "press_file": "config/leg1.press", "checks": [{"pass": 240, "facts": {}}],
     "card": {"generate": True, "set_flags": [0x604]}},
    {"id": "leg2", "start": "card-leg1", "frames": 900, "press_file": "config/leg2.press", "checks": [{"pass": 300, "facts": {}}]},
    {"id": "plain", "frames": 300, "press_file": "config/plain.press", "checks": [{"pass": 300, "facts": {}}]},
]
LEG1 = "# m7-x: leg 1\n# Card: fresh\ncd:9+400 START,6\npass:100 UP,6\npass:380 CROSS,4\n"
LEG2 = "# m7-x: leg 2\n# Inherited forges: card-leg1 (set_flags); card-forged (chapter, equipment)\npass:120 UP,6\npass:880 CROSS,4\n"
PLAIN = "pass:10 UP,6\npass:350 DOWN,6\n"


@pytest.fixture
def tree(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / rl.MANIFEST).write_text(yaml.safe_dump({"version": 1, "milestones": ENTRIES}))
    for name, text in (("leg1", LEG1), ("leg2", LEG2), ("plain", PLAIN)):
        (tmp_path / f"config/{name}.press").write_text(text)
    return tmp_path


def git(tree, *args):
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True, capture_output=True)


def test_inherited_forges_follow_the_start_chain_nearest_first():
    by_id = {e["id"]: e for e in ENTRIES}
    assert rl.inherited(by_id["leg2"], by_id) == [("card-leg1", ["set_flags"]), ("card-forged", ["chapter", "equipment"])]
    assert rl.inherited(by_id["leg1"], by_id) == [("card-forged", ["chapter", "equipment"])] and rl.inherited(by_id["plain"], by_id) == []
    assert rl.inherited({"id": "x", "start": "x"}, {"x": {"id": "x", "start": "x"}}) == []        # a loop ends
    lines = rl.expected_lines(ENTRIES)
    assert lines == {"config/leg1.press": "# Inherited forges: card-forged (chapter, equipment)",
                     "config/leg2.press": "# Inherited forges: card-leg1 (set_flags); card-forged (chapter, equipment)",
                     "config/plain.press": "# Inherited forges: none"}


def test_findings_of_each_rule(tree):
    found = rl.lint(ENTRIES, {e["id"] for e in ENTRIES}, tree)
    assert [(r, f, n) for r, f, n, _ in found] == [("F1", "config/leg1.press", 1), ("E1", "config/leg2.press", 4), ("F1", "config/plain.press", 1),
                                                    ("B1", "config/plain.press", 2)]
    assert 'lacks the line "# Inherited forges: card-forged (chapter, equipment)"' in found[0][3]
    assert "last check is at pass 300, its last press at pass 880" in found[1][3] and "beyond the frames" in found[3][3] and "350" in found[3][3]
    # card-leg1 stops the shared file at its own frames on purpose: neither [B1] nor [E1] (its last press inside 250 frames is at 100)
    assert not [x for x in found if "card-leg1" in x[3]]
    assert rl.lint(ENTRIES, {"leg2"}, tree) == [found[1]]


def test_a_wrong_or_doubled_line_and_the_end_slack(tree):
    (tree / "config/leg1.press").write_text(LEG1.replace("# Card: fresh", "# Inherited forges: none"))
    f = rl.lint(ENTRIES, {"leg1"}, tree)
    assert [(x[0], x[2]) for x in f] == [("F1", 2)] and 'says "# Inherited forges: none", the manifest' in f[0][3]
    (tree / "config/leg1.press").write_text("# Inherited forges: none\n" + LEG1.replace("# Card: fresh", "# Inherited forges: none"))
    assert "2 \"# Inherited forges:\" lines" in rl.lint(ENTRIES, {"leg1"}, tree)[0][3]
    near = [dict(e, checks=[{"pass": 880 - rl.END_SLACK}]) if e["id"] == "leg2" else e for e in ENTRIES]
    assert rl.lint(near, {"leg2"}, tree) == []
    assert [x[0] for x in rl.lint([dict(e, checks=[]) if e["id"] == "leg2" else e for e in ENTRIES], {"leg2"}, tree)] == ["E1"]
    (tree / "config/leg2.press").unlink()
    assert "cannot read its press file" in rl.lint(ENTRIES, {"leg2"}, tree)[0][3]


def test_fix_writes_the_line_once_and_keeps_the_presses(tree):
    assert rl.lint(ENTRIES, {"leg1", "plain"}, tree, fix=True)[0][0] == "B1"                    # only what --fix cannot write is left
    assert (tree / "config/leg1.press").read_text() == LEG1.replace("# Card: fresh\n", "# Card: fresh\n# Inherited forges: card-forged (chapter, equipment)\n")
    assert (tree / "config/plain.press").read_text() == "# Inherited forges: none\n" + PLAIN
    again = (tree / "config/leg1.press").read_text()
    rl.lint(ENTRIES, {"leg1"}, tree, fix=True)
    assert (tree / "config/leg1.press").read_text() == again
    (tree / "config/leg1.press").write_text(again.replace("card-forged (chapter, equipment)", "none"))
    rl.lint(ENTRIES, {"leg1"}, tree, fix=True)
    assert (tree / "config/leg1.press").read_text() == again                                    # a stale line is replaced in place


def test_range_chooses_what_changed_and_the_exit_codes(tree, capsys):
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    assert rl.main(["--range", "HEAD"], tree) == 0 and capsys.readouterr().out == "routelint: 0 findings in 0 entries\n"
    (tree / "config/leg1.press").write_text(LEG1 + "pass:395 UP,4\n")                           # a press file changes: both its entries are checked
    assert rl.main(["--range", "HEAD"], tree) == 1
    out = capsys.readouterr().out.splitlines()
    assert out[0].startswith("routelint: [F1] config/leg1.press:1: the header lacks") and out[-1] == "routelint: 1 finding in 2 entries"
    git(tree, "commit", "-qam", "press")
    new = ENTRIES + [{"id": "leg3", "start": "leg2", "frames": 50, "press_file": "config/plain.press", "checks": [{"pass": 50}]}]
    (tree / rl.MANIFEST).write_text(yaml.safe_dump({"version": 1, "milestones": new}))          # a manifest entry appears
    assert rl.main(["--range", "HEAD"], tree) == 1
    out = capsys.readouterr().out
    assert "config/plain.press" in out and "leg1.press" not in out and out.endswith("in 1 entry\n")
    git(tree, "commit", "-qam", "entry")
    assert rl.main(["--range", "HEAD~2", "HEAD"], tree) == 1 and capsys.readouterr().out.endswith("in 3 entries\n")
    assert rl.main(["--range", "HEAD", "--fix"], tree) == 0
    assert rl.main(["--all", "--fix"], tree) == 1 and "[E1]" in capsys.readouterr().out          # the headers are written, the rest is left to a person
    assert rl.main(["--entry", "leg1"], tree) == 0 and rl.main(["--entry", "nope"], tree) == 2
    (tree / rl.MANIFEST).write_text("milestones: 3\n")
    assert rl.main(["--all"], tree) == 2


def test_report_range_reads_the_first_review_range_line():
    assert rl.report_range("x\nReview range: `10fa3a934^..621a2ee45` (two commits)\nReview range a..b\n") == ("10fa3a934^", "621a2ee45")
    assert rl.report_range("## Review range\nf3170446e..44b24e6b1\n") is None          # the heading line holds no range
    assert rl.report_range("Requested review range: `761c6e58b..5732c88aa`.\n") == ("761c6e58b", "5732c88aa")
    assert rl.report_range("nothing here\n") is None


def test_r1_the_range_must_cover_the_reports_review_range(tree, capsys):
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    for n in (1, 2):
        (tree / "config/leg2.press").write_text(LEG2 + f"# edit {n}\n")
        git(tree, "commit", "-qam", f"edit {n}")
    rep = tree / "report.md"
    rep.write_text("# report\n\nReview range: `HEAD~2..HEAD`.\nSTATUS: DONE\n")

    def r1(*args):
        rl.main(["--range", *args, "--report", str(rep)], tree)                       # the exit code also counts leg2's own [E1]
        return [x for x in capsys.readouterr().out.splitlines() if "[R1]" in x or "note:" in x]
    assert r1("HEAD~2", "HEAD") == []
    assert r1("HEAD~2") == []                           # up to the working tree covers the tip
    lines = r1("HEAD~1", "HEAD")                                                       # starts after the review's BASE
    assert lines == [f"routelint: [R1] {rep}:3: --range starts at HEAD~1, after the review range's BASE HEAD~2: run `--range HEAD~2 HEAD`"]
    lines = r1("HEAD~2", "HEAD~1")                                                     # stops before its tip
    assert len(lines) == 1 and "--range stops at HEAD~1, before the review range's tip HEAD" in lines[0]
    rep.write_text("# report\n## Review range\nno range\n")
    lines = r1("HEAD~1")
    assert len(lines) == 1 and "names no review range" in lines[0]
    rep.write_text("Review range nope1..nope2\n")
    lines = r1("HEAD~1")
    assert len(lines) == 1 and "cannot resolve" in lines[0]
    assert rl.main(["--all", "--report", str(rep)], tree) == 2
