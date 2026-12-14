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
import subprocess
import tempfile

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
WORKER = r'''job=$(pwd -P); w=
 case "${MJS_SCRATCH:-}" in /*) [ -d "$MJS_SCRATCH" ] && w=$(cd "$MJS_SCRATCH" && pwd -P) ;; esac
 case "$w/" in /|"$job"/*) echo 'pytest-shard: no usable MJS_SCRATCH: work tree in the job folder' >&2; w=$job ;; esac
 rm -rf "$job/source" "$w/source"
 mkdir "$w/source"
 tar -xf "$MJS_INPUTS/source.tar" -C "$w/source"
 cd "$w/source"
 exec /opt/venv/bin/python -m pytest -q tests/test_functest_portable.py
'''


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
    scratch = Path.home() / '.cache/mml-tmp/farmmore1fix1'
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
