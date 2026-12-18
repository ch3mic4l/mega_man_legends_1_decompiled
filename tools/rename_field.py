"""Resolve field sites in the PC preprocessor view, retaining original token identities."""
from collections import defaultdict
import re
import secrets

from m2c_pycparser import c_ast as C
from m2c_pycparser.c_lexer import CLexer
from mml_temp import scratch
from pc import pc_check


class Resolver(C.NodeVisitor):
    """Types are record nodes wrapped in ('ptr', T) or ('fn', T), or unknown.
    Bind names at their declaration, so a subsequent shadow cannot retype a use.
    """

    def __init__(self, args, sites, owners, definitions, clashes):
        self.args = args
        self.sites = sites
        self.owners = owners
        self.definitions = definitions
        self.clashes = clashes
        self.names = {}
        self.members = {}
        self.complete = {}

    def member(self, record, name):
        record = self.complete.get(record, record)
        fields = self.members.get(record, {})
        if name in self.sites:
            self.owners[name].add(fields.get(self.args.old, (None, None))[0])
            name = self.args.old
        return fields.get(name, (None, None))[1]

    def target(self, record):
        record = self.complete.get(record, record)
        fields = self.members.get(record, {})
        if self.args.new in fields:
            self.clashes.add(str(record.coord))
        if self.args.old in fields:
            self.definitions.add(fields[self.args.old][0])

    def resolve(self, node):
        if isinstance(node, (C.TypeDecl, C.Typename)):
            return self.resolve(node.type)
        if isinstance(node, (C.ArrayDecl, C.PtrDecl, C.FuncDecl)):
            return ("fn" if isinstance(node, C.FuncDecl) else "ptr", self.resolve(node.type))
        if isinstance(node, C.IdentifierType):
            return self.names.get(("alias", " ".join(node.names)))
        if isinstance(node, (C.Struct, C.Union)):
            key = (type(node), node.name)
            if node.decls is None:
                return self.names.setdefault(key, node)
            if node not in self.members:
                if node.name:
                    prior = self.names.get(key)
                    if prior is not None and prior.decls is None:
                        self.complete[prior] = node
                    self.names[key] = node
                fields = self.members[node] = {}
                for decl in node.decls:
                    if isinstance(decl, C.Decl):
                        name = self.args.old if decl.name in self.sites else decl.name
                        fields[name] = (decl.name, self.resolve(decl.type))
                        self.visit(decl.type)
                if node.name == self.args.type:
                    self.target(node)
            return node

    def visit_Typedef(self, node):
        typ = self.resolve(node.type)
        self.names["alias", node.name] = typ
        if node.name == self.args.type:
            self.target(typ)
        self.visit(node.type)

    def visit_Decl(self, node):
        typ = self.resolve(node.type)
        if node.name:
            self.names["obj", node.name] = typ
        self.visit(node.type)
        if node.init:
            self.initializer(node.init, typ)
        if node.bitsize:
            self.visit(node.bitsize)

    def visit_Struct(self, node):
        self.resolve(node)

    visit_Union = visit_Struct

    def visit_FuncDecl(self, node):
        self.visit(node.type)  # prototype parameters never escape into the enclosing scope

    def visit_FuncDef(self, node):
        self.visit(node.decl)
        outer = self.names.copy()
        if node.decl.type.args:
            self.visit(node.decl.type.args)
        self.visit(node.body)
        self.names = outer

    def visit_Compound(self, node):
        outer = self.names.copy()
        self.generic_visit(node)
        self.names = outer

    visit_For = visit_Compound

    @staticmethod
    def unwrap(typ, kind="ptr"):
        if isinstance(typ, tuple) and typ[0] == kind:
            return typ[1]

    def visit_ID(self, node):
        return self.names.get(("obj", node.name))

    def visit_Cast(self, node):
        self.visit(node.expr)
        return self.resolve(node.to_type)

    def visit_UnaryOp(self, node):
        typ = self.visit(node.expr)
        if node.op == "*":
            return self.unwrap(typ)
        if node.op == "&":
            return ("ptr", typ)

    def visit_ArrayRef(self, node):
        self.visit(node.subscript)
        return self.unwrap(self.visit(node.name))

    def visit_StructRef(self, node):
        base = self.visit(node.name)
        return self.member(self.unwrap(base) if node.type == "->" else base, node.field.name)

    def visit_FuncCall(self, node):
        if isinstance(node.name, C.ID) and node.name.name == "offsetof":
            typename, path = node.args.exprs
            return self.designator(self.resolve(typename), path)
        if node.args:
            self.visit(node.args)
        return self.unwrap(self.visit(node.name), "fn")

    def designator(self, typ, path):
        if isinstance(path, C.ID):
            return self.member(typ, path.name)
        if isinstance(path, C.StructRef):
            return self.member(self.designator(typ, path.name), path.field.name)
        if isinstance(path, C.ArrayRef):
            self.visit(path.subscript)
            return self.unwrap(self.designator(typ, path.name))

    def visit_CompoundLiteral(self, node):
        typ = self.resolve(node.type)
        self.initializer(node.init, typ)
        return typ

    def initializer(self, node, typ):
        if not isinstance(node, C.InitList):
            self.visit(node)
            return
        for item in node.exprs or ():
            if isinstance(item, C.NamedInitializer):
                current = typ
                for part in item.name:
                    if isinstance(part, C.ID) and not isinstance(current, tuple):
                        current = self.member(current, part.name)
                    else:
                        self.visit(part)
                        current = self.unwrap(current)
                self.initializer(item.expr, current)
            else:
                # Positional struct initializers can elide braces. Don't guess a member.
                self.initializer(item, self.unwrap(typ))


