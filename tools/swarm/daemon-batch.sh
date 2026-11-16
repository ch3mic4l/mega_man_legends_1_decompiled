#!/bin/bash
# Swarm integration daemon, cheap per patch + periodic full runs (m7-swpipe, part 2; replaces the wave-21 batch daemon; local orchestration, not committed).
#
# The old daemon took up to BATCH patches, applied them and ran `make check`, `make pc-check` (every one of the 219 files compiled for the host
# at 64 bit: 4-5 minutes on a loaded machine) and the functests ONCE per batch: 5-10 minutes before the first patch of a batch was committed.
# Now every patch is checked and committed ALONE, with only what that patch can break:
#   1. integration: `git apply`; if the file moved since the worker's start (other workers' patches were committed first), splice.py (a
#      content-anchored apply: see its header) -- a conflict rejects the patch with the reason;
#   2. xdeclcheck against the other files of its overlay;
#   3. the touched overlay is built (ninja build/us/ovl/<unit>.bin) and its payload SHA-1 compared with config/check.us.sha1 (byte-identical
#      objects/payload: a function that does not match, rodata drift and link errors all show here);
#   4. tools/pc/pc_check.py on the touched file (64-bit host compile + lint rules);
#   5. tools/tablecheck.py --unit <unit> --funcs <the patch's functions> (as the worker's finish does; the overlay has older findings of its own) and
#      tools/absrefs.py --check (the whole tree, ~3 s: --check cannot be scoped to a unit);
#   6. (PATCH_FUNCTESTS=select or all only) the PC functests named <unit>_* (src/pc/functest/main.c); by default they run in the full runs.
# The FULL checks (make check, make pc-check, the functests of every overlay touched since, the family tablecheck) run every FULL_EVERY
# commits (default 16), or FULL_MINUTES minutes (default 30) after the last full run, and always before the daemon goes idle with an empty queue
# (`SWARM_EXIT_IDLE=1`: before it exits). A patch with a file outside src/ovl/*.c, and every family patch (ID.fam-*.files), is checked fully
# and alone at once, as before. When a full run fails, the commits since the last green full run are bisected (full checks at the midpoints),
# the culprit commit is reverted on the branch (`git revert`, no history rewrite), its patch goes to rejected/ with the reason, and the full
# checks run again; a revert that conflicts, or a failure that does not bisect, stops the daemon (STOP file, message in the log).
# Timings: $D/timings.log, one line per patch (apply/xdecl/build/pc/tablecheck/absrefs/functest seconds) and per full run.
# State (addendum 1, r1b 1): $D/state/verified holds the last revision a full run found green (written atomically after every green full run; the
# first start trusts HEAD). On start the commits verified..HEAD are "since the last full run" again (their overlays are read from the diff), so a STOP, a
# crash or a restart between a cheap commit and its full run never turns an unchecked commit into the baseline: the full run comes before anything else
# goes idle. Path check (r1b 2): before a patch is applied the paths of its DIFF (git apply --numstat) must equal its manifest (the file named by the
# queue entry, or the family's .files); anything else is rejected, and only a single src/ovl/*/*.c patch takes the cheap path. Bisect (r1b 3): the
# candidate snapshots are the commits of the episode WITHOUT the culprits already found (they are reverted on each snapshot), so two independent failures
# are found one after the other; a revert that conflicts, a culprit that is not one of the daemon's own commits, or a failure that does not bisect STOPs
# the daemon (the state file keeps the outstanding check). Job budget (r1b 4): every parallel launch takes tokens from jobpool.py (12 on this machine).
#   env: SWARM_I  integration tree (default ~/MML1-swarm);  SWARM_Q  queue;  SWARM_D  state dir for work/, done/, rejected/, daemon.log, STOP;
#        SWARM_S  the dir of the helper scripts (xdeclcheck.py ...; default ~/MML1/.team/swarm);  FULL_EVERY, FULL_MINUTES;  SWARM_MODEL;
#        PATCH_FUNCTESTS  select (default, user decision 2026-10-20): per patch the tests of functions the patch's file DEFINES (ftselect.py; PATCH_FT_SLOW=S adds the
#        unit's tests that took at most S seconds in the last full run);  all: every test of the unit per patch (the old per-batch behaviour);  0: none per patch,
#        they run in the full runs (all tests of the touched overlays, 4 at a time). Measured on the wave-23 replay: the pc_functest rebuild a converted overlay
#        file triggers costs 2-7 minutes per patch on a loaded machine, hence the knob.
#        SWARM_EXIT_IDLE=1  exit when the queue is empty and a full run is green (tests, replays);  SWARM_CHEAP_CMD / SWARM_FULL_CMD  replace the
#        cheap per-patch checks / the full checks by a command (tests only; it runs in the tree, `CMD UNIT FILE FUNCS...` resp. `CMD UNITS`, prints the reason, exit 0 = ok).
set -u
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
S=${SWARM_S:-$HOME/MML1/.team/swarm}; I=${SWARM_I:-$HOME/MML1-swarm}; Q=${SWARM_Q:-$S/queue}; D=${SWARM_D:-$S}; LOG=$D/daemon.log; TLOG=$D/timings.log
FULL_EVERY=${FULL_EVERY:-16}; FULL_MINUTES=${FULL_MINUTES:-30}
SPLICE=$HERE/splice.py; [ -f "$SPLICE" ] || SPLICE=$S/splice.py
mkdir -p "$D/work" "$D/done" "$D/rejected" "$D/state"
JP() { local n=$1; shift; python3 "$HERE/jobpool.py" run "$n" -- "$@"; }   # n tokens of the machine's job budget for the command (jobpool.py)
cd "$I" || exit 2
say() { echo "$(date +%T) $*" | tee -a "$LOG"; }
tnow() { date +%s.%N; }
tdiff() { awk -v a="$1" -v b="$2" 'BEGIN{printf "%.0f", b-a}'; }

