"""tools/orch/renamemerge.py and its mergetip.sh step (m7-renamemerge1): a conflict that is only the two sides' renames is merged on
renamed texts; every refusal leaves Git's conflict open. Tmp git repos, fake build tools (configure.py, ninja and make are no-ops)."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

from orch_mjs import conflict, install

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/orch"))
import renamemerge as rm  # noqa: E402

MAIN = "config/symbols.us.main.txt"
ST1D = "config/symbols.us.ovl.st1d.txt"
HDR = "// Game symbols.\n"


def git(repo, *args):
    return subprocess.run(["git", *args], cwd=repo, text=True, check=True, capture_output=True).stdout.strip()


@pytest.fixture
def repo(tmp_path):
    r = tmp_path / "repo"
    r.mkdir()
    git(r, "init", "-q", "-b", "master")
    git(r, "config", "user.name", "Renamemerge test")
    git(r, "config", "user.email", "renamemerge@example.invalid")
    (r / "tools/orch").mkdir(parents=True)
    install(r)
    shutil.copyfile(ROOT / "tools/branches.py", r / "tools/branches.py")
    (r / "config").mkdir(exist_ok=True)
    (r / "config/branches.yaml").write_text("integration: master\nrelease_1_0_tag: null\n")
    for f in ("mergetip.sh", "mergetests.py", "symmerge.py", "renamemerge.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "config").mkdir(exist_ok=True)
    (r / MAIN).write_text(HDR)
    (r / ST1D).write_text(HDR)
    git(r, "add", ".")
    git(r, "commit", "-qm", "init")
    fake = tmp_path / "fakebin"
    fake.mkdir()
    for tool in ("ninja", "make"):
        (fake / tool).write_text("#!/bin/sh\nexit 0\n")
        (fake / tool).chmod(0o755)
    return r, fake


def write(r, files):
    for p, s in files.items():
        (r / p).parent.mkdir(parents=True, exist_ok=True)
        (r / p).write_text(s)
    git(r, "add", "-A")


def history(r, base, ours, theirs):
    """BASE on master, then THEIRS on branch lane and OURS on master (each a {path: text}); returns the lane tip."""
    write(r, base)
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    write(r, theirs)
    git(r, "commit", "-qm", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    write(r, ours)
    git(r, "commit", "-qm", "master")
    return tip


def mergetip(r, fake, tip):
    env = dict(os.environ, PATH=f"{fake}:{os.environ['PATH']}")
    return subprocess.run(["bash", "tools/orch/mergetip.sh", "lane", tip, "test"], cwd=r, env=env, text=True,
                          capture_output=True, stdin=subprocess.DEVNULL)


def fn(name, addr):
    return f"{name} = 0x{addr:08X}; // type:func\n"


# --- today's three shapes, through mergetip.sh ----------------------------------------------------------------------------------

def test_doc_row_renamed_on_one_side_while_the_other_edits_it(repo):
    """t179/t184: ours names func_80012000 and renames it in its docs/hard.md row; theirs edits the same row."""
    r, fake = repo
    row = "| func_80012000 | st05 | {} |\n"
    doc = "# Hard\n\n| function | unit | state |\n|---|---|---|\n"
    tip = history(r, {"docs/hard.md": doc + row.format("open")},
                  {MAIN: HDR + fn("Cd_wait_sync", 0x80012000), "docs/hard.md": doc + "| Cd_wait_sync | st05 | open |\n"},
                  {"docs/hard.md": doc + row.format("FUNCTIONAL (r2)")})
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / "docs/hard.md").read_text() == doc + "| Cd_wait_sync | st05 | FUNCTIONAL (r2) |\n"
    msg = git(r, "log", "-1", "--format=%B")
    assert "docs/hard.md: renames merged (renamemerge.py" in msg
    assert "renamemerge: docs/hard.md resolved" in (r / ".team/orch/mergetip.log").read_text()
    assert not (r / ".git/MERGE_HEAD").exists()


def test_code_list_in_configure_pc_with_renames_on_both_sides(repo):
    """t184: tools/pc/configure_pc.py lists functions; each side renames a neighbour and adds an entry beside the other's rename."""
    r, fake = repo
    base = 'UNITS = [\n    "func_80012000",\n    "func_80012100",\n]\n'
    tip = history(r, {"tools/pc/configure_pc.py": base},
                  {MAIN: HDR + fn("Cd_read", 0x80012000),
                   "tools/pc/configure_pc.py": 'UNITS = [\n    "Cd_read",\n    "func_80012100",\n    "Ours_add",\n]\n'},
                  {MAIN: HDR + fn("Cd_seek", 0x80012100),
                   "tools/pc/configure_pc.py": 'UNITS = [\n    "Theirs_add",\n    "func_80012000",\n    "Cd_seek",\n]\n'})
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / "tools/pc/configure_pc.py").read_text() == 'UNITS = [\n    "Theirs_add",\n    "Cd_read",\n    "Cd_seek",\n    "Ours_add",\n]\n'
    assert (r / MAIN).read_text() == HDR + fn("Cd_read", 0x80012000) + fn("Cd_seek", 0x80012100)


