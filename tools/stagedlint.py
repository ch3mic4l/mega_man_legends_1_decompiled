#!/usr/bin/env python3
"""Pre-commit gate: the source lints on the staged C, and a new switch's documentation row (m7-hooklint20a, retro 2026-12-22 #3).

    python3 tools/stagedlint.py --staged          (.githooks/pre-commit)

It refuses a commit that ADDS a line one of these reports. Everything is read from the index (the temporary one of
`git commit FILE...` included), never from the working tree.

1. `tools/extentlint.py --range` and `tools/xdeclcheck.py --base`, called as they are on the staged `src/**/*.c`: the index is
   written as a commit into a temporary object folder (the repository gets no object, no ref moves, its index is not touched), so the lints' own range
   logic decides what is inherited: an unchanged or proven-renamed function, a moved file, config/lint_baseline/.
2. The same rules on the staged headers (`src/**/*.h`, `include/**/*.h`), which the two range lints do not read as changed files
   (`header_conflicts` names what a header is compared with).
3. A `--switch` that is new in the strings of src/pc/game/pc_main.c (usage text and parser) needs a table row in
   docs/commands/pc.md that names it in the same index. An option written as anything but one plain literal is refused (`unread_options`).
   Not read: a parser or usage text in another file, an option macro of another file given to a function that does not compare by its name, and what a copy of an argument
   is compared with (`a = argv[i] ; strcmp(a, "x")` reads as the value of an option).

A line counts when it is new at its place, as in extentlint: a changed line, a copy, a line moved to another place (a function
moved whole and unchanged within its file, or cut into a new game file, is inherited). So an edit that makes an UNTOUCHED line
wrong (a pointer's declaration, a deleted mark) passes, as in the range lints. Not read: C++ (src/pc/launcher/*.cpp), and a
header of include/ against definitions in src/pc/ (the compiler sees both in the file that defines and includes them). The range lints also repeat the old findings of a function some OTHER line of which
changed; those are dropped here (`added`), since the commit does not add them.

A merge commit is compared with each parent: only a file that differs from all of them is read, and only a finding that is new
against every one of them counts, so nothing a parent already had is reported. (A `git merge` without conflicts makes its commit
without the pre-commit hook; it has no line of its own.)

A lint that fails, warns that it skipped a check, or cannot read a staged file refuses the commit with its text. A finding that is
wrong is settled in the source: `/* PS1-layout */` on a record view, `/* byte buffer NAME: REASON */` in its function for a
byte pointer into no record (extentlint check 8), config/xdecl_exceptions.yaml (xdeclcheck). There is no switch to skip the hook.
No build, no network, no MJS. Budget 5 s for a usual commit; measured figures: docs/commands/reports.md. A commit without a path under src/ or include/ costs one git call.
Exit 0 allowed, 1 refused, 2 usage. Tests: tests/test_stagedlint.py.
"""
import collections
import contextlib
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gitrec  # noqa: E402

PC_MAIN = "src/pc/game/pc_main.c"
PC_DOC = "docs/commands/pc.md"
SAFE_PATH = re.compile(r"[\w.+/-]+", re.A)          # the range lints split git's path list at blanks
SWITCH = re.compile(r"(?<![\w-])--[A-Za-z0-9_]+(?:[-.][A-Za-z0-9_]+)*(?![\w-])")
# The rename proof (fakematch.body_change) accepts new names for locals and parameters only in a [sym] commit. The hook runs before the
# message exists, so a proven rename inherits its findings here whatever the subject will be.
SUBJECT = "[sym] staged"
IDENTITY = {f"GIT_{who}_{what}": value for who in ("AUTHOR", "COMMITTER")
            for what, value in (("NAME", "stagedlint"), ("EMAIL", "stagedlint@localhost"))}


class Refused(Exception):
    """The check cannot be done: the commit is refused with this text."""


def git(*args, ok=(0,), feed=None):
    r = subprocess.run(["git", *args], capture_output=True, input=feed)
    if r.returncode not in ok:
        raise Refused(f"git {' '.join(args[:4])}: {r.stderr.decode(errors='replace').strip() or 'exit ' + str(r.returncode)}")
    return r.stdout


