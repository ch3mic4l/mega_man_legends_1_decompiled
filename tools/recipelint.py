#!/usr/bin/env python3
r"""recipelint: release recipes in a report, checked exactly ([L1]/[L2]; m7-recipelint1, retro 2026-11-27 proposal 2).

Design note (m7-recipelint1 r1; the format made smaller in m7-recipelint1fix r1). The old [L1]/[L2] checks inside
tools/reportlint.py modelled free-form shell (inline steps, tables, `sh` fences, subshells, lists) and failed four
reviews in a row, each review finding one more shell shape it got wrong (docs/recipelint-spec.md on lane4). This tool takes option (A) of the brief: exactness over coverage. A recipe is written in a
fixed format that the briefs demand, and the lint checks only that format, exactly. Anything outside it is a finding ("not a
recipe line") or, where the format is fine but the lint cannot decide, an unchecked note; never a silent pass. No shell parser
(option (B), e.g. bashlex) and no new dependency.

The format. A report section whose heading names `For the user` (not "For the user's ruling"), `user check`, `release recipe`,
`release listening` or `acceptance` holds the recipe as one or more fenced blocks with the info string `recipe`:

    ```recipe
    # env: desktop session on the host's display, PipeWire sound, fresh settings and data folders under $T
    # rev: 85c1f87f74adffa877b6f1788ce37b5e10ec09f4
    R="$HOME/mml-rel"
    git clone /home/chris/MML1 "$R"
    git -C "$R" checkout 85c1f87f74adffa877b6f1788ce37b5e10ec09f4
    T=$(mktemp -d)
    export XDG_CONFIG_HOME="$T/config" XDG_DATA_HOME="$T/data"
    "$R/build/pc/pc_game"
    unset XDG_CONFIG_HOME XDG_DATA_HOME
    rm -rf "$T"
    ```

Each block is a whole recipe, pasted line by line into one fresh terminal, so it is checked on its own. One command per line.
The format is kept SMALL on purpose (m7-recipelint1fix r1): a shape is in it only when the spec's cases or controls need it
and no removal or repair can hide in it; a shape that could hide one is rejected, not modelled. The closed set:
- blank, or a comment `# ...`; `# env: TEXT` declares the environment (host, display, sound, settings and data folders, env
  variables) and `# rev: SHA` pins the revision (a full 40-hex sha); each block needs both ([L1]).
- `NAME=WORD ...` (shell variables), `NAME=$(mktemp -d [-t] [TEMPLATE])` (a fresh folder), `export NAME[=WORD] ...`,
  `unset [-v] NAME ...`, `cd DIR`.
- a command: `[NAME=WORD ...] PROGRAM ARG ... [REDIRECTION ...]` or `env [-u NAME ...] [NAME=WORD ...] PROGRAM ARG ...`
  (`env` is the only wrapper, written bare, once, with no assignment before it). A redirection is `>`, `>>`, `2>`, `2>>`, `&>`,
  `<` with a target word, or `2>&1`, `>&2`, `1>&2` (it opens a file; it removes and makes no folder).
- the folder templates (below): `rm`, `rmdir`, `unlink`, `mv` (its sources) and `git worktree remove` remove a folder;
  `mkdir -p` makes one again. `git` is only those three templates. An interpreter (`python3`, `perl`, ...) runs a script
  named first, as written. `echo`, `true`, `false` and `:` start no program. Each block needs at least one command ([L1]).

The templates (m7-recipelint1fix2 r1). Every allowed command is an exact positional token template: a word is a
subcommand, an option or an operand by its POSITION in the template, never because it is spelled like one (so `git clone
worktree /dest` is a clone, and `mkdir -p --help DIR` is no repair). A line that does not fit its tool's template exactly is
not a recipe line [L1]; no option is modelled beyond the template. OPT... means options only before the first operand;
`--` ends them, a later word that starts with `-` is an operand (a path); an operand before `--` must not start with `-`,
and no option comes after an operand. A word with a `$` whose value starts with `-` (also with a leading unknown variable
taken empty: `"$U"--help`) is an option from a variable and is rejected wherever it stands.

    template                                        kept because                    why nothing hides in it
    rm [-rRfvdI...|--recursive|--force|--verbose|--dir]... [--] PATH...
                                                    the removals, cases 2-19        each operand is credited as removed
                                                                                    (a removal credited makes findings,
                                                                                    never hides one)
    rmdir [-v|--verbose]... [--] DIR...             a removal, control              same
    unlink [--] PATH                                a removal, control              same; exactly one operand
    mv [-fnv...|--force|--no-clobber|--verbose]... [--] SRC... DEST
                                                    a removal by move, control      sources credited as removed; a DEST in
                                                                                    or over a removed folder is a note
    mkdir (-p|--parents) [--] DIR...                the repair                      the only credited repair: options are
                                                                                    exactly one `-p`/`--parents` then `--`
    mkdir [--] DIR...                               controls                        credits no repair (safe side)
    git clone SRC DIR                               the revision pin                a program run (run check); makes and
                                                                                    removes no recipe folder
    git [-C DIR] checkout REV                       the revision pin                same
    git [-C DIR] worktree remove [-f|--force] [--] PATH
                                                    the worktree control            the subcommand is read after the
                                                                                    optional `-C DIR`, by position; PATH
                                                                                    credited as removed
    env [-u NAME]... [NAME=WORD]... PROGRAM ARG...  per-command environment         PROGRAM goes through these templates;
                                                                                    a PROGRAM starting with `-` is rejected
    INTERP SCRIPT ARG...                            scripted checks                 SCRIPT literal, first, no `-`
    NAME=$(mktemp -d [-t] [TEMPLATE])               the fresh `$T`                  TEMPLATE a closed charset, no `-` first
    [NAME=WORD...] PROGRAM ARG...                   every other command             a run: the [L2] check, no disk effect
A word is plain text, `'...'`, `"..."`, `$NAME` or `${NAME}`, and a leading `~/`. Everything else is not a recipe line, a finding
[L1]: `;`, `&&`, `||`, `&`, a pipeline `|`, `( )`, `{ }`, `$( )` (but the mktemp shape), backticks, globs, `\`, here-docs,
process substitution, unquoted `$X` whose value may split, `source`/`.`/`eval`/`exec`/`set`/`shopt`/`alias`/`declare`/functions,
every wrapper but `env` (`nice`, `nohup`, `timeout`, `setsid`, `command`, `time`, `xargs`, `sudo`, `busybox`, ...), a tool
the lint knows given by its path (`/bin/rm`, `/usr/bin/env`: write the bare name), a program whose name comes from a
variable, an option from a variable (a word with a `$` whose value starts with `-`), shells (`sh`, `bash`, ...), `awk`,
an interpreter with an option first (`python3 -c`), `find`, `rsync`, `shred`, `ln`, `printf`, a folder tool or `git` that
does not fit its template exactly, `env` options other than `-u NAME`, `export -f`, `NAME+=`, `$?`/`$1`/`$@`, a
descriptor redirection other than 1 and 2,
`$PWD` after a `cd`, `cd -`/`cd -P`, and setting, exporting or unsetting a name that changes how the shell finds or runs
programs (`PATH`, `HOME`, `IFS`, `LD_PRELOAD`, ...). The brief demands the format, so a recipe that needs a construct outside
it is rewritten into plain lines (a subshell's lines in a row, a conditional as its taken branch, a pipeline's output to a file).

[L2] No command (any program a line runs, but the folder shapes, which act on the paths of their own line) runs while an
exported variable points into a folder that an earlier line removed and no later `mkdir -p` made again. Folders and variables
are kept apart: a removal is a disk event, an export is shell state (a `VAR=... cmd` prefix and `env VAR=...` / `env -u VAR`
change only that command's environment). Values are expanded as the lines run: a variable never assigned stays a name of its
own (`${T}`; two different unset names are taken for two different folders), a variable the block unset is empty, `~` and
`$HOME` are `${HOME}`, `/` is the root folder, a relative path is under the start folder. `export NAME` with no value
exports the terminal's value, kept as `${NAME}` (a removal of `"$NAME"` is then exact); `unset NAME` then `export NAME`
exports nothing. A `cd` moves the working folder relative paths are resolved in (a program resolves an exported relative
value in its own working folder, when it runs). `rm ""` removes and `mkdir -p ""` makes nothing. Unchecked [L2] notes, never
a pass: a relative path after a `cd` whose folder is not resolved (it has a `..`, or it was removed), a path with `..`, a
variable assigned after it was used unset, a `mv` into a removed folder, an export compared against a literal home path, an
`export NAME` (the terminal's value) in a block that removes a folder not rooted at `${NAME}`, an environment-style name
(`XDG_CONFIG_HOME`; the terminal may export it already) the block never exports or unsets but assigns plainly or uses in a
removed path. Every exported value is taken for a path (a relative one is resolved when the program runs, so after a `cd` it
is a note); the path notes appear only once the block has removed something. Stated limits: programs other than the folder
shapes (`make`, a script, `git clone`) are taken to remove no recipe folder and to make none (a `git clone` into a removed
folder repairs nothing here: write `mkdir -p` or reorder the lines), and a removal path from a variable never assigned is
taken for a path, never an option.

Trigger ([L1] on a missing recipe, as docs/recipelint-spec.md): the brief asks for a recipe ("prepare ... (exact) commands",
"release recipe(s)", or "user check(s)" within about 100 characters of commands / recipe / prepare(d)), outside its `Why`
and `The ruling` sections. Then the report needs a recipe section with a recipe block. Free-form commands in a recipe
section outside a recipe block (a shell fence, a backticked step or cell) are checked for nothing: an unchecked [L1] note
each, where a recipe is wanted (the brief asks for one, or the section has a recipe block). A recipe block is checked wherever it stands and whatever the brief says.

Usage: .venv/bin/python tools/recipelint.py REPORT [--brief BRIEF]. Prints `recipelint: [RULE] PATH:LINE: text` per finding,
then `recipelint: unchecked [RULE] PATH:LINE: text` per note, then `recipelint: N findings, M unchecked notes`. Exit 0 no
finding (notes are no pass: read them), 1 findings, 2 usage or an unreadable file. Tests: tests/test_recipelint.py (the
spec's 19 cases and its controls).
"""
import argparse
import re
import sys
from pathlib import Path

