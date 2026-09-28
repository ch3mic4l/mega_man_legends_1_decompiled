#!/usr/bin/env bash
# (Re)creates the Herdr agent team: mml-orchestrator (this pane), mml-coder, mml-reviewer.
# No-op unless HERDR_ENV=1, MML_ROLE is unset (i.e. we ARE the orchestrator) and MML_TEAM != 0.
# Run with --background (as the SessionStart hook does) to detach and return immediately.
set -euo pipefail

log() {
  echo "[$(date -Iseconds)] $*" >&2
}

# Prints our own pane's Herdr agent name to stdout and returns 0. Empty output + success is
# reserved for the deliberately-supported "not registered yet" case (agent_not_found -- expected for
# a brand new pane before Herdr has assigned it a name at first SessionStart). Any other failure
# (missing HERDR_PANE_ID, unreachable socket, bad JSON) returns nonzero and prints nothing -- a
# genuinely broken lookup is not the same as a fresh, not-yet-named pane, and callers must be able to
# tell the two apart by checking the exit status, not just the (possibly still-empty) output: `out=
# "$(fn)"` only captures stdout, the function's own `return` code is not otherwise visible to a
# caller that doesn't check `$?` or use it directly in an `if`/`||` (see should_run() below).
get_own_name() {
  [[ -n "${HERDR_PANE_ID:-}" ]] || return 1
  local out ec=0
  out="$(herdr agent get "$HERDR_PANE_ID" 2>&1)" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    local code
    code="$(printf '%s' "$out" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
    [[ "$code" == "agent_not_found" ]] && return 0
    return 1
  fi
  printf '%s' "$out" | jq -r '.result.agent.name // empty' 2>/dev/null || return 1
}

# A Herdr restart restores pane names (mml-coder, mml-reviewer) but not per-pane env, so a worker
# pane can come back with MML_ROLE unset; pane name is the authoritative check, MML_ROLE only a
# fast-path hint. Per review finding P1: if the name lookup itself fails (herdr unreachable), that
# must abort should_run(), not fall through to orchestrator mode -- acting as orchestrator is
# destructive (it closes and recreates the whole team), so ambiguity must block, not default through.
should_run() {
  [[ "${HERDR_ENV:-}" == "1" ]] || return 1
  [[ -v MML_ROLE ]] && return 1
  local name
  if ! name="$(get_own_name)"; then
    log "should_run: could not confirm our own pane's identity (herdr lookup failed); refusing to run"
    return 1
  fi
  [[ "$name" == "mml-coder" || "$name" == "mml-reviewer" ]] && return 1
  [[ "${MML_TEAM:-}" != "0" ]] || return 1
  return 0
}

BACKGROUND=0
if [[ "${1:-}" == "--background" ]]; then
  BACKGROUND=1
  shift
fi

should_run || exit 0

CACHE_DIR="${XDG_CACHE_HOME:-$HOME/.cache}"
mkdir -p "$CACHE_DIR"

if [[ "$BACKGROUND" == "1" ]]; then
  LOG_FILE="$CACHE_DIR/mml-team.log"
  setsid nohup bash "$0" >>"$LOG_FILE" 2>&1 < /dev/null &
  disown || true
  exit 0
fi

# Only one tools/team.sh may build the team at a time. A rapid `/clear` can fire the SessionStart
# hook more than once, each forking a background run of this same script; without this, two of
# them could both reach step 2 and race to close/recreate the same panes. Take a non-blocking
# flock on a lock file next to the state file: the loser logs and exits 0 rather than racing the
# winner. The fd stays open (and the lock held) for the rest of this process's life.
LOCK_FILE="$CACHE_DIR/mml-team.lock"
exec {LOCK_FD}>"$LOCK_FILE"
if ! flock -n "$LOCK_FD"; then
  log "another tools/team.sh run already holds the lock; exiting (lost the race, e.g. rapid /clear)"
  exit 0
fi

CWD="${CLAUDE_PROJECT_DIR:-$(pwd)}"
AGENT_TIMEOUT_MS=60000
PROMPT_TIMEOUT_MS=120000
RENAME_ATTEMPTS=5
RENAME_SLEEP=1
REVIEWER_START_ATTEMPTS=3

# Panes we created this run (pane_id) and, across runs, every pane we've ever created (role
# pane_id terminal_id, one per line) so a later run can find one whose agent died and left a
# nameless bare shell behind (see docs/team.md, "Orphan pane cleanup").
STATE_FILE="$CACHE_DIR/mml-team.panes"
created_pane_ids=()
setup_ok=0

die() {
  log "FAILED: $*"
  exit 1
}

