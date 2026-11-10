#!/usr/bin/env bash
# Prunes old test trees from tools/ci_local.sh's cache (task m7-ciprune1). Every farm test (tools/servbot_farmtest.sh ->
# ci_local.sh --keep) leaves a ~2 GB worktree in ${XDG_CACHE_HOME:-~/.cache}/mml-ci/<sha9>-<YYYYMMDD>-<HHMMSS> plus its data under
# the main repo's .git/worktrees (88 of them had grown to 175 GB + 22 GB, user 2026-11-09). servbot_farmtest.sh runs this once per
# run, best effort. Only directories whose whole name matches that pattern are candidates: the <name>.logs directories beside
# them (reviewers read them), farmtest-queue, the lock and ticket files and every other name are never touched.
# Usage: tools/ci_prune.sh [--days N] [--dry-run] [--help]   (run from inside the repo; exit 0, 1 a removal or the prune failed, 2 usage)
set -u

usage() {
  cat <<'EOF'
Usage: tools/ci_prune.sh [--days N] [--dry-run] [--help]

Removes ci_local.sh test trees older than N days (default 2) from ${XDG_CACHE_HOME:-~/.cache}/mml-ci.
A candidate is a directory (not a symlink) whose whole name matches <9 hex>-<YYYYMMDD>-<HHMMSS> and whose
date stamp is more than N days before now. It is kept when it is in use:
  - a process has its cwd, executable or an open file inside it (/proc/*/cwd, exe, fd);
  - a process's command line names it (/proc/*/cmdline; this script's own PIDs are skipped, so the check never
    matches itself);
  - a live farm test or ci_local.sh run tests its commit (a servbot_farmtest.sh REV process, whether it holds a
    ticket in farmtest-queue or a farmtest slot, or a ci_local.sh --rev REV process: REV resolved in that
    process's cwd; an unresolvable REV keeps every candidate).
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
for p in "$CACHE"/*; do
  n=${p##*/}
  [[ $n =~ ^[0-9a-f]{9}-([0-9]{8})-([0-9]{6})$ ]] || continue
  [[ -d $p && ! -L $p ]] || continue
  d=${BASH_REMATCH[1]} t=${BASH_REMATCH[2]}
  stamp=$(date -d "${d:0:4}-${d:4:2}-${d:6:2} ${t:0:2}:${t:2:2}:${t:4:2}" +%s 2>/dev/null) || continue  # not a real date: not ours
  if ((stamp < limit)); then OLD+=("$n"); OLDSET[$n]=1; else recent=$((recent + 1)); fi
done

# --- in-use scan (one pass over /proc) ------------------------------------------------------------------------------
declare -A BUSY=()       # name -> reason
mark() { [[ -n ${OLDSET[$1]:-} && -z ${BUSY[$1]:-} ]] && BUSY[$1]=$2; return 0; }

if [[ ${#OLD[@]} -gt 0 ]]; then
  # cwd, executable and open files: the link targets are resolved paths, so compare against the resolved cache path
  while IFS=$'\t' read -r lnk target; do
    rel=${target#"$CACHE"/}
    l=${lnk#/proc/}
    mark "${rel%%/*}" "pid ${l%%/*} ${l#*/}"
  done < <(find /proc/[0-9]*/cwd /proc/[0-9]*/exe /proc/[0-9]*/fd -maxdepth 1 -lname "$CACHE/*" -printf '%p\t%l\n' 2>/dev/null)

  # command lines (bash builtins only, so no helper process of ours shows up; our own PIDs are skipped)
  declare -a REVS=()     # "pid rev" of live farm test / ci_local.sh runs
  for c in /proc/[0-9]*/cmdline; do
    pid=${c#/proc/}; pid=${pid%/cmdline}
    [[ $pid == "$$" || $pid == "$BASHPID" ]] && continue
    args=()
    mapfile -d '' -t args < "$c" 2>/dev/null || continue
    [[ ${#args[@]} -gt 0 ]] || continue
    line=" ${args[*]} "
    for n in "${OLD[@]}"; do
      [[ $line == *"$n/"* || $line == *"$n "* ]] && mark "$n" "pid $pid command line"
    done
    for ((i = 0; i < ${#args[@]}; i++)); do
      case ${args[i]} in
        *servbot_farmtest.sh) REVS+=("$pid ${args[i + 1]:-HEAD}"); break ;;
        *ci_local.sh)
          rev=HEAD
          for ((j = i + 1; j < ${#args[@]}; j++)); do [[ ${args[j]} == --rev ]] && rev=${args[j + 1]:-HEAD}; done
          REVS+=("$pid $rev"); break ;;
      esac
    done
  done

  # a live run's commit: keep every candidate of that commit (its tree may be between steps, with no process inside it)
  for pr in "${REVS[@]}"; do
    pid=${pr%% *} rev=${pr#* }
    if [[ $rev =~ ^[0-9a-f]{40}$ ]]; then
      sha=$rev
    else
      sha=$(git -C "/proc/$pid/cwd" rev-parse --verify --quiet "${rev}^{commit}" 2>/dev/null) || sha=
    fi
    for n in "${OLD[@]}"; do
      if [[ -z $sha ]]; then mark "$n" "pid $pid run of unresolved rev $rev"
      elif [[ $sha == "${n:0:9}"* ]]; then mark "$n" "pid $pid run of $rev"; fi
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
