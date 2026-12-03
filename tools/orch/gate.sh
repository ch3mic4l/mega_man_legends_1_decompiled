#!/usr/bin/env bash
# usage: bash tools/orch/gate.sh N   the full gate on master (twice a day); log .team/orch/gateN.log, last line GATE60 GREEN <sha> or GATE60 FAILED
# A keyed MJS job runs the complete chain at the committed REV. Only GATE60 GREEN authorizes the existing push.
# exit 4: another gate (or a mergetip.sh merge) holds .team/orch/gate.lock; nothing touched
N=${1:?usage: gate.sh N}
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel) && cd "$root" || exit 1
# the gate lock (m7-gatelock1, 2026-11-17): held exclusively on fd 9 for the whole run, released by the kernel on any exit (a crash
# too; children that outlive the script keep it until they end). mergetip.sh holds it shared, so a gate never starts under a merge,
# and refuses to start under a gate. Taken before the log is truncated: a refused second gate touches nothing.
mkdir -p .team/orch; GK=$PWD/.team/orch/gate.lock
exec 9>>"$GK"
if ! flock -n 9; then
  echo "gate.sh: not starting gate $N: .team/orch/gate.lock is held (gate $(awk '{print $1; exit}' "$GK" 2>/dev/null) or a mergetip.sh merge is running)"; exit 4
fi
echo "$N pid $$ started $(date '+%F %T')" > "$GK"
L=$PWD/.team/orch/gate$N.log; : > "$L"
trap 'exit 130' INT
trap 'exit 143' TERM
# one revision (m7-retrolint3): the gate tests the HEAD it started on; GREEN names that commit, and a HEAD that moved during the run
# invalidates the push authorization even when the worker checked its original revision successfully.
if ! REV=$(git rev-parse --verify -q HEAD) || ! [[ $REV =~ ^[0-9a-f]{40}$ ]] ||
   ! SHORTREV=$(git rev-parse --short "$REV"); then
  printf '%s\n' 'GATE: cannot resolve the tested revision' 'GATE60 FAILED' >> "$L"
  exit 1
fi
echo "GATE: revision $REV" >> $L
# Preserve the gate's clean-tree precondition and recheck it before authorizing a push.
GATE_ALLOW="tools/team.sh"
tree_at_rev() {
  # fail closed (review m7-retrolint3fix P2): git's own exit status is checked before its output is read; a git error is not clean
  local d a; d=$(git diff --name-only "$@" "$REV" -- . $(for f in $GATE_ALLOW; do printf ' :(exclude)%s' $f; done)) \
    || { echo "GATE: git diff against ${REV:-(no revision)} failed: the tracked tree is unknown: not green"; return 1; }
  d=$(printf '%s' "$d" | tr '\n' ' ')
  [ -z "$d" ] || { echo "GATE: tracked files differ from $REV: ${d% }: not green (commit or drop them)"; return 1; }
  [ "$#" = 0 ] || return 0
  a=$(git diff --name-only "$REV" -- $GATE_ALLOW) || { echo "GATE: git diff against $REV failed: the tracked tree is unknown: not green"; return 1; }
  a=$(printf '%s' "$a" | tr '\n' ' ')
  [ -z "$a" ] || echo "GATE: note: uncommitted edits in allowed files (not gate inputs): ${a% }"
}
prepare_submodules() {
  if [ -e "$(git rev-parse --git-path MERGE_HEAD)" ]; then
    echo "GATE: a merge is open; finish or abort it before running the gate"
    return 1
  fi
  # A committed hand merge can leave stale submodule checkouts. Check the full index and ordinary files
  # before updating; tree_at_rev after the update checks submodule worktrees too.
  tree_at_rev --cached --ignore-submodules=none && tree_at_rev --ignore-submodules=all || return 1
  if [ -e tools/maspsx/.git ]; then
    tools/maspsx-patch.sh revert || { echo "CHECK FAILED (submodule update: cannot revert maspsx patches)"; return 1; }
  fi
  git submodule update --init --recursive --checkout < /dev/null ||
    { echo "CHECK FAILED (submodule update: git submodule update --init --recursive --checkout)"; return 1; }
  if [ -e tools/maspsx/.git ]; then
    tools/maspsx-patch.sh apply || { echo "CHECK FAILED (submodule update: cannot apply maspsx patches)"; return 1; }
  fi
}
same_head() {
  local head
  head=$(git rev-parse --verify -q HEAD) || { echo "GATE: cannot verify HEAD after the gate: not green"; return 1; }
  [ "$head" = "$REV" ] || { echo "GATE: HEAD moved during the gate ($REV -> $head): not green"; return 1; }
}
set -o pipefail
if ! SPI=$(git ls-tree -r "$REV" -- config | awk '/\tconfig\/(symbols\..*\.txt|splat.*\.yaml)$/' | git hash-object --stdin); then
  printf '%s\n' 'GATE: cannot read splat inputs at the tested revision' 'GATE60 FAILED' >> "$L"
  exit 1
fi
force=0
[[ -f .team/orch/splat-inputs.sha && $(cat .team/orch/splat-inputs.sha) == "$SPI" ]] || force=1
result=$(mktemp) || exit 1
trap 'rm -f "$result"' EXIT
gate() {
  prepare_submodules && tree_at_rev || return 1
  local rc=0
  python3 tools/orch/mjs_job.py gate "$N" "$REV" "$root" "$result" "$L" "$force" || rc=$?
  mapfile -t verdict < "$result"
  echo "GATE: MJS ${verdict[0]:-unassigned} ${verdict[1]:-}"
  [[ $rc == 0 ]] && same_head && tree_at_rev || return 1
  printf '%s\n' "$SPI" > .team/orch/splat-inputs.sha
}
if gate >> "$L" 2>&1; then echo "GATE60 GREEN $SHORTREV" >> "$L"; else echo "GATE60 FAILED" >> "$L"; fi