# --- trigger and section rules (docs/recipelint-spec.md "The rule"; the old L_BRIEF_RE / L_SECTION_RE of reportlint) ---
BRIEF_RE = re.compile(r"\bprepare (?:their|the|its|each|all) (?:exact )?commands\b|\brelease recipes?\b"
                      r"|\buser checks?\b[^.\n]{0,100}?\b(?:commands?|recipes?|prepare[sd]?)\b"
                      r"|\b(?:commands?|recipes?|prepare[sd]?)\b[^.\n]{0,100}?\buser checks?\b", re.I)
SKIP_SECTION_RE = re.compile(r"^#{1,3}\s+(?:why\b|the ruling\b)", re.I)
BOILER_RE = re.compile(r"^\W*\*\*(?:obligation table|no demotions unless named|no token-spending waits)\b", re.I)
ITEM_RE = re.compile(r"^\s*(\d+)[.)]\s+(.*)$")
SECTION_RE = re.compile(r"^(#{1,6})\s.*(?:for the user(?!'s|’s)|user checks?|release (?:recipe|listening)|acceptance)", re.I)
HEADING_RE = re.compile(r"^(#{1,6})\s")
FENCE_RE = re.compile(r"^(\s*)(`{3,}|~{3,})\s*([^`\s]*)\s*(.*)$")
SHA40_RE = re.compile(r"[0-9a-f]{40}")
HEX_RE = re.compile(r"^[0-9a-f]{7,40}$")
# fence languages that hold no commands (no note)
TEXT_LANGS = {"text", "txt", "plain", "plaintext", "output", "log", "diff", "markdown", "md", "json", "yaml", "yml", "toml",
              "ini", "c", "cpp", "h", "python", "py", "lua", "nohighlight", "none", "csv", "xml", "html"}
SPAN_RE = re.compile(r"`([^`\n]+)`")

# --- line shapes ---
NAME_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
ASSIGN_RE = re.compile(r"^([A-Za-z_][A-Za-z0-9_]*)=")
MKTEMP_RE = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*)=("?)\$\(\s*mktemp\s+-d(?:\s+-t)?(?:\s+[A-Za-z0-9_.,+/%][A-Za-z0-9_.,+/%-]*)?'
                       r'\s*\)\2(\s+#.*)?$')
