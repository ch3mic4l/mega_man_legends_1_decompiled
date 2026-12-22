#!/usr/bin/env python3
"""famapply.py ROOT REP COPY... [--dry]   apply the C of one function (REP) to identical-asm copies (COPY...).

REP and COPY are `UNIT/FILE:FUNC` (st05/title_intro_raid_scenes:func_801224C8, st0b/text_8010A110:func_801112BC). ROOT is a worktree (the swarm tree, the match
tree). REP must be C in its file (MATCHING, not under NON_MATCHING). Each COPY must still be `INCLUDE_ASM` in its own file.

For each copy: the symbol sequence of the copy's .s (every %hi/%lo operand, jal target and jtbl_ label, in order) is zipped against the
representative's; each representative symbol that differs is renamed in the representative's C (whole words only; the function's own name
too), the top-level declaration lines of the representative's file that the body names are copied over (renamed) unless the copy's file
already declares the new name, and the copy's INCLUDE_ASM line becomes declarations + body. Prints one line per copy:
  APPLIED UNIT/FILE:FUNC (renames n, decls added m)      the file is written
  SKIP UNIT/FILE:FUNC reason                              nothing written (not INCLUDE_ASM, jump table, own asm differs in shape ...)
  --record=DIR   after each APPLIED copy, DIR/UNIT-FILE--FUNC.json holds the copy's original INCLUDE_ASM line, the body that replaced it, and
                 what the application added around it (type blocks, declarations, #include lines)
  --undo=DIR     (instead of REP/COPY) put every recorded copy's INCLUDE_ASM line back and take out what its application added (the body is found
                 by its text, else by the definition's name; an added declaration or type by its text, else by its name; the representative's
                 own text is never touched); the record goes
                 UNDONE spec            the line is back
                 UNDO-FAIL spec reason  the body was edited or is gone: nothing was changed for that copy
Used by `swarm.sh apply` and by hand for families with a C member. Exit 0 always; a verdict per copy is `jtdiff.py`'s (swarm.sh check)."""
import json, re, sys
from pathlib import Path

SYM = re.compile(r"(?:%hi|%lo)\((\w+)\)|\bjal\s+(\w+)|\b(jtbl_\w+)")
KW = {"void", "if", "else", "while", "for", "return", "switch", "case", "break", "goto", "sizeof", "u8", "s8", "u16", "s16", "u32", "s32",
      "int", "char", "short", "long", "unsigned", "signed", "const", "extern", "struct", "typedef", "static", "default", "continue", "do"}
DEFRE = r"^[A-Za-z][^;{}\n]*\b%s\([^;{}]*\)\s*\{(?:[^\n]*\}[ \t]*$|.*?^\})"


def parse_spec(s):
    m = re.fullmatch(r"(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/(text(?:_[0-9A-F]{8})?):([A-Za-z_]\w*)", s)
    if not m:
        sys.exit(f"bad spec {s}")
    return m.groups()


def find_s(root, unit, name, asmdir=None):
    """The function's asm text: its own .s (INCLUDE_ASM dir, then any nonmatchings dir), else the full-file disassembly of `make expected`
    (expected/split/UNIT/asm/*.s, which also holds the functions that are C now); None if neither has it."""
    cands = []
    if asmdir:
        cands.append(Path(root) / asmdir / f"{name}.s")
    cands += sorted((Path(root) / "asm/us/ovl" / unit / "nonmatchings").glob(f"*/{name}.s"))
    c = next((c for c in cands if c.is_file()), None)
    if c:
        return c.read_text()
    for p in sorted((Path(root) / "expected/split" / unit / "asm").glob("text*.s")):
        t = p.read_text()
        m = re.search(r"^glabel %s\n(.*?)^endlabel %s" % (name, name), t, re.M | re.S)
        if m:
            return m.group(1)
    return None


def symseq(text):
    seq = []
    for ln in text.splitlines():
        if "*/" not in ln:
            continue
        for m in SYM.finditer(ln.split("*/", 1)[1]):
            seq.append(m.group(1) or m.group(2) or m.group(3))
    return seq


def asm_line(text, name):
    m = re.search(r'^INCLUDE_ASM\("([^"]*)", %s\);[^\n]*$' % name, text, re.M)
    return m


