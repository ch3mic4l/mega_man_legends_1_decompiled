#!/usr/bin/env bash
# F79 portable image entry. All large outputs live in scheduler scratch.
set -euo pipefail
# m7-farmtail1: where the game entry builds. `entry.sh --workbase SCRATCH [CANDIDATE...]` prints one directory.
# MJS's scratch is container-local on the home hosts, but on the farm nodes `/tmp` (and so the scratch) is NFS
# (measured 2026-12-14, 261214-230208-7ec180: clone 263 s, submodules 129 s, extract copy 336 s, the EXIT trap's
# rm -rf 150 s, for a 233 s make check). When SCRATCH is on a network filesystem, the first candidate on a local,
# non-memory filesystem with room enough is printed instead; otherwise SCRATCH itself (home behaviour unchanged).
# MML_ENTRY_FSTYPES ("PATH=TYPE ...") overrides the filesystem type of exact paths, for tests.
# MML_ENTRY_LOCAL_MIN_KB sets the room a candidate needs (default 30 GiB).
workbase() {
    local scratch=${1:?entry.sh --workbase SCRATCH [CANDIDATE...]} need_kb dir type avail
    shift
    need_kb=${MML_ENTRY_LOCAL_MIN_KB:-31457280}
    _fstype() {
        local pair
        for pair in ${MML_ENTRY_FSTYPES:-}; do
            [[ ${pair%%=*} == "$1" ]] && { echo "${pair#*=}"; return 0; }
        done
        stat -f -c %T "$1" 2>/dev/null || echo unknown
    }
    _network() {
        case $1 in nfs|nfs4|cifs|smb|smb2|9p|ceph|lustre|glusterfs|fuse*|afs|unknown) return 0;; *) return 1;; esac
    }
    if ! _network "$(_fstype "$scratch")"; then
        echo "$scratch"
        return 0
    fi
    for dir in "$@"; do
        [[ -d $dir && -w $dir ]] || continue
        type=$(_fstype "$dir")
        _network "$type" && continue
        [[ $type == tmpfs || $type == ramfs ]] && continue
        avail=$(df -Pk "$dir" 2>/dev/null | awk 'NR == 2 {print $4}')
        [[ $avail =~ ^[0-9]+$ ]] && ((avail >= need_kb)) || continue
        echo "$dir"
        return 0
    done
    echo "$scratch"
}
# m7-entryhang1: the entry must return right after its `mjs-entry: exit=` line. A job (t1051's gate, MJS 261215-012533-bef532)
# printed it and never returned: something the command left behind, or the cleanup, kept the job alive until it was cancelled.
# The command therefore runs in a session of its own with a token in its environment; the EXIT trap reports and kills every
# process that carries the token, sits in that session, or holds a write end of the entry's own stdout/stderr pipe or socket
# (m7-entryhang1fix1: that last test is the cause itself, so `env -i setsid CMD &`, which drops both the token and the
# session, is caught too), then removes the work tree in the background, bounded: past MML_ENTRY_CLEANUP_SECS (default 300)
# it prints `MJS GAP: cleanup ...` and exits with the command's rc anyway. After the exit line the entry touches no file
# outside /proc: the rm's output comes back through a private pipe, read with a timeout (no log file on scratch).
# `entry.sh --selftest-run WORK CMD...` runs CMD with the same session, reap and cleanup (tests only).
entry_token=
cmd_sid=
_ancestor() {
    local pid=$$ stat rest
    while [[ $pid =~ ^[0-9]+$ ]] && ((pid > 1)); do
        [[ $pid == "$1" ]] && return 0
        read -r stat < "/proc/$pid/stat" 2>/dev/null || return 1
        rest=${stat##*) }
        read -r _ pid _ <<<"$rest"
    done
    return 1
}
# Pids of the processes the command left: its token in their environment, its session, or a write end of the job's
# stdout/stderr pipe (or socket) on any descriptor (fdinfo access mode 1 or 2: the reader, MJS's wrapper, holds mode 0).
# Pure Bash (`-ef` stats the /proc fd link's target): a helper process started here would carry neither, but reading /proc
# in Bash is what keeps the scan free of side effects. Only this uid's processes can be read.
# 0 when process dir $1 holds, on any descriptor, a write end (access mode 1 or 2) of one of "${outs[@]}" (caller's local).
_writes_job_out() {
    local fd o k v
    for fd in "$1"/fd/*; do
        for o in "${outs[@]}"; do
            [[ $fd -ef $o ]] || continue
            v=
            { while read -r k v; do [[ $k == flags: ]] && break; v=; done < "$1/fdinfo/${fd##*/}"; } 2>/dev/null
            [[ $v =~ ^[0-7]+$ ]] && (((8#$v & 3) != 0)) && return 0
        done
    done 2>/dev/null
    return 1
}
leftovers() {
    local d pid stat rest sid var outs=() o
    [[ -n $entry_token || -n $cmd_sid ]] || return 0
    for o in /proc/$$/fd/1 /proc/$$/fd/2; do
        [[ -p $o || -S $o ]] && outs+=("$o")
    done
    for d in /proc/[0-9]*; do
        pid=${d#/proc/}
        [[ $pid == "$$" || $pid == "$BASHPID" ]] && continue
        read -r stat < "$d/stat" 2>/dev/null || continue
        rest=${stat##*) }
        read -r _ _ _ sid _ <<<"$rest"   # state ppid pgrp session
        if [[ -n $cmd_sid && $sid == "$cmd_sid" ]] && ! _ancestor "$pid"; then
            echo "$pid"
            continue
        fi
        if ((${#outs[@]})) && _writes_job_out "$d" && ! _ancestor "$pid"; then
            echo "$pid"
            continue
        fi
        if [[ -n $entry_token ]]; then
            while IFS= read -r -d '' var; do
                if [[ $var == "MML_ENTRY_TOKEN=$entry_token" ]]; then
                    _ancestor "$pid" || echo "$pid"
                    break
                fi
            done 2>/dev/null < "$d/environ"   # stderr first: another user's environ fails to open (MJS 261215-030620-0cb7de)
        fi
    done
}
# One line per left process: ids, state, command, and the descriptors that are pipes/sockets (`job-stdout` marks the
# pipe this entry writes to, the one that keeps MJS's wrapper waiting).
describe() {
    local pid=$1 stat rest state ppid pgid sid cmd fd t fds="" out err
    out=$(readlink /proc/$$/fd/1 2>/dev/null) || out=
    err=$(readlink /proc/$$/fd/2 2>/dev/null) || err=
    read -r stat < "/proc/$pid/stat" 2>/dev/null || return 0
    rest=${stat##*) }
    read -r state ppid pgid sid _ <<<"$rest"
    cmd=$(tr '\0' ' ' < "/proc/$pid/cmdline" 2>/dev/null) || cmd=
    for fd in /proc/$pid/fd/*; do
        t=$(readlink "$fd" 2>/dev/null) || continue
        case $t in pipe:*|socket:*) ;; *) continue;; esac
        [[ -n $out && $t == "$out" ]] && t="$t(job-stdout)"
        [[ -n $err && $t == "$err" && $out != "$err" ]] && t="$t(job-stderr)"
        fds+=" ${fd##*/}=$t"
    done
    echo "mjs-entry: left behind: pid=$pid ppid=$ppid pgid=$pgid sid=$sid state=$state cmd=${cmd:0:200} fds:${fds:- none}" >&2
}
reap() {
    local round pid pids=() t
    mapfile -t pids < <(leftovers)
    ((${#pids[@]})) || return 0
    for pid in "${pids[@]}"; do describe "$pid"; done
    for round in 1 2 3 4 5; do
        for pid in "${pids[@]}"; do kill -KILL "$pid" 2>/dev/null || true; done
        for t in 1 2 3 4 5 6 7 8 9 10; do
            mapfile -t pids < <(leftovers)
            ((${#pids[@]})) || break 2
            sleep 0.2
        done
    done
    if ((${#pids[@]})); then
        echo "MJS GAP: cleanup: ${#pids[@]} process(es) the command left survived SIGKILL (${pids[*]}); exiting anyway" >&2
    else
        echo "mjs-entry: left-behind processes killed" >&2
    fi
}
# rm in the background, its output through a private pipe read with a timeout, so neither a stuck rm (NFS, D state) nor
# a log file on scratch can hold the entry past the deadline; the killed rm holds only that pipe, never the job's.
# m7-landfarm1fix1: the pipe's writer is a subshell that prints rm's pid, then rm's exit status, each on a line with a
# per-call tag; EOF ends the read, the status line decides the result. A nonzero or missing status (the subshell killed,
# the pipe closed early) is an MJS GAP; the command's rc is never changed. No wait on any process: only the deadline.
bounded_rm() {
    local secs=${MML_ENTRY_CLEANUP_SECS:-300} pid rmpid= end fd line st rmrc= tag="mml-rm-$$-$RANDOM$RANDOM"
    [[ $secs =~ ^[0-9]+$ ]] || secs=300
    end=$((SECONDS + secs))
    exec {fd}< <(rm -rf -- "$@" < /dev/null 2>&1 & p=$!; echo "$tag pid $p"; wait "$p"; echo "$tag rc $?")
    pid=$!
    while :; do
        line=
        IFS= read -r -t 0.2 -u "$fd" line
        st=$?
        if ((st <= 128)) && [[ -n $line ]]; then
            # rm's last line may lack its newline, so a tag can follow its text on the same line.
            case $line in
                *"$tag pid "*) rmpid=${line##*"$tag pid "}; line=${line%%"$tag pid "*} ;;
                *"$tag rc "*) rmrc=${line##*"$tag rc "}; line=${line%%"$tag rc "*} ;;
            esac
            [[ -n $line ]] && echo "$line" >&2
        fi
        ((st > 0 && st <= 128)) && break
        if ((SECONDS >= end)); then
            exec {fd}<&-
            kill -KILL ${rmpid:+"$rmpid"} "$pid" 2>/dev/null || true
            echo "MJS GAP: cleanup: removing the work tree did not finish within ${secs}s; exiting with the command's rc" >&2
            return 0
        fi
    done
    exec {fd}<&-
    if [[ -z $rmrc ]]; then
        echo "MJS GAP: cleanup: removing the work tree ended with no exit status (unknown result); the work tree may remain; exiting with the command's rc" >&2
    elif [[ $rmrc != 0 ]]; then
        echo "MJS GAP: cleanup: removing the work tree failed (rm exit $rmrc); the work tree may remain; exiting with the command's rc" >&2
    fi
    return 0
}
on_exit() {
    local rc=$1
    trap - EXIT
    set +e
    phase cleanup
    # No pidfile read here (scratch can be NFS): an entry stopped before reading it scans the token and the job pipe only.
    reap
    cleanup
    phase cleaned
    exit "$rc"
}
# The command in a session of its own (setsid execs in place: this child is no group leader; --wait covers the fork), its pid (= the session id)
# written to PIDFILE. rc as before: the command's exit status, 128+N when signal N ended it (`exit` keeps Bash from
# exec'ing nice, so the status is Bash's). stdin and the output descriptors are inherited unchanged.
run_command() {
    local pidfile=$1
    shift
    entry_token="mml-entry-$$-$RANDOM$RANDOM$RANDOM"
    setsid --wait env MML_ENTRY_TOKEN="$entry_token" bash -c 'echo "$$" > "$0"; nice -n 19 "$@"; exit "$?"' "$pidfile" "$@"
}
phase() { local now; now=$(date +%s); echo "mjs-entry-phase: $1 t=$now +$((now - entry_t0))s" >&2; }
cleanup() {
    if [[ $work == "$scratch" ]]; then
        bounded_rm "$work/repo" "$work/extract" "$work/t" "$work/cache"
    else
        bounded_rm "$work"
    fi
}
if [[ ${1:-} == --selftest-run ]]; then
    work=${2:?entry.sh --selftest-run WORK CMD...} scratch=$2
    shift 2
    entry_t0=$(date +%s)
    trap 'on_exit "$?"' EXIT
    mkdir -p "$work/t"
    rc=0
    run_command "$work/t/cmd.pid" "$@" || rc=$?
    read -r cmd_sid < "$work/t/cmd.pid" 2>/dev/null || cmd_sid=
    echo "mjs-entry: exit=$rc"
    exit "$rc"
fi
if [[ ${1:-} == --workbase ]]; then
    shift
    workbase "$@"
    exit 0
fi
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
    # m7-buildonce20a: the build job of tools/mjs/built.py returns its pack the same way.
    if [[ ${2:-} == bash && ${5:-} == built-pack ]]; then
        mkdir -p built
        chown 1000:1000 built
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
phase start
case "${MJS_CPUS:-}" in ''|*[!0-9]*) echo 'entry: invalid MJS_CPUS' >&2; exit 2;; esac
cpus=$((10#$MJS_CPUS)); ((cpus >= 1)) || exit 2
((cpus <= 16)) || cpus=16
# MJS T5 owns this container-local scratch and removes it with the container.
# --keep deliberately retains it for debugging; do not chmod read-only inputs.
scratch=${TMPDIR:?entry requires MJS T5 container-local TMPDIR}
case "$scratch" in /mjs|/mjs/*) echo 'entry: TMPDIR must be container-local' >&2; exit 2;; esac
# The clone goes to $work/repo; temporary files to a sibling, so the checkout never lies under the temp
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
# m7-farmtail1: on a farm node the scratch is NFS (clone, extract copy, build and the cleanup below each took minutes
# there); workbase then names a local folder (/var/tmp, in the container's own layer) and the work tree goes there.
# Home hosts keep work=scratch. Nothing of it lies in the job folder, which MJS copies back.
work=$scratch
base=$(workbase "$scratch" /var/tmp)
if [[ $base != "$scratch" ]]; then
    work=$(mktemp -d "$base/mml-entry.XXXXXX")
    echo "mjs-entry: scratch $scratch is $(stat -f -c %T "$scratch" 2>/dev/null || echo ?); work tree in local $work" >&2
fi
trap 'on_exit "$?"' EXIT
mkdir -p "$work/t"
export TMPDIR="$work/t" XDG_CACHE_HOME="$work/cache" MML_TMPDIR="$work/t"
# A generic, non-personal identity for tests that merge or commit in scratch repos (m7-mjsenv1).
git config --global user.name 'MML MJS job'
git config --global user.email 'mjs@localhost'
git config --global --add safe.directory /mjs/repos/mml.git
git clone --no-checkout file:///mjs/repos/mml.git "$work/repo"
cd "$work/repo"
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
cp -R "$extract_dir" "$work/extract"
chmod -R u+w "$work/extract"
ln -s "$work/extract" extract
bash tools/maspsx-patch.sh apply
export MAKEFLAGS="JOBS=$cpus PC_JOBS=$cpus"
export OMP_NUM_THREADS="$cpus" PYTHON_CPU_COUNT="$cpus"
export MML_SPLAT_JOBS="$cpus" MML_ARC_JOBS="$cpus"
phase setup
echo "mjs-entry: rev=$rev cpus=$cpus uid=$EUID scratch=$scratch work=$work"
start=$SECONDS
rc=0
run_command "$work/t/cmd.pid" "$@" || rc=$?
read -r cmd_sid < "$work/t/cmd.pid" 2>/dev/null || cmd_sid=
echo "mjs-entry: exit=$rc wall=$((SECONDS-start))s rev=$rev"
phase command
exit "$rc"
