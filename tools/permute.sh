#!/usr/bin/env bash
# One-function MJS permuter client. The house preparation verifies the linked
# comparison; the default search is a self-contained portable job.
#
# Usage: tools/permute.sh <func> [--unit NAME] [--time 30m] [--cores 4] [--detach] [--non-portable]
# --collect ID resumes/collects a retained job. Arbitrary permuter/network
# options are refused by the client; MJS chooses placement.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"
exec .venv/bin/python tools/permute_farm.py "$@"
