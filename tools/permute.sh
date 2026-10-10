#!/usr/bin/env bash
# decomp-permuter for one function of the M4 loop (docs/PLAN.md section 2.6): a thin wrapper over
# tools/permute.py, which has the documentation.
#
# Usage: tools/permute.sh <func> [--unit NAME] [--time 30m] [--prepare] [permuter options, e.g. -j 4 --stop-on-zero]
# Default -j12 (tools/pc/jobs.py) and nice 10; -J (permuter@home) is refused.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"
exec .venv/bin/python tools/permute.py "$@"
