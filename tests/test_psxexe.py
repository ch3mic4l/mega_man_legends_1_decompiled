"""tools/psxexe.py: header layout, sector padding, ELF input and the CLI. No disc needed."""
import struct
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import psxexe  # noqa: E402


def u32(data, off):
    return struct.unpack_from("<I", data, off)[0]


def make_elf(path, *, entry, vaddr, payload, memsz=None):
    """A minimal little-endian ELF32 executable with one PT_LOAD segment and no sections."""
    ehsize, phentsize = 52, 32
    offset = ehsize + phentsize
    ident = b"\x7fELF" + bytes([1, 1, 1]) + bytes(9)  # 32-bit, little endian, version 1
    ehdr = ident + struct.pack("<HHIIIIIHHHHHH", 2, 8, 1, entry, ehsize, 0, 0x1000, ehsize,
                               phentsize, 1, 0, 0, 0)
    phdr = struct.pack("<8I", 1, offset, vaddr, 0, len(payload), memsz or len(payload), 7, 4)
    path.write_bytes(ehdr + phdr + payload)


def test_header_layout():
    header = psxexe.build_header(pc0=0x80012345, t_addr=0x80010000, t_size=0x1000, region="NA",
                                 s_addr=0x801FFFF0)
    assert len(header) == psxexe.HEADER_SIZE == 0x800
    assert header[:8] == b"PS-X EXE"
    assert header[8:0x10] == bytes(8)
    assert u32(header, 0x10) == 0x80012345  # pc0
    assert u32(header, 0x14) == 0           # gp0
    assert u32(header, 0x18) == 0x80010000  # t_addr
    assert u32(header, 0x1C) == 0x1000      # t_size
    assert u32(header, 0x30) == 0x801FFFF0  # s_addr
    assert u32(header, 0x34) == 0           # s_size
    assert header[0x4C:0x4C + 56].rstrip(b"\0") == b"Sony Computer Entertainment Inc. for North America area"
    assert not any(header[0x4C + 56:])


@pytest.mark.parametrize("region,text", [
    ("JP", b"Japan"), ("EU", b"Europe"), ("NA", b"North America"),
])
def test_regions(region, text):
    header = psxexe.build_header(pc0=0, t_addr=0, t_size=0, region=region)
    assert text in header[0x4C:]


def test_bad_arguments():
    with pytest.raises(ValueError, match="multiple"):
        psxexe.build_header(pc0=0, t_addr=0, t_size=0x801)
    with pytest.raises(ValueError, match="region"):
        psxexe.build_header(pc0=0, t_addr=0, t_size=0, region="XX")


def test_pack_pads_to_whole_sectors():
    exe = psxexe.pack(b"\x11" * 0x801, load_addr=0x80010000, entry=0x80010004)
    assert len(exe) == 0x800 + 0x1000
    assert u32(exe, 0x1C) == 0x1000
    assert exe[0x800:0x800 + 0x801] == b"\x11" * 0x801
    assert not any(exe[0x800 + 0x801:])


def test_pack_keeps_an_aligned_payload_as_is():
    exe = psxexe.pack(b"\x22" * 0x800, load_addr=0x80010000, entry=0x80010000)
    assert len(exe) == 0x1000 and u32(exe, 0x1C) == 0x800


def test_parse_header_round_trip():
    exe = psxexe.pack(b"x" * 10, load_addr=0x80020000, entry=0x80020010, region="EU",
                      s_addr=0x801FFFF0)
    info = psxexe.parse_header(exe)
    assert info["pc0"] == 0x80020010 and info["t_addr"] == 0x80020000
    assert info["t_size"] == 0x800 and info["s_addr"] == 0x801FFFF0
    assert info["region"].endswith("Europe area")
    assert info["b_addr"] == info["b_size"] == info["d_addr"] == info["d_size"] == 0


def test_parse_header_rejects_junk():
    with pytest.raises(ValueError, match="shorter"):
        psxexe.parse_header(b"PS-X EXE")
    with pytest.raises(ValueError, match="magic"):
        psxexe.parse_header(bytes(0x800))


def test_read_elf(tmp_path):
    elf = tmp_path / "a.elf"
    make_elf(elf, entry=0x80010008, vaddr=0x80010000, payload=b"\xAA" * 16, memsz=64)
    entry, load_addr, payload = psxexe.read_elf(elf)
    assert (entry, load_addr) == (0x80010008, 0x80010000)
    assert payload == b"\xAA" * 16  # p_filesz, not p_memsz: no trailing .bss


def test_cli_with_elf_and_bin(tmp_path):
    elf, binf, out = tmp_path / "a.elf", tmp_path / "a.bin", tmp_path / "out" / "A.EXE"
    make_elf(elf, entry=0x80010008, vaddr=0x80010000, payload=b"\xAA" * 16)
    binf.write_bytes(b"\xBB" * 16)
    assert psxexe.main(["-o", str(out), str(binf), "--elf", str(elf), "--sp", "0x801ffff0"]) == 0
    data = out.read_bytes()
    info = psxexe.parse_header(data)
    assert (info["pc0"], info["t_addr"], info["t_size"], info["s_addr"]) == (
        0x80010008, 0x80010000, 0x800, 0x801FFFF0)
    assert data[0x800:0x810] == b"\xBB" * 16  # the BIN is the payload, the ELF only the header


def test_cli_elf_only_reads_the_segment(tmp_path):
    elf, out = tmp_path / "a.elf", tmp_path / "A.EXE"
    make_elf(elf, entry=0x80010000, vaddr=0x80010000, payload=b"\xCC" * 8)
    assert psxexe.main(["-o", str(out), "--elf", str(elf)]) == 0
    assert out.read_bytes()[0x800:0x808] == b"\xCC" * 8


def test_cli_without_elf_needs_everything(tmp_path, capsys):
    binf = tmp_path / "a.bin"
    binf.write_bytes(b"\x01" * 4)
    with pytest.raises(SystemExit):
        psxexe.main(["-o", str(tmp_path / "o"), str(binf)])
    out = tmp_path / "o"
    assert psxexe.main(["-o", str(out), str(binf), "--load-addr", "0x80010000", "--entry", "0x80010000"]) == 0
    assert psxexe.parse_header(out.read_bytes())["t_size"] == 0x800


def test_cli_rejects_an_entry_that_disagrees_with_the_elf(tmp_path):
    elf = tmp_path / "a.elf"
    make_elf(elf, entry=0x80010008, vaddr=0x80010000, payload=b"\0" * 4)
    with pytest.raises(SystemExit):
        psxexe.main(["-o", str(tmp_path / "o"), "--elf", str(elf), "--entry", "0x80010010"])


def test_info_prints_the_fields(tmp_path, capsys):
    exe = tmp_path / "A.EXE"
    exe.write_bytes(psxexe.pack(b"\0" * 4, load_addr=0x80010000, entry=0x80010004))
    assert psxexe.main(["--info", str(exe)]) == 0
    out = capsys.readouterr().out
    assert "pc0         0x80010004" in out and "North America" in out
