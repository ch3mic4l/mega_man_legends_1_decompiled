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
    assert fnlcensus.unit_key("src/ovl/st09/tile_triggers_and_shootables.c") == "st09/tile_triggers_and_shootables"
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
| F003 | `main/cd_loader:Memory_range_zero` | 32 | S | 4 | x |
| F004 | `st0c/turning_and_leashed_actors:Stg_copy_like` | 32 | S \\| N | 4 | x |
| F005 | `st10/npcs_and_shooters:Stg_copy_like` | 32 | S | 4 | x |

## Later section
| F099 | `main/game:Not_census` | 1 | S | 1 | x |
"""


def test_census_table():
    t = fnlcensus.census_table(CENSUS_DOC)
    assert t["main/game_80012345:Flipped"] == ("F002", "R; N")
    assert t["st0c/turning_and_leashed_actors:Stg_copy_like"] == ("F004", "S | N")
    assert "main/game:Not_census" not in t


def test_matcher_shared_names_need_unit():
    keys = ["st0c/turning_and_leashed_actors:Stg_copy_like", "st10/npcs_and_shooters:Stg_copy_like", "main/game_80012345:Flipped"]
    m = fnlcensus.Matcher(keys, {"main/game_80012345:Flipped": "F002"})
    assert m.keys_in("`Flipped`") == {"main/game_80012345:Flipped"}
    assert m.keys_in("F002 row") == {"main/game_80012345:Flipped"}
    assert m.keys_in("Stg_copy_like") == set()                       # shared name, no unit: not a match
    assert m.keys_in("st10 `Stg_copy_like`") == {"st10/npcs_and_shooters:Stg_copy_like"}
    assert m.keys_in("Stg_copy_like_extra Flipped2") == set()         # whole words only


def test_figure_columns():
    cols, measured = fnlcensus.figure_columns(["ID", "Unit and function", "Bytes", "Job", "Best score", "Outcome"])
    assert cols[0] == 4 and measured == [4]
    # two-column form-pass table (hard-m7-nearretry2.md): the result is the second cell, not a missing third (censustool1fix1)
    cols, measured = fnlcensus.figure_columns(["Unit and function", "Best observed and stopping reason"])
    assert cols[0] == 1 and measured == [1]
    assert fnlcensus.figure_columns(["Row", "Tried", "Why stopped / next lever", "Final farm job"])[0][0] == 2
    assert fnlcensus.figure_columns(["Row", "Farm client UTC start -> stop", "Farm job / best permuter score"])[0] == [2]
    assert fnlcensus.figure_columns(["Function", "Bytes", "Sweep evidence", "Honest comparison"])[0] == []     # no figure header: unparsed
    assert fnlcensus.figure_columns(["#", "function", "result", "what was tried"])[0][0] == 2


# --- brief Rows and claims scopes: fixed fields only (retro 2026-12-03 #2) -----------------------------------------------------

ROWS = """\
Read the cited hard-log line first (astrafar2 holds F040 in world_draw.c).
1. F248 `src/ovl/support/support_screen.c` `Support_draw_weapon_gauge` (187 / 892 B; `hard-m7-fnlstage11.md:68`).
2. F002 `src/main/game.c` `Debug_draw_crash_screen` (196 / 1,228 B; fablepass6 took F037 there).
3. F101 taken by astrafar4
Stretch: F031 `src/main/world_draw.c` `Tile_split_quad` (284 / 1,344 B).
Not yours: F217 (st19) and F202 (st13) wait for the decomp tip; F055 (actor_anim.c) waits for lane8's tip.
"""


def test_row_fields_take_the_fixed_item_form_only(tmp_path):
    """m7-censustool1 review #1: the real `Not yours` line (m7-astrafar3-r1-task.md:37) and other owners' rows are no holds."""
    ids = {"support/support_screen:Support_draw_weapon_gauge": "F248", "main/game:Debug_draw_crash_screen": "F002",
           "main/world_draw:Tile_split_quad": "F031", "main/world_draw:Model_draw_entry_mode2": "F040",
           "main/game:Other": "F037", "main/game:Camera_build_eye": "F101", "st19/near_actors_and_gun_foes:St19_step_aim_release_child": "F217",
           "st13/objects_and_actors:Stg_spawn_pass": "F202", "main/actor_anim:Actor_anim_decode_frames": "F055",
           "main/game:Untouched": "F060"}
    m = fnlcensus.Matcher(ids, ids)
    assert {ids[k] for k in fnlcensus.row_fields(ROWS, m)} == {"F248", "F002", "F031"}
    assert fnlcensus.row_fields("1. F248 `src/main/game.c` `Debug_draw_crash_screen`", m) == set()     # F-id and name disagree
    brief = tmp_path / "x-task.md"
    brief.write_text("# Task x\n\n## Rows\n" + ROWS + "\n## Do\nF060 is context.\n")
    held, loose = fnlcensus.task_holds([{"id": "mml-x-r1", "state": "queued", "role": "code", "brief": str(brief)}], m)
    assert {ids[k] for k in held} == {"F248", "F002", "F031"}
    assert {ids[k] for k in loose} == {"F040", "F037", "F101", "F217", "F202", "F055", "F060"}


