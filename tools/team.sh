#!/usr/bin/env bash
# (Re)creates the Herdr agent team: mml-orchestrator (this pane), mml-coder, mml-reviewer. A fourth,
# hand-launched pane, mml-automater, is never created or closed here; when it sits in our tab the four
# panes are laid out as an equal 2x2 grid (orchestrator | coder over automater | reviewer).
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

# A Herdr restart restores pane names (mml-coder, mml-reviewer, mml-automater) but not per-pane env,
# so a worker pane can come back with MML_ROLE unset (the automater's MML_TEAM=0 is lost the same
# way); pane name is the authoritative check, MML_ROLE only a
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
  [[ "$name" == "mml-coder" || "$name" == "mml-reviewer" || "$name" == "mml-automater" ]] && return 1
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

# Succeeds only if pane $1's current agent is positively NOT mml-automater: the user's fourth pane
# must never be closed, whatever pane_id/terminal_id a recorded entry carries. Fails closed: identity
# must be positively established, by either the documented `agent_not_found` error (a bare, nameless
# shell) or a well-formed success whose `.result.agent` object has a `name` field (a string, or an
# explicit null for an unnamed agent) that isn't mml-automater. Missing fields, invalid JSON and any
# other failed lookup all count as "might be", so callers leave the pane alone.
pane_is_not_automater() {
  local out ec=0 code name
  out="$(herdr agent get "$1" 2>&1)" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    code="$(printf '%s' "$out" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
    [[ "$code" == "agent_not_found" ]] && return 0
    return 1
  fi
  name="$(printf '%s' "$out" | jq -er '.result.agent
    | if type == "object" and has("name") and ((.name | type) == "string" or .name == null)
      then (.name // "") else error("no agent identity") end' 2>/dev/null)" || return 1
  [[ "$name" != "mml-automater" ]]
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
    if ! pane_is_not_automater "$pid"; then
      log "cleanup: pane $pid is (or might be) mml-automater; never closing it"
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
# our own pane, isn't the user's mml-automater and wasn't already closed above.
if [[ -s "$STATE_FILE" ]]; then
  log "checking $STATE_FILE for orphaned panes from previous runs"
  live_panes_json="$(run_herdr herdr pane list)" || die "herdr pane list"
  while IFS=' ' read -r old_role old_pane_id old_terminal_id; do
    [[ -n "$old_pane_id" ]] || continue
    [[ -n "${closed_pane_ids[$old_pane_id]:-}" ]] && continue
    [[ "$old_pane_id" == "${HERDR_PANE_ID:-}" ]] && continue
    if ! pane_is_not_automater "$old_pane_id"; then
      log "WARN: recorded $old_role pane $old_pane_id is (or might be) mml-automater; never closing it"
      continue
    fi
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

# Step 2c: look for the user's hand-launched mml-automater. "Present" means it resolves to a live
# pane in the same tab as us; absent (the normal 3-pane case) or any failed/ambiguous lookup falls
# back to the 3-pane layout. Never an error, and we never touch that pane beyond splitting beside it.
automater_pane=""
find_automater() {
  local own_json own_tab auto_json n auto_pane auto_json_pane auto_tab
  own_json="$(herdr pane get "$HERDR_PANE_ID" 2>/dev/null)" || { log "automater lookup: could not read our own pane; using the 3-pane layout"; return 0; }
  own_tab="$(printf '%s' "$own_json" | jq -r '.result.pane.tab_id // empty' 2>/dev/null)" || own_tab=""
  [[ -n "$own_tab" ]] || { log "automater lookup: our own pane has no tab_id; using the 3-pane layout"; return 0; }
  n="$(printf '%s' "$list_json" | jq -r '[.result.agents[]? | select(.name == "mml-automater")] | length' 2>/dev/null)" \
    || { log "automater lookup: could not parse the agent list; using the 3-pane layout"; return 0; }
  if [[ "$n" == "0" ]]; then
    log "no mml-automater agent; using the 3-pane layout"
    return 0
  fi
  if [[ "$n" != "1" ]]; then
    log "WARN: $n agents named mml-automater (ambiguous); using the 3-pane layout"
    return 0
  fi
  auto_pane="$(printf '%s' "$list_json" | jq -r '[.result.agents[]? | select(.name == "mml-automater") | .pane_id] | first // empty')"
  [[ -n "$auto_pane" && "$auto_pane" != "$HERDR_PANE_ID" ]] || { log "automater lookup: unusable pane '$auto_pane'; using the 3-pane layout"; return 0; }
  auto_json="$(herdr pane get "$auto_pane" 2>/dev/null)" || { log "WARN: could not read mml-automater pane $auto_pane; using the 3-pane layout"; return 0; }
  auto_json_pane="$(printf '%s' "$auto_json" | jq -r '.result.pane.pane_id // empty' 2>/dev/null)" || auto_json_pane=""
  auto_tab="$(printf '%s' "$auto_json" | jq -r '.result.pane.tab_id // empty' 2>/dev/null)" || auto_tab=""
  if [[ "$auto_json_pane" != "$auto_pane" || -z "$auto_tab" ]]; then
    log "WARN: mml-automater pane lookup was inconsistent; using the 3-pane layout"
    return 0
  fi
  if [[ "$auto_tab" != "$own_tab" ]]; then
    log "mml-automater ($auto_pane) is in tab $auto_tab, not ours ($own_tab); using the 3-pane layout"
    return 0
  fi
  automater_pane="$auto_pane"
  log "mml-automater found in our tab ($own_tab): pane $automater_pane; using the 2x2 layout"
}
find_automater

# Layout is cosmetic: nothing below may be fatal. Warns (does not rearrange) if the automater is in
# the tab but not directly below the orchestrator, which is what the 2x2 grid assumes.
check_automater_below() {
  local layout below
  layout="$(herdr pane layout --pane "$HERDR_PANE_ID" 2>/dev/null)" || { log "WARN: could not read the pane layout; skipping the automater position check"; return 0; }
  below="$(printf '%s' "$layout" | jq -r --arg o "$HERDR_PANE_ID" --arg a "$automater_pane" '
    ([.result.layout.panes[]? | select(.pane_id == $o) | .rect] | first) as $or
    | ([.result.layout.panes[]? | select(.pane_id == $a) | .rect] | first) as $ar
    | if $or == null or $ar == null then "unknown"
      elif $ar.x == $or.x and $ar.y >= ($or.y + $or.height) then "yes" else "no" end' 2>/dev/null)" || below="unknown"
  if [[ "$below" == "no" ]]; then
    log "WARN: mml-automater is not directly below the orchestrator (unexpected layout); not rearranging, placing the reviewer beside the automater anyway"
  fi
}

# After the splits: every split's stored ratio should be 0.5 (tolerance for integer cell rounding).
# Fix one off split per pass with `pane resize` on the pane at that split's origin, moving its edge
# by the ratio difference, then re-read; give up with a WARN after a few passes or on any error.
LAYOUT_TOLERANCE=0.02
LAYOUT_PASSES=3
equalise_layout() {
  local pass layout bad id pane dir amount ec
  for pass in $(seq 1 "$LAYOUT_PASSES"); do
    layout="$(herdr pane layout --pane "$HERDR_PANE_ID" 2>/dev/null)" || { log "WARN: could not read the pane layout to equalise it"; return 0; }
    bad="$(printf '%s' "$layout" | jq -r --argjson tol "$LAYOUT_TOLERANCE" '
      .result.layout as $l
      | [$l.splits[]? | select((if .ratio > 0.5 then .ratio - 0.5 else 0.5 - .ratio end) > $tol)] | first // empty
      | . as $s
      | ([$l.panes[]? | select(.rect.x == $s.rect.x and .rect.y == $s.rect.y) | .pane_id] | first // "") as $p
      | (0.5 - $s.ratio) as $d
      | ($d | if . < 0 then -. else . end) as $amt
      | (if $s.direction == "right" then (if $d > 0 then "right" else "left" end)
         else (if $d > 0 then "down" else "up" end) end) as $dir
      | [$s.id, $p, $dir, ($amt | tostring)] | join("|")' 2>/dev/null)" || { log "WARN: could not parse the pane layout"; return 0; }
    if [[ -z "$bad" ]]; then
      [[ "$pass" -gt 1 ]] && log "layout: all split ratios are 0.5 now"
      return 0
    fi
    # '|' is not IFS whitespace, so an empty pane field survives the read (a tab would collapse it)
    IFS='|' read -r id pane dir amount <<< "$bad"
    if [[ -z "$pane" ]]; then
      log "WARN: layout: split $id is off 0.5 but no pane sits at its origin; leaving it"
      return 0
    fi
    log "layout: split $id ratio is off 0.5; resizing pane $pane $dir by $amount"
    ec=0
    herdr pane resize --pane "$pane" --direction "$dir" --amount "$amount" >/dev/null 2>&1 || ec=$?
    if [[ "$ec" -ne 0 ]]; then
      log "WARN: layout: herdr pane resize failed (exit $ec); leaving the layout as is"
      return 0
    fi
  done
  layout="$(herdr pane layout --pane "$HERDR_PANE_ID" 2>/dev/null)" || return 0
  if [[ -n "$(printf '%s' "$layout" | jq -r --argjson tol "$LAYOUT_TOLERANCE" \
      '[.result.layout.splits[]? | select((if .ratio > 0.5 then .ratio - 0.5 else 0.5 - .ratio end) > $tol)] | first | .id // empty' 2>/dev/null)" ]]; then
    log "WARN: layout: split ratios are still not 0.5 after $LAYOUT_PASSES passes; carrying on"
  fi
}

# Step 3: create the coder pane (right of us) and the reviewer pane: beside the automater when it is
# in our tab (a 2x2 grid), else below the coder (the 3-pane layout). MML_ROLE is only a fast-path
# hint for a worker that still has it (see should_run() above); pane name is what actually matters,
# and workers no longer need MML_ORCHESTRATOR since tools/wake.sh is gone.
coder_split_args=(--pane "$HERDR_PANE_ID" --direction right)
if [[ -n "$automater_pane" ]]; then
  check_automater_below
  coder_split_args+=(--ratio 0.5)
fi
log "splitting pane right of orchestrator for coder"
coder_split_json="$(run_herdr herdr pane split "${coder_split_args[@]}" --cwd "$CWD" --env MML_ROLE=coder --no-focus)" \
  || die "herdr pane split (coder)"
coder_pane="$(printf '%s' "$coder_split_json" | jq -r '.result.pane.pane_id // empty')"
[[ -n "$coder_pane" ]] || die "could not parse coder pane_id from: $coder_split_json"
coder_terminal="$(printf '%s' "$coder_split_json" | jq -r '.result.pane.terminal_id // empty')"
[[ -n "$coder_terminal" ]] || die "could not parse coder terminal_id from: $coder_split_json"
created_pane_ids+=("$coder_pane $coder_terminal")
printf '%s %s %s\n' mml-coder "$coder_pane" "$coder_terminal" >> "$STATE_FILE"
log "coder pane: $coder_pane (terminal $coder_terminal)"

if [[ -n "$automater_pane" ]]; then
  log "splitting pane right of mml-automater ($automater_pane) for reviewer"
  reviewer_split_args=(--pane "$automater_pane" --direction right --ratio 0.5)
else
  log "splitting pane down from coder for reviewer"
  reviewer_split_args=(--pane "$coder_pane" --direction down)
fi
reviewer_split_json="$(run_herdr herdr pane split "${reviewer_split_args[@]}" --cwd "$CWD" --env MML_ROLE=reviewer --no-focus)" \
  || die "herdr pane split (reviewer)"
reviewer_pane="$(printf '%s' "$reviewer_split_json" | jq -r '.result.pane.pane_id // empty')"
[[ -n "$reviewer_pane" ]] || die "could not parse reviewer pane_id from: $reviewer_split_json"
reviewer_terminal="$(printf '%s' "$reviewer_split_json" | jq -r '.result.pane.terminal_id // empty')"
[[ -n "$reviewer_terminal" ]] || die "could not parse reviewer terminal_id from: $reviewer_split_json"
created_pane_ids+=("$reviewer_pane $reviewer_terminal")
printf '%s %s %s\n' mml-reviewer "$reviewer_pane" "$reviewer_terminal" >> "$STATE_FILE"
log "reviewer pane: $reviewer_pane (terminal $reviewer_terminal)"

[[ -z "$automater_pane" ]] || equalise_layout

# Step 4: start both agents.
log "starting mml-coder agent"
run_herdr herdr agent start mml-coder --kind claude --pane "$coder_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
  --model claude-sonnet-5-5 --effort high -n "MML Coder" --remote-control "MML Coder" >/dev/null \
  || die "herdr agent start mml-coder"
log "mml-coder ready"

# Codex can self-update at startup ("Update ran successfully! Please restart Codex.") and exit
# right after, before or during our own agent start / rename / brief calls. start_reviewer_agent() is
# reused by every retry (start, /rename, brief) so a self-update caught at any point is handled the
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
# immediately (per review finding P2, this must never be reduced to a warning). Shared by the
# initial start, the /rename recovery and the brief recovery (bring_up_reviewer), since mml-reviewer
# can die between any two of them.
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

# Codex has no --name flag, so it is renamed via a slash command. Slash commands don't enter the
# "working" state, so --wait reports agent_prompt_stalled here; that specific error is expected, not a
# failure, but any other error (missing agent, timeout, connection) must still be fatal.
is_stalled_error() {
  local code
  code="$(printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
  [[ "$code" == "agent_prompt_stalled" ]]
}

# agent_not_found from `agent prompt mml-reviewer`: nothing is registered under that name (the dead
# Codex's registration is already gone). Only ever retried after reviewer_pane_is_vacant().
is_agent_not_found_error() {
  local code
  code="$(printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null)" || code=""
  [[ "$code" == "agent_not_found" ]]
}

# Succeeds only if reviewer_pane still exists with the terminal_id this run recorded for it (a pane_id
# alone could denote a different pane after a Herdr restart). A failed or unparseable lookup is "no".
reviewer_pane_is_ours() {
  local out ids
  out="$(herdr pane get "$reviewer_pane" 2>/dev/null)" || return 1
  ids="$(printf '%s' "$out" | jq -er '.result.pane
    | if type == "object" and (.pane_id | type) == "string" and .pane_id != ""
        and (.terminal_id | type) == "string" and .terminal_id != ""
      then "\(.pane_id) \(.terminal_id)" else error("malformed pane") end' 2>/dev/null)" || return 1
  [[ "$ids" == "$reviewer_pane $reviewer_terminal" ]]
}

# Succeeds only if our reviewer pane is intact AND `herdr agent list` positively shows no live agent
# at all: nobody holds the name mml-reviewer (anywhere) and nothing is registered on our pane. That is
# the one state in which agent_not_found means "the Codex we started has gone" and a restart in the same
# pane cannot collide with anything. Any other state (the name held by another pane, an agent on our
# pane, our pane gone, a failed lookup) is ambiguous: it blocks, it never defaults through.
reviewer_pane_is_vacant() {
  local list n
  reviewer_pane_is_ours || return 1
  list="$(herdr agent list 2>/dev/null)" || return 1
  # Every entry must be an object with a nonempty string pane_id and a name that is absent (herdr omits
  # it for an unnamed agent) or a string; anything else makes the whole lookup ambiguous (jq treats
  # missing fields and fields of null as null, which would silently read as "not ours").
  n="$(printf '%s' "$list" | jq -er --arg p "$reviewer_pane" '
    .result.agents
    | if type == "array"
          and all(.[]; type == "object"
                       and (.pane_id | type) == "string" and .pane_id != ""
                       and (if has("name") then (.name | type) == "string" else true end))
      then [.[] | select(.name == "mml-reviewer" or .pane_id == $p)] | length
      else error("malformed agents") end' 2>/dev/null)" || return 1
  [[ "$n" == "0" ]]
}

# Whether a failed reviewer brief may be retried by restarting Codex in our own pane:
#  * agent_not_running -- the process is gone but its registration lingers; our pane must be intact
#    (the restart itself deals with a lingering name via ensure_reviewer_started).
#  * agent_not_found -- the registration is gone too; our pane must be intact and vacant, and the name
#    unheld (the incident of 2026-10-01: Codex self-updated and exited between /rename and the brief).
# Anything else is not retried.
reviewer_brief_failure_is_recoverable() {
  if is_agent_not_running_error "$1"; then
    reviewer_pane_is_ours && return 0
    log "mml-reviewer brief: agent_not_running but pane $reviewer_pane is not confirmed to be ours; not retrying"
    return 1
  fi
  if is_agent_not_found_error "$1"; then
    reviewer_pane_is_vacant && return 0
    log "mml-reviewer brief: agent_not_found but the name or pane $reviewer_pane is not confirmed unheld and ours; not retrying"
    return 1
  fi
  return 1
}

# Renames the (already started) reviewer via /rename. A self-update can still kill Codex before the
# rename runs; retry through ensure_reviewer_started (bounded, narrow). Dies if it cannot be done.
rename_reviewer() {
  local attempt rename_ok=0 rename_err="" rename_err_file
  log "renaming mml-reviewer via /rename"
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
}

# Steps 4 + 5 for the reviewer: start Codex in our pane, then rename it. Run once at setup and again
# by brief_reviewer() when Codex exits between the rename and the brief.
bring_up_reviewer() {
  log "starting mml-reviewer agent"
  ensure_reviewer_started
  log "mml-reviewer ready"
  rename_reviewer
}

# Step 6, reviewer half: the brief shares the bounded retry (REVIEWER_START_ATTEMPTS total brief
# attempts). On a recoverable failure the whole start + /rename is redone in the same pane, then the
# brief is sent again; any other error, or running out of attempts, dies.
brief_reviewer() {
  local attempt err err_file
  for attempt in $(seq 1 "$REVIEWER_START_ATTEMPTS"); do
    log "sending brief to mml-reviewer"
    err_file="$(mktemp)"
    if herdr agent prompt mml-reviewer "Read docs/team.md, section 'Reviewer brief', and follow it; reply 'ready'." \
        --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null 2>"$err_file"; then
      rm -f "$err_file"
      return 0
    fi
    err="$(cat "$err_file")"
    rm -f "$err_file"
    log "herdr error (herdr agent prompt mml-reviewer (brief)): $err"
    if [[ "$attempt" -lt "$REVIEWER_START_ATTEMPTS" ]] && reviewer_brief_failure_is_recoverable "$err"; then
      log "mml-reviewer exited before its brief (likely a Codex self-update); restarting it in pane $reviewer_pane and retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      bring_up_reviewer
      continue
    fi
    die "herdr agent prompt mml-reviewer (brief): $err"
  done
}

bring_up_reviewer

# Step 6: brief both workers.
log "sending brief to mml-coder"
run_herdr herdr agent prompt mml-coder "Read docs/team.md, section 'Coder brief', and follow it; reply 'ready'." \
  --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null \
  || die "herdr agent prompt mml-coder (brief)"
log "mml-coder briefed"

brief_reviewer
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
