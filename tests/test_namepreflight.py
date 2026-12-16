"""tools/namepreflight.py: renames against docs/claims.md rows, on throwaway repositories (no game data)."""
import re
import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import namepreflight  # noqa: E402

HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"
FILE = "src/ovl/st05/text_80110D38.c"


def run(repo, *args):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True).stdout.strip()


def write(repo, path, text):
    p = repo / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


def claims(repo, *rows):
    write(repo, "docs/claims.md", HEAD + "".join(f"| {a} | {b} | {c} |\n" for a, b, c in rows))


def make_repo(tmp_path, *rows):
    repo = tmp_path / "r"
    repo.mkdir()
    run(repo, "init", "-q", "-b", "master")
    run(repo, "config", "user.email", "t@example.invalid")
    run(repo, "config", "user.name", "t")
    write(repo, "config/symbols.us.main.txt", "Boot_start = 0x800133D8; // type:func\n")
    write(repo, FILE, "void f(void) {\n    func_80031734();\n}\n")
    write(repo, "src/main/game_80031618.c", "INCLUDE_ASM(\"x\", func_80031734);\nint g = 1;\n")
    write(repo, "src/pc/functest/func_80031734.c",
          "/* test of func_80031734 */\n" + "".join(f"static int case{i} = {i};\n" for i in range(12))
          + "void t(void) { func_80031734(); }\n")
    claims(repo, *rows)
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "base")
    run(repo, "checkout", "-q", "-b", "swfix")
    return repo, run(repo, "rev-parse", "HEAD")


def rename(repo, old="func_80031734", new="Pool_take_object", move_test=False, msg="[sym] rename"):
    sym = repo / "config/symbols.us.main.txt"
    if old.startswith("func_"):
        sym.write_text(sym.read_text() + f"{new} = 0x80031734; // type:func\n")
    else:
        sym.write_text(sym.read_text().replace(f"{old} = 0x80031734;", f"{new} = 0x80031734;"))
    for path in (FILE, "src/main/game_80031618.c", "src/pc/functest/func_80031734.c"):
        p = repo / path
        if p.exists():
            p.write_text(p.read_text().replace(old, new))
    if move_test:
        run(repo, "mv", "src/pc/functest/func_80031734.c", f"src/pc/functest/{new}.c")
    run(repo, "commit", "-q", "-am", msg)
    return run(repo, "rev-parse", "HEAD")


SERVBOT_SOURCE = re.compile(r"Servbot: (?:live|SNAPSHOT, not live) \((?:[^()]|\([^()]*\))*\)")


def same_verdicts(text):
    """TEXT with the heading's Servbot-source clause (m7-evidsnap1: live or the snapshot's files and capture time) made generic,
    so a snapshot run can be compared with a live run of the same moment."""
    return SERVBOT_SOURCE.sub("Servbot: <source>", text)


def check(repo, base, capsys, *extra):
    code = namepreflight.main([f"{base}..HEAD", "--repo", str(repo), "--lane", "swfix", *extra])
    out = capsys.readouterr().out
    return code, out, [ln for ln in out.splitlines() if ln.startswith("| `")]


def rows_for(table, path):
    return [ln for ln in table if ln.startswith(f"| `{path}`")]


def test_rename_into_a_file_claimed_in_progress(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("farmhits (lane1)", "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor", "in progress"))
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 1
    (row,) = rows_for(table, FILE)
    assert "func_80031734 -> Pool_take_object" in row
    assert "docs/claims.md:5 at" in row and "(in progress)" in row
    assert "farmhits (lane1) / m7-stgsingle1 r1" in row and row.endswith("| UNRELEASED |")
    assert out.splitlines()[-1].startswith("namepreflight: UNRELEASED 1 claim row(s)")
    assert out.splitlines()[-2].startswith("To clear an UNRELEASED row: ")      # m7-reportfill1: what to change, above the last line
    # Item 3: the symbols file that records the rename is in the inventory and the claim lookup, beside the caller.
    (sym,) = rows_for(table, "config/symbols.us.main.txt")
    assert "func_80031734 -> Pool_take_object" in sym and sym.endswith("| none |  | unclaimed |")
    (caller,) = rows_for(table, "src/main/game_80031618.c")
    assert "func_80031734 -> Pool_take_object" in caller


