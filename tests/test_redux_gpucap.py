"""tools/pc/redux_gpucap.py (the GPU input capture comparison) with the game and Redux mocked: the capture line, the command parser, the
stream comparison, the picture comparison and attribution, the CLI's setup errors and a whole run on a small synthetic scene."""
import os
import re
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
    """The metadata chunk gpucap.c writes before an ordering-table packet: kind 4, the packet's word count."""
    return chunk(rv.KIND_META, n)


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


def test_a_game_nop_keeps_its_provenance_and_stays_in_the_comparison():
    """A direct NOP and a NOP inside a packet, both with the bit pattern the old in-band marker used (0x0054nnnn): each is a command of the
    game's, direct or OT by where it came from; nothing is read as a marker."""
    nop = 0x00540001
    ev = chunk(rv.KIND_GP0_CMD, nop) + chunk(rv.KIND_GP0_CMD, 0xE1000000) + mark(1) + chunk(rv.KIND_GP0_CMD, nop)
    ot, direct = gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())
    assert ot == [[nop]] and direct == [[nop], [0xE1000000]]
    # the comparison sees the in-packet NOP as a command: Redux's list without it differs
    assert gc.compare_commands(ot, [(1, 0, 0, [nop])]) is None
    assert gc.compare_commands(ot, [])["index"] == 0
    # a packet of two NOPs (a NOP of 0x0054000n pattern with a count of two): still plain commands
    ev = mark(2) + chunk(rv.KIND_GP0_CMD, 0x00540002) + chunk(rv.KIND_GP0_CMD, 0x00540001)
    ot, direct = gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())
    assert ot == [[0x00540002], [0x00540001]] and direct == []


def test_an_upload_across_two_packets_counts_both_packets_words():
    """The header in one packet and its image words in the next, metadata between: the data words belong to the second packet."""
    ev = (mark(3) + chunk(rv.KIND_GP0_CMD, 0xA0000000, 0, 0x00020002) + mark(2) + chunk(rv.KIND_GP0_DATA, 7, 8)
          + chunk(rv.KIND_GP0_CMD, 0xE1000000))
    ot, direct = gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())
    assert ot == [[0xA0000000, 0, 0x00020002]] and direct == [[0xE1000000]]
    # a command completed in the second of two deliveries (recorded after both records) takes its words from both
    ev = mark(2) + mark(2) + chunk(rv.KIND_GP0_CMD, 0x60000000, vert(1, 1), vert(2, 2), 9)
    assert gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())[0] == [[0x60000000, vert(1, 1), vert(2, 2), 9]]


@pytest.mark.parametrize("ev", [
    mark(2) + chunk(rv.KIND_GP0_CMD, 0xE1000000),                                    # the packet's second word never comes
    mark(1) + chunk(rv.KIND_GP0_CMD, 0x60000000, 1, 2),                              # a command longer than the packet
    mark(2) + chunk(rv.KIND_GP1, 0x03000000) + chunk(rv.KIND_GP0_CMD, 0xE1000000, 0xE2000000),   # a GP1 chunk inside a packet
    chunk(rv.KIND_META, 1, 2),                                                       # a metadata chunk of two words
])
def test_pc_commands_refuses_counts_that_do_not_frame(ev):
    with pytest.raises(gc.RunError, match="frame|incomplete|exactly one"):
        gc.pc_commands(rv.Scene("x", 0, 0, scene_words(ev)).chunks())


