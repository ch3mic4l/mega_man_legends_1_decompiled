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


@pytest.mark.parametrize("case", ["changes", "batch", "env", "start", "end", "half", "appear", "vanish", "model", "jump", "camera", "skip", "placed", "track", "follow", "overflow", "resume", "aim",
                                  "extra", "empty", "overflow-list", "scale", "loss", "missing", "reuse", "part", "reverse",
                                  "root-limit", "root-over", "offset-limit", "offset-over", "half-turn"])
@pytest.mark.parametrize("scale", [1, 4])
def test_between(between, case, scale):
    subprocess.run([between, case, str(scale)], check=True)

@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("half", "fraction = t;", "fraction = 1;", "!memcmp(result,"),
    ("start", "fraction = t;", "fraction = 0.5;", "!memcmp(result,"),
    ("end", "fraction = t;", "fraction = 0.5;", "!memcmp(result,"),
    ("jump", "!continuous(q, part)", "(!continuous(q, part) && 0)", "!memcmp(result,"),
    ("root-limit", "fabs((double)root) >", "fabs((double)root) >=", "!memcmp(result,"),
    ("offset-over", "fabs(step - root) >", "fabs(step - root) > 1 +", "!memcmp(result,"),
    ("placed", "pass.camera_reset |= shot.reset;", "pass.camera_reset |= 0;", "!gpu_select_between_ready()"),
    ("extra", "list->number == display->prior_list + 1", "true", "!gpu_select_between_ready()"),
])
def test_between_fault(tmp_path, case, old, new, diagnostic):
    from pathlib import Path
    src = Path("src/pc/features/interp/between.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, ["-I" + str(src.parent), mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = subprocess.run([out, case, "1"], capture_output=True, text=True)
    print(case, p.stderr)
    assert p.returncode != 0 and diagnostic in p.stderr


@pytest.mark.parametrize("scale", [1, 2, 4])
def test_between_time(between, scale):
    for mode in ("bench-off", "bench-on"):
        subprocess.run([between, mode, str(scale)], check=True)


@pytest.mark.parametrize("case,old,new,diagnostic", [
    ("changes", "sent[0] = mode_after(sent[0], e, words);", "(void)words;", "sent[0] =="),
    ("batch", "sent[j] != want", "1", "calls =="),
    ("env", "sent[j] != want", "sent[j] != want && (!sent[j] || j != 4)", "!memcmp(result,"),
])
def test_replay_fault(tmp_path, case, old, new, diagnostic):
    from pathlib import Path
    src = Path("src/pc/gpu/vk/framelist.c")
    original = src.read_text()
    assert original.count(old) == 1
    mutant = tmp_path / src.name
    mutant.write_text(original.replace(old, new))
    out = tmp_path / "mutant"
    p = build(out, [mutant], fixture="tests/pc_between.c")
    assert p.returncode == 0, p.stdout + p.stderr
    p = subprocess.run([out, case, "4"], capture_output=True, text=True)
    print(case, p.stderr)
    assert p.returncode != 0 and diagnostic in p.stderr
