#!/usr/bin/env python3
"""Link overlays against the resident EXE's own symbols (docs/PLAN.md section 2.2, "Linking").

The overlays call into and read from ROCK_NEO.EXE. They must take those addresses from the rebuilt
main ELF, not from numbers written into their own link, so that moving something in main moves
what the overlays reference. The direct way, `ld --just-symbols=build/us/main.elf`, does not work
here: GNU ld 2.42 rejects every MIPS `jal` to a symbol taken from a just-symbols file
("relocation truncated to fit: R_MIPS_26"), even when the target is 0x100 bytes from the caller,
while `%hi/%lo` and `.word` references resolve. The same values as a linker script do work, so:

  ovl_symbols.py export --elf main.elf [--aliases config/link_aliases.us.txt] -o main.symbols.ld
      one `name = 0xADDRESS;` per symbol main.elf defines: the `--just-symbols` file as a script; with
      `--aliases`, also one line per second link name (below), at its target's address in main.elf
  ovl_symbols.py aliases --aliases config/link_aliases.us.txt -o main.aliases.ld
      the second link names as main's own link script: one `ALIAS = TARGET;` per line, so main.elf
      defines each alias at its target (m7-funcretry1)
  ovl_symbols.py filter --elf main.elf [--baseline SYMS.txt...] -o OUT.ld IN.txt...
      splat's undefined-symbol scripts for one overlay minus every name main.elf defines (those
      would shadow main's symbol); what stays are addresses main never labels (data and bss the
      EXE does not name, other overlays' windows, hardware), which remain absolute

Resident symbols may move: `filter` matches them to main.elf by name only and drops them, and
`main.symbols.ld` (from the same ELF) supplies the current address. The address in the overlay's
splat script is the *original* layout's, so it is never compared with the rebuilt ELF. The
consistency check is against that original layout instead: a resident-owned name that splat gave a
different address than the original layout has (the `--baseline` symbol files' own assignments, or
the address an auto name `func_80031A00` spells) is a conflict, and `filter` exits 1.

Second link names (`--aliases FILE`, m7-sceneal1): `config/link_aliases.<ver>.txt` lists lines `ALIAS = TARGET;` (comments
`#` to the end of the line, blanks). Each gives the overlays a second name for a datum main.elf defines under TARGET, at
TARGET's address in that ELF, so the alias follows TARGET when main moves (a shifted tree) and no address is written down
twice. It exists for overlay C that wants a typed declaration (`extern SceneRec Scene_work;`, include/scene.h) while other
bodies of the same unit keep the old name's type (`extern u8 D_800C4C48[];`). Main links the same names (`aliases`, the
script `ALIAS = TARGET;` that follows TARGET wherever main's link puts it; m7-funcretry1), so main's C may use the typed name
too, while main's other units keep TARGET; the logo links without them. The PC build reads the same file
(tools/pc/gen_syms.py: the alias gets TARGET's ps1ram slot). Refused (exit 1, naming the line): a malformed line, an alias
or a target that is not a C identifier, an alias listed twice, an alias main.elf defines at another address than its
target (main's label was renamed: drop the alias), and a target main.elf does not define.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ASSIGN_RE = re.compile(r"^\s*(?P<name>[A-Za-z_.$][\w.$]*)\s*=\s*(?P<addr>0[xX][0-9A-Fa-f]+)\s*;")
IDENT_RE = re.compile(r"^[A-Za-z_]\w*$")
# splat's auto names spell their original address: func_80031A00, D_800B51B0, jtbl_80010000
AUTO_NAME_RE = re.compile(r"^(?:func|D|jtbl|jpt|L)_(?P<addr>[0-9A-Fa-f]{8})$")
NM = "mipsel-linux-gnu-nm"


def defined_symbols(elf):
    """{name: address} of the plain-identifier symbols the ELF defines (functions, data, absolutes).

    Skips the `.NON_MATCHING` aliases and section symbols: they are not link targets.
    """
    out = subprocess.run([NM, "--defined-only", str(elf)], check=True, capture_output=True, text=True).stdout
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and IDENT_RE.match(parts[2]):
            syms[parts[2]] = int(parts[0], 16)
    return syms


def export_script(defined):
    """Linker script text assigning every symbol, sorted by address then name."""
    return "".join(f"{name} = 0x{addr:08X};\n" for name, addr in sorted(defined.items(), key=lambda kv: (kv[1], kv[0])))


ALIAS_RE = re.compile(r"^\s*(?P<alias>[A-Za-z_]\w*)\s*=\s*(?P<target>[A-Za-z_]\w*)\s*;\s*(?:#.*)?$")


def read_aliases(lines):
    """[(alias, target), ...] of an alias file's lines (see the module text), in file order. ValueError names a bad line."""
    out, seen = [], set()
    for no, line in enumerate(lines, 1):
        body = line.split("#", 1)[0].strip()
        if not body:
            continue
        m = ALIAS_RE.match(line)
        if not m:
            raise ValueError(f"line {no}: not `ALIAS = TARGET;`: {line.strip()!r}")
        if m["alias"] in seen:
            raise ValueError(f"line {no}: {m['alias']} is listed twice")
        if m["alias"] == m["target"]:
            raise ValueError(f"line {no}: {m['alias']} is its own target")
        seen.add(m["alias"])
        out.append((m["alias"], m["target"]))
    return out


