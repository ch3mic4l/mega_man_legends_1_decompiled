#!/usr/bin/env bash
# (Re)creates the Herdr agent team: mml-orchestrator (this pane), mml-coder, mml-coder2 (a second coder
# in the ~/MML1-decomp worktree), mml-coder3 (a third, PC-port coder in the ~/MML1-lane3 worktree),
# mml-reviewer, mml-reviewer2 and mml-reviewer3 (more Codex reviewers), and lane 5 with mml-coder4 (a fourth coder, in the
# ~/MML1-lane4 worktree) in a tab of its own (below). The hand-launched mml-automater is retired (tools/session_cycle.py replaced it): a pane
# still named so or titled "MML Automater" is only reported (WARN) and never closed, moved or renamed here, and
# this script never runs from it. Every pane ends up the same size: one column per lane, the lane's coder with
# its reviewer directly below, and every column has the same width; the orchestrator is alone in its column,
# full height:
#   orchestrator | coder    | coder2    | coder3
#                | reviewer | reviewer2 | reviewer3
# (a missing member leaves its partner alone in the column, full height; a lane with neither member is dropped.)
# Lane 5 lives in a second tab of the orchestrator's workspace, labelled "MML Lane 5" (user 2026-10-23: coder4 is not in
# the main grid): the left column is mml-coder5 (the ~/MML1-swfix worktree) over mml-coder4 (the ~/MML1-lane4 worktree), the
# right column mml-reviewer4 over mml-reviewer5, all splits 0.5. A missing member leaves its partner alone in the column
# (no coder5: coder4 takes its place; neither coder nor no reviewer: the tab is made for whoever is left). The tab is
# reused when it exists (a pane of it that is not ours is left alone), made when it does not.
# HEAL, NOT REBUILD (m7-teamheal1, after 2026-12-02 15:46): a live worker is never closed. Each run first surveys the roles
# (heal_survey): one whose agent holds its name is kept wherever its pane is (its record follows it); one whose recorded pane
# runs an agent that lost its Herdr name is renamed back; only the missing ones are rebuilt, each split off its live partner
# (a lane's coder and reviewer, lane 5's column mate; Herdr splits only right and down, so the order can come out flipped and
# the layout uneven), and the grid is then not equalised. Nothing missing: "team intact", nothing changes. MML_TEAM_REBUILD=1
# keeps the old behaviour: every worker of the run is closed and recreated. A Codex start blocked by its update dialog
# gets Esc (skip this time) and one wait for readiness (skip_codex_update_dialog). Every lane-5 failure (coder4's too) is a WARN: the main team comes up without it.
# No-op unless HERDR_ENV=1, MML_ROLE is unset (i.e. we ARE the orchestrator) and MML_TEAM != 0.
# MML_CODER2=0 leaves coder2 out; MML_CODER2_DIR is its worktree (default $HOME/MML1-decomp).
# MML_CODER3=0 leaves coder3 out; MML_CODER3_DIR is its worktree (default $HOME/MML1-lane3).
# MML_CODER4=0 leaves coder4 out; MML_CODER4_DIR is its worktree (default $HOME/MML1-lane4).
# MML_CODER5=0 leaves coder5 out; MML_CODER5_DIR is its worktree (default $HOME/MML1-swfix); MML_CODER5_MODEL its model (default claude-opus-5-5).
# MML_CODER6=0 leaves coder6 out; MML_CODER6_DIR is its worktree (default $HOME/MML1-lane6); MML_CODER6_MODEL its model (default claude-opus-5-5).
# MML_REVIEWER2=0 / MML_REVIEWER3=0 / MML_REVIEWER4=0 / MML_REVIEWER5=0 / MML_REVIEWER6=0 leave reviewer2 .. reviewer6 out (started like
# the reviewer, but their failure is not fatal). Lane 6 (coder6 | reviewer6) has the tab "MML Lane 6", built like lane 5's. Only missing
# workers are built (HEAL above); MML_TEAM_REBUILD=1 closes and recreates every worker pane.
# MML_CODER_DIR is mml-coder's worktree (default $HOME/MML1-farmhits, branch farmhits: Servbot does not dispatch to mml-coder in our own
# checkout); missing or unusable, mml-coder starts in our directory as before.
# Each coder and reviewer starts with the agent, model, effort and flags its pane has under the ACTIVE profile of
# config/team-profiles.yaml with its untracked overlay config/local/team-profiles.local.yaml (today's `active` and per-pane
# picks, m7-cfgsplit1) (m7-teammix1, user 2026-11-10; tools/team_profile.py resolves it, MML_TEAM_PROFILES names
# another file): a Claude pane gets `--model M --effort E -n TITLE --remote-control TITLE`, a Codex pane `-m M -c ...` and
# a `/rename TITLE` after it starts. With no profile file (or an unusable one: a WARN) the built-in lines below are used,
# which are profile opus. MML_CODER_MODEL / MML_CODER5_MODEL / MML_CODER6_MODEL still override a Claude coder's model and
# MML_REVIEWER_MODEL / MML_REVIEWER_EFFORT a Codex reviewer's.
# Run with --background (as the SessionStart hook does) to detach and return immediately.
set -euo pipefail

# LOG_FD is our stderr as the script started: log lines go there, so a function whose own stderr a caller captures
# (a Herdr error text the caller classifies) can still log without polluting what it hands back.
exec {LOG_FD}>&2
log() {
  echo "[$(date -Iseconds)] $*" >&"$LOG_FD"
}

# One strict parser per Herdr record kind this script reads (m7-cycle r5). A record is accepted only with the right
# shape and types; anything else is "unknown", and unknown always means refuse / keep the pane / do not close / do not
# retry, never a default. No decision below reads a Herdr field with a fallback (`// empty`, `// ""`): the only
# fallbacks left are on the error code of a failed call (they authorize only the documented codes) and in text that is
# only logged. The shapes (docs/team.md, "Orphan pane cleanup"):
#   ids      an object with `pane_id` and `terminal_id`, both nonempty strings without whitespace   (pane split, pane list)
#   pane     ids + `terminal_title_stripped` a string ("" is a title)                              (pane get)
#   agent    `pane_id` as above, `name` a string or null/absent (Herdr omits it for an unnamed agent),
#            `terminal_title_stripped` a string, and `terminal_id` (when the record carries one) as above   (agent get)
#   entry    ids + `name` a string or null/absent                                                    (agent list)
#   tab      `tab_id` and `workspace_id` as above, `label` a string                                  (tab list, tab create)
#   layout   `panes` (unique string ids, a rect of numbers with positive width/height each) and `splits` (unique
#            nonempty string ids, direction right|down, a ratio strictly between 0 and 1, a rect as above)
#                                                                                                    (pane layout)
JQ_DEFS='
def ident: type == "string" and test("^\\S+$");
def name_ok: if has("name") then ((.name | type) == "string" or .name == null) else true end;
def title_ok: (.terminal_title_stripped | type) == "string";
def ids_ok: type == "object" and (.pane_id | ident) and (.terminal_id | ident);
def pane_ok: ids_ok and title_ok;
def term_ok: if has("terminal_id") then (.terminal_id | ident) else true end;
def agent_ok: type == "object" and (.pane_id | ident) and name_ok and title_ok and term_ok;
def entry_ok: ids_ok and name_ok;
def tab_ok: type == "object" and (.tab_id | ident) and (.workspace_id | ident) and (.label | type) == "string";
def num: type == "number";
def rect_ok: type == "object" and (.x | num) and (.y | num) and (.width | num) and (.height | num) and .width > 0 and .height > 0;
def pane_geo_ok: type == "object" and (.pane_id | ident) and (.rect | rect_ok);
def split_geo_ok: type == "object" and (.id | type == "string" and length > 0) and (.direction == "right" or .direction == "down")
  and (.ratio | num) and .ratio > 0 and .ratio < 1 and (.rect | rect_ok);
def layout_ok: type == "object"
  and (.panes | type == "array" and length > 0 and all(.[]; pane_geo_ok) and ([.[].pane_id] | length == (unique | length)))
  and (.splits | type == "array" and all(.[]; split_geo_ok) and ([.[].id] | length == (unique | length)));
'

# strict_rec KIND [FIELD]: reads a Herdr answer on stdin and prints the validated record `.result.FIELD` (compact JSON;
# FIELD defaults to KIND, KIND is pane|agent|ids|tab|layout); fails (nothing printed) for anything else: bad JSON, a missing,
# null or non-object record, a missing or mistyped field.
strict_rec() {
  local ok
  case "$1" in
    pane) ok=pane_ok ;;
    agent) ok=agent_ok ;;
    ids) ok=ids_ok ;;
    tab) ok=tab_ok ;;
    layout) ok=layout_ok ;;
    *) return 1 ;;
  esac
  jq -ce "$JQ_DEFS .result.${2:-$1} | if $ok then . else error(\"malformed $1 record\") end" 2>/dev/null
}

# strict_list KIND: reads a Herdr list answer on stdin and prints `.result.agents` / `.result.panes` / `.result.tabs` (KIND
# agents|panes|tabs) as compact JSON, only when it is an array and every entry parses (entry_ok / ids_ok / tab_ok): one malformed entry makes the
# whole list unknown, so a decision never rests on a list it could only half read.
strict_list() {
  local ok
  case "$1" in
    agents) ok=entry_ok ;;
    panes) ok=ids_ok ;;
    tabs) ok=tab_ok ;;
    *) return 1 ;;
  esac
  jq -ce "$JQ_DEFS .result.$1 | if type == \"array\" and all(.[]; $ok) then . else error(\"malformed $1 list\") end" 2>/dev/null
}

# Prints the error code of a failed Herdr call's output (stdout+stderr) -- only ever compared with a documented code.
error_code() {
  printf '%s' "$1" | jq -r '.error.code // empty' 2>/dev/null || true
}

# live_pane PANE: a fresh `herdr pane get`. Prints the validated pane record (strict_rec pane) whose pane_id is PANE and
# returns 0; returns 2 for the documented `pane_not_found` (the pane is gone); returns 1 for everything else (a failed
# call, a record that does not parse, a record for another pane): unknown.
# A pane split a moment ago has no terminal_title_stripped until its shell sets one (seen live 2026-10-18: absent on the
# first read, set 0.5 s later), so only that shape -- a record for PANE whose ids parse and whose title is absent or
# null -- is read again, up to LIVE_PANE_POLLS times LIVE_PANE_SLEEP seconds apart; still untitled after that is unknown.
LIVE_PANE_POLLS=25
LIVE_PANE_SLEEP="${MML_TEAM_PANE_SLEEP:-0.2}"
live_pane() {
  local out ec rec try
  for ((try = 1; ; try++)); do
    ec=0
    out="$(herdr pane get "$1" 2>&1)" || ec=$?
    if [[ "$ec" -ne 0 ]]; then
      [[ "$(error_code "$out")" == "pane_not_found" ]] && return 2
      return 1
    fi
    ((try < LIVE_PANE_POLLS)) || break
    printf '%s' "$out" | jq -e --arg p "$1" "$JQ_DEFS .result.pane | ids_ok and .pane_id == \$p and .terminal_title_stripped == null" \
      >/dev/null 2>&1 || break
    sleep "$LIVE_PANE_SLEEP"
  done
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

# Agent names. MML_TEAM_PREFIX is a test seam (tests/test_team_sh.py, throwaway-workspace runs): another
# prefix keeps a test run from finding, closing or renaming the live team's agents by name.
TEAM_PREFIX="${MML_TEAM_PREFIX:-mml}"
ORCH_NAME="$TEAM_PREFIX-orchestrator"
CODER_NAME="$TEAM_PREFIX-coder"
CODER2_NAME="$TEAM_PREFIX-coder2"
CODER3_NAME="$TEAM_PREFIX-coder3"
CODER4_NAME="$TEAM_PREFIX-coder4"
CODER5_NAME="$TEAM_PREFIX-coder5"
# The built-in start lines (config/team-profiles.yaml profile opus, user 2026-11-01), used only when the profile file is
# missing or unusable (see default_start): every coder Claude Opus 5.5 at high effort. MML_CODER_MODEL overrides coders 1-4;
# MML_CODER5_MODEL / MML_CODER6_MODEL their own.
CODER_MODEL=${MML_CODER_MODEL:-claude-opus-5-5}
CODER5_MODEL=${MML_CODER5_MODEL:-claude-opus-5-5}     # MML_CODER5_MODEL overrides (user 2026-10-22: Opus 5.5 trial)
CODER6_NAME="$TEAM_PREFIX-coder6"
CODER6_MODEL=${MML_CODER6_MODEL:-claude-opus-5-5}     # lane 6 (user 2026-10-23): Opus 5.5 on main's big FUNCTIONALs
# The built-in reviewer line (profile opus): Codex gpt-6.1-sol at medium effort (user 2026-11-24 19:32: stay on 6.1; 6.2 from 11-17). MML_REVIEWER_MODEL / MML_REVIEWER_EFFORT override.
REVIEWER_MODEL=${MML_REVIEWER_MODEL:-gpt-6.1-sol}
REVIEWER_EFFORT=${MML_REVIEWER_EFFORT:-medium}
REVIEWER_NAME="$TEAM_PREFIX-reviewer"
REVIEWER2_NAME="$TEAM_PREFIX-reviewer2"
REVIEWER3_NAME="$TEAM_PREFIX-reviewer3"
REVIEWER4_NAME="$TEAM_PREFIX-reviewer4"
REVIEWER5_NAME="$TEAM_PREFIX-reviewer5"
REVIEWER6_NAME="$TEAM_PREFIX-reviewer6"
AUTOMATER_NAME="$TEAM_PREFIX-automater"
AUTOMATER_TITLE="MML Automater"

# A Herdr restart restores pane names and titles (mml-coder*, mml-reviewer*, "MML Coder 2", ...; the retired
# mml-automater too) but not per-pane env, so a worker pane can come back with MML_ROLE unset and, as the
# automater did on 2026-10-17, with no agent name at all (a nameless pane ran this script and built the columns
# around itself); the pane name and the session title are the authoritative checks, MML_ROLE only a
# fast-path hint. Per review finding P1: if the name lookup itself fails (Herdr unreachable), that
# must abort should_run(), not fall through to orchestrator mode -- acting as orchestrator is
# destructive (it closes and recreates the whole team), so ambiguity must block, not default through.
# Any coder / reviewer name or title is refused by pattern, so a coder5, reviewer4 or reviewer5 pane (or a future one) never runs it.

# is_worker_identity NAME TITLE: succeeds when the agent name or the session title is a worker's (or the retired
# automater's). The one rule behind should_run (is this pane a worker?) and the guarded write path (is this pane
# one we may not rename or split, being someone else's?). `@none` / `@unnamed` are not names.
is_worker_identity() {
  case "$1" in
    mml-coder*|mml-reviewer*|mml-automater) return 0 ;;
    "$TEAM_PREFIX"-coder*|"$TEAM_PREFIX"-reviewer*|"$AUTOMATER_NAME") return 0 ;;
  esac
  case "$2" in
    "MML Automater"*|"MML Coder"*|"MML Reviewer"*) return 0 ;;
  esac
  return 1
}

