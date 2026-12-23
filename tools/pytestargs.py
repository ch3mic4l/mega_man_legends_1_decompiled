"""What a pytest command line runs, for tools/checksummary.py (m7-evidnamep3afix1): the ONE table of the arguments it knows.

OPTIONS gives every known option its class and its value rule; a target is a word that is no option and no option's value:

  same    changes nothing about which tests run or what a pass means (`-q`, `--tb=short`, `-n 4`): not kept
  stop    `-x`, `--exitfirst`, `--maxfail=N`: the run ends at a failure. A green run stopped nowhere, so it is the full run. A red
          one is red for every file it names (which of them it reached is unknown, so it is never read as a pass of the rest)
  select  runs a part (`-k`, `-m`, `--deselect`, `--ignore`, `--lf`, `--sw`, ...): kept in the check's name, so in the record's
          identity, its file name and its coverage
  target  a file, a `FILE::NODE` or a directory: kept likewise

Everything else is a gap that names the word: another option, a value an option does not take, `@FILE`, `--`, an unbalanced quote,
`-o` / `-c` / PYTEST_ADDOPTS / PYTEST_PLUGINS (they can bring any option). `--ff` / `--nf` only reorder a full run. A `VAR=value`
in front of pytest can change what runs, so it is kept as a selection written `env:VAR=value`, but for the SAME_ENV names.

Spec: pytest 9.1 `--help`, pytest-xdist 3.8, and argparse for the word forms: `--opt VALUE`, `--opt=VALUE`, `-kVALUE`, `-k=VALUE`,
`-k VALUE` and clusters (`-qx`, `-xk VALUE`); a value word that starts with `-` and has no space is an error there, a gap here.
Tests: tests/test_filenames.py."""
import posixpath
import re
import shlex
from dataclasses import dataclass, field

FLAG, ANY, INT = None, r"(?s).+", r"\d+"

# option: (class, value rule: FLAG = takes none, else a pattern the whole value matches, the name it is kept under)
OPTIONS = {
    **{o: ("same", FLAG, o) for o in (
        "-q", "--quiet", "-v", "--verbose", "-s", "-l", "--showlocals", "--no-showlocals", "--no-header", "--no-summary",
        "--full-trace", "--disable-warnings", "--disable-pytest-warnings", "--cache-clear", "--ff", "--failed-first", "--nf", "--new-first")},
    **{o: ("same", ANY, o) for o in ("--tb", "--color", "--basetemp", "--junitxml", "--junit-xml", "--capture", "--show-capture")},
    **{o: ("same", r"-?\d+", o) for o in ("--verbosity",)},
    "-r": ("same", r"[A-Za-z]+", "-r"),
    "--durations": ("same", INT, "--durations"), "--durations-min": ("same", r"\d+(?:\.\d+)?", "--durations-min"),
    "-n": ("same", r"\d+|auto|logical", "-n"), "--numprocesses": ("same", r"\d+|auto|logical", "-n"),
    "--maxprocesses": ("same", INT, "--maxprocesses"),
    "--dist": ("same", r"no|load|loadscope|loadfile|loadgroup|worksteal", "--dist"),
    "-p": ("same", r"no:(?:cacheprovider|xdist|randomly)", "-p"),          # another plugin, or `no:python`, can change what runs
    "-x": ("stop", FLAG, "-x"), "--exitfirst": ("stop", FLAG, "-x"), "--maxfail": ("stop", INT, "--maxfail"),
    "-k": ("select", ANY, "-k"), "-m": ("select", ANY, "-m"),
    **{o: ("select", ANY, o) for o in ("--deselect", "--ignore", "--ignore-glob")},
    "--lf": ("select", FLAG, "--lf"), "--last-failed": ("select", FLAG, "--lf"),
    "--lfnf": ("select", r"all|none", "--lfnf"), "--last-failed-no-failures": ("select", r"all|none", "--lfnf"),
    "--sw": ("select", FLAG, "--sw"), "--stepwise": ("select", FLAG, "--sw"),
    "--sw-skip": ("select", FLAG, "--sw-skip"), "--stepwise-skip": ("select", FLAG, "--sw-skip"),
}
SAME_ENV = ("TMPDIR", "PYTHONDONTWRITEBYTECODE", "PYTHONUNBUFFERED")
ENV_OPTIONS = ("PYTEST_ADDOPTS", "PYTEST_PLUGINS")          # these bring options of their own: always a gap
ASSIGN_RE = re.compile(r"(?s)([A-Za-z_]\w*)=(.*)")
STEM_RE = re.compile(r"test_\w+")


