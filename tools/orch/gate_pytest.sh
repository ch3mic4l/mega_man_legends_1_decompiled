#!/bin/bash
# The gate's Python tests (user 2026-11-13): every tests/test_*.py but the orchestration-script suites (test_team_sh.py runs
# team.sh against a fake herdr for >10 min; test_session_cycle.py likewise), run beside the gate's farm steps, balanced on
# .team/orch/pytest-times.tsv. Farm first (user 2026-11-16, task m7-gatefarm1): the files of class `farm` in config/gate_pytest.tsv
# (they need only the repo's tracked files and the venv) go to the compute farm as a `git archive` of HEAD (tools/orch/gate_pytest_farm.py,
# shards farmNN); every other file (class `local`, or a new file not yet classified) runs here in 4 local shards, plus shard S (the
# non-san cases of test_pc_shutdown.py). Needs build/pc (make pc) first for the local ones. The pc-san cases of test_pc_shutdown.py need a
# local build/pc-san, which the gate does not build (the farm runs the sanitizer suite).
# No farm verdict (exit 2: unreachable, setup failed, lost twice): the farm files run here at any hour (user 2026-12-01, tools/local_window.py; shards farmlN).
# If the window hook fails, retry the farm every 30 min, 6 tries in all, as gate.sh's farm_tests() does; still none = a failure.
# Usage: gate_pytest.sh LOG; exit 0 when every shard passes. One line per shard: `gate-pytest <shard> (N files): rc R: <pytest's last
# line>`. A failing shard's whole log is kept as .team/orch/gate-pytest-SHARD-DATE.log, and the shard runs once more where it ran (the
# farm for farmNN, here for the rest; not `none`): `FLAKY: SHARD IDS failed once, passed on retry` (the gate passes, the flaky test stays
# named in the log) or `FLAKY: SHARD IDS FAILED twice (...)` (the gate fails; the retry's log is kept as ...-retry.log). m7-loopfix1.
# Test hooks: GATE_PYTEST_FARM (the farm command, default the runner), GATE_PYTEST_PYTEST (default `.venv/bin/python -m pytest`),
# GATE_PYTEST_RETRY_SECS (default 1800), GATE_PYTEST_TRIES (default 6); tools/local_window.py reads $LOCAL_WINDOW_NOW.
# A runner exit 0/1 counts only when farm_complete() accepts its results (else: no verdict); the retry's too (m7-loopfix1 P2).
# GATE_PYTEST_REV: the revision the farm tests (default HEAD, resolved once at the start; m7-retrolint3).
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel) && cd "$root" || exit 1
if [[ ${1:-} != --in-scratch ]]; then
  exec python3 tools/mml_temp.py run --sweep gate bash tools/orch/gate_pytest.sh --in-scratch "$@"
