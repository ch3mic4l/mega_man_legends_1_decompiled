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


def inventory(tree, work, args, sites, required):
    """Mark original identifier tokens before cpp, never infer columns from expanded
    text. Repeated macro expansions thus vote on the same source edit. Keep a
    separate raw inventory so even a site removed by #if requires a verdict.
    """
    token = re.compile(rf"\b{args.old}\b")
    prefix = "mml_field_" + secrets.token_hex(10) + "_"
    for rel in tree.files():
        if not rel.startswith(("src/", "include/", "tests/", "config/")):
            continue
        source = tree.read(rel)
        if source is None:
            continue
        is_c = rel.endswith((".c", ".h", ".inc"))
        if args.old not in source:
            if rel.endswith((".h", ".inc")):
                path = work / rel
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(source)
            continue
        code = pc_check.strip_text(source) if is_c else source
        code = re.sub(r"\\\r?\n", lambda m: " " * len(m[0]), code)
        pieces = []
        start = 0
        for match in token.finditer(code):
            pos = match.start()
            marker = prefix + str(len(sites))
            sites[marker] = (rel, pos)
            before = code[:pos]
            if not is_c or is_member_site(before):
                required.add(marker)
                # A macro body can have consumers in units with no literal OLD.
                # Never infer its type from the subset expanded here.
                if before.rsplit("\n", 1)[-1].lstrip().startswith("#"):
                    marker = args.old
            pieces.extend((source[start:pos], marker))
            start = match.end()
        if is_c:
            path = work / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("".join(pieces) + source[start:])
            if start:
                yield rel


def rename_field(tree, args, out):
    args.type = args.type.removeprefix("struct ").strip()
    if any(not re.fullmatch(r"[a-zA-Z_]\w*", word, re.ASCII) or word in CLexer.keyword_map
           for word in (args.type, args.old, args.new)):
        print("field: expected C identifiers", file=out)
        return 2
    sites, required, owners = {}, set(), defaultdict(set)
    definitions, clashes = set(), set()
    with scratch("rename-field") as work:
        units = list(inventory(tree, work, args, sites, required))
        # Prefer marked headers. Fall back to the original tree for dependencies
        # that cannot contain a token of interest.
        flags = ["-Iinclude", "-Isrc/pc", "-I.", "-I" + str(tree.root.resolve() / "include"),
                 "-I" + str(tree.root.resolve() / "src/pc"), "-I" + str(tree.root.resolve())]
        for rel in units:
            try:
                text, _ = pc_check.preprocess(work, rel, ["-iquote", str((tree.root / rel).resolve().parent), *flags])
                ast = pc_check.parse_unit(re.sub(r"\b__builtin_offsetof\b", "offsetof", text), rel)
            except pc_check.SetupError as error:
                print(f"field: {error}", file=out)
                continue
            Resolver(args, sites, owners, definitions, clashes).visit(ast)

    edits = defaultdict(list)
    unresolved = 0
    for marker in sorted(required | owners.keys(), key=sites.get):
        choices = owners[marker]
        if len(choices) != 1 or None in choices or not choices <= sites.keys():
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
