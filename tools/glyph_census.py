"""US message and button-cell survey. Run from the repo root after extraction.

Print counts and offsets only. An overlay signature is a candidate, not evidence
of a live message. Consult the Moji call sites before adding it to the totals.
"""
from collections import Counter
from pathlib import Path
import re
import struct

import yaml

if __package__:
    from .mmlarc import walk_archive
else:
    from mmlarc import walk_archive

ROOT = Path("extract/us")
BUTTONS = range(0x54, 0x5C)
# Fixed advances of named draw handlers, including the saved return address
# for a call. Each stored script is counted once, regardless of call frequency.
ADVANCE = {
    1: "86 91 BA C0 C1 C5 C7 DF E0 ED",
    2: "89 90 AF B0 C9 D0 E7",
    3: "96 A0 AE B6 B7 BF CD D6 DA DE E1 E3 E5",
    5: "D4 D7 DB DD",
    7: "AD",
}
NAMED = {int(tag, 16): n for n, tags in ADVANCE.items() for tag in tags.split()}
KNOWN_HANDLERS = ("Moji_draw_price_number", "Moji_draw_skip_element")
# Intentional non-skip subhandlers in Moji_sub_93_draw_handlers (0x8008AB08): {sub_opcode: (symbol_name, byte_length)}.
KNOWN_SUBHANDLERS = {}


def dispatch(exe, symbols_path=None):
    sym_path = Path("config/symbols.us.main.txt") if symbols_path is None else Path(symbols_path)
    symbols = {int(a, 16): name for name, a in re.findall(
        r"^(\w+) = 0x([\da-fA-F]+);", sym_path.read_text(), re.M)}
    missing_known = [name for name in KNOWN_HANDLERS if name not in symbols.values()]
    if missing_known:
        raise ValueError(f"{sym_path}: missing required symbol(s): {', '.join(missing_known)}")

    def table(addr, count):
        return [(v, symbols.get(v, "?") if v else None) for v in struct.unpack_from(
            f"<{count}I", exe, addr - 0x8000F800)]

    lengths = {}
    for base in (0x8008A91C, 0x8008AAC4):
        entries = table(base + 4 * 0x84, 106)
        names = [name for _, name in entries]
        unresolved = [f"0x{v:08X}" for v, name in entries if name == "?"]
        if unresolved:
            raise ValueError(f"{sym_path}: unresolved handler(s) in table 0x{base:08X}: {', '.join(unresolved)}")
        print(hex(base), "distinct handlers", len(set(names) - {None}),
              "null", names.count(None), "unresolved", 0)
    for op, name in enumerate(names, 0x84):
        if not name:
            continue
        skip = re.fullmatch(r"Moji_draw_skip(\d+)", name)
        tag = re.match(r"Moji_draw_([0-9A-F]{2})_", name)
        if skip:
            lengths[op] = int(skip[1])
        elif tag and int(tag[1], 16) in NAMED:
            lengths[op] = NAMED[int(tag[1], 16)]
        elif name == "Moji_draw_price_number":
            lengths[op] = 1
        elif name == "Moji_draw_skip_element" and op == 0xBF:
            lengths[op] = 3
        elif op not in (0x93, 0x97, 0xD5, 0xE8, 0xEA):
            raise ValueError(f"unparsed handler 0x{op:02X}: {name}")
    unresolved_subs = []
    unrecognized_subs = []
    for sub, (v, name) in enumerate(table(0x8008AB08, 9)):
        if name is None:
            continue
        if name == "?":
            unresolved_subs.append(f"0x93{sub:02X} at 0x{v:08X}")
            continue
        if match := re.fullmatch(r"Moji_draw_skip(\d+)", name):
            lengths[0x9300 + sub] = int(match[1])
        elif sub in KNOWN_SUBHANDLERS and KNOWN_SUBHANDLERS[sub][0] == name:
            lengths[0x9300 + sub] = KNOWN_SUBHANDLERS[sub][1]
        else:
            unrecognized_subs.append(f"0x93{sub:02X} ({name} at 0x{v:08X})")
    if unresolved_subs:
        raise ValueError(f"{sym_path}: unresolved subhandler(s): {', '.join(unresolved_subs)}")
    if unrecognized_subs:
        raise ValueError(f"{sym_path}: unrecognized subhandler(s): {', '.join(unrecognized_subs)}")
    return lengths