def texts_at(rev, paths):
    """{path: its text at REV, '' when it is not there}, read with two git processes for any number of files."""
    out = dict.fromkeys(paths, "")
    entries = [e for e in gitrec.tree_entries(git("ls-tree", "-z", rev, "--", *out)) if e.path in out] if out else []
    for e in entries:
        if e.kind != "blob" or e.mode not in ("100644", "100755"):
            raise Refused(f"{e.path}: not a plain file (mode {e.mode}): the lints cannot read it")
    data = git("cat-file", "--batch", feed="".join(e.oid + "\n" for e in entries).encode()) if entries else b""
    at = 0
    for e in entries:
        end = data.index(b"\n", at)
        oid, kind, size = data[at:end].decode().split()
        if oid != e.oid or kind != "blob":
            raise Refused(f"{e.path}: git cat-file answered {oid} {kind}")
        blob, at = data[end + 1:end + 1 + int(size)], end + 2 + int(size)
        try:
            out[e.path] = blob.decode("utf-8")
        except UnicodeDecodeError as err:
            raise Refused(f"{e.path}: not UTF-8 ({err.reason} at byte {err.start}): the lints cannot read it") from None
    return out


def text_at(rev, path):
    return texts_at(rev, [path])[path]


@contextlib.contextmanager
def scratch_objects():
    """New git objects go to a temporary folder while this is open; the repository's own are read through it. The index is a copy too:
    `git write-tree` notes the trees it wrote in the index, and trees that are gone afterwards break `git gc`."""
    real = os.path.abspath(git("rev-parse", "--git-path", "objects").decode().strip())
    before = os.environ.get("GIT_ALTERNATE_OBJECT_DIRECTORIES")
    # Dated now: `git rev-list parent..tip` with a tip older than its parent walks the whole history (3 times, about 4.6 s each).
    now = f"@{int(time.time())} +0000"
    changed = {**IDENTITY, "GIT_AUTHOR_DATE": now, "GIT_COMMITTER_DATE": now, "GIT_ALTERNATE_OBJECT_DIRECTORIES": real + (os.pathsep + before if before else "")}
    index = os.path.abspath(git("rev-parse", "--git-path", "index").decode().strip())
    tmp = tempfile.mkdtemp(prefix="stagedlint-")
    changed["GIT_OBJECT_DIRECTORY"] = tmp
    changed["GIT_INDEX_FILE"] = os.path.join(tmp, "index")
    if os.path.exists(index):
        shutil.copyfile(index, changed["GIT_INDEX_FILE"])
    saved = {k: os.environ.get(k) for k in changed}
    os.environ.update(changed)
    try:
        yield
    finally:
        for k, v in saved.items():
            os.environ.pop(k, None)
            if v is not None:
                os.environ[k] = v
        shutil.rmtree(tmp, ignore_errors=True)


def parents():
    """The commits the new one will stand on: HEAD and, in a merge, every MERGE_HEAD; [] for a first commit."""
    head = git("rev-parse", "--verify", "--quiet", "HEAD^{commit}", ok=(0, 1)).decode().split()
    merge = Path(git("rev-parse", "--git-path", "MERGE_HEAD").decode().strip())
    return head + (merge.read_text().split() if merge.exists() else [])


def sources(changes):
    """{staged path under src/ or include/: its path before} of name-status records; '' for a new file."""
    out = {}
    for c in changes:
        if PC_MAIN in (c.old, c.new) and (c.status == "D" or c.old == PC_MAIN != c.new):
            raise Refused(f"{PC_MAIN} is gone from the index: the switch check reads it (PC_MAIN in tools/stagedlint.py names the file)")
        if c.new and c.new.startswith(("src/", "include/")):
            out[c.new] = c.old if c.status in "RMT" else ""
    return out


def staged(against):
    return sources(gitrec.name_status(git("diff", "--cached", "--name-status", "-z", "-M", "--no-ext-diff", against)))


