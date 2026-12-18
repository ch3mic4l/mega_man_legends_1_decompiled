"""Resolve field sites in the PC preprocessor view, retaining original token identities."""
from collections import defaultdict
import io
import re
import secrets
import tokenize

import yaml

from m2c_pycparser import c_ast as C
from m2c_pycparser.c_lexer import CLexer
from mml_temp import scratch
from pc import pc_check


class Resolver(C.NodeVisitor):
    """Types are record nodes wrapped in ('ptr', T), ('ptr', T, 'array') or ('fn', T), or unknown.
    Bind names at their declaration, so a subsequent shadow cannot retype a use.
    A site the AST reads as an ordinary identifier (a variable, parameter, function or enumerator: `ID` node or
    declarator name) goes to `idents`: it names no member of any struct (m7-fieldtool3).
    """

    def __init__(self, args, sites, owners, definitions, clashes, idents, declared):
        self.args = args
        self.sites = sites
        self.owners = owners
        self.definitions = definitions
        self.clashes = clashes
        self.idents = idents
        self.declared = declared    # sites that declare a member of some record (the target's own: `definitions`)
        self.names = {}
        self.members = {}
        self.order = {}
        self.complete = {}

    def ident(self, name):
        if name in self.sites:
            self.idents.add(name)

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
        if isinstance(node, C.ArrayDecl):
            return ("ptr", self.resolve(node.type), "array")    # an aggregate for positional initialisers
        if isinstance(node, (C.PtrDecl, C.FuncDecl)):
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
                order = self.order[node] = []
                for decl in node.decls:
                    if isinstance(decl, C.Decl):
                        name = self.args.old if decl.name in self.sites else decl.name
                        fields[name] = (decl.name, self.resolve(decl.type))
                        order.append((decl.name, fields[name][1]))
                        if decl.name in self.sites:
                            self.declared.add(decl.name)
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
            self.ident(node.name)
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
        for param in getattr(node.args, "params", None) or ():
            if isinstance(param, C.Decl) and param.name:
                self.ident(param.name)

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
        self.ident(node.name)
        return self.names.get(("obj", node.name))

    def visit_Enumerator(self, node):
        self.ident(node.name)
        if node.value is not None:
            self.visit(node.value)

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

    def positions(self, typ):
        """The (name, type) members of a complete record in declaration order, for positional initialisers; None when
        `typ` is no record or has an unnamed member (an unnamed bit-field takes no position, an anonymous struct one)."""
        if not isinstance(typ, (C.Struct, C.Union)):
            return None
        order = self.order.get(self.complete.get(typ, typ))
        if order is None or any(name is None for name, _ in order):
            return None
        return [(self.args.old if name in self.sites else name, t) for name, t in order]

    @staticmethod
    def aggregate(typ):
        return isinstance(typ, (C.Struct, C.Union)) or (isinstance(typ, tuple) and typ[2:] == ("array",))

    def initializer(self, node, typ):
        if not isinstance(node, C.InitList):
            self.visit(node)
            return
        members = self.positions(typ)
        pos = 0     # the next positional member of a record; None once brace elision makes it unknown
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
                first = item.name[0] if item.name else None
                if members is not None and isinstance(first, C.ID):
                    name = self.args.old if first.name in self.sites else first.name
                    names = [n for n, _ in members]
                    pos = names.index(name) + 1 if name in names and len(item.name) == 1 else None
            elif members is None:
                # An array's element, or a type the resolver does not know (its designators stay unresolved).
                self.initializer(item, self.unwrap(typ))
            else:
                # Positional members (m7-fieldtool3): a braced item initialises the next member whole; a scalar item
                # initialises a scalar member, or a string literal a char array; any other scalar item elides
                # braces, after which the position is unknown and later designators stay unresolved.
                current = members[pos][1] if pos is not None and pos < len(members) else None
                string = isinstance(item, C.Constant) and item.type == "string"
                if isinstance(item, C.InitList) or not self.aggregate(current) or string:
                    self.initializer(item, current)
                    pos = None if pos is None else pos + 1
                else:
                    self.initializer(item, None)
                    pos = None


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


FIXTURES = "tests/fixtures/"
# The config formats whose comment syntax is known (m7-fieldtool3fix1); in any other config file no `#` is a comment.
PRESS_LIKE = (".press", ".txt")
YAML = (".yaml", ".yml")
# What makes the text before a `#` too rich to call the `#` a comment (m7-fieldtool3fix2, conservative rule): a quote
# character, a YAML node property (`!` tag, `&` anchor, `*` alias) or a flow collection (`[`, `{`). Such a line is not
# parsed: its OLD token stays unresolved.
NOT_PLAIN = re.compile(r"[\"'!&*\[{]")
# A `#` at the line start or after a blank: the only place a comment may start.
HASH = re.compile(r"(?:^|(?<=[ \t]))#")