def test_scope_fields():
    keys = ["main/game:Aa", "main/game:Bb", "main/game_80012345:Cc", "st10/area_spawns_and_near_actors:Dd"]
    f = lambda scope: fnlcensus.scope_fields(scope, keys)
    assert f("m7-x r1 (mml-x-r1): `docs/claims.md` (own row), `src/main/game.c` (Aa, Bb), `src/main/game_80012345.c` (Cc body only)") \
        == {"main/game:Aa", "main/game:Bb", "main/game_80012345:Cc"}
    assert f("m7-x r1 (mml-x-r1, branch `decomp`): `src/ovl/st10/area_spawns_and_near_actors.c` `Dd`") == {"st10/area_spawns_and_near_actors:Dd"}
    assert f("x: `src/main/game.c` (data identifiers outside Aa and Bb)") == set()
    assert f("x: everything except `src/main/game.c` (Aa), `src/main/game_80012345.c` (Cc)") == set()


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
void Memory_range_zero(void) {}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", Memory_range_zero);
#endif
#ifdef NON_MATCHING
void New_since_census(void) {}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/cd_loader", New_since_census);
#endif
"""

CLAIMS = """\
# Claims

| lane | scope | state |
|---|---|---|
| laneB | x1 (mml-x1-r1): `src/ovl/st10/npcs_and_shooters.c` `Stg_copy_like` | live |
| laneB | x0 (mml-x0-r1): F001 | released |
"""


@pytest.fixture()
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    write(r, "src/main/game_80012345.c", SRC)
    write(r, "src/main/cd_loader.c", HAND)
    write(r, "src/ovl/st0c/turning_and_leashed_actors.c", STAGE)
    write(r, "src/ovl/st10/npcs_and_shooters.c", STAGE)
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
    write(r, "src/ovl/st0c/turning_and_leashed_actors.c", "void Stg_copy_like(void) {}\n")     # promoted on the lane
    write(r, "docs/claims.md", CLAIMS)
    commit(r, "lane work", "2026-11-03T00:00:00")
    git(r, "checkout", "-q", "master")
    return r


def test_synthetic_census_counts_and_passes(repo):
    sha, rows, helpers, notes = fnlcensus.census("master", root=repo)
    by = {r["key"]: r for r in rows}
    assert set(by) == {"main/game_80012345:Real_after_helper", "main/game_80012345:Flipped", "main/game_80012345:Two_a",
                       "main/game_80012345:Two_b", "main/cd_loader:Memory_range_zero", "main/cd_loader:New_since_census",
                       "st0c/turning_and_leashed_actors:Stg_copy_like", "st10/npcs_and_shooters:Stg_copy_like"}
    assert by["main/game_80012345:Flipped"]["excluded"] == "R"
    assert by["main/cd_loader:Memory_range_zero"]["excluded"] == "R4"
    # only the nine of tools/handasm.py: another function of the unit is not R4 (TAIL-Q2b, m7-hasmtier1)
    assert by["main/cd_loader:New_since_census"]["excluded"] == "" and not by["main/cd_loader:New_since_census"]["r4"]
    # newest pass: the ledger row with no figure is not a pass; the older doc's row stands
    assert by["main/game_80012345:Real_after_helper"]["newest"] == "hard-m7-old.md:3 30 -> 20"
    assert by["st10/npcs_and_shooters:Stg_copy_like"]["newest"] == "hard-m7-new.md:4 7"
    assert by["main/game_80012345:Flipped"]["newest"] == "hard-m7-new.md:8 5"
    s = fnlcensus.summary(sha, rows, helpers, False)
    # 5 census rows (Two_a/Two_b and New_since_census have no ID), F002 R, F003 R4; helpers: 3 in SRC, 1 per stage file
    assert s.endswith(": 5 census rows / 2 excluded (R 1, R4 1) / 3 open; 3 uncensused; 5 helpers skipped; 0 open exhausted"
                      "; unparsed: 0 newest figures, 0 pass efforts, 0 exhausted flags"), s


def test_synthetic_holds(repo, tmp_path):
    brief = tmp_path / "x2-task.md"
    brief.write_text("# Task x2\n\n## Rows\n- F001 `src/main/game_80012345.c` `Real_after_helper` (30)\n\n## Do\nF004\n")
    old = tmp_path / "x3-task.md"
    old.write_text("# Task x3: F004\n\n## Do\n1. F003 here; x2: F005\n")
    tasks = [{"id": "mml-x2-r1", "state": "running", "role": "code", "brief": str(brief), "lane": "laneB"},
             {"id": "mml-x3-r1", "state": "queued", "role": "code", "brief": str(old), "lane": "nolane"},
             {"id": "mml-x4-r1", "state": "done", "role": "code", "brief": str(brief)},
             {"id": "mml-x2-review-r1", "state": "running", "role": "review", "brief": str(old)}]
    sha, rows, helpers, notes = fnlcensus.census("master", holds=True, lanes=["laneB"], root=repo, tasks=tasks)
    by = {r["id"]: (r["holds"], r["unparsed"], fnlcensus.state_of(r)) for r in rows}
    assert by["F001"] == (["task:x2-r1"], [], "held")
    # a title (x3) and `## Do` text beside a `## Rows` item (x2) name it: no hold
    assert by["F004"] == (["promoted:laneB"], ["unparsed:task:x2-r1", "unparsed:task:x3-r1"], "held")
    assert by["F005"] == (["claim:laneB"], ["unparsed:task:x3-r1"], "held")
    assert by["F003"] == ([], ["unparsed:task:x3-r1"], "excluded R4")
    assert notes == []                      # a task's queue lane that names no ref is skipped silently (censustool2)
    s = fnlcensus.summary(sha, rows, helpers, True)
    assert "/ 3 open / 3 held / 0 unparsed / 0 open not held;" in s, s


def test_cli_summary_and_md(repo, monkeypatch, capsys):
    monkeypatch.setattr(fnlcensus, "ROOT", repo)
    monkeypatch.setattr(fnlcensus.census, "__defaults__", (False, None, repo, None, None))
    assert fnlcensus.main(["master", "--summary"]) == 0
    assert capsys.readouterr().out.count("\n") == 1
    assert fnlcensus.main(["master", "--md"]) == 0
    out = capsys.readouterr().out
    assert "| F004 | `st0c/turning_and_leashed_actors:Stg_copy_like` | S \\| N | open |" in out and "Helpers skipped:" in out
    assert fnlcensus.main(["no-such-rev"]) == 2


# --- the pinned live counts ------------------------------------------------------------------------------------------------

@pytest.mark.skipif(not has_commit(PIN), reason=f"needs this repo's commit {PIN}")
def test_pinned_counts_at_ca63dca0a1():
    sha, rows, helpers, _ = fnlcensus.census(PIN)
    assert fnlcensus.summary(sha, rows, helpers, False).startswith(
        "fnlcensus: REV ca63dca0a1: 219 census rows / 69 excluded (R 58, R4 11) / 150 open; 0 uncensused; 33 helpers skipped; 0 open exhausted;")
    keys = {r["key"]: r["id"] for r in rows}
    # keys name the files as they were at PIN (before m7-filenames1's renames)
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


# --- unparsed prose, effort, lanes (m7-censustool2, retro 2026-12-03 #2) ---------------------------------------------------------------------------

def test_prose_names_are_unparsed_never_holds(repo, tmp_path):
    """m7-censustool2 review #2: `F152 is a context reference (`Name` is held by fablepass6)` is no hold; neither is any prose."""
    brief = tmp_path / "x5-task.md"
    brief.write_text("# Task x5\n\n## Why\nF002 is a context reference (`Flipped` is held by x9).\n\n"
                     "F001 main `Real_after_helper` is this pass's row.\n")
    tasks = [{"id": "mml-x5-r1", "state": "queued", "role": "code", "brief": str(brief)}]
    sha, rows, helpers, _ = fnlcensus.census("master", holds=True, lanes=[], root=repo, tasks=tasks)
    by = {r["id"]: r for r in rows}
    assert not any(r["holds"] for r in rows)
    assert by["F001"]["unparsed"] == by["F002"]["unparsed"] == ["unparsed:task:x5-r1"]
    assert by["F001"]["why"] == ["x5-task.md:6"] and fnlcensus.state_of(by["F001"]) == "unparsed"
    assert "/ 3 open / 0 held / 1 unparsed / 2 open not held;" in fnlcensus.summary(sha, rows, helpers, True)


