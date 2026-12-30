"""Looks at the pictures of the Windows window run (tools/pc/win/vk_run.py --window; m7-winfull20a).

vk_run.ps1 takes each picture from the display (pc_screencap.exe, 24-bit BMP of the window's drawn area). A picture passes when

- the game's picture lies where a 4:3 picture fits into the area (as tall as the area, or as wide), up to its edges: each of the four
  bands along the edges of that place holds something that is not black;
- everything outside that place is black (the sides of a full screen);
- it is not a few colours only;
- it looks like its reference: the title in the window like the game's own picture of that moment (--dump-at, a PNG), a full screen and every
  later window like the window's picture of the same place, taken seconds before.

2026-12-29 a full-screen picture that held the old 640x480 window in the middle of a black 5120x1440 screen passed as
"ok (5120x1440, 52 colours)": the first rule refuses it (the bands at the top and the bottom are black), and the last one too.

Beside each full-screen picture the run takes a copy from the screen (CopyFromScreen: what the window manager last composed), judged
by the same rules; vk_run.py reports a wrong one as "wrong" without failing, since only the display's picture is what a player sees.

Every picture the run must have is named here; one that is missing, unreadable or of an unknown name fails. Nothing here trusts the
picture's own size for where the game's picture should lie beyond the 4:3 rule, which is the game's (aspect fit, the default).
"""
from pathlib import Path
import re
import struct
import zlib

import numpy as np

RUNS = ('control', 'vulkan')
PLACES = ('title', 'menu', 'room')
SIZES = ('room-1000x480', 'room-480x700', 'room-640x480', 'room-restored')
COPY = '-copy'          # a full screen's copy from the screen: NAME-fullscreen-copy
PROBE_AT = (1, 3, 5, 8)
PROBE_KINDS = ('copy1', 'display', 'copy2')

DARK = 16               # a channel above it is not black
BAND = 12               # a band is a twelfth of the picture's height or width
BAND_FILLED = 0.10      # of a band's points are not black: the title's, the menu's and the room's bands all hold far more
OUTSIDE_LIT = 0.001     # of the points outside may be lit (a pointer)
COLOURS = 16            # more than these on a grid of 64 x 48 points
CELLS = (16, 12)        # the grid of means two pictures are compared by
# the mean difference of the cells' means, of 255 (MEASURE)
ALIKE = 20.0


class Unreadable(ValueError):
    pass


def read_bmp(path):
    """An uncompressed 24-bit BMP as an array (height, width, 3) of RGB, top line first."""
    data = Path(path).read_bytes()
    if len(data) < 54 or data[:2] != b'BM':
        raise Unreadable(f'{Path(path).name}: not a BMP file')
    offset, size, width, height, planes, bits, compression = struct.unpack_from('<IIiiHHI', data, 10)
    if size < 40 or planes != 1 or bits != 24 or compression != 0 or width < 1 or height == 0:
        raise Unreadable(f'{Path(path).name}: not an uncompressed 24-bit BMP ({bits} bits, compression {compression}, {width}x{height})')
    rows, row = abs(height), (width * 3 + 3) & ~3
    if len(data) < offset + rows * row:
        raise Unreadable(f'{Path(path).name}: cut off ({len(data)} bytes, {offset + rows * row} needed for {width}x{rows})')
    pixels = np.frombuffer(data, np.uint8, rows * row, offset).reshape(rows, row)[:, :width * 3].reshape(rows, width, 3)[:, :, ::-1]
    return pixels[::-1] if height > 0 else pixels


def read_ppm(data, name):
    m = re.match(rb'P6\s+(\d+)\s+(\d+)\s+255\s', data)
    if not m:
        raise Unreadable(f'{name}: not a binary PPM of 8 bits')
    width, height = int(m.group(1)), int(m.group(2))
    if width < 1 or height < 1 or len(data) - m.end() != width * height * 3:
        raise Unreadable(f'{name}: {len(data) - m.end()} bytes of picture, not {width}x{height}')
    return np.frombuffer(data, np.uint8, width * height * 3, m.end()).reshape(height, width, 3)


PNG_MAGIC = b'\x89PNG\r\n\x1a\n'


