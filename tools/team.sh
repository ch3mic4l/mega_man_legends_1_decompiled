#!/usr/bin/env bash
# (Re)creates the Herdr agent team: mml-orchestrator (this pane), mml-coder, mml-coder2 (a second coder
# in the ~/MML1-decomp worktree), mml-coder3 (a third, PC-port coder in the ~/MML1-lane3 worktree),
# mml-coder4 (a fourth, in the ~/MML1-lane4 worktree), mml-reviewer, mml-reviewer2 and mml-reviewer3 (more
# Codex reviewers). A hand-launched pane, mml-automater, is never created or closed here; when it sits in
# our tab it is parked in a temporary tab while the worker columns are split off, then put back below
# the orchestrator. (An automater that lost its agent name, an unnamed agent pane in our tab titled exactly
# "MML Automater", is given the name back first.) Every pane ends up the same size: one column per lane,
# the lane's coder with its reviewer directly below, and every column (the orchestrator's too) has the same
# width:
#   orchestrator | coder    | coder2    | coder3    | (coder4, alone, when enabled)
#   automater    | reviewer | reviewer2 | reviewer3 |
# (no automater: the orchestrator alone in its column; a missing member leaves its partner alone in the
# column, full height; a lane with neither member is dropped.)
# No-op unless HERDR_ENV=1, MML_ROLE is unset (i.e. we ARE the orchestrator) and MML_TEAM != 0.
# MML_CODER2=0 leaves coder2 out; MML_CODER2_DIR is its worktree (default $HOME/MML1-decomp).
# MML_CODER3=0 leaves coder3 out; MML_CODER3_DIR is its worktree (default $HOME/MML1-lane3).
# MML_CODER4=0 leaves coder4 out; MML_CODER4_DIR is its worktree (default $HOME/MML1-lane4).
# MML_REVIEWER2=0 / MML_REVIEWER3=0 leave reviewer2 / reviewer3 out (started like the reviewer, but their
# failure is not fatal). Every worker pane is closed and recreated fresh on each run.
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

# Agent names. MML_TEAM_PREFIX is a test seam (tests/test_team_sh.py, throwaway-workspace runs): another
# prefix keeps a test run from finding, closing or renaming the live team's agents by name.
TEAM_PREFIX="${MML_TEAM_PREFIX:-mml}"
ORCH_NAME="$TEAM_PREFIX-orchestrator"
CODER_NAME="$TEAM_PREFIX-coder"
CODER2_NAME="$TEAM_PREFIX-coder2"
CODER3_NAME="$TEAM_PREFIX-coder3"
CODER4_NAME="$TEAM_PREFIX-coder4"
REVIEWER_NAME="$TEAM_PREFIX-reviewer"
REVIEWER2_NAME="$TEAM_PREFIX-reviewer2"
REVIEWER3_NAME="$TEAM_PREFIX-reviewer3"
AUTOMATER_NAME="$TEAM_PREFIX-automater"

# A Herdr restart restores pane names (mml-coder*, mml-reviewer*, mml-automater) but not per-pane env,
# so a worker pane can come back with MML_ROLE unset (the automater's MML_TEAM=0 is lost the same
# way); pane name is the authoritative check, MML_ROLE only a
# fast-path hint. Per review finding P1: if the name lookup itself fails (herdr unreachable), that
# must abort should_run(), not fall through to orchestrator mode -- acting as orchestrator is
# destructive (it closes and recreates the whole team), so ambiguity must block, not default through.
# Any coder / reviewer name is refused by pattern, so a future coder5 or reviewer4 pane never runs it.
should_run() {
  [[ "${HERDR_ENV:-}" == "1" ]] || return 1
  [[ -v MML_ROLE ]] && return 1
  local name
  if ! name="$(get_own_name)"; then
    log "should_run: could not confirm our own pane's identity (herdr lookup failed); refusing to run"
    return 1
  fi
  case "$name" in
    mml-coder*|mml-reviewer*|mml-automater) return 1 ;;
    "$TEAM_PREFIX"-coder*|"$TEAM_PREFIX"-reviewer*|"$AUTOMATER_NAME") return 1 ;;
  esac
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
# The state file, lock and log are per prefix, so a run under another prefix (the test seam) can neither read
# nor rewrite the live team's pane records. The default prefix keeps today's names (mml-team.panes, .lock, .log).
FILE_BASE="$CACHE_DIR/$TEAM_PREFIX-team"

if [[ "$BACKGROUND" == "1" ]]; then
  LOG_FILE="$FILE_BASE.log"
  setsid nohup bash "$0" >>"$LOG_FILE" 2>&1 < /dev/null &
  disown || true
  exit 0
fi

# Only one tools/team.sh may build the team at a time. A rapid `/clear` can fire the SessionStart
# hook more than once, each forking a background run of this same script; without this, two of
# them could both reach step 2 and race to close/recreate the same panes. Take a non-blocking
# flock on a lock file next to the state file: the loser logs and exits 0 rather than racing the
# winner. The fd stays open (and the lock held) for the rest of this process's life.
LOCK_FILE="$FILE_BASE.lock"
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
# reviewer2's session title is read back after its /rename (docs/team.md, "Reviewer 2"): up to TITLE_RENAMES
# /rename prompts, each followed by up to TITLE_POLLS reads TITLE_SLEEP seconds apart (the title shows a moment
# after Codex took the command). MML_TEAM_TITLE_SLEEP is the tests' seam.
TITLE_RENAMES=3
TITLE_POLLS=5
TITLE_SLEEP="${MML_TEAM_TITLE_SLEEP:-1}"
CODER2_DIR="${MML_CODER2_DIR:-$HOME/MML1-decomp}"
CODER2_BRANCH=decomp
CODER3_DIR="${MML_CODER3_DIR:-$HOME/MML1-lane3}"
CODER3_BRANCH=lane3
CODER4_DIR="${MML_CODER4_DIR:-$HOME/MML1-lane4}"
CODER4_BRANCH=lane4

# Panes we created this run (pane_id) and, across runs, every pane we've ever created (role
# pane_id terminal_id, one per line) so a later run can find one whose agent died and left a
# nameless bare shell behind (see docs/team.md, "Orphan pane cleanup").
STATE_FILE="$FILE_BASE.panes"
created_pane_ids=()
setup_ok=0

# The automater, parked in a temporary tab of its own while the worker columns are split off (see
# park_automater below). Both are empty unless a park is outstanding: `automater_home_tab` is the tab
# it must go back to (ours), `automater_pane` its pane id there.
automater_pane=""
automater_terminal=""   # its terminal_id, captured before any park: the identity every recovery candidate must match
automater_home_tab=""

# NONFATAL_WORKER is set (inside a subshell) while a worker whose failure the team survives is brought up: its
# failure then ends only that subshell, which the caller turns into a WARN.
NONFATAL_WORKER=""
die() {
  if [[ -n "$NONFATAL_WORKER" ]]; then
    log "WARN: $NONFATAL_WORKER: $* (non-fatal)"
  else
    log "FAILED: $*"
  fi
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
  [[ "$name" != "$AUTOMATER_NAME" && "$name" != "mml-automater" ]]
}

# Runs `herdr pane move ARGS...` and succeeds only if herdr says the pane moved (`changed` true): a refused
# move (changed:false, e.g. reason same_tab) is a failure too, though herdr exits 0 for it. Prints the answer.
herdr_move_pane() {
  local out
  out="$(herdr pane move "$@" 2>&1)" || { printf '%s' "$out"; return 1; }
  printf '%s' "$out"
  [[ "$(printf '%s' "$out" | jq -r '.result.move_result.changed // false' 2>/dev/null)" == "true" ]]
}

