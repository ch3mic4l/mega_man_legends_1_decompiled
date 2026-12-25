"""Tests for the 2.0 upscalers' build ground (tools/pc/fsr_sdk.py): the pins, the folder key, the licence gate, the two
edits, the SPIR-V reflection, every child process and the folder's states. A synthetic kit in tmp folders and stand-in
compiler programs only: no download, no Vulkan, nothing of AMD's, no game data."""
import hashlib
import io
import json
import os
import stat
import struct
import sys
import tarfile
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import fsr_sdk  # noqa: E402
import vk_sdk  # noqa: E402

MIT = """Copyright (c) 2099 Nobody

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software, to deal in the Software without restriction.

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
"""

K = "Kits/FidelityFX"
# the one file outside the three parts that the build keeps (fsr_sdk.KIT_FILES)
FI_RESOURCES = f"{K}/framegeneration/fsr3/include/gpu/frameinterpolation/ffx_frameinterpolation_resources.h"
# the shape of the kit function edit 3 extends: a skip inside the loop, an early return, the final return
VK_CPP = ("int vk;\nunsigned findMemoryTypeIndex()\n{\n    for (;;) {\n        if (0)\n            continue;\n"
          "                return bestCandidate;\n    }\n\n    return bestCandidate;\n}\n")
VK_CPP += ("            endMarkerVK(backendContext, vkCommandBuffer);\n        }\n    }\n\n    // check the execute function returned cleanly.\n"
           "backendInterface->fpCreateResource(backendInterface, &uploadDesc, effectContextId, &copySrc);\n"
           "backendInterface->fpQueryNextGpuJobDesc(backendInterface, &copyJob);\n"
           "backendInterface->fpGetDeviceCapabilities(backendInterface, &capabilities);\n")

def dispatcher(name, schedule, register, stage, helper):
    base = "context->contextDescription.backendInterface."
    return ("static void scheduleDispatch() {\n" + base + "fpScheduleGpuJob(&context->contextDescription.backendInterface, &dispatchJob);\n}\n"
            + f"static FfxErrorCode {name}Dispatch() {{\n" + (base + "fpScheduleGpuJob(job);\n") * schedule
            + (base + "fpRegisterResource(image);\n") * register + (base + "fpStageConstantBufferDataFunc(\n data);\n") * stage
            + "scheduleDispatch(pass);\n" * helper + base + "fpExecuteGpuJobs(list);\n" + base + "fpUnregisterResources(list);\n}\n")

KIT_FILES = {
    f"{K}/api/internal/ffx_provider.h": "#pragma once\nstruct InternalContextHeader\n{\n};\n",
    f"{K}/api/internal/ffx_internal_types.h": "#pragma once\n#define FFX_SDK_DEFAULT_CONTEXT_SIZE (1024 * 128)\n",
    **{f"{K}/api/internal/a{n}.cpp": f"int a{n};\n" for n in range(2)},
    f"{K}/api/include/ffx_api.h": "#pragma once\n",
    f"{K}/backend/vk/ffx_vk.cpp": VK_CPP,
    f"{K}/upscalers/fsr3/internal/ffx_fsr2.cpp": dispatcher("fsr2", 7, 8, 4, 6),
    f"{K}/upscalers/fsr3/internal/ffx_fsr3upscaler.cpp": dispatcher("fsr3upscaler", 12, 10, 3, 9),
    f"{K}/upscalers/fsr3/internal/ffx_fsr3upscaler_shaderblobs.cpp":
        "".join(f"#include <ffx_fsr3upscaler_one_pass{v}_permutations.h>\n" for v in ("", "_wave64", "_16bit", "_wave64_16bit"))
        + "void f() { key.FFX_FSR3UPSCALER_OPTION_A = 1; key.FFX_FSR3UPSCALER_OPTION_B = 0; }\n",
    f"{K}/upscalers/fsr3/internal/ffx_fsr2_shaderblobs.cpp":
        "".join(f"#include <ffx_fsr2_two_pass{v}_permutations.h>\n" for v in ("", "_wave64", "_16bit", "_wave64_16bit"))
        + "void g() { key.FFX_FSR2_OPTION_A = 1; }\n",
    f"{K}/upscalers/fsr3/internal/shaders/ffx_fsr3upscaler_one_pass.hlsl": '#include "common.h"\n// FFX_FSR3UPSCALER_OPTION_A\n',
    f"{K}/upscalers/fsr3/internal/shaders/ffx_fsr2_two_pass.hlsl": "// FFX_FSR2_OPTION_A\n",
    f"{K}/upscalers/fsr3/include/gpu/common.h": "// nothing\n",
    FI_RESOURCES: "// identifiers\n",
}
OUTSIDE = {"Kits/FidelityFX/framegeneration/x.cpp": "int binary_only;\n", "README.md": "kit\n"}


def license_md(listed, notice=MIT, head="These source files", tail="are subject to the following license:"):
    items = "".join(f"- `{p.replace('/', chr(92))}`\n" for p in listed)
    return f"# License\n\nBinary form only. No reverse engineering.\n\n{head}\n\n{items}\n{tail}\n\n{notice}"


def tar_gz(path, top, files):
    with tarfile.open(path, "w:gz") as tar:
        for name, text in files.items():
            data = text.encode()
            info = tarfile.TarInfo(f"{top}/{name}")
            info.size = len(data)
            info.mode = 0o644
            tar.addfile(info, io.BytesIO(data))
    return hashlib.sha256(path.read_bytes()).hexdigest()


MINIZ_FILES = {"miniz.c": "int m;\n", "miniz_tdef.c": "int d;\n", "miniz_tinfl.c": "int i;\n", "miniz.h": "\n", "LICENSE": "MIT (miniz)\n",
               "examples/e.c": "int e;\n"}


def make_archives(arch, kit_files=None, doc=None, miniz=None):
    """Writes the two synthetic archives into `arch` and returns their lock entries."""
    arch.mkdir(exist_ok=True)
    kit_files = dict(KIT_FILES if kit_files is None else kit_files)
    doc = license_md(sorted(kit_files)) if doc is None else doc
    kit = tar_gz(arch / "kit.tar.gz", "FidelityFX-SDK-x", {**kit_files, **OUTSIDE, "docs/license.md": doc})
    mz = tar_gz(arch / "miniz.tar.gz", "miniz-x", MINIZ_FILES if miniz is None else miniz)
    return {fsr_sdk.KIT: {"name": fsr_sdk.KIT, "optional": "fsr", "url": "https://example.invalid/kit.tar.gz", "sha256": kit},
            fsr_sdk.MINIZ: {"name": fsr_sdk.MINIZ, "optional": "fsr", "url": "https://example.invalid/miniz.tar.gz", "sha256": mz}}


VK_PINS = {n: {"url": f"https://example.invalid/{n}", "sha256": "2" * 64} for n in (vk_sdk.HEADERS, vk_sdk.GLSLANG)}
OWN = {"fsr_sdk.py": "3" * 64, "mml_ffx_shim.h": "4" * 64, "fsrtest.cpp": "5" * 64}


def ident_of(entries, vk=None, own=None):
    """The identity of a synthetic build: these archives, stand-in Vulkan pins and own files, the script's real settings."""
    return fsr_sdk.identity(entries, VK_PINS if vk is None else vk, OWN if own is None else own)


class Ground(tuple):
    """(folder, vk folder, tmp folder) of the `ground` fixture, with the lock entries and the identity it was fetched as."""


# ---------------------------------------------------------------------------------------------- a SPIR-V writer

def ins(op, *words):
    return [((len(words) + 1) << 16) | op, *words]


def text_words(text):
    raw = text.encode() + b"\0"
    raw += b"\0" * (-len(raw) % 4)
    return list(struct.unpack(f"<{len(raw) // 4}I", raw))


def body(*instructions, fn=1):
    """One function: its instructions between OpFunction and OpFunctionEnd."""
    out = ins(fsr_sdk.OP_FUNCTION, 2, fn, 0, 3)
    for i in instructions:
        out += i
    return out + ins(fsr_sdk.OP_FUNCTION_END)


def spv(resources, entries=("CS",), magic=fsr_sdk.SPV_MAGIC, order="<", unused=(), code=None):
    """A SPIR-V module with the given resources: (kind, name, binding, count) with kind cb, cb_unnamed_var, srv, uav,
    sampler, combined, buffer; name or binding None leaves that out. The entry function (id 1) loads every resource
    whose name is not in `unused`; `code(ids)` (ids: name -> variable id) gives the functions instead."""
    w, next_id, ids = [], [10], {}

    def new():
        next_id[0] += 1
        return next_id[0]

    for e in entries:
        w += ins(fsr_sdk.OP_ENTRY, 5, 1, *text_words(e))
    for kind, name, binding, count in resources:
        base, var, ptr = new(), new(), new()
        storage = fsr_sdk.SC_UNIFORM_CONSTANT
        if kind in ("cb", "cb_unnamed_var"):
            w += ins(fsr_sdk.OP_TYPE_STRUCT, base, 6)
            w += ins(fsr_sdk.OP_DECORATE, base, fsr_sdk.DEC_BLOCK)
            storage = fsr_sdk.SC_UNIFORM
        elif kind == "buffer":
            w += ins(fsr_sdk.OP_TYPE_STRUCT, base, 6)
            w += ins(fsr_sdk.OP_DECORATE, base, fsr_sdk.DEC_BLOCK)
            storage = fsr_sdk.SC_STORAGE_BUFFER
        elif kind in ("srv", "uav"):
            w += ins(fsr_sdk.OP_TYPE_IMAGE, base, 6, 1, 0, 0, 0, 1 if kind == "srv" else 2, 0)
        elif kind == "sampler":
            w += ins(fsr_sdk.OP_TYPE_SAMPLER, base)
        elif kind == "combined":
            w += ins(fsr_sdk.OP_TYPE_SAMPLED_IMAGE, base, 6)
        target = base
        if count != 1:
            length, target = new(), new()
            w += ins(fsr_sdk.OP_CONSTANT, 7, length, count)
            w += ins(fsr_sdk.OP_TYPE_ARRAY, target, base, length)
        w += ins(fsr_sdk.OP_TYPE_POINTER, ptr, storage, target)
        w += ins(fsr_sdk.OP_VARIABLE, ptr, var, storage)
        ids[name] = var
        if name is not None:
            w += ins(fsr_sdk.OP_NAME, base if kind == "cb_unnamed_var" else var, *text_words(name))
        if binding is not None:
            w += ins(fsr_sdk.OP_DECORATE, var, fsr_sdk.DEC_BINDING, binding)
            w += ins(fsr_sdk.OP_DECORATE, var, fsr_sdk.DEC_SET, 0)
    if code is not None:
        w += code(ids)
    else:
        w += body(*(ins(61, 8, new(), v) for n, v in ids.items() if n not in unused))
    words = [magic, 0x00010500, 0, 100, 0, *w]
    return struct.pack(f"{order}{len(words)}I", *words)


