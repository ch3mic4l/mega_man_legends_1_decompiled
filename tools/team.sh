#!/usr/bin/env bash
# (Re)creates the Herdr agent team: mml-orchestrator (this pane), mml-coder, mml-reviewer.
# No-op unless HERDR_ENV=1, MML_ROLE is unset (i.e. we ARE the orchestrator) and MML_TEAM != 0.
# Run with --background (as the SessionStart hook does) to detach and return immediately.
set -euo pipefail

should_run() {
  [[ "${HERDR_ENV:-}" == "1" ]] || return 1
  [[ -v MML_ROLE ]] && return 1
  [[ "${MML_TEAM:-}" != "0" ]] || return 1
  return 0
}

BACKGROUND=0
if [[ "${1:-}" == "--background" ]]; then
  BACKGROUND=1
  shift
fi

should_run || exit 0

if [[ "$BACKGROUND" == "1" ]]; then
  LOG_FILE="${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.log"
  mkdir -p "$(dirname "$LOG_FILE")"
  setsid nohup bash "$0" >>"$LOG_FILE" 2>&1 < /dev/null &
  disown || true
  exit 0
fi

CWD="${CLAUDE_PROJECT_DIR:-$(pwd)}"
AGENT_TIMEOUT_MS=60000
PROMPT_TIMEOUT_MS=120000
RENAME_ATTEMPTS=5
RENAME_SLEEP=1

log() {
  echo "[$(date -Iseconds)] $*" >&2
}

die() {
  log "FAILED: $*"
  exit 1
}

# Runs a herdr command, printing its stdout and logging its stderr on failure.
run_herdr() {
  local err_file out ec=0
  err_file="$(mktemp)"
  out="$("$@" 2>"$err_file")" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    log "herdr error ($*): $(cat "$err_file")"
  fi
  rm -f "$err_file"
  printf '%s' "$out"
  return "$ec"
}

log "team setup starting (pane=${HERDR_PANE_ID:-<unset>} cwd=$CWD)"

# Step 1: rename our own pane to mml-orchestrator. The agent may not be registered yet if we were
# invoked from the SessionStart hook, so retry briefly; a failure here is non-fatal.
log "renaming orchestrator pane to mml-orchestrator"
orchestrator_renamed=0
last_err=""
if [[ -n "${HERDR_PANE_ID:-}" ]]; then
  for _ in $(seq 1 "$RENAME_ATTEMPTS"); do
    if last_err="$(herdr agent rename "$HERDR_PANE_ID" mml-orchestrator 2>&1)"; then
      orchestrator_renamed=1
      break
    fi
    sleep "$RENAME_SLEEP"
  done
fi
if [[ "$orchestrator_renamed" == "1" ]]; then
  log "orchestrator renamed"
else
  log "WARN: could not rename orchestrator pane after $RENAME_ATTEMPTS attempts (non-fatal): ${last_err:-HERDR_PANE_ID not set}"
fi

# Step 2: close any live mml-coder / mml-reviewer panes so the team restarts fresh.
log "checking for existing mml-coder / mml-reviewer agents"
list_json="$(run_herdr herdr agent list)" || die "herdr agent list"
for name in mml-coder mml-reviewer; do
  pane_id="$(printf '%s' "$list_json" | jq -r --arg n "$name" '[.result.agents[]? | select(.name == $n) | .pane_id] | first // empty')"
  if [[ -n "$pane_id" ]]; then
    log "closing existing $name pane $pane_id"
    run_herdr herdr pane close "$pane_id" >/dev/null || die "herdr pane close $pane_id ($name)"
  else
    log "no existing $name agent"
  fi
done

# Step 3: create the coder pane (right of us) and the reviewer pane (below the coder).
log "splitting pane right of orchestrator for coder"
coder_split_json="$(run_herdr herdr pane split --pane "$HERDR_PANE_ID" --direction right --cwd "$CWD" --env MML_ROLE=coder --env MML_ORCHESTRATOR="$HERDR_PANE_ID" --no-focus)" \
  || die "herdr pane split (coder)"
coder_pane="$(printf '%s' "$coder_split_json" | jq -r '.result.pane.pane_id // empty')"
[[ -n "$coder_pane" ]] || die "could not parse coder pane_id from: $coder_split_json"
log "coder pane: $coder_pane"

log "splitting pane down from coder for reviewer"
reviewer_split_json="$(run_herdr herdr pane split --pane "$coder_pane" --direction down --cwd "$CWD" --env MML_ROLE=reviewer --env MML_ORCHESTRATOR="$HERDR_PANE_ID" --no-focus)" \
  || die "herdr pane split (reviewer)"
reviewer_pane="$(printf '%s' "$reviewer_split_json" | jq -r '.result.pane.pane_id // empty')"
[[ -n "$reviewer_pane" ]] || die "could not parse reviewer pane_id from: $reviewer_split_json"
log "reviewer pane: $reviewer_pane"

# Step 4: start both agents.
log "starting mml-coder agent"
run_herdr herdr agent start mml-coder --kind claude --pane "$coder_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
  --model claude-sonnet-5 --effort high -n "MML Coder" --remote-control "MML Coder" >/dev/null \
  || die "herdr agent start mml-coder"
log "mml-coder ready"

log "starting mml-reviewer agent"
run_herdr herdr agent start mml-reviewer --kind codex --pane "$reviewer_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
  -m gpt-6-astra -c model_reasoning_effort=medium -c service_tier=default --disable fast_mode >/dev/null \
  || die "herdr agent start mml-reviewer"
log "mml-reviewer ready"

# Step 5: codex has no --name flag, so rename it via a slash command. Slash commands don't enter
# the "working" state, so --wait reports agent_prompt_stalled here; that specific error is expected,
# not a failure, but any other error (missing agent, timeout, connection) must still be fatal.
is_stalled_error() {
  local code
  code="$(printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
  [[ "$code" == "agent_prompt_stalled" ]]
}

log "renaming mml-reviewer via /rename"
rename_err_file="$(mktemp)"
if ! herdr agent prompt mml-reviewer "/rename MML Reviewer" --wait --timeout "$PROMPT_TIMEOUT_MS" \
    >/dev/null 2>"$rename_err_file"; then
  rename_err="$(cat "$rename_err_file")"
  if is_stalled_error "$rename_err"; then
    log "note: /rename stalled as expected for a slash command"
  else
    rm -f "$rename_err_file"
    die "herdr agent prompt mml-reviewer (/rename): $rename_err"
  fi
fi
rm -f "$rename_err_file"

# Step 6: brief both workers.
log "sending brief to mml-coder"
run_herdr herdr agent prompt mml-coder "Read docs/team.md, section 'Coder brief', and follow it; reply 'ready'." \
  --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null \
  || die "herdr agent prompt mml-coder (brief)"
log "mml-coder briefed"

log "sending brief to mml-reviewer"
run_herdr herdr agent prompt mml-reviewer "Read docs/team.md, section 'Reviewer brief', and follow it; reply 'ready'." \
  --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null \
  || die "herdr agent prompt mml-reviewer (brief)"
log "mml-reviewer briefed"

log "team setup complete: orchestrator=${HERDR_PANE_ID:-<unset>} coder=$coder_pane reviewer=$reviewer_pane"
