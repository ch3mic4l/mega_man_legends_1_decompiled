"""splat symbol files (`config/symbols.<ver>.*.txt`) as the tools read them.

A line is `name = 0x8XXXXXXX; // type:func size:0x..`; a line that starts with `//` is a comment. The names a link
unit knows are the files its splat yaml lists under `symbol_addrs_path` (the Psy-Q file, then the game's own; an
overlay's yaml lists main's two as well), so one lookup per link unit (`main`, `logo`, `st05`, ...) answers for a
function of any of its C files. tools/decompile.py (a name of unknown type that is a function) and
tools/permute.py (the address of a named function) use it.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))            # configure.py

LINE = re.compile(r"^\s*(?P<name>\w+)\s*=\s*(?P<addr>0[xX][0-9A-Fa-f]+)\s*;(?P<rest>.*)$")


def parse(text):
    """{name: (address, is_function)} of one symbol file's text; a later line for a name wins."""
    out = {}
    for line in text.splitlines():
        m = LINE.match(line)
        if m:
            out[m["name"]] = (int(m["addr"], 16), re.search(r"\btype:func\b", m["rest"]) is not None)
    return out


def load(paths):
    """`parse` of each existing file in `paths`, merged in order (a later file wins)."""
    out = {}
    for p in paths:
        p = Path(p)
        if p.is_file():
            out.update(parse(p.read_text()))
    return out


def unit_files(link, version="us"):
    """The symbol files of link unit `link`, in splat's order; [] if the unit is not in config/units.<version>.yaml."""
    import configure
    units = configure.load_units(version)
    if link not in units:
        return []
    _, base, opts = configure.splat_inputs(units[link]["splat"])
    syms = opts.get("symbol_addrs_path", [])
    return [base / s for s in ([syms] if isinstance(syms, str) else syms)]


def for_unit(link, version="us"):
    """{name: (address, is_function)} of everything link unit `link` names."""
    return load(unit_files(link, version))


def functions(syms):
    """{name: address} of the `type:func` entries of `load`'s result."""
    return {n: a for n, (a, is_func) in syms.items() if is_func}


def data_names(root=ROOT):
    """The data names of every symbols file of the game (`config/symbols.us.*.txt` but the Psy-Q lists): an entry without `type:func`. A
    global that was named (docs/naming.md) is no longer `D_<ADDR>`, so a tool that picks data symbols by that prefix asks this set too."""
    out = set()
    for p in sorted(Path(root).glob("config/symbols.*.txt")):
        if "psyq" not in p.name:
            out |= {n for n, (_, is_func) in parse(p.read_text()).items() if not is_func}
    return out


def jump_tables(root, link):
    """The names the symbols files visible to link unit `link` (`unit_files`: its own, and the ones it links against, e.g. main's for an overlay)
    list as jump tables (`type:jtbl`): the one explicit provenance of a table whose name says nothing. The files are read under `root`. A
    same-named entry of an unrelated unit (another overlay, LOGO) is no provenance for this unit's datum, so it is not looked at. An unknown
    unit has none."""
    import os
    import configure
    out = set()
    for p in unit_files(link):
        p = Path(root) / os.path.relpath(p, configure.ROOT)
        if p.is_file():
            out |= {m["name"] for l in p.read_text().splitlines() if (m := LINE.match(l)) and re.search(r"\btype:jtbl\b", m["rest"])}
    return out
