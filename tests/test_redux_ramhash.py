"""tools/pc/redux_ramhash.py, redux/ramhash_probe.lua and redux/ramhash_fnv.lua without Redux: the page hash (the Lua implementation
run under libluajit against the Python reference), the probe's log format and its validation, the run-to-run comparison, the EXE image
classification, the result file's schema, the rule that outputs stay under build/, the runner with Redux mocked (smoke.run_group), and
static checks of the probe. Synthetic data only: no game bytes."""
import ctypes.util
import json
import os
import random
import re
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tools"))
import psxexe  # noqa: E402
import redux_otmap  # noqa: E402
import redux_ramhash as rr  # noqa: E402
import smoke  # noqa: E402

TITLE = 0x14
LEFTOVER = 0x80010160       # a LOGO.EXE leftover in the window word (what the real run shows before the title chunk is in)


def pages(seed):
    """512 distinct-looking 8-hex-digit hashes, a function of the seed."""
    return [f"{(i * 2654435761 + seed * 40503) & 0xFFFFFFFF:08x}" for i in range(rr.PAGES)]


def cp_line(n, kind, frame, state, window, stage, pg):
    return f"cp n={n} kind={kind} frame={frame} state={state} window=0x{window:08x} stage={stage} pages={','.join(pg)}\n"


def synth(seed=1, errors=0, end=True, extra=""):
    """A complete log in the default selection: main, 3 requests with the window not loaded, the title-loaded one, one margin."""
    out = "ramhash 1\nhash fnv1a32-words page=4096 pages=512\n"
    out += cp_line(0, "main", 1366, "LOGO", LEFTOVER, 0, pages(seed))
    for n, frame in ((1, 1549), (2, 1605), (3, 1783)):
        out += cp_line(n, "cd_finish", frame, "LOGO", LEFTOVER, 0, pages(seed + n))
    out += cp_line(4, "cd_finish", 1869, "MENU", TITLE, 1, pages(seed + 4))
    out += cp_line(5, "cd_finish", 1891, "MENU", TITLE, 1, pages(seed + 5))
    out += extra
    if end:
        out += f"end errors={errors} checkpoints=6\n"
    return out


def synth_lines(seed=1, end=True, cps=6, extra=""):
    """The line mode's log for the same six checkpoints: 512 groups of 512 hex digits (64 line hashes of 8) per checkpoint."""
    out = "lines 1\nhash fnv1a32-words line=64 lines=64 pages=512\n"
    for n in range(cps):
        groups = [f"{(((p * 64 + l) * 2246822519 + (seed + n) * 40503) & 0xFFFFFFFF):08x}" for p in range(rr.PAGES) for l in range(64)]
        out += f"cl n={n} pages={','.join(''.join(groups[p * 64:(p + 1) * 64]) for p in range(rr.PAGES))}\n"
    out += extra
    if end:
        out += f"end checkpoints={cps}\n"
    return out


# --- the hash ---------------------------------------------------------------------------------------------------------------

def fnv_ref(words):
    """An independent implementation with Python integers (no struct, no mask inside the loop)."""
    h = 0x811C9DC5
    for w in words:
        h = (h ^ w) * 0x01000193 % 2**32
    return h


def test_the_python_hash_is_fnv1a_over_words():
    rng = random.Random(7)
    words = [rng.getrandbits(32) for _ in range(1024)]
    data = b"".join(w.to_bytes(4, "little") for w in words)
    assert rr.fnv1a_words(data) == fnv_ref(words)
    assert rr.fnv1a_words(b"") == 0x811C9DC5
    assert rr.fnv1a_words(b"\x01\0\0\0") == (0x811C9DC5 ^ 1) * 0x01000193 % 2**32
    assert rr.page_hashes(bytes(2 * rr.PAGE_SIZE)) == [rr.ZERO_HASH] * 2


def test_the_trap_the_lua_side_avoids_is_real():
    """A plain double multiplication by 0x01000193 (what a Lua number does) loses low bits: the reason for the 403 + shift form."""
    rng = random.Random(3)
    h_exact = h_naive = 0x811C9DC5
    for _ in range(1024):
        w = rng.getrandbits(32)
        h_exact = (h_exact ^ w) * 0x01000193 % 2**32
        h_naive = int((float(int(h_naive) ^ w) * 16777619.0) % 4294967296.0)
    assert h_exact != h_naive


LIB = ctypes.util.find_library("luajit-5.1") or "libluajit-5.1.so.2"


def lua_available():
    try:
        ctypes.CDLL(LIB)
        return True
    except OSError:
        return False


LUA_DRIVER = r"""
local ffi = require("ffi")
ffi.cdef[[ typedef struct lua_State lua_State; ]]
local FNV = dofile(%(fnv)s)
local words = %(words)s
local n = #words
local buf = ffi.new("uint32_t[?]", n)
for i = 1, n do buf[i - 1] = words[i] end
local pg = {}
for p = 0, n / 1024 - 1 do pg[#pg + 1] = string.format("%%08x", FNV.hash_words(buf, p * 1024, 1024)) end
local all = {}
for _, h in ipairs(FNV.page_hashes(buf, 0, n / 1024)) do all[#all + 1] = string.format("%%08x", h) end
local ln = {}
for _, h in ipairs(FNV.line_hashes(buf, 0, n / 1024)) do ln[#ln + 1] = string.format("%%08x", h) end
io.write(table.concat(pg, ","), "\n", table.concat(all, ","), "\n", table.concat(ln, ","), "\n")
"""