def test_overlay_prefixed_name(repo):
    """t185: a st1d name appears only prefixed (st1d_func_..., st1d:func_...); ours renames it, theirs edits the lines."""
    r, fake = repo
    base = "src/pc/functest/st1d_func_8010EB88.c\nsee st1d:func_8010EB88 (open)\n"
    tip = history(r, {"docs/functest.md": base},
                  {ST1D: HDR + fn("Stg_actor_fade_step", 0x8010EB88),
                   "docs/functest.md": "src/pc/functest/st1d_Stg_actor_fade_step.c\nsee st1d:Stg_actor_fade_step (open)\n"},
                  {"docs/functest.md": "src/pc/functest/st1d_func_8010EB88.c (r2)\nsee st1d:func_8010EB88 (done)\n"})
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / "docs/functest.md").read_text() == "src/pc/functest/st1d_Stg_actor_fade_step.c (r2)\nsee st1d:Stg_actor_fade_step (done)\n"


# --- refusals through mergetip.sh: Git's conflict stays open --------------------------------------------------------------------

def assert_open(r, res, path, subject="master"):
    assert res.returncode == 1, res.stdout + res.stderr
    assert f"MERGE CONFLICT in lane: {path} (merge left open for the orchestrator)" in res.stdout
    assert git(conflict(r), "ls-files", "-u", path)
    assert "<<<<<<<" in (conflict(r) / path).read_text()
    assert git(r, "log", "-1", "--format=%s") == subject


def test_a_real_conflict_beside_the_renames_stays_open(repo):
    r, fake = repo
    tip = history(r, {"docs/hard.md": "| func_80012000 | open |\n"},
                  {MAIN: HDR + fn("Cd_read", 0x80012000), "docs/hard.md": "| Cd_read | ours says |\n"},
                  {"docs/hard.md": "| func_80012000 | theirs says |\n"})
    res = mergetip(r, fake, tip)
    assert_open(r, res, "docs/hard.md")
    assert "the normalised merge still conflicts" in (r / ".team/orch/mergetip.log").read_text()


def test_a_missing_stage_stays_open(repo):
    r, fake = repo
    tip = history(r, {"docs/hard.md": "a\n"}, {"docs/hard.md": "b\n"}, {"other.txt": "x\n"})
    git(r, "checkout", "-q", "lane")
    git(r, "rm", "-q", "docs/hard.md")
    git(r, "commit", "-qm", "lane rm")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    res = mergetip(r, fake, tip)
    assert res.returncode == 1 and "MERGE CONFLICT in lane: docs/hard.md" in res.stdout
    assert git(conflict(r), "ls-files", "-u", "docs/hard.md")


def test_a_symlink_conflict_stays_open_and_its_target_survives(repo):
    """m7-renamemerge1fix: link targets (`git show :N:` of a 120000 stage) that merge cleanly once renamed are never copied through
    the worktree link; the link, its target file and the open conflict stay as they were."""
    r, fake = repo
    link = r / "docs/link"

    def setlink(dest):
        link.parent.mkdir(parents=True, exist_ok=True)
        if link.is_symlink():
            link.unlink()
        link.symlink_to(dest)
        git(r, "add", "-A")

    write(r, {"docs/Cd_read.txt": "keep\n"})
    setlink("func_80012000.txt")
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    setlink("func_80012000.txt2")
    git(r, "commit", "-qm", "lane")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    write(r, {MAIN: HDR + fn("Cd_read", 0x80012000)})
    setlink("Cd_read.txt")
    git(r, "commit", "-qm", "master")
    res = mergetip(r, fake, tip)
    assert res.returncode == 1 and "MERGE CONFLICT in lane: docs/link" in res.stdout
    assert git(conflict(r), "ls-files", "-u", "docs/link")
    link = conflict(r) / "docs/link"
    assert link.is_symlink() and os.readlink(link) == "Cd_read.txt"
    assert (r / "docs/Cd_read.txt").read_text() == "keep\n"
    assert "renamemerge: docs/link resolved" not in (r / ".team/orch/mergetip.log").read_text()


def test_the_renamed_link_targets_would_merge_cleanly():
    """The symlink test's three link targets do merge cleanly once renamed, so only the stage check keeps that conflict open."""
    t = table("main", {}, {0x80012000: "Cd_read"})
    assert rm.resolve("docs/link", "func_80012000.txt", "Cd_read.txt", "func_80012000.txt2", t, {}) == "Cd_read.txt2"


def criss_cross(r, base, lane1, master1):
    """BASE on master, then LANE1 on lane and MASTER1 on master, each side merging the other: later tips have two merge bases."""
    write(r, base)
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    write(r, lane1)
    git(r, "commit", "-qm", "l1")
    git(r, "checkout", "-q", "master")
    write(r, master1)
    git(r, "commit", "-qm", "m1")
    m1 = git(r, "rev-parse", "HEAD")
    git(r, "merge", "-q", "--no-edit", "lane")
    git(r, "checkout", "-q", "lane")
    git(r, "merge", "-q", "--no-edit", m1)


def test_two_merge_bases_resolve_when_every_base_agrees(repo):
    """m7-renamemerge2 (t197, t201, t202): criss-cross history; each real base gives the same clean result, so it is taken."""
    r, fake = repo
    criss_cross(r, {"docs/hard.md": "| func_80012000 | x |\n"}, {"lane.txt": "1\n"}, {"master.txt": "1\n"})
    write(r, {"docs/hard.md": "| func_80012000 | theirs |\n"})
    git(r, "commit", "-qm", "l2")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    write(r, {MAIN: HDR + fn("Cd_read", 0x80012000), "docs/hard.md": "| Cd_read | x |\n"})
    git(r, "commit", "-qm", "m2")
    assert len(git(r, "merge-base", "--all", "HEAD", tip).split()) == 2
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / "docs/hard.md").read_text() == "| Cd_read | theirs |\n"
    assert "renamemerge: docs/hard.md resolved" in (r / ".team/orch/mergetip.log").read_text()


