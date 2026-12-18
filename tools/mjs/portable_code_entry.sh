#!/bin/sh
# The portable code half's bootstrap (m7-gatefarm2; tools/mjs/portable_code.py stages it as code-<DIGEST>/entry.sh).
#   sh code-DIGEST/entry.sh code-DIGEST DIGEST layers-SETSHA SNAPSHOT CMD...
# Runs in the job's own folder (MJS copied the inputs there by base name) and names no other path: it checks the standard
# tools it needs, verifies the staged folder against DIGEST, its layers.txt against SETSHA and every layer it lists
# (m7-toollayers1: a plain folder `tools-<layer>-<sha>` holding only layer.tar, whose sha256 is the name's), unpacks the tool
# layers into $MJS_SCRATCH/code-work/tools (else ./code-work; m7-scratchwork1) and hands over to entry.py with the bundled
# Python (which checks the thin bundle's code-base-<sha> and the code-subs-<sha> folders the manifest names). A missing or
# mismatched layer stops the job (exit 2). A missing standard tool is `MJS GAP: ... needs standard X` (exit 2), never a PASS.
set -eu
PATH=/usr/bin:/bin
export PATH
LC_ALL=C
export LC_ALL
gap() { echo "MJS GAP: portable code half needs standard $1" >&2; exit 2; }
# every external tool this script runs unconditionally (sha256sum, cut, sed, head, realpath, rm, mkdir, tar, find, wc, mktemp), then
# the ones entry.py and the gate's commands need (grep, tail, nice, bash, sha1sum); tests/test_gate_portable.py runs this
# script with exactly this list on PATH (it must reach the handover) and with each one removed (it must stop here)
for tool in sha256sum cut sed head realpath rm mkdir tar grep tail nice bash sha1sum find wc mktemp; do
    command -v "$tool" >/dev/null 2>&1 || gap "$tool"
done
[ "$#" -ge 5 ] || { echo "portable-code: STAGED DIGEST LAYERSET SNAPSHOT CMD... required" >&2; exit 2; }
staged=$1 digest=$2 set=$3 snap=$4
case "$staged$set$snap" in */*|*..*) echo "portable-code: own-folder names only" >&2; exit 2 ;; esac
[ "$staged" = "code-$digest" ] || { echo "portable-code: staged folder does not match DIGEST" >&2; exit 2; }
for d in "$staged" "$snap"; do
    [ -d "$d" ] && [ ! -L "$d" ] || { echo "portable-code: input $d missing (not copied into the job folder)" >&2; exit 2; }
done
[ "$(sha256sum "$staged/SHA256SUMS" | cut -d' ' -f1)" = "$digest" ] || { echo "portable-code: SHA256SUMS differs from DIGEST" >&2; exit 2; }
(cd "$staged" && sha256sum --quiet -c SHA256SUMS) || { echo "portable-code: staged file hash mismatch" >&2; exit 2; }
[ "$set" = "layers-$(sha256sum "$staged/layers.txt" | cut -d' ' -f1)" ] \
    || { echo "portable-code: layers.txt differs from the job's layer set" >&2; exit 2; }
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
# m7-farmtail1fix1: on a farm node MJS's scratch is NFS; the game entry's `--workbase` rule (staged as workbase.sh, hashed in
# SHA256SUMS) then names a local folder (default /var/tmp; MML_ENTRY_LOCAL_DIRS) and the work tree goes to a private folder there
# (cleanup below removes it). The job folder (no usable scratch) is checked the same way: on a farm node it is NFS too.
# Local folder or a stage without workbase.sh: as before.
if [ -n "$work" ]; then wbdir=$scratch; else wbdir=$job; fi
if [ -f "$staged/workbase.sh" ]; then
    base=$(MML_ENTRY_LOCAL_MIN_KB=${MML_ENTRY_LOCAL_MIN_KB:-8388608} \
        bash "$staged/workbase.sh" --workbase "$wbdir" ${MML_ENTRY_LOCAL_DIRS:-/var/tmp} </dev/null) || base=
    case "$base" in
        /*) if [ "$base" != "$wbdir" ] && [ -d "$base" ]; then
                work=$(mktemp -d "$base/code-work.XXXXXX")
                echo "portable-code: $wbdir is a network filesystem: work tree in local $work" >&2
            fi ;;
    esac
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
while IFS= read -r layer; do
    case "$layer" in
        tools-[a-z]*-[0-9a-f]*) ;;  # submodules come in code-subs-<sha> (m7-thinbundle1), not as layers
        *) echo "portable-code: invalid layer name $layer" >&2; exit 2 ;;
    esac
    case "$layer" in */*|*..*) echo "portable-code: invalid layer name $layer" >&2; exit 2 ;; esac
    want=${layer##*-}
    case "$want" in *[!0-9a-f]*) want= ;; esac
    [ "${#want}" -eq 64 ] || { echo "portable-code: invalid layer name $layer" >&2; exit 2; }
    [ -d "$layer" ] && [ ! -L "$layer" ] || { echo "portable-code: layer $layer missing (not copied into the job folder)" >&2; exit 2; }
    [ "$(find "$layer" -mindepth 1 | wc -l)" -eq 1 ] && [ -f "$layer/layer.tar" ] && [ ! -L "$layer/layer.tar" ] \
        || { echo "portable-code: layer $layer must hold only layer.tar (no link or other file)" >&2; exit 2; }
    [ "$(sha256sum "$layer/layer.tar" | cut -d' ' -f1)" = "$want" ] \
        || { echo "portable-code: layer $layer does not match its name" >&2; exit 2; }
    tar -xf "$layer/layer.tar" -C "$work/tools"
done < "$staged/layers.txt"
shift 4
LD_LIBRARY_PATH="$work/tools/lib"
PYTHONHOME="$work/tools/py"
PYTHONNOUSERSITE=1
export LD_LIBRARY_PATH PYTHONHOME PYTHONNOUSERSITE
"$work/tools/py/bin/python3" -c 'import sys; sys.exit(0 if sys.version_info >= (3, 10) else 1)' \
    || { echo "MJS GAP: portable code half: the bundled Python does not start on this host (glibc $(getconf GNU_LIBC_VERSION 2>/dev/null))" >&2; exit 2; }
"$work/tools/py/bin/python3" "$staged/entry.py" "$staged" "$snap" "$work" "$@"
