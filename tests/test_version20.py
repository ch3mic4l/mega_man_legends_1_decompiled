"""config/pc_version.yaml and tools/pc/version20.py: what the 2.0 build is called and the list of what it holds."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/pc"))
import version20  # noqa: E402
import beside10  # noqa: E402
import dist  # noqa: E402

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
    title = tmp_path / "build/x/gen/pc_build_title.h"
    os.utime(title, (1, 1))
    os.utime(header, (1, 1))
    version20.write_header("build/x", tmp_path)
    assert header.stat().st_mtime == 1
    monkeypatch.setenv("MML_BUILD_REV", "b" * 40 + "+dirty")
    version20.write_header("build/x", tmp_path)
    assert '"2.0-test9 (bbbbbbbbbbbb+dirty)"' in header.read_text() and header.stat().st_mtime != 1
    assert title.stat().st_mtime == 1
    assert "PC_BUILD_VERSION" not in title.read_text()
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
    version, _ = version20.load()
    expected = "Mega Man Legends 2.0 test build" if "-" in version else "Mega Man Legends"
    assert p.returncode == 0 and not p.stderr and p.stdout == f"{expected} {version20.label()}\n"
    print(program, p.stdout.strip())
    assert not list(tmp_path.iterdir())
    missing = run("--play", "--headless", "--chd", "missing.chd")
    assert missing.returncode != 0 and missing.stdout.splitlines()[:1] == [p.stdout.strip()]
    extra = ", vulkan" if b"no usable Vulkan device (%u found" in program.read_bytes() else ""
    assert missing.stdout.splitlines()[1:2] == [f"renderers: original{extra}"]
    options = run("--list-options")
    assert options.returncode == 0 and "game.fast_loading" in options.stdout and "Mega Man Legends" not in options.stdout


@pytest.mark.parametrize("state", ["missing", "directory", "truncated", "empty"])
def test_unusable_config(tmp_path, state):
    path = tmp_path / version20.LIST
    path.parent.mkdir()
    if state == "directory":
        path.mkdir()
    elif state != "missing":
        path.write_text("version: [" if state == "truncated" else "")
    with pytest.raises((OSError, version20.yaml.YAMLError, version20.VersionError)):
        version20.write_header("build", tmp_path)
    assert not (tmp_path / "build" / version20.HEADER).exists()


def test_quote_numeric_version(tmp_path):
    with pytest.raises(version20.VersionError, match="Quote.*'2.0'"):
        version20.load(write(tmp_path, "version: 2.0\nfeatures: [{text: A.}]\n"))


@pytest.mark.parametrize("version,expected", [
    ("2.0", "Mega Man Legends 2.0"),
    ("2.0-test5.2", "Mega Man Legends 2.0 test build"),
    ("2.0-beta1", "Mega Man Legends 2.0 test build"),
    ("2.0.1", "Mega Man Legends 2.0"),
])
def test_player_texts(tmp_path, monkeypatch, version, expected):
    """Use the real list with just the YAML version changed. Render both platforms without linking a game."""
    config = (ROOT / version20.LIST).read_text()
    write(tmp_path, re.sub(r"^version: .*", f"version: '{version}'", config, flags=re.M))
    monkeypatch.setattr(dist, "ROOT", tmp_path)
    monkeypatch.setenv("MML_BUILD_REV", "a" * 40)
    preview = expected.endswith("test build")
    features = version20.feature_text(version20.load(tmp_path)[1])
    assert features and not re.search("test|unfinished|so far", features, re.I)
    for platform in ("linux", "windows"):
        for suffix in ("", "-aaaaaaaaaaaa-dirty"):
            text = dist.readme_text(platform, version + suffix, "a" * 40, "2.38")
            if not suffix:
                print(platform, text)
            assert text.startswith(f"Mega Man Legends PC {version}{suffix} (")
            assert features in text
            for phrase in ("test build", "unfinished", "so far", 'options marked "not included in this build" do nothing yet.'):
                assert (phrase in text.lower()) == preview, (platform, phrase)
            if not preview:
                assert not re.search("test|unfinished|so far|not included in this build|do nothing yet", " ".join(text.split()), re.I)
            assert not re.search(r"plays as 1\.0|once, on its first|sony|microsoft|nintendo", " ".join(text.split()), re.I)
    header = version20.write_header("build", tmp_path)
    label = f"{version} (aaaaaaaaaaaa)"
    assert f'#define PC_BUILD_VERSION "{label}"' in header.read_text()
    title = tmp_path / "build/gen/pc_build_title.h"
    assert f'#define PC_BUILD_TITLE "{expected}"' in title.read_text()
    prefix = expected if preview else "Mega Man Legends"
    line = f"{prefix} {label}\n"
    assert beside10.matches_version(line, version)
    assert beside10.matches_version(line.replace(")", "+dirty)"), version)
    for bad in (line.replace("Legends ", "Legends 2.0 ", 1), line.replace(" test build", "") if preview else "",
                line[:-4], line + line, line.replace("aaaaaaaaaaaa", "unknown commit")):
        assert not beside10.matches_version(bad, version)

    # Expand the expressions actually used at all three call sites with their configured flags.
    import configure_pc
    for source, expression, want in (
        ("src/pc/game/pc_main.c", 'printf("%s %s\\n", PC_APP_PREFIX, pc_version())', line.rstrip()),
        ("src/pc/sdl/video.c", "const char *title = PC_APP_TITLE;", expected),
        ("src/pc/launcher/launcher.cpp", 'std::string(PC_APP_PREFIX " ") + pc_version()', line.rstrip()),
    ):
        assert expression in (ROOT / source).read_text()
        flags = configure_pc.title_flags(tmp_path / "build", source)
        expanded = subprocess.run(["gcc", "-E", "-P", "-x", "c", *flags, "-I", str(ROOT), "-"],
                                  input='#include "src/pc/features/version/version.h"\nPC_APP_TITLE\nPC_APP_PREFIX\n',
                                  check=True, text=True, capture_output=True).stdout.splitlines()
        assert expanded[-2:] == [f'"{expected}"', f'"{prefix}"']
        print(source, want)


@pytest.mark.parametrize("platform", ["pc", "win"])
def test_configured_title_objects(tmp_path, platform):
    """Ask Ninja for the effective commands, including the separate Windows release launcher."""
    import configure_pc
    from win import configure_win

    build = f"build/{platform}"
    graph = tmp_path / "build.ninja"
    with graph.open("w") as out:
        args = (lambda rel: [], "build/us/main.elf", out)
        if platform == "win":
            configure_win.generate(ROOT, build, "bin/mingw-w64", *args)
        else:
            configure_pc.generate(ROOT, build, *args)
    db = subprocess.run(["ninja", "-f", str(graph), "-t", "compdb"], cwd=tmp_path,
                        check=True, capture_output=True, text=True)
    # Linux builds launcher_test too, Windows builds a release launcher. Both share video.c.
    expected = {"src/pc/game/pc_main.c": 2, "src/pc/sdl/video.c": 1,
                "src/pc/launcher/launcher.cpp": 2}
    for source, count in expected.items():
        edges = [row for row in json.loads(db.stdout) if row["file"] == source]
        assert len(edges) == count, source
        for row in edges:
            flags = row["command"].split()
            assert "-DPC_CONFIGURED_TITLE" in flags, row["output"]
            assert f"-I{build}/gen" in flags, row["output"]
            print(row["output"], "configured title")
    if platform == "pc":
        demo = f"{build}/pc_launcher_demo"
        inputs = set(subprocess.run(["ninja", "-f", str(graph), "-t", "inputs", demo], cwd=tmp_path,
                                    check=True, capture_output=True, text=True).stdout.splitlines())
        assert f"{build}/obj/src/pc/game/user_config_test.o" in inputs
        assert f"{build}/obj/src/pc/game/user_paths.o" in inputs
        assert not any(p.endswith(("/user_config.o", "/version.o")) for p in inputs)
