#!/bin/bash
# permfarm.sh: the near-miss permuter farm (m7-swpipe, part 1; local orchestration, not committed).
#   permfarm.sh init     make the farm's scratch trees (RUNS of them: <FARM>/slotN, detached worktrees of the swarm repo; never a worker tree)
#   permfarm.sh run      work through the near-misses (default); stop with  touch <FARM>/STOP ; resumable (a finished one is skipped)
#   permfarm.sh status   the results so far, best first
#   permfarm.sh remote-wipe   (FARM_REMOTE set) kill what runs under ~/farm on the remote container, empty it, and check it is empty
# A near-miss is what `swarm.sh giveup` kept in <WD>/nearmiss/<KEY>-<FUNC>.{patch,c,score}: the worker's best try of a function that
# stayed at most NEARMISS_MAX (30) differing lines from the original. For each one, smallest diff first, a slot is checked out at the CURRENT
# swarm tip, the near-miss is spliced into it (splice.py: INCLUDE_ASM(FUNC) -> the worker's C and its declarations), and
#     tools/permute.sh FUNC --unit ITEM --time TIME -j JOBS
# runs there. RUNS concurrent runs of JOBS permuter jobs: RUNS*JOBS <= 12 (refused above; the farm shares the machine's cap with everything
# else: nice is permute.sh's own). The machine's whole budget is shared through jobpool.py (addendum 1, r1a 3): a local run takes JOBS tokens of
# the pool of 12 (JOB_POOL, JOB_POOL_SIZE) before it starts and gives them back when it ends, as do the daemon's builds and the workers' private
# links; only one farm runs per FARM_DIR (run.lock) and a second `run` is refused. Memory (r1a 2): each run lives in a systemd scope with
# MemoryMax=MEMMAX (default 4G, no swap) when `systemd-run --user` works: that is the only HARD aggregate cap. Without it (or with FARM_NO_CGROUP=1)
# the cap is a WATCHDOG: every FARM_WATCH_SECS (2) the resident memory of the run's whole process tree (all descendants by parent pid, across
# sessions: permute_guard.py starts its own) is summed and the tree is killed above MEMMAX; the run is then ERROR. `prlimit --as` stays as a per-process
# safety net only. The start line of a run says which of the two is in force.
# STOP / Ctrl-C / SIGTERM end the running jobs WITHOUT a result row (the candidate runs again in the next `run`).
# Results: <FARM>/results.tsv, one line per finished near-miss:
#   date  item  func  nearmiss_lines  status  permuter_base_score  permuter_best_score  source  seconds  nearmiss_hash
# status: HIT0 (permuter score 0: a candidate; <FARM>/hits/KEY-FUNC.source.c is the whole file the permuter wrote), IMPROVED (a lower score than
# the permuter's base score, not 0; <FARM>/best/KEY-FUNC.source.c), NOCHANGE (nothing beat the base score), STALE (the function is not INCLUDE_ASM at the tip any more, or the splice conflicts), ERROR (permute.sh failed).
# A HIT0 is NEVER applied: a person or a worker turns it into honest, commented C (HIT0 = same instructions; confirm with tools/diff.py).
#
# REMOTE BACKEND (m7-permremote; off unless FARM_REMOTE=user@host is set). The remote is an LXD container on someone else's hardware
# (chris@chris, 16 threads, 64 GB), so what goes there and what runs there is limited by the user's decisions of 2026-10-20:
#  * ONLY per-function permuter packages. Per near-miss the slot does its local steps as always (splice into the slot tree, then
#    `tools/permute.sh FUNC --unit ITEM --prepare`, which also runs the check_target guard), and then exactly these four files of
#    that one prepared directory go to ~/farm/<run-id>/ :   base.c  compile.sh  settings.toml  target.o
#    (REMOTE_ALLOWED below; the sender refuses a missing or non-regular file, a file over 4 MB, and the remote side refuses to run a
#    directory holding anything else). Never target.s, base.o, the disc image, extract/, asm/, expected/, build/, assets/, or a whole source file.
#    The tar stream is written by pkgcheck.py (`put`) from the bytes it checked or regenerated (target.o, settings.toml, compile.sh are regenerated from
#    the trusted local code and compared), under `timeout`, straight into `radmin put`: no staging directory, no file re-read by name (r5).
#    The operator's settings (FARM_*) are validated before first use; a value that is not a plain number, size, host or ref ends the farm with exit 2.
#    compile.sh is the same script as here: the container has the same paths (~/MML1/{bin,include,tools,.venv}), so it runs unchanged.
#  * There, `nice -n 19 timeout -s INT <FARM_TIME>  python ~/MML1/tools/decomp-permuter/permuter.py ~/farm/<id> -j K --stop-on-zero`
#    in a systemd user scope with MemoryMax=FARM_REMOTE_MEM (else under prlimit --as); at most FARM_REMOTE_RUNS * FARM_REMOTE_JOBS <= 12
#    permuter jobs there in all (default 3 x 4). The run is one ssh command whose stdin the farm keeps open: if the connection drops, the
#    remote end reads EOF and kills the run's process group; the `timeout` and a farm-side deadline bound it in any case.
#  * Back come only the output-*/{source.c,score.txt,diff.txt} files and the permuter's output; the package is deleted at once. It is
#    also deleted when the job fails, when the farm stops (STOP, Ctrl-C, SIGTERM: an EXIT trap removes this run's packages), and by
#    `permfarm.sh remote-wipe` (kills everything under ~/farm and checks it is empty). `run` first removes STALE packages (a run killed
#    with -9 left them): those whose run is dead, or without a run and older than 10 minutes.
#  * Remote slots are slots RUNS+1 .. RUNS+REMOTE_RUNS (each has its own local tree for the splice/prepare); local and remote runs go at the
#    same time. A failure of the connection, the upload or the download is the row `ERROR ... remote`; such a row is NOT final: a later `run`
#    tries the near-miss again (once per `run`).
#   env: SWARM_WORKDIR (default ~/MML1/.team/swarm/work), FARM_DIR (<WD>/farm), SWARM_SW (the tree with branch swarm), FARM_BASE (the tree whose
#        read-only dirs are linked, default ~/MML1-swarmw), FARM_RUNS (3), FARM_JOBS (4), FARM_TIME (30m), FARM_MEM (4G), FARM_MAXLINES (30),
#        FARM_REF (the ref to check out, default swarm)
#        remote: FARM_REMOTE (user@host; empty = no remote), FARM_REMOTE_RUNS (3), FARM_REMOTE_JOBS (4), FARM_REMOTE_MEM (4G), FARM_SSH (ssh),
#        FARM_REMOTE_MARGIN (seconds added to FARM_TIME for the local deadline of the ssh, 90)
#        FARM_WATCH_SECS (memory watchdog period, 2), FARM_NO_CGROUP=1 (force the watchdog mode; tests), JOB_POOL / JOB_POOL_SIZE (jobpool.py: dir, 12 tokens)
#   (wave 25 fix r1, fault 1; derived by wave25/mkpermfarm25.py) after the per-job checkout the slot's file times are aligned with the base tree again
#   (treemtime.py, every job): a tip that moved made config/symbols.us.main.txt newer than expected/ and permute.sh refused every job.  A job that still ends in "expected/... is older than ...: run `make expected`" (or whose treemtime.py fails) is the row `ERROR ... expected`:
#   NOT final, a later `run` tries the near-miss again (once per `run`), like `ERROR ... remote`.
#   exit: a farm whose job subshells outlive a kill -9 of the farm ends their runs by itself within seconds (no row, the package on the remote removed);
#         kill -9 of the whole process group leaves the remote package for the next `run` / `remote-wipe`.
set -u
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); S=${SWARM_S:-$HOME/MML1/.team/swarm}
WD=${SWARM_WORKDIR:-$S/work}; NM=$WD/nearmiss; FARM=${FARM_DIR:-$WD/farm}; SW=${SWARM_SW:-$HOME/MML1-swarm}; BASE=${FARM_BASE:-$HOME/MML1-swarmw}
RUNS=${FARM_RUNS:-3}; JOBS=${FARM_JOBS:-4}; TIME=${FARM_TIME:-30m}; MEM=${FARM_MEM:-4G}; MAXL=${FARM_MAXLINES:-30}; REF=${FARM_REF:-swarm}
REMOTE=${FARM_REMOTE:-}; RRUNS=${FARM_REMOTE_RUNS:-3}; RJOBS=${FARM_REMOTE_JOBS:-4}; RMEM=${FARM_REMOTE_MEM:-4G}; SSH=${FARM_SSH:-ssh}
if [[ -n "$REMOTE" || ${1:-} == cluster-* || ${1:-} == remote-wipe ]]; then
  "${HERE}/../../.venv/bin/python" "${HERE}/../farm_gate.py" || exit 2