def test_scene_metadata_never_reaches_a_gpu():
    """The guest's words and the pack leave the metadata chunks out; the parser knows kind 4 and refuses the old magic by name."""
    ev = chunk(rv.KIND_GP0_CMD, 0xE1000000) + mark(1) + chunk(rv.KIND_GP0_CMD, 0xE2000000)
    sc = rv.Scene("x", 0, 0, scene_words(ev))
    assert len(sc.guest_words()) == len(sc.words) - 8
    assert [k for k, _ in rv.Scene("x", 0, 0, sc.guest_words()).chunks()].count(rv.KIND_META) == 0
    pack, index = rv.make_pack([sc])
    assert pack == sc.guest_words() and index == [(0, len(sc.guest_words()))]
    assert rv.parse_scenes(rv.write_scenes([sc]))[0] == sc
    with pytest.raises(ValueError, match="old scenes file"):
        rv.parse_scenes(b"GPUSCN01" + struct.pack("<I", 0))
    with pytest.raises(ValueError, match="bad chunk header"):
        rv.Scene("x", 0, 0, chunk(5, 1)).chunks()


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


BIOS = "SCPH-7001 (US) (502224b6)"


def whole_run(tmp_path, monkeypatch, capsys, pc_events, redux_packets, extra_args=(), name_out="gpucap-test", ref_name="ref.png",
              bios_b=BIOS, bios_game=BIOS, real_redux=False):
    """The run on a scene with one white rectangle: (a) equals the PC picture, Redux's GPU is mocked to draw one pixel differently, and
    Redux's picture of the game is the PC's. `pc_events` are the chunks after the start state; `redux_packets` the probe's commands.
    `real_redux`: run_theirs and run_words are the real adapters, and only `smoke.run_group` (Redux itself), the guest build, the ELF symbols
    and the web-server fetch are replaced, with Redux's start-up lines `bios_b` / `bios_game` (None or "?" = no line)."""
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
        return rec, redux_packets, gc.display_rgb(bytes(theirs), disp), bytes(theirs), bios_game

    monkeypatch.setattr(gc, "run_capture", fake_capture)
    monkeypatch.setattr(gc, "run_ours", lambda exporter, scn, o: ours)
    extra_args = list(extra_args)
    if real_redux:
        import smoke

        def lines_of(bios):
            return () if bios in (None, "?") else (f"Known BIOS detected: {bios}",)

        def fake_group(cmd, cwd, env, timeout, **kw):
            run = smoke.Run()
            run.returncode = 0
            if "MML_VRAM_PLAN" in env:                                 # Redux's GPU on the captured words (rv.run_redux)
                plan = Path(env["MML_VRAM_PLAN"]).read_text()
                (Path(re.search(r'out="([^"]*)"', plan).group(1)) / "0000.vram").write_bytes(bytes(theirs))
                Path(env["MML_VRAM_RESULT"]).write_text("PASS\n")
                run.bios_lines.extend(lines_of(bios_b))
            else:                                                      # Redux running the game (gpuwords_probe.lua)
                Path(env["MML_GW_LOG"]).write_text(log_text(redux_packets))
                Path(env["MML_GW_RAW"]).write_bytes(bytes(153600))
                Path(env["MML_SMOKE_RESULT"]).write_text("gpuwords-probe done\n")
                run.bios_lines.extend(lines_of(bios_game))
            return run

        for name in ("ROCK_NEO.EXE", "main.elf", "MML.bin"):
            (tmp_path / name).write_bytes(b"x")
        (tmp_path / "MML.cue").write_text('FILE "MML.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
        extra_args += ["--cue", str(tmp_path / "MML.cue"), "--elf", str(tmp_path / "main.elf"), "--exe", str(tmp_path / "ROCK_NEO.EXE")]
        monkeypatch.setattr(smoke, "run_group", fake_group)
        monkeypatch.setattr(rv, "build_player", lambda work, big=False: (work / "player.exe", {"in_size": 1 << 20}))
        monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [("DrawOTag", 0x80070000, 4, "func")])
        monkeypatch.setattr(smoke, "write_syms", lambda elf, path, ranges=None: Path(path).write_text("return {}\n"))
        monkeypatch.setattr(gc.redux_frame, "probe_syms", lambda symbols, exe: {"Main_gp": 1, "Main_entry": 2, "Loop_top": 3, "Cd_request_finish": 4})
        monkeypatch.setattr(gc, "fetch_vram", lambda flag, port, timeout, fetched: fetched.update(vram=bytes(theirs)))
    else:
        monkeypatch.setattr(gc, "run_theirs", lambda redux, scene, work, timeout, log: (bytes(theirs), bios_b))
        monkeypatch.setattr(gc, "run_words", fake_words)
    monkeypatch.setattr(gc, "webserver_loopback_build", lambda redux: True)       # the web-server rule has its own tests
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


