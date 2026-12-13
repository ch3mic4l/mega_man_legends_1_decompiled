"""MJS caller options and separate, cumulative queue and execution budgets."""
import argparse
import math
import os
import subprocess
import time

from submit import PRIORITY

TERMINAL = {'done', 'failed', 'cancelled', 'lost'}


class BudgetExceeded(ValueError):
    """The scheduler record proves a queue or runtime overrun."""


def caller_priority():
    return PRIORITY if os.getenv('MML_TIP_TEST') == '1' else os.getenv('MML_MJS_PRIORITY')


def priority_args(value):
    return [] if value is None else ['--priority', str(value)]


def queue_cap(value):
    seconds = float(value)
    if not math.isfinite(seconds) or seconds <= 0:
        raise argparse.ArgumentTypeError('queue wait cap must be finite and positive')
    return seconds


def options(parser, *, tip=False):
    if not tip:
        parser.add_argument('--priority', type=int, default=caller_priority())
    parser.add_argument('--queue-wait-cap', type=queue_cap,
                        default=os.getenv('MML_MJS_QUEUE_WAIT_CAP', '28800'),
                        help='cumulative seconds waiting for first starts (default 8 h)')


class Budget:
    """Count a map once, from its earliest start through its last finish.

    Use scheduler timestamps even when a short run finishes inside a wait.
    Build, batches and retries debit the same two balances.
    """
    def __init__(self, seconds, cap=None):
        self.run = seconds
        self.queue = cap if cap is not None else queue_cap(os.getenv('MML_MJS_QUEUE_WAIT_CAP', '28800'))

    def wait(self, job, fetch, *, group=False, initial=False):
        submitted = time.time()
        seconds = max(.001, min(30, self.queue, self.run))
        while True:
            if not initial:
                subprocess.run(['mjs', 'wait', job, '--timeout', str(seconds)],
                               timeout=seconds + 30, stdout=subprocess.DEVNULL, check=False)
            initial = False
            record = fetch(job)
            jobs = record['jobs'] if group else [record]
            finished = record['finished'] if group else record['state'] in TERMINAL
            now = time.time()
            start = min((j['started'] for j in jobs if j.get('started') is not None), default=None)
            origin = min(j.get('submitted', submitted) for j in jobs)
            end = max(j['ended'] if j.get('ended') is not None else now for j in jobs) if finished else now
            queued = max(0, (start if start is not None else end) - origin)
            if queued > self.queue or (start is None and not finished and queued >= self.queue):
                raise BudgetExceeded('queue wait cap exhausted: ' + job)
            if start is None and not finished and any(j['state'] not in ('queued', 'starting') for j in jobs):
                raise ValueError('MJS job has no start time: ' + job)
            elapsed = max(0, end - start) if start is not None else 0
            if elapsed > self.run or (not finished and elapsed >= self.run):
                raise BudgetExceeded('MJS run deadline exhausted: ' + job)
            if finished:
                self.queue -= queued
                self.run -= elapsed
                return record
            # Limit the next wait by the balance of the current phase.
            remaining = min(30, self.run, self.queue - queued) if start is None else self.run - elapsed
            seconds = max(.001, remaining)
