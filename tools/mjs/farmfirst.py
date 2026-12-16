#!/usr/bin/env python3
"""The farm-first check of a home MJS submit (m7-mjsfarmfirst1; user FARMFIRST-1211, 2026-12-11 20:5x).

"Before submitting any job to MJS we need to see what it would be possible to get it on the farm with any tweaks at all."
`tools/mjs/run.py` asks `classify(command)` before an explicit `--home-only` run: a command matching a row goes home
(`mjs-submit: home: <row>`); one matching none, while the published game inputs exist, is refused with the plain-route line
to use instead (`--home-only` dropped), unless the caller gives `--home-reason TEXT` (a home need this table misses).
docs/mjs.md, "Farm-first check". The table is the ONE place: add a row here, with its reason, never a special case in a caller.

m7-dualpath1 (user 2026-12-13): the disc and the tools are on the farm too, so needing them is no reason to stay home any
more: the plain --game-data route (run.py's default) may run such a job anywhere. Only rows with another reason are kept.
"""
import re
import shlex

import codesnap

# m7-dualpath1 (user 2026-12-13: "There is a copy of the disc on the farm so it shouldn't matter, just update the jobs to check
# both paths for the disc and tools"): the rows that kept a job home only because the disc image, its extract or the tools were
# home-only are DROPPED (make check, make extract, make hygiene, make pc-test, make pc-san-test, make mergetests-range, make
# pc-game, the disc path, the integration checks, the disc scripts and LOGO): the plain --game-data route
# runs them anywhere, the job finding its inputs on the home share or the farm's copy (docs/mjs.md, "Data paths"). Only rows
# with another reason stay. `make` targets that must stay home for a reason other than the data's place: none today.
HOME_TARGETS = ()

# Paths and scripts (regular expressions over the command text) with the reason each must stay home.
HOME_PATTERNS = (
    ('codesnap produce', r'\btools/mjs/codesnap\.py\s+(?:--rev(?:=|\s+)\S+\s+)?produce(?:-split)?(?=\s|$)',
     'gap: publishes to /mjs/runs, read-only on farm hosts'),
)

# These helpers can request a home fallback, but also submit farm-capable workers.
FALLBACK_PATTERNS = (
    ('caller-routed worker', r'\btools/(?:permute_farm\.py\s+--mjs-worker|pc/functest_mjs\.py\s+--build|'
     r'pc/pc_farm_build\.py\s+--mjs-worker)\b',
     'gap: the helper picked the home route itself after its plain route failed (pc_farm_build: follow-up)'),
)

# The LOGO row is dropped too (m7-dualpath1): its pictures are game data, which a --game-data job may take to the private farm.
LOGO_ROW = ('LOGO', "disc: LOGO's data assembly and objects hold the title pictures (codesnap.needs_home)")

# Leading words of a simple command that only wrap the real one (skipped when the split hint judges each part).
WRAPPERS = {'bash', 'sh', 'env', 'nice', 'timeout', 'time', 'exec', 'command', 'stdbuf', 'ionice', 'xargs'}
# Simple commands that do no work of their own (set-up lines in a job script): never a part worth moving.
TRIVIAL = {'set', 'cd', 'echo', 'export', 'true', ':', 'test', '[', 'printf', 'trap', 'exit', 'rc=0', 'git', 'mkdir',
           'cat', 'tail', 'head', 'tee', 'if', 'then', 'else', 'fi', 'for', 'do', 'done', 'while', 'wait', 'local'}


def parts(text):
    """The simple commands of TEXT (a job argv joined, its `bash -c` script included), as word lists without the wrappers."""
    out = []
    # a parameter expansion (`${PIPESTATUS[0]}`, `${X:-y}`) is a value, not a command: drop it before the braces split
    text = re.sub(r'\$\{[^{}]*\}', '', text)
    for segment in re.split(r'&&|\|\||[;|\n()`{}]|\$\(', text):
        try:
            words = shlex.split(segment, comments=True)
        except ValueError:
            words = segment.replace('"', ' ').replace("'", ' ').split()
        # a quoted `bash -c 'a && b'` stays one segment for split(); its inner words are re-split by the caller's regex
        # first, so here only the leading wrappers go
        while words and (words[0] in WRAPPERS or words[0].startswith('-') or re.fullmatch(r'[A-Za-z_]\w*=.*', words[0])
                         or words[0].isdigit() or re.fullmatch(r'[0-9.]+[smhd]', words[0])):
            words = words[1:]
        if words:
            out.append(words)
    return out


