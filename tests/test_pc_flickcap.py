"""The flicker capture (src/pc/features/flickcap/, pc_game --flicker-log, tools/pc/flicker_report.py; docs/pc-port.md, "Flicker capture").

The scene tests play synthetic pictures (tests/pc_flickcap.c) in which one thing alternates, and check the reason the log gives. The game test
plays the real start of the game into its first 3D scenes with the capture on and off. Needs `make pc`; the game test needs the disc.
"""
import itertools
import json
import os
import re
from pathlib import Path
import shutil
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build/pc"
GAME = BUILD / "pc_game"
DISC = ROOT / "disks/us/MEGAMAN_LEGENDS.chd"
sys.path.insert(0, str(ROOT / "tools/pc"))
import flicker_report  # noqa: E402

needs_build = pytest.mark.skipif(not (BUILD / "libpcrt.a").exists(), reason="make pc first")
# the capture beside the Vulkan renderer: `make pc-vk-select-test` (the runtime built with MML_VK=1, a Vulkan driver)
vulkan = pytest.mark.skipif(os.environ.get("MML_VK_TEST") != "1", reason="run by make pc-vk-select-test")
SOURCES = ["tests/pc_flickcap.c", "build/pc/libpcrt.a"]


def build(out, sources=SOURCES):
    p = subprocess.run(["gcc", "-std=gnu17", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-funsigned-char", "-fno-strict-aliasing",
                        "-no-pie", "-Iinclude", "-Isrc/pc/runtime", "-Isrc/pc/gpu", *map(str, sources),
                        "-Wl,-T,src/pc/runtime/arena.ld", "-Wl,--gc-sections", "-Wl,--wrap=pc_hooks_set_draw_observer", "-lm", "-o", str(out)],
                       cwd=ROOT, capture_output=True, text=True, timeout=300)
    assert p.returncode == 0, p.stdout + p.stderr
    return out


@pytest.fixture(scope="module")
def program(tmp_path_factory):
    return build(tmp_path_factory.mktemp("flickcap") / "flickcap")


# The fault of the m7-sinkmerge20a r1 review, finding 1: the capture's sink handed each packet straight to the software GPU, past
# the renderer switch, so the Vulkan side of shadow mode never saw the ordering table.
PAST_THE_SWITCH = ("    select_sink(words, count, user);\n    if (after != NULL) {", "    gpu_soft_sink(words, count, user);\n    if (after != NULL) {")


@pytest.fixture(scope="module")
def past_the_switch(tmp_path_factory):
    tmp = tmp_path_factory.mktemp("flickcap-mutant")
    text = (ROOT / "src/pc/gpu/gpu_select.c").read_text()
    assert text.count(PAST_THE_SWITCH[0]) == 1
    (tmp / "gpu_select.c").write_text(text.replace(*PAST_THE_SWITCH))
    return build(tmp / "flickcap_mutant", ["tests/pc_flickcap.c", tmp / "gpu_select.c", "build/pc/libpcrt.a"])


def shadow_runs(program, tmp_path, scene):
    """The scene in shadow mode with the capture and without it: (the capture's log, the switch's lines with, the lines without)."""
    out = []
    for mode in ("shadow", "shadow-plain"):
        p = subprocess.run([str(program), scene, str(tmp_path / f"{scene}-{mode}.tsv")], capture_output=True, text=True, timeout=300,
                           env=dict(os.environ, FLICKCAP_RENDERER=mode))
        assert p.returncode == 0, p.stdout + p.stderr
        out.append([ln for ln in p.stdout.splitlines() if ln.startswith(("gpu_select:", "vram "))])
    return (tmp_path / f"{scene}-shadow.tsv").read_text(), out[0], out[1]


def play(program, tmp_path, scene, *more):
    log = tmp_path / f"{scene}.tsv"
    p = subprocess.run([str(program), scene, str(log), *more], capture_output=True, text=True, timeout=60)
    assert p.returncode == 0, p.stdout + p.stderr
    return flicker_report.read_log(log)


