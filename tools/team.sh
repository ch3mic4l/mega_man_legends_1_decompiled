#!/usr/bin/env bash
# (Re)creates the Herdr agent team: mml-orchestrator (this pane), mml-coder, mml-coder2 (a second coder
# in the ~/MML1-decomp worktree), mml-coder3 (a third, PC-port coder in the ~/MML1-lane3 worktree),
# mml-coder4 (a fourth, in the ~/MML1-lane4 worktree), mml-reviewer, mml-reviewer2 and mml-reviewer3 (more
# Codex reviewers). The hand-launched mml-automater is retired (tools/session_cycle.py replaced it): a pane
# still named so or titled "MML Automater" is only reported (WARN) and never closed, moved or renamed here, and
# this script never runs from it. Every pane ends up the same size: one column per lane, the lane's coder with
# its reviewer directly below, and every column has the same width; the orchestrator is alone in its column,
# full height:
#   orchestrator | coder    | coder2    | coder3    | (coder4, alone, when enabled)
#                | reviewer | reviewer2 | reviewer3 |
# (a missing member leaves its partner alone in the column, full height; a lane with neither member is dropped.)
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

# One strict parser per herdr record kind this script reads (m7-cycle r5). A record is accepted only with the right
# shape and types; anything else is "unknown", and unknown always means refuse / keep the pane / do not close / do not
# retry, never a default. No decision below reads a herdr field with a fallback (`// empty`, `// ""`): the only
# fallbacks left are on the error code of a failed call (they authorize only the documented codes) and in text that is
# only logged. The shapes (docs/team.md, "Orphan pane cleanup"):
#   ids      an object with `pane_id` and `terminal_id`, both nonempty strings without whitespace   (pane split, pane list)
#   pane     ids + `terminal_title_stripped` a string ("" is a title)                              (pane get)
#   agent    `pane_id` as above, `name` a string or null/absent (herdr omits it for an unnamed agent), and
#            `terminal_title_stripped` a string                                                      (agent get)
#   entry    ids + `name` a string or null/absent                                                    (agent list)
JQ_DEFS='
def ident: type == "string" and test("^\\S+$");
def name_ok: if has("name") then ((.name | type) == "string" or .name == null) else true end;
def title_ok: (.terminal_title_stripped | type) == "string";
def ids_ok: type == "object" and (.pane_id | ident) and (.terminal_id | ident);
def pane_ok: ids_ok and title_ok;
def agent_ok: type == "object" and (.pane_id | ident) and name_ok and title_ok;
def entry_ok: ids_ok and name_ok;
'

# strict_rec KIND [FIELD]: reads a herdr answer on stdin and prints the validated record `.result.FIELD` (compact JSON;
# FIELD defaults to KIND, KIND is pane|agent|ids); fails (nothing printed) for anything else: bad JSON, a missing,
# null or non-object record, a missing or mistyped field.
strict_rec() {
  local ok
  case "$1" in
    pane) ok=pane_ok ;;
    agent) ok=agent_ok ;;
    ids) ok=ids_ok ;;
    *) return 1 ;;
  esac
  jq -ce "$JQ_DEFS .result.${2:-$1} | if $ok then . else error(\"malformed $1 record\") end" 2>/dev/null
}

# strict_list KIND: reads a herdr list answer on stdin and prints `.result.agents` / `.result.panes` (KIND agents|panes)
# as compact JSON, only when it is an array and every entry parses (entry_ok / ids_ok): one malformed entry makes the
# whole list unknown, so a decision never rests on a list it could only half read.
strict_list() {
  local ok
  case "$1" in
    agents) ok=entry_ok ;;
    panes) ok=ids_ok ;;
    *) return 1 ;;
  esac
  jq -ce "$JQ_DEFS .result.$1 | if type == \"array\" and all(.[]; $ok) then . else error(\"malformed $1 list\") end" 2>/dev/null
}