GOOD = [("cb", "cbA", 200, 1), ("srv", "r_in", 0, 1), ("srv", "r_mips", 1, 4), ("uav", "rw_out", 100, 1), ("sampler", "s_Linear", 321, 1),
        ("sampler", "s_Point", 320, 1)]

# ---------------------------------------------------------------------------------------------- stand-in programs

FAKE = r'''#!{python}
import os, shutil, sys
name, args = os.path.basename(sys.argv[0]).replace("x86_64-w64-mingw32-", ""), sys.argv[1:]
if name == "cmake":
    phase = "cmake-build" if "--build" in args else "cmake-configure"
elif name in ("glslang", "glslang-hlsl"):  # the build keeps its compiler under the second name
    phase = "glslang-version" if "--version" in args else "glslang-compile"
elif name in ("g++", "gcc"):
    kind = "cxx" if name == "g++" else "cc"
    phase = kind + ("-version" if "--version" in args else "-compile" if "-c" in args else "-link")
else:
    phase = name
with open(os.environ["FAKE_LOG"], "a") as f:
    f.write(phase + " " + " ".join(args) + "\n")
if os.environ.get("FAKE_FAIL") == phase:
    print("stand-in: told to fail at " + phase)
    sys.exit(7)
skip = os.environ.get("FAKE_NO_OUTPUT") == phase
if phase == "cmake-build":
    tree = args[args.index("--build") + 1]
    os.makedirs(os.path.join(tree, "StandAlone"), exist_ok=True)
    if not skip:
        shutil.copyfile(os.environ["FAKE_GLSLANG"], os.path.join(tree, "StandAlone", "glslang"))
elif phase in ("glslang-version", "cxx-version", "cc-version"):
    if not skip:
        print(name + " stand-in 1.0")
elif phase == "glslang-compile":
    if not skip:
        opt = [a for a in args if a.startswith("-DFFX_") and "_OPTION_A=" in a]
        shutil.copyfile(os.environ["FAKE_SPV_1" if opt and opt[0].endswith("=1") else "FAKE_SPV_0"], args[args.index("-o") + 1])
elif phase == "nm":
    print("                 U vkCreateInstance\n                 U _vkDestroyInstance\n                 U memcpy\n0000 T vkNotUndefined")
elif phase == "ar":
    open(args[1], "w").write("archive of %d objects\n" % (len(args) - 2))
elif phase == "dlltool":
    open(args[args.index("-l") + 1], "w").write("import library\n")
elif "-o" in args and not skip:
    open(args[args.index("-o") + 1], "w").write(phase + "\n")
'''


@pytest.fixture
def ground(tmp_path, monkeypatch):
    """A fetched synthetic kit, a stand-in vk_sdk folder and stand-in programs for both targets on PATH."""
    arch = tmp_path / "archives"
    entries = make_archives(arch)
    dest = tmp_path / "fsr"
    ident = ident_of(entries)
    fsr_sdk.fetch(dest, entries, ident, arch)
    vk = tmp_path / "vk"
    (vk / "src/glslang").mkdir(parents=True)
    (vk / "src/glslang/CMakeLists.txt").write_text("project(x)\n")
    (vk / "include/vulkan").mkdir(parents=True)
    (vk / "include/vulkan/vulkan.h").write_text("/* h */\n")
    fake = tmp_path / "fake.py"
    fake.write_text(FAKE.replace("{python}", sys.executable))
    fake.chmod(fake.stat().st_mode | stat.S_IXUSR)
    bin_dir = tmp_path / "bin"
    mingw = tmp_path / "mingw" / "usr" / "bin"
    bin_dir.mkdir()
    mingw.mkdir(parents=True)
    for n in ("cmake", "g++", "gcc", "ar", "nm", "glslang"):
        (bin_dir / n).symlink_to(fake)
    for n in ("g++", "gcc", "ar", "nm", "dlltool"):
        (mingw / f"x86_64-w64-mingw32-{n}").symlink_to(fake)
    (tmp_path / "spv0").write_bytes(spv(GOOD))
    (tmp_path / "spv1").write_bytes(spv(GOOD + [("srv", "r_extra", 2, 1)]))
    monkeypatch.setenv("PATH", f"{bin_dir}{os.pathsep}{os.environ['PATH']}")
    for k in ("CXX", "CC", "FAKE_FAIL", "FAKE_NO_OUTPUT"):
        monkeypatch.delenv(k, raising=False)
    monkeypatch.setenv("MML_MINGW", str(tmp_path / "mingw"))
    monkeypatch.setenv("FAKE_LOG", str(tmp_path / "log"))
    monkeypatch.setenv("FAKE_GLSLANG", str(bin_dir / "glslang"))
    monkeypatch.setenv("FAKE_SPV_0", str(tmp_path / "spv0"))
    monkeypatch.setenv("FAKE_SPV_1", str(tmp_path / "spv1"))
    monkeypatch.setattr(fsr_sdk.ctypes.util, "find_library", lambda name: "libvulkan.so.1")
    out = Ground((dest, vk, tmp_path))
    out.entries, out.ident, out.arch = entries, ident, arch
    return out


def log_of(tmp):
    return (tmp / "log").read_text().splitlines()


# ---------------------------------------------------------------------------------------------- the real lock and folder

def test_lock_pins_the_fsr_entries_and_fetch_py_skips_them():
    entries = fsr_sdk.lock_entries()
    assert set(entries) == {fsr_sdk.KIT, fsr_sdk.MINIZ}
    assert entries[fsr_sdk.KIT]["url"].startswith("https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/archive/")
    # the kit is pinned by a full commit id, not by a tag that could move
    assert len(entries[fsr_sdk.KIT]["url"].rsplit("/", 1)[1].split(".")[0]) == 40
    # tools/fetch.py installs into bin/ (inside the checkout) and leaves an `optional` group it does not know alone
    lock = json.loads((ROOT / "tools/tools.lock").read_text())["tools"]
    assert all(t.get("optional") == "fsr" for t in lock if t["name"] in entries)


def test_folder_is_outside_the_checkout(tmp_path):
    assert fsr_sdk.sdk_dir("abc", env={"XDG_CACHE_HOME": str(tmp_path)}) == tmp_path / "mml1" / "fsr-sdk" / "abc"
    assert fsr_sdk.sdk_dir("abc", env={"HOME": str(tmp_path)}) == tmp_path / ".cache" / "mml1" / "fsr-sdk" / "abc"
    assert fsr_sdk.sdk_dir("abc", env={"MML_FSR_SDK": str(tmp_path / "x")}) == tmp_path / "x"
    for inside in (ROOT / "bin" / "fsr", ROOT / "build" / "fsr", ROOT):
        with pytest.raises(fsr_sdk.Problem, match="outside the checkout") as e:
            fsr_sdk.sdk_dir("abc", env={"MML_FSR_SDK": str(inside)})
        assert e.value.code == 2
    with pytest.raises(fsr_sdk.Problem, match="absolute"):
        fsr_sdk.sdk_dir("abc", env={"MML_FSR_SDK": "relative/fsr"})


def test_nothing_of_the_kit_is_in_the_tree():
    """tools/pc/fsr/ holds only this project's files: each names the project's tool, none carries AMD's notice."""
    files = sorted(p for p in fsr_sdk.SHIMS.iterdir() if p.is_file())
    assert [p.name for p in files] == ["fsrtest.cpp", "mml_ffx_provider_external.h", "mml_ffx_providers.cpp", "mml_ffx_shim.h"]
    for p in files:
        assert "Advanced Micro Devices" not in p.read_text()


# ---------------------------------------------------------------------------------------------- (a) identity

def key_inputs(tmp_path):
    entries = {n: {"url": f"https://example.invalid/{n}", "sha256": "1" * 64} for n in (fsr_sdk.KIT, fsr_sdk.MINIZ)}
    vk = {n: {"url": f"https://example.invalid/{n}", "sha256": "2" * 64} for n in (vk_sdk.HEADERS, vk_sdk.GLSLANG)}
    own = {"fsr_sdk.py": "3" * 64, "mml_ffx_shim.h": "4" * 64, "fsrtest.cpp": "5" * 64}
    return entries, vk, own


@pytest.mark.parametrize("group,name,field", [
    (0, fsr_sdk.KIT, "sha256"), (0, fsr_sdk.KIT, "url"), (0, fsr_sdk.MINIZ, "sha256"), (0, fsr_sdk.MINIZ, "url"),
    (1, vk_sdk.HEADERS, "sha256"), (1, vk_sdk.HEADERS, "url"), (1, vk_sdk.GLSLANG, "sha256"), (1, vk_sdk.GLSLANG, "url"),
    (2, "fsr_sdk.py", None), (2, "mml_ffx_shim.h", None), (2, "fsrtest.cpp", None)])
def test_key_changes_with_each_input(tmp_path, group, name, field):
    inputs = key_inputs(tmp_path)
    whole = fsr_sdk.identity(*inputs)
    before = whole["key"]
    assert whole == fsr_sdk.identity(*key_inputs(tmp_path)) and len(before) == 16
    assert whole == json.loads(json.dumps(whole))  # a record gives it back as it was
    if field is None:
        inputs[group][name] = "9" * 64
    else:
        inputs[group][name][field] += "9"
    changed = fsr_sdk.identity(*inputs)
    assert changed["key"] != before and not fsr_sdk.same_identity({"identity": changed}, whole)


def test_key_changes_with_a_new_or_renamed_own_file(tmp_path):
    entries, vk, own = key_inputs(tmp_path)
    before = fsr_sdk.identity(entries, vk, own)["key"]
    assert fsr_sdk.identity(entries, vk, {**own, "new.h": "6" * 64})["key"] != before
    renamed = {("other.h" if k == "mml_ffx_shim.h" else k): v for k, v in own.items()}
    assert fsr_sdk.identity(entries, vk, renamed)["key"] != before


def test_own_files_reads_the_script_and_every_shim(tmp_path):
    shims = tmp_path / "shims"
    shims.mkdir()
    script = tmp_path / "tool.py"
    script.write_text("x = 1\n")
    (shims / "a.h").write_text("a\n")
    (shims / "b.cpp").write_text("b\n")
    own = fsr_sdk.own_files(shims, script)
    assert own == {"tool.py": hashlib.sha256(b"x = 1\n").hexdigest(), "a.h": hashlib.sha256(b"a\n").hexdigest(),
                   "b.cpp": hashlib.sha256(b"b\n").hexdigest()}
    for path, text in ((script, "x = 2\n"), (shims / "a.h", "a2\n"), (shims / "b.cpp", "b2\n")):
        path.write_text(text)
        changed = fsr_sdk.own_files(shims, script)
        assert changed != own
        own = changed
    # the real ones: the key of this checkout covers the script and the four files of tools/pc/fsr/
    assert set(fsr_sdk.own_files()) == {"fsr_sdk.py", "fsrtest.cpp", "mml_ffx_provider_external.h", "mml_ffx_providers.cpp", "mml_ffx_shim.h"}
    empty = tmp_path / "empty"
    empty.mkdir()
    with pytest.raises(fsr_sdk.Problem, match="no shim files"):
        fsr_sdk.own_files(empty, script)


