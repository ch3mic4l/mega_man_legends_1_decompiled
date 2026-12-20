#!/usr/bin/env python3
"""Reference memory-card image rules, written from psx-spx and the T1 measurements alone (M7 task 19, T2; docs/pc-card.md, "Memory card",
"T2: image core").

    .venv/bin/python tools/pc/mcd_ref.py replay IMAGE OPS OUT     play an operation file on an image, write one result line per operation

The second reading of the image rules: the C core (src/pc/card/mcd.c) is not ported from this file and this file shares nothing with
tools/pc/mcd_inspect.py (the T1 structural reader and image builder: its formulas, tables and parsers are not used here). Sources, quoted:

psx-spx, "Memory Card Data Format" (https://psx-spx.consoledev.net/ps1/sio/controllersandmemorycards/memory-card-data-format/):
  "Total Memory 128KB = 131072 bytes = 20000h bytes", "1 Block 8KB = 8192 bytes = 2000h bytes", "1 Frame 128 bytes = 80h bytes";
  "The first block is used as Directory, the remaining 15 blocks are containing Files, each file can occupy one or more blocks."
  Header frame (block 0, frame 0): "Memory Card ID (ASCII "MC")", "Unused (zero)" at 02h-7Eh, checksum at 7Fh "(all above bytes XORed with
  each other) (usually 0Eh)".
  Directory frames (block 0, frames 1-15), block allocation state at 00h-03h: "00000051h - In use ;first-or-only block of a file",
  "00000052h - In use ;middle block of a file (if 3 or more blocks)", "00000053h - In use ;last block of a file (if 2 or more blocks)",
  "000000A0h - Free ;freshly formatted", "000000A1h - Free ;deleted (first-or-only block of file)", "000000A2h - Free ;deleted (middle
  block of file)", "000000A3h - Free ;deleted (last block of file)"; "Filesize in bytes (2000h..1E000h; in multiples of 8Kbytes)" at
  04h-07h; "Pointer to the NEXT block number (minus 1) used by the file (ie. 0..14 for Block Number 1..15) (or FFFFh if last-or-only
  block)" at 08h-09h; "Filename in ASCII, terminated by 00h (max 20 chars, plus ending 00h)" at 0Ah-1Eh; checksum at 7Fh. "Filesize
  [04h..07h] and Filename [0Ah..1Eh] are stored only in the first directory entry of a file (ie. with State=51h or A1h), other
  directory entries have that bytes zero-filled."
  Broken sector list (frames 16-35): "Broken Sector Number (Block*64+Frame) (FFFFFFFFh=None)" at 00h-03h, checksum at 7Fh. Frames 36-55:
  replacement data, "usually FFh-filled, if there's no broken sector". Frames 56-62: "Unused (usually FFh-filled)". Frame 63: "Write
  test. Usually same as Block 0 ("MC", 253 zero-bytes, plus checksum 0Eh)."
psx-spx, "BIOS File Functions" (https://psx-spx.consoledev.net/ps1/kernelbios/file-functions/): open "bit9 0=Open Existing File, 1=Create New
  file (memory card only)", "bit16-31 Number of memory card blocks for a new file on the memory card"; "Read per $0080 bytes from memory
  card"; "Write to the memory card per $0080 bytes"; firstfile: "'*' means to ignore ALL following characters" and "'?' is meant to
  ignore a single character cell"; DIRENTRY: 00h-13h filename (null-terminated), 14h file attribute, 18h file size, 1Ch pointer to next
  direntry, 20h first sector number, 24h reserved; `format`: "Erases all files on the device".

Where psx-spx is silent the choice follows the T1 captures (docs/pc-card.md, "Measured record, T1"), marked [M], or is a stated assumption
[A]:
  * `format` writes frames 0-35 only (header, 15 free directory frames, 20 empty broken-sector frames) and leaves frames 36-63 and every
    data block as they were [M]; the empty broken-sector frame is FFFFFFFFh at +0, FFFFh at +8, zeros else, its sum 00h [M: the frame a
    format of an all-zero card produced is the same frame, by its FNV-1a].
  * The header's sum is not checked, the card is used [M]; "formatted" is the "MC" in bytes 0-1 [A: only an all-zero frame 0 was seen
    refused].
  * A directory frame with a wrong sum is not listed and not openable, and create takes its block (it is free) [M: baddir, DASH00's
    frame 1 bad, the created file went into block 1].
  * Create takes the lowest free blocks in ascending order [M for 1-3 contiguous blocks, A for a fragmented set], does not clear data [M],
    writes whole frames (zero padding) [A]; an existing name or too few free blocks is refused [M: -1].
  * A read or write that starts at or after the end of the file is refused [M]; one that starts inside and runs past the end is refused
    here and the image is not touched [deviation: the original transfers on, and a 0x4000-byte write into a one-block file destroyed
    block 0]. The end of a file is the smaller of its directory size and its chain's length [A].
  * Wildcards: `*` matches the rest of the name, the empty rest included [A]; `?` one character, and psx-spx's documented bug: "If '?'
    matches the ending 00h byte of a name, then any further characters in the search expression are ignored (eg. 'FILE?.DAT' would match
    to 'FILE2.DAT', but accidently also to 'FILE')." [psx-spx, "BIOS File Functions"; not contradicted by the five patterns of the
    `populated` capture, which never put a '?' at a name's end].
  * DIRENTRY: name (20 bytes, zero padded [A]) at +0, attribute 50h at +14h, size at +18h, first sector 64 * block at +20h; +1Ch and +24h
    are not written [M].

`Rules` holds every rule above as a switch, so a test can make one rule wrong and require that the tests notice (tests/test_mcd_ref.py).

Operation file (text, one operation a line, `#` starts a comment; names and patterns have no spaces; numbers decimal, `0x` hex):
    format | fresh | find NAME | first PATTERN | next | create NAME BLOCKS | chain BLOCK | free | match PATTERN NAME
    read BLOCK POS LEN | write BLOCK POS LEN SEED | rsec SECTOR | wsec SECTOR SEED | poke OFFSET HEXBYTES | dirw FRAME STATE SIZE NEXT NAME SUM
`BLOCK` is the first block of a file; `write` data byte i is `(SEED * 31 + i * 7 + (i >> 8)) & 255`, `wsec`'s the same for i < 128; `dirw`
writes a directory frame (`NAME` `-` = empty, the frame's byte 127 = SUM, which the operation file carries so that the player needs no
checksum). The result line of operation i is `i op CODE [fields] img=CRC32`, the CRC-32 of the whole image after the operation; the same text
comes from the C player (`pc_cardtest --replay`).

The whole file is checked before the first operation runs (`parse_ops`); a malformed one is a setup error, exit 2, no output file, and
`pc_cardtest --replay` applies the same rules with the same messages: a line has at most 500 characters, each tab or 0x20..0x7E (a `\r` only
as the last one before the newline); an operation takes exactly the arguments of the list above (a number is `0`, decimal without a
leading zero or `0x` hex, 0..0xFFFFFFFF; `read`/`write` lengths at most 131072; `poke`'s bytes are an even number of hex digits, at least
two, and must lie inside the image; `dirw`: FRAME 1..15, NEXT at most 0xFFFF, SUM at most 255, NAME `-` or at most 20 characters).

Exit 0 / 1 / 2 (usage, setup error, an output path outside build/).
"""
import argparse
import dataclasses
import re
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import buildpath  # noqa: E402

