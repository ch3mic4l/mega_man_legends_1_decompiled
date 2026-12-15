"""Minimal reader and symbol-table rewriter for 64-bit (and 32-bit) Mach-O relocatable objects, shared by
tools/pc/ovl_link.py and tools/pc/closure.py on macOS/Darwin. No dependency beyond the standard library: it reads
the Mach-O header, load commands (segments/sections, symbol table), nlist symbols, and section relocations, and
can replace symbol names in the output of Apple `ld -r` by rewriting the string table and nlist string offsets.

This is not a general Mach-O linker: only MH_OBJECT files (and universal/fat wrappers selecting one slice) are
accepted; executables, dylibs and dyld bind opcodes are out of scope."""
import platform
import struct
from dataclasses import dataclass, field

MH_MAGIC = 0xFEEDFACE
MH_CIGAM = 0xCEFAEDFE
MH_MAGIC_64 = 0xFEEDFACF
MH_CIGAM_64 = 0xCFFAEDFE
FAT_MAGIC = 0xCAFEBABE
FAT_CIGAM = 0xBEBAFECA
FAT_MAGIC_64 = 0xCAFEBABF
FAT_CIGAM_64 = 0xBFBAFECA

MH_OBJECT = 1
LC_SEGMENT = 0x1
LC_SYMTAB = 0x2
LC_SEGMENT_64 = 0x19

# nlist n_type masks / values
N_STAB = 0xE0
N_PEXT = 0x10
N_TYPE = 0x0E
N_EXT = 0x01
N_UNDF = 0x0
N_ABS = 0x2
N_SECT = 0xE
N_INDR = 0xA

CPU_TYPE_X86_64 = 0x01000007
CPU_TYPE_ARM64 = 0x0100000C
CPU_TYPE_ARM64_32 = 0x0200000C
CPU_TYPE_ARM = 0x0000000C
CPU_TYPE_X86 = 0x00000007

ARM64_RELOC_ADDEND = 10


class MachOError(ValueError):
    """A malformed or unsupported Mach-O object."""


@dataclass
class Symbol:
    index: int
    strx: int
    name: str
    ntype: int
    nsect: int
    ndesc: int
    nvalue: int


@dataclass
class Section:
    index: int                  # 1-based section ordinal (as Mach-O n_sect and relocation r_symbolnum use)
    segname: str
    sectname: str
    addr: int
    size: int
    offset: int
    reloff: int
    nreloc: int
    flags: int

    @property
    def label(self):
        return f"{self.segname},{self.sectname}"


@dataclass
class Reloc:
    address: int
    extern: bool
    symbolnum: int
    rtype: int
    pcrel: bool = False
    length: int = 0


@dataclass
class MachO:
    data: bytes
    endian: str
    bits: int
    cpu_type: int
    cpu_subtype: int
    filetype: int
    flags: int
    symtab_cmd_offset: int
    symoff: int
    nsyms: int
    stroff: int
    strsize: int
    sections: list = field(default_factory=list)       # [Section] ordered by ordinal (index 1 at [0])
    symbols: list = field(default_factory=list)        # [Symbol] in symbol table order
    relocs: dict = field(default_factory=dict)         # section ordinal -> [Reloc]

    def section(self, ordinal):
        if 1 <= ordinal <= len(self.sections):
            return self.sections[ordinal - 1]
        return None


def is_macho(data):
    """True for a thin Mach-O object or a universal/fat wrapper (magic check only)."""
    if len(data) < 4:
        return False
    if data[:4] in (b"\xcf\xfa\xed\xfe", b"\xce\xfa\xed\xfe", b"\xfe\xed\xfa\xcf", b"\xfe\xed\xfa\xce"):
        return True
    magic = struct.unpack_from(">I", data, 0)[0]
    return magic in (FAT_MAGIC, FAT_MAGIC_64)


def c_name(raw):
    """The C-level name of a Mach-O symbol (one leading underscore is the Mach-O C prefix)."""
    return raw[1:] if raw.startswith("_") else raw


def _read_name(raw):
    return raw.split(b"\0", 1)[0].decode("utf-8", "replace")