@needs_build
@pytest.mark.parametrize("scene", ["order", "size", "facenear", "screen", "list", "objnear", "level", "split", "srcgone", "shade"])
def test_each_cause(program, tmp_path, scene):
    log = play(program, tmp_path, scene)
    assert {f.cause for f in log.flicks} == {scene}
    # the patch is the wall's 50 x 40 pixels (whole or in its halves), in every pass from the third picture (pass 4: a pass draws what the
    # last one built) on
    assert {f.back for f in log.flicks} == set(range(4, 13))
    assert all(100 <= f.box[0] and f.box[2] <= 150 and f.box[1] >= (0 if scene == "size" else 100) and f.box[3] <= 140 for f in log.flicks)
    late = [p for p in log.passes if p["pass"] >= 5]
    assert all(p["flicker_px"][scene] >= 1900 and sum(p["flicker_px"].values()) == p["flicker_px"][scene] for p in late)
    assert all((p["order_changes"] > 0) == (scene == "order") for p in late)
    assert all(p["level_switches"] == p["level_bounces"] == (scene == "level") for p in late)
    assert all(p["wrap_prims"] == 0 for p in late)
    assert {p["dropped_size"] for p in late} == ({0, 1} if scene == "size" else {0})
    for column, name in (("face_near", "facenear"), ("list_cull", "list"), ("obj_near", "objnear"), ("face_screen", "screen")):
        assert {p[column] for p in late} == ({0, 1} if scene == name else {0}), column
    assert all(p["timing"] == "-" and p["overflow"] == p["holes"] == p["camera_moved"] == 0 for p in late)


@needs_build
@vulkan
@pytest.mark.parametrize("scene", ["order", "size", "wrap", "shade"])
def test_in_shadow_mode_the_capture_records_the_same_and_leaves_the_comparisons_as_they_are(program, tmp_path, scene):
    drawn = [p for p in play(program, tmp_path, scene).passes if p["packets"] > 0]
    log, with_capture, without = shadow_runs(program, tmp_path, scene)
    assert log == (tmp_path / f"{scene}.tsv").read_text()       # the log of the original renderer alone, to the byte
    assert with_capture == without, "\n".join(with_capture + ["--"] + without)
    summary = [ln for ln in with_capture if ln.startswith("gpu_select: shadow: frames compared=")]
    assert len(summary) == 1, with_capture
    frames, calls = (int(v) for v in re.search(r"frames compared=(\d+) \(every 1\), calls compared=(\d+);", summary[0]).groups())
    # every pass compared, and a call judged in each pass whose ordering table held a packet (the recorder's own log says which:
    # all but the first, which walks an empty table)
    assert frames == 12 and len(drawn) >= 11 and calls >= len(drawn), (summary, len(drawn))


@needs_build
@vulkan
def test_the_capture_that_goes_past_the_switch_changes_shadow_modes_comparisons(past_the_switch, tmp_path):
    _, with_capture, without = shadow_runs(past_the_switch, tmp_path, "order")
    assert with_capture != without, with_capture


@needs_build
@vulkan
def test_the_capture_is_refused_on_the_vulkan_renderer_in_one_line(program, tmp_path):
    p = subprocess.run([str(program), "order", str(tmp_path / "refused.tsv")], capture_output=True, text=True, timeout=300,
                       env=dict(os.environ, FLICKCAP_RENDERER="vulkan"))
    lines = [ln for ln in p.stderr.splitlines() if not ln.startswith(("pc_game: renderer=", "gpu_select:"))]
    assert p.returncode == 1 and lines == ["the flicker capture reads the original renderer's pixel history: not with --renderer vulkan"], p.stderr
    assert (tmp_path / "refused.tsv").read_text() == ""         # nothing was recorded


@needs_build
def test_a_wall_torn_by_the_drawing_offset(program, tmp_path):
    """Nothing in the picture changes but the buffer: at y 760 to 780 the wall is below the screen, plus the lower buffer's 256 it wraps at 1024."""
    log = play(program, tmp_path, "wrap")
    assert {f.cause for f in log.flicks} == {"wrap"} and {f.back for f in log.flicks} == set(range(4, 13))
    assert {f.box for f in log.flicks} == {(100, 0, 149, 239)}
    late = [p for p in log.passes if p["pass"] >= 5]
    assert all(p["wrap_prims"] == (p["area"] == "0,256") and p["dropped_size"] == p["order_changes"] == 0 for p in late)
    assert all(p["flicker_px"]["wrap"] == 12000 and p["timing"] == "-" for p in late)


@needs_build
def test_fix_flicker_ends_the_tearing_and_nothing_else(program, tmp_path):
    """With the option on the torn wall is out of sight and nothing flickers; a scene without such a wall has the same log and picture."""
    log = play(program, tmp_path, "wrap", "fixed")
    assert not log.flicks and all(p["wrap_prims"] == p["dropped_size"] == p["holes"] == 0 for p in log.passes if p["pass"] >= 5)
    for scene in ("steady", "order", "size", "shade"):
        out = [subprocess.run([str(program), scene, str(tmp_path / name), *more], capture_output=True, text=True, timeout=60).stdout
               for name, more in (("off", []), ("on", ["fixed"]))]
        assert out[0].startswith("vram ") and out[0] == out[1]
        assert (tmp_path / "off").read_text() == (tmp_path / "on").read_text()


