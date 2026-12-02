# Merge one tested lane tip into master (user 2026-11-11, change C): the lane tip passed its farm test (pc-check + pc-test-farm);
# here make check + make pc-check + make pc + the pytest files it touches (tools/orch/mergetests.py) on the merged tree, then commit. No push: the full gate (with pc-san) runs twice a day and pushes.
# usage: bash tools/orch/mergetip.sh LANE SHA "what it contains"
# first the demotion tripwire (tools/demotecheck.py, m7-demtrip1; below): an unnamed demotion is CHECK FAILED before any merge
# exit 0: merged with checks, or tip already contained in master (no checks); a hand run does not mark the tip merged.
# exit 3 (nothing touched): a gate holds .team/orch/gate.lock, another mergetip.sh holds .team/orch/mergetip.lock, or a merge is open
# (MERGE_HEAD; m7-mergeguard1); 2: usage; 1: a conflict left open or a failed check (every refused file
# named in one last line, the other conflicted files resolved and staged: m7-uniondup3), or a merge git refused itself (`MERGE REFUSED
# (git: ...)`, no MERGE_HEAD, nothing touched, no check run: m7-mergefail1)
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
L=$PWD/.team/orch/mergetip.log
INTEGRATION=$(python3 tools/branches.py integration) || exit 2
LANE=$1; SHA=$2; MSG=$3
[ -n "$MSG" ] || { echo "usage: mergetip.sh LANE SHA MSG"; exit 2; }
# the gate lock (m7-gatelock1, 2026-11-17): held shared on fd 9 for the whole merge (a gate holds it exclusively and refuses to start
# under it); while a gate runs here, refuse with exit 3 and touch nothing (no merge, no log line).
GK=$PWD/.team/orch/gate.lock
if [ -e "$GK" ]; then exec 9<"$GK"; else mkdir -p .team/orch && exec 9>>"$GK"; fi
flock -n -s 9 || { echo "mergetip.sh: gate $(awk '{print $1; exit}' "$GK") is running (.team/orch/gate.lock); not merging $LANE $SHA"; exit 3; }
# one mergetip at a time, and never on an open merge (m7-mergeguard1, 2026-11-27: a hand merge's checks ran on automerge's merge tree):
# .team/orch/mergetip.lock held exclusively on fd 8 for the whole run (gate.lock is shared, so it cannot tell two mergetips apart); a
# second run, or a MERGE_HEAD already there (a hand merge or a conflict left open), refuses with exit 3 and touches nothing (no merge,
# no log line, the open merge left as it is)
MK=$PWD/.team/orch/mergetip.lock
exec 8>>"$MK"
flock -n -x 8 || { echo "mergetip.sh: another mergetip.sh is running (.team/orch/mergetip.lock); not merging $LANE $SHA"; exit 3; }
if [ -e "$(git rev-parse --git-path MERGE_HEAD)" ]; then
  echo "mergetip.sh: a merge is open (MERGE_HEAD $(git rev-parse --short MERGE_HEAD 2>/dev/null)); finish or abort it first; not merging $LANE $SHA"
  exit 3
