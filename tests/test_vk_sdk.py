"""Tests for the 2.0 Vulkan build ground (tools/pc/vk_sdk.py and the MML_VK switch of tools/pc/configure_pc.py): the pins,
the folder outside the checkout, the unpacking and the explicit build input. Synthetic archives in tmp folders only: no
download, no Vulkan, no game data."""
import hashlib
import io
import json
import re
import sys
import tarfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import configure_pc  # noqa: E402
import vk_sdk  # noqa: E402


def tar_gz(path, top, files):
    with tarfile.open(path, "w:gz") as tar:
        for name, text in files.items():
            data = text.encode()
            info = tarfile.TarInfo(f"{top}/{name}")
            info.size = len(data)
            info.mode = 0o644
            tar.addfile(info, io.BytesIO(data))
    return hashlib.sha256(path.read_bytes()).hexdigest()


@pytest.fixture
def fake(tmp_path):
    """A lock with two synthetic `vk` archives and the folder that holds them."""
    arch = tmp_path / "archives"
    arch.mkdir()
    head = tar_gz(arch / "h.tar.gz", "Vulkan-Headers-x", {
        "include/vulkan/vulkan.h": "/* h */\n", "include/vulkan/vulkan_core.h": "/* core */\n",
        "include/vk_video/v.h": "/* v */\n", "include/vulkan/vulkan.hpp": "// not C\n", "registry/vk.xml": "<x/>\n",
        "LICENSE.md": "Apache-2.0 OR MIT\n", "LICENSES/MIT.txt": "MIT\n", "LICENSES/Apache-2.0.txt": "Apache\n"})
    glsl = tar_gz(arch / "g.tar.gz", "glslang-x", {"CMakeLists.txt": "project(x)\n", "LICENSE.txt": "BSD\n"})
    entries = {
        vk_sdk.HEADERS: {"name": vk_sdk.HEADERS, "optional": "vk", "url": "https://example.invalid/h.tar.gz", "sha256": head},
        vk_sdk.GLSLANG: {"name": vk_sdk.GLSLANG, "optional": "vk", "url": "https://example.invalid/g.tar.gz", "sha256": glsl},
    }
    return entries, arch


def test_lock_pins_the_vulkan_entries_and_fetch_py_skips_them():
    entries = vk_sdk.lock_entries()
    assert set(entries) == {vk_sdk.HEADERS, vk_sdk.GLSLANG}
    for e in entries.values():
        assert e["url"].startswith("https://github.com/KhronosGroup/") and len(e["sha256"]) == 64
    # tools/fetch.py installs into bin/ (inside the checkout): it must leave every vk entry alone, which it does for
    # an `optional` group it does not know
    lock = json.loads((ROOT / "tools/tools.lock").read_text())["tools"]
    assert all(t.get("optional") in ("vk", "vk-test") for t in lock if t["name"] in (*entries, vk_sdk.SWDRIVER))


def test_folder_is_outside_the_checkout(tmp_path):
    entries = vk_sdk.lock_entries()
    cache = vk_sdk.sdk_dir(entries, env={"XDG_CACHE_HOME": str(tmp_path)})
    assert cache == tmp_path / "mml1" / "vk-sdk" / vk_sdk.sdk_key(entries)
    assert vk_sdk.sdk_dir(entries, env={"MML_VK_SDK": str(tmp_path / "x")}) == tmp_path / "x"
    for inside in (ROOT / "bin" / "vk", ROOT / "build" / "vk", ROOT):
        with pytest.raises(vk_sdk.Problem, match="outside the checkout"):
            vk_sdk.sdk_dir(entries, env={"MML_VK_SDK": str(inside)})
    # a link from outside into a tree's real folder does not hide it (own tree: a job clone's `bin` is itself a link out)
    real = tmp_path / "real"
    (real / "bin").mkdir(parents=True)
    link = tmp_path / "link"
    link.symlink_to(real / "bin")
    with pytest.raises(vk_sdk.Problem, match="outside the checkout"):
        vk_sdk.sdk_dir(entries, env={"MML_VK_SDK": str(link / "vk")}, root=real)
    with pytest.raises(vk_sdk.Problem, match="absolute"):
        vk_sdk.sdk_dir(entries, env={"MML_VK_SDK": "relative/vk"})
    # a tree whose `bin` is a link to a folder outside (an MJS job clone): `bin/vk` is still a path in the checkout
    tree = tmp_path / "tree"
    tree.mkdir()
    (tmp_path / "shared-bin").mkdir()
    (tree / "bin").symlink_to(tmp_path / "shared-bin")
    with pytest.raises(vk_sdk.Problem, match="outside the checkout"):
        vk_sdk.sdk_dir(entries, env={"MML_VK_SDK": str(tree / "bin" / "vk")}, root=tree)
    # a cache that itself lies in the tree is refused as well
    with pytest.raises(vk_sdk.Problem, match="outside the checkout"):
        vk_sdk.sdk_dir(entries, env={"XDG_CACHE_HOME": str(ROOT / "build")})


