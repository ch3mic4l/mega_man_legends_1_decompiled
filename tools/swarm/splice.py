#!/usr/bin/env python3
"""splice.py: integrate a swarm patch into a file that moved since the worker started (m7-swpipe, part 3c; local orchestration, not committed).

  splice.py PATCH TARGET [-o OUT] [--base BASEFILE]   apply PATCH (a unified diff of ONE file, base -> worker's result) to TARGET (the same file at the
                                           swarm tip now) and print/write the result.  Exit 0 = applied, 1 = conflict (first stderr line
                                           "CONFLICT: <reason>"), 2 = usage or unreadable input.
  splice.py --snippet PATCH FUNC...        print what the patch contributes for FUNC...: the new declaration lines, then FUNC's definition
                                           (the near-miss file; a human reads it, permfarm.sh splices the whole PATCH again).

Why not `git apply -3`.  A worker converts function F by replacing the line  INCLUDE_ASM("...", F);  with C, and the INCLUDE_ASM lines of
neighbouring functions are adjacent lines.  A 3-way merge (or git apply with its context lines) treats two edits that touch next to each other
as a conflict, so two workers converting neighbours of one file would collide at integration.  Splice does not look at line numbers or
context to find its places: the lines a hunk REMOVES (the worker's INCLUDE_ASM lines, or the old text of an existing declaration or function it
edited) must be there in the target, and each is looked up by content (unique), then replaced.  Everything else the hunk ADDS is a declaration
or a definition:
  * the definition of F goes where  INCLUDE_ASM(F)  stands in the target (a patch that converts several adjacent functions at once is split
    per function, so it still applies when a neighbour between them was converted meanwhile);
  * a new declaration line is added ONCE: if the target already has the identical line before the insertion point it is dropped, if it has it
    after (the worker moved a declaration up) the later copy is removed; if the target declares the same name differently (another worker
    needed another type for the same global) that is a CONFLICT, the patch is refused with that reason (the worker brief explains it);
  * a hunk with removed lines other than INCLUDE_ASM (an edited existing declaration or C function) applies only if the target still has the
    removed lines verbatim exactly once; otherwise CONFLICT.
  * an edit INSIDE a function body is anchored to its function.  The hunk may not contain the definition head, so the enclosing function is read
    from the BASE file (the file as the worker saw it: `--base FILE`, the daemon takes it from the patch's recorded base revision) at the hunk's
    line numbers; the removed text must then be found, unchanged and unique, inside the SAME function of the target.  The scope of EVERY edit and
    of every insertion comes from its position in the base, never from the indentation of its text (an unindented `return 1;`, comment or
    directive inside a body is in that body all the same).  Without a base, or when the position cannot be established, an edit or an insertion
    is refused (it would otherwise land in any function that has the same text); only the conversion of an INCLUDE_ASM line needs no base.
    A pure insertion into a body is handled as an edit with its context lines, cut to the function.
  * function spans (base and target alike) come from a C token scan (`mask`) that follows the translation phases: backslash-newlines are joined
    first (a position map keeps the physical lines), then one lexer pass blanks comments, string and character literals (also inside a directive:
    `#define OPEN "/*"` opens no comment) and preprocessor lines, line positions kept, before braces and definition heads are recognised, so a `}` in a
    string or a comment does not end a function.  When the scan cannot close the file (an unterminated comment or literal, a stray or missing brace,
    e.g. an #if whose branches do not balance) or cannot be trusted (a raw string, a trigraph) the scope of an edit is unclear and the edit is refused; a
    plain INCLUDE_ASM conversion never needs the spans.
  * a braced top-level region that is no recognised function (a head the scan has no rule for, e.g. a K&R definition) and not provably data (an
    initializer, a struct/union/enum) is an OPAQUE region (`Spans.opaque`): an edit or an insertion overlapping one has no known scope and is refused;
    it never becomes a search of the whole file.
  * preprocessor conditionals are never deduplicated line by line: an inserted conditional region is kept whole (or refused when it is not
    balanced); only an identical `#include` / `typedef` at the top level (outside any #if) is dropped, and a declaration inside an #if in the target
    does not count as a declaration for a top-level one.
Whatever else could go wrong (a use before a declaration that the target lacks, a type mismatch) is caught by the daemon's build/compare.
"""
import re, sys