@pytest.mark.skipif(not lua_available(), reason="libluajit-5.1 is not installed")
def test_the_lua_hash_equals_the_python_hash(tmp_path):
    """The Lua implementation, run by LuaJIT's own library (python ctypes drives luaL_newstate/luaL_dofile in a child process; no
    luajit binary is installed here, and Redux's Lua is the same VM), on synthetic pages: all ones, zero, a counter, and random
    words with the high bit set (where a double-precision slip would show)."""
    rng = random.Random(11)
    words = [0xFFFFFFFF] * 1024 + [0] * 1024 + list(range(1024)) + [0x80000000 | rng.getrandbits(31) for _ in range(1024)]
    words += [rng.getrandbits(32) for _ in range(2048)]
    chunk = LUA_DRIVER % {"fnv": json.dumps(str(rr.FNV_LUA)), "words": "{" + ",".join(map(str, words)) + "}"}
    (tmp_path / "t.lua").write_text(chunk)
    child = (
        "import ctypes, sys\n"
        f"L = ctypes.CDLL({LIB!r})\n"
        "L.luaL_newstate.restype = ctypes.c_void_p\n"
        "st = L.luaL_newstate(); L.luaL_openlibs(ctypes.c_void_p(st))\n"
        "L.luaL_loadfile.argtypes = [ctypes.c_void_p, ctypes.c_char_p]\n"
        "L.lua_pcall.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int]\n"
        "L.lua_tolstring.restype = ctypes.c_char_p; L.lua_tolstring.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]\n"
        f"rc = L.luaL_loadfile(ctypes.c_void_p(st), {str(tmp_path / 't.lua').encode()!r})\n"
        "rc = rc or L.lua_pcall(ctypes.c_void_p(st), 0, 0, 0)\n"
        "if rc:\n"
        "    sys.stderr.write((L.lua_tolstring(ctypes.c_void_p(st), -1, None) or b'?').decode()); sys.exit(3)\n"
        "sys.stdout.flush()\n"
    )
    r = subprocess.run([sys.executable, "-c", child], capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stderr
    lines = r.stdout.strip().splitlines()
    want = [f"{fnv_ref(words[i:i + 1024]):08x}" for i in range(0, len(words), 1024)]
    assert lines[0].split(",") == want and lines[1].split(",") == want
    # the line mode: 64 hashes per page, the same hash over each 16 words
    assert lines[2].split(",") == [f"{fnv_ref(words[i:i + 16]):08x}" for i in range(0, len(words), 16)]


# --- the log ----------------------------------------------------------------------------------------------------------------

def test_parse_log_reads_checkpoints_and_the_end_marker():
    log = rr.parse_log(synth())
    assert log["version"] == 1 and log["hash"] == ("fnv1a32-words", 4096, 512) and log["end"] == {"errors": 0, "checkpoints": 6}
    c = log["checkpoints"][4]
    assert (c["n"], c["kind"], c["frame"], c["state"], c["window"], c["stage"]) == (4, "cd_finish", 1869, "MENU", TITLE, 1)
    assert c["pages"] == pages(5) and log["checkpoints"][0]["kind"] == "main" and not log["after_end"] and log["errors"] == []


def test_parse_log_refuses_what_it_does_not_know():
    for text in ("", "ramhash 2\n", "ramhash 1\nsurprise\n", "ramhash 1\ncp n=0 kind=main frame=1\n",
                 "ramhash 1\ncp n=0 kind=weird frame=1 state=X window=0x00000000 stage=0 pages=00000000\n"):
        with pytest.raises(ValueError):
            rr.parse_log(text)


def test_a_finished_clean_log_validates():
    assert rr.validate_log(rr.parse_log(synth())) == []
    assert rr.validate_log(rr.parse_log(synth()), max_checkpoints=5) == []


@pytest.mark.parametrize("text, what", [
    (synth(end=False), "no `end` line"),
    (synth(extra="error 1 boom\n", errors=1), "1 error"),
    (synth().replace("pages=512", "pages=511"), "hash line"),
    (synth() + "extra\n", None),                                    # parse failure, handled below
    (synth(extra="error 1 x\n").replace("errors=0", "errors=2"), "error"),
    (synth().replace("end errors=0 checkpoints=6", "end errors=0 checkpoints=5"), "counts 5"),
    (synth().replace("n=2 kind", "n=7 kind"), "not 0.."),
    (synth().replace("kind=main", "kind=cd_finish"), "kinds"),
    (synth().replace("frame=1605", "frame=100"), "frames are not in order"),
])
def test_validate_log_names_every_reason_a_log_is_not_a_measurement(text, what):
    if what is None:
        with pytest.raises(ValueError):
            rr.parse_log(text)
        return
    problems = rr.validate_log(rr.parse_log(text))
    assert any(what in p for p in problems), problems


def test_a_short_page_list_is_a_problem():
    text = synth().replace("pages=" + ",".join(pages(5)), "pages=" + ",".join(pages(5)[:-1]))
    assert any("511 page hashes" in p for p in rr.validate_log(rr.parse_log(text)))


def test_the_title_checkpoint_and_the_margin_decide_how_many_checkpoints_a_log_has():
    log = rr.parse_log(synth())
    assert rr.expected_count(log["checkpoints"], 0, 1) == 6 and rr.expected_count(log["checkpoints"], 0, 0) == 5
    assert rr.expected_count(log["checkpoints"], 3, 1) == 4
    assert any("expected 7" in p for p in rr.validate_log(log, margin=2))            # a margin the log does not have
    assert rr.validate_log(log, margin=1) == []
    no_title = rr.parse_log(synth().replace("window=0x00000014", "window=0x00000013"))
    assert any("title window word" in p for p in rr.validate_log(no_title))


def test_compare_logs_names_the_first_difference_by_checkpoint_and_pages():
    a = rr.parse_log(synth())
    assert rr.compare_logs(a, rr.parse_log(synth())) == []
    b = rr.parse_log(synth())
    for i in (0x98, 0x99, 0xB5):
        b["checkpoints"][2]["pages"][i] = "deadbeef"
    b["checkpoints"][4]["frame"] = 1870
    diffs = rr.compare_logs(a, b)
    assert len(diffs) == 2
    assert diffs[0].startswith("checkpoint 2 (frame 1605): 3 of 512 pages differ: 0x80098000-0x80099FFF, 0x800B5000-0x800B5FFF")
    assert "frame 1869 vs 1870" in diffs[1]
    c = rr.parse_log(synth())
    c["checkpoints"].pop()
    assert rr.compare_logs(a, c) == ["6 checkpoints vs 5"]


def test_page_ranges_joins_adjacent_pages_and_truncates():
    assert rr.page_ranges([0, 1, 2, 5]) == "0x80000000-0x80002FFF, 0x80005000-0x80005FFF"
    long = rr.page_ranges(list(range(0, 40, 2)))
    assert long.endswith("... (20 ranges)") and long.count("0x8") == 16


# --- the EXE image ----------------------------------------------------------------------------------------------------------

def make_exe(path, payload=b"\x11\x22\x33\x44" * 3000):
    path.write_bytes(psxexe.pack(payload, load_addr=0x80010000, entry=0x80068000))
    return path


def test_exe_image_hashes_place_the_payload_at_its_load_address(tmp_path):
    exe = make_exe(tmp_path / "X.EXE")
    img = rr.exe_image_hashes(exe)
    assert len(img) == 512 and img[0] == rr.ZERO_HASH and img[15] == rr.ZERO_HASH
    assert img[16] == f"{rr.fnv1a_words(b'\x11\x22\x33\x44' * 1024):08x}"            # 0x80010000 = page 16
    assert img[18] != rr.ZERO_HASH and img[19] == rr.ZERO_HASH                         # 12000 bytes padded to 12288: pages 16..18
    assert rr.exe_image_hashes(tmp_path / "missing") is None
    (tmp_path / "bad").write_bytes(b"not an exe")
    assert rr.exe_image_hashes(tmp_path / "bad") is None


def test_classify_counts_exe_zero_and_other_pages(tmp_path):
    img = rr.exe_image_hashes(make_exe(tmp_path / "X.EXE"))
    pg = [rr.ZERO_HASH] * 512
    pg[16], pg[17], pg[100], pg[101] = img[16], img[17], "12345678", "9abcdef0"
    cp = {"pages": pg}
    assert rr.classify(cp, img) == (2, 508, 2)
    assert rr.classify(cp, None) == (0, 508, 4)


def test_describe_prints_one_line_per_checkpoint_with_counts_only(tmp_path):
    img = rr.exe_image_hashes(make_exe(tmp_path / "X.EXE"))
    text = rr.describe(rr.parse_log(synth()), img)
    lines = text.splitlines()
    assert len(lines) == 6 and lines[0].startswith("checkpoint 0 main: frame 1366 state LOGO window 0x80010160 stage 0; pages: ")
    assert "equal to the EXE image" in lines[0] and "window 0x00000014" in lines[4]
    assert "no EXE image" in rr.describe(rr.parse_log(synth()), None)


# --- the result file --------------------------------------------------------------------------------------------------------

def test_the_result_file_schema():
    doc = rr.build_json(rr.parse_log(synth()), "abc1234", "f" * 40, 2, 1, 0, "SCPH-7001 (US) (502224b6)")
    assert doc["schema"] == 1 and doc["side"] == "redux" and doc["elf_sha1"] == "f" * 40
    assert doc["hash"]["definition"] == rr.HASH_DEFINITION and doc["hash"]["pages"] == 512 and doc["hash"]["page_size"] == 4096
    assert doc["redux"] == {"commit": "abc1234", "mode": "-interpreter", "bios": "SCPH-7001 (US) (502224b6)", "runs": 2,
                          "run_to_run_identical": True}
    assert doc["selection"] == {"max_checkpoints": None, "margin": 1}
    cps = doc["checkpoints"]
    assert [c["n"] for c in cps] == list(range(6)) and cps[0]["kind"] == "main" and cps[4]["window"] == "0x00000014"
    assert set(cps[0]) == {"n", "kind", "frame", "state", "window", "stage", "pages"} and cps[4]["pages"] == pages(5)
    json.dumps(doc)


# --- outputs stay under build/ ------------------------------------------------------------------------------------------------

def test_the_outputs_stay_under_build(tmp_path, monkeypatch):
    monkeypatch.setattr(redux_otmap, "BUILD", tmp_path / "build")      # rr.under_build is redux_otmap's: it reads that BUILD
    (tmp_path / "build").mkdir()
    assert rr.under_build(tmp_path / "build" / "pc" / "ramhash", "--out") == (tmp_path / "build" / "pc" / "ramhash").resolve()
    for bad in (tmp_path, tmp_path / "build", tmp_path / "elsewhere"):
        with pytest.raises(rr.SetupError, match="not under"):
            rr.under_build(bad, "--out")


# --- the runner and the CLI, with Redux mocked -------------------------------------------------------------------------------

class Fake:
    """smoke.run_group replaced: writes the probe's log (one text per call, the last repeated) and the smoke's result file."""

    def __init__(self, logs=None, result="PASS state=LIVE frames=450", returncode=0, timed_out=False, exception=None, lines=None,
                 bios=("Known BIOS detected: SCPH-7001 (US) (502224b6)",)):
        self.bios = bios                    # one tuple of start-up lines for every call, or a list of them (one per call)
        self.logs = list(logs) if logs is not None else [synth()]
        self.lines = list(lines) if lines is not None else [synth_lines()]
        self.result, self.returncode, self.timed_out, self.exception = result, returncode, timed_out, exception
        self.calls = []

    def __call__(self, cmd, cwd, env, timeout, log=None, **kw):
        self.calls.append((cmd, env, timeout))
        text = self.logs[min(len(self.calls), len(self.logs)) - 1]
        if text is not None:
            Path(env["MML_RAMHASH_LOG"]).write_text(text)
        if "MML_RAMHASH_LINES" in env:
            ltext = self.lines[min(len(self.calls), len(self.lines)) - 1]
            if ltext is not None:
                Path(env["MML_RAMHASH_LINES"]).write_text(ltext)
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
    make_exe(build / "us" / "ROCK_NEO.EXE")
    monkeypatch.setattr(redux_otmap, "BUILD", build)
    monkeypatch.setattr(rr, "BUILD", build)
    monkeypatch.setattr(rr, "DEFAULT_OUT", build / "pc" / "ramhash")
    monkeypatch.setattr(rr, "SCRATCH_PARENT", build / "pc" / "ramhash-work")
    names = set(rr.PROBE_SYMBOLS.values()) | set(smoke.SMOKE_SYMBOLS) | set(smoke.SMOKE_RANGES.values()) | {"_gp"}
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [(n, 0x80070000 + 0x40 * i, 0x20, "func") for i, n in enumerate(sorted(names))])
    monkeypatch.setattr(rr.redux_vram, "redux_version", lambda redux: "abc1234")
    redux = tmp_path / "redux"
    redux.write_text("")
    return dict(build=build, redux=redux, args=["--redux", str(redux), "--cue", str(build / "us" / "MML.cue"),
                                                 "--elf", str(build / "us" / "main.elf"), "--exe", str(build / "us" / "ROCK_NEO.EXE")])