def _thin_slice(data):
    """The host-architecture (or only) slice of a universal/fat file, or `data` unchanged when thin."""
    if len(data) < 8:
        raise MachOError("not a Mach-O object")
    be = struct.unpack_from(">I", data, 0)[0]
    if be in (FAT_MAGIC, FAT_MAGIC_64):
        is64 = be == FAT_MAGIC_64
        nfat = struct.unpack_from(">I", data, 4)[0]
        if nfat == 0:
            raise MachOError("fat Mach-O has no slices")
        arch_size = 32 if is64 else 20
        if 8 + nfat * arch_size > len(data):
            raise MachOError("truncated fat Mach-O header")
        slices = []
        for i in range(nfat):
            off = 8 + i * arch_size
            if is64:
                cpu, _sub, offset, size, _align, _res = struct.unpack_from(">IIQQII", data, off)
            else:
                cpu, _sub, offset, size, _align = struct.unpack_from(">IIIII", data, off)
            if offset + size > len(data):
                raise MachOError("fat Mach-O slice lies past the end of the file")
            slices.append((cpu, data[offset:offset + size]))
        host = platform.machine().lower()
        want = {"arm64": CPU_TYPE_ARM64, "aarch64": CPU_TYPE_ARM64, "x86_64": CPU_TYPE_X86_64}.get(host)
        for cpu, blob in slices:
            if cpu == want:
                return blob
        return slices[0][1]
    le = struct.unpack_from("<I", data, 0)[0]
    if le in (FAT_MAGIC, FAT_MAGIC_64):
        # byte-swapped fat header: reject rather than guess
        raise MachOError("byte-swapped fat Mach-O is not supported")
    return data


def parse(data, label="<object>"):
    """Parse a Mach-O relocatable object (thin, or a universal file's matching slice)."""
    data = _thin_slice(data)
    if len(data) < 28:
        raise MachOError("not a Mach-O object: too short")
    magic_le = struct.unpack_from("<I", data, 0)[0]
    magic_be = struct.unpack_from(">I", data, 0)[0]
    if magic_le in (MH_MAGIC_64, MH_MAGIC):
        endian, bits = "<", 64 if magic_le == MH_MAGIC_64 else 32
    elif magic_be in (MH_MAGIC_64, MH_MAGIC):
        endian, bits = ">", 64 if magic_be == MH_MAGIC_64 else 32
    else:
        raise MachOError("not a Mach-O object")
    hdr_len = 32 if bits == 64 else 28
    if len(data) < hdr_len:
        raise MachOError("truncated Mach-O header")
    _magic, cpu_type, cpu_subtype, filetype, ncmds, sizeofcmds, flags = struct.unpack_from(endian + "IiiIIII", data, 0)
    if filetype != MH_OBJECT:
        raise MachOError(f"Mach-O filetype {filetype} is not MH_OBJECT")
    if hdr_len + sizeofcmds > len(data):
        raise MachOError("load commands extend past the end of the file")

    sections = []
    symtab_cmd = None
    symoff = nsyms = stroff = strsize = 0
    pos = hdr_len
    cmd_end = hdr_len + sizeofcmds
    for _ in range(ncmds):
        if pos + 8 > cmd_end:
            raise MachOError("truncated load command")
        cmd, cmdsize = struct.unpack_from(endian + "II", data, pos)
        if cmdsize < 8 or pos + cmdsize > cmd_end:
            raise MachOError("invalid load command size")
        if cmd in (LC_SEGMENT_64, LC_SEGMENT):
            if bits == 64 and cmd != LC_SEGMENT_64 or bits == 32 and cmd != LC_SEGMENT:
                raise MachOError("segment load command does not match the Mach-O word size")
            if bits == 64:
                if cmdsize < 72:
                    raise MachOError("truncated LC_SEGMENT_64")
                segname = _read_name(data[pos + 8:pos + 24])
                _vmaddr, _vmsize, _fileoff, _filesize, _maxprot, _initprot, nsects, _sflags = struct.unpack_from(
                    endian + "QQQQiiII", data, pos + 24)
                sec_off = pos + 72
                sec_size = 80
            else:
                if cmdsize < 56:
                    raise MachOError("truncated LC_SEGMENT")
                segname = _read_name(data[pos + 8:pos + 24])
                _vmaddr, _vmsize, _fileoff, _filesize, _maxprot, _initprot, nsects, _sflags = struct.unpack_from(
                    endian + "IIIIiiII", data, pos + 24)
                sec_off = pos + 56
                sec_size = 68
            if sec_off + nsects * sec_size > pos + cmdsize:
                raise MachOError("section headers extend past their segment command")
            for j in range(nsects):
                sp = sec_off + j * sec_size
                sectname = _read_name(data[sp:sp + 16])
                ssegname = _read_name(data[sp + 16:sp + 32])
                if bits == 64:
                    addr, size, offset, align, reloff, nreloc, sflags, _r1, _r2, _r3 = struct.unpack_from(
                        endian + "QQIIIIIIII", data, sp + 32)
                else:
                    addr, size, offset, align, reloff, nreloc, sflags, _r1, _r2 = struct.unpack_from(
                        endian + "IIIIIIIII", data, sp + 32)
                sections.append(Section(len(sections) + 1, ssegname or segname, sectname, addr, size, offset,
                                        reloff, nreloc, sflags))
        elif cmd == LC_SYMTAB:
            if cmdsize < 24:
                raise MachOError("truncated LC_SYMTAB")
            symoff, nsyms, stroff, strsize = struct.unpack_from(endian + "IIII", data, pos + 8)
            symtab_cmd = pos
        pos += cmdsize

    if symtab_cmd is None:
        raise MachOError("no symbol table")
    nlist_size = 16 if bits == 64 else 12
    if symoff + nsyms * nlist_size > len(data):
        raise MachOError("symbol table extends past the end of the file")
    if stroff + strsize > len(data):
        raise MachOError("string table extends past the end of the file")
    strtab = data[stroff:stroff + strsize]
    symbols = []
    nfmt = endian + ("IBBHQ" if bits == 64 else "IBBHI")
    for i in range(nsyms):
        strx, ntype, nsect, ndesc, nvalue = struct.unpack_from(nfmt, data, symoff + i * nlist_size)
        if strx < len(strtab):
            end = strtab.find(b"\0", strx)
            if end < 0:
                end = len(strtab)
            sname = strtab[strx:end].decode("utf-8", "replace")
        else:
            sname = ""
        symbols.append(Symbol(i, strx, sname, ntype, nsect, ndesc, nvalue))

    relocs = {}
    for sec in sections:
        entries = []
        if sec.nreloc:
            if sec.reloff + sec.nreloc * 8 > len(data):
                raise MachOError("relocation table extends past the end of the file")
            for i in range(sec.nreloc):
                rp = sec.reloff + i * 8
                raddr = struct.unpack_from(endian + "i", data, rp)[0]
                info = struct.unpack_from(endian + "I", data, rp + 4)[0]
                if raddr < 0:
                    # scattered relocations (32-bit only) do not use the extern bitfield layout
                    continue
                symbolnum = info & 0xFFFFFF
                pcrel = bool((info >> 24) & 1)
                length = (info >> 25) & 3
                extern = bool((info >> 27) & 1)
                rtype = (info >> 28) & 0xF
                entries.append(Reloc(raddr, extern, symbolnum, rtype, pcrel, length))
        relocs[sec.index] = entries

    return MachO(data, endian, bits, cpu_type, cpu_subtype, filetype, flags, symtab_cmd,
                 symoff, nsyms, stroff, strsize, sections, symbols, relocs)