@dataclass
class Scope:
    files: list = field(default_factory=list)       # normalized paths; the bare stem `test_x` is tests/test_x.py
    dirs: list = field(default_factory=list)
    nodes: list = field(default_factory=list)       # `FILE::NODE`
    selects: list = field(default_factory=list)     # (option, value or None)
    env: list = field(default_factory=list)         # `VAR=value`
    gaps: list = field(default_factory=list)        # (word, why)
    stops: bool = False

    @property
    def targets(self):
        return [*self.files, *self.dirs, *self.nodes]

    def part(self):
        """What makes it no plain run of its files, comparable."""
        return sorted((o, v or "") for o, v in self.selects), sorted(self.env)

    def name(self):
        """The canonical check: `pytest test_a a/tests -k 'x y' --lf`. A test file is its stem (its directory is in the record's
        identity), every other kept word is whole, a gap's word too: the name reads back as the same scope."""
        files = [posixpath.basename(f)[:-3] if STEM_RE.fullmatch(posixpath.basename(f)[:-3]) else f for f in self.files]
        words = [*files, *self.dirs, *self.nodes]
        for option, value in sorted(self.selects, key=lambda s: (s[0], s[1] or "")):
            words += [option] if value is None else [option, value]
        words += [f"env:{e}" for e in sorted(self.env)] + [w for w, _why in self.gaps]
        return " ".join(["pytest", *map(shlex.quote, words)])

    def why(self):
        return "; ".join(f"`{w or chr(39) * 2}`: {why}" for w, why in self.gaps)


def is_pytest(word):
    return word in ("pytest", "py.test") or word.endswith(("/pytest", "/py.test"))


def unwrap(words):
    """(command, assignments, gaps) of WORDS without the wrappers in front: VAR=value, env, nice, timeout, python [-m]."""
    w, env, gaps = list(words), [], []
    while w:
        if ASSIGN_RE.fullmatch(w[0]):
            env.append(w.pop(0))
        elif w[0] == "env":
            w.pop(0)
        elif w[0] == "nice":
            w.pop(0)
            if w and w[0] == "-n":
                del w[:2]
            elif w and re.fullmatch(r"-(?:n|-adjustment=)?-?\d+", w[0]):
                w.pop(0)
        elif w[0] == "timeout" and len(w) > 1 and re.fullmatch(r"\d+(?:\.\d+)?[smhd]?", w[1]):
            del w[:2]
        elif re.fullmatch(r"(?:\S*/)?python(?:3(?:\.\d+)?)?", w[0]):
            w.pop(0)
            while w and re.fullmatch(r"-[qBuIsE]+", w[0]):
                w.pop(0)
            if w and w[0] == "-m":
                w.pop(0)
        else:
            break
    if w and not is_pytest(w[0]) and (w[0].startswith("-") or w[0] == "timeout") and any(map(is_pytest, w)):
        gaps.append((w[0], "a wrapper's option in front of pytest that the reader does not know"))
    return w, env, gaps


def _target(scope, word, command):
    if word.startswith("@"):
        scope.gaps.append((word, "arguments read from a file"))
    elif word.startswith("env:"):
        if command:
            scope.gaps.append((word, "a check's form for VAR=value, not a path (a folder of that name is `./NAME`)"))
        elif ASSIGN_RE.fullmatch(word[4:]):
            scope.env.append(word[4:])
        else:
            scope.gaps.append((word, "no VAR=value"))
    elif command and "/" not in word and STEM_RE.fullmatch(word.split("::", 1)[0]):
        scope.gaps.append((word, "a check's short name for a test file, not a path pytest takes (a folder of that name is `./NAME`)"))
    elif not word:
        scope.gaps.append(("", "an empty target"))
    else:
        path, sep, node = word.partition("::")
        if "/" not in path and STEM_RE.fullmatch(path):
            path = f"tests/{path}.py"
        # `./test_x` is a folder: normalizing must not make it the short name of a file
        clean = posixpath.normpath(path)
        clean = f"./{clean}" if STEM_RE.fullmatch(clean) or clean.startswith("env:") else clean
        if sep:
            if clean.endswith(".py") and node:
                scope.nodes.append(f"{clean}::{node}")
            else:
                scope.gaps.append((word, "a `::` target that names no test of a .py file"))
        elif clean not in scope.targets:
            (scope.files if clean.endswith(".py") else scope.dirs).append(clean)


