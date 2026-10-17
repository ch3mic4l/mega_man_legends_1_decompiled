#!/usr/bin/env python3
"""Cut an overlay's `text.c` into the translation units its splat yaml names (docs/rodata.md, "Overlays").

tools/gen_ovl_yaml.py writes, for a unit whose jump tables sit at both parities, one `c` entry per translation unit
(`text`, `text_<vram>`, ...). This tool moves the functions of `src/ovl/<id>/text.c` into those files: every file
gets the same preamble (the lines before the first function: includes, types, prototypes), then the functions whose
address lies in its range, in the order they have in `text.c`, and an `INCLUDE_ASM` of a moved function names its new
`nonmatchings` folder. The cut goes before the `INCLUDE_ASM` of the function the yaml starts the file at (before its
`#ifdef NON_MATCHING` when it is FUNCTIONAL, and before a comment block that sits right above it). Nothing but the
placement of lines changes: a C function stays what it was. The INCLUDE_RODATA lines of a file that is cut are removed first and
regenerated from splat's stubs, so a blob is in exactly one file under that file's folder (`--check` fails on any other state). A function
splat's stub of a file has that the file lacks (the functions a `CODE_BEFORE_ENTRY` unit newly exposes before the old `text.c`'s first one) is
added as an `INCLUDE_ASM` before the function that follows it in the stub; `--check` fails while one is missing. When the yaml later gains a translation unit (the generator found another
parity transition), the missing file is cut out of the file before it in the yaml, which holds its first function.

Usage: split_ovl_text.py [--version us] [--unit ID ...] [--check]
  --check   exit 1 if some unit's files do not match its yaml (a file missing, a function in the wrong file or one of splat's stub missing); writes nothing
"""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import gen_ovl_yaml as gen  # noqa: E402
import symfile  # noqa: E402

def c_files(cfg):
    """[(file name, code offset)] of the `c` subsegments of a unit's splat yaml, in order."""
    out = []
    for seg in cfg["segments"]:
        if isinstance(seg, dict):
            out += [(sub[2], sub[0]) for sub in seg["subsegments"] if sub[1] == "c"]
    return out


INCLUDE_ASM = re.compile(r'^INCLUDE_ASM\("([^"]+)",\s*(\w+)\)')
DEF_HEAD = re.compile(r"^[A-Za-z_][^;=]*\([^;=]*$|^[A-Za-z_][^;=]*\([^;=]*\)\s*$")


def strip_noise(line, in_comment):
    """(code of the line with comments, strings and character literals blanked, still inside a block comment)."""
    out, i = [], 0
    while i < len(line):
        two = line[i:i + 2]
        if in_comment:
            if two == "*/":
                in_comment, i = False, i + 2
            else:
                i += 1
        elif two == "/*":
            in_comment, i = True, i + 2
        elif two == "//":
            break
        elif line[i] in "\"'":
            q, i = line[i], i + 1
            while i < len(line) and line[i] != q:
                i += 2 if line[i] == "\\" else 1
            i += 1
        else:
            out.append(line[i])
            i += 1
    return "".join(out), in_comment


def chunks(lines):
    """[(kind, first line, end line)] covering the file at file scope: kind 'item' for an INCLUDE_ASM, a function definition
    or a preprocessor block that holds one; 'decl' for anything else (includes, macros, types, prototypes, externs, comments)."""
    n, out, i = len(lines), [], 0
    while i < n:
        line = lines[i]
        if line.startswith("#if"):
            depth, j = 0, i
            while j < n:
                if lines[j].startswith("#if"):
                    depth += 1
                elif lines[j].startswith("#endif"):
                    depth -= 1
                    if depth == 0:
                        break
                j += 1
            body = lines[i:j + 1]
            item = any(INCLUDE_ASM.match(x) or (DEF_HEAD.match(x) and "{" in x) for x in body)
            out.append(("item" if item else "decl", i, j + 1))
            i = j + 1
        elif INCLUDE_ASM.match(line):
            out.append(("item", i, i + 1))
            i += 1
        else:
            j, depth, comment, head, seen_brace, is_def = i, 0, False, "", False, False
            while j < n:
                code, comment = strip_noise(lines[j], comment)
                if not seen_brace and depth == 0:
                    head += code
                for ch in code:
                    if ch == "{":
                        if depth == 0 and not seen_brace:
                            is_def = "(" in head and not re.match(r"\s*(typedef|struct|union|enum)\b", head) and "=" not in head
                        depth += 1
                        seen_brace = True
                    elif ch == "}":
                        depth -= 1
                j += 1
                if comment or depth > 0:
                    continue
                if seen_brace or code.strip().endswith(";") or code.strip().startswith("#") or not code.strip() or lines[j - 1].rstrip().endswith("*/"):
                    if seen_brace and not is_def and not code.strip().endswith(";"):
                        continue
                    break
            out.append(("item" if is_def else "decl", i, j))
            i = j
    return out


