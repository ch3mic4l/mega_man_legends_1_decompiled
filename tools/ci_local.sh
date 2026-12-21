#!/usr/bin/env bash
# Reproducibility check (docs/PLAN.md section 6, rule 7): a fresh worktree of a commit must set up, extract,
# build and `make check` byte-identically with nothing borrowed from the developer's tree except the disc image.
#
# Usage: tools/ci_local.sh [--rev REV] [--dir DIR] [--keep] [--pc | --steps LIST] [--help]
#   --rev REV   commit to test (default HEAD); uncommitted changes in this tree are NOT tested
#   --dir DIR   worktree location (default ${XDG_CACHE_HOME:-~/.cache}/mml-ci/<shortsha>-<timestamp>); must be
#               absent or empty and outside this repo
#   --keep      keep the worktree after a pass (it is always kept after a failure or interrupt)
#   --pc        also run the native PC port's checks (opt-in, after hygiene): make pc-check, pc-test, pc-san-test, pc-cd, pc-xa, pc-data, pc-gtelib
#   MJS steps: pc-test-mjs, pc-test-quick-mjs, pc-san-test-mjs test the clean committed revision.
#   --steps LIST  which PC checks to add: `base` (none), `all` (= --pc) or a comma list of pc-check,pc-farm-build,pc-test,pc-san-test,
#               pc-test-farm,pc-san-test-farm,pc-cd,pc-xa,pc-data,pc-gtelib (the two -farm steps run the function tests on the compute farm;
#               pc-farm-build builds committed PC programs on MJS and fetches verified outputs; after its MJS PASS the disc
#               checks pc-cd/pc-xa/pc-data/pc-gtelib run their *_check.py --no-build (no PC configure step, no Ninja here) and the other
#               steps `make -o pc -o pc-san`; inside MJS its backend builds in that job and later steps skip rebuilding);
#               win-check (last; m7-wincfg1, never in `all`): explicit Windows cross-build backend; invoke CI in MJS with MinGW
# Exit: 0 pass, 1 a step or the final cleanup failed, 2 usage or precondition error, 130 interrupted.
set -euo pipefail

