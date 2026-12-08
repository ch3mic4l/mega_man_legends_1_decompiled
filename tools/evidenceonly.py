#!/usr/bin/env python3
"""Evidence-only dispositions of a review (SESSLOG-Q2, user 2026-12-07 22:0x; docs/lane-rules.md [C34]).

A finding is evidence-only when every `file:line` it cites is a task report (`.team/...`, `*-report.md`) or
`docs/claims.md`, it is not class `code` and not P1. Such a finding never makes CHANGES; the check it asks for
must still be green. This tool lists the findings, submits the checks they name to MJS (idempotent: one --key
per check and revision) and records the results above the report's STATUS line. A red result opens a normal
fix round (exit 3); the orchestrator never reruns a check by hand.

  evidenceonly.py REVIEW                          list findings: EVIDENCE-ONLY or CHANGE, and the checks named
  evidenceonly.py REVIEW --source-files           print the non-document files the findings cite (fixround.sh)
  evidenceonly.py REVIEW --submit REV [--base B] [--record REPORT] [--dry-run]
                                                  submit (or find) the MJS checks and record them in REPORT

Exit: 0 listed / every check green; 1 a finding needs a change (with --submit); 2 usage error, or the review
is not complete (no VERDICT/REVIEW: DONE footer, a finding-shaped line in another format, bad numbering, an empty
finding, CHANGES REQUESTED with no finding): a parse failure never exits 0, so --source-files never reports "no
source file" for it and the fixround helpers keep the full brief;
3 a check is red: its command ran and exited non-zero (open a fix round); 4 a check still pending (rerun the same
command later); 5 a submission failed or MJS gave no state; 6 a job ended without a check result (lost, cancelled,
start failure, timeout, out of memory). 5 and 6 are an MJS GAP: report the MJS ID, never run the check in the pane;
7 an evidence-only finding's check is unresolved (it names a command this tool does not run, such as `make pc-test`,
none at all (P1/P2), or a revision that does not resolve): nothing is proven green, handle it by hand.
The check comes from the finding's heading; a heading that names none hands over to the body.
Precedence when several apply: 3, 7, 6, 5, 4, 1.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FINDING_RE = re.compile(r'^\s*(?:#+\s*)?(\d+)\.\s+\**\s*\[(P[0-9])\]\**\s*class=(\w+)\**\s*(.*)$')
END_RE = re.compile(r'^\s*(?:VERDICT:|REVIEW:\s*DONE)')
VERDICT_RE = re.compile(r'^VERDICT:\s*(APPROVE|CHANGES REQUESTED)\s*$')
CLASSES = ('docs', 'lint', 'rule', 'code', 'process')
# A line that starts like a finding (a severity tag first, in a list item or heading, bracketed or not).
SHAPE_RE = re.compile(r'^\s*(?:#+\s*)?(?:(?:[-*+]|\d+[.)])\s+)?[*_]*\s*\[?P[0-9]\]?[*_]*(?:[\s:.,—-]|class=|$)')
# A cited location: a path with a line number (`path:12`, `path:12-14`), in backticks or bare.
LOC_RE = re.compile(r'(?<![\w/.~-])((?:~|/)?[\w.~-]*(?:/[\w.~-]+)*\.[A-Za-z0-9]+|Makefile):(\d+)')
SHA_RE = re.compile(r'(?<![0-9a-f])([0-9a-f]{10,40})(?![0-9a-f])')
JOB_RE = re.compile(r'\b(\d{6}-\d{6}-[0-9a-f]{6})\b')
# A command or check a finding may name. Anything here that no CHECKS row matches is unsupported (fail closed).
CMD_RE = re.compile(r'\bmake\s+(?:[a-z]\w*-[\w-]*\w|check|hygiene|verify|progress|extract|redux|pc)(?![\w-])'
                    r'|\btools/[\w/.-]+\.py\b'
                    r'|\b(?:pc-test(?:-quick|-mjs)?|pc-san-test|pc-check|formlint|devicelint|extentlint|functests?'
                    r'|mergetests(?:-range)?|namepreflight|protectlint|commitgate|tablecheck|routelint|xdeclcheck'
                    r'|claimslint|branchclash|fakematch|nullslot|dataclash|reportlint)\b', re.I)
BEGIN, END = '<!-- evidenceonly:begin -->', '<!-- evidenceonly:end -->'
SUBMIT = subprocess.run  # the tools/mjs/run.py call; tests replace it

# Checks a finding may ask for: (name, keyword pattern, command template, -c, -m, -t, per-SHA).
CHECKS = [
    ('make check', r'\bH[68]\b|\bSR7|make check|per-commit|late submission|submitted after',
     'make check', 8, '12G', '1h', True),
    ('mergetests-range', r'mergetests|\bH7\b', 'make mergetests-range BASE={base}', 8, '12G', '2h', False),
    ('branchclash', r'branchclash', '.venv/bin/python tools/branchclash.py', 2, '4G', '30m', False),
    ('claimslint', r'claimslint|\bX1\b', '.venv/bin/python tools/claimslint.py', 1, '2G', '20m', False),
    ('make pc-check', r'pc-check', 'make pc-check', 8, '12G', '1h', False),
    ('make hygiene', r'hygiene', 'make hygiene', 2, '4G', '30m', False),
    ('make pc-san-test', r'pc-san-test', 'make pc-san-test', 8, '12G', '4h', False),
]


def is_evidence_path(path):
    path = path.replace('\\', '/')
    return '.team/' in path or path.endswith('-report.md') or path.endswith('docs/claims.md') or path == 'claims.md'


def parse(text):
    findings, cur = [], None
    for line in text.splitlines():
        m = FINDING_RE.match(line)
        if m:
            cur = {'n': int(m.group(1)), 'sev': m.group(2), 'cls': m.group(3).lower(),
                   'title': m.group(4).split('**')[0].strip(' *—-'), 'text': line}
            findings.append(cur)
        elif END_RE.match(line):
            cur = None
        elif cur is not None:
            cur['text'] += '\n' + line
    for f in findings:
        f['locs'] = sorted({m.group(1) for m in LOC_RE.finditer(f['text'])})
        f['evidence'] = (f['sev'] != 'P1' and f['cls'] != 'code' and bool(f['locs'])
                         and all(is_evidence_path(p) for p in f['locs']))
        # The heading names the check; a heading that names none hands over to the body (review slrules1 r1 #1).
        # A command this tool cannot run (`make pc-test`, a lint) is `unsupported`: the finding stays unresolved.
        f['checks'], f['unsupported'] = checks_named(f['title'])
        if not f['checks'] and not f['unsupported']:
            f['checks'], f['unsupported'] = checks_named(f['text'])
    return findings


def checks_named(text):
    """(supported CHECKS rows, unsupported command names) that TEXT asks for."""
    checks = [c for c in CHECKS if re.search(c[1], text, re.I)]
    unsupported = []
    for m in CMD_RE.finditer(text):
        token = re.sub(r'\s+', ' ', m.group(0))
        if re.search(r'reportlint', token, re.I):  # the lint that reports; its [H]/[X] codes name the check
            continue
        if not any(re.search(c[1], token, re.I) for c in CHECKS) and token not in unsupported:
            unsupported.append(token)
    return checks, unsupported


def validate(text, findings):
    """Errors that make the review unusable: no finished footer, finding-shaped lines the parser missed, bad
    numbering, empty findings, or CHANGES REQUESTED with no finding. [] = a complete review (zero findings is valid)."""
    errors = []
    rows = [line.strip() for line in text.splitlines() if line.strip()]
    if not rows:
        return ['empty review']
    if len(rows) < 2 or rows[-1] != 'REVIEW: DONE' or not VERDICT_RE.match(rows[-2]):
        errors.append('no `VERDICT: APPROVE|CHANGES REQUESTED` + `REVIEW: DONE` footer at the end (truncated or unfinished)')
    for i, line in enumerate(text.splitlines(), 1):
        if SHAPE_RE.match(line) and not FINDING_RE.match(line):
            errors.append(f'line {i}: finding-shaped line not in the `N. **[Pn] class=X ...**` format: {line.strip()[:80]}')
    for k, f in enumerate(findings, 1):
        if f['n'] != k:
            errors.append(f"finding {f['n']}: numbered out of order (expected {k})")
            break
    for f in findings:
        if f['cls'] not in CLASSES:
            errors.append(f"finding {f['n']}: unknown class `{f['cls']}` (one of {', '.join(CLASSES)})")
        body = FINDING_RE.sub(lambda m: m.group(4), f['text'], count=1)
        if not re.sub(r'[\s*_`.:—-]+', '', body):
            errors.append(f"finding {f['n']}: empty")
    verdict = VERDICT_RE.match(rows[-2]) if len(rows) >= 2 else None
    if verdict and verdict.group(1) == 'CHANGES REQUESTED' and not findings:
        errors.append('CHANGES REQUESTED with no parsed finding')
    return errors


def resolve(rev):
    try:
        return subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', '--verify', '-q', rev + '^{commit}'],
                                       text=True, stderr=subprocess.DEVNULL).strip()
    except subprocess.CalledProcessError:
        return None


def plan(finding, rev, base):
    """The (check name, sha, command, cpus, mem, time) jobs one evidence-only finding needs.

    sha None = not submittable: command 'needs --base', or 'unknown revision X' (a SHA the finding names that
    does not resolve: the check cannot be placed, so the finding stays unresolved)."""
    jobs = []
    for name, _, cmd, cpus, mem, tlim, per_sha in finding['checks']:
        if '{base}' in cmd and not base:
            jobs.append((name, None, 'needs --base', cpus, mem, tlim))
            continue
        shas = []
        if per_sha:
            named = list(dict.fromkeys(SHA_RE.findall(finding['text'])))
            shas = [resolve(s) for s in named]
            bad = [s for s, r in zip(named, shas) if not r]
            if bad:
                jobs.append((name, None, f'unknown revision {bad[0]}', cpus, mem, tlim))
                continue
        for sha in dict.fromkeys(shas or [rev]):
            jobs.append((name, sha, cmd.format(base=base), cpus, mem, tlim))
    return jobs


def mjs_status(job_id):
    """`mjs status ID --json` as a dict, or None when MJS cannot be read."""
    try:
        data = json.loads(subprocess.check_output(['mjs', 'status', job_id, '--json'], text=True,
                                                  stderr=subprocess.DEVNULL))
    except (OSError, subprocess.CalledProcessError, ValueError):
        return None
    return data if isinstance(data, dict) else None


EXIT_REASON_RE = re.compile(r'exit code (-?\d+)')


def classify(data):
    """A job's status JSON -> green, pending, red (the command ran and exited non-zero), gap or unknown.

    Only a `failed` job that started and whose reason is `exit code N` (N != 0) is red: its check ran and failed.
    `lost`, `cancelled`, a start failure (`start failed: ...`, `input missing: ...`, never started), a timeout or an
    out-of-memory kill end without a check result: an MJS GAP, never a fix round (review m7-slrules1 r1, finding 3).
    """
    if not isinstance(data, dict) or not data.get('state'):
        return 'unknown'
    state, code, reason = data['state'], data.get('exit'), str(data.get('reason') or '')
    if data.get('active') or state in ('queued', 'starting', 'running'):
        return 'pending'
    if state == 'done' and code == 0:
        return 'green'
    m = EXIT_REASON_RE.fullmatch(reason.strip())
    if (state == 'failed' and data.get('started') is not None and isinstance(code, int) and not isinstance(code, bool)
            and code != 0 and m and int(m.group(1)) == code and not data.get('cancel_requested')):
        return 'red'
    return 'gap'


def mjs_state(job_id):
    return classify(mjs_status(job_id))


def submit(job, stem, dry_run):
    name, sha, cmd, cpus, mem, tlim = job
    slug = re.sub(r'[^a-z0-9]+', '-', name.lower()).strip('-')
    key = f'mml-evonly-{stem}-{slug}-{sha[:10]}'
    argv = [sys.executable, str(ROOT / 'tools/mjs/run.py'), sha, '-d', '--home-only', '-c', str(cpus), '-m', mem,
            '-t', tlim, '-n', f'mml-evonly-{stem}-{slug}', '--key', key, '--', 'bash', '-ec', 'set -o pipefail; ' + cmd]
    if dry_run:
        return 'dry-run', ' '.join(argv[1:])
    result = SUBMIT(argv, cwd=ROOT, capture_output=True, text=True)
    ids = JOB_RE.findall(result.stdout + result.stderr)
    if result.returncode != 0 or not ids:
        return 'submit failed', (result.stderr or result.stdout).strip().splitlines()[-1:] or ['no output']
    return ids[-1], key


def record(report, lines):
    text = Path(report).read_text()
    block = '\n'.join([BEGIN, *lines, END])
    if BEGIN in text and END in text:
        head, rest = text.split(BEGIN, 1)
        text = head + block + rest.split(END, 1)[1]
    else:
        rows = text.rstrip('\n').split('\n')
        at = next((i for i in range(len(rows) - 1, -1, -1) if rows[i].startswith('STATUS:')), len(rows))
        rows[at:at] = [block, '']
        text = '\n'.join(rows) + '\n'
    Path(report).write_text(text)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('review')
    ap.add_argument('--source-files', action='store_true', help='print non-document files the findings cite')
    ap.add_argument('--submit', metavar='REV', help='submit the evidence-only checks at REV (the tip)')
    ap.add_argument('--base', help='BASE for range checks (mergetests-range)')
    ap.add_argument('--record', metavar='REPORT', help='write the dispositions above REPORT\'s STATUS line')
    ap.add_argument('--dry-run', action='store_true', help='print the submissions, submit nothing')
    args = ap.parse_args(argv)
    try:
        text = Path(args.review).read_text()
    except OSError as error:
        print(f'evidenceonly: {error}', file=sys.stderr)
        return 2
    findings = parse(text)
    errors = validate(text, findings)
    if errors:  # never an empty --source-files or a 0 exit for a review the parser could not read whole
        for error in errors:
            print(f'evidenceonly: {args.review}: {error}', file=sys.stderr)
        print('evidenceonly: review not parsed: handle it by hand', file=sys.stderr)
        return 2
    if args.source_files:
        for path in sorted({p for f in findings for p in f['locs'] if not p.endswith('.md')}):
            print(path)
        return 0
    if not args.submit:
        for f in findings:
            kind = 'EVIDENCE-ONLY' if f['evidence'] else 'CHANGE'
            checks = ', '.join([c[0] for c in f['checks']] + [f'{u} (unsupported)' for u in f['unsupported']]) \
                or 'none named'
            print(f"{f['n']}. [{f['sev']}] class={f['cls']} {kind}: {f['title'][:90]} (checks: {checks})")
        print(f"evidenceonly: {sum(f['evidence'] for f in findings)} evidence-only, "
              f"{sum(not f['evidence'] for f in findings)} need a change")
        return 0
    rev = resolve(args.submit)
    if not rev:
        print(f'evidenceonly: unknown revision {args.submit}', file=sys.stderr)
        return 2
    stem = re.sub(r'[^a-z0-9]+', '-', Path(args.review).name.lower().removesuffix('.md').removeprefix('m7-'))[:40]
    lines = [f'## Evidence-only dispositions (tools/evidenceonly.py, SESSLOG-Q2)',
             f'Review `{args.review}`, tip `{rev}`. A finding below asks for no tracked change but the report or '
             '`docs/claims.md`: it does not make CHANGES; its check must be green.']
    states, done = [], {}
    for f in findings:
        if not f['evidence']:
            lines.append(f"- finding {f['n']} [{f['sev']}] class={f['cls']}: needs a change (not evidence-only)")
            states.append('change')
            continue
        if f['unsupported']:
            lines.append(f"- finding {f['n']} [{f['sev']}] class={f['cls']}: names "
                         + ', '.join(f'`{u}`' for u in f['unsupported'])
                         + ': not a check this tool runs: UNRESOLVED, handle by hand (nothing proven green)')
            states.append('unresolved')
            continue
        jobs = plan(f, rev, args.base)
        if not jobs and f['sev'] == 'P3':
            lines.append(f"- finding {f['n']} [{f['sev']}] class={f['cls']}: recorded (P3, carried), no check named")
        elif not jobs:
            lines.append(f"- finding {f['n']} [{f['sev']}] class={f['cls']}: no check named in heading or body: "
                         'UNRESOLVED, handle by hand (nothing proven green)')
            states.append('unresolved')
        for job in jobs:
            if job[1] is None:
                lines.append(f"- finding {f['n']}: `{job[0]}` {job[2]}: not submitted"
                             + ('' if job[2] == 'needs --base' else ' (UNRESOLVED, handle by hand)'))
                states.append('pending' if job[2] == 'needs --base' else 'unresolved')
                continue
            if job[:3] not in done:  # one job per check and revision, however many findings name it
                done[job[:3]] = submit(job, stem, args.dry_run)
            job_id, detail = done[job[:3]]
            state = 'pending' if args.dry_run else (mjs_state(job_id) if JOB_RE.fullmatch(job_id) else 'submit-failed')
            states.append(state)
            shown = {'gap': 'MJS GAP: ended without a check result, see `mjs status` (lost, cancelled, start failure, '
                            'timeout or OOM); not a red check', 'unknown': 'MJS GAP: no state'}.get(state, state)
            lines.append(f"- finding {f['n']} [{f['sev']}] class={f['cls']}: `{job[2]}` at `{job[1][:10]}`: "
                         f"MJS ID {job_id} ({shown})" + (f'; {detail}' if args.dry_run else ''))
    print('\n'.join(lines))
    if args.record and not args.dry_run:
        record(args.record, lines)
    if 'red' in states:
        return 3
    if 'unresolved' in states:
        return 7
    if 'gap' in states:
        return 6
    if 'submit-failed' in states or 'unknown' in states:
        return 5
    if 'pending' in states:
        return 4
    return 1 if 'change' in states else 0


if __name__ == '__main__':
    sys.exit(main())