# Where the automater is now: prints "<pane_id> <tab_id>" and returns 0 only if a pane is positively identified
# as it: the agent registry's pane for its name, or else the pane id we know, each answering `pane get` with its
# own id, a tab AND the terminal_id captured before the park (a pane id can be reused by another terminal after a
# Herdr restart, so the id alone proves nothing), within AUTOMATER_LOOKUPS tries. Returns 2 when a candidate
# answered with a different terminal and none matched (the unrelated pane must be neither moved nor counted),
# 1 for any other failed or inconsistent lookup.
AUTOMATER_LOOKUPS=3
automater_location() {
  local attempt cand reg got pid tab term mismatch=0 c
  for attempt in $(seq 1 "$AUTOMATER_LOOKUPS"); do
    reg="$(herdr agent get "$AUTOMATER_NAME" 2>/dev/null | jq -r '.result.agent.pane_id // empty' 2>/dev/null)" || reg=""
    for c in "$reg" "$automater_pane"; do
      [[ -n "$c" ]] || continue
      cand="$c"
      if got="$(herdr pane get "$cand" 2>/dev/null)"; then
        pid="$(printf '%s' "$got" | jq -r '.result.pane.pane_id // empty' 2>/dev/null)" || pid=""
        tab="$(printf '%s' "$got" | jq -r '.result.pane.tab_id // empty' 2>/dev/null)" || tab=""
        term="$(printf '%s' "$got" | jq -r '.result.pane.terminal_id // empty' 2>/dev/null)" || term=""
        if [[ "$pid" == "$cand" && -n "$tab" && -n "$term" ]]; then
          if [[ -n "$automater_terminal" && "$term" == "$automater_terminal" ]]; then
            printf '%s %s' "$pid" "$tab"
            return 0
          fi
          mismatch=1
        fi
      fi
    done
    [[ "$attempt" -lt "$AUTOMATER_LOOKUPS" ]] && sleep 1
  done
  [[ "$mismatch" == "1" ]] && return 2
  return 1
}

# Puts a parked automater back in the orchestrator's tab, below the orchestrator (the left column of the
# layout), and clears the pending restoration. A no-op when none is pending, and it never returns nonzero: it
# also runs from the EXIT trap, first, so that any failure of this script returns the user's live session to our
# tab. The obligation (`automater_home_tab`) is recorded before the park is requested and cleared only once the
# pane is positively home: by a confirmed move, or by a lookup showing it in that tab. After
# AUTOMATER_RESTORE_ATTEMPTS failures the automater is left where it is (never closed) and the way back is logged
# loudly, also when its location cannot be confirmed.
AUTOMATER_RESTORE_ATTEMPTS=3
restore_automater() {
  [[ -n "$automater_home_tab" ]] || return 0
  local out attempt loc rc
  for attempt in $(seq 1 "$AUTOMATER_RESTORE_ATTEMPTS"); do
    # every attempt needs a fresh, successful terminal-identity confirmation first: a pane is moved only when
    # it is positively the automater's terminal (a failed lookup is not evidence the saved pane id is still ours)
    loc="$(automater_location)" && rc=0 || rc=$?
    if [[ "$rc" == "2" ]]; then
      automater_lost_terminal
      return 0
    elif [[ "$rc" == "0" ]]; then
      automater_pane="${loc% *}"
      if [[ "${loc#* }" == "$automater_home_tab" ]]; then
        log "$AUTOMATER_NAME is already in tab $automater_home_tab; nothing to put back"
        automater_home_tab=""
        return 0
      fi
      if out="$(herdr_move_pane "$automater_pane" --tab "$automater_home_tab" --target-pane "${HERDR_PANE_ID:-}" \
          --split down --ratio 0.5 --no-focus)"; then
        log "$AUTOMATER_NAME is back in tab $automater_home_tab, below the orchestrator"
        automater_home_tab=""
        return 0
      fi
      log "WARN: moving $AUTOMATER_NAME back to tab $automater_home_tab failed (attempt $attempt/$AUTOMATER_RESTORE_ATTEMPTS): $out"
    else
      log "WARN: could not confirm $AUTOMATER_NAME's terminal before moving it back (attempt $attempt/$AUTOMATER_RESTORE_ATTEMPTS); moving nothing"
    fi
    [[ "$attempt" -lt "$AUTOMATER_RESTORE_ATTEMPTS" ]] && sleep 1
  done
  loc="$(automater_location)" && rc=0 || rc=$?
  if [[ "$rc" == "0" ]]; then
    automater_pane="${loc% *}"
    if [[ "${loc#* }" == "$automater_home_tab" ]]; then
      log "$AUTOMATER_NAME is in tab $automater_home_tab after all; nothing to put back"
      automater_home_tab=""
      return 0
    fi
    log "ERROR: $AUTOMATER_NAME (pane $automater_pane) is STILL PARKED in a tab of its own; it is not closed. Put it back with: herdr pane move $automater_pane --tab $automater_home_tab --target-pane ${HERDR_PANE_ID:-<orchestrator pane>} --split down --ratio 0.5"
  elif [[ "$rc" == "2" ]]; then
    automater_lost_terminal
    return 0
  else
    log "ERROR: $AUTOMATER_NAME may be STILL PARKED: its terminal ($automater_terminal) could not be confirmed, so nothing was moved; it is not closed. Find its pane (herdr agent get $AUTOMATER_NAME, or herdr pane list) and put it back with: herdr pane move <its pane> --tab $automater_home_tab --target-pane ${HERDR_PANE_ID:-<orchestrator pane>} --split down --ratio 0.5"
  fi
  automater_home_tab=""
  return 0
}

# The only pane answering at the automater's known id is a different terminal (the id was reused): it is left
# alone, the restoration is given up, and the way back is logged.
automater_lost_terminal() {
  log "ERROR: pane $automater_pane is no longer $AUTOMATER_NAME's terminal ($automater_terminal; the pane id was reused) and the original could not be located; nothing was moved and the real $AUTOMATER_NAME may be STILL PARKED. Find its pane (herdr agent get $AUTOMATER_NAME, or herdr pane list) and put it back with: herdr pane move <its pane> --tab $automater_home_tab --target-pane ${HERDR_PANE_ID:-<orchestrator pane>} --split down --ratio 0.5"
  automater_home_tab=""
}

