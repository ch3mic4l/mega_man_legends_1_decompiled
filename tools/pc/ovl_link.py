#!/usr/bin/env python3
"""One overlay's PC objects as a single relocatable object with every symbol of the overlay prefixed (docs/pc-port.md, "Overlays"; D-M7 item
2, docs/PLAN.md section 2.7 item 6).

    .venv/bin/python tools/pc/ovl_link.py --id st01 --elf build/us/ovl/st01.elf --out build/pc/ovl/st01.o OBJECT.o [OBJECT.o ...]
    .venv/bin/python tools/pc/ovl_link.py --id st01 --metadata config/ps1_metadata.us.json --out build/pc/ovl/st01.o OBJECT.o [OBJECT.o ...]

All 44 overlays are linked into the one PC program, and 2,947 names are defined in more than one of them (the windows overlap: the 31 stage
overlays share 0x80100000, the 12 SHL overlays 0x800D8800), so a name stands for a different function body per overlay. The tool

  1. runs `ld -r` over the overlay's objects (one object, `text.o`, today): the overlay's own references are resolved among them;
  2. renames every symbol that belongs to the overlay `NAME` -> `<id>__NAME`: each global the objects define (a C function, a common symbol)
     and each undefined reference to a function of the overlay's ELF (a function that is still asm: the closure's stub carries the prefixed
     name). Every other undefined symbol is main's, the runtime's or the host's and stays as it is, and so does a reference to an overlay data
     symbol: data lives in ps1ram at the same address whichever overlay it names (tools/pc/gen_syms.py provides it, unprefixed,
     `--overlay-elf`). With `--metadata FILE` (tools/pc/pc_metadata.py) the overlay's own function names come from the PS1 metadata
     snapshot instead of its matching-build ELF, so a PC machine without build/us/ovl/<id>.elf can link its overlays; `--elf` is unchanged.

On ELF targets (Linux) step 2 is `objcopy --redefine-syms`; on Darwin/Mach-O (Apple ld has no `--redefine-syms`, and Apple clang rejects
`__attribute__((alias))` and ships no GNU objcopy) tools/pc/macho.py rewrites the merged object's symbol table and string table directly,
keeping every relocation's symbol index (so references and unwinding records follow the renamed symbols) and leaving local symbols alone.
No source change, no `-D` renaming or generated header is needed; the output is deterministic (the map is sorted, the string table is rebuilt
in symbol-table order). Exit 0; 1 an input problem (a name that already carries the prefix, a bad id, a collision, a failed tool); 2 a missing
file or tool, or an output path that is not allowed: `--out` must lie under the repository's `build/` (`--root`,
default the repository) with no symbolic link among its components, and an existing destination must be a plain file with one hard link
(`cd_check.under_build`'s rules); checked before any directory is created or any tool runs, so a rejected path creates nothing and leaves
the destination as it was.
"""
import argparse
import io
import os
import re
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT))

import cd_check  # noqa: E402
import macho  # noqa: E402
import pc_metadata  # noqa: E402

ID_RE = re.compile(r"^(?:st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)$")
SEP = "__"


class LinkError(Exception):
    """An input problem (exit status 1)."""


class SetupError(Exception):
    """A missing file or tool (exit status 2)."""


def prefixed(oid, name):
    return f"{oid}{SEP}{name}"


def macho_symbols(data, label="<object>"):
    """(defined, undefined) C-level global names of a Mach-O relocatable object: a common symbol (N_UNDF with a non-zero value) is
    defined, N_ABS and local symbols are not names; one leading underscore is the Mach-O C prefix."""
    try:
        m = macho.parse(data, label)
    except macho.MachOError as e:
        raise LinkError(f"{label}: {e}") from None
    defs, undefs = set(), set()
    for s in m.symbols:
        if not s.name or (s.ntype & macho.N_STAB) or not (s.ntype & macho.N_EXT):
            continue
        typ = s.ntype & macho.N_TYPE
        name = macho.c_name(s.name)
        if not name:
            continue
        if typ == macho.N_SECT:
            if 1 <= s.nsect <= len(m.sections):
                defs.add(name)
        elif typ == macho.N_UNDF:
            if s.nvalue != 0:
                defs.add(name)
            else:
                undefs.add(name)
    return defs, undefs - defs


