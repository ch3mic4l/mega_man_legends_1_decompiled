#!/usr/bin/env python3
"""Per-function diff for the M4 loop: one function, built object vs expected object (docs/PLAN.md section 2.6).

    ninja && .venv/bin/python tools/diff.py func_X

The unit is found from the function name: every unit of `objdiff.json` (LOGO, main, the 44 overlays, 47 in
all) is searched for a defined function symbol of that name in its expected object (`make expected`). The
diff itself is asm-differ's object mode (tools/asm-differ, settings in the repo-root `diff_settings.py`) on
the unlinked objects `build/us/<path>.c.o` (ours) and `expected/us/<path>.c.o` (the original code), so
relocations are compared by symbol: a wrong symbol is a difference, an address-only difference is not.
asm-differ is imported as a module, not run as a command: it does not know where a function ends in an
object that holds many, so each side's disassembly is cut at the size of the function's own symbol. The
`<func>.NON_MATCHING` marker symbol that splat leaves next to an `INCLUDE_ASM`'d function is not code and
never a lookup result.

Relocations are compared by the place they point at, not by the symbol's spelling (tools/reloc_resolve.py): an undefined
symbol through the address the unit's linked ELF gives it, a defined or section symbol as (section, offset), the original's
branches to global `.L<addr>` labels as the plain branches ours are (the linked ELF is used only if Ninja has nothing to do for it,
and only for addresses of the original layout: pinned symbols and symbols named for their address), and the `.rodata` jump tables the function uses
(`jtbl_*`) entry by entry, so a switch function can read MATCH and a wrong table entry or addend cannot.
Without a usable linked ELF (none, stale, or unreadable) the symbols are compared by name only, and the verdict says so:
`diff: func_X (main/game) (by name): MATCH`. In the scratch modes below a stale linked ELF is an error instead (exit 2:
run `nice ninja -j16 <elf>` or `make`, or pass `--by-name` to go on by name); nothing is built either way.

Output is plain text without colour unless asked. The last line is the verdict:
    diff: func_X (main/game): MATCH
    diff: func_X (main/game): 7 differing lines (score 1200)
    diff: func_X (st05/title_intro_raid_scenes) (nonmatching, by name): 20 differing lines (score 3000)
A by-address verdict carries no tag; the tags `nonmatching` and `by name` go in one parenthesis before the colon.
The listing shows only the differing lines with 3 lines of context around them (`...` for the rest).
Exit status: 0 match, 1 difference, 2 usage or lookup error (unknown or ambiguous name, missing or stale
object, a stale linked ELF in -G / --nonmatching without --by-name, asm-differ failure).

By default nothing is built: run `ninja` first (or pass -m). Whether an object is current is asked of Ninja
itself (`ninja -n`, a dry run that executes nothing): it knows the recorded depfiles, so an edited header,
`.inc` or `INCLUDE_ASM` `.s` counts, not just the C file. A built object with work pending (or an expected
object that `make expected` would rebuild) is an error, so a forgotten `ninja` cannot pass as "no difference".
Every instruction inside the function's symbol extent counts, trailing `nop`s too, and a size difference of
the two function symbols is a difference in its own right.

`-G N` (or `--g N`) compiles the function's C file at that -G instead (the unit's own pipeline, `configure.cc_stages`,
in a scratch directory: the build is neither read nor touched) and diffs that object against the expected one. It is
for a main function that will not match at the provisional -G32: `diff.py func_X -G 64` (docs/compiler.md, "-G for the
main EXE"). The verdict names it: `diff: func_X (main/game) at -G64: MATCH`. The whole file is compiled, so the file
must build; not with --watch or -m.

`--nonmatching` does the same with `-DNON_MATCHING` defined (the non-matching tree's compile of the file, so a
FUNCTIONAL function is its C, not its `INCLUDE_ASM`): how far a FUNCTIONAL function is from matching. Combinable
with -G N. The verdict names it: `diff: func_X (main/game) (nonmatching): MATCH`.

Usage: diff.py FUNC [--unit NAME] [-G N] [--nonmatching] [--by-name] [-m] [-v] [--full] [--context N] [--width N] [--color] [--watch]
  --unit NAME   choose the unit when several have FUNC (NAME as in objdiff.json, e.g. main/game)
  -G N, --g N   compile at -G N instead of the unit's own (one command, no build)
  --nonmatching compile with -DNON_MATCHING instead of the build's object (one command, no build)
  --by-name     with -G N / --nonmatching: run even if the linked ELF is stale (symbols compared by name)
  -m            run `ninja <built object>` first
  -v            also print the listing when the function matches (implies --full)
  --full        print every line of the function, not just the differences
  --context N   lines of context around a difference (default 3)
  --width N     column width of the two-column listing (default 50, asm-differ's)
  --color       ANSI colour in the listing
  --watch       interactive asm-differ (pager, rebuilds with ninja on source changes); its exit status is not ours
"""
import argparse
import contextlib
import functools
import io
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from elftools.elf.elffile import ELFFile

