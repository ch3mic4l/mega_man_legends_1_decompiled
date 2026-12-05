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
    assert rl.main(["--range", "HEAD"], tree) == 0 and capsys.readouterr().out == "routelint: advisory: no finding is not proof; the reviewer and the gate decide\nroutelint: 0 findings in 0 entries\n"
    (tree / "config/leg1.press").write_text(LEG1 + "pass:395 UP,4\n")                           # a press file changes: both its entries are checked
    assert rl.main(["--range", "HEAD"], tree) == 1
    out = capsys.readouterr().out.splitlines()
    assert out[0].startswith("routelint: advisory:") and out[1].startswith("routelint: [F1] config/leg1.press:1: the header lacks") and out[-1] == "routelint: 1 finding in 2 entries"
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
    assert rl.report_range("Review range: 1ab2c3d4e..10ab77b6a.\n") == ("1ab2c3d4e", "10ab77b6a")      # uptown1's report: the full stop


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


# [F2]: ftslow2's review (2026-11-17) found key2/key3's header prose still claiming the Woods 0x604 forge over a computed "none".
FTSLOW2_KEY2 = ("# Chapter step: 6 -> 6.\n# m7-segroute71-r1 presses; start card-lake-earned-mb-key1 (m7-pcplay68).\n"
                "# Inherited Woods 0x604 forge via card-lake-earned-machine-buster; no new forge.\n"
                "# Normal Continue/save-copy chain; docs/pc-playthrough-segroute71.md.\n# Inherited forges: none\ncd:9+400 START,6\n")
FTSLOW2_FIXED = FTSLOW2_KEY2.replace("# Inherited Woods 0x604 forge via card-lake-earned-machine-buster; no new forge.",
                                     "# No forge inherited: the start chain reaches new_game through generated cards only (the Woods 0x604 forge "
                                     "via card-lake-earned-machine-buster is history, no longer in this ancestry); no new forge.")


def test_forge_claims_read_clause_by_clause():
    def kinds(text):
        return [k for _, k, _ in rl.forge_claims([(1, text)])]
    assert kinds("Inherited Woods 0x604 forge via card-x; no new forge.") == ["some"]
    assert kinds("No forge inherited: the start chain reaches new_game; the Woods 0x604 forge via card-x is history.") == ["none"]
    assert kinds("Buster, no damage cut, no new forge (the Woods 0x604 forge is inherited).") == ["some"]
    assert kinds("Inherited forge: the Woods 0x604 forge stays in this card's ancestry (via card-x: not by inputs).") == ["some"]
    assert kinds("master's earned road chain; before it: card-x's forged loadout and flag 0x604, both retired.") == []
    assert kinds("No join card, no override, no new forge. Nothing from the disc.") == []        # no new forge is not "none inherited"
    assert kinds("P-S75: input-earned Woods via card-x; no forge on this chain.") == ["none"]
    assert kinds("The ancestry still holds master's card-y (release entry z).") == ["some"]


def test_f2_forge_prose_against_the_ancestry(tree):
    (tree / "config/plain.press").write_text(FTSLOW2_KEY2 + PLAIN)                       # ancestry none, prose claims one: the real case
    found = [x for x in rl.lint(ENTRIES, {"plain"}, tree) if x[0] == "F2"]
    assert [(r, f, n) for r, f, n, _ in found] == [("F2", "config/plain.press", 3)]
    assert 'prose says "Inherited Woods 0x604 forge via card-lake-earned-machine-buster;"' in found[0][3] and "has no forging ancestor" in found[0][3]
    (tree / "config/plain.press").write_text(FTSLOW2_FIXED + PLAIN)                       # the ftslow2fix wording: clean
    assert not [x for x in rl.lint(ENTRIES, {"plain"}, tree) if x[0] == "F2"]
    # the reverse: "No forge inherited" over a chain that forges (leg2 stands on card-leg1 and card-forged)
    (tree / "config/leg2.press").write_text("# m7-x: leg 2\n# No forge inherited; no new forge.\n" + LEG2.split("\n", 1)[1])
    found = [x for x in rl.lint(ENTRIES, {"leg2"}, tree) if x[0] == "F2"]
    assert len(found) == 1 and found[0][2] == 2 and "the start chain forges: card-leg1 (set_flags); card-forged (chapter, equipment)" in found[0][3]
    (tree / "config/leg2.press").write_text("# m7-x: leg 2\n# Inherited forge: card-leg1's flag (not by inputs).\n" + LEG2.split("\n", 1)[1])
    assert not [x for x in rl.lint(ENTRIES, {"leg2"}, tree) if x[0] == "F2"]


