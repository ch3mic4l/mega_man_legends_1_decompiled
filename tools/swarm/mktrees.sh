#!/bin/bash
# mktrees.sh N   one worker tree per workflow lane (wave 21): ~/MML1-sww/wNN, a detached git worktree at the swarm tip with its own src/,
# include/, tools/ (submodules checked out), and the big read-only dirs (asm, expected, extract, bin, disks, .venv, build) linked to the
# shared worker tree ~/MML1-swarmw. A worker uses it with SWARM_W=~/MML1-sww/wNN (swarm.sh, fam.sh, privelf.sh, payloadcheck.sh read it);
# `start` syncs the item's file from the swarm branch, so a tree never needs a reset between items. Existing trees are kept.
set -eu
N=${1:?N}; R=$HOME/MML1-sww; B=$HOME/MML1-swarmw; mkdir -p "$R"
for i in $(seq -w 1 "$N"); do
  t=$R/w$i
  [ -d "$t" ] && { echo "keep $t"; continue; }
  git -C "$HOME/MML1-swarm" worktree add -q --detach "$t" swarm
  for d in asm expected extract bin disks .venv build objdiff.json build.ninja .ninja_log .ninja_deps; do ln -s "$B/$d" "$t/$d"; done
  git -C "$t" submodule update --init -q
  (cd "$t" && tools/maspsx-patch.sh apply >/dev/null)   # the local maspsx patches: without them -G32 code compiles wrong
  "$HOME/MML1/.venv/bin/python" "$HOME/MML1/.team/swarm/treemtime.py" "$t"   # the linked build state must not look stale
  echo "made $t at $(git -C "$t" rev-parse --short HEAD)"
done
