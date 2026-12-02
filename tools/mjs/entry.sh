#!/usr/bin/env bash
# Baked into the hash-tagged image. MJS's wrapper calls this explicitly.
set -euo pipefail
# Rootless Podman maps container root to the host user. Run the build as a
# distinct unprivileged container uid so read-only checks are effective there.
if (( EUID == 0 )); then
    case "${MJS_SCRATCH:-}" in /tmp/mjs-scratch.*) ;; *) echo 'entry: missing scheduler scratch' >&2; exit 2;; esac
    chown -R 1000:1000 "$MJS_SCRATCH"
    exec setpriv --reuid=1000 --regid=1000 --clear-groups -- "$0" "$@"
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
for item in bin disks; do ln -s "/mjs/data/mml/$item" "$item"; done
bash tools/maspsx-patch.sh apply
export MAKEFLAGS="JOBS=$cpus PC_JOBS=$cpus"
export OMP_NUM_THREADS="$cpus" PYTHON_CPU_COUNT="$cpus"
export MML_SPLAT_JOBS="$cpus" MML_ARC_JOBS="$cpus"
# configure refreshes extract caches against checkout mtimes; keep them local.
# expected is also a generated output, populated locally only if CMD needs it.
nice -n 19 make extract
echo "mjs-entry: rev=$rev cpus=$cpus uid=$EUID scratch=$scratch"
start=$SECONDS
rc=0
nice -n 19 "$@" || rc=$?
echo "mjs-entry: exit=$rc wall=$((SECONDS-start))s rev=$rev"
exit "$rc"