# Moves the automater out of our tab into a new tab of its own, so the worker columns can be split off the
# orchestrator as the tab's root split. Only called when the tab holds exactly the orchestrator and the
# automater (automater_parkable). The way back (`automater_home_tab`) is recorded BEFORE the move is requested,
# so that an interrupt or a lost answer cannot leave the automater out without a pending restoration. A failed
# move is reconciled by looking where the automater is: still in our tab clears the obligation, anywhere else (or
# unknown) keeps it for restore_automater.
park_automater() {
  local out new_pane loc rc
  automater_home_tab="$own_tab_id"
  if out="$(herdr_move_pane "$automater_pane" --new-tab --label "$AUTOMATER_NAME (parked by team.sh)" --no-focus)"; then
    new_pane="$(printf '%s' "$out" | jq -r '.result.move_result.pane.pane_id // empty' 2>/dev/null)" || new_pane=""
    [[ -z "$new_pane" ]] || automater_pane="$new_pane"
    log "$AUTOMATER_NAME parked in a temporary tab (pane $automater_pane)"
    return 0
  fi
  log "WARN: could not park $AUTOMATER_NAME ($out); leaving it where it is"
  loc="$(automater_location)" && rc=0 || rc=$?
  if [[ "$rc" == "0" ]]; then
    automater_pane="${loc% *}"
    if [[ "${loc#* }" == "$own_tab_id" ]]; then
      automater_home_tab=""
    else
      log "WARN: $AUTOMATER_NAME is in tab ${loc#* }, not ours: the failed move did move it; it will be put back"
    fi
  elif [[ "$rc" == "2" ]]; then
    automater_lost_terminal
  else
    log "WARN: could not confirm where $AUTOMATER_NAME is after the failed move; it stays marked for restoration"
  fi
  return 1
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
  # The user's live session first, on any exit: if it is still parked, put it back (a no-op otherwise).
  restore_automater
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
      log "cleanup: pane $pid is (or might be) ${AUTOMATER_NAME}; never closing it"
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
# A signal runs the EXIT trap too (a pending park must be undone): bash only does that for a trap'd signal.
trap 'exit 143' TERM
trap 'exit 130' INT
trap 'exit 129' HUP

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
log "renaming orchestrator pane to ${ORCH_NAME}"
orchestrator_renamed=0
last_err=""
if [[ -n "${HERDR_PANE_ID:-}" ]]; then
  for _ in $(seq 1 "$RENAME_ATTEMPTS"); do
    if last_err="$(herdr agent rename "$HERDR_PANE_ID" "$ORCH_NAME" 2>&1)"; then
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

# Step 1b: decide whether the team gets a second, third and fourth coder. Each works in its own git worktree
# (coder2: default ~/MML1-decomp, branch decomp; coder3: default ~/MML1-lane3, branch lane3; coder4: default
# ~/MML1-lane4, branch lane4), which this script never creates: a missing directory, a directory that is not a
# worktree of this repository, or one on another branch is a WARN, and the team is built without that coder
# (never a failure). MML_CODER2=0 / MML_CODER3=0 / MML_CODER4=0 turn them off on purpose, MML_REVIEWER2=0 /
# MML_REVIEWER3=0 the second / third reviewer (which have no worktree).
coder2_enabled=0
coder3_enabled=0
coder4_enabled=0
reviewer2_enabled=0
reviewer3_enabled=0
# check_extra_coder LABEL NAME DISABLE_VAR DIR BRANCH: succeeds (0) only when the coder is part of this run.
check_extra_coder() {
  local label="$1" name="$2" disable_var="$3" dir="$4" want_branch="$5" ours theirs top branch
  if [[ "${!disable_var:-}" == "0" ]]; then
    log "$name disabled ($disable_var=0)"
    return 1
  fi
  if [[ ! -d "$dir" ]]; then
    log "WARN: $label worktree $dir does not exist; building the team without $name"
    return 1
  fi
  ours="$(git -C "$CWD" rev-parse --path-format=absolute --git-common-dir 2>/dev/null)" || ours=""
  theirs="$(git -C "$dir" rev-parse --path-format=absolute --git-common-dir 2>/dev/null)" || theirs=""
  if [[ -z "$ours" || "$ours" != "$theirs" ]]; then
    log "WARN: $dir is not a worktree of this repository; building the team without $name"
    return 1
  fi
  top="$(git -C "$dir" rev-parse --show-toplevel 2>/dev/null)" || top=""
  if [[ -z "$top" || "$(realpath "$top")" != "$(realpath "$dir")" ]]; then
    log "WARN: $dir is not the top of a worktree; building the team without $name"
    return 1
  fi
  branch="$(git -C "$dir" symbolic-ref -q --short HEAD 2>/dev/null)" || branch=""
  if [[ "$branch" != "$want_branch" ]]; then
    log "WARN: $dir is on branch '${branch:-<detached>}', not $want_branch; building the team without $name"
    return 1
  fi
  if [[ "$(realpath "$dir")" == "$(realpath "$CWD")" ]]; then
    log "WARN: the $label worktree is our own working directory; building the team without $name"
    return 1
  fi
  log "$name will work in $dir (branch $want_branch)"
}
if check_extra_coder coder2 "$CODER2_NAME" MML_CODER2 "$CODER2_DIR" "$CODER2_BRANCH"; then coder2_enabled=1; fi
if check_extra_coder coder3 "$CODER3_NAME" MML_CODER3 "$CODER3_DIR" "$CODER3_BRANCH"; then coder3_enabled=1; fi
if check_extra_coder coder4 "$CODER4_NAME" MML_CODER4 "$CODER4_DIR" "$CODER4_BRANCH"; then coder4_enabled=1; fi
if [[ "${MML_REVIEWER2:-}" == "0" ]]; then
  log "$REVIEWER2_NAME disabled (MML_REVIEWER2=0)"
else
  reviewer2_enabled=1
fi
if [[ "${MML_REVIEWER3:-}" == "0" ]]; then
  log "$REVIEWER3_NAME disabled (MML_REVIEWER3=0)"
else
  reviewer3_enabled=1
fi

# Step 2: close any live coder / coder2 / coder3 / coder4 / reviewer / reviewer2 / reviewer3 panes so the team restarts fresh.
# The optional workers only when they are part of this run: a disabled or workless one is the user's own pane to
# leave alone.
declare -A closed_pane_ids=()
close_names=("$CODER_NAME")
[[ "$coder2_enabled" == "1" ]] && close_names+=("$CODER2_NAME")
[[ "$coder3_enabled" == "1" ]] && close_names+=("$CODER3_NAME")
[[ "$coder4_enabled" == "1" ]] && close_names+=("$CODER4_NAME")
close_names+=("$REVIEWER_NAME")
[[ "$reviewer2_enabled" == "1" ]] && close_names+=("$REVIEWER2_NAME")
[[ "$reviewer3_enabled" == "1" ]] && close_names+=("$REVIEWER3_NAME")
log "checking for existing ${close_names[*]} agents"
list_json="$(run_herdr herdr agent list)" || die "herdr agent list"
for name in "${close_names[@]}"; do
  pane_id="$(printf '%s' "$list_json" | jq -r --arg n "$name" '[.result.agents[]? | select(.name == $n) | .pane_id] | first // empty')"
  if [[ -n "$pane_id" ]]; then
    log "closing existing $name pane $pane_id"
    run_herdr herdr pane close "$pane_id" >/dev/null || die "herdr pane close $pane_id ($name)"
    closed_pane_ids["$pane_id"]=1
  else
    log "no existing $name agent"
  fi
done

# Step 2a: an automater that lost its agent name (a Herdr restart can restore the pane but not the name) is an agent
# pane in our tab with no name whose session title is exactly "MML Automater". When no agent is named mml-automater
# and exactly one such pane sits in our tab, it gets the name back (and the agent list is read again), so the rest of
# the run finds it as usual. Each candidate of the (earlier) agent list is looked up afresh: the same pane, still no
# agent name, the exact title, and `pane get` agrees (same pane, same terminal, our tab). A candidate that is
# confirmed not to match (named since, another title, another tab) is left alone. A lookup that fails or answers
# something malformed or inconsistent leaves its identity unknown, and then uniqueness is unknown: nothing is
# renamed (WARN). Zero or several matches: nothing is renamed. The automater is never closed.
AUTOMATER_TITLE="MML Automater"
# automater_candidate PANE OWN_TAB: 0 = matches, 1 = confirmed not the automater, 2 = identity unknown
automater_candidate() {
  local pane="$1" own_tab="$2" got pane_got a_pane a_name a_term title p_pane p_term p_tab
  got="$(herdr agent get "$pane" 2>/dev/null)" || return 2
  a_pane="$(printf '%s' "$got" | jq -r 'if (.result.agent | type) == "object" and (.result.agent.pane_id | type) == "string" then .result.agent.pane_id else empty end' 2>/dev/null)" || return 2
  [[ -n "$a_pane" && "$a_pane" == "$pane" ]] || return 2
  # Raw field types are checked before any default: an absent or null name is unnamed, a nonempty string is named, anything
  # else (empty string, boolean, number, ...) leaves the identity unknown; a title must be a string, any string but ours is a
  # non-match; both terminal IDs must be nonempty strings and equal.
  a_name="$(printf '%s' "$got" | jq -r '.result.agent.name | if . == null then "unnamed" elif type == "string" and . != "" then "named" else "?" end' 2>/dev/null)" || return 2
  case "$a_name" in
    unnamed) ;;
    named) return 1 ;;
    *) return 2 ;;
  esac
  title="$(printf '%s' "$got" | jq -r --arg t "$AUTOMATER_TITLE" '.result.agent.terminal_title_stripped | if type != "string" then "?" elif . == $t then "match" else "other" end' 2>/dev/null)" || return 2
  case "$title" in
    match) ;;
    other) return 1 ;;
    *) return 2 ;;
  esac
  a_term="$(printf '%s' "$got" | jq -r '.result.agent.terminal_id | if type == "string" and . != "" then . else empty end' 2>/dev/null)" || return 2
  [[ -n "$a_term" ]] || return 2
  pane_got="$(herdr pane get "$pane" 2>/dev/null)" || return 2
  p_pane="$(printf '%s' "$pane_got" | jq -r 'if (.result.pane | type) == "object" and (.result.pane.pane_id | type) == "string" then .result.pane.pane_id else empty end' 2>/dev/null)" || return 2
  p_term="$(printf '%s' "$pane_got" | jq -r '.result.pane.terminal_id | if type == "string" and . != "" then . else empty end' 2>/dev/null)" || return 2
  p_tab="$(printf '%s' "$pane_got" | jq -r 'if (.result.pane.tab_id | type) == "string" then .result.pane.tab_id else empty end' 2>/dev/null)" || return 2
  [[ "$p_pane" == "$pane" && -n "$p_term" && "$a_term" == "$p_term" && -n "$p_tab" ]] || return 2
  [[ "$p_tab" == "$own_tab" ]] || return 1
  return 0
}
adopt_unnamed_automater() {
  local n own_tab cands pane matches=() out rc
  n="$(printf '%s' "$list_json" | jq -r --arg n "$AUTOMATER_NAME" '[.result.agents[]? | select(.name == $n)] | length' 2>/dev/null)" || return 0
  [[ "$n" == "0" ]] || return 0
  own_tab="$(herdr pane get "${HERDR_PANE_ID:-}" 2>/dev/null | jq -r '.result.pane.tab_id // empty' 2>/dev/null)" || own_tab=""
  [[ -n "$own_tab" ]] || return 0
  cands="$(printf '%s' "$list_json" | jq -r --arg o "${HERDR_PANE_ID:-}" \
    '.result.agents[]? | select(type == "object" and ((.name // "") == "") and (.pane_id | type) == "string" and .pane_id != $o) | .pane_id' 2>/dev/null)" || return 0
  for pane in $cands; do
    rc=0
    automater_candidate "$pane" "$own_tab" || rc=$?
    case "$rc" in
      0) matches+=("$pane") ;;
      1) ;;
      *) log "WARN: could not tell whether unnamed pane $pane is the \"$AUTOMATER_TITLE\" (lookup failed or inconsistent); renaming none"
         return 0 ;;
    esac
  done
  if [[ "${#matches[@]}" == "0" ]]; then
    return 0
  fi
  if [[ "${#matches[@]}" != "1" ]]; then
    log "WARN: ${#matches[@]} unnamed \"$AUTOMATER_TITLE\" panes in our tab (${matches[*]}); renaming none"
    return 0
  fi
  if ! out="$(herdr agent rename "${matches[0]}" "$AUTOMATER_NAME" 2>&1)"; then
    log "WARN: could not give the unnamed \"$AUTOMATER_TITLE\" pane ${matches[0]} the name $AUTOMATER_NAME ($out); building the layout without it"
    return 0
  fi
  log "pane ${matches[0]} is an unnamed \"$AUTOMATER_TITLE\" in our tab; renamed it $AUTOMATER_NAME"
  list_json="$(herdr agent list 2>/dev/null)" || { log "WARN: could not read the agent list again after the rename"; return 0; }
}
adopt_unnamed_automater

