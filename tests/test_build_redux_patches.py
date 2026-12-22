"""Regression tests for tools/build_redux.sh's PCSX-Redux source-checkout identity check and patch
application, against a tiny throwaway git repo standing in for the real `bin/pcsx-redux` clone --
no network, no real build. Covers .team/redux-sstate-r1-review.md's two findings, a follow-up from
.team/redux-sstate-r3-review.md, and the r6 simplification (.team/redux-sstate-r6-task.md):

1. `pcsx_redux_source_valid` must catch a removed patch, a removed hunk, or any other tracked-file
   drift, not just "does each patch that still exists reverse-apply" -- a shorter/empty patch list
   used to make that loop trivially pass. Fixed by comparing the clone's actual tracked tree against
   the tree PCSX_REDUX_COMMIT plus the current ordered patch set is expected to produce
   (`redux_expected_tree`/`redux_actual_tree`/`redux_patches_applied`).
2. `ensure_pcsx_redux_source` must clear the previous patch's tracked modifications *before*
   `checkout --detach` to a new pin, not after -- otherwise a pin that touches the same file an
   installed patch touches makes checkout refuse (a real `git` behavior: checkout blocks on a path
   with uncommitted changes whenever the target commit's blob for that path differs from HEAD's,
   even if the changed lines don't literally overlap) and `set -e` exits before the cleanup ever
   runs.
3. (r3) `redux_expected_tree`/`redux_actual_tree` are always invoked from an `if`/`||` conditional
   context (via `pcsx_redux_source_valid`), where bash disables errexit for the whole call tree --
   including nested command substitutions that re-run `set -e` inside themselves. A failing
   `git apply --cached` there must not silently fall back to the base tree as if it were expected;
   every git step now checks its own exit status explicitly (`|| exit 1` inside the subshell).
4. (r3) The "hunk removed" regression must exercise the patch *definition* losing a hunk while the
   checkout stays fully patched, not a hand-reverted working tree against an unchanged patch (the
   inverse scenario, which the old validator already caught on its own).
5. (r6) r3/r5 tried to support patches that create/rename files (`redux_added_paths` feeding
   `redux_actual_tree`); r5-review found two more edge-case bugs in that support (rename-detection
   defaults, tracking patch-created files across a changed/removed patch). Orchestrator decision:
   don't support them -- local patches are modify-only. A patch that creates, deletes, renames,
   copies or changes the mode of a file must be rejected outright with a clear message before
   anything is touched (`assert_redux_patches_modify_only`), and `redux_actual_tree` goes back to
   plain HEAD + `add -u`: with every patch guaranteed modify-only, there's no create/delete/rename/
   copy a patch could introduce that `add -u` could miss.
6. (r8) r6's gate grepped each patch's own text for git's extended-diff headers (`new file mode`,
   `rename from`, ...) -- r7-review found this misses an ordinary unified diff that creates or
   deletes a file via `--- /dev/null`/`+++ /dev/null`, which has no such header line at all. The gate
   now classifies with `git apply --summary` (git's own read-only parser, never touches any working
   tree/index), which reports `create <path>`/`delete <path>`/etc. correctly regardless of format,
   and treats a parse failure as a rejection too (never trust an unparseable patch to be
   modify-only). Still gated at the top of both `ensure_pcsx_redux_source` and
   `apply_redux_patches`, before any clone mutation.

The functions under test are bash, defined in tools/build_redux.sh. Each test sources that file
(unmodified, the real shipped script) into a disposable `bash -c` subprocess and overrides
BIN/PCSX_REDUX_COMMIT/REDUX_PATCHES to point at its own tiny repo instead of the real one. This is
safe only because of the trailing `if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then main "$@"; fi` guard
added alongside this test -- without it, sourcing the script would immediately run main() (network
fetch/clone, host package checks, a real build) as a side effect of import.
"""
import subprocess
from pathlib import Path

import pytest

REPO_ROOT = Path(__file__).resolve().parents[1]
BUILD_REDUX = REPO_ROOT / "tools" / "build_redux.sh"

NUM_LINES = 12


