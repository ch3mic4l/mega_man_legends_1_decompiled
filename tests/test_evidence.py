"""tools/evidence.py: explicit `Evidence:` lines checked against a small probe log (synthetic rows shaped like the jev replay's)."""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import evidence as ev  # noqa: E402

# segroute102's retained log, reduced to its life changes: a load (80 -> 0 with hp_max 0), the card's 112, two phase-1 hits,
# the canteen, one later hit
ROWS = ((134, 80, 80), (3418, 80, 80), (3420, 0, 0), (4938, 112, 112), (9770, 112, 112), (9772, 64, 112), (19334, 64, 112),
        (19336, 16, 112), (19486, 64, 112), (34798, 56, 112))


def log(tmp_path):
    p = tmp_path / "probe.log"
    p.write_text("jev 1 mode=replay backend=pc\n" + "".join(f"S pass={a} hp={h} hp_max={m} part0=14\n" for a, h, m in ROWS)
                 + "end pass=49400 errors=0 hp=56\n")
    return p


def test_declared_needs_a_figure_and_reads_the_window():
    assert ev.declared("Evidence: build/x/probe.log (the walk)\n") == []
    assert ev.declared("- **Evidence:** `build/x/probe.log` passes 9600..19400: hits=2, hp@19336=16.\n") == \
        [(1, "build/x/probe.log", (9600, 19400), ["hits=2", "hp@19336=16"])]
    assert ev.declared("# Evidence: /abs/probe.log: part0=14\n")[0][1:3] == ("/abs/probe.log", None)


def test_hits_heals_and_loads(tmp_path):
    rows, end = ev.read_log(log(tmp_path))
    assert ev.hp_changes(rows, None) == (3, 1)                # the load to 0 is no hit; 0 -> 112 is no heal
    assert ev.hp_changes(rows, (9600, 19400)) == (2, 0) and end["hp"] == "56"


def test_check_each_claim(tmp_path):
    p = log(tmp_path)
    assert ev.check(f"Evidence: {p} passes 9600-19400: hits=2 hp@9772=64 hp@19336=16 part0=14 hp@end=56 heals=0\n", tmp_path) == []
    got = [x for _, x in ev.check(f"Evidence: {p} passes 9600-19400: hits=1 hp@19336=64 part0=6 hp@end=1 rand_calls=3 hp@60000=1\n", tmp_path)]
    assert got == [f"`hits=1`: {p} has 2 hits in passes 9600-19400", f"`hp@19336=64`: {p} has hp=16 at pass 19336",
                   f"`part0=6`: {p} has part0=14 in passes 9600-19400", f"`hp@end=1`: {p} ends with hp=56",
                   f"`rand_calls=3`: {p} records no rand_calls", f"`hp@60000=1`: {p} has no sample at pass 60000 (it covers 134-34798)"]
    assert "probe.log is not there" in ev.check("Evidence: gone/probe.log: hits=0\n", tmp_path)[0][1]
    assert "does not cover passes 1-2 of the declared window 1-2" in ev.check(f"Evidence: {p} passes 1-2: hits=0\n", tmp_path)[0][1]
    assert "has no sample in passes 140-150" in ev.check(f"Evidence: {p} passes 140-150: hits=0\n", tmp_path)[0][1]
    assert ev.check("Evidence: probe.log: hits=3\n", tmp_path) == []                             # relative to the tree


def test_window_coverage(tmp_path):
    """retrolint2 review P2: the declared window must lie inside what the log covers (first sample .. later of last sample and
    end line), with less than one sampling step (the smallest sample gap, 2 here) of overhang at either side."""
    p = log(tmp_path)
    cov = f"(it covers 134-49400): narrow the window or keep a log that reaches it"
    # the review's segroute102 example: the log ends at pass 49400, the window claims 100000 passes more; the count is not checked
    assert ev.check(f"Evidence: {p} passes 9600-149400: hits=3\n", tmp_path) == \
        [(1, f"evidence {p} does not cover passes 49401-149400 of the declared window 9600-149400 {cov}")]
    # an uncovered prefix; the unqualified loadout claim is not checked either, a KEY@P claim still is
    assert ev.check(f"Evidence: {p} passes 100-19400: hits=2 part0=6 hp@19336=64\n", tmp_path) == \
        [(1, f"evidence {p} does not cover passes 100-133 of the declared window 100-19400 {cov}"),
         (1, f"`hp@19336=64`: {p} has hp=16 at pass 19336")]
    # both sides at once
    assert [x for _, x in ev.check(f"Evidence: {p} passes 0-60000: part0=14\n", tmp_path)] == \
        [f"evidence {p} does not cover passes 0-133 of the declared window 0-60000 {cov}",
         f"evidence {p} does not cover passes 49401-60000 of the declared window 0-60000 {cov}"]
    # fully covered, and the boundary policy: an overhang under one step at each side is covered, one full step is not
    assert ev.check(f"Evidence: {p} passes 9600-49400: hits=3 heals=1 part0=14\n", tmp_path) == []
    assert ev.check(f"Evidence: {p} passes 133-49401: hits=3 heals=1\n", tmp_path) == []
    assert len(ev.check(f"Evidence: {p} passes 132-49400: hits=3\n", tmp_path)) == 1
    assert len(ev.check(f"Evidence: {p} passes 134-49402: hits=3\n", tmp_path)) == 1


