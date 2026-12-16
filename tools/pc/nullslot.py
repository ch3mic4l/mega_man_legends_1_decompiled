#!/usr/bin/env python3
"""Report (never fail on) the low-RAM class of PC stops: a game address that the code follows with PS1_P while the
function never tests it for 0.

    .venv/bin/python tools/pc/nullslot.py [-j N] [--kinds K,K] [C_FILE ...]

On the PS1 an address of 0 (an empty actor slot, an unset table entry or link field) is low RAM (KUSEG 0, the same
physical RAM as 0x80000000), so code with no null test reads or writes the bottom of RAM and goes on. On the PC
`PS1_P(T, 0)` is NULL and the dereference stops the game (st1b `func_80101724`, actor slot 5; main `Actor_anim_select`,
animation 0x80; m7-segroute12). The fix for a site that can be 0 in play is `PS1_P_LOW` (include/ps1ptr.h).

Each unit is preprocessed for the PC (`pc_check.py`'s flags) and parsed with m2c's pycparser. A site is a call of
`ps1_to_host` (the PC expansion of PS1_P) inside a game function (src/, not src/pc/) whose argument is not a constant,
when neither the argument, nor the local it was assigned from, nor the pointer local that takes the result, is tested
for 0 anywhere in that function (an `if`/loop/`?:`/`&&`/`||` condition: `x`, `!x`, `x == 0`, `x != 0`). Its kind names
where the address comes from:
  field    a record field (`rec->f2C`, `*(u32 *)&rec->f38`)        table   an element of an array (`Scene_slot_actors[i]`)
  deref    a word read through a pointer (`*p`)                    global  a named global word
  param    a parameter (the caller's value)                        call    a call's result
  arith    an address plus an offset (the kind of its base after `+`), e.g. `arith:field`
  local:K  a local assigned from kind K (the first assignment that is not a constant)
By default only the sites whose source is tested for 0 by some function of the tree are listed (a field or named global
or table, keyed by the record type: `<StgRec*>->f38`, `Scene_slot_actors[]`): code that knows the slot can be empty; `--all` lists
every unguarded follow (about 6,200). Each line is `nullslot: FILE:LINE: KIND: FUNC: ARG   [KEY; tested at FILE:LINE FUNC]`;
the last line is `nullslot: N sites in M files (report only; ...; T unguarded follows in all)`, with the count of each kind
before it. Each site is triaged by hand (can the address be 0 in play?); the class sweep and its
verdicts are in docs/pc-playthrough.md ("P-S12 low-RAM class sweep").

Limits: a test anywhere in the function counts, before or after the site, and on any path; a test of a copy two
assignments away, or in a caller, is not seen (so `param` sites are mostly the caller's to test); an address passed on
to a callee that follows it (`call(PS1_P(...))`) is reported here, not in the callee. A field key is shared by every
kind of record of one C type (StgRec's f-fields mean different things per kind), and a byte or halfword compared with 0
through a narrow cast is not a test of an address. Code addresses (`PS1_FN`) are not covered. Exit 0 always (a report,
`make pc-check` prints it), 2 on a setup error (gcc failing on a file, or the parser rejecting it: the report would be
partial, so it is not printed).
"""
import argparse
import re
import sys
from collections import Counter
from multiprocessing import get_context
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pc_check  # noqa: E402

FOLLOW = "ps1_to_host"


def strip(n):
    from m2c_pycparser import c_ast
    while isinstance(n, c_ast.Cast):
        n = n.expr
    return n


def is_zero(n):
    from m2c_pycparser import c_ast
    n = strip(n)
    return isinstance(n, c_ast.Constant) and n.value.rstrip("uUlL") in ("0", "0x0", "0X0")


def tested_exprs(cond, out, gen, nodes=None):
    """Add to `out` the text of each expression the condition `cond` tests for 0 (and the node to `nodes`)."""
    from m2c_pycparser import c_ast
    n = strip(cond)
    if isinstance(n, c_ast.UnaryOp) and n.op == "!":
        tested_exprs(n.expr, out, gen, nodes)
    elif isinstance(n, c_ast.BinaryOp) and n.op in ("&&", "||"):
        tested_exprs(n.left, out, gen, nodes)
        tested_exprs(n.right, out, gen, nodes)
    elif isinstance(n, c_ast.BinaryOp) and n.op in ("==", "!="):
        if is_zero(n.right):
            tested_exprs(n.left, out, gen, nodes)
        elif is_zero(n.left):
            tested_exprs(n.right, out, gen, nodes)
    elif isinstance(n, c_ast.Assignment) and n.op == "=":     # if ((p = f()) != 0)
        tested_exprs(n.lvalue, out, gen, nodes)
        tested_exprs(n.rvalue, out, gen, nodes)
    else:
        out.add(gen.visit(n))
        if nodes is not None:
            nodes.append(n)


