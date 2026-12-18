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
# m7-farmtail1: phase stamps on stderr (epoch seconds and seconds since this uid's entry began), so a farm log shows
# where a job's time goes: inputs, clone, submodules, set-up, command, cleanup.
entry_t0=$(date +%s)
phase() { local now; now=$(date +%s); echo "mjs-entry-phase: $1 t=$now +$((now - entry_t0))s" >&2; }
phase start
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
# m7-dualpath1: each input from its first verified candidate, home share (or its farm mirror) first, then the copy MJS
# staged from its farm cache (game_data.resolve). None verified = `MJS GAP: no verified <item> at <paths>`, exit 2.
names=("$MML_DISC" "$MML_EXTRACT" "$MML_EXPECTED")
# The tools: MML_TOOLS_BIN when the submitter staged that copy, else MML_TOOLS_BIN_SUM (the published name, not staged).
names+=("${MML_TOOLS_BIN:-${MML_TOOLS_BIN_SUM:-}}")
kinds=(disc extract expected tools-bin)
for i in 0 1 2 3; do
    [[ ${names[$i]} == "${kinds[$i]}"-* ]] || { echo "MJS GAP: no verified ${kinds[$i]}: wrong or missing input name" >&2; exit 2; }
done
found=$(PYTHONDONTWRITEBYTECODE=1 /opt/venv/bin/python "$inputs/game_data.py" --resolve "${names[@]}" --work "$inputs") || exit 2
mapfile -t found <<<"$found"
disc_dir=${found[0]} extract_dir=${found[1]} expected_dir=${found[2]} bin_dir=${found[3]}
phase inputs
trap 'rc=$?; phase cleanup; rm -rf -- "$scratch/repo" "$scratch/extract" "$scratch/t" "$scratch/cache"; phase cleaned; exit "$rc"' EXIT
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
phase clone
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
phase submodules
ln -s /opt/venv .venv
# Each link points to an immutable input; all outputs stay in this checkout.
ln -s "$bin_dir" bin
# Keep shared expected available for audits. Generate revision-specific objects locally.
export MML_EXPECTED_MASTER="$expected_dir"
# The worker needs the job's copy-back root and the exact links we verified.
# Any one of the masters can be outside the job folder.
export GAME_WORK="$inputs" MML_GAME_DISKS="$disc_dir" MML_GAME_BIN="$bin_dir"
ln -s "$disc_dir" disks
# Configure refreshes caches. Keep the verified MJS copy unchanged.
cp -R "$extract_dir" "$scratch/extract"
chmod -R u+w "$scratch/extract"
ln -s "$scratch/extract" extract
bash tools/maspsx-patch.sh apply
export MAKEFLAGS="JOBS=$cpus PC_JOBS=$cpus"
export OMP_NUM_THREADS="$cpus" PYTHON_CPU_COUNT="$cpus"
export MML_SPLAT_JOBS="$cpus" MML_ARC_JOBS="$cpus"
phase setup
echo "mjs-entry: rev=$rev cpus=$cpus uid=$EUID scratch=$scratch"
start=$SECONDS
rc=0
nice -n 19 "$@" || rc=$?
echo "mjs-entry: exit=$rc wall=$((SECONDS-start))s rev=$rev"
phase command
exit "$rc"
