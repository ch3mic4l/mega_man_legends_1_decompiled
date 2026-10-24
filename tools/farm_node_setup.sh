#!/bin/bash
# One-time setup of the farm node chris-box (chris-compiler) for tools/pc/functest_farm.py: give it a data share (`data_root` in its own
# ~/.config/farm-node/node.json, so `<data_root>/chris` is /farm/data/chris in a job there) and restart its agent. Idempotent; run from this machine:
#   tools/farm_node_setup.sh [USER@HOST]      (default $FARM_NODE_HOST or chris@192.168.0.108)
# It changes the node's config and restarts `farm-node` there (jobs running on the node then end as `lost`: it refuses while the node has an active job).
# Nothing game-derived is copied: functest_farm.py uploads the content-addressed binary itself, when the node lacks it.
set -eu
host=${1:-${FARM_NODE_HOST:-chris@192.168.0.108}}
ssh -o BatchMode=yes "$host" 'python3 - <<PY
import json, os, subprocess, sys
p = os.path.expanduser("~/.config/farm-node/node.json")
c = json.load(open(p))
root = os.path.expanduser("~/farm-data")
os.makedirs(root + "/chris/mml/functest", exist_ok=True)
if c.get("data_root") == root:
    print("farm_node_setup: data_root is already", root)
    sys.exit(0)
busy = subprocess.run(["bash", "-c", "podman ps -q 2>/dev/null | wc -l"], capture_output=True, text=True).stdout.strip()
if busy not in ("", "0"):
    sys.exit("farm_node_setup: refusing: %s container(s) running on the node (a restart loses their jobs); try again when it is idle" % busy)
c["data_root"] = root
tmp = p + ".new"
json.dump(c, open(tmp, "w"), indent=1)
os.replace(p, p + ".bak")
os.replace(tmp, p)
print("farm_node_setup: data_root set to", root, "(old config kept as node.json.bak)")
subprocess.run(["systemctl", "--user", "restart", "farm-node"], check=True)
PY
sleep 5; systemctl --user is-active farm-node'
echo "farm_node_setup: done; check with: ssh chris@chris farm nodes   (chris-box, DATA ro)"
