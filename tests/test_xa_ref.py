"""tools/pc/xa_ref.py on hand-built vectors: no game data (M6 exit test 4; docs/pc-port/cd-layer.md, "CD layer", "XA"). Every expected value is
derived by hand from psx-spx's formulas (the same hand values the C test, src/pc/xatest/xatest.c, uses where the cases coincide)."""
import struct
import sys
import wave
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import xa_ref  # noqa: E402

MONO4, STEREO4, MONO8, STEREO8 = 0x00, 0x01, 0x10, 0x11     # coding bytes at 37800 Hz
RATE_18900 = 0x04


def raw_sector(file=1, channel=0, submode=0x64, coding=MONO4, mode=2, group=None):
    """A raw 2352-byte sector whose 18 sound groups are `group(g)` (128 bytes each; default zero)."""
    raw = bytearray(xa_ref.SECTOR)
    raw[0:12] = b"\x00" + b"\xff" * 10 + b"\x00"
    raw[xa_ref.OFF_MODE] = mode
    raw[xa_ref.OFF_SUB:xa_ref.OFF_SUB + 4] = bytes([file, channel, submode, coding])
    raw[xa_ref.OFF_SUB + 4:xa_ref.OFF_SUB + 8] = bytes([file, channel, submode, coding])
    for g in range(xa_ref.GROUPS):
        body = group(g) if group else bytes(128)
        raw[xa_ref.DATA_OFFSET + g * 128:xa_ref.DATA_OFFSET + (g + 1) * 128] = body
    return bytes(raw)


def sound_group(headers, word):
    """A group: the eight header bytes (and their copies), every one of the 28 data words = `word`."""
    h = bytes(headers) + bytes(8 - len(headers))
    return h[0:4] + h[0:4] + h[4:8] + h[4:8] + struct.pack("<I", word) * 28


def unit(header, samples, bits):
    """decode_unit's result on `samples` from a zero history."""
    return xa_ref.decode_unit(header, samples, bits, 0, 0)


# ---- one unit ------------------------------------------------------------------------------------------------------------------

def test_shifts_of_the_4bit_units():
    t = [1, -1, 7, -8] + [0] * 24
    assert unit(0x0C, t, 4)[0][:4] == [1, -1, 7, -8]                       # shift 12: t << 12 >> 12
    assert unit(0x00, t, 4)[0][:4] == [4096, -4096, 28672, -32768]         # shift 0: t << 12
    assert unit(0x0B, t, 4)[0][:4] == [2, -2, 14, -16]                     # shift 11
    for bad in (13, 14, 15):                                               # reserved 13..15 act as 9: t << 12 >> 9 = t * 8
        assert unit(bad, t, 4)[0][:4] == [8, -8, 56, -64]


def test_shifts_of_the_8bit_units():
    t = [1, -1, 100, -128] + [0] * 24
    assert unit(0x08, t, 8)[0][:4] == [1, -1, 100, -128]                   # t << 8 >> 8
    assert unit(0x00, t, 8)[0][:4] == [256, -256, 25600, -32768]
    assert unit(0x0F, t, 8)[0][:4] == [(x << 8) >> 9 for x in t[:4]]


@pytest.mark.parametrize("filt, expect", [
    (1, [64, 60, 56, 53, 50, 47]),                  # (old*60 + 32) >> 6: 3872>>6, 3632>>6, 3392>>6, 3212>>6, 3032>>6
    (2, [64, 115, 155, 185, 206, 220]),             # 64*115+32 >> 6 = 115; 115*115 - 64*52 + 32 >> 6 = 155; ...
    (3, [64, 98, 95, 61, 12, -34]),                 # 64*98+32 >> 6 = 98; 98*98 - 64*55 + 32 >> 6 = 95; ...
])
def test_the_filters(filt, expect):
    out = unit(0x08 | (filt << 4), [64] + [0] * 27, 8)[0]
    assert out[:6] == expect


def test_filter_0_has_no_history():
    out = unit(0x08, [64, 0, 0], 8)[0]
    assert out[:3] == [64, 0, 0]


def test_the_division_by_64_is_a_floor():
    # old = -1, filter 1: (-1*60 + 32) >> 6 = -28 >> 6 = -1 (a truncating division would give 0)
    out = unit(0x18, [-1, 0, 0], 8)[0]
    assert out[:3] == [-1, -1, -1]


