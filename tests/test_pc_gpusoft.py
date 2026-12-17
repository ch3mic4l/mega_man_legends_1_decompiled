"""The software GPU (src/pc/gpu/gpu_soft.c) and its test program (src/pc/gpusoft) without SDL3 and without a matching
build: compiled and linked straight from the sources with the host gcc, as tests/test_pc_gpu.py does, and run; plus
the source-level rules the lint and the review rely on."""
import os
import re
import struct
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PC = ROOT / "src" / "pc"
SOURCES = [PC / "runtime" / "ps1ram.c", PC / "runtime" / "finalizer.c", PC / "gpu" / "gpu_classic.c", PC / "gpu" / "gpu_front.c", PC / "gpu" / "flicker.c", PC / "gpu" / "gpu_soft.c", PC / "gpu" / "gpucap.c",
           PC / "psyq" / "libgpu.c", PC / "gpusoft" / "gpusoft.c",
           PC / "gpusoft" / "scenes.c", PC / "gpusoft" / "sweeps.c", PC / "gpusoft" / "playscenes.c",
           PC / "gpu" / "framedump.c", PC / "gpu" / "display.c", PC / "gpu" / "png.c", PC / "runtime" / "outpath.c",
           PC / "runtime" / "cpu_time.c", ROOT / "tests" / "pc_clock_off.c"]
needs_gcc = pytest.mark.skipif(shutil.which("gcc") is None or sys.platform == "darwin",
                               reason="needs the host gcc with GNU ld -T arena.ld (Linux host; make mac builds pc_gpusoft instead)")


def compile_and_link(tmp_path, extra=()):
    flags = ["-m64", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing",
             "-fno-pie", "-fcommon", f'-DPC_REPO_ROOT="{ROOT}"', f"-I{ROOT / 'include'}", f"-I{PC / 'runtime'}", f"-I{PC / 'gpu'}", *extra]
    objs = []
    for i, src in enumerate(SOURCES):
        obj = tmp_path / f"{i}.o"
        subprocess.run(["gcc", *flags, "-c", str(src), "-o", str(obj)], check=True)
        objs.append(str(obj))
    exe = tmp_path / "gpusoft"
    subprocess.run(["gcc", "-m64", "-no-pie", "-o", str(exe), *objs, "-T", str(PC / "runtime" / "arena.ld"), *extra, "-lm"],
                   check=True)
    return exe


@needs_gcc
def test_the_software_gpu_test_program_passes(tmp_path):
    r = subprocess.run([str(compile_and_link(tmp_path))], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    assert re.fullmatch(r"pc-gpusoft: scene VRAM hash 0x[0-9a-f]{8} \(FNV-1a 32, 1 MiB, little-endian words\)\n"
                        r"pc-gpusoft: exit-test-1 scene VRAM hash 0x[0-9a-f]{8} \(synthetic 4-bit TIM, POLY_FT4, ps1ram and "
                        r"PRIM_BUF alike\)\n"
                        r"pc-gpusoft: PASS \(\d+ checks\)\n", r.stdout), r.stdout


@needs_gcc
def test_the_scene_checksum_is_deterministic(tmp_path):
    exe = compile_and_link(tmp_path)
    lines = [subprocess.run([str(exe)], capture_output=True, text=True).stdout.splitlines()[:2] for _ in range(2)]
    assert lines[0] == lines[1]            # both hash lines: the part-1 scene and the exit-test-1 scene


# the second build fills every uninitialised automatic variable with a pattern, so a struct member a path forgot to set
# (pctex r1: `Shade.textured` in `exec_line`) is nonzero and the sanitizers see what it does
@needs_gcc
@pytest.mark.parametrize("init", [[], ["-ftrivial-auto-var-init=pattern"]], ids=["plain", "pattern-init"])
def test_the_software_gpu_test_program_also_passes_under_sanitizers(tmp_path, init):
    if subprocess.run(["gcc", "-fsanitize=address,undefined", "-x", "c", "-", "-o", str(tmp_path / "probe")],
                      input="int main(void){return 0;}", capture_output=True, text=True).returncode != 0:
        pytest.skip("no sanitizer runtime")
    exe = compile_and_link(tmp_path, ["-fsanitize=address,undefined", "-fno-sanitize=alignment", *init])
    asan = os.environ.get("ASAN_OPTIONS", "")
    env = {**os.environ, "ASAN_OPTIONS": f"{asan}:detect_leaks=0" if asan else "detect_leaks=0"}
    r = subprocess.run([str(exe)], capture_output=True, text=True, env=env)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "runtime error" not in r.stderr
    # export mode runs every sweep scene (sweeps.c): a source buffer smaller than its upload (pcredux r1: 40,960 halfwords read
    # from a 4,096-halfword array) is a bug only the sanitizers see. The scenes go under build/, never tracked.
    out = ROOT / "build" / "pc" / "vram-sanitized" / ("pattern" if init else "plain")
    shutil.rmtree(out, ignore_errors=True)
    out.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(exe), "--export-scenes", str(out)], capture_output=True, text=True, env=env)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "runtime error" not in r.stderr and "AddressSanitizer" not in r.stderr
    assert (out / "scenes.bin").is_file()
    shutil.rmtree(out, ignore_errors=True)