def test_two_merge_bases_that_disagree_are_refused(repo, monkeypatch, tmp_path):
    """The bases differ (l1 changed line 1, m1 did not) and theirs takes line 1 back: one base gives A, the other A'."""
    r, _fake = repo
    criss_cross(r, {"docs/hard.md": "A\nB\nC func_80012000\n"}, {"docs/hard.md": "A2\nB\nC func_80012000\n"},
                {"master.txt": "1\n"})
    write(r, {"docs/hard.md": "A\nB\nC func_80012000\n"})
    git(r, "commit", "-qm", "l2")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    write(r, {MAIN: HDR + fn("Cd_read", 0x80012000), "docs/hard.md": "A2\nB\nC Cd_read\n"})
    git(r, "commit", "-qm", "m2")
    files = []
    for nm, s in (("b", ""), ("o", "A2\nB\nC Cd_read\n"), ("t", "A\nB\nC func_80012000\n"), ("out", "")):
        (tmp_path / nm).write_text(s)
        files.append(str(tmp_path / nm))
    monkeypatch.chdir(r)
    assert rm.main(["--ours", "HEAD", "--theirs", tip, "--path", "docs/hard.md", *files]) == 1
    assert (tmp_path / "out").read_text() == ""
    with pytest.raises(rm.Refused, match="docs/hard.md: the 2 merge bases give different results"):
        rm.resolve_bases("docs/hard.md", git(r, "merge-base", "--all", "HEAD", tip).split(), "HEAD", tip,
                         "A2\nB\nC Cd_read\n", "A\nB\nC func_80012000\n")


ST1A = "config/symbols.us.ovl.st1a.txt"


def test_bare_overlay_names_in_a_per_unit_list(repo):
    """t201: configure_pc.py's `("st1a", [...])` lists name overlay functions bare; the unit's map applies there, main's not."""
    r, fake = repo
    write(r, {ST1A: HDR})
    git(r, "commit", "-qm", "st1a")
    lst = '    ("st1a", [{}]),\n'
    q = lambda *ns: ", ".join(f'"{n}"' for n in ns)  # noqa: E731
    base = "UNITS = [\n" + lst.format(q("func_80102DD8", "func_8010441C")) + "]\n"
    tip = history(r, {"tools/pc/configure_pc.py": base},
                  {ST1A: HDR + fn("MainGate_draw_red_fan", 0x80102DD8),
                   MAIN: HDR + fn("Main_other", 0x8010441C),
                   "tools/pc/configure_pc.py": "UNITS = [\n" + lst.format(q("MainGate_draw_red_fan", "func_8010441C", "func_80110000"))
                   + "]\n"},
                  {ST1A: HDR + fn("MainGate_step_camera_entry", 0x8010441C),
                   "tools/pc/configure_pc.py": "UNITS = [\n" + lst.format(q("func_80102DD8", "MainGate_step_camera_entry", "func_80120000"))
                   + "]\n"})
    res = mergetip(r, fake, tip)
    assert res.returncode != 0  # "func_80110000" vs "func_80120000": a real conflict on the one line
    scratch = conflict(r)
    git(scratch, "merge", "--abort")
    git(r, "worktree", "remove", "--force", str(scratch))
    git(r, "checkout", "-q", "lane")
    write(r, {"tools/pc/configure_pc.py": "UNITS = [\n" + lst.format(q("func_80102DD8", "MainGate_step_camera_entry")) + "]\n"})
    git(r, "commit", "-qm", "l2")
    tip2 = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    res = mergetip(r, fake, tip2)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / "tools/pc/configure_pc.py").read_text() == "UNITS = [\n" + lst.format(
        q("MainGate_draw_red_fan", "MainGate_step_camera_entry", "func_80110000")) + "]\n"


def test_list_forms():
    maps = {"main": {"func_80102DD8": "Main_x"}, "st1a": {"func_80102DD8": "Stg_y"}}
    text = '("st1a", ["func_80102DD8",\n  "func_80102DD8x",]) "func_80102DD8" ("st05", ["func_80102DD8"])'
    out = rm.apply(text, maps)
    # m7-renamemerge2fix3: st05 has no map, so its list keeps its element (main's map never applies inside a list of another unit)
    assert out == '("st1a", ["Stg_y",\n  "func_80102DD8x",]) "Main_x" ("st05", ["func_80102DD8"])'
    assert rm.sane(text, out, maps)
    assert not rm.sane(text, out.replace('"Stg_y"', '"Main_x"'), maps)
    # m7-renamemerge2fix2: a bare name in a list is syntax the scanner cannot read: refused, not left alone
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.apply('("st1a", ["func_80102DD8", func_80102DD8])', maps)


