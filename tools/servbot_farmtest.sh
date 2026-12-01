#!/usr/bin/env bash
# The launch command of Servbot's `farmtest` job type (config/servbot.yaml): a lane's final tests of one commit, run while the lane parks
# its task and takes the next one (user 2026-10-24). tools/ci_local.sh builds the commit in a clean tree of its own (so the lane's worktree
# may move on) and runs the steps; the function tests go to the compute farm. At most SLOTS (default 2) such runs build on this machine at
# once: a run waits for a free slot (flock on ~/.cache/mml-ci/farmtest-slot-N.lock), so six lanes parking together do not overload it.
# A run holds its slot only for its local steps: ci_local.sh releases it when only farm steps remain (FARMTEST_SLOT_FD, 2026-11-05).
# Waiters take the slots first come, first served: each holds a ticket (farmtest-queue/<start ns>-<pid>) and only the oldest live
# ticket tries the slots (a bare flock poll let a run wait 7 h while newer ones went first, 2026-11-03); dead waiters' tickets are pruned.
# A ticket holds its owner's boot id and process start time (published by an atomic rename), so a reused PID never keeps a dead ticket.
# The PC programs are built on the farm too: when STEPS name a -farm step, pc-farm-build is added (ci_local.sh runs it first after
# pc-check; tools/pc/pc_farm_build.py --local-in-window), so local builds of build/pc and build/pc-san need a farm-first fallback reason (at any hour, user 2026-12-01).
# FARMTEST_PC_BUILD=local leaves it out (the old local `make pc` / `make pc-san` inside the test steps).
# Before it queues, a run prunes ci_local.sh test trees over 2 days old from the cache (tools/ci_prune.sh, under ci-prune.lock).
# Usage: tools/servbot_farmtest.sh REV [STEPS]   (STEPS default pc-check,pc-test-farm,pc-san-test-farm; exit status = ci_local.sh's)
set -u
[[ $# -ge 1 && $# -le 2 ]] || { echo "usage: $0 REV [STEPS]" >&2; exit 2; }
rev=$1 steps=${2:-pc-check,pc-test-farm,pc-san-test-farm}
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
case ",$steps," in
  *,pc-farm-build,*) ;;
  *-farm,*) [[ ${FARMTEST_PC_BUILD:-farm} == local ]] || steps="$steps,pc-farm-build" ;;
esac
slots=${FARMTEST_SLOTS:-2}
lockdir="${XDG_CACHE_HOME:-$HOME/.cache}/mml-ci"
mkdir -p "$lockdir"
echo "farmtest: steps $steps"
# old test trees out of the cache first (tools/ci_prune.sh, task m7-ciprune1): best effort (its exit status never fails the run), its
# output in this run's log, and at most one prune at a time (non-blocking flock: a run that finds the lock taken skips its prune)
(cd "$root" && flock -n -E 75 "$lockdir/ci-prune.lock" tools/ci_prune.sh) 2>&1
case $? in
  0) ;;
  75) echo "farmtest: prune skipped (another run is pruning)" ;;
  *) echo "farmtest: prune failed (ignored)" ;;
esac
echo "farmtest: $rev waiting for one of $slots build slots"
queue="$lockdir/farmtest-queue"
mkdir -p "$queue"
boot_id=$(cat /proc/sys/kernel/random/boot_id 2>/dev/null)
owner_id() {  # "boot id + start time" of PID $1; fails when the process is gone
  local s
  s=$(cat "/proc/$1/stat" 2>/dev/null) || return 1
  s=${s##*) }  # drop "pid (comm) "; field 22 (starttime) is then word 20
  set -- $s
  [[ -n ${20:-} ]] && echo "$boot_id ${20}"
}
name="$(date +%s%N)-$$"
ticket="$queue/$name"
tmp="$queue/.$name"  # dotfile: the scan's glob skips it until the rename
trap 'rm -f "$ticket" "$tmp"' EXIT
owner_id $$ > "$tmp" && mv -f "$tmp" "$ticket" || { echo "farmtest: cannot write ticket" >&2; exit 2; }
trap 'exit 143' TERM
trap 'exit 130' INT
while :; do
  head=
  for t in "$queue"/*; do
    [[ -e $t ]] || continue
    pid=${t##*-}
    id=$(owner_id "$pid") && [[ $(cat "$t" 2>/dev/null) == "$id" ]] && { head=${head:-$t}; continue; }
    rm -f "$t"
  done
  if [[ $head == "$ticket" ]]; then
    for ((i = 1; i <= slots; i++)); do
      exec {fd}>"$lockdir/farmtest-slot-$i.lock"
      if flock -n "$fd"; then
        echo "farmtest: slot $i"
        rm -f "$ticket"
        trap - EXIT TERM INT
        # exec: the job's pid is ci_local.sh itself, so a SIGTERM reaches its handler (which stops its step's process group); the lock fd
        # stays open until ci_local.sh closes FARMTEST_SLOT_FD, once only farm steps remain (the slot guards local CPU, not farm waits)
        cd "$root" || exit 2
        exec env FARMTEST_SLOT_FD="$fd" JOBS="${JOBS:-6}" nice tools/ci_local.sh --rev "$rev" --steps "$steps"
      fi
      exec {fd}>&-
    done
  fi
  sleep 15
done
