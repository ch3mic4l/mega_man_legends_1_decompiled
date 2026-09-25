#!/usr/bin/env bash
# Wakes the orchestrator from a worker pane (mml-coder / mml-reviewer) by submitting a short message
# into its Claude session through Herdr.
#
# Usage: tools/wake.sh "done: <one-line summary>"
#        tools/wake.sh --to <pane-id|agent-name> "..."   (override the target)
#
# Target resolution: --to, then $MML_ORCHESTRATOR (pane id that tools/team.sh passes to the workers),
# then the agent named mml-orchestrator. Keep the message short; the orchestrator reads the details
# from the worker's pane or the working tree.
set -euo pipefail

HOLD_TIMEOUT_MS=600000

die() {
  echo "wake: $*" >&2
  exit 1
}

target=""
if [[ "${1:-}" == "--to" ]]; then
  [[ $# -ge 2 ]] || die "--to needs a pane id or agent name"
  target="$2"
  shift 2
fi
[[ $# -ge 1 && -n "$1" ]] || die 'usage: tools/wake.sh [--to TARGET] "message"'
message="$*"

[[ "${HERDR_ENV:-}" == "1" ]] || die "not running inside Herdr"
[[ -n "${MML_ROLE:-}" ]] || die "MML_ROLE is unset; only workers wake the orchestrator"

agent_status() {
  herdr agent get "$1" 2>/dev/null | jq -r '.result.agent.agent_status // empty' || true
}

if [[ -z "$target" ]]; then
  for candidate in "${MML_ORCHESTRATOR:-}" mml-orchestrator; do
    if [[ -n "$candidate" && -n "$(agent_status "$candidate")" ]]; then
      target="$candidate"
      break
    fi
  done
  [[ -n "$target" ]] || die "no orchestrator found (MML_ORCHESTRATOR='${MML_ORCHESTRATOR:-}', no agent named mml-orchestrator)"
fi

status="$(agent_status "$target")"
[[ -n "$status" ]] || die "no agent at $target"

# Text typed into a permission prompt or question would answer it. Claude queues input typed while
# it is working, so only idle, done and working are safe; hold the message in any other state
# (blocked, or unknown when Herdr can't classify the screen).
case "$status" in
  idle | done | working) ;;
  *)
    echo "wake: $target is $status; holding the message" >&2
    herdr agent wait "$target" --until idle --until done --until working --timeout "$HOLD_TIMEOUT_MS" >/dev/null \
      || die "$target stayed $status; message not sent"
    ;;
esac

sender="mml-${MML_ROLE}"
herdr agent prompt "$target" "[wake from $sender (pane ${HERDR_PANE_ID:-?})] $message" >/dev/null \
  || die "herdr agent prompt $target failed"
echo "wake: sent to $target"
