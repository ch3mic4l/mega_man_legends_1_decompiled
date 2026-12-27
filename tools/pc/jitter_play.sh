#!/usr/bin/env bash
# In disposable MJS clones. The producer needs no renderer.
set -euo pipefail
: "${MJS_JOB_ID:?}"
py=.venv/bin/python
rev=$(git rev-parse HEAD)
if [[ ${1:-} == prepare ]]; then
    dest="${GAME_WORK:?}/jitter-cards"
    mkdir -p "$dest"
    make all -j4 >"$dest/build.log" || { tail -40 "$dest/build.log"; exit 1; }
    "$py" tools/pc/functest_mjs.py --prepare-checkout
    "$py" tools/pc/configure_pc.py
    ninja -f build/pc/build.ninja -j4 build/pc/pc_game >>"$dest/build.log" || { tail -40 "$dest/build.log"; exit 1; }
    "$py" -u tools/pc/jitter_play.py prepare
    cp -r build/pc/frame/cards "$dest/"
    cp build/pc/pc_game "$dest/generator"
    echo "$rev $MJS_JOB_ID" >"$dest/ready"
    exit 0
fi
if [[ ${1:-} == window ]]; then
    test "${MJS_GPU:?}" = 1
    prior=3065923ca9b4c6127abafd5ba8fe6be1b0a491ba
    # Only the reviewed replay probes may differ outside docs.
    probes=(tests/vk_jitter_capture.h tools/pc/jitter_play.py tools/pc/jitter_play.sh)
    dependencies() {
        git diff --quiet "$prior" "$1" -- . ':!docs' "${probes[@]/#/:!}"
    }
    dependencies HEAD || {
        echo "jitter_play.sh window: this tree differs from $prior outside docs and the three probes; the mode is for the tree of 89110e961d only, a later tree runs the full jitter_play.sh" >&2
        exit 1
    }
    if dependencies "$prior^"; then exit 1; else test "$?" = 1; fi
    echo "planted: changed velocity_play.py refused"
    pins=$(git rev-parse "${probes[@]/#/HEAD:}")
    expected=$(sed -n '/^<!-- jitter probes$/,/^-->$/p' docs/design-2.0/upscalers-plan.md)
    [[ $expected == $'<!-- jitter probes\n'"$pins"$'\n-->' ]]
    before=$(git rev-parse "${probes[@]/#/$prior:}")
    [[ $expected != $'<!-- jitter probes\n'"$before"$'\n-->' ]]
    echo "planted: previous probes refused"
    export J_REV="$rev"
elif [[ ${1:-} == resume ]]; then
    test "${MJS_GPU:?}" = 1
    [[ $2 =~ ^[0-9]{6}-[0-9]{6}-[0-9a-f]{6}$ ]]
    src=/mjs/jobs/$2/work/jitter-cards
    [[ $(cat "$src/ready") == "$rev $2" ]]
    mkdir -p build/pc/frame
    cp -r "$src/cards" build/pc/frame/
    cp "$src/generator" build/pc/generator
    "$py" -u tools/pc/jitter_play.py verify
    export J_REV="$rev"
