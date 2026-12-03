"""tools/fnlcensus.py, the live FUNCTIONAL census (m7-censustool1): rows from INCLUDE_ASM (a helper before its function never hides
it), helpers counted, census join, R/R4 exclusions, escaped-pipe cells, the newest form-pass row, and the --holds sources (briefs,
lane claims, lane-tip promotions) on a synthetic repo. The pinned counts at master `ca63dca0a1` need this repo's history (skipped
without it). Nothing here needs game data."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import fnlcensus  # noqa: E402

PIN = "ca63dca0a1"


def has_commit(rev):
    return subprocess.run(["git", "-C", str(ROOT), "cat-file", "-e", rev + "^{commit}"], capture_output=True).returncode == 0


# --- source scan -------------------------------------------------------------------------------------------------------------

SRC = """\
#include "common.h"
#ifdef NON_MATCHING
static inline u32 Pose_slot(u8 *r, u32 n) {
    return r[n];
}
void Proto_only(s32 a); /* a prototype is not a helper */
u32 Proto_split(u8 *p,
                s32 n);
void Real_after_helper(u8 *r) {
    Pose_slot(r, 1);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80012345", Real_after_helper);
#endif

#ifndef NON_MATCHING
INCLUDE_ASM("asm/us/main/nonmatchings/game_80012345", Flipped);
#else
static void
Split_helper(void)
{
}
void Flipped(void) { Split_helper(); }
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80012345", Plain_asm);

#ifdef NON_MATCHING
#ifdef VERSION_PC
static __inline__ void Nested_helper(void) {}
#endif
s32 Two_a(void) { return 1; }
s32 Two_b(void) { return 2; }
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80012345", Two_a);
INCLUDE_ASM("asm/us/main/nonmatchings/game_80012345", Two_b);
#endif
"""


def test_scan_rows_come_from_include_asm():
    rows, helpers = fnlcensus.scan_source("src/main/game_80012345.c", SRC)
    assert [r[0] for r in rows] == ["main/game_80012345:Real_after_helper", "main/game_80012345:Flipped",
                                    "main/game_80012345:Two_a", "main/game_80012345:Two_b"]
    # the helper before the real function is a helper, the real function stays a row (backlogplan2's lost-row case)
    assert [h[0].split(":")[1] for h in helpers] == ["Pose_slot", "Split_helper", "Nested_helper"]


def test_unit_key():
    assert fnlcensus.unit_key("src/ovl/st09/text_801178B4.c") == "st09/text_801178B4"
    assert fnlcensus.unit_key("src/main/game.c") == "main/game"


# --- tables ------------------------------------------------------------------------------------------------------------------

def test_split_row_escaped_pipe():
    assert fnlcensus.split_row(r"| F001 | a \| b | `x | y` |") == ["F001", "a | b", "`x", "y`"]
    assert fnlcensus.split_row("not a row") is None


CENSUS_DOC = """\
# census
## Full inventory coverage

| ID | Unit:function | Bytes | Disposition | Newest linked best | Citation |
|---|---|---:|---|---:|---|
| F001 | `main/game_80012345:Real_after_helper` | 64 | S | 9 | x |
| F002 | `main/game_80012345:Flipped` | 64 | R; N | 2 | x |
| F003 | `main/game_80017618:Hand_asm` | 32 | S | 4 | x |
| F004 | `st0c/text_80105868:Stg_copy_like` | 32 | S \\| N | 4 | x |
| F005 | `st10/text_8010558C:Stg_copy_like` | 32 | S | 4 | x |

## Later section
| F099 | `main/game:Not_census` | 1 | S | 1 | x |
"""


def test_census_table():
    t = fnlcensus.census_table(CENSUS_DOC)
    assert t["main/game_80012345:Flipped"] == ("F002", "R; N")
    assert t["st0c/text_80105868:Stg_copy_like"] == ("F004", "S | N")
    assert "main/game:Not_census" not in t


def test_matcher_shared_names_need_unit():
    keys = ["st0c/text_80105868:Stg_copy_like", "st10/text_8010558C:Stg_copy_like", "main/game_80012345:Flipped"]
    m = fnlcensus.Matcher(keys, {"main/game_80012345:Flipped": "F002"})
    assert m.keys_in("`Flipped`") == {"main/game_80012345:Flipped"}
    assert m.keys_in("F002 row") == {"main/game_80012345:Flipped"}
    assert m.keys_in("Stg_copy_like") == set()                       # shared name, no unit: not a match
    assert m.keys_in("st10 `Stg_copy_like`") == {"st10/text_8010558C:Stg_copy_like"}
    assert m.keys_in("Stg_copy_like_extra Flipped2") == set()         # whole words only


def test_own_fids_skips_other_tasks_rows():
    text = "1. F010 `src/main/game.c`\n3. Live work: astrafar3: F002 `game.c`; astrafar5: F055.\n4. F011 and namepass22 F012"
    assert fnlcensus.own_fids(text, "namepass22", {"namepass22", "astrafar3", "astrafar5"}) == {"F010", "F011", "F012"}
    assert fnlcensus.task_stem("mml-m7-astrafar3-r1") == "astrafar3"


def test_figure_columns():
    cols, measured = fnlcensus.figure_columns(["ID", "Unit and function", "Bytes", "Job", "Best score", "Outcome"])
    assert cols[0] == 4 and measured == [4]
    # two-column form-pass table (hard-m7-nearretry2.md): the result is the second cell, not a missing third (censustool1fix1)
    cols, measured = fnlcensus.figure_columns(["Unit and function", "Best observed and stopping reason"])
    assert cols[0] == 1 and measured == [1]
    assert fnlcensus.figure_columns(["Row", "Tried", "Why stopped / next lever", "Final farm job"])[0][0] == 2
    assert fnlcensus.figure_columns(["Row", "Farm client UTC start -> stop", "Farm job / best permuter score"])[0][0] == 2
    assert fnlcensus.figure_columns(["Function", "Bytes", "Sweep evidence", "Honest comparison"])[0] == [2]
    assert fnlcensus.figure_columns(["#", "function", "result", "what was tried"])[0][0] == 2


# --- brief Rows: affirmative assignments only (censustool1fix1) ----------------------------------------------------------------

ROWS = """\
Read the cited hard-log line first. Before each row, skip it if another task's LIVE claim names that function (astrafar2 holds
F040 in game_800203A8.c: keep your hunks to your function).
1. F248 `src/ovl/support/text.c` `Support_draw_weapon_gauge` (187 / 892 B; `hard-m7-fnlstage11.md:68`).
2. F002 `src/main/game.c` `Debug_draw_crash_screen` (196 / 1,228 B; fablepass6 took F037 there).
3. family `Stg_copy_like` (st0c, st10; best 15 each).
Stretch: F031 `src/main/game_800203A8.c` `Tile_split_quad` (284 / 1,344 B); it and F042 are near siblings
(astrafar2 holds F040/F042, so stop at F031).
Not yours: F217 (st19) and F202 (st13) wait for the decomp tip; F055 (actor_anim.c) waits for lane8's tip.
"""


def test_assigned_keys_skip_negative_mentions():
    keys = ["support/text:Support_draw_weapon_gauge", "main/game:Debug_draw_crash_screen", "main/game_800203A8:Tile_split_quad",
            "main/game_800203A8:Model_draw_entry_mode2", "main/game_800203A8:Model_draw_entry_mode0",
            "main/game_800203A8:Model_draw_entry_mode3", "st19/text:St19_step_aim_release_child",
            "st13/text_80104F90:Stg_spawn_pass", "main/actor_anim:Actor_anim_decode_frames",
            "st0c/text_80105868:Stg_copy_like", "st10/text_8010558C:Stg_copy_like", "st0d/text_80104C9C:Stg_copy_like"]
    fids = ["F248", "F002", "F031", "F040", "F037", "F042", "F217", "F202", "F055", "F100", "F101", "F102"]
    m = fnlcensus.Matcher(keys, dict(zip(keys, fids)))
    got = {m.ids[k] for k in fnlcensus.assigned_keys(ROWS, "astrafar3", {"astrafar2", "astrafar3", "fablepass6"}, m)}
    assert got == {"F248", "F002", "F100", "F101", "F031"}, got
    # the real line of m7-astrafar3-r1-task.md:37, alone or after the items: none of its three rows is held
    real = "Not yours: F217 (st19) and F202 (st13) wait for the decomp tip; F055 (actor_anim.c) waits for lane8's tip.\n"
    assert fnlcensus.assigned_keys(real, "astrafar3", {"astrafar3"}, m) == set()
    assert fnlcensus.assigned_keys("1. F248 here\n" + real, "astrafar3", {"astrafar3"}, m) == {keys[0]}
    for line in ("- F217 taken by astrafar4", "- F202: decomp's row, not yours", "* F055 belongs to lane8 (later batch)"):
        assert fnlcensus.assigned_keys(line, "astrafar3", {"astrafar3"}, m) == set(), line


# --- a synthetic repo: newest pass, exclusions, holds ---------------------------------------------------------------------------

def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True).stdout.strip()


def write(repo, rel, text):
    p = repo / rel
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


def commit(repo, msg, date):
    git(repo, "add", "-A")
    subprocess.run(["git", "-C", str(repo), "commit", "-qm", msg], check=True,
                   env={"GIT_AUTHOR_DATE": date, "GIT_COMMITTER_DATE": date, "GIT_AUTHOR_NAME": "t",
                        "GIT_AUTHOR_EMAIL": "t@t", "GIT_COMMITTER_NAME": "t", "GIT_COMMITTER_EMAIL": "t@t",
                        "PATH": "/usr/bin:/bin", "HOME": str(repo)})


STAGE = """\
#ifdef NON_MATCHING
static __inline__ void Stg_pos(void) {}
void Stg_copy_like(void) { Stg_pos(); }
#else
INCLUDE_ASM("asm/us/st/nonmatchings/text", Stg_copy_like);
#endif
"""

HAND = """\
#ifdef NON_MATCHING
void Hand_asm(void) {}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", Hand_asm);
#endif
#ifdef NON_MATCHING
void New_since_census(void) {}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", New_since_census);
#endif
"""

CLAIMS = """\
# Claims