def run_main(world, capsys, fake, *extra):
    mp = pytest.MonkeyPatch()
    try:
        mp.setattr(smoke, "run_group", fake)
        rc = rr.main([*world["args"], *extra])
    finally:
        mp.undo()
    cap = capsys.readouterr()
    return rc, cap.out, cap.err


def test_a_clean_run_writes_the_json_prints_a_line_per_checkpoint_and_passes(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake)
    assert rc == 0 and err == ""
    assert out.strip().splitlines()[-1] == "ramhash: PASS (checkpoints 6, pages 512, run-to-run identical; BIOS SCPH-7001 (US) (502224b6))"
    assert len(fake.calls) == 2                                             # two runs by default
    assert "checkpoint 4 cd_finish: frame 1869 state MENU window 0x00000014 stage 1; pages:" in out
    doc = json.loads((world["build"] / "pc" / "ramhash" / "redux.json").read_text())
    assert doc["redux"]["runs"] == 2 and len(doc["checkpoints"]) == 6 and doc["checkpoints"][5]["pages"] == pages(6)
    assert doc["elf_sha1"] == "11f6ad8ec52a2984abaafd7c3b516503785c2072"      # SHA-1 of the fake ELF's one byte, b"x"
    for k in (1, 2):
        assert (world["build"] / "pc" / "ramhash" / f"run{k}.log").read_text() == synth()
    assert list((world["build"] / "pc" / "ramhash-work").glob("mml-ramhash-*")) == []          # scratch removed


