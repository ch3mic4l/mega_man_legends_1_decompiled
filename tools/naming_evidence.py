#!/usr/bin/env python3
"""Acceptance evidence for a data-naming range (m7-namepass44fix1, review findings 1 and 3).

Prints counts, offsets and verdicts only: never game bytes.

  naming_evidence.py BASE TIP [--elf-dir build/us/ovl]

Sections (each ends in one `<section>: ...` result line):
  map-back   every file BASE..TIP changed outside docs/ is identifier-only: the TIP text with each
             new name put back to its `D_<ADDR>` equals the BASE text (config/symbols files: the
             TIP lines minus the added `name = addr;` rows equal the BASE lines).
  baseline   no old (`D_`) or new name of the range in a config/lint_baseline/ body at BASE or TIP.
  cite       every `path:line` (and following `:line`) cited by a naming row the range added exists
             at TIP and that line holds a backticked identifier of the row.
  extent     per renamed datum, from the linked ELF of TIP's build: section, backing interval to
             the next label, the labels at the same address (aliases), the words of the overlay
             that point strictly inside the interval (interior references) and, for a table of
             words, how many words are overlay code addresses or overlay data addresses.
  walk       the two st02 start-scene streams walked by their readers' rules (Camera_step_scene_script
             for the camera commands, Scene_step_script_record / Stg_scene_step_start for the cues).
"""
import argparse
import os
import re
import struct
import subprocess
import sys

from elftools.elf.elffile import ELFFile

SYMFILE = re.compile(r"^config/symbols\.us\.(?:ovl\.(\w+)|(main))\.txt$")
SYMLINE = re.compile(r"^(\w+) = 0x([0-9A-Fa-f]{8});")


def git(*args):
    return subprocess.run(["git", *args], check=True, capture_output=True, text=True).stdout