@needs_build
def test_motion_is_not_flicker(program, tmp_path):
    log = play(program, tmp_path, "steady")
    assert {f.cause for f in log.flicks} <= {"moved"}
    assert flicker_report.summarise(log, 1, 99)["causes"] == {}


@needs_build
def test_a_far_object_is_no_near_reject(program, tmp_path):
    log = play(program, tmp_path, "far")
    assert {f.cause for f in log.flicks} == {"gone"} and all(p["obj_near"] == 0 for p in log.passes)


@needs_build
def test_counts_and_buffers(program, tmp_path):
    log = play(program, tmp_path, "timing")
    assert {p["timing"] for p in log.passes if p["pass"] not in (6, 7)} == {"-"}
    by_pass = {p["pass"]: p for p in log.passes}
    assert by_pass[6]["timing"] == "DWS" and by_pass[7]["timing"] == "S"     # the late flip shows pass 5's buffer again, and pass 7 repeats it
    assert all(p["sat_vertices"] == 2 and p["sat_prims"] == 1 and p["prims"] == 2 for p in log.passes if p["pass"] > 1)
    assert not log.flicks


@needs_build
def test_pass_range(program, tmp_path):
    log = play(program, tmp_path, "order", "6:8")
    assert [p["pass"] for p in log.passes] == [6, 7, 8] and {f.back for f in log.flicks} == {6, 7, 8}


def test_report_names_the_runs(tmp_path, capsys):
    row = "P\t{}\t12+{}\t9\t9\t0,0\t1\t0,256\t80000000\t1\t-" + "\t0" * 18 + "\t" + ",".join(["0"] * 15)
    lines = [flicker_report.HEADER] + [row.format(p, p) for p in range(1, 21)]
    lines += [f"F\t{p}\t{p - 1}\t500\tsize\tsize\tcover\t1,2-30,40\ttile:202:2c:0,0-63,63\tnothing" for p in (3, 4, 5, 15)]
    log = tmp_path / "x.tsv"
    log.write_text("\n".join(lines) + "\n")
    assert flicker_report.main([str(log), "--gap", "5"]) == 0
    out = capsys.readouterr().out
    assert "3-5" in out and "15-15" in out and "size" in out
    assert flicker_report.main([str(log), "--passes", "14:20", "--gap", "5"]) == 0
    assert "3-5" not in capsys.readouterr().out


def test_report_names_two_pictures_taking_turns(tmp_path, capsys):
    row = "\t".join(["P", "{0}", "12+{0}", *["0"] * 7, "-", *["0"] * 18, ",".join(["0"] * 15)])
    lines = [flicker_report.HEADER] + [row.format(p) for p in range(1, 41)]

    def moved(back, out, px):
        lines.append(f"F\t{back}\t{out}\t{px}\tmoved\tcover\tmoved\t0,0-9,9\tmodel:1:2c:0,0-1,1\tobject:2:2c:0,0-1,1")

    for p in range(5, 13):          # two pictures by turns
        moved(p, p - 1, 15000)
        moved(p, p - 1, 9000)
    for p in range(20, 28):         # too small a part of the picture
        moved(p, p - 1, 300)
    for p in range(30, 38):         # back after three passes: something passes by
        moved(p, p - 3, 30000)
    moved(39, 38, 30000)            # once only
    log = tmp_path / "f.tsv"
    log.write_text("\n".join(lines) + "\n")
    assert flicker_report.main([str(log)]) == 0
    out = capsys.readouterr().out
    assert [x.split(",")[0] for x in out.splitlines() if x.startswith("alternating")] == ["alternating 5-12 (cd:12+5 to cd:12+12)"]
    assert "24000 px a pass" in out and "model:1:2c:0,0-1,1 | object:2:2c:0,0-1,1" in out
    assert flicker_report.main([str(log), "--swap-px", "24001"]) == 0
    assert "alternating" not in capsys.readouterr().out


