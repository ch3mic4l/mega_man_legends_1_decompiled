"""Tests for tools/exeinfo.py's header parser, built entirely on a synthetic header (no game data)."""
import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import exeinfo  # noqa: E402


def make_header(*, pc0=0x80068000, gp0=0, t_addr=0x80010000, t_size=0x1000, d_addr=0, d_size=0,
                 b_addr=0, b_size=0, s_addr=0x801FFFF0, s_size=0, saved=(0, 0, 0, 0, 0),
                 region=b"Sony Computer Entertainment Inc. for North America area", magic=exeinfo.MAGIC,
                 total_size=None) -> bytes:
    """Build a synthetic PS-X EXE header (and zero-filled code, if t_size > 0) as raw bytes."""
    buf = bytearray(exeinfo.HEADER_SIZE)
    buf[0:8] = magic.ljust(8, b"\0")[:8]
    struct.pack_into("<10I", buf, 0x10, pc0, gp0, t_addr, t_size, d_addr, d_size, b_addr, b_size,
                      s_addr, s_size)
    struct.pack_into("<5I", buf, 0x38, *saved)
    buf[0x4C : 0x4C + len(region)] = region
    if total_size is None:
        total_size = exeinfo.HEADER_SIZE + t_size
    buf = buf + bytearray(max(0, total_size - len(buf)))
    return bytes(buf)


def test_parse_header_fields():
    data = make_header(pc0=0x80068000, gp0=0x1234, t_addr=0x80010000, t_size=0xC9000,
                        s_addr=0x801FFFF0, region=b"hello")
    header = exeinfo.parse_header(data)
    assert header.pc0 == 0x80068000
    assert header.gp0 == 0x1234
    assert header.t_addr == 0x80010000
    assert header.t_size == 0xC9000
    assert header.d_addr == 0
    assert header.d_size == 0
    assert header.s_addr == 0x801FFFF0
    assert header.region == "hello"


def test_parse_header_saved_registers():
    data = make_header(saved=(0x801FFFF0, 0x801FFFF0, 0x80097864, 0x80068000, 0))
    header = exeinfo.parse_header(data)
    assert header.saved_sp == 0x801FFFF0
    assert header.saved_gp == 0x80097864
    assert header.saved_ra == 0x80068000


def test_parse_header_rejects_bad_magic():
    data = make_header(magic=b"NOT-EXE\0")
    with pytest.raises(ValueError, match="magic"):
        exeinfo.parse_header(data)


def test_parse_header_rejects_short_file():
    with pytest.raises(ValueError, match="shorter"):
        exeinfo.parse_header(b"PS-X EXE\0\0")


def test_file_offset_and_vaddr_roundtrip():
    header = exeinfo.parse_header(make_header(t_addr=0x80010000, t_size=0x1000))
    assert exeinfo.file_offset(header, 0x80010000) == exeinfo.HEADER_SIZE
    assert exeinfo.file_offset(header, 0x80010004) == exeinfo.HEADER_SIZE + 4
    assert exeinfo.vaddr_of(header, exeinfo.HEADER_SIZE) == 0x80010000
    assert exeinfo.vaddr_of(header, exeinfo.HEADER_SIZE + 4) == 0x80010004


def test_file_offset_outside_text_is_none():
    header = exeinfo.parse_header(make_header(t_addr=0x80010000, t_size=0x1000))
    assert exeinfo.file_offset(header, 0x7FFFFFFF) is None
    assert exeinfo.file_offset(header, 0x80010000 + 0x1000) is None
    assert exeinfo.vaddr_of(header, 0) is None


# --- Hand-encoded MIPS o32 words for find_bss_clear, built as raw ints (no game bytes, no
# assembler dependency). Verified once against rabbitizer's disassembly in exploration.
def _lui(rt, imm):
    return (0xF << 26) | (rt << 16) | (imm & 0xFFFF)