fi
# one commit (m7-retrolint3): SHA is resolved once, so a branch name that moves during the checks cannot change what the later steps
# (merge base, release block merge, commit message) read; the conflict scratch files go to a temporary folder of this run (they went to a
# fixed scratchpad of an old orchestrator session, which a reboot or cleanup deletes)
SHA=$(git rev-parse --verify -q "$SHA^{commit}") || { echo "mergetip.sh: $2 names no commit"; exit 2; }
S=$(mktemp -d) || exit 1
trap 'rm -rf "$S"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
TR="

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01YFDT4yWRMxqLpEDjetVZFV"
echo "=== $(date '+%F %T') $LANE $SHA" >> $L
note=""; rel=0
# every file left for the orchestrator (m7-uniondup3; t402 2026-11-25 left functest.h unmerged behind a refused docs/naming.md): a refusal
# prints its line and is recorded here, the other conflicted files are still resolved and staged, and one message at the end lists them
refused=()
refuse() {  # FILE REASON
  echo "MERGE CONFLICT in $LANE: $1 ($2)"
  refused+=("$1")
}
# Remove byte-for-byte data-row copies, resetting only at a header followed by a separator.
# Blank lines and prose keep the seen rows; separators are preserved. Malformed tables still fail claimslint.
claims_dedup() {
  awk 'NR==FNR { if (/^\|[-| :]+\|$/) hdr[FNR-1] = 1; next }
       /^\|[-| :]+\|$/ { print; next }
       FNR in hdr { delete seen; print; next }
       /^\|/ { if ($0 in seen) next; seen[$0] = 1 }
       { print }' "$1" "$1" > "$S/claims.unique" \
    && cat "$S/claims.unique" > "$1"
}
# the three index stages of conflicted file $1 into $S/mt.base, mt.u, mt.theirs (m7-symunion1fix): a missing stage (a delete/modify
# or add/add conflict) exits 1 with the file left unmerged; before, the failed read left an empty input and the resolver staged a
# truncated file
stages() {
  git show ":1:$1" > "$S/mt.base" 2>> "$L" && git show ":2:$1" > "$S/mt.u" 2>> "$L" && git show ":3:$1" > "$S/mt.theirs" 2>> "$L" \
    || { refuse "$1" "a merge stage is missing: deleted or added on one side; merge left open for the orchestrator"; return 1; }
}
# docunion.py's moved-section notes from log part $1 for the merge note: each resolved section and each dropped superseded row
dunote() {
  sed -n 's/^docunion: \(moved section\|dropped superseded row\)/  \1/p' "$1"
}
# true when conflicted file $1 has all three index stages as regular blobs (mode 100644 or 100755) and its worktree copy is a regular
# file, not a symlink (m7-renamemerge1fix): `git show :N:` of a symlink stage prints the link target, and `cp` onto a worktree link
# writes through it to its target; a submodule (160000) or a missing stage is refused the same way
regular_stages() {
  [ -f "$1" ] && [ ! -L "$1" ] || return 1
  [ "$(git ls-files -u -- "$1" | awk -F '\t' -v p="$1" '$2 == p { split($1, m, " "); if (m[1] == "100644" || m[1] == "100755") s = s m[3] } END { print s }')" = 123 ]
}
# A contained tip needs no merge or checks (m7-uptodate1). Test ancestry before the merge and its demotion tripwire;
# orch_automerge.py owns the tip id and closes it through the same mark_merged call as a real merge.
if git merge-base --is-ancestor "$SHA" HEAD; then
  echo "tip $SHA already in $INTEGRATION at $(git rev-parse HEAD): no checks" | tee -a "$L"
  exit 0
fi
# the demotion tripwire (m7-demtrip1, user 2026-11-26 "Baseline them"), before anything is merged: a tip that lowers a function's tier
# (MATCHING > FAKEMATCH > FUNCTIONAL > ASM, against master's HEAD) where no brief of its Servbot tip's tasks names the function in a
# `Demote` line (tools/demotecheck.py --find-tip; docs/lane-rules-functions.md) gets a CHECK FAILED line naming the functions and exit 1,
# nothing touched: orch_automerge.py holds a CHECK FAILED tip at its revision (the reason kept in .team/orch/checkfailed.json; the
# flow report lists it). A tool error refuses the merge without a hold (exit 1, no CHECK FAILED line: the orchestrator wakes).
# MERGETIP_ALLOW_DEMOTE="NAME unit:NAME ..." accepts demotions the orchestrator cleared by hand. A checkout without the tool (the
# resolver tests' fixture repos) skips the step with a log line.
if [ -f tools/demotecheck.py ]; then
  dargs=(); for n in $MERGETIP_ALLOW_DEMOTE; do dargs+=(--allow "$n"); done
  drc=0; nice .venv/bin/python tools/demotecheck.py "$SHA" --against HEAD --find-tip "${dargs[@]}" > "$S/dc.out" 2>&1 < /dev/null || drc=$?
  cat "$S/dc.out" >> "$L"
  if [ "$drc" = 1 ]; then
    echo "CHECK FAILED (demotions no brief names: $(sed -n 's/^demotecheck: .* read): //p' "$S/dc.out" | cut -c1-300)) in $LANE (nothing merged; tools/demotecheck.py; see $L)" | tee -a "$L"
    exit 1
  elif [ "$drc" != 0 ]; then
    echo "mergetip.sh: tools/demotecheck.py failed (exit $drc; nothing merged; see $L): $(tail -n 1 "$S/dc.out" | cut -c1-200)" | tee -a "$L"
    exit 1
  fi