def make_lines(overrides=None):
    """A 12-line file "l1".."l12", with 1-indexed line overrides applied. Long enough that a change
    at line 2 and a change at line 10 land in separate unified-diff hunks (default 3 lines of
    context on each side, well short of the 8-line gap between them)."""
    lines = [f"l{i}" for i in range(1, NUM_LINES + 1)]
    for i, text in (overrides or {}).items():
        lines[i - 1] = text
    return "\n".join(lines) + "\n"


FILE_CONTENT = make_lines()
CONTENT_PATCHED = make_lines({2: "l2-patched", 10: "l10-patched"})
CONTENT_PATCHED_V2 = make_lines({2: "l2-patched-v2", 10: "l10-patched"})
CONTENT_HUNK2_REVERTED = make_lines({2: "l2-patched"})  # line 10 back to its original text
CONTENT_PIN2 = make_lines({6: "l6-upstream"})  # upstream's own change, well away from lines 2/10


def run_git(cwd, *args):
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True, text=True)


def git_out(cwd, *args):
    return run_git(cwd, *args).stdout.strip()


def init_repo(path):
    path.mkdir(parents=True, exist_ok=True)
    run_git(path, "init", "-q")
    run_git(path, "config", "user.email", "t@t.com")
    run_git(path, "config", "user.name", "t")


def make_patch(tmp_path, name, content_after, content_before=FILE_CONTENT):
    """A real unified diff (via `git diff`, not hand-written text) turning content_before into
    content_after for f.txt, built in its own scratch repo so the diff is authentic."""
    scratch = tmp_path / f"scratch-{name}"
    init_repo(scratch)
    (scratch / "f.txt").write_text(content_before)
    run_git(scratch, "add", "f.txt")
    run_git(scratch, "commit", "-q", "-m", "base")
    (scratch / "f.txt").write_text(content_after)
    diff = run_git(scratch, "diff", "--", "f.txt").stdout
    patch_path = tmp_path / f"{name}.patch"
    patch_path.write_text(diff)
    return patch_path


def make_add_file_patch(tmp_path, name, filename, content):
    """A real unified diff (via `git diff --cached`, not hand-written text) that creates `filename`
    as a brand-new file (previously absent), built in its own scratch repo so the diff is authentic
    -- exercises assert_redux_patches_modify_only's "new file mode" rejection."""
    scratch = tmp_path / f"scratch-{name}"
    init_repo(scratch)
    (scratch / "f.txt").write_text(FILE_CONTENT)
    run_git(scratch, "add", "f.txt")
    run_git(scratch, "commit", "-q", "-m", "base")
    (scratch / filename).write_text(content)
    run_git(scratch, "add", filename)
    diff = run_git(scratch, "diff", "--cached", "--", filename).stdout
    patch_path = tmp_path / f"{name}.patch"
    patch_path.write_text(diff)
    return patch_path


def make_delete_file_patch(tmp_path, name, filename, content):
    """A real unified diff that deletes `filename` (previously present, now removed) -- exercises
    assert_redux_patches_modify_only's "deleted file mode" rejection."""
    scratch = tmp_path / f"scratch-{name}"
    init_repo(scratch)
    (scratch / "f.txt").write_text(FILE_CONTENT)
    (scratch / filename).write_text(content)
    run_git(scratch, "add", "f.txt", filename)
    run_git(scratch, "commit", "-q", "-m", "base")
    run_git(scratch, "rm", "-q", filename)
    diff = run_git(scratch, "diff", "--cached", "--", filename).stdout
    patch_path = tmp_path / f"{name}.patch"
    patch_path.write_text(diff)
    return patch_path


def make_rename_file_patch(tmp_path, name, old_name, new_name, content):
    """A real unified diff that renames old_name -> new_name (git's default rename detection picks
    it up as a rename, not a delete+add) -- exercises assert_redux_patches_modify_only's
    "rename from"/"rename to" rejection."""
    scratch = tmp_path / f"scratch-{name}"
    init_repo(scratch)
    (scratch / "f.txt").write_text(FILE_CONTENT)
    (scratch / old_name).write_text(content)
    run_git(scratch, "add", "f.txt", old_name)
    run_git(scratch, "commit", "-q", "-m", "base")
    run_git(scratch, "mv", old_name, new_name)
    diff = run_git(scratch, "diff", "--cached", "-M", "--", old_name, new_name).stdout
    patch_path = tmp_path / f"{name}.patch"
    patch_path.write_text(diff)
    return patch_path