def test_clamping_at_both_ends():
    out = unit(0x30, [7, 7, 7] + [0] * 25, 4)[0]        # filter 3, shift 0: 28672, then 28672 + 43904 -> 32767
    assert out[:3] == [28672, 32767, 32767]
    out = unit(0x30, [-8, -8] + [0] * 26, 4)[0]
    assert out[:2] == [-32768, -32768]


# ---- one sector ------------------------------------------------------------------------------------------------------------------

def decode(raw, state=None):
    return xa_ref.decode_sector(raw, state or xa_ref.StreamState())


def test_the_nibble_positions_and_mono_layout():
    word = 0x87654321                                  # nibble k of every word is k + 1; nibble 7 is 8 = -8
    r = decode(raw_sector(group=lambda g: sound_group([0x0C] * 8, word)))
    coding, channels, rate, pcm = r
    assert (coding, channels, rate) == (MONO4, 1, 37800) and len(pcm) == 18 * 224 == 4032
    for g in range(18):
        for k, v in enumerate([1, 2, 3, 4, 5, 6, 7, -8]):
            assert pcm[g * 224 + k * 28:g * 224 + (k + 1) * 28] == [v] * 28


def test_the_stereo_layout_alternates_left_and_right_units():
    word = 0x87654321
    coding, channels, rate, pcm = decode(raw_sector(coding=STEREO4 | RATE_18900, group=lambda g: sound_group([0x0C] * 8, word)))
    assert (channels, rate) == (2, 18900) and len(pcm) == 4032
    left = [1] * 28 + [3] * 28 + [5] * 28 + [7] * 28
    right = [2] * 28 + [4] * 28 + [6] * 28 + [-8] * 28
    for g in range(18):
        grp = pcm[g * 224:(g + 1) * 224]
        assert grp[0::2] == left and grp[1::2] == right


def test_the_8bit_layouts():
    word = 0x04030201                                  # byte k is k + 1
    hdr = [0x08] * 4
    _, ch, _, mono = decode(raw_sector(coding=MONO8, group=lambda g: sound_group(hdr, word)))
    assert ch == 1 and len(mono) == 2016
    for g in range(18):
        for k in range(4):
            assert mono[g * 112 + k * 28:g * 112 + (k + 1) * 28] == [k + 1] * 28
    _, ch, _, st = decode(raw_sector(coding=STEREO8, group=lambda g: sound_group(hdr, word)))
    assert ch == 2 and len(st) == 2016
    for g in range(18):
        grp = st[g * 112:(g + 1) * 112]
        assert grp[0::2] == [1] * 28 + [3] * 28 and grp[1::2] == [2] * 28 + [4] * 28


def test_each_unit_uses_its_own_header_byte_and_the_copies_are_not_read():
    # unit k has shift 12 - k (4-bit): every nibble is 1 -> 1 << k
    hdr = [0x0C - k for k in range(8)]
    group = sound_group(hdr, 0x11111111)
    group = bytes([0xFF] * 4) + group[4:12] + bytes([0xFF] * 4) + group[16:]     # garbage in the copy bytes 0..3 and 12..15
    pcm = decode(raw_sector(group=lambda g: group))[3]
    for k in range(8):
        assert pcm[k * 28:(k + 1) * 28] == [1 << k] * 28


def test_the_history_runs_across_units_groups_and_sectors_per_channel():
    def one_pulse(g):                                   # 8-bit mono, filter 1, shift 8; only unit 0 of group 0 has data: its first word
        body = bytearray(sound_group([0x18] * 4, 0))
        if g == 0:
            body[16:20] = bytes([64, 0, 0, 0])
        return bytes(body)
    st = xa_ref.StreamState()
    pcm = decode(raw_sector(coding=MONO8, group=one_pulse), st)[3]
    x, expect = 64, []
    for i in range(28):                                 # the decay of unit 0, then unit 1 continues it with t = 0, and so on
        expect.append(x)
        x = (x * 60 + 32) >> 6
    assert pcm[:28] == expect
    assert pcm[28] == (expect[-1] * 60 + 32) >> 6       # unit 1 starts from unit 0's old
    again = decode(raw_sector(coding=MONO8, group=lambda g: sound_group([0x18] * 4, 0)), st)[3]
    assert again[0] == (pcm[-1] * 60 + 32) >> 6         # the next sector of the same stream starts from the last sample
    fresh = decode(raw_sector(coding=MONO8, group=lambda g: sound_group([0x18] * 4, 0)))[3]
    assert fresh[0] == 0 and again[0] != 0
    # stereo: left and right keep separate histories (the right's first sample must not see the left's)
    pulse = lambda g: sound_group([0x18] * 4, 0x00000040 if g == 0 else 0)                          # noqa: E731
    s = decode(raw_sector(coding=STEREO8, group=pulse))[3]
    assert s[0] == 64 and s[1] == 0 and s[2] == 124 and s[3] == 0                 # every word is 0x40: 64, then 64 + (64*60+32 >> 6) = 124; the right stays 0