def config_text(rel, source):
    """{(start, end): "config comment"} of the comments of a config file whose syntax is known; empty for any other file,
    so every OLD token there stays unresolved. A comment is a `#` at the line start or after a blank whose line holds,
    before it, none of NOT_PLAIN (m7-fieldtool3fix2). In YAML the `#` must also lie outside every token PyYAML's scanner
    reads (a quoted, plain or block scalar over several lines is one token), and a file it cannot scan has no comments.
    Anything else is data (fail closed)."""
    if not rel.endswith(YAML + PRESS_LIKE):
        return {}
    data = []
    if rel.endswith(YAML):
        try:
            data = [(t.start_mark.index, t.end_mark.index) for t in yaml.scan(source)]
        except yaml.YAMLError:
            return {}
    spans, off = {}, 0
    for line in source.splitlines(keepends=True):
        body = line.rstrip("\r\n")
        m = HASH.search(body)
        at = off + m.start() if m else None
        if m and not NOT_PLAIN.search(body[:m.start()]) and not any(a <= at < b for a, b in data):
            spans[at, off + len(body)] = "config comment"
        off += len(line)
    return spans


def python_text(source, type_name):
    """{(start, end): kind} of the comments and string literals of a Python test: kind `comment`, `string` (a literal that
    never names TYPE: a self-contained fixture), `typed` (a literal that names it, which the rename might have to
    follow) or `code`: each replacement field `{...}` of an f-/t-string (its expression runs, so an OLD token there is
    never text; only the literal parts around it are; m7-fieldtool3fix1) and an f-/t-string the tokenizer leaves whole.
    f-/t-strings span from their start to their end token. None when the file does not tokenize."""
    lines = source.splitlines(keepends=True)
    starts = [0]
    for line in lines:
        starts.append(starts[-1] + len(line))
    off = lambda rc: starts[rc[0] - 1] + rc[1]
    spans, opened, fields = {}, [], []
    names = re.compile(rf"\b{type_name}\b")
    try:
        for tok in tokenize.generate_tokens(io.StringIO(source).readline):
            kind = tokenize.tok_name.get(tok.type, "")
            if tok.type == tokenize.COMMENT:
                spans[off(tok.start), off(tok.end)] = "comment"
            elif tok.type == tokenize.STRING:
                whole = re.match(r"[A-Za-z]*[fFtT]", tok.string)
                spans[off(tok.start), off(tok.end)] = "code" if whole else "typed" if names.search(tok.string) else "string"
            elif kind.endswith("STRING_START"):
                opened.append(off(tok.start))
                fields.append([0, None])     # [brace depth, start of the open replacement field]
            elif kind.endswith("STRING_END") and opened:
                a, b = opened.pop(), off(tok.end)
                fields.pop()
                spans[a, b] = "typed" if names.search(source[a:b]) else "string"
            elif tok.type == tokenize.OP and fields and tok.string in ("{", "}"):
                field = fields[-1]
                if tok.string == "{":
                    if field[0] == 0:
                        field[1] = off(tok.start)
                    field[0] += 1
                elif field[0]:
                    field[0] -= 1
                    if field[0] == 0:
                        spans[field[1], off(tok.end)] = "code"
    except (tokenize.TokenError, SyntaxError, IndentationError):
        return None
    return None if opened else spans


def not_code(rel, source, pos, spans):
    """Why the token at `pos` of a non-C file is text and not code (m7-fieldtool3), or None: a comment of a config file
    (config_text), or a comment or a TYPE-free string literal of a Python test, outside any replacement field."""
    hits = [kind for (a, b), kind in (spans or {}).items() if a <= pos < b]
    if not hits or "code" in hits or "typed" in hits:
        return None
    if "config comment" in hits:
        return "config comment"
    return "test comment" if "comment" in hits else "test string names no TYPE"