fi
shift
LOG=${1:-/dev/stdout}; T=.team/orch/pytest-times.tsv; C=config/gate_pytest.tsv; D=$TMPDIR
# one revision for the whole run (m7-retrolint3): HEAD resolved once, so the first farm try and every retry test the same commit even when
# the branch moves during the run (GATE_PYTEST_REV: the caller's, e.g. gate.sh's start revision)
# a given name (a branch, a short sha) is resolved to one commit here, before the first submit, so a retry cannot re-resolve it at
# another commit (review m7-retrolint3 P2); a name that is no commit fails at once
REV=$(git rev-parse --verify -q "${GATE_PYTEST_REV:-HEAD}^{commit}") && [[ $REV =~ ^[0-9a-f]{40}$ ]] || { echo "gate-pytest: GATE_PYTEST_REV=${GATE_PYTEST_REV:-HEAD} names no commit" >> "$LOG"; exit 1; }
PYTEST=${GATE_PYTEST_PYTEST:-.venv/bin/python -m pytest}
FARM=${GATE_PYTEST_FARM:-.venv/bin/python tools/orch/gate_pytest_farm.py}
ls tests/test_*.py | grep -v 'tests/test_team_sh.py\|tests/test_session_cycle.py\|tests/test_pc_shutdown.py' > "$D/all"
awk -F'\t' '$2=="farm"{print $1}' $C 2>/dev/null | sort > "$D/farmlist"
grep -Fxf "$D/farmlist" "$D/all" > "$D/farmfiles"; grep -vFxf "$D/farmlist" "$D/all" > "$D/localfiles"
shard() {  # shard LIST N PREFIX: LIST's files into N shards $D/PREFIX0..N-1, longest first on T
  while read f; do t=$(awk -F'\t' -v f="$f" '$2==f{print $1}' $T 2>/dev/null); echo "${t:-10} $f"; done < "$1" | sort -rn | D="$D" awk -v n=$2 -v p=$3 '
    { best=0; for (i=1;i<n;i++) if (load[i]<load[best]) best=i; load[best]+=$1; print $2 > (ENVIRON["D"] "/" p best) }'
}
runlocal() {  # runlocal SHARDFILE: the shard's files here (SHARDFILE.log, SHARDFILE.rc)
  python3 tools/mml_temp.py run --timeout 2400 pytest nice $PYTEST -q -p no:cacheprovider $(cat "$1") > "$1.log" 2>&1; echo $? > "$1.rc"
}
farm_plan() {  # FARM_PLAN DIR FILELIST: use the runner's planner with the gate's frozen timing input
  .venv/bin/python tools/orch/gate_pytest_farm.py --plan-only --out "$1" --times "$D/times" $(cat "$2")
}
farm_complete() {  # FARM_COMPLETE EXIT RESULTS PLAN STDOUT: validate against the gate's plan before accepting a verdict
  local dir=$2 expected=$3 out=$4 nz=0 s name c rev
  for s in "$expected"/farm[0-9][0-9]; do
    [ -f "$s" ] || { echo "no required shard plan"; return 1; }
    [ -f "$dir/${s##*/}" ] || { echo "missing required shard ${s##*/}"; return 1; }
  done
  for s in "$expected"/farm[0-9][0-9]; do
    name=${s##*/}
    cmp -s "$s" "$dir/$name" || { echo "$name: file list differs from the required shard"; return 1; }
    [ -f "$dir/$name.log" ] || { echo "$name: no log"; return 1; }
    c=$(cat "$dir/$name.rc" 2>/dev/null) && [[ $c =~ ^[0-9]+$ ]] || { echo "$name: no exit code"; return 1; }
    rev=$(cat "$dir/$name.rev" 2>/dev/null) && [ "$rev" = "$REV" ] ||
      { echo "$name: archive revision ${rev:-(missing)} != $REV"; return 1; }
    [ "$c" = 0 ] || nz=$((nz+1))
  done
  for s in "$dir"/farm[0-9][0-9]; do
    [ -f "$expected/${s##*/}" ] || { echo "unexpected shard ${s##*/}"; return 1; }
  done
  case "$1:$nz:$(tail -n 1 "$out")" in
    0:0:"gate-pytest-farm: PASS"*) return 0;;
    1:[1-9]*:"gate-pytest-farm: FAIL"*) return 0;;
  esac
  echo "runner exit $1, $nz failing shard(s) and its last line disagree"; return 1
}
farm_part() {
  # Publish an accepted attempt from its private directory into $D/farm. Fallback has its own
  # destination, so even complete results from a rejected attempt stay out of coverage.
  [ -s "$D/farmfiles" ] || return 0
  # Both initial attempts and per-shard retries use the same timing snapshot for planning and submission.
  if [ -e "$T" ]; then
    cp "$T" "$D/times" || return 1
  fi
  farm_plan "$D/plan" "$D/farmfiles" >> "$LOG" 2>&1 || return 1
  tries=${GATE_PYTEST_TRIES:-6}
  for try in $(seq 1 $tries); do
    a="$D/att$try"; mkdir "$a" || { echo "gate-pytest: farm try $try: cannot make its results folder: no verdict" >> "$LOG"; return 1; }
    $FARM --out "$a" --rev "$REV" --times "$D/times" $(cat "$D/farmfiles") > "$D/farm.out" 2> "$D/farm.err"; r=$?
    echo "gate-pytest: farm try $try: $(tail -n 1 "$D/farm.out")" >> "$LOG"
    if [ $r -le 1 ]; then         # a verdict only when every shard's results are there (review m7-gatefarm1 P1: a crash exits 1 too)
      if bad=$(farm_complete "$r" "$a" "$D/plan" "$D/farm.out"); then
        mv -T "$a" "$D/farm" && return 0
        echo "gate-pytest: farm try $try: cannot publish its accepted results: no verdict" >> "$LOG"; return 1
      fi
      echo "gate-pytest: farm try $try: exit $r but incomplete results ($bad): no verdict" >> "$LOG"
    fi
    tail -n 5 "$D/farm.err" >> "$LOG"
    rm -rf "$a" 2>/dev/null || { echo "gate-pytest: farm try $try: cannot clear its rejected results: no verdict" >> "$LOG"; return 1; }
    if why=$(.venv/bin/python tools/local_window.py); then
      echo "gate-pytest: the farm gave no verdict, $why: the $(wc -l < "$D/farmfiles") farm files run here" >> "$LOG"
      { mkdir "$D/fb" && shard "$D/farmfiles" 2 farml && mv "$D/farml"? "$D/fb/" && mv -T "$D/fb" "$D/fallback"; } 2>/dev/null ||
        { echo "gate-pytest: cannot publish the fallback shard lists: no verdict" >> "$LOG"; return 1; }
      for s in "$D/fallback/farml"?; do runlocal "$s" & done; wait   # checked like the local shards below
      return 0
    fi
    [ $try -lt $tries ] && { echo "gate-pytest: the farm gave no verdict, $why: retry the farm in $(( ${GATE_PYTEST_RETRY_SECS:-1800} / 60 )) min (try $try)" >> "$LOG"
      sleep ${GATE_PYTEST_RETRY_SECS:-1800}; }
  done
  echo "gate-pytest: the farm gave no verdict after $tries tries" >> "$LOG"
  echo "gate-pytest none ($(wc -l < "$D/farmfiles") files): rc 2: no farm verdict" >> "$LOG"
  return 1
}
farm_part & FP=$!
shard "$D/localfiles" 4 shard
pids=
for s in "$D/shard"?; do [ -f "$s" ] || continue; runlocal "$s" & pids="$pids $!"; done
( python3 tools/mml_temp.py run --timeout 600 pytest nice $PYTEST -q -p no:cacheprovider -k 'not san' tests/test_pc_shutdown.py > "$D/shardS.log" 2>&1; echo $? > "$D/shardS.rc"; echo tests/test_pc_shutdown.py > "$D/shardS" ) &
pids="$pids $!"
wait $pids
wait $FP; FPRC=$?    # the farm coordinator on its own (review m7-retrolint3fix P1): its exit status counts
retry() {  # retry SHARD: the shard's files run once more, where they ran (farmNN on the farm, the rest here); SHARD.retry.rc/.log
  local s=$1 n=${1##*/}
  case $n in
    shardS) python3 tools/mml_temp.py run --timeout 600 pytest nice $PYTEST -q -p no:cacheprovider -k 'not san' tests/test_pc_shutdown.py > "$s.retry.log" 2>&1; echo $? > "$s.retry.rc";;
    farm[0-9]*) rm -rf "$D/rt" "$D/retryplan"
      if ! farm_plan "$D/retryplan" "$s" > "$s.retry.log" 2>&1; then
        echo "cannot plan the farm retry: no verdict" >> "$s.retry.log"
        echo 2 > "$s.retry.rc"
        return
      fi
      mkdir -p "$D/rt"
      $FARM --out "$D/rt" --rev "$REV" --times "$D/times" $(cat "$s") > "$D/rt.out" 2>> "$D/rt.err"; local r=$?
      local bad=                  # the retry's results count only when complete for the shard's files (review m7-loopfix1 P2)
      if [ $r -le 1 ] && bad=$(farm_complete "$r" "$D/rt" "$D/retryplan" "$D/rt.out"); then echo $r > "$s.retry.rc"
      else echo 2 > "$s.retry.rc"; bad="the farm gave no verdict on the retry (exit $r${bad:+, incomplete results: $bad})"; fi
      cat "$D/rt"/farm*.log >> "$s.retry.log" 2>/dev/null; echo "$(tail -n 1 "$D/rt.out")" >> "$s.retry.log"
      [ "$(cat "$s.retry.rc")" = 2 ] && echo "$bad" >> "$s.retry.log";;   # last: the FAILED-twice line quotes it
    *) python3 tools/mml_temp.py run --timeout 2400 pytest nice $PYTEST -q -p no:cacheprovider $(cat "$s") > "$s.retry.log" 2>&1; echo $? > "$s.retry.rc";;
  esac
}
rc=0
# every local file accounted for (m7-retrolint3): the local shards' lists cover the local files exactly once, and each shard (S too) left
# an exit code; a shard whose runner died before writing one fails the gate instead of being skipped
if ! cat "$D/shard"[0-9] 2>/dev/null | sort | cmp -s - <(sort "$D/localfiles"); then
  rc=1; echo "gate-pytest: the local shards do not cover the $(wc -l < "$D/localfiles") local files exactly once: no verdict" >> "$LOG"; fi
