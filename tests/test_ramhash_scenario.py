"""The two ownership scenario controls of the word-mask comparison (ramexcl r3, item 3), composed end to end.

Synthetic Redux and PC images are built, a load's copy into a `loader-leftover` range is performed (or missed, or done wrongly) on the
PC side, and each side is hashed through its **real** masking/writer path with the same ownership record:

- Redux: `redux/ramhash_fnv.lua` (`parse_mask`, `apply_mask` with the probe's written-bytes array, `page_hashes`, `line_hashes`), run by
  LuaJIT's own library as the probe's code would run in Redux;
- PC: the C writer (`src/pc/runtime/ramhash.c`) through `build/pc/pc_cdtest --ramhash-scenario`, which loads the images into `ps1ram` and
  takes the checkpoints with the mask file and the ownership record (`make pc-test` builds the program).

The comparison is `tools/pc/ramhash_compare.py` itself, on the page and the line files. Each control also has its blind variant: with one
side's ownership handling disabled in memory (the Lua `apply_mask`'s ownership branch off; the comparer's record lookup off; the record the
PC reads emptied) the same scenario no longer gives the verdict, which shows that the control exercises the handling it is named for.
Synthetic data only: no game bytes.
"""
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT / "tests"))

import ramhash_compare as rc  # noqa: E402
import ramhash_mask as rm  # noqa: E402
import redux_ramhash as rr  # noqa: E402
from test_ramhash_compare import LEFTOVER, TITLE, doc  # noqa: E402
from test_redux_ramhash import LIB, lua_available, run_lua  # noqa: E402

CDTEST = ROOT / "build" / "pc" / "pc_cdtest"
needs_pc = pytest.mark.skipif(not CDTEST.is_file(), reason="run `make pc-test` first (it builds pc_cdtest)")
needs_lua = pytest.mark.skipif(not lua_available(), reason="libluajit-5.1 is not installed")
FNV_LUA = ROOT / "redux" / "ramhash_fnv.lua"

RAM_WORDS = rm.RAM_SIZE // 4
GUARD_LO = 0x800F0000                                   # the guarded range: 16 words
GUARD_WORDS = 16
KERNEL_WORD = 0x80098730
WORDS = [
    {"lo": KERNEL_WORD, "hi": KERNEL_WORD + 3, "class": "kernel", "reason": "one word"},
    {"lo": GUARD_LO, "hi": GUARD_LO + 4 * GUARD_WORDS - 1, "class": "loader-leftover", "reason": "a leftover"},
]
YAML = ("version: 1\nranges: []\nwords:\n"
        + "".join(f"  - {{lo: 0x{e['lo']:08X}, hi: 0x{e['hi']:08X}, class: {e['class']}, reason: \"{e['reason']}\"}}\n" for e in WORDS))
CHECKPOINTS = [(0, "main", LEFTOVER, 0), (1, "cd_finish", LEFTOVER, 0), (2, "cd_finish", TITLE, 0)]
COPY_WORDS = 8                                          # the load copies the first 8 words of the range at checkpoint 2


def widx(addr):
    return (addr - rm.RAM_BASE) // 4


def formula(i):
    return (i * 40503 + 99991) & 0xFFFFFFFF


def residue(k):
    return 0xA5000000 | k                               # what LOGO.EXE left in the range: nonzero, on the Redux side only


def chunk(k):
    return 0x5C000000 | (k * 7 + 1)                     # the copied chunk data


def image(words):
    """The 2 MiB image of `words` ({word index: value}) over the formula RAM."""
    buf = bytearray(struct.pack(f"<{RAM_WORDS}I", *map(formula, range(RAM_WORDS))))
    for i, v in words.items():
        buf[4 * i:4 * i + 4] = struct.pack("<I", v)
    return buf


def base_words(side):
    """Checkpoint 0's guarded range: LOGO's residue on Redux, zeros on the PC (the PC never ran LOGO)."""
    return {widx(GUARD_LO) + k: (residue(k) if side == "redux" else 0) for k in range(GUARD_WORDS)}


def with_copy(side, values):
    """`side`'s checkpoint-2 image: its base with `values` ([value per word]) copied to the first words of the range."""
    words = base_words(side)
    for k, v in enumerate(values):
        words[widx(GUARD_LO) + k] = v
    return image(words)


def resolved():
    return rm.resolve(rm.parse_words(WORDS))


# --- the Redux side: the probe's Lua through LuaJIT ----------------------------------------------------------------------------

