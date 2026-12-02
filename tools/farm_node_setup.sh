#!/bin/bash
# One-time setup of the farm node chris-box (chris-compiler) for tools/pc/functest_farm.py: give it a data share (`data_root` in its own
# ~/.config/farm-node/node.json, so `<data_root>/chris` is /farm/data/chris in a job there) and restart its agent. Idempotent; run from this machine:
#   tools/farm_node_setup.sh [USER@HOST]      (default $FARM_NODE_HOST or chris@192.168.0.108)
# It changes the node's config and restarts `farm-node` there (jobs running on the node then end as `lost`), so it first looks at the FARM's podman store
# (`--root ~/.local/share/farm-node/storage`, plus the storage_opts of node.json, as farm-node-install.sh does: farm jobs do not run in the user's own store, so
# a plain `podman ps` would not see them) and refuses while a container runs there, or when the store cannot be asked.
# A re-run of the bundle's farm-node-install.sh rebuilds node.json from the bundle's node.json.in and DROPS data_root: run this script again after it.
# (farm-node-update only patches the image entry: data_root stays.) Nothing game-derived is copied: functest_farm.py uploads the binary itself.
set -eu
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)
"$root/.venv/bin/python" "$root/tools/farm_gate.py" || exit 2
host=${1:-${FARM_NODE_HOST:-chris@192.168.0.108}}
ssh -o BatchMode=yes "$host" 'set -e
python3 - <<PY
import json, os, subprocess, sys
p = os.path.expanduser("~/.config/farm-node/node.json")
c = json.load(open(p))
root = os.path.expanduser("~/farm-data")
os.makedirs(root + "/chris/mml/functest", exist_ok=True)
if c.get("data_root") == root:
    print("farm_node_setup: data_root is already", root)
    sys.exit(0)
store = os.path.expanduser("~/.local/share/farm-node/storage")
runroot = os.path.join(os.environ.get("XDG_RUNTIME_DIR") or "/run/user/%d" % os.getuid(), "farm-node")
cmd = ["podman", "--root", store, "--runroot", runroot]
for o in c.get("storage_opts", []):
    cmd += ["--storage-opt", o]
r = subprocess.run(cmd + ["ps", "-q"], capture_output=True, text=True)
if r.returncode != 0:
    sys.exit("farm_node_setup: refusing: cannot ask the farm store for its containers (exit %d): %s" % (r.returncode, r.stderr.strip()[:200]))
busy = r.stdout.split()
if busy:
    sys.exit("farm_node_setup: refusing: %d farm container(s) running on the node (a restart loses their jobs); try again when it is idle" % len(busy))
c["data_root"] = root
tmp = p + ".new"
json.dump(c, open(tmp, "w"), indent=1)
os.replace(p, p + ".bak")
os.replace(tmp, p)
print("farm_node_setup: data_root set to", root, "(old config kept as node.json.bak)")
subprocess.run(["systemctl", "--user", "restart", "farm-node"], check=True)
PY
systemctl --user is-active farm-node'
echo "farm_node_setup: done; check with: ssh chris@chris farm nodes   (chris-box, DATA ro)"