# Step 2b: close orphans the name-based pass above can't see. If a worker's agent process exited
# (e.g. Codex self-updating and quitting), its pane survives as a nameless bare shell forever --
# `herdr agent list` no longer knows about it. We recorded pane_id+terminal_id for every pane we
# created in STATE_FILE; a live pane matching BOTH is safe to close (pane_ids can be reused after
# a Herdr restart, so pane_id alone isn't enough evidence it's the same pane), as long as it isn't
# our own pane, isn't the user's mml-automater and wasn't already closed above.
kept_records=()
if [[ -s "$STATE_FILE" ]]; then
  log "checking $STATE_FILE for orphaned panes from previous runs"
  live_panes_json="$(run_herdr herdr pane list)" || die "herdr pane list"
  while IFS=' ' read -r old_role old_pane_id old_terminal_id; do
    [[ -n "$old_pane_id" ]] || continue
    [[ -n "${closed_pane_ids[$old_pane_id]:-}" ]] && continue
    [[ "$old_pane_id" == "${HERDR_PANE_ID:-}" ]] && continue
    if [[ ( "$old_role" == "$CODER2_NAME" && "$coder2_enabled" != "1" ) \
        || ( "$old_role" == "$CODER3_NAME" && "$coder3_enabled" != "1" ) \
        || ( "$old_role" == "$CODER4_NAME" && "$coder4_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER2_NAME" && "$reviewer2_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER3_NAME" && "$reviewer3_enabled" != "1" ) ]]; then
      # this worker is not part of this run (disabled, or no usable worktree): a live pane that matches its record
      # is the user's ongoing work, not an orphan. Keep the record for a later run that has it again.
      live_terminal_id="$(printf '%s' "$live_panes_json" | jq -r --arg p "$old_pane_id" \
        '[.result.panes[]? | select(.pane_id == $p) | .terminal_id] | first // empty')"
      if [[ -n "$live_terminal_id" && "$live_terminal_id" == "$old_terminal_id" ]]; then
        log "leaving recorded $old_role pane $old_pane_id alone ($old_role is not part of this run); keeping its record"
        kept_records+=("$old_role $old_pane_id $old_terminal_id")
      fi
      continue
    fi
    if ! pane_is_not_automater "$old_pane_id"; then
      log "WARN: recorded $old_role pane $old_pane_id is (or might be) ${AUTOMATER_NAME}; never closing it"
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
for rec in "${kept_records[@]}"; do printf '%s\n' "$rec" >> "$STATE_FILE"; done

# Step 2c: look for the user's hand-launched automater. "Present" means it resolves to a live pane in the
# same tab as us; absent, in another tab, or any failed/ambiguous lookup means the layout without it.
# Never an error, and it is never closed: it is only moved when it can be put straight back (see below).
own_tab_id=""
find_automater() {
  local own_json auto_json n auto_pane auto_json_pane auto_tab auto_term
  own_json="$(herdr pane get "$HERDR_PANE_ID" 2>/dev/null)" || { log "automater lookup: could not read our own pane; building the layout without it"; return 0; }
  own_tab_id="$(printf '%s' "$own_json" | jq -r '.result.pane.tab_id // empty' 2>/dev/null)" || own_tab_id=""
  [[ -n "$own_tab_id" ]] || { log "automater lookup: our own pane has no tab_id; building the layout without it"; return 0; }
  n="$(printf '%s' "$list_json" | jq -r --arg n "$AUTOMATER_NAME" '[.result.agents[]? | select(.name == $n)] | length' 2>/dev/null)" \
    || { log "automater lookup: could not parse the agent list; building the layout without it"; return 0; }
  if [[ "$n" == "0" ]]; then
    log "no $AUTOMATER_NAME agent; building the layout without it"
    return 0
  fi
  if [[ "$n" != "1" ]]; then
    log "WARN: $n agents named $AUTOMATER_NAME (ambiguous); building the layout without it"
    return 0
  fi
  auto_pane="$(printf '%s' "$list_json" | jq -r --arg n "$AUTOMATER_NAME" '[.result.agents[]? | select(.name == $n) | .pane_id] | first // empty')"
  [[ -n "$auto_pane" && "$auto_pane" != "$HERDR_PANE_ID" ]] || { log "automater lookup: unusable pane '$auto_pane'; building the layout without it"; return 0; }
  auto_json="$(herdr pane get "$auto_pane" 2>/dev/null)" || { log "WARN: could not read $AUTOMATER_NAME pane $auto_pane; building the layout without it"; return 0; }
  auto_json_pane="$(printf '%s' "$auto_json" | jq -r '.result.pane.pane_id // empty' 2>/dev/null)" || auto_json_pane=""
  auto_tab="$(printf '%s' "$auto_json" | jq -r '.result.pane.tab_id // empty' 2>/dev/null)" || auto_tab=""
  auto_term="$(printf '%s' "$auto_json" | jq -r '.result.pane.terminal_id // empty' 2>/dev/null)" || auto_term=""
  if [[ "$auto_json_pane" != "$auto_pane" || -z "$auto_tab" || -z "$auto_term" ]]; then
    log "WARN: $AUTOMATER_NAME pane lookup was inconsistent; building the layout without it"
    return 0
  fi
  if [[ "$auto_tab" != "$own_tab_id" ]]; then
    log "$AUTOMATER_NAME ($auto_pane) is in tab $auto_tab, not ours ($own_tab_id); building the layout without it"
    return 0
  fi
  automater_pane="$auto_pane"
  automater_terminal="$auto_term"
  log "$AUTOMATER_NAME found in our tab ($own_tab_id): pane $automater_pane"
}
find_automater

