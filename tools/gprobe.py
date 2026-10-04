#!/usr/bin/env python3
"""The -G tripwire: does anything in main's C code depend on -G 32 versus 64? (docs/compiler.md, "-G for the main EXE")

Main is built at -G32, provisionally: 32 is the smallest value consistent with the binary and 64 is not ruled out.
The value is settled by the first function or object whose compiled result differs between the two. This tool
watches for it. Every C file of a unit that `config/compilers.yaml` marks `g_provisional` is compiled a second time
at `-G64` (cc1 and maspsx both, through the unit's own pipeline: `configure.cc_stages`; ninja builds these
objects into `build/<version>/gprobe/`, target `gprobe`) and compared against the normal object. A file with its own `-G` (`files:` under the unit: `game_80017618.c` at -G0)
is fixed, not provisional, and is not probed; the summary line names such files. A file with only its own `opt`
(`files:`) is still probed, with that `opt` in both compiles.

  function  each MATCHING function (not `INCLUDE_ASM`, not inside `NON_MATCHING`): its code bytes and its
            relocations (type, and the symbol each names, section symbols by section)
  symbol    each data symbol the file defines: the section it lands in (`.data`/`.sdata`/`.rodata`/`.sbss`/
            common) and its size. An initialized object of 33-64 bytes moves `.data` -> `.sdata` at -G64
            even if no code changes, so this counts as much as a code difference.
  section   each allocated data section (`.data .sdata .rodata .rdata .bss .sbss ...`, absent = 0 bytes): its
            size, its contents and its relocations (offset, type, target symbol; a section symbol by section).
            This catches what has no symbol of its own, e.g. a string literal that stays in `.rodata` at -G32
            but joins `.sdata` at -G64. A section finding is named `<unit>:<section>` (`main/game:.sdata`),
            which is what `g_probe_acknowledged` lists. While a named symbol's finding touches the section it
            is not repeated: the symbol line is the more specific one. Once that symbol is acknowledged the
            section's own finding stands (it may hide more than the symbol) and needs its own acknowledgement.

A difference means the true -G is below 64 (and the object involved bounds it): settle it in docs/compiler.md
and config/compilers.yaml. Until someone has, a difference FAILS `make check`; the person who settled it lists
it under the unit's `g_probe_acknowledged` in config/compilers.yaml (name + a one-line note) to silence that
finding (a function or symbol by its name, a section as `<unit>:<section>`). Output is one line per unacknowledged difference and nothing when all agree.

Usage: gprobe.py [--version us] [--summary]
       gprobe.py --source FILE [--unit main]      compile FILE at the unit's -G and at -G64 into a scratch
                                                  directory and compare (ad hoc, nothing in build/ is touched)
  --summary   also print one summary line when everything agrees (make check does)
Exit status: 0 all agree (or only acknowledged findings), 1 unacknowledged difference, 2 error.
"""
import argparse
import collections
import json
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402  (puts tools/ on the path)
import diff  # noqa: E402
import progress  # noqa: E402

PROBE_G = configure.PROBE_G
ACK_KEY = "g_probe_acknowledged"
DOC = 'docs/compiler.md "-G for the main EXE"'
CODE_SECTIONS = {".text"}
SHF_ALLOC, SHF_EXECINSTR = 0x2, 0x4
SHN_LORESERVE = 0xff00
ORDER = {"function": 0, "symbol": 1, "section": 2}

# `sections` are the data sections a finding touches: a "symbol" finding names the section it is in at each -G,
# a "section" finding its one section (see `split_findings`)
Finding = collections.namedtuple("Finding", "kind name detail sections", defaults=((),))

OK, DIFFERENT, ERROR = 0, 1, 2


class ProbeError(Exception):
    pass


# --- reading an object -------------------------------------------------------------------------

def section_label(elf, sym):
    shndx = sym["st_shndx"]
    if isinstance(shndx, int) and shndx < SHN_LORESERVE:
        return elf.get_section(shndx).name
    return {"SHN_COMMON": "COMMON", "SHN_ABS": "ABS", "SHN_UNDEF": None}.get(shndx, shndx)


