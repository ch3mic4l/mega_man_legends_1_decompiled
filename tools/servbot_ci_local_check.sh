#!/usr/bin/env bash
# The check command of Servbot's `farmtest` job type (config/servbot.yaml): is the tools/ci_local.sh run behind a job finished, and did it pass?
# Usage: tools/servbot_ci_local_check.sh REV EXIT_FILE OUT_FILE
# Exit: 0 the run passed, 1 it failed (established), 2 still running or no verdict yet. The first output line is the result; the step logs
# are in the `(logs: DIR)` folder ci_local.sh names on its first line. The verdict is the last `ci_local: <sha>: PASS|FAIL` line of the output:
# PASS needs exit status 0 too; a FAIL line is a failure whatever the exit status says. ci_local.sh exits: 0 pass, 1 a step or the cleanup
# failed, 2 usage or precondition error, 130 interrupted; an exit without a verdict line (2, 130, a crash) is a failure too, since the run
# is over and nothing will write a verdict later.
# No verdict (m7-tiptest1): a last `ci_local: <sha>: NO VERDICT (...)` line (ci_local.sh exit 3: a farm step that never got a verdict, such
# as a job queued past its deadline) is exit 1 too, since Servbot's jobs end done or failed, but its first line says
# `farmtest REV: NO VERDICT: ...` so the tip's `why` shows it and tools/orch_automerge.py launches the tip's test again instead of the
# orchestrator losing the tip.
set -u
[[ $# -eq 3 ]] || { echo "usage: $0 REV EXIT_FILE OUT_FILE" >&2; exit 64; }
rev=$1 exit_file=$2 out_file=$3
[[ -f "$exit_file" ]] || exit 2
rc=$(tr -d '[:space:]' <"$exit_file")
[[ "$rc" =~ ^[0-9]+$ ]] || { echo "farmtest: exit file is not a number" >&2; exit 2; }
logs=$(grep -m1 -oE '\(logs: [^)]*\)' "$out_file" 2>/dev/null)
verdict=$(grep -E '^ci_local: [0-9a-f]+: (PASS|FAIL|NO VERDICT)\b' "$out_file" 2>/dev/null | tail -n 1)
case "$verdict" in
  *": NO VERDICT ("*)
    why=${verdict#*: NO VERDICT (}
    why=${why%%), log: *}
    echo "farmtest $rev: NO VERDICT: ${why:0:300} (exit $rc) $logs"
    exit 1 ;;
  *": FAIL"*)
    echo "farmtest $rev exit $rc: ${verdict#*: *: } $logs"
    exit 1 ;;
  *": PASS"*)
    if [[ "$rc" -eq 0 ]]; then
      echo "farmtest $rev: PASS $logs"
      exit 0
    fi
    echo "farmtest $rev exit $rc with a PASS line: contradictory, counted as a failure $logs"
    exit 1 ;;
esac
echo "farmtest $rev exit $rc: the run ended without a verdict line (see the job's output) $logs"
exit 1
