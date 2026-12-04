"""FIFO admission to the shared MML mirror publication lock."""
from contextlib import contextmanager, ExitStack
import fcntl
import sys
import uuid


def _active(ticket, *, wait=False):
    """An exclusive lock lives exactly as long as its ticket owner. Reap finished tickets."""
    try:
        handle = ticket.open('rb')
    except FileNotFoundError:
        return False
    with handle:
        try:
            fcntl.flock(handle, fcntl.LOCK_SH | (0 if wait else fcntl.LOCK_NB))
        except BlockingIOError:
            return True
        ticket.unlink(missing_ok=True)
        return False


def _waiting(ahead):
    print(f'mjs-submit: waiting for the submit lock: {ahead} ahead', file=sys.stderr, flush=True)


@contextmanager
def submit_lock(share):
    queue = share / '.mml-submit-queue'
    queue.mkdir(parents=True, exist_ok=True)
    ticket = queue / (uuid.uuid4().hex + '.ticket')
    with ExitStack() as owner:
        # Register atomically with respect to other arrivals. A later ticket must wait for
        # every earlier ticket, even if an intervening waiter dies before reaching the lock.
        with (queue / 'register').open('a') as register:
            fcntl.flock(register, fcntl.LOCK_EX)
            earlier = [path for path in queue.iterdir() if path.suffix == '.ticket']
            handle = owner.enter_context(ticket.open('xb'))
            owner.callback(ticket.unlink, missing_ok=True)
            fcntl.flock(handle, fcntl.LOCK_EX)

        ahead = [path for path in earlier if _active(path)]
        if ahead:
            _waiting(len(ahead))
            for path in ahead:
                _active(path, wait=True)

        # Existing submitters on older checkouts still take the original mirror lock.
        with (share / '.mml-submit.lock').open('a') as mirror:
            try:
                fcntl.flock(mirror, fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                if not ahead:
                    _waiting(1)
                fcntl.flock(mirror, fcntl.LOCK_EX)
            yield
