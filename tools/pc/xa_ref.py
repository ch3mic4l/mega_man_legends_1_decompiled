#!/usr/bin/env python3
"""Reference XA-ADPCM decoder, written from psx-spx alone (M6 exit test 4; docs/pc-port/cd-layer.md, "CD layer", "XA").

    .venv/bin/python tools/pc/xa_ref.py inventory --cue FILE --lba N --count N
    .venv/bin/python tools/pc/xa_ref.py decode --cue FILE --lba N --count N --file F --channel C --out OUT.pcm [--wav OUT.wav]

Sources: psx-spx, "CDROM XA Subheader, File, Channel, Interleave" (the subheader bytes, the submode and coding-info bits),
"CDROM XA Audio ADPCM Compression" (the 128-byte sound groups, the header bytes, the data words, `decode_sector`,
`decode_28_nibbles`, the pos/neg tables, "Old/Older Values") and "CDROM Sector Encoding" (the raw sector layout), all from the
CDROM format page. No other implementation was read; the C decoder (src/pc/cd/xa.c) is a second reading of the same text and
is not ported from this file. Where psx-spx is silent the choice is marked [A] here and in the doc.

The decoder works on the raw 2352-byte sectors the CD layer reads. Selecting a stream follows the drive's filter (docs/pc-port/cd-layer.md
"CD layer": an audio+real-time sector is a Mode 2 sector whose submode has bits 2 and 6; Setfilter's file and channel must match).

Output of `decode`: raw S16LE samples in the decoder's native layout (mono: one sample per frame; stereo: left, right), the
sectors one after another. `--wav` writes them as a WAV file at the stream's source rate (only when the coding byte never
changes).

The decoded samples are game data: `--out` (.pcm) and `--wav` (.wav) must lie in an existing directory lexically under the repository's build/,
with build/ itself not a symbolic link and none among the components below it; they are opened without following a link, only if plain files
with one hard link, and truncated after the checks (docs/pc-port.md, "XA"). Everything here is stdlib only.

Exit 0 / 1 (a failed run) / 2 (usage, setup error or an output destination refused).
"""
import argparse
import os
import stat
import struct
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

SECTOR = 2352
GROUPS = 0x12                     # psx-spx: "Each sector consists of 12h 128-byte portions"
GROUP_BYTES = 128
DATA_OFFSET = 12 + 4 + 8          # psx-spx decode_sector: "src=src+12+4+8 ;skip sync,header,subheader"
OFF_MODE = 15                     # the header's mode byte (psx-spx, sector encoding: "Header (Minute,Second,Sector,Mode=02h)")
OFF_SUB = 16                      # the subheader: file, channel, submode, coding
SM_AUDIO = 0x04                   # psx-spx submode bit 2
SM_RT = 0x40                      # psx-spx submode bit 6
SM_EOF = 0x80
SM_EOR = 0x01
SM_FORM2 = 0x20

# psx-spx, "Pos/neg Tables": the first four entries (XA-ADPCM has only four filters)
POS = (0, 60, 115, 98)
NEG = (0, 0, -52, -55)


class XaError(Exception):
    pass


# ---- the subheader ------------------------------------------------------------------------------------------------------------

def subheader(raw):
    """(file, channel, submode, coding) of a raw sector."""
    return raw[OFF_SUB], raw[OFF_SUB + 1], raw[OFF_SUB + 2], raw[OFF_SUB + 3]


def is_xa_audio(raw):
    """The drive's test (psx-spx, "Data/ADPCM Sector Filtering/Delivery"): Mode 2 header, submode audio and real-time."""
    return raw[OFF_MODE] == 2 and (raw[OFF_SUB + 2] & (SM_AUDIO | SM_RT)) == (SM_AUDIO | SM_RT)


def coding_format(coding):
    """(channels, rate, bits) from the coding-info byte (psx-spx, "4th Subheader byte"): bits 0-1 mono/stereo (0, 1; 2-3
    reserved), bit 2 sample rate (0 = 37800 Hz, 1 = 18900 Hz; the table writes the field as "2-2" but lists 2-3 as reserved, so
    [A] bits 2-3 are one field), bits 4-5 bits per sample (0 = 4, 1 = 8; 2-3 reserved). Emphasis (bit 6) is not decoded [A]:
    psx-spx says its formula is unknown. None for a reserved value."""
    ms = coding & 3
    rate = (coding >> 2) & 3
    bits = (coding >> 4) & 3
    if ms > 1 or rate > 1 or bits > 1:
        return None
    return (1, 2)[ms], (37800, 18900)[rate], (4, 8)[bits]