def test_key_follows_the_pins(fake):
    entries, _ = fake
    other = {n: dict(e) for n, e in entries.items()}
    other[vk_sdk.HEADERS]["sha256"] = "0" * 64
    assert vk_sdk.sdk_key(entries) != vk_sdk.sdk_key(other)


def test_fetch_unpacks_headers_licences_and_source(fake, tmp_path):
    entries, arch = fake
    dest = tmp_path / "sdk"
    vk_sdk.fetch(dest, entries, arch)
    assert (dest / "include/vulkan/vulkan_core.h").read_text() == "/* core */\n"
    assert (dest / "include/vk_video/v.h").is_file()
    assert not (dest / "include/vulkan/vulkan.hpp").exists() and not (dest / "registry").exists()
    assert (dest / "licenses/Vulkan-Headers/LICENSE.md").is_file() and (dest / "licenses/Vulkan-Headers/LICENSES/MIT.txt").is_file()
    assert (dest / "licenses/glslang/LICENSE.txt").read_text() == "BSD\n"
    assert (dest / "src/glslang/CMakeLists.txt").is_file()
    # not complete until the compiler is built and the stamp written
    lacks = vk_sdk.missing(dest, entries)
    assert "bin/glslang" in lacks and any(x.startswith("sdk.json") for x in lacks)
    (dest / "bin").mkdir()
    (dest / "bin/glslang").write_text("#!/bin/sh\n")
    vk_sdk.stamp(dest, entries)
    assert vk_sdk.missing(dest, entries) == []
    # another pin: the same folder is no longer complete
    other = {n: dict(e) for n, e in entries.items()}
    other[vk_sdk.GLSLANG]["sha256"] = "1" * 64
    assert any(x.startswith("sdk.json") for x in vk_sdk.missing(dest, other))


def test_fetch_refuses_a_wrong_checksum(fake, tmp_path):
    entries, arch = fake
    entries[vk_sdk.HEADERS]["sha256"] = "2" * 64
    with pytest.raises(vk_sdk.Problem, match="sha256"):
        vk_sdk.fetch(tmp_path / "sdk", entries, arch)
    assert not (tmp_path / "sdk" / "include").exists()


def test_swdriver_unpacks_into_a_folder_that_does_not_exist_yet(tmp_path, monkeypatch):
    """dpkg-deb creates only the last folder of its target: on a fresh folder <dest>/swdriver must be made first."""
    deb = tmp_path / "driver.deb"
    deb.write_bytes(b"synthetic package")
    sha = hashlib.sha256(deb.read_bytes()).hexdigest()
    lock = tmp_path / "tools.lock"
    lock.write_text(json.dumps({"tools": [{"name": vk_sdk.SWDRIVER, "optional": vk_sdk.TEST_GROUP,
                                           "url": "https://example.invalid/driver.deb", "sha256": sha}]}))
    calls = []

    def fake_run(cmd, check):
        assert cmd[:2] == ["dpkg-deb", "-x"] and check
        calls.append(cmd)
        target = Path(cmd[3])
        target.mkdir()  # as the real tool: fails when the parent is missing
        (target / "usr/lib/x").mkdir(parents=True)
        (target / "usr/lib/x/libvulkan_lvp.so").write_bytes(b"")
        (target / "usr/share/vulkan/icd.d").mkdir(parents=True)
        (target / "usr/share/vulkan/icd.d/lvp_icd.json").write_text(json.dumps({"ICD": {"library_path": "libvulkan_lvp.so"}}))

    monkeypatch.setattr(vk_sdk.shutil, "which", lambda name: "/usr/bin/" + name)
    monkeypatch.setattr(vk_sdk.subprocess, "run", fake_run)
    dest = tmp_path / "fresh" / "sdk"
    icd = vk_sdk.swdriver(dest, archives=tmp_path, lock=lock)
    assert icd == dest / "swdriver" / "lvp_icd.json"
    lib = json.loads(icd.read_text())["ICD"]["library_path"]
    assert Path(lib).is_file() and Path(lib).is_absolute()
    assert not list((dest / "swdriver").glob("*.part"))
    assert vk_sdk.swdriver(dest, archives=tmp_path, lock=lock) == icd and len(calls) == 1