def inventory(tree, work, args, sites, required, macros, probes, out, tally):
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
                tally["kept"] += 1
            continue
        if rel.startswith(FIXTURES):
            # tests/fixtures/ holds frozen bodies of past revisions (e.g. a function "at 55fa37b63") that tests read as text:
            # never the current tree's code, so listed, never edited, never blocking (m7-fieldtool3).
            for match in token.finditer(source):
                print(f"kept {rel}:{pc_check.line_of(source, match.start())}: fixture text (not code)", file=out)
                tally["kept"] += 1
            continue
        if rel.startswith("tests/") and rel not in codes and not re.search(rf"\b{args.type}\b", source):
            # A test script that never names TYPE holds self-contained fixtures (their own structs in strings); a test that
            # reads the tree's sources fails in the suite after the rename, so these are listed, never edited, never blocking.
            for match in token.finditer(source):
                print(f"kept {rel}:{pc_check.line_of(source, match.start())}: test text names no {args.type}", file=out)
                tally["kept"] += 1
            continue
        code = codes.get(rel, source)
        spans = (python_text(source, args.type) if not is_c and rel.endswith(".py")
                 else config_text(rel, source) if not is_c and rel.startswith("config/") else None)
        pieces = []
        start = 0
        for match in token.finditer(code):
            pos = match.start()
            why = None if is_c else not_code(rel, source, pos, spans)
            if why:
                print(f"kept {rel}:{pc_check.line_of(source, pos)}: {why}", file=out)
                tally["kept"] += 1
                continue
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
    return flags + FLOAT_TYPES


# glibc's <math.h> declares its functions for GCC's _FloatN types too, which the C99 parser does not know (a functest
# including <math.h> failed to parse, its sites all unresolved: m7-fieldtool3); as plain C types they parse alike.
FLOAT_TYPES = ["-D_Float16=float", "-D_Float32=float", "-D_Float64=double", "-D_Float128=long double",
               "-D_Float32x=double", "-D_Float64x=long double", "-D_Float128x=long double"]


def rename_field(tree, args, out):
    args.type = args.type.removeprefix("struct ").strip()
    if any(not re.fullmatch(r"[a-zA-Z_]\w*", word, re.ASCII) or word in CLexer.keyword_map
           for word in (args.type, args.old, args.new)):
        print("field: expected C identifiers", file=out)
        return 2
    sites, required, owners = {}, set(), defaultdict(set)
    definitions, clashes, idents, declared = set(), set(), set(), set()
    macros, probes, failed = {}, [], set()
    tally = defaultdict(int)
    with scratch("rename-field") as work:
        units = inventory(tree, work, args, sites, required, macros, probes, out, tally)

        def run(rel, stdin=None, name=None, extra=()):
            try:
                text, _ = pc_check.preprocess(work, rel if stdin is None else name, unit_flags(tree, rel) + list(extra), stdin=stdin)
                text = drop_type_compare(re.sub(r"\b__builtin_offsetof\b", "offsetof", text))
                ast = pc_check.parse_unit(text, name or rel)
            except pc_check.SetupError as error:
                print(f"field: {error}", file=out)
                return False
            Resolver(args, sites, owners, definitions, clashes, idents, declared).visit(ast)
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

    def where(marker):
        rel, pos = sites[marker]
        source = tree.read(rel)
        line = pc_check.line_of(source, pos)
        return f"{rel}:{line}:{pos - source.rfind(chr(10), 0, pos)}", source.splitlines()[line - 1].strip()

    edits = defaultdict(list)
    unresolved = 0
    for marker in sorted((required | owners.keys() | forced | idents | declared) - definitions, key=sites.get):
        choices = owners[marker]
        if not choices and marker in declared and marker not in forced:
            at, text = where(marker)
            print(f"skip {at}: other struct (declaration): {text}", file=out)
            tally["other"] += 1
            continue
        if marker in forced or (not choices and marker not in idents) or len(choices) > 1 or None in choices \
                or not choices <= sites.keys():
            at, text = where(marker)
            print(f"unresolved {at}: {text}", file=out)
            unresolved += 1
        elif not choices:
            # Read only as an identifier (a local, parameter or function of that name), never as a member access.
            at, text = where(marker)
            print(f"skip {at}: identifier, not a member: {text}", file=out)
            tally["identifier"] += 1
        elif choices == definitions:
            rel, pos = sites[marker]
            edits[rel].append(pos)
        else:
            # The member of another record that merely shares the name (m7-fieldtool3: listed, never edited).
            at, text = where(marker)
            other, _ = where(next(iter(choices)))
            print(f"skip {at}: other struct (member declared at {other}): {text}", file=out)
            tally["other"] += 1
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
    renamed = sum(map(len, edits.values()))
    print(f"field: sites: {renamed} renamed, {tally['other']} skipped (other struct), {tally['identifier']} skipped "
          f"(identifier), {tally['kept']} kept (not code), {unresolved} unresolved", file=out)
    if unresolved and not args.force_unresolved:
        print(f"field: {unresolved} unresolved site(s), nothing written (see --force-unresolved)", file=out)
        return 1
    if not args.dry_run:
        tree.apply()
    print(f"{'dry run' if args.dry_run else 'wrote'}: {len(edits)} file(s), {unresolved} unresolved", file=out)
    return 0
