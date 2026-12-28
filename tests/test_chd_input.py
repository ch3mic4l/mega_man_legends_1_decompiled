"""CHD decoding through the production sector interface, using only generated disc bytes.

chdman is optional: never install it for these tests. The real-disc check is separately gated on the user's files.
"""
import os
import random
import struct
import zlib
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]


def run(*args, **kwargs):
    result = subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=180, **kwargs)
    assert result.returncode == 0, result.stdout + result.stderr
    return result.stdout


@pytest.fixture(scope="module")
def checker(tmp_path_factory):
    work = tmp_path_factory.mktemp("chd-reader")
    build = work / "libchdr"
    sanitize = os.environ.get("MML_PBP_SAN") == "1"
    flags = ["-no-pie", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"] if sanitize else []
    run(sys.executable, ROOT / "tools/pc/build_libchdr.py", "--build", build, *(["--sanitize"] if sanitize else []), "-j", "4", cwd=ROOT)
    sys.path.insert(0, str(ROOT / "tools/pc"))
    from build_libchdr import ARCHIVES
    program = work / "pc_chdcheck"
    run("gcc", *flags, "-std=gnu17", "-O2", "-Wall", "-Wextra", "-Werror", "-DVERSION_PC", "-DNON_MATCHING",
        "-Iinclude", "-Isrc/pc/cd", "-Itools/libchdr/include", "tools/pc/chd_check.c", "src/pc/cd/cd_image.c", "src/pc/cd/cd_pbp.c",
        "src/pc/cd/sha1.c", *[build / name for name in ARCHIVES], "-lm", "-o", program, cwd=ROOT)
    return program


def frames(count, seed=0):
    # Deliberately asymmetric bytes expose both frame stride errors and CDDA byte swapping.
    return b"".join(bytes((seed + i * 17 + j * 13 + j // 97) & 255 for j in range(2352)) for i in range(count))


def create(tmp_path, payload, tracks, codec):
    chdman = shutil.which("chdman")
    if not chdman:
        pytest.skip("chdman is not installed (no package installation)")
    (tmp_path / "disc.bin").write_bytes(payload)
    cue = tmp_path / "disc.cue"
    cue.write_text('FILE "disc.bin" BINARY\n' + tracks)
    chd = tmp_path / "disc.chd"
    run(chdman, "createcd", "-i", cue, "-o", chd, "-c", codec, "-np", "1")
    run(chdman, "verify", "-i", chd)
    return chd, cue


@pytest.mark.parametrize("codec", ["cdlz", "cdzl", "cdfl", "none"])
def test_raw_frames_and_hunk_boundaries(checker, tmp_path, codec):
    chd, cue = create(tmp_path, frames(19), "TRACK 01 MODE2/2352\nINDEX 01 00:00:00\n", codec)
    output = run(checker, chd, cue)
    assert "track 1: 19 sectors, byte equality and SHA-1 equality" in output
    assert "PASS: 19 sectors" in output
    # CHD magic detection also works with an arbitrary extension.
    renamed = chd.with_suffix(".image")
    chd.rename(renamed)
    assert "PASS: 19 sectors" in run(checker, renamed, cue)


def test_track_padding_and_audio_endianness(checker, tmp_path):
    payload = frames(101) + frames(87, seed=89)
    chd, _ = create(tmp_path, payload, "TRACK 01 MODE2/2352\nINDEX 01 00:00:00\n"
                     "TRACK 02 AUDIO\nINDEX 01 00:01:26\n", "cdlz,cdzl,cdfl")
    output = run(checker, chd, "--raw", tmp_path / "disc.bin")
    assert "track 1: 101 sectors" in output
    assert "track 2: 87 sectors" in output
    assert "PASS: 188 sectors" in output


def test_stored_pregap(checker, tmp_path):
    chd, _ = create(tmp_path, frames(188), "TRACK 01 MODE2/2352\nINDEX 01 00:00:00\n"
                     "TRACK 02 AUDIO\nINDEX 00 00:01:26\nINDEX 01 00:01:31\n", "cdlz")
    assert "PASS: 188 sectors" in run(checker, chd, "--raw", tmp_path / "disc.bin")


def test_generated_gaps(checker, tmp_path):
    payload = frames(101) + frames(87, seed=89)
    chd, _ = create(tmp_path, payload, "TRACK 01 MODE2/2352\nINDEX 01 00:00:00\n"
                     "TRACK 02 AUDIO\nPREGAP 00:00:05\nINDEX 01 00:01:26\nPOSTGAP 00:00:03\n", "cdlz")
    reference = tmp_path / "with-gaps.bin"
    reference.write_bytes(payload[:101 * 2352] + bytes(5 * 2352) + payload[101 * 2352:] + bytes(3 * 2352))
    assert "PASS: 196 sectors" in run(checker, chd, "--raw", reference)


DATA_TRACK = "TRACK 01 MODE2/2352\nINDEX 01 00:00:00\n"


@pytest.mark.parametrize("split", [False, True])
@pytest.mark.parametrize("gap", ["stored", "generated", "none"])
def test_cue_tracks(checker, tmp_path, split, gap):
    data, audio = frames(101), frames(87, 89)
    raw = tmp_path / "reference.bin"
    expand = gap == "generated"
    raw.write_bytes(data + bytes(5 * 2352 * expand) + audio + bytes(3 * 2352 * expand))
    (tmp_path / "data.bin").write_bytes(data if split else data + audio)
    sheet = "FILE data.bin BINARY\n" + DATA_TRACK
    if split:
        (tmp_path / "café [02].bin").write_bytes(audio)
        sheet += 'FILE "café [02].bin" BINARY\n'
    sheet += "TRACK 02 AUDIO\n"
    if gap == "stored":
        sheet += "INDEX 00 " + ("00:00:00" if split else "00:01:26") + "\n"
        sheet += "INDEX 01 " + ("00:00:05" if split else "00:01:31") + "\n"
    else:
        if expand:
            sheet += "PREGAP 00:00:05\n"
        sheet += "INDEX 01 " + ("00:00:00" if split else "00:01:26") + "\n"
        if expand:
            sheet += "POSTGAP 00:00:03\n"
    cue = tmp_path / "mixed.cue"
    cue.write_text(sheet, encoding="utf-8")
    output = run(checker, cue, "--raw", raw)
    assert "track 1: 101 sectors" in output
    assert f"track 2: {95 if expand else 87} sectors" in output
    assert f"PASS: {196 if expand else 188} sectors" in output
    if shutil.which("chdman"):
        # Encode the contiguous equivalent, independent of the split file's offsets.
        layout = {"stored": "INDEX 00 00:01:26\nINDEX 01 00:01:31\n",
                  "generated": "PREGAP 00:00:05\nINDEX 01 00:01:26\nPOSTGAP 00:00:03\n",
                  "none": "INDEX 01 00:01:26\n"}[gap]
        chd, _ = create(tmp_path, data + audio, DATA_TRACK + "TRACK 02 AUDIO\n" + layout, "cdlz")
        assert f"PASS: {196 if expand else 188} sectors" in run(checker, cue, chd)


@pytest.mark.parametrize("length", [None, 0, 2351, 2352, 5 * 2352])
def test_optional_audio(checker, tmp_path, length):
    data = tmp_path / "data.bin"
    data.write_bytes(frames(7))
    cue = tmp_path / "split.cue"
    cue.write_text("FILE data.bin BINARY\n" + DATA_TRACK +
                   "FILE missing.bin BINARY\nTRACK 02 AUDIO\nINDEX 00 00:00:00\nINDEX 01 00:00:05\n")
    if length is not None:
        (tmp_path / "missing.bin").write_bytes(bytes(length))
    p = subprocess.run([checker, cue, "--raw", data], capture_output=True, text=True, check=True)
    assert "PASS: 7 sectors" in p.stdout and "missing.bin" in p.stderr and "audio" in p.stderr


def test_cue_offsets_and_limits(checker, tmp_path):
    raw = tmp_path / "raw.bin"
    raw.write_bytes(frames(99))
    (tmp_path / "data.bin").write_bytes(bytes(4 * 2352) + frames(1))
    (tmp_path / "more.bin").write_bytes(bytes(2 * 2352) + frames(99)[2352:])
    cue = tmp_path / "many.cue"
    sheet = ("FILE data.bin BINARY\nTRACK 01 MODE2/2352\nINDEX 00 00:00:01\nINDEX 01 00:00:04\n"
             "FILE more.bin BINARY\n")
    for i in range(2, 100):
        sheet += f"TRACK {i:02} AUDIO\nINDEX 01 00:{i // 75:02}:{i % 75:02}\n"
    cue.write_text(sheet)
    output = run(checker, cue, "--raw", raw)
    assert "track 99: 1 sectors" in output and "PASS: 99 sectors" in output
    cue.write_text(sheet + "TRACK 100 AUDIO\nINDEX 01 00:01:25\n")
    p = subprocess.run([checker, cue, "--raw", raw], capture_output=True, text=True)
    assert p.returncode == 1 and "more than 99 tracks" in p.stderr
    cue.write_text(sheet)
    (tmp_path / "data.bin").write_bytes(bytes(4 * 2352))
    p = subprocess.run([checker, cue, "--raw", raw], capture_output=True, text=True)
    assert p.returncode == 1 and 'Track 1 BIN is too short for the CUE.\ndata.bin' in p.stderr


def test_missing_and_malformed_chd_fail(checker, tmp_path):
    for name, content in (("bad.chd", b"MComprHD" + b"\0" * 128), ("missing.chd", None)):
        path = tmp_path / name
        if content is not None:
            path.write_bytes(content)
        result = subprocess.run([checker, path, "--raw", tmp_path / "unused.bin"], capture_output=True, text=True)
        assert result.returncode != 0
        assert "CHD:" in result.stderr


@pytest.mark.parametrize("count", ["4294967296", "9999999999999999999999999999999", "-1"])
def test_invalid_metadata_numbers(checker, tmp_path, count):
    chd, _ = create(tmp_path, frames(19), "TRACK 01 MODE2/2352\nINDEX 01 00:00:00\n", "none")
    metadata = f"TRACK:1 TYPE:MODE2_RAW SUBTYPE:NONE FRAMES:{count} PREGAP:0 PGTYPE:MODE2_RAW PGSUB:NONE POSTGAP:0"
    run(shutil.which("chdman"), "addmeta", "-i", chd, "-t", "CHT2", "-ix", "0", "-vt", metadata)
    result = subprocess.run([checker, chd, "--raw", tmp_path / "disc.bin"], capture_output=True, text=True)
    assert result.returncode != 0
    assert "CHD: track 1:" in result.stderr


def test_real_disc_when_present(checker):
    chd, cue = ROOT / "disks/us/MEGAMAN_LEGENDS.chd", ROOT / "disks/us/MML.cue"
    if not chd.is_file() or not cue.is_file():
        pytest.skip("user's CHD and extracted CUE are not both present")
    assert "pc-chdcheck: PASS:" in run(checker, chd, cue)


def test_runner_disc_selection(tmp_path):
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import game_run
    config = tmp_path / "config"
    config.mkdir()
    shutil.copy(ROOT / "config/disc.us.yaml", config / "disc.us.yaml")
    disc = tmp_path / "disks/us"
    disc.mkdir(parents=True)
    chd = disc / "MEGAMAN_LEGENDS.chd"
    chd.touch()
    assert game_run.disc_args(None, [], tmp_path)[:2] == ["--chd", str(chd)]
    cue = disc / "MML.cue"
    cue.touch()
    assert game_run.disc_args(None, [], tmp_path)[:2] == ["--cue", str(cue)]
    explicit = tmp_path / "explicit.chd"
    explicit.touch()
    assert game_run.disc_args(None, [], tmp_path, chd="explicit.chd")[:2] == ["--chd", str(explicit)]
    assert "--cue" not in game_run.disc_args(None, ["--chd", "chosen.chd"], tmp_path)
    cue.unlink()
    with pytest.raises(game_run.SetupError):
        game_run.disc_args(game_run.DEFAULT_CUE, [], tmp_path)


def test_runner_rung_view_hint_needs_fncov(tmp_path):
    """A fresh clone has no Redux function-coverage JSON: the runner's last line must not send it to closure.py --report."""
    sys.path.insert(0, str(ROOT / "tools/pc"))
    import game_run
    log = tmp_path / "build/pc/pc_game.log"
    assert game_run.output_line(log, tmp_path) == "pc-game: output in build/pc/pc_game.log"
    fncov = tmp_path / game_run.FNCOV_DEFAULT
    fncov.parent.mkdir(parents=True)
    fncov.write_text("{}")
    line = game_run.output_line(log, tmp_path)
    assert "`.venv/bin/python tools/pc/closure.py --report --log build/pc/pc_game.log`" in line
    # The printed command names the real script and the venv interpreter the guide's setup creates.
    interp, script = game_run.CLOSURE_CMD.split()
    assert interp == ".venv/bin/python" and (ROOT / script).is_file()
    # A log path with a space is quoted, so the command still runs as printed.
    spaced = tmp_path / "build/pc/my run.log"
    assert "--log 'build/pc/my run.log'`" in game_run.output_line(spaced, tmp_path)


def pbp_image(raw, stored=1):
    """Invented 33-sector disc, padding the last deflate block. Store the middle block (stored=None: deflate all three)."""
    psar = 80
    image = bytearray(psar + 0x100000)
    struct.pack_into("<4sI8I", image, 0, b"\0PBP", 0x10000, *([40] * 7), psar)
    image[psar:psar + 12] = b"PSISOIMG0000"
    for i, (point, msf) in enumerate([(0xa0, (1, 32, 0)), (0xa1, (1, 0, 0)),
                                      (0xa2, (0, 0, 0x33)), (1, (0, 2, 0))]):
        struct.pack_into("10B", image, psar + 2048 + 10*i, 0x41, 0, point, 0, 0, 0, 0, *msf)
    for i in range(3):
        block = raw[i*37632:(i+1)*37632].ljust(37632, b"\0")
        if i != stored:
            compressor = zlib.compressobj(wbits=-15)
            block = compressor.compress(block) + compressor.flush()
        struct.pack_into("<IH", image, psar + 16384 + 32*i, len(image) - psar - 1048576, len(block))
        image.extend(block)
    return image


def test_pbp_blocks(checker, tmp_path):
    raw = frames(33)
    ref = tmp_path / "ref.bin"
    ref.write_bytes(raw)
    path = tmp_path / "renamed.chd"
    path.write_bytes(pbp_image(raw))
    assert "track 1: 33 sectors, byte equality and SHA-1 equality" in run(checker, path, "--raw", ref)


@pytest.mark.parametrize("a2", [0, 0x10, 0x32, 0x48])
def test_pbp_full_blocks(checker, tmp_path, a2):
    raw = frames(33)
    image = pbp_image(raw)
    image[80 + 2048 + 29] = a2
    path, ref = tmp_path / "full.pbp", tmp_path / "full.bin"
    path.write_bytes(image)
    ref.write_bytes(raw + bytes(15 * 2352))
    assert "track 1: 48 sectors, byte equality and SHA-1 equality" in run(checker, path, "--raw", ref)


@pytest.mark.parametrize("frame,sectors", [(0x33, 33), (0x48, 48)])
def test_pbp_absolute_lead_out(checker, tmp_path, frame, sectors):
    raw = frames(33, seed=41)
    image = pbp_image(raw)
    image[80 + 2048 + 28:80 + 2048 + 30] = bytes([2, frame])
    path, ref = tmp_path / "absolute.pbp", tmp_path / "absolute.bin"
    path.write_bytes(image)
    ref.write_bytes(raw.ljust(sectors * 2352, b"\0"))
    assert f"track 1: {sectors} sectors, byte equality and SHA-1 equality" in run(checker, path, "--raw", ref)


def test_pbp_single_title(checker, tmp_path):
    raw = frames(33)
    image = pbp_image(raw)
    image[80:80] = bytes(0x8000)
    image[80:96] = b"PSTITLEIMG000000"
    struct.pack_into("<I", image, 80 + 0x200, 0x8000)
    path, ref = tmp_path / "title.pbp", tmp_path / "title.bin"
    path.write_bytes(image)
    ref.write_bytes(raw)
    assert "track 1: 33 sectors, byte equality and SHA-1 equality" in run(checker, path, "--raw", ref)


def test_pbp_damage(checker, tmp_path):
    raw = frames(33)
    ref = tmp_path / "ref.bin"
    ref.write_bytes(raw)
    path = tmp_path / "bad.pbp"
    original = pbp_image(raw)
    index, toc, data = 80 + 16384, 80 + 2048, 80 + 1048576

    def refused(image, reason):
        path.write_bytes(image)
        p = subprocess.run([checker, path, "--raw", ref], capture_output=True, text=True, timeout=10)
        assert p.returncode == 1 and reason in p.stderr, (p.returncode, p.stderr)
        if reason in ("encrypted", "damaged compressed"):
            assert "Use a CHD or CUE instead." in p.stderr
        if reason == "damaged compressed":
            assert "compression the game cannot read" in p.stderr
        assert "Sanitizer" not in p.stderr and "runtime error" not in p.stderr, p.stderr

    for cut, reason in [(39, "header"), (81, "disc section"), (data-1, "incomplete disc"), (-1, "block offset")]:
        refused(original[:cut], reason)
    for pos, value, reason in [
        (0, b"fake", "header"), (8, b"\x00", "section offsets"), (36, b"\xff"*4, "section offsets"),
        (80, b"PSTITLEIMG", "invalid disc offset"), (80, b"\0PGD", "encrypted"), (80, b"X", "unrecognized"),
        (80+1024, b"\0PGD", "encrypted"), (toc, b"\0PGD", "encrypted"),
        (toc+17, b"\2", "one data track"), (toc+30, b"\1", "one data track"),
        (toc+38, b"\3", "one data track"), (toc+27, b"\xfa", "lead-out"),
        (toc+28, b"\x60", "lead-out"), (toc+29, b"\x75", "lead-out"),
        (toc+29, b"\x49", "lead-out extends beyond"),
        (toc+28, b"\x02\x32", "lead-out extends beyond"),
        (toc+28, b"\x02\x49", "lead-out extends beyond"),
        (index, bytes(96), "empty block index"), (index+32, bytes(32), "block offset"),
        (index+64, bytes(32), "lead-out extends beyond"),
        (index+96, b"\1", "block offset"), (data-28, b"\1", "block offset"),
        (toc+29, b"\x34", "reference size"), (index+32, b"\xff"*4, "block offset"),
        (index+4, b"\xff\xff", "block offset"), (index+36, b"\0\0", "block offset"),
        (data, b"\xff", "damaged compressed"),
    ]:
        damaged = original.copy()
        damaged[pos:pos+len(value)] = value
        refused(damaged, reason)

    title = original.copy()
    title[80:80] = bytes(0x8000)
    title[80:96] = b"PSTITLEIMG000000"
    slots = 80 + 0x200
    refused(title[:slots+19], "incomplete disc list")
    for offset in (0x213, len(title)-80-11, 0xffffffff):
        struct.pack_into("<I", title, slots, offset)
        refused(title, "invalid disc offset")
    title[slots:slots+4] = b"\0PGD"
    refused(title, "encrypted")
    struct.pack_into("<I", title, slots, 0x8000)
    for slot in range(1, 5):
        extra = title.copy()
        struct.pack_into("<I", extra, slots + slot*4, 0x180000)
        refused(extra, "multiple discs")
    title[80+0x8000:80+0x8000+10] = b"PSTITLEIMG"
    refused(title, "unrecognized")

    # Shortening the final stream can leave all spans valid. The inflater must reject it.
    # A stored byte has no checksum,
    # so the independent raw comparison must catch its corruption instead.
    rng = random.Random(720)
    middle = data + struct.unpack_from("<I", original, index+32)[0]
    for i in range(96):
        damaged = original.copy()
        if i % 2:
            pos = middle + rng.randrange(37632)
            reason = "mismatch track 1 LBA"
        else:
            pos = index + 32*rng.randrange(3) + rng.randrange(6)
            reason = "block offset"
        damaged[pos] ^= 1 << rng.randrange(8)
        if index + 68 <= pos < index + 70 and 0 < struct.unpack_from("<H", damaged, index + 68)[0] < len(original) - middle - 37632:
            reason = "damaged compressed"
        refused(damaged, reason)
