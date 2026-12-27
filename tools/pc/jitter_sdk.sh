# Sourced only in the MJS checkout.
set -euo pipefail
: "${MJS_JOB_ID:?}"
py=.venv/bin/python
vkname=$($py tools/pc/vk_sdk.py kept-name)
fsrname=$($py tools/pc/fsr_kept.py kept-name)
store=/mjs/runs/mml-gamedata
if [[ -d "$GAME_WORK/$vkname" ]]; then
    "$py" tools/pc/vk_sdk.py restore "$GAME_WORK/$vkname"
elif [[ -d "$store/$vkname" ]]; then
    "$py" tools/pc/vk_sdk.py restore "$store/$vkname"
else
    make pc-vk-sdk PC_JOBS=4
fi
if [[ -d "$store/$fsrname" ]]; then
    "$py" tools/pc/fsr_kept.py restore "$store/$fsrname"
else
    make pc-fsr-sdk PC_JOBS=4
fi
export MML_VK=1 MML_FSR=1
compile_replay() {
    local sdk vk kit
    sdk=$("$py" tools/pc/fsr_sdk.py path)
    vk=$("$py" tools/pc/vk_sdk.py path)
    kit="$sdk/src/kit/Kits/FidelityFX"
    g++ -std=c++20 -DVERSION_PC -DMML_VK -D_Static_assert=static_assert \
        -D'__declspec(x)=' -Wno-literal-suffix -Iinclude -Isrc/pc/gpu/vk -I"$vk/include" -I"$kit/api/include" \
        -I"$kit/upscalers/include" -O2 -Isrc/pc/features/upscale -no-pie tools/pc/jitter_replay.cpp \
        -Wl,--start-group build/pc/libpcrt.a build/pc/fsr/libmml_ffx_fsr_vk.a -Wl,--end-group \
        -ldl -pthread -o build/pc/pc_jitter_replay
}
