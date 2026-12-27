#!/usr/bin/env bash
# Disposable GPU checkout. Compare BASE and off, then drive the temporal input API.
set -euo pipefail
if [[ ${1:-} == compile-only ]]; then
    : "${MJS_JOB_ID:?}"
    py=.venv/bin/python
    "$py" tools/pc/vk_sdk.py restore "$GAME_WORK/$("$py" tools/pc/vk_sdk.py kept-name)"
    export MML_VK=1
else
    test "${MJS_GPU:?}" = 1
    source tools/pc/jitter_sdk.sh
fi
base=265ee73d3db13364d4e1b242c9e6b0637ab7d6fb
git cat-file -e "$base^{commit}" 2>/dev/null || git fetch -q origin "$base"
mkdir -p build/pc
make all -j4 >build/pc/all.log || { tail -40 build/pc/all.log; exit 1; }
gpu=src/pc/gpu/vk/gpu_vk.c
game=src/pc/game/pc_main.c
git diff "$base" HEAD -- src >build/pc/tip.patch
test -s build/pc/tip.patch
build() {
    sed -i '/pc_steady_models_pass(ev->pass/a\    { extern void capture_pass(u32); capture_pass(ev->pass); }' "$game"
    sed -i '/^static void draw_batch(u32 n) {/i static unsigned long long jitter_draws;
        /vkCmdDraw(/i\        jitter_draws++;
    ' "$gpu"
    grep -q 'capture_pass(ev->pass)' "$game"
    grep -q 'jitter_draws++' "$gpu"
    echo "$2" >> "$gpu"
    echo '#include "../../../../tests/vk_jitter_capture.h"' >> "$gpu"
    make pc-vk-game PC_JOBS=4 >build/pc/"$1".log || { tail -50 build/pc/"$1".log; exit 1; }
    cp build/pc/pc_game "build/pc/${1}_game"
}
patch -R -p1 --no-backup-if-mismatch <build/pc/tip.patch
build base ''
sed -i '/capture_pass(ev->pass)/d' "$game"
sed -i '/jitter_draws/d' "$gpu"
sed -i '$d' "$gpu"
sed -i '$d' "$gpu"
patch -p1 --no-backup-if-mismatch <build/pc/tip.patch
git diff --quiet HEAD -- src
build tip '#define JITTER_TIP'
"$py" tools/pc/velocity_play.py --link build/pc/tip_weapons
if [[ ${1:-} == compile-only ]]; then exit 0; fi
make pc-fsr-jitter-replay
"$py" tools/pc/gpu_run.py -- "$py" -u tools/pc/jitter_play.py
