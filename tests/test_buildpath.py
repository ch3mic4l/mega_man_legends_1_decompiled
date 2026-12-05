"""tools/pc/buildpath.py, the one confinement rule of every output path (redux_* runners, cd_check and the wrappers built on it):
the lexical spelling is judged, every existing component from build/ down is lstat-ed, a symbolic link is refused (to a place inside
build/ as much as to one outside) before anything is written or any subprocess starts. All mocked: no Redux, no game data."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import buildpath  # noqa: E402
import cd_check  # noqa: E402
import redux_fncov  # noqa: E402
import redux_libcard  # noqa: E402
import redux_libcd  # noqa: E402
import redux_libgpu  # noqa: E402
import redux_libsnd  # noqa: E402
import redux_otmap  # noqa: E402
import redux_vram  # noqa: E402
import redux_gtemat  # noqa: E402

RUNNERS = [redux_libgpu, redux_libcd, redux_libsnd, redux_fncov, redux_vram, redux_gtemat, redux_otmap]


@pytest.fixture
def tree(tmp_path):
    """tmp/build/pc/{real,alias -> real,out -> ../elsewhere} and tmp/elsewhere."""
    build = tmp_path / "build"
    (build / "pc" / "real").mkdir(parents=True)
    (build / "pc" / "alias").symlink_to(build / "pc" / "real")
    (tmp_path / "elsewhere").mkdir()
    (build / "pc" / "out").symlink_to(tmp_path / "elsewhere")
    return build


def test_the_helper_judges_the_spelling(tree, tmp_path):
    ok = buildpath.under_build(tree / "pc" / "real" / "x" / "y.log", "--out", build=tree)
    assert ok == tree / "pc" / "real" / "x" / "y.log"                       # missing components are fine
    for bad, text in ((tmp_path, "not under"), (tree, "not under"), (tmp_path / "elsewhere" / "x", "not under"),
                      (tree / "pc" / ".." / "x", "`..`"),
                      (tree / "pc" / "alias", "symbolic link"), (tree / "pc" / "alias" / "x", "symbolic link"),
                      (tree / "pc" / "out" / "x" / "y", "symbolic link")):
        with pytest.raises(buildpath.BuildPathError, match=text):
            buildpath.under_build(bad, "--out", build=tree)


def test_a_link_to_a_file_and_a_dangling_link_are_refused(tree):
    (tree / "pc" / "real" / "f").write_text("x")
    (tree / "pc" / "flink").symlink_to(tree / "pc" / "real" / "f")
    (tree / "pc" / "dangling").symlink_to(tree / "pc" / "nowhere")
    for bad in (tree / "pc" / "flink", tree / "pc" / "dangling", tree / "pc" / "dangling" / "x"):
        with pytest.raises(buildpath.BuildPathError, match="symbolic link"):
            buildpath.under_build(bad, build=tree)


def test_a_linked_build_directory_is_refused(tmp_path):
    (tmp_path / "real-build" / "pc").mkdir(parents=True)
    (tmp_path / "build").symlink_to(tmp_path / "real-build")
    with pytest.raises(buildpath.BuildPathError, match="symbolic link"):
        buildpath.under_build(tmp_path / "build" / "pc" / "x", "--out", build=tmp_path / "build")


def test_the_error_class_and_the_prefix_are_the_callers(tree):
    class Mine(Exception):
        pass
    with pytest.raises(Mine, match=r"^--out .*alias is a symbolic link|^--out .*alias: .*symbolic link"):
        buildpath.under_build(tree / "pc" / "alias", "--out", build=tree, error=Mine)
    with pytest.raises(Mine) as e:
        buildpath.under_build(tree / "pc" / "alias", build=tree, error=Mine)
    assert str(e.value).startswith(str(tree / "pc" / "alias"))


@pytest.mark.parametrize("mod", RUNNERS, ids=lambda m: m.__name__)
def test_each_runner_refuses_a_linked_component(mod, tree, monkeypatch):
    """Every runner's under_build (and checked_destination, where it has one) is the shared rule: a link to a place inside build/
    and one to the outside are both refused with the tool's own SetupError; a plain path passes and is returned as spelled."""
    monkeypatch.setattr(mod, "BUILD", tree)
    assert mod.under_build(tree / "pc" / "real" / "o", "--out") == tree / "pc" / "real" / "o"
    for bad in (tree / "pc" / "alias", tree / "pc" / "alias" / "o", tree / "pc" / "out", tree / "pc" / "out" / "o" / "p"):
        with pytest.raises(mod.SetupError, match="symbolic link"):
            mod.under_build(bad, "--out")
        if hasattr(mod, "checked_destination"):
            with pytest.raises(mod.SetupError, match="symbolic link"):
                mod.checked_destination(bad, "--log")
    with pytest.raises(mod.SetupError, match="not under"):
        mod.under_build(tree.parent / "elsewhere" / "o", "--out")
    with pytest.raises(mod.SetupError, match="`..`"):
        mod.under_build(tree / "pc" / ".." / "o", "--out")