def read_object(path, functions=()):
    """(functions, data symbols, data sections) of an object.

    functions: {name: (bytes, relocations)} for the named functions, a relocation being
    (offset in the function, type, symbol) with a section symbol given as its section name.
    data symbols: {name: (section, size)} of every defined symbol that is not a function, a section or a file
    (common symbols count, in section "COMMON").
    data sections: {name: (size, contents, relocations)} of every allocated, non-code section that is not empty;
    a relocation being (offset, type, symbol), a section symbol given as its section name."""
    table = diff.function_table(path)
    with open(path, "rb") as f:
        elf = ELFFile(f)
        symtab = elf.get_section_by_name(".symtab")
        text = elf.get_section_by_name(".text")
        rel = elf.get_section_by_name(".rel.text")
        symbols = list(symtab.iter_symbols()) if symtab is not None else []

        def reloc_target(r):
            sym = symbols[r["r_info_sym"]]
            return elf.get_section(sym["st_shndx"]).name if sym["st_info"]["type"] == "STT_SECTION" else sym.name

        def relocs_in(start, size):
            out = []
            for r in (rel.iter_relocations() if rel is not None else ()):
                if start <= r["r_offset"] < start + size:
                    out.append((r["r_offset"] - start, r["r_info_type"], reloc_target(r)))
            return sorted(out)

        sections = {}
        for sec in elf.iter_sections():
            if sec["sh_type"] not in ("SHT_PROGBITS", "SHT_NOBITS") or not sec["sh_size"]:
                continue
            if not sec["sh_flags"] & SHF_ALLOC or sec["sh_flags"] & SHF_EXECINSTR:
                continue
            sections[sec.name] = [sec["sh_size"], b"" if sec["sh_type"] == "SHT_NOBITS" else sec.data(), []]
        for sec in elf.iter_sections():
            if sec["sh_type"] not in ("SHT_REL", "SHT_RELA"):
                continue
            target = elf.get_section(sec["sh_info"]).name
            if target in sections:
                sections[target][2] = sorted((r["r_offset"], r["r_info_type"], reloc_target(r))
                                             for r in sec.iter_relocations())
        sections = {name: (size, data, tuple(relocs)) for name, (size, data, relocs) in sections.items()}

        funcs = {}
        for name in functions:
            if name in table:
                start, size = table[name]
                funcs[name] = (text.data()[start:start + size], relocs_in(start, size))
        data = {}
        for sym in symbols:
            kind = sym["st_info"]["type"]
            if not sym.name or kind in ("STT_FUNC", "STT_SECTION", "STT_FILE"):
                continue
            label = section_label(elf, sym)
            if label is None or label in CODE_SECTIONS:
                continue
            # a common symbol's st_size is its size; an ordinary one's too
            data[sym.name] = (label, sym["st_size"])
        return funcs, data, sections


# --- comparing ---------------------------------------------------------------------------------

def compare(a, b, functions, label_a, label_b, unit=""):
    """Findings between two objects, `a` at `label_a` and `b` at `label_b`; `functions` are the names to compare
    (the MATCHING ones), `unit` names the file for section findings (`<unit>:<section>`). Most specific first
    (functions, then symbols, then sections), each by name; empty when they agree."""
    fa, da, sa = read_object(a, functions)
    fb, db, sb = read_object(b, functions)
    found = []
    for name in functions:
        if name not in fa or name not in fb:
            where = label_a if name not in fa else label_b
            found.append(Finding("function", name, f"not defined at {where}"))
            continue
        (code_a, rel_a), (code_b, rel_b) = fa[name], fb[name]
        why = []
        if len(code_a) != len(code_b):
            why.append(f"size {len(code_a)} vs {len(code_b)} bytes")
        elif code_a != code_b:
            words = sum(code_a[i:i + 4] != code_b[i:i + 4] for i in range(0, len(code_a), 4))
            why.append(f"code differs ({words} of {len(code_a) // 4} words)")
        if rel_a != rel_b:
            only_a, only_b = [r for r in rel_a if r not in rel_b], [r for r in rel_b if r not in rel_a]
            first = (only_a or only_b)[0]
            why.append(f"relocations differ ({len(only_a) + len(only_b)} entries, first at +0x{first[0]:x})")
        if why:
            found.append(Finding("function", name, f"{'; '.join(why)} between {label_a} and {label_b}"))
    for name in sorted(set(da) | set(db)):
        if name not in da or name not in db:
            where = label_a if name not in da else label_b
            found.append(Finding("symbol", name, f"not defined at {where}", (da.get(name) or db[name])[:1]))
        elif da[name] != db[name]:
            (sec_a, size_a), (sec_b, size_b) = da[name], db[name]
            detail = f"{sec_a} at {label_a}, {sec_b} at {label_b}" if sec_a != sec_b else \
                f"size {size_a} at {label_a}, {size_b} at {label_b}"
            found.append(Finding("symbol", name, detail + (f" ({size_a} bytes)" if size_a else ""),
                                 tuple({sec_a, sec_b})))
    for sec in sorted(set(sa) | set(sb)):
        size_a, data_a, rel_a = sa.get(sec, (0, b"", ()))
        size_b, data_b, rel_b = sb.get(sec, (0, b"", ()))
        why = []
        if size_a != size_b:
            why.append(f"size {size_a} at {label_a}, {size_b} at {label_b}")
        elif data_a != data_b:
            why.append(f"contents differ between {label_a} and {label_b}")
        if rel_a != rel_b:
            why.append(f"relocations differ ({len(set(rel_a) ^ set(rel_b))} entries)")
        if why:
            found.append(Finding("section", f"{unit}:{sec}" if unit else sec, "; ".join(why), (sec,)))
    return sorted(found, key=lambda f: (ORDER[f.kind], f.name))