class Census:
    """The path of config/lint_baseline/ as it is staged, for extentlint's Baseline: only extentlint's files (the hook asks no other
    lint's census), unpacked when the path is first asked for, which a commit without a finding never does."""

    def __init__(self, tip):
        self.tip, self.tmp = tip, None

    def __fspath__(self):
        if self.tmp is None:
            self.tmp = tempfile.mkdtemp(prefix="stagedlint-census-")
            names = git("ls-tree", "-z", "--name-only", self.tip, "config/lint_baseline/").decode().split("\0")
            names = [n for n in names if n.startswith("config/lint_baseline/extentlint.")]
            if names:
                subprocess.run(["tar", "-x", "-C", self.tmp], input=git("archive", self.tip, "--", *names), check=True)
        return os.path.join(self.tmp, "config/lint_baseline")


# --- one parent ------------------------------------------------------------------------------------------------------------

def squeeze(text):
    return re.sub(r"\s+", "", text)


def without_lines(hit):
    """A hit's text without the line numbers in it: the same finding before and after an edit above it."""
    return re.sub(r" \(lines [\d, ]+\)", "", re.sub(r"^line \d+: ", "", hit))


class Side:
    """The staged tree against one parent: the files' texts before and after, and the lints' findings the commit adds."""

    def __init__(self, parent, tip, before):
        self.parent, self.tip, self.before = parent, tip, before
        self._includes, self._counts, self._cuts = {}, {}, None
        self.census = Census(tip)
        self.steps = None

    def old(self, path):
        """PATH's text at the parent, under its name there, with the identifiers the commit provably renames already renamed."""
        import xdeclcheck
        if self.steps is None:
            self.steps = xdeclcheck.rename_steps(self.parent, self.tip)[0]
        source = self.before.get(path, path)
        text = text_at(self.parent, source) if source else self.cut(path) if path.endswith(".c") else ""
        return xdeclcheck.renamed(text, self.steps.get(path, []))

    def cut(self, path):
        """What the new file PATH was cut out of, as the range lints see it (tools/filecut.py), or ''."""
        import filecut
        if self._cuts is None:
            self._cuts = filecut.cut_texts(lambda *a: git(*a).decode("utf-8"), self.parent, self.tip)
        return self._cuts[path][1] if path in self._cuts else ""

    def include_root(self, rev):
        """A folder that holds the include/ and the headers of src/ of REV, unpacked once."""
        import extentlint
        if rev not in self._includes:
            tmp = tempfile.mkdtemp(prefix="stagedlint-inc-")
            self._includes[rev] = tmp
            paths = ["include"] * bool(git("ls-tree", rev, "include"))
            paths += extentlint.src_headers(git("ls-tree", "-r", "--name-only", rev, "--", "src").decode("utf-8"))
            if paths:
                subprocess.run(["tar", "-x", "-C", tmp], input=git("archive", rev, *paths), check=True)
            os.makedirs(os.path.join(tmp, "include"), exist_ok=True)
        return self._includes[rev]

    @contextlib.contextmanager
    def headers(self, rev):
        import extentlint
        with extentlint.at_root(self.include_root(rev)):
            yield

    def close(self):
        for tmp in filter(None, [self.census.tmp, *self._includes.values()]):
            shutil.rmtree(tmp, ignore_errors=True)

    def counts(self, rev, path, text):
        """How often extentlint gives each finding on the whole of TEXT (repeats kept)."""
        import extentlint
        key = (rev, path)
        if key not in self._counts:
            with self.headers(rev):
                hits = extentlint.lint("", text, overlay=is_overlay(path), path=path, repeats=True) if text else []
            self._counts[key] = collections.Counter(map(without_lines, hits))
        return self._counts[key]

    def added(self, path, hit):
        """True when the commit adds the line of extentlint's HIT on PATH. A hit with a line number is new when a line diff adds that
        line. Any other hit is new when the parent's text gives it less often, or when a changed line has the code it quotes while
        the parent lost such a line (the line was moved or rewritten in place)."""
        import extentlint
        old, new = self.old(path), text_at(self.tip, path)
        lines = new.splitlines()
        fresh = extentlint.added_indices(old, new)
        at = re.match(r"line (\d+): ", hit)
        if at:
            return int(at[1]) - 1 in fresh
        key = without_lines(hit)
        if self.counts(self.tip, path, new)[key] > self.counts(self.parent, path, old)[key]:
            return True
        quoted = re.search(r"`([^`]+)`", hit)
        code = squeeze(quoted[1]) if quoted else ""
        if not code:
            return False
        olds = old.splitlines()
        gone = extentlint.added_indices(new, old) if new else set(range(len(olds)))
        return any(code in squeeze(lines[i]) for i in fresh) and any(code in squeeze(olds[i]) for i in gone)

    # the range lints --------------------------------------------------------------------------------------------------------

    def range_findings(self, paths):
        """The findings of the two range lints on PATHS that the commit adds."""
        import extentlint
        import xdeclcheck
        out = set()
        for line in captured("extentlint", lambda: extentlint.lint_range(
                [self.parent, self.tip], only=paths, baseline_dir=self.census, include_root=self.include_root(self.tip))):
            m = re.match(r"LINT (\S+): (.*)", line, re.S)
            if m and self.added(m[1], m[2]):
                out.add(f"{m[1]}: {m[2]}")
            elif not m and not line.startswith(("inherited: ", "BASELINE (")):
                raise Refused(f"extentlint printed a line this hook does not know: {line}")
        for line in captured("xdeclcheck", lambda: xdeclcheck.main_range(self.parent, self.tip, baseline=True, only=paths)):
            m = re.match(r"LINT (\S+): (.*)", line, re.S)
            conflict = re.match(r"(\S+): (XDECL(-OK)?) .*", line, re.S)
            if m:
                if self.added(m[1], m[2]):
                    out.add(f"{m[1]}: {m[2]}")
            elif conflict:
                if not conflict[3]:
                    out.add(line)
            elif not line.startswith(("inherited: ", "xdeclcheck --base: ")):
                raise Refused(f"xdeclcheck printed a line this hook does not know: {line}")
        return out

    # headers ----------------------------------------------------------------------------------------------------------------

    def header_findings(self, path):
        import extentlint
        old, new = self.old(path), text_at(self.tip, path)

        def run():
            with self.headers(self.tip):
                for hit in extentlint.lint(old, new, overlay=is_overlay(path), path=path):
                    print(hit)
            return 0
        out = {f"{path}: {hit}" for hit in captured("extentlint", run) if self.added(path, hit)}
        return out | {f"{path}: {line}" for line in self.header_conflicts(path, old, new)}

    def header_conflicts(self, path, old, new):
        """xdeclcheck's rule for a header, whose declarations every includer sees. The functions main defines: against src/main/*.c and
        the shared headers (`global_sources`), and, from a shared header, against the overlays' own declarations of them. All other
        names: a header of src/ against the .c and .h files of its folder, one of include/ovl/ against the files that include it."""
        import xdeclcheck as x
        macros = frozenset()
        if path.startswith("src/pc/"):
            defined = git("grep", "-h", "-E", ATTRIBUTE_MACRO, self.tip, "--", "src/pc/*.h", "include/*.h", ok=(0, 1)).decode("utf-8")
            macros = frozenset(re.findall(r"#[ \t]*define[ \t]+(\w+)", defined))
            old, new = plain_c(old, macros), plain_c(new, macros)
        fresh = {name for name, _ in x.decls(new) - x.decls(old)}
        if not fresh:
            return []

        def read(paths):
            return list(texts_at(self.tip, [p for p in paths if p != path]).items())

        def grep(options, *where):
            found = git("grep", "-l", "-z", *options, self.tip, "--", *where, ok=(0, 1)).decode()
            return [f.split(":", 1)[1] for f in found.split("\0") if f]
        exceptions = x.load_exceptions(text_at(self.tip, x.CONFIG))
        records = []
        if path.startswith("include/"):
            shared, names = x.global_sources(self.tip, "src/ovl/", lambda *a: git(*a).decode("utf-8"))
            judged = fresh & names
            peers = [(p, t) for p, t in shared if p != path]
            if judged and not is_overlay(path):
                peers += read(grep(["-w", "-F", *(a for n in sorted(judged) for a in ("-e", n))], "src/ovl"))
            if judged:
                records += x.conflict_records(old, new, peers, funcs_only=True, names=judged, here=path, exceptions=exceptions)
        if is_overlay(path):
            name = path.split("/", 1)[1]
            files = grep(["-F", "-e", f'"{name}"', "-e", f'"{name.rsplit("/", 1)[-1]}"'], "src/ovl")
            records += x.conflict_records(old, new, read(files), here=path, exceptions=exceptions)
        elif path.startswith("src/"):
            folder = path.rsplit("/", 1)[0] + "/"
            files = [e.path for e in gitrec.tree_entries(git("ls-tree", "-z", self.tip, folder)) if e.path.endswith((".c", ".h"))]
            words = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(fresh))) + r")\b")
            peers = [(p, plain_c(t, macros) if path.startswith("src/pc/") else t) for p, t in read(files) if words.search(t)]
            records += x.conflict_records(old, new, peers, here=path, exceptions=exceptions)
        return [x.conflict_line(r) for r in records if not r[4]]