import reloc_resolve

ROOT = Path(__file__).resolve().parents[1]
ASM_DIFFER = Path("tools/asm-differ/diff.py")
MARKER = ".NON_MATCHING"
OFFSET_RE = re.compile(r"\s*([0-9a-f]+)[: ]")

MATCH, DIFFERENT, ERROR = 0, 1, 2
TABLE_ENTRY_SCORE = 5  # score of a differing jump-table entry (asm-differ scores a differing instruction 5 too)


class DiffError(Exception):
    """Usage or lookup error: exit status 2."""


# --- finding the unit ------------------------------------------------------------------------------

def load_units(root):
    """The units of objdiff.json: dicts with name, base (built object), target (expected object), source."""
    path = Path(root) / "objdiff.json"
    if not path.is_file():
        raise DiffError(f"{path} not found: run `make` (configure.py writes it)")
    units = []
    for u in json.loads(path.read_text())["units"]:
        units.append({
            "name": u["name"],
            "base": u["base_path"],
            "target": u["target_path"],
            "source": u.get("metadata", {}).get("source_path"),
        })
    return units


def function_table(path):
    """{name: (offset, size)} of the functions defined in an ELF object, without splat's `.NON_MATCHING`
    marker symbols. A symbol without a size runs up to the next function (or the end of the section)."""
    with open(path, "rb") as f:
        elf = ELFFile(f)
        symtab = elf.get_section_by_name(".symtab")
        if symtab is None:
            return {}
        funcs = [(s["st_value"], s["st_size"], s.name, s["st_shndx"]) for s in symtab.iter_symbols()
                 if s["st_info"]["type"] == "STT_FUNC" and s["st_shndx"] != "SHN_UNDEF"
                 and s.name and not s.name.endswith(MARKER)]
        text = elf.get_section_by_name(".text")
        text_end = text["sh_size"] if text is not None else 0
        starts = sorted({v for v, _, _, _ in funcs})
        table = {}
        for value, size, name, _ in funcs:
            if not size:
                size = next((v for v in starts if v > value), text_end) - value
            table[name] = (value, size)
        return table


def function_symbols(path):
    return set(function_table(path))


def alias_extents(built, expected):
    """The expected object's function table with dual entries laid out as the C lays them out ([M42], include/entryalias.h).
    The split gave each second entry its own symbol; with a PS1_ENTRY_ALIAS line the C functions cover those bytes and the entry
    is an alias symbol inside them, so a function is compared over what its C emits. The lines are read off the built object
    itself (a function symbol that starts inside another one is an alias), so every caller's scratch object works alike:
      form (i)   the alias ends inside its owner: the owner's expected extent grows to the alias's end (a 268 B host against
                 268 B, not the split's 208);
      form (ii)  the alias runs past its owner's end: the owner's extent grows by the prefix it shares with the alias, and the
                 function that starts at the owner's end (the target, which the split has no symbol for) is the rest of the alias.
    `built` and `expected` are `function_table` results; names missing on the expected side change nothing."""
    table = dict(expected)
    for alias, (a_start, a_size) in built.items():
        for owner, (o_start, o_size) in built.items():
            if not o_start < a_start < o_start + o_size or owner not in table:
                continue
            start, size = table[owner]
            offset = a_start - o_start
            if a_start + a_size <= o_start + o_size:             # form (i)
                table[owner] = (start, max(size, offset + a_size))
                continue
            prefix = o_size - offset                             # form (ii): the owner's words the alias starts with
            table[owner] = (start, max(size, o_size))
            if alias in expected:
                for target, (t_start, t_size) in built.items():
                    if t_start == o_start + o_size and target != alias and target not in expected:
                        table[target] = (expected[alias][0] + prefix, a_size - prefix)
    return table