def test_unpack_keeps_members_inside(tmp_path):
    path = tmp_path / "evil.tar.gz"
    with tarfile.open(path, "w:gz") as tar:
        for name in ("top/../../escape.h", "top/ok.h"):
            info = tarfile.TarInfo(name)
            info.size = 1
            tar.addfile(info, io.BytesIO(b"x"))
        link = tarfile.TarInfo("top/link.h")
        link.type = tarfile.SYMTYPE
        link.linkname = "/etc/passwd"
        tar.addfile(link)
    vk_sdk.unpack(path, tmp_path / "out", lambda rel: True)
    assert sorted(p.name for p in (tmp_path / "out").rglob("*")) == ["ok.h"]
    assert not (tmp_path / "escape.h").exists()


def test_vulkan_build_is_opt_in_and_explicit(tmp_path):
    assert configure_pc.vk_build(ROOT, env={}) is None
    assert configure_pc.vk_build(ROOT, env={"MML_VK": "0"}) is None
    with pytest.raises(configure_pc.SetupError, match="make pc-vk-sdk"):
        configure_pc.vk_build(ROOT, env={"MML_VK": "1", "MML_VK_SDK": str(tmp_path / "empty")})
    with pytest.raises(configure_pc.SetupError, match="outside the checkout"):
        configure_pc.vk_build(ROOT, env={"MML_VK": "1", "MML_VK_SDK": str(ROOT / "bin" / "vk")})


def test_complete_folder_gives_the_build_inputs(tmp_path):
    entries = vk_sdk.lock_entries()
    dest = tmp_path / "sdk"
    for rel in ("include/vulkan/vulkan.h", "include/vulkan/vulkan_core.h", "licenses/Vulkan-Headers/LICENSE.md",
                "licenses/Vulkan-Headers/LICENSES/MIT.txt", "licenses/glslang/LICENSE.txt", "bin/glslang"):
        (dest / rel).parent.mkdir(parents=True, exist_ok=True)
        (dest / rel).write_text("x\n")
    vk_sdk.stamp(dest, entries)
    vk = configure_pc.vk_build(ROOT, env={"MML_VK": "1", "MML_VK_SDK": str(dest)})
    assert vk["sdk"] == str(dest) and vk["glslang"] == str(dest / "bin/glslang")
    assert vk["sources"] == ["src/pc/gpuvk/vkcmp.c"]


def clock_builds_without_vulkan(source, header):
    """What stands before the guard in vk_clock.c and vk_clock.h names no Vulkan type, call or header."""
    before, top = source.split("#ifdef MML_VK", 1)[0], header.split("#ifdef MML_VK", 1)[0]
    vulkan = re.compile(r"\bVk(?!Clock\b)\w|\bPFN_|\bvk[A-Z]")
    return (re.findall(r"^#include (.+)$", before, re.M) == ['"vk_clock.h"', "<string.h>"]
            and re.findall(r"^#include (.+)$", top, re.M) == ['"common.h"', "<stdint.h>"]
            and not vulkan.search(before) and not vulkan.search(top) and "#else /* !MML_VK */" in source)


def test_the_clock_without_its_guard_is_found():
    path = ROOT / configure_pc.VK_SRC_DIR / "vk_clock.c"
    source, header = path.read_text(), path.with_suffix(".h").read_text()
    assert clock_builds_without_vulkan(source, header)
    for wrong in ((source.replace("#include <string.h>", '#include <string.h>\n#include "vk_device.h"', 1), header),
                  (source.replace("#ifdef MML_VK", "static VkDevice early;\n#ifdef MML_VK", 1), header),
                  (source.replace("#else /* !MML_VK */", "", 1), header),
                  (source, header.replace("#include <stdint.h>", '#include <stdint.h>\n#include "vk_device.h"', 1)),
                  (source, header.replace("#ifdef MML_VK", "void vkclock_early(VkCommandBuffer cmd);\n#ifdef MML_VK", 1))):
        assert wrong != (source, header) and not clock_builds_without_vulkan(*wrong)