def test_the_bios_reaches_both_result_files(world, capsys):
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0, err
    d = world["build"] / "pc" / "ramhash"
    assert json.loads((d / "redux.json").read_text())["redux"]["bios"] == "SCPH-7001 (US) (502224b6)"
    assert json.loads((d / "redux.lines.json").read_text())["redux"]["bios"] == "SCPH-7001 (US) (502224b6)"
    assert out.count("BIOS SCPH-7001 (US) (502224b6)") == 3          # both runs' lines and the PASS line


def test_runs_on_different_bioses_fail_and_leave_no_result(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios=[("Known BIOS detected: SCPH-7001 (US) (502224b6)",),
                                                       ("Known BIOS detected: SCPH-5501 (US) (8d8cb0c8)",)]))
    assert rc == 1 and "different BIOSes" in out and "SCPH-5501" in out and "SCPH-7001" in out
    assert not (world["build"] / "pc" / "ramhash" / "redux.json").exists()
    assert not (world["build"] / "pc" / "ramhash" / "redux.lines.json").exists()


def test_a_run_with_no_bios_line_says_so_and_is_not_a_failure(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(bios=()))
    assert rc == 0 and "BIOS unknown (Redux printed no BIOS start-up line))" in out.strip().splitlines()[-1]
    assert json.loads((world["build"] / "pc" / "ramhash" / "redux.json").read_text())["redux"]["bios"] == "?"