REDIR_RE = re.compile(r"(2>&1|1>&2|>&2|&>>|&>|[12]?>>|[12]?>|<)")
REDIR_NO_TARGET = {"2>&1", "1>&2", ">&2"}
# builtins and programs whose effect this lint does not model: their line is no recipe line
NOT_MODELLED = {
    "source": "`source` runs a file in this shell", ".": "`.` runs a file in this shell", "eval": "`eval` runs built text",
    "exec": "`exec` replaces the shell", "set": "`set` changes shell options", "shopt": "`shopt` changes shell options",
    "alias": "an alias", "unalias": "an alias", "declare": "`declare`", "typeset": "`typeset`", "local": "`local`",
    "readonly": "`readonly`", "let": "`let`", "trap": "`trap`", "function": "a shell function", "pushd": "`pushd`",
    "popd": "`popd`", "dirs": "`dirs`", "read": "`read` assigns variables", "mapfile": "`mapfile`", "readarray": "`readarray`",
    "getopts": "`getopts`", "hash": "`hash`", "enable": "`enable`", "builtin": "`builtin`", "caller": "`caller`",
    "exit": "`exit`", "return": "`return`", "break": "`break`", "continue": "`continue`", "logout": "`logout`",
    "wait": "`wait` (background jobs)", "jobs": "background jobs", "fg": "background jobs", "bg": "background jobs",
    "disown": "background jobs", "history": "`history`", "fc": "`fc`", "coproc": "`coproc`",
    "if": "a compound command", "then": "a compound command", "else": "a compound command", "elif": "a compound command",
    "fi": "a compound command", "for": "a loop", "while": "a loop", "until": "a loop", "do": "a loop", "done": "a loop",
    "case": "a compound command", "esac": "a compound command", "select": "a loop", "in": "a compound command",
    "xargs": "`xargs` runs other commands", "parallel": "`parallel` runs other commands", "sudo": "`sudo` changes the environment",
    "doas": "`doas` changes the environment", "su": "`su` changes the environment", "pkexec": "`pkexec`",
    "ssh": "`ssh` runs commands elsewhere", "watch": "`watch` runs other commands", "flock": "`flock` runs other commands",
    "chroot": "`chroot`", "script": "`script` runs other commands", "strace": "`strace` runs other commands",
    "ltrace": "`ltrace` runs other commands", "valgrind": "`valgrind` runs other commands", "gdb": "`gdb` runs other commands",
    "unshare": "`unshare`", "nsenter": "`nsenter`", "systemd-run": "`systemd-run`", "run-parts": "`run-parts`",
    "stdbuf": "`stdbuf` runs other commands", "busybox": "`busybox` runs other commands", "ionice": "`ionice` runs other commands", "taskset": "`taskset`", "chrt": "`chrt`",
}
# m7-recipelint1fix r1: shapes the format dropped (each could hide a removal or a repair behind its options or variables)
for _p in ("sh", "bash", "zsh", "dash", "ksh", "fish", "csh", "tcsh", "mksh", "rbash"):
    NOT_MODELLED[_p] = f"`{_p}` runs a shell: write its lines in the block"
for _p in ("awk", "gawk", "mawk", "nawk"):
    NOT_MODELLED[_p] = f"`{_p}` runs a program text"
for _p in ("nice", "nohup", "timeout", "setsid", "command", "time"):
    NOT_MODELLED[_p] = f"the wrapper `{_p}` (the only wrapper is `env [-u NAME] [NAME=WORD] PROGRAM`): write the plain command"
NOT_MODELLED.update({
    "find": "`find` (its options can delete)", "rsync": "`rsync` (its options can delete)", "shred": "`shred`",
    "ln": "`ln` makes a path alias (the lint compares paths as written)", "printf": "`printf` (write `echo`)",
    "mktemp": "`mktemp` other than `NAME=$(mktemp -d)`",
})
# a full-path program word whose base name is one of these is no recipe line (write the bare name: one way per tool)
KNOWN_TOOLS = set(NOT_MODELLED) | {"env", "rm", "rmdir", "unlink", "mv", "mkdir", "git", "echo", "true", "false"}
INTERP_RE = re.compile(r"(?:python[0-9.]*|perl[0-9.]*|ruby[0-9.]*|node|nodejs|php[0-9.]*|lua[0-9.]*|tclsh[0-9.]*|Rscript|pypy3?)")
REMOVERS = {"rm", "rmdir", "unlink", "mv"}
REMOVER_OPTS = {"rm": r"-[rRfvdI]+|--recursive|--force|--verbose|--dir", "rmdir": r"-v|--verbose",
                "unlink": r"(?!)", "mv": r"-[fnv]+|--force|--no-clobber|--verbose"}
LEAD_UNKNOWN_RE = re.compile(r"^(?:\$\{(?!HOME\}|mktemp#)[A-Za-z_][A-Za-z0-9_]*\})+")   # unknown leading values, maybe empty
FOLDER_SHAPES = {"rm", "mv", "mk", "mkdir", "wt"}   # act on the paths of their own line: no [L2] run check
# builtins that start no program and read no exported folder: no [L2] run check
NO_ENV_BUILTINS = {"echo", "true", "false", ":"}
# names that change how the shell finds or runs programs (or what `~` is): never assigned, exported or unset in a recipe
SPECIAL_NAMES = {"PATH", "IFS", "HOME", "PWD", "OLDPWD", "CDPATH", "BASH_ENV", "ENV", "SHELLOPTS", "BASHOPTS",
                 "PROMPT_COMMAND", "PS4", "GLOBIGNORE", "LD_PRELOAD", "LD_LIBRARY_PATH", "LD_AUDIT", "POSIXLY_CORRECT"}
ENV_STYLE_RE = re.compile(r"[A-Z][A-Z0-9_]+")


class NotRecipe(Exception):
    """A line outside the closed set of recipe line shapes."""


# ------------------------------------------------------------------ markdown
def report_lines(text):
    lines = re.split(r"\r?\n", text)
    return lines[:-1] if lines and lines[-1] == "" else lines


def brief_triggers(brief):
    """True when BRIEF asks for a recipe, outside its `Why` / `The ruling` sections and its standing paragraphs."""
    paras, para, skip = [], [], False

    def flush():
        if para and not skip:
            t = "\n".join(para)
            if not BOILER_RE.match(t):
                paras.append(t)
        para.clear()

    for x in (brief or "").splitlines():
        if x.startswith("#"):
            flush()
            skip = bool(SKIP_SECTION_RE.match(x))
            continue
        if not x.strip() or ITEM_RE.match(x) or BOILER_RE.match(x):
            flush()
            if not x.strip():
                continue
        para.append(x)
    flush()
    return any(BRIEF_RE.search(p) for p in paras)


def scan(lines):
    """-> (sections, fences). SECTIONS: [(heading line, level, first body line, last body line)] of the recipe sections;
    FENCES: [(open line, close line or None, info, [(line, text)])]; line numbers 1-based."""
    fences, sections, i, n = [], [], 0, len(lines)
    heads = []
    while i < n:
        x = lines[i]
        m = FENCE_RE.match(x)
        if m:
            mark, info = m.group(2), m.group(3).lower()
            body, j = [], i + 1
            close = None
            while j < n:
                c = re.match(r"^\s*(`{3,}|~{3,})\s*$", lines[j])
                if c and c.group(1)[0] == mark[0] and len(c.group(1)) >= len(mark):
                    close = j + 1
                    break
                body.append((j + 1, lines[j]))
                j += 1
            fences.append((i + 1, close, info, body))
            i = (close or n)
            continue
        h = HEADING_RE.match(x)
        if h:
            heads.append((i + 1, len(h.group(1)), bool(SECTION_RE.match(x))))
        i += 1
    for k, (ln, lvl, is_sec) in enumerate(heads):
        if not is_sec:
            continue
        end = n
        for ln2, lvl2, _ in heads[k + 1:]:
            if lvl2 <= lvl:
                end = ln2 - 1
                break
        sections.append((ln, lvl, ln + 1, end))
    return sections, fences