def test_f2_in_a_manifest_evidence_note(tree):
    entries = [dict(e) for e in ENTRIES]
    entries[5]["evidence"] = "docs/x.md (m7-pcplay57): boat fight won; inherited Woods 0x604 forge via card-lake-earned-machine-buster; no new forge"
    entries[4]["evidence"] = "docs/y.md: inherits no forge"
    (tree / rl.MANIFEST).write_text(yaml.safe_dump({"version": 1, "milestones": entries}, sort_keys=False))
    found = [x for x in rl.lint(entries, {"plain", "leg2"}, tree) if x[0] == "F2"]
    assert [(f, x.split(":")[0]) for _, f, _, x in found] == [(rl.MANIFEST, "entry leg2"), (rl.MANIFEST, "entry plain")]
    lines = (tree / rl.MANIFEST).read_text().splitlines()
    assert all(lines[n - 1].lstrip().startswith("evidence:") for _, _, n, _ in found)


def test_v1_evidence_lines_in_headers_notes_and_range_docs(tree, capsys):
    log = tree / "build/probe.log"
    log.parent.mkdir()
    # segroute102's review: phase 1 takes two hits (112 -> 64 at 9772, 64 -> 16 at 19336), then the canteen (16 -> 64 at 19486)
    log.write_text("jev 1 mode=replay backend=pc\n" + "".join(f"S pass={p} hp={h} hp_max=112 buster_attack=3\n" for p, h in
                   ((9600, 112), (9770, 112), (9772, 64), (19334, 64), (19336, 16), (19486, 64))) + "end pass=19500 hp=64\n")
    (tree / "config/plain.press").write_text("# Evidence: build/probe.log passes 9600-19400: hits=1\n# Inherited forges: none\n" + PLAIN)
    found = [x for x in rl.lint(ENTRIES, {"plain"}, tree) if x[0] == "V1"]
    assert found == [("V1", "config/plain.press", 1, "`hits=1`: build/probe.log has 2 hits in passes 9600-19400")]
    (tree / "config/plain.press").write_text("# Evidence: build/probe.log passes 9600-19400: hits=2 hp@19336=16\n# Inherited forges: none\n" + PLAIN)
    assert not [x for x in rl.lint(ENTRIES, {"plain"}, tree) if x[0] == "V1"]
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    (tree / "docs").mkdir()
    (tree / "docs/route.md").write_text("Phase 1's only hit.\n\nEvidence: build/probe.log passes 9600-19400: hits=1 buster_attack=5\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "doc")
    assert rl.main(["--range", "HEAD~1", "HEAD"], tree) == 1
    out = capsys.readouterr().out
    assert "[V1] docs/route.md:3: `hits=1`" in out and "[V1] docs/route.md:3: `buster_attack=5`: build/probe.log has buster_attack=3" in out


def test_imported_findings_name_their_merge_and_r2_the_committed_tip(tree, capsys):
    git(tree, "init", "-q", "-b", "main")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    git(tree, "checkout", "-qb", "lane")
    (tree / "config/leg1.press").write_text(LEG1 + "# own edit\n")                     # the lane's own commit: leg1 has its own [F1]
    git(tree, "commit", "-qam", "own")
    git(tree, "checkout", "-q", "main")
    (tree / "config/plain.press").write_text(PLAIN + "pass:20 UP,2\n")                # master's commit: plain's [F1] comes in by the merge
    git(tree, "commit", "-qam", "theirs")
    git(tree, "checkout", "-q", "lane")
    git(tree, "merge", "-q", "--no-edit", "-m", "Merge main into lane", "main")
    rep = tree / "report.md"
    rep.write_text("Review range: `main~1..lane`.\nSTATUS: DONE\n")
    rl.main(["--range", "main~1", "HEAD", "--report", str(rep)], tree)
    out = capsys.readouterr().out.splitlines()
    leg1 = [x for x in out if "[F1] config/leg1.press" in x]
    plain = [x for x in out if "[F1] config/plain.press" in x]
    assert leg1 and "imported" not in leg1[0]
    assert plain and '(imported via merge ' in plain[0] and '"Merge main into lane"' in plain[0]
    assert not [x for x in out if "[R2]" in x]
    (tree / "config/leg1.press").write_text(LEG1 + "# own edit\n# not committed\n")
    rl.main(["--range", "main~1", "HEAD~1", "--report", str(rep)], tree)
    r2 = [x for x in capsys.readouterr().out.splitlines() if "[R2]" in x]
    assert len(r2) == 2 and "uncommitted changes (config/leg1.press)" in r2[0] and "--range stops at HEAD~1" in r2[1]


@pytest.mark.parametrize("doc", ["docs/Route Notes.md", "docs/rôute \"x\".md"])
def test_a_changed_doc_or_press_file_with_a_space_or_non_ascii_name_is_linted(tree, capsys, doc):
    # m7-retrolint4fix2 review, finding 3: the name list was split on whitespace (and left in Git's C quoting), so the file dropped out
    (tree / "build").mkdir()
    (tree / "build/probe.log").write_text("S pass=10 stage=5\nS pass=20 stage=5\nend pass=20 stage=5\n")
    entries = ENTRIES + [{"id": "spaced", "frames": 300, "press_file": "config/my leg.press", "checks": [{"pass": 300, "facts": {}}]}]
    (tree / rl.MANIFEST).write_text(yaml.safe_dump({"version": 1, "milestones": entries}))
    (tree / "config/my leg.press").write_text("# Inherited forges: none\n" + PLAIN)
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    (tree / doc).parent.mkdir(exist_ok=True)
    (tree / doc).write_text("Evidence: build/probe.log: stage=6\n")
    (tree / "config/my leg.press").write_text("# Evidence: build/probe.log: stage=7\n# Inherited forges: none\n" + PLAIN)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "a false claim in each")
    assert rl.main(["--range", "HEAD~1", "HEAD"], tree) == 1
    out = capsys.readouterr().out
    assert f"[V1] {doc}:1: `stage=6`: build/probe.log has stage=5" in out
    assert "[V1] config/my leg.press:1: `stage=7`: build/probe.log has stage=5" in out
    assert "finding" in out and "in 1 entry" in out                                    # the spaced press file's entry was chosen
    git(tree, "rm", "-q", doc)                                                          # a deletion is no finding: the tree decides
    git(tree, "commit", "-qm", "drop the doc")
    rl.main(["--range", "HEAD~2", "HEAD"], tree)
    assert doc not in capsys.readouterr().out