SETTINGS = [
    ("SHADER_DEFINES", ("FFX_GPU=1", "FFX_HLSL=1", "FFX_HLSL_SM=60", "FFX_HALF=1")),
    ("SHIFTS", {"texture": 0, "UAV": 100, "cbuffer": 200, "sampler": 321}),
    ("GLSLANG_OPTIONS", dict(fsr_sdk.GLSLANG_OPTIONS, ENABLE_OPT="ON")),
    ("VARIANTS", ("wave64", "16bit")),
    ("UPSCALERS", fsr_sdk.UPSCALERS[:1]),
    ("MAX_OPTIONS", 11),
    ("KIT_PREFIXES", fsr_sdk.KIT_PREFIXES[:2]),
    ("KIT_FILES", ()),
    ("LIB_NAME", "libother.a"),
    ("EDITS", fsr_sdk.EDITS[:2]),
    ("EDITS", (fsr_sdk.EDITS[0], (*fsr_sdk.EDITS[1][:2], fsr_sdk.EDITS[1][2].replace("256", "512"), fsr_sdk.EDITS[1][3]), fsr_sdk.EDITS[2])),
]


@pytest.mark.parametrize("name,value", SETTINGS, ids=[f"{n}-{i}" for i, (n, _) in enumerate(SETTINGS)])
def test_identity_changes_with_each_setting(tmp_path, monkeypatch, name, value):
    before = fsr_sdk.identity(*key_inputs(tmp_path))
    monkeypatch.setattr(fsr_sdk, name, value)
    after = fsr_sdk.identity(*key_inputs(tmp_path))
    assert after != before and after["key"] != before["key"] and after["settings"] != before["settings"]


def test_identity_changes_with_the_shader_compiler_command_and_the_compile_flags(tmp_path, monkeypatch):
    before = fsr_sdk.identity(*key_inputs(tmp_path))
    real = fsr_sdk.glslang_command
    monkeypatch.setattr(fsr_sdk, "glslang_command", lambda *a: [*real(*a), "--extra"])
    assert fsr_sdk.identity(*key_inputs(tmp_path))["key"] != before["key"]
    monkeypatch.setattr(fsr_sdk, "glslang_command", real)
    flags = fsr_sdk.compile_flags
    monkeypatch.setattr(fsr_sdk, "compile_flags", lambda d, v, t: (flags(d, v, t)[0], [*flags(d, v, t)[1], "-O3"] if t == "windows" else flags(d, v, t)[1]))
    assert fsr_sdk.identity(*key_inputs(tmp_path))["key"] != before["key"]


def test_identity_does_not_hold_where_the_checkout_or_the_folder_lies(tmp_path):
    before = fsr_sdk.identity(*key_inputs(tmp_path))
    assert str(ROOT) not in json.dumps(before) and str(tmp_path) not in json.dumps(before)


def test_same_identity_is_exact():
    ident = fsr_sdk.identity(*key_inputs(None))
    assert fsr_sdk.same_identity({"identity": json.loads(json.dumps(ident))}, ident)
    for record in (None, [], "x", {}, {"identity": None}, {"identity": ident["key"]}, {"identity": {"key": ident["key"]}},
                   {"identity": {**ident, "extra": 1}}, {"identity": {k: v for k, v in ident.items() if k != "settings"}},
                   {"key": ident["key"]}):
        assert not fsr_sdk.same_identity(record, ident), record


RECORDS = ["fetched.json", "compiler.json", "shaders.json", "built-linux.json"]


def changed_identity(ground, monkeypatch, change):
    """The identity after one change of the build's inputs; a change of a setting is also made in the script."""
    entries, vk, own = ground.entries, VK_PINS, OWN
    if change == "script":
        own = {**OWN, "fsr_sdk.py": "9" * 64}
    elif change == "shim":
        own = {**OWN, "mml_ffx_shim.h": "9" * 64}
    elif change == "new shim":
        own = {**OWN, "mml_new.h": "9" * 64}
    elif change == "vulkan headers pin":
        vk = {**VK_PINS, vk_sdk.HEADERS: {**VK_PINS[vk_sdk.HEADERS], "sha256": "9" * 64}}
    elif change == "shader compiler pin":
        vk = {**VK_PINS, vk_sdk.GLSLANG: {**VK_PINS[vk_sdk.GLSLANG], "sha256": "9" * 64}}
    elif change == "kit pin":
        entries = {**entries, fsr_sdk.MINIZ: {**entries[fsr_sdk.MINIZ], "url": "https://other.invalid/miniz.tar.gz"}}
    elif change == "shader setting":
        monkeypatch.setattr(fsr_sdk, "SHADER_DEFINES", (*fsr_sdk.SHADER_DEFINES, "MML_NEW=1"))
    elif change == "compiler setting":
        monkeypatch.setattr(fsr_sdk, "GLSLANG_OPTIONS", dict(fsr_sdk.GLSLANG_OPTIONS, ENABLE_OPT="ON"))
    elif change == "edit":
        e = fsr_sdk.EDITS
        monkeypatch.setattr(fsr_sdk, "EDITS", (e[0], (e[1][0], e[1][1], e[1][2].replace("256", "512"), e[1][3]), e[2]))
    else:
        raise AssertionError(change)
    return entries, fsr_sdk.identity(entries, vk, own)


CHANGES = ["script", "shim", "new shim", "vulkan headers pin", "shader compiler pin", "kit pin", "shader setting", "compiler setting", "edit"]


@pytest.mark.parametrize("change", CHANGES)
def test_nothing_of_a_fixed_folder_stands_for_a_changed_identity(ground, monkeypatch, change):
    """The folder stays (MML_FSR_SDK) and only the script, a shim, a pin, a setting or an edit changes: every record is
    another identity's, `fetch --keep` would fetch again and `build` refuses the old kit without writing a record."""
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    fsr_sdk.build(dest, vk, ground.ident, "windows", 2)
    assert fsr_sdk.missing(dest, ground.ident, "linux") == [] and fsr_sdk.missing(dest, ground.ident, "windows") == []
    _, new = changed_identity(ground, monkeypatch, change)
    assert new != ground.ident and new["key"] != ground.ident["key"]
    for target in fsr_sdk.TARGETS:
        names = [*RECORDS[:3], f"built-{target}.json"]
        hints = ["fetch", "build", "build", "build"]
        assert fsr_sdk.missing(dest, new, target) == [f"{n} (written by `{h}`; of another script, shim set, edit, pin or setting)"
                                                      for n, h in zip(names, hints)]
    assert not fsr_sdk.is_fetched(dest, new)
    (tmp / "log").unlink()
    with pytest.raises(fsr_sdk.Problem, match="holds no fetched kit of this script") as e:
        fsr_sdk.build(dest, vk, new, "linux", 2)
    assert e.value.code == 2 and not (dest / "built-linux.json").exists() and not (tmp / "log").exists()  # no child ran
    assert json.loads((dest / "shaders.json").read_text())["identity"] == ground.ident  # the old record got no new identity


@pytest.mark.parametrize("change", CHANGES)
def test_a_changed_identity_under_a_fixed_folder_redoes_every_stage(ground, monkeypatch, change):
    """After the fetch of the new identity the old shader compiler, the old shaders and the old library are all still in
    the folder, whole, with their old records: none is taken. Each stage runs again and only then is the new record written."""
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    fsr_sdk.build(dest, vk, ground.ident, "windows", 2)
    entries, new = changed_identity(ground, monkeypatch, change)
    # the fetch step alone is redone in place: the generated files and the compiler of the old identity stay where they were
    record = json.loads((dest / "fetched.json").read_text())
    record["identity"] = new
    (dest / "fetched.json").write_text(json.dumps(record))
    assert fsr_sdk.is_fetched(dest, new)
    old = {n: (dest / n).read_text() for n in ("compiler.json", "shaders.json", "built-windows.json")}
    assert (dest / "bin/glslang-hlsl").is_file() and (dest / "gen/mml_fsr2_blobs.S").is_file()
    (tmp / "log").unlink()
    fsr_sdk.build(dest, vk, new, "linux", 2)
    phases = [ln.split()[0] for ln in log_of(tmp)]
    assert phases.count("cmake-configure") == 1 and phases.count("cmake-build") == 1  # the shader compiler again
    assert phases.count("glslang-compile") == 4  # every shader again
    assert phases.count("cxx-compile") == 9 and phases.count("ar") == 1  # the library and the test program again
    for name in RECORDS:
        assert json.loads((dest / name).read_text())["identity"] == new, name
    assert fsr_sdk.missing(dest, new, "linux") == []
    assert len(fsr_sdk.missing(dest, ground.ident, "linux")) == 4  # and the folder is no longer the old identity's
    # the other target's record is still the old identity's: it does not stand, and its own build makes it
    assert (dest / "built-windows.json").read_text() == old["built-windows.json"]
    assert fsr_sdk.missing(dest, new, "windows") == ["built-windows.json (written by `build`; of another script, shim set, edit, pin or setting)"]
    (tmp / "log").unlink()
    fsr_sdk.build(dest, vk, new, "windows", 2)
    phases = [ln.split()[0] for ln in log_of(tmp)]
    assert "cmake-build" not in phases and "glslang-compile" not in phases  # same identity: the second target reuses both
    assert fsr_sdk.missing(dest, new, "windows") == []


@pytest.mark.parametrize("stale", ["compiler.json", "shaders.json"])
def test_an_old_intermediate_put_back_gets_no_new_record(ground, monkeypatch, stale):
    """One intermediate record of the old identity (and its files) under otherwise new records: only that stage and the
    ones after it are redone; the old record is replaced, never kept under a new success record."""
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    old = (dest / stale).read_text()
    _, new = changed_identity(ground, monkeypatch, "script")
    for name in RECORDS[:3]:
        record = json.loads((dest / name).read_text())
        record["identity"] = new
        (dest / name).write_text(json.dumps(record))
    (dest / stale).write_text(old)
    (tmp / "log").unlink()
    fsr_sdk.build(dest, vk, new, "linux", 2)
    phases = [ln.split()[0] for ln in log_of(tmp)]
    assert phases.count("cmake-build") == (1 if stale == "compiler.json" else 0)
    assert phases.count("glslang-compile") == 4  # a new compiler means new shaders too
    assert json.loads((dest / stale).read_text())["identity"] == new and fsr_sdk.missing(dest, new, "linux") == []