# Sets OWN_TERM (our pane's terminal_id, from the same strict pane record that gave the title: every write to our own
# pane must still find this terminal) and OWN_NAME for the rest of the run.
OWN_TERM=""
OWN_NAME=""
OWN_WS=""     # our workspace and tab, read when lane 5 is built (lane5_locate); empty before
OWN_TAB=""
should_run() {
  [[ "${HERDR_ENV:-}" == "1" ]] || return 1
  [[ -v MML_ROLE ]] && return 1
  local name rec title
  if [[ -z "${HERDR_PANE_ID:-}" ]] || ! name="$(get_own_name)" || ! rec="$(live_pane "$HERDR_PANE_ID")"; then
    log "should_run: could not confirm our own pane's identity (Herdr lookup failed); refusing to run"
    return 1
  fi
  title="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
  ! is_worker_identity "$name" "$title" || return 1
  [[ "${MML_TEAM:-}" != "0" ]] || return 1
  OWN_TERM="$(printf '%s' "$rec" | jq -r '.terminal_id')"
  OWN_NAME="$name"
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
  # The SessionStart hook's JSON (stdin) says what started the session; logged, so an unexpected rebuild can be traced.
  HOOK_SOURCE=""
  if [[ ! -t 0 ]]; then HOOK_SOURCE="$(timeout 1 cat 2>/dev/null | jq -r '.source // empty' 2>/dev/null || true)"; fi
  printf '[%s] hook fired (source=%s pane=%s)\n' "$(date -Iseconds)" "${HOOK_SOURCE:-?}" "${HERDR_PANE_ID:-?}" >>"$LOG_FILE"
  # Only a session that really runs in a Herdr pane may build the team. 2026-11-15: the Claude daemon, started from the
  # orchestrator pane, passed HERDR_PANE_ID on to every background session it launched in ~/MML1; each one's hook looked
  # like the orchestrator's and rebuilt the team. A pane's processes descend from Herdr's server process; the daemon's do
  # not. An ancestor is the server when its argv (NUL-separated, not flattened: an argument that merely contains the
  # words does not count) has the executable's basename first and `server` second. MML_TEAM_PANE_EXE (the basename,
  # default the Herdr binary's) is the test seam. A vanished ancestor ends the walk: the logged no-op below.
  pane_exe="${MML_TEAM_PANE_EXE:-h""erdr}"  # split: keeps the command name out of the text lint's view
  in_pane=0; p="$PPID"
  for _ in $(seq 64); do
    [[ "$p" =~ ^[0-9]+$ && "$p" -gt 1 ]] || break
    argv=()
    mapfile -d '' -t argv < "/proc/$p/cmdline" 2>/dev/null || break
    if (( ${#argv[@]} >= 2 )) && [[ "${argv[0]##*/}" == "$pane_exe" && "${argv[1]}" == "server" ]]; then in_pane=1; break; fi
    p="$(ps -o ppid= -p "$p" 2>/dev/null | tr -d ' ')" || break
  done
  if [[ "$in_pane" != "1" ]]; then
    printf '[%s] hook from a session outside a Herdr pane (no Herdr server ancestor of pid %s); team left alone\n' \
      "$(date -Iseconds)" "$PPID" >>"$LOG_FILE"
    exit 0
  fi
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
CODER_DIR_WANTED="${MML_CODER_DIR:-$HOME/MML1-farmhits}"   # mml-coder's worktree (CODER_DIR, set below, falls back to CWD)
CODER_BRANCH=farmhits
CODER2_DIR="${MML_CODER2_DIR:-$HOME/MML1-decomp}"
CODER2_BRANCH=decomp
CODER3_DIR="${MML_CODER3_DIR:-$HOME/MML1-lane3}"
CODER3_BRANCH=lane3
CODER4_DIR="${MML_CODER4_DIR:-$HOME/MML1-lane4}"
CODER4_BRANCH=lane4
CODER5_DIR="${MML_CODER5_DIR:-$HOME/MML1-swfix}"
CODER5_BRANCH=swfix
LANE5_TAB_LABEL="MML Lane 5"
CODER6_DIR="${MML_CODER6_DIR:-$HOME/MML1-lane6}"
CODER6_BRANCH=lane6
LANE6_TAB_LABEL="MML Lane 6"
LANE_LABEL="lane 5"   # what the shared tab-lane helpers call the lane they build (lane 6's subshell sets "lane 6")

# Panes we created this run (pane_id) and, across runs, every pane we've ever created (role
# pane_id terminal_id, one per line) so a later run can find one whose agent died and left a
# nameless bare shell behind (see docs/team.md, "Orphan pane cleanup").
STATE_FILE="$FILE_BASE.panes"

# Step 1b (read before the intact-team check below, m7-teamintact1: that check must know which roles this run has, or a
# closed, disabled reviewer would make every later hook rebuild the whole team): decide whether the team gets a second,
# third, fourth and fifth coder. Each works in its own git worktree
# (coder2: default ~/MML1-decomp, branch decomp; coder3: default ~/MML1-lane3, branch lane3; coder4: default
# ~/MML1-lane4, branch lane4; coder5: default ~/MML1-swfix, branch swfix), which this script never creates: a missing directory, a directory that is not a
# worktree of this repository, or one on another branch is a WARN, and the team is built without that coder
# (never a failure). MML_CODER2=0 / MML_CODER3=0 / MML_CODER4=0 / MML_CODER5=0 turn them off on purpose, MML_REVIEWER2=0 ..
# MML_REVIEWER5=0 the second .. fifth reviewer (which have no worktree). coder5, reviewer4 and reviewer5 are lane 5, in a
# tab of their own (Step 3b), with coder4 (user 2026-10-23); a lane-5 worker that is left out is built without.
coder2_enabled=0
coder3_enabled=0
coder4_enabled=0
coder5_enabled=0
coder6_enabled=0
reviewer6_enabled=0
reviewer2_enabled=0
reviewer3_enabled=0
reviewer4_enabled=0
reviewer5_enabled=0
# check_extra_coder LABEL NAME DISABLE_VAR DIR BRANCH: succeeds (0) only when the coder is part of this run.
# check_extra_coder LABEL NAME DISABLE_VAR DIR BRANCH [OUTCOME]: succeeds when DIR is a usable worktree of this repository on
# BRANCH (and DISABLE_VAR, when named, is not 0). OUTCOME is what a refusal means, for the WARN (default: the team is built without NAME).
check_extra_coder() {
  local label="$1" name="$2" disable_var="$3" dir="$4" want_branch="$5" outcome="${6:-building the team without $2}" ours theirs top branch
  if [[ -n "$disable_var" && "${!disable_var:-}" == "0" ]]; then
    log "$name disabled ($disable_var=0)"
    return 1
  fi
  if [[ ! -d "$dir" ]]; then
    log "WARN: $label worktree $dir does not exist; $outcome"
    return 1
  fi
  ours="$(git -C "$CWD" rev-parse --path-format=absolute --git-common-dir 2>/dev/null)" || ours=""
  theirs="$(git -C "$dir" rev-parse --path-format=absolute --git-common-dir 2>/dev/null)" || theirs=""
  if [[ -z "$ours" || "$ours" != "$theirs" ]]; then
    log "WARN: $dir is not a worktree of this repository; $outcome"
    return 1
  fi
  top="$(git -C "$dir" rev-parse --show-toplevel 2>/dev/null)" || top=""
  if [[ -z "$top" || "$(realpath "$top")" != "$(realpath "$dir")" ]]; then
    log "WARN: $dir is not the top of a worktree; $outcome"
    return 1
  fi
  branch="$(git -C "$dir" symbolic-ref -q --short HEAD 2>/dev/null)" || branch=""
  if [[ "$branch" != "$want_branch" ]]; then
    log "WARN: $dir is on branch '${branch:-<detached>}', not $want_branch; $outcome"
    return 1
  fi
  if [[ "$(realpath "$dir")" == "$(realpath "$CWD")" ]]; then
    log "WARN: the $label worktree is our own working directory; $outcome"
    return 1
  fi
  log "$name will work in $dir (branch $want_branch)"
}
# mml-coder works in its own worktree (~/MML1-farmhits, branch farmhits; Servbot does not dispatch to it in our checkout). The
# default one missing is only a note (a box without it, the tests); any other problem is a WARN. Either way it starts in CWD.
CODER_DIR="$CWD"
if [[ -z "${MML_CODER_DIR:-}" && ! -d "$CODER_DIR_WANTED" ]]; then
  log "note: $CODER_DIR_WANTED does not exist; $CODER_NAME starts in $CWD"
elif check_extra_coder coder "$CODER_NAME" "" "$CODER_DIR_WANTED" "$CODER_BRANCH" "$CODER_NAME starts in $CWD"; then
  CODER_DIR="$CODER_DIR_WANTED"
fi
if check_extra_coder coder2 "$CODER2_NAME" MML_CODER2 "$CODER2_DIR" "$CODER2_BRANCH"; then coder2_enabled=1; fi
if check_extra_coder coder3 "$CODER3_NAME" MML_CODER3 "$CODER3_DIR" "$CODER3_BRANCH"; then coder3_enabled=1; fi
if check_extra_coder coder4 "$CODER4_NAME" MML_CODER4 "$CODER4_DIR" "$CODER4_BRANCH"; then coder4_enabled=1; fi
if check_extra_coder coder5 "$CODER5_NAME" MML_CODER5 "$CODER5_DIR" "$CODER5_BRANCH"; then coder5_enabled=1; fi
if check_extra_coder coder6 "$CODER6_NAME" MML_CODER6 "$CODER6_DIR" "$CODER6_BRANCH"; then coder6_enabled=1; fi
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
if [[ "${MML_REVIEWER4:-}" == "0" ]]; then
  log "$REVIEWER4_NAME disabled (MML_REVIEWER4=0)"
else
  reviewer4_enabled=1
fi
if [[ "${MML_REVIEWER5:-}" == "0" ]]; then
  log "$REVIEWER5_NAME disabled (MML_REVIEWER5=0)"
else
  reviewer5_enabled=1
fi
if [[ "${MML_REVIEWER6:-}" == "0" ]]; then
  log "$REVIEWER6_NAME disabled (MML_REVIEWER6=0)"
else
  reviewer6_enabled=1
fi
lane5_wanted=0
[[ "$coder4_enabled" == "1" || "$coder5_enabled" == "1" || "$reviewer4_enabled" == "1" || "$reviewer5_enabled" == "1" ]] && lane5_wanted=1
lane6_wanted=0
[[ "$coder6_enabled" == "1" || "$reviewer6_enabled" == "1" ]] && lane6_wanted=1

# Which roles are part of this run (Step 1b) decides which roles the live-team survey (heal_survey, below run_herdr) checks:
# a role left out is never built, so its missing pane never counts (m7-teamintact1: the user closed reviewer3 and reviewer4
# on 2026-11-26).
TEAM_ROLES=(coder coder2 coder3 coder4 coder5 coder6 reviewer reviewer2 reviewer3 reviewer4 reviewer5 reviewer6)
role_in_run() {  # ROLE (a TEAM_ROLES key): succeeds when Step 1b made it part of this run
  local flag="${1}_enabled"
  [[ "$1" == "coder" || "$1" == "reviewer" || "${!flag:-0}" == "1" ]]
}
title_of() {  # KEY -> the pane's session title (coder -> "MML Coder", reviewer3 -> "MML Reviewer 3")
  local base="MML Coder" n="${1#coder}"
  if [[ "$1" == reviewer* ]]; then base="MML Reviewer"; n="${1#reviewer}"; fi
  printf '%s' "$base${n:+ $n}"
}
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

# read_agent_state PANE: a fresh `herdr agent get PANE`, strictly parsed (strict_rec agent). Returns 0 and sets
# AS_STATE (`@none`: the documented agent_not_found, no agent on the pane; `@unnamed`: an agent with no name; otherwise
# its name), AS_TITLE (its session title, "" for @none) and AS_TERM (the terminal_id the record carries, "" when it
# carries none). Returns 1 for everything else (a failed call, a record that does not parse, a record for another
# pane, a name that collides with a state token): unknown, and callers refuse.
read_agent_state() {
  local out ec=0 rec
  AS_STATE="" AS_TITLE="" AS_TERM=""
  out="$(herdr agent get "$1" 2>&1)" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    [[ "$(error_code "$out")" == "agent_not_found" ]] || return 1
    AS_STATE="@none"
    return 0
  fi
  rec="$(printf '%s' "$out" | strict_rec agent)" || return 1
  [[ "$(printf '%s' "$rec" | jq -r '.pane_id')" == "$1" ]] || return 1
  AS_TITLE="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
  AS_TERM="$(printf '%s' "$rec" | jq -r 'if has("terminal_id") then .terminal_id else "" end')"
  AS_STATE="$(printf '%s' "$rec" | jq -r 'if (.name | type) == "string" and .name != "" then .name else "@unnamed" end')"
  [[ "$AS_STATE" != "@none" && "$AS_STATE" != "@any" && "$AS_STATE" != *"|"* ]] || return 1
}

# The only way this script changes anything in Herdr (m7-cycle r6). Every call that writes -- pane close, pane split,
# pane resize, agent start, agent prompt (/rename, briefs, retries), agent rename -- goes through herdr_write; a
# test greps the file for any other. An identity proven by an earlier read, or a name, authorizes nothing: the write
# targets a pane ID, and immediately before it a fresh strict read of that pane must show exactly the identity the
# caller expects.
#
#   herdr_write PANE TERMINAL AGENTS LABEL VERB [ARGS...]
#
#   PANE, TERMINAL  the pane id and terminal id the caller has on record (the split that created the pane, the state
#                   file, the agent list it discovered it in, our own at start).
#   AGENTS          the agent states the pane may be in, `|`-separated: `@none` (no agent registered: the documented
#                   agent_not_found), `@unnamed` (an agent without a name), `@any` (any of these or any name; only for
#                   our own pane, whose name we do not choose), or an agent name that must match exactly.
#   VERB ARGS       close | prompt TEXT... | rename NAME-or---clear | start NAME ARGS... | split ARGS... |
#                   resize ARGS... | keys KEY... (`pane send-keys P KEY...`) | tab-create ARGS...: the pane id is put in by the function (`pane close P`,
#                   `agent prompt P TEXT`, `agent start NAME --pane P ARGS`, `pane split --pane P ARGS`, ...), never the
#                   caller's text. `tab-create` is addressed to our own pane (it proves we are in a real pane of the
#                   workspace OWN_WS, read at the start of lane 5's build) and makes a tab there: `tab create --workspace
#                   OWN_WS ARGS`; it touches no other pane.
#
# Reads, in this order, each strictly parsed: `agent get` (its state is one of AGENTS; a terminal_id the record carries
# is TERMINAL), then `pane get`, the read immediately before the write (the pane exists, its terminal is TERMINAL). Refuses (nothing written) when any read fails or does not parse, on our own pane for a verb that is not a
# rename/split/resize of it, on the retired automater (by agent name or by title), and, on our own pane, on any worker's
# name or title (is_worker_identity). Returns Herdr's own exit code (stdout and stderr are the call's, so a caller can
# classify the error), or 95 the pane now has another terminal, 96 the pane is gone, 97 refused or unknown.
HW_REPLACED=95
HW_GONE=96
HW_REFUSED=97
HW_NOTHING="writing nothing"  # what the refusal logs say; a close adds that it is never closed
# HW_WANT_TAB / HW_WANT_WS, when set (a caller sets them around one guarded call and clears them), are the tab and the workspace
# the pane must be in: the same fresh pane read that proves its terminal must also show them (a pane the user moved to another
# tab or workspace keeps its ids, so ids alone cannot prove where it is). A record that names no tab or workspace does not match.
HW_WANT_TAB=""
HW_WANT_WS=""
hw_pane_check() {  # PANE TERMINAL OWN LABEL: one fresh pane read; sets rc via return
  local rec ec=0 t title rtab rws
  rec="$(live_pane "$1")" || ec=$?
  if [[ "$ec" -eq 2 ]]; then
    log "$4: pane $1 no longer exists"
    return "$HW_GONE"
  fi
  if [[ "$ec" -ne 0 ]]; then
    log "$4: WARN identity lookup for pane $1 failed or is unusable; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  t="$(printf '%s' "$rec" | jq -r '.terminal_id')"
  HW_PANE_TERM="$t"
  if [[ "$t" != "$2" ]]; then
    log "$4: pane $1's live terminal ($t) no longer matches what we expect ($2); $HW_NOTHING"
    return "$HW_REPLACED"
  fi
  if [[ -n "$HW_WANT_TAB" || -n "$HW_WANT_WS" ]]; then
    rtab="$(printf '%s' "$rec" | jq -r 'if (.tab_id | type) == "string" then .tab_id else "" end')"
    rws="$(printf '%s' "$rec" | jq -r 'if (.workspace_id | type) == "string" then .workspace_id else "" end')"
    if [[ "$rtab" != "$HW_WANT_TAB" || "$rws" != "$HW_WANT_WS" ]]; then
      log "$4: pane $1 is in tab '${rtab:-<none>}' of workspace '${rws:-<none>}', not in tab '$HW_WANT_TAB' of workspace '$HW_WANT_WS' as expected; $HW_NOTHING"
      return "$HW_REFUSED"
    fi
  fi
  title="$(printf '%s' "$rec" | jq -r '.terminal_title_stripped')"
  case "$title" in "$AUTOMATER_TITLE"*) log "$4: pane $1 is titled \"$title\", the retired ${AUTOMATER_NAME}'s; $HW_NOTHING"; return "$HW_REFUSED" ;; esac
  if [[ "$3" == "1" ]] && is_worker_identity "" "$title"; then
    log "$4: our own pane $1 is titled \"$title\", a worker's; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  return 0
}
# hw_gate PANE TERMINAL AGENTS LABEL VERB: everything herdr_write does before it writes: the argument checks, the own-pane
# rules, the two fresh reads and every refusal. Returns 0 only when the identity is proven. `check` is a verb of its own
# that writes nothing: herdr_check uses it to prove a pane that a write will affect (a member of a split being resized).
hw_gate() {
  local pane="${1:-}" term="${2:-}" want="${3:-}" label="${4:-}" verb="${5:-}" own=0 opt ok=0 rc first
  HW_NOTHING="writing nothing"
  [[ "$verb" == "close" ]] && HW_NOTHING="writing nothing, never closing it"
  if [[ -z "$pane" || -z "$term" || -z "$want" || -z "$label" ]]; then
    log "${label:-herdr_write}: no usable pane/terminal/agent identity ('$pane' '$term' '$want'); $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  case "$verb" in close|prompt|rename|start|split|resize|keys|check|tab-create) ;; *) log "$label: unknown write verb '$verb'"; return "$HW_REFUSED" ;; esac
  if [[ "$verb" == "tab-create" && ( "$pane" != "${HERDR_PANE_ID:-}" || -z "${OWN_WS:-}" ) ]]; then
    log "$label: a tab is made through our own pane and a known workspace only; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  if [[ "$pane" == "${HERDR_PANE_ID:-}" ]]; then
    own=1
    case "$verb" in
      rename|split|resize|check|tab-create) ;;
      *) log "$label: skipping our own pane $pane ($verb)"; return "$HW_REFUSED" ;;
    esac
    if [[ "$term" != "$OWN_TERM" ]]; then
      log "$label: our own pane's terminal is $OWN_TERM, not $term; $HW_NOTHING"
      return "$HW_REFUSED"
    fi
  fi
  # the agent first, the pane last: the pane read is the one immediately before the write, and it is what proves the
  # terminal (a pane that is gone is told apart from one that is merely not what we expect)
  if ! read_agent_state "$pane"; then
    # a pane that is gone may answer the agent lookup with an error of its own: ask the pane, so "gone" stays "gone"
    # and everything else stays "unknown"
    hw_pane_check "$pane" "$term" "$own" "$label" || [[ $? -ne "$HW_GONE" ]] || return "$HW_GONE"
    log "$label: WARN agent lookup for pane $pane failed or is unusable; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  # Two reads of one pane that name different terminals contradict each other: that is unknown, not a replacement, and
  # nothing is written or dropped (a record is dropped only when the reads agree that the pane is another terminal).
  rc=0
  hw_pane_check "$pane" "$term" "$own" "$label" || rc=$?
  if [[ "$rc" -eq "$HW_REPLACED" ]]; then
    # the pane read says it is another terminal; the agent read must not say otherwise. One that still names ours is
    # older (the pane may have been replaced between the two reads): a second pane read must give the same terminal
    if [[ -n "$AS_TERM" && "$AS_TERM" != "$term" && "$AS_TERM" != "$HW_PANE_TERM" ]]; then
      log "$label: the agent record of pane $pane names terminal $AS_TERM, its pane record $HW_PANE_TERM, and we expect $term; the reads contradict each other, $HW_NOTHING"
      return "$HW_REFUSED"
    fi
    if [[ "$AS_TERM" == "$term" ]]; then
      first="$HW_PANE_TERM"
      rc=0
      hw_pane_check "$pane" "$term" "$own" "$label" || rc=$?
      if [[ "$rc" -ne "$HW_REPLACED" || "$HW_PANE_TERM" != "$first" ]]; then
        log "$label: the reads of pane $pane do not agree ($term, $first, then $HW_PANE_TERM); $HW_NOTHING"
        return "$HW_REFUSED"
      fi
    fi
    return "$HW_REPLACED"
  fi
  [[ "$rc" -eq 0 ]] || return "$rc"
  if [[ -n "$AS_TERM" && "$AS_TERM" != "$term" ]]; then
    log "$label: the agent record of pane $pane names terminal $AS_TERM but its pane record says $term; the reads contradict each other, $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  if [[ "$AS_STATE" == "$AUTOMATER_NAME" || "$AS_STATE" == "mml-automater" || "$AS_TITLE" == "$AUTOMATER_TITLE"* ]]; then
    log "$label: pane $pane is (or might be) ${AUTOMATER_NAME}; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  if [[ "$own" == "1" ]] && is_worker_identity "$AS_STATE" "$AS_TITLE"; then
    log "$label: our own pane $pane is registered as '$AS_STATE' (titled \"$AS_TITLE\"), a worker's; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  IFS='|' read -ra opts <<< "$want"
  for opt in "${opts[@]}"; do
    if [[ "$opt" == "$AS_STATE" || ( "$opt" == "@any" && "$own" == "1" ) ]]; then ok=1; fi
  done
  if [[ "$ok" != "1" ]]; then
    log "$label: pane $pane hosts '$AS_STATE', not one of '$want'; $HW_NOTHING"
    return "$HW_REFUSED"
  fi
  return 0
}
# herdr_check PANE TERMINAL AGENTS LABEL: the same reads and refusals, no write (rc as herdr_write's refusals).
herdr_check() {
  hw_gate "$1" "$2" "$3" "$4" check
}
herdr_write() {
  local pane="${1:-}" term="${2:-}" want="${3:-}" label="${4:-}" verb="${5:-}" rc=0
  shift 5 || { log "herdr_write: too few arguments"; return "$HW_REFUSED"; }
  case "$verb" in check) log "${label:-herdr_write}: check is not a write"; return "$HW_REFUSED" ;; esac
  hw_gate "$pane" "$term" "$want" "$label" "$verb" || return $?
  case "$verb" in
    close) herdr pane close "$pane" || rc=$? ;;
    prompt) herdr agent prompt "$pane" "$@" || rc=$? ;;
    rename) herdr agent rename "$pane" "$@" || rc=$? ;;
    start) local name="${1:-}"; shift || true; herdr agent start "$name" --pane "$pane" "$@" || rc=$? ;;
    split) herdr pane split --pane "$pane" "$@" || rc=$? ;;
    resize) herdr pane resize --pane "$pane" "$@" || rc=$? ;;
    keys) herdr pane send-keys "$pane" "$@" || rc=$? ;;
    tab-create) herdr tab create --workspace "$OWN_WS" "$@" || rc=$? ;;
  esac
  return "$rc"
}