CLI = {      # module -> extra argv that gets main() as far as the --out check (other inputs are named, not read)
    "redux_libgpu": [], "redux_libcd": [], "redux_vram": [], "redux_gtemat": [], "redux_otmap": [],
    "redux_libsnd": [], "redux_fncov": [],
}


def linked_out_case(mod, cue=ROOT / "build/us/MML.cue"):
    needs_disc = mod in (redux_libsnd, redux_fncov, redux_otmap)
    return pytest.param(mod, id=mod.__name__, marks=pytest.mark.skipif(
        needs_disc and not cue.is_file(),
        reason="runner checks the disc image cue before --out; requires make disc"))


def test_linked_out_disc_marker(tmp_path):
    cue = tmp_path / "MML.cue"
    assert linked_out_case(redux_libsnd, cue).marks[0].args == (True,)
    assert linked_out_case(redux_vram, cue).marks[0].args == (False,)
    cue.write_text("synthetic presence marker")
    assert linked_out_case(redux_libsnd, cue).marks[0].args == (False,)


@pytest.mark.parametrize("mod", [linked_out_case(m) for m in RUNNERS])
@pytest.mark.parametrize("via", ["alias", "out"])
def test_each_runner_stops_at_a_linked_out_before_anything_runs(mod, via, tree, monkeypatch, capsys):
    """--out reached through a link (inside build/ or to the outside): exit 2, the symbolic-link message, no subprocess, nothing
    created behind the link."""
    redux = tree.parent / "fake-redux"
    redux.write_text("")
    redux.chmod(0o755)
    monkeypatch.setattr(mod, "BUILD", tree)

    def boom(*a, **k):
        raise AssertionError("a subprocess was started")
    monkeypatch.setattr(subprocess, "Popen", boom)
    monkeypatch.setattr(subprocess, "run", boom)
    target = tree / "pc" / via / "sub"
    argv = ["--out", str(target), "--redux", str(redux)] + CLI[mod.__name__]
    if mod is redux_vram:
        argv += ["--exporter", str(redux)]
    rc = mod.main(argv)
    err = capsys.readouterr().err
    assert rc == 2 and "symbolic link" in err, err
    assert not (tree / "pc" / "real" / "sub").exists() and list((tree.parent / "elsewhere").iterdir()) == []


def test_cd_check_refuses_a_linked_component(tree, tmp_path):
    root = tmp_path
    assert cd_check.under_build("build/pc/real/cd", root) == tree / "pc" / "real" / "cd"
    assert cd_check.under_build(tree / "pc" / "real" / "cd", root) == tree / "pc" / "real" / "cd"
    for bad in ("build/pc/alias", "build/pc/alias/cd", "build/pc/out/cd"):
        with pytest.raises(cd_check.SetupError, match="symbolic link"):
            cd_check.under_build(bad, root)
        with pytest.raises(cd_check.SetupError, match="symbolic link"):
            cd_check.open_log(bad + "/x.log", root)
    for bad, text in (("elsewhere/cd", "not under"), ("build/../x", "`..`"), ("/tmp/x", "not under")):
        with pytest.raises(cd_check.SetupError, match=text):
            cd_check.under_build(bad, root)
    assert list((tmp_path / "elsewhere").iterdir()) == []


