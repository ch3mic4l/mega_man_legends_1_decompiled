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
P5_TEST=all "$game"
for writer in sprites squares billboard; do
    if P5_TEST=$writer "$game" > build/pc/fault.log 2>&1; then
        echo "P5 missed planted fault: $writer" >&2
        exit 1
    fi
    grep -Ex "P5 $writer trial [0-9]+ corner [0-3] miss" build/pc/fault.log
done
# A record that is found, under the right packet word, and wrong.
if P5_TEST=view "$game" > build/pc/fault.log 2>&1; then
    echo "P5 missed planted fault: view" >&2
    exit 1
fi
grep -Ex "P5 sprites trial [0-9]+ corner [12] axis 0 mismatch" build/pc/fault.log

check_sample() {
    awk -v stage="$1" '
        /^P5 / && $2 == stage { rows++ }
        /^P5-writers / {
            if (NF != 7) bad++
            for (i = 2; i <= NF; i++) if ($i !~ /^[0-9]+$/) bad++
            counts++
        }
        END {
            if (counts != 1 || bad) { print "P5 invalid writer counts: stage", stage; exit 1 }
            if (stage == 10 || stage == 17) {
                if (rows) { print "P5 unexpected sample: stage", stage; exit 1 }
                print "P5 no sample: stage", stage
            } else if (rows != 1) { print "P5 invalid sample: stage", stage; exit 1 }
        }
    ' "$2"
}
export -f check_sample
for stage in 10 17; do
    printf 'P5-writers 1 0 0 0 0 0\nP5 %s 4 0 4\n' "$stage" > build/pc/fault.log
    if check_sample "$stage" build/pc/fault.log; then exit 1; fi
done
if check_sample 10 /dev/null; then exit 1; fi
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
    rm -f "build/pc/rt/ss$1.log" "build/pc/rt/ssc$1.log"
    bash tools/pc/ssweep.sh "$1" 12000 600
    log=build/pc/rt/ss$1.log
    grep -a "^P5-end " "$log" >/dev/null || { grep -ah "^P5" build/pc/rt/ssc$1.log "$log" | tail -8; exit 1; }
    grep -a "^P5" "$log" | sed "s/^/route $1 /"
    grep -aq "^P5-end $1 12000 .* 1$" "$log"
    grep -aq "^P5 " "$log"
    check_sample "$1" "$log"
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
# Continue processes only, including their startup. No generation or fault runs.
awk '/^P5-writers / { n++; for (i=2; i<=7; i++) total[i]+=$i }
     END {
         if (n != 31) { print "P5 incomplete writer census", n; exit 1 }
         print "P5 calls/packets sprites", total[2], total[3], "squares", total[4], total[5], "billboard", total[6], total[7]
     }' build/pc/rt/ss{0..30}.log
