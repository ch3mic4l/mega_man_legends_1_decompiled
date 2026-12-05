#!/usr/bin/env python3
"""The closure of the PC game binary: which symbols `build/pc/libgame.a` needs that no C object defines, a stub for each, and
the R4 table (docs/pc-port.md, "Closure" and "R4 table"; M7 study task 8, `.team/m7-design-r1-report.md` D.4, E, G.1).

    .venv/bin/python tools/pc/closure.py [--build-dir build/pc] [--elf build/us/main.elf] [--ovl-elf-dir build/us/ovl]
                                         [--out build/pc/closure] [--entry main_TEXT_START] [--root NAME ...]
                                         [--binutils PREFIX] [--libc host|mingw] [--rename OLD=NEW ...]
    .venv/bin/python tools/pc/closure.py --report [--closure FILE] [--fncov build/pc/fncov/default.json] [--log FILE] [--names]

Most of main is still asm (`INCLUDE_ASM` is empty under VERSION_PC), so `libgame.a` has hundreds of undefined symbols. The tool reads
  * `libgame.a` (each member's sections, symbols and relocations; the archive is parsed directly, members can share a name),
    `libpcrt.a` (the names it defines: the runtime and the HLE) and `build/us/main.elf` (function symbols with address and size;
    `gen_syms`'s data symbols, which `syms.ld` places in ps1ram);
  * `objdiff.json` and the C sources through `redux_fncov.source_tiers` / `tools/progress.py` (which function symbols of main are game
    functions, and their tier asm / functional / matching) and `redux_fncov.hle_names` (the one HLE rule: a non-static function
    defined at file scope in `src/pc/psyq/*.c`);
  * the host libc's exported names (libc.so.6, libm.so.6: what a `memcpy` or `__stack_chk_fail` reference resolves to).
The PC objects are read directly as ELF, or, with `--binutils PREFIX`, through PREFIX + `nm`/`objdump` (the Windows build's COFF objects:
MinGW's binutils, with `--libc mingw` for MinGW-w64's static C library in place of the host's; docs/pc-windows.md, dependency 21). Both
readers give the same closure for the same ELF objects (tests/test_closure.py).
It walks the relocation graph of `libgame.a` at section level (each function and datum has its own section, `-ffunction-sections
-fdata-sections`, and the link runs `--gc-sections`) from the roots: every C game function of main (the R4 table makes them all
reachable), the entry (`main_TEXT_START`, the alias of `Game_run_frame_loop`) and any `--root`. Each undefined symbol of a reached section
is classified:
  runtime    defined by `libpcrt.a` (the runtime, the HLE)
  data       a main data symbol: `syms.ld` places it in ps1ram
  asm        a game function of main that is not C yet: a stub that stops the program (`pc_missing_func`)
  libc       a host libc/libm symbol (a Psy-Q library function of the same name included; listed)
  toolchain  a sanitizer/compiler runtime symbol (`__asan_*`, `__ubsan_*`, ...)
  lib-nohle  a Psy-Q library function of main with no HLE: a stub that always aborts (`pc_missing_lib`); this REPLACES the study's
             "error" rule, because the R4 table makes every game function reachable and a hard error would hold the link until
             the whole game's library calls have an HLE (docs/pc-port.md, "Closure"). It is listed apart. A library function whose
             name the host libc/libm exports (`ccos`, `catan`, `rand`, `open`, `read`, `write`, `close`) is called by a native name (`psyq_ccos`, `psyq_catan`, `psyq_rand`, `psyq_open`, ..., NATIVE_ALIASES): the
             stub carries that name and the function's address; a reference to the original name is an error.
Anything else is an error, listed, exit 1 and nothing written: a data symbol that is not main's, an overlay symbol (an address in an
overlay window, or a prefixed name `<id>__NAME` that an overlay defines: main reaches the overlays through addresses and the tables only),
an unknown name, a symbol both libgame and libpcrt define, a function whose source tier says C and which `libgame.a` does not
define (or the reverse).

The overlays (docs/pc-port.md, "Overlays"): `libgame.a` holds main only. Each overlay is its own object `<build>/ovl/<id>.o`
(tools/pc/ovl_link.py: `ld -r` of its sources, every symbol it defines and every reference to a function of its own ELF prefixed `<id>__`).
The walk covers them like main: the C functions of an overlay (tiers from the overlay's C units, `redux_fncov.source_tiers(<id>)`) are roots,
a function of the overlay's ELF that is still asm gets a stub named by its prefixed symbol, and every function of every overlay is in the
overlay's R4 table at its window address. A reference from an overlay to main is classified as main's own; one to another overlay's
function is an error.

Outputs under `--out` (default `build/pc/closure/`), each rewritten only when its content changes (ninja `restat`): `stubs.c`,
`r4_main.c`, `r4_ovl.c` (the overlays' tables, windows and ids) and `closure.json` (counts, every game function with its tier and
kind, the stubs, the library classification; no timestamps). `libgame.a` members are matched to source files by the archive order
(`configure_pc.pc_sources`).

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
import dualentry  # noqa: E402
import gen_syms  # noqa: E402
import redux_fncov  # noqa: E402

ALIASES = "config/link_aliases.us.txt"  # the overlays' second link names (tools/ovl_symbols.py, "Second link names")

SCHEMA = 1
OVERLAY_WINDOW_FIRST = 0x800D8800        # include/memmap.h PS1_OVL_WINDOW_FIRST
RAM_END = 0x80200000
TOOLCHAIN_PREFIXES = ("__asan_", "__ubsan_", "__sanitizer_", "__lsan_", "__tsan_", "__msan_", "__gcov_", "__sancov_", "__stack_chk")
ADDR_NAME = re.compile(r"^(?:func|D|jtbl)_([0-9A-F]{8})(?:$|_)")
# A Psy-Q library function whose original name the host libc/libm also exports, with another signature (ccos: the integer cosine of
# libgte against libm's complex cosine) or with another behaviour (rand: the BIOS generator against the host's; open, read, write, close:
# the BIOS file calls on the memory card against the host's POSIX ones). Under VERSION_PC the game
# calls the native name (include/psyq/libgte.h, libc.h and libcard.h map it), so the
# call can never resolve to the host function; the closure knows the native name as the library function's alias: it takes that
# function's PS1 identity (address, size), is never a libc name, and its stub (or HLE: a definition of the native name in libpcrt.a)
# carries the native name.
NATIVE_ALIASES = {"psyq_catan": "catan", "psyq_ccos": "ccos", "psyq_rand": "rand", "psyq_open": "open", "psyq_read": "read",
                  "psyq_write": "write", "psyq_close": "close"}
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


def objdump_listing(objdump, paths):
    """({path: [section name]} from `objdump -h`, {path: {section name: [referenced symbol name]}} from `objdump -r`) of the objects. The
    relocation's symbol is the VALUE column without its addend (`Sound_call-0x4`, `.rodata.str1.1+0x10`)."""
    secs, rels = {p: [] for p in paths}, {p: collections.defaultdict(list) for p in paths}
    header = re.compile(r"^(.+):\s+file format \S+$")
    for flag, out in (("-h", secs), ("-r", rels)):
        current, target = None, None
        try:
            text = gen_syms.run_listing([objdump, flag], paths)
        except gen_syms.GenError as e:
            raise SetupError(str(e)) from None
        for line in text.splitlines():
            m = header.match(line)
            if m and m.group(1) in out:
                current, target = m.group(1), None
                continue
            if current is None:
                continue
            if flag == "-h":
                f = line.split()
                if len(f) >= 7 and f[0].isdigit():
                    out[current].append(f[1])
            elif line.startswith("RELOCATION RECORDS FOR [") and line.endswith("]:"):
                target = line[len("RELOCATION RECORDS FOR ["):-2]
            elif target is not None:
                f = line.split()
                if len(f) == 3 and all(c in "0123456789abcdefABCDEF" for c in f[0]):
                    out[current][target].append(re.sub(r"[+-]0x[0-9a-fA-F]+$", "", f[2]))
    return secs, rels


