"""tools/mergepreflight.py: the route lint over the whole merge range and the release evidence of the tested tip, on a temp git tree."""
import json
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import mergepreflight as mp  # noqa: E402

ENTRIES = [
    {"id": "card-a", "frames": 100, "card": {"generate": True, "at": "pass:90", "files": ["a"]}},
    {"id": "leg", "start": "card-a", "frames": 300, "press_file": "config/leg.press", "checks": [{"pass": 300, "facts": {}}]},
    {"id": "other", "frames": 300, "press_file": "config/other.press", "checks": [{"pass": 300, "facts": {}}]},
]
CLEAN = "# m7-x: a leg\n# Inherited forges: none\npass:10 UP,6\npass:250 DOWN,6\n"
STALE = "# m7-x: a leg\n# Inherited forges: none\n# Inherited Woods 0x604 forge via card-a; no new forge.\npass:10 UP,6\npass:250 DOWN,6\n"
OLD_LINT = '"""Route lint (old).\n\n  [F1] inherited forges   ...\n  [E1] end checked        ...\n"""\n'
BRIEF = "# Task m7-xmerge (attempt r1): merge master\n\nChecks: `make check`, the release check (all entries, cited by its results.json revision).\n"


def git(tree, *args):
    return subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=tree, check=True,
                          capture_output=True, text=True).stdout.strip()


def commit(tree, msg, files):
    for name, text in files.items():
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_text(text)
    git(tree, "add", "-A")
    git(tree, "commit", "-qm", msg)
    return git(tree, "rev-parse", "HEAD")


@pytest.fixture
def lane(tmp_path):
    """master: the manifest and an old routelint without [F2]; lane: an earlier task's stale prose, then this task's own commit."""
    tree = tmp_path / "tree"
    tree.mkdir()
    git(tree, "init", "-q", "-b", "master")
    commit(tree, "master", {"config/release_milestones.yaml": yaml.safe_dump({"version": 1, "milestones": ENTRIES}, sort_keys=False),
                            "config/leg.press": CLEAN, "config/other.press": CLEAN, "tools/routelint.py": OLD_LINT})
    git(tree, "checkout", "-qb", "lane")
    earlier = commit(tree, "earlier task: stale forge prose", {"config/leg.press": STALE})        # in the merge range only
    tip = commit(tree, "this task", {"docs/x.md": "a doc\n"})
    return tree, earlier, tip


def report(tmp_path, base, tip, extra=""):
    p = tmp_path / "report.md"
    p.write_text(f"# report\n\n## Summary\nmerged.\n\nReview range `{base}..{tip}`.\n{extra}Tested: {tip} (make check)\nSTATUS: DONE\n")
    return p


def results(tree, run, rev):
    d = tree / "build/pc/release-check" / run
    d.mkdir(parents=True)
    (d / "results.json").write_text(json.dumps({"results": [{"id": "leg", "pass": True}], "revision": rev, "dirty": []}))
    return f"build/pc/release-check/{run}/results.json"


def test_f2_in_the_merge_range_outside_the_tasks_own_range(lane, tmp_path):
    # segroute96merge review: the tip's routelint had no F2, and the task's own range did not pick the stale entries
    tree, earlier, tip = lane
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-ok', tip)}\n")
    found, notes = mp.preflight(rep, None, tree)
    assert any(n.startswith("[M1]") and "lacks rule(s) B1, F2, R1, R2, V1" in n for n in notes)
    f2 = [t for r, t in found if r == "M2"]
    assert len(f2) == 1 and f2[0].startswith("routelint [F2] config/leg.press:3:") and "no forging ancestor" in f2[0]
    assert any("merge range" in n and "1 finding in 1 entry" in n for n in notes)
    assert any("review range" in n and "0 findings in 0 entries" in n for n in notes)             # the task's own range alone sees nothing


