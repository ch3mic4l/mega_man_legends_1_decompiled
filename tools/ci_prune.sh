#!/usr/bin/env bash
# Prunes old test trees from tools/ci_local.sh's cache (task m7-ciprune1). Every farm test (tools/servbot_farmtest.sh ->
# ci_local.sh --keep) leaves a ~2 GB worktree in ${XDG_CACHE_HOME:-~/.cache}/mml-ci/<shortsha>-<YYYYMMDD>-<HHMMSS> plus its data under
# the main repo's .git/worktrees (88 of them had grown to 175 GB + 22 GB, user 2026-11-09). servbot_farmtest.sh runs this once per
# run, best effort. Only directories whose whole name matches that pattern are candidates: the <name>.logs directories beside
# them (reviewers read them), farmtest-queue, the lock and ticket files and every other name are never touched.
# Usage: tools/ci_prune.sh [--days N] [--dry-run] [--help]   (run from inside the repo; exit 0, 1 a removal or the prune failed, 2 usage)
set -u

usage() {
  cat <<'EOF'
Usage: tools/ci_prune.sh [--days N] [--dry-run] [--help]

Removes ci_local.sh test trees older than N days (default 2) from ${XDG_CACHE_HOME:-~/.cache}/mml-ci.
A candidate is a directory (not a symlink) whose whole name matches <7-40 hex>-<YYYYMMDD>-<HHMMSS> (ci_local.sh's
<shortsha> is `git rev-parse --short`, whose length grows with the repo) and whose date stamp is more than N days
before now. It is kept when it is in use:
  - a process has its cwd, executable or an open file inside it (/proc/*/cwd, exe, fd);
  - a process's command line names it (/proc/*/cmdline; this script's own PIDs are skipped, so the check never
    matches itself);
  - a live ci_local.sh run pinned it: the run's <tree>.logs/ci_local.pin ("PID BOOT_ID START_TIME SHA DIR",
    written before the tree exists, removed on exit) names it and that process still lives (same pid, boot id
    and start time). The pin is found in the cache, or beside the run's --dir. A live ci_local.sh process with
    no valid pin (starting up, or an older ci_local.sh) keeps every candidate: its REV (HEAD, a branch) may name
    another commit by now, so it is never resolved again. One whose environment (it says which cache is the run's)
    cannot be read is read again for about 10 s: it is ignored only when it is gone by then or names another cache;
    unreadable to the end it keeps every candidate, and the reason names it;
  - a live farm test using this cache still waiting for a slot tests its commit (a servbot_farmtest.sh REV process, whether it
    holds a ticket in farmtest-queue or not: REV resolved in that process's cwd; an unresolvable REV keeps
    every candidate).
Otherwise disks/us/MEGAMAN_LEGENDS.chd is unlinked when it is a symlink (never followed: the real disc image is
read-only), then `git worktree remove --force` runs in the main repo (found by `git rev-parse --git-common-dir`
from the current directory), and one `git worktree prune` runs at the end. A candidate the main repo does not list
as a worktree is left alone with a warning. Never touched: *.logs, farmtest-queue, lock and ticket files, and any
other name.

  --days N    age limit in whole days (default 2; 0 = every candidate not in use)
  --dry-run   remove nothing; list the trees that would go
Output: one summary line `ci_prune: removed N, kept M in use, K recent` (dry run: `ci_prune: dry run: would remove N,
kept M in use, K recent`, after one `ci_prune: would remove DIR` line per tree); errors and warnings on stderr.
Exit status: 0; 1 when a removal or the final prune failed (the summary still prints and ends ", F failed"); 2 on a
usage error or outside a git repository.
EOF
}

