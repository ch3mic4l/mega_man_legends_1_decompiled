#!/bin/sh
# The portable code half's bootstrap (m7-gatefarm2; tools/mjs/portable_code.py stages it as code-<DIGEST>/entry.sh).
#   sh code-DIGEST/entry.sh code-DIGEST DIGEST code-tools-SHA SNAPSHOT CMD...
# Runs in the job's own folder (MJS copied the three inputs there by base name) and names no other path: it checks the standard
# tools it needs, verifies the staged folder against DIGEST and the tool closure against the manifest, unpacks the closure into
# $MJS_SCRATCH/code-work (else ./code-work; m7-scratchwork1) and hands over to entry.py with the bundled Python. A missing
# standard tool is `MJS GAP: ... needs standard X` (exit 2), never a PASS.
set -eu
PATH=/usr/bin:/bin
export PATH
LC_ALL=C
export LC_ALL
gap() { echo "MJS GAP: portable code half needs standard $1" >&2; exit 2; }
# every external tool this script runs unconditionally (sha256sum, cut, sed, head, realpath, rm, mkdir, tar), then the ones
# entry.py and the gate's commands need (grep, tail, nice, bash, sha1sum, find); tests/test_gate_portable.py runs this script
# with exactly this list on PATH (it must reach the handover) and with each one removed (it must stop here)
for tool in sha256sum cut sed head realpath rm mkdir tar grep tail nice bash sha1sum find; do
    command -v "$tool" >/dev/null 2>&1 || gap "$tool"
done
[ "$#" -ge 5 ] || { echo "portable-code: STAGED DIGEST TOOLS SNAPSHOT CMD... required" >&2; exit 2; }
staged=$1 digest=$2 tools=$3 snap=$4
case "$staged$tools$snap" in */*|*..*) echo "portable-code: own-folder names only" >&2; exit 2 ;; esac
[ "$staged" = "code-$digest" ] || { echo "portable-code: staged folder does not match DIGEST" >&2; exit 2; }
for d in "$staged" "$tools" "$snap"; do
    [ -d "$d" ] && [ ! -L "$d" ] || { echo "portable-code: input $d missing (not copied into the job folder)" >&2; exit 2; }
done
[ "$(sha256sum "$staged/SHA256SUMS" | cut -d' ' -f1)" = "$digest" ] || { echo "portable-code: SHA256SUMS differs from DIGEST" >&2; exit 2; }
(cd "$staged" && sha256sum --quiet -c SHA256SUMS) || { echo "portable-code: staged file hash mismatch" >&2; exit 2; }
want=$(sed -n 's/^ *"sha256": "\([0-9a-f]\{64\}\)".*/\1/p' "$staged/manifest.json" | head -n 1)
[ "$tools" = "code-tools-$want" ] && [ "$(sha256sum "$tools/tools.tar" | cut -d' ' -f1)" = "$want" ] \
    || { echo "portable-code: tool closure hash mismatch" >&2; exit 2; }
job=$(realpath .)
# m7-scratchwork1: the work tree (tool closure, checkout, build, home/tmp/cache) goes to MJS's local scratch folder, which MJS never
# copies back, so the job folder keeps only the inputs and MJS's own log: copying back ~14k work files made 31 s gates time out.
# The scratch must be an absolute, existing directory outside the job folder; else (older MJS, a local run) the job folder's
# code-work as before, with one note on stderr.
work=
if [ -n "${MJS_SCRATCH:-}" ]; then
    case "$MJS_SCRATCH" in
        /*) if [ -d "$MJS_SCRATCH" ]; then
                scratch=$(realpath "$MJS_SCRATCH")
                case "$scratch/" in
                    "$job"/*) ;;
                    *) case "$job/" in "$scratch/code-work"/*) ;; *) work=$scratch/code-work ;; esac ;;
                esac
            fi ;;
    esac
    [ -n "$work" ] || echo "portable-code: MJS_SCRATCH is not an absolute directory outside the job folder:" \
        "work tree in the job folder" >&2
else
    echo "portable-code: no MJS_SCRATCH (older MJS or a local run): work tree in the job folder" >&2
fi
[ -n "$work" ] || work=$job/code-work
# Only requested outputs alongside code-work should travel back with the job.
# Keep the shell around for exit, errexit and catchable termination signals.
cleanup() {
    rc=$?
    trap - 0
    trap '' HUP INT TERM
    unset LD_LIBRARY_PATH
    rm -rf "$work" || echo "portable-code: could not remove code-work" >&2
    exit "$rc"
}
trap cleanup 0
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM
# a rerun of the same job (MJS may run it twice) starts from a clean work folder, and an earlier attempt's job-folder work tree
# goes too (it would be copied back); inputs are never touched
rm -rf "$job/code-work" "$work"
mkdir -p "$work/tools"
tar -xf "$tools/tools.tar" -C "$work/tools"
shift 4
LD_LIBRARY_PATH="$work/tools/lib"
PYTHONHOME="$work/tools/py"
PYTHONNOUSERSITE=1
export LD_LIBRARY_PATH PYTHONHOME PYTHONNOUSERSITE
"$work/tools/py/bin/python3" -c 'import sys; sys.exit(0 if sys.version_info >= (3, 10) else 1)' \
    || { echo "MJS GAP: portable code half: the bundled Python does not start on this host (glibc $(getconf GNU_LIBC_VERSION 2>/dev/null))" >&2; exit 2; }
"$work/tools/py/bin/python3" "$staged/entry.py" "$staged" "$snap" "$work" "$@"
