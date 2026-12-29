#!/usr/bin/env bash
# In a disposable MJS game-data checkout only. Instrument the pass boundary.
set -euo pipefail
if [[ ${1:-} != --card-play-child ]]; then
    exec bash tools/pc/card_play.sh bash "$0" --card-play-child "$@"
fi
shift
bash tools/pc/card_play.sh --require-wrapper
: "${MJS_JOB_ID:?}"
make pc-vk-sdk PC_JOBS=4
sed -i '/pc_steady_models_pass(ev->pass/a\    { extern void capture_pass(u32); capture_pass(ev->pass); }' src/pc/game/pc_main.c
gpu=src/pc/gpu/vk/gpu_vk.c
echo '#include "../../../../tests/vk_depth_capture.h"' >> "$gpu"
make pc-vk-game PC_JOBS=4
# A second binary labels EVERY polygon by its GP0 opcode (a sprite-shaped one 64 higher),
# independently of the corner recorder. No change to its geometry.
cp build/pc/pc_game build/pc/normal
sed -i '/if (g.depth.image && !have_exact && g.exact_n == nv)/i\    for (i=0;i<nv;++i) { exact[i].depth=(float)(c + (t.flags \& FLAG_SPRITE ? 64 : 0)); } t.first=v; t.depth_only=exact;' "$gpu"
sed -i 's/if (g.depth.image && !have_exact && g.exact_n == nv)/if (0)/' "$gpu"
ninja -f build/pc/build.ninja -j4 build/pc/pc_game
.venv/bin/python -u tools/pc/depth_play.py "$@"