usage() {
  cat <<'EOF'
Usage: tools/ci_local.sh [--rev REV] [--dir DIR] [--keep] [--pc | --steps LIST] [--help]

Checks that a clean checkout rebuilds byte-identically: `git worktree add --detach` of REV (default HEAD) outside
the repo, then, in it and each under `nice -n 10`, stopping at the first failure:
  setup -> tools -> extract -> build (make) -> check (make check) -> hygiene (make hygiene) -> clean tree
The clean-tree step requires `git status --porcelain --untracked-files=all` to succeed and be empty (the maspsx
patch is hidden by .gitmodules' `ignore = dirty`). `make redux` and `make smoke` are not part of it. With --pc (opt-in; never
in the default run, which stays the matching build's proof) the native PC port is checked too, after hygiene and before the
clean-tree step (the PC steps write only under build/): pc-check, pc-test (builds SDL3 from the source `make tools` fetched: a
few minutes), pc-san-test (the ASan+UBSan tree, SDL3 shared), then the disc-image checks pc-cd, pc-xa, pc-data and pc-gtelib (they use the
worktree's own extract and the rebuilt image `make check` wrote). Not included: pc-gte, pc-vram and the libgpu/libcd/otmap probes
(they need `make redux`).

Only the commit is tested: uncommitted changes in this tree are not (a warning says so). The one input taken from
this tree is a symlink to disks/us/MEGAMAN_LEGENDS.chd (never copied, modified or removed); no gitignored file is
copied, and the pinned-tool download cache is not shared.

Options:
  --rev REV   commit to test (default HEAD)
  --dir DIR   worktree directory (default ${XDG_CACHE_HOME:-$HOME/.cache}/mml-ci/<shortsha>-<timestamp>);
              must not exist or be empty, and must be outside this repo
  --keep      keep the worktree after a pass (a failed or interrupted run always keeps it)
  --pc        also run the PC port's checks (see above); adds the PC build's time (SDL3 is the long part) and ~1 GB
  --steps LIST  the PC checks to add: `base` (none, the default), `all` (the same as --pc) or a comma list of
              pc-check,pc-farm-build,pc-test,pc-san-test,pc-test-farm,pc-san-test-farm,pc-cd,pc-xa,pc-data,pc-gtelib,win-check (run in
              that order, whatever the order given; old -farm steps are retired; pc-farm-build
              builds build/pc and build/pc-san on MJS (tools/pc/pc_farm_build.py; dirty work stops:
              commit first; MJS unavailable: report it, no automatic fallback); after its MJS PASS (programs fetched)
              pc-cd, pc-xa, pc-data and pc-gtelib run tools/pc/<name>_check.py --no-build on them (no PC configure step and no
              Ninja here) and the other later steps `make -o pc -o pc-san`; inside an MJS job, after its backend builds, every later step runs
              `make -o pc -o pc-san`; none of these three is in `all`; the base steps always run). tools/ci_remote.sh passes its --steps through
  --help      this text

Output: one line per step and one summary line. Each step's full output is in <DIR>.logs/NN-<step>.log (next to
the worktree, so the clean-tree check does not see it); the logs are kept. While the run lives, <DIR>.logs/ci_local.pin
holds its pid, boot id, start time, commit and worktree for tools/ci_prune.sh (removed on exit).
Cleanup: after a pass without --keep the disc symlink is unlinked and the worktree removed with INT/TERM ignored
(a half-removed tree is worse than a slow exit). A failed cleanup makes the run FAIL; its summary line names the
failed operation and reports what is observed afterwards (directory on disk, `git worktree list`), not inferred.
Cost: needs the CHD and network access (submodule clones, pip packages, pinned tool downloads); about 2 GB of disk
and about 2 minutes here (setup and tools are network-bound, the rest is the build).
MJS steps: pc-test-mjs, pc-test-quick-mjs, pc-san-test-mjs. Each requires a clean committed tree.
No verdict (m7-tiptest1): a farm step that ends without one (tools/pc/pc_farm_build.py's `pc-farm-build: NO VERDICT: ...`,
tools/pc/functest_farm.py's `pc-functest FARM: NO VERDICT: ...`: a job queued past its deadline, the farm unreachable) is neither a
pass nor a failure: the summary line is `ci_local: <sha>: NO VERDICT (<step>: <why>), log: ..., worktree kept: ...` and the exit is 3.
Exit: 0 pass, 1 a step or the cleanup failed, 2 usage or precondition error, 3 no verdict (a farm step, above), 130 interrupted.
EOF
}

die() {
  echo "ci_local: $*" >&2
  exit 2
}

# set_steps LIST: PC_STEPS = the checks of PC_ALL named in LIST (`base` none, `all` every local one), in PC_ALL's order
set_steps() {
  local want="," item s
  PC_STEPS=()
  IFS=, read -ra items <<<"$1"
  [[ ${#items[@]} -gt 0 ]] || die "--steps needs a list: base, all or names from: ${PC_ALL[*]}"
  for item in "${items[@]}"; do
    case "$item" in
      base) ;;
      all) for s in "${PC_LOCAL[@]}"; do want="$want$s,"; done ;;
      *)
        [[ " ${PC_ALL[*]} " == *" $item "* ]] || die "unknown step '$item' (base, all or: ${PC_ALL[*]})"
        want="$want$item," ;;
    esac
  done
  for s in "${PC_ALL[@]}"; do
    [[ "$want" == *",$s,"* ]] && PC_STEPS+=("$s")
  done
  return 0
}

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$ROOT"

REV=HEAD
DIR=""
KEEP=0
PC_ALL=(pc-check pc-farm-build pc-test pc-san-test pc-test-mjs pc-test-quick-mjs pc-san-test-mjs pc-test-farm pc-san-test-farm pc-cd pc-xa pc-data pc-gtelib win-check)
PC_LOCAL=(pc-check pc-test pc-san-test pc-cd pc-xa pc-data pc-gtelib)   # `all` / --pc inside MJS: explicit in-job function-test backend
PC_STEPS=()    # the PC checks to run, in PC_ALL's order
while [[ $# -gt 0 ]]; do
  case "$1" in
    --rev) [[ $# -ge 2 ]] || die "--rev needs an argument"; REV="$2"; shift 2 ;;
    --dir) [[ $# -ge 2 ]] || die "--dir needs an argument"; DIR="$2"; shift 2 ;;
    --keep) KEEP=1; shift ;;
    --pc) PC_STEPS=("${PC_LOCAL[@]}"); shift ;;
    --steps) [[ $# -ge 2 ]] || die "--steps needs an argument"; set_steps "$2"; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *) usage >&2; die "unknown argument: $1" ;;
  esac
done

# Refuse retired farm targets before setup; pc-farm-build now uses MJS.
for s in "${PC_STEPS[@]}"; do
  case "$s" in
    *-farm) "$ROOT/.venv/bin/python" "$ROOT/tools/farm_gate.py" || exit 2 ;;
  esac
done

# --- preconditions -----------------------------------------------------------------------------------------
SHA="$(git rev-parse --verify --quiet "${REV}^{commit}")" || die "not a commit: $REV"
SHORT="$(git rev-parse --short "$SHA")"
CHD="$ROOT/disks/us/MEGAMAN_LEGENDS.chd"
[[ -e "$CHD" ]] || die "missing $CHD (the disc image is the one input this check needs)"

if [[ -z "$DIR" ]]; then
  DIR="${XDG_CACHE_HOME:-$HOME/.cache}/mml-ci/$SHORT-$(date +%Y%m%d-%H%M%S)"
fi
DIR="$(realpath -m -- "$DIR")"
case "$DIR/" in
  "$ROOT"/*) die "--dir must be outside the repo ($ROOT): $DIR" ;;
esac
case "$ROOT/" in
  "$DIR"/*) die "--dir must not contain the repo: $DIR" ;;
esac
if [[ -e "$DIR" || -L "$DIR" ]]; then
  [[ -d "$DIR" && ! -L "$DIR" ]] || die "--dir exists and is not a directory: $DIR"
  [[ -z "$(ls -A -- "$DIR")" ]] || die "--dir exists and is not empty: $DIR"
fi
LOGS="$DIR.logs"
[[ ! -e "$LOGS" ]] || die "log directory exists: $LOGS"

# --untracked-files=all: a status.showUntrackedFiles=no config must not hide anything
if ! DIRTY="$(git status --porcelain --untracked-files=all)"; then
  echo "ci_local: warning: git status failed in $ROOT; uncommitted changes, if any, are NOT tested (only $SHORT is)" >&2
elif [[ -n "$DIRTY" ]]; then
  echo "ci_local: warning: uncommitted changes in $ROOT are NOT tested (only $SHORT is)" >&2
fi

# --- state and cleanup ---------------------------------------------------------------------------------------
START=$SECONDS
STEP="startup" # phase currently running (for the interrupt report)
CHILD=""       # pid (= process group) of the running step
WT_MADE=0
CLEANUP=0      # 1 once the cleanup phase has begun: INT/TERM are ignored from then on

# Ignored (SIG_IGN, not a trap) so that the git children below inherit it: a terminal Ctrl-C reaches the whole
# foreground process group, and a half-removed worktree is worse than a slow exit.
begin_cleanup() {
  CLEANUP=1
  trap '' INT TERM
}

# Removes the worktree (cleanup phase). Only ever touches $DIR: the disc symlink is unlinked first so nothing can
# follow it. On failure names the operation in FAILED_OP (symlink | worktree remove | prune) and returns 1.
FAILED_OP=""
remove_worktree() {
  [[ $WT_MADE -eq 1 ]] || return 0
  begin_cleanup
  if [[ -L "$DIR/disks/us/MEGAMAN_LEGENDS.chd" ]]; then
    rm -f -- "$DIR/disks/us/MEGAMAN_LEGENDS.chd" || {
      FAILED_OP="symlink"
      echo "ci_local: cleanup: could not unlink the disc symlink" >&2
      return 1
    }
  fi
  git -C "$ROOT" worktree remove --force -- "$DIR" || {
    FAILED_OP="worktree remove"
    echo "ci_local: cleanup: git worktree remove failed" >&2
    return 1
  }
  git -C "$ROOT" worktree prune || {
    FAILED_OP="prune"
    echo "ci_local: cleanup: git worktree prune failed" >&2
    return 1
  }
  WT_MADE=0
}

# Describes what is observed now (directory on disk, git's worktree list), not what the failed step implies.
describe_worktree() {
  local listing registered
  if listing="$(git -C "$ROOT" worktree list --porcelain 2>/dev/null)"; then
    if grep -Fxq -- "worktree $DIR" <<<"$listing"; then registered=yes; else registered=no; fi
  else
    registered=unknown
  fi
  if [[ -e "$DIR" || -L "$DIR" ]]; then
    if [[ -L "$DIR/disks/us/MEGAMAN_LEGENDS.chd" ]]; then
      echo "worktree kept: $DIR"
    else
      echo "worktree partially removed (directory still exists; git registration: $registered; inspect or delete by hand): $DIR"
    fi
  else
    case "$registered" in
      no) echo "worktree removed: $DIR" ;;
      yes) echo "worktree directory removed, git still lists it (run: git worktree prune): $DIR" ;;
      *) echo "worktree directory removed, git registration unknown (git worktree list failed): $DIR" ;;
    esac
  fi
}

on_signal() {
  local sig="$1"
  [[ $CLEANUP -eq 0 ]] || return 0   # defensive: begin_cleanup ignores INT/TERM, nothing may interrupt the removal
  trap '' INT TERM
  if [[ -n "$CHILD" ]]; then
    kill -TERM -- "-$CHILD" 2>/dev/null || true
    sleep 2
    kill -KILL -- "-$CHILD" 2>/dev/null || true
  fi
  echo >&2
  echo "ci_local: $STEP ... INTERRUPTED ($sig)" >&2
  echo "ci_local: $SHORT: FAIL ($STEP, interrupted), log: $LOGS/, worktree kept: $DIR" >&2
  exit 130
}
trap 'on_signal INT' INT
trap 'on_signal TERM' TERM

# run_step NAME LABEL CMD...: CMD in the worktree, nice 10, own process group, full output in the step's log.
NUM=0
run_step() {
  local name="$1" label="$2"
  shift 2
  NUM=$((NUM + 1))
  local log
  printf -v log '%s/%02d-%s.log' "$LOGS" "$NUM" "$name"
  LAST_LOG="$log"
  STEP="$label"
  local t0=$SECONDS rc=0
  (
    cd "$DIR"
    # a developer shell's venv/python variables must not leak into the clean run
    unset VIRTUAL_ENV PYTHONHOME PYTHONPATH
    exec setsid nice -n 10 "$@"
  ) >"$log" 2>&1 &
  CHILD=$!
  wait "$CHILD" || rc=$?
  CHILD=""
  if [[ $rc -ne 0 ]]; then
    local nv
    nv=$(grep -m1 -E '^(pc-farm-build|pc-functest FARM|functest_mjs): NO VERDICT: ' "$log" 2>/dev/null || true)
    if [[ -n $nv ]]; then
      nv=${nv#*NO VERDICT: }
      echo "ci_local: $label ... NO VERDICT (exit $rc), log: $log"
      echo "ci_local: $SHORT: NO VERDICT ($label: ${nv:0:300}), log: $log, worktree kept: $DIR"
      exit 3
    fi
    echo "ci_local: $label ... FAILED (exit $rc), log: $log"
    echo "ci_local: $SHORT: FAIL ($label, exit $rc), log: $log, worktree kept: $DIR"
    exit 1
  fi
  echo "ci_local: $label ... ok ($((SECONDS - t0))s)"
  STEP="wrap-up"
}

# --- run -------------------------------------------------------------------------------------------------------
mkdir -p -- "$LOGS"
# the pin (task m7-ciprune1): "PID BOOT_ID START_TIME SHA DIR" of this run, for tools/ci_prune.sh. A --rev of HEAD or a branch can
# name another commit by the time a prune runs, so the prune trusts this file, not REV. Written before the tree exists and removed
# on exit; a pin whose process is gone (pid, boot id and start time no longer match) is ignored. Without a pin, a prune keeps
# every old tree while this run lives.
PIN="$LOGS/ci_local.pin"
CI_TMP=
cleanup_scratch() {
  rm -f -- "$PIN" "$PIN.tmp"
  if [[ -n "$CI_TMP" ]]; then
    # Close the lease first: on NFS (the farm's job scratch) removing the still-open .lease leaves a .nfsXXXX file, the
    # rmdir fails with ENOTEMPTY and, under set -e, the run exits 1 (m7-dualpath1fix1; mml_temp.scratch() does the same).
    [[ -z ${temp_fd:-} ]] || exec {temp_fd}>&-
    MML_TMPDIR="$TEMP_ROOT" python3 "$ROOT/tools/mml_temp.py" clean-ci "$CI_TMP"
  fi
}
trap cleanup_scratch EXIT
TEMP_ROOT="$(python3 "$ROOT/tools/mml_temp.py" prepare --warn ci_local.sh --sweep)" || die "cannot prepare temp storage"
CI_TMP="$(mktemp -d "$TEMP_ROOT/mml-ci-XXXXXXXX")" || die "cannot create run scratch"
exec {temp_fd}>"$CI_TMP/.lease" && flock -x "$temp_fd" || die "cannot lock run scratch"
export MML_TMPDIR="$TEMP_ROOT" TMPDIR="$CI_TMP"
pin_boot="" pin_stat="" pin_ok=0
if read -r pin_boot </proc/sys/kernel/random/boot_id && read -r pin_stat <"/proc/$$/stat"; then
  read -ra pin_fields <<<"${pin_stat##*) }"   # after "pid (comm) ": field 3 onwards, so the start time (field 22) is index 19
  [[ ${pin_fields[19]:-} =~ ^[0-9]+$ ]] &&
    printf '%s %s %s %s %s\n' "$$" "$pin_boot" "${pin_fields[19]}" "$SHA" "$DIR" >"$PIN.tmp" && mv -f -- "$PIN.tmp" "$PIN" && pin_ok=1
fi
[[ $pin_ok -eq 1 ]] ||
  echo "ci_local: warning: could not write $PIN; tools/ci_prune.sh keeps every old tree while this run lives" >&2
git worktree add --detach -- "$DIR" "$SHA" >"$LOGS/00-worktree.log" 2>&1 || {
  cat "$LOGS/00-worktree.log" >&2
  die "git worktree add failed (log: $LOGS/00-worktree.log)"
}
WT_MADE=1
echo "ci_local: testing $SHORT in $DIR (logs: $LOGS)"

# the only input from this tree: the read-only disc image, as a symlink (make extract writes MML.bin/.cue next to it)
mkdir -p -- "$DIR/disks/us"
ln -s -- "$CHD" "$DIR/disks/us/MEGAMAN_LEGENDS.chd"

# seed the download cache from this tree's bin/.cache (hard links, else copies; best effort), so `make tools` needs no
# network when the archives are already here (GitHub release downloads returned 504 for hours, 2026-11-08); fetch.py
# still checks every archive against the sha256 in tools/tools.lock, and it never writes an existing archive
if [[ -d "$ROOT/bin/.cache" ]]; then
  mkdir -p -- "$DIR/bin/.cache"
  for f in "$ROOT"/bin/.cache/*; do
    [[ -f "$f" && ! -L "$f" && "$f" != *.part ]] || continue
    ln -- "$f" "$DIR/bin/.cache/" 2>/dev/null || cp -- "$f" "$DIR/bin/.cache/" 2>/dev/null || true
  done
fi

run_step setup setup make setup
run_step tools tools make tools
run_step extract extract make extract
run_step build build make
run_step check check make check
run_step hygiene hygiene make hygiene
PASSED="setup, tools, extract, build, check, hygiene"
if [[ ${#PC_STEPS[@]} -gt 0 ]]; then
  # nice 19 and at most 16 jobs come from the Makefile's PC_JOBS (the cap was 3 on 31 GiB of RAM, where big parallel builds froze
  # the machine; 12 since the machine had 62 GiB, 2026-10-09; 16 since 2026-10-22, the new 16-core CPU)
  # pc-farm-build (first after pc-check): MJS builds committed PC programs and this tree gets them (a remote
  # build failure has already failed its step). farm_built: 1 after its MJS PASS: the disc checks run their script --no-build on
  # the fetched programs (their make wrapper would run the PC configure step and a Ninja build here) and the other steps
  # `make -o pc -o pc-san`; 2 after a LOCAL PASS (backend inside an MJS job): every later step `make -o pc -o pc-san`
  farm_built=0
  for ((si = 0; si < ${#PC_STEPS[@]}; si++)); do
    s=${PC_STEPS[si]}
    # FARMTEST_SLOT_FD (tools/servbot_farmtest.sh): the fd holding this run's local build slot. It is closed (the flock released)
    # once every remaining step is remote. Outside MJS, PC test clients (including *-mjs) submit and wait;
    # inside MJS, pc-test and pc-san-test do local work and retain the slot. Earlier steps have exited,
    # so no child keeps the lock; the next run can use the slot for its setup/build/check.
    # MJS outage never authorizes a heavy build in this process; --local-in-window below is a compatibility argument only.
    if [[ ${FARMTEST_SLOT_FD:-} =~ ^[0-9]+$ ]]; then
      rest=" ${PC_STEPS[*]:si} "
      for f in pc-farm-build pc-test-farm pc-san-test-farm win-check; do rest=${rest// $f / }; done
      if [[ -z ${MJS_NODE:-}${MJS_JOB_ID:-} ]]; then
        for f in pc-test pc-san-test pc-test-mjs pc-test-quick-mjs pc-san-test-mjs; do rest=${rest// $f / }; done
      fi
      if [[ -z ${rest// /} ]]; then
        eval "exec ${FARMTEST_SLOT_FD}>&-"
        unset FARMTEST_SLOT_FD
        echo "ci_local: farmtest slot released (only farm steps follow)"
      fi
    fi
    if [[ $s == pc-farm-build ]]; then
      run_step "$s" "$s" .venv/bin/python tools/pc/pc_farm_build.py --local-in-window
      if grep -q '^pc-farm-build: PASS ' "$LAST_LOG"; then farm_built=1; else farm_built=2; fi
    elif [[ $s == win-check ]]; then
      # Explicit cross-build backend: invoke CI in an MJS job with MinGW; it never changes farm_built.
      run_step "$s" "$s" .venv/bin/python tools/pc/pc_farm_build.py --win-check --local-in-window
    elif [[ -z ${MJS_NODE:-}${MJS_JOB_ID:-} && ( $s == pc-test || $s == pc-san-test ) ]]; then
      # The unsuffixed Make targets also build/run local programs. Submit the whole suite,
      # not just its function-test portion, before treating this step as an MJS wait.
      run_step "$s" "$s" make "${s}-mjs"
    elif ((farm_built == 1)) && [[ $s == pc-cd || $s == pc-xa || $s == pc-data || $s == pc-gtelib ]]; then
      run_step "$s" "$s" .venv/bin/python "tools/pc/${s#pc-}_check.py" --no-build
    elif ((farm_built)); then
      run_step "$s" "$s" make -o pc -o pc-san "$s"
    else
      run_step "$s" "$s" make "$s"
    fi
    PASSED="$PASSED, $s"
  done
fi
# the exit status of git status must count: empty output from a failed git is not a clean tree
# --untracked-files=all: a status.showUntrackedFiles=no config must not hide anything
CLEAN_TREE_SH='
  out="$(git status --porcelain --untracked-files=all)" || {
    rc=$?
    echo "git status failed (exit $rc)"
    exit "$rc"
  }
  if [[ -n "$out" ]]; then
    echo "the build modified tracked files or left untracked ones:"
    echo "$out"
    exit 1
  fi
  echo "git status --porcelain is empty"'
run_step clean-tree "clean tree" bash -c "$CLEAN_TREE_SH"

echo "ci_local: worktree size: $(du -sm -- "$DIR" | cut -f1) MB"
PASSED="$PASSED, clean tree"
if [[ $KEEP -eq 1 ]]; then
  echo "ci_local: $SHORT: PASS ($PASSED) in $((SECONDS - START))s, worktree kept: $DIR"
elif remove_worktree; then
  echo "ci_local: $SHORT: PASS ($PASSED) in $((SECONDS - START))s, worktree removed"
else
  echo "ci_local: $SHORT: FAIL (cleanup: $FAILED_OP), all steps passed, $(describe_worktree)"
  exit 1
fi