def test_a_rows_item_hides_no_prose_mention(repo, tmp_path):
    """m7-retrotool19 review #2: F001 in `## Rows` is held, F004 in `## Do` prose stays unparsed (row and summary)."""
    brief = tmp_path / "x6-task.md"
    brief.write_text("# Task x6\n\n## Rows\n1. F001 `src/main/game_80012345.c` `Real_after_helper`\n\n"
                     "## Do\nF002 and F004 need another attempt; F001 first.\n")
    tasks = [{"id": "mml-x6-r1", "state": "queued", "role": "code", "brief": str(brief)}]
    sha, rows, helpers, _ = fnlcensus.census("master", holds=True, lanes=[], root=repo, tasks=tasks)
    by = {r["id"]: r for r in rows}
    assert by["F001"]["holds"] == ["task:x6-r1"] and by["F001"]["unparsed"] == []
    assert by["F002"]["unparsed"] == by["F004"]["unparsed"] == ["unparsed:task:x6-r1"]
    assert fnlcensus.state_of(by["F004"]) == "unparsed" and by["F004"]["why"] == ["x6-task.md:7"]
    assert "/ 3 open / 1 held / 1 unparsed / 1 open not held;" in fnlcensus.summary(sha, rows, helpers, True)


def test_synthetic_effort_and_exhausted(repo):
    write(repo, "docs/hard/hard-m7-passa.md",
          "| Row | Function | Before -> best | Active minutes | Forms | Result |\n|---|---|---|---|---|---|\n"
          "| F004 | `Stg_copy_like` | 9 -> 5 | 30 | 12 | Stopped. |\n"
          "| F001 | `Real_after_helper` | 30 -> 20 | ~40 min | 12 | Stopped. |\n"
          "| F005 | `Stg_copy_like` | 9 -> 9 | 25 + permuter | about 12 forms | Stopped. |\n")
    commit(repo, "pass a", "2026-11-04T00:00:00")
    git(repo, "checkout", "-q", "laneB")
    write(repo, "docs/hard/hard-m7-passb.md",
          "| ID | Function | Before -> best | Form minutes (estimated) | Trials | Stopping point |\n|---|---|---|---|---|---|\n"
          "| F004 | `Stg_copy_like` | 5 -> 4 | 26 | 31 | Scheduling. |\n"
          "| F005 | `Stg_copy_like` | 5 -> 4 | 26 | 31 | Scheduling. |\n"
          "| F001 | `Real_after_helper` | 20 -> 20 | 10 | 40 | Under the floor. |\n")
    commit(repo, "pass b on the lane", "2026-11-05T00:00:00")
    git(repo, "checkout", "-q", "master")
    sha, rows, helpers, _ = fnlcensus.census("master", holds=True, lanes=["laneB"], root=repo, tasks=[])
    by = {r["id"]: r for r in rows}
    assert fnlcensus.effort_text(by["F004"]["effort"]) == "passa 30m/12f; passb 26m/31f" and by["F004"]["exhausted"] is True
    assert fnlcensus.effort_text(by["F001"]["effort"]) == "passa 40m/12f; passb 10m/40f" and by["F001"]["exhausted"] is False
    # cells that are not plain numbers: no figure, and the flag they would decide is unparsed
    assert fnlcensus.effort_text(by["F005"]["effort"]) == "passa ?m/?f; passb 26m/31f" and by["F005"]["exhausted"] is None
    assert fnlcensus.summary(sha, rows, helpers, True).endswith(
        "; 1 open exhausted; unparsed: 0 newest figures, 1 pass efforts, 1 exhausted flags")
    # without --holds only REV's logs count: passb is on the lane alone
    _, rows, _, _ = fnlcensus.census("master", root=repo)
    assert fnlcensus.effort_text({r["id"]: r for r in rows}["F004"]["effort"]) == "passa 30m/12f"