def test_a_symbols_only_rename_reports_its_rename(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("lane3", "m7-cfg1 r1: `config/symbols.us.main.txt` names", "in progress"))
    sym = repo / "config/symbols.us.main.txt"
    sym.write_text(sym.read_text().replace("Boot_start", "Boot_main"))
    run(repo, "commit", "-q", "-am", "[sym] config only")
    c = run(repo, "rev-parse", "HEAD")
    code, out, table = check(repo, base, capsys)
    assert code == 1, out  # fix2 item 2: an exact symbols-file path in a scope is a claim on that file
    assert table == [f"| `config/symbols.us.main.txt` | Boot_start -> Boot_main ({c[:10]}) | docs/claims.md:5 at"
                     f" {c[:10]}^ (in progress) | lane3 / m7-cfg1 r1 | UNRELEASED |"]
    assert out.splitlines()[-1].startswith("namepreflight: UNRELEASED 1 claim row(s)")


def test_a_closed_parent_row_does_not_hide_an_open_master_row(tmp_path, capsys):
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, base = make_repo(tmp_path, ("farmhits", scope, "done: 3 named"))
    # master gains a different row with the same lane and scope, still open
    run(repo, "checkout", "-q", "master")
    claims(repo, ("farmhits", scope, "done: 3 named"), ("farmhits", scope, "in progress: round 2"))
    run(repo, "commit", "-q", "-am", "[docs] stgsingle1 round 2")
    run(repo, "checkout", "-q", "swfix")
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 1, out  # fix3 item 1: rows are keyed by identity, so the closed parent row masks nothing
    rows = rows_for(table, FILE)
    assert len(rows) == 2, rows
    assert any("docs/claims.md:5 at" in r and "(done)" in r and "| released" in r for r in rows)
    (open_row,) = [r for r in rows if "on master (open)" in r]
    assert "docs/claims.md:6 on master (open)" in open_row and open_row.endswith("| UNRELEASED |")
    assert out.splitlines()[-1].startswith("namepreflight: UNRELEASED 1 claim row(s)")


def test_a_longer_symbols_path_is_not_a_claim_on_the_symbols_file(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("lane3", "m7-cfg1 r1: `config/symbols.us.main.txt.bak` and x/config/symbols.us.main.txt", "in progress"))
    sym = repo / "config/symbols.us.main.txt"
    sym.write_text(sym.read_text().replace("Boot_start", "Boot_main"))
    run(repo, "commit", "-q", "-am", "[sym] config only")
    code, out, table = check(repo, base, capsys)
    assert code == 0, out  # fix3 item 2: only the exact path token names the symbols file
    (row,) = rows_for(table, "config/symbols.us.main.txt")
    assert row.endswith("| none |  | unclaimed |")
    assert namepreflight.row_patterns("see config/symbols.us.main.txt.") == {("path", "config/symbols.us.main.txt")}


@pytest.mark.parametrize("scope", ["config/symbols.us.main..txt", "config/symbols.us..main.txt", "config/symbols.us.main.txt..bak",
                                   "config/symbols.us.main.txt~", "config/symbols.us.main.txt.~1~", "config/symbols.us.main.txt+x"])
def test_a_doubled_dot_or_another_suffix_names_no_symbols_file(scope):
    # m7-checkhard5 #3: only the exact path, dot-separated non-empty parts and no suffix, names a symbols file
    assert namepreflight.row_patterns(f"m7-cfg1 r1: `{scope}` names") == set()
    assert namepreflight.row_patterns(scope + " names") == set()


def test_the_exact_symbols_path_still_names_its_file():
    for scope in ("see config/symbols.us.main.txt.", "`config/symbols.us.ovl.st05.txt`, done", "(config/symbols.us.main.txt)"):
        (pat,) = namepreflight.row_patterns(scope)
        assert pat[0] == "path" and pat[1].startswith("config/symbols.us."), scope


@pytest.mark.parametrize("path", ["config/symbols.us.main.txt", "src/main/game.c"])
@pytest.mark.parametrize("suffix", [".bak", "~", "+x", "/child"])
def test_chkharden1_suffixed_inline_path_is_no_exact_claim(path, suffix):
    pats = namepreflight.row_patterns(f"m7-test r1: `{path}`{suffix}")
    assert ("path", path) not in pats
    assert namepreflight.covers(pats, path)


