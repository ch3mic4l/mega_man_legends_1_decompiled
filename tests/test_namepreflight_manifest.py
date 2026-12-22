"""tools/namepreflight.py --manifest (m7-retrotool1): the rename manifest, claim timing, BASE eligibility and competing claims,
each with a passing and a failing control, on throwaway repositories (no game data)."""
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import namepreflight  # noqa: E402

HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"
CALLER = "src/ovl/st05/talk_npcs.c"
DEF = "src/main/pool_bearing.c"
SYM = "config/symbols.us.main.txt"
FIX_OLD = "src/pc/functest/func_80031734.c"
CLEAN = "void func_80031734(void) {\n    D_800B0000 = 1;\n}\n"
PADDED = "void func_80031734(void) {\n    s32 pad[2];\n    D_800B0000 = 1;\n}\n"


def git(repo, *args):
    return subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True, text=True).stdout.strip()


def write(repo, path, text):
    p = repo / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


def claims(repo, *rows):
    write(repo, "docs/claims.md", HEAD + "".join(f"| {a} | {b} | {c} |\n" for a, b, c in rows))


def commit(repo, msg):
    git(repo, "add", "-A")
    git(repo, "commit", "-q", "-m", msg)
    return git(repo, "rev-parse", "HEAD")


def make_repo(tmp_path, body=CLEAN, rows=(), caller=None):
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    write(repo, SYM, "Boot_start = 0x800133D8; // type:func\n")
    write(repo, CALLER, caller or "void f(void) {\n    func_80031734();\n}\n\nvoid g(void) {\n    return;\n}\n")
    write(repo, DEF, body)
    write(repo, FIX_OLD, "void functest_func_80031734(void) { func_80031734(); }\n")
    write(repo, "src/pc/functest/main.c", '    {"func_80031734", functest_func_80031734},\n')
    claims(repo, *rows)
    base = commit(repo, "base")
    git(repo, "checkout", "-q", "-b", "swfix")
    return repo, base


def rename(repo, move_test=False, msg="[sym] rename"):
    new = "Pool_take_object"
    sym = repo / SYM
    sym.write_text(sym.read_text() + f"{new} = 0x80031734; // type:func\n")
    for path in (CALLER, DEF, FIX_OLD, "src/pc/functest/main.c"):
        p = repo / path
        p.write_text(p.read_text().replace("func_80031734", new))
    if move_test:
        git(repo, "mv", FIX_OLD, f"src/pc/functest/{new}.c")
    return commit(repo, msg)


def own_claim(repo, scope, state="in progress (swfix)"):
    text = (repo / "docs/claims.md").read_text()
    (repo / "docs/claims.md").write_text(text + f"| swfix | {scope} | {state} |\n")
    return commit(repo, "[docs] claims: swfix")


ALL_FILES = f"m7-mine r1: `{CALLER}`, `{DEF}`, `{SYM}`, `{FIX_OLD}`, `src/pc/functest/main.c`"


def manifest(repo, base, *extra, monkeypatch=None, tasks=(), capsys=None):
    if monkeypatch is not None:
        monkeypatch.setattr(namepreflight, "servbot_tasks", lambda: list(tasks))
        monkeypatch.setattr(namepreflight, "servbot_tips", lambda: [])
    code = namepreflight.main([f"{base}..HEAD", "--manifest", "--repo", str(repo), "--lane", "swfix", *extra])
    return code, capsys.readouterr().out


# --- item 1: the manifest -------------------------------------------------------------------------------------------

def test_manifest_lists_address_names_callers_fixtures_and_registry(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES + ", `src/pc/functest/Pool_take_object.c`")
    rename(repo, move_test=True)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| main | 80031734 |"))
    assert "func_80031734 -> Pool_take_object" in row
    assert f"{CALLER}:f" in row and f"{CALLER}:g" not in row
    assert f"`{FIX_OLD}` -> `src/pc/functest/Pool_take_object.c`" in row
    assert "BASE src/pc/functest/main.c:1" in row and "TIP src/pc/functest/main.c:1" in row
    assert f"{DEF} / {DEF}" in row
    assert code == 0, out