def toplevel_decls(text):
    """{identifier: [line, ...]} for single-line top-level declarations (no body): `extern u8 D_X[];`, `void func_X(u8 *);`, typedefs excluded.
    A line declaring several names (`extern s8 A[], B[];`) is split: one line per name."""
    out, depth = {}, 0
    for ln in text.splitlines():
        s = re.sub(r"\s*/\*.*?\*/\s*$", "", ln.strip())      # a trailing /* comment */ does not hide the declaration
        if depth == 0 and ln[:1].isalpha() and s.endswith(";") and not s.startswith(("typedef", "INCLUDE_", "return")) and "{" not in s:
            if "(" in s:
                ids = re.findall(r"[A-Za-z_]\w*", s.split("(")[0])
                if ids:
                    out.setdefault(ids[-1], []).append(ln)
            else:
                parts = s.rstrip(";").split(",")
                m = re.match(r"^(.*?)(\**)\s*([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=.*)?$", parts[0])
                if m:
                    base = m.group(1).strip()
                    out.setdefault(m.group(3), []).append(f"{base} {m.group(2)}{m.group(3)}{m.group(4) or ''}{m.group(5) or ''};".replace(" *", " *") if len(parts) > 1 else ln)
                    for q in parts[1:]:
                        mm = re.match(r"^\s*(\**)\s*([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=.*)?$", q)
                        if mm:
                            out.setdefault(mm.group(2), []).append(f"{base} {mm.group(1)}{mm.group(2)}{mm.group(3) or ''}{mm.group(4) or ''};")
        depth += ln.count("{") - ln.count("}")
    return out


def drop_declarator(line, name):
    """`line` (one `extern T A, *B[2], C;` group) without the declarator of `name`, other declarators kept (the type moves to the next one if the first goes);
    None if the line does not declare `name`, or declares only it (the whole line goes then, the caller's business)."""
    mc = re.search(r"(\s*/\*.*?\*/\s*)$", line)
    core, tail = (line[:mc.start()], mc.group(1)) if mc else (line, "")
    parts = core.rstrip().rstrip(";").split(",")
    m0 = re.match(r"^(.*?)(\**)\s*([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=.*)?$", parts[0])
    if not m0:
        return None
    base = m0.group(1).strip()
    names = [m0.group(3)] + [(re.match(r"^\s*\**\s*([A-Za-z_]\w*)", q) or [None, None])[1] for q in parts[1:]]
    if name not in names or len(parts) < 2:
        return None
    i = names.index(name)
    rest = parts[:i] + parts[i + 1:]
    if i == 0:
        rest[0] = f"{base} {rest[0].strip()}"
    return ",".join(rest).rstrip() + ";" + tail


def type_blocks(text):
    """{TypeName: block text} for the top-level `typedef ... Name;` blocks of a file (with the comment lines right above and the
    `PS1_LAYOUT(Name, n);` / `NATIVE_ONLY(Name);` lines right below)."""
    lines = text.splitlines()
    out, i = {}, 0
    while i < len(lines):
        if lines[i].startswith(("typedef", "struct ")):
            j, depth = i, 0
            while j < len(lines):
                depth += lines[j].count("{") - lines[j].count("}")
                if depth == 0 and re.sub(r"/\*.*?\*/|//.*$", "", lines[j]).rstrip().endswith(";"):
                    break
                j += 1
            ids = re.findall(r"[A-Za-z_]\w*", re.sub(r"/\*.*?\*/|//.*$", "", lines[j]).rstrip().rstrip(";"))
            if ids and lines[i].startswith("typedef"):
                name = ids[-1]
                k = j + 1
                while k < len(lines) and re.match(r"(PS1_LAYOUT|NATIVE_ONLY)\(%s\b|STATIC_ASSERT\(sizeof\(%s\)" % (name, name), lines[k]):
                    k += 1
                s = i
                while s > 0 and lines[s - 1].startswith(("/*", " *")):
                    s -= 1
                out[name] = "\n".join(lines[s:k])
            i = j + 1
        else:
            i += 1
    return out