def block_start(lines, i):
    """Line i moved up over a block comment that ends right above it."""
    if i > 0 and lines[i - 1].rstrip().endswith("*/"):
        k = i - 1
        while k > 0 and "/*" not in lines[k]:
            k -= 1
        return k
    return i


def split(text, files, vram, syms=None):
    """{file name: text} for `files` = [(name, code offset)], from the source of the unit's single `text.c`. A file starts with
    every declaration (include, macro, type, prototype, extern) that precedes its first function in `text.c`. The item a file
    starts at is the one whose function sits at that address: `func_<ADDR>`, or a named function (docs/naming.md) that `syms`
    ({name: address}, see `line_function`) places there; an `INCLUDE_ASM` or a definition."""
    lines = text.splitlines(keepends=True)
    parts = chunks(lines)
    cuts = []                                           # (index into parts of the item, file index)
    for k, (name, off) in enumerate(files[1:], 1):
        target = vram + off
        hits = [x for x, (kind, a, b) in enumerate(parts) if kind == "item"
                and any((f := line_function(l, syms)) and f[1] == target for l in lines[a:b])]
        if len(hits) != 1:
            raise ValueError(f"{name}: expected one function at 0x{target:08X} (func_{target:08X} or a name the symbol files give that address), found {len(hits)}")
        cuts.append((hits[0], k))
    if [c for c, _ in cuts] != sorted(c for c, _ in cuts):
        raise ValueError("the cut functions are not in address order in the file")
    # a file's region starts at the cut item, moved up over the comment and the blank lines of declarations right above it
    starts = []
    for x, _ in cuts:
        a = parts[x][1]
        a = block_start(lines, a)
        while x > 0 and parts[x - 1][0] == "decl" and parts[x - 1][2] > a - 1 and parts[x - 1][1] >= a:
            x -= 1
        starts.append(a)
    bounds = [0] + starts + [len(lines)]
    out = {}
    carried = []                                        # declarations of the regions before, as (text) chunks
    for k, (name, _) in enumerate(files):
        region = lines[bounds[k]:bounds[k + 1]]
        body = region
        if k:
            body = [re.sub(rf'(nonmatchings/){re.escape(files[0][0])}"', rf'\1{name}"', ln) if ln.startswith("INCLUDE_ASM(") else ln
                    for ln in region]
        out[name] = "".join(carried + body).rstrip("\n") + "\n"
        for kind, a, b in parts:
            if bounds[k] <= a and b <= bounds[k + 1]:
                if kind == "decl":
                    chunk = "".join(lines[a:b])
                    code = "".join(strip_noise(x, False)[0] for x in chunk.splitlines(keepends=True))
                    if code.strip() and chunk not in carried:
                        carried.append(chunk if chunk.endswith("\n") else chunk + "\n")
                else:
                    # a C function of this file is called from the later ones (the PC build refuses an implicit declaration)
                    for ln in lines[a:b]:
                        if DEF_HEAD.match(ln) and "{" in ln and not ln.startswith("static"):
                            proto = ln.split("{")[0].rstrip() + ";\n"
                            if proto not in carried:
                                carried.append(proto)
                            break
    return out


