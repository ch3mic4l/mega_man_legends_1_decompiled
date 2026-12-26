#!/usr/bin/env bash
# In a disposable MJS game-data checkout only, after `make all`. Builds the game twice with the capture at the pass boundary
# (tests/vk_velocity_capture.h): BASE (the revision $1: the tip's changes to src, include and the build's configuration
# taken back out) and the tip. Then tools/pc/velocity_play.py with the other arguments. With `weapons` or `special` among them each game is
# linked once more with tests/velocity_weapons_probe.c (base_weapons, tip_weapons).
set -euo pipefail
: "${MJS_JOB_ID:?}"
base=$1
shift
git cat-file -e "$base^{commit}" 2>/dev/null || git fetch -q origin "$base"
mkdir -p build/pc
patch_file=build/pc/tip.patch
git diff "$base" HEAD -- src include tools/pc/configure_pc.py > "$patch_file"
test -s "$patch_file"
make pc-vk-sdk PC_JOBS=4
if [[ -z ${MML_CARD:-} ]]; then
    icd=$(.venv/bin/python tools/pc/vk_sdk.py swdriver)
    export VK_DRIVER_FILES="$icd" VK_ICD_FILENAMES="$icd" LP_NUM_THREADS=4
fi
gpu=src/pc/gpu/vk/gpu_vk.c
instrument() {
    sed -i '/pc_steady_models_pass(ev->pass/a\    { extern void capture_pass(u32); capture_pass(ev->pass); }' src/pc/game/pc_main.c
    grep -q 'capture_pass(ev->pass)' src/pc/game/pc_main.c
    # the box of every semi-transparent primitive goes to the capture: where the colour is a mix, the vectors are not tried on it
    sed -i 's|^    if (reads \&\& n == 4) {$|    if (t->mode \& MODE_SEMI) { extern void capture_semi(s32, s32, s32, s32); capture_semi(box.x0, box.y0, box.x1, box.y1); }\n&|' "$gpu"
    test "$(grep -c 'capture_semi(box.x0' "$gpu")" = 1
    echo "$1" >> "$gpu"
    echo '#include "../../../../tests/vk_velocity_capture.h"' >> "$gpu"
}
# BASE: every file of the three places as it was there
patch -R -p1 --no-backup-if-mismatch < "$patch_file"
test ! -e src/pc/gpu/vk/velocity.c
test ! -e src/pc/features/interp/motion.c
instrument ''
make pc-vk-game PC_JOBS=4
cp build/pc/pc_game build/pc/base_game
weapons() {
    if [[ " $* " == *" weapons "* || " $* " == *" special "* ]]; then .venv/bin/python tools/pc/velocity_play.py --link "build/pc/$1_weapons"; fi
}
weapons base "$@"
# the tip again
sed -i '/capture_pass(ev->pass)/d' src/pc/game/pc_main.c
sed -i '/capture_semi(box.x0/d' "$gpu"
sed -i '$d' "$gpu"
sed -i '$d' "$gpu"
patch -p1 --no-backup-if-mismatch < "$patch_file"
git diff --quiet HEAD -- src include tools/pc/configure_pc.py
instrument '#define CAPTURE_VELOCITY'
make pc-vk-game PC_JOBS=4
cp build/pc/pc_game build/pc/tip_game
weapons tip "$@"
cmp -s build/pc/base_game build/pc/tip_game && { echo "velocity_play: the two builds are one" >&2; exit 1; }
.venv/bin/python -u tools/pc/velocity_play.py "$@"