def object_symbols(data, label="<object>"):
    """(defined, undefined) global names of an ELF or Mach-O relocatable object: a common symbol is defined, a section or file symbol is
    not a name."""
    if macho.is_macho(data):
        return macho_symbols(data, label)
    try:
        elf = ELFFile(io.BytesIO(data))
    except ELFError as e:
        raise LinkError(f"{label}: not an ELF object: {e}") from None
    tab = elf.get_section_by_name(".symtab")
    if tab is None:
        raise LinkError(f"{label}: no symbol table")
    defs, undefs = set(), set()
    for s in tab.iter_symbols():
        if not s.name or s["st_info"]["type"] in ("STT_SECTION", "STT_FILE"):
            continue
        if s["st_info"]["bind"] not in ("STB_GLOBAL", "STB_WEAK"):
            continue
        shndx = s["st_shndx"]
        if shndx == "SHN_UNDEF":
            undefs.add(s.name)
        elif shndx != "SHN_ABS":
            defs.add(s.name)
    return defs, undefs - defs


def prefix_map(oid, defs, undefs, own_functions):
    """{old name: new name} for overlay `oid`: every defined global, and every undefined reference to a function of the overlay's own ELF
    (`own_functions`, names). A name that already carries the prefix is an error (the result would not say which it was), and so is a
    prefixed name that would collide with any existing global name."""
    if not ID_RE.match(oid):
        raise LinkError(f"{oid}: not an overlay id")
    all_names = set(defs) | set(undefs)
    for name in sorted(all_names):
        if name.startswith(oid + SEP):
            raise LinkError(f"{name}: already carries the prefix {oid}{SEP} (collision)")
    out = {}
    for name in sorted(set(defs) | (set(undefs) & set(own_functions))):
        new = prefixed(oid, name)
        if new in all_names:
            raise LinkError(f"{new}: prefixing {name} would be a collision with an existing symbol")
        out[name] = new
    return out


def render_map(m):
    return "".join(f"{old} {new}\n" for old, new in sorted(m.items()))


def own_functions(elf_path):
    """Names of the function symbols of an overlay ELF (redux_fncov's rule: a `.NON_MATCHING` twin or a local label is not one)."""
    import redux_fncov
    try:
        return {n for n, _a, _s in redux_fncov.elf_functions(elf_path)}
    except (OSError, ELFError) as e:
        raise SetupError(f"{elf_path}: {e}") from None


def own_functions_metadata(meta, oid):
    """Names of the function symbols of overlay `oid` from a validated PS1 metadata snapshot (the same set as
    `own_functions` reads from the matching-build overlay ELF)."""
    if not meta.has_overlay(oid):
        raise SetupError(f"PS1 metadata has no overlay {oid}")
    return set(meta.functions(oid))


def run(cmd, what):
    try:
        r = subprocess.run(cmd, capture_output=True, text=True)
    except FileNotFoundError:
        raise SetupError(f"{cmd[0]} not found ({what})") from None
    if r.returncode:
        raise LinkError(f"{' '.join(cmd[:2])}: {r.stderr.strip()[:300]}")


def checked_output(out, root=None):
    """`out` as a path that may be written: under root/build with no symbolic link among its components (cd_check.under_build), and, if
    it exists, a plain file with one hard link (a directory, a link or a second name would let the replacement reach something else).
    Nothing is created or touched."""
    try:
        p = cd_check.under_build(out, root)
    except cd_check.SetupError as e:
        raise SetupError(f"--out {e}") from None
    try:
        st = os.lstat(p)
    except FileNotFoundError:
        return p
    except OSError as e:
        raise SetupError(f"--out {out}: {e.strerror or e}") from e
    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
        raise SetupError(f"--out {out}: exists and is not a plain file with a single hard link; not replacing it")
    return p


