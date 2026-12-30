#!/usr/bin/env bash
# In an MJS checkout with the kits staged (or in the job's store): both programs of the mask on made-up pictures, no game data.
#   reactive_unit.sh mask              tests/vk_reactive.c and its planted faults
#   reactive_unit.sh link              tools/pc/fsr_link_test.cpp with its refusals
#   reactive_unit.sh measure|edges|check     tools/pc/reactive_upscale.cpp; check: also the list of known remainders, its count
#                                      and its five planted faults
#   reactive_unit.sh remade            the replay's remaking of a mask (reactive_upscale.cpp, `remade`) and its planted fault
set -euo pipefail
: "${MJS_JOB_ID:?}"
py=.venv/bin/python
vkname=$("$py" tools/pc/vk_sdk.py kept-name)
store=/mjs/runs/mml-gamedata
if [[ -d "${GAME_WORK:-}/$vkname" ]]; then
    "$py" tools/pc/vk_sdk.py restore "$GAME_WORK/$vkname"
elif [[ -d "$store/$vkname" ]]; then
    "$py" tools/pc/vk_sdk.py restore "$store/$vkname"
else
    make pc-vk-sdk PC_JOBS=4
fi
export MML_VK=1
library=()
if [[ $1 != mask ]]; then
    fsrname=$("$py" tools/pc/fsr_kept.py kept-name)
    if [[ -d "${GAME_WORK:-}/$fsrname" ]]; then
        "$py" tools/pc/fsr_kept.py restore "$GAME_WORK/$fsrname"
    elif [[ -d "$store/$fsrname" ]]; then
        "$py" tools/pc/fsr_kept.py restore "$store/$fsrname"
    else    # no kept kit of this identity: from the pinned source, as the gate's compile step does
        PYTHONPATH=tools/pc "$py" -c 'import fsr_kept as f, sys, pathlib; f.build(pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), f.this_identity(), 4)' \
            "$("$py" tools/pc/fsr_sdk.py path)" "$("$py" tools/pc/vk_sdk.py path)"
        "$py" tools/pc/fsr_sdk.py check --target linux
    fi
    export MML_FSR=1
    library=(build/pc/fsr/libmml_ffx_fsr_vk.a)
fi
"$py" tools/pc/functest_mjs.py --prepare-checkout
mkdir -p build/pc
make all -j4 >build/pc/all.log || { tail -40 build/pc/all.log; exit 1; }
"$py" tools/pc/configure_pc.py
ninja -f build/pc/build.ninja -j4 build/pc/libpcrt.a "${library[@]}" >build/pc/unit.log || { tail -40 build/pc/unit.log; exit 1; }
if [[ $1 == mask ]]; then exec tools/pc/vk_reactive.sh; fi
if [[ $1 == link ]]; then
    rc=0
    make pc-fsr-link-test >build/pc/link.log 2>&1 || rc=$?
    cat build/pc/link.log
    if grep -q '^pc_fsr_link_test: NO CARD:' build/pc/link.log; then
        echo "reactive_unit.sh: link was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
        exit 2
    fi
    [[ $rc == 0 ]] || exit "$rc"
    [[ $(grep -c '^pc_fsr_link_test: device .' build/pc/link.log) == 1 ]] || { echo "reactive_unit.sh: link does not name the card it drew on" >&2; exit 1; }
    echo "reactive_unit: link: PASS on $(sed -n 's/^pc_fsr_link_test: device //p' build/pc/link.log)"
    exit 0
fi
make pc-fsr-reactive
if [[ $1 == remade ]]; then
    build/pc/pc_reactive_upscale remade
    # the planted fault: the larger of the two pictures' readings; it must be refused at the unmarked pixel worked out by hand
    if REACTIVE_FAULT=max build/pc/pc_reactive_upscale remade >build/pc/remade-fault.log 2>&1; then
        echo "reactive_unit: FAIL remade: the planted fault passed" >&2; exit 1
    fi
    cat build/pc/remade-fault.log
    grep -q '^FAIL line [0-9]*: made\[0\] == p.mask\[i\]\[0\]$' build/pc/remade-fault.log || { echo "reactive_unit: FAIL remade: the planted fault was refused elsewhere" >&2; exit 1; }
    # the planted faults of the byte's rule (a tie never takes the game's byte; any byte one step off does) and of the shift's
    # rule (any count of pixels is ground): each refused at its by-hand line
    refused() {     # refused FAULT EXPRESSION
        if REACTIVE_FAULT=$1 build/pc/pc_reactive_upscale remade >build/pc/remade-fault.log 2>&1; then
            echo "reactive_unit: FAIL remade: the planted fault $1 passed" >&2; exit 1
        fi
        cat build/pc/remade-fault.log
        grep -qxF "FAIL line $(grep -nF "REQUIRE($2);" tools/pc/reactive_upscale.cpp | cut -d: -f1): $2" build/pc/remade-fault.log \
            || { echo "reactive_unit: FAIL remade: the planted fault $1 was refused elsewhere" >&2; exit 1; }
    }
    refused tie 'second[0] == 25 && ties == 1'
    refused step 'byte_of(25.8f, 25, true, &tied) == 26 && !tied'
    refused ground 'shift_rule(0, whole, 6.418, 6.414, 6.428) == 0'
    echo "reactive_unit: remade: 4 planted faults refused"
    exit 0
