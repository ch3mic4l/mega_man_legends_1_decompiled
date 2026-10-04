"""tools/pc/redux_gpucap.py (the GPU input capture comparison) with the game and Redux mocked: the capture line, the command parser, the
stream comparison, the picture comparison and attribution, the CLI's setup errors and a whole run on a small synthetic scene."""
import os
import signal
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import redux_gpucap as gc  # noqa: E402
import redux_vram as rv  # noqa: E402


def chunk(kind, *ws):
    return struct.pack(f"<{len(ws) + 1}I", (kind << 24) | len(ws), *ws)


def vert(x, y):
    return ((y & 0xFFFF) << 16) | (x & 0xFFFF)


def scene_words(events=b""):
    """The 14 start-state chunks gpucap.c writes (contents irrelevant to the parser), then `events`."""
    out = chunk(rv.KIND_GP1, 0)
    for _ in range(4):
        out += chunk(rv.KIND_GP0_CMD, 0x02000000, 0, 0)
    out += chunk(rv.KIND_GP0_CMD, 0xA0000000, 0, 0x00010001) + chunk(rv.KIND_GP0_DATA, 0)
    for e in range(1, 7):
        out += chunk(rv.KIND_GP0_CMD, 0xE0000000 | (e << 24 & 0xFF000000) & 0xFF000000)
    out += chunk(rv.KIND_GP1, 0x08000001, 0x06C60260, 0x07040010, 0x05000000, 0x03000000)
    return out + events


def test_vram_hash_is_fnv1a():
    assert gc.vram_hash(b"") == 2166136261
    assert gc.vram_hash(b"a") == 0xE40C292C


def test_cmd_length():
    assert gc.cmd_length([0x2C000000] + [0] * 8, 0) == 9              # textured quad
    assert gc.cmd_length([0x24000000] + [0] * 6, 0) == 7              # textured triangle
    assert gc.cmd_length([0x30000000] + [0] * 5, 0) == 6              # gouraud triangle
    assert gc.cmd_length([0x3C000000] + [0] * 11, 0) == 12            # gouraud textured quad
    assert gc.cmd_length([0x64000000] + [0] * 3, 0) == 4              # textured variable rectangle
    assert gc.cmd_length([0x60000000] + [0] * 2, 0) == 3              # flat variable rectangle
    assert gc.cmd_length([0x7C000000] + [0] * 2, 0) == 3              # textured 16x16 rectangle
    assert gc.cmd_length([0xE1000000, 0xE3000000], 0) == 1
    assert gc.cmd_length([0x2C000000, 1, 2], 0) == 3                  # a short packet takes the rest


def log_text(packets, since=1100, end=True, extra=()):
    lines = [f"moment cd:12+{since} pass=5559 cd=12 since={since} w=320 h=240 bpp=16 bytes=153600"]
    for call, slot, addr, ws in packets:
        lines.append(f"p {call} {slot:x} {addr:x} {len(ws)} " + " ".join(f"{w:08x}" for w in ws))
    lines.extend(extra)
    if end:
        lines.append("end errors=0 calls=1 packets=%d" % len(packets))
    return "\n".join(lines) + "\n"


def test_redux_commands_splits_packets():
    env = [0xE1000001, 0xE3000000, 0xE4000000]
    poly = [0x2C808080, vert(1, 2), 0, vert(9, 2), 0, vert(1, 9), 0, vert(9, 9), 0]
    rec, cmds = gc.redux_commands(log_text([(1, 0x1000, 0x2000, env), (1, 0x1004, 0x2100, poly)]))
    assert rec["since"] == 1100 and rec["w"] == 320
    assert [c[3] for c in cmds] == [[0xE1000001], [0xE3000000], [0xE4000000], poly]
    assert cmds[3][:3] == (1, 0x1004, 0x2100)


@pytest.mark.parametrize("text,msg", [
    (log_text([], end=False), "incomplete"),
    (log_text([], extra=["error boom"]), "boom"),
    ("end errors=0 calls=1 packets=0\n", "incomplete"),
    (log_text([]).replace("moment", "moment x"), "malformed"),
])
def test_redux_commands_refuses(text, msg):
    with pytest.raises(gc.RunError, match=msg):
        gc.redux_commands(text)