def make_plain_unified_create_patch(tmp_path, name, filename, content_line):
    """A plain unified diff -- no `diff --git` line, no `new file mode` header, nothing git-extended
    at all -- that creates `filename` via a `/dev/null` source. Exactly the shape from
    .team/redux-sstate-r7-review.md's probe: the old header-grep gate couldn't see this at all, since
    there's no `new file mode` line to grep for; `git apply --summary` still classifies it correctly
    as `create <path>`."""
    patch_path = tmp_path / f"{name}.patch"
    patch_path.write_text(
        "--- /dev/null\n"
        f"+++ b/{filename}\n"
        "@@ -0,0 +1 @@\n"
        f"+{content_line}\n"
    )
    return patch_path


def make_plain_unified_delete_patch(tmp_path, name, filename, content):
    """The symmetric plain unified diff deleting `filename` via a `/dev/null` destination. Takes the
    file's full content (not just one line) and builds a hunk removing every line, so it matches an
    existing tracked file's actual content exactly -- an old, buggy gate would genuinely delete it
    (`git apply --check` needs the preimage to match), not just fail on an unrelated content
    mismatch."""
    lines = content.splitlines()
    body = "\n".join(f"-{line}" for line in lines)
    patch_path = tmp_path / f"{name}.patch"
    patch_path.write_text(
        f"--- a/{filename}\n"
        "+++ /dev/null\n"
        f"@@ -1,{len(lines)} +0,0 @@\n"
        f"{body}\n"
    )
    return patch_path


def make_upstream_and_clone(tmp_path):
    """upstream: two commits, pin1 (FILE_CONTENT) and pin2 (CONTENT_PIN2). clone: a real `git
    clone` of upstream at tmp_path/bin/pcsx-redux (so it has a real 'origin' remote, entirely
    local -- `git fetch origin` inside ensure_pcsx_redux_source needs no network), checked out
    --detach at pin1. Returns (clone_dir, pin1, pin2)."""
    upstream = tmp_path / "upstream"
    init_repo(upstream)
    (upstream / "f.txt").write_text(FILE_CONTENT)
    run_git(upstream, "add", "f.txt")
    run_git(upstream, "commit", "-q", "-m", "pin1")
    pin1 = git_out(upstream, "rev-parse", "HEAD")
    (upstream / "f.txt").write_text(CONTENT_PIN2)
    run_git(upstream, "commit", "-q", "-am", "pin2")
    pin2 = git_out(upstream, "rev-parse", "HEAD")

    clone_dir = tmp_path / "bin" / "pcsx-redux"
    run_git(tmp_path, "clone", "-q", str(upstream), str(clone_dir))
    run_git(clone_dir, "checkout", "-q", "--detach", pin1)
    return clone_dir, pin1, pin2


def run_bash(clone_dir, pcsx_redux_commit, patches, snippet):
    """Sources the real tools/build_redux.sh (main() gated off) into a fresh bash -c subprocess,
    points BIN/PCSX_REDUX_COMMIT/REDUX_PATCHES at the test's own repo, then runs `snippet`. The
    sourced script's own `set -euo pipefail` applies to the whole subprocess from the `source` line
    on, so `snippet` must guard any call expected to fail/return false in an `if`/`||` (bash exempts
    those from -e) rather than let it abort the script."""
    patches_bash = " ".join(f'"{p}"' for p in patches)
    script = f'''
source "{BUILD_REDUX}"
BIN="{clone_dir.parent}"
PCSX_REDUX_COMMIT="{pcsx_redux_commit}"
REDUX_PATCHES=({patches_bash})
{snippet}
'''
    return subprocess.run(["bash", "-c", script], capture_output=True, text=True)


def assert_ok(result):
    assert result.returncode == 0, (
        f"expected success, got exit {result.returncode}\n"
        f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
    )