def test_clean_merge_and_its_exit_code(lane, tmp_path, capsys):
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-ok', tip)}\n")
    brief = tmp_path / "brief.md"
    brief.write_text(BRIEF)
    assert mp.main([str(rep), "--brief", str(brief), "--tree", str(tree)]) == 0
    assert capsys.readouterr().out.rstrip().endswith("mergepreflight: 0 findings")


def test_release_evidence_of_another_revision_and_none_cited(lane, tmp_path):
    # pcplay68merge review: the cited results.json records an earlier revision than the tested tip
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    brief = tmp_path / "brief.md"
    brief.write_text(BRIEF)
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-old', earlier)}\n")
    found, _ = mp.preflight(rep, brief, tree)
    assert [r for r, _ in found] == ["M3"] and found[0][1].startswith("reportlint [R1]") and f"records revision {earlier[:9]}" in found[0][1]
    rep = report(tmp_path, earlier, tip)                                                  # the brief asks for one, none cited
    found, _ = mp.preflight(rep, brief, tree)
    assert [r for r, _ in found] == ["M3"] and "cites no `release-check/<run>/results.json`" in found[0][1]
    brief.write_text("Checks: `make check`.\n")                                         # no release check asked: no M3
    assert mp.preflight(rep, brief, tree)[0] == []


def test_tested_and_range_tip_must_be_head(lane, tmp_path):
    tree, earlier, tip = lane
    tip2 = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-tip', tip2)}\n")      # names the old tip
    rules = sorted(t.split("]")[0] for r, t in mp.preflight(rep, None, tree)[0] if r == "M3")
    assert rules == ["reportlint [R1", "reportlint [T1", "reportlint [T2"]


def test_no_merge_base_and_no_review_range(lane, tmp_path, capsys):
    tree, earlier, tip = lane
    rep = tmp_path / "bare.md"
    rep.write_text(f"Tested: {tip}\nSTATUS: DONE\n")
    found, _ = mp.preflight(rep, None, tree, into="no-such-branch")
    assert [r for r, _ in found] == ["M2", "M2"]
    assert "no merge base of no-such-branch" in found[0][1] and "names no review range" in found[1][1]
    assert mp.main([str(tmp_path / "gone.md")]) == 2
    assert mp.main([str(rep), "--tree", str(tmp_path)]) == 2                           # not a git tree


def test_no_checkout_edit_can_mask_a_committed_finding(lane, tmp_path):
    # m7-retrolint4 review, finding 2, and m7-retrolint4fix review, finding 2: the stale header is committed before the task's base
    # and corrected only in the working tree (plainly, then behind an assume-unchanged flag that hides it from git status); the lint
    # reads the tip's git objects, so the committed F2 stands either way
    tree, earlier, tip = lane
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {results(tree, 'run-ok', tip)}\n")

    def f2():
        return [t for r, t in mp.preflight(rep, None, tree)[0] if r == "M2" and t.startswith("routelint [F2] config/leg.press:3:")]
    assert len(f2()) == 1
    (tree / "config/leg.press").write_text(CLEAN)                                          # a plain checkout edit
    assert len(f2()) == 1
    git(tree, "update-index", "--assume-unchanged", "config/leg.press")                     # hidden from git status
    assert git(tree, "status", "--porcelain", "--", "config") == ""
    assert len(f2()) == 1
    assert mp.main([str(rep), "--tree", str(tree)]) == 1
    m = yaml.safe_load((tree / "config/release_milestones.yaml").read_text())               # an uncommitted manifest edit drops the entry
    m["milestones"] = [e for e in m["milestones"] if e["id"] != "leg"]
    (tree / "config/release_milestones.yaml").write_text(yaml.safe_dump(m, sort_keys=False))
    assert len(f2()) == 1
    assert git(tree, "worktree", "list", "--porcelain").count("worktree ") == 1             # the snapshot is gone again