def find_units(root, func, units):
    """Units whose expected object defines `func`. Units without an expected object are skipped, but if no
    unit has an expected object at all that is an error (`make expected` was not run)."""
    found = []
    seen = 0
    for u in units:
        target = Path(root) / u["target"]
        if not target.is_file():
            continue
        seen += 1
        if has_function(root, u, func):
            found.append(u)
    if not seen:
        raise DiffError("no expected objects: run `make expected`")
    return found


def has_function(root, unit, func):
    """True if the unit's expected object has `func`, or (a [M42] FORWARD target, which the split never named) the built object
    has it and `alias_extents` gives it a place on the expected side."""
    target = Path(root) / unit["target"]
    if func in function_symbols(target):
        return True
    base = Path(root) / unit["base"] if unit.get("base") else None
    if base is None or not base.is_file():
        return False
    built = function_table(base)
    return func in built and func in alias_extents(built, function_table(target))


def resolve(root, func, unit_name=None):
    """The one unit that has `func` (or the one named `unit_name`, which must have it)."""
    units = load_units(root)
    if unit_name is not None:
        chosen = [u for u in units if u["name"] == unit_name]
        if not chosen:
            raise DiffError(f"no unit named {unit_name!r} in objdiff.json")
        target = Path(root) / chosen[0]["target"]
        if not target.is_file():
            raise DiffError(f"{target} is missing: run `make expected`")
        if not has_function(root, chosen[0], func):
            raise DiffError(f"unit {unit_name} has no function {func}")
        return chosen[0]
    found = find_units(root, func, units)
    if not found:
        raise DiffError(f"no unit has a function named {func}")
    if len(found) > 1:
        names = ", ".join(u["name"] for u in found)
        raise DiffError(f"{func} is in {len(found)} units: {names}; choose one with --unit")
    return found[0]


# --- the objects -----------------------------------------------------------------------------------

def ninja_dirty(root, target):
    """True if Ninja would run something to bring `target` up to date. `ninja -n` executes nothing and honours
    the recorded dependencies (`.ninja_deps` and the depfiles: headers, `.inc`, `INCLUDE_ASM` `.s` files)."""
    try:
        r = subprocess.run(["ninja", "-n", target], cwd=root, capture_output=True, text=True)
    except FileNotFoundError:
        raise DiffError("ninja not found: run `make setup` / install ninja") from None
    if r.returncode:
        raise DiffError(f"`ninja -n {target}` failed: {(r.stderr or r.stdout).strip()}")
    return "no work to do" not in r.stdout


def check_objects(root, unit, make, built=True):
    """Paths of (built, expected). Builds the built one first with `make`; refuses a missing or stale one.
    `built=False` (diff.py -G: the object comes from a scratch compile) checks the expected one only."""
    root = Path(root)
    base, target = root / unit["base"], root / unit["target"]
    if not (root / "build.ninja").is_file():
        raise DiffError("build.ninja not found: run `make` (configure.py writes it)")
    if make:
        r = subprocess.run(["ninja", unit["base"]], cwd=root)
        if r.returncode:
            raise DiffError(f"ninja {unit['base']} failed")
    if not target.is_file():
        raise DiffError(f"{unit['target']} is missing: run `make expected`")
    if not built:
        if ninja_dirty(root, unit["target"]):
            raise DiffError(f"{unit['target']} is out of date: run `make expected`")
        return base, target
    if not base.is_file():
        raise DiffError(f"{unit['base']} is missing: run `ninja` (or pass -m)")
    if ninja_dirty(root, unit["base"]):
        raise DiffError(f"{unit['base']} is out of date (ninja has work to do for it: {unit['source']} or a "
                        "header/.inc/.s it uses changed): run `ninja` (or pass -m)")
    # The expected object is stale if its inputs (splat yaml, symbol files, the original binary) changed
    # since `make expected`. A stale one would make the comparison meaningless (a false MATCH or a false
    # difference), and it costs nothing to ask, so this is an error too, not a warning.
    if ninja_dirty(root, unit["target"]):
        raise DiffError(f"{unit['target']} is out of date: run `make expected`")
    return base, target