# Prints the error code of a failed herdr call's output (stdout+stderr) -- only ever compared with a documented code.
error_code() {
  printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null || true
}

# live_pane PANE: a fresh `herdr pane get`. Prints the validated pane record (strict_rec pane) whose pane_id is PANE and
# returns 0; returns 2 for the documented `pane_not_found` (the pane is gone); returns 1 for everything else (a failed
# call, a record that does not parse, a record for another pane): unknown.
live_pane() {
  local out ec=0 rec
  out="$(herdr pane get "$1" 2>&1)" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    [[ "$(error_code "$out")" == "pane_not_found" ]] && return 2
    return 1
  fi
  rec="$(printf '%s' "$out" | strict_rec pane)" || return 1
  [[ "$(printf '%s' "$rec" | jq -r '.pane_id')" == "$1" ]] || return 1
  printf '%s' "$rec"
}

# Prints our own pane's Herdr agent name to stdout and returns 0. Empty output + success means "unnamed": the
# documented `agent_not_found` (a brand new pane before Herdr has assigned it a name at first SessionStart) or a
# well-formed agent record for our pane whose name is null/absent. Any other answer (missing HERDR_PANE_ID, unreachable
# socket, bad JSON, `{}`, a null agent, a name that is not a string, a record for another pane) returns nonzero and prints
# nothing -- a genuinely broken lookup is not the same as a fresh, not-yet-named pane, and callers must be able to tell
# the two apart by checking the exit status, not just the (possibly still-empty) output: `out="$(fn)"` only captures
# stdout, the function's own `return` code is not otherwise visible to a caller that doesn't check `$?` or use it
# directly in an `if`/`||` (see should_run() below).
get_own_name() {
  [[ -n "${HERDR_PANE_ID:-}" ]] || return 1
  local out ec=0 rec
  out="$(herdr agent get "$HERDR_PANE_ID" 2>&1)" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    [[ "$(error_code "$out")" == "agent_not_found" ]] && return 0
    return 1
  fi
  rec="$(printf '%s' "$out" | strict_rec agent)" || return 1
  [[ "$(printf '%s' "$rec" | jq -r '.pane_id')" == "$HERDR_PANE_ID" ]] || return 1
  printf '%s' "$rec" | jq -r 'if (.name | type) == "string" then .name else "" end'
}

# Prints our own pane's session title (what the pane shows, e.g. "MML Automater") and returns 0 (an empty output is a
# real, empty title); nonzero when the lookup failed or the pane record does not parse (live_pane). `pane get`, not
# `agent get`: the pane answers even before its agent has registered, which is exactly when the SessionStart hook runs.
get_own_title() {
  [[ -n "${HERDR_PANE_ID:-}" ]] || return 1
  local rec
  rec="$(live_pane "$HERDR_PANE_ID")" || return 1
  printf '%s' "$rec" | jq -r '.terminal_title_stripped'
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
AUTOMATER_TITLE="MML Automater"

# A Herdr restart restores pane names and titles (mml-coder*, mml-reviewer*, "MML Coder 2", ...; the retired
# mml-automater too) but not per-pane env, so a worker pane can come back with MML_ROLE unset and, as the
# automater did on 2026-10-17, with no agent name at all (a nameless pane ran this script and built the columns
# around itself); the pane name and the session title are the authoritative checks, MML_ROLE only a
# fast-path hint. Per review finding P1: if the name lookup itself fails (herdr unreachable), that
# must abort should_run(), not fall through to orchestrator mode -- acting as orchestrator is
# destructive (it closes and recreates the whole team), so ambiguity must block, not default through.
# Any coder / reviewer name or title is refused by pattern, so a future coder5 or reviewer4 pane never runs it.
should_run() {
  [[ "${HERDR_ENV:-}" == "1" ]] || return 1
  [[ -v MML_ROLE ]] && return 1
  local name title
  if ! name="$(get_own_name)" || ! title="$(get_own_title)"; then
    log "should_run: could not confirm our own pane's identity (herdr lookup failed); refusing to run"
    return 1
  fi
  case "$name" in
    mml-coder*|mml-reviewer*|mml-automater) return 1 ;;
    "$TEAM_PREFIX"-coder*|"$TEAM_PREFIX"-reviewer*|"$AUTOMATER_NAME") return 1 ;;
  esac
  case "$title" in
    "MML Automater"*|"MML Coder"*|"MML Reviewer"*) return 1 ;;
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