CARD_BYTES = 128 * 1024
FRAME_BYTES = 128
BLOCK_BYTES = 64 * FRAME_BYTES
DATA_BLOCKS = 15


class SetupError(Exception):
    pass


@dataclasses.dataclass(frozen=True)
class Rules:
    """Every rule the reference applies, as a switch (the defaults are the rules); a test sets one to its wrong value."""
    xor_bytes: int = 127                          # the checksum covers bytes 0..xor_bytes-1 of a frame (psx-spx: all bytes above 7Fh)
    free_states: tuple = (0xA0, 0xA1, 0xA2, 0xA3)
    bad_sum_is_free: bool = True                  # [M] create takes the block of a directory frame with a wrong sum
    list_bad_sum: bool = False                    # a frame with a wrong sum is listed anyway (wrong)
    question_at_nul: str = "ignore_rest"          # a '?' facing the name's terminator: "ignore_rest" (psx-spx), "reject", "empty" (one more step)
    star_matches_empty: bool = True
    star_keeps_matching: bool = False             # '*' only ignores the next character, the rest is compared (wrong)
    sector_scale: int = 64                        # the first sector of a block is sector_scale * block
    format_frames: int = 36                       # [M] format writes frames 0..35 only
    header_checked: bool = False                  # [M] a wrong header sum does not matter
    next_is_minus_one: bool = True                # the next pointer is the block number minus 1
    create_clears_data: bool = False              # [M] create does not clear the data blocks
    end_is_size_only: bool = False                # the end of a file is the directory size alone (default: the smaller of size and chain)
    refuse_overrun: bool = True
    direntry_attribute: int = 0x50
    middle_state: int = 0x52
    last_state: int = 0x53