def test_redux_commands_packet_size_mismatch():
    bad = log_text([]).replace("end", "p 1 0 0 3 aa bb\nend")
    with pytest.raises(gc.RunError, match="says 3"):
        gc.redux_commands(bad)


def mark(n):
    return chunk(rv.KIND_GP0_CMD, gc.OT_MARK | n)


def test_pc_commands_splits_by_provenance_and_skips_data():
    quad = [0x2CA1B2C3, vert(1, 1), 0, vert(9, 1), 0, vert(1, 9), 0, vert(9, 9), 0]
    ev = (chunk(rv.KIND_GP0_CMD, 0xE1000001)                                         # direct
          + mark(4) + chunk(rv.KIND_GP0_CMD, 0xE1000002) + chunk(rv.KIND_GP0_CMD, 0xE3000000) + chunk(rv.KIND_GP0_CMD, 0xE4000000)
          + chunk(rv.KIND_GP0_CMD, 0xE5000000)                                       # an OT packet of four commands
          + chunk(rv.KIND_GP0_CMD, 0xA0000000, 0, 0x00010001) + chunk(rv.KIND_GP0_DATA, 5)   # direct upload: command and data
          + mark(9) + chunk(rv.KIND_GP0_CMD, *quad)                                  # an OT packet of one command
          + chunk(rv.KIND_GP0_CMD, 0x60000000, vert(1, 1), vert(2, 2)))              # direct
    ot, direct = gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())
    assert ot == [[0xE1000002], [0xE3000000], [0xE4000000], [0xE5000000], quad]
    assert direct == [[0xE1000001], [0xA0000000, 0, 0x00010001], [0x60000000, vert(1, 1), vert(2, 2)]]


@pytest.mark.parametrize("ev", [
    mark(2) + chunk(rv.KIND_GP0_CMD, 0xE1000000),                                    # the packet's second word never comes
    mark(1) + chunk(rv.KIND_GP0_CMD, 0x60000000, 1, 2),                              # a command longer than the packet
    mark(2) + mark(2) + chunk(rv.KIND_GP0_CMD, 0xE1000000, 0xE2000000),              # a marker inside a packet
])
def test_pc_commands_refuses_markers_that_do_not_frame(ev):
    with pytest.raises(gc.RunError, match="markers|incomplete"):
        gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())


def test_describe_command_has_kind_size_and_coordinates_only():
    text = gc.describe_command([0x2CA1B2C3, vert(1, 2), 0x11223344, vert(9, 2), 0, vert(1, 9), 0, vert(9, 9), 0])
    assert text == "quad textured (cmd 2C), 9 words, vertices (1,2) (9,2) (1,9) (9,9)"
    assert gc.describe_command([0xE1ABCDEF]) == "command E1, 1 words"
    assert gc.differing_words([1, 2, 3], [1, 9, 3, 4]) == 2
    assert gc.direct_summary([[0xE1000000], [0xE1000001], [0xA0000000]]) == "A0 x1, E1 x2" and gc.direct_summary([]) == "none"


def test_compare_commands():
    a, b = [0xE1000001], [0x60000000, 1, 2]
    same = [(1, 0, 0, a), (1, 0, 0, b)]
    assert gc.compare_commands([a, b], same) is None
    d = gc.compare_commands([a, b], [(1, 0, 0, a), (1, 0x10, 0x20, [0x60000000, 1, 3])])
    assert d["index"] == 1 and d["redux"][1] == 0x10
    d = gc.compare_commands([a], [(1, 0, 0, a), (1, 0, 0, b)])
    assert d["index"] == 1 and d["pc"] is None and d["redux_count"] == 2


def test_display_of_and_gp1():
    sc = rv.Scene("x", 0, 0, scene_words())
    d = gc.display_of(sc.chunks())
    assert (d.x, d.y, d.w, d.h, d.off) == (0, 0, 320, 240, 0)
    assert gc.Display(mode=0x41).w == 368 and gc.Display(mode=0x24).h == 480