# Only published results from a successful coordinator may contribute. A rejected attempt and the
# exhausted-retry diagnostic have no coverage. The local fallback still needs a verdict for every file.
accepted=()
if [ "$FPRC" != 0 ]; then
  rc=1; echo "gate-pytest: the farm coordinator exited $FPRC: no verdict" >> "$LOG"
elif [ -d "$D/farm" ]; then
  accepted=("$D"/farm/farm[0-9][0-9])
elif [ -d "$D/fallback" ]; then
  accepted=("$D"/fallback/farml[0-9])
fi
if [ -s "$D/farmfiles" ]; then
  got=$(for s in "${accepted[@]}"; do
    [ -f "$s" ] && [[ $(cat "$s.rc" 2>/dev/null) =~ ^[0-9]+$ ]] && cat "$s"
  done | sort)
  [ "$got" = "$(sort "$D/farmfiles")" ] || { rc=1; echo "gate-pytest: the farm files' recorded verdicts do not cover the $(wc -l < "$D/farmfiles") farm files exactly once ($(printf '%s' "$got" | grep -c .) recorded): no verdict" >> "$LOG"; }
fi
for s in "$D/shard"[0-9] "$D/shardS" "$D/fallback"/farml[0-9]; do [ -e "$s" ] || [ ${s##*/} = shardS ] || continue; [ -f "$s.rc" ] || { rc=1; echo "gate-pytest ${s##*/}: no exit code (its runner died): no verdict" >> "$LOG"; }; done
for s in "$D/shard"? "${accepted[@]}"; do [ -f "$s.rc" ] || continue; r=$(cat "$s.rc"); echo "gate-pytest $(basename "$s") ($(wc -w < "$s") files): rc $r: $(tail -1 "$s.log")" >> "$LOG"
  [ "$r" = 0 ] && continue
  grep -E '^(FAILED|ERROR) ' "$s.log" | head -20 >> "$LOG"
  mkdir -p .team/orch; stamp=$(date +%Y%m%d-%H%M%S)
  cp "$s.log" ".team/orch/gate-pytest-$(basename "$s")-$stamp.log"     # the first failure's log is kept (m7-gateflake1)
  ids=$(grep -E '^(FAILED|ERROR) ' "$s.log" | awk '{print $2}' | head -20 | tr '\n' ' ' | sed 's/ $//'); ids=${ids:-(no test id in the log)}
  retry "$s"       # a failing shard runs once more (m7-loopfix1, speedup item 9): a flaky test is named, not hidden
  if [ "$(cat "$s.retry.rc")" = 0 ]; then
    echo "FLAKY: $(basename "$s") $ids failed once, passed on retry" >> "$LOG"
  else
    rc=1; echo "FLAKY: $(basename "$s") $ids FAILED twice (retry rc $(cat "$s.retry.rc"): $(tail -1 "$s.retry.log"))" >> "$LOG"
    cp "$s.retry.log" ".team/orch/gate-pytest-$(basename "$s")-$stamp-retry.log"
  fi; done
exit $rc
