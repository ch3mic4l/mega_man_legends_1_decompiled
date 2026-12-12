#!/usr/bin/env bash
# The check command of Servbot's `runner` job type (config/servbot.yaml): is the tools/ci_remote.sh run behind a job finished, and did it pass?
# Usage: tools/servbot_ci_remote_check.sh REV EXIT_FILE OUT_FILE
# Exit: 0 the run passed, 1 it failed or ended without an accepted verdict, 2 still running (no exit file yet: the only open state). The first
# output line is the result; the logs are in build/ci_remote/<shortsha>/ (written by tools/ci_remote.sh). The verdict is the last
# `ci_local: <sha>: PASS|FAIL` line in the output: PASS needs exit status 0 too; a FAIL line is a failure whatever the exit status says.
# Once the exit file exists ci_remote.sh has ended and nothing will write a verdict later, so every other state is exit 1 (m7-runnercheck1,
# as tools/servbot_ci_local_check.sh does): ci_remote.sh's exit 3 (it accepted no verdict: the connection was lost, the run did not finish,
# or ssh and the run disagree; this wins over any verdict line in the output, since ci_remote.sh refused it) and an output without a verdict
# line say `runner REV: NO VERDICT: ...` first; a garbled exit file (Servbot writes it atomically, `$EXIT.tmp` then `mv`, so it is never
# half-written), a missing or unreadable output, and exit != 0 with a PASS line name their state. ci_remote.sh exits: 1 a check failed,
# 2 setup error or the runner was busy, 3 no verdict.
set -u
[[ $# -eq 3 ]] || { echo "usage: $0 REV EXIT_FILE OUT_FILE" >&2; exit 64; }
rev=$1 exit_file=$2 out_file=$3
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
short=$(git -C "$root" rev-parse --short=8 "$rev" 2>/dev/null || echo "$rev")
logs="build/ci_remote/$short"
[[ -f "$exit_file" ]] || exit 2
rc=$(tr -d '[:space:]' <"$exit_file" 2>/dev/null)
if [[ ! "$rc" =~ ^[0-9]+$ ]]; then
  echo "runner $rev: the exit file is not a number (${rc:0:40}), the run has ended: no verdict accepted (logs $logs)"
  exit 1
fi
if [[ "$rc" -eq 3 ]]; then
  echo "runner $rev: NO VERDICT: ci_remote.sh exit 3 (the connection was lost, the run did not finish, or ssh and the run disagree) (logs $logs)"
  exit 1
fi
if [[ ! -r "$out_file" ]]; then
  echo "runner $rev exit $rc: no readable output, so no verdict (logs $logs)"
  exit 1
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
    echo "runner exit $rc with a PASS line: contradictory, counted as a failure (logs $logs)"
    exit 1 ;;
esac
echo "runner $rev: NO VERDICT: exit $rc and no 'ci_local: ...: PASS|FAIL' verdict line in the output (logs $logs)"
exit 1
