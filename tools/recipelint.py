#!/usr/bin/env python3
r"""recipelint: release recipes in a report, checked exactly ([L1]/[L2]; m7-recipelint1, retro 2026-11-27 proposal 2).

Design note (m7-recipelint1 r1). The old [L1]/[L2] checks inside tools/reportlint.py modelled free-form shell (inline steps,
tables, `sh` fences, subshells, lists) and failed four reviews in a row, each review finding one more shell shape it got wrong
(docs/recipelint-spec.md on lane4). This tool takes option (A) of the brief: exactness over coverage. A recipe is written in a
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

Each block is a whole recipe, pasted line by line into one fresh terminal, so it is checked on its own. One command per line;
the closed set of line shapes is:
- blank, or a comment `# ...`; `# env: TEXT` declares the environment (host, display, sound, settings and data folders, env
  variables) and `# rev: SHA` pins the revision (a full 40-hex sha); each block needs both ([L1]).
- `NAME=WORD ...` (shell variables), `NAME=$(mktemp -d [WORD...])` (a fresh folder), `export NAME[=WORD] ...`, `unset NAME ...`,
  `cd WORD`.
- a command: `[NAME=WORD ...] PROGRAM ARG ... [REDIRECTION ...]`, optionally piped (`a | b`). A redirection is `>`, `>>`, `2>`,
  `2>>`, `&>`, `<` with a target word, or `2>&1`, `>&2`, `1>&2`. Wrappers `env [-i] [-u NAME] [NAME=WORD]`, `nice`, `nohup`,
  `timeout`, `setsid`, `command`, `time` are seen through. `rm`, `rmdir`, `unlink`, `mv` (its sources) and `git worktree remove`
  remove a folder; `mkdir -p` makes one again. Each block needs at least one command ([L1]).
A word is plain text, `'...'`, `"..."`, `$NAME` or `${NAME}`, and a leading `~/`. Everything else is not a recipe line, a finding
[L1]: `;`, `&&`, `||`, `&`, `( )`, `{ }`, `$( )` (but the mktemp shape), backticks, globs, `\`, here-docs, process substitution,
unquoted `$X` whose value may split, `source`/`.`/`eval`/`exec`/`set`/`shopt`/`alias`/`declare`/functions, `xargs`, `sudo`,
`busybox`, `sh -c`, `find -delete`/`-exec`, `rsync --delete`, `git clean`, `export -f`, `NAME+=`, `$?`/`$1`/`$@`, a
descriptor redirection other than 1 and 2, `$PWD` after a `cd`. The brief demands the
format, so a recipe that needs a construct outside it is rewritten into plain lines (a subshell's lines in a row, a
conditional as its taken branch).

[L2] No command (any program a line runs, but the folder shapes `rm`, `rmdir`, `unlink`, `mv`, `mkdir`, `mktemp` and `git
worktree remove`, which act on the paths of their own line) runs while an exported variable points into a folder that an
earlier line removed and no later `mkdir -p` made again. Folders and variables are kept apart: a removal is a disk
event, an export is shell state (a `VAR=... cmd` prefix, `env VAR=...` and `env -u VAR` change only that command's
environment). Values are expanded as the lines run: a variable never assigned stays a name of its own (`${T}`; two different
unset names are taken for two different folders), `~` and `$HOME` are `${HOME}`, a relative path is under the start folder.
A `cd` moves the working folder relative paths are resolved in (a program resolves an exported relative value in its own
working folder, when it runs). Unchecked [L2] notes, never a pass: a relative path after a `cd` whose folder is not resolved
(it has a `..`, or it was removed), a path with `..`, a variable assigned after it was used
unset, a `mv` into a removed folder, an export compared against a literal home path, a plain assignment (no `export`, no
`unset` in the block) of an environment-style name (`XDG_CONFIG_HOME=...`: the terminal may export it already) whose folder is
removed, an `ln` in a block that removes a folder (paths are compared as written; links are not followed). Every exported
value is taken for a path (a relative one is resolved when the program runs, so after a `cd` it is a note); the path notes
appear only once the block has removed something. `echo`, `printf`, `true`, `false`, `:`, `test`, `pwd`,
`umask` and `type` start no program and get no run check. Programs other than the removal shapes
(a full path such as `/bin/rm` counts as its base name) are taken to remove no recipe folder and to make none (a `git clone` into a removed folder repairs nothing here: write
`mkdir -p` or reorder the lines).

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
MKTEMP_RE = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*)=("?)\$\(\s*mktemp\s+-d((?:\s+[A-Za-z0-9_.,+/%-]+)*)\s*\)\2(\s+#.*)?$')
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
SHELLS = {"sh", "bash", "zsh", "dash", "ksh", "fish"}
WRAPPERS = {"env", "nice", "nohup", "timeout", "setsid", "command", "time"}
REMOVERS = {"rm", "rmdir", "unlink", "mv"}
# builtins that start no program and read no exported folder: no [L2] run check
NO_ENV_BUILTINS = {"echo", "printf", "true", "false", ":", "test", "pwd", "umask", "type"}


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
            if v is None:
                self.symbolic.add(name)
                v = "${" + name + "}"
            if not quoted and not assign and (re.search(r"[\s*?\[]", v) or
                                              re.search(r"\$\{(?!HOME\}|mktemp#)", v)):
                raise NotRecipe(f"`${name}` unquoted, and its value is unknown or may split: quote it")
            out.append(v)
        return "".join(out)

    def assign(self, name, value, line_no, notes, export=None):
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
        self.ln_lines = []

    # --- a program run
    def run(self, ln, words, overrides, cleared, unset, text):
        """the [L2] check for a program that runs at line LN with the shell's exports changed by OVERRIDES (name -> value),
        CLEARED (`env -i`) and UNSET (`env -u`)."""
        sh = self.sh
        env = {}
        if not cleared:
            env = {k: v for k, (v, e) in sh.vars.items() if e and v is not None}
        for k in unset:
            env.pop(k, None)
        env.update(overrides)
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
        # a plain assignment to an environment-style name the block never exported or unset: the terminal may
        # export it already
        for k, (v, e) in sorted(sh.vars.items()):
            if e or v is None or k in sh.touched or k in env or not re.fullmatch(r"[A-Z][A-Z0-9_]+", k) or cleared:
                continue
            p = sh.path(v, ln, [], f"`{k}`") if v else None
            hit = p and sh.removed_at(p)
            if hit and (k, hit[1]) not in self.path_notes:
                self.path_notes.add((k, hit[1]))
                self.notes.append(("L2", ln, f"`{k}` is assigned but never exported or unset in the block; if the terminal "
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
            a, b = segs[0] == "${HOME}", ev[0] == "${HOME}"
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
        segs, cur = [], []
        for t in toks:
            if t == ("op", "|"):
                segs.append(cur)
                cur = []
            else:
                cur.append(t)
        segs.append(cur)
        if len(segs) > 1 and any(not g for g in segs):
            raise NotRecipe("an empty pipeline part")
        if len(segs) == 1:
            words = [t[1] for t in segs[0] if t[0] == "word"]
            if segs[0] and all(t[0] == "word" for t in segs[0]) and all(self.assignment(w) for w in words):
                for w in words:
                    name, val = self.assignment(w)
                    self.sh.assign(name, self.sh.expand(val, ln, self.notes, assign=True), ln, self.notes)
                return
        for g in segs:
            self.command(ln, self.strip_redirections(ln, g), s)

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
            self.sh.vars.setdefault(t, [None, False])[1] = True
            self.sh.touched.add(t)

    def do_unset(self, ln, words):
        names = [lit(w) for w in words]
        if names and names[0] == "-v":
            names = names[1:]
        if not names or any(t is None or not NAME_RE.fullmatch(t) for t in names):
            raise NotRecipe("`unset` other than `unset [-v] NAME ...`")
        for t in names:
            self.sh.vars.pop(t, None)
            self.sh.touched.add(t)

    def do_cd(self, ln, words):
        if len(words) != 1 or lit(words[0]) == "-":
            raise NotRecipe("`cd` other than `cd DIR`")
        sh = self.sh
        val = sh.expand(words[0], ln, self.notes)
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
        """a program run, with its prefix assignments and wrappers, then its effect on disk."""
        overrides, unset, cleared = {}, [], False
        while words and self.assignment(words[0]):
            name, val = self.assignment(words[0])
            overrides[name] = self.sh.expand(val, ln, self.notes, assign=True)
            words = words[1:]
        while True:
            if not words:
                raise NotRecipe("a prefix assignment or wrapper with no program")
            prog = lit(words[0])
            if prog is None:
                if words[0] and words[0][0][0] == "var" and len(words[0]) == 1:
                    raise NotRecipe(f"a program from a variable (`{word_text(words[0])}`)")
                prog = self.sh.expand(words[0], ln, self.notes)
            if prog not in WRAPPERS:
                break
            words, o, u, c = self.unwrap(ln, prog, words[1:])
            overrides.update(o)
            unset += u
            cleared |= c
        if prog == "":
            raise NotRecipe("an empty program word")
        path_prog = prog
        prog = prog.rsplit("/", 1)[-1] if "/" in prog and not prog.endswith("/") else prog   # `/bin/rm` is `rm`
        args = [lit(w) for w in words[1:]]
        if prog in NOT_MODELLED or prog in ("export", "unset", "cd") or ASSIGN_RE.match(prog or ""):
            raise NotRecipe(NOT_MODELLED.get(prog, f"`{prog}` after a prefix assignment or wrapper"))
        if HEX_RE.match(path_prog) or path_prog.startswith("${") and "/" not in path_prog:
            raise NotRecipe(f"`{path_prog}` is a value, not a command")
        if prog in SHELLS and "-c" in args:
            raise NotRecipe(f"`{prog} -c` runs built text")
        if prog == "find" and any(a in ("-delete", "-exec", "-execdir", "-ok", "-okdir") for a in args):
            raise NotRecipe("`find` with `-delete` or `-exec`")
        if prog == "rsync" and any(a and (a.startswith("--delete") or a == "--remove-source-files") for a in args):
            raise NotRecipe("`rsync` that deletes files")
        if prog == "shred" and any(a in ("-u", "--remove") or (a or "").startswith("--remove=") for a in args):
            raise NotRecipe("`shred -u`")
        if prog == "printf" and args[:1] == ["-v"]:
            raise NotRecipe("`printf -v` assigns a variable")
        if prog == "git" and "clean" in args:
            raise NotRecipe("`git clean` deletes files")
        self.commands += 1
        if prog == "ln":
            self.ln_lines.append(ln)
        if not self.folder_shape(prog, args) and prog not in NO_ENV_BUILTINS:
            self.run(ln, words, overrides, cleared, unset, text)
        self.effect(ln, prog, words[1:])

    @staticmethod
    def folder_shape(prog, args):
        """the folder shapes act on the paths of their own line, not on exported settings folders: no [L2] run check."""
        return prog in REMOVERS or prog == "mkdir" or (prog == "git" and "worktree" in args
                                                       and "remove" in args[args.index("worktree"):])

    def unwrap(self, ln, prog, rest):
        """-> (inner words, overrides, unset names, cleared) for a wrapper."""
        o, u, c = {}, [], False
        a = lambda k: lit(rest[k]) if k < len(rest) else None
        k = 0
        if prog == "env":
            while k < len(rest):
                t = a(k)
                if t in ("-i", "--ignore-environment", "-"):
                    c = True
                    k += 1
                elif t == "-u" and a(k + 1) and NAME_RE.fullmatch(a(k + 1)):
                    u.append(a(k + 1))
                    k += 2
                elif t and t.startswith("--unset=") and NAME_RE.fullmatch(t[8:]):
                    u.append(t[8:])
                    k += 1
                elif t and t.startswith("-"):
                    raise NotRecipe(f"`env {t}`")
                else:
                    break
            while k < len(rest) and self.assignment(rest[k]):
                name, val = self.assignment(rest[k])
                o[name] = self.sh.expand(val, ln, self.notes, assign=True)
                u = [x for x in u if x != name]
                k += 1
            if k >= len(rest):
                raise NotRecipe("`env` with no program")
        elif prog == "nice":
            t = a(0)
            if t == "-n":
                k = 2
            elif t and (re.fullmatch(r"-\d+", t) or t.startswith("--adjustment=")):
                k = 1
            elif t and t.startswith("-"):
                raise NotRecipe(f"`nice {t}`")
        elif prog == "timeout":
            while k < len(rest) and (a(k) or "").startswith("-"):
                t = a(k)
                if t in ("-k", "-s"):
                    k += 2
                elif t in ("--preserve-status", "--foreground", "-v", "--verbose") or t.startswith(("--kill-after=",
                                                                                                      "--signal=")):
                    k += 1
                else:
                    raise NotRecipe(f"`timeout {t}`")
            if not (a(k) and re.fullmatch(r"\d+(?:\.\d+)?[smhd]?", a(k))):
                raise NotRecipe("`timeout` without a duration")
            k += 1
        elif prog == "setsid":
            while a(k) in ("-w", "-f", "--wait", "--fork"):
                k += 1
        elif prog == "command":
            if (a(0) or "").startswith("-"):
                raise NotRecipe(f"`command {a(0)}`")
        elif prog == "time":
            if a(0) == "-p":
                k = 1
        inner = rest[k:]
        if not inner:
            raise NotRecipe(f"`{prog}` with no program")
        return inner, o, u, c

    def effect(self, ln, prog, words):
        """the disk effect of a removal shape or `mkdir -p`."""
        sh, args = self.sh, [lit(w) for w in words]
        if prog == "git":
            if "worktree" in args and "remove" in args[args.index("worktree"):]:
                k, cdir = 0, None
                while k < len(args) and args[k] in ("-C",):
                    cdir = words[k + 1]
                    k += 2
                if args[k:k + 2] != ["worktree", "remove"]:
                    raise NotRecipe("`git ... worktree remove` other than `git [-C DIR] worktree remove [-f] PATH`")
                k += 2
                while k < len(args) and args[k] in ("-f", "--force"):
                    k += 1
                if k != len(args) - 1:
                    raise NotRecipe("`git worktree remove` with other than one path")
                val = sh.expand(words[k], ln, self.notes)
                if cdir is not None and not (val.startswith("/") or val.startswith("${")):
                    self.notes.append(("L2", ln, f"`git -C ... worktree remove {val}`: a relative path under `-C` is not "
                                       "resolved; unchecked, not a pass"))
                    return
                self.remove(ln, val)
            return
        if prog == "mkdir":
            opts = [x for x in args if x and x.startswith("-")]
            if "-p" in opts or "--parents" in opts:
                for w, x in zip(words, args):
                    if x and x.startswith("-"):
                        continue
                    p = sh.path(sh.expand(w, ln, self.notes), ln, self.notes, "`mkdir -p` path")
                    if p is not None:
                        sh.events.append(("mk", p, ln))
            return
        if prog not in REMOVERS:
            return
        allowed = {"rm": r"-[rRfvdI]+|--recursive|--force|--verbose|--dir", "rmdir": r"-v|--verbose",
                   "unlink": r"(?!)", "mv": r"-[fnv]+|--force|--no-clobber|--verbose"}[prog]
        ops, opts_done = [], False
        for w, x in zip(words, args):
            if not opts_done and x == "--":
                opts_done = True
            elif not opts_done and x and x.startswith("-") and len(x) > 1:
                if not re.fullmatch(allowed, x):
                    raise NotRecipe(f"`{prog} {x}`")
            else:
                ops.append(w)
        if not ops or (prog == "unlink" and len(ops) != 1) or (prog == "mv" and len(ops) < 2):
            raise NotRecipe(f"`{prog}` with the wrong number of paths")
        if prog == "mv":
            dest, ops = ops[-1], ops[:-1]
            d = sh.path(sh.expand(dest, ln, self.notes), ln, self.notes, "`mv` destination")
            if d is not None and any(k == "rm" and (d[:len(ev)] == ev or ev[:len(d)] == d) for k, ev, _ in sh.events):
                self.notes.append(("L2", ln, f"`mv` into `{sh.show(d)}`, in or over a removed folder: what it makes again "
                                   "is not modelled; unchecked, not a pass"))
        for w in ops:
            self.remove(ln, sh.expand(w, ln, self.notes))

    def remove(self, ln, value):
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
        if self.ln_lines and any(k == "rm" for k, _, _ in self.sh.events):
            self.notes.append(("L2", self.ln_lines[0], "an `ln` makes a path alias, and the block removes a folder: the lint "
                               "compares paths as written and does not follow links; unchecked, not a pass"))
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