def assert_rejected(result, expected_stderr_substr):
    assert result.returncode != 0, (
        f"expected the script to reject and exit nonzero, got exit 0\n"
        f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
    )
    assert expected_stderr_substr in result.stderr, (
        f"expected stderr to mention {expected_stderr_substr!r}\nstderr:\n{result.stderr}"
    )


def test_sourcing_the_script_does_not_run_main():
    # No BIN/PCSX_REDUX_COMMIT override, no functions called -- if the main() guard were missing,
    # this would try to mkdir a real bin/, check host packages, fetch/clone from GitHub, etc.
    result = subprocess.run(
        ["bash", "-c", f'source "{BUILD_REDUX}"; echo SOURCED_OK'],
        capture_output=True, text=True, timeout=120,
    )
    assert_ok(result)
    assert "SOURCED_OK" in result.stdout
    assert "redux build complete" not in result.stdout


@pytest.mark.parametrize("value,expected", [("1", "1"), ("4", "4"), ("12", "12"), ("13", "12"), ("99", "12"), ("0", "1"), ("", "1"), ("abc", "1"),
                                            ("-3", "1"), ("1 2", "1"), ("007", "7"), ("0000000000000000000000012", "12"),
                                            ("99999999999999999999", "12")])
def test_jobs_are_clamped_to_1_through_12(value, expected):
    """JOBS reaches every cmake/make -j: any value is clamped to 1..12 (above -> 12; 0, empty, negative, non-number -> 1)."""
    result = subprocess.run(["bash", "-c", f'source "{BUILD_REDUX}"; clamp_jobs "$1"', "_", value], capture_output=True, text=True, timeout=120)
    assert_ok(result)
    assert result.stdout.strip() == expected


@pytest.mark.parametrize("env,expected", [({}, "12"), ({"JOBS": "3"}, "3"), ({"JOBS": "99"}, "12"), ({"JOBS": "0"}, "1"), ({"JOBS": ""}, "1")])
def test_the_jobs_variable_the_build_steps_use_is_clamped(env, expected):
    """The real script, sourced with JOBS set as a user would: the value every `-j"$JOBS"` site uses is clamped (no build runs)."""
    import os
    e = {k: v for k, v in os.environ.items() if k != "JOBS"} | env
    result = subprocess.run(["bash", "-c", f'source "{BUILD_REDUX}"; echo "$JOBS"'], capture_output=True, text=True, timeout=120, env=e)
    assert_ok(result)
    assert result.stdout.strip() == expected


def test_apply_redux_patches_then_valid_is_the_baseline(tmp_path):
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    patch_a = make_patch(tmp_path, "a", CONTENT_PATCHED)

    result = run_bash(clone_dir, pin1, [patch_a], '''
        apply_redux_patches "$BIN/pcsx-redux"
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result)
    assert "VALID=true" in result.stdout
    assert (clone_dir / "f.txt").read_text() == CONTENT_PATCHED


def test_removed_patch_is_detected_invalid(tmp_path):
    """Review finding 1: a patched tree must NOT validate against an empty (or shorter) patch set
    just because every patch that's still listed happens to reverse-apply."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    patch_a = make_patch(tmp_path, "a", CONTENT_PATCHED)
    run_git(clone_dir, "apply", str(patch_a))  # apply directly; only validity is under test here

    result = run_bash(clone_dir, pin1, [], '''
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result)
    assert "VALID=false" in result.stdout, (
        "a fully-patched tree validated against an EMPTY patch set -- the removed-patch bug is back"
    )