@pytest.mark.skipif(not GAME.is_file(), reason="make pc first")
@pytest.mark.parametrize("args,message", [
    (["--flicker-passes", "1:5"], "--flicker-passes needs --flicker-log"),
    (["--flicker-log", "build/pc/f.tsv", "--flicker-passes", "5:1"], "is not FIRST:LAST"),
    (["--flicker-log", "build/pc/f.tsv", "--flicker-passes", "0:4"], "is not FIRST:LAST"),
    (["--flicker-log", "build/pc/f.tsv", "--flicker-log", "build/pc/g.tsv"], "--flicker-log given twice"),
    (["--flicker-log", "build/pc/f.tsv", "--dump-gpu-at", "pass:5", "build/pc/f.bin"], "use one of them"),
])
def test_refused_options(args, message):
    p = subprocess.run([str(GAME), *args], cwd=ROOT, capture_output=True, text=True, timeout=30)
    assert p.returncode == 2 and message in p.stderr


@pytest.mark.skipif(not GAME.is_file() or not DISC.is_file(), reason="make pc and the disc first")
def test_the_log_stays_under_build(tmp_path):
    p = subprocess.run([str(GAME), "--chd", str(DISC), "--no-card1", "--flicker-log", str(tmp_path / "f.tsv")], cwd=ROOT, capture_output=True,
                       text=True, timeout=60)
    assert p.returncode == 2 and "--flicker-log" in p.stderr and not (tmp_path / "f.tsv").exists()


PAIRS = BUILD / f"pairs-test-{os.getpid()}"      # one for each pytest worker
# every output of pc_game: the options that make it write the file F (%s), and the file names it can write when not any
OUTPUTS = {
    "ramhash": (["--ramhash", "%s"], None),
    "ramlines": (["--ramhash", f"{PAIRS}/other.json", "--ramlines", "%s"], None),
    "wav": (["--audio-wav", "%s"], None),
    "flicker": (["--flicker-log", "%s"], None),
    "jev": (["--jev-log", "%s"], None),
    "picture": (["--dump-frame", "1", "%s"], None),
    "perf": (["--perf-log", "%s"], None),
    "card": (["--card1", "%s"], None),
    "ramdump": (["--jev-log", f"{PAIRS}/j", "--jev-ramdump", "7"], "j.7.ram"),
    "snapindex": (["--no-audio", "--spu-snaps", "9", str(PAIRS)], "snaps.txt"),
    "snap": (["--no-audio", "--spu-snaps", "9", str(PAIRS)], "spuram-9.bin"),
    "settings": (["--play", "--headless"], "mml-pc/config-2.0.ini"),
    "settings 1.0": (["--play", "--headless"], "mml-pc/config.ini"),
}
# one option twice; and a settings file is no card image, which the card's own check refuses
NO_PAIR = {("ramhash", "ramlines"), ("jev", "ramdump"), ("card", "settings"), ("card", "settings 1.0")}


@pytest.mark.skipif(not GAME.is_file() or not DISC.is_file(), reason="make pc and the disc first")
@pytest.mark.parametrize("one,two", [(a, b) for a, b in itertools.combinations(OUTPUTS, 2)
                                     if (a, b) not in NO_PAIR and not (OUTPUTS[a][1] and OUTPUTS[b][1])])
def test_no_two_outputs_share_a_file(one, two):
    """Refused before anything is opened: the file that was there keeps its bytes and nothing else is made. The second spelling has a `..`."""
    shutil.rmtree(PAIRS, ignore_errors=True)
    (PAIRS / "mml-pc").mkdir(parents=True)
    try:
        name = OUTPUTS[one][1] or OUTPUTS[two][1] or "shared"
        spellings = str(PAIRS / name), f"{PAIRS}/../{PAIRS.name}/{name}"
        args = [x.replace("%s", f) for k, f in zip((one, two), spellings) for x in OUTPUTS[k][0]]
        card = "card" in (one, two)         # a card file that is no card is refused for that: here a new one
        if not card:
            (PAIRS / name).write_text("# keep these bytes\n")
        if "settings 1.0" in (one, two):    # there already: the 1.0 file is not copied to it first
            (PAIRS / "mml-pc/config-2.0.ini").write_text("# 2.0\n")
        before = sorted(PAIRS.rglob("*"))
        env = {**os.environ, "XDG_CONFIG_HOME": str(PAIRS), "XDG_DATA_HOME": str(PAIRS / "data"), "SDL_VIDEO_DRIVER": "dummy"}
        p = subprocess.run([str(GAME), "--chd", str(DISC), *([] if card else ["--no-card1"]), "--frames", "2", *args], cwd=ROOT, env=env,
                           capture_output=True, text=True, timeout=60)
        assert p.returncode == 2 and ("the file is also one of" in p.stderr or "the destination is one of" in p.stderr
                                      or "the destination is the one of dump" in p.stderr), p.stderr
        assert sorted(PAIRS.rglob("*")) == before
        assert card or (PAIRS / name).read_text() == "# keep these bytes\n"
    finally:
        shutil.rmtree(PAIRS)


