#!/usr/bin/env python3
"""Extract the PS1 metadata snapshot consumed by the native PC build (schema: tools/pc/pc_metadata.py).

Run this where a Linux matching build exists (after `make` and `make expected` so objdiff.json exists):

    .venv/bin/python tools/pc/ps1_metadata.py \
        --build-dir build/us \
        --out config/ps1_metadata.us.json

The snapshot holds only metadata, never game bytes or code/data words:
  * main and every overlay's symbol names, addresses, sizes, bind/type/section kind, function list and
    generated data-symbol slots (`gen_syms.data_symbols`), plus crt0's bss bounds;
  * every overlay's id, window, payload size, tag word (the chunk id in the payload's first 4 bytes),
    function list, data slots and pending FORWARD dual-entry R4 addresses (`dualentry.r4_entries`);
  * the second-link aliases (config/link_aliases.<ver>.txt), objdiff's unit/source mapping, and each
    link's function tiers captured from the C sources at extraction time.

What each PC tool reads from matching-build artifacts today (the reason the snapshot carries these fields):
  * configure_pc.py: only existence of main.elf and paths for overlay ELFs/.bin, objdiff.json as ninja inputs;
    with `--metadata FILE` it takes the unit/source mapping, symbols, overlays, tiers and R4 entries from the
    snapshot and wires the gensyms/ovl_link/closure rules with `--metadata FILE` (no matching-build artifact needed);
  * gen_syms.py: main/overlay ELF symbol tables (data classification, collisions, bss symbols, global alias
    address check), config/link_aliases.us.txt and symfile data names;
  * closure.py: main/overlay ELF function symbols and all symbol addresses (entry), gen_syms data symbols,
    overlay .bin first words (tag), config/overlays.us.yaml windows, dualentry.r4_entries from overlay ELF
    code words, and redux_fncov.source_tiers from objdiff.json + the C sources;
  * dualentry.py + redux_fncov.py + ovl_link.py: overlay/main ELF function symbols (and dualentry code words
    for pending aliases); redux_fncov also uses objdiff units and source tiers; the loader API exposes the
    same views so these consumers switch to the snapshot (`ovl_link.py --metadata FILE --id <id>` does).

The committed snapshot (config/ps1_metadata.us.json) was generated this way from a clean matching build; regenerate
and commit it when units, symbols, overlays or tiers change (it contains no game bytes). See docs/pc-metadata.md.

Exit 0; 1 bad/inconsistent input or validation failure; 2 missing input/config or bad usage.
"""
import argparse
import json
import struct
import sys
from pathlib import Path

import yaml
from elftools.common.exceptions import ELFError
from elftools.elf.enums import ENUM_ST_INFO_BIND, ENUM_ST_INFO_TYPE, ENUM_ST_SHNDX

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import dualentry  # noqa: E402
import gen_syms  # noqa: E402
import ovl_symbols  # noqa: E402
import pc_metadata  # noqa: E402
import progress  # noqa: E402
import redux_fncov  # noqa: E402

BIND_VALUES = frozenset(("STB_LOCAL", "STB_GLOBAL", "STB_WEAK"))
TYPE_VALUES = frozenset(("STT_FUNC", "STT_OBJECT", "STT_NOTYPE"))
SPECIAL_SHNDX = frozenset(("SHN_UNDEF", "SHN_ABS", "SHN_COMMON"))


class ExtractError(Exception):
    """A missing, malformed or inconsistent input (exit 1, or 2 for missing files/usage)."""

    def __init__(self, msg, code=1):
        super().__init__(msg)
        self.code = code