NARROW = re.compile(r"^(?:unsigned |signed )?(?:u8|s8|u16|s16|char|short|unsigned char|signed char)\*$")


def narrow_read(n):
    """True for `((u8 *)x)[i]` or `*(s16 *)x`: an element read through a cast to a pointer of a narrow type."""
    from m2c_pycparser import c_ast
    if isinstance(n, c_ast.ArrayRef):
        base = n.name
    elif isinstance(n, c_ast.UnaryOp) and n.op == "*":
        base = n.expr
    else:
        return False
    return isinstance(base, c_ast.Cast) and NARROW.match(type_name(base.to_type.type)) is not None


def type_name(t):
    """A short name of a declared type: `StgRec*` for `StgRec *`, `struct X*`, `u32`."""
    from m2c_pycparser import c_ast
    stars = ""
    while isinstance(t, (c_ast.PtrDecl, c_ast.ArrayDecl)):
        stars += "*"
        t = t.type
    if isinstance(t, c_ast.TypeDecl):
        t = t.type
    if isinstance(t, c_ast.IdentifierType):
        return " ".join(t.names) + stars
    if isinstance(t, (c_ast.Struct, c_ast.Union)):
        return f"{type(t).__name__.lower()} {t.name}" + stars
    return "?" + stars


class Func:
    """One function's facts: the tested expressions, the locals and parameters, each local's assigned values."""

    def __init__(self, fd, gen):
        from m2c_pycparser import c_ast
        self.name = fd.decl.name
        self.tested, self.assigned, self.params, self.locals = set(), {}, set(), set()
        self.calls = []          # (call node, parent chain)
        self.types = {}          # local or parameter -> type_name
        self.conds = []          # the tested expression nodes
        ft = fd.decl.type
        if isinstance(ft, c_ast.FuncDecl) and ft.args is not None:
            for p in ft.args.params:
                if getattr(p, "name", None):
                    self.params.add(p.name)
                    self.types[p.name] = type_name(p.type) if hasattr(p, "type") else "int"
        self._walk(fd.body, [], gen, c_ast)

    def key(self, n, gen):
        """The source of an address expression with the function's own names taken out: a local or a parameter becomes
        its type, an index `[]`, so `rec->f38` in any function of a `StgRec *rec` is `StgRec*->f38`, `Scene_slot_actors[i]` is
        `Scene_slot_actors[]`: the same slot wherever it is read."""
        from m2c_pycparser import c_ast
        if isinstance(n, c_ast.Cast):
            inner = n.expr
            while isinstance(inner, c_ast.Cast):
                inner = inner.expr
            return self.key(inner, gen)
        if isinstance(n, c_ast.ID):
            return "<" + self.types[n.name] + ">" if n.name in self.types else n.name
        if isinstance(n, c_ast.StructRef):
            base = n.name
            if isinstance(base, c_ast.Cast) and n.type == "->":
                return "<" + type_name(base.to_type.type) + ">" + "->" + n.field.name
            return self.key(base, gen) + n.type + n.field.name
        if isinstance(n, c_ast.ArrayRef):
            return self.key(n.name, gen) + "[]"
        if isinstance(n, c_ast.UnaryOp) and n.op in ("*", "&"):
            return n.op + self.key(n.expr, gen)
        return gen.visit(n)

    def nullable_keys(self, gen):
        """{key: (file, line)} of every source this function tests for 0 (directly, or through a local assigned from it)."""
        from m2c_pycparser import c_ast
        out = {}
        for c in self.conds:
            where = (c.coord.file, c.coord.line) if c.coord else ("?", 0)
            c = strip(c)
            if isinstance(c, c_ast.ID) and c.name in self.locals:
                for v in self.assigned.get(c.name, []):
                    v = strip(v)
                    if isinstance(v, c_ast.UnaryOp) and v.op == "*" and isinstance(strip(v.expr), c_ast.UnaryOp):
                        v = strip(strip(v.expr).expr)
                    if not isinstance(v, (c_ast.Constant, c_ast.ID)):
                        out.setdefault(self.key(v, gen), where)
            elif narrow_read(c):
                continue         # a byte or halfword read through a cast (`((u8 *)m->prim)[0x18] == 0`): not an address
            elif isinstance(c, (c_ast.StructRef, c_ast.ArrayRef, c_ast.UnaryOp, c_ast.ID)):
                if isinstance(c, c_ast.UnaryOp) and c.op == "*" and isinstance(strip(c.expr), c_ast.UnaryOp) \
                        and strip(c.expr).op == "&":
                    c = strip(strip(c.expr).expr)
                out.setdefault(self.key(c, gen), where)
        return out

    def _assign(self, name, value):
        self.assigned.setdefault(name, []).append(value)

    def _walk(self, n, parents, gen, c_ast):
        if n is None:
            return
        if isinstance(n, (c_ast.If, c_ast.While, c_ast.DoWhile, c_ast.For, c_ast.TernaryOp)) and n.cond is not None:
            tested_exprs(n.cond, self.tested, gen, self.conds)
        elif isinstance(n, c_ast.BinaryOp) and n.op in ("&&", "||"):
            tested_exprs(n.left, self.tested, gen, self.conds)
        elif isinstance(n, c_ast.Decl) and n.name and not isinstance(n.type, c_ast.FuncDecl):
            self.locals.add(n.name)
            self.types[n.name] = type_name(n.type)
            if n.init is not None and not isinstance(n.init, c_ast.InitList):
                self._assign(n.name, n.init)
        elif isinstance(n, c_ast.Assignment) and n.op == "=" and isinstance(n.lvalue, c_ast.ID):
            self._assign(n.lvalue.name, n.rvalue)
        elif isinstance(n, c_ast.FuncCall) and isinstance(n.name, c_ast.ID) and n.name.name == FOLLOW:
            self.calls.append((n, list(parents)))
        parents.append(n)
        for _, child in n.children():
            self._walk(child, parents, gen, c_ast)
        parents.pop()

    def kind(self, n, gen, depth=0):
        """The kind of address expression `n` (module docstring), or None for a constant or an address of an object."""
        from m2c_pycparser import c_ast
        n = strip(n)
        if isinstance(n, c_ast.Constant):
            return None
        if isinstance(n, c_ast.StructRef):
            return "field"
        if isinstance(n, c_ast.ArrayRef):
            return "table"
        if isinstance(n, c_ast.UnaryOp) and n.op == "*":
            inner = strip(n.expr)
            if isinstance(inner, c_ast.UnaryOp) and inner.op == "&":
                return self.kind(inner.expr, gen, depth)
            return "deref"
        if isinstance(n, c_ast.UnaryOp) and n.op == "&":
            return None
        if isinstance(n, c_ast.FuncCall):
            return "call"
        if isinstance(n, c_ast.BinaryOp) and n.op in ("+", "-", "|"):
            base = self.kind(n.left, gen, depth)
            return None if base is None else "arith:" + base.split(":")[-1]
        if isinstance(n, c_ast.ID):
            if n.name in self.params:
                return "param"
            if n.name not in self.locals:
                return "global"
            if depth > 2:
                return "local"
            for v in self.assigned.get(n.name, []):
                if gen.visit(strip(v)) in self.tested:
                    return None
                k = self.kind(v, gen, depth + 1)
                if k is not None:
                    return "local:" + k.split(":")[-1]
            return None          # only constants (or never assigned): a cursor the code steps itself
        return "other"

    def sites(self, gen):
        from m2c_pycparser import c_ast
        for call, parents in self.calls:
            if not call.args or not call.args.exprs:
                continue
            arg = call.args.exprs[0]
            text = gen.visit(strip(arg))
            if text in self.tested:
                continue
            ids = [strip(arg)]
            if isinstance(ids[0], c_ast.BinaryOp):
                ids.append(strip(ids[0].left))
            if any(isinstance(i, c_ast.ID) and i.name in self.tested for i in ids) \
                    or (len(ids) > 1 and gen.visit(ids[1]) in self.tested):      # `if (a[i]) ... PS1_P(a[i] + 0xA)`
                continue
            # the pointer local that takes the result: p = (T *)ps1_to_host(...); if (p != 0)
            taker = next((p for p in reversed(parents) if not isinstance(p, c_ast.Cast)), None)
            if isinstance(taker, c_ast.Assignment) and isinstance(taker.lvalue, c_ast.ID) \
                    and taker.lvalue.name in self.tested:
                continue
            if isinstance(taker, c_ast.Decl) and taker.name in self.tested:
                continue
            k = self.kind(arg, gen)
            if k is None:
                continue
            src = strip(arg)
            if isinstance(src, c_ast.BinaryOp):
                src = strip(src.left)
            if isinstance(src, c_ast.ID) and src.name in self.locals:
                vals = [strip(v) for v in self.assigned.get(src.name, []) if self.kind(v, gen) is not None]
                src = vals[0] if vals else src
            if isinstance(src, c_ast.UnaryOp) and src.op == "*" and isinstance(strip(src.expr), c_ast.UnaryOp) \
                    and strip(src.expr).op == "&":
                src = strip(strip(src.expr).expr)
            yield call.coord.file, call.coord.line, k, self.name, text, self.key(src, gen)