def in_sections(ln, sections):
    return any(a <= ln <= b for _, _, a, b in sections)


# ------------------------------------------------------------------ words
def tokenize(line):
    """LINE -> [token]; a token is ("op", text) for `|` or a redirection, or ("word", [part]) where a part is
    ("lit", text, quoted) or ("var", NAME, quoted). Raises NotRecipe for anything outside the closed set."""
    toks, i, n = [], 0, len(line)
    word, in_word = [], False

    def end_word():
        nonlocal word, in_word
        if in_word:
            toks.append(("word", word))
        word, in_word = [], False

    def var_at(j, quoted):
        """parse `$NAME` / `${NAME}` at J (line[j] == '$') -> (part, next index)."""
        if j + 1 < n and line[j + 1] == "{":
            m = re.match(r"\{([A-Za-z_][A-Za-z0-9_]*)\}", line[j + 1:])
            if not m:
                raise NotRecipe("a `${...}` other than `${NAME}`")
            return ("var", m.group(1), quoted), j + 1 + m.end()
        m = NAME_RE.match(line, j + 1)
        if m:
            return ("var", m.group(0), quoted), m.end()
        if line.startswith("$(", j):
            raise NotRecipe("a `$( )` command substitution (only `NAME=$(mktemp -d)` is a recipe shape)")
        raise NotRecipe(f"a special parameter or a lone `$` (`{line[j:j + 2]}`)")

    while i < n:
        c = line[i]
        if c in " \t":
            end_word()
            i += 1
            continue
        if not in_word:
            if c == "#":
                break
            m = REDIR_RE.match(line, i)
            if m:
                op = m.group(1)
                nxt = line[m.end():m.end() + 1]
                if nxt and nxt in "&|(<>":
                    raise NotRecipe(f"the redirection or operator `{line[i:m.end() + 1]}`")
                toks.append(("op", op))
                i = m.end()
                continue
            if c == "~":
                if i + 1 == n or line[i + 1] in "/ \t":
                    word, in_word = [("var", "HOME", False)], True
                    i += 1
                    continue
                raise NotRecipe("a `~user` path")
        if c == "|":
            end_word()
            if line.startswith("||", i):
                raise NotRecipe("an `||` list")
            toks.append(("op", "|"))
            i += 1
            continue
        if c in "><":
            if word and all(p[0] == "lit" and not p[2] for p in word) and "".join(p[1] for p in word).isdigit():
                raise NotRecipe(f"a redirection of descriptor {''.join(p[1] for p in word)}")
            end_word()
            continue
        if c in ";&()":
            names = {";": "a `;` list", "&": "an `&&` list or a background `&`", "(": "a subshell or `( )`",
                     ")": "a subshell or `( )`"}
            raise NotRecipe(names[c])
        in_word = True
        if c == "'":
            j = line.find("'", i + 1)
            if j < 0:
                raise NotRecipe("an unclosed `'`")
            word.append(("lit", line[i + 1:j], True))
            i = j + 1
            continue
        if c == '"':
            j, buf = i + 1, []
            while True:
                if j >= n:
                    raise NotRecipe('an unclosed `"`')
                d = line[j]
                if d == '"':
                    break
                if d == "\\":
                    if j + 1 < n and line[j + 1] in '"\\$`':
                        buf.append(line[j + 1])
                        j += 2
                        continue
                    raise NotRecipe("a `\\` escape inside `\"...\"`")
                if d == "`":
                    raise NotRecipe("a backtick command substitution")
                if d == "$":
                    if buf:
                        word.append(("lit", "".join(buf), True))
                        buf = []
                    part, j = var_at(j, True)
                    word.append(part)
                    continue
                buf.append(d)
                j += 1
            if buf or not word:
                word.append(("lit", "".join(buf), True))
            i = j + 1
            continue
        if c == "$":
            part, i = var_at(i, False)
            word.append(part)
            continue
        if c == "\\":
            raise NotRecipe("a `\\` escape or line continuation")
        if c == "`":
            raise NotRecipe("a backtick command substitution")
        if c in "*?[":
            raise NotRecipe("a glob")
        if c in "{}":
            raise NotRecipe("a `{ }` group or brace expansion")
        if c == "!":
            raise NotRecipe("a `!` (negation or history)")
        if c == "~":
            if (len(word) == 1 and word[0][0] == "lit" and not word[0][2] and re.fullmatch(r"[A-Za-z_]\w*=", word[0][1])
                    and (i + 1 == n or line[i + 1] in "/ \t")):
                word.append(("var", "HOME", False))   # `R=~/x`: an assignment's leading tilde
                i += 1
                continue
            raise NotRecipe("a `~` not at the start of a word (write `$HOME`)")
        j = i
        while j < n and line[j] not in " \t'\"$\\`*?[{}!~|&;()<>":
            j += 1
        if j == i:
            raise NotRecipe(f"the character `{c}`")
        word.append(("lit", line[i:j], False))
        i = j
    end_word()
    return toks


def lit(word):
    """the word's text when it is all literal, else None."""
    return "".join(p[1] for p in word) if all(p[0] == "lit" for p in word) else None


def word_text(word):
    return "".join(p[1] if p[0] == "lit" else ("~" if p[1] == "HOME" and k == 0 and not p[2] else "$" + p[1])
                   for k, p in enumerate(word))