def test_evidence_logs_resolve_in_the_tree_not_the_snapshot(lane, tmp_path):
    # the committed doc is read from the tip; the log it cites is build output and is read from the worktree that made it
    tree, earlier, tip = lane
    (tree / "build").mkdir()
    (tree / "build/probe.log").write_text("S pass=10 stage=5\nS pass=20 stage=5\nend pass=20 stage=5\n")
    tip = commit(tree, "fix the prose, cite a log", {"config/leg.press": CLEAN, "docs/x.md": "Evidence: build/probe.log: stage=5\n"})
    rep = report(tmp_path, earlier, tip)
    assert mp.preflight(rep, None, tree)[0] == []
    tip = commit(tree, "a wrong claim", {"docs/x.md": "Evidence: build/probe.log: stage=6\n"})
    rep = report(tmp_path, earlier, tip)
    assert [t.split(":")[0] for r, t in mp.preflight(rep, None, tree)[0]] == ["routelint [V1] docs/x.md"]


def test_an_unreadable_changed_doc_is_a_finding(lane, tmp_path, monkeypatch, capsys):
    # m7-retrolint4fix review, finding 1: a permission error on a changed doc with a V1 claim gave `0 findings`, exit 0
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose, a doc with a wrong claim", {"config/leg.press": CLEAN, "docs/x.md": "Evidence: build/none.log: stage=5\n"})
    rep = report(tmp_path, earlier, tip)
    real = Path.read_bytes

    def deny(self):
        if self.name == "x.md" and self.parent.name == "docs":
            raise PermissionError(13, "Permission denied", str(self))
        return real(self)
    monkeypatch.setattr(Path, "read_bytes", deny)
    found = [t for r, t in mp.preflight(rep, None, tree)[0] if r == "M2"]
    assert any(t.startswith("routelint [V1] docs/x.md:1: cannot read the changed document (Permission denied)") for t in found)
    assert mp.main([str(rep), "--tree", str(tree)]) == 1
    assert "mergepreflight: 0 findings" not in capsys.readouterr().out


@pytest.mark.parametrize("brief", [
    "Checks: `make check`, `tools/pc/release_check.py` on the tip.\n",
    "Checks: `make check`, `release_check` (all entries).\n",
    "Checks:\n- `make check`\n- the release check (all entries)\n",
    "Checks: `make check`,\n  `make pc-check` and a release-check run.\n",
    "Also: run tools/pc/release_check.py.\n",
    "## Checks\n\n- `make check`\n- `tools/pc/release_check.py` on the tip\n",           # m7-retrolint4fix review, finding 3
    "**Checks:**\n\n- `make check`\n- `tools/pc/release_check.py` on the tip\n",
    "## Release check\nAll entries, on the committed tip.\n",
    "## Report\nQuote `build/pc/release-check/<run>` in the summary.\n",
])
def test_a_release_check_asked_by_command_or_in_a_list_needs_its_results(lane, tmp_path, brief):
    # m7-retrolint4 review, finding 3: the command spelling and a bullet under `Checks:` were not recognised
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    b = tmp_path / "brief.md"
    b.write_text(f"# Task\n\n{brief}\n## Notes\nnothing else.\n")
    rep = report(tmp_path, earlier, tip)                                                    # no release reference at all
    found, _ = mp.preflight(rep, b, tree)
    assert [r for r, _ in found] == ["M3"] and "cites no `release-check/<run>/results.json`" in found[0][1]


def test_one_pattern_table_anywhere_in_the_brief():
    # m7-retrolint4fix review, finding 3: no checks-paragraph matcher to escape; a brief that wants no release check names none
    assert mp.brief_wants_release("Checks: `make check`.\n\nThe release check runs at the gate.\n") == "the phrase"
    assert mp.brief_wants_release("# T\n## release_check notes\n") == "the name"
    assert mp.brief_wants_release("# T\n\n```\npython3 tools/pc/release_check.py\n```\n") == "the name"
    assert mp.brief_wants_release("# T\n\nChecks: `make check`, `make pc-check`.\n") is None


