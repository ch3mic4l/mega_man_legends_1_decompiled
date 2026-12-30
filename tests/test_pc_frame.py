"""tools/pc/redux_frame.py, tools/pc/frame_run.py and redux/frame_probe.lua without Redux and without game data: the moment list and its
grammar, the picture conversions (1555 to RGB, our PNG writer and reader), the probe's log and its validation, the result file, the
runner with Redux mocked (smoke.run_group), the comparison (pixels, state words, the acknowledged list, PENDING), the CLI with pc_game
mocked, and static checks of the probe. Synthetic data only."""
import json
import re
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import frame_run as fr  # noqa: E402
import game_run  # noqa: E402
import psxexe  # noqa: E402
import redux_frame as rf  # noqa: E402
import redux_otmap  # noqa: E402
import smoke  # noqa: E402

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); its pc_game tests share build/pc/padtest-work (the press files, the Jev logs and FIFOs; three parameter cases write one bad-route-test.txt), so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = pytest.mark.xdist_group("pc_frame_padtest_work")

W, H = 8, 4


def moments_yaml(tmp_path, entries, name="moments.yaml"):
    p = tmp_path / name
    p.write_text("moments:\n" + "".join(f"  - {{name: {n}, spec: \"{s}\", what: {w}}}\n" for n, s, w in entries))
    return p


# --- the moment list ------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize("spec", ["pass:1", "pass:2147483647", "cd:1+1", "cd:7+300", "cd:12+2147483647"])
def test_valid_specs(spec):
    assert rf.valid_spec(spec)


@pytest.mark.parametrize("spec", ["pass:0", "pass:-1", "pass:2147483648", "pass:01", "pass:", "cd:0+5", "cd:5+0", "cd:5", "cd:+5", "cd:1+2+3",
                                  "vblank:5", "pass:5 ", " pass:5", "pass:1e3", "cd:1+5\n", "PASS:5", ""])
def test_invalid_specs(spec):
    assert not rf.valid_spec(spec)


def test_load_moments_reads_name_spec_what(tmp_path):
    p = moments_yaml(tmp_path, [("a", "pass:5", "first"), ("b-2", "cd:7+30", "second")])
    assert rf.load_moments(p) == [{"name": "a", "spec": "pass:5", "what": "first"}, {"name": "b-2", "spec": "cd:7+30", "what": "second"}]


@pytest.mark.parametrize("text, why", [
    ("moments: []\n", "no `moments:` list"),
    ("nothing: 1\n", "no `moments:` list"),
    ("moments:\n  - {name: A, spec: 'pass:5', what: x}\n", "not lower-case"),
    ("moments:\n  - {name: ../x, spec: 'pass:5', what: x}\n", "not lower-case"),
    ("moments:\n  - {name: a, spec: 'pass:0', what: x}\n", "not pass:P or cd:N+K"),
    ("moments:\n  - {name: a, spec: 5, what: x}\n", "not pass:P or cd:N+K"),
    ("moments:\n  - {name: a, spec: 'pass:5'}\n", "exactly name, spec and what"),
    ("moments:\n  - {name: a, spec: 'pass:5', what: x, extra: 1}\n", "exactly name, spec and what"),
    ("moments:\n  - {name: a, spec: 'pass:5', what: ' '}\n", "no description"),
    ("moments:\n  - {name: a, spec: 'pass:5', what: x}\n  - {name: a, spec: 'pass:6', what: y}\n", "listed twice"),
    ("moments:\n  - {name: a, spec: 'pass:5', what: x}\n  - {name: b, spec: 'pass:5', what: y}\n", "listed twice"),
    ("moments: [", ""),
])
def test_a_malformed_list_is_a_setup_error(tmp_path, text, why):
    p = tmp_path / "m.yaml"
    p.write_text(text)
    with pytest.raises(rf.SetupError) as e:
        rf.load_moments(p)
    assert why in str(e.value)


def test_the_shipped_list_is_valid():
    ms = rf.load_moments()
    assert ms and all(rf.valid_spec(m["spec"]) for m in ms)


def test_select_moments(tmp_path):
    ms = [{"name": n, "spec": f"pass:{i}", "what": "x"} for i, n in enumerate("abc", 1)]
    assert rf.select_moments(ms, []) == ms
    assert [m["name"] for m in rf.select_moments(ms, ["c", "a"])] == ["a", "c"]               # list order
    with pytest.raises(rf.SetupError, match="no such moment: z"):
        rf.select_moments(ms, ["a", "z"])


# --- the picture ----------------------------------------------------------------------------------------------------------

def test_expand_1555_is_the_displays_conversion():
    data = bytes([0x00, 0x00, 0x1F, 0x00, 0xE0, 0x03, 0x00, 0x7C, 0xFF, 0xFF, 0x21, 0x04])
    rgb = rf.expand_1555(data, 6, 1)
    assert rgb[0:3] == b"\0\0\0"
    assert rgb[3:6] == bytes([255, 0, 0])                    # red = bits 0-4
    assert rgb[6:9] == bytes([0, 255, 0])                    # green = bits 5-9
    assert rgb[9:12] == bytes([0, 0, 255])                   # blue = bits 10-14
    assert rgb[12:15] == bytes([255, 255, 255])              # the mask bit is ignored
    assert rgb[15:18] == bytes([(1 << 3) | 0, (1 << 3) | 0, (1 << 3) | 0])
    assert [rf.expand_1555(bytes([c, 0]), 1, 1)[0] for c in (0, 1, 15, 16, 30, 31)] == [0, 8, 123, 132, 247, 255]


def test_expand_refuses_a_wrong_size():
    with pytest.raises(ValueError):
        rf.expand_1555(b"\0" * 5, 1, 2)


def test_to_rgb_depths_and_a_blanked_display():
    raw16 = bytes([0x1F, 0x00] * (W * H))
    assert rf.to_rgb(raw16, W, H, 16) == bytes([255, 0, 0]) * (W * H)
    assert rf.to_rgb(bytes(range(W * H * 3 % 256)) + bytes(W * H * 3 - W * H * 3 % 256), W, H, 24)[:3] == bytes([0, 1, 2])
    assert rf.to_rgb(raw16, W, H, 16, off=1) == bytes(W * H * 3)          # off: black, whatever VRAM holds
    with pytest.raises(ValueError, match="unknown depth"):
        rf.to_rgb(raw16, W, H, 8)
    with pytest.raises(ValueError):
        rf.to_rgb(raw16[:-2], W, H, 16)
    with pytest.raises(ValueError):
        rf.to_rgb(b"\0" * 5, W, H, 24)


def picture(seed=0):
    return bytes((i * 7 + seed) & 255 for i in range(W * H * 3))


def test_png_round_trip():
    rgb = picture()
    data = rf.png_bytes(W, H, rgb)
    assert data[:8] == b"\x89PNG\r\n\x1a\n" and rf.read_png(data) == (W, H, rgb)
    with pytest.raises(ValueError):
        rf.png_bytes(W, H, rgb[:-1])


@pytest.mark.parametrize("mutate, why", [
    (lambda d: b"GIF" + d[3:], "not a PNG"),
    (lambda d: d[:-4], "no IHDR or no IEND|runs past"),
    (lambda d: d[:20] + bytes([d[20] ^ 1]) + d[21:], "bad CRC"),
    (lambda d: d[:8], "no IHDR or no IEND"),
])
def test_read_png_refuses(mutate, why):
    with pytest.raises(ValueError, match=why):
        rf.read_png(mutate(rf.png_bytes(W, H, picture())))


def test_read_png_refuses_a_filtered_row_and_other_formats():
    import struct
    import zlib

    def png(ctype, raw, depth=8):
        def chunk(kind, body):
            return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)
        return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 1, depth, ctype, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
    with pytest.raises(ValueError, match="filter other than 0"):
        rf.read_png(png(2, b"\x01" + bytes(6)))
    with pytest.raises(ValueError, match="not an 8-bit RGB"):
        rf.read_png(png(6, b"\0" + bytes(8)))
    with pytest.raises(ValueError, match="does not match the size"):
        rf.read_png(png(2, b"\0" + bytes(5)))


# --- the probe's log ------------------------------------------------------------------------------------------------------

def mline(k, spec, p=100, cd=2, since=10, frame=1700, stage=0, window=0x80010160, buf=1, counter=None, db=0x800C0CD8, off=0, sx=0, sy=0,
          mode=1, w=320, h=240, bpp=16, nbytes=None):
    counter = p - 1 if counter is None else counter
    nbytes = w * h * (2 if bpp == 16 else 3) if nbytes is None else nbytes
    return (f"moment {k} {spec} pass={p} cd={cd} since={since} frame={frame} stage={stage} window=0x{window:08x} buf={buf} counter={counter} "
            f"db=0x{db:08x} off={off} sx={sx} sy={sy} mode={mode} w={w} h={h} bpp={bpp} bytes={nbytes}\n")


MOMS = [{"name": "a", "spec": "pass:100", "what": "x"}, {"name": "b", "spec": "cd:7+5", "what": "y"}]


def synth_log(errors=0, end=True, extra=""):
    out = "frame 1\n" + mline(1, "pass:100") + mline(2, "cd:7+5", p=207, cd=7, since=5, stage=1, window=0x14, sx=0, sy=256)
    out += extra
    if end:
        out += f"end errors={errors} moments=2\n"
    return out


def test_parse_log_reads_the_moments_and_the_end():
    log = rf.parse_log(synth_log())
    assert log["version"] == 1 and log["errors"] == [] and log["end"] == {"errors": 0, "moments": 2} and not log["after_end"]
    a, b = log["moments"]
    assert (a["k"], a["spec"], a["pass"], a["window"], a["db"], a["w"], a["bytes"]) == (1, "pass:100", 100, 0x80010160, 0x800C0CD8, 320, 153600)
    assert (b["cd"], b["since"], b["sy"], b["window"]) == (7, 5, 256, 0x14)


@pytest.mark.parametrize("text", ["", "nonsense\n", "frame 2\n", "frame 1\nmoment 1 pass:1 pass=1\n", "frame 1\nmoment 1 pass:1 pass=1 cd=0 since=0 frame=1 "
                                  "stage=0 window=0x0 buf=0 counter=0 db=0x0 w=1 h=1 bpp=16 bytes=2\n"])
def test_parse_log_refuses_what_it_does_not_know(text):
    with pytest.raises(ValueError):
        rf.parse_log(text)


def test_a_clean_log_validates():
    assert rf.validate_log(rf.parse_log(synth_log()), MOMS) == []


@pytest.mark.parametrize("text, what", [
    (synth_log(end=False), "no `end` line"),
    (synth_log(extra="error 1 boom\n", errors=1), "recorded 1 error"),
    (synth_log().replace("end errors=0 moments=2", "end errors=0 moments=3"), "counts 3 moment"),
    (synth_log() + "frame 1\n", "lines after the `end` line"),
    ("frame 1\n" + mline(1, "pass:100") + "end errors=0 moments=1\n", "was never reached"),
    ("frame 1\n" + mline(1, "pass:100") + mline(2, "pass:300") + "end errors=0 moments=2\n", "moment 2 is pass:300, expected cd:7+5"),
    ("frame 1\n" + mline(1, "pass:100") + mline(2, "cd:7+5") + mline(3, "pass:9") + "end errors=0 moments=3\n", "not in the list"),
    ("frame 1\n" + mline(1, "pass:100") + mline(1, "pass:100") + "end errors=0 moments=2\n", "listed twice"),
    ("frame 1\n" + mline(1, "pass:100", nbytes=5) + mline(2, "cd:7+5") + "end errors=0 moments=2\n", "is not a picture"),
    ("frame 1\n" + mline(1, "pass:100", bpp=8) + mline(2, "cd:7+5") + "end errors=0 moments=2\n", "is not a picture"),
])
def test_validate_log_names_every_reason(text, what):
    problems = rf.validate_log(rf.parse_log(text), MOMS)
    assert any(what in pr for pr in problems), problems


def test_the_result_file_schema():
    log = rf.parse_log(synth_log())
    rgbs = [bytes(320 * 240 * 3), bytes([1]) * (320 * 240 * 3)]
    doc = rf.build_json(MOMS, log["moments"], rgbs, "abc1234", "e" * 40, 2)
    assert doc["schema"] == 1 and doc["side"] == "redux" and doc["redux"] == {"commit": "abc1234", "mode": "-interpreter -softgpu", "bios": "?",
                                                                            "runs": 2, "run_to_run_identical": True}
    m = doc["moments"][1]
    assert (m["name"], m["spec"], m["pass"], m["cd"], m["since"], m["window"], m["db"], m["sy"], m["png"]) == (
        "b", "cd:7+5", 207, 7, 5, "0x00000014", "0x800c0cd8", 256, "redux/b.png")
    assert len(m["rgb_sha1"]) == 40 and doc["moments"][0]["rgb_sha1"] != m["rgb_sha1"]
    assert json.loads(json.dumps(doc)) == doc


# --- probe_syms -----------------------------------------------------------------------------------------------------------

BASE = 0x80010000


def exe_with_loop_top(path, top, lbu=rf.LBU_V1_0_S2, addiu=rf.ADDIU_S1_S1 | 0x10):
    payload = bytearray(0x400)
    payload[top - BASE:top - BASE + 4] = lbu.to_bytes(4, "little")
    payload[top - 4 - BASE:top - BASE] = addiu.to_bytes(4, "little")
    path.write_bytes(psxexe.pack(bytes(payload), load_addr=BASE, entry=BASE))
    return path


def elf_syms(entry=BASE + 0x100):
    names = {"Game_stage": BASE + 0x300, "Game_run_frame_loop": entry, "Cd_request_finish": BASE + 0x200, "D_80098934": BASE + 0x310, "_gp": BASE + 0x320}
    return [(n, a, 4, "func") for n, a in names.items()]


def test_probe_syms_places_the_loop_top_and_checks_the_instruction(tmp_path):
    exe = exe_with_loop_top(tmp_path / "X.EXE", BASE + 0x100 + rf.LOOP_TOP_OFFSET)
    out = rf.probe_syms(elf_syms(), exe)
    assert out["Main_entry"] == BASE + 0x100 and out["Loop_top"] == BASE + 0x100 + rf.LOOP_TOP_OFFSET and out["Main_gp"] == BASE + 0x320
    assert out["Frame_buf"] == BASE + 0x310 and out["Game_stage"] == BASE + 0x300 and out["Cd_request_finish"] == BASE + 0x200


@pytest.mark.parametrize("kw, why", [(dict(lbu=0), "not the frame loop's first instruction"), (dict(addiu=0), "not the frame loop's first instruction")])
def test_probe_syms_refuses_a_loop_top_that_is_not_there(tmp_path, kw, why):
    exe = exe_with_loop_top(tmp_path / "X.EXE", BASE + 0x100 + rf.LOOP_TOP_OFFSET, **kw)
    with pytest.raises(rf.SetupError, match=why):
        rf.probe_syms(elf_syms(), exe)


def test_probe_syms_refuses_a_missing_symbol_and_an_outside_address(tmp_path):
    exe = exe_with_loop_top(tmp_path / "X.EXE", BASE + 0x100 + rf.LOOP_TOP_OFFSET)
    with pytest.raises(rf.SetupError, match="symbol\\(s\\) not in the ELF: Cd_request_finish"):
        rf.probe_syms([s for s in elf_syms() if s[0] != "Cd_request_finish"], exe)
    with pytest.raises(rf.SetupError, match="outside the text segment"):
        rf.probe_syms(elf_syms(entry=BASE + 0x2000), exe)
    with pytest.raises(rf.SetupError):
        rf.probe_syms(elf_syms(), tmp_path / "missing.EXE")


# --- the runner with Redux mocked -----------------------------------------------------------------------------------------

def raw_for(k, w=320, h=240, bpp=16, val=0):
    return bytes([val & 255, (val >> 8) & 255] * (w * h)) if bpp == 16 else bytes([val & 255]) * (w * h * 3)


class Fake:
    """smoke.run_group replaced: writes the probe's log and raw pictures (one entry per call, the last repeated) and the smoke's result."""

    def __init__(self, logs=None, vals=(0x1F, 0x3E0), result="PASS frame-probe moments=2", returncode=0, timed_out=False, exception=None,
                 bios=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios = bios                    # one tuple of start-up lines for every call, or a list of them (one per call)
        self.logs = list(logs) if logs is not None else [synth_log()]
        self.vals = list(vals)
        self.result, self.returncode, self.timed_out, self.exception = result, returncode, timed_out, exception
        self.calls = []
        self.press_files = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, env, timeout))
        if "MML_FRAME_PRESS_FILE" in env:
            self.press_files.append(Path(env["MML_FRAME_PRESS_FILE"]).read_text())
        text = self.logs[min(len(self.calls), len(self.logs)) - 1]
        if text is not None:
            Path(env["MML_FRAME_LOG"]).write_text(text)
            for k, v in enumerate(self.vals, 1):
                (Path(env["MML_FRAME_OUT"]) / f"{k}.raw").write_bytes(raw_for(k, val=v))
        if self.result is not None:
            Path(env["MML_SMOKE_RESULT"]).write_text(self.result + "\n")
        run = smoke.Run()
        run.returncode, run.timed_out, run.exception = self.returncode, self.timed_out, self.exception
        run.bios_lines.extend(self.bios[len(self.calls) - 1] if self.bios and isinstance(self.bios[0], (tuple, list)) else self.bios)
        return run


@pytest.fixture
def world(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "us").mkdir(parents=True)
    for name in ("MML.cue", "main.elf"):
        (build / "us" / name).write_bytes(b"x")
    top = BASE + 0x100 + rf.LOOP_TOP_OFFSET
    exe_with_loop_top(build / "us" / "ROCK_NEO.EXE", top)
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    monkeypatch.setattr(rf, "BUILD", build)
    monkeypatch.setattr(rf, "DEFAULT_OUT", build / "pc" / "frame")
    monkeypatch.setattr(rf, "SCRATCH_PARENT", build / "pc" / "frame-work")
    syms = elf_syms()
    extra = set(smoke.SMOKE_SYMBOLS) | set(smoke.SMOKE_RANGES.values())
    syms += [(n, 0x80070000 + 0x40 * i, 0x20, "func") for i, n in enumerate(sorted(extra - {s[0] for s in syms}))]
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: syms)
    monkeypatch.setattr(rf.redux_vram, "redux_version", lambda redux: "abc1234")
    redux = tmp_path / "redux"
    redux.write_text("")
    mfile = moments_yaml(tmp_path, [(m["name"], m["spec"], m["what"]) for m in MOMS])
    return dict(build=build, redux=redux, args=["--moments", str(mfile), "--redux", str(redux), "--cue", str(build / "us" / "MML.cue"),
                                                "--elf", str(build / "us" / "main.elf"), "--exe", str(build / "us" / "ROCK_NEO.EXE")])


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        rc = rf.main([*world["args"], *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_runs_on_different_bioses_fail_and_leave_no_result(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios=[("Known BIOS detected: SCPH-7001 (US) (502224b6)",),
                                                       ("Known BIOS detected: SCPH-5501 (US) (8d8cb0c8)",)]))
    assert rc == 1 and "different BIOSes" in out and "SCPH-5501" in out
    assert not (world["build"] / "pc" / "frame" / "redux.json").exists()


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios=()))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line))" in out.strip().splitlines()[-1]
    assert json.loads((world["build"] / "pc" / "frame" / "redux.json").read_text())["redux"]["bios"] == "?"


