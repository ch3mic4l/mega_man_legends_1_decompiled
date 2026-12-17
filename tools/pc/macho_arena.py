#!/usr/bin/env python3
"""Post-link checks of the Mach-O arena layout (docs/pc-port.md, "The arena"), the equivalent of arena.ld's ASSERTs.

    .venv/bin/python tools/pc/macho_arena.py build/pc/pc_gputest [FILE ...]

Apple ld has no linker-script assertions, so the build runs this on every Darwin-linked program after the link (and
tests run it directly). It reads the Mach-O load commands and symbol table without external tools:
  * the __ARENA segment has __ps1guard (4096 bytes) immediately before __ps1ram (PS1_RAM_SIZE bytes), and __psxprim
    immediately after it (every PRIM_BUF buffer lies in the arena, and the guard page keeps a .bss object from ending
    right at ps1ram);
  * the symbol _ps1ram is at the start of __ps1ram and _g_arena has the same address (ps1ram == g_arena);
  * _g_arena_end, the section$end of __psxprim, is within 16 MiB of _ps1ram.
Exit 0 if every file passes; 1 for a layout violation or bad input (prints one line per problem on stderr)."""
import struct
import sys
from pathlib import Path

RAM_SIZE = 0x200000
GUARD_SIZE = 0x1000
ARENA_LIMIT = 0x1000000
SEGMENT = "__ARENA"
LC_SEGMENT_64 = 0x19
LC_SYMTAB = 0x2


class ArenaError(Exception):
    pass


def _cstr(raw):
    return raw.split(b"\0", 1)[0].decode("utf-8", errors="replace")


def _read_macho(path=None, label=None, data=None):
    if data is None:
        data = Path(path).read_bytes()
    if label is None:
        label = str(path)
    if len(data) < 32:
        raise ArenaError(f"{label}: too small to be a Mach-O file")
    magic = struct.unpack_from("<I", data, 0)[0]
    if magic == 0xFEEDFACF:
        endian, hdr_size = "<", 32
        ncmds_off, cmds_size_off = 16, 20
    elif magic == 0xFEEDFACE:
        endian, hdr_size = "<", 28
        ncmds_off, cmds_size_off = 16, 20
    elif magic == 0xCFFAEDFE:
        endian, hdr_size = ">", 32
        ncmds_off, cmds_size_off = 16, 20
    elif magic == 0xCEFAEDFE:
        endian, hdr_size = ">", 28
        ncmds_off, cmds_size_off = 16, 20
    else:
        raise ArenaError(f"{label}: not a thin Mach-O file (magic 0x{magic:08x})")
    ncmds, sizeofcmds = struct.unpack_from(endian + "II", data, ncmds_off)
    if hdr_size + sizeofcmds > len(data):
        raise ArenaError(f"{label}: truncated load commands")
    sections = {}      # segment -> {section: (addr, size)}
    symtab = None
    off = hdr_size
    for _ in range(ncmds):
        if off + 8 > hdr_size + sizeofcmds:
            raise ArenaError(f"{label}: malformed load command")
        cmd, cmdsize = struct.unpack_from(endian + "II", data, off)
        if cmdsize < 8 or off + cmdsize > len(data):
            raise ArenaError(f"{label}: malformed load command size")
        if cmd == LC_SEGMENT_64 and cmdsize >= 72:
            segname = _cstr(data[off + 8:off + 24])
            nsects = struct.unpack_from(endian + "I", data, off + 64)[0]
            if 72 + nsects * 80 > cmdsize:
                raise ArenaError(f"{label}: malformed {segname} segment")
            secs = {}
            for i in range(nsects):
                so = off + 72 + i * 80
                sectname = _cstr(data[so:so + 16])
                addr, size = struct.unpack_from(endian + "QQ", data, so + 32)
                secs[sectname] = (addr, size)
            sections[segname] = secs
        elif cmd == LC_SYMTAB and cmdsize >= 24:
            symtab = struct.unpack_from(endian + "IIII", data, off + 8)
        off += cmdsize
    symbols = {}
    if symtab is not None:
        symoff, nsyms, stroff, strsize = symtab
        for i in range(nsyms):
            no = symoff + i * 16
            if no + 16 > len(data):
                raise ArenaError(f"{label}: truncated symbol table")
            n_strx, n_type, _nsect, _ndesc, n_value = struct.unpack_from(endian + "IBBHQ", data, no)
            if n_strx >= strsize:
                continue
            start = stroff + n_strx
            end = data.find(b"\0", start, stroff + strsize)
            if end < 0:
                continue
            name = data[start:end].decode("utf-8", errors="replace")
            if (n_type & 0x0E) != 0:      # defined (N_UNDF would be 0); include N_SECT/N_ABS/N_INDR
                symbols.setdefault(name, n_value)
    return sections, symbols