def test_a_range_without_renames_has_an_empty_manifest(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "no rename in the range's own commits" in out
    assert out.strip().splitlines()[-1].startswith("namepreflight: manifest 0 rename(s)")
    assert code == 0


# --- item 2: claim timing ---------------------------------------------------------------------------------------------

def test_claim_before_the_first_edit_passes(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    claim = own_claim(repo, ALL_FILES + ", `src/pc/functest/Pool_take_object.c`")
    rename(repo, move_test=True)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[T1]" not in out and "[T3]" not in out
    assert f"- `{CALLER}`: first edit" in out and f"claim commit {claim[:10]}" in out
    assert code == 0, out


def test_edit_before_claim_is_t1_with_both_commits(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    edit = rename(repo)
    claim = own_claim(repo, ALL_FILES)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [T1]") and CALLER in l)
    assert f"first edited in {edit[:10]}" in line and f"claim commit {claim[:10]} (after the edit)" in line
    assert code == 1


def test_a_claim_released_before_a_later_edit_is_t2(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    text = (repo / "docs/claims.md").read_text().replace("in progress (swfix)", "done")
    (repo / "docs/claims.md").write_text(text)
    commit(repo, "[docs] claims: release")
    p = repo / CALLER
    p.write_text(p.read_text().replace("Pool_take_object();", "Pool_take_object(); /* again */"))
    late = commit(repo, "[sym] late edit")
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert any(l.startswith("namepreflight: [T2]") and f"edited in {late[:10]}" in l for l in out.splitlines()), out
    assert code == 1


def test_a_renamed_fixture_path_missing_from_the_claim_is_t3(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)  # the old fixture path only
    edit = rename(repo, move_test=True)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [T3]"))
    assert "src/pc/functest/Pool_take_object.c" in line and edit[:10] in line and f"from `{FIX_OLD}`" in line
    assert code == 1


def test_a_section_claim_must_list_the_renamed_address(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    scope = f"m7-mine r1: `{CALLER}`, `{SYM}`, `{FIX_OLD}`, `src/pc/functest/main.c`; main `{DEF}` 80099990"
    own_claim(repo, scope)
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert any(l.startswith("namepreflight: [T4]") and "80031734" in l for l in out.splitlines()), out
    assert code == 1


def test_a_section_claim_listing_the_address_passes(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    scope = f"m7-mine r1: `{CALLER}`, `{SYM}`, `{FIX_OLD}`, `src/pc/functest/main.c`; main `{DEF}` 80099990 80031734"
    own_claim(repo, scope)
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[T4]" not in out and code == 0, out


def test_timing_all_times_every_edited_file(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    write(repo, "docs/notes.md", "x\n")
    commit(repo, "[docs] notes")
    code, out = manifest(repo, base, "--timing", "all", monkeypatch=monkeypatch, capsys=capsys)
    assert any(l.startswith("namepreflight: [T1]") and "docs/notes.md" in l for l in out.splitlines()), out
    code2, out2 = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "docs/notes.md" not in out2 and code2 == 0


# --- item 3: BASE eligibility -------------------------------------------------------------------------------------------

def test_a_clean_base_body_is_eligible(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
    assert row.endswith("| same | yes |"), row
    assert "[B1]" not in out and code == 0


def test_a_base_lint_finding_cleaned_after_the_rename_stays_ineligible(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path, body=PADDED)
    own_claim(repo, ALL_FILES)
    rename(repo)
    p = repo / DEF
    p.write_text(p.read_text().replace("    s32 pad[2];\n", ""))
    clean = commit(repo, "[sym] cleanup: drop the pad")
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
    cells = [c.strip() for c in row.strip("|").split("|")]
    assert "[D5]" in cells[1] and cells[4] == "clean", row  # BASE finding, tip clean: printed apart
    assert cells[7] == "edited" and cells[8] == "no (BASE finding)"
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [B1]"))
    assert "ineligible at BASE even if a later commit cleaned it" in line and clean[:10] in line
    assert code == 1


# --- item 4: competing claims from the claiming task's own range ----------------------------------------------------

def other_lane(repo, base, tmp_path):
    """lane3: an old commit changing f (before its task's BASE), its task's Step 0 master merge, then a commit changing g."""
    git(repo, "checkout", "-q", "-b", "lane3", base)
    p = repo / CALLER
    p.write_text(p.read_text().replace("func_80031734();", "func_80031734(); /* old work */"))
    old = commit(repo, "[st05] older work on f")
    git(repo, "checkout", "-q", "master")
    write(repo, "README", "m\n")
    commit(repo, "master moves")
    git(repo, "checkout", "-q", "lane3")
    git(repo, "merge", "-q", "--no-edit", "master")
    step0 = git(repo, "rev-parse", "HEAD")
    p.write_text(p.read_text().replace("    return;", "    return; /* new */"))
    tip = commit(repo, "[st05] the task's own work on g")
    git(repo, "checkout", "-q", "swfix")
    report = tmp_path / "other-report.md"
    report.write_text(f"Summary.\n\nReview range: `{step0}..{tip}`\n\nSTATUS: DONE\n")
    task = {"id": "mml-m7-other-r1", "state": "running", "lane": "lane3", "report": str(report), "started": "0"}
    return old, step0, tip, task


def competing_setup(tmp_path):
    repo, base = make_repo(tmp_path, rows=[("lane3", f"m7-other r1: `{CALLER}`", "in progress (lane3)")])
    old, step0, tip, task = other_lane(repo, base, tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    return repo, base, old, step0, tip, task


def test_competing_claim_from_its_own_range_changes_no_caller(tmp_path, monkeypatch, capsys):
    repo, base, old, step0, tip, task = competing_setup(tmp_path)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |"))
    assert f"{step0[:10]}..{tip[:10]}" in row and "| LIVE |" in row and row.endswith("| none | changes no manifest caller |")
    assert "[C1]" not in out and code == 0, out


def test_competing_claim_from_the_wrong_range_would_change_a_caller(tmp_path, monkeypatch, capsys):
    """The cross-branch merge base pulls the lane's older work in (stgapply27fix review P2 #1): given that range the caller f
    counts, so the result depends on the range, and the default is the task's own."""
    repo, base, old, step0, tip, task = competing_setup(tmp_path)
    code, out = manifest(repo, base, "--task-range", f"mml-m7-other-r1={base}..{tip}", monkeypatch=monkeypatch,
                         tasks=[task], capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [C1]"))
    assert "st05 f" in line and "LIVE" in line and "(--task-range)" in line
    assert code == 1


def test_a_historical_competing_claim_is_printed_not_counted(tmp_path, monkeypatch, capsys):
    repo, base, old, step0, tip, task = competing_setup(tmp_path)
    task = dict(task, state="done")
    code, out = manifest(repo, base, "--task-range", f"mml-m7-other-r1={base}..{tip}", monkeypatch=monkeypatch,
                         tasks=[task], capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |"))
    assert "competing, historical (not counted)" in row and "[C1]" not in out and code == 0, out


# --- acknowledgements -------------------------------------------------------------------------------------------------

def test_an_ack_line_disposes_of_one_finding(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    edit = rename(repo)
    own_claim(repo, ALL_FILES)
    report = tmp_path / "report.md"
    acks = "".join(f"- namepreflight ack [T1] `{p}`: orchestrator disposition 2026-11-24 for this historical lapse\n"
                   for p in (CALLER, DEF, SYM, FIX_OLD, "src/pc/functest/main.c"))
    report.write_text(acks)
    code, out = manifest(repo, base, "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert out.count("namepreflight: ACKNOWLEDGED") == 5 and edit[:10] in out
    assert code == 0, out
    report.write_text(acks + "- namepreflight ack [T1] `nothing like this`: no finding has it\n- namepreflight ack [T1] x: y\n")
    code, out = manifest(repo, base, "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert "matches no finding" in out and "malformed ack line" in out and code == 1


def test_formlint_reads_a_supplied_texts_tier():
    import formlint
    text = ("void a(void) {\n}\n#ifdef NON_MATCHING\nvoid b(void) {\n}\n#else\nINCLUDE_ASM(\"x\", b);\n#endif\n"
            "INCLUDE_ASM(\"x\", c);\nvoid d(void) {\n    if (c()) {\n    }\n}\n")
    assert [formlint.text_tier(text, n) for n in ("a", "b", "c", "e")] == ["matching", "functional", "asm", None]


def test_only_limits_the_base_section(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path, body=PADDED)
    own_claim(repo, ALL_FILES)
    rename(repo)
    code, out = manifest(repo, base, "--only", "Some_other_name", monkeypatch=monkeypatch, capsys=capsys)
    assert "0 renamed function(s) (--only)" in out and "[B1]" not in out and code == 0, out


def test_a_release_row_added_after_the_edit_is_named_not_a_claim(tmp_path, monkeypatch, capsys):
    """d16sweep8: the game files appear only in the release row, written after the edits: T1 says so."""
    repo, base = make_repo(tmp_path)
    rename(repo)
    rel = own_claim(repo, ALL_FILES, state="done (swfix)")
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [T1]") and CALLER in l)
    assert f"named only by a closed own row at {rel[:10]} (after the edit: a release cannot claim)" in line
    assert code == 1


def test_body_status_tells_a_comment_cleanup_from_the_same_body():
    """stgapply39 family 377: a NEEDED note added after the rename is a cleanup formlint reads (status `comments`)."""
    lit = "{\n    x = 1;\n}"
    assert namepreflight.body_status(lit, lit, [], lit, lit) == "same"
    assert namepreflight.body_status(lit, lit, [], lit, "{\n    x = 1; /* NEEDED: reread */\n}") == "comments"
    assert namepreflight.body_status(lit, "{\n    x = 2;\n}", []) == "edited"
    assert namepreflight.body_status("{\n    a();\n}", "{\n    b();\n}", []) == "identifiers"


def competing_unnamed(tmp_path):
    repo, base = make_repo(tmp_path, rows=[("lane3", "m7-other r1: main naming pass and their callers' identifiers",
                                            "in progress (lane3)")])
    old, step0, tip, task = other_lane(repo, base, tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    return repo, base, tip, task


def test_competing_task_without_a_path_is_judged_from_its_own_range(tmp_path, monkeypatch, capsys):
    """mainname17 (stgapply27fix review): its row names no stage path; --competing judges its own range anyway."""
    repo, base, tip, task = competing_unnamed(tmp_path)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    assert not any(l.startswith(f"| `{CALLER}` |") for l in out.splitlines())  # path matching cannot see it
    code, out = manifest(repo, base, "--competing", "mml-m7-other-r1", monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |") and "mml-m7-other-r1" in l)
    assert "| LIVE |" in row and row.endswith("| none | changes no manifest caller |"), row
    assert "[C1]" not in out and code == 0, out


def test_competing_task_from_the_wrong_range_is_c1(tmp_path, monkeypatch, capsys):
    repo, base, tip, task = competing_unnamed(tmp_path)
    code, out = manifest(repo, base, "--competing", "mml-m7-other-r1", "--task-range", f"mml-m7-other-r1={base}..{tip}",
                         monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [C1]"))
    assert "(--competing)" in line and "st05 f" in line and code == 1


def test_a_row_naming_only_the_category_still_fails_with_a_hint(tmp_path, monkeypatch, capsys):
    """stgapply38: "functests" in the row is not the destination's path (T3 stands), but the finding names the word."""
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES + ", with their functests")
    rename(repo, move_test=True)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [T3]"))
    assert "names only the category (`functests`" in line and code == 1


# --- m7-retrotool1fix r1: the review's findings ----------------------------------------------------------------------

def lane3_work(repo, base, tmp_path, old, new, state="running", path=CALLER):
    """lane3's task m7-other r1: its Step 0 master merge, then one commit replacing OLD by NEW in PATH (CALLER); its report
    names that range."""
    git(repo, "checkout", "-q", "-b", "lane3", base)
    git(repo, "checkout", "-q", "master")
    write(repo, "README", "m\n")
    commit(repo, "master moves")
    git(repo, "checkout", "-q", "lane3")
    git(repo, "merge", "-q", "--no-edit", "master")
    step0 = git(repo, "rev-parse", "HEAD")
    p = repo / path
    assert old in p.read_text()
    p.write_text(p.read_text().replace(old, new))
    tip = commit(repo, "[st05] the task's own work")
    git(repo, "checkout", "-q", "swfix")
    report = tmp_path / "other-report.md"
    report.write_text(f"Summary.\n\nReview range: `{step0}..{tip}`\n\nSTATUS: DONE\n")
    return {"id": "mml-m7-other-r1", "state": state, "lane": "lane3", "report": str(report), "started": "0"}


TWO = ("void f(void) {\n    func_80031734();\n}\n\nvoid g(void) {\n    func_800317A0();\n}\n\n"
       "void k(void) {\n    return;\n}\n")
DEF2 = CLEAN + "\nvoid func_800317A0(void) {\n    D_800B0000 = 2;\n}\n"


def two_renames(repo):
    """A (func_80031734, called by f) renamed first, then B (func_800317A0, called by g) in its own commit."""
    rename(repo)
    sym = repo / SYM
    sym.write_text(sym.read_text() + "Pool_give_object = 0x800317A0; // type:func\n")
    for path in (CALLER, DEF):
        p = repo / path
        p.write_text(p.read_text().replace("func_800317A0", "Pool_give_object"))
    return commit(repo, "[sym] rename B")


def two_setup(tmp_path, scope, edit):
    repo, base = make_repo(tmp_path, body=DEF2, caller=TWO, rows=[("lane3", scope, "in progress (lane3)")])
    task = lane3_work(repo, base, tmp_path, *edit)
    own_claim(repo, ALL_FILES)
    two_renames(repo)
    return repo, base, task


def test_finding1_second_renames_caller_competes(tmp_path, monkeypatch, capsys):
    """Review P2 #1 failing control: the other task changes only g, B's caller; A (first) has only f there. The row's
    callers are the union over both renames, so it is C1 (before the fix: A printed 'changes no manifest caller' and B's
    pass skipped the row as seen)."""
    repo, base, task = two_setup(tmp_path, f"m7-other r1: `{CALLER}`", ("    func_800317A0();", "    func_800317A0(); /* x */"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |"))
    assert "st05 g" in row and row.endswith("| competing, LIVE (counted) |"), row
    assert sum(1 for l in out.splitlines() if l.startswith(f"| `{CALLER}` |")) == 1
    assert any(l.startswith("namepreflight: [C1]") and "st05 g" in l for l in out.splitlines()) and code == 1, out


def test_finding1_two_renames_other_function_does_not_compete(tmp_path, monkeypatch, capsys):
    """Review P2 #1 passing control: the other task changes k, no caller of either rename."""
    repo, base, task = two_setup(tmp_path, f"m7-other r1: `{CALLER}`", ("    return;", "    return; /* x */"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |"))
    assert row.endswith("| none | changes no manifest caller |"), row
    assert "[C1]" not in out and code == 0, out


def test_finding1_competing_option_aggregates_too(tmp_path, monkeypatch, capsys):
    """Review P2 #1 (line 2147): `--competing` with a row that names no path; g changed: C1; k changed: none."""
    scope = "m7-other r1: main naming pass and their callers' identifiers"
    repo, base, task = two_setup(tmp_path, scope, ("    func_800317A0();", "    func_800317A0(); /* x */"))
    code, out = manifest(repo, base, "--competing", "mml-m7-other-r1", monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    rows = [l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |")]
    assert len(rows) == 1 and "st05 g" in rows[0] and rows[0].endswith("| competing, LIVE (counted) |"), rows
    assert any(l.startswith("namepreflight: [C1]") and "(--competing)" in l and "st05 g" in l for l in out.splitlines())
    assert code == 1


def test_finding1_competing_option_other_function_passes(tmp_path, monkeypatch, capsys):
    scope = "m7-other r1: main naming pass and their callers' identifiers"
    repo, base, task = two_setup(tmp_path, scope, ("    return;", "    return; /* x */"))
    code, out = manifest(repo, base, "--competing", "mml-m7-other-r1", monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    rows = [l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |")]
    assert len(rows) == 1 and rows[0].endswith("| none | changes no manifest caller |"), rows
    assert "[C1]" not in out and code == 0, out


FUNCTIONAL_CALLER = ("void f(void) {\n    return;\n}\n\n#ifdef NON_MATCHING\nvoid h(void) {\n    func_80031734();\n}\n#else\n"
                     "INCLUDE_ASM(\"asm/us/ovl/st05/nonmatchings/talk_npcs\", h);\n#endif\n\nvoid k(void) {\n    return;\n}\n")


def functional_setup(tmp_path, edit):
    repo, base = make_repo(tmp_path, caller=FUNCTIONAL_CALLER, rows=[("lane3", f"m7-other r1: `{CALLER}`", "in progress (lane3)")])
    task = lane3_work(repo, base, tmp_path, *edit)
    own_claim(repo, ALL_FILES)
    rename(repo)
    return repo, base, task


def test_finding2_functional_caller_is_in_the_manifest():
    """Review P2 #2: the reviewer's probe (a FUNCTIONAL `Caller` of `Renamed_target`) now has a definition."""
    text = ("#ifdef NON_MATCHING\nvoid Caller(void) {\n    Renamed_target();\n}\n#else\nINCLUDE_ASM(\"x\", Caller);\n#endif\n")
    assert [f[0] for f in namepreflight.all_functions(text)] == ["Caller"]
    assert "Caller" not in namepreflight.c_functions(text)  # the eligibility lints keep the matching-only view


def test_finding2_functional_caller_changed_by_a_live_task_is_c1(tmp_path, monkeypatch, capsys):
    """Review P2 #2 failing control: the other task edits only the FUNCTIONAL caller h's body."""
    repo, base, task = functional_setup(tmp_path, ("    func_80031734();",
                                                   "    func_80031734(); /* x */"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    mrow = next(l for l in out.splitlines() if l.startswith("| main | 80031734 |"))
    assert f"{CALLER}:h" in mrow, mrow
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |"))
    assert "st05 h" in row and row.endswith("| competing, LIVE (counted) |"), row
    assert code == 1, out


def test_finding2_functional_caller_untouched_passes(tmp_path, monkeypatch, capsys):
    """Review P2 #2 passing control: the other task edits k, not the FUNCTIONAL caller."""
    repo, base, task = functional_setup(tmp_path, ("void k(void) {\n    return;", "void k(void) {\n    return; /* x */"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    assert f"{CALLER}:h" in next(l for l in out.splitlines() if l.startswith("| main | 80031734 |"))
    row = next(l for l in out.splitlines() if l.startswith(f"| `{CALLER}` |"))
    assert row.endswith("| none | changes no manifest caller |"), row
    assert "[C1]" not in out and code == 0, out


HDR = "include/form.h"
MACRO_BODY = '#include "form.h"\n\nvoid func_80031734(void) {\n    FORM_STORE(D_800B0000);\n}\n'


def macro_setup(tmp_path, base_macro, tip_macro):
    """The renamed function's body is FORM_STORE(...); the macro's text at BASE is BASE_MACRO, and a cleanup commit after the
    rename sets it to TIP_MACRO, leaving the function's body text as it was."""
    repo, base = make_repo(tmp_path, body=MACRO_BODY)
    write(repo, HDR, f"#define FORM_STORE(x) {base_macro}\n")
    base = commit(repo, "the header")
    own_claim(repo, ALL_FILES + f", `{HDR}`")
    rename(repo)
    if tip_macro != base_macro:
        write(repo, HDR, f"#define FORM_STORE(x) {tip_macro}\n")
        commit(repo, "[sym] cleanup: the macro, not the body")
    return repo, base


def fake_formlint(seen):
    """A formlint stand-in: a finding when the job's header (its context's tree for a BASE job, the checkout otherwise)
    still has the `(s16)` form. Records (side, text, ctx) of each job in SEEN."""
    def run(repo, root, jobs, nproc, work=None):
        out = {}
        for job in jobs:
            key, path, func, text = job[:4]
            ctx = job[4] if len(job) > 4 else None
            if ctx:
                hdr = Path(namepreflight.base_tree(repo, ctx["rev"], work)) / HDR
            else:
                hdr = Path(root) / HDR
            seen.append((key[2], func, text, ctx))
            out[key] = "1 finding(s): PLAIN MATCHES  x" if "(s16)" in hdr.read_text() else "clean"
        return out
    return run


def test_finding3_a_header_cleanup_after_base_keeps_base_ineligible(tmp_path, monkeypatch, capsys):
    """Review P2 #3 failing control: the body text is the same, a post-BASE macro edit cleans the form. BASE formlint is
    measured in BASE's context (its whole file, its include tree), never copied from the tip: B1."""
    repo, base = macro_setup(tmp_path, "(x) = (s16)1", "(x) = 1")
    seen = []
    monkeypatch.setattr(namepreflight, "formlint_runs", fake_formlint(seen))
    code, out = manifest(repo, base, "--formlint", monkeypatch=monkeypatch, capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
    cells = [c.strip() for c in row.strip("|").split("|")]
    assert cells[3].startswith("1 finding(s)") and cells[6] == "clean" and cells[7] == "same", row
    assert cells[8] == "no (BASE finding)", row
    b = next(x for x in seen if x[0] == "BASE")
    assert b[1] == "func_80031734" and b[2] == MACRO_BODY and b[3]["rev"] == base and b[3]["source"] == DEF
    assert b[3]["redefine"].get("func_80031734") == "Pool_take_object" and b[3]["obj_func"] == "Pool_take_object"
    assert any(l.startswith("namepreflight: [B1]") for l in out.splitlines()) and code == 1, out


def test_finding3_an_unchanged_context_is_measured_clean(tmp_path, monkeypatch, capsys):
    """Review P2 #3 passing control: the macro is clean at BASE too: BASE measured (a job of its own) and eligible."""
    repo, base = macro_setup(tmp_path, "(x) = 1", "(x) = 1")
    seen = []
    monkeypatch.setattr(namepreflight, "formlint_runs", fake_formlint(seen))
    code, out = manifest(repo, base, "--formlint", monkeypatch=monkeypatch, capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
    assert row.endswith("| clean | same | yes |"), row
    assert [x[0] for x in seen].count("BASE") == 1 and code == 0, out


def test_finding3_pipeline_proof_reads_only_the_pipeline_definitions():
    """A configure.py edit outside the pipeline proves nothing changed; one inside cc_stages is named (the context then is
    not BASE's: the BASE job is an error, so unresolved)."""
    a = 'TOOLS = "x-"\nlink = 1\n\ndef cc_stages(comp, g, extra=()):\n    return [comp]\n'
    assert namepreflight.pipeline_defs(a) == namepreflight.pipeline_defs(a.replace("link = 1", "link = 2"))
    d1, d2 = namepreflight.pipeline_defs(a), namepreflight.pipeline_defs(a.replace("[comp]", "[comp, g]"))
    assert [n for n in namepreflight.PIPELINE_NAMES if d1.get(n) != d2.get(n)] == ["cc_stages"]


def test_finding4_a_base_formlint_setup_failure_is_unresolved(tmp_path, monkeypatch, capsys):
    """Review P2 #4 failing control: the real formlint_runs in a tree without a build (no objdiff.json): the BASE job is an
    `error:`, so eligibility is UNRESOLVED with formlint's status 2 (B2, exit 3), never yes or OK."""
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    code, out = manifest(repo, base, "--formlint", monkeypatch=monkeypatch, capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
    cells = [c.strip() for c in row.strip("|").split("|")]
    assert cells[3].startswith("UNRESOLVED (status 2: error:") and "objdiff.json" in cells[3], row
    assert cells[8].startswith("UNRESOLVED (BASE formlint status 2: error:"), row
    assert any(l.startswith("namepreflight: [B2]") for l in out.splitlines())
    last = out.strip().splitlines()[-1]
    assert ": UNRESOLVED 1 function(s)" in last and "(B2 1)" in last and " OK " not in last, last
    assert code == 3, out


def test_finding4_errors_and_skips_never_read_as_eligible(tmp_path, monkeypatch, capsys):
    """Review P2 #4: a BASE compilation-context error (status 2) and a skip (formlint's status 0, no measurement) are
    UNRESOLVED (exit 3); clean at BASE is the passing control."""
    for base_res, verdict, want in (("error: BASE compilation context: no link unit",
                                     "UNRESOLVED (BASE formlint status 2: error: BASE compilation context: no link unit)", 3),
                                    ("skipped: not MATCHING", "UNRESOLVED (BASE formlint status 0: skipped: not MATCHING)", 3),
                                    ("clean", "yes", 0)):
        tmp = tmp_path / base_res.split(":")[0]
        tmp.mkdir()
        repo, base = make_repo(tmp)
        own_claim(repo, ALL_FILES)
        rename(repo)
        monkeypatch.setattr(namepreflight, "formlint_runs", lambda repo, root, jobs, nproc, work=None, r=base_res:
                            {j[0]: (r if j[0][2] == "BASE" else "clean") for j in jobs})
        code, out = manifest(repo, base, "--formlint", monkeypatch=monkeypatch, capsys=capsys)
        row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
        assert row.endswith(f"| {verdict} |"), row
        assert code == want and (("[B2]" in out) == bool(want)), out


# --- m7-retrotool3: the gaps the retrotool1 fix left (retro 2026-11-25 #1) ----------------------------------------------

FIXTURE = ("void functest_func_80031734(void) {\n    func_80031734();\n}\n\n"
           "static void fixture_helper(void) {\n    return;\n}\n")


def fixture_setup(tmp_path, edit, fixture=FIXTURE, move=True):
    """A PC functest fixture FIX_OLD that calls the renamed function; lane3's LIVE row claims the fixture and its task makes
    EDIT there; this lane renames the function and (MOVE) the fixture with it."""
    repo, base = make_repo(tmp_path, rows=[("lane3", f"m7-other r1: `{FIX_OLD}`", "in progress (lane3)")])
    write(repo, FIX_OLD, fixture)
    base = commit(repo, "the fixture")
    task = lane3_work(repo, base, tmp_path, *edit, path=FIX_OLD)
    own_claim(repo, ALL_FILES + ", `src/pc/functest/Pool_take_object.c`")
    rename(repo, move_test=move)
    return repo, base, task


def test_item2_fixture_caller_changed_by_a_live_task_is_c1(tmp_path, monkeypatch, capsys):
    """Item 2 failing control: the fixture's caller is in the manifest, and the LIVE task's edit of its body (at the
    fixture's BASE path, before this lane moved it) is C1 under the fixture function's TIP name."""
    repo, base, task = fixture_setup(tmp_path, ("    func_80031734();\n", "    func_80031734(); /* x */\n"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    mrow = next(l for l in out.splitlines() if l.startswith("| main | 80031734 |"))
    assert "src/pc/functest/Pool_take_object.c:functest_Pool_take_object" in mrow, mrow
    row = next(l for l in out.splitlines() if l.startswith("| `src/pc/functest/Pool_take_object.c` |"))
    assert "pc functest_Pool_take_object" in row and row.endswith("| competing, LIVE (counted) |"), row
    assert any(l.startswith("namepreflight: [C1]") for l in out.splitlines()) and code == 1, out


def test_item2_fixture_other_function_passes(tmp_path, monkeypatch, capsys):
    """Item 2 passing control: the LIVE task edits the fixture's helper, not the function that calls the rename."""
    repo, base, task = fixture_setup(tmp_path, ("    return;\n", "    return; /* x */\n"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    row = next(l for l in out.splitlines() if l.startswith("| `src/pc/functest/Pool_take_object.c` |"))
    assert row.endswith("| none | changes no manifest caller |"), row
    assert "[C1]" not in out and code == 0, out


def test_item2_fixture_naming_it_outside_a_body_is_a_whole_file_caller(tmp_path, monkeypatch, capsys):
    """Item 2: a fixture that names the function only in a `#define` (the DG_SYM form) is a caller as a whole file, so any
    edit of the file by a LIVE task competes; the fixture is not moved here (its BASE and TIP paths agree)."""
    fx = "#define DG_SYM func_80031734\n#define DG_N 1\n"
    repo, base, task = fixture_setup(tmp_path, ("#define DG_N 1", "#define DG_N 2"), fixture=fx, move=False)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    mrow = next(l for l in out.splitlines() if l.startswith("| main | 80031734 |"))
    assert f"{FIX_OLD}:(file)" in mrow, mrow
    row = next(l for l in out.splitlines() if l.startswith(f"| `{FIX_OLD}` |"))
    assert "pc (file)" in row and row.endswith("| competing, LIVE (counted) |"), row
    assert code == 1, out


def eligible_row(out):
    row = next(l for l in out.splitlines() if l.startswith("| main 80031734 Pool_take_object |"))
    return [c.strip() for c in row.strip("|").split("|")]


def plain_rename(tmp_path):
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    return repo, base


def test_item4_devicelint_raising_at_base_is_unresolved(tmp_path, monkeypatch, capsys):
    """Item 4 failing control: devicelint raises on the BASE text (the tip measures): the BASE devicelint cell and the
    verdict are UNRESOLVED with status 2, [B2], exit 3; the passing control is test_a_clean_base_body_is_eligible."""
    import devicelint
    real = devicelint.lint_source

    def boom(old, text, *rest, **kw):
        if "func_80031734(void)" in text:
            raise RuntimeError("boom")
        return real(old, text, *rest, **kw)
    repo, base = plain_rename(tmp_path)
    monkeypatch.setattr(devicelint, "lint_source", boom)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    cells = eligible_row(out)
    assert cells[0] and cells[1] == "UNRESOLVED (status 2: raised RuntimeError: boom)", cells
    assert cells[2] == "clean" and cells[4] == "clean", cells
    assert cells[8] == "UNRESOLVED (BASE devicelint status 2: raised RuntimeError: boom)", cells
    assert any(l.startswith("namepreflight: [B2]") and "BASE devicelint did not measure" in l for l in out.splitlines())
    assert ": UNRESOLVED 1 function(s)" in out.strip().splitlines()[-1] and code == 3, out


def test_item4_fakematch_raising_at_the_tip_is_unresolved(tmp_path, monkeypatch, capsys):
    """Item 4: a tip-side failure (fakematch raises on the TIP text) also leaves eligibility UNRESOLVED, exit 3."""
    import fakematch
    real = fakematch.marker_problems

    def boom(text, *rest, **kw):
        if "Pool_take_object(void)" in text:
            raise OSError("no marker list")
        return real(text, *rest, **kw)
    repo, base = plain_rename(tmp_path)
    monkeypatch.setattr(fakematch, "marker_problems", boom)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    cells = eligible_row(out)
    assert cells[2] == "clean" and cells[5] == "UNRESOLVED (status 2: raised OSError: no marker list)", cells
    assert cells[8] == "UNRESOLVED (tip fakematch status 2: raised OSError: no marker list)" and code == 3, out


def test_item4_tip_formlint_error_is_unresolved_and_clean_passes(tmp_path, monkeypatch, capsys):
    """Item 4: a tip formlint error (BASE clean) is UNRESOLVED, exit 3; both sides clean is yes, exit 0."""
    for tip_res, verdict, want in (("error: compile failed", "UNRESOLVED (tip formlint status 2: error: compile failed)", 3),
                                   ("clean", "yes", 0)):
        tmp = tmp_path / tip_res.split(":")[0]
        tmp.mkdir()
        repo, base = plain_rename(tmp)
        monkeypatch.setattr(namepreflight, "formlint_runs", lambda repo, root, jobs, nproc, work=None, r=tip_res:
                            {j[0]: (r if j[0][2] == "tip" else "clean") for j in jobs})
        code, out = manifest(repo, base, "--formlint", monkeypatch=monkeypatch, capsys=capsys)
        cells = eligible_row(out)
        assert cells[3] == "clean" and cells[8] == verdict, cells
        assert code == want and (("[B2]" in out) == bool(want - 0)), out


def test_item4_an_ack_cannot_dispose_of_an_unresolved_result(tmp_path, monkeypatch, capsys):
    """Item 4: an ack line for [B2] is refused (an ack problem) and the run still exits 3."""
    repo, base = plain_rename(tmp_path)
    monkeypatch.setattr(namepreflight, "formlint_runs", lambda repo, root, jobs, nproc, work=None:
                        {j[0]: ("error: no objdiff unit" if j[0][2] == "BASE" else "clean") for j in jobs})
    report = tmp_path / "report.md"
    report.write_text("- namepreflight ack [B2] `main 80031734 func_80031734`: the build was down today\n")
    code, out = manifest(repo, base, "--formlint", "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert any("ack [B2] refused" in l for l in out.splitlines()), out
    assert "ACKNOWLEDGED" not in out and code == 3, out


# --- m7-lane4harden1 (retrotool3 r1 review #1 and #2) -------------------------------------------------------------------

def overlay_fixture_setup(tmp_path, fixture_text, edit):
    """An overlay (st0c) rename where a fixture contains only prefixed symbols (no unprefixed mention anywhere)."""
    sym = "config/symbols.us.ovl.st0c.txt"
    ovl_def = "src/ovl/st0c/subgate_scene_and_near_actors.c"
    fx = "src/pc/functest/famport1_angles.c"
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    write(repo, sym, "func_80101234 = 0x80101234; // type:func\n")
    write(repo, ovl_def, "void func_80101234(void) {\n    D_800B0000 = 1;\n}\n")
    write(repo, fx, fixture_text)
    claims(repo, ("lane3", f"m7-other r1: `{fx}`", "in progress (lane3)"))
    base = commit(repo, "base")
    git(repo, "checkout", "-q", "-b", "swfix")
    task = lane3_work(repo, base, tmp_path, *edit, path=fx)
    own_claim(repo, f"m7-mine r1: `{sym}`, `{ovl_def}`, `{fx}`")
    for p in (sym, ovl_def, fx):
        fp = repo / p
        fp.write_text(fp.read_text().replace("func_80101234", "Stg_step_angle_away"))
    commit(repo, "[sym] st0c rename")
    return repo, base, task, fx


def test_harden1_item1_prefixed_overlay_fixture_caller_is_found(tmp_path, monkeypatch, capsys):
    """Item 1 failing control: a fixture holding only the overlay-prefixed symbol `st0c__Stg_step_angle_away` (no unprefixed
    mention) is listed as a manifest caller and a LIVE edit of that function is C1."""
    fx_text = "void functest_angles(void) {\n    st0c__func_80101234();\n}\n"
    repo, base, task, fx = overlay_fixture_setup(
        tmp_path, fx_text, ("    st0c__func_80101234();\n", "    st0c__func_80101234(); /* x */\n"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    mrow = next(l for l in out.splitlines() if l.startswith("| st0c | 80101234 |"))
    assert f"{fx}:functest_angles" in mrow, mrow
    row = next(l for l in out.splitlines() if l.startswith(f"| `{fx}` |"))
    assert "pc functest_angles" in row and row.endswith("| competing, LIVE (counted) |"), row
    assert any(l.startswith("namepreflight: [C1]") for l in out.splitlines()) and code == 1, out


def test_harden1_item1_unrelated_longer_identifier_is_not_a_caller(tmp_path, monkeypatch, capsys):
    """Item 1 passing control: a fixture holding only unrelated longer identifiers containing the new name is not a caller."""
    fx_text = "void functest_angles(void) {\n    st0c__Stg_step_angle_away_extra();\n    other_Stg_step_angle_away();\n}\n"
    repo, base, task, fx = overlay_fixture_setup(
        tmp_path, fx_text, ("    st0c__Stg_step_angle_away_extra();\n", "    st0c__Stg_step_angle_away_extra(); /* x */\n"))
    code, out = manifest(repo, base, monkeypatch=monkeypatch, tasks=[task], capsys=capsys)
    mrow = next(l for l in out.splitlines() if l.startswith("| st0c | 80101234 |"))
    assert f"{fx}:functest_angles" not in mrow and f"{fx}:(file)" not in mrow, mrow
    assert "[C1]" not in out and code == 0, out


def test_harden1_item2_base_finding_and_unmeasured_tip_exits_3_even_with_b1_ack(tmp_path, monkeypatch, capsys):
    """Item 2 paired controls: a measured BASE finding plus an unmeasured tip lint records both B1 and B2 and exits 3;
    acknowledging B1 still exits 3 (never 0). When tip measures clean, acknowledging B1 exits 0."""
    repo, base = make_repo(tmp_path, body=PADDED)
    own_claim(repo, ALL_FILES)
    rename(repo)
    report = tmp_path / "report.md"
    report.write_text("- namepreflight ack [B1] `main 80031734 func_80031734`: tracked in follow-up task\n")
    monkeypatch.setattr(namepreflight, "formlint_runs", lambda repo, root, jobs, nproc, work=None:
                        {j[0]: ("error: compile failed" if j[0][2] == "tip" else "clean") for j in jobs})
    # Without B1 ack: both B1 and B2 open, exit 3 (not 1)
    code, out = manifest(repo, base, "--formlint", monkeypatch=monkeypatch, capsys=capsys)
    cells = eligible_row(out)
    assert "no (BASE finding)" in cells[8] and "UNRESOLVED (tip formlint status 2: error: compile failed)" in cells[8], cells
    assert any(l.startswith("namepreflight: [B1]") for l in out.splitlines()), out
    assert any(l.startswith("namepreflight: [B2]") for l in out.splitlines()), out
    assert ": UNRESOLVED 1 function(s)" in out.strip().splitlines()[-1] and code == 3, out
    # With B1 ack: B1 acknowledged, B2 still open, exit 3 (never 0)
    code, out = manifest(repo, base, "--formlint", "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert any("ACKNOWLEDGED" in l and "[B1]" in l for l in out.splitlines()), out
    assert any(l.startswith("namepreflight: [B2]") for l in out.splitlines()), out
    assert ": UNRESOLVED 1 function(s)" in out.strip().splitlines()[-1] and code == 3, out
    # Control: when tip formlint is clean, B1 ack gives OK and exit 0
    monkeypatch.setattr(namepreflight, "formlint_runs", lambda repo, root, jobs, nproc, work=None:
                        {j[0]: "clean" for j in jobs})
    code, out = manifest(repo, base, "--formlint", "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert any("ACKNOWLEDGED" in l and "[B1]" in l for l in out.splitlines()), out
    assert "[B2]" not in out and code == 0, out


# --- m7-retrotool6 (retro 2026-11-26 #2): leftover old names, prefixed fixture callers, claim rows, unmeasured lints ------

def section(out, title):
    """The lines of one `## TITLE...` section of the manifest output."""
    lines, on = [], False
    for l in out.splitlines():
        if l.startswith("## "):
            on = l.startswith(f"## {title}")
            continue
        if on:
            lines.append(l)
    return [l for l in lines if l.strip() and not l.startswith("namepreflight:")]


def leftover_setup(tmp_path, extra=()):
    """The main rename func_80031734 -> Pool_take_object with EXTRA files (path, text) written at BASE: each keeps the old
    name unless the rename's own commit also rewrites it."""
    repo, base = make_repo(tmp_path)
    for path, text in extra:
        write(repo, path, text)
    base = commit(repo, "extra files")
    own_claim(repo, ALL_FILES)
    return repo, base


def test_l1_a_complete_main_rename_has_no_leftover(tmp_path, monkeypatch, capsys):
    """Item 1 passing control: every old spelling renamed; docs are history and are never read; a longer identifier
    (`functest_func_80031734`, `func_80031734_tail`) is no whole word."""
    repo, base = leftover_setup(tmp_path, [("docs/naming-log.md", "renamed func_80031734\n"),
                                           ("tests/test_x.py", "X = 'functest_func_80031734 func_80031734_tail'\n")])
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert section(out, "Leftover old names") == ["- none"], out
    assert "[L1]" not in out and code == 0, out


def test_l1_prototype_assert_configure_and_yaml_leftovers_name_file_and_line(tmp_path, monkeypatch, capsys):
    """Item 1 failing control (the m7-stgfam5plus5 r1 review shape): a prototype in a header, an `FT_SAME_TYPE` assert in
    wraps.c, a `tools/pc/configure_pc.py` list and a `config/*.yaml` key keep the old name: one L1 per file, with its
    lines; exit 1. An ack per finding disposes of it."""
    extra = [("include/game.h", "void Boot_start(void);\nvoid func_80031734(void);\n"),
             ("src/pc/functest/wraps.c", "_Static_assert(FT_SAME_TYPE(func_80031734, VoidFn), \"func_80031734\");\n"),
             ("tools/pc/configure_pc.py", "SKIP = [\n    'func_80031734',\n]\n"),
             ("config/pc_native_data.yaml", "func_80031734: {kind: fn}\n")]
    repo, base = leftover_setup(tmp_path, extra)
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [L1]")]
    for path, ln in (("include/game.h", "2"), ("src/pc/functest/wraps.c", "1"), ("tools/pc/configure_pc.py", "2"),
                     ("config/pc_native_data.yaml", "1")):
        assert any(f"`{path}:{ln}`" in l and "func_80031734 -> Pool_take_object" in l for l in got), (path, out)
    assert len(got) == 4 and code == 1, out
    report = tmp_path / "report.md"
    report.write_text("".join(f"- namepreflight ack [L1] `{p}:{n}`: kept on purpose for this test\n" for p, n in
                              (("include/game.h", 2), ("src/pc/functest/wraps.c", 1), ("tools/pc/configure_pc.py", 2),
                               ("config/pc_native_data.yaml", 1))))
    code, out = manifest(repo, base, "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert code == 0 and out.strip().splitlines()[-1].endswith("OK (4 acknowledged)"), out


def overlay_setup(tmp_path, base_files, tip_edits, extra_claim="", moves=()):
    """st05 renames func_80122C34 -> St05_defer_free; st06 keeps its own func_80122C34 (overlays reuse addresses). BASE_FILES
    (path, text) are written at BASE; TIP_EDITS {path: text} are the rename commit's files; MOVES (old, new) are `git mv`ed
    in it; EXTRA_CLAIM is appended to the own claim's scope."""
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    write(repo, "config/symbols.us.ovl.st05.txt", "St05_init = 0x80110000; // type:func\n")
    write(repo, "config/symbols.us.ovl.st06.txt", "St06_init = 0x80110000; // type:func\n")
    write(repo, "src/ovl/st05/title_intro_raid_scenes.c", "void func_80122C34(StgRec *obj) {\n    obj->x = 1;\n}\n")
    write(repo, "src/ovl/st06/area_spawns_and_city_hall_scenes.c", "void func_80122C34(StgRec *obj) {\n    obj->x = 2;\n}\n")
    for path, text in base_files:
        write(repo, path, text)
    claims(repo)
    base = commit(repo, "base")
    git(repo, "checkout", "-q", "-b", "swfix")
    own_claim(repo, "m7-mine r1: `src/ovl/st05/title_intro_raid_scenes.c`, `src/ovl/st06/area_spawns_and_city_hall_scenes.c`, `config/symbols.us.ovl.st05.txt`, "
                    "`config/symbols.us.ovl.st06.txt`, `include/ovl/st05obj.h`, `src/pc/functest/wraps.c`, "
                    "`src/pc/functest/st05_defer.c`" + extra_claim)
    for old, new in moves:
        git(repo, "mv", old, new)
    sym = repo / "config/symbols.us.ovl.st05.txt"
    sym.write_text(sym.read_text() + "St05_defer_free = 0x80122C34; // type:func\n")
    p = repo / "src/ovl/st05/title_intro_raid_scenes.c"
    p.write_text(p.read_text().replace("func_80122C34", "St05_defer_free"))
    for path, text in tip_edits.items():
        write(repo, path, text)
    commit(repo, "[sym] st05 rename")
    return repo, base


ST05_H = "void func_80112264(StgRec *obj);\nvoid func_80122C34(StgRec *obj);\n"
ST06_H = "void func_80122C34(StgRec *obj);\n"
WRAPS = ('_Static_assert(FT_SAME_TYPE(func_80122C34, StgFn), "func_80122C34 (include/ovl/st05obj.h, as defined)");\n'
         "/* func_80122C34 */\n")


def test_l1_overlay_leftovers_are_attributed_by_unit(tmp_path, monkeypatch, capsys):
    """Item 1 failing control (st05): the old prototype in `include/ovl/st05obj.h` and the wraps.c assert whose line names
    st05 are L1; st06's own `func_80122C34` (its source and `include/ovl/st06_decls.h`) is not; a shared line naming no
    unit is an ambiguous note, not counted."""
    files = [("include/ovl/st05obj.h", ST05_H), ("include/ovl/st06_decls.h", ST06_H), ("src/pc/functest/wraps.c", WRAPS)]
    repo, base = overlay_setup(tmp_path, files, {})
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [L1]")]
    assert any("`include/ovl/st05obj.h:2`" in l and "st05 80122C34 func_80122C34 -> St05_defer_free" in l for l in got), out
    assert any("`src/pc/functest/wraps.c:1`" in l for l in got), out
    assert len(got) == 2 and "st06" not in "".join(got), out
    assert any(l.startswith("- ambiguous: `src/pc/functest/wraps.c:2`") and "st06 also own" in l
               for l in out.splitlines()), out
    assert code == 1, out


def test_l1_overlay_complete_rename_passes(tmp_path, monkeypatch, capsys):
    """Item 1 passing control (st05): the header and the assert renamed with the definition; st06's copies stay."""
    files = [("include/ovl/st05obj.h", ST05_H), ("include/ovl/st06_decls.h", ST06_H), ("src/pc/functest/wraps.c", WRAPS)]
    tip = {"include/ovl/st05obj.h": ST05_H.replace("func_80122C34", "St05_defer_free"),
           "src/pc/functest/wraps.c": WRAPS.replace("func_80122C34", "St05_defer_free")}
    repo, base = overlay_setup(tmp_path, files, tip)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[L1]" not in out and "ambiguous" not in out and code == 0, out


def test_l1_an_overlay_name_no_other_unit_owns_counts_in_a_shared_file(tmp_path, monkeypatch, capsys):
    """Item 1: once st06 renamed its copy too (no other unit owns the old name), a shared-file line naming no unit counts."""
    files = [("src/pc/functest/wraps.c", "/* func_80122C34 */\n")]
    repo, base = overlay_setup(tmp_path, files, {})
    p = repo / "src/ovl/st06/area_spawns_and_city_hall_scenes.c"
    p.write_text(p.read_text().replace("func_80122C34", "St06_defer_free"))
    s = repo / "config/symbols.us.ovl.st06.txt"
    s.write_text(s.read_text() + "St06_defer_free = 0x80122C34; // type:func\n")
    commit(repo, "[sym] st06 rename")
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [L1]") and "`src/pc/functest/wraps.c:1`" in l]
    assert len(got) == 2 and code == 1, out  # one per rename (st05 and st06), both left in the shared comment


FX = "src/pc/functest/st05_defer.c"


def test_l2_prefixed_overlay_fixture_caller_left_under_the_old_name(tmp_path, monkeypatch, capsys):
    """Item 2 failing control (retrotool3 r1 review #1 shape): a fixture calling `st05__func_80122C34` (the PC objcopy
    prefix; no unprefixed mention, so item 1 cannot see it), also as `__real_st05__func_80122C34`, is L2; st06's prefixed
    name is not st05's."""
    fx = ("void functest_defer(void) {\n    st05__func_80122C34(0);\n    st06__func_80122C34(0);\n}\n"
          "void __real_st05__func_80122C34(void *);\n")
    repo, base = overlay_setup(tmp_path, [(FX, fx)], {})
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [L2]")]
    assert len(got) == 1 and f"`{FX}:2,5`" in got[0] and "`st05__func_80122C34`" in got[0], out
    assert "[L1]" not in out and code == 1, out


def test_l2_prefixed_fixture_caller_renamed_passes(tmp_path, monkeypatch, capsys):
    """Item 2 passing control: the fixture calls `st05__St05_defer_free`; a longer `st05__func_80122C34_x` is no hit."""
    fx = "void functest_defer(void) {\n    st05__func_80122C34(0);\n    st05__func_80122C34_x(0);\n}\n"
    repo, base = overlay_setup(tmp_path, [(FX, fx)], {FX: fx.replace("st05__func_80122C34(", "st05__St05_defer_free(")})
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[L2]" not in out and code == 0, out


# m7-retrotool6fix r1 (review P2): the functest registry/fixture spelling `st05_OLD` (single underscore)
REG = "src/pc/functest/main.c"
REG_HDR = "src/pc/functest/functest.h"
FXOLD = "src/pc/functest/st05_func_80122C34.c"
FXNEW = "src/pc/functest/st05_St05_defer_free.c"
REG_TEXT = ('static const FunctestEntry tests[] = {\n    {"st06_func_80122C34", functest_st06_func_80122C34},\n'
            '    {"st05_func_80122C34", functest_st05_func_80122C34},\n};\n')
HDR_TEXT = "void functest_st06_func_80122C34(void);\nvoid functest_st05_func_80122C34(void);\n"
FX_TEXT = ('static const Ps1FnEntry e[] = {{0x80122C34, (void (*)(void))st05__func_80122C34}};\n'
           'void functest_st05_func_80122C34(void) {\n    ft_name("st05_func_80122C34");\n'
           '    st05_func_80122C34_x();\n}\n')
REG_CLAIM = f", `{REG}`, `{REG_HDR}`, `{FXOLD}`, `{FXNEW}`"


def test_l2_stale_overlay_registry_row_declaration_and_fixture_file(tmp_path, monkeypatch, capsys):
    """Failing control (m7-retrotool6 r1 review P2; BASE tool returned no L1/L2): the rename leaves the registry row
    `{"st05_func_80122C34", functest_st05_func_80122C34}`, its `functest.h` declaration, the fixture's own definition,
    name string and `Ps1FnEntry` symbol, and the fixture file name itself. Each file is one L2 naming the single-
    underscore form (the fixture also the objcopy form); st06's rows and the longer `st05_func_80122C34_x` are no hit."""
    files = [(REG, REG_TEXT), (REG_HDR, HDR_TEXT), (FXOLD, FX_TEXT)]
    repo, base = overlay_setup(tmp_path, files, {}, extra_claim=REG_CLAIM)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [L2]")]
    form = "functest registry/fixture name `st05_func_80122C34`"
    assert any(f"`{REG}:3`" in l and form in l for l in got), out
    assert any(f"`{REG_HDR}:2`" in l and form in l for l in got), out
    assert any(f"`{FXOLD}:1,2,3`" in l and form in l and "`st05__func_80122C34`" in l for l in got), out
    assert any(f"fixture file `{FXOLD}` left under the old name" in l for l in got), out
    assert len(got) == 4 and "st06" not in "".join(got) and "[L1]" not in out and code == 1, out


def test_l2_overlay_registry_row_declaration_and_fixture_renamed_pass(tmp_path, monkeypatch, capsys):
    """Passing control: the registry row, the declaration and the fixture (content and file name) carry
    `st05_St05_defer_free`; st06's own rows stay; the longer `st05_func_80122C34_x` is still no hit."""
    files = [(REG, REG_TEXT), (REG_HDR, HDR_TEXT), (FXOLD, FX_TEXT)]
    new = lambda t: t.replace("st05_func_80122C34", "st05_St05_defer_free").replace(
        "st05__func_80122C34", "st05__St05_defer_free").replace("st05_St05_defer_free_x", "st05_func_80122C34_x")
    tip = {REG: new(REG_TEXT), REG_HDR: new(HDR_TEXT), FXNEW: new(FX_TEXT)}
    repo, base = overlay_setup(tmp_path, files, tip, extra_claim=REG_CLAIM, moves=[(FXOLD, FXNEW)])
    assert "st05_func_80122C34_x" in (repo / FXNEW).read_text() and "st06_func_80122C34" in (repo / REG).read_text()
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[L2]" not in out and "[L1]" not in out and code == 0, out


def claims_add(repo, *rows, msg="[docs] claims"):
    text = (repo / "docs/claims.md").read_text()
    (repo / "docs/claims.md").write_text(text + "".join(f"| swfix | {s} | {st} |\n" for s, st in rows))
    return commit(repo, msg)


def claims_set(repo, old, new, msg):
    p = repo / "docs/claims.md"
    assert p.read_text().count(old) == 1
    p.write_text(p.read_text().replace(old, new))
    return commit(repo, msg)


def test_d1_two_open_rows_of_one_task(tmp_path, monkeypatch, capsys):
    """Item 3 failing control (m7-lane4harden1 r1 review #1 shape): the claim commit adds two open rows of m7-mine r1."""
    repo, base = make_repo(tmp_path)
    claims_add(repo, (ALL_FILES, "in progress (swfix)"), ("m7-mine r1: `tests/x.py`", "in progress (swfix)"))
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [D1]")]
    assert len(got) == 1 and "m7-mine r1: 2 open rows" in got[0] and "docs/claims.md:5, docs/claims.md:6" in got[0], out
    assert code == 1, out


def test_d1_one_row_and_old_duplicates_pass(tmp_path, monkeypatch, capsys):
    """Item 3 passing control: one open row of this task; another task's two old open rows at BASE are history (no own
    commit wrote them), not judged."""
    repo, base = make_repo(tmp_path, rows=[("swfix", "m7-old r1: a", "in progress (swfix)"),
                                           ("swfix", "m7-old r1: b", "in progress (swfix)")])
    claims_add(repo, (ALL_FILES, "in progress (swfix)"))
    rename(repo)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[D1]" not in out and "[D2]" not in out and code == 0, out
    assert section(out, "Claim rows") == ["- one open row per task, none open after its release"], out


def test_d2_second_row_left_open_after_the_release(tmp_path, monkeypatch, capsys):
    """Item 3 failing control: two rows, the last commit releases only the second; the first is D2 (and no longer D1)."""
    repo, base = make_repo(tmp_path)
    claims_add(repo, (ALL_FILES, "in progress (swfix)"), ("m7-mine r1: `tests/x.py`", "in progress (swfix, x)"))
    rename(repo)
    rel = claims_set(repo, "in progress (swfix, x)", "released (m7-mine r1 done)", "[docs] Release the m7-mine r1 claim")
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [D2]")]
    assert len(got) == 1 and "docs/claims.md:5 (in progress (swfix))" in got[0], out
    assert f"docs/claims.md:6 closed in {rel[:10]}" in got[0] and "[D1]" not in out and code == 1, out


def test_d2_release_commit_that_left_the_row_open(tmp_path, monkeypatch, capsys):
    """Item 3 failing control: a `Release the m7-mine r1 claim` commit that did not close the one row is D2."""
    repo, base = make_repo(tmp_path)
    claims_add(repo, (ALL_FILES, "in progress (swfix)"))
    rename(repo)
    write(repo, "README", "done\n")
    rel = commit(repo, "[docs] Release the m7-mine r1 claim")
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [D2]")]
    assert len(got) == 1 and f"release commit {rel[:10]}" in got[0] and code == 1, out


def test_d2_the_one_row_released_passes(tmp_path, monkeypatch, capsys):
    """Item 3 passing control: the one row, released in the last commit."""
    repo, base = make_repo(tmp_path)
    claims_add(repo, (ALL_FILES, "in progress (swfix)"))
    rename(repo)
    claims_set(repo, "in progress (swfix)", "released (m7-mine r1 done)", "[docs] Release the m7-mine r1 claim")
    code, out = manifest(repo, base, "--task", "mml-m7-mine-r1", monkeypatch=monkeypatch, capsys=capsys)
    assert "[D1]" not in out and "[D2]" not in out and code == 0, out


def test_w1_canonical_lint_line_without_retained_output_is_a_warning(tmp_path, monkeypatch, capsys):
    """Item 4 failing control: `- formlint: 0 findings` with no output on the line and no `.team/<task>-formlint*` file is
    a W1 warning; the exit status stays the findings' (0 here)."""
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    team = tmp_path / "tree" / ".team"
    team.mkdir(parents=True)
    report = team / "m7-mine-r1-report.md"
    report.write_text("## Checks\n- formlint: 0 findings\n- devicelint: clean (range)\n")
    code, out = manifest(repo, base, "--report", str(report), "--task", "mml-m7-mine-r1", monkeypatch=monkeypatch,
                         capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: warning [W1]")]
    assert len(got) == 2 and "report.md:2" in got[0] and "cites formlint as passing" in got[0], out
    assert code == 0 and out.strip().splitlines()[-1].endswith("; 2 warning(s) (W1 unmeasured lint line)"), out


def test_w1_retained_output_named_or_found_and_prose_pass(tmp_path, monkeypatch, capsys):
    """Item 4 passing control: a line naming an existing output file, a lint retained as `.team/<task>-<lint>.txt`
    (checksummary's name), a failing result and prose are no warning."""
    repo, base = make_repo(tmp_path)
    own_claim(repo, ALL_FILES)
    rename(repo)
    team = tmp_path / "tree" / ".team"
    team.mkdir(parents=True)
    (team / "lint-out.txt").write_text("formlint: 0 findings\n")
    (team / "m7-mine-r1-devicelint.txt").write_text("devicelint: 0 findings\n")
    report = team / "m7-mine-r1-report.md"
    report.write_text("## Checks\n- formlint: 0 findings (output `.team/lint-out.txt`)\n- devicelint: 0 findings\n"
                      "- extentlint: 2 findings\n- formlint was clean at BASE, as the m7-x report said.\n")
    code, out = manifest(repo, base, "--report", str(report), "--task", "mml-m7-mine-r1", monkeypatch=monkeypatch,
                         capsys=capsys)
    assert "[W1]" not in out and code == 0 and "warning(s)" not in out, out


def test_l1_another_overlays_file_and_test_data_placed_in_another_unit_are_not_counted(tmp_path, monkeypatch, capsys):
    """Item 1 passing control (the m7-stgfam5plus5 r1 demo's false hits): st00's file that only declares its own
    `func_80122C34` (no definition there: overlays never name each other's functions) is not st05's leftover, and a test
    file whose lines place the name in st08 only (synthetic data) is an `attributed` note; a test line naming st05 counts."""
    files = [("src/ovl/st00/stage_entry_and_intro_cues.c", "void func_80122C34(u8 *arg0);\n"),
             ("tests/test_y.py", 'T = {"src/ovl/st08/area_spawns_and_score_scene.c": "func_80122C34();"}\nC = "func_80122C34();"\n'),
             ("tests/test_z.py", 'T = {"src/ovl/st05/title_intro_raid_scenes.c": "func_80122C34();"}\n')]
    repo, base = overlay_setup(tmp_path, files, {})
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    got = [l for l in out.splitlines() if l.startswith("namepreflight: [L1]")]
    assert len(got) == 1 and "`tests/test_z.py:1`" in got[0], out
    assert any(l.startswith("- attributed: `tests/test_y.py:2`") and "places in st08 only" in l for l in out.splitlines()), out
    assert "src/ovl/st00/stage_entry_and_intro_cues.c" not in out.split("## Leftover old names")[1] and code == 1, out


# m7-reportfill1 (user 2026-11-26 item 9.5): each printed finding says what to change; an ack still matches the message alone.
def test_every_manifest_tag_has_a_fix_hint():
    assert set(namepreflight.MANIFEST_TAGS) | {"W1"} == set(namepreflight.MANIFEST_FIX)
    assert namepreflight.to_clear("Z9") == "" and namepreflight.to_clear("D2").startswith(" -- to clear: ")


def test_a_printed_t1_ends_with_its_fix_hint_and_an_ack_still_matches(tmp_path, monkeypatch, capsys):
    repo, base = make_repo(tmp_path)
    rename(repo)
    own_claim(repo, ALL_FILES)
    code, out = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    line = next(l for l in out.splitlines() if l.startswith("namepreflight: [T1]") and CALLER in l)
    assert line.endswith(namepreflight.to_clear("T1")) and "namepreflight ack [TAG]" in line and code == 1
    msg = line[len("namepreflight: [T1] "):].split(" -- to clear: ")[0]
    report = tmp_path / "report.md"
    report.write_text(f"- namepreflight ack [T1] `{msg.split(': ', 1)[1][:40]}`: the claim came late, accepted by the orchestrator\n")
    open_before = out.count("namepreflight: [T1]")
    code, out = manifest(repo, base, "--report", str(report), monkeypatch=monkeypatch, capsys=capsys)
    assert out.count("namepreflight: ACKNOWLEDGED") == 1 and out.count("namepreflight: [T1]") == open_before - 1, out


# --- m7-retrotool8 r1 (retro 2026-11-27 #1): production-path pairs. tools/rename.py (the tool every rename task runs) makes the
# rename, and this preflight is the gate that judges it: the two together, on the forms the last reviews found left behind (the
# `unit/text:OLD` wrapper key of m7-stgfam5plus6 r1 review P2 #1 and the `unit_OLD` functest registry row of m7-retrotool6 r1 review
# P2). The failing control is the same tree with those lines left at the old name (hand-made, no rename.py run). ---
WSIGS = "config/wrapper_sigs.yaml"
WSIGS_TEXT = ('"st05/title_intro_raid_scenes:func_80122C34": one\n"st06/area_spawns_and_city_hall_scenes:func_80122C34": two\n'
              '"st05/title_intro_raid_scenes:func_80122C340": three\n')          # st06's own key and a longer address are never st05's rename


def rename_flow_repo(tmp_path):
    """A BASE with st05's and st06's own `func_80122C34`, their wrapper keys, registry rows, declarations and st05's fixture file;
    the lane branch `swfix` with its claim row over every file the rename may touch. Returns (repo, base)."""
    repo = tmp_path / "r"
    repo.mkdir()
    git(repo, "init", "-q", "-b", "master")
    git(repo, "config", "user.email", "t@example.invalid")
    git(repo, "config", "user.name", "t")
    write(repo, "config/symbols.us.ovl.st05.txt", "St05_init = 0x80110000; // type:func\n")
    write(repo, "config/symbols.us.ovl.st06.txt", "St06_init = 0x80110000; // type:func\n")
    write(repo, "src/ovl/st05/title_intro_raid_scenes.c", "void func_80122C34(StgRec *obj) {\n    obj->x = 1;\n}\n")
    write(repo, "src/ovl/st06/area_spawns_and_city_hall_scenes.c", "void func_80122C34(StgRec *obj) {\n    obj->x = 2;\n}\n")
    for path, text in ((WSIGS, WSIGS_TEXT), (REG, REG_TEXT), (REG_HDR, HDR_TEXT), (FXOLD, FX_TEXT)):
        write(repo, path, text)
    claims(repo)
    base = commit(repo, "base")
    git(repo, "checkout", "-q", "-b", "swfix")
    own_claim(repo, "m7-mine r1: `src/ovl/st05/title_intro_raid_scenes.c`, `config/symbols.us.ovl.st05.txt`" + f", `{WSIGS}`" + REG_CLAIM)
    return repo, base


def test_rename_tool_then_preflight_leaves_no_wrapper_key_or_registry_name(tmp_path, monkeypatch, capsys):
    """Passing control (the production path): `rename.py func func_80122C34 St05_defer_free --unit st05` rewrites the st05 wrapper
    key, the registry row, its declaration and the fixture (content and file name), and leaves st06's; the preflight over the
    rename commit then finds no L1/L2 and exits 0. Fails with rename.py before c070216996 (the `st05/title_intro_raid_scenes:` key stayed: L1)."""
    import io
    import rename
    repo, base = rename_flow_repo(tmp_path)
    out = io.StringIO()
    rc = rename.run(repo, ["func", "func_80122C34", "St05_defer_free", "--unit", "st05", "--address", "0x80122C34"], out)
    assert rc in (0, 3), out.getvalue()                  # 3: st06's own mentions listed for a check by hand, nothing refused
    assert (repo / WSIGS).read_text() == WSIGS_TEXT.replace('"st05/title_intro_raid_scenes:func_80122C34"', '"st05/title_intro_raid_scenes:St05_defer_free"')
    reg = (repo / REG).read_text()
    assert '{"st05_St05_defer_free", functest_st05_St05_defer_free}' in reg and '"st06_func_80122C34"' in reg, reg
    assert not (repo / FXOLD).exists() and (repo / FXNEW).is_file(), out.getvalue()
    commit(repo, "[sym] st05 rename")
    code, text = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    assert "[L1]" not in text and "[L2]" not in text and code == 0, text


def test_hand_rename_leaving_the_wrapper_key_and_registry_row_fails_the_preflight(tmp_path, monkeypatch, capsys):
    """Failing control: the same rename by hand (symbols file and definition only): the preflight names the `st05/title_intro_raid_scenes:` key (L1),
    the registry row, its declaration and the fixture (L2) and the fixture file name, exits 1; st06's lines and the longer address
    are no hit. The L2 registry lines fail with namepreflight before d52da8f125 (it saw only `st05__OLD`)."""
    repo, base = rename_flow_repo(tmp_path)
    sym = repo / "config/symbols.us.ovl.st05.txt"
    sym.write_text(sym.read_text() + "St05_defer_free = 0x80122C34; // type:func\n")
    p = repo / "src/ovl/st05/title_intro_raid_scenes.c"
    p.write_text(p.read_text().replace("func_80122C34", "St05_defer_free"))
    commit(repo, "[sym] st05 rename")
    code, text = manifest(repo, base, monkeypatch=monkeypatch, capsys=capsys)
    l1 = [l for l in text.splitlines() if l.startswith("namepreflight: [L1]")]
    l2 = [l for l in text.splitlines() if l.startswith("namepreflight: [L2]")]
    assert [l for l in l1 if f"`{WSIGS}:1`" in l] and not [l for l in l1 if f"`{WSIGS}:2`" in l or f"`{WSIGS}:3`" in l], text
    assert any(f"`{REG}:3`" in l for l in l2) and any(f"`{REG_HDR}:2`" in l for l in l2), text
    assert any(f"fixture file `{FXOLD}` left under the old name" in l for l in l2), text
    assert "st06" not in "".join(l1 + l2) and code == 1, text