fi
WATCH=${FARM_WATCH_SECS:-2}; MARGIN=${FARM_REMOTE_MARGIN:-90}; [ -n "$REMOTE" ] || RRUNS=0
# the operator's settings are validated before the first use, whatever evaluates them (bash arithmetic would run `a[$(cmd)]`; ssh would read a host
# `-oProxyCommand=...` as an option; the remote command line takes numbers and sizes): r4c P3. No leading zero: bash arithmetic reads `08` as a bad octal
# and `010` as 8 (r5c P3).
bad_setting() { echo "permfarm: $1 is not valid: '${2:0:40}' (expected $3)"; exit 2; }
for v in FARM_RUNS:"$RUNS" FARM_REMOTE_RUNS:"$RRUNS" FARM_REMOTE_MARGIN:"$MARGIN" FARM_MAXLINES:"$MAXL" FARM_WATCH_SECS:"$WATCH"; do
  [[ ${v#*:} =~ ^(0|[1-9][0-9]{0,5})$ ]] || bad_setting "${v%%:*}" "${v#*:}" "a number"; done
for v in FARM_JOBS:"$JOBS" FARM_REMOTE_JOBS:"$RJOBS"; do
  [[ ${v#*:} =~ ^[1-9][0-9]{0,5}$ ]] || bad_setting "${v%%:*}" "${v#*:}" "a number from 1"; done
for v in FARM_MEM:"$MEM" FARM_REMOTE_MEM:"$RMEM"; do
  [[ ${v#*:} =~ ^[1-9][0-9]{0,8}[KMG]?$ ]] || bad_setting "${v%%:*}" "${v#*:}" "a size such as 4G"; done
[[ $TIME =~ ^(0|[1-9][0-9]{0,5})[smh]?$ ]] || bad_setting FARM_TIME "$TIME" "seconds, or 90s, 30m, 2h"
[[ $REF =~ ^[A-Za-z0-9_][A-Za-z0-9._/-]{0,100}$ ]] || bad_setting FARM_REF "$REF" "a ref name"
[ -z "$REMOTE" ] || [[ $REMOTE =~ ^[A-Za-z0-9_][A-Za-z0-9._@-]{0,100}$ ]] || bad_setting FARM_REMOTE "$REMOTE" "user@host"
REMOTE_ALLOWED=(base.c compile.sh settings.toml target.o)      # the only files that ever leave this machine
REMOTE_MAXBYTES=4194304
SPLICE=$HERE/splice.py; [ -f "$SPLICE" ] || SPLICE=$S/splice.py
RES=$FARM/results.tsv; mkdir -p "$FARM/hits" "$FARM/logs"
[ $((RUNS * JOBS)) -le 12 ] || { echo "permfarm: FARM_RUNS*FARM_JOBS = $((RUNS * JOBS)) > 12 (the cap for the whole farm)"; exit 2; }
[ $((RRUNS * RJOBS)) -le 12 ] || { echo "permfarm: FARM_REMOTE_RUNS*FARM_REMOTE_JOBS = $((RRUNS * RJOBS)) > 12 (the cap for the remote container)"; exit 2; }
FARMPID=$$; SLOTS=$((RUNS + RRUNS)); RUNID=$(date +%m%d%H%M%S)-$$
say() { echo "$(date +%T) $*" | tee -a "$FARM/farm.log"; }

# ---- the remote backend ------------------------------------------------------------------------------------------------------------
# The two scripts that run ON the remote (passed as one quoted ssh command; $HOME there is the remote's).
# RADMIN MODE [ARG]: rm ID | prefix P | stale | all | put ID | fetch ID.  Kills the runs' process groups (~/farm/<id>.pgid) and removes the packages; `all` also checks
# ~/farm is empty; `put ID` unpacks the tar on stdin into ~/farm/ID, `fetch ID` writes the tar of the permuter's output files to stdout. Every argument is a
# quoted positional parameter of the script (never part of its text) and an id/prefix is [A-Za-z0-9] followed by [A-Za-z0-9._-] (so never `.`, `..`, an option).
read -r -d '' RADMIN <<'EOS'
mode=$1; arg=${2:-}; d=$HOME/farm; mkdir -p "$d"; cd "$d" || exit 1
killrun() { [ -f "$1.pgid" ] || return 0; p=$(cat "$1.pgid" 2>/dev/null); case $p in ''|*[!0-9]*) return 0;; esac; kill -KILL -- "-$p" 2>/dev/null; return 0; }
alive() { [ -f "$1.pgid" ] && p=$(cat "$1.pgid" 2>/dev/null) && case $p in ''|*[!0-9]*) false;; *) kill -0 "$p" 2>/dev/null;; esac; }
case $mode in
  rm) case $arg in ''|[.-]*|*[!A-Za-z0-9._-]*) echo "bad id"; exit 2;; esac; killrun "$arg"; rm -rf -- "$d/$arg" "$d/$arg.pgid";;
  put) case $arg in ''|[.-]*|*[!A-Za-z0-9._-]*) echo "bad id"; exit 2;; esac; mkdir -p -- "$d/$arg" && tar -C "$d/$arg" --no-same-owner -xf -;;
  fetch) case $arg in ''|[.-]*|*[!A-Za-z0-9._-]*) echo "bad id"; exit 2;; esac
    cd -- "$d/$arg" && find . -maxdepth 2 -path './output-*/*' -type f \( -name source.c -o -name score.txt -o -name diff.txt \) -print0 | tar --null -T - -cf -;;
  prefix) case $arg in ''|[.-]*|*[!A-Za-z0-9._-]*) echo "bad prefix"; exit 2;; esac
    for e in "$arg"*; do [ -e "$e" ] || continue; i=${e%.pgid}; killrun "$i"; rm -rf -- "$d/$i" "$d/$i.pgid"; done;;
  stale) for e in *; do [ -e "$e" ] || continue; i=${e%.pgid}
      if alive "$i"; then continue; fi
      if [ ! -f "$i.pgid" ] && [ -z "$(find "$d/$e" -maxdepth 0 -mmin +10 2>/dev/null)" ]; then continue; fi
      rm -rf -- "$d/$i" "$d/$i.pgid"; done;;
  all) for e in *; do [ -e "$e" ] || continue; i=${e%.pgid}; killrun "$i"; done
    pkill -KILL -f "[p]ermuter.py $d/" 2>/dev/null
    find "$d" -mindepth 1 -delete 2>/dev/null
    left=$(ls -A "$d" | wc -l); [ "$left" = 0 ] || { echo "farm not empty: $(ls -A "$d" | head -5 | tr '\n' ' ')"; exit 1; };;
  *) echo "bad mode"; exit 2;;