def test_a_clean_run_writes_the_json_the_pictures_and_passes(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and err == ""
    assert out.strip().splitlines()[-1] == "redux-frame: PASS (moments 2, 2 runs, run-to-run identical; BIOS SCPH-7001 (US) (502224b6))"
    assert len(fake.calls) == 2
    d = world["build"] / "pc" / "frame"
    doc = json.loads((d / "redux.json").read_text())
    assert [m["name"] for m in doc["moments"]] == ["a", "b"] and doc["redux"]["runs"] == 2
    assert doc["redux"]["bios"] == "SCPH-7001 (US) (502224b6)"
    w, h, rgb = rf.read_png((d / "redux" / "a.png").read_bytes())
    assert (w, h) == (320, 240) and rgb[:3] == bytes([255, 0, 0])            # 0x1F = full red
    w, h, rgb = rf.read_png((d / "redux" / "b.png").read_bytes())
    assert rgb[:3] == bytes([0, 255, 0])
    assert (d / "run1.log").read_text() == synth_log()
    assert list((world["build"] / "pc" / "frame-work").glob("mml-frame-*")) == []             # scratch removed
    assert "moment b (cd:7+5): pass 207 cd 7+5 stage 1 window 0x00000014" in out


def test_the_environment_and_command_handed_to_redux(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--timeout", "77")
    assert rc == 0 and len(fake.calls) == 2
    cmd, env, timeout = fake.calls[0]
    assert timeout == 77.0 and env["MML_SMOKE_NO_INPUT"] == "1" and env["MML_SMOKE_PROBE"] == str(rf.PROBE)
    assert env["MML_FRAME_MOMENTS"] == "pass:100,cd:7+5"
    assert env["MML_SMOKE_LIVE_FRAMES"] == str(rf.LIVE_FRAMES) and rf.LIVE_FRAMES > 100_000     # the smoke's 450-frame end is out of the way
    assert "MML_FRAME_TRACE" not in env
    assert "-softgpu" in cmd and cmd.index("-softgpu") == cmd.index("-interpreter") + 1 and "-no-ui" in cmd and "nice" in cmd
    assert "MML_SMOKE_SHOTS" not in env and "MML_SMOKE_MENU_DWELL" not in env


def test_ambient_smoke_options_are_dropped(world, capsys, monkeypatch):
    monkeypatch.setenv("MML_SMOKE_MENU_DWELL", "99")
    monkeypatch.setenv("MML_SMOKE_SHOTS", "/x")
    fake = Fake()
    assert run_main(world, capsys, fake)[0] == 0
    assert "MML_SMOKE_MENU_DWELL" not in fake.calls[0][1] and "MML_SMOKE_SHOTS" not in fake.calls[0][1]


def test_the_symbols_handed_to_lua(world, capsys):
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        seen["probe"] = Path(env["MML_FRAME_SYMS"]).read_text()
        return Fake()(cmd, cwd, env, timeout, log=log)

    assert run_main(world, capsys, fake)[0] == 0
    for name in (*rf.PROBE_SYMBOLS, "Main_gp", "Loop_top"):
        assert re.search(rf"^\s*{name} = 0x[0-9A-F]{{8}},$", seen["probe"], re.M), name


def test_runs_that_differ_fail_and_name_the_moment(world, capsys):
    class Two(Fake):
        def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
            self.vals = [0x1F, 0x3E0 if len(self.calls) == 0 else 0x3E1]
            return super().__call__(cmd, cwd, env, timeout, log=log)
    rc, out, err = run_main(world, capsys, Two())
    assert rc == 1 and "the pictures differ" in out and "run 1 and run 2 differ at moment b" in out
    assert not (world["build"] / "pc" / "frame" / "redux.json").exists()


def test_runs_that_differ_in_a_state_word_fail_too(world, capsys):
    other = synth_log().replace("buf=1 counter=99", "buf=0 counter=99", 1)
    rc, out, err = run_main(world, capsys, Fake(logs=[synth_log(), other]))
    assert rc == 1 and "moment a: buf 1 vs 0" in out


@pytest.mark.parametrize("fake_args, what", [
    (dict(returncode=1), "the run did not end by the probe"),
    (dict(result="FAIL MENU frame=3306 reason=deadline"), "the run did not end by the probe"),
    (dict(result=None), "the run did not end by the probe: no result"),
    (dict(timed_out=True), "wall-clock timeout of"),
    (dict(exception="Exception 4\n"), "Redux reported a CPU exception"),
    (dict(logs=[synth_log(end=False)]), "no `end` line"),
    (dict(logs=[synth_log(errors=1, extra="error 1 boom\n")]), "the probe recorded 1 error"),
    (dict(logs=["garbage\n"]), "malformed probe log"),
])
def test_a_failed_run_is_exit_1_with_a_fail_line_and_the_log_kept(world, capsys, fake_args, what):
    rc, out, err = run_main(world, capsys, Fake(**fake_args))
    assert rc == 1 and out.strip().splitlines()[-1].startswith("redux-frame: FAIL (") and what in out + err
    assert not (world["build"] / "pc" / "frame" / "redux.json").exists()
    if fake_args.get("logs") != ["garbage\n"] and fake_args.get("result", 1) is not None and "logs" in fake_args:
        assert (world["build"] / "pc" / "frame" / "run1.log").is_file()


def test_a_short_raw_picture_fails(world, capsys):
    class Short(Fake):
        def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
            run = super().__call__(cmd, cwd, env, timeout, log=log)
            (Path(env["MML_FRAME_OUT"]) / "2.raw").write_bytes(b"\0" * 10)
            return run
    rc, out, err = run_main(world, capsys, Short())
    assert rc == 1 and "the raw picture is missing or not 153600 bytes" in out


def test_a_blanked_display_is_black_whatever_vram_held(world, capsys):
    off = synth_log().replace("off=0", "off=1", 1)
    rc, out, err = run_main(world, capsys, Fake(logs=[off]))
    assert rc == 0
    _, _, rgb = rf.read_png((world["build"] / "pc" / "frame" / "redux" / "a.png").read_bytes())
    assert rgb == bytes(320 * 240 * 3)


def test_an_old_result_is_removed_before_redux_starts(world, capsys):
    d = world["build"] / "pc" / "frame"
    d.mkdir(parents=True)
    (d / "redux.json").write_text("{}")
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        seen["exists"] = (d / "redux.json").exists()
        return Fake(returncode=1)(cmd, cwd, env, timeout, log=log)

    assert run_main(world, capsys, fake)[0] == 1
    assert seen["exists"] is False and not (d / "redux.json").exists()


def test_an_out_outside_build_is_a_setup_error(world, capsys, tmp_path):
    rc, out, err = run_main(world, capsys, Fake(), "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and "setup error" in err


def test_a_symlinked_output_is_refused_before_redux_starts(world, capsys, tmp_path):
    d = world["build"] / "pc" / "frame"
    d.mkdir(parents=True)
    target = tmp_path / "victim"
    target.write_text("keep")
    (d / "redux.json").symlink_to(target)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "setup error" in err and fake.calls == [] and target.read_text() == "keep"


def test_a_hard_linked_picture_is_refused(world, capsys, tmp_path):
    d = world["build"] / "pc" / "frame" / "redux"
    d.mkdir(parents=True)
    (tmp_path / "other").write_text("keep")
    (d / "a.png").hardlink_to(tmp_path / "other")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and fake.calls == [] and (tmp_path / "other").read_text() == "keep"


@pytest.mark.parametrize("missing", ["redux", "cue", "elf", "exe"])
def test_a_missing_input_is_a_setup_error(world, capsys, missing):
    args = world["args"]
    path = {"redux": world["redux"], "cue": Path(args[args.index("--cue") + 1]), "elf": Path(args[args.index("--elf") + 1]),
            "exe": Path(args[args.index("--exe") + 1])}[missing]
    path.unlink()
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 2 and "no " in err or "setup error" in err


def test_an_unknown_moment_or_zero_runs_is_a_setup_error(world, capsys):
    assert run_main(world, capsys, Fake(), "--only", "zzz")[0] == 2
    assert run_main(world, capsys, Fake(), "--runs", "0")[0] == 2


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    def fake(cmd, cwd, env, timeout, log=None, **kw):
        raise smoke.Terminated(15)
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 128 + 15 and "scratch directory removed" in err
    assert list((world["build"] / "pc" / "frame-work").glob("mml-frame-*")) == []


def test_the_pictures_use_the_same_rgb_conversion_as_the_pc_display():
    src = (ROOT / "src" / "pc" / "gpu" / "display.c").read_text()
    assert "(u8)((c << 3) | (c >> 2))" in src                       # the formula expand_1555 reproduces


# --- the PC side: parsing, comparing, the list ----------------------------------------------------------------------------

def pc_line(spec, p=209, cd=7, since=5, vblank=415, stage=1, window=0x14, buf=0, counter=None, db=0x800C0C48, off=0, sx=0, sy=0, mode=1,
            w=320, h=240, path="/x/a.png", depth=""):
    counter = p - 1 if counter is None else counter
    return (f"pc_game: dumped moment {spec} ({w}x{h}{depth}) to {path}: pass={p} cd={cd} since={since} vblank={vblank} stage={stage} "
            f"window=0x{window:08x} buf={buf} counter={counter} db=0x{db:08x} off={off} sx={sx} sy={sy} mode={mode}\n")


def test_parse_pc_log():
    got = fr.parse_pc_log("junk\n" + pc_line("cd:7+5") + pc_line("pass:300", p=300, w=256, h=240, depth=", 24-bit", sy=256, off=1) + "pc_game: dumps done\n")
    assert set(got) == {"cd:7+5", "pass:300"}
    a, b = got["cd:7+5"], got["pass:300"]
    assert (a["pass"], a["cd"], a["since"], a["vblank"], a["stage"], a["window"], a["buf"], a["counter"], a["db"], a["w"], a["h"], a["depth24"]) == (
        209, 7, 5, 415, 1, 0x14, 0, 208, 0x800C0C48, 320, 240, False)
    assert (b["depth24"], b["sy"], b["off"], b["w"]) == (True, 256, 1, 256)


def test_compare_pixels():
    a = bytearray(picture())
    assert fr.compare_pixels(bytes(a), bytes(a), W, H) == (None, [])
    b = bytearray(a)
    b[3 * (W + 2) + 1] ^= 0x40                                # pixel (2, 1), the G channel
    b[3 * (2 * W + 5)] ^= 0x03                                # pixel (5, 2), the R channel
    d, idx = fr.compare_pixels(bytes(a), bytes(b), W, H)
    assert d.count == 2 and d.bbox == (2, 1, 5, 2) and d.maxdiff == 0x40 and idx == [W + 2, 2 * W + 5]


def test_diff_picture_dims_the_reference_and_marks_the_pixels_red():
    ref = bytes([200, 100, 50] * (W * H))
    out = fr.diff_picture(ref, [3], W, H)
    assert out[:3] == bytes([50, 25, 12]) and out[9:12] == b"\xff\x00\x00" and len(out) == W * H * 3


def side(**kw):
    d = dict(stage=1, window=0x14, buf=0, db=0x800C0C48, off=0, sx=0, sy=0, mode=1, **{"pass": 209}, counter=208)
    d.update(kw)
    return d


def test_state_problems_name_what_differs():
    assert fr.state_problems(side(), side(**{"pass": 207, "counter": 206})) == []          # a constant pass offset is the known timing difference
    assert fr.state_problems(side(), side(stage=0)) == ["stage PC 1 Redux 0"]
    assert fr.state_problems(side(), side(buf=1, db=0x800C0CD8)) == ["buf PC 0 Redux 1", "db PC 0x800c0c48 Redux 0x800c0cd8"]
    assert fr.state_problems(side(), side(sy=256, mode=0)) == ["sy PC 0 Redux 256", "mode PC 1 Redux 0"]
    assert fr.state_problems(side(), side(counter=209)) == ["pass counter minus pass number: PC -1 Redux 0"]
    assert fr.state_problems(side(), side(off=1)) == ["off PC 0 Redux 1"]


def test_the_window_word_is_compared_once_a_chunk_is_loaded():
    leftover = 0x80010160
    assert fr.state_problems(side(window=0), side(window=leftover)) == []                       # neither is a chunk id: what memory held
    assert fr.state_problems(side(window=0x14), side(window=leftover)) == ["window PC 0x00000014 Redux 0x80010160"]
    assert fr.state_problems(side(window=0x14), side(window=0x15)) == ["window PC 0x00000014 Redux 0x00000015"]
    assert fr.chunk_loaded(0x14) and not fr.chunk_loaded(0) and not fr.chunk_loaded(leftover)


def ack_file(tmp_path, body):
    p = tmp_path / "ack.yaml"
    p.write_text(body)
    return p


KNOWN = {"a", "b", "c"}


def test_load_acknowledged_reads_classes(tmp_path):
    p = ack_file(tmp_path, "moments:\n  a: {class: gpu, items: [R9], note: one texel, px: 2}\n  b: {class: timing, note: a fade, px: 900}\n")
    acks = fr.load_acknowledged(p, KNOWN)
    assert acks["a"].cls == "gpu" and acks["a"].items == ["R9"] and acks["a"].px == 2 and acks["b"].items == []
    assert acks["a"].label() == "gpu/R9: one texel" and acks["b"].label() == "timing: a fade"
    assert fr.load_acknowledged(ack_file(tmp_path, "moments: {}\n"), KNOWN) == {}


@pytest.mark.parametrize("body, why", [
    ("moments: {z: {class: timing, note: x, px: 1}}\n", "no such moment"),
    ("moments: {a: {class: other, note: x, px: 1}}\n", "`class` must be one of"),
    ("moments: {a: {class: gpu, note: x, px: 1}}\n", "needs `items`"),
    ("moments: {a: {class: gpu, items: [x], note: x, px: 1}}\n", "needs `items`"),
    ("moments: {a: {class: gpu, items: [R9, R9], note: x, px: 1}}\n", "needs `items`"),
    ("moments: {a: {class: timing, items: [R9], note: x, px: 1}}\n", "`items` belongs to class gpu only"),
    ("moments: {a: {class: timing, note: '', px: 1}}\n", "one-line, non-empty"),
    ('moments: {a: {class: timing, note: "x\\ny", px: 1}}\n', "one-line, non-empty"),
    ("moments: {a: {class: timing, note: x, px: -1}}\n", "non-negative integer"),
    ("moments: {a: {class: timing, note: x, px: true}}\n", "non-negative integer"),
    ("moments: {a: {class: timing, note: x}}\n", "expected a mapping with `class`"),
    ("moments: {a: {class: timing, note: x, px: 1, more: 1}}\n", "expected a mapping with `class`"),
    ("scenes: {}\n", "single key `moments`"),
    ("moments: [a]\n", "single key `moments`"),
    ("moments: {a: {class: timing, note: x, px: 1}, a: {class: timing, note: y, px: 2}}\n", "found duplicate key|duplicate"),
])
def test_a_malformed_acknowledged_list_is_a_setup_error(tmp_path, body, why):
    with pytest.raises(fr.SetupError, match=why):
        fr.load_acknowledged(ack_file(tmp_path, body), KNOWN)


def test_a_missing_acknowledged_file_is_a_setup_error(tmp_path):
    with pytest.raises(fr.SetupError):
        fr.load_acknowledged(tmp_path / "nope.yaml", KNOWN)


def test_the_shipped_acknowledged_list_loads():
    fr.load_acknowledged(fr.ACK_FILE, {m["name"] for m in rf.load_moments()})


def test_judge_match_ack_diff_and_the_notes():
    d = fr.Diff(7, (1, 2, 30, 40), 99)
    ack = fr.Ack("gpu", ["R9"], "one texel", 7)
    assert fr.judge("a", "pass:5", None, [], {}) == ("match", ["MATCH   a (pass:5)"])
    st, lines = fr.judge("a", "pass:5", None, [], {"a": ack})
    assert st == "match" and lines[1].startswith("note:   a is in the acknowledged list (gpu/R9: one texel) but now matches")
    assert fr.judge("a", "pass:5", d, [], {}) == ("unexpected", ["DIFF    a (pass:5): 7 px differ, bbox 1,2-30,40, max channel difference 99"])
    assert fr.judge("a", "pass:5", d, [], {"a": ack}) == ("ack", ["ACK     a (pass:5): 7 px differ, bbox 1,2-30,40, max channel difference 99 [gpu/R9: one texel]"])
    st, lines = fr.judge("a", "pass:5", d, [], {"a": fr.Ack("timing", [], "fade", 9)})
    assert st == "unexpected" and "the count changed: listed 9 px, now 7" in lines[0]
    # a state difference is never acknowledged away, and is printed first
    st, lines = fr.judge("a", "pass:5", d, ["stage PC 1 Redux 0"], {"a": ack})
    assert st == "unexpected" and lines[0].endswith("not the same moment: stage PC 1 Redux 0") and lines[1].startswith("DIFF    a (pass:5): 7 px")
    st, lines = fr.judge("a", "pass:5", None, ["stage PC 1 Redux 0"], {})
    assert st == "unexpected" and len(lines) == 1
    assert fr.judge("a", "pass:5", None, [], {}, off=True)[1] == ["MATCH   a (pass:5): display off on both sides"]


PHASE = ["buf PC 0 Redux 1", "db PC 0x800c0c48 Redux 0x800c0cd8", "sy PC 0 Redux 256"]


def test_a_timing_entry_may_list_the_state_words_a_buffer_phase_slip_changes():
    d = fr.Diff(70, (1, 2, 30, 40), 99)
    ack = fr.Ack("timing", [], "a pass apart", 70, ("buf", "db", "sy"))
    # the three words differ (the display buffer is the other one) and the picture count is the listed one: acknowledged
    st, lines = fr.judge("a", "cd:12+940", d, PHASE, {"a": ack})
    assert st == "ack" and lines == ["ACK     a (cd:12+940): 70 px differ, bbox 1,2-30,40, max channel difference 99; state: "
                                      + "; ".join(PHASE) + " [timing: a pass apart]"]
    # the same picture on both sides (px 0) with the state words differing is acknowledged too
    st, lines = fr.judge("a", "cd:12+1", None, PHASE, {"a": fr.Ack("timing", [], "a pass apart", 0, ("buf", "db", "sy"))})
    assert st == "ack" and lines[0].startswith("ACK     a (cd:12+1): the display area is the same; state: buf PC 0 Redux 1")
    # a word that is not listed, the window word and the pass counter are never covered
    st, lines = fr.judge("a", "cd:12+940", d, PHASE + ["stage PC 1 Redux 0"], {"a": ack})
    assert st == "unexpected" and lines[0].endswith("not the same moment: stage PC 1 Redux 0") and lines[1].startswith("DIFF    a (cd:12+940): 70 px")
    st, lines = fr.judge("a", "cd:12+940", d, PHASE[:2], {"a": fr.Ack("timing", [], "x", 70, ("buf",))})
    assert st == "unexpected" and "db PC 0x800c0c48" in lines[0]
    # a changed pixel count stays a difference, with or without the state words
    st, lines = fr.judge("a", "cd:12+940", d, PHASE, {"a": fr.Ack("timing", [], "x", 71, ("buf", "db", "sy"))})
    assert st == "unexpected" and "listed 71 px, now 70" in lines[0]
    st, lines = fr.judge("a", "cd:12+1", None, PHASE, {"a": fr.Ack("timing", [], "x", 5, ("buf", "db", "sy"))})
    assert st == "unexpected" and "listed 5 px, now 0" in lines[0]
    # no entry, no cover: a state difference alone is the plain DIFF, as before
    st, lines = fr.judge("a", "cd:12+1", None, PHASE, {})
    assert st == "unexpected" and len(lines) == 1 and "not the same moment" in lines[0]
    # a listed word that agrees now is a note, the moment is still acknowledged for the others
    st, lines = fr.judge("a", "cd:12+940", d, PHASE[:2], {"a": ack})
    assert st == "ack" and lines[-1] == "note:   a: the acknowledged state word sy now agrees: remove it from `state`"
    # all words agree and the picture matches: the usual note to remove the entry
    st, lines = fr.judge("a", "cd:12+940", None, [], {"a": ack})
    assert st == "match" and "but now matches" in lines[1]


def test_the_state_words_of_an_acknowledgement_are_checked(tmp_path):
    ok = "moments: {a: {class: timing, note: x, px: 1, state: [buf, db, sx, sy]}}\n"
    assert fr.load_acknowledged(ack_file(tmp_path, ok), KNOWN)["a"].state == ("buf", "db", "sx", "sy")
    assert fr.load_acknowledged(ack_file(tmp_path, "moments: {a: {class: timing, note: x, px: 1}}\n"), KNOWN)["a"].state == ()
    for body, why in (("moments: {a: {class: gpu, items: [R9], note: x, px: 1, state: [buf]}}\n", "belongs to class timing only"),
                      ("moments: {a: {class: functional, note: x, px: 1, state: [buf]}}\n", "belongs to class timing only"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: [stage]}}\n", "distinct names from"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: [window]}}\n", "distinct names from"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: [buf, buf]}}\n", "distinct names from"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: []}}\n", "distinct names from"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: buf}}\n", "distinct names from")):
        with pytest.raises(fr.SetupError, match=why):
            fr.load_acknowledged(ack_file(tmp_path, body), KNOWN)


