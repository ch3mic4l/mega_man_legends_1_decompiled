#!/usr/bin/env python3
"""Run a committed, clean HEAD's suite through the keyed MJS tip adapter."""
import argparse
import subprocess
import sys
from pathlib import Path

from tip_test import launch

ROOT = Path(__file__).resolve().parents[2]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('target', choices=['pc-test', 'pc-test-quick', 'pc-san-test'])
    a = ap.parse_args(argv)
    if subprocess.check_output(['git', 'status', '--porcelain', '--untracked-files=normal'], cwd=ROOT, text=True).strip():
        print('mjs-suite: refuse dirty tree; commit first', file=sys.stderr)
        return 2
    rev = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    return launch(rev, ['check', 'pc-check', a.target])


if __name__ == '__main__':
    sys.exit(main())