def parse_objects_binutils(named, tools):
    """[Obj] of [(display name, object path)] through binutils (`--binutils PREFIX`: PREFIX + `nm`/`objdump`; MinGW's for the Windows
    build's COFF objects, none for the host's ELF ones). The same Obj as `parse_object`, with section names in place of section indices: a
    relocation against a symbol this object defines (local or global) or against a section points at that section, one against an
    absolute symbol is dropped, any other is resolved by name. A local name defined in several sections (an overlay's `.LC0`s) points at all
    of them. Two sections of one name would merge; it is an error."""
    paths = [str(p) for _, p in named]
    try:
        syms = gen_syms.nm_listing(tools + "nm", paths)
    except gen_syms.GenError as e:
        raise SetupError(str(e)) from None
    secs, rels = objdump_listing(tools + "objdump", paths)
    objs = []
    for name, path in named:
        path = str(path)
        sections = secs[path]
        dup = sorted({s for s in sections if sections.count(s) > 1 and s in rels[path]})
        if dup:
            raise SetupError(f"{name}: two sections named {dup[0]}: the binutils reader cannot tell their relocations apart")
        defs, undefs, local = {}, set(), {}
        for sym, letter, section in syms[path]:
            if letter in "Uwv":
                undefs.add(sym)
            elif letter == "C":
                defs[sym] = None
            elif letter not in "AaNn-?" and section and not section.startswith("*"):
                local.setdefault(sym, []).append(section)
                if gen_syms.nm_defines(letter):
                    defs[sym] = section
        absolute = {sym for sym, letter, _ in syms[path] if letter in "Aa"}
        section_names = set(sections)
        relocs = {}
        for target, refs in rels[path].items():
            out = []
            for ref in refs:
                if ref in local:
                    # a local label `ld -r` kept from several sources (`.LC0` of each file of an overlay) names every section it is
                    # defined in: the listing cannot tell which one, so the walk takes all (a constant section has no relocations)
                    out.extend((sec, None) for sec in dict.fromkeys(local[ref]))
                elif ref in section_names:
                    out.append((ref, None))
                elif ref in absolute or ref.startswith("*ABS*"):
                    continue
                elif ref:
                    out.append((None, ref))
            relocs[target] = out
        objs.append(Obj(name, defs, undefs, {s: s for s in sections}, relocs))
    return objs


def rename_back(members, rt_defs, renames):
    """Undoes the build's `-DOLD=NEW` renames (`--rename OLD=NEW`; the Windows build renames the Psy-Q EnterCriticalSection, which kernel32
    also exports) in the objects read: NEW, defined or referenced, is OLD again. The generated C names OLD, and the same `-D` compiles it,
    so the closure is the one of the unrenamed sources. Changes `members` and `rt_defs` in place."""
    back = {}
    for r in renames:
        old, sep, new = r.partition("=")
        if not sep or not old or not new:
            raise SetupError(f"--rename {r}: OLD=NEW expected")
        back[new] = old
    for _, _, o in members:
        o.defs = {back.get(n, n): v for n, v in o.defs.items()}
        o.undefs = {back.get(n, n) for n in o.undefs}
        o.relocs = {sec: [(t, back.get(n, n) if n else n) for t, n in refs] for sec, refs in o.relocs.items()}
    for new, old in back.items():
        if new in rt_defs:
            rt_defs.discard(new)
            rt_defs.add(old)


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


