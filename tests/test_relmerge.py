"""Exercise the automatic manifest resolvers in temporary Git merges."""
import subprocess
import sys
from pathlib import Path

import pytest

TOOLS = Path(__file__).resolve().parents[1] / "tools" / "orch"
MANIFEST = "config/release_milestones.yaml"
HEADER = "version: 1\nmilestones:\n"


def manifest(*items):
    return HEADER + "".join(f"- id: {entry_id}\n  frames: {frames}\n" for entry_id, frames in items)


@pytest.fixture
def open_merge(tmp_path):
    path = tmp_path / MANIFEST
    path.parent.mkdir()

    def git(*args, check=True):
        return subprocess.run(
            ["git", "-c", "commit.gpgsign=false", *args], cwd=tmp_path,
            text=True, capture_output=True, check=check,
        )

    def commit(text, message):
        path.write_text(text)
        git("add", MANIFEST)
        git("commit", "-qm", message)

    def start(base, ours, theirs):
        git("init", "-qb", "ours")
        git("config", "user.email", "fixture@example.invalid")
        git("config", "user.name", "Merge fixture")
        commit(base, "base")
        git("branch", "theirs")
        commit(ours, "ours")
        git("checkout", "-q", "theirs")
        commit(theirs, "theirs")
        git("checkout", "-q", "ours")
        result = git("merge", "--no-commit", "theirs", check=False)
        assert result.returncode == 1, (result.stdout, result.stderr)
        assert len(git("ls-files", "-u", MANIFEST).stdout.splitlines()) == 3
        return path

    return start


@pytest.fixture(params=["yamlunion.py", "relmerge.py"])
def resolve(request, tmp_path):
    argv = [sys.executable, str(TOOLS / request.param)]
    if request.param == "relmerge.py":
        argv.append(MANIFEST)

    def run():
        return subprocess.run(argv, cwd=tmp_path, text=True, capture_output=True)

    return run


TARGET = "old-route"
ANCHOR = ("last-common", 10)
OURS = ("ours-only", 20)
THEIRS = ("theirs-only", 30)


@pytest.mark.parametrize(("left", "right", "expected"), [
    (10, 10, 10),
    (10, 12, 12),
    (12, 10, 12),
    (12, 12, 12),
    (None, 10, None),
    (10, None, None),
    (None, None, None),
], ids=[
    "append-both", "theirs-edits", "ours-edits", "identical-edits",
    "ours-deletes", "theirs-deletes", "both-delete",
])
def test_merges_entries(open_merge, resolve, left, right, expected):
    def route(frames):
        return () if frames is None else ((TARGET, frames),)

    path = open_merge(
        manifest((TARGET, 10), ANCHOR),
        manifest(*route(left), ANCHOR, OURS),
        manifest(*route(right), ANCHOR, THEIRS),
    )
    result = resolve()
    assert result.returncode == 0, (result.stdout, result.stderr)
    assert path.read_text() == manifest(*route(expected), ANCHOR, OURS, THEIRS)


@pytest.mark.parametrize(("left", "right"), [
    (None, 12), (12, None), (12, 13),
], ids=["ours-deletes", "theirs-deletes", "different-edits"])
def test_refuses_conflicting_entries_without_writing(open_merge, resolve, left, right):
    def route(frames):
        return () if frames is None else ((TARGET, frames),)

    path = open_merge(
        manifest((TARGET, 10), ANCHOR),
        manifest(*route(left), ANCHOR, OURS),
        manifest(*route(right), ANCHOR, THEIRS),
    )
    before = path.read_bytes()
    result = resolve()
    assert result.returncode == 1, (result.stdout, result.stderr)
    assert f"conflicting changes to milestone {TARGET}" in result.stderr
    assert path.read_bytes() == before


def test_places_new_ids_relative_to_surviving_neighbours(open_merge, resolve):
    first = ("first-common", 10)
    middle = ("theirs-middle", 15)
    path = open_merge(
        manifest(first, ANCHOR),
        manifest(first, ANCHOR, OURS),
        manifest(first, middle, ANCHOR, THEIRS),
    )
    result = resolve()
    assert result.returncode == 0, (result.stdout, result.stderr)
    assert path.read_text() == manifest(first, middle, ANCHOR, OURS, THEIRS)


@pytest.mark.parametrize(("left", "right", "expected"), [
    ("base", "theirs", "theirs"),
    ("ours", "base", "ours"),
    ("same", "same", "same"),
    ("ours", "theirs", None),
], ids=["theirs-only", "ours-only", "identical", "divergent"])
def test_merges_entry_comments(open_merge, resolve, left, right, expected):
    def with_comment(comment, *items):
        return manifest((TARGET, 10), ANCHOR, *items).replace(
            f"- id: {TARGET}", f"# {comment}\n- id: {TARGET}", 1,
        )

    path = open_merge(
        with_comment("base"), with_comment(left, OURS), with_comment(right, THEIRS),
    )
    before = path.read_bytes()
    result = resolve()
    if expected is None:
        assert result.returncode == 1, (result.stdout, result.stderr)
        assert f"conflicting changes to milestone {TARGET}" in result.stderr
        assert path.read_bytes() == before
    else:
        assert result.returncode == 0, (result.stdout, result.stderr)
        assert path.read_text() == with_comment(expected, OURS, THEIRS)


@pytest.mark.parametrize("doc", ["docs/commands/release.md", "docs/commands.md"])
def test_commands_count_follows_the_merged_manifest(tmp_path, doc):
    """The `make release-check` row's "(N entries" count (in docs/commands/release.md since m7-docsplit1; the old index
    path stays accepted): a lane's count bump is set to the merged manifest's count; any other lane edit is refused."""
    def git(*args, check=True):
        return subprocess.run(["git", "-c", "commit.gpgsign=false", *args], cwd=tmp_path, text=True,
                              capture_output=True, check=check)
    page = tmp_path / doc
    page.parent.mkdir(parents=True)
    (tmp_path / "config").mkdir()
    row = "| `make release-check` | reads `config/release_milestones.yaml` ({} entries, ...) |\n{}"

    def commit(count, tail, message):
        page.write_text(row.format(count, tail))
        git("add", doc)
        git("commit", "-qm", message)

    git("init", "-qb", "ours")
    git("config", "user.email", "fixture@example.invalid")
    git("config", "user.name", "Merge fixture")
    commit(3, "", "base")
    git("branch", "theirs")
    commit(4, "", "ours")
    git("checkout", "-q", "theirs")
    commit(5, "", "theirs")
    git("checkout", "-q", "ours")
    assert git("merge", "--no-commit", "theirs", check=False).returncode == 1
    (tmp_path / MANIFEST).write_text(manifest(*[(entry_id, 1) for entry_id in "abcdef"]))
    result = subprocess.run([sys.executable, str(TOOLS / "relmerge.py"), doc], cwd=tmp_path, text=True, capture_output=True)
    assert result.returncode == 0, result.stdout + result.stderr
    assert page.read_text() == row.format(6, "")

    git("merge", "--abort")
    git("checkout", "-q", "theirs")
    commit(6, "another lane line\n", "theirs edits more")
    git("checkout", "-q", "ours")
    assert git("merge", "--no-commit", "theirs", check=False).returncode == 1
    result = subprocess.run([sys.executable, str(TOOLS / "relmerge.py"), doc], cwd=tmp_path, text=True, capture_output=True)
    assert result.returncode == 1 and f"lane changed {doc} beyond the count" in result.stdout
