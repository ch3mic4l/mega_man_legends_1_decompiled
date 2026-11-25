# Merge one tested lane tip into master (user 2026-11-11, change C): the lane tip passed its farm test (pc-check + pc-test-farm);
# here make check + make pc-check + make pc + the pytest files it touches (tools/orch/mergetests.py) on the merged tree, then commit. No push: the full gate (with pc-san) runs twice a day and pushes.
# usage: bash tools/orch/mergetip.sh LANE SHA "what it contains"
# exit 3: a gate holds .team/orch/gate.lock (nothing touched); 2: usage; 1: a conflict left open or a failed check
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
L=$PWD/.team/orch/mergetip.log
LANE=$1; SHA=$2; MSG=$3
[ -n "$MSG" ] || { echo "usage: mergetip.sh LANE SHA MSG"; exit 2; }
# the gate lock (m7-gatelock1, 2026-11-17): held shared on fd 9 for the whole merge (a gate holds it exclusively and refuses to start
# under it); while a gate runs here, refuse with exit 3 and touch nothing (no merge, no log line).
GK=$PWD/.team/orch/gate.lock
if [ -e "$GK" ]; then exec 9<"$GK"; else mkdir -p .team/orch && exec 9>>"$GK"; fi
flock -n -s 9 || { echo "mergetip.sh: gate $(awk '{print $1; exit}' "$GK") is running (.team/orch/gate.lock); not merging $LANE $SHA"; exit 3; }
# one commit (m7-retrolint3): SHA is resolved once, so a branch name that moves during the checks cannot change what the later steps
# (merge base, release block merge, commit message) read; the conflict scratch files go to a temporary folder of this run (they went to a
# fixed scratchpad of an old orchestrator session, which a reboot or cleanup deletes)
SHA=$(git rev-parse --verify -q "$SHA^{commit}") || { echo "mergetip.sh: $2 names no commit"; exit 2; }
S=$(mktemp -d); trap 'rm -rf "$S"' EXIT
TR="

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01YFDT4yWRMxqLpEDjetVZFV"
echo "=== $(date '+%F %T') $LANE $SHA" >> $L
note=""; rel=0
# the three index stages of conflicted file $1 into $S/mt.base, mt.u, mt.theirs (m7-symunion1fix): a missing stage (a delete/modify
# or add/add conflict) exits 1 with the file left unmerged; before, the failed read left an empty input and the resolver staged a
# truncated file
stages() {
  git show ":1:$1" > "$S/mt.base" 2>> "$L" && git show ":2:$1" > "$S/mt.u" 2>> "$L" && git show ":3:$1" > "$S/mt.theirs" 2>> "$L" \
    || { echo "MERGE CONFLICT in $LANE: $1 (a merge stage is missing: deleted or added on one side; merge left open for the orchestrator)"; exit 1; }
}
# true when conflicted file $1 has all three index stages as regular blobs (mode 100644 or 100755) and its worktree copy is a regular
# file, not a symlink (m7-renamemerge1fix): `git show :N:` of a symlink stage prints the link target, and `cp` onto a worktree link
# writes through it to its target; a submodule (160000) or a missing stage is refused the same way
regular_stages() {
  [ -f "$1" ] && [ ! -L "$1" ] || return 1
  [ "$(git ls-files -u -- "$1" | awk -F '\t' -v p="$1" '$2 == p { split($1, m, " "); if (m[1] == "100644" || m[1] == "100755") s = s m[3] } END { print s }')" = 123 ]
}
if ! git merge --no-ff --no-commit $SHA >> $L 2>&1; then
  u=$(git diff --name-only --diff-filter=U)
  for f in $u; do
    case $f in
      docs/claims.md|docs/naming-log.md|docs/naming.md)
        stages "$f"
        # the OURS snapshot and the union must both succeed (m7-orchtool1fix: a NUL on the incoming side made `git merge-file` exit
        # 255 with no union; the unchanged OURS text passed claimslint and was staged, the incoming rows dropped); else nothing staged
        cp "$S/mt.u" "$S/mt.ours" && git merge-file --union "$S/mt.u" "$S/mt.base" "$S/mt.theirs" >> "$L" 2>&1 \
          || { echo "MERGE CONFLICT in $LANE: $f (git merge-file --union failed; see $L; merge left open for the orchestrator)"; exit 1; }
        # docs/claims.md (m7-orchtool1; t234 2026-11-21: the union put 89 copies of master's rows after a blank line): the union result
        # must pass claimslint and add no exact copy of a row OURS has; else Git's conflict stays open (nothing staged) for the orchestrator
        if [ "$f" = docs/claims.md ] && ! .venv/bin/python tools/claimslint.py --ours "$S/mt.ours" "$S/mt.u" >> "$L" 2>&1; then
          echo "MERGE CONFLICT in $LANE: $f (the union merge fails tools/claimslint.py or copies a row master already has; see $L; merge left open for the orchestrator)"
          exit 1
        fi
        # docs/naming.md, docs/naming-log.md (m7-uniondup1; t353 2026-11-24: the union put `### m7-stgapply38 r1` in twice): the union
        # may hold no section more often than OURS and THEIRS allow (tools/orch/docunion.py); else the conflict stays open
        if [ "$f" != docs/claims.md ] && ! .venv/bin/python tools/orch/docunion.py "$S/mt.base" "$S/mt.ours" "$S/mt.theirs" "$S/mt.u" >> "$L" 2>&1; then
          echo "MERGE CONFLICT in $LANE: $f (the union merge copies a section or a row: tools/orch/docunion.py; see $L; merge left open for the orchestrator)"
          exit 1
        fi
        cp $S/mt.u $f; git add $f
        note="$note