FAT_MAGIC = 0xCAFEBABE
FAT_MAGIC_64 = 0xCAFEBABF


def _fat_slices(data, label):
    """[(arch_label, slice_bytes)] of a universal/fat Mach-O file; [] when `data` is thin."""
    if len(data) < 8:
        return []
    be = struct.unpack_from(">I", data, 0)[0]
    if be not in (FAT_MAGIC, FAT_MAGIC_64):
        return []
    is64 = be == FAT_MAGIC_64
    nfat = struct.unpack_from(">I", data, 4)[0]
    if nfat == 0:
        raise ArenaError(f"{label}: fat Mach-O has no slices")
    arch_size = 32 if is64 else 20
    if 8 + nfat * arch_size > len(data):
        raise ArenaError(f"{label}: truncated fat Mach-O header")
    out = []
    for i in range(nfat):
        off = 8 + i * arch_size
        if is64:
            cpu, _sub, offset, size, _align, _res = struct.unpack_from(">IIQQII", data, off)
        else:
            cpu, _sub, offset, size, _align = struct.unpack_from(">IIIII", data, off)
        if size == 0 or offset + size > len(data):
            raise ArenaError(f"{label}: fat Mach-O slice {i} lies outside the file")
        out.append((f"slice {i} (cpu 0x{cpu:08x})", data[offset:offset + size]))
    return out


def _check_thin_data(data, label):
    try:
        sections, symbols = _read_macho(label=label, data=data)
    except (OSError, ArenaError) as e:
        return [str(e)]
    probs = []
    arena = sections.get(SEGMENT)
    if not arena:
        return [f"{label}: no {SEGMENT} segment (not linked with the Mach-O arena provider)"]
    for name in ("__ps1guard", "__ps1ram", "__psxprim"):
        if name not in arena:
            probs.append(f"{label}: {SEGMENT} has no {name} section")
    if probs:
        return probs
    guard_addr, guard_size = arena["__ps1guard"]
    ram_addr, ram_size = arena["__ps1ram"]
    prim_addr, prim_size = arena["__psxprim"]
    if guard_size < GUARD_SIZE:
        probs.append(f"{label}: guard page is 0x{guard_size:x} bytes, need at least 0x{GUARD_SIZE:x}")
    if ram_addr != guard_addr + guard_size:
        probs.append(f"{label}: __ps1ram at 0x{ram_addr:x} does not follow the guard page at 0x{guard_addr:x}+0x{guard_size:x}")
    if ram_size != RAM_SIZE:
        probs.append(f"{label}: __ps1ram is 0x{ram_size:x} bytes, need 0x{RAM_SIZE:x}")
    if prim_addr != ram_addr + ram_size:
        probs.append(f"{label}: __psxprim at 0x{prim_addr:x} does not follow __ps1ram at 0x{ram_addr:x}+0x{ram_size:x}")
    ps1ram = symbols.get("_ps1ram")
    g_arena = symbols.get("_g_arena")
    if ps1ram is None:
        probs.append(f"{label}: no _ps1ram symbol")
    elif ps1ram != ram_addr:
        probs.append(f"{label}: _ps1ram at 0x{ps1ram:x}, but __ps1ram starts at 0x{ram_addr:x}")
    if g_arena is None:
        probs.append(f"{label}: no _g_arena symbol")
    elif ps1ram is not None and g_arena != ps1ram:
        probs.append(f"{label}: _g_arena at 0x{g_arena:x} != _ps1ram at 0x{ps1ram:x}")
    end = prim_addr + prim_size
    base = g_arena if g_arena is not None else ram_addr
    if end < base or end - base > ARENA_LIMIT:
        probs.append(f"{label}: arena [0x{base:x}, 0x{end:x}) is {end - base} bytes, larger than 16 MiB")
    return probs


def check_file(path):
    """Problems (strings) found in `path`; [] when the arena layout is valid. A universal/fat Mach-O file is
    checked slice by slice (arm64 and x86_64 must both carry the arena layout)."""
    try:
        raw = Path(path).read_bytes()
    except OSError as e:
        return [str(e)]
    try:
        slices = _fat_slices(raw, str(path))
    except ArenaError as e:
        return [str(e)]
    if slices:
        probs = []
        for sublabel, blob in slices:
            probs.extend(_check_thin_data(blob, f"{path} {sublabel}"))
        return probs
    return _check_thin_data(raw, str(path))


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    if not args:
        print("usage: macho_arena.py FILE [FILE ...]", file=sys.stderr)
        return 2
    bad = 0
    for path in args:
        for problem in check_file(path):
            print(f"macho_arena: {problem}", file=sys.stderr)
            bad = 1
    return bad


if __name__ == "__main__":
    sys.exit(main())
