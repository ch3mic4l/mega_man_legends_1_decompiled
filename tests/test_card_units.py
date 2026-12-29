"""Card-only drawing unit test launchers (m7-cardunits20a): vk_depth.sh, vk_velocity.sh, vk_reactive.sh, reactive_unit.sh,
and their C/C++ programs. Verifies no software-driver fallback, exit 2 without a card, and device-name enforcement."""
import os
from pathlib import Path
import re
import subprocess
import sys

import pytest

ROOT = Path(__file__).resolve().parents[1]
LAUNCHERS = (
    "tools/pc/vk_depth.sh",
    "tools/pc/vk_velocity.sh",
    "tools/pc/vk_reactive.sh",
    "tools/pc/reactive_unit.sh",
)
PROGRAMS = (
    ("tests/vk_depth.c", "pc_vkdepth"),
    ("tests/vk_velocity.c", "pc_vkvelocity"),
    ("tests/vk_reactive.c", "pc_vkreactive"),
    ("tools/pc/reactive_upscale.cpp", "pc_reactive_upscale"),
    ("tools/pc/fsr_link_test.cpp", "pc_fsr_link_test"),
)


@pytest.mark.parametrize("rel", LAUNCHERS)
def test_launcher_has_no_software_driver_fallback(rel):
    text = (ROOT / rel).read_text()
    for banned in ("swdriver", "VK_DRIVER_FILES", "VK_ICD_FILENAMES", "LP_NUM_THREADS"):
        assert banned not in text, f"{rel} still references {banned}"


def test_makefile_fsr_link_test_has_no_swdriver_env():
    mk = (ROOT / "Makefile").read_text()
    recipe = mk.split("\npc-fsr-link-test:\n", 1)[1].split("\n\n", 1)[0]
    assert "PC_FSR_ENV" not in recipe and "LP_NUM_THREADS" not in recipe


@pytest.mark.parametrize("rel, prefix", PROGRAMS)
def test_program_demands_real_card_and_prints_device(rel, prefix):
    text = (ROOT / rel).read_text()
    assert f"{prefix}: NO CARD:" in text
    assert f"{prefix}: device %s" in text
    assert "CHECK(gpu_vk_device_is_cpu())" not in text
    assert "REQUIRE(dev.props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU)" not in text


def test_command_rows_require_graphics_card():
    pc_md = (ROOT / "docs/commands/pc.md").read_text()
    for cmd in ("vk_depth.sh", "vk_velocity.sh", "vk_reactive.sh", "reactive_unit.sh"):
        row = next(line for line in pc_md.splitlines() if f"`bash tools/pc/{cmd}" in line)
        assert "software driver" not in row.lower() or "software driver forced" in row.lower(), row
        assert "graphics card" in row and "exit" in row.lower(), row
    link_row = next(line for line in pc_md.splitlines() if line.startswith("| `make pc-fsr-link-test`"))
    assert "FSR_SWDRIVER" not in link_row and "graphics card" in link_row