def read_png(data, name):
    """A PNG of 8-bit RGB without interlace (what the game's --dump-at writes, src/pc/gpu/png.c), every filter of the format."""
    at, head, body, ended = 8, None, b'', False
    while at + 12 <= len(data) and not ended:
        size, kind = struct.unpack_from('>I4s', data, at)
        chunk = data[at + 8:at + 8 + size]
        if at + 12 + size > len(data) or zlib.crc32(kind + chunk) != struct.unpack_from('>I', data, at + 8 + size)[0]:
            raise Unreadable(f'{name}: a damaged PNG (chunk {kind!r} at {at})')
        if kind == b'IHDR':
            head = chunk
        elif kind == b'IDAT':
            body += chunk
        ended = kind == b'IEND'
        at += 12 + size
    if not ended or head is None or len(head) != 13 or at != len(data):
        raise Unreadable(f'{name}: a PNG that is cut off or holds more than its picture')
    width, height, bits, colour, compression, filtering, interlace = struct.unpack('>IIBBBBB', head)
    if (bits, colour, compression, filtering, interlace) != (8, 2, 0, 0, 0) or width < 1 or height < 1:
        raise Unreadable(f'{name}: not a PNG of 8-bit RGB without interlace ({width}x{height}, {bits} bits, colour type {colour}, interlace {interlace})')
    try:
        raw = zlib.decompress(body)
    except zlib.error as exc:
        raise Unreadable(f'{name}: a damaged PNG ({exc})') from None
    row = width * 3
    if len(raw) != height * (row + 1):
        raise Unreadable(f'{name}: {len(raw)} bytes of picture, not {width}x{height}')
    lines = np.frombuffer(raw, np.uint8).reshape(height, row + 1)
    out = np.zeros((height + 1, row + 3), np.int32)           # one line above and one point to the left are zero
    for j in range(height):
        kind, line, up = int(lines[j, 0]), lines[j, 1:].astype(np.int32), out[j, 3:]
        if kind == 0:
            out[j + 1, 3:] = line
        elif kind == 2:
            out[j + 1, 3:] = (line + up) & 255
        elif kind in (1, 3, 4):
            cur = out[j + 1]
            for i in range(row):
                a, b, c = int(cur[i]), int(up[i]), int(out[j, i])
                if kind == 1:
                    guess = a
                elif kind == 3:
                    guess = (a + b) // 2
                else:
                    pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                    guess = a if pa <= pb and pa <= pc else b if pb <= pc else c
                cur[i + 3] = (int(line[i]) + guess) & 255
        else:
            raise Unreadable(f'{name}: a PNG line with the unknown filter {kind}')
    return out[1:, 3:].astype(np.uint8).reshape(height, width, 3)


def read_game_picture(path):
    """The game's own picture of a moment (--dump-at) as the same kind of array. The game writes a PNG whatever the file is called
    (vk_run.ps1 calls it NAME-title.ppm); a binary PPM (P6, 255; --dump-shown's form) is read too. Told apart by the file's first bytes."""
    data = Path(path).read_bytes()
    name = Path(path).name
    if data[:8] == PNG_MAGIC:
        return read_png(data, name)
    if data[:2] == b'P6':
        return read_ppm(data, name)
    raise Unreadable(f'{name}: neither a PNG nor a binary PPM')


def write_png(path, pixels):
    """For people: the same picture as PNG."""
    height, width, _ = pixels.shape
    raw = np.zeros((height, width * 3 + 1), np.uint8)
    raw[:, 1:] = pixels.reshape(height, width * 3)

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    Path(path).write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(raw.tobytes(), 1)) + chunk(b'IEND', b''))


def fit(width, height):
    """Where a 4:3 picture lies in an area: x, y, width, height."""
    if width * 3 > height * 4:
        w, h = height * 4 // 3, height
    else:
        w, h = width, width * 3 // 4
    return (width - w) // 2, (height - h) // 2, w, h