esac
EOS
# RRUN ID SECONDS JOBS MEM PERMUTER PYTHON: run the permuter on the uploaded package under the caps; EOF on stdin (the connection dropped) kills it.
read -r -d '' RRUN <<'EOS'
id=$1; secs=$2; jobs=$3; mem=$4; perm=$5; py=$6; d=$HOME/farm
cd "$d/$id" || { echo "remote: no package $id"; exit 3; }
extra=$(ls -A | grep -vxE 'base.c|compile.sh|settings.toml|target.o' || true)
[ -z "$extra" ] || { echo "remote: unexpected files in the package: $extra"; exit 3; }
membytes=$(numfmt --from=iec "$mem"); mode=cgroup
if [ -z "${FARM_NO_CGROUP:-}" ] && systemd-run --user --scope -q -p MemoryMax="$mem" -p MemorySwapMax=0 true 2>/dev/null; then cap=(systemd-run --user --scope -q -p MemoryMax="$mem" -p MemorySwapMax=0)
else cap=(prlimit --as=$((membytes * 3))); mode=watchdog; fi
echo "remote: memory cap $mem per run: $mode"
tree_pids() { ps -e -o pid=,ppid= | awk -v r="$1" '{p[$1]=$2; id[NR]=$1} END{t[r]=1; do{ch=0; for(i in id){c=id[i]; if(!(c in t) && (p[c] in t)){t[c]=1; ch=1}}}while(ch); for(c in t) print c}'; }
watch_tree() {   # PID: without a cgroup, kill the run's whole process tree (every session) when its resident memory passes the cap
  while kill -0 "$1" 2>/dev/null; do
    pids=$(tree_pids "$1"); sum=$(ps -o rss= -p "$(echo $pids | tr ' ' ,)" 2>/dev/null | awk '{s+=$1} END{print s*1024}')
    if [ "${sum:-0}" -gt "$membytes" ]; then echo "remote: resident $sum > $membytes: killed"; kill -KILL $pids 2>/dev/null; kill -KILL -- "-$1" 2>/dev/null; return; fi
    sleep 2
  done
}
# SIGTERM, not SIGINT, ends the run: a background job of a script has SIGINT ignored, and the permuter would inherit that. The results are
# on disk as they are found, so nothing is lost; `kill` and `timeout` reach every process of the group.
exec 3<&0     # a background command's stdin is /dev/null: the watcher gets the connection's stdin as fd 3
setsid "${cap[@]}" nice -n 19 timeout -s TERM -k 20 "$secs" "$py" "$perm" "$d/$id" -j "$jobs" --stop-on-zero 3<&- &
pid=$!; echo "$pid" > "$d/$id.pgid"
[ "$mode" = watchdog ] && { watch_tree "$pid" & ww=$!; }
( cat <&3 > /dev/null; kill -0 "$pid" 2>/dev/null && { echo "remote: connection closed, stopping the run"; kill -TERM -- "-$pid" 2>/dev/null; sleep 10; kill -KILL -- "-$pid" 2>/dev/null; } ) &
w=$!
wait "$pid"; rc=$?
kill "$w" ${ww:-} 2>/dev/null; pkill -P "$w" 2>/dev/null
echo; echo "remote: permuter exit $rc"
exit 0
EOS