ASM = re.compile(r'^INCLUDE_ASM\("[^"]*",\s*([A-Za-z_]\w*)\);\s*$')
DECL = re.compile(r'^(?:extern\s+)?(?!return\b|typedef\b|struct\b|union\b|enum\b)[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?:\([^;{}]*\))?\s*;\s*$')
DEFHEAD_ANY = re.compile(r'^(?!(?:typedef|extern|return|if|for|while|switch|else|do)\b|(?:struct|union|enum)\s*\{)(?:[A-Za-z_][\w \t\*]*?\b)?(?!(?:int|char|short|long|float|double|void|unsigned|signed|const|volatile|sizeof|struct|union|enum)\b)([A-Za-z_]\w*)\s*\(')
DEFHEAD_FP = re.compile(r'^[A-Za-z_][\w \t\*]*?\(\s*\*[\s\*]*([A-Za-z_]\w*)\s*\(')      # a function returning a function pointer: `void (*F(u32 a))(void) {`
DEFHEAD = re.compile(r'^(?!(?:typedef|extern|return|if|for|while|switch|else|do|struct|union|enum|static\s+const)\b)[A-Za-z_][\w \t\*]*?\b([A-Za-z_]\w*)\s*\(')


class Conflict(Exception):
    pass


def parse_patch(text):
    """-> list of groups (old, new, before_ctx, after_ctx). The patch must be for one file. Each hunk is cut into top-level ITEMS (a whole
    function definition, or one other line) on its old side and its new side, and the two item sequences are aligned (difflib); a group is
    one run of items that differ: OLD and NEW are line lists, NEW_ITEMS the item list of the new side. A diff cuts a converted function at its
    blank lines (it shares them as context with the next INCLUDE_ASM line), so the alignment must be done on whole items, not on diff lines."""
    import difflib
    lines = text.split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    if sum(1 for l in lines if l.startswith("--- ")) > 1:
        raise Conflict("the patch changes more than one file")
    groups, i = [], 0
    while i < len(lines):
        if not lines[i].startswith("@@"):
            i += 1; continue
        hm = re.match(r"@@ -(\d+)", lines[i]); hstart = int(hm.group(1)) if hm else None
        i += 1
        o, n = [], []
        while i < len(lines) and not lines[i].startswith(("@@", "--- ", "diff ")):
            b = lines[i]; i += 1
            tag, rest = (b[:1] or " "), b[1:]
            if tag in " -": o.append(rest)
            if tag in " +": n.append(rest)
        oi, ni = split_items(o), split_items(n)
        offs, acc_ = {}, 0
        for it in oi:
            offs[id(it)] = acc_; acc_ += len(it[2])
        def at_(k):      # the absolute (1-based) line of the old item k (or of the insertion point before it), None without line numbers
            if hstart is None: return None
            return hstart + (offs[id(oi[k])] if k < len(oi) else acc_)
        key = lambda it: (it[0], tuple(it[2]))
        # blank lines are junk: they never anchor a match (else the blank line before the new definition pairs with the one after the old
        # INCLUDE_ASM line and the definition ends up in a group of its own), they only extend a match of real lines
        sm = difflib.SequenceMatcher(lambda k: k[0] == 'line' and not k[1][0].strip(), [key(x) for x in oi], [key(x) for x in ni], autojunk=False)
        flat = lambda its: [l for it in its for l in it[2]]
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == "equal":
                continue
            o_items, n_items = oi[i1:i2], ni[j1:j2]
            before, after = flat(oi[max(0, i1 - 3):i1]), flat(oi[i2:i2 + 3])
            so, sn = segments(o_items), segments(n_items)
            if tag == "replace" and len(so) == len(sn) and len(so) > 1:     # blank-separated pieces that pair up one to one: independent groups
                for a_, b_ in zip(so, sn):
                    groups.append((flat(a_), b_, before, after, a_, at_(oi.index(a_[0]))))
            else:
                groups.append((flat(o_items), n_items, before, after, o_items, at_(i1)))
    return groups


def segments(items):
    """items cut at blank-line items (the blank lines dropped): [[item...], ...]"""
    out, cur = [], []
    for it in items:
        if it[0] == "line" and not it[2][0].strip():
            if cur: out.append(cur); cur = []
        else:
            cur.append(it)
    if cur: out.append(cur)
    return out


BSL = re.compile(r"\\[ \t\r\f\v]*$")
TRIGRAPH = re.compile(r"\?\?[=/'()!<>-]")
RAWPFX = re.compile(r"(?:u8|u|U|L)?R")
BLANKS = " \t\r\f\v"
INCLUDE_HEAD = re.compile(r"(?:#|%:)[ \t\r\f\v]*(?:include|include_next|import)[ \t\r\f\v]*")


