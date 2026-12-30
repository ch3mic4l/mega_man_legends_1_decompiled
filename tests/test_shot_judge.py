"""tools/pc/win/shot_judge.py: which pictures of the Windows window run pass (m7-winfull20a). The pictures here are made up, in the
shapes the laptop's run had on 2026-12-29: the real ones are game pictures and are never committed; the real caller, vk_run.py, is
tested with them in tests/test_vk_run.py and on the laptop (docs/pc-windows.md)."""
from pathlib import Path
import struct
import sys
import zlib

import numpy as np
import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc/win'))
import shot_judge as sj  # noqa: E402


def game(seed=1):
    """A 320x240 picture with something in every part of it, as the title, the menu and the first room have."""
    rng = np.random.default_rng(seed)
    blocks = rng.integers(40, 256, (12, 16, 3), dtype=np.uint8)
    return np.repeat(np.repeat(blocks, 20, axis=0), 20, axis=1)


def scaled(picture, w, h):
    return picture[np.arange(h)[:, None] * picture.shape[0] // h, np.arange(w)[None, :] * picture.shape[1] // w]


def area(picture, width, height):
    """The window's area as the game shows it: the picture where 4:3 fits, black beside it."""
    out = np.zeros((height, width, 3), np.uint8)
    x, y, w, h = sj.fit(width, height)
    out[y:y + h, x:x + w] = scaled(picture, w, h)
    return out


def old_window(picture, width, height):
    """2026-12-29: the old 640x480 window with its white title bar in the middle of the black screen (here at the screen's scale)."""
    out = np.zeros((height, width, 3), np.uint8)
    w, h = width // 8, height // 3
    x, y = (width - w) // 2, (height - h) // 2 - height // 10
    out[y - h // 20:y + h, x - 2:x + w + 2] = 255
    out[y:y + h, x:x + w] = scaled(picture, w, h)
    return out


def bmp(path, pixels, top_down=True, bits=24, compression=0, cut=0):
    height, width, _ = pixels.shape
    row = (width * 3 + 3) & ~3
    body = bytearray()
    for line in (pixels if top_down else pixels[::-1]):
        body += line[:, ::-1].tobytes() + bytes(row - width * 3)
    head = struct.pack('<2sIHHI', b'BM', 54 + len(body), 0, 0, 54) + struct.pack('<IiiHHIIiiII', 40, width, -height if top_down else height, 1,
                                                                                bits, compression, len(body), 0, 0, 0, 0)
    data = head + bytes(body)
    Path(path).write_bytes(data[:len(data) - cut])


def ppm(path, pixels):
    Path(path).write_bytes(b'P6\n%d %d\n255\n' % (pixels.shape[1], pixels.shape[0]) + pixels.tobytes())


def png_chunk(kind, body):
    return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c


def png(path, pixels, filters=(0,), level=0, head=None, split=None, tail=b''):
    """The game's own picture as src/pc/gpu/png.c writes it (the first bytes of a real one, 2026-12-29: 8 bits, colour type 2, stored
    blocks, filter 0): `filters` are used line after line in turn; written here from the format's definition, not with shot_judge."""
    height, width, _ = pixels.shape
    lines = pixels.reshape(height, width * 3).astype(int)
    raw = bytearray()
    for j in range(height):
        kind = filters[j % len(filters)]
        raw.append(kind)
        for i in range(width * 3):
            a = lines[j, i - 3] if i >= 3 else 0
            b = lines[j - 1, i] if j else 0
            c = lines[j - 1, i - 3] if j and i >= 3 else 0
            guess = (0, a, b, (a + b) // 2, paeth(a, b, c))[kind] if kind < 5 else 0
            raw.append((lines[j, i] - guess) & 255)
    body = zlib.compress(bytes(raw), level)
    cut = len(body) // 2 if split else len(body)
    data = b'\x89PNG\r\n\x1a\n' + png_chunk(b'IHDR', head or struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
    data += png_chunk(b'IDAT', body[:cut]) + (png_chunk(b'IDAT', body[cut:]) if split else b'') + png_chunk(b'IEND', b'') + tail
    Path(path).write_bytes(data)


# ---- where the picture lies ------------------------------------------------------------------------------------------------

@pytest.mark.parametrize('size,want', [((640, 480), (0, 0, 640, 480)), ((5120, 1440), (1600, 0, 1920, 1440)), ((1000, 480), (180, 0, 640, 480)),
                                       ((480, 700), (0, 170, 480, 360)), ((1920, 1080), (240, 0, 1440, 1080))])
def test_fit_is_the_4_to_3_place(size, want):
    """The expected places are written out here by hand, not computed by the rule under test."""
    assert sj.fit(*size) == want


def test_fit_agrees_with_the_games_rule():
    """The game's own rule (aspect fit, src/pc/gpu/vk/present.c) is the same sentence: as tall as the area, or as wide."""
    text = (ROOT / 'src/pc/gpu/vk/present.c').read_text()
    assert 'rh = floorf(lh * (ow / lw));' in text and 'rw = floorf(lw * (oh / lh));' in text


# ---- one picture -----------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize('size', [(640, 480), (1280, 360), (1000, 480), (480, 700)])
def test_a_right_picture_passes(size):
    assert sj.problems(area(game(), *size), game()) == []


def test_the_old_window_in_a_black_screen_fails_by_the_picture_alone():
    """The fault of 2026-12-29, which passed as "ok (5120x1440, 52 colours)": refused without any reference."""
    found = sj.problems(old_window(game(), 1280, 360))
    assert len(found) == 1 and 'does not reach the top, bottom' in found[0]


def test_the_old_window_fails_by_its_reference_too():
    found = sj.problems(old_window(game(), 1280, 360), game())
    assert any('not the picture it should show' in f for f in found)


@pytest.mark.parametrize('edge,cut', [('top', (slice(0, 40), slice(None))), ('bottom', (slice(440, 480), slice(None))),
                                      ('left', (slice(None), slice(0, 54))), ('right', (slice(None), slice(586, 640)))])
def test_a_picture_that_stops_short_of_one_edge_fails(edge, cut):
    pixels = area(game(), 640, 480).copy()
    pixels[cut] = 0
    found = sj.problems(pixels)
    assert len(found) == 1 and f'does not reach the {edge} of its place' in found[0]


def test_a_band_that_is_partly_dark_still_passes():
    """The nearest case that must pass: the first room's top band is black in the middle, with wall at both ends."""
    pixels = area(game(), 640, 480).copy()
    pixels[:40, 100:540] = 0
    assert sj.problems(pixels) == []
    pixels[:40, 30:610] = 0         # 60 of 640 lit: under a tenth
    assert sj.problems(pixels) != []


def test_something_beside_the_picture_fails():
    pixels = area(game(), 1280, 360).copy()
    assert sj.problems(pixels) == []
    pixels[100:140, 10:60] = 200    # 2000 points of 288000 beside it
    assert any('beside the picture are not black' in f for f in sj.problems(pixels))
    pixels = area(game(), 1280, 360).copy()
    pixels[100:110, 10:30] = 200    # a pointer: 200 points
    assert sj.problems(pixels) == []


def test_a_picture_of_few_colours_fails():
    flat = np.full((240, 320, 3), 90, np.uint8)
    assert any('colours only' in f for f in sj.problems(area(flat, 640, 480)))


def test_another_picture_than_the_reference_fails():
    assert any('not the picture it should show' in f for f in sj.problems(area(game(2), 640, 480), game(1)))


def test_a_picture_that_moved_a_little_passes():
    """The menu's figures move and the title's line blinks between the two pictures."""
    later = game().copy()
    later[100:140, 100:160] = 0
    assert sj.problems(area(later, 1280, 360), game()) == []


def test_an_area_too_small_to_judge_fails():
    assert 'too small' in sj.problems(np.full((10, 20, 3), 200, np.uint8))[0]


# ---- reading ---------------------------------------------------------------------------------------------------------------

@pytest.mark.parametrize('top_down', [True, False])
@pytest.mark.parametrize('width', [5, 6, 7, 8])
def test_bmp_rows_and_padding(tmp_path, top_down, width):
    pixels = np.random.default_rng(width).integers(0, 256, (3, width, 3), dtype=np.uint8)
    bmp(tmp_path / 'a.bmp', pixels, top_down=top_down)
    assert (sj.read_bmp(tmp_path / 'a.bmp') == pixels).all()


@pytest.mark.parametrize('how,kw', [('32 bits', {'bits': 32}), ('compressed', {'compression': 1}), ('cut off', {'cut': 5})])
def test_a_bmp_of_another_kind_is_refused(tmp_path, how, kw):
    bmp(tmp_path / 'a.bmp', game(), **kw)
    with pytest.raises(sj.Unreadable):
        sj.read_bmp(tmp_path / 'a.bmp')


def test_no_bmp_is_refused(tmp_path):
    (tmp_path / 'a.bmp').write_bytes(b'\x89PNG' + bytes(100))
    with pytest.raises(sj.Unreadable):
        sj.read_bmp(tmp_path / 'a.bmp')
    (tmp_path / 'b.bmp').write_bytes(b'')
    with pytest.raises(sj.Unreadable):
        sj.read_bmp(tmp_path / 'b.bmp')


def test_ppm(tmp_path):
    ppm(tmp_path / 'a.ppm', game())
    assert (sj.read_game_picture(tmp_path / 'a.ppm') == game()).all()
    (tmp_path / 'b.ppm').write_bytes((tmp_path / 'a.ppm').read_bytes()[:-1])
    with pytest.raises(sj.Unreadable):
        sj.read_game_picture(tmp_path / 'b.ppm')
    (tmp_path / 'c.ppm').write_bytes(b'P5\n2 2\n255\n1234')
    with pytest.raises(sj.Unreadable):
        sj.read_game_picture(tmp_path / 'c.ppm')
    (tmp_path / 'd.ppm').write_bytes(b'')
    with pytest.raises(sj.Unreadable):
        sj.read_game_picture(tmp_path / 'd.ppm')


SMALL = np.random.default_rng(5).integers(0, 256, (9, 7, 3), dtype=np.uint8)


@pytest.mark.parametrize('filters', [(0,), (1,), (2,), (3,), (4,), (0, 1, 2, 3, 4), (4, 3, 2, 1)])
@pytest.mark.parametrize('level,split', [(0, False), (6, True)])
def test_the_games_png_is_read(tmp_path, filters, level, split):
    """The file the game writes as NAME-title.ppm is a PNG (the run of 2026-12-29 20:36 failed on it): each filter of the format, stored
    and packed, in one IDAT and in two."""
    png(tmp_path / 'a.ppm', SMALL, filters, level, split=split)
    assert (sj.read_game_picture(tmp_path / 'a.ppm') == SMALL).all()


def test_the_games_png_in_its_own_size(tmp_path):
    png(tmp_path / 'a.ppm', game())
    data = (tmp_path / 'a.ppm').read_bytes()
    # as the real one starts: IHDR of 320x240, 8 bits, colour type 2; a zlib stream of stored blocks
    assert data[:0x1d] == bytes.fromhex('89504e470d0a1a0a0000000d4948445200000140000000f00802000000') and data[0x29:0x2b] == b'\x78\x01'
    assert (sj.read_game_picture(tmp_path / 'a.ppm') == game()).all()


@pytest.mark.parametrize('how', ['cut', 'crc', 'filter', 'bits', 'colour', 'interlace', 'short', 'tail', 'no end', 'packed wrong'])
def test_a_png_that_is_not_the_games_kind_is_refused(tmp_path, how):
    path = tmp_path / 'a.ppm'
    png(path, SMALL)
    data = bytearray(path.read_bytes())
    if how == 'cut':
        data = data[:-20]
    elif how == 'crc':
        data[60] ^= 1
    elif how == 'filter':
        png(path, SMALL, (5,))
        data = path.read_bytes()
    elif how == 'bits':
        png(path, SMALL, head=struct.pack('>IIBBBBB', 7, 9, 16, 2, 0, 0, 0))
        data = path.read_bytes()
    elif how == 'colour':
        png(path, SMALL, head=struct.pack('>IIBBBBB', 7, 9, 8, 6, 0, 0, 0))
        data = path.read_bytes()
    elif how == 'interlace':
        png(path, SMALL, head=struct.pack('>IIBBBBB', 7, 9, 8, 2, 0, 0, 1))
        data = path.read_bytes()
    elif how == 'short':
        png(path, SMALL, head=struct.pack('>IIBBBBB', 7, 10, 8, 2, 0, 0, 0))
        data = path.read_bytes()
    elif how == 'tail':
        data += b'more'
    elif how == 'no end':
        data = data[:-12]
    else:
        body = b'not a zlib stream'
        data = bytes(data[:33]) + png_chunk(b'IDAT', body) + png_chunk(b'IEND', b'')
    path.write_bytes(bytes(data))
    with pytest.raises(sj.Unreadable):
        sj.read_game_picture(path)


def test_png_holds_the_same_picture(tmp_path):
    pixels = area(game(), 100, 60)
    sj.write_png(tmp_path / 'a.png', pixels)
    data = (tmp_path / 'a.png').read_bytes()
    assert data[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II', data[16:24]) == (100, 60)
    at, body = 8, b''
    while at < len(data):
        size, kind = struct.unpack('>I4s', data[at:at + 8])
        assert zlib.crc32(data[at + 4:at + 8 + size]) == struct.unpack('>I', data[at + 8 + size:at + 12 + size])[0]
        body += data[at + 8:at + 8 + size] if kind == b'IDAT' else b''
        at += 12 + size
    raw = np.frombuffer(zlib.decompress(body), np.uint8).reshape(60, 301)
    assert not raw[:, 0].any() and (raw[:, 1:].reshape(60, 100, 3) == pixels).all()


# ---- a run's pictures ------------------------------------------------------------------------------------------------------

SCREEN = (1280, 360)        # the laptop's 5120x1440 at a quarter


def write_run(folder, run, change=None):
    """Every picture of a whole run, right; `change` maps a name to other pixels, or to None for no file."""
    title, menu, room = game(1), game(2), game(3)
    shots = {}
    for place, picture in (('title', title), ('menu', menu), ('room', room)):
        shots[f'{run}-{place}-window'] = area(picture, 640, 480)
        shots[f'{run}-{place}-fullscreen'] = area(picture, *SCREEN)
        shots[f'{run}-{place}-fullscreen-copy'] = area(picture, *SCREEN)
        shots[f'{run}-{place}-window-again'] = area(picture, 640, 480)
    for name, size in (('room-1000x480', (1000, 480)), ('room-480x700', (480, 700)), ('room-640x480', (640, 480)), ('room-restored', (640, 480))):
        shots[f'{run}-{name}'] = area(room, *size)
    shots.update(change or {})
    for name, pixels in shots.items():
        if pixels is not None:
            bmp(folder / f'{name}.bmp', pixels)
    png(folder / f'{run}-title.ppm', title)       # the game writes a PNG under that name
    return shots


def failed(rows):
    return {name: found for name, found, _ in rows if found}


def test_the_expected_pictures_are_the_scripts():
    """16 a run: three places in the window, in full screen (the display's picture and the copy from the screen) and in the window
    again, three sizes and the restored one; counted from vk_run.ps1's own calls, not from the judge's list."""
    text = (ROOT / 'tools/pc/win/vk_run.ps1').read_text()
    both = text.count("Check-Both $h '")
    sizes = text.split('foreach ($size in @(', 1)[1].split('))', 1)[0].count('@(')
    restored = text.count("Check-Picture $h 'room-restored'")
    assert (both, sizes, restored) == (3, 3, 1)
    for run in sj.RUNS:
        names = sj.expected(run)
        assert len(names) == both * 4 + sizes + restored == 16
        for place in ('title', 'menu', 'room'):
            assert f"Check-Both $h '{place}'" in text
            assert {f'{run}-{place}-window', f'{run}-{place}-fullscreen', f'{run}-{place}-fullscreen-copy', f'{run}-{place}-window-again'} <= set(names)
        assert f'{run}-room-1000x480' in names and f'{run}-room-480x700' in names and f'{run}-room-640x480' in names
    assert '"$name-window"' in text and '"$name-fullscreen"' in text and '"$name-window-again"' in text
    # the copy is taken in the one full-screen call of Check-Both, under the picture's name
    assert text.count(' -Copy\n') == 1 and 'Check-Picture $h "$name-fullscreen" $screen[0] $screen[1] -Copy\n' in text
    assert 'if ($Copy) { Copy-Screen ([Win]::Client($h)) "$name-copy" }' in text
    assert '"room-$($size[0])x$($size[1])"' in text


def test_a_whole_right_run_passes(tmp_path):
    write_run(tmp_path, 'vulkan')
    rows = sj.judge(tmp_path, sj.expected('vulkan'))
    assert len(rows) == 16 and failed(rows) == {}
    assert all(note for _, _, note in rows)


def test_the_first_full_screen_of_2026_12_29_fails(tmp_path):
    write_run(tmp_path, 'vulkan', {'vulkan-title-fullscreen': old_window(game(1), *SCREEN)})
    assert list(failed(sj.judge(tmp_path, sj.expected('vulkan')))) == ['vulkan-title-fullscreen']


@pytest.mark.parametrize('name', sorted(sj.expected('vulkan')))
def test_each_missing_picture_fails(tmp_path, name):
    write_run(tmp_path, 'vulkan', {name: None})
    bad = failed(sj.judge(tmp_path, sj.expected('vulkan')))
    assert bad[name] == ['no picture']
    # what leans on it cannot pass either
    assert all(n in bad for n, ref in sj.expected('vulkan').items() if ref == name)


@pytest.mark.parametrize('name', sorted(sj.expected('vulkan')))
def test_each_picture_is_looked_at(tmp_path, name):
    """The old window planted in each picture in turn: that one fails (and what is compared with it)."""
    size = SCREEN if 'fullscreen' in name else (640, 480)
    write_run(tmp_path, 'vulkan', {name: old_window(game(9), *size)})
    assert name in failed(sj.judge(tmp_path, sj.expected('vulkan')))


def test_a_picture_that_cannot_be_read_fails(tmp_path):
    write_run(tmp_path, 'vulkan')
    (tmp_path / 'vulkan-menu-fullscreen.bmp').write_bytes(b'BM' + bytes(20))
    assert 'not a BMP' in failed(sj.judge(tmp_path, sj.expected('vulkan')))['vulkan-menu-fullscreen'][0]


def test_the_games_own_title_picture_is_needed(tmp_path):
    write_run(tmp_path, 'vulkan')
    (tmp_path / 'vulkan-title.ppm').unlink()
    bad = failed(sj.judge(tmp_path, sj.expected('vulkan')))
    assert 'its reference vulkan-title.ppm: no picture' in bad['vulkan-title-window'][0]
    assert 'vulkan-title-fullscreen' in bad and 'vulkan-menu-window' not in bad


def test_the_title_must_be_the_games_title(tmp_path):
    write_run(tmp_path, 'vulkan')
    png(tmp_path / 'vulkan-title.ppm', game(7))
    assert 'vulkan-title-window' in failed(sj.judge(tmp_path, sj.expected('vulkan')))


def test_a_picture_nobody_expects_fails(tmp_path):
    write_run(tmp_path, 'vulkan')
    bmp(tmp_path / 'vulkan-stuck.bmp', area(game(), 640, 480))
    assert failed(sj.judge(tmp_path, sj.expected('vulkan'))) == {'vulkan-stuck': ['a picture nobody expects']}


def test_the_other_runs_pictures_do_not_stand_in(tmp_path):
    write_run(tmp_path, 'control')
    rows = sj.judge(tmp_path, sj.expected('vulkan'))
    assert len(failed(rows)) == 16 + 16     # none of its own, and the control's are nobody's here


def test_the_probe_names_twelve_pictures_and_the_window(tmp_path):
    names = sj.expected_probe('vulkan')
    assert len(names) == 13 and names['vulkan-full-at8-display'] == 'vulkan-title-window'
    text = (ROOT / 'tools/pc/win/vk_run.ps1').read_text()
    assert 'foreach ($at in @(1, 3, 5, 8))' in text
    for kind in sj.PROBE_KINDS:
        assert f'"full-at$at-{kind}"' in text


def test_to_png_keeps_what_it_cannot_read(tmp_path):
    bmp(tmp_path / 'a.bmp', game())
    (tmp_path / 'b.bmp').write_bytes(b'no picture')
    sj.to_png(tmp_path)
    assert sorted(p.name for p in tmp_path.iterdir()) == ['a.png', 'b.bmp']
