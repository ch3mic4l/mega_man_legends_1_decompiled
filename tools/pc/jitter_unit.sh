#!/usr/bin/env bash
# Disposable MJS checkout. Restore the two staged kits and run on synthetic packets only.
set -euo pipefail
.venv/bin/python tools/pc/vk_sdk.py restore "$GAME_WORK/tools-vkkit-36a258d2530e7327"
.venv/bin/python tools/pc/fsr_kept.py restore "$GAME_WORK/tools-fsrkit-a52eb78310e80c87"
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
export VK_DRIVER_FILES="$icd" VK_ICD_FILENAMES="$icd" LP_NUM_THREADS=2
.venv/bin/python tools/pc/functest_mjs.py --prepare-checkout
export MML_VK=1 MML_FSR=1
.venv/bin/python tools/pc/configure_pc.py
src=src/pc/gpu/vk
vert="$src/shaders/prim.vert"
cp "$vert" build/pc/original.vert
for case in normal hud twice sign reset; do
    cp build/pc/original.vert "$vert"
    case $case in
        hud) sed -i 's/a_exact.z > 0.0 \&\& pc.ink/pc.ink/' "$vert"; expected='colour' ;;
        twice) sed -i 's/v_motion = a_motion.xy \* pc.scale;/v_motion = a_motion.xy * pc.scale + vec2(pc.jitter_x, pc.jitter_y);/' "$vert"; expected='velocity' ;;
        sign) sed -i 's/pixel +=/pixel -=/' "$vert"; expected='colour' ;;
        reset) sed -i 's/frame->reset = cuts != 0;/frame->reset = 0;/' src/pc/features/upscale/jitter.h; expected='f.reset' ;;
    esac
    ninja -f build/pc/build.ninja -j4 build/pc/libpcrt.a build/pc/fsr/libmml_ffx_fsr_vk.a >build/pc/unit.log || { tail -40 build/pc/unit.log; exit 1; }
    cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-pie -no-pie \
        -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -I"$src" -Ibuild/pc/vk -isystem "$sdk/include" \
        tests/vk_jitter.c -Wl,--start-group build/pc/libpcrt.a build/pc/fsr/libmml_ffx_fsr_vk.a -Wl,--end-group \
        -T src/pc/runtime/arena.ld -lstdc++ -ldl -pthread -lm -o build/pc/pc_jitter
    rc=0
    build/pc/pc_jitter >build/pc/case.log 2>&1 || rc=$?
    cat build/pc/case.log
    if [[ $case == normal ]]; then test "$rc" = 0
    else
        test "$rc" = 1
        grep "^FAIL .*$expected" build/pc/case.log
        echo "RED $case"
    fi
done