ATTRIBUTE_MACRO = r"#[[:blank:]]*define[[:blank:]]+[A-Za-z_][A-Za-z0-9_]*[[:blank:]]+__attribute__"

ATTRIBUTE = r"__attribute__\s*\(\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\)"


def plain_c(text, macros=()):
    """TEXT of the PC layer for xdeclcheck's reader, which knows only the game's C: no `__attribute__((...))`, none of the MACROS that
    stand for one (`PC_MISSING_SECTION`), and one spelling of the sized integers."""
    gone = "(?:" + "|".join([ATTRIBUTE, *(rf"\b{re.escape(m)}\b" for m in sorted(macros))]) + ")"
    text = re.sub(rf"^(?:{gone}[ \t]*)+", "", text, flags=re.M)       # before a definition: the reader wants its type in column 0
    text = re.sub(rf"[ \t]*{gone}", "", text)
    return re.sub(r"\b(u?)(?:s?int)(8|16|32|64)(?:_t)?\b", lambda m: (m[1] or "s") + m[2], text)


def is_overlay(path):
    return path.startswith(("src/ovl/", "include/ovl/"))


def captured(name, call):
    """The output lines of a lint's CALL (exit 0 or 1). Anything else, a warning on stderr included, refuses the commit."""
    out, err = io.StringIO(), io.StringIO()
    try:
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            code = call()
    except Refused:
        raise
    except Exception as e:
        raise Refused(f"{name} failed: {type(e).__name__}: {e}") from e
    said = err.getvalue().strip()
    if code not in (0, 1):
        raise Refused(f"{name} failed (exit {code}): {said or out.getvalue().strip()}")
    warned = [line for line in said.splitlines() if not re.match(r"extentlint --range: \d+ hit\(s\)", line)]
    if warned:
        raise Refused(f"{name} did not check everything: " + "; ".join(warned))
    return out.getvalue().splitlines()