else
  echo "demotecheck: tools/demotecheck.py not in this checkout; step skipped" >> "$L"
fi
mres=0; git merge --no-ff --no-commit $SHA > "$S/merge.out" 2>&1 || mres=1
cat "$S/merge.out" >> "$L"
# a merge git refused or aborted (m7-mergefail1; 2026-11-27 12:34: `Your local changes to the following files would be overwritten by
# merge ... Aborting`, and mergetip ran make check, pc-check, make pc and mergetests on the unmerged master tree, failing only at
# `git commit`): a nonzero exit with no MERGE_HEAD is no merge at all (a conflict leaves MERGE_HEAD and unmerged paths for the
# resolvers below); git's message goes to the log and the wake line, exit 1, nothing touched (git wrote nothing: it refuses before
# any change; without MERGE_HEAD a later `git commit` could only be a plain commit)
if [ "$mres" != 0 ] && [ ! -e "$(git rev-parse --git-path MERGE_HEAD)" ]; then
  gm=$(grep -v '^[[:space:]]*$' "$S/merge.out" | sed 's/^[[:space:]]*//' | tr '\n' ' ' | sed 's/ *$//' | cut -c1-300)
  echo "MERGE REFUSED (git: ${gm:-git merge exit nonzero, no message}) in $LANE (nothing touched; the tip stays open; see $L)" | tee -a "$L"
  exit 1
fi
# a lane tip with the old single docs/naming.md / docs/naming-log.md (m7-namesplit1: master has them split into docs/naming/ and
# docs/naming-log/ per unit): its changes since the merge base go into the split files (tools/namingsplit.py merge: both sides of
# the lane's change re-split with the same function, each part merged three ways into master's), conflicted or clean (the hub's
# `merge=union` merges the old file cleanly into nonsense); the hub is the split side's with the old side's edits to its retained
# text merged three ways; a part or hub with conflicts keeps its markers, unmerged, refused
routed=0; ns=0; : > "$S/ns.log"
# (either side split: also master still old-format and the tip split, the merge that brings the split itself in after an
# old-format lane tip landed first; namingsplit.py then routes master's changes into the tip's parts)
if { git show HEAD:docs/naming.md; git show HEAD:docs/naming-log.md; git show $SHA:docs/naming.md; git show $SHA:docs/naming-log.md; } 2> /dev/null \
     | grep -qF '<!-- naming-split:'; then
  if .venv/bin/python tools/namingsplit.py merge "$(git merge-base HEAD $SHA)" "$SHA" > "$S/ns.log" 2>&1; then ns=0; else ns=$?; fi
fi
cat "$S/ns.log" >> "$L"
if grep -q '(old-format' "$S/ns.log"; then
  routed=1
  note="$note
docs/naming.md, docs/naming-log.md: the old-format side's single-file changes routed into docs/naming/ and docs/naming-log/ (tools/namingsplit.py merge)."
fi
if [ "$ns" = 10 ]; then
  for f in $(sed -n 's/^namingsplit: \(docs\/[^:]*\): [0-9]* conflict(s).*/\1/p' "$S/ns.log"); do
    refuse "$f" "tools/namingsplit.py merge left conflict markers routing the lane's old-format naming file; see $L"
  done
elif [ "$ns" != 0 ]; then
  refuse docs/naming.md "tools/namingsplit.py merge failed; see $L; merge left open for the orchestrator"
