#!/usr/bin/env bash
# The launch command of Servbot's `farmtest` job type (config/servbot.yaml): a lane's final tests of one commit, run while the lane parks
# its task and takes the next one (user 2026-10-24). tools/ci_local.sh builds the commit in a clean tree of its own (so the lane's worktree
# may move on) and runs the steps; the function tests go to the compute farm. At most SLOTS (default 2) such runs build on this machine at
# once: a run waits for a free slot (flock on ~/.cache/mml-ci/farmtest-slot-N.lock), so six lanes parking together do not overload it.
# Waiters take the slots first come, first served: each holds a ticket (farmtest-queue/<start ns>-<pid>) and only the oldest live
# ticket tries the slots (a bare flock poll let a run wait 7 h while newer ones went first, 2026-11-03); dead waiters' tickets are pruned.
# The PC programs are built on the farm too: when STEPS name a -farm step, pc-farm-build is added (ci_local.sh runs it first after
# pc-check; tools/pc/pc_farm_build.py --local-in-window), so this machine never builds build/pc or build/pc-san outside the local window.
# FARMTEST_PC_BUILD=local leaves it out (the old local `make pc` / `make pc-san` inside the test steps).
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
echo "farmtest: $rev waiting for one of $slots build slots"
queue="$lockdir/farmtest-queue"
mkdir -p "$queue"
ticket="$queue/$(date +%s%N)-$$"
: > "$ticket"
trap 'rm -f "$ticket"' EXIT
trap 'exit 143' TERM
trap 'exit 130' INT
while :; do
  head=
  for t in "$queue"/*; do
    [[ -e $t ]] || continue
    pid=${t##*-}
    if kill -0 "$pid" 2>/dev/null; then head=${head:-$t}; else rm -f "$t"; fi
  done
  if [[ $head == "$ticket" ]]; then
    for ((i = 1; i <= slots; i++)); do
      exec {fd}>"$lockdir/farmtest-slot-$i.lock"
      if flock -n "$fd"; then
        echo "farmtest: slot $i"
        rm -f "$ticket"
        trap - EXIT TERM INT
        # exec: the job's pid is ci_local.sh itself, so a SIGTERM reaches its handler (which stops its step's process group); the lock fd stays open
        cd "$root" || exit 2
        exec env JOBS="${JOBS:-6}" nice tools/ci_local.sh --rev "$rev" --steps "$steps"
      fi
      exec {fd}>&-
    done
  fi
  sleep 15
done
