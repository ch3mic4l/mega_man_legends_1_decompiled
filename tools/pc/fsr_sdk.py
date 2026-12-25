#!/usr/bin/env python3
"""The build ground of the 2.0 temporal upscalers (docs/design-2.0/upscalers-plan.md): AMD's FidelityFX upscaler kit
(FSR 3.1 and FSR 2.3, MIT) built from AMD's published source with its Vulkan backend, for Linux with g++ and for Windows
with the project's MinGW. The kit and miniz are pinned in tools/tools.lock (the entries with `"optional": "fsr"`) and kept
in a folder OUTSIDE the checkout, as the Vulkan headers are (tools/pc/vk_sdk.py, which this tool builds on: run
`make pc-vk-sdk` first). Nothing of AMD's is ever in git or in a gitignored folder of the tree (docs/legal.md); the tree
holds only our own shims and scripts (tools/pc/fsr/).

    .venv/bin/python tools/pc/fsr_sdk.py path                    print the folder (and nothing else)
    .venv/bin/python tools/pc/fsr_sdk.py fetch [--archives DIR] [--keep]
                                                                 download (or take from DIR) and verify the pinned archives, unpack
                                                                 ONLY the kit's MIT-listed upscaler, API and Vulkan backend files,
                                                                 (and the one header of another part they include: KIT_FILES),
                                                                 check each against the kit's licence list, apply our edits;
                                                                 --keep: nothing when the folder already holds the fetch of THIS
                                                                 identity (a second target then reuses the shaders and the first
                                                                 target stays); a fetch of another identity is done again
    .venv/bin/python tools/pc/fsr_sdk.py build [--target linux|windows] [-j N]
                                                                 the HLSL-capable shader compiler (from the glslang source vk_sdk
                                                                 fetched), both versions' shaders to SPIR-V with their tables, the
                                                                 static library and the test program for that target
    .venv/bin/python tools/pc/fsr_sdk.py check [--target ...]    0 when every record of the folder is whole, is of this identity
                                                                 and its files still have the recorded checksums, else 3
    .venv/bin/python tools/pc/fsr_sdk.py test-path [--target ...]   print the test program's path (and nothing else)

The folder: `$MML_FSR_SDK` when set, else `${XDG_CACHE_HOME:-~/.cache}/mml1/fsr-sdk/<key>`. The IDENTITY of a build
(identity()) is everything that decides its result: the pinned `fsr` entries, the pinned `vk` entries (headers and shader
compiler source), the bytes of this script and of every file in tools/pc/fsr/, and the settings (the edits, the kit
parts kept, the shader compiler's options and command line, the compile flags of both targets); <key> is the first 16 hex
digits of the sha256 over it, so a new pin or a changed shim is a new folder. Every record below holds the whole identity
it was made from, and every step that would reuse an earlier result (fetch --keep, the shader compiler, the shaders, a
second target) and `check` compare it (record_faults(), same_identity()): under a fixed `$MML_FSR_SDK` a changed script,
shim, edit, pin or setting makes each record another identity's, and each step is done again; an old result is never
taken for a new one. A folder inside the checkout is refused. Layout:

    src/kit/Kits/FidelityFX/{api,backend/vk,upscalers}/   the kit's files we use, unpacked; files edited by `fetch`
                                 (EDITS): api/internal/ffx_provider.h gains one #include of our stand-in for the driver-side
                                 provider the public source names but does not define; api/internal/ffx_internal_types.h has
                                 its one context size raised (wchar_t is 4 bytes on Linux and the kit's contexts hold wide
                                 names); backend/vk/ffx_vk.cpp takes a visible memory type on a device that has no hidden one. Both dispatchers and the job loop stop at the first error.
    src/miniz/                   miniz (MIT), which the backend uses to unpack shader blobs
    licenses/FidelityFX-SDK/     license.md as shipped, and MIT.txt: the MIT text that covers the listed files (the release's
                                 third-party notice); licenses/miniz/LICENSE
    bin/glslang-hlsl             the shader compiler with its HLSL front end (a build tool, never shipped)
    gen/                         SPIR-V per pass and permutation, and the `*_permutations.h` tables AMD's own shader tool would
                                 write (that tool is not in the public kit: ours reads bindings and names out of the SPIR-V)
    lib/<target>/libmml_ffx_fsr_vk.a   the runtime: API, both providers, the Vulkan backend, miniz, the shader blobs
    bin/<target>/fsrtest[.exe]   the test program (tools/pc/fsr/fsrtest.cpp)
    fetched.json, compiler.json, shaders.json, built-<target>.json   what each step did (each written last, so a broken
                                 step leaves none): the identity, the step's own figures and `files`, the checksum and size
                                 of each file the step answers for (the licence and edited files; the shader compiler; all
                                 of gen/; the library and the test program)

Only 32-bit-float shader variants are built: the kit's 16-bit and wave-64 variants need Microsoft's shader compiler, so
their table names are aliases of the plain variant (the same results, possibly slower on some GPUs).

Exit 0; 2 on a usage or environment problem (no compiler, a folder inside the checkout, vk_sdk not run); 3 when `check`
finds the folder incomplete; every failed download, checksum, licence check, edit, child process or unreadable file
prints the reason and exits 1.
"""
import argparse
import ctypes.util
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import vk_sdk  # noqa: E402
from vk_sdk import Problem  # noqa: E402

LOCK = ROOT / "tools/tools.lock"
GROUP = "fsr"
KIT = "fidelityfx-sdk"
MINIZ = "miniz-src"
ENV = "MML_FSR_SDK"
SHIMS = ROOT / "tools/pc/fsr"
KIT_ROOT = "Kits/FidelityFX"
# the only parts of the kit this build may touch; each file in them must be on the kit's MIT list
KIT_PREFIXES = (f"{KIT_ROOT}/api/", f"{KIT_ROOT}/backend/vk/", f"{KIT_ROOT}/upscalers/")
# single files outside those parts that their code includes by a relative path (checked against the MIT list like the rest):
# the FSR 3 upscaler's resource list includes the frame interpolation one (identifiers only; no frame generation code is built)
KIT_FILES = (f"{KIT_ROOT}/framegeneration/fsr3/include/gpu/frameinterpolation/ffx_frameinterpolation_resources.h",)
LICENSE_DOC = "docs/license.md"
# files a finished fetch leaves (is_fetched and the completeness check look for them)
FETCH_LEAVES = ("licenses/FidelityFX-SDK/license.md", "licenses/FidelityFX-SDK/MIT.txt", "licenses/miniz/LICENSE",
               f"src/kit/{KIT_ROOT}/backend/vk/ffx_vk.cpp", "src/miniz/miniz.c")
TARGETS = ("linux", "windows")
MINGW_TRIPLE = "x86_64-w64-mingw32"
LIB_NAME = "libmml_ffx_fsr_vk.a"
CHILD_TIMEOUT = 3600

# the two upscalers of the kit: (table prefix, shader blob file, macro prefix of its permutation options)
UPSCALERS = (("fsr3upscaler", "ffx_fsr3upscaler_shaderblobs.cpp"), ("fsr2", "ffx_fsr2_shaderblobs.cpp"))
VARIANTS = ("wave64", "16bit", "wave64_16bit")
# HLSL registers t, u, b, s to Vulkan bindings; the sampler shift is fixed by the kit's backend (ffx_vk.cpp, SAMPLER_BINDING_SHIFT)
SHIFTS = {"texture": 0, "UAV": 100, "cbuffer": 200, "sampler": 320}
SHADER_DEFINES = ("FFX_GPU=1", "FFX_HLSL=1", "FFX_HLSL_SM=60", "FFX_HALF=0")
MAX_OPTIONS = 12
CONTEXT_SIZE_OLD = "#define FFX_SDK_DEFAULT_CONTEXT_SIZE (1024 * 128)"
CONTEXT_SIZE_NEW = "#define FFX_SDK_DEFAULT_CONTEXT_SIZE (1024 * 256) /* mml: was (1024 * 128); wchar_t is 4 bytes on Linux */"
PROVIDER_ANCHOR = "struct InternalContextHeader\n"
PROVIDER_INSERT = '#include "mml_ffx_provider_external.h" /* mml: the driver-side provider slot, always empty */\n'

