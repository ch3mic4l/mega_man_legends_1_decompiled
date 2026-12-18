#!/bin/sh
# Runs from MJS's own work folder on either a house host or a portable worker.
set -eu
export PATH=/usr/bin:/bin
[ "$#" = 3 ] || { echo 'portable-entry: BUNDLE MANIFEST-SHA KIND required' >&2; exit 2; }
bundle=$1
digest=$2
[ "$3" = pc-gte-unit ] || { echo 'portable-entry: unproved kind' >&2; exit 2; }
case "$bundle" in ''|*[!a-zA-Z0-9_.-]*) echo 'portable-entry: invalid bundle name' >&2; exit 2;; esac
case "$digest" in ''|*[!0-9a-f]*) exit 2;; esac
[ "${#digest}" = 64 ] || exit 2
for tool in sha256sum tar cc mkdir mktemp rm; do
    command -v "$tool" >/dev/null || { echo "MJS GAP: pc-gte-unit needs standard $tool" >&2; exit 2; }
done
job=$(pwd -P)
bundle="$job/$bundle"
# m7-scratchwork1: the work tree (source, home, tmp) goes to MJS's local scratch folder, which MJS never copies back; it must be an
# absolute, existing directory outside the job folder, else (older MJS, a local run) the job folder as before, with one note.
# An earlier attempt's job-folder work trees go first (they would be copied back); the input bundle is never touched.
rm -rf "$job"/portable-run.*
parent=
if [ -n "${MJS_SCRATCH:-}" ]; then
    case "$MJS_SCRATCH" in
        /*) if [ -d "$MJS_SCRATCH" ]; then
                scratch=$(cd "$MJS_SCRATCH" && pwd -P)
                case "$scratch/" in "$job"/*) ;; *) parent=$scratch ;; esac
            fi ;;
    esac
    [ -n "$parent" ] || echo 'portable-entry: MJS_SCRATCH is not an absolute directory outside the job folder:' \
        'work tree in the job folder' >&2
else
    echo 'portable-entry: no MJS_SCRATCH (older MJS or a local run): work tree in the job folder' >&2
fi
[ -n "$parent" ] || parent=$job
(cd "$bundle"; printf '%s  SHA256SUMS\n' "$digest" | sha256sum -c -; sha256sum -c SHA256SUMS)
# m7-farmtail1fix1: on a farm node the scratch is NFS; the game entry's `--workbase` rule (tools/mjs/game/entry.sh, in the verified
# source.tar) then names a local folder (default /var/tmp; MML_ENTRY_LOCAL_DIRS) and the work tree goes to a private folder there,
# removed on exit. The job folder (no usable scratch) is checked the same way: on a farm node it is NFS too (pytest shard
# 261215-012754-06ab38 ran there without MJS_SCRATCH). Local folder, no bash or no rule in the bundle: as before.
local_work=
if command -v bash >/dev/null; then
    base=$(tar -xOf "$bundle/source.tar" tools/mjs/game/entry.sh 2>/dev/null \
        | MML_ENTRY_LOCAL_MIN_KB=${MML_ENTRY_LOCAL_MIN_KB:-2097152} bash -s -- --workbase "$parent" ${MML_ENTRY_LOCAL_DIRS:-/var/tmp}) \
        || base=
    case "$base" in
        /*) if [ "$base" != "$parent" ] && [ -d "$base" ]; then
                local_work=$(mktemp -d "$base/portable-run.XXXXXX")
                trap 'rm -rf "$local_work"' 0
                trap 'exit 129' HUP
                trap 'exit 130' INT
                trap 'exit 143' TERM
                echo "portable-entry: $parent is a network filesystem: work tree in local $local_work" >&2
            fi ;;
    esac
fi
if [ -n "$local_work" ]; then work=$local_work; else work=$(mktemp -d "$parent/portable-run.XXXXXX"); fi
mkdir "$work/tmp" "$work/home" "$work/source"
export TMPDIR="$work/tmp" HOME="$work/home" XDG_CACHE_HOME="$work/home/cache"
export MML_TMPDIR="$TMPDIR"
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH LIBRARY_PATH COMPILER_PATH GCC_EXEC_PREFIX LD_PRELOAD LD_LIBRARY_PATH
tar -xf "$bundle/source.tar" -C "$work/source"
echo 'portable-entry: source-only pc-gte-unit; standard tools:'
cc --version | head -1
cd "$work/source"
[ -n "$local_work" ] || exec sh tools/mjs/portable_gte.sh
sh tools/mjs/portable_gte.sh