def test_removed_hunk_is_detected_invalid(tmp_path):
    """Review finding 3 (r3): the requested scenario is the patch *definition* losing a hunk, not
    the working tree being hand-reverted while the original two-hunk patch stays listed (the old
    per-patch reverse-apply validator already rejected that inverse case on its own). Keep the
    checkout fully patched (both hunks present in the working tree, from the original two-hunk
    patch), then shrink the patch file itself to only its first hunk -- an old, fully patched
    checkout must be rejected against that shorter patch set. Repair (ensure_pcsx_redux_source)
    should then remove the now-stale second hunk by resetting and reapplying the shrunk set."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    patch_full = make_patch(tmp_path, "full", CONTENT_PATCHED)  # both hunks: lines 2 and 10
    run_git(clone_dir, "apply", str(patch_full))  # checkout fully patched, both hunks in the tree

    patch_short = make_patch(tmp_path, "short", CONTENT_HUNK2_REVERTED)  # only the line-2 hunk

    result = run_bash(clone_dir, pin1, [patch_short], '''
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result)
    assert "VALID=false" in result.stdout, (
        "a fully-patched (both hunks) checkout validated against a patch set missing the second hunk"
    )

    # Repair should reset the stale second-hunk change and reapply just the shrunk (first-hunk-only)
    # patch set, leaving line 10 back at its original, unpatched text.
    result = run_bash(clone_dir, pin1, [patch_short], '''
        ensure_pcsx_redux_source
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result)
    assert "VALID=true" in result.stdout
    assert (clone_dir / "f.txt").read_text() == CONTENT_HUNK2_REVERTED, (
        "repair did not remove the stale second hunk"
    )


def test_changed_patch_content_is_detected_invalid(tmp_path):
    """A tree patched with the OLD content of a patch file must not validate once the patch file on
    disk changes to different replacement text, even though both patches touch the same lines."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    patch_a = make_patch(tmp_path, "a", CONTENT_PATCHED)
    patch_b = make_patch(tmp_path, "b", CONTENT_PATCHED_V2)
    run_git(clone_dir, "apply", str(patch_a))  # tree has patch A's content

    result = run_bash(clone_dir, pin1, [patch_b], '''  # but patch B is what's now expected
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result)
    assert "VALID=false" in result.stdout, "old patch A's content validated against patch B"


def test_apply_failure_in_conditional_context_is_detected_invalid(tmp_path):
    """Review finding 1 (r3): redux_expected_tree/redux_actual_tree are always invoked through a
    conditional (pcsx_redux_source_valid is called as `if pcsx_redux_source_valid; then ...`), and
    bash disables errexit for the entire call tree executed in that context, including nested
    command substitutions that re-run `set -e` inside themselves -- an explicit `set -e` there does
    NOT restore it. A patch that fails to apply to a pristine checkout must still be reported
    invalid rather than silently falling back to the unpatched base (pin) tree, which happens to
    equal the pristine checkout's actual tree and would otherwise validate."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    # Built against CONTENT_PATCHED as its base, so its hunk context doesn't match the pristine
    # checkout (still plain FILE_CONTENT) -- `git apply --cached` fails against pin1.
    bad_patch = make_patch(tmp_path, "bad", CONTENT_PATCHED_V2, content_before=CONTENT_PATCHED)

    result = run_bash(clone_dir, pin1, [bad_patch], '''
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result)
    assert "VALID=false" in result.stdout, (
        "a patch that fails to apply was silently ignored -- validation fell back to the base "
        "(unpatched) tree and matched it against the pristine checkout"
    )


def test_create_file_patch_is_rejected(tmp_path):
    """r6 (orchestrator decision after r5-review): local patches are modify-only -- no create/
    delete/rename/copy/mode-change. A patch that creates a file must be rejected with a clear
    message before anything is touched, and the clone must be left completely unmodified."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    add_patch = make_add_file_patch(tmp_path, "add", "new_file.txt", "hello from the patch\n")
    head_before = git_out(clone_dir, "rev-parse", "HEAD")
    status_before = git_out(clone_dir, "status", "--porcelain=v1")

    result = run_bash(clone_dir, pin1, [add_patch], "ensure_pcsx_redux_source")
    assert_rejected(result, "modify-only")

    assert git_out(clone_dir, "rev-parse", "HEAD") == head_before, "rejection touched the clone's HEAD"
    assert git_out(clone_dir, "status", "--porcelain=v1") == status_before, (
        "rejection touched the clone's working tree/index"
    )


def test_delete_file_patch_is_rejected(tmp_path):
    """Same as above, for a patch that deletes an existing file."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    del_patch = make_delete_file_patch(tmp_path, "del", "gone.txt", "bye\n")
    head_before = git_out(clone_dir, "rev-parse", "HEAD")
    status_before = git_out(clone_dir, "status", "--porcelain=v1")

    result = run_bash(clone_dir, pin1, [del_patch], "ensure_pcsx_redux_source")
    assert_rejected(result, "modify-only")

    assert git_out(clone_dir, "rev-parse", "HEAD") == head_before, "rejection touched the clone's HEAD"
    assert git_out(clone_dir, "status", "--porcelain=v1") == status_before, (
        "rejection touched the clone's working tree/index"
    )


