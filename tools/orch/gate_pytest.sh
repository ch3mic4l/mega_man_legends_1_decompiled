#!/bin/bash
# The gate's Python tests (user 2026-11-13): every tests/test_*.py but the orchestration-script suites (test_team_sh.py runs
# team.sh against a fake herdr for >10 min; test_session_cycle.py likewise), in 4 local shards balanced on
# .team/orch/pytest-times.tsv, run beside the farm steps. Needs build/pc (make pc) first. The pc-san cases of
# test_pc_shutdown.py need a local build/pc-san, which the gate does not build (the farm runs the sanitizer suite).
# Usage: gate_pytest.sh LOG; exit 0 when every shard passes. A failing shard's whole log is kept as .team/orch/gate-pytest-SHARD-DATE.log.
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
LOG=${1:-/dev/stdout}; T=.team/orch/pytest-times.tsv; D=$(mktemp -d)
ls tests/test_*.py | grep -v 'tests/test_team_sh.py\|tests/test_session_cycle.py\|tests/test_pc_shutdown.py' | while read f; do
  t=$(awk -F'\t' -v f="$f" '$2==f{print $1}' $T); echo "${t:-10} $f"; done | sort -rn | awk -v d=$D '
  { best=0; for (i=1;i<4;i++) if (load[i]<load[best]) best=i; load[best]+=$1; print $2 > (d "/shard" best) }'
pids=""
for s in $D/shard*; do
  ( timeout 2400 nice .venv/bin/python -m pytest -q -p no:cacheprovider \
      $(cat $s) > $s.log 2>&1; echo $? > $s.rc ) &
  pids="$pids $!"
done
( timeout 600 nice .venv/bin/python -m pytest -q -p no:cacheprovider -k 'not san' tests/test_pc_shutdown.py > $D/shardS.log 2>&1; echo $? > $D/shardS.rc; echo tests/test_pc_shutdown.py > $D/shardS ) &
pids="$pids $!"
wait $pids
rc=0
for s in $D/shard?; do [ -f $s.rc ] || continue; r=$(cat $s.rc); echo "gate-pytest $(basename $s) ($(wc -l < $s) files): rc $r: $(tail -1 $s.log)" >> $LOG
  [ "$r" = 0 ] || { rc=1; grep -E '^(FAILED|ERROR) ' $s.log | head -20 >> $LOG
    mkdir -p .team/orch; cp $s.log ".team/orch/gate-pytest-$(basename $s)-$(date +%Y%m%d-%H%M%S).log"; }; done   # a failing shard's log is kept (m7-gateflake1)
rm -rf $D; exit $rc
