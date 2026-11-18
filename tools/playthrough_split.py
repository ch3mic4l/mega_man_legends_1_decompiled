#!/usr/bin/env python3
"""Split docs/pc-playthrough.md's route notes into one file per story part (user 2026-11-13: the file had grown to 615 KB).

The hub (docs/pc-playthrough.md) keeps everything before "## Segments": the milestone table, the problems list, how to
reproduce and the story order, so the release manifest's "docs/pc-playthrough.md, Milestones row N" evidence still points
at the right place. The segment sections move to docs/playthrough/<part>.md, in story order.

  split                    split the monolithic docs/pc-playthrough.md in place (once)
  merge BASE THEIRS        (after `git checkout --ours docs/pc-playthrough.md` in a conflicted merge) three-way merge the hub
                           into the working tree. Route segment sections only when THEIRS is monolithic.
                           Exit 10 on conflicts and 2 on handled errors.
  --check FILE             print where each segment heading of FILE would go, change nothing

Each section goes to the part of the first rule its heading starts with; a heading no rule names (a new section) goes where
the section before it went, so a lane's new section lands next to its predecessor.
"""
import argparse
import os
import subprocess
import sys
import tempfile

HUB = 'docs/pc-playthrough.md'
PART_DIR = 'docs/playthrough'
MARKER = '<!-- playthrough-split: segment sections live in docs/playthrough/ (tools/playthrough_split.py) -->'
MERGE_CONFLICT = 10  # tools/orch/mergetip.sh preserves the partial merge for this exit.

PARTS = [
    ('1-forest-cardon.md', 'Chapters 2-4: the Forest and the Cardon ruins'),
    ('2-lake.md', 'Chapters 4-7: Lake Jyun, the takeoff and the air-battle joins'),
    ('3-clozer.md', 'Chapters 6-8: the Clozer woods and sub-gate, the air battle and chapter 8'),
    ('4-maingate-ending.md', 'Chapters 8-11: the city, the Main Gate, the sub-cities and the ending'),
]
RULES = [
    ('### Main Gate, stage 26', '4-maingate-ending.md'),
    ('### Lake Jyun', '2-lake.md'),
    ('#### Chapter 7 by inputs to the Clozer sub-gate', '3-clozer.md'),
    ("#### Other lanes' release gates", '2-lake.md'),
    ('### Clozer Woods start', '3-clozer.md'),
    ('## Forest chapter 2', '1-forest-cardon.md'),
    ('### P-S48', '2-lake.md'),
    ('## P-S51', '3-clozer.md'),
    ('## P-S54', '4-maingate-ending.md'),
]


def is_heading(line):
    return line.startswith(('## ', '### ', '#### ')) and line.rstrip('\n') != '## Segments'


def split_text(text):
    """Return (hub_text, {part: text}) for a monolithic file."""
    lines = text.splitlines(keepends=True)
    if any(MARKER in ln for ln in lines):
        raise ValueError('this version is already split')
    seg = next((i for i, ln in enumerate(lines) if ln.rstrip('\n') == '## Segments'), None)
    if seg is None:
        raise ValueError('no "## Segments" heading')
    first = next((i for i in range(seg + 1, len(lines)) if is_heading(lines[i])), None)
    if first is None:
        raise ValueError('no segment sections after "## Segments"')
    intro = lines[seg + 1:first]
    # a fenced block holds "# ..." comment lines, never headings of ours; track fences so a "## " inside one is not a cut
    body = {name: [] for name, _ in PARTS}
    cur, fence = None, False
    for ln in lines[first:]:
        if ln.startswith('```'):
            fence = not fence
        if not fence and is_heading(ln):
            for prefix, part in RULES:
                if ln.startswith(prefix):
                    cur = part
                    break
        if cur is None:
            raise ValueError('first segment heading matches no rule: ' + ln.strip())
        body[cur].append(ln)
    index = ['## Segments\n', '\n', MARKER + '\n'] + intro
    if index[-1].strip():
        index.append('\n')
    index.append('The segment notes, one file per story part (a new section goes at the end of its part). An evidence line\n'
                 'elsewhere that cites "docs/pc-playthrough.md, <segment section>" means that section in these files:\n\n')
    for name, title in PARTS:
        index.append('- [%s](playthrough/%s): %s\n' % (title.split(':')[0], name, title.split(': ', 1)[1]))
    hub = ''.join(lines[:seg] + index)
    parts = {}
    for name, title in PARTS:
        chunk = ''.join(body[name]).rstrip('\n') + '\n'
        parts[name] = ('# Playthrough notes: %s\n\n' % title +
                       'Part of the route notes split out of `docs/pc-playthrough.md` (milestone table, problems list, how to\n'
                       'reproduce, story order) on 2026-11-13. Sections keep their original order and text.\n\n' + chunk)
    return hub, parts