@pytest.mark.parametrize("span,directory", [("src/pc/functest/", "src/pc/functest/"),
                                             ("src/ovl/st08/**", "src/ovl/st08/")])
def test_chkharden1fix_inline_directory_and_glob_keep_coverage(span, directory):
    assert ("dir", directory) in namepreflight.row_patterns(f"m7-test r1: `{span}` fixtures")


def test_chkharden1fix_suffix_does_not_swallow_adjacent_inline_file():
    pats = namepreflight.row_patterns("st08 `src/pc/functest/functest.h`/`main.c`")
    assert ("path", "src/pc/functest/functest.h") not in pats
    assert namepreflight.covers(pats, "src/pc/functest/functest.h")
    assert namepreflight.covers(pats, "src/ovl/st08/main.c")


def test_chkharden1fix_ambiguous_path_keeps_unit_context_for_following_file():
    pats = namepreflight.row_patterns("st0c `src/pc/functest/main.c`/`functest.h`")
    assert ("any", "functest.h") in pats
    assert namepreflight.covers(pats, "src/pc/functest/main.c")


def test_chkharden1fix_suffixed_exclusion_stays_excluded():
    assert not namepreflight.covers(namepreflight.row_patterns("except `src/main/game.c`.bak"), "src/main/game.c")


@pytest.mark.parametrize("path", ["config/symbols.us.main.txt", "src/main/game.c"])
@pytest.mark.parametrize("punctuation", [".", ", done", ")", ""])
def test_chkharden1_exact_inline_path_keeps_sentence_punctuation(path, punctuation):
    assert ("path", path) in namepreflight.row_patterns(f"`{path}`{punctuation}")


def test_a_claim_in_review_counts_too(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("lane4", "m7-bytepair3 r1: st05 `text_80110D38.c` pairs", "in review: 2 FAKEMATCH"))
    rename(repo)
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    (row,) = rows_for(table, FILE)
    assert "(in review)" in row and row.endswith("| UNRELEASED |")


def test_a_claim_closed_on_master_after_the_rename_stays_unreleased(tmp_path, capsys):
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, base = make_repo(tmp_path, ("farmhits", scope, "in progress"))
    c = rename(repo)
    # master closes the row afterwards: a lane commit merged into master
    run(repo, "checkout", "-q", "-b", "farmhits", base)
    claims(repo, ("farmhits", scope, "done: 3 named"))
    run(repo, "commit", "-q", "-am", "[docs] stgsingle1 done")
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge farmhits at x: farmhits stgsingle1", "farmhits")
    merge = run(repo, "rev-parse", "HEAD")
    run(repo, "checkout", "-q", "swfix")
    code, out, table = check(repo, base, capsys)
    assert code == 1, out  # item 1: only the row closed at or before the rename's parent releases it
    (row,) = rows_for(table, FILE)
    assert row.endswith(f"| UNRELEASED (closed on master later at {merge[:10]}) |")
    assert f"({c[:10]})" in row
    assert out.splitlines()[-1].startswith("namepreflight: UNRELEASED 1 claim row(s)")


def test_a_claim_closed_before_the_rename_is_released(tmp_path, capsys):
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, base = make_repo(tmp_path, ("farmhits", scope, "in progress"))
    run(repo, "checkout", "-q", "-b", "farmhits", base)
    claims(repo, ("farmhits", scope, "done: 3 named"))
    run(repo, "commit", "-q", "-am", "[docs] stgsingle1 done")
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge farmhits at x: farmhits stgsingle1", "farmhits")
    merge = run(repo, "rev-parse", "HEAD")
    run(repo, "checkout", "-q", "swfix")
    run(repo, "merge", "-q", "--no-edit", "master")
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    (row,) = rows_for(table, FILE)
    assert "(done)" in row and row.endswith(f"| released at {merge[:10]} (done) |")