def mask(lines):
    """-> (masked lines, dirty).  The lines with every comment, the contents of every string and character literal (the quotes stay) and every
    preprocessor directive (also its continuation lines) replaced by spaces: same length, same line positions.
    The scan follows the translation phases: backslash-newlines (also with blanks before the newline, as GNU cpp accepts them) are joined FIRST, with a
    map from every joined character back to its physical line and column, then ONE lexer pass reads the joined text: comments, string and character
    literals are recognised everywhere, inside a directive too (`#define OPEN "/*"` opens no comment), and a `/\\<newline>*` is a comment opener.
    dirty: the scan cannot be trusted, because a block comment or a literal is not closed, a raw string prefix (R"x(...)x" is lexed differently by the
    compiler) or a trigraph (`??/` is a backslash under some -std) is present, so no scope read from it is."""
    out = [list(l) for l in lines]
    chars, where = [], []                       # the joined text and, per character, (physical line, column)
    for k, l in enumerate(lines):
        m = BSL.search(l)
        end = m.start() if m else len(l)
        if m:
            for c in range(end, len(l)):
                out[k][c] = " "                 # the splice itself is not a token
        chars.extend(l[:end]); where.extend((k, c) for c in range(end))
        if not m:
            chars.append("\n"); where.append((k, len(l)))
    L = "".join(chars)
    n = len(L)
    dirty = bool(TRIGRAPH.search("\n".join(lines)))

    def blank(i, j):
        for q in range(i, j):
            if L[q] != "\n":
                k, c = where[q]; out[k][c] = " "

    i, bol, pp_from = 0, True, None             # bol: only blanks and comments so far on this logical line; pp_from: where a directive began
    while i < n:
        c = L[i]
        if c == "\n":
            if pp_from is not None: blank(pp_from, i); pp_from = None
            i += 1; bol = True; continue
        if c in BLANKS:
            i += 1; continue
        if L.startswith("/*", i):
            j = L.find("*/", i + 2)
            if j < 0:
                blank(i, n); dirty = True; i = n
            else:
                blank(i, j + 2); i = j + 2
            continue
        if L.startswith("//", i):
            j = L.find("\n", i)
            j = n if j < 0 else j
            blank(i, j); i = j; continue
        if bol:
            bol = False
            if c == "#" or L.startswith("%:", i): pp_from = i
        if c in "\"'":
            j = i + 1
            while j < n and L[j] != c and L[j] != "\n":
                j += 2 if L[j] == "\\" and j + 1 < n and L[j + 1] != "\n" else 1
            if j < n and L[j] == c:
                blank(i + 1, j); i = j + 1
            else:
                blank(i + 1, j); i = j                        # not closed on its line
                if pp_from is None: dirty = True              # (in a directive the whole logical line is blanked anyway: `#error don't`)
        elif c == "<" and pp_from is not None and INCLUDE_HEAD.fullmatch(L[pp_from:i]):
            j = L.find(">", i)
            e = L.find("\n", i); e = n if e < 0 else e
            i = j + 1 if 0 <= j < e else i + 1                # a header name `<a/*b.h>` is one token: no comment inside it
        elif c.isalpha() or c == "_":
            j = i + 1
            while j < n and (L[j].isalnum() or L[j] == "_"): j += 1
            if j < n and L[j] == '"' and RAWPFX.fullmatch(L[i:j]): dirty = True
            i = j
        elif c.isdigit() or (c == "." and i + 1 < n and L[i + 1].isdigit()):
            j = i + 1                                           # a pp-number (digit separators `1'0` included: not a character literal)
            while j < n:
                d = L[j]
                if d in "eEpP" and j + 1 < n and L[j + 1] in "+-": j += 2
                elif d.isalnum() or d in "_.": j += 1
                elif d == "'" and j + 1 < n and (L[j + 1].isalnum() or L[j + 1] == "_"): j += 1
                else: break
            i = j
        else:
            i += 1
    if pp_from is not None: blank(pp_from, n)
    return ["".join(r) for r in out], dirty


def spans_clear(masked, dirty):
    """True when the masked file closes: the scan is not dirty, the braces never go below zero and end at zero"""
    if dirty:
        return False
    d = 0
    for l in masked:
        d += l.count("{") - l.count("}")
        if d < 0:
            return False
    return d == 0


def def_end(masked, i):
    """the index of the last line of the function definition whose head starts on line I, or None when the text from there is not one: the first
    `;` or `=` outside parentheses before the opening brace ends the search (a declaration, an initializer), else the matching closing brace"""
    paren = depth = 0
    started = False
    for j in range(i, len(masked)):
        for c in masked[j]:
            if c == "(":
                paren += 1
            elif c == ")":
                paren -= 1
            elif not started:
                if paren <= 0 and c in ";=":
                    return None
                if c == "{" and paren <= 0:
                    started = True; depth = 1
            elif c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    return j
    return None