def _make_stub_tree(tmp_path, script_rel, binary_rel, bin_body, extra_files=None):
    """Build a minimal checkout with stub .venv/bin/python, cc, glslang, and the real launcher script."""
    wt = tmp_path / "wt"
    (wt / ".venv/bin").mkdir(parents=True)
    (wt / "build/pc").mkdir(parents=True)
    (wt / "sdk/bin").mkdir(parents=True)
    (wt / "src/pc/gpu/vk/shaders").mkdir(parents=True)
    (wt / "tests").mkdir(parents=True)
    (wt / "tools/pc").mkdir(parents=True)

    # Copy the real launcher script
    dst = wt / script_rel
    dst.parent.mkdir(parents=True, exist_ok=True)
    dst.write_text((ROOT / script_rel).read_text())
    dst.chmod(0o755)

    # Copy real source files needed for sed edits in fault()
    for rel in (
        "src/pc/gpu/vk/gpu_vk.c",
        "src/pc/gpu/vk/reactive.c",
        "src/pc/gpu/vk/velocity.c",
        "src/pc/gpu/vk/shaders/prim.vert",
        "src/pc/gpu/vk/shaders/prim.frag",
        "src/pc/gpu/vk/shaders/reactive.frag",
    ):
        (wt / rel).write_text((ROOT / rel).read_text())

    # Stub python that answers vk_sdk.py path
    py = wt / ".venv/bin/python"
    py.write_text(f"#!/bin/sh\nif [ \"$2\" = path ]; then echo \"{wt / 'sdk'}\"; exit 0; fi\nexit 0\n")
    py.chmod(0o755)

    # Stub glslang
    glslang = wt / "sdk/bin/glslang"
    glslang.write_text("#!/bin/sh\nwhile [ $# -gt 0 ]; do if [ \"$1\" = -o ]; then : > \"$2\"; shift; fi; shift; done\n")
    glslang.chmod(0o755)

    # Stub cc in a bin dir placed first on PATH: writes the test stub binary to -o target
    fakebin = tmp_path / "bin"
    fakebin.mkdir()
    cc = fakebin / "cc"
    stub_src = tmp_path / "stub_bin.sh"
    stub_src.write_text(bin_body)
    stub_src.chmod(0o755)
    cc.write_text(
        f"#!/bin/sh\nout=''\nwhile [ $# -gt 0 ]; do\n"
        f"  if [ \"$1\" = -o ]; then out=\"$2\"; shift; fi\n"
        f"  shift\ndone\n"
        f"cp \"{stub_src}\" \"$out\"\nchmod +x \"$out\"\n"
    )
    cc.chmod(0o755)

    for rel, content in (extra_files or {}).items():
        p = wt / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(content)
        if rel.endswith(".sh"):
            p.chmod(0o755)

    env = dict(os.environ)
    env["PATH"] = f"{fakebin}:{env['PATH']}"
    env["MJS_CPUS"] = "2"
    return wt, env


@pytest.mark.parametrize("script_rel, bin_rel, prefix", [
    ("tools/pc/vk_depth.sh", "build/pc/pc_vkdepth", "pc_vkdepth"),
    ("tools/pc/vk_velocity.sh", "build/pc/pc_vkvelocity", "pc_vkvelocity"),
    ("tools/pc/vk_reactive.sh", "build/pc/pc_vkreactive", "pc_vkreactive"),
])
def test_launcher_exits_2_when_program_reports_no_card(tmp_path, script_rel, bin_rel, prefix):
    body = f"#!/bin/sh\necho '{prefix}: NO CARD: software driver' >&2\nexit 2\n"
    wt, env = _make_stub_tree(tmp_path, script_rel, bin_rel, body)
    res = subprocess.run(["bash", script_rel], cwd=wt, env=env, capture_output=True, text=True)
    assert res.returncode == 2, res.stdout + res.stderr
    assert "needs a graphics card" in res.stderr


@pytest.mark.parametrize("script_rel, bin_rel, prefix", [
    ("tools/pc/vk_depth.sh", "build/pc/pc_vkdepth", "pc_vkdepth"),
    ("tools/pc/vk_velocity.sh", "build/pc/pc_vkvelocity", "pc_vkvelocity"),
    ("tools/pc/vk_reactive.sh", "build/pc/pc_vkreactive", "pc_vkreactive"),
])
def test_launcher_fails_when_device_line_is_missing(tmp_path, script_rel, bin_rel, prefix):
    body = "#!/bin/sh\necho 'PASS without device line'\nexit 0\n"
    wt, env = _make_stub_tree(tmp_path, script_rel, bin_rel, body)
    res = subprocess.run(["bash", script_rel], cwd=wt, env=env, capture_output=True, text=True)
    assert res.returncode == 1, res.stdout + res.stderr