def test_a_failed_review_range_lint_fails_the_preflight(lane, tmp_path, capsys):
    # m7-retrolint4 review, finding 5: a report range `missing-ref..TIP` returned no finding though routelint failed
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, "missing-ref", tip)
    found, _ = mp.preflight(rep, None, tree)
    assert any(r == "M2" and t.startswith("routelint --range missing-ref") and "failed (exit 2)" in t for r, t in found)
    assert mp.main([str(rep), "--tree", str(tree)]) == 1
    assert "mergepreflight: 0 findings" not in capsys.readouterr().out


def test_missing_or_unreadable_inputs_never_pass(lane, tmp_path, capsys):
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip)
    brief = tmp_path / "brief.md"
    brief.write_text("Checks: `make check`.\n")
    assert mp.main([str(rep), "--brief", str(brief), "--tree", str(tree)]) == 0               # the clean baseline
    capsys.readouterr()
    assert mp.main([str(rep), "--brief", str(tmp_path / "gone.md"), "--tree", str(tree)]) == 2
    assert mp.main([str(rep), "--brief", str(tmp_path), "--tree", str(tree)]) == 2             # a folder is not a brief
    for f in (rep, brief):
        f.chmod(0)
        try:
            assert mp.main([str(rep), "--brief", str(brief), "--tree", str(tree)]) == 2, f
        finally:
            f.chmod(0o644)
    git(tree, "rm", "-q", "config/release_milestones.yaml")                                  # the manifest the lint reads is gone
    git(tree, "commit", "-qm", "drop the manifest")
    rep = report(tmp_path, earlier, git(tree, "rev-parse", "HEAD"))
    found, _ = mp.preflight(rep, None, tree)
    assert any(r == "M2" and "failed (exit 2)" in t for r, t in found)
    assert mp.main([str(rep), "--tree", str(tree)]) == 1
    assert "mergepreflight: 0 findings" not in capsys.readouterr().out


BAD = {"empty": b"", "undecodable": b"Checks: \xff\xfe review range\n"}
COMMITTED = {"manifest": "config/release_milestones.yaml", "press": "config/leg.press", "doc": "docs/x.md"}
SLOT_CASES = [(s, k) for s in ("report", "brief", "tree") for k in ("missing", "empty", "unreadable", "undecodable")
              if not (s == "tree" and k == "undecodable")]                               # a folder has no bytes to decode
SLOT_CASES += [(s, k) for s in ("manifest", "press") for k in ("missing", "empty", "unreadable", "undecodable")]
SLOT_CASES += [("doc", k) for k in ("unreadable", "undecodable")]   # a doc gone from the tip is not an input; an empty one holds no claim


@pytest.mark.parametrize("slot,kind", SLOT_CASES)
def test_every_input_slot_fails_on_a_bad_value(lane, tmp_path, monkeypatch, capsys, slot, kind):
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip)
    brief = tmp_path / "brief.md"
    brief.write_text("Checks: `make check`.\n")
    args = [str(rep), "--brief", str(brief), "--tree", str(tree)]
    assert mp.main(args) == 0                                                                  # the clean baseline
    capsys.readouterr()
    if slot in ("report", "brief"):
        f = rep if slot == "report" else brief
        if kind == "missing":
            f.unlink()
        elif kind == "unreadable":
            f.chmod(0)
        else:
            f.write_bytes(BAD[kind])
    elif slot == "tree":
        bad = tmp_path / "t"
        if kind != "missing":
            bad.mkdir()
        if kind == "unreadable":
            bad.chmod(0)
        args[-1] = str(bad)
    else:
        path = COMMITTED[slot]
        if kind == "missing":
            git(tree, "rm", "-q", path)
            git(tree, "commit", "-qm", f"drop {path}")
        elif kind == "unreadable":                                                             # git keeps no mode 000: deny the read
            if slot == "doc":
                commit(tree, "a doc", {path: "a changed doc\n"})
            real_b, real_t = Path.read_bytes, Path.read_text
            deny = lambda self: str(self).endswith(path) and "mergepreflight-" in str(self)
            monkeypatch.setattr(Path, "read_bytes", lambda self: (_ for _ in ()).throw(PermissionError(13, "Permission denied"))
                                if deny(self) else real_b(self))
            monkeypatch.setattr(Path, "read_text", lambda self, *a, **k: (_ for _ in ()).throw(PermissionError(13, "Permission denied"))
                                if deny(self) else real_t(self, *a, **k))
        else:
            (tree / path).write_bytes(BAD[kind])
            git(tree, "add", path)
            git(tree, "commit", "-qm", f"{kind} {path}")
        rep = report(tmp_path, earlier, git(tree, "rev-parse", "HEAD"))
    try:
        assert mp.main(args) != 0
        assert "mergepreflight: 0 findings" not in capsys.readouterr().out
    finally:
        for f in (rep, brief, tmp_path / "t"):
            if f.exists():
                f.chmod(0o755)