def link(oid, elf, out, objects, root=None, metadata=None):
    """Writes `out`. Returns (defined, renamed undefined) counts. With `metadata` (a validated `pc_metadata.Ps1Metadata`)
    the overlay's own function names come from the snapshot and `elf` may be None; otherwise `elf` is the matching-build
    overlay ELF as before."""
    out = checked_output(out, root)
    check_inputs = [*objects] if metadata is not None else [elf, *objects]
    for p in check_inputs:
        if not Path(p).is_file():
            raise SetupError(f"{p}: not found")
    if not objects:
        raise LinkError(f"{oid}: no objects")
    own = own_functions_metadata(metadata, oid) if metadata is not None else own_functions(elf)
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent, prefix=f".{oid}.") as td:
        merged = Path(td) / "merged.o"
        run(["ld", "-r", "-o", str(merged), *map(str, objects)], "binutils")
        merged_data = merged.read_bytes()
        defs, undefs = object_symbols(merged_data, str(merged))
        m = prefix_map(oid, defs, undefs, own)
        tmp_out = Path(td) / "out.o"
        if macho.is_macho(merged_data):
            # Darwin: rename the merged Mach-O symbol table in place (relocations reference symbol indices, not names)
            try:
                mo = macho.parse(merged_data, str(merged))
                raw_map = {}
                for s in mo.symbols:
                    cname = macho.c_name(s.name)
                    if cname in m:
                        raw_map[s.name] = ("_" + m[cname]) if s.name.startswith("_") else m[cname]
                tmp_out.write_bytes(macho.rewrite_symbols(merged_data, raw_map, str(merged)))
            except macho.MachOError as e:
                raise LinkError(f"{merged}: {e}") from None
        else:
            mapfile = Path(td) / "syms.map"
            mapfile.write_text(render_map(m))
            run(["objcopy", f"--redefine-syms={mapfile}", str(merged), str(tmp_out)], "binutils")
        tmp_out.replace(out)
    return len(defs), len(m) - len(defs)


def main(argv=None):
    ap = argparse.ArgumentParser(description="ld -r an overlay's PC objects and prefix its symbols with the overlay id.")
    ap.add_argument("--id", required=True, help="the overlay id (st01, shl_02, support)")
    source = ap.add_mutually_exclusive_group(required=True)
    source.add_argument("--elf", help="the matching build's overlay ELF (build/us/ovl/<id>.elf): its function names")
    source.add_argument("--metadata", metavar="FILE",
                        help="a PS1 metadata snapshot (tools/pc/pc_metadata.py): the overlay's function names without its ELF")
    ap.add_argument("--out", required=True, help="the object to write (build/pc/ovl/<id>.o)")
    ap.add_argument("--root", default=None, help="the repository root whose build/ the output must lie under (default: this repository)")
    ap.add_argument("objects", nargs="+", help="the overlay's PC objects")
    args = ap.parse_args(argv)
    try:
        meta = None
        if args.metadata is not None:
            mpath = Path(args.metadata)
            if not mpath.is_file():
                raise SetupError(f"{args.metadata}: not found")
            try:
                meta = pc_metadata.load(mpath)
            except pc_metadata.MetadataError as e:
                raise SetupError(str(e)) from None
        d, u = link(args.id, args.elf, args.out, args.objects, Path(args.root).resolve() if args.root else None, metadata=meta)
    except LinkError as e:
        print(f"ovl_link: {args.id}: {e}", file=sys.stderr)
        return 1
    except SetupError as e:
        print(f"ovl_link: {args.id}: {e}", file=sys.stderr)
        return 2
    print(f"ovl_link: {args.id}: {d} definitions and {u} references to the overlay's own functions prefixed", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
