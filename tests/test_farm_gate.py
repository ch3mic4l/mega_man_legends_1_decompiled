"""Retirement controls use synthetic commands only; fake ssh/farm must never run."""
import os
from pathlib import Path
import subprocess
import sys

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import farm_gate
import checksummary


@pytest.fixture
def offline(tmp_path, monkeypatch):
    monkeypatch.delenv('MML_FARM', raising=False)
    marker = tmp_path / 'contacted'
    for name in ('farm', 'ssh'):
        p = tmp_path / name
        p.write_text('#!/bin/sh\necho contacted >> "$CONTACT_MARKER"\nexit 97\n')
        p.chmod(0o755)
    monkeypatch.setenv('PATH', str(tmp_path) + os.pathsep + os.environ['PATH'])
    monkeypatch.setenv('FARM_SSH', str(tmp_path / 'ssh'))
    monkeypatch.setenv('CONTACT_MARKER', str(marker))
    return marker


@pytest.mark.parametrize('value', [None, '', '0', 'true', '01', '1'])
def test_exact_opt_in(value, offline, monkeypatch):
    if value is not None:
        monkeypatch.setenv('MML_FARM', value)
    r = subprocess.run([sys.executable, str(ROOT / 'tools/farm_gate.py')], capture_output=True, text=True)
    assert r.returncode == (0 if value == '1' else 2)
    assert r.stderr == ('' if value == '1' else farm_gate.MESSAGE + '\n')
    assert not offline.exists()