def rewrite_symbols(data, mapping, label="<object>", extern_only=True):
    """Return `data` with every symbol whose raw name is in `mapping` renamed to mapping[raw]. The nlist string
    offsets and LC_SYMTAB's string table are rebuilt deterministically (the old string table is replaced when it is
    the last thing in the file, otherwise the new one is appended and the old bytes are left unreferenced). Only
    external (N_EXT) symbols are changed when `extern_only` is true."""
    m = parse(data, label)
    out = bytearray(m.data)
    nlist_size = 16 if m.bits == 64 else 12
    nfmt = m.endian + ("IBBHQ" if m.bits == 64 else "IBBHI")
    strings = bytearray(b"\0")
    offsets = {"": 0}
    for sym in m.symbols:
        new = sym.name
        if sym.name in mapping and (not extern_only or (sym.ntype & N_EXT)):
            new = mapping[sym.name]
        new = new or ""
        if new not in offsets:
            offsets[new] = len(strings)
            strings.extend(new.encode("utf-8") + b"\0")
        np = m.symoff + sym.index * nlist_size
        # nlist starts with n_strx (u32); leave the rest of the entry untouched
        struct.pack_into(m.endian + "I", out, np, offsets[new])
    if m.stroff + m.strsize == len(out):
        del out[m.stroff:]
        new_stroff = m.stroff
    else:
        new_stroff = len(out)
    out.extend(strings)
    struct.pack_into(m.endian + "I", out, m.symtab_cmd_offset + 16, new_stroff)
    struct.pack_into(m.endian + "I", out, m.symtab_cmd_offset + 20, len(strings))
    return bytes(out)
