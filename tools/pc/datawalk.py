#!/usr/bin/env python3
"""Data model survey and walker for the type-0 (code/data) chunks of the DAT archives (docs/pc-data-model.md, "Data model";
docs/formats/idx.md, ebd.md, stg.md, hed.md, mdt.md, pbd.md).

    .venv/bin/python tools/pc/datawalk.py ST00.BIN [--walk idx,ebd,...] [--census] [--callbacks]
    .venv/bin/python tools/pc/datawalk.py --all [--walks idx,ebd,hed,hd2,stg,mdt,pbd] [--census] [--callbacks]

Reads `extract/us/disc/CDDATA/DAT/*.BIN` at run time (via `tools/mmlarc.py`'s chunk walker); prints facts only (counts,
addresses, checksums) to stdout; writes nothing and keeps no game bytes.

An archive's type-0 chunks are loaded at their load addresses (header +0xC) into a 2 MiB image (`Image`: address
0x80000000 + offset, the PS1 RAM layout of the game; later chunks overwrite earlier ones where they overlap, and the
overlaps are reported). The walks read that image, the way the game and the PC runtime see it, and use the chunk
extents (load address + true size, header +4) only for range checks.

## Walks

A walk starts at the format's root, follows every typed pointer and collects *nodes*: (node type, address) pairs. Node
types are named in each walk's docstring below and in docs/formats/. A walk prints, per chunk walked,

    <archive> <KIND>@<load address> <node type>=<count> ... nodes=<distinct addresses> fnv1a32=0x........

`fnv1a32` is the checksum of the visited set: the distinct node addresses (all node types together), each reduced to
its RAM-image offset (`address & 0x1FFFFF`), sorted ascending, serialised as little-endian u32 and hashed with 32-bit
FNV-1a (offset basis 0x811C9DC5, prime 0x01000193, one xor-then-multiply step per byte). A C walk (task 11) reproduces
the line: same node types, same counts, same checksum. `--all` ends with `datawalk: ...` (archives, walks, nodes,
findings, `all-fnv1a32` = FNV-1a of the per-walk checksums as little-endian u32 in output order).

A *finding* is a pointer that leaves its expected range or breaks a layout rule of the format (a typed pointer outside
its chunk or off its grid, a sublist that does not tile, ...), or two type-0 chunks of one archive overlapping in RAM
(the model loads an archive's chunks into one image, so they must coexist; none do overlap today). One `finding: ...` line each; exit 1 if there is any.

## Evidence levels

The survey says what it measured. Reachability from a root is a fact; pointer status is not, unless something can reject it.

  confirmed    a field at a fixed position of a decoded record (the position itself validated, e.g. the sublists tile the
               span exactly) whose target passes structural tests that can reject it (grid, region, phase, exact value,
               a target the decoder parsed). Each test is a finding when it fails, and a failing chunk's fields are
               demoted to candidate. Per class the doc (docs/pc-data-model.md, "Data model") gives the tests and the chance a random aligned
               in-chunk value passes them.
  candidate    an in-range value the walk reaches (or a typed position) that no independent test validates: the closure
               words of EBD/PBD (`cand-closure-*`), the STG record-array words that pass the stride test (`cand-record`),
               typed positions with only a range test (`cand-typed`). Counted, not asserted.
  unresolved   an address-like word no decoder claims: `unres-*` by where its value lands. "Not a pointer" is claimed only
               where a decoded field says so (`np-key`: a key field whose value a HED/HD2 record carries for the same node).

## Census (`--census`)

Every aligned u32 of every type-0 chunk's payload in 0x80000000-0x801FFFFF ("address-like word") gets exactly one class:

  conf-intra / conf-inter   confirmed pointer into its own chunk / into another chunk of the archive (IDX, HED, HD2 into STG)
  cand-typed                typed position without an independent test of its target: MDT runs after the first, PBD
                            header words, EBD header slots other than one exactly at the end of the header, and every
                            field whose supporting checks failed (a sub[] word of an untiled STG sublist, pA/pB when the
                            tiling or the phase/region tests failed, an IDX pointer to a node naming an untiled sublist)
  cand-closure-table        EBD/PBD: not a typed field; 4-aligned in-body target, in a reached node whose words are all
                            in-body targets or zeros
  cand-closure-mixed        the same, in a reached node that also holds other words
  cand-record               STG: a word of the record-array region at offset 8 of a 16-byte record counted from the
                            first pA/pB target, whose target is 4-aligned in the same region (the stride test)
  np-key                    not a pointer: a key field (HED/HD2 record, STG node) that equals the key the other holds for
                            the same node
  unres-intra               unresolved, lands in its own chunk but is in no pointer structure (unaligned, or failed a test)
  unres-chunk / unres-main / unres-low / unres-ovl   unresolved, lands in another chunk of the archive (the stage code
                            overlay shares the window) / the resident image 0x80010000-0x800D9000 / below 0x80010000 /
                            the overlay windows outside every chunk
  bin-intra / bin-main / bin-low / bin-ovl   (kind BIN, code overlays only): not classified; linked natively on the PC

STG packed pair words are not address-like by value (an 8-bit tag, not 0x80): the census counts the confirmed ones as one
extra row, `packed-confirmed`, and those the tiling or region tests did not confirm as `packed-candidate`, both outside
the totals. Counts are per instance (every chunk of every archive) and per unique
payload ((SHA-1 of the payload, load address); the first instance stands for the key). The table ends with the totals per
evidence level.

`--callbacks` adds the callback and resident-target survey (docs/pc-data-model.md, "Callbacks and resident targets", risk R4).
Inputs: the symbol tables of `build/us/main.elf` and the 44 `build/us/ovl/*.elf` (a missing explicit `--elf`, an ELF without a usable symbol table, or a
default inventory that is not main plus one ELF per built overlay payload is exit 2; an explicit `--elf` run says it is
partial). Targets: the function entry addresses (ELF FUNC symbols and `func_*` names) and the main data symbols (`D_*`,
`jtbl_*` in the resident image). For every unique non-BIN payload the scan counts words equal to a target in these
representations, and nothing else:

  aligned      a 4-aligned u32 equal to the address (0x80xxxxxx)
  kuseg/kseg1  a 4-aligned u32 with top byte 0x00 / 0xA0 and the same low 24 bits
  tagged       a 4-aligned u32 with any other top byte (not 0x00/0x80/0xA0) and the same low 24 bits (the STG tag form)
  unaligned    a u32 at an offset of 2 mod 4 equal to the address
  split        two halfwords in one aligned 16-byte window: 0x8000-0x801F and any other, the pair read as high and low half
               (the adjacent little-endian pair is the aligned/unaligned form and is not counted again)

Each count comes with a decoy: the same scan against the targets with address bit 18 flipped (same density, in RAM), the
count expected by chance. Not covered: byte offsets 1 and 3, a pair split across windows, targets computed by code, index
tables. The survey cannot show that no such reference exists; docs/pc-data-model.md ("Callbacks and resident targets")
says what would (consumer code, a Redux trace).

Exit 0 clean; 1 a finding; 2 setup error (no archive directory, unreadable file, an unusable ELF input).
"""
import argparse
import bisect
import collections
import dataclasses
import hashlib
import struct
import sys
from pathlib import Path, PureWindowsPath

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import mmlarc  # noqa: E402
import symfile  # noqa: E402

