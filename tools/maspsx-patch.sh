#!/usr/bin/env bash
# Applies (or reverts) our local patches to the pinned maspsx submodule (tools/maspsx-patches/*.patch,
# plain unified diffs against the pinned commit; see docs/compiler.md, "maspsx extern patch").
#
# Usage: tools/maspsx-patch.sh [apply|revert|status]     (default: apply; also `make maspsx-patch`)
#   apply    idempotent: a patch that is already applied is left alone, one that applies cleanly is
#            applied, anything else (pin moved, submodule edited by hand) fails loudly, touching
#            nothing. `make setup` runs this after the submodule update.
#   revert   undoes every applied patch (newest first); `make setup` runs it before the submodule
#            update so a pin bump never trips over our own changes. A patch that is not applied is
#            skipped; a missing submodule checkout is a no-op.
#   status   prints applied/pending per patch; exits 1 if any is not applied, or if the submodule
#            differs from the pinned commit plus the patches in any other way (edited file, staged
#            change or untracked file). `ignore = dirty` hides those from the superproject's status.
#   revert-applied  rollback after a failed apply: reverse applied patches, skipping incompatible ones.
# MASPSX_PATCH_DIR can select a snapshot of the patch files for a merge or its rollback.
#
# The submodule's working tree stays modified on purpose (we never commit inside it and never move
# the pin); .gitmodules sets `ignore = dirty` so the superproject's `git status` stays clean, while a
# moved pin still shows up.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SUB="$ROOT/tools/maspsx"
PATCH_DIR="${MASPSX_PATCH_DIR:-$ROOT/tools/maspsx-patches}"
MODE="${1:-apply}"

die() {
  echo "maspsx-patch: $*" >&2
  exit 1
}

mapfile -t PATCHES < <(compgen -G "$PATCH_DIR/*.patch" | sort)

sub_ready() { [[ -e "$SUB/.git" ]]; }

# Prints what differs in the submodule from HEAD + all patches (nothing when clean): staged changes in
# the real index, then worktree/untracked differences. The patches are applied to a throwaway index,
# so the comparison is exact and touches neither tree nor real index.
tree_extras() {
  local idx out staged
  # patches only ever go to the worktree, so anything staged in the real index is an extra
  # (diff-index --cached reads the index without refreshing or writing it)
  staged="$(git -C "$SUB" diff-index --cached --name-status HEAD)"
  idx="$(mktemp -u)"
  export GIT_INDEX_FILE="$idx"
  git -C "$SUB" read-tree HEAD
  for p in "${PATCHES[@]}"; do
    git -C "$SUB" apply --cached "$p" || echo "cannot apply $(basename "$p") to HEAD"
  done
  out="$(git -C "$SUB" diff --stat; git -C "$SUB" ls-files --others --exclude-standard)"
  [[ -z "$staged" ]] || out="staged in the submodule index:"$'\n'"$staged"$'\n'"$out"
  rm -f "$idx"
  unset GIT_INDEX_FILE
  printf '%s' "$out"
}

# 0 = applied, 1 = applies cleanly (pending), 2 = neither (stale or hand-edited tree)
patch_state() {
  if git -C "$SUB" apply --check --reverse "$1" 2>/dev/null; then
    return 0
  elif git -C "$SUB" apply --check "$1" 2>/dev/null; then
    return 1
  fi
  return 2
}

case "$MODE" in
  apply)
    sub_ready || die "tools/maspsx is not checked out (run: git submodule update --init tools/maspsx)"
    # Check every patch first, so a stale one fails before any other is applied.
    for p in "${PATCHES[@]}"; do
      rc=0; patch_state "$p" || rc=$?
      [[ "$rc" -ne 2 ]] || die "$(basename "$p") neither applies nor is applied to tools/maspsx" \
        "(pin moved, or the submodule was edited: check 'git -C tools/maspsx diff')"
    done
    for p in "${PATCHES[@]}"; do
      rc=0; patch_state "$p" || rc=$?
      if [[ "$rc" -eq 0 ]]; then
        echo "maspsx-patch: $(basename "$p") already applied"
      else
        git -C "$SUB" apply "$p" || die "applying $(basename "$p") failed"
        echo "maspsx-patch: applied $(basename "$p")"
      fi
    done
    ;;
  revert|revert-applied)
    sub_ready || exit 0
    for ((i = ${#PATCHES[@]} - 1; i >= 0; i--)); do
      p="${PATCHES[$i]}"
      rc=0; patch_state "$p" || rc=$?
      case "$rc" in
        0) git -C "$SUB" apply --reverse "$p" || die "reverting $(basename "$p") failed"
           echo "maspsx-patch: reverted $(basename "$p")" ;;
        1) echo "maspsx-patch: $(basename "$p") not applied" ;;
        *) [[ "$MODE" = revert-applied ]] || die "$(basename "$p") neither applies nor is applied to tools/maspsx" \
             "(submodule edited by hand? check 'git -C tools/maspsx diff')" ;;
      esac
    done
    ;;
  status)
    sub_ready || die "tools/maspsx is not checked out"
    bad=0
    for p in "${PATCHES[@]}"; do
      rc=0; patch_state "$p" || rc=$?
      case "$rc" in
        0) echo "applied  $(basename "$p")" ;;
        1) echo "pending  $(basename "$p")"; bad=1 ;;
        *) echo "STALE    $(basename "$p")"; bad=1 ;;
      esac
    done
    if [[ "$bad" -eq 0 ]]; then
      extras="$(tree_extras)"
      if [[ -n "$extras" ]]; then
        echo "EXTRAS   tools/maspsx differs from the pin plus the patches:" >&2
        echo "$extras" >&2
        bad=1
      fi
    fi
    exit "$bad"
    ;;
  *)
    die "usage: tools/maspsx-patch.sh [apply|revert|status|revert-applied]"
    ;;
esac
