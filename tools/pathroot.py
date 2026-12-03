"""Where the host's `/` is for this process (stdlib only). Normally nowhere: every function is the identity. A reportlint run in
an MJS job (tools/mjs/reportlint_job.py, `reportlint.py --path-root R`) rebuilds the lane under R, since the job cannot write the
host's own paths; then a host-absolute path read from a report (`/home/u/MML1/.team/x.txt`, `~/...`) resolves under R. Only
path resolution changes, never what is judged."""
import os
from pathlib import Path

ROOT = None


def set_root(root):
    global ROOT
    ROOT = Path(os.path.realpath(root)) if root else None


def job(p):
    """P (absolute, as written on the host) where this process finds it."""
    p = Path(p)
    if ROOT is None or not p.is_absolute() or p == ROOT or ROOT in p.parents:
        return p
    return ROOT / p.relative_to("/")


def host(p):
    """P as the host names it (the inverse of job())."""
    p = Path(p)
    if ROOT is not None and (p == ROOT or ROOT in p.parents):
        return Path("/") / p.relative_to(ROOT)
    return p


def expand(p):
    """Path(P).expanduser() (HOME is the host home under the root in a job), then job()."""
    return job(Path(p).expanduser())