def elf_symbol_rows(elf_path):
    """[[name, address, size, bind, type, shndx]] of an ELF's .symtab (the named FUNC/OBJECT/NOTYPE symbols only),
    decoded directly like gen_syms.symbols (fast for the 45 PS1 ELFs) with the size field kept."""
    try:
        elf = gen_syms.open_elf(elf_path)
    except gen_syms.GenError as e:
        raise ExtractError(str(e), e.code) from None
    tab = elf.get_section_by_name(".symtab")
    if tab is None:
        return []
    record = struct.Struct(("<" if elf.little_endian else ">") + ("IIIBBH" if elf.elfclass == 32 else "IBBHQQ"))
    raw = tab.data()
    strings = elf.get_section(tab["sh_link"]).data()
    stride = tab["sh_entsize"]
    if stride < record.size or len(raw) % stride:
        raise ExtractError(f"{elf_path}: malformed ELF symbol table size")
    binds = {v: k for k, v in ENUM_ST_INFO_BIND.items() if isinstance(v, int)}
    types = {v: k for k, v in ENUM_ST_INFO_TYPE.items() if isinstance(v, int)}
    indices = {v: k for k, v in ENUM_ST_SHNDX.items() if isinstance(v, int)}
    out, seen = [], set()
    for offset in range(0, len(raw), stride):
        fields = record.unpack_from(raw, offset)
        if elf.elfclass == 32:
            name, value, size, info, _other, shndx = fields
        else:
            name, info, _other, shndx, value, size = fields
        end = strings.find(b"\0", name)
        if name >= len(strings) or end < 0:
            raise ExtractError(f"{elf_path}: malformed ELF symbol name")
        name = strings[name:end].decode("utf-8", errors="replace")
        bind = binds.get(info >> 4, info >> 4)
        typ = types.get(info & 15, info & 15)
        shndx = indices.get(shndx, shndx)
        if not name or typ not in TYPE_VALUES or bind not in BIND_VALUES:
            continue
        token = shndx if isinstance(shndx, str) and shndx in SPECIAL_SHNDX else "defined"
        row = (name, value, size, bind, typ, token)
        if row in seen:
            continue
        seen.add(row)
        out.append(list(row))
    out.sort(key=lambda r: (r[1], r[0], r[2], r[3], r[4], r[5]))
    return out


def _load_overlay_config(root, version):
    path = Path(root) / "config" / f"overlays.{version}.yaml"
    try:
        doc = yaml.safe_load(path.read_text())
    except OSError as e:
        raise ExtractError(f"{path}: {e.strerror}", 2) from None
    except yaml.YAMLError as e:
        raise ExtractError(f"{path}: {e}") from None
    units = doc.get("units") if isinstance(doc, dict) else None
    if not isinstance(units, list):
        raise ExtractError(f"{path}: no `units:` list")
    out = {}
    for unit in units:
        try:
            oid = unit["id"]
            window = int(unit["vram"], 0)
            size = int(unit["size"])
        except (KeyError, TypeError, ValueError) as e:
            raise ExtractError(f"{path}: bad overlay entry: {e}") from None
        if oid in out:
            raise ExtractError(f"{path}: overlay {oid} listed twice")
        out[oid] = {"window": window, "size": size}
    return out


def _load_aliases(root, version, explicit):
    if explicit is not None:
        path = Path(explicit)
        missing_code = 2
    else:
        path = Path(root) / "config" / f"link_aliases.{version}.txt"
        missing_code = None
    if not path.is_file():
        if missing_code is None:
            return []
        raise ExtractError(f"{path}: not found", missing_code)
    try:
        pairs = ovl_symbols.read_aliases(path.read_text().splitlines())
    except (OSError, ValueError) as e:
        raise ExtractError(f"{path}: {e}", 1) from None
    pairs = sorted((alias, target) for alias, target in pairs)
    seen = {}
    for alias, target in pairs:
        if alias in seen:
            raise ExtractError(f"{path}: alias {alias} is listed twice")
        seen[alias] = target
    return pairs


def _read_tag(bin_path):
    try:
        with open(bin_path, "rb") as f:
            head = f.read(4)                      # only the tag word; no payload bytes are read or kept
    except OSError as e:
        raise ExtractError(f"{bin_path}: {e.strerror or e}", 2) from None
    if len(head) < 4:
        raise ExtractError(f"{bin_path}: shorter than 4 bytes")
    tag = int.from_bytes(head, "little")
    if tag == 0:
        raise ExtractError(f"{bin_path}: tag word is 0 (nothing loaded)")
    return tag


