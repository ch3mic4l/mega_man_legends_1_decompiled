#!/bin/bash
# Haiku swarm integration daemon (local orchestration, not committed): applies queued patches to ~/MML1-swarm one at a
# time and commits each after `make check` and `make pc-check` pass; else rejects it. Stops when .team/swarm/STOP exists.
set -u
I=$HOME/MML1-swarm; S=$HOME/MML1/.team/swarm; Q=$S/queue; LOG=$S/daemon.log
cd "$I" || exit 2
say() { echo "$(date +%T) $*" | tee -a "$LOG"; }
# The PC functional tests of the overlays a patch touches (wave 6c: a C function that a wrapped/doubled callee now shadows broke `make pc-test` unseen). Runs the configure
# guard (tools/pc/configure_pc.py: check_wrap_reach), builds pc_functest and runs the tests named <unit>_* in src/pc/functest/main.c for each patched unit; a unit
# without such a test costs only the guard. Sets FTMSG on failure. Measured 2026-10-12 on the match tree: an st05 patch costs ~95 s in all (configure, an incremental pc_functest build,
# the six st05 tests), other overlays seconds; the whole `make pc-test` is 12.5 min, almost all of it the other 160 functions' tests, so it is not run per patch.
ftest() {
  FTMSG=""
  [ -f tools/pc/configure_pc.py ] || return 0
  local units="$1" names="" u n out
  for u in $units; do names="$names $(grep -oE "\"${u}_[A-Za-z0-9_]+\"" src/pc/functest/main.c 2>/dev/null | tr -d '"')"; done
  if ! out=$(nice -n 10 .venv/bin/python tools/pc/configure_pc.py 2>&1); then FTMSG="pc configure: $(echo "$out" | head -3 | cut -c1-400 | tr '\n' ' ')"; return 1; fi
  names=$(echo $names)
  [ -z "$names" ] && return 0
  if ! nice -n 10 ninja -f build/pc/build.ninja -j8 build/pc/pc_functest > "$S/work/pcft-build.log" 2>&1; then FTMSG="pc_functest does not build: $(tail -3 "$S/work/pcft-build.log" | cut -c1-300 | tr '\n' ' ')"; return 1; fi
  for n in $names; do
    if ! timeout 900 build/pc/pc_functest --only "$n" > "$S/work/pcft-$n.log" 2>&1; then FTMSG="pc_functest --only $n: $(grep -E 'FAIL|abort|ps1_to_host' "$S/work/pcft-$n.log" | head -3 | cut -c1-300 | tr '\n' ' ')"; return 1; fi
  done
  return 0
}
# wave 21: the apply-class families (apply21.py, no agent) are tagged as such; everything else with SWARM_MODEL
model_of() { if [ -n "$1" ] && grep -qx "$1" "$S/apply21.fids" 2>/dev/null; then echo "famapply script, no agent"; else echo "${SWARM_MODEL:-Haiku 5.5}"; fi; }
say "daemon start at $(git rev-parse --short HEAD)"
while [ ! -e "$S/STOP" ]; do
  p=$(ls "$Q"/*.patch 2>/dev/null | head -1)
  if [ -z "$p" ]; then sleep 5; continue; fi
  base=${p%.patch}; id=$(basename "$base"); key=${id#*.}
  if [ -f "$base.files" ]; then
    # a family patch (wave 6): ID.fam-FID.patch spans several files, ID.fam-FID.files lists them, ID.fam-FID.funcs holds "ITEM FUNC" lines
    mv "$p" "$base.processing"; files=$(cat "$base.files"); nf=$(wc -l < "$base.funcs"); rep=$(head -1 "$base.funcs" | awk '{print $2}'); fid=${key#fam-}
    freject() { git checkout -q -- $files; mv "$base.processing" "$S/rejected/$id.patch"; mv "$base.funcs" "$S/rejected/$id.funcs"; mv "$base.files" "$S/rejected/$id.files"
                echo "$1" > "$S/rejected/$id.reason"; say "REJECT $id ($rep family, $nf functions): $1"; }
    if [ -n "$(git status --porcelain --untracked-files=no)" ]; then say "STOP: integration tree not clean"; break; fi
    if ! git apply "$base.processing" 2>"$S/work/apply.err"; then freject "does not apply: $(head -2 "$S/work/apply.err" | tr '\n' ' ')"; continue; fi
    bad=""
    for f in $files; do unit=$(echo "$f" | cut -d/ -f3); od=$S/work/daemon.others; rm -rf "$od"; mkdir -p "$od"; for o in src/ovl/$unit/*.c; do [ "$o" = "$f" ] || cp "$o" "$od/"; done
      git show "HEAD:$f" > "$S/work/daemon.head.c"
      if ! xo=$(python3 "$S/xdeclcheck.py" "$S/work/daemon.head.c" "$f" "$od" 2>&1); then bad="cross-file declaration in $f: $(echo "$xo" | head -2 | tr '\n' ' ')"; break; fi; done
    if [ -n "$bad" ]; then freject "$bad"; continue; fi
    if ! nice -n 10 make check > "$S/work/check.log" 2>&1; then freject "make check: $(grep -vE '^\[|^ninja' "$S/work/check.log" | tail -3 | tr '\n' ' ')"; continue; fi
    if ! nice -n 10 make pc-check > "$S/work/pccheck.log" 2>&1; then freject "pc-check: $(tail -3 "$S/work/pccheck.log" | tr '\n' ' ')"; continue; fi
    if ! ftest "$(awk '{print $1}' "$base.funcs" | cut -d/ -f1 | sort -u | tr '\n' ' ')"; then freject "$FTMSG"; continue; fi
    # tablecheck on the whole integrated family (all converted functions selected, the tree as it is now: closes the race with another file of the overlay integrated after the worker's check)
    if ! tco=$(W=$I PY=$I/.venv/bin/python TMPD=$S/work/daemon.famtable bash "$S/famtable.sh" "$base.funcs" 2>&1); then freject "tablecheck on the family: $(echo "$tco" | head -3 | tr '\n' ' ')"; continue; fi
    units=$(awk '{print $1}' "$base.funcs" | cut -d/ -f1 | sort -u | sed 's/^shl_.*/shl/; s/^support/sup/' | sort -u | tr '\n' ' ' | sed 's/ $//; s/ /, /g')
    git add $files
    if ! git commit -q -m "[stage] $rep family: $nf copies to MATCHING C ($units; swarm, $(model_of "$fid"))

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_017P4y4csdPzCAAiwfqxQsBb" 2> "$S/work/commit.err"; then
      git reset -q HEAD -- $files; freject "commit refused (hook?): $(tail -2 "$S/work/commit.err" | tr '\n' ' ')"; continue; fi
    mv "$base.processing" "$S/done/$id.patch"; mv "$base.funcs" "$S/done/$id.funcs"; mv "$base.files" "$S/done/$id.files"
    say "OK $(git rev-parse --short HEAD) $key: $rep family, $nf functions in $(echo $files | wc -w) files"
    continue
  fi
  unit=${key%%-*}; f=src/ovl/$unit/${key#*-}.c   # key = <overlay>-<file> (st0b-scene_and_near_actors)
  mv "$p" "$base.processing"; funcs=$(tr '\n' ' ' < "$base.funcs" | sed 's/ $//')
  reject() { git checkout -q -- "$f"; mv "$base.processing" "$S/rejected/$id.patch"; mv "$base.funcs" "$S/rejected/$id.funcs"
             echo "$1" > "$S/rejected/$id.reason"; say "REJECT $id ($funcs): $1"; }
  if [ -n "$(git status --porcelain --untracked-files=no)" ]; then say "STOP: integration tree not clean"; break; fi
  if ! git apply "$base.processing" 2>"$S/work/apply.err"; then reject "does not apply: $(head -2 "$S/work/apply.err" | tr '\n' ' ')"; continue; fi
  # cross-file declaration rule against the tree as it is now (closes the race with a patch of another file of the overlay integrated meanwhile)
  od=$S/work/daemon.others; rm -rf "$od"; mkdir -p "$od"; for o in src/ovl/$unit/*.c; do [ "$o" = "$f" ] || cp "$o" "$od/"; done
  git show "HEAD:$f" > "$S/work/daemon.head.c"
  if ! xo=$(python3 "$S/xdeclcheck.py" "$S/work/daemon.head.c" "$f" "$od" 2>&1); then reject "cross-file declaration: $(echo "$xo" | head -2 | tr '\n' ' ')"; continue; fi
  if ! nice -n 10 make check > "$S/work/check.log" 2>&1; then reject "make check: $(grep -vE '^\[|^ninja' "$S/work/check.log" | tail -3 | tr '\n' ' ')"; continue; fi
  if ! nice -n 10 make pc-check > "$S/work/pccheck.log" 2>&1; then reject "pc-check: $(tail -3 "$S/work/pccheck.log" | tr '\n' ' ')"; continue; fi
  if ! ftest "$unit"; then reject "$FTMSG"; continue; fi
  case $unit in st*) tag="[$unit]";; shl_*) tag="[shl]";; support) tag="[sup]";; esac
  [ "$tag" = "[shl]" ] && sub="$unit: " || sub=""
  [ "${key#*-}" = text ] || sub="${sub}${key#*-}: "
  git add "$f"
  if ! git commit -q -m "$tag ${sub}$(echo $funcs | sed 's/ /, /g') to MATCHING C (swarm, ${SWARM_MODEL:-Haiku 5.5})

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_017P4y4csdPzCAAiwfqxQsBb" 2> "$S/work/commit.err"; then
    git reset -q HEAD -- "$f"; reject "commit refused (hook?): $(tail -2 "$S/work/commit.err" | tr '\n' ' ')"; continue; fi
  mv "$base.processing" "$S/done/$id.patch"; mv "$base.funcs" "$S/done/$id.funcs"
  say "OK $(git rev-parse --short HEAD) $key: $funcs"
done
say "daemon stop"