def test_the_environment_handed_to_the_probe(world, capsys):
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--runs", "1", "--checkpoints", "5", "--margin", "2", "--frames", "300", "--timeout", "77")
    assert rc == 0 and "one run only, not checked" in out
    (cmd, env, timeout), = fake.calls
    assert env["MML_SMOKE_PROBE"] == str(rr.PROBE) and env["MML_RAMHASH_FNV"] == str(rr.FNV_LUA) and timeout == 77.0
    assert (env["MML_RAMHASH_MAX"], env["MML_RAMHASH_MARGIN"], env["MML_SMOKE_LIVE_FRAMES"]) == ("5", "2", "300")
    assert "nice" in cmd and "-no-ui" in cmd and "-interpreter" in cmd
    doc = json.loads((world["build"] / "pc" / "ramhash" / "redux.json").read_text())
    assert doc["selection"] == {"max_checkpoints": 5, "margin": 2}


def test_the_symbols_handed_to_lua_are_the_elfs(world, capsys):
    seen = {}

    def fake(cmd, cwd, env, timeout, log=None, **kw):
        seen["probe"] = Path(env["MML_RAMHASH_SYMS"]).read_text()
        return Fake()(cmd, cwd, env, timeout, log=log)

    rc, out, err = run_main(world, capsys, fake, "--runs", "1")
    assert rc == 0
    for name in (*rr.PROBE_SYMBOLS, "Main_gp"):
        assert re.search(rf"^\s*{name} = 0x[0-9A-F]{{8}},$", seen["probe"], re.M), name


def test_runs_that_differ_fail_and_name_the_checkpoint_and_pages(world, capsys):
    other = rr.parse_log(synth())
    other["checkpoints"][3]["pages"][0x99] = "deadbeef"
    text = synth().replace(",".join(pages(4)), ",".join(other["checkpoints"][3]["pages"]))
    assert text != synth()
    rc, out, err = run_main(world, capsys, Fake(logs=[synth(), text]))
    assert rc == 1
    assert "run 1 vs run 2: checkpoint 3 (frame 1783): 1 of 512 pages differ: 0x80099000-0x80099FFF" in out
    last = out.strip().splitlines()[-1]
    assert last.startswith("ramhash: FAIL (run 1 and run 2 differ at checkpoint 3")
    assert not (world["build"] / "pc" / "ramhash" / "redux.json").exists()


def test_runs_that_differ_in_the_window_word_fail_too(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(logs=[synth(), synth().replace("frame=1869 state=MENU", "frame=1870 state=MENU")]))
    assert rc == 1 and "frame 1869 vs 1870" in out and "ramhash: FAIL" in out


@pytest.mark.parametrize("fake_args, what", [
    (dict(result="FAIL LIVE frame=9 pc=0x80011cec ra=0x80011eb8 reason=x", returncode=1), "the boot smoke did not pass"),
    (dict(timed_out=True), "wall-clock timeout"),
    (dict(exception="First chance exception at 0x80010000"), "CPU exception"),
    (dict(logs=[None]), "malformed probe log"),
    (dict(logs=[synth(end=False)]), "no `end` line"),
    (dict(logs=[synth(extra="error 1 boom\n", errors=1)]), "error"),
    (dict(logs=["ramhash 1\nhash fnv1a32-words page=4096 pages=512\nend errors=0 checkpoints=0\n"]), "no checkpoint"),
])
def test_a_failed_run_is_exit_1_with_a_fail_line_and_the_log_kept(world, capsys, fake_args, what):
    rc, out, err = run_main(world, capsys, Fake(**fake_args))
    assert rc == 1 and "ramhash: FAIL" in out and (what in out or what in err), (out, err)
    assert not (world["build"] / "pc" / "ramhash" / "redux.json").exists()
    assert (world["build"] / "pc" / "ramhash" / "run1.log").is_file()


def test_an_out_outside_build_is_a_setup_error(world, capsys, tmp_path):
    rc, out, err = run_main(world, capsys, Fake(), "--out", str(tmp_path / "elsewhere"))
    assert rc == 2 and "not under" in err


def test_a_result_file_that_is_a_symlink_is_refused_before_redux_starts(world, capsys, tmp_path):
    out = world["build"] / "pc" / "ramhash"
    out.mkdir(parents=True)
    victim = tmp_path / "victim.json"
    victim.write_text("keep")
    (out / "redux.json").symlink_to(victim)
    fake = Fake()
    rc, o, err = run_main(world, capsys, fake)
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and victim.read_text() == "keep"


def test_a_run_log_that_is_a_symlink_is_refused(world, capsys, tmp_path):
    out = world["build"] / "pc" / "ramhash"
    out.mkdir(parents=True)
    victim = tmp_path / "victim.log"
    victim.write_text("keep")
    (out / "run1.log").symlink_to(victim)
    rc, o, err = run_main(world, capsys, Fake())
    assert rc == 2 and "symbolic link" in err and victim.read_text() == "keep"