def acknowledgements(comp):
    """{name: note} from the unit's `g_probe_acknowledged`: [{name: ..., note: ...}, ...]."""
    acked = {}
    for entry in comp.get(ACK_KEY) or []:
        if not isinstance(entry, dict) or not entry.get("name") or not str(entry.get("note", "")).strip():
            raise ProbeError(f"config/compilers.yaml {ACK_KEY}: every entry needs a `name` and a one-line `note`, "
                             f"got {entry!r}")
        acked[str(entry["name"])] = str(entry["note"]).strip()
    return acked


def split_findings(findings, acked):
    """(unacknowledged, acknowledged) of `findings`. A section finding is left out of the unacknowledged ones while
    an unacknowledged symbol finding touches that section: one cause, one line (the section shows up once the
    symbol is acknowledged, since it may hide something else)."""
    loud = [f for f in findings if f.name not in acked]
    covered = {s for f in loud if f.kind == "symbol" for s in f.sections}
    loud = [f for f in loud if not (f.kind == "section" and f.sections[0] in covered)]
    return loud, [f for f in findings if f.name in acked]


# --- compiling ---------------------------------------------------------------------------------

def compile_c(root, source, comp, g, out, extra=()):
    """`source` (relative to `root`, or absolute) through the unit's pipeline at -G`g`, object at `out`: the same
    stages as the build (`configure.cc_stages`; what ninja runs adds only depfiles). `extra`: more preprocessor
    flags (`configure.cpp_flags`), e.g. `-DNON_MATCHING`."""
    cpp, cc1, maspsx, assembler = configure.cc_stages(comp, g, extra)
    stages = [[*cpp, str(source)], cc1, maspsx, [*assembler, "-o", str(out)]]
    pipeline = " | ".join(shlex.join(s) for s in stages)
    r = subprocess.run(["bash", "-o", "pipefail", "-c", pipeline], cwd=root, capture_output=True, text=True)
    if r.returncode:
        raise ProbeError(f"compiling {source} at -G{g} failed:\n{(r.stderr or r.stdout).strip()}")


def matching_functions(root, source, comp):
    """The MATCHING functions of a C file (tools/progress.py's tiers, under the unit's own cpp flags). `comp` is the
    file's (`configure.unit_compiler` with its source)."""
    tiers = progress.classify_source(source, configure.cpp_flags(comp, comp["g"]), root)
    return [n for n, t in tiers.items() if t == "matching"]


# --- units ---------------------------------------------------------------------------------------

def probe_units(root, version, fixed=None):
    """[(objdiff unit name, comp, source, built object, probe object)] of every C file whose own settings are
    `g_provisional` (`configure.unit_compiler` with the file: a unit's per-file -G override makes it fixed). The
    objdiff names of the files of a provisional unit that are skipped for that reason are appended to `fixed`."""
    path = Path(root) / "objdiff.json"
    if not path.is_file():
        raise ProbeError(f"{path} not found: run `make`")
    links = configure.load_units(version)
    compilers = configure.load_yaml("config/compilers.yaml")
    out = []
    for u in json.loads(path.read_text())["units"]:
        link = u["name"].split("/")[0]
        if link not in links:
            raise ProbeError(f"{u['name']}: no link unit '{link}' in config/units.{version}.yaml")
        source = u["metadata"]["source_path"]
        comp = configure.unit_compiler(compilers, links[link]["compiler"], source, version)
        if comp.get("g_provisional"):
            out.append((u["name"], comp, source, u["base_path"], configure.probe_path(u["base_path"], version)))
        elif fixed is not None and configure.unit_compiler(compilers, links[link]["compiler"], version=version).get("g_provisional"):
            fixed.append(Path(source).stem)
    return out