ASTRA9 = ROOT / "docs/hard/hard-m7-astrapass9.md"
ASTRA9_KEYS = {"main/world_draw:Model_draw_jointed_pools": "F048", "st05/stage_objects:Stg_route_choose_move_state": "F147",
               "st05/stage_objects:Stg_hit_spin_step": "F152"}


@pytest.mark.skipif(not ASTRA9.exists(), reason="needs docs/hard/hard-m7-astrapass9.md")
def test_effort_astrapass9_queue_minutes_section():
    """m7-censustool2 review #1: the log's plain `Minutes` columns hold queue time in one table, so none gives a figure."""
    m = fnlcensus.Matcher(list(ASTRA9_KEYS), ASTRA9_KEYS)
    got = fnlcensus.effort_rows(str(ASTRA9), ASTRA9.read_text(), m)
    assert {ASTRA9_KEYS[k] for k, *_ in got} == {"F048", "F147", "F152"} and all(mins is None for _, _, mins, _ in got)


def test_effort_minutes_labels():
    m = fnlcensus.Matcher(["main/u:Fa"], {"main/u:Fa": "F001"})
    table = "| ID | Function | %s | Forms |\n|---|---|---|---|\n| F001 | `Fa` | 40 | 12 |\n"
    rows = lambda label: fnlcensus.effort_rows("docs/hard/hard-m7-q.md", table % label, m)
    for label in ("Queue minutes", "Wall minutes", "Active queue minutes"):
        assert rows(label) == [], label
    assert rows("Minutes") == [("main/u:Fa", "q", None, 12)]
    for label in ("Active min", "Minutes of form work", "Minutes of C form work", "Form work (min)", "Form minutes (estimated)"):
        assert rows(label) == [("main/u:Fa", "q", 40, 12)], label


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
    brief.write_text("# Task x6\n\n## Rows\n1. F001 `src/main/game_80012345.c` `Real_after_helper` (30 -> 20).\n")
    saved = tmp_path / "ls.json"
    saved.write_text('[{"id": "mml-x6-r1", "state": "ready", "role": "code", "brief": "%s"}]' % brief)
    monkeypatch.setattr(fnlcensus, "ROOT", repo)
    monkeypatch.setattr(fnlcensus, "DEFAULT_LANES", ())
    monkeypatch.setattr(fnlcensus.census, "__defaults__", (False, None, repo, None, None))
    assert fnlcensus.main(["master", "--holds", "--why", "--tasks", str(saved)]) == 0
    line = next(x for x in capsys.readouterr().out.splitlines() if x.startswith("F001\t"))
    assert line.split("\t")[4:] == ["task:x6-r1", "hard-m7-old.md:3 30 -> 20", "-", "-", "-", "x6-task.md:4"]


