#!/usr/bin/env bash
# Publish inputs once; existing copies are verified, never silently replaced.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd -P)"
DEST=/mjs/data/mml
CHECK=0
WITH_CACHES=0
for arg in "$@"; do
    case "$arg" in
        --check) CHECK=1;;
        --with-caches) WITH_CACHES=1;;
        *) echo 'usage: sync_data.sh [--check] [--with-caches]' >&2; exit 2;;
    esac
done
items=(disks/us/MEGAMAN_LEGENDS.chd disks/us/MML.bin disks/us/MML.cue bin/gcc-2.6.3-psx bin/gcc-2.7.2-cdk bin/gcc-2.7.2-psx bin/gcc-2.8.1-psx bin/dumpsxiso bin/mkpsxiso bin/sdl3-src bin/.sdl3-src.sha256)
# Jobs generate these caches in container-local scratch; publish only for measurements.
[[ $WITH_CACHES = 0 ]] || items+=(extract expected)
# Never include unrelated bin downloads, external symlinks, BIOS or signature data.
[[ $CHECK = 1 ]] || mkdir -p "$DEST"
for item in "${items[@]}"; do
    src="$ROOT/$item"; dst="$DEST/$item"
    [[ -e "$src" ]] || { echo "sync_data: missing source $item" >&2; exit 1; }
    if [[ ! -e "$dst" && $CHECK = 0 ]]; then
        mkdir -p "$(dirname "$dst")"
        stage="$(mktemp -d "$(dirname "$dst")/.mml-sync.XXXXXX")"
        trap 'chmod -R u+w "$stage"; rm -rf "$stage"' EXIT
        rsync -rLt -- "$src" "$stage/"
        mv -- "$stage/$(basename "$src")" "$dst"
        chmod -R a-w "$dst"
        rmdir "$stage"; trap - EXIT
    fi
    [[ -e "$dst" ]] || { echo "sync_data: MISSING $item"; exit 1; }
    if [[ -d "$src" ]]; then src="$src/"; dst="$dst/"; fi
    changes="$(rsync -rLcn --delete --out-format='%n' -- "$src" "$dst")"
    [[ -z "$changes" ]] || { echo "sync_data: DIFFERENT $item: $changes"; exit 1; }
    [[ -z "$(find "${dst%/}" -perm /222 -print -quit)" ]] || { echo "sync_data: WRITABLE $item"; exit 1; }
    echo "sync_data: identical read-only $item"
done
[[ $CHECK = 1 ]] || chmod a-w "$DEST" "$DEST/bin" "$DEST/disks" "$DEST/disks/us"
[[ -z "$(find "$DEST" -perm /222 -print -quit)" ]] || { echo "sync_data: WRITABLE dataset"; exit 1; }
echo 'sync_data: PASS (all inputs checksum-identical and read-only)'
