"""The lint baseline (user 2026-11-26 "Baseline them"; m7-lintbase1; tools/lint_accepted.py "the baseline", config/lint_baseline/).

Each case builds a small git repository: commit A holds a finding, `lint_accepted.py --baseline A --write` records it, and later
commits are range-checked against A. A rename-only commit skips the baseline finding; a body edit, a new finding and an unproven
rename count."""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import lint_accepted  # noqa: E402

TOOLS = ROOT / "tools"
# The D7 shape (an address held across a call for one later read): devicelint flags it in every MATCHING function.
BODY = ("    u8 *g = (u8 *)a + 0x348;\n    if (a->f03 == 2) {\n        func_8002F9C4(a);\n        return;\n    }\n"
        "    a->f56 = g[0];\n    func_8002F9C4(a);\n}\n")
SRC = "/* st05 */\nvoid func_8002F9C4(StgRec *a);\n\nvoid func_80101000(StgRec *a) {\n" + BODY
UNIT = "src/ovl/st05/title_intro_raid_scenes.c"
SYMS = "config/symbols.us.ovl.st05.txt"


def run(cwd, *args, ok=(0,)):
    r = subprocess.run(list(args), cwd=cwd, capture_output=True, text=True)
    assert r.returncode in ok, r.stdout + r.stderr
    return r


def commit(repo, files, msg):
    for path, text in files.items():
        p = repo / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text)
    run(repo, "git", "add", "-A")
    run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit", "-q", "-m", msg)
    return run(repo, "git", "rev-parse", "HEAD").stdout.strip()


@pytest.fixture
def repo(tmp_path):
    run(tmp_path, "git", "init", "-q")
    (tmp_path / "include").mkdir()
    (tmp_path / "include/common.h").write_text("/* empty */\n")
    base = commit(tmp_path, {UNIT: SRC, SYMS: "func_8002F9C4 = 0x8002F9C4;\n"}, "base")
    return tmp_path, base


def py(repo, tool, *args, ok=(0, 1)):
    return run(repo, sys.executable, str(TOOLS / tool), *args, ok=ok)


def write_baseline(repo, base, *tools):
    r = py(repo, "lint_accepted.py", "--baseline", base, *[a for t in tools for a in ("--tool", t)], "--write", ok=(0,))
    return r


def devicelint(repo, a, b):
    return py(repo, "devicelint.py", "--range", a, b)