DAYS=2
DRY=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --days)
      [[ $# -ge 2 && $2 =~ ^[0-9]+$ ]] || { echo "ci_prune: --days needs a whole number" >&2; exit 2; }
      DAYS=$((10#$2)); shift 2 ;;
    --dry-run) DRY=1; shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "ci_prune: unknown argument: $1" >&2; usage >&2; exit 2 ;;
  esac
done

common="$(git rev-parse --path-format=absolute --git-common-dir 2>/dev/null)" || {
  echo "ci_prune: not inside a git repository" >&2; exit 2; }
MAIN="$(dirname -- "$common")"
CACHE="$(realpath -m -- "${XDG_CACHE_HOME:-$HOME/.cache}/mml-ci")"
if [[ ! -d $CACHE ]]; then
  if [[ $DRY -eq 1 ]]; then echo "ci_prune: dry run: would remove 0, kept 0 in use, 0 recent"
  else echo "ci_prune: removed 0, kept 0 in use, 0 recent"; fi
  exit 0
fi

now=$(date +%s)
limit=$((now - DAYS * 86400))

# --- candidates: matching names, older than the limit ---------------------------------------------------------------
declare -a OLD=()        # names of old candidates
declare -A OLDSET=()     # name -> 1
recent=0
# ci_local.sh names a tree $(git rev-parse --short SHA)-$(date +%Y%m%d-%H%M%S); --short is 7 digits in a small repo and
# grows as objects are added (9, then 10 here since ~2026-11-21), so any 7..40 hex digits (m7-ciprune2)
NAME_RE='^([0-9a-f]{7,40})-([0-9]{8})-([0-9]{6})$'
for p in "$CACHE"/*; do
  n=${p##*/}
  [[ $n =~ $NAME_RE ]] || continue
  [[ -d $p && ! -L $p ]] || continue
  d=${BASH_REMATCH[2]} t=${BASH_REMATCH[3]}
  stamp=$(date -d "${d:0:4}-${d:4:2}-${d:6:2} ${t:0:2}:${t:2:2}:${t:4:2}" +%s 2>/dev/null) || continue  # not a real date: not ours
  if ((stamp < limit)); then OLD+=("$n"); OLDSET[$n]=1; else recent=$((recent + 1)); fi
done

# --- in-use scan (one pass over /proc) ------------------------------------------------------------------------------
declare -A BUSY=()       # name -> reason
# run_cache PID: the cache ci_local.sh PID puts its tree in by default (resolved); fails when its environment cannot be read
run_cache() {
  local e xdg="" home="" c
  local -a env=()
  mapfile -d '' -t env 2>/dev/null <"/proc/$1/environ" || return 1
  [[ ${#env[@]} -gt 0 ]] || return 1
  for e in "${env[@]}"; do
    case $e in XDG_CACHE_HOME=*) xdg=${e#*=} ;; HOME=*) home=${e#*=} ;; esac
  done
  c=${xdg:-$home/.cache}/mml-ci
  [[ $c == /* ]] || c="/proc/$1/cwd/$c"
  realpath -m -- "$c" 2>/dev/null
}
# A command-line snapshot can outlive the process. A zombie has an empty
# environment; a live process whose /proc files are unreadable stays protected.
run_live() {
  local st
  if read -r st 2>/dev/null <"/proc/$1/stat"; then
    [[ ${st##*) } != [ZX]* ]]
  else
    [[ -d /proc/$1 ]]
  fi
}
# owner_cache PID: run_cache into C, for a decision. A process that is starting or ending has no readable environment for a moment, so it is
# read again after a short wait, REREADS times in all for one prune. 0: C is its cache. 1: the process is gone. 2: it lives and still cannot be
# read: nobody knows what it uses, so the caller KEEPS the trees and says so.
REREADS=500
C=
UNREAD=", its environment cannot be read"
owner_cache() {
  while :; do
    C=$(run_cache "$1") && return 0
    run_live "$1" || return 1
    ((REREADS > 0)) || return 2
    REREADS=$((REREADS - 1))
    sleep 0.02
  done
}
mark() { [[ -n ${OLDSET[$1]:-} && -z ${BUSY[$1]:-} ]] && BUSY[$1]=$2; return 0; }

if [[ ${#OLD[@]} -gt 0 ]]; then
  # cwd, executable and open files: the link targets are resolved paths, so compare against the resolved cache path
  while IFS=$'\t' read -r lnk target; do
    rel=${target#"$CACHE"/}
    l=${lnk#/proc/}
    mark "${rel%%/*}" "pid ${l%%/*} ${l#*/}"
  done < <(find /proc/[0-9]*/cwd /proc/[0-9]*/exe /proc/[0-9]*/fd -maxdepth 1 -lname "$CACHE/*" -printf '%p\t%l\n' 2>/dev/null)

  # command lines (bash builtins only, so no helper process of ours shows up; our own PIDs are skipped)
  declare -a REVS=()     # "pid rev" of live farm tests still waiting (servbot_farmtest.sh)
  declare -a CIPID=() CIDIR=()  # live ci_local.sh runs: pid and its --dir argument (empty: none)
  for c in /proc/[0-9]*/cmdline; do
    pid=${c#/proc/}; pid=${pid%/cmdline}
    [[ $pid == "$$" || $pid == "$BASHPID" ]] && continue
    args=()
    mapfile -d '' -t args 2>/dev/null <"$c" || continue
    [[ ${#args[@]} -gt 0 ]] || continue
    line=" ${args[*]} "
    for n in "${OLD[@]}"; do
      if [[ $line == *"$CACHE/$n/"* || $line == *"$CACHE/$n "* ]]; then
        mark "$n" "pid $pid command line"
      elif [[ $line == *"$n/"* || $line == *"$n "* ]]; then
        # Only a plain absolute argument can prove this basename belongs to
        # another cache. Embedded options, shell strings and relative paths
        # remain ambiguous, so retain the tree conservatively.
        for arg in "${args[@]}"; do
          [[ $arg == *"$n/"* || $arg == *"$n "* || $arg == *"$n" ]] || continue
          if [[ $arg != /* || $arg == *[[:space:]]* || $arg == *'='* ]]; then
            mark "$n" "pid $pid command line"
            continue
          fi
          target=$(realpath -m -- "$arg" 2>/dev/null) || { mark "$n" "pid $pid command line"; continue; }
          [[ $target == "$CACHE/$n" || $target == "$CACHE/$n/"* ]] && mark "$n" "pid $pid command line"
        done
      fi
    done
    for ((i = 0; i < ${#args[@]}; i++)); do
      case ${args[i]} in
        *servbot_farmtest.sh) REVS+=("$pid ${args[i + 1]:-HEAD}"); break ;;
        *ci_local.sh)
          dir=
          for ((j = i + 1; j < ${#args[@]}; j++)); do [[ ${args[j]} == --dir ]] && dir=${args[j + 1]:-}; done
          CIPID+=("$pid"); CIDIR+=("$dir"); break ;;
      esac
    done
  done

  # live ci_local.sh runs: the tree each one pinned (it may be between steps, with no process inside it). A pin counts while
  # its process lives: same pid, boot id and start time (field 22 of /proc/PID/stat), so a stale pin or a reused pid never does
  read -r boot_id 2>/dev/null </proc/sys/kernel/random/boot_id || boot_id=
  declare -A PINNED=()   # pid -> 1: a live run with a valid pin
  declare -a PINS=("$CACHE"/*.logs/ci_local.pin)
  for ((k = 0; k < ${#CIPID[@]}; k++)); do   # a --dir run's pin is beside its tree, which need not be in the cache
    d=${CIDIR[k]}
    [[ -n $d ]] || continue
    [[ $d == /* ]] || d="/proc/${CIPID[k]}/cwd/$d"   # ci_local.sh resolves --dir in its cwd (its repo root)
    d=$(realpath -m -- "$d" 2>/dev/null) || d="?"
    CIDIR[k]=$d
    [[ $d == "?" ]] || PINS+=("$d.logs/ci_local.pin")
  done
  for f in "${PINS[@]}"; do
    [[ -f $f ]] || continue
    read -r ppid pboot pstart psha pdir 2>/dev/null <"$f" || continue
    [[ $ppid =~ ^[0-9]+$ && -n $boot_id && $pboot == "$boot_id" && -n $pdir ]] || continue
    read -r st 2>/dev/null <"/proc/$ppid/stat" || continue
    read -ra fields <<<"${st##*) }"
    [[ ${fields[19]:-} == "$pstart" ]] || continue
    PINNED[$ppid]=1
    [[ ${pdir%/*} == "$CACHE" ]] && mark "${pdir##*/}" "pid $ppid run of ${psha:0:9} (pinned)"
  done
  # a live run with no valid pin: its tree is unknown, so every candidate it could own stays. A --dir run owns only that
  # directory; a default run owns a tree of ${XDG_CACHE_HOME:-$HOME/.cache}/mml-ci as its environment sets it, so a run with
  # another cache owns none of ours (its environment unreadable: every candidate stays)
  for ((k = 0; k < ${#CIPID[@]}; k++)); do
    pid=${CIPID[k]} d=${CIDIR[k]}
    [[ -n ${PINNED[$pid]:-} ]] && continue
    why="pid $pid ci_local.sh run without a valid pin"
    if [[ -n $d && $d != "?" ]]; then
      [[ ${d%/*} == "$CACHE" ]] && mark "${d##*/}" "$why"
      continue
    fi
    if [[ -z $d ]]; then
      owner_cache "$pid"
      case $? in
        0) [[ $C == "$CACHE" ]] || continue ;;
        1) continue ;;
        *) why+=$UNREAD ;;
      esac
    fi
    for n in "${OLD[@]}"; do mark "$n" "$why"; done
  done

  # a farm test still waiting for a slot: keep its commit's candidates in its
  # own cache. An unreadable environment remains conservative, like ci_local.
  for pr in "${REVS[@]}"; do
    pid=${pr%% *} rev=${pr#* } unread=
    owner_cache "$pid"
    case $? in
      0) [[ $C == "$CACHE" ]] || continue ;;
      1) continue ;;
      *) unread=$UNREAD ;;
    esac
    if [[ $rev =~ ^[0-9a-f]{40}$ ]]; then
      sha=$rev
    else
      sha=$(git -C "/proc/$pid/cwd" rev-parse --verify --quiet "${rev}^{commit}" 2>/dev/null) || sha=
    fi
    for n in "${OLD[@]}"; do
      if [[ -z $sha ]]; then mark "$n" "pid $pid run of unresolved rev $rev$unread"
      elif [[ $sha == "${n%%-*}"* ]]; then mark "$n" "pid $pid run of $rev$unread"; fi
    done
  done
fi

# --- removal ---------------------------------------------------------------------------------------------------------
listing="$(git -C "$MAIN" worktree list --porcelain 2>/dev/null)" || listing=
removed=0 kept=0 failed=0
for n in "${OLD[@]}"; do
  dir="$CACHE/$n"
  if [[ -n ${BUSY[$n]:-} ]]; then
    [[ $DRY -eq 1 ]] && echo "ci_prune: would keep $dir (in use: ${BUSY[$n]})"
    [[ $DRY -eq 0 ]] && echo "ci_prune: kept $dir (in use: ${BUSY[$n]})" >&2
    kept=$((kept + 1))
    continue
  fi
  if ! grep -Fxq -- "worktree $dir" <<<"$listing"; then
    echo "ci_prune: warning: not a worktree of $MAIN, left alone: $dir" >&2
    kept=$((kept + 1))
    continue
  fi
  if [[ $DRY -eq 1 ]]; then echo "ci_prune: would remove $dir"; removed=$((removed + 1)); continue; fi
  chd="$dir/disks/us/MEGAMAN_LEGENDS.chd"
  if [[ -L $chd ]]; then
    rm -f -- "$chd" || { echo "ci_prune: cannot unlink the disc symlink, tree kept: $dir" >&2; failed=$((failed + 1)); continue; }
  fi
  if git -C "$MAIN" worktree remove --force -- "$dir" 2>/dev/null; then
    removed=$((removed + 1))
  else
    echo "ci_prune: git worktree remove failed: $dir" >&2
    failed=$((failed + 1))
  fi
done
if [[ $DRY -eq 0 ]]; then
  git -C "$MAIN" worktree prune || { echo "ci_prune: git worktree prune failed" >&2; failed=$((failed + 1)); }
  fail_note=
  ((failed)) && fail_note=", $failed failed"
  echo "ci_prune: removed $removed, kept $kept in use, $recent recent$fail_note"
else
  echo "ci_prune: dry run: would remove $removed, kept $kept in use, $recent recent"
fi
((failed == 0))
