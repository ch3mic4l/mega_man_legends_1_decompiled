#!/usr/bin/env bash
# The check command of Servbot's `runner` job type (config/servbot.yaml): is the tools/ci_remote.sh run behind a job finished, and did it pass?
# Usage: tools/servbot_ci_remote_check.sh REV EXIT_FILE OUT_FILE
# Exit: 0 the run passed, 1 it did not, 2 it is still running (no exit file yet). The first output line is the result; the logs are in
# build/ci_remote/<shortsha>/ (written by tools/ci_remote.sh). A pass needs exit status 0 AND the `ci_local: <sha>: PASS` line in the
# output: an exit 0 without that line is not accepted. ci_remote.sh exits: 1 a check failed, 2 setup error or the runner was busy,
# 3 no verdict (the connection was lost or the run did not finish).
set -u
[[ $# -eq 3 ]] || { echo "usage: $0 REV EXIT_FILE OUT_FILE" >&2; exit 64; }
rev=$1 exit_file=$2 out_file=$3
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
short=$(git -C "$root" rev-parse --short=8 "$rev" 2>/dev/null || echo "$rev")
logs="build/ci_remote/$short"
[[ -f "$exit_file" ]] || exit 2
rc=$(tr -d '[:space:]' <"$exit_file")
[[ "$rc" =~ ^[0-9]+$ ]] || { echo "runner: exit file is not a number" >&2; exit 2; }
if [[ "$rc" -eq 0 ]]; then
  if grep -Eq '^ci_local: [0-9a-f]+: PASS\b' "$out_file" 2>/dev/null; then
    echo "runner: PASS (logs $logs)"
    exit 0
  fi
  echo "runner exit 0 but no 'ci_local: ...: PASS' line (not accepted as a pass; logs $logs)"
  exit 1
fi
case "$rc" in
  1) why="a check failed" ;;
  2) why="setup error or the runner was busy" ;;
  3) why="no verdict (the connection was lost or the run did not finish)" ;;
  *) why="a check failed" ;;
esac
echo "runner exit $rc: $why (logs $logs)"
exit 1