fi
if [ "$mres" != 0 ]; then
  u=$(git diff --name-only --diff-filter=U)
  for f in $u; do
    case $f in
      docs/naming.md|docs/naming-log.md)
        # routed above (an old-format lane tip): namingsplit.py staged master's hub
        [ "$routed" = 1 ] && continue
        ;&
      docs/claims.md|docs/naming/*.md|docs/naming-log/*.md)
        stages "$f" || continue
        # the OURS snapshot and the union must both succeed (m7-orchtool1fix: a NUL on the incoming side made `git merge-file` exit
        # 255 with no union; the unchanged OURS text passed claimslint and was staged, the incoming rows dropped); else nothing staged
        cp "$S/mt.u" "$S/mt.ours" && git merge-file --union "$S/mt.u" "$S/mt.base" "$S/mt.theirs" >> "$L" 2>&1 \
          || { refuse "$f" "git merge-file --union failed; see $L; merge left open for the orchestrator"; continue; }
        # docs/claims.md (m7-orchtool1; t234 2026-11-21: the union put 89 copies of master's rows after a blank line): the union result
        # drops exact copied rows, then must pass claimslint; else Git's conflict stays open for the orchestrator
        if [ "$f" = docs/claims.md ] && ! { claims_dedup "$S/mt.u" \
          && .venv/bin/python tools/claimslint.py "$S/mt.u" >> "$L" 2>&1; }; then
          refuse "$f" "the union merge fails tools/claimslint.py after exact-row deduplication; see $L; merge left open for the orchestrator"
          continue
        fi
        # docs/naming/*.md, docs/naming-log/*.md (the parts since m7-namesplit1; before, docs/naming.md, docs/naming-log.md: m7-uniondup1;
        # t353 2026-11-24: the union put `### m7-stgapply38 r1` in twice): the union
        # may hold no section more often than OURS and THEIRS allow (tools/orch/docunion.py); a section the two sides held at different
        # places is resolved to OURS' copy at OURS' place when THEIRS' copy adds nothing but rows OURS superseded (m7-uniondup3: t393,
        # t400, t402, each finished by hand), the dropped rows in the merge note; else the conflict stays open
        dn=""
        if [ "$f" != docs/claims.md ]; then
          if ! .venv/bin/python tools/orch/docunion.py --resolve "$S/mt.res" "$S/mt.base" "$S/mt.ours" "$S/mt.theirs" "$S/mt.u" > "$S/mt.du" 2>&1; then
            cat "$S/mt.du" >> "$L"
            refuse "$f" "the union merge copies a section or a row: tools/orch/docunion.py; see $L; merge left open for the orchestrator"
            continue
          fi
          cat "$S/mt.du" >> "$L"; cp "$S/mt.res" "$S/mt.u"; dn=$(dunote "$S/mt.du")
        fi
        cp $S/mt.u $f; git add $f
        note="$note
$f: both sides' rows kept (union).${dn:+ Moved section(s) resolved to master's copy at master's place (docunion.py --resolve):
$dn}" ;;
      src/pc/functest/functest.h|src/pc/functest/main.c|src/pc/functest/wraps.c)
        stages "$f" || continue
        .venv/bin/python tools/orch/regmerge.py $S/mt.base $S/mt.u $S/mt.theirs $S/mt.out \
          || { refuse "$f" "regmerge refused; merge left open for the orchestrator"; continue; }
        cp $S/mt.out $f; git add $f
        note="$note
$f: registry merged (lines either side removed are dropped, lines either side added kept)." ;;
      config/symbols.us.*.txt)
        # symbols files (m7-symunion1): naming lanes append at the same place; both sides' entries kept, a rename's old line
        # dropped; refused when both sides changed one base line differently, or a name or an address ends up on two lines
        stages "$f" || continue
        .venv/bin/python tools/orch/symmerge.py $S/mt.base $S/mt.u $S/mt.theirs $S/mt.out >> $L 2>&1 \
          || { refuse "$f" "symmerge refused: a line changed differently on both sides, or one name or one address on two lines; merge left open for the orchestrator"; continue; }
        cp $S/mt.out $f; git add $f
        note="$note
$f: symbols merged (symmerge.py: both sides' entries kept, lines either side removed dropped, no name or address twice)." ;;
      config/release_milestones.yaml|docs/commands.md|tests/test_release_check.py)
        .venv/bin/python tools/orch/relmerge.py $f >> $L 2>&1 \
          || { refuse "$f" "relmerge refused; merge left open for the orchestrator"; continue; }
        git add $f; rel=1
        note="$note
$f: release list appends merged (relmerge.py: both sides' entries by id, count, test ids)." ;;
      docs/pc-playthrough.md)
        # Keep Git's original result available in case playthrough_split cannot finish.
        cp "$f" "$S/mt.playthrough" && PB=$(git merge-base HEAD "$SHA") && git checkout --ours "$f" \
          || { refuse "$f" "could not prepare the playthrough merge"; continue; }
        if .venv/bin/python tools/playthrough_split.py merge "$PB" "$SHA" >> "$L" 2>&1; then
          git add "$f"
          # Git may already have a separate conflict in a tracked segment file.
          if [ -z "$(git ls-files -u -- docs/playthrough)" ]; then
            git add docs/playthrough
          fi
        elif [ "$?" -eq 10 ]; then
          refuse "$f" "plain three-way result is in the working tree; merge left open for the orchestrator"
          continue
        else
          cp "$S/mt.playthrough" "$f" || exit 1
          refuse "$f" "playthrough_split failed; restored Git's original hub conflict; see $L"
          continue
        fi
        note="$note
$f: hub merged three ways; monolithic segment edits, if any, routed into docs/playthrough/ (tools/playthrough_split.py merge)." ;;
      *)
        # any other file (m7-renamemerge1): a conflict that is only the two sides' renames is merged on renamed texts
        # (tools/orch/renamemerge.py: each side's symbols-file rename map applied to the other side's text, both to the base);
        # refused (a rename clash, a new name with another meaning, a missing or non-regular stage (symlink, submodule) or worktree
        # file, or a conflict left) leaves Git's conflict open; the resolution is noted only once it is installed and staged
        if regular_stages "$f" \
          && git show ":1:$f" > "$S/mt.base" 2>> "$L" && git show ":2:$f" > "$S/mt.u" 2>> "$L" && git show ":3:$f" > "$S/mt.theirs" 2>> "$L" \
          && .venv/bin/python tools/orch/renamemerge.py --ours HEAD --theirs "$SHA" --path "$f" "$S/mt.base" "$S/mt.u" "$S/mt.theirs" "$S/mt.out" >> "$L" 2>&1; then
          cp "$S/mt.out" "$f" && git add "$f" \
            || { refuse "$f" "could not install or stage the renamed merge; merge left open for the orchestrator"; continue; }
          note="$note
$f: renames merged (renamemerge.py: each side's renames applied to the other side's text)."
        else
          refuse "$f" "merge left open for the orchestrator"
        fi ;;
    esac
  done
fi
# a file still unmerged (refused above) is skipped by the checks below: it is on the list for the orchestrator already
unmerged() { [ -n "$(git ls-files -u -- "$1")" ]; }
# docs/claims.md however it merged (m7-orchtool1): a clean line merge can split the table too (a side's blank line between rows);
# refused before any build, the merge left staged for the orchestrator. With docs/claims-archive.md staged (m7-claimsarch1) a row
# the archive holds word for word is a union merge bringing a moved row back (a lane tip that edited claims.md before its rows were
# archived): when those are claimslint's only findings, the sweep (`tools/claimslint.py --archive`, no Servbot read: it drops the
# rows the archive holds and moves the released ones) runs on the staged pair, both files are staged, the counts go to the log and
# the merge note, and the merge goes on (m7-claimsarch1fix, orchestrator request); any other claims finding still refuses
if ! unmerged docs/claims.md && ! git diff --cached --quiet HEAD -- docs/claims.md; then
  arch=()
  git show :docs/claims-archive.md > "$S/mt.archive" 2>/dev/null && arch=(--archive-file "$S/mt.archive")
  if ! { git show :docs/claims.md > "$S/mt.claims" 2>> "$L" && claims_dedup "$S/mt.claims"; }; then
    refuse docs/claims.md "could not read the staged table; see $L; merge left staged for the orchestrator"
  elif ! .venv/bin/python tools/claimslint.py "${arch[@]}" "$S/mt.claims" > "$S/cl.log" 2>&1; then
    cat "$S/cl.log" >> "$L"
    if [ ${#arch[@]} = 2 ] && grep -q 'a row docs/claims-archive.md already holds' "$S/cl.log" \
       && ! grep -v 'a row docs/claims-archive.md already holds' "$S/cl.log" | grep -q . \
       && .venv/bin/python tools/claimslint.py --archive --archive-file "$S/mt.archive" "$S/mt.claims" > "$S/sw.log" 2>&1 \
       && .venv/bin/python tools/claimslint.py --archive-file "$S/mt.archive" "$S/mt.claims" >> "$S/sw.log" 2>&1 \
       && cp "$S/mt.claims" docs/claims.md && cp "$S/mt.archive" docs/claims-archive.md \
       && git add docs/claims.md docs/claims-archive.md; then
      { echo "mergetip: $LANE $SHA: docs/claims.md: the union brought back rows docs/claims-archive.md holds; swept on the staged merge (tools/claimslint.py --archive), both files staged:"
        cat "$S/sw.log"; } >> "$L"
      note="$note
docs/claims.md: rows the union brought back from docs/claims-archive.md swept (tools/claimslint.py --archive):
$(sed -n '/ row(s) out of /!s/^claimslint: --archive: /  /p' "$S/sw.log")"
    else
      [ -s "$S/sw.log" ] && cat "$S/sw.log" >> "$L"
      refuse docs/claims.md "the merged table fails tools/claimslint.py; see $L; merge left staged for the orchestrator"
    fi
  else
    # A clean merge=union can copy rows too. Install only a linted result.
    if ! { cp "$S/mt.claims" docs/claims.md && git add docs/claims.md; }; then
      refuse docs/claims.md "could not stage the deduplicated table; see $L"
    fi
  fi
fi
# docs/naming.md, docs/naming-log.md and docs/claims.md however they merged (m7-uniondup1; claims.md since m7-uniondup4): a clean
# merge copied naming-log.md sections too (.gitattributes merges naming-log.md and claims.md with `merge=union`, so Git's clean merge
# of them is a union: both sides held a section once, the merge base none, at different places; bbc2c7eafe kept a stray second
# `## m7-stgapply65 r1` over stgapply68's body, which docunion passed until m7-uniondup4's heading-path count); the staged file is
# checked against both parents and every merge base (tools/orch/docunion.py: by section; it reads the bases but does not use them);
# a moved section is resolved as in the union step (--resolve, m7-uniondup3: t393's clean naming-log.md merge kept
# `## m7-mainname27 r1` in full at the lane's place and as its heading alone at master's) and the result staged (a resolved
# claims.md must pass claimslint again); else refused before any build, the merge left staged
# (m7-namesplit1: and each part of docs/naming/ and docs/naming-log/ the merge changed; not after routing an old-format tip, whose
# parts were merged three ways with no union, so nothing was copied, and whose tip has no parts to compare with)
nparts=$(git diff --cached --name-only HEAD -- docs/naming docs/naming-log)
[ "$routed" = 1 ] && nparts=
for f in docs/naming.md docs/naming-log.md docs/claims.md $nparts; do
  [ "$routed" = 1 ] && [ "$f" != docs/claims.md ] && continue
  unmerged "$f" && continue
  git diff --cached --quiet HEAD -- "$f" && continue
  DB=()  # one file per merge base (a file the base lacks is empty, like a side that lacks it)
  for b in $(git merge-base --all HEAD $SHA); do
    git show "$b:$f" > "$S/du.base${#DB[@]}" 2>> "$L" || : > "$S/du.base${#DB[@]}"
    DB+=("$S/du.base${#DB[@]}")
  done
  { git show "HEAD:$f" > "$S/du.ours" || : > "$S/du.ours"; git show "$SHA:$f" > "$S/du.theirs" || : > "$S/du.theirs"; } 2>> "$L"
  if [ ${#DB[@]} = 0 ] || ! git show ":$f" > "$S/du.out" 2>> "$L" \
     || ! .venv/bin/python tools/orch/docunion.py --resolve "$S/du.res" "${DB[0]}" "$S/du.ours" "$S/du.theirs" "$S/du.out" "${DB[@]:1}" > "$S/du.log" 2>&1; then
    cat "$S/du.log" >> "$L" 2> /dev/null
    refuse "$f" "the merge copies a section or a row: tools/orch/docunion.py; see $L; merge left staged for the orchestrator"
    continue
  fi
  cat "$S/du.log" >> "$L"
  if ! cmp -s "$S/du.res" "$S/du.out"; then
    if [ "$f" = docs/claims.md ] && ! .venv/bin/python tools/claimslint.py "$S/du.res" >> "$L" 2>&1; then
      refuse "$f" "the resolved table fails tools/claimslint.py; see $L; merge left staged for the orchestrator"
      continue
    fi
    cp "$S/du.res" "$f" && git add "$f" || { refuse "$f" "could not install or stage the resolved file; merge left staged for the orchestrator"; continue; }
    note="$note
$f: moved section(s) resolved to master's copy at master's place (docunion.py --resolve):
$(dunote "$S/du.log")"
  fi
done
# the functest registry however it merged (m7-sceneal1; m7-harden8fix4 r1 review P2 #1: regmerge.py put an added entry inside a
# backslash-continued comment, which compiles and drops the test): the registered tests of the merged functest.h and main.c, read from
# preprocessed text, must be both sides' union less what a side removed (tools/orch/regcheck.py); else refused before any build, the
# merge left staged for a hand resolve. Checked whenever either parent changed the file since the merge base or the staged result
# differs from a parent (m7-sceneal1 r1 review P2 #1: a resolve that returns OURS byte for byte can still drop THEIRS' entry)
RG=$(git merge-base HEAD $SHA)
for f in src/pc/functest/functest.h src/pc/functest/main.c; do
  unmerged "$f" && continue
  git diff --quiet $RG HEAD -- "$f" && git diff --quiet $RG $SHA -- "$f" && git diff --cached --quiet HEAD -- "$f" && continue
  { git show "$RG:$f" > "$S/rg.base" && git show "HEAD:$f" > "$S/rg.ours" && git show "$SHA:$f" > "$S/rg.theirs" && git show ":$f" > "$S/rg.out"; } 2>> "$L" \
    && .venv/bin/python tools/orch/regcheck.py "$S/rg.base" "$S/rg.ours" "$S/rg.theirs" "$S/rg.out" >> "$L" 2>&1 \
    || refuse "$f" "the merged registry is not both sides' tests: tools/orch/regcheck.py; see $L; merge left staged for the orchestrator"
done
# release list: always block-merged when the lane changed it (a clean line merge had brought back retired entries)
RB=$(git merge-base HEAD $SHA)
if ! unmerged config/release_milestones.yaml && ! git diff --quiet $RB $SHA -- config/release_milestones.yaml && ! git diff --quiet HEAD $SHA -- config/release_milestones.yaml; then  # identical yaml (criss-cross bases): nothing to merge
  if .venv/bin/python tools/orch/relblock.py $RB $SHA HEAD >> $L 2>&1; then
    git add config/release_milestones.yaml; rel=1
  else
    refuse config/release_milestones.yaml "relblock: both sides changed one entry; merge left open for the orchestrator"
  fi
fi
# one message for every file left (m7-uniondup3), the last line of the output (orch_automerge.py's event); every other file is staged
if [ ${#refused[@]} != 0 ]; then
  echo "MERGE CONFLICT in $LANE: ${#refused[@]} file(s) left for the orchestrator: ${refused[*]} (every other conflicted file resolved and staged; see $L)"
  exit 1
fi
# a merge that changes the symbol files or a splat yaml re-splits asm/ (--force-splat), and `ninja expected` brings expected/ up to date
# (its splat edge depends on those files) (m7-retrolint3, gate128: a merged rename left expected/ naming the old symbol)
FS=; git diff --cached --name-only HEAD | grep -qE '^config/(symbols\..*\.txt|splat.*\.yaml)$' && FS=--force-splat
check_failed() {
  echo "CHECK FAILED${1:+ ($1)} in $LANE (merge staged, not committed; see $L)" | tee -a "$L"
  exit 1
}
# Read both modes so additions, removals, moves and re-pins all count. Explicit checkout uses the index pin.
git diff --cached --raw --no-renames --ignore-submodules=none HEAD > "$S/gitlinks" 2>> "$L" \
  || check_failed "submodule update: cannot inspect staged gitlinks"
set_maspsx_patches() {
  [ ! -e tools/maspsx/.git ] || MASPSX_PATCH_DIR="$2" tools/maspsx-patch.sh "$1"
}
restore_submodules() {
  local entry mode kind pin path current failed=0
  if [ "$patch_phase" = candidate ]; then
    set_maspsx_patches revert-applied "$S/candidate-patches" || failed=1
  fi
  # The real index may still hold the candidate pins. Use the original tree's gitlinks
  # directly so restoration also works if the candidate removed a .gitmodules entry.
  while IFS= read -r -d '' entry; do
    IFS=' ' read -r mode kind pin <<< "${entry%%$'\t'*}"
    path=${entry#*$'\t'}
    [ "$mode" = 160000 ] && [ -e "$path/.git" ] || continue
    if ! current=$(git -C "$path" rev-parse HEAD) ||
       { [ "$current" != "$pin" ] && ! git -C "$path" checkout --detach "$pin"; } ||
       ! git -C "$path" submodule update --init --recursive --checkout < /dev/null; then
      failed=1
    fi
  done < "$S/original-tree"
  set_maspsx_patches apply "$S/original-patches/tools/maspsx-patches" || failed=1
  return "$failed"
}
finish_submodule_update() {
  local rc=$?
  trap '' INT TERM
  if [ "$rc" != 0 ] && [ "$(git rev-parse HEAD)" = "$submodule_base" ] &&
     ! restore_submodules >> "$L" 2>&1; then
    echo "CHECK FAILED (submodule restore: could not restore original pins and patches; see $L)" | tee -a "$L"
  fi
  rm -rf "$S"
  exit "$rc"
}
if grep -qE '^(:160000 |:[0-9]{6} 160000 )' "$S/gitlinks" ||
   ! git diff --cached --quiet HEAD -- tools/maspsx-patches; then
  submodule_base=$(git rev-parse HEAD) && git ls-tree -rz "$submodule_base" > "$S/original-tree" ||
    check_failed "submodule update: cannot read original pins"
  mkdir -p "$S/original-patches" "$S/candidate-patches" || check_failed "submodule update: cannot prepare patch snapshots"
  if git cat-file -e "$submodule_base:tools/maspsx-patches" 2>/dev/null; then
    (set -o pipefail; git archive "$submodule_base" tools/maspsx-patches | tar -x -C "$S/original-patches") >> "$L" 2>&1 ||
      check_failed "submodule update: cannot read original maspsx patches"
  fi
  if [ -d tools/maspsx-patches ]; then
    cp -R tools/maspsx-patches/. "$S/candidate-patches" || check_failed "submodule update: cannot save staged maspsx patches"
  fi
  patch_phase=original
  trap finish_submodule_update EXIT
  set_maspsx_patches revert "$S/original-patches/tools/maspsx-patches" >> "$L" 2>&1 ||
    check_failed "submodule update: cannot revert maspsx patches"
  git submodule update --init --recursive --checkout >> "$L" 2>&1 < /dev/null ||
    check_failed "submodule update: git submodule update --init --recursive --checkout"
  patch_phase=candidate
  set_maspsx_patches apply "$S/candidate-patches" >> "$L" 2>&1 ||
    check_failed "submodule update: cannot apply maspsx patches"
fi
{ nice .venv/bin/python configure.py --version us $FS && nice ninja -j16 && nice ninja -j16 expected && nice make check && nice make pc-check; } >> "$L" 2>&1 \
  || check_failed
# The pc target caps Ninja and SDL3 at 16 jobs and builds pc_game for the release tests below.
nice make pc >> "$L" 2>&1 || check_failed "make pc"
# the pytest files the merge brings into master (diff of the merged index against master's HEAD, not the merge base: an old-based tip would
# otherwise select every test master changed since; t194 2026-11-20 timed out that way) (m7-mergetests1, gate 155: two automerged tips broke tests the gate found later): changed test files and
# the tests naming a changed path or module, capped (MERGETESTS_CAP, default 1200 s); a failure aborts the merge (m7-mergetests1fix: the
# tree back to master's HEAD, nothing committed), the failing ids in the log and the wake line; the tip stays open for the orchestrator
if ! nice .venv/bin/python tools/orch/mergetests.py --base HEAD --failed "$S/mt.failed" >> "$L" 2>&1 < /dev/null; then
  ids=$(tr '\n' ' ' < "$S/mt.failed" 2>/dev/null | cut -c1-300)
  if git merge --abort >> "$L" 2>&1; then
    ab="merge aborted, nothing committed"
  else
    ab="git merge --abort failed: merge left staged"
  fi
  echo "CHECK FAILED (pytest: ${ids:-no ids}) in $LANE ($ab; the tip stays open; see $L)" | tee -a "$L"
  exit 1
fi
if [ "$rel" != 0 ]; then
  python3 tools/mml_temp.py run --timeout 1500 pytest nice .venv/bin/python -m pytest -q tests/test_release_check.py tests/test_pc_frame.py tests/test_story_card.py tests/test_jev_play.py tests/test_doorroute.py >> "$L" 2>&1 \
    || check_failed
fi
# $note starts with a newline; one more makes the blank line that ends the subject.
[ -n "$note" ] && note="
$note"
git commit -q -m "Merge $LANE at $SHA: $MSG$note$TR" || exit 1
echo "$(date '+%F %T') merged $LANE $SHA as $(git rev-parse --short HEAD) (make check + pc-check + pc + mergetests; push at the next full gate)" | tee -a .team/orch/merge.log
