"""tools/pc/win/run_remote.py's --farm path (m7-winspike1fix1): the farm build (pc_farm_build.py --win-check) and its fetch, then the copy
and the runs on the PC. Every outside command is a stub: no farm, no ssh, no network."""
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc" / "win"))
import run_remote  # noqa: E402

PROGRAMS = [*run_remote.TESTS, "pc_game"]     # every test program the farm build brings back, and the game


class Fake:
    """Stands in for subprocess.run: the farm build writes build/win/*.exe and prints FARM_LINE; ssh answers each test with PASS."""

    def __init__(self, build, farm_line="pc-farm-build: PASS (win-check: 0123456789ab: job j1 on node, -c 16, 7 programs)", farm_rc=0):
        self.build, self.farm_line, self.farm_rc, self.calls = build, farm_line, farm_rc, []

    def __call__(self, argv, **kw):
        self.calls.append(list(argv))
        if any(str(a).endswith("pc_farm_build.py") for a in argv):
            assert kw.get("stdin") is subprocess.DEVNULL
            if self.farm_rc == 0:
                for name in PROGRAMS:
                    (self.build / f"{name}.exe").write_bytes(b"MZ")
            return subprocess.CompletedProcess(argv, self.farm_rc, stdout=f"{self.farm_line}\n", stderr="")
        if argv[0] == "ssh":
            name = next((p for p in PROGRAMS if f"bin\\{p}.exe" in argv[-1]), None)
            tag = "pc-winpaths" if name == "pc_winpathstest" else (name or "").replace("_", "-")     # its own result prefix
            out = f"{tag}: PASS (1 checks)\n" if name else ""
            return subprocess.CompletedProcess(argv, 0, stdout=out, stderr="")
        if argv[0] == "scp":
            return subprocess.CompletedProcess(argv, 0, stdout="", stderr="")
        raise AssertionError(f"unexpected command {argv}")


@pytest.fixture
def tree(tmp_path, monkeypatch):
    build = tmp_path / "build" / "win"
    monkeypatch.setattr(run_remote, "ROOT", tmp_path)
    monkeypatch.setattr(run_remote, "BUILD", build)
    monkeypatch.setattr(run_remote, "LOCAL_CONFIG", tmp_path / "config" / "local" / "win.local.yaml")
    monkeypatch.setenv("MML_WIN_HOST", "tester@winpc.invalid")
    return build


def test_repo_root_follows_the_folder():
    assert run_remote.repo_root("C:\\MML1\\mml-x") == "/MML1/mml-x"
    assert run_remote.repo_root("C:\\MML1\\mml") == "/MML1/mml"


def test_farm_builds_fetches_copies_and_runs(tree, monkeypatch, capsys):
    tree.mkdir(parents=True)
    (tree / "pc_stale.exe").write_bytes(b"old")       # a program the farm does not bring back is not copied
    fake = Fake(tree)
    monkeypatch.setattr(run_remote.subprocess, "run", fake)
    assert run_remote.main(["--farm", "--tests", "--dir", "C:\\MML1\\mml-t"]) == 0
    farm = fake.calls[0]
    assert farm[0] == sys.executable and farm[1] == str(run_remote.FARM_BUILD)
    assert farm[2:] == ["--win-check", "--repo-root", "/MML1/mml-t"]
    assert not any(c[0] == "nice" or "ninja" in c for c in fake.calls)       # no local build
    scp = [c for c in fake.calls if c[0] == "scp"]
    assert len(scp) == 1 and scp[0][-1] == "tester@winpc.invalid:C:/MML1/mml-t/bin/"
    assert sorted(Path(a).name for a in scp[0] if a.endswith(".exe")) == sorted(f"{p}.exe" for p in PROGRAMS)
    out = capsys.readouterr().out
    assert "pc-farm-build: PASS (win-check:" in out
    assert f"copied {len(PROGRAMS)} programs" in out
    assert out.count(": PASS (1 checks)") == len(run_remote.TESTS)
    assert out.rstrip().endswith("run_remote: all passed")


def test_farm_needs_no_local_build_ninja(tree, monkeypatch):
    fake = Fake(tree)                                   # build/win does not exist yet
    monkeypatch.setattr(run_remote.subprocess, "run", fake)
    assert run_remote.main(["--farm"]) == 0
    assert not (tree / "build.ninja").exists()


@pytest.mark.parametrize("line,rc", [("pc-farm-build: FAIL (win_check.sh)", 1),
                                     ("pc-farm-build: NO VERDICT: farm unreachable (nothing was built here; retry the farm)", 2),
                                     ("pc-farm-build: LOCAL (built here)", 0)])
def test_farm_without_pass_is_a_setup_error(tree, monkeypatch, capsys, line, rc):
    fake = Fake(tree, farm_line=line, farm_rc=rc)
    monkeypatch.setattr(run_remote.subprocess, "run", fake)
    with pytest.raises(SystemExit) as e:
        run_remote.main(["--farm", "--tests"])
    assert e.value.code == 2
    assert not any(c[0] in ("ssh", "scp") for c in fake.calls)      # nothing copied or run
    assert "the farm build failed" in capsys.readouterr().err


def test_farm_and_no_build_exclude_each_other(tree):
    with pytest.raises(SystemExit) as e:
        run_remote.main(["--farm", "--no-build"])
    assert e.value.code == 2