def write_all(root, hub, parts):
    with open(os.path.join(root, HUB), 'w') as f:
        f.write(hub)
    os.makedirs(os.path.join(root, PART_DIR), exist_ok=True)
    for name, text in parts.items():
        with open(os.path.join(root, PART_DIR, name), 'w') as f:
            f.write(text)


def git_show(rev, path):
    return subprocess.run(['git', 'show', '%s:%s' % (rev, path)], check=True, capture_output=True, text=True).stdout


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('mode', choices=['split', 'merge', 'check'])
    ap.add_argument('args', nargs='*')
    a = ap.parse_args()
    root = subprocess.run(['git', 'rev-parse', '--show-toplevel'], check=True, capture_output=True, text=True).stdout.strip()
    if a.mode == 'check':
        src = a.args[0] if a.args else os.path.join(root, HUB)
        hub, parts = split_text(open(src).read())
        for name, text in parts.items():
            heads = [ln for ln in text.splitlines()[1:] if ln.startswith(('## ', '### '))]
            print('%s: %d lines, %d bytes, %d sections' % (name, text.count('\n'), len(text.encode()), len(heads)))
        print('hub: %d lines, %d bytes' % (hub.count('\n'), len(hub.encode())))
        return 0
    if a.mode == 'split':
        hub, parts = split_text(open(os.path.join(root, HUB)).read())
        write_all(root, hub, parts)
        print('playthrough_split: wrote %s and %d parts under %s' % (HUB, len(parts), PART_DIR))
        return 0
    if len(a.args) != 2:
        ap.error('merge takes BASE THEIRS')
    base, theirs = a.args
    btext, ttext = git_show(base, HUB), git_show(theirs, HUB)
    if MARKER in ttext:
        # Git already merges the tracked segment files. Keep the entire split hub as a single merge input.
        bhub = btext if MARKER in btext else split_text(btext)[0]
        files = [(HUB, bhub, ttext)]
    else:
        bhub, bparts = split_text(btext)
        thub, tparts = split_text(ttext)
        files = [(HUB, bhub, thub)]
        files.extend((os.path.join(PART_DIR, name), bparts[name], tparts[name]) for name in bparts)
    conflicted = False
    with tempfile.TemporaryDirectory() as tmp:
        for rel, btext, ttext in files:
            if btext == ttext:
                continue
            bf, tf = os.path.join(tmp, 'base'), os.path.join(tmp, 'theirs')
            open(bf, 'w').write(btext)
            open(tf, 'w').write(ttext)
            ours = os.path.join(root, rel)
            if not os.path.exists(ours):
                open(ours, 'w').write(btext)
            rc = subprocess.run(['git', 'merge-file', '-L', 'ours', '-L', 'base', '-L', 'theirs', ours, bf, tf]).returncode
            if not 0 <= rc <= 127:
                raise ValueError('%s: git merge-file failed (exit %d)' % (rel, rc))
            print('%s: %s' % (rel, 'merged' if rc == 0 else '%d conflict(s)' % rc))
            conflicted |= rc != 0
    return MERGE_CONFLICT if conflicted else 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print('playthrough_split: %s' % exc, file=sys.stderr)
        sys.exit(2)
