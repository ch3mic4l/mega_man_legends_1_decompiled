#!/usr/bin/env python3
"""Loader and validator for the PS1 metadata snapshot used by the native PC build.

The native PC player must not need the PS1 matching-build artifacts (`build/us/main.elf`,
`build/us/ovl/*.elf`, `build/us/ovl/*.bin` and `objdiff.json`) on a machine that cannot build them.
A snapshot generated once from a Linux matching build (tools/pc/ps1_metadata.py) carries only the
symbol/address/size/tag metadata those tools consume: no section bytes, no code or data words, no
game payload contents. See docs/pc-metadata.md for the format and the generation command.

Schema identity: `schema == "mml-pc-ps1-metadata"`, `schema_version == 1`.
"""
import json
import re
from pathlib import Path

SCHEMA = "mml-pc-ps1-metadata"
VERSION = 1

# PS1 address windows (include/memmap.h is the source of truth; duplicated here so the loader has no build dependency).
RAM_BASE = 0x80000000
RAM_SIZE = 0x200000
RAM_END = RAM_BASE + RAM_SIZE
SCRATCH_BASE = 0x1F800000
SCRATCH_SIZE = 0x2000
SCRATCH_END = SCRATCH_BASE + SCRATCH_SIZE

BINDS = frozenset(("STB_LOCAL", "STB_GLOBAL", "STB_WEAK"))
TYPES = frozenset(("STT_FUNC", "STT_OBJECT", "STT_NOTYPE"))
SHNDX = frozenset(("SHN_UNDEF", "SHN_ABS", "SHN_COMMON", "defined"))
TIERS = frozenset(("asm", "functional", "matching", "fakematch"))
OVERLAY_ID = re.compile(r"^(?:st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)$")
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
REL_PATH = re.compile(r"^[A-Za-z0-9._+-]+(?:/[A-Za-z0-9._+-]+)*$")

TOP_KEYS = frozenset(("schema", "schema_version", "ps1_version", "main", "overlays", "aliases", "units", "tiers"))
MAIN_KEYS = frozenset(("symbols", "functions", "data_symbols", "data_skipped", "bss"))
OVERLAY_KEYS = frozenset(("window", "size", "tag", "symbols", "functions", "data_symbols", "data_skipped", "r4_entries"))
UNIT_KEYS = frozenset(("name", "category", "source"))


class MetadataError(ValueError):
    """A missing, malformed or inconsistent metadata snapshot."""


def place(addr):
    """The PS1 data-slot expression of `addr`, or None when it is neither RAM nor the backed scratchpad."""
    if RAM_BASE <= addr < RAM_END:
        return f"ps1ram + 0x{addr - RAM_BASE:X}"
    if SCRATCH_BASE <= addr < SCRATCH_END:
        return f"g_scratch + 0x{addr - SCRATCH_BASE:X}"
    return None


def _is_int(value):
    return type(value) is int


def _uint32(value):
    return _is_int(value) and 0 <= value <= 0xFFFFFFFF


def _fail(where, msg):
    raise MetadataError(f"{where}: {msg}")


def _exact_keys(obj, keys, where, what):
    if not isinstance(obj, dict):
        _fail(where, f"{what} must be an object")
    got, want = set(obj), set(keys)
    if got != want:
        extra, missing = sorted(got - want), sorted(want - got)
        parts = []
        if missing:
            parts.append("missing " + ", ".join(missing))
        if extra:
            parts.append("unknown " + ", ".join(extra))
        _fail(where, f"{what} has " + "; ".join(parts))


def _validate_symbols(rows, where):
    if not isinstance(rows, list):
        _fail(where, "symbols must be a list")
    for i, row in enumerate(rows):
        at = f"{where}.symbols[{i}]"
        if not isinstance(row, list) or len(row) != 6:
            _fail(at, "expected [name, address, size, bind, type, shndx]")
        name, addr, size, bind, typ, shndx = row
        if not isinstance(name, str) or not name or "\x00" in name:
            _fail(at, "name must be a non-empty string without NUL")
        if not _uint32(addr) or not _uint32(size):
            _fail(at, "address and size must be unsigned 32-bit integers")
        if bind not in BINDS:
            _fail(at, f"unknown bind {bind!r}")
        if typ not in TYPES:
            _fail(at, f"unknown type {typ!r}")
        if shndx not in SHNDX:
            _fail(at, f"unknown shndx {shndx!r}")