# The libraries a MinGW-w64 `-static` link of the Windows build resolves the C library against (gcc's default list, plus winpthreads)
MINGW_LIBS = ("libmingw32.a", "libgcc.a", "libgcc_eh.a", "libmoldname.a", "libmingwex.a", "libmsvcrt.a", "libkernel32.a", "libpthread.a",
              "libadvapi32.a", "libshell32.a", "libuser32.a", "libm.a")


def mingw_libc_names(tools):
    """The names MinGW-w64's static C library exports (the `--libc mingw` counterpart of `host_libc_names`): every defined global of
    MINGW_LIBS, found with `<tools>gcc -print-file-name` and read with `<tools>nm`."""
    paths = []
    for lib in MINGW_LIBS:
        try:
            p = subprocess.run([tools + "gcc", "-print-file-name=" + lib], capture_output=True, text=True, check=True).stdout.strip()
        except (OSError, subprocess.CalledProcessError) as e:
            raise SetupError(f"{tools}gcc -print-file-name={lib}: {e}") from None
        if p == lib or not Path(p).is_file():
            raise SetupError(f"MinGW library {lib} not found by {tools}gcc (the closure classifies libc references with it)")
        paths.append(p)
    names = set()
    try:
        out = subprocess.run([tools + "nm", "-g", "--defined-only", "-P", *paths], capture_output=True, text=True).stdout
    except OSError as e:
        raise SetupError(f"{tools}nm: {e.strerror}") from None
    for line in out.splitlines():
        f = line.split()
        if len(f) >= 2 and len(f[1]) == 1 and not f[0].endswith(":") and gen_syms.nm_defines(f[1]):
            names.add(f[0])
    if not names:
        raise SetupError(f"{tools}nm listed no names in the MinGW libraries")
    return names


# --- the analysis -----------------------------------------------------------------------------------------------------------

Game = collections.namedtuple("Game", "name addr size tier")     # a game function of main or of an overlay: tier asm | functional | matching
# An overlay's inputs: `window` its load address, `tag` the word at that address while its chunk is loaded (its id), `funcs`
# {function name: (addr, size)} of its ELF, `tiers` {function name: tier} of its C units, `entries` {address: function name} extra R4
# entries (below; `overlay_inputs` reads them from the dual-entry allowlist).
OvlIn = collections.namedtuple("OvlIn", "window tag funcs tiers entries", defaults=({},))
OVL_SEP = "__"

# Extra R4 entries in an overlay's table: {address: function}. A stored code address that lies inside a function (the original's
# own symbol starts a word earlier) answers with that function. They come from the dual-entry sites of rule [M42]
# (config/dualentry.us.yaml, tools/dualentry.py `r4_entries`), no longer from a hand-written table: a pending FORWARD site (st03's
# D_80117110[2] is 0x8010D404, the word after the `nop` that starts Stg_face_near_obj_step's asm and serves as the delay slot of
# St03_step_idle's `jr`; a `jal` elsewhere calls 0x8010D400) gives the address after the entry's leading `nop`s. Once the site's
# PS1_ENTRY_ALIAS line is in the C, both addresses are function symbols (the alias and its target) and no extra entry is needed.
# R4_ENTRY_ALIASES ({overlay id: {address: function}}) is added to them: empty, kept for a test or a one-off.
R4_ENTRY_ALIASES = {}
OVL_NAME = re.compile(r"^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)__(.+)$")


def main_symbols(elf_path):
    """({function name: (addr, size)} of the ELF's function symbols (as `redux_fncov.elf_functions`), {symbol name: address} of every
    symbol (the marker `main_TEXT_START` is a NOTYPE alias of `Game_run_frame_loop`))."""
    funcs = {n: (a, s) for n, a, s in redux_fncov.elf_functions(elf_path)}
    addrs = {}
    for name, value, _bind, _typ, _shndx in gen_syms.symbols(gen_syms.open_elf(elf_path)):
        if name:
            addrs.setdefault(name, value)
    return funcs, addrs


class OvlOut:
    """What `analyse` found for one overlay: its game functions, which are C and which stubs, its window, tag and R4 entries."""

    def __init__(self, oid, window, tag):
        self.id, self.window, self.tag = oid, window, tag
        self.game = {}              # function name -> Game
        self.kind = {}              # function name -> "c" | "stub"
        self.referenced = set()     # prefixed stub symbols an undefined reference of a reached section names
        self.r4 = []                # (addr, prefixed symbol) of every game function, sorted by address

    def sym(self, name):
        return f"{self.id}{OVL_SEP}{name}"


class Closure:
    """The result of `analyse`: everything the outputs are rendered from. Plain data; no timestamps."""

    def __init__(self):
        self.errors = []
        self.game = {}              # name -> Game
        self.kind = {}              # game function name -> "c" | "stub"
        self.entry = {}
        self.library = {"hle": [], "libc": [], "nohle": []}      # names of main's library functions, by class
        self.externals = collections.defaultdict(list)           # class -> sorted names (the classes of the module docstring)
        self.referenced = set()     # stub names an undefined reference of a reached section names
        self.stubs_asm = []         # Game (sorted by address); the index is the position
        self.ovl = {}               # overlay id -> OvlOut, in id order
        self.stubs_ovl = []         # (overlay id, Game) sorted by (id, address): the stubs after main's in the pc_missing_funcs array
        self.stubs_lib = []         # (name, addr, size) sorted by name
        self.r4 = []                # (addr, name) game functions and HLE'd library functions, sorted by address
        self.r4_lib = []            # (addr, name) library functions without an HLE, sorted
        self.walk = {}