# --- the switches of pc_game -------------------------------------------------------------------------------------------------

LITERAL = r'"(?:\\.|[^"\\\n])*"'
PLAIN = re.compile(r'"[^"\\\n]*"')
COMPARE = re.compile(r"\b\w*(?:cmp|streq|str_eq|strstr)\w*\b")          # strcmp, SDL_strncasecmp, memcmp, ...


def code_of(text):
    """TEXT with its lines joined at a backslash and without comments and character constants; the string literals stay."""
    return re.sub(rf"({LITERAL})|'(?:\\.|[^'\\\n])*'|/\*.*?\*/|//[^\n]*", lambda m: m[1] or " ", text.replace("\\\n", ""), flags=re.S)


def families(code):
    """The option families parsed by their tail: `--jev-` of `strncmp(argv[i], "--jev-", 6)`."""
    return set(re.findall(r'\bstrncmp\(\s*argv\[\w+\]\s*,\s*"(--[\w-]+-)"\s*,', code))


def switches(text):
    """The `--switch` names in the string literals of pc_main.c, and those of a family parsed by its tail: with
    `strncmp(argv[i], "--jev-", 6)`, each `strcmp(name, "log")` is `--jev-log`. What this cannot read is `unread_options`' to refuse."""
    code = code_of(text)
    found = {name for s in re.findall(LITERAL, code) for name in SWITCH.findall(re.sub(r"\\.", " ", s[1:-1]))}
    return found | {family + tail for family in families(code) for tail in re.findall(r'\bstrcmp\(\s*name\s*,\s*"([\w.-]+)"\s*\)', code)}


