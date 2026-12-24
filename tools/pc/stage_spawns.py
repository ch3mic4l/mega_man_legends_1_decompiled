#!/usr/bin/env python3
"""Real spawn points of a stage, for a forged save card (docs/pc-stagecards.md; m7-stagecard1).

A card made with `pc_game --save-stage N` alone keeps the live position of the moment it was made (stage 0's), so Continue puts the player at
stage 0's coordinates inside stage N, mostly over a void. The save holds the player's position and angle (Player_work +0x14 and +0x56, which the
load's unpacker makes the spawn record's), so `pc_game --save-pos X,Y,Z,ANG` with `--save-entry AREA` makes a card that starts where the game
itself puts the player. This tool finds such points in the stage overlays the matching build made (`build/us/ovl/stNN.bin` and `.elf`, byte for
byte the disc's; read at run time, nothing of them is written or committed):

- **spawn**: the stage's own spawn list for an area (the table its `Stg_entry_setup` passes to `Stage_spawn_entry_list`), its kind-0x00 entry for player 0:
  the point the game places the player at when it enters the area by script (`place` set); the angle is the entry's byte +7 times 16.
- **door**: every door entry (`Stg_ent`, 0x18 bytes, the lists of the table `Stg_entry_setup` puts in scratchpad 0x50) of any stage overlay whose
  destination stage byte (+6) is N: its destination area (+7) and its destination point and angle (+0x10..+0x16), where a door transfer puts the
  player. Entries whose destination point is all zero (local doors) are not arrivals.

Candidates are sorted by area, the spawn entry before the doors of the same area, duplicates dropped. Area A must be below the length of the stage's
entry table (the next symbol of the overlay's ELF bounds each table). A stage that no table names a point of (stages 1, 2, 7 and 30) gets one
candidate, marked `fallback`: area 0 at the origin (0, -1, 0), which is no table's.

    stage_spawns.py list N         every candidate of stage N: "K area A x y z ang source"
    stage_spawns.py args N [K]     the pc_game options of candidate K: "--save-entry A --save-pos X,Y,Z,ANG"; K "auto" (the default) is 0, or the
                                   stage's entry in AUTO_PICK (a stage whose first candidate leaves the stage or stops on the PC)
    stage_spawns.py verdict JEV    reads a --jev-log of a Continue run: whether the player stands (docs/pc-stagecards.md, "Verdict")

Exit 0 done, 1 no state line (verdict), 2 usage or setup error (the matching build's overlay or the C file is missing, a candidate out of range).
"""
import argparse
import re
import struct
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import gen_ovl_yaml  # noqa: E402  (the overlays' segment-name table)

BASE = 0x80100000          # every stage overlay's window
NSTAGES = 31               # stages 0..30, overlays st00..st1e
ENT_SIZE = 0x18            # Stg_ent
SPAWN_SIZE = 0x14          # a spawn-list entry (actor_math.c, Stage_spawn_entry_list)

ENT_RE = (re.compile(r"SCRATCHPAD\(0x50\)\) = ([A-Za-z_]\w*)\["), re.compile(r"extra = &([A-Za-z_]\w*)\["))
SPAWN_RE = re.compile(r"Stage_spawn_entry_list\(PS1_P\(\w+, ([A-Za-z_]\w*)\[")
# the default candidate where 0 does not keep the player in the stage (docs/pc-stagecards.md, "Stops"): stage 22's areas 0 and 2 run a scene that
# transfers to stage 19 / 27 within about 1,000 passes, its area 1 stays; stage 24 area 0 reads st18's cursor D_801078B4 while it is 0 (st18
# Stg_step_slot5_vertex_scripts, a NULL host pointer on the PC: SIGSEGV), its area 1 stands
AUTO_PICK = {22: 1, 24: 1}


class SetupError(Exception):
    pass