def _validate_functions(rows, where, window=None, extent=None):
    if not isinstance(rows, list):
        _fail(where, "functions must be a list")
    seen = {}
    for i, row in enumerate(rows):
        at = f"{where}.functions[{i}]"
        if not isinstance(row, list) or len(row) != 3:
            _fail(at, "expected [name, address, size]")
        name, addr, size = row
        if not isinstance(name, str) or not name or "\x00" in name:
            _fail(at, "name must be a non-empty string without NUL")
        if not _uint32(addr) or not _uint32(size):
            _fail(at, "address and size must be unsigned 32-bit integers")
        if not RAM_BASE <= addr < RAM_END:
            _fail(at, f"{name} at 0x{addr:08X} is outside PS1 RAM")
        if window is not None and extent is not None:
            if not window <= addr <= window + extent:
                _fail(at, f"{name} at 0x{addr:08X} is outside its overlay window 0x{window:08X}..0x{window + extent:08X}")
            if size and addr + size > window + extent:
                _fail(at, f"{name} at 0x{addr:08X} ({size} B) runs past its overlay window 0x{window:08X}..0x{window + extent:08X}")
        prev = seen.get(name)
        if prev is not None and prev != (addr, size):
            _fail(at, f"function {name} is listed at 0x{prev[0]:08X}/{prev[1]} and 0x{addr:08X}/{size}")
        seen[name] = (addr, size)
    return seen


def _validate_data_symbols(mapping, where):
    if not isinstance(mapping, dict):
        _fail(where, "data_symbols must be an object")
    out = {}
    for name, addr in mapping.items():
        at = f"{where}.data_symbols[{name!r}]"
        if not isinstance(name, str) or not IDENT.match(name):
            _fail(at, "name must be a C identifier")
        if not _uint32(addr):
            _fail(at, "address must be an unsigned 32-bit integer")
        if place(addr) is None:
            _fail(at, f"address 0x{addr:08X} is outside PS1 RAM and the scratchpad")
        out[name] = addr
    return out


def _validate_skipped(mapping, where):
    if not isinstance(mapping, dict):
        _fail(where, "data_skipped must be an object")
    for reason, count in mapping.items():
        if not isinstance(reason, str) or not reason or not isinstance(count, int) or isinstance(count, bool) or count < 0:
            _fail(where, f"data_skipped[{reason!r}] must be a non-negative integer count")


def _validate_elf(obj, where, overlay=False):
    _exact_keys(obj, OVERLAY_KEYS if overlay else MAIN_KEYS, where, "overlay" if overlay else "main")
    if overlay:
        if not _uint32(obj["window"]) or not RAM_BASE <= obj["window"] < RAM_END:
            _fail(where, "window must be an address in PS1 RAM")
        if not _uint32(obj["size"]) or obj["size"] == 0:
            _fail(where, "size must be a positive unsigned 32-bit integer")
        if not _uint32(obj["tag"]) or obj["tag"] == 0:
            _fail(where, "tag must be a non-zero 32-bit word")
    _validate_symbols(obj["symbols"], where)
    funcs = _validate_functions(obj["functions"], where, obj["window"], obj["size"]) if overlay else \
        _validate_functions(obj["functions"], where)
    _validate_data_symbols(obj["data_symbols"], where)
    _validate_skipped(obj["data_skipped"], where)
    if overlay:
        entries = obj["r4_entries"]
        if not isinstance(entries, list):
            _fail(where, "r4_entries must be a list")
        seen_addrs = set()
        for i, pair in enumerate(entries):
            at = f"{where}.r4_entries[{i}]"
            if not isinstance(pair, list) or len(pair) != 2:
                _fail(at, "expected [address, function]")
            addr, name = pair
            if not _uint32(addr) or not isinstance(name, str) or not name:
                _fail(at, "address must be a 32-bit integer and function a non-empty string")
            if addr in seen_addrs:
                _fail(at, f"duplicate R4 entry address 0x{addr:08X}")
            seen_addrs.add(addr)
            ext = funcs.get(name)
            if ext is None:
                _fail(at, f"{name} is not a function of this overlay")
            faddr, fsize = ext
            if not faddr < addr < faddr + fsize:
                _fail(at, f"0x{addr:08X} is not a word inside {name} (0x{faddr:08X}, {fsize} B)")
    else:
        bss = obj["bss"]
        if bss is not None:
            _exact_keys(bss, ("start", "end"), f"{where}.bss", "bss")
            start, end = bss["start"], bss["end"]
            if not _uint32(start) or not _uint32(end):
                _fail(f"{where}.bss", "start and end must be unsigned 32-bit integers")
            if not (RAM_BASE <= start < end <= RAM_END):
                _fail(f"{where}.bss", f"0x{start:08X}..0x{end:08X} is not a range inside RAM")