def walk(text, lengths):
    """Return button offsets and exclusive window right edges, or reject the entire span."""
    pos = choices = 0
    hits, edges = [], []
    while pos < len(text):
        op = text[pos]
        if op < 0x84:
            if op in BUTTONS:
                hits.append(pos)
            pos += 1
            continue
        if op in (0x93, 0xD5) and pos + 1 >= len(text):
            raise ValueError("short variable command")
        if op == 0x93:
            size = lengths.get(0x9300 + text[pos + 1])
        elif op == 0xD5:
            size = 2 + text[pos + 1]
        elif op in (0x97, 0xE8, 0xEA):
            size = 2 + choices
            choices = 0
        else:
            size = lengths.get(op)
        if not size or pos + size > len(text):
            raise ValueError(f"command {op:#x} at {pos:#x}")
        if op == 0x8C:
            edges.append(struct.unpack_from("<h", text, pos + 1)[0] + 12 * text[pos + 5])
        if op in (0x96, 0xAD, 0xB7):  # menu choices consumed by 97, E8 or EA
            choices += 1
        pos += size
    return hits, edges


def offsets(data, start):
    """A bank begins with little-endian offsets, including its own table size."""
    size = struct.unpack_from("<H", data, start)[0]
    if size < 2 or size % 2 or start + size >= len(data):
        raise ValueError("table size")
    entries = struct.unpack_from(f"<{size // 2}H", data, start)
    if entries[-1] + start >= len(data) or any(a >= b for a, b in zip(entries, entries[1:])):
        raise ValueError("offset order")
    return [start + x for x in entries]


def overlay_spans(data, base):
    """Find bounded texts in local offset or absolute pointer tables.

    Require at least one plausible window command in a delimited span.
    Never infer the end of a final entry from the end of an overlay.
    """
    spans = set()
    for i in range(0, len(data) - 3, 2):
        size = struct.unpack_from("<H", data, i)[0]
        if 4 <= size <= 512 and not size % 2:
            try:
                entries = offsets(data, i)
            except ValueError:
                entries = []
            spans.update(zip(entries, entries[1:]))
        if i % 4 == 0 and i + 8 <= len(data):
            a, b = struct.unpack_from("<II", data, i)
            if base <= a < b <= base + len(data):
                spans.add((a - base, b - base))
    return sorted((a, b) for a, b in spans if WINDOW.search(data, a, b))


WINDOW = re.compile(rb"\x8c.[\x00\x01].\x00[\x01-\x1b][\x01-\x14]", re.S)


def overlays(lengths):
    units = yaml.safe_load(Path("config/overlays.us.yaml").read_text())["units"]
    files = [(u["id"], ROOT / "ovl" / (u["id"] + ".bin"), int(u["vram"], 16))
             for u in units]
    files.append(("logo", ROOT / "disc/SLUS_006.03", 0x8000F800))
    for unit, path, base in files:
        data = path.read_bytes()
        spans = overlay_spans(data, base)
        signatures = [hex(m.start()) for m in WINDOW.finditer(data)]
        rejected = 0
        for a, b in spans:
            try:
                hits, edges = walk(data[a:b], lengths)
            except ValueError:
                rejected += 1
            else:
                print(unit, hex(a), "windows", len(edges), "button candidates", len(hits))
        print(unit, "window signatures", signatures, "bounded", len(spans), "unparsed", rejected)