# The PC functional tests of the overlays given (wave 6c): runs the configure guard, builds pc_functest and runs the tests named <unit>_* in
# src/pc/functest/main.c for each unit; a unit without such a test costs only the guard. Sets FTMSG on failure.
ftest() {
  FTMSG=""
  [ -f tools/pc/configure_pc.py ] || return 0
  local units="$1" guard=${2:-0} names="" u n out
  if [ -n "${3+x}" ]; then names=$3      # a given list (per patch: ftselect.py)
  else
    for u in $units; do names="$names $(grep -oE "\"${u}_[A-Za-z0-9_]+\"" src/pc/functest/main.c 2>/dev/null | tr -d '"')"; done
  fi
  names=$(echo $names)
  # the configure guard runs in the full checks always (as before), per patch only when the unit has tests to run
  if [ "$guard" = 1 ] || [ -n "$names" ]; then
    if ! out=$(JP 1 nice -n 10 .venv/bin/python tools/pc/configure_pc.py 2>&1); then FTMSG="pc configure: $(echo "$out" | head -3 | cut -c1-400 | tr '\n' ' ')"; return 1; fi
  fi
  [ -z "$names" ] && return 0      # no test names this unit: nothing to build or run (the full run's pc-check still compiles everything)
  if ! JP 8 nice -n 10 ninja -f build/pc/build.ninja -j8 build/pc/pc_functest > "$D/work/pcft-build.log" 2>&1; then FTMSG="pc_functest does not build: $(tail -3 "$D/work/pcft-build.log" | cut -c1-300 | tr '\n' ' ')"; return 1; fi
  # the tests run FT_JOBS (4) at a time (the old daemon ran them one after the other: st05 has eight of 1-4 CPU minutes each)
  rm -f "$D/work/pcft.failed"
  # (each test takes one token while it runs, so FT_JOBS beyond the machine's budget just waits)
  printf '%s\n' $names | nice -n 10 xargs -P "${FT_JOBS:-4}" -I{} bash -c 'python3 "$3/jobpool.py" run 1 -- timeout 900 build/pc/pc_functest --only "$1" > "$2/pcft-$1.log" 2>&1 || echo "$1" >> "$2/pcft.failed"' _ {} "$D/work" "$HERE"
  if [ -s "$D/work/pcft.failed" ]; then
    n=$(head -1 "$D/work/pcft.failed")
    FTMSG="pc_functest --only $n ($(wc -l < "$D/work/pcft.failed") failed): $(grep -E 'FAIL|abort|ps1_to_host' "$D/work/pcft-$n.log" | head -3 | cut -c1-300 | tr '\n' ' ')"; return 1
  fi
  return 0
}
# wave 21: the apply-class families (apply21.py, no agent) are tagged as such; everything else with SWARM_MODEL
model_of() { if [ -n "$1" ] && grep -qx "$1" "$S/apply21.fids" 2>/dev/null; then echo "famapply script, no agent"; else echo "${SWARM_MODEL:-Haiku 5.5}"; fi; }

