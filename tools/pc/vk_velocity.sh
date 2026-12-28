#!/usr/bin/env bash
# The velocity picture at the renderer's door (tests/vk_velocity.c), then its planted faults: each a wrong copy of the
# renderer or its shader, which the same program must refuse at the named check.
# Run after make pc-vk-sdk and a Vulkan build of libpcrt.a (docs/commands/pc.md).
set -euo pipefail
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
export VK_DRIVER_FILES="$icd" VK_ICD_FILENAMES="$icd" LP_NUM_THREADS=4
src=src/pc/gpu/vk
# vk_compile.py (the gate's step `vk compile`) takes this function and gives it $sdk only.
build_velocity() {
    cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie \
        -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include" \
        tests/vk_velocity.c "$@" build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o build/pc/pc_vkvelocity
}
build_velocity
stdbuf -oL build/pc/pc_vkvelocity
changed() {     # a planted fault that changes nothing is no fault
    if cmp -s "$1" "$2"; then
        echo "vk_velocity: the planted fault '$3' did not change $1" >&2
        exit 1
    fi
}
fault() {
    local name=$1 expected=$2 dir=build/velocity-$1 rc=0
    mkdir -p "$dir"
    cp "$src/gpu_vk.c" "$dir/"
    cp "$src/shaders/prim.vert" "$dir/test.vert"
    cp "$src/shaders/prim.frag" "$dir/test.frag"
    case "$name" in
        sign)   sed -i 's/v_motion = a_motion.xy \* pc.scale;/v_motion = -a_motion.xy * pc.scale;/' "$dir/test.vert"
                changed "$src/shaders/prim.vert" "$dir/test.vert" "$name" ;;
        unit)   sed -i 's/v_motion = a_motion.xy \* pc.scale;/v_motion = a_motion.xy;/' "$dir/test.vert"
                changed "$src/shaders/prim.vert" "$dir/test.vert" "$name" ;;
        swap)   sed -i 's/v_motion = a_motion.xy \* pc.scale;/v_motion = a_motion.yx * pc.scale;/' "$dir/test.vert"
                changed "$src/shaders/prim.vert" "$dir/test.vert" "$name" ;;
        flat)   sed -i 's/layout(location = 9) out vec2 v_motion;/layout(location = 9) flat out vec2 v_motion;/' "$dir/test.vert"
                sed -i 's/layout(location = 9) in vec2 v_motion;/layout(location = 9) flat in vec2 v_motion;/' "$dir/test.frag"
                changed "$src/shaders/prim.vert" "$dir/test.vert" "$name"
                changed "$src/shaders/prim.frag" "$dir/test.frag" "$name" ;;
        semi)   # the velocity branch's own discard: the second of the two
                awk '/if \(semi\) discard;/ { if (++seen == 2) next } { print }' "$src/shaders/prim.frag" >"$dir/test.frag"
                changed "$src/shaders/prim.frag" "$dir/test.frag" "$name" ;;
        unknown) sed -i 's/v_class == 1.0 ? v_motion : vec2(0.0)/v_motion/' "$dir/test.frag"
                sed -i 's/if (cls != GPU_VK_MOTION_KNOWN || by == NULL) continue;/if (by == NULL) continue;/; s/t->motion != NULL \&\& t->motion_class == GPU_VK_MOTION_KNOWN/t->motion != NULL/' "$dir/gpu_vk.c"
                changed "$src/shaders/prim.frag" "$dir/test.frag" "$name"
                changed "$src/gpu_vk.c" "$dir/gpu_vk.c" "$name" ;;
        stale)  sed -i '/depth_clear(&g.velocity, g.cmd, count, rects);/d' "$dir/gpu_vk.c"
                changed "$src/gpu_vk.c" "$dir/gpu_vk.c" "$name" ;;
        upload) sed -i '/depth_clear(&g.velocity, g.cmd, 1, &clear);/d' "$dir/gpu_vk.c"
                changed "$src/gpu_vk.c" "$dir/gpu_vk.c" "$name" ;;
        kept)   # the vector of one polygon stays for the next: the first polygon after it without one shows it
                sed -i 's/^\( *\)g.motion_n = 0;$/\1(void)0;/' "$dir/gpu_vk.c"
                changed "$src/gpu_vk.c" "$dir/gpu_vk.c" "$name" ;;
        far)    sed -i 's/if (!(fabsf(by\[i\].dx) <= 4096.0f) || !(fabsf(by\[i\].dy) <= 4096.0f)) {/if (!(fabsf(by[i].dx) <= 4096.0f)) {/' "$dir/gpu_vk.c"
                changed "$src/gpu_vk.c" "$dir/gpu_vk.c" "$name" ;;
        always) sed -i 's/if (!inputs_wanted && !vk_velocity_requested()) return 1;//' "$dir/gpu_vk.c"
                changed "$src/gpu_vk.c" "$dir/gpu_vk.c" "$name" ;;
        *)      echo "vk_velocity: no such fault: $name" >&2; exit 1 ;;
    esac
    "$sdk/bin/glslang" -V --quiet -DDEPTH_PICTURE --vn depth_prim_vert_spv -o "$dir/depth_prim_vert.spv.h" "$dir/test.vert"
    "$sdk/bin/glslang" -V --quiet -DDEPTH_PICTURE --vn depth_prim_frag_spv -o "$dir/depth_prim_frag.spv.h" "$dir/test.frag"
    for stage in vert frag; do
        "$sdk/bin/glslang" -V --quiet -DVELOCITY_PICTURE --vn "velocity_prim_${stage}_spv" \
            -o "$dir/velocity_prim_$stage.spv.h" "$dir/test.$stage"
    done
    build_velocity "$dir/gpu_vk.c"
    build/pc/pc_vkvelocity >"$dir/log" 2>&1 || rc=$?
    cat "$dir/log"
    if [[ $rc != 1 ]] || ! grep -q "^FAIL $expected" "$dir/log"; then
        echo "vk_velocity: the planted fault '$name' was not refused at '$expected' (exit $rc)" >&2
        exit 1
    fi
    echo "vk_velocity: planted fault '$name' refused: $(grep -m1 '^FAIL' "$dir/log")"
}
fault sign 'sign and unit 1x'
fault unit 'sign and unit 2x'
fault swap 'sign and unit 1x'
fault flat 'gradient'
fault semi 'blend'
fault unknown 'unknown class'
fault stale 'scene clear'
fault upload 'upload'
fault kept 'no record'
fault far 'too far'
fault always 'line'
echo "vk_velocity: 11 planted faults refused"
