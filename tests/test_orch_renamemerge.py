"""tools/orch/renamemerge.py and its mergetip.sh step (m7-renamemerge1): a conflict that is only the two sides' renames is merged on
renamed texts; every refusal leaves Git's conflict open. Tmp git repos, fake build tools (configure.py, ninja and make are no-ops)."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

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
    for f in ("mergetip.sh", "mergetests.py", "symmerge.py", "renamemerge.py"):
        shutil.copyfile(ROOT / "tools/orch" / f, r / "tools/orch" / f)
    (r / ".venv/bin").mkdir(parents=True)
    (r / ".venv/bin/python").symlink_to(sys.executable)
    (r / "configure.py").write_text("")
    (r / ".gitignore").write_text(".venv/\n.team/\n")
    (r / "config").mkdir()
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
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", path)
    assert "<<<<<<<" in (r / path).read_text()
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
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", "docs/hard.md")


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
    assert (r / ".git/MERGE_HEAD").exists() and git(r, "ls-files", "-u", "docs/link")
    assert link.is_symlink() and os.readlink(link) == "Cd_read.txt"
    assert (r / "docs/Cd_read.txt").read_text() == "keep\n"
    assert "renamemerge: docs/link resolved" not in (r / ".team/orch/mergetip.log").read_text()


def test_the_renamed_link_targets_would_merge_cleanly():
    """The symlink test's three link targets do merge cleanly once renamed, so only the stage check keeps that conflict open."""
    t = table("main", {}, {0x80012000: "Cd_read"})
    assert rm.resolve("docs/link", "func_80012000.txt", "Cd_read.txt", "func_80012000.txt2", t, {}) == "Cd_read.txt2"


def test_two_merge_bases_are_refused(repo):
    """Criss-cross history: the index base is a virtual one, so the step refuses."""
    r, fake = repo
    write(r, {"docs/hard.md": "| func_80012000 | x |\n"})
    git(r, "commit", "-qm", "base")
    git(r, "checkout", "-q", "-b", "lane")
    write(r, {"lane.txt": "1\n"})
    git(r, "commit", "-qm", "l1")
    git(r, "checkout", "-q", "master")
    write(r, {"master.txt": "1\n"})
    git(r, "commit", "-qm", "m1")
    m1 = git(r, "rev-parse", "HEAD")
    git(r, "merge", "-q", "--no-edit", "lane")
    git(r, "checkout", "-q", "lane")
    git(r, "merge", "-q", "--no-edit", m1)
    write(r, {"docs/hard.md": "| func_80012000 | theirs |\n"})
    git(r, "commit", "-qm", "l2")
    tip = git(r, "rev-parse", "HEAD")
    git(r, "checkout", "-q", "master")
    write(r, {MAIN: HDR + fn("Cd_read", 0x80012000), "docs/hard.md": "| Cd_read | x |\n"})
    git(r, "commit", "-qm", "m2")
    res = mergetip(r, fake, tip)
    assert_open(r, res, "docs/hard.md", "m2")
    assert "2 merge bases" in (r / ".team/orch/mergetip.log").read_text()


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


@pytest.mark.parametrize("path", ["docs/claims.md", "docs/naming.md", "docs/naming-log.md", MAIN, "src/pc/functest/wraps.c",
                                  "docs/commands.md", "docs/pc-playthrough.md"])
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
    write(r, {MAIN: HDR + fn("Cd_read", 0x80012000), ST1D: HDR + fn("Stg_x", 0x8010EB88),
              "config/symbols.us.main.psyq.txt": HDR + fn("CdInit2", 0x80090000)})
    git(r, "commit", "-qm", "side")
    cwd = os.getcwd()
    os.chdir(r)
    try:
        t = rm.tables(mb, "HEAD")
    finally:
        os.chdir(cwd)
    assert set(t) == {"main", "st1d"}
    assert t["main"][2] == {"func_80012000": ("Cd_read", 0x80012000)}
    assert t["st1d"][2] == {"func_8010EB88": ("Stg_x", 0x8010EB88)}
