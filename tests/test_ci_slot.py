"""Exercise the real CI step loop with an open slot fd and no build commands."""
import os
from pathlib import Path
import subprocess

import pytest


ROOT = Path(__file__).resolve().parents[1]


@pytest.mark.parametrize("step", ["pc-test", "pc-san-test", "pc-test-mjs",
                                  "pc-test-quick-mjs", "pc-san-test-mjs"])
@pytest.mark.parametrize("mjs_env", [{}, {"MJS_NODE": "worker"}, {"MJS_JOB_ID": "job"}])
def test_slot_release_before_mjs_wait(tmp_path, step, mjs_env):
    result = run_loop(tmp_path, ["pc-check", step], mjs_env)
    expected = "held" if mjs_env else "released"
    assert f"step: pc-check held" in result
    assert f"step: {step} {expected}" in result
    target = step if mjs_env or step.endswith("-mjs") else step + "-mjs"
    assert f"command: make {target}" in result
    assert result.count("ci_local: farmtest slot released") == (not mjs_env)
    if not mjs_env:
        assert result.index("step: pc-check") < result.index("ci_local: farmtest slot released") < result.index(f"step: {step}")


@pytest.mark.parametrize("steps", [["pc-check"], ["pc-check", "pc-cd", "pc-xa", "pc-data", "pc-gtelib"],
                                  ["pc-test", "pc-cd"]])
def test_local_remaining_steps_keep_slot(tmp_path, steps):
    result = run_loop(tmp_path, steps, {})
    assert "ci_local: farmtest slot released" not in result
    assert sum(line.startswith("step:") and line.endswith(" held") for line in result.splitlines()) == len(steps)
    assert "end: held" in result


@pytest.mark.parametrize("mjs_env", [{}, {"MJS_NODE": "worker"}, {"MJS_JOB_ID": "job"}])
def test_existing_farm_steps_release_slot(tmp_path, mjs_env):
    result = run_loop(tmp_path, ["pc-check", "pc-farm-build", "pc-test-farm", "pc-san-test-farm", "win-check"], mjs_env)
    assert "step: pc-check held" in result
    for step in ["pc-farm-build", "pc-test-farm", "pc-san-test-farm", "win-check"]:
        assert f"step: {step} released" in result
    assert result.count("ci_local: farmtest slot released") == 1


def run_loop(tmp_path, steps, mjs_env):
    source = (ROOT / "tools/ci_local.sh").read_text()
    # Run the production loop, including its dispatch, rather than a copy of the rule.
    loop = source[source.index("  farm_built=0\n"):source.index("\nfi\n# the exit status of git status")]
    script = '''set -euo pipefail
exec 9>"$SLOT_FILE"
export FARMTEST_SLOT_FD=9
PASSED=""
slot_state() { if [[ -e /proc/$$/fd/9 ]]; then echo held; else echo released; fi; }
run_step() {
    echo "step: $1 $(slot_state)"
    shift 2
    echo "command: $*"
    LAST_LOG="$STUB_LOG"
    echo 'pc-farm-build: PASS stub' >"$LAST_LOG"
}
IFS=, read -ra PC_STEPS <<<"$STEPS"
''' + loop + '\necho "end: $(slot_state)"\n'
    env = dict(os.environ, SLOT_FILE=str(tmp_path / "slot"), STUB_LOG=str(tmp_path / "step.log"), STEPS=",".join(steps))
    for key in ("MJS_NODE", "MJS_JOB_ID"):
        env.pop(key, None)
    env.update(mjs_env)
    result = subprocess.run(["bash", "-c", script], env=env, text=True, capture_output=True, timeout=120)
    assert result.returncode == 0, result.stdout + result.stderr
    return result.stdout
