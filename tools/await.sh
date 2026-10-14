#!/usr/bin/env bash
# Waits for a worker's report file to appear and match a marker line, then prints it. Run this in
# the background (e.g. Bash run_in_background) so the orchestrator spends no tokens polling.
#
# Usage: tools/await.sh <file> <extended-regex> [agent]
#   <file>    path to the report file a worker writes, named with a per-attempt id so a stale file
#             from a previous round can't be mistaken for this one (e.g. .team/<task>-r<N>-report.md)
#   <regex>   extended regex (grep -E) a line in <file> must match, e.g. '^STATUS: (DONE|BLOCKED)$'
#   [agent]   optional Herdr agent name/pane to also wait idle/done on: a worker may keep editing
#             after writing its report, so the marker line alone isn't proof it's done working.
#
# One overall deadline covers both phases (file polling and the agent wait): AWAIT_TIMEOUT_SECONDS
# overrides the default 2h. Exits nonzero with a clear message if the deadline passes, if the file
# never matches in time, or if the agent wait fails or doesn't settle in time -- a failed/timed-out
# agent wait is never treated as success, since printing the report then would tell the caller the
# worker is done when it may still be editing.
#
# With [agent] and AWAIT_IDLE_POLLS=N (default 0, off), the wait also gives up early when the agent sits
# idle/done for N consecutive polls (8 is about 2 min) before the file matches: a prompt that failed at
# once (a Codex model at capacity) otherwise costs the whole deadline. Use it for Codex reviewers only:
# a Claude coder waiting on its own background job shows idle/done between turns.
set -euo pipefail

POLL_SECONDS=15
TIMEOUT_SECONDS="${AWAIT_TIMEOUT_SECONDS:-7200}"
IDLE_POLLS="${AWAIT_IDLE_POLLS:-0}"

die() {
  echo "await: $*" >&2
  exit 1
}

[[ $# -ge 2 ]] || die 'usage: tools/await.sh <file> <extended-regex> [agent]'
file="$1"
regex="$2"
agent="${3:-}"

start_ts="$(date +%s)"
deadline_ts=$(( start_ts + TIMEOUT_SECONDS ))
idle_count=0

while true; do
  if [[ -s "$file" ]] && grep -Eq "$regex" "$file"; then
    now_ts="$(date +%s)"
    (( now_ts <= deadline_ts )) || die "timed out after ${TIMEOUT_SECONDS}s: '$regex' matched in $file only after the deadline"
    break
  fi
  now_ts="$(date +%s)"
  remaining=$(( deadline_ts - now_ts ))
  (( remaining > 0 )) || die "timed out after ${TIMEOUT_SECONDS}s waiting for '$regex' in $file"
  if [[ -n "$agent" ]] && (( IDLE_POLLS > 0 )); then
    if herdr agent get "$agent" 2>/dev/null | grep -Eq '"agent_status":"(idle|done)"'; then
      idle_count=$(( idle_count + 1 ))
      (( idle_count < IDLE_POLLS )) \
        || die "$agent idle for ${IDLE_POLLS} polls without '$regex' in $file (prompt failed or worker stopped early?)"
    else
      idle_count=0
    fi
  fi
  sleep "$(( remaining < POLL_SECONDS ? remaining : POLL_SECONDS ))"
done

if [[ -n "$agent" ]]; then
  now_ts="$(date +%s)"
  remaining=$(( deadline_ts - now_ts ))
  (( remaining > 0 )) || die "timed out after ${TIMEOUT_SECONDS}s: deadline passed before waiting on $agent"
  agent_timeout_ms=$(( remaining * 1000 ))
  wait_err="$(herdr agent wait "$agent" --until idle --until done --timeout "$agent_timeout_ms" 2>&1)" \
    || die "herdr agent wait $agent failed or did not settle idle/done within ${agent_timeout_ms}ms: $wait_err"
fi

cat "$file"