# m7-censustool4: synthetic file cuts and fixed-format effort records.
def test_file_cut_carries_id_and_prints_origin(repo, monkeypatch, capsys):
    old = repo / 'src/main/game_80012345.c'
    old.rename(repo / 'src/main/cut.c')
    commit(repo, 'cut', '2026-11-05T00:00:00')
    _, rows, _, _ = fnlcensus.census('master', root=repo)
    row = next(r for r in rows if r['key'] == 'main/cut:Real_after_helper')
    assert (row['id'], row['origin']) == ('F001', 'main/game_80012345')
    # Refused F002 follows the cut with its exclusion intact.
    refused = next(r for r in rows if r['key'] == 'main/cut:Flipped')
    assert (refused['id'], refused['disp'], refused['excluded']) == ('F002', 'R; N', 'R')
    assert refused['origin'] == 'main/game_80012345'
    monkeypatch.setattr(fnlcensus.census, '__defaults__', (False, None, repo, None, None))
    assert fnlcensus.main(['master', '--md']) == 0
    output = capsys.readouterr().out
    assert '| Census origin / reason |' in output
    assert '| F001 | `main/cut:Real_after_helper`' in output
    assert '| main/game_80012345 |' in output


def test_file_cut_ambiguity_and_existing_keys():
    old = {'main/old:Fa': ('F001', 'S')}
    rows = {'main/new:Fa': (), 'main/other:Fa': ()}
    joined, origins, reasons = fnlcensus.carry_census(rows, old)
    assert joined == old and origins == {}
    assert set(reasons) == set(rows)
    assert all('2 uncensused candidates' in v for v in reasons.values())
    # Two old IDs cannot both migrate to a single new copy.
    old['main/older:Fa'] = ('F002', 'S')
    assert '2 missing census keys' in fnlcensus.carry_census({'main/new:Fa': ()}, old)[2]['main/new:Fa']
    # An extant census key is never an eligible candidate; only the outside copy is.
    old = {'main/old:Fa': ('F001', 'S'), 'main/existing:Fa': ('F002', 'S')}
    joined, origins, reasons = fnlcensus.carry_census({'main/new:Fa': (), 'main/existing:Fa': ()}, old)
    assert joined['main/new:Fa'] == ('F001', 'S') and joined['main/existing:Fa'] == ('F002', 'S')
    assert origins == {'main/new:Fa': 'main/old'} and not reasons
    for excluded in ('R; N', 'R'):
        assert fnlcensus.carry_census({'main/new:Fa': ()}, {'main/old:Fa': ('F001', excluded)})[0]['main/new:Fa'] == ('F001', excluded)
    hand = 'main/cd_loader:Memory_range_zero'
    assert fnlcensus.R4_UNITS == ('main/cd_loader', 'main/game_states')
    assert 'main/new:Memory_range_zero' not in fnlcensus.carry_census({'main/new:Memory_range_zero': ()}, {hand: ('F001', 'S')})[0]
    assert hand not in fnlcensus.carry_census({hand: ()}, {'main/old:Memory_range_zero': ('F001', 'S')})[0]
    # another function of the unit carries like any other (only the nine are R4; TAIL-Q2b, m7-hasmtier1)
    for unit in fnlcensus.R4_UNITS:
        assert fnlcensus.carry_census({unit + ':Fa': ()}, {'main/old:Fa': ('F001', 'S')})[0][unit + ':Fa'] == ('F001', 'S')
    # the scratchpad pair (TAILPLAN-Q2c, m7-hasmtier2) is a tier row in its own unit
    pair = 'main/game_states:Stack_switch_scratchpad'
    assert pair not in fnlcensus.carry_census({pair: ()}, {'main/old:Stack_switch_scratchpad': ('F004', 'S')})[0]