rssh() { "$SSH" -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=15 -o ServerAliveCountMax=3 "$REMOTE" "$@"; }
radmin() { rssh "bash -c $(printf %q "$RADMIN") _ $(printf %q "$1") $(printf %q "${2:-}")"; }
secs_of() {   # 90s | 30m | 2h | 600 -> seconds
  case $1 in *h) echo $(( ${1%h} * 3600 ));; *m) echo $(( ${1%m} * 60 ));; *s) echo "${1%s}";; *) echo "$1";; esac
}

# What the toolchain is, as one text: the PS1 compilers, maspsx (patched), the permuter and the MIPS binutils. The remote's must equal the slot tree's,
# or a score there would mean something else than here.
TOOLSIG='LC_ALL=C; export LC_ALL; sha1sum bin/gcc-*/cc1 tools/maspsx/maspsx.py tools/maspsx/maspsx/*.py tools/decomp-permuter/permuter.py tools/decomp-permuter/src/*.py tools/decomp-permuter/src/perm/*.py 2>&1 | sort -k2; mipsel-linux-gnu-as --version | head -1; mipsel-linux-gnu-cpp --version | head -1'
toolchain_same() {   # TREE: the remote's ~/MML1 has the same compilers and tools as TREE
  local a b; a=$(cd "$1" && bash -c "$TOOLSIG") || return 1; b=$(rssh "cd \$HOME/MML1 && $TOOLSIG") || return 1
  [ "$a" = "$b" ] || { diff <(echo "$a") <(echo "$b") | head -8; return 1; }
}
valid_func() { [[ $1 =~ ^[A-Za-z_][A-Za-z0-9_]{0,63}$ ]]; }
valid_item() { [[ $1 =~ ^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/(text_[0-9A-F]{8}|[a-z][a-z0-9_]{0,63})$ ]]; }
valid_id() { [[ $1 =~ ^[0-9]+-[0-9]+-s[0-9]+-[A-Za-z_][A-Za-z0-9_]{0,63}$ ]]; }
pkgpy() { if [ -x "$1/.venv/bin/python" ]; then echo "$1/.venv/bin/python"; else echo python3; fi; }
remote_push() {   # PKGDIR ID FUNC ITEM TREE: the checked files, and nothing else, to ~/farm/ID/ -- the tar stream is written by pkgcheck.py from the bytes it checked (or
  # regenerated), straight into `radmin put`: no staging directory, nothing re-read by name (r2a P1 1/3/4, r4c P2/P3). pkgcheck runs under `timeout`; nothing is
  # uploaded (radmin is not even started) until its first byte arrives, and it writes none before every check passed.
  local pkg=$1 id=$2 func=$3 item=$4 tree=$5 pfd first err rc=0 pcpid errf
  valid_id "$id" && valid_func "$func" && valid_item "$item" || { echo "remote: bad run id, function or item: not sent"; return 1; }
  errf=$(mktemp "${TMPDIR:-/tmp}/pkgcheck.XXXXXX") || { echo "remote: no temporary file: not sent"; return 1; }
  exec {pfd}< <(cd "$tree" && exec timeout -k 10 300 "$(pkgpy "$tree")" "$HERE/pkgcheck.py" put "$pkg" "$tree" "$func" "$item" 2>"$errf")
  pcpid=$!
  if ! LC_ALL=C IFS= read -r -N 1 -u "$pfd" first; then
    wait "$pcpid" 2>/dev/null; exec {pfd}<&-
    echo "remote: $(head -c 300 "$errf" | tr '\n' ' ')"; rm -f "$errf"; return 1
  fi
  { printf %s "$first"; cat <&"$pfd"; } | radmin put "$id"; local rcs=("${PIPESTATUS[@]}")
  exec {pfd}<&-; wait "$pcpid" 2>/dev/null; rc=$?
  rm -f "$errf"
  [ "${rcs[0]}" = 0 ] && [ "${rcs[1]}" = 0 ] && [ "$rc" = 0 ] || { echo "remote: upload failed"; return 1; }
}
remote_fetch() {  # ID PKGDIR: the permuter's output-*/ files back into the local package directory
  radmin fetch "$1" | tar -C "$2" --no-same-owner -xf - ; local rc=("${PIPESTATUS[@]}")
  [ "${rc[0]}" = 0 ] && [ "${rc[1]}" = 0 ] || { echo "remote: download failed"; return 1; }
}
remote_fail() {   # SLOT ID LOG MSG: the remote end of a failed near-miss is removed, the failure is the retryable `remote` kind
  echo "permfarm: $4" >> "$3"; REMOTE_FAIL=remote
  [ -z "$2" ] || radmin rm "$2" >/dev/null 2>&1; rm -f "$FARM/slot$1.rid"; return 1
}
remote_run() {    # SLOT TREE FUNC ITEM LOG: everything of one near-miss on the remote; 0 when the permuter ran (its output is in LOG), 1 on a failure or a cancel
  local n=$1 t=$2 func=$3 item=$4 log=$5 pkg id secs hold pid rc=0 out fifo prep=$FARM/slot$1.prep rcr
  valid_func "$func" && valid_item "$item" || { echo "permfarm: bad function or item name" >> "$log"; REMOTE_FAIL=prepare; return 1; }
  id=$RUNID-s$n-$func; secs=$(secs_of "$TIME")
  valid_id "$id" && [[ $secs =~ ^[0-9]+$ ]] || { echo "permfarm: bad run id or time" >> "$log"; REMOTE_FAIL=prepare; return 1; }
  # Historical farm route, kept for reference: permute.sh is now an MJS client.
  # Current low-level preparation is tools/permute.py FUNC --prepare inside MJS (docs/mjs.md).
  # The old preparation process group is registered in slotN.pid BEFORE the wait for
  # the token: STOP / Ctrl-C / SIGTERM end the wait itself (r2a P2 6), and nothing is uploaded or launched after a cancel
  rm -f "$prep"
  ( cd "$t" && exec setsid python3 "$HERE/jobpool.py" run 1 -- tools/permute.sh "$func" --unit "$item" --prepare ) > "$prep" 2>&1 &
  pid=$!; echo "$pid" > "$FARM/slot$n.pid"
  wait_run "$n" "$pid"; rc=$?
  out=$(cat "$prep" 2>/dev/null); rm -f "$prep" "$FARM/slot$n.pid"
  echo "$out" >> "$log"
  if [ -e "$FARM/slot$n.cancel" ]; then REMOTE_FAIL=cancel; return 1; fi
  [ "$rc" = 0 ] || { echo "permfarm: prepare failed" >> "$log"; REMOTE_FAIL=prepare; return 1; }
  pkg=$(echo "$out" | sed -n 's/^permute: .*permuter directory \(.*\)$/\1/p' | tail -1)
  case $pkg in *..*) pkg="";; build/us/permute/"$func"/nonmatchings/*) ;; *) pkg="";; esac
  [ -n "$pkg" ] && [ -d "$t/$pkg" ] || { echo "permfarm: no package directory in prepare's output" >> "$log"; REMOTE_FAIL=prepare; return 1; }
  pkg=$t/$pkg; REMOTE_PKG=$pkg
  echo "$id" > "$FARM/slot$n.rid"
  remote_push "$pkg" "$id" "$func" "$item" "$t" >> "$log" 2>&1 || { remote_fail "$n" "$id" "$log" "upload refused or failed"; return 1; }
  if [ -e "$FARM/slot$n.cancel" ]; then radmin rm "$id" >/dev/null 2>&1; rm -f "$FARM/slot$n.rid"; REMOTE_FAIL=cancel; return 1; fi
  # the run: one ssh command in a process group of its own (STOP and the trap send it SIGTERM). Its stdin is a fifo whose write end this job holds
  # (and the ssh does not): the remote end reads EOF when this job or the whole farm dies, even by SIGKILL, and kills the run. The local
  # deadline is the remote one plus MARGIN seconds.
  fifo=$FARM/slot$n.fifo; rm -f "$fifo"; mkfifo "$fifo"; exec {hold}<>"$fifo"
  ( exec {hold}>&-; cd "$t" && exec setsid timeout -k 10 $((secs + MARGIN)) "$SSH" -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=15 -o ServerAliveCountMax=3 "$REMOTE" \
      "bash -c $(printf %q "$RRUN") _ $(printf %q "$id") $(printf %q "$secs") $(printf %q "$RJOBS") $(printf %q "$RMEM") \$HOME/MML1/tools/decomp-permuter/permuter.py \$HOME/MML1/.venv/bin/python" \
      < "$fifo" ) >> "$log" 2>&1 &
  pid=$!; echo "$pid" > "$FARM/slot$n.pid"
  wait_run "$n" "$pid"; rc=$?
  exec {hold}>&-; rm -f "$fifo"
  # the permuter's own status (r2a P2 5): 0 = it finished, 124 = the wall-clock deadline (`timeout`) ended the search as intended; anything else (a crash, a
  # resource kill, a missing interpreter) is not "nothing scored better" but a failed run: retried by the next `run`
  rcr=$(sed -n 's/^remote: permuter exit \([0-9][0-9]*\)$/\1/p' "$log" | tail -1)
  if [ "$rc" -ne 0 ] || [ -z "$rcr" ]; then remote_fail "$n" "$id" "$log" "remote run failed (rc $rc)"; return 1; fi
  if [ "$rcr" != 0 ] && [ "$rcr" != 124 ]; then remote_fail "$n" "$id" "$log" "remote permuter failed (exit $rcr)"; return 1; fi
  remote_fetch "$id" "$pkg" >> "$log" 2>&1 || { remote_fail "$n" "$id" "$log" "download failed"; return 1; }
  radmin rm "$id" >> "$log" 2>&1 || echo "permfarm: WARNING: remote package $id not removed (remote-wipe will)" >> "$log"
  rm -f "$FARM/slot$n.rid"
  # the lines the local parser reads, as permute.sh would have printed them
  local best; best=$(ls -d "$pkg"/output-*-* 2>/dev/null | sed 's/.*output-\([0-9]*\)-\([0-9]*\)$/\1 \2 &/' | sort -n | head -1 | cut -d' ' -f3)
  if [ -n "$best" ]; then echo "permute: best result: ${best#"$t"/}/source.c (permuter score $(sed 's/.*output-\([0-9]*\)-.*/\1/' <<< "$best"))" >> "$log"
  else echo "permute: no output written: nothing scored better than the start." >> "$log"; fi
  return 0
}