@pytest.mark.parametrize("kind", ["missing", "empty", "unreadable", "undecodable", "null", "empty results", "no result",
                                  "dirty null"])
def test_the_release_artifact_slot_fails_on_a_bad_value(lane, tmp_path, capsys, kind):
    # m7-retrolint4fix2 review, finding 1: an empty release run passed [M3]; a results.json holding `null` crashed reportlint
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    rel = results(tree, "run-ok", tip)
    rep = report(tmp_path, earlier, tip, f"- release check 1/1: {rel}\n")
    brief = tmp_path / "brief.md"
    brief.write_text(BRIEF)
    args = [str(rep), "--brief", str(brief), "--tree", str(tree)]
    assert mp.main(args) == 0                                                                  # the clean baseline
    capsys.readouterr()
    f = tree / rel
    if kind == "missing":
        f.unlink()
    elif kind == "unreadable":
        f.chmod(0)
    else:
        f.write_bytes({"empty": b"", "undecodable": b"\xff\xfe", "null": b"null",
                       "empty results": json.dumps({"results": [], "revision": tip, "dirty": []}).encode(),
                       "no result": json.dumps({"results": [{}], "revision": tip, "dirty": []}).encode(),     # fix3 review, finding 1
                       "dirty null": json.dumps({"results": [{"id": "leg", "pass": True}], "revision": tip, "dirty": [None]}).encode(),
                       }[kind])
    try:
        assert mp.main(args) == 1
        out = capsys.readouterr().out
        assert "mergepreflight: [M3] reportlint [R1]" in out and f"{rel[:-len('/results.json')]}/results.json" in out
    finally:
        if f.exists():
            f.chmod(0o644)


@pytest.mark.parametrize("kind", ["missing", "undecodable", "contradicted"])
def test_an_evidence_claim_in_the_report_alone_blocks_the_preflight(lane, tmp_path, capsys, kind):
    # m7-retrolint4fix2 review, finding 2: `Evidence: missing.log: hp=80` in the report gave reportlint V1 and the preflight exit 0
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    log = tree / "build/pc/x/probe.log"
    log.parent.mkdir(parents=True)
    log.write_bytes({"missing": b"", "undecodable": b"S pass=1 hp=\xff\n", "contradicted": b"S pass=1 hp=64\nend pass=9 hp=64\n"}[kind])
    if kind == "missing":
        log.unlink()
    rep = report(tmp_path, earlier, tip, "Evidence: build/pc/x/probe.log: hp=80\n")
    assert mp.main([str(rep), "--tree", str(tree)]) == 1
    out = capsys.readouterr().out
    assert "mergepreflight: [M3] reportlint [V1]" in out and "build/pc/x/probe.log" in out