def drop_once(text, item):
    """`text` without the first occurrence of the line(s) `item` (and its newline)."""
    return text.replace(item + "\n", "", 1)


def undo(root, d):
    """Put the INCLUDE_ASM lines of the recorded copies back and take out the declarations, type blocks and #include lines their application added
    (reverse order of recording)."""
    rc = 0
    for rec in sorted(Path(d).glob("*.json"), key=lambda p: p.stat().st_mtime_ns, reverse=True) if Path(d).is_dir() else []:
        r = json.loads(rec.read_text())
        cu, cf, cn = parse_spec(r["spec"])
        cpath = Path(root) / f"src/ovl/{cu}/{cf}.c"
        text = cpath.read_text()
        # first the declarations the application moved up, back where they were: the file is as the application left it (later applications in it are undone already), and
        # a place is the lines around it, found as one unique spot (a blank line, the end of the file, a chain of moved declarations all have one)
        failed = False
        for mv in reversed(r.get("moved", [])):
            if not isinstance(mv, dict):
                print(f"UNDO-FAIL {r['spec']} the record is of an older format (moved declarations)"); failed = True; break
            ol = text.split("\n")
            for cb, ca in ((mv["before"], mv["after"]), (mv["before"][-1:], mv["after"][:1])):
                spots = [p for p in range(len(ol) + 1) if ol[max(0, p - len(cb)):p] == cb and (p >= len(cb)) and ol[p:p + len(ca)] == ca and
                         (not mv["eof"] or p == len(ol) - mv.get("eof_end", 1))]
                if len(spots) == 1:
                    break
            else:
                spots = []
            if len(spots) != 1:
                print(f"UNDO-FAIL {r['spec']} the declaration `{mv['orig']}` it moved up has no single place to go back to ({len(spots)} candidates)")
                failed = True
                break
            if mv["now"] is None:
                ol.insert(spots[0], mv["orig"])
            elif ol[spots[0]] == mv["now"]:
                ol[spots[0]] = mv["orig"]
            else:
                print(f"UNDO-FAIL {r['spec']} the group `{mv['now']}` it left the declaration `{mv['orig']}` in was edited")
                failed = True
                break
            text = "\n".join(ol)
        if failed:
            rc = 1
            continue
        body = r["body"]
        if text.count(body) == 1:
            text, how = text.replace(body, r["asm"], 1), ""
        else:
            # the body was changed since (a replace-all in the file hit the copy of the representative's body too): find the definition by name
            ms = list(re.finditer(DEFRE % cn, text, re.M | re.S))
            if len(ms) != 1:
                print(f"UNDO-FAIL {r['spec']} the converted text and the definition of {cn} are {'gone' if not ms else 'there twice'}")
                rc = 1
                continue
            text, how = text[:ms[0].start()] + r["asm"] + text[ms[0].end():], " (its definition, edited since)"
        # what the application added: by its text, else (the text was edited by a file-wide change too) by the name it declares
        for kind, name, item in r["support"]:
            if text.count(item + "\n"):
                text = drop_once(text, item)
            elif kind == "decl":
                for ln in toplevel_decls(text).get(name, []):
                    text = drop_once(text, ln)
            else:
                blk = type_blocks(text).get(name)
                if blk:
                    text = drop_once(text, blk)
        for inc in r["incs"]:
            text = drop_once(text, inc)
        cpath.write_text(text)
        print(f"UNDONE {r['spec']}{how}")
        rec.unlink()
    return rc