def analyse(members, rt_defs, funcs, addrs, tiers, hle, libc, data_names, extra_roots=(), entry="main_TEXT_START", aliases=NATIVE_ALIASES,
            overlays=None, ovl_data_names=frozenset()):
    """The closure. `members`: [(name, segment, Obj)]: the members of libgame.a in archive order (segment "main") and, after them, one object
    per overlay (segment = its id; ovl_link.py's prefixed object; an overlay member without an entry in `overlays` is only refused
    by name). `rt_defs`: names libpcrt.a defines. `funcs`: {main's function symbol: (addr, size)}; `addrs`: {every symbol: address};
    `tiers`: {game function name: tier} (redux_fncov.source_tiers); `hle`: the HLE rule's names; `libc`: host names; `data_names`: gen_syms's
    data symbols of main; `aliases`: {native name: the library function it stands for} (NATIVE_ALIASES); `overlays`: {id: OvlIn};
    `ovl_data_names`: the overlays' data symbols (gen_syms --overlay-elf), which only overlay code may reference. Returns a Closure; its
    `errors` list is empty on success."""
    c = Closure()
    err = c.errors.append
    main_members = [(i, m) for i, m in enumerate(members) if m[1] == "main"]
    overlays = overlays or {}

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

    # the overlays: every function of the overlay's ELF is a game function, C when the prefixed object defines it, else a stub; all are in the
    # overlay's R4 table at their window addresses
    ovl_member = {}
    for oid in sorted(overlays):
        o = overlays[oid]
        idx = [i for i, m in enumerate(members) if m[1] == oid]
        if len(idx) != 1:
            err(f"overlay {oid}: {len(idx)} objects in the input, one expected")
            continue
        i = ovl_member[oid] = idx[0]
        out = c.ovl[oid] = OvlOut(oid, o.window, o.tag)
        defs = members[i][2].defs
        seen_addr = {}
        for name, (addr, size) in sorted(o.funcs.items(), key=lambda kv: (kv[1][0], kv[0])):
            if name not in o.tiers:
                err(f"{oid}:{name}: a function of the overlay's ELF that no C unit of {oid} (objdiff.json) defines")
                continue
            g = out.game[name] = Game(name, addr, size, o.tiers[name])
            if addr in seen_addr:
                err(f"{oid}:{name} and {oid}:{seen_addr[addr]} are both game functions at 0x{addr:08X}")
            seen_addr[addr] = name
            defined = out.sym(name) in defs
            if g.tier == "asm" and defined:
                err(f"{oid}:{name}: INCLUDE_ASM in the source but the overlay object defines it")
            elif g.tier != "asm" and not defined:
                err(f"{oid}:{name}: C ({g.tier}) in the source but the overlay object does not define it (an #ifdef, or a static)")
            out.kind[name] = "c" if defined else "stub"
        out.r4 = sorted((g.addr, out.sym(g.name)) for g in out.game.values())
        for a_addr, a_name in sorted({**o.entries, **R4_ENTRY_ALIASES.get(oid, {})}.items()):
            g = out.game.get(a_name)
            if g is None or not g.addr < a_addr < g.addr + g.size or a_addr in seen_addr:
                err(f"{oid}: R4 entry alias 0x{a_addr:08X} -> {a_name}: not a word inside a function of the overlay that is not an entry itself")
                continue
            out.r4 = sorted(out.r4 + [(a_addr, out.sym(a_name))])
        for sym in defs:
            if not sym.startswith(oid + OVL_SEP):
                err(f"overlay {oid}: the object defines {sym}, which does not carry the prefix {oid}{OVL_SEP} (tools/pc/ovl_link.py)")
    for oid, o in sorted(overlays.items()):
        if o.tag == 0:
            err(f"overlay {oid}: its id (the first word of its chunk) is 0, which means nothing loaded")
    windows = collections.defaultdict(list)
    for oid, o in sorted(overlays.items()):
        windows[o.window].append(oid)
    for base, ids in sorted(windows.items()):
        by_tag = collections.defaultdict(list)
        for oid in ids:
            by_tag[overlays[oid].tag].append(oid)
        for tag, same in sorted(by_tag.items()):
            if len(same) > 1:
                err(f"overlays {' and '.join(same)} are both linked at 0x{base:08X} with the id 0x{tag:08X}: the loaded one could not be told")
    c.stubs_ovl = sorted(((oid, g) for oid, out in c.ovl.items() for n, g in out.game.items() if out.kind[n] == "stub"),
                         key=lambda t: (t[0], t[1].addr, t[1].name))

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
    ovl_roots = 0
    for oid, i in sorted(ovl_member.items()):
        for name, g in c.ovl[oid].game.items():
            shndx = members[i][2].defs.get(c.ovl[oid].sym(name)) if c.ovl[oid].kind[name] == "c" else None
            if shndx is not None and (i, shndx) not in seen:
                seen.add((i, shndx))
                stack.append((i, shndx))
                ovl_roots += 1
    external = collections.defaultdict(set)         # undefined name -> {(member name, section name)}
    referencers = collections.defaultdict(set)      # undefined name -> {segment of the member}
    while stack:
        i, shndx = stack.pop()
        mname, seg, obj = members[i]
        for target, sym in obj.relocs.get(shndx, ()):
            if sym is None:
                nxt = (i, target)
            elif sym in main_defs:
                j, t = main_defs[sym]
                if t is None:
                    continue                       # a common symbol: defined, no section to keep
                nxt = (j, t)
            else:
                external[sym].add((mname if seg == "main" else f"overlay {seg}", obj.sections.get(shndx, "?")))
                referencers[sym].add(seg)
                continue
            if nxt not in seen:
                seen.add(nxt)
                stack.append(nxt)
    main_walked = {t for t in seen if members[t[0]][1] == "main"}
    c.walk = {"roots": len(set(roots)), "sections": len(main_walked), "members": len({i for i, _ in main_walked}),
              "main_members": len(main_members)}
    if overlays:
        c.walk.update({"overlays": len(c.ovl), "overlay_roots": ovl_roots, "overlay_sections": len(seen) - len(main_walked)})

    # classify
    classes = collections.defaultdict(set)
    for name in sorted(external):
        where = sorted(external[name])[0]
        ov = OVL_NAME.match(name)
        if name in rt_defs:
            classes["runtime"].add(name)
        elif name in overlay_defs:
            err(f"{name}: referenced by {where[0]} ({where[1]}) and defined only by overlay {overlay_defs[name]}")
        elif ov and ov.group(1) in c.ovl and ov.group(2) in c.ovl[ov.group(1)].game:
            # a function of an overlay that is still asm, named by the overlay's own code: its stub
            oid, base = ov.groups()
            if referencers[name] != {oid}:
                err(f"{name}: referenced by {where[0]} ({where[1]}): a function of overlay {oid}; only the overlay itself reaches its "
                    f"functions by name (main and the other overlays go through the R4 tables)")
            elif c.ovl[oid].kind[base] == "c":
                err(f"{name}: a C overlay function the walk did not find")
            else:
                c.ovl[oid].referenced.add(name)
        elif name in data_names or ("main" not in referencers[name] and name in ovl_data_names):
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