# The automater is moved (parked in a tab of its own, then put back below us) only in the one case where
# the result is known: our tab holds exactly the orchestrator and the automater, the automater directly below.
# In any other arrangement (a third pane, the automater beside us, an unreadable layout) it stays where it is,
# the worker columns are split off the orchestrator next to it, and that is a WARN, not an error. Layout is
# cosmetic: nothing here is fatal.
automater_parkable() {
  local layout verdict
  layout="$(herdr pane layout --pane "$HERDR_PANE_ID" 2>/dev/null)" || { log "WARN: could not read the pane layout; leaving $AUTOMATER_NAME where it is"; return 1; }
  verdict="$(printf '%s' "$layout" | jq -r --arg o "$HERDR_PANE_ID" --arg a "$automater_pane" '
    ([.result.layout.panes[]?] | length) as $n
    | ([.result.layout.panes[]? | select(.pane_id == $o) | .rect] | first) as $or
    | ([.result.layout.panes[]? | select(.pane_id == $a) | .rect] | first) as $ar
    | if $or == null or $ar == null then "unknown"
      elif $n != 2 then "other panes"
      elif $ar.x == $or.x and $ar.y >= ($or.y + $or.height) then "yes" else "not below" end' 2>/dev/null)" || verdict="unknown"
  [[ "$verdict" == "yes" ]] && return 0
  log "WARN: $AUTOMATER_NAME is not alone below the orchestrator in our tab ($verdict); leaving it where it is and splitting the worker column off the orchestrator beside it"
  return 1
}

