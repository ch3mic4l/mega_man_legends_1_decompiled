#!/usr/bin/env python3
"""Host-only image/input shard for the audited synthetic function-batch tests.

The allowlist is deliberately per file. test_functest_portable.py reads the
image recipe through a mocked git caller, creates invented executables/git
repositories under tmp_path, and mocks scheduler calls. Its real subprocesses
execute only those synthetic workers and git. It needs no disc-derived paths.
Other pytest files require a separate read/import/subprocess closure audit.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

import mjs_priority
import run as mjs_run

ROOT = Path(__file__).resolve().parents[2]
TEST = 'tests/test_functest_portable.py'
# This is the source closure proved in MJS 261204-032149-ed6be2. No ignored
# build, disc, extract, asset, assembly or executable directories are archived.
SOURCES = ('tools', 'tests', 'config', 'Makefile', 'configure.py',
           'requirements.txt', 'include', 'src')
# m7-scratchwork1: the extracted source tree and pytest's caches go to MJS's scratch folder (never copied back) when it is an
# absolute directory outside the job folder; else (older MJS) the job folder, with one note. A rerun starts clean.
# m7-farmtail1fix1: when that scratch is a network filesystem (a farm node's NFS /tmp), the game entry's `--workbase` rule
# (tools/mjs/game/entry.sh, read from source.tar) names a local folder (default /var/tmp; MML_ENTRY_LOCAL_DIRS) and the tree goes
# to a private folder there, removed on exit; pytest's output is the job's log as before. The job folder (no usable scratch,
# as on newfarm in 261215-012754-06ab38) is checked the same way.
WORKER = r'''job=$(pwd -P); w=
 case "${MJS_SCRATCH:-}" in /*) [ -d "$MJS_SCRATCH" ] && w=$(cd "$MJS_SCRATCH" && pwd -P) ;; esac
 case "$w/" in /|"$job"/*) echo 'pytest-shard: no usable MJS_SCRATCH: work tree in the job folder' >&2; w=$job ;; esac
 rm -rf "$job/source" "$w/source"
 lw=
 b=$(tar -xOf "$MJS_INPUTS/source.tar" tools/mjs/game/entry.sh 2>/dev/null \
  | MML_ENTRY_LOCAL_MIN_KB=${MML_ENTRY_LOCAL_MIN_KB:-2097152} bash -s -- --workbase "$w" ${MML_ENTRY_LOCAL_DIRS:-/var/tmp}) || b=
 case "$b" in /*) if [ "$b" != "$w" ] && [ -d "$b" ]; then
  lw=$(mktemp -d "$b/pytest-work.XXXXXX"); trap 'rm -rf "$lw"' EXIT
  echo "pytest-shard: $w is a network filesystem: work tree in local $lw" >&2; w=$lw
 fi ;; esac
 mkdir "$w/source"
 tar -xf "$MJS_INPUTS/source.tar" -C "$w/source"
 cd "$w/source"
 set -- -m pytest -q tests/test_functest_portable.py
 [ -n "$lw" ] || exec /opt/venv/bin/python "$@"
 /opt/venv/bin/python "$@"
'''


# m7-carrysweep4 (farmmore1fix1 review #1): staged bundles live in one tool-owned folder, not a task's scratch, and old ones are
# pruned. MJS copies an --input when the job STARTS, so a stage is kept for STAGE_DAYS (far past any queue wait) and only then
# removed. Only `pytest-*` folders directly in that folder are candidates; a link is never followed.
SCRATCH = Path('.cache/mml-tmp/portable-pytest')
STAGE_DAYS = 7


def prune_stages(scratch, now=None, days=STAGE_DAYS):
    """Remove `pytest-*` stage folders older than DAYS; return GAP lines for anything it could not judge or remove."""
    now = time.time() if now is None else now
    gaps = []
    try:
        entries = sorted(scratch.iterdir())
    except FileNotFoundError:
        return gaps
    except OSError as e:
        return [f'pytest-shard: GAP: cannot list {scratch} ({e}); nothing pruned']
    for entry in entries:
        if not entry.name.startswith('pytest-'):
            continue
        try:
            st = entry.lstat()
            if entry.is_symlink() or not entry.is_dir():
                gaps.append(f'pytest-shard: GAP: {entry} is not a plain folder; left in place')
                continue
            if now - st.st_mtime < days * 86400:
                continue
            shutil.rmtree(entry)
        except FileNotFoundError:
            continue  # another caller pruned it first
        except OSError as e:
            gaps.append(f'pytest-shard: GAP: cannot prune {entry} ({e})')
    return gaps


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('rev')
    ap.add_argument('--only', choices=[TEST], default=TEST)
    args = ap.parse_args()
    if any(os.environ.get(k) for k in ('MJS_NODE', 'MJS_JOB_ID')):
        ap.error('run this caller on the submitting host, never inside a job')
    rev = mjs_run.git('rev-parse', args.rev + '^{commit}')
    # A content-tagged runtime must match the committed input recipe.
    for name in ('tools/mjs/Containerfile', 'tools/mjs/entry.sh', 'requirements.txt'):
        saved = subprocess.check_output(['git', 'show', rev + ':' + name], cwd=ROOT)
        if saved != (ROOT / name).read_bytes():
            ap.error('runtime image inputs differ from revision: ' + name)
    scratch = Path.home() / SCRATCH
    for gap in prune_stages(scratch):
        print(gap, file=sys.stderr, flush=True)
    scratch.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix='pytest-', dir=scratch))
    bundle = stage / 'source.tar'
    subprocess.run(['git', 'archive', '--format=tar', '-o', str(bundle), rev,
                    *SOURCES], cwd=ROOT, check=True)
    # Retain staged input until MJS starts (and through collection). A repeated
    # revision attaches by key; the retained archive is never replaced in place.
    print('pytest-shard: rev=' + rev + ' input=' + str(bundle), flush=True)
    return subprocess.call(['mjs', 'run', '-d', '-c', '1', '-m', '2G', '-t', '5m', '--priority', str(mjs_priority.DEFAULT),
        '-n', 'mml-source-pytest', '--key', 'mml-source-pytest-' + rev,
        '--image', mjs_run.image_tag(), '--input', str(bundle),
        '--', 'bash', '-o', 'pipefail', '-ec', WORKER], cwd=ROOT)


if __name__ == '__main__':
    raise SystemExit(main())
