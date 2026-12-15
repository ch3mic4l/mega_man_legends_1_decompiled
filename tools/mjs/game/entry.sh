#!/usr/bin/env bash
# F79 portable image entry. All large outputs live in scheduler scratch.
set -euo pipefail
# Rootless Podman maps container root to the host user. Run the build as a
# distinct unprivileged container uid so read-only checks are effective there.
if (( EUID == 0 )); then
    case "${MJS_SCRATCH:-}" in /tmp/mjs-scratch.*) ;; *) echo 'entry: missing scheduler scratch' >&2; exit 2;; esac
    # Only the private job copy is made traversable for the build uid.
    chmod 711 .
    # Private builds cannot write to the caller's shared run directory.
    # Give the build uid only the output directory MJS copies back.
    if [[ ${3:-} == tools/pc/functest_mjs.py && ${4:-} == --build ]]; then
        mkdir -p functest-build
        chown 1000:1000 functest-build
    fi
    cp -R game "$MJS_SCRATCH/"
    export GAME_WORK="$PWD"
    chown -R 1000:1000 "$MJS_SCRATCH"
    exec setpriv --reuid=1000 --regid=1000 --clear-groups -- "$MJS_SCRATCH/game/entry.sh" "$@"
fi
[[ $# -ge 2 && $1 =~ ^[0-9a-f]{40}$ ]] || { echo 'entry: SHA CMD required' >&2; exit 2; }
rev=$1; shift
case "${MJS_CPUS:-}" in ''|*[!0-9]*) echo 'entry: invalid MJS_CPUS' >&2; exit 2;; esac
cpus=$((10#$MJS_CPUS)); ((cpus >= 1)) || exit 2
((cpus <= 16)) || cpus=16
# MJS T5 owns this container-local scratch and removes it with the container.
# --keep deliberately retains it for debugging; do not chmod read-only inputs.
scratch=${TMPDIR:?entry requires MJS T5 container-local TMPDIR}
case "$scratch" in /mjs|/mjs/*) echo 'entry: TMPDIR must be container-local' >&2; exit 2;; esac
# The clone goes to $scratch/repo; temporary files to a sibling, so the checkout never lies under the temp
# directory (tools that accept "under build/ or the temp dir" would otherwise accept the source tree).
inputs=${GAME_WORK:-$PWD}
cd "$inputs"
if [[ ${2:-} == tools/pc/functest_mjs.py && ${3:-} == --build && ! -d functest-build ]]; then
    mkdir functest-build
fi
PYTHONDONTWRITEBYTECODE=1 /opt/venv/bin/python - <<'PY'
import os
from pathlib import Path
from game_data import verify
for kind in ("DISC", "EXTRACT", "TOOLS_BIN", "EXPECTED"):
    if kind == "TOOLS_BIN" and "MML_TOOLS_BIN" not in os.environ:
        continue
    name = os.environ["MML_" + kind]
    if not name.startswith(kind.lower().replace("_", "-") + "-"):
        raise ValueError("wrong game input kind")
    verify(Path(name), name)
    print("game-entry: verified", name)
PY
trap 'rc=$?; rm -rf -- "$scratch/repo" "$scratch/extract" "$scratch/t" "$scratch/cache"; exit "$rc"' EXIT
mkdir -p "$scratch/t"
export TMPDIR="$scratch/t" XDG_CACHE_HOME="$scratch/cache" MML_TMPDIR="$scratch/t"
# A generic, non-personal identity for tests that merge or commit in scratch repos (m7-mjsenv1).
git config --global user.name 'MML MJS job'
git config --global user.email 'mjs@localhost'
git config --global --add safe.directory /mjs/repos/mml.git
git clone --no-checkout file:///mjs/repos/mml.git "$scratch/repo"
cd "$scratch/repo"
git fetch origin "$rev"
git checkout --detach "$rev"
submodules() {
    local dir=$1 prefix=$2 key path full
    [[ -f "$dir/.gitmodules" ]] || return 0
    while read -r key path; do
        full="$prefix$path"
        git config --global --add safe.directory "/mjs/repos/mml-submodules/$full.git"
        git -C "$dir" config "${key%.path}.url" "file:///mjs/repos/mml-submodules/$full.git"
        git -C "$dir" -c protocol.file.allow=always submodule update --init --checkout -- "$path"
        submodules "$dir/$path" "$full/"
    done < <(git -C "$dir" config -f .gitmodules --get-regexp '^submodule\..*\.path$')
}
submodules "$PWD" ''
ln -s /opt/venv .venv
# Each link points to an immutable input; all outputs stay in this checkout.
if [[ -n ${MML_TOOLS_BIN:-} ]]; then
    ln -s "$inputs/$MML_TOOLS_BIN" bin
else
    ln -s /mjs/data/mml/bin bin
fi
# Keep shared expected available for audits. Generate revision-specific objects locally.
export MML_EXPECTED_MASTER="$inputs/$MML_EXPECTED"
ln -s "$inputs/$MML_DISC" disks
# Configure refreshes caches. Keep the verified MJS copy unchanged.
cp -R "$inputs/$MML_EXTRACT" "$scratch/extract"
chmod -R u+w "$scratch/extract"
ln -s "$scratch/extract" extract
bash tools/maspsx-patch.sh apply
export MAKEFLAGS="JOBS=$cpus PC_JOBS=$cpus"
export OMP_NUM_THREADS="$cpus" PYTHON_CPU_COUNT="$cpus"
export MML_SPLAT_JOBS="$cpus" MML_ARC_JOBS="$cpus"
echo "mjs-entry: rev=$rev cpus=$cpus uid=$EUID scratch=$scratch"
start=$SECONDS
rc=0
nice -n 19 "$@" || rc=$?
echo "mjs-entry: exit=$rc wall=$((SECONDS-start))s rev=$rev"
exit "$rc"