# --- frame_run.main with pc_game and Redux's result mocked ------------------------------------------------------------------

class PcWorld:
    def __init__(self, tmp_path, monkeypatch, names=("a", "b"), rgb_pc=None, rgb_redux=None):
        self.build = tmp_path / "build"
        (self.build / "pc").mkdir(parents=True)
        self.out = self.build / "pc" / "frame"
        monkeypatch.setattr(redux_otmap, "BUILD", self.build)
        monkeypatch.setattr(rf, "BUILD", self.build)
        monkeypatch.setattr(fr, "ROOT", tmp_path)
        (tmp_path / "build" / "pc" / "pc_game").write_text("")
        self.moments = [{"name": n, "spec": f"cd:7+{3 * i}", "what": "x"} for i, n in enumerate(names, 1)]
        self.mfile = moments_yaml(tmp_path, [(m["name"], m["spec"], m["what"]) for m in self.moments])
        self.tmp = tmp_path
        self.rgb_redux = rgb_redux or {m["name"]: picture(1) for m in self.moments}
        (self.out / "redux").mkdir(parents=True)
        recs = []
        for m in self.moments:
            png = self.out / "redux" / f"{m['name']}.png"
            png.write_bytes(rf.png_bytes(W, H, self.rgb_redux[m["name"]]))
            import hashlib
            recs.append({"name": m["name"], "spec": m["spec"], "what": "x", "pass": 207, "cd": 7, "since": 3, "frame": 1, "stage": 1, "window": "0x00000014",
                         "buf": 0, "counter": 206, "db": "0x800c0c48", "off": 0, "sx": 0, "sy": 0, "mode": 1, "w": W, "h": H, "bpp": 16,
                         "rgb_sha1": hashlib.sha1(self.rgb_redux[m["name"]]).hexdigest(), "png": f"redux/{m['name']}.png"})
        self.ref_doc = {"schema": 1, "side": "redux", "redux": {"commit": "abc1234", "bios": "SCPH-7001 (US) (502224b6)", "runs": 2, "run_to_run_identical": True},
                        "moments": recs}
        self.write_ref()
        self.press_text = ""
        self.press_files = []
        self.rgb_pc = rgb_pc or {m["name"]: picture(1) for m in self.moments}
        self.reached = {m["name"] for m in self.moments}
        self.ended = (True, "pc-game: exited with status 0 (pc_game: dumps done)")
        self.calls = []
        monkeypatch.setattr(game_run, "disc_args", lambda cue, extra: ["--cue", "x.cue"])

        def fake_run(program, timeout, log, extra):
            self.calls.append((program, timeout, list(extra)))
            if "--press-file" in extra:
                self.press_files.append(Path(extra[extra.index("--press-file") + 1]).read_text())
            text = ""
            for m in self.moments:
                if m["name"] in self.reached and m["spec"] in extra:          # a run is given only its own group's moments
                    dest = Path(extra[extra.index(m["spec"]) + 1])
                    dest.write_bytes(rf.png_bytes(W, H, self.rgb_pc[m["name"]]))
                    text += pc_line(m["spec"], p=209, since=3, w=W, h=H, path=str(dest))
            Path(log).write_text(self.press_text + text)
            return self.ended

        monkeypatch.setattr(game_run, "run", fake_run)

    def write_ref(self):
        (self.out / "redux.json").write_text(json.dumps(self.ref_doc))

    def main(self, capsys, *extra):
        rc = fr.main(["--moments", str(self.mfile), "--acknowledged", str(self.tmp / "ack.yaml"), *extra])
        cap = capsys.readouterr()
        return rc, cap.out, cap.err


@pytest.fixture
def pcw(tmp_path, monkeypatch):
    ack_file(tmp_path, "moments: {}\n")
    return PcWorld(tmp_path, monkeypatch)


def test_a_reference_from_before_the_bios_field_says_so_in_the_last_line(pcw, capsys):
    del pcw.ref_doc["redux"]["bios"]
    pcw.write_ref()
    rc, out, err = pcw.main(capsys)
    assert rc == 0 and out.strip().splitlines()[-1].endswith("(Redux abc1234 -interpreter -softgpu, BIOS unknown (not recorded in redux.json))")


def test_equal_pictures_match_and_the_run_is_green(pcw, capsys):
    rc, out, err = pcw.main(capsys)
    assert rc == 0 and err == ""
    assert out.splitlines()[:2] == ["MATCH   a (cd:7+3)", "MATCH   b (cd:7+6)"]
    assert out.strip().splitlines()[-1] == "pc-frame: 2 moments, 2 match, 0 acknowledged, 0 unexpected, 0 pending (Redux abc1234 -interpreter -softgpu, BIOS SCPH-7001 (US) (502224b6))"
    program, timeout, extra = pcw.calls[0]
    assert extra[:6] == ["--dump-at", "cd:7+3", str(pcw.out / "pc" / "a.png"), "--dump-at", "cd:7+6", str(pcw.out / "pc" / "b.png")]
    assert extra[6] == "--exit-after-dumps" and timeout == 180.0


def test_a_different_pixel_is_a_diff_with_a_picture_and_exit_1(pcw, capsys):
    bad = bytearray(picture(1))
    bad[3 * (W + 2)] ^= 0x10
    pcw.rgb_pc["b"] = bytes(bad)
    rc, out, err = pcw.main(capsys)
    assert rc == 1
    assert "DIFF    b (cd:7+6): 1 px differ, bbox 2,1-2,1, max channel difference 16" in out
    assert out.strip().splitlines()[-1].startswith("pc-frame: FAIL 2 moments, 1 match, 0 acknowledged, 1 unexpected, 0 pending")
    w, h, rgb = rf.read_png((pcw.out / "diff" / "b.png").read_bytes())
    assert (w, h) == (W, H) and rgb[3 * (W + 2):3 * (W + 2) + 3] == b"\xff\x00\x00"
    assert not (pcw.out / "diff" / "a.png").exists()


def test_an_acknowledged_difference_is_green_and_a_changed_count_is_not(pcw, capsys, tmp_path):
    bad = bytearray(picture(1))
    bad[0] ^= 0x10
    pcw.rgb_pc["a"] = bytes(bad)
    ack_file(tmp_path, "moments:\n  a: {class: gpu, items: [R9], note: one texel at a tie, px: 1}\n")
    rc, out, err = pcw.main(capsys)
    assert rc == 0 and "ACK     a (cd:7+3): 1 px differ, bbox 0,0-0,0, max channel difference 16 [gpu/R9: one texel at a tie]" in out
    assert "1 acknowledged, 0 unexpected" in out
    ack_file(tmp_path, "moments:\n  a: {class: gpu, items: [R9], note: one texel at a tie, px: 2}\n")
    rc, out, err = pcw.main(capsys)
    assert rc == 1 and "the count changed: listed 2 px, now 1" in out


def test_a_state_difference_is_not_the_same_moment_and_never_acknowledged(pcw, capsys, tmp_path):
    doc = json.loads((pcw.out / "redux.json").read_text())
    doc["moments"][0]["stage"] = 0
    (pcw.out / "redux.json").write_text(json.dumps(doc))
    ack_file(tmp_path, "moments:\n  a: {class: timing, note: x, px: 0}\n")
    rc, out, err = pcw.main(capsys)
    assert rc == 1 and "a (cd:7+3): the game states differ, not the same moment: stage PC 1 Redux 0" in out


def test_a_moment_the_pc_did_not_reach_is_pending_and_green_unless_required(pcw, capsys):
    pcw.reached = {"a"}
    pcw.ended = (True, "pc-game: stopped at pc_missing_func: Title_draw_lower_quads (0x80014394, 120 bytes asm)")
    rc, out, err = pcw.main(capsys)
    assert rc == 0
    assert "PENDING b (cd:7+6): the PC run did not reach it (stopped at pc_missing_func: Title_draw_lower_quads" in out
    assert out.strip().splitlines()[-1].startswith("pc-frame: 2 moments, 1 match, 0 acknowledged, 0 unexpected, 1 pending")
    rc, out, err = pcw.main(capsys, "--require-all")
    assert rc == 1 and out.strip().splitlines()[-1].startswith("pc-frame: FAIL 2 moments")


def test_the_program_ending_after_its_dumps_with_a_picture_missing_is_a_failure(pcw, capsys):
    pcw.reached = {"a"}
    rc, out, err = pcw.main(capsys)
    assert rc == 1 and "ended after its dumps with 1 of 2 pictures" in out


@pytest.mark.parametrize("ended", [(False, "pc-game: FAIL (killed by signal 11)"), (False, "pc-game: FAIL (exited with status 134)"),
                                   (False, "pc-game: FAIL (timeout after 180 s)")])
def test_a_failed_pc_run_is_exit_1(pcw, capsys, ended):
    pcw.ended = ended
    pcw.reached = set()
    rc, out, err = pcw.main(capsys)
    assert rc == 1 and out.strip().splitlines()[-1].startswith("pc-frame: FAIL (")


def test_a_moment_the_run_ran_past_is_pending(pcw, capsys):
    pcw.reached = {"a"}
    pcw.ended = (False, "pc-game: FAIL (--dump-at cd:7+6: the run ended at pass 500)")
    (pcw.out / "pc_game.log").write_text("")
    rc, out, err = pcw.main(capsys)
    # the missed-moment line comes from the program's own log; without it in the log this is an ordinary failure
    assert rc == 1


def test_a_pc_setup_error_is_exit_2(pcw, capsys):
    pcw.ended = (False, "pc-game: setup error: no disc image")
    pcw.reached = set()
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "pc-frame: setup error: no disc image" in err


def test_a_missing_redux_result_or_picture_is_exit_2(pcw, capsys):
    (pcw.out / "redux" / "a.png").write_bytes(rf.png_bytes(W, H, picture(9)))                  # not the picture redux.json describes
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "is not the picture redux.json describes" in err
    (pcw.out / "redux.json").unlink()
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "run `.venv/bin/python tools/pc/redux_frame.py` first" in err


def test_a_redux_result_for_another_list_is_exit_2(pcw, capsys, tmp_path):
    p = moments_yaml(tmp_path, [("a", "cd:7+3", "x"), ("b", "cd:7+7", "x")], name="other.yaml")
    pcw.mfile = p
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "has no moment b at cd:7+7: rerun tools/pc/redux_frame.py" in err


def test_a_stale_pc_picture_is_never_compared(pcw, capsys):
    (pcw.out / "pc").mkdir(parents=True, exist_ok=True)
    (pcw.out / "pc" / "a.png").write_bytes(rf.png_bytes(W, H, picture(1)))
    pcw.reached = set()
    pcw.ended = (True, "pc-game: stopped at pc_missing_func: Title_draw_lower_quads (0x80014394, 120 bytes asm)")
    rc, out, err = pcw.main(capsys)
    assert "PENDING a" in out and not (pcw.out / "pc" / "a.png").exists()


def test_both_displays_off_match_whatever_the_size(pcw, capsys):
    doc = json.loads((pcw.out / "redux.json").read_text())
    doc["moments"][0]["off"] = 1
    (pcw.out / "redux.json").write_text(json.dumps(doc))
    orig = fr.parse_pc_log

    def off_log(text):
        got = orig(text)
        got["cd:7+3"]["off"] = 1
        return got
    import pytest as _p
    mp = _p.MonkeyPatch()
    mp.setattr(fr, "parse_pc_log", off_log)
    try:
        rc, out, err = pcw.main(capsys)
    finally:
        mp.undo()
    assert rc == 0 and "MATCH   a (cd:7+3): display off on both sides" in out


# --- pc_game's own arguments ------------------------------------------------------------------------------------------------

def test_game_run_knows_the_new_end_lines():
    ok, msg = game_run.classify(0, "pc_game: dumped moment cd:7+3 (320x240) to a.png: pass=1\npc_game: dumps done\n")
    assert ok and msg == "pc-game: exited with status 0 (pc_game: dumps done)"
    ok, msg = game_run.classify(1, "pc_game: --dump-at cd:7+3: the run ended at pass 12\n")
    assert not ok and msg == "pc-game: FAIL (--dump-at cd:7+3: the run ended at pass 12)"
    ok, msg = game_run.classify(1, "pc_game: frames 6 reached\npc_game: --support-at pass:50: the run ended at pass 6\npc_game: --support-at: the moment was not reached, so the request was never written and the SUPPORT screen was never entered\n")
    assert not ok and msg == "pc-game: FAIL (--support-at pass:50: the run ended at pass 6)"


# --- the probe, statically --------------------------------------------------------------------------------------------------

PROBE = (ROOT / "redux" / "frame_probe.lua").read_text()


def test_the_probe_is_passive():
    assert not re.search(r"\b(setMem|memset|ffi\.copy|ffi\.fill)\b", PROBE)
    assert not re.search(r"(mem|scratch|ram)\[[^\]]*\]\s*=[^=]", PROBE)


def test_the_probe_takes_every_address_from_the_generated_symbols():
    for name in ("Game_stage", "Main_entry", "Loop_top", "Cd_request_finish", "Frame_buf", "Main_gp"):
        assert name in PROBE, name
    assert not re.search(r"0x8[0-9a-fA-F]{7}", PROBE.replace("0x80100000", ""))                     # no literal game address but the window


def test_the_probe_ends_with_a_marker_and_records_failures():
    assert "end errors=%d moments=%d" in PROBE and "pcall" in PROBE and "finish" in PROBE


def test_the_probe_reads_the_display_through_the_screenshot_call():
    assert "takeScreenShot" in PROBE and "off=%d sx=%d sy=%d mode=%d" in PROBE


def test_the_boot_script_has_no_input_and_no_deadlines_only_when_asked():
    boot = (ROOT / "redux" / "boot_smoke.lua").read_text()
    assert "MML_SMOKE_NO_INPUT" in boot and "S.finish = finish" in boot


# --- the real pc_game's --dump-at arguments (skipped when the program is not built; every case ends before the disc image is opened) ---------

PROGRAM = ROOT / "build" / "pc" / "pc_game"
needs_game = pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_game is not built (make pc-game)")


def run_game(*args):
    import resource
    import subprocess

    def limits():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    return subprocess.run([str(PROGRAM), "--no-card1", *args], capture_output=True, text=True, timeout=60, preexec_fn=limits, env={"MML_PC_MISSING": "abort"})


@needs_game
@pytest.mark.parametrize("args, why", [
    (["--dump-at", "pass:0", "build/pc/x.png"], "--dump-at: the moment is not pass:P or cd:N+K with counts of at least 1: pass:0"),
    (["--dump-at", "cd:1+0", "build/pc/x.png"], "--dump-at: the moment is not pass:P or cd:N+K"),
    (["--dump-at", "300", "build/pc/x.png"], "--dump-at: the moment is not pass:P or cd:N+K"),
    (["--dump-at", "pass:5"], "unknown or incomplete argument"),
    (["--dump-at", "pass:5", ""], "--dump-at: no file name"),
    (["--exit-after-dumps"], "--exit-after-dumps needs --dump-frame or --dump-at"),
    (["--dump-at", "pass:5", "build/pc/x.png", "--window", "--exit-after-dumps"], "--exit-after-dumps needs --dump-frame or --dump-at, and neither --window nor --ramhash"),
    (["--dump-at", "pass:5", "build/pc/x.png", "--ramhash", "build/pc/r.json", "--exit-after-dumps"], "and neither --window nor --ramhash"),
    (["--dump-at", "pass:5", "build/pc/x.png", "--dump-frame", "5", "build/pc/x.png"], "--dump-frame 5: the destination is the one of dump 1 as well"),
    (["--dump-at", "pass:5", "build/pc/x.png", "--dump-at", "cd:1+1", "build/pc/x.png"], "--dump-at cd:1+1: the destination is the one of dump 1 as well"),
    (["--dump-at", "pass:5", "/tmp/x.png"], "not under the repository's build/ directory"),
    (["--dump-at", "pass:5", "build/pc/x.png", "--ramhash", "build/pc/x.png"], "the destination is one of the files the RAM hash output writes"),
])
def test_pc_game_refuses_bad_dump_at_arguments(args, why):
    p = run_game(*args)
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: ") and why in p.stderr, (p.returncode, p.stderr)
    assert not (ROOT / "build" / "pc" / "x.png").exists() and not (ROOT / "build" / "pc" / "r.json").exists()