def test_rename_file_patch_is_rejected(tmp_path):
    """Same as above, for a patch that renames an existing file."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    ren_patch = make_rename_file_patch(tmp_path, "ren", "old_name.txt", "new_name.txt", "content\n")
    head_before = git_out(clone_dir, "rev-parse", "HEAD")
    status_before = git_out(clone_dir, "status", "--porcelain=v1")

    result = run_bash(clone_dir, pin1, [ren_patch], "ensure_pcsx_redux_source")
    assert_rejected(result, "modify-only")

    assert git_out(clone_dir, "rev-parse", "HEAD") == head_before, "rejection touched the clone's HEAD"
    assert git_out(clone_dir, "status", "--porcelain=v1") == status_before, (
        "rejection touched the clone's working tree/index"
    )


def test_apply_redux_patches_also_rejects_a_non_modify_only_patch(tmp_path):
    """The guard is checked at the top of apply_redux_patches too (not only
    ensure_pcsx_redux_source), so calling it directly is also protected -- and the clone's working
    tree must be untouched by the rejection itself (nothing from the loop runs first)."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    add_patch = make_add_file_patch(tmp_path, "add", "new_file.txt", "hello from the patch\n")

    result = run_bash(clone_dir, pin1, [add_patch], 'apply_redux_patches "$BIN/pcsx-redux"')
    assert_rejected(result, "modify-only")
    assert not (clone_dir / "new_file.txt").exists()


def test_plain_unified_create_patch_is_rejected(tmp_path):
    """r7-review: the header-grep gate only caught git's extended-diff headers (`new file mode`,
    ...) and missed an ordinary unified diff that creates a file via `--- /dev/null` -- no such
    header exists in that format. The gate now classifies with `git apply --summary` (git's own
    parser), which reports this as `create <path>` regardless of format. Same coverage as the
    git-format create test: rejected via ensure_pcsx_redux_source, clone left completely unchanged."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    create_patch = make_plain_unified_create_patch(tmp_path, "plain_create", "probe.txt", "probe")
    head_before = git_out(clone_dir, "rev-parse", "HEAD")
    status_before = git_out(clone_dir, "status", "--porcelain=v1")

    result = run_bash(clone_dir, pin1, [create_patch], "ensure_pcsx_redux_source")
    assert_rejected(result, "modify-only")

    assert git_out(clone_dir, "rev-parse", "HEAD") == head_before, "rejection touched the clone's HEAD"
    assert git_out(clone_dir, "status", "--porcelain=v1") == status_before, (
        "rejection touched the clone's working tree/index"
    )
    assert not (clone_dir / "probe.txt").exists()


def test_plain_unified_delete_patch_is_rejected(tmp_path):
    """Same as above, for a plain unified diff that deletes an existing file via `+++ /dev/null`.
    Targets the real tracked `f.txt`, removing its exact content (FILE_CONTENT), so an unpatched
    gate would find `git apply --check` genuinely succeeds and the file actually gets deleted (not
    just fail on an unrelated content mismatch) -- what actually demonstrates the gap the rejection
    must close."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    delete_patch = make_plain_unified_delete_patch(tmp_path, "plain_delete", "f.txt", FILE_CONTENT)
    head_before = git_out(clone_dir, "rev-parse", "HEAD")
    status_before = git_out(clone_dir, "status", "--porcelain=v1")

    result = run_bash(clone_dir, pin1, [delete_patch], "ensure_pcsx_redux_source")
    assert_rejected(result, "modify-only")

    assert git_out(clone_dir, "rev-parse", "HEAD") == head_before, "rejection touched the clone's HEAD"
    assert git_out(clone_dir, "status", "--porcelain=v1") == status_before, (
        "rejection touched the clone's working tree/index"
    )
    assert (clone_dir / "f.txt").read_text() == FILE_CONTENT


