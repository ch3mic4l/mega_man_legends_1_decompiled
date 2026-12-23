#!/usr/bin/env bash
# V14 developer replay, after make check in a game-data job.
set -euo pipefail
export PC_JOBS=4 LP_NUM_THREADS=4
bash tools/pc/vk_scale.sh captures
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
flags=(-std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie
       -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include")
src=src/pc/gpu/vk/gpu_vk.c
git show "e25663ef040d770ec6748af1f155cc0b9f284d34:$src" >build/v14-base.c
compile() {
    cc "${flags[@]}" -DVK_COST_RECORD -include tests/vk_cost.h -c "$1" -o build/cost.o
    cc "${flags[@]}" tests/vk_speed.c build/cost.o build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o "build/$2"
}
compile build/v14-base.c v14-base
compile "$src" v14-tip
# Only fd 3 carries pixels. Keep stdout (including validation output) out of it.
twins() {
    local rc=0
    build/v14-base base 3>&1 >build/v14-before.log |
        build/v14-tip tip 3<&0 >build/v14-after.log || rc=$?
    cat build/v14-before.log build/v14-after.log
    return "$rc"
}
controls() {
    local rc=0
    sed "$2" "$src" >build/v14-fault.c
    compile build/v14-fault.c v14-fault
    build/v14-fault probe >build/v14-fault.log 2>&1 || rc=$?
    cat build/v14-fault.log
    test "$rc" = 1
    grep -Fq "$3" build/v14-fault.log
    echo "V14 caught $1"
}
software() (
    export VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd" LP_NUM_THREADS=2
    build/v14-tip probe
    controls sample '/vkCmdCopyImage(g.cmd, g.stage,/s/vkCmdCopyImage/if (c[0].extent.width >= 1024) vkCmdCopyImage/' 'frame[128*80+68]==31'
    controls blend '/vkCmdCopyImage(g.cmd, g.rt,/s/vkCmdCopyImage/if (c[0].extent.width >= 1024) vkCmdCopyImage/' 'frame[124*80+64]==0x3ff'
    controls mask 's/if (reads && dirty_touch(box))/if (reads \&\& !g.mask_check \&\& dirty_touch(box))/' 'frame[128*80+64]==0x801f'
    controls count '/g.stats.tex_syncs++/a\    cost.copies++;' 'cost.copies==6'
    if V14_SHORT_DRAW=1 build/v14-tip tip 3</dev/null >build/v14-draw.log 2>&1; then exit 1; fi
    grep -F 'gpu_vk_gp0(draw,sizeof(draw)/sizeof(*draw)-truncate)==3' build/v14-draw.log
    if V14_BAD_PIXEL=1 twins >build/v14-bad.log 2>&1; then exit 1; fi
    grep -F 'V14 mismatch seed14ad3731 scene 1 N=1 scaled pixel 5183' build/v14-bad.log
    if build/v14-tip tip 3</dev/null >build/v14-short.log 2>&1; then exit 1; fi
    grep -F 'fread(expected' build/v14-short.log
    twins
    echo 'V14 BASE twins PASS'
)
validate() (
    # Noble amd64, checksum from packages.ubuntu.com/noble/amd64/vulkan-validationlayers/download
    local deb=vulkan-validationlayers_1.3.275.0-1_amd64.deb
    .venv/bin/python -c 'import sys,urllib.request; urllib.request.urlretrieve("https://archive.ubuntu.com/ubuntu/pool/universe/v/vulkan-validationlayers/"+sys.argv[1],"build/layer.deb")' "$deb"
    echo '3f5e9b53fbaabe32d770d3608912c04a33b8683385df9a5472fe062c16850746  build/layer.deb' | sha256sum -c -
    dpkg-deb -x build/layer.deb build/v14-layer
    export VK_LAYER_PATH="$PWD/build/v14-layer/usr/share/vulkan/explicit_layer.d"
    export LD_LIBRARY_PATH="$PWD/build/v14-layer/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
    export VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd" LP_NUM_THREADS=2
    export VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
    export VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT
    # Cover the replacement dependency from the render pass to snapshot reads.
    sed '/prepare_images(SOURCE, DEST,/d' "$src" >build/v14-fault.c
    compile build/v14-fault.c v14-fault
    build/v14-fault probe >build/v14-raw.log 2>&1 || true
    grep -m1 'SYNC-HAZARD-READ-AFTER-WRITE' build/v14-raw.log
    # A duplicate transfer write must be diagnosed even though the pixels agree.
    sed '/vkCmdCopyImage(g.cmd, g.rt,/p' "$src" >build/v14-fault.c
    compile build/v14-fault.c v14-fault
    build/v14-fault probe >build/v14-sync.log 2>&1 || true
    grep -m1 'SYNC-HAZARD-WRITE-AFTER-WRITE' build/v14-sync.log
    unset VK_INSTANCE_LAYERS VK_LAYER_ENABLES
    build/v14-base base 3>&1 >build/v14-reference.log |
        VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation VK_LAYER_ENABLES=VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT \
        build/v14-tip tip 3<&0 >build/v14-validation.log 2>&1 || { tail -40 build/v14-validation.log; exit 1; }
    if grep -v '^V14 ' build/v14-validation.log; then exit 1; fi
    echo 'V14 sync validation PASS'
)
software
if compgen -G '/dev/dri/renderD*' >/dev/null || [[ -e /dev/nvidia0 ]]; then
    V14_GPU=1 twins
else
    echo "V14 no GPU device exposed"
fi
validate
