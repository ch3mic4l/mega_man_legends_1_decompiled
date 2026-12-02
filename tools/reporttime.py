"""Offline audits of explicit keep-going retry boxes, using submitted Git history.

Commit intervals bound recorded row minutes; they are not a measure of human effort.
No queue interval is evidence that a permuter searched.
"""
import re

ROW = re.compile(r"\bF\d{3}\b")
BOX = re.compile(r"time\s+box\s+(?:about\s*)?\*?\*?\s*(\d+(?:\.\d+)?)\s*h", re.I)
NEVER = re.compile(r"cancelled while queued|cancell?ed[^.\n]*\bqueue|expired (?:in|while) queu|(?:queue[- ](?:wait|limit)|--queue-wait)[^.\n]*(?:exit(?:ed)?\s*2|without search|no (?:search|candidate))|(?:exit(?:ed)?\s*2)[^.\n]*(?:queue|without search)|never searched", re.I)
LEVER = re.compile(r"\b(?:exhausted (?:the )?(?:overlap-safe cop(?:y|ies)|aggregate-preserving address forms|timer address forms)|no (?:tested )?(?:overlap-safe copy|aggregate-preserving address form|symbolic timer alternative)[^.\n]*?(?:removed|reproduces?|closed|matched))\b", re.I)
JOB = re.compile(r"\b(?:j\d+|[0-9][a-z0-9]{7})\b")


def cells(line):
    return [x.strip() for x in line.strip().strip('|').split('|')]


def tables(text):
    header = []
    for n, line in enumerate(text.splitlines(), 1):
        if not line.startswith('|'):
            header = []
            continue
        cs = cells(line)
        if not ROW.search(line):
            if not all(re.fullmatch(r'[: -]+', c) for c in cs):
                header = cs
            continue
        yield n, header, cs, line


def minutes(header, cs, line, never_jobs=()):
    jobs = set(JOB.findall(line))
    queue_only = bool(jobs) and jobs <= set(never_jobs)
    skipped_wall = False
    for h, c in zip(header, cs):
        if re.search(r'\bmin(?:utes)?\b', h, re.I) and re.fullmatch(r'\d+(?:\.\d+)?', c):
            if queue_only and re.search(r'wall|queue', h, re.I):
                skipped_wall = True
                continue
            return float(c)
    if skipped_wall:
        return 0.0
    m = re.search(r'\b(\d+(?:\.\d+)?)\s*min\b', line, re.I)
    return float(m[1]) if m else None


def allowance(brief, ident, row):
    # A row-specific extra allowance takes precedence over the general 25-minute rule.
    paras = re.split(r'\n(?=\d+\.)', brief)
    for para in paras:
        if ident in para and re.match(r'\d+\.', para):
            m = re.search(r'(?:~|\+)(\d+)\s*min', para)
            if m:
                return float(m[1])
    # The cited briefs permit ~40 for a clearly closing row. Use a stated closing
    # row or a measured reduction of at least half, never an unchanged score.
    scores = re.search(r'(\d+)\s*(?:lines?\s*)?(?:->|→)\s*(\d+)', row)
    closing = re.search(r'clearly closing', row, re.I) or (scores and 0 < int(scores[2]) < int(scores[1]) / 2)
    if re.search(r'~40\s*min', brief) and closing:
        return 40.0
    general = re.search(r'(?:at most|up to|spend)[^.\n]{0,45}~(\d+)\s*min', brief, re.I)
    return float(general[1]) if general else 25.0