def test_a_log_option_outside_build_is_refused(world, capsys, tmp_path):
    fake = Fake()
    rc, o, err = run_main(world, capsys, fake, "--log", str(tmp_path / "redux.txt"))
    assert rc == 2 and "not under" in err and fake.calls == []


@pytest.mark.parametrize("missing", ["MML.cue", "main.elf"])
def test_a_missing_input_is_a_setup_error(world, capsys, missing):
    (world["build"] / "us" / missing).unlink()
    rc, o, err = run_main(world, capsys, Fake())
    assert rc == 2 and "setup error" in err


def test_a_symbol_missing_from_the_elf_is_a_setup_error(world, capsys, monkeypatch):
    monkeypatch.setattr(smoke, "elf_symbols", lambda elf: [("Game_stage", 0x80070000, 4, "data"), ("Frame_vsync_count", 0x80070010, 4, "data"),
                                                    ("func_80011C90", 0x80011C90, 0x274, "func"), ("_gp", 0x80097864, 0, "data")])
    rc, o, err = run_main(world, capsys, Fake())
    assert rc == 2 and "Cd_request_finish" in err


def test_bad_counts_are_a_setup_error(world, capsys):
    for bad in (["--runs", "0"], ["--margin", "-1"], ["--checkpoints", "-2"]):
        rc, o, err = run_main(world, capsys, Fake(), *bad)
        assert rc == 2


def test_a_missing_exe_only_skips_the_image_column(world, capsys):
    (world["build"] / "us" / "ROCK_NEO.EXE").unlink()
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and "no usable EXE image" in out and "no EXE image" in out


def test_a_terminating_signal_is_128_plus_n(world, capsys):
    def fake(cmd, cwd, env, timeout, log=None, **kw):
        raise smoke.Terminated(15)

    rc, out, err = run_main(world, capsys, fake)
    assert rc == 128 + 15 and "stopped by signal 15" in err
    assert list((world["build"] / "pc" / "ramhash-work").glob("mml-ramhash-*")) == []


# --- redux/ramhash_probe.lua (static: the real run needs Redux) ---------------------------------------------------------------

LUA = (ROOT / "redux" / "ramhash_probe.lua").read_text()
FNV_LUA_TEXT = (ROOT / "redux" / "ramhash_fnv.lua").read_text()


def lua_code(text):
    return "\n".join(re.sub(r"--.*", "", ln) for ln in text.splitlines())


def test_the_probe_records_failures_for_good_and_ends_with_a_marker():
    code = lua_code(LUA)
    assert "note_error(" in code and code.count("nerrors") >= 3 and "cannot open the log" in code and "log write failed" in code
    assert '"end errors=%d checkpoints=%d\\n"' in code and "if final then" in code
    assert re.search(r"SMOKE\.on_finish\s*=", code) and "pcall(dump, true)" in code and "dump(false)" in code
    assert "if P.final then return end" in code            # no intermediate dump after the marked one


def test_the_probe_takes_every_address_from_the_generated_symbols():
    code = lua_code(LUA)
    for name in (*rr.PROBE_SYMBOLS, "Main_gp"):
        assert f"SYMS.{name}" in code, name
    literals = {int(m, 16) for m in re.findall(r"0x[0-9A-Fa-f]{5,8}", code)}
    assert literals <= {0x1FFFFF, 0x80100000}, sorted(hex(x) for x in literals)    # RAM mask, the overlay window word


def test_the_probe_is_passive_it_writes_no_memory_and_no_registers():
    code = lua_code(LUA)
    assert not re.search(r"\b(setMemory|writeMemory|PCSX\.pauseEmulator|\.pc\s*=|\.GPR\.[an]\.\w+\s*=)", code)
    assert not re.search(r"\bmem(32)?\[[^\]]*\]\s*=[^=]", code)
    assert "io.open(" in code and "MML_RAMHASH_LOG" in code and "MML_RAMHASH_FNV" in code


def test_the_probe_takes_its_checkpoints_at_main_and_at_every_request_completion_with_the_games_gp():
    code = lua_code(LUA)
    assert code.count("R.GPR.n.gp ~= MAIN_GP") == 2 and 'snapshot("main")' in code and 'snapshot("cd_finish")' in code
    assert "TITLE_WORD" in code and "MML_RAMHASH_MAX" in code and "MML_RAMHASH_MARGIN" in code


def test_the_fnv_module_avoids_the_double_precision_product():
    code = lua_code(FNV_LUA_TEXT)
    assert "403" in code and "lshift(x, 24)" in code and "16777619" not in code and "0x01000193" not in code


def test_the_boot_script_still_loads_the_probe_only_when_asked():
    boot = lua_code((ROOT / "redux" / "boot_smoke.lua").read_text())
    assert re.search(r"if PROBE then dofile\(PROBE\) end", boot) and boot.count("MML_SMOKE_PROBE") == 1


# --- the line mode (64-byte lines; the narrowing of ramhash_compare.py) -------------------------------------------------------