def test_a_build_of_another_identity_or_target_is_not_reused(ground, monkeypatch):
    dest, vk, _ = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert fsr_sdk.missing(dest, ground.ident, "linux") == []
    _, two = changed_identity(ground, monkeypatch, "script")
    assert any(m.startswith("built-linux.json") and "of another script, shim set, edit, pin or setting" in m
               for m in fsr_sdk.missing(dest, two, "linux"))
    # the Windows target has its own record: the Linux one does not stand in for it
    assert fsr_sdk.missing(dest, ground.ident, "windows") == ["built-windows.json (written by `build`; missing or unreadable)"]
    (dest / "built-windows.json").write_text((dest / "built-linux.json").read_text())
    assert fsr_sdk.missing(dest, ground.ident, "windows") == ["built-windows.json (written by `build`; of another target)"]


def test_a_record_lost_during_the_build_leaves_no_built_record(ground, monkeypatch):
    dest, vk, _ = ground
    real = fsr_sdk.build_test

    def test_then_lose(*a):
        out = real(*a)
        (dest / "shaders.json").write_text("{}")
        return out
    monkeypatch.setattr(fsr_sdk, "build_test", test_then_lose)
    with pytest.raises(fsr_sdk.Problem, match="the folder changed under the build, nothing is recorded"):
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert not (dest / "built-linux.json").exists()


# ---------------------------------------------------------------------------------------------- lock (foreign syntax: JSON)

def lock_file(tmp_path, tools):
    p = tmp_path / "tools.lock"
    p.write_text(tools if isinstance(tools, str) else json.dumps({"tools": tools}))
    return p


def test_lock_entries_accepts_the_object_form(tmp_path):
    tools = [{"name": fsr_sdk.KIT, "optional": "fsr", "url": "u", "sha256": "a" * 64},
             {"name": fsr_sdk.MINIZ, "optional": "fsr", "url": "u", "sha256": "b" * 64},
             {"name": "other", "url": "u", "sha256": "c" * 64}]
    assert set(fsr_sdk.lock_entries(lock_file(tmp_path, tools))) == {fsr_sdk.KIT, fsr_sdk.MINIZ}


@pytest.mark.parametrize("tools,match", [
    ("{not json", "cannot be read"),
    ("[]", "cannot be read"),
    ('{"tools": [3]}', "cannot be read"),
    ([{"name": "fidelityfx-sdk", "optional": "fsr", "url": "u", "sha256": "a" * 64}], "no 'miniz-src' entry"),
    ([{"name": "fidelityfx-sdk", "optional": "vk", "url": "u", "sha256": "a" * 64},
      {"name": "miniz-src", "optional": "fsr", "url": "u", "sha256": "b" * 64}], "no 'fidelityfx-sdk' entry"),
    ([{"name": "fidelityfx-sdk", "optional": "fsr", "url": "u", "sha256": "A" * 64},
      {"name": "miniz-src", "optional": "fsr", "url": "u", "sha256": "b" * 64}], "not pinned by sha256"),
    ([{"name": "fidelityfx-sdk", "optional": "fsr", "url": "u"},
      {"name": "miniz-src", "optional": "fsr", "url": "u", "sha256": "b" * 64}], "not pinned by sha256"),
])
def test_lock_entries_refuses_other_forms(tmp_path, tools, match):
    with pytest.raises(fsr_sdk.Problem, match=match) as e:
        fsr_sdk.lock_entries(lock_file(tmp_path, tools))
    assert e.value.code == 2


def test_lock_entries_refuses_a_missing_lock(tmp_path):
    with pytest.raises(fsr_sdk.Problem, match="cannot be read"):
        fsr_sdk.lock_entries(tmp_path / "none.lock")


# ---------------------------------------------------------------------------------------------- licence list (foreign syntax)

def test_mit_list_accepts_the_kit_form():
    files, notice = fsr_sdk.mit_list(license_md(["Kits/FidelityFX/api/a.h", "Kits/FidelityFX/upscalers/b.cpp"]))
    assert files == {"Kits/FidelityFX/api/a.h", "Kits/FidelityFX/upscalers/b.cpp"}
    assert notice.startswith("Copyright (c) 2099 Nobody") and "Binary form only" not in notice


def test_mit_list_accepts_blank_lines_and_indented_items():
    text = "These source files\n\n  - `a\\b.h`\n\n\n- `c.cpp`\nare subject to the following license:\n" + MIT
    assert fsr_sdk.mit_list(text)[0] == {"a/b.h", "c.cpp"}


@pytest.mark.parametrize("text,match", [
    ("no list here\n" + MIT, "has no `These source files`"),
    ("These source files\n- `a.h`\n" + MIT, "has no `These source files`"),
    ("are subject to the following license:\n- `a.h`\nThese source files\n" + MIT, "has no `These source files`"),
    ("These source files\n- `a.h`\nand also everything else\nare subject to the following license:\n" + MIT, "not a list item"),
    ("These source files\n* `a.h`\nare subject to the following license:\n" + MIT, "not a list item"),
    ("These source files\n- a.h\nare subject to the following license:\n" + MIT, "not a list item"),
    ("These source files\n- `Kits/a.h`\nare subject to the following license:\n" + MIT, "not a list item"),
    ("These source files\n- `Kits\\..\\a.h`\nare subject to the following license:\n" + MIT, "not a list item"),
    ("These source files\n- `a.h` and `b.h`\nare subject to the following license:\n" + MIT, "not a list item"),
    ("These source files\n\nare subject to the following license:\n" + MIT, "lists no file"),
    ("These source files\n- `a.h`\nare subject to the following license:\nAll rights reserved.\n", "not the MIT text"),
    ("These source files\n- `a.h`\nare subject to the following license:\n" + MIT + "\nNo reverse engineering.\n", "binary-only clause"),
])
def test_mit_list_refuses_other_forms(text, match):
    with pytest.raises(fsr_sdk.Problem, match=match) as e:
        fsr_sdk.mit_list(text)
    assert e.value.code == 1


# ---------------------------------------------------------------------------------------------- fetch: (b) fail closed

def test_fetch_keeps_only_the_listed_parts_and_applies_the_three_edits(ground):
    dest, _, _ = ground
    src = dest / "src/kit"
    kept = sorted(p.relative_to(src).as_posix() for p in src.rglob("*") if p.is_file())
    assert kept == sorted([*KIT_FILES, "docs/license.md"])  # of framegeneration/ only the one named file, no README
    provider = (src / K / "api/internal/ffx_provider.h").read_text()
    assert provider.count('#include "mml_ffx_provider_external.h"') == 1
    assert provider.index("mml_ffx_provider_external.h") < provider.index("struct InternalContextHeader")
    types = (src / K / "api/internal/ffx_internal_types.h").read_text()
    assert "(1024 * 256)" in types and types.count("#define FFX_SDK_DEFAULT_CONTEXT_SIZE") == 1
    vk = (src / K / "backend/vk/ffx_vk.cpp").read_text()
    assert vk.count("/* mml: no memory type the host cannot see") == 1 and vk.count("return bestCandidate;") == 2
    assert vk.index("continue;") < vk.index("/* mml:") < vk.rindex("return bestCandidate;")  # after the kit's loop, before its return
    assert (dest / "licenses/FidelityFX-SDK/MIT.txt").read_text() == MIT
    assert (dest / "licenses/FidelityFX-SDK/license.md").read_text() == license_md(sorted(KIT_FILES))
    assert (dest / "licenses/miniz/LICENSE").read_text() == "MIT (miniz)\n"
    assert sorted(p.name for p in (dest / "src/miniz").iterdir()) == ["LICENSE", "miniz.c", "miniz.h", "miniz_tdef.c", "miniz_tinfl.c"]
    record = json.loads((dest / "fetched.json").read_text())
    assert record["kit_files"] == len(KIT_FILES) and record["mit_listed"] == len(KIT_FILES)


def refetch(tmp_path, **kw):
    arch = tmp_path / "arch2"
    entries = make_archives(arch, **kw)
    dest = tmp_path / "dest2"
    return dest, entries, arch


def test_fetch_refuses_a_file_that_is_not_on_the_mit_list(tmp_path):
    listed = sorted(set(KIT_FILES) - {f"{K}/backend/vk/ffx_vk.cpp"})
    dest, entries, arch = refetch(tmp_path, doc=license_md(listed))
    with pytest.raises(fsr_sdk.Problem, match="1 file.s. of the parts this build uses are not on the kit's MIT list") as e:
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert "ffx_vk.cpp" in str(e.value) and e.value.code == 1
    assert not (dest / "src/kit").exists() and not (dest / "fetched.json").exists() and not (dest / "licenses").exists()


def test_fetch_refuses_an_archive_with_another_checksum(tmp_path):
    dest, entries, arch = refetch(tmp_path)
    entries[fsr_sdk.KIT]["sha256"] = "0" * 64
    with pytest.raises(fsr_sdk.Problem, match="no file in .* has sha256 0000"):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert not (dest / "fetched.json").exists()


def test_fetch_refuses_a_missing_archive(tmp_path):
    dest, entries, arch = refetch(tmp_path)
    (arch / "miniz.tar.gz").unlink()
    with pytest.raises(fsr_sdk.Problem, match="miniz-src: no file in"):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert not (dest / "fetched.json").exists()


def test_fetch_refuses_a_kit_without_its_licence_file_or_backend(tmp_path):
    arch = tmp_path / "a"
    arch.mkdir()
    entries = make_archives(arch)
    sha = tar_gz(arch / "kit.tar.gz", "x", KIT_FILES)
    entries[fsr_sdk.KIT]["sha256"] = sha
    with pytest.raises(fsr_sdk.Problem, match="holds no docs/license.md"):
        fsr_sdk.fetch(tmp_path / "d", entries, ident_of(entries), arch)
    files = {k: v for k, v in KIT_FILES.items() if not k.endswith("ffx_vk.cpp")}
    dest, entries, arch = refetch(tmp_path, kit_files=files)
    with pytest.raises(fsr_sdk.Problem, match="holds no Kits/FidelityFX/backend/vk/ffx_vk.cpp"):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert not (dest / "fetched.json").exists()


def test_the_one_file_kept_from_outside_the_three_parts_is_named_exactly():
    assert fsr_sdk.KIT_FILES == (FI_RESOURCES,)
    assert not FI_RESOURCES.startswith(fsr_sdk.KIT_PREFIXES)


def test_fetch_refuses_a_kit_without_the_single_file_kept_from_outside(tmp_path):
    files = {k: v for k, v in KIT_FILES.items() if k != FI_RESOURCES}
    dest, entries, arch = refetch(tmp_path, kit_files=files)
    with pytest.raises(fsr_sdk.Problem, match="holds no .*ffx_frameinterpolation_resources.h"):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert not (dest / "fetched.json").exists()


def test_fetch_refuses_the_single_file_from_outside_when_it_is_not_on_the_mit_list(tmp_path):
    dest, entries, arch = refetch(tmp_path, doc=license_md(sorted(set(KIT_FILES) - {FI_RESOURCES})))
    with pytest.raises(fsr_sdk.Problem, match="1 file.s. of the parts this build uses are not on the kit's MIT list") as e:
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert "ffx_frameinterpolation_resources.h" in str(e.value)
    assert not (dest / "src/kit").exists() and not (dest / "fetched.json").exists()