@pytest.mark.parametrize('args', [
    ['tools/pc/san_test.py', '--functest-farm'],
    ['tools/pc/release_check.py', '--farm'],
])
def test_python_entry_refuses_before_contact_or_preparation(args, offline):
    r = subprocess.run([sys.executable, *args], cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 2, r.stdout + r.stderr
    assert farm_gate.MESSAGE in r.stderr, r.stderr
    assert not offline.exists()
    assert not (ROOT / 'missing-out').exists()
    assert not (ROOT / 'missing-ledger.lock').exists()


@pytest.mark.parametrize('target', ['pc-test-farm', 'pc-san-test-farm', 'pc-test-quick-farm', 'release-check'])
def test_make_refuses_before_build(target, offline):
    r = subprocess.run(['make', '-j16', target, 'RELEASE_ARGS=--farm'], cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 2
    assert farm_gate.MESSAGE in r.stderr
    assert 'configure_pc.py' not in r.stdout
    assert 'ninja' not in r.stdout
    assert not offline.exists()


@pytest.mark.parametrize('command', [
    ['bash', 'tools/ci_local.sh', '--steps', 'pc-test-farm'],
    ['bash', 'tools/servbot_farmtest.sh', 'HEAD', 'pc-test-farm'],
    ['bash', 'tools/swarm/permfarm.sh', 'run'],
])
def test_shell_modes_refuse(command, offline, monkeypatch):
    monkeypatch.setenv('FARM_REMOTE', 'unused@invalid')
    r = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=120)
    assert r.returncode == 2, r.stdout + r.stderr
    assert farm_gate.MESSAGE in r.stderr
    assert not offline.exists()


def test_release_library_guard(offline):
    """The removed launchers stay removed, and release_check.py's --farm is refused with the old opt-in too: nothing is left behind it."""
    for name in ('tools/autodecomp_farm.py', 'tools/autodecomp_job.py', 'tools/farm_node_setup.sh', 'tools/permute_farm_toolchain.sh',
                 'tools/pc/walk_farm.py', 'tools/pc/release_farm.py'):
        assert not (ROOT / name).exists(), name
    r = subprocess.run([sys.executable, 'tools/pc/release_check.py', '--farm', '--no-build'], cwd=ROOT, capture_output=True, text=True,
                       timeout=120, env={**os.environ, 'MML_FARM': '1'})
    assert (r.returncode, r.stdout, r.stderr) == (2, '', farm_gate.MESSAGE + '\n')
    assert not offline.exists()


def test_servbot_defaults_use_mjs():
    config = yaml.safe_load((ROOT / 'config/servbot.yaml').read_text())
    assert config['jobs']['farmtest']['launch'][-1] == '{steps|pc-check,pc-test,pc-san-test}'
    assert config['tips']['test'] == {'type': 'mjstest', 'args': {'steps': 'check,pc-check,pc-test'}}
    assert 'tools/mjs/tip_test.py' in config['jobs']['mjstest']['launch']
    script = (ROOT / 'tools/servbot_farmtest.sh').read_text()
    assert 'steps=${2:-pc-check,pc-test,pc-san-test}' in script
    assert 'steps="$steps,pc-farm-build"' not in script


def test_old_briefs_require_local_suites(offline):
    kinds = [k for k, _ in checksummary.brief_required('Checks: `make pc-test-farm`, `make pc-san-test-farm`, `make pc-test-quick-farm`')]
    assert kinds == ['make pc-test', 'make pc-san-test', 'make pc-test-quick', 'reportlint']
    kinds = [k for k, _ in checksummary.brief_required('Checks: `make pc-test-farm` without MML_FARM (refuses, exit 2)')]
    assert kinds == ['farm retirement refusal', 'reportlint']
    kinds = [k for k, _ in checksummary.brief_required('Checks: `make pc-test-farm` without MML_FARM\nAlso: `make pc-san-test-farm`')]
    assert kinds == ['farm retirement refusal', 'make pc-san-test', 'reportlint']


@pytest.mark.parametrize('brief', [
    'Checks: one farm test on the tip; sanitizer coverage is separate.',
    'Checks: sanitizer notes; one make pc-test-farm on the tip.',
    'Checks: one farm test and `make pc-san-test`.',
])
def test_bare_farm_requirement_ignores_sanitizer_elsewhere(offline, brief):
    kinds = [k for k, _ in checksummary.brief_required(brief)]
    assert 'make pc-test' in kinds
    if '`make pc-san-test`' in brief:
        assert 'make pc-san-test' in kinds
    else:
        assert 'make pc-san-test' not in kinds


def test_report_lint_no_longer_requires_farm_evidence(offline):
    import reportlint
    brief = 'Checks: `make pc-test-farm` and `make pc-san-test-farm`'
    assert reportlint.farm_evidence([], None, brief, ROOT, 'a' * 40, []) == []
    assert reportlint.o_farm_rows([], brief, [], None, 'a' * 40) == []


@pytest.mark.parametrize('args', [
    ['tools/pc/functest_farm.py', '--mjs-worker', 'missing-request'],
    ['tools/pc/pc_farm_build.py', '--collect', '261201-123456-abcdef'],
    ['tools/permute_farm.py', '--collect', '261201-123456-abcdef'],
    ['tools/permute_sweep.py', 'missing-pool', '--ledger', 'missing-ledger'],
    ['tools/orch/gate_pytest_farm.py', 'tests/test_farm_gate.py', '--out', 'missing-out'],
])
def test_mjs_adapters_have_no_verdict_offline(args, offline, tmp_path, monkeypatch):
    # Prevent real scheduler contact as well as retired-backend contact.
    mjs = tmp_path / 'mjs'
    mjs.write_text('#!/bin/sh\necho scheduler-offline >&2\nexit 2\n')
    mjs.chmod(0o755)
    # Absolute script path permits an isolated working directory for missing inputs.
    args = [str(ROOT / args[0]), *args[1:]]
    r = subprocess.run([sys.executable, *args], cwd=tmp_path,
                       capture_output=True, text=True, timeout=120)
    assert r.returncode == 2, r.stdout + r.stderr
    assert 'Traceback' not in r.stderr
    assert not offline.exists()
    assert not (tmp_path / 'missing-ledger.lock').exists()
    assert not (tmp_path / 'missing-out').exists()