# ------------------------------------------------------------------ the model
class Shell:
    """One recipe block's state: variables (value, exported) and the disk events (removals, `mkdir -p`)."""

    def __init__(self):
        self.vars = {}          # name -> [value or None, exported]
        self.symbolic = set()   # names expanded while unset (kept as `${NAME}`)
        self.events = []        # ("rm" | "mk", segs, line)
        self.cd_line = None     # the first `cd`'s line
        self.cwd = ["${PWD}"]   # the working folder's segments; None after a `cd` the lint cannot resolve
        self.lost_cd = None     # the line of that `cd`
        self.mktemp = 0
        self.fresh = {}         # `${mktemp#N}` -> how a message shows it
        self.touched = set()    # names this block exported or unset (their inherited state no longer matters)
        self.unset_names = set()  # names this block unset and has not assigned since (`export NAME` then exports no value)

    def show(self, segs):
        t = segs_text(segs)
        for k, v in self.fresh.items():
            t = t.replace(k, v)
        return t

    def expand(self, word, line_no, notes, assign=False):
        """WORD's value: known variables put in, an unset one kept as `${NAME}`. Unquoted expansions that may split are
        no recipe words."""
        out = []
        for p in word:
            if p[0] == "lit":
                out.append(p[1])
                continue
            name, quoted = p[1], p[2]
            if name in ("PWD", "OLDPWD") and self.cd_line is not None and name not in self.vars:
                raise NotRecipe(f"`${name}` after a `cd` (write the folder from a variable)")
            v = self.vars.get(name, [None, False])[0]
            if v is None and name in self.unset_names:
                v = ""      # unset in this block: empty
            if v is None:
                self.symbolic.add(name)
                v = "${" + name + "}"
            if not quoted and not assign and (re.search(r"[\s*?\[]", v) or
                                              re.search(r"\$\{(?!HOME\}|mktemp#)", v)):
                raise NotRecipe(f"`${name}` unquoted, and its value is unknown or may split: quote it")
            out.append(v)
        return "".join(out)

    def assign(self, name, value, line_no, notes, export=None):
        check_name(name)
        self.unset_names.discard(name)
        if name in self.symbolic:
            notes.append(("L2", line_no, f"`{name}` is assigned after a line used it unset (as `${{{name}}}`): the paths "
                          "before and after cannot be compared; unchecked, not a pass. Assign it before its first use"))
            self.symbolic.discard(name)
        cur = self.vars.setdefault(name, [None, False])
        cur[0] = value
        if export:
            cur[1] = True
            self.touched.add(name)

    def path(self, value, line_no, notes, what):
        """VALUE as a list of path segments, or None (with a note) when it cannot be resolved."""
        if value.startswith("/") or value.startswith("${"):
            segs = value.split("/")
        else:
            if self.cwd is None:
                notes.append(("L2", line_no, f"{what} `{value}` is relative after the `cd` at line {self.lost_cd}, whose "
                              "folder is not resolved: unchecked, not a pass. Write the path from a variable or `/`"))
                return None
            segs = self.cwd + value.split("/")
        segs = [s for s in segs if s not in ("", ".")]
        if ".." in segs:
            notes.append(("L2", line_no, f"{what} `{value}` has a `..`: not resolved; unchecked, not a pass"))
            return None
        return segs

    def removed_at(self, segs):
        """(removed path, line) when the folder SEGS lies in (or is) a removed folder not made again since, else None."""
        state = None
        for kind, ev, ln in self.events:
            if kind == "rm" and segs[:len(ev)] == ev:
                state = (ev, ln)
            elif kind == "mk" and state is not None and ev[:len(segs)] == segs:
                state = None
        return state


def check_name(name):
    if name in SPECIAL_NAMES or name.startswith("BASH_FUNC_"):
        raise NotRecipe(f"`{name}` changes how the shell finds or runs programs: a recipe never sets or unsets it")


def segs_text(segs):
    s = "/".join(segs)
    return s if segs and segs[0].startswith("${") else "/" + s