def is_member_site(before):
    """True when the token at the end of `before` sits after `.`/`->` or as an
    argument of a call/macro wrapper (any position, allowing nested parens in
    earlier arguments, e.g. `IO(f, i)` or `STG_OFF(struct (A), f)`).
    """
    text = before.rstrip()
    if not text:
        return False
    if text.endswith(".") or text.endswith("->"):
        return True
    if text[-1] not in ("(", ","):
        return False
    depth = 0
    idx = len(text) - 1
    if text[idx] == ",":
        idx -= 1
        while idx >= 0:
            ch = text[idx]
            if ch == ")":
                depth += 1
            elif ch == "(":
                if depth == 0:
                    break
                depth -= 1
            elif ch in ";{}":
                return False
            idx -= 1
        if idx < 0:
            return False
    match = re.search(r"\b([a-zA-Z_]\w*)\s*$", text[:idx])
    return bool(match and match.group(1) not in CLexer.keyword_map)


# Offset forms a wrapper macro may expand to: `#define W(T, f) ((long)__builtin_offsetof(T, f))` or `((long)&((T *)0)->f)`
# (include/support.h, include/plwork.h, include/ovl/stgrec.h), or another such wrapper of the same two parameters.
OFFSET_BUILTINS = ("offsetof", "__builtin_offsetof")
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(\([^)]*\))?(.*)$", re.M)
CAST = r"\((?:(?:unsigned|signed|const)\s*)*(?:long|int|short|size_t|ptrdiff_t|[su](?:8|16|32)|u?int(?:8|16|32)|s?int(?:8|16|32))\)"
BASELINE = "config/lint_baseline/"


def offset_wrappers(defines):
    """The macro names whose body is an offset of their (type, member) parameters, to a fixed point; the builtins included."""
    names = set(OFFSET_BUILTINS)
    while True:
        grown = False
        for name, params, body in defines:
            if name in names or not params:
                continue
            parts = [p.strip() for p in params[1:-1].split(",")]
            if len(parts) != 2 or not all(re.fullmatch(r"[A-Za-z_]\w*", p) for p in parts):
                continue
            t, f = map(re.escape, parts)
            calls = "|".join(map(re.escape, sorted(names)))
            core = rf"(?:(?:{calls})\({t},{f}\)|&\(\({t}\*\)0\)->{f})"
            b = re.sub(r"\s+", "", body.strip())
            cast = re.sub(r"\\s\*|\\s\+", "", CAST)
            if b.count("(") == b.count(")") and re.fullmatch(rf"(?:\(|{cast})*{core}\)*", b):
                names.add(name)
                grown = True
        if not grown:
            return names


def wrapper_call(before, wrappers):
    """(type text, designator prefix) when OLD is the member argument of an offset wrapper call ending `before`, else None."""
    m = re.search(r"\b([A-Za-z_]\w*)\s*\(\s*([^,()]+?)\s*,\s*((?:[A-Za-z_]\w*\s*(?:\[[^\]]*\]\s*)*\.\s*)*)$", before)
    if m and m[1] in wrappers:
        return m[2], re.sub(r"\s+", "", m[3])


def macro_closure(names, defines):
    """`names` and every macro whose body names one of them, to a fixed point (a wrapper of a wrapper also expands the member)."""
    names = set(names)
    while True:
        more = {n for n, _, body in defines if n not in names and any(re.search(rf"\b{re.escape(m)}\b", body) for m in names)}
        if not more:
            return names
        names |= more