UNIT_ID = re.compile(r"st[0-9a-f]{2}|shl_[0-9a-f]{2}|support")     # the unit ids tools/inventory.py gives
INVENTORY_KEYS = {"expected", "actual", "units"}
UNIT_KEYS = {"id", "kind", "name", "vram", "size", "sha1", "entry_table", "archives"}


def inventory_ids(path):
    """The unit ids of the overlay inventory (config/overlays.us.yaml, written by tools/inventory.py), in file order. Its YAML forms are those
    of the segment-name table (gen_ovl_yaml.py docstring: one document of block or flow collections with plain or quoted scalars; a duplicate
    key, the merge key `<<` or a non-scalar key at any level, a directive, anchor, alias, explicit tag or block scalar is refused). Its shape: a
    mapping of INVENTORY_KEYS whose `units` is a non-empty list of mappings of UNIT_KEYS, each with an `id` of the form UNIT_ID, no id twice; the
    values this tool does not use (`expected`, `actual`, a unit's other keys) are not checked further. Anything
    else is a SegmentNamesError; an unreadable file is an OSError or a UnicodeDecodeError."""
    where, text = path.name, path.read_text(encoding="utf-8")
    gen_ovl_yaml._check_yaml_events(text, where)
    data = yaml.load(text, Loader=gen_ovl_yaml._UniqueKeyLoader)  # noqa: S506 (a BaseLoader subclass: every scalar is its text)
    bad = gen_ovl_yaml.SegmentNamesError
    if not isinstance(data, dict) or not set(data) <= INVENTORY_KEYS or not isinstance(data.get("units"), list) or not data["units"]:
        raise bad(f"{where}: expected a mapping of {', '.join(sorted(INVENTORY_KEYS))} with a non-empty list `units`")
    ids = []
    for k, unit in enumerate(data["units"]):
        if not isinstance(unit, dict) or not set(unit) <= UNIT_KEYS:
            raise bad(f"{where}: unit #{k} is not a mapping of {', '.join(sorted(UNIT_KEYS))}")
        uid = unit.get("id")
        if not isinstance(uid, str) or not UNIT_ID.fullmatch(uid):
            raise bad(f"{where}: unit #{k}: `{uid}` is not a unit id")
        if uid in ids:
            raise bad(f"{where}: unit #{k}: the id `{uid}` is there twice")
        ids.append(uid)
    return ids


def first_source(root, name):
    """The C file of overlay NAME's first code segment, which holds its Stg_entry_setup: the descriptive name config/ovl_segment_names.yaml
    gives the generated segment `text` (m7-textnames1), else text.c, else the overlay's only C file (m7-filenames1). An unusable table or
    inventory is a SetupError; a tree without the table has no descriptive names of split overlays."""
    folder, table, inventory = root / "src/ovl" / name, root / "config/ovl_segment_names.yaml", root / "config/overlays.us.yaml"
    if table.exists():
        try:
            ids = inventory_ids(inventory)
            if name not in ids:
                raise gen_ovl_yaml.SegmentNamesError(f"{inventory.name}: no unit `{name}`")
            rows = gen_ovl_yaml.load_segment_names(ids, table).get(name, {})
        except (OSError, UnicodeDecodeError, yaml.YAMLError, RecursionError, gen_ovl_yaml.SegmentNamesError) as e:
            raise SetupError(f"{name}: the overlay segment names cannot be read: {e!r}") from None
        if "text" in rows:
            return folder / f"{rows['text']}.c"
    src = folder / "text.c"
    if not src.is_file():
        only = sorted(folder.glob("*.c"))
        if len(only) == 1:
            src = only[0]
    return src