def show(rev, path):
    r = subprocess.run(["git", "show", f"{rev}:{path}"], capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else None


def rename_map(base, tip):
    """new name -> (unit, address, old name) from the symbol lines the range added."""
    out = {}
    for path in git("diff", "--name-only", base, tip).split():
        m = SYMFILE.match(path)
        if not m:
            continue
        unit = m.group(1) or "main"
        old = {l.split(" =")[0] for l in (show(base, path) or "").splitlines() if SYMLINE.match(l)}
        for line in show(tip, path).splitlines():
            s = SYMLINE.match(line)
            if s and s.group(1) not in old:
                addr = int(s.group(2), 16)
                out[s.group(1)] = (unit, addr, f"D_{addr:08X}")
    return out


def map_back(base, tip, names):
    bad = 0
    files = [p for p in git("diff", "--name-only", base, tip).split() if not p.startswith("docs/")]
    pat = re.compile(r"\b(" + "|".join(sorted(map(re.escape, names), key=len, reverse=True)) + r")\b")
    for path in files:
        b, t = show(base, path), show(tip, path)
        if SYMFILE.match(path):
            tl = [l for l in t.splitlines() if not (SYMLINE.match(l) and l.split(" =")[0] in names)]
            ok = tl == b.splitlines()
        else:
            ok = b is not None and t is not None and pat.sub(lambda m: names[m.group(1)][2], t) == b
        print(f"map-back: {path}: {'identical' if ok else 'DIFFERS'}")
        bad += not ok
    print(f"map-back: {len(files)} file(s), {bad} differ")
    return bad


def baseline(base, tip, names):
    words = set(names) | {v[2] for v in names.values()}
    hits = 0
    for rev in (base, tip):
        for path in git("ls-tree", "-r", "--name-only", rev, "config/lint_baseline/").split():
            text = show(rev, path) or ""
            found = sorted(w for w in words if re.search(r"\b" + re.escape(w) + r"\b", text))
            for w in found:
                print(f"baseline: {rev[:10]} {path}: {w}")
            hits += len(found)
    print(f"baseline: {hits} hit(s) at BASE and TIP")
    return hits


def cite(base, tip, names):
    rows = [l[1:] for l in git("diff", base, tip, "--", "docs/naming/").splitlines()
            if l.startswith("+|") and any(f"`{n}`" in l for n in names)]
    miss = total = 0
    cache = {}
    for row in rows:
        idents = set(re.findall(r"`([A-Za-z_]\w*)", row))
        for m in re.finditer(r"`(src/[\w./-]+|include/[\w./-]+):(\d+)[^`]*`((?:,\s*`:\d+`)*)", row):
            path, lines = m.group(1), [int(m.group(2))] + [int(x) for x in re.findall(r":(\d+)", m.group(3))]
            if path not in cache:
                cache[path] = (show(tip, path) or "").splitlines()
            text = cache[path]
            for n in lines:
                total += 1
                line = text[n - 1] if 0 < n <= len(text) else None
                ok = line is not None and any(re.search(r"\b" + re.escape(i) + r"\b", line) for i in idents)
                if not ok:
                    miss += 1
                    print(f"cite: MISS {path}:{n} ({row.split('|')[2].strip()[:60]}): line holds no identifier of the row"
                          f"{' (the line does not exist)' if line is None else ''}")
    print(f"cite: {len(rows)} row(s), {total} citation(s), {miss} miss(es)")
    return miss


class Image:
    def __init__(self, path):
        self.f = open(path, "rb")
        self.elf = ELFFile(self.f)
        self.secs = [s for s in self.elf.iter_sections()
                     if s["sh_flags"] & 2 and s["sh_size"] and s["sh_type"] != "SHT_NOBITS"]
        self.bss = [s for s in self.elf.iter_sections() if s["sh_flags"] & 2 and s["sh_type"] == "SHT_NOBITS"]
        self.text = [s for s in self.secs if s["sh_flags"] & 4]
        self.data = [s for s in self.secs if not s["sh_flags"] & 4]
        self.labels = {}
        for sym in self.elf.get_section_by_name(".symtab").iter_symbols():
            if sym.name and sym["st_shndx"] not in ("SHN_UNDEF", "SHN_ABS") and sym["st_value"] >= 0x80000000:
                self.labels.setdefault(sym["st_value"], set()).add(sym.name)
        self.addrs = sorted(self.labels)

    def sec(self, addr, pool=None):
        for s in pool or (self.secs + self.bss):
            if s["sh_addr"] <= addr < s["sh_addr"] + s["sh_size"]:
                return s
        return None

    def words(self, s):
        d = s.data()
        return [(s["sh_addr"] + i, struct.unpack_from("<I", d, i)[0]) for i in range(0, len(d) - 3, 4)]

    def read(self, addr, n):
        s = self.sec(addr, self.secs)
        off = addr - s["sh_addr"]
        return s.data()[off:off + n]

    def is_code(self, v):
        return self.sec(v, self.text) is not None

    def is_data(self, v):
        return self.sec(v, self.data + self.bss) is not None

    def load_main(self, path):
        """main's code sections, so a table word can be classed as a main handler address."""
        self.main_text = []
        if os.path.exists(path):
            with open(path, "rb") as f:
                e = ELFFile(f)
                self.main_text = [(s["sh_addr"], s["sh_addr"] + s["sh_size"]) for s in e.iter_sections()
                                  if s["sh_flags"] & 4 and s["sh_size"]]

    def is_main_code(self, v):
        return any(a <= v < b for a, b in getattr(self, "main_text", []))


def extent(img, unit, names):
    allwords = [w for s in img.secs for w in img.words(s)]
    for new, (u, addr, old) in sorted(names.items(), key=lambda kv: kv[1][1]):
        if u != unit:
            continue
        s = img.sec(addr)
        if s is None:
            print(f"extent: {new}: 0x{addr:08X} in no section")
            continue
        end = s["sh_addr"] + s["sh_size"]
        nxt = next((a for a in img.addrs if addr < a < end), end)
        size = nxt - addr
        alias = sorted(img.labels.get(addr, set()) - {new, old})
        inner = sum(1 for _, v in allwords if addr < v < nxt)
        line = f"extent: {new} 0x{addr:08X} {s.name} [0x{addr:08X}, 0x{nxt:08X}) {size} B; aliases {alias or 'none'}; interior refs {inner}"
        if s["sh_type"] != "SHT_NOBITS" and size % 4 == 0 and addr % 4 == 0 and size:
            ws = struct.unpack(f"<{size // 4}I", img.read(addr, size))
            line += (f"; words {len(ws)}: zero {ws.count(0)}, overlay code {sum(map(img.is_code, ws))}, "
                     f"main code {sum(map(img.is_main_code, ws))}, overlay data {sum(map(img.is_data, ws))}")
        print(line)


CAMERA_LEN = {**{o: 4 for o in (0, 1, 2, 3, 4, 5, 6, 0x20, 0x21, 0x22)}, **{o: 16 for o in range(0x10, 0x17)}}


def walk_camera(img, a0, nxt):
    """Walk the camera command stream at A0 by Camera_step_scene_script's rules, inside [A0, NXT) (NXT = the next label).
    Returns (ok, text). ok is True only when a 0xFF terminal word was read inside the interval; an unknown opcode (the reader
    spins on it), a command that would reach past NXT, or no terminal word before NXT is a failure."""
    a, n, hist = a0, 0, {}
    while True:
        if a + 4 > nxt:
            return False, f"walk: camera: FAIL no 0xFF end marker before the next label (+0x{nxt - a0:X}) after {n} command(s)"
        w = struct.unpack("<I", img.read(a, 4))[0]
        op = w >> 24
        if a == a0 and w == 0xFFFFFFFF:
            return False, "walk: camera: FAIL first word is the stop word -1 (no commands)"
        if op == 0xFF:
            break
        if op not in CAMERA_LEN:
            return False, f"walk: camera: FAIL unknown opcode class 0x{op:02X} at +0x{a - a0:X} after {n} command(s) (the reader spins on it)"
        if a + CAMERA_LEN[op] > nxt:
            return False, (f"walk: camera: FAIL command 0x{op:02X} at +0x{a - a0:X} ({CAMERA_LEN[op]} B) is truncated by the next label "
                           f"(+0x{nxt - a0:X})")
        hist[op] = hist.get(op, 0) + 1
        n += 1
        a += CAMERA_LEN[op]
    end = a + 4
    kinds = ", ".join(f"0x{k:02X}x{v}" for k, v in sorted(hist.items()))
    return True, (f"walk: camera: {n} command(s) before the 0xFF end marker at +0x{a - a0:X}; walk covers [0x{a0:08X}, 0x{end:08X}) "
                  f"{end - a0} B; backing to next label {nxt - a0} B; "
                  f"{'whole backing interval' if end == nxt else 'GAP ' + str(nxt - end) + ' B'}; opcode classes {kinds}")


def walk_cues(img, a0, nxt):
    """Walk the 8-byte cue rows at A0 (Scene_step_script_record / Stg_scene_step_start) inside [A0, NXT). Returns (ok, text);
    ok is True only when a row with byte 0 = 0xFF was read inside the interval."""
    a, rows, holds, zeros, code = a0, 0, 0, 0, 0
    last = None
    while a + 8 <= nxt:
        row = struct.unpack("<BBhI", img.read(a, 8))
        rows += 1
        code += img.is_code(row[3])
        if row[0] == 0xFF:
            last = row
            break
        holds += row[2] == -1
        zeros += row[2] <= 0 and row[2] != -1
        a += 8
    if last is None:
        return False, (f"walk: cues: FAIL no end row (byte 0 = 0xFF) before the next label (+0x{nxt - a0:X}) after {rows} row(s)"
                       + (f"; {nxt - a} trailing byte(s) shorter than a row" if a < nxt else ""))
    end = a + 8
    dclass = "-1" if last[2] == -1 else "zero" if last[2] == 0 else "negative" if last[2] < 0 else "positive"
    hclass = "zero" if last[3] == 0 else "st02 code" if img.is_code(last[3]) else "main code" if img.is_main_code(last[3]) else "other"
    return True, (f"walk: cues: stride 8 {{u8 sel1, u8 sel2, s16 duration, u32 handler}}; {rows} row(s) incl. the end row (byte 0 = 0xFF) "
                  f"at +0x{a - a0:X} (its duration {dclass}, its handler word {hclass}); "
                  f"rows before it with duration -1: {holds}, with duration <= 0 otherwise: {zeros}; handler words that are st02 code: "
                  f"{code}/{rows}; walk covers {end - a0} B; backing to next label {nxt - a0} B; "
                  f"{'whole backing interval' if end == nxt else 'GAP ' + str(nxt - end) + ' B'}")


def walk(img, names):
    """Walk the start-scene streams the range names; returns the number of failed walks (each a finding)."""
    inv = {n: a for n, (u, a, _) in names.items() if u == "st02"}
    bad = 0
    for name, fn in (("St02_start_scene_camera_commands", walk_camera), ("St02_start_scene_cues", walk_cues)):
        if name not in inv:
            print(f"walk: {name} not in the range")
            continue
        a0 = inv[name]
        nxt = next((a for a in img.addrs if a > a0), None)
        if nxt is None:
            print(f"walk: {name}: FAIL no label after 0x{a0:08X}")
            bad += 1
            continue
        ok, text = fn(img, a0, nxt)
        print(text)
        bad += not ok
    print(f"walk: {bad} failed walk(s)")
    return bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("base")
    ap.add_argument("tip")
    ap.add_argument("--elf-dir", default="build/us/ovl")
    a = ap.parse_args()
    base, tip = git("rev-parse", a.base).strip(), git("rev-parse", a.tip).strip()
    print(f"naming_evidence: range {base}..{tip}, HEAD {git('rev-parse', 'HEAD').strip()}")
    names = rename_map(base, tip)
    print(f"names: {len(names)} added symbol line(s)")
    bad = map_back(base, tip, names) + baseline(base, tip, names) + cite(base, tip, names)
    for unit in sorted({u for u, _, _ in names.values()}):
        path = os.path.join(a.elf_dir, f"{unit}.elf")
        if not os.path.exists(path):
            print(f"extent: {path}: missing")
            bad += 1
            continue
        img = Image(path)
        img.load_main(os.path.join(os.path.dirname(a.elf_dir.rstrip("/")), "main.elf"))
        extent(img, unit, names)
        if unit == "st02":
            bad += walk(img, names)
    print(f"naming_evidence: {'clean' if not bad else str(bad) + ' finding(s)'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
