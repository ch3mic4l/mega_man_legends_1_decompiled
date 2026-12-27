"""config/pc_version.yaml and tools/pc/version20.py: what the 2.0 build is called and the list of what it holds."""
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import version20  # noqa: E402

PROGRAMS = [ROOT / "build/pc/pc_game", ROOT / "build/pc/release/pc_game"]


def write(root, text):
    (root / "config").mkdir(exist_ok=True)
    (root / version20.LIST).write_text(text)
    return root


def test_the_list_has_every_built_option_and_no_other():
    """A feature whose option works in this build must be in the readme; one still to come must not."""
    table = (ROOT / "src/pc/features/options/option_table.c").read_text()
    rows = re.findall(r'\.key = "([^"]+)"(.*?)\},\n', table, re.S)
    built = {key for key, body in rows if re.search(r"\.built = 1\b", body)}
    later = {key for key, body in rows if ".built = PC_OPTION_LATER" in body}
    assert built and later and len(built) + len(later) == len(rows)
    needs = dict(re.findall(r"^#define (NEEDS_\w+) \{(PC_OPT_\w+),", table, re.M))
    keys = dict(re.findall(r'\[(PC_OPT_\w+)\] = \{\.key = "([^"]+)"', table))
    # a row that needs another one cannot be used before that one is built
    waits = {key for key, body in rows for need in re.findall(r"\.needs = (NEEDS_\w+)", body) if keys[needs[need]] in later}
    listed = [row["option"] for row in version20.load()[1] if "option" in row]
    assert len(listed) == len(set(listed)) and set(listed) == built - waits


def test_the_list_names_no_brand():
    text = " ".join(row["text"] for row in version20.load()[1])
    assert not re.search(r"sony|playstation|microsoft|xbox|nintendo", text, re.I)


@pytest.mark.parametrize("text", [
    "version: 1.0.1\nfeatures: [{text: A.}]\n", "version: 2.0\nfeatures: [{text: A.}]\n", "version: 2.0-test1\nfeatures: []\n",
    "version: 2.0-test1\n", "version: '2.0-a b'\nfeatures: [{text: A.}]\n", "version: 2.0-test1\nfeatures: [{option: a.b}]\n",
    "version: 2.0-test1\nfeatures: [{text: A., note: b}]\n", 'version: 2.0-test1\nfeatures: [{text: "a\\nb"}]\n',
    "version: 2.0-test1\nfeatures: [{text: " + "x" * 301 + "}]\n"])
def test_a_bad_list_is_refused(tmp_path, text):
    with pytest.raises(version20.VersionError):
        version20.load(write(tmp_path, text))


@pytest.mark.parametrize("version", ["2.0", "2.0.1", "2.0-test5", "2.0-test5.1", "2.0-test5.2", "2.0-test5.3", "2.0-beta1"])
def test_a_repair_of_a_test_version_has_its_own_number(tmp_path, version):
    assert version20.load(write(tmp_path, f"version: '{version}'\nfeatures: [{{text: A.}}]\n"))[0] == version


@pytest.mark.parametrize("version", ["2.0-test5.", "2.0-test5.a", "2.0-test5.1.2", "2.0-.1", "2.0-test5/1", "1.0-test5.1"])
def test_other_forms_of_a_repair_number_are_refused(tmp_path, version):
    with pytest.raises(version20.VersionError, match="is not a 2.x version"):
        version20.load(write(tmp_path, f"version: '{version}'\nfeatures: [{{text: A.}}]\n"))


def test_feature_text_wraps_and_names_the_option():
    text = version20.feature_text([{"text": "word " * 30 + "end."}, {"text": "Fast.", "option": "game.fast_loading"}])
    assert text.splitlines()[-1] == "  - Fast. (game.fast_loading)" and max(map(len, text.splitlines())) <= 76
    assert all(line.startswith(("  - ", "    ")) for line in text.splitlines())


def test_header_follows_the_commit_and_keeps_its_time(tmp_path, monkeypatch):
    write(tmp_path, "version: 2.0-test9\nfeatures: [{text: A.}]\n")
    monkeypatch.setenv("MML_BUILD_REV", "a" * 40)
    header = version20.write_header("build/x", tmp_path)
    assert '"2.0-test9 (aaaaaaaaaaaa)"' in header.read_text()
    os.utime(header, (1, 1))
    version20.write_header("build/x", tmp_path)
    assert header.stat().st_mtime == 1
    monkeypatch.setenv("MML_BUILD_REV", "b" * 40 + "+dirty")
    version20.write_header("build/x", tmp_path)
    assert '"2.0-test9 (bbbbbbbbbbbb+dirty)"' in header.read_text() and header.stat().st_mtime != 1
    monkeypatch.setenv("MML_BUILD_REV", "none")
    assert version20.label(tmp_path) == "2.0-test9 (unknown commit)"


def test_commit_from_git_counts_tracked_changes_only(tmp_path, monkeypatch):
    monkeypatch.delenv("MML_BUILD_REV", raising=False)
    write(tmp_path, "version: 2.0-test9\nfeatures: [{text: A.}]\n")

    def git(*args):
        return subprocess.run(["git", "-C", str(tmp_path), "-c", "user.name=t", "-c", "user.email=t@example.invalid", *args],
                              capture_output=True, text=True, check=True).stdout.strip()
    git("init", "-q")
    git("add", ".")
    git("-c", "core.hooksPath=/dev/null", "commit", "-qm", "x")
    sha = git("rev-parse", "HEAD")[:12]
    (tmp_path / "new").write_text("untracked")
    assert version20.commit(tmp_path) == sha
    (tmp_path / version20.LIST).write_text("changed")
    assert version20.commit(tmp_path) == sha + "+dirty"


@pytest.mark.parametrize("program", PROGRAMS, ids=["developer", "release"])
def test_the_program_says_what_it_is(program, tmp_path):
    if not program.is_file():
        pytest.skip("build pc_game first")
    env = {**os.environ, "HOME": str(tmp_path / "home"), "XDG_CONFIG_HOME": str(tmp_path / "config"),
           "XDG_DATA_HOME": str(tmp_path / "data"), "SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": "dummy"}

    def run(*args):
        return subprocess.run([str(program), *args], capture_output=True, text=True, cwd=tmp_path, env=env, timeout=30)
    p = run("--version")
    header = (ROOT / "build/pc" / version20.HEADER).read_text()
    label = re.search(r'"(.+)"', header).group(1)
    extra = ", vulkan" if b"no usable Vulkan device (%u found" in program.read_bytes() else ""
    assert p.returncode == 0 and not p.stderr
    assert p.stdout == f"Mega Man Legends 2.0 test build {label}  renderers: original{extra}\n"
    assert not list(tmp_path.iterdir())
    assert run("--play", "--headless", "--chd", "missing.chd").stdout.splitlines()[0] == p.stdout.strip()
    assert "test build" not in run("--list-options").stdout
