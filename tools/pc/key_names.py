"""Feed real button lines to the GP0 fixture. Keep the pictures outside git."""
import struct

from tools.glyph_census import BUTTONS, ROOT, dispatch, offsets, walk, walk_archive


def messages(game):
    base = 0x8000F800
    end = 0x8008CAC8
    pointers = struct.unpack_from("<243I", game, end - base)
    starts = sorted({p for p in pointers if 0x8008AF48 <= p < end}) + [end]
    for a, b in zip(starts, starts[1:]):
        yield f"main-{a:x}", game[a-base:b-base]
    banks = {}
    for path in sorted((ROOT / "disc/CDDATA/DAT").glob("*.BIN")):
        for entry in walk_archive(path.read_bytes()):
            if entry.header.path.lower().endswith(".msg"):
                banks.setdefault(entry.payload[:entry.header.size], entry.header.path)
    for bank, name in banks.items():
        starts = offsets(bank, 0) + [len(bank)]
        for i, (a, b) in enumerate(zip(starts, starts[1:])):
            yield f"{name}-{i}", bank[a:b]


def lines(text, lengths, widths):
    left = cells = x = pos = choices = 0
    row = []
    while pos < len(text):
        op = text[pos]
        if op == 0x95:  # Moji_cmd_nop stops parsing here, before alignment padding.
            break
        if op < 132:
            row.append((x, op, pos))
            x += widths[op]
            pos += 1
            continue
        if op in (0x84, 0x86, 0x87, 0x8C, 0x91, 0xAF, 0xDB):
            yield left, cells, row
            row = []
            x = left
        if op == 0x8C:
            left = x = struct.unpack_from("<h", text, pos + 1)[0]
            cells = text[pos + 5]
        elif op == 0xDB:
            x = struct.unpack_from("<h", text, pos + 1)[0]
        elif op == 0xA0:
            x += struct.unpack_from("<h", text, pos + 1)[0]
        elif op == 0xED:
            x += 12
        size = lengths.get(op)
        if op == 0x93:
            size = lengths[0x9300 + text[pos + 1]]
        elif op == 0xD5:
            size = 2 + text[pos + 1]
        elif op in (0x97, 0xE8, 0xEA):
            size, choices = 2 + choices, 0
        elif op in (0x96, 0xAD, 0xB7):
            choices += 1
        pos += size
    yield left, cells, row


def fixture(game, widths):
    lengths = dispatch(game)
    records = bytearray()
    total = texts = sites = 0
    for name, text in messages(game):
        total += 1
        hits, _ = walk(text, lengths)
        if not hits:
            continue
        texts += 1
        found = 0
        for left, cells, row in lines(text, lengths, widths):
            buttons = sum(c in BUTTONS for _, c, _ in row)
            if buttons:
                found += buttons
                assert 0 < cells <= 27 and 0 < len(row) <= 255
                records += struct.pack("<hBB", left, cells, len(row))
                start = row[0][2]
                script = text[start:row[-1][2]+1]
                assert len(script) < 255
                records += bytes([len(script)]) + script
                for x, code, pos in row:
                    records += struct.pack("<hB", x, pos-start)
                print(name, left, cells * 12, row[-1][0] + widths[row[-1][1]] - left, buttons)
        assert found == len(hits), name
        sites += found
    assert (total, texts, sites) == (7636, 25, 39), (total, texts, sites)
    return records


def sheets(path):
    """Make paired private sheets from the sampled VRAM before and after the hook."""
    import zlib
    data = path.read_bytes()
    count, remainder = divmod(len(data), 4 * 3 * 320 * 12)
    assert not remainder and count == 35
    palette = (b"\x17\x20\x35", b"\xff\xf8\xe3", b"\x98\xa9\xbc", b"\x52\x61\x7a")

    def chunk(tag, payload):
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload))

    for phase, name in enumerate(("before", "half", "after")):
        for scale in (1, 2, 4):
            image = bytearray()
            for row in range(count):
                for y in range(14):
                    line = bytearray(b"\0")
                    for device in range(4):
                        offset = (((device * count + row) * 3 + phase) * 12 + y) * 320
                        shades = data[offset:offset + 320] if y < 12 else bytes(320)
                        line.extend(b"".join(palette[n] * scale for n in shades))
                    image.extend(line * scale)
            header = struct.pack(">IIBBBBB", 1280 * scale, count * 14 * scale, 8, 2, 0, 0, 0)
            png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(image)) + chunk(b"IEND", b"")
            path.with_name(f"{name}-{scale}x.png").write_bytes(png)

    import os
    if os.environ.get("KEY_LEGENDS"):
        from pathlib import Path
        data = Path(os.environ["KEY_LEGENDS"]).read_bytes()
        assert len(data) == 278 * 48 * 12
        for scale in (1, 2):
            image = bytearray()
            for row in range(28):
                for y in range(16):
                    line = bytearray(b"\0")
                    for col in range(10):
                        index = row * 10 + col
                        offset = (index * 12 + y) * 48
                        shades = data[offset:offset+48] if index < 278 and y < 12 else bytes(48)
                        line.extend(b"".join(palette[n] * scale for n in shades + bytes(12)))
                    image.extend(line * scale)
            header = struct.pack(">IIBBBBB", 600 * scale, 448 * scale, 8, 2, 0, 0, 0)
            png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(image)) + chunk(b"IEND", b"")
            path.with_name(f"legends-{scale}x.png").write_bytes(png)
