"""Validate the external FSR kit and isolate its Vulkan and miniz symbols for pc_game."""
import argparse
import os
from pathlib import Path
import sys
import tempfile

import fsr_sdk as sdk
import vk_sdk

# ABI implemented by ffx_loader.c. Compare both directions, including device calls.
DIRECT = frozenset("""
vkAllocateMemory vkCreateBuffer vkCreateImage vkDestroyBuffer vkDestroyImage
vkEnumerateDeviceExtensionProperties vkGetBufferMemoryRequirements vkGetDeviceProcAddr
vkGetImageMemoryRequirements vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceMemoryProperties
vkGetPhysicalDeviceProperties vkGetPhysicalDeviceProperties2
""".split())


def checked(target, env=None):
    try:
        ident = sdk.identity(sdk.lock_entries(), vk_sdk.lock_entries(), sdk.own_files())
        folder = sdk.sdk_dir(ident["key"], env=env)
        faults = sdk.missing(folder, ident, target)
        if faults:
            raise sdk.Problem(f"{folder}: {faults[0]}")
        return folder
    except (sdk.Problem, OSError, ValueError) as e:
        raise sdk.Problem(f"FSR kit: {e}. Run make pc-fsr-sdk FSR_TARGET={target}") from e


def configure(n, build, vk, target, python, prefix="", env=None):
    env = os.environ if env is None else env
    if env.get("MML_FSR", "") in ("", "0"):
        return []
    if env["MML_FSR"] != "1" or env.get("MML_VK") != "1" or not vk:
        raise sdk.Problem("MML_FSR=1 requires MML_VK=1")
    folder = checked(target, env)
    source = sdk.built_files(folder, target)["library"]
    output = f"{build}/fsr/{sdk.LIB_NAME}"
    # Pin the exact bytes at configure time, including for a later standalone ninja.
    import shlex
    args = shlex.join([target, str(folder), vk_sdk.sha256_of(source), prefix + "nm", prefix + "objcopy"])
    n.rule("fsr_archive", command=f"{python} tools/pc/fsr_link.py {args.replace('$', '$$')} $out",
           description="FSR $out")
    n.build(output, "fsr_archive", str(source), implicit=["tools/pc/fsr_link.py", "tools/pc/fsr_sdk.py",
                                                       "tools/tools.lock", *[str(folder / f) for f in sdk.record_forms(target)]])
    return [output]


def isolate(source, output, nm, objcopy):
    direct = set(sdk.vulkan_symbols({"nm": nm}, [source]))
    if direct != DIRECT:
        raise sdk.Problem("ffx_loader.c differs from kit: " + ", ".join(sorted(direct ^ DIRECT)))
    # libchdr uses another version of miniz. Keep its inflater independent of archive order.
    names = sdk.run([nm, "-g", "--defined-only", "--format=just-symbols", source], "list miniz", capture=True)
    private = {s for s in names.splitlines() if s.startswith(("mz_", "tinfl_", "tdefl_"))}
    if "mz_uncompress" not in private:
        raise sdk.Problem("kit has no mz_uncompress")
    rename = [f"--redefine-sym={s}=mml_ffx_{s}" for s in sorted(direct | private)]
    sdk.run([objcopy, *rename, source, output], "isolate kit symbols")
    if not output.is_file() or not output.stat().st_size:
        raise sdk.Problem("objcopy wrote no archive")


def prepare(target, folder, digest, nm, objcopy, output):
    if checked(target, {sdk.ENV: str(folder)}) != folder:
        raise sdk.Problem("FSR folder changed")
    with tempfile.TemporaryDirectory(dir=output.parent) as tmp:
        source = Path(tmp) / "input.a"
        source.write_bytes(sdk.built_files(folder, target)["library"].read_bytes())
        if vk_sdk.sha256_of(source) != digest:
            raise sdk.Problem("FSR archive changed since configure. Configure again")
        archive = Path(tmp) / output.name
        isolate(source, archive, nm, objcopy)
        archive.replace(output)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("target", choices=sdk.TARGETS)
    p.add_argument("folder", type=Path)
    p.add_argument("digest")
    p.add_argument("nm")
    p.add_argument("objcopy")
    p.add_argument("output", type=Path)
    try:
        prepare(**vars(p.parse_args()))
    except (sdk.Problem, OSError, ValueError) as error:
        sys.exit(f"fsr_link: {error}")