# Succeeds only if pane $1 is positively NOT the retired mml-automater (named so, or titled "MML Automater"): that
# pane must never be closed, whatever pane_id/terminal_id a recorded entry carries. Fails closed: identity
# must be positively established. The pane TITLE is read first, with `pane get`, which answers even while the agent is
# not registered (a Herdr restart restores the title but not the agent name, and the SessionStart hook runs before the
# registration): a title that starts with "MML Automater", an unusable lookup (anything but a well-formed pane record
# for that pane or the documented `pane_not_found`) all count as "might be". Then `agent get`: the documented
# `agent_not_found` error (a bare, nameless shell) or a well-formed agent record for that pane (strict_rec agent: a name
# that is a string or null/absent, a title that is a string) whose name isn't mml-automater and whose title isn't
# "MML Automater". Anything else counts as "might be", so callers leave the pane alone. A pane that no longer exists is
# not the automater.
pane_is_not_automater() {
  local out ec=0 rec title name
  rec="$(live_pane "$1")" || ec=$?
  [[ "$ec" -eq 2 ]] && return 0
  [[ "$ec" -ne 0 ]] && return 1
  title="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
  case "$title" in "$AUTOMATER_TITLE"*) return 1 ;; esac
  ec=0
  out="$(herdr agent get "$1" 2>&1)" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    [[ "$(error_code "$out")" == "agent_not_found" ]] && return 0
    return 1
  fi
  rec="$(printf '%s' "$out" | strict_rec agent)" || return 1
  [[ "$(printf '%s' "$rec" | jq -r '.pane_id')" == "$1" ]] || return 1
  title="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
  case "$title" in "$AUTOMATER_TITLE"*) return 1 ;; esac
  name="$(printf '%s' "$rec" | jq -r 'if (.name | type) == "string" then .name else "" end')"
  [[ "$name" != "$AUTOMATER_NAME" && "$name" != "mml-automater" ]]
}

# safe_close PANE TERMINAL LABEL: the one place a pane is closed (name-based pass, orphan pass, failure trap). PANE and
# TERMINAL are the identity we expect (from a list, the state file or the split that created it); a list snapshot is only
# discovery, so a FRESH `pane get` immediately before the close must return a well-formed record with exactly this
# pane_id and terminal_id, the pane must not be our own, and pane_is_not_automater must hold. Returns 0 closed, 2 the
# pane is already gone (nothing to close), 1 left alone (identity not proven: our own pane, an unusable or failed lookup,
# another terminal, the automater or a maybe-automater), 3 the close itself failed.
safe_close() {
  local pane="$1" term="$2" label="$3" rec ec=0
  if [[ -z "$pane" || -z "$term" ]]; then
    log "$label: no usable pane/terminal identity ('$pane' '$term'); leaving it alone"
    return 1
  fi
  if [[ "$pane" == "${HERDR_PANE_ID:-}" ]]; then
    log "$label: skipping our own pane $pane"
    return 1
  fi
  rec="$(live_pane "$pane")" || ec=$?
  if [[ "$ec" -eq 2 ]]; then
    log "$label: pane $pane no longer exists; nothing to close"
    return 2
  fi
  if [[ "$ec" -ne 0 ]]; then
    log "$label: WARN identity lookup for $pane failed or is unusable; never closing it (leaving it alone)"
    return 1
  fi
  if [[ "$(printf '%s' "$rec" | jq -r '.terminal_id')" != "$term" ]]; then
    log "$label: pane $pane's live terminal ($(printf '%s' "$rec" | jq -r '.terminal_id')) no longer matches what we expect ($term); leaving it alone"
    return 1
  fi
  if ! pane_is_not_automater "$pane"; then
    log "$label: pane $pane is (or might be) ${AUTOMATER_NAME}; never closing it"
    return 1
  fi
  run_herdr herdr pane close "$pane" >/dev/null || return 3
  log "$label: closed $pane"
}