init_slot() {   # N
  local t=$FARM/slot$1 d c
  [ -d "$t/.git" ] || [ -f "$t/.git" ] && return 0
  git -C "$SW" worktree add -q --detach "$t" "$REF" || return 1
  for d in asm expected extract bin disks .venv objdiff.json build.ninja .ninja_log .ninja_deps; do [ -e "$BASE/$d" ] && ln -s "$BASE/$d" "$t/$d"; done
  # build/: a directory of our own (permute writes build/us/permute/<func>), everything else in it linked to the base tree's
  mkdir -p "$t/build/us"
  for c in "$BASE"/build/*; do [ "$(basename "$c")" = us ] || ln -s "$c" "$t/build/$(basename "$c")"; done
  for c in "$BASE"/build/us/*; do [ "$(basename "$c")" = permute ] || ln -s "$c" "$t/build/us/$(basename "$c")"; done
  git -C "$t" submodule update --init -q
  (cd "$t" && tools/maspsx-patch.sh apply >/dev/null)
  "$HOME/MML1/.venv/bin/python" "$S/treemtime.py" "$t" "$BASE" >/dev/null
  echo "made $t at $(git -C "$t" rev-parse --short HEAD)"
}

# the memory watchdog (r1a 2): the run's WHOLE process tree (descendants by parent pid, whatever their session or process group), resident memory
# summed every WATCH seconds; above the cap everything of the tree is killed. It runs in every mode; only the systemd scope is a hard cap.
capbytes() { numfmt --from=iec "$1"; }
tree_pids() { ps -e -o pid=,ppid= | awk -v r="$1" '{p[$1]=$2; id[NR]=$1} END{t[r]=1; do{ch=0; for(i in id){c=id[i]; if(!(c in t) && (p[c] in t)){t[c]=1; ch=1}}}while(ch); for(c in t) print c}'; }
watch_run() {   # PID LOG
  local cap sum pids; cap=$(capbytes "$MEM")
  while kill -0 "$1" 2>/dev/null; do
    pids=$(tree_pids "$1"); sum=$(ps -o rss= -p "$(echo $pids | tr ' ' ,)" 2>/dev/null | awk '{s+=$1} END{print s*1024}')
    if [ "${sum:-0}" -gt "$cap" ]; then echo "permfarm: resident $sum > $cap: killed" >> "$2"; kill -KILL $pids 2>/dev/null; kill -KILL -- "-$1" 2>/dev/null; return; fi
    sleep "$WATCH"
  done
}
cgroup_ok() { [ -z "${FARM_NO_CGROUP:-}" ] && systemd-run --user --scope -q -p MemoryMax="$MEM" -p MemorySwapMax=0 true 2>/dev/null; }

# wait for a slot's run; when the FARM itself is gone (kill -9: this job is an orphan then) the run is ended, marked cancelled (no row) and cleaned up by the caller
farm_alive() { kill -0 "$FARMPID" 2>/dev/null && [ "$(ps -o stat= -p "$FARMPID" 2>/dev/null | cut -c1)" != Z ]; }
wait_run() {   # SLOT PID; the exit status of PID
  while kill -0 "$2" 2>/dev/null; do
    if ! farm_alive; then touch "$FARM/slot$1.cancel"; kill -TERM -- "-$2" 2>/dev/null; sleep 3; kill -KILL -- "-$2" 2>/dev/null; break; fi
    sleep 1
  done
  wait "$2"
}
parse_score() {   # KEY: sets NM_LINES NM_ITEM NM_FUNC NM_BASE from <KEY>.score; returns 1 (NM_WHY) unless key, metadata and patch agree (r2a P1 1)
  local k=$1 sc=$NM/$1.score p=$NM/$1.patch
  NM_WHY=""; NM_LINES=""; NM_ITEM=""; NM_FUNC=""; NM_BASE=""
  [[ $k =~ ^[A-Za-z0-9_-]+$ ]] || { NM_WHY="bad key"; return 1; }
  [ -f "$sc" ] && [ -f "$p" ] || { NM_WHY="no score or patch"; return 1; }
  NM_LINES=$(sed -n 's/^score=\([0-9]*\) .*/\1/p' "$sc"); NM_ITEM=$(sed -n 's/.* item=\([^ ]*\) .*/\1/p' "$sc"); NM_FUNC=$(sed -n 's/.* func=\([^ ]*\) .*/\1/p' "$sc")
  NM_BASE=$(sed -n 's/.* base=\([^ ]*\) .*/\1/p' "$sc"); [[ $NM_BASE =~ ^[0-9a-f]{7,40}$ ]] || NM_BASE=""
  [[ $NM_LINES =~ ^[0-9]+$ ]] || { NM_WHY="bad score line count"; return 1; }
  valid_func "$NM_FUNC" || { NM_WHY="function name is not an identifier"; return 1; }
  valid_item "$NM_ITEM" || { NM_WHY="item is not an overlay file"; return 1; }
  [ "$k" = "${NM_ITEM/\//-}-$NM_FUNC" ] || { NM_WHY="key and metadata disagree"; return 1; }
  grep -qx -- "+++ b/src/ovl/$NM_ITEM.c" "$p" && grep -q -- "^-INCLUDE_ASM(\"[^\"]*\", $NM_FUNC);" "$p" && grep -q -- "^+.*\b$NM_FUNC\b *(" "$p" || { NM_WHY="the patch is not the conversion of $NM_FUNC in $NM_ITEM"; return 1; }
}
job() {   # SLOT NMKEY   (NMKEY = <KEY>-<FUNC>)
  KEYSLOT=$1
  exec 9>&-         # not the run lock
  rm -f "$FARM/slot$1.cancel"
  local n=$1 k=$2 t=$FARM/slot$1 lines item func file f start rev log rc src score status t0 hash bopt=()
  parse_score "$k" || { say "REJECT near-miss $k: $NM_WHY"; return; }
  lines=$NM_LINES; item=$NM_ITEM; func=$NM_FUNC
  f=src/ovl/${item%%/*}/${item#*/}.c; log=$FARM/logs/$k.log; t0=$(date +%s); hash=$(sha1sum "$NM/$k.patch" | cut -c1-12)
  rev=$(git -C "$SW" rev-parse "$REF") && git -C "$t" checkout -q --detach "$rev" && git -C "$t" checkout -q -- . || { echo "ERROR: cannot check out $REF in slot$n" > "$log"; finish_job "$k" "$item" "$func" "$lines" ERROR -/- - "$t0" "$hash" "$log"; return; }
  # the checkout gave the files it rewrote the time of NOW, newer than the linked expected/ (permute.sh: "older than symbols.us.main.txt"): the base tree's times again
  "$HOME/MML1/.venv/bin/python" "$S/treemtime.py" "$t" "$BASE" > /dev/null 2> "$log" || { echo "ERROR: treemtime.py failed for slot$n at $rev (permute.sh would refuse the stale expected/)" >> "$log"; finish_job "$k" "$item" "$func" "$lines" ERROR -/- expected "$t0" "$hash" "$log"; return; }
  if ! grep -q "^INCLUDE_ASM(.*, $func);" "$t/$f"; then finish_job "$k" "$item" "$func" "$lines" STALE -/- - "$t0" "$hash" "$log"; return; fi
  # the base file for the splice (the file as the worker saw it, from the score's base revision): the scope of an edit comes from it
  if [ -n "$NM_BASE" ] && git -C "$SW" show "$NM_BASE:$f" > "$FARM/slot$n.base" 2>/dev/null; then bopt=(--base "$FARM/slot$n.base"); fi
  if ! python3 "$SPLICE" "$NM/$k.patch" "$t/$f" -o "$t/$f.new" ${bopt[@]+"${bopt[@]}"} > "$log" 2>&1; then finish_job "$k" "$item" "$func" "$lines" STALE -/- - "$t0" "$hash" "$log"; rm -f "$t/$f.new"; return; fi
  mv "$t/$f.new" "$t/$f"
  if [ "$n" -gt "$RUNS" ]; then     # a remote slot: the same near-miss, searched on the remote container
    REMOTE_FAIL=""; REMOTE_PKG=""
    if ! remote_run "$n" "$t" "$func" "$item" "$log"; then
      git -C "$t" checkout -q -- . 2>/dev/null; rm -rf "$t/build/us/permute/$func"; rm -f "$FARM/slot$n.pid"
      if [ -e "$FARM/slot$n.cancel" ]; then say "interrupted $func ($item): no result row, it runs again in the next run"; return; fi
      if [ "$REMOTE_FAIL" = remote ]; then finish_job "$k" "$item" "$func" "$lines" ERROR -/- remote "$t0" "$hash" "$log"
      else finish_job "$k" "$item" "$func" "$lines" ERROR -/- - "$t0" "$hash" "$log"; fi
      return
    fi
  else
  # Historical invocation; current searches use tools/permute.sh --cores N (docs/mjs.md).
  cmd=(tools/permute.sh "$func" --unit "$item" --time "$TIME" -j "$JOBS" --stop-on-zero)
  if cgroup_ok; then runner=(systemd-run --user --scope -q -p MemoryMax=$MEM -p MemorySwapMax=0)
  else runner=(prlimit --as=$(( $(capbytes "$MEM") * 3 ))); fi
  # JOBS tokens of the machine's budget are taken first (waiting in the pool if daemon/workers use it); setsid is outermost so a STOP reaches the whole group
  ( cd "$t" && exec setsid python3 "$HERE/jobpool.py" run "$JOBS" -- "${runner[@]}" "${cmd[@]}" ) >> "$log" 2>&1 &
  local pid=$!; echo "$pid" > "$FARM/slot$n.pid"
  watch_run "$pid" "$log" & local w=$!
  wait_run "$n" "$pid"; rc=$?; kill "$w" 2>/dev/null; wait "$w" 2>/dev/null
  fi
  if [ -e "$FARM/slot$n.cancel" ]; then    # STOP / Ctrl-C / SIGTERM ended the run (r1a 6): not a result, whatever the permuter printed on the way out
    git -C "$t" checkout -q -- . 2>/dev/null; rm -rf "$t/build/us/permute/$func"; rm -f "$FARM/slot$n.pid"
    say "interrupted $func ($item): no result row, it runs again in the next run"; return
  fi
  src=$(sed -n 's/^permute: best result: \(.*\)\/source\.c (permuter score \([0-9]*\)).*/\1 \2/p' "$log" | tail -1)
  base=$(grep -o 'base score = [0-9]*' "$log" | head -1 | grep -o '[0-9]*$'); base=${base:--}
  status=ERROR; score=-
  if [ "$base" = 0 ]; then   # the permuter already scores the worker's C 0 (stack offsets and branch targets aside): a candidate without any search
    status=HIT0; score=0; cp "$t/$f" "$FARM/hits/$k.source.c"; src=$FARM/hits/$k.source.c
  elif [ -n "$src" ]; then
    score=${src##* }; src=${src% *}
    if [ "$score" = 0 ]; then status=HIT0; cp "$t/$src/source.c" "$FARM/hits/$k.source.c"; src=$FARM/hits/$k.source.c
    elif [ "$base" != - ] && [ "$score" -lt "$base" ]; then status=IMPROVED; mkdir -p "$FARM/best"; cp "$t/$src/source.c" "$FARM/best/$k.source.c"; src=$FARM/best/$k.source.c
    else status=NOCHANGE; src=-; fi
  elif grep -q '^permute: no output written' "$log"; then status=NOCHANGE; score=-; src=-
  else src=-; grep -q '^permute: error: .* is older than .*: run `make expected`' "$log" && src=expected; fi
  git -C "$t" checkout -q -- . 2>/dev/null; rm -rf "$t/build/us/permute/$func"; rm -f "$FARM/slot$n.pid"
  finish_job "$k" "$item" "$func" "$lines" "$status" "$base/$score" "$src" "$t0" "$hash" "$log"
}
finish_job() {  # KEY ITEM FUNC LINES STATUS BASE/BEST SRC T0 HASH LOG
  local bb=$6 it=- where=local
  [ "${KEYSLOT:-0}" -gt "$RUNS" ] && where=remote
  [ -f "${10}" ] && it=$(tr '\r' '\n' < "${10}" | sed -n 's/^iteration \([0-9]*\),.*/\1/p' | tail -1); it=${it:--}
  printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$(date +%FT%T)" "$2" "$3" "$4" "$5" "${bb%/*}" "${bb#*/}" "$7" "$(( $(date +%s) - $8 ))" "$9" "$it" >> "$RES"
  say "$5 $3 ($2, $4 lines): permuter score ${bb%/*} -> ${bb#*/} $7 [$where, iterations $it]"
}
done_already() {  # KEY HASH: finished with this near-miss content?
  [ -f "$RES" ] && awk -F'\t' -v f="$(sed -n 's/.* func=\([^ ]*\) .*/\1/p' "$NM/$1.score")" -v i="$(sed -n 's/.* item=\([^ ]*\) .*/\1/p' "$NM/$1.score")" -v h="$2" '$2==i && $3==f && $10==h && !($5=="ERROR" && ($8=="remote" || $8=="expected")) {r=1} END{exit !r}' "$RES"
}

cmd=${1:-run}
case "$cmd" in
init) for n in $(seq 1 "$SLOTS"); do init_slot "$n" || exit 1; done;;
remote-wipe) [ -n "$REMOTE" ] || { echo "permfarm: remote-wipe needs FARM_REMOTE=user@host"; exit 2; }
  radmin all && echo "remote ~/farm on $REMOTE is empty";;