LUA_SIDE = r"""
local ffi = require("ffi")
ffi.cdef[[ typedef struct lua_State lua_State; ]]
local FNV = dofile(%(fnv)s)
local N = FNV.RAM_WORDS
local function load_image(path)
    local f = assert(io.open(path, "rb")); local s = f:read("*a"); f:close()
    assert(#s == 4 * N)
    local buf = ffi.new("uint32_t[?]", N); ffi.copy(buf, s, 4 * N)
    return buf
end
local f = assert(io.open(%(maskfile)s, "r")); local text = f:read("*a"); f:close()
local m = assert(FNV.parse_mask(text))
local images = %(images)s
local windows = %(windows)s
local written = %(written)s
local base = load_image(images[1])
local dst = ffi.new("uint32_t[?]", N)
for n = 1, #images do
    local src = load_image(images[n])
    local own = ffi.new("uint8_t[?]", N)
    for idx, bytes in pairs(written[n]) do own[idx] = bytes end
    local masked, viol, left = FNV.apply_mask(src, dst, m.runs, windows[n], base, own)
    local pg, ln = {}, {}
    for _, h in ipairs(FNV.page_hashes(dst, 0, 512)) do pg[#pg + 1] = string.format("%%08x", h) end
    for _, h in ipairs(FNV.line_hashes(dst, 0, 512)) do ln[#ln + 1] = string.format("%%08x", h) end
    io.write(masked, " ", viol, " ", left, " ", table.concat(pg, ","), " ", table.concat(ln, ""), "\n")
end
"""


def drop_bytes(keep):
    """Python twin of FNV.drop_bytes: bit j set when byte j of the word has masked bits."""
    drop = ~keep & 0xFFFFFFFF
    return sum(1 << j for j in range(4) if (drop >> (8 * j)) & 0xFF)


def owned_runs_of(res, written):
    """The guarded words with a written byte over their masked bits (the probe's `own` runs), merged."""
    out = []
    for addr, n, keep, when, guard in res.runs:
        if guard:
            out += [(addr + 4 * k, 1) for k in range(n) if written.get(widx(addr) + k, 0) & drop_bytes(keep)]
    return rm.merge_runs(out)


def redux_side(tmp_path, res, images, windows, written, fnv=FNV_LUA):
    """(page doc, line doc) of Redux's three checkpoints, hashed by the Lua `apply_mask` with `written` ([{word index: bytes written}] per
    checkpoint, cumulative since checkpoint 0 as the probe's Write breakpoints keep it) and the ownership record those writes give."""
    mask_file = tmp_path / "scn.mask"
    mask_file.write_text(res.mask_text())
    paths = []
    for n, img in enumerate(images):
        p = tmp_path / f"redux{n}.img"
        p.write_bytes(img)
        paths.append(p)
    chunk_text = LUA_SIDE % {
        "fnv": json.dumps(str(fnv)), "maskfile": json.dumps(str(mask_file)),
        "images": "{" + ",".join(json.dumps(str(p)) for p in paths) + "}",
        "windows": "{" + ",".join(str(w) for w in windows) + "}",
        "written": "{" + ",".join("{" + ",".join(f"[{i}]={b}" for i, b in w.items()) + "}" for w in written) + "}"}
    rows = [ln.split(" ") for ln in run_lua(tmp_path, chunk_text)]
    per_cp = [owned_runs_of(res, w) for w in written]
    sha = rm.owned_sha1(per_cp)
    mask = {"sha1": res.sha1, "runs": len(res.runs), "words": res.words}
    page, lines = doc("redux", CHECKPOINTS), {
        "schema": 1, "kind": "lines", "side": "redux",
        "hash": {"algorithm": "fnv1a32-words", "line_size": 64, "lines_per_page": 64, "pages": 512, "ram_base": "0x80000000",
                 "definition": rr.LINES_DEFINITION}, "mask": mask, "owned": {"sha1": sha}, "checkpoints": []}
    page["mask"], page["owned"] = mask, {"sha1": sha}
    for n, (c, row) in enumerate(zip(page["checkpoints"], rows)):
        masked, viol, left = int(row[0]), int(row[1]), int(row[2])
        c.update({"masked": masked, "guard_violations": viol, "owned_words": left, "owned": [list(r) for r in per_cp[n]],
                  "pages": row[3].split(",")})
        lines["checkpoints"].append({"n": n, "masked": masked, "guard_violations": viol, "owned_words": left,
                                     "pages": [row[4][i * 512:(i + 1) * 512] for i in range(512)]})
    return page, lines, per_cp


# --- the PC side: the C writer through pc_cdtest -------------------------------------------------------------------------------