# The grid is built so that all columns have the same width and all panes of a column the same height, so the
# expected ratio of a split follows from where it sits. With C worker columns the tree is a chain of right
# splits, orchestrator column | (column 0 | (column 1 | ...)): the root split (its origin, the top-left pane, is
# the orchestrator) holds 1 of C+1 columns, the right split whose origin is the top pane of worker column j
# holds 1 of C-j; every down split (orchestrator over automater, the two workers of a column) is 0.5. After the
# splits, fix every split whose stored ratio is off its expected one (beyond a small tolerance for integer cell
# rounding): one per pass with `pane resize` on the pane at that split's origin, moving its edge by the
# difference (--amount is a ratio delta, not an absolute: verified 2026-10-02), then re-read; give up with a WARN
# after a few passes or on any error. Only splits made of our own panes are judged (the orchestrator, the
# workers, and the automater when it sat alone below us): a split that also holds some other pane of the tab
# (the automater beside us, a third pane) is the user's and is left alone.
LAYOUT_TOLERANCE=0.02
LAYOUT_PASSES=8   # the full grid has seven splits (the automater, three columns, three pairs), each fixed in a pass of its own
# jq program: prints "<split id>|<origin pane>|<direction>|<amount>" for the first off split, nothing when all
# are in place. Arguments: tol, o (the orchestrator pane), tops (the top pane of each worker column, in column
# order), c (the number of worker columns), ours (every pane id that may sit inside a split we judge).
OFF_SPLIT_JQ='
  .result.layout as $l
  | [$l.splits[]?
     | . as $s
     | select([$l.panes[]?
                | select(.rect.x >= $s.rect.x and .rect.x < ($s.rect.x + $s.rect.width)
                         and .rect.y >= $s.rect.y and .rect.y < ($s.rect.y + $s.rect.height)
                         and ((.pane_id as $q | $ours | index($q)) == null))] | length == 0)
     | ([$l.panes[]? | select(.rect.x == $s.rect.x and .rect.y == $s.rect.y) | .pane_id] | first // "") as $p
     | ($tops | index($p)) as $i
     | (if $s.direction == "down" then 0.5
        elif $p == $o then (1 / ($c + 1))
        elif $i != null then (1 / ($c - $i))
        else 0.5 end) as $e
     | {id: $s.id, p: $p, d: ($e - $s.ratio), dir: $s.direction}
     | select((if .d < 0 then -.d else .d end) > $tol)] | first // empty
  | [.id, .p,
     (if .dir == "right" then (if .d > 0 then "right" else "left" end)
      else (if .d > 0 then "down" else "up" end) end),
     ((if .d < 0 then -.d else .d end) | tostring)] | join("|")'
equalise_layout() {
  local pass layout bad id pane dir amount ec ours_json
  ours_json="$(printf '%s\n' "$HERDR_PANE_ID" "${w_pane[@]}" "${automater_in_layout:+$automater_pane}" | jq -R . | jq -sc .)"
  for pass in $(seq 1 "$LAYOUT_PASSES"); do
    layout="$(herdr pane layout --pane "$HERDR_PANE_ID" 2>/dev/null)" || { log "WARN: could not read the pane layout to equalise it"; return 0; }
    bad="$(printf '%s' "$layout" | jq -r --argjson tol "$LAYOUT_TOLERANCE" --arg o "$HERDR_PANE_ID" --argjson tops "$tops_json" --argjson c "$n_cols" --argjson ours "$ours_json" "$OFF_SPLIT_JQ" 2>/dev/null)" \
      || { log "WARN: could not parse the pane layout"; return 0; }
    if [[ -z "$bad" ]]; then
      [[ "$pass" -gt 1 ]] && log "layout: all splits are at their expected ratios now"
      return 0
    fi
    # '|' is not IFS whitespace, so an empty pane field survives the read (a tab would collapse it)
    IFS='|' read -r id pane dir amount <<< "$bad"
    if [[ -z "$pane" ]]; then
      log "WARN: layout: split $id is off its expected ratio but no pane sits at its origin; leaving it"
      return 0
    fi
    log "layout: split $id is off its expected ratio; resizing pane $pane $dir by $amount"
    ec=0
    herdr pane resize --pane "$pane" --direction "$dir" --amount "$amount" >/dev/null 2>&1 || ec=$?
    if [[ "$ec" -ne 0 ]]; then
      log "WARN: layout: herdr pane resize failed (exit $ec); leaving the layout as is"
      return 0
    fi
  done
  layout="$(herdr pane layout --pane "$HERDR_PANE_ID" 2>/dev/null)" || return 0
  if [[ -n "$(printf '%s' "$layout" | jq -r --argjson tol "$LAYOUT_TOLERANCE" --arg o "$HERDR_PANE_ID" --argjson tops "$tops_json" --argjson c "$n_cols" --argjson ours "$ours_json" "$OFF_SPLIT_JQ" 2>/dev/null)" ]]; then
    log "WARN: layout: splits are still off their expected ratios after $LAYOUT_PASSES passes; carrying on"
  fi
}

# Step 3: the worker columns, right of us, one per lane: coder over reviewer, coder2 over reviewer2, coder3 over
# reviewer3 (the ones present), then coder4 alone when enabled (see the header). A lane with only one member
# leaves it alone in its column, full height; a lane with neither is dropped. With the automater alone below us
# in our tab, it is parked first (so the first split can be the tab's root, a full-height right split) and put
# back below the orchestrator right after the splits, before any agent starts: the window in which it is out of
# our tab is a few herdr calls, and restore_automater also runs from the EXIT trap. MML_ROLE is only a fast-path
# hint for a worker that still has it (see should_run() above); pane name is what actually matters. The extra
# coders' panes start in their worktrees, the others in ours.
w_label=(); w_name=(); w_dir=(); w_env=()
lane_top=()   # per column, the index (into the w_* arrays) of its top worker
lane_bot=()   # ... and of the one under it ("" when the column has a single pane)
add_worker() {   # label name directory env_role; sets last_idx
  w_label+=("$1"); w_name+=("$2"); w_dir+=("$3"); w_env+=("$4")
  last_idx=$(( ${#w_label[@]} - 1 ))
}
# add_lane CODER_LABEL CODER_ENABLED CODER_NAME CODER_DIR REVIEWER_LABEL REVIEWER_ENABLED REVIEWER_NAME
add_lane() {
  local top="" bot=""
  if [[ "$2" == "1" ]]; then add_worker "$1" "$3" "$4" coder; top="$last_idx"; fi
  if [[ "$6" == "1" ]]; then
    add_worker "$5" "$7" "$CWD" reviewer
    if [[ -n "$top" ]]; then bot="$last_idx"; else top="$last_idx"; fi
  fi
  if [[ -n "$top" ]]; then lane_top+=("$top"); lane_bot+=("$bot"); fi
  return 0
}
add_lane coder 1 "$CODER_NAME" "$CWD" reviewer 1 "$REVIEWER_NAME"
add_lane coder2 "$coder2_enabled" "$CODER2_NAME" "$CODER2_DIR" reviewer2 "$reviewer2_enabled" "$REVIEWER2_NAME"
add_lane coder3 "$coder3_enabled" "$CODER3_NAME" "$CODER3_DIR" reviewer3 "$reviewer3_enabled" "$REVIEWER3_NAME"
add_lane coder4 "$coder4_enabled" "$CODER4_NAME" "$CODER4_DIR" "" 0 ""
n_workers=${#w_label[@]}
n_cols=${#lane_top[@]}

# The existing pane's share of a split that leaves $1 equal parts (it and the ones still to come).
share_of_first() {
  case "$1" in
    2) echo 0.5 ;;
    3) echo 0.3333 ;;
    4) echo 0.25 ;;
    5) echo 0.2 ;;
    *) die "no share for a split into $1 parts" ;;
  esac
}

# Splits pane $3 in direction $4 at ratio $5 (the existing pane's share) for the worker $1 (log label, state
# role $2), starting in directory $6 with MML_ROLE=$7; sets new_pane / new_terminal, records the pane.
new_worker_pane() {
  local label="$1" role="$2" target="$3" direction="$4" ratio="$5" dir="$6" env_role="$7" json
  log "splitting pane $direction of $target for $label"
  json="$(run_herdr herdr pane split --pane "$target" --direction "$direction" --ratio "$ratio" --cwd "$dir" --env MML_ROLE="$env_role" --no-focus)" \
    || die "herdr pane split ($label)"
  new_pane="$(printf '%s' "$json" | jq -r '.result.pane.pane_id // empty')"
  [[ -n "$new_pane" ]] || die "could not parse $label pane_id from: $json"
  new_terminal="$(printf '%s' "$json" | jq -r '.result.pane.terminal_id // empty')"
  [[ -n "$new_terminal" ]] || die "could not parse $label terminal_id from: $json"
  created_pane_ids+=("$new_pane $new_terminal")
  printf '%s %s %s\n' "$role" "$new_pane" "$new_terminal" >> "$STATE_FILE"
  log "$label pane: $new_pane (terminal $new_terminal)"
}

# Worker $1 (an index into the w_* arrays) split off pane $2 in direction $3 at ratio $4; records its pane.
w_pane=()
w_term=()
make_worker() {
  new_worker_pane "${w_label[$1]}" "${w_name[$1]}" "$2" "$3" "$4" "${w_dir[$1]}" "${w_env[$1]}"
  w_pane[$1]="$new_pane"
  w_term[$1]="$new_terminal"
}

automater_in_layout=""   # set when the automater is known to sit alone below us (its splits are then ours to judge)
if [[ -n "$automater_pane" ]]; then
  if automater_parkable; then
    automater_in_layout=1
    park_automater || true
  fi
fi

# The columns first, as a chain of right splits: the first lane's top splits the orchestrator's pane (which keeps
# 1 of the C+1 columns), each next column's top splits the previous column's top (which keeps 1 of the columns
# left, itself included); then the second pane of each two-pane column goes under its top, half and half.
for ((col = 0; col < n_cols; col++)); do
  if [[ "$col" -eq 0 ]]; then
    make_worker "${lane_top[0]}" "$HERDR_PANE_ID" right "$(share_of_first $((n_cols + 1)))"
  else
    make_worker "${lane_top[$col]}" "${w_pane[${lane_top[$((col - 1))]}]}" right "$(share_of_first $((n_cols - col + 1)))"
  fi
done
for ((col = 0; col < n_cols; col++)); do
  [[ -n "${lane_bot[$col]}" ]] || continue
  make_worker "${lane_bot[$col]}" "${w_pane[${lane_top[$col]}]}" down 0.5
done
tops=()   # the top pane of each worker column, in column order
for ((col = 0; col < n_cols; col++)); do tops+=("${w_pane[${lane_top[$col]}]}"); done
tops_json="$(printf '%s\n' "${tops[@]}" | jq -R . | jq -sc .)"

# role -> pane / terminal (empty for a worker that is not part of this run)
coder_pane="" coder2_pane="" coder3_pane="" coder4_pane=""
reviewer_pane="" reviewer_terminal="" reviewer2_pane="" reviewer2_terminal="" reviewer3_pane="" reviewer3_terminal=""
for ((i = 0; i < n_workers; i++)); do
  case "${w_label[$i]}" in
    coder) coder_pane="${w_pane[$i]}" ;;
    coder2) coder2_pane="${w_pane[$i]}" ;;
    coder3) coder3_pane="${w_pane[$i]}" ;;
    coder4) coder4_pane="${w_pane[$i]}" ;;
    reviewer) reviewer_pane="${w_pane[$i]}"; reviewer_terminal="${w_term[$i]}" ;;
    reviewer2) reviewer2_pane="${w_pane[$i]}"; reviewer2_terminal="${w_term[$i]}" ;;
    reviewer3) reviewer3_pane="${w_pane[$i]}"; reviewer3_terminal="${w_term[$i]}" ;;
  esac
done

restore_automater
equalise_layout

# Step 4: start the agents.
log "starting ${CODER_NAME} agent"
run_herdr herdr agent start "$CODER_NAME" --kind claude --pane "$coder_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
  --model claude-sonnet-5-5 --effort high -n "MML Coder" --remote-control "MML Coder" >/dev/null \
  || die "herdr agent start ${CODER_NAME}"
log "${CODER_NAME} ready"

# coder2, coder3, coder4 (and reviewer2, below) are the workers whose failure is not fatal: the team is usable
# without them, so a failed start or brief is a WARN (their panes are recorded in STATE_FILE, the next run closes
# them) and the run carries on.
coder2_ready=0
if [[ "$coder2_enabled" == "1" ]]; then
  log "starting $CODER2_NAME agent"
  if run_herdr herdr agent start "$CODER2_NAME" --kind claude --pane "$coder2_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
      --model claude-sonnet-5-5 --effort high -n "MML Coder 2" --remote-control "MML Coder 2" >/dev/null; then
    coder2_ready=1
    log "$CODER2_NAME ready"
  else
    log "WARN: could not start $CODER2_NAME (non-fatal); carrying on without it"
  fi
fi
coder3_ready=0
if [[ "$coder3_enabled" == "1" ]]; then
  log "starting $CODER3_NAME agent"
  if run_herdr herdr agent start "$CODER3_NAME" --kind claude --pane "$coder3_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
      --model claude-sonnet-5-5 --effort high -n "MML Coder 3" --remote-control "MML Coder 3" >/dev/null; then
    coder3_ready=1
    log "$CODER3_NAME ready"
  else
    log "WARN: could not start $CODER3_NAME (non-fatal); carrying on without it"
  fi