def test_token_pass_merges_each_sides_different_rename_on_one_line(repo):
    """t202 / this lane's own master merge: prose names st1a functions bare; each side renamed a different one on one line."""
    r, fake = repo
    write(r, {ST1A: HDR})
    git(r, "commit", "-qm", "st1a")
    line = "st1a `{}` sends the player on; `{}` raises the chapter.\n"
    tip = history(r, {"docs/ending.md": "# End\n" + line.format("func_80105598", "func_801009E0")},
                  {ST1A: HDR + fn("MainGate_finish_finale_scene", 0x80105598),
                   "docs/ending.md": "# End\n" + line.format("MainGate_finish_finale_scene", "func_801009E0")},
                  {ST1A: HDR + fn("MainGate_raise_chapter", 0x801009E0),
                   "docs/ending.md": "# End\n" + line.format("func_80105598", "MainGate_raise_chapter")})
    res = mergetip(r, fake, tip)
    assert res.returncode == 0, res.stdout + res.stderr
    assert (r / "docs/ending.md").read_text() == "# End\n" + line.format("MainGate_finish_finale_scene", "MainGate_raise_chapter")


def tok_tables():
    t_o = table("st1a", {}, {0x80105598: "MainGate_finish"})
    t_t = table("st1a", {}, {0x801009E0: "MainGate_raise"})
    return t_o, t_t


def test_token_pass_refuses_two_real_names():
    """Different real names on the two sides of one token are a real conflict."""
    t_o, t_t = tok_tables()
    with pytest.raises(rm.Refused, match="still conflicts"):
        rm.resolve("docs/e.md", "st1a `func_80105598`\n", "st1a `MainGate_finish`\n", "st1a `MainGate_other`\n", t_o, t_t)


def test_token_pass_refuses_unequal_token_counts():
    t_o, t_t = tok_tables()
    with pytest.raises(rm.Refused, match="still conflicts"):
        rm.resolve("docs/e.md", "st1a `func_80105598` `func_801009E0`\n", "st1a `MainGate_finish` `func_801009E0`\n",
                   "st1a `func_80105598` `MainGate_raise` (r2)\n", t_o, t_t)


def test_token_pass_refuses_unequal_line_counts_and_a_name_of_another_address():
    t_o, t_t = tok_tables()
    with pytest.raises(rm.Refused, match="still conflicts"):
        rm.resolve("docs/e.md", "a `func_80105598`\nz\n", "a `MainGate_finish`\nz\n", "a `func_80105598` q\nq2\n", t_o, t_t)
    # MainGate_raise names 0x801009E0, not 0x80105598: kept as a conflict
    with pytest.raises(rm.Refused, match="still conflicts"):
        rm.resolve("docs/e.md", "a `func_80105598` x\n", "a `func_80105598` y\n", "a `MainGate_raise` x\n", t_o, t_t)
    assert rm.token_line("a func_80105598 b", "a MainGate_finish b", rm.addresses(t_o, t_t)) == "a MainGate_finish b"
    assert rm.token_line("a func_80105598 b", "a MainGate_raise b", rm.addresses(t_o, t_t)) is None


# --- symbols files after a union --------------------------------------------------------------------------------------------------

def test_symbols_dedup_drops_exact_duplicate_rows(tmp_path):
    """t202: a union of two sides holding one row at different places left 85 exact duplicates (splat: Duplicate symbol)."""
    p = tmp_path / "symbols.us.main.txt"
    p.write_text(HDR + fn("Cd_read", 0x80012000) + fn("Cd_seek", 0x80012100) + "\n" + fn("Cd_read", 0x80012000))
    assert rm.main(["--symbols", str(p)]) == 0
    assert p.read_text() == HDR + fn("Cd_read", 0x80012000) + fn("Cd_seek", 0x80012100) + "\n"


@pytest.mark.parametrize("extra", [fn("Cd_read", 0x80012300), fn("Cd_other", 0x80012000), "Cd_read = 0x80012000; // type:data\n"])
def test_symbols_dedup_refuses_a_name_or_address_with_two_values(tmp_path, extra):
    p = tmp_path / "symbols.us.main.txt"
    text = HDR + fn("Cd_read", 0x80012000) + fn("Cd_read", 0x80012000) + extra
    p.write_text(text)
    assert rm.main(["--symbols", str(p)]) == 1
    assert p.read_text() == text


# --- refusals of resolve(), with hand-made rename tables ------------------------------------------------------------------------

def table(unit, base, side):
    """tables()-shaped {unit: (base names, side names, map)} from {address: name} dicts."""
    mp = {}
    for a, n in side.items():
        old = base.get(a, "func_%08X" % a)
        if old != n:
            mp[old] = (n, a)
    return {unit: (dict(base), dict(side), mp)}


def test_one_old_name_renamed_two_ways_is_refused():
    t_o = table("main", {}, {0x80012000: "Cd_read"})
    t_t = table("main", {}, {0x80012000: "Cd_get"})
    with pytest.raises(rm.Refused, match="main:func_80012000 renamed to Cd_read on ours and Cd_get on theirs"):
        rm.resolve("docs/hard.md", "func_80012000 a\n", "Cd_read b\n", "Cd_get a\n", t_o, t_t)


def test_a_clash_whose_old_name_is_gone_from_this_file_is_still_refused():
    """m7-renamemerge1fix: the clash refuses even when this file holds only the new spellings (two names for one address)."""
    t_o = table("main", {}, {0x80012000: "Cd_read", 0x80013000: "Gpu_x"})
    t_t = table("main", {}, {0x80012000: "Cd_get"})
    with pytest.raises(rm.Refused, match="main:func_80012000 renamed to Cd_read on ours and Cd_get on theirs"):
        rm.resolve("docs/hard.md", "func_80013000 a\nz\n", "Gpu_x a\nz\n", "func_80013000 a\nzz\n", t_o, t_t)