# edit 3: the kit's backend gives device-local resources only a memory type the host cannot see; a device whose every
# type is host-visible (Mesa's CPU driver, some integrated GPUs) has none, and context creation fails. Our lines take
# the first device-local type then; a device with a hidden type never reaches them.
MEMORY_TYPE_ANCHOR = "\n    return bestCandidate;\n}\n"
MEMORY_TYPE_INSERT = """
    /* mml: no memory type the host cannot see (every type of this device is host-visible): take the first fitting one */
    if (bestCandidate == UINT32_MAX && requestedProperties == VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
            if ((memRequirements.memoryTypeBits & (1u << i)) && (memProperties.memoryTypes[i].propertyFlags & requestedProperties)) {
                outProperties = memProperties.memoryTypes[i].propertyFlags;
                return i;
            }
        }
    }
"""
# our edits of the fetched kit: (file under the kit's root, the text that must be there once, what replaces it, name)
EDITS = (
    ("api/internal/ffx_provider.h", PROVIDER_ANCHOR, PROVIDER_INSERT + PROVIDER_ANCHOR, "edit 1 (provider stand-in)"),
    ("api/internal/ffx_internal_types.h", CONTEXT_SIZE_OLD, CONTEXT_SIZE_NEW, "edit 2 (context size)"),
    ("backend/vk/ffx_vk.cpp", MEMORY_TYPE_ANCHOR, MEMORY_TYPE_INSERT + MEMORY_TYPE_ANCHOR, "edit 3 (memory type)"),
)

GLSLANG_OPTIONS = dict(vk_sdk.GLSLANG_OPTIONS, ENABLE_HLSL="ON")
COMPILER = "bin/glslang-hlsl"


# ---------------------------------------------------------------------------------------------- identity and folder

def lock_entries(lock=LOCK):
    """The `fsr` entries of tools/tools.lock by name; both must be there and pinned."""
    try:
        tools = {t["name"]: t for t in json.loads(Path(lock).read_text())["tools"] if t.get("optional") == GROUP}
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as e:  # AttributeError: an entry that is no object
        raise Problem(f"tools/tools.lock cannot be read: {e}", 2)
    for name in (KIT, MINIZ):
        if name not in tools:
            raise Problem(f"tools/tools.lock has no {name!r} entry with \"optional\": \"{GROUP}\"", 2)
        if not re.fullmatch(r"[0-9a-f]{64}", tools[name].get("sha256", "")):
            raise Problem(f"tools/tools.lock: {name} is not pinned by sha256", 2)
    return tools


def own_files(shims=SHIMS, script=Path(__file__)):
    """{name: sha256} of this script and of every file in tools/pc/fsr/: our side of what decides the build."""
    files = [Path(script)] + sorted(p for p in Path(shims).iterdir() if p.is_file())
    if len(files) < 2:
        raise Problem(f"no shim files in {shims}", 2)
    return {p.name: vk_sdk.sha256_of(p) for p in files}


def pins(group):
    """The pinned archives of one lock group as a list in name order: what a record keeps of them."""
    return [{"name": n, "url": group[n]["url"], "sha256": group[n]["sha256"]} for n in sorted(group)]


def settings():
    """Every setting of this script that decides a result, in a form JSON keeps: the edits, the kit parts kept, the
    shader compiler's build options and command line, the shader variants and both targets' compile flags (with
    stand-in paths: where the checkout or the folder lies is no part of the result)."""
    stand_in = Path("/dest"), Path("/vk")
    flags = {t: [[str(f).replace(str(SHIMS), "/shims") for f in part] for part in compile_flags(*stand_in, t)] for t in TARGETS}
    return {"dispatch": {k: list(v) for k, v in DISPATCH.items()}, "edits": [list(e) for e in EDITS], "kit_prefixes": list(KIT_PREFIXES), "kit_files": list(KIT_FILES),
            "upscalers": [list(u) for u in UPSCALERS], "variants": list(VARIANTS), "max_options": MAX_OPTIONS,
            "shader_defines": list(SHADER_DEFINES), "shifts": dict(SHIFTS), "glslang_options": dict(GLSLANG_OPTIONS),
            "glslang_command": [str(c) for c in glslang_command("glslang", "in", "out", [], [])], "compile_flags": flags,
            "library": LIB_NAME, "mingw": MINGW_TRIPLE}


def identity(entries, vk_entries, own):
    """THE identity of a build: all that decides its result (the `fsr` pins, the `vk` pins, {name: sha256} of this script
    and the shims, the settings), and `key`, the first 16 hex digits of the sha256 over the rest. The one place it is
    computed; every record holds it whole and same_identity() is the one place it is compared."""
    ident = {"fsr": pins(entries), "vk": pins(vk_entries), "own": dict(own), "settings": settings()}
    ident = json.loads(json.dumps(ident, sort_keys=True))  # as a record gives it back
    ident["key"] = hashlib.sha256(json.dumps(ident, sort_keys=True).encode()).hexdigest()[:16]
    return ident


def same_identity(record, ident):
    """True only when `record` (a record as read, or anything else) holds exactly the identity `ident`."""
    return isinstance(record, dict) and isinstance(record.get("identity"), dict) and record["identity"] == ident


def sdk_dir(key, env=None, root=ROOT):
    """The folder, never inside the checkout `root`."""
    env = os.environ if env is None else env
    if env.get(ENV):
        dest = Path(env[ENV]).expanduser()
        if not dest.is_absolute():
            raise Problem(f"{ENV} must be an absolute path: {env[ENV]}", 2)
    else:
        cache = Path(env.get("XDG_CACHE_HOME") or Path(env.get("HOME", "~")).expanduser() / ".cache")
        dest = cache / "mml1" / "fsr-sdk" / key
    if vk_sdk.inside(dest, root):
        raise Problem(f"the FSR build folder must be outside the checkout ({root}): {dest}\n"
                      f"vendor kits never sit in the tree, tracked or ignored (docs/legal.md); set {ENV} elsewhere", 2)
    return dest


def run(cmd, what, cwd=None, capture=False):
    """Runs one child process; a status other than 0, a missing program or a timeout is a Problem naming `what`."""
    try:
        r = subprocess.run([str(c) for c in cmd], cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                           errors="replace", timeout=CHILD_TIMEOUT)
    except FileNotFoundError:
        raise Problem(f"{what}: {cmd[0]} not found", 2)
    except OSError as e:
        raise Problem(f"{what}: {cmd[0]} could not start ({e})")
    except subprocess.TimeoutExpired:
        raise Problem(f"{what}: {cmd[0]} timed out after {CHILD_TIMEOUT} s")
    if r.returncode != 0:
        tail = "\n".join(r.stdout.splitlines()[-25:])
        raise Problem(f"{what}: {Path(str(cmd[0])).name} failed with {r.returncode}\n{tail}")
    return r.stdout if capture else None


def version_line(cmd, what):
    """The first line a program prints for `--version`; no line at all is a Problem (not the program expected)."""
    lines = run(cmd, f"{what}: version", capture=True).strip().splitlines()
    if not lines or not lines[0].strip():
        raise Problem(f"{what}: `--version` printed nothing")
    return lines[0].strip()


