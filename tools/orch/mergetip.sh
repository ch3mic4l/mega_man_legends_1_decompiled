#!/usr/bin/env bash
# usage: bash tools/orch/mergetip.sh LANE SHA "what it contains" [LANE2 SHA2 "what it contains" ...]
# Form a detached merge, check its commit in MJS, then fast-forward the integration checkout under both locks.
# Batch (m7-batchmerge1, RETRO1215-Q1 (a)): two or more LANE SHA TEXT triples are merged one by one, oldest first, onto one
# scratch tree (one merge commit per tip, its own message), and ONE MJS merge check runs on the stacked result. A tip whose
# scratch merge conflicts or that git refuses leaves the batch (`BATCH dropped LANE SHA: WHY`; nothing kept, it stays open); a
# tip the stack already holds is `BATCH contained LANE SHA in REV`. Green: integration fast-forwards to the stack and each tip
# gets `BATCH merged LANE SHA as MERGE` (and its merge.log line). Any other failure exits 1 with nothing merged and no scratch
# merge kept, so orch_automerge.py falls back to one tip at a time (whose own failures keep today's handling). Exit 3 as below.
# Exit 4: MJS preflight or submission unavailable. Leave the entire batch ready.
# Exit 0: merged (merge.log names the MJS job), or already contained without checks. Exit 2: usage.
# Exit 3: gate/mergetip busy or a live or retained scratch merge is open. Exit 1: MERGE CONFLICT (scratch
# index retained), MERGE REFUSED (Git diagnostic), CHECK FAILED (step and MJS ID) or demotecheck tool error.
# No push here. The full gate owns the green revision used by the push consumer.
root=$(git -C "$(dirname "$0")" rev-parse --show-toplevel) && cd "$root" || exit 1
L=$PWD/.team/orch/mergetip.log
INTEGRATION=$(python3 tools/branches.py integration) || exit 2
(( $# >= 3 && $# % 3 == 0 )) || { echo "usage: mergetip.sh LANE SHA MSG [LANE SHA MSG ...]"; exit 2; }
LANES=(); SHAS=(); MSGS=()
while (( $# )); do
  [ -n "$3" ] || { echo "usage: mergetip.sh LANE SHA MSG [LANE SHA MSG ...]"; exit 2; }
  LANES+=("$1"); SHAS+=("$2"); MSGS+=("$3"); shift 3
done
batch=0; (( ${#SHAS[@]} == 1 )) || batch=1
LANE=${LANES[0]}; SHA=${SHAS[0]}; MSG=${MSGS[0]}
(( ! batch )) || { LANE=batch; SHA=$(IFS=,; echo "${SHAS[*]}"); }
# the gate lock (m7-gatelock1, 2026-11-17): held shared on fd 9 for the whole merge (a gate holds it exclusively and refuses to start
# under it); while a gate runs here, refuse with exit 3 and touch nothing (no merge, no log line).
GK=$PWD/.team/orch/gate.lock
# Some private runners require read access for a shared flock, even on first creation.
# <> creates without truncating a gate's record if it wins the race.
if [ -e "$GK" ]; then exec 9<"$GK"; else mkdir -p .team/orch && exec 9<>"$GK"; fi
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
for i in "${!SHAS[@]}"; do
  commit=$(git rev-parse --verify -q "${SHAS[i]}^{commit}") || { echo "mergetip.sh: ${SHAS[i]} names no commit"; exit 2; }
  SHAS[i]=$commit
done
if (( batch )); then SHA=$(IFS=,; echo "${SHAS[*]}"); else SHA=${SHAS[0]}; fi
TR="

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01YFDT4yWRMxqLpEDjetVZFV"
conflict="$root/.team/orch/merge-conflict"
if [[ -e $conflict ]]; then
  echo "mergetip.sh: a merge is open in $conflict; finish it and remove the scratch worktree first; not merging $LANE $SHA"
  exit 3
fi
# Exit 4 is a temporary admission failure, including for batches.
python3 "$root/tools/orch/mjs_job.py" --probe || exit 4
[[ ! -L $conflict ]] || unlink "$conflict"
if (( batch )); then
  echo "=== $(date '+%F %T') batch of ${#SHAS[@]}: $(for i in "${!SHAS[@]}"; do printf '%s %s; ' "${LANES[i]}" "${SHAS[i]}"; done)" >> "$L"
else
  echo "=== $(date '+%F %T') $LANE $SHA" >> "$L"
fi
scratch=${MML_TMPDIR:-${XDG_CACHE_HOME:-$HOME/.cache}/mml-tmp}
mkdir -p "$scratch" && S=$(mktemp -d "$scratch/mergetip.XXXXXXXX") || exit 1
work=$S/tree
job=unassigned
rollback=0
applying=0
created=()
original_pins=()
original_paths=()
patches() {
  [[ ! -e tools/maspsx/.git ]] || MASPSX_PATCH_DIR="$2" "$root/tools/maspsx-patch.sh" "$1"
}
restore() {
  local i rc=0
  if (( applying )); then patches revert-applied "$work/tools/maspsx-patches" || rc=1; fi
  for i in "${!original_paths[@]}"; do
    git -C "${original_paths[i]}" checkout --quiet --detach "${original_pins[i]}" &&
      git -C "${original_paths[i]}" submodule update --init --recursive --checkout || rc=1
  done
  for path in "${created[@]}"; do rm -rf -- "$path"; done
  patches apply "$root/tools/maspsx-patches" || rc=1
  return "$rc"
}
cleanup() {
  local rc=$?
  trap '' INT TERM
  if (( rollback )) && [[ $(git rev-parse HEAD) == "$base" ]]; then
    restore >> "$L" 2>&1 || echo "CHECK FAILED (submodule restore) in $LANE (MJS $job; see $L)" | tee -a "$L"
  fi
  if [[ ! -e $S/keep-conflict ]]; then
    if [[ -e $work/.git ]]; then git worktree remove --force "$work" >> "$L" 2>&1 || return 1; fi
    rm -rf -- "$S"
  fi
  return "$rc"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

check_failed() {
  # The job's key travels with the line (m7-splatrc1fix1): orch_automerge.py keeps both with the hold, and `--rerun` gives a fresh key
  # only once MJS confirms that job ended. mjs_job.py logs `orch-mjs: KEY job ID` for each submit; the last one for this job counts.
  local key=
  [[ $job == unassigned || ! -f $L ]] || key=$(sed -n "s/^orch-mjs: \([^ ]*\) job $job\$/\1/p" "$L" | tail -n 1)
  echo "CHECK FAILED ($1) in $LANE (nothing merged; MJS $job${key:+ key $key}; see $L)" | tee -a "$L"
  exit 1
}
refused_by_git() {
  local why
  why=$(tr '\n' ' ' < "$S/git.error" | cut -c1-300)
  cat "$S/git.error" >> "$L"
  echo "MERGE REFUSED (git: ${why% }) in $LANE (nothing touched; the tip stays open; see $L)" | tee -a "$L"
  exit 1
}
# The Git commit hook or worker can refuse a resolved path. Leave the resolution and
# both parents available to the orchestrator in the detached worktree.
keep_validation_conflict() {
  local file why
  for file in "$@"; do
    case "$file" in
      docs/claims.md)
        why="the merged table fails tools/claimslint.py; see $L; merge left staged for the orchestrator"
        if [[ -s $S/claims.stages ]]; then
          git update-index --force-remove -- "$file" && git update-index --index-info < "$S/claims.stages" &&
            cp "$S/claims.markers" "$file" || return 1
          why="the union merge fails tools/claimslint.py after exact-row deduplication; see $L; merge left open for the orchestrator"
        fi ;;
      src/pc/functest/functest.h|src/pc/functest/main.c)
        why="the merged registry is not both sides' tests: tools/orch/regcheck.py; see $L; merge left staged for the orchestrator" ;;
      *) return 1 ;;
    esac
    echo "MERGE CONFLICT in $LANE: $file ($why)"
  done
  touch "$S/keep-conflict"
  echo "MERGE CONFLICT in $LANE: $# file(s) left for the orchestrator: $* (every other conflicted file resolved and staged in $work; see $L)"
}
# run.py walks the recorded Git objects recursively. Borrow complete local object stores
# for publication only. Materialize a missing pin in an independent clone so even 'submodule
# init' for a rejected proposal cannot modify the integration checkout's configuration.
has_pin() {
  local repo=$1 rev=$2 entry path pin tree
  [[ -e $repo/.git ]] && tree=$(git -C "$repo" ls-tree -r "$rev") || return 1
  while IFS= read -r entry; do
    [[ $entry == '160000 commit '* ]] || continue
    path=${entry#*$'\t'}
    pin=${entry%$'\t'*}; pin=${pin##* }
    has_pin "$repo/$path" "$pin" || return 1
  done <<< "$tree"
}
prepare_publisher() {
  local entry path pin source remote
  git -C "$work" ls-tree -rz HEAD > "$S/tree.entries" || return 1
  while IFS= read -r -d '' entry; do
    [[ $entry == '160000 commit '* ]] || continue
    path=${entry#*$'\t'}
    pin=${entry%$'\t'*}; pin=${pin##* }
    source=$root/$path
    if ! has_pin "$source" "$pin"; then
      if [[ ! -d $S/pins ]]; then
        git clone -q --shared --no-checkout -- "$root" "$S/pins" || return 1
        remote=$(git remote get-url origin 2>/dev/null) && git -C "$S/pins" remote set-url origin "$remote"
      fi
      git -C "$S/pins" checkout -q --detach "$rev" &&
        git -C "$S/pins" submodule update --init --recursive --checkout -- "$path" || return 1
      source=$S/pins/$path
    fi
    rmdir -- "$work/$path" && ln -s "$source" "$work/$path" || return 1
  done < "$S/tree.entries"
}
# On green only, install the candidate pins while the integration ref and index still name the
# first parent. A conflicting local submodule edit refuses checkout; roll back any earlier pins.
install_pins() {
  local entry path pin old url
  rollback=1
  patches revert "$root/tools/maspsx-patches" || return 1
  while IFS= read -r -d '' entry; do
    [[ $entry == '160000 commit '* ]] || continue
    path=${entry#*$'\t'}
    pin=${entry%$'\t'*}; pin=${pin##* }
    if [[ -e $path/.git ]]; then
      old=$(git -C "$path" rev-parse HEAD) || return 1
      original_paths+=("$path"); original_pins+=("$old")
      git -C "$path" cat-file -e "$pin^{commit}" 2>/dev/null ||
        git -C "$path" fetch "$work/$path" "$pin" || return 1
    else
      # Keep a pre-existing nonempty directory intact. Git clone accepts an empty directory.
      url=$(git -C "$work/$path" remote get-url origin) || return 1
      git clone -q --no-checkout -- "$work/$path" "$path" || return 1
      created+=("$path")
      git -C "$path" remote set-url origin "$url" || return 1
    fi
    git -C "$path" checkout -q --detach "$pin" &&
      git -C "$path" submodule update --init --recursive --checkout || return 1
  done < "$S/tree.entries"
  applying=1
  patches apply "$work/tools/maspsx-patches"
}

# m7-mergebase1: the merge's mergetests run passes over failures BASE shares and logs each as `mergetests: KNOWN ...` (the worker log
# is in $L); append this job's to the tracked list and commit that file alone ([docs], no code), so they stay visible. Information only:
# never a skip list. A failed append or commit restores the file and is logged; the merge stands.
KNOWN=docs/mergetests-known-failures.md
record_known() {
  [[ -f $KNOWN && $job != unassigned ]] || return 0
  local out id
  local -a ids=()
  for id in "$@"; do ids+=(--job "$id"); done
  out=$(.venv/bin/python tools/orch/mergetests.py --record-known "$L" "${ids[@]}" --known "$KNOWN" 2>&1) || {
    echo "mergetip.sh: known-failure list not updated: $out" >> "$L"; git checkout -q -- "$KNOWN"; return 0; }
  git diff --quiet -- "$KNOWN" && return 0
  if ! git commit -q -m "[docs] mergetests known failures: MJS $job ($LANE $SHA)$TR" -- "$KNOWN" >> "$L" 2>&1; then
    echo "mergetip.sh: known-failure list commit failed (MJS $job); file restored" >> "$L"; git checkout -q -- "$KNOWN"
  else
    echo "mergetip.sh: $out (MJS $job)" >> "$L"
  fi
}

# m7-batchmerge1: stack the batch's tips on $base in the scratch worktree, oldest first, each with merge_candidate.sh (its own merge
# commit and message, its resolvers). A tip whose scratch merge fails (a conflict, a git refusal, a refused commit) is dropped: the
# scratch tree goes back to the stack before it, nothing is kept for the orchestrator (the tip stays open; its own merge, one at a
# time, shows the conflict as today). A tip the stack already holds is reported contained. Sets stacked (indexes), merges (their
# merge commits) and the release flag in $S/release (any tip's). Each build starts with a `BATCH build on BASE` line: a rebuild (the
# integration branch moved) voids every BATCH record before it, and automerge reads only the records after the last one
# (m7-batchmerge1fix1).
build_batch() {
  local i prev why rel=0
  stacked=(); merges=()
  echo "BATCH build on $base (earlier BATCH records are void)" | tee -a "$L"
  git worktree add -q --detach "$work" "$base" >> "$L" 2>&1 || return 1
  if [[ ! -e $work/.venv ]]; then ln -s "$root/.venv" "$work/.venv" || return 1; fi
  for i in "${!SHAS[@]}"; do
    prev=$(git -C "$work" rev-parse HEAD) || return 1
    if git merge-base --is-ancestor "${SHAS[i]}" "$prev"; then
      echo "BATCH contained ${LANES[i]} ${SHAS[i]} in $prev" | tee -a "$L"
      continue
    fi
    rm -f -- "$S/keep-conflict" "$S/release"
    if (cd "$work" && LANE=${LANES[i]} && SHA=${SHAS[i]} && MSG=${MSGS[i]} && base=$prev &&
        source "$root/tools/orch/merge_candidate.sh") > "$S/step.out" 2>&1; then
      cat "$S/step.out" >> "$L"
      [[ $(cat "$S/release" 2>/dev/null) != 1 ]] || rel=1
      stacked+=("$i"); merges+=("$(git -C "$work" rev-parse HEAD)")
    else
      cat "$S/step.out" >> "$L"
      why=$(grep . "$S/step.out" | tail -n 1 | cut -c1-240)
      git -C "$work" merge --abort >> "$L" 2>&1 || true
      git -C "$work" reset -q --hard "$prev" >> "$L" 2>&1 || return 1
      rm -f -- "$S/keep-conflict"
      echo "BATCH dropped ${LANES[i]} ${SHAS[i]}: ${why:-its scratch merge failed} (left out of the batch; it stays open)" | tee -a "$L"
    fi
  done
  echo "$rel" > "$S/release"
  (( ${#stacked[@]} )) || { echo "BATCH FAILED (no tip left to stack) (nothing merged; see $L)" | tee -a "$L"; return 1; }
}

while :; do
  rm -f -- "$S/result" "$S/claims.stages" "$S/claims.markers"
  job=unassigned
  base=$(git rev-parse --verify HEAD) || exit 1
  if [[ $(git symbolic-ref --short -q HEAD) != "$INTEGRATION" ]]; then
    echo "MERGE REFUSED (git: expected branch $INTEGRATION) in $LANE (nothing touched; see $L)" | tee -a "$L"
    exit 1
  fi
  if (( batch )); then
    build_batch || exit 1
    tips=(); for i in "${stacked[@]}"; do tips+=("${SHAS[i]}"); done
    TIPS=$(IFS=,; echo "${tips[*]}")
  else
    if git merge-base --is-ancestor "$SHA" "$base"; then
      echo "tip $SHA already in $INTEGRATION at $base: no checks" | tee -a "$L"
      exit 0
    fi
    git worktree add -q --detach "$work" "$base" >> "$L" 2>&1 || exit 1
    if [[ ! -e $work/.venv ]]; then ln -s "$root/.venv" "$work/.venv" || exit 1; fi
    # Use the installed resolver from integration, with all its Git/file edits directed at scratch.
    if ! (cd "$work" && source "$root/tools/orch/merge_candidate.sh"); then
      if [[ -f $S/keep-conflict ]]; then ln -s "$work" "$conflict" || exit 1; fi
      exit 1
    fi
    tips=("$SHA"); TIPS=$SHA
  fi
  rev=$(git -C "$work" rev-parse HEAD) || exit 1
  # Use Git's unpack-trees dry run to catch an overlapping live edit before spending an MJS job.
  git read-tree -n -m -u "$base" "$rev" 2> "$S/git.error" || refused_by_git
  force=0
  git diff --quiet "$base" "$rev" -- 'config/symbols.*.txt' 'config/splat*.yaml' || force=1
  # Each tip's brief-named demotions allow that demotion in that tip only (m7-batchmerge1fix1): `--tip-allow K:NAME` for tip K of
  # $TIPS, and one brief-lookup result per tip (comma-separated, same order). A manual MERGETIP_ALLOW_DEMOTE name (--allow) holds
  # for every tip.
  lookups=()
  allow=()
  for k in "${!tips[@]}"; do
    t=${tips[k]}; lookups[k]=ok
    if [[ -f tools/demotecheck.py ]] && ! git diff --quiet "$base...$t" -- src include config/compilers.yaml; then
      if .venv/bin/python tools/demotecheck.py "$t" --find-tip --list-named > "$S/names" 2>> "$L"; then
        while IFS= read -r n; do allow+=(--tip-allow "$k:$n"); done < "$S/names"
      else
        cat "$S/names" >> "$L"; lookups[k]=unavailable
      fi
    fi
  done
  lookup=$(IFS=,; echo "${lookups[*]}")
  read -ra manual <<< "${MERGETIP_ALLOW_DEMOTE:-}"
  for n in "${manual[@]}"; do allow+=(--allow "$n"); done
  prepare_publisher >> "$L" 2>&1 || check_failed 'submodule update: git submodule update --init --recursive --checkout'
  rc=0
  python3 "$root/tools/orch/mjs_job.py" merge "$LANE" "$rev" "$work" "$S/result" "$L" \
    "$force" "$base" "$TIPS" "$(cat "$S/release")" "$lookup" "${allow[@]}" || rc=$?
  mapfile -t result < "$S/result" || check_failed 'MJS: no verdict'
  if [[ $rc == 4 && ${result[0]} == unassigned ]]; then
    echo "mergetip.sh: MJS NOT NOW: ${result[*]:1}" | tee -a "$L"
    exit 4
  fi
  job=${result[0]:-unassigned}
  if [[ -e $(git rev-parse --git-path MERGE_HEAD) ]]; then
    echo "mergetip.sh: a merge is open; not merging $LANE $SHA"; exit 3
  fi
  if [[ $(git rev-parse HEAD) != "$base" ]]; then
    echo "mergetip.sh: $INTEGRATION moved during MJS $job; rebuilding from its new HEAD" >> "$L"
    git worktree remove --force "$work" >> "$L" 2>&1 || exit 1
    continue
  fi
  [[ $(git symbolic-ref --short -q HEAD) == "$INTEGRATION" ]] || check_failed "integration branch changed"
  if (( batch )) && [[ $rc == 3 || $rc == 2 ]]; then          # a batch keeps no scratch merge: one tip at a time shows it
    echo "CHECK FAILED (${result[*]:1}) in batch (nothing merged; MJS $job; see $L)" | tee -a "$L"; exit 1
  fi
  if [[ $rc == 3 ]]; then
    # Reopen only the scratch merge, leaving its validated edits in the index. Remove
    # borrowed gitlink checkouts before handing this worktree to a human.
    (cd "$work" || exit 1
     while IFS= read -r -d '' entry; do
       [[ $entry == '160000 commit '* ]] || continue
       path=${entry#*$'\t'}
       if [[ -L $path ]]; then unlink "$path" && mkdir -p "$path" || exit 1; fi
     done < "$S/tree.entries"
     git update-ref --no-deref HEAD "$base" "$rev" &&
       printf '%s\n' "$SHA" > "$(git rev-parse --git-path MERGE_HEAD)" &&
       git show -s --format=%B "$rev" > "$(git rev-parse --git-path MERGE_MSG)" &&
       keep_validation_conflict "${result[@]:1}") || exit 1
    ln -s "$work" "$conflict"
    exit 1
  fi
  if [[ $rc == 2 ]]; then
    # An unavailable brief makes the allow list empty. The worker still
    # compared the parent and found a demotion, even on older workers.
    if [[ ${result[1]} == 'tools/demotecheck.py failed (exit 1; brief lookup unavailable)' ]]; then
      check_failed "${result[1]}"
    fi
    echo "mergetip.sh: ${result[1]} (nothing merged; MJS $job; see $L)" | tee -a "$L"; exit 1
  fi
  [[ $rc == 0 ]] || check_failed "${result[1]:-MJS: no verdict}"
  git diff --raw --no-renames --ignore-submodules=none "$base" "$rev" > "$S/gitlinks" || exit 1
  if grep -qE '^(:160000 |:[0-9]{6} 160000 )' "$S/gitlinks" ||
     ! git diff --quiet "$base" "$rev" -- tools/maspsx-patches; then
    install_pins >> "$L" 2>&1 || check_failed 'submodule update: git submodule update --init --recursive --checkout'
  fi
  if ! git -c submodule.recurse=false merge --ff-only "$rev" > "$S/git.error" 2>&1; then
    if [[ $(git rev-parse HEAD) != "$base" && $rollback == 0 ]]; then
      git worktree remove --force "$work" >> "$L" 2>&1 || exit 1
      continue
    fi
    refused_by_git
  fi
  rollback=0
  record_known "${result[@]}"
  if (( batch )); then                                       # one merge.log line per tip, each naming its own merge commit
    for k in "${!stacked[@]}"; do
      i=${stacked[k]}
      echo "$(date '+%F %T') merged ${LANES[i]} ${SHAS[i]} as $(git rev-parse --short "${merges[k]}") (batch of ${#stacked[@]} at $(git rev-parse --short "$rev"); make check + pc-check + pc + mergetests; push at the next full gate) (MJS $job)" >> .team/orch/merge.log
      echo "BATCH merged ${LANES[i]} ${SHAS[i]} as ${merges[k]}" | tee -a "$L"
    done
    exit 0
  fi
  echo "$(date '+%F %T') merged $LANE $SHA as $(git rev-parse --short "$rev") (make check + pc-check + pc + mergetests; push at the next full gate) (MJS $job)" | tee -a .team/orch/merge.log
  exit 0
done