def inventory(tree, work, args, sites, required, macros, probes, out):
    """Mark original identifier tokens before cpp, never infer columns from expanded
    text. Repeated macro expansions thus vote on the same source edit. Keep a
    separate raw inventory so even a site removed by #if requires a verdict.
    Returns the units to preprocess: each .c file with a marked site, and every .c or .h
    file that names a macro whose body holds a site (its expansions vote; `macros`).
    """
    token = re.compile(rf"\b{args.old}\b")
    prefix = "mml_field_" + secrets.token_hex(10) + "_"
    codes, sources, defines = {}, {}, []
    for rel in tree.files():
        if not rel.startswith(("src/", "include/", "tests/", "config/")):
            continue
        source = tree.read(rel)
        if source is None:
            continue
        sources[rel] = source
        if rel.endswith((".c", ".h", ".inc")):
            code = re.sub(r"\\\r?\n", lambda m: " " * len(m[0]), pc_check.strip_text(source))
            codes[rel] = code
            defines += [(m[1], m[2], m[3]) for m in DEFINE.finditer(code)]
    wrappers = offset_wrappers(defines)
    marked = set()
    for rel, source in sources.items():
        is_c = rel in codes
        if args.old not in source:
            if rel.endswith((".h", ".inc")):
                path = work / rel
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(source)
            continue
        if rel.startswith(BASELINE):
            # The baseline keeps each finding's text at its BASE body; tools/lint_accepted.py applies a proved rename's map when
            # it matches (renamed_text), so these entries are never edited and never block (m7-fieldtool2).
            for match in token.finditer(source):
                print(f"kept {rel}:{pc_check.line_of(source, match.start())}: baseline text at its BASE "
                      f"(lint_accepted maps the rename)", file=out)
            continue
        if rel.startswith("tests/") and rel not in codes and not re.search(rf"\b{args.type}\b", source):
            # A test script that never names TYPE holds self-contained fixtures (their own structs in strings); a test that
            # reads the tree's sources fails in the suite after the rename, so these are listed, never edited, never blocking.
            for match in token.finditer(source):
                print(f"kept {rel}:{pc_check.line_of(source, match.start())}: test text names no {args.type}", file=out)
            continue
        code = codes.get(rel, source)
        pieces = []
        start = 0
        for match in token.finditer(code):
            pos = match.start()
            marker = prefix + str(len(sites))
            sites[marker] = (rel, pos)
            before = code[:pos]
            line = before.rsplit("\n", 1)[-1]
            if not is_c or is_member_site(before):
                required.add(marker)
            if is_c:
                define = re.match(r"[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)", line)
                if define:
                    # A macro body votes through every expansion in every unit that names it (macro_closure below).
                    macros[marker] = define[1]
                elif line.lstrip().startswith("#"):
                    marker = args.old    # another directive (#if): no expansion can type it
                else:
                    call = wrapper_call(before, wrappers)
                    if call:
                        # Also typed by a probe unit, which sees it even in an arm the PC view drops (#ifndef VERSION_PC).
                        probes.append((marker, rel, *call))
            pieces.extend((source[start:pos], marker))
            start = match.end()
        if is_c:
            path = work / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("".join(pieces) + source[start:])
            if start and rel.endswith(".c"):
                marked.add(rel)
    for marker, name in macros.items():
        macros[marker] = macro_closure({name}, defines)
    names = set().union(*macros.values())
    consumers = {rel for rel, code in codes.items()
                 if names and re.search(r"\b(?:" + "|".join(map(re.escape, sorted(names))) + r")\b", code)}
    for rel in consumers - marked:
        path = work / rel
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(sources[rel])
    return sorted(marked | consumers)


def drop_type_compare(text):
    """`text` with each `__builtin_types_compatible_p(...)` call (functest.h's FT_SAME_TYPE: GNU `__typeof__`, which the C99
    parser rejects) replaced by `1`: a type comparison names no member access."""
    out, pos = [], 0
    for m in re.finditer(r"\b__builtin_types_compatible_p\s*\(", text):
        if m.start() < pos:
            continue
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"(": 1, ")": -1}.get(text[i], 0)
            i += 1
        out.append(text[pos:m.start()] + "1")
        pos = i
    return "".join(out) + text[pos:]


def unit_flags(tree, rel):
    """The preprocessor flags of `rel`: the marked copies first, then the original tree for files with no token of interest.
    A src/pc/ file takes the PC build's own include path (tools/pc/configure_pc.py, PC_SRC_INCLUDES)."""
    dirs = ["include", "src/pc", "."]
    if rel.startswith("src/pc/"):
        from pc import configure_pc
        dirs = [f.removeprefix("-I") for f in configure_pc.PC_SRC_INCLUDES] + dirs
    root = tree.root.resolve()
    flags = (["-iquote", str((tree.root / rel).resolve().parent)] + ["-I" + d for d in dirs]
             + ["-I" + str(root / d) for d in dirs])
    if rel.startswith("src/pc/"):
        # configure_pc.repo_root_define's value (pc_main.c refuses to build without it), unquoted: no shell here
        flags.append(f'-DPC_REPO_ROOT="{root}"')
    return flags