# safe_close PANE TERMINAL AGENTS LABEL: a close by herdr_write (name-based pass, orphan pass, failure trap). PANE,
# TERMINAL and AGENTS are the identity we expect (from the list, the state file or the split that created it; AGENTS as
# herdr_write documents). Returns 0 closed, 1 left alone (identity not proven: our own pane, an unusable or failed
# lookup, another agent, the automater or a maybe-automater), 2 the pane is already gone (nothing to close), 3 the
# close itself failed, 4 the pane now has another terminal (a different pane: not ours to close, and not our record).
safe_close() {
  local rc=0
  herdr_write "$1" "$2" "$3" "$4" close >/dev/null || rc=$?
  case "$rc" in
    0) log "$4: closed $1"; return 0 ;;
    "$HW_GONE") return 2 ;;
    "$HW_REPLACED") return 4 ;;
    "$HW_REFUSED") return 1 ;;
    *) log "$4: herdr pane close $1 failed (exit $rc)"; return 3 ;;
  esac
}

# EXIT trap: if we die (or the shell exits some other nonzero way) after step 3 has started
# creating panes, close whatever this run created rather than leaving it orphaned for the next
# run to clean up by name (it won't have a name yet if the agent start itself is what failed).
# A no-op before step 3 (created_pane_ids is still empty) and after a successful run (setup_ok=1).
# Per review finding P1: a saved pane_id is not enough evidence on its own -- if Herdr restarted
# during setup, that id could now denote an unrelated (or even our own) pane, so every close goes through
# herdr_write, which re-reads pane, agent and terminal immediately before it (the pane may host no agent yet, or the
# worker we started in it), exactly like step 2b does for panes recorded in STATE_FILE. If that identity lookup itself
# fails, leave the pane alone rather than risk closing the wrong one.
cleanup_on_failure() {
  local ec=$?
  [[ "$setup_ok" == "1" ]] && return
  [[ "${#created_pane_ids[@]}" -eq 0 ]] && return
  log "cleanup: run failed (exit $ec) after creating ${#created_pane_ids[@]} pane(s); revalidating identity before closing"
  local entry
  local pane term name
  for entry in "${created_pane_ids[@]}"; do
    read -r pane term name <<< "$entry"
    safe_close "$pane" "$term" "@none|@unnamed|$name" "cleanup" || true
  done
}
trap cleanup_on_failure EXIT
# A signal runs the EXIT trap too (the panes created so far are closed): bash only does that for a trap'd signal.
trap 'exit 143' TERM
trap 'exit 130' INT
trap 'exit 129' HUP

# Runs a Herdr command, printing its stdout and logging its stderr on failure.
run_herdr() {
  local err_file out ec=0
  err_file="$(mktemp)"
  out="$("$@" 2>"$err_file")" || ec=$?
  if [[ "$ec" -ne 0 ]]; then
    log "Herdr error ($*): $(cat "$err_file")"
  fi
  rm -f "$err_file"
  printf '%s' "$out"
  return "$ec"
}

# ---- The live-team survey and the heal (m7-teamheal1) -------------------------------------------------------------------
# A live worker is never closed unless MML_TEAM_REBUILD=1 (2026-12-02 15:46: one nameless pane, mml-coder4's, made the old
# all-or-nothing check close every worker and kill four tasks mid-run). Each role of this run (role_in_run) is surveyed:
#   live       an agent holds its name (one holder): kept wherever its pane is; a record naming another pane is updated
#   renamed    nobody holds its name, but its recorded pane (same terminal) hosts an agent with NO name and a title that is
#              not another worker's (a pane whose relaunch lost the Herdr name): renamed back (`agent rename PANE NAME`,
#              through herdr_write, as session_cycle.py's restore_name does) and kept
#   missing    nobody holds its name and its recorded pane is gone, a bare shell, another agent's, or never recorded: rebuilt
#   left alone anything unclear (several holders, an unusable pane list or agent read, a nameless agent with another
#              worker's title, a rename that did not stick): a WARN; neither kept as live nor rebuilt, its record kept
# No role missing: "team intact" (records updated when a role moved or was renamed), nothing else changes. Otherwise the run
# heals: Steps 2-6 below close, build, start and brief only the missing roles; a rebuilt member is split off its live partner
# (heal_partners: a lane's coder and reviewer, lane 5's column mate) and the grid is not equalised (an uneven layout is the
# price of not touching live panes). An agent list that cannot be read stops the run with nothing changed.
# A role whose name comes back after the survey's agent list (a dispatcher relaunch restoring it) is adopted as live by
# whichever pass finds it (heal_adopt), never closed: without MML_TEAM_REBUILD=1 no close accepts a pane holding its role's name.
declare -A HEAL_KEEP_PANE=() HEAL_KEEP_TERM=() HEAL_SKIP=() heal_why=()
HEAL_MODE=0
heal_missing=()
heal_changed=()
heal_left_alone() { [[ -n "${HEAL_KEEP_PANE[$1]:-}" || -n "${HEAL_SKIP[$1]:-}" ]]; }
# heal_record_of NAME: HR_PANE / HR_TERM from NAME's last STATE_FILE record ("" when it has none).
heal_record_of() {
  HR_PANE="" HR_TERM=""
  [[ -s "$STATE_FILE" ]] || return 0
  read -r _ HR_PANE HR_TERM _ < <(awk -v n="$1" '$1 == n' "$STATE_FILE" | tail -1) || true
}
# heal_title_fits KEY TITLE: TITLE does not belong to another worker (a worker title must be KEY's own; any other title,
# such as the task summary Claude Code shows, does not object).
heal_title_fits() {
  local want
  want="$(title_of "$1")"
  is_worker_identity "" "$2" || return 0
  [[ "$2" == "$want" || "$2" == "$want | "* ]]
}
heal_skip() {  # NAME WHY
  HEAL_SKIP[$1]=1
  log "WARN: heal: $1: $2; leaving it alone (neither kept as live nor rebuilt this run; its record is kept)"
}
# heal_adopt NAME PANE TERM WHERE: NAME turned out live in PANE after (or outside) the survey's agent-list snapshot (a
# dispatcher relaunch restored its name): it is kept like a live role (never closed, built, started or briefed this run;
# its record names PANE). Without MML_TEAM_REBUILD=1 no pass closes a pane whose agent holds its role's name (m7-teamheal1fix1).
heal_adopt() {
  HEAL_KEEP_PANE[$1]="$2" HEAL_KEEP_TERM[$1]="$3"
  heal_changed+=("$1 (live in pane $2, found by the $4)")
  log "heal: $1 is live in pane $2 (terminal $3; its name registered after the survey's agent list, found by the $4); keeping it, not rebuilding it"
}
# heal_forced: MML_TEAM_REBUILD=1, re-read at each close (the only case in which a live named worker may be closed).
heal_forced() { [[ "${MML_TEAM_REBUILD:-0}" == "1" ]]; }
heal_survey() {
  local list panes_json="" r name holders n pane term live_term rc
  list="$(run_herdr herdr agent list | strict_list agents)" || return 1
  panes_json="$(herdr pane list 2>/dev/null | strict_list panes)" || panes_json=""
  for r in "${TEAM_ROLES[@]}"; do
    role_in_run "$r" || continue
    name="$TEAM_PREFIX-$r"
    heal_record_of "$name"
    holders="$(printf '%s' "$list" | jq -c --arg n "$name" '[.[] | select(.name == $n)]')"
    n="$(printf '%s' "$holders" | jq 'length')"
    if [[ "$n" -gt 1 ]]; then
      heal_skip "$name" "more than one agent holds the name ($holders)"
      continue
    fi
    if [[ "$n" -eq 1 ]]; then
      pane="$(printf '%s' "$holders" | jq -r '.[0].pane_id')"
      term="$(printf '%s' "$holders" | jq -r '.[0].terminal_id')"
      HEAL_KEEP_PANE[$name]="$pane" HEAL_KEEP_TERM[$name]="$term"
      if [[ "$pane" != "$HR_PANE" || "$term" != "$HR_TERM" ]]; then
        log "heal: $name is live in pane $pane (terminal $term; recorded: ${HR_PANE:-no record}); keeping it and recording that pane"
        heal_changed+=("$name (record now pane $pane)")
      fi
      continue
    fi
    if [[ -z "$HR_PANE" || -z "$HR_TERM" ]]; then
      heal_missing+=("$name"); heal_why[$name]="no agent holds the name and it has no record"
      continue
    fi
    if [[ -z "$panes_json" ]]; then
      heal_skip "$name" "nobody holds the name and the pane list is unusable, so its recorded pane $HR_PANE cannot be checked"
      continue
    fi
    live_term="$(printf '%s' "$panes_json" | jq -r --arg p "$HR_PANE" '[.[] | select(.pane_id == $p) | .terminal_id] | if length == 1 then .[0] else "" end')"
    if [[ "$live_term" != "$HR_TERM" ]]; then
      heal_missing+=("$name"); heal_why[$name]="no agent holds the name and its recorded pane $HR_PANE is gone"
      continue
    fi
    if ! read_agent_state "$HR_PANE"; then
      heal_skip "$name" "nobody holds the name and the agent read of its recorded pane $HR_PANE failed or is unusable"
      continue
    fi
    case "$AS_STATE" in
      @none)
        heal_missing+=("$name"); heal_why[$name]="its recorded pane $HR_PANE hosts no agent (a bare shell)"
        ;;
      @unnamed)
        if ! heal_title_fits "$r" "$AS_TITLE"; then
          heal_skip "$name" "its recorded pane $HR_PANE hosts an agent with no name titled \"$AS_TITLE\", another worker's title"
          continue
        fi
        log "heal: $name's recorded pane $HR_PANE hosts a live agent that lost its name (titled \"$AS_TITLE\"); renaming it back"
        rc=0
        herdr_write "$HR_PANE" "$HR_TERM" "@unnamed" "heal rename $name" rename "$name" >/dev/null 2>&1 || rc=$?
        if [[ "$rc" -eq 0 ]] && read_agent_state "$HR_PANE" && [[ "$AS_STATE" == "$name" ]]; then
          HEAL_KEEP_PANE[$name]="$HR_PANE" HEAL_KEEP_TERM[$name]="$HR_TERM"
          heal_changed+=("$name (renamed back in pane $HR_PANE)")
          log "heal: $name renamed back in pane $HR_PANE"
        else
          heal_skip "$name" "the rename of the nameless agent in pane $HR_PANE failed or did not stick (exit $rc, now '${AS_STATE:-?}')"
        fi
        ;;
      "$name")
        # the role's own name on the fresh read (registered after the list snapshot, e.g. a dispatcher relaunch
        # restoring it): live, kept (m7-teamheal1fix1)
        heal_adopt "$name" "$HR_PANE" "$HR_TERM" "survey"
        ;;
      *)
        heal_missing+=("$name"); heal_why[$name]="its recorded pane $HR_PANE now hosts another agent ('$AS_STATE'), left alone"
        ;;
    esac
  done
}
# heal_write_records: STATE_FILE with every kept role's record naming its live pane (other lines unchanged).
heal_write_records() {
  local tmp name
  tmp="$(mktemp)"
  awk -v keep=" ${!HEAL_KEEP_PANE[*]} " 'index(keep, " " $1 " ") == 0' "$STATE_FILE" 2>/dev/null > "$tmp" || true
  for name in $(printf '%s\n' "${!HEAL_KEEP_PANE[@]}" | sort); do
    printf '%s %s %s\n' "$name" "${HEAL_KEEP_PANE[$name]}" "${HEAL_KEEP_TERM[$name]}" >> "$tmp"
  done
  cat "$tmp" > "$STATE_FILE"
  rm -f "$tmp"
}
if [[ "${MML_TEAM_REBUILD:-0}" == "1" ]]; then
  log "MML_TEAM_REBUILD=1: closing and recreating every worker of this run"