# --- a reference nobody cross-checked is never written or consumed (review m7-frame r1, P2 2) -------------------------------

def test_one_run_is_refused_before_redux_starts_and_leaves_no_result(world, capsys):
    d = world["build"] / "pc" / "frame"
    d.mkdir(parents=True)
    (d / "redux.json").write_text("{}")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--runs", "1")
    assert rc == 2 and "--runs must be >= 2" in err and fake.calls == []
    assert (d / "redux.json").read_text() == "{}"                      # nothing was touched: the refusal comes first


def test_build_json_refuses_fewer_than_two_runs():
    log = rf.parse_log(synth_log())
    rgbs = [picture(1)] * len(MOMS)
    with pytest.raises(ValueError, match="needs 2 that agree"):
        rf.build_json(MOMS, log["moments"], rgbs, "abc1234", "e" * 40, 1)


@pytest.mark.parametrize("ref", [
    {"commit": "abc1234", "runs": 1, "run_to_run_identical": True},
    {"commit": "abc1234", "runs": 2, "run_to_run_identical": False},
    {"commit": "abc1234", "runs": 2},
    {"commit": "abc1234", "run_to_run_identical": True},
    {"commit": "abc1234", "runs": True, "run_to_run_identical": True},
    {"commit": "abc1234", "runs": "2", "run_to_run_identical": True},
    "abc1234",
    None,
])
def test_frame_run_refuses_an_unverified_reference(pcw, capsys, ref):
    doc = json.loads((pcw.out / "redux.json").read_text())
    doc["redux"] = ref
    (pcw.out / "redux.json").write_text(json.dumps(doc))
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "not a verified reference" in err and "redux_frame.py" in err and pcw.calls == []


def test_the_cached_reference_of_a_single_run_is_refused_not_reused(pcw, capsys):
    """What an earlier `--runs 1` wrote (runs 1, identical claimed): `make pc-frame` would reuse it as fresh."""
    doc = json.loads((pcw.out / "redux.json").read_text())
    doc["redux"].update(runs=1, run_to_run_identical=True)
    (pcw.out / "redux.json").write_text(json.dumps(doc))
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "has runs 1" in err and "REDUX=1" in err and "MATCH" not in out and pcw.calls == []


# --- symbolic links in the path components (review m7-frame r1, P2 3) ---------------------------------------------------------

def test_under_build_judges_the_spelling_not_the_resolved_path(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "pc" / "real").mkdir(parents=True)
    (build / "pc" / "alias").symlink_to(build / "pc" / "real")             # a link to another place inside build/
    (tmp_path / "elsewhere").mkdir()
    (build / "pc" / "out").symlink_to(tmp_path / "elsewhere")
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    assert rf.under_build(build / "pc" / "real" / "x.png", "a file") == build / "pc" / "real" / "x.png"
    assert rf.under_build(build / "pc" / "not-yet" / "x.png", "a file") == build / "pc" / "not-yet" / "x.png"       # missing is fine
    for bad in (build / "pc" / "alias", build / "pc" / "alias" / "x.png", build / "pc" / "out" / "x.png", build / "pc" / "out"):
        with pytest.raises(rf.SetupError, match="symbolic link"):
            rf.under_build(bad, "--out")
    with pytest.raises(rf.SetupError, match="not under"):
        rf.under_build(build / "pc" / "real" / ".." / "x", "--out")      # a `..` is never followed or collapsed
    with pytest.raises(rf.SetupError, match="not under"):
        rf.under_build(tmp_path / "elsewhere" / "x", "--out")


def test_a_linked_build_root_is_refused(tmp_path, monkeypatch):
    (tmp_path / "real" / "pc").mkdir(parents=True)
    (tmp_path / "build").symlink_to(tmp_path / "real")
    monkeypatch.setattr(redux_otmap, "BUILD", tmp_path / "build")
    with pytest.raises(rf.SetupError, match="symbolic link"):
        rf.under_build(tmp_path / "build" / "pc" / "frame", "--out")
    with pytest.raises(rf.SetupError, match="symbolic link"):
        rf.checked_destination(tmp_path / "build" / "pc" / "frame" / "redux.json", "the result file")


def test_publish_bytes_refuses_a_directory_link_in_its_path(tmp_path, monkeypatch):
    build = tmp_path / "build"
    (build / "real").mkdir(parents=True)
    (build / "alias").symlink_to(build / "real")
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    with pytest.raises(rf.SetupError, match="symbolic link"):
        rf.publish_bytes(build / "alias" / "x.png", b"data", "a picture")
    assert list((build / "real").iterdir()) == []
    rf.publish_bytes(build / "real" / "x.png", b"data", "a picture")
    assert (build / "real" / "x.png").read_bytes() == b"data"


def link_to_inside(world, name, parent=None):
    """build/pc/<name> -> another real directory inside build/."""
    parent = parent or world["build"] / "pc"
    parent.mkdir(parents=True, exist_ok=True)
    target = world["build"] / "pc" / "kept"
    target.mkdir(parents=True, exist_ok=True)
    (parent / name).symlink_to(target)
    return target


@pytest.mark.parametrize("where", ["out", "redux", "scratch"])
@pytest.mark.parametrize("target", ["inside", "outside"])
def test_redux_frame_refuses_a_linked_directory(world, capsys, tmp_path, where, target):
    dest = world["build"] / "pc" / "kept" if target == "inside" else tmp_path / "outside"
    dest.mkdir(parents=True, exist_ok=True)
    if where == "out":
        (world["build"] / "pc").mkdir(parents=True, exist_ok=True)
        (world["build"] / "pc" / "frame").symlink_to(dest)
    elif where == "redux":
        (world["build"] / "pc" / "frame").mkdir(parents=True)
        (world["build"] / "pc" / "frame" / "redux").symlink_to(dest)
    else:
        (world["build"] / "pc").mkdir(parents=True, exist_ok=True)
        (world["build"] / "pc" / "frame-work").symlink_to(dest)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 2 and "symbolic link" in err and fake.calls == []
    assert list(dest.iterdir()) == []                                  # nothing was written through the link


def test_redux_frame_refuses_a_linked_build_root(world, capsys, tmp_path, monkeypatch):
    link = tmp_path / "build-link"
    link.symlink_to(world["build"])
    monkeypatch.setattr(redux_otmap, "BUILD", link)
    monkeypatch.setattr(rf, "BUILD", link)
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--out", str(link / "pc" / "frame"))
    assert rc == 2 and "symbolic link" in err and fake.calls == []
    assert not (world["build"] / "pc" / "frame").exists()


def test_redux_frame_refuses_a_log_through_a_linked_directory(world, capsys):
    target = link_to_inside(world, "logs")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--log", str(world["build"] / "pc" / "logs" / "redux.log"))
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and list(target.iterdir()) == []


@pytest.mark.parametrize("where", ["pc", "diff", "redux", "out"])
@pytest.mark.parametrize("target", ["inside", "outside"])
def test_frame_run_refuses_a_linked_directory(pcw, capsys, tmp_path, where, target):
    import shutil
    dest = pcw.build / "pc" / "kept" if target == "inside" else tmp_path / "outside"
    if where == "out":
        shutil.move(pcw.out, dest)
        pcw.out.symlink_to(dest)
    elif where == "redux":
        shutil.move(pcw.out / "redux", dest)
        (pcw.out / "redux").symlink_to(dest)
    else:
        dest.mkdir(parents=True, exist_ok=True)
        (pcw.out / where).symlink_to(dest)
    before = sorted(p.name for p in dest.iterdir())
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "symbolic link" in err and pcw.calls == []
    assert sorted(p.name for p in dest.iterdir()) == before             # the program wrote nothing through the link


def test_frame_run_refuses_a_linked_build_root(pcw, capsys, tmp_path, monkeypatch):
    link = tmp_path / "build-link"
    link.symlink_to(pcw.build)
    monkeypatch.setattr(redux_otmap, "BUILD", link)
    monkeypatch.setattr(rf, "BUILD", link)
    rc, out, err = pcw.main(capsys, "--out", str(link / "pc" / "frame"))
    assert rc == 2 and "symbolic link" in err and pcw.calls == []


def test_frame_run_refuses_a_picture_name_that_leaves_the_directory(pcw, capsys):
    doc = json.loads((pcw.out / "redux.json").read_text())
    doc["moments"][0]["png"] = "../frame/redux/a.png"
    (pcw.out / "redux.json").write_text(json.dumps(doc))
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "not under" in err and pcw.calls == []


# --- scripted pad input at game events (docs/pc-port/clock-and-pad.md, "Scripted input") --------------------------------------------------

def press_yaml(tmp_path, presses, name="pm.yaml"):
    p = tmp_path / name
    p.write_text("press:\n" + "".join(f"  - {{{e}}}\n" for e in presses) + "moments:\n  - {name: a, spec: \"pass:5\", what: x}\n")
    return p


def test_load_presses_accepts_every_chord_and_prints_it_in_the_list_order(tmp_path):
    """all 14 buttons, 72 characters, given in reverse with a repeat: no length limit, and the text both sides print is the one in BUTTONS'
    order (what pc_game --press renders from its mask)"""
    rev = "+".join(reversed(rf.BUTTONS)) + "+SELECT"
    got = rf.load_presses(press_yaml(tmp_path, [f'spec: "pass:5", button: {rev}, hold: 4']))
    assert got == [{"spec": "pass:5", "button": "+".join(rf.BUTTONS), "hold": 4}] and len(got[0]["button"]) == 72
    assert rf.press_args(got) == ["--press", "pass:5", "+".join(rf.BUTTONS) + ",4"]
    assert rf.press_env(got) == "pass:5|" + "+".join(rf.BUTTONS) + "|4"


def test_load_presses_reads_spec_button_hold_with_the_default(tmp_path):
    p = press_yaml(tmp_path, ['spec: "cd:9+400", button: START', 'spec: "pass:7", button: "START+CROSS", hold: 12'])
    assert rf.load_presses(p) == [{"spec": "cd:9+400", "button": "START", "hold": 6},
                                  {"spec": "pass:7", "button": "START+CROSS", "hold": 12}]
    assert rf.load_presses(moments_yaml(tmp_path, [("a", "pass:5", "x")])) == []              # no list: no input at all


@pytest.mark.parametrize("entry, why", [
    ('spec: "cd:9+400"', "needs spec and button"),
    ('button: START', "needs spec and button"),
    ('spec: "cd:9+400", button: START, extra: 1', "needs spec and button"),
    ('spec: "pass:0", button: START', "not pass:P or cd:N+K"),
    ('spec: "pass:5", button: start', "not button names"),
    ('spec: "pass:5", button: L3', "not button names"),
    ('spec: "pass:5", button: "START+"', "not button names"),
    ('spec: "pass:5", button: START, hold: 0', "the hold must be"),
    ('spec: "pass:5", button: START, hold: 1', "the hold must be"),
    ('spec: "pass:5", button: START, hold: 3', "the hold must be"),
    ('spec: "pass:5", button: START, hold: 1000001', "the hold must be"),
    ('spec: "pass:5", button: START, hold: "6"', "the hold must be"),
])
def test_a_malformed_press_is_a_setup_error(tmp_path, entry, why):
    with pytest.raises(rf.SetupError) as e:
        rf.load_presses(press_yaml(tmp_path, [entry]))
    assert why in str(e.value)


def test_the_shortest_inline_hold_is_four_passes(tmp_path):
    assert rf.MIN_REDUX_HOLD == 4
    assert rf.load_presses(press_yaml(tmp_path, ['spec: "pass:5", button: START, hold: 4'])) == [
        {"spec": "pass:5", "button": "START", "hold": 4}]
    with pytest.raises(rf.SetupError, match="four-pass minimum"):
        rf.load_presses(press_yaml(tmp_path, ['spec: "pass:5", button: START, hold: 3']))


def test_press_env_and_pc_game_arguments_name_the_same_presses():
    ps = [{"spec": "cd:9+400", "button": "START", "hold": 6}, {"spec": "pass:7", "button": "START+CROSS", "hold": 12}]
    assert rf.press_env(ps) == "cd:9+400|START|6;pass:7|START+CROSS|12"
    assert rf.press_args(ps) == ["--press", "cd:9+400", "START,6", "--press", "pass:7", "START+CROSS,12"]
    assert rf.press_env([]) == "" and rf.press_args([]) == []


PRESS = [{"spec": "cd:9+400", "button": "START", "hold": 6}]


def pline(k=1, spec="cd:9+400", buttons="START", what="down", p=3819, cd=9, since=400, stage=1, window=0x14):
    return f"press {k} {spec} {buttons} {what} pass={p} cd={cd} since={since} frame=7000 stage={stage} window=0x{window:08x}\n"


def test_the_probe_log_carries_the_press_lines():
    log = rf.parse_log(synth_log(extra=pline() + pline(what="up", p=3825, since=406, stage=0)))
    assert [(r["k"], r["what"], r["pass"], r["since"], r["stage"], r["window"]) for r in log["presses"]] == [
        (1, "down", 3819, 400, 1, 0x14), (1, "up", 3825, 406, 0, 0x14)]
    assert rf.validate_log(log, MOMS, PRESS) == []
    assert rf.parse_log(synth_log())["presses"] == []


@pytest.mark.parametrize("extra, what", [
    (pline(k=2, spec="pass:3819"), "never went down"),
    (pline() + pline(), "went down twice"),
    (pline(what="up"), "came up before it went down"),
    (pline(buttons="CROSS"), "expected cd:9+400 START"),
    (pline() + pline(k=2, spec="pass:3"), "is not in the list"),
])
def test_validate_log_checks_the_presses(extra, what):
    problems = rf.validate_log(rf.parse_log(synth_log(extra=extra)), MOMS, PRESS)
    assert any(what in pr for pr in problems), problems


def test_future_presses_stay_in_the_script_but_are_not_required_in_a_capture_log():
    log = rf.parse_log(synth_log())
    def press(spec):
        return {"spec": spec, "button": "CROSS", "hold": 2}

    assert rf.validate_log(log, MOMS, [press("pass:208"), press("cd:7+6"), press("cd:8+1")]) == []
    problems = rf.validate_log(log, MOMS, [press("pass:207"), press("cd:7+5"), press("cd:6+900")])
    assert len(problems) == 3 and all("never went down" in p for p in problems)


def test_a_reference_keeps_future_press_ordinals(pcw, capsys):
    presses = [{"spec": "pass:9000", "button": "CROSS", "hold": 4}, *PC_PRESS]
    press_world(pcw, [{**event, "k": 2} for event in REF_EVENTS], presses)
    pcw.press_text = pc_press(k=2) + pc_press(k=2, what="up", p=206, since=5)
    rc, out, err = pcw.main(capsys)
    assert rc == 0, (out, err)


def test_a_log_with_a_press_nobody_asked_for_is_refused():
    assert any("is not in the list" in pr for pr in rf.validate_log(rf.parse_log(synth_log(extra=pline())), MOMS))


EVENTS = [{"k": 1, "what": "down", "pass": 3819, "cd": 9, "since": 400}, {"k": 1, "what": "up", "pass": 3825, "cd": 9, "since": 406}]


@pytest.mark.parametrize("extra, what", [
    (pline(since=399), "not at its moment cd:9+400"),
    (pline(cd=8), "not at its moment cd:9+400"),
    (pline() + pline(what="up", p=3826, since=407), "not hold 6 passes later"),
    (pline() + pline(what="up", p=3824, since=405), "not hold 6 passes later"),
    (pline() + pline(what="up", p=3825, since=406) + pline(what="up", p=3825, since=406), "came up twice"),
])
def test_validate_log_checks_the_observed_timing(extra, what):
    problems = rf.validate_log(rf.parse_log(synth_log(extra=extra)), MOMS, PRESS)
    assert any(what in pr for pr in problems), problems


def test_a_release_due_before_the_last_pass_reached_must_be_in_the_log():
    two = PRESS + [{"spec": "pass:3830", "button": "CROSS", "hold": 6}]
    # the run was at pass 3830, press 1's release was due at 3825
    late = pline(k=2, spec="pass:3830", buttons="CROSS", p=3830)
    problems = rf.validate_log(rf.parse_log(synth_log(extra=pline() + late)), MOMS, two)
    assert any("press 1 was not released at pass 3825 although the run reached pass 3830" in pr for pr in problems), problems
    # a run that ended before the release was due is fine
    assert rf.validate_log(rf.parse_log(synth_log(extra=pline())), MOMS, PRESS) == []
    assert any("never went down" in p for p in rf.press_event_problems([], PRESS, 10 ** 6))      # nothing went down: a problem


def test_a_pass_spec_is_checked_against_the_pass_number():
    ps = [{"spec": "pass:50", "button": "START", "hold": 4}]
    ok = [{"k": 1, "what": "down", "pass": 50, "cd": 1, "since": 3}, {"k": 1, "what": "up", "pass": 54, "cd": 1, "since": 7}]
    assert rf.press_event_problems(ok, ps, 54) == []
    assert any("not at its moment pass:50" in p for p in rf.press_event_problems([{**ok[0], "pass": 51}], ps, 51))


def test_the_result_file_records_the_presses():
    log = rf.parse_log(synth_log())
    rgbs = [bytes(320 * 240 * 3)] * 2
    assert rf.build_json(MOMS, log["moments"], rgbs, "abc1234", "e" * 40, 2)["presses"] == []
    assert rf.build_json(MOMS, log["moments"], rgbs, "abc1234", "e" * 40, 2, PRESS)["presses"] == PRESS
    assert rf.build_json(MOMS, log["moments"], rgbs, "abc1234", "e" * 40, 2)["press_events"] == []
    assert rf.build_json(MOMS, log["moments"], rgbs, "abc1234", "e" * 40, 2, PRESS, EVENTS)["press_events"] == EVENTS


