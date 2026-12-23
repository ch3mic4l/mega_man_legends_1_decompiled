"""What a pytest command line runs, for tools/checksummary.py (m7-evidnamep3afix1): the ONE table of the arguments it knows.

OPTIONS gives every known option its class and its value rule; a target is a word that is no option and no option's value:

  same    changes nothing about which tests run or what a pass means (`-q`, `--tb=short`, `-n 4`): not kept
  stop    `-x`, `--exitfirst`, `--maxfail=N`: the run ends at a failure. A green run stopped nowhere, so it is the full run. A red
          one is red for every file it names (which of them it reached is unknown, so it is never read as a pass of the rest)
  select  runs a part (`-k`, `-m`, `--deselect`, `--ignore`, `--lf`, `--sw`, ...): kept in the check's name, so in the record's
          identity, its file name and its coverage
  target  a file, a `FILE::NODE` or a directory: kept likewise

Everything else is a gap that names the word: another option, a value an option does not take, an option pytest stores once or a
variable written twice (the last one wins, so the order would matter), `@FILE`, `--`, an unbalanced quote,
`-o` / `-c` / PYTEST_ADDOPTS / PYTEST_PLUGINS (they can bring any option). `--ff` / `--nf` only reorder a full run. A `VAR=value`
in front of pytest can change what runs, so it is kept as a selection written `env:VAR=value`, but for the SAME_ENV names.

Spec: pytest 9.1 `--help`, pytest-xdist 3.8, and argparse for the word forms: `--opt VALUE`, `--opt=VALUE`, `-kVALUE`, `-k=VALUE`,
`-k VALUE` and clusters (`-qx`, `-xk VALUE`); a value word that starts with `-` and has no space is an error there, a gap here.

A `bash -c` script is read only when it is plain (runs_of): one command, or commands joined by a line end, `;` or `&&` under
`set -e` / `bash -e`, each `VAR=value ... PROGRAM ARGUMENTS`, with `2>&1 | tail -N` after it only under pipefail. All else is a gap.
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
REPEATS = ("-p", "--deselect", "--ignore", "--ignore-glob")    # pytest collects these; of any other value or selection the last wins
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
        """What makes it no plain run of its files, comparable. Sorted: a word whose order matters is a gap (`written twice`)."""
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


def _env(scope, word, names):
    """Record the setting WORD (`VAR=value`); NAMES holds the variables set so far."""
    name = word.split("=", 1)[0]
    if name in names:
        scope.gaps.append((f"twice:{word}", f"{name} is written twice"))
    elif name in ENV_OPTIONS:
        scope.gaps.append((f"env:{word}", "options from the environment"))
    elif name not in SAME_ENV:
        scope.env.append(word)
    names.add(name)


def _target(scope, word, command, names):
    if word.startswith("@"):
        scope.gaps.append((word, "arguments read from a file"))
    elif word.startswith("twice:"):                 # a gap's own word, in a check's name
        scope.gaps.append((word, "it is written twice"))
    elif word.startswith("env:"):
        if command:
            scope.gaps.append((word, "a check's form for VAR=value, not a path (a folder of that name is `./NAME`)"))
        elif ASSIGN_RE.fullmatch(word[4:]):
            _env(scope, word[4:], names)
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
        clean = f"./{clean}" if STEM_RE.fullmatch(clean) or clean.startswith(("env:", "twice:")) else clean
        if sep:
            if clean.endswith(".py") and node:
                scope.nodes.append(f"{clean}::{node}")
            else:
                scope.gaps.append((word, "a `::` target that names no test of a .py file"))
        elif clean not in scope.targets:
            (scope.files if clean.endswith(".py") else scope.dirs).append(clean)


def parse(args, env=(), command=False):
    """The Scope of pytest's arguments ARGS. COMMAND: real words of a command line, where a check's short names are no paths."""
    scope, names, once = Scope(), set(), set()
    for e in env:
        _env(scope, e, names)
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
        typed = f"{whole} {attached}" if used else whole
        twice = kept in once
        if (rule is not FLAG or kind == "select") and kept not in REPEATS:
            once.add(kept)
        if rule is not FLAG and not re.fullmatch(rule, attached):
            scope.gaps.append((typed, f"a value of {option} the table does not know"))
        elif twice:
            scope.gaps.append((f"twice:{typed}", f"{option} is written twice"))
        elif kind == "stop":
            scope.stops = True
        elif kind == "select":
            scope.selects.append((kept, attached))
        return used

    while i < len(args):
        w = args[i]
        if not w.startswith("-") or w == "-":
            _target(scope, w, command, names)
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


NAMES_RE = re.compile(r"\bpy\.?test\b", re.I)
# what a script is made of; at any other character (`|`, `&`, `(`, `<`, `>`, `$`, `*`, `#`, a backtick, ...) the reader stops: a gap
BLANK_RE = re.compile(r"[ \t]+(?:\\\n[ \t]*)*")
TOKEN_RE = re.compile(r"""(?P<tail>2>&1[ \t]*\|[ \t]*tail[ \t]+(?:-n[ \t]*-?|-)\d+(?=[ \t]*(?:$|;|\n|&&)))
    |(?P<join>&&|;(?!;)|\n)|(?P<word>(?:[\w@%+=:,./^-]|'[^']*'|"[^"$`\\]*")+)""", re.A | re.X)
SET_RE = re.compile(r"set -(?=[euo])([eu]*)(o pipefail)?")
SHELL_RE = re.compile(r"(?:\S*/)?(?:bash|sh)(?: --posix)?( -o pipefail)? -([eu]*)c")
# bash's reserved words, and its builtins that can change what later commands do or whether they run (`compgen -k`, `compgen -b`)
NOT_PLAIN = frozenset("""if then else elif fi case esac for select while until do done in function time coproc
    . : alias bg bind break builtin caller cd command complete compgen compopt continue declare dirs disown enable eval exec exit
    export fc fg getopts hash help history jobs kill let local logout mapfile popd printf pushd read readarray readonly return set
    shift shopt source suspend times trap type typeset ulimit umask unalias unset wait""".split())
# tools/mjs/run.py's wrapper of a job without a code-only snapshot: `bash -ec SETUP snapshot-fallback COMMAND...`
FALLBACK = [".venv/bin/python configure.py --version us", "fallback_t=$SECONDS", 'ninja -j"${MJS_CPUS:-4}" expected',
            'echo "mjs-fallback: expected/ built in $((SECONDS-fallback_t))s (m7-snapchain3)"', 'exec "$@"']


def _is_fallback(setup):
    lines = re.split(r"\n| ; ", setup)                      # a record's header has ` ; ` for a line end
    while re.fullmatch(r"git fetch origin [0-9a-f]{40}", lines[0]) and len(lines) > 1:
        lines.pop(0)
    return lines == FALLBACK


def _commands(script, errexit, pipefail):
    """The commands of the plain SCRIPT as word lists, or its gap, a (word, why). When such a script exits 0, each of its commands
    ran and passed: none is skipped and no failure is lost."""
    commands, joins, tailed, at = [[]], [], False, 0
    while at < len(script):
        m = BLANK_RE.match(script, at)
        if not m:
            m = TOKEN_RE.match(script, at)
            if not m:
                return ((script[at:].split() or [script[at]])[0][:40], "shell syntax outside the plain forms")
            if m["join"]:
                if commands[-1]:
                    commands.append([])
                    joins.append(m["join"])
                elif m["join"] == "&&" or joins and joins[-1] == "&&":
                    return "&&", "no command beside it"
            elif m["tail"]:
                tailed = True
                if not commands[-1]:
                    return m.group(), "no command before it"
            else:
                commands[-1] += shlex.split(m["word"])
        at = m.end()
    if not commands[-1]:
        commands.pop()
        if joins and joins.pop() == "&&":
            return "&&", "no command beside it"
    while commands and (m := SET_RE.fullmatch(" ".join(commands[0]))):
        errexit, pipefail = errexit or "e" in m[1], pipefail or bool(m[2])
        commands, joins = commands[1:], joins[1:]
    if len(commands) > 1 and not errexit:
        return "the script", "several commands without `set -e`: a failure of one is lost"
    if "&&" in joins and set(joins[joins.index("&&"):]) != {"&&"}:
        return "&&", "a command after the `&&` list: `set -e` ignores a failure inside the list"
    if tailed and not pipefail:
        return "| tail", "without `set -o pipefail` a failure is lost"
    return commands


def runs_of(words):
    """The Scopes of the pytest runs in the command WORDS (possibly `entry.sh SHA ...`, run.py's wrapper and `bash -c SCRIPT`); []
    when no word of it names pytest. What names pytest and cannot be read whole is one Scope with a gap, and no run."""
    w, gap = list(words), lambda word, why: [Scope(gaps=[(word, why)])]
    if not any(map(NAMES_RE.search, w)):
        return []
    if len(w) > 1 and w[0].rsplit("/", 1)[-1] == "entry.sh" and re.fullmatch(r"[0-9a-f]{40}", w[1]):
        w = w[2:]
    if w[:2] == ["bash", "-ec"] and w[3:4] == ["snapshot-fallback"] and _is_fallback(w[2]):
        w = w[4:]
    inner, outer, gaps = unwrap(w)
    if gaps:
        return [Scope(gaps=gaps)]
    if inner and is_pytest(inner[0]):
        return [parse(inner[1:], outer, command=True)]
    shell = SHELL_RE.fullmatch(" ".join(inner[:-1]))
    if not shell:
        return gap(" ".join(inner[:3])[:80], "a command that names pytest and cannot be read")
    commands = _commands(inner[-1], "e" in shell[2], bool(shell[1]))
    if isinstance(commands, tuple):
        return gap(*commands)
    out = []
    for command in commands:
        p, own, bad = unwrap(command)
        if bad:
            return [Scope(gaps=bad)]
        if not p or p[0] in NOT_PLAIN:
            return gap(p[0] if p else " ".join(command), "a shell word that is no plain command")
        if is_pytest(p[0]):
            out.append(parse(p[1:], [*outer, *own], command=True))
        elif any(map(NAMES_RE.search, p)):
            return gap(" ".join(p[:3])[:80], "a command that names pytest and cannot be read")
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