def test_a_task_merge_is_not_a_release(tmp_path, capsys):
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, base = make_repo(tmp_path, ("farmhits", scope, "in progress"))
    run(repo, "checkout", "-q", "-b", "farmhits", base)
    write(repo, "docs/x.md", "work\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "[docs] work")
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge farmhits at y: farmhits stgsingle1 + fix", "farmhits")
    merge = run(repo, "rev-parse", "HEAD")
    run(repo, "checkout", "-q", "swfix")
    run(repo, "merge", "-q", "--no-edit", "master")
    rename(repo)
    code, out, table = check(repo, base, capsys)
    # Item 1: the merge naming the task precedes the rename, but the row still says in progress at the parent.
    assert code == 1, out
    (row,) = rows_for(table, FILE)
    assert row.endswith("| UNRELEASED |") and merge[:10] not in row
    code, _out, table2 = check(repo, base, capsys, "--table-only")  # accepted, no effect
    assert code == 1 and table2 == table


def test_a_closed_row_is_listed(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("decomp", "m7-old1 r1: `src/ovl/st05/text_80110D38.c`", "done: merged"))
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    (row,) = rows_for(table, FILE)  # item 2: every covering parent row, whatever its state
    assert "(done)" in row and "decomp / m7-old1 r1" in row
    assert row.endswith(f"| released at {run(repo, 'rev-list', '--max-parents=0', 'HEAD')[:10]} (done) |")
    assert "more row(s)" not in out


def test_a_done_row_does_not_hide_an_open_row_of_the_same_lane_and_scope(tmp_path, capsys):
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, base = make_repo(tmp_path, ("farmhits", scope, "done: 3 named"), ("farmhits", scope, "in progress"))
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 1, out  # fix2 item 1: every covering parent row, each with its own disposition
    rows = rows_for(table, FILE)
    assert len(rows) == 2
    assert "docs/claims.md:5 at" in rows[0] and "(done)" in rows[0] and "| released at " in rows[0]
    assert "docs/claims.md:6 at" in rows[1] and "(in progress)" in rows[1] and rows[1].endswith("| UNRELEASED |")
    assert out.splitlines()[-1].startswith("namepreflight: UNRELEASED 1 claim row(s)")


def test_an_unclaimed_file_and_an_exclusion(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("lane3", "m7-x1 r1: st05 text files, not text_80110D38.c", "in progress"))
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    (row,) = rows_for(table, FILE)
    assert row.endswith("| none |  | unclaimed |")


def test_a_renamed_path_pairs_to_its_base_blob(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("decomp", "m7-mainr1 r1: `src/pc/functest/func_80031734.c` test", "in progress"))
    rename(repo, move_test=True)
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    (row,) = rows_for(table, "src/pc/functest/Pool_take_object.c")
    assert "(from `src/pc/functest/func_80031734.c`)" in row and row.endswith("| UNRELEASED |")


def test_a_range_with_no_renames(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("farmhits", "m7-a1 r1: st05/text_80110D38.c", "in progress"))
    (repo / "src/main/game_80031618.c").write_text("INCLUDE_ASM(\"x\", func_80031734);\nint g = 2;\n")
    run(repo, "commit", "-q", "-am", "[main] no rename")
    code, out, table = check(repo, base, capsys)
    assert code == 0 and table == []
    assert "No renames in the range." in out
    assert out.splitlines()[-1] == "namepreflight: OK (0 rename(s) in 0 file(s))"


def test_a_reverted_rename_still_fails(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("farmhits", "m7-a1 r1: st05/text_80110D38.c", "in progress"))
    c = rename(repo)
    run(repo, "revert", "--no-edit", c)
    r = run(repo, "rev-parse", "HEAD")
    code, out, table = check(repo, base, capsys)
    assert code == 1, out  # item 2: a reversal is an annotation, the rows still count
    rows = rows_for(table, FILE)
    assert any(row.endswith(f"| UNRELEASED, reverted in {r[:10]} |") for row in rows)
    assert any(row.endswith(f"| UNRELEASED, reverts {c[:10]} |") for row in rows)
    assert out.splitlines()[-1] == "namepreflight: UNRELEASED 2 claim row(s) over renamed files (4 file(s); 2 of them reverted)"


def test_another_lanes_open_claim_on_master(tmp_path, capsys):
    repo, base = make_repo(tmp_path)
    rename(repo)
    run(repo, "checkout", "-q", "master")
    claims(repo, ("lane6", "m7-st05b r1: st05 `text_80110D38.c` and `text.c`", "in progress"))
    run(repo, "commit", "-q", "-am", "[docs] claims: lane6")
    run(repo, "checkout", "-q", "swfix")
    code, _out, table = check(repo, base, capsys)
    assert code == 1
    (row,) = rows_for(table, FILE)
    assert "docs/claims.md:5 on master (open)" in row and "lane6 / m7-st05b r1" in row


def test_own_lane_rows_and_inherited_merges(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("swfix", "m7-fnname3 r1: st05/text_80110D38.c", "in progress"))
    run(repo, "checkout", "-q", "master")
    p = repo / "src/main/game_80031618.c"
    p.write_text(p.read_text() + "extern void func_80031734(void);\n")
    run(repo, "commit", "-q", "-am", "[sym] other lane")
    run(repo, "checkout", "-q", "-b", "other")
    rename(repo, msg="[sym] other lane rename")
    run(repo, "checkout", "-q", "swfix")
    run(repo, "merge", "-q", "--no-ff", "--no-edit", "other")
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    assert table == []  # the merge's renames are not the lane's own
    assert "Inherited (renames brought in by merges" in out and "inherited" in out.splitlines()[-3]
    rename(repo, old="Pool_take_object", new="Pool_take_classE0_object", msg="[sym] own rename")
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    (row,) = rows_for(table, FILE)  # the lane's own open row is listed, annotated, not counted
    assert "swfix / m7-fnname3 r1" in row and row.endswith("| own lane |")
    (sym,) = rows_for(table, "config/symbols.us.main.txt")
    assert "Pool_take_object -> Pool_take_classE0_object" in sym


def test_skipped_files_list_their_open_claims(tmp_path, capsys):
    repo, base = make_repo(tmp_path, ("farmhits", "m7-a1 r1: st05/text_80110D38.c", "in progress"))
    report = tmp_path / "report.md"
    report.write_text("Renamed: `src/main/game_80031618.c` (func_80031734).\n"
                      "Deferred: st05 `text_80110D38.c` (farmhits).\n"
                      "Tested `src/pc/functest/func_80031734.c` too.\n")
    code, out, _table = check(repo, base, capsys, "--skipped", str(report))
    assert code == 0
    skipped = out.split("Skipped files (from the report's deferrals):")[1].strip().split("\n\n")[0].splitlines()
    assert skipped == [f"- `{FILE}`: farmhits / m7-a1 r1 (docs/claims.md:5)"]  # item 4: only the deferred path


def test_skipped_files_from_a_deferral_section(tmp_path, capsys):
    repo, base = make_repo(tmp_path)
    report = tmp_path / "report.md"
    report.write_text("## Renames\n\n- `src/ovl/st05/text_80110D38.c`\n\n## Deferrals\n\n"
                      "- `src/main/game_80031618.c`: claimed\n\n## Checks\n\n- `src/pc/functest/func_80031734.c`\n")
    code, out, _table = check(repo, base, capsys, "--skipped", str(report))
    assert code == 0
    skipped = out.split("Skipped files (from the report's deferrals):")[1].strip().split("\n\n")[0].splitlines()
    assert skipped == ["- `src/main/game_80031618.c`: no open claim on master"]


def test_a_checks_line_starting_skipped_is_not_a_deferral(tmp_path, capsys):
    repo, base = make_repo(tmp_path)
    report = tmp_path / "report.md"
    report.write_text("## Checks\n\n- Skipped running tests for `src/ovl/st05/text_80110D38.c` (tooling only)\n"
                      "Skipped `src/pc/functest/func_80031734.c` as well\n\n## Notes\n\n"
                      "| Skipped | `src/main/game_80031618.c` |\n")
    code, out, _table = check(repo, base, capsys, "--skipped", str(report))
    assert code == 0
    skipped = out.split("Skipped files (from the report's deferrals):")[1].strip().split("\n\n")[0].splitlines()
    assert skipped == ["- `src/main/game_80031618.c`: no open claim on master"]  # fix2 item 3: only the labelled row
    assert namepreflight.deferral_lines("**Skipped:** `a.c`\n- Deferred: b.c\n| **Deferral** | c.c |\nSkipped x.c\n") == [
        "**Skipped:** `a.c`", "- Deferred: b.c", "| **Deferral** | c.c |"]


def test_bad_range_is_a_usage_error(tmp_path, capsys):
    repo, _base = make_repo(tmp_path)
    assert namepreflight.main(["HEAD", "--repo", str(repo)]) == 2
    assert namepreflight.main(["nosuch..HEAD", "--repo", str(repo)]) == 2
    assert capsys.readouterr().out.splitlines()[-1].startswith("namepreflight: error:")


# --- m7-claimsarch1: docs/claims.md keeps the live rows; the archive is read only for master's later closing ------------------------
AHEAD = "# Claims archive\n\n| lane | scope | state |\n|---|---|---|\n"


def test_a_claim_archived_on_master_after_the_rename_stays_unreleased(tmp_path, capsys):
    """The row was open at the rename; master later released it and the sweep moved it to the archive: still UNRELEASED (only the
    table at the parent releases), and the note says where master's closed copy now is."""
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, base = make_repo(tmp_path, ("lane6", "m7-other r1: docs", "released"), ("farmhits", scope, "in progress"))
    rename(repo)
    run(repo, "checkout", "-q", "-b", "farmhits", base)
    claims(repo)
    write(repo, "docs/claims-archive.md", AHEAD + "| lane6 | m7-other r1: docs | released |\n"
          f"| farmhits | {scope} | released: 3 named |\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "[docs] stgsingle1 released; sweep")
    run(repo, "checkout", "-q", "master")
    run(repo, "merge", "-q", "--no-ff", "-m", "Merge farmhits at x: farmhits stgsingle1", "farmhits")
    run(repo, "checkout", "-q", "swfix")
    code, out, table = check(repo, base, capsys)
    assert code == 1, out
    (row,) = rows_for(table, FILE)
    assert row.endswith("| UNRELEASED (closed on master later, archived (docs/claims-archive.md:6)) |"), row


def test_rows_the_sweep_moved_before_the_rename_are_not_listed(tmp_path, capsys):
    """A released row master swept into the archive before the lane's Step 0 merge is history: the rename's parent holds only the
    live table, so the file is unclaimed and the archived row is not listed (the 984-row pastes of m7-mainname37)."""
    scope = "m7-stgsingle1 r1: st05/text_80110D38.c 80111898 actor"
    repo, _ = make_repo(tmp_path, ("farmhits", scope, "released: 3 named"))
    run(repo, "checkout", "-q", "master")
    claims(repo)
    write(repo, "docs/claims-archive.md", AHEAD + f"| farmhits | {scope} | released: 3 named |\n")
    run(repo, "add", "-A")
    run(repo, "commit", "-q", "-m", "[docs] claims: sweep")
    run(repo, "checkout", "-q", "swfix")
    run(repo, "merge", "-q", "--no-edit", "master")
    base = run(repo, "rev-parse", "HEAD")
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 0, out
    (row,) = rows_for(table, FILE)
    assert row.endswith("| none |  | unclaimed |") and "m7-stgsingle1" not in out


def test_a_rename_into_another_lanes_live_claim_is_refused(tmp_path, capsys):
    """m7-toolcarry5 r1 (carried row 223): a `LIVE` row (as lanes write them) is an open claim, so the rename is UNRELEASED."""
    repo, base = make_repo(tmp_path, ("lane4", "m7-censustool1 r1: st05 `text_80110D38.c` census", "LIVE: in progress"))
    rename(repo)
    code, out, table = check(repo, base, capsys)
    assert code == 1, out
    (row,) = rows_for(table, FILE)
    assert "lane4 / m7-censustool1 r1" in row and row.endswith("| UNRELEASED |")


@pytest.mark.parametrize("mode", ["--evidence", "--manifest"])
def test_servbot_snapshot_avoids_live_reads(tmp_path, capsys, monkeypatch, mode):
    import json
    repo, base = make_repo(tmp_path, ("farmhits", f"m7-stgsingle1 r1: {FILE}", "LIVE"))
    rename(repo)
    snapshot = tmp_path / "tasks.json"
    snapshot.write_text(json.dumps([{"id": "mml-m7-stgsingle1-r1", "state": "running"}]))

    def forbidden():
        pytest.fail("snapshot mode consulted live Servbot")

    monkeypatch.setattr(namepreflight, "servbot_tasks", forbidden)
    monkeypatch.setattr(namepreflight, "servbot_tips", forbidden)
    code, out, _ = check(repo, base, capsys, mode, "--servbot-state", str(snapshot))
    assert code in (0, 1), out
    if mode == "--evidence":
        assert "running" in out and "unknown = LIVE" not in out, out
    else:
        # The manifest displays the ruling, rather than the raw task state.
        assert "farmhits / mml-m7-stgsingle1-r1 | LIVE |" in out, out


@pytest.mark.parametrize("payload", ["{}", "null", "[{}]", "not json"])
def test_servbot_snapshot_invalid_is_conservative(tmp_path, monkeypatch, payload):
    from types import SimpleNamespace
    snapshot = tmp_path / "tasks.json"
    snapshot.write_text(payload)
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: pytest.fail("live tips read"))
    tasks, err, tips, terr = namepreflight.claim_state(SimpleNamespace(servbot_state=str(snapshot)))
    assert not tasks and err and not tips and terr


def test_servbot_snapshot_missing_and_tasks_only(tmp_path, monkeypatch):
    from types import SimpleNamespace
    snapshot = tmp_path / "tasks.json"
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: pytest.fail("live tips read"))
    args = SimpleNamespace(servbot_state=str(snapshot))
    assert namepreflight.claim_state(args)[1]
    snapshot.write_text("[]")
    tasks, err, tips, terr = namepreflight.claim_state(args)
    assert tasks == [] and err is None and tips == []
    assert "no merged tips" in terr