def strip_comments(text):
    return re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.S)


def test_no_ps1_address_or_ot_mask_literals_in_the_gpu_sources():
    for f in [PC / "gpu" / "gpu_soft.c", PC / "gpu" / "gpu_soft.h", PC / "gpu" / "gpu_front.c", PC / "gpu" / "gpu_front.h", PC / "gpusoft" / "gpusoft.c", PC / "psyq" / "libgpu.c",
              PC / "gpusoft" / "scenes.c", PC / "gpusoft" / "sweeps.c", PC / "gpusoft" / "words.h", PC / "gpusoft" / "scenes.h"]:
        text = strip_comments(f.read_text())
        assert not re.search(r"0x(80[0-9A-Fa-f]{6}|1[Ff]8[0-9A-Fa-f]{5})(?![0-9A-Fa-f])", text), f
        assert not re.search(r"0x(FFFFFF|FF000000)(?![0-9A-Fa-f])", text, re.I), f



# ---- `--play-scenes FILE DIR`: the C command itself confines what it writes (VRAM images are game output) -----------------------------

def scenes_file(path, nscenes=1):
    """A `GPUSCN02` file of `nscenes` scenes, each a lone GP1(00h) chunk (a GPU reset): enough for the writer."""
    body = b"".join(struct.pack("<H", 1) + b"s" + struct.pack("<II", 0, 2) + struct.pack("<II", (1 << 24) | 1, 0) for _ in range(nscenes))
    path.write_bytes(b"GPUSCN02" + struct.pack("<I", nscenes) + body)
    return path


@pytest.fixture(scope="module")
def play_exe(tmp_path_factory):
    if shutil.which("gcc") is None or sys.platform == "darwin":
        pytest.skip("needs the host gcc with GNU ld -T arena.ld (Linux host; make mac builds pc_gpusoft instead)")
    return compile_and_link(tmp_path_factory.mktemp("playexe"))


@pytest.fixture
def play_dir():
    (ROOT / "build" / "pc").mkdir(parents=True, exist_ok=True)
    d = Path(tempfile.mkdtemp(prefix="gpusoft-play-test-", dir=ROOT / "build" / "pc"))
    yield d
    shutil.rmtree(d, ignore_errors=True)


def play(exe, scenes, out):
    return subprocess.run([str(exe), "--play-scenes", str(scenes), str(out)], capture_output=True, text=True)


def test_play_scenes_writes_vram_images_under_build(play_exe, play_dir, tmp_path):
    r = play(play_exe, scenes_file(tmp_path / "a.scn", 2), play_dir)
    assert r.returncode == 0, r.stdout + r.stderr
    assert sorted(p.name for p in play_dir.iterdir()) == ["0000.vram", "0001.vram"]
    assert all(p.stat().st_size == 1 << 20 for p in play_dir.iterdir())


def test_play_scenes_refuses_the_old_format_by_name_and_skips_metadata(play_exe, play_dir, tmp_path):
    old = scenes_file(tmp_path / "old.scn")
    data = bytearray(old.read_bytes())
    data[:8] = b"GPUSCN01"
    old.write_bytes(bytes(data))
    r = play(play_exe, old, play_dir)
    assert r.returncode == 2 and "old scenes file" in r.stderr and not list(play_dir.iterdir()), r.stderr
    # a scene of a metadata chunk (kind 4) and a GP1 reset plays, and its VRAM equals the scene without the metadata
    meta = tmp_path / "meta.scn"
    body = (struct.pack("<H", 1) + b"s" + struct.pack("<II", 0, 4) + struct.pack("<II", (4 << 24) | 1, 3)
            + struct.pack("<II", (1 << 24) | 1, 0))
    meta.write_bytes(b"GPUSCN02" + struct.pack("<I", 1) + body)
    plain = scenes_file(tmp_path / "plain.scn")
    d1, d2 = play_dir / "m", play_dir / "p"
    d1.mkdir()
    d2.mkdir()
    assert play(play_exe, meta, d1).returncode == 0 and play(play_exe, plain, d2).returncode == 0
    assert (d1 / "0000.vram").read_bytes() == (d2 / "0000.vram").read_bytes()