def write_json(path, data):
    tmp = Path(str(path) + ".part")
    tmp.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n")
    tmp.replace(path)


def read_json(path):
    """The record, or None when it is missing or not a JSON object (a half-written or foreign file is not a record)."""
    try:
        data = json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return None
    return data if isinstance(data, dict) else None


def file_entry(path):
    return {"sha256": vk_sdk.sha256_of(path), "size": Path(path).stat().st_size}


DISPATCH = {"fsr2": (7, 8, 4, 6), "fsr3upscaler": (12, 10, 3, 9)}

def dispatch_path(name):
    return f"upscalers/fsr3/internal/ffx_{name}.cpp"

def edited_files():
    paths = [e[0] for e in EDITS] + [dispatch_path(n) for n in DISPATCH]
    return tuple(dict.fromkeys(f"src/kit/{KIT_ROOT}/{rel}" for rel in paths))


def built_files(dest, target):
    return {"library": dest / "lib" / target / LIB_NAME, "test": dest / "bin" / target / ("fsrtest.exe" if target == "windows" else "fsrtest")}


def built_names(target):
    return tuple(p.relative_to("/").as_posix() for p in built_files(Path("/"), target).values())


# The records: name -> (the action that writes it, {field: type} besides `identity` and `files`, the files it must
# answer for). `files` is {path under the folder: {"sha256", "size"}}.
def record_forms(target):
    return {
        "fetched.json": ("fetch", {"kit_files": int, "mit_listed": int, "tools": list}, (*FETCH_LEAVES, *edited_files())),
        "compiler.json": ("build", {}, (COMPILER,)),
        "shaders.json": ("build", {"compiler": str, "defines": list, "shifts": dict, "passes": dict},
                         ("gen/mml_ffx_permutation.h", *(f"gen/mml_{prefix}_blobs.S" for prefix, _ in UPSCALERS))),
        f"built-{target}.json": ("build", {"target": str, "compiler": str, "objects": int}, built_names(target)),
    }


def record_faults(dest, name, ident, target="linux"):
    """What keeps the record `name` of `dest` from standing for a finished step of the identity `ident` (empty list: it
    stands). The one check of a record, for `check` and for every step that would reuse the step's result. In order:
    the record is missing or no JSON object; a field is missing, of another type or empty ({} and an object of another
    program fail here); it is of another identity (same_identity) or target; a file it must answer for is not in its
    `files`; a file is gone or no longer has the recorded checksum."""
    hint, fields, required = record_forms(target)[name]
    record = read_json(dest / name)
    if record is None:
        return [f"{name} (written by `{hint}`; missing or unreadable)"]
    for field, kind in {"identity": dict, "files": dict, **fields}.items():
        value = record.get(field)
        if not isinstance(value, kind) or isinstance(value, bool) or (kind is not int and not value) or (kind is int and value <= 0):
            return [f"{name} (written by `{hint}`; no usable `{field}` field: not a record of this tool)"]
    if not same_identity(record, ident):
        return [f"{name} (written by `{hint}`; of another script, shim set, edit, pin or setting)"]
    if "target" in fields and record["target"] != target:
        return [f"{name} (written by `{hint}`; of another target)"]
    files = record["files"]
    for rel, entry in files.items():
        if (not isinstance(entry, dict) or not isinstance(entry.get("sha256"), str) or not re.fullmatch(r"[0-9a-f]{64}", entry["sha256"])
                or ".." in Path(rel).parts or Path(rel).is_absolute()):
            return [f"{name} (written by `{hint}`; `files` holds no checksum for {rel!r}: not a record of this tool)"]
    unlisted = [rel for rel in required if rel not in files]
    if unlisted:
        return [f"{name} (written by `{hint}`; `files` does not name {unlisted[0]})"]
    out = []
    for rel in sorted(files):
        if not (dest / rel).is_file():
            out.append(f"{rel} (missing)")
        elif vk_sdk.sha256_of(dest / rel) != files[rel]["sha256"]:
            out.append(f"{rel} (not the file `{hint}` recorded)")
    return out


# ---------------------------------------------------------------------------------------------- fetch and licence

def mit_list(text):
    """(set of the kit's MIT-listed files as posix paths, the MIT licence text) out of the kit's docs/license.md. The
    accepted form is the one of the pinned kit: a line `These source files`, then list items "- `path`" (Windows
    separators) and blank lines only, then `are subject to the following license:` and the licence. Anything else between
    the two marker lines, a missing marker or a licence text that is not MIT is refused."""
    lines = text.splitlines()
    try:
        start = next(i for i, ln in enumerate(lines) if ln.strip() == "These source files")
        end = next(i for i, ln in enumerate(lines) if i > start and ln.strip() == "are subject to the following license:")
    except StopIteration:
        raise Problem(f"{KIT}: {LICENSE_DOC} has no `These source files` ... `are subject to the following license:` list")
    files = set()
    for n, ln in enumerate(lines[start + 1:end], start + 2):
        if not ln.strip():
            continue
        m = re.fullmatch(r"- `([^`]+)`", ln.strip())
        if m is None or "/" in m.group(1) or ".." in m.group(1).split("\\"):
            raise Problem(f"{KIT}: {LICENSE_DOC}:{n}: not a list item of the form \"- `path`\": {ln.strip()[:80]!r}")
        files.add(m.group(1).replace("\\", "/"))
    notice = "\n".join(lines[end + 1:]).strip() + "\n"
    flat = " ".join(notice.split())
    for needle in ("Permission is hereby granted, free of charge", "to deal in the Software without restriction",
                   "The above copyright notice and this permission notice shall be included"):
        if needle not in flat:
            raise Problem(f"{KIT}: the licence after the file list in {LICENSE_DOC} is not the MIT text (no {needle!r})")
    if "No reverse engineering" in flat or "binary form only" in flat:
        raise Problem(f"{KIT}: the licence after the file list in {LICENSE_DOC} carries a binary-only clause")
    if not files:
        raise Problem(f"{KIT}: {LICENSE_DOC} lists no file under the MIT licence")
    return files, notice


def edit_once(path, old, new, what):
    """Replaces the one occurrence of `old` in `path`; none or several is a Problem (the kit changed: look again)."""
    try:
        text = Path(path).read_text()
    except (OSError, UnicodeDecodeError) as e:
        raise Problem(f"{what}: {path} cannot be read ({e})")
    if text.count(old) != 1:
        raise Problem(f"{what}: {Path(path).name} holds the expected text {text.count(old)} times, not once: {old.strip()[:70]!r}")
    Path(path).write_text(text.replace(old, new))