def call_arguments(code, at):
    """The arguments of the call whose `(` is at AT, or None when it does not end."""
    args, depth, start = [], 0, at + 1
    for m in re.compile(LITERAL + r"|[()\[\]{},]").finditer(code, at):
        ch = m[0]
        depth += (ch in "([{") - (ch in ")]}")
        if depth == 0 or depth == 1 and ch == ",":
            args.append(code[start:m.start()].strip())
            start = m.end()
        if depth == 0:
            return args
    return None


def unread_options(text):
    """Counter of the places of pc_main.c where an option may stand that `switches` cannot read; it reads one plain literal and nothing else.
    - A comparison (`COMPARE`): none of its arguments is one plain literal, or one holds a string that is not (joined strings, an escape); a literal that
      begins with `--` is neither one switch nor the beginning of a family, or is not compared whole; a family's tail stands in
      another form than `strcmp(name, "tail")`; the function is not called on the spot (`eq = strcmp`).
    - An argument without its first letters (`argv[i] + 2`, but for a family's `name = argv[i] + 6`) or read by letter (`argv[i][2]`).
    - A string literal with a numeric escape, one that is `--` alone, one that ends in a switch with a string or macro right after it, and one that begins
      with `-` right after a macro."""
    code, out = code_of(text), collections.Counter()
    known = families(code)

    def unread_call(name, args):
        plain = [a[1:-1] for a in args if PLAIN.fullmatch(a)]
        if not plain or any('"' in a and not PLAIN.fullmatch(a) for a in args):
            return True
        if known and "name" in args:
            return name != "strcmp" or len(args) != 2 or args[0] != "name" or not re.fullmatch(r"[\w.-]+", plain[0])
        for p in plain:
            if p.startswith("--"):
                family = name == "strncmp" and p in known
                if not (family or SWITCH.fullmatch(p)) or len(args) > 2 and args[2] != str(len(p)):
                    return True
        return False
    blank = re.sub(LITERAL, lambda m: '"' + " " * (len(m[0]) - 2) + '"', code)
    for m in COMPARE.finditer(blank):
        called = re.compile(r"\s*\(").match(code, m.end())
        args = call_arguments(code, called.end() - 1) if called else None
        if args is None and (called or re.search(r"(?:str|mem)\w*cmp$", m[0])):
            out[" ".join(code[m.start():].split("\n", 1)[0].split())] += 1
        elif args is not None and unread_call(m[0], args):
            out[" ".join(f"{m[0]}({', '.join(args)})".split())] += 1
    for m in re.finditer(r"(\bname\s*=\s*)?\bargv\s*\[[^\]]*\]\s*(?:\[[^\]]*\]|\+[^;\n]*)", blank):
        if not (known and m[1] and "+" in m[0].split("]")[1]):
            out[" ".join(m[0].split())] += 1
    for m in re.finditer(LITERAL, code):
        line = code.rfind("\n", 0, m.start()) + 1
        directive = code[line:m.start()].lstrip().startswith("#")       # a macro's text ends with its line
        before = code[line if directive else 0:m.start()].rstrip()
        after = (code[m.end():].split("\n", 1)[0] if directive else code[m.end():]).lstrip()
        macro = re.search(r"(\w+)$", before)
        macro = macro and macro[1] not in ("return", "case", "else") and not re.search(r"#[ \t]*define[ \t]+\w+$", before)
        if re.search(r"(?<!\\)(?:\\\\)*\\[0-7xuU]", m[0]) or m[0] == '"--"' or macro and m[0].startswith('"-') \
                or re.match(r'["#A-Za-z_]', after) and re.search(r'(?<![\w-])--?[\w.-]*"$', m[0]):
            out[m[0]] += 1
    return out


