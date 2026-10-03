#!/usr/bin/env python3
"""The closure of the PC game binary: which symbols `build/pc/libgame.a` needs that no C object defines, a stub for each, and
the R4 table (docs/pc-port.md, "Closure" and "R4 table"; M7 study task 8, `.team/m7-design-r1-report.md` D.4, E, G.1).

    .venv/bin/python tools/pc/closure.py [--build-dir build/pc] [--elf build/us/main.elf] [--out build/pc/closure]
                                         [--entry main_TEXT_START] [--root NAME ...]
    .venv/bin/python tools/pc/closure.py --report [--closure FILE] [--fncov build/pc/fncov/default.json] [--log FILE] [--names]

Most of main is still asm (`INCLUDE_ASM` is empty under VERSION_PC), so `libgame.a` has hundreds of undefined symbols. The tool reads
  * `libgame.a` (each member's sections, symbols and relocations; the archive is parsed directly, members can share a name),
    `libpcrt.a` (the names it defines: the runtime and the HLE) and `build/us/main.elf` (function symbols with address and size;
    `gen_syms`'s data symbols, which `syms.ld` places in ps1ram);
  * `objdiff.json` and the C sources through `redux_fncov.source_tiers` / `tools/progress.py` (which function symbols of main are game
    functions, and their tier asm / functional / matching) and `redux_fncov.hle_names` (the one HLE rule: a non-static function
    defined at file scope in `src/pc/psyq/*.c`);
  * the host libc's exported names (libc.so.6, libm.so.6: what a `memcpy` or `__stack_chk_fail` reference resolves to).
It walks the relocation graph of `libgame.a` at section level (each function and datum has its own section, `-ffunction-sections
-fdata-sections`, and the link runs `--gc-sections`) from the roots: every C game function of main (the R4 table makes them all
reachable), the entry (`main_TEXT_START`, the alias of `func_80011C90`) and any `--root`. Each undefined symbol of a reached section
is classified:
  runtime    defined by `libpcrt.a` (the runtime, the HLE)
  data       a main data symbol: `syms.ld` places it in ps1ram
  asm        a game function of main that is not C yet: a stub that stops the program (`pc_missing_func`)
  libc       a host libc/libm symbol (a Psy-Q library function of the same name included; listed)
  toolchain  a sanitizer/compiler runtime symbol (`__asan_*`, `__ubsan_*`, ...)
  lib-nohle  a Psy-Q library function of main with no HLE: a stub that always aborts (`pc_missing_lib`); this REPLACES the study's
             "error" rule, because the R4 table makes every game function reachable and a hard error would hold the link until
             the whole game's library calls have an HLE (docs/pc-port.md, "Closure"). It is listed apart. A library function whose
             name the host libm exports with another signature (`ccos`) is called by a native name (`psyq_ccos`, NATIVE_ALIASES): the
             stub carries that name and the function's address; a reference to the original name is an error.
Anything else is an error, listed, exit 1 and nothing written: a data symbol that is not main's, an overlay symbol (an address in an
overlay window, or a name only an overlay member of `libgame.a` defines: the overlays must not enter the main link, their name
clashes are task 14's), an unknown name, a symbol both libgame and libpcrt define, a function whose source tier says C and which
`libgame.a` does not define (or the reverse).

Outputs under `--out` (default `build/pc/closure/`), each rewritten only when its content changes (ninja `restat`): `stubs.c`,
`r4_main.c` and `closure.json` (counts, every game function with its tier and kind, the stubs, the library classification;
no timestamps). `libgame.a` members are matched to source files by the archive order (`configure_pc.pc_sources`) to tell main from
overlay members.

`--report` prints, per rung of the function-coverage JSON (`tools/pc/redux_fncov.py --json`; its tier fields are old, its names are
not): the main game functions entered, how many are C now (any tier) and how many are stubs, the stubs by size (the decomp lane's
work list) and the library functions the rung enters without an HLE (the HLE lane's); with `--log FILE` (pc_game's output) the line
`the last run stopped at ...`. A pure function of closure.json, the JSON and the log.

Exit 0; 1 an error in the closure (or, with --report, a missing/malformed input is 2); 2 setup error (no build, no input).
"""
import argparse
import collections
import io
import json
import re
import subprocess
import sys
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
sys.path.insert(0, str(ROOT))
import configure_pc  # noqa: E402
import gen_syms  # noqa: E402
import redux_fncov  # noqa: E402

