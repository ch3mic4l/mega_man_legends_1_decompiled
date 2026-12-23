#!/usr/bin/env bash
# Preflight the exact inputs before the orchestrator generates a review brief.
set -euo pipefail

if (( $# < 2 || $# > 3 )) || [[ ! $1 =~ ^[a-z0-9]+(-[a-z0-9]+)*$ ]]; then
    echo "usage: tools/mkreview.sh NAME WORKTREE [REVIEW_REV]" >&2
    exit 2
fi

name=$1
worktree=${2%/}
tool_tree=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
git_dir=$(git -C "$tool_tree" rev-parse --path-format=absolute --git-common-dir)
team=${git_dir%/*}/.team
# .team/orch/mkreview.sh (outside the repository) names its file by NAME itself, so a name over the limit is refused, not cut
python3 "$tool_tree/tools/filenames.py" check "m7-$name-r1-review-task.md"
rev_args=()
if (( $# == 3 )); then
    rev_args=(--review-rev "$3")
fi
"$tool_tree/.venv/bin/python" "$tool_tree/tools/reportlint.py" --review-packet \
    "$team/m7-$name-r1-task.md" "$worktree/.team/m7-$name-r1-report.md" \
    --tree "$worktree" "${rev_args[@]}" >&2
exec "$team/orch/mkreview.sh" "$name" "$worktree"