def pc_side(tmp_path, res, images, windows, per_cp):
    """(page doc, line doc) of the PC's checkpoints hashed by the C writer with the ownership record `per_cp` (the words each checkpoint's
    record lists as owned); the images are what the PC's ps1ram holds at each checkpoint."""
    mask_file, owned_file = tmp_path / "pc.mask", tmp_path / "pc.owned"
    mask_file.write_text(res.mask_text())
    owned_file.write_text(rm.owned_text(res.sha1, per_cp))
    out = ROOT / "build" / "pc" / "scenario-test" / tmp_path.name
    out.mkdir(parents=True, exist_ok=True)
    try:
        args = []
        for n, (img, window) in enumerate(zip(images, windows)):
            p = tmp_path / f"pc{n}.img"
            p.write_bytes(img)
            args.append(f"{window:x}:{p}")
        r = subprocess.run([str(CDTEST), "--ramhash-scenario", str(mask_file), str(owned_file), str(out / "pc.json"),
                            str(out / "pc.lines.json"), *args], capture_output=True, text=True, timeout=120, cwd=ROOT)
        assert r.returncode == 0, r.stderr
        return json.loads((out / "pc.json").read_text()), json.loads((out / "pc.lines.json").read_text())
    finally:
        shutil.rmtree(out, ignore_errors=True)


# --- the comparison -------------------------------------------------------------------------------------------------------------

def compare(tmp_path, capsys, redux, pc, redux_lines, pc_lines):
    (tmp_path / "ex.yaml").write_text(YAML)
    paths = {}
    for name, d in (("a.json", redux), ("b.json", pc), ("la.json", redux_lines), ("lb.json", pc_lines)):
        paths[name] = tmp_path / name
        paths[name].write_text(json.dumps(d))
    capsys.readouterr()
    code = rc.main([str(paths["a.json"]), str(paths["b.json"]), "--excluded", str(tmp_path / "ex.yaml"), "--elf", str(tmp_path / "none.elf"),
                    "--objects", str(tmp_path / "none"), "--lines-redux", str(paths["la.json"]), "--lines-pc", str(paths["lb.json"])])
    cap = capsys.readouterr()
    return code, cap.out, cap.err


def written_range(words_written, nbytes_per_word=4):
    """{word index: bytes written} for the first `words_written` words of the guarded range."""
    return {widx(GUARD_LO) + k: (1 << nbytes_per_word) - 1 for k in range(words_written)}


def scenario(tmp_path, capsys, redux_copy, pc_copy, pc_record="same", fnv=FNV_LUA):
    """Run one scenario: Redux's load writes `redux_copy` ([values]) at checkpoint 2 (those words are written), the PC's ps1ram gets
    `pc_copy` ([values] or None = the copy missed) and the PC reads the record `pc_record` ('same' = Redux's, 'empty' = nothing
    owned). Returns (exit code, stdout, stderr, redux per_cp)."""
    res = resolved()
    windows = [w for _, _, w, _ in CHECKPOINTS]
    redux_images = [image(base_words("redux")), image(base_words("redux")), with_copy("redux", redux_copy)]
    written = [{}, {}, written_range(len(redux_copy))]
    rdoc, rlines, per_cp = redux_side(tmp_path, res, redux_images, windows, written, fnv)
    pc_images = [image(base_words("pc")), image(base_words("pc")), with_copy("pc", pc_copy or [])]
    record = per_cp if pc_record == "same" else [[] for _ in per_cp]
    pdoc, plines = pc_side(tmp_path, res, pc_images, windows, record)
    code, out, err = compare(tmp_path, capsys, rdoc, pdoc, rlines, plines)
    return code, out, err, per_cp


CHUNK = [chunk(k) for k in range(COPY_WORDS)]
RESIDUE_BACK = [residue(k) for k in range(COPY_WORDS)]  # Redux's load wrote the checkpoint-0 bytes back


@needs_lua
@needs_pc
def test_the_correct_copy_matches_and_the_owned_words_are_compared(tmp_path, capsys):
    code, out, err, per_cp = scenario(tmp_path, capsys, CHUNK, CHUNK)
    assert code == 0, out + err
    assert per_cp == [[], [], [(GUARD_LO, COPY_WORDS)]]
    assert "checkpoint 2 cd_finish: MATCH" in out and f"leftover words a load owns, compared: {COPY_WORDS}" in out