$f: both sides' rows kept (union)." ;;
      src/pc/functest/functest.h|src/pc/functest/main.c|src/pc/functest/wraps.c)
        stages "$f"
        .venv/bin/python tools/orch/regmerge.py $S/mt.base $S/mt.u $S/mt.theirs $S/mt.out \
          || { echo "MERGE CONFLICT in $LANE: $f (regmerge refused; merge left open for the orchestrator)"; exit 1; }
        cp $S/mt.out $f; git add $f
        note="$note
$f: registry merged (lines either side removed are dropped, lines either side added kept)." ;;
      config/symbols.us.*.txt)
        # symbols files (m7-symunion1): naming lanes append at the same place; both sides' entries kept, a rename's old line
        # dropped; refused when both sides changed one base line differently, or a name or an address ends up on two lines
        stages "$f"
        .venv/bin/python tools/orch/symmerge.py $S/mt.base $S/mt.u $S/mt.theirs $S/mt.out >> $L 2>&1 \
          || { echo "MERGE CONFLICT in $LANE: $f (symmerge refused: a line changed differently on both sides, or one name or one address on two lines; merge left open for the orchestrator)"; exit 1; }
        cp $S/mt.out $f; git add $f
        note="$note
$f: symbols merged (symmerge.py: both sides' entries kept, lines either side removed dropped, no name or address twice)." ;;
      config/release_milestones.yaml|docs/commands.md|tests/test_release_check.py)
        .venv/bin/python tools/orch/relmerge.py $f >> $L 2>&1 \
          || { echo "MERGE CONFLICT in $LANE: $f (relmerge refused; merge left open for the orchestrator)"; exit 1; }
        git add $f; rel=1
        note="$note
$f: release list appends merged (relmerge.py: both sides' entries by id, count, test ids)." ;;
      docs/pc-playthrough.md)
        # Keep Git's original result available in case playthrough_split cannot finish.
        cp "$f" "$S/mt.playthrough" && PB=$(git merge-base HEAD "$SHA") && git checkout --ours "$f" \
          || { echo "MERGE CONFLICT in $LANE: $f (could not prepare the playthrough merge)"; exit 1; }
        if .venv/bin/python tools/playthrough_split.py merge "$PB" "$SHA" >> "$L" 2>&1; then
          git add "$f"
          # Git may already have a separate conflict in a tracked segment file.
          if [ -z "$(git ls-files -u -- docs/playthrough)" ]; then
            git add docs/playthrough
          fi
        elif [ "$?" -eq 10 ]; then
          echo "MERGE CONFLICT in $LANE: $f (plain three-way result is in the working tree; merge left open for the orchestrator)"
          exit 1
        else
          cp "$S/mt.playthrough" "$f" || exit 1
          echo "MERGE CONFLICT in $LANE: $f (playthrough_split failed; restored Git's original hub conflict; see $L)"
          exit 1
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
            || { echo "MERGE CONFLICT in $LANE: $f (could not install or stage the renamed merge; merge left open for the orchestrator)"; exit 1; }
          note="$note
$f: renames merged (renamemerge.py: each side's renames applied to the other side's text)."
        else
          echo "MERGE CONFLICT in $LANE: $f (merge left open for the orchestrator)"; exit 1
        fi ;;
    esac
  done
fi
# docs/claims.md however it merged (m7-orchtool1): a clean line merge can split the table too (a side's blank line between rows);
# refused before any build, the merge left staged for the orchestrator
if ! git diff --cached --quiet HEAD -- docs/claims.md; then
  if ! git show :docs/claims.md > "$S/mt.claims" 2>> "$L" || ! .venv/bin/python tools/claimslint.py "$S/mt.claims" >> "$L" 2>&1; then
    echo "MERGE CONFLICT in $LANE: docs/claims.md (the merged table fails tools/claimslint.py; see $L; merge left staged for the orchestrator)"
    exit 1
  fi