def cells(pixels):
    """The mean colour of each cell of a CELLS grid."""
    height, width, _ = pixels.shape
    xs = [width * i // CELLS[0] for i in range(CELLS[0] + 1)]
    ys = [height * i // CELLS[1] for i in range(CELLS[1] + 1)]
    return np.array([[pixels[ys[j]:ys[j + 1], xs[i]:xs[i + 1]].reshape(-1, 3).mean(axis=0) for i in range(CELLS[0])] for j in range(CELLS[1])])


def difference(a, b):
    """How far two pictures are apart, 0 to 255: the mean difference of their cells."""
    return float(np.abs(cells(a) - cells(b)).mean())


def problems(pixels, reference=None):
    """What is wrong with a picture of the window's area, as a list of sentences; `reference` is the game's picture alone."""
    height, width, _ = pixels.shape
    x, y, w, h = fit(width, height)
    if w < CELLS[0] * 2 or h < CELLS[1] * 2:
        return [f'the area {width}x{height} is too small to judge']
    lit = pixels.max(axis=2) > DARK
    inside = lit[y:y + h, x:x + w]
    found = []
    bands = {'top': inside[:h // BAND], 'bottom': inside[h - h // BAND:], 'left': inside[:, :w // BAND], 'right': inside[:, w - w // BAND:]}
    empty = [name for name, band in bands.items() if band.mean() < BAND_FILLED]
    if empty:
        found.append(f"the game's picture does not reach the {', '.join(empty)} of its place ({w}x{h} at {x},{y}): black there")
    outside = int(lit.sum()) - int(inside.sum())
    room = width * height - w * h
    if room and outside / room > OUTSIDE_LIT:
        found.append(f'{outside} of the {room} points beside the picture are not black')
    grid = pixels[y:y + h, x:x + w][(np.arange(48) * 2 + 1)[:, None] * h // 96, (np.arange(64) * 2 + 1)[None, :] * w // 128]
    colours = len(np.unique(grid.reshape(-1, 3), axis=0))
    if colours <= COLOURS:
        found.append(f'{colours} colours only')
    if reference is not None:
        apart = difference(pixels[y:y + h, x:x + w], reference)
        if apart > ALIKE:
            found.append(f'not the picture it should show: {apart:.1f} apart, more than {ALIKE:g}')
    return found


def game_part(pixels):
    height, width, _ = pixels.shape
    x, y, w, h = fit(width, height)
    return pixels[y:y + h, x:x + w]


def expected(run):
    """Every picture a run must hold: name -> the name of its reference (a .ppm is the game's own picture)."""
    shots = {}
    for place in PLACES:
        shots[f'{run}-{place}-window'] = f'{run}-title.ppm' if place == 'title' else None
        shots[f'{run}-{place}-fullscreen'] = f'{run}-{place}-window'
        shots[f'{run}-{place}-fullscreen{COPY}'] = f'{run}-{place}-window'
        shots[f'{run}-{place}-window-again'] = f'{run}-{place}-window'
    for name in SIZES:
        shots[f'{run}-{name}'] = f'{run}-room-window'
    return shots


def expected_probe(run):
    shots = {f'{run}-title-window': f'{run}-title.ppm'}
    for at in PROBE_AT:
        for kind in PROBE_KINDS:
            shots[f'{run}-full-at{at}-{kind}'] = f'{run}-title-window'
    return shots


def judge(folder, shots):
    """One (name, problems, note) per expected picture, and one per BMP nobody expects. A reference that failed fails what leans on it."""
    folder = Path(folder)
    loaded, rows = {}, []

    def load(name):
        if name not in loaded:
            try:
                path = folder / (name if name.endswith('.ppm') else name + '.bmp')
                loaded[name] = read_game_picture(path) if name.endswith('.ppm') else read_bmp(path)
            except FileNotFoundError:
                loaded[name] = 'no picture'
            except (OSError, Unreadable) as exc:
                loaded[name] = str(exc)
        return loaded[name]
    bad = set()
    for name, ref in shots.items():
        pixels = load(name)
        if isinstance(pixels, str):
            rows.append((name, [pixels], ''))
            bad.add(name)
            continue
        height, width, _ = pixels.shape
        note = f'{width}x{height}'
        if ref is None:
            found = problems(pixels)
        else:
            other = load(ref)
            if isinstance(other, str):
                found = problems(pixels) + [f'its reference {ref}: {other}']
            elif ref in bad:
                found = problems(pixels) + [f'its reference {ref} failed']
            else:
                part = other if ref.endswith('.ppm') else game_part(other)
                found = problems(pixels, part)
                note += f', {difference(game_part(pixels), part):.1f} from {ref}'
        if found:
            bad.add(name)
        rows.append((name, found, note))
    for path in sorted(folder.glob('*.bmp')):
        if path.stem not in shots:
            rows.append((path.stem, ['a picture nobody expects'], ''))
    return rows


def to_png(folder):
    """Every BMP of the folder becomes a PNG; one that cannot be read stays as it is."""
    for path in sorted(Path(folder).glob('*.bmp')):
        try:
            write_png(path.with_suffix('.png'), read_bmp(path))
        except (OSError, Unreadable):
            continue
        path.unlink()