@pytest.mark.parametrize("path,text,match", [
    (f"{K}/api/internal/ffx_provider.h", "#pragma once\n", "edit 1 .*holds the expected text 0 times"),
    (f"{K}/api/internal/ffx_provider.h", "struct InternalContextHeader\n;\nstruct InternalContextHeader\n{};\n", "edit 1 .*2 times"),
    (f"{K}/api/internal/ffx_internal_types.h", "#define FFX_SDK_DEFAULT_CONTEXT_SIZE (1024 * 512)\n", "edit 2 .*0 times"),
    (f"{K}/api/internal/ffx_internal_types.h",
     "#define FFX_SDK_DEFAULT_CONTEXT_SIZE (1024 * 128)\n#define FFX_SDK_DEFAULT_CONTEXT_SIZE (1024 * 128)\n", "edit 2 .*2 times"),
    (f"{K}/backend/vk/ffx_vk.cpp", "int vk;\n", "edit 3 .*0 times"),
    (f"{K}/backend/vk/ffx_vk.cpp", VK_CPP + VK_CPP, "edit 3 .*2 times"),
    (f"{K}/upscalers/fsr3/internal/ffx_fsr2.cpp", dispatcher("fsr2", 7, 7, 4, 6), "fpRegisterResource expected 8, found 7"),
    (f"{K}/upscalers/fsr3/internal/ffx_fsr3upscaler.cpp", dispatcher("fsr3upscaler", 12, 10, 4, 9), "fpStageConstantBufferDataFunc expected 3, found 4"),
    (f"{K}/backend/vk/ffx_vk.cpp", VK_CPP.replace("endMarkerVK", "other"), "job result: .*0 times"),
])
def test_fetch_refuses_a_kit_whose_edit_anchor_is_not_there_once(tmp_path, path, text, match):
    dest, entries, arch = refetch(tmp_path, kit_files={**KIT_FILES, path: text})
    with pytest.raises(fsr_sdk.Problem, match=match):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert not (dest / "fetched.json").exists()


def test_fetch_refuses_a_kit_without_the_file_to_edit(tmp_path):
    files = {k: v for k, v in KIT_FILES.items() if not k.endswith("ffx_provider.h")}
    dest, entries, arch = refetch(tmp_path, kit_files=files)
    with pytest.raises(fsr_sdk.Problem, match="edit 1 .*cannot be read"):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)


def test_fetch_refuses_miniz_without_its_licence(tmp_path):
    dest, entries, arch = refetch(tmp_path, miniz={k: v for k, v in MINIZ_FILES.items() if k != "LICENSE"})
    with pytest.raises(fsr_sdk.Problem, match="holds no miniz.c or no LICENSE"):
        fsr_sdk.fetch(dest, entries, ident_of(entries), arch)
    assert not (dest / "fetched.json").exists()


def test_a_second_fetch_drops_the_records_of_the_first_build(ground):
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert fsr_sdk.missing(dest, ground.ident, "linux") == []
    fsr_sdk.fetch(dest, ground.entries, ground.ident, ground.arch)
    lacks = fsr_sdk.missing(dest, ground.ident, "linux")
    assert any("shaders.json" in m for m in lacks) and any("built-linux.json" in m for m in lacks)
    assert not (dest / "lib").exists() and not (dest / "gen").exists()


# ---------------------------------------------------------------------------------------------- SPIR-V (foreign syntax)

def test_reflect_reads_each_accepted_resource_form():
    r = fsr_sdk.reflect(spv(GOOD))
    assert r == {"entry": "CS", "cb": [("cbA", 200, 1, 0)], "srv": [("r_in", 0, 1, 0), ("r_mips", 1, 4, 0)],
                 "uav": [("rw_out", 100, 1, 0)], "sampler": [("s_Point", 320, 1, 0), ("s_Linear", 321, 1, 0)]}


def test_reflect_takes_a_constant_buffer_name_from_its_struct():
    # the HLSL front end names the struct type, not the variable
    assert fsr_sdk.reflect(spv([("cb_unnamed_var", "cbFSR", 200, 1)]))["cb"] == [("cbFSR", 200, 1, 0)]


def test_reflect_accepts_a_module_without_resources():
    assert fsr_sdk.reflect(spv([])) == {"entry": "CS", "cb": [], "srv": [], "uav": [], "sampler": []}


def test_reflect_leaves_out_a_resource_the_entry_point_does_not_reach():
    # FSR 3.1's reactive-mask pass declares rw_output_autocomposition and never uses it; the kit's table has no such name
    r = fsr_sdk.reflect(spv(GOOD + [("uav", "rw_unused", 101, 1)], unused=("rw_unused", "s_Point")))
    assert r["uav"] == [("rw_out", 100, 1, 0)] and r["sampler"] == [("s_Linear", 321, 1, 0)]
    # used only by a function nobody calls: left out; by a function the entry calls through another: listed
    two = [("uav", "rw_a", 100, 1), ("uav", "rw_b", 101, 1)]
    dead = lambda ids: body(ins(61, 8, 90, ids["rw_a"])) + body(ins(62, ids["rw_b"], 91), fn=40)
    assert fsr_sdk.reflect(spv(two, code=dead))["uav"] == [("rw_a", 100, 1, 0)]
    deep = lambda ids: (body(ins(fsr_sdk.OP_FUNCTION_CALL, 8, 90, 40)) + body(ins(fsr_sdk.OP_FUNCTION_CALL, 8, 91, 41), fn=40)
                        + body(ins(62, ids["rw_b"], 92), fn=41))
    assert fsr_sdk.reflect(spv(two, code=deep))["uav"] == [("rw_b", 101, 1, 0)]


@pytest.mark.parametrize("op,words", [(60, (8, 90, None, 91, 92)), (61, (8, 90, None)), (62, (None, 90)), (63, (None, 90)),
                                      (63, (90, None)), (65, (8, 90, None, 91)), (66, (8, 90, None, 91)), (68, (8, 90, None, 0)),
                                      (83, (8, 90, None)), (fsr_sdk.OP_FUNCTION_CALL, (8, 90, 40, 91, None))])
def test_reflect_counts_each_instruction_that_takes_a_variable(op, words):
    def code(ids):
        callee = body(fn=40) if op == fsr_sdk.OP_FUNCTION_CALL else []
        return body(ins(op, *(ids["rw_a"] if x is None else x for x in words))) + callee
    assert fsr_sdk.reflect(spv([("uav", "rw_a", 100, 1)], code=code))["uav"] == [("rw_a", 100, 1, 0)]


def test_reflect_does_not_count_an_id_in_another_operand_or_instruction():
    # the variable's id as a literal of an instruction that takes no variable (OpCompositeExtract's index), as OpLoad's
    # result type and outside any function: not a use
    code = lambda ids: ins(61, 8, 93, ids["rw_a"]) + body(ins(81, 8, 90, 91, ids["rw_a"]), ins(61, ids["rw_a"], 92, 94))
    assert fsr_sdk.reflect(spv([("uav", "rw_a", 100, 1)], code=code))["uav"] == []


@pytest.mark.parametrize("data,match", [
    (spv(GOOD, code=lambda ids: []), "the entry point's function is not in the module"),
    (spv(GOOD, code=lambda ids: body(fn=40)), "the entry point's function is not in the module"),
    (spv(GOOD, code=lambda ids: body()[:-1]), "function 1 never ends"),
    (spv(GOOD, code=lambda ids: body(ins(fsr_sdk.OP_FUNCTION, 2, 40, 0, 3))), "a function starts inside function 1"),
    (spv(GOOD, code=lambda ids: body() + ins(fsr_sdk.OP_FUNCTION_END)), "a function ends outside a function"),
    (spv(GOOD, code=lambda ids: body(ins(fsr_sdk.OP_FUNCTION_CALL, 8, 90, 77))), "a call of function 77, which is not in the module"),
    (spv([("combined", "tex", 0, 1)], unused=("tex",)), "of a kind this build does not handle"),
    (b"", "not a SPIR-V module"),
    (spv(GOOD)[:-2], "not a SPIR-V module"),
    (spv(GOOD, order=">"), "not a little-endian SPIR-V module"),
    (spv(GOOD, magic=0x12345678), "not a little-endian SPIR-V module"),
    (spv(GOOD)[:-8], "is cut or has no length"),
    (spv(GOOD) + b"\0\0\0\0", "is cut or has no length"),
    (spv(GOOD, entries=()), "0 entry points"),
    (spv(GOOD, entries=("CS", "Other")), "2 entry points"),
    (spv([("combined", "tex", 0, 1)]), "of a kind this build does not handle"),
    (spv([("buffer", "buf", 0, 1)]), "of a kind this build does not handle"),
    (spv([("srv", None, 0, 1)]), "has no name or no binding"),
    (spv([("srv", "r_in", None, 1)]), "has no name or no binding"),
    (spv([("srv", "r_a", 3, 1), ("srv", "r_b", 3, 1)]), "two srv resources share a binding"),
])
def test_reflect_refuses_other_forms(data, match):
    with pytest.raises(fsr_sdk.Problem, match=match) as e:
        fsr_sdk.reflect(data)
    assert e.value.code == 1


def test_reflect_refuses_an_array_whose_length_is_not_a_constant():
    words = list(struct.unpack("<5I", spv([])[:20])) + ins(fsr_sdk.OP_ENTRY, 5, 1, *text_words("CS"))
    words += ins(fsr_sdk.OP_TYPE_SAMPLER, 20) + ins(fsr_sdk.OP_TYPE_ARRAY, 21, 20, 99) + ins(fsr_sdk.OP_TYPE_POINTER, 22, 0, 21)
    words += ins(fsr_sdk.OP_VARIABLE, 22, 23, 0) + body()
    with pytest.raises(fsr_sdk.Problem, match="array length is not a plain constant"):
        fsr_sdk.reflect(struct.pack(f"<{len(words)}I", *words))


def test_c_string_refuses_a_name_that_would_break_the_table():
    assert fsr_sdk.c_string("r_input_color") == '"r_input_color"'
    for bad in ('a"b', "a\\b", "a\nb", "caf\u00e9"):
        with pytest.raises(fsr_sdk.Problem, match="cannot go into a C string"):
            fsr_sdk.c_string(bad)


# ---------------------------------------------------------------------------------------------- the blob file (foreign syntax: C)

def blob_kit(tmp_path, text):
    d = tmp_path / "src/kit" / K / "upscalers/fsr3/internal"
    d.mkdir(parents=True)
    (d / "blobs.cpp").write_text(text)
    return tmp_path