def check(report, brief, tree, base, tip, git):
    box = BOX.search(' '.join(brief.split()))
    if not box or not re.search(r'keep going', brief, re.I) or not base or not tip:
        return []
    report_rows = list(tables(report))
    if not report_rows:
        return []
    commits = (git(tree, 'log', '--reverse', '--first-parent', '--format=%H %ct %s', f'{base}..{tip}') or '').splitlines()
    history = []
    for entry in commits:
        sha, stamp, subject = entry.split(' ', 2)
        history.append((sha, int(stamp), subject))
    if not history:
        return [('W1', 1, 'keep-going retry box has no readable commit interval: name the claim-to-record range')]
    # Scope the clock to claim commits, excluding Step 0 and inherited history.
    starts = [i for i, (_, _, s) in enumerate(history) if re.search(r'\bclaims?\b', s, re.I) and not re.search(r'releas', s, re.I)]
    if not starts:
        return [('W1', 1, 'keep-going retry box has no claim commit: retain a claim-to-record interval')]
    history = history[starts[0]:]
    start, end = history[0][1], history[-1][1]
    elapsed = (end - start) / 60
    early = elapsed < float(box[1]) * 60 - 30
    out = []
    # Read only hard logs named by this brief, at the submission, never a later fix.
    paths = set(re.findall(r'docs/hard/[\w.-]+\.md', brief))
    docs = [(p, git(tree, 'show', f'{tip}:{p}') or '') for p in sorted(paths) if 'variants' not in p]
    patches = []
    for sha, stamp, subject in history:
        patches.append((stamp, git(tree, 'show', '--format=', '--unified=0', sha, '--', 'docs/claims.md', *[p for p, _ in docs]) or ''))
    # Only jobs explicitly recorded as never searched can invalidate labelled wall time.
    outcomes = re.split(r'\n|(?<=[.!?])\s+|;\s*(?=(?:farm\s+)?(?:permuter\s+)?job\s+)', report, flags=re.I)
    never_jobs = {job for para in outcomes if NEVER.search(para) for job in JOB.findall(para)}
    seen = set()
    for line, hdr, cs, row in report_rows:
        for ident in ROW.findall(cs[0]):
            if ident in seen:
                continue
            seen.add(ident)
            # Report row plus the corresponding committed hard-log row; a later appendix is not evidence.
            related = [r for _, doc in docs for _, _, _, r in tables(doc) if ident in cells(r)[0] and not re.search(r'superseded', r, re.I)]
            related = related[-1:]
            detail = row + '\n' + '\n'.join(related)
            if not re.search(r'stopp?ed|FUNCTIONAL|no exact', detail, re.I) or re.search(r'\bMATCHING\b|unexamined|not reached|excluded', cs[-1], re.I):
                continue
            reported = minutes(hdr, cs, row, never_jobs)
            if reported is None:
                for _, doc in docs:
                    for _, h, c, r in tables(doc):
                        if ident in c[0] and not re.search(r'superseded', r, re.I):
                            reported = minutes(h, c, r, never_jobs)
                            if reported is not None:
                                break
                    if reported is not None:
                        break
            records = [stamp for stamp, patch in patches if any(x.startswith('+|') and ident in x and not re.search(r'superseded|\bLIVE\b', x, re.I) and re.search(r'FUNCTIONAL|stop|\bmin\b|→|->', x, re.I) for x in patch.splitlines())]
            # The earliest committed record bounds work on that row. If no record exists,
            # the final commit still supplies a conservative upper bound, not invented effort.
            record = records[0] if records else end
            claimed = start
            # Reclaims mentioning this ID restart that row's clock.
            for stamp, patch in patches:
                if stamp > record:
                    break
                if any(x.startswith('+|') and ident in x and re.search(r'\bLIVE\b', x) for x in patch.splitlines()):
                    claimed = stamp
            bound = max(0, (record - claimed) / 60)
            used = min(bound, reported) if reported is not None else bound
            required = allowance(brief, ident, row)
            if early and used < required - 1 and not LEVER.search(detail):
                out.append(('W1', line, f'{ident}: stopped at {used:.2f} min (claim-to-record bound {bound:.2f} min), allowance ~{required:g} min; task closed at {elapsed:.2f}/{float(box[1])*60:g} min: use the row allowance or name a specific exhausted lever in its own row (levers: tools/reporttime.py LEVER)'))
    # Outcomes and credit must refer to the same explicitly named jobs.
    # Split independent sentences and new-job clauses to avoid lending a
    # searched job's credit to a different cancelled job in the paragraph.
    paragraphs = re.split(r'\n\s*\n|(?<=[.!?])\s+|;\s*(?=(?:farm\s+)?(?:permuter\s+)?job\s+)', report, flags=re.I)
    for para in paragraphs:
        if not NEVER.search(para):
            continue
        ids = JOB.findall(para)
        credited = re.search(r'(?:search(?:es)? (?:is|are) complete|bounded search is complete|(?<!not )count(?:ed|s)? (?:as|toward)|(?:searched|searching) for \d|\d+(?:\.\d+)? (?:farm|search) min|(?:row|active) minutes?[^.\n]*include[^.\n]*queue)', para, re.I)
        negated = re.search(r'(?:not|never) count(?:ed|s)?|search(?:es)? (?:is|are) not complete|did not (?:complete|fulfill)', para, re.I)
        # A numeric farm/search-minute column credits its row even when the
        # outcome is stated in a separate paragraph. Wall/queue intervals are
        # permitted when honestly labelled: they do not purport to be search.
        credited_rows = []
        for _, hdr, cs, row in report_rows:
            if set(ids) & set(JOB.findall(row)):
                for h, c in zip(hdr, cs):
                    if re.search(r'(?:farm|search).*min', h, re.I) and not re.search(r'wall|queue', h, re.I) and re.fullmatch(r'\d+(?:\.\d+)?', c) and float(c) > 0:
                        credited_rows.append(row)
        if ids and (credited or credited_rows) and not negated:
            out.append(('W2', report[:report.find(para)].count('\n') + 1, f'permuter job(s) {", ".join(dict.fromkeys(ids))} never searched: queue-only outcomes cannot count as searches or row minutes'))
    return out