def test_the_reviews_probe_two_spellings_in_separate_hunks_is_refused():
    """The review's probe: each side spells 0x80012000 its own way in its own hunk, beside a conflicting edit to a renamed line."""
    t_o = table("main", {}, {0x80012000: "Cd_read", 0x80013000: "Gpu_x"})
    t_t = table("main", {}, {0x80012000: "Cd_get"})
    base = "a\nb\nc\nfunc_80013000 d\ne\nf\ng\n"
    ours = "Cd_read\nb\nc\nGpu_x d\ne\nf\ng\n"
    theirs = "a\nb\nc\nfunc_80013000 dd\ne\nf\nCd_get\n"
    with pytest.raises(rm.Refused, match="renamed to Cd_read on ours and Cd_get on theirs"):
        rm.resolve("docs/hard.md", base, ours, theirs, t_o, t_t)


def test_two_old_names_renamed_to_one_new_name_are_refused():
    """Ours names 0x80012000 Cd_x, theirs names 0x80013000 Cd_x: refused even when neither text holds either name."""
    t_o = table("main", {}, {0x80012000: "Cd_x"})
    t_t = table("main", {}, {0x80013000: "Cd_x"})
    with pytest.raises(rm.Refused, match="main:func_80012000 and main:func_80013000 both renamed to Cd_x"):
        rm.resolve("docs/hard.md", "a\nz\n", "a\nz\n", "a\nzz\n", t_o, t_t)


def test_a_new_name_with_another_meaning_on_the_other_side_is_refused():
    """Ours names 0x80012000 Cd_read; theirs' text already calls 0x80013000 Cd_read (both maps: the map clash refuses it first)."""
    t_o = table("main", {}, {0x80012000: "Cd_read"})
    t_t = table("main", {}, {0x80013000: "Cd_read"})
    with pytest.raises(rm.Refused, match="main:func_80012000 and main:func_80013000 both renamed to Cd_read"):
        rm.resolve("docs/hard.md", "func_80012000 func_80013000\n", "Cd_read func_80013000 x\n", "func_80012000 Cd_read\n", t_o, t_t)


def test_a_new_name_that_was_an_old_name_in_the_base_is_refused():
    """Ours reuses a name the base gives another address that theirs still uses: theirs' map would turn ours' new name over again."""
    t_o = table("main", {0x80013000: "Cd_read"}, {0x80012000: "Cd_read", 0x80013000: "Cd_old"})
    t_t = table("main", {0x80013000: "Cd_read"}, {0x80013000: "Cd_read"})
    with pytest.raises(rm.Refused, match="which names 0x80013000"):
        rm.resolve("docs/hard.md", "func_80012000 Cd_read\n", "Cd_read Cd_old x\n", "func_80012000 Cd_read y\n", t_o, t_t)


def test_the_same_rename_on_both_sides_is_fine():
    t = table("main", {}, {0x80012000: "Cd_read"})
    assert rm.resolve("docs/hard.md", "func_80012000\nz\n", "Cd_read\nz\n", "Cd_read\nzz\n", t, t) == "Cd_read\nzz\n"


def test_a_normalisation_that_changes_more_than_the_map_is_refused(monkeypatch):
    """The sanity check, apart from the regex: a normalisation that rewrote anything but whole renames is refused."""
    t_o = table("main", {}, {0x80012000: "Cd_read"})
    real = rm.apply
    monkeypatch.setattr(rm, "apply", lambda text, maps: real(text, maps).replace("keep", "kept"))
    with pytest.raises(rm.Refused, match="changed more than whole map renames"):
        rm.resolve("docs/hard.md", "func_80012000 keep\n", "Cd_read keep\n", "func_80012000 keep x\n", t_o, {})


@pytest.mark.parametrize("path", ["docs/claims.md", "docs/naming.md", "docs/naming-log.md", "docs/naming/st05.md",
                                  "docs/naming-log/main-80010000.md", MAIN, "src/pc/functest/wraps.c",
                                  "docs/commands.md", "docs/commands/release.md", "docs/pc-playthrough.md"])
def test_owned_files_are_refused(path):
    with pytest.raises(rm.Refused, match="belongs to another resolver"):
        rm.resolve(path, "", "", "", {}, {})


# --- the name forms ---------------------------------------------------------------------------------------------------------

def test_name_forms():
    maps = {"main": {"func_80012000": "Cd_read"}, "st1d": {"func_80012000": "Stg_x"}}
    text = ("func_80012000 main:func_80012000 st1d_func_80012000 st1d:func_80012000 x_func_80012000 func_800120001 "
            "st05:func_80012000 xst1d_func_80012000")
    assert rm.apply(text, maps) == ("Cd_read main:Cd_read st1d_Stg_x st1d:Stg_x x_func_80012000 func_800120001 "
                                    "st05:func_80012000 xst1d_func_80012000")
    assert rm.sane(text, rm.apply(text, maps), maps)
    assert not rm.sane("func_80012000x", "Cd_readx", maps)