# EXIT trap: if we die (or the shell exits some other nonzero way) after step 3 has started
# creating panes, close whatever this run created rather than leaving it orphaned for the next
# run to clean up by name (it won't have a name yet if the agent start itself is what failed).
# A no-op before step 3 (created_pane_ids is still empty) and after a successful run (setup_ok=1).
# Per review finding P1: a saved pane_id is not enough evidence on its own -- if Herdr restarted
# during setup, that id could now denote an unrelated (or even our own) pane, so safe_close re-checks pane_id
# AND terminal_id against a fresh `herdr pane get` immediately before each close, exactly like
# step 2b does for panes recorded in STATE_FILE. If that identity lookup itself fails, leave the
# pane alone rather than risk closing the wrong one.
cleanup_on_failure() {
  local ec=$?
  [[ "$setup_ok" == "1" ]] && return
  [[ "${#created_pane_ids[@]}" -eq 0 ]] && return
  log "cleanup: run failed (exit $ec) after creating ${#created_pane_ids[@]} pane(s); revalidating identity before closing"
  local entry
  for entry in "${created_pane_ids[@]}"; do
    safe_close "${entry%% *}" "${entry#* }" "cleanup" || true
  done
}
trap cleanup_on_failure EXIT
# A signal runs the EXIT trap too (the panes created so far are closed): bash only does that for a trap'd signal.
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
# the whole list must parse (strict_list): a half-read registry is not a basis for closing anything
agents_json="$(printf '%s' "$list_json" | strict_list agents)" || die "herdr agent list: unusable answer; closing nothing"
for name in "${close_names[@]}"; do
  holders="$(printf '%s' "$agents_json" | jq -c --arg n "$name" '[.[] | select(.name == $n)]')"
  case "$(printf '%s' "$holders" | jq 'length')" in
    0) log "no existing $name agent"; continue ;;
    1) ;;
    *) die "more than one agent holds the name $name: $holders; closing nothing" ;;
  esac
  pane_id="$(printf '%s' "$holders" | jq -r '.[0].pane_id')"
  terminal_id="$(printf '%s' "$holders" | jq -r '.[0].terminal_id')"
  log "closing existing $name pane $pane_id"
  # the list only discovers the holder: safe_close needs a fresh pane get with this pane_id and terminal_id, the pane is
  # not our own and not the (maybe-)automater; a pane that cannot be proven is not closed, and then the run stops
  # rather than build a second team beside it
  rc=0
  safe_close "$pane_id" "$terminal_id" "existing $name" || rc=$?
  case "$rc" in
    0) closed_pane_ids["$pane_id"]=1 ;;
    2) ;;
    *) die "existing $name pane $pane_id could not be closed safely (identity not proven or close failed); stopping" ;;
  esac
done