# --- one patch: its kind, files, units and commit message (BASE = the queue path without .patch/.processing) ---
pkind() { [ -f "$1.files" ] && echo fam || echo one; }
pfiles() {   # the files a patch changes
  local base=$1 id key unit
  if [ -f "$base.files" ]; then cat "$base.files"; return; fi
  id=$(basename "$base"); key=${id#*.}; unit=${key%%-*}; echo "src/ovl/$unit/${key#*-}.c"
}
punits() {   # the overlays of a patch (for ftest)
  if [ -f "$1.files" ]; then awk '{print $1}' "$1.funcs" | cut -d/ -f1 | sort -u | tr '\n' ' '
  else local id key; id=$(basename "$1"); key=${id#*.}; echo "${key%%-*}"; fi
}
pdesc() {    # the log text of a patch
  local base=$1 id key
  id=$(basename "$base"); key=${id#*.}
  if [ -f "$base.files" ]; then echo "$key: $(head -1 "$base.funcs" | awk '{print $2}') family, $(wc -l < "$base.funcs") functions in $(wc -l < "$base.files") files"
  else echo "$key: $(tr '\n' ' ' < "$base.funcs" | sed 's/ $//')"; fi
}
pmsg() {     # the commit message of a patch
  local base=$1 id key unit funcs tag sub nf rep units
  id=$(basename "$base"); key=${id#*.}
  if [ -f "$base.files" ]; then
    nf=$(wc -l < "$base.funcs"); rep=$(head -1 "$base.funcs" | awk '{print $2}')
    units=$(awk '{print $1}' "$base.funcs" | cut -d/ -f1 | sort -u | sed 's/^shl_.*/shl/; s/^support/sup/' | sort -u | tr '\n' ' ' | sed 's/ $//; s/ /, /g')
    echo "[stage] $rep family: $nf copies to MATCHING C ($units; swarm, $(model_of "${key#fam-}"))"
  else
    unit=${key%%-*}; funcs=$(tr '\n' ' ' < "$base.funcs" | sed 's/ $//')
    case $unit in st*) tag="[$unit]";; shl_*) tag="[shl]";; support) tag="[sup]";; esac
    [ "$tag" = "[shl]" ] && sub="$unit: " || sub=""
    [ "${key#*-}" = text ] || sub="${sub}${key#*-}: "
    echo "$tag ${sub}$(echo $funcs | sed 's/ /, /g') to MATCHING C (swarm, ${SWARM_MODEL:-Haiku 5.5})"
  fi
  printf '\nCo-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>\nClaude-Session: https://claude.ai/code/session_017P4y4csdPzCAAiwfqxQsBb\n'
}
# move a patch's queue files (.processing/.funcs/.files/.meta) to DIR (done/rejected)
pmove() { local base=$1 dir=$2 id; id=$(basename "$base"); mv "$base.processing" "$dir/$id.patch"; mv "$base.funcs" "$dir/$id.funcs"; [ -f "$base.files" ] && mv "$base.files" "$dir/$id.files"; [ -f "$base.meta" ] && mv "$base.meta" "$dir/$id.meta"; return 0; }
preject() {  # BASE REASON: put the patch's files back to HEAD and reject it
  local base=$1 id desc; id=$(basename "$base"); desc=$(pdesc "$base")
  git checkout -q -- $(pfiles "$base"); pmove "$base" "$D/rejected"; echo "$2" > "$D/rejected/$id.reason"; say "REJECT $id ($desc): $2"
}
# step 0 (r1b 2): the paths the DIFF changes must be exactly the manifest's (the file named by the queue entry, or the family's .files). An extra or missing
# path, an absolute path, `..`, .git, a rename, a mode change or a deletion is rejected before anything is applied; the validated set is then the one used for checks, staging and rollback.
ppaths() {   # BASE; prints the reason on failure
  local base=$1 got want line
  if ! git apply --numstat "$base.processing" >/dev/null 2>"$D/work/apply.err"; then WHY="not a valid patch: $(head -2 "$D/work/apply.err" | tr '\n' ' ')"; return 1; fi
  got=$(git apply --numstat "$base.processing" | awk -F'\t' '{print $3}' | sort -u)
  [ -n "$got" ] || { WHY="the patch changes no file"; return 1; }
  while IFS= read -r line; do
    case $line in /*|*..*|.git|.git/*|*"=>"*|*"{"*) WHY="the patch has an unsafe or renaming path: $line"; return 1;; esac
  done <<<"$got"
  if git apply --summary "$base.processing" | grep -qE '^ (rename|delete|create|mode change)'; then WHY="the patch renames, creates, deletes or changes the mode of a file: $(git apply --summary "$base.processing" | head -2 | tr '\n' ' ')"; return 1; fi
  want=$(pfiles "$base" | sort -u)
  if [ "$got" != "$want" ]; then WHY="the patch changes [$(echo $got)] but its manifest is [$(echo $want)]: refused (a patch may only change the files it announces)"; return 1; fi
  return 0
}
# step 1: integrate the patch into the tree as it is now. git apply when the file is as the worker saw it (or close enough for the context), else splice.
papply() {   # BASE; prints the reason on failure
  local base=$1 f
  if [ -f "$base.files" ] || [ "$(pfiles "$base" | wc -l)" != 1 ]; then
    if ! git apply "$base.processing" 2>"$D/work/apply.err"; then WHY="does not apply: $(head -2 "$D/work/apply.err" | tr '\n' ' ')"; return 1; fi
    return 0
  fi
  f=$(pfiles "$base")
  if git apply "$base.processing" 2>"$D/work/apply.err"; then PAPPLY=apply; return 0; fi
  # the base file for the splice (the file as the worker saw it: the revision the worker synced from, recorded in the patch's .meta): lets the splice
  # anchor an edit inside a function body to that function. Without a usable base such an edit is refused.
  local mrev bopt=""; mrev=$(sed -n 's/.*\bbase=\([0-9a-f]\{7,40\}\).*/\1/p' "$base.meta" 2>/dev/null | head -1)
  if [ -n "$mrev" ] && git show "$mrev:$f" > "$D/work/splice.base" 2>/dev/null; then bopt="--base $D/work/splice.base"; fi
  if python3 "$SPLICE" "$base.processing" "$f" -o "$D/work/splice.out" $bopt 2>"$D/work/splice.err"; then
    cp "$D/work/splice.out" "$f"; PAPPLY=splice; return 0; fi
  WHY="does not apply, and the splice failed: $(head -3 "$D/work/splice.err" | tr '\n' ' ')"; return 1
}
# step 2: the cross-file declaration check of every file of the patch against the other files of its overlay as they are now
pxdecl() {
  local base=$1 f unit od xo
  for f in $(pfiles "$base"); do
    unit=$(echo "$f" | cut -d/ -f3); od=$D/work/daemon.others; rm -rf "$od"; mkdir -p "$od"
    for o in src/ovl/$unit/*.c; do [ "$o" = "$f" ] || cp "$o" "$od/"; done
    git show "HEAD:$f" > "$D/work/daemon.head.c"
    if ! xo=$(python3 "$S/xdeclcheck.py" "$D/work/daemon.head.c" "$f" "$od" 2>&1); then echo "cross-file declaration in $f: $(echo "$xo" | head -2 | tr '\n' ' ')"; return 1; fi
  done
}
# steps 3-6, per overlay: only what a change to src/ovl/<unit>/<file>.c can break. Sets the phase seconds T_build T_pc T_tc T_abs T_ft.
cheap_unit() {   # UNIT FILE FUNCS...; sets WHY on failure
  local unit=$1 f=$2 t0 t1 out want; shift 2
  if [ -n "${SWARM_CHEAP_CMD:-}" ]; then out=$($SWARM_CHEAP_CMD "$unit" "$f" "$@" 2>&1) || { WHY="$out"; return 1; }; return 0; fi
  t0=$(tnow)
  want=$(grep " build/us/ovl/$unit.bin\$" config/check.us.sha1)
  [ -n "$want" ] || { WHY="no line for build/us/ovl/$unit.bin in config/check.us.sha1"; return 1; }
  if ! JP 8 nice -n 10 ninja -j8 "build/us/ovl/$unit.bin" "build/us/ovl/$unit.elf" > "$D/work/unit-build.log" 2>&1; then
    WHY="the overlay does not build: $(grep -E 'error|Error|undefined' "$D/work/unit-build.log" | head -3 | cut -c1-300 | tr '\n' ' ')"; return 1; fi
  if ! echo "$want" | sha1sum -c --quiet >/dev/null 2>&1; then WHY="the payload build/us/ovl/$unit.bin is not byte-identical to the original (a function that does not match, or rodata drift)"; return 1; fi
  t1=$(tnow); T_build=$(tdiff "$t0" "$t1"); t0=$t1
  if ! out=$(JP 4 nice -n 10 .venv/bin/python tools/pc/pc_check.py -j 4 "$f" 2>&1); then WHY="pc-check $f: $(echo "$out" | tail -3 | tr '\n' ' ')"; return 1; fi
  t1=$(tnow); T_pc=$(tdiff "$t0" "$t1"); t0=$t1
  if ! out=$(JP 1 nice -n 10 .venv/bin/python tools/tablecheck.py --unit "$unit" --funcs "$@" 2>&1); then WHY="tablecheck $unit: $(echo "$out" | tail -3 | tr '\n' ' ')"; return 1; fi
  t1=$(tnow); T_tc=$(tdiff "$t0" "$t1"); t0=$t1
  if ! out=$(.venv/bin/python tools/absrefs.py --version us --check --summary 2>&1); then WHY="absrefs: $(echo "$out" | tail -3 | tr '\n' ' ')"; return 1; fi
  t1=$(tnow); T_abs=$(tdiff "$t0" "$t1"); t0=$t1
  case "${PATCH_FUNCTESTS:-select}" in
    0) ;;
    all) ftest "$unit" 0 || { WHY="$FTMSG"; return 1; } ;;
    *) ftest "$unit" 0 "$(.venv/bin/python "$HERE/ftselect.py" "$unit" "$f" --slow-over "${PATCH_FT_SLOW:-0}" | tr '\n' ' ')" || { WHY="$FTMSG"; return 1; } ;;
  esac
  t1=$(tnow); T_ft=$(tdiff "$t0" "$t1")
}
# the full checks for the overlays given (the tree as it is now); prints the reason on failure. Sets T_mk T_pcall T_ftall.
full_check() {   # UNITS [FAMILY_BASE]
  local units="$1" fam=${2:-} t0 t1 b tco out
  if [ -n "${SWARM_FULL_CMD:-}" ]; then out=$($SWARM_FULL_CMD "$units" 2>&1) || { WHY="$out"; return 1; }; return 0; fi
  t0=$(tnow)
  if ! JP 8 nice -n 10 make check JOBS=8 > "$D/work/check.log" 2>&1; then WHY="make check: $(grep -vE '^\[|^ninja' "$D/work/check.log" | tail -3 | tr '\n' ' ')"; return 1; fi
  t1=$(tnow); T_mk=$(tdiff "$t0" "$t1"); t0=$t1
  if ! JP 4 nice -n 10 make pc-check > "$D/work/pccheck.log" 2>&1; then WHY="pc-check: $(tail -3 "$D/work/pccheck.log" | tr '\n' ' ')"; return 1; fi
  t1=$(tnow); T_pcall=$(tdiff "$t0" "$t1"); t0=$t1
  if ! ftest "$(echo $units | tr ' ' '\n' | sort -u | tr '\n' ' ')" 1; then WHY="$FTMSG"; return 1; fi
  t1=$(tnow); T_ftall=$(tdiff "$t0" "$t1")
  if [ -n "$fam" ] && [ -f "$fam.files" ]; then   # tablecheck on the family patch (all its converted functions selected, the tree as it is now)
    if ! tco=$(JP 1 env W=$I PY=$I/.venv/bin/python TMPD=$D/work/daemon.famtable bash "$S/famtable.sh" "$fam.funcs" 2>&1); then WHY="tablecheck on the family $(basename "$fam"): $(echo "$tco" | head -3 | tr '\n' ' ')"; return 1; fi
  fi
}
back_to_tip() {
  if [ -n "$BRANCH" ]; then git checkout -q "$BRANCH"; else git checkout -q --detach "$TIP"; fi && rm -f "$D/state/snapshot"
}
pcommit() {  # BASE: commit the patch's files (already applied and checked)
  local base=$1 files desc id; files=$(pfiles "$base"); desc=$(pdesc "$base"); id=$(basename "$base")
  git add $files
  if ! git commit -q -F <(pmsg "$base") 2> "$D/work/commit.err"; then
    git reset -q HEAD -- $files; preject "$base" "commit refused (hook?): $(tail -2 "$D/work/commit.err" | tr '\n' ' ')"; return 1; fi
  echo "$(git rev-parse HEAD) $id" >> "$D/work/commit.map"
  pmove "$base" "$D/done"; say "OK $(git rev-parse --short HEAD) $desc"
}

# the full run: green -> the new baseline; red -> bisect the commits since the last green run, revert the culprit, run again
# The last verified revision lives in $D/state/verified (r1b 1): written after every green full run, read on start, so commits no full run has seen
# are "since the last full run" again after a STOP, a crash or a restart. $D/state/reverted lists the culprits reverted since then (r1b 3).
save_verified() { git rev-parse HEAD > "$D/state/verified.tmp" && mv "$D/state/verified.tmp" "$D/state/verified"; : > "$D/state/reverted"; }
# A bisect snapshot detaches HEAD and cherry-picks without committing; state/snapshot records "<branch>|<tip>" BEFORE that happens, so that a daemon killed
# (even SIGKILL) in the middle of a midpoint check puts the integration branch back first thing (r2b P1 1): nothing below may read a snapshot's HEAD.
restore_snapshot() {
  [ -f "$D/state/snapshot" ] || return 0
  local sb st; IFS='|' read -r sb st < "$D/state/snapshot"
  git cherry-pick --quit >/dev/null 2>&1; git reset -q --hard HEAD 2>/dev/null
  if [ -n "$sb" ]; then git checkout -q "$sb" || { echo "STOP: cannot restore branch $sb after an interrupted bisect snapshot" | tee -a "$LOG"; touch "$D/STOP"; return 1; }
  else git checkout -q --detach "$st" || { echo "STOP: cannot restore $st after an interrupted bisect snapshot" | tee -a "$LOG"; touch "$D/STOP"; return 1; }; fi
  rm -f "$D/state/snapshot"
  echo "$(date +%T) RECOVERED: an interrupted bisect snapshot; the integration tree is back on ${sb:-$st} at $(git rev-parse --short HEAD)" | tee -a "$LOG"
}
restore_snapshot || { echo "$(date +%T) daemon stop" | tee -a "$LOG"; exit 1; }
BRANCH=$(git symbolic-ref -q --short HEAD || true)
last_green=$(git rev-parse HEAD); TIP=$last_green; since_full=0; last_full=$(date +%s); UNITS_SINCE=""
# Reverts (r2b P1 2): the Git revert is the durable fact, the bookkeeping (state/reverted, done/ -> rejected/) follows it in separate steps. After a crash in
# between, the revert commit is in history but its culprit is still "active": every revert commit of last_green..HEAD that undoes a commit of this daemon
# (commit.map) is therefore re-recorded here, each step idempotent: the culprit in state/reverted, the patch's files moved from done/ to rejected/.
pfiles_move() {   # ID FROM TO: every file of patch ID that is still in FROM goes to TO; fails if one cannot be moved
  local id=$1 from=$2 to=$3 e rc=0
  for e in patch funcs files meta; do [ -f "$from/$id.$e" ] && { mv "$from/$id.$e" "$to/$id.$e" || rc=1; }; done
  return $rc
}
# Filing a rejection (r3b P3 = review r3b P2 3) is several steps (four moves, the reason) and a crash can stop it anywhere, so it is finished here
# independently of which file is left where: the files still in done/ move over, and the reason is written when the patch has any file in rejected/ and no
# reason yet (a patch the user requeued meanwhile has none there: nothing is written for it). A newer commit of the same id (requeued and committed
# again) is not the reverted one: its files stay.
file_rejected() {   # ID REASON; 0 only when the filing is complete
  local id=$1 reason=$2 e any=0
  pfiles_move "$id" "$D/done" "$D/rejected" || return 1
  for e in patch funcs files meta; do [ -f "$D/rejected/$id.$e" ] && any=1; done
  if [ $any = 1 ] && [ ! -f "$D/rejected/$id.reason" ]; then echo "$reason" > "$D/rejected/$id.reason" || return 1; fi
  return 0
}
reconcile_reverts() {
  local c tgt id last bad=0
  for c in $(git rev-list --reverse "$last_green..HEAD"); do
    case "$(git log -1 --format=%s "$c")" in 'Revert "'*) ;; *) continue;; esac
    tgt=$(git log -1 --format=%b "$c" | sed -n 's/^This reverts commit \([0-9a-f]\{40\}\)\..*/\1/p' | head -1)
    [ -n "$tgt" ] || continue
    id=$(grep "^$tgt " "$D/work/commit.map" 2>/dev/null | tail -1 | cut -d' ' -f2)
    [ -n "$id" ] || continue                                                   # not one of this daemon's own commits
    grep -qx "$tgt" "$D/state/reverted" 2>/dev/null || echo "$tgt" >> "$D/state/reverted"
    last=$(grep " $id\$" "$D/work/commit.map" | tail -1 | cut -d' ' -f1)
    [ "$last" = "$tgt" ] || continue                                           # the patch was committed again after this revert
    if [ -f "$D/rejected/$id.reason" ] && ! ls "$D"/done/"$id".* >/dev/null 2>&1; then continue; fi
    if file_rejected "$id" "full checks failed with this commit (reverted by the daemon; recorded after a restart)"; then
      say "RECONCILED revert $(git rev-parse --short "$c") of $tgt ($id)"
    else say "STOP: cannot file the rejected patch $id (revert $(git rev-parse --short "$c") of $tgt) under rejected/"; bad=1; fi
  done
  [ $bad = 0 ] || { touch "$D/STOP"; return 1; }
  return 0
}
recover() {
  local pr base files v
  # a patch left in `.processing` by a crash: committed (the commit has its message) -> record and file it as done; else back to the tree's state and into the queue
  for pr in "$Q"/*.processing; do
    [ -e "$pr" ] || continue
    base=${pr%.processing}; files=$(pfiles "$base")
    if [ "$(git log -1 --format=%s)" = "$(pmsg "$base" | head -1)" ] && [ "$(git show --name-only --format= HEAD | sort | tr '\n' ' ')" = "$(echo "$files" | sort | tr '\n' ' ')" ]; then
      echo "$(git rev-parse HEAD) $(basename "$base")" >> "$D/work/commit.map"; pmove "$base" "$D/done"; say "RECOVERED $(basename "$base"): it was committed before the crash"
    else
      git checkout -q -- $files 2>/dev/null; mv "$pr" "$base.patch"; say "RECOVERED $(basename "$base"): back into the queue"
    fi
  done
  v=$(cat "$D/state/verified" 2>/dev/null || true)
  if [ -n "$v" ] && git rev-parse -q --verify "$v^{commit}" >/dev/null; then
    git merge-base --is-ancestor "$v" HEAD || { say "STOP: the verified revision ${v:0:8} is not an ancestor of HEAD (history was rewritten?): check by hand, then remove $D/state/verified"; touch "$D/STOP"; return 1; }
    last_green=$v
  else save_verified; fi
  reconcile_reverts || return 1                                                # nothing is verified on top of a rejection that is not filed
  TIP=$(git rev-parse HEAD); since_full=$(git rev-list --count "$last_green..HEAD")
  UNITS_SINCE=$(git diff --name-only "$last_green" HEAD | sed -n 's#^src/ovl/\([^/]*\)/.*#\1#p' | sort -u | tr '\n' ' ')
  [ "$since_full" -gt 0 ] && say "recovery: $since_full commit(s) since the last verified revision ${last_green:0:8} are checked by a full run first"
  return 0
}
run_full() {   # WHY
  local why=$1 t0 t1 reason n round=0
  while :; do
    t0=$(tnow); T_mk=-; T_pcall=-; T_ftall=-
    if full_check "$UNITS_SINCE"; then
      t1=$(tnow); echo "$(date +%T) FULL ok ($why) $(tdiff "$t0" "$t1")s: make check ${T_mk}s, pc-check ${T_pcall}s, functests ${T_ftall}s; $since_full commit(s) since the last full run" | tee -a "$TLOG" >> "$LOG"
      last_green=$(git rev-parse HEAD); TIP=$last_green; since_full=0; last_full=$(date +%s); UNITS_SINCE=""; save_verified; return 0
    fi
    reason=$WHY; t1=$(tnow); say "FULL FAIL ($why) after $(tdiff "$t0" "$t1")s: $reason"; echo "$(date +%T) FULL FAIL ($why) $(tdiff "$t0" "$t1")s: $reason" >> "$TLOG"
    round=$((round + 1)); [ $round -gt 4 ] && { say "STOP: the full checks still fail after $((round - 1)) reverts"; touch "$D/STOP"; return 1; }
    bisect_revert "$reason" || return 1
  done
}
# the full check of the snapshot  last_green + the first K active commits  (cherry-picked onto the verified revision, so culprits already reverted are not in it)
snap_check() {   # K; 0 = green; 1 = red or unbuildable (SNAPWHY)
  local k=$1 rc
  printf '%s|%s\n' "$BRANCH" "$TIP" > "$D/state/snapshot.tmp" && mv "$D/state/snapshot.tmp" "$D/state/snapshot"      # before the detach (restore_snapshot)
  git checkout -q --detach "$last_green" || { SNAPWHY="cannot check out $last_green"; rm -f "$D/state/snapshot"; return 1; }
  if [ "$k" -gt 0 ] && ! git cherry-pick -n "${act[@]:0:k}" > "$D/work/snap.log" 2>&1; then
    SNAPWHY="the first $k active commits do not apply without the reverted ones: $(head -2 "$D/work/snap.log" | tr '\n' ' ')"; git cherry-pick --quit >/dev/null 2>&1; git reset -q --hard "$last_green"; back_to_tip; return 1
  fi
  full_check "$UNITS_SINCE"; rc=$?
  git reset -q --hard "$last_green"; back_to_tip
  return $rc
}
bisect_revert() {   # REASON; sets since_full for the commits that remain
  local reason=$1 lo=0 hi mid culprit id c cs r
  declare -A isrev=()
  act=()
  [ -f "$D/state/reverted" ] && while read -r r; do [ -n "$r" ] && isrev[$r]=1; done < "$D/state/reverted"
  mapfile -t cs < <(git rev-list --reverse "$last_green..HEAD")
  for c in "${cs[@]}"; do
    case "$(git log -1 --format=%s "$c")" in 'Revert "'*) continue;; esac     # the daemon's own reverts, and the commits they undid:
    [ -n "${isrev[$c]:-}" ] && continue                                      # neither is a candidate any more
    act+=("$c")
  done
  hi=${#act[@]}; TIP=$(git rev-parse HEAD)
  [ "$hi" -gt 0 ] || { say "STOP: the full checks fail and no active commit since the last verified revision ${last_green:0:8} explains it ($reason)"; touch "$D/STOP"; return 1; }
  if [ -s "$D/state/reverted" ]; then   # after a revert: do the remaining commits (alone, on the verified revision) still explain the failure?
    if snap_check "$hi"; then say "STOP: the tree is red after the revert(s) but the remaining ${hi} commit(s) alone are green: look at the revert commits ($reason)"; touch "$D/STOP"; return 1; fi
  fi
  while [ $((hi - lo)) -gt 1 ]; do
    mid=$(( (lo + hi) / 2 ))
    if snap_check "$mid"; then lo=$mid; say "bisect: ok after ${act[mid-1]:0:8} ($mid of ${#act[@]})"; else hi=$mid; say "bisect: bad after ${act[mid-1]:0:8} ($mid of ${#act[@]})"; fi
  done
  back_to_tip
  culprit=${act[hi-1]}
  id=$(grep "^$culprit " "$D/work/commit.map" | tail -1 | cut -d' ' -f2)
  [ -n "$id" ] || { say "STOP: the culprit $culprit is not a commit of this daemon (no patch id): revert it by hand: $reason"; touch "$D/STOP"; return 1; }
  say "bisect: culprit $culprit ($id): $(git log -1 --format=%s "$culprit")"
  if ! git revert --no-edit "$culprit" > "$D/work/revert.log" 2>&1; then
    git revert --abort >/dev/null 2>&1; git reset -q --hard "$TIP"
    say "STOP: the revert of $culprit conflicts with later commits; revert it by hand (and move $id to rejected/): $reason"; touch "$D/STOP"; return 1
  fi
  grep -qx "$culprit" "$D/state/reverted" 2>/dev/null || echo "$culprit" >> "$D/state/reverted"
  TIP=$(git rev-parse HEAD)
  file_rejected "$id" "full checks failed with this commit (reverted by the daemon): $reason" || { say "STOP: the revert of $culprit is done but the patch $id could not be filed under rejected/ (the restart finishes it)"; touch "$D/STOP"; return 1; }
  say "REVERTED $culprit ($id): $reason"
}

say "daemon start at $(git rev-parse --short HEAD) (full run every $FULL_EVERY commits / $FULL_MINUTES min and before going idle)"
recover || { say "daemon stop"; exit 1; }
# outstanding validation comes first: nothing new is accepted on top of commits no full run has seen (not while STOP is set: the state file keeps it)
if [ $since_full -gt 0 ] && [ ! -e "$D/STOP" ]; then run_full "recovery" || { say "daemon stop"; exit 1; }; fi
while [ ! -e "$D/STOP" ]; do
  p=$(ls "$Q"/*.patch 2>/dev/null | head -1)
  if [ -z "$p" ]; then
    if [ $since_full -gt 0 ]; then run_full "queue empty" || break; continue; fi    # never idle on commits that no full run has seen
    [ -n "${SWARM_EXIT_IDLE:-}" ] && break
    sleep 5; continue
  fi
  if [ -n "$(git status --porcelain --untracked-files=no)" ]; then say "STOP: integration tree not clean"; break; fi
  base=${p%.patch}; fs=$(pfiles "$base"); alone=0
  [ "$(pkind "$base")" = fam ] && alone=1
  for f in $fs; do [[ "$f" =~ ^src/ovl/[^/]+/[^/]+\.c$ ]] || alone=1; done
  # a whole-tree patch (a family, or a file outside src/ovl) is checked fully and alone: first make the tree green, so a failure is that patch's
  if [ $alone = 1 ] && [ $since_full -gt 0 ]; then run_full "before a whole-tree patch" || break; fi
  mv "$p" "$base.processing"; PAPPLY=apply; T_build=-; T_pc=-; T_tc=-; T_abs=-; T_ft=-
  t0=$(tnow)
  WHY=""; if ! ppaths "$base"; then preject "$base" "$WHY"; continue; fi
  WHY=""; if ! papply "$base"; then preject "$base" "$WHY"; continue; fi
  t1=$(tnow); T_apply=$(tdiff "$t0" "$t1"); t0=$t1
  if ! why=$(pxdecl "$base"); then preject "$base" "$why"; continue; fi
  t1=$(tnow); T_xdecl=$(tdiff "$t0" "$t1")
  if [ $alone = 0 ]; then
    f=$fs; unit=$(echo "$f" | cut -d/ -f3)
    if ! cheap_unit "$unit" "$f" $(cat "$base.funcs"); then preject "$base" "$WHY"; continue; fi
    pcommit "$base" || continue
    echo "$(date +%T) PATCH $(basename "$base") ($PAPPLY): apply ${T_apply}s, xdecl ${T_xdecl}s, build+compare ${T_build}s, pc-check ${T_pc}s, tablecheck ${T_tc}s, absrefs ${T_abs}s, functests ${T_ft}s" >> "$TLOG"
    TIP=$(git rev-parse HEAD); since_full=$((since_full + 1)); UNITS_SINCE="$UNITS_SINCE $unit"
    if [ $since_full -ge "$FULL_EVERY" ] || [ $(( $(date +%s) - last_full )) -ge $((FULL_MINUTES * 60)) ]; then run_full "periodic" || break; fi
  else
    t0=$(tnow)
    if ! full_check "$(punits "$base")" "$base"; then preject "$base" "$WHY"; continue; fi
    pcommit "$base" || continue
    echo "$(date +%T) PATCH $(basename "$base") ($PAPPLY, whole-tree): full checks $(tdiff "$t0" "$(tnow)")s: make check ${T_mk}s, pc-check ${T_pcall}s, functests ${T_ftall}s" >> "$TLOG"
    last_green=$(git rev-parse HEAD); TIP=$last_green; last_full=$(date +%s); save_verified
  fi
done
say "daemon stop"