def split_items(lines, masked=None):
    """lines -> [("def", name, [lines]) | ("line", None, [line])]: a top-level function definition (a head with at most leading blanks, found at brace
    depth zero, up to its closing brace) or a single other line.  Heads and braces are read from the MASKED lines (comments, strings and preprocessor
    lines blanked), the items keep the original text."""
    whole = masked is not None          # a whole file: brace depth is known; a hunk's fragment may begin inside a body, so only heads are looked for
    if masked is None:
        masked = mask(lines)[0]
    items, i, depth = [], 0, 0
    while i < len(lines):
        l, ml = lines[i], masked[i]
        s = ml.lstrip()
        m = (DEFHEAD_ANY.match(s) or DEFHEAD_FP.match(s)) if (depth == 0 if whole else ml[:1] not in (" ", "\t")) and s and s[0] not in "#/}*{" and not l.startswith("INCLUDE_") else None
        j = def_end(masked, i) if m else None
        if j is not None:
            items.append(("def", m.group(1), lines[i:j + 1])); i = j + 1; continue
        items.append(("line", None, [l])); depth += ml.count("{") - ml.count("}"); i += 1
    return items


DATA_FIRST = {"struct", "union", "enum", "typedef"}
QUALS = {"static", "const", "extern", "volatile", "register", "inline", "__extension__"}
ATTR = re.compile(r"__attribute__\s*\(\(.*?\)\)")


def is_data_head(pre):
    """True when the text before a top-level `{` can only be a data definition: an initializer (`=` outside parentheses), or a struct / union / enum
    / typedef without a parameter list.  Anything else is a function body (or something not understood: treated as one)."""
    pre = ATTR.sub(" ", pre)
    p = 0
    for c in pre:
        p += c == "("
        p -= c == ")"
        if c == "=" and p <= 0:
            return True
    words = [w for w in re.findall(r"[A-Za-z_]\w*", pre) if w not in QUALS]
    return bool(words) and words[0] in DATA_FIRST and "(" not in pre


def opaque_regions(masked, spans):
    """[(first line, last line)] of the top-level braced regions that are neither inside a recognised function (SPANS) nor provably data: bodies whose
    head the scan did not understand.  The region starts at the first line of its statement.  An edit or an insertion overlapping one has no
    known scope and is refused."""
    out = []
    depth, pre, pre_line, open_line = 0, [], None, None
    for k, l in enumerate(masked):
        for c in l:
            if depth == 0:
                if c == "{":
                    depth = 1; open_line = k
                    if pre_line is None: pre_line = k
                elif c in ";}":
                    pre, pre_line = [], None
                else:
                    pre.append(c)
                    if pre_line is None and not c.isspace(): pre_line = k
            elif c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    owned = any(a <= open_line <= b for a, b, _ in spans)
                    if not owned and not is_data_head("".join(pre)):
                        out.append((pre_line, k))
                    pre, pre_line = [], None
        if depth == 0:
            pre.append(" ")
    return out


BUILTIN = {"int", "char", "short", "long", "float", "double", "void", "unsigned", "signed"}


def norm_params(p):
    out = []
    for a in re.split(r",", p):
        a = re.sub(r"\s+", " ", re.sub(r"\s*\*\s*", " * ", a)).strip()
        w = a.split(" ")
        if len(w) >= 2 and re.fullmatch(r"[A-Za-z_]\w*", w[-1]) and w[-1] not in BUILTIN and (w[-2] == "*" or w[-2] not in {"unsigned", "signed", "struct", "union", "enum", "const"}):
            w = w[:-1]                                  # a parameter name
        out.append(" ".join(w))
    return ",".join(out)


def norm_decl(l):
    s = re.sub(r"\s+", " ", l.strip().rstrip(";").rstrip("{")).strip()
    s = re.sub(r"^extern ", "", s)
    s = re.sub(r"\[[^\]]*\]", "[]", s)
    m = re.match(r"^(.*?)\((.*)\)\s*$", s)
    if m:                                               # a function: parameter names do not count; `()` and `(void)` alike
        ps = m.group(2).strip()
        s = re.sub(r"\s*\*\s*", " * ", m.group(1)).strip() + "(" + ("" if ps in ("", "void") else norm_params(ps)) + ")"
    else:
        s = re.sub(r"\s*\*\s*", " * ", s).strip()
    return re.sub(r"\s+", " ", s)


