"""The PNG writer and the frame output of the video layer (src/pc/gpu/png.c, framedump.c): `build/pc/pc_videotest WORKDIR` writes four
files from synthetic pixels (no game data); they are decoded here with `zlib` only, chunk by chunk (signature, CRCs, IHDR, one IDAT, IEND,
the zlib stream's Adler-32, filter bytes) and compared with the same formulas written independently in Python. Skipped when the
program is not built (`make pc`)."""
import struct
import subprocess
import zlib
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build/pc/pc_videotest"
WORK = ROOT / "build/pc/videotest-work-pytest"

# m7-parpytest1fix (review P2 #1): mergetests runs this file with pytest-xdist (--dist loadgroup); the module fixture `files` runs once per worker against the one WORK directory, where pc_videotest makes and removes the same links (videotest.c), so the tests of this file share
# one xdist_group and run on one worker, one after another, as they did serially.
pytestmark = [pytest.mark.skipif(not PROGRAM.is_file(), reason="build/pc/pc_videotest is not built (make pc)"),
              pytest.mark.xdist_group("pc_videotest_work")]


def decode_png(data):
    """(width, height, rows of RGB bytes) of a PNG, checking the structure strictly: this is the contract the writer keeps."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos, chunks = 8, []
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        kind = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        (crc,) = struct.unpack(">I", data[pos + 8 + length:pos + 12 + length])
        assert crc == zlib.crc32(kind + body), kind
        chunks.append((kind, body))
        pos += 12 + length
    assert pos == len(data)
    assert [k for k, _ in chunks] == [b"IHDR", b"IDAT", b"IEND"]
    w, h, depth, ctype, comp, filt, inter = struct.unpack(">IIBBBBB", chunks[0][1])
    assert (depth, ctype, comp, filt, inter) == (8, 2, 0, 0, 0)
    assert chunks[2][1] == b""
    idat = chunks[1][1]
    assert (idat[0] * 256 + idat[1]) % 31 == 0 and idat[0] & 0x0F == 8      # a valid zlib header
    raw = zlib.decompress(idat)                                               # also checks the Adler-32
    assert len(raw) == h * (w * 3 + 1)
    rows = []
    for y in range(h):
        row = raw[y * (w * 3 + 1):(y + 1) * (w * 3 + 1)]
        assert row[0] == 0                                                    # filter type None
        rows.append(row[1:])
    return w, h, rows


def stored_blocks(data):
    """The deflate block headers of the IDAT's stream: every block stored (BTYPE 00), only the last final, lengths with their complements."""
    pos = 8 + 12 + 13                         # after the signature and the IHDR chunk
    (length,) = struct.unpack(">I", data[pos:pos + 4])
    z = data[pos + 8:pos + 8 + length]
    p, blocks = 2, []
    while True:
        head = z[p]
        n, nn = struct.unpack("<HH", z[p + 1:p + 5])
        assert head & 6 == 0 and nn == n ^ 0xFFFF
        blocks.append(n)
        p += 5 + n
        if head & 1:
            break
        assert head == 0
    assert p + 4 == len(z)
    return blocks


@pytest.fixture(scope="module")
def files():
    WORK.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(PROGRAM), str(WORK.relative_to(ROOT))], cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "pc-videotest: PASS" in r.stdout
    return WORK


def test_one_pixel(files):
    w, h, rows = decode_png((files / "onepx.png").read_bytes())
    assert (w, h) == (1, 1) and rows == [bytes([1, 2, 3])]


def test_tiny_hand_set_pixels(files):
    w, h, rows = decode_png((files / "tiny.png").read_bytes())
    assert (w, h) == (3, 2)
    assert rows[0] == bytes([255, 0, 0, 0, 255, 0, 0, 0, 255])
    assert rows[1] == bytes([255, 255, 255, 0, 0, 0, 10, 20, 30])


def test_gradient_spans_four_stored_blocks(files):
    data = (files / "gradient.png").read_bytes()
    w, h, rows = decode_png(data)
    assert (w, h) == (400, 200)
    for y in range(h):
        want = bytearray()
        for x in range(w):
            want += bytes([(x * 7 + y) & 255, (x + y * 3) & 255, (x ^ y) & 255])
        assert rows[y] == bytes(want), y
    blocks = stored_blocks(data)
    assert blocks == [65535, 65535, 65535, 400 * 200 * 3 + 200 - 3 * 65535]


def expand5(c):
    return (c << 3) | (c >> 2)


def test_frame_from_vram_wraps_and_expands(files):
    w, h, rows = decode_png((files / "frame.png").read_bytes())
    assert (w, h) == (5, 4)
    for j in range(h):
        for i in range(w):
            x, y = (1022 + i) % 1024, (510 + j) % 512
            word = ((x * 31 + y * 17) & 0x7FFF) | (((x ^ y) & 1) << 15)
            want = bytes([expand5(word & 31), expand5((word >> 5) & 31), expand5((word >> 10) & 31)])
            assert rows[j][i * 3:i * 3 + 3] == want, (i, j)


def test_destinations_named_like_temporaries_are_independent_files(files):
    # c0.png.tmp (5x4) was written first and c0.png (7x3) second; c1 the other way round: each is its own picture, in both orders
    assert decode_png((files / "c0.png.tmp").read_bytes())[:2] == (5, 4)
    assert decode_png((files / "c0.png").read_bytes())[:2] == (7, 3)
    assert decode_png((files / "c1.png").read_bytes())[:2] == (5, 4)
    assert decode_png((files / "c1.png.tmp").read_bytes())[:2] == (7, 3)
    assert (files / "pres.png.tmp").read_bytes() == b"KEEP"


def test_no_temporary_or_stray_files_remain(files):
    names = sorted(p.name for p in files.iterdir())
    assert not any(n.startswith(".pcout-") for n in names), names            # the temporaries of the output rules
    assert sorted(n for n in names if n.endswith(".tmp")) == ["c0.png.tmp", "c1.png.tmp", "pres.png.tmp"], names   # destinations the test chose
    assert not any(n in names for n in ("linkdir", "linkfile.png", "hard2.png", "hard4.png", "chg2.png", "adir.png", "dup.png", "vict.txt"))


def test_inherited_conflicting_driver_choice_cannot_open_a_real_window(tmp_path):
    """The program itself poisons its environment for the window cases; this one starts it with a conflicting SDL_VIDEO_DRIVER /
    SDL_VIDEODRIVER already inherited, and with no display at all, so a regression is a failed open here and never a window."""
    env = {k: v for k, v in __import__("os").environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")}
    env.update(SDL_VIDEO_DRIVER="x11", SDL_VIDEODRIVER="wayland", SDL_RENDER_DRIVER="opengl")
    work = ROOT / "build/pc/videotest-work-pytest-env"
    work.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(PROGRAM), str(work.relative_to(ROOT))], cwd=ROOT, env=env, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0, r.stdout + r.stderr
    assert "pc-videotest: PASS" in r.stdout