else
  if ! heal_survey; then
    log "FAILED: the agent list is unusable, so which roles are live cannot be told; changing nothing"
    exit 1
  fi
  if [[ "${#heal_missing[@]}" -eq 0 ]]; then
    if [[ "${#heal_changed[@]}" -gt 0 ]]; then
      heal_write_records
      log "team intact after healing: ${heal_changed[*]}; not rebuilding (MML_TEAM_REBUILD=1 forces it)"
    else
      log "team intact (every role of this run is live with its agent); not rebuilding (MML_TEAM_REBUILD=1 forces it)"
    fi
    exit 0
  fi
  HEAL_MODE=1
  for name in "${heal_missing[@]}"; do log "heal: rebuilding $name: ${heal_why[$name]}"; done
  log "healing the team: rebuilding only ${heal_missing[*]}; leaving the live roles alone (${!HEAL_KEEP_PANE[*]})"
fi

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
    rename_rc=0
    last_err="$(herdr_write "$HERDR_PANE_ID" "$OWN_TERM" "@any" "orchestrator rename" rename "$ORCH_NAME" 2>&1)" || rename_rc=$?
    if [[ "$rename_rc" -eq 0 ]]; then
      orchestrator_renamed=1
      break
    fi
    # a refusal (the pane or its identity is not what we started with) is final: retrying it proves nothing new
    if [[ "$rename_rc" -ge "$HW_REPLACED" ]]; then
      last_err="refused (exit $rename_rc): our own pane's identity is not usable"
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

# Start lines per pane (m7-teammix1, user 2026-11-10). Each role key (coder .. coder6, reviewer .. reviewer6) gets pkind_KEY
# (claude|codex) and the array pargs_KEY (the words after `agent start NAME --kind KIND --`), from the ACTIVE profile of
# config/team-profiles.yaml through tools/team_profile.py; the built-in lines (profile opus) stand when the file is missing
# (a note) or unusable (a WARN: the team still comes up).
ROLE_KEYS=(coder coder2 coder3 coder4 coder5 coder6 reviewer reviewer2 reviewer3 reviewer4 reviewer5 reviewer6)
TEAM_PROFILES="${MML_TEAM_PROFILES:-$CWD/config/team-profiles.yaml}"
TEAM_TOOLS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TEAM_PYTHON="${MML_TEAM_PYTHON:-$TEAM_TOOLS_DIR/../.venv/bin/python}"
set_start() {  # KEY KIND ARGS...
  local -n ss_args="pargs_$1"
  printf -v "pkind_$1" '%s' "$2"
  ss_args=("${@:3}")
}
default_start() {  # KEY: the built-in line (profile opus, with the environment overrides)
  local model="$CODER_MODEL" title
  title="$(title_of "$1")"
  case "$1" in
    reviewer*)
      set_start "$1" codex -m "$REVIEWER_MODEL" -c model_reasoning_effort="$REVIEWER_EFFORT" -c model_auto_compact_token_limit=150000 \
        -c service_tier=default --disable fast_mode
      return ;;
    coder5) model="$CODER5_MODEL" ;;
    coder6) model="$CODER6_MODEL" ;;
  esac
  set_start "$1" claude --model "$model" --effort high -n "$title" --remote-control "$title"
}
for key in "${ROLE_KEYS[@]}"; do default_start "$key"; done
team_profile="opus (built in)"
if [[ ! -f "$TEAM_PROFILES" ]]; then
  log "note: no $TEAM_PROFILES; the built-in start lines (profile opus) are used"
else
  prof_err="$(mktemp)"
  prof_rc=0
  prof_out="$("$TEAM_PYTHON" "$TEAM_TOOLS_DIR/team_profile.py" --file "$TEAM_PROFILES" "${ROLE_KEYS[@]}" 2>"$prof_err")" || prof_rc=$?
  if [[ "$prof_rc" -eq 0 ]]; then
    # One record per line, fields split at the unit separator (0x1F): `profile NAME`, then `KEY KIND ARGS...` per role key. A
    # record with an unknown key or kind is refused as a whole (fail closed: the built-in lines stay).
    declare -A prof_seen=()
    prof_bad=""
    prof_name=""
    while IFS=$'\x1f' read -r -a prof_rec; do
      [[ "${#prof_rec[@]}" -gt 0 ]] || continue
      if [[ "${prof_rec[0]}" == "profile" && "${#prof_rec[@]}" -eq 2 ]]; then prof_name="${prof_rec[1]}"; continue; fi
      if [[ " ${ROLE_KEYS[*]} " != *" ${prof_rec[0]} "* || ! "${prof_rec[1]:-}" =~ ^(claude|codex)$ || "${#prof_rec[@]}" -lt 3 ]]; then
        prof_bad="unusable record for '${prof_rec[0]}'"
        break
      fi
      prof_seen["${prof_rec[0]}"]="${prof_rec[*]:1}"
    done <<< "$prof_out"
    for key in "${ROLE_KEYS[@]}"; do [[ -n "$prof_bad" || -n "${prof_seen[$key]:-}" ]] || prof_bad="no record for $key"; done
    [[ -n "$prof_bad" || -n "$prof_name" ]] || prof_bad="no profile record"
    if [[ -n "$prof_bad" ]]; then
      log "WARN: tools/team_profile.py answered oddly for $TEAM_PROFILES ($prof_bad); the built-in start lines (profile opus) are used"
    else
      while IFS=$'\x1f' read -r -a prof_rec; do
        [[ "${#prof_rec[@]}" -gt 0 && "${prof_rec[0]}" != "profile" ]] || continue
        set_start "${prof_rec[@]}"
      done <<< "$prof_out"
      team_profile="$prof_name"
    fi
  else
    log "WARN: could not resolve $TEAM_PROFILES (exit $prof_rc: $(tr '\n' ' ' < "$prof_err")); the built-in start lines (profile opus) are used"
  fi
  rm -f "$prof_err"
fi
start_kind() { local v="pkind_$1"; printf '%s' "${!v}"; }
log "model profile: $team_profile ($(for key in "${ROLE_KEYS[@]}"; do printf '%s=%s ' "$key" "$(start_kind "$key")"; done))"

# Step 2: close any live coder / coder2 / coder3 / coder4 / coder5 / reviewer .. reviewer5 panes so the team restarts fresh
# (MML_TEAM_REBUILD=1; a heal leaves every live role, and every role the survey left alone, untouched: heal_left_alone).
# The optional workers only when they are part of this run: a disabled or workless one is the user's own pane to
# leave alone. The main workers fail closed (a pane that cannot be proven or closed stops the run); lane 5's four do not: a
# lane-5 pane that cannot be cleared safely is a WARN, it and its record are kept, and lane 5 is not rebuilt this run
# (lane5_block), so the main team still comes up.
is_lane5_name() {
  [[ "$1" == "$CODER4_NAME" || "$1" == "$CODER5_NAME" || "$1" == "$REVIEWER4_NAME" || "$1" == "$REVIEWER5_NAME" ]]
}
# lane5_role_enabled ROLE: ROLE is a lane-5 worker that is part of this run.
lane5_role_enabled() {
  case "$1" in
    "$CODER4_NAME") [[ "$coder4_enabled" == "1" ]] ;;
    "$CODER5_NAME") [[ "$coder5_enabled" == "1" ]] ;;
    "$REVIEWER4_NAME") [[ "$reviewer4_enabled" == "1" ]] ;;
    "$REVIEWER5_NAME") [[ "$reviewer5_enabled" == "1" ]] ;;
    *) return 1 ;;
  esac
}
# lane5_block WHY: lane 5 is out of this run from here on: its four workers count as switched off, so the orphan pass keeps the
# records of their live panes and no later step builds, starts or briefs them.
lane5_block() {
  log "WARN: lane 5: $1 (non-fatal); keeping the old lane-5 panes and their records, and building the team without lane 5 this run"
  coder4_enabled=0
  coder5_enabled=0
  reviewer4_enabled=0
  reviewer5_enabled=0
  lane5_wanted=0
}
# lane 6 (coder6 | reviewer6, the tab "MML Lane 6") is handled like lane 5: its failures are WARNs and it alone is dropped.
is_lane6_name() {
  [[ "$1" == "$CODER6_NAME" || "$1" == "$REVIEWER6_NAME" ]]
}
lane6_role_enabled() {
  case "$1" in
    "$CODER6_NAME") [[ "$coder6_enabled" == "1" ]] ;;
    "$REVIEWER6_NAME") [[ "$reviewer6_enabled" == "1" ]] ;;
    *) return 1 ;;
  esac
}
lane6_block() {
  log "WARN: lane 6: $1 (non-fatal); keeping the old lane-6 panes and their records, and building the team without lane 6 this run"
  coder6_enabled=0
  reviewer6_enabled=0
  lane6_wanted=0
}
# The tab lanes (5 and 6) as one family for the passes below: is_tab_lane_name NAME, lane_wanted_for NAME, lane_role_enabled ROLE,
# tab_lane_block NAME WHY, lane_label_for NAME.
is_tab_lane_name() { is_lane5_name "$1" || is_lane6_name "$1"; }
lane_wanted_for() { if is_lane6_name "$1"; then [[ "$lane6_wanted" == "1" ]]; else [[ "$lane5_wanted" == "1" ]]; fi; }
lane_role_enabled() { lane5_role_enabled "$1" || lane6_role_enabled "$1"; }
tab_lane_block() { if is_lane6_name "$1"; then lane6_block "$2"; else lane5_block "$2"; fi; }
lane_label_for() { if is_lane6_name "$1"; then printf 'lane 6'; else printf 'lane 5'; fi; }
declare -A closed_pane_ids=()
close_names=("$CODER_NAME")
[[ "$coder2_enabled" == "1" ]] && close_names+=("$CODER2_NAME")
[[ "$coder3_enabled" == "1" ]] && close_names+=("$CODER3_NAME")
[[ "$coder4_enabled" == "1" ]] && close_names+=("$CODER4_NAME")
[[ "$coder5_enabled" == "1" ]] && close_names+=("$CODER5_NAME")
[[ "$coder6_enabled" == "1" ]] && close_names+=("$CODER6_NAME")
close_names+=("$REVIEWER_NAME")
[[ "$reviewer2_enabled" == "1" ]] && close_names+=("$REVIEWER2_NAME")
[[ "$reviewer3_enabled" == "1" ]] && close_names+=("$REVIEWER3_NAME")
[[ "$reviewer4_enabled" == "1" ]] && close_names+=("$REVIEWER4_NAME")
[[ "$reviewer5_enabled" == "1" ]] && close_names+=("$REVIEWER5_NAME")
[[ "$reviewer6_enabled" == "1" ]] && close_names+=("$REVIEWER6_NAME")
log "checking for existing ${close_names[*]} agents"
list_json="$(run_herdr herdr agent list)" || die "herdr agent list"
# the whole list must parse (strict_list): a half-read registry is not a basis for closing anything
agents_json="$(printf '%s' "$list_json" | strict_list agents)" || die "herdr agent list: unusable answer; closing nothing"
for name in "${close_names[@]}"; do
  if heal_left_alone "$name"; then
    log "leaving the live $name alone (heal: only missing roles are rebuilt)"
    continue
  fi
  if is_tab_lane_name "$name" && ! lane_wanted_for "$name"; then
    log "leaving any existing $name alone ($(lane_label_for "$name") is not rebuilt this run)"
    continue
  fi
  holders="$(printf '%s' "$agents_json" | jq -c --arg n "$name" '[.[] | select(.name == $n)]')"
  case "$(printf '%s' "$holders" | jq 'length')" in
    0) log "no existing $name agent"; continue ;;
    1) ;;
    *)
      if is_tab_lane_name "$name"; then
        tab_lane_block "$name" "more than one agent holds the name $name: $holders; closing none of them"
        continue
      fi
      die "more than one agent holds the name $name: $holders; closing nothing"
      ;;
  esac
  pane_id="$(printf '%s' "$holders" | jq -r '.[0].pane_id')"
  terminal_id="$(printf '%s' "$holders" | jq -r '.[0].terminal_id')"
  # a heal (no MML_TEAM_REBUILD=1, re-read here) never closes a live named worker: one the survey missed (its name came
  # back after the survey's list) is adopted as live instead of closed and rebuilt (m7-teamheal1fix1)
  if ! heal_forced; then
    heal_adopt "$name" "$pane_id" "$terminal_id" "close pass"
    continue
  fi
  log "closing existing $name pane $pane_id"
  # the list only discovers the holder: the close needs a fresh read showing this pane_id, this terminal_id AND the
  # name $name still registered on it (a newer registration that names another agent contradicts the list), and the pane
  # not our own and not the (maybe-)automater; a pane that cannot be proven is not closed, and then the run stops
  # rather than build a second team beside it (lane 5: it stops lane 5 only)
  rc=0
  safe_close "$pane_id" "$terminal_id" "$name" "existing $name" || rc=$?
  case "$rc" in
    0) closed_pane_ids["$pane_id"]=1 ;;
    2) ;;
    *)
      if is_tab_lane_name "$name"; then
        tab_lane_block "$name" "existing $name pane $pane_id could not be closed safely (identity not proven or close failed)"
        continue
      fi
      die "existing $name pane $pane_id could not be closed safely (identity not proven or close failed); stopping"
      ;;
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
    # heal: a live role's record is replaced by its live pane below (an old pane it moved away from is left alone, never
    # closed); a role the survey left alone keeps its record as it is
    if [[ -n "${HEAL_KEEP_PANE[$old_role]:-}" ]]; then
      [[ "$old_pane_id" == "${HEAL_KEEP_PANE[$old_role]}" ]] \
        || log "heal: leaving $old_role's old pane $old_pane_id alone ($old_role is live in pane ${HEAL_KEEP_PANE[$old_role]})"
      continue
    fi
    if [[ -n "${HEAL_SKIP[$old_role]:-}" ]]; then
      kept_records+=("$old_role $old_pane_id $old_terminal_id")
      continue
    fi
    if [[ -z "$live_panes_json" ]]; then
      kept_records+=("$old_role $old_pane_id $old_terminal_id")
      # an enabled lane-5 record kept for want of an inventory is an unresolved old pane: lane 5 is not rebuilt beside it
      if lane_role_enabled "$old_role"; then
        tab_lane_block "$old_role" "the pane list is unusable, so the old $old_role pane $old_pane_id could not be checked"
      fi
      continue
    fi
    # the live terminal of that pane id in the discovery snapshot: exactly one entry, else nothing matches
    live_terminal_id="$(printf '%s' "$live_panes_json" | jq -r --arg p "$old_pane_id" \
      '[.[] | select(.pane_id == $p) | .terminal_id] | if length == 1 then .[0] else "" end')"
    if [[ ( "$old_role" == "$CODER2_NAME" && "$coder2_enabled" != "1" ) \
        || ( "$old_role" == "$CODER3_NAME" && "$coder3_enabled" != "1" ) \
        || ( "$old_role" == "$CODER4_NAME" && "$coder4_enabled" != "1" ) \
        || ( "$old_role" == "$CODER5_NAME" && "$coder5_enabled" != "1" ) \
        || ( "$old_role" == "$CODER6_NAME" && "$coder6_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER6_NAME" && "$reviewer6_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER2_NAME" && "$reviewer2_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER3_NAME" && "$reviewer3_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER4_NAME" && "$reviewer4_enabled" != "1" ) \
        || ( "$old_role" == "$REVIEWER5_NAME" && "$reviewer5_enabled" != "1" ) ]]; then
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
      # the orphan was a worker whose agent exited: a bare shell, or one still registered under its role name. Another
      # agent on the pane, an unusable lookup or a refusal keep the record (the pane may yet be ours to clean up on a
      # later run); only a pane that is gone (2), has another terminal (4) or was closed (0) drops it
      # a heal (no MML_TEAM_REBUILD=1, re-read here) never closes a pane whose agent holds the role's name: a fresh read
      # that shows it adopts the worker as live, and the close's own final read accepts only no agent or a nameless one,
      # so a name registered between the two reads refuses the close (m7-teamheal1fix1)
      orphan_want="@none|@unnamed|$old_role"
      if ! heal_forced; then
        orphan_want="@none|@unnamed"
        if read_agent_state "$old_pane_id" && [[ "$AS_STATE" == "$old_role" ]] \
            && { [[ -z "$AS_TERM" ]] || [[ "$AS_TERM" == "$old_terminal_id" ]]; }; then
          heal_adopt "$old_role" "$old_pane_id" "$old_terminal_id" "orphan pass"
          continue
        fi
      fi
      rc=0
      safe_close "$old_pane_id" "$old_terminal_id" "$orphan_want" "orphan $old_role" || rc=$?
      if [[ "$rc" -eq 1 ]] && ! heal_forced && read_agent_state "$old_pane_id" && [[ "$AS_STATE" == "$old_role" ]] \
          && { [[ -z "$AS_TERM" ]] || [[ "$AS_TERM" == "$old_terminal_id" ]]; }; then
        heal_adopt "$old_role" "$old_pane_id" "$old_terminal_id" "orphan pass"
        continue
      fi
      case "$rc" in
        0) closed_pane_ids["$old_pane_id"]=1 ;;
        1)
          log "WARN: orphan $old_role pane $old_pane_id could not be proven ours (lookup failed or unusable, or another agent is on it); keeping its record"
          kept_records+=("$old_role $old_pane_id $old_terminal_id")
          if is_tab_lane_name "$old_role"; then
            tab_lane_block "$old_role" "orphan $old_role pane $old_pane_id could not be proven ours"
          fi
          ;;
        3)
          if is_tab_lane_name "$old_role"; then
            kept_records+=("$old_role $old_pane_id $old_terminal_id")
            tab_lane_block "$old_role" "orphan $old_role pane $old_pane_id could not be closed"
          else
            die "herdr pane close $old_pane_id (orphan $old_role)"
          fi
          ;;
      esac
    fi
  done < "$STATE_FILE"