# --- asm-differ ------------------------------------------------------------------------------------

@functools.lru_cache(maxsize=None)
def load_asm_differ(root):
    """tools/asm-differ/diff.py as a module (named asm_differ: it is not this file). Its settings come from
    `diff_settings.py` in the project root."""
    import importlib.util
    root = str(root)
    if root not in sys.path:
        sys.path.insert(0, root)
    spec = importlib.util.spec_from_file_location("asm_differ", Path(root) / ASM_DIFFER)
    mod = importlib.util.module_from_spec(spec)
    sys.modules["asm_differ"] = mod
    spec.loader.exec_module(mod)
    # do_diff() drops trailing nops from both sides before scoring, which would hide a missing or an extra
    # one inside the function. trim_dump() already ends each side at the function's own symbol size.
    mod.trim_nops = lambda lines, arch: lines
    return mod


def trim_dump(dump, start, size, from_label=False):
    """The lines of an asm-differ object dump (which runs from the function's label to the end of the
    section) that belong to the function at [start, start+size): everything before the first line at or past
    the end. Instruction, relocation and label lines all begin with their offset in hex. `from_label`: the dump
    starts at an earlier label (a [M42] FORWARD target has none of its own on the expected side), so the lines
    before `start` are dropped too."""
    end = start + size
    out = []
    for line in dump.split("\n"):
        m = OFFSET_RE.match(line)
        if m and int(m.group(1), 16) >= end:
            break
        if from_label and m and int(m.group(1), 16) < start:
            continue
        out.append(line)
    return "\n".join(out)


def linked_elf_path(root, unit):
    """Where the unit's linked ELF is built (build/us/main.elf, logo.elf, ovl/<id>.elf), whether or not it exists yet;
    None for a base path of another shape."""
    parts = Path(unit["base"]).parts
    if len(parts) < 4:
        return None
    build = Path(root, *parts[:2])
    return build / "ovl" / f"{parts[3]}.elf" if parts[2] == "ovl" else build / f"{parts[2]}.elf"


def linked_elf(root, unit):
    """The linked ELF of the unit's executable or overlay in the build tree (build/us/main.elf, logo.elf,
    ovl/<id>.elf), which gives the addresses of the symbols an object only names; None if there is none."""
    elf = linked_elf_path(root, unit)
    return elf if elf is not None and elf.is_file() else None


def current_linked_elf(root, unit):
    """`linked_elf`, but only if Ninja has nothing to do for it: an ELF older than the objects it links (or than the
    linker scripts) would give addresses of an earlier build, and a literal-versus-symbol comparison against them could
    read MATCH falsely. A stale ELF is not used (the symbols are then compared by name, conservatively) and is said so
    on stderr. None if there is no ELF."""
    elf = linked_elf(root, unit)
    if elf is None:
        return None
    rel = Path(elf).relative_to(root).as_posix() if Path(elf).is_absolute() else str(elf)
    if ninja_dirty(root, rel):
        print(f"diff: note: {rel} is out of date (run `ninja`): symbols are compared by name, not by address",
              file=sys.stderr)
        return None
    return elf


def alias_originals(root, link, original):
    """{alias: address} of the second link names (config/link_aliases.us.txt, tools/ovl_symbols.py "Second link names") for an
    overlay's or main's link (main links them too since m7-funcretry1; the logo links without them): each alias at its target's
    original address, from `original` or the address its auto name spells. An alias whose target has neither is left out (compared
    by name)."""
    if link == "logo":
        return {}
    path = Path(root) / "config" / "link_aliases.us.txt"
    if not path.is_file():
        return {}
    import ovl_symbols
    out = {}
    for alias, target in ovl_symbols.read_aliases(path.read_text().splitlines()):
        addr = original.get(target)
        if addr is None:
            m = ovl_symbols.AUTO_NAME_RE.match(target)
            addr = int(m["addr"], 16) if m else None
        if addr is not None:
            out[alias] = addr
    return out