FUNC_NAME = re.compile(r"\bfunc_([0-9A-F]{8})\b")
HEAD_NAME = re.compile(r"([A-Za-z_]\w*)\s*\(")


def line_function(line, syms=None):
    """(name, address) of the function an `INCLUDE_ASM` line or a definition's first line names: `func_<ADDR>` carries its address, a
    named function (docs/naming.md) has it in `syms`, {name: address} of the unit's symbol files (`symfile.functions`); None if neither."""
    m = INCLUDE_ASM.match(line)
    if m:
        name = m.group(2)
    elif DEF_HEAD.match(line):
        idents = HEAD_NAME.findall(line.split("(")[0] + "(")
        name = idents[-1] if idents else None
    else:
        name = None
    if name is None:
        return None
    a = FUNC_NAME.fullmatch(name)
    if a:
        return name, int(a.group(1), 16)
    return (name, syms[name]) if syms and name in syms else None
INCLUDE_RODATA = re.compile(r'^INCLUDE_RODATA\("[^"]*/nonmatchings/(\w+)",\s*(\w+)\)')


def scratch_stubs(uid, version, cfg_path):
    """{file name: stub source}: what splat writes for a C file that does not exist yet (every function an INCLUDE_ASM, and
    every rodata symbol it cannot give to a function an INCLUDE_RODATA, at the position it picked), run in a temporary tree."""
    cfg = yaml.safe_load(cfg_path.read_text())
    with tempfile.TemporaryDirectory(prefix=f"stub-{uid}-") as tmp:
        opts = cfg["options"]
        opts["base_path"] = str(ROOT)
        for key in ("asm_path", "src_path", "build_path", "ld_script_path", "undefined_funcs_auto_path", "undefined_syms_auto_path"):
            opts[key] = f"{tmp}/{opts[key]}"
        opts["symbol_addrs_path"] = [str(ROOT / x) for x in opts["symbol_addrs_path"]]
        scratch = Path(tmp) / "stub.yaml"
        scratch.write_text(yaml.safe_dump(cfg, sort_keys=False))
        run = subprocess.run([sys.executable, "-m", "splat", "split", str(scratch)], capture_output=True, text=True, cwd=ROOT)
        if run.returncode:
            raise RuntimeError(f"{uid}: splat failed in the scratch tree:\n{run.stderr[-2000:]}")
        src = Path(tmp) / opts["src_path"].split(tmp + "/", 1)[1]
        return {f.stem: f.read_text() for f in sorted(src.glob("*.c"))}


def stub_functions(stub, syms=None):
    """[(name, address or None)] of the `INCLUDE_ASM` lines of a splat stub, in order."""
    out = []
    for ln in stub.splitlines():
        if m := INCLUDE_ASM.match(ln):
            f = line_function(ln, syms)
            out.append((m.group(2), f[1] if f else None))
    return out


def file_functions(lines, syms=None):
    """({name}, {address}, {address: first line of its item}) of the functions the items of a C file, as lines, hold."""
    names, addrs, where = set(), set(), {}
    for kind, a, b in chunks(lines):
        if kind != "item":
            continue
        for ln in lines[a:b]:
            if m := INCLUDE_ASM.match(ln):
                names.add(m.group(2))
            if f := line_function(ln, syms) or line_function(strip_noise(ln, False)[0].rstrip() + "\n", syms):     # a comment after the head may hold a ';'
                names.add(f[0])
                addrs.add(f[1])
                where.setdefault(f[1], block_start(lines, a))
                break
    return names, addrs, where


def missing_functions(text, stub, syms=None):
    """[(name, address or None)] of the functions of `stub` (splat's stub of the same file) that `text` has neither as an `INCLUDE_ASM`
    nor as a definition (by name, or by address when the symbol files give one)."""
    names, addrs, _ = file_functions(text.splitlines(keepends=True), syms)
    return [(n, a) for n, a in stub_functions(stub, syms) if n not in names and (a is None or a not in addrs)]