def test_a_doc_or_press_file_outside_the_tree_is_never_read(tree, capsys):
    # m7-retrolint4fix2 review, finding 4: a tracked symlink (or an absolute press name) supplied bytes that change apart from the commit
    outside = tree.parent / f"{tree.name}-outside.md"
    outside.write_text("no claim here\n")
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    (tree / "docs").mkdir()
    (tree / "docs/link.md").symlink_to(outside)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "a doc link")
    assert rl.main(["--range", "HEAD~1", "HEAD"], tree) == 1
    assert "[V1] docs/link.md:1: cannot read the changed document (docs/link.md resolves outside the tree" in capsys.readouterr().out
    entries = [{**ENTRIES[-1], "press_file": str(outside)}]
    found = rl.lint(entries, {"plain"}, tree)
    assert found[0][0] == "F1" and "resolves outside the tree" in found[0][3]


def test_range_docs_are_read_at_the_range_tip_from_another_checkout(tree, capsys):
    """design2skip1 review #5: a doc that exists only at --range's HEAD (linted from a checkout of another commit) is read there,
    not reported as unreadable; a symlink at that revision is still never followed."""
    (tree / "build").mkdir()
    (tree / "build/probe.log").write_text("S pass=10 stage=5\nend pass=10 stage=5\n")
    git(tree, "init", "-q", "-b", "main")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    git(tree, "checkout", "-qb", "note")
    (tree / "docs").mkdir()
    (tree / "docs/note.md").write_text("Evidence: build/probe.log: stage=6\n")
    (tree / "docs/link.md").symlink_to(tree / "build/probe.log")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "a note only this branch has")
    git(tree, "checkout", "-q", "main")
    assert not (tree / "docs/note.md").exists()
    assert rl.main(["--range", "main", "note"], tree) == 1
    out = capsys.readouterr().out
    assert "[V1] docs/note.md:1: `stage=6`: build/probe.log has stage=5" in out
    assert "cannot read the changed document" not in out.split("docs/link.md")[0]
    assert "[V1] docs/link.md:1: cannot read the changed document (docs/link.md is not a regular file in" in out


