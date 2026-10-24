#!/bin/bash
# ssweep.sh N [FRAMES] [TIMEOUT_S] : the forged-card sweep of stage N. New Game, a card saved at pass 8000 as stage N (entry ENTRY_FOR_N below), then Continue
# FRAMES frames (default 20000; the wall-clock limit TIMEOUT_S, default 120: on a loaded machine the game_run default of 20 s reports a hang) -> one line "stage N: pc-game: exited ... / stopped ... / FAIL ..." (the run's output is in $SSWEEP_OUT/ssN.out).
# The entry of the save is the one a card made in the game for that stage has: --save-entry 0 for stage 18 (its entry table, D_80108410 of st12, has one word,
# and the New Game path's entry 1 indexes past it: docs/hard-m7-sweep72.md); every other stage keeps the live entry. docs/commands.md has the row.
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
rm -f "build/pc/cards/up61s$N.mcd" "build/pc/cards/up61s$N.mcd.lock"
nice .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --log "build/pc/rt/ssc$N.log" --frames 10000 --save-at pass:8000 0 --save-card "up61s$N.mcd" --save-stage "$N" "${ENTRY[@]}" > /dev/null 2>&1
nice .venv/bin/python tools/pc/game_run.py --card1 "build/pc/cards/up61s$N.mcd" --card1-scratch --press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS --press cd:9+1300 CROSS --press cd:9+1500 CROSS --log "build/pc/rt/ss$N.log" --frames "$FRAMES" --timeout "$TIMEOUT" > "$OUT/ss$N.out" 2>&1
echo "stage $N: $(grep -a 'pc-game: \(exited\|stopped\|FAIL\)' "$OUT/ss$N.out" | head -1)"