def pixels(payload, words, height, depth):
    """Undo the loader's row-major 32-word by 32-line sector tiling."""
    if words % 32 or height % 32 or len(payload) != words * height * 2:
        raise ValueError("unparsed texture dimensions")
    rows = bytearray()
    for row in range(height):
        for col in range(words // 32):
            off = (row // 32 * (words // 32) + col) * 2048 + row % 32 * 64
            rows.extend(payload[off:off + 64])
    if depth == 8:
        return bytes(rows)
    out = bytearray(len(rows) * 2)
    out[::2] = rows.translate(bytes(i & 15 for i in range(256)))
    out[1::2] = rows.translate(bytes(i >> 4 for i in range(256)))
    return bytes(out)


def cell(image, width, x, y):
    return tuple(image[i * width + x:i * width + x + 12] for i in range(y, y + 12))


def matches(image, width, pattern):
    anchor = max(range(12), key=lambda i: len(set(pattern[i])))
    pos = anchor * width
    while (at := image.find(pattern[anchor], pos)) >= 0:
        y, x = divmod(at - anchor * width, width)
        if x + 12 <= width and cell(image, width, x, y) == pattern:
            yield x, y
        pos = at + 1


def file_sources(exe):
    """Check the static file lists and all 31 stage copies before setup overrides."""
    def read(addr, fmt):
        return struct.unpack_from("<" + fmt, exe, addr - 0x8000F800)

    def check(addr, fmt):
        values = read(addr, fmt)
        print(hex(addr), fmt, "file 24 indices", [i for i, v in enumerate(values) if v == 24])

    check(0x80089200, "18h")
    check(0x8008DB28, "5h")
    cue = struct.unpack_from("<9I", (ROOT / "ovl/st00.bin").read_bytes(), 0x1CCC0)
    print("st00 cue requests for file 24", cue.count(24))
    for i in range(31):
        size, src, dst = read(0x80089248 + i * 12, "III")
        if size:
            print("stage", i, "destination", hex(dst))
            check(src, f"{size}h")
    # Contiguous region from the first file list up to the selector table.
    check(0x80088F04, "38I")


def texts(spans, lengths, allowed_unparsed=()):
    """Walk every bounded text span. Fails closed on any unparsed span not listed in `allowed_unparsed`."""
    allowed = set(allowed_unparsed)
    counts = Counter()
    right = []
    unparsed = []
    for idx, text in enumerate(spans):
        try:
            hits, edges = walk(text, lengths)
        except ValueError as exc:
            if idx in allowed:
                counts["allowed_unparsed"] += 1
                continue
            unparsed.append(f"entry #{idx}: {exc}")
            continue
        counts["texts"] += 1
        counts["uses"] += len(hits)
        counts["prompts"] += bool(hits)
        right.extend(edges)
    if unparsed:
        raise ValueError(f"{len(unparsed)} unparsed text(s): {'; '.join(unparsed[:5])}")
    print(counts, "windows", len(right), "right", max(right, default=None))
    return counts


def survey():
    exe = (ROOT / "disc/ROCK_NEO.EXE").read_bytes()
    file_sources(exe)
    lengths = dispatch(exe)
    # Inclusive through 0x8008CE90. One word is a scalar, and some pointers repeat.
    base = 0x8000F800
    end = 0x8008CAC8
    words = struct.unpack_from("<243I", exe, end - base)
    pointers = [v for v in words if 0x8008AF48 <= v < end]
    entries = sorted(set(pointers)) + [end]
    print("main pointers", len(pointers))
    texts((exe[a - base:b - base] for a, b in zip(entries, entries[1:])), lengths)
    overlays(lengths)
    folder = ROOT / "disc/CDDATA/DAT"

    def buttons(name):
        font = walk_archive((folder / name).read_bytes())[0]
        image = pixels(font.payload, 64, 256, 4)
        return [cell(image, 256, i * 12, 48) for i in range(8)]

    patterns = buttons("KAIFONT.BIN")
    for op, other in zip(BUTTONS, buttons("FONT.BIN")):
        print("FONT", hex(op), "nonzero", sum(v != 0 for row in other for v in row),
              "matches", [hex(b) for b, p in zip(BUTTONS, patterns) if p == other])
    banks = set()
    counts = Counter()
    for path in sorted(folder.glob("*.BIN")):
        counts["archives"] += 1
        for i, chunk in enumerate(walk_archive(path.read_bytes())):
            h = chunk.header
            if h.path.lower().endswith(".msg"):
                banks.add(chunk.payload[:h.size])
                counts["chunks"] += 1
            if h.type != 1:
                continue
            words, height = h.unknown_fields[5:7]
            counts["records"] += 1
            for depth in (4, 8):
                image = pixels(chunk.payload, words, height, depth)
                for op, pattern in zip(BUTTONS, patterns):
                    for xy in matches(image, words * 16 // depth, pattern):
                        print("match", path.name, i, depth, hex(op), xy)
                        counts["matches"] += 1
    print("textures", counts, "exact matches", counts["matches"])
    print("distinct banks", len(banks))
    spans = []
    for bank in sorted(banks):
        entries = offsets(bank, 0) + [len(bank)]
        spans.extend(bank[a:b] for a, b in zip(entries, entries[1:]))
    texts(spans, lengths)


if __name__ == "__main__":
    survey()