@needs_lua
@needs_pc
def test_redux_restoring_the_checkpoint_zero_bytes_while_the_pc_misses_the_copy_is_a_diff(tmp_path, capsys):
    """Redux's load wrote the range (owned) with the very bytes it held at checkpoint 0; the PC never copied. The value guard saw nothing
    (Redux's bits equal its checkpoint-0 ones, the PC's are zero): with the ownership record it is a DIFF at the range's page."""
    code, out, err, per_cp = scenario(tmp_path, capsys, RESIDUE_BACK, None)
    assert per_cp[2] == [(GUARD_LO, COPY_WORDS)]
    assert code == 1, out + err
    assert "checkpoint 2 cd_finish: DIFF 0x800F0000-0x800F0FFF" in out and "checkpoint 1 cd_finish: MATCH" in out
    assert "0x800F0000-0x800F001F (1 line)" in out or "0x800F0000-0x800F003F (1 line)" in out        # narrowed to the line


@needs_lua
@needs_pc
def test_the_same_restore_is_invisible_without_the_ownership_handling(tmp_path, capsys):
    """The control's power: the same images with the ownership record emptied on both sides (the handling off) are a MATCH, the hole the
    record closes."""
    res = resolved()
    windows = [w for _, _, w, _ in CHECKPOINTS]
    redux_images = [image(base_words("redux")), image(base_words("redux")), with_copy("redux", RESIDUE_BACK)]
    rdoc, rlines, per_cp = redux_side(tmp_path, res, redux_images, windows, [{}, {}, {}])          # no write seen: nothing owned
    assert per_cp == [[], [], []]
    pdoc, plines = pc_side(tmp_path, res, [image(base_words("pc"))] * 3, windows, per_cp)
    code, out, err = compare(tmp_path, capsys, rdoc, pdoc, rlines, plines)
    assert code == 0 and "checkpoint 2 cd_finish: MATCH" in out, out + err


@needs_lua
@needs_pc
def test_an_incorrect_pc_zero_copy_where_reduxs_load_owned_the_range_is_a_diff(tmp_path, capsys):
    """Redux's load copied the chunk; the PC's copy wrote zeros there (a wrong copy): the owned words are compared, so a DIFF."""
    code, out, err, _ = scenario(tmp_path, capsys, CHUNK, [0] * COPY_WORDS)
    assert code == 1, out + err
    assert "checkpoint 2 cd_finish: DIFF 0x800F0000-0x800F0FFF" in out


@needs_lua
@needs_pc
def test_the_pc_run_with_another_ownership_record_is_a_setup_error_not_a_match(tmp_path, capsys):
    """Inconsistent evidence: Redux's record owns the range, the PC was run with a record that owns nothing (zero copy, masked). The two
    files carry different ownership identities: exit 2, never a MATCH."""
    code, out, err, _ = scenario(tmp_path, capsys, CHUNK, None, pc_record="empty")
    assert code == 2 and out == "", out
    assert "ownership record" in err and "b.json" in err


@needs_lua
@needs_pc
def test_the_controls_fail_when_one_sides_ownership_handling_is_disabled_in_memory(tmp_path, capsys, monkeypatch):
    """Mutation: with the ownership branch of the Lua `apply_mask` off (Redux's side), or the comparer's record lookup off, the correct
    scenario is no longer a MATCH and the missed-copy scenario is no longer a DIFF."""
    text = FNV_LUA.read_text()
    branch = "if r.guard and owned and band(owned[i], r.dropbytes) ~= 0 then"
    assert branch in text
    broken = tmp_path / "ramhash_fnv_broken.lua"
    broken.write_text(text.replace(branch, "if false then"))
    # Redux's side without the handling: it masks the words it owns, so its counts contradict its own record
    (tmp_path / "a").mkdir()
    code, out, err, _ = scenario(tmp_path / "a", capsys, CHUNK, CHUNK, fnv=broken)
    assert code == 2 and "owned_words 0, the ownership record gives 8" in err, out + err
    (tmp_path / "b").mkdir()
    code, out, err, _ = scenario(tmp_path / "b", capsys, RESIDUE_BACK, None, fnv=broken)
    assert code == 2 and "DIFF 0x800F0000-0x800F0FFF" not in out and "owned_words 0, the ownership record gives 8" in err, out + err
    # the comparer without the record: it applies no owned words, so both files' counts contradict it
    (tmp_path / "c").mkdir()
    monkeypatch.setattr(rm.Resolved, "owned_applicable", lambda self, window, owned: 0)
    code, out, err, _ = scenario(tmp_path / "c", capsys, CHUNK, CHUNK)
    assert code == 2 and "owned_words" in err, out + err