def place_asm(text, stub, uid, name, syms=None):
    """`text` (one translation unit's C file) with an `INCLUDE_ASM` line for each function of `stub` (splat's stub of the same file) that
    it lacks, before the item of the function that follows it in the stub (several missing ones in a row keep the stub's order), or at the
    end if none does. The code before the first function of the old `text.c` is the case: a unit whose yaml starts its code earlier
    (`CODE_BEFORE_ENTRY`) has functions there that no source line names. The C functions already in the file stay as they are."""
    lines = text.splitlines(keepends=True)
    missing = {n for n, _ in missing_functions(text, stub, syms)}
    if not missing:
        return text
    _, _, where = file_functions(lines, syms)
    funcs = stub_functions(stub, syms)
    inserts = {}                                        # line index (or len(lines)) -> [lines]
    for k, (fname, _) in enumerate(funcs):
        if fname not in missing:
            continue
        at = next((where[a] for _, a in funcs[k + 1:] if a in where), None)
        entry = f'INCLUDE_ASM("asm/us/ovl/{uid}/nonmatchings/{name}", {fname});\n\n'
        inserts.setdefault(len(lines) if at is None else at, []).append(entry)
    out, tail = [], inserts.pop(len(lines), [])
    for i, ln in enumerate(lines):
        out += inserts.get(i, [])
        out.append(ln)
    if tail:
        out.append("\n" if out and not out[-1].endswith("\n\n") else "")
        out += tail
    return "".join(out).rstrip("\n") + "\n"


def place_rodata(text, stub, uid, name, syms=None):
    """`text` (one translation unit's C file) with the INCLUDE_RODATA lines of `stub` (splat's stub of the same file) that it lacks,
    each before the item of the function that follows it in the stub, or at the end if none does. `syms` names the functions that are not
    `func_<ADDR>` ({name: address}, see `line_function`)."""
    lines = text.splitlines(keepends=True)
    have = {m.group(2) for ln in lines if (m := INCLUDE_RODATA.match(ln))}
    parts = chunks(lines)
    where = {}                                          # function address -> first line of its item
    for kind, a, b in parts:
        if kind == "item":
            for ln in lines[a:b]:
                if f := line_function(ln, syms):
                    where.setdefault(f[1], block_start(lines, a))
                    break
    stub_lines = stub.splitlines()
    inserts = {}                                        # line index (or len(lines)) -> [lines]
    for n, ln in enumerate(stub_lines):
        m = INCLUDE_RODATA.match(ln)
        if not m or m.group(2) in have:
            continue
        nxt = next(((line_function(x, syms) or (INCLUDE_ASM.match(x).group(2), None)) for x in stub_lines[n + 1:] if INCLUDE_ASM.match(x)), None)
        at = where.get(nxt[1]) if nxt and nxt[1] is not None else None
        if nxt and at is None:
            raise ValueError(f"{uid}/{name}: {m.group(2)} goes before {nxt[0]}, which is {"not in the file" if nxt[1] is not None else "not placed by the symbol files"}")
        entry = f'INCLUDE_RODATA("asm/us/ovl/{uid}/nonmatchings/{name}", {m.group(2)});\n\n'
        inserts.setdefault(len(lines) if at is None else at, []).append(entry)
    if not inserts:
        return text
    out, tail = [], inserts.pop(len(lines), [])
    for i, ln in enumerate(lines):
        out += inserts.get(i, [])
        out.append(ln)
    if tail:
        out.append("\n" if out and not out[-1].endswith("\n\n") else "")
        out += tail
    return "".join(out).rstrip("\n") + "\n"


def strip_rodata(text):
    """`text` without its INCLUDE_RODATA lines (and the blank line after each): the blobs are put back from the splat stubs by
    `place_rodata`, so that each one is in exactly one file, under the folder of that file."""
    lines = text.splitlines(keepends=True)
    out, i = [], 0
    while i < len(lines):
        if INCLUDE_RODATA.match(lines[i]):
            i += 1
            while i < len(lines) and not lines[i].strip() and (not out or not out[-1].strip()):
                i += 1
            continue
        out.append(lines[i])
        i += 1
    return "".join(out).rstrip("\n") + "\n"


