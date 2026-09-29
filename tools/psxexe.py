#!/usr/bin/env python3
"""Wrap a linked program image in a PS-X EXE header.

The build links each executable with `mipsel-linux-gnu-ld`, flattens it with `objcopy -O binary`,
and calls this tool to prepend the 0x800-byte header (format: psx-spx, "PSX EXE Files"). Header
fields come from the linked ELF (entry point from e_entry, load address from the first PT_LOAD
segment) or from the command line; nothing is copied from an original executable.

  psxexe.py -o OUT BIN --elf ELF [--region NA] [--sp 0x801ffff0]
  psxexe.py -o OUT --elf ELF                     # payload read from the ELF's PT_LOAD segments
  psxexe.py -o OUT BIN --load-addr A --entry E   # no ELF
  psxexe.py --info EXE                           # print the header fields

The payload is zero-padded to a whole number of 0x800-byte sectors, which is what t_size holds.
gp0, d_addr/d_size, b_addr/b_size, s_size and the saved-register block stay 0: the crt0 of both
of this game's executables sets gp and clears .bss itself, and the boot ROM ignores those fields.
"""
import argparse
import struct
import sys
from pathlib import Path

HEADER_SIZE = 0x800
SECTOR = 0x800
MAGIC = b"PS-X EXE"
REGIONS = {
    "JP": b"Sony Computer Entertainment Inc. for Japan area",
    "EU": b"Sony Computer Entertainment Inc. for Europe area",
    "NA": b"Sony Computer Entertainment Inc. for North America area",
}
REGION_OFFSET = 0x4C

# Header layout: (field, offset). Every field is a little-endian u32.
FIELDS = [
    ("pc0", 0x10), ("gp0", 0x14), ("t_addr", 0x18), ("t_size", 0x1C),
    ("d_addr", 0x20), ("d_size", 0x24), ("b_addr", 0x28), ("b_size", 0x2C),
    ("s_addr", 0x30), ("s_size", 0x34),
    ("saved_sp", 0x38), ("saved_fp", 0x3C), ("saved_gp", 0x40), ("saved_ra", 0x44),
    ("saved_base", 0x48),
]


def pad_to_sector(payload):
    """Zero-pad to a multiple of 0x800 (an empty payload stays empty)."""
    return payload + bytes(-len(payload) % SECTOR)


def build_header(*, pc0, t_addr, t_size, region="NA", gp0=0, s_addr=0, s_size=0):
    """The 0x800-byte header. t_size must already be sector-aligned."""
    if t_size % SECTOR:
        raise ValueError(f"t_size 0x{t_size:x} is not a multiple of 0x{SECTOR:x}")
    if region not in REGIONS:
        raise ValueError(f"unknown region {region!r} (want one of {', '.join(REGIONS)})")
    values = {"pc0": pc0, "gp0": gp0, "t_addr": t_addr, "t_size": t_size,
              "s_addr": s_addr, "s_size": s_size}
    header = bytearray(HEADER_SIZE)
    header[0:len(MAGIC)] = MAGIC
    for name, off in FIELDS:
        struct.pack_into("<I", header, off, values.get(name, 0))
    header[REGION_OFFSET:REGION_OFFSET + len(REGIONS[region])] = REGIONS[region]
    return bytes(header)


def pack(payload, *, load_addr, entry, region="NA", gp0=0, s_addr=0, s_size=0):
    """Header + sector-padded payload, as the bytes of the .EXE file."""
    padded = pad_to_sector(payload)
    header = build_header(pc0=entry, t_addr=load_addr, t_size=len(padded), region=region,
                          gp0=gp0, s_addr=s_addr, s_size=s_size)
    return header + padded


def parse_header(data):
    """Header fields as a dict, plus `region` (the string, NUL-stripped)."""
    if len(data) < HEADER_SIZE:
        raise ValueError("file is shorter than the 0x800-byte header")
    if data[:len(MAGIC)] != MAGIC:
        raise ValueError("missing 'PS-X EXE' magic")
    info = {name: struct.unpack_from("<I", data, off)[0] for name, off in FIELDS}
    info["region"] = data[REGION_OFFSET:HEADER_SIZE].split(b"\0", 1)[0].decode("ascii")
    return info


def read_elf(path):
    """(entry, load_addr, payload) from an ELF's PT_LOAD segments.

    The segments must be contiguous from the first one's vaddr (gaps would need a fill byte
    the format has no room to record); the payload is their file contents (p_filesz), so a
    trailing NOBITS .bss is not included.
    """
    from elftools.elf.elffile import ELFFile

    with open(path, "rb") as f:
        elf = ELFFile(f)
        loads = sorted((s for s in elf.iter_segments() if s["p_type"] == "PT_LOAD" and s["p_filesz"]),
                       key=lambda s: s["p_vaddr"])
        if not loads:
            raise ValueError(f"{path}: no loadable segment")
        load_addr = loads[0]["p_vaddr"]
        payload = bytearray()
        for seg in loads:
            if seg["p_vaddr"] - load_addr != len(payload):
                raise ValueError(f"{path}: PT_LOAD segments are not contiguous at 0x{seg['p_vaddr']:x}")
            payload += seg.data()
        return elf["e_entry"], load_addr, bytes(payload)


def parse_int(text):
    return int(text, 0)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("bin", nargs="?", type=Path, help="flat payload (objcopy -O binary output)")
    ap.add_argument("-o", "--output", type=Path, help="EXE to write")
    ap.add_argument("--elf", type=Path, help="linked ELF: source of the entry point and load address")
    ap.add_argument("--load-addr", type=parse_int, help="t_addr, when there is no --elf")
    ap.add_argument("--entry", type=parse_int, help="pc0, when there is no --elf")
    ap.add_argument("--region", default="NA", choices=sorted(REGIONS))
    ap.add_argument("--sp", type=parse_int, default=0, help="s_addr (initial stack base); 0 = boot ROM default")
    ap.add_argument("--gp", type=parse_int, default=0, help="gp0 header field")
    ap.add_argument("--info", type=Path, help="print the header fields of an existing EXE and exit")
    args = ap.parse_args(argv)

    if args.info:
        info = parse_header(args.info.read_bytes())
        for name, value in info.items():
            print(f"{name:11} {value if isinstance(value, str) else f'0x{value:08x}'}")
        return 0

    if not args.output:
        ap.error("-o/--output is required")
    if args.elf:
        entry, load_addr, elf_payload = read_elf(args.elf)
        if args.entry is not None and args.entry != entry:
            ap.error(f"--entry 0x{args.entry:x} disagrees with the ELF's 0x{entry:x}")
        if args.load_addr is not None and args.load_addr != load_addr:
            ap.error(f"--load-addr 0x{args.load_addr:x} disagrees with the ELF's 0x{load_addr:x}")
        payload = args.bin.read_bytes() if args.bin else elf_payload
    else:
        if args.bin is None or args.entry is None or args.load_addr is None:
            ap.error("without --elf, give BIN, --load-addr and --entry")
        entry, load_addr, payload = args.entry, args.load_addr, args.bin.read_bytes()

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(pack(payload, load_addr=load_addr, entry=entry, region=args.region,
                                 gp0=args.gp, s_addr=args.sp))
    return 0


if __name__ == "__main__":
    sys.exit(main())
