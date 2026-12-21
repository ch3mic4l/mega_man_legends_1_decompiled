# Sourced by mergetip.sh in the detached candidate worktree. Resolve all paths before reporting conflicts.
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
        if [[ $f == docs/claims.md ]]; then
          git ls-files -u -- "$f" > "$S/claims.stages" && cp "$f" "$S/claims.markers" &&
            claims_dedup "$S/mt.u" || { refuse "$f" "cannot prepare claims union"; continue; }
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
      config/release_milestones.yaml|docs/commands/release.md|docs/commands.md|tests/test_release_check.py)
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
  git show :docs/claims.md > "$S/mt.claims" && claims_dedup "$S/mt.claims" ||
    { refuse docs/claims.md "could not read the staged table; see $L"; }
  # Only a resurrected archived row calls for an edit. Preserve the old rule that a sweep
  # cannot repair or conceal an unrelated malformed table.
  swept=0
  if git show :docs/claims-archive.md > "$S/mt.archive" 2>/dev/null; then
    .venv/bin/python - "$S/mt.claims" "$S/mt.archive" > "$S/sw.log" 2>&1 <<'PYCLAIMS' || swept=$?
import sys
from pathlib import Path
sys.path.insert(0, 'tools')
import claimslint

live, archive = map(Path, sys.argv[1:])
rows, old = live.read_text(), archive.read_text()
copies = claimslint.archived_copies(rows, old)
if copies:
    print(*copies, sep="\n", flush=True)
    problems = claimslint.check(rows) + claimslint.check(old)
    if problems:
        print(*problems, sep="\n")
        sys.exit(1)
    sys.argv[1:] = ["--archive", "--archive-file", str(archive), str(live)]
    sys.exit(10 if claimslint.main() == 0 else 1)
PYCLAIMS
    cat "$S/sw.log" >> "$L"
  fi
  if [[ $swept == 10 ]]; then
    cp "$S/mt.archive" docs/claims-archive.md && git add docs/claims-archive.md || exit 1
    echo "mergetip: $LANE $SHA: docs/claims.md: the union brought back rows docs/claims-archive.md holds; swept on the staged merge" >> "$L"
    note="$note
docs/claims.md: rows the union brought back from docs/claims-archive.md swept (tools/claimslint.py --archive):
$(sed -n '/ row(s) out of /!s/^claimslint: --archive: /  /p' "$S/sw.log")"
  elif [[ $swept != 0 ]]; then
    refuse docs/claims.md "the merged table fails tools/claimslint.py; see $L; merge left staged for the orchestrator"
  fi
  cp "$S/mt.claims" docs/claims.md && git add docs/claims.md || exit 1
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
    cp "$S/du.res" "$f" && git add "$f" || { refuse "$f" "could not install or stage the resolved file; merge left staged for the orchestrator"; continue; }
    note="$note
$f: moved section(s) resolved to master's copy at master's place (docunion.py --resolve):
$(dunote "$S/du.log")"
  fi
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
  touch "$S/keep-conflict"
  echo "MERGE CONFLICT in $LANE: ${#refused[@]} file(s) left for the orchestrator: ${refused[*]} (every other conflicted file resolved and staged in $work; see $L)"
  exit 1
fi
# Fixed parent-derived dates make the same resolution and message reattach to the same MJS key.
stamp=$(git show -s --format=%ct "$base" "$SHA" | sort -nr | head -1)
[ -z "$note" ] || note="
$note"
GIT_AUTHOR_DATE="@$((stamp + 1)) +0000" GIT_COMMITTER_DATE="@$((stamp + 1)) +0000" \
  git commit -q -m "Merge $LANE at $SHA: $MSG$note$TR" > "$S/commit.log" 2>&1 || {
    cat "$S/commit.log" >> "$L"
    if grep -q '^claimslint:' "$S/commit.log"; then
      keep_validation_conflict docs/claims.md
    else
      echo "CHECK FAILED (git commit: see $L) in $LANE (nothing merged)" | tee -a "$L"
    fi
    exit 1
  }
cat "$S/commit.log" >> "$L"
echo "$rel" > "$S/release"