def decl_name(l):
    m = DECL.match(l.strip()) if l and l[0] not in " \t" else None
    return m.group(1) if m else None


def find_block(T, block):
    """indices where the lines BLOCK occur contiguously in T"""
    n = len(block)
    return [i for i in range(len(T) - n + 1) if T[i:i + n] == block]


def unique_block(T, block, before, after, what):
    hits = find_block(T, block)
    if len(hits) > 1:
        def score(i):
            s = 0
            for k, c in enumerate(reversed(before)):
                if i - 1 - k >= 0 and T[i - 1 - k] == c: s += 1
            for k, c in enumerate(after):
                if i + len(block) + k < len(T) and T[i + len(block) + k] == c: s += 1
            return s
        hits.sort(key=score, reverse=True)
        if score(hits[0]) == score(hits[1]):
            raise Conflict(f"{what} occurs {len(hits)} times in the target and the context does not decide")
        hits = hits[:1]
    if not hits:
        raise Conflict(f"{what} is not in the target any more (changed or already converted meanwhile)")
    return hits[0]


COND_OPEN = re.compile(r"^\s*#\s*(if|ifdef|ifndef)\b")
COND_MID = re.compile(r"^\s*#\s*(else|elif)\b")
COND_END = re.compile(r"^\s*#\s*endif\b")


def cond_depths(lines):
    """depth[i] = the number of open #if blocks at line i (a directive line itself counts at the depth outside its block for #if, inside for #else/#endif's partner);
    raises Conflict when the lines are not balanced"""
    out, d = [], 0
    for l in lines:
        if COND_OPEN.match(l):
            out.append(d); d += 1
        elif COND_MID.match(l) or COND_END.match(l):
            if d <= 0:
                raise Conflict("unsupported conditional insertion: `%s` closes a block the inserted text does not open" % l.strip())
            if COND_END.match(l): d -= 1
            out.append(d + (0 if COND_END.match(l) else 1))
        else:
            out.append(d)
    if d:
        raise Conflict("unsupported conditional insertion: an #if of the inserted text is not closed in it")
    return out


def cond_depths_loose(lines):
    """the same for a whole target file, never raising (a negative or unclosed block is just counted as is)"""
    out, d = [], 0
    for l in lines:
        if COND_OPEN.match(l):
            out.append(d); d += 1
        elif COND_END.match(l):
            d = max(0, d - 1); out.append(d)
        elif COND_MID.match(l):
            out.append(d)
        else:
            out.append(d)
    return out


class Spans(list):
    """the function spans [(first index, last index, name)] of a file; .clear says whether the token scan closed the file (else no scope is trusted);
    .opaque the line ranges of the top-level braced regions that are no recognised function and not provably data (their scope is unknown)"""
    clear = True
    opaque = ()

    def in_opaque(self, k):
        return any(a <= k <= b for a, b in self.opaque)


def fn_spans(lines):
    """[(first index, last index, name)] of the top-level function definitions of a file, from the token scan"""
    masked, op = mask(lines)
    spans, k = Spans(), 0
    for kind, name, body in split_items(lines, masked):
        if kind == "def": spans.append((k, k + len(body) - 1, name))
        k += len(body)
    spans.clear = spans_clear(masked, op)
    spans.opaque = opaque_regions(masked, spans) if spans.clear else []
    return spans


def body_like(l):
    """a line that can only be inside a body or a braced initializer (indented, or a lone brace); NOT used to decide a scope (only whether a top-level
    insertion is an edit of an initializer)"""
    return bool(l.strip()) and (l[0] in " \t" or l.strip() in ("{", "}"))