def original_symbols(root, unit):
    """{name: address} of what the project's own symbol definitions say about the unit's link (the original layout's
    addresses): the splat symbol files of the executable or overlay (tools/symfile.py) and the undefined-symbol scripts
    splat wrote next to its ELF. A linked ELF's absolute symbol is an original address only if it is in here with the
    ELF's value (tools/reloc_resolve.py `linked_names`); a failure to read them is said on stderr and gives None, which
    leaves the absolute symbols unresolved (compared by name, conservatively)."""
    elf = linked_elf(root, unit)
    if elf is None:
        return {}
    import symfile
    out = {}
    try:
        link = Path(elf).stem
        out.update({n: a for n, (a, _) in symfile.for_unit(link).items()})
        for suffix in ("undefined_syms_auto", "undefined_funcs_auto"):
            out.update({n: a for n, (a, _) in symfile.load([Path(elf).with_name(f"{link}.{suffix}.txt")]).items()})
        out.update(alias_originals(root, link, out))
    except Exception as e:  # noqa: BLE001  (configure.py / yaml errors: not worth failing a diff over)
        print(f"diff: note: the original symbol definitions of {link} could not be read ({e}): "
              "absolute symbols are compared by name", file=sys.stderr)
        return None
    return out


def readable_elf(elf):
    """True if the linked ELF has a symbol table whose every entry and name can be read, inside the file: the reads
    tools/reloc_resolve.py `linked_names` makes later, done here under the guard. A failure (a truncated or foreign
    file, no `.symtab`, symbol or string table contents past the end of the file, a name outside the string table) is
    said on stderr, and the caller compares by name instead of failing later or resolving nothing under an untagged
    verdict."""
    try:
        with open(elf, "rb") as f:
            size = f.seek(0, 2)
            symtab = ELFFile(f).get_section_by_name(".symtab")
            if symtab is None:
                raise ValueError("no .symtab section")
            strtab = symtab.stringtable  # pyelftools reads past the end of the file as empty bytes, not an error
            for sec in (symtab, strtab):
                if sec["sh_offset"] + sec["sh_size"] > size:
                    raise ValueError(f"section {sec.name or '?'} runs past the end of the file")
            for s in symtab.iter_symbols():  # every entry parsed, every name read (all `linked_names` reads)
                if s["st_name"] >= max(strtab["sh_size"], 1):
                    raise ValueError(f"symbol name offset {s['st_name']:#x} is outside the string table")
                if not isinstance(s.name, str):
                    raise ValueError(f"symbol name at {s['st_name']:#x} is not a string")
    except Exception as e:  # noqa: BLE001  (pyelftools raises several kinds on a bad file)
        print(f"diff: note: {elf} could not be read ({e}): symbols are compared by name, not by address", file=sys.stderr)
        return False
    return True


def stale_elf_error(rel):
    """The refusal of a stale linked ELF in a scratch-compile mode (-G N, --nonmatching)."""
    return DiffError(f"{rel} is out of date (ninja has work to do for it), so its addresses are not this tree's: run "
                     f"`nice ninja -j16 {rel}` or `make` first, or pass --by-name to compare the symbols by name "
                     "(no build is touched here)")


def diff_elf(root, unit, refuse_stale):
    """(elf, original, by_name) for a diff of `unit`: the current linked ELF (None: symbols by name), `original_symbols`,
    and whether the comparison is by name (no ELF, a stale one, an unreadable one, or unreadable symbol definitions).
    `refuse_stale` (-G N, --nonmatching without --by-name) makes a stale ELF a DiffError. `current_linked_elf` is called
    as (root, unit) (the swarm's jtdiff.py replaces it with a private, current link); its stale note is held back until
    the ELF is known not to be refused."""
    note = io.StringIO()
    with contextlib.redirect_stderr(note):
        elf = current_linked_elf(root, unit)
    if elf is None and refuse_stale:
        shared = linked_elf(root, unit)
        if shared is not None:
            raise stale_elf_error(Path(shared).relative_to(root).as_posix() if Path(shared).is_absolute() else str(shared))
    sys.stderr.write(note.getvalue())
    if elf is not None and not readable_elf(elf):
        elf = None
    original = original_symbols(root, unit) if elf else None
    return elf, original, elf is None or original is None