RAM_BASE = 0x80000000
RAM_SIZE = 0x200000
RAM_END = RAM_BASE + RAM_SIZE
RAM_MASK = RAM_SIZE - 1
MAIN_LO = 0x80010000   # the resident EXE's loaded image (docs/memory-map.md)
MAIN_HI = 0x800D9000
# main's sections (docs/exe-layout.md), for the callback survey's split of the words that land in the resident image
MAIN_SECTIONS = (
    (0x80010000, ".rodata"), (0x80011C90, ".text"), (0x800806C8, ".data"), (0x80097864, ".sdata"),
    (0x80098158, ".bss"), (0x800C5688, "tail"),
)

KINDS = ("IDX", "HED", "HD2", "STG", "MDT", "EBD", "PBD", "MSG", "BIN")
WALKS = ("idx", "ebd", "hed", "hd2", "stg", "mdt", "pbd")
DEFAULT_ALL_WALKS = ("idx", "ebd")

STG_NODE_SIZE = 0x30
PACKED_MASK = (1 << 24) - 1   # the address bits of an STG packed pointer (tag in the top byte)
EBD_ONE_SLOT_KINDS = (16, 96, 128, 224)   # record kinds that fill p0 only (docs/formats/ebd.md)
IDX_RECORD_SIZE = 12
EBD_RECORD_SIZE = 16
FNV_BASIS = 0x811C9DC5
FNV_PRIME = 0x01000193


def fnv1a32(data, h=FNV_BASIS):
    for b in data:
        h = ((h ^ b) * FNV_PRIME) & 0xFFFFFFFF
    return h


def u32s(values):
    return b"".join(struct.pack("<I", v & 0xFFFFFFFF) for v in values)


def checksum(addresses):
    """The walk checksum: FNV-1a over the sorted distinct RAM-image offsets as little-endian u32."""
    return fnv1a32(u32s(sorted({a & RAM_MASK for a in addresses})))


def kind_of(path):
    ext = PureWindowsPath(path).suffix.lstrip(".").upper()
    return ext if ext in KINDS else (ext or "NONE")


@dataclasses.dataclass
class DataChunk:
    archive: str
    index: int
    kind: str
    path: str
    base: int
    size: int       # true byte size (header +4)
    data: bytes     # payload as stored (sector-rounded)

    @property
    def end(self):
        return self.base + self.size

    @property
    def key(self):
        return (hashlib.sha1(self.data).hexdigest(), self.base)

    def contains(self, addr):
        return self.base <= addr < self.end

    def words(self):
        n = len(self.data) // 4
        return struct.unpack_from("<%dI" % n, self.data)

    def label(self):
        return "%s@%08X" % (self.kind, self.base)


class Image:
    """A 2 MiB RAM image (KSEG0 addresses) with the archive's type-0 chunks loaded at their load addresses."""

    def __init__(self):
        self.mem = bytearray(RAM_SIZE)
        self.overlaps = []   # (chunk index a, chunk index b), by loaded extent (sector-rounded payload)

    def load(self, chunk, loaded):
        lo = chunk.base - RAM_BASE
        hi = lo + chunk.size
        if lo < 0 or hi > RAM_SIZE:
            raise ValueError("%s: chunk %d (%s) does not fit the 2 MiB image" % (chunk.archive, chunk.index, chunk.path))
        for other in loaded:
            if chunk.base < other.end and other.base < chunk.end:
                self.overlaps.append((other.index, chunk.index))
        self.mem[lo:hi] = chunk.data[:chunk.size]

    def u32(self, addr):
        off = addr - RAM_BASE
        if addr & 3 or not 0 <= off <= RAM_SIZE - 4:
            raise ValueError("bad word address 0x%08X" % addr)
        return struct.unpack_from("<I", self.mem, off)[0]

    def u16(self, addr):
        off = addr - RAM_BASE
        if addr & 1 or not 0 <= off <= RAM_SIZE - 2:
            raise ValueError("bad halfword address 0x%08X" % addr)
        return struct.unpack_from("<H", self.mem, off)[0]

    def words(self, addr, count):
        off = addr - RAM_BASE
        return struct.unpack_from("<%dI" % count, self.mem, off)


@dataclasses.dataclass
class Archive:
    name: str
    chunks: list          # DataChunk, type-0 only, in archive order
    image: Image
    stg_cache: dict = dataclasses.field(default_factory=dict)
    witness: set = None

    def of_kind(self, kind):
        return [c for c in self.chunks if c.kind == kind]

    def chunk_at(self, addr):
        for c in self.chunks:
            if c.contains(addr):
                return c
        return None


def load_archive(path):
    path = Path(path)
    data = path.read_bytes()
    chunks, image = [], Image()
    for index, ch in enumerate(mmlarc.walk_archive(data)):
        h = ch.header
        if h.type != 0:
            continue
        dc = DataChunk(path.name, index, kind_of(h.path), h.path, h.param, h.size, bytes(ch.payload))
        image.load(dc, chunks)
        chunks.append(dc)
    return Archive(path.name, chunks, image)