class Splicer:
    def __init__(self, T):
        self.T = T
        self.repl = {}      # index of a target line -> list of lines replacing it (and the following `skip` lines)
        self.skip = {}      # index -> number of following lines also replaced
        self.ins = {}       # index -> lines inserted before that line
        self.delete = set()
        self.asmline = {}
        self.mT = mask(T)[0]                    # a line that is only (inside) a comment is blank here: it declares nothing and is no INCLUDE_ASM
        for i, l in enumerate(T):
            m = ASM.match(l)
            if m and self.mT[i].strip(): self.asmline.setdefault(m.group(1), []).append(i)
        self.firstpos = None
        self.depth = cond_depths_loose(T)

    def asmline_idx(self):
        return {i for v in self.asmline.values() for i in v}

    def declared(self):
        """name -> [(index, line)] of the column-0 declaration lines and definition heads of the target"""
        d = {}
        for i, l in enumerate(self.T):
            if i in self.repl and i not in self.asmline_idx():        # an edit already queued: its new first line stands for the old one
                if not self.repl[i]:
                    continue                                       # the patch deletes this line (a moved declaration)
                l = self.repl[i][0]
            if i not in self.repl and not self.mT[i].strip():
                continue                                           # inside a comment, or blank
            n = decl_name(l)
            if n is None:
                m = DEFHEAD.match(l) if l and l[0] not in " \t#/}*{" else None
                if m and "(" in l and not l.rstrip().endswith(";"): n = m.group(1)
            if n: d.setdefault(n, []).append((i, l))
        return d

    def add_decls(self, lines, pos, declared):
        """queue the declaration lines LINES for insertion before target index POS; returns the lines to emit there (deduplicated)"""
        out = []
        ld = cond_depths(lines)      # raises on an unbalanced conditional: such an insertion is refused, not guessed
        for l, d in zip(lines, ld):
            if not l.strip():
                out.append(l); continue
            inblock = d > 0 or COND_OPEN.match(l) or COND_MID.match(l) or COND_END.match(l)
            n = decl_name(l)
            if n is not None:
                have = declared.get(n, [])
                same = [(i, t) for i, t in have if norm_decl(t) == norm_decl(l)]
                if have and not same:
                    raise Conflict(f"the patch declares {n} as `{l.strip()}` but the target has `{have[0][1].strip()}` (line {have[0][0] + 1}); "
                                   f"the other worker's declaration stands: re-read the file ('start') and use that one")
                same = [(i, t) for i, t in same if self.depth[i] == 0]      # a declaration inside an #if of the target is not a top-level one
                if same and not inblock:
                    if any(i < pos for i, _ in same):
                        continue                            # already declared (or defined) above the insertion point
                    moved = [i for i, t in same if t.strip().endswith(";")]
                    if moved:
                        for i in moved:
                            self.delete.add(i)              # declared below: the worker moved it up, move it here
                    # a definition below needs the prototype above: the line is added
            elif not inblock:
                s = l.strip()
                if s.startswith(("#include", "typedef")) and any(t.strip() == s and self.depth[i] == 0 for i, t in enumerate(self.T[:pos])):
                    continue                                # an identical top-level #include / typedef above (outside any #if)
            out.append(l)
        return out


def flat_items(items):
    return [l for it in items for l in it[2]]


def locate(base, old, ostart, bspans):
    """the index in BASE of the line block OLD: at the hunk's line number when the text is there, else the nearest identical block (refused when the
    drifted hits lie in several functions)"""
    k0 = ostart - 1
    if base[k0:k0 + len(old)] != old:       # the line numbers drifted (the patch's base is not exactly this file): the nearest place with the same text
        hits = find_block(base, old)
        if not hits:
            raise Conflict("the text the patch edits is not in the base revision either (is it the right base?): cannot place the edit")
        if len({next((n for x, y, n in bspans if x <= h <= y), None) for h in hits}) > 1:
            raise Conflict("the text the patch edits occurs in several functions of the base and its line numbers drifted: cannot place the edit")
        k0 = min(hits, key=lambda h: abs(h - k0))
    return k0


def need_base(base, ostart, what, bspans):
    if base is None or ostart is None:
        raise Conflict("cannot tell which function the edit of `%s` lies in (no base revision is known): refused rather than placed by its text alone" % what[:50])
    if not bspans.clear:
        raise Conflict("cannot tell which function the edit of `%s` lies in (the base's braces, comments or strings do not close: the function boundaries are unclear)" % what[:50])


def edit_scope(old, ostart, base, bspans):
    """The function an edit lies in: its name, or None for top level text (a declaration, a directive, a definition the hunk holds whole). Read from
    the BASE position of the removed text, whatever its indentation: a function that the removed lines cover entirely counts as top level text,
    a function they cover in part is the scope; more than one such function, or one together with top level text, is refused."""
    what = next((l for l in old if l.strip()), "")
    need_base(base, ostart, what, bspans)
    k0 = locate(base, old, ostart, bspans)
    k1 = k0 + len(old) - 1
    partial, top = set(), False
    for k in range(k0, k1 + 1):
        if not old[k - k0].strip():
            continue
        if bspans.in_opaque(k):
            raise Conflict("the edit of `%s` lies in a braced region of the base whose function the scan could not identify: refused" % what.strip()[:50])
        sp = next(((a, b, n) for a, b, n in bspans if a <= k <= b), None)
        if sp is None or (k0 <= sp[0] and sp[1] <= k1):
            top = True                                      # top level text, or inside a definition that the edit holds whole
        else:
            partial.add(sp[2])
    if len(partial) > 1 or (partial and top):
        raise Conflict("the edit of `%s` spans %s: refused" % (what.strip()[:50], "several functions" if len(partial) > 1 else "a function body and top level text"))
    return partial.pop() if partial else None