def test_charged_overlay_entries_replace_by_id_and_are_chosen_by_range(tree, capsys):
    """--charged (m7-cdcharge2): config/release_charged.yaml's entries stand in for the manifest's of the same id; a range picks an
    overlay entry that changed, and its manifest findings name the overlay file."""
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    over = [{"id": "plain", "frames": 400, "press_file": "config/charged.press", "checks": [{"pass": 10, "facts": {}}]}]
    (tree / "config/charged.press").write_text("# Inherited forges: none\npass:10 UP,6\npass:350 DOWN,6\n")
    (tree / rl.CHARGED).write_text(yaml.safe_dump({"version": 1, "milestones": over}))
    git(tree, "add", "-A")                                                                 # a range sees tracked files only
    assert rl.main(["--range", "HEAD"], tree) == 0 and capsys.readouterr().out.endswith("0 findings in 0 entries\n")
    assert rl.main(["--range", "HEAD", "--charged"], tree) == 1
    out = capsys.readouterr().out
    assert "[E1] config/charged.press:3: entry plain: its last check is at pass 10" in out and out.endswith("1 finding in 1 entry\n")
    git(tree, "commit", "-qm", "overlay")
    assert rl.main(["--range", "HEAD", "--charged"], tree) == 0 and capsys.readouterr().out.endswith("0 findings in 0 entries\n")
    over[0]["checks"] = []
    (tree / rl.CHARGED).write_text(yaml.safe_dump({"version": 1, "milestones": over}))   # only the overlay entry changes
    assert rl.main(["--range", "HEAD", "--charged"], tree) == 1
    assert f"[E1] {rl.CHARGED}:1: entry plain has press files and no check" in capsys.readouterr().out
    (tree / rl.CHARGED).write_text(yaml.safe_dump({"version": 1, "milestones": over + [{"id": "nope"}]}))
    assert rl.main(["--all", "--charged"], tree) == 2


def test_v1_host_log_outside_an_mjs_job_tree_is_unchecked_not_a_finding(tree, tmp_path_factory, capsys, monkeypatch):
    """m7-toolcarry8 (namepass31 review finding 2): a doc citing a log by an absolute path in another worktree's build/ is
    a [V1] finding on the host when the log is gone, and an unchecked note in an MJS job (whose clone cannot hold it);
    a log the job can read is still checked in full there, and a relative log in the tree stays a finding."""
    other = tmp_path_factory.mktemp("other-worktree")
    log = other / "build/pc/x/probe.log"
    git(tree, "init", "-q")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "base")
    (tree / "docs").mkdir()
    (tree / "docs/route.md").write_text(f"Evidence: {log}: stage@end=5\n\nEvidence: build/gone.log: stage@end=5\n")
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", "doc")
    host = f"[V1] docs/route.md:1: evidence {log} is not there"
    assert rl.main(["--range", "HEAD~1", "HEAD"], tree) == 1                       # on the host: a missing log is a finding
    out = capsys.readouterr().out
    assert host in out and "unchecked" not in out and "routelint: 2 findings in 0 entries\n" in out
    monkeypatch.setenv("MJS_JOB_ID", "261204-000000-abcdef")
    assert rl.main(["--range", "HEAD~1", "HEAD"], tree) == 1                       # the relative log still fails in a job
    out = capsys.readouterr().out
    assert f"routelint: unchecked {host}: keep the cited log" in out and rl.HOST_ONLY in out
    assert f"routelint: {host}" not in out
    assert "[V1] docs/route.md:3: evidence build/gone.log is not there" in out
    assert "routelint: 1 finding in 0 entries, 1 unchecked (not a pass)\n" in out
    log.parent.mkdir(parents=True)                                                  # readable from the job: full check
    log.write_text("S pass=1 stage=4\nend pass=2 stage=4\n")
    (tree / "docs/route.md").write_text(f"Evidence: {log}: stage@end=5\n")
    git(tree, "commit", "-qam", "doc: only the host log")
    assert rl.main(["--range", "HEAD~2", "HEAD"], tree) == 1
    out = capsys.readouterr().out
    assert "unchecked" not in out and f"[V1] docs/route.md:1: `stage@end=5`: {log} ends with stage=4" in out
    log.write_text("S pass=1 stage=5\nend pass=2 stage=5\n")
    assert rl.main(["--range", "HEAD~2", "HEAD"], tree) == 0
    assert "routelint: 0 findings in 0 entries\n" in capsys.readouterr().out


def test_split_host_evidence_keeps_other_findings(tmp_path, monkeypatch):
    gone = tmp_path / "elsewhere/probe.log"
    t = tmp_path / "tree"
    t.mkdir()
    found = [("V1", "m.yaml", 3, f"entry e: evidence {gone} is not there: keep the cited log (or name it by an absolute path in the tree that holds it)"),
             ("V1", "d.md", 1, f"evidence {gone}: `x` is not a claim (KEY=V, KEY@P=V, KEY@end=V, hits=N, heals=N): write it"),
             ("F1", "a.press", 1, f"evidence {gone} is not there")]
    assert rl.split_host_evidence(found, t) == (found, [])                          # not a job
    monkeypatch.setenv("MJS_NODE", "n1")
    assert rl.split_host_evidence(found, t) == (found[1:], found[:1])
    inside = t / "build/probe.log"                                                  # inside the job's own tree: a finding
    assert rl.split_host_evidence([("V1", "d.md", 1, f"evidence {inside} is not there: keep the cited log")], t)[1] == []
