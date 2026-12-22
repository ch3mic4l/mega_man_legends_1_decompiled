#!/bin/bash
# Run only in a disposable game-data job, with the PS1 targets built.
set -euo pipefail
export PC_JOBS=4
python=.venv/bin/python
game=build/pc/pc_game
testbin=build/pc/pc_gtetest
"$python" tools/pc/functest_mjs.py --prepare-checkout
"$python" tools/pc/configure_pc.py
ninja -j4 -f build/pc/build.ninja "$testbin"
"$testbin"
"$python" tools/pc/precise_probe.py
"$python" tools/pc/configure_pc.py
ninja -j4 -f build/pc/build.ninja "$game"
# Break the first distinct pair. The generation log must contain the ID
# diagnostic, never accept a general failure as the negative control.
ulimit -c 0
P5_SWAP=1 bash tools/pc/ssweep.sh 0 12000 600
grep -am1 "^P5 wrong ID" build/pc/rt/ssc0.log || { tail -20 build/pc/rt/ssc0.log; exit 1; }
rm -f build/pc/rt/ss{,c}0.log
P5_OFF=1 bash tools/pc/ssweep.sh 0 12000 600
grep -a '^P5-end .* 0$' build/pc/rt/ss0.log > build/pc/off.txt
cat build/pc/off.txt
rm -f build/pc/rt/ss0.log
trap 'grep -ah "^P5 wrong ID" build/pc/rt/ss*.log | cut -d" " -f7 | sort -u | xargs -r addr2line -aife "$game" || true' EXIT
seq 0 30 | xargs -P4 -n1 bash -ec '
    set -o pipefail
    bash tools/pc/ssweep.sh "$1" 12000 600
    log=build/pc/rt/ss$1.log
    grep -a "^P5-end " "$log" >/dev/null || { grep -ah "^P5" build/pc/rt/ssc$1.log "$log" | tail -8; exit 1; }
    grep -a "^P5" "$log" | sed "s/^/route $1 /"
    grep -aq "^P5-end $1 12000 .* 1$" "$log"
    grep -aq "^P5 " "$log"
    case $1 in 10|17) ;; *) grep -aq "^P5 $1 " "$log" ;; esac
' _
diff -u <(cut -d' ' -f1-6 build/pc/off.txt) <(grep -a '^P5-end ' build/pc/rt/ss0.log | cut -d' ' -f1-6)
grep -ah '^P5-site ' build/pc/rt/ss[0-9]*.log | cut -d' ' -f4 | sort -u |
    xargs -r addr2line -aife "$game" > build/pc/writers.txt
test -s build/pc/writers.txt
cat build/pc/writers.txt
if grep -Fq '??' build/pc/writers.txt; then
    echo "P5 unresolved writer" >&2
    exit 1
fi