def test_the_lines_log_parses_and_validates_against_the_page_log():
    lines = rr.parse_lines_log(synth_lines())
    assert lines["version"] == 1 and lines["hash"] == ("fnv1a32-words", 64, 64, 512) and lines["end"] == 6 and not lines["after_end"]
    assert [c["n"] for c in lines["checkpoints"]] == list(range(6))
    assert all(len(c["pages"]) == 512 and len(c["pages"][0]) == 512 for c in lines["checkpoints"])
    assert rr.validate_lines_log(lines, rr.parse_log(synth())) == []


@pytest.mark.parametrize("text, what", [
    ("", "no `lines 1` header"),
    ("lines 2\n", "no `lines 1` header"),
    (synth_lines().replace("cl n=3", "cl n=9"), "checkpoint numbers"),
    (synth_lines(end=False), "no `end` line"),
    (synth_lines() + "cl n=6 pages=" + ",".join(["0" * 512] * 512) + "\n", "lines after the `end` line"),
    (synth_lines().replace("line=64", "line=32"), "hash line"),
    (synth_lines().replace("end checkpoints=6", "end checkpoints=5"), "the `end` line counts 5"),
])
def test_a_wrong_lines_log_is_named(text, what):
    try:
        lines = rr.parse_lines_log(text)
    except ValueError as e:
        assert what in str(e) or "not a lines-log line" in str(e) or "header" in what
        return
    # `after_end` lines parse; the problems come from the validation
    problems = rr.validate_lines_log(lines, rr.parse_log(synth()))
    assert any(what in p for p in problems), problems


def test_a_short_checkpoint_in_the_lines_log_is_a_problem():
    text = synth_lines().replace("cl n=2 pages=" + ",".join(rr.parse_lines_log(synth_lines())["checkpoints"][2]["pages"]),
                                 "cl n=2 pages=" + ",".join(["0" * 512] * 511))
    problems = rr.validate_lines_log(rr.parse_lines_log(text), rr.parse_log(synth()))
    assert any("checkpoint 2: not 512 pages of 64 line hashes" in p for p in problems)


def test_a_clean_run_also_writes_the_lines_json(world, capsys):
    rc, out, err = run_main(world, capsys, Fake())
    assert rc == 0 and err == ""
    path = world["build"] / "pc" / "ramhash" / "redux.lines.json"
    assert f"wrote {path}" in out
    doc = json.loads(path.read_text())
    assert doc["schema"] == 1 and doc["kind"] == "lines" and doc["side"] == "redux" and doc["redux"]["commit"] == "abc1234"
    assert doc["hash"]["line_size"] == 64 and doc["hash"]["lines_per_page"] == 64 and doc["hash"]["ram_base"] == "0x80000000"
    assert len(doc["checkpoints"]) == 6 and doc["checkpoints"][2]["pages"] == rr.parse_lines_log(synth_lines())["checkpoints"][2]["pages"]
    for k in (1, 2):
        assert (world["build"] / "pc" / "ramhash" / f"run{k}.lines.log").read_text() == synth_lines()


def test_the_probe_is_given_the_lines_path_only_in_line_mode(world, capsys):
    fake = Fake()
    run_main(world, capsys, fake)
    assert all("MML_RAMHASH_LINES" in env for _, env, _ in fake.calls)
    assert (world["build"] / "pc" / "ramhash" / "redux.lines.json").exists()
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--no-lines")
    assert rc == 0 and all("MML_RAMHASH_LINES" not in env for _, env, _ in fake.calls)
    assert not (world["build"] / "pc" / "ramhash" / "redux.lines.json").exists()      # the earlier run's file is removed, not kept


def seed_old_results(world):
    out = world["build"] / "pc" / "ramhash"
    out.mkdir(parents=True, exist_ok=True)
    (out / "redux.json").write_text("old pages result\n")
    (out / "redux.lines.json").write_text("old lines result\n")
    return out


@pytest.mark.parametrize("fake_args, what", [
    (dict(lines=[None]), "malformed lines log"),                                            # the lines log is missing
    (dict(lines=[synth_lines(end=False)]), "no `end` line"),
    (dict(result="FAIL LIVE frame=9 pc=0x80011cec ra=0x80011eb8 reason=x", returncode=1), "FAIL"),   # the smoke fails
    (dict(logs=[synth(), synth().replace("frame=1869 state=MENU", "frame=1870 state=MENU")]), "differ"),   # the runs differ
])
def test_a_failing_rerun_leaves_neither_old_result_behind(world, capsys, fake_args, what):
    out = seed_old_results(world)
    rc, text, err = run_main(world, capsys, Fake(**fake_args))
    assert rc == 1 and "ramhash: FAIL" in text.strip().splitlines()[-1]
    assert not (out / "redux.json").exists() and not (out / "redux.lines.json").exists()


def test_a_setup_error_of_a_rerun_also_removes_the_old_results(world, capsys):
    out = seed_old_results(world)
    (world["build"] / "us" / "main.elf").unlink()                                           # run_once: no ELF -> setup error
    rc, text, err = run_main(world, capsys, Fake())
    assert rc == 2 and "setup error" in err
    assert not (out / "redux.json").exists() and not (out / "redux.lines.json").exists()


def test_a_failed_publication_never_leaves_a_mixed_pair(world, capsys, monkeypatch):
    out = seed_old_results(world)
    real = rr.publish

    def failing(path, text, what):
        if Path(path).name == "redux.json":                                                 # the second publication
            raise rr.SetupError(f"{what} {path}: No space left on device")
        real(path, text, what)

    monkeypatch.setattr(rr, "publish", failing)
    rc, text, err = run_main(world, capsys, Fake())
    assert rc == 2 and "No space left on device" in err
    assert not (out / "redux.json").exists() and not (out / "redux.lines.json").exists()    # not the new lines, not the old pages


