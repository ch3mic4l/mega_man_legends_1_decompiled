#!/usr/bin/env bash
# The check command of Servbot's `runner` job type (config/servbot.yaml): is the tools/ci_remote.sh run behind a job finished, and did it pass?
# Usage: tools/servbot_ci_remote_check.sh REV EXIT_FILE OUT_FILE
# Exit: 0 the run passed, 1 it failed (established), 2 still running or no verdict yet. The first output line is the result; the logs are in
# build/ci_remote/<shortsha>/ (written by tools/ci_remote.sh). The verdict is the `ci_local: <sha>: PASS|FAIL` line in the output: PASS needs
# exit status 0 too; a FAIL line is a failure whatever the exit status says (the last verdict line counts, as in ci_remote.sh). Anything else leaves the job open (exit 2): no exit file yet, a garbled
# one, ci_remote.sh's exit 3 (no verdict: the connection was lost or the run did not finish), a missing or unreadable output, or an output
# without a verdict line (the orchestrator closes such a job by hand if it is really dead). ci_remote.sh exits: 1 a check failed, 2 setup error
# or the runner was busy, 3 no verdict.
set -u
[[ $# -eq 3 ]] || { echo "usage: $0 REV EXIT_FILE OUT_FILE" >&2; exit 64; }
rev=$1 exit_file=$2 out_file=$3
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
short=$(git -C "$root" rev-parse --short=8 "$rev" 2>/dev/null || echo "$rev")
logs="build/ci_remote/$short"
[[ -f "$exit_file" ]] || exit 2
rc=$(tr -d '[:space:]' <"$exit_file")
[[ "$rc" =~ ^[0-9]+$ ]] || { echo "runner: exit file is not a number" >&2; exit 2; }
if [[ "$rc" -eq 3 ]]; then
  echo "runner exit 3: no verdict yet (the connection was lost or the run did not finish; logs $logs)"
  exit 2
fi
if [[ ! -r "$out_file" ]]; then
  echo "runner exit $rc: no readable output, so no verdict (logs $logs)"
  exit 2
fi
verdict=$(grep -E '^ci_local: [0-9a-f]+: (PASS|FAIL)\b' "$out_file" | tail -n 1)   # the last one, as ci_remote.sh reads it
case "$verdict" in
  *": FAIL"*)
    echo "runner exit $rc: a check failed (the ci_local FAIL line; logs $logs)"
    exit 1 ;;
  *": PASS"*)
    if [[ "$rc" -eq 0 ]]; then
      echo "runner: PASS (logs $logs)"
      exit 0
    fi
    echo "runner exit $rc with a PASS line: contradictory, no verdict accepted (logs $logs)"
    exit 2 ;;
esac
echo "runner exit $rc: no 'ci_local: ...: PASS|FAIL' verdict line in the output (logs $logs)"
exit 2