def test_primitives_offsets_and_areas():
    ev = (chunk(rv.KIND_GP0_CMD, 0xE3000000 | (5 << 0) | (6 << 10)) + chunk(rv.KIND_GP0_CMD, 0xE4000000 | 50 | (60 << 10))
          + chunk(rv.KIND_GP0_CMD, 0xE5000000 | 2 | (3 << 11))
          + chunk(rv.KIND_GP0_CMD, 0x2C808080, vert(10, 10), 0, vert(30, 10), 0, vert(10, 30), 0, vert(30, 30), 0)
          + chunk(rv.KIND_GP0_CMD, 0x7C808080, vert(40, 40), 0))
    ps = gc.primitives(rv.Scene("x", 0, 0, scene_words(ev)).chunks())
    assert [p.label() for p in ps] == ["quad textured (cmd 2C)", "rect-16x16 textured (cmd 7C)"] or \
        ps[0].label().startswith("quad textured")
    assert ps[0].verts[0] == (12, 13) and ps[0].area == (5, 6, 50, 60)
    assert ps[0].covers(20, 20) and not ps[0].covers(45, 20)
    assert ps[1].bbox() == (42, 43, 58, 59)


def test_picdiff_and_attribute():
    w, h = 4, 2
    a = bytearray(w * h * 3)
    b = bytearray(a)
    b[3 * 5:3 * 5 + 3] = bytes((8, 0, 0))                # pixel (1, 1) differs by one 5-bit step
    b[3 * 2:3 * 2 + 3] = bytes((0, 80, 0))               # pixel (2, 0): ten steps
    d = gc.PicDiff(bytes(a), bytes(b), w, h)
    assert d.count == 2 and d.bbox() == (1, 0, 2, 1) and d.max_diff == 80 and d.max_step == {1: 1, 10: 1} and d.darker == 2
    assert "2 px differ" in d.describe() and gc.PicDiff(bytes(a), bytes(a), w, h).describe() == "MATCH"
    ev = chunk(rv.KIND_GP0_CMD, 0x60808080, vert(0, 0), vert(2, 2))
    ps = gc.primitives(rv.Scene("x", 0, 0, scene_words(chunk(rv.KIND_GP0_CMD, 0xE4000000 | 100 | (100 << 10)) + ev)).chunks())
    att = gc.attribute(d, ps, gc.Display())
    assert att == {"rect-var flat (cmd 60)": (1, 1), "none": (1, 0)} or att == {"rect-var flat (cmd 60)": (1, 1), "none": (1, 1)}


def test_display_rgb_15_bit_and_blank():
    vram = bytearray(rv.VRAM_BYTES)
    struct.pack_into("<H", vram, 0, 0x7FFF)
    struct.pack_into("<H", vram, 2, 0x001F)
    d = gc.Display(0, 0, 0, 0)
    rgb = gc.display_rgb(bytes(vram), d)
    assert rgb[:6] == bytes((255, 255, 255, 255, 0, 0)) and len(rgb) == 256 * 240 * 3
    assert gc.display_rgb(bytes(vram), gc.Display(0, 0, 0, 1)) == bytes(256 * 240 * 3)
    with pytest.raises(ValueError):
        gc.display_rgb(bytes(vram), gc.Display(0, 0, 0x10, 0))


def test_capture_line_regex():
    line = ("pc_game: captured GPU input up to moment cd:12+1100 to /x/build/pc/gpucap/a.scn: 30386 words, 1977 primitives, "
            "pass=5559 cd=12 "
            "since=1100 vblank=11123 vram_hash=0x558e66d1 sx=0 sy=0 mode=1")
    m = gc.CAPTURE_RE.search(line)
    assert m and m.group(9) == "558e66d1" and m.group(4) == "1977"


