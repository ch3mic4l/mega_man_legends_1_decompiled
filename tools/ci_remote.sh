#!/usr/bin/env bash
# The same verdict as tools/ci_local.sh, computed on a runner host from config/runners.yaml (set up with tools/runner_setup.sh), so
# the local CPU stays free. Pushes REV to the host's bare mirror, runs tools/ci_local.sh there (its own worktree, nice, jobs from the
# hosts file) under the host's lock, streams its output and the verdict line, and fetches the logs into build/ci_remote/<shortsha>/.
#
# Usage: tools/ci_remote.sh [--rev REV] [--host NAME] [--keep] [--steps LIST] [--tool-rev REV] [--wait SECS] [--help]
# Exit: 0 pass, 1 a check failed (the verdict line says which), 2 usage, precondition or setup error (also: the runner is busy),
#       3 no verdict (the connection was lost, or the run did not finish: an error, never a pass), 130 interrupted.
set -euo pipefail

usage() {
  cat <<'EOF2'
Usage: tools/ci_remote.sh [--rev REV] [--host NAME] [--keep] [--steps LIST] [--tool-rev REV] [--wait SECS] [--help]

Runs tools/ci_local.sh --rev REV on a runner host (config/runners.yaml; the default host unless --host) and prints what it prints:
one line per step and the verdict line `ci_local: <sha>: PASS (...)` / `FAIL (...)`. The host's mirror gets REV and the tool rev
by `git push` over ssh (no GitHub credentials there); the check is a clean-tree build, `make check`, hygiene and clean tree, plus the
PC checks --steps names. Uncommitted changes in this tree are NOT tested (a warning says so).

  --rev REV       commit to test (default HEAD)
  --host NAME     runner from config/runners.yaml (default: the one marked `default: true`)
  --steps LIST    PC checks to add to the base steps: `base` (default), `all` or a comma list of
                  pc-check,pc-test,pc-san-test,pc-cd,pc-xa,pc-data,pc-gtelib (tools/ci_local.sh --steps)
  --keep          keep the worktree on the host after a pass (a failed run's is always kept; kept trees are removed after 2 days)
  --tool-rev REV  commit whose tools/ci_local.sh runs the check on the host (default: HEAD of this tree), so an old REV is
                  checked with the current script
  --wait SECS     if another run holds the host's lock, wait up to SECS for it (default 0: fail at once, exit 2)
  --help          this text

Logs: build/ci_remote/<shortsha>/NN-<step>.log (replaced by each run for that sha); the host's copy is removed after the fetch
(the worktree stays there after a failure, path in the output). Only one run per host at a time (flock on the host). Jobs: the host's
`jobs` in config/runners.yaml (the PC steps cap themselves at 16). A lost connection abandons the run on the host at its next
step line and is exit 3.
EOF2
}

die() {
  echo "ci_remote: $*" >&2
  exit 2
}

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$ROOT"

REV=HEAD
HOST=""
KEEP=0
STEPS=base
TOOL_REV=HEAD
WAIT=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --rev) [[ $# -ge 2 ]] || die "--rev needs an argument"; REV="$2"; shift 2 ;;
    --host) [[ $# -ge 2 ]] || die "--host needs an argument"; HOST="$2"; shift 2 ;;
    --steps) [[ $# -ge 2 ]] || die "--steps needs an argument"; STEPS="$2"; shift 2 ;;
    --tool-rev) [[ $# -ge 2 ]] || die "--tool-rev needs an argument"; TOOL_REV="$2"; shift 2 ;;
    --wait) [[ $# -ge 2 ]] || die "--wait needs an argument"; WAIT="$2"; shift 2 ;;
    --keep) KEEP=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; die "unknown argument: $1" ;;
  esac
done
[[ "$WAIT" =~ ^[0-9]+$ ]] || die "--wait needs a number of seconds: $WAIT"
[[ "$STEPS" =~ ^[a-z0-9,-]+$ ]] || die "--steps: unusable list: $STEPS"   # ci_local.sh checks the names; nothing odd goes to the host's shell

PYTHON="${PYTHON:-$ROOT/.venv/bin/python}"
[[ -x "$PYTHON" ]] || die "no Python at $PYTHON (run make setup, or set PYTHON)"
SHA="$(git rev-parse --verify --quiet "${REV}^{commit}")" || die "not a commit: $REV"
TOOL="$(git rev-parse --verify --quiet "${TOOL_REV}^{commit}")" || die "not a commit: $TOOL_REV"
SHORT="$(git rev-parse --short=8 "$SHA")"

if [[ -n "$HOST" ]]; then
  ROW="$("$PYTHON" tools/runner_hosts.py --host "$HOST")" || exit 2
else
  ROW="$("$PYTHON" tools/runner_hosts.py)" || exit 2
fi
IFS=$'\t' read -r NAME ADDRESS RUSER JOBS DATA <<<"$ROW"

SSH="${CI_REMOTE_SSH:-ssh}"
SSH_OPTS=(-o BatchMode=yes -o ConnectTimeout=15 -o ServerAliveInterval=15 -o ServerAliveCountMax=4)
export GIT_SSH_COMMAND="$SSH ${SSH_OPTS[*]}"
TARGET="$RUSER@$ADDRESS"
MIRROR="mml-runner/mirror.git"   # relative to the host account's home

if ! DIRTY="$(git status --porcelain --untracked-files=all)"; then
  echo "ci_remote: warning: git status failed in $ROOT; uncommitted changes, if any, are NOT tested (only $SHORT is)" >&2
elif [[ -n "$DIRTY" ]]; then
  echo "ci_remote: warning: uncommitted changes in $ROOT are NOT tested (only $SHORT is)" >&2
fi

OUTDIR="$ROOT/build/ci_remote/$SHORT"
mkdir -p -- "$ROOT/build/ci_remote"
TMP="$(mktemp -d "$ROOT/build/ci_remote/.run.XXXXXX")"
trap 'rm -rf -- "$TMP"' EXIT
trap 'echo >&2; echo "ci_remote: $SHORT: INTERRUPTED (the run on $NAME is abandoned at its next step line)" >&2; exit 130' INT TERM

START=$SECONDS
echo "ci_remote: testing $SHORT on $NAME ($TARGET, jobs $JOBS, steps $STEPS; tool rev ${TOOL:0:8})"
REFSPECS=("$SHA:refs/ci/$SHA")
[[ "$TOOL" == "$SHA" ]] || REFSPECS+=("$TOOL:refs/ci/$TOOL")   # the same ref twice in one push is rejected
git push -q "$TARGET:$MIRROR" "${REFSPECS[@]}" 2>"$TMP/push.err" || {
  cat "$TMP/push.err" >&2
  echo "ci_remote: $SHORT: ERROR (push to $NAME failed: is the host set up and reachable? tools/runner_setup.sh $NAME)" >&2
  exit 3
}

# the remote half under the host's lock (flock exit 75 = busy); its output is streamed and kept for the verdict
LOCK_OPT="-n"                          # flock -w 0 is not a no-wait on every util-linux
[[ "$WAIT" -gt 0 ]] && LOCK_OPT="-w $WAIT"
set +e
$SSH "${SSH_OPTS[@]}" "$TARGET" "mkdir -p ~/mml-runner && exec flock $LOCK_OPT -E 75 ~/mml-runner/lock bash -s -- $SHA $TOOL $JOBS $STEPS $KEEP" \
  <tools/ci_remote_run.sh 2>&1 | tee "$TMP/out" | sed -u '/^ci_remote_run: exit=/d'
SSH_RC="${PIPESTATUS[0]}"
set -e

MARK="$(grep -E '^ci_remote_run: exit=[0-9]+ dir=' "$TMP/out" | tail -n 1 || true)"
if [[ -z "$MARK" ]]; then
  if [[ "$SSH_RC" -eq 75 ]]; then
    echo "ci_remote: $SHORT: ERROR ($NAME is busy: another run holds its lock; --wait SECS queues behind it)" >&2
    exit 2
  fi
  echo "ci_remote: $SHORT: ERROR (no verdict from $NAME: ssh exit $SSH_RC after $((SECONDS - START))s; the connection was lost or the run did not finish)" >&2
  exit 3
fi
RC="${MARK#*exit=}"; RC="${RC%% *}"
RDIR="${MARK##* dir=}"
# the marker is the remote half's own last line, and ssh hands its exit status on: both must say the same. A connection that fails
# after the marker (ssh 255) or any other disagreement is no verdict, whatever the marker says
if [[ "$SSH_RC" -ne "$RC" ]]; then
  echo "ci_remote: $SHORT: ERROR (ssh exit $SSH_RC disagrees with the run's exit $RC on $NAME: the connection failed after the run; no verdict is accepted${RDIR:+, the logs stay in ~/mml-runner/ci/$RDIR.logs})" >&2
  exit 3
fi

# the logs: tar over the same ssh, then removed on the host (a failed run's worktree is kept there, not its logs)
if [[ -n "$RDIR" ]]; then
  rm -rf -- "$OUTDIR"
  mkdir -p -- "$OUTDIR"
  if $SSH "${SSH_OPTS[@]}" "$TARGET" "tar -C ~/mml-runner/ci -cf - '$RDIR.logs'" 2>"$TMP/tar.err" | tar -x --strip-components=1 -C "$OUTDIR"; then
    $SSH "${SSH_OPTS[@]}" "$TARGET" "rm -rf ~/mml-runner/ci/'$RDIR.logs'" || true
    echo "ci_remote: logs: $OUTDIR/"
  else
    cat "$TMP/tar.err" >&2
    echo "ci_remote: warning: could not fetch the logs from $NAME (they stay in ~/mml-runner/ci/$RDIR.logs)" >&2
  fi
fi

# a pass needs the pass line itself, not only exit 0
VERDICT="$(grep -E '^ci_local: [0-9a-f]+: (PASS|FAIL)' "$TMP/out" | tail -n 1 || true)"
if [[ "$RC" -eq 0 && "$VERDICT" != *": PASS ("* ]]; then
  echo "ci_remote: $SHORT: ERROR (exit 0 on $NAME but no PASS line)" >&2
  exit 3
fi
echo "ci_remote: $SHORT on $NAME: exit $RC in $((SECONDS - START))s"
exit "$RC"
