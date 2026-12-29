#!/usr/bin/env bash
# The worker command passed to /opt/mml/entry.sh. The controller reads the last verdict for this revision.
set -eu
mode=$1 rev=$2 force=$3
shift 3
fail() { echo "orch-mjs $rev FAILED $*"; exit 1; }
step() { local label=$1; shift; echo "orch-mjs $rev running $label"; "$@" || fail "$label"; }
[[ -n ${MJS_JOB_ID:-} && $(git rev-parse HEAD) == "$rev" ]] || fail "MJS: wrong worker checkout"
: "${MJS_CPUS:?}"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p .team/orch
if [[ -n ${MML_PYTEST_TIMES:-} ]]; then
  printf '%s' "$MML_PYTEST_TIMES" | base64 -d > .team/orch/pytest-times.tsv
fi
if [[ $mode == merge ]]; then
  # LANE_TIPS is one tip, or a batch's tips oldest first, comma-separated (m7-batchmerge1): HEAD is then a chain of merge commits
  # along the first parent, one per tip (its second parent), ending on $base; each step is checked as its own merge was
  base=$1 lane_tips=$2 release=$3 lookup=$4
  shift 4
  IFS=, read -ra tips <<< "$lane_tips"
  (( ${#tips[@]} )) || fail "MJS: no lane tip"
  # Demotion permissions per tip (m7-batchmerge1fix1): `--tip-allow K:NAME` holds for tip K only (its own brief names it), any other
  # argument (a manual `--allow NAME`) for every tip; LOOKUP is one brief-lookup result, or one per tip, comma-separated.
  IFS=, read -ra lookups <<< "$lookup"
  common=() tip_allow=()
  while (( $# )); do
    if [[ $1 == --tip-allow && $# -ge 2 && $2 == *:* ]]; then
      k=${2%%:*}
      [[ $k =~ ^[0-9]+$ ]] && (( k < ${#tips[@]} )) || fail "MJS: --tip-allow $2 names no tip"
      tip_allow[k]+=${2#*:}$'\n'
      shift 2
    else
      common+=("$1"); shift
    fi
  done
  steps=() parents=()
  c=$(git rev-parse HEAD)
  for (( i = ${#tips[@]} - 1; i >= 0; i-- )); do
    [[ $(git rev-parse -q --verify "$c^2" 2>/dev/null) == "${tips[i]}" ]] || fail "MJS: wrong merge parents"
    steps[i]=$c
    c=$(git rev-parse "$c^1")
    parents[i]=$c
  done
  [[ $c == "$base" ]] || fail "MJS: wrong merge parents"
  conflicts=()
  if ! git diff --quiet "$base" HEAD -- docs/claims.md; then
    .venv/bin/python tools/claimslint.py || conflicts+=(docs/claims.md)
  fi
  for i in "${!tips[@]}"; do
    ours=${parents[i]} lane_tip=${tips[i]} merged=${steps[i]}
    ancestor=$(git merge-base "$ours" "$lane_tip")
    for f in src/pc/functest/functest.h src/pc/functest/main.c; do
      if git diff --quiet "$ancestor" "$ours" -- "$f" && git diff --quiet "$ancestor" "$lane_tip" -- "$f" &&
         git diff --quiet "$ours" "$merged" -- "$f"; then continue; fi
      if ! { git show "$ancestor:$f" > "$tmp/base" && git show "$ours:$f" > "$tmp/ours" &&
             git show "$lane_tip:$f" > "$tmp/theirs" && git show "$merged:$f" > "$tmp/merged" &&
             .venv/bin/python tools/orch/regcheck.py "$tmp/base" "$tmp/ours" "$tmp/theirs" "$tmp/merged"; }; then
        [[ " ${conflicts[*]} " == *" $f "* ]] || conflicts+=("$f")
      fi
    done
  done
  if (( ${#conflicts[@]} )); then
    printf 'orch-mjs %s CONFLICT %s\n' "$rev" "${conflicts[*]}"
    exit 1
  fi
  if [[ -f tools/demotecheck.py ]]; then
    for i in "${!tips[@]}"; do                       # each tip against the tree it was merged onto (one tip: $base, as before)
      rc=0
      own=("${common[@]}")
      while IFS= read -r n; do [[ -z $n ]] || own+=(--allow "$n"); done <<< "${tip_allow[i]:-}"
      tip_lookup=${lookups[i]:-${lookups[0]:-ok}}
      .venv/bin/python tools/demotecheck.py "${tips[i]}" --against "${parents[i]}" "${own[@]}" > "$tmp/demote" 2>&1 || rc=$?
      cat "$tmp/demote"
      if [[ $rc == 1 && $tip_lookup == ok ]]; then
        names=$(sed -n 's/^demotecheck: .* read): //p' "$tmp/demote")
        fail "demotions no brief names: ${names:-see log}"
      elif [[ $rc != 0 ]]; then
        echo "orch-mjs $rev ERROR tools/demotecheck.py failed (exit $rc; brief lookup $tip_lookup)"
        exit 2
      fi
    done
  fi
elif [[ $mode != gate ]]; then
  fail "unknown job $mode"
fi
source tools/orch/merge_build.sh
if [[ $mode == merge ]]; then
  # m7-gatevk20a: what only the Vulkan build compiles (the renderer with MML_VK=1, its shaders, its tests' C programs), when
  # either side of a merged tip touched it since its merge base; nothing is run, and build/pc is the ordinary build again
  # afterwards. 10 = not needed; any other answer than 0 or 10 (a tree that cannot be read) fails: never a silent skip.
  vk=0
  .venv/bin/python tools/pc/vk_compile.py --needed "$base" "${tips[@]}" || vk=$?
  case $vk in
    0) step 'make pc-vk-compile' make pc-vk-compile ;;
    10) ;;
    *) fail "vk compile: cannot tell whether the merge needs it (exit $vk)" ;;
  esac
  # m7-wingate20a: cross-compile and link the Windows PC port with MML_VK=1 (release pc_game.exe among the programs), when
  # either side of a merged tip touched a Windows build input since its merge base; runs nothing on Windows. 10 = not needed;
  # any other answer than 0 or 10 fails closed.
  win=0
  .venv/bin/python tools/pc/win/win_compile.py --needed "$base" "${tips[@]}" || win=$?
  case $win in
    0) step 'make pc-win-compile' make pc-win-compile ;;
    10) echo "orch-mjs $rev note: windows build left out (merge touches no Windows build input)" ;;
    *) fail "windows build: cannot tell whether the merge needs it (exit $win)" ;;
  esac
  # BASE compare (m7-mergebase1): fails only on a failure the merge adds over $base, run in this job on this host; exit 3 = no verdict
  if ! .venv/bin/python tools/orch/mergetests.py --base "$base" --base-compare --known docs/mergetests-known-failures.md \
       --write-plan "$tmp/plan" --failed "$tmp/failed"; then
    ids=$(paste -sd ' ' "$tmp/failed" 2>/dev/null || true)
    fail "pytest: ${ids:-no ids}"
  fi
  if [[ -s $tmp/plan ]]; then
    # The list is taken before any test runs: a file a test leaves behind is no product.
    products=$(.venv/bin/python tools/orch/merge_parts.py --products) || fail "merge build products"
    rc=0
    .venv/bin/python tools/orch/merge_parts.py --inline "$base" "$tmp/plan" "$tmp/failed" || rc=$?
    case $rc in
      0) rm -- "$tmp/plan" ;;     # every selected test ran here: a plain PASS
      4) ;;                       # NEEDS_PARTS: the PARTS verdict below
      *) ids=$(paste -sd ' ' "$tmp/failed" 2>/dev/null || true); fail "pytest: ${ids:-no ids}" ;;
    esac
  fi
  if [[ $release == 1 ]]; then
    step 'release pytest' python3 tools/mml_temp.py run --timeout 1500 pytest nice .venv/bin/python -m pytest -q \
      tests/test_release_check.py tests/test_pc_frame.py tests/test_story_card.py tests/test_jev_play.py tests/test_doorroute.py
  fi
else
  # A regular file also works when the scheduler captures stdout through a pipe.
  : > "$tmp/pytest.log"
  rc=0
  MML_FARM=0 GATE_PYTEST_REV="$rev" bash tools/orch/gate_pytest.sh "$tmp/pytest.log" || rc=$?
  cat "$tmp/pytest.log"
  [[ $rc == 0 ]] || fail 'gate pytest'
  step 'make pc-test' make pc-test
  step 'make pc-san-test' make pc-san-test
fi
if [[ -s $tmp/plan ]]; then
  echo "orch-mjs $rev PARTS $products $(cat "$tmp/plan")"
else
  echo "orch-mjs $rev PASS"
fi