@pytest.mark.parametrize('scope', ['main', 'st0c'])
@pytest.mark.parametrize('retained', ['void Real_after_helper(void) {}\n',
                                      'INCLUDE_ASM("asm/test", Real_after_helper);\n'])
def test_promoted_identity_not_carried_to_same_name(repo, scope, retained):
    # A promoted/ASM original is still present, including when the new copy is in main.
    (repo / 'src/main/game_80012345.c').write_text(retained)
    rel = 'src/main/copy.c' if scope == 'main' else 'src/ovl/st0c/copy.c'
    write(repo, rel, SRC)
    commit(repo, 'same-name copy, original retained', '2026-11-05T00:00:00')
    _, rows, _, _ = fnlcensus.census('master', root=repo)
    copy = next(r for r in rows if r['key'] == scope + '/copy:Real_after_helper')
    assert (copy['id'], copy['disp'], copy['origin'], copy['effort']) == ('-', '-', '-', [])


def test_file_cut_cannot_cross_overlay(repo):
    (repo / 'src/ovl/st0c/turning_and_leashed_actors.c').rename(repo / 'src/ovl/st10/cut.c')
    commit(repo, 'different overlay is not a file cut', '2026-11-05T00:00:00')
    _, rows, _, _ = fnlcensus.census('master', root=repo)
    copy = next(r for r in rows if r['key'] == 'st10/cut:Stg_copy_like')
    assert copy['id'] == '-'