def test_apply_redux_patches_also_rejects_plain_unified_create_and_delete(tmp_path):
    """Both entry points must reject the plain-unified formats, not only ensure_pcsx_redux_source:
    calling apply_redux_patches directly must also reject before its loop applies anything."""
    clone_dir, pin1, _pin2 = make_upstream_and_clone(tmp_path)
    create_patch = make_plain_unified_create_patch(tmp_path, "plain_create2", "probe2.txt", "probe")

    result = run_bash(clone_dir, pin1, [create_patch], 'apply_redux_patches "$BIN/pcsx-redux"')
    assert_rejected(result, "modify-only")
    assert not (clone_dir / "probe2.txt").exists()

    delete_patch = make_plain_unified_delete_patch(tmp_path, "plain_delete2", "f.txt", FILE_CONTENT)

    result = run_bash(clone_dir, pin1, [delete_patch], 'apply_redux_patches "$BIN/pcsx-redux"')
    assert_rejected(result, "modify-only")
    assert (clone_dir / "f.txt").read_text() == FILE_CONTENT


def test_pin_transition_overlapping_a_patch_and_untracked_file_survives(tmp_path):
    """Review finding 2: switching to a new pin that changes the same FILE an installed patch
    touches (even at different lines -- git's checkout still refuses whenever the tracked file's
    blob differs between HEAD and the target and the file has uncommitted changes) must not die;
    the previous patch's modifications must be cleared before checkout, then the patch set
    reapplied onto the new pin. Untracked files in the clone (build output, the user's
    Scph7001.bin/save states) must never be touched by any of this."""
    clone_dir, pin1, pin2 = make_upstream_and_clone(tmp_path)
    patch_a = make_patch(tmp_path, "a", CONTENT_PATCHED)
    run_git(clone_dir, "apply", str(patch_a))  # clone at pin1, patch A applied (dirty tracked file)

    marker = clone_dir / "Scph7001.bin"  # stand-in for the user's real untracked BIOS/save state
    marker.write_bytes(b"not touched, ever")

    result = run_bash(clone_dir, pin2, [patch_a], '''
        ensure_pcsx_redux_source
        echo "HEAD=$(git -C "$BIN/pcsx-redux" rev-parse HEAD)"
        if pcsx_redux_source_valid; then echo VALID=true; else echo VALID=false; fi
    ''')
    assert_ok(result), "ensure_pcsx_redux_source must not die on a pin transition overlapping a patch"
    assert f"HEAD={pin2}" in result.stdout
    assert "VALID=true" in result.stdout

    # pin2's own change (line 6) plus patch A's changes (lines 2, 10) should both be present.
    expected = make_lines({2: "l2-patched", 6: "l6-upstream", 10: "l10-patched"})
    assert (clone_dir / "f.txt").read_text() == expected

    assert marker.exists(), "untracked Scph7001.bin was removed/touched by the pin transition"
    assert marker.read_bytes() == b"not touched, ever"


if __name__ == "__main__":
    raise SystemExit(pytest.main([__file__, "-v"]))


@pytest.mark.parametrize("env", [{"JOBS_MAX": "99", "JOBS": "99"}, {"JOBS_MAX": "0", "JOBS": "0"}, {"JOBS_MAX": "", "JOBS": "50"},
                                 {"JOBS_MAX": "99"}, {"JOBS": "a[$(touch /nonexistent/x)]"}, {"JOBS": "12\n99"}, {"JOBS": "-1"}])
def test_the_jobs_cap_and_clamp_cannot_be_replaced_from_the_environment(env):
    """An environment JOBS_MAX, or an exported clamp_jobs function, cannot raise the cap: the script assigns the cap itself and
    defines clamp_jobs itself after the environment is read; and a non-number never reaches shell arithmetic."""
    import os
    e = {k: v for k, v in os.environ.items() if k not in ("JOBS", "JOBS_MAX")} | env
    result = subprocess.run(["bash", "-c", f'clamp_jobs() {{ echo 99; }}; export -f clamp_jobs; bash -c \'source "{BUILD_REDUX}"; echo "$JOBS"\''],
                            capture_output=True, text=True, timeout=120, env=e)
    assert_ok(result)
    assert 1 <= int(result.stdout.strip()) <= 12
