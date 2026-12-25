"""The optional game link. Stand-in SDK records and binutils; no external kit needed."""
import io
import json
from pathlib import Path
import subprocess
import sys

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pc"))
import fsr_link as link  # noqa: E402
import ninja_syntax  # noqa: E402
import notices  # noqa: E402

sdk = link.sdk
ON = {"MML_VK": "1", "MML_FSR": "1"}


@pytest.fixture
def kit(tmp_path):
    root = tmp_path / "different path"
    identity = sdk.identity(sdk.lock_entries(), link.vk_sdk.lock_entries(), sdk.own_files())
    for name, (_, fields, leaves) in sdk.record_forms("linux").items():
        files = {}
        for rel in leaves:
            path = root / rel
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("sample " + rel)
            files[rel] = sdk.file_entry(path)
        record = {k: {int: 1, list: [1], dict: {"a": 1}, str: "linux"}[kind] for k, kind in fields.items()}
        (root / name).write_text(json.dumps(dict(record, identity=identity, files=files)))
    return root


def configure(root, env=ON, target="linux", vk=True):
    out = io.StringIO()
    files = link.configure(ninja_syntax.Writer(out), "b", vk, target, "python", env={**env, sdk.ENV: str(root)})
    return files, out.getvalue()


def test_opt_in(kit):
    for env in ({}, {"MML_FSR": "0"}, {"MML_VK": "1"}):
        assert configure("bad", env) == ([], "")
    for env in ({"MML_FSR": "1"}, dict(ON, MML_VK="0"), dict(ON, MML_FSR="2")):
        with pytest.raises(sdk.Problem, match="requires MML_VK"):
            configure(kit, env)
    with pytest.raises(sdk.Problem, match="requires MML_VK"):
        configure(kit, vk=False)
    files, text = configure(kit)
    assert files == ["b/fsr/libmml_ffx_fsr_vk.a"]
    assert "ffx_loader.o" in text and "built-linux.json" in text
    assert link.vk_sdk.sha256_of(kit / "lib/linux/libmml_ffx_fsr_vk.a") in text
    with pytest.raises(sdk.Problem, match="make pc-fsr-sdk FSR_TARGET=windows"):
        configure(kit, target="windows")


@pytest.mark.parametrize("fault", ["absent", "truncated", "fsr", "vk", "settings", "own", "key", "target", "file"])
def test_bad_kit(kit, fault):
    path = kit / "built-linux.json"
    record = json.loads(path.read_text())
    if fault == "absent":
        path.unlink()
    elif fault == "truncated":
        path.write_text("{")
    elif fault == "file":
        (kit / "lib/linux/libmml_ffx_fsr_vk.a").write_bytes(b"other")
    else:
        if fault == "target":
            record["target"] = "windows"
        else:
            record["identity"][fault] = "other"
        path.write_text(json.dumps(record))
    with pytest.raises(sdk.Problem, match="make pc-fsr-sdk FSR_TARGET=linux") as error:
        configure(kit)
    print(error.value)


def test_copy_bound_to_configured_digest(kit):
    with pytest.raises(sdk.Problem, match="changed since configure"):
        link.prepare("linux", kit, "0" * 64, "nm", "objcopy", "loader", kit / "out")
    assert not (kit / "out").exists()


@pytest.mark.parametrize("fault", ["ok", "undefined", "loader", "defined", "objcopy", "no output", "empty",
                                   "extra call", "missing wrapper", "no calls", "no miniz", "timeout"])