fi

coder4_ready=0
if [[ "$coder4_enabled" == "1" ]]; then
  log "starting $CODER4_NAME agent"
  if run_herdr herdr agent start "$CODER4_NAME" --kind claude --pane "$coder4_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
      --model claude-sonnet-5-5 --effort high -n "MML Coder 4" --remote-control "MML Coder 4" >/dev/null; then
    coder4_ready=1
    log "$CODER4_NAME ready"
  else
    log "WARN: could not start $CODER4_NAME (non-fatal); carrying on without it"
  fi
fi

# The reviewer functions below act on the reviewer selected by rv_name / rv_pane / rv_terminal / rv_title (the
# reviewer, or reviewer2 / reviewer3 in a subshell of its own; see select_reviewer).
select_reviewer() {
  case "$1" in
    1) rv_name="$REVIEWER_NAME"; rv_pane="$reviewer_pane"; rv_terminal="$reviewer_terminal"; rv_title="MML Reviewer"; rv_verify_title=0 ;;
    2) rv_name="$REVIEWER2_NAME"; rv_pane="$reviewer2_pane"; rv_terminal="$reviewer2_terminal"; rv_title="MML Reviewer 2"; rv_verify_title=1 ;;
    3) rv_name="$REVIEWER3_NAME"; rv_pane="$reviewer3_pane"; rv_terminal="$reviewer3_terminal"; rv_title="MML Reviewer 3"; rv_verify_title=1 ;;
  esac
}
select_reviewer 1

# Codex can self-update at startup ("Update ran successfully! Please restart Codex.") and exit
# right after, before or during our own agent start / rename / brief calls. start_reviewer_agent() is
# reused by every retry (start, /rename, brief) so a self-update caught at any point is handled the
# same way: restart the agent in the same pane.
start_reviewer_agent() {
  herdr agent start "$rv_name" --kind codex --pane "$rv_pane" --timeout "$AGENT_TIMEOUT_MS" -- \
    -m gpt-6.1-sol -c model_reasoning_effort=high -c service_tier=default -c model_auto_compact_token_limit=300000 \
    --disable fast_mode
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
  holders="$(printf '%s' "$list" | jq -r --arg p "$rv_pane" --arg t "$rv_terminal" --arg n "$rv_name" \
    '[.result.agents[]? | select(.name == $n)]
     | if length == 1 and .[0].pane_id == $p and .[0].terminal_id == $t then "ours" else "other" end' \
    2>/dev/null)" || return 1
  [[ "$holders" == "ours" ]]
}

# Prints who holds mml-reviewer right now: "free" (nobody), "ours" (exactly our reviewer pane and
# terminal) or "other" (anything else, incl. several holders). Fails on a failed lookup or any malformed
# entry (the validation of reviewer_pane_is_vacant), so ambiguity is never read as "free".
reviewer_name_holder_state() {
  local list
  list="$(herdr agent list 2>/dev/null)" || return 1
  printf '%s' "$list" | jq -er --arg p "$rv_pane" --arg t "$rv_terminal" --arg n "$rv_name" '
    .result.agents
    | if type == "array"
          and all(.[]; type == "object"
                       and (.pane_id | type) == "string" and .pane_id != ""
                       and (if has("name") then (.name | type) == "string" else true end))
      then [.[] | select(.name == $n)]
           | if length == 0 then "free"
             elif length == 1 and .[0].pane_id == $p and .[0].terminal_id == $t then "ours"
             else "other" end
      else error("malformed agents") end' 2>/dev/null
}

# Frees the stale name with `herdr agent rename <pane_id> --clear`, addressed by our own pane id (not
# by name, which could resolve to someone else). Narrowest mechanism herdr offers: it touches only
# this pane's registration, leaving the pane, its terminal and its shell alone. Ruled out:
# `pane release-agent` (needs hook --source/--agent lifecycle labels and releases authority over the
# whole pane's agent state, far wider than a name) and closing/recreating the pane (would change the
# terminal id the state file and cleanup trap rely on).
#
# The registration can vanish between the "held by our pane" check and the clear (the dead Codex's
# record is dropped on its own; incident of 2026-10-06 02:22), which herdr answers with agent_not_found
# ("agent target does not currently host an agent"). That is "already free" only when a fresh, strictly
# parsed `herdr agent list` positively says so; see reviewer_name_holder_state.
clear_stale_reviewer_name() {
  local err state
  if err="$(herdr agent rename "$rv_pane" --clear 2>&1 >/dev/null)"; then
    return 0
  fi
  is_agent_not_found_error "$err" || { log "agent rename $rv_pane --clear failed: $err"; return 1; }
  state="$(reviewer_name_holder_state)" || {
    log "agent rename $rv_pane --clear: agent_not_found and the agent list is unusable; not continuing"
    return 1
  }
  case "$state" in
    free)
      log "agent rename $rv_pane --clear: agent_not_found and nobody holds ${rv_name}; the stale name is already gone, continuing"
      ;;
    ours)
      log "agent rename $rv_pane --clear: agent_not_found but ${rv_name} is still held by our own pane; retrying the clear on the next attempt"
      ;;
    *)
      log "agent rename $rv_pane --clear: agent_not_found and ${rv_name} is now held by another pane; not continuing"
      return 1
      ;;
  esac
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
      log "${rv_name} process exited before it could start (likely a Codex self-update); retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      continue
    fi
    if is_agent_name_taken_error "$err" && [[ "$attempt" -lt "$REVIEWER_START_ATTEMPTS" ]] \
        && reviewer_name_held_by_our_pane; then
      log "${rv_name} name still held by our own dead pane $rv_pane (terminal $rv_terminal); clearing it and retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      clear_stale_reviewer_name || die "herdr agent rename $rv_pane --clear (stale ${rv_name} name)"
      continue
    fi
    die "herdr agent start ${rv_name}: $err"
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
  out="$(herdr pane get "$rv_pane" 2>/dev/null)" || return 1
  ids="$(printf '%s' "$out" | jq -er '.result.pane
    | if type == "object" and (.pane_id | type) == "string" and .pane_id != ""
        and (.terminal_id | type) == "string" and .terminal_id != ""
      then "\(.pane_id) \(.terminal_id)" else error("malformed pane") end' 2>/dev/null)" || return 1
  [[ "$ids" == "$rv_pane $rv_terminal" ]]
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
  n="$(printf '%s' "$list" | jq -er --arg p "$rv_pane" --arg n "$rv_name" '
    .result.agents
    | if type == "array"
          and all(.[]; type == "object"
                       and (.pane_id | type) == "string" and .pane_id != ""
                       and (if has("name") then (.name | type) == "string" else true end))
      then [.[] | select(.name == $n or .pane_id == $p)] | length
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
    log "${rv_name} brief: agent_not_running but pane $rv_pane is not confirmed to be ours; not retrying"
    return 1
  fi
  if is_agent_not_found_error "$1"; then
    reviewer_pane_is_vacant && return 0
    log "${rv_name} brief: agent_not_found but the name or pane $rv_pane is not confirmed unheld and ours; not retrying"
    return 1
  fi
  return 1
}

# Renames the (already started) reviewer via /rename. A self-update can still kill Codex before the
# rename runs; retry through ensure_reviewer_started (bounded, narrow). Dies if it cannot be done.
send_rename_reviewer() {
  local attempt rename_ok=0 rename_err="" rename_err_file
  log "renaming ${rv_name} via /rename"
  for attempt in $(seq 1 "$REVIEWER_START_ATTEMPTS"); do
    rename_err_file="$(mktemp)"
    if herdr agent prompt "$rv_name" "/rename $rv_title" --wait --timeout "$PROMPT_TIMEOUT_MS" \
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
      log "${rv_name} process exited before /rename could run (likely a Codex self-update); restarting and retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      # Per review finding P2: reuse the same bounded, narrow helper as step 4 -- it retries only on
      # agent_not_running and dies immediately on any other error, so a restart failure here (e.g.
      # permission or connection errors) can no longer be swallowed into a warning and retried anyway.
      ensure_reviewer_started
      continue
    fi
    break
  done
  [[ "$rename_ok" == "1" ]] || die "herdr agent prompt "$rv_name" (/rename): $rename_err"
}