# EXIT trap: if we die (or the shell exits some other nonzero way) after step 3 has started
# creating panes, close whatever this run created rather than leaving it orphaned for the next
# run to clean up by name (it won't have a name yet if the agent start itself is what failed).
# A no-op before step 3 (created_pane_ids is still empty) and after a successful run (setup_ok=1).
# Per review finding P1: a saved pane_id is not enough evidence on its own -- if Herdr restarted
# during setup, that id could now denote an unrelated (or even our own) pane, so re-check pane_id
# AND terminal_id against a fresh `herdr pane get` immediately before each close, exactly like
# step 2b does for panes recorded in STATE_FILE. If that identity lookup itself fails, leave the
# pane alone rather than risk closing the wrong one.
cleanup_on_failure() {
  local ec=$?
  [[ "$setup_ok" == "1" ]] && return
  [[ "${#created_pane_ids[@]}" -eq 0 ]] && return
  log "cleanup: run failed (exit $ec) after creating ${#created_pane_ids[@]} pane(s); revalidating identity before closing"
  local entry pid tid get_out get_ec code live_tid
  for entry in "${created_pane_ids[@]}"; do
    pid="${entry%% *}"
    tid="${entry#* }"
    if [[ "$pid" == "${HERDR_PANE_ID:-}" ]]; then
      log "cleanup: skipping our own pane $pid"
      continue
    fi
    get_ec=0
    get_out="$(herdr pane get "$pid" 2>&1)" || get_ec=$?
    if [[ "$get_ec" -ne 0 ]]; then
      code="$(printf '%s' "$get_out" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
      if [[ "$code" == "pane_not_found" ]]; then
        log "cleanup: pane $pid no longer exists; nothing to close"
      else
        log "cleanup: WARN identity lookup for $pid failed ($get_out); leaving it alone"
      fi
      continue
    fi
    live_tid="$(printf '%s' "$get_out" | jq -r '.result.pane.terminal_id // empty' 2>/dev/null)" || live_tid=""
    if [[ -z "$live_tid" || "$live_tid" != "$tid" ]]; then
      log "cleanup: pane $pid's live terminal ($live_tid) no longer matches what we created ($tid); leaving it alone"
      continue
    fi
    if herdr pane close "$pid" >/dev/null 2>&1; then
      log "cleanup: closed $pid"
    else
      log "cleanup: WARN could not close $pid"
    fi
  done
}
trap cleanup_on_failure EXIT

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
# invoked from the SessionStart hook, so retry briefly; a failure here is non-fatal, since the rename
# can also race Herdr's own SessionStart session report and report success while the name doesn't
# actually stick -- step 7 re-checks and re-applies it once the rest of setup is done.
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
declare -A closed_pane_ids=()
list_json="$(run_herdr herdr agent list)" || die "herdr agent list"
for name in mml-coder mml-reviewer; do
  pane_id="$(printf '%s' "$list_json" | jq -r --arg n "$name" '[.result.agents[]? | select(.name == $n) | .pane_id] | first // empty')"
  if [[ -n "$pane_id" ]]; then
    log "closing existing $name pane $pane_id"
    run_herdr herdr pane close "$pane_id" >/dev/null || die "herdr pane close $pane_id ($name)"
    closed_pane_ids["$pane_id"]=1
  else
    log "no existing $name agent"
  fi
done

# Step 2b: close orphans the name-based pass above can't see. If a worker's agent process exited
# (e.g. Codex self-updating and quitting), its pane survives as a nameless bare shell forever --
# `herdr agent list` no longer knows about it. We recorded pane_id+terminal_id for every pane we
# created in STATE_FILE; a live pane matching BOTH is safe to close (pane_ids can be reused after
# a Herdr restart, so pane_id alone isn't enough evidence it's the same pane), as long as it isn't
# our own pane and wasn't already closed above.
if [[ -s "$STATE_FILE" ]]; then
  log "checking $STATE_FILE for orphaned panes from previous runs"
  live_panes_json="$(run_herdr herdr pane list)" || die "herdr pane list"
  while IFS=' ' read -r old_role old_pane_id old_terminal_id; do
    [[ -n "$old_pane_id" ]] || continue
    [[ -n "${closed_pane_ids[$old_pane_id]:-}" ]] && continue
    [[ "$old_pane_id" == "${HERDR_PANE_ID:-}" ]] && continue
    live_terminal_id="$(printf '%s' "$live_panes_json" | jq -r --arg p "$old_pane_id" \
      '[.result.panes[]? | select(.pane_id == $p) | .terminal_id] | first // empty')"
    if [[ -n "$live_terminal_id" && "$live_terminal_id" == "$old_terminal_id" ]]; then
      log "closing orphaned $old_role pane $old_pane_id (terminal $old_terminal_id) from a previous run"
      run_herdr herdr pane close "$old_pane_id" >/dev/null || die "herdr pane close $old_pane_id (orphan $old_role)"
      closed_pane_ids["$old_pane_id"]=1
    fi
  done < "$STATE_FILE"