DEFAULT = Rules()
CODES = ("OK", "NOMORE", "UNFORMATTED", "NOTFOUND", "EXISTS", "FULL", "NAME", "ARG", "PASTEND", "OVERRUN", "CHAIN")


def le(n, width):
    return int(n).to_bytes(width, "little")


def xor_of(data, upto):
    x = 0
    for b in bytes(data)[:upto]:
        x ^= b
    return x


class Card:
    """A card image (a bytearray of 131,072 bytes) and the operations on it. Methods return plain values: a code from CODES and what
    the operation produced."""

    def __init__(self, image=None, rules=DEFAULT):
        self.rules = rules
        self.img = bytearray(CARD_BYTES) if image is None else bytearray(image)
        if len(self.img) != CARD_BYTES:
            raise SetupError(f"an image is {CARD_BYTES} bytes, not {len(self.img)}")
        self.search = None

    # ---- frames ---------------------------------------------------------------------------------------------------------------
    def frame(self, n):
        return self.img[n * FRAME_BYTES:(n + 1) * FRAME_BYTES]

    def put_frame(self, n, data):
        assert len(data) == FRAME_BYTES
        self.img[n * FRAME_BYTES:(n + 1) * FRAME_BYTES] = data

    def sealed(self, body):
        """`body` (up to 127 bytes, zero padded) as a frame whose last byte is the checksum."""
        f = bytearray(FRAME_BYTES)
        f[:len(body)] = body
        f[FRAME_BYTES - 1] = xor_of(f, self.rules.xor_bytes)
        return f

    def sum_ok(self, n):
        f = self.frame(n)
        return f[FRAME_BYTES - 1] == xor_of(f, self.rules.xor_bytes)

    # ---- the header and `format` ----------------------------------------------------------------------------------------------
    def formatted(self):
        f = self.frame(0)
        if f[0:2] != b"MC":
            return False
        return (not self.rules.header_checked) or self.sum_ok(0)

    def format(self):
        header = self.sealed(b"MC")
        free_dir = self.sealed(le(0xA0, 4) + le(0, 4) + le(0xFFFF, 2))
        no_broken = self.sealed(le(0xFFFFFFFF, 4) + le(0, 4) + le(0xFFFF, 2))
        frames = [header] + [free_dir] * 15 + [no_broken] * 20
        for n, f in enumerate(frames[:self.rules.format_frames]):
            self.put_frame(n, f)
        for n in range(len(frames), self.rules.format_frames):      # only a wrong rule gets here: the frames after the broken list
            self.put_frame(n, bytes([0xFF]) * FRAME_BYTES)
        return "OK"

    def fresh(self):
        self.img = bytearray(CARD_BYTES)
        self.format()
        self.put_frame(63, self.frame(0))
        return "OK"

    # ---- the directory --------------------------------------------------------------------------------------------------------
    def entry(self, k):
        """The directory frame of block k (1..15) decoded."""
        f = self.frame(k)
        raw_name = bytes(f[10:30]).split(b"\0")[0]
        return {"state": int.from_bytes(f[0:4], "little"), "size": int.from_bytes(f[4:8], "little"),
                "next": int.from_bytes(f[8:10], "little"), "name": raw_name.decode("latin-1"), "ok": self.sum_ok(k)}

    def is_free(self, k):
        e = self.entry(k)
        if not e["ok"] and self.rules.bad_sum_is_free:
            return True
        return e["state"] in self.rules.free_states

    def is_listed(self, k):
        e = self.entry(k)
        return e["state"] == 0x51 and (e["ok"] or self.rules.list_bad_sum)

    def free_count(self):
        return sum(1 for k in range(1, DATA_BLOCKS + 1) if self.is_free(k))

    def listed(self):
        return [k for k in range(1, DATA_BLOCKS + 1) if self.is_listed(k)]

    def find(self, name):
        if not self.formatted():
            return "UNFORMATTED", None
        for k in self.listed():
            if self.entry(k)["name"] == name:
                return "OK", self.listing_of(k)
        return "NOTFOUND", None

    def listing_of(self, k):
        e = self.entry(k)
        return {"name": e["name"], "size": e["size"], "block": k}

    # ---- wildcards and the search ---------------------------------------------------------------------------------------------
    def matches(self, pattern, name):
        r = self.rules
        i = 0
        while True:
            p = pattern[i] if i < len(pattern) else None
            c = name[i] if i < len(name) else None
            if p == "*" and r.star_keeps_matching:
                p = "?"                                   # wrong: '*' stands for one character and the comparison goes on
            if p == "*":
                return r.star_matches_empty or c is not None
            if p is None:
                return c is None
            if c is None:
                if p == "?" and r.question_at_nul == "ignore_rest":
                    return True                           # psx-spx: the rest of the search expression is ignored
                if p == "?" and r.question_at_nul == "empty":
                    i += 1
                    continue
                return False
            if p != "?" and p != c:
                return False
            i += 1

    def first(self, pattern):
        if len(pattern) > 32:
            return "NAME", None
        self.search = [pattern, 1]
        return self.step()

    def next(self):
        if self.search is None:
            return "NOMORE", None
        return self.step()

    def step(self):
        if not self.formatted():
            return "UNFORMATTED", None
        pattern, at = self.search
        while at <= DATA_BLOCKS:
            k = at
            at += 1
            if self.is_listed(k) and self.matches(pattern, self.entry(k)["name"]):
                self.search[1] = at
                return "OK", self.listing_of(k)
        self.search = None
        return "NOMORE", None

    def direntry(self, listing):
        """The 40 bytes of DIRENTRY a search fills in a buffer that held 0xA5 everywhere (the untouched bytes show as such)."""
        d = bytearray([0xA5]) * 0x28
        name = listing["name"].encode("latin-1")[:20]
        d[0:20] = name + bytes(20 - len(name))
        d[0x14:0x18] = le(self.rules.direntry_attribute, 4)
        d[0x18:0x1C] = le(listing["size"], 4)
        d[0x20:0x24] = le(self.rules.sector_scale * listing["block"], 4)
        return d

    # ---- create ---------------------------------------------------------------------------------------------------------------
    def create(self, name, blocks):
        if not self.formatted():
            return "UNFORMATTED", None
        if not 1 <= blocks <= DATA_BLOCKS:
            return "ARG", None
        if not 1 <= len(name) <= 20:
            return "NAME", None
        if self.find(name)[0] == "OK":
            return "EXISTS", None
        free = [k for k in range(1, DATA_BLOCKS + 1) if self.is_free(k)]
        if len(free) < blocks:
            return "FULL", None
        use = free[:blocks]
        for i, k in enumerate(use):
            if blocks == 1 or i == 0:
                state = 0x51
            elif i == blocks - 1:
                state = self.rules.last_state
            else:
                state = self.rules.middle_state
            if i + 1 < blocks:
                nxt = use[i + 1] - (1 if self.rules.next_is_minus_one else 0)
            else:
                nxt = 0xFFFF
            body = le(state, 4) + le(blocks * BLOCK_BYTES if i == 0 else 0, 4) + le(nxt, 2)
            if i == 0:
                body += name.encode("latin-1")
            self.put_frame(k, self.sealed(body))
            if self.rules.create_clears_data:
                self.img[k * BLOCK_BYTES:(k + 1) * BLOCK_BYTES] = bytes(BLOCK_BYTES)
        return "OK", use[0]

    # ---- files ----------------------------------------------------------------------------------------------------------------
    def chain(self, first):
        """The blocks of the file whose first directory frame is `first`, in order: (code, blocks)."""
        if not 1 <= first <= DATA_BLOCKS:
            return "ARG", None
        order = []
        k = first
        while True:
            e = self.entry(k)
            if not e["ok"] or k in order:
                return "CHAIN", None
            wanted_first = not order
            if wanted_first and e["state"] != 0x51:
                return "CHAIN", None
            ends = e["next"] == 0xFFFF
            if not wanted_first:
                if e["state"] == self.rules.last_state:
                    if not ends:
                        return "CHAIN", None
                elif e["state"] != self.rules.middle_state or ends:
                    return "CHAIN", None
            order.append(k)
            if ends:
                return "OK", order
            if e["next"] > DATA_BLOCKS - 1:
                return "CHAIN", None
            k = e["next"] + (1 if self.rules.next_is_minus_one else 0)

    def span(self, first, pos, length):
        """(code, blocks): the chain and the range checks of a read or write."""
        code, order = self.chain(first)
        if code != "OK":
            return code, None
        size = self.entry(first)["size"]
        end = size if self.rules.end_is_size_only else min(size, len(order) * BLOCK_BYTES)
        if pos >= end:
            return "PASTEND", None
        if pos + length > end:
            if self.rules.refuse_overrun:
                return "OVERRUN", None
            return "OK", order
        return "OK", order

    def read(self, first, pos, length):
        code, order = self.span(first, pos, length)
        if code != "OK":
            return code, None
        out = bytearray()
        for p in range(pos, pos + length):
            out.append(self.img[order[p // BLOCK_BYTES] * BLOCK_BYTES + p % BLOCK_BYTES])
        return "OK", bytes(out)

    def write(self, first, pos, data):
        code, order = self.span(first, pos, len(data))
        if code != "OK":
            return code
        for i, b in enumerate(data):
            p = pos + i
            self.img[order[p // BLOCK_BYTES] * BLOCK_BYTES + p % BLOCK_BYTES] = b
        return "OK"

    def read_sector(self, s):
        if not 0 <= s < CARD_BYTES // FRAME_BYTES:
            return "ARG", None
        return "OK", bytes(self.frame(s))

    def write_sector(self, s, data):
        if not 0 <= s < CARD_BYTES // FRAME_BYTES:
            return "ARG"
        self.put_frame(s, data)
        return "OK"


def pattern_bytes(seed, n):
    return bytes(((seed * 31 + i * 7 + (i >> 8)) & 255) for i in range(n))


NUMBER = re.compile(r"(0|[1-9][0-9]*|0[xX][0-9a-fA-F]+)\Z")
HEXBYTES = re.compile(r"([0-9a-fA-F]{2})+\Z")
MAX_LINE = 500
# argument kinds per operation: n number, s word, h hex bytes
SIGNATURE = {"format": "", "fresh": "", "find": "s", "first": "s", "next": "", "create": "sn", "chain": "n", "free": "", "match": "ss",
             "read": "nnn", "write": "nnnn", "rsec": "n", "wsec": "nn", "poke": "nh", "dirw": "nnnnsn"}


def parse_number(text):
    if not NUMBER.match(text):
        raise ValueError(f"bad number {text[:40]!r}")
    try:
        n = int(text, 16 if text[:2] in ("0x", "0X") else 10)
    except ValueError:  # only past Python's 4300-digit limit, far past 0xFFFFFFFF (m7-parsercorpus1)
        raise ValueError(f"number {text[:40]!r} is past 0xFFFFFFFF") from None
    if n > 0xFFFFFFFF:
        raise ValueError(f"number {text[:40]!r} is past 0xFFFFFFFF")
    return n


def parse_line(line):
    """One operation line (no comment, no line ending) -> (op, args) or None for an empty one; ValueError says what is wrong."""
    words = line.split()
    if not words:
        return None
    op, args = words[0], words[1:]
    if op not in SIGNATURE:
        raise ValueError(f"unknown operation {op[:40]!r}")
    kinds = SIGNATURE[op]
    if len(args) != len(kinds):
        raise ValueError(f"{op} takes {len(kinds)} argument{'' if len(kinds) == 1 else 's'}, got {len(args)}")
    out = []
    for kind, a in zip(kinds, args):
        if kind == "n":
            out.append(parse_number(a))
        elif kind == "h":
            if not HEXBYTES.match(a):
                raise ValueError(f"bad hex bytes {a[:40]!r}")
            out.append(bytes.fromhex(a))
        else:
            out.append(a)
    if op in ("read", "write") and out[2] > CARD_BYTES:
        raise ValueError(f"{op} length {out[2]} is more than {CARD_BYTES}")
    if op == "poke" and out[0] + len(out[1]) > CARD_BYTES:
        raise ValueError("poke past the image")
    if op == "dirw":
        if not 1 <= out[0] <= DATA_BLOCKS:
            raise ValueError(f"dirw frame {out[0]} is not 1..{DATA_BLOCKS}")
        if out[3] > 0xFFFF:
            raise ValueError(f"dirw next {out[3]} is past 0xFFFF")
        if len(out[4]) > 20:
            raise ValueError("dirw name is longer than 20 characters")
        if out[5] > 255:
            raise ValueError(f"dirw sum {out[5]} is past 255")
    return op, out


def parse_ops(text):
    """The operation file's text -> [(op, args)], every line checked before anything runs; SetupError names the line."""
    ops = []
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    for lineno, line in enumerate(lines, 1):
        if line.endswith("\r"):
            line = line[:-1]
        if len(line) > MAX_LINE:
            raise SetupError(f"line {lineno}: line too long")
        for ch in line:
            if ch != "\t" and not " " <= ch <= "~":
                raise SetupError(f"line {lineno}: bad character 0x{ord(ch):02x}")
        try:
            parsed = parse_line(line.split("#", 1)[0])
        except ValueError as e:
            raise SetupError(f"line {lineno}: {e}") from e
        if parsed:
            ops.append(parsed)
    return ops


def play(card, ops_text):
    """Runs the operation file's text on `card` (the whole file is checked first: `parse_ops`); returns the result lines."""
    out = []
    for n, (op, a) in enumerate(parse_ops(ops_text)):
        fields = ""
        listing = None
        if op == "format":
            code = card.format()
        elif op == "fresh":
            code = card.fresh()
        elif op == "find":
            code, listing = card.find(a[0])
        elif op == "first":
            code, listing = card.first(a[0])
        elif op == "next":
            code, listing = card.next()
        elif op == "create":
            code, first = card.create(a[0], a[1])
            if first is not None:
                fields = f" block={first}"
        elif op == "chain":
            code, order = card.chain(a[0])
            if order is not None:
                fields = " blocks=" + ",".join(map(str, order))
        elif op == "free":
            code, fields = "OK", f" free={card.free_count()}"
        elif op == "match":
            code, fields = "OK", f" match={int(card.matches(a[0], a[1]))}"
        elif op == "read":
            code, data = card.read(a[0], a[1], a[2])
            if data is not None:
                fields = f" crc={zlib.crc32(data):08x}"
        elif op == "write":
            code = card.write(a[0], a[1], pattern_bytes(a[3], a[2]))
        elif op == "rsec":
            code, data = card.read_sector(a[0])
            if data is not None:
                fields = f" crc={zlib.crc32(data):08x}"
        elif op == "wsec":
            code = card.write_sector(a[0], pattern_bytes(a[1], FRAME_BYTES))
        elif op == "poke":
            card.img[a[0]:a[0] + len(a[1])] = a[1]
            code = "OK"
        else:   # dirw
            k, state, size, nxt, name, total = a
            raw_name = b"" if name == "-" else name.encode("latin-1")
            f = bytearray(FRAME_BYTES)
            f[0:4], f[4:8], f[8:10] = le(state, 4), le(size, 4), le(nxt, 2)
            f[10:10 + len(raw_name)] = raw_name
            f[127] = total
            card.put_frame(k, f)
            code = "OK"
        if listing is not None:
            fields = f" name={listing['name']} size={listing['size']} block={listing['block']} de={bytes(card.direntry(listing)).hex()}"
        out.append(f"{n} {op} {code}{fields} img={zlib.crc32(bytes(card.img)):08x}")
    return out


def replay_files(image, ops, out, rules=DEFAULT, build=None):
    build = ROOT / "build" if build is None else Path(build)
    target = buildpath.under_build(out, "OUT", build=build, error=SetupError)
    buildpath.check_output_file(target, "OUT", SetupError)
    card = Card(Path(image).read_bytes(), rules)
    lines = play(card, Path(ops).read_bytes().decode("latin-1"))
    try:
        target.parent.mkdir(parents=True, exist_ok=True)
    except OSError as e:
        raise SetupError(f"OUT {target}: {e.strerror or e}") from e
    buildpath.publish_confined(target, "".join(ln + "\n" for ln in lines), "OUT", build=build, error=SetupError)
    return lines


def cli(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("replay")
    r.add_argument("image")
    r.add_argument("ops")
    r.add_argument("out")
    a = ap.parse_args(argv)
    try:
        lines = replay_files(a.image, a.ops, a.out)
    except (SetupError, OSError) as e:
        print(f"mcd_ref: setup error: {e}", file=sys.stderr)
        return 2
    print(f"mcd_ref: {len(lines)} operations")
    return 0


if __name__ == "__main__":
    sys.exit(cli())