def insertion_scope(before, after, ostart, base, bspans):
    """-> (scope, bl, al, ostart_of_bl): where an insertion lies. Inside a function F (strictly between its head and its closing line) the context lines are
    cut to F; scope is F's name. At top level scope is None and the context is as given."""
    what = next((l for l in before + after if l.strip()), "an insertion")
    need_base(base, ostart, what, bspans)
    ctx = list(before) + list(after)
    if any(l.strip() for l in ctx):
        k0 = locate(base, ctx, ostart - len(before), bspans)
        p = k0 + len(before)
    else:
        p = ostart - 1
    if any(a < p <= b for a, b in bspans.opaque):
        raise Conflict("the insertion near `%s` lies in a braced region of the base whose function the scan could not identify: refused" % what.strip()[:50])
    sp = next(((a, b, n) for a, b, n in bspans if a < p <= b), None)
    if sp is None:
        return None, list(before), list(after), ostart - len(before)
    a, b, n = sp
    nb, na = min(len(before), p - a), min(len(after), b + 1 - p)
    return n, (list(before)[len(before) - nb:] if nb else []), list(after)[:na], p - nb + 1


def splice(patch_text, T, base=None):
    groups = parse_patch(patch_text)
    S = Splicer(T)
    bspans = fn_spans(base) if base is not None else Spans()
    tspans = fn_spans(T)
    in_fn = lambda i: any(a <= i <= b for a, b, _ in tspans) or tspans.in_opaque(i)
    plan = []   # ("conv", funcs, new_items) | ("ins", new_lines, before, after) | ("edit", old, new, before, after, scope)
    for old, new_items, before, after, old_items, ostart in groups:
        asm_old = [ASM.match(l).group(1) for l in old if ASM.match(l)]
        others = [l for l in old if l.strip() and not ASM.match(l)]
        newf = flat_items(new_items)
        if asm_old and not others:
            plan.append(("conv", asm_old, new_items))
        elif not others and not any(l.strip() for l in newf):
            continue                       # only blank lines removed or added
        elif not others:
            # a pure insertion (blank lines it replaces are not kept): where it lies comes from its position in the base
            scope, bl, al, bstart = insertion_scope(before, after, ostart, base, bspans)
            if scope is not None or any(body_like(l) for l in newf if l.strip()):
                # inside a function, or a line of a braced initializer: an edit of its neighbouring lines, anchored to its function (or, at top level, by the text)
                if not any(l.strip() for l in bl + al):
                    raise Conflict("cannot place an insertion into a body: the patch has no context lines around it")
                plan.append(("edit", bl + al, bl + newf + al, bl, al, scope))
            else:
                plan.append(("ins", newf, before, after))
        else:
            plan.append(("edit", old, newf, before, after, edit_scope(old, ostart, base, bspans)))
    # 1. edits of existing text first (the removed lines must still be there verbatim): the declarations below see their result
    for p in plan:
        if p[0] != "edit":
            continue
        _, old, new, before, after, scope = p
        if any(ASM.match(l) for l in old):
            raise Conflict("a hunk mixes INCLUDE_ASM lines with other removed text: " + old[0].strip()[:60])
        what = "the text the patch edits (" + next((l for l in old if l.strip()), "").strip()[:50] + ")"
        if not tspans.clear:
            raise Conflict("cannot place the edit of `%s`: the target's braces, comments or strings do not close (the function boundaries are unclear)" % what[:60])
        if scope is None:
            at = unique_block(S.T, old, before, after, what)
            if any(a <= at + len(old) - 1 and at <= b for a, b in tspans.opaque):
                raise Conflict("%s lies in a braced region of the target whose function the scan could not identify: refused" % what)
            for a, b, n in tspans:                # top level text must not be found inside a function (unless the edit holds the whole definition)
                if a <= at + len(old) - 1 and at <= b and not (at <= a and b <= at + len(old) - 1):
                    raise Conflict("%s lies in the function %s of the target, but in the base at top level: refused" % (what, n))
        else:
            sp = [(a, b) for a, b, n in tspans if n == scope]
            if len(sp) != 1:
                raise Conflict("the function %s the patch edits is %s in the target" % (scope, "not there any more" if not sp else "defined %d times" % len(sp)))
            a, b = sp[0]
            at = a + unique_block(S.T[a:b + 1], old, before, after, what + " in " + scope)
        for k in range(len(old)):
            if (at + k) in S.repl or any(at + k == j + 1 + m for j, c in S.skip.items() for m in range(c)):
                raise Conflict("two hunks of the patch edit the same lines")
        S.repl[at] = list(new); S.skip[at] = len(old) - 1
    declared = S.declared()
    # 2. conversions: INCLUDE_ASM(F) -> the definition of F; the rest of the group's text (declarations, helper definitions) goes before F
    for p in plan:
        if p[0] != "conv":
            continue
        _, funcs, new_items = p
        defs = {name: body for kind, name, body in new_items if kind == "def"}
        for f in funcs:
            if f not in defs:
                raise Conflict(f"the patch removes INCLUDE_ASM of {f} but has no definition of it")
            hits = S.asmline.get(f, [])
            if not hits:
                raise Conflict(f"INCLUDE_ASM of {f} is not in the target (already converted, or the file has no such function)")
            if len(hits) > 1:
                raise Conflict(f"INCLUDE_ASM of {f} occurs {len(hits)} times in the target")
        first = S.asmline[funcs[0]][0]
        acc, last = [], None
        for kind, name, body in new_items:
            if kind == "def" and name in funcs:
                at = S.asmline[name][0]
                if at in S.repl:
                    raise Conflict(f"INCLUDE_ASM of {name} is replaced twice by the patch")
                acc = S.add_decls(acc, first if last is None else at, declared)
                if not any(l.strip() for l in acc):
                    acc = []                                  # everything was a duplicate: no stray blank lines left
                S.repl[at] = acc + body; acc, last = [], at
            else:
                acc.extend(body)
        if any(l.strip() for l in acc):                       # text after the last definition
            S.repl[last] = S.repl[last] + S.add_decls(acc, last, declared)
    # 3. pure insertions (declarations): after the context line they followed, else before the first converted function
    for p in plan:
        if p[0] != "ins":
            continue
        _, new, before, after = p
        pos = None
        for c in reversed(before):
            if c.strip():
                hits = [i for i, t in enumerate(S.T) if t == c and not in_fn(i)]
                if len(hits) == 1: pos = hits[0] + 1
                break
        if pos is None:
            for c in after:
                if c.strip():
                    hits = [i for i, t in enumerate(S.T) if t == c and not in_fn(i)]
                    if len(hits) == 1: pos = hits[0]
                    break
        if pos is None:
            conv = [min(S.asmline[f][0] for f in pl[1]) for pl in plan if pl[0] == "conv"]
            pos = min(conv) if conv else 0
        out = S.add_decls(list(new), pos, declared)
        if out:
            S.ins.setdefault(pos, []).extend(out)
    # 4. build the result
    res, i = [], 0
    while i < len(S.T):
        if i in S.ins:
            res.extend(S.ins[i])
        if i in S.delete and i not in S.repl:
            i += 1; continue
        if i in S.repl:
            res.extend(S.repl[i]); i += 1 + S.skip.get(i, 0); continue
        res.append(S.T[i]); i += 1
    if len(T) in S.ins:
        res.extend(S.ins[len(T)])
    return res