def unit_sites(root, rel, text):
    """[(file, line, kind, func, arg)] of one preprocessed unit, for the game functions defined in src/ (not src/pc/)."""
    from m2c_pycparser import c_ast
    from m2c_pycparser.c_generator import CGenerator
    ast = pc_check.parse_unit(text, rel)
    gen = CGenerator()
    out, nullable = [], {}
    for ext in ast.ext:
        if not isinstance(ext, c_ast.FuncDef):
            continue
        f = pc_check.tree_path(root, ext.coord.file) if ext.coord else None
        if f is None or not f.startswith("src/") or f.startswith("src/pc/"):
            continue
        fn = Func(ext, gen)
        for key, (file, line) in fn.nullable_keys(gen).items():
            nullable.setdefault(key, (pc_check.tree_path(root, file) or file, line, fn.name))
        for file, line, k, func, arg, key in fn.sites(gen):
            out.append((pc_check.tree_path(root, file) or file, line, k, func, arg, key))
    return out, nullable


def scan(root, sources, flags_of, jobs):
    """All sites of `sources` (repo-relative .c paths); SetupError if gcc or the parser fails on any of them."""
    from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
    with ThreadPoolExecutor(max(1, min(jobs, 16))) as ex:
        texts = list(ex.map(lambda rel: pc_check.preprocess(root, rel, flags_of(root, rel))[0], sources))
    if jobs > 1 and len(sources) > 1:
        # Avoid a forkserver listener in pymp-* during interpreter teardown.
        workers = max(1, min(jobs, 16, len(sources)))
        with ProcessPoolExecutor(max_workers=workers, mp_context=get_context("spawn")) as pool:
            found = list(pool.map(unit_sites, [root] * len(sources), sources, texts))
    else:
        found = [unit_sites(root, rel, t) for rel, t in zip(sources, texts)]
    sites = sorted(set().union(*(set(f[0]) for f in found))) if found else []
    nullable = {}
    for f in found:
        for key, where in sorted(f[1].items()):
            nullable.setdefault(key, where)
    return sites, nullable


