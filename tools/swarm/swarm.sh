#!/bin/bash
# Haiku swarm worker helper (local orchestration, not committed). ITEM is one unit file of an overlay (the overlay's text.c, or a
# text_<VRAM>.c cut by tools/split_ovl_text.py): st0b/text_80101270, st05/title_intro_raid_scenes, shl_02/aimed_shot, support/support_screen ... Usage:
#   swarm.sh start ITEM            sync ITEM's file in this worker tree from the swarm tip (never waits; claims are taken by `next`)
#   swarm.sh check ITEM FUNC       diff FUNC against the expected object (scratch compile, the build is not touched)
#   swarm.sh finish ITEM FUNC...   verify the listed functions and queue the patch for integration
#   swarm.sh begin ITEM FUNC       snapshot the file, write m2c's C for FUNC, print what changed and the first diff (one step)
#   swarm.sh giveup ITEM FUNC      put the file back as it was before 'begin ITEM FUNC'
#   swarm.sh gate ITEM FUNC...     (wave 25) the cleanliness gate + formlint that `finish` runs, queues nothing
#   swarm.sh next ITEM N           the next N candidates of ITEM (worklist.json, minus those begun before or no longer INCLUDE_ASM)
# m7-swpipe (new): several workers on one file at once.  `start` no longer waits for queued patches (it syncs the file from the swarm tip and
# records the revision in <WD>/<KEY>@<tree>.baserev; the daemon splices a patch into a file that moved: splice.py); `next` CLAIMS its candidates
# (flock, per file, expiry CLAIM_TTL seconds, default 7200) so two workers of one file never get the same function; `release ITEM` returns the unbegun
# claims of this worker tree; `giveup` keeps the near-miss (work/nearmiss/<KEY>-<FUNC>.{patch,c,score,meta}) when the best try left at most
# NEARMISS_MAX (default 30) differing lines: permfarm.sh feeds them to the permuter.  Per-worker state is named <KEY>@<tree> (.orig .before
# .before.func .budget .others .tcroot .best.*), per-file state stays <KEY> (.tried).
# Per-file state in work/ is named by KEY = <overlay>-<file> (st0b-text_80101270): .orig .before .before.func .budget .tried. A function
# begun in run 1-4 is in work/<overlay>.tried (the overlay-level history, still read by `next`); lane 3 may still append there.
# wave 25 (derived from the live swarm.sh by wave25/mkswarm25.py; install with wave25/install25.sh): the cleanliness gate (cleangate.py + formlint) at `finish`,
# `swarm.sh gate`, and the clean-candidate near-miss (.cbest.*) of a function with a hit hint.
set -u
S=${SWARM_S:-$HOME/MML1/.team/swarm}; BR=${SWARM_BRANCH:-swarm}; W=${SWARM_W:-$HOME/MML1-swarmw}; SW=${SWARM_SW:-$HOME/MML1-swarm}; WD=${SWARM_WORKDIR:-$S/work}; Q=${SWARM_Q:-$S/queue}; PY=$W/.venv/bin/python
export SWARM_W=$W SWARM_SW=$SW SWARM_WORKDIR=$WD SWARM_S=$S OTHERS_REV=${OTHERS_REV:-$BR}   # the env names are for the tests (a scratch worker tree and state dir); the defaults are the live ones
# (jtdiff.py, privelf.sh and payloadcheck.sh are the swarm-next copies next to this script: per-worker scratch directories)
# the verdict of tools/diff.py -G 0, with the switch-table label display issue accounted for (jtdiff.py; plain diff.py counts those lines as differences)
vd() { if [ -n "${SWARM_VD:-}" ]; then $SWARM_VD "$1" "$item"; else $PY "$HERE/jtdiff.py" "$W" "$1" "$item"; fi; }   # SWARM_VD: tests only
cmd=${1:-}; item=${2:-}
[[ "$cmd" == fam-* ]] && exec bash "$S/fam.sh" "$@"       # family mode (wave 6): fam.sh
[[ "$item" =~ ^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/(text_[0-9A-F]{8}|[a-z][a-z0-9_]{0,63})$ ]] || { echo "ERROR: bad item '$item' (an overlay file like st0b/text_80101270, st05/title_intro_raid_scenes, shl_02/aimed_shot)"; exit 2; }
unit=${BASH_REMATCH[1]}; file=${BASH_REMATCH[2]}; key=$unit-$file; tree=$(basename "$W"); wk=$key@$tree   # wk: this worker tree's own state
[ -n "${FAMBF:-}" ] && wk=$key      # family mode (fam.sh calls begin/check with FAMBF set and keeps the file's state in KEY.orig itself): the old per-file names
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)    # splice.py, permfarm.sh (new files) live next to this script
NEARMISS_MAX=${NEARMISS_MAX:-30}; CLAIM_TTL=${CLAIM_TTL:-7200}
f=src/ovl/$unit/$file.c
[ -f "$W/$f" ] || { echo "ERROR: no such file $f"; exit 2; }
# wave 25: the hint manifest (lines SET<TAB>ITEM<TAB>FUNC<TAB>HINT-PATH, written by mkhints25.py, validated and installed by install25.sh next to this script) says
# which functions have a hint (the farm's hits and the improved near-misses); a function that has one goes through cleangate.py at `finish`.  A function the manifest
# does not list has no hint; a function it lists whose hint is missing or unreadable (or a manifest that is missing or malformed) is an ERROR, never "no hint" (r3).
HINT_MANIFEST=${SWARM_HINT_MANIFEST:-$S/hints.manifest}; HSET=; HPATH=
hint_resolve() {   # FUNC: sets HSET (hit|near) and HPATH.  0 = it has a hint; 1 = not in the manifest (outside the hint sets); 2 = ERROR (message printed): fail closed
  local line r; HSET=; HPATH=
  [ -f "$HINT_MANIFEST" ] && [ -r "$HINT_MANIFEST" ] || { echo "GATE: ERROR: the hint manifest $HINT_MANIFEST is missing or unreadable: cannot tell which functions have a hint (fail closed; tell the orchestrator)"; return 2; }
  line=$(awk -F'\t' -v item="$item" -v fn="$1" '/^#/ || NF == 0 {next} NF != 4 || ($1 != "hit" && $1 != "near") {bad = 1; next} {n++} $2 == item && $3 == fn {print $1 "\t" $4; found++}
    END {if (bad || n == 0 || found > 1) exit 2; if (!found) exit 1}' "$HINT_MANIFEST"); r=$?
  [ $r = 1 ] && return 1
  [ $r = 0 ] || { echo "GATE: ERROR: the hint manifest $HINT_MANIFEST is malformed, empty or lists $1 twice (fail closed; tell the orchestrator)"; return 2; }
  HSET=${line%%$'\t'*}; HPATH=${line#*$'\t'}
  [ -f "$HPATH" ] && [ -r "$HPATH" ] || { echo "GATE: ERROR: the manifest lists a $HSET hint for $1 but $HPATH is missing or unreadable (fail closed: not 'no hint'; tell the orchestrator)"; return 2; }
  return 0
}
gate_static() {   # FUNC...: cleangate.py for every function with a hint (0 = all pass; a missing hint or a crashing gate is a rejection)
  local fn r rc=0
  for fn in "$@"; do
    hint_resolve "$fn"; r=$?
    [ $r = 1 ] && continue
    [ $r = 0 ] || { rc=1; continue; }
    $PY "$HERE/cleangate.py" --file "$W/$f" --func "$fn" --hint "$HPATH" --mode "$HSET" 2>&1 | tail -25; [ "${PIPESTATUS[0]}" = 0 ] || rc=1
  done
  return $rc
}
gate_formlint() {   # FUNC...: tools/formlint.py (cwd $W) for every function, any set; exit 1 (a finding) and 2 (an error) both reject
  local fn out r rc=0 elf pe pr
  # fix r1 (faults 3, 4): the same private relink `check` uses (jtdiff.py): the worker tree's own linked overlay is stale whenever the worker edited a file of the unit
  # (workers may not run ninja), and formlint on a stale ELF compares relocations by symbol name (D_800B51B8 vs D_800B51B0+8) where `check` compares addresses.
  # A relink that fails is a rejection (fail closed), never the by-name comparison.
  pe=$(bash "$HERE/privelf.sh" "$item" 2> "$WD/$wk.privelf.err"); pr=$?; elf=$(printf '%s\n' "$pe" | tail -n 1)
  if [ $pr != 0 ] || [ ! -f "$elf" ]; then echo "GATE: the private relink of $item failed (exit $pr), so formlint cannot compare the relocations by address as check does (fail closed; tell the orchestrator): $(tr '\n' ' ' < "$WD/$wk.privelf.err" | cut -c1-300)"; return 1; fi
  for fn in "$@"; do
    out=$(python3 "$HERE/jobpool.py" run 1 -- nice -n 10 $PY tools/formlint.py "$fn" --unit "$item" -j 1 --elf "$elf" 2>&1); r=$?
    printf '%s\n' "$out" | tail -25
    if [ $r != 0 ]; then rc=1; [ $r = 1 ] && echo "GATE: formlint found something in $fn: apply every PLAIN MATCHES variant (check MATCH again); a NEEDED site gets a comment saying what the plain form does instead" || echo "GATE: formlint could not judge $fn (exit $r): fail closed; fix the cause or tell the orchestrator in notes"; fi
  done
  return $rc
}
# fix r4: ONE record of the open function: its snapshot, $WD/$wk.snap.FUNC (the file as it was when `begin FUNC` ran).  The open function IS that file: there is no begun list and no
# .before/.before.func pair to disagree with it (start removes the old ones; nothing reads them).  The snapshot is published by one rename, and removed only after the restore
# (giveup) or the queue publication (finish) has committed; a failed removal is reported as such and the same command again clears it.
snap_state() {   # sets OPEN (the open function, or empty) and SNAP (its file).  0 = none or exactly one snapshot; 2 = more than one (message printed): fail closed
  local s n=0 all=; OPEN=; SNAP=
  for s in "$WD/$wk".snap.*; do [ -e "$s" ] || [ -L "$s" ] || continue; n=$((n + 1)); all="$all $s"; SNAP=$s; OPEN=${s##*/}; OPEN=${OPEN#"$wk".snap.}; done
  [ $n -le 1 ] && return 0
  OPEN=; SNAP=
  echo "ERROR: this worker holds $n snapshots ($all ): the state is inconsistent (a crash or a hand edit); nothing was changed. If the file is wrong, copy the right snapshot over $W/$f and delete the others by hand, or run 'start $item' (it re-syncs the file and clears them)"
  return 2
}
has_c() {   # FILE FUNC: the file holds a C definition of FUNC (positive evidence: a definition line, no INCLUDE_ASM line, a non-empty file); a line missing from a short or unreadable file is no evidence
  [ -s "$1" ] && ! grep -q "^INCLUDE_ASM(.*, $2);" "$1" && grep -E "^[A-Za-z_][^;]*[ *]$2\(" "$1" 2>/dev/null | grep -qv ';[[:space:]]*$'
}
snap_committed() {   # FUNC: it was finished and queued, so its snapshot is only left over.  Evidence is positive only: the queue's record lists it, or the baseline holds its C text (has_c).
                     # A baseline that lacks the INCLUDE_ASM line (truncated, empty, unreadable) proves nothing.
  grep -qxF -- "$1" "$Q"/*."$key".funcs 2>/dev/null || has_c "$WD/$wk.orig" "$1"
}
base_publish() {   # the baseline ($wk.orig) becomes the worker's file as it is now: a copy under a staging name, published by one rename, so a failed copy never leaves a truncated baseline (the old one stays)
  local stage=$WD/$wk.orignew.$$
  cp "$W/$f" "$stage" && mv -f "$stage" "$WD/$wk.orig" || { rm -f "$stage"; return 1; }
}
snap_take() {   # FUNC: `begin`: keep the file as it is now: a copy under a staging name, published by one rename; a failure leaves no snapshot
  local stage=$WD/$wk.snapnew.$$
  cp "$W/$f" "$stage" && mv "$stage" "$WD/$wk.snap.$1" || { rm -f "$stage" "$WD/$wk.snap.$1"; return 1; }
}
snap_drop() {   # FUNC: remove its snapshot (after the restore or the queue publication has committed); 1 = it is still there
  rm -f "$WD/$wk.snap.$1"; [ ! -e "$WD/$wk.snap.$1" ] && [ ! -L "$WD/$wk.snap.$1" ]
}
snap_revert() {   # FUNC: put the file back as `begin FUNC` found it: a plain restore of the snapshot, published by a rename in the file's own directory; a failed copy or rename
                  # leaves the file as it was and the snapshot where it is, and the exit status is the failure's
  local snap=$WD/$wk.snap.$1 stage=$W/$f.revert.$$
  [ -f "$snap" ] || { echo "ERROR: the snapshot of $1 is missing"; return 1; }
  cp "$snap" "$stage" && mv -f "$stage" "$W/$f" || { rm -f "$stage"; echo "ERROR: could not restore $f from the snapshot of $1 (copy or rename failed): the file is as it was"; return 1; }
}
pending() { ls "$Q"/*."$key".patch "$Q"/*."$key".processing 2>/dev/null | head -1; grep -lx "$f" "$Q"/*.files 2>/dev/null | head -1; }   # a family patch lists its files in ID.fam-FID.files
# the function's own asm file: named by its INCLUDE_ASM line (asm/ may hold stale copies from before the split)
asmfile() { local d; d=$(sed -n "s|^INCLUDE_ASM(\"\([^\"]*\)\", $1);.*|\1|p" "$W/$f" | head -1); [ -n "$d" ] && echo "$W/$d/$1.s"; }
# a function that uses a jump table not defined in its own .s (shared, foreign-entry or three-part layout: st0c, st1b) cannot byte-match yet
blocked_jtbl() { local a; a=$(asmfile "$1"); [ -n "$a" ] && [ -f "$a" ] && grep -q 'jtbl_' "$a" && ! grep -q '^dlabel jtbl_' "$a"; }
# Context budget (user 2026-10-10: each Haiku worker under 100k tokens). A worker starts near 38k and each begin/check call adds ~4k,
# so a worker gets BUDGET begin+check calls in all (counted per file, reset by start), then must finish and return.
BUDGET=${BUDGET:-9}; BF=${FAMBF:-$WD/$wk.budget}      # FAMBF: fam.sh counts the calls of a whole bundle in one file
used() { cat "$BF" 2>/dev/null || echo 0; }
spend() { echo $(( $(used) + 1 )) > "$BF"; }
# the score of a check: the number of differing lines in the verdict (0 = MATCH); empty when the output has no verdict. The best-scoring try of a
# function is kept as a patch (before -> the file as it was when scored), so a give-up can hand a near-miss to the permuter farm.
score_of() { local l; l=$(printf '%s\n' "$1" | tail -1); if [[ "$l" == *": MATCH"* ]]; then echo 0; elif [[ "$l" =~ ([0-9]+)\ differing\ lines ]]; then echo "${BASH_REMATCH[1]}"; fi; }
record_cscore() {   # FUNC SCORE: a function with a HIT hint keeps its best CLEAN try (passes cleangate.py) apart from the seeded hint (which MATCHes with score 0 and is not clean)
  local best r; [ "$OPEN" = "$1" ] || return 0
  $PY "$HERE/cleangate.py" --file "$W/$f" --func "$1" --hint "$HPATH" --mode hit --quiet >/dev/null 2>&1; r=$?
  [ $r = 1 ] && return 0                                  # not clean: not a candidate
  [ $r = 0 ] || { echo "ERROR: cleangate.py could not judge $1 against $HPATH (exit $r): no clean candidate is recorded (fail closed; tell the orchestrator)"; return 2; }
  best=$(cat "$WD/$wk.cbest.$1" 2>/dev/null || echo 999999)
  if [ "$2" -lt "$best" ]; then
    echo "$2" > "$WD/$wk.cbest.$1"; diff -u --label "a/$f" --label "b/$f" "$SNAP" "$W/$f" > "$WD/$wk.cbest.$1.patch"; fi
  return 0
}
record_score() {   # FUNC OUTPUT: 0 = done, 2 = the function's hint cannot be resolved or the snapshot state is inconsistent (nothing is recorded)
  local sc best; sc=$(score_of "$2"); [ -n "$sc" ] || return 0
  snap_state || return 2
  hint_resolve "$1"; case $? in
    0) [ "$HSET" = hit ] && { record_cscore "$1" "$sc"; return $?; };;      # wave 25: the clean-candidate lifecycle (no .best snapshot of a seeded hint)
    2) echo "ERROR: $1 has a hint in the manifest that cannot be used: this try is not scored (no near-miss can be kept)"; return 2;;
  esac
  best=$(cat "$WD/$wk.best.$1" 2>/dev/null || echo 999999)
  if [ "$sc" -lt "$best" ] && [ "$OPEN" = "$1" ]; then
    { diff -u --label "a/$f" --label "b/$f" "$SNAP" "$W/$f"; [ $? -le 1 ]; } > "$WD/$wk.best.$1.patch" && echo "$sc" > "$WD/$wk.best.$1" \
      || { rm -f "$WD/$wk.best.$1" "$WD/$wk.best.$1.patch"; echo "ERROR: the snapshot patch of $1 could not be written (diff or its output failed): this try is not kept"; return 2; }
  fi
  return 0
}
# claims (several workers on one file): <WD>/claims/<KEY>/<FUNC> holds "<tree> <epoch>"; `next` takes them under flock
CL=$WD/claims/$key; now() { date +%s; }
live_claims() {   # the functions of this file claimed (and not expired) by any worker
  local c own ts
  for c in "$CL"/func_*; do [ -f "$c" ] || continue; read -r own ts < "$c"; [ $(( $(now) - ${ts:-0} )) -lt "$CLAIM_TTL" ] && basename "$c"; done
}
release_claims() {   # this tree's claims in this file (all, or only the listed functions); the ownership read and the removal are one step under the file's claim lock (the one `next` holds)
  mkdir -p "$CL"
  (
    flock 8
    local c own ts fn; for c in "$CL"/func_*; do [ -f "$c" ] || continue; read -r own ts < "$c"; [ "$own" = "$tree" ] || continue
      if [ $# -eq 0 ]; then rm -f "$c"; else for fn in "$@"; do [ "$(basename "$c")" = "$fn" ] && rm -f "$c"; done; fi; done
  ) 8>"$CL/.lock"
}
claimed_by_other() {   # FUNC: another worker holds an unexpired claim on it (read under the same lock)
  mkdir -p "$CL"
  (
    flock 8
    [ -f "$CL/$1" ] || exit 1
    read -r own ts < "$CL/$1"; [ "$own" != "$tree" ] && [ $(( $(now) - ${ts:-0} )) -lt "$CLAIM_TTL" ] && { echo "$own"; exit 0; }
    exit 1
  ) 8>"$CL/.lock"
}
case "$cmd" in
start)
  # m7-swpipe: no WAIT. The file is synced from the swarm tip (queued patches, this worker's own included, are not in it yet: their functions are
  # claimed/tried, and the daemon splices every patch into the file as it is by then). The tip revision is recorded as the patch's base.
  git -C "$SW" show "$BR:$f" > "$W/$f" || { echo "ERROR: cannot read $f from branch $BR"; exit 2; }
  git -C "$SW" rev-parse --short "$BR" > "$WD/$wk.baserev"
  base_publish || { echo "ERROR: cannot write the baseline $WD/$wk.orig (copy or rename failed): nothing was started"; exit 2; }
  echo 0 > "$BF"; rm -rf "$WD/$unit-$file.$tree.priv" "$WD/$wk".best.* "$WD/$wk".cbest.* "$WD/$wk.before.func" "$WD/$wk.before" "$WD/$wk.begun" "$WD/$wk".snap* "$WD/$wk".orignew.* "$W/$f".revert.*   # the private relink cache of this item (privelf.sh, used by jtdiff.py); the previous worker's near-miss snapshots
  mkdir -p "$CL"; release_claims   # a new worker on this tree: its predecessor's unbegun claims go back
  echo "READY $item: $(grep -c '^INCLUDE_ASM' "$W/$f") functions still INCLUDE_ASM in $W/$f (synced to the swarm tip $(cat "$WD/$wk.baserev"))";;
begin)
  func=${3:?FUNC}; cd "$W" || exit 2
  # fix r4: one open function per worker, and the open function is the one snapshot file.  Any snapshot (registered or not, this function's or another's) refuses the begin with nothing changed (no budget
  # spent, nothing tried, nothing kept); more than one snapshot is an inconsistent state and fails closed.  Family mode (FAMBF, fam.sh) is outside this lifecycle: it takes and checks no snapshot.
  if [ -z "${FAMBF:-}" ]; then snap_state || exit 2; fi
  if [ -z "${FAMBF:-}" ] && [ -n "$OPEN" ]; then
    if snap_committed "$OPEN"; then echo "REFUSED: $OPEN was already finished and QUEUED, but its snapshot ($SNAP) is still there: run 'finish $item $OPEN' to clear it (or 'start $item'), then begin $func. Nothing was changed."
    elif [ "$OPEN" = "$func" ]; then echo "REFUSED: $func is already begun and neither finished nor given up: 'check' it, then 'finish $item $func' (when it MATCHes) or 'giveup $item $func'. Nothing was changed."
    else echo "REFUSED: $OPEN is begun and neither finished nor given up; one function at a time. Run 'finish $item $OPEN' (when it MATCHes) or 'giveup $item $OPEN' first, then begin $func. Nothing was changed."; fi
    exit 2
  fi
  grep -q "^INCLUDE_ASM(.*, $func);" "$f" || { echo "SKIP: $func is not INCLUDE_ASM in $f (already done?)"; exit 3; }
  blocked_jtbl "$func" && { echo "$func" >> "$WD/$key.tried"; echo "SKIP: $func uses a jump table that is not in its own .s (shared or foreign table, layout work pending); put it in failed with reason 'jump table (overlay layout)'"; exit 3; }
  if own=$(claimed_by_other "$func"); then echo "SKIP: $func is claimed by another worker ($own); take your own candidates (S next ITEM N)"; exit 3; fi
  [ "$(used)" -ge $((BUDGET - 3)) ] && { echo "BUDGET: no new function now (context budget $(used)/$BUDGET calls used). Do not begin another: run finish with the functions that MATCH (if any) and return; list the untried candidates in failed with reason 'not attempted: budget'."; exit 3; }
  if [ -n "${FAMBF:-}" ]; then   # family mode: no .snap.* file; the decompile-failure recovery keeps the file in a private temporary that no other command reads
    ftmp=$WD/$key.fambegin.$$; cp "$W/$f" "$ftmp" || { rm -f "$ftmp"; echo "ERROR: cannot keep $f for the decompile-failure recovery (copy failed): nothing was kept and nothing else was changed"; exit 2; }
  else snap_take "$func" || { echo "ERROR: cannot keep the snapshot of $func (copy or rename failed): nothing was kept and nothing else was changed"; exit 2; }; fi
  spend; grep -qx "$func" "$WD/$key.tried" 2>/dev/null || echo "$func" >> "$WD/$key.tried"   # tried = begun (next no longer marks)
  out=$($PY tools/decompile.py "$func" --unit "$item" --write 2>&1); rc=$?
  if [ $rc != 0 ]; then echo "$out" | tail -8
    if [ -n "${FAMBF:-}" ]; then   # family mode: restore from the private temporary (staged copy + rename), then remove it; every failure is reported
      stage=$W/$f.revert.$$; { cp "$ftmp" "$stage" && mv -f "$stage" "$W/$f"; } || { rm -f "$stage"; echo "ERROR: the decompiler failed AND $f could not be put back (copy or rename failed): the file may be changed; run fam-giveup for this family (it restores every file of the family); the private copy is $ftmp (nothing reads it)"; exit 2; }
      rm -f "$ftmp"; [ ! -e "$ftmp" ] || { echo "ERROR: the decompiler failed; $f WAS restored, but the private copy $ftmp could not be removed (nothing reads it; delete it by hand). A new fam-begin works"; exit 2; }
    else
    snap_revert "$func" || { echo "ERROR: the decompiler failed AND $f could not be put back (the reason above): the file may be changed; the snapshot is kept. Run 'giveup $item $func' to restore it (again, until it works)"; exit 2; }
    snap_drop "$func" || { echo "ERROR: the decompiler failed; $f WAS restored, but the snapshot of $func ($WD/$wk.snap.$func) could not be removed, so no function can be begun until it is gone: run 'giveup $item $func' (or 'start $item') to clear it"; exit 2; }
    fi
    echo "SKIP: decompile failed (file unchanged)"; exit 3; fi
  echo "$out" | grep -iE 'warn|M2C|jump table' | head -5
  echo "== C written to $f (diff against the file before; edit it there):"
  diff -U1 "${ftmp:-$WD/$wk.snap.$func}" "$f" | tail -n +3
  echo "== first check:"; out=$(vd "$func" 2>&1 | tail -30); printf '%s\n' "$out"; record_score "$func" "$out"; rs=$?
  if [ -n "${FAMBF:-}" ]; then   # family mode (fam.sh): no snapshot at all (fam-giveup undoes through the family's own record); the private temporary goes now, and a failed removal is reported, not success
    rm -f "$ftmp"; [ ! -e "$ftmp" ] || { echo "ERROR: the function IS begun, but the private copy $ftmp could not be removed (nothing reads it; delete it by hand). The next fam-begin works"; rs=2; }
  fi
  [ $rs = 0 ] || exit 2;;
giveup)
  func=${3:?FUNC}
  snap_state || exit 2
  [ "$OPEN" = "$func" ] || { echo "ERROR: no snapshot for $func (open here: ${OPEN:-nothing})"; exit 2; }
  snap_committed "$func" && { echo "ERROR: $func was already finished and QUEUED; only its snapshot ($SNAP) is left over (giveup would take the queued conversion out of the file). Run 'finish $item $func' to clear it. Nothing was changed."; exit 2; }
  # fix r4: the restore first (a failure keeps everything: the snapshot, the near-miss data, the claim; run giveup again), the snapshot's removal right after it has committed
  snap_revert "$func" || { echo "ERROR: could not put $f back (the reason above): the file is NOT reverted and the snapshot is kept; giveup again, or restore the INCLUDE_ASM line of $func by hand"; exit 2; }
  snap_drop "$func" || { echo "ERROR: $f WAS restored, but the snapshot of $func ($SNAP) could not be removed, so no function can be begun until it is gone; nothing else was done: run 'giveup $item $func' again (or 'start $item') to clear it"; exit 2; }
  # near-miss capture: the best try of this function that was checked, if it left at most NEARMISS_MAX differing lines
  # wave 25: a function with a HIT hint exports its best CLEAN try (.cbest.*), never .best.* (there is none: the seeded hint is not a near-miss); no clean try = nothing.
  # A function whose hint the manifest lists but cannot be read exports nothing at all (hint_resolve 2) and the command ends with exit 2 after the revert.
  hint_resolve "$func"; hr=$?; bn=best; [ $hr = 0 ] && [ "$HSET" = hit ] && bn=cbest
  nm=$WD/nearmiss; best=$(cat "$WD/$wk.$bn.$func" 2>/dev/null || echo ""); [ $hr = 2 ] && best=
  if [ -n "$best" ] && [ "$best" -le "$NEARMISS_MAX" ] && [ -s "$WD/$wk.$bn.$func.patch" ]; then
    mkdir -p "$nm"; old=$(sed -n 's/^score=\([0-9]*\) .*/\1/p' "$nm/$key-$func.score" 2>/dev/null)
    if [ -z "$old" ] || [ "$best" -lt "$old" ]; then
      cp "$WD/$wk.$bn.$func.patch" "$nm/$key-$func.patch"
      $PY "$HERE/splice.py" --snippet "$nm/$key-$func.patch" "$func" > "$nm/$key-$func.c" 2>/dev/null
      echo "score=$best item=$item func=$func base=$(cat "$WD/$wk.baserev" 2>/dev/null) tree=$tree at=$(date +%FT%T)" > "$nm/$key-$func.score"
      echo "NEARMISS $func: best $( [ $bn = cbest ] && echo 'CLEAN ')try left $best differing lines (kept for the permuter farm)"
    fi
  elif [ $hr = 2 ]; then echo "ERROR $func: its hint is listed in the manifest but cannot be used: nothing is exported as a near-miss (tell the orchestrator)"
  elif [ $bn = cbest ]; then echo "NOCLEAN $func: no clean try within $NEARMISS_MAX differing lines was checked: nothing is kept for the farm (the permuter's own source stays where it is)"; fi
  rm -f "$WD/$wk.best.$func" "$WD/$wk.best.$func.patch" "$WD/$wk.cbest.$func" "$WD/$wk.cbest.$func.patch"
  release_claims "$func"
  echo "REVERTED $func: the file is as it was before 'begin $item $func'"
  if [ "$hr" = 2 ]; then exit 2; fi;;
check)
  func=${3:?FUNC}
  [ "$(used)" -ge $((BUDGET + 2)) ] && { echo "BUDGET: no more checks (context budget used up). If $func does not MATCH, run giveup $item $func; then finish with the functions that MATCH and return."; exit 3; }
  spend; cd "$W" && out=$(vd "$func" 2>&1 | tail -25); printf '%s\n' "$out"; record_score "$func" "$out"; rs=$?
  [ "$(used)" -ge "$BUDGET" ] && echo "BUDGET: $(used)/$BUDGET calls used. At most $((BUDGET + 2 - $(used))) more check(s); then giveup this function unless it MATCHes, finish, and return."
  if [ "$rs" != 0 ]; then exit 2; fi;;
finish)
  shift 2; [ $# -ge 1 ] || { echo "ERROR: name the functions"; exit 2; }
  [ -s "$WD/$wk.orig" ] || { echo "ERROR: run start first (the baseline $WD/$wk.orig is missing or empty)"; exit 2; }
  snap_state || exit 2
  # fix r4: a finish that was queued but could not remove the snapshot (or update the baseline) is completed by running it again: it only clears what is left over
  if [ -n "$OPEN" ] && printf '%s\n' "$@" | grep -qxF -- "$OPEN" && snap_committed "$OPEN"; then
    [ $# = 1 ] || { echo "ERROR: $OPEN was already QUEUED and only its snapshot is left over: run 'finish $item $OPEN' alone to clear it, then finish the others. Nothing was changed."; exit 2; }
    # fix r5: the baseline is repaired (staged copy + rename) unless it already holds the C text of $OPEN, and checked again before anything is dropped
    has_c "$W/$f" "$OPEN" || { echo "ERROR: $OPEN is listed as QUEUED, but $W/$f has no C definition of it (edited since?): nothing was changed; run 'start $item' to re-sync the file"; exit 2; }
    if ! has_c "$WD/$wk.orig" "$OPEN"; then base_publish || { echo "ERROR: $OPEN is QUEUED, but the baseline $WD/$wk.orig could not be updated (the old one is intact): run 'finish $item $OPEN' again"; exit 2; }; fi
    has_c "$WD/$wk.orig" "$OPEN" || { echo "ERROR: $OPEN is QUEUED, but the baseline $WD/$wk.orig still does not hold it: the snapshot is kept; run 'start $item'"; exit 2; }
    snap_drop "$OPEN" || { echo "ERROR: $OPEN is QUEUED, but its snapshot ($SNAP) still could not be removed: run 'finish $item $OPEN' again (or 'start $item')"; exit 2; }
    release_claims "$OPEN"; echo "CLEARED $OPEN: it was already QUEUED; its leftover snapshot is gone, the next function can be begun"; exit 0
  fi
  cd "$W" || exit 2; bad=0
  if ! git diff --quiet HEAD -- include src/main config tools; then echo "FAIL: edits outside $f (headers/main/config/tools) are not allowed; undo them:"; git diff --stat HEAD -- include src/main config tools; exit 1; fi
  for fn in "$@"; do v=$(vd "$fn" 2>&1 | tail -1); echo "$v"; [[ "$v" == *": MATCH"* ]] || bad=1
    grep -q "^INCLUDE_ASM(.*, $fn);" "$f" && { echo "FAIL: $fn is still INCLUDE_ASM"; bad=1; }; done
  [ $bad = 0 ] || { echo "FAIL: every listed function must MATCH and be C"; exit 1; }
  # the INCLUDE_ASM set may only lose exactly the listed functions
  diffset=$(comm -3 <(grep -o '^INCLUDE_ASM(.*' "$WD/$wk.orig" | sed 's/.*, \(func_[0-9A-Fa-f]*\));/\1/' | sort) <(grep -o '^INCLUDE_ASM(.*' "$f" | sed 's/.*, \(func_[0-9A-Fa-f]*\));/\1/' | sort) | tr -d '\t' | sort)
  want=$(printf '%s\n' "$@" | sort)
  [ "$diffset" = "$want" ] || { echo "FAIL: INCLUDE_ASM lines changed: expected exactly [$*] removed, got [$(echo $diffset)]"; exit 1; }
  grep -q 'NON_MATCHING' "$f" && ! grep -q 'NON_MATCHING' "$WD/$wk.orig" && { echo "FAIL: no NON_MATCHING here (MATCHING only)"; exit 1; }
  # wave 25 (review finding 4): the cleanliness gate, fail-closed. A function that has a hint must not be the hint (unchanged or nearly so) and must carry none of the
  # permuter's tells (cleangate.py header); formlint is run for every function of every set. Nothing is queued unless both pass.
  gate_static "$@" || { echo "FAIL: cleanliness gate (the GATE lines above): the permuter's source is not committable as it is; make it clean C (hit brief, \"Cleaning a hit\"), or keep one oddity with a comment saying why, check MATCH again and rerun finish"; exit 1; }
  # guard (b) (header pass 4): a C function the file already had must still be defined (wave 13: a patch dropped 3 definitions that a data table still points to)
  $PY "$S/defgone.py" "$WD/$wk.orig" "$f" "$@" || { echo "FAIL: you removed a function that was already C; put it back exactly as it was (only the listed functions may turn from INCLUDE_ASM into C)"; exit 1; }
  $PY "$S/declcheck.py" "$W" "$f" "$WD/$wk.orig" "$@" || { echo "FAIL: declaration check (copy the definition's prototype exactly, cast at the call)"; exit 1; }
  # the other files of this overlay (swarm tip, not the worker tree: other workers edit them): one declaration per global, compatible
  od=$WD/$wk.others; rm -rf "$od"; mkdir -p "$od"
  for o in $(git -C "$SW" ls-tree --name-only "$BR" "src/ovl/$unit/" | grep '\.c$'); do [ "$o" = "$f" ] || git -C "$SW" show "$BR:$o" > "$od/$(basename "$o")"; done
  $PY "$S/xdeclcheck.py" "$WD/$wk.orig" "$f" "$od" || { echo "FAIL: cross-file declaration check (a global or function declared in another file of $unit must have the same type there: copy that declaration exactly)"; exit 1; }
  $PY "$S/extentlint.py" "$WD/$wk.orig" "$f" "$@" || { echo "FAIL: the LINT lines above break the 64-bit PC build's rules (worker brief, \"Storage and shifts\"): fix each as it says, check MATCH again and rerun finish"; exit 1; }
  gate_formlint "$@" || { echo "FAIL: formlint gate (every function of every set; see the GATE lines above)"; exit 1; }
  # tablecheck reads every .c of the overlay: use a scratch root with the swarm-tip versions of the other files (another worker may have one half edited)
  tr=$WD/$wk.tcroot; rm -rf "$tr"; mkdir -p "$tr/src/ovl/$unit"; ln -s "$W/include" "$tr/include"; ln -s "$W/src/main" "$tr/src/main"
  cp "$od"/*.c "$tr/src/ovl/$unit/" 2>/dev/null; cp "$f" "$tr/src/ovl/$unit/"
  tc=$(python3 "$HERE/jobpool.py" run 1 -- nice -n 10 $PY tools/tablecheck.py --root "$tr" --unit "$unit" --funcs "$@" 2>&1); tcrc=$?
  if [ $tcrc = 1 ]; then echo "$tc" | grep ' is called through '; echo "FAIL: a converted function is called through a table (or record handler word) with another function type: define it with exactly that type (the table's record pointer as the parameter, unused parameters kept, the same return type), cast to the record view you need inside the body; then check MATCH again"; exit 1; fi
  [ $tcrc = 0 ] || { echo "$tc" | tail -3; echo "FAIL: tablecheck setup error (tell the orchestrator in notes)"; exit 1; }
  # every other C function of this file whose text changed (a signature or cast fix for tablecheck/declcheck) must still MATCH
  changed=$($PY - "$WD/$wk.orig" "$f" "$@" <<'PYEOF'
import re, sys
def bodies(p):
    t = open(p).read(); d = {}
    for m in re.finditer(r"^[A-Za-z][^;{}\n]*\b(?!(?:if|for|while|switch|return|sizeof|else|do)\b)([A-Za-z_]\w*)\([^;{}]*\)\s*\{(?:[^\n]*\}[ \t]*$|.*?^\})", t, re.M | re.S):
        d[m.group(1)] = m.group(0)
    return d
a, b = bodies(sys.argv[1]), bodies(sys.argv[2])
out = [fn for fn in b if fn in a and a[fn] != b[fn] and fn not in sys.argv[3:]]
# a declaration/typedef line outside the bodies that was removed or changed: re-check every old C function using a name on it
def outside(p, d):
    t = open(p).read()
    for v in d.values(): t = t.replace(v, "")
    return set(l.strip() for l in t.splitlines() if l.strip() and not l.startswith("INCLUDE_ASM"))
gone = outside(sys.argv[1], a) - outside(sys.argv[2], b)
names = set(n for l in gone for n in re.findall(r"\b(?:D_[0-9A-Fa-f]+|jtbl_\w+|func_[0-9A-Fa-f]+|[A-Z][A-Za-z0-9_]*[a-z][A-Za-z0-9_]*)\b", l))
out += [fn for fn in b if fn in a and fn not in out and fn not in sys.argv[3:] and any(re.search(r"\b" + n + r"\b", b[fn]) for n in names)]
print(" ".join(out))
PYEOF
)
  for fn in $changed; do v=$(vd "$fn" 2>&1 | tail -1); echo "$v (already C, changed by you)"
    [[ "$v" == *": MATCH"* ]] || { echo "FAIL: you changed $fn, which was already MATCHING C, and it no longer matches. Put it back as it was, and never change the type of an existing extern or typedef another C function uses (declare what you need with the existing type and cast at the use) (for a handler type use the table's parameter type and cast inline, ((StgRec *)h)->field, not a local StgRec *arg0 = (StgRec *)h;), check MATCH again and rerun finish"; exit 1; }; done
  # guard (a) (header pass 4): the unit's payload, linked from private objects (the worker tree's build dir is not touched, so parallel workers do not race), must hash as
  # the original: catches a link error (an undefined reference) and rodata drift (a jump table or string dropped from INCLUDE_RODATA) that per-function MATCH cannot see
  pl=$(bash "$HERE/payloadcheck.sh" "$item" "$W/$f" 2>&1); plrc=$?; echo "$pl" | tail -4
  [ $plrc = 0 ] || { echo "FAIL: the overlay no longer links to the original bytes (see the payloadcheck line above): keep every INCLUDE_RODATA line and every definition the file had; a function that uses a jump table, string or constant of its own must keep its rodata in the same order"; exit 1; }
  out=$(python3 "$HERE/jobpool.py" run 1 -- $PY tools/pc/pc_check.py -j 1 "$f" 2>&1); rc=$?; echo "$out" | tail -3
  [ $rc = 0 ] || { echo "FAIL: pc-check (the PC build compiles this file 64-bit; fix the C)"; exit 1; }
  id=$(date +%s%N); diff -u --label "a/$f" --label "b/$f" "$WD/$wk.orig" "$f" > "$Q/$id.$key.tmp"
  printf '%s\n' "$@" > "$Q/$id.$key.funcs"; echo "base=$(cat "$WD/$wk.baserev" 2>/dev/null) tree=$tree" > "$Q/$id.$key.meta"
  mv "$Q/$id.$key.tmp" "$Q/$id.$key.patch" || { rm -f "$Q/$id.$key.tmp" "$Q/$id.$key.funcs" "$Q/$id.$key.meta"; echo "ERROR: could not publish the patch (rename failed): nothing was queued, the snapshot is kept; run finish again"; exit 2; }
  base_publish || { echo "ERROR: QUEUED $id.$key: $*, but the baseline $WD/$wk.orig could not be updated; the snapshot is kept: run 'finish $item $*' again to complete it (it queues nothing twice)"; exit 2; }
  for fn in "$@"; do rm -f "$WD/$wk.best.$fn" "$WD/$wk.best.$fn.patch" "$WD/$wk.cbest.$fn" "$WD/$wk.cbest.$fn.patch"; done; release_claims "$@"; if [ -n "$OPEN" ] && printf '%s\n' "$@" | grep -qxF -- "$OPEN"; then snap_drop "$OPEN" || { echo "ERROR: QUEUED $id.$key: $*, but the snapshot of $OPEN ($SNAP) could not be removed, so no function can be begun until it is gone: run 'finish $item $OPEN' again (it queues nothing twice) or 'start $item' to clear it"; exit 2; }; fi   # finished: not a near-miss any more (the claim stays until the daemon has integrated it: the queue lists the function)
  echo "QUEUED $id.$key: $*";;
gate)
  # wave 25: the cleanliness gate and formlint of `finish`, without queueing anything (run it when the functions MATCH, before finish)
  shift 2; [ $# -ge 1 ] || { echo "ERROR: name the functions"; exit 2; }
  cd "$W" || exit 2
  gate_static "$@" && gate_formlint "$@" || { echo "FAIL: the gate rejects (see the GATE lines)"; exit 1; }
  echo "GATE: ok for $*";;
next)
  [ -f "$S/DRAIN" ] && { [ ! -s "$S/DRAIN" ] || grep -qxE "$unit|$item" "$S/DRAIN"; } && { echo "NONE: no candidates left in $item (paused: swarm load)"; exit 0; }
  n=${3:-7}; WL=${WORKLIST:-$S/worklist.json}; mkdir -p "$CL"
  exec 8>"$CL/.lock"; flock 8     # the whole pick is one step: two workers of this file get disjoint candidates
  # taken: begun before (tried), claimed by a worker, or in a queued/processing patch of this file
  tried=$(cat "$WD/$unit.tried" "$WD/$key.tried" "$Q"/*."$key".funcs 2>/dev/null; live_claims)
  tried=$(printf '%s\n' "$tried" | sort -u)
  # worklist.json: [{"unit": ITEM, "funcs": [[func, bytes], ...]}], smallest first; blocked jump-table functions are left out here as well
  cands=$($PY - "$WL" "$item" "$W/$f" <<'PYEOF'
import json, sys, re
wl, item, src = sys.argv[1:4]
funcs = next((u["funcs"] for u in json.load(open(wl)) if u["unit"] == item), [])
asm = set(re.findall(r"^INCLUDE_ASM\(.*, (func_[0-9A-Fa-f]+)\);", open(src).read(), re.M))
for fn, b in funcs:
    if fn in asm: print(fn, b)
PYEOF
)
  pick=""; c=0
  while read -r fn b; do
    [ -z "$fn" ] && continue; grep -qx "$fn" <<<"$tried" && continue; blocked_jtbl "$fn" && continue
    pick="$pick${pick:+, }$fn ($b bytes)"; echo "$tree $(now)" > "$CL/$fn"; c=$((c + 1)); [ $c -ge "$n" ] && break
  done <<<"$cands"
  if [ -n "$pick" ]; then echo "CANDIDATES $pick"; else echo "NONE: no candidates left in $item"; fi;;
release)
  release_claims; echo "RELEASED: the unbegun candidates of $item claimed by $tree are free again";;
*) echo "usage: swarm.sh start|begin|check|giveup|gate|finish|next|release ITEM ..."; exit 2;;
esac