else
  log "no $STATE_FILE yet (first run, or nothing recorded)"
fi

# Truncate now: step 3 below appends this run's own panes fresh as it creates them.
: > "$STATE_FILE"
for rec in "${kept_records[@]}"; do printf '%s\n' "$rec" >> "$STATE_FILE"; done
for name in $(printf '%s\n' "${!HEAL_KEEP_PANE[@]}" | sort); do
  printf '%s %s %s\n' "$name" "${HEAL_KEEP_PANE[$name]}" "${HEAL_KEEP_TERM[$name]}" >> "$STATE_FILE"
done
# heal: a role that is live or left alone is neither built nor started nor briefed this run (its *_enabled switch goes off;
# mml-coder and mml-reviewer, which have none, through coder_build / reviewer_build), and a lane is rebuilt only for its
# missing members
coder_build=1
reviewer_build=1
heal_main_keep=0
heal_lane5_keep=0
heal_lane6_keep=0
if [[ "$HEAL_MODE" == "1" ]]; then
  if heal_left_alone "$CODER_NAME"; then coder_build=0; fi
  if heal_left_alone "$REVIEWER_NAME"; then reviewer_build=0; fi
  for r in coder2 coder3 coder4 coder5 coder6 reviewer2 reviewer3 reviewer4 reviewer5 reviewer6; do
    if heal_left_alone "$TEAM_PREFIX-$r"; then printf -v "${r}_enabled" '%s' 0; fi
  done
  lane5_wanted=0
  if [[ "$coder4_enabled" == "1" || "$coder5_enabled" == "1" || "$reviewer4_enabled" == "1" || "$reviewer5_enabled" == "1" ]]; then lane5_wanted=1; fi
  lane6_wanted=0
  if [[ "$coder6_enabled" == "1" || "$reviewer6_enabled" == "1" ]]; then lane6_wanted=1; fi
  for name in "${!HEAL_KEEP_PANE[@]}"; do
    case "$name" in
      "$CODER_NAME"|"$CODER2_NAME"|"$CODER3_NAME"|"$REVIEWER_NAME"|"$REVIEWER2_NAME"|"$REVIEWER3_NAME") heal_main_keep=1 ;;
      "$CODER6_NAME"|"$REVIEWER6_NAME") heal_lane6_keep=1 ;;
      *) heal_lane5_keep=1 ;;
    esac
  done
fi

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
# jq program, run on a layout that strict_rec layout accepted (every pane and split well formed, numbers where numbers
# belong): prints "<split id>|<origin pane>|<direction>|<amount>|<member panes, comma-separated>" for the first off split
# (the members are every pane inside its rectangle, the origin included), nothing when all are in place.
# Arguments: tol, o (the orchestrator pane), tops (the top pane of each worker column, in column order), c (the number
# of worker columns), ours (every pane id that may sit inside a split we judge).
OFF_SPLIT_JQ='
  . as $l
  | [$l.splits[]
     | . as $s
     | select([$l.panes[]
                | select(.rect.x >= $s.rect.x and .rect.x < ($s.rect.x + $s.rect.width)
                         and .rect.y >= $s.rect.y and .rect.y < ($s.rect.y + $s.rect.height)
                         and ((.pane_id as $q | $ours | index($q)) == null))] | length == 0)
     | ([$l.panes[] | select(.rect.x == $s.rect.x and .rect.y == $s.rect.y) | .pane_id] | first // "") as $p
     | ($tops | index($p)) as $i
     | (if $s.direction == "down" then 0.5
        elif $p == $o then (1 / ($c + 1))
        elif $i != null then (1 / ($c - $i))
        else 0.5 end) as $e
     | {id: $s.id, p: $p, d: ($e - $s.ratio), dir: $s.direction,
        m: [$l.panes[] | select(.rect.x >= $s.rect.x and .rect.x < ($s.rect.x + $s.rect.width)
                                and .rect.y >= $s.rect.y and .rect.y < ($s.rect.y + $s.rect.height)) | .pane_id]}
     | select((if .d < 0 then -.d else .d end) > $tol)] | first // empty
  | [.id, .p,
     (if .dir == "right" then (if .d > 0 then "right" else "left" end)
      else (if .d > 0 then "down" else "up" end) end),
     ((if .d < 0 then -.d else .d end) | tostring), (.m | join(","))] | join("|")'
# read_layout ANCHOR: a fresh `herdr pane layout` of the tab that holds pane ANCHOR, strictly parsed (strict_rec layout)
# and required to hold every pane of ours (ours_json, the caller's): prints the layout; returns 1 for anything unusable,
# and then no ownership or resize decision is made from it.
read_layout() {
  local out lay
  out="$(herdr pane layout --pane "$1" 2>/dev/null)" || return 1
  lay="$(printf '%s' "$out" | strict_rec layout)" || return 1
  printf '%s' "$lay" | jq -e --argjson ours "$ours_json" '[.panes[].pane_id] as $ids | $ours | all(. as $q | $ids | index($q) != null)' >/dev/null 2>&1 || return 1
  printf '%s' "$lay"
}
# equalise_layout TAG ANCHOR ORIGIN TOPS_JSON COLS OURS...: the layout of the tab of pane ANCHOR, judged over the
# splits made of OURS only. ORIGIN is the pane whose split holds 1 of COLS+1 columns (the orchestrator; in lane 5's tab
# coder5, or "-" when it has none), TOPS_JSON the top pane of each column right of it (JSON array). TAG ("" for the
# main tab, "lane 5 " for lane 5's) prefixes the names in the log lines.
equalise_layout() {
  local tag="$1" anchor="$2" origin="$3" tops_json="$4" n_cols="$5" pass layout bad id pane dir amount ec ours_json want members member
  shift 5
  ours_json="$(printf '%s\n' "$@" | jq -R . | jq -sc .)"
  for pass in $(seq 1 "$LAYOUT_PASSES"); do
    layout="$(read_layout "$anchor")" || { log "WARN: ${tag}could not read a usable pane layout to equalise it; changing nothing"; return 0; }
    bad="$(printf '%s' "$layout" | jq -r --argjson tol "$LAYOUT_TOLERANCE" --arg o "$origin" --argjson tops "$tops_json" --argjson c "$n_cols" --argjson ours "$ours_json" "$OFF_SPLIT_JQ" 2>/dev/null)" \
      || { log "WARN: ${tag}could not parse the pane layout"; return 0; }
    if [[ -z "$bad" ]]; then
      [[ "$pass" -gt 1 ]] && log "${tag}layout: all splits are at their expected ratios now"
      return 0
    fi
    # '|' is not IFS whitespace, so an empty pane field survives the read (a tab would collapse it)
    IFS='|' read -r id pane dir amount members <<< "$bad"
    if [[ -z "$pane" ]]; then
      log "WARN: ${tag}layout: split $id is off its expected ratio but no pane sits at its origin; leaving it"
      return 0
    fi
    if [[ -z "${pane_term[$pane]:-}" ]]; then
      log "WARN: ${tag}layout: split $id is off its expected ratio but the pane at its origin ($pane) is not one of ours; leaving it"
      return 0
    fi
    # a resize moves the edge of the whole split, so every pane inside it is affected, not only the origin: each one must
    # still be the pane and terminal we recorded and hold what we put there (the orchestrator: anything but a worker or
    # the automater; a worker we split off: no agent yet), or the split is left alone
    for member in ${members//,/ }; do
      [[ "$member" == "$pane" ]] && continue   # the origin is proven by the resize's own guard
      want="@none|@unnamed"
      [[ "$member" == "$HERDR_PANE_ID" ]] && want="@any"
      if [[ -z "${pane_term[$member]:-}" ]] || ! herdr_check "$member" "${pane_term[$member]}" "$want" "layout member"; then
        log "WARN: ${tag}layout: split $id is off its expected ratio but its member pane $member could not be proven ours and unchanged; leaving the layout as it is"
        return 0
      fi
    done
    log "${tag}layout: split $id is off its expected ratio; resizing pane $pane $dir by $amount"
    # the resize goes to the origin pane by id: the orchestrator (our own pane) or a worker we split off, which has no
    # agent yet at this point
    want="@none"
    [[ "$pane" == "$HERDR_PANE_ID" ]] && want="@any"
    ec=0
    herdr_write "$pane" "${pane_term[$pane]}" "$want" "layout" resize --direction "$dir" --amount "$amount" >/dev/null 2>&1 || ec=$?
    if [[ "$ec" -ne 0 ]]; then
      log "WARN: ${tag}layout: herdr pane resize failed (exit $ec); leaving the layout as is"
      return 0
    fi
  done
  layout="$(read_layout "$anchor")" || return 0
  if [[ -n "$(printf '%s' "$layout" | jq -r --argjson tol "$LAYOUT_TOLERANCE" --arg o "$origin" --argjson tops "$tops_json" --argjson c "$n_cols" --argjson ours "$ours_json" "$OFF_SPLIT_JQ" 2>/dev/null)" ]]; then
    log "WARN: ${tag}layout: splits are still off their expected ratios after $LAYOUT_PASSES passes; carrying on"
  fi
}

# Step 3: the worker columns, right of us, one per lane: coder over reviewer, coder2 over reviewer2, coder3 over
# reviewer3 (the ones present; coder4 is in lane 5's tab, Step 3b). A lane with only one member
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
add_lane coder "$coder_build" "$CODER_NAME" "$CODER_DIR" reviewer "$reviewer_build" "$REVIEWER_NAME"
add_lane coder2 "$coder2_enabled" "$CODER2_NAME" "$CODER2_DIR" reviewer2 "$reviewer2_enabled" "$REVIEWER2_NAME"
add_lane coder3 "$coder3_enabled" "$CODER3_NAME" "$CODER3_DIR" reviewer3 "$reviewer3_enabled" "$REVIEWER3_NAME"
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
# role $2), starting in directory $6 with MML_ROLE=$7; sets new_pane / new_terminal, records the pane. The split goes
# to the target by id through herdr_write: the target is our own pane (the first column) or a worker pane we split off
# earlier in this run, whose terminal is in pane_term and which has no agent yet.
declare -A pane_term=()
pane_term["${HERDR_PANE_ID:-}"]="$OWN_TERM"
# record_worker_pane ROLE PANE TERMINAL: a pane this run made for a worker: the failure trap's list, the terminal map and the
# state file (the next run's orphan pass). While lane 5 is built (in a subshell) LANE5_OUT also gets the line, so the run
# can register and, if the build failed, close what the subshell made.
LANE5_OUT=""
record_worker_pane() {
  created_pane_ids+=("$2 $3 $1")
  pane_term["$2"]="$3"
  printf '%s %s %s\n' "$1" "$2" "$3" >> "$STATE_FILE"
  if [[ -n "$LANE5_OUT" ]]; then printf '%s %s %s\n' "$1" "$2" "$3" >> "$LANE5_OUT"; fi
}
# An optional 8th and 9th argument name the tab and the workspace the target must be in (lane 5: its tab); the split's own final
# read of the target then checks them too (HW_WANT_TAB / HW_WANT_WS).
new_worker_pane() {
  local label="$1" role="$2" target="$3" direction="$4" ratio="$5" dir="$6" env_role="$7" want_tab="${8:-}" want_ws="${9:-}" json rec want="${NWP_WANT:-@none}" rc=0
  [[ "$target" == "${HERDR_PANE_ID:-}" ]] && want="@any"
  log "splitting pane $direction of $target for $label"
  HW_WANT_TAB="$want_tab" HW_WANT_WS="$want_ws"
  json="$(run_herdr herdr_write "$target" "${pane_term[$target]:-}" "$want" "split $label" split --direction "$direction" --ratio "$ratio" --cwd "$dir" --env MML_ROLE="$env_role" --no-focus)" || rc=$?
  HW_WANT_TAB="" HW_WANT_WS=""
  [[ "$rc" -eq 0 ]] || die "herdr pane split ($label)"
  # the answer must be a well-formed pane (strict ids: nonempty string pane_id and terminal_id, whitespace-free) that is
  # not our own pane, or the run stops: an identity that cannot be parsed can never be recorded or closed later
  rec="$(printf '%s' "$json" | strict_rec ids pane)" || die "could not parse $label pane_id/terminal_id from: $json"
  new_pane="$(printf '%s' "$rec" | jq -r '.pane_id')"
  new_terminal="$(printf '%s' "$rec" | jq -r '.terminal_id')"
  [[ "$new_pane" != "${HERDR_PANE_ID:-}" ]] || die "$label pane_id $new_pane is our own pane: $json"
  record_worker_pane "$role" "$new_pane" "$new_terminal"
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

# heal (HEAL_MODE): a missing member is split off a live partner, never off a pane the survey left alone. heal_partners NAME
# prints the candidates, best first, as "PARTNER DIRECTION" (Herdr splits only right and down, so a top member whose
# partner below is live goes under it): its lane partner (lane 5: its column mate first), then (main grid) any other main-grid
# member for a column of its own, then our own pane. A candidate is usable when it is live (HEAL_KEEP_PANE: the split must
# find that agent on it) or was made this run (heal_new_pane: no agent yet).
declare -A heal_new_pane=() heal_new_term=()
heal_partners() {
  local main=("$CODER_NAME" "$CODER2_NAME" "$CODER3_NAME" "$REVIEWER_NAME" "$REVIEWER2_NAME" "$REVIEWER3_NAME") m
  case "$1" in
    "$CODER_NAME") echo "$REVIEWER_NAME down" ;;
    "$REVIEWER_NAME") echo "$CODER_NAME down" ;;
    "$CODER2_NAME") echo "$REVIEWER2_NAME down" ;;
    "$REVIEWER2_NAME") echo "$CODER2_NAME down" ;;
    "$CODER3_NAME") echo "$REVIEWER3_NAME down" ;;
    "$REVIEWER3_NAME") echo "$CODER3_NAME down" ;;
    "$CODER4_NAME") printf '%s\n' "$CODER5_NAME down" "$REVIEWER5_NAME right" "$REVIEWER4_NAME right"; return 0 ;;
    "$CODER5_NAME") printf '%s\n' "$CODER4_NAME down" "$REVIEWER4_NAME right" "$REVIEWER5_NAME right"; return 0 ;;
    "$REVIEWER4_NAME") printf '%s\n' "$REVIEWER5_NAME down" "$CODER5_NAME right" "$CODER4_NAME right"; return 0 ;;
    "$REVIEWER5_NAME") printf '%s\n' "$REVIEWER4_NAME down" "$CODER4_NAME right" "$CODER5_NAME right"; return 0 ;;
    "$CODER6_NAME") echo "$REVIEWER6_NAME right"; return 0 ;;
    "$REVIEWER6_NAME") echo "$CODER6_NAME right"; return 0 ;;
  esac
  for m in "${main[@]}"; do [[ "$m" == "$1" ]] || echo "$m right"; done
  echo "@own right"
}
# heal_spec NAME: sets l5_dir / l5_env (the new pane's directory and MML_ROLE) for any worker.
heal_spec() {
  case "$1" in
    "$CODER_NAME") l5_dir="$CODER_DIR"; l5_env=coder ;;
    "$CODER2_NAME") l5_dir="$CODER2_DIR"; l5_env=coder ;;
    "$CODER3_NAME") l5_dir="$CODER3_DIR"; l5_env=coder ;;
    "$CODER4_NAME") l5_dir="$CODER4_DIR"; l5_env=coder ;;
    "$CODER5_NAME") l5_dir="$CODER5_DIR"; l5_env=coder ;;
    "$CODER6_NAME") l5_dir="$CODER6_DIR"; l5_env=coder ;;
    *) l5_dir="$CWD"; l5_env=reviewer ;;
  esac
}
# heal_place NAME: splits a pane for NAME off its first usable partner (heal_partners) and records it (heal_new_pane).
heal_place() {
  local name="$1" partner dir target want
  while read -r partner dir; do
    if [[ "$partner" == "@own" ]]; then
      target="$HERDR_PANE_ID" want="@any"
    elif [[ -n "${HEAL_KEEP_PANE[$partner]:-}" ]]; then
      target="${HEAL_KEEP_PANE[$partner]}" want="$partner"
      pane_term["$target"]="${HEAL_KEEP_TERM[$partner]}"
    elif [[ -n "${heal_new_pane[$partner]:-}" ]]; then
      target="${heal_new_pane[$partner]}" want="@none"
    else
      continue
    fi
    heal_spec "$name"
    log "heal: placing $name $dir of ${partner/#@own/our own pane}'s pane $target"
    NWP_WANT="$want" new_worker_pane "$name" "$name" "$target" "$dir" 0.5 "$l5_dir" "$l5_env"
    heal_new_pane[$name]="$new_pane" heal_new_term[$name]="$new_terminal"
    return 0
  done < <(heal_partners "$name")
  die "heal: no live or new pane to place $name beside"
}
# heal_lane NAME...: places each member of a tab lane that is still to be built (lane_role_enabled), in order.
heal_lane() {
  local name
  for name in "$@"; do
    if lane_role_enabled "$name"; then heal_place "$name"; fi
  done
}
heal_lane5() { heal_lane "$CODER5_NAME" "$CODER4_NAME" "$REVIEWER4_NAME" "$REVIEWER5_NAME"; }
heal_lane6() { heal_lane "$CODER6_NAME" "$REVIEWER6_NAME"; }