# Whether the session title of the selected reviewer is rv_title, as herdr shows it (`agent get` ->
# terminal_title_stripped: "<title> | <directory>", or the title alone). A failed or odd answer is "not yet".
reviewer_title_is_set() {
  local title
  title="$(herdr agent get "$rv_name" 2>/dev/null | jq -r '.result.agent.terminal_title_stripped // empty' 2>/dev/null)" || return 1
  [[ "$title" == "$rv_title" || "$title" == "$rv_title | "* ]]
}

# /rename, then (reviewer2 only, rv_verify_title=1) read the title back: a /rename that Codex accepted or that
# "stalled as expected" proves nothing about the title. Not changed after TITLE_POLLS reads: send it again, at
# most TITLE_RENAMES times, then die (non-fatal for reviewer2, whose helpers run in a subshell of their own).
# The reviewer is not checked: its title is cosmetic (everything addresses it by agent name), its /rename has run
# unverified since 2026-10-01, and a new fatal condition on the required reviewer's path is not worth that.
rename_reviewer() {
  local send poll
  for send in $(seq 1 "$TITLE_RENAMES"); do
    send_rename_reviewer
    [[ "$rv_verify_title" == "1" ]] || return 0
    for poll in $(seq 1 "$TITLE_POLLS"); do
      if reviewer_title_is_set; then
        log "${rv_name} title is \"$rv_title\""
        return 0
      fi
      [[ "$poll" -lt "$TITLE_POLLS" ]] && sleep "$TITLE_SLEEP"
    done
    log "${rv_name} title is not \"$rv_title\" after /rename (send $send/$TITLE_RENAMES)"
  done
  die "${rv_name}: session title is still not \"$rv_title\" after $TITLE_RENAMES /rename prompts"
}

# Steps 4 + 5 for the reviewer: start Codex in our pane, then rename it. Run once at setup and again
# by brief_reviewer() when Codex exits between the rename and the brief.
bring_up_reviewer() {
  log "starting ${rv_name} agent"
  ensure_reviewer_started
  log "${rv_name} ready"
  rename_reviewer
}

# Step 6, reviewer half: the brief shares the bounded retry (REVIEWER_START_ATTEMPTS total brief
# attempts). On a recoverable failure the whole start + /rename is redone in the same pane, then the
# brief is sent again; any other error, or running out of attempts, dies.
brief_reviewer() {
  local attempt err err_file
  for attempt in $(seq 1 "$REVIEWER_START_ATTEMPTS"); do
    log "sending brief to ${rv_name}"
    err_file="$(mktemp)"
    if herdr agent prompt "$rv_name" "Read docs/team.md, section 'Reviewer brief', and follow it; reply 'ready'." \
        --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null 2>"$err_file"; then
      rm -f "$err_file"
      return 0
    fi
    err="$(cat "$err_file")"
    rm -f "$err_file"
    log "herdr error (herdr agent prompt "$rv_name" (brief)): $err"
    if [[ "$attempt" -lt "$REVIEWER_START_ATTEMPTS" ]] && reviewer_brief_failure_is_recoverable "$err"; then
      log "${rv_name} exited before its brief (likely a Codex self-update); restarting it in pane $rv_pane and retrying (attempt $attempt/$REVIEWER_START_ATTEMPTS)"
      bring_up_reviewer
      continue
    fi
    die "herdr agent prompt "$rv_name" (brief): $err"
  done
}

bring_up_reviewer

# Step 6: brief the workers.
log "sending brief to ${CODER_NAME}"
run_herdr herdr agent prompt "$CODER_NAME" "Read docs/team.md, section 'Coder brief', and follow it; reply 'ready'." \
  --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null \
  || die "herdr agent prompt "$CODER_NAME" (brief)"
log "${CODER_NAME} briefed"

# The worktree's own docs/team.md may be older than ours (the branch is rebased now and then), so coder2 is
# pointed at the orchestrator checkout's copy by absolute path; its "Coder 2 brief" section has the rules
# that differ (worktree, branch, absolute report paths).
if [[ "$coder2_ready" == "1" ]]; then
  log "sending brief to $CODER2_NAME"
  if run_herdr herdr agent prompt "$CODER2_NAME" "Read $CWD/docs/team.md, sections 'Coder brief' and 'Coder 2 brief', and follow them; reply 'ready'." \
      --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null; then
    log "$CODER2_NAME briefed"
  else
    log "WARN: could not brief $CODER2_NAME (non-fatal); carrying on"
  fi
fi

# coder3 the same way: its "Coder 3 brief" section has the rules that differ (worktree, branch, lane).
if [[ "$coder3_ready" == "1" ]]; then
  log "sending brief to $CODER3_NAME"
  if run_herdr herdr agent prompt "$CODER3_NAME" "Read $CWD/docs/team.md, sections 'Coder brief' and 'Coder 3 brief', and follow them; reply 'ready'." \
      --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null; then
    log "$CODER3_NAME briefed"
  else
    log "WARN: could not brief $CODER3_NAME (non-fatal); carrying on"
  fi
fi

# coder4 the same way: its "Coder 4 brief" section has the rules that differ (worktree, branch, lane).
if [[ "$coder4_ready" == "1" ]]; then
  log "sending brief to $CODER4_NAME"
  if run_herdr herdr agent prompt "$CODER4_NAME" "Read $CWD/docs/team.md, sections 'Coder brief' and 'Coder 4 brief', and follow them; reply 'ready'." \
      --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null; then
    log "$CODER4_NAME briefed"
  else
    log "WARN: could not brief $CODER4_NAME (non-fatal); carrying on"
  fi
fi

brief_reviewer
log "${REVIEWER_NAME} briefed"

# reviewer2 and reviewer3: started, renamed and briefed like the reviewer (the same retries), but the team is usable
# without them, so a failure is a WARN. Each runs in a subshell: the helpers' die() then ends only that subshell
# (which has no EXIT trap of its own, so nothing is closed), and its pane stays recorded in STATE_FILE for the next run.
for n in 2 3; do
  enabled_var="reviewer${n}_enabled"
  [[ "${!enabled_var}" == "1" ]] || continue
  select_reviewer "$n"
  if ( NONFATAL_WORKER="$rv_name"; bring_up_reviewer; brief_reviewer; log "${rv_name} briefed" ); then
    :
  else
    log "WARN: $rv_name could not be brought up (non-fatal); carrying on without it"
  fi
  select_reviewer 1
done

# Step 7: re-apply our own rename in case step 1's rename raced Herdr's own SessionStart session
# report and reported success without actually sticking. Check the current name and log whether it
# had actually held.
if [[ -n "${HERDR_PANE_ID:-}" ]]; then
  if ! current_name="$(get_own_name)"; then
    log "WARN: could not confirm orchestrator pane name (herdr lookup failed); re-applying anyway"
    current_name=""
  fi
  if [[ "$current_name" == "$ORCH_NAME" ]]; then
    log "orchestrator name still intact (${ORCH_NAME})"
  else
    log "orchestrator name was lost (was: '${current_name:-<empty>}'); re-applying"
    if reapply_err="$(herdr agent rename "$HERDR_PANE_ID" "$ORCH_NAME" 2>&1)"; then
      log "orchestrator name re-applied"
    else
      log "WARN: could not re-apply orchestrator name (non-fatal): $reapply_err"
    fi
  fi
fi

setup_ok=1
log "team setup complete: orchestrator=${HERDR_PANE_ID:-<unset>} coder=$coder_pane coder2=${coder2_pane:-<none>} coder3=${coder3_pane:-<none>} coder4=${coder4_pane:-<none>} reviewer=$reviewer_pane reviewer2=${reviewer2_pane:-<none>} reviewer3=${reviewer3_pane:-<none>}"