class Overlay:
    """One stage overlay of the matching build: its bytes, its symbol addresses, its two per-area tables."""

    def __init__(self, n, data, syms, ent_table, spawn_table):
        self.n, self.data, self.syms, self.ent_table, self.spawn_table = n, data, sorted(syms), ent_table, spawn_table

    @classmethod
    def load(cls, root, n):
        """stage n's overlay of the matching build (build/us/ovl/stNN.bin, .elf) and its two tables, named in its first source (first_source)"""
        name = f"st{n:02x}"
        binf, elf, src = root / "build/us/ovl" / f"{name}.bin", root / "build/us/ovl" / f"{name}.elf", first_source(root, name)
        for f in (binf, elf, src):
            if not f.is_file():
                raise SetupError(f"{f.relative_to(root)} not found (run `make` for the matching build's overlays)")
        text = src.read_text()
        syms, sym_map = elf_symbol_table(elf)
        return cls(n, binf.read_bytes(), syms,
                   table_symbol(text, ENT_RE, f"{name}: the entry table of Stg_entry_setup", sym_map),
                   table_symbol(text, SPAWN_RE, f"{name}: the spawn-list table of Stg_entry_setup", sym_map))

    def word(self, addr, fmt="<I"):
        return struct.unpack_from(fmt, self.data, addr - BASE)

    def inside(self, addr, size):
        return BASE <= addr and addr + size <= BASE + len(self.data)

    def table(self, addr):
        """the per-area list pointers of the table at addr, up to the next symbol"""
        later = [a for a in self.syms if a > addr]
        if not later:
            raise SetupError(f"st{self.n:02x}: no symbol after the table 0x{addr:08X}")
        count = (min(later) - addr) // 4
        return [self.word(addr + 4 * k)[0] for k in range(count)]

    def entries(self):
        """(area, k, flags, b6, b7, pos, dst) of every Stg_ent of every area"""
        out = []
        for area, p in enumerate(self.table(self.ent_table)):
            k = 0
            while self.inside(p, 2) and self.word(p, "<h")[0] != -1:
                if not self.inside(p, ENT_SIZE):
                    raise SetupError(f"st{self.n:02x}: area {area}: entry list runs out of the overlay")
                flags, _kind, _h4, b6, b7 = struct.unpack_from("<HhhBB", self.data, p - BASE)
                pos = struct.unpack_from("<4h", self.data, p - BASE + 8)
                dst = struct.unpack_from("<4h", self.data, p - BASE + 0x10)
                out.append((area, k, flags, b6, b7, pos, dst))
                p += ENT_SIZE
                k += 1
        return out

    def player_spawns(self):
        """(area, x, y, z, ang) of the kind-0x00 player-0 entry of each area's spawn list"""
        out = []
        for area, p in enumerate(self.table(self.spawn_table)):
            while self.inside(p, 1) and self.word(p, "<b")[0] != -1:
                if not self.inside(p, SPAWN_SIZE):
                    raise SetupError(f"st{self.n:02x}: area {area}: spawn list runs out of the overlay")
                _flag, kind, _sel, player, _h4, _p6, b7, _w8, x, y, z, _pad = struct.unpack_from("<bBBBHBBIhhhh", self.data, p - BASE)
                if kind == 0 and player == 0:
                    out.append((area, x, y, z, b7 << 4))
                p += SPAWN_SIZE
        return out