# ---------------------------------------------------------------------------------------------- decoders
@dataclasses.dataclass
class Decoded:
    """What a decoder found in one chunk. `fields`: confirmed typed pointer words {word address: 'intra'|'inter'};
    `cand_fields`: typed positions with a range test only (or whose supporting checks failed); `packed`: confirmed
    packed pointer words (STG), `packed_cand`: packed pointer words the supporting checks did not confirm;
    `closure_words`: EBD/PBD candidate words {word address: shape of the reached node}; `record_words`: STG candidates
    that pass the stride test; `key_fields`: HED/HD2 key words that equal their node's key; `witnessed`: STG node
    addresses a HED/HD2 record gives the same key; `nodes`; `findings`."""
    fields: dict = dataclasses.field(default_factory=dict)
    cand_fields: set = dataclasses.field(default_factory=set)
    packed: set = dataclasses.field(default_factory=set)
    packed_cand: set = dataclasses.field(default_factory=set)
    nodes: dict = dataclasses.field(default_factory=lambda: collections.defaultdict(set))
    findings: list = dataclasses.field(default_factory=list)
    closure_words: dict = dataclasses.field(default_factory=dict)
    record_words: set = dataclasses.field(default_factory=set)
    key_fields: set = dataclasses.field(default_factory=set)
    witnessed: set = dataclasses.field(default_factory=set)
    record_floor: int = 0                                         # STG: first address past the typed structures
    proposed_sublists: set = dataclasses.field(default_factory=set)   # STG: sub[] targets proposed, tiled or not

    def find(self, chunk, text):
        self.findings.append("%s %s: %s" % (chunk.archive, chunk.label(), text))


def aligned_in(chunk, x):
    return chunk.contains(x) and x % 4 == 0


def interval_closure(words, base, size, roots, lo=None):
    """The closure walk of the EBD and PBD formats. T = every distinct 4-aligned value of the chunk's words that
    lies in [lo, base+size) (`lo` defaults to base: the body start); a node is the interval from one element of T to the
    next (the last one to the end of the chunk). Starting at `roots` (elements of T), visit a node, push every word of it
    that is in T. Returns ({node address: shape}, {address of every in-T word of a visited node: its node's shape});
    shape: `leaf` no in-T word, `ptrtab` only in-T words and zeros, `mixed` otherwise. This is a reachability walk: it
    says which words the walk reaches, not that they are pointers."""
    end = base + size
    lo = base if lo is None else lo

    def inr(x):
        return lo <= x < end and x % 4 == 0

    targets = sorted({x for x in words if inr(x)})
    tset = set(targets)

    def node_end(a):
        i = bisect.bisect_right(targets, a)
        return targets[i] if i < len(targets) else end

    shapes, ptr_words, stack = {}, {}, [r for r in roots if r in tset]
    while stack:
        a = stack.pop()
        if a in shapes:
            continue
        first, last = (a - base) // 4, (node_end(a) - base) // 4
        found, nz = [], 0
        for i in range(first, last):
            x = words[i]
            if x in tset:
                found.append((base + 4 * i, x))
            elif x == 0:
                nz += 1
        shape = "leaf" if not found else ("ptrtab" if len(found) + nz == last - first else "mixed")
        shapes[a] = shape
        for addr, x in found:
            ptr_words[addr] = shape
            stack.append(x)
    return shapes, ptr_words