def main():
    for a in sys.argv[1:]:
        if a.startswith("--undo="):
            sys.exit(undo([x for x in sys.argv[1:] if not x.startswith("--")][0], a[7:]))
    fixes = [a[6:].split("=>", 1) for a in sys.argv[1:] if a.startswith("--fix=")]       # --fix=OLD=>NEW: text replaced in the representative's body first
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    dry = "--dry" in sys.argv
    recdir = next((a[9:] for a in sys.argv[1:] if a.startswith("--record=")), None)
    root = Path(args[0])
    ru, rf, rn = parse_spec(args[1])
    rpath = root / f"src/ovl/{ru}/{rf}.c"
    rtext = rpath.read_text()
    m = re.search(DEFRE % rn, rtext, re.M | re.S)
    if not m:
        sys.exit(f"{args[1]}: no C definition of {rn} in {rpath}")
    body = m.group(0)
    for fo, fn_ in fixes:
        body = body.replace(fo, fn_)
    rs = find_s(root, ru, rn)
    if rs is None:
        sys.exit(f"{args[1]}: no .s for the representative")
    rseq = symseq(rs)
    rdecls = toplevel_decls(rtext)
    # signatures of functions the representative's file defines (their prototype for a copy that has only INCLUDE_ASM of them)
    sigs = {mm.group(2): mm.group(1).strip() + " " + mm.group(2) + "(" + mm.group(3).strip() + ");" for mm in
            re.finditer(r"^([A-Za-z][^;{}\n]*?)\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\(([^;{}]*)\)\s*\{", rtext, re.M)}
    for spec in args[2:]:
        cu, cf, cn = parse_spec(spec)
        cpath = root / f"src/ovl/{cu}/{cf}.c"
        ctext = cpath.read_text()
        am = asm_line(ctext, cn)
        if not am:
            print(f"SKIP {spec} not INCLUDE_ASM in its file"); continue
        # NON_MATCHING (functional) copies are left alone
        before = ctext[:am.start()]
        if before.rfind("#ifdef NON_MATCHING") > before.rfind("#endif"):
            print(f"SKIP {spec} under NON_MATCHING"); continue
        cs = find_s(root, cu, cn, am.group(1))
        if cs is None:
            print(f"SKIP {spec} no .s"); continue
        cseq = symseq(cs)
        if len(cseq) != len(rseq):
            print(f"SKIP {spec} symbol sequences differ in length ({len(cseq)} vs {len(rseq)})"); continue
        ren = {rn: cn}
        ok = True
        for a, b in zip(rseq, cseq):
            if ren.setdefault(a, b) != b:
                ok = False
        if not ok:
            print(f"SKIP {spec} one representative symbol maps to two copy symbols"); continue
        ren = {a: b for a, b in ren.items() if a != b}
        pat = re.compile(r"\b(" + "|".join(map(re.escape, sorted(ren, key=len, reverse=True))) + r")\b") if ren else None
        sub = (lambda s: pat.sub(lambda mm: ren[mm.group(1)], s)) if pat else (lambda s: s)
        newbody = sub(body)
        # declarations the body names
        toks = [t for t in dict.fromkeys(re.findall(r"[A-Za-z_]\w*", body)) if t not in KW]
        cdecl = toplevel_decls(ctext)
        cabove = toplevel_decls(ctext[:am.start()])      # only what is declared ABOVE the new body counts (a later declaration leaves an implicit one)
        adds, anames, dups = [], [], []                  # dups: the copy's own declarations BELOW the new body that move above it (never a second one)
        for t in toks:
            if t == rn:
                continue
            new = ren.get(t, t)
            lines = rdecls.get(t, [])
            # prototype of a function the representative's file defines
            if not lines and t in sigs and re.fullmatch(r"[A-Za-z_]\w*", t):
                lines = [sigs[t]]
            if not lines:
                continue
            if new in cabove or re.search(r"^[A-Za-z][^;{}\n]*\b%s\(" % re.escape(new), ctext[:am.start()], re.M):
                continue                                  # the copy's file declares (or defines) it above the place of the new body already
            cdefs = {mm.group(2): mm.group(1).strip() + " " + mm.group(2) + "(" + mm.group(3).strip() + ");" for mm in
                     re.finditer(r"^([A-Za-z][^;{}\n]*?)\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\(([^;{}]*)\)\s*\{", ctext, re.M)}
            if new in cdecl and new != cn:
                lines = cdecl[new][:1]                    # a variable or function the copy's file declares BELOW the new body: its own declaration (type), moved above
                ren_skip = True                           # (preferred to a prototype made from a definition below: that would leave two)
                dups.append((new, cdecl[new][0]))
            elif new in cdefs and new != cn:
                lines = [cdefs[new]]                      # defined in the copy's file (below the new body), no declaration at all: its prototype
                ren_skip = True
            else:
                ren_skip = False
            for l in lines:
                for fo, fn_ in fixes:
                    l = l.replace(fo, fn_)
                nl = l if ren_skip else sub(l)
                if nl not in adds and nl not in ctext[:am.start()]:
                    adds.append(nl); anames.append(new)
        # the representative's #include lines that the copy's file lacks (types and macros the body uses live in headers)
        have = {l for l in ctext.splitlines() if l.startswith("#include")}
        def hdr_words(l, seen=None):
            seen = set() if seen is None else seen
            mm = re.match(r'#include\s+[<"]([^>"]+)[>"]', l)
            hp = next((q for q in (root / "include" / mm.group(1), root / "include/ovl" / mm.group(1)) if mm and q.is_file()), None) if mm else None
            if hp is None or hp in seen:
                return set()
            seen.add(hp)
            txt = hp.read_text()
            w = set(re.findall(r"[A-Za-z_]\w*", re.sub(r"/\*.*?\*/|//[^\n]*", "", txt, flags=re.S)))
            for l2 in txt.splitlines():
                if l2.startswith("#include"):
                    w |= hdr_words(l2, seen)
            return w
        have_words = set().union(*[hdr_words(l) for l in have]) if have else set()
        bodywords = set(re.findall(r"[A-Za-z_]\w*", body))
        incs = [l for l in rtext.splitlines() if l.startswith("#include") and l not in have and
                ((bodywords & hdr_words(l)) - have_words - KW)]
        # a prototype the headers the copy has (or is about to get) already declare is not repeated
        hdr_all = have_words.union(*[hdr_words(l) for l in incs]) if incs else have_words
        for i in reversed(range(len(adds))):
            if anames[i] in hdr_all and adds[i].rstrip().endswith(";") and re.match(r"[A-Za-z_][\w\s\*]*\b%s\s*\(" % re.escape(anames[i]), adds[i]):
                del adds[i]; del anames[i]
        if incs:
            lines = ctext.splitlines(keepends=True)
            last = max((i for i, l in enumerate(lines) if l.startswith("#include")), default=-1)
            ctext = "".join(lines[:last + 1]) + "".join(l + "\n" for l in incs) + "".join(lines[last + 1:])
            am = asm_line(ctext, cn)
        # file-level macros (continuation lines included) of the representative's file that the body, or a copied macro, names and the copy's file lacks
        rl = rtext.split("\n"); mdefs, k = {}, 0
        while k < len(rl):
            mm = re.match(r"#define\s+(\w+)", rl[k])
            if mm:
                e = k
                while rl[e].rstrip().endswith("\\") and e + 1 < len(rl):
                    e += 1
                mdefs[mm.group(1)] = "\n".join(rl[k:e + 1]); k = e + 1
            else:
                k += 1
        need, todo = [], [w for w in dict.fromkeys(re.findall(r"[A-Za-z_]\w*", body)) if w in mdefs]
        while todo:
            w = todo.pop(0)
            ab = ctext[:am.start()]
            lastdef, lastundef = [m_.start() for m_ in re.finditer(r"^#define\s+%s\b" % w, ab, re.M)][-1:], [m_.start() for m_ in re.finditer(r"^#undef\s+%s\b" % w, ab, re.M)][-1:]
            if w in need or (lastdef and (not lastundef or lastundef[0] < lastdef[0])):
                continue
            need.append(w)
            todo += [x for x in re.findall(r"[A-Za-z_]\w*", mdefs[w].split(None, 2)[-1] if len(mdefs[w].split(None, 2)) > 2 else "") if x in mdefs and x != w]
        for w in reversed(need):
            if sub(mdefs[w]) not in adds:
                adds.insert(0, sub(mdefs[w])); anames.insert(0, w)
        # file-local types of the representative's file that the body (or a copied declaration) names, and the copy lacks
        rtypes, ctypes_all = type_blocks(rtext), type_blocks(ctext)
        ctypes = type_blocks(ctext[:am.start()])          # only a type defined ABOVE the new body counts; one defined below is moved up (same text)
        tadds, tnames, seen, moved = [], [], set(), []
        pending_w = set(re.findall(r"[A-Za-z_]\w*", body + "\n" + "\n".join(adds)))
        while pending_w:
            w = pending_w.pop(); seen.add(w)
            if w in rtypes and w in ctypes_all and w not in ctypes and w not in have_words:
                if ctypes_all[w] not in tadds:
                    tadds.append(ctypes_all[w]); tnames.append(w); moved.append(ctypes_all[w]); pending_w |= set(re.findall(r"[A-Za-z_]\w*", ctypes_all[w])) - seen
            elif w in rtypes and w not in ctypes and w not in have_words and re.search(r"\b%s\b" % w, ctext) is None or (w in rtypes and w not in ctypes and w not in have_words and not re.search(r"^typedef.*\b%s;|^} %s;" % (w, w), ctext, re.M)):
                if rtypes[w] not in tadds:
                    tadds.append(rtypes[w]); tnames.append(w); pending_w |= set(re.findall(r"[A-Za-z_]\w*", rtypes[w])) - seen
        undefs = "".join("\n#undef %s" % w for w in need if re.search(r"^#undef\s+%s\b" % w, rtext, re.M))
        block = ("\n".join(tadds) + "\n" if tadds else "") + ("\n".join(adds) + "\n" if adds else "") + newbody + undefs
        out = ctext[:am.start()] + block + ctext[am.end():]
        for blk in moved:
            pos = len(ctext[:am.start()]) + len(block)
            out = out[:pos] + out[pos:].replace(blk + "\n", "", 1)
        movedecls = []
        for name, dl in dups:                             # the declaration moved above the body: take the later one out (reviews of swarm run 6c: one declaration per name)
            pos = len(ctext[:am.start()]) + len(block)
            tail = out[pos:]
            tl = tail.split("\n")
            k = next((j for j, x in enumerate(tl) if x == dl), None)
            new_line = None
            if k is None:                                  # the last name of a group that had a trailing comment: `extern u32 B; /* two words */` is no longer a group, not the exact line
                k = next((j for j, x in enumerate(tl) if x[:1].isalpha() and re.sub(r"\s*/\*.*?\*/\s*$", "", x) == dl), None)
            if k is None:                                  # a grouped `extern u32 A, B;`: only this declarator leaves the group, the others stay where they are
                for j, x in enumerate(tl):
                    if x[:1].isalpha() and "," in x and re.sub(r"\s*/\*.*?\*/\s*$", "", x).endswith(";") and "{" not in x and "(" not in x:
                        ng = drop_declarator(x, name)
                        if ng is not None:
                            k, new_line = j, ng
                            break
            if k is None:
                continue
            orig_line = tl[k]
            if new_line is None:
                del tl[k]
            else:
                tl[k] = new_line
            out = out[:pos] + "\n".join(tl)
            n = out[:pos].count("\n") + k                  # the line index of the edit in `out`
            ol = out.split("\n")
            movedecls.append({"orig": orig_line, "now": new_line, "before": ol[max(0, n - 3):n], "after": ol[n:n + 3], "eof": new_line is None and n >= len(ol) - 1,
                              "eof_end": len(ol) - n})                     # 1: a final newline follows (the empty last element), 0: the file ends without one
        # an earlier prototype of the copy itself (often unprototyped `void f();`) is replaced by the definition's, or cc1 refuses the redeclaration
        proto = newbody[:newbody.index("{")].strip() + ";"
        olds = [l for l in cdecl.get(cn, []) if l.strip() != proto]
        for l in olds:
            out = out.replace(l + "\n", proto + "\n", 1) if proto + "\n" not in out.split(l + "\n", 1)[0] else out.replace(l + "\n", "", 1)
        print(f"{'WOULD APPLY' if dry else 'APPLIED'} {spec} (renames {len(ren)}, decls added {len(adds)}, types added {len(tadds)}, includes added {len(incs)})")
        if not dry:
            cpath.write_text(out)
            if recdir:
                Path(recdir).mkdir(parents=True, exist_ok=True)
                support = [["type", n, t] for n, t in zip(tnames, tadds)] + [["decl", n, t] for n, t in zip(anames, adds)]
                Path(recdir, f"{cu}-{cf}--{cn}.json").write_text(json.dumps({"spec": spec, "asm": am.group(0), "body": newbody, "support": support, "incs": incs, "moved": movedecls}))


main()