def diff_function(root, func, base, target, context=3, width=None, color=False, elf=None, original=None):
    """(score, differing lines, listing, size) for `func` in the two objects; `size` is None if the two function
    symbols have the same size, else (built, expected). `context` is the number of matching lines kept around
    a difference in the listing; None lists every line. Relocations are compared by the place they point at
    (tools/reloc_resolve.py): `elf` is the linked ELF that gives undefined symbols their addresses (None: by name;
    `original` is `original_symbols`),
    and the `.rodata` jump tables the function uses are compared entry by entry. With a PS1_ENTRY_ALIAS line in the built
    object the expected side's extents follow it (`alias_extents`)."""
    m = load_asm_differ(root)
    argv = ["-o", "-f", str(base), "-F", str(target), "--no-pager", "--max-lines", str(1 << 20),
            "--format", "color" if color else "plain"]
    if width:
        argv += ["--width", str(width)]
    if context is not None:
        argv += ["-U", str(context)]
    try:
        m.main_early()
        args = m.parser.parse_args(argv + [func])
        import diff_settings
        settings = {}
        diff_settings.apply(settings, args)
        project = m.create_project_settings(settings)
        config = m.create_config(args, project)
        _, basecmd, mycmd = m.dump_objfile(func, None, config, project)
        dumps, sizes, ranges = [], [], {}
        resolver = reloc_resolve.Resolver(reloc_resolve.Obj(base), reloc_resolve.Obj(target),
                                          reloc_resolve.linked_names(elf, original) if elf else None)
        tables = {"built": function_table(base)}
        tables["expected"] = alias_extents(tables["built"], function_table(target))
        if func not in tables["expected"]:
            raise DiffError(f"the expected object has no function {func}")
        raw = function_table(target)
        from_label = func not in raw                             # a FORWARD target: no label of its own on the expected side
        if from_label:                                           # dump from the split symbol that holds its first word
            t_start = tables["expected"][func][0]
            holder = [n for n, (s, z) in sorted(raw.items(), key=lambda kv: kv[1]) if s <= t_start < s + z]
            if not holder:
                raise DiffError(f"the expected object has no function holding {func}'s start (0x{t_start:X})")
            basecmd = (basecmd[0], basecmd[1], holder[-1])
        for cmd, path, side in ((basecmd, target, "expected"), (mycmd, base, "built")):
            start, size = tables[side][func]
            sizes.append(size)
            ranges[side] = (start, size)
            dumps.append(reloc_resolve.rewrite_dump(trim_dump(m.run_objdump(cmd, config, project), start, size,
                                                              from_label and side == "expected"),
                                                    side, resolver))
        table_lines = reloc_resolve.jump_table_diffs(resolver, ranges)
        display = m.Display(dumps[0], dumps[1], config)
        listing = display.run_diff()[0]
    except SystemExit as e:  # asm-differ's fail()
        raise DiffError("asm-differ failed") from e
    diff = display.last_diff_output
    n = sum(1 for o in diff.lines if not o.boring and (o.line1 or o.line2))
    size = (sizes[1], sizes[0]) if sizes[0] != sizes[1] else None
    if table_lines:
        n += len(table_lines)
        score = diff.score + TABLE_ENTRY_SCORE * len(table_lines)
        listing += "\n" + "\n".join(table_lines)
    else:
        score = diff.score
    if size:
        listing += f"\nfunction size: built {size[0]} bytes, expected {size[1]} bytes"
    return score, n, listing, size


def verdict(func, unit, score, n, size=None, g=None, nonmatching=False, by_name=False):
    tags = ", ".join(t for t, on in (("nonmatching", nonmatching), ("by name", by_name)) if on)
    at = (f" at -G{g}" if g is not None else "") + (f" ({tags})" if tags else "")
    if not score and not n and not size:
        return MATCH, f"diff: {func} ({unit['name']}){at}: MATCH"
    lines = f"{n} differing line{'s' if n != 1 else ''}" if n else "no differing line"
    if size:
        lines += f", size {size[0]} vs {size[1]} bytes"
    return DIFFERENT, f"diff: {func} ({unit['name']}){at}: {lines} (score {score})"