def test_a_change_of_file_channel_or_coding_zeroes_the_history():
    st = xa_ref.StreamState()
    loud = lambda g: sound_group([0x18] * 4, 0x40404040)                                            # noqa: E731
    quiet = lambda g: sound_group([0x18] * 4, 0)                                                    # noqa: E731
    decode(raw_sector(coding=MONO8, group=loud), st)
    assert decode(raw_sector(coding=MONO8, group=quiet), st)[3][0] != 0          # carried
    decode(raw_sector(coding=MONO8, group=loud), st)
    assert decode(raw_sector(coding=MONO8, channel=1, group=quiet), st)[3][0] == 0
    decode(raw_sector(coding=MONO8, group=loud), st)
    assert decode(raw_sector(coding=MONO8, file=2, group=quiet), st)[3][0] == 0
    decode(raw_sector(coding=MONO8, group=loud), st)
    assert decode(raw_sector(coding=MONO8 | RATE_18900, group=quiet), st)[3][0] == 0


def test_end_of_file_and_record_sectors_decode_like_any_other():
    st = xa_ref.StreamState()
    loud = lambda g: sound_group([0x18] * 4, 0x40404040)                                            # noqa: E731
    quiet = lambda g: sound_group([0x18] * 4, 0)                                                    # noqa: E731
    decode(raw_sector(coding=MONO8, group=loud), st)
    assert decode(raw_sector(coding=MONO8, submode=0xE4, group=quiet), st)[3][0] != 0              # EOF + EOR: no reset


def test_reserved_coding_bytes_are_skipped_and_leave_the_state_alone():
    st = xa_ref.StreamState()
    decode(raw_sector(coding=MONO8, group=lambda g: sound_group([0x18] * 4, 0x40404040)), st)
    hist = [list(h) for h in st.hist]
    for coding in (0x02, 0x03, 0x08, 0x0C, 0x20, 0x30):
        assert xa_ref.coding_format(coding) is None
        assert decode(raw_sector(coding=coding), st) is None
    assert st.hist == hist


def test_coding_format_fields():
    assert xa_ref.coding_format(0x00) == (1, 37800, 4)
    assert xa_ref.coding_format(0x01) == (2, 37800, 4)
    assert xa_ref.coding_format(0x05) == (2, 18900, 4)
    assert xa_ref.coding_format(0x14) == (1, 18900, 8)
    assert xa_ref.coding_format(0x41) == (2, 37800, 4)         # emphasis (bit 6) is not part of the format


# ---- the drive's filter, images, WAV ----------------------------------------------------------------------------------------------

def test_the_audio_test_needs_mode_2_audio_and_real_time():
    assert xa_ref.is_xa_audio(raw_sector())
    assert not xa_ref.is_xa_audio(raw_sector(submode=0x24))        # audio, not real-time
    assert not xa_ref.is_xa_audio(raw_sector(submode=0x48))        # data, real-time
    assert not xa_ref.is_xa_audio(raw_sector(mode=1))