def make_targets(words):
    """The targets of a `make` simple command WORDS (options and VAR=value dropped); [] for any other command."""
    if not words or words[0] not in ('make', 'gmake'):
        return []
    targets, skip = [], False
    for w in words[1:]:
        if skip:
            skip = False
            continue
        if w in ('-C', '-f', '-j', '-l', '-o', '-W', '--directory', '--file', '--jobs'):
            skip = w in ('-C', '-f', '-o', '-W', '--directory', '--file')
            continue
        if w.startswith('-') or '=' in w:
            continue
        targets.append(w)
    return targets or ['all']


def part_rows(words, patterns):
    """The HOME_NEEDED rows (name, reason) one simple command WORDS matches."""
    rows = []
    targets = make_targets(words)
    for name, names, reason in HOME_TARGETS:
        if any(t in names for t in targets):
            rows.append((name, reason))
    text = ' '.join(words)
    for name, pattern, reason in patterns:
        if re.search(pattern, text):
            rows.append((name, reason))
    return rows


def needs_logo(text, root=None):
    try:
        return codesnap.needs_home(text) if root is None else codesnap.needs_home(text, root=root)
    except OSError:
        return True  # cannot read src/logo: keep it home rather than guess


def classify(command, root=None, *, include_fallbacks=True):
    """(rows, movable) for COMMAND (an argv list or a string): ROWS the HOME_NEEDED rows it matches, in order, each once
    (name, reason); MOVABLE the simple commands that match no row and do real work (the split hint)."""
    text = command if isinstance(command, str) else ' '.join(command)
    patterns = HOME_PATTERNS + FALLBACK_PATTERNS if include_fallbacks else HOME_PATTERNS
    rows, movable = [], []
    for words in parts(text):
        found = part_rows(words, patterns)
        for row in found:
            if row not in rows:
                rows.append(row)
        if not found and words[0] not in TRIVIAL and not re.fullmatch(r'[A-Za-z_]\w*=.*', words[0]):
            movable.append(' '.join(words))
    # A pattern spanning a segment boundary still counts on the whole text.
    for name, pattern, reason in patterns:
        if re.search(pattern, text) and (name, reason) not in rows:
            rows.append((name, reason))
    return rows, movable


# The options a --code-portable submit accepts (tools/mjs/portable_code.py options(): -d, -c, -m, -t, -n, --key, --priority).
PORTABLE_FLAGS = {'-d', '--detach'}
PORTABLE_PAIRS = {'-c', '--cpus', '-m', '--mem', '-t', '--timeout', '-n', '--name', '--key', '--priority'}


def plain_line(rev, options, command, snapshot=False):
    """The run.py line of the plain route (m7-dualpath1): OPTIONS without --home-only (its abbreviations too), the rest kept."""
    kept = [v for v in options if v.partition('=')[0] not in ('--home-only', '--home-o', '--home')]
    extra = ['--servbot-snapshot'] if snapshot else []
    return shlex.join(['.venv/bin/python', 'tools/mjs/run.py', rev, *kept, *extra, '--', *command])


def code_portable_line(rev, options, command):
    """(the run.py line to use instead, the options it had to drop). OPTIONS without --home-only."""
    kept, dropped, i = [], [], 0
    while i < len(options):
        value = options[i]
        if value in PORTABLE_FLAGS:
            kept.append(value)
            i += 1
        elif value in PORTABLE_PAIRS and i + 1 < len(options):
            kept += [value, options[i + 1]]
            i += 2
        elif value.partition('=')[0] in ('--home-only', '--home-o', '--home'):
            i += 1
        else:
            dropped.append(value)
            i += 1
    line = shlex.join(['.venv/bin/python', 'tools/mjs/run.py', rev, '--code-portable', *kept, '--', *command])
    return line, dropped
