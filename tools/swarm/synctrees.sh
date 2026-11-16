#!/bin/bash
# synctrees.sh   move every clean worker tree ~/MML1-sww/wNN to the swarm tip (between workflow runs: `start` syncs only the item's own
# file, so the other files of an overlay, which xdeclcheck and the compile read, would stay at the tree's old commit). A tree with
# uncommitted changes is left alone and named. The maspsx patch is a submodule change and survives the checkout.
set -u
for t in "$HOME"/MML1-sww/w*; do
  if [ -n "$(git -C "$t" status --short --untracked-files=no -- src include)" ]; then echo "dirty, kept: $t"; continue; fi
  git -C "$t" checkout -q --detach swarm && "$HOME/MML1/.venv/bin/python" "$HOME/MML1/.team/swarm/treemtime.py" "$t" >/dev/null && echo "$t $(git -C "$t" rev-parse --short HEAD)"
done