# ---- the decoder --------------------------------------------------------------------------------------------------------------

def s_nibble(v):
    """psx-spx `signed4bit`."""
    return v - 16 if v >= 8 else v


def s_byte(v):
    return v - 256 if v >= 128 else v


def clamp16(v):
    return -0x8000 if v < -0x8000 else (0x7FFF if v > 0x7FFF else v)


def decode_unit(header, samples, bits, old, older):
    """One sound unit: 28 samples. `header` is the header byte of the unit (psx-spx "XA-ADPCM Header Bytes": bits 0-3 shift,
    4-5 filter), `samples` the 28 raw values (signed), `bits` 4 or 8, old/older the history. Returns (out, old, older).

    psx-spx: "The 4bit (or 8bit) samples are expanded to 16bit by left-shifting them by 12 (or 8), that 16bit value is then
    right-shifted by the selected 'shift' amount", "reserved shift values 13..15 will act same as shift=9"; the pseudo-code
    `s = (t SHL shift) + ((old*f0 + older*f1+32)/64)` with `shift = 12 - (header AND 0Fh)` is the same thing for shifts 0..12
    in 4-bit mode. [A] the `/64` is a floor division (an arithmetic shift right by 6): the "+32" is the rounding term of a
    shift; psx-spx does not say how a negative sum rounds."""
    rng = header & 0x0F
    if rng > 12:
        rng = 9
    filt = (header >> 4) & 3
    f0, f1 = POS[filt], NEG[filt]
    base = 12 if bits == 4 else 8
    out = []
    for t in samples:
        s = ((t << base) >> rng) + ((old * f0 + older * f1 + 32) >> 6)
        s = clamp16(s)
        out.append(s)
        older, old = old, s
    return out, old, older


class StreamState:
    """The decoder state of one stream: the old/older history of each channel (psx-spx "Old/Older Values": "the incoming old/older
    values are usually that from the previous part ... or whatever (in case there was no previous part) (ie. maybe zero on
    power-up?)"). [A] zero at the first sector of a stream, carried across sound groups and sectors, zeroed again when the
    stream's identity changes: another file, channel or coding byte than the previous sector's."""

    def __init__(self):
        self.reset()

    def reset(self):
        self.hist = [[0, 0], [0, 0]]    # per channel: [old, older]; a mono stream uses channel 0
        self.identity = None


def decode_sector(raw, state):
    """Decode one raw audio sector with `state`. Returns (coding, channels, rate, pcm) where pcm is the list of S16 values
    in native layout (mono: one per frame; stereo: left, right interleaved), or None when the coding byte is reserved (the
    sector is skipped and the state is left alone [A])."""
    if len(raw) != SECTOR:
        raise XaError(f"a raw sector is {SECTOR} bytes, got {len(raw)}")
    file, channel, _sm, coding = subheader(raw)
    fmt = coding_format(coding)
    if fmt is None:
        return None
    channels, rate, bits = fmt
    ident = (file, channel, coding)
    if state.identity != ident:
        state.hist = [[0, 0], [0, 0]]
        state.identity = ident
    units = 8 if bits == 4 else 4
    pcm = []
    for g in range(GROUPS):
        base = DATA_OFFSET + g * GROUP_BYTES
        group = raw[base:base + GROUP_BYTES]
        # the 28 data words (psx-spx: "followed by twentyeight data words", at 10h..7Fh, 32 bit little endian)
        words = struct.unpack_from("<28I", group, 0x10)
        per_unit = []
        for k in range(units):
            hdr = group[4 + k]     # psx-spx: 04h..0Bh the headers of the units 1..8; 00h..03h and 0Ch..0Fh are copies
            if bits == 4:
                vals = [s_nibble((w >> (4 * k)) & 0xF) for w in words]
            else:
                vals = [s_byte((w >> (8 * k)) & 0xFF) for w in words]
            # psx-spx: "1st Block/Mono, or 1st Block/Left", "2nd Block/Mono, or 1st Block/Right", ...: a stereo stream
            # alternates left, right; a mono stream is the units in order
            ch = (k & 1) if channels == 2 else 0
            h = state.hist[ch]
            out, h[0], h[1] = decode_unit(hdr, vals, bits, h[0], h[1])
            per_unit.append((ch, out))
        if channels == 1:
            for _ch, out in per_unit:
                pcm.extend(out)
        else:
            left = [s for ch, out in per_unit if ch == 0 for s in out]
            right = [s for ch, out in per_unit if ch == 1 for s in out]
            for a, b in zip(left, right):
                pcm.append(a)
                pcm.append(b)
    return coding, channels, rate, pcm