def edit_dispatchers(root):
    """Only the pinned call statements, between unique function boundaries.
    FFX_VALIDATE returns the original code. Keep it a single statement under if."""
    for call in ("fpCreateResource(backendInterface, &uploadDesc, effectContextId, &copySrc)",
                 "fpQueryNextGpuJobDesc(backendInterface, &copyJob)",
                 "fpGetDeviceCapabilities(backendInterface, &capabilities)"):
        expr = "backendInterface->" + call
        edit_once(root / "backend/vk/ffx_vk.cpp", expr + ";", "FFX_VALIDATE(" + expr + ");", call)
    edit_once(root / "backend/vk/ffx_vk.cpp", "            endMarkerVK(backendContext, vkCommandBuffer);\n        }\n    }\n\n    // check the execute",
              "            endMarkerVK(backendContext, vkCommandBuffer);\n        }\n"
              "        if (errorCode != FFX_OK) return errorCode;\n    }\n\n    // check the execute", "job result")
    base = "context->contextDescription.backendInterface."
    for name, counts in DISPATCH.items():
        path = root / dispatch_path(name)
        edit_once(path, "static void scheduleDispatch(", "static FfxErrorCode scheduleDispatch(", "schedule type")
        edit_once(path, base + "fpScheduleGpuJob(&context->contextDescription.backendInterface, &dispatchJob);",
                  "return " + base + "fpScheduleGpuJob(&context->contextDescription.backendInterface, &dispatchJob);",
                  "schedule result")
        start = f"static FfxErrorCode {name}Dispatch("
        end = base + "fpUnregisterResources("
        text = path.read_text()
        if text.count(start) != 1 or text.count(end) != 1 or text.index(start) >= text.index(end):
            raise Problem(f"{path}: dispatch boundaries changed")
        first = text.index(start)
        last = text.find(";", text.index(end)) + 1
        body = text[first:last]
        calls = [base + "fp" + s for s in ("ScheduleGpuJob", "RegisterResource", "StageConstantBufferDataFunc")]
        for call, count in zip([*calls, "scheduleDispatch", base + "fpExecuteGpuJobs", end[:-1]], (*counts, 1, 1)):
            pattern = r"(?m)^([ \t]*)(" + re.escape(call) + r"\([^;{}]*\));"
            body, found = re.subn(pattern, r"\1{ FFX_VALIDATE(\2); }", body)
            if found != count or body.count(call + "(") != count:
                raise Problem(f"{path}: dispatch {call} expected {count}, found {found}")
        path.write_text(text[:first] + body + text[last:])


def is_fetched(dest, ident):
    """True when `dest` holds the kit as `fetch` of exactly this identity left it (its record is whole and of this
    identity, the licence files and the edited files are there with the recorded checksums). Anything else (no record,
    an unreadable one, one of another script, edit or pin, a file gone or changed) is False."""
    return not record_faults(dest, "fetched.json", ident)


def fetch(dest, entries, ident, archives=None):
    dest.mkdir(parents=True, exist_ok=True)
    for stale in ("fetched.json", "shaders.json", *(f"built-{t}.json" for t in TARGETS)):
        (dest / stale).unlink(missing_ok=True)
    kit = vk_sdk.obtain(entries[KIT], dest, archives)
    miniz = vk_sdk.obtain(entries[MINIZ], dest, archives)
    for sub in ("src", "licenses", "gen", "lib", "obj"):
        shutil.rmtree(dest / sub, ignore_errors=True)
    src = dest / "src" / "kit"
    vk_sdk.unpack(kit, src, lambda rel: rel.startswith(KIT_PREFIXES) or rel in KIT_FILES or rel == LICENSE_DOC)
    doc = src / LICENSE_DOC
    if not doc.is_file():
        raise Problem(f"{KIT}: the archive holds no {LICENSE_DOC}")
    listed, notice = mit_list(doc.read_text(encoding="utf-8", errors="replace"))
    used = sorted(p.relative_to(src).as_posix() for p in (src / "Kits").rglob("*") if p.is_file())
    if not any(u.endswith("/ffx_vk.cpp") for u in used):
        raise Problem(f"{KIT}: the archive holds no {KIT_ROOT}/backend/vk/ffx_vk.cpp")
    absent = [f for f in KIT_FILES if f not in used]
    if absent:
        raise Problem(f"{KIT}: the archive holds no {absent[0]}")
    unlisted = [u for u in used if u not in listed]
    if unlisted:
        shutil.rmtree(src, ignore_errors=True)
        raise Problem(f"{KIT}: {len(unlisted)} file(s) of the parts this build uses are not on the kit's MIT list "
                      f"(they fall under its binary-only licence; nothing was kept): " + ", ".join(unlisted[:5]))
    lic = dest / "licenses" / "FidelityFX-SDK"
    lic.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(doc, lic / "license.md")
    (lic / "MIT.txt").write_text(notice)
    vk_sdk.unpack(miniz, dest / "src" / "miniz", lambda rel: "/" not in rel and (rel.endswith((".c", ".h")) or rel == "LICENSE"))
    if not (dest / "src/miniz/miniz.c").is_file() or not (dest / "src/miniz/LICENSE").is_file():
        raise Problem(f"{MINIZ}: the archive holds no miniz.c or no LICENSE")
    (dest / "licenses" / "miniz").mkdir(parents=True, exist_ok=True)
    shutil.copyfile(dest / "src/miniz/LICENSE", dest / "licenses/miniz/LICENSE")
    for rel, old, new, what in EDITS:
        edit_once(src / KIT_ROOT / rel, old, new, what)
    edit_dispatchers(src / KIT_ROOT)
    write_json(dest / "fetched.json", {"identity": ident, "kit_files": len(used), "mit_listed": len(listed), "tools": pins(entries),
                                       "files": {rel: file_entry(dest / rel) for rel in (*FETCH_LEAVES, *edited_files())}})
    print(f"fsr_sdk: {len(used)} kit files (all on the MIT list of {len(listed)}) and miniz in {dest}")


# ---------------------------------------------------------------------------------------------- SPIR-V reflection

SPV_MAGIC = 0x07230203
(OP_NAME, OP_ENTRY, OP_TYPE_IMAGE, OP_TYPE_SAMPLER, OP_TYPE_SAMPLED_IMAGE, OP_TYPE_ARRAY, OP_TYPE_RUNTIME_ARRAY, OP_TYPE_STRUCT,
 OP_TYPE_POINTER, OP_CONSTANT, OP_VARIABLE, OP_DECORATE) = (5, 15, 25, 26, 27, 28, 29, 30, 32, 43, 59, 71)
OP_FUNCTION, OP_FUNCTION_END, OP_FUNCTION_CALL = 54, 56, 57
# The instructions of a function body that take a variable: opcode -> the operand positions that may hold its id
# (None: every operand from the fourth on, a call's arguments).
POINTER_USES = {60: (2,), 61: (2,), 62: (0,), 63: (0, 1), 65: (2,), 66: (2,), 68: (2,), 83: (2,), OP_FUNCTION_CALL: None}
DEC_BLOCK, DEC_BUFFER_BLOCK, DEC_BINDING, DEC_SET = 2, 3, 33, 34
SC_UNIFORM_CONSTANT, SC_UNIFORM, SC_STORAGE_BUFFER = 0, 2, 12
KINDS = ("cb", "srv", "uav", "sampler")


def spv_string(words):
    raw = b"".join(struct.pack("<I", w) for w in words)
    return raw.split(b"\0", 1)[0].decode("utf-8", "replace")