class Block:
    """Check one recipe block's lines."""

    def __init__(self, body, out, notes):
        self.body, self.out, self.notes = body, out, notes
        self.sh = Shell()
        self.commands = 0
        self.home_notes = set()
        self.path_notes = set()
        self.l2_lines = set()

    # --- a program run
    def run(self, ln, overrides, unset, text):
        """the [L2] check for a program that runs at line LN with the shell's exports changed by OVERRIDES (name -> value)
        and UNSET (`env -u`)."""
        sh = self.sh
        env, inherited = {}, set()
        for k, (v, e) in sh.vars.items():
            if not e:
                continue
            if v is None:
                if k in sh.unset_names:
                    continue    # `unset X` then `export X`: exported with no value, so not in the environment
                v = "${" + k + "}"   # `export X` with the terminal's value: unknown, kept as its own name
                inherited.add(k)
            env[k] = v
        for k in unset:
            env.pop(k, None)
            inherited.discard(k)
        for k, v in overrides.items():
            env[k] = v
            inherited.discard(k)
        stale = []
        if not any(kind == "rm" for kind, _, _ in sh.events):
            return      # nothing removed yet: nothing can be stale
        for k in sorted(env):
            if env[k] == "":
                continue    # an empty value names no folder
            pn = []
            p = sh.path(env[k], ln, pn, f"exported `{k}`")
            if (k, env[k]) not in self.path_notes:
                self.path_notes.add((k, env[k]))
                self.notes += pn
            if p is None:
                continue
            self.home_check(ln, k, p)
            hit = sh.removed_at(p)
            if hit:
                stale.append((k, hit))
            elif (k in inherited and ("inherited", k) not in self.path_notes
                  and any(kind == "rm" and ev[:1] != p[:1] for kind, ev, _ in sh.events)):
                # a removal not rooted at the same name: the terminal's value may lie in it
                self.path_notes.add(("inherited", k))
                self.notes.append(("L2", ln, f"`export {k}` exports the terminal's value, which the lint does not know, and "
                                   f"the block removes a folder: `{text[:40]}` may run with it in a removed folder; "
                                   f"unchecked, not a pass. Give it a value (`export {k}=...`) or `unset` it"))
        # an environment-style name the block never exported or unset, assigned plainly or used unset (as `${NAME}`) in a
        # removed path: the terminal may export it already
        cand = {k: v for k, (v, e) in sh.vars.items() if not e and v is not None}
        for k in sh.symbolic:
            if sh.vars.get(k, [None])[0] is None:
                cand.setdefault(k, "${" + k + "}")
        for k, v in sorted(cand.items()):
            if k in sh.touched or k in env or not ENV_STYLE_RE.fullmatch(k):
                continue
            p = sh.path(v, ln, [], f"`{k}`") if v else None
            hit = p is not None and sh.removed_at(p)
            if hit and (k, hit[1]) not in self.path_notes:
                self.path_notes.add((k, hit[1]))
                self.notes.append(("L2", ln, f"`{k}` is never exported or unset in the block; if the terminal "
                                   f"exports it already, `{text[:40]}` runs with it in `{sh.show(hit[0])}`, removed at line "
                                   f"{hit[1]}: unchecked, not a pass. `export` or `unset` it explicitly"))
        if stale and ln not in self.l2_lines:
            self.l2_lines.add(ln)
            names = ", ".join(k for k, _ in stale)
            where = "; ".join(sorted({f"`{sh.show(r)}` removed at line {rl}" for _, (r, rl) in stale}))
            self.out.append(("L2", ln, f"`{text[:60]}` runs with {names} still exported into a removed folder ({where}): "
                             "`unset` it (or export it elsewhere, or `mkdir -p` the folder) before this line"))

    def home_check(self, ln, name, segs):
        """an export under `${HOME}` against a literal home-path removal (or the other way) cannot be compared."""
        for kind, ev, _ in self.sh.events:
            if kind != "rm":
                continue
            a, b = segs[:1] == ["${HOME}"], ev[:1] == ["${HOME}"]   # `[]` is the root folder
            lit_home = lambda s: s and s[0] in ("home", "root")
            if (a and lit_home(ev)) or (b and lit_home(segs)):
                key = (name, tuple(ev))
                if key not in self.home_notes:
                    self.home_notes.add(key)
                    self.notes.append(("L2", ln, f"exported `{name}` (`{self.sh.show(segs)}`) and the removed "
                                       f"`{self.sh.show(ev)}` mix `$HOME` and a literal home path: not compared; "
                                       "unchecked, not a pass. Write both from `$HOME`"))

    # --- the line shapes
    def line(self, ln, text):
        s = text.strip()
        if not s:
            return
        if s.startswith("#"):
            return
        m = MKTEMP_RE.match(s)
        if m:
            self.commands += 1
            self.sh.mktemp += 1
            self.sh.fresh["${mktemp#%d}" % self.sh.mktemp] = f"${m.group(1)} (mktemp, line {ln})"
            self.sh.assign(m.group(1), "${mktemp#%d}" % self.sh.mktemp, ln, self.notes)
            return
        toks = tokenize(s)
        if not toks:
            return
        if toks[0][0] == "op":
            raise NotRecipe(f"a line that starts with `{toks[0][1]}`")
        first = lit(toks[0][1])
        if first in ("export", "unset", "cd") and len(toks[0][1]) == 1 and not toks[0][1][0][2]:
            if any(t[0] == "op" for t in toks):
                raise NotRecipe(f"`{first}` with a pipe or a redirection")
            return getattr(self, "do_" + first)(ln, [t[1] for t in toks[1:]])
        if ("op", "|") in toks:
            raise NotRecipe("a pipeline (its parts run at once; a recipe has none: write a redirection to a file)")
        words = [t[1] for t in toks if t[0] == "word"]
        if all(t[0] == "word" for t in toks) and all(self.assignment(w) for w in words):
            for w in words:
                name, val = self.assignment(w)
                self.sh.assign(name, self.sh.expand(val, ln, self.notes, assign=True), ln, self.notes)
            return
        self.command(ln, self.strip_redirections(ln, toks), s)

    @staticmethod
    def assignment(word):
        """(NAME, value word) when WORD is `NAME=...`, else None; `NAME+=` is no recipe word."""
        if not word or word[0][0] != "lit" or word[0][2]:
            return None
        t = word[0][1]
        if re.match(r"^[A-Za-z_][A-Za-z0-9_]*\+=", t):
            raise NotRecipe("a `NAME+=` append")
        m = ASSIGN_RE.match(t)
        if not m:
            return None
        rest = t[m.end():]
        val = ([("lit", rest, False)] if rest else []) + list(word[1:])
        return m.group(1), val

    def strip_redirections(self, ln, toks):
        words, k = [], 0
        while k < len(toks):
            kind, v = toks[k]
            if kind == "op":
                if not words:
                    raise NotRecipe(f"a redirection `{v}` before the program")
                if v not in REDIR_NO_TARGET:
                    if k + 1 >= len(toks) or toks[k + 1][0] != "word":
                        raise NotRecipe(f"a redirection `{v}` with no target")
                    self.sh.expand(toks[k + 1][1], ln, self.notes)
                    k += 1
            else:
                words.append(v)
            k += 1
        return words

    def do_export(self, ln, words):
        if not words:
            raise NotRecipe("`export` with no name")
        for w in words:
            a = self.assignment(w)
            if a:
                self.sh.assign(a[0], self.sh.expand(a[1], ln, self.notes, assign=True), ln, self.notes, export=True)
                continue
            t = lit(w)
            if t is None or not NAME_RE.fullmatch(t):
                raise NotRecipe(f"`export {word_text(w)}` (only `export NAME` and `export NAME=WORD`)")
            check_name(t)
            self.sh.vars.setdefault(t, [None, False])[1] = True   # no value: the terminal's (see `run`)
            self.sh.touched.add(t)

    def do_unset(self, ln, words):
        names = [lit(w) for w in words]
        if names and names[0] == "-v":
            names = names[1:]
        if not names or any(t is None or not NAME_RE.fullmatch(t) for t in names):
            raise NotRecipe("`unset` other than `unset [-v] NAME ...`")
        for t in names:
            check_name(t)
            self.sh.vars.pop(t, None)
            self.sh.touched.add(t)
            self.sh.unset_names.add(t)

    def do_cd(self, ln, words):
        if len(words) != 1:
            raise NotRecipe("`cd` other than `cd DIR`")
        sh = self.sh
        val = sh.expand(words[0], ln, self.notes)
        if val.startswith("-"):
            raise NotRecipe("`cd` with an option or `-`")
        if sh.cd_line is None:
            sh.cd_line = ln
        p = sh.path(val, ln, [], "`cd` folder")
        if p is not None and sh.removed_at(p):
            self.notes.append(("L2", ln, f"`cd` into `{sh.show(p)}`, a removed folder: the `cd` fails and the folder after "
                               "it is not modelled; unchecked, not a pass"))
            p = None
        sh.cwd = p
        if p is None:
            sh.lost_cd = ln

    def command(self, ln, words, text):
        """a program run, with its prefix assignments and its `env`, then its effect on disk."""
        overrides, unset = {}, []
        while words and self.assignment(words[0]):
            name, val = self.assignment(words[0])
            check_name(name)
            overrides[name] = self.sh.expand(val, ln, self.notes, assign=True)
            words = words[1:]
        if not words:
            raise NotRecipe("a prefix assignment with no program")
        prog = self.program(words[0])
        if prog == "env":
            if overrides:
                raise NotRecipe("assignments before `env` (write them after it)")
            words, overrides, unset = self.unwrap_env(ln, words[1:])
            prog = self.program(words[0])
            if prog == "env":
                raise NotRecipe("`env` inside `env`")
        for w in words[1:]:
            # an option from a variable, also when a leading variable the lint does not know is empty (`"$U"--help`)
            if any(p[0] == "var" for p in w) and LEAD_UNKNOWN_RE.sub("", self.sh.expand(w, ln, self.notes)).startswith("-"):
                raise NotRecipe(f"an option from a variable (`{word_text(w)}`): write the option itself")
        args = [lit(w) for w in words[1:]]
        if INTERP_RE.fullmatch(prog) and not (args and args[0] and not args[0].startswith("-")):
            raise NotRecipe(f"`{prog}` other than `{prog} SCRIPT ...` (a script file named as written, first)")
        shape = self.template(prog, words[1:])
        self.commands += 1
        if shape[0] not in FOLDER_SHAPES and prog not in NO_ENV_BUILTINS:
            self.run(ln, overrides, unset, text)
        self.effect(ln, shape)

    def program(self, word):
        """WORD's base name as a program; full-path forms of the tools the lint knows, a name from a variable, a value and
        the not-modelled programs are no recipe line."""
        if not word or any(p[0] == "var" for p in word) and len(word) == 1:
            raise NotRecipe(f"a program from a variable (`{word_text(word)}`)")
        base, slash = [], False
        for p in reversed(word):
            if p[0] == "var":
                raise NotRecipe(f"a program whose name comes from a variable (`{word_text(word)}`)")
            if "/" in p[1]:
                base.insert(0, p[1].rsplit("/", 1)[1])
                slash = True
                break
            base.insert(0, p[1])
        base = "".join(base)
        full = lit(word)
        if base == "":
            raise NotRecipe(f"an empty program name (`{word_text(word)}`)")
        if word_text(word).startswith("-"):
            raise NotRecipe(f"`{word_text(word)}` in the program's place (an option, or a word after `env`'s assignments)")
        if full is not None and (HEX_RE.match(full)):
            raise NotRecipe(f"`{full}` is a value, not a command")
        if slash and (base in KNOWN_TOOLS or base in REMOVERS):
            raise NotRecipe(f"`{word_text(word)}`: a tool the lint knows, given by its path (write `{base}`)")
        if base in NOT_MODELLED or base in ("export", "unset", "cd") or ASSIGN_RE.match(base):
            raise NotRecipe(NOT_MODELLED.get(base, f"`{base}` after a prefix assignment or `env`"))
        return base

    @staticmethod
    def template(prog, words):
        """the exact positional template PROG WORDS fits (m7-recipelint1fix2 r1; the table in the docstring, "The folder
        templates"): -> (kind, ...). A folder tool or `git` that fits no template exactly is no recipe line; a word is
        never taken for a subcommand, an option or an operand by its spelling alone, only by its position."""
        args = [lit(w) for w in words]
        if prog in REMOVERS or prog == "mkdir":
            # PROG [OPT ...] [--] OPERAND ...: options only before the first operand, `--` ends them, `-` is an operand
            k, opts = 0, []
            while k < len(args) and args[k] and args[k].startswith("-") and len(args[k]) > 1 and args[k] != "--":
                opts.append(args[k])
                k += 1
            if k < len(args) and args[k] == "--":
                k += 1
            elif any(x and x.startswith("-") and len(x) > 1 for x in args[k:]):
                raise NotRecipe(f"`{prog}` with an option after a path (options come first; write `--` before a "
                                "path that starts with `-`)")
            ops = words[k:]
            if prog == "mkdir":
                if opts not in ([], ["-p"], ["--parents"]) or not ops:
                    raise NotRecipe("`mkdir` other than `mkdir -p [--] DIR ...` or `mkdir [--] DIR ...`")
                return ("mk" if opts else "mkdir", ops)
            bad = [x for x in opts if not re.fullmatch(REMOVER_OPTS[prog], x)]
            if bad:
                raise NotRecipe(f"`{prog} {bad[0]}`")
            if not ops or (prog == "unlink" and len(ops) != 1) or (prog == "mv" and len(ops) < 2):
                raise NotRecipe(f"`{prog}` with the wrong number of paths")
            return ("mv", ops[:-1], ops[-1]) if prog == "mv" else ("rm", ops)
        if prog != "git":
            return ("run",)
        # git [-C DIR] SUBCOMMAND ...: the subcommand is the word after the optional `-C DIR`, by position
        def operand(x, w):
            return w is not None and not (x or "").startswith("-")
        k, cdir = 0, None
        if args[:1] == ["-C"]:
            if len(args) < 2 or not operand(args[1], words[1]):
                raise NotRecipe("`git -C` with no folder")
            k, cdir = 2, words[1]
        sub, rest, wrest = args[k:k + 1], args[k + 1:], words[k + 1:]
        if sub == ["clone"] and cdir is None and len(rest) == 2 and all(operand(x, w) for x, w in zip(rest, wrest)):
            return ("run",)
        if sub == ["checkout"] and len(rest) == 1 and operand(rest[0], wrest[0]):
            return ("run",)
        if sub == ["worktree"] and rest[:1] == ["remove"]:
            j = 1
            if rest[j:j + 1] in (["-f"], ["--force"]):
                j += 1
            if rest[j:j + 1] == ["--"]:
                if len(rest) == j + 2:
                    return ("wt", cdir, wrest[j + 1])
            elif len(rest) == j + 1 and operand(rest[j], wrest[j]):
                return ("wt", cdir, wrest[j])
        raise NotRecipe("a `git` other than `git clone SRC DIR`, `git [-C DIR] checkout REV` or "
                        "`git [-C DIR] worktree remove [-f|--force] [--] PATH`")

    def unwrap_env(self, ln, rest):
        """`env [-u NAME ...] [NAME=WORD ...] PROGRAM ...` -> (program words, overrides, unset names)."""
        o, u, k = {}, [], 0
        while k < len(rest) and lit(rest[k]) == "-u":
            name = lit(rest[k + 1]) if k + 1 < len(rest) else None
            if not (name and NAME_RE.fullmatch(name)):
                raise NotRecipe("`env -u` with no plain name")
            check_name(name)
            u.append(name)
            k += 2
        if k < len(rest) and (lit(rest[k]) or "").startswith("-"):
            raise NotRecipe(f"`env {lit(rest[k])}` (the only `env` option is `-u NAME`)")
        while k < len(rest) and self.assignment(rest[k]):
            name, val = self.assignment(rest[k])
            check_name(name)
            o[name] = self.sh.expand(val, ln, self.notes, assign=True)
            u = [x for x in u if x != name]
            k += 1
        if k >= len(rest):
            raise NotRecipe("`env` with no program")
        return rest[k:], o, u

    def effect(self, ln, shape):
        """the disk effect of the template SHAPE (`template`): a removal, or the repair of `mkdir -p`."""
        sh, kind = self.sh, shape[0]
        if kind == "wt":
            _, cdir, path = shape
            val = sh.expand(path, ln, self.notes)
            if cdir is not None and not (val.startswith("/") or val.startswith("${")):
                self.notes.append(("L2", ln, f"`git -C ... worktree remove {val}`: a relative path under `-C` is not "
                                   "resolved; unchecked, not a pass"))
                return
            self.remove(ln, val)
        elif kind == "mk":
            for w in shape[1]:
                v = sh.expand(w, ln, self.notes)
                p = sh.path(v, ln, self.notes, "`mkdir -p` path") if v else None   # `mkdir -p ""` makes nothing
                if p is not None:
                    sh.events.append(("mk", p, ln))
        elif kind == "mv":
            _, srcs, dest = shape
            d = sh.path(sh.expand(dest, ln, self.notes), ln, self.notes, "`mv` destination")
            if d is not None and any(k == "rm" and (d[:len(ev)] == ev or ev[:len(d)] == d) for k, ev, _ in sh.events):
                self.notes.append(("L2", ln, f"`mv` into `{sh.show(d)}`, in or over a removed folder: what it makes again "
                                   "is not modelled; unchecked, not a pass"))
            for w in srcs:
                self.remove(ln, sh.expand(w, ln, self.notes))
        elif kind == "rm":
            for w in shape[1]:
                self.remove(ln, sh.expand(w, ln, self.notes))

    def remove(self, ln, value):
        if value == "":
            return      # `rm ""` removes nothing
        p = self.sh.path(value, ln, self.notes, "removed path")
        if p is not None:
            self.sh.events.append(("rm", p, ln))

    def check(self):
        """-> (env line or None, rev values [(line, text)], command count)."""
        env, revs = None, []
        for ln, text in self.body:
            s = text.strip()
            m = re.match(r"^#\s*env\s*:\s*(.*)$", s, re.I)
            if m:
                if m.group(1).strip():
                    env = env or ln
                else:
                    self.out.append(("L1", ln, "`# env:` with no environment"))
                continue
            m = re.match(r"^#\s*rev(?:ision)?\s*:\s*(.*)$", s, re.I)
            if m:
                revs.append((ln, m.group(1).strip()))
                continue
            try:
                self.line(ln, text)
            except NotRecipe as e:
                self.out.append(("L1", ln, f"not a recipe line ({e}): `{s[:60]}`; write one plain command per line "
                                 "(tools/recipelint.py, \"The format\")"))
        return env, revs, self.commands