def _data_view(elf_path, named):
    try:
        data, skipped = gen_syms.data_symbols(str(elf_path), named)
    except gen_syms.GenError as e:
        raise ExtractError(str(e), e.code) from None
    return ({name: addr for name, (addr, _expr) in sorted(data.items())},
            {reason: count for reason, count in sorted(skipped.items())})


def _function_view(elf_path):
    try:
        funcs = redux_fncov.elf_functions(str(elf_path))
    except (OSError, ELFError, redux_fncov.SetupError) as e:
        raise ExtractError(f"{elf_path}: {e}") from None
    return [[name, addr, size] for name, addr, size in sorted(funcs, key=lambda r: (r[1], r[0], r[2]))]


def _units_and_tiers(root, objdiff, tiers):
    if not objdiff.is_file():
        raise ExtractError(f"{objdiff}: not found (run `make expected` first)", 2)
    try:
        units = progress.load_units(root)
    except SystemExit as e:
        raise ExtractError(str(e)) from None
    unit_doc = sorted(({"name": u["name"], "category": u["category"], "source": u["source"]} for u in units),
                      key=lambda u: u["name"])
    if len({u["name"] for u in unit_doc}) != len(unit_doc):
        raise ExtractError(f"{objdiff}: duplicate unit names")
    prefixes = sorted({u["name"].split("/", 1)[0] for u in unit_doc})
    tier_doc = {}
    for prefix in prefixes:
        if tiers is not None and prefix in tiers:
            table = tiers[prefix]
        else:
            try:
                table = redux_fncov.source_tiers(prefix, root)
            except redux_fncov.SetupError as e:
                raise ExtractError(str(e)) from None
        tier_doc[prefix] = {name: tier for name, tier in sorted(table.items())}
    return unit_doc, tier_doc