else
  log "no $STATE_FILE yet (first run, or nothing recorded)"
fi

# Truncate now: step 3 below appends this run's own panes fresh as it creates them.
: > "$STATE_FILE"

# Step 3: create the coder pane (right of us) and the reviewer pane (below the coder). MML_ROLE is
# only a fast-path hint for a worker that still has it (see should_run() above); pane name is what
# actually matters, and workers no longer need MML_ORCHESTRATOR since tools/wake.sh is gone.
log "splitting pane right of orchestrator for coder"
coder_split_json="$(run_herdr herdr pane split --pane "$HERDR_PANE_ID" --direction right --cwd "$CWD" --env MML_ROLE=coder --no-focus)" \
  || die "herdr pane split (coder)"
coder_pane="$(printf '%s' "$coder_split_json" | jq -r '.result.pane.pane_id // empty')"
[[ -n "$coder_pane" ]] || die "could not parse coder pane_id from: $coder_split_json"
coder_terminal="$(printf '%s' "$coder_split_json" | jq -r '.result.pane.terminal_id // empty')"
[[ -n "$coder_terminal" ]] || die "could not parse coder terminal_id from: $coder_split_json"
created_pane_ids+=("$coder_pane $coder_terminal")
printf '%s %s %s\n' mml-coder "$coder_pane" "$coder_terminal" >> "$STATE_FILE"
log "coder pane: $coder_pane (terminal $coder_terminal)"

log "splitting pane down from coder for reviewer"
reviewer_split_json="$(run_herdr herdr pane split --pane "$coder_pane" --direction down --cwd "$CWD" --env MML_ROLE=reviewer --no-focus)" \
  || die "herdr pane split (reviewer)"
reviewer_pane="$(printf '%s' "$reviewer_split_json" | jq -r '.result.pane.pane_id // empty')"
[[ -n "$reviewer_pane" ]] || die "could not parse reviewer pane_id from: $reviewer_split_json"
reviewer_terminal="$(printf '%s' "$reviewer_split_json" | jq -r '.result.pane.terminal_id // empty')"
[[ -n "$reviewer_terminal" ]] || die "could not parse reviewer terminal_id from: $reviewer_split_json"
created_pane_ids+=("$reviewer_pane $reviewer_terminal")
printf '%s %s %s\n' mml-reviewer "$reviewer_pane" "$reviewer_terminal" >> "$STATE_FILE"
log "reviewer pane: $reviewer_pane (terminal $reviewer_terminal)"

# Step 4: start both agents.
log "starting mml-coder agent"
run_herdr herdr agent start mml-coder --kind claude --pane "$coder_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
  --model claude-sonnet-5-5 --effort high -n "MML Coder" --remote-control "MML Coder" >/dev/null \
  || die "herdr agent start mml-coder"
log "mml-coder ready"

# Codex can self-update at startup ("Update ran successfully! Please restart Codex.") and exit
# right after, before or during our own agent start / rename calls. start_reviewer_agent() is
# reused by both step 4 and step 5's retry so a self-update caught at either point is handled the
# same way: restart the agent in the same pane.
start_reviewer_agent() {
  herdr agent start mml-reviewer --kind codex --pane "$reviewer_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
    -m gpt-6-astra -c model_reasoning_effort=medium -c service_tier=default --disable fast_mode
}

# Narrow retries: only for two specific, well-understood failures, never for arbitrary errors, which
# still die immediately:
#  * agent_not_running -- the codex process we just tried to talk to isn't there any more.
#  * agent_name_taken, but only when the holder is exactly the reviewer pane this run created -- the
#    dead codex's registration briefly outlives its process (herdr reports it Idle, so `agent start`
#    into the very same pane is refused with "agent name mml-reviewer is already used").
is_agent_not_running_error() {
  local code
  code="$(printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
  [[ "$code" == "agent_not_running" ]]
}

is_agent_name_taken_error() {
  local code
  code="$(printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
  [[ "$code" == "agent_name_taken" ]]
}

# Succeeds only if the live registry shows mml-reviewer held by exactly the pane this run created:
# pane_id AND terminal_id must both match reviewer_pane/reviewer_terminal (a pane_id alone could
# denote a different pane after a Herdr restart), and it must be the only holder. Any failed or
# unparseable lookup counts as "not ours" -- ambiguity must never clear somebody else's name.
reviewer_name_held_by_our_pane() {
  local list holders
  list="$(herdr agent list 2>/dev/null)" || return 1
  holders="$(printf '%s' "$list" | jq -r --arg p "$reviewer_pane" --arg t "$reviewer_terminal" \
    '[.result.agents[]? | select(.name == "mml-reviewer")]
     | if length == 1 and .[0].pane_id == $p and .[0].terminal_id == $t then "ours" else "other" end' \
    2>/dev/null)" || return 1
  [[ "$holders" == "ours" ]]
}

