#!/bin/bash
# famverify.sh UNIT/FILE ORIG FUNC...   the checks of `swarm.sh finish` for ONE file, usable on any worktree (the swarm tree, the match tree).
#   env: W    worktree holding the edited file (default ~/MML1-swarmw)
#        REF  git dir whose REFREV holds the other files of the overlay (default ~/MML1-swarm, REFREV swarm)
#        REFREV
#        TMPD scratch dir (default $S/work/verify.$$)
#   ORIG     a copy of the file as it was before the edit (the INCLUDE_ASM set may only lose FUNC...)
# Prints MATCH lines and FAIL lines; exit 0 only if every function MATCHes, is C, and every lint passes. The other files' state is read
# from REF:REFREV, never from W (other workers edit those). pc_check runs on the worktree file (64-bit compile).
set -u
S=$HOME/MML1/.team/swarm; W=${W:-$HOME/MML1-swarmw}; PY=$W/.venv/bin/python; REF=${REF:-$HOME/MML1-swarm}; REFREV=${REFREV:-swarm}
item=${1:?UNIT/FILE}; orig=${2:?ORIG}; shift 2
[[ "$item" =~ ^(st[0-9a-f]{2}|shl_[0-9a-f]{2}|support)/(text_[0-9A-F]{8}|[a-z][a-z0-9_]{0,63})$ ]] || { echo "ERROR: bad item $item"; exit 2; }
unit=${BASH_REMATCH[1]}; f=src/ovl/$unit/${BASH_REMATCH[2]}.c; T=${TMPD:-$S/work/verify.$$}; mkdir -p "$T"; cd "$W" || exit 2
bad=0
for fn in "$@"; do v=$($PY "$S/jtdiff.py" "$W" "$fn" "$item" 2>&1 | tail -1); echo "$v"; [[ "$v" == *": MATCH"* ]] || bad=1
  grep -q "^INCLUDE_ASM(.*, $fn);" "$f" && { echo "FAIL: $fn is still INCLUDE_ASM"; bad=1; }; done
[ $bad = 0 ] || { echo "FAIL: every listed function must MATCH and be C"; exit 1; }
diffset=$(comm -3 <(grep -o '^INCLUDE_ASM(.*' "$orig" | sed 's/.*, \(func_[0-9A-Fa-f]*\));/\1/' | sort) <(grep -o '^INCLUDE_ASM(.*' "$f" | sed 's/.*, \(func_[0-9A-Fa-f]*\));/\1/' | sort) | tr -d '\t' | sort)
want=$(printf '%s\n' "$@" | sort)
[ "$diffset" = "$want" ] || { echo "FAIL: INCLUDE_ASM lines changed: expected exactly [$*] removed, got [$(echo $diffset)]"; exit 1; }
grep -q 'NON_MATCHING' "$f" && ! grep -q 'NON_MATCHING' "$orig" && { echo "FAIL: no NON_MATCHING here (MATCHING only)"; exit 1; }
$PY "$S/declcheck.py" "$W" "$f" "$orig" "$@" || { echo "FAIL: declaration check (copy the definition's prototype exactly, cast at the call)"; exit 1; }
od=$T/others; rm -rf "$od"; mkdir -p "$od"
for o in $(git -C "$REF" ls-tree --name-only "$REFREV" "src/ovl/$unit/" | grep '\.c$'); do [ "$o" = "$f" ] || git -C "$REF" show "$REFREV:$o" > "$od/$(basename "$o")"; done
$PY "$S/xdeclcheck.py" "$orig" "$f" "$od" || { echo "FAIL: cross-file declaration check (a global or function declared in another file of $unit must have the same type there: copy that declaration exactly)"; exit 1; }
$PY "$S/extentlint.py" "$orig" "$f" "$@" || { echo "FAIL: the LINT lines above break the 64-bit PC build's rules (worker brief, \"Storage and shifts\"): fix each as it says, check MATCH again and rerun finish"; exit 1; }
tr=$T/tcroot; rm -rf "$tr"; mkdir -p "$tr/src/ovl/$unit"; ln -s "$W/include" "$tr/include"; ln -s "$W/src/main" "$tr/src/main"
cp "$od"/*.c "$tr/src/ovl/$unit/" 2>/dev/null; cp "$f" "$tr/src/ovl/$unit/"
tc=$($PY tools/tablecheck.py --root "$tr" --unit "$unit" --funcs "$@" 2>&1); tcrc=$?
if [ $tcrc = 1 ]; then echo "$tc" | grep ' is called through '; echo "FAIL: a converted function is called through a table (or record handler word) with another function type: define it with exactly that type (the table's record pointer as the parameter, unused parameters kept, the same return type), cast to the record view you need inside the body; then check MATCH again"; exit 1; fi
[ $tcrc = 0 ] || { echo "$tc" | tail -3; echo "FAIL: tablecheck setup error (tell the orchestrator in notes)"; exit 1; }
changed=$($PY "$S/changedc.py" "$orig" "$f" "$@")
for fn in $changed; do v=$($PY "$S/jtdiff.py" "$W" "$fn" "$item" 2>&1 | tail -1); echo "$v (already C, changed by you)"
  [[ "$v" == *": MATCH"* ]] || { echo "FAIL: you changed $fn, which was already MATCHING C, and it no longer matches. Put it back as it was, and never change the type of an existing extern or typedef another C function uses (declare what you need with the existing type and cast at the use), check MATCH again and rerun finish"; exit 1; }; done
out=$($PY tools/pc/pc_check.py "$f" 2>&1); rc=$?; echo "$out" | tail -3
[ $rc = 0 ] || { echo "FAIL: pc-check (the PC build compiles this file 64-bit; fix the C)"; exit 1; }
echo "VERIFIED $item: $*"
