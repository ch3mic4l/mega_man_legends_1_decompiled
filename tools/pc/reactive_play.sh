#!/usr/bin/env bash
# In a disposable MJS --gpu checkout: the game of BASE and of the tip with a capture at the pass boundary
# (tests/vk_reactive_capture.h), then tools/pc/reactive_play.py on the card. `compile-only` stops after the builds (a farm job);
# `cpu --stretch ...` replays one stretch on the CPU driver in a job without a card (shown, no verdict on a group).
set -euo pipefail
: "${MJS_JOB_ID:?}"
py=.venv/bin/python
jobs=${MJS_CPUS:-4}
base=265ee73d3db13364d4e1b242c9e6b0637ab7d6fb
store=/mjs/runs/mml-gamedata
restore() {     # restore TOOL: its kept kit from the job's folder or the store
    local name
    name=$("$py" "$1" kept-name)
    for place in "$GAME_WORK" "$store"; do
        if [[ -d $place/$name ]]; then "$py" "$1" restore "$place/$name"; return; fi
    done
    return 1
}
restore tools/pc/vk_sdk.py || make pc-vk-sdk PC_JOBS="$jobs"
restore tools/pc/fsr_kept.py || {
    PYTHONPATH=tools/pc "$py" -c 'import fsr_kept as f, sys, pathlib; f.build(pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), f.this_identity(), int(sys.argv[3]))' \
        "$("$py" tools/pc/fsr_sdk.py path)" "$("$py" tools/pc/vk_sdk.py path)" "$jobs"
    "$py" tools/pc/fsr_sdk.py check --target linux
}
export MML_VK=1 MML_FSR=1
git cat-file -e "$base^{commit}" 2>/dev/null || git fetch -q origin "$base"
mkdir -p build/pc
make all -j"$jobs" >build/pc/all.log || { tail -40 build/pc/all.log; exit 1; }
git diff "$base" HEAD -- src include tools/pc/configure_pc.py >build/pc/tip.patch
test -s build/pc/tip.patch
build() {       # build NAME DEFINE: every vkCmdDraw counted, the capture called once a pass
    local file
    for file in src/pc/gpu/vk/*.c; do
        sed -i -E 's/\bvkCmdDraw\(/++rv_draws, vkCmdDraw(/' "$file"
        if grep -q '++rv_draws' "$file"; then sed -i '1i extern unsigned long long rv_draws;' "$file"; fi
    done
    grep -q '++rv_draws' src/pc/gpu/vk/gpu_vk.c
    sed -i '/pc_steady_models_pass(ev->pass/a\    { extern void capture_pass(u32); capture_pass(ev->pass); }' src/pc/game/pc_main.c
    grep -q 'capture_pass(ev->pass)' src/pc/game/pc_main.c
    printf '%s\nunsigned long long rv_draws;\n#include "../../../../tests/vk_reactive_capture.h"\n' "$2" >>src/pc/gpu/vk/gpu_vk.c
    make pc-vk-game PC_JOBS="$jobs" >"build/pc/$1.log" 2>&1 || { tail -50 "build/pc/$1.log"; exit 1; }
    cp build/pc/pc_game "build/pc/${1}_game"
    "$py" tools/pc/velocity_play.py --link "build/pc/${1}_weapons"
}
patch -R -p1 --no-backup-if-mismatch <build/pc/tip.patch
test ! -e src/pc/gpu/vk/reactive.c
build base ''
git checkout -q HEAD -- src include tools/pc/configure_pc.py
git diff --quiet HEAD -- src include tools/pc/configure_pc.py
build tip '#define REACTIVE_TIP'
if cmp -s build/pc/base_game build/pc/tip_game; then echo "reactive_play: the two builds are one" >&2; exit 1; fi
# the upscaling program without the capture: the renderer's objects from the committed sources again
git checkout -q HEAD -- src
ninja -f build/pc/build.ninja -j"$jobs" build/pc/libpcrt.a build/pc/fsr/libmml_ffx_fsr_vk.a >build/pc/clean.log || { tail -40 build/pc/clean.log; exit 1; }
make pc-fsr-reactive
if [[ ${1:-} == compile-only ]]; then exit 0; fi
if [[ ${1:-} == cpu ]]; then    # cpu --stretch GROUP effect|figure FIRST LAST: that stretch alone on the CPU driver, in a job without a card
    shift
    [[ ${1:-} == --stretch ]] || { echo "reactive_play: cpu takes --stretch GROUP effect|figure FIRST LAST only" >&2; exit 1; }
    icd=$("$py" tools/pc/vk_sdk.py swdriver)
    export VK_DRIVER_FILES="$icd" VK_ICD_FILENAMES="$icd" LP_NUM_THREADS="$jobs"
    exec "$py" -u tools/pc/reactive_play.py "$@"
fi
test "${MJS_GPU:?}" = 1
"$py" tools/pc/gpu_run.py -- "$py" -u tools/pc/reactive_play.py "$@"
