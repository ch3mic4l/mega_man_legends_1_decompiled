#!/bin/bash
# The gate's Python tests (user 2026-11-13): every tests/test_*.py but the orchestration-script suites (test_team_sh.py runs
# team.sh against a fake herdr for >10 min; test_session_cycle.py likewise), run beside the gate's farm steps, balanced on
# .team/orch/pytest-times.tsv. Farm first (user 2026-11-16, task m7-gatefarm1): the files of class `farm` in config/gate_pytest.tsv
# (they need only the repo's tracked files and the venv) go to the compute farm as a `git archive` of HEAD (tools/orch/gate_pytest_farm.py,
# shards farmNN); every other file (class `local`, or a new file not yet classified) runs here in 4 local shards, plus shard S (the
# non-san cases of test_pc_shutdown.py). Needs build/pc (make pc) first for the local ones. The pc-san cases of test_pc_shutdown.py need a
# local build/pc-san, which the gate does not build (the farm runs the sanitizer suite).
# No farm verdict (exit 2: unreachable, setup failed, lost twice): inside the local window (tools/local_window.py) the farm files run here
# (shards farmlN); outside it the farm is retried every 30 min, 6 tries in all, as gate.sh's farm_tests() does; still none = a failure.
# Usage: gate_pytest.sh LOG; exit 0 when every shard passes. One line per shard: `gate-pytest <shard> (N files): rc R: <pytest's last
# line>`. A failing shard's whole log is kept as .team/orch/gate-pytest-SHARD-DATE.log.
# Test hooks: GATE_PYTEST_FARM (the farm command, default the runner), GATE_PYTEST_PYTEST (default `.venv/bin/python -m pytest`),
# GATE_PYTEST_RETRY_SECS (default 1800), GATE_PYTEST_TRIES (default 6); tools/local_window.py reads $LOCAL_WINDOW_NOW.
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
LOG=${1:-/dev/stdout}; T=.team/orch/pytest-times.tsv; C=config/gate_pytest.tsv; D=$(mktemp -d)
PYTEST=${GATE_PYTEST_PYTEST:-.venv/bin/python -m pytest}
FARM=${GATE_PYTEST_FARM:-.venv/bin/python tools/orch/gate_pytest_farm.py}
ls tests/test_*.py | grep -v 'tests/test_team_sh.py\|tests/test_session_cycle.py\|tests/test_pc_shutdown.py' > $D/all
awk -F'\t' '$2=="farm"{print $1}' $C 2>/dev/null | sort > $D/farmlist
grep -Fxf $D/farmlist $D/all > $D/farmfiles; grep -vFxf $D/farmlist $D/all > $D/localfiles
shard() {  # shard LIST N PREFIX: LIST's files into N shards $D/PREFIX0..N-1, longest first on T
  while read f; do t=$(awk -F'\t' -v f="$f" '$2==f{print $1}' $T 2>/dev/null); echo "${t:-10} $f"; done < $1 | sort -rn | awk -v d=$D -v n=$2 -v p=$3 '
    { best=0; for (i=1;i<n;i++) if (load[i]<load[best]) best=i; load[best]+=$1; print $2 > (d "/" p best) }'
}
runlocal() {  # runlocal SHARDFILE: the shard's files here (SHARDFILE.log, SHARDFILE.rc)
  timeout 2400 nice $PYTEST -q -p no:cacheprovider $(cat $1) > $1.log 2>&1; echo $? > $1.rc
}
farm_part() {
  mkdir -p $D/farm
  [ -s $D/farmfiles ] || return 0
  tries=${GATE_PYTEST_TRIES:-6}
  for try in $(seq 1 $tries); do
    rm -rf $D/farm; mkdir -p $D/farm
    $FARM --out $D/farm --rev HEAD --times $T $(cat $D/farmfiles) > $D/farm.out 2> $D/farm.err; r=$?
    echo "gate-pytest: farm try $try: $(tail -n 1 $D/farm.out)" >> $LOG
    [ $r -le 1 ] && return 0      # a verdict (each shard's rc is in $D/farm)
    tail -n 5 $D/farm.err >> $LOG
    rm -rf $D/farm; mkdir -p $D/farm
    if why=$(.venv/bin/python tools/local_window.py); then
      echo "gate-pytest: the farm gave no verdict, $why: the $(wc -l < $D/farmfiles) farm files run here" >> $LOG
      shard $D/farmfiles 2 farml; mv $D/farml? $D/farm/
      for s in $D/farm/farml?; do runlocal $s & done; wait
      return 0
    fi
    [ $try -lt $tries ] && { echo "gate-pytest: the farm gave no verdict, $why: retry the farm in $(( ${GATE_PYTEST_RETRY_SECS:-1800} / 60 )) min (try $try)" >> $LOG
      sleep ${GATE_PYTEST_RETRY_SECS:-1800}; }
  done
  echo "gate-pytest: the farm gave no verdict after $tries tries" >> $LOG
  echo 2 > $D/farm/none.rc; echo "no farm verdict" > $D/farm/none.log; cp $D/farmfiles $D/farm/none
}
farm_part & FP=$!
shard $D/localfiles 4 shard
pids="$FP"
for s in $D/shard?; do [ -f $s ] || continue; runlocal $s & pids="$pids $!"; done
( timeout 600 nice $PYTEST -q -p no:cacheprovider -k 'not san' tests/test_pc_shutdown.py > $D/shardS.log 2>&1; echo $? > $D/shardS.rc; echo tests/test_pc_shutdown.py > $D/shardS ) &
pids="$pids $!"
wait $pids
rc=0
for s in $D/shard? $D/farm/*; do case ${s##*/} in *.*) continue;; esac; [ -f $s.rc ] || continue; r=$(cat $s.rc); echo "gate-pytest $(basename $s) ($(wc -w < $s) files): rc $r: $(tail -1 $s.log)" >> $LOG
  [ "$r" = 0 ] || { rc=1; grep -E '^(FAILED|ERROR) ' $s.log | head -20 >> $LOG
    mkdir -p .team/orch; cp $s.log ".team/orch/gate-pytest-$(basename $s)-$(date +%Y%m%d-%H%M%S).log"; }; done   # a failing shard's log is kept (m7-gateflake1)
rm -rf $D; exit $rc
