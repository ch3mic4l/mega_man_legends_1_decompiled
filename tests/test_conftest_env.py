"""tests/conftest.py's environment isolation (m7-retrotool16, retro 2026-12-02 #2): a pytest run inside an MJS (or farm) job
inherits MJS_* and FARM_* variables; the autouse fixture strips them, so the synthetic jobs the tests start see only what a test
sets itself. The probe below runs in a child pytest started with such variables set. Nothing here needs game data."""
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PROBE = "MML_CONFTEST_ENV_PROBE"
JOB_ENV = {"MJS_CPUS": "7", "MJS_NODE": "host-a", "MJS_SOMETHING_NEW": "1", "FARM_CPUS": "3", "FARM_NODE": "node-b"}


def fake_job(*names):
    """What a synthetic job (a child process inheriting os.environ, as tests/test_permute_farm.py's fake starts pfjob.sh) sees."""
    script = "; ".join(f'printf "%s=%s\\n" {n} "${{{n}:-unset}}"' for n in names)
    return subprocess.run(["bash", "-c", script], capture_output=True, text=True, check=True).stdout.split()


@pytest.mark.skipif(not os.environ.get(PROBE), reason="probe: runs only in the child pytest of the tests below")
def test_probe_job_variables_are_stripped():
    assert not [n for n in os.environ if n.startswith(("MJS_", "FARM_"))]
    assert fake_job(*JOB_ENV) == [f"{n}=unset" for n in JOB_ENV]


@pytest.mark.skipif(not os.environ.get(PROBE), reason="probe: runs only in the child pytest of the tests below")
def test_probe_a_test_may_still_set_its_own(monkeypatch):
    monkeypatch.setenv("MJS_CPUS", "2")
    monkeypatch.setenv("FARM_CPUS", "4")
    assert fake_job("MJS_CPUS", "FARM_CPUS") == ["MJS_CPUS=2", "FARM_CPUS=4"]


def test_mjs_cpus_from_the_job_never_reaches_the_fakes():
    env = dict(os.environ, **JOB_ENV, **{PROBE: "1"})
    r = subprocess.run([sys.executable, "-m", "pytest", "-q", "-p", "no:cacheprovider", "-p", "no:xdist",
                        f"{__file__}::test_probe_job_variables_are_stripped", f"{__file__}::test_probe_a_test_may_still_set_its_own"],
                       cwd=ROOT, env=env, capture_output=True, text=True, timeout=120)
    assert r.returncode == 0 and "2 passed" in r.stdout, r.stdout[-2000:] + r.stderr[-2000:]


def test_without_the_fixture_the_fake_would_see_it():
    # control: the same fake started with the job's environment (no conftest in between) does see MJS_CPUS
    r = subprocess.run(["bash", "-c", 'printf "%s" "${MJS_CPUS:-unset}"'], env=dict(os.environ, MJS_CPUS="7"),
                       capture_output=True, text=True, check=True)
    assert r.stdout == "7"
