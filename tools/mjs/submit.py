#!/usr/bin/env python3
"""Shared keyed submission of tools/mjs/run.py: a generous timeout and one same-key retry (docs/mjs.md, "Submit timeout").

run.py pushes the revision and every pinned submodule to /mjs/repos before it submits; on a busy evening that alone takes
minutes. MJS de-duplicates by --key (an identical submit with the same key returns the existing job or map group), so a
submission that times out is reissued ONCE with the identical arguments and key: either the first one reached MJS and the
retry reads its id back, or it did not and the retry submits it. A second timeout is an error naming the key.
"""
import os
import subprocess
import sys

# Merge, gate and tip tests unblock integration. Priority is outside MJS key identity.
PRIORITY = '50'
DEFAULT_TIMEOUT = 1200
TIMEOUT_ENV = 'MML_MJS_SUBMIT_TIMEOUT'


class SubmitTimeout(ValueError):
    """Both tries of a keyed submission timed out; the message names the key."""


def submit_timeout(environ=None):
    """Seconds one try may take: $MML_MJS_SUBMIT_TIMEOUT when set, else DEFAULT_TIMEOUT."""
    value = (os.environ if environ is None else environ).get(TIMEOUT_ENV, '').strip()
    if not value:
        return DEFAULT_TIMEOUT
    try:
        seconds = float(value)
    except ValueError:
        raise ValueError(f'{TIMEOUT_ENV} must be a positive number of seconds, not {value!r}') from None
    if not seconds > 0:
        raise ValueError(f'{TIMEOUT_ENV} must be a positive number of seconds, not {value!r}')
    return seconds


def submit(args, key, *, cwd=None, timeout=None):
    """Run the run.py submission ARGS (which must carry --key KEY) and return its CompletedProcess (stdout and stderr merged,
    text). On a timeout, retry once with the identical ARGS; a second timeout raises SubmitTimeout naming KEY."""
    args = list(args)
    if '--key' not in args or args.index('--key') + 1 == len(args) or args[args.index('--key') + 1] != key:
        raise ValueError('a retried MJS submission needs its own --key ' + str(key))
    limit = submit_timeout() if timeout is None else timeout
    for attempt in (1, 2):
        try:
            return subprocess.run(args, cwd=cwd, stdin=subprocess.DEVNULL, text=True,
                                  stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=limit)
        except subprocess.TimeoutExpired:
            if attempt == 2:
                raise SubmitTimeout(f'MJS submission timed out twice ({limit:g} s each, {TIMEOUT_ENV}); '
                                    f'retain key {key}') from None
            print(f'mjs-submit: no reply after {limit:g} s; retrying once with the same key {key}',
                  file=sys.stderr, flush=True)
    raise AssertionError('unreachable')
