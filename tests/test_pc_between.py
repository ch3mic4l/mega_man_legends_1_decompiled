"""N4 through real OT recording, two bank changes and a private Vulkan target."""
import subprocess

import pytest

from test_pc_steady import WITH_VULKAN, build

pytestmark = pytest.mark.skipif(not WITH_VULKAN, reason="make pc-vk-steady-test")


@pytest.fixture(scope="module")
def between(tmp_path_factory):
    out = tmp_path_factory.mktemp("between") / "between"
    p = build(out, fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    return out


@pytest.mark.parametrize("case", ["start", "end", "half", "appear", "vanish", "model", "jump", "camera", "skip", "placed", "track", "follow", "overflow", "resume", "aim"])
@pytest.mark.parametrize("scale", [1, 4])
def test_between(between, case, scale):
    subprocess.run([between, case, str(scale)], check=True)