SCHEMA = 1
OVERLAY_WINDOW_FIRST = 0x800D8800        # include/memmap.h PS1_OVL_WINDOW_FIRST
RAM_END = 0x80200000
TOOLCHAIN_PREFIXES = ("__asan_", "__ubsan_", "__sanitizer_", "__lsan_", "__tsan_", "__msan_", "__gcov_", "__sancov_", "__stack_chk")
ADDR_NAME = re.compile(r"^(?:func|D|jtbl)_([0-9A-F]{8})(?:$|_)")
# A Psy-Q library function whose original name the host libc/libm also exports with another signature (ccos: the integer cosine of
# libgte against libm's complex cosine). Under VERSION_PC the game calls the native name (include/psyq/libgte.h maps it), so the
# call can never resolve to the host function; the closure knows the native name as the library function's alias: it takes that
# function's PS1 identity (address, size), is never a libc name, and its stub (or HLE: a definition of the native name in libpcrt.a)
# carries the native name.
NATIVE_ALIASES = {"psyq_ccos": "ccos"}
STOP_RE = re.compile(r"^(pc_missing_(?:func|lib): .*|ps1: .*)$", re.M)


class SetupError(Exception):
    """A missing or unusable input (exit status 2)."""


# --- the archive and the objects ----------------------------------------------------------------------------------------------

def read_archive(data):
    """[(member name, bytes)] of a GNU/System V `ar` archive (`ar rcs`), in archive order. Names may repeat (every overlay's object
    is `text.o`); the symbol table (`/`, `/SYM64/`) is skipped and the long-name table (`//`) is used."""
    if data[:8] != b"!<arch>\n":
        raise SetupError("not an ar archive")
    out, long_names, pos = [], b"", 8
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        if hdr[58:60] != b"`\n":
            raise SetupError(f"bad ar member header at offset {pos}")
        name = hdr[0:16].decode("ascii", "replace").strip()
        try:
            size = int(hdr[48:58].decode("ascii").strip())
        except ValueError:
            raise SetupError(f"bad ar member size at offset {pos}") from None
        body = data[pos + 60:pos + 60 + size]
        pos += 60 + size + (size & 1)
        if name == "//":
            long_names = body
        elif name in ("/", "/SYM64/"):
            continue
        else:
            if name.startswith("/") and name[1:].isdigit():
                start = int(name[1:])
                end = long_names.index(b"\n", start)
                name = long_names[start:end].decode("ascii").rstrip("/")
            else:
                name = name.rstrip("/")
            out.append((name, body))
    return out


class Obj:
    """What the walk needs of one ELF relocatable object: `defs` {global name: section index, or None for a common symbol}, `undefs`
    (names), `sections` {index: name} and `relocs` {section index: [(target section index, None) | (None, symbol name)]}."""

    def __init__(self, name, defs, undefs, sections, relocs):
        self.name, self.defs, self.undefs, self.sections, self.relocs = name, defs, undefs, sections, relocs


def parse_object(name, data, with_relocs=True):
    try:
        elf = ELFFile(io.BytesIO(data))
        symtab = elf.get_section_by_name(".symtab")
        if symtab is None:
            raise SetupError(f"{name}: no symbol table")
        defs, undefs = {}, set()
        for s in symtab.iter_symbols():
            if not s.name or s["st_info"]["type"] in ("STT_SECTION", "STT_FILE"):
                continue
            bind, shndx = s["st_info"]["bind"], s["st_shndx"]
            if bind not in ("STB_GLOBAL", "STB_WEAK"):
                continue
            if shndx == "SHN_UNDEF":
                undefs.add(s.name)
            elif shndx == "SHN_COMMON":
                defs[s.name] = None
            elif isinstance(shndx, int):
                defs[s.name] = shndx
        sections, relocs = {}, collections.defaultdict(list)
        if with_relocs:
            for i, sec in enumerate(elf.iter_sections()):
                sections[i] = sec.name
            for sec in elf.iter_sections():
                if not isinstance(sec, RelocationSection):
                    continue
                target = sec["sh_info"]
                for r in sec.iter_relocations():
                    idx = r["r_info_sym"]
                    if idx == 0:
                        continue
                    sym = symtab.get_symbol(idx)
                    shndx = sym["st_shndx"]
                    if sym["st_info"]["type"] == "STT_SECTION" or isinstance(shndx, int):
                        relocs[target].append((shndx, None))          # a section symbol or a symbol defined in this object
                    elif shndx == "SHN_ABS":
                        continue
                    elif sym.name:
                        relocs[target].append((None, sym.name))      # undefined or common: resolved by name
        return Obj(name, defs, undefs, sections, dict(relocs))
    except ELFError as e:
        raise SetupError(f"{name}: not an ELF object: {e}") from None


