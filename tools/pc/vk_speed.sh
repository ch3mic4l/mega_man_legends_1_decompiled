#!/usr/bin/env bash
# V14 developer replay, after make check in a game-data job.
set -euo pipefail
export PC_JOBS=4 LP_NUM_THREADS=4
bash tools/pc/vk_scale.sh captures
sdk=$(.venv/bin/python tools/pc/vk_sdk.py path)
icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
flags=(-std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -DMML_VK -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie
       -Iinclude -Isrc/pc/runtime -Isrc/pc/gpu -Isrc/pc/gpu/vk -Ibuild/pc/vk -isystem "$sdk/include")
cc "${flags[@]}" -DVK_COST_RECORD -include tests/vk_cost.h -c src/pc/gpu/vk/gpu_vk.c -o build/cost.o
cc "${flags[@]}" tests/vk_speed.c build/cost.o build/pc/libpcrt.a -T src/pc/runtime/arena.ld -lm -o build/pc/pc_vkspeed
VK_ICD_FILENAMES="$icd" VK_DRIVER_FILES="$icd" build/pc/pc_vkspeed
if compgen -G '/dev/dri/renderD*' >/dev/null || [[ -e /dev/nvidia0 ]]; then
    build/pc/pc_vkspeed
else
    echo "V14 no GPU device exposed"
fi
ls /usr/share/vulkan/explicit_layer.d || true