def rename_field(tree, args, out):
    args.type = args.type.removeprefix("struct ").strip()
    if any(not re.fullmatch(r"[a-zA-Z_]\w*", word, re.ASCII) or word in CLexer.keyword_map
           for word in (args.type, args.old, args.new)):
        print("field: expected C identifiers", file=out)
        return 2
    sites, required, owners = {}, set(), defaultdict(set)
    definitions, clashes = set(), set()
    macros, probes, failed = {}, [], set()
    with scratch("rename-field") as work:
        units = inventory(tree, work, args, sites, required, macros, probes, out)

        def run(rel, stdin=None, name=None, extra=()):
            try:
                text, _ = pc_check.preprocess(work, rel if stdin is None else name, unit_flags(tree, rel) + list(extra), stdin=stdin)
                text = drop_type_compare(re.sub(r"\b__builtin_offsetof\b", "offsetof", text))
                ast = pc_check.parse_unit(text, name or rel)
            except pc_check.SetupError as error:
                print(f"field: {error}", file=out)
                return False
            Resolver(args, sites, owners, definitions, clashes).visit(ast)
            return True

        for rel in units:
            if not run(rel):
                failed.add(rel)
        # A site in the PS1-exact arm of `#ifdef NON_MATCHING` (TAIL-Q1: the refused exact C in the #else) is dropped by
        # the PC view: read the unit again without NON_MATCHING (still VERSION_PC), where that arm is the live one.
        # A macro consumer is read again too, even with no literal site of its own (m7-fieldtool2fix1): its #else may
        # expand a site-holding macro on another record; an alternate read that fails leaves its macros unresolved.
        names = set().union(*macros.values())
        expands = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(names))) + r")\b") if names else None
        for rel in units:
            if rel in failed or "NON_MATCHING" not in (tree.read(rel) or ""):
                continue
            consumer = expands is not None and expands.search(tree.read(rel) or "")
            if consumer or (rel.endswith(".c") and any(
                    sites[m][0] == rel and not owners.get(m) for m in required if m in sites)):
                if not run(rel, name=f"{rel} (without NON_MATCHING)", extra=["-UNON_MATCHING"]):
                    failed.add(rel)
        # An offset wrapper's member argument in an arm the PC view drops (STATIC_ASSERT(STG_OFF(T, OLD) ...) inside
        # #ifndef VERSION_PC): type it by the same resolver in a synthetic unit, the file's PC view plus one offsetof.
        for n, (marker, rel, typename, path) in enumerate(probes):
            if owners.get(marker):
                continue
            text = (f'#include "{(work / rel).resolve()}"\n'
                    f"static const long mml_field_probe_{n} = __builtin_offsetof({typename}, {path}{marker});\n")
            run(rel, text, f"{rel} (offset probe {n})")
        # A macro site is typed only when every unit that may expand it was read.
        forced = {marker for marker, names in macros.items()
                  if any(re.search(r"\b(?:" + "|".join(map(re.escape, sorted(names))) + r")\b", tree.read(rel) or "")
                         for rel in failed)}

    edits = defaultdict(list)
    unresolved = 0
    for marker in sorted(required | owners.keys() | forced, key=sites.get):
        choices = owners[marker]
        if marker in forced or len(choices) != 1 or None in choices or not choices <= sites.keys():
            rel, pos = sites[marker]
            source = tree.read(rel)
            line = pc_check.line_of(source, pos)
            print(f"unresolved {rel}:{line}:{pos - source.rfind(chr(10), 0, pos)}: "
                  f"{source.splitlines()[line - 1].strip()}", file=out)
            unresolved += 1
        elif choices == definitions:
            rel, pos = sites[marker]
            edits[rel].append(pos)
    if clashes:
        print(f"field: clash: {args.type} already has {args.new} at {sorted(clashes)}", file=out)
        return 2
    if len(definitions) != 1 or not definitions <= sites.keys():
        print(f"field: need one unambiguous definition of {args.type}.{args.old}", file=out)
        return 2
    rel, pos = sites[next(iter(definitions))]
    edits[rel].append(pos)
    for rel, positions in sorted(edits.items()):
        source = tree.read(rel)
        for pos in sorted(positions, reverse=True):
            print(f"{rel}:{pc_check.line_of(source, pos)}:{pos - source.rfind(chr(10), 0, pos)}: "
                  f"{args.old} -> {args.new}", file=out)
            source = source[:pos] + args.new + source[pos + len(args.old):]
        tree.set(rel, source)
    if unresolved and not args.force_unresolved:
        print(f"field: {unresolved} unresolved site(s), nothing written (see --force-unresolved)", file=out)
        return 1
    if not args.dry_run:
        tree.apply()
    print(f"{'dry run' if args.dry_run else 'wrote'}: {len(edits)} file(s), {unresolved} unresolved", file=out)
    return 0