def test_file_cut_refused_and_open_are_ambiguous():
    old = {'main/refused:Fa': ('F001', 'R; N'), 'main/open:Fa': ('F002', 'S')}
    joined, origins, reasons = fnlcensus.carry_census({'main/new:Fa': ()}, old)
    assert joined == old and not origins
    assert '2 missing census keys' in reasons['main/new:Fa']


@pytest.mark.parametrize('minutes,forms,expected', [('≥20 min', '5', None), ('25', '≥4', None),
                                                  ('≥25 min', '≥5', True), ('20', '5', False)])
def test_lower_bound_exhaustion(minutes, forms, expected):
    matcher = fnlcensus.Matcher(['main/u:Fa'], {'main/u:Fa': 'F001'})
    text = ('| ID | Active min | Forms |\n|---|---|---|\n'
            f'| F001 | {minutes} | {forms} |\n')
    row = fnlcensus.effort_rows('hard-m7-bound.md', text, matcher)[0]
    assert fnlcensus.exhausted([('earlier', 25, 5), row[1:]]) is expected


WATCH_IDS = (129, 172, 191, 199, 206, 231, 240)


def test_watch_family_effort_fixed_record():
    keys = {f'st{i}/text:Stg_watch_update': f'F{i:03}' for i in WATCH_IDS}
    matcher = fnlcensus.Matcher(keys, keys)
    path = ROOT / 'docs/hard/hard-m7-watchfam1.md'
    rows = fnlcensus.effort_rows(str(path), path.read_text(), matcher)
    assert sorted(rows) == [(k, 'watchfam1', 162, 139) for k in sorted(keys)]
    assert all(fnlcensus.exhausted([('earlier', 25, 5), (label, minutes, forms)]) is True
               for _, label, minutes, forms in rows)
    # A copy not named by the log receives no family pass.
    assert fnlcensus.effort_rows(str(path), path.read_text(), fnlcensus.Matcher(['st99/text:Stg_watch_update'], {})) == []
    # Unknown syntax stays unknown; a similarly shaped unrelated log gets no exemption.
    text = path.read_text().replace('about 135 + 27', '135 plus an unknown interval')
    assert all(m is None and f == 139 for _, _, m, f in fnlcensus.effort_rows(str(path), text, matcher))
    rows = fnlcensus.effort_rows('hard-m7-unrelated.md', path.read_text(), matcher)
    assert all(m is None and f is None for _, _, m, f in rows)


def test_astrafar8_lower_bounds_without_invented_forms():
    keys = {'main/a:Nearobj_pair_collide': 'F118', 'support/support_screen:Support_draw_weapon_list': 'F247'}
    path = ROOT / 'docs/hard/hard-m7-astrafar8.md'
    rows = fnlcensus.effort_rows(str(path), path.read_text(), fnlcensus.Matcher(keys, keys))
    assert sorted(rows) == [('main/a:Nearobj_pair_collide', 'astrafar8', 41, None),
                            ('support/support_screen:Support_draw_weapon_list', 'astrafar8', 44, None)]
    assert fnlcensus.exhausted([('earlier', 30, 5), rows[1][1:]]) is None