def test_the_bios_of_both_redux_runs_is_named(tmp_path, monkeypatch, capsys):
    rc, out, err = whole_run(tmp_path, monkeypatch, capsys, mark(3) + chunk(rv.KIND_GP0_CMD, *SYNTH_WORDS), [(1, 0x1004, 0x2100, list(SYNTH_WORDS))],
                             ["--redux-words"], "gpucap-test-bios")
    assert rc == 0, out + err
    assert f"gpucap: Redux's GPU ran on BIOS {BIOS}" in out and f"gpucap: Redux running the game ran on BIOS {BIOS}" in out


def real_words_run(tmp_path, monkeypatch, capsys, name_out, **kw):
    return whole_run(tmp_path, monkeypatch, capsys, mark(3) + chunk(rv.KIND_GP0_CMD, *SYNTH_WORDS), [(1, 0x1004, 0x2100, list(SYNTH_WORDS))],
                     ["--redux-words"], name_out, real_redux=True, **kw)


def test_the_real_adapters_carry_both_runs_bioses_from_the_startup_lines(tmp_path, monkeypatch, capsys):
    rc, out, err = real_words_run(tmp_path, monkeypatch, capsys, "gpucap-test-real1")
    assert rc == 0, out + err
    assert f"gpucap: Redux's GPU ran on BIOS {BIOS}" in out and f"gpucap: Redux running the game ran on BIOS {BIOS}" in out


def test_the_real_adapters_fail_when_the_two_runs_loaded_different_bioses(tmp_path, monkeypatch, capsys):
    rc, out, err = real_words_run(tmp_path, monkeypatch, capsys, "gpucap-test-real2", bios_game="SCPH-5501 (US) (8d8cb0c8)")
    assert rc == 1 and "different BIOSes" in out + err and "Redux running the game ran on" not in out


def test_the_real_adapters_record_an_unknown_bios_without_a_startup_line(tmp_path, monkeypatch, capsys):
    rc, out, err = real_words_run(tmp_path, monkeypatch, capsys, "gpucap-test-real3", bios_b=None, bios_game=None)
    assert rc == 0, out + err
    assert out.count("BIOS unknown (Redux printed no BIOS start-up line)") == 2


def test_no_bios_line_is_said_and_not_a_failure(tmp_path, monkeypatch, capsys):
    rc, out, err = whole_run(tmp_path, monkeypatch, capsys, b"", [], name_out="gpucap-test-nobios", bios_b="?")
    assert rc == 0, out + err
    assert "gpucap: Redux's GPU ran on BIOS unknown (Redux printed no BIOS start-up line)" in out