def decode_idx(arch, chunk):
    """IDX: 12-byte records {u16 a, u16 b, u16 c, u16 d, u32 stg_node}; record 0 is null. Node types `idx-rec` (a
    record with a non-null pointer), `stg-node` (its target), `stg-sublist` (the node's six sublist pointers).
    Confirmed pointer: the target is on the 0x30 node grid of the archive's STG chunk, below its decoded node count, and
    every sublist the node names is one the STG decoder tiled; a node naming an untiled sublist is a finding, the walk
    does not follow that sublist and the pointer is a candidate. The STG chunk's own findings are this walk's findings."""
    d = Decoded()
    img = arch.image
    if chunk.size % IDX_RECORD_SIZE:
        d.find(chunk, "size 0x%X is not a multiple of %d" % (chunk.size, IDX_RECORD_SIZE))
    for r in range(chunk.size // IDX_RECORD_SIZE):
        rec = chunk.base + r * IDX_RECORD_SIZE
        p = img.u32(rec + 8)
        if p == 0:
            continue
        stg = arch.chunk_at(p)
        if stg is None or stg.kind != "STG":
            d.find(chunk, "record %d: pointer 0x%08X is not in an STG chunk" % (r, p))
            continue
        info = stg_info(arch, stg)
        d.findings.extend(info.findings)
        d.nodes["idx-rec"].add(rec)
        if (p - stg.base) % STG_NODE_SIZE or (p - stg.base) // STG_NODE_SIZE >= len(info.nodes["stg-node"]):
            d.find(chunk, "record %d: pointer 0x%08X is not on the STG node grid" % (r, p))
            continue
        d.nodes["stg-node"].add(p)
        followed = True
        for sub in stg_node_sublists(img, p):
            if sub in info.nodes["stg-sublist"]:
                d.nodes["stg-sublist"].add(sub)
            else:
                followed = False
                d.find(chunk, "record %d: sublist 0x%08X of node 0x%08X is not a tiled sublist of the STG chunk" % (r, sub, p))
        if followed:
            d.fields[rec + 8] = "inter"
        else:
            d.cand_fields.add(rec + 8)
    return d


def stg_node_sublists(img, node):
    return sorted({x for x in img.words(node + 0x18, 6) if x})


def stg_info(arch, chunk):
    """decode_stg, once per chunk (the IDX and HED decoders ask for every record)."""
    if chunk.base not in arch.stg_cache:
        arch.stg_cache[chunk.base] = decode_stg(arch, chunk)
    return arch.stg_cache[chunk.base]


def decode_stg(arch, chunk):
    """STG: N nodes of 0x30 bytes at the load address {u32 key, u32 pA, u32 pB, u32 d0, d1, d2, u32 sub[6]}, then the
    typed sublists, then the pair-target region, then the record arrays pA/pB point into and other data. Node types
    `stg-node` (all N, by address), `stg-sublist` (every distinct non-null sub[] target), `stg-recarr` (every distinct
    non-null pA/pB). A sublist is {u32 h0 (type = low byte, n = bits 8-12), 'type' more header words, then n pairs of two
    packed pointers (8-bit tag, 24-bit address)}; the sublists tile the span after the nodes.
    Structural tests (a failure is a finding; a field is published as confirmed only after the checks it rests on
    passed): sub[] targets are *proposed* and confirmed only when the sublist is tiled (`nodes["stg-sublist"]` holds the
    tiled ones, `proposed_sublists` all of them); pA/pB targets 4-aligned at or after the end of the sublists (needs
    every sublist tiled) and all of one chunk on one 16-byte phase; packed targets in [end of the sublists, first
    pA/pB target) and on an 8-byte step from the end of the sublists (needs the tiling and the pA/pB tests). A
    non-null pA/pB that is unaligned or leaves the chunk is a finding and counts as a failed pA/pB test. A
    failed check demotes what depends on it: sub[] words to `cand_fields`, pA/pB to `cand_fields` (no `stg-recarr` node;
    a pA/pB failing its own range test is a `cand_fields` word in every case),
    packed words to `packed_cand`, no `record_words`. Candidates (`record_words`): a word at offset 8 of a 16-byte
    record counted from the first pA/pB target, pointing 4-aligned into the record region."""
    d = Decoded()
    img, base = arch.image, chunk.base
    if chunk.size < 0x30:
        d.find(chunk, "smaller than one node")
        return d
    root = img.words(base, 12)
    firsts = [x for x in root[6:12] if x]
    if not firsts:
        d.find(chunk, "node 0 has no sublist pointer")
        return d
    s0 = min(firsts)
    if not aligned_in(chunk, s0) or (s0 - base) % STG_NODE_SIZE:
        d.find(chunk, "first sublist 0x%08X is not on the node grid" % s0)
        return d
    n_nodes = (s0 - base) // STG_NODE_SIZE
    proposed, ab = [], []   # (word address, target): sub[] words and pA/pB words, proposed until the checks below pass
    ab_bad = []             # pA/pB words failing their range/alignment test: typed positions, never confirmed
    for i in range(n_nodes):
        node = base + i * STG_NODE_SIZE
        d.nodes["stg-node"].add(node)
        w = img.words(node, 12)
        for j in (1, 2):
            if w[j]:
                if aligned_in(chunk, w[j]):
                    ab.append((node + 4 * j, w[j]))
                else:
                    d.find(chunk, "node %d: pointer 0x%08X is unaligned or leaves the chunk" % (i, w[j]))
                    ab_bad.append(node + 4 * j)
        for j in range(6, 12):
            if w[j]:
                if aligned_in(chunk, w[j]) and w[j] >= s0:
                    proposed.append((node + 4 * j, w[j]))
                else:
                    d.find(chunk, "node %d: sublist pointer 0x%08X is outside the sublist span" % (i, w[j]))
    order = sorted({x for _, x in proposed})
    # The tiling: a sublist is tiled when it parses inside the chunk, its start is validated (the first is the node
    # grid's end, each later one the previous sublist's end) and it ends where the next one starts. The first failure
    # ends the chain: every sublist after it has an unvalidated start.
    tiled, parsed_packed, end, chain = set(), [], s0, True
    for k, a in enumerate(order):
        h0 = img.u32(a)
        nhdr, pairs = 1 + (h0 & 0xFF), (h0 >> 8) & 0x1F
        stop = a + 4 * nhdr + 8 * pairs
        if not chunk.contains(stop - 1):
            d.find(chunk, "sublist 0x%08X runs past the chunk" % a)
            chain = False
            continue
        mismatch = k + 1 < len(order) and stop != order[k + 1]
        if mismatch:
            d.find(chunk, "sublist 0x%08X ends at 0x%08X, the next one starts at 0x%08X" % (a, stop, order[k + 1]))
        for q in range(pairs * 2):
            addr = a + 4 * nhdr + 4 * q
            x = img.u32(addr)
            if x:
                parsed_packed.append((addr, x, RAM_BASE | (x & PACKED_MASK)))
        if chain and not mismatch:
            tiled.add(a)
            end = max(end, stop)
        else:
            chain = False
    tiling_ok = len(tiled) == len(order)
    d.proposed_sublists = set(order)
    d.nodes["stg-sublist"] |= tiled
    for addr, x in proposed:
        if x in tiled:
            d.fields[addr] = "intra"
        else:
            d.cand_fields.add(addr)
    d.record_floor = end
    # Everything below depends on `end` (the whole span tiled); the region bounds also on the pA/pB targets.
    ab_targets = sorted({x for _, x in ab})
    first_ab = ab_targets[0] if ab_targets else chunk.end
    ab_ok = tiling_ok and not ab_bad     # a failed pA/pB bound leaves the region unvalidated, as a phase failure does
    d.cand_fields.update(ab_bad)
    if len({(x - first_ab) % 16 for x in ab_targets}) > 1:
        d.find(chunk, "the pA/pB targets do not share one 16-byte phase")
        ab_ok = False
    if tiling_ok:
        for addr, x in ab:
            if x < end:
                d.find(chunk, "pointer 0x%08X at 0x%08X lies before the end of the sublists" % (x, addr))
                ab_ok = False
    for addr, x in ab:
        if ab_ok:
            d.fields[addr] = "intra"
            d.nodes["stg-recarr"].add(x)
        else:
            d.cand_fields.add(addr)
    for addr, x, tgt in parsed_packed:
        if not aligned_in(chunk, tgt):
            d.find(chunk, "packed pointer 0x%08X at 0x%08X leaves the chunk" % (x, addr))
            d.packed_cand.add(addr)
        elif not ab_ok:
            d.packed_cand.add(addr)      # the region [end, first pA/pB) is not established
        elif not end <= tgt < first_ab or (tgt - end) % 8:
            d.find(chunk, "packed pointer 0x%08X at 0x%08X is outside the pair-target region or off its 8-byte step" %
                   (x, addr))
            d.packed_cand.add(addr)
        else:
            d.packed.add(addr)
    if ab_ok and ab_targets:
        for addr in range(first_ab + 8, chunk.end - 3, 16):
            x = img.u32(addr)
            if aligned_in(chunk, x) and x >= first_ab:
                d.record_words.add(addr)
    return d


def decode_hed(arch, chunk):
    """HED and HD2: records {u32 key, u32 stg_node} up to a {0, 0} terminator. Node types `hed-rec`, `stg-node`
    (the target, which must sit on the node grid of an STG chunk, node 0 excluded: it is the root). Confirmed pointer:
    on the grid, below the decoded node count, and the record's key equals the node's key (then the key word is `np-key`
    and the node is `witnessed` for the STG census)."""
    d = Decoded()
    img = arch.image
    n_words = chunk.size // 4
    terminated = False
    for r in range(n_words // 2):
        rec = chunk.base + 8 * r
        key, p = img.words(rec, 2)
        if key == 0 and p == 0:
            terminated = True
            break
        d.nodes[chunk.kind.lower() + "-rec"].add(rec)
        stg = arch.chunk_at(p)
        if stg is None or stg.kind != "STG":
            d.find(chunk, "record %d: pointer 0x%08X is not in an STG chunk" % (r, p))
            continue
        off = p - stg.base
        info = stg_info(arch, stg)
        d.findings.extend(info.findings)
        if off % STG_NODE_SIZE or not 0 < off // STG_NODE_SIZE < len(info.nodes["stg-node"]):
            d.find(chunk, "record %d: pointer 0x%08X is not on the STG node grid" % (r, p))
            continue
        if img.u32(p) != key:
            d.find(chunk, "record %d: key 0x%08X differs from the key 0x%08X of node 0x%08X" % (r, key, img.u32(p), p))
            continue
        d.fields[rec + 4] = "inter"
        d.key_fields.add(rec)
        d.witnessed.add(p)
        d.nodes["stg-node"].add(p)
    if not terminated:
        d.find(chunk, "no {0,0} terminator")
    return d


def decode_mdt(arch, chunk):
    """MDT: u32 n, then n pairs {u32 packed info, u32 pointer} (8 bytes each), then the tile-cell data the pointers
    divide into runs. The pointers need not ascend (two entries may share a run) and need only 2-byte alignment;
    the first is exactly the end of the header (confirmed: an exact value), the others are only tested for lying in the
    chunk after the header (candidate). Node types `mdt-hdr`, `mdt-run`."""
    d = Decoded()
    img = arch.image
    n = img.u32(chunk.base)
    d.nodes["mdt-hdr"].add(chunk.base)
    if 4 + 8 * n > chunk.size:
        d.find(chunk, "count %d overruns the chunk" % n)
        return d
    hdr_end = chunk.base + 4 + 8 * n
    for i in range(n):
        addr = chunk.base + 4 + 8 * i + 4
        p = img.u32(addr)
        if not chunk.contains(p) or p < hdr_end:
            d.find(chunk, "entry %d: pointer 0x%08X is outside the cell data" % (i, p))
            continue
        if i == 0 and p != hdr_end:
            d.find(chunk, "entry 0: pointer 0x%08X is not the end of the header" % p)
            d.cand_fields.add(addr)
        elif i == 0:
            d.fields[addr] = "intra"
        else:
            d.cand_fields.add(addr)
        d.nodes["mdt-run"].add(p)
    return d


def decode_ebd(arch, chunk):
    """EBD: u32 count n, n records of 16 bytes {u32 head (kind = low byte), u32 p0, p1, p2} (null slots are 0), the
    pointers lead into the closure (see interval_closure). Node types `ebd-rec`, `ebd-leaf`, `ebd-ptrtab`,
    `ebd-mixed`. Header tests (a failure is a finding and every slot of the chunk is a candidate): the head's top byte
    is 0, p0 is non-null, p1/p2 are null for the kinds in EBD_ONE_SLOT_KINDS, every slot is 4-aligned in the body, and
    the lowest slot of the chunk is exactly the end of the header. Only a slot with its own independent test is
    confirmed: one whose value is exactly the end of the header (the lowest-slot test, which a random aligned body
    address passes with probability 1/body words). Every other slot is `cand-typed`: its position and shape tests do
    not validate its target, and the target is not parsed (a target-layout or consumer test would promote it). The
    closure words are candidates; T only holds targets at or after the end of the header."""
    d = Decoded()
    words = chunk.words()[:chunk.size // 4]
    n = words[0]
    if 4 + EBD_RECORD_SIZE * n > chunk.size:
        d.find(chunk, "count %d overruns the chunk" % n)
        return d
    hdr_end = chunk.base + 4 + EBD_RECORD_SIZE * n
    roots, slots, header_ok = [], [], True
    for r in range(n):
        rec = chunk.base + 4 + EBD_RECORD_SIZE * r
        d.nodes["ebd-rec"].add(rec)
        head = words[(rec - chunk.base) // 4]
        if head >> 24:
            d.find(chunk, "record %d: head 0x%08X has a non-zero top byte" % (r, head))
            header_ok = False
        for j in (1, 2, 3):
            x = words[(rec - chunk.base) // 4 + j]
            if not x:
                if j == 1:
                    d.find(chunk, "record %d: p0 is null" % r)
                    header_ok = False
                continue
            if j > 1 and head & 0xFF in EBD_ONE_SLOT_KINDS:
                d.find(chunk, "record %d: kind %d has a pointer in slot %d" % (r, head & 0xFF, j - 1))
                header_ok = False
            if not aligned_in(chunk, x) or x < hdr_end:
                d.find(chunk, "record %d slot %d: pointer 0x%08X is outside the body" % (r, j - 1, x))
                header_ok = False
                continue
            slots.append((rec + 4 * j, x))
            roots.append(x)
    if slots and min(x for _, x in slots) != hdr_end:
        d.find(chunk, "the lowest slot 0x%08X is not the end of the header" % min(x for _, x in slots))
        header_ok = False
    for addr, x in slots:
        if header_ok and x == hdr_end:
            d.fields[addr] = "intra"
        else:
            d.cand_fields.add(addr)
    shapes, ptr_words = interval_closure(words, chunk.base, chunk.size, roots, lo=hdr_end)
    for a, shape in shapes.items():
        d.nodes["ebd-" + shape].add(a)
    d.closure_words = {a: s for a, s in ptr_words.items() if a not in d.fields and a not in d.cand_fields}
    return d


def decode_pbd(arch, chunk):
    """PBD: a header of 1-3 pointers (every word before the first target of the chunk; the definition is circular, so
    its words are candidates) and the closure behind them. Node types `pbd-hdr` (one, the load address), `pbd-leaf`,
    `pbd-ptrtab`, `pbd-mixed`."""
    d = Decoded()
    words = chunk.words()[:chunk.size // 4]
    base = chunk.base
    targets = sorted({x for x in words if aligned_in(chunk, x)})
    if not targets:
        d.find(chunk, "no in-chunk pointer")
        return d
    hdr_words = (targets[0] - base) // 4
    roots = []
    d.nodes["pbd-hdr"].add(base)
    for i in range(hdr_words):
        if aligned_in(chunk, words[i]):
            d.cand_fields.add(base + 4 * i)
            roots.append(words[i])
    if not roots:
        d.find(chunk, "empty header")
    shapes, ptr_words = interval_closure(words, base, chunk.size, roots, lo=targets[0])
    for a, shape in shapes.items():
        d.nodes["pbd-" + shape].add(a)
    d.closure_words = {a: s for a, s in ptr_words.items() if a not in d.cand_fields}
    return d


DECODERS = {"IDX": decode_idx, "HED": decode_hed, "HD2": decode_hed, "STG": decode_stg, "MDT": decode_mdt,
            "EBD": decode_ebd, "PBD": decode_pbd}


# ---------------------------------------------------------------------------------------------- walks
def walk(arch, wname):
    """Run one walk over every chunk of that kind of the archive: [(chunk, Decoded)]."""
    kind = wname.upper()
    out = []
    for chunk in arch.of_kind(kind):
        out.append((chunk, DECODERS[kind](arch, chunk)))
    return out


def walk_line(arch, chunk, d):
    parts = ["%s=%d" % (t, len(a)) for t, a in sorted(d.nodes.items()) if a]
    visited = set().union(*d.nodes.values()) if d.nodes else set()
    return "%s %s %s nodes=%d fnv1a32=0x%08X" % (arch.name, chunk.label(), " ".join(parts), len(visited),
                                                 checksum(visited)), visited


# ---------------------------------------------------------------------------------------------- census
CONFIRMED = ("conf-intra", "conf-inter")
CANDIDATE = ("cand-typed", "cand-closure-table", "cand-closure-mixed", "cand-record")
SUPPORTED_NP = ("np-key",)
UNRESOLVED = ("unres-intra", "unres-chunk", "unres-main", "unres-low", "unres-ovl")
BIN_CLASSES = ("bin-intra", "bin-main", "bin-low", "bin-ovl")
CLASSES = CONFIRMED + CANDIDATE + SUPPORTED_NP + UNRESOLVED + BIN_CLASSES
LEVELS = (("confirmed", CONFIRMED), ("candidate", CANDIDATE), ("not a pointer (decoded key)", SUPPORTED_NP),
          ("unresolved", UNRESOLVED), ("BIN (not classified)", BIN_CLASSES))


def region(arch, chunk, x):
    if chunk.contains(x):
        return "intra"
    if arch.chunk_at(x) is not None:
        return "chunk"
    if MAIN_LO <= x < MAIN_HI:
        return "main"
    if x < MAIN_LO:
        return "low"
    return "ovl"


def witnessed_nodes(arch):
    """STG node addresses to which a HED/HD2 record of the archive gives the node's own key (decode_hed)."""
    if arch.witness is None:
        arch.witness = set()
        for chunk in arch.chunks:
            if chunk.kind in ("HED", "HD2"):
                arch.witness |= decode_hed(arch, chunk).witnessed
    return arch.witness


def classify_chunk(arch, chunk, decoded):
    """Counter of census classes for one chunk (module docstring); `packed-confirmed` and `packed-candidate` count
    packed pointer words that are not address-like by value and are outside CLASSES."""
    counts = collections.Counter()
    words = chunk.words()
    base = chunk.base
    d = decoded
    for i, x in enumerate(words):
        addr = base + 4 * i
        if not RAM_BASE <= x < RAM_END:
            if d and addr in d.packed:
                counts["packed-confirmed"] += 1
            elif d and addr in d.packed_cand:
                counts["packed-candidate"] += 1
            continue
        reg = region(arch, chunk, x)
        if chunk.kind == "BIN":
            counts["bin-" + ("ovl" if reg == "chunk" else reg)] += 1
        elif d and addr in d.fields:
            counts["conf-" + d.fields[addr]] += 1
        elif d and addr in d.packed:
            counts["conf-intra"] += 1
        elif d and (addr in d.cand_fields or addr in d.packed_cand):
            counts["cand-typed"] += 1
        elif d and addr in d.closure_words:
            counts["cand-closure-" + ("table" if d.closure_words[addr] == "ptrtab" else "mixed")] += 1
        elif d and addr in d.record_words:
            counts["cand-record"] += 1
        elif d and addr in d.key_fields:
            counts["np-key"] += 1
        elif chunk.kind == "STG" and addr in witnessed_nodes(arch):
            counts["np-key"] += 1
        else:
            counts["unres-" + reg] += 1
    return counts


def census(archives, out):
    inst = collections.defaultdict(collections.Counter)    # kind -> class -> per instance
    uniq = collections.defaultdict(collections.Counter)
    n_inst = collections.Counter()
    n_uniq = collections.Counter()
    seen = set()
    findings = []
    for arch in archives:
        for chunk in arch.chunks:
            dec = DECODERS[chunk.kind](arch, chunk) if chunk.kind in DECODERS else None
            if dec:
                findings.extend(dec.findings)
            counts = classify_chunk(arch, chunk, dec)
            inst[chunk.kind].update(counts)
            n_inst[chunk.kind] += 1
            if chunk.key not in seen:
                seen.add(chunk.key)
                uniq[chunk.kind].update(counts)
                n_uniq[chunk.kind] += 1
    total_i = sum(sum(c[k] for k in CLASSES) for c in inst.values())
    total_u = sum(sum(c[k] for k in CLASSES) for c in uniq.values())
    print("census: %d type-0 chunks (%d unique payloads), %d address-like words (%d unique)" %
          (sum(n_inst.values()), sum(n_uniq.values()), total_i, total_u), file=out)
    kinds = [k for k in KINDS if n_inst[k]] + sorted(k for k in n_inst if k not in KINDS)
    print("%-20s" % "class" + "".join("%12s" % k for k in kinds) + "%12s" % "total", file=out)

    def row(name, table, keys):
        vals = [sum(table[k][c] for c in keys) for k in kinds]
        if any(vals):
            print("%-20s" % name + "".join("%12d" % v for v in vals) + "%12d" % sum(vals), file=out)

    for label, table, nums in (("per instance", inst, n_inst), ("per unique payload", uniq, n_uniq)):
        print("-- %s" % label, file=out)
        print("%-20s" % "chunks" + "".join("%12d" % nums[k] for k in kinds) + "%12d" % sum(nums.values()), file=out)
        for cls in CLASSES:
            row(cls, table, (cls,))
        row("all", table, CLASSES)
        print("-- by evidence level (%s)" % label, file=out)
        for name, keys in LEVELS:
            row(name, table, keys)
        row("packed-confirmed", table, ("packed-confirmed",))
        row("packed-candidate", table, ("packed-candidate",))
    return findings, inst, uniq


# ---------------------------------------------------------------------------------------------- callbacks
EXPECTED_OVERLAYS = 44          # build/us/ovl/<id>.bin payloads: 31 stage, 12 SHL, 1 SUPPORT (CLAUDE.md)
BUILD_DIR = ROOT / "build/us"
FORMS = ("aligned", "kuseg", "kseg1", "tagged", "unaligned", "split")
DECOY_BIT = 0x40000             # the decoy target set flips this address bit: same density, still in RAM


class SetupError(Exception):
    """An input the survey cannot run without (exit 2)."""


def default_elfs(build_dir=None):
    """main.elf plus one ELF per overlay payload the build made (`ovl/<id>.bin`); the inventory must be complete."""
    build_dir = Path(build_dir or BUILD_DIR)
    main = build_dir / "main.elf"
    bins = sorted((build_dir / "ovl").glob("*.bin"))
    if not main.is_file():
        raise SetupError("%s is missing (run `make`)" % main)
    if len(bins) != EXPECTED_OVERLAYS:
        raise SetupError("%s holds %d overlay payloads, the survey expects %d (run `make`)" %
                         (build_dir / "ovl", len(bins), EXPECTED_OVERLAYS))
    missing = [b.with_suffix(".elf") for b in bins if not b.with_suffix(".elf").is_file()]
    if missing:
        raise SetupError("missing overlay ELF files: %s" % ", ".join(str(m) for m in missing))
    return [main] + [b.with_suffix(".elf") for b in bins]


def load_symbols(paths, named=()):
    """Symbols of ELF files: ({function entry address: names} from FUNC symbols and `func_*` names, {address of a
    main data symbol (`D_*`, `jtbl_*`, or a name in `named`: the data names of the symbol files, `symfile.data_names`; a global
    that was named is no longer `D_<ADDR>`) in the resident image: names}). A file that is missing, not an ELF or without
    a usable symbol table is a SetupError."""
    from elftools.common.exceptions import ELFError
    from elftools.elf.elffile import ELFFile
    funcs = collections.defaultdict(set)
    data = collections.defaultdict(set)
    for p in paths:
        try:
            with open(p, "rb") as f:
                elf = ELFFile(f)
                symtab = elf.get_section_by_name(".symtab")
                if symtab is None or not hasattr(symtab, "iter_symbols"):
                    raise SetupError("%s has no symbol table" % p)
                n = 0
                for sym in symtab.iter_symbols():
                    name, addr = sym.name, sym["st_value"]
                    if not name or addr == 0:
                        continue
                    if sym["st_info"]["type"] == "STT_FUNC" or name.startswith("func_"):
                        funcs[addr].add(name)
                        n += 1
                    elif (name.startswith(("D_", "jtbl_")) or name in named) and "." not in name and MAIN_LO <= addr < MAIN_HI:
                        data[addr].add(name)
                        n += 1
                if not n:
                    raise SetupError("%s holds no function or data symbol" % p)
        except (OSError, ELFError) as e:
            raise SetupError("%s: %s" % (p, e))
    return funcs, data


def main_section(x):
    i = bisect.bisect_right([a for a, _ in MAIN_SECTIONS], x) - 1
    return MAIN_SECTIONS[i][1]


def scan_forms(data, target_sets, skip=lambda addr: False):
    """Words of a payload equal to a target in each representation of the module docstring: Counter of
    (set name, form, the matched address) -> words. `target_sets` maps a name to a set of full addresses; a hit whose
    address `skip` accepts is not counted (a target inside a data chunk of the archive is not a callback: the chunk is
    loaded there)."""
    hits = collections.Counter()

    def note(form, addr):
        if not skip(addr):
            for name, targets in target_sets.items():
                if addr in targets:
                    hits[name, form, addr] += 1

    n = len(data) // 4
    for x in struct.unpack_from("<%dI" % n, data):
        top, low = x >> 24, x & PACKED_MASK
        if top == 0x80:
            note("aligned", x)
        elif top == 0x00:
            note("kuseg", RAM_BASE | low)
        elif top == 0xA0:
            note("kseg1", RAM_BASE | low)
        else:
            note("tagged", RAM_BASE | low)
    hs = struct.unpack_from("<%dH" % (len(data) // 2), data)
    for p in range(1, len(hs) - 1, 2):
        note("unaligned", hs[p] | hs[p + 1] << 16)
    for p, h in enumerate(hs):
        if 0x8000 <= h < 0x8020:
            first = p & ~7
            for q in range(first, min(first + 8, len(hs))):
                if q != p and q != p - 1:
                    note("split", h << 16 | hs[q])
    return hits


def callbacks(archives, out, elfs, coverage):
    funcs, data = load_symbols(elfs, symfile.data_names(ROOT))
    in_main = {a for a in funcs if MAIN_LO <= a < MAIN_HI}
    print("callbacks: %d function entry addresses (%d in the resident image) and %d main data symbols from %d ELF files; "
          "coverage: %s" % (len(funcs), len(in_main), len(data), len(elfs), coverage), file=out)
    print("  scanned: aligned u32; top byte 0x00/0xA0 (kuseg/kseg1); other top byte (tagged); u32 at offset 2 mod 4 "
          "(unaligned); halfword pairs in one 16-byte window (split). Not scanned: byte offsets 1 and 3, pairs across "
          "windows, computed targets. Each count is `words(distinct addresses)/decoy`: the decoy is the same scan with "
          "bit 18 of every target flipped. A target inside a data chunk of the archive is not counted (the chunk is "
          "loaded there).", file=out)
    sets = {"func": set(funcs), "func-decoy": {a ^ DECOY_BIT for a in funcs},
            "data": set(data), "data-decoy": {a ^ DECOY_BIT for a in data}}
    seen = set()
    hits = collections.defaultdict(collections.Counter)
    sections = collections.defaultdict(collections.Counter)
    for arch in archives:
        for chunk in arch.chunks:
            if chunk.key in seen or chunk.kind == "BIN":
                continue
            seen.add(chunk.key)

            def skip(addr, arch=arch):
                other = arch.chunk_at(addr)
                return other is not None and other.kind != "BIN"

            hits[chunk.kind].update(scan_forms(chunk.data[:chunk.size], sets, skip))
            for x in chunk.words():
                if MAIN_LO <= x < MAIN_HI:
                    sections[chunk.kind][main_section(x)] += 1

    def cell(h, name, form):
        vals = [(a, n) for (nm, f, a), n in h.items() if nm == name and f == form]
        return "%d(%d)" % (sum(n for _, n in vals), len(vals))

    names = {"func": funcs, "data": data}
    for name in ("func", "data"):
        for kind in KINDS:
            if kind == "BIN":
                continue
            h = hits[kind]
            cells = " ".join("%s %s/%s" % (f, cell(h, name, f), cell(h, name + "-decoy", f)) for f in FORMS)
            print("  %-4s %s words: %s" % (kind, "function-entry" if name == "func" else "main-data-symbol", cells),
                  file=out)
            top = collections.Counter({a: n for (nm, f, a), n in h.items() if nm == name and f == "aligned"})
            if top:
                print("       aligned: " + ", ".join("0x%08X %s x%d" % (a, sorted(names[name][a])[0], n)
                                                       for a, n in top.most_common(4)), file=out)
    for kind in KINDS:
        if kind != "BIN" and sections[kind]:
            print("  %-4s resident-image words by section: %s" % (
                kind, ", ".join("%s %d" % (s, n) for s, n in sorted(sections[kind].items()))), file=out)
    return hits


# ---------------------------------------------------------------------------------------------- CLI
def archive_paths(args):
    if args.archive_dir is None:
        args.archive_dir = mmlarc.ARCHIVE_DIR
    if args.all:
        paths = sorted(Path(args.archive_dir).glob("*.BIN"))
    else:
        paths = [Path(a) if Path(a).exists() else Path(args.archive_dir) / a for a in args.archives]
    missing = [p for p in paths if not p.is_file()]
    if missing or not paths:
        raise FileNotFoundError(", ".join(map(str, missing)) or "no archives under %s" % args.archive_dir)
    return paths


def resolve_elfs(args):
    """(ELF files, coverage text) for --callbacks: the explicit list (every file must exist; the run is partial) or
    the complete default inventory."""
    if args.elf is not None:
        if not args.elf:
            raise SetupError("--elf needs at least one file")
        missing = [str(e) for e in args.elf if not Path(e).is_file()]
        if missing:
            raise SetupError("no such ELF file: %s" % ", ".join(missing))
        return list(args.elf), "partial (explicit --elf: %d files; the full survey is main plus %d overlay ELF files)" % (
            len(args.elf), EXPECTED_OVERLAYS)
    return default_elfs(args.build_dir), "full (main + %d overlay ELF files)" % EXPECTED_OVERLAYS


def run(args, out=None):
    out = out or sys.stdout
    paths = archive_paths(args)
    elfs = resolve_elfs(args) if args.callbacks else None
    archives = [load_archive(p) for p in paths]
    findings = ["%s: type-0 chunks %d and %d overlap in RAM" % (a.name, i, j) for a in archives
                for i, j in a.image.overlaps]
    wnames = args.walks.split(",") if args.walks else (list(DEFAULT_ALL_WALKS) if args.all else list(WALKS))
    bad = [w for w in wnames if w not in WALKS]
    if bad:
        raise ValueError("unknown walk %s (known: %s)" % (",".join(bad), ",".join(WALKS)))
    n_walks, n_nodes, sums, n_arch = 0, 0, [], 0
    if not args.census or args.walks:
        for arch in archives:
            if args.all and not any(arch.of_kind(w.upper()) for w in wnames):
                continue
            n_arch += 1
            for wname in wnames:
                for chunk, dec in walk(arch, wname):
                    line, visited = walk_line(arch, chunk, dec)
                    print(line, file=out)
                    n_walks += 1
                    n_nodes += len(visited)
                    sums.append(checksum(visited))
                    findings.extend(dec.findings)
    if args.census:
        f, _, _ = census(archives, out)
        findings.extend(f)
    if args.callbacks:
        callbacks(archives, out, *elfs)
    for f in dict.fromkeys(findings):
        print("finding: " + f, file=out)
    if n_walks:
        print("datawalk: %d archives, %d walks, %d nodes, %d findings, all-fnv1a32=0x%08X" %
              (n_arch, n_walks, n_nodes, len(set(findings)), fnv1a32(u32s(sums))), file=out)
    elif findings:
        print("datawalk: %d findings" % len(set(findings)), file=out)
    return 1 if findings else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("archives", nargs="*", help="archive file names or paths (under --archive-dir if bare)")
    ap.add_argument("--all", action="store_true", help="every archive with a chunk of a walked kind (IDX/EBD)")
    ap.add_argument("--archive-dir", type=Path)
    ap.add_argument("--walks", help="comma list of walks: " + ",".join(WALKS) +
                    " (default: all for named archives, idx,ebd for --all)")
    ap.add_argument("--census", action="store_true", help="classify every address-like word (all archives named)")
    ap.add_argument("--callbacks", action="store_true", help="function-entry and data-symbol survey (needs the built ELF files)")
    ap.add_argument("--elf", nargs="*", type=Path, help="ELF files for --callbacks (a partial survey; default: main "
                    "and every overlay)")
    ap.add_argument("--build-dir", type=Path, default=BUILD_DIR, help="build tree holding main.elf and ovl/ (default build/us)")
    args = ap.parse_args(argv)
    if not args.all and not args.archives:
        ap.error("name an archive or use --all")
    try:
        return run(args)
    except (OSError, ValueError, struct.error, SetupError) as e:
        print("datawalk: %s" % e, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