# Step 2b: close orphans the name-based pass above can't see. If a worker's agent process exited
# (e.g. Codex self-updating and quitting), its pane survives as a nameless bare shell forever --
# `herdr agent list` no longer knows about it. We recorded pane_id+terminal_id for every pane we
# created in STATE_FILE; a live pane matching BOTH is safe to close (pane_ids can be reused after
# a Herdr restart, so pane_id alone isn't enough evidence it's the same pane), as long as it isn't
# our own pane, isn't the retired mml-automater (by name or title) and wasn't already closed above.
kept_records=()
if [[ -s "$STATE_FILE" ]]; then
  log "checking $STATE_FILE for orphaned panes from previous runs"
  live_panes_raw="$(run_herdr herdr pane list)" || die "herdr pane list"
  # an unusable pane list makes every record unknown: nothing is closed and every record is kept for a later run
  live_panes_json="$(printf '%s' "$live_panes_raw" | strict_list panes)" || live_panes_json=""
  [[ -n "$live_panes_json" ]] || log "WARN: the pane list is unusable; closing no orphans this run (their records are kept)"
  while IFS= read -r record_line || [[ -n "$record_line" ]]; do
    [[ -n "${record_line//[[:space:]]/}" ]] || continue
    read -r old_role old_pane_id old_terminal_id old_extra <<< "$record_line"
    if [[ -z "$old_role" || -z "$old_pane_id" || -z "$old_terminal_id" || -n "$old_extra" ]]; then
      log "WARN: dropping an unusable record in $STATE_FILE (expected 'role pane_id terminal_id'): $record_line"
      continue
    fi
    [[ -n "${closed_pane_ids[$old_pane_id]:-}" ]] && continue
    [[ "$old_pane_id" == "${HERDR_PANE_ID:-}" ]] && continue
    if [[ -z "$live_panes_json" ]]; then
      kept_records+=("$old_role $old_pane_id $old_terminal_id")
      continue
    fi
    # the live terminal of that pane id in the discovery snapshot: exactly one entry, else nothing matches
    live_terminal_id="$(printf '%s' "$live_panes_json" | jq -r --arg p "$old_pane_id" \
      '[.[] | select(.pane_id == $p) | .terminal_id] | if length == 1 then .[0] else "" end')"
    if [[ ( "$old_role" == "$CODER2_NAME" && "$coder2_enabled" != "1" ) \
        || ( "$old_role" == "$CODER3_NAME" && "$coder3_enabled" != "1" ) \
        || ( "$old_role" == "$CODER4_NAME" && "$coder4_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER2_NAME" && "$reviewer2_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER3_NAME" && "$reviewer3_enabled" != "1" ) ]]; then
      # this worker is not part of this run (disabled, or no usable worktree): a live pane that matches its record
      # is the user's ongoing work, not an orphan. Keep the record for a later run that has it again.
      if [[ -n "$live_terminal_id" && "$live_terminal_id" == "$old_terminal_id" ]]; then
        log "leaving recorded $old_role pane $old_pane_id alone ($old_role is not part of this run); keeping its record"
        kept_records+=("$old_role $old_pane_id $old_terminal_id")
      fi
      continue
    fi
    if [[ -n "$live_terminal_id" && "$live_terminal_id" == "$old_terminal_id" ]]; then
      log "closing orphaned $old_role pane $old_pane_id (terminal $old_terminal_id) from a previous run"
      rc=0
      safe_close "$old_pane_id" "$old_terminal_id" "orphan $old_role" || rc=$?
      case "$rc" in
        0) closed_pane_ids["$old_pane_id"]=1 ;;
        3) die "herdr pane close $old_pane_id (orphan $old_role)" ;;
      esac
    fi
  done < "$STATE_FILE"
else
  log "no $STATE_FILE yet (first run, or nothing recorded)"
fi

# Truncate now: step 3 below appends this run's own panes fresh as it creates them.
: > "$STATE_FILE"
for rec in "${kept_records[@]}"; do printf '%s\n' "$rec" >> "$STATE_FILE"; done

