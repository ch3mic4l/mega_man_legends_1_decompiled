#!/usr/bin/env bash
# tools/pc/upscale_play.py in a disposable `run.py --gpu` job: upscale_play.sh PREPARED LANE ...   (a LANE: the arguments
# of one upscale_play.py in one word, like "changes --versions 23"; PREPARED: the MJS job of a finished
# `jitter_play.sh prepare`, whose cards, generator and kit are taken; its revision may be an older one: a card is input, checked by its key).
set -euo pipefail
: "${MJS_JOB_ID:?}"
id='^[0-9]{6}-[0-9]{6}-[0-9a-f]{6}$'
[[ $# -ge 2 && $1 =~ $id ]] || { echo "usage: upscale_play.sh PREPARED LANE ...   (PREPARED: an MJS job id)" >&2; exit 2; }
test "${MJS_GPU:?}" = 1
py=.venv/bin/python
src=/mjs/jobs/$1/work/jitter-cards
[[ -f $src/ready && -d $src/cards && -f $src/generator ]] || { echo "upscale_play.sh: job $1 is no finished \`jitter_play.sh prepare\`" >&2; exit 1; }
[[ $(cat "$src/ready") == *" $1" ]] || { echo "upscale_play.sh: a foreign prepared set at $src" >&2; exit 1; }
shift
mkdir -p build/pc/frame
cp -r "$src/cards" build/pc/frame/
cp "$src/generator" build/pc/generator
export JITTER_KITS="$src/kits"
source tools/pc/jitter_sdk.sh
make all -j4 >build/pc/all.log || { tail -40 build/pc/all.log; exit 1; }
game=src/pc/game/pc_main.c     # weak: `make pc-vk-game` links the game without the probe that has the function
sed -i '/pc_steady_models_pass(ev->pass/a\    { extern void capture_pass(u32) __attribute__((weak)); if (capture_pass) capture_pass(ev->pass); }' "$game"
[[ $(grep -c 'if (capture_pass) capture_pass(ev->pass)' "$game") == 1 ]]
build() {
    make pc-vk-game PC_JOBS=4 >build/pc/"$1".log 2>&1 || { tail -50 build/pc/"$1".log; exit 1; }
    "$py" tools/pc/upscale_play.py --link "build/pc/$1"
}
if [[ " $* " == *" faults "* ]]; then
    # the planted fault of the text rule: every corner is shifted, the text layer's too
    shader=src/pc/gpu/vk/shaders/prim.vert
    sed -i 's/if (a_exact.z > 0.0 \&\& pc.ink == 0)/if (true)/' "$shader"
    [[ $(grep -c 'if (true)' "$shader") == 1 ]]
    build play_shifted
    git checkout -q -- "$shader"
fi
build play_game
# Every argument is one lane: the arguments of one upscale_play.py. The lanes run side by side, each with a hidden screen and a ledger of
# its own (gpu_run.py), and their outputs follow each other in the lanes' order. A lane without both PASS lines fails the job.
lane=0 pids=()
for words in "$@"; do
    lane=$((lane + 1))
    read -ra list <<<"$words"
    "$py" tools/pc/gpu_run.py -- "$py" -u tools/pc/upscale_play.py --out "play-$lane" "${list[@]}" >"build/pc/lane-$lane.log" 2>&1 </dev/null &
    pids+=($!)
done
bad=0
for ((k = 1; k <= lane; k++)); do
    status=0
    wait "${pids[k - 1]}" || status=$?
    echo "==== lane $k: exit $status"
    cat "build/pc/lane-$k.log"
    if [[ $status != 0 ]] || ! grep -q '^upscale-play: PASS' "build/pc/lane-$k.log" || ! grep -q '^gpu-run: PASS' "build/pc/lane-$k.log"; then bad=$((bad + 1)); fi
done
echo "upscale-lanes: $([[ $bad == 0 ]] && echo PASS || echo FAIL) $lane lanes, $bad failed"
[[ $bad == 0 ]]