def stub_rows(c):
    """[(C symbol, name shown in the stop line, addr, size)] of the asm game functions' stubs: main's by address, then each overlay's
    (symbol `<id>__NAME`, shown `<id>:NAME`) by id and address. The position is the stub's index."""
    rows = [(g.name, g.name, g.addr, g.size) for g in c.stubs_asm]
    rows += [(f"{oid}{OVL_SEP}{g.name}", f"{oid}:{g.name}", g.addr, g.size) for oid, g in c.stubs_ovl]
    return rows


def render_stubs(c):
    out = [BANNER, '#include "missing.h"\n\n']
    funcs = stub_rows(c)
    for var, count, rows in (("pc_missing_funcs", "pc_missing_func_count", [(shown, a, s) for _sym, shown, a, s in funcs]),
                             ("pc_missing_libs", "pc_missing_lib_count", c.stubs_lib)):
        out.append(f"const PcMissing {var}[{max(len(rows), 1)}] = {{\n")
        out += [f"    {{{c_string(n)}, 0x{a:08X}u, {s}u}},\n" for n, a, s in rows] or ["    {0, 0, 0},\n"]
        out.append(f"}};\nconst u32 {count} = {len(rows)};\n\n")
    out.append("/* the stubs are in the section pc_missing, with the runtime that aborts: the backtrace skips that section's frames; weak, so a test program's own definition wins */\n")
    for i, (sym, _shown, _a, _s) in enumerate(funcs):
        out.append(f"PC_MISSING_STUB unsigned long {sym}(void) {{ return pc_missing_func({i}); }}\n")
    for i, (n, _a, _s) in enumerate(c.stubs_lib):
        out.append(f"PC_MISSING_STUB unsigned long {n}(void) {{ return pc_missing_lib({i}); }}\n")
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


def ovl_windows(c):
    """[(base, end, [OvlOut sorted by id])] sorted by base: a window runs to the next window's base (the last to the end of RAM)."""
    bases = sorted({o.window for o in c.ovl.values()})
    return [(b, bases[k + 1] if k + 1 < len(bases) else RAM_END, sorted((o for o in c.ovl.values() if o.window == b), key=lambda o: o.id))
            for k, b in enumerate(bases)]