def test_the_presses_reach_redux_through_a_file(world, capsys, tmp_path, monkeypatch):
    monkeypatch.setenv("MML_FRAME_PRESS", "inherited")
    monkeypatch.setenv("MML_FRAME_PRESS_FILE", "inherited")
    mfile = tmp_path / "pm.yaml"
    mfile.write_text("press:\n  - {spec: \"cd:9+400\", button: START}\nmoments:\n"
                     + "".join(f"  - {{name: {m['name']}, spec: \"{m['spec']}\", what: x}}\n" for m in MOMS))
    args = list(world["args"])
    args[args.index("--moments") + 1] = str(mfile)
    world = dict(world, args=args)
    fake = Fake(logs=[synth_log(extra=pline())])
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and err == "", (out, err)
    assert fake.press_files == ["cd:9+400|START|6"] * 2
    assert all("MML_FRAME_PRESS" not in env and env["MML_SMOKE_NO_INPUT"] == "1" for _, env, _ in fake.calls)
    doc = json.loads((world["build"] / "pc" / "frame" / "redux.json").read_text())
    assert doc["presses"] == [{"spec": "cd:9+400", "button": "START", "hold": 6}]
    assert [(e["k"], e["what"]) for e in doc["press_events"]] == [(1, "down")]
    # without a list the variable is not set at all, even when the caller's environment has one
    fake2 = Fake()
    plain = moments_yaml(tmp_path, [(m["name"], m["spec"], m["what"]) for m in MOMS], "plain.yaml")
    rc, out, err = run_main(dict(world, args=world["args"][:world["args"].index("--moments") + 1] + [str(plain)]
                                 + world["args"][world["args"].index("--moments") + 2:]), capsys, fake2)
    assert rc == 0 and all({"MML_FRAME_PRESS", "MML_FRAME_PRESS_FILE"}.isdisjoint(env) for _, env, _ in fake2.calls)


def test_a_missed_press_fails_the_run(world, capsys, tmp_path):
    mfile = tmp_path / "pm.yaml"
    mfile.write_text("press:\n  - {spec: \"cd:9+400\", button: START}\nmoments:\n"
                     + "".join(f"  - {{name: {m['name']}, spec: \"{m['spec']}\", what: x}}\n" for m in MOMS))
    args = list(world["args"])
    args[args.index("--moments") + 1] = str(mfile)
    due = synth_log().replace("cd=7 since=5", "cd=9 since=400")
    rc, out, err = run_main(dict(world, args=args), capsys, Fake(logs=[due]))
    assert rc == 1 and "never went down" in err


PC_PRESS = [{"spec": "cd:7+1", "button": "START", "hold": 4}]
REF_EVENTS = [{"k": 1, "what": "down", "pass": 200, "cd": 7, "since": 1}, {"k": 1, "what": "up", "pass": 204, "cd": 7, "since": 5}]


def pc_press(k=1, spec="cd:7+1", buttons="START", what="down", p=202, cd=7, since=1):
    return f"pc_game: press {k} {spec} {buttons} {what} at pass={p} cd={cd} since={since} vblank=5 stage=1 window=0x00000014\n"


def press_world(pcw, events=REF_EVENTS, presses=PC_PRESS):
    """pcw with the moments file asking for `presses` and a reference that was taken with them and observed `events`"""
    pcw.mfile.write_text("press:\n" + "".join(f"  - {{spec: \"{p['spec']}\", button: {p['button']}, hold: {p['hold']}}}\n" for p in presses)
                         + pcw.mfile.read_text())
    pcw.ref_doc["presses"] = [dict(p) for p in presses]
    pcw.ref_doc["press_events"] = [dict(e) for e in events]
    pcw.write_ref()
    return pcw


def test_frame_run_hands_the_presses_to_pc_game_and_checks_the_reference(pcw, capsys):
    pcw.mfile.write_text("press:\n  - {spec: \"cd:7+1\", button: START, hold: 8}\n" + pcw.mfile.read_text())
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "scripted input" in err and pcw.calls == []                 # the reference was taken with no input
    pcw.ref_doc["presses"] = [{"spec": "cd:7+1", "button": "START", "hold": 8}]
    pcw.write_ref()
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "press_events" in err and pcw.calls == []                    # taken with the input, but no observations kept
    pcw.ref_doc["press_events"] = [{"k": 1, "what": "down", "pass": 200, "cd": 7, "since": 1},
                                   {"k": 1, "what": "up", "pass": 208, "cd": 7, "since": 9}]
    pcw.write_ref()
    pcw.press_text = pc_press(p=202) + pc_press(what="up", p=210, since=9)
    rc, out, err = pcw.main(capsys)
    assert rc == 0, (out, err)
    extra = pcw.calls[0][2]
    assert "--press" not in extra
    assert pcw.press_files == ["cd:7+1 START,8\n"]
    assert not Path(extra[extra.index("--press-file") + 1]).exists()


def test_the_pc_events_equal_the_observed_ones_by_cd_coordinates_not_pass_numbers(pcw, capsys):
    press_world(pcw)
    pcw.press_text = pc_press(p=202) + pc_press(what="up", p=206, since=5)           # the PC's pass numbers are the Redux ones + 2
    rc, out, err = pcw.main(capsys)
    assert rc == 0 and "DIFF" not in out, (out, err)


@pytest.mark.parametrize("text, what", [
    ("", "press 1 (cd:7+1) down missing on the PC"),                                            # a fire is missing
    (pc_press(p=203, since=2) + pc_press(what="up", p=207, since=6), "press 1 (cd:7+1) down: PC at (7, 2)"),   # shifted by one top
    (pc_press(p=202) + pc_press(what="up", p=205, since=4), "press 1 (cd:7+1) up: PC at (7, 4)"),             # released early
    (pc_press(p=202), "press 1 (cd:7+1) up missing on the PC"),                                 # never released
    (pc_press(p=202) + pc_press(what="up", p=206, since=5) + pc_press(what="up", p=206, since=5), "up twice on the PC"),
    (pc_press(p=202) + pc_press(what="up", p=206, since=5) + pc_press(k=2, spec="pass:3", p=3), "not in the list of presses"),
    (pc_press(p=202, buttons="CROSS") + pc_press(what="up", p=206, since=5), "which is not what was asked"),
])
def test_a_missing_shifted_or_early_pc_event_is_a_difference_even_when_the_list_agrees(pcw, capsys, text, what):
    press_world(pcw)
    pcw.press_text = text
    rc, out, err = pcw.main(capsys)
    assert rc == 1 and any(l.startswith("DIFF    input: ") and what in l for l in out.splitlines()), (out, err)
    assert "unexpected" in out.strip().splitlines()[-1] and ", 0 unexpected" not in out.strip().splitlines()[-1]


def test_events_after_the_last_common_moment_are_not_compared(pcw, capsys):
    """Redux's moments are at pass 207 and the PC's at 209: an up at pass 213 (Redux) or 215 (PC) is beyond what either run is known to
    have seen"""
    ev = [{"k": 1, "what": "down", "pass": 205, "cd": 7, "since": 1}, {"k": 1, "what": "up", "pass": 209, "cd": 7, "since": 5}]
    press_world(pcw, ev)
    pcw.press_text = pc_press(p=207)
    rc, out, err = pcw.main(capsys)
    assert rc == 0 and "DIFF" not in out, (out, err)


def test_a_reference_whose_events_break_the_press_timing_is_a_setup_error(pcw, capsys):
    press_world(pcw, [REF_EVENTS[0], {**REF_EVENTS[1], "pass": 203}])
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "observed press events are not the scripted input" in err and pcw.calls == []


@pytest.mark.parametrize("events, what", [
    ([], "press 1 (cd:7+1 START) never went down"),                                             # asked for, nothing observed
    ([REF_EVENTS[0], REF_EVENTS[0], REF_EVENTS[1]], "press 1 went down twice"),                 # a duplicate down
    ([REF_EVENTS[1]], "press 1 came up before it went down"),                                   # an orphan release
    ([REF_EVENTS[0], REF_EVENTS[1], {**REF_EVENTS[0], "k": 2}], "press 2 is not in the list"),   # a press nobody asked for
    ([REF_EVENTS[1], REF_EVENTS[0]], "press 1 came up before it went down"),                     # the release comes first
    ([REF_EVENTS[0], REF_EVENTS[1], REF_EVENTS[1]], "press 1 came up twice"),
])
def test_a_reference_with_a_broken_event_structure_is_a_setup_error_before_the_pc_runs(pcw, capsys, events, what):
    press_world(pcw, events)
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "observed press events are not the scripted input" in err and what in err and pcw.calls == []


def test_the_structure_checks_are_the_log_validations(pcw):
    """validate_log and the reference consumer call one function: the same events give the same problems from both"""
    ev = [REF_EVENTS[0], REF_EVENTS[0], REF_EVENTS[1], {**REF_EVENTS[1], "k": 3}]
    problems = rf.press_event_problems(ev, PC_PRESS, 10 ** 6)
    assert "press 1 went down twice" in problems and "press 3 is not in the list" in problems
    log = rf.parse_log(synth_log(extra=pline(k=1, spec="cd:7+1", buttons="START", p=200) * 2))
    assert "press 1 went down twice" in rf.validate_log(log, MOMS, PC_PRESS)


def test_compare_press_events_by_spec_kind():
    ps = [{"spec": "pass:50", "button": "START", "hold": 4}, {"spec": "cd:2+3", "button": "UP", "hold": 4}]
    ref = [{"k": 1, "what": "down", "pass": 50, "cd": 1, "since": 9}, {"k": 2, "what": "down", "pass": 60, "cd": 2, "since": 3}]
    pc = [{"k": 1, "what": "down", "pass": 50, "cd": 1, "since": 9}, {"k": 2, "what": "down", "pass": 62, "cd": 2, "since": 3}]
    assert fr.compare_press_events(ps, ref, pc, 100, 100) == []
    pc[0]["pass"] = 51                                                                  # a `pass:` event is compared by pass number
    assert any("press 1 (pass:50) down: PC at (51,)" in p for p in fr.compare_press_events(ps, ref, pc, 100, 100))
    pc[0]["pass"], pc[1]["since"] = 50, 4                                                              # a `cd:` event by (cd, since)
    assert any("press 2 (cd:2+3) down: PC at (2, 4)" in p for p in fr.compare_press_events(ps, ref, pc, 100, 100))
    pc[1]["since"] = 3
    assert fr.compare_press_events(ps, ref, pc, 55, 100) != []                          # Redux's limit cuts press 2's down: extra on the PC
    assert fr.compare_press_events(ps, ref, pc[:1], 55, 100) == []
    assert fr.parse_pc_press_events(pc_press() + "junk\n" + pc_press(what="up", p=206, since=5)) == [
        {"k": 1, "spec": "cd:7+1", "buttons": "START", "what": "down", "pass": 202, "cd": 7, "since": 1},
        {"k": 1, "spec": "cd:7+1", "buttons": "START", "what": "up", "pass": 206, "cd": 7, "since": 5}]


def test_game_run_passes_press_and_trace_state_to_the_program(monkeypatch, tmp_path):
    prog = tmp_path / "build" / "pc"
    prog.mkdir(parents=True)
    (prog / "pc_game").write_text("")
    monkeypatch.setattr(game_run, "ROOT", tmp_path)
    seen = []

    def fake_run(program, timeout, log, extra):
        seen.append(list(extra))
        Path(log).write_text("")
        return True, "pc-game: exited with status 0"

    monkeypatch.setattr(game_run, "run", fake_run)
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra: ["--cue", "x.cue"])
    game_run.main(["--frames", "0", "--press", "cd:9+400", "START,8", "--press", "pass:9", "CROSS", "--trace-state"])
    extra = seen[0]
    assert extra[:6] == ["--press", "cd:9+400", "START,8", "--press", "pass:9", "CROSS"] and "--trace-state" in extra


def test_the_probe_presses_from_the_vsync_not_from_a_breakpoint():
    assert "MML_FRAME_PRESS" in PROBE and "setOverride" in PROBE and "clearOverride" in PROBE
    body = PROBE[PROBE.index("local function apply_wanted"):PROBE.index("-- the loop top")]
    assert "setOverride" in body
    # the GPU::Vsync listener, registered through vsync_rotate.lua's SMOKE.vsync_listener since 023c2ddb3 (D9 R5; it
    # was `P.vsync = PCSX.Events.createEventListener(...)`), is the one place that calls apply_wanted, and apply_wanted
    # is the one place that touches the pad: the breakpoints only set P.want
    start = PROBE.index("SMOKE.vsync_listener(function()")
    vsync = (start, PROBE.index("\nend)", start))
    assert "pcall(apply_wanted)" in PROBE[vsync[0]:vsync[1]]
    code = re.sub(r"--[^\n]*", lambda m: " " * len(m.group()), PROBE)      # Lua comments blanked, offsets kept
    defn = (PROBE.index("local function apply_wanted"), PROBE.index("-- the loop top"))
    for word, (lo, hi) in (("apply_wanted", vsync), ("Override", defn)):
        sites = [m.start() for m in re.finditer(r"\b\w*" + word + r"\b", code) if not defn[0] <= m.start() < defn[0] + 40]
        assert sites and all(lo <= s < hi for s in sites), (word, sites)


@needs_game
@pytest.mark.parametrize("args, why", [
    (["--press", "pass:0", "START"], "--press: the moment is not pass:P or cd:N+K"),
    (["--press", "pass:5", "start"], "--press: not a button name"),
    (["--press", "pass:5", "START,0"], "--press: the hold is not a count"),
    (["--press", "pass:5"], "unknown or incomplete argument"),
    (["--press", "pass:5", "START", "--window"], "--press and --press-file need a headless run"),
])
def test_pc_game_refuses_bad_press_arguments(args, why):
    p = run_game(*args)
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: ") and why in p.stderr, (p.returncode, p.stderr)


@needs_game
def test_pc_game_takes_the_full_fourteen_button_chord_and_prints_it_whole():
    """every chord the Redux side accepts: 72 characters, in the list's order, each once, in both event lines (a reversed one with a
    repeat too)"""
    chord = "+".join(rf.BUTTONS)
    p = run_game("--press", "pass:5", chord + ",4", "--press", "pass:6", "+".join(reversed(rf.BUTTONS)) + "+SELECT", "--frames", "20")
    lines = [l for l in p.stdout.splitlines() if l.startswith("pc_game: press ")]
    assert "too long" not in p.stderr and p.returncode in (0, 1), (p.returncode, p.stderr)
    assert [l.split()[2:6] for l in lines if " down " in l] == [["1", "pass:5", chord, "down"], ["2", "pass:6", chord, "down"]], lines


# --- the frame bound of a scripted run (game_run.py; finding: a late press must be reached) -----------------------------------

def test_press_list_reads_both_spellings():
    # the program's own order: what follows `--` comes before the wrapper's --press pairs (main builds a.args, dumps, presses)
    assert game_run.press_list([("cd:9+400", "START")], ["--press", "pass:7", "CROSS,3", "--trace-state"]) == [
        ("pass:7", "CROSS,3"), ("cd:9+400", "START")]
    assert game_run.press_list([], ["--press", "pass:7"]) == []                                       # incomplete: the program refuses it
    assert game_run.press_list([], []) == []


@pytest.mark.parametrize("presses, bound", [
    ([], None),
    ([("pass:5000", "START")], 5000 + 6 + game_run.DEFAULT_FRAMES),
    ([("pass:5000", "START,100"), ("pass:20", "CROSS")], 5000 + 100 + game_run.DEFAULT_FRAMES),
    ([("cd:9+400", "START")], game_run.PRESS_CD_FRAMES),
    ([("cd:9+400", "START"), ("pass:9000", "CROSS")], 9000 + 6 + game_run.DEFAULT_FRAMES),
])
def test_press_bound_reaches_the_latest_press(presses, bound):
    assert game_run.press_bound(presses) == bound


def test_the_documented_example_press_is_inside_its_default_bound():
    # cd:9+400 fires at pass 3819 and the menu is up at 3820 (m7-start r1 report); the CROSS of the same walk at cd:9+700 is pass 4119
    assert game_run.PRESS_CD_FRAMES >= 4119 + 6 + 400


def test_resolve_frames_with_presses():
    p = [("cd:9+400", "START")]
    assert game_run.resolve_frames(None, False, [], p) == (game_run.PRESS_CD_FRAMES, [])
    assert game_run.resolve_frames(None, False, [], []) == (game_run.DEFAULT_FRAMES, [])
    assert game_run.resolve_frames(250, False, [], p) == (250, [])                      # an explicit bound is kept, even a short one
    assert game_run.resolve_frames(0, False, [], p) == (0, [])
    assert game_run.resolve_frames(None, True, [], p) == (0, ["--exit-after-dumps"])    # pictures asked for: the dumps end the run


def test_press_summary():
    out = "pc_game: press 1 cd:9+400 START down at pass=3819 cd=9 since=400 vblank=7643 stage=1 window=0x00000014\n"
    assert game_run.press_summary(out, [], True) == (None, False)
    assert game_run.press_summary(out, [("cd:9+400", "START")], True) == ("pc-game: presses: all 1 went down", False)
    line, failed = game_run.press_summary("", [("cd:9+400", "START"), ("pass:3", "UP")], True)
    assert failed and "0 of 2 went down" in line and "1: cd:9+400 START" in line and "2: pass:3 UP" in line and "raise --frames" in line
    line, failed = game_run.press_summary(out, [("cd:9+400", "START"), ("pass:3", "UP")], False)       # a stop at a stub first: only a note
    assert not failed and "1 of 2 went down" in line and "2: pass:3 UP" in line


def _game_main(monkeypatch, tmp_path, argv, log_text=""):
    prog = tmp_path / "build" / "pc"
    prog.mkdir(parents=True, exist_ok=True)
    (prog / "pc_game").write_text("")
    monkeypatch.setattr(game_run, "ROOT", tmp_path)
    seen = []

    def fake_run(program, timeout, log, extra):
        seen.append(list(extra))
        Path(log).write_text(log_text)
        return True, "pc-game: exited with status 0 (pc_game: frames 1 reached)"

    monkeypatch.setattr(game_run, "run", fake_run)
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra: ["--cue", "x.cue"])
    return game_run.main(argv), seen[0]


def test_game_run_gives_a_late_press_a_bound_that_reaches_it(monkeypatch, tmp_path, capsys):
    log = "pc_game: frames 6000 reached\n" + "pc_game: press 1 cd:9+400 START down at pass=3819 cd=9 since=400 \n"
    rc, extra = _game_main(monkeypatch, tmp_path, ["--press", "cd:9+400", "START"], log)
    assert rc == 0 and extra[extra.index("--frames") + 1] == str(game_run.PRESS_CD_FRAMES), extra
    assert "presses: all 1 went down" in capsys.readouterr().out


def test_game_run_sees_a_press_after_the_double_dash(monkeypatch, tmp_path):
    _, extra = _game_main(monkeypatch, tmp_path, ["--", "--press", "pass:5000", "START,10"])
    assert extra[extra.index("--frames") + 1] == str(5000 + 10 + game_run.DEFAULT_FRAMES), extra