@pytest.mark.parametrize("argv,msg", [
    (["--moment", "pass:0x1"], "not pass:P or cd:N+K"),
    (["--moment", "cd:12+1100", "--lead", "0"], "--lead"),
    (["--out", "/tmp/gpucap-outside"], "build"),
    (["--out", "build/../x"], "build"),
])
def test_cli_setup_errors(argv, msg, capsys):
    assert gc.main(argv) == 2
    assert msg in capsys.readouterr().err


def test_cli_missing_exporter(capsys):
    assert gc.main(["--exporter", "build/nothing"]) == 2
    assert "no build/nothing" in capsys.readouterr().err


SYNTH_WORDS = [0x60A1B2C3, vert(4, 4), vert(2, 2)]         # recognisable: none of this may reach stdout


def whole_run(tmp_path, monkeypatch, capsys, pc_events, redux_packets, extra_args=(), name_out="gpucap-test", ref_name="ref.png"):
    """The run on a scene with one white rectangle: (a) equals the PC picture, Redux's GPU is mocked to draw one pixel differently, and
    Redux's picture of the game is the PC's. `pc_events` are the chunks after the start state; `redux_packets` the probe's commands."""
    import shutil
    out = gc.BUILD / "pc" / name_out
    shutil.rmtree(out, ignore_errors=True)
    sc = rv.Scene("gpucap-test", 0, 0, scene_words(pc_events))
    vram = bytearray(rv.VRAM_BYTES)
    for y in range(4, 6):
        for x in range(4, 6):
            struct.pack_into("<H", vram, 2 * (y * 1024 + x), 0x7FFF)
    ours = bytes(vram)
    theirs = bytearray(vram)
    struct.pack_into("<H", theirs, 2 * (4 * 1024 + 4), 0x7FFE)
    disp = gc.Display(0, 0, 1, 0)

    def fake_capture(moment, lead, scn, pic, log, timeout):
        scn.write_bytes(rv.write_scenes([sc]))
        gc.write_png(pic, 320, 240, gc.display_rgb(ours, disp))
        return {"moment": moment, "file": str(scn), "words": 10, "prims": 1, "pass": 1, "cd": 12, "since": 1100, "vblank": 1,
                "hash": gc.vram_hash(ours), "sx": 0, "sy": 0, "mode": 1}

    def fake_words(args, moment, lead, out_dir, parent):
        rec = {"spec": moment, "pass": 5559, "cd": 12, "since": 1100, "w": 320, "h": 240, "bpp": 16, "bytes": 153600}
        return rec, redux_packets, gc.display_rgb(bytes(theirs), disp), bytes(theirs)

    monkeypatch.setattr(gc, "run_capture", fake_capture)
    monkeypatch.setattr(gc, "run_ours", lambda exporter, scn, o: ours)
    monkeypatch.setattr(gc, "run_theirs", lambda redux, scene, work, timeout, log: bytes(theirs))
    monkeypatch.setattr(gc, "run_words", fake_words)
    exporter = tmp_path / "exp"
    exporter.write_text("")
    redux = tmp_path / "redux"
    redux.write_text("")
    ref = out / ref_name
    out.mkdir(parents=True)
    gc.write_png(ref, 320, 240, gc.display_rgb(ours, disp))
    rc = gc.main(["--out", str(out), "--exporter", str(exporter), "--redux", str(redux), "--redux-picture", str(ref), *extra_args])
    cap = capsys.readouterr()
    shutil.rmtree(out, ignore_errors=True)
    return rc, cap.out, cap.err


def test_whole_run_with_mocks(tmp_path, monkeypatch, capsys):
    rc, text, _ = whole_run(tmp_path, monkeypatch, capsys, chunk(rv.KIND_GP0_CMD, 0xE4000000 | 255 | (239 << 10))
                            + chunk(rv.KIND_GP0_CMD, 0x60FFFFFF, vert(4, 4), vert(2, 2)), [])
    assert rc == 0, text
    assert "(a) vs the PC's picture: MATCH" in text
    assert "1 px differ" in text
    assert "the renderers differ on the same words (1 px)" not in text or "gpu_soft against Redux's GPU" in text