def documented(doc):
    """The switches named in a table row of docs/commands/pc.md, in any cell: many rows there are named after a make target."""
    return {name for line in doc.splitlines() if line.startswith("|") for name in SWITCH.findall(line)}


def switch_findings(parent, tip):
    new = switches(text_at(tip, PC_MAIN)) - switches(text_at(parent, PC_MAIN)) - documented(text_at(tip, PC_DOC))
    unread = unread_options(text_at(tip, PC_MAIN)) - unread_options(text_at(parent, PC_MAIN))
    return {f"{PC_MAIN}: `{place}`: this check cannot tell which option that is: compare with one plain string literal, "
            f'`strcmp(argv[i], "--name")`: no joined strings, escape, macro or variable' for place in unread} | {
            f"{PC_MAIN}: the new switch `{name}` has no row in {PC_DOC}: add a table row that names it, in this commit" for name in new}


# --- the commit --------------------------------------------------------------------------------------------------------------

def findings():
    """The sorted findings of the staged tree that are new against every parent."""
    stands_on = parents()
    if stands_on and not staged(stands_on[0]):
        return []                               # a commit of documents or tools (in a merge: nothing the lints read changes for HEAD)
    try:
        import yaml  # noqa: F401  (the lints' census and exception lists)
    except ImportError as e:
        raise Refused(f"{sys.executable} has no PyYAML ({e}): give this worktree the project's .venv (make setup, or a link to it)") from None
    with scratch_objects():
        tree = git("write-tree").decode().strip()
        if not stands_on:
            nothing = git("hash-object", "-t", "tree", "-w", "/dev/null").decode().strip()
            stands_on = [git("commit-tree", nothing, "-m", "nothing").decode().strip()]
        before = [staged(p) for p in stands_on]
        paths = set.intersection(*map(set, before))         # a file equal to one parent's adds nothing
        odd = sorted(p for p in paths if p.endswith((".c", ".h")) and not SAFE_PATH.fullmatch(p))
        if odd:
            raise Refused(f"a path the lints cannot read (a blank or a special character): {odd[0]!r}")
        code = sorted(p for p in paths if p.endswith(".c") and p.startswith("src/"))
        heads = sorted(p for p in paths if p.endswith(".h"))
        found = None
        for parent, was in zip(stands_on, before):
            tip = git("commit-tree", tree, "-p", parent, "-m", SUBJECT).decode().strip()
            side, new = Side(parent, tip, was), set()
            try:
                for p in code + heads:
                    text_at(tip, p)                          # a file the lints would leave out unread is refused here
                if code:
                    new |= side.range_findings(code)
                for p in heads:
                    new |= side.header_findings(p)
                if PC_MAIN in paths:
                    new |= switch_findings(parent, tip)
            finally:
                side.close()
            found = new if found is None else found & new
            if not found:
                break
        return sorted(found or ())


def main(argv):
    if argv != ["--staged"]:
        print("usage: stagedlint.py --staged", file=sys.stderr)
        return 2
    os.chdir(git("rev-parse", "--show-toplevel").decode().strip())
    try:
        found = findings()
    except (Refused, gitrec.GitRecordError, OSError, subprocess.CalledProcessError, RuntimeError) as e:
        print(f"stagedlint: refusing, the source lints could not check the staged files: {e}", file=sys.stderr)
        return 1
    if not found:
        return 0
    print("stagedlint: refusing, the commit adds lines the source lints report:", file=sys.stderr)
    for line in found:
        print(f"  {line}", file=sys.stderr)
    print("Fix the line. A byte pointer that is no record: `/* byte buffer NAME: REASON */` in its function; other wrong findings: the first "
          "lines of tools/stagedlint.py. Never --no-verify.", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
