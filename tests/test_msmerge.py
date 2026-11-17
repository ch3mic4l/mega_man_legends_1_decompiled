"""tools/orch/msmerge.py: the release manifest merged entry by entry, on small fixture texts and in a temp git tree."""
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "orch"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import msmerge as ms  # noqa: E402
import routelint as rl  # noqa: E402

HEAD = "# fixture manifest\nversion: 1\nmilestones:\n"


def entry(i, frames=100, extra=""):
    return f"- id: {i}\n  milestone: 1\n  start: new_game\n  frames: {frames}\n{extra}"


def doc(*entries, header=HEAD):
    return header + "".join(entries)


def test_split_is_lossless_and_comments_go_with_the_next_entry():
    text = doc(entry("a"), "# about b\n# more\n", entry("b", extra="  # inner\n  evidence: 'x: y'\n"))
    header, blocks = ms.split(text)
    assert header == HEAD
    assert [i for i, _ in blocks] == ["a", "b"]
    assert blocks[1][1].startswith("# about b\n# more\n- id: b\n")
    assert header + "".join(b for _, b in blocks) == text


def test_each_category():
    base = doc(entry("same"), entry("o1"), entry("t1"), entry("bs"), entry("bd"), entry("ro"), entry("rt"), entry("rb"))
    ours = doc(entry("same"), entry("o1", 1), entry("t1"), entry("bs", 5), entry("bd", 6), entry("rt"), entry("ao"),
               entry("ab", 9))
    theirs = doc(entry("same"), entry("o1"), entry("t1", 2), entry("bs", 5), entry("bd", 7), entry("ro"), entry("at"),
                 entry("ab", 9))
    c = ms.classify(base, ours, theirs)
    assert c["unchanged"] == [ms.HEADER, "same"]
    assert c["changed-ours"] == ["o1"] and c["changed-theirs"] == ["t1"] and c["changed-both-same"] == ["bs"]
    assert c["conflict"] == ["bd"]
    assert c["removed-ours"] == ["ro"] and c["removed-theirs"] == ["rt"] and c["removed-both"] == ["rb"]
    assert c["added-ours"] == ["ao"] and c["added-theirs"] == ["at"] and c["added-both-same"] == ["ab"]
    out = ms.resolve(base, ours, theirs, {"bd": "theirs"})
    # theirs' `at` follows `ro` there, which is gone: it goes after `bd`, its nearest preceding entry still in the result
    assert out == doc(entry("same"), entry("o1", 1), entry("t1", 2), entry("bs", 5), entry("bd", 7), entry("at"),
                      entry("ao"), entry("ab", 9))


def test_removed_on_one_side_changed_on_the_other_is_a_conflict():
    base, ours, theirs = doc(entry("a"), entry("b")), doc(entry("a")), doc(entry("a"), entry("b", 3))
    assert ms.classify(base, ours, theirs)["conflict"] == ["b"]
    assert ms.resolve(base, ours, theirs, {"b": "ours"}) == doc(entry("a"))
    assert ms.resolve(base, ours, theirs, {"b": "theirs"}) == doc(entry("a"), entry("b", 3))


def test_header_conflict_is_the_header_id():
    base, ours, theirs = doc(entry("a")), doc(entry("a"), header="version: 2\nmilestones:\n"), \
        doc(entry("a"), header="version: 3\nmilestones:\n")
    assert ms.classify(base, ours, theirs)["conflict"] == [ms.HEADER]
    assert ms.resolve(base, ours, theirs, {ms.HEADER: "theirs"}).startswith("version: 3\n")