def make_image(tmp_path, sectors):
    (tmp_path / "x.bin").write_bytes(b"".join(sectors))
    (tmp_path / "x.cue").write_text('FILE "x.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    return tmp_path / "x.cue"


def test_the_image_inventory_and_stream_selection(tmp_path):
    loud = lambda g: sound_group([0x18] * 4, 0x40404040)                                            # noqa: E731
    secs = [raw_sector(file=1, channel=1, coding=MONO8, group=loud),
            raw_sector(file=1, channel=2, coding=MONO8, group=loud),
            raw_sector(file=1, channel=1, coding=MONO8, group=loud),
            raw_sector(file=1, channel=1, submode=0x08, coding=MONO8),       # data sector of the same file/channel: not audio
            raw_sector(file=1, channel=1, coding=0x02)]                      # reserved coding
    img = xa_ref.Image(make_image(tmp_path, secs))
    try:
        streams, other = xa_ref.inventory(img, 0, 5)
        assert streams[(1, 1)]["sectors"] == 3 and streams[(1, 2)]["sectors"] == 1 and other["sectors"] == 1
        assert streams[(1, 1)]["codings"] == {MONO8: 2, 0x02: 1}
        pcm, info, skipped = xa_ref.decode_stream(img, 0, 5, 1, 1)
        assert len(info) == 2 and skipped == 1 and len(pcm) == 2 * 2016 * 2
        # the second sector of channel 1 continues the first (carried history), unlike a fresh decode of it
        second = xa_ref.decode_sector(secs[2], xa_ref.StreamState())[3]
        assert list(struct.unpack(f"<{2 * 2016}h", pcm))[2016:] != second
        with pytest.raises(xa_ref.XaError):
            img.read(5)
    finally:
        img.close()


def test_the_image_is_opened_read_only(tmp_path):
    cue = make_image(tmp_path, [raw_sector()])
    (tmp_path / "x.bin").chmod(0o444)
    img = xa_ref.Image(cue)
    assert img.f.mode == "rb"
    img.close()


@pytest.fixture
def repo(tmp_path, monkeypatch):
    """A scratch repository root: xa_ref's outputs must lie under <root>/build."""
    root = tmp_path.resolve() / "repo"
    (root / "build").mkdir(parents=True)
    monkeypatch.setattr(xa_ref, "ROOT", root)
    return root


def decode_args(cue, out, wav=None, lba=0):
    a = ["decode", "--cue", str(cue), "--lba", str(lba), "--count", "1", "--file", "1", "--channel", "0", "--out", str(out)]
    return a + ["--wav", str(wav)] if wav else a


def test_wav_header_and_cli(tmp_path, repo, capsys):
    pcm = struct.pack("<4h", 1, -2, 3, -4)
    xa_ref.write_wav(repo / "build" / "a.wav", pcm, 2, 18900)
    with wave.open(str(repo / "build" / "a.wav")) as w:
        assert (w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getnframes()) == (2, 2, 18900, 2)
        assert w.readframes(2) == pcm
    cue = make_image(tmp_path, [raw_sector(coding=MONO8, group=lambda g: sound_group([0x08] * 4, 0x01010101))])
    assert xa_ref.main(["inventory", "--cue", str(cue), "--lba", "0", "--count", "1"]) == 0
    assert "1 streams, 1 audio sectors" in capsys.readouterr().out
    out = repo / "build" / "o.pcm"
    assert xa_ref.main(decode_args(cue, out, repo / "build" / "o.wav")) == 0
    assert out.read_bytes()[:8] == struct.pack("<4h", 1, 1, 1, 1)
    # a relative destination is relative to the repository root
    assert xa_ref.main(decode_args(cue, "build/rel.pcm")) == 0
    assert (repo / "build" / "rel.pcm").is_file()
    assert xa_ref.main(decode_args(tmp_path / "nope.cue", out)) == 2


def test_cli_refuses_outputs_outside_build(tmp_path, repo, capsys):
    cue = make_image(tmp_path, [raw_sector()])
    outside = tmp_path / "outside.pcm"
    for out, wav in ((outside, None), (repo / "elsewhere.pcm", None), (repo / "build" / ".." / "up.pcm", None), ("../x.pcm", None),
                     (repo / "build" / "ok.pcm", tmp_path / "outside.wav")):
        assert xa_ref.main(decode_args(cue, out, wav)) == 2, (out, wav)
    assert not outside.exists() and not (tmp_path / "outside.wav").exists()
    assert not (repo / "elsewhere.pcm").exists() and not (repo / "up.pcm").exists()
    assert not (repo / "build" / "ok.pcm").exists()        # the wav was refused first: nothing was opened
    assert "not under" in capsys.readouterr().err
    # the wrong kind of file (the input image, a directory that does not exist, the other output's suffix)
    (repo / "build" / "us").mkdir()
    shutil_copy = (repo / "build" / "us" / "MML.bin")
    shutil_copy.write_bytes(b"keep")
    assert xa_ref.main(decode_args(cue, shutil_copy)) == 2
    assert shutil_copy.read_bytes() == b"keep"
    assert xa_ref.main(decode_args(cue, repo / "build" / "nodir" / "o.pcm")) == 2
    assert xa_ref.main(decode_args(cue, repo / "build" / "o.pcm", repo / "build" / "o.pcm")) == 2


def test_cli_never_follows_or_truncates_through_a_symlink(tmp_path, repo):
    cue = make_image(tmp_path, [raw_sector()])
    victim = tmp_path / "victim.pcm"
    victim.write_bytes(b"precious")
    link = repo / "build" / "link.pcm"
    link.symlink_to(victim)
    assert xa_ref.main(decode_args(cue, link)) == 2                         # the destination itself
    (repo / "build" / "d").mkdir()
    (repo / "build" / "dlink").symlink_to(tmp_path)                          # a directory component
    assert xa_ref.main(decode_args(cue, repo / "build" / "dlink" / "o.pcm")) == 2
    wlink = repo / "build" / "wlink.wav"
    wlink.symlink_to(tmp_path / "victim.wav")
    assert xa_ref.main(decode_args(cue, repo / "build" / "ok.pcm", wlink)) == 2
    assert victim.read_bytes() == b"precious" and not (tmp_path / "victim.wav").exists()
    assert not (repo / "build" / "ok.pcm").exists()
    # a dangling link is refused too (O_NOFOLLOW|O_CREAT would otherwise create the target)
    dangling = repo / "build" / "dang.pcm"
    dangling.symlink_to(tmp_path / "created.pcm")
    assert xa_ref.main(decode_args(cue, dangling)) == 2 and not (tmp_path / "created.pcm").exists()
    # a hard link to a file elsewhere is not truncated
    other = tmp_path / "other.pcm"
    other.write_bytes(b"shared")
    (repo / "build" / "hard.pcm").hardlink_to(other)
    assert xa_ref.main(decode_args(cue, repo / "build" / "hard.pcm")) == 2 and other.read_bytes() == b"shared"


def test_open_output_checks_before_it_truncates(tmp_path, repo):
    f = repo / "build" / "t.pcm"
    f.write_bytes(b"old data")
    with xa_ref.open_output(f, ".pcm") as h:
        h.write(b"new")
    assert f.read_bytes() == b"new"
    with pytest.raises(xa_ref.XaError):
        xa_ref.open_output(tmp_path / "x.pcm", ".pcm")
    link = repo / "build" / "l.pcm"
    link.symlink_to(f)
    with pytest.raises(xa_ref.XaError):
        xa_ref.open_output(link, ".pcm")
    assert f.read_bytes() == b"new"
    with pytest.raises(xa_ref.XaError):
        xa_ref.write_wav(tmp_path / "x.wav", b"", 1, 18900)


@pytest.mark.parametrize("target", [".", "docs"])
def test_a_symlinked_build_directory_is_refused(tmp_path, monkeypatch, target):
    """`build -> .` or `build -> docs`: a destination spelled through the target directory passes the resolved-containment check
    but is not lexically under root/build, and root/build itself is a link: exit 2 and nothing written, PCM and WAV alike."""
    root = tmp_path.resolve() / "repo"
    (root / "docs").mkdir(parents=True)
    (root / "build").symlink_to(root / target if target != "." else root)
    monkeypatch.setattr(xa_ref, "ROOT", root)
    cue = make_image(tmp_path, [raw_sector()])
    through = root / target if target != "." else root                      # the same directory, spelled through the target
    for out, wav in ((through / "leak.pcm", None), (root / "build" / "leak.pcm", None),
                     (root / "build" / "ok.pcm", through / "leak.wav"), (root / "build" / "ok.pcm", root / "build" / "leak.wav")):
        assert xa_ref.main(decode_args(cue, out, wav)) == 2, (out, wav)
    for p in (root / "leak.pcm", root / "leak.wav", root / "ok.pcm", root / "docs" / "leak.pcm", root / "docs" / "leak.wav",
              root / "docs" / "ok.pcm"):
        assert not p.exists(), p
    with pytest.raises(xa_ref.XaError):
        xa_ref.write_pcm(through / "leak.pcm", b"x")
    with pytest.raises(xa_ref.XaError):
        xa_ref.write_wav(through / "leak.wav", b"", 1, 18900)
    assert not (through / "leak.pcm").exists() and not (through / "leak.wav").exists()