# Step 2c: the retired mml-automater (tools/session_cycle.py replaced it). A pane still named so, or titled
# exactly "MML Automater" (a Herdr restart can restore the title but not the name), is never closed, moved or
# renamed here: it is only reported, and the orchestrator closes it by hand once the cycle is verified. While it
# stays in our tab the worker columns are split off the orchestrator beside it and the layout is not tidy.
warn_if_automater() {
  local panes pane warned=" " pl title rec
  # only reports (WARN), decides nothing: a name or title that is not a string simply does not match here, and every
  # other pane is then read through the strict `pane get` below
  panes="$(printf '%s' "$agents_json" | jq -r --arg n "$AUTOMATER_NAME" --arg t "$AUTOMATER_TITLE" --arg o "${HERDR_PANE_ID:-}" \
    '.[] | select(.pane_id != $o and (((.name | type) == "string" and .name == $n) or ((.terminal_title_stripped | type) == "string" and (.terminal_title_stripped | startswith($t))))) | .pane_id' 2>/dev/null)" || panes=""
  for pane in $panes; do
    warned+="$pane "
    log "WARN: pane $pane is the retired $AUTOMATER_NAME (titled \"$AUTOMATER_TITLE\" or named so); leaving it alone, never closing it. Close it by hand when the cycle (tools/session_cycle.py) is verified; until then the layout is not tidy"
  done
  # a titled pane whose agent is not registered is not in `agent list`: read every other pane's title too
  if ! pl="$(herdr pane list 2>/dev/null | strict_list panes | jq -r '.[].pane_id')"; then
    log "WARN: could not list the panes to look for an unregistered retired $AUTOMATER_NAME"
    return 0
  fi
  for pane in $pl; do
    [[ "$pane" == "${HERDR_PANE_ID:-}" || "$warned" == *" $pane "* ]] && continue
    if ! rec="$(live_pane "$pane")"; then
      log "WARN: could not read the title of pane $pane (a retired $AUTOMATER_NAME would not be reported)"
      continue
    fi
    title="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
    case "$title" in
      "$AUTOMATER_TITLE"*) log "WARN: pane $pane is the retired $AUTOMATER_NAME (titled \"$AUTOMATER_TITLE\", its agent not registered); leaving it alone, never closing it. Close it by hand when the cycle (tools/session_cycle.py) is verified; until then the layout is not tidy" ;;
    esac
  done
}
warn_if_automater

# The grid is built so that all columns have the same width and all panes of a column the same height, so the
# expected ratio of a split follows from where it sits. With C worker columns the tree is a chain of right
# splits, orchestrator column | (column 0 | (column 1 | ...)): the root split (its origin, the top-left pane, is
# the orchestrator) holds 1 of C+1 columns, the right split whose origin is the top pane of worker column j
# holds 1 of C-j; every down split (the two workers of a column) is 0.5. After the
# splits, fix every split whose stored ratio is off its expected one (beyond a small tolerance for integer cell
# rounding): one per pass with `pane resize` on the pane at that split's origin, moving its edge by the
# difference (--amount is a ratio delta, not an absolute: verified 2026-10-02), then re-read; give up with a WARN
# after a few passes or on any error. Only splits made of our own panes are judged (the orchestrator and the
# workers): a split that also holds some other pane of the tab (a leftover automater, a third pane) is the user's
# and is left alone.
LAYOUT_TOLERANCE=0.02
LAYOUT_PASSES=8   # the full grid has six splits (three columns, three pairs), each fixed in a pass of its own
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
  ours_json="$(printf '%s\n' "$HERDR_PANE_ID" "${w_pane[@]}" | jq -R . | jq -sc .)"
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
# leaves it alone in its column, full height; a lane with neither is dropped. The orchestrator is alone in its
# column, so the first split (it, to the right) is a full-height one. MML_ROLE is only a fast-path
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
  local label="$1" role="$2" target="$3" direction="$4" ratio="$5" dir="$6" env_role="$7" json rec
  log "splitting pane $direction of $target for $label"
  json="$(run_herdr herdr pane split --pane "$target" --direction "$direction" --ratio "$ratio" --cwd "$dir" --env MML_ROLE="$env_role" --no-focus)" \
    || die "herdr pane split ($label)"
  # the answer must be a well-formed pane (strict ids: nonempty string pane_id and terminal_id, whitespace-free) that is
  # not our own pane, or the run stops: an identity that cannot be parsed can never be recorded or closed later
  rec="$(printf '%s' "$json" | strict_rec ids pane)" || die "could not parse $label pane_id/terminal_id from: $json"
  new_pane="$(printf '%s' "$rec" | jq -r '.pane_id')"
  new_terminal="$(printf '%s' "$rec" | jq -r '.terminal_id')"
  [[ "$new_pane" != "${HERDR_PANE_ID:-}" ]] || die "$label pane_id $new_pane is our own pane: $json"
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
  [[ "$(error_code "$1")" == "agent_not_running" ]]
}