| lane | scope | state |
|---|---|---|
| laneB | x1 (mml-x1-r1): `src/ovl/st10/text_8010558C.c` `Stg_copy_like` | live |
| laneB | x0 (mml-x0-r1): F001 | released |
"""


@pytest.fixture()
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    write(r, "src/main/game_80012345.c", SRC)
    write(r, "src/main/game_80017618.c", HAND)
    write(r, "src/ovl/st0c/text_80105868.c", STAGE)
    write(r, "src/ovl/st10/text_8010558C.c", STAGE)
    write(r, "src/pc/ignored.c", SRC)
    write(r, fnlcensus.CENSUS, CENSUS_DOC)
    write(r, "docs/hard/hard-m7-old.md", "| Row | Function | Before -> best |\n|---|---|---|\n"
          "| F001 | `Real_after_helper` | 30 -> 20 |\n")
    write(r, "docs/claims.md", "# Claims\n\n| lane | scope | state |\n|---|---|---|\n")
    commit(r, "base", "2026-11-01T00:00:00")
    write(r, "docs/hard/hard-m7-new.md",
          "| ID | Unit and function | Bytes | Job | Best score | Outcome |\n|---|---|---|---|---|---|\n"
          "| F001 | main/game_80012345:Real_after_helper | 64 |  |  | Deferred |\n"
          "| F004 \\| F005 | Stg_copy_like pair | 32 | j1 | 7 | Done |\n"
          "\n| Function | Unit | Lines |\n|---|---|---|\n| `Flipped` | `game_80012345` | 5 |\n")
    commit(r, "new pass", "2026-11-02T00:00:00")
    git(r, "branch", "laneB")
    git(r, "checkout", "-q", "laneB")
    write(r, "src/ovl/st0c/text_80105868.c", "void Stg_copy_like(void) {}\n")     # promoted on the lane
    write(r, "docs/claims.md", CLAIMS)
    commit(r, "lane work", "2026-11-03T00:00:00")
    git(r, "checkout", "-q", "master")
    return r


def test_synthetic_census_counts_and_passes(repo):
    sha, rows, helpers, notes = fnlcensus.census("master", root=repo)
    by = {r["key"]: r for r in rows}
    assert set(by) == {"main/game_80012345:Real_after_helper", "main/game_80012345:Flipped", "main/game_80012345:Two_a",
                       "main/game_80012345:Two_b", "main/game_80017618:Hand_asm", "main/game_80017618:New_since_census",
                       "st0c/text_80105868:Stg_copy_like", "st10/text_8010558C:Stg_copy_like"}
    assert by["main/game_80012345:Flipped"]["excluded"] == "R"
    assert by["main/game_80017618:Hand_asm"]["excluded"] == "R4"
    # newest pass: the ledger row with no figure is not a pass; the older doc's row stands
    assert by["main/game_80012345:Real_after_helper"]["newest"] == "hard-m7-old.md:3 30 -> 20"
    assert by["st10/text_8010558C:Stg_copy_like"]["newest"] == "hard-m7-new.md:4 7"
    assert by["main/game_80012345:Flipped"]["newest"] == "hard-m7-new.md:8 5"
    s = fnlcensus.summary(sha, rows, helpers, False)
    # 5 census rows (Two_a/Two_b and New_since_census have no ID), F002 R, F003 R4; helpers: 3 in SRC, 1 per stage file
    assert s.endswith(": 5 census rows / 2 excluded (R 1, R4 1) / 3 open; 3 uncensused; 5 helpers skipped; 0 open exhausted"), s


def test_synthetic_holds(repo, tmp_path):
    brief = tmp_path / "x2-task.md"
    brief.write_text("# Task x2\n\n## Rows\n- `Real_after_helper` in main\n\n## Do\nF004\n")
    old = tmp_path / "x3-task.md"
    old.write_text("# Task x3: F004\n\n## Do\n1. F003 here; x2: F005\n")
    tasks = [{"id": "mml-x2-r1", "state": "running", "role": "code", "brief": str(brief), "lane": "laneB"},
             {"id": "mml-x3-r1", "state": "queued", "role": "code", "brief": str(old), "lane": "nolane"},
             {"id": "mml-x4-r1", "state": "done", "role": "code", "brief": str(brief)},
             {"id": "mml-x2-review-r1", "state": "running", "role": "review", "brief": str(old)}]
    sha, rows, helpers, notes = fnlcensus.census("master", holds=True, lanes=["laneB"], root=repo, tasks=tasks)
    by = {r["key"]: r["holds"] for r in rows}
    assert by["main/game_80012345:Real_after_helper"] == ["task:x2-r1"]           # Rows by name; F004 in Do ignored
    assert by["st0c/text_80105868:Stg_copy_like"] == ["task-do:x3-r1", "promoted:laneB"]
    assert by["st10/text_8010558C:Stg_copy_like"] == ["claim:laneB"]                 # F005 after "x2:" is not x3's
    assert by["main/game_80017618:Hand_asm"] == ["task-do:x3-r1"]
    assert notes == []                      # a task's queue lane that names no ref is skipped silently (censustool2)
    s = fnlcensus.summary(sha, rows, helpers, True)
    assert "/ 3 open / 3 held / 0 open not held;" in s, s


def test_cli_summary_and_md(repo, monkeypatch, capsys):
    monkeypatch.setattr(fnlcensus, "ROOT", repo)
    monkeypatch.setattr(fnlcensus.census, "__defaults__", (False, None, repo, None, None))
    assert fnlcensus.main(["master", "--summary"]) == 0
    assert capsys.readouterr().out.count("\n") == 1
    assert fnlcensus.main(["master", "--md"]) == 0
    out = capsys.readouterr().out
    assert "| F004 | `st0c/text_80105868:Stg_copy_like` | S \\| N | open |" in out and "Helpers skipped:" in out
    assert fnlcensus.main(["no-such-rev"]) == 2


# --- the pinned live counts ------------------------------------------------------------------------------------------------

@pytest.mark.skipif(not has_commit(PIN), reason=f"needs this repo's commit {PIN}")
def test_pinned_counts_at_ca63dca0a1():
    sha, rows, helpers, _ = fnlcensus.census(PIN)
    assert fnlcensus.summary(sha, rows, helpers, False) == (
        "fnlcensus: REV ca63dca0a1: 219 census rows / 75 excluded (R 58, R4 17) / 144 open; 0 uncensused; 33 helpers skipped; 0 open exhausted")
    keys = {r["key"]: r["id"] for r in rows}
    # the 10 rows m7-backlogplan2's hand census lost behind a helper (first definition per block): all present
    for key, fid in [("main/actor_anim:Actor_anim_decode_frames", "F055"), ("main/game_8002D004:func_8002EA50", "F111"),
                     ("main/game_80043F34:Stage_fade_step", "F063"), ("main/game_800485E4:Map_part_collide", "F075"),
                     ("st0b/text_8010A110:Stg_draw_slot_pair_spiral", "F184"),
                     ("st0d/text_80104C9C:Stg_draw_slot_pair_spiral", "F190"),
                     ("st0c/text_80105868:Stg_launch_from_third_point", "F188"),
                     ("st10/text_8010558C:Stg_launch_from_third_point", "F196"),
                     ("st11/text_801041A4:Stg_launch_from_third_point", "F198"),
                     ("support/text:Support_draw_weapon_gauge", "F248")]:
        assert keys.get(key) == fid, key
    assert not {h[1].split(":")[1] for h in helpers} & {r["key"].split(":")[1] for r in rows}
    # the two-column hard-m7-nearretry2.md table gives its result cell (censustool1fix1)
    newest = {r["id"]: r["newest"] for r in rows}
    assert newest["F095"].startswith("hard-m7-nearretry2.md:11 5 lines (548 B)"), newest["F095"]
    assert newest["F135"].startswith("hard-m7-nearretry2.md:12 Stopped at 25 differing lines"), newest["F135"]
    assert newest["F175"].startswith("hard-m7-nearretry2.md:7 5 lines in each copy (score 45"), newest["F175"]


def test_claim_live():
    import claimslint
    assert fnlcensus.claim_live("live", claimslint) and fnlcensus.claim_live("**live**: x", claimslint)
    assert fnlcensus.claim_live("in review", claimslint)
    assert not fnlcensus.claim_live("released: done; live test later", claimslint)
    assert not fnlcensus.claim_live("done", claimslint)


# --- prose holds, effort, lanes (m7-censustool2) ---------------------------------------------------------------------------

def test_ticked_names_slash_families():
    names = fnlcensus.ticked_names("F038/F041 `Model_split_quad`/`_copy` (15/17), F035/F036 `Map_walk_models_mode01/23` (20)")
    assert {"Model_split_quad", "Model_split_quad_copy", "Map_walk_models_mode01", "Map_walk_models_mode23"} <= names


def test_synthetic_prose_holds(repo, tmp_path):
    brief = tmp_path / "x5-task.md"
    brief.write_text("# Task x5\n\n## Why\nRows: F001 main `Real_after_helper` 30 -> 20 (x0, 25 min), F004 st0c "
                     "`Stg_copy_like` (5).\nContext only: fablepass5's F005 method; st10 `Stg_copy_like` is cited.\n\n"
                     "F002 `Flipped` is held by x9.\n\n## Do\n1. Start after x9 (F003).\n")
    tasks = [{"id": "mml-x5-r1", "state": "queued", "role": "code", "brief": str(brief)},
             {"id": "mml-x9-r1", "state": "done", "role": "code", "brief": str(brief)}]
    sha, rows, _, _ = fnlcensus.census("master", holds=True, lanes=[], root=repo, tasks=tasks)
    by = {r["key"]: r for r in rows}
    assert by["main/game_80012345:Real_after_helper"]["holds"] == ["task-why:x5-r1"]
    assert by["main/game_80012345:Real_after_helper"]["why"] == ["x5-task.md:4"]
    # F004 stands beside its function; F005 (st10, the same name) only in a sentence of its own with no backticked name;
    # F002 is "held by x9"; F003 in Do has no backticked name (and the Do fallback skips it after x9's name)
    assert by["st0c/text_80105868:Stg_copy_like"]["holds"] == ["task-why:x5-r1"]
    assert by["st10/text_8010558C:Stg_copy_like"]["holds"] == []
    assert by["main/game_80012345:Flipped"]["holds"] == []
    assert by["main/game_80017618:Hand_asm"]["holds"] == []


def test_synthetic_effort_and_exhausted(repo):
    write(repo, "docs/hard/hard-m7-passa.md",
          "| Row | Function | Before -> best | Minutes | What was tried | Result |\n|---|---|---|---|---|---|\n"
          "| F004 | `Stg_copy_like` | 9 -> 5 | 30 | About 12 forms of the copy. | Stopped. |\n"
          "| F001 | `Real_after_helper` | 30 -> 20 | 40 | Twelve forms. | Stopped. |\n"
          "| F005 | `Stg_copy_like` | 9 -> 9 | 25 + permuter | Nothing counted. | Stopped. |\n")
    commit(repo, "pass a", "2026-11-04T00:00:00")
    git(repo, "checkout", "-q", "laneB")
    write(repo, "docs/hard/hard-m7-passb.md",
          "| ID | Function | Before -> best | Minutes (approx.) | Trials | Stopping point |\n|---|---|---|---|---|---|\n"
          "| F004 | `Stg_copy_like` | 5 -> 4 | 26 | 31 | Scheduling. |\n"
          "| F001 | `Real_after_helper` | 20 -> 20 | 10 | 40 | Under the floor. |\n")
    commit(repo, "pass b on the lane", "2026-11-05T00:00:00")
    git(repo, "checkout", "-q", "master")
    sha, rows, helpers, _ = fnlcensus.census("master", holds=True, lanes=["laneB"], root=repo, tasks=[])
    by = {r["id"]: r for r in rows}
    assert fnlcensus.effort_text(by["F004"]["effort"]) == "passa 30m/12f; passb 26m/31f" and by["F004"]["exhausted"]
    assert fnlcensus.effort_text(by["F001"]["effort"]) == "passa 40m/12f; passb 10m/40f" and not by["F001"]["exhausted"]
    assert fnlcensus.effort_text(by["F005"]["effort"]) == "passa 25m/?f" and not by["F005"]["exhausted"]
    assert fnlcensus.summary(sha, rows, helpers, True).endswith("; 1 open exhausted")
    # without --holds only REV's logs count: passb is on the lane alone
    _, rows, _, _ = fnlcensus.census("master", root=repo)
    assert fnlcensus.effort_text({r["id"]: r for r in rows}["F004"]["effort"]) == "passa 30m/12f"


ASTRA9 = ROOT / "docs/hard/hard-m7-astrapass9.md"
ASTRA9_KEYS = {"main/game_800203A8:Model_draw_jointed_pools": "F048", "st05/text_8011A194:Stg_route_choose_move_state": "F147",
               "st05/text_8011A194:Stg_hit_spin_step": "F152"}


@pytest.mark.skipif(not ASTRA9.exists(), reason="needs docs/hard/hard-m7-astrapass9.md")
def test_effort_astrapass9_queue_minutes_section():
    """m7-censustool2fix1 finding 1: the fix-round table's prose says its minutes include queued and running farm time, so
    F048/F147/F152 keep their active 3/3/2 minutes, not 35/34/31."""
    m = fnlcensus.Matcher(list(ASTRA9_KEYS), ASTRA9_KEYS)
    got = {ASTRA9_KEYS[k]: mins for k, _, mins, _ in fnlcensus.effort_rows(str(ASTRA9), ASTRA9.read_text(), m)}
    assert got == {"F048": 3, "F147": 3, "F152": 2}


def test_effort_rejects_queue_and_wall_minutes():
    m = fnlcensus.Matcher(["main/u:Fa", "main/u:Fb"], {"main/u:Fa": "F001", "main/u:Fb": "F002"})
    labelled = ("| ID | Function | Queue minutes | Forms |\n|---|---|---|---|\n| F001 | `Fa` | 40 | 12 |\n\n"
                "| ID | Function | Wall minutes | Trials |\n|---|---|---|---|\n| F002 | `Fb` | 40 | 12 |\n")
    assert fnlcensus.effort_rows("docs/hard/hard-m7-q.md", labelled, m) == []
    prose = ("## Fix round\n\nTimes are approximate minutes of row work, including each farm client's queue and run time.\n\n"
             "| ID | Function | Minutes | Forms |\n|---|---|---|---|\n| F001 | `Fa` | 40 | 12 |\n\n"
             "Active trial minutes only.\n\n| ID | Function | Minutes | Forms |\n|---|---|---|---|\n| F002 | `Fb` | 30 | 7 |\n")
    assert fnlcensus.effort_rows("docs/hard/hard-m7-q.md", prose, m) == [("main/u:Fb", "q", 30, 7)]


def test_queue_minutes_never_reach_exhausted(repo):
    """An explicit `Queue minutes` table with a qualifying forms count is no pass toward the exhaustion floor."""
    write(repo, "docs/hard/hard-m7-passa.md",
          "| Row | Function | Minutes | Forms |\n|---|---|---|---|\n| F004 | `Stg_copy_like` | 30 | 12 |\n")
    write(repo, "docs/hard/hard-m7-passq.md",
          "| Row | Function | Queue minutes | Forms |\n|---|---|---|---|\n| F004 | `Stg_copy_like` | 60 | 31 |\n")
    commit(repo, "passes", "2026-11-04T00:00:00")
    _, rows, _, _ = fnlcensus.census("master", root=repo)
    f004 = {r["id"]: r for r in rows}["F004"]
    assert fnlcensus.effort_text(f004["effort"]) == "passa 30m/12f" and not f004["exhausted"]


def test_prose_holds_name_from_excluded_clause(repo, tmp_path):
    """m7-censustool2fix1 finding 2: a backticked name in a dropped clause cannot pair with an F-id in a kept one."""
    brief = tmp_path / "x5-task.md"
    brief.write_text("# Task x5\n\n## Why\nF002 is a context reference (`Flipped` is held by x9).\n\n"
                     "F001 main `Real_after_helper` is this pass's row.\n")
    tasks = [{"id": "mml-x5-r1", "state": "queued", "role": "code", "brief": str(brief)},
             {"id": "mml-x9-r1", "state": "done", "role": "code", "brief": str(brief)}]
    _, rows, _, _ = fnlcensus.census("master", holds=True, lanes=[], root=repo, tasks=tasks)
    by = {r["key"]: r for r in rows}
    assert by["main/game_80012345:Flipped"]["holds"] == []
    assert by["main/game_80012345:Real_after_helper"]["holds"] == ["task-why:x5-r1"]       # positive control


def test_resolve_lanes(repo, monkeypatch):
    monkeypatch.setattr(fnlcensus, "DEFAULT_LANES", ("laneB", "laneGone"))
    sha_b = git(repo, "rev-parse", "laneB").strip()
    assert fnlcensus.resolve_lanes(None, [], repo) == ([("laneB", "laneB")], [])          # a missing default: silent
    assert fnlcensus.resolve_lanes(["laneB=" + sha_b, "nope"], [], repo) == ([("laneB", sha_b)], ["nope"])
    wt = repo.parent / "wt"
    git(repo, "worktree", "add", "-q", "-b", "laneC", str(wt), "master")
    tasks = [{"id": "a", "state": "running", "lane": "lane1", "run_lane": "lane1", "worktree": str(wt)},
             {"id": "b", "state": "queued", "lane": "laneB", "worktree": str(wt)},     # pinned above: not added again
             {"id": "c", "state": "done", "lane": "master"}]
    assert fnlcensus.resolve_lanes(["laneB=" + sha_b], tasks, repo) == ([("laneB", sha_b), ("laneC", "laneC")], [])


def test_cli_why_and_tasks_file(repo, tmp_path, monkeypatch, capsys):
    brief = tmp_path / "x6-task.md"
    brief.write_text("# Task x6\n\n## Why\nF001 `Real_after_helper` (30 -> 20).\n")
    saved = tmp_path / "ls.json"
    saved.write_text('[{"id": "mml-x6-r1", "state": "ready", "role": "code", "brief": "%s"}]' % brief)
    monkeypatch.setattr(fnlcensus, "ROOT", repo)
    monkeypatch.setattr(fnlcensus, "DEFAULT_LANES", ())
    monkeypatch.setattr(fnlcensus.census, "__defaults__", (False, None, repo, None, None))
    assert fnlcensus.main(["master", "--holds", "--why", "--tasks", str(saved)]) == 0
    line = next(x for x in capsys.readouterr().out.splitlines() if x.startswith("F001\t"))
    assert line.split("\t")[4:] == ["task-why:x6-r1", "hard-m7-old.md:3 30 -> 20", "-", "-", "x6-task.md:4"]


# The m7-backlogplan3 acceptance (m7-censustool2): at master c1fdd97e59, with farmhits pinned at its 2026-12-02 14:35 tip, the
# three briefs that name their rows in prose (their `## Why` paragraphs as dispatched, and opusform2's first `## Do` item) hold
# exactly their rows; a context mention holds nothing; F101 and F062 are the open rows flagged exhausted. The full 108 -> 86
# count needs every live brief of that hour (report m7-censustool2-r1, pinned servbot fixture outside git).
ACC_REV, ACC_FARMHITS = "c1fdd97e59", "0050c9dd7f9d7523f3c359c1cff10ca175d9ea84"
WHY_OPUSFORM1 = (
    'After the near-row retries (nearretry1-4) and fnlstage10/11, nine stage rows sit at 2-5 lines with a named '
    'cause, and none has had a second hand pass with the newer levers: [M42] is not relevant to them; the levers '
    "are the recorded best forms plus `cc1 -da` loop-pass dumps (fablepass5's F233 method). Rows (census ID, unit, "
    'function, best and source): F175/F187/F195 `Stg_track_player_pitch` family st0a/st0c/st10 (5 lines each, '
    'nearretry2), F149 st05 `St05_step_dash_to_point_face_player` (4 in its normal unit, nearretry2), F148 st05 '
    '`Stg_landing_sequence_step` (4), F246 shl_0d `Shl_append_beam_segments` (4), F210 st14 '
    '`St14_step_walk_and_turn` (4, fnlstage11:19), F179 st0b `Stg_update_multi_part_actor` (2) and F237 st1d '
    '`St1d_step_damage_dispatch` (2).'
)
WHY_OPUSFORM2 = (
    'Six mid rows got a large one-pass drop that the next pass never followed up: F101 main `Camera_build_eye` 63 '
    '-> 6 (astrapass8, 39 min), F147 st05 `Stg_route_choose_move_state` 73 -> 15 (astrapass9), F060 main '
    '`Stage_idx_apply_choices` 52 -> 16 (astrapass7), F062 main `StgFx_step_effect` 43 -> 16 (fablepass5, '
    'experiment only, the switch and distance findings recorded), F152 st05 `Stg_hit_spin_step` 75 -> 23 '
    '(astrapass9), F049 main `Model_draw_jointed_block` 147 -> 38 (astrafar1, lane8). The recorded best form is the'
    ' seed, and Opus is the type for the hard last lines.'
)
DO_OPUSFORM2 = (
    '1. Start after permsweep3 (skip rows it promoted) and after astrafar1 merges (F049; skip F049 if not merged at'
    " start). Rebuild each row's best from its hard-log entry and measure it (`tools/diff.py FUNC --nonmatching`, "
    'then the normal unit), recording before -> rebuilt.\n2. As draft 2 items 2-3, hard log '
    '`docs/hard/hard-m7-opusform2.md`. Note F101: astrapass8 says the farm score 20 used an uninitialized third '
    'argument, which is refused. Keep the call contract.\nChecks and review focus: as draft 2.'
)
WHY_FABLEPASS8 = (
    'Ten main rows at 6-20 lines have had only the fnlmain10/11 trials and one nearretry batch, with no measured '
    'hand pass at the effort floor: F108 `Model_draw_jointed_unflagged` (6), F058 `Camera_scene_reset` (8), F115 '
    '`func_80031D5C` (8), F083 `Contact_test_object` (11), F072 `func_80049C54` (15), F038/F041 '
    '`Model_split_quad`/`_copy` (15/17, one shape), F119 `Player_start_hit_effect` (17), F028 `Tile_draw_by_depth` '
    '(19), F035/F036 `Map_walk_models_mode01/23` (20, one shape). Fable form work suits this band (fablepass3/5 '
    'closed rows of this size).'
)
CONTEXT = "## Why\nfablepass6 holds st13 `Stg_watch_update` and game_800203A8.c `Scene_draw_step`; F240 waits.\n"


@pytest.mark.skipif(not (has_commit(ACC_REV) and has_commit(ACC_FARMHITS)), reason="needs this repo's history")
def test_acceptance_prose_holds_at_c1fdd97e59(tmp_path):
    briefs = {"opusform1": "## Why\n" + WHY_OPUSFORM1 + "\n## Do\n",
              "opusform2": "## Why\n" + WHY_OPUSFORM2 + "\n## Do\n" + DO_OPUSFORM2 + "\n",
              "fablepass8": "## Why\n" + WHY_FABLEPASS8 + "\n", "namectx1": CONTEXT}
    tasks = []
    for name, body in briefs.items():
        p = tmp_path / f"m7-{name}-r1-task.md"
        p.write_text(f"# Task m7-{name}\n\n{body}")
        tasks.append({"id": f"mml-m7-{name}-r1", "state": "queued", "role": "code", "brief": str(p)})
    sha, rows, _, _ = fnlcensus.census(ACC_REV, holds=True, lanes=["farmhits=" + ACC_FARMHITS], tasks=tasks)
    held = {}
    for r in rows:
        for h in r["holds"]:
            if h.startswith("task"):
                held.setdefault(h.split(":")[1].split("-")[1], set()).add(r["id"])
    assert held == {
        "opusform1": {"F148", "F149", "F175", "F179", "F187", "F195", "F210", "F237", "F246"},
        "opusform2": {"F049", "F060", "F062", "F101", "F147", "F152"},
        "fablepass8": {"F028", "F035", "F036", "F038", "F041", "F058", "F072", "F083", "F108", "F115", "F119"}}
    assert {r["id"] for r in rows if r["exhausted"] and not r["excluded"]} == {"F062", "F101"}