def test_upscaler_passes_reads_passes_and_options(ground):
    dest, _, _ = ground
    assert fsr_sdk.upscaler_passes(dest, "ffx_fsr3upscaler_shaderblobs.cpp") == (
        ["ffx_fsr3upscaler_one_pass"], ["FFX_FSR3UPSCALER_OPTION_A", "FFX_FSR3UPSCALER_OPTION_B"])
    assert fsr_sdk.upscaler_passes(dest, "ffx_fsr2_shaderblobs.cpp") == (["ffx_fsr2_two_pass"], ["FFX_FSR2_OPTION_A"])


ALL4 = "".join(f"#include <ffx_x_p{v}_permutations.h>\n" for v in ("", "_wave64", "_16bit", "_wave64_16bit"))


@pytest.mark.parametrize("text,match", [
    ("#include <ffx_x_p_permutations.h>\nkey.FFX_X_OPTION_A = 1;\n", "has no wave64/16bit/wave64_16bit table include"),
    (ALL4 + "#include <ffx_x_p_permutations.h>\nkey.FFX_X_OPTION_A = 1;\n", "table includes do not form"),
    (ALL4, "1 passes and 0 permutation options"),
    ("key.FFX_X_OPTION_A = 1;\n", "0 passes and 1 permutation options"),
    (ALL4 + "".join(f"key.FFX_X_OPTION_{n} = 1;\n" for n in range(13)), "1 passes and 13 permutation options"),
])
def test_upscaler_passes_refuses_another_layout(tmp_path, text, match):
    with pytest.raises(fsr_sdk.Problem, match=match):
        fsr_sdk.upscaler_passes(blob_kit(tmp_path, text), "blobs.cpp")


def test_upscaler_passes_refuses_a_missing_blob_file(tmp_path):
    with pytest.raises(fsr_sdk.Problem, match="cannot be read") as e:
        fsr_sdk.upscaler_passes(tmp_path, "blobs.cpp")
    assert e.value.code == 2


def test_used_options_follows_includes_and_counts_all_when_one_is_missing(tmp_path):
    (tmp_path / "inc").mkdir()
    (tmp_path / "inc/deep.h").write_text("#if FFX_X_OPTION_B\n#endif\n")
    (tmp_path / "near.h").write_text('#include "deep.h"\n')
    src = tmp_path / "p.hlsl"
    src.write_text('#include "near.h"\n// FFX_X_OPTION_A and FFX_X_OPTION_AB\n')
    options = ["FFX_X_OPTION_A", "FFX_X_OPTION_B", "FFX_X_OPTION_C"]
    assert fsr_sdk.used_options(src, options, [tmp_path / "inc"]) == ["FFX_X_OPTION_A", "FFX_X_OPTION_B"]
    # the include cannot be found: every option counts (never fewer permutations than the compiler would see)
    assert fsr_sdk.used_options(src, options, []) == options
    assert fsr_sdk.used_options(tmp_path / "none.hlsl", options, []) == options


# ---------------------------------------------------------------------------------------------- build: the whole chain

def test_build_writes_tables_library_and_test_for_linux(ground):
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    log = log_of(tmp)
    phases = [ln.split()[0] for ln in log]
    # option B is not named by the pass: 2 compiles for 4 key values; fsr2: 2 compiles for 2
    assert phases.count("glslang-compile") == 4
    one = (dest / "gen/ffx_fsr3upscaler_one_pass_permutations.h").read_text()
    assert "uint32_t FFX_FSR3UPSCALER_OPTION_A : 1;" in one and "uint32_t FFX_FSR3UPSCALER_OPTION_B : 1;" in one
    assert "g_ffx_fsr3upscaler_one_pass_IndirectionTable[] = { 0, 1, 0, 1 };" in one
    assert '{ "r_in", "r_mips", "r_extra" }' in one and "{ 0, 1, 2 }" in one and "{ 1, 4, 1 }" in one and '{ "s_Point", "s_Linear" }' in one
    alias = (dest / "gen/ffx_fsr2_two_pass_wave64_16bit_permutations.h").read_text()
    assert "g_ffx_fsr2_two_pass_wave64_16bit_PermutationInfo = g_ffx_fsr2_two_pass_PermutationInfo;" in alias
    blobs = (dest / "gen/mml_fsr2_blobs.S").read_text()
    assert blobs.count(".incbin") == 2 and "g_ffx_fsr2_two_pass_blob_1:" in blobs
    record = json.loads((dest / "shaders.json").read_text())
    assert record["passes"]["ffx_fsr3upscaler_one_pass"]["options_used"] == ["FFX_FSR3UPSCALER_OPTION_A"]
    assert [b["size"] for b in record["passes"]["ffx_fsr2_two_pass"]["blobs"]] == [len(spv(GOOD)), len(spv(GOOD + [("srv", "r_extra", 2, 1)]))]
    # 8 C++ files (7 of the kit, our provider table), 3 of miniz, 2 blob files; the shim is force-included in C++ only
    assert phases.count("cxx-compile") == 9 and phases.count("cc-compile") == 5
    kit_cxx = [ln for ln in log if ln.startswith("cxx-compile") and "ffx_vk.cpp" in ln][0]
    assert "-include" in kit_cxx and "mml_ffx_shim.h" in kit_cxx and "-D__declspec(x)=" in kit_cxx
    link = [ln for ln in log if ln.startswith("cxx-link")][0]
    assert "-l:libvulkan.so.1" in link and "libmml_ffx_fsr_vk.a" in link
    assert (dest / "lib/linux/libmml_ffx_fsr_vk.a").read_text() == "archive of 13 objects\n"
    assert fsr_sdk.missing(dest, ground.ident, "linux") == []
    # a second target reuses the shaders: no further shader compile
    fsr_sdk.build(dest, vk, ground.ident, "windows", 2)
    log = log_of(tmp)
    assert [ln.split()[0] for ln in log].count("glslang-compile") == 4
    deffile = (dest / "obj/windows/vulkan-1.def").read_text()
    assert deffile == "LIBRARY vulkan-1.dll\nEXPORTS\n    vkCreateInstance\n    vkDestroyInstance\n"
    win_link = [ln for ln in log if ln.startswith("cxx-link")][-1]
    assert "-static" in win_link and "libvulkan-1.a" in win_link and "fsrtest.exe" in win_link
    win_cxx = [ln for ln in log if ln.startswith("cxx-compile") and "ffx_vk.cpp" in ln][-1]
    assert "-D__declspec(x)=" not in win_cxx and "-DNOMINMAX" in win_cxx
    assert fsr_sdk.missing(dest, ground.ident, "windows") == [] and fsr_sdk.missing(dest, ground.ident, "linux") == []


# ---------------------------------------------------------------------------------------------- (c) exit status, per child

LINUX_CHILDREN = ["cmake-configure", "cmake-build", "glslang-version", "glslang-compile", "cxx-compile", "cc-compile", "ar", "cxx-link",
                  "cxx-version"]
WINDOWS_CHILDREN = ["cxx-compile", "cc-compile", "ar", "nm", "dlltool", "cxx-link", "cxx-version"]


@pytest.mark.parametrize("target,child", [("linux", c) for c in LINUX_CHILDREN] + [("windows", c) for c in WINDOWS_CHILDREN])
def test_a_failing_child_fails_the_build_and_leaves_no_record(ground, monkeypatch, target, child):
    dest, vk, tmp = ground
    if target == "windows":
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)  # the shader steps are proven by the linux cases
    monkeypatch.setenv("FAKE_FAIL", child)
    with pytest.raises(fsr_sdk.Problem, match="failed with 7") as e:
        fsr_sdk.build(dest, vk, ground.ident, target, 2)
    assert e.value.code == 1 and "told to fail at " + child in str(e.value)
    assert any(ln.split()[0] == child for ln in log_of(tmp))  # that child ran, and only its status made the difference
    assert not (dest / f"built-{target}.json").exists()
    assert fsr_sdk.missing(dest, ground.ident, target) != []
    monkeypatch.delenv("FAKE_FAIL")
    fsr_sdk.build(dest, vk, ground.ident, target, 2)
    assert fsr_sdk.missing(dest, ground.ident, target) == []


def test_every_child_of_a_build_is_in_the_per_child_lists(ground):
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert {ln.split()[0] for ln in log_of(tmp)} == set(LINUX_CHILDREN)
    (tmp / "log").unlink()
    fsr_sdk.build(dest, vk, ground.ident, "windows", 2)
    assert {ln.split()[0] for ln in log_of(tmp)} == set(WINDOWS_CHILDREN)


def test_all_failing_files_are_reported_at_once(ground, monkeypatch):
    dest, vk, _ = ground
    monkeypatch.setenv("FAKE_FAIL", "cxx-compile")
    with pytest.raises(fsr_sdk.Problem, match="8 of 13 files did not compile for linux"):
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)


def test_run_reports_status_missing_program_and_timeout(tmp_path, monkeypatch):
    assert fsr_sdk.run([sys.executable, "-c", "print('hello')"], "say", capture=True) == "hello\n"
    assert fsr_sdk.run([sys.executable, "-c", "print('hello')"], "say") is None
    with pytest.raises(fsr_sdk.Problem, match="step x: .* failed with 3\nlast words") as e:
        fsr_sdk.run([sys.executable, "-c", "import sys; print('last words'); sys.exit(3)"], "step x")
    assert e.value.code == 1
    with pytest.raises(fsr_sdk.Problem, match="step y: .*no-such-program not found") as e:
        fsr_sdk.run([tmp_path / "no-such-program"], "step y")
    assert e.value.code == 2
    plain = tmp_path / "plain.txt"
    plain.write_text("not a program\n")
    with pytest.raises(fsr_sdk.Problem, match="step z: .* could not start"):
        fsr_sdk.run([plain], "step z")
    monkeypatch.setattr(fsr_sdk, "CHILD_TIMEOUT", 0.2)
    with pytest.raises(fsr_sdk.Problem, match="step t: .* timed out after 0.2 s") as e:
        fsr_sdk.run([sys.executable, "-c", "import time; time.sleep(30)"], "step t")
    assert e.value.code == 1


# ---------------------------------------------------------------------------------------------- build: (b) fail closed

@pytest.mark.parametrize("child,match", [
    ("cmake-build", "the build left no StandAlone/glslang"),
    ("glslang-version", "`--version` printed nothing"),
    ("glslang-compile", "the compiler wrote no "),
    ("cxx-link", "no fsrtest was written"),
])
def test_a_child_that_exits_0_without_its_output_fails_the_build(ground, monkeypatch, child, match):
    dest, vk, _ = ground
    monkeypatch.setenv("FAKE_NO_OUTPUT", child)
    with pytest.raises(fsr_sdk.Problem, match=match):
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert not (dest / "built-linux.json").exists() and not (dest / "shaders.json").exists() or child == "cxx-link"


def test_a_shader_that_is_not_spirv_fails_the_build(ground, monkeypatch):
    dest, vk, tmp = ground
    (tmp / "spv1").write_bytes(b"this is an error message, not a module")
    with pytest.raises(fsr_sdk.Problem, match=r"shader ffx_\w+ \(ffx_\w+_1.spv\): not a SPIR-V module"):
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert not (dest / "shaders.json").exists() and not (dest / "built-linux.json").exists()