def pcm_bytes(pcm):
    return struct.pack(f"<{len(pcm)}h", *pcm)


# ---- images and streams -----------------------------------------------------------------------------------------------------

def cue_bin(cue_path):
    """The BIN file named by a one-track CUE sheet (FILE "x" BINARY / TRACK 01 MODE2/2352 / INDEX 01 00:00:00), opened by the
    caller read-only. LBA l is at byte l * 2352 (the CD layer's convention)."""
    cue = Path(cue_path)
    name = None
    for line in cue.read_text().splitlines():
        t = line.split()
        if t and t[0].upper() == "FILE":
            q = line.index('"')
            name = line[q + 1:line.index('"', q + 1)]
    if name is None:
        raise XaError(f"{cue}: no FILE line")
    return cue.parent / name


class Image:
    """Read-only raw sectors of a BIN."""

    def __init__(self, cue_path):
        self.path = cue_bin(cue_path)
        self.f = open(self.path, "rb")
        self.f.seek(0, 2)
        size = self.f.tell()
        if size % SECTOR:
            raise XaError(f"{self.path}: size is not a multiple of {SECTOR}")
        self.sectors = size // SECTOR

    def read(self, lba):
        if not 0 <= lba < self.sectors:
            raise XaError(f"sector {lba} is outside the image ({self.sectors} sectors)")
        self.f.seek(lba * SECTOR)
        raw = self.f.read(SECTOR)
        if len(raw) != SECTOR:
            raise XaError(f"short read at sector {lba}")
        return raw

    def close(self):
        self.f.close()


def inventory(image, lba, count):
    """Counts only, per (file, channel) of the audio+real-time sectors in [lba, lba+count) and for the rest. Returns
    ({(file, channel): {...}}, {"other": {...}})."""
    streams = {}
    other = {"sectors": 0, "submodes": {}, "mode_bytes": {}}
    for n in range(lba, lba + count):
        raw = image.read(n)
        file, channel, sm, coding = subheader(raw)
        if not is_xa_audio(raw):
            other["sectors"] += 1
            other["submodes"][sm] = other["submodes"].get(sm, 0) + 1
            other["mode_bytes"][raw[OFF_MODE]] = other["mode_bytes"].get(raw[OFF_MODE], 0) + 1
            continue
        s = streams.setdefault((file, channel), {"sectors": 0, "codings": {}, "submodes": {}, "copy_mismatch_groups": 0,
                                                 "unused_header_bits": 0, "subheader_copy_mismatch": 0, "first": n, "last": n})
        s["sectors"] += 1
        s["last"] = n
        s["codings"][coding] = s["codings"].get(coding, 0) + 1
        s["submodes"][sm] = s["submodes"].get(sm, 0) + 1
        if raw[OFF_SUB:OFF_SUB + 4] != raw[OFF_SUB + 4:OFF_SUB + 8]:
            s["subheader_copy_mismatch"] += 1
        fmt = coding_format(coding)
        for g in range(GROUPS):
            grp = raw[DATA_OFFSET + g * GROUP_BYTES:DATA_OFFSET + (g + 1) * GROUP_BYTES]
            if grp[0:4] != grp[4:8] or (fmt and fmt[2] == 4 and grp[12:16] != grp[8:12]):
                s["copy_mismatch_groups"] += 1
            if any(b & 0xC0 for b in grp[4:12 if (fmt is None or fmt[2] == 4) else 8]):
                s["unused_header_bits"] += 1
    return streams, other