status) [ -f "$RES" ] && sort -t$'\t' -k5,5 -k7,7n "$RES" | column -t -s$'\t' || echo "no results yet";;
run)
  exec 9>"$FARM/run.lock"; flock -n 9 || { echo "permfarm: another run uses $FARM"; exit 2; }
  for n in $(seq 1 "$SLOTS"); do init_slot "$n" || exit 1; done >/dev/null
  rm -f "$FARM/STOP"
  if cgroup_ok; then memmode="hard cap (systemd scope MemoryMax)"; else memmode="WATCHDOG only (process-tree RSS every ${WATCH}s, not a hard cap)"; fi
  say "farm start: $RUNS local runs x $JOBS jobs, $RRUNS remote runs x $RJOBS jobs (${REMOTE:-no remote}), $TIME each, memory cap $MEM / $RMEM per run: local $memmode; job tokens from jobpool.py (pool $(python3 "$HERE/jobpool.py" status | tail -1))"
  declare -A busy   # slot -> pid of its job subshell
  declare -A tried  # near-miss key -> 1 once started in this run (a remote ERROR is retried by the NEXT run, not in a loop)
  set +u            # an empty associative array is 'unbound' to `set -u` in ${#busy[@]}
  stop_slot() {   # N: ask the slot's run to end (a local one gets SIGINT like Ctrl-C; the ssh of a remote one SIGTERM, which ends the remote run by EOF)
    touch "$FARM/slot$1.cancel"
    [ -f "$FARM/slot$1.pid" ] || return 0
    if [ "$1" -gt "$RUNS" ]; then kill -TERM -- "-$(cat "$FARM/slot$1.pid")" 2>/dev/null; else kill -INT -- "-$(cat "$FARM/slot$1.pid")" 2>/dev/null; fi
  }
  cleanup() {     # every exit path (also STOP, Ctrl-C, SIGTERM, an error): end the jobs, then remove THIS run's packages on the remote
    trap - EXIT INT TERM HUP
    for n in "${!busy[@]}"; do stop_slot "$n"; done
    wait
    [ -n "$REMOTE" ] && [ -n "${RDONE:-}" ] && radmin prefix "$RUNID-" >/dev/null 2>&1
    return 0
  }
  trap cleanup EXIT; trap 'exit 130' INT TERM HUP
  if [ -n "$REMOTE" ]; then
    if radmin stale; then
      RDONE=1; say "remote $REMOTE: stale packages removed"
      if [ "$RRUNS" -gt 0 ] && ! sig=$(toolchain_same "$FARM/slot1"); then say "WARNING: the toolchain of $REMOTE differs from the slot tree's: no remote runs this time ($sig)"; RRUNS=0; SLOTS=$RUNS; fi
    else say "WARNING: remote $REMOTE unreachable: this run uses local slots only"; RRUNS=0; SLOTS=$RUNS; fi
  fi
  [ "$SLOTS" -gt 0 ] || { say "farm: no usable slot (FARM_RUNS=0 and no remote runs): nothing to do"; exit 1; }
  while :; do
    # reap
    for n in "${!busy[@]}"; do kill -0 "${busy[$n]}" 2>/dev/null || unset "busy[$n]"; done
    if [ -e "$FARM/STOP" ]; then
      for n in "${!busy[@]}"; do stop_slot "$n"; done
      [ ${#busy[@]} -eq 0 ] && { say "farm stopped (STOP)"; break; }
      sleep 3; continue
    fi
    # the next near-miss: smallest diff first, not finished, not running
    next=""
    while IFS= read -r line; do
      k=${line#*:}; k=${k%.score}; k=$(basename "$k")
      [ "${line%%:*}" -le "$MAXL" ] || continue
      [ -f "$NM/$k.patch" ] || continue
      [ -n "${tried[$k]:-}" ] && continue
      if ! parse_score "$k"; then tried[$k]=1; say "REJECT near-miss $k: $NM_WHY (not run)"; continue; fi
      h=$(sha1sum "$NM/$k.patch" | cut -c1-12); done_already "$k" "$h" && continue
      for n in "${!busy[@]}"; do [ "$(cat "$FARM/slot$n.key" 2>/dev/null)" = "$k" ] && continue 2; done
      next=$k; break
    done < <(for s in "$NM"/*.score; do [ -f "$s" ] && echo "$(sed -n 's/^score=\([0-9]*\) .*/\1/p' "$s"):$s"; done | sort -t: -k1,1n -k2,2)
    free=""; for n in $(seq 1 "$SLOTS"); do [ -z "${busy[$n]:-}" ] && { free=$n; break; }; done
    if [ -n "$next" ] && [ -n "$free" ]; then
      echo "$next" > "$FARM/slot$free.key"; tried[$next]=1; job "$free" "$next" & busy[$free]=$!; sleep 1; continue
    fi
    if [ -z "$next" ] && [ ${#busy[@]} -eq 0 ]; then say "farm idle: no near-miss left"; break; fi
    sleep 5
  done;;
*) echo "usage: permfarm.sh init|run|status|remote-wipe"; exit 2;;
esac
