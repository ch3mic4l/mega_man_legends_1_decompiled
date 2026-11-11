#!/usr/bin/env bash
# Game-free toolchain archive for permfarm.sh cluster-setup and manual refreshes.
# Usage: tools/permute_farm_toolchain.sh [TREE] | ssh USER@HOST 'cd TOOL_DIR && tar --no-same-owner -xf -'
# TREE defaults to this checkout; cluster-setup passes its slot tree.
set -euo pipefail
root=${1:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}
cd "$root"
exec tar -ch --exclude=.git --exclude=__pycache__ --exclude='*.pyc' -f - \
    bin/gcc-*/cc1 include tools/maspsx tools/decomp-permuter tools/extern_absolute.py