def test_moved_and_order():
    base = doc(entry("a"), entry("b"), entry("c"))
    ours = doc(entry("c"), entry("a"), entry("b"))
    theirs = doc(entry("a"), entry("n"), entry("b"), entry("c"))
    assert ms.moved(base, ours) == ["c"] and ms.moved(base, theirs) == []
    # the order side's order, the other side's additions after their nearest preceding entry
    assert ms.resolve(base, ours, theirs, order="ours") == doc(entry("c"), entry("a"), entry("n"), entry("b"))
    assert ms.resolve(base, ours, theirs, order="theirs") == doc(entry("a"), entry("n"), entry("b"), entry("c"))


def test_undecided_and_stray_takes_refused():
    base, ours, theirs = doc(entry("a")), doc(entry("a", 1)), doc(entry("a", 2))
    with pytest.raises(ms.MergeError, match="undecided conflicts.*a"):
        ms.resolve(base, ours, theirs)
    with pytest.raises(ms.MergeError, match="no conflict: zz"):
        ms.resolve(base, ours, theirs, {"a": "ours", "zz": "theirs"})


# The 2026-11-17 shape (master 2f41fecd6, card-earned-forest-604-survey): both sides changed one entry in three places, and the
# other side also changed a fourth line ours left alone, which git merges in silently. Hunk by hunk, "ours" gives neither side.
FOREST = ("- id: forest\n  milestone: 38\n  start: {s}\n  frames: {f}\n  cd_timing: cpu\n  evidence: '{e}'\n"
          "  press_file: config/{p}.press\n  card:\n    generate: true\n    at: {a}\n    files: 1\n  checks:\n"
          "  - pass: {f}\n    facts:\n      stage: 6\n      hp: {hp}\n")
FB = dict(s="road", f=5150, e="P-S65 forged", p="forest_s65", a=5148, hp=80)
FO = dict(FB, s="woods-license", f=6190, a=6188)                                    # three hunks
FT = dict(FB, s="road-stage10", f=47126, a=47124, p="forest_earned", hp=33)         # three hunks + p, hp


def test_the_11_17_shape_resolves_to_one_side_whole(tmp_path):
    base, ours, theirs = (doc(entry("a"), FOREST.format(**d), entry("z")) for d in (FB, FO, FT))
    for name, text in (("base", base), ("ours", ours), ("theirs", theirs)):
        (tmp_path / name).write_text(text)
    hunky = subprocess.run(["git", "merge-file", "-p", "--ours", str(tmp_path / "ours"), str(tmp_path / "base"),
                            str(tmp_path / "theirs")], capture_output=True, text=True).stdout
    assert hunky not in (ours, theirs)                     # what a per-hunk "ours" gave
    assert ms.classify(base, ours, theirs)["conflict"] == ["forest"]
    assert ms.resolve(base, ours, theirs, {"forest": "ours"}) == ours
    assert ms.resolve(base, ours, theirs, {"forest": "theirs"}) == theirs


def test_text_kept_byte_for_byte():
    odd = ("# lead comment\n- id: 'q'\n  milestone: 2\n  frames: 7   # trailing comment\n  evidence: \"double: quoted\"\n"
           "  facts: {stage: 1, win: [2, 3]}\n  long: >-\n    folded\n    text\n\n")
    base = doc(entry("a"), entry("q"))
    ours = doc(entry("a", 4), entry("q"))
    theirs = doc(entry("a"), odd)
    out = ms.resolve(base, ours, theirs)
    assert out == doc(entry("a", 4), odd)


def test_alias_to_another_entrys_anchor():
    base = doc(entry("a", extra="  presses: &id001\n  - 1\n"), entry("b", extra="  presses: *id001\n"))
    ours = doc(entry("a", 2, extra="  presses: &id001\n  - 1\n"), entry("b", extra="  presses: *id001\n"))
    theirs = doc(entry("a", extra="  presses: &id001\n  - 1\n"), entry("b", 3, extra="  presses: *id001\n"))
    out = ms.resolve(base, ours, theirs)
    assert "frames: 2" in out and "frames: 3" in out
    lost = doc(entry("b", 3, extra="  presses: *id001\n"))          # theirs removed the anchor's entry and changed b
    with pytest.raises(Exception, match="undefined alias"):
        ms.resolve(base, ours, lost, {"a": "theirs"})


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, capture_output=True,
                          text=True)