def test_the_snapshot_holds_only_the_tested_commits_bytes(lane, tmp_path, capsys):
    # m7-retrolint4fix2 review, finding 4: a tracked doc symlink to an absolute path supplied bytes from outside the snapshot, and a
    # checkout filter could rewrite a tracked blob before the lint read it
    tree, earlier, tip = lane
    (tree / "build").mkdir()
    (tree / "build/probe.log").write_text("S pass=10 stage=5\nS pass=20 stage=5\nend pass=20 stage=5\n")
    outside = tmp_path / "outside.md"
    outside.write_text("Evidence: build/probe.log: stage=5\n")                       # true today; it can change apart from TIP
    (tree / "docs").mkdir(exist_ok=True)
    (tree / "docs/link.md").symlink_to(outside)
    tip = commit(tree, "fix the prose, link a doc", {"config/leg.press": CLEAN})
    rep = report(tmp_path, earlier, tip)
    found = [t for r, t in mp.preflight(rep, None, tree)[0]]
    assert found[0].startswith("routelint [V1] docs/link.md:1: cannot read the changed document (No such file")   # not materialized
    assert len(found) == 2 and found[1].startswith("routelint [R2]") and "uncommitted changes (docs/link.md)" in found[1]
    # a smudge filter that turns the committed false claim true at checkout: the snapshot reads the blob, not the filter's output
    git(tree, "rm", "-q", "docs/link.md")
    git(tree, "config", "filter.fix.smudge", "sed s/stage=6/stage=5/")
    git(tree, "config", "filter.fix.clean", "cat")
    tip = commit(tree, "a false claim behind a filter", {".gitattributes": "docs/*.md filter=fix\n", "docs/x.md": "Evidence: build/probe.log: stage=6\n"})
    rep = report(tmp_path, earlier, tip)
    found = [t for r, t in mp.preflight(rep, None, tree)[0]]
    assert [t.split(":")[0] for t in found] == ["routelint [V1] docs/x.md"] and "`stage=6`" in found[0]


def test_an_executable_changed_doc_is_no_false_dirty_tree(lane, tmp_path, capsys):
    # m7-retrolint4fix3 review, finding 2: the snapshot wrote a 100755 blob without its executable bit, so with core.fileMode=true
    # routelint's [R2] saw the changed executable doc as uncommitted
    tree, earlier, tip = lane
    git(tree, "config", "core.fileMode", "true")
    (tree / "docs").mkdir(exist_ok=True)
    (tree / "docs/run.md").write_text("a doc someone marked executable\n")
    (tree / "docs/run.md").chmod(0o755)
    tip = commit(tree, "fix the prose, an executable doc", {"config/leg.press": CLEAN})
    assert git(tree, "ls-files", "-s", "docs/run.md").startswith("100755 ")
    rep = report(tmp_path, earlier, tip)
    assert mp.preflight(rep, None, tree)[0] == []
    with mp.snapshot(tree, tip) as d:
        assert (Path(d) / "docs/run.md").stat().st_mode & 0o111 and not (Path(d) / "docs/x.md").stat().st_mode & 0o111
        assert git(Path(d), "status", "--porcelain") == ""


def test_the_first_output_line_is_the_advisory(lane, tmp_path, capsys):
    tree, earlier, tip = lane
    tip = commit(tree, "fix the prose", {"config/leg.press": CLEAN})
    assert mp.main([str(report(tmp_path, earlier, tip)), "--tree", str(tree)]) == 0
    assert capsys.readouterr().out.splitlines()[0] == "mergepreflight: advisory: no finding is not proof; the reviewer and the gate decide"


def test_routelint_unchecked_lines_become_notes_once():
    """m7-toolcarry8: routelint's unchecked host-evidence lines reach the preflight as notes, never findings or a silent drop."""
    raw = ["routelint: advisory", "routelint: unchecked [V1] docs/a.md:1: evidence /h/p.log is not there; x",
           "routelint: 0 findings in 0 entries, 1 unchecked (not a pass)"]
    notes = mp.unchecked_notes(raw, [])
    assert notes == ["[M2] routelint unchecked [V1] docs/a.md:1: evidence /h/p.log is not there; x"]
    assert mp.unchecked_notes(raw, notes) == []