def test_the_command_comparison_prints_no_packet_words(tmp_path, monkeypatch, capsys):
    """The OT commands differ in one word; the report names kind, size, index, slot, packet address and coordinates, never the words."""
    pc = mark(3) + chunk(rv.KIND_GP0_CMD, *SYNTH_WORDS)
    redux = [(1, 0x1004, 0x2100, [0x60A1B2C4, vert(4, 4), vert(2, 2)])]
    rc, out, err = whole_run(tmp_path, monkeypatch, capsys, pc, redux, ["--redux-words"], "gpucap-test-words")
    assert rc == 0, out + err
    assert "OT input only (partial)" in out and "first differ at command 0" in out
    # decoded coordinates (width/height from the size word)
    assert "PC:    rect-var flat (cmd 60), 3 words, vertices (4,4) (6,6)" in out
    assert "DrawOTag call 1, OT slot at 0x001004, packet at 0x002100" in out and "1 of 3 word positions differ" in out
    for words in (SYNTH_WORDS, [0x60A1B2C4]):
        for w in words:
            assert f"{w:08x}" not in (out + err).lower(), f"a packet word {w:08x} reached the output"
    assert "a1b2c" not in (out + err).lower()


def test_equal_ot_input_plus_a_direct_pc_command_is_not_a_difference(tmp_path, monkeypatch, capsys):
    """The PC also sent a PutDrawEnv-like command straight to the GPU, which Redux's OT probe cannot see: the OT lists are equal."""
    pc = chunk(rv.KIND_GP0_CMD, 0xE1000002) + mark(3) + chunk(rv.KIND_GP0_CMD, *SYNTH_WORDS)
    redux = [(1, 0x1004, 0x2100, list(SYNTH_WORDS))]
    rc, out, err = whole_run(tmp_path, monkeypatch, capsys, pc, redux, ["--redux-words"], "gpucap-test-direct")
    assert rc == 0, out + err
    assert "the PC's 1 commands in ordering-table packets against the 1 Redux's probe saw" in out
    assert "not compared: 1 commands the PC sent directly to the GPU (command bytes: E1 x1)" in out
    assert "identical word for word" in out and "first differ" not in out
    assert "OT input only: the directly sent commands, GP1 words and upload data were not compared" in out


def test_reject_collisions(tmp_path):
    a, b, c = tmp_path / "a", tmp_path / "b", tmp_path / "c"
    for f in (a, b, c):
        f.write_text("x")
    gc.reject_collisions([(a, "one"), (b, "two")], [(c, "in")])                                  # distinct: fine
    gc.reject_collisions([(a, "one")], [(c, "in"), (c, "in again")])                              # two inputs may be one file
    with pytest.raises(gc.SetupError, match="same file"):
        gc.reject_collisions([(a, "one"), (a, "two")], [])
    with pytest.raises(gc.SetupError, match="the reference and the picture"):
        gc.reject_collisions([(a, "the picture")], [(a, "the reference")])        # the message names both
    link = tmp_path / "link"
    link.symlink_to(a)
    with pytest.raises(gc.SetupError, match="same file"):
        gc.reject_collisions([(a, "out")], [(link, "in via a symbolic link")])
    hard = tmp_path / "hard"
    import os
    os.link(b, hard)
    with pytest.raises(gc.SetupError, match="same file"):
        gc.reject_collisions([(b, "out")], [(hard, "in via a hard link")])
    gc.reject_collisions([(tmp_path / "new1", "o1"), (tmp_path / "new2", "o2")], [])             # not yet existing: by path