def test_the_two_redux_runs_on_different_bioses_fail(tmp_path, monkeypatch, capsys):
    rc, out, err = whole_run(tmp_path, monkeypatch, capsys, mark(3) + chunk(rv.KIND_GP0_CMD, *SYNTH_WORDS), [(1, 0x1004, 0x2100, list(SYNTH_WORDS))],
                             ["--redux-words"], "gpucap-test-bios2", bios_game="SCPH-5501 (US) (8d8cb0c8)")
    assert rc == 1 and "different BIOSes" in out + err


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
    clean = (out + err).lower().replace(str(ROOT).lower(), "").replace(str(tmp_path).lower(), "")
    for words in (SYNTH_WORDS, [0x60A1B2C4]):
        for w in words:
            assert f"{w:08x}" not in clean, f"a packet word {w:08x} reached the output"
    assert "a1b2c" not in clean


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
    monkeypatch.setattr(gc, "webserver_loopback_build", lambda redux: True)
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
    return subprocess.run([str(PROGRAM), "--no-card1", *args], capture_output=True, text=True, timeout=60, preexec_fn=limits,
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


def synthetic_cli(tmp_path, monkeypatch, cue_text='FILE "disc.bin" BINARY\n  TRACK 01 MODE2/2352\n'):
    """A synthetic --cue with a BIN beside it, an exporter and a Redux stand-in, and a capture that must not run: (argv base, cue, bin)."""
    cue, binf = tmp_path / "disc.cue", tmp_path / "disc.bin"
    cue.write_text(cue_text)
    binf.write_bytes(b"disc image bytes")
    exporter, redux = tmp_path / "exp", tmp_path / "redux"
    exporter.write_text("")
    redux.write_text("")
    monkeypatch.setattr(gc, "run_capture", lambda *a, **k: pytest.fail("the capture ran"))
    monkeypatch.setattr(gc, "webserver_loopback_build", lambda redux: True)
    return ["--cue", str(cue), "--exporter", str(exporter), "--redux", str(redux), "--redux-words"], cue, binf


def test_cli_refuses_a_words_log_that_is_the_cues_bin(tmp_path, monkeypatch, capsys):
    """--keep-words-log naming the BIN the cue lists (a file the Redux step reads): refused before any write or subprocess."""
    import shutil
    base, cue, binf = synthetic_cli(tmp_path, monkeypatch)
    out = gc.BUILD / "pc" / "gpucap-test-alias3"
    shutil.rmtree(out, ignore_errors=True)
    # the BIN must be under build/ for the words log to be allowed to name it: a synthetic one there
    bdir = gc.BUILD / "pc" / "gpucap-test-bin"
    shutil.rmtree(bdir, ignore_errors=True)
    bdir.mkdir(parents=True)
    try:
        binf2, cue2 = bdir / "disc.bin", bdir / "disc.cue"
        shutil.copy(binf, binf2)
        shutil.copy(cue, cue2)
        base[base.index("--cue") + 1] = str(cue2)
        rc = gc.main([*base, "--out", str(out), "--name", "a", "--keep-words-log", str(binf2)])
        err = capsys.readouterr().err
        assert rc == 2 and "same file" in err and "BIN" in err, err
        assert binf2.read_bytes() == b"disc image bytes" and not out.exists()
    finally:
        shutil.rmtree(bdir, ignore_errors=True)
        shutil.rmtree(out, ignore_errors=True)


def test_cli_refuses_a_words_log_that_is_the_bin_beside_a_symlinked_cue(tmp_path, monkeypatch, capsys):
    """--cue is a link into another directory: the Redux step reads the BIN beside the *resolved* cue, so that is the file the words log
    may not replace (the BIN beside the link is a different, absent file). Refused before any capture, emulator or output."""
    import shutil
    base, cue, binf = synthetic_cli(tmp_path, monkeypatch)
    out = gc.BUILD / "pc" / "gpucap-test-alias5"
    root = gc.BUILD / "pc" / "gpucap-test-link"
    for d in (out, root):
        shutil.rmtree(d, ignore_errors=True)
    (root / "images").mkdir(parents=True)
    try:
        real_bin = root / "images" / "disc.bin"
        shutil.copy(binf, real_bin)
        shutil.copy(cue, root / "images" / "source.cue")
        link = root / "cue-link.cue"
        link.symlink_to(Path("images") / "source.cue")
        base[base.index("--cue") + 1] = str(link)
        rc = gc.main([*base, "--out", str(out), "--name", "a", "--keep-words-log", str(real_bin)])
        err = capsys.readouterr().err
        assert rc == 2 and "same file" in err and "BIN" in err, err
        assert real_bin.read_bytes() == b"disc image bytes" and not out.exists()
        assert gc.cue_images(link) == [root / "disc.bin"]                         # the capture's reader: beside the path as given
        assert gc.cue_images(link, resolve=True) == [(root / "images").resolve() / "disc.bin"]
    finally:
        for d in (out, root):
            shutil.rmtree(d, ignore_errors=True)


def test_cli_refuses_a_words_log_that_is_the_capture_program(tmp_path, monkeypatch, capsys):
    """--keep-words-log naming the capture program (pc_game): refused, the program untouched, nothing created. The program is a synthetic
    file under build/ (gc.CAPTURE_PROGRAM pointed at it), never the real binary."""
    import shutil
    base, cue, binf = synthetic_cli(tmp_path, monkeypatch)
    out = gc.BUILD / "pc" / "gpucap-test-alias4"
    prog_dir = gc.BUILD / "pc" / "gpucap-test-prog"
    shutil.rmtree(out, ignore_errors=True)
    shutil.rmtree(prog_dir, ignore_errors=True)
    prog_dir.mkdir(parents=True)
    prog = prog_dir / "pc_game"
    prog.write_bytes(b"program bytes")
    monkeypatch.setattr(gc, "CAPTURE_PROGRAM", prog)
    try:
        rc = gc.main([*base, "--out", str(out), "--name", "a", "--keep-words-log", str(prog)])
        err = capsys.readouterr().err
        assert rc == 2 and "same file" in err and "capture program" in err, err
        assert prog.read_bytes() == b"program bytes" and not out.exists()
    finally:
        shutil.rmtree(prog_dir, ignore_errors=True)
        shutil.rmtree(out, ignore_errors=True)


def test_run_inputs_lists_every_file_a_step_reads(tmp_path):
    cue = tmp_path / "x.cue"
    cue.write_text('FILE "a.bin" BINARY\nFILE "b.bin" BINARY\n')
    assert gc.cue_images(cue) == [tmp_path / "a.bin", tmp_path / "b.bin"] and gc.cue_images(tmp_path / "missing.cue") == []

    class A:
        pass
    a = A()
    a.cue, a.elf, a.exe, a.redux, a.exporter = str(cue), "e.elf", "e.exe", "redux", "exp"
    got = {str(p): what for p, what in gc.run_inputs(a, Path("ref.png"))}
    for must in (str(tmp_path / "a.bin"), str(tmp_path / "b.bin"), str(gc.CAPTURE_PROGRAM), str(gc.GAME_RUN), "ref.png"):
        assert must in got, must
    assert str(ROOT / gc.game_run_default_cue()) in got          # the image pc_game itself opens


# --- the web server's listening address: Redux binds 0.0.0.0 unless the build has tools/redux-patches/0002-webserver-loopback.patch ---

class WA:
    def __init__(self, redux, words=True, allow=False):
        self.redux, self.redux_words, self.allow_open_webserver = redux, words, allow


def fake_script(tmp_path, rc):
    f = tmp_path / f"build_redux_{rc}.sh"
    f.write_text(f"#!/bin/sh\n[ \"$1 $2\" = '--check-stamp pcsx-redux-build' ] && exit {rc}\nexit 2\n")
    f.chmod(0o755)
    return f


def test_webserver_policy_allows_a_current_build(tmp_path, monkeypatch):
    redux = tmp_path / "pcsx-redux"
    redux.write_text("")
    monkeypatch.setattr(gc, "BUILT_REDUX", redux)
    monkeypatch.setattr(gc, "BUILD_REDUX", fake_script(tmp_path, 0))
    assert gc.webserver_loopback_build(redux)
    gc.require_webserver_policy(WA(redux))                          # no exception


def test_webserver_policy_refuses_a_stale_or_missing_stamp_and_another_binary(tmp_path, monkeypatch):
    redux, other = tmp_path / "pcsx-redux", tmp_path / "other"
    redux.write_text("")
    other.write_text("")
    monkeypatch.setattr(gc, "BUILT_REDUX", redux)
    monkeypatch.setattr(gc, "BUILD_REDUX", fake_script(tmp_path, 1))
    with pytest.raises(gc.SetupError, match="make redux"):
        gc.require_webserver_policy(WA(redux))
    monkeypatch.setattr(gc, "BUILD_REDUX", fake_script(tmp_path, 0))
    with pytest.raises(gc.SetupError, match="make redux"):          # a current stamp, but --redux is not the built binary
        gc.require_webserver_policy(WA(other))
    gc.require_webserver_policy(WA(other, words=False))             # without --redux-words the server is never started


def test_webserver_policy_override_warns(tmp_path, monkeypatch, capsys):
    redux = tmp_path / "pcsx-redux"
    redux.write_text("")
    monkeypatch.setattr(gc, "BUILT_REDUX", redux)
    monkeypatch.setattr(gc, "BUILD_REDUX", fake_script(tmp_path, 1))
    gc.require_webserver_policy(WA(redux, allow=True))
    err = capsys.readouterr().err
    assert "warning" in err and "every interface" in err


def test_cli_refuses_redux_words_before_any_subprocess_on_a_stale_stamp(tmp_path, monkeypatch, capsys):
    """Exit 2 naming `make redux`, with no capture and no scratch directory made."""
    import shutil
    base, cue, binf = synthetic_cli(tmp_path, monkeypatch)
    monkeypatch.setattr(gc, "webserver_loopback_build", lambda redux: False)
    out = gc.BUILD / "pc" / "gpucap-test-policy"
    shutil.rmtree(out, ignore_errors=True)
    rc = gc.main([*base, "--out", str(out), "--name", "a"])
    err = capsys.readouterr().err
    assert rc == 2 and "make redux" in err and not out.exists(), err


def test_build_redux_check_stamp_follows_the_patch_set(tmp_path):
    """tools/build_redux.sh's read-only --check-stamp on a copy of the script, lock and patches: current stamp and binary -> 0; no stamp,
    a stale stamp, no binary, an edited patch or an unknown stage -> not 0. The checkout under test is never touched."""
    import shutil
    import subprocess
    root = tmp_path / "repo"
    (root / "tools").mkdir(parents=True)
    shutil.copy(ROOT / "tools" / "build_redux.sh", root / "tools")
    shutil.copy(ROOT / "tools" / "redux.lock", root / "tools")
    shutil.copytree(ROOT / "tools" / "redux-patches", root / "tools" / "redux-patches")
    script = root / "tools" / "build_redux.sh"

    def run(*a):
        return subprocess.run([str(script), *a], capture_output=True, text=True)
    bid = run("--print-build-id").stdout.strip()
    assert len(bid) == 64
    assert run("--check-stamp", "pcsx-redux-build").returncode == 1            # no stamp, no binary
    assert not (root / "bin").exists()                                         # read-only: nothing created
    stamp = root / "bin" / ".stamps" / "pcsx-redux-build.stamp"
    stamp.parent.mkdir(parents=True)
    stamp.write_text(f"BUILD_ID={bid}\n")
    assert run("--check-stamp", "pcsx-redux-build").returncode == 1            # stamp but no binary
    exe = root / "bin" / "pcsx-redux" / "pcsx-redux"
    exe.parent.mkdir(parents=True)
    exe.write_text("#!/bin/sh\n")
    exe.chmod(0o755)
    assert run("--check-stamp", "pcsx-redux-build").returncode == 0
    assert run("--check-stamp", "sdl3").returncode == 2
    stamp.write_text("BUILD_ID=" + "0" * 64 + "\n")
    assert run("--check-stamp", "pcsx-redux-build").returncode == 1            # stale stamp
    stamp.write_text(f"BUILD_ID={bid}\n")
    patch = root / "tools" / "redux-patches" / "0002-webserver-loopback.patch"
    patch.write_text(patch.read_text() + "\n")
    assert run("--print-build-id").stdout.strip() != bid                         # the patch set is part of BUILD_ID
    assert run("--check-stamp", "pcsx-redux-build").returncode == 1