def reflect(spv, what="SPIR-V"):
    """The resources of one compute shader: {"entry": name, "cb"|"srv"|"uav"|"sampler": [(name, binding, count, set)]},
    each list in binding order. Only the resources the entry point's code reaches are listed (a load, a store, an access
    chain, a texel pointer, a copy, an array length or a call argument in the entry function or a function it calls,
    however deep), as AMD's own shader tool lists them: the kit's code refuses a pass with a resource name its tables
    do not hold, and FSR 3.1's reactive-mask pass declares one it never uses. Accepted: a little-endian SPIR-V module (magic 0x07230203) whose resource variables are
    constant buffers (a Block struct in Uniform storage), sampled or storage images and samplers, alone or in a sized
    array, each with a name and a Binding. Every other form (another byte order or magic, a cut module, a buffer or
    combined image-sampler resource, a resource without name or binding, used or not; an entry point whose function
    is not in the module; a function that never ends) is refused."""
    if len(spv) < 20 or len(spv) % 4:
        raise Problem(f"{what}: not a SPIR-V module ({len(spv)} bytes)")
    words = struct.unpack(f"<{len(spv) // 4}I", spv)
    if words[0] != SPV_MAGIC:
        raise Problem(f"{what}: not a little-endian SPIR-V module (magic {words[0]:#010x})")
    names, types, consts, deco, variables, entries = {}, {}, {}, {}, [], []
    functions, current = {}, None  # function id -> (ids its body may use as a variable, ids it calls)
    i = 5
    while i < len(words):
        count, op = words[i] >> 16, words[i] & 0xFFFF
        if count == 0 or i + count > len(words):
            raise Problem(f"{what}: instruction at word {i} is cut or has no length")
        a = words[i + 1:i + count]
        if op == OP_NAME:
            names[a[0]] = spv_string(a[1:])
        elif op == OP_ENTRY:
            entries.append((a[1], spv_string(a[2:])))
        elif op == OP_DECORATE:
            deco.setdefault(a[0], {})[a[1]] = a[2] if len(a) > 2 else True
        elif op == OP_TYPE_IMAGE:
            types[a[0]] = ("image", a[2], a[6])  # dimension, sampled (1 = with a sampler, 2 = storage)
        elif op == OP_TYPE_SAMPLER:
            types[a[0]] = ("sampler",)
        elif op == OP_TYPE_SAMPLED_IMAGE:
            types[a[0]] = ("sampled_image",)
        elif op == OP_TYPE_ARRAY:
            types[a[0]] = ("array", a[1], a[2])
        elif op == OP_TYPE_RUNTIME_ARRAY:
            types[a[0]] = ("runtime_array", a[1])
        elif op == OP_TYPE_STRUCT:
            types[a[0]] = ("struct",)
        elif op == OP_TYPE_POINTER:
            types[a[0]] = ("pointer", a[1], a[2])
        elif op == OP_CONSTANT:
            consts[a[1]] = a[2]
        elif op == OP_VARIABLE:
            variables.append((a[1], a[0], a[2]))
        elif op == OP_FUNCTION:
            if current is not None:
                raise Problem(f"{what}: a function starts inside function {current}")
            current = a[1]
            functions[current] = (set(), set())
        elif op == OP_FUNCTION_END:
            if current is None:
                raise Problem(f"{what}: a function ends outside a function")
            current = None
        if current is not None and op in POINTER_USES:
            where = POINTER_USES[op]
            functions[current][0].update(a[3:] if where is None else [a[k] for k in where if k < len(a)])
            if op == OP_FUNCTION_CALL:
                functions[current][1].add(a[2])
        i += count
    if len(entries) != 1:
        raise Problem(f"{what}: {len(entries)} entry points, expected 1")
    if current is not None:
        raise Problem(f"{what}: function {current} never ends")
    if entries[0][0] not in functions:
        raise Problem(f"{what}: the entry point's function is not in the module")
    used, todo = set(), [entries[0][0]]
    while todo:
        f = todo.pop()
        if f in used:
            continue
        used.add(f)
        if f not in functions:
            raise Problem(f"{what}: a call of function {f}, which is not in the module")
        todo += functions[f][1]
    reached = set().union(*(functions[f][0] for f in used))
    out = {"entry": entries[0][1], **{k: [] for k in KINDS}}
    for var, ptr, storage in variables:
        if storage not in (SC_UNIFORM_CONSTANT, SC_UNIFORM, SC_STORAGE_BUFFER):
            continue
        t = types.get(ptr)
        if t is None or t[0] != "pointer":
            raise Problem(f"{what}: variable {var} has no pointer type")
        tid, count = t[2], 1
        if types.get(tid, ("?",))[0] == "array":
            if types[tid][2] not in consts:
                raise Problem(f"{what}: variable {var}: array length is not a plain constant")
            tid, count = types[tid][1], consts[types[tid][2]]
        base = types.get(tid, ("?",))
        name = names.get(var) or names.get(tid) or ""
        if storage == SC_UNIFORM and base[0] == "struct" and DEC_BLOCK in deco.get(tid, {}):
            kind = "cb"
        elif storage == SC_UNIFORM_CONSTANT and base[0] == "image" and base[1] != 5 and base[2] == 1:
            kind = "srv"
        elif storage == SC_UNIFORM_CONSTANT and base[0] == "image" and base[1] != 5 and base[2] == 2:
            kind = "uav"
        elif storage == SC_UNIFORM_CONSTANT and base[0] == "sampler":
            kind = "sampler"
        else:
            raise Problem(f"{what}: resource {name or var!r} is of a kind this build does not handle "
                          f"({base[0]}, storage class {storage})")
        d = deco.get(var, {})
        if not name or DEC_BINDING not in d:
            raise Problem(f"{what}: resource {name or var!r} has no name or no binding")
        if var in reached:
            out[kind].append((name, d[DEC_BINDING], count, d.get(DEC_SET, 0)))
    for k in KINDS:
        out[k].sort(key=lambda r: (r[3], r[1]))
        if len({(r[3], r[1]) for r in out[k]}) != len(out[k]):
            raise Problem(f"{what}: two {k} resources share a binding")
    return out


# ---------------------------------------------------------------------------------------------- shaders

def kit_dir(dest):
    return dest / "src" / "kit" / KIT_ROOT


def upscaler_passes(dest, blob_file):
    """(base pass names, option macro names in key order) of one upscaler, read from its shader blob file: the tables it
    includes and the options its key macro sets. A pass without all three variant tables, or no option, is refused."""
    path = kit_dir(dest) / "upscalers/fsr3/internal" / blob_file
    try:
        text = path.read_text()
    except (OSError, UnicodeDecodeError) as e:
        raise Problem(f"{blob_file} cannot be read ({e}); run `tools/pc/fsr_sdk.py fetch` first", 2)
    included = re.findall(r"^#include <(ffx_\w+)_permutations\.h>", text, re.M)
    base = [n for n in included if not n.endswith(tuple("_" + v for v in VARIANTS))]
    for n in base:
        missing = [v for v in VARIANTS if f"{n}_{v}" not in included]
        if missing:
            raise Problem(f"{blob_file}: pass {n} has no {'/'.join(missing)} table include (the kit's layout changed)")
    if len(base) * (len(VARIANTS) + 1) != len(included) or len(set(included)) != len(included):
        raise Problem(f"{blob_file}: {len(included)} table includes do not form {len(base)} passes of {len(VARIANTS) + 1}")
    options = list(dict.fromkeys(re.findall(r"\bkey\.(FFX_\w+_OPTION_\w+)\s*=", text)))
    if not base or not options or len(options) > MAX_OPTIONS:
        raise Problem(f"{blob_file}: {len(base)} passes and {len(options)} permutation options (expected some, at most {MAX_OPTIONS})")
    return base, options


def include_dirs(dest):
    k = kit_dir(dest)
    return [k / "api/internal/gpu", k / "upscalers/fsr3/include/gpu"]


def used_options(source, options, dirs):
    """The options whose name occurs in `source` or in a file it includes (by text, so never fewer than the compiler
    sees). An include that cannot be found makes every option count."""
    seen, todo, text = set(), [Path(source)], []
    complete = True
    while todo:
        p = todo.pop()
        if p in seen:
            continue
        seen.add(p)
        try:
            t = p.read_text(errors="replace")
        except OSError:
            complete = False
            continue
        text.append(t)
        for inc in re.findall(r'^\s*#\s*include\s*"([^"]+)"', t, re.M):
            hit = next((d / inc for d in [p.parent, *dirs] if (d / inc).is_file()), None)
            if hit is None:
                complete = False
            else:
                todo.append(hit.resolve())
    joined = "\n".join(text)
    return [o for o in options if not complete or re.search(rf"\b{re.escape(o)}\b", joined)]


def glslang_command(glslang, source, out, defines, dirs):
    cmd = [glslang, "-D", "-V", "-S", "comp", "-e", "CS", "--target-env", "vulkan1.2", "--hlsl-iomap"]
    for what, shift in SHIFTS.items():
        cmd += [f"--shift-{what}-binding", str(shift)]
    cmd += [f"-D{d}" for d in defines] + [f"-I{d}" for d in dirs] + ["-o", out, source]
    return cmd