# Frees the stale name with `herdr agent rename <pane_id> --clear`, addressed by our own pane id (not
# by name, which could resolve to someone else). Narrowest mechanism herdr offers: it touches only
# this pane's registration, leaving the pane, its terminal and its shell alone. Ruled out:
# `pane release-agent` (needs hook --source/--agent lifecycle labels and releases authority over the
# whole pane's agent state, far wider than a name) and closing/recreating the pane (would change the
# terminal id the state file and cleanup trap rely on).
clear_stale_reviewer_name() {
  herdr agent rename "$reviewer_pane" --clear >/dev/null
}

# Bounded, narrow-retry wrapper around start_reviewer_agent(): retries up to
# REVIEWER_START_ATTEMPTS total attempts, but only when the failure is agent_not_running (a Codex
# self-update) or agent_name_taken held by our own reviewer pane (its stale registration, cleared
# first); any other error, a name held by any other pane, or exhausting the attempts, dies
# immediately (per review finding P2, this must never be reduced to a warning). Shared by step 4
# (initial start) and step 5's /rename recovery, since mml-reviewer can also die between the two.
ensure_reviewer_started() {
  local attempt err err_file
  for attempt in $(seq 1 "$REVIEWER_START_ATTEMPTS"); do
    err_file="$(mktemp)"
    if start_reviewer_agent >/dev/null 2>"$err_file"; then
      rm -f "$err_file"
      return 0
    fi
    err="$(cat "$err_file")"
    rm -f "$err_file"
    if is_agent_not_running_error "$err" && [[ "$attempt" -lt "$REVIEWER_START_ATTEMPTS" ]]; then
      log "mml-reviewer process exited before it could start (likely a Codex self-update); retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      continue
    fi
    if is_agent_name_taken_error "$err" && [[ "$attempt" -lt "$REVIEWER_START_ATTEMPTS" ]] \
        && reviewer_name_held_by_our_pane; then
      log "mml-reviewer name still held by our own dead pane $reviewer_pane (terminal $reviewer_terminal); clearing it and retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      clear_stale_reviewer_name || die "herdr agent rename $reviewer_pane --clear (stale mml-reviewer name)"
      continue
    fi
    die "herdr agent start mml-reviewer: $err"
  done
}

log "starting mml-reviewer agent"
ensure_reviewer_started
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
rename_ok=0
rename_err=""
for attempt in $(seq 1 "$REVIEWER_START_ATTEMPTS"); do
  rename_err_file="$(mktemp)"
  if herdr agent prompt mml-reviewer "/rename MML Reviewer" --wait --timeout "$PROMPT_TIMEOUT_MS" \
      >/dev/null 2>"$rename_err_file"; then
    rename_ok=1
    rm -f "$rename_err_file"
    break
  fi
  rename_err="$(cat "$rename_err_file")"
  rm -f "$rename_err_file"
  if is_stalled_error "$rename_err"; then
    log "note: /rename stalled as expected for a slash command"
    rename_ok=1
    break
  fi
  if is_agent_not_running_error "$rename_err" && [[ "$attempt" -lt "$REVIEWER_START_ATTEMPTS" ]]; then
    log "mml-reviewer process exited before /rename could run (likely a Codex self-update); restarting and retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
    # Per review finding P2: reuse the same bounded, narrow helper as step 4 -- it retries only on
    # agent_not_running and dies immediately on any other error, so a restart failure here (e.g.
    # permission or connection errors) can no longer be swallowed into a warning and retried anyway.
    ensure_reviewer_started
    continue
  fi
  break
done
[[ "$rename_ok" == "1" ]] || die "herdr agent prompt mml-reviewer (/rename): $rename_err"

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

# Step 7: re-apply our own rename in case step 1's rename raced Herdr's own SessionStart session
# report and reported success without actually sticking. Check the current name and log whether it
# had actually held.
if [[ -n "${HERDR_PANE_ID:-}" ]]; then
  if ! current_name="$(get_own_name)"; then
    log "WARN: could not confirm orchestrator pane name (herdr lookup failed); re-applying anyway"
    current_name=""
  fi
  if [[ "$current_name" == "mml-orchestrator" ]]; then
    log "orchestrator name still intact (mml-orchestrator)"
  else
    log "orchestrator name was lost (was: '${current_name:-<empty>}'); re-applying"
    if reapply_err="$(herdr agent rename "$HERDR_PANE_ID" mml-orchestrator 2>&1)"; then
      log "orchestrator name re-applied"
    else
      log "WARN: could not re-apply orchestrator name (non-fatal): $reapply_err"
    fi
  fi
fi

setup_ok=1
log "team setup complete: orchestrator=${HERDR_PANE_ID:-<unset>} coder=$coder_pane reviewer=$reviewer_pane"
