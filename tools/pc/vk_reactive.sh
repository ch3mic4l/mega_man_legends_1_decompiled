#!/usr/bin/env bash
# The mask for what has no motion data at the renderer's door (tests/vk_reactive.c), then its planted faults: each a wrong
# copy of the renderer, of the mask's file or of a shader, which the same program must refuse at the named check.
# Run after make pc-vk-sdk and a Vulkan build of libpcrt.a on a graphics card (`tools/mjs/run.py --gpu`; docs/commands/pc.md).
# The driver is the machine's own; without a card, or with a software driver, tests/vk_reactive.c ends with 2 and so does this script.
set -euo pipefail
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
src=src/pc/gpu/vk
# vk_compile.py (the gate's step `vk compile`) takes this function and gives it $sdk only.
build_reactive() {
    cc -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie \
        -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include" \
        tests/vk_reactive.c "$@" build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o "${out:-build/pc/pc_vkreactive}"
}
build_reactive
rm -f build/reactive-right build/reactive-right.log build/reactive-right.rc
{
    rc=0
    stdbuf -oL build/pc/pc_vkreactive >build/reactive-right.log 2>&1 || rc=$?
    echo "$rc" >build/reactive-right.rc
    cat build/reactive-right.log
    if [[ $rc == 0 ]] && [[ $(grep -c '^pc_vkreactive: device .' build/reactive-right.log) == 1 ]]; then
        touch build/reactive-right
    fi
} &
names=()
# fault NAME EXPECTED FILE SED: FILE (under src/pc/gpu/vk) with SED applied, in a folder of its own whose headers come first.
# The faults do not depend on each other: as many at a time as the job has processors; each leaves its verdict in its folder.
fault() {
    while (( $(jobs -rp | wc -l) >= ${MJS_CPUS:-4} )); do wait -n || true; done
    names+=("$1")
    rm -rf "build/reactive-$1"
    mkdir -p "build/reactive-$1"
    one_fault "$@" >"build/reactive-$1/verdict" 2>&1 &
}
one_fault() {
    local name=$1 expected=$2 file=$3 edit=$4 dir=build/reactive-$1 rc=0
    cp "$src/gpu_vk.c" "$src/reactive.c" "$src/velocity.c" "$src/shaders/prim.frag" "$src/shaders/reactive.frag" "$dir/"
    sed -i "$edit" "$dir/$file"
    if cmp -s "$dir/$file" "$src/$file" || cmp -s "$dir/$file" "$src/shaders/$file"; then
        echo "vk_reactive: the planted fault '$name' did not change $file" >&2
        exit 1
    fi
    "$sdk/bin/glslang" -V --quiet -DREACTIVE_PICTURE --vn reactive_prim_frag_spv -o "$dir/reactive_prim_frag.spv.h" "$dir/prim.frag"
    "$sdk/bin/glslang" -V --quiet -DVELOCITY_PICTURE --vn velocity_prim_frag_spv -o "$dir/velocity_prim_frag.spv.h" "$dir/prim.frag"
    "$sdk/bin/glslang" -V --quiet --vn reactive_frag_spv -o "$dir/reactive_frag.spv.h" "$dir/reactive.frag"
    out=$dir/program build_reactive "-I$dir" "$dir/gpu_vk.c" "$dir/reactive.c" "$dir/velocity.c"
    "$dir/program" >"$dir/log" 2>&1 || rc=$?
    echo "$rc" >"$dir/rc"
    if [[ $rc == 2 ]]; then
        cat "$dir/log"
        echo "vk_reactive.sh: planted fault '$name' was not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
        exit 2
    fi
    if [[ $(grep -c '^pc_vkreactive: device .' "$dir/log") != 1 ]]; then
        cat "$dir/log"
        echo "vk_reactive: the planted fault '$name' does not name the card it drew on" >&2
        exit 1
    fi
    if [[ $rc != 1 ]] || ! grep -q "^FAIL $expected" "$dir/log"; then
        tail -5 "$dir/log"
        echo "vk_reactive: the planted fault '$name' was not refused at '$expected' (exit $rc)" >&2
        exit 1
    fi
    echo "vk_reactive: planted fault '$name' refused: $(grep -m1 '^FAIL' "$dir/log")"
    touch "$dir/refused"
}
fault empty   'by hand'  reactive.frag 's/o_reactive = mix(value.x, value.y, least);/o_reactive = 0.0;/'
fault full    'by hand'  reactive.frag 's/o_transparency = mix(value.z, value.w, changed);/o_transparency = 1.0;/'
fault last    'by hand'  gpu_vk.c      's/^    reactive_build(r, g.cmd, x, y, table);/    if (!r->built) reactive_build(r, g.cmd, x, y, table);/'
fault stale   '.*mask'   gpu_vk.c      's/^    reactive_keep(r, g.cmd, /    if (!r->kept) reactive_keep(r, g.cmd, /'
fault buffer  '.*mask'   reactive.frag 's/texelFetch(u_from\[0\], p + pc.place, 0)/texelFetch(u_from[0], p, 0)/'
fault size    'a step .*mask' reactive.frag 's/ivec2 p = ivec2(gl_FragCoord.xy);/ivec2 p = ivec2(gl_FragCoord.xy) \/ 2 * 2;/'
fault record  'by hand'  reactive.frag 's/int kind = min(int(v.a + 0.5), 3);/int kind = v.a > 0.5 ? 1 : 0;/'
fault vector  'edge in depth 1x mask'   reactive.frag 's/ivec2 q = p + ivec2(floor(v.xy + 0.5));/ivec2 q = p;/'
fault around  'a step'   reactive.frag 's/for (int y = -1; y <= 1; y++)/for (int y = 0; y <= 0; y++)/'
fault veil    'random'   reactive.frag 's/^        changed = max(changed, max(thin - veil, veil - thick));//'
fault came    'a step'   reactive.frag 's/^        if (with == .*//'
fault edge    'a step'   reactive.frag 's/^        if (abs(with_now - with) >= 6) changed = 1.0;//'
fault rim     'a step'   reactive.frag 's/^        changed = max(changed, clamp(abs(more).*//'
fault eager   'a step'   reactive.frag 's/abs(with_now - with) >= 6/abs(with_now - with) >= 3/'
fault nothing 'against nothing' reactive.frag 's/^        if (empty > 0 .*//'
fault alone   'against nothing' reactive.frag 's/ && empty + solid == 18//'
fault bare    'against nothing' reactive.frag 's/empty + solid == 18 \&\& most_veil == 0.0) changed/empty + solid == 18) changed/'
fault inner   'by hand'  reactive.frag 's/if (empty > 0 \&\& solid > 0/if (solid > 0/'
fault flat    'edge in depth 1x mask' reactive.frag 's/^        if (pc.deep != 0 .*//'
fault stain   'edge in depth' reactive.frag 's/near > 1.25 \* far/near > far/'
fault moving  'edge in depth' reactive.frag '/pc.deep != 0 \&\& solid/s/ \&\& way < 0.0625//'
fault moved   'fine texture' reactive.frag 's/max(abs(here.xy), abs(past.xy))/abs(here.xy)/'
fault under   'edge in depth' reactive.frag '/pc.deep != 0 \&\& solid/s/ \&\& most_veil == 0.0//'
fault blind   'edge in depth' reactive.frag 's/ \&\& far > 0.0 / /'
fault then    '.*depth' reactive.frag 's/float deep_was = texelFetch(u_from\[5\]/float deep_was = texelFetch(u_from[4]/'
fault finer   'fine texture' reactive.frag 's/^        if (v.a > 1.125 .*//'
fault coarse  'fine texture' prim.frag     's/max(foot.x, foot.y) > 1.01/max(foot.x, foot.y) > 0.99/'
fault across  'fine texture' prim.frag     's/max(foot.x, foot.y) > 1.01/foot.x > 1.01/'
fault every   'by hand'  reactive.frag 's/if (v.a > 1.125 \&\& v.a < 1.375 \&\& solid/if (solid/'
fault lamp    'fine texture' reactive.frag 's/ \&\& max(apart.r, max(apart.g, apart.b)) <= pc.low//'
fault drift   'fine texture' reactive.frag 's/ \&\& way < 0.0625 \&\& max(apart/ \&\& max(apart/'
fault film    'fine texture' reactive.frag '/v.a > 1.125/s/ \&\& most_veil == 0.0//'
fault beside  'fine texture' reactive.frag '/v.a > 1.125/s/ \&\& solid == 18//'
fault quarter 'class'    velocity.c    's/if (out\[4 \* i + 3\] == 1.25f || /if (/'
fault behind  'class'    velocity.c    's/ || out\[4 \* i + 3\] == 2.25f) out/) out/'
fault crack   'against the backdrop' reactive.frag 's/^        if (behind > 0 .*//'
fault scroll  'against the backdrop' reactive.frag '/if (behind > 0/s/ \&\& way < 0.0625//'
fault mist    'against the backdrop' reactive.frag '/if (behind > 0/s/ \&\& most_veil == 0.0//'
fault crowd   'against the backdrop' reactive.frag '/if (behind > 0/s/ \&\& empty + behind + solid == 18//'
fault gone    'against the backdrop' reactive.frag 's/with_now > 0 \&\& with > 0 \&\& empty/solid > 0 \&\& empty/'
fault front   'against the backdrop' gpu_vk.c 's/ \&\& !layers.solid\[box.y0 \/ 256\];/;/'
fault wide    'narrowed' reactive.frag 's/if (pc.narrow != 0.0) {/if (false) {/'
fault lean    'thin kept' reactive.frag 's/if (pc.narrow == 2.0 \&\& core < changed) least = changed;//'
fault ties    'thin kept' reactive.frag 's/if (pc.narrow == 2.0 \&\& core < changed) least = changed;/if (pc.narrow == 2.0 \&\& core <= changed) least = changed;/'
fault thin    '.*mask 1' reactive.frag 's/o_transparency = mix(value.z, value.w, changed);/o_transparency = mix(value.z, value.w, least);/'
fault cover   'line .*reactive_draws == 2'    gpu_vk.c      's/g.batch_semi |= (t->mode \& MODE_SEMI) != 0;/(void)0;/'
fault over    'cover'    prim.frag     's/float(max(change.r, max(change.g, change.b))) \/ 31.0, 1.0) : vec4(0.0);/float(max(change.r, max(change.g, change.b))) \/ 31.0, 1.0) : vec4(0.0, 0.0, 0.0, 1.0);/'
fault fresh   'a step'   gpu_vk.c      's/^    if (fresh) r->kept = 0;//'
fault always  'line'     gpu_vk.c      's/if (g.velocity.image \&\& (inputs_wanted || vk_reactive_requested())) {/if (g.velocity.image) {/'
wait
nocard=0
[[ $(cat build/reactive-right.rc 2>/dev/null || echo 1) == 2 ]] && nocard=1
rc=0
[[ -e build/reactive-right ]] || rc=1
for name in "${names[@]}"; do
    cat "build/reactive-$name/verdict"
    [[ $(cat "build/reactive-$name/rc" 2>/dev/null || echo 1) == 2 ]] && nocard=1
    [[ -e build/reactive-$name/refused ]] || rc=1
done
if (( nocard )); then
    echo "vk_reactive.sh: not tested: this test needs a graphics card (tools/mjs/run.py --gpu) and never draws in software" >&2
    exit 2
fi
if (( rc )); then
    echo "vk_reactive: FAIL (the right build failed, or a planted fault was not refused)" >&2
    exit 1
fi
echo "vk_reactive: ${#names[@]} planted faults refused, on $(sed -n 's/^pc_vkreactive: device //p' build/reactive-right.log)"