def test_play_scenes_refuses_a_directory_outside_build(play_exe, play_dir, tmp_path):
    import tempfile
    with tempfile.TemporaryDirectory(prefix="gpusoft-outside-") as d:       # not tmp_path: pytest --basetemp may put that under build/
        out = Path(d) / "elsewhere"
        out.mkdir()
        assert not out.resolve().is_relative_to((ROOT / "build").resolve()), out
        r = play(play_exe, scenes_file(Path(d) / "a.scn"), out)
        assert r.returncode == 2 and "not under the repository's build/" in r.stderr, r.stderr
        assert list(out.iterdir()) == []
    r = play(play_exe, scenes_file(tmp_path / "a.scn"), play_dir / ".." / ".." / "..")        # a `..` that leaves build/
    assert r.returncode == 2 and not list(play_dir.iterdir())


def test_play_scenes_does_not_create_the_directory(play_exe, play_dir, tmp_path):
    r = play(play_exe, scenes_file(tmp_path / "a.scn"), play_dir / "new")
    assert r.returncode == 2 and not (play_dir / "new").exists(), r.stderr


def test_play_scenes_refuses_symbolic_links(play_exe, play_dir, tmp_path):
    scn = scenes_file(tmp_path / "a.scn")
    target = tmp_path / "victim"
    target.mkdir()
    (play_dir / "link").symlink_to(target)                          # a linked directory
    r = play(play_exe, scn, play_dir / "link")
    assert r.returncode == 2 and list(target.iterdir()) == [], r.stderr
    real = play_dir / "real"
    real.mkdir()
    victim = tmp_path / "keep.bin"
    victim.write_bytes(b"keep")
    (real / "0000.vram").symlink_to(victim)                         # a linked destination file
    r = play(play_exe, scn, real)
    assert r.returncode == 2 and victim.read_bytes() == b"keep" and (real / "0000.vram").is_symlink(), r.stderr


def test_play_scenes_refuses_a_hard_linked_destination(play_exe, play_dir, tmp_path):
    victim = play_dir / "keep.bin"                                  # beside the destination: a hard link cannot cross from a tmpfs /tmp to build/
    victim.write_bytes(b"keep")
    os.link(victim, play_dir / "0000.vram")
    r = play(play_exe, scenes_file(tmp_path / "a.scn"), play_dir)
    assert r.returncode == 2 and victim.read_bytes() == b"keep", r.stderr


def test_play_scenes_checks_every_destination_before_writing_any(play_exe, play_dir, tmp_path):
    victim = tmp_path / "keep.bin"
    victim.write_bytes(b"keep")
    (play_dir / "0001.vram").symlink_to(victim)                     # the second scene's destination is a link
    r = play(play_exe, scenes_file(tmp_path / "a.scn", 2), play_dir)
    assert r.returncode == 2 and victim.read_bytes() == b"keep", r.stderr
    assert not (play_dir / "0000.vram").exists() and not [p for p in play_dir.iterdir() if p.name.startswith(".pcout-")]


def test_play_scenes_refuses_a_path_that_would_be_truncated(play_exe, play_dir, tmp_path):
    r = play(play_exe, scenes_file(tmp_path / "a.scn"), play_dir / ("d" * 5000))
    assert r.returncode == 2 and "too long" in r.stderr, r.stderr


def test_play_scenes_refuses_the_scene_file_as_an_output(play_exe, play_dir):
    scn = scenes_file(play_dir / "0000.vram")
    before = scn.read_bytes()
    r = play(play_exe, scn, play_dir)
    assert r.returncode == 2 and "scene file is one of the outputs" in r.stderr and scn.read_bytes() == before, r.stderr


def test_play_scenes_refuses_a_bad_file(play_exe, play_dir, tmp_path):
    bad = tmp_path / "bad.scn"
    bad.write_bytes(b"NOTSCENE" + b"\0" * 8)
    assert play(play_exe, bad, play_dir).returncode == 2
    assert not list(play_dir.iterdir())