def c_ident(text):
    return re.sub(r"[^0-9A-Za-z_]", "_", text)


def c_string(text):
    if not re.fullmatch(r"[\x20-\x7e]*", text) or '"' in text or "\\" in text:
        raise Problem(f"a resource name cannot go into a C string: {text!r}")
    return f'"{text}"'


def table_header(name, options, blobs, indirection):
    """The text of <name>_permutations.h: the key union, the blob externs, the reflection arrays and the two tables."""
    out = [f"// Generated by tools/pc/fsr_sdk.py from {name}.hlsl (AMD FidelityFX SDK, MIT) compiled with glslang: our stand-in",
           "// for the table AMD's own shader tool writes. Never in git.", "#pragma once", '#include "mml_ffx_permutation.h"', "",
           f"typedef union {name}_PermutationKey {{", "    struct {"]
    out += [f"        uint32_t {o} : 1;" for o in options]
    out += ["    };", "    uint32_t index;", f"}} {name}_PermutationKey;", "", 'extern "C" {']
    out += [f"extern const uint8_t g_{name}_blob_{i}[];" for i in range(len(blobs))]
    out += ["}", ""]
    rows = []
    for i, b in enumerate(blobs):
        r = b["reflection"]
        cells = [f"g_{name}_blob_{i}", str(b["size"]), c_string(r["entry"]), str(len(r["cb"])), str(len(r["srv"])), str(len(r["uav"])),
                 "0", "0", str(len(r["sampler"])), "0"]
        arrays = {}
        for kind in KINDS:
            res = r[kind]
            for col, (ctype, values) in enumerate((("const char*", [c_string(x[0]) for x in res]), ("const uint32_t", [str(x[1]) for x in res]),
                                                   ("const uint32_t", [str(x[2]) for x in res]), ("const uint32_t", [str(x[3]) for x in res]))):
                if res:
                    sym = f"g_{name}_{i}_{kind}_{col}"
                    out.append(f"static {ctype} {sym}[] = {{ {', '.join(values)} }};")
                    arrays[(kind, col)] = sym
                else:
                    arrays[(kind, col)] = "nullptr"
        for kind in ("cb", "srv", "uav"):
            cells += [arrays[(kind, c)] for c in range(4)]
        cells += ["nullptr"] * 8  # buffers as SRV and UAV: none in these passes (reflect() refuses them)
        cells += [arrays[("sampler", c)] for c in range(4)]
        cells += ["nullptr"] * 4  # ray tracing structures: none
        rows.append("    { " + ", ".join(cells) + " },")
    out += ["", f"static const MmlFfxPermutationInfo g_{name}_PermutationInfo[] = {{", *rows, "};", "",
            f"static const uint32_t g_{name}_IndirectionTable[] = {{ {', '.join(map(str, indirection))} }};", ""]
    return "\n".join(out)


COMMON_HEADER = """// Generated by tools/pc/fsr_sdk.py: the row type of our permutation tables (the field names are the ones the kit's
// POPULATE_SHADER_BLOB_FFX macro reads). Never in git.
#pragma once
#include <stdint.h>
typedef struct MmlFfxPermutationInfo {
    const uint8_t* blobData; uint32_t blobSize; const char* entryName;
    uint32_t numConstantBuffers, numSRVTextures, numUAVTextures, numSRVBuffers, numUAVBuffers, numSamplers, numRTAccelerationStructures;
    const char** constantBufferNames; const uint32_t* constantBufferBindings; const uint32_t* constantBufferCounts; const uint32_t* constantBufferSpaces;
    const char** srvTextureNames; const uint32_t* srvTextureBindings; const uint32_t* srvTextureCounts; const uint32_t* srvTextureSpaces;
    const char** uavTextureNames; const uint32_t* uavTextureBindings; const uint32_t* uavTextureCounts; const uint32_t* uavTextureSpaces;
    const char** srvBufferNames; const uint32_t* srvBufferBindings; const uint32_t* srvBufferCounts; const uint32_t* srvBufferSpaces;
    const char** uavBufferNames; const uint32_t* uavBufferBindings; const uint32_t* uavBufferCounts; const uint32_t* uavBufferSpaces;
    const char** samplerNames; const uint32_t* samplerBindings; const uint32_t* samplerCounts; const uint32_t* samplerSpaces;
    const char** rtAccelerationStructureNames; const uint32_t* rtAccelerationStructureBindings;
    const uint32_t* rtAccelerationStructureCounts; const uint32_t* rtAccelerationStructureSpaces;
} MmlFfxPermutationInfo;
"""


def alias_header(name, variant):
    return (f"// Generated by tools/pc/fsr_sdk.py: the {variant} variant of {name} is the plain one in this build (the 16-bit and\n"
            f"// wave-64 shader variants need Microsoft's shader compiler). Never in git.\n#pragma once\n"
            f"#include \"{name}_permutations.h\"\n"
            f"static const auto& g_{name}_{variant}_PermutationInfo = g_{name}_PermutationInfo;\n"
            f"static const auto& g_{name}_{variant}_IndirectionTable = g_{name}_IndirectionTable;\n")


def build_glslang(dest, vk_dest, ident, njobs):
    """The shader compiler of this identity: the one the folder holds when its record stands, else built from nothing."""
    out = dest / COMPILER
    src = vk_dest / "src" / "glslang"
    if not (src / "CMakeLists.txt").is_file():
        raise Problem(f"no shader compiler source in {src}: run `make pc-vk-sdk` first", 2)
    if not record_faults(dest, "compiler.json", ident):
        return out
    for stale in ("compiler.json", "shaders.json"):  # shaders of another compiler are not this build's
        (dest / stale).unlink(missing_ok=True)
    out.unlink(missing_ok=True)
    tree = dest / "glslang-build"
    shutil.rmtree(tree, ignore_errors=True)
    run(["nice", "-n", "19", "cmake", "-S", src, "-B", tree, "-G", "Ninja"] + [f"-D{k}={v}" for k, v in GLSLANG_OPTIONS.items()],
        "shader compiler: configure")
    run(["nice", "-n", "19", "cmake", "--build", tree, "-j", str(njobs), "--target", "glslang-standalone"], "shader compiler: build")
    built = next((p for p in (tree / "StandAlone" / "glslang", tree / "StandAlone" / "glslangValidator") if p.is_file()), None)
    if built is None:
        raise Problem(f"shader compiler: the build left no StandAlone/glslang in {tree}")
    out.parent.mkdir(parents=True, exist_ok=True)
    part = out.with_name(out.name + ".part")
    shutil.copyfile(built, part)
    os.chmod(part, 0o755)
    part.replace(out)
    write_json(dest / "compiler.json", {"identity": ident, "files": {COMPILER: file_entry(out)}})
    return out


def need_fetched(dest, ident):
    faults = record_faults(dest, "fetched.json", ident)
    if faults:
        raise Problem(f"{dest} holds no fetched kit of this script, shim set and lock ({faults[0]}): "
                      f"run `tools/pc/fsr_sdk.py fetch` first", 2)