def validate(doc, where="<metadata>"):
    """Validate a snapshot document; raises MetadataError on any structural, range or collision problem. The exact key
    sets at every level are part of the schema: a snapshot cannot carry extra byte blobs through unknown fields."""
    if not isinstance(doc, dict):
        _fail(where, "metadata must be a JSON object")
    _exact_keys(doc, TOP_KEYS, where, "metadata")
    if doc["schema"] != SCHEMA:
        _fail(where, f"schema {doc['schema']!r}, expected {SCHEMA!r}")
    if not _is_int(doc["schema_version"]) or doc["schema_version"] != VERSION:
        _fail(where, f"unsupported schema_version {doc['schema_version']!r} (expected {VERSION})")
    if not isinstance(doc["ps1_version"], str) or not re.fullmatch(r"[a-z0-9]+", doc["ps1_version"]):
        _fail(where, "ps1_version must be a short lowercase version string")

    _validate_elf(doc["main"], f"{where}.main")

    overlays = doc["overlays"]
    if not isinstance(overlays, dict):
        _fail(where, "overlays must be an object")
    seen_tags = {}
    for oid in sorted(overlays):
        at = f"{where}.overlays.{oid}"
        if not OVERLAY_ID.match(oid):
            _fail(at, "not an overlay id")
        _validate_elf(overlays[oid], at, overlay=True)
        key = (overlays[oid]["window"], overlays[oid]["tag"])
        if key in seen_tags:
            _fail(at, f"same window 0x{key[0]:08X} and tag 0x{key[1]:08X} as overlay {seen_tags[key]}")
        seen_tags[key] = oid

    aliases = doc["aliases"]
    if not isinstance(aliases, list):
        _fail(where, "aliases must be a list")
    alias_seen = {}
    for i, pair in enumerate(aliases):
        at = f"{where}.aliases[{i}]"
        if not isinstance(pair, list) or len(pair) != 2:
            _fail(at, "expected [alias, target]")
        alias, target = pair
        if not isinstance(alias, str) or not IDENT.match(alias) or not isinstance(target, str) or not IDENT.match(target):
            _fail(at, "alias and target must be C identifiers")
        if alias in alias_seen:
            _fail(at, f"alias {alias} is listed twice")
        alias_seen[alias] = target

    units = doc["units"]
    if not isinstance(units, list):
        _fail(where, "units must be a list")
    unit_names = set()
    prefixes = set()
    for i, unit in enumerate(units):
        at = f"{where}.units[{i}]"
        _exact_keys(unit, UNIT_KEYS, at, "unit")
        for key in ("name", "category", "source"):
            if not isinstance(unit[key], str) or not unit[key]:
                _fail(at, f"{key} must be a non-empty string")
        if "/" not in unit["name"]:
            _fail(at, "name must be '<link>/<unit>'")
        if unit["name"] in unit_names:
            _fail(at, f"unit {unit['name']} is listed twice")
        unit_names.add(unit["name"])
        prefixes.add(unit["name"].split("/", 1)[0])
        src = unit["source"]
        if src.startswith("/") or "\\" in src or ".." in src.split("/") or not REL_PATH.match(src):
            _fail(at, f"source {src!r} is not a clean repo-relative path")

    tiers = doc["tiers"]
    if not isinstance(tiers, dict):
        _fail(where, "tiers must be an object")
    if set(tiers) != prefixes:
        extra, missing = sorted(set(tiers) - prefixes), sorted(prefixes - set(tiers))
        parts = []
        if missing:
            parts.append("missing " + ", ".join(missing))
        if extra:
            parts.append("unknown " + ", ".join(extra))
        _fail(where, "tiers links do not match the unit list (" + "; ".join(parts) + ")")
    for link in sorted(tiers):
        table = tiers[link]
        if not isinstance(table, dict):
            _fail(f"{where}.tiers.{link}", "must be an object")
        for name, tier in table.items():
            if not isinstance(name, str) or not name or not isinstance(tier, str) or tier not in TIERS:
                _fail(f"{where}.tiers.{link}", f"bad tier entry {name!r}: {tier!r}")

    # data names reach one ps1ram slot whichever ELF defines them; two addresses for one name are ambiguous
    merged = dict(doc["main"]["data_symbols"])
    for oid in sorted(overlays):
        for name, addr in sorted(overlays[oid]["data_symbols"].items()):
            known = merged.get(name)
            if known is not None and known != addr:
                _fail(f"{where}.overlays.{oid}", f"data symbol {name} is at 0x{addr:08X}, elsewhere at 0x{known:08X}")
            merged[name] = addr

    # aliases must name a known data target and, if an ELF already defines the alias, at that target's address
    for alias, target in sorted(alias_seen.items()):
        if target not in merged:
            _fail(where, f"alias {alias} = {target}: {target} is not a data symbol of the snapshot")
        if alias in merged and merged[alias] != merged[target]:
            _fail(where, f"alias {alias} is at 0x{merged[alias]:08X}, its target {target} at 0x{merged[target]:08X}")


