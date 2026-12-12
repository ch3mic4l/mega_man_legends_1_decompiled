#!/usr/bin/env python3
"""The farm-first check of a home MJS submit (m7-mjsfarmfirst1; user FARMFIRST-1211, 2026-12-11 20:5x).

"Before submitting any job to MJS we need to see what it would be possible to get it on the farm with any tweaks at all."
`tools/mjs/run.py` asks `classify(command)` before a nonportable (home) run: a command matching a HOME_NEEDED row goes home
(`mjs-submit: home: <row>`); one matching none, at a revision with a code-only snapshot, is refused with the `--code-portable`
line to use instead, unless the caller gives `--home-reason TEXT` (a disc need this table misses). docs/mjs.md, "Farm-first
check". The table is the ONE place: add a row here, with its reason, never a special case in a caller.

FARM DATA RULE (user 2026-12-02 15:3x): only the disc image, its audio and graphics (and what reads them) must stay home. Each
row says which step reads them, or which route gap keeps the command home for now (a `gap` row is a follow-up, not a disc need).
"""
import re
import shlex

import codesnap

# `make` targets that read the disc image, its audio or graphics (Makefile recipes; docs/mjs.md "Gate routing" tables).
HOME_TARGETS = (
    ('make check', ('check', 'disc', 'smoke'),
     'disc: the archive byte-compare, LOGO SLUS_006.03 and tools/disc/verify.py read the disc build'),
    ('make extract', ('extract', 'verify'), 'disc: reads the CHD / disks/us (tools/disc/verify.py, dumpsxiso)'),
    ('make hygiene', ('hygiene',), "disc: tools/pc/untested_functional.py --check reads LOGO's build/us/logo.ld"),
    ('make pc-test', ('pc-test', 'pc-test-quick', 'pc-test-farm', 'pc-test-quick-farm'),
     'disc (as a whole): PC_RUNTIME_TESTS and pc_cardtest run in the suite; the suite is not split yet (docs/mjs.md table)'),
    ('make pc-san-test', ('pc-san-test', 'pc-san-test-farm'),
     "disc: san_test.py's wrappers and game runs (sanparts.py disc) read extract/ and the CHD"),
    ('make mergetests-range', ('mergetests-range',), 'disc: runs any selected pytest file, local (disc) ones included'),
    ('make pc-game', ('pc-game', 'pc-ramhash', 'pc-frame', 'pc-cd', 'pc-xa', 'pc-data', 'pc-gtelib', 'pc-libsnd',
                      'pc-sndcensus', 'pc-card-image', 'release-check', 'dist-linux', 'dist-windows'),
     'disc: runs the game or reads extracted files / the disc image (Makefile comments of these targets)'),
)

# Paths and scripts (regular expressions over the command text) with the reason each must stay home.
HOME_PATTERNS = (
    ('disc path', r'(?<![\w.-])(?:\./)?(?:disks|extract|assets)/|\.chd\b|/mjs/data/mml/disks',
     'disc: names disks/, extract/, assets/ or the CHD'),
    ('codesnap produce', r'\btools/mjs/codesnap\.py\s+produce', 'disc: a snapshot is produced from a full home build'),
    ('integration checks', r'\btools/orch/(?:mjs_checks\.sh|mergetests\.py)\b',
     'disc: integration merge/gate checks (make check, mergetests)'),
    ('disc scripts', r'\btools/(?:disc/|extract_ovl\.py|smoke\.py|ci_local\.sh|mjs/sanparts\.py\s+disc|pc/(?:san_test|game_run|ramhash_run|frame_run|'
     r'release_check|cd_check|xa_check|data_check|untested_functional)\.py)',
     'disc: the script reads the disc image, extract/ or LOGO link metadata'),
    ('caller-routed worker', r'\btools/(?:permute_farm\.py\s+--mjs-worker|pc/functest_mjs\.py\s+--build|'
     r'pc/pc_farm_build\.py\s+--mjs-worker)\b',
     'gap: the helper picked the home route itself (LOGO unit, sanitizer build or no snapshot; pc_farm_build: follow-up)'),
)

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


def part_rows(words):
    """The HOME_NEEDED rows (name, reason) one simple command WORDS matches."""
    rows = []
    targets = make_targets(words)
    for name, names, reason in HOME_TARGETS:
        if any(t in names for t in targets):
            rows.append((name, reason))
    text = ' '.join(words)
    for name, pattern, reason in HOME_PATTERNS:
        if re.search(pattern, text):
            rows.append((name, reason))
    return rows


def needs_logo(text, root=None):
    try:
        return codesnap.needs_home(text) if root is None else codesnap.needs_home(text, root=root)
    except OSError:
        return True  # cannot read src/logo: keep it home rather than guess


def classify(command, root=None):
    """(rows, movable) for COMMAND (an argv list or a string): ROWS the HOME_NEEDED rows it matches, in order, each once
    (name, reason); MOVABLE the simple commands that match no row and do real work (the split hint)."""
    text = command if isinstance(command, str) else ' '.join(command)
    rows, movable = [], []
    for words in parts(text):
        found = part_rows(words)
        for row in found:
            if row not in rows:
                rows.append(row)
        if not found and words[0] not in TRIVIAL and not re.fullmatch(r'[A-Za-z_]\w*=.*', words[0]):
            movable.append(' '.join(words))
    # a pattern spanning a segment boundary (e.g. a path in a quoted script) still counts on the whole text; LOGO is judged
    # once on the whole text (codesnap.needs_home reads every src/logo file)
    for name, pattern, reason in HOME_PATTERNS:
        if re.search(pattern, text) and (name, reason) not in rows:
            rows.append((name, reason))
    if needs_logo(text, root):
        rows.append(LOGO_ROW)
    return rows, movable


# The options a --code-portable submit accepts (tools/mjs/portable_code.py options(): -d, -c, -m, -t, -n, --key, --priority).
PORTABLE_FLAGS = {'-d', '--detach'}
PORTABLE_PAIRS = {'-c', '--cpus', '-m', '--mem', '-t', '--timeout', '-n', '--name', '--key', '--priority'}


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