# ------------------------------------------------------------------ the lint
def lint_text(text, brief=None):
    """-> (findings, notes), each [(rule, line, text)] sorted by line."""
    lines = report_lines(text)
    sections, fences = scan(lines)
    out, notes = [], []
    blocks = [f for f in fences if f[2] == "recipe"]
    for open_ln, close, _, body in blocks:
        if close is None:
            out.append(("L1", open_ln, "the recipe block is not closed"))
        b = Block(body, out, notes)
        env, revs, ncmd = b.check()
        if env is None:
            out.append(("L1", open_ln, "the recipe block declares no environment: add `# env: <host, display, sound, "
                        "settings and data folders, env variables>`"))
        good = [(ln, r) for ln, r in revs if SHA40_RE.fullmatch(r)]
        for ln, r in revs:
            if not SHA40_RE.fullmatch(r):
                out.append(("L1", ln, f"`# rev: {r[:50]}` is not a full 40-hex sha"))
        if not revs:
            out.append(("L1", open_ln, "the recipe block pins no revision: add `# rev: <full 40-hex sha>`"))
        elif len({r for _, r in good}) > 1:
            out.append(("L1", good[1][0], "the recipe block pins two different revisions"))
        if ncmd == 0:
            out.append(("L1", open_ln, "the recipe block gives no command (a comment, a bare value or a variable is none)"))
        if not in_sections(open_ln, sections):
            notes.append(("L1", open_ln, "a recipe block outside a recipe section (`## For the user`, `user check`, `release "
                          "recipe`, `release listening`, `acceptance`): checked, but it does not count as the report's recipe"))
    wanted = brief is not None and brief_triggers(brief)
    if wanted:
        if not sections:
            out.append(("L1", 1, "the brief asks for a release recipe / user checks and the report has no section for it: add "
                        "`## For the user` with a ```recipe block (tools/recipelint.py, \"The format\")"))
        elif not any(in_sections(f[0], sections) for f in blocks):
            out.append(("L1", sections[0][0], "the brief asks for a release recipe / user checks and the recipe section has no "
                        "```recipe block: write the environment, the pinned revision and the exact commands in one "
                        "(tools/recipelint.py, \"The format\")"))
    # free-form commands in a recipe section, outside recipe blocks: never checked, so a note each (only where a recipe is
    # wanted: the brief asks for one, or the report has a recipe block in a recipe section)
    if not (wanted or any(in_sections(f[0], sections) for f in blocks)):
        sections = []
    fenced = set()
    for open_ln, close, info, body in fences:
        fenced.update(range(open_ln, (close or len(lines)) + 1))
        if info == "recipe" or info in TEXT_LANGS or not in_sections(open_ln, sections):
            continue
        if not any(x.strip() for _, x in body):
            continue
        notes.append(("L1", open_ln, f"a ```{info or '(no language)'} fence in the recipe section: free-form commands are "
                      "not checked; unchecked, not a pass. Move them into a ```recipe block"))
    spans = []
    for ln, x in enumerate(lines, 1):
        if ln in fenced or not in_sections(ln, sections) or HEADING_RE.match(x):
            continue
        for m in SPAN_RE.finditer(x):
            v = m.group(1).strip()
            if HEX_RE.match(v):
                continue
            if re.search(r"\s|/|^\$|^\"", v) or (ITEM_RE.match(x) or re.match(r"^\s*[-*+]\s", x)
                                                  or x.lstrip().startswith("|")):
                spans.append((ln, v))
    if spans:
        notes.append(("L1", spans[0][0], f"{len(spans)} backticked entr{'y' if len(spans) == 1 else 'ies'} in the recipe "
                      "section outside a ```recipe block (" + ", ".join(f"`{v[:30]}` :{ln}" for ln, v in spans[:3])
                      + "): not checked as commands; unchecked, not a pass. Put the recipe's commands in a ```recipe block"))
    seen, uniq = set(), []
    for t in notes:
        if t not in seen:
            seen.add(t)
            uniq.append(t)
    key = lambda t: (t[1], t[0])
    return sorted(out, key=key), sorted(uniq, key=key)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Release recipes in a report: [L1] format, environment, revision, commands; "
                                 "[L2] no command runs with an export into a removed folder.")
    ap.add_argument("report")
    ap.add_argument("--brief")
    a = ap.parse_args(argv)
    try:
        text = Path(a.report).read_text(errors="replace")
        brief = Path(a.brief).read_text(errors="replace") if a.brief else None
    except OSError as e:
        print(f"recipelint: cannot read: {e}", file=sys.stderr)
        return 2
    out, notes = lint_text(text, brief)
    for rule, ln, msg in out:
        print(f"recipelint: [{rule}] {a.report}:{ln}: {msg}")
    for rule, ln, msg in notes:
        print(f"recipelint: unchecked [{rule}] {a.report}:{ln}: {msg}")
    print(f"recipelint: {len(out)} finding{'s' if len(out) != 1 else ''}, {len(notes)} unchecked note"
          f"{'s' if len(notes) != 1 else ''}")
    return 1 if out else 0


if __name__ == "__main__":
    sys.exit(main())