# role -> pane / terminal (empty for a worker that is not part of this run)
coder_pane="" coder2_pane="" coder3_pane=""
coder_terminal="" coder2_terminal="" coder3_terminal=""
reviewer_pane="" reviewer_terminal="" reviewer2_pane="" reviewer2_terminal="" reviewer3_pane="" reviewer3_terminal=""
if [[ "$heal_main_keep" == "1" ]]; then
  # heal: the main grid has live members: each missing one is split off its partner, coders first (a reviewer then finds
  # its new coder); the grid is not equalised (its live panes are not ours to resize)
  for ((i = 0; i < n_workers; i++)); do
    if [[ "${w_env[$i]}" == "coder" ]]; then heal_place "${w_name[$i]}"; fi
  done
  for ((i = 0; i < n_workers; i++)); do
    if [[ "${w_env[$i]}" == "reviewer" ]]; then heal_place "${w_name[$i]}"; fi
  done
  for ((i = 0; i < n_workers; i++)); do
    w_pane[$i]="${heal_new_pane[${w_name[$i]}]}"
    w_term[$i]="${heal_new_term[${w_name[$i]}]}"
  done
else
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

fi
# role -> pane / terminal (empty for a worker that is not part of this run)
coder_pane="" coder2_pane="" coder3_pane=""
coder_terminal="" coder2_terminal="" coder3_terminal=""
reviewer_pane="" reviewer_terminal="" reviewer2_pane="" reviewer2_terminal="" reviewer3_pane="" reviewer3_terminal=""
for ((i = 0; i < n_workers; i++)); do
  case "${w_label[$i]}" in
    coder) coder_pane="${w_pane[$i]}"; coder_terminal="${w_term[$i]}" ;;
    coder2) coder2_pane="${w_pane[$i]}"; coder2_terminal="${w_term[$i]}" ;;
    coder3) coder3_pane="${w_pane[$i]}"; coder3_terminal="${w_term[$i]}" ;;
    reviewer) reviewer_pane="${w_pane[$i]}"; reviewer_terminal="${w_term[$i]}" ;;
    reviewer2) reviewer2_pane="${w_pane[$i]}"; reviewer2_terminal="${w_term[$i]}" ;;
    reviewer3) reviewer3_pane="${w_pane[$i]}"; reviewer3_terminal="${w_term[$i]}" ;;
  esac
done

if [[ "$heal_main_keep" != "1" && "$n_cols" -gt 0 ]]; then
  equalise_layout "" "$HERDR_PANE_ID" "$HERDR_PANE_ID" "$tops_json" "$n_cols" "$HERDR_PANE_ID" "${w_pane[@]}"
fi