def object_defs(data):
    """The global names an ELF object defines (a section symbol is not one)."""
    return set(parse_object("<archive member>", data, with_relocs=False).defs)


# --- the host libc ----------------------------------------------------------------------------------------------------------

def host_libc_names():
    """The names the host's libc.so.6 and libm.so.6 export (a function or an object, an ifunc too): what a game object's reference to
    `memcpy` or `__stack_chk_fail` resolves to at the PC link."""
    names = set()
    for lib in ("libc.so.6", "libm.so.6"):
        path = None
        try:
            p = subprocess.run(["gcc", "-print-file-name=" + lib], capture_output=True, text=True, check=True).stdout.strip()
            if p and Path(p).is_file():
                path = Path(p)
        except (OSError, subprocess.CalledProcessError):
            pass
        if path is None:
            for d in ("/lib/x86_64-linux-gnu", "/usr/lib/x86_64-linux-gnu", "/lib64", "/usr/lib64"):
                if (Path(d) / lib).is_file():
                    path = Path(d) / lib
                    break
        if path is None:
            raise SetupError(f"host {lib} not found (the closure classifies libc references with it)")
        with open(path, "rb") as f:
            dyn = ELFFile(f).get_section_by_name(".dynsym")
            for s in dyn.iter_symbols():
                if s["st_shndx"] != "SHN_UNDEF" and s["st_info"]["type"] in ("STT_FUNC", "STT_OBJECT", "STT_GNU_IFUNC", "STT_LOOS", "STT_NOTYPE"):    # an ifunc (memset) is STT_LOOS (10)
                    names.add(s.name)
    return names


# --- the analysis -----------------------------------------------------------------------------------------------------------

Game = collections.namedtuple("Game", "name addr size tier")     # a game function of main: tier asm | functional | matching


def main_symbols(elf_path):
    """({function name: (addr, size)} of the ELF's function symbols (as `redux_fncov.elf_functions`), {symbol name: address} of every
    symbol (the marker `main_TEXT_START` is a NOTYPE alias of `func_80011C90`))."""
    funcs = {n: (a, s) for n, a, s in redux_fncov.elf_functions(elf_path)}
    addrs = {}
    for name, value, _bind, _typ, _shndx in gen_syms.symbols(gen_syms.open_elf(elf_path)):
        if name:
            addrs.setdefault(name, value)
    return funcs, addrs


class Closure:
    """The result of `analyse`: everything the three outputs are rendered from. Plain data; no timestamps."""

    def __init__(self):
        self.errors = []
        self.game = {}              # name -> Game
        self.kind = {}              # game function name -> "c" | "stub"
        self.entry = {}
        self.library = {"hle": [], "libc": [], "nohle": []}      # names of main's library functions, by class
        self.externals = collections.defaultdict(list)           # class -> sorted names (the classes of the module docstring)
        self.referenced = set()     # stub names an undefined reference of a reached section names
        self.stubs_asm = []         # Game (sorted by address); the index is the position
        self.stubs_lib = []         # (name, addr, size) sorted by name
        self.r4 = []                # (addr, name) game functions and HLE'd library functions, sorted by address
        self.r4_lib = []            # (addr, name) library functions without an HLE, sorted
        self.walk = {}


