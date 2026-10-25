#!/bin/bash
# swalk.sh N SEED [FRAMES] [TIMEOUT_S] : a seeded random walk in stage N. The stage start of ssweep.sh (New Game, a card saved at pass 8000 as stage N,
# stage 18 with --save-entry 0, then Continue), then the press script of `walkgen.py SEED` (movement, jump, fire, menu buttons: its docstring has the
# proportions) from pass 5600 to FRAMES-ish (default 30000 frames, wall-clock limit TIMEOUT_S, default 600) -> one line "stage N seed S: pc-game: exited ... /
# stopped ... / FAIL ..." (the run's output is in $SSWEEP_OUT/swN_S.out, the script in $SSWEEP_OUT/swN_S.press: the seed replays the walk).
set -u
cd "$(dirname "$0")/../.."
N=$1
SEED=$2
FRAMES=${3:-30000}
TIMEOUT=${4:-600}
OUT=${SSWEEP_OUT:-build/pc/rt}
mkdir -p "$OUT" build/pc/rt
case $N in
    18) ENTRY=(--save-entry 0) ;;
    *) ENTRY=() ;;
esac
CARD="swalk$N.s$SEED.mcd"
rm -f "build/pc/cards/$CARD" "build/pc/cards/$CARD.lock"
.venv/bin/python tools/pc/walkgen.py "$SEED" --end "$FRAMES" > "$OUT/sw${N}_$SEED.press" || exit 2
nice .venv/bin/python tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --log "build/pc/rt/swc${N}_$SEED.log" --frames 10000 --save-at pass:8000 0 --save-card "$CARD" --save-stage "$N" "${ENTRY[@]}" --timeout "$TIMEOUT" > "$OUT/sw${N}_$SEED.gen.out" 2>&1
GEN=$?
if [ "$GEN" != 0 ] || [ ! -s "build/pc/cards/$CARD" ] || ! grep -aq 'pc_game: saved .* result 0' "build/pc/rt/swc${N}_$SEED.log"; then
    echo "stage $N seed $SEED: pc-game: FAIL: card generation (status $GEN, card $([ -s "build/pc/cards/$CARD" ] && echo saved || echo absent)): $(grep -a 'pc-game:' "$OUT/sw${N}_$SEED.gen.out" | head -1)"
    rm -f "build/pc/cards/$CARD" "build/pc/cards/$CARD.lock"
    exit 0
fi
nice .venv/bin/python tools/pc/game_run.py --card1 "build/pc/cards/$CARD" --card1-scratch --press cd:9+400 START --press cd:9+700 DOWN --press cd:9+800 CROSS --press cd:9+1100 CROSS --press cd:9+1300 CROSS --press cd:9+1500 CROSS --press-file "$OUT/sw${N}_$SEED.press" --log "build/pc/rt/sw${N}_$SEED.log" --frames "$FRAMES" --timeout "$TIMEOUT" > "$OUT/sw${N}_$SEED.out" 2>&1
rm -f "build/pc/cards/$CARD" "build/pc/cards/$CARD.lock"
echo "stage $N seed $SEED: $(grep -a 'pc-game: \(exited\|stopped\|FAIL\)' "$OUT/sw${N}_$SEED.out" | head -1)"
