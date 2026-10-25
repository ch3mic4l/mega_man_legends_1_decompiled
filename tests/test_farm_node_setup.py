"""tools/farm_node_setup.sh against a fake ssh (runs the remote command here with HOME in a scratch directory), a fake `podman` and a fake `systemctl`: it
asks the FARM's podman store (not the user's own) for running containers and refuses while one runs, or when the store cannot be asked; an idle node gets
`data_root` and a restart; a node that already has it is left alone."""
import json
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools/farm_node_setup.sh"

FAKE_SSH = '''#!/bin/bash
while [ "$1" = "-o" ]; do shift 2; done
shift
exec bash -c "$1"
'''
FAKE_PODMAN = '''#!{python}
import os, sys
open(os.environ["FAKE_LOG"] + "/podman.log", "a").write(" ".join(sys.argv[1:]) + "\\n")
if "ps" in sys.argv and os.environ.get("FAKE_PODMAN_FAIL"):
    print("cannot open the store", file=sys.stderr)
    sys.exit(125)
if "ps" in sys.argv:
    print(os.environ.get("FAKE_PODMAN_PS", ""))
'''
FAKE_SYSTEMCTL = '''#!/bin/bash
echo "$@" >> "$FAKE_LOG/systemctl.log"
[ "$2" = "is-active" ] && echo active
exit 0
'''


@pytest.fixture
def node(tmp_path, monkeypatch):
    home = tmp_path / "home"
    (home / ".config/farm-node").mkdir(parents=True)
    (home / ".config/farm-node/node.json").write_text(json.dumps({"id": "chris-box", "home_root": str(home / "farm-mirror"), "storage_opts": ["overlay.mount_program=/usr/bin/fuse-overlayfs"]}))
    bin_ = tmp_path / "bin"
    bin_.mkdir()
    for name, body in (("ssh", FAKE_SSH), ("podman", FAKE_PODMAN.replace("{python}", sys.executable)), ("systemctl", FAKE_SYSTEMCTL)):
        (bin_ / name).write_text(body)
        (bin_ / name).chmod(0o755)
    log = tmp_path / "log"
    log.mkdir()
    monkeypatch.setenv("PATH", f"{bin_}{os.pathsep}{os.environ['PATH']}")
    monkeypatch.setenv("HOME", str(home))
    monkeypatch.setenv("FAKE_LOG", str(log))
    monkeypatch.setenv("XDG_RUNTIME_DIR", str(tmp_path / "run"))
    monkeypatch.delenv("FAKE_PODMAN_PS", raising=False)
    monkeypatch.delenv("FAKE_PODMAN_FAIL", raising=False)
    return home, log


def run():
    return subprocess.run(["bash", str(SCRIPT), "node@box"], capture_output=True, text=True)


def cfg(home):
    return json.loads((home / ".config/farm-node/node.json").read_text())


def test_an_idle_node_gets_data_root_and_a_restart(node):
    home, log = node
    r = run()
    assert r.returncode == 0, r.stderr
    assert cfg(home)["data_root"] == str(home / "farm-data")
    assert (home / ".config/farm-node/node.json.bak").exists() and (home / "farm-data/chris/mml/functest").is_dir()
    assert "restart farm-node" in (log / "systemctl.log").read_text()
    ps = (log / "podman.log").read_text().splitlines()[0]
    assert f"--root {home}/.local/share/farm-node/storage" in ps and f"--runroot {tmp_run(log)}/farm-node" in ps     # the FARM's store, not the user's own
    assert "--storage-opt overlay.mount_program=/usr/bin/fuse-overlayfs" in ps and ps.endswith("ps -q")


def tmp_run(log):
    return str(log.parent / "run")


def test_a_running_farm_container_refuses_the_restart(node):
    home, log = node
    os.environ["FAKE_PODMAN_PS"] = "abc123\ndef456"
    r = run()
    assert r.returncode != 0 and "2 farm container(s) running" in r.stderr
    assert "data_root" not in cfg(home) and not (log / "systemctl.log").exists()          # no restart, and no is-active after a refusal either


def test_a_store_that_cannot_be_asked_refuses_too(node):
    home, log = node
    os.environ["FAKE_PODMAN_FAIL"] = "1"
    r = run()
    assert r.returncode != 0 and "cannot ask the farm store" in r.stderr
    assert "data_root" not in cfg(home) and not (log / "systemctl.log").exists()


def test_a_node_that_has_data_root_is_left_alone(node):
    home, log = node
    c = cfg(home)
    c["data_root"] = str(home / "farm-data")
    (home / ".config/farm-node/node.json").write_text(json.dumps(c))
    r = run()
    assert r.returncode == 0 and "already" in r.stdout
    assert "restart" not in (log / "systemctl.log").read_text() and not (log / "podman.log").exists()
