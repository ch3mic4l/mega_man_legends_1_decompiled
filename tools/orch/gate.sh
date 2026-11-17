# usage: bash tools/orch/gate.sh N   the full gate on master (twice a day); log .team/orch/gateN.log, last line GATE60 GREEN <sha> or GATE60 FAILED
N=${1:?usage: gate.sh N}
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
L=$PWD/.team/orch/gate$N.log; : > $L
# farm first (user 2026-11-01): function tests run on the farm. Local only inside the local window (every day 23:00-24:00,
# Mon-Fri 00:00-06:00, Sat-Sun 00:00-07:00) and only when the farm can't give a verdict; outside it, retry the farm.
in_window() { h=$(date +%-H); d=$(date +%u); [ $h -ge 23 ] && return 0; [ $d -le 5 ] && [ $h -lt 6 ] && return 0; [ $d -ge 6 ] && [ $h -lt 7 ] && return 0; return 1; }
farm_tests() {
  for try in 1 2 3 4 5 6; do
    nice make pc-test-farm && return 0
    if grep -q '^pc-functest FARM: ' $L; then return 1; fi
    if in_window; then echo "GATE: farm gave no verdict, inside local window: local quick tier"; nice make pc-test-quick; return; fi
    echo "GATE: farm gave no verdict, outside local window: retry farm in 30 min (try $try)"; sleep 1800
  done
  return 1
}
# Python tests (user 2026-11-13): gate_pytest.sh runs beside the farm steps; GREEN needs it too. Its farm-safe files go to the farm
# (user 2026-11-16, config/gate_pytest.tsv), the local-only ones run here
{ nice .venv/bin/python configure.py --version us && nice ninja -j16 && nice make check && nice make pc-check && nice make pc -j16 && { bash tools/orch/gate_pytest.sh $L & PYT=$!; true; } && farm_tests && nice make pc-san-test-farm && wait $PYT; } >> $L 2>&1 && echo "GATE60 GREEN $(git rev-parse --short HEAD)" >> $L || echo "GATE60 FAILED" >> $L