fi
# docs/naming.md and docs/naming-log.md however they merged (m7-uniondup1): a clean three-way merge copied naming-log.md sections too
# (both sides held a section once, the merge base none, at different places); the staged file is checked against both parents and
# every merge base (tools/orch/docunion.py: by section; it reads the bases but does not use them); refused before any build, the merge left staged
for f in docs/naming.md docs/naming-log.md; do
  git diff --cached --quiet HEAD -- "$f" && continue
  DB=()  # one file per merge base (a file the base lacks is empty, like a side that lacks it)
  for b in $(git merge-base --all HEAD $SHA); do
    git show "$b:$f" > "$S/du.base${#DB[@]}" 2>> "$L" || : > "$S/du.base${#DB[@]}"
    DB+=("$S/du.base${#DB[@]}")
  done
  { git show "HEAD:$f" > "$S/du.ours" || : > "$S/du.ours"; git show "$SHA:$f" > "$S/du.theirs" || : > "$S/du.theirs"; } 2>> "$L"
  if [ ${#DB[@]} = 0 ] || ! git show ":$f" > "$S/du.out" 2>> "$L" \
     || ! .venv/bin/python tools/orch/docunion.py "${DB[0]}" "$S/du.ours" "$S/du.theirs" "$S/du.out" "${DB[@]:1}" >> "$L" 2>&1; then
    echo "MERGE CONFLICT in $LANE: $f (the merge copies a section or a row: tools/orch/docunion.py; see $L; merge left staged for the orchestrator)"
    exit 1
  fi
done
# the functest registry however it merged (m7-sceneal1; m7-harden8fix4 r1 review P2 #1: regmerge.py put an added entry inside a
# backslash-continued comment, which compiles and drops the test): the registered tests of the merged functest.h and main.c, read from
# preprocessed text, must be both sides' union less what a side removed (tools/orch/regcheck.py); else refused before any build, the
# merge left staged for a hand resolve. Checked whenever either parent changed the file since the merge base or the staged result
# differs from a parent (m7-sceneal1 r1 review P2 #1: a resolve that returns OURS byte for byte can still drop THEIRS' entry)
RG=$(git merge-base HEAD $SHA)
for f in src/pc/functest/functest.h src/pc/functest/main.c; do
  git diff --quiet $RG HEAD -- "$f" && git diff --quiet $RG $SHA -- "$f" && git diff --cached --quiet HEAD -- "$f" && continue
  { git show "$RG:$f" > "$S/rg.base" && git show "HEAD:$f" > "$S/rg.ours" && git show "$SHA:$f" > "$S/rg.theirs" && git show ":$f" > "$S/rg.out"; } 2>> "$L" \
    && .venv/bin/python tools/orch/regcheck.py "$S/rg.base" "$S/rg.ours" "$S/rg.theirs" "$S/rg.out" >> "$L" 2>&1 \
    || { echo "MERGE CONFLICT in $LANE: $f (the merged registry is not both sides' tests: tools/orch/regcheck.py; see $L; merge left staged for the orchestrator)"; exit 1; }
done
# release list: always block-merged when the lane changed it (a clean line merge had brought back retired entries)
RB=$(git merge-base HEAD $SHA)
if ! git diff --quiet $RB $SHA -- config/release_milestones.yaml && ! git diff --quiet HEAD $SHA -- config/release_milestones.yaml; then  # identical yaml (criss-cross bases): nothing to merge
  .venv/bin/python tools/orch/relblock.py $RB $SHA HEAD >> $L 2>&1 \
    || { echo "MERGE CONFLICT in $LANE: config/release_milestones.yaml (relblock: both sides changed one entry; merge left open for the orchestrator)"; exit 1; }
  git add config/release_milestones.yaml; rel=1
fi
# a merge that changes the symbol files or a splat yaml re-splits asm/ (--force-splat), and `ninja expected` brings expected/ up to date
# (its splat edge depends on those files) (m7-retrolint3, gate128: a merged rename left expected/ naming the old symbol)
FS=; git diff --cached --name-only HEAD | grep -qE '^config/(symbols\..*\.txt|splat.*\.yaml)$' && FS=--force-splat
check_failed() {
  echo "CHECK FAILED${1:+ ($1)} in $LANE (merge staged, not committed; see $L)" | tee -a "$L"
  exit 1
}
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
  if git merge --abort >> "$L" 2>&1; then ab="merge aborted, nothing committed"; else ab="git merge --abort failed: merge left staged"; fi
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