def test_game_run_keeps_an_explicit_frames_and_fails_a_press_the_bound_cut_off(monkeypatch, tmp_path, capsys):
    rc, extra = _game_main(monkeypatch, tmp_path, ["--frames", "100", "--press", "cd:9+400", "START"], "pc_game: frames 100 reached\n")
    out = capsys.readouterr().out
    assert extra[extra.index("--frames") + 1] == "100" and rc == 1 and "never went down" in out and "raise --frames" in out


def test_the_summary_names_the_press_the_program_numbered_when_wrapper_and_program_presses_mix(monkeypatch, tmp_path, capsys):
    """the program's press 1 is the one after `--` (main puts a.args first); only that one fires: the summary must name the wrapper's
    START"""
    log = "pc_game: frames 100 reached\npc_game: press 1 pass:5 CROSS down at pass=5 cd=1 since=2 vblank=9 stage=1 window=0x00000014\n"
    argv = ["--frames", "100", "--press", "pass:5000", "START", "--", "--press", "pass:5", "CROSS"]
    rc, extra = _game_main(monkeypatch, tmp_path, argv, log)
    out = capsys.readouterr().out
    first = extra.index("--press")
    assert extra[first:first + 3] == ["--press", "pass:5", "CROSS"], extra
    assert extra[first + 3:first + 6] == ["--press", "pass:5000", "START"], extra
    assert rc == 1 and "1 of 2 went down" in out and "2: pass:5000 START" in out and "1: pass:5 CROSS" not in out, out


# --- --press-file: a long route from a press script (m7-jevpc) -----------------------------------------------------------

def test_press_list_reads_a_press_file_in_the_programs_order(tmp_path):
    f = tmp_path / "route.txt"
    f.write_text("# a route\npass:10 START   # trailing\n\ncd:9+400\tCROSS+UP,4\n")
    assert game_run.read_press_file(f) == [("pass:10", "START"), ("cd:9+400", "CROSS+UP,4")]
    # what follows `--` comes first, a file in it is read the same way, then this script's own presses
    assert game_run.press_list([("pass:99", "UP")], ["--press-file", str(f), "--press", "pass:7", "CROSS"]) == [
        ("pass:10", "START"), ("cd:9+400", "CROSS+UP,4"), ("pass:7", "CROSS"), ("pass:99", "UP")]
    assert game_run.press_list([], ["--press-file"]) == []                                             # incomplete: the program refuses it


@pytest.mark.parametrize("text, why", [("pass:5\n", "line 1: not `MOMENT"), ("pass:5 UP extra\n", "line 1"), ("\n\npass:5,UP\n", "line 3")])
def test_a_malformed_press_file_is_a_setup_error(tmp_path, text, why):
    f = tmp_path / "bad.txt"
    f.write_text(text)
    with pytest.raises(game_run.SetupError, match="--press-file"):
        game_run.read_press_file(f)
    try:
        game_run.read_press_file(f)
    except game_run.SetupError as e:
        assert why in str(e)
    with pytest.raises(game_run.SetupError, match="--press-file"):
        game_run.read_press_file(tmp_path / "missing.txt")


def test_own_presses_keep_the_order_the_options_were_given(tmp_path):
    f = tmp_path / "r.txt"
    f.write_text("pass:20 UP\npass:30 DOWN\n")
    ap_args = ["--press", "pass:5", "START", "--press-file", str(f), "--press", "pass:50", "CROSS,4"]
    ns = type("NS", (), {})()
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument("--press", nargs=2, action=game_run.OrderedPress, default=[])
    ap.add_argument("--press-file", action=game_run.OrderedPress, default=[])
    ap.parse_args(ap_args, namespace=ns)
    words, pairs = game_run.own_presses(ns.press_order)
    assert words == ["--press", "pass:5", "START", "--press-file", str(f), "--press", "pass:50", "CROSS,4"]
    assert pairs == [("pass:5", "START"), ("pass:20", "UP"), ("pass:30", "DOWN"), ("pass:50", "CROSS,4")]


def test_game_run_passes_a_press_file_on_and_bounds_the_run_by_its_last_press(monkeypatch, tmp_path, capsys):
    f = tmp_path / "route.txt"
    f.write_text("pass:100 START\npass:3000 UP,50\n")
    log = "pc_game: frames 3650 reached\npc_game: press 1 pass:100 START down at pass=100 \npc_game: press 2 pass:3000 UP down at pass=3000 \n"
    rc, extra = _game_main(monkeypatch, tmp_path, ["--press-file", str(f)], log)
    assert rc == 0 and extra[extra.index("--press-file") + 1] == str(f) and "--press" not in extra, extra
    assert extra[extra.index("--frames") + 1] == str(3000 + 50 + game_run.DEFAULT_FRAMES)
    assert "presses: all 2 went down" in capsys.readouterr().out


def test_game_run_refuses_an_unreadable_press_file_before_the_run(monkeypatch, tmp_path, capsys):
    ran = []
    monkeypatch.setattr(game_run, "run", lambda *a, **k: ran.append(a) or (True, "x"))
    prog = tmp_path / "build" / "pc"
    prog.mkdir(parents=True)
    (prog / "pc_game").write_text("")
    monkeypatch.setattr(game_run, "ROOT", tmp_path)
    assert game_run.main(["--press-file", str(tmp_path / "nope.txt")]) == 2 and not ran
    assert "--press-file" in capsys.readouterr().err


def test_a_long_route_names_only_the_first_presses_that_never_went_down():
    presses = [(f"pass:{10 + i}", "UP") for i in range(172)]
    line, failed = game_run.press_summary("pc_game: press 1 pass:10 UP down at pass=10 cd=0 \n", presses, False)
    assert not failed and "1 of 172 went down" in line and "2: pass:11 UP" in line and "9: pass:18 UP" in line and "10: pass:19 UP" not in line and "and 163 more" in line


@needs_game
def test_pc_game_takes_a_press_file_longer_than_the_old_bound_and_numbers_the_presses_in_argument_order(tmp_path):
    out = ROOT / "build" / "pc" / "padtest-work"
    out.mkdir(parents=True, exist_ok=True)
    f = out / "route-test.txt"
    f.write_text("# 60 presses\n" + "".join(f"pass:{10 + 10 * i} {'UP' if i % 2 else 'CROSS+LEFT'},4\n" for i in range(60)))
    p = run_game("--press", "pass:5", "START", "--press-file", str(f), "--press", "pass:700", "SQUARE", "--frames", "720")
    downs = [l.split()[2:6] for l in p.stdout.splitlines() if l.startswith("pc_game: press ") and " down " in l]
    assert p.returncode == 0, (p.returncode, p.stderr)
    assert len(downs) == 62 and downs[0] == ["1", "pass:5", "START", "down"] and downs[1][:2] == ["2", "pass:10"], downs[:3]
    assert downs[-1][:3] == ["62", "pass:700", "SQUARE"], downs[-1]


@needs_game
@pytest.mark.parametrize("text, why", [("pass:5\n", "line 1 is not"), ("pass:5 UP\npass:0 UP\n", "line 2: the moment is not pass:P or cd:N+K"),
                                       ("pass:5 start\n", "line 1: not a button name")])
def test_pc_game_refuses_a_bad_press_file_naming_the_line(tmp_path, text, why):
    out = ROOT / "build" / "pc" / "padtest-work"
    out.mkdir(parents=True, exist_ok=True)
    f = out / "bad-route-test.txt"
    f.write_text(text)
    p = run_game("--press-file", str(f))
    assert p.returncode == 2 and p.stderr.startswith("pc_game: setup error: --press-file ") and why in p.stderr, (p.returncode, p.stderr)
    p = run_game("--press-file", str(out / "no-such-route.txt"))
    assert p.returncode == 2 and "cannot read" in p.stderr


# --- the Jev player's side of pc_game: --jev-log / --jev-live (src/pc/game/jev_link.c; m7-jevpc) -------------------------------

JEV_WORK = "build/pc/padtest-work"


def jev_game(*args, env=None, **kw):
    import resource
    import subprocess

    def limits():
        resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    return subprocess.Popen([str(PROGRAM), "--no-card1", *args], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                            preexec_fn=limits, env={"MML_PC_MISSING": "abort", **(env or {})}, **kw)


@needs_game
def test_pc_game_logs_the_jev_state_line_every_step_passes_and_ends_at_the_end_pass():
    (ROOT / JEV_WORK).mkdir(parents=True, exist_ok=True)
    log = ROOT / JEV_WORK / "jev-test.log"
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-test.log", "--jev-from", "5", "--jev-step", "20", "--jev-end-pass", "125",
                 "--press", "pass:30", "START")
    out, _ = p.communicate(timeout=60)
    assert p.returncode == 0, out
    lines = log.read_text().splitlines()
    assert lines[0] == "jev 1 mode=replay backend=pc"
    states = [l for l in lines if l.startswith("S ")]
    assert [int(l.split()[1].split("=")[1]) for l in states] == [5, 25, 45, 65, 85, 105, 125]
    keys = ("stage win x y z yaw hp gmode mode msg ask sel txt stun lock fire rand_calls chapter pending_chapter "
            "area step title flag1a flag0 flag4 flag605 flag606 flag608 flag609 flag7e1 flag21 flag44 flag53 flag534 flag535 flag536 flag49 flag607 flag2a "
            "flag44b flag563 flag4c8 wsel flag604 flag521 jump "  # flag607/flag2a: lane3 c9712d644; flag521/jump: lane6 aead78411
            "flag53d flag521 boat_hp boat_max zenny_raw buster_attack buster_energy buster_range buster_rapid "  # the route facts log_line appends (flag521 again)
            "part0 part1 part2 flag50b flag50d flag50f hp_max flag523 flag537 flag538 flag539 sp_energy flag68 flag618 canteen canteen_max units5 units6 wrcut").split()  # hp_max/flag523: lane6 m7-pcplay59; keys, sp_energy: m7-pcplay60; flag68/618: m7-pcplay63; canteen: m7-pcplay64; units: m7-segroute113
    assert [w.split("=")[0] for w in states[0].split()[3:]] == keys, states[0]
    assert lines[-1].startswith("end pass=125 errors=0 midpass=0 reason=end_pass stage=") and "pc_game: jev: ended at pass 125" in out
    parsed = rf_jev_run().parse_probe_log("\n".join(lines) + "\n")                      # the Python reader takes the whole log
    assert parsed["backend"] == "pc" and len(parsed["states"]) == 7 and parsed["end"]["pass"] == 125
    # the rand() call count: the game's own draws since the program started (m7-jevtools), never decreasing, in the end state too
    counts = [s["rand_calls"] for s in parsed["states"]]
    assert counts == sorted(counts) and parsed["end"]["rand_calls"] == counts[-1], counts


@needs_game
def test_pc_game_jev_counts_the_games_rand_calls_through_the_stage():
    """The count is psyq_rand's: still 0 in the title, and counting once the stage runs (the default preamble reaches it by pass 4500); the same
    run twice gives the same numbers (the generator and the game are deterministic)."""
    (ROOT / JEV_WORK).mkdir(parents=True, exist_ok=True)
    runs = []
    for n in (1, 2):
        p = jev_game("--jev-log", f"{JEV_WORK}/jev-rand{n}.log", "--jev-from", "100", "--jev-step", "200", "--jev-end-pass", "4700",
                     "--press", "cd:9+400", "START", "--press", "cd:9+700", "START", "--press", "pass:4400", "START")
        out, _ = p.communicate(timeout=120)
        assert p.returncode == 0, out
        parsed = rf_jev_run().parse_probe_log((ROOT / JEV_WORK / f"jev-rand{n}.log").read_text())
        runs.append([st["rand_calls"] for st in parsed["states"]] + [parsed["end"]["rand_calls"]])
    assert runs[0] == runs[1] and runs[0] == sorted(runs[0]) and runs[0][0] == 0 and runs[0][-1] > 1000, runs


@needs_game
def test_pc_game_jev_record_logs_the_pad_the_game_is_shown_the_way_the_redux_recorder_does():
    """--jev-record (m7-jevtools): `pad <pass> 0x<mask>` at the first pad refresh after a loop top when the mask changed, the synthetic feed and the
    scripted presses ORed (a chord, an overlap), the header `mode=record`, the end line with `midpass=`."""
    (ROOT / JEV_WORK).mkdir(parents=True, exist_ok=True)
    log = ROOT / JEV_WORK / "jev-rec.log"
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-rec.log", "--jev-record", "--jev-from", "1", "--jev-step", "100", "--jev-end-pass", "400",
                 "--jev-synth", "100|UP|6;200|CROSS+LEFT|10;204|START|5", "--press", "pass:300", "SELECT,8", "--press", "pass:304", "R1,4")
    out, _ = p.communicate(timeout=120)
    assert p.returncode == 0, out
    lines = log.read_text().splitlines()
    assert lines[0] == "jev 1 mode=record backend=pc"
    pads = [l for l in lines if l.startswith("pad ")]
    assert pads == ["pad 100 0x0010", "pad 106 0x0000",                                         # UP for 6 passes
                    "pad 200 0x4080", "pad 204 0x4088", "pad 209 0x4080", "pad 210 0x0000",       # CROSS+LEFT, START over its middle, then off
                    "pad 300 0x0001", "pad 304 0x0801", "pad 308 0x0000"], pads
    assert lines[-1].startswith("end pass=400 errors=0 midpass=0 reason=end_pass ")
    parsed = rf_jev_run().parse_probe_log("\n".join(lines) + "\n")
    assert parsed["pads"][0] == (100, 0x10) and parsed["end"]["midpass"] == 0
    # the Python side turns them into the presses (one chord, one overlapping START, two scripted ones)
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import pressscript
    presses, notes = pressscript.samples_to_presses(parsed["pads"], 400)
    assert [(q["spec"], q["button"], q["hold"]) for q in presses] == [("pass:100", "UP", 6), ("pass:200", "LEFT+CROSS", 10), ("pass:204", "START", 5),
                                                                       ("pass:300", "SELECT", 8), ("pass:304", "R1", 4)]


@needs_game
def test_pc_game_jev_record_without_any_feed_logs_no_pad_change():
    (ROOT / JEV_WORK).mkdir(parents=True, exist_ok=True)
    log = ROOT / JEV_WORK / "jev-rec0.log"
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-rec0.log", "--jev-record", "--jev-end-pass", "150")
    out, _ = p.communicate(timeout=60)
    assert p.returncode == 0, out
    lines = log.read_text().splitlines()
    assert lines[0] == "jev 1 mode=record backend=pc" and not [l for l in lines if l.startswith("pad ")]


def rf_jev_run():
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import jev_run
    return jev_run


@needs_game
@pytest.mark.parametrize("args, why", [(["--jev-step", "5"], "--jev-log FILE is required"), (["--jev-log", f"{JEV_WORK}/x.log", "--jev-step", "0"], "--jev-step is not a count"),
                                       (["--jev-log", "x.log", "--jev-from", "-1"], "is not a count"), (["--jev-log", f"{JEV_WORK}/x.log", "--jev-live", "/dev/null", "/dev/null"], "is not a FIFO"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-live", "/no/such/fifo", "/no/such/fifo"], "cannot open"),
                                       (["--jev-log", "/tmp/x.log"], "--jev-log"), (["--jev-log", "x.log", "--window"], "needs a headless run"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-synth", "10|UP|6"], "--jev-synth needs --jev-record"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-record", "--jev-live", "/dev/null", "/dev/null"], "two modes"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-record", "--jev-synth", "10|UP"], "no HOLD"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-record", "--jev-synth", "10|JUMP|6"], "not a button"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-record", "--jev-synth", "x|UP|6"], "expected PASS|BUTTON"),
                                       (["--jev-log", f"{JEV_WORK}/x.log", "--jev-record", "--jev-synth", "10|UP|0"], "bad HOLD"),
                                       (["--press", "pass:3", "START", "--window"], "need a headless run"),
                                       (["--jev-log"], "unknown or incomplete")])
def test_pc_game_refuses_bad_jev_options(args, why):
    (ROOT / JEV_WORK).mkdir(parents=True, exist_ok=True)
    p = run_game(*args)
    assert p.returncode == 2 and why in p.stderr, (p.returncode, p.stderr)


@needs_game
def test_pc_game_jev_live_pauses_for_the_reply_and_fires_the_press_it_asks_for():
    import os
    import threading
    work = ROOT / JEV_WORK
    work.mkdir(parents=True, exist_ok=True)
    sp, ap = work / "jev-state.fifo", work / "jev-action.fifo"
    for f in (sp, ap):
        f.unlink(missing_ok=True)
        os.mkfifo(f, 0o600)
    sfd, afd = os.open(sp, os.O_RDWR), os.open(ap, os.O_RDWR)
    got = []

    def player():
        buf = b""
        while len(got) < 3:
            buf += os.read(sfd, 4096)
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                got.append(line.decode())
                reply = {1: "A START 6", 2: "A - 4"}.get(len(got), "Q enough for the test")
                os.write(afd, (reply + "\n").encode())
    th = threading.Thread(target=player, daemon=True)
    th.start()
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-live.log", "--jev-from", "10", "--jev-step", "10", "--jev-live", str(sp), str(ap), "--jev-wait", "30")
    out, _ = p.communicate(timeout=60)
    th.join(5)
    for fd in (sfd, afd):
        os.close(fd)
    assert p.returncode == 0, out
    assert [l.split()[1] for l in got] == ["pass=10", "pass=20", "pass=30"] and all(l.startswith("S ") for l in got)
    log = (work / "jev-live.log").read_text().splitlines()
    assert log[0] == "jev 1 mode=live backend=pc" and "act pass=10 buttons=START hold=6" in log and "act pass=20 buttons=- hold=4" in log
    assert log[-1].startswith("end pass=30 errors=0 midpass=0 reason=player_quit:_enough_for_the_test ")
    assert "press 1 pass:10 START down at pass=10" in out                       # the press the reply asked for went down at the same top


@needs_game
@pytest.mark.parametrize("reply, reason", [("A JUMP 6", "bad_reply"), ("A UP 3", "bad_reply"), ("hello", "bad_reply")])
def test_pc_game_jev_live_ends_with_an_error_on_a_reply_that_is_none_of_the_two(reply, reason):
    import os
    import threading
    work = ROOT / JEV_WORK
    work.mkdir(parents=True, exist_ok=True)
    sp, ap = work / "jev-state2.fifo", work / "jev-action2.fifo"
    for f in (sp, ap):
        f.unlink(missing_ok=True)
        os.mkfifo(f, 0o600)
    sfd, afd = os.open(sp, os.O_RDWR), os.open(ap, os.O_RDWR)
    th = threading.Thread(target=lambda: (os.read(sfd, 4096), os.write(afd, (reply + "\n").encode())), daemon=True)
    th.start()
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-bad.log", "--jev-from", "10", "--jev-step", "10", "--jev-live", str(sp), str(ap))
    out, _ = p.communicate(timeout=60)
    for fd in (sfd, afd):
        os.close(fd)
    log = (work / "jev-bad.log").read_text().splitlines()
    assert p.returncode == 1 and any(l.startswith(f"end pass=10 errors=1 midpass=0 reason={reason} ") for l in log), (out, log)
    assert any(l.startswith("error 1 bad reply") for l in log)