def test_cli_refuses_the_reference_picture_as_an_output_before_writing(tmp_path, monkeypatch, capsys):
    """--redux-picture naming the file the run would write as the (b) picture: refused, the reference untouched, nothing created."""
    import shutil
    out = gc.BUILD / "pc" / "gpucap-test-alias"
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    ref = out / "b-a.png"
    ref.write_bytes(b"reference bytes")
    exporter, redux = tmp_path / "exp", tmp_path / "redux"
    exporter.write_text("")
    redux.write_text("")
    called = []
    monkeypatch.setattr(gc, "run_capture", lambda *a, **k: called.append("capture"))
    try:
        rc = gc.main(["--out", str(out), "--name", "a", "--exporter", str(exporter), "--redux", str(redux), "--redux-picture", str(ref)])
        err = capsys.readouterr().err
        assert rc == 2 and "--redux-picture" in err and "same file" in err, err
        assert ref.read_bytes() == b"reference bytes" and called == [] and sorted(p.name for p in out.iterdir()) == ["b-a.png"]
    finally:
        shutil.rmtree(out, ignore_errors=True)


def test_cli_refuses_a_words_log_that_is_another_output(tmp_path, monkeypatch, capsys):
    import shutil
    out = gc.BUILD / "pc" / "gpucap-test-alias2"
    shutil.rmtree(out, ignore_errors=True)
    exporter, redux = tmp_path / "exp", tmp_path / "redux"
    exporter.write_text("")
    redux.write_text("")
    monkeypatch.setattr(gc, "run_capture", lambda *a, **k: pytest.fail("the capture ran"))
    try:
        for target in ("a.scn", "ours/0000.vram", "pc-a.png", "redux-a.vram"):
            rc = gc.main(["--out", str(out), "--name", "a", "--exporter", str(exporter), "--redux", str(redux), "--redux-words",
                          "--keep-words-log", str(out / target), "--keep-redux-vram"])
            err = capsys.readouterr().err
            assert rc == 2 and "same file" in err, (target, err)
            assert not out.exists()                                     # nothing was created
    finally:
        shutil.rmtree(out, ignore_errors=True)


def test_cli_refuses_a_name_with_a_path(capsys):
    assert gc.main(["--name", "../x"]) == 2
    assert "--name" in capsys.readouterr().err


# --- the real pc_game's --dump-gpu-at / --gpu-lead arguments (skipped when the program is not built; every case ends before the disc
# image is opened) ---

PROGRAM = ROOT / "build" / "pc" / "pc_game"
needs_game = pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_game is not built (make pc-game)")


def run_game(*args):
    import resource
    import subprocess

    def limits():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    return subprocess.run([str(PROGRAM), *args], capture_output=True, text=True, timeout=60, preexec_fn=limits,
                          env={"MML_PC_MISSING": "abort"})


@needs_game
@pytest.mark.parametrize("args, why", [
    (["--dump-gpu-at", "pass:0", "build/pc/x.scn"], "--dump-gpu-at: the moment is not pass:P or cd:N+K"),
    (["--dump-gpu-at", "pass:5"], "unknown or incomplete argument"),
    (["--dump-gpu-at", "pass:5", ""], "--dump-gpu-at: no file name"),
    (["--dump-gpu-at", "pass:5", "build/pc/x.scn", "--dump-gpu-at", "pass:9", "build/pc/y.scn"], "only one capture a run"),
    (["--gpu-lead", "3"], "--gpu-lead needs --dump-gpu-at"),
    (["--dump-gpu-at", "pass:5", "build/pc/x.scn", "--gpu-lead", "0"], "--gpu-lead is not a count in 1..64"),
    (["--dump-gpu-at", "pass:5", "build/pc/x.scn", "--gpu-lead", "65"], "--gpu-lead is not a count in 1..64"),
    (["--dump-gpu-at", "pass:5", "build/pc/x.scn", "--gpu-lead", "x"], "--gpu-lead is not a count in 1..64"),
    (["--dump-gpu-at", "pass:3", "build/pc/x.scn"], "the moment's count must exceed --gpu-lead 3"),
    (["--dump-gpu-at", "pass:5", "/tmp/x.scn"], "not under the repository's build/ directory"),
    (["--dump-gpu-at", "pass:5", "build/pc/x.scn", "--dump-at", "pass:9", "build/pc/x.scn"],
     "the destination is the one of dump 1 as well"),
    (["--dump-gpu-at", "pass:5", "build/pc/x.scn", "--window", "--exit-after-dumps"], "neither --window nor --ramhash"),
])
def test_pc_game_refuses_bad_dump_gpu_at_arguments(args, why):
    p = run_game(*args)
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: ") and why in p.stderr, (p.returncode, p.stderr)
    assert not (ROOT / "build" / "pc" / "x.scn").exists() and not (ROOT / "build" / "pc" / "y.scn").exists()