def specific(key):
    """True for a key that names one slot (a field, or a named global or table), not a bare type (`<s32*>[]`, `*<u32*>`):
    a test of some `s32 *` for 0 says nothing about another."""
    return "->" in key or "." in key or re.match(r"[A-Za-z_]", key) is not None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("-j", "--jobs", type=int, default=16)
    ap.add_argument("--kinds", help="only these kinds (comma-separated; `local` matches every local:K)")
    ap.add_argument("--all", action="store_true",
                    help="every unguarded site, not only those whose source some function tests for 0")
    ap.add_argument("files", nargs="*")
    args = ap.parse_args(argv)
    root = pc_check.ROOT
    if args.files:
        sources = [Path(f).resolve().relative_to(root).as_posix() for f in args.files]
    else:
        sources = [p.relative_to(root).as_posix() for p in sorted((root / "src").rglob("*.c"))
                   if p.relative_to(root / "src").parts[0] not in pc_check.NOT_CHECKED_UNITS]
    flags_of = pc_check.gcc_flags_memo(root)
    try:
        found, nullable = scan(root, sources, flags_of, args.jobs)
    except pc_check.SetupError as e:
        print(f"nullslot: setup error: {e}", file=sys.stderr)
        return 2
    total = len(found)
    if not args.all:
        found = [s for s in found if s[5] in nullable and specific(s[5])]
    if args.kinds:
        want = set(args.kinds.split(","))
        found = [s for s in found if s[2] in want or s[2].split(":")[0] in want]
    for f, ln, k, func, arg, key in found:
        tf, tl, tfn = nullable.get(key, ("-", 0, "-"))
        print(f"nullslot: {f}:{ln}: {k}: {func}: {arg}   [{key}; tested at {tf}:{tl} {tfn}]")
    for k, n in sorted(Counter(s[2] for s in found).items()):
        print(f"nullslot: kind {k}: {n}")
    print(f"nullslot: {len(found)} sites in {len({s[0] for s in found})} files (report only; "
          f"{'all' if args.all else 'a source tested for 0 elsewhere'}; {total} unguarded follows in all)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
