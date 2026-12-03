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
for tool in sha256sum tar cc mkdir mktemp; do
    command -v "$tool" >/dev/null || { echo "MJS GAP: pc-gte-unit needs standard $tool" >&2; exit 2; }
done
bundle="$PWD/$bundle"
work=$(mktemp -d ./portable-run.XXXXXX)
mkdir "$work/tmp" "$work/home" "$work/source"
export TMPDIR="$PWD/$work/tmp" HOME="$PWD/$work/home" XDG_CACHE_HOME="$PWD/$work/home/cache"
export MML_TMPDIR="$TMPDIR"
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH LIBRARY_PATH COMPILER_PATH GCC_EXEC_PREFIX LD_PRELOAD LD_LIBRARY_PATH
(cd "$bundle"; printf '%s  SHA256SUMS\n' "$digest" | sha256sum -c -; sha256sum -c SHA256SUMS)
tar -xf "$bundle/source.tar" -C "$work/source"
echo 'portable-entry: source-only pc-gte-unit; standard tools:'
cc --version | head -1
cd "$work/source"
exec sh tools/mjs/portable_gte.sh