def analyse(members, rt_defs, funcs, addrs, tiers, hle, libc, data_names, extra_roots=(), entry="main_TEXT_START", aliases=NATIVE_ALIASES):
    """The closure. `members`: [(name, segment, Obj)] of libgame.a in archive order (`segment` "main" or an overlay id; the objects of
    other segments need `defs` only). `rt_defs`: names libpcrt.a defines. `funcs`: {main's function symbol: (addr, size)}; `addrs`:
    {every symbol: address}; `tiers`: {game function name: tier} (redux_fncov.source_tiers); `hle`: the HLE rule's names; `libc`: host
    names; `data_names`: gen_syms's data symbols; `aliases`: {native name: the library function it stands for} (NATIVE_ALIASES). Returns a Closure; its `errors` list is empty on success."""
    c = Closure()
    err = c.errors.append
    main_members = [(i, m) for i, m in enumerate(members) if m[1] == "main"]

    # the game functions of main and the library
    for name, (addr, size) in funcs.items():
        if name in tiers:
            c.game[name] = Game(name, addr, size, tiers[name])
    library = {n: v for n, v in funcs.items() if n not in c.game}
    alias_of = {lib: native for native, lib in aliases.items() if lib in library}      # library function -> its native name
    aliases = {native: lib for native, lib in aliases.items() if lib in library}

    # what libgame's main members define, and the overlay members' names (to be refused)
    main_defs, overlay_defs = {}, {}
    for i, (name, seg, obj) in enumerate(members):
        for sym, shndx in obj.defs.items():
            if seg == "main":
                if sym in main_defs:
                    err(f"{sym}: defined by two main members of libgame.a ({members[main_defs[sym][0]][0]} and {name})")
                main_defs[sym] = (i, shndx)
            else:
                overlay_defs.setdefault(sym, seg)
    for sym in sorted(set(main_defs) & rt_defs):
        err(f"{sym}: defined by both libgame.a and libpcrt.a")
    for sym in sorted(set(main_defs) & set(overlay_defs)):
        err(f"{sym}: defined by a main member and by overlay {overlay_defs[sym]} (an overlay object would clash in the main link)")

    # two game functions at one address: the R4 table is keyed by address, one of them would have no entry (and, if they have distinct
    # native definitions, no reverse mapping); there is no alias policy, so this is an error
    by_addr = {}
    for g in sorted(c.game.values(), key=lambda g: (g.addr, g.name)):
        if g.addr in by_addr:
            err(f"{g.name} and {by_addr[g.addr]} are both game functions at 0x{g.addr:08X}")
        else:
            by_addr[g.addr] = g.name

    # tier against the archive
    for name, g in sorted(c.game.items(), key=lambda kv: kv[1].addr):
        defined = name in main_defs
        if not defined and name in rt_defs:
            # the stub would be a strong definition next to the runtime's: which one the archive group resolves would depend on the
            # extraction order, or the link fails with a duplicate. The runtime does not override game functions anywhere today.
            err(f"{name}: a game function (asm in the source) that libpcrt.a defines: no stub is generated, and the runtime does not "
                f"override game functions (rename the runtime's function, or decompile it)")
        if g.tier == "asm" and defined:
            err(f"{name}: INCLUDE_ASM in the source but libgame.a defines it")
        elif g.tier != "asm" and not defined:
            err(f"{name}: C ({g.tier}) in the source but libgame.a does not define it (an #ifdef, or a static)")
        c.kind[name] = "c" if defined else "stub"

    # the entry: a marker symbol aliasing a game function
    if entry not in addrs:
        err(f"entry {entry}: not a symbol of main.elf")
    else:
        g = c.game.get(by_addr.get(addrs[entry]))
        if g is None:
            err(f"entry {entry} (0x{addrs[entry]:08X}) is not the address of a game function of main")
        else:
            c.entry = {"symbol": entry, "function": g.name, "addr": g.addr, "kind": c.kind[g.name], "tier": g.tier}

    # the walk
    roots = [n for n in c.game if c.kind[n] == "c"] + [r for r in extra_roots]
    if c.entry:
        roots.append(c.entry["function"])
    seen, stack = set(), []
    for r in sorted(set(roots)):
        if r not in main_defs:
            if r in c.game and c.kind[r] == "stub":
                continue
            err(f"root {r}: not defined by a main member of libgame.a")
            continue
        i, shndx = main_defs[r]
        if shndx is not None and (i, shndx) not in seen:
            seen.add((i, shndx))
            stack.append((i, shndx))
    external = collections.defaultdict(set)         # undefined name -> {(member name, section name)}
    while stack:
        i, shndx = stack.pop()
        mname, _seg, obj = members[i]
        for target, sym in obj.relocs.get(shndx, ()):
            if sym is None:
                nxt = (i, target)
            elif sym in main_defs:
                j, t = main_defs[sym]
                if t is None:
                    continue                       # a common symbol: defined, no section to keep
                nxt = (j, t)
            else:
                external[sym].add((mname, obj.sections.get(shndx, "?")))
                continue
            if nxt not in seen:
                seen.add(nxt)
                stack.append(nxt)
    c.walk = {"roots": len(set(roots)), "sections": len(seen), "members": len({i for i, _ in seen}),
              "main_members": len(main_members)}

    # classify
    classes = collections.defaultdict(set)
    for name in sorted(external):
        where = sorted(external[name])[0]
        if name in rt_defs:
            classes["runtime"].add(name)
        elif name in overlay_defs:
            err(f"{name}: referenced by {where[0]} ({where[1]}) and defined only by overlay {overlay_defs[name]}")
        elif name in data_names:
            classes["data"].add(name)
        elif name in c.game:
            if c.kind[name] == "c":
                err(f"{name}: a C game function the walk did not find")
            else:
                c.referenced.add(name)
        elif name in aliases:
            if name in hle:
                err(f"{name}: the HLE rule says src/pc/psyq defines it, libpcrt.a does not")
            else:
                classes["lib-nohle"].add(name)     # the native name of a library function, no HLE (a definition would be in rt_defs)
        elif name in alias_of:
            err(f"{name}: referenced by {where[0]} ({where[1]}): a library function the host libc/libm also exports with another "
                f"signature; the game must call its native name {alias_of[name]} (include/psyq/libgte.h)")
        elif name in library:
            if name in libc:
                classes["libc"].add(name)
            elif name in hle:
                err(f"{name}: the HLE rule says src/pc/psyq defines it, libpcrt.a does not")
            else:
                classes["lib-nohle"].add(name)
        elif name in libc:
            classes["libc"].add(name)
        elif name.startswith(TOOLCHAIN_PREFIXES):
            classes["toolchain"].add(name)
        else:
            m = ADDR_NAME.match(name)
            if m and OVERLAY_WINDOW_FIRST <= int(m.group(1), 16) < RAM_END:
                err(f"{name}: referenced by {where[0]} ({where[1]}): an address in an overlay window, not a main symbol")
            else:
                err(f"{name}: referenced by {where[0]} ({where[1]}) and defined nowhere (not a main symbol, the runtime or libc)")
    for k, names in classes.items():
        c.externals[k] = sorted(names)

    # the library classification, the stubs and the R4 table
    for name in sorted(library):
        native = alias_of.get(name, name)
        k = "hle" if native in rt_defs or name in rt_defs else "libc" if name in libc and name not in alias_of else "nohle"
        c.library[k].append(name)
    c.stubs_asm = sorted((g for n, g in c.game.items() if c.kind[n] == "stub"), key=lambda g: g.addr)
    c.stubs_lib = sorted((n, *library[aliases.get(n, n)]) for n in classes["lib-nohle"])
    r4 = dict(by_addr)
    for name in c.library["hle"]:
        addr = library[name][0]
        if addr in r4:
            err(f"{name} and {r4[addr]} are both functions at 0x{addr:08X}")
        r4[addr] = alias_of[name] if alias_of.get(name) in rt_defs else name
    c.r4 = sorted(r4.items())
    c.r4_lib = sorted((library[n][0], n) for n in c.library["nohle"] + c.library["libc"])
    return c