def test_the_finding_is_recorded_with_its_key(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    entries = lint_accepted.Baseline(root=str(repo)).entries()
    assert len(entries) == 1, entries
    e = entries[0]
    assert e["kind"] == "baseline" and e["tool"] == "devicelint" and e["rule"] == "D7 early-address"
    assert e["file"] == UNIT and e["function"] == "func_80101000" and e["base"] == base
    assert e["ruling"] == "user 2026-11-26 Baseline them"
    assert "line +" in e["text"], e["text"]          # a line number counted from the definition's first line
    assert (repo / "config/lint_baseline/devicelint.ovl.st05.yaml").is_file()


def test_a_rename_only_commit_skips_the_baseline_finding(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    # a [sym] naming pass: the function's own default name gets a name with its symbol row, and a comment above it
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "/* What it does. */\nvoid Stg_test_hold"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "BASELINE (bl-devicelint-ovl.st05-func_80101000-1): src/ovl/st05/title_intro_raid_scenes.c:" in r.stdout
    assert ": Stg_test_hold: [D7 early-address]" in r.stdout
    assert "devicelint --range: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr


def test_a_body_edit_counts_again(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    head = commit(repo, {UNIT: SRC.replace("a->f03 == 2", "a->f03 == 3")}, "edit")     # same finding text, one token changed
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    assert "devicelint --range: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr


def test_a_rename_plus_a_body_edit_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold").replace("== 2", "== 4"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_an_unproven_rename_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    # the new name has no symbol row at the old spelling's address: no rename proof
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold")}, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_callee_moved_to_another_symbol_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    src = SRC.replace("void func_8002F9C4(StgRec *a);", "void func_8002F9C4(StgRec *a);\nvoid func_8002FA00(StgRec *a);")
    head = commit(repo, {UNIT: src.replace("        func_8002F9C4(a);\n        return;", "        func_8002FA00(a);\n        return;")},
                  "[sym] st05: call")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_new_finding_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    head = commit(repo, {UNIT: SRC + "\nvoid func_80101100(StgRec *a) {\n" + BODY}, "add a twin")
    r = devicelint(repo, base, head)
    assert r.returncode == 1, r.stdout + r.stderr
    assert ": func_80101100: [D7 early-address]" in r.stdout and "BASELINE" not in r.stdout
    assert "devicelint --range: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr


def late_start(repo, base):
    """A range start before the function existed (m7-lintrename1): the range base (lint_accepted.RangeBase) has no finding to carry,
    so only the baseline entry can take one; the baseline cases that corrupt an entry test the entry alone."""
    run(repo, "git", "checkout", "-q", "--detach", base)
    run(repo, "git", "checkout", "-q", "-b", "late")
    start = run(repo, "git", "rev-parse", f"{base}").stdout.strip()
    run(repo, "git", "checkout", "-q", "--orphan", "early")
    run(repo, "git", "rm", "-rq", "--cached", ".")
    for p in repo.iterdir():
        if p.name != ".git":
            subprocess.run(["rm", "-rf", str(p)], check=True)
    early = commit(repo, {UNIT: "/* st05 */\n", SYMS: "func_8002F9C4 = 0x8002F9C4;\n", "include/common.h": "/* empty */\n"}, "early")
    run(repo, "git", "checkout", "-q", "-f", "late")
    run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "merge", "-q", "--allow-unrelated-histories", "-s", "ours",
        "-m", "join", early)
    assert start != early
    return early


def test_a_changed_finding_text_counts(repo):
    repo, base = repo
    start = late_start(repo, base)
    write_baseline(repo, base, "devicelint")
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    f.write_text(f.read_text().replace("early address", "early addresses"))
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, start, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_an_unchanged_body_hash_is_required(repo):
    repo, base = repo
    start = late_start(repo, base)
    write_baseline(repo, base, "devicelint")
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    text = f.read_text()
    old = json.loads(next(l for l in text.splitlines() if l.startswith("  body_sha256: ")).split(": ", 1)[1])
    f.write_text(text.replace(old, "0" * 64))
    head = commit(repo, {UNIT: SRC.replace("void func_80101000", "void Stg_test_hold"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = devicelint(repo, start, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_the_generator_reproduces_the_files(repo):
    repo, base = repo
    commit(repo, {UNIT: SRC + "\nvoid func_80101100(StgRec *a) {\n" + BODY}, "two findings")
    tip = run(repo, "git", "rev-parse", "HEAD").stdout.strip()
    write_baseline(repo, tip, "devicelint", "extentlint", "fakematch")
    first = {p.name: p.read_text() for p in (repo / "config/lint_baseline").iterdir()}
    assert py(repo, "lint_accepted.py", "--baseline", tip, "--tool", "devicelint", "--check", ok=(0,)).returncode == 0
    write_baseline(repo, tip, "devicelint", "extentlint", "fakematch")
    assert {p.name: p.read_text() for p in (repo / "config/lint_baseline").iterdir()} == first
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    f.write_text(f.read_text().replace("func_80101100-1", "func_80101100-9"))
    r = py(repo, "lint_accepted.py", "--baseline", tip, "--tool", "devicelint", "--check")
    assert r.returncode == 1 and "differs from what" in r.stdout, r.stdout + r.stderr
    # a stale file of the tool is reported too, and --write removes it
    (repo / "config/lint_baseline/devicelint.ovl.st09.yaml").write_text("# stale\n")
    assert "devicelint.ovl.st09.yaml differs" in py(repo, "lint_accepted.py", "--baseline", tip, "--tool", "devicelint",
                                                       "--check").stdout
    write_baseline(repo, tip, "devicelint")
    assert not (repo / "config/lint_baseline/devicelint.ovl.st09.yaml").exists()


@pytest.mark.parametrize("field,value,msg", [
    ("ruling", "orchestrator", "ruling must be"), ("base", "abc", "base is not"), ("kind", "accepted", "kind must be"),
    ("body_sha256", "x", "body_sha256 is not"), ("file", "src/ovl/st06/area_spawns_and_city_hall_scenes.c", "not of this file's scope")])
def test_bad_baseline_entries_are_load_errors(repo, field, value, msg):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    f = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    lines = f.read_text().splitlines()
    lines = [f"  {field}: {json.dumps(value)}" if l.startswith(f"  {field}: ") else l for l in lines]
    f.write_text("\n".join(lines) + "\n")
    with pytest.raises(lint_accepted.LoadError, match=msg):
        lint_accepted.Baseline(root=str(repo)).entries()


def test_a_working_tree_matches_only_an_unchanged_body(repo):
    repo, base = repo
    b = lint_accepted.Baseline(root=str(repo))
    text = SRC
    e = {"id": "x", "kind": "baseline", "tool": "formlint", "rule": "PLAIN MATCHES", "file": UNIT, "function": "func_80101000",
         "text": "`g` read twice at line +6: apply it", "body_sha256": lint_accepted.definition_sha(text, "func_80101000"),
         "base": base, "ruling": lint_accepted.BASELINE_RULING}
    b._entries = [e]
    # the same body at HEAD None (a working tree): matched; the line counted from the definition (line 4)
    assert b.match("formlint", "PLAIN MATCHES", UNIT, "func_80101000", "`g` read twice at line 10: apply it", text, None) == "x"
    assert b.skipped == 1
    # renamed: no revision to prove the rename against, no match
    renamed = text.replace("func_80101000", "Stg_test_hold")
    assert b.match("formlint", "PLAIN MATCHES", UNIT, "Stg_test_hold", "`g` read twice at line 10: apply it", renamed, None) is None
    # another rule or text: no match
    assert b.match("formlint", "NEEDED without a comment", UNIT, "func_80101000", "`g` read twice at line 10: apply it", text, None) is None
    assert b.match("formlint", "PLAIN MATCHES", UNIT, "func_80101000", "`g` read twice at line 11: apply it", text, None) is None


def assert_baseline_base_reachable(repo, base):
    """A staged merge holds the incoming census history in MERGE_HEAD until committed."""
    heads = ["HEAD"]
    merge = run(repo, "git", "rev-parse", "-q", "--verify", "MERGE_HEAD", ok=(0, 1))
    if merge.returncode == 0:
        heads.append("MERGE_HEAD")
    assert any(run(repo, "git", "merge-base", "--is-ancestor", base, head, ok=(0, 1)).returncode == 0
               for head in heads), f"baseline base {base} is not in {' or '.join(heads)} history"


def test_baseline_base_on_incoming_staged_merge(repo, monkeypatch):
    repo, original = repo
    run(repo, "git", "checkout", "-q", "-b", "incoming")
    census = commit(repo, {"incoming.txt": "incoming\n"}, "incoming census base")
    write_baseline(repo, census, "devicelint")
    commit(repo, {}, "record census")
    run(repo, "git", "checkout", "-q", "-b", "target", original)
    commit(repo, {"target.txt": "target\n"}, "target diverges")
    # An existing commit outside both histories, rather than a missing object.
    tree = run(repo, "git", "rev-parse", "HEAD^{tree}").stdout.strip()
    unrelated = run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "commit-tree", tree,
                    "-m", "unrelated root").stdout.strip()
    assert_baseline_base_reachable(repo, original)
    with pytest.raises(AssertionError, match="not in HEAD history"):
        assert_baseline_base_reachable(repo, census)
    with pytest.raises(AssertionError, match="not in HEAD history"):
        assert_baseline_base_reachable(repo, unrelated)
    run(repo, "git", "-c", "user.name=t", "-c", "user.email=t@t", "merge", "--no-ff", "--no-commit", "incoming")
    try:
        assert run(repo, "git", "merge-base", "--is-ancestor", census, "HEAD", ok=(1,)).returncode == 1
        monkeypatch.setattr(sys.modules[__name__], "ROOT", repo)
        test_the_real_baseline_loads()
        baseline = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
        baseline.write_text(baseline.read_text().replace(census, unrelated))
        with pytest.raises(AssertionError, match="not in HEAD or MERGE_HEAD history"):
            test_the_real_baseline_loads()
    finally:
        run(repo, "git", "restore", "config/lint_baseline")
        run(repo, "git", "merge", "--abort")
    with pytest.raises(AssertionError, match="not in HEAD history"):
        assert_baseline_base_reachable(repo, census)


ST06_PICK_BASELINE_ID = "bl-fakematch-ovl.st06-Stg_near_mode2_pick-1"
ST00_DIE_BASELINE_ID = "bl-devicelint-ovl.st00-Stg_shootable_object_die-1"
# The namefin2/3 renames were already present at the nameglob2 merge. (m7-frenb1fix1 dropped the st17 St17_group_06_step_scene_scripts
# split row: the body is MATCHING since, with no split cast finding left.)
NAMEGLOB2_BASE = "928e8f4b88c5697ccd365c140c084a030f33ee7d"
NAMEGLOB2_ROWS = (
    "bl-devicelint-ovl.st03-func_8011006C-1",
    "bl-fakematch-ovl.st1a-split-Stg_enemy_hit_step-1",
    "bl-fakematch-ovl.st09-split-Stg_ground_check_flags-1",
    "bl-fakematch-ovl.st14-split-Stg_ground_check_flags-1",
    "bl-fakematch-ovl.st1a-split-Stg_ground_check_flags-1",
)
# m7-frenb1fix1: m7-frenb1 r1's member renames changed these bodies in ways the rename prover cannot follow; each row is the exact
# key at the lane4 revision below, where every body is the final one. (m7-frenb1fix2: st13 Stg_actor_chaser_frame_update's retype
# was withdrawn, its body and census row are back to the pre-frenb1 ones; Title_step_cue_00_timed_actor_modes's slots[] edit is no rename:
# its finding is a hand entry of config/lint_accepted.yaml, fm-st00-title-cue00-scenerec, not a pin.)
FRENB1FIX1_BASE = "0b8dda2ccff30758fc4c10b6d61f3a8b345bb5a9"
FRENB1FIX1_ROWS = (
    "bl-fakematch-ovl.st00-St00_setup_ruin_exit_scene-1",
    "bl-fakematch-main.stage_fx-StgFx_spray-1",
    "bl-fakematch-ovl.st1a-Stg_init_actor_record-1",
    "bl-fakematch-ovl.st1a-Stg_actor_chaser_frame_update-1",
    "bl-fakematch-ovl.st1a-St1a_init_carrier_attachment-1",
    "bl-fakematch-ovl.st1a-Stg_init_scaled_motion-1",
    "bl-fakematch-ovl.st1d-Stg_init_actor_record-1",
    "bl-fakematch-ovl.st1d-Stg_init_actor_with_children-1",
    "bl-fakematch-ovl.st12-St12_step_actor_model_matrix-1",
    "bl-devicelint-split-alias-ovl.st1d-Stg_init_actor_with_children-1",
    "bl-devicelint-split-alias-ovl.st1d-Stg_init_actor_with_children-2",
    "bl-devicelint-split-alias-ovl.st1d-Stg_init_actor_with_children-3",
    "bl-devicelint-split-alias-ovl.st1d-Stg_init_actor_with_children-4",
    # The same four st1a bodies keyed with the text a range check prints when its base precedes c32680e413a0 (m7-frenb1 r1's
    # st1a row): fakematch then diffs the shared header from that base, so the first refused header change differs.
    "bl-fakematch-ovl.st1a-Stg_init_actor_record-2",
    "bl-fakematch-ovl.st1a-Stg_actor_chaser_frame_update-2",
    "bl-fakematch-ovl.st1a-St1a_init_carrier_attachment-2",
    "bl-fakematch-ovl.st1a-Stg_init_scaled_motion-2",
    # The st08 D5 frame-slot row (text unchanged) re-keyed to the body m7-frenb1 r1's field renames left.
    "bl-devicelint-ovl.st08-St08_init_y_turned_model_object-1",
)
# m7-frenb1fix2: st13 Stg_actor_chaser_frame_update's census finding (the d9cd66a0d9af promotion; text unchanged) re-keyed at the
# restore commit ae69fac01a: m7-frenb1 r1's retype 103256d862 and its withdrawal ae69fac01a are a round trip, the body at the restore
# is token-identical to acabe5acc4's (no rename claimed: an empty diff); the other added causal commits are the proved [sym] renames.
FRENB1FIX2_RESTORED = {"bl-fakematch-ovl.st13-Stg_actor_chaser_frame_update-1": "ae69fac01ab9886d6b95c5178505ddff448147ab"}
# m7-frenb2 r1: batch 2's field renames changed these bodies (rename-only; the prover cannot follow a unit-local record rename or a
# line it re-reports); each row is the exact key at the lane4 revision below, the last rename row, where every body is the final one.
# The fakematch -2 rows are the same keys with the text a range from the batch base f862e5fa6e prints (its shared-header note differs).
# m7-frenb2fix1: the six fakematch history rows are [P20b] re-keys (RENAMEFM-Q1 (a)): rename commits f187ec82a9 (st06) and
# 3cb7a48bdc (st17) change identifiers only, make check byte-identical and make pc-check green at each.
FRENB2_BASE = "8e7662e5d8d4f6dcf9f1229494afa8017f75dbc4"
FRENB2_ROWS = (
    "bl-fakematch-ovl.st06-St06_spawn_actor_from_source-1",
    "bl-fakematch-ovl.st06-St06_spawn_actor_from_source-2",
    "bl-fakematch-ovl.st06-St06_spawn_actor_pair_from_sources-1",
    "bl-fakematch-ovl.st06-St06_spawn_actor_pair_from_sources-2",
    "bl-fakematch-ovl.st17-St17_init_random_drift_motion-1",
    "bl-fakematch-ovl.st17-St17_init_random_drift_motion-2",
    "bl-devicelint-ovl.st06-Stg_homing_shot_init-1",
    "bl-devicelint-promotion-ovl.st06-St06_spawn_actor_pair_from_sources-1",
    "bl-devicelint-split-alias-ovl.st06-St06_spawn_actor_from_source-1",
    "bl-devicelint-split-alias-ovl.st06-St06_spawn_actor_pair_from_sources-1",
    "bl-devicelint-ovl.st17-St17_step_point_timers-1",
    "bl-extentlint-ovl.st0a-Stg_step_woods_homing_object-1",
)
# m7-frenb3 r1: batch 3's member renames changed these bodies; each is a [P20b] re-key (RENAMEFM-Q1 (a)): the 14 row commits
# change identifiers only (identifier-only token scan), make check byte-identical and make pc-check green at each. Keys at the last
# rename row 95ed0b601c, where every body is the final one; the fakematch -2/-3 rows hold the text a range from the batch base
# 431b468619 prints. The devicelint split-alias and st0b split rows (st0b split moved here from NAMEGLOB2_ROWS) were re-keyed in place.
FRENB3_BASE = "95ed0b601ce7cbda208281ddfcd9abffe63df928"
FRENB3_ROWS = (
    "bl-fakematch-ovl.st02-St02_step_tumbling_arc_fx-1",
    "bl-fakematch-ovl.st02-St02_step_tumbling_arc_fx-2",
    "bl-fakematch-ovl.st06-St06_init_city_hall_linked_slots-1",
    "bl-fakematch-ovl.st0b-Stg_init_lake_multipart_actor-1",
    "bl-fakematch-ovl.st0b-Stg_init_lake_multipart_actor-2",
    "bl-fakematch-ovl.st0b-Stg_update_multi_part_actor-1",
    "bl-fakematch-ovl.st0b-Stg_update_multi_part_actor-2",
    "bl-fakematch-ovl.st0b-Stg_waypoint_component_step-1",
    "bl-fakematch-ovl.st0b-Stg_waypoint_component_step-2",
    "bl-fakematch-ovl.st0d-Stg_step_scene_model_scripts_and_animation-1",
    "bl-fakematch-ovl.st0e-Stg_init_flagged_model_effect-1",
    "bl-fakematch-ovl.st0e-Stg_init_flagged_model_effect-2",
    "bl-fakematch-ovl.st17-St17_group_0B_step_scene_scripts-1",
    "bl-fakematch-ovl.st18-St18_play_four_frame_uv_anim_once-1",
    "bl-fakematch-ovl.st18-St18_play_four_frame_uv_anim_once-2",
    "bl-fakematch-ovl.st19-St19_init_eight_point_actor-1",
    "bl-fakematch-ovl.st19-St19_init_eight_point_actor-2",
    "bl-fakematch-ovl.st19-St19_sparks_step_draw-1",
    "bl-fakematch-ovl.st19-St19_sparks_step_draw-2",
    "bl-fakematch-ovl.support-Support_draw_weapon_gauge-1",
    "bl-fakematch-ovl.support-Support_draw_weapon_gauge-2",
    "bl-devicelint-split-alias-ovl.st06-St06_init_city_hall_linked_slots-1",
    "bl-devicelint-split-alias-ovl.st06-St06_init_city_hall_linked_slots-2",
    "bl-devicelint-split-alias-ovl.st06-St06_init_city_hall_linked_slots-3",
    "bl-devicelint-split-alias-ovl.st06-St06_init_city_hall_linked_slots-4",
    "bl-devicelint-split-alias-ovl.st06-St06_init_city_hall_linked_slots-5",
    "bl-devicelint-split-alias-ovl.st0b-Stg_init_lake_multipart_actor-1",
    "bl-devicelint-split-alias-ovl.st0b-Stg_init_lake_multipart_actor-2",
    "bl-devicelint-split-alias-ovl.st0b-Stg_init_lake_multipart_actor-3",
    "bl-devicelint-split-alias-ovl.st0b-Stg_init_lake_multipart_actor-4",
    "bl-devicelint-split-alias-ovl.st0b-Stg_init_lake_multipart_actor-5",
    "bl-fakematch-ovl.st0b-split-Stg_init_lake_multipart_actor-1",
    "bl-fakematch-ovl.st0b-split-Stg_init_lake_multipart_actor-2",
    "bl-devicelint-split-ovl.st0b-Stg_init_lake_multipart_actor-1",
    "bl-devicelint-split-ovl.st0b-Stg_init_lake_multipart_actor-2",
    "bl-devicelint-ovl.st06-Stg_update_flyer-1",
)
# m7-frenb4 r1: batch 4's member renames changed these bodies; each is a [P20b] re-key (RENAMEFM-Q1 (a)): the 19 row commits
# (b7ef548df2..139f5b355d, plus the comment-only cac67aa664 and 51d0b203cb) change identifiers only, make check byte-identical and
# make pc-check green at each. Keys at 51d0b203cb, where every body is the final one; a fakematch -2 row holds the text a range from
# the batch base 292b2109b9 prints. The st05 companion split rows (moved here from NAMEGLOB2_ROWS), the st09 split row, the st04 D5
# row and the shl_03 extentlint row were re-keyed in place; the shl_0b D22 row is the inherited cast row SH's renames re-exposed.
# Second commit: the st05 companion's devicelint split-cast row (new, inherited), the st0a/st14/st1d formlint rows (re-keyed in place)
# and the st0e knockback formlint row (new, inherited).
FRENB4_BASE = "51d0b203cb51d8d21cffd4b34083af7a3f89585f"
FRENB4_ROWS = (
    "bl-fakematch-main.camera-Camera_scene_reset-1",
    "bl-fakematch-main.camera-Camera_scene_reset-2",
    "bl-fakematch-main.camera-Camera_scene_step-1",
    "bl-fakematch-main.camera-Camera_scene_step-2",
    "bl-fakematch-main.camera-Camera_scene_step-3",
    "bl-fakematch-ovl.st03-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st04-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st05-Stg_init_actor_companion-1",
    "bl-fakematch-ovl.st05-Stg_init_actor_companion-2",
    "bl-fakematch-ovl.st05-St05_init_kind9_scene_actor-1",
    "bl-fakematch-ovl.st05-St05_init_kind9_scene_actor-2",
    "bl-fakematch-ovl.st05-Stg_route_choose_move_state-1",
    "bl-fakematch-ovl.st05-Stg_route_choose_move_state-2",
    "bl-fakematch-ovl.st05-Stg_track_place_record-1",
    "bl-fakematch-ovl.st08-Stg_track_place_record-1",
    "bl-fakematch-ovl.st0a-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st0a-Stg_launch_from_third_point-1",
    "bl-fakematch-ovl.st0b-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st0c-Stg_launch_from_third_point-1",
    "bl-fakematch-ovl.st0d-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st10-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st10-Stg_launch_from_third_point-1",
    "bl-fakematch-ovl.st11-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st11-Stg_launch_from_third_point-1",
    "bl-fakematch-ovl.st12-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st19-Stg_near_mode2_pick-1",
    "bl-fakematch-ovl.st1d-St1d_step_countdown_point_fx-1",
    "bl-fakematch-ovl.st05-split-Stg_init_actor_companion-1",
    "bl-devicelint-split-alias-ovl.st05-Stg_init_actor_companion-1",
    "bl-devicelint-split-alias-ovl.st05-Stg_init_actor_companion-2",
    "bl-devicelint-split-alias-ovl.st05-Stg_init_actor_companion-3",
    "bl-devicelint-split-alias-ovl.st05-Stg_init_actor_companion-4",
    "bl-devicelint-split-alias-ovl.st05-Stg_init_actor_companion-5",
    "bl-fakematch-ovl.st09-split-Stg_shootable_object_die-1",
    "bl-devicelint-ovl.st04-Stg_award_a_init-1",
    "bl-extentlint-ovl.shl_03-Shl03_spawn_impact-1",
    "bl-devicelint-ovl.shl_0b-Shl_update_airborne_effect-1",
    "bl-devicelint-split-ovl.st05-Stg_init_actor_companion-1",
    "bl-formlint-ovl.st0a-Stg_particle_emitter_step-1",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-1",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-2",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-3",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-4",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-5",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-6",
    "bl-formlint-ovl.st14-Stg_actor_hop_step-7",
    "bl-formlint-ovl.st1d-Stg_gunner_update-1",
    "bl-formlint-ovl.st1d-Stg_gunner_update-2",
    "bl-formlint-ovl.st1d-Stg_gunner_update-3",
    "bl-formlint-ovl.st1d-Stg_gunner_update-4",
    "bl-formlint-ovl.st1d-Stg_gunner_update-5",
    "bl-formlint-ovl.st1d-Stg_gunner_update-6",
    "bl-formlint-ovl.st1d-Stg_gunner_update-7",
    "bl-formlint-ovl.st1d-Stg_gunner_update-8",
    "bl-formlint-ovl.st0e-Stg_actor_knockback_step-1",
)
# m7-lintsweep1fix1 r1 ([P20b], review P2 #1 of m7-lintsweep1 r1): rows whose bodies only identifier renames changed after their
# old base (the identifiers-only token scan of every step, MJS 261220-224414-2f42c5), re-keyed in place at lane4 1753f708c4: history
# key, body hash and the text the history walk prints there. The St17_group_09 rows moved here from FRENB3_ROWS; St17_group_0B -2 is
# the second text the same walk prints (own rename note).
LINTSWEEP1FIX1_BASE = "1753f708c41f17dd33508217e6b2f3c86b75cd37"
LINTSWEEP1FIX1_ROWS = (
    "bl-fakematch-ovl.st0c-Stg_actor_shadow_step-1",
    "bl-fakematch-ovl.st17-St17_group_0B_actor_update-1",
    "bl-fakematch-ovl.st17-St17_group_0B_actor_update-2",
    "bl-fakematch-ovl.st17-St17_group_09_step_scene_scripts-1",
    "bl-fakematch-ovl.st17-St17_group_09_step_scene_scripts-2",
    "bl-fakematch-ovl.st17-St17_group_09_step_scene_scripts-3",
    "bl-devicelint-split-alias-ovl.st09-Stg_ground_check_flags-1",
    "bl-devicelint-split-alias-ovl.st14-Stg_ground_check_flags-1",
    "bl-devicelint-split-alias-ovl.st1a-Stg_ground_check_flags-1",
)
# Rows whose body was renamed after their census, each pinned by exact entry ID.
PINNED_RENAME_BASES = {
    **FRENB1FIX2_RESTORED,
    **dict.fromkeys(NAMEGLOB2_ROWS, NAMEGLOB2_BASE),
    **dict.fromkeys(FRENB1FIX1_ROWS, FRENB1FIX1_BASE),
    **dict.fromkeys(FRENB2_ROWS, FRENB2_BASE),
    **dict.fromkeys(FRENB3_ROWS, FRENB3_BASE),
    **dict.fromkeys(FRENB4_ROWS, FRENB4_BASE),
    **dict.fromkeys(LINTSWEEP1FIX1_ROWS, LINTSWEEP1FIX1_BASE),
    # m7-lane8carry2: 8f891d02b825 renamed this body's callee to Stg_near_stand_anim.
    ST06_PICK_BASELINE_ID: "8f891d02b8251e087b4de3fe3013a5fda3f382aa",
    # m7-gname11 (merged d4cfa7da24) renamed D_8011CB08 on the cast line; m7-gname11fix1 keyed the row to the promotion/split-cast
    # census revision 3e08e76a8d (the devicelint census ab4aa9f2a6 has the body before its f46 -> vel_y field rename; m7-baselinered1).
    ST00_DIE_BASELINE_ID: "3e08e76a8db481b5bc449fd0a7f343d9a1195369",
}


def test_the_real_baseline_loads():
    if not (ROOT / "config/lint_baseline").is_dir():
        pytest.skip("no baseline files")
    entries = lint_accepted.Baseline(root=str(ROOT)).entries()
    assert entries and all(e["ruling"] == lint_accepted.BASELINE_RULING for e in entries)
    # Original, promotion/alias and split-cast censuses were taken separately.
    bases = {}
    for entry in entries:
        if entry["id"] in PINNED_RENAME_BASES:
            assert entry["base"] == PINNED_RENAME_BASES[entry["id"]], entry["id"]
            continue
        promotion = entry["id"].startswith(("bl-devicelint-promotion-", "bl-devicelint-split-alias-"))
        split_cast = entry["tool"] == "fakematch" and entry["rule"] == "ps1-split"
        # m7-exrekey1 (EX-Q1 (a)): the extentlint census was re-keyed apart (`--rekey`), to one base of its own.
        census = (promotion, split_cast, entry["tool"] == "extentlint")
        assert entry["base"] == bases.setdefault(census, entry["base"]), entry["id"]
    for base in {entry["base"] for entry in entries}:
        assert_baseline_base_reachable(ROOT, base)
    for p in (ROOT / "config/lint_baseline").iterdir():
        assert p.stat().st_size < 512 * 1024, p


def test_a_second_st06_row_cannot_use_the_rename_revision(monkeypatch):
    a_second_row_cannot_use_the_rename_revision(monkeypatch, ST06_PICK_BASELINE_ID)


def test_a_second_st00_row_cannot_use_the_rename_revision(monkeypatch):
    a_second_row_cannot_use_the_rename_revision(monkeypatch, ST00_DIE_BASELINE_ID)


def show_pinned(rev, path):
    """`path` at the pinned revision `rev`; a file renamed since (m7-filenames1: the row's `file` names the new path) is read
    under the one path git's rename detection maps it from, else the test fails (never another file's text)."""
    r = run(ROOT, "git", "show", f"{rev}:{path}", ok=(0, 128))
    if r.returncode == 0:
        return r.stdout
    moved = run(ROOT, "git", "diff", "--name-status", "--find-renames", "-l0", "--diff-filter=R", rev, "HEAD", "--", "src/").stdout
    old = [f[1] for f in (ln.split("\t") for ln in moved.splitlines()) if len(f) == 3 and f[2] == path]
    assert len(old) == 1, f"{path}: not at {rev} and not one rename since ({old})"
    return run(ROOT, "git", "show", f"{rev}:{old[0]}").stdout


def test_nameglob2_pins_only_the_renamed_bodies():
    rows = {e["id"]: e for e in lint_accepted.Baseline(root=str(ROOT)).entries()}
    for key in NAMEGLOB2_ROWS:
        row = rows[key]
        source = show_pinned(NAMEGLOB2_BASE, row["file"])
        assert lint_accepted.definition_sha(source, row["function"]) == row["body_sha256"], key


def test_frenb1fix1_pins_only_the_renamed_bodies():
    rows = {e["id"]: e for e in lint_accepted.Baseline(root=str(ROOT)).entries()}
    for key in FRENB1FIX1_ROWS:
        row = rows[key]
        source = show_pinned(FRENB1FIX1_BASE, row["file"])
        assert lint_accepted.definition_sha(source, row["function"]) == row["body_sha256"], key


def test_frenb2_pins_only_the_renamed_bodies():
    rows = {e["id"]: e for e in lint_accepted.Baseline(root=str(ROOT)).entries()}
    for key in FRENB2_ROWS:
        row = rows[key]
        assert row["base"] == FRENB2_BASE, key
        source = show_pinned(FRENB2_BASE, row["file"])
        assert lint_accepted.definition_sha(source, row["function"]) == row["body_sha256"], key


def test_lintsweep1fix1_pins_only_the_renamed_bodies():
    rows = {e["id"]: e for e in lint_accepted.Baseline(root=str(ROOT)).entries()}
    for key in LINTSWEEP1FIX1_ROWS:
        row = rows[key]
        assert row["base"] == LINTSWEEP1FIX1_BASE, key
        source = show_pinned(LINTSWEEP1FIX1_BASE, row["file"])
        assert lint_accepted.definition_sha(source, row["function"]) == row["body_sha256"], key


def a_second_row_cannot_use_the_rename_revision(monkeypatch, pinned_id):
    entries = lint_accepted.Baseline(root=str(ROOT)).entries()
    pinned = next((entry for entry in entries if entry["id"] == pinned_id), None)
    assert pinned is not None, f"missing pinned baseline row {pinned_id}"
    second = {**pinned, "id": pinned_id[:-1] + "2"}
    monkeypatch.setattr(lint_accepted.Baseline, "entries", lambda self: [*entries, second])
    with pytest.raises(AssertionError, match=second["id"]):
        test_the_real_baseline_loads()


# --- fakematch history and extentlint ------------------------------------------------------------------------------------------------

MARK = "/* FAKEMATCH(D7): a pointer held across a call (refused 2026-11-02) */\n"
TAIL = "    a->f08 = 5;\n    a->f0c = 7;\n"


def history_repo(tmp_path):
    """A promotion whose body is not the FUNCTIONAL one it replaced: master's history finding (commit P), baselined at P."""
    run(tmp_path, "git", "init", "-q")
    fun = (f"#ifdef NON_MATCHING\nvoid func_80101000(StgRec *a) {{\n    a->f04 = 1;\n{TAIL}}}\n#else\n"
           f"INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n    {"st05_Stg_test_hold", t},\n',
                      SYMS: "func_8002F9C4 = 0x8002F9C4;\n", "include/common.h": "\n"}, "base")
    p = commit(tmp_path, {UNIT: MARK + f"void func_80101000(StgRec *a) {{\n    a->f04 = 2;\n{TAIL}}}\n"}, "promote")
    write_baseline(tmp_path, p, "fakematch")
    return p


def fm(repo, base):
    # --all-bodies (m7-fmrange1): these cases test the baseline's history key on an empty range, so every marked body is judged.
    return py(repo, "fakematch.py", "--check", "--range", base, "--all-bodies", "src")


def test_a_history_finding_is_skipped_on_an_unchanged_body_and_counts_after_an_edit(tmp_path):
    p = history_repo(tmp_path)
    entries = lint_accepted.Baseline(root=str(tmp_path)).entries()
    assert [e["tool"] for e in entries] == ["fakematch"] and entries[0]["commits"] == p, entries
    head = commit(tmp_path, {UNIT: (tmp_path / UNIT).read_text().replace("    a->f04 = 2;", "    /* why */\n    a->f04 = 2;")},
                  "a comment")
    r = fm(tmp_path, head)
    assert r.returncode == 0 and "BASELINE (bl-fakematch-ovl.st05-func_80101000-1): src/ovl/st05/title_intro_raid_scenes.c: func_80101000: " in r.stdout, \
        r.stdout + r.stderr
    assert "fakematch --check: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr
    edit = commit(tmp_path, {UNIT: (tmp_path / UNIT).read_text().replace("a->f0c = 7;", "a->f0c = 8;")}, "an edit")
    r = fm(tmp_path, edit)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_an_extentlint_hit_is_skipped_on_a_rename_only_commit(repo):
    repo, base = repo
    # extentlint flags only changed lines: the rename (a default parameter name and the function's own) touches the hit's line
    src = (SRC.replace("    a->f56 = g[0];", "    a->f56 = *((u8 *)a + 0xEC);").replace("(StgRec *a) {", "(StgRec *arg0) {")
           .replace("a->", "arg0->").replace("(a)", "(arg0)").replace("(u8 *)a ", "(u8 *)arg0 "))
    base = commit(repo, {UNIT: src}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    assert any(e["tool"] == "extentlint" for e in lint_accepted.Baseline(root=str(repo)).entries())
    head = commit(repo, {UNIT: src.replace("void func_80101000", "/* a comment */\nvoid Stg_test_hold").replace("arg0", "rec"),
                         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}, "[sym] st05: name it")
    r = py(repo, "extentlint.py", "--range", base, head)
    assert r.returncode == 0 and "BASELINE (bl-extentlint-ovl.st05-func_80101000-1): LINT src/ovl/st05/title_intro_raid_scenes.c: line " in r.stdout, \
        r.stdout + r.stderr
    assert "extentlint --range: 0 hit(s), 2 baseline finding(s) skipped" in r.stderr   # both byte views of the body
    edit = commit(repo, {UNIT: (repo / UNIT).read_text().replace("== 2", "== 5")}, "edit")
    r = py(repo, "extentlint.py", "--range", base, edit)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


# --- m7-lintbase1fix: the whole rename proof per step, and the exact history key ----------------------------------------------------

REC_H = "typedef struct StgRec {\n    char f03;\n    char mode;\n    char f56;\n} StgRec;\n"
INC_SRC = '#include "rec.h"\n' + SRC


@pytest.fixture
def member_repo(tmp_path):
    """The D7 finding of `repo`, with StgRec declared in a shared header and the overlay cpp config the rename proof preprocesses with."""
    run(tmp_path, "git", "init", "-q")
    base = commit(tmp_path, {
        UNIT: INC_SRC, "include/rec.h": REC_H, SYMS: "func_8002F9C4 = 0x8002F9C4;\n",
        "config/units.us.yaml": "overlays: {compiler: overlays}\n",
        "config/compilers.yaml": ("default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
                                  "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")}, "base")
    write_baseline(tmp_path, base, "devicelint")
    assert len(lint_accepted.Baseline(root=str(tmp_path)).entries()) == 1
    return tmp_path, base


def test_a_default_member_swapped_for_another_member_counts(member_repo):
    """Review P2 #1: `a->f03` (a default-looking member name) changed to the existing member `a->mode` in a [sym] commit, no header
    change. sym_renames alone would map f03 -> mode; the whole proof refuses it (a member name: sym_shared_names)."""
    repo, base = member_repo
    head = commit(repo, {UNIT: INC_SRC.replace("a->f03 == 2", "a->mode == 2")}, "[sym] st05: name the mode member")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    assert "devicelint --range: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr


def test_a_shared_header_member_rename_skips_the_baseline_finding(member_repo):
    """The control: the header renames the member f03 -> state and the body follows in the same commit (rulings 8/9, the whole-unit
    proof under the PS1 and PC preprocessors): rename-only, so the finding stays baselined."""
    repo, base = member_repo
    head = commit(repo, {"include/rec.h": REC_H.replace("char f03;", "char state;"),
                         UNIT: INC_SRC.replace("a->f03 == 2", "a->state == 2")}, "[sym] st05: name the state member")
    r = devicelint(repo, base, head)
    assert r.returncode == 0 and "BASELINE (bl-devicelint-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr
    assert "devicelint --range: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr


def test_an_edit_then_a_restore_counts_again(member_repo):
    """Every step after BASE is proved on its own: an edit and its restore, then a proved rename, count. (An edit and its restore
    alone leave the endpoints equal, and devicelint --range lints no unchanged function; the rename alone is skipped: control.)"""
    repo, base = member_repo
    named = {UNIT: INC_SRC.replace("void func_80101000", "void Stg_test_hold"),
             SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}
    alone = commit(repo, named, "[sym] st05: name it")
    r = devicelint(repo, base, alone)
    assert r.returncode == 0 and "BASELINE (bl-devicelint-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr
    run(repo, "git", "reset", "-q", "--hard", base)
    write_baseline(repo, base, "devicelint")       # the reset removed the files the control's commit had added
    assert len(lint_accepted.Baseline(root=str(repo)).entries()) == 1
    commit(repo, {UNIT: INC_SRC.replace("a->f03 == 2", "a->f03 == 3")}, "edit")
    commit(repo, {UNIT: INC_SRC}, "restore")
    head = commit(repo, named, "[sym] st05: name it")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_history_finding_counts_after_an_edit_and_its_restore(tmp_path):
    """Review P2 #2: the history key is exact. The body and the finding text at HEAD are the baseline's, but the walk's causal
    commits gained the edit and the restore, neither a proved rename: the finding counts again."""
    p = history_repo(tmp_path)
    src = (tmp_path / UNIT).read_text()
    commit(tmp_path, {UNIT: src.replace("a->f0c = 7;", "a->f0c = 8;")}, "an edit")
    head = commit(tmp_path, {UNIT: src}, "restore")
    assert lint_accepted.definition_sha(src, "func_80101000") == lint_accepted.Baseline(root=str(tmp_path)).entries()[0]["body_sha256"]
    r = fm(tmp_path, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    assert "fakematch --check: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr


def test_a_history_finding_stays_baselined_over_a_proved_rename_step(tmp_path):
    """The one allowed difference in the causal key: a commit proved rename-only ([sym], a default-named parameter renamed)."""
    run(tmp_path, "git", "init", "-q")
    fun = (f"#ifdef NON_MATCHING\nvoid func_80101000(StgRec *arg0) {{\n    arg0->f04 = 1;\n}}\n#else\n"
           f"INCLUDE_ASM(\"x\", func_80101000);\n#endif\n")
    commit(tmp_path, {UNIT: fun, "src/pc/functest/main.c": '} tests[] = {\n    {"st05_func_80101000", t},\n',
                      SYMS: "func_8002F9C4 = 0x8002F9C4;\n", "include/common.h": "\n"}, "base")
    promoted = MARK + "void func_80101000(StgRec *arg0) {\n    arg0->f04 = 2;\n}\n"
    p = commit(tmp_path, {UNIT: promoted}, "promote")
    write_baseline(tmp_path, p, "fakematch")
    head = commit(tmp_path, {UNIT: promoted.replace("arg0", "rec")}, "[sym] st05: name the parameter")
    r = fm(tmp_path, head)
    assert r.returncode == 0 and "BASELINE (bl-fakematch-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr
    # the same rename outside a [sym] commit is no proved step: it counts
    run(tmp_path, "git", "reset", "-q", "--hard", p)
    write_baseline(tmp_path, p, "fakematch")       # the reset removed the files the [sym] commit had added
    assert len(lint_accepted.Baseline(root=str(tmp_path)).entries()) == 1
    head = commit(tmp_path, {UNIT: promoted.replace("arg0", "rec")}, "rename the parameter")
    r = fm(tmp_path, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_the_review_probe_on_the_real_entry():
    """The review's read-only probe, `bl-fakematch-main.game-Game_run_frame_loop-1` at its BASE: matched with its recorded commit
    set, refused with one more causal commit that no step proved (1ef303e19e, a tools commit of this branch)."""
    b = lint_accepted.Baseline(root=str(ROOT))
    e = next((e for e in b.entries() if e["id"] == "bl-fakematch-main.game-Game_run_frame_loop-1"), None)
    if e is None or b.resolve(e["base"]) is None:
        pytest.skip("the entry or its BASE is not in this checkout")
    if "line +" in e["text"]:
        pytest.skip("the probe needs a text without line numbers")
    text = b.show(e["base"], e["file"])
    was = e["commits"].split()
    assert b.match("fakematch", "fakematch history", e["file"], e["function"], e["text"], text, e["base"], commits=was) == e["id"]
    extra = "1ef303e19ea7e8cbef99635921f0b91d692403f5"
    assert b.match("fakematch", "fakematch history", e["file"], e["function"], e["text"], text, e["base"], commits=was + [extra]) is None
    assert b.match("fakematch", "fakematch history", e["file"], e["function"], e["text"], text, e["base"], commits=was[1:]) is None


# --- m7-retrotool8 r1 (retro 2026-11-27 #1): production-path pairs for the PC half of the shared-header proof and an edit/restore
# history control on the third baselined lint (devicelint/extentlint --range, the commands every range runs) ---
PC_ONLY = "#ifdef VERSION_PC\nextern char state;\n#endif\n"      # a name only the PC build's preprocessor sees


def pc_member_repo(path, header):
    """member_repo's D7 finding baselined at BASE, StgRec declared in HEADER."""
    path.mkdir()
    run(path, "git", "init", "-q")
    base = commit(path, {
        UNIT: INC_SRC, "include/rec.h": header, SYMS: "func_8002F9C4 = 0x8002F9C4;\n",
        "config/units.us.yaml": "overlays: {compiler: overlays}\n",
        "config/compilers.yaml": ("default: {g: 0, cpp: {flags: [-undef, -nostdinc, -Iinclude]}}\n"
                                  "units: {overlays: {cpp: {flags: [-undef, -nostdinc, -Iinclude, -DVERSION_US]}}}\n")}, "base")
    write_baseline(path, base, "devicelint")
    return base


def member_rename(path, header, new):
    return commit(path, {"include/rec.h": header.replace("char f03;", f"char {new};"),
                         UNIT: INC_SRC.replace("a->f03 == 2", f"a->{new} == 2")}, f"[sym] st05: name the {new} member")


def test_a_member_rename_onto_a_pc_only_name_counts(tmp_path):
    """Failing control: the shared header renames f03 -> state and the body follows, a clean rename in the PS1 view; but the PC
    build's preprocessor also sees `extern char state;`, so the PC unit is no bijection: the proof refuses, the finding counts.
    Valid counterpart: the same header, f03 -> phase (absent from both views): skipped. The failing control fails when
    fakematch.preprocessed_unit gives the PS1 view for "pc" (a hand mutant: the finding is then skipped); it passes with
    lint_accepted at 928a6caca8^ too, so this pins fakematch's PC half, not that fix."""
    base = pc_member_repo(tmp_path / "a", REC_H + PC_ONLY)
    r = devicelint(tmp_path / "a", base, member_rename(tmp_path / "a", REC_H + PC_ONLY, "state"))
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    assert "devicelint --range: 1 finding(s), 0 baseline finding(s) skipped" in r.stderr
    base = pc_member_repo(tmp_path / "b", REC_H + PC_ONLY)
    r = devicelint(tmp_path / "b", base, member_rename(tmp_path / "b", REC_H + PC_ONLY, "phase"))
    assert r.returncode == 0 and "BASELINE (bl-devicelint-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr


def test_an_extentlint_hit_counts_after_an_edit_and_its_restore(repo):
    """Failing control: extentlint's baselined hit, then an edit, its restore and the [sym] rename that makes the hit's line a
    changed line again: the endpoints differ only by the rename, but the edit step is no proved rename, so the hit counts.
    Valid counterpart: the rename alone (test_an_extentlint_hit_is_skipped_on_a_rename_only_commit) is skipped; repeated here
    from the same BASE so the pair shares one tree."""
    repo, base = repo
    src = (SRC.replace("    a->f56 = g[0];", "    a->f56 = *((u8 *)a + 0xEC);").replace("(StgRec *a) {", "(StgRec *arg0) {")
           .replace("a->", "arg0->").replace("(a)", "(arg0)").replace("(u8 *)a ", "(u8 *)arg0 "))
    base = commit(repo, {UNIT: src}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    named = {UNIT: src.replace("void func_80101000", "/* a comment */\nvoid Stg_test_hold").replace("arg0", "rec"),
             SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}
    alone = commit(repo, named, "[sym] st05: name it")
    r = py(repo, "extentlint.py", "--range", base, alone)
    assert r.returncode == 0 and "extentlint --range: 0 hit(s), 2 baseline finding(s) skipped" in r.stderr, r.stdout + r.stderr
    run(repo, "git", "reset", "-q", "--hard", base)
    write_baseline(repo, base, "extentlint")       # the reset removed the files the control's commit had added
    commit(repo, {UNIT: src.replace("== 2", "== 5")}, "edit")
    commit(repo, {UNIT: src}, "restore")
    head = commit(repo, named, "[sym] st05: name it")
    r = py(repo, "extentlint.py", "--range", base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


# --- GB-Q1 (user 2026-11-30, option (a)): a give-back that exactly undoes an earlier proved rename of the same walk ----------------

CALLEE_SYMS = "Stg_step_helper = 0x8002F9C4;\n"
NAMED_CALLEE = SRC.replace("func_8002F9C4", "Stg_step_helper")


def callee_rename(repo):
    """A [sym] rename of the callee (its symbol row moves with it): proved rename-only on its own."""
    return commit(repo, {UNIT: NAMED_CALLEE, SYMS: CALLEE_SYMS}, "[sym] st05: name the callee")


def callee_give_back(repo, src=SRC):
    """The rename's revert: the callee's default spelling back, a give-back step_map refuses on its own."""
    return commit(repo, {UNIT: src, SYMS: "func_8002F9C4 = 0x8002F9C4;\n"}, "[sym] st05: revert the callee name to a proposal")


def a_comment(repo):
    """A comment inside the body, on a line of its own code (no line moves): no token step, but devicelint --range lints the
    function again."""
    return commit(repo, {UNIT: (repo / UNIT).read_text().replace("    a->f56 = g[0];", "    a->f56 = g[0]; /* why */")},
                  "a comment")


def test_a_net_zero_rename_give_back_pair_is_proved(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    callee_rename(repo)
    callee_give_back(repo)
    head = a_comment(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 0 and "BASELINE (bl-devicelint-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr
    assert "devicelint --range: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr


def test_a_lone_give_back_counts(repo):
    """m7-lintbase1fix #1 stays: a give-back with no earlier proved rename it undoes in the walk is refused."""
    repo, _ = repo
    base = commit(repo, {UNIT: NAMED_CALLEE, SYMS: CALLEE_SYMS}, "base with the callee named")
    write_baseline(repo, base, "devicelint")
    assert len(lint_accepted.Baseline(root=str(repo)).entries()) == 1
    callee_give_back(repo)
    head = a_comment(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


@pytest.mark.parametrize("undo", ["another target", "extra token"])
def test_a_partial_undo_counts(repo, undo):
    """A give-back to another default spelling, or one with a token changed besides, is no exact undo."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    callee_rename(repo)
    if undo == "another target":
        commit(repo, {UNIT: NAMED_CALLEE.replace("Stg_step_helper", "func_8002FA00"), SYMS: "func_8002FA00 = 0x8002F9C4;\n"},
               "[sym] st05: give the callee another default name")
    else:
        callee_give_back(repo, SRC.replace("a->f03 == 2", "a->f03 == 3"))
    head = a_comment(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_rename_give_back_re_rename_is_proved(repo):
    """The st05 Title_init_object_tables shape (namepass11, its give-back 8be856746e, the re-apply c48005908c)."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    callee_rename(repo)
    callee_give_back(repo)
    head = callee_rename(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 0 and "BASELINE (bl-devicelint-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr
    assert ": func_80101000: [D7 early-address]" in r.stdout
    assert "devicelint --range: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr


def test_a_give_back_does_not_undo_an_unproved_edit(repo):
    """Failing control for the pairing: an edit then its restore stays two unproved steps (the restore pairs only with a proved
    rename)."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {UNIT: SRC.replace("a->f03 == 2", "a->f03 == 3")}, "edit")
    commit(repo, {UNIT: SRC}, "restore")
    head = a_comment(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


# --- t657 (namepass11fix6): a staged `git merge --no-ff --no-commit` (the merge gate, tools/orch/mergetip.sh) gets the committed
# merge's verdict: HEAD is the target, the branch's commits are reachable only from MERGE_HEAD ------------------------------------

GIT_ID = ("-c", "user.name=t", "-c", "user.email=t@t")
OTHER_FUNC = "\n\nvoid func_80101100(StgRec *a) {\n    a->f03 = 1;\n}\n"


def tree_check(repo, monkeypatch):
    """The whole-tree check's baseline step on the working tree (`fakematch.py --check` with no range: `devicelint.report` with no
    head): (counted findings, skipped) of the function's D7 findings."""
    import devicelint
    monkeypatch.chdir(repo)
    text = (repo / UNIT).read_text()
    hits = [h for h in devicelint.lint_source(None, text, str(repo / "include")) if h[2] == "D7"]
    assert hits, text
    b = lint_accepted.Baseline(root=str(repo))
    counted = [h for h in hits if not devicelint.report(UNIT, h, text, lint_accepted.Accepted(root=str(repo)), b, None)]
    return len(counted), b.skipped


def staged_merge(repo, lane_edit=None, target_edit=None):
    """The baseline on the target branch, the callee's proved [sym] rename (plus `lane_edit`) on a lane branch, the target moved on
    (`target_edit` of UNIT, else another file), then the lane merged into the target with `--no-ff --no-commit`."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    target = run(repo, "git", "rev-parse", "--abbrev-ref", "HEAD").stdout.strip()
    run(repo, "git", "checkout", "-q", "-b", "lane")
    callee_rename(repo)
    if lane_edit:
        commit(repo, {UNIT: lane_edit((repo / UNIT).read_text())}, "an edit on the lane")
    run(repo, "git", "checkout", "-q", target)
    commit(repo, {UNIT: target_edit(SRC)} if target_edit else {"other.txt": "target\n"}, "the target moves on")
    run(repo, "git", *GIT_ID, "merge", "--no-ff", "--no-commit", "lane")
    assert run(repo, "git", "rev-parse", "-q", "--verify", "MERGE_HEAD").returncode == 0
    return repo, base


@pytest.mark.parametrize("target_edit", [None, lambda s: s + OTHER_FUNC], ids=["target-other-file", "target-other-function"])
def test_a_staged_merge_of_a_proved_callee_rename_skips_the_finding(repo, monkeypatch, target_edit):
    """t657: the lane's [sym] callee rename is proved from MERGE_HEAD (the working tree's definition is MERGE_HEAD's exactly, not
    HEAD's); the committed merge gives the same verdict."""
    repo, base = staged_merge(repo, target_edit=target_edit)
    assert "Stg_step_helper" in (repo / UNIT).read_text() and (target_edit is None) == ("func_80101100" not in (repo / UNIT).read_text())
    assert tree_check(repo, monkeypatch) == (0, 1)
    run(repo, "git", *GIT_ID, "commit", "-q", "--no-edit")
    r = devicelint(repo, base, "HEAD")
    assert r.returncode == 0 and "BASELINE (bl-devicelint-ovl.st05-func_80101000-1)" in r.stdout, r.stdout + r.stderr


def test_a_staged_merge_with_a_lane_body_edit_counts(repo, monkeypatch):
    """Control: the lane renames the callee and edits a body token: MERGE_HEAD's walk holds an unproved step, the finding counts
    (and counts in the committed merge too)."""
    repo, base = staged_merge(repo, lane_edit=lambda s: s.replace("a->f03 == 2", "a->f03 == 3"))
    assert tree_check(repo, monkeypatch) == (1, 0)
    run(repo, "git", *GIT_ID, "commit", "-q", "--no-edit")
    r = devicelint(repo, base, "HEAD")
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_working_tree_edit_on_a_staged_merge_counts(repo, monkeypatch):
    """Control: an edit of the staged merge's working tree: the definition is neither HEAD's nor MERGE_HEAD's, no proof."""
    repo, _ = staged_merge(repo)
    (repo / UNIT).write_text((repo / UNIT).read_text().replace("a->f03 == 2", "a->f03 == 3"))
    assert tree_check(repo, monkeypatch) == (1, 0)


def test_a_staged_merge_of_a_body_both_sides_changed_counts(repo, monkeypatch):
    """Control: the target edits the body too (apart from the lane's rename lines): the merged definition is neither parent's."""
    repo, _ = staged_merge(repo, target_edit=lambda s: s.replace("(u8 *)a + 0x348", "(u8 *)a + 0x34C"))
    text = (repo / UNIT).read_text()
    assert "Stg_step_helper" in text and "0x34C" in text and "<<<<" not in text
    assert tree_check(repo, monkeypatch) == (1, 0)
    run(repo, "git", "merge", "--abort")


def test_a_working_tree_outside_a_merge_still_needs_heads_definition(repo, monkeypatch):
    """Control: no merge in progress: a working tree holding a later commit's definition (the lane's rename, checkout at the
    baseline commit) is not followed from any other commit."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    (repo / UNIT).write_text(NAMED_CALLEE)
    (repo / SYMS).write_text(CALLEE_SYMS)
    assert tree_check(repo, monkeypatch) == (1, 0)


# --- m7-exrekey1 (EX-Q1 (a)): `--baseline REV --rekey` re-keys the extentlint census without adding a finding ---------------------

BYTE_VIEW = (SRC.replace("    a->f56 = g[0];", "    a->f56 = *((u8 *)a + 0xEC);").replace("(StgRec *a) {", "(StgRec *arg0) {")
             .replace("a->", "arg0->").replace("(a)", "(arg0)").replace("(u8 *)a ", "(u8 *)arg0 "))
NAMED = {UNIT: BYTE_VIEW.replace("void func_80101000", "/* a comment */\nvoid Stg_test_hold").replace("arg0", "rec"),
         SYMS: "func_8002F9C4 = 0x8002F9C4;\nStg_test_hold = 0x80101000;\n"}
NEW_FUNC = "\nvoid func_80101100(u8 *rec) {\n    rec[0x10] = 1;\n}\n"


def rekey(repo, rev, *mode):
    return py(repo, "lint_accepted.py", "--baseline", rev, "--tool", "extentlint", "--rekey", *mode)


def extent_rows(repo):
    return [e for e in lint_accepted.Baseline(root=str(repo)).entries() if e["tool"] == "extentlint"]


def test_rekey_carries_a_proved_rename_to_the_new_base(repo):
    repo, base = repo
    base = commit(repo, {UNIT: BYTE_VIEW}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    head = commit(repo, NAMED, "[sym] st05: name it")
    r = rekey(repo, head, "--write")
    assert r.returncode == 0 and "rename 2, moved 0, left out 0, vanished 0" in r.stderr, r.stdout + r.stderr
    rows = extent_rows(repo)
    assert len(rows) == 2 and {e["base"] for e in rows} == {head} and {e["function"] for e in rows} == {"Stg_test_hold"}, rows
    text = (repo / "config/lint_baseline/extentlint.ovl.st05.yaml").read_text()
    assert f"--baseline {head} --tool extentlint --rekey --write" in text, text
    r = rekey(repo, head, "--check")         # idempotent: at its own base the census carries itself, every row the same
    assert r.returncode == 0 and "same 2, rename 0" in r.stderr and "OK" in r.stderr, r.stdout + r.stderr


def test_rekey_leaves_out_a_new_finding_and_an_edited_body(repo):
    """Failing control: the plain generator at the same commit takes all three findings; --rekey takes none of them (the body
    edit is no proved rename, the new function had no row), lists each as left out and the two old rows as vanished."""
    repo, base = repo
    base = commit(repo, {UNIT: BYTE_VIEW}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    head = commit(repo, {UNIT: BYTE_VIEW.replace("== 2", "== 5") + NEW_FUNC}, "edit + a new function")
    plain = py(repo, "lint_accepted.py", "--baseline", head, "--tool", "extentlint", ok=(0,))
    assert "extentlint 3" in plain.stderr, plain.stdout + plain.stderr
    r = rekey(repo, head, "--write")
    assert r.returncode == 0 and "same 0, rename 0, moved 0, left out 3, vanished 2" in r.stderr, r.stdout + r.stderr
    assert "rekey: left out: src/ovl/st05/title_intro_raid_scenes.c func_80101100" in r.stdout and r.stdout.count("rekey: vanished: ") == 2, r.stdout
    assert extent_rows(repo) == []


def test_rekey_keeps_a_function_moved_unchanged_to_another_file(repo):
    repo, base = repo
    base = commit(repo, {UNIT: BYTE_VIEW}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    (repo / UNIT).unlink()
    head = commit(repo, {"src/ovl/st05/text_80101000.c": BYTE_VIEW}, "move the function to its own file")
    r = rekey(repo, head, "--write")
    assert r.returncode == 0 and "rename 0, moved 2, left out 0, vanished 0" in r.stderr, r.stdout + r.stderr
    assert {e["file"] for e in extent_rows(repo)} == {"src/ovl/st05/text_80101000.c"}


def test_rekey_is_for_extentlint_alone(repo):
    repo, base = repo
    r = py(repo, "lint_accepted.py", "--baseline", base, "--tool", "devicelint", "--rekey", "--write", ok=(2,))
    assert "--rekey requires --tool extentlint alone" in r.stderr


# --- m7-exrekey1fix1 (m7-exrekey1-r1-review.md #1): `--rekey-from CENSUS_REV` proves the rows from a committed census ----------
def rekey_from(repo, census, rev, *mode, ok=(0, 1)):
    return py(repo, "lint_accepted.py", "--baseline", rev, "--tool", "extentlint", "--rekey-from", census, *mode, ok=ok)


def reviewer_example(repo):
    """The review's shape: the original census (ORIG, committed), a re-key at an integration parent P that renamed the function
    (committed), then a merge-like commit M whose tree differs from P's (a new function: a new finding). Returns (orig, p, m)."""
    repo, _ = repo
    base = commit(repo, {UNIT: BYTE_VIEW}, "a byte view without its tag")
    write_baseline(repo, base, "extentlint")
    orig = commit(repo, {}, "the original census")
    p = commit(repo, NAMED, "[sym] st05: name it (the integration parent)")
    assert rekey(repo, p, "--write").returncode == 0
    commit(repo, {}, "census re-keyed at the integration parent")
    m = commit(repo, {UNIT: NAMED[UNIT] + NEW_FUNC}, "the Step 0 merge: its tree differs from the parent's")
    return repo, orig, p, m


def test_rekey_from_proves_the_rows_from_the_original_census_at_the_merge(repo):
    repo, orig, p, m = reviewer_example(repo)
    assert {e["base"] for e in extent_rows(repo)} == {p}
    r = rekey_from(repo, orig, m, "--write")
    assert r.returncode == 0, r.stdout + r.stderr
    assert f"proof input = the census at {orig}" in r.stderr, r.stderr
    # the original rows (func_80101000 at its first base) prove the rename; the merge's new finding stays out
    assert "same 0, rename 2, moved 0, left out 1, vanished 0" in r.stderr, r.stderr
    assert "rekey: left out: src/ovl/st05/title_intro_raid_scenes.c func_80101100" in r.stdout, r.stdout
    assert r.stdout.count("(was bl-extentlint-ovl.st05-func_80101000-") == 2, r.stdout
    rows = extent_rows(repo)
    assert len(rows) == 2 and {e["base"] for e in rows} == {m} and {e["function"] for e in rows} == {"Stg_test_hold"}, rows
    text = (repo / "config/lint_baseline/extentlint.ovl.st05.yaml").read_text()
    assert f"--baseline {m} --tool extentlint --rekey-from {orig} --write" in text, text
    assert rekey_from(repo, orig, m, "--check").returncode == 0      # reproducible from the committed original
    # refused: a rev that is no commit, a rev with no extentlint census, another tool
    bad = rekey_from(repo, "no-such-rev", m, "--write", ok=(2,))
    assert "--rekey-from no-such-rev: not a commit" in bad.stderr, bad.stderr
    root = run(repo, "git", "rev-list", "--max-parents=0", "HEAD").stdout.strip()
    bad = rekey_from(repo, root, m, "--write", ok=(2,))
    assert f"--rekey-from {root}: no extentlint census under config/lint_baseline there" in bad.stderr, bad.stderr
    bad = py(repo, "lint_accepted.py", "--baseline", m, "--tool", "devicelint", "--rekey-from", orig, ok=(2,))
    assert "--rekey requires --tool extentlint alone (--rekey-from too)" in bad.stderr, bad.stderr


def test_rekey_from_the_working_census_keeps_its_reading(repo):
    """The neighbouring form m7-exrekey1 shipped: plain --rekey reads the working tree's census (here the one re-keyed at P),
    so the same rows come out as `same`, and the header names --rekey."""
    repo, orig, p, m = reviewer_example(repo)
    r = rekey(repo, m, "--write")
    assert r.returncode == 0 and "same 2, rename 0, moved 0, left out 1, vanished 0" in r.stderr, r.stdout + r.stderr
    assert "proof input" not in r.stderr and r.stdout.count("(was bl-extentlint-ovl.st05-Stg_test_hold-") == 2, r.stdout
    text = (repo / "config/lint_baseline/extentlint.ovl.st05.yaml").read_text()
    assert f"--baseline {m} --tool extentlint --rekey --write" in text, text
    assert {e["base"] for e in extent_rows(repo)} == {m}


# --- m7-filenames1: a file rename (git mv) is followed by the baseline's history walk -------------------------------------------
# The row's `file` names the new path (the path-only re-key); its base still holds the old one. The walk crosses one git rename of
# a C file of the same link scope when the function's name and definition do not change in that commit (`renamed_from`).

NEW_UNIT = "src/ovl/st05/named.c"


def file_rename(repo, dest=NEW_UNIT, edit=None, msg="[sym] st05: file name"):
    """`git mv UNIT dest` (with `edit` of its text in the same commit) and the baseline rows' `file` moved with it: the scope file
    of dest's overlay holds them (a row's scope must be its file's)."""
    (repo / dest).parent.mkdir(parents=True, exist_ok=True)
    run(repo, "git", "mv", UNIT, dest)
    if edit:
        (repo / dest).write_text(edit((repo / dest).read_text()))
    old_bl = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    text = old_bl.read_text().replace(f'file: "{UNIT}"', f'file: "{dest}"')
    scope = lint_accepted.scope_name(dest)
    old_bl.unlink()
    new_bl = repo / f"config/lint_baseline/devicelint.{scope}.yaml"
    new_bl.write_text(text.replace("ovl.st05", scope))
    run(repo, "git", "add", "-A")
    run(repo, "git", *GIT_ID, "commit", "-q", "-m", msg)
    return run(repo, "git", "rev-parse", "HEAD").stdout.strip()


def test_a_file_rename_keeps_the_baseline_finding(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    head = file_rename(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "BASELINE (bl-devicelint-ovl.st05-func_80101000-1): src/ovl/st05/named.c:" in r.stdout, r.stdout
    assert "devicelint --range: 0 finding(s), 1 baseline finding(s) skipped" in r.stderr, r.stderr
    b = lint_accepted.Baseline(root=str(repo))
    cwd = os.getcwd()
    try:
        os.chdir(repo)
        assert b.walk(NEW_UNIT, "func_80101000", head, base) is not None
    finally:
        os.chdir(cwd)
    assert b.base_path(NEW_UNIT, "func_80101000", head, base) == UNIT


def test_a_callee_rename_before_the_file_rename_is_proved_in_the_old_file(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    step = callee_rename(repo)
    head = file_rename(repo)
    r = devicelint(repo, base, head)
    assert r.returncode == 0 and "1 baseline finding(s) skipped" in r.stderr, r.stdout + r.stderr
    b = lint_accepted.Baseline(root=str(repo))
    cwd = os.getcwd()
    try:
        os.chdir(repo)
        walk = b.walk(NEW_UNIT, "func_80101000", head, base)
    finally:
        os.chdir(cwd)
    assert walk is not None and [s[0] for s in walk[2]] == [step]
    assert b.step_path(NEW_UNIT, walk[2][0]) == UNIT          # the step read the file under its old name


def test_a_file_rename_with_a_body_edit_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    head = file_rename(repo, edit=lambda s: s.replace("a->f03 == 2", "a->f03 == 3"))
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_file_rename_into_another_overlay_counts(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    head = file_rename(repo, dest="src/ovl/st06/named.c")
    r = devicelint(repo, base, head)
    assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr


def test_a_second_file_rename_is_followed_too(repo):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    file_rename(repo)
    run(repo, "git", "mv", NEW_UNIT, "src/ovl/st05/again.c")
    bl = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    bl.write_text(bl.read_text().replace(NEW_UNIT, "src/ovl/st05/again.c"))
    head = commit(repo, {}, "[sym] st05: file name again")
    r = devicelint(repo, base, head)
    assert r.returncode == 0 and "1 baseline finding(s) skipped" in r.stderr, r.stdout + r.stderr


PARENT, CHILD = "1" * 40, "2" * 40


def fake_git(monkeypatch, parents, diff):
    """lint_accepted.git_out answering rev-list with `parents` and diff with `diff`; the calls in order."""
    calls = []

    def fake(*args):
        calls.append(args[0])
        return parents if args[0] == "rev-list" else diff
    monkeypatch.setattr(lint_accepted, "git_out", fake)
    return calls


# Contract (e)/(f): the git record forms renamed_from accepts (git-diff(1) "Raw output format": status letter + "%03d" similarity
# score, TAB old, TAB new; rev-list --parents: one line "commit parent...") and what each means.
@pytest.mark.parametrize("parents, diff, want", [
    ([f"{CHILD} {PARENT}"], [f"R100\t{UNIT}\t{NEW_UNIT}"], (PARENT, UNIT)),                    # one rename: followed
    ([f"{CHILD} {PARENT}"], [f"R087\t{UNIT}\t{NEW_UNIT}"], (PARENT, UNIT)),                    # a partial-score rename too
    ([f"{CHILD} {PARENT}"], [f"R000\t{UNIT}\t{NEW_UNIT}"], (PARENT, UNIT)),                    # the score's lower bound
    ([f"{CHILD} {PARENT} {'3' * 40}"], [f"R100\t{UNIT}\t{NEW_UNIT}"], None),                # a merge commit
    ([CHILD], [f"R100\t{UNIT}\t{NEW_UNIT}"], None),                                         # a root commit
    ([f"{CHILD} {PARENT}"], [], None),                                                       # no rename (an add)
    ([f"{CHILD} {PARENT}"], [f"R100\t{UNIT}\t{NEW_UNIT}", f"R090\tsrc/ovl/st05/b.c\t{NEW_UNIT}"], None),  # two sources
    ([f"{CHILD} {PARENT}"], [f"R100\tsrc/ovl/st06/x.c\t{NEW_UNIT}"], None),                # another overlay (scope)
    ([f"{CHILD} {PARENT}"], [f"R100\tsrc/ovl/st05/x.h\t{NEW_UNIT}"], None),                # not a C file
    ([f"{CHILD} {PARENT}"], [f"C100\t{UNIT}\t{NEW_UNIT}"], None),                          # a copy, not a rename
    ([f"{CHILD} {PARENT}"], [f"R100\t{UNIT}\tsrc/ovl/st05/other.c"], None),                # another file's rename
], ids=["rename", "partial-score", "score-000", "merge", "root", "no-rename", "two-sources", "other-scope", "header", "copy",
        "other-file"])
def test_renamed_from_accepts_one_same_scope_c_rename_only(monkeypatch, parents, diff, want):
    calls = fake_git(monkeypatch, parents, diff)
    assert lint_accepted.Baseline().renamed_from(CHILD, NEW_UNIT) == want
    assert calls[0] == "rev-list"


# Contract (b)/(e)/(f), review finding 3: any other record is a ProvenanceError, never the old path and never "no rename".
@pytest.mark.parametrize("parents, diff", [
    ([f"{CHILD} {PARENT}"], [f"Rbogus\t{UNIT}\t{NEW_UNIT}"]),                 # a score that is not digits
    ([f"{CHILD} {PARENT}"], [f"R101\t{UNIT}\t{NEW_UNIT}"]),                   # a score over 100
    ([f"{CHILD} {PARENT}"], [f"R87\t{UNIT}\t{NEW_UNIT}"]),                    # not git's three digits
    ([f"{CHILD} {PARENT}"], [f"R1000\t{UNIT}\t{NEW_UNIT}"]),                  # four digits
    ([f"{CHILD} {PARENT}"], [f"R\t{UNIT}\t{NEW_UNIT}"]),                      # no score
    ([f"{CHILD} {PARENT}"], [f"r100\t{UNIT}\t{NEW_UNIT}"]),                   # lower-case letter
    ([f"{CHILD} {PARENT}"], [f"M\t{NEW_UNIT}"]),                               # an unknown status letter (modify)
    ([f"{CHILD} {PARENT}"], [f"X100\t{UNIT}\t{NEW_UNIT}"]),                   # an unknown status letter
    ([f"{CHILD} {PARENT}"], [f"R100\t{UNIT}"]),                                # a missing field
    ([f"{CHILD} {PARENT}"], [f"R100\t{UNIT}\t{NEW_UNIT}\textra"]),             # an extra field
    ([f"{CHILD} {PARENT}"], [f"R100\t\t{NEW_UNIT}"]),                          # an empty path
    ([f"{CHILD} {PARENT}"], [f'R100\t"src/ovl/st05/a\\tb.c"\t{NEW_UNIT}']),   # a quoted (core.quotePath) path
    ([f"{CHILD} {PARENT}"], [""]),                                             # an empty record
    ([], [f"R100\t{UNIT}\t{NEW_UNIT}"]),                                      # rev-list printed nothing
    ([f"{CHILD} {PARENT}", f"{CHILD} {PARENT}"], [f"R100\t{UNIT}\t{NEW_UNIT}"]),  # rev-list printed two lines
    ([f"{PARENT} {CHILD}"], [f"R100\t{UNIT}\t{NEW_UNIT}"]),                   # rev-list's record of another commit (order)
    ([f"{CHILD} abc"], [f"R100\t{UNIT}\t{NEW_UNIT}"]),                        # a parent that is not a full sha
], ids=["Rbogus", "R101", "R87", "R1000", "R-no-score", "lower-r", "M", "X100", "missing-field", "extra-field", "empty-path",
        "quoted-path", "empty-record", "revlist-empty", "revlist-two-lines", "revlist-other-commit", "revlist-short-parent"])
def test_renamed_from_refuses_any_other_record(monkeypatch, parents, diff):
    fake_git(monkeypatch, parents, diff)
    with pytest.raises(lint_accepted.ProvenanceError):
        lint_accepted.Baseline().renamed_from(CHILD, NEW_UNIT)


@pytest.mark.parametrize("line, want", [
    (f"R100\t{UNIT}\t{NEW_UNIT}", ("R", 100, UNIT, NEW_UNIT)),
    (f"R000\t{UNIT}\t{NEW_UNIT}", ("R", 0, UNIT, NEW_UNIT)),
    (f"C075\t{UNIT}\t{NEW_UNIT}", ("C", 75, UNIT, NEW_UNIT)),
], ids=["R100", "R000", "C075"])
def test_parse_name_status_accepted_forms(line, want):
    assert lint_accepted.parse_name_status(line) == want


def test_renamed_from_refuses_a_commit_that_is_not_a_full_sha(monkeypatch):
    fake_git(monkeypatch, [f"{CHILD} {PARENT}"], [f"R100\t{UNIT}\t{NEW_UNIT}"])
    with pytest.raises(lint_accepted.ProvenanceError):
        lint_accepted.Baseline().renamed_from("HEAD", NEW_UNIT)


# Contract (c): each git child's exit status. A real git exiting non-zero raises ProvenanceError (no empty answer, no old path).
def test_git_text_raises_on_a_non_zero_git(tmp_path, monkeypatch):
    run(tmp_path, "git", "init", "-q")
    monkeypatch.chdir(tmp_path)
    with pytest.raises(lint_accepted.ProvenanceError, match="exited"):
        lint_accepted.git_text("show", "f" * 40 + ":x.c")


@pytest.mark.parametrize("child", ["rev-list", "diff", "show"])
def test_a_failing_git_child_of_the_rename_walk_raises(repo, monkeypatch, child):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    head = file_rename(repo)
    real = lint_accepted.git_text

    def failing(*args):     # only `child` runs against a revision that does not exist, so git itself exits non-zero
        if args[0] == child:
            args = (args[0], *("0" * 40 if lint_accepted.SHA_RE.fullmatch(a.split(":")[0]) else a for a in args[1:]))
        return real(*args)
    monkeypatch.setattr(lint_accepted, "git_text", failing)
    monkeypatch.chdir(repo)
    with pytest.raises(lint_accepted.ProvenanceError, match="exited"):
        lint_accepted.Baseline(root=str(repo)).walk(NEW_UNIT, "func_80101000", head, base)


def test_no_history_of_the_old_name_after_a_rename_raises(repo, monkeypatch):
    """Contract (f): the rename record names the old file at the parent, so an empty `git log` of it there is an error."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    head = file_rename(repo)
    real = lint_accepted.history_graph
    monkeypatch.setattr(lint_accepted, "history_graph", lambda rev, path: real(rev, path) if path == NEW_UNIT else {})
    monkeypatch.chdir(repo)
    with pytest.raises(lint_accepted.ProvenanceError, match="no history"):
        lint_accepted.Baseline(root=str(repo)).walk(NEW_UNIT, "func_80101000", head, base)


def rename_chain(repo, n):
    """n successive same-scope renames of UNIT (st05/r1.c, st05/r2.c, ...), the baseline row following each; the last path."""
    cur = UNIT
    bl = repo / "config/lint_baseline/devicelint.ovl.st05.yaml"
    for i in range(1, n + 1):
        dest = f"src/ovl/st05/r{i}.c"
        run(repo, "git", "mv", cur, dest)
        bl.write_text(bl.read_text().replace(f'file: "{cur}"', f'file: "{dest}"'))
        run(repo, "git", "add", "-A")
        run(repo, "git", *GIT_ID, "commit", "-q", "-m", f"[sym] st05: file name {i}")
        cur = dest
    return cur, run(repo, "git", "rev-parse", "HEAD").stdout.strip()


@pytest.mark.parametrize("hops, kept", [(lint_accepted.RENAME_HOPS, True), (lint_accepted.RENAME_HOPS + 1, False)],
                         ids=["at-limit", "over-limit"])
def test_the_rename_hop_limit_at_its_boundary(repo, monkeypatch, hops, kept):
    """RENAME_HOPS renames are followed (the finding stays baselined); one more ends the walk, so the finding counts."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    path, head = rename_chain(repo, hops)
    r = devicelint(repo, base, head)
    if kept:
        assert r.returncode == 0 and "1 baseline finding(s) skipped" in r.stderr, r.stdout + r.stderr
    else:
        assert r.returncode == 1 and "BASELINE" not in r.stdout, r.stdout + r.stderr
    monkeypatch.chdir(repo)
    b = lint_accepted.Baseline(root=str(repo))
    assert (b.walk(path, "func_80101000", head, base) is not None) == kept


@pytest.mark.parametrize("change", ["path", "func", "head", "base"])
def test_the_walk_caches_key_every_input(repo, monkeypatch, change):
    """Contract (a): base_path's cache is keyed by (path, func, head, base): changing any one input reuses nothing."""
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    before = run(repo, "git", "rev-parse", "HEAD").stdout.strip()
    head = file_rename(repo)
    monkeypatch.chdir(repo)
    b = lint_accepted.Baseline(root=str(repo))
    assert b.walk(NEW_UNIT, "func_80101000", head, base) is not None
    key = {"path": NEW_UNIT, "func": "func_80101000", "head": head, "base": base}
    key[change] = {"path": "src/ovl/st05/again.c", "func": "func_80101100", "head": before, "base": before}[change]
    assert b.base_path(key["path"], key["func"], key["head"], key["base"]) == key["path"]
    assert b.base_path(NEW_UNIT, "func_80101000", head, base) == UNIT


# --- m7-filenames1fix2 (review finding 1 of filenames1fix1): the walk's own git reads are checked ---------------------------------
# history_graph (git log), show_file (git show + ls-tree) and is_ancestor (git merge-base --is-ancestor) replace fakematch's
# helpers inside the walk: a failed child, a malformed record or a partial history is a ProvenanceError, never "no proof".

def failing_children(monkeypatch, children, rewrite=None):
    """lint_accepted._run_git where each subcommand in `children` runs against the all-zero revision (so the real git exits
    non-zero), or, for `rewrite`, runs for real and has its stdout replaced by rewrite(stdout)."""
    real = lint_accepted._run_git
    monkeypatch.setattr(lint_accepted, "_ANCESTOR", {})

    def fake(*args):
        if args[0] in children:
            args = (args[0], *(re.sub(r"\b[0-9a-f]{40}\b", "0" * 40, a) for a in args[1:]))
        r = real(*args)
        if rewrite and args[0] == "log":
            r = subprocess.CompletedProcess(r.args, r.returncode, rewrite(r.stdout), r.stderr)
        return r
    monkeypatch.setattr(lint_accepted, "_run_git", fake)


def two_step_history(repo):
    """UNIT changed after `base` by two commits (callee rename, a comment): its git log at head has four records."""
    callee_rename(repo)
    return a_comment(repo)


# Contract (c): one test per child of the walk; each makes only that child exit non-zero.
@pytest.mark.parametrize("children", [{"log"}, {"merge-base"}, {"show"}, {"show", "ls-tree"}],
                         ids=["git-log", "git-merge-base", "git-show", "git-ls-tree"])
def test_a_failing_checked_git_child_of_the_walk_raises(repo, monkeypatch, children):
    repo, base = repo
    write_baseline(repo, base, "devicelint")
    commit(repo, {}, "record the baseline")
    head = file_rename(repo)
    failing_children(monkeypatch, children)
    monkeypatch.chdir(repo)
    with pytest.raises(lint_accepted.ProvenanceError, match="exited"):
        lint_accepted.Baseline(root=str(repo)).walk(NEW_UNIT, "func_80101000", head, base)


def test_the_unbroken_walk_proves_the_same_history(repo, monkeypatch):
    """The control of the tests around it: the same history with every child working proves the walk."""
    repo, base = repo
    head = two_step_history(repo)
    failing_children(monkeypatch, set())
    monkeypatch.chdir(repo)
    assert lint_accepted.Baseline(root=str(repo)).walk(UNIT, "func_80101000", head, base) is not None


def _insert_garbage(out):
    lines = out.split("\n")
    return "\n".join(lines[:2] + ["not a record"] + lines[2:])


# Contract (b)/(f): a malformed record among valid ones, a missing parent record (partial history), a record out of order, output
# cut off mid-record: the walk raises, it never reads the rest as an ordinary history.
@pytest.mark.parametrize("rewrite, match", [
    (_insert_garbage, "fields"),
    (lambda out: "\n".join(out.split("\n")[:-2]) + "\n", "partial history"),          # the oldest record dropped
    (lambda out: "\n".join(out.split("\n")[:-1][::-1]) + "\n", "order"),               # parents before children
    (lambda out: out[:-1], "cut off"),                                                   # no final newline
    (lambda out: out[:-30], "cut off"),                                                  # a record cut in its middle
], ids=["malformed-record", "partial-history", "out-of-order", "no-final-newline", "cut-mid-record"])
def test_a_bad_git_log_output_of_the_walk_raises(repo, monkeypatch, rewrite, match):
    repo, base = repo
    head = two_step_history(repo)
    failing_children(monkeypatch, set(), rewrite)
    monkeypatch.chdir(repo)
    with pytest.raises(lint_accepted.ProvenanceError, match=match):
        lint_accepted.Baseline(root=str(repo)).walk(UNIT, "func_80101000", head, base)


A, B, C = "a" * 40, "b" * 40, "c" * 40


def fake_log(monkeypatch, stdout, code=0):
    monkeypatch.setattr(lint_accepted, "_run_git", lambda *args: subprocess.CompletedProcess(args, code, stdout, "boom"))


# Contract (e): the record forms history_graph accepts (git-log(1) PRETTY FORMATS %H %P %s joined by %x00, one per line).
@pytest.mark.parametrize("stdout, want", [
    ("", {}),                                                                            # no history (a successful empty log)
    (f"{A}\x00\x00first\n", {A: ([], "first")}),                                        # the file's first commit: no parent
    (f"{A}\x00{B}\x00s1\n{B}\x00\x00s0\n", {A: ([B], "s1"), B: ([], "s0")}),               # one parent
    (f"{A}\x00{B} {C}\x00m\n{B}\x00{C}\x00b\n{C}\x00\x00c\n",
     {A: ([B, C], "m"), B: ([C], "b"), C: ([], "c")}),                                    # a merge: two parents
    (f"{A}\x00\x00\n", {A: ([], "")}),                                                    # an empty subject
], ids=["empty", "root", "one-parent", "merge", "empty-subject"])
def test_history_graph_accepted_forms(monkeypatch, stdout, want):
    fake_log(monkeypatch, stdout)
    assert lint_accepted.history_graph("HEAD", UNIT) == want


@pytest.mark.parametrize("stdout", [
    f"{A}\x00{B}\n",                                       # two fields
    f"{A}\x00\x00s\x00x\n",                                 # four fields
    f"{A[:39]}\x00\x00s\n",                                 # a short sha
    f"{A.upper()}\x00\x00s\n",                              # upper-case hex
    f"{A}\x00{B}  {C}\x00s\n{B}\x00\x00s\n{C}\x00\x00s\n",     # two spaces between parents
    f"{A}\x00 {B}\x00s\n{B}\x00\x00s\n",                     # a leading space
    f"{A}\x00\x00s\n{A}\x00\x00s\n",                         # a commit printed twice
    f"{A}\x00{B}\x00s\n",                                    # a parent missing (partial history)
    f"{B}\x00\x00s\n{A}\x00{B}\x00s\n",                      # a parent before its child
    f"{A}\x00\x00s",                                        # no final newline
    "\n",                                                   # an empty record
], ids=["two-fields", "four-fields", "short-sha", "upper-hex", "double-space", "leading-space", "twice", "missing-parent",
        "parent-first", "no-newline", "empty-record"])
def test_history_graph_refuses_any_other_output(monkeypatch, stdout):
    fake_log(monkeypatch, stdout)
    with pytest.raises(lint_accepted.ProvenanceError):
        lint_accepted.history_graph("HEAD", UNIT)


def test_history_graph_refuses_a_failed_git_log(monkeypatch):
    fake_log(monkeypatch, f"{A}\x00\x00s\n", code=128)          # even with a well-formed stdout
    with pytest.raises(lint_accepted.ProvenanceError, match="exited 128"):
        lint_accepted.history_graph("HEAD", UNIT)


# Contract (f): the merge-base exit states is_ancestor accepts: 0 = ancestor, 1 = not; any other is an error.
@pytest.mark.parametrize("code, want", [(0, True), (1, False), (128, None), (129, None), (-9, None)],
                         ids=["exit-0", "exit-1", "exit-128", "exit-129", "killed"])
def test_is_ancestor_exit_states(monkeypatch, code, want):
    monkeypatch.setattr(lint_accepted, "_ANCESTOR", {})
    monkeypatch.setattr(lint_accepted, "_run_git", lambda *args: subprocess.CompletedProcess(args, code, "", "boom"))
    if want is None:
        with pytest.raises(lint_accepted.ProvenanceError, match=f"exited {code}"):
            lint_accepted.is_ancestor(A, B)
    else:
        assert lint_accepted.is_ancestor(A, B) is want


def test_show_file_keeps_a_legitimate_absence_apart_from_a_failure(repo, monkeypatch):
    """Missing-file handling stays: a path the tree does not hold is None (no proof), a failed show of a held file raises."""
    repo, base = repo
    monkeypatch.chdir(repo)
    assert lint_accepted.show_file(base, UNIT) == (repo / UNIT).read_text()
    assert lint_accepted.show_file(base, "src/ovl/st05/absent.c") is None
    failing_children(monkeypatch, {"show"})
    with pytest.raises(lint_accepted.ProvenanceError, match="tree holds it"):
        lint_accepted.show_file(base, UNIT)


def test_fakematch_helpers_keep_their_legacy_answers_for_other_callers(repo, monkeypatch):
    """The checked reads are the walk's own: fakematch's helpers still read a failed child as empty / not an ancestor."""
    import fakematch
    repo, base = repo
    monkeypatch.chdir(repo)
    assert fakematch.git_lines("log", "0" * 40) == []
    assert fakematch.is_ancestor("0" * 40, base) is False
    assert fakematch.git_show("0" * 40, UNIT) is None


@pytest.mark.parametrize("change", ["cwd", "before", "after"])
def test_is_ancestor_cache_keys_every_input(tmp_path, monkeypatch, change):
    """Contract (a): the ancestry cache is keyed by (repository, before, after); changing any one input reuses nothing."""
    monkeypatch.setattr(lint_accepted, "_ANCESTOR", {})
    codes = iter([0, 1])
    monkeypatch.setattr(lint_accepted, "_run_git", lambda *args: subprocess.CompletedProcess(args, next(codes), "", ""))
    monkeypatch.chdir(tmp_path)
    assert lint_accepted.is_ancestor(A, B) is True
    assert lint_accepted.is_ancestor(A, B) is True              # same inputs: cached, no second child
    key = {"cwd": tmp_path, "before": A, "after": B}
    key[change] = {"cwd": tmp_path.parent, "before": C, "after": C}[change]
    monkeypatch.chdir(key["cwd"])
    assert lint_accepted.is_ancestor(key["before"], key["after"]) is False
