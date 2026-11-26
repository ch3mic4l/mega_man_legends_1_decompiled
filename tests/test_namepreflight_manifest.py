"""tools/namepreflight.py --manifest (m7-retrotool1): the rename manifest, claim timing, BASE eligibility and competing claims,
each with a passing and a failing control, on throwaway repositories (no game data)."""
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import namepreflight  # noqa: E402

HEAD = "# Claims\n\n| lane | scope | state |\n|---|---|---|\n"
CALLER = "src/ovl/st05/text_80110D38.c"
DEF = "src/main/game_80031618.c"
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
                     "INCLUDE_ASM(\"asm/us/ovl/st05/nonmatchings/text_80110D38\", h);\n#endif\n\nvoid k(void) {\n    return;\n}\n")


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

    def boom(path, text, *rest, **kw):
        if "func_80031734(void)" in text:
            raise RuntimeError("boom")
        return real(path, text, *rest, **kw)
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
    ovl_def = "src/ovl/st0c/text.c"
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