def test_build_refuses_a_folder_that_was_not_fetched(tmp_path, ground):
    _, vk, _ = ground
    with pytest.raises(fsr_sdk.Problem, match="holds no fetched kit") as e:
        fsr_sdk.build(tmp_path / "empty", vk, ground.ident, "linux", 2)
    assert e.value.code == 2


def test_build_refuses_a_vk_folder_without_compiler_source_or_headers(ground, tmp_path):
    dest, vk, _ = ground
    with pytest.raises(fsr_sdk.Problem, match="no shader compiler source .*make pc-vk-sdk") as e:
        fsr_sdk.build(dest, tmp_path / "no-vk", ground.ident, "linux", 2)
    assert e.value.code == 2
    (vk / "include/vulkan/vulkan.h").unlink()
    with pytest.raises(fsr_sdk.Problem, match="no Vulkan headers .*make pc-vk-sdk") as e:
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert e.value.code == 2 and not (dest / "built-linux.json").exists()


def test_build_refuses_a_missing_compiler_loader_or_target(ground, monkeypatch, tmp_path):
    dest, vk, _ = ground
    with pytest.raises(fsr_sdk.Problem, match="unknown target 'macos'") as e:
        fsr_sdk.toolchain("macos")
    assert e.value.code == 2
    monkeypatch.setenv("MML_MINGW", str(tmp_path / "no-mingw"))
    with pytest.raises(fsr_sdk.Problem, match="target windows: no .*x86_64-w64-mingw32-g\\+\\+") as e:
        fsr_sdk.build(dest, vk, ground.ident, "windows", 2)
    assert e.value.code == 2
    monkeypatch.setenv("CXX", str(tmp_path / "no-g++"))
    with pytest.raises(fsr_sdk.Problem, match="target linux: no .*no-g\\+\\+") as e:
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    monkeypatch.delenv("CXX")
    monkeypatch.setattr(fsr_sdk.ctypes.util, "find_library", lambda name: None)
    with pytest.raises(fsr_sdk.Problem, match="no Vulkan loader library") as e:
        fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert e.value.code == 2 and not (dest / "built-linux.json").exists()


def test_windows_link_refuses_objects_that_call_no_vulkan_function(ground, monkeypatch):
    dest, vk, _ = ground
    monkeypatch.setattr(fsr_sdk, "vulkan_symbols", lambda tc, objects: [])
    with pytest.raises(fsr_sdk.Problem, match="call no Vulkan function"):
        fsr_sdk.build(dest, vk, ground.ident, "windows", 2)
    assert not (dest / "built-windows.json").exists()


# ---------------------------------------------------------------------------------------------- (d) oracle and (f) states

def test_check_finds_a_library_or_test_program_changed_after_the_build(ground):
    """The expected checksums are the ones the build recorded, not ones read back from the files under check."""
    dest, vk, _ = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    lib, exe = dest / "lib/linux/libmml_ffx_fsr_vk.a", dest / "bin/linux/fsrtest"
    for path in (lib, exe):
        saved = path.read_bytes()
        path.write_bytes(saved + b"tampered")
        lacks = fsr_sdk.missing(dest, ground.ident, "linux")
        assert lacks == [f"{path.relative_to(dest)} (not the file `build` recorded)"]
        path.write_bytes(saved)
        assert fsr_sdk.missing(dest, ground.ident, "linux") == []
        path.unlink()
        assert fsr_sdk.missing(dest, ground.ident, "linux") == [f"{path.relative_to(dest)} (missing)"]
        path.write_bytes(saved)


def test_states_absent_fetched_shaders_built(ground, tmp_path):
    dest, vk, _ = ground
    assert fsr_sdk.STATES == ("absent", "fetched", "compiler", "shaders", "built")
    absent = fsr_sdk.missing(tmp_path / "nowhere", ground.ident, "linux")
    assert [m.split()[0] for m in absent] == RECORDS and all("missing or unreadable" in m for m in absent)
    fetched = fsr_sdk.missing(dest, ground.ident, "linux")
    assert [m.split()[0] for m in fetched] == RECORDS[1:]
    glslang = fsr_sdk.build_glslang(dest, vk, ground.ident, 2)
    assert [m.split()[0] for m in fsr_sdk.missing(dest, ground.ident, "linux")] == RECORDS[2:]
    fsr_sdk.build_shaders(dest, glslang, ground.ident, 2)
    shaders = fsr_sdk.missing(dest, ground.ident, "linux")
    assert len(shaders) == 1 and "built-linux.json" in shaders[0]
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    assert fsr_sdk.missing(dest, ground.ident, "linux") == []


@pytest.mark.parametrize("name", RECORDS)
@pytest.mark.parametrize("content", [None, "", '{"key": "k", "files": {', "[1, 2]", '"built"'])
def test_a_missing_half_written_or_foreign_record_is_not_complete(ground, name, content):
    dest, vk, _ = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    if content is None:
        (dest / name).unlink()
    else:
        (dest / name).write_text(content)
    lacks = fsr_sdk.missing(dest, ground.ident, "linux")
    assert [m for m in lacks if m.startswith(name)] == [f"{name} (written by `{'fetch' if name == 'fetched.json' else 'build'}`; missing or unreadable)"]


def reuse_refused(ground, name, tmp):
    """True when the step that would reuse the result behind the record `name` does it again instead (fetched.json: the
    kit is not taken as fetched and no build starts from it; compiler.json: the shader compiler is built again;
    shaders.json: every shader is compiled again). The built record is never reused: only `check` reads it."""
    dest, vk, _ = ground
    if name.startswith("built-"):
        return True
    if name == "fetched.json":
        if fsr_sdk.is_fetched(dest, ground.ident):
            return False
        with pytest.raises(fsr_sdk.Problem, match="holds no fetched kit of this script") as e:
            fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
        with pytest.raises(fsr_sdk.Problem, match="holds no fetched kit of this script"):
            fsr_sdk.build_shaders(dest, dest / "bin/glslang-hlsl", ground.ident, 2)
        return e.value.code == 2 and not (dest / "built-linux.json").exists()
    (tmp / "log").unlink(missing_ok=True)
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    phases = [ln.split()[0] for ln in log_of(tmp)]
    again = phases.count("glslang-compile") == 4 and (name != "compiler.json" or phases.count("cmake-build") == 1)
    return again and fsr_sdk.missing(dest, ground.ident, "linux") == []


def record_cases(name, record, other):
    """(case, record text, the fault expected) for one record: every way an object can fail to be this identity's record."""
    hint = "fetch" if name == "fetched.json" else "build"

    def no(field):
        return f"{name} (written by `{hint}`; no usable `{field}` field: not a record of this tool)"
    first = fsr_sdk.record_forms("linux")[name][2][0]  # a file the record must answer for
    rest = {k: v for k, v in record["files"].items() if k != first}
    another = f"{name} (written by `{hint}`; of another script, shim set, edit, pin or setting)"
    no_sum = f"{name} (written by `{hint}`; `files` holds no checksum for {{!r}}: not a record of this tool)"
    cases = [("empty object", {}, no("identity")),
             ("unrelated object", {"name": "another-program", "version": 3, "dependencies": {"x": "1.0"}}, no("identity")),
             ("unrelated object with the field names", {k: "x" for k in record}, no("identity")),
             ("wrong identity", {**record, "identity": other}, another),
             ("identity cut to its key", {**record, "identity": {"key": record["identity"]["key"]}}, another),
             ("identity with one pin group changed", {**record, "identity": {**record["identity"], "vk": [{"name": "x"}]}}, another),
             ("no file listed", {**record, "files": {}}, no("files")),
             ("a required file not listed", {**record, "files": rest},
              f"{name} (written by `{hint}`; `files` does not name {first})" if rest else no("files")),
             ("a file without checksum", {**record, "files": {**record["files"], first: {"size": 3}}}, no_sum.format(first)),
             ("a file entry that is no object", {**record, "files": {**record["files"], first: "abc"}}, no_sum.format(first)),
             ("a file outside the folder", {**record, "files": {**record["files"], "../x": record["files"][first]}}, no_sum.format("../x"))]
    for field in sorted(record):
        cases.append((f"missing field {field}", {k: v for k, v in record.items() if k != field}, no(field)))
        wrong = [] if isinstance(record[field], (dict, str, int)) else {}
        cases.append((f"field {field} of another type", {**record, field: wrong}, no(field)))
        if isinstance(record[field], int):
            cases += [(f"field {field} zero", {**record, field: 0}, no(field)), (f"field {field} true", {**record, field: True}, no(field))]
    if "target" in record:
        cases.append(("another target", {**record, "target": "windows"}, f"{name} (written by `{hint}`; of another target)"))
    return cases


RECORD_FIELDS = {"fetched.json": {"identity", "files", "kit_files", "mit_listed", "tools"}, "compiler.json": {"identity", "files"},
                 "shaders.json": {"identity", "files", "compiler", "defines", "shifts", "passes"},
                 "built-linux.json": {"identity", "files", "target", "compiler", "objects"}}
CASE_COUNT = {name: 11 + 2 * len(f) + 2 * len({"kit_files", "mit_listed", "objects"} & f) + ("target" in f) for name, f in RECORD_FIELDS.items()}


@pytest.mark.parametrize("name,index", [(n, i) for n in RECORDS for i in range(CASE_COUNT[n])])
def test_a_record_that_is_not_this_identitys_is_incomplete_and_never_reused(ground, monkeypatch, capsys, name, index):
    """Per record and per case: {} , an unrelated object, a missing or mistyped field, a wrong identity, a file list that
    proves nothing. `missing` names the record, the command `check` exits 3, and the step that would reuse it does it again."""
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    good = json.loads((dest / name).read_text())
    assert set(good) == RECORD_FIELDS[name]  # the cases below cover every field the tool writes
    _, other = changed_identity(ground, monkeypatch, "script")
    cases = record_cases(name, good, other)
    assert len(cases) == CASE_COUNT[name]
    case, record, fault = cases[index]
    (dest / name).write_text(json.dumps(record))
    assert [m for m in fsr_sdk.missing(dest, ground.ident, "linux") if m.startswith(name)] == [fault], case
    monkeypatch.setenv("MML_FSR_SDK", str(dest))
    monkeypatch.setattr(fsr_sdk, "identity", lambda *a: ground.ident)
    assert fsr_sdk.main(["check"]) == 3, case
    assert fault in capsys.readouterr().err
    assert reuse_refused(ground, name, tmp), case


