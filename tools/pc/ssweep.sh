#!/bin/bash
# ssweep.sh N [FRAMES] [TIMEOUT_S] : the forged-card sweep of stage N. New Game, a card saved at pass 8000 as stage N (entry ENTRY_FOR_N below), then Continue
# Continue runs for FRAMES passes (default 20000). Both runs use TIMEOUT_S (default 120 s). Below 60 s it limits time without pass progress,
# with a total cap of five times that interval. At 60 s or more it limits total wall time per run.
# Prints one line "stage N: pc-game: exited ... / stopped ... / FAIL ..." (Continue output in $SSWEEP_OUT/ssN.out).
# The entry of the save is the one a card made in the game for that stage has: --save-entry 0 for stage 18 (its entry table, D_80108410 of st12, has one word,
# and the New Game path's entry 1 indexes past it: docs/hard/hard-m7-sweep72.md); every other stage keeps the live entry. docs/commands.md has the row.
# SSWEEP_SPAWN=auto|K (m7-stagecard1, docs/pc-stagecards.md): the card starts at a spawn point of stage N instead (`tools/pc/stage_spawns.py args N auto|K`: its
# area as --save-entry and its point as --save-pos), the Continue run logs the player's state line every 250 passes ($OUT/ssN.jev), dumps the picture
# at 39/40 of FRAMES (pass 19,500 of 20,000: $OUT/ssN.png; game output, never committed; $OUT must be under build/ in this mode) and the line ends with
# `stage_spawns.py verdict`'s (STANDS / FALLS / NOT IN PLAY). Unset: the old forged card (stage 0's position).
# SSWEEP_CONTINUE_ENV="NAME=VALUE ..." (m7-shadowscope20a): extra environment words for the Continue run only, not for the card generation (a census
# hook that writes one table a run, PC_CLASSCENSUS_DIR / PC_FBCENSUS_DIR, would otherwise write the generation's table too). No spaces in a value.
set -u
cd "$(dirname "$0")/../.."
N=$1
FRAMES=${2:-20000}
TIMEOUT=${3:-120}
OUT=${SSWEEP_OUT:-build/pc/rt}
mkdir -p "$OUT"
case $N in
    18) ENTRY=(--save-entry 0) ;;
    *) ENTRY=() ;;
esac
JEV=()
if [ -n "${SSWEEP_SPAWN:-}" ]; then
    if ! SPAWN=$(.venv/bin/python tools/pc/stage_spawns.py args "$N" "$SSWEEP_SPAWN" 2>&1); then
        echo "stage $N: pc-game: FAIL: no spawn candidate $SSWEEP_SPAWN: $SPAWN"
        exit 0
    fi
    read -r -a ENTRY <<< "$SPAWN"
    rm -f "$OUT/ss$N.jev"
    rm -f "$OUT/ss$N.png"
    JEV=(-- --no-audio --jev-log "$OUT/ss$N.jev" --jev-step 250 --dump-at "pass:$((FRAMES - FRAMES / 40))" "$OUT/ss$N.png")
fi
rm -f "build/pc/cards/up61s$N.mcd" "build/pc/cards/up61s$N.mcd.lock"
# the card generation: its output is kept in $OUT/ssN.gen.out, it gets the sweep's timeout, and the Continue run starts only when it exited 0 and the
# card was saved (a timeout, a setup error or a failed save would otherwise sweep an absent card and the frame limit would say nothing about stage N)
nice .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --log "build/pc/rt/ssc$N.log" --frames 10000 --save-at pass:8000 0 --save-card "up61s$N.mcd" --save-stage "$N" "${ENTRY[@]}" --timeout "$TIMEOUT" > "$OUT/ss$N.gen.out" 2>&1
GEN=$?
if [ "$GEN" != 0 ] || [ ! -s "build/pc/cards/up61s$N.mcd" ] || ! grep -aq 'pc_game: saved .* result 0' "build/pc/rt/ssc$N.log"; then
    echo "stage $N: pc-game: FAIL: card generation (status $GEN, card $([ -s "build/pc/cards/up61s$N.mcd" ] && echo saved || echo absent)): $(grep -a 'pc-game:' "$OUT/ss$N.gen.out" | head -1)"
    exit 0
fi
read -r -a CONT_ENV <<< "${SSWEEP_CONTINUE_ENV:-}"
env "${CONT_ENV[@]}" nice .venv/bin/python tools/pc/game_run.py --card1 "build/pc/cards/up61s$N.mcd" --card1-scratch --press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS --press cd:9+1300 CROSS --press cd:9+1500 CROSS --log "build/pc/rt/ss$N.log" --frames "$FRAMES" --timeout "$TIMEOUT" "${JEV[@]}" > "$OUT/ss$N.out" 2>&1
LINE="stage $N: $(grep -a 'pc-game: \(exited\|stopped\|FAIL\)' "$OUT/ss$N.out" | head -1)"
if [ -n "${SSWEEP_SPAWN:-}" ]; then
    LINE="$LINE; spawn ${ENTRY[*]}; $(.venv/bin/python tools/pc/stage_spawns.py verdict "$OUT/ss$N.jev" 2>&1)"
fi
echo "$LINE"