def test_tables_read_units_and_skip_psyq(repo):
    r, _ = repo
    write(r, {"config/symbols.us.main.psyq.txt": HDR + fn("CdInit", 0x80090000)})
    git(r, "commit", "-qm", "psyq")
    mb = git(r, "rev-parse", "HEAD")
    write(r, {"config/symbols.us.main.extern.txt": fn("Zz_overlay", 0x80100100),
              MAIN: HDR + fn("Cd_read", 0x80012000), ST1D: HDR + fn("Stg_x", 0x8010EB88),
              "config/symbols.us.main.psyq.txt": HDR + fn("CdInit2", 0x80090000)})
    git(r, "commit", "-qm", "side")
    cwd = os.getcwd()
    os.chdir(r)
    try:
        t = rm.tables(mb, "HEAD")
    finally:
        os.chdir(cwd)
    assert set(t) == {"main", "main.extern", "st1d"}
    assert t["main"][2] == {"func_80012000": ("Cd_read", 0x80012000)}
    assert t["main.extern"][2] == {"func_80100100": ("Zz_overlay", 0x80100100)}
    with pytest.raises(rm.Refused, match="external overlay alias"):
        rm.resolve("src/ovl/st05/title_intro_raid_scenes.c", "", "", "", t, {})
    assert t["st1d"][2] == {"func_8010EB88": ("Stg_x", 0x8010EB88)}


# --- m7-renamemerge2fix: the four review findings ------------------------------------------------------------------------------

def overlap_tables():
    """st1a and st1b both use 0x801xxxxx: Stage_step is st1a's 0x80101000 and st1b's 0x80100000."""
    t_o = {**table("st1a", {0x80101000: "Stage_step"}, {0x80101000: "Stage_step"}),
           **table("st1b", {0x80100000: "Stage_step"}, {0x80100000: "Stage_step"})}
    return t_o, dict(t_o)


def test_token_pair_is_looked_up_in_its_qualified_unit():
    """Review P2 #1: `st1a:func_80100000` against `st1a:Stage_step` is refused: Stage_step is st1b's at that address, not st1a's."""
    t_o, t_t = overlap_tables()
    with pytest.raises(rm.Refused, match="still conflicts"):
        rm.resolve("docs/e.md", "see `st1a:func_80100000` x\n", "see `st1a:Stage_step` x\n", "see `st1a:func_80100000` y\n",
                   t_o, t_t)
    at = rm.addresses(t_o, t_t)
    assert rm.token_line("st1a:func_80100000", "st1a:Stage_step", at) is None
    assert rm.token_line("st1b:func_80100000", "st1b:Stage_step", at) == "st1b:Stage_step"
    assert rm.token_line("st1a_func_80100000", "st1a_Stage_step", at) is None
    assert rm.token_line("st1b_func_80100000", "st1b_Stage_step", at) == "st1b_Stage_step"
    assert rm.token_line("st1c:func_80100000", "st1c:Stage_step", at) is None  # a unit without a symbols file


def test_token_pair_in_a_per_unit_list_uses_the_lists_unit():
    t_o, t_t = overlap_tables()
    at = rm.addresses(t_o, t_t)
    x, y = '    "func_80100000", "a",', '    "Stage_step", "a",'
    assert rm.token_line(x, y, at, [(0, len(x), "st1a")]) is None
    assert rm.token_line(x, y, at, [(0, len(x), "st1b")]) == y
    merged = lambda u: (f'L = [("{u}", [\n' + "<" * rm.MARK + " ours\n" + x + "\n" + "=" * rm.MARK + "\n" + y + "\n"  # noqa: E731
                        + ">" * rm.MARK + " theirs\n" + "])]\n")
    assert rm.token_pass(merged("st1a"), at) is None
    assert rm.token_pass(merged("st1b"), at) == '[("st1b", [\n'.join(["L = ", y + "\n])]\n"])


def test_bare_token_pair_whose_unit_is_ambiguous_is_refused():
    """A bare pair: Stage_step is at 0x80100000 in st1b only, but st1a holds Stage_step elsewhere: ambiguous, refused; so is an
    address another unit names otherwise."""
    t_o, t_t = overlap_tables()
    at = rm.addresses(t_o, t_t)
    assert rm.token_line("a func_80100000 b", "a Stage_step b", at) is None
    t2 = {**table("st1a", {0x80100000: "Gate_open"}, {0x80100000: "Gate_open"}),
          **table("st1b", {0x80100000: "Stage_step"}, {0x80100000: "Stage_step"})}
    assert rm.token_line("a func_80100000 b", "a Stage_step b", rm.addresses(t2)) is None
    t3 = table("st1b", {0x80100000: "Stage_step"}, {0x80100000: "Stage_step"})
    assert rm.token_line("a func_80100000 b", "a Stage_step b", rm.addresses(t3)) == "a Stage_step b"


def test_a_new_name_held_bare_in_the_other_sides_per_unit_list_is_refused():
    """Review P2 #2: ours drops Existing's row and gives the name to Old's address; theirs' list still holds both names."""
    t_o = table("st1a", {0x80101000: "Old", 0x80102000: "Existing"}, {0x80101000: "Existing"})
    t_t = table("st1a", {0x80101000: "Old", 0x80102000: "Existing"}, {0x80101000: "Old", 0x80102000: "Existing"})
    lst = 'L = [("st1a", [{}])]\n'
    base = lst.format('"Old", "Existing"')
    with pytest.raises(rm.Refused, match="names 0x80102000"):
        rm.resolve("tools/pc/configure_pc.py", base, lst.format('"Existing"'), lst.format('"Old", "Existing", "x"'), t_o, t_t)
    assert rm.occurs(base, "st1a", "Existing") and not rm.occurs(base, "st1b", "Existing")
    assert not rm.occurs('L = [("st1a", ["prefix Existing"])]\n', "st1a", "Existing")