@pytest.mark.parametrize("name", RECORDS)
def test_a_file_a_record_answers_for_must_be_there_unchanged(ground, name):
    """Each record's files (licence and edited files, the shader compiler, everything generated, the library and test)
    are compared with the checksums the step recorded, in `check` and before a reuse."""
    dest, vk, tmp = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    hint = "fetch" if name == "fetched.json" else "build"
    files = json.loads((dest / name).read_text())["files"]
    assert files and all(set(v) == {"sha256", "size"} for v in files.values())
    if name == "shaders.json":
        assert set(files) == {p.relative_to(dest).as_posix() for p in (dest / "gen").rglob("*") if p.is_file()}
    for rel in sorted(files)[:6]:
        saved, mode = (dest / rel).read_bytes(), (dest / rel).stat().st_mode
        (dest / rel).write_bytes(saved + b"tampered")
        assert fsr_sdk.missing(dest, ground.ident, "linux")[0] == f"{rel} (not the file `{hint}` recorded)"
        (dest / rel).unlink()
        assert fsr_sdk.missing(dest, ground.ident, "linux")[0] == f"{rel} (missing)"
        (dest / rel).write_bytes(saved)
        os.chmod(dest / rel, mode)
        assert fsr_sdk.missing(dest, ground.ident, "linux") == []
    rel = sorted(files)[0]
    (dest / rel).write_bytes((dest / rel).read_bytes() + b"tampered")
    assert reuse_refused(ground, name, tmp)


def test_a_missing_licence_file_is_not_complete(ground):
    dest, vk, _ = ground
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    (dest / "licenses/FidelityFX-SDK/MIT.txt").unlink()
    assert fsr_sdk.missing(dest, ground.ident, "linux") == ["licenses/FidelityFX-SDK/MIT.txt (missing)"]


# ---------------------------------------------------------------------------------------------- the command line

def cli(monkeypatch, tmp_path, *argv):
    monkeypatch.setenv("MML_FSR_SDK", str(tmp_path / "cli"))
    return fsr_sdk.main(list(argv))


def test_main_path_check_and_exit_codes(monkeypatch, tmp_path, capsys):
    assert cli(monkeypatch, tmp_path, "path") == 0
    assert capsys.readouterr().out == f"{tmp_path / 'cli'}\n"
    assert cli(monkeypatch, tmp_path, "test-path", "--target", "windows") == 0
    assert capsys.readouterr().out == f"{tmp_path / 'cli' / 'bin' / 'windows' / 'fsrtest.exe'}\n"
    assert cli(monkeypatch, tmp_path, "check") == 3
    err = capsys.readouterr().err
    assert "is incomplete for linux" in err and "make pc-fsr-sdk" in err
    monkeypatch.setenv("MML_FSR_SDK", str(ROOT / "build" / "fsr"))
    assert fsr_sdk.main(["path"]) == 2
    assert "outside the checkout" in capsys.readouterr().err
    assert cli(monkeypatch, tmp_path, "fetch", "--archives", str(tmp_path / "no-archives")) == 1
    assert "no file in" in capsys.readouterr().err
    with pytest.raises(SystemExit) as e:
        fsr_sdk.main(["build", "--target", "macos"])
    assert e.value.code == 2


def test_is_fetched_only_for_the_record_of_this_identity_with_its_files(tmp_path):
    entries = make_archives(tmp_path / "arch")
    ident = ident_of(entries)
    dest = tmp_path / "dest"
    assert not fsr_sdk.is_fetched(dest, ident)  # absent
    fsr_sdk.fetch(dest, entries, ident, tmp_path / "arch")
    assert fsr_sdk.is_fetched(dest, ident)
    for name in (fsr_sdk.KIT, fsr_sdk.MINIZ):  # another archive of either tool: not the same fetch
        other = {k: dict(v) for k, v in entries.items()}
        other[name]["sha256"] = "1" * 64
        assert not fsr_sdk.is_fetched(dest, ident_of(other))
    assert not fsr_sdk.is_fetched(dest, ident_of(entries, own={**OWN, "fsr_sdk.py": "9" * 64}))  # the same archives, another script
    for rel in (*fsr_sdk.FETCH_LEAVES, *fsr_sdk.edited_files()):  # a file fetch leaves is gone, or is not as fetch left it
        saved = (dest / rel).read_bytes()
        (dest / rel).unlink()
        assert not fsr_sdk.is_fetched(dest, ident), rel
        (dest / rel).write_bytes(saved + b"\n")
        assert not fsr_sdk.is_fetched(dest, ident), rel
        (dest / rel).write_bytes(saved)
    assert fsr_sdk.is_fetched(dest, ident)
    for content in ("", "{\"tools\": [", "[1]", "{}"):  # empty, half-written, another shape, no field
        (dest / "fetched.json").write_text(content)
        assert not fsr_sdk.is_fetched(dest, ident), content


def test_main_fetch_keep_reuses_only_a_fetched_folder(tmp_path, monkeypatch, capsys):
    entries = make_archives(tmp_path / "arch")
    dest = tmp_path / "dest"
    fsr_sdk.fetch(dest, entries, fsr_sdk.identity(entries, vk_sdk.lock_entries(), fsr_sdk.own_files()), tmp_path / "arch")
    monkeypatch.setenv("MML_FSR_SDK", str(dest))
    monkeypatch.setattr(fsr_sdk, "lock_entries", lambda: entries)
    calls = []
    monkeypatch.setattr(fsr_sdk, "fetch", lambda *a: calls.append(a))
    (dest / "shaders.json").write_text("{}")
    assert fsr_sdk.main(["fetch", "--keep"]) == 0 and calls == []
    assert "already holds the fetched kit (kept)" in capsys.readouterr().out and (dest / "shaders.json").is_file()
    assert fsr_sdk.main(["fetch"]) == 0 and len(calls) == 1  # without --keep: always again
    (dest / "licenses/miniz/LICENSE").unlink()
    assert fsr_sdk.main(["fetch", "--keep"]) == 0 and len(calls) == 2  # an incomplete folder is fetched again


def test_main_check_is_0_only_for_a_complete_folder(ground, monkeypatch, capsys):
    dest, vk, _ = ground
    monkeypatch.setenv("MML_FSR_SDK", str(dest))
    monkeypatch.setattr(fsr_sdk, "lock_entries", lambda: ground.entries)
    ident = fsr_sdk.identity(ground.entries, vk_sdk.lock_entries(), fsr_sdk.own_files())
    assert fsr_sdk.main(["check"]) == 3  # fetched as another identity (the fixture's stand-in pins)
    fsr_sdk.fetch(dest, ground.entries, ident, ground.arch)
    fsr_sdk.build(dest, vk, ident, "linux", 2)
    capsys.readouterr()
    assert fsr_sdk.main(["check"]) == 0
    assert "complete for linux" in capsys.readouterr().out
    assert fsr_sdk.main(["check", "--target", "windows"]) == 3
    fsr_sdk.fetch(dest, ground.entries, ground.ident, ground.arch)
    fsr_sdk.build(dest, vk, ground.ident, "linux", 2)
    capsys.readouterr()
    assert fsr_sdk.main(["check"]) == 3
    assert "of another script, shim set, edit, pin or setting" in capsys.readouterr().err


CLI_CHANGES = ["script", "shim", "vulkan pin", "kit pin", "setting", "edit"]


@pytest.mark.parametrize("change", CLI_CHANGES)
def test_the_commands_redo_the_stages_under_a_fixed_folder_when_an_input_changes(ground, monkeypatch, capsys, change):
    """The route of `make pc-fsr-sdk` (fetch --keep, build, check) with MML_FSR_SDK fixed: a second run with nothing
    changed keeps everything; after a change of the script, a shim, a pin, a setting or an edit `check` fails, `build`
    alone refuses, and the three commands fetch, build the shader compiler, compile every shader and build the library again."""
    dest, vk, tmp = ground
    state = {"entries": ground.entries, "vk": VK_PINS, "own": dict(OWN)}
    monkeypatch.setenv("MML_FSR_SDK", str(dest))
    monkeypatch.setattr(fsr_sdk, "lock_entries", lambda: state["entries"])
    monkeypatch.setattr(vk_sdk, "lock_entries", lambda: state["vk"])
    monkeypatch.setattr(vk_sdk, "sdk_dir", lambda entries: vk)
    monkeypatch.setattr(fsr_sdk, "own_files", lambda: state["own"])
    route = (["fetch", "--keep", "--archives", str(ground.arch)], ["build", "-j", "2"], ["check"])

    def run_route():
        (tmp / "log").unlink(missing_ok=True)
        assert [fsr_sdk.main(a) for a in route] == [0, 0, 0]
        return [ln.split()[0] for ln in log_of(tmp)], capsys.readouterr().out
    phases, out = run_route()
    assert "already holds the fetched kit (kept)" in out and phases.count("cmake-build") == 1 and phases.count("glslang-compile") == 4
    phases, out = run_route()  # nothing changed: the fetch, the compiler and the shaders are kept
    assert "already holds the fetched kit (kept)" in out and "cmake-build" not in phases and "glslang-compile" not in phases
    if change == "script":
        state["own"]["fsr_sdk.py"] = "9" * 64
    elif change == "shim":
        state["own"]["mml_ffx_shim.h"] = "9" * 64
    elif change == "vulkan pin":
        state["vk"] = {**VK_PINS, vk_sdk.GLSLANG: {**VK_PINS[vk_sdk.GLSLANG], "sha256": "9" * 64}}
    elif change == "kit pin":
        state["entries"] = {**ground.entries, fsr_sdk.MINIZ: {**ground.entries[fsr_sdk.MINIZ], "url": "https://other.invalid/miniz.tar.gz"}}
    elif change == "setting":
        monkeypatch.setattr(fsr_sdk, "SHADER_DEFINES", (*fsr_sdk.SHADER_DEFINES, "MML_NEW=1"))
    else:
        e = fsr_sdk.EDITS
        monkeypatch.setattr(fsr_sdk, "EDITS", (e[0], (e[1][0], e[1][1], e[1][2].replace("256", "512"), e[1][3]), e[2]))
    assert fsr_sdk.main(["check"]) == 3
    assert "of another script, shim set, edit, pin or setting" in capsys.readouterr().err
    assert fsr_sdk.main(["build", "-j", "2"]) == 2 and not (dest / "built-linux.json").exists()
    assert "holds no fetched kit of this script" in capsys.readouterr().err
    marker = dest / "gen" / "left-by-the-old-identity"
    marker.write_text("old\n")
    phases, out = run_route()
    assert "(kept)" not in out and "kit files (all on the MIT list" in out  # fetched again
    assert phases.count("cmake-configure") == 1 and phases.count("cmake-build") == 1 and phases.count("glslang-compile") == 4
    assert phases.count("cxx-compile") == 9 and not marker.exists()  # gen/ is the new identity's alone
    types = (dest / "src/kit" / K / "api/internal/ffx_internal_types.h").read_text()
    assert ("(1024 * 512)" in types) == (change == "edit")
    if change == "setting":
        assert any("-DMML_NEW=1" in ln for ln in log_of(tmp) if ln.startswith("glslang-compile"))
    new = fsr_sdk.identity(state["entries"], state["vk"], state["own"])
    assert new != ground.ident and all(json.loads((dest / n).read_text())["identity"] == new for n in RECORDS)