@needs_game
def test_pc_game_jev_live_with_no_reply_gives_up_after_the_wait():
    import os
    work = ROOT / JEV_WORK
    work.mkdir(parents=True, exist_ok=True)
    sp, ap = work / "jev-state3.fifo", work / "jev-action3.fifo"
    for f in (sp, ap):
        f.unlink(missing_ok=True)
        os.mkfifo(f, 0o600)
    sfd, afd = os.open(sp, os.O_RDWR), os.open(ap, os.O_RDWR)
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-wait.log", "--jev-from", "10", "--jev-step", "10", "--jev-live", str(sp), str(ap), "--jev-wait", "1")
    out, _ = p.communicate(timeout=60)
    for fd in (sfd, afd):
        os.close(fd)
    log = (work / "jev-wait.log").read_text().splitlines()
    assert p.returncode == 1 and any(l.startswith("end pass=10 errors=1 midpass=0 reason=player:_no_answer_within_the_wait ") for l in log), (out, log)


@needs_game
def test_pc_game_jev_live_gives_up_on_a_state_pipe_that_stays_full():
    """Review r1 finding 2: the state FIFO write was blocking, so a player that never read it hung the program (and --jev-wait bounded only
    the reply read). Now the write is nonblocking and waits with poll(POLLOUT) up to --jev-wait, then ends with an error record."""
    import os
    import time
    work = ROOT / JEV_WORK
    work.mkdir(parents=True, exist_ok=True)
    sp, ap = work / "jev-state4.fifo", work / "jev-action4.fifo"
    for f in (sp, ap):
        f.unlink(missing_ok=True)
        os.mkfifo(f, 0o600)
    sfd, afd = os.open(sp, os.O_RDWR), os.open(ap, os.O_RDWR | os.O_NONBLOCK)
    os.write(afd, b"A - 4\n" * 10000)                       # more valid replies than the 64 KiB state pipe holds lines
    log_path = work / "jev-full.log"
    log_path.unlink(missing_ok=True)
    t0 = time.monotonic()
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-full.log", "--jev-from", "1", "--jev-step", "1", "--jev-end-pass", "20000", "--jev-live", str(sp), str(ap),
                 "--jev-wait", "1")
    out, _ = p.communicate(timeout=60)
    for fd in (sfd, afd):
        os.close(fd)
    log = log_path.read_text().splitlines()
    assert p.returncode == 1, (p.returncode, out, log[-3:])
    assert time.monotonic() - t0 < 40
    assert any(l.startswith("end pass=") and "errors=1 midpass=0 reason=player:_the_state_pipe_stayed_full_within_the_wait " in l for l in log), log[-3:]
    assert any(l.startswith("error 1 player: the state pipe stayed full within the wait") for l in log)
    assert 100 < sum(1 for l in log if l.startswith("S ")) < 2000                                    # it ran until the pipe was full, not to the end pass


@needs_game
def test_pc_game_writes_the_jev_end_line_when_it_is_aborted_as_a_closure_stub_aborts():
    import signal
    import time
    (ROOT / JEV_WORK).mkdir(parents=True, exist_ok=True)
    log = ROOT / JEV_WORK / "jev-abort.log"
    log.unlink(missing_ok=True)
    p = jev_game("--jev-log", f"{JEV_WORK}/jev-abort.log", "--jev-from", "1", "--jev-step", "10")
    end = time.monotonic() + 30
    while time.monotonic() < end and (not log.is_file() or log.read_text().count("\nS ") < 3):
        time.sleep(0.05)
    p.send_signal(signal.SIGABRT)
    out, _ = p.communicate(timeout=30)
    last = log.read_text().splitlines()[-1]
    assert p.returncode == -signal.SIGABRT and last.startswith("end pass=") and " errors=0 midpass=0 reason=abort stage=" in last, (out, last)


def test_make_pc_game_hands_frames_on():
    mk = (ROOT / "Makefile").read_text()
    rule = mk[mk.index("\npc-game:"):mk.index("\npc-ramhash:")]
    assert "--frames $(FRAMES)" in rule and "--press $(PRESS)" in rule and "--trace-state" in rule


def test_the_trace_is_off_without_its_variable_and_the_probe_names_what_it_traces():
    assert 'os.getenv("MML_FRAME_TRACE")' in PROBE
    for sym in rf.TRACE_SYMBOLS:
        assert f'"{sym}"' in PROBE or f"{sym}" in PROBE, sym
    assert "TRACE_PATH" in PROBE and "trace_flush" in PROBE
    # the trace symbols are asked of the ELF only when a trace is wanted, never in `make pc-frame`'s own run
    assert "TRACE_SYMBOLS" in (ROOT / "tools" / "pc" / "redux_frame.py").read_text()


def test_redux_frametrace_cli_refuses_a_bad_moment_and_an_outside_output(tmp_path, capsys):
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    import redux_frametrace as rt
    assert rt.main(["--until", "cd:0+1"]) == 2 and "is not pass:P or cd:N+K" in capsys.readouterr().err
    assert rt.main(["--until", "cd:12+30", "--out", str(tmp_path / "x")]) == 2 and "setup error" in capsys.readouterr().err
    assert not (tmp_path / "x").exists()


# --- an acknowledged `alt`: the other buffer phase of a scene that changes every pass (m7-bufphase r2) -----------------------

def test_an_alt_entry_counts_the_pixels_against_the_other_moments_picture():
    d = fr.Diff(76800, (0, 0, 319, 239), 255)                  # the same moment: the whole picture differs
    d_alt = fr.Diff(6195, (3, 4, 300, 200), 90)
    ack = fr.Ack("timing", [], "other phase", 6195, ("buf", "db", "sy"), "b")
    st, lines = fr.judge("a", "cd:12+954", d, PHASE, {"a": ack}, d_alt=d_alt)
    assert st == "ack" and lines == [
        "ACK     a against b (cd:12+954): 6195 px differ, bbox 3,4-300,200, max channel difference 90 (same moment: 76800 px differ); state: "
        + "; ".join(PHASE) + " [timing: other phase]"]
    # the pinned count is the alternate's: another count is a difference, the same-moment count does not matter
    st, lines = fr.judge("a", "cd:12+954", d, PHASE, {"a": ack}, d_alt=fr.Diff(6196, (3, 4, 300, 200), 90))
    assert st == "unexpected" and "listed 6195 px, now 6196" in lines[0]
    st, lines = fr.judge("a", "cd:12+954", d, PHASE, {"a": ack}, d_alt=None)
    assert st == "unexpected" and "listed 6195 px, now 0" in lines[0]
    # the same-moment state check stays: a stage difference is not the same moment, whatever the alternate says
    st, lines = fr.judge("a", "cd:12+954", d, PHASE + ["stage PC 1 Redux 0"], {"a": ack}, d_alt=d_alt)
    assert st == "unexpected" and "not the same moment: stage PC 1 Redux 0" in lines[0]
    # the same moment now matching exactly: the usual note, the entry can go
    st, lines = fr.judge("a", "cd:12+954", None, [], {"a": ack}, d_alt=d_alt)
    assert st == "match" and "but now matches" in lines[1]


def test_the_alt_of_an_acknowledgement_is_checked(tmp_path):
    ok = "moments: {a: {class: timing, note: x, px: 1, state: [buf], alt: b}}\n"
    assert fr.load_acknowledged(ack_file(tmp_path, ok), KNOWN)["a"].alt == "b"
    assert fr.load_acknowledged(ack_file(tmp_path, "moments: {a: {class: timing, note: x, px: 1}}\n"), KNOWN)["a"].alt is None
    for body, why in (("moments: {a: {class: gpu, items: [R9], note: x, px: 1, alt: b}}\n", "class timing with a `state` list only"),
                      ("moments: {a: {class: timing, note: x, px: 1, alt: b}}\n", "class timing with a `state` list only"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: [buf], alt: a}}\n", "must name another moment"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: [buf], alt: zz}}\n", "must name another moment"),
                      ("moments: {a: {class: timing, note: x, px: 1, state: [buf], alt: 3}}\n", "must name another moment")):
        with pytest.raises(fr.SetupError, match=why):
            fr.load_acknowledged(ack_file(tmp_path, body), KNOWN)


def alt_world(tmp_path, monkeypatch):
    """Redux's `a` is picture 1 and `b` picture 2 (a scene that alternates), the Redux display buffer of `a` is 1, the PC's 0; the PC's `a`
    is Redux's `b` with one pixel changed (the 3-pass offset's residue)."""
    ack_file(tmp_path, "moments:\n  a: {class: timing, note: other phase, px: 1, state: [buf], alt: b}\n")
    near_b = bytearray(picture(2))
    near_b[0] ^= 0x10
    w = PcWorld(tmp_path, monkeypatch, rgb_pc={"a": bytes(near_b), "b": picture(2)}, rgb_redux={"a": picture(1), "b": picture(2)})
    w.ref_doc["moments"][0]["buf"] = 1
    w.write_ref()
    return w


def test_an_alt_moment_passes_on_the_pinned_residue_against_the_other_picture(tmp_path, monkeypatch, capsys):
    w = alt_world(tmp_path, monkeypatch)
    rc, out, err = w.main(capsys)
    assert rc == 0, out
    assert out.splitlines()[0].startswith("ACK     a against b (cd:7+3): 1 px differ, bbox 0,0-0,0, max channel difference 16 (same moment: ")
    assert "state: buf PC 0 Redux 1 [timing: other phase]" in out.splitlines()[0]
    assert "1 acknowledged" in out.strip().splitlines()[-1] and "0 unexpected" in out.strip().splitlines()[-1]


@pytest.mark.parametrize("what", ["solid", "unrelated", "same-moment-picture"])
def test_a_solid_or_unrelated_frame_fails_an_alt_moment(tmp_path, monkeypatch, capsys, what):
    """The failure the review reproduced: a completely wrong picture must not be acknowledged by an entry that compares against the other phase."""
    w = alt_world(tmp_path, monkeypatch)
    w.rgb_pc["a"] = {"solid": b"\x80" * (W * H * 3), "unrelated": picture(77)[::-1], "same-moment-picture": picture(1)}[what]
    rc, out, err = w.main(capsys)
    assert rc == 1, out
    assert out.splitlines()[0].startswith("DIFF    a against b (cd:7+3): ") and "the count changed: listed 1 px" in out.splitlines()[0]


def test_an_alt_moment_needs_the_other_moments_reference_picture_even_when_it_is_not_selected(tmp_path, monkeypatch, capsys):
    w = alt_world(tmp_path, monkeypatch)
    w.reached = {"a"}
    rc, out, err = w.main(capsys, "--only", "a")
    assert rc == 0, out
    assert out.splitlines()[0].startswith("ACK     a against b")
    assert [Path(c[2][c[2].index("--dump-at") + 2]).name for c in w.calls] == ["a.png"]        # only `a` is dumped on the PC


@needs_game
def test_jev_play_records_on_the_pc_and_two_replays_and_a_compare_agree(tmp_path):
    """m7-jevtools item 2, end to end with the real program: `record --backend pc --synth` writes the script from the `pad` lines, its own
    --check-replay replays it twice (state lines and end-picture SHA-1 equal), and `replay --compare` of the recorded log says MATCH."""
    import subprocess
    out = ROOT / "build" / "pc" / "jev" / "test-pc-recorder"
    out.mkdir(parents=True, exist_ok=True)
    py = [str(ROOT / ".venv" / "bin" / "python"), str(ROOT / "tools" / "pc" / "jev_play.py")]
    rec = subprocess.run([*py, "record", "--backend", "pc", "--end-pass", "300", "--from-pass", "1", "--step", "30",
                          "--synth", "100|UP|6;200|CROSS+LEFT|10;204|START|5", "--out", str(out)],
                         cwd=ROOT, capture_output=True, text=True, timeout=300)
    assert rec.returncode == 0, rec.stdout + rec.stderr
    assert "recorded 6 pad changes -> 3 presses, end pass 300" in rec.stdout, rec.stdout
    assert "replay 1/2" in rec.stdout and "replay 2/2" in rec.stdout and "MISMATCH" not in rec.stdout and "DIFFER" not in rec.stdout, rec.stdout
    script = (out / "script.txt").read_text()
    assert [l for l in script.splitlines() if not l.startswith("#")] == ["pass:100 UP,6", "pass:200 LEFT+CROSS,10", "pass:204 START,5"]
    sha = []
    for n in (1, 2):
        rep = subprocess.run([*py, "replay", str(out / "script.txt"), "--backend", "pc", "--compare", str(out / "probe.log"), "--out", str(out / f"rep{n}")],
                             cwd=ROOT, capture_output=True, text=True, timeout=300)
        assert rep.returncode == 0 and "compare with" in rep.stdout and rep.stdout.rstrip().endswith("MATCH"), rep.stdout + rep.stderr
        sha.append(rep.stdout.split("end picture sha1 ")[1].split()[0])
    assert sha[0] == sha[1] and len(sha[0]) == 40


# --- card moments (m7-cardframe1): the `cards:` section, tools/pc/frame_card.py's cache, the per-card runs --------------------------

import frame_card  # noqa: E402
import hashlib  # noqa: E402

CARDS_YAML = """moments:
  - {name: plain, spec: "cd:7+3", what: x}
  - {name: boss, spec: "cd:11+422", card: boss-card, what: x}
  - {name: fly, spec: "cd:15+3537", card: fly-card, what: x}
  - {name: fly2, spec: "cd:15+3587", card: fly-card, what: x}
press:
  - {spec: "cd:9+400", button: START}
continue: &continue
  - {spec: "cd:9+400", button: START}
  - {spec: "cd:9+700", button: DOWN}
cards:
  boss-card: {what: a forged card, press_file: config/a.press, save_at: "pass:80", stage: 0, entry: 3, pos: "-479,-385,-1759,2177",
              cd_timing: "off", press: *continue}
  fly-card: {what: a route card, press_file: config/b.press, save_at: "pass:150", press: *continue}
"""


@pytest.fixture
def card_root(tmp_path, monkeypatch):
    """A repository root with two press files, a program and a build/ the tools may write under; game_run.run mocked as pc_game's card
    generator (it writes the card it was asked for and a save line; `calls` records each run, `fail` makes it save nothing)."""
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "a.press").write_text("cd:9+400 START\n")
    (tmp_path / "config" / "b.press").write_text("pass:100 CROSS\n")
    (tmp_path / "build" / "pc").mkdir(parents=True)
    (tmp_path / "build" / "pc" / "pc_game").write_bytes(b"program 1")
    (tmp_path / "moments.yaml").write_text(CARDS_YAML)
    monkeypatch.setattr(rf, "ROOT", tmp_path)
    monkeypatch.setattr(rf, "BUILD", tmp_path / "build")
    monkeypatch.setattr(redux_otmap, "BUILD", tmp_path / "build")
    monkeypatch.setattr(game_run, "disc_args", lambda cue, extra: ["--cue", "x.cue"])
    state = type("S", (), {"calls": [], "fail": False, "content": b"card"})()

    def fake_run(program, timeout, log, extra):
        state.calls.append(list(extra))
        name = extra[extra.index("--save-card") + 1]
        moment = extra[extra.index("--save-at") + 1]
        if state.fail:
            Path(log).write_text("pc_game: frame 1\n")
            return True, "pc-game: exited with status 0"
        (tmp_path / "build" / "pc" / "cards" / name).write_bytes(state.content + extra[extra.index("--press-file") + 1].encode())
        (tmp_path / "build" / "pc" / "cards" / (name + ".lock")).write_text("")
        Path(log).write_text(f"pc_game: saved BASLUS-00603-DASH00 on card 1 at pass={moment[5:]} cd=14 since=598 vblank=1 stage=0 "
                             f"window=0x00000013: result 0\n")
        return True, "pc-game: exited with status 0"

    monkeypatch.setattr(game_run, "run", fake_run)
    state.root = tmp_path
    state.program = tmp_path / "build" / "pc" / "pc_game"
    state.cards = rf.load_cards(tmp_path / "moments.yaml", rf.load_moments(tmp_path / "moments.yaml"))
    return state


def test_cards_load_with_their_presses_and_group_the_moments(card_root):
    moments = rf.load_moments(card_root.root / "moments.yaml")
    assert moments[1] == {"name": "boss", "spec": "cd:11+422", "what": "x", "card": "boss-card"} and "card" not in moments[0]
    boss = card_root.cards["boss-card"]
    assert (boss["save_at"], boss["stage"], boss["entry"], boss["pos"], boss["cd_timing"]) == ("pass:80", 0, 3, "-479,-385,-1759,2177", "off")
    assert [p["button"] for p in boss["press"]] == ["START", "DOWN"] and boss["press"][0]["hold"] == rf.DEFAULT_HOLD
    assert card_root.cards["fly-card"]["stage"] is None and card_root.cards["fly-card"]["cd_timing"] is None
    assert [(c, [m["name"] for m in ms]) for c, ms in rf.card_groups(moments)] == [
        (None, ["plain"]), ("boss-card", ["boss"]), ("fly-card", ["fly", "fly2"])]
    assert rf.load_presses(card_root.root / "moments.yaml") == [{"spec": "cd:9+400", "button": "START", "hold": rf.DEFAULT_HOLD}]


def test_the_same_spec_may_stand_once_per_card(tmp_path):
    p = tmp_path / "m.yaml"
    p.write_text('moments:\n  - {name: a, spec: "cd:7+3", what: x}\n  - {name: b, spec: "cd:7+3", card: c, what: x}\n')
    assert [m["name"] for m in rf.load_moments(p)] == ["a", "b"]
    p.write_text('moments:\n  - {name: a, spec: "cd:7+3", card: c, what: x}\n  - {name: b, spec: "cd:7+3", card: c, what: x}\n')
    with pytest.raises(rf.SetupError, match="listed twice"):
        rf.load_moments(p)


