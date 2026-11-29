# usage: bash tools/orch/gate.sh N   the full gate on master (twice a day); log .team/orch/gateN.log, last line GATE60 GREEN <sha> or GATE60 FAILED
# exit 4: another gate (or a mergetip.sh merge) holds .team/orch/gate.lock; nothing touched
N=${1:?usage: gate.sh N}
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel) && cd "$root" || exit 1
# the gate lock (m7-gatelock1, 2026-11-17): held exclusively on fd 9 for the whole run, released by the kernel on any exit (a crash
# too; children that outlive the script keep it until they end). mergetip.sh holds it shared, so a gate never starts under a merge,
# and refuses to start under a gate. Taken before the log is truncated: a refused second gate touches nothing.
mkdir -p .team/orch; GK=$PWD/.team/orch/gate.lock
exec 9>>"$GK"
if ! flock -n 9; then
  echo "gate.sh: not starting gate $N: .team/orch/gate.lock is held (gate $(awk '{print $1; exit}' "$GK" 2>/dev/null) or a mergetip.sh merge is running)"; exit 4
fi
echo "$N pid $$ started $(date '+%F %T')" > "$GK"
L=$PWD/.team/orch/gate$N.log; : > "$L"
python3 tools/mml_temp.py prepare --warn gate.sh >/dev/null 2>>"$L"
PYT=
stop_pytest() {
  if [[ -n "$PYT" ]]; then
    kill -TERM "$PYT" 2>/dev/null
    wait "$PYT"
  fi
}
wait_pytest() {
  local rc=0
  wait "$PYT" || rc=$?
  PYT=
  return "$rc"
}
trap stop_pytest EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
# one revision (m7-retrolint3): the gate tests the HEAD it started on; GREEN names that commit, and a HEAD that moved during the run
# (a commit landed under the gate) fails it, since the builds and the farm saw different trees
if ! REV=$(git rev-parse --verify -q HEAD) || ! [[ $REV =~ ^[0-9a-f]{40}$ ]] ||
   ! SHORTREV=$(git rev-parse --short "$REV"); then
  printf '%s\n' 'GATE: cannot resolve the tested revision' 'GATE60 FAILED' >> "$L"
  exit 1
fi
echo "GATE: revision $REV" >> $L
# the tracked tree is that revision (review m7-retrolint3 P2): configure, the builds and the local pytest read the live checkout, so a
# tracked file that differs from REV (an uncommitted edit at the start, or one made during the run) fails the gate, checked before the
# first stage and again at the end. The smaller safe change of the two the review offered (no pinned worktree: the builds' generated
# trees stay where they are). Only tools/team.sh remains allowed (not a gate input), printed as a note. Daily Servbot/team choices
# live in ignored config/local/*.local.yaml; tracked config/servbot.yaml and config/team-profiles.yaml must equal REV.
GATE_ALLOW="tools/team.sh"
tree_at_rev() {
  # fail closed (review m7-retrolint3fix P2): git's own exit status is checked before its output is read; a git error is not clean
  local d a; d=$(git diff --name-only "$@" "$REV" -- . $(for f in $GATE_ALLOW; do printf ' :(exclude)%s' $f; done)) \
    || { echo "GATE: git diff against ${REV:-(no revision)} failed: the tracked tree is unknown: not green"; return 1; }
  d=$(printf '%s' "$d" | tr '\n' ' ')
  [ -z "$d" ] || { echo "GATE: tracked files differ from $REV: ${d% }: not green (commit or drop them)"; return 1; }
  [ "$#" = 0 ] || return 0
  a=$(git diff --name-only "$REV" -- $GATE_ALLOW) || { echo "GATE: git diff against $REV failed: the tracked tree is unknown: not green"; return 1; }
  a=$(printf '%s' "$a" | tr '\n' ' ')
  [ -z "$a" ] || echo "GATE: note: uncommitted edits in allowed files (not gate inputs): ${a% }"
}
prepare_submodules() {
  if [ -e "$(git rev-parse --git-path MERGE_HEAD)" ]; then
    echo "GATE: a merge is open; finish or abort it before running the gate"
    return 1
  fi
  # A committed hand merge can leave stale submodule checkouts. Check the full index and ordinary files
  # before updating; tree_at_rev after the update checks submodule worktrees too.
  tree_at_rev --cached --ignore-submodules=none && tree_at_rev --ignore-submodules=all || return 1
  if [ -e tools/maspsx/.git ]; then
    tools/maspsx-patch.sh revert || { echo "CHECK FAILED (submodule update: cannot revert maspsx patches)"; return 1; }
  fi
  git submodule update --init --recursive --checkout < /dev/null ||
    { echo "CHECK FAILED (submodule update: git submodule update --init --recursive --checkout)"; return 1; }
  if [ -e tools/maspsx/.git ]; then
    tools/maspsx-patch.sh apply || { echo "CHECK FAILED (submodule update: cannot apply maspsx patches)"; return 1; }
  fi
}
same_head() {
  local head
  head=$(git rev-parse --verify -q HEAD) || { echo "GATE: cannot verify HEAD after the gate: not green"; return 1; }
  [ "$head" = "$REV" ] || { echo "GATE: HEAD moved during the gate ($REV -> $head): not green"; return 1; }
}
# farm first (user 2026-11-01): function tests run on the farm. Local only inside the local window (every day 23:00-24:00,
# Mon-Fri 00:00-06:00, Sat-Sun 00:00-07:00) and only when the farm can't give a verdict; outside it, retry the farm.
in_window() { h=$(date +%-H); d=$(date +%u); [ $h -ge 23 ] && return 0; [ $d -le 5 ] && [ $h -lt 6 ] && return 0; [ $d -ge 6 ] && [ $h -lt 7 ] && return 0; return 1; }
farm_tests() {
  for try in 1 2 3 4 5 6; do
    nice make pc-test-farm && return 0
    if grep -q '^pc-functest FARM: ' $L; then return 1; fi
    if in_window; then echo "GATE: farm gave no verdict, inside local window: local quick tier"; nice make pc-test-quick; return; fi
    echo "GATE: farm gave no verdict, outside local window: retry farm in 30 min (try $try)"; sleep 1800
  done
  return 1
}
# Python tests (user 2026-11-13): gate_pytest.sh runs beside the farm steps; GREEN needs it too. Its farm-safe files go to the farm
# (user 2026-11-16, config/gate_pytest.tsv), the local-only ones run here
# generated trees (m7-retrolint3, gate128: expected/ predated a merged rename, progress.py read the old symbol): asm/ is re-split
# (--force-splat) when the symbol files or splat yamls differ from the last gate's (.team/orch/splat-inputs.sha), and `ninja expected`
# rebuilds expected/ (its splat edge depends on those files) before the tests read it
SPI=$(cat config/symbols.*.txt config/splat*.yaml 2>/dev/null | sha1sum | cut -c1-40); FS=
[ "$(cat .team/orch/splat-inputs.sha 2>/dev/null)" = "$SPI" ] || FS=--force-splat
{ prepare_submodules && tree_at_rev && nice .venv/bin/python configure.py --version us $FS && echo "$SPI" > .team/orch/splat-inputs.sha && nice ninja -j16 && nice ninja -j16 expected && nice make check && nice make pc-check && nice make pc -j16 && { GATE_PYTEST_REV=$REV bash tools/orch/gate_pytest.sh "$L" & PYT=$!; true; } && farm_tests && nice make pc-san-test-farm && wait_pytest && same_head && tree_at_rev; } >> "$L" 2>&1 && echo "GATE60 GREEN $SHORTREV" >> "$L" || echo "GATE60 FAILED" >> "$L"