def render_r4_ovl(c):
    """r4_ovl.c: per overlay a table of its game functions at their window addresses (the C definition or the stub, both under the
    prefixed symbol), and `pc_r4_ovl`, the windows with the overlays' ids. With no overlay the set is empty."""
    out = [BANNER, '#include "r4.h"\n\n']
    for o in c.ovl.values():
        out += [f"void {sym}(void);\n" for _a, sym in o.r4]
    out.append("\n")
    for o in c.ovl.values():
        n = max(len(o.r4), 1)
        out.append(f"static const Ps1FnEntry {o.id}_entries[{n}] = {{\n")
        out += [f"    {{0x{a:08X}u, {sym}}},\n" for a, sym in o.r4] or ["    {0, 0},\n"]
        out.append(f"}};\n\nstatic const char *const {o.id}_names[{n}] = {{\n")
        out += [f"    {c_string(o.id + ':' + sym[len(o.id) + len(OVL_SEP):])},\n" for _a, sym in o.r4] or ['    "",\n']
        out.append(f"}};\n\nstatic const Ps1FnTable {o.id}_table = {{{o.id}_entries, {o.id}_names, {len(o.r4)}u, 0, 0u}};\n\n")
    wins = ovl_windows(c)
    for b, _e, group in wins:
        out.append(f"static const Ps1OvlTable window_{b:08X}[{len(group)}] = {{\n")
        out += [f"    {{{c_string(o.id)}, 0x{o.tag:08X}u, &{o.id}_table}},\n" for o in group]
        out.append("};\n\n")
    out.append(f"static const Ps1OvlWindow windows[{max(len(wins), 1)}] = {{\n")
    out += [f"    {{0x{b:08X}u, 0x{e:08X}u, window_{b:08X}, {len(g)}u}},\n" for b, e, g in wins] or ["    {0, 0, 0, 0u},\n"]
    out.append(f"}};\n\nconst Ps1OvlSet pc_r4_ovl = {{windows, {len(wins)}u}};\n")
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
               "hle": len(c.r4) - len(c.game), "library_names": len(c.r4_lib), "overlay_entries": sum(len(o.r4) for o in c.ovl.values())},
        "stubs_asm": [stub_info(i, g) for i, g in enumerate(c.stubs_asm)],
        "stubs_lib": [{"index": i, "name": n, "addr": a, "size": s} for i, (n, a, s) in enumerate(c.stubs_lib)],
        "externals": {k: c.externals[k] for k in sorted(c.externals)},
        "library": c.library,
        "functions": {g.name: [g.addr, g.size, g.tier, c.kind[g.name]] for g in sorted(c.game.values(), key=lambda g: g.addr)},
        "overlays": {},
    }
    # the overlays: one line per function (17,000 of them) so that the file stays readable; the tag is the id the runtime looks for
    fns_text = {}
    for oid, o in c.ovl.items():
        t = collections.Counter(g.tier for g in o.game.values())
        marker = f"@@fns:{oid}@@"
        fns_text[marker] = "{\n" + ",\n".join(
            f"   {json.dumps(g.name)}: {json.dumps([g.addr, g.size, g.tier, o.kind[g.name]])}"
            for g in sorted(o.game.values(), key=lambda g: (g.addr, g.name))) + "\n  }"
        doc["overlays"][oid] = {"window": o.window, "tag": o.tag, "functions": len(o.game), "asm": t["asm"], "functional": t["functional"],
                                "matching": t["matching"], "c": t["functional"] + t["matching"],
                                "stubs": sum(1 for k in o.kind.values() if k == "stub"), "stubs_referenced_by_c": len(o.referenced),
                                "fns": marker}
    text = json.dumps(doc, indent=1, sort_keys=False) + "\n"
    for marker, body in fns_text.items():
        text = text.replace(json.dumps(marker), body)
    return text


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
    stubs by size, the overlay functions entered per overlay (`overlays`: C / stubs) and the library functions entered by class. The
    JSON lists names without their overlay; a name is credited to every overlay of the rung (`by_seg` says which ones have entered
    functions) that has a function of that name: the windows overlap, so the same name can be two overlays' (`shared`)."""
    funcs = closure["functions"]
    ovls = closure.get("overlays", {})
    lib = {k: set(v) for k, v in closure["library"].items()}
    rows = []
    for rung in fncov["rungs"]:
        names = list(rung["asm_names"]) + list(rung["c_names"])
        main = [n for n in names if n in funcs]
        c_names = [n for n in main if funcs[n][3] == "c"]
        stubs = sorted((n for n in main if funcs[n][3] == "stub"), key=lambda n: (-funcs[n][1], n))
        entered = list(rung["library"])
        other = [n for n in names if n not in funcs]
        by_seg = rung.get("by_seg", {})
        per = {}
        for oid, o in sorted(ovls.items()):
            if by_seg and sum(by_seg.get(oid, {}).get(k, 0) for k in ("asm", "c")) == 0:
                continue
            got = sorted(n for n in other if n in o["fns"])
            if got:
                ostubs = sorted((n for n in got if o["fns"][n][3] == "stub"), key=lambda n: (-o["fns"][n][1], n))
                per[oid] = {"entered": len(got), "c": len(got) - len(ostubs), "stubs": ostubs, "stub_bytes": sum(o["fns"][n][1] for n in ostubs),
                            "expected": sum(by_seg.get(oid, {}).get(k, 0) for k in ("asm", "c")) if by_seg else None}
        rows.append({
            "name": rung["name"], "what": rung.get("what", ""), "entered": len(main), "overlay": len(names) - len(main),
            "c": len(c_names), "functional": sum(1 for n in c_names if funcs[n][2] == "functional"), "stubs": stubs,
            "stub_bytes": sum(funcs[n][1] for n in stubs), "overlays": per,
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
        name = m.group(1).split(":")[-1]          # an overlay function is shown as `<id>:NAME`; the coverage JSON has the bare name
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
    if closure.get("overlays"):
        ov = closure["overlays"].values()
        out.append(f"closure: {sum(o['functions'] for o in ov)} game functions of {len(closure['overlays'])} overlays: {sum(o['c'] for o in ov)} C "
                   f"({sum(o['functional'] for o in ov)} functional), {sum(o['stubs'] for o in ov)} stubs "
                   f"({sum(o['stubs_referenced_by_c'] for o in ov)} referenced by C code)")
    for row in rung_rows(closure, fncov):
        out.append("")
        out.append(f"rung {row['name']}: {row['what']}" if row["what"] else f"rung {row['name']}")
        out.append(f"  main game functions entered {row['entered']}: C {row['c']} ({row['functional']} functional), stub {len(row['stubs'])} "
                   f"({row['stub_bytes']} bytes asm); overlay functions {row['overlay']}")
        for oid, o in row["overlays"].items():
            extra = ""
            if o["expected"] is not None and o["expected"] != o["entered"]:
                extra = f" (the coverage run has {o['expected']}: a name shared with another overlay)"
            out.append(f"  overlay {oid}: {o['entered']} entered: C {o['c']}, stub {len(o['stubs'])} ({o['stub_bytes']} bytes asm){extra}")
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

def overlay_data(main_data, ovl_elfs, named):
    """main's data symbols ({name: (address, expr)}) and the overlay ELFs' together. `named` is `gen_syms.named_data`, the names the
    symbols files give data: an overlay's named absolute datum (a `NOTYPE` symbol outside its sections, e.g. support's
    `Support_model_a_step` at 0x801EE008) is data like a `D_xxxxxxxx` one, as `gen_syms.py` reads it for `syms.ld`, which defines it."""
    all_data = dict(main_data)
    gen_syms.add_overlay_symbols(all_data, ovl_elfs, named)
    return all_data


def member_segments(root, member_names):
    """The segments of libgame's members and the overlays: the archive holds main's game sources in `configure_pc.pc_sources(root)`'s
    order (the overlays' are linked apart, `configure_pc.split_overlays`). Returns (["main"] * members, [overlay id, ...])."""
    main, overlays = configure_pc.split_overlays(configure_pc.pc_sources(root)[0])
    if len(main) != len(member_names):
        raise SetupError(f"libgame.a has {len(member_names)} members, the source tree {len(main)} main sources: stale archive "
                         f"(run `make pc`)")
    for rel, name in zip(main, member_names):
        if Path(rel).stem + ".o" != name:
            raise SetupError(f"libgame.a member {name} is not the object of {rel}: stale archive (run `make pc`)")
    return ["main"] * len(main), sorted(overlays)


def overlay_inputs(root, ids, ovl_dir):
    """{id: OvlIn} for the overlays with sources: the window from config/overlays.us.yaml, the tag (the first word of the payload: the id
    of the chunk, what the runtime reads at the window), the functions of the overlay's ELF and the tiers of its C units. `ovl_dir`
    (repo-relative): the matching build's `ovl/` with `<id>.elf` and `<id>.bin`."""
    try:
        cfg = redux_fncov.configure.load_yaml("config/overlays.us.yaml")
        vram = {u["id"]: int(u["vram"], 0) for u in cfg["units"]}
    except (OSError, KeyError, ValueError, TypeError) as e:
        raise SetupError(f"config/overlays.us.yaml: {e}") from None
    out = {}
    for oid in ids:
        elf, binary = root / ovl_dir / f"{oid}.elf", root / ovl_dir / f"{oid}.bin"
        if oid not in vram:
            raise SetupError(f"config/overlays.us.yaml has no unit {oid}")
        for p in (elf, binary):
            if not p.is_file():
                raise SetupError(f"{p.relative_to(root)} not found: run `make` first")
        head = binary.read_bytes()[:4]
        if len(head) < 4:
            raise SetupError(f"{binary.relative_to(root)}: shorter than 4 bytes")
        try:
            tiers = redux_fncov.source_tiers(oid, root)
            funcs = {n: (a, sz) for n, a, sz in redux_fncov.elf_functions(elf)}
        except redux_fncov.SetupError as e:
            raise SetupError(str(e)) from None
        try:
            entries = dualentry.r4_entries(root, "us", oid, elf)
        except dualentry.InputError as e:
            raise SetupError(str(e)) from None
        out[oid] = OvlIn(vram[oid], int.from_bytes(head, "little"), funcs, tiers, entries)
    return out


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
    segs, ovl_ids = member_segments(root, [n for n, _ in raw])
    overlays = overlay_inputs(root, ovl_ids, args.ovl_elf_dir)
    ovl_paths = [root / args.build_dir / "ovl" / f"{oid}.o" for oid in ovl_ids]
    rt_raw = read_archive(load(libpcrt, "libpcrt.a"))
    members = []
    rt_defs = set()
    if args.binutils is None:
        for (name, data), seg in zip(raw, segs):
            members.append((name, seg, parse_object(f"{name} ({seg})", data)))
        for oid, path in zip(ovl_ids, ovl_paths):
            members.append((f"{oid}.o", oid, parse_object(f"{oid}.o", load(path, f"overlay object {oid}"))))
        for name, data in rt_raw:
            rt_defs |= object_defs(data)
    else:
        for p in ovl_paths:
            load(p, f"overlay object {p.stem}")
        members, rt_defs = members_binutils(raw, segs, ovl_ids, ovl_paths, rt_raw, args.binutils)
    if args.rename:
        rename_back(members, rt_defs, args.rename)
    try:
        tiers = redux_fncov.source_tiers("main", root)
    except redux_fncov.SetupError as e:
        raise SetupError(str(e)) from None
    funcs, addrs = main_symbols(elf)
    main_data = gen_syms.data_symbols(str(elf))[0]
    data_names = set(main_data)
    try:
        all_data = overlay_data(main_data, [str(root / args.ovl_elf_dir / f"{oid}.elf") for oid in ovl_ids], gen_syms.named_data(root))
        # the overlays' second link names (config/link_aliases.us.txt; gen_syms --aliases gives each its target's slot): overlay code
        # may reference them, main code may not (main links without them on the PS1)
        aliases = root / ALIASES
        if aliases.is_file():
            gen_syms.apply_aliases(all_data, gen_syms.read_alias_file(aliases), set())
    except gen_syms.GenError as e:
        raise SetupError(str(e)) from None
    libc = host_libc_names() if args.libc == "host" else mingw_libc_names(args.binutils or "")
    c = analyse(members, rt_defs, funcs, addrs, tiers, redux_fncov.hle_names(), libc, data_names,
                extra_roots=args.root, entry=args.entry, overlays=overlays, ovl_data_names=set(all_data) - data_names)
    if c.errors:
        print(f"closure: {len(c.errors)} error(s):", file=sys.stderr)
        for e in c.errors:
            print(f"  {e}", file=sys.stderr)
        return 1
    inputs = {"libgame_members": sum(1 for m in members if m[1] == "main"), "main_members": sum(1 for m in members if m[1] == "main"),
              "overlay_members": sum(1 for m in members if m[1] != "main"), "libpcrt_names": len(rt_defs)}
    out = root / args.out
    changed = [write_if_changed(out / "stubs.c", render_stubs(c)), write_if_changed(out / "r4_main.c", render_r4(c)),
               write_if_changed(out / "r4_ovl.c", render_r4_ovl(c)), write_if_changed(out / "closure.json", render_json(c, inputs))]
    ext = {k: len(v) for k, v in sorted(c.externals.items())}
    ov = ""
    if c.ovl:
        ov = (f"; {len(c.ovl)} overlays: {sum(len(o.game) for o in c.ovl.values())} functions "
              f"({sum(1 for o in c.ovl.values() for k in o.kind.values() if k == 'c')} C, {len(c.stubs_ovl)} stubs)")
    print(f"closure: {len(c.game)} game functions ({sum(1 for k in c.kind.values() if k == 'c')} C, {len(c.stubs_asm)} stubs), "
          f"{len(c.stubs_lib)} library stubs, R4 table {len(c.r4)} entries (+{len(c.r4_lib)} library names){ov}; externals {ext}; "
          f"{sum(changed)} of {len(changed)} files rewritten")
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


def members_binutils(raw, segs, ovl_ids, ovl_paths, rt_raw, tools):
    """(members, rt_defs) as generate() builds them with the ELF reader, read through binutils (`--binutils TOOLS`). binutils read files: the
    archives' members go to a scratch directory, one file each (member names repeat). The directory and the tools' @files are managed
    scratch (tools/mml_temp.py: ~/.cache/mml-tmp or MML_TMPDIR, never the system temp dir), removed on success and failure."""
    from mml_temp import scratch
    with scratch("pc") as tmp:
        def extract(tag, items):
            out = []
            for i, (name, data) in enumerate(items):
                path = tmp / f"{tag}{i:05d}_{name}"
                path.write_bytes(data)
                out.append(path)
            return out
        named = [(f"{name} ({seg})", p) for (name, _), seg, p in zip(raw, segs, extract("g", raw))]
        named += [(f"{oid}.o", p) for oid, p in zip(ovl_ids, ovl_paths)]
        objs = parse_objects_binutils(named, tools)
        members = [(name, seg, o) for (name, _), seg, o in zip(raw, segs, objs)]
        members += [(f"{oid}.o", oid, o) for oid, o in zip(ovl_ids, objs[len(raw):])]
        rt_defs = set()
        for o in parse_objects_binutils([(n, p) for (n, _), p in zip(rt_raw, extract("r", rt_raw))], tools):
            rt_defs |= set(o.defs)
    return members, rt_defs


def main(argv=None):
    ap = argparse.ArgumentParser(description="The closure of the PC game binary: stubs, the R4 table, the progress report.")
    ap.add_argument("--build-dir", default="build/pc", help="the PC build tree (libgame.a, libpcrt.a)")
    ap.add_argument("--elf", default="build/us/main.elf", help="the matching build's main ELF")
    ap.add_argument("--ovl-elf-dir", default=None, help="the matching build's overlay directory with <id>.elf and <id>.bin (default: ovl/ next to --elf)")
    ap.add_argument("--out", default="build/pc/closure", help="where stubs.c, r4_main.c, r4_ovl.c and closure.json go")
    ap.add_argument("--entry", default="main_TEXT_START", help="the entry symbol (a marker aliasing the game function main)")
    ap.add_argument("--root", action="append", default=[], help="an extra root function (repeatable)")
    ap.add_argument("--binutils", default=None, metavar="PREFIX",
                    help="read the PC objects through PREFIX + nm/objdump instead of the ELF reader (the Windows build: MinGW's "
                         "`.../x86_64-w64-mingw32-`; an empty PREFIX: the host's)")
    ap.add_argument("--libc", choices=("host", "mingw"), default="host",
                    help="the C library the link resolves to: the host's libc.so.6/libm.so.6 (default) or MinGW-w64's static libraries "
                         "(PREFIX + gcc -print-file-name)")
    ap.add_argument("--rename", action="append", default=[], metavar="OLD=NEW",
                    help="the build compiles with -DOLD=NEW: NEW in the objects is OLD (repeatable; the Windows build's Psy-Q renames)")
    ap.add_argument("--report", action="store_true", help="print the per-rung progress report instead of generating")
    ap.add_argument("--closure", default="build/pc/closure/closure.json", help="report: the closure JSON")
    ap.add_argument("--fncov", default="build/pc/fncov/default.json", help="report: the function-coverage JSON (redux_fncov.py --json)")
    ap.add_argument("--log", default=None, help="report: pc_game's output, for the line about where the last run stopped")
    ap.add_argument("--names", action="store_true", help="report: list every stub of a rung, not the largest --limit")
    ap.add_argument("--limit", type=int, default=20, help="report: stubs listed per rung (default 20)")
    args = ap.parse_args(argv)
    if args.ovl_elf_dir is None:
        args.ovl_elf_dir = (Path(args.elf).parent / "ovl").as_posix()
    try:
        return report(args) if args.report else generate(args)
    except SetupError as e:
        print(f"closure: error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