def _merged_tip_scenario(tmp_path):
    """A claim row whose task's last review asked for changes, and a merged tip that holds the task (ruling 23: the tip
    can make it historical): live reads and a staged snapshot must give the same verdicts (m7-retrotool21)."""
    repo, base = make_repo(tmp_path, ("farmhits", f"m7-stgsingle1 r1: {FILE}", "LIVE"))
    rename(repo)
    master = run(repo, "rev-parse", "master")
    tasks = [{"id": "mml-m7-stgsingle1-r1", "state": "done", "lane": "farmhits", "created": 1.0e9, "started": 1.0e9},
             {"id": "mml-m7-stgsingle1-r1-review", "of": "mml-m7-stgsingle1-r1", "state": "done", "created": 1.1e9,
              "note": f"Reviewed {base[:10]}..{master[:10]}\nVERDICT: CHANGES REQUESTED\n"}]
    tips = [{"id": "farmhits-tip1", "state": "merged", "tasks": ["mml-m7-stgsingle1-r1"], "rev": master}]
    return repo, base, tasks, tips


@pytest.mark.parametrize("with_tips", [True, False])
def test_servbot_snapshot_object_matches_a_live_read(tmp_path, capsys, monkeypatch, with_tips):
    import json
    repo, base, tasks, tips = _merged_tip_scenario(tmp_path)
    tips = tips if with_tips else []
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: tasks)
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: tips)
    live = check(repo, base, capsys, "--evidence")
    snapshot = tmp_path / "state.json"
    snapshot.write_text(json.dumps({"tasks": tasks, "tips": tips}))
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: pytest.fail("live tips read"))
    staged = check(repo, base, capsys, "--evidence", "--servbot-state", str(snapshot))
    assert (staged[0], same_verdicts(staged[1]), staged[2]) == (live[0], same_verdicts(live[1]), live[2]), (live, staged)
    assert "no merged tips" not in staged[1] and "cannot be read" not in staged[1]