def test_only_complete_string_elements_are_renamed():
    """Review P2 #3: a quoted fragment inside a longer string is not an element; escapes and comments are parsed."""
    maps = {"st1a": {"Old": "Existing"}}
    text = '("st1a", ["prefix \'Old\' suffix", "Old", \'a\\\'Old\', "x\\"Old\\"",  # it\'s "Old"\n "Old"])'
    out = rm.apply(text, maps)
    assert out == '("st1a", ["prefix \'Old\' suffix", "Existing", \'a\\\'Old\', "x\\"Old\\"",  # it\'s "Old"\n "Existing"])'
    assert rm.sane(text, out, maps)
    bad = text.replace("prefix 'Old'", "prefix 'Existing'").replace('", "Old"', '", "Existing"', 1)
    assert not rm.sane(text, bad, maps)
    with pytest.raises(rm.Refused, match="unterminated"):
        rm.apply('("st1a", ["Old])', maps)


def test_symbols_dedup_keeps_rows_differing_in_trailing_whitespace(tmp_path):
    """Review P3 #4: only the line terminator is ignored: a row with trailing blanks is another row and meets the name check."""
    p = tmp_path / "symbols.us.main.txt"
    text = HDR + fn("Cd_read", 0x80012000) + fn("Cd_read", 0x80012000).replace("\n", " \t\n")
    p.write_text(text)
    assert rm.main(["--symbols", str(p)]) == 1
    assert p.read_text() == text
    p.write_text(HDR + fn("Cd_read", 0x80012000) + fn("Cd_read", 0x80012000).replace("\n", "\r\n"))
    assert rm.main(["--symbols", str(p)]) == 0  # the terminator alone differs: an exact duplicate


def test_an_explicit_qualifier_in_a_list_wins_over_the_lists_unit():
    """Review P2 #1 (m7-renamemerge2fix2): `"st1b:func_80100000"` inside an st1a list is st1b's; Stage_step is st1b's at another
    address, so the pair is refused although st1a has Stage_step at 0x80100000."""
    t = {**table("st1a", {0x80100000: "Stage_step"}, {0x80100000: "Stage_step"}),
         **table("st1b", {0x80101000: "Stage_step"}, {0x80101000: "Stage_step"})}
    at = rm.addresses(t)
    x, y = '    "st1b:func_80100000",', '    "st1b:Stage_step",'
    assert rm.token_line(x, y, at, [(0, len(x), "st1a")]) is None
    x2, y2 = '    "st1b_func_80100000",', '    "st1b_Stage_step",'
    assert rm.token_line(x2, y2, at, [(0, len(x2), "st1a")]) is None
    # the qualifier is what counts: an st1b address in an st1a list is taken, and a bare one there stays st1a's
    assert rm.token_line(x.replace("80100000", "80101000"), y, at, [(0, len(x), "st1a")]) == y
    assert rm.token_line('    "func_80100000",', '    "Stage_step",', at, [(0, 20, "st1a")]) == '    "Stage_step",'
    merged = ('L = [("st1a", [\n' + "<" * rm.MARK + " ours\n" + x + "\n" + "=" * rm.MARK + "\n" + y + "\n"
              + ">" * rm.MARK + " theirs\n" + "])]\n")
    assert rm.token_pass(merged, at) is None


def test_a_bare_pair_in_a_list_whose_unit_has_no_table_is_refused():
    """Review P2 #1: an st1c list (no symbols file) keeps its unit; the sole st1a match does not resolve the pair."""
    t = table("st1a", {0x80100000: "Stage_step"}, {0x80100000: "Stage_step"})
    at = rm.addresses(t)
    x, y = '    "func_80100000",', '    "Stage_step",'
    assert rm.token_line(x, y, at) == y  # bare, outside a list: the one unit naming it
    assert rm.token_line(x, y, at, [(0, len(x), "st1c")]) is None
    merged = lambda u: ('L = [("' + u + '", [\n' + "<" * rm.MARK + " ours\n" + x + "\n" + "=" * rm.MARK + "\n" + y  # noqa: E731
                        + "\n" + ">" * rm.MARK + " theirs\n" + "])]\n")
    assert rm.token_pass(merged("st1c"), at) is None
    assert rm.token_pass(merged("st1a"), at) == 'L = [("st1a", [\n' + y + "\n])]\n"


def test_the_token_fallback_refuses_a_name_inside_a_longer_string():
    """Review P2 #2: inside a list only a complete string element is a pair."""
    t = table("st1a", {0x80100000: "Stage_step"}, {0x80100000: "Stage_step"})
    at = rm.addresses(t)
    x, y = '    "prefix func_80100000 suffix",', '    "prefix Stage_step suffix",'
    assert rm.token_line(x, y, at, [(0, len(x), "st1a")]) is None
    merged = ('L = [("st1a", [\n' + "<" * rm.MARK + " ours\n" + x + "\n" + "=" * rm.MARK + "\n" + y + "\n"
              + ">" * rm.MARK + " theirs\n" + "])]\n")
    assert rm.token_pass(merged, at) is None
    # adjacent literals in the fallback: refused too
    x3, y3 = '    "func_80100000" "_s",', '    "Stage_step" "_s",'
    assert rm.token_line(x3, y3, at, [(0, len(x3), "st1a")]) is None


@pytest.mark.parametrize("body", ['"Old" "_suffix", "Old"', '"Old",\n "_suffix" "Old"', '"Old", r"Old"', '"Old", """Old"""',
                                  '"Old", Old', '"Old", ["Old"]', '"Old",, "Old"'])