def compile_at_g(root, unit, g, out, nonmatching=False):
    """The unit's C file compiled at -G`g` (None: the file's own) into `out`, through the unit's own pipeline
    (tools/gprobe.py's compile_c); `nonmatching` adds `-DNON_MATCHING` like the non-matching tree's compile."""
    import gprobe  # puts the repository root on the path
    import configure
    import m2ctx
    if not unit["source"]:
        raise DiffError(f"{unit['name']} has no source path in objdiff.json")
    try:
        comp = m2ctx.unit_compiler(unit["name"], source=unit["source"])
        gprobe.compile_c(root, unit["source"], comp, comp["g"] if g is None else g, out,
                         (configure.NON_MATCHING_DEFINE,) if nonmatching else ())
    except (gprobe.ProbeError, m2ctx.CtxError) as e:
        raise DiffError(str(e)) from e


def watch(root, func, unit):
    """Interactive asm-differ: pager, rebuild with ninja when the source changes."""
    cmd = [sys.executable, str(Path(root) / ASM_DIFFER), "-o", "-m", "-w", "-f", unit["base"],
           "-F", unit["target"], func]
    return subprocess.run(cmd, cwd=root).returncode


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="Diff one function, built vs expected object.")
    ap.add_argument("func")
    ap.add_argument("--unit", help="unit name from objdiff.json (needed if several units have FUNC)")
    ap.add_argument("-G", "--g", type=int, metavar="N", help="compile the file at -G N (scratch object, no build) and diff that")
    ap.add_argument("--nonmatching", action="store_true",
                    help="compile the file with -DNON_MATCHING (scratch object, no build) and diff that; with -G N too")
    ap.add_argument("--by-name", action="store_true",
                    help="with -G N / --nonmatching: run even if the linked ELF is stale (symbols compared by name)")
    ap.add_argument("-m", "--make", action="store_true", help="run ninja on the built object first")
    ap.add_argument("-v", "--verbose", action="store_true", help="print the listing on a match too")
    ap.add_argument("--full", action="store_true", help="list every line, not just the differences")
    ap.add_argument("--context", type=int, default=3, help="lines of context around a difference")
    ap.add_argument("--width", type=int, help="column width of the listing")
    ap.add_argument("--color", action="store_true", help="ANSI colour in the listing")
    ap.add_argument("--watch", action="store_true", help="interactive asm-differ")
    args = ap.parse_args(argv)
    try:
        unit = resolve(root, args.func, args.unit)
        scratch_compile = args.g is not None or args.nonmatching
        if scratch_compile and (args.watch or args.make):
            raise DiffError("-G and --nonmatching compile a scratch object themselves: not with --watch or -m")
        if args.watch:
            return watch(root, args.func, unit)
        with tempfile.TemporaryDirectory(prefix="diff-g-") as scratch:
            if not scratch_compile:
                base, target = check_objects(root, unit, args.make)
                elf, original, by_name = diff_elf(root, unit, refuse_stale=False)
            else:
                target = check_objects(root, unit, False, built=False)[1]
                elf, original, by_name = diff_elf(root, unit, refuse_stale=not args.by_name)  # before the compile
                base = Path(scratch) / "g.o"
                compile_at_g(root, unit, args.g, base, args.nonmatching)
            if args.func not in function_symbols(base):
                raise DiffError(f"{unit['base']} has no function {args.func}: was it renamed or removed from "
                                f"{unit['source']}?")
            score, n, listing, size = diff_function(root, args.func, base, target,
                                            None if args.full or args.verbose else args.context, args.width, args.color,
                                            elf, original)
    except DiffError as e:
        print(f"diff: error: {e}", file=sys.stderr)
        return ERROR
    status, line = verdict(args.func, unit, score, n, size, args.g, args.nonmatching, by_name)
    if status == DIFFERENT or args.verbose:
        print(listing)
    print(line)
    return status


if __name__ == "__main__":
    sys.exit(main())
