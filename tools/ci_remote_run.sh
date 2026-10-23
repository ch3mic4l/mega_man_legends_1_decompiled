#!/usr/bin/env bash
# The half of tools/ci_remote.sh that runs ON the runner (sent over ssh on stdin, under the host's lock; it is not run by hand).
#
# Usage (as sent): bash -s -- REV TOOL JOBS STEPS KEEP
#   REV    full sha of the commit to test (already pushed to the mirror as refs/ci/REV)
#   TOOL   full sha whose tools/ci_local.sh runs the check (refs/ci/TOOL); it may be newer than REV, so an old REV gets today's script
#   JOBS   make/ninja parallelism (JOBS= for ci_local.sh)
#   STEPS  ci_local.sh --steps value (base | all | pc-check,pc-test,...)
#   KEEP   1 = keep the worktree after a pass
# Everything is under $MML_RUNNER_HOME (default ~/mml-runner): mirror.git (bare, pushed by ci_remote.sh), repo (a clone of the mirror
# with disks/us/MEGAMAN_LEGENDS.chd linked to data/), ci/ (worktrees and their .logs directories), env.sh (PATH of the pinned tools),
# bin/ (shims). The last line it prints is `ci_remote_run: exit=N dir=NAME` (NAME: the run's directory under ci/; its logs are NAME.logs);
# a missing line means the run did not finish.
set -uo pipefail

REV="$1" TOOL="$2" JOBS="$3" STEPS="$4" KEEP="$5"
RUNNER="${MML_RUNNER_HOME:-$HOME/mml-runner}"
EXPIRE_DAYS=2   # kept (failed or --keep) worktrees and their logs older than this are removed at the start of the next run

fail() { echo "ci_remote_run: $*" >&2; echo "ci_remote_run: exit=2 dir="; exit 2; }

# shellcheck disable=SC1091
[[ -f "$RUNNER/env.sh" ]] && . "$RUNNER/env.sh"
cd "$RUNNER/repo" 2>/dev/null || fail "no repo at $RUNNER/repo (run tools/runner_setup.sh for this host)"
[[ -e disks/us/MEGAMAN_LEGENDS.chd ]] || fail "the disc image is missing at $RUNNER/repo/disks/us (run tools/runner_setup.sh)"
mkdir -p "$RUNNER/ci"

# old kept runs: unlink the disc symlink first (nothing may follow it), then the worktree and its logs
while IFS= read -r -d '' d; do
  [[ -L "$d/disks/us/MEGAMAN_LEGENDS.chd" ]] && rm -f -- "$d/disks/us/MEGAMAN_LEGENDS.chd"
  git worktree remove --force -- "$d" 2>/dev/null || rm -rf -- "$d"
  rm -rf -- "$d.logs"
done < <(find "$RUNNER/ci" -mindepth 1 -maxdepth 1 -type d ! -name '*.logs' -mtime "+$EXPIRE_DAYS" -print0)
find "$RUNNER/ci" -mindepth 1 -maxdepth 1 -type d -name '*.logs' -mtime "+$EXPIRE_DAYS" -exec rm -rf -- {} +
git worktree prune

git fetch -q origin "+refs/ci/$REV:refs/ci/$REV" "+refs/ci/$TOOL:refs/ci/$TOOL" || fail "git fetch from the mirror failed"
git checkout -q --detach "$TOOL" || fail "cannot check out the tool rev $TOOL"
[[ -x tools/ci_local.sh ]] || fail "tools/ci_local.sh missing in the tool rev $TOOL"

NAME="${REV:0:8}-$(date +%Y%m%d-%H%M%S)"
args=(--rev "$REV" --dir "$RUNNER/ci/$NAME" --steps "$STEPS")
[[ "$KEEP" == 1 ]] && args+=(--keep)

# in the background and waited for, so that a hangup or TERM reaches ci_local.sh (it kills its step's process group and keeps the tree)
env JOBS="$JOBS" tools/ci_local.sh "${args[@]}" &
CI=$!
trap 'kill -TERM "$CI" 2>/dev/null' HUP TERM PIPE
wait "$CI"
rc=$?
while [[ $rc -gt 128 ]] && kill -0 "$CI" 2>/dev/null; do wait "$CI"; rc=$?; done   # `wait` returns early on a trapped signal
echo "ci_remote_run: exit=$rc dir=$NAME"
exit "$rc"