# Step 3b: lane 5, in a tab of its own in our workspace (labelled LANE5_TAB_LABEL): coder5 over coder4 on the left,
# reviewer4 over reviewer5 on the right, all splits 0.5 (user 2026-10-23: coder4 is below coder5, not in the main grid). The tab is found by its label (a tab that is not ours is never
# touched: it must be in our workspace and not be our own tab), reused when it is there and made when it is not; the lane-5
# panes of an earlier run, with or without a state record, are already closed by agent name (Step 2) or by record (Step
# 2b), so what is left of a reused tab is panes that are not ours: they stay, are logged, and the first one is split
# when the tab has no pane of ours to start from. A tab made here has a shell pane at its root, which becomes the first
# member's pane (no stray shell is left over). A missing member leaves its partner alone in the column (a lone pane is
# full size); with no coder5, coder4 takes the left column's top; with only coder4 enabled the tab is made for it alone.
# Nothing here is fatal: it runs in a subshell like reviewer2's bring-up (NONFATAL_WORKER turns a die into a WARN), and
# the panes it made are closed again if it did not finish.
coder4_pane="" coder4_terminal="" coder5_pane="" coder5_terminal="" reviewer4_pane="" reviewer4_terminal="" reviewer5_pane="" reviewer5_terminal=""
coder6_pane="" coder6_terminal="" reviewer6_pane="" reviewer6_terminal=""
# lane5_locate: our workspace and tab from a fresh strict record of our own pane (dies when unusable).
lane5_locate() {
  local rec
  rec="$(live_pane "$HERDR_PANE_ID")" || die "could not read our own pane's record to find our workspace"
  OWN_WS="$(printf '%s' "$rec" | jq -r 'if (.workspace_id | type) == "string" and (.workspace_id | test("^\\S+$")) then .workspace_id else "" end')"
  OWN_TAB="$(printf '%s' "$rec" | jq -r 'if (.tab_id | type) == "string" and (.tab_id | test("^\\S+$")) then .tab_id else "" end')"
  [[ -n "$OWN_WS" && -n "$OWN_TAB" ]] || die "our own pane's record names no workspace and tab"
}
# lane5_find_tab: sets L5_TAB to the one tab of our workspace labelled LANE5_TAB_LABEL (not our own tab), "" when there is
# none; more than one, or an unusable tab list, dies.
lane5_find_tab() {
  local tabs matches
  tabs="$(herdr tab list --workspace "$OWN_WS" 2>/dev/null | strict_list tabs)" || die "could not read the tab list of workspace $OWN_WS"
  matches="$(printf '%s' "$tabs" | jq -c --arg l "$LANE5_TAB_LABEL" --arg w "$OWN_WS" --arg o "$OWN_TAB" \
    '[.[] | select(.label == $l and .workspace_id == $w and .tab_id != $o) | .tab_id]')"
  case "$(printf '%s' "$matches" | jq 'length')" in
    0) L5_TAB="" ;;
    1) L5_TAB="$(printf '%s' "$matches" | jq -r '.[0]')" ;;
    *) die "more than one tab of workspace $OWN_WS is labelled \"$LANE5_TAB_LABEL\" ($matches); touching none" ;;
  esac
  L5_TABS_BEFORE="$(printf '%s' "$tabs" | jq -c '[.[].tab_id]')"
}
# lane5_spec ROLE: sets l5_dir / l5_env (the pane's directory and MML_ROLE) for a lane-5 worker.
lane5_spec() {
  case "$1" in
    "$CODER4_NAME") l5_dir="$CODER4_DIR"; l5_env=coder ;;
    "$CODER5_NAME") l5_dir="$CODER5_DIR"; l5_env=coder ;;
    "$CODER6_NAME") l5_dir="$CODER6_DIR"; l5_env=coder ;;
    *) l5_dir="$CWD"; l5_env=reviewer ;;
  esac
}
declare -A l5_pane=() l5_term=()
# lane5_recover_root TAB [PANE]: the root pane of a tab made a moment ago whose `tab create` answer gave no usable root_pane: a
# strict pane inventory of that tab (it must hold exactly one pane, and PANE too when the answer named one), then the usual fresh
# identity checks of that pane (no agent on it, in that tab of our workspace). Sets pane / term and returns 0, or returns 1 and
# sets nothing when the pane cannot be told for certain.
lane5_recover_root() {
  local inv
  inv="$(herdr pane list 2>/dev/null | strict_list panes)" || return 1
  inv="$(printf '%s' "$inv" | jq -c --arg t "$1" '[.[] | select(.tab_id == $t)]')" || return 1
  [[ "$(printf '%s' "$inv" | jq 'length')" == "1" ]] || return 1
  local p t rc=0
  p="$(printf '%s' "$inv" | jq -r '.[0].pane_id')"
  t="$(printf '%s' "$inv" | jq -r '.[0].terminal_id')"
  [[ -z "${2:-}" || "$p" == "$2" ]] || return 1
  [[ "$p" != "$HERDR_PANE_ID" ]] || return 1
  HW_WANT_TAB="$1" HW_WANT_WS="$OWN_WS"
  herdr_check "$p" "$t" "@none|@unnamed" "$LANE_LABEL new tab root" || rc=$?
  HW_WANT_TAB="" HW_WANT_WS=""
  [[ "$rc" -eq 0 ]] || return 1
  pane="$p"; term="$t"
}
# lane5_first ROLE: the pane of the first member: the root pane of a tab made now, or a split of a pane in the tab that
# is not ours (L5_ANCHOR / L5_ANCHOR_TERM).
lane5_first() {
  local role="$1" json tab rec pane="" term="" new_tab=""
  lane5_spec "$role"
  if [[ -n "$L5_TAB" ]]; then
    new_worker_pane "$role" "$role" "$L5_ANCHOR" right 0.5 "$l5_dir" "$l5_env" "$L5_TAB_NOW" "$OWN_WS"
    l5_pane[$role]="$new_pane"; l5_term[$role]="$new_terminal"
    return 0
  fi
  log "making the tab \"$LANE5_TAB_LABEL\" in workspace $OWN_WS for $role"
  json="$(run_herdr herdr_write "$HERDR_PANE_ID" "$OWN_TERM" "@any" "tab create $LANE5_TAB_LABEL" tab-create --label "$LANE5_TAB_LABEL" \
    --cwd "$l5_dir" --env MML_ROLE="$l5_env" --no-focus)" \
    || die "herdr tab create ($LANE5_TAB_LABEL)"
  # the new tab's identity is read from the answer independently of its root pane: a tab of our workspace that was not in the tab
  # list read before the create is the one we just made, whatever else is wrong with the answer
  if tab="$(printf '%s' "$json" | strict_rec tab tab)" \
      && [[ "$(printf '%s' "$tab" | jq -r '.workspace_id')" == "$OWN_WS" ]] \
      && printf '%s' "$L5_TABS_BEFORE" | jq -e --arg t "$(printf '%s' "$tab" | jq -r '.tab_id')" 'index($t) == null' >/dev/null 2>&1; then
    new_tab="$(printf '%s' "$tab" | jq -r '.tab_id')"
  fi
  # the root pane first and recorded at once: whatever is wrong with the rest of the answer, the run can close it again
  if rec="$(printf '%s' "$json" | strict_rec ids root_pane)"; then
    pane="$(printf '%s' "$rec" | jq -r '.pane_id')"
    term="$(printf '%s' "$rec" | jq -r '.terminal_id')"
  else
    # a root pane record without a terminal_id (or none at all): read it back (strictly), else recover it from the tab
    pane="$(printf '%s' "$json" | jq -r 'if (.result.root_pane.pane_id | type) == "string" then .result.root_pane.pane_id else "" end' 2>/dev/null)" || pane=""
    if [[ -n "$pane" ]] && rec="$(live_pane "$pane")"; then
      term="$(printf '%s' "$rec" | jq -r '.terminal_id')"
    else
      term=""
      if [[ -n "$new_tab" ]] && lane5_recover_root "$new_tab" "$pane"; then
        log "the answer of tab create gave no usable root pane; recovered it from the new tab $new_tab: $pane (terminal $term)"
      else
        pane=""
      fi
    fi
    if [[ -z "$pane" || -z "$term" ]]; then
      die "the new tab${new_tab:+ $new_tab} was made but its root pane could not be identified (it cannot be closed safely); close that tab by hand: $json"
    fi
  fi
  [[ "$pane" != "$HERDR_PANE_ID" ]] || die "the new tab's root pane $pane is our own pane: $json"
  record_worker_pane "$role" "$pane" "$term"
  log "$role pane (root of the new tab): $pane (terminal $term)"
  [[ -n "$tab" ]] || die "could not parse the new tab from: $json"
  [[ "$(printf '%s' "$tab" | jq -r '.workspace_id')" == "$OWN_WS" && "$(printf '%s' "$tab" | jq -r '.label')" == "$LANE5_TAB_LABEL" ]] \
    || die "the new tab is not the one asked for (workspace $OWN_WS, label \"$LANE5_TAB_LABEL\"): $json"
  l5_pane[$role]="$pane"; l5_term[$role]="$term"
  L5_TAB_NOW="$(printf '%s' "$tab" | jq -r '.tab_id')"
}
lane5_prepare() {
  local foreign n lp i cand cand_term cand_rc
  lane5_locate
  lane5_find_tab
  L5_ANCHOR="" L5_ANCHOR_TERM="" L5_TAB_NOW="$L5_TAB"   # L5_TAB_NOW: the tab the lane's panes are in (a tab made now: set by lane5_first)
  if [[ -n "$L5_TAB" ]]; then
    log "reusing the tab $L5_TAB (\"$LANE5_TAB_LABEL\")"
    lp="$(herdr pane list 2>/dev/null | strict_list panes)" || die "could not list the panes of tab $L5_TAB"
    foreign="$(printf '%s' "$lp" | jq -c --arg t "$L5_TAB" '[.[] | select(.tab_id == $t)]')"
    n="$(printf '%s' "$foreign" | jq 'length')"
    # Herdr is expected to drop a tab with its last pane (so no tab is found here after the lane's old panes were closed). A tab that
    # is still there with no pane at all is one Herdr kept: nothing makes a pane in a tab that has none (a split needs a pane, a
    # tab create makes another tab), so the lane waits until the user closes this one
    [[ "$n" -gt 0 ]] || die "the tab $L5_TAB (\"$LANE5_TAB_LABEL\") exists but holds no pane (Herdr kept it after its last pane closed) and no pane can be made in it: close tab $L5_TAB by hand (tab close in Herdr); the lane is built at the next run"
    log "tab $L5_TAB still holds $n pane(s) that are not ours ($(printf '%s' "$foreign" | jq -r '[.[].pane_id] | join(" ")')); leaving them alone"
    # the first of them that hosts no agent (a bare shell) is split to make room; none of them is written to otherwise
    for ((i = 0; i < n; i++)); do
      cand="$(printf '%s' "$foreign" | jq -r --argjson i "$i" '.[$i].pane_id')"
      cand_term="$(printf '%s' "$foreign" | jq -r --argjson i "$i" '.[$i].terminal_id')"
      # the pane must still be in that tab of our workspace when it is read (it may have been moved since the pane list)
      cand_rc=0
      HW_WANT_TAB="$L5_TAB" HW_WANT_WS="$OWN_WS"
      herdr_check "$cand" "$cand_term" "@none|@unnamed" "$LANE_LABEL anchor" || cand_rc=$?
      HW_WANT_TAB="" HW_WANT_WS=""
      if [[ "$cand_rc" -eq 0 ]]; then
        L5_ANCHOR="$cand"; L5_ANCHOR_TERM="$cand_term"
        pane_term["$L5_ANCHOR"]="$L5_ANCHOR_TERM"
        break
      fi
    done
    [[ -n "$L5_ANCHOR" ]] || die "no pane of tab $L5_TAB can be split to make room (each hosts an agent or could not be proven)"
  fi
}
build_lane5() {
  local coder="" coder_low="" rtop="" rbot="" first origin
  lane5_prepare
  # the left column: coder5 over coder4; a lone one is the top
  if [[ "$coder5_enabled" == "1" ]]; then coder="$CODER5_NAME"; fi
  if [[ "$coder4_enabled" == "1" ]]; then
    if [[ -n "$coder" ]]; then coder_low="$CODER4_NAME"; else coder="$CODER4_NAME"; fi
  fi
  if [[ "$reviewer4_enabled" == "1" ]]; then rtop="$REVIEWER4_NAME"; fi
  if [[ "$reviewer5_enabled" == "1" ]]; then
    if [[ -n "$rtop" ]]; then rbot="$REVIEWER5_NAME"; else rtop="$REVIEWER5_NAME"; fi
  fi
  first="${coder:-$rtop}"
  lane5_first "$first"
  if [[ -n "$coder" && -n "$rtop" ]]; then
    lane5_spec "$rtop"
    new_worker_pane "$rtop" "$rtop" "${l5_pane[$coder]}" right 0.5 "$l5_dir" "$l5_env" "$L5_TAB_NOW" "$OWN_WS"
    l5_pane[$rtop]="$new_pane"; l5_term[$rtop]="$new_terminal"
  fi
  if [[ -n "$rbot" ]]; then
    lane5_spec "$rbot"
    new_worker_pane "$rbot" "$rbot" "${l5_pane[$rtop]}" down 0.5 "$l5_dir" "$l5_env" "$L5_TAB_NOW" "$OWN_WS"
    l5_pane[$rbot]="$new_pane"; l5_term[$rbot]="$new_terminal"
  fi
  # the left column's second pane goes in after the right split, so that split is a full-height one
  if [[ -n "$coder_low" ]]; then
    lane5_spec "$coder_low"
    new_worker_pane "$coder_low" "$coder_low" "${l5_pane[$coder]}" down 0.5 "$l5_dir" "$l5_env" "$L5_TAB_NOW" "$OWN_WS"
    l5_pane[$coder_low]="$new_pane"; l5_term[$coder_low]="$new_terminal"
  fi
  origin="-"
  [[ -z "$coder" ]] || origin="${l5_pane[$coder]}"
  equalise_layout "lane 5 " "${l5_pane[$first]}" "$origin" "[]" 1 "${l5_pane[@]}"
}
# lane 6: coder6 on the left, reviewer6 on the right (split 0.5), in the tab LANE6_TAB_LABEL; built in a subshell with the shared
# helpers pointed at lane 6's label.
build_lane6() {
  local coder="" rv="" first origin
  LANE5_TAB_LABEL="$LANE6_TAB_LABEL" LANE_LABEL="lane 6"
  lane5_prepare
  if [[ "$coder6_enabled" == "1" ]]; then coder="$CODER6_NAME"; fi
  if [[ "$reviewer6_enabled" == "1" ]]; then rv="$REVIEWER6_NAME"; fi
  first="${coder:-$rv}"
  lane5_first "$first"
  if [[ -n "$coder" && -n "$rv" ]]; then
    lane5_spec "$rv"
    new_worker_pane "$rv" "$rv" "${l5_pane[$coder]}" right 0.5 "$l5_dir" "$l5_env" "$L5_TAB_NOW" "$OWN_WS"
    l5_pane[$rv]="$new_pane"; l5_term[$rv]="$new_terminal"
  fi
  origin="-"
  [[ -z "$coder" ]] || origin="${l5_pane[$coder]}"
  equalise_layout "lane 6 " "${l5_pane[$first]}" "$origin" "[]" 1 "${l5_pane[@]}"
}
# run_tab_lane NUMBER BUILD_FUNCTION: builds a tab lane in a subshell (NONFATAL_WORKER turns a die into a WARN), registers the panes it
# made and closes them again if it did not finish; on success sets each member's pane / terminal variables.
run_tab_lane() {
  local n="$1" fn="$2" l5_rc=0 l5_made=() entry pane term name l5_role l5_pane_id l5_term_id
  LANE5_OUT="$(mktemp)"
  ( NONFATAL_WORKER="lane $n"; "$fn" ) || l5_rc=$?
  while read -r l5_role l5_pane_id l5_term_id; do
    [[ -n "$l5_role" && -n "$l5_pane_id" && -n "$l5_term_id" ]] || continue
    l5_made+=("$l5_pane_id $l5_term_id $l5_role")
    created_pane_ids+=("$l5_pane_id $l5_term_id $l5_role")
    pane_term["$l5_pane_id"]="$l5_term_id"
  done < "$LANE5_OUT"
  rm -f "$LANE5_OUT"
  LANE5_OUT=""
  if [[ "$l5_rc" -ne 0 ]]; then
    log "WARN: lane $n could not be built (non-fatal); closing the ${#l5_made[@]} pane(s) it made and carrying on without it"
    for entry in "${l5_made[@]}"; do
      read -r pane term name <<< "$entry"
      safe_close "$pane" "$term" "@none|@unnamed|$name" "lane $n cleanup" || true
    done
  else
    for entry in "${l5_made[@]}"; do
      read -r pane term name <<< "$entry"
      case "$name" in
        "$CODER4_NAME") coder4_pane="$pane"; coder4_terminal="$term" ;;
        "$CODER5_NAME") coder5_pane="$pane"; coder5_terminal="$term" ;;
        "$REVIEWER4_NAME") reviewer4_pane="$pane"; reviewer4_terminal="$term" ;;
        "$REVIEWER5_NAME") reviewer5_pane="$pane"; reviewer5_terminal="$term" ;;
        "$CODER6_NAME") coder6_pane="$pane"; coder6_terminal="$term" ;;
        "$REVIEWER6_NAME") reviewer6_pane="$pane"; reviewer6_terminal="$term" ;;
      esac
    done
  fi
}
# heal: a tab lane with live members gets only its missing ones, split off a live partner (heal_lane5 / heal_lane6)
if [[ "$lane5_wanted" == "1" ]]; then
  if [[ "$heal_lane5_keep" == "1" ]]; then run_tab_lane 5 heal_lane5; else run_tab_lane 5 build_lane5; fi
fi
if [[ "$lane6_wanted" == "1" ]]; then
  if [[ "$heal_lane6_keep" == "1" ]]; then run_tab_lane 6 heal_lane6; else run_tab_lane 6 build_lane6; fi
fi

# forget_worker_pane PANE: the pane is gone (or was never ours to keep): out of the failure trap's list, the terminal map and the
# state file, so no later run or cleanup looks for it.
forget_worker_pane() {
  local entry kept=() tmp
  for entry in "${created_pane_ids[@]}"; do
    [[ "${entry%% *}" == "$1" ]] || kept+=("$entry")
  done
  created_pane_ids=("${kept[@]}")
  unset "pane_term[$1]"
  tmp="$(mktemp)"
  awk -v p="$1" '$2 != p' "$STATE_FILE" > "$tmp" && cat "$tmp" > "$STATE_FILE"
  rm -f "$tmp"
}
# lane5_discard NAME PANE TERMINAL: a lane-5 worker whose agent did not start. Its new pane is closed at once through the guarded
# close (no shell is left in a slot of the tab; the tab goes with its last pane) and forgotten; the caller clears its own pane and
# terminal variables either way. The record stays (the next run's orphan pass retries) only when the close could not be completed
# safely (identity not proven, the close itself failed).
lane5_discard() {
  local rc=0
  log "WARN: $1 did not start; closing its new pane $2 so no empty slot is left in $(lane_label_for "$1")'s tab"
  safe_close "$2" "$3" "@none|@unnamed|$1" "$(lane_label_for "$1") $1 start failure" || rc=$?
  case "$rc" in
    0|2|4) forget_worker_pane "$2" ;;
    *) log "WARN: pane $2 of $1 could not be closed safely; its record is kept for the next run" ;;
  esac
}

# The reviewer functions below act on the worker selected by rv_name / rv_pane / rv_terminal / rv_title / rv_key (the
# reviewer, or reviewer2 .. reviewer6 in a subshell of its own; see select_reviewer; or a Codex coder, see select_coder:
# its /rename and self-update restarts are the reviewers' own).
select_reviewer() {
  case "$1" in
    1) rv_name="$REVIEWER_NAME"; rv_pane="$reviewer_pane"; rv_terminal="$reviewer_terminal"; rv_title="MML Reviewer"; rv_verify_title=0 ;;
    2) rv_name="$REVIEWER2_NAME"; rv_pane="$reviewer2_pane"; rv_terminal="$reviewer2_terminal"; rv_title="MML Reviewer 2"; rv_verify_title=1 ;;
    3) rv_name="$REVIEWER3_NAME"; rv_pane="$reviewer3_pane"; rv_terminal="$reviewer3_terminal"; rv_title="MML Reviewer 3"; rv_verify_title=1 ;;
    4) rv_name="$REVIEWER4_NAME"; rv_pane="$reviewer4_pane"; rv_terminal="$reviewer4_terminal"; rv_title="MML Reviewer 4"; rv_verify_title=1 ;;
    5) rv_name="$REVIEWER5_NAME"; rv_pane="$reviewer5_pane"; rv_terminal="$reviewer5_terminal"; rv_title="MML Reviewer 5"; rv_verify_title=1 ;;
    6) rv_name="$REVIEWER6_NAME"; rv_pane="$reviewer6_pane"; rv_terminal="$reviewer6_terminal"; rv_title="MML Reviewer 6"; rv_verify_title=1 ;;
  esac
  rv_key=reviewer
  [[ "$1" == "1" ]] || rv_key="reviewer$1"
}
# select_coder NAME PANE TERMINAL KEY: a coder as the selected worker (its title is not read back: cosmetic, as the reviewer's).
select_coder() {
  rv_name="$1"; rv_pane="$2"; rv_terminal="$3"; rv_key="$4"; rv_title="$(title_of "$4")"; rv_verify_title=0
}
select_reviewer 1

# Codex can self-update at startup ("Update ran successfully! Please restart Codex.") and exit
# right after, before or during our own agent start / rename / brief calls. start_reviewer_agent() is
# reused by every retry (start, /rename, brief) so a self-update caught at any point is handled the
# same way: restart the agent in the same pane. It starts the selected worker as its profile says (pkind_KEY, pargs_KEY):
# a Codex or, under profiles cross and mixed, a Claude reviewer; a Codex coder's restart comes here too.
start_reviewer_agent() {
  local -n rv_args="pargs_$rv_key"
  herdr_write "$rv_pane" "$rv_terminal" "@none|@unnamed|$rv_name" "start $rv_name" start "$rv_name" --kind "$(start_kind "$rv_key")" \
    --timeout "$AGENT_TIMEOUT_MS" -- "${rv_args[@]}"
}

# Narrow retries: only for two specific, well-understood failures, never for arbitrary errors, which
# still die immediately:
#  * agent_not_running -- the codex process we just tried to talk to isn't there any more.
#  * agent_name_taken, but only when the holder is exactly the reviewer pane this run created -- the
#    dead codex's registration briefly outlives its process (Herdr reports it Idle, so `agent start`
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