ROUTE = ("- id: r{n}\n  milestone: 1\n  start: new_game\n  frames: {f}\n  press_file: config/r{n}.press\n  checks:\n"
         "  - pass: {f}\n    facts:\n      stage: 1\n")


def test_open_merge_in_a_git_tree_report_resolve_routelint(tmp_path, capsys):
    (tmp_path / "config").mkdir()
    man = tmp_path / ms.MANIFEST
    for n in (1, 2, 3):
        (tmp_path / f"config/r{n}.press").write_text("# presses\n# Inherited forges: none\n0 start\n")
    man.write_text(doc(*(ROUTE.format(n=n, f=100) for n in (1, 2, 3))))
    git(tmp_path, "init", "-q", "-b", "master")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "base")
    git(tmp_path, "checkout", "-qb", "lane")
    man.write_text(doc(ROUTE.format(n=1, f=100), ROUTE.format(n=2, f=120), ROUTE.format(n=3, f=100)))
    (tmp_path / "config/r4.press").write_text("# presses\n# Inherited forges: none\n0 start\n")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "lane")
    git(tmp_path, "checkout", "-q", "master")
    man.write_text(doc(ROUTE.format(n=1, f=100), ROUTE.format(n=2, f=130), ROUTE.format(n=3, f=140),
                       ROUTE.format(n=4, f=100)))
    git(tmp_path, "rm", "-q", "config/r1.press")
    git(tmp_path, "add", ".")
    git(tmp_path, "commit", "-qm", "master")
    git(tmp_path, "checkout", "-q", "lane")
    assert git(tmp_path, "merge", "-q", "master").returncode != 0               # the manifest conflicts
    assert ms.main(["report"], root=tmp_path) == 1
    out = capsys.readouterr().out
    assert "CHANGED ON BOTH SIDES DIFFERENTLY (1): r2" in out and "changed-theirs (1): r3" in out
    assert "press config/r1.press: deleted on theirs, named by ours's r1" in out
    assert ms.main(["resolve"], root=tmp_path) == 1                             # r2 undecided: nothing written
    assert "<<<<<<<" in man.read_text()
    assert ms.main(["resolve", "--take", "theirs", "r2"], root=tmp_path) == 0
    assert man.read_text() == git(tmp_path, "show", "master:" + ms.MANIFEST).stdout
    git(tmp_path, "checkout", "HEAD", "--", "config/r1.press")                   # r1 still names it: keep it for the lint
    assert rl.main(["--range", "HEAD"], root=tmp_path) == 0


def test_entry_without_final_newline_followed_by_another_is_refused_unchanged(tmp_path):
    # Review m7-msmerge1 r1 P2 #2: BASE a; ours adds a final b ending `frames: 2` with no newline; theirs adds c. Theirs' order
    # puts b before c, which would need a newline added to ours' b: refuse, never change an entry's bytes.
    base = doc(entry("a"))
    ours = doc(entry("a"), "- id: b\n  frames: 2")
    theirs = doc(entry("a"), entry("c"))
    with pytest.raises(ms.MergeError, match="b \\(ours\\) ends without a newline but c must follow"):
        ms.resolve(base, ours, theirs, order="theirs")
    # the same blocks in an order that keeps b last concatenate unchanged
    assert ms.resolve(base, ours, theirs, order="ours") == doc(entry("a"), entry("c"), "- id: b\n  frames: 2")


def test_check_raw_refuses_changed_bytes():
    with pytest.raises(ms.MergeError, match="bytes of: b"):
        ms.check_raw(doc(entry("a"), "- id: b\n  frames: 2\n"), {ms.HEADER: HEAD, "a": entry("a"), "b": "- id: b\n  frames: 2"})
