"""The one default MJS priority of every MML submit (m7-mjsdefprio1; docs/mjs.md, "Priorities").

MJS's own default is 0, and the house hosts' other jobs run at 40: an MML job submitted without --priority waited behind them
(the orchestrator raised 28, 35 and 38 queued jobs from 0 to 40 by hand on 2026-12-12). Every MML submit path therefore adds
`--priority DEFAULT` when its caller gave none; a caller's own value, 0 included, always wins. Report-lint jobs are short and
gate a reviewer: REPORT_LINT. Tip tests and merges set 50 themselves (m7-tipprio1, tools/orch/mjs_job.py). MJS leaves the
priority out of its keyed-submit comparison (mega_job_scheduler mjs/db.py `_same`), so a keyed resubmit still reattaches
whatever priority either submit carried.
"""

DEFAULT = 40
REPORT_LINT = 60


def _names_priority(token):
    """TOKEN spells MJS's --priority as its argparse reads it: the exact name or a unique prefix (`--pr` is the shortest:
    `--p` also starts --post and --portable), with or without `=VALUE`."""
    name = token.partition('=')[0]
    return len(name) >= 4 and '--priority'.startswith(name)


def given(argv):
    """The caller set a priority: a --priority spelling among the scheduler options (before the first `--`)."""
    options = argv[:argv.index('--')] if '--' in argv else argv
    return any(_names_priority(v) for v in options)


def value(argv):
    """The priority the caller set (a string), or None. Handles `--priority N`, `--priority=N` and unique prefixes."""
    options = argv[:argv.index('--')] if '--' in argv else argv
    for i, token in enumerate(options):
        if _names_priority(token):
            if '=' in token:
                return token.partition('=')[2]
            if i + 1 < len(options):
                return options[i + 1]
    return None


def with_default(argv, default=DEFAULT):
    """ARGV (a whole `mjs run|map ...` command or a bare option list) with `--priority DEFAULT` added before its first `--`
    (at the end when it has none), unless the caller already set one."""
    argv = list(argv)
    if given(argv):
        return argv
    at = argv.index('--') if '--' in argv else len(argv)
    return argv[:at] + ['--priority', str(default)] + argv[at:]