def test_vk_depth_does_not_mistake_fault_exit_2_for_refused_fault(tmp_path):
    """If the normal run passed on a card but a planted fault hits exit 2 (no card), the launcher must exit 2."""
    flag = tmp_path / "seen"
    body = (
        f"#!/bin/sh\n"
        f"if [ ! -e '{flag}' ]; then touch '{flag}'; echo 'pc_vkdepth: device Stub RTX' >&2; exit 0; fi\n"
        f"echo 'pc_vkdepth: NO CARD: lost' >&2; exit 2\n"
    )
    wt, env = _make_stub_tree(tmp_path, "tools/pc/vk_depth.sh", "build/pc/pc_vkdepth", body)
    res = subprocess.run(["bash", "tools/pc/vk_depth.sh"], cwd=wt, env=env, capture_output=True, text=True)
    assert res.returncode == 2, res.stdout + res.stderr
    assert "needs a graphics card" in res.stderr


def test_vk_velocity_does_not_mistake_fault_exit_2_for_refused_fault(tmp_path):
    flag = tmp_path / "seen"
    body = (
        f"#!/bin/sh\n"
        f"if [ ! -e '{flag}' ]; then touch '{flag}'; echo 'pc_vkvelocity: device Stub RTX' >&2; exit 0; fi\n"
        f"echo 'pc_vkvelocity: NO CARD: lost' >&2; exit 2\n"
    )
    wt, env = _make_stub_tree(tmp_path, "tools/pc/vk_velocity.sh", "build/pc/pc_vkvelocity", body)
    res = subprocess.run(["bash", "tools/pc/vk_velocity.sh"], cwd=wt, env=env, capture_output=True, text=True)
    assert res.returncode == 2, res.stdout + res.stderr
    assert "needs a graphics card" in res.stderr


def test_reactive_unit_link_and_check_exit_2_without_card(tmp_path):
    wt = tmp_path / "wt"
    (wt / ".venv/bin").mkdir(parents=True)
    (wt / "build/pc").mkdir(parents=True)
    (wt / "tools/pc").mkdir(parents=True)
    (wt / "kept").mkdir(parents=True)
    script = wt / "tools/pc/reactive_unit.sh"
    script.write_text((ROOT / "tools/pc/reactive_unit.sh").read_text())
    script.chmod(0o755)
    py = wt / ".venv/bin/python"
    py.write_text("#!/bin/sh\nif [ \"$2\" = kept-name ]; then echo kept; fi\nexit 0\n")
    py.chmod(0o755)
    fakebin = tmp_path / "bin"
    fakebin.mkdir()
    (fakebin / "ninja").write_text("#!/bin/sh\nexit 0\n")
    (fakebin / "ninja").chmod(0o755)
    (fakebin / "make").write_text(
        "#!/bin/sh\n"
        "if [ \"$1\" = pc-fsr-link-test ]; then echo 'pc_fsr_link_test: NO CARD: none' >&2; exit 2; fi\n"
        "exit 0\n"
    )
    (fakebin / "make").chmod(0o755)
    prog = wt / "build/pc/pc_reactive_upscale"
    prog.write_text(
        "#!/bin/sh\n"
        "if [ \"$1\" = list ]; then echo 'glow 3.1'; exit 0; fi\n"
        "echo 'pc_reactive_upscale: NO CARD: software driver' >&2\nexit 2\n"
    )
    prog.chmod(0o755)
    env = dict(os.environ)
    env["PATH"] = f"{fakebin}:{env['PATH']}"
    env["MJS_JOB_ID"] = "test-job"
    env["GAME_WORK"] = str(wt)
    env["MJS_CPUS"] = "2"

    for mode in ("link", "check", "measure"):
        res = subprocess.run(["bash", "tools/pc/reactive_unit.sh", mode], cwd=wt, env=env, capture_output=True, text=True)
        assert res.returncode == 2, f"{mode}: {res.stdout}\n{res.stderr}"
        assert "needs a graphics card" in res.stderr
