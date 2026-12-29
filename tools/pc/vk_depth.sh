#!/usr/bin/env bash
# Run after make pc-vk-sdk and a Vulkan build of libpcrt.a on a graphics card (`tools/mjs/run.py --gpu`).
# The driver is the machine's own; without a card, or with a software driver, tests/vk_depth.c ends with 2 and so does this script.
set -euo pipefail
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
src=src/pc/gpu/vk
# vk_compile.py (the gate's step `vk compile`) takes this function and gives it $sdk only.
build_depth() {
    cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie \
        -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include" \
        tests/vk_depth.c "$@" build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o build/pc/pc_vkdepth
}
build_depth
rc=0
stdbuf -oL build/pc/pc_vkdepth >build/depth-normal.log 2>&1 || rc=$?
cat build/depth-normal.log
if [[ $rc == 2 ]]; then
    echo "vk_depth.sh: normal run was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
    exit 2
fi
[[ $(grep -c '^pc_vkdepth: device .' build/depth-normal.log) == 1 ]] || { echo "vk_depth.sh: normal run does not name the card it drew on" >&2; exit 1; }
test "$rc" = 0
fault() {
    local name=$1 expected=$2 dir=build/depth-$1 rc=0
    mkdir -p "$dir"
    cp "$src/gpu_vk.c" "$dir/"
    case "$name" in
        z|semi)
            sed 's/1.0 \/ max(a_exact.z, 1.0)/max(a_exact.z, 1.0)/' "$src/shaders/prim.vert" >"$dir/test.vert"
            sed 's/o_depth = inverse_z;/o_depth = inverse_z > 0 ? 1.0 \/ inverse_z : 0.0;/' "$src/shaders/prim.frag" >"$dir/test.frag"
            if [[ $name == semi ]]; then
                cp "$src/shaders/prim.vert" "$dir/test.vert"
                sed 's/if (semi) discard;//' "$src/shaders/prim.frag" >"$dir/test.frag"
            fi
            for stage in vert frag; do
                "$sdk/bin/glslang" -V --quiet -DDEPTH_PICTURE --vn "depth_prim_${stage}_spv" \
                    -o "$dir/depth_prim_$stage.spv.h" "$dir/test.$stage"
            done ;;
        nearest)
            # Inverted depth test at the R32 output: retain max(old,new).
            sed -i '/ci.renderPass = g.depth.pass;/a\        ba.blendEnable = VK_TRUE; ba.colorBlendOp = VK_BLEND_OP_MAX;' "$dir/gpu_vk.c" ;;
        clamp)
            sed -i '/depth < 1.0f) g.exact/d' "$dir/gpu_vk.c" ;;
        lost)
            sed -i '/int gpu_vk_read_depth(/,/^}/s/if (g.failed) return 0;/if (g.failed) return 1;/' "$dir/gpu_vk.c" ;;
        stale)
            sed -i '/depth_clear(.*count, rects);/d' "$dir/gpu_vk.c" ;;
    esac
    build_depth "$dir/gpu_vk.c"
    build/pc/pc_vkdepth >"$dir/log" 2>&1 || rc=$?
    cat "$dir/log"
    if [[ $rc == 2 ]]; then
        echo "vk_depth.sh: planted fault '$name' was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
        exit 2
    fi
    [[ $(grep -c '^pc_vkdepth: device .' "$dir/log") == 1 ]] || { echo "vk_depth.sh: planted fault '$name' does not name the card it drew on" >&2; exit 1; }
    test "$rc" = 1
    grep -q "^FAIL $expected " "$dir/log"
}
fault z plane
fault nearest 'far last'
fault semi blend
fault stale 'scene clear'
fault clamp 'near clamp'
fault lost line
echo "vk_depth: PASS, 6 planted faults refused, on $(sed -n 's/^pc_vkdepth: device //p' build/depth-normal.log)"