is_agent_name_taken_error() {
  [[ "$(error_code "$1")" == "agent_name_taken" ]]
}

# Succeeds only if the live registry shows mml-reviewer held by exactly the pane this run created:
# pane_id AND terminal_id must both match reviewer_pane/reviewer_terminal (a pane_id alone could
# denote a different pane after a Herdr restart), and it must be the only holder. Any failed or
# unparseable lookup counts as "not ours" -- ambiguity must never clear somebody else's name.
reviewer_name_held_by_our_pane() {
  local state
  state="$(reviewer_name_holder_state)" || return 1
  [[ "$state" == "ours" ]]
}

# Prints who holds mml-reviewer right now: "free" (nobody), "ours" (exactly our reviewer pane and
# terminal) or "other" (anything else, incl. several holders). Fails on a failed lookup or any malformed
# entry (the validation of reviewer_pane_is_vacant), so ambiguity is never read as "free".
reviewer_name_holder_state() {
  local list
  list="$(herdr agent list 2>/dev/null | strict_list agents)" || return 1
  printf '%s' "$list" | jq -r --arg p "$rv_pane" --arg t "$rv_terminal" --arg n "$rv_name" '
    [.[] | select(.name == $n)]
    | if length == 0 then "free"
      elif length == 1 and .[0].pane_id == $p and .[0].terminal_id == $t then "ours"
      else "other" end'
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
  [[ "$(error_code "$1")" == "agent_prompt_stalled" ]]
}

# agent_not_found from `agent prompt mml-reviewer`: nothing is registered under that name (the dead
# Codex's registration is already gone). Only ever retried after reviewer_pane_is_vacant().
is_agent_not_found_error() {
  [[ "$(error_code "$1")" == "agent_not_found" ]]
}

# Succeeds only if reviewer_pane still exists with the terminal_id this run recorded for it (a pane_id
# alone could denote a different pane after a Herdr restart). A failed or unparseable lookup is "no".
reviewer_pane_is_ours() {
  local rec
  rec="$(live_pane "$rv_pane")" || return 1
  [[ "$(printf '%s' "$rec" | jq -r '.terminal_id')" == "$rv_terminal" ]]
}

# Succeeds only if our reviewer pane is intact AND `herdr agent list` positively shows no live agent
# at all: nobody holds the name mml-reviewer (anywhere) and nothing is registered on our pane. That is
# the one state in which agent_not_found means "the Codex we started has gone" and a restart in the same
# pane cannot collide with anything. Any other state (the name held by another pane, an agent on our
# pane, our pane gone, a failed lookup) is ambiguous: it blocks, it never defaults through.
reviewer_pane_is_vacant() {
  local list n
  reviewer_pane_is_ours || return 1
  # strict_list: every entry an object with ids and a name that is absent (herdr omits it for an unnamed agent), null or a
  # string; anything else makes the whole lookup ambiguous (jq treats missing fields and fields of null as null, which
  # would silently read as "not ours")
  list="$(herdr agent list 2>/dev/null | strict_list agents)" || return 1
  n="$(printf '%s' "$list" | jq -r --arg p "$rv_pane" --arg n "$rv_name" '[.[] | select(.name == $n or .pane_id == $p)] | length')" || return 1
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
  local rec title
  rec="$(herdr agent get "$rv_name" 2>/dev/null | strict_rec agent)" || return 1
  [[ "$(printf '%s' "$rec" | jq -r '.pane_id')" == "$rv_pane" ]] || return 1
  title="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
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