# --- rendering --------------------------------------------------------------------------------------------------------------

BANNER = "/* generated by tools/pc/closure.py: do not edit, do not commit. Names, addresses and sizes only. */\n"


def c_string(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def render_stubs(c):
    out = [BANNER, '#include "missing.h"\n\n']
    for var, count, rows in (("pc_missing_funcs", "pc_missing_func_count", [(g.name, g.addr, g.size) for g in c.stubs_asm]),
                             ("pc_missing_libs", "pc_missing_lib_count", c.stubs_lib)):
        out.append(f"const PcMissing {var}[{max(len(rows), 1)}] = {{\n")
        out += [f"    {{{c_string(n)}, 0x{a:08X}u, {s}u}},\n" for n, a, s in rows] or ["    {0, 0, 0},\n"]
        out.append(f"}};\nconst u32 {count} = {len(rows)};\n\n")
    out.append("/* the stubs are in the section pc_missing, with the runtime that aborts: the backtrace skips that section's frames */\n")
    for i, g in enumerate(c.stubs_asm):
        out.append(f"PC_MISSING_SECTION unsigned long {g.name}(void) {{ return pc_missing_func({i}); }}\n")
    for i, (n, _a, _s) in enumerate(c.stubs_lib):
        out.append(f"PC_MISSING_SECTION unsigned long {n}(void) {{ return pc_missing_lib({i}); }}\n")
    return "".join(out)


def render_r4(c):
    out = [BANNER, '#include "r4.h"\n\n']
    out += [f"void {n}(void);\n" for _a, n in c.r4]
    out.append(f"\nstatic const Ps1FnEntry entries[{max(len(c.r4), 1)}] = {{\n")
    out += [f"    {{0x{a:08X}u, {n}}},\n" for a, n in c.r4] or ["    {0, 0},\n"]
    out.append(f"}};\n\nstatic const char *const names[{max(len(c.r4), 1)}] = {{\n")
    out += [f"    {c_string(n)},\n" for _a, n in c.r4] or ['    "",\n']
    out.append(f"}};\n\nstatic const Ps1FnLib lib[{max(len(c.r4_lib), 1)}] = {{\n")
    out += [f"    {{0x{a:08X}u, {c_string(n)}}},\n" for a, n in c.r4_lib] or ["    {0, 0},\n"]
    out.append(f"}};\n\nconst Ps1FnTable pc_r4_main = {{entries, names, {len(c.r4)}u, lib, {len(c.r4_lib)}u}};\n")
    return "".join(out)


def render_json(c, inputs):
    tiers = collections.Counter(g.tier for g in c.game.values())
    stub_info = lambda i, g: {"index": i, "name": g.name, "addr": g.addr, "size": g.size, "referenced_by_c": g.name in c.referenced}
    doc = {
        "schema": SCHEMA,
        "inputs": inputs,
        "entry": c.entry,
        "game": {"functions": len(c.game), "asm": tiers["asm"], "functional": tiers["functional"], "matching": tiers["matching"],
                 "c": tiers["functional"] + tiers["matching"], "stubs": len(c.stubs_asm), "stubs_referenced_by_c": len(c.referenced)},
        "walk": c.walk,
        "r4": {"entries": len(c.r4), "c": sum(1 for _a, n in c.r4 if c.kind.get(n) == "c"), "stubs": len(c.stubs_asm),
               "hle": len(c.r4) - len(c.game), "library_names": len(c.r4_lib)},
        "stubs_asm": [stub_info(i, g) for i, g in enumerate(c.stubs_asm)],
        "stubs_lib": [{"index": i, "name": n, "addr": a, "size": s} for i, (n, a, s) in enumerate(c.stubs_lib)],
        "externals": {k: c.externals[k] for k in sorted(c.externals)},
        "library": c.library,
        "functions": {g.name: [g.addr, g.size, g.tier, c.kind[g.name]] for g in sorted(c.game.values(), key=lambda g: g.addr)},
    }
    return json.dumps(doc, indent=1, sort_keys=False) + "\n"


def write_if_changed(path, text):
    """Writes `text` to `path` unless the file already holds exactly it (the mtime stays: ninja's restat). True when written."""
    path = Path(path)
    if path.is_file() and path.read_text() == text:
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    return True


# --- the report ---------------------------------------------------------------------------------------------------------------

def rung_rows(closure, fncov):
    """One dict per rung of the function-coverage JSON (cumulative, as the JSON): the main game functions entered split C / stub, the
    stubs by size, the overlay names (not in the closure) and the library functions entered by class."""
    funcs = closure["functions"]
    lib = {k: set(v) for k, v in closure["library"].items()}
    rows = []
    for rung in fncov["rungs"]:
        names = list(rung["asm_names"]) + list(rung["c_names"])
        main = [n for n in names if n in funcs]
        c_names = [n for n in main if funcs[n][3] == "c"]
        stubs = sorted((n for n in main if funcs[n][3] == "stub"), key=lambda n: (-funcs[n][1], n))
        entered = list(rung["library"])
        rows.append({
            "name": rung["name"], "what": rung.get("what", ""), "entered": len(main), "overlay": len(names) - len(main),
            "c": len(c_names), "functional": sum(1 for n in c_names if funcs[n][2] == "functional"), "stubs": stubs,
            "stub_bytes": sum(funcs[n][1] for n in stubs),
            "hle": sorted(n for n in entered if n in lib["hle"]), "libc": sorted(n for n in entered if n in lib["libc"]),
            "nohle": sorted(n for n in entered if n in lib["nohle"]), "unknown_lib": sorted(n for n in entered if not any(n in v for v in lib.values())),
        })
    return rows


def stop_line(log_text, closure, fncov):
    """The sentence about the last run from pc_game's output."""
    hits = STOP_RE.findall(log_text or "")
    if not hits:
        return "the last run's log has no stop line (pc_missing_*/ps1: ...)"
    line = hits[-1]
    m = re.match(r"pc_missing_(?:func|lib): (\S+)", line)
    note = ""
    if m:
        name = m.group(1)
        for rung in fncov["rungs"]:
            if name in rung["asm_names"] or name in rung["c_names"] or name in rung["library"]:
                note = f"; {name} is first entered in the {rung['name']} rung"
                break
        else:
            note = f"; {name} was not entered in the coverage run"
    return f"the last run stopped at {line}{note}"


def format_report(closure, fncov, log_text=None, names=False, limit=20):
    out = []
    g = closure["game"]
    out.append(f"closure: {g['functions']} game functions of main: {g['c']} C ({g['functional']} functional), {g['stubs']} stubs "
               f"({g['stubs_referenced_by_c']} referenced by C code); {len(closure['stubs_lib'])} library stubs (no HLE)")
    for row in rung_rows(closure, fncov):
        out.append("")
        out.append(f"rung {row['name']}: {row['what']}" if row["what"] else f"rung {row['name']}")
        out.append(f"  main game functions entered {row['entered']}: C {row['c']} ({row['functional']} functional), stub {len(row['stubs'])} "
                   f"({row['stub_bytes']} bytes asm); overlay functions {row['overlay']} (not in the closure)")
        shown = row["stubs"] if names else row["stubs"][:limit]
        if shown:
            funcs = closure["functions"]
            out.append("  stubs by size" + ("" if names or len(shown) == len(row["stubs"]) else f" (largest {limit} of {len(row['stubs'])}; --names for all)") + ":")
            line = "   "
            for n in shown:
                item = f" {n}:{funcs[n][1]}"
                if len(line) + len(item) > 118:
                    out.append(line)
                    line = "   "
                line += item
            out.append(line)
        out.append(f"  library functions entered: {len(row['hle'])} with HLE, {len(row['libc'])} host libc, {len(row['nohle'])} without HLE"
                   + (f", {len(row['unknown_lib'])} not in main's library list" if row["unknown_lib"] else ""))
        if row["nohle"]:
            out.append("  without HLE: " + " ".join(row["nohle"]))
        if row["unknown_lib"]:
            out.append("  not in main's library list: " + " ".join(row["unknown_lib"]))
    if log_text is not None:
        out.append("")
        out.append(stop_line(log_text, closure, fncov))
    return "\n".join(out)


# --- command line -------------------------------------------------------------------------------------------------------------

def member_segments(root, member_names):
    """The segment of each libgame member, from the archive order = `configure_pc.pc_sources(root)`'s game list."""
    game = configure_pc.pc_sources(root)[0]
    if len(game) != len(member_names):
        raise SetupError(f"libgame.a has {len(member_names)} members, the source tree {len(game)} game sources: stale archive "
                         f"(run `make pc`)")
    segs = []
    for rel, name in zip(game, member_names):
        if Path(rel).stem + ".o" != name:
            raise SetupError(f"libgame.a member {name} is not the object of {rel}: stale archive (run `make pc`)")
        parts = rel.split("/")
        segs.append("main" if parts[1] == "main" else parts[2] if parts[1] == "ovl" and len(parts) > 3 else parts[1])
    return segs


def load(path, what):
    try:
        return Path(path).read_bytes()
    except OSError as e:
        raise SetupError(f"{what}: {path}: {e.strerror}") from None


def generate(args):
    root = ROOT
    libgame = root / args.build_dir / "libgame.a"
    libpcrt = root / args.build_dir / "libpcrt.a"
    elf = root / args.elf
    for p, what in ((libgame, "libgame.a"), (libpcrt, "libpcrt.a"), (elf, "main.elf"), (root / "objdiff.json", "objdiff.json")):
        if not p.is_file():
            raise SetupError(f"{what} not found at {p.relative_to(root)}: run `make` and `make pc` first")
    raw = read_archive(load(libgame, "libgame.a"))
    segs = member_segments(root, [n for n, _ in raw])
    members = []
    for (name, data), seg in zip(raw, segs):
        members.append((name, seg, parse_object(f"{name} ({seg})", data, with_relocs=(seg == "main"))))
    rt_defs = set()
    for name, data in read_archive(load(libpcrt, "libpcrt.a")):
        rt_defs |= object_defs(data)
    try:
        tiers = redux_fncov.source_tiers("main", root)
    except redux_fncov.SetupError as e:
        raise SetupError(str(e)) from None
    funcs, addrs = main_symbols(elf)
    data_names = set(gen_syms.data_symbols(str(elf))[0])
    c = analyse(members, rt_defs, funcs, addrs, tiers, redux_fncov.hle_names(), host_libc_names(), data_names,
                extra_roots=args.root, entry=args.entry)
    if c.errors:
        print(f"closure: {len(c.errors)} error(s):", file=sys.stderr)
        for e in c.errors:
            print(f"  {e}", file=sys.stderr)
        return 1
    inputs = {"libgame_members": len(members), "main_members": sum(1 for m in members if m[1] == "main"),
              "overlay_members": sum(1 for m in members if m[1] != "main"), "libpcrt_names": len(rt_defs)}
    out = root / args.out
    changed = [write_if_changed(out / "stubs.c", render_stubs(c)), write_if_changed(out / "r4_main.c", render_r4(c)),
               write_if_changed(out / "closure.json", render_json(c, inputs))]
    ext = {k: len(v) for k, v in sorted(c.externals.items())}
    print(f"closure: {len(c.game)} game functions ({sum(1 for k in c.kind.values() if k == 'c')} C, {len(c.stubs_asm)} stubs), "
          f"{len(c.stubs_lib)} library stubs, R4 table {len(c.r4)} entries (+{len(c.r4_lib)} library names); externals {ext}; "
          f"{sum(changed)} of 3 files rewritten")
    return 0


def report(args):
    root = ROOT
    cpath, fpath = root / args.closure, root / args.fncov
    try:
        closure = json.loads(load(cpath, "closure.json"))
        fncov = json.loads(load(fpath, "function-coverage JSON"))
        if closure.get("schema") != SCHEMA or "rungs" not in fncov:
            raise SetupError(f"{cpath} or {fpath} is not in the expected format")
        log = None
        if args.log:
            log = load(args.log, "--log").decode("utf-8", "replace")
    except (ValueError, KeyError) as e:
        raise SetupError(f"malformed input: {e}") from None
    print(format_report(closure, fncov, log, names=args.names, limit=args.limit))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description="The closure of the PC game binary: stubs, the R4 table, the progress report.")
    ap.add_argument("--build-dir", default="build/pc", help="the PC build tree (libgame.a, libpcrt.a)")
    ap.add_argument("--elf", default="build/us/main.elf", help="the matching build's main ELF")
    ap.add_argument("--out", default="build/pc/closure", help="where stubs.c, r4_main.c and closure.json go")
    ap.add_argument("--entry", default="main_TEXT_START", help="the entry symbol (a marker aliasing the game function main)")
    ap.add_argument("--root", action="append", default=[], help="an extra root function (repeatable)")
    ap.add_argument("--report", action="store_true", help="print the per-rung progress report instead of generating")
    ap.add_argument("--closure", default="build/pc/closure/closure.json", help="report: the closure JSON")
    ap.add_argument("--fncov", default="build/pc/fncov/default.json", help="report: the function-coverage JSON (redux_fncov.py --json)")
    ap.add_argument("--log", default=None, help="report: pc_game's output, for the line about where the last run stopped")
    ap.add_argument("--names", action="store_true", help="report: list every stub of a rung, not the largest --limit")
    ap.add_argument("--limit", type=int, default=20, help="report: stubs listed per rung (default 20)")
    args = ap.parse_args(argv)
    try:
        return report(args) if args.report else generate(args)
    except SetupError as e:
        print(f"closure: error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