def test_a_malformed_declaration_is_a_finding_never_ignored(tmp_path):
    # m7-retrolint4fix2 review, finding 5: every token outside the grammar dropped the whole line silently
    tree = tmp_path
    found = ev.check("Evidence: missing.log passes 10-20: hp@END=80\n", tree)
    assert found and found[0][0] == 1 and "`hp@END=80` is not a claim" in found[0][1]
    found = ev.check(f"Evidence: {log(tmp_path)}: part0=14 see the walk\n", tree)
    assert [x for _, x in found if "is not a claim" in x] == [f"evidence {tmp_path / 'probe.log'}: `see` is not a claim (KEY=V, KEY@P=V, KEY@end=V, hits=N, heals=N): write it in the grammar, or leave figures out of the Evidence line",
                                                             f"evidence {tmp_path / 'probe.log'}: `the` is not a claim (KEY=V, KEY@P=V, KEY@end=V, hits=N, heals=N): write it in the grammar, or leave figures out of the Evidence line",
                                                             f"evidence {tmp_path / 'probe.log'}: `walk` is not a claim (KEY=V, KEY@P=V, KEY@end=V, hits=N, heals=N): write it in the grammar, or leave figures out of the Evidence line"]
    assert "declares no claim" in ev.check("Evidence: build/x/probe.log:\n", tree)[0][1]


def test_a_malformed_sample_makes_the_log_unreadable(tmp_path):
    # finding 5: `S pass=oops hp=40` between two hp=80 samples was dropped, and hits=0 passed
    p = tmp_path / "probe.log"
    p.write_text("S pass=10 hp=80\nS pass=oops hp=40\nS pass=14 hp=80\nend pass=20 hp=80\n")
    found = ev.check(f"Evidence: {p}: hits=0\n", tmp_path)
    assert len(found) == 1 and f"{p}:2: an `S` sample with no numeric pass" in found[0][1] and "cannot be checked" in found[0][1]
    p.write_text("S pass=10 hp=80\nS hp=40\nS pass=14 hp=80\nend pass=x hp=80\n")
    assert f"{p}:2:" in ev.check(f"Evidence: {p}: hits=0\n", tmp_path)[0][1]
    p.write_text("S pass=10 hp=80\nS pass=14 hp=80\nend pass=x hp=80\n")
    assert "the end line's pass is not a number" in ev.check(f"Evidence: {p}: hits=0\n", tmp_path)[0][1]
    assert ev.check(f"Evidence: {log(tmp_path)}: part0=14 (the walk, two loads)\n", tmp_path) == []      # a remark in parentheses


def test_a_malformed_header_is_a_finding_never_skipped(tmp_path):
    # m7-retrolint4fix3 review, finding 3: the review's two probes returned no finding
    got = ev.check("x\nEvidence: missing.log passes 10\u201320: hp=80\n- **Evidence:** `missing.log` hp=80\n"
                   "Evidence: missing.log (the walk): hp=80\n", tmp_path)
    assert [n for n, _ in got] == [2, 3, 4], got
    assert "malformed header (its window is not `passes A-B`" in got[0][1] and got[0][1].startswith("evidence missing.log:")
    assert "malformed header (no `:` separates the log from its claims)" in got[1][1]
    assert "malformed header (only `passes A-B` may stand" in got[2][1]
    # A well-formed header still goes to the log.
    assert [x for _, x in ev.check("Evidence: missing.log passes 10-20: hp=80\n", tmp_path)] == \
        ["evidence missing.log is not there: keep the cited log (or name it by an absolute path in the tree that holds it)"]
    got = ev.check("Evidence: `build/pc/x/redux-gauge/` (local, gitignored).\nEvidence: card `a.mcd`: life 30\n"
                   "Evidence: the logs.log-free prose\nEvidence: `missing.log` (the walk).\n", tmp_path)
    assert [n for n, _ in got] == [1, 2, 3, 4]
    assert all("malformed header" in finding for _, finding in got)


def test_evidence_prefix_requires_a_log_path(tmp_path):
    got = ev.check("Evidence: missing.lgo passes 10-20: hp=80\n"
                   "Evidence: passes 10-20: hp=80\n"
                   "Evidence:\n", tmp_path)
    assert [n for n, _ in got] == [1, 2, 3]
    assert all("malformed header (expected a .log path" in finding for _, finding in got)


def test_evidence_prefix_accepts_a_complete_declaration(tmp_path):
    log(tmp_path)
    assert ev.check("- **Evidence:** `probe.log` passes 9600-19400: hits=2 hp@19336=16 (the walk)\n"
                    "Note: `probe.log` (a pointer to the walk).\n", tmp_path) == []


def test_host_only_needs_a_job_an_absolute_path_outside_the_tree_and_no_file(tmp_path, monkeypatch):
    """m7-toolcarry8: the logs an MJS job cannot read (another worktree's build/), for routelint's unchecked notes."""
    tree, gone, there = tmp_path / "tree", tmp_path / "other/probe.log", tmp_path / "kept/probe.log"
    tree.mkdir()
    there.parent.mkdir()
    there.write_text("S pass=1 stage=5\n")
    monkeypatch.delenv("MJS_NODE", raising=False)
    monkeypatch.delenv("MJS_JOB_ID", raising=False)
    assert not ev.host_only(str(gone), tree)                                        # on the host: never
    monkeypatch.setenv("MJS_JOB_ID", "j")
    assert ev.host_only(str(gone), tree)
    assert not ev.host_only(str(there), tree)                                       # readable: checked in full
    assert not ev.host_only("build/probe.log", tree)                                # relative: the tree's own log
    assert not ev.host_only(str(tree / "build/probe.log"), tree)                    # absolute but inside the tree
    msg = f"entry e: evidence {gone} is not there: keep the cited log (or name it by an absolute path in the tree that holds it)"
    assert ev.unreachable(msg, tree) == str(gone)
    assert ev.unreachable(f"evidence {gone} has no sample", tree) is None
    found = ev.check(f"Evidence: {gone}: stage@end=5\n", tree)
    assert len(found) == 1 and ev.unreachable(found[0][1], tree) == str(gone)       # check()'s own text is recognised