def resolve_aliases(aliases, defined):
    """{alias: address} for [(alias, target)] against main.elf's `defined` names. An alias main.elf defines at its target's
    address is main's own link of the same line (`aliases`). ValueError for an alias main.elf defines at another address (its
    label was renamed?) or a target it does not define."""
    out = {}
    for alias, target in aliases:
        if target not in defined:
            raise ValueError(f"{alias} = {target}: main.elf does not define {target}")
        if alias in defined and defined[alias] != defined[target]:
            raise ValueError(f"{alias}: main.elf defines this name itself at 0x{defined[alias]:08X}, not at {target} "
                             f"(0x{defined[target]:08X}; its label was renamed?): drop the alias")
        out[alias] = defined[target]
    return out


def alias_script(aliases):
    """Main's own link script of [(alias, target)]: `ALIAS = TARGET;` per line, in file order (a symbolic assignment, so the
    alias follows its target when main's layout moves, a shifted tree too)."""
    return "".join(f"{alias} = {target};\n" for alias, target in aliases)


def parse_assignments(lines):
    """{name: address} of the `name = 0xADDR;` lines (splat symbol files and linker scripts alike)."""
    return {m["name"]: int(m["addr"], 16) for m in map(ASSIGN_RE.match, lines) if m}


def original_address(name, baseline):
    """Where the original layout puts `name`: the baseline's assignment, else the address an auto
    name spells, else None (nothing to compare against)."""
    if name in baseline:
        return baseline[name]
    m = AUTO_NAME_RE.match(name)
    return int(m["addr"], 16) if m else None


def filter_lines(lines, defined, baseline=None):
    """(kept lines, dropped names).

    A line assigning a name `defined` (the rebuilt main ELF) has is dropped: the link takes its current
    address from main.symbols.ld. That address is *not* compared with the line's, which is the original
    layout's. Raises ValueError when the line contradicts the original layout (`baseline`, or the
    address the name itself spells).
    """
    baseline = baseline or {}
    kept, dropped = [], []
    for line in lines:
        m = ASSIGN_RE.match(line)
        if m and m["name"] in defined:
            want = original_address(m["name"], baseline)
            if want is not None and want != int(m["addr"], 16):
                raise ValueError(f"{m['name']}: overlay assigns {m['addr']}, "
                                 f"the original layout has 0x{want:08X}")
            dropped.append(m["name"])
            continue
        kept.append(line)
    return kept, dropped


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("aliases")
    p.add_argument("--aliases", type=Path, required=True, help="second link names, `ALIAS = TARGET;` lines")
    p.add_argument("-o", "--output", type=Path, required=True)
    for name in ("export", "filter"):
        p = sub.add_parser(name)
        p.add_argument("--elf", type=Path, required=True, help="the resident EXE's linked ELF")
        p.add_argument("-o", "--output", type=Path, required=True)
        if name == "export":
            p.add_argument("--aliases", type=Path, help="second link names, `ALIAS = TARGET;` lines (config/link_aliases.<ver>.txt)")
        if name == "filter":
            p.add_argument("--baseline", action="append", default=[], type=Path,
                           help="symbol file(s) with the original layout's assignments (splat's symbols.<ver>.main.txt)")
            p.add_argument("inputs", nargs="+", type=Path)
    args = ap.parse_args(argv)
    if args.cmd == "aliases":
        try:
            text = alias_script(read_aliases(args.aliases.read_text().splitlines()))
        except ValueError as e:
            print(f"{args.aliases}: {e}", file=sys.stderr)
            return 1
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text)
        return 0
    defined = defined_symbols(args.elf)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if args.cmd == "export":
        if args.aliases:
            try:
                defined = defined | resolve_aliases(read_aliases(args.aliases.read_text().splitlines()), defined)
            except ValueError as e:
                print(f"{args.aliases}: {e}", file=sys.stderr)
                return 1
        args.output.write_text(export_script(defined))
        return 0
    baseline = {}
    for path in args.baseline:
        baseline |= parse_assignments(path.read_text().splitlines())
    kept = []
    for path in args.inputs:
        try:
            kept += filter_lines(path.read_text().splitlines(), defined, baseline)[0]
        except ValueError as e:
            print(f"{path}: {e}", file=sys.stderr)
            return 1
    args.output.write_text("\n".join(kept) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