def test_list_syntax_the_scanner_cannot_read_is_refused(body):
    """Review P2 #2: adjacent literals (one element `"Old_suffix"` to Python) and other list syntax are refused, in apply(),
    sane(), occurs() and the resolver."""
    maps = {"st1a": {"Old": "Existing"}}
    text = '("st1a", [' + body + '])'
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.apply(text, maps)
    t_o = table("st1a", {0x80101000: "Old"}, {0x80101000: "Existing"})
    t_t = table("st1a", {0x80101000: "Old"}, {0x80101000: "Old"})
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.resolve("tools/pc/configure_pc.py", text, text, text + "\n", t_o, t_t)


@pytest.mark.parametrize("unit", ["main", "st1c"])
def test_main_and_tableless_lists_keep_adjacent_literals(unit):
    """Review P2 (m7-renamemerge2fix3): with an active main map, a `main` list or a list of a unit without a table holding
    `"func_80012345" "_suffix"` (one element `func_80012345_suffix` to Python) is refused, never rewritten, in apply(), sane()
    and the resolver."""
    maps = {"main": {"func_80012345": "Main_step"}}
    text = 'x = func_80012345\nL = [("' + unit + '", ["func_80012345" "_suffix"])]\n'
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.apply(text, maps)
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.sane(text, text.replace("func_80012345", "Main_step"), maps)
    t_o = table("main", {0x80012345: "func_80012345"}, {0x80012345: "Main_step"})
    t_t = table("main", {0x80012345: "func_80012345"}, {0x80012345: "func_80012345"})
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.resolve("tools/pc/configure_pc.py", text, text, text + "\n", t_o, t_t)


@pytest.mark.parametrize("unit", ["main", "st1c"])
def test_main_and_tableless_lists_rename_whole_elements_only(unit):
    """m7-renamemerge2fix3: a main list renames whole elements of main's map only; a tableless unit's list is left intact; a
    longer string holding the name is left intact in both."""
    maps = {"main": {"func_80012345": "Main_step"}}
    text = 'x = func_80012345\nL = [("' + unit + '", ["func_80012345", "func_80012345_suffix", "a func_80012345"])]\n'
    out = rm.apply(text, maps)
    el = "Main_step" if unit == "main" else "func_80012345"
    assert out == 'x = Main_step\nL = [("' + unit + '", ["' + el + '", "func_80012345_suffix", "a func_80012345"])]\n'
    assert rm.sane(text, out, maps)
    assert not rm.sane(text, out.replace('"a func_80012345"', '"a Main_step"'), maps)
    if unit == "st1c":
        assert not rm.sane(text, out.replace('["func_80012345"', '["Main_step"'), maps)


# --- m7-checkhard4 #4 (swfix m7-renamemerge2fix3 review P2, carried): a `#` comment and a newline between the tuple's comma and
# the list's `[` still open a per-unit list, through the production entry point (mergetip.sh) and the in-memory checks ---------

COMMENTED = 'x = func_80012345\nL = [("{unit}", # symbols for this unit\n     [{body}])]\n'


@pytest.mark.parametrize("unit", ["main", "st1c"])
def test_commented_opener_with_adjacent_literals_is_refused_through_mergetip(repo, unit):
    """The carried probe: both sides rename func_80012345 to Main_step (main's table, the `x =` line); ours also renames the
    adjacent-literal element, theirs adds an element on that line. Raw Git conflicts; the resolver must leave it open, never
    merge `"Main_step" "_suffix"` (one element `func_80012345_suffix` to Python)."""
    r, fake = repo
    path = "tools/pc/configure_pc.py"
    body = '"func_80012345" "_suffix"'
    base = COMMENTED.format(unit=unit, body=body)
    renamed = base.replace("x = func_80012345", "x = Main_step")
    table = HDR + fn("Main_step", 0x80012345)
    tip = history(r, {path: base},
                  {MAIN: table, path: renamed.replace(body, '"Main_step" "_suffix"')},
                  {MAIN: table, path: renamed.replace(body, body + ', "Other"')})
    res = mergetip(r, fake, tip)
    assert_open(r, res, path)


def test_commented_opener_lists_are_found_and_checked():
    """The in-memory side: list_spans() finds the body after a comment and a newline; apply() renames a whole element there
    and refuses adjacent literals; sane() refuses a rewrite of a part of an adjacent literal."""
    maps = {"main": {"func_80012345": "Main_step"}}
    text = COMMENTED.format(unit="main", body='"func_80012345", "func_80012345_suffix"')
    assert [u for _a, _b, u in rm.list_spans(text)] == ["main"]
    out = rm.apply(text, maps)
    assert out == 'x = Main_step\nL = [("main", # symbols for this unit\n     ["Main_step", "func_80012345_suffix"])]\n'
    assert rm.sane(text, out, maps)
    bad = COMMENTED.format(unit="main", body='"func_80012345" "_suffix"')
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.apply(bad, maps)
    with pytest.raises(rm.Refused, match="cannot read"):
        rm.sane(bad, bad.replace("func_80012345", "Main_step"), maps)
    # a comment before the unit's string and before the comma open the list too
    for opener in ('(  # unit\n "main"  # name\n , [', '("main"\n,\n# c\n['):
        assert [u for _a, _b, u in rm.list_spans(opener + '"a"])')] == ["main"]