@pytest.mark.parametrize("edit, why", [
    (("config/b.press", "config/missing.press"), "the press file config/missing.press does not exist"),
    (("config/b.press", "/etc/passwd"), "is not a path relative to the repository"),
    (("save_at: \"pass:150\"", "save_at: \"cd:9+1\""), "is not pass:P"),
    (("stage: 0", "stage: 31"), "stage 31 is not 0..30"),
    (("entry: 3", "entry: -1"), "entry -1 is not 0..127"),
    (("-479,-385,-1759,2177", "-479,-385,-1759"), "is not \"X,Y,Z,ANG\""),
    (("-479,-385,-1759,2177", "-479,-385,-1759,40000"), "is not \"X,Y,Z,ANG\""),
    (("cd_timing: \"off\"", "cd_timing: \"fast\""), "cd_timing 'fast' is not off or cpu"),
    (("press: *continue}\n  fly-card", "}\n  fly-card"), "needs what, press_file, save_at and press"),
    (("cd_timing: \"off\"", "colour: red"), "needs what, press_file, save_at and press"),
    (("card: fly-card, what: x}\n  - {name: fly2", "card: nope, what: x}\n  - {name: fly2"), "the card(s) .* are used by no moment|no `cards:` entry"),
])
def test_a_malformed_card_is_a_setup_error(card_root, edit, why):
    p = card_root.root / "moments.yaml"
    p.write_text(CARDS_YAML.replace(*edit))
    with pytest.raises(rf.SetupError, match=why):
        rf.load_cards(p, rf.load_moments(p))


def test_the_committed_ending_continuation_fits_and_preserves_its_short_hold():
    root = Path(__file__).resolve().parents[1]
    script = root / "config/pc_play_seg_lake_earned_mb_maingate_through.press"
    presses = rf.load_run_presses(script, "ending")
    assert len(presses) == 16777
    assert {"spec": "pass:5400", "button": "CROSS", "hold": 2} in presses
    assert len(rf.press_env(presses)) > 128 * 1024


def test_a_card_may_park_the_support_car(card_root):
    """`car: "STAGE,AREA"` reaches pc_game as --save-car and is part of the card's key; a card without it passes no such option."""
    p = card_root.root / "car.yaml"
    p.write_text(CARDS_YAML.replace("entry: 3", 'entry: 3, car: "3,1"'))
    boss = rf.load_cards(p, rf.load_moments(p))["boss-card"]
    args = frame_card.generator_args(boss)
    assert args[args.index("--save-car") + 1] == "3,1" and "--save-car" not in frame_card.generator_args(card_root.cards["boss-card"])
    keys = {frame_card.card_key(spec, card_root.program, card_root.root)[0]
            for spec in (boss, dict(boss, car="3,2"), card_root.cards["boss-card"])}
    assert len(keys) == 3
    for bad in ('"31,1"', '"3"', '"3,1,2"', '"-3,1"', '"3,100"', "31", '"3,1\\n"'):
        p.write_text(CARDS_YAML.replace("entry: 3", f"entry: 3, car: {bad}"))
        with pytest.raises(rf.SetupError, match="is not .STAGE,AREA."):
            rf.load_cards(p, rf.load_moments(p))


def test_a_run_press_file_follows_the_card_presses(card_root, monkeypatch):
    """m7-cardframe2: a card's run_press_file (a committed press script) is appended to its `press:` list, past the 32-entry bound."""
    route = "".join(f"cd:11+{400 + 6 * i} UP\n" for i in range(40)) + "cd:11+1770 L1+CROSS,4  # the last press\n"
    (card_root.root / "config" / "walk.press").write_text("# a walk\n" + route)
    p = card_root.root / "walk.yaml"
    p.write_text(CARDS_YAML.replace("press: *continue}\n", "press: *continue, run_press_file: config/walk.press}\n"))
    fly = rf.load_cards(p, rf.load_moments(p))["fly-card"]
    assert fly["run_press_file"] == "config/walk.press" and len(fly["press"]) == 2 + 41
    with monkeypatch.context() as m:
        m.setattr(rf.pressscript, "MAX_PRESSES", 42)
        with pytest.raises(rf.SetupError, match="more than 42 presses"):
            rf.load_cards(p)
    assert [x["button"] for x in fly["press"][:3]] == ["START", "DOWN", "UP"]
    assert fly["press"][-1] == {"spec": "cd:11+1770", "button": "L1+CROSS", "hold": 4}
    assert rf.load_cards(card_root.root / "moments.yaml")["fly-card"]["run_press_file"] is None


@pytest.mark.parametrize("script, why", [
    (None, "the press file config/walk.press does not exist"),
    ("cd:11+400 UP,0\n", "run_press_file config/walk.press: line 1: the hold must be"),
    ("cd:11+400 JUMP\n", "run_press_file config/walk.press: line 1: not a pad button"),
])
def test_a_bad_run_press_file_is_a_setup_error(card_root, script, why):
    if script is not None:
        (card_root.root / "config" / "walk.press").write_text(script)
    p = card_root.root / "moments.yaml"
    p.write_text(CARDS_YAML.replace("press: *continue}\n", "press: *continue, run_press_file: config/walk.press}\n"))
    with pytest.raises(rf.SetupError, match=why):
        rf.load_cards(p, rf.load_moments(p))


@pytest.mark.parametrize("asked,limit", [(None, 1800.0), (5.0, 1800.0), (4000.0, 4000.0)])
def test_a_release_card_has_the_time_of_a_whole_replay(card_root, monkeypatch, asked, limit):
    """m7-turnjoin: two farm runs of 2026-12-25 cut the replay of card-attack (87,281 frames) off at a plain card's 300 s."""
    seen = []
    monkeypatch.setattr(frame_card, "ensure_release", lambda source, program, cue, root, timeout, save_at=None: seen.append((source, timeout)))
    frame_card.ensure("junk-shop", {"release_card": "card-attack"}, card_root.program, root=card_root.root, **({} if asked is None else {"timeout": asked}))
    assert seen == [("card-attack", limit)]


def test_a_card_is_made_once_then_reused_from_the_cache(card_root):
    path, sha, made = frame_card.ensure("boss-card", card_root.cards["boss-card"], card_root.program, root=card_root.root)
    assert made and path == card_root.root / "build/pc/frame/cards/boss-card.mcd" and len(card_root.calls) == 1
    extra = card_root.calls[0]
    assert extra[extra.index("--press-file") + 1] == str(card_root.root / "config/a.press")
    assert extra[extra.index("--save-at"):extra.index("--save-at") + 5] == ["--save-at", "pass:80", "0", "--frames", "140"]
    for opt, val in (("--save-stage", "0"), ("--save-entry", "3"), ("--save-pos", "-479,-385,-1759,2177"), ("--cd-timing", "off")):
        assert extra[extra.index(opt) + 1] == val
    assert "--card1" not in extra and "--no-audio" in extra
    assert sha == hashlib.sha256(path.read_bytes()).hexdigest()
    assert json.loads((path.with_suffix(".json")).read_text())["sha256"] == sha
    assert list((card_root.root / "build/pc/cards").iterdir()) == []          # the generator's own file and lock are gone
    again = frame_card.ensure("boss-card", card_root.cards["boss-card"], card_root.program, root=card_root.root)
    assert again == (path, sha, False) and len(card_root.calls) == 1             # a cache hit runs nothing


@pytest.mark.parametrize("change", ["program", "press", "entry", "bytes"])
def test_a_stale_card_is_made_again(card_root, change):
    spec = dict(card_root.cards["fly-card"])
    path, sha, _ = frame_card.ensure("fly-card", spec, card_root.program, root=card_root.root)
    if change == "program":
        card_root.program.write_bytes(b"program 2")
    elif change == "press":
        (card_root.root / "config/b.press").write_text("pass:101 CROSS\n")
    elif change == "entry":
        spec["save_at"] = "pass:151"
    else:
        path.write_bytes(b"tampered")                       # the cache's bytes are not the ones recorded
    card_root.content = b"other"
    path2, sha2, made = frame_card.ensure("fly-card", spec, card_root.program, root=card_root.root)
    assert made and path2 == path and sha2 != sha and len(card_root.calls) == 2


def test_a_missing_press_file_or_a_failed_generator_is_a_clear_error(card_root):
    spec = dict(card_root.cards["fly-card"], press_file="config/gone.press")
    with pytest.raises(rf.SetupError, match="card press file config/gone.press not found"):
        frame_card.ensure("fly-card", spec, card_root.program, root=card_root.root)
    assert card_root.calls == []
    card_root.fail = True
    with pytest.raises(frame_card.CardError, match="the generator gave no card .*saves \\[\\], wanted one at pass 150"):
        frame_card.ensure("fly-card", card_root.cards["fly-card"], card_root.program, root=card_root.root)
    assert not (card_root.root / "build/pc/frame/cards/fly-card.json").exists()


def test_frame_card_cli_makes_and_reports(card_root, capsys, monkeypatch):
    monkeypatch.setattr(frame_card, "ROOT", card_root.root)
    monkeypatch.setattr(frame_card, "CACHE", "build/pc/frame/cards")
    assert frame_card.main(["--moments", str(card_root.root / "moments.yaml")]) == 0
    out = capsys.readouterr().out.splitlines()
    assert [line.split()[1:3] for line in out] == [["boss-card", "made"], ["fly-card", "made"]]
    assert frame_card.main(["--moments", str(card_root.root / "moments.yaml"), "fly-card"]) == 0
    assert capsys.readouterr().out.split()[1:3] == ["fly-card", "cached"]
    assert frame_card.main(["--moments", str(card_root.root / "moments.yaml"), "nope"]) == 2


def test_release_card_replays_parents_once_and_refreshes_after_input_changes(card_root, monkeypatch):
    import release_check

    root = card_root.root
    manifest = root / release_check.CONFIG
    manifest.write_text("""version: 1
milestones:
  - id: first
    evidence: first save
    frames: 90
    press_file: config/a.press
    card: {generate: true, at: 80, files: 1}
  - id: second
    start: first
    evidence: second save
    frames: 160
    press_file: config/b.press
    card: {generate: true, at: 150, files: 1, chain: copy}
""")
    moments = root / "moments.yaml"
    moments.write_text(CARDS_YAML.replace('press_file: config/b.press, save_at: "pass:150"', "release_card: second"))
    spec = rf.load_cards(moments, rf.load_moments(moments))["fly-card"]
    assert spec["release_card"] == "second"
    calls = []

    def replay(entry, options, work, cards, guard):
        name = entry["id"]
        calls.append(name)
        assert options.cd_timing == "cpu"
        parent = cards[entry["start"]].read_bytes() if "start" in entry else b""
        cards[name].write_bytes(parent + entry["_presses"][0]["spec"].encode())
        (work / f"{name}.log").write_text("saved\n")
        return {"pass": True}

    monkeypatch.setattr(release_check, "run_one", replay)
    path, sha, made = frame_card.ensure("fly-card", spec, card_root.program, root=root)
    assert made and calls == ["first", "second"]
    assert path.read_bytes() == b"cd:9+400pass:100"
    assert frame_card.ensure("another-name", spec, card_root.program, root=root) == (path, sha, False)
    assert calls == ["first", "second"]
    (root / "config/a.press").write_text("cd:9+401 START\n")
    new_path, new_sha, made = frame_card.ensure("fly-card", spec, card_root.program, root=root)
    assert made and new_sha != sha and new_path.read_bytes() == b"cd:9+401pass:100"
    assert calls == ["first", "second", "first", "second"]
    assert list((root / game_run.CARD_DIR).iterdir()) == []

    manifest.write_text(manifest.read_text().replace("at: 80", "at: 80, chapter: 4"))
    with pytest.raises(rf.SetupError, match="first: expected an unmodified cpu save"):
        frame_card.ensure("fly-card", spec, card_root.program, root=root)
    moments.write_text(moments.read_text().replace("release_card: second", 'release_card: second, save_at: "pass:150"'))
    with pytest.raises(rf.SetupError, match="save_at requires an unsaved release route"):
        frame_card.ensure("fly-card", rf.load_cards(moments)["fly-card"], card_root.program, root=root)

    manifest.write_text(manifest.read_text().replace(", chapter: 4", "").replace(
        "    card: {generate: true, at: 150, files: 1, chain: copy}\n",
        "    checks: [{pass: 140, facts: {stage: 0}, evidence: confirmed stage on replay}]\n"))
    frame_only = rf.load_cards(moments)["fly-card"]
    chain = frame_card.release_chain(frame_only["release_card"], root, frame_only["save_at"])
    assert chain[-1]["card"] == {"generate": True, "at": 150, "files": 1, "chain": "copy"}
    assert frame_card.ensure("fly-card", frame_only, card_root.program, root=root)[0].read_bytes() == new_path.read_bytes()
    assert "at: 150" not in manifest.read_text()
    with pytest.raises(rf.SetupError, match="checkpoints must precede"):
        frame_card.release_chain("second", root, "pass:140")


def test_build_json_records_cards_and_moment_cards():
    moments = [{"name": "a", "spec": "cd:7+3", "what": "x"}, {"name": "b", "spec": "cd:11+4", "what": "y", "card": "c"}]
    rec = {"pass": 5, "cd": 7, "since": 3, "frame": 1, "stage": 1, "window": 0x14, "buf": 0, "counter": 4, "db": 0x800c0c48, "off": 0,
           "sx": 0, "sy": 0, "mode": 1, "w": W, "h": H, "bpp": 16}
    ev = [{"k": 1, "what": "down", "pass": 3, "cd": 9, "since": 400}]
    doc = rf.build_json(moments, [rec, rec], [picture(1), picture(2)], "abc", "sha", 2, [], [],
                        cards={"c": {"sha256": "f" * 64, "presses": [{"spec": "cd:9+400", "button": "START", "hold": 6}], "press_events": ev}})
    assert "card" not in doc["moments"][0] and doc["moments"][1]["card"] == "c"
    assert doc["cards"] == {"c": {"sha256": "f" * 64, "presses": [{"spec": "cd:9+400", "button": "START", "hold": 6}], "press_events": ev}}
    assert "cards" not in rf.build_json(moments[:1], [rec], [picture(1)], "abc", "sha", 2)


class CardFake(Fake):
    """Fake that also records what the run had in slot 1 and the LIVE window rule."""

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        slot = Path(cwd) / "mc1.mcd"
        self.slots = getattr(self, "slots", []) + [(slot.read_bytes() if slot.exists() else None, env.get("MML_SMOKE_LIVE_ANY_WINDOW"))]
        return super().__call__(cmd, cwd, env, timeout, log, **kw)


def card_world(world, tmp_path, monkeypatch, sha="ab" * 32):
    """world's moments plus a card group with the same two specs (a spec may stand once per card); frame_card.ensure mocked."""
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / "config" / "c.press").write_text("cd:9+400 START\n")
    monkeypatch.setattr(rf, "ROOT", tmp_path)
    mfile = tmp_path / "cards.yaml"
    mfile.write_text('moments:\n  - {name: a, spec: "pass:100", what: x}\n  - {name: b, spec: "cd:7+5", what: y}\n'
                     '  - {name: ca, spec: "pass:100", card: c, what: x}\n  - {name: cb, spec: "cd:7+5", card: c, what: y}\n'
                     'cards:\n  c: {what: a card, press_file: config/c.press, save_at: "pass:80", press: []}\n')
    card = world["build"] / "pc" / "frame" / "cards" / "c.mcd"
    card.parent.mkdir(parents=True, exist_ok=True)
    card.write_bytes(b"CARD")
    made = []
    monkeypatch.setattr(frame_card, "ensure", lambda name, spec, program, cue=None, **k: made.append(name) or (card, sha, False))
    world = dict(world)
    world["args"] = ["--moments", str(mfile), *world["args"][2:]]
    return world, made


def test_redux_frame_runs_each_card_group_from_its_card(world, capsys, tmp_path, monkeypatch):
    world, made = card_world(world, tmp_path, monkeypatch)
    fake = CardFake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0, (out, err)
    assert made == ["c"] and len(fake.calls) == 4
    assert fake.slots == [(None, None), (None, None), (b"CARD", "1"), (b"CARD", "1")]     # the plain runs: no card, the stage-bound LIVE
    d = world["build"] / "pc" / "frame"
    doc = json.loads((d / "redux.json").read_text())
    assert [(m["name"], m.get("card")) for m in doc["moments"]] == [("a", None), ("b", None), ("ca", "c"), ("cb", "c")]
    assert doc["cards"] == {"c": {"sha256": "ab" * 32, "presses": [], "press_events": []}}
    assert (d / "run-c-1.log").exists() and (d / "run-c-2.log").exists() and (d / "run1.log").exists()
    assert "== card c: cached " in out and "== run 1 (card c): all moments taken" in out
    mfile = world["args"][1]
    assert rf.main(["--moments", mfile, "--current", "--out", str(d)]) == 0
    monkeypatch.setattr(frame_card, "ensure", lambda name, spec, program, cue=None, **k: (d / "cards" / "c.mcd", "cd" * 32, True))
    assert rf.main(["--moments", mfile, "--current", "--out", str(d)]) == 1
    assert "card c: the reference was taken with " + "ab" * 32 + ", the PC makes " + "cd" * 32 in capsys.readouterr().out


def test_frame_run_runs_a_card_group_with_its_card_and_checks_its_bytes(pcw, capsys, tmp_path, monkeypatch):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "c.press").write_text("cd:9+400 START\n")
    monkeypatch.setattr(rf, "ROOT", tmp_path)
    text = pcw.mfile.read_text().replace('what: x}\n', 'card: c, what: x}\n', 1)        # moment a is a card moment, b is not
    pcw.mfile.write_text(text + 'cards:\n  c: {what: a card, press_file: config/c.press, save_at: "pass:80", press: []}\n')
    card = pcw.build / "pc" / "frame" / "cards" / "c.mcd"
    card.parent.mkdir(parents=True)
    card.write_bytes(b"CARD")
    monkeypatch.setattr(frame_card, "ensure", lambda name, spec, program, cue=None, **k: (card, "ab" * 32, True))
    pcw.ref_doc["moments"][0]["card"] = "c"
    pcw.ref_doc["cards"] = {"c": {"sha256": "ab" * 32, "presses": [], "press_events": []}}
    pcw.write_ref()
    rc, out, err = pcw.main(capsys)
    assert rc == 0, (out, err)
    assert len(pcw.calls) == 2
    plain, carded = (pcw.calls[0][2], pcw.calls[1][2]) if "cd:7+6" in pcw.calls[0][2] else (pcw.calls[1][2], pcw.calls[0][2])
    assert carded[carded.index("--card1") + 1] == str(card) and "--card1-scratch" in carded and "cd:7+6" not in carded
    assert "c.mcd" not in " ".join(plain) and "cd:7+3" not in plain
    assert (pcw.out / "pc_game-c.log").exists() and (pcw.out / "pc_game.log").exists()
    assert "card    c: made abababababababab" in out
    assert out.strip().splitlines()[-1].startswith("pc-frame: 2 moments, 2 match, 0 acknowledged, 0 unexpected, 0 pending")
    pcw.ref_doc["cards"]["c"]["sha256"] = "cd" * 32                     # the reference was taken with other card bytes
    pcw.write_ref()
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "was taken with card c 'cdcd" in err and "make pc-frame REDUX=1" in err
    del pcw.ref_doc["moments"][0]["card"]                               # a reference from before the card
    pcw.write_ref()
    rc, out, err = pcw.main(capsys)
    assert rc == 2 and "moment a was taken with card None" in err