def snippet(patch_text, funcs):
    out, defs = [], []
    for old, new_items, before, after, old_items, _ in parse_patch(patch_text):
        for kind, name, body in new_items:
            if kind == "def" and name in funcs:
                defs.append(body)
            elif kind == "line" and body[0].strip() and not ASM.match(body[0]):
                out.append(body[0])
    res = out + [""] if out else []
    for d in defs:
        res += d + [""]
    return res


def main(argv):
    if len(argv) >= 3 and argv[0] == "--snippet":
        print("\n".join(snippet(open(argv[1]).read(), set(argv[2:]))))
        return 0
    if len(argv) < 2:
        print(__doc__); return 2
    out = base = None
    if "-o" in argv:
        k = argv.index("-o"); out = argv[k + 1]; argv = argv[:k] + argv[k + 2:]
    if "--base" in argv:
        k = argv.index("--base"); base = argv[k + 1]; argv = argv[:k] + argv[k + 2:]
    try:
        T = open(argv[1]).read().split("\n")
        trailing = T and T[-1] == ""
        if trailing: T.pop()
        B = None
        if base:
            B = open(base).read().split("\n")
            if B and B[-1] == "": B.pop()
        res = splice(open(argv[0]).read(), T, B)
    except Conflict as e:
        print(f"CONFLICT: {e}", file=sys.stderr); return 1
    except OSError as e:
        print(f"splice: {e}", file=sys.stderr); return 2
    text = "\n".join(res) + ("\n" if trailing else "")
    if out: open(out, "w").write(text)
    else: sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