class Ps1Metadata:
    """A validated PS1 metadata snapshot with accessors for the PC build tools."""

    def __init__(self, doc, path=None):
        self.path = path
        validate(doc, str(path) if path is not None else "<metadata>")
        self.doc = doc

    @property
    def version(self):
        return self.doc["ps1_version"]

    def _elf(self, link):
        if link == "main":
            return self.doc["main"]
        try:
            return self.doc["overlays"][link]
        except KeyError:
            raise MetadataError(f"{self.path or '<metadata>'}: no overlay {link!r}") from None

    def links(self):
        """['main', <overlay ids sorted>]."""
        return ["main", *sorted(self.doc["overlays"])]

    def overlays(self):
        return sorted(self.doc["overlays"])

    def has_overlay(self, oid):
        return oid in self.doc["overlays"]

    def symbols(self, link="main"):
        """[(name, address, bind, type, shndx)] in the shape tools/pc/gen_syms.py's ELF symbol reader returns."""
        return [(name, addr, bind, typ, shndx)
                for name, addr, _size, bind, typ, shndx in self._elf(link)["symbols"]]

    def symbol_rows(self, link="main"):
        """[[name, address, size, bind, type, shndx]] as stored in the snapshot."""
        return list(self._elf(link)["symbols"])

    def functions(self, link="main"):
        """{function name: (address, size)} (the redux_fncov.elf_functions view of the ELF)."""
        return {name: (addr, size) for name, addr, size in self._elf(link)["functions"]}

    def function_rows(self, link="main"):
        return list(self._elf(link)["functions"])

    def addrs(self, link="main"):
        """{symbol name: address}; the first symbol of a name wins, as in closure.main_symbols."""
        out = {}
        for name, addr, _bind, _typ, _shndx in self.symbols(link):
            out.setdefault(name, addr)
        return out

    def data_symbols(self, link="main"):
        """{data symbol name: address} of one ELF."""
        return dict(self._elf(link)["data_symbols"])

    def data_slots(self, link="main"):
        """{data symbol name: (address, linker expression)} for the ps1ram/g_scratch PROVIDE slots."""
        out = {}
        for name, addr in self._elf(link)["data_symbols"].items():
            expr = place(addr)
            if expr is None:
                raise MetadataError(f"{self.path or '<metadata>'}: {name} address 0x{addr:08X} is outside RAM/scratchpad")
            out[name] = (addr, expr)
        return out

    def data_skipped(self, link="main"):
        return dict(self._elf(link)["data_skipped"])

    def bss(self):
        """(start, end) of crt0's cleared range, or None."""
        bss = self.doc["main"]["bss"]
        return None if bss is None else (bss["start"], bss["end"])

    def aliases(self):
        """[(alias, target)] of second-link names."""
        return [tuple(pair) for pair in self.doc["aliases"]]

    def overlay_doc(self, oid):
        return self._elf(oid)

    def window(self, oid):
        return self._elf(oid)["window"]

    def overlay_size(self, oid):
        return self._elf(oid)["size"]

    def tag(self, oid):
        return self._elf(oid)["tag"]

    def r4_entries(self, oid):
        """{address: function name} of extra R4 entries (pending FORWARD dual-entry sites)."""
        return {addr: name for addr, name in self._elf(oid)["r4_entries"]}

    def units(self):
        """[{'name', 'category', 'source'}] of objdiff's unit list."""
        return [dict(unit) for unit in self.doc["units"]]

    def unit_sources(self, link):
        return [u["source"] for u in self.doc["units"] if u["name"].split("/", 1)[0] == link]

    def tiers(self, link):
        """{function: tier} captured from the C units of a link (main or overlay id)."""
        try:
            return dict(self.doc["tiers"][link])
        except KeyError:
            raise MetadataError(f"{self.path or '<metadata>'}: no tier table for {link!r}") from None

    def global_addresses(self, links=None):
        """{name: address} of the global, defined symbols of `links` (default main then overlays in id order); the first
        address of a name wins, matching gen_syms.global_addresses([main.elf, *overlay.elfs]). The snapshot keeps the
        global/weak symbol rows and configured alias names needed for this check; local labels are omitted."""
        out = {}
        for link in (self.links() if links is None else links):
            for name, addr, bind, _typ, shndx in self.symbols(link):
                if name and bind == "STB_GLOBAL" and shndx != "SHN_UNDEF":
                    out.setdefault(name, addr)
        return out


def load(path):
    """Read and validate a snapshot from `path`; raises MetadataError (missing, malformed JSON or validation failure)."""
    path = Path(path)
    try:
        text = path.read_text(encoding="utf-8")
    except OSError as e:
        raise MetadataError(f"{path}: {e.strerror or e}") from None
    try:
        doc = json.loads(text)
    except ValueError as e:
        raise MetadataError(f"{path}: malformed JSON: {e}") from None
    return Ps1Metadata(doc, path)