def test_a_failed_lines_publication_leaves_no_page_result(world, capsys, monkeypatch):
    out = seed_old_results(world)
    real = rr.publish

    def failing(path, text, what):
        if Path(path).name == "redux.lines.json":
            raise rr.SetupError(f"{what} {path}: No space left on device")
        real(path, text, what)

    monkeypatch.setattr(rr, "publish", failing)
    rc, text, err = run_main(world, capsys, Fake())
    assert rc == 2 and not (out / "redux.json").exists() and not (out / "redux.lines.json").exists()


def test_no_lines_removes_the_old_pair_too(world, capsys):
    out = seed_old_results(world)
    rc, text, err = run_main(world, capsys, Fake(), "--no-lines")
    assert rc == 0 and json.loads((out / "redux.json").read_text())["schema"] == 1 and not (out / "redux.lines.json").exists()


@pytest.mark.parametrize("name", ["redux.json", "redux.lines.json", "run1.log", "run1.lines.log", "run2.lines.log"])
def test_a_hard_linked_output_is_refused_before_redux_starts(world, capsys, name):
    out = world["build"] / "pc" / "ramhash"
    out.mkdir(parents=True)
    other = world["build"].parent / "precious.txt"
    other.write_text("keep me\n")
    os.link(other, out / name)
    fake = Fake()
    rc, text, err = run_main(world, capsys, fake)
    assert rc == 2 and "2 hard links" in err and fake.calls == []                              # no Redux process was started
    assert other.read_text() == "keep me\n"


def test_a_hard_linked_log_is_refused_by_the_run_too(world, capsys):
    other = world["build"].parent / "precious.txt"
    other.write_text("keep me\n")
    log = world["build"] / "pc" / "redux-stdout.txt"
    log.parent.mkdir(parents=True)
    os.link(other, log)
    fake = Fake()
    rc, text, err = run_main(world, capsys, fake, "--log", str(log))
    assert rc == 2 and "hard links" in err and fake.calls == [] and other.read_text() == "keep me\n"


def test_publish_is_all_or_nothing(world, monkeypatch):
    path = world["build"] / "pub" / "out.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    rr.publish(path, "first\n", "x")
    assert path.read_text() == "first\n" and (path.stat().st_mode & 0o777) == 0o644
    for failing in ("write", "fsync", "replace"):
        def boom(*a, **k):
            raise OSError(28, "No space left on device")
        monkeypatch.setattr(os, failing, boom)
        with pytest.raises(rr.SetupError, match="No space left"):
            rr.publish(path, "second\n", "x")
        monkeypatch.undo()
        assert path.read_text() == "first\n"                                              # the old result survives untouched
        assert [p.name for p in path.parent.iterdir()] == ["out.json"]                     # and no temporary file stays behind
    # a second name of the old file keeps its content when the new one is published (the rename does not write through it)
    path.unlink()
    path.write_text("shared\n")
    other = path.parent.parent / "other.txt"
    os.link(path, other)
    with pytest.raises(rr.SetupError, match="2 hard links"):
        rr.publish(path, "new\n", "x")
    assert other.read_text() == "shared\n"


def test_a_missing_or_unfinished_lines_log_fails_the_run(world, capsys):
    rc, out, err = run_main(world, capsys, Fake(lines=[synth_lines(end=False)]))
    assert rc == 1 and "no `end` line" in err and "ramhash: FAIL (run 1: lines log: no `end` line" in out


def test_runs_whose_line_hashes_differ_fail_and_name_the_pages(world, capsys):
    base = synth_lines()
    cp3 = rr.parse_lines_log(base)["checkpoints"][3]["pages"]
    other = list(cp3)
    other[0x99] = "f" * 512
    text = base.replace(",".join(cp3), ",".join(other))
    assert text != base
    rc, out, err = run_main(world, capsys, Fake(lines=[base, text]))
    assert rc == 1
    assert "run 1 vs run 2: checkpoint 3: line hashes differ in 1 of 512 pages: 0x80099000-0x80099FFF" in out
    assert "ramhash: FAIL (run 1 and run 2 differ in the line hashes" in out.strip().splitlines()[-1]


def test_an_ambient_no_input_switch_is_not_passed_on(world, capsys, monkeypatch):
    monkeypatch.setenv("MML_SMOKE_NO_INPUT", "1")
    fake = Fake()
    rc, out, err = run_main(world, capsys, fake, "--runs", "1")
    assert rc == 0 and fake.calls and all("MML_SMOKE_NO_INPUT" not in c[1] for c in fake.calls)


def test_an_out_reached_through_a_linked_directory_is_refused(world, capsys):
    (world["build"] / "pc" / "real").mkdir(parents=True)
    (world["build"] / "pc" / "alias").symlink_to(world["build"] / "pc" / "real")
    fake = Fake()
    rc, o, err = run_main(world, capsys, fake, "--out", str(world["build"] / "pc" / "alias" / "ramhash"))
    assert rc == 2 and "symbolic link" in err and fake.calls == [] and list((world["build"] / "pc" / "real").iterdir()) == []
