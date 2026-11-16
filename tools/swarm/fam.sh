#!/bin/bash
# Haiku swarm, wave 6: FAMILY mode (local orchestration, not committed). A family is functions of identical asm in several overlay files; one
# worker matches the representative in its file, `fam-apply` copies the C into every other member (famapply.py renames the symbols by position)
# and checks each, `fam-finish` queues ONE patch spanning the files. Called as `swarm.sh fam-CMD ...` (swarm.sh hands over to this script).
#   fam-start BUNDLE     claim the files of the bundle's families (waits while a patch of one is in the queue), sync them to the swarm tip
#   fam-next BUNDLE      the next family of the bundle not begun yet (CANDIDATE FID ...) or NONE
#   fam-begin FID        m2c's C for the representative, in its file; prints the change and the first diff (counts one call)
#   fam-check FID [N]    diff the representative (N=0, default) or copy N against the original (counts one call)
#   fam-apply FID        the representative's C into every copy; each copy checked; a copy that does not MATCH is put back (counts one call)
#   fam-finish FID       verify every converted function in every touched file and queue the one patch
#   fam-giveup FID       put every file of the family back as it was after the last finished family
# State in work/: fam.tried (FID of every family begun), fam-FID.done (converted functions: ITEM FUNC), BUNDLE.budget (calls of the bundle),
# KEY.orig (the file as of the last finish/start). Specs: fam/FID.spec ("bundle B", "size N", "rep ITEM FUNC", "copy ITEM FUNC"...), fam/B.bundle.
set -u
W=${W:-${SWARM_W:-$HOME/MML1-swarmw}}; S=${S:-$HOME/MML1/.team/swarm}; Q=$S/queue; PY=${PY:-$W/.venv/bin/python}; SW=${SW:-$HOME/MML1-swarm}; SH="bash $S/swarm.sh"   # env: the tests run this on a fixture
cmd=${1:-}; arg=${2:-}
BUDGET=${BUDGET:-9}
keyof() { local u=${1%%/*} fl=${1#*/}; echo "$u-$fl"; }
filef() { echo "src/ovl/$1.c"; }
spec() { echo "$S/fam/$1.spec"; }
bundle_of() { sed -n 's/^bundle //p' "$(spec "$1")"; }
budget_file() { echo "$S/work/bundle-$(bundle_of "$1").budget"; }
used() { cat "$1" 2>/dev/null || echo 0; }
need_spec() { [ -f "$(spec "$arg")" ] || { echo "ERROR: no family $arg"; exit 2; }; }
items_of() { sed -n 's/^\(rep\|copy\) \([^ ]*\) .*/\2/p' "$(spec "$1")" | sort -u; }
member() { sed -n "s/^\(rep\|copy\) \([^ ]*\) \(func_[0-9A-Fa-f]*\)\$/\2 \3/p" "$(spec "$1")" | sed -n "$(( ${2:-0} + 1 ))p"; }   # line N of rep+copies: "ITEM FUNC"
case "$cmd" in
fam-start)
  b=$arg; [ -f "$S/fam/$b.bundle" ] || { echo "ERROR: no bundle $b"; exit 2; }
  items=$(for fid in $(cat "$S/fam/$b.bundle"); do items_of "$fid"; done | sort -u)
  for i in $(seq 1 20); do p=""; for it in $items; do f=$(filef "$it"); x=$(ls "$Q"/*."$(keyof "$it")".patch "$Q"/*."$(keyof "$it")".processing 2>/dev/null | head -1; grep -lx "$f" "$Q"/*.files 2>/dev/null | head -1); [ -n "$x" ] && p=$x; done
    [ -z "$p" ] && break; sleep 5; done
  [ -n "$p" ] && { echo "WAIT: an earlier patch of a file of $b is still being integrated; run 'fam-start $b' again"; exit 3; }
  for it in $items; do f=$(filef "$it"); git -C "$SW" show "swarm:$f" > "$W/$f" || { echo "ERROR: cannot read $f from branch swarm"; exit 2; }; cp "$W/$f" "$S/work/$(keyof "$it").orig"; done
  echo 0 > "$S/work/bundle-$b.budget"
  echo "READY $b: $(wc -l < "$S/fam/$b.bundle") families, files: $(echo $items)"
  for fid in $(cat "$S/fam/$b.bundle"); do echo "  $fid: $(sed -n 's/^size //p' "$(spec "$fid")") bytes, $(grep -c '^copy' "$(spec "$fid")") copies$(grep -qx "$fid" "$S/work/fam.tried" 2>/dev/null && echo ' (begun before)')"; done;;
fam-next)
  b=$arg; [ -f "$S/fam/$b.bundle" ] || { echo "ERROR: no bundle $b"; exit 2; }
  for fid in $(cat "$S/fam/$b.bundle"); do
    grep -qx "$fid" "$S/work/fam.tried" 2>/dev/null && continue
    set -- $(member "$fid" 0); echo "CANDIDATE $fid: representative $2 in $1, $(grep -c '^copy' "$(spec "$fid")") copies, $(sed -n 's/^size //p' "$(spec "$fid")") bytes each"; exit 0
  done; echo "NONE: every family of $b has been begun";;
fam-begin)
  need_spec; bf=$(budget_file "$arg")
  [ "$(used "$bf")" -ge $((BUDGET - 3)) ] && { echo "BUDGET: no new family now ($(used "$bf")/$BUDGET calls used). Do not begin another: finish what MATCHES (if any) and return; list the untried families in failed with reason 'not attempted: budget'."; exit 3; }
  grep -qx "$arg" "$S/work/fam.tried" 2>/dev/null || echo "$arg" >> "$S/work/fam.tried"
  set -- $(member "$arg" 0); it=$1; fn=$2
  # every member's function name is 'begun' for the single-function waves too (carry over by name)
  while read -r mi mf; do t=$S/work/$(keyof "$mi").tried; grep -qx "$mf" "$t" 2>/dev/null || echo "$mf" >> "$t"; done < <(sed -n 's/^\(rep\|copy\) \([^ ]*\) \(func_[0-9A-Fa-f]*\)$/\2 \3/p' "$(spec "$arg")")
  : > "$S/work/fam-$arg.done"; rm -rf "$S/work/fam-$arg.rec"
  FAMBF=$bf $SH begin "$it" "$fn";;
fam-check)
  need_spec; n=${3:-0}; bf=$(budget_file "$arg"); set -- $(member "$arg" "$n"); [ -n "${1:-}" ] || { echo "ERROR: no member $n"; exit 2; }
  FAMBF=$bf $SH check "$1" "$2";;
fam-apply)
  need_spec; bf=$(budget_file "$arg"); u=$(used "$bf")
  [ "$u" -ge $((BUDGET + 2)) ] && { echo "BUDGET: no more calls (context budget used up). If the representative does not MATCH, run fam-giveup; return."; exit 3; }
  echo $((u + 1)) > "$bf"
  set -- $(member "$arg" 0); rit=$1; rfn=$2; rkey=$(keyof "$rit")
  v=$($PY "$S/jtdiff.py" "$W" "$rfn" "$rit" 2>&1 | tail -1); [[ "$v" == *": MATCH"* ]] || { echo "STOP: the representative does not MATCH yet ($v); fam-apply needs it to"; exit 1; }
  grep -q "^INCLUDE_ASM(.*, $rfn);" "$W/$(filef "$rit")" && { echo "STOP: the representative is still INCLUDE_ASM"; exit 1; }
  # a second fam-apply (the representative was fixed after a failed fam-finish, a table type, a lint) puts every copy it converted back first, then converts all
  # again from the new representative: the copies never keep an old body, and the converted list is rebuilt from what MATCHes now
  rec=$S/work/fam-$arg.rec
  u=$(python3 "$S/famapply.py" "$W" --undo="$rec" 2>&1); [[ "$u" == *UNDO-FAIL* ]] && { echo "$u" | grep UNDO-FAIL; echo "STOP: a copy was edited by hand and cannot be put back; run 'fam-giveup $arg' and begin the family again"; exit 1; }
  echo "$rit $rfn" > "$S/work/fam-$arg.done"; n=0; ok=0
  while read -r cit cfn; do n=$((n + 1)); cf=$W/$(filef "$cit"); snap=$S/work/fam-$arg.snap; cp "$cf" "$snap"
    out=$(python3 "$S/famapply.py" "$W" --record="$rec" "$rit:$rfn" "$cit:$cfn" 2>&1 | tail -3)
    case "$out" in
      APPLIED*) v=$($PY "$S/jtdiff.py" "$W" "$cfn" "$cit" 2>&1); last=$(echo "$v" | tail -1)
        if [[ "$last" == *": MATCH"* ]]; then ok=$((ok + 1)); echo "$cit $cfn" >> "$S/work/fam-$arg.done"; echo "MATCH   copy $n $cit $cfn"
        else cp "$snap" "$cf"; rm -f "$rec/$(keyof "$cit")--$cfn.json"; echo "NOMATCH copy $n $cit $cfn (put back): $(echo "$v" | grep -m3 -E 'error|differing|undeclared|parse' | tr '\n' '|' | cut -c1-230)"; fi;;
      *) echo "SKIP    copy $n $cit $cfn: $out";; esac
  done < <(sed -n 's/^copy \([^ ]*\) \(func_[0-9A-Fa-f]*\)$/\1 \2/p' "$(spec "$arg")")
  echo "APPLY $arg: $ok of $n copies converted ('fam-finish $arg' queues them; fam-check $arg N shows copy N; a copy left over stays INCLUDE_ASM)";;
fam-finish)
  need_spec; [ -s "$S/work/fam-$arg.done" ] || { echo "ERROR: nothing converted (run fam-apply first)"; exit 2; }
  cd "$W" || exit 2
  if ! git diff --quiet HEAD -- include src/main config tools; then echo "FAIL: edits outside src/ovl (headers/main/config/tools) are not allowed; undo them:"; git diff --stat HEAD -- include src/main config tools; exit 1; fi
  items=$(awk '{print $1}' "$S/work/fam-$arg.done" | sort -u); T=$S/work/fam-$arg.verify; rm -rf "$T"; mkdir -p "$T"
  for it in $items; do
    fns=$(awk -v i="$it" '$1 == i {print $2}' "$S/work/fam-$arg.done" | tr '\n' ' ')
    out=$(TMPD=$T/$(keyof "$it") W=$W REF=$SW REFREV=swarm bash "$S/famverify.sh" "$it" "$S/work/$(keyof "$it").orig" $fns 2>&1); rc=$?
    echo "$out" | grep -E '^(diff:|FAIL|LINT|.* is called through|VERIFIED|pc-check)' | head -12
    [ $rc = 0 ] || { echo "FAIL in $it: fix the REPRESENTATIVE's C as said (never a copy by hand), check it MATCHes (fam-check $arg), run fam-apply $arg again (it converts every copy anew from your fix), then fam-finish; or fam-giveup $arg"; exit 1; }
  done
  # the WHOLE patch at once: one snapshot per overlay with every edited file, every converted function selected (a dispatcher converted in one file and a
  # handler converted in another see each other here; the per-file checks above see the other one still as asm)
  out=$(W=$W REF=$SW REFREV=swarm TMPD=$T/_famtable bash "$S/famtable.sh" "$S/work/fam-$arg.done" 2>&1); rc=$?; echo "$out" | head -12
  [ $rc = 0 ] || { echo "FAIL (whole family): $( [ $rc = 1 ] && echo 'a converted function and a converted caller/handler of the family disagree on the function type of a table: define each handler with exactly the type its table is called as (see above), cast inside the body; then check MATCH again and rerun fam-finish' || echo 'tablecheck could not run on the family (setup error): tell the orchestrator in notes, do not retry')"; exit 1; }
  id=$(date +%s%N); base=$Q/$id.fam-$arg
  : > "$base.tmp"; : > "$base.files"
  for it in $items; do f=$(filef "$it"); diff -u --label "a/$f" --label "b/$f" "$S/work/$(keyof "$it").orig" "$f" >> "$base.tmp"; echo "$f" >> "$base.files"; done
  cp "$S/work/fam-$arg.done" "$base.funcs"; mv "$base.tmp" "$base.patch"
  for it in $items; do cp "$W/$(filef "$it")" "$S/work/$(keyof "$it").orig"; done; rm -rf "$S/work/fam-$arg.rec"
  echo "QUEUED $id.fam-$arg: $(wc -l < "$base.funcs") functions in $(echo $items | wc -w) files";;
fam-giveup)
  need_spec; for it in $(items_of "$arg"); do cp "$S/work/$(keyof "$it").orig" "$W/$(filef "$it")"; done; : > "$S/work/fam-$arg.done"; rm -rf "$S/work/fam-$arg.rec"
  echo "REVERTED $arg: every file of the family is as after the last finished family";;
*) echo "usage: swarm.sh fam-start|fam-next|fam-begin|fam-check|fam-apply|fam-finish|fam-giveup ARG"; exit 2;;
esac