def test_harness_is_not_a_runtime_source_and_renderer_sources_are_guarded():
    every = [rel for bucket in configure_pc.pc_sources(ROOT) for rel in bucket]
    assert not any(rel.startswith(configure_pc.GPUVK_DIR) for rel in every)
    runtime = configure_pc.pc_sources(ROOT)[1]
    vk = [rel for rel in runtime if rel.startswith(configure_pc.VK_SRC_DIR)]
    assert vk == ["src/pc/gpu/vk/copy.c", "src/pc/gpu/vk/depth.c", "src/pc/gpu/vk/framelist.c", "src/pc/gpu/vk/gpu_vk.c", "src/pc/gpu/vk/lines.c",
                  "src/pc/gpu/vk/present.c", "src/pc/gpu/vk/reactive.c", "src/pc/gpu/vk/velocity.c", "src/pc/gpu/vk/vk_backend.c",
                  "src/pc/gpu/vk/vk_clock.c",
                  "src/pc/gpu/vk/vk_device.c"]
    for rel in vk:      # without MML_VK they compile without the Vulkan headers: empty, or (present.c) the answer "not in this build"
        text = (ROOT / rel).read_text()
        if rel.endswith("/framelist.c"):        # the kept frame lists (m7-framelist20a): plain C in every build, no Vulkan type, no guard
            header = (ROOT / rel).with_suffix(".h").read_text()
            includes = [line for line in (text + header).splitlines() if line.lstrip().startswith("#include")]
            assert includes and not any("vulkan" in line.lower() or "vk" in line.lower() for line in includes)
            assert "MML_VK" not in text + header and "Vk" not in text + header
            continue
        if rel.endswith("/vk_backend.c"):       # the switch's door: its includes hold no Vulkan type, both arms define every call
            assert "vulkan" not in text.split("#ifdef MML_VK", 1)[0] and "#else /* !MML_VK */" in text
            continue
        if rel.endswith("/present.c"):          # one function of plain arithmetic, the picture's place, stands before the guard: its includes are these two
            before = text.split("#ifdef MML_VK", 1)[0]
            assert re.findall(r"^#include (.+)$", before, re.M) == ['"present.h"', "<math.h>"] and not re.search(r"\bVk(?!Present)\w|\bvk[A-Z]", before)
            assert "#else /* !MML_VK */" in text
            continue
        if rel.endswith("/vk_clock.c"):         # the step clock (m7-speed4x20a): --perf-log asks it in every build, so both arms define its two calls
            assert clock_builds_without_vulkan(text, (ROOT / rel).with_suffix(".h").read_text())
            continue
        assert "#ifdef MML_VK" in text.split("#include", 1)[0] and "#else /* !MML_VK */" in text
    for shader in configure_pc.VK_SHADERS:
        assert (ROOT / configure_pc.VK_SRC_DIR / "shaders" / shader).is_file()


def test_swdriver_prints_only_the_driver_file_when_it_downloads(tmp_path, monkeypatch, capsys):
    """`icd="$(vk_sdk.py swdriver)"` in the Makefile: on a first run (download and unpack) stdout is still one path.
    The download note used to go to stdout, the loader got a two-line file name and found no driver (m7-vkbase1)."""
    payload = b"synthetic package"
    entry = {"name": vk_sdk.SWDRIVER, "optional": vk_sdk.TEST_GROUP, "url": "https://example.invalid/driver.deb",
             "sha256": hashlib.sha256(payload).hexdigest()}
    lock = tmp_path / "tools.lock"
    lock.write_text(json.dumps({"tools": [entry]}))

    def fake_run(cmd, check):
        target = Path(cmd[3])
        (target / "usr/lib/x").mkdir(parents=True)
        (target / "usr/lib/x/libvulkan_lvp.so").write_bytes(b"")
        (target / "usr/share/vulkan/icd.d").mkdir(parents=True)
        (target / "usr/share/vulkan/icd.d/lvp_icd.json").write_text(json.dumps({"ICD": {"library_path": "libvulkan_lvp.so"}}))

    opened = []

    def fake_urlopen(url, timeout):
        opened.append(url)
        return io.BytesIO(payload)

    dest = tmp_path / "sdk"
    real = vk_sdk.swdriver
    monkeypatch.setattr(vk_sdk.shutil, "which", lambda name: "/usr/bin/" + name)
    monkeypatch.setattr(vk_sdk.subprocess, "run", fake_run)
    monkeypatch.setattr(vk_sdk.urllib.request, "urlopen", fake_urlopen)
    monkeypatch.setattr(vk_sdk, "lock_entries", lambda: {})
    monkeypatch.setattr(vk_sdk, "sdk_dir", lambda entries: dest)
    monkeypatch.setattr(vk_sdk, "swdriver", lambda d, archives=None: real(d, archives, lock))
    assert vk_sdk.main(["swdriver"]) == 0
    out = capsys.readouterr()
    assert opened == [entry["url"]]
    assert out.out == f"{dest / 'swdriver' / 'lvp_icd.json'}\n"
    assert "downloading" in out.err
