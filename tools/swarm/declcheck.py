"""Swarm declaration check: every main function declared in FILE must carry its C definition's prototype.
Usage: declcheck.py ROOT FILE [ORIG [NEWFUNC ...]] (a mismatch already in ORIG is pre-existing: printed, not a failure, unless one of the
NEWFUNCs calls that callee: new C must call through the definition's prototype). Also fails on a libc function declared by hand in FILE (C4). Exit 1 with one line per mismatch. Heuristic, text level (src/main/*.c definitions)."""
import re, sys
from pathlib import Path

root, path = Path(sys.argv[1]), sys.argv[2]
sys.path.insert(0, str(root / "tools"))
import symfile
# the resident image's functions by name: func_<ADDR> spells its address, a named function has it in config/symbols.us.main.txt (names1)
MAIN_FUNCS = {n.lower(): a for n, a in symfile.functions(symfile.parse((root / "config/symbols.us.main.txt").read_text())).items()}
KW = {"return", "else", "if", "while", "for", "switch", "case", "do", "sizeof", "goto"}


def address(name):
    """The address of a resident function by (lower-case) name; None for a name that is no known function."""
    if re.fullmatch(r"func_8[0-9a-f]{7}", name):
        return int(name[5:], 16)
    return MAIN_FUNCS.get(name)


QUAL = {"const", "volatile", "extern", "static", "register", "signed"}
DECL = re.compile(r"^\s*(?:extern\s+)?([A-Za-z_][\w\s\*]*?)\s*\b([A-Za-z_]\w*)\s*\(([^;{)]*)\)\s*;", re.M)
DEF = re.compile(r"^([A-Za-z_][\w\s\*]*?)\s*\b([A-Za-z_]\w*)\s*\(([^;{)]*)\)\s*\{?\s*$", re.M)

def norm_type(t):
    t = re.sub(r"\s*\*\s*", " * ", t).split()
    return " ".join(w for w in t if w not in QUAL)

def norm_params(p):
    p = p.strip()
    if p == "":
        return None  # unprototyped
    out = []
    for a in p.split(","):
        a = a.strip()
        if a in ("void", "..."):
            out.append(a); continue
        a = re.sub(r"\[[^\]]*\]$", " *", a)
        toks = re.sub(r"\s*\*\s*", " * ", a).split()
        if len(toks) > 1 and re.match(r"^[A-Za-z_]\w*$", toks[-1]) and toks[-1] not in ("int", "char", "short", "long", "unsigned", "float", "double"):
            toks = toks[:-1]
        out.append(norm_type(" ".join(toks)))
    return out

defs = {}
for c in sorted((root / "src/main").glob("*.c")):
    for m in DEF.finditer(c.read_text(errors="replace")):
        defs.setdefault(m.group(2).lower(), (norm_type(m.group(1)), norm_params(m.group(3)), c.name))

def decls(text):
    return {(m.group(2).lower(), norm_type(m.group(1)), tuple(norm_params(m.group(3)) or ()) if norm_params(m.group(3)) is not None else None)
            for m in DECL.finditer(text)}
orig_text = Path(sys.argv[3]).read_text(errors="replace") if len(sys.argv) > 3 else ""
orig = decls(orig_text) if orig_text else set()
text = Path(root / path).read_text(errors="replace")
newfuncs = sys.argv[4:]
called = set()
for fn in newfuncs:
    m = re.search(r"^[A-Za-z_][^;\n]*\b" + re.escape(fn) + r"\s*\([^;{]*\)\s*\{(.*?)^\}", text, re.M | re.S)
    if m:
        called |= {c.lower() for c in re.findall(r"\b([A-Za-z_]\w*)\s*\(", m.group(1))}
LIBC = r"rand|srand|memcpy|memset|memcmp|memmove|memchr|strcpy|strncpy|strlen|strcmp|strncmp|strcat|strchr|strrchr|sprintf|printf|abs|labs|atoi|atol|strtol|malloc|free|calloc|qsort|bcopy|bzero|bcmp|toupper|tolower|setjmp|longjmp|exit|open|close|read|write|lseek"
LIBCDECL = re.compile(r"^\s*(?:extern\s+)?[A-Za-z_][\w\s\*]*?\b(" + LIBC + r")\s*\([^;{]*\)\s*;", re.M)
bad = 0
old_libc = {m.group(1) for m in LIBCDECL.finditer(orig_text)}
for m in LIBCDECL.finditer(text):
    if m.group(1) not in old_libc:
        bad = 1
        print(f"{path}: libc function {m.group(1)} declared by hand (C4): remove the declaration and #include \"psyq/libc.h\"")
for m in DECL.finditer(text):
    name = m.group(2).lower()
    if m.group(1).split()[0] in KW or (address(name) or 0xFFFFFFFF) >= 0x800D8800 or name not in defs:
        continue
    ret, params, src = defs[name]
    dret, dparams = norm_type(m.group(1)), norm_params(m.group(3))
    if dret != ret or dparams != params:
        old = (name, dret, tuple(dparams) if dparams is not None else None) in orig and name not in called
        bad = bad or not old
        print(("pre-existing (not a failure): " if old else ("called by the new C (fix the declaration, cast at the call): " if name in called else "")) + f"{path}: {m.group(2)} declared '{dret} ({', '.join(dparams) if dparams is not None else ''})', "
              f"but defined in src/main/{src} as '{ret} ({', '.join(params) if params is not None else ''})'")
sys.exit(bad)