@pytest.mark.parametrize("payload", ['{"tasks": []}', '{"tips": []}', '{"tasks": [], "tips": [1]}',
                                     '{"tasks": {}, "tips": []}'])
def test_servbot_snapshot_object_invalid_is_conservative(tmp_path, monkeypatch, payload):
    from types import SimpleNamespace
    snapshot = tmp_path / "state.json"
    snapshot.write_text(payload)
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    monkeypatch.setattr(namepreflight, "servbot_tips", lambda: pytest.fail("live tips read"))
    tasks, err, tips, terr = namepreflight.claim_state(SimpleNamespace(servbot_state=str(snapshot)))
    assert not tasks and err and not tips and terr


def test_servbot_snapshot_object_proves_tips(tmp_path, monkeypatch):
    import json
    from types import SimpleNamespace
    snapshot = tmp_path / "state.json"
    snapshot.write_text(json.dumps({"tasks": [{"id": "a", "state": "done"}], "tips": [{"id": "t", "state": "merged"}]}))
    monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: pytest.fail("live tasks read"))
    tasks, err, tips, terr = namepreflight.claim_state(SimpleNamespace(servbot_state=str(snapshot)))
    assert tasks == [{"id": "a", "state": "done"}] and err is None and tips == [{"id": "t", "state": "merged"}] and terr is None


