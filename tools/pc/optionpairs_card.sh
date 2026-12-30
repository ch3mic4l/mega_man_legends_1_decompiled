#!/bin/bash
# The options together on a graphics card: the one job of docs/commands/pc.md, "Options together" (m7-pairsdist20afix1). Only inside a
# `tools/mjs/run.py --gpu` job: every run goes through tools/pc/gpu_run.py, on its hidden screen.
#
#   tools/pc/optionpairs_card.sh ROWS
#
# ROWS: how many rows of the list hold the High resolution renderer alone or with its own options only (Resolution, Smooth edges, Steady
# models, FSR 2.3 and 3.1 with their quality), counted by the caller from `--list`; another number here stops the job before a run.
#   1a, 1b  the controls: full screen with the renderer, one run at a time and two side by side
#   2       the ROWS rows, over the route `door`
# Each step ends with a line `NAME EXIT N`, N the status of the step's own command (124: cut at its time limit), not of the filter behind it
# or of the tidying after it. A red control ends the job: what comes after it would say nothing of the rows. The script's status is the first
# red step's, 0 when all were green. A row of several options that also holds play options is no step: `door` has no moment at which a
# play option is used, and the tool rightly fails such a row there as not shown (run its `graphics.` part here, the whole row in software).
set -u -o pipefail
ROWS=${1:?usage: optionpairs_card.sh ROWS}
MAKE=${OPTIONPAIRS_CARD_MAKE:-make}                 # the tests put a stand-in here
CARD=(.venv/bin/python tools/pc/gpu_run.py --screen 1024x768 --window-manager)
if [ -n "${OPTIONPAIRS_CARD_RUN:-}" ]; then CARD=($OPTIONPAIRS_CARD_RUN); else bash tools/pc/card_play.sh --preflight || exit $?; fi
# The limits of the steps 1a, 1b, 2. Measured on the slower card (RTX 2080, MJS 261226-133333-7483f2, over `door`): the memory card is made in
# 82 s, a run without the renderer takes 20 to 28 s and one with it 87 to 153 s. 1a is the card and five runs one after the other (the row,
# its two options alone, everything off twice): about 390 s. Before it, every step asks the program which values can be used, one start for each
# question. With 300 s the first job of this script was cut in 1a while a run still went (MJS 261227-123316-60ea0e), and with 600 s one that also
# worked out all the pairs, which rows named by --only no longer do (MJS 261230-031959-7c2386). 2: with FSR 2.3 and 3.1 the list holds 29 such
# rows (MJS 261230-015808-2f78d2), and the smaller rows they are compared with run too: some 45 runs of about 100 s, four at a time. The build
# and the list (722 s in 261230-031959-7c2386) and the three limits stay inside the job's 95 minutes.
LIMITS=(${OPTIONPAIRS_CARD_SECONDS:-900 600 2700})
OWN='(graphics\.(renderer|resolution|smooth_edges|steady_models|upscaler_quality)=[a-z0-9]+|graphics\.upscaler=fsr[23]\.[0-9])'

prepare() {     # NAME FILE COMMAND...: a step that judges no run, its output in FILE
    local name=$1 file=$2 status
    shift 2
    "$@" > "$file" 2>&1
    status=$?
    echo "$name EXIT $status"
    if [ "$status" != 0 ]; then
        tail -n 20 "$file" | cut -c1-600
        exit "$status"
    fi
}

step() {        # NAME SECONDS COMMAND...
    local name=$1 limit=$2 status
    shift 2
    echo "=== $name"
    timeout -k 10 "$limit" "$@" 2>&1 | { grep --line-buffered -E '^optionpairs: (ran|ok|FAIL|PASS|  )|^gpu-run:' || true; } | cut -c1-600
    status=${PIPESTATUS[0]}
    rm -rf build/pc/optionpairs/run-*
    echo "$name EXIT $status"
    return "$status"
}

prepare BUILD build.txt "$MAKE" -j4
prepare SDK sdk.txt "$MAKE" pc-vk-sdk pc-fsr-sdk
# Which FSR versions can be used is the card's own answer (pc_option_probe).
prepare LIST list.txt "$MAKE" pc-options-test VK=1 OPTIONS_ARGS=--list    # it only asks the program, on the card: gpu_run.py --asked-only
alone=$(sed -n -E 's/^optionpairs: row [0-9]+: //p' list.txt | grep -E "^($OWN)( $OWN)*\$" | grep -E '(^| )graphics\.renderer=high( |$)' | tr ' ' ',' | tr '\n' ' ')
count=$(echo $alone | wc -w)
echo "ROWS $count: $alone"
if [ "$count" != "$ROWS" ]; then
    echo "ROWS EXIT 2: $count rows of the list hold the renderer with its own options only, not $ROWS"
    exit 2
fi
red=graphics.display=fullscreen,graphics.renderer=high
step "1a the control, one run at a time" "${LIMITS[0]}" "${CARD[@]}" -- "$MAKE" pc-options-test VK=1 "OPTIONS_ARGS=--jobs 1 --routes door --only $red" || exit $?
step "1b the control, two runs side by side" "${LIMITS[1]}" "${CARD[@]}" -- "$MAKE" pc-options-test VK=1 "OPTIONS_ARGS=--jobs 2 --routes door --only $red" || exit $?
step "2 the $ROWS rows of the renderer and its own options" "${LIMITS[2]}" "${CARD[@]}" -- "$MAKE" pc-options-test VK=1 "OPTIONS_ARGS=--jobs 4 --routes door --only ${alone% }" || exit $?
echo "CARD EXIT 0"