def test_archive(monkeypatch, tmp_path, fault):
    output = tmp_path / "output.a"

    def run(cmd, **kwargs):
        stage = "objcopy" if cmd[0] == "objcopy" else "undefined" if "-u" in cmd else "loader" if cmd[-1] == "bridge.o" else "defined"
        if fault == stage:
            return subprocess.CompletedProcess(cmd, 7, "failed")
        if fault == "timeout" and stage == "objcopy":
            raise subprocess.TimeoutExpired(cmd, 2)
        if stage == "undefined":
            text = "" if fault == "no calls" else " U vkCreateImage\n"
            if fault == "extra call":
                text += " U vkFuture\n"
        elif stage == "loader":
            text = "" if fault == "missing wrapper" else "mml_ffx_vkCreateImage\n"
        elif stage == "defined":
            text = "other\n" if fault == "no miniz" else "miniz_def_free_func\nmz_uncompress\ntinfl_decompress\n"
        else:
            assert cmd[1:-2] == ["--redefine-sym=miniz_def_free_func=mml_ffx_miniz_def_free_func",
                                "--redefine-sym=mz_uncompress=mml_ffx_mz_uncompress",
                                "--redefine-sym=tinfl_decompress=mml_ffx_tinfl_decompress",
                                "--redefine-sym=vkCreateImage=mml_ffx_vkCreateImage"]
            if fault != "no output":
                output.write_bytes(b"" if fault == "empty" else b"copy")
            text = ""
        return subprocess.CompletedProcess(cmd, 0, text)

    monkeypatch.setattr(subprocess, "run", run)
    args = ("kit.a", output, "nm", "objcopy", "bridge.o")
    if fault == "ok":
        link.isolate(*args)
        assert output.read_bytes() == b"copy"
        return
    match = {"no output": "no archive", "empty": "no archive", "extra call": "vkFuture",
             "missing wrapper": "vkCreateImage", "no calls": "vkCreateImage", "no miniz": "mz_uncompress",
             "timeout": "timed out"}.get(fault, "failed with 7")
    with pytest.raises(sdk.Problem, match=match) as error:
        link.isolate(*args)
    print(error.value)


def test_kit_members(kit, monkeypatch):
    monkeypatch.setenv("MML_FSR_SDK", str(kit))
    assert notices.fsr_sections({}, "linux") == []
    members = {"00_ffx_api.o", "c_miniz.o"}
    comps = notices.classify({"build/pc/fsr/libmml_ffx_fsr_vk.a": members}, "linux")
    api, miniz = notices.fsr_sections(comps, "linux")
    assert "sample licenses/FidelityFX-SDK/MIT.txt" in api and "sample licenses/miniz/LICENSE" in miniz
    for name in members:
        with pytest.raises(notices.Refusal, match="incomplete"):
            notices.fsr_sections({"fsr": {"kit": members - {name}}}, "linux")
    (kit / "licenses/miniz/LICENSE").unlink()
    with pytest.raises(notices.Refusal, match="LICENSE"):
        notices.fsr_sections(comps, "linux")


def test_device_source_locations():
    # Compiler diagnostics must point into the real file in both builds.
    source = Path(__file__).resolve().parents[1] / "src/pc/gpu/vk/vk_device.c"
    for line in source.read_text().splitlines():
        directive = line.lstrip()
        if directive.startswith("#"):
            assert not directive[1:].lstrip().startswith("line"), line


def test_no_kit(tmp_path):
    module = Path(__file__).resolve().parents[1] / "src/pc/features/upscale"
    caller = tmp_path / "caller.c"
    caller.write_text(r"""
#include "upscale.h"
#include <string.h>
int main(void) {
    char name[32] = "stale";
    const char *reason = "Not in this build";
    for (int i = 0; i < 2; ++i) {
        if (strcmp(upscale_probe(0, i, 1, name), reason) || name[0]) return 1;
        if (strcmp(upscale_open(0, i, (UpscaleSize){64,64,128,128}), reason)) return 2;
    }
    return strcmp(upscale_run(0), reason) || upscale_close();
}
""")
    obj, exe = tmp_path / "caller.o", tmp_path / "stub"
    subprocess.run(["gcc", "-I", module, "-c", caller, "-o", obj], check=True)
    subprocess.run(["g++", "-std=c++20", module / "upscale.cpp", obj, "-o", exe], check=True)
    subprocess.run([exe], check=True)