@pytest.mark.parametrize("mode", ["gname5", "reuse", "reason", "wrong-row", "different-slot", "asm", "different-code",
                                  "mixed", "mixed-match"])
def test_family_data_stems(tmp_path, capsys, mode):
    """Synthetic installers. The six names and slot order reproduce gname5."""
    repo, base = make_repo(tmp_path)
    stems = ["pool_20_handler_rows", "pool_40_handler_rows", "pool_60_handlers",
             "effect_kind_handlers", "pool_C0_handlers", "pool_E0_handlers"]
    units = ("st02", "st0a", "st0c", "st13") if mode.startswith("mixed") else ("st02", "st0a", "st0c")
    for unit in units:
        target = unit == "st02"
        names = [unit.capitalize() + "_" + stem for stem in stems]
        if mode.startswith("mixed") and unit in ("st0c", "st13"):
            role = "shop" if unit == "st0c" else "title"
            names = [f"{unit.capitalize()}_{role}_{stem}" for stem in stems]
        if target and mode not in ("reuse", "mixed-match"):
            names = [f"St02_scratchpad{88 + 4*i:02X}_data" for i in range(6)]
        func = "Other" if mode == "asm" and not target else "Install"
        write(repo, f"config/symbols.us.ovl.{unit}.txt",
              "".join(f"{name} = 0x{0x801067A4 + 4*i:X};\n" for i, name in enumerate(names)))
        start = 0 if target or mode != "different-slot" else 1
        write(repo, f"src/ovl/{unit}/text.c", f"void {func}(void) {{\n" +
              "".join(f"    slots[{start+i}] = {name};\n" for i, name in enumerate(names)) + "}\n")
        if mode in ("asm", "different-code"):
            # Invented MIPS instruction pairs with different relocation values.
            lines = []
            for i, name in enumerate(names):
                words = [(0x3C020000 + int(unit[2:], 16), f"lui $v0, %hi({name})"),
                         (0x24420000 + i, f"addiu $v0, $v0, %lo({name})")]
                if mode == "different-code" and not target:
                    words.append((0, "nop"))
                for word, op in words:
                    offset = 4 * len(lines)
                    lines.append(f"/* {offset:X} {0x80100000+offset:X} {word.to_bytes(4, 'little').hex()} */ {op}\n")
            write(repo, f"expected/split/{unit}/asm/text.s",
                  f"nonmatching {func}, 0x{4*len(lines):X}\nglabel {func}\n" + "".join(lines) + f"endlabel {func}\n")
    if mode in ("reason", "wrong-row"):
        addr = 0x801067A4 if mode == "reason" else 0x80100000
        write(repo, "docs/naming/st02.md", "".join(
            f"| `st02 0x{addr+4*i:X}` | `St02_scratchpad{88+4*i:02X}_data` | data | "
            "Family exception: this stage stores offsets instead of pointers. |\n" for i in range(6)))
    run(repo, "add", "config", "src", "docs")
    run(repo, "commit", "-qm", "[sym] name data")
    code, out, _ = check(repo, base, capsys, "--master", "master")
    findings = [line for line in out.splitlines() if line.startswith("namepreflight: [F1]")]
    if mode in ("gname5", "wrong-row", "asm"):
        assert len(findings) == 6, out
        for i, stem in enumerate(stems):
            assert any(f"St02_scratchpad{88+4*i:02X}_data" in line and f"St0c_{stem}" in line
                       and f"St0a_{stem}" in line for line in findings)
        assert code == 1
    else:
        assert not findings and code == 0, out