def decode_stream(image, lba, count, file, channel):
    """Decode (file, channel) of the sectors [lba, lba+count) the way the drive's filter selects them. Returns (pcm bytes,
    [(coding, frames)] per decoded sector, skipped_reserved)."""
    state = StreamState()
    chunks, info, skipped = [], [], 0
    for n in range(lba, lba + count):
        raw = image.read(n)
        if not is_xa_audio(raw) or subheader(raw)[:2] != (file, channel):
            continue
        r = decode_sector(raw, state)
        if r is None:
            skipped += 1
            continue
        coding, channels, _rate, pcm = r
        chunks.append(pcm_bytes(pcm))
        info.append((coding, len(pcm) // channels))
    return b"".join(chunks), info, skipped


def check_output(path, suffix, root=None):
    """`path` as a Path, which must name a `suffix` file in an existing directory lexically under root/build, with no symbolic link at root/build
    or among its components below it (the final one included). XaError otherwise: the decoded samples are game data and stay under build/."""
    root = ROOT if root is None else Path(root).resolve()
    p = Path(path)
    p = Path(os.path.normpath(p if p.is_absolute() else root / p))
    if p.suffix != suffix:
        raise XaError(f"{path}: not a {suffix} file name")
    build = root / "build"
    if build.is_symlink():
        raise XaError(f"{path}: {build} is a symbolic link")
    base = build.resolve()
    try:    # lexically beneath root/build, whatever a link would resolve to
        parts = p.relative_to(build).parts
    except ValueError:
        raise XaError(f"{path}: not under {build}")
    if not p.parent.resolve().is_relative_to(base):
        raise XaError(f"{path}: not under {base}")
    cur = build
    for part in parts:
        cur = cur / part
        if cur.is_symlink():
            raise XaError(f"{path}: a symbolic link ({cur})")
    if not p.parent.is_dir():
        raise XaError(f"{path}: the directory does not exist")
    return p


def open_output(path, suffix, root=None):
    """Binary handle on a checked output file: created or emptied, opened without following a symbolic link and only if it is a
    plain file with no other hard link, so nothing outside build/ can be truncated through it. Nothing is truncated before the checks."""
    p = check_output(path, suffix, root)
    try:
        fd = os.open(p, os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW, 0o644)
    except OSError as e:
        raise XaError(f"{path}: cannot open ({e.strerror})")
    st = os.fstat(fd)
    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
        os.close(fd)
        raise XaError(f"{path}: not a plain file with a single link")
    os.ftruncate(fd, 0)
    return os.fdopen(fd, "wb")


def write_pcm(path, pcm, root=None):
    with open_output(path, ".pcm", root) as f:
        f.write(pcm)


def write_wav(path, pcm, channels, rate, root=None):
    with open_output(path, ".wav", root) as f, wave.open(f, "wb") as w:
        w.setnchannels(channels)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(pcm)


# ---- command line -------------------------------------------------------------------------------------------------------------

def fmt_counts(d):
    return " ".join(f"{k:#04x}:{v}" for k, v in sorted(d.items()))


def cmd_inventory(args):
    img = Image(args.cue)
    try:
        streams, other = inventory(img, args.lba, args.count)
    finally:
        img.close()
    total = sum(s["sectors"] for s in streams.values())
    for (f, c), s in sorted(streams.items()):
        print(f"file {f:#04x} channel {c:#04x}: {s['sectors']} sectors (LBA {s['first']}..{s['last']}), coding {fmt_counts(s['codings'])}, "
              f"submode {fmt_counts(s['submodes'])}, header-copy mismatches {s['copy_mismatch_groups']} groups, "
              f"unused header bits set {s['unused_header_bits']} groups, subheader copy mismatches {s['subheader_copy_mismatch']}")
    print(f"not audio+real-time: {other['sectors']} sectors, submode {fmt_counts(other['submodes'])}, header mode "
          f"{fmt_counts(other['mode_bytes'])}")
    print(f"xa_ref inventory: {len(streams)} streams, {total} audio sectors, {other['sectors']} other, of {args.count}")
    return 0


def cmd_decode(args):
    check_output(args.out, ".pcm")           # every destination is checked before the image is read or anything is opened
    if args.wav:
        check_output(args.wav, ".wav")
    img = Image(args.cue)
    try:
        pcm, info, skipped = decode_stream(img, args.lba, args.count, args.file, args.channel)
    finally:
        img.close()
    write_pcm(args.out, pcm)
    codings = sorted({c for c, _ in info})
    print(f"xa_ref: file {args.file} channel {args.channel}: {len(info)} sectors, {len(pcm) // 2} samples, "
          f"{skipped} reserved-coding sectors skipped, coding {', '.join(f'{c:#04x}' for c in codings)}")
    if args.wav:
        if len(codings) != 1:
            print("xa_ref: no WAV: the coding byte changes inside the stream", file=sys.stderr)
            return 1
        channels, rate, _bits = coding_format(codings[0])
        write_wav(args.wav, pcm, channels, rate)
        print(f"xa_ref: wrote {args.wav}")
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("inventory", "decode"):
        p = sub.add_parser(name)
        p.add_argument("--cue", required=True)
        p.add_argument("--lba", type=int, required=True)
        p.add_argument("--count", type=int, required=True)
        if name == "decode":
            p.add_argument("--file", type=int, required=True)
            p.add_argument("--channel", type=int, required=True)
            p.add_argument("--out", required=True)
            p.add_argument("--wav")
    args = ap.parse_args(argv)
    try:
        return cmd_inventory(args) if args.cmd == "inventory" else cmd_decode(args)
    except (XaError, OSError) as e:
        print(f"xa_ref: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