def _addiu(rt, rs, imm):
    return (0x9 << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _ori(rt, rs, imm):
    return (0xD << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _sw(rt, imm, rs):
    return (0x2B << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _sltu(rd, rs, rt):
    return (rs << 21) | (rt << 16) | (rd << 11) | 0x2B


def _addu(rd, rs, rt):
    return (rs << 21) | (rt << 16) | (rd << 11) | 0x21


def _bne(rs, rt, offset_words):
    return (0x5 << 26) | (rs << 21) | (rt << 16) | (offset_words & 0xFFFF)


_NOP = 0
_ZERO, _AT, _V0, _V1, _T0, _T1 = 0, 1, 2, 3, 8, 9


def _code(words):
    return b"".join(struct.pack("<I", w) for w in words)


def _beqz(rs, offset_words):
    return (0x4 << 26) | (rs << 21) | (0 << 16) | (offset_words & 0xFFFF)


def _bss_loop_words(branch_offset_words=-4, corrupt_v1=False, stride=4, inverted_branch=False):
    """v0 = 0x80020000 (start), v1 = 0x80020020 (end), then a `sw $zero,0($v0)` /
    `addiu $v0,$v0,stride` / `sltu $at,$v0,$v1` / `bnez`-or-`beqz` clear loop -- the real crt0
    shape, with `stride` and the branch sense adjustable for negative tests."""
    words = [_lui(_V0, 0x8002), _addiu(_V0, _V0, 0), _lui(_V1, 0x8002), _addiu(_V1, _V1, 0x20)]
    if corrupt_v1:
        words.append(_addu(_V1, _T0, _T1))  # clobber v1 with an untracked value
    branch = _beqz(_AT, branch_offset_words) if inverted_branch else _bne(_AT, _ZERO, branch_offset_words)
    words += [_sw(_ZERO, 0, _V0), _addiu(_V0, _V0, stride), _sltu(_AT, _V0, _V1), branch, _NOP]
    return words


def test_find_bss_clear_positive():
    base = 0x80010000
    words = list(exeinfo.decode_words(_code(_bss_loop_words()), base))
    result = exeinfo.find_bss_clear(words)
    assert result is not None
    assert result.start == 0x80020000
    assert result.end == 0x80020020


def test_find_bss_clear_rejects_store_without_increment():
    """A zero-store followed by something that isn't a self-increment of the base register must
    not be mistaken for a clear loop, even though a later sltu/branch still "compares" it."""
    base = 0x80010000
    words_list = [
        _lui(_V0, 0x8002), _addiu(_V0, _V0, 0),
        _lui(_V1, 0x8002), _addiu(_V1, _V1, 0x20),
        _sw(_ZERO, 0, _V0),
        _ori(_T0, _T0, 1),  # not an increment of v0 -- breaks the loop shape
        _sltu(_AT, _V0, _V1),
        _bne(_AT, _ZERO, -4),
        _NOP,
    ]
    words = list(exeinfo.decode_words(_code(words_list), base))
    assert exeinfo.find_bss_clear(words) is None


def test_find_bss_clear_rejects_forward_branch():
    """A store + increment + compare that DOESN'T branch back to the store isn't a loop."""
    base = 0x80010000
    words = list(exeinfo.decode_words(_code(_bss_loop_words(branch_offset_words=0)), base))
    assert exeinfo.find_bss_clear(words) is None


def test_find_bss_clear_ignores_clobbered_register():
    """v1 is overwritten by an untracked instruction after being loaded, so the compare's second
    operand is no longer a known constant -- the clear loop must not be reported using a stale
    value for v1."""
    base = 0x80010000
    words = list(exeinfo.decode_words(_code(_bss_loop_words(corrupt_v1=True)), base))
    assert exeinfo.find_bss_clear(words) is None


def test_find_bss_clear_rejects_zero_stride():
    """An increment of 0 never advances the pointer -- not a clear loop, whatever the compare says."""
    base = 0x80010000
    words = list(exeinfo.decode_words(_code(_bss_loop_words(stride=0)), base))
    assert exeinfo.find_bss_clear(words) is None


def test_find_bss_clear_rejects_double_word_stride():
    """An increment of 8 skips every other word instead of clearing one `sw` at a time."""
    base = 0x80010000
    words = list(exeinfo.decode_words(_code(_bss_loop_words(stride=8)), base))
    assert exeinfo.find_bss_clear(words) is None


def test_find_bss_clear_rejects_inverted_branch():
    """`beqz` after the `sltu` branches while base>=end (the compare is false) -- that's the
    opposite of an ascending clear loop, even though it still targets the store exactly."""
    base = 0x80010000
    words = list(exeinfo.decode_words(_code(_bss_loop_words(inverted_branch=True)), base))
    assert exeinfo.find_bss_clear(words) is None


def test_find_code_data_boundary_requires_every_window_above_threshold():
    """The boundary must be the first run where *every* window in the lookahead individually
    exceeds the threshold, not just their average -- an average over W1..W3 below (fractions
    0.0, 1.0, 1.0) exceeds 40% even though W1 is itself all-valid code."""
    base = 0x80010000
    window_bytes = 16  # 4 words/window
    INVALID = 1  # confirmed non-decodable by rabbitizer in exploration
    VALID = 0  # nop

    def window(invalid_count):
        return [INVALID] * invalid_count + [VALID] * (4 - invalid_count)

    windows = [window(0), window(0), window(4), window(4), window(0), window(3), window(3), window(3)]
    code = _code([w for win in windows for w in win])

    naive_avg = sum(sum(1 for w in win if w == INVALID) / len(win) for win in windows[1:4]) / 3
    assert naive_avg > 0.4  # an average-based check would (wrongly) trigger inside W1..W3

    result = exeinfo.find_code_data_boundary(code, base, window_bytes=window_bytes, lookahead=3,
                                              threshold=0.4)
    assert result is not None
    assert result.vaddr == base + 5 * window_bytes  # W5: the first run where every window qualifies


def test_find_code_data_boundary_none_when_never_sustained():
    base = 0x80010000
    code = _code([1, 0, 0, 0] * 6)  # every window is 25% invalid; never above threshold at all
    result = exeinfo.find_code_data_boundary(code, base, window_bytes=16, lookahead=3, threshold=0.4)
    assert result is None


def _lw(rt, imm, rs):
    return (0x23 << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


_GP = 28


def test_analyze_exe_gp_access_headline_excludes_library_range(tmp_path):
    """The headline gp-relative-access count must come only from game .text ([t_addr, pc0)), not
    from the heuristic library range -- a gp-relative access placed after crt0's gp setup (in
    "library" code) must show up only in gp_access_library, never in gp_access or its count."""
    t_addr = 0x80010000
    game_words = [_lw(_V0, 0x8, _GP)]  # one gp-relative access in game .text
    entry_words = [_lui(_GP, 0x8002), _addiu(_GP, _GP, 0), _lw(_V1, 0x20, _GP)]  # crt0 gp setup + 1 lib access
    window0 = game_words + entry_words + [_NOP] * (128 - len(game_words) - len(entry_words))
    invalid_filler = [1] * (128 * 20)  # 20 full 0x200-byte windows, all undecodable
    words = window0 + invalid_filler
    pc0 = t_addr + len(game_words) * 4

    code = _code(words)
    data = make_header(pc0=pc0, gp0=0, t_addr=t_addr, t_size=len(code), total_size=exeinfo.HEADER_SIZE) + code
    path = tmp_path / "SYNTH.EXE"
    path.write_bytes(data)

    analysis = exeinfo.analyze_exe(path)
    assert analysis.game_text == (t_addr, pc0)
    assert analysis.library_text is not None and analysis.library_text[0] == pc0

    assert analysis.gp_access is not None
    assert analysis.gp_access.count == 1
    assert analysis.gp_access.min_offset == 0x8

    assert analysis.gp_access_library is not None
    assert analysis.gp_access_library.count == 1
    assert analysis.gp_access_library.min_offset == 0x20