def run(root, version, summary=False, out=sys.stdout):
    fixed = []
    units = probe_units(root, version, fixed)
    bad, acked_n, checked, g = [], 0, 0, None
    for name, comp, source, built, probe in units:
        for p in (built, probe):
            if not (Path(root) / p).is_file():
                raise ProbeError(f"{p} is missing: run `ninja gprobe` (make check does)")
        if diff.ninja_dirty(root, probe) or diff.ninja_dirty(root, built):
            raise ProbeError(f"{probe} or {built} is out of date: run `ninja gprobe` (make check does)")
        funcs = matching_functions(root, source, comp)
        findings = compare(Path(root) / built, Path(root) / probe, funcs, f"-G{comp['g']}", f"-G{PROBE_G}", name)
        loud, quiet = split_findings(findings, acknowledgements(comp))
        bad += [(name, f.kind, f.name, f.detail) for f in loud]
        acked_n += len(quiet)
        checked += len(funcs)
        g = comp["g"]
    return report(bad, acked_n, checked, len(units), g, summary, out, fixed)


def report(bad, acked_n, checked, units, g, summary, out, fixed=()):
    for unit, kind, name, detail in bad:
        where = "" if kind == "section" else f" ({unit})"  # a section's name already carries the unit
        print(f"gprobe: {kind} {name}{where}: {detail}; see {DOC}", file=out)
    if bad:
        print(f"gprobe: {len(bad)} difference(s) between -G{g} and -G{PROBE_G}: "
              f"the true -G is below {PROBE_G}. Settle it in docs/compiler.md, then acknowledge the finding in "
              f"config/compilers.yaml ({ACK_KEY})", file=out)
        return DIFFERENT
    if summary:
        print(f"make check: -G tripwire: {checked} main C function(s) in {units} unit(s) compile the same at "
              f"-G{g} and -G{PROBE_G}"
              + (f" ({acked_n} acknowledged difference(s))" if acked_n else "")
              + (f"; {len(fixed)} file(s) with their own -G not probed: {', '.join(fixed)}" if fixed else ""), file=out)
    return OK


def run_source(root, source, link, out=sys.stdout):
    """Ad hoc: `source` compiled at the link unit's -G and at -G64 into a scratch directory, compared."""
    units = configure.load_units("us")
    if link not in units:
        raise ProbeError(f"no link unit {link!r} (have {', '.join(u for u in units if not units[u].get('overlay'))})")
    source = Path(source).resolve()
    comp = configure.unit_compiler(configure.load_yaml("config/compilers.yaml"), units[link]["compiler"], source)
    with tempfile.TemporaryDirectory(prefix="gprobe-") as tmp:
        objs = []
        for g in (comp["g"], PROBE_G):
            objs.append(Path(tmp) / f"g{g}.o")
            compile_c(root, source, comp, g, objs[-1])
        funcs = matching_functions(root, source, comp)
        findings = compare(objs[0], objs[1], funcs, f"-G{comp['g']}", f"-G{PROBE_G}", source.name)
    findings, _ = split_findings(findings, {})
    for f in findings:
        where = "" if f.kind == "section" else f" ({source.name})"
        print(f"gprobe: {f.kind} {f.name}{where}: {f.detail}; see {DOC}", file=out)
    if not findings:
        print(f"gprobe: {source.name}: {len(funcs)} function(s) and its data symbols and sections agree at "
              f"-G{comp['g']} and -G{PROBE_G}", file=out)
    return DIFFERENT if findings else OK


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="Compare main's C objects at -G32 and -G64 (the -G tripwire).")
    ap.add_argument("--version", default="us")
    ap.add_argument("--summary", action="store_true", help="print one summary line when everything agrees")
    ap.add_argument("--source", help="compile this one C file at both -G values in a scratch directory and compare")
    ap.add_argument("--unit", default="main", help="link unit whose compiler settings --source uses")
    args = ap.parse_args(argv)
    try:
        if args.source:
            return run_source(root, args.source, args.unit)
        return run(root, args.version, args.summary)
    except (ProbeError, progress.ScanError, diff.DiffError) as e:
        print(f"gprobe: error: {e}", file=sys.stderr)
        return ERROR


if __name__ == "__main__":
    sys.exit(main())