@pytest.mark.skipif(not GAME.is_file() or not DISC.is_file(), reason="make pc and the disc first")
def test_the_settings_file_is_no_link_to_the_1_0_one(tmp_path):
    """A save would write the 1.0 file through it."""
    (tmp_path / "mml-pc").mkdir()
    (tmp_path / "mml-pc/config.ini").write_text("# keep these bytes\n")
    (tmp_path / "mml-pc/config-2.0.ini").symlink_to("config.ini")
    env = {**os.environ, "XDG_CONFIG_HOME": str(tmp_path), "XDG_DATA_HOME": str(tmp_path / "data"), "SDL_VIDEO_DRIVER": "dummy"}
    p = subprocess.run([str(GAME), "--play", "--headless", "--chd", str(DISC), "--no-card1", "--frames", "2"], cwd=ROOT, env=env,
                       capture_output=True, text=True, timeout=60)
    assert p.returncode == 2 and "the file is also one of the 1.0 player settings" in p.stderr, p.stderr
    assert (tmp_path / "mml-pc/config.ini").read_text() == "# keep these bytes\n"


@pytest.mark.skipif(not GAME.is_file() or not DISC.is_file(), reason="make pc and the disc first")
def test_different_outputs_run_together():
    """Names next to the numbered files, but none of them, are no clash."""
    shutil.rmtree(PAIRS, ignore_errors=True)
    PAIRS.mkdir(parents=True)
    try:
        p = subprocess.run([str(GAME), "--chd", str(DISC), "--no-card1", "--frames", "2", "--flicker-log", f"{PAIRS}/j.x.ram", "--jev-log",
                            f"{PAIRS}/j", "--jev-ramdump", "1", "--perf-log", f"{PAIRS}/spuram-.bin", "--audio-wav", f"{PAIRS}/a.wav",
                            "--spu-snaps", "9", str(PAIRS)], cwd=ROOT, capture_output=True, text=True, timeout=60)
        assert p.returncode == 0, p.stderr
        assert {f.name for f in PAIRS.iterdir()} >= {"j", "j.x.ram", "spuram-.bin", "a.wav", "snaps.txt"}
    finally:
        shutil.rmtree(PAIRS)


@pytest.mark.skipif(not GAME.is_file() or not DISC.is_file(), reason="make pc and the disc first")
def test_the_capture_changes_no_game_state():
    """The whole RAM's hash at every load of the start of a new game, through the whole opening scene with the door, with the capture on and off,
    and with "Fix flicker" on: the same hashes, and no polygon is torn any more."""
    work = BUILD / "flickcap-test"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    rel = work.relative_to(ROOT)
    runs = {name: subprocess.Popen([str(GAME), "--chd", str(DISC), "--no-card1", "--press-file", "config/pc_frame_newgame.press",
                                    "--ramhash", f"{rel}/{name}.json", "--checkpoints", "13", *more], cwd=ROOT,
                                   stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            for name, more in (("off", []), ("on", ["--flicker-log", f"{rel}/on.tsv"]),
                               ("fixed", ["--flicker-log", f"{rel}/fixed.tsv", "--option", "graphics.fix_flicker=on"]))}
    for p in runs.values():
        out, err = p.communicate(timeout=900)
        assert p.returncode == 0, (p.returncode, out[-500:], err[-500:])
    off, on, fixed = (json.loads((work / f"{name}.json").read_text()) for name in runs)
    log = flicker_report.read_log(work / "on.tsv")
    print(len(log.passes), "passes,", sum(p["prims"] for p in log.passes), "primitives")
    assert len(off["checkpoints"]) >= 13 and off == on == fixed
    door = [p for p in log.passes if p["moment"] in {f"12+{n}" for n in range(945, 1011)}]
    assert len(door) == 66 and min(p["prims"] for p in door) > 0        # it did look at the door scene
    torn = [sum(p["wrap_prims"] for p in flicker_report.read_log(work / f"{name}.tsv").passes) for name in ("on", "fixed")]
    assert torn[0] > 0 and torn[1] == 0
    shutil.rmtree(work)