def build_shaders(dest, glslang, ident, njobs):
    """Compiles every pass of both upscalers for every value of its permutation key, writes gen/ and shaders.json."""
    need_fetched(dest, ident)
    (dest / "shaders.json").unlink(missing_ok=True)
    gen = dest / "gen"
    shutil.rmtree(gen, ignore_errors=True)
    (gen / "spv").mkdir(parents=True)
    dirs = include_dirs(dest)
    version = version_line([glslang, "--version"], "shader compiler")
    work, plan = [], {}
    for prefix, blob_file in UPSCALERS:
        passes, options = upscaler_passes(dest, blob_file)
        for name in passes:
            source = kit_dir(dest) / "upscalers/fsr3/internal/shaders" / f"{name}.hlsl"
            if not source.is_file():
                raise Problem(f"{blob_file} names pass {name} but the kit has no shaders/{name}.hlsl")
            used = used_options(source, options, dirs)
            combos = {}
            for index in range(1 << len(options)):
                bits = {o: (index >> n) & 1 for n, o in enumerate(options)}
                sig = tuple(bits[o] for o in used)
                if sig not in combos:
                    out = gen / "spv" / f"{name}_{len(combos)}.spv"
                    combos[sig] = out
                    work.append((name, out, glslang_command(glslang, source, out, [*SHADER_DEFINES, *(f"{o}={v}" for o, v in bits.items())], dirs)))
            plan[name] = (prefix, options, used, combos)

    def compile_one(item):
        name, out, cmd = item
        run(cmd, f"shader {name} ({out.name})")
        if not out.is_file():
            raise Problem(f"shader {name}: the compiler wrote no {out.name}")

    with ThreadPoolExecutor(max_workers=njobs) as pool:
        list(pool.map(compile_one, work))
    (gen / "mml_ffx_permutation.h").write_text(COMMON_HEADER)
    (gen / "git_hash_branch.h").write_text("/* fsr_sdk.py: the kit's own build writes its git revision here; ours has none */\n")
    (gen / "miniz_export.h").write_text("/* fsr_sdk.py: miniz's CMake build writes this; a static build exports nothing */\n#define MINIZ_EXPORT\n")
    summary, asm = {}, {prefix: [] for prefix, _ in UPSCALERS}
    for name, (prefix, options, used, combos) in plan.items():
        blobs, by_hash, slot = [], {}, {}
        for sig, path in combos.items():
            data = path.read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            if digest not in by_hash:
                by_hash[digest] = len(blobs)
                blobs.append({"path": path, "size": len(data), "sha256": digest, "reflection": reflect(data, f"shader {name} ({path.name})")})
            slot[sig] = by_hash[digest]
        indirection = []
        for index in range(1 << len(options)):
            bits = {o: (index >> n) & 1 for n, o in enumerate(options)}
            indirection.append(slot[tuple(bits[o] for o in used)])
        (gen / f"{name}_permutations.h").write_text(table_header(name, options, blobs, indirection))
        for v in VARIANTS:
            (gen / f"{name}_{v}_permutations.h").write_text(alias_header(name, v))
        for i, b in enumerate(blobs):
            asm[prefix] += [f"    .balign 4\n    .globl g_{name}_blob_{i}\ng_{name}_blob_{i}:\n    .incbin \"{b['path']}\"\n"]
        summary[name] = {"options_used": used, "compiled": len(combos), "blobs": [{"sha256": b["sha256"], "size": b["size"]} for b in blobs]}
    for prefix, parts in asm.items():
        (gen / f"mml_{prefix}_blobs.S").write_text(
            "/* Generated by tools/pc/fsr_sdk.py: the SPIR-V blobs of one upscaler. Never in git. */\n"
            "#ifdef __ELF__\n    .section .note.GNU-stack,\"\",@progbits\n#endif\n    .section .rodata\n" + "".join(parts))
    write_json(dest / "shaders.json", {"identity": ident, "compiler": version, "defines": list(SHADER_DEFINES), "shifts": SHIFTS,
                                       "passes": summary,
                                       "files": {p.relative_to(dest).as_posix(): file_entry(p) for p in sorted(gen.rglob("*")) if p.is_file()}})
    total = sum(len(s["blobs"]) for s in summary.values())
    size = sum(b["size"] for s in summary.values() for b in s["blobs"])
    print(f"fsr_sdk: {len(summary)} passes, {len(work)} compiles, {total} distinct SPIR-V blobs, {size} bytes ({version})")


# ---------------------------------------------------------------------------------------------- library and test program

def toolchain(target, env=None, root=ROOT):
    """The programs of one target: {"cxx", "cc", "ar", "nm", "dlltool"} (dlltool for Windows only)."""
    env = os.environ if env is None else env
    if target == "linux":
        tc = {"cxx": env.get("CXX", "g++"), "cc": env.get("CC", "gcc"), "ar": "ar", "nm": "nm"}
    elif target == "windows":
        mingw = Path(env.get("MML_MINGW") or root / "bin" / "mingw-w64")
        prefix = mingw / "usr" / "bin" / f"{MINGW_TRIPLE}-"
        tc = {k: f"{prefix}{v}" for k, v in (("cxx", "g++"), ("cc", "gcc"), ("ar", "ar"), ("nm", "nm"), ("dlltool", "dlltool"))}
    else:
        raise Problem(f"unknown target {target!r} (one of: {', '.join(TARGETS)})", 2)
    for k in ("cxx", "cc", "ar", "nm"):
        if shutil.which(tc[k]) is None:
            raise Problem(f"target {target}: no {tc[k]} (the {k} program)", 2)
    return tc


def library_sources(dest):
    k = kit_dir(dest)
    cxx = sorted([*(k / "api/internal").glob("*.cpp"), *(k / "backend/vk").glob("*.cpp"), *(k / "upscalers/fsr3/internal").glob("*.cpp")])
    cxx.append(SHIMS / "mml_ffx_providers.cpp")
    c = [dest / "src/miniz" / n for n in ("miniz.c", "miniz_tdef.c", "miniz_tinfl.c")]
    asm = sorted((dest / "gen").glob("mml_*_blobs.S"))
    for p in [*cxx, *c]:
        if not p.is_file():
            raise Problem(f"source file missing: {p}")
    if len(cxx) < 8 or len(asm) != len(UPSCALERS):
        raise Problem(f"{len(cxx)} C++ files and {len(asm)} blob files: the kit is not fetched or its shaders are not built", 2)
    return cxx, c, asm


def compile_flags(dest, vk_dest, target):
    k = kit_dir(dest)
    inc = [k / "api/include", k / "api/internal", k / "backend/vk", k / "upscalers/include", k / "upscalers/fsr3/include",
           k / "upscalers/fsr3/internal", dest / "gen", dest / "src/miniz", SHIMS, vk_dest / "include"]
    common = ["-O2", "-w", "-DFFX_BACKEND_VK", "-DFFX_UPSCALER", "-DFFX_GCC", *(f"-I{i}" for i in inc)]
    if target == "linux":
        common += ["-fPIC", "-D__declspec(x)="]
    else:
        common += ["-DNOMINMAX", "-DWIN32_LEAN_AND_MEAN"]
    cxx = ["-std=c++20", "-Wno-literal-suffix", "-include", SHIMS / "mml_ffx_shim.h", *common]
    return cxx, common


def build_library(dest, vk_dest, target, tc, njobs):
    cxx_src, c_src, asm_src = library_sources(dest)
    if not (vk_dest / "include/vulkan/vulkan.h").is_file():
        raise Problem(f"no Vulkan headers in {vk_dest}: run `make pc-vk-sdk` first", 2)
    cxx_flags, c_flags = compile_flags(dest, vk_dest, target)
    obj = dest / "obj" / target
    shutil.rmtree(obj, ignore_errors=True)
    obj.mkdir(parents=True)
    work = [(src, obj / f"{n:02d}_{src.stem}.o", [tc["cxx"], *cxx_flags, "-c", src]) for n, src in enumerate(cxx_src)]
    work += [(src, obj / f"c_{src.stem}.o", [tc["cc"], *c_flags, "-c", src]) for src in c_src]
    work += [(src, obj / f"s_{src.stem}.o", [tc["cc"], "-c", src]) for src in asm_src]
    failures = []

    def compile_one(item):
        src, out, cmd = item
        try:
            run([*cmd, "-o", out], f"compile {src.name} ({target})")
        except Problem as e:
            failures.append(str(e))

    with ThreadPoolExecutor(max_workers=njobs) as pool:
        list(pool.map(compile_one, work))
    if failures:  # every file is tried, so one run shows all that is wrong
        raise Problem(f"{len(failures)} of {len(work)} files did not compile for {target}:\n" + "\n".join(failures))
    lib = dest / "lib" / target / LIB_NAME
    lib.parent.mkdir(parents=True, exist_ok=True)
    lib.unlink(missing_ok=True)
    run([tc["ar"], "rcs", lib, *(o for _, o, _ in work)], f"archive ({target})")
    return lib, len(work)