def elf_symbol_table(path):
    """(sorted symbol values >= BASE, {name: value}) of a 32-bit little-endian ELF's .symtab (read directly: a few ms)."""
    data = Path(path).read_bytes()
    if len(data) < 0x34 or data[:6] != b"\x7fELF\x01\x01":
        raise SetupError(f"{path}: not a 32-bit little-endian ELF")
    shoff, = struct.unpack_from("<I", data, 0x20)
    shentsize, shnum = struct.unpack_from("<HH", data, 0x2E)
    if shentsize < 40 or shoff + shnum * shentsize > len(data):
        raise SetupError(f"{path}: truncated section header table")
    for k in range(shnum):
        sh_type, _flags, _addr, off, size, link, _info, _align, entsize = struct.unpack_from("<IIIIIIIII", data, shoff + k * shentsize + 4)
        if sh_type == 2:                                           # SHT_SYMTAB
            if entsize != 16:
                raise SetupError(f"{path}: invalid .symtab entsize {entsize} (expected 16)")
            if off + size > len(data):
                raise SetupError(f"{path}: truncated .symtab")
            if size % 16 != 0:
                raise SetupError(f"{path}: partial .symtab record (size {size} is not a multiple of 16)")
            strtab = None
            if link:
                if link >= shnum:
                    raise SetupError(f"{path}: invalid .symtab sh_link {link}")
                st_type, _, _, st_off, st_size = struct.unpack_from("<IIIII", data, shoff + link * shentsize + 4)
                if st_type != 3 or st_off + st_size > len(data):   # SHT_STRTAB
                    raise SetupError(f"{path}: invalid .strtab section {link}")
                strtab = data[st_off:st_off + st_size]
            values, by_name, conflicts = set(), {}, {}
            for i in range(size // entsize):
                st_name, st_value = struct.unpack_from("<II", data, off + i * entsize)
                if st_value >= BASE:
                    values.add(st_value)
                if st_name:
                    if strtab is None:
                        raise SetupError(f"{path}: symbol has st_name={st_name} without .strtab")
                    if st_name >= len(strtab):
                        raise SetupError(f"{path}: st_name {st_name} past .strtab")
                    end = strtab.find(b"\0", st_name)
                    if end < 0:
                        raise SetupError(f"{path}: unterminated symbol name at {st_name}")
                    sname = strtab[st_name:end].decode("ascii", "replace")
                    if st_value >= BASE:
                        if sname in by_name and by_name[sname] != st_value:
                            conflicts[sname] = (by_name[sname], st_value)
                        else:
                            by_name[sname] = st_value
            for sname, (a, b) in conflicts.items():
                by_name[sname] = (a, b)
            return sorted(values), by_name
    raise SetupError(f"{path}: no symbol table")


def elf_symbols(path):
    """the symbol values at or above BASE of a 32-bit little-endian ELF's .symtab (read directly: a few ms, where a symbol walk takes seconds)"""
    return elf_symbol_table(path)[0]


def table_symbol(text, patterns, what, sym_map=None):
    if not isinstance(patterns, tuple):
        patterns = (patterns,)
    found = {m for pat in patterns for m in pat.findall(text)}
    if len(found) != 1:
        raise SetupError(f"{what}: {len(found)} candidates in the C ({', '.join(sorted(found)) or 'none'}), need one")
    name = found.pop()
    if sym_map is not None:
        if name not in sym_map:
            raise SetupError(f"{what}: symbol {name!r} is not in the overlay ELF")
        val = sym_map[name]
        if isinstance(val, tuple):
            raise SetupError(f"{what}: symbol {name!r} has multiple addresses in the overlay ELF (0x{val[0]:08X}, 0x{val[1]:08X})")
        return val
    if re.fullmatch(r"D_[0-9A-F]{8}", name):
        return int(name[2:], 16)
    raise SetupError(f"{what}: symbol {name!r} needs an ELF symbol table to resolve")


def candidates(root, n, overlays=None):
    """the spawn candidates of stage n: dicts with area, x, y, z, ang, source"""
    if not 0 <= n < NSTAGES:
        raise SetupError(f"stage {n} is not 0..{NSTAGES - 1}")
    ovl = overlays if overlays is not None else {}

    def get(m):
        if m not in ovl:
            ovl[m] = Overlay.load(root, m)
        return ovl[m]

    own = get(n)
    nareas = min(len(own.table(own.ent_table)), len(own.table(own.spawn_table)))
    found = []
    for area, x, y, z, ang in own.player_spawns():
        found.append((area, 0, x, y, z, ang, f"spawn st{n:02x} area {area}"))
    for m in range(NSTAGES):
        for area, k, flags, b6, b7, _pos, dst in get(m).entries():
            if b6 == n and any(dst):
                found.append((b7, 1, dst[0], dst[1], dst[2], dst[3] & 0xFFFF, f"door st{m:02x} area {area} #{k} (flags 0x{flags:04X})"))
    out, seen = [], set()
    for area, _order, x, y, z, ang, source in sorted(found, key=lambda c: (c[0], c[1])):
        key = (area, x, y, z, ang)
        if area >= nareas or key in seen:
            continue
        seen.add(key)
        out.append({"area": area, "x": x, "y": y, "z": z, "ang": ang if ang < 0x8000 else ang - 0x10000, "source": source})
    if not out:
        out.append({"area": 0, "x": 0, "y": -1, "z": 0, "ang": 0, "source": "fallback: area 0 at the origin (no table names a point of this stage)"})
    return out


STATE_RE = re.compile(r"^S pass=(\d+) .*?stage=(-?\d+) win=(\d+) x=(-?\d+) y=(-?\d+) z=(-?\d+) .*?gmode=(\d+)")
END_RE = re.compile(r"^end pass=(\d+) .*?stage=(-?\d+) win=(\d+) x=(-?\d+) y=(-?\d+) z=(-?\d+) .*?gmode=(\d+)")
STAND_SPAN = 64            # the last half's y range that still counts as standing (a step, a slope; a fall moves thousands)


def verdict(lines):
    """the samples (pass, stage, window, x, y, z, game state) of a --jev-log, and a one-line verdict"""
    samples = []
    for line in lines:
        m = STATE_RE.search(line) or END_RE.search(line)
        if m:
            samples.append(tuple(int(v) for v in m.groups()))
    if not samples:
        return samples, "no state line"
    last = samples[-1]
    play = [s for s in samples if s[6] == 3 and s[1] == last[1]]   # main state 3 (the play state) in the run's last stage
    where = f"stage {last[1]} window 0x{last[2]:08X} at ({last[3]},{last[4]},{last[5]}) state {last[6]}"
    if len(play) < 4:
        return samples, f"NOT IN PLAY ({len(play)} play samples of {len(samples)}): {where}"
    tail = play[len(play) // 2:]
    ys = [s[4] for s in tail]
    span = max(ys) - min(ys)
    moved = max(abs(tail[-1][3] - tail[0][3]), abs(tail[-1][5] - tail[0][5]))
    if span <= STAND_SPAN:
        gone = next((x for x in samples if x[0] > play[-1][0]), None)
        left = "" if last[6] == 3 or gone is None else f"; then left play: state {gone[6]} from pass {gone[0]} (9: game over)"
        return samples, f"STANDS (y {min(ys)}..{max(ys)} over the last {len(tail)} play samples, xz moved {moved}){left}: {where}"
    return samples, f"FALLS (y {min(ys)}..{max(ys)} over the last {len(tail)} play samples): {where}"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list")
    p.add_argument("stage", type=int)
    p = sub.add_parser("args")
    p.add_argument("stage", type=int)
    p.add_argument("pick", nargs="?", default="auto")
    p = sub.add_parser("verdict")
    p.add_argument("jevlog")
    a = ap.parse_args(argv)
    try:
        if a.cmd == "verdict":
            try:
                lines = Path(a.jevlog).read_text(errors="replace").splitlines()
            except OSError as e:
                raise SetupError(f"{a.jevlog}: {e.strerror}")
            samples, text = verdict(lines)
            print(text)
            return 0 if samples else 1
        cands = candidates(ROOT, a.stage)
    except SetupError as e:
        print(f"stage_spawns: error: {e}", file=sys.stderr)
        return 2
    if a.cmd == "list":
        for k, c in enumerate(cands):
            print(f"{k} area {c['area']} {c['x']} {c['y']} {c['z']} {c['ang']} {c['source']}")
        return 0
    pick = AUTO_PICK.get(a.stage, 0) if a.pick == "auto" else int(a.pick) if a.pick.isdigit() else -1
    if not 0 <= pick < len(cands):
        print(f"stage_spawns: stage {a.stage}: no candidate {a.pick} (it has {len(cands)}: 0..{len(cands) - 1} or auto)", file=sys.stderr)
        return 2
    c = cands[pick]
    print(f"--save-entry {c['area']} --save-pos {c['x']},{c['y']},{c['z']},{c['ang']}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