fi
# the runs (a scene with a version) do not depend on each other: one process each, as many at a time as the job has processors;
# each one's lines are printed when it ends
mkdir -p build/reactive
build/pc/pc_reactive_upscale list >build/reactive/scenes
test -s build/reactive/scenes
while read -r scene; do
    while (( $(jobs -rp | wc -l) >= ${MJS_CPUS:-4} )); do wait -n || true; done
    {
        s_rc=0
        build/pc/pc_reactive_upscale "$1" "$scene" >"build/reactive/$scene.log" 2>&1 || s_rc=$?
        echo "$s_rc" >"build/reactive/$scene.rc"
        if [[ $s_rc == 0 ]] && [[ $(grep -c '^pc_reactive_upscale: device .' "build/reactive/$scene.log") == 1 ]]; then
            touch "build/reactive/$scene.passed"
        fi
        flock build/reactive/scenes cat "build/reactive/$scene.log"
    } </dev/null &
done <build/reactive/scenes
wait
nocard=0
rc=0
card=
while read -r scene; do
    [[ $(cat "build/reactive/$scene.rc" 2>/dev/null || echo 1) == 2 ]] && nocard=1
    if [[ -z $card ]]; then card=$(sed -n 's/^pc_reactive_upscale: device //p' "build/reactive/$scene.log" | head -1); fi
    [[ -e build/reactive/$scene.passed ]] || { echo "reactive_unit: FAIL $1 $scene" >&2; rc=1; }
done <build/reactive/scenes
if (( nocard )); then
    echo "reactive_unit.sh: $1 was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
    exit 2
fi
if [[ $1 != check ]]; then
    [[ $rc == 0 ]] && echo "reactive_unit: $1: PASS on $card"
    exit $rc
fi
# The list of known remainders (reactive_upscale.cpp, `REMAINDERS`): the number of runs that passed as one, counted here from the
# logs and held to the number written here, and the list's four rules, each with its planted fault: another mask in the place of
# the one in use (REACTIVE_FAULT), in one run, which must end red with exactly that rule's line.
known=$(cat build/reactive/*.log | grep -c ' mask  *right: known remainder: the ghost at its front stays, ' || true)
echo "reactive_unit: check: $known runs passed as known remainders, 21 written down"
[[ $known == 21 ]] || { echo "reactive_unit: FAIL check: $known known remainders, 21 expected" >&2; rc=1; }
planted() {     # planted NAME FAULT RUN LINE [LINE THAT MUST NOT BE THERE]
    local log="build/reactive/planted-$1.log" prc=0
    REACTIVE_FAULT=$2 build/pc/pc_reactive_upscale check "$3" >"$log" 2>&1 || prc=$?
    if [[ $prc == 0 ]]; then
        cat "$log"; echo "reactive_unit: FAIL check: the planted fault '$1' passed" >&2; return 1
    fi
    if [[ $prc == 2 ]]; then
        cat "$log"; echo "reactive_unit.sh: planted fault '$1' was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2; exit 2
    fi
    [[ $(grep -c '^pc_reactive_upscale: device .' "$log") == 1 ]] \
        || { cat "$log"; echo "reactive_unit: FAIL check: the planted fault '$1' does not name the card it drew on" >&2; return 1; }
    grep -E ' mask \(planted|^FAIL ' "$log" || true
    grep -qE "^${3% *} +${3##* } mask \(planted: $2\) +WRONG: $4\$" "$log" && grep -qxE 'FAIL line [0-9]+: !wrong' "$log" \
        || { cat "$log"; echo "reactive_unit: FAIL check: the planted fault '$1' was refused elsewhere" >&2; return 1; }
    if [[ ${5:-} ]] && grep -qF "WRONG: $5" "$log"; then
        echo "reactive_unit: FAIL check: the planted fault '$1' also printed: $5" >&2; return 1
    fi
    echo "reactive_unit: check: planted fault '$1' ($2 mask in $3) refused: $4"
}
stale='a known remainder that the rule of the front passes: the list is stale'
worse='the ghost at its front is worse than the known remainder written down'
lower='the mask does not lower the ghost at its front against no mask'
faults=0
planted 'a run outside the list turns red' empty 'glow 3.1' 'the ghost on it stays' && faults=$((faults+1)) || rc=1
planted 'a listed run turns green' wide 'shadow 3.1' "$stale" "$worse" && faults=$((faults+1)) || rc=1
planted 'a listed ghost worse than written' last 'shadow 3.1' "$worse" "$lower" && faults=$((faults+1)) || rc=1
planted 'the mask lowers nothing' empty 'shadow 3.1' "$lower" && faults=$((faults+1)) || rc=1
planted 'the run at the limit worse than written' last 'bar 3.1' "$worse" && faults=$((faults+1)) || rc=1
echo "reactive_unit: check: $faults of 5 planted faults of the known remainders refused, on $card"
exit $rc