def vulkan_symbols(tc, objects):
    """The Vulkan functions the given objects call directly (undefined `vk*` symbols), sorted."""
    out = run([tc["nm"], "-u", *objects], "list undefined symbols", capture=True)
    return sorted({m.group(1) for m in re.finditer(r"\bU\s+_?(vk[A-Z]\w+)\s*$", out, re.M)})


def build_test(dest, vk_dest, target, tc, lib):
    """Compiles and links tools/pc/fsr/fsrtest.cpp against the library. Linux links the system's Vulkan loader by its
    run-time name; Windows links an import library made here from the list of Vulkan functions actually called (no
    file of the Vulkan SDK or of Windows is needed to build)."""
    k = kit_dir(dest)
    exe = dest / "bin" / target / ("fsrtest.exe" if target == "windows" else "fsrtest")
    exe.parent.mkdir(parents=True, exist_ok=True)
    exe.unlink(missing_ok=True)
    obj = dest / "obj" / target / "fsrtest.o"
    flags = ["-std=c++20", "-O2", "-Wall", "-Wno-literal-suffix", f"-I{k / 'api/include'}", f"-I{k / 'upscalers/include'}", f"-I{vk_dest / 'include'}"]
    flags += ["-D__declspec(x)="] if target == "linux" else ["-DNOMINMAX", "-DWIN32_LEAN_AND_MEAN"]
    run([tc["cxx"], *flags, "-c", SHIMS / "fsrtest.cpp", "-o", obj], f"compile fsrtest.cpp ({target})")
    if target == "linux":
        loader = ctypes.util.find_library("vulkan")
        if not loader:
            raise Problem("no Vulkan loader library (libvulkan.so.1) on this system to link the test program against", 2)
        run([tc["cxx"], obj, lib, f"-l:{loader}", "-lpthread", "-lm", "-o", exe], "link fsrtest (linux)")
    else:
        if shutil.which(tc["dlltool"]) is None:
            raise Problem(f"target windows: no {tc['dlltool']}", 2)
        symbols = vulkan_symbols(tc, [obj, lib])
        if not symbols:
            raise Problem("link fsrtest (windows): the objects call no Vulkan function (unexpected)")
        deffile = dest / "obj" / target / "vulkan-1.def"
        deffile.write_text("LIBRARY vulkan-1.dll\nEXPORTS\n" + "".join(f"    {s}\n" for s in symbols))
        implib = dest / "obj" / target / "libvulkan-1.a"
        run([tc["dlltool"], "-d", deffile, "-l", implib, "-D", "vulkan-1.dll"], "import library (windows)")
        run([tc["cxx"], "-static", obj, lib, implib, "-o", exe], "link fsrtest (windows)")
    if not exe.is_file():
        raise Problem(f"link fsrtest ({target}): no {exe.name} was written")
    return exe


def build(dest, vk_dest, ident, target, njobs, env=None):
    """One target, from the fetched kit of this identity. The shader compiler and the shaders are taken from the folder
    only when their records stand for this identity (record_faults); the library and the test program are always built."""
    (dest / f"built-{target}.json").unlink(missing_ok=True)
    tc = toolchain(target, env)
    need_fetched(dest, ident)
    glslang = build_glslang(dest, vk_dest, ident, njobs)
    if record_faults(dest, "shaders.json", ident):
        build_shaders(dest, glslang, ident, njobs)
    lib, count = build_library(dest, vk_dest, target, tc, njobs)
    exe = build_test(dest, vk_dest, target, tc, lib)
    version = version_line([tc["cxx"], "--version"], f"compiler ({target})")
    # the steps above took their time: the record is written only if the earlier ones still stand for this identity
    for name in ("fetched.json", "compiler.json", "shaders.json"):
        faults = record_faults(dest, name, ident)
        if faults:
            raise Problem(f"build ({target}): {faults[0]}: the folder changed under the build, nothing is recorded")
    record = {"identity": ident, "target": target, "compiler": version, "objects": count,
              "files": {p.relative_to(dest).as_posix(): file_entry(p) for p in built_files(dest, target).values()}}
    write_json(dest / f"built-{target}.json", record)
    sizes = [record["files"][n]["size"] for n in built_names(target)]
    print(f"fsr_sdk: {target}: {count} objects, {lib.name} {sizes[0]} bytes, {exe.name} {sizes[1]} bytes ({version})")


STATES = ("absent", "fetched", "compiler", "shaders", "built")


def missing(dest, ident, target):
    """What a complete folder for this identity and target lacks (empty list = complete). The folder's states are closed:
    absent, fetched (fetched.json), compiler (+ compiler.json), shaders (+ shaders.json), built (+ built-<target>.json).
    Each record must stand (record_faults: whole, of this identity, its files there with the recorded checksums); one
    that is missing, unreadable, empty, of another program, short of a field, of another identity or that disagrees
    with the files is reported, never taken as complete."""
    out = []
    for name in record_forms(target):
        out += record_faults(dest, name, ident, target)
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("action", choices=("path", "fetch", "build", "check", "test-path"))
    ap.add_argument("--archives", type=Path, help="fetch: a folder that already holds the pinned archives (no download)")
    ap.add_argument("--keep", action="store_true", help="fetch: leave a folder alone that already holds the fetch of this identity "
                    "(a second target then reuses the shaders; without it fetch starts the folder again)")
    ap.add_argument("--target", choices=TARGETS, default="linux", help="build, check, test-path: the system to build for")
    ap.add_argument("-j", type=int, default=jobs.PC_JOBS, help=f"build: parallel jobs (at most {jobs.PC_JOBS})")
    a = ap.parse_args(argv)
    try:
        entries = lock_entries()
        vk_entries = vk_sdk.lock_entries()
        ident = identity(entries, vk_entries, own_files())
        dest = sdk_dir(ident["key"])
        if a.action == "path":
            print(dest)
        elif a.action == "test-path":
            print(built_files(dest, a.target)["test"])
        elif a.action == "fetch":
            if a.keep and is_fetched(dest, ident):
                print(f"fsr_sdk: {dest} already holds the fetched kit (kept)")
            else:
                fetch(dest, entries, ident, a.archives)
        elif a.action == "build":
            build(dest, vk_sdk.sdk_dir(vk_entries), ident, a.target, max(1, min(a.j, jobs.PC_JOBS)))
        else:
            lacks = missing(dest, ident, a.target)
            if lacks:
                print(f"fsr_sdk: {dest} is incomplete for {a.target}: " + "; ".join(lacks), file=sys.stderr)
                print("fsr_sdk: run `make pc-fsr-sdk` (tools/pc/fsr_sdk.py fetch, then build)", file=sys.stderr)
                return 3
            print(f"fsr_sdk: {dest} complete for {a.target}")
    except Problem as e:
        print(f"fsr_sdk: error: {e}", file=sys.stderr)
        return e.code
    return 0


if __name__ == "__main__":
    sys.exit(main())