def test_cd_check_main_stops_at_a_linked_out(tree, tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(cd_check, "ROOT", tmp_path)

    def boom(*a, **k):
        raise AssertionError("a subprocess was started")
    monkeypatch.setattr(subprocess, "Popen", boom)
    monkeypatch.setattr(subprocess, "run", boom)
    rc = cd_check.main(["--out", "build/pc/out/cd", "--no-build"])
    assert rc == 2 and "symbolic link" in capsys.readouterr().out
    assert list((tmp_path / "elsewhere").iterdir()) == []


# --- r2: the preflight. Every output a run will write (derived directories and final files, --log/--json, the scratch parent) is
# judged before the first directory is created, file written or subprocess started ---------------------------------------------

import os  # noqa: E402

import redux_gte  # noqa: E402

TOOLS = {
    # module, the final files under --out, and how --log is spelled (fncov writes FILE.<pass>)
    "redux_libgpu": dict(mod=redux_libgpu, finals=["main.log", "main.bios"], log=None),
    "redux_libcd": dict(mod=redux_libcd, finals=["main.log", "main.bios"], log=None),
    "redux_libcard": dict(mod=redux_libcard, finals=["present.log", "present.bios"], log=None),
    "redux_libsnd": dict(mod=redux_libsnd, finals=["libsnd.log", "libsnd.json"], log="--log"),
    "redux_fncov": dict(mod=redux_fncov, finals=["pass0.log"], log="--log", log_suffix=".0"),
    "redux_otmap": dict(mod=redux_otmap, finals=["otmap.log", "otmap.bios"], log="--log"),
    "redux_gtemat": dict(mod=redux_gtemat, finals=["gtemat.log", "gtemat.bios", "replay.in", "redux.out", "redux.bios"], log="--log"),
    "redux_vram": dict(mod=redux_vram, finals=["scenes.bin"], log="--log"),
    "redux_gte": dict(mod=redux_gte, finals=["vectors.bin", "ours.out", "redux.out", "redux.meta.json"], log="--log"),
}


def _argv(name, out, tmp):
    fake = tmp / "fake-bin"
    fake.write_text("")
    fake.chmod(0o755)
    cue, elf = tmp / "x.cue", tmp / "x.elf"
    cue.write_text("")
    elf.write_text("")
    base = ["--out", str(out), "--redux", str(fake)]
    if name in ("redux_libsnd", "redux_fncov", "redux_otmap"):
        base += ["--cue", str(cue), "--elf", str(elf)]
    if name == "redux_vram":
        base += ["--exporter", str(fake)]
    if name == "redux_gtemat":
        base += ["--count", "1"]
    if name == "redux_gte":
        base += ["--replay", str(fake), "--count", "50"]
    return base


@pytest.fixture
def world(tree, tmp_path, monkeypatch):
    """The tree plus a guard that fails on any subprocess; BUILD and the scratch parent of every tool point into it."""
    def boom(*a, **k):
        raise AssertionError("a subprocess was started")
    monkeypatch.setattr(subprocess, "Popen", boom)
    monkeypatch.setattr(subprocess, "run", boom)
    monkeypatch.setattr(redux_vram, "BUILD", tree)
    for spec in TOOLS.values():
        monkeypatch.setattr(spec["mod"], "BUILD", tree, raising=False)
        monkeypatch.setattr(spec["mod"], "SCRATCH_PARENT", tree / "pc" / f"{spec['mod'].__name__}-work")
    return tree


def _snapshot(root):
    return sorted((str(p), p.is_symlink(), p.read_bytes() if p.is_file() and not p.is_symlink() else None)
                  for p in Path(root).rglob("*"))


def _run(name, world, tmp_path, argv_extra=()):
    spec = TOOLS[name]
    out = world / "pc" / "real" / f"o-{name}"
    return spec, out, spec["mod"].main(_argv(name, out, tmp_path) + list(argv_extra))


def _target(kind, world, tmp_path):
    t = (world / "pc" / "real" / "sentinel") if kind == "inside" else (tmp_path / "elsewhere" / "sentinel")
    t.write_text("keep me\n")
    return t


CASES = [(n, f) for n, s in TOOLS.items() for f in s["finals"]]


@pytest.mark.parametrize("kind", ["inside", "outside", "hardlink"])
@pytest.mark.parametrize("name,final", CASES)
def test_a_linked_final_file_is_refused_before_anything_runs(name, final, kind, world, tmp_path, capsys):
    """Each tool's final output files (logs, JSON, vectors...) as a symbolic link to a file inside or outside build/, or as a second
    hard link: exit 2 naming the link, no subprocess, the target unchanged, nothing created (no scratch parent, no other output)."""
    spec = TOOLS[name]
    out = world / "pc" / "real" / f"o-{name}"
    out.mkdir()
    sentinel = _target("inside" if kind == "hardlink" else kind, world, tmp_path)
    if kind == "hardlink":
        os.link(sentinel, out / final)
    else:
        (out / final).symlink_to(sentinel)
    before = (_snapshot(world.parent / "elsewhere"), _snapshot(out), sentinel.read_bytes())
    rc = spec["mod"].main(_argv(name, out, tmp_path))
    err = capsys.readouterr()
    text = err.err + err.out
    assert rc == 2 and ("hard links" if kind == "hardlink" else "symbolic link") in text, text
    assert not spec["mod"].SCRATCH_PARENT.exists()
    assert (_snapshot(world.parent / "elsewhere"), _snapshot(out), sentinel.read_bytes()) == before


@pytest.mark.parametrize("kind", ["inside", "outside"])
@pytest.mark.parametrize("name", [n for n, s in TOOLS.items() if s["log"]])
def test_a_linked_log_is_refused_before_anything_runs(name, kind, world, tmp_path, capsys):
    """--log (fncov: FILE.<pass>) that is, or ends in, a symbolic link: the same refusal as for a final file."""
    spec = TOOLS[name]
    log = world / "pc" / "real" / f"{name}.redux.log"
    sentinel = _target(kind, world, tmp_path)
    (Path(str(log) + spec.get("log_suffix", ""))).symlink_to(sentinel)
    before = (_snapshot(world.parent / "elsewhere"), _snapshot(world / "pc" / "real"))
    rc = spec["mod"].main(_argv(name, world / "pc" / "real" / f"o-{name}", tmp_path) + [spec["log"], str(log)])
    text = capsys.readouterr().err + ""
    assert rc == 2 and "symbolic link" in text, text
    assert not spec["mod"].SCRATCH_PARENT.exists() and not (world / "pc" / "real" / f"o-{name}").exists()
    assert (_snapshot(world.parent / "elsewhere"), _snapshot(world / "pc" / "real")) == before


@pytest.mark.parametrize("kind", ["inside", "outside"])
@pytest.mark.parametrize("name", list(TOOLS))
def test_a_linked_scratch_parent_is_refused_before_anything_is_created(name, kind, world, tmp_path, capsys, monkeypatch):
    """The scratch parent reached through a link: refused in the preflight, so --out is not created either and no subprocess starts
    (before r2 a tool created --out, or ran its exporter, first)."""
    spec = TOOLS[name]
    dest = (world / "pc" / "real" / "scratch-target") if kind == "inside" else (tmp_path / "elsewhere" / "scratch-target")
    dest.mkdir()
    link = world / "pc" / "scratch-link"
    link.symlink_to(dest)
    monkeypatch.setattr(spec["mod"], "SCRATCH_PARENT", link / "work")
    before = (_snapshot(world.parent / "elsewhere"), _snapshot(world / "pc" / "real"))
    out = world / "pc" / "real" / f"o-{name}"
    rc = spec["mod"].main(_argv(name, out, tmp_path))
    text = capsys.readouterr().err
    assert rc == 2 and "symbolic link" in text, text
    assert not out.exists() and not (dest / "work").exists()
    assert (_snapshot(world.parent / "elsewhere"), _snapshot(world / "pc" / "real")) == before


@pytest.mark.parametrize("kind", ["inside", "outside"])
@pytest.mark.parametrize("sub", ["ours", "redux", "diff"])
def test_vram_refuses_a_linked_derived_directory(sub, kind, world, tmp_path, capsys):
    """OUT/ours (the exporter writes there), OUT/redux and OUT/diff (the comparison does) as links: refused before the exporter runs."""
    out = world / "pc" / "real" / "o-vram"
    out.mkdir()
    dest = (world / "pc" / "real" / "sub-target") if kind == "inside" else (tmp_path / "elsewhere" / "sub-target")
    dest.mkdir()
    (out / sub).symlink_to(dest)
    rc = redux_vram.main(_argv("redux_vram", out, tmp_path) + ["--keep-all"])
    assert rc == 2 and "symbolic link" in capsys.readouterr().err
    assert list(dest.iterdir()) == [] and not (world / "pc" / "vram-work").exists()


@pytest.mark.parametrize("kind", ["inside", "outside", "hardlink"])
@pytest.mark.parametrize("export,sub,fname", [
    (e, sub, f) for e in (True, False) for sub, f in (("ours", "0000.vram"), ("redux", "0000.vram"), ("redux", "0001.reads"),
                                                      ("diff", "0000-a-diff.png")) if e or sub != "ours"])    # --no-export: ours is an input
def test_vram_refuses_a_linked_file_among_the_generated_ones(export, sub, fname, kind, world, tmp_path, capsys, monkeypatch):
    """A file a subprocess or the comparison would write (the exporter's OUT/ours/NNNN.vram, OUT/redux/*, OUT/diff/*.png) that is a
    link or has a second name, also with --no-export (then scenes.bin is read, the stale files are still the hazard)."""
    out = world / "pc" / "real" / "o-vram"
    (out / sub).mkdir(parents=True)
    if not export:
        (out / "scenes.bin").write_bytes(redux_vram.write_scenes([redux_vram.Scene(n, 0, 0, b"") for n in "ab"]))
    sentinel = _target("inside" if kind == "hardlink" else kind, world, tmp_path)
    if kind == "hardlink":
        os.link(sentinel, out / sub / fname)
    else:
        (out / sub / fname).symlink_to(sentinel)

    def boom(*a, **k):
        raise AssertionError("Redux or the exporter started")
    monkeypatch.setattr(redux_vram, "run_redux", boom)
    monkeypatch.setattr(redux_vram, "run_exporter", boom)
    argv = _argv("redux_vram", out, tmp_path) + ["--keep-all"] + ([] if export else ["--no-export"])
    rc = redux_vram.main(argv)
    text = capsys.readouterr().err
    assert rc == 2 and ("hard links" if kind == "hardlink" else "symbolic link") in text, text
    assert sentinel.read_text() == "keep me\n" and not (world / "pc" / "vram-work").exists()


def _vram_run(world, tmp_path, monkeypatch, export, prepare=None, extra=()):
    """redux_vram.main on two scenes with Redux and the exporter faked (the exporter writes OUT/ours/NNNN.vram; Redux draws one pixel
    differently in scene a, which the list acknowledges, so the run exits 0 and writes OUT/redux and OUT/diff). `prepare(out)` sets the
    directory up first. Returns (exit status, OUT)."""
    import struct
    out = world / "pc" / "real" / "o-vram"
    out.mkdir(parents=True)
    scenes = [redux_vram.Scene(n, 0, 0, b"") for n in "ab"]
    (out / "scenes.bin").write_bytes(redux_vram.write_scenes(scenes))
    blank = bytes(redux_vram.VRAM_BYTES)
    drawn = bytearray(blank)
    struct.pack_into("<H", drawn, 0, 7)

    def exporter(exe, o):
        (Path(o) / "ours").mkdir(exist_ok=True)
        for i in range(2):
            (Path(o) / "ours" / f"{i:04d}.vram").write_bytes(blank)

    def fake_redux(redux, sc, work, timeout, log, grace):
        return True, "", {k: redux_vram.Result(bytes(drawn) if s.name == "a" else blank) for k, s in enumerate(sc)}, "?"

    monkeypatch.setattr(redux_vram, "run_exporter", exporter)
    monkeypatch.setattr(redux_vram, "run_redux", fake_redux)
    monkeypatch.setattr(redux_vram, "redux_version", lambda r: "test")
    if not export:
        exporter(None, out)
    if prepare:
        prepare(out)
    ack = tmp_path / "ack.yaml"
    ack.write_text("scenes:\n  a: {items: [R1], note: why}\n")
    argv = _argv("redux_vram", out, tmp_path) + ["--keep-all", "--acknowledged", str(ack)] + list(extra)
    return redux_vram.main(argv + ([] if export else ["--no-export"])), out


@pytest.mark.parametrize("export", [True, False])
def test_vram_ignores_unrelated_entries_next_to_the_generated_files(export, world, tmp_path, monkeypatch, capsys):
    """An ordinary subdirectory of saved results (and a hard-linked ordinary file) in OUT/ours, OUT/redux and OUT/diff is not ours to
    refuse: only the generated names are judged, and the run succeeds and writes its own files next to them."""
    def prepare(out):
        for sub in ("ours", "redux", "diff"):
            (out / sub / "archive" / "deeper").mkdir(parents=True)
            (out / sub / "archive" / "0000.vram").write_text("saved")
            (out / sub / "notes.txt").write_text("mine")
            os.link(out / sub / "notes.txt", out / sub / "notes-copy.txt")

    rc, out = _vram_run(world, tmp_path, monkeypatch, export, prepare)
    text = capsys.readouterr()
    assert rc == 0, text
    assert (out / "redux" / "0000.vram").is_file() and any(out.joinpath("diff").glob("0000-a-*.png"))
    assert (out / "redux" / "archive" / "0000.vram").read_text() == "saved"


def test_vram_reuse_reads_a_hard_linked_reference(world, tmp_path, monkeypatch, capsys):
    """--no-export: OUT/ours/NNNN.vram is only read, so a reference with a second name (or a linked file, or a linked directory) is
    fine; the same destination is refused in export mode (the exporter would truncate it)."""
    def prepare(out):
        os.link(out / "ours" / "0000.vram", out / "ours" / "0000-copy.vram")
        os.link(out / "ours" / "0001.vram", tmp_path / "second-name")

    rc, out = _vram_run(world, tmp_path, monkeypatch, False, prepare)
    assert rc == 0, capsys.readouterr()
    assert (out / "redux" / "0000.vram").is_file()


def test_vram_export_refuses_the_same_hard_linked_destination(world, tmp_path, monkeypatch, capsys):
    out = world / "pc" / "real" / "o-vram"
    (out / "ours").mkdir(parents=True)
    (out / "ours" / "0001.vram").write_text("x")
    os.link(out / "ours" / "0001.vram", tmp_path / "second-name")
    rc = redux_vram.main(_argv("redux_vram", out, tmp_path))
    assert rc == 2 and "hard links" in capsys.readouterr().err


def _big_pack_out(world):
    """OUT with a scenes.bin of 10001 scenes, the last called `target` (index 10000: its generated names have five digits)."""
    out = world / "pc" / "real" / "o-vram"
    for sub in ("ours", "redux", "diff"):
        (out / sub).mkdir(parents=True)
    scenes = [redux_vram.Scene(f"s{i}", 0, 0, b"") for i in range(10000)] + [redux_vram.Scene("target", 0, 0, b"")]
    (out / "scenes.bin").write_bytes(redux_vram.write_scenes(scenes))
    return out


@pytest.mark.parametrize("kind", ["inside", "outside", "hardlink"])
@pytest.mark.parametrize("sub,fname", [("redux", "10000.vram"), ("redux", "10000.reads"), ("diff", "10000-target-diff.png"),
                                       ("redux", "100000.vram")])
def test_vram_reuse_refuses_a_linked_destination_of_scene_10000(sub, fname, kind, world, tmp_path, capsys, monkeypatch):
    """`{i:04d}` is a minimum width: scene 10000's files have five digits. A link or second name among them, with `--only` selecting
    that scene, is refused (exit 2) before the scratch directory is made or Redux started."""
    out = _big_pack_out(world)
    sentinel = _target("inside" if kind == "hardlink" else kind, world, tmp_path)
    if kind == "hardlink":
        os.link(sentinel, out / sub / fname)
    else:
        (out / sub / fname).symlink_to(sentinel)

    def boom(*a, **k):
        raise AssertionError("Redux started")
    monkeypatch.setattr(redux_vram, "run_redux", boom)
    rc = redux_vram.main(_argv("redux_vram", out, tmp_path) + ["--no-export", "--only", "target", "--keep-all"])
    text = capsys.readouterr().err
    assert rc == 2 and ("hard links" if kind == "hardlink" else "symbolic link") in text, text
    assert sentinel.read_text() == "keep me\n" and not (world / "pc" / "redux_vram-work").exists()


@pytest.mark.parametrize("kind", ["symlink", "hardlink"])
@pytest.mark.parametrize("sub,fname", [("redux", "10000.vram"), ("redux", "10000.reads"), ("diff", "10000-target-ours.png"),
                                       ("diff", "10000-target-redux.png"), ("diff", "10000-target-diff.png")])
def test_vram_destinations_of_the_selected_scenes_are_checked_exactly(sub, fname, kind, tmp_path):
    """`check_destinations` (main calls it once the scenes are parsed): each exact file `compare_all` may write for the selected
    scenes, by its own name, whatever the scans before it covered."""
    out = tmp_path / "o"
    (out / sub).mkdir(parents=True)
    sentinel = tmp_path / "sentinel"
    sentinel.write_text("keep me\n")
    if kind == "hardlink":
        os.link(sentinel, out / sub / fname)
    else:
        (out / sub / fname).symlink_to(sentinel)
    scenes = [redux_vram.Scene("target", 0, 0, b"")]
    redux_vram.check_destinations([9999], scenes, out)                              # another scene's names: fine
    with pytest.raises(redux_vram.SetupError, match="hard links" if kind == "hardlink" else "symbolic link"):
        redux_vram.check_destinations([10000], scenes, out)


def test_vram_a_setup_error_from_the_comparison_is_exit_2(world, tmp_path, monkeypatch, capsys):
    """An output that became a link after the preflight (here: while Redux ran) is refused by the writer; that is a setup error
    (exit 2), not an uncaught exception."""
    sentinel = _target("inside", world, tmp_path)

    def prepare(out):
        real = redux_vram.run_redux

        def planted(*a, **k):
            (out / "redux").mkdir(exist_ok=True)
            (out / "redux" / "0000.vram").symlink_to(sentinel)
            return real(*a, **k)
        monkeypatch.setattr(redux_vram, "run_redux", planted)

    rc, out = _vram_run(world, tmp_path, monkeypatch, False, prepare)
    assert rc == 2 and "symbolic link" in capsys.readouterr().err
    assert sentinel.read_text() == "keep me\n"


def test_check_tree_looks_only_at_the_given_name_shapes(tmp_path):
    d = tmp_path / "d"
    (d / "sub").mkdir(parents=True)
    (d / "a.vram").write_text("x")
    os.link(d / "a.vram", d / "a.vram.copy")
    buildpath.check_tree(d, "d", pattern="*.pcm")                                   # nothing generated here
    buildpath.check_tree(d, "d", pattern=("*.pcm", "*.wav"))
    with pytest.raises(buildpath.BuildPathError, match="hard links"):
        buildpath.check_tree(d, "d", pattern=("*.pcm", "*.vram"))
    with pytest.raises(buildpath.BuildPathError, match="directory"):
        buildpath.check_tree(d, "d", pattern=("su?",))


@pytest.mark.parametrize("spelling", ["dotdot", "canceled-link"])
def test_redux_gte_judges_the_raw_spelling(spelling, world, tmp_path, capsys):
    """redux_gte used to normalize the path (os.path.abspath) before the shared rule saw it, which erased a `..` and the link it
    cancels: build/pc/real/../real/x and build/pc/alias/../real/x were both accepted."""
    mid = "real" if spelling == "dotdot" else "alias"
    raw = f"{world}/pc/{mid}/../real/o-gte"
    argv = _argv("redux_gte", raw, tmp_path)
    argv[1] = raw                       # _argv would str(Path(raw)) and drop nothing, but keep the spelling exactly
    rc = redux_gte.main(argv)
    err = capsys.readouterr().err
    assert rc == 2 and "`..`" in err, err
    assert not (world / "pc" / "real" / "o-gte").exists()
    for bad in (f"{world}/pc/real/../real/x", f"{world}/pc/alias/../real/x"):
        with pytest.raises(redux_gte.SetupError, match="`..`"):
            redux_gte.check_output(bad, "--out")
    assert redux_gte.check_output(world / "pc" / "real" / "x", "--out") == world / "pc" / "real" / "x"


def test_cd_check_accepts_the_build_root_but_not_a_linked_one(tmp_path):
    (tmp_path / "build").mkdir()
    assert cd_check.under_build("build", tmp_path) == tmp_path / "build"                 # `--out build` was always accepted
    assert cd_check.under_build(tmp_path / "build", tmp_path) == tmp_path / "build"
    assert cd_check.under_build("build/pc", tmp_path) == tmp_path / "build" / "pc"
    for bad in (".", "elsewhere", "build/../x"):
        with pytest.raises(cd_check.SetupError):
            cd_check.under_build(bad, tmp_path)
    with pytest.raises(buildpath.BuildPathError, match="not under"):
        buildpath.under_build(tmp_path / "build", build=tmp_path / "build")              # the helper's default still refuses it
    assert buildpath.under_build(tmp_path / "build", build=tmp_path / "build", allow_root=True) == tmp_path / "build"
    (tmp_path / "real-build").mkdir()
    (tmp_path / "other").mkdir()
    (tmp_path / "other" / "build").symlink_to(tmp_path / "real-build")
    for bad in ("build", "build/x"):
        with pytest.raises(cd_check.SetupError, match="symbolic link"):
            cd_check.under_build(bad, tmp_path / "other")
    with pytest.raises(buildpath.BuildPathError, match="symbolic link"):
        buildpath.under_build(tmp_path / "other" / "build", build=tmp_path / "other" / "build", allow_root=True)


@pytest.mark.parametrize("kind", ["inside", "outside", "hardlink"])
def test_cd_check_refuses_a_linked_log_before_any_subprocess(kind, tree, tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(cd_check, "ROOT", tmp_path)

    def boom(*a, **k):
        raise AssertionError("a subprocess was started")
    monkeypatch.setattr(subprocess, "Popen", boom)
    monkeypatch.setattr(subprocess, "run", boom)
    out = tree / "pc" / "real" / "cd"
    out.mkdir()
    sentinel = _target("inside" if kind == "hardlink" else kind, tree, tmp_path)
    if kind == "hardlink":
        os.link(sentinel, out / "cdcheck.log")
    else:
        (out / "cdcheck.log").symlink_to(sentinel)
    rc = cd_check.main(["--out", "build/pc/real/cd", "--no-build"])
    text = capsys.readouterr().out
    assert rc == 2 and ("hard links" if kind == "hardlink" else "symbolic link") in text, text
    assert sentinel.read_text() == "keep me\n"


def test_the_shared_writers(tmp_path):
    f = tmp_path / "f"
    buildpath.write_output_file(f, "abc", "x")
    buildpath.write_output_file(f, b"de", "x")
    assert f.read_bytes() == b"de"
    (tmp_path / "d").mkdir()
    with pytest.raises(buildpath.BuildPathError, match="is a directory"):
        buildpath.check_output_file(tmp_path / "d", "x")
    (tmp_path / "ln").symlink_to(f)
    for fn in (lambda: buildpath.write_output_file(tmp_path / "ln", "z", "x"), lambda: buildpath.check_output_file(tmp_path / "ln", "x")):
        with pytest.raises(buildpath.BuildPathError):
            fn()
    assert f.read_bytes() == b"de"


def test_publish_confined_replaces_all_or_nothing(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "a" / "b").mkdir(parents=True)
    f = build / "a" / "b" / "f.json"
    buildpath.publish_confined(f, "one", "x", build=build)
    buildpath.publish_confined(f, b"two", "x", build=build)
    assert f.read_bytes() == b"two" and sorted(p.name for p in f.parent.iterdir()) == ["f.json"]
    real_write = buildpath.os.write

    def broken(fd, data):
        real_write(fd, data[:1])                   # a partial write, then the disk fails
        raise OSError(28, "No space left on device")

    monkeypatch.setattr(buildpath.os, "write", broken)
    with pytest.raises(buildpath.BuildPathError, match="No space left"):
        buildpath.publish_confined(f, "three", "x", build=build)
    monkeypatch.undo()
    assert f.read_bytes() == b"two" and sorted(p.name for p in f.parent.iterdir()) == ["f.json"]   # complete, no temporary left
    monkeypatch.setattr(buildpath.os, "rename", lambda *a, **k: (_ for _ in ()).throw(OSError(5, "Input/output error")))
    with pytest.raises(buildpath.BuildPathError, match="Input/output"):
        buildpath.publish_confined(f, "four", "x", build=build)
    monkeypatch.undo()
    assert f.read_bytes() == b"two" and sorted(p.name for p in f.parent.iterdir()) == ["f.json"]


def test_publish_confined_refuses_what_the_lexical_rule_or_the_descriptors_refuse(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "a").mkdir(parents=True)
    outside = tmp_path / "outside"
    outside.mkdir()
    keep = outside / "f"
    keep.write_text("keep me")
    for bad, text in ((tmp_path / "elsewhere" / "f", "not under"), (build, "not under"), (build / "a" / ".." / "f", "`..`"),
                      (build / "missing" / "f", "missing or not a real directory")):
        with pytest.raises(buildpath.BuildPathError, match=text):
            buildpath.publish_confined(bad, "x", "x", build=build)
    # a directory swapped for a link: the lexical recheck refuses it
    (build / "a").rmdir()
    (build / "a").symlink_to(outside)
    with pytest.raises(buildpath.BuildPathError, match="symbolic link"):
        buildpath.publish_confined(build / "a" / "f", "x", "x", build=build)
    # a link swapped in after the lexical check (the race): the descriptor walk refuses it
    monkeypatch.setattr(buildpath, "under_build", lambda path, what, *, build, error: Path(path))
    with pytest.raises(buildpath.BuildPathError, match="not a real directory"):
        buildpath.publish_confined(build / "a" / "f", "x", "x", build=build)
    (build / "a").unlink()
    (build / "a").mkdir()
    (build / "a" / "f").symlink_to(keep)
    with pytest.raises(buildpath.BuildPathError, match="symbolic link"):
        buildpath.publish_confined(build / "a" / "f", "x", "x", build=build)
    (build / "a" / "f").unlink()
    os.link(keep, build / "a" / "f")
    with pytest.raises(buildpath.BuildPathError, match="2 hard links"):
        buildpath.publish_confined(build / "a" / "f", "x", "x", build=build)
    (build / "a" / "f").unlink()
    (build / "a" / "f").mkdir()
    with pytest.raises(buildpath.BuildPathError, match="not a plain file"):
        buildpath.publish_confined(build / "a" / "f", "x", "x", build=build)
    assert keep.read_text() == "keep me" and sorted(p.name for p in outside.iterdir()) == ["f"]


# --- the wrappers built on cd_check: their log and derived outputs are judged before the first mkdir or subprocess ---------------

import data_check  # noqa: E402
import gtelib_check  # noqa: E402
import gtemat_check  # noqa: E402
import libsnd_check  # noqa: E402
import xa_check  # noqa: E402

WRAPPERS = {
    "xa_check": (xa_check, ["xacheck.log"]),
    "data_check": (data_check, ["datacheck.log"]),
    "gtelib_check": (gtelib_check, ["gtelib.log", "real.bin"]),
    "libsnd_check": (libsnd_check, ["libsnd_check.log", "replay.in", "replay.out"]),
    "gtemat_check": (gtemat_check, ["gtemat_check.log", "replay.in", "redux.out", "pc.out", "redux.meta.json", "redux.bios", "gtemat.bios"]),
}
WRAPPER_CASES = [(n, f) for n, (_, fs) in WRAPPERS.items() for f in fs]


@pytest.mark.parametrize("kind", ["inside", "outside", "hardlink"])
@pytest.mark.parametrize("name,final", WRAPPER_CASES)
def test_a_wrapper_refuses_a_linked_output_before_anything_runs(name, final, kind, tree, tmp_path, monkeypatch, capsys):
    mod = WRAPPERS[name][0]
    monkeypatch.setattr(cd_check, "ROOT", tmp_path)

    def boom(*a, **k):
        raise AssertionError("a subprocess was started")
    monkeypatch.setattr(subprocess, "Popen", boom)
    monkeypatch.setattr(subprocess, "run", boom)
    out = tree / "pc" / "real" / f"o-{name}"
    out.mkdir()
    sentinel = _target("inside" if kind == "hardlink" else kind, tree, tmp_path)
    if kind == "hardlink":
        os.link(sentinel, out / final)
    else:
        (out / final).symlink_to(sentinel)
    before = (_snapshot(tmp_path / "elsewhere"), _snapshot(out))
    argv = ["--out", str(out.relative_to(tmp_path)), "--no-build"]
    if name == "libsnd_check":
        argv += ["--json", "build/pc/real/libsnd.json"]
    rc = mod.main(argv)
    text = capsys.readouterr().out
    assert rc == 2 and ("hard links" if kind == "hardlink" else "symbolic link") in text, text
    assert (_snapshot(tmp_path / "elsewhere"), _snapshot(out)) == before


@pytest.mark.parametrize("kind", ["inside", "outside"])
@pytest.mark.parametrize("sub,pattern,fname", [("img", "*.pcm", "f01c00.pcm"), ("img/wav", "*.wav", "f01c00.wav")])
def test_preflight_judges_the_derived_directories_and_what_they_hold(sub, pattern, fname, kind, tree, tmp_path):
    root = tmp_path
    out = tree / "pc" / "real" / "xa"
    (out / sub).mkdir(parents=True)
    sentinel = _target(kind, tree, tmp_path)
    (out / sub / fname).symlink_to(sentinel)
    cd_check.preflight(out, [], [("other", pattern)], root)                     # an unrelated directory is fine
    with pytest.raises(cd_check.SetupError, match="symbolic link"):
        cd_check.preflight(out, [], [("img", "*.pcm"), ("img/wav", "*.wav")], root)
    (out / sub / fname).unlink()
    if (out / "img" / "wav").exists():
        (out / "img" / "wav").rmdir()
    (out / "img" / "wav").symlink_to(tmp_path / "elsewhere")                    # the directory itself as a link
    with pytest.raises(cd_check.SetupError, match="symbolic link"):
        cd_check.preflight(out, [], [("img/wav", "*.wav")], root)
    with pytest.raises(cd_check.SetupError, match="symbolic link"):
        cd_check.preflight(out, [], [("img/wav/deeper", "*.wav")], root)
