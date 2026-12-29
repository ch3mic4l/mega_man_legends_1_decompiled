#!/usr/bin/env bash
# Synthetic packets only, drawn on a graphics card: run it in a `tools/mjs/run.py --gpu` job. The driver is the machine's own; without a
# card, or with a software driver, tests/vk_jitter.c ends with 2 and so does this script. It never falls back to a software driver.
source tools/pc/jitter_sdk.sh
mkdir -p build/pc
make all -j4 >build/pc/all.log || { tail -40 build/pc/all.log; exit 1; }
.venv/bin/python tools/pc/functest_mjs.py --prepare-checkout
export MML_VK=1 MML_FSR=1
.venv/bin/python tools/pc/configure_pc.py
src=src/pc/gpu/vk
vert="$src/shaders/prim.vert"
gpu="$src/gpu_vk.c"
seq=src/pc/features/upscale/jitter.h
cp "$vert" build/pc/original.vert
cp "$gpu" build/pc/original.gpu
cp "$seq" build/pc/original.seq
# one planted fault a case: exactly one line of the source changes, or the case is refused
plant() {
    cp "$2" build/pc/before.plant
    sed -i "$1" "$2"
    [[ $(diff build/pc/before.plant "$2" | grep -c '^>') == "${3:-1}" ]] || { echo "jitter_unit.sh: the planted fault of $case changed not ${3:-1} line(s) of $2" >&2; exit 1; }
}
cases=(normal hud twice sign reset placed unplaced between-shift between-velocity between-mask between-phase)
red=0
for case in "${cases[@]}"; do
    cp build/pc/original.vert "$vert"
    cp build/pc/original.gpu "$gpu"
    cp build/pc/original.seq "$seq"
    case $case in
        normal) ;;
        hud) plant 's/a_exact.z > 0.0 \&\& pc.ink/pc.ink/' "$vert"; expected='colour' ;;
        twice) plant 's/v_motion = a_motion.xy \* pc.scale;/v_motion = a_motion.xy * pc.scale + vec2(pc.jitter_x, pc.jitter_y);/' "$vert"; expected='velocity' ;;
        sign) plant 's/pixel +=/pixel -=/' "$vert"; expected='colour' ;;
        reset) plant 's/frame->reset = cuts != 0;/frame->reset = 0;/' "$seq"; expected='f.reset' ;;
        # a camera placed where it is counts as a cut; one placed a step away does not
        placed) plant 's/b->placement \&\& moved/(b->placement || (moved \&\& 0))/' "$seq"; expected='upscale_begin(&s,&b,&f)==0' ;;
        unplaced) plant 's/b->placement \&\& moved/(moved \&\& 0)/' "$seq"; expected='upscale_begin(&s,&b,&f)==CUT_CAMERA' ;;
        # m7-fsrjoin20a, tests/vk_jitter.c between(): a picture in between drawn with the game picture's shift; one that writes
        # the game picture's motion data; a mask made of one; one that makes the next game picture start its sequence anew
        between-shift) plant 's/n > 1 \&\& velocity_live() ? g.jitter_\([xy]\) : 0;/n > 1 ? g.jitter_\1 : 0;/' "$gpu" 2; expected='whole\[' ;;
        between-velocity) plant 's/if (velocity_live() \&\& n == g.scale) {/if (g.velocity.image \&\& n == g.scale) {/' "$gpu"; expected='p->velocity' ;;
        between-mask) plant 's/g.failed || between.active || g.velocity_aside || !r->cover/g.failed || g.velocity_aside || !r->cover/' "$gpu"; expected='!gpu_vk_reactive' ;;
        between-phase) plant 's/^    between.taken++;$/    between.taken++; generation++;/' "$gpu"; expected='gpu_vk_generation() == made' ;;
        *) echo "jitter_unit.sh: no such case $case" >&2; exit 1 ;;
    esac
    ninja -f build/pc/build.ninja -j4 build/pc/libpcrt.a build/pc/fsr/libmml_ffx_fsr_vk.a >build/pc/unit.log || { tail -40 build/pc/unit.log; exit 1; }
    if [[ $case == normal ]]; then make pc-fsr-jitter-replay; fi
    make pc-vk-jitter
    rc=0
    build/pc/pc_jitter >build/pc/case.log 2>&1 || rc=$?
    cat build/pc/case.log
    if [[ $rc == 2 ]]; then
        echo "jitter_unit.sh: case $case was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
        exit 2
    fi
    [[ $(grep -c '^pc_jitter: device .' build/pc/case.log) == 1 ]] || { echo "jitter_unit.sh: case $case does not name the card it drew on" >&2; exit 1; }
    if [[ $case == normal ]]; then
        test "$rc" = 0
        [[ $(grep -c 'pictures in between.* PASS$' build/pc/case.log) == 5 ]] || { echo "jitter_unit.sh: not all five runs with pictures in between passed" >&2; exit 1; }
    else
        test "$rc" = 1
        grep "^FAIL .*$expected" build/pc/case.log
        echo "RED $case"
        red=$((red+1))
    fi
done
cp build/pc/original.vert "$vert"
cp build/pc/original.gpu "$gpu"
cp build/pc/original.seq "$seq"
[[ $red == $((${#cases[@]}-1)) ]]
echo "jitter-unit: PASS normal, $red planted faults red, on $(sed -n 's/^pc_jitter: device //p' build/pc/case.log)"