def extract(root=ROOT, version="us", build_dir="build/us", aliases=None, tiers=None):
    """Build and validate the snapshot document from a matching build under `root`."""
    root = Path(root)
    build = Path(build_dir)
    if not build.is_absolute():
        build = root / build
    main_elf = build / "main.elf"
    ovl_dir = build / "ovl"
    if not main_elf.is_file():
        raise ExtractError(f"{main_elf}: not found (run `make` first)", 2)

    try:
        named = gen_syms.named_data(root)
    except OSError as e:
        raise ExtractError(f"symbols files: {e.strerror or e}", 2) from None

    try:
        main_bss = gen_syms.bss_bounds(str(main_elf))
    except gen_syms.GenError as e:
        raise ExtractError(str(e), e.code) from None
    main_data, main_skipped = _data_view(main_elf, named)
    alias_pairs = _load_aliases(root, version, aliases)
    alias_names = {name for pair in alias_pairs for name in pair}

    def compact_symbols(path, keep_names=(), only_keep=False):
        """Main keeps global/weak symbols plus configured alias names; overlays keep only configured alias names
        (their own functions/data have dedicated fields). Local splat labels are not needed by the PC build."""
        rows = elf_symbol_rows(path)
        if only_keep:
            return [row for row in rows if row[0] in keep_names]
        return [row for row in rows if row[3] in ("STB_GLOBAL", "STB_WEAK") or row[0] in keep_names]

    main_doc = {
        "symbols": compact_symbols(main_elf, alias_names),
        "functions": _function_view(main_elf),
        "data_symbols": main_data,
        "data_skipped": main_skipped,
        "bss": None if main_bss is None else {"start": main_bss[0], "end": main_bss[1]},
    }

    overlays_cfg = _load_overlay_config(root, version)
    seen_data = dict(main_data)
    dualentry_cfg = root / "config" / f"dualentry.{version}.yaml"
    overlays_doc = {}
    for oid in sorted(overlays_cfg):
        cfg = overlays_cfg[oid]
        elf, binary = ovl_dir / f"{oid}.elf", ovl_dir / f"{oid}.bin"
        for path in (elf, binary):
            if not path.is_file():
                raise ExtractError(f"{path}: not found (run `make` first)", 2)
        tag = _read_tag(binary)
        data, skipped = _data_view(elf, named)
        entries = {}
        if dualentry_cfg.is_file():
            try:
                entries = dualentry.r4_entries(root, version, oid, str(elf))
            except dualentry.InputError as e:
                raise ExtractError(f"{oid}: {e}") from None
        new_data = {}
        for name, addr in sorted(data.items()):
            if name in seen_data:
                if seen_data[name] != addr:
                    raise ExtractError(f"{oid}: data symbol {name} is at 0x{addr:08X}, elsewhere at 0x{seen_data[name]:08X}")
                continue
            seen_data[name] = addr
            new_data[name] = addr
        overlays_doc[oid] = {
            "window": cfg["window"],
            "size": cfg["size"],
            "tag": tag,
            "symbols": compact_symbols(elf, alias_names, only_keep=True),
            "functions": _function_view(elf),
            "data_symbols": new_data,
            "data_skipped": skipped,
            "r4_entries": [[addr, name] for addr, name in sorted(entries.items())],
        }

    unit_doc, tier_doc = _units_and_tiers(root, root / "objdiff.json", tiers)

    doc = {
        "schema": pc_metadata.SCHEMA,
        "schema_version": pc_metadata.VERSION,
        "ps1_version": version,
        "main": main_doc,
        "overlays": overlays_doc,
        "aliases": [[alias, target] for alias, target in alias_pairs],
        "units": unit_doc,
        "tiers": tier_doc,
    }
    # Validate the same document the loader will see (ranges, collisions, aliases, tiers, no unknown keys). The loader's
    # alias check covers target data names; repeat gen_syms' ELF alias-address check against the extracted symbol tables.
    try:
        pc_metadata.validate(doc, str(main_elf.parent))
    except pc_metadata.MetadataError as e:
        raise ExtractError(str(e)) from None
    try:
        slot_syms = {name: (addr, pc_metadata.place(addr)) for name, addr in main_data.items()}
        gen_syms.add_overlay_symbols(slot_syms, [str(ovl_dir / f"{oid}.elf") for oid in sorted(overlays_doc)], named)
        gen_syms.apply_aliases(slot_syms, alias_pairs, set(), gen_syms.global_addresses([str(main_elf), *(
            str(ovl_dir / f"{oid}.elf") for oid in sorted(overlays_doc))]))
    except gen_syms.GenError as e:
        raise ExtractError(str(e), e.code) from None
    return doc


def render(doc):
    """Deterministic compact JSON text for a validated snapshot document."""
    return json.dumps(doc, separators=(",", ":"), sort_keys=True) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description="Extract a no-game-bytes PS1 metadata snapshot for the PC build.")
    ap.add_argument("--root", default=str(ROOT), help="tree root holding config/, src/, objdiff.json and build/")
    ap.add_argument("--version", default="us", help="PS1 version/region (default us)")
    ap.add_argument("--build-dir", default="build/us", help="matching build tree under --root (default build/us)")
    ap.add_argument("--aliases", default=None,
                    help="second-link alias file (default config/link_aliases.<ver>.txt under --root when present)")
    ap.add_argument("--out", default=None, help="snapshot JSON output (default config/ps1_metadata.<ver>.json under --root)")
    args = ap.parse_args(argv)
    root = Path(args.root)
    out = Path(args.out) if args.out is not None else root / "config" / f"ps1_metadata.{args.version}.json"
    try:
        doc = extract(root, args.version, args.build_dir, args.aliases)
        text = render(doc)
    except ExtractError as e:
        print(f"ps1_metadata: {e}", file=sys.stderr)
        return e.code
    try:
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(text)
    except OSError as e:
        print(f"ps1_metadata: {out}: {e.strerror or e}", file=sys.stderr)
        return 2
    count = sum(1 for _ in doc["main"]["functions"]) + sum(len(o["functions"]) for o in doc["overlays"].values())
    print(f"ps1_metadata: wrote {out} (schema {pc_metadata.VERSION}, {len(doc['overlays'])} overlays, {count} functions, "
          f"{len(doc['units'])} units, no game bytes)", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