fi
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
if [[ -z ${J_REV:-} ]]; then
git cat-file -e "$base^{commit}" 2>/dev/null || git fetch -q origin "$base"
fi
mkdir -p build/pc
make all -j4 >build/pc/all.log || { tail -40 build/pc/all.log; exit 1; }
gpu=src/pc/gpu/vk/gpu_vk.c
game=src/pc/game/pc_main.c
if [[ -z ${J_REV:-} ]]; then
# the sources and the list the build takes its files from (a shader the base has not: the base is built from its own list)
built=(src tools/pc/configure_pc.py)
git diff "$base" HEAD -- "${built[@]}" >build/pc/tip.patch
test -s build/pc/tip.patch
fi
build() {
    sed -i '/pc_steady_models_pass(ev->pass/a\    { extern void capture_pass(u32); capture_pass(ev->pass); }' "$game"
    sed -i '/^static void draw_batch(u32 n) {/i static unsigned long long jitter_draws;
        /vkCmdDraw(/i\        jitter_draws++;
    ' "$gpu"
    grep -q 'capture_pass(ev->pass)' "$game"
    grep -q 'jitter_draws++' "$gpu"
    if [[ $1 == tip ]]; then
        # The renderer's own line for every image set it makes, in every mode's tip (the full run too: m7-reactive20afix1 review,
        # finding 1): jitter_play.py holds the views' count against these lines (rebuilds).
        sed -i '/^static int rebuild(.* {$/a\    printf("image-rebuild move=%d presenter=%d from=%u scale=%u\\n",move,onto!=NULL,generation,scale);' "$gpu"
        [[ $(grep -c 'printf("image-rebuild move=' "$gpu") == 1 ]] || { echo "jitter_play.sh: the renderer's rebuild has no trace line, or more than one" >&2; exit 1; }
    fi
    if [[ $1 == tip && ${J_REV:-} ]]; then
        # Only the continuation. Observe the focus transitions after SDL dispatch.
        sed -i '/v->unfocused = [01];/a\            printf("focus-event %d\\n", v->unfocused);' src/pc/sdl/video.c
        # Live text over the ruin, using the game font, draw mode and OT.
        sed -i '/^void Debug_draw_text(void) {/a\    extern int jitter_caption;\n    if (jitter_caption) Debug_text_append(128 | (96 << 9), (const u8 *)"STAGE 01");' src/main/world_draw.c
        sed -i '/^    addPrim(order_entry, draw_mode);/i\    if (jitter_caption) {\n        TILE *bg = PS1_P(TILE, PRIM_PTR);\n        PRIM_PTR = PS1_A(bg + 1);\n        setTile(bg);\n        bg->x0 = 126; bg->y0 = 94; bg->w = 68; bg->h = 12;\n        bg->r0 = bg->g0 = bg->b0 = 24;\n        addPrim(order_entry, bg);\n    }' src/main/world_draw.c
        echo '#define JITTER_RESUME' >> "$gpu"
    fi
    echo "$2" >> "$gpu"
    echo '#include "../../../../tests/vk_jitter_capture.h"' >> "$gpu"
    make pc-vk-game PC_JOBS=4 >build/pc/"$1".log || { tail -50 build/pc/"$1".log; exit 1; }
    cp build/pc/pc_game "build/pc/${1}_game"
    # the program that was built says the line (the tip) or does not (the base, whose pictures are the reference)
    traced=0
    grep -aq 'image-rebuild move=%d presenter=%d' "build/pc/${1}_game" && traced=1
    [[ $traced == $([[ $1 == tip ]] && echo 1 || echo 0) ]] || { echo "jitter_play.sh: the $1 program: rebuild trace $traced" >&2; exit 1; }
}
if [[ -z ${J_REV:-} ]]; then
patch -R -p1 --no-backup-if-mismatch <build/pc/tip.patch
build base ''
sed -i '/capture_pass(ev->pass)/d' "$game"
sed -i '/jitter_draws/d' "$gpu"
sed -i '$d' "$gpu"
sed -i '$d' "$gpu"
patch -p1 --no-backup-if-mismatch <build/pc/tip.patch
git diff --quiet HEAD -- "${built[@]}"
fi
build tip '#define JITTER_TIP'
if [[ ${1:-} == window ]]; then
    exec "$py" tools/pc/gpu_run.py -- "$py" -u tools/pc/jitter_play.py window
fi
"$py" tools/pc/velocity_play.py --link build/pc/tip_weapons
if [[ ${1:-} == compile-only ]]; then exit 0; fi
if [[ ${1:-} == resume ]]; then
    exec "$py" tools/pc/gpu_run.py -- "$py" -u tools/pc/jitter_play.py resume
fi
make pc-fsr-jitter-replay
"$py" tools/pc/gpu_run.py -- "$py" -u tools/pc/jitter_play.py