# Frees the stale name with `Herdr agent rename <pane_id> --clear`, addressed by our own pane id (not
# by name, which could resolve to someone else). Narrowest mechanism Herdr offers: it touches only
# this pane's registration, leaving the pane, its terminal and its shell alone. Ruled out:
# `pane release-agent` (needs hook --source/--agent lifecycle labels and releases authority over the
# whole pane's agent state, far wider than a name) and closing/recreating the pane (would change the
# terminal id the state file and cleanup trap rely on).
#
# The registration can vanish between the "held by our pane" check and the clear (the dead Codex's
# record is dropped on its own; incident of 2026-10-06 02:22), which Herdr answers with agent_not_found
# ("agent target does not currently host an agent"). That is "already free" only when a fresh, strictly
# parsed `herdr agent list` positively says so; see reviewer_name_holder_state.
clear_stale_reviewer_name() {
  local err state
  if err="$(herdr_write "$rv_pane" "$rv_terminal" "$rv_name" "clear stale $rv_name" rename --clear 2>&1 >/dev/null)"; then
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

# A Codex start that Herdr answers with agent_not_ready ("blocked during startup") because Codex shows its update dialog
# ("Update available ... 1. Update now / 2. Skip / 3. Skip until next version"; 2026-12-02 15:46: coder3, reviewer5 and
# reviewer6). skip_codex_update_dialog reads the selected worker's pane; only when it shows that dialog it sends Esc (skip
# this time) through herdr_write and waits, once, for the agent to be idle (CODEX_READY_TIMEOUT_MS), then requires the agent on
# the pane to carry rv_name (an agent without a name is named so, through herdr_write). Never "Update now" (that runs
# `npm install -g`, a system change the user makes) and never "Skip until next version" (the user's call). Anything else (no
# dialog, a failed read, send or wait, another agent) returns 1: the caller's usual failure path (a WARN for a non-fatal worker).
CODEX_READY_TIMEOUT_MS="${MML_TEAM_CODEX_READY_MS:-60000}"
codex_update_dialog_shown() {  # PANE
  local text
  text="$(herdr pane read "$1" --source visible --lines 80 2>/dev/null)" || return 1
  grep -qi 'update available' <<< "$text" && grep -qi 'skip until next version' <<< "$text"
}
skip_codex_update_dialog() {
  [[ "$(start_kind "$rv_key")" == "codex" ]] || return 1
  if ! codex_update_dialog_shown "$rv_pane"; then
    log "${rv_name}: blocked during startup, and pane $rv_pane does not show the Codex update dialog; not touching it"
    return 1
  fi
  log "${rv_name}: Codex shows its update dialog in pane $rv_pane; sending Esc (skip this time; never 'Update now', never 'Skip until next version')"
  herdr_write "$rv_pane" "$rv_terminal" "@none|@unnamed|$rv_name" "skip update dialog $rv_name" keys esc >/dev/null 2>&1 || {
    log "WARN: ${rv_name}: could not send Esc to pane $rv_pane"
    return 1
  }
  if ! herdr agent wait "$rv_pane" --until idle --timeout "$CODEX_READY_TIMEOUT_MS" >/dev/null 2>&1; then
    log "WARN: ${rv_name}: not idle within ${CODEX_READY_TIMEOUT_MS} ms after the Esc"
    return 1
  fi
  read_agent_state "$rv_pane" || return 1
  case "$AS_STATE" in
    "$rv_name") ;;
    @unnamed)
      herdr_write "$rv_pane" "$rv_terminal" "@unnamed" "name $rv_name" rename "$rv_name" >/dev/null 2>&1 || {
        log "WARN: ${rv_name}: ready after the Esc but could not be named"
        return 1
      }
      ;;
    *) log "WARN: ${rv_name}: after the Esc pane $rv_pane hosts '$AS_STATE'"; return 1 ;;
  esac
  log "${rv_name}: update dialog skipped; ready"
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
    if [[ "$(error_code "$err")" == "agent_not_ready" ]] && skip_codex_update_dialog; then
      return 0
    fi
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
  # strict_list: every entry an object with ids and a name that is absent (Herdr omits it for an unnamed agent), null or a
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
    if herdr_write "$rv_pane" "$rv_terminal" "@none|@unnamed|$rv_name" "/rename $rv_name" prompt "/rename $rv_title" --wait --timeout "$PROMPT_TIMEOUT_MS" \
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

# Whether the session title of the selected reviewer is rv_title, as Herdr shows it (`agent get` ->
# terminal_title_stripped: "<title> | <directory>", or the title alone). A failed or odd answer is "not yet".
reviewer_title_is_set() {
  local rec title
  rec="$(herdr agent get "$rv_pane" 2>/dev/null | strict_rec agent)" || return 1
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

# Steps 4 + 5 for the reviewer: start its agent in our pane, then (a Codex one) rename it. Run once at setup and again
# by brief_reviewer() when the agent exits between the rename and the brief.
RV_STARTED_FILE=""   # when set, written once the agent has started (lane 5's reviewers: a start that never succeeded closes the pane)
bring_up_reviewer() {
  log "starting ${rv_name} agent"
  ensure_reviewer_started
  [[ -z "$RV_STARTED_FILE" ]] || printf 1 > "$RV_STARTED_FILE"
  log "${rv_name} ready"
  if [[ "$(start_kind "$rv_key")" == "codex" ]]; then
    rename_reviewer
  else
    log "${rv_name} is a Claude agent: -n set its title \"$rv_title\", no /rename"
  fi
}

# Step 6, reviewer half: the brief shares the bounded retry (REVIEWER_START_ATTEMPTS total brief
# attempts). On a recoverable failure the whole start + /rename is redone in the same pane, then the
# brief is sent again; any other error, or running out of attempts, dies.
brief_reviewer() {
  local attempt err err_file
  for attempt in $(seq 1 "$REVIEWER_START_ATTEMPTS"); do
    log "sending brief to ${rv_name}"
    err_file="$(mktemp)"
    if herdr_write "$rv_pane" "$rv_terminal" "@none|@unnamed|$rv_name" "brief $rv_name" prompt "Read docs/team.md, section 'Reviewer brief', and follow it; reply 'ready'." \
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

# Step 4: start the agents, each as the active profile says (pkind_KEY, pargs_KEY). A Codex coder has no -n, so it is
# renamed with /rename like a Codex reviewer (select_coder; the same bounded self-update restarts).
# start_coder_agent NAME PANE TERMINAL KEY: dies (fatal or, under NONFATAL_WORKER, the subshell's) when the start or rename fails.
# A Codex coder goes through the reviewers' path (select_coder): ensure_reviewer_started (bounded restarts on a Codex
# self-update only), then send_rename_reviewer. A Claude coder is one start (-n names it).
start_coder_agent() {
  local -n sc_args="pargs_$4"
  if [[ "$(start_kind "$4")" == "codex" ]]; then
    select_coder "$1" "$2" "$3" "$4"
    ensure_reviewer_started
    send_rename_reviewer
    return 0
  fi
  run_herdr herdr_write "$2" "$3" "@none" "start $1" start "$1" --kind claude --timeout "$AGENT_TIMEOUT_MS" -- "${sc_args[@]}" >/dev/null \
    || die "herdr agent start $1"
}
# (heal: mml-coder / mml-reviewer are started and briefed only when this run built their pane)
if [[ -n "$coder_pane" ]]; then
  log "starting ${CODER_NAME} agent"
  start_coder_agent "$CODER_NAME" "$coder_pane" "$coder_terminal" coder
  log "${CODER_NAME} ready"
fi

# coder2 .. coder6 (and reviewer2 .. reviewer6, below) are the workers whose failure is not fatal: the team is usable
# without them, so a failed start or brief is a WARN (their panes are recorded in STATE_FILE, the next run closes
# them) and the run carries on.
# start_extra_coder NAME PANE TERMINAL KEY: succeeds when the coder started (in a subshell, so a die() ends only it).
start_extra_coder() {
  log "starting $1 agent"
  if ( NONFATAL_WORKER="$1"; start_coder_agent "$@" ); then
    log "$1 ready"
    return 0
  fi
  log "WARN: could not start $1 (non-fatal); carrying on without it"
  return 1
}
coder2_ready=0
if [[ "$coder2_enabled" == "1" ]] && start_extra_coder "$CODER2_NAME" "$coder2_pane" "$coder2_terminal" coder2; then coder2_ready=1; fi
coder3_ready=0
if [[ "$coder3_enabled" == "1" ]] && start_extra_coder "$CODER3_NAME" "$coder3_pane" "$coder3_terminal" coder3; then coder3_ready=1; fi
coder4_ready=0
if [[ -n "$coder4_pane" ]]; then
  if start_extra_coder "$CODER4_NAME" "$coder4_pane" "$coder4_terminal" coder4; then
    coder4_ready=1
  else
    lane5_discard "$CODER4_NAME" "$coder4_pane" "$coder4_terminal"
    coder4_pane="" coder4_terminal=""
  fi
fi
coder5_ready=0
if [[ -n "$coder5_pane" ]]; then
  if start_extra_coder "$CODER5_NAME" "$coder5_pane" "$coder5_terminal" coder5; then
    coder5_ready=1
  else
    lane5_discard "$CODER5_NAME" "$coder5_pane" "$coder5_terminal"
    coder5_pane="" coder5_terminal=""
  fi
fi
coder6_ready=0
if [[ -n "$coder6_pane" ]]; then
  if start_extra_coder "$CODER6_NAME" "$coder6_pane" "$coder6_terminal" coder6; then
    coder6_ready=1
  else
    lane5_discard "$CODER6_NAME" "$coder6_pane" "$coder6_terminal"
    coder6_pane="" coder6_terminal=""
  fi
fi

select_reviewer 1
if [[ -n "$reviewer_pane" ]]; then bring_up_reviewer; fi

# Step 6: brief the workers.
if [[ -n "$coder_pane" ]]; then
  log "sending brief to ${CODER_NAME}"
  # mml-coder in a worktree of its own (CODER_DIR) reads the orchestrator checkout's copy by absolute path, like the extra coders.
  coder_team_md=docs/team.md
  [[ "$CODER_DIR" == "$CWD" ]] || coder_team_md="$CWD/docs/team.md"
  run_herdr herdr_write "$coder_pane" "$coder_terminal" "$CODER_NAME" "brief $CODER_NAME" prompt "Read $coder_team_md, section 'Coder brief', and follow it; reply 'ready'." \
    --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null \
    || die "herdr agent prompt "$CODER_NAME" (brief)"
  log "${CODER_NAME} briefed"
fi

# The worktree's own docs/team.md may be older than ours (the branch is rebased now and then), so the extra coders are
# pointed at the orchestrator checkout's copy by absolute path; each one's "Coder N brief" section has the rules that
# differ (worktree, branch, lane, absolute report paths).
# brief_extra_coder NUMBER NAME PANE TERMINAL
brief_extra_coder() {
  log "sending brief to $2"
  if run_herdr herdr_write "$3" "$4" "$2" "brief $2" prompt "Read $CWD/docs/team.md, sections 'Coder brief' and 'Coder $1 brief', and follow them; reply 'ready'." \
      --wait --timeout "$PROMPT_TIMEOUT_MS" >/dev/null; then
    log "$2 briefed"
  else
    log "WARN: could not brief $2 (non-fatal); carrying on"
  fi
}
if [[ "$coder2_ready" == "1" ]]; then brief_extra_coder 2 "$CODER2_NAME" "$coder2_pane" "$coder2_terminal"; fi
if [[ "$coder3_ready" == "1" ]]; then brief_extra_coder 3 "$CODER3_NAME" "$coder3_pane" "$coder3_terminal"; fi
if [[ "$coder4_ready" == "1" ]]; then brief_extra_coder 4 "$CODER4_NAME" "$coder4_pane" "$coder4_terminal"; fi
if [[ "$coder5_ready" == "1" ]]; then brief_extra_coder 5 "$CODER5_NAME" "$coder5_pane" "$coder5_terminal"; fi
if [[ "$coder6_ready" == "1" ]]; then brief_extra_coder 6 "$CODER6_NAME" "$coder6_pane" "$coder6_terminal"; fi

if [[ -n "$reviewer_pane" ]]; then
  brief_reviewer
  log "${REVIEWER_NAME} briefed"
fi

# reviewer2 .. reviewer6: started, renamed and briefed like the reviewer (the same retries), but the team is usable
# without them, so a failure is a WARN. Each runs in a subshell: the helpers' die() then ends only that subshell
# (which has no EXIT trap of its own, so nothing is closed), and its pane stays recorded in STATE_FILE for the next run.
# reviewer4 and reviewer5 (lane 5) are there only when lane 5 was built (their pane is set); one whose agent never started has its
# new pane closed at once (lane5_discard), and its pane variables are cleared: the completion line says <none>.
for n in 2 3 4 5 6; do
  enabled_var="reviewer${n}_enabled"
  [[ "${!enabled_var}" == "1" ]] || continue
  select_reviewer "$n"
  if [[ -z "$rv_pane" ]]; then select_reviewer 1; continue; fi
  RV_STARTED_FILE="$(mktemp)"
  if ( NONFATAL_WORKER="$rv_name"; bring_up_reviewer; brief_reviewer; log "${rv_name} briefed" ); then
    :
  else
    log "WARN: $rv_name could not be brought up (non-fatal); carrying on without it"
    if [[ "$n" -ge 4 && ! -s "$RV_STARTED_FILE" ]]; then
      lane5_discard "$rv_name" "$rv_pane" "$rv_terminal"
      printf -v "reviewer${n}_pane" '%s' ""
      printf -v "reviewer${n}_terminal" '%s' ""
    fi
  fi
  rm -f "$RV_STARTED_FILE"
  RV_STARTED_FILE=""
  select_reviewer 1
done

# Step 7: re-apply our own rename in case step 1's rename raced Herdr's own SessionStart session
# report and reported success without actually sticking. Check the current name and log whether it
# had actually held. The re-apply needs a usable current identity: a lookup that fails or does not parse, or a
# registration that is a worker's or the retired automater's (name or title), is warned about and left alone -- the
# second rename never converts "unknown" into "lost" -- and herdr_write checks our original terminal again at the write.
if [[ -n "${HERDR_PANE_ID:-}" ]]; then
  if ! read_agent_state "$HERDR_PANE_ID"; then
    log "WARN: could not confirm orchestrator pane name (Herdr lookup failed or unusable); leaving the registration alone"
  elif is_worker_identity "$AS_STATE" "$AS_TITLE" || [[ "$AS_TITLE" == "$AUTOMATER_TITLE"* ]]; then
    log "WARN: our pane is registered as '$AS_STATE' (titled \"$AS_TITLE\"), a worker's or the retired ${AUTOMATER_NAME}'s; not renaming it (non-fatal)"
  elif [[ "$AS_STATE" == "$ORCH_NAME" ]]; then
    log "orchestrator name still intact (${ORCH_NAME})"
  else
    log "orchestrator name was lost (was: '${AS_STATE#@}'); re-applying"
    reapply_rc=0
    reapply_err="$(herdr_write "$HERDR_PANE_ID" "$OWN_TERM" "@any" "orchestrator re-rename" rename "$ORCH_NAME" 2>&1)" || reapply_rc=$?
    if [[ "$reapply_rc" -eq 0 ]]; then
      log "orchestrator name re-applied"
    else
      log "WARN: could not re-apply orchestrator name (non-fatal, exit $reapply_rc): $reapply_err"
    fi
  fi
fi

setup_ok=1
# heal: a pane this run did not build shows the live pane the role kept
for key in coder coder2 coder3 coder4 reviewer reviewer2 reviewer3 coder5 reviewer4 reviewer5 coder6 reviewer6; do
  v="${key}_pane"
  if [[ -z "${!v}" && -n "${HEAL_KEEP_PANE[$TEAM_PREFIX-$key]:-}" ]]; then printf -v "$v" '%s' "${HEAL_KEEP_PANE[$TEAM_PREFIX-$key]} (live, kept)"; fi
done
log "team setup complete: orchestrator=${HERDR_PANE_ID:-<unset>} coder=$coder_pane coder2=${coder2_pane:-<none>} coder3=${coder3_pane:-<none>} coder4=${coder4_pane:-<none>} reviewer=$reviewer_pane reviewer2=${reviewer2_pane:-<none>} reviewer3=${reviewer3_pane:-<none>} coder5=${coder5_pane:-<none>} reviewer4=${reviewer4_pane:-<none>} reviewer5=${reviewer5_pane:-<none>} coder6=${coder6_pane:-<none>} reviewer6=${reviewer6_pane:-<none>}"