def rodata_problems(uid, texts, stubs):
    """[message] for a unit whose files, {name: text}, hold an INCLUDE_RODATA that is duplicated (twice in a file or in two files),
    names the folder of another file, or is not one of the blobs splat's stub of its file has."""
    seen, bad = {}, []
    for name, text in texts.items():
        wanted = {m.group(2) for ln in stubs[name].splitlines() if (m := INCLUDE_RODATA.match(ln))}
        for ln in text.splitlines():
            m = INCLUDE_RODATA.match(ln)
            if not m:
                continue
            sym, path = m.group(2), ln.split('"')[1]
            if path != f"asm/us/ovl/{uid}/nonmatchings/{name}":
                bad.append(f"{uid}/{name}: stale INCLUDE_RODATA path for {sym}: {path}")
            if sym not in wanted:
                bad.append(f"{uid}/{name}: INCLUDE_RODATA {sym} is not a blob of this file")
            if sym in seen:
                bad.append(f"{uid}/{name}: INCLUDE_RODATA {sym} is duplicated (also in {seen[sym]})")
            seen.setdefault(sym, name)
    return bad


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--version", default="us")
    ap.add_argument("--unit", action="append")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args(argv)
    bad = []
    for u in gen.load_units(args.version):
        if args.unit and u["id"] not in args.unit:
            continue
        cfg = yaml.safe_load(gen.splat_yaml_path(args.version, u["id"]).read_text())
        files = c_files(cfg)
        if not cfg["options"]["migrate_rodata_to_functions"]:
            continue
        vram = int(u["vram"], 16)
        folder = ROOT / "src" / "ovl" / u["id"]
        syms = symfile.functions(symfile.for_unit(u["id"], args.version))
        first = folder / f"{files[0][0]}.c"
        have = [n for n, _ in files if (folder / f"{n}.c").exists()]
        if have == [files[0][0]] and len(files) > 1:
            if args.check:
                bad.append(f"{u['id']}: not split ({len(files)} files)")
                continue
            try:
                out = split(strip_rodata(first.read_text()), files, vram, syms)
            except ValueError as e:
                bad.append(f"{u['id']}: {e}")
                continue
            for name, text in out.items():
                (folder / f"{name}.c").write_text(text)
        elif have and have != [n for n, _ in files]:
            # the yaml gained a translation unit since the unit was split (the generator found another parity transition): each missing
            # file is cut out of the file before it in the yaml, which holds its first function
            missing = [k for k, (n, _) in enumerate(files) if n not in have]
            if have[0] != files[0][0]:
                bad.append(f"{u['id']}: unexpected files {have}")
                continue
            if args.check:
                bad.append(f"{u['id']}: files missing: {[files[k][0] for k in missing]}")
                continue
            try:
                for k in missing:
                    host = folder / f"{files[k - 1][0]}.c"
                    out = split(strip_rodata(host.read_text()), [files[k - 1], files[k]], vram, syms)
                    for name, text in out.items():
                        (folder / f"{name}.c").write_text(text)
            except ValueError as e:
                bad.append(f"{u['id']}: {e}")
                continue
        elif not have:
            bad.append(f"{u['id']}: no C files")
            continue
        try:
            stubs = scratch_stubs(u["id"], args.version, gen.splat_yaml_path(args.version, u["id"]))
            for name, _ in files:
                path = folder / f"{name}.c"
                for m, _ in missing_functions(path.read_text(), stubs[name], syms):
                    if args.check:
                        bad.append(f"{u['id']}/{name}: {m} (a function of splat's stub) is missing")
                if not args.check:
                    path.write_text(place_asm(path.read_text(), stubs[name], u["id"], name, syms))
                new = place_rodata(path.read_text(), stubs[name], u["id"], name, syms)
                if new != path.read_text():
                    if args.check:
                        bad.append(f"{u['id']}/{name}: INCLUDE_RODATA lines missing")
                    else:
                        path.write_text(new)
            bad += rodata_problems(u["id"], {n: (folder / f"{n}.c").read_text() for n, _ in files}, stubs)
        except (ValueError, RuntimeError) as e:
            bad.append(str(e))
    if bad:
        print("\n".join(bad), file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