def parse(args, env=(), command=False):
    """The Scope of pytest's arguments ARGS. COMMAND: real words of a command line, where a check's short names are no paths."""
    scope = Scope()
    for e in env:
        name = e.split("=", 1)[0]
        if name in ENV_OPTIONS:
            scope.gaps.append((e, "options from the environment"))
        elif name not in SAME_ENV:
            scope.env.append(e)
    args, i = list(args), 0

    def take(option, attached, whole):
        """Record OPTION with its ATTACHED value (or None); returns how many further words it used."""
        kind, rule, kept = OPTIONS[option]
        used = 0
        if rule is FLAG:
            if attached is not None:
                scope.gaps.append((whole, f"{option} takes no value"))
                return 0
        elif attached is None:
            if i + 1 >= len(args) or args[i + 1].startswith("-") and " " not in args[i + 1]:
                # kept as `--opt=`, so that no later word can be read as the value when the name is parsed again
                scope.gaps.append((whole + "=", f"{option} without its value"))
                return 0
            attached, used = args[i + 1], 1
        if rule is not FLAG and not re.fullmatch(rule, attached):
            scope.gaps.append((whole if not used else f"{whole} {attached}", f"a value of {option} the table does not know"))
        elif kind == "stop":
            scope.stops = True
        elif kind == "select":
            scope.selects.append((kept, attached))
        return used

    while i < len(args):
        w = args[i]
        if not w.startswith("-") or w == "-":
            _target(scope, w, command)
        elif w.startswith("--"):
            option, eq, value = w.partition("=")
            if option in OPTIONS:
                i += take(option, value if eq else None, w)
            else:
                scope.gaps.append((w, "not in the table of known pytest arguments"))
        else:
            rest = w[1:]
            while rest:                                  # a cluster: flags, then at most one option with its value
                option, rest = "-" + rest[0], rest[1:]
                if option not in OPTIONS:
                    scope.gaps.append((w, f"{option} is not in the table of known pytest arguments"))
                    break
                if OPTIONS[option][1] is FLAG:
                    if rest.startswith("="):
                        scope.gaps.append((w, f"{option} takes no value"))
                        break
                    take(option, None, w)
                else:
                    i += take(option, rest.removeprefix("=") if rest else None, w)
                    break
        i += 1
    return scope


def scope_of(text):
    """The Scope of a check name or command TEXT (a string or its words); None when it is no pytest run."""
    try:
        words = shlex.split(text) if isinstance(text, str) else list(text)
    except ValueError as e:
        return Scope(gaps=[(text, f"cannot be split into words: {e}")]) if re.search(r"\bpytest\b", text) else None
    w, env, gaps = unwrap(words)
    if gaps:
        return Scope(gaps=gaps)
    return parse(w[1:], env) if w and is_pytest(w[0]) else None


def canonical(text):
    """The canonical check name of the pytest run TEXT names; None when it names none, or cannot be read far enough to tell (it is
    then its own name, and scope_of gives the gap again)."""
    try:
        words, _env, gaps = unwrap(shlex.split(text))
    except ValueError:
        return None
    return scope_of(text).name() if not gaps and words and is_pytest(words[0]) else None


def answers(want, run):
    """True when a pass of RUN is a pass of WANT: no unknown word in either, the same environment, every target of WANT in RUN,
    and RUN a full run of its targets or of the same selection. A run without targets answers only a check without targets."""
    if want.gaps or run.gaps or sorted(want.env) != sorted(run.env) or run.selects and want.part() != run.part():
        return False
    if not want.targets or not run.targets:
        return not want.targets and not run.targets
    return set(want.files) <= set(run.files) and set(want.dirs) <= set(run.dirs) and all(
        n in run.nodes or n.split("::", 1)[0] in run.files for n in want.nodes)