def test_game_run_knows_the_gpu_capture_option():
    import game_run
    ok, msg = game_run.classify(1, "pc_game: --dump-gpu-at cd:7+3: the run ended at pass 12\n")
    assert not ok and msg == "pc-game: FAIL (--dump-gpu-at cd:7+3: the run ended at pass 12)"


# --- the web server's listening address (Redux binds 0.0.0.0 unless tools/redux-patches/0002-webserver-loopback.patch is built in) ---

TCP_HEAD = "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"


def tcp_row(addr, port, state, inode):
    return f"   0: {addr}:{port:04X} 00000000:0000 {state} 00000000:00000000 00:00000000 00000000  1000        0 {inode} 1 0\n"


def test_listeners_picks_the_listening_sockets_of_the_port():
    text = (TCP_HEAD + tcp_row("0100007F", 8080, "0A", 111) + tcp_row("00000000", 8081, "0A", 222) +
            tcp_row("0100007F", 8080, "01", 333))
    assert gc.listeners(8080, text) == [("0100007F", 111)]
    assert gc.listeners(8081, text) == [("00000000", 222)]
    assert gc.listeners(9, text) == []


@pytest.mark.parametrize("addr,loop", [("0100007F", True), ("0200007F", True), ("00000000", False), ("0100A8C0", False),
                                       ("00000000000000000000000001000000", True), ("00000000000000000000000000000000", False),
                                       ("0000000000000000FFFF00000100007F", True), ("0000000000000000FFFF00000100A8C0", False)])
def test_is_loopback(addr, loop):
    assert gc.is_loopback(addr) is loop


def fake_proc(tmp_path, rows, holder_pid=None, inode=0):
    (tmp_path / "net").mkdir()
    (tmp_path / "net" / "tcp").write_text(TCP_HEAD + "".join(rows))
    (tmp_path / "net" / "tcp6").write_text(TCP_HEAD)
    if holder_pid:
        fd = tmp_path / str(holder_pid) / "fd"
        fd.mkdir(parents=True)
        os.symlink(f"socket:[{inode}]", fd / "7")
    return tmp_path


def test_guard_listener_accepts_a_loopback_listener(tmp_path):
    proc = fake_proc(tmp_path, [tcp_row("0100007F", 8080, "0A", 111)])
    out = {}
    gc.guard_listener(8080, out, 2, proc=str(proc))
    assert out == {"listening": True}


def test_guard_listener_names_an_open_listener_and_stops_its_owner(tmp_path, monkeypatch):
    proc = fake_proc(tmp_path, [tcp_row("00000000", 8080, "0A", 111)], holder_pid=4242, inode=111)
    killed = []
    monkeypatch.setattr(gc.os, "kill", lambda pid, sig: killed.append((pid, sig)))
    out = {}
    gc.guard_listener(8080, out, 2, proc=str(proc))
    assert out == {"open": "00000000"} and killed == [(4242, signal.SIGTERM)]


def test_guard_listener_without_kill_only_reports(tmp_path, monkeypatch):
    proc = fake_proc(tmp_path, [tcp_row("00000000", 8080, "0A", 111)], holder_pid=4242, inode=111)
    monkeypatch.setattr(gc.os, "kill", lambda pid, sig: pytest.fail("killed"))
    out = {}
    gc.guard_listener(8080, out, 2, kill=False, proc=str(proc))
    assert out == {"open": "00000000"}


def test_guard_listener_gives_up_without_a_listener(tmp_path):
    proc = fake_proc(tmp_path, [])
    out = {}
    gc.guard_listener(8080, out, 0.3, proc=str(proc))
    assert out == {}