OPERATOR_RE = re.compile(r"[();<>|&]+")


def runs_of(words):
    """The Scopes of the pytest runs in the command WORDS (possibly `entry.sh SHA ...` and `bash -c SCRIPT`); [] when it names none.
    A part of a script that has the word pytest but cannot be read is a Scope with a gap."""
    w = list(words)
    if len(w) > 1 and w[0].rsplit("/", 1)[-1] == "entry.sh" and re.fullmatch(r"[0-9a-f]{40}", w[1]):
        w = w[2:]
    inner, env, gaps = unwrap(w)
    if gaps:
        return [Scope(gaps=gaps)]
    if not inner:
        return []
    if is_pytest(inner[0]):
        return [parse(inner[1:], env, command=True)]
    if inner[0].rsplit("/", 1)[-1] not in ("bash", "sh"):
        return []
    at = next((i for i, x in enumerate(inner) if re.fullmatch(r"-[a-z]*c", x)), None)
    script = inner[at + 1] if at is not None and at + 1 < len(inner) else ""
    if not re.search(r"\bpy\.?test\b", script, re.I):
        return []
    lexer = shlex.shlex(script.replace("\\\n", " ").replace("\n", " ; "), posix=True, punctuation_chars=True)
    lexer.whitespace_split, lexer.commenters = True, ""
    try:
        tokens = list(lexer)
    except ValueError as e:
        return [Scope(gaps=[("the script", f"cannot be split into words: {e}")])]
    parts, skip = [[]], False
    for t in tokens:
        if skip:
            skip = False
        elif OPERATOR_RE.fullmatch(t):
            if "<" in t or ">" in t:                     # a redirection: its file is no argument, nor is the descriptor before it
                skip = True
                if parts[-1] and parts[-1][-1].isdigit():
                    parts[-1].pop()
            else:
                parts.append([])
        else:
            parts[-1].append(t)
    out = []
    for part in parts:
        if part[:1] == ["export"] or part and all(map(ASSIGN_RE.fullmatch, part)):       # holds for the parts after it
            env = [*env, *(x for x in part if ASSIGN_RE.fullmatch(x) and x.split("=", 1)[0] not in ENV_OPTIONS)]
        p, own, bad = unwrap(part)
        brings = [x for x in part if x.split("=", 1)[0] in ENV_OPTIONS]
        if brings:
            out.append(Scope(gaps=[(x, "options from the environment") for x in brings]))
        elif bad:
            out.append(Scope(gaps=bad))
        elif p and is_pytest(p[0]):
            shell = [x for x in p[1:] if re.search(r"[$`*?]", x)]
            out.append(Scope(gaps=[(x, "a word the shell fills in") for x in shell]) if shell else
                       parse(p[1:], [*env, *own], command=True))
        elif any(map(is_pytest, p)):
            out.append(Scope(gaps=[(" ".join(p[:3]), "a part of the script that names pytest and cannot be read")]))
    return out


def mismatch(check, words):
    """Why the command WORDS is no evidence for the pytest check CHECK (a string), or None. A command that names no pytest run
    (a script, a make target) gives nothing to compare and is None."""
    want = scope_of(check)
    if want is None:
        return None
    if want.gaps:
        return f"the check `{check}` has a pytest argument this tool cannot place: {want.why()}"
    runs = runs_of(words)
    unread = [r for r in runs if r.gaps]
    if unread:
        return f"the command has a pytest argument this tool cannot place: {'; '.join(r.why() for r in unread)}"
    if not runs:
        return None
    singles = [Scope(selects=want.selects, env=want.env, **{k: [t]}) for k in ("files", "dirs", "nodes") for t in getattr(want, k)]
    missed = [s for s in singles or [want] if not any(answers(s, r) for r in runs)]
    if missed:
        return (f"the command does not run the whole check: it runs `{'` and `'.join(r.name() for r in runs)}`, "
                f"which is no full run of `{missed[0].name()}`")
    return None
